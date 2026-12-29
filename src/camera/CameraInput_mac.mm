// Adapted from the anira project's Real-Time Neural Inference Workshop
// (https://github.com/anira-project/realtime-inference-workshop), Apache 2.0.
// Changed for WebcamPoseToOsc: camera selection, manual reference counting, and
// starting and stopping on the capture queue so that they cannot overlap.
#include "CameraInput.h"

#include <juce_events/juce_events.h>

#import <AVFoundation/AVFoundation.h>
#import <CoreVideo/CoreVideo.h>

#include <cstring>

@interface WpoCaptureDelegate : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate>
{
@public
    std::function<void (CMSampleBufferRef)> onSample;
}
@end

@implementation WpoCaptureDelegate
- (void) captureOutput: (AVCaptureOutput*) output
 didOutputSampleBuffer: (CMSampleBufferRef) sampleBuffer
        fromConnection: (AVCaptureConnection*) connection
{
    juce::ignoreUnused (output, connection);
    onSample (sampleBuffer);
}
@end

namespace wpo
{

namespace
{
NSArray<AVCaptureDevice*>* findDevices()
{
    NSMutableArray<AVCaptureDeviceType>* types = [NSMutableArray arrayWithObject: AVCaptureDeviceTypeBuiltInWideAngleCamera];

    if (@available (macOS 14.0, *))
    {
        [types addObject: AVCaptureDeviceTypeExternal];
        [types addObject: AVCaptureDeviceTypeContinuityCamera];
    }
    else
    {
        JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wdeprecated-declarations")
        [types addObject: AVCaptureDeviceTypeExternalUnknown];
        JUCE_END_IGNORE_WARNINGS_GCC_LIKE
    }

    return [AVCaptureDeviceDiscoverySession discoverySessionWithDeviceTypes: types
                                                                  mediaType: AVMediaTypeVideo
                                                                   position: AVCaptureDevicePositionUnspecified].devices;
}
}  // namespace

struct CameraInput::Impl
{
    FrameCallback onFrame;
    ErrorCallback onError;
    juce::String deviceId;
    AVCaptureSession* session = nil;
    AVCaptureVideoDataOutput* output = nil;
    WpoCaptureDelegate* delegate = nil;
    dispatch_queue_t queue = dispatch_queue_create ("io.github.tommymitch.WebcamPoseToOsc.camera", DISPATCH_QUEUE_SERIAL);

    ~Impl()
    {
        close();
        dispatch_release (queue);
    }

    void open()
    {
        close();

        AVCaptureDevice* device = nil;

        for (AVCaptureDevice* candidate in findDevices())
            if (deviceId == juce::String::fromUTF8 (candidate.uniqueID.UTF8String))
                device = candidate;

        if (device == nil)
            device = [AVCaptureDevice defaultDeviceWithMediaType: AVMediaTypeVideo];

        if (device == nil)
            return onError ("No camera found.");

        NSError* error = nil;
        AVCaptureDeviceInput* input = [AVCaptureDeviceInput deviceInputWithDevice: device error: &error];

        if (input == nil)
            return onError ("Cannot open the camera: " + juce::String::fromUTF8 (error.localizedDescription.UTF8String));

        session = [[AVCaptureSession alloc] init];
        output = [[AVCaptureVideoDataOutput alloc] init];
        delegate = [[WpoCaptureDelegate alloc] init];
        delegate->onSample = [this] (CMSampleBufferRef sample) { deliver (sample); };

        output.videoSettings = @{ (id) kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA) };
        output.alwaysDiscardsLateVideoFrames = YES;
        [output setSampleBufferDelegate: delegate queue: queue];

        if (! [session canAddInput: input] || ! [session canAddOutput: output])
        {
            close();
            return onError ("Cannot use this camera.");
        }

        [session addInput: input];
        [session addOutput: output];

        if ([session canSetSessionPreset: AVCaptureSessionPreset1280x720])
            session.sessionPreset = AVCaptureSessionPreset1280x720;

        // This blocks until the camera is up, so keep it off the message thread.
        AVCaptureSession* starting = session;
        dispatch_async (queue, ^{ [starting startRunning]; });
    }

    void close()
    {
        if (session == nil)
            return;

        [output setSampleBufferDelegate: nil queue: nil];
        AVCaptureSession* stopping = session;
        dispatch_sync (queue, ^{ [stopping stopRunning]; });  // after any start or frame in progress

        [session release];
        [output release];
        [delegate release];
        session = nil;
        output = nil;
        delegate = nil;
    }

    void deliver (CMSampleBufferRef sample) const
    {
        CVPixelBufferRef pixels = CMSampleBufferGetImageBuffer (sample);

        if (pixels == nullptr || CVPixelBufferLockBaseAddress (pixels, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess)
            return;

        const auto width = static_cast<int> (CVPixelBufferGetWidth (pixels));
        const auto height = static_cast<int> (CVPixelBufferGetHeight (pixels));
        const auto stride = CVPixelBufferGetBytesPerRow (pixels);
        const auto* source = static_cast<const std::uint8_t*> (CVPixelBufferGetBaseAddress (pixels));

        // JUCE's ARGB has the camera's BGRA layout in memory.
        juce::Image image (juce::Image::ARGB, width, height, false, juce::SoftwareImageType());
        {
            juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);

            for (int y = 0; y < height; ++y)
                std::memcpy (data.getLinePointer (y), source + static_cast<std::size_t> (y) * stride, static_cast<std::size_t> (width) * 4);
        }
        CVPixelBufferUnlockBaseAddress (pixels, kCVPixelBufferLock_ReadOnly);

        onFrame (makeFrame (image));
    }
};

CameraInput::CameraInput (FrameCallback onFrame, ErrorCallback onError)
    : impl (std::make_shared<Impl>())
{
    impl->onFrame = std::move (onFrame);
    impl->onError = std::move (onError);
}

CameraInput::~CameraInput() = default;

std::vector<CameraInput::Device> CameraInput::getDevices()
{
    std::vector<Device> devices;

    for (AVCaptureDevice* device in findDevices())
        devices.push_back ({ juce::String::fromUTF8 (device.uniqueID.UTF8String),
                             juce::String::fromUTF8 (device.localizedName.UTF8String) });

    return devices;
}

void CameraInput::start (const juce::String& deviceId)
{
    impl->deviceId = deviceId;

    switch ([AVCaptureDevice authorizationStatusForMediaType: AVMediaTypeVideo])
    {
        case AVAuthorizationStatusAuthorized:
            impl->open();
            return;

        case AVAuthorizationStatusNotDetermined:
        {
            // The answer may come after this object has gone. Only the message
            // thread takes a strong reference, so the camera always closes there.
            const std::weak_ptr<Impl> weak = impl;
            [AVCaptureDevice requestAccessForMediaType: AVMediaTypeVideo completionHandler: ^(BOOL granted)
            {
                juce::MessageManager::callAsync ([weak, granted]
                {
                    if (const auto strong = weak.lock())
                    {
                        if (granted)
                            strong->open();
                        else
                            strong->onError ("Camera access was denied.");
                    }
                });
            }];
            return;
        }

        case AVAuthorizationStatusDenied:
        case AVAuthorizationStatusRestricted:
            impl->onError ("Camera access is denied. Allow it in System Settings > Privacy & Security > Camera, then restart.");
            return;
    }
}

}  // namespace wpo
