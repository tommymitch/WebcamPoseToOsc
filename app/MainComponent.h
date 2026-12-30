#pragma once

#include "CameraView.h"
#include "OscPanel.h"
#include "Style.h"
#include "camera/CameraInput.h"
#include "osc/OscOutput.h"
#include "models/BundledTrackers.h"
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
    /** One of the trackers that can be switched on and off. */
    struct TrackerSlot
    {
        wpo::TrackingKind kind;
        const char* name;  // on the button, and in the settings
        juce::ToggleButton button {};
        std::unique_ptr<wpo::TrackingWorker> worker {};  // null when off
        std::atomic<int> framesTracked { 0 };
        std::atomic<double> processingMs { 0.0 };
    };

    std::unique_ptr<wpo::Tracker> makeTracker (wpo::TrackingKind);
    void updateTracker (TrackerSlot&);
    void setSmoothing();
    void showError (const juce::String& error);
    void startCamera();
    void connectOsc();
    void fillCameraList();
    void timerCallback() override;

    juce::PropertiesFile& settings;
    Style style;  // before the components, which use it

    juce::Label cameraLabel { {}, "Camera" }, handsLabel { {}, "Max hands" }, smoothingLabel { {}, "Smoothing" };
    juce::Label hostLabel { {}, "Send to" }, portLabel { {}, "Port" }, formatLabel { {}, "Format" };
    juce::ComboBox cameraBox, handsBox, formatBox;
    juce::Slider smoothingSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextEditor hostEditor, portEditor;
    juce::ToggleButton mirrorButton { "Mirror" };
    juce::Label statusLabel;
    juce::DrawableButton logoButton { "mica lab", juce::DrawableButton::ImageFitted };
    juce::TooltipWindow tooltips { this };
    CameraView cameraView;
    juce::TextButton panelButton { "Choose what to send..." };
    OscPanel oscPanel;

    std::vector<wpo::CameraInput::Device> cameras;
    juce::String oscStatus;
    std::atomic<bool> sendFailed { false };

    // The camera feeds the workers, which feed the OSC output and the view, so
    // they must be destroyed in the opposite order.
    wpo::OscOutput osc;
    wpo::HandTracker* handTracker = nullptr;  // owned by the worker
    juce::CriticalSection workerLock;         // guards which workers exist
    std::array<TrackerSlot, 3> trackers { { { wpo::TrackingKind::hands, "Hands" },
                                            { wpo::TrackingKind::body, "Body" },
                                            { wpo::TrackingKind::face, "Face" } } };
    std::unique_ptr<wpo::CameraInput> camera;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
