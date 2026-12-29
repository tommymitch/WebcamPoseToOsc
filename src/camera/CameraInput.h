#pragma once

#include "tracking/Types.h"

#include <juce_graphics/juce_graphics.h>

#include <functional>
#include <memory>
#include <vector>

namespace wpo
{

/** Frames from a webcam, unmirrored. macOS uses AVFoundation, because
    juce::CameraDevice is too slow for tracking there; Windows uses juce::CameraDevice. */
class CameraInput
{
public:
    struct Device
    {
        juce::String id, name;
    };

    using FrameCallback = std::function<void (const Frame&)>;          // on a capture thread
    using ErrorCallback = std::function<void (const juce::String&)>;   // on the message thread

    CameraInput (FrameCallback onFrame, ErrorCallback onError);

    /** No callback runs after this returns. */
    ~CameraInput();

    static std::vector<Device> getDevices();

    /** Asks for permission if needed, then opens the camera with this id, or the
        default one if there is no such camera. */
    void start (const juce::String& deviceId);

    /** Wraps an ARGB software image, which the frame keeps alive. */
    static Frame makeFrame (const juce::Image& image);

    /** The image inside a frame from makeFrame(). */
    static juce::Image getImage (const Frame& frame);

private:
    struct Impl;
    std::shared_ptr<Impl> impl;
};

inline Frame CameraInput::makeFrame (const juce::Image& image)
{
    static_assert (juce::PixelARGB::indexB == 0 && juce::PixelARGB::indexR == 2, "Frames are BGRA in memory");
    jassert (image.getFormat() == juce::Image::ARGB);

    auto owner = std::make_shared<const juce::Image> (image);
    const juce::Image::BitmapData data (*owner, juce::Image::BitmapData::readOnly);

    Frame frame;
    frame.pixels = data.data;
    frame.width = data.width;
    frame.height = data.height;
    frame.stride = data.lineStride;
    frame.timeSeconds = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    frame.owner = std::move (owner);
    return frame;
}

inline juce::Image CameraInput::getImage (const Frame& frame)
{
    return frame.owner != nullptr ? *std::static_pointer_cast<const juce::Image> (frame.owner) : juce::Image();
}

}  // namespace wpo
