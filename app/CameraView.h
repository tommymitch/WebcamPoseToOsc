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

    /** Shows a frame, unless a newer one is already on screen, and what was found in
        it. Results of the other kinds stay. Callable from any thread. */
    void show (const juce::Image& image, double timeSeconds, const wpo::TrackingResult& result);

    /** Shows a frame without tracking results. Callable from any thread. */
    void show (const juce::Image& image, double timeSeconds);

    /** Removes the results of one kind. */
    void clear (wpo::TrackingKind kind);

    void setMirrored (bool shouldBeMirrored);

    /** Shown instead of the camera image, until the next frame. */
    void setMessage (const juce::String& newMessage);

    void paint (juce::Graphics&) override;

private:
    void handleAsyncUpdate() override;

    void setImage (const juce::Image& image, double timeSeconds);
    void drawHand (juce::Graphics&, const wpo::TrackedHand&, const juce::AffineTransform& toView) const;
    void drawBody (juce::Graphics&, const wpo::TrackedBody&, const juce::AffineTransform& toView) const;
    void drawFace (juce::Graphics&, const wpo::TrackedFace&, const juce::AffineTransform& toView) const;

    /** What is on screen, or about to be. */
    struct Contents
    {
        juce::Image image;
        double timeSeconds = 0.0;
        std::vector<wpo::TrackedHand> hands;
        std::optional<wpo::TrackedBody> body;
        std::optional<wpo::TrackedFace> face;
    };

    juce::CriticalSection lock;  // guards pending
    Contents pending, contents;
    juce::String message;
    bool mirrored = true;
};
