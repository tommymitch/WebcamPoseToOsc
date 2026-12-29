// Adapted from the anira project's Real-Time Neural Inference Workshop
// (https://github.com/anira-project/realtime-inference-workshop), Apache 2.0.
// Changed for WebcamPoseToOsc: camera selection.
#include "CameraInput.h"

#include <juce_video/juce_video.h>

namespace wpo
{

struct CameraInput::Impl : juce::CameraDevice::Listener
{
    FrameCallback onFrame;
    ErrorCallback onError;
    std::unique_ptr<juce::CameraDevice> device;
    int openCount = 0;

    ~Impl() override { close(); }

    void close()
    {
        if (device != nullptr)
            device->removeListener (this);

        device.reset();
    }

    void imageReceived (const juce::Image& image) override
    {
        // The image is reused after this call, so take a copy in memory.
        juce::Image copy (juce::Image::ARGB, image.getWidth(), image.getHeight(), false, juce::SoftwareImageType());
        {
            const juce::Image::BitmapData source (image, juce::Image::BitmapData::readOnly);
            juce::Image::BitmapData dest (copy, juce::Image::BitmapData::writeOnly);

            for (int y = 0; y < source.height; ++y)
                for (int x = 0; x < source.width; ++x)
                    dest.setPixelColour (x, y, source.getPixelColour (x, y));
        }
        onFrame (makeFrame (copy));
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

    for (const auto& name : juce::CameraDevice::getAvailableDevices())
        devices.push_back ({ name, name });

    return devices;
}

void CameraInput::start (const juce::String& deviceId)
{
    const auto names = juce::CameraDevice::getAvailableDevices();

    if (names.isEmpty())
        return impl->onError ("No camera found.");

    impl->close();
    const std::weak_ptr<Impl> weak = impl;

    juce::CameraDevice::openDeviceAsync (
        juce::jmax (0, names.indexOf (deviceId)),
        [weak, request = ++impl->openCount] (juce::CameraDevice* opened, const juce::String& error)
        {
            std::unique_ptr<juce::CameraDevice> device (opened);
            const auto strong = weak.lock();

            if (strong == nullptr || request != strong->openCount)
                return;

            if (device == nullptr)
                return strong->onError ("Cannot open the camera: " + error);

            strong->device = std::move (device);
            strong->device->addListener (strong.get());
        },
        640, 480, 1280, 720, false);
}

}  // namespace wpo
