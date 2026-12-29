#pragma once

#include "tracking/Types.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** The camera image with the tracked landmarks drawn over it. */
class CameraView final : public juce::Component,
                         private juce::AsyncUpdater
{
public:
    CameraView();
    ~CameraView() override;

    /** Shows a frame and what was found in it. Callable from any thread. */
    void show (const juce::Image& image, const wpo::TrackingResult& result);

    void setMirrored (bool shouldBeMirrored);

    /** Shown instead of the camera image, until the next frame. */
    void setMessage (const juce::String& newMessage);

    void paint (juce::Graphics&) override;

private:
    void handleAsyncUpdate() override;

    juce::CriticalSection lock;  // guards the pending pair
    juce::Image pendingImage;
    wpo::TrackingResult pendingResult;

    juce::Image image;
    wpo::TrackingResult result;
    juce::String message;
    bool mirrored = true;
};
