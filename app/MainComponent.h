#pragma once

#include "CameraView.h"
#include "camera/CameraInput.h"
#include "osc/OscOutput.h"
#include "tracking/HandTracker.h"
#include "tracking/TrackingWorker.h"

#include <juce_gui_extra/juce_gui_extra.h>

class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    explicit MainComponent (juce::PropertiesFile& settings);
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void startTracking();
    void startCamera();
    void connectOsc();
    void fillCameraList();
    void timerCallback() override;

    juce::PropertiesFile& settings;

    juce::Label cameraLabel { {}, "Camera" }, handsLabel { {}, "Hands" }, smoothingLabel { {}, "Smoothing" };
    juce::Label hostLabel { {}, "Send to" }, portLabel { {}, "Port" }, formatLabel { {}, "Format" };
    juce::ComboBox cameraBox, handsBox, formatBox;
    juce::Slider smoothingSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextEditor hostEditor, portEditor;
    juce::ToggleButton mirrorButton { "Mirror" };
    juce::Label statusLabel;
    CameraView cameraView;

    std::vector<wpo::CameraInput::Device> cameras;
    juce::String oscStatus;
    std::atomic<int> framesTracked { 0 };
    std::atomic<double> processingMs { 0.0 };
    std::atomic<bool> sendFailed { false };

    // The camera feeds the worker, which feeds the OSC output and the view, so
    // they must be destroyed in the opposite order.
    wpo::OscOutput osc;
    wpo::HandTracker* handTracker = nullptr;  // owned by the worker
    std::unique_ptr<wpo::TrackingWorker> worker;
    std::unique_ptr<wpo::CameraInput> camera;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
