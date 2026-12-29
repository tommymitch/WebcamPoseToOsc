#include "MainComponent.h"

#include <WpoModels.h>

namespace
{
std::span<const std::byte> bytes (const char* data, int size)
{
    return std::as_bytes (std::span (data, static_cast<size_t> (size)));
}
}  // namespace

MainComponent::MainComponent (juce::PropertiesFile& settingsToUse)
    : settings (settingsToUse)
{
    for (auto* label : { &cameraLabel, &handsLabel, &smoothingLabel, &hostLabel, &portLabel, &formatLabel })
    {
        label->setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (label);
    }

    for (auto* component : std::initializer_list<juce::Component*> { &cameraBox, &handsBox, &formatBox, &smoothingSlider, &hostEditor,
                                                                     &portEditor, &mirrorButton, &statusLabel, &cameraView })
        addAndMakeVisible (component);

    for (int i = 1; i <= wpo::HandTracker::maxHands; ++i)
        handsBox.addItem (juce::String (i), i);

    handsBox.setSelectedId (juce::jlimit (1, wpo::HandTracker::maxHands, settings.getIntValue ("hands", 2)), juce::dontSendNotification);
    handsBox.onChange = [this]
    {
        settings.setValue ("hands", handsBox.getSelectedId());

        if (handTracker != nullptr)
            handTracker->setNumHands (handsBox.getSelectedId());
    };

    formatBox.addItem ("Standard", 1);
    formatBox.addItem ("mediapipe2osc", 2);
    formatBox.onChange = [this]
    {
        settings.setValue ("format", formatBox.getSelectedId());
        osc.setFormat (formatBox.getSelectedId() == 2 ? wpo::OscOutput::Format::mediapipe2osc : wpo::OscOutput::Format::standard);
    };
    formatBox.setSelectedId (settings.getIntValue ("format", 1) == 2 ? 2 : 1, juce::sendNotificationSync);

    smoothingSlider.setRange (0.0, 1.0);
    smoothingSlider.setValue (settings.getDoubleValue ("smoothing", 0.3), juce::dontSendNotification);
    smoothingSlider.onValueChange = [this]
    {
        settings.setValue ("smoothing", smoothingSlider.getValue());

        if (worker != nullptr)
            worker->getSmoother().setAmount ((float) smoothingSlider.getValue());
    };

    mirrorButton.setTooltip ("Flips the picture and the x values sent, like a mirror");
    mirrorButton.onClick = [this]
    {
        const bool mirrored = mirrorButton.getToggleState();
        settings.setValue ("mirror", mirrored);
        osc.setMirrored (mirrored);
        cameraView.setMirrored (mirrored);
    };
    mirrorButton.setToggleState (settings.getBoolValue ("mirror", true), juce::dontSendNotification);
    mirrorButton.onClick();

    hostEditor.setText (settings.getValue ("host", "127.0.0.1"), false);
    portEditor.setText (settings.getValue ("port", "8000"), false);
    portEditor.setInputRestrictions (5, "0123456789");

    for (auto* editor : { &hostEditor, &portEditor })
        editor->onReturnKey = editor->onFocusLost = [this] { connectOsc(); };

    connectOsc();
    fillCameraList();
    cameraBox.onChange = [this]
    {
        const auto index = cameraBox.getSelectedItemIndex();

        if (juce::isPositiveAndBelow (index, (int) cameras.size()))
        {
            settings.setValue ("camera", cameras[(size_t) index].id);
            startCamera();
        }
    };

    setSize (900, 640);
    cameraView.setMessage ("Starting the camera...");
    startTracking();
    startTimer (1000);
}

MainComponent::~MainComponent() = default;

void MainComponent::startTracking()
{
    const wpo::HandTracker::Models models {
        .palmDetector = bytes (WpoModels::hand_detector_onnx, WpoModels::hand_detector_onnxSize),
        .landmarks = bytes (WpoModels::hand_landmarks_detector_onnx, WpoModels::hand_landmarks_detector_onnxSize),
        .gestureEmbedder = bytes (WpoModels::gesture_embedder_onnx, WpoModels::gesture_embedder_onnxSize),
        .gestureClassifier = bytes (WpoModels::canned_gesture_classifier_onnx, WpoModels::canned_gesture_classifier_onnxSize)
    };

    const auto showError = [safeThis = SafePointer (this)] (const juce::String& error)
    {
        if (safeThis != nullptr)
            safeThis->cameraView.setMessage (error);
    };

    try
    {
        auto tracker = std::make_unique<wpo::HandTracker> (models);
        tracker->setNumHands (handsBox.getSelectedId());
        handTracker = tracker.get();

        worker = std::make_unique<wpo::TrackingWorker> (
            std::move (tracker),
            [this] (const wpo::Frame& frame, const wpo::TrackingResult& result)
            {
                if (! osc.send (result))
                    sendFailed = true;

                ++framesTracked;
                processingMs = result.processingMs;
                cameraView.show (wpo::CameraInput::getImage (frame), result);
            },
            [showError] (const std::string& error)
            {
                juce::MessageManager::callAsync ([showError, error] { showError ("Tracking stopped: " + error); });
            });
        worker->getSmoother().setAmount ((float) smoothingSlider.getValue());
    }
    catch (const std::exception& e)
    {
        showError (juce::String ("Could not load the tracking models: ") + e.what());
        return;
    }

    camera = std::make_unique<wpo::CameraInput> ([this] (const wpo::Frame& frame) { worker->submit (frame); }, showError);
    startCamera();
}

void MainComponent::startCamera()
{
    if (camera != nullptr)
        camera->start (settings.getValue ("camera"));
}

void MainComponent::fillCameraList()
{
    cameras = wpo::CameraInput::getDevices();
    cameraBox.clear (juce::dontSendNotification);
    cameraBox.setTextWhenNoChoicesAvailable ("No cameras");
    cameraBox.setTextWhenNothingSelected ("Default");
    const auto selected = settings.getValue ("camera");

    for (size_t i = 0; i < cameras.size(); ++i)
    {
        cameraBox.addItem (cameras[i].name, (int) i + 1);

        if (cameras[i].id == selected)
            cameraBox.setSelectedId ((int) i + 1, juce::dontSendNotification);
    }
}

void MainComponent::connectOsc()
{
    const auto host = hostEditor.getText().trim();
    const auto port = portEditor.getText().getIntValue();
    settings.setValue ("host", host);
    settings.setValue ("port", port);
    sendFailed = false;

    const bool valid = host.isNotEmpty() && port > 0 && port < 65536;
    oscStatus = valid && osc.connect (host, port) ? "OSC to " + host + ":" + juce::String (port)
                                                  : juce::String ("Check the OSC address and port");
}

void MainComponent::timerCallback()
{
    const int fps = framesTracked.exchange (0);
    const bool failed = sendFailed.exchange (false);

    statusLabel.setText (juce::String (fps) + " fps, " + juce::String (processingMs.load(), 1) + " ms per frame  |  " + oscStatus
                             + (failed ? " (sending failed)" : ""),
                         juce::dontSendNotification);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (8);

    auto top = area.removeFromTop (26);
    cameraLabel.setBounds (top.removeFromLeft (70));
    cameraBox.setBounds (top.removeFromLeft (230));
    handsLabel.setBounds (top.removeFromLeft (70));
    handsBox.setBounds (top.removeFromLeft (60));
    smoothingLabel.setBounds (top.removeFromLeft (95));
    smoothingSlider.setBounds (top.removeFromLeft (150));
    mirrorButton.setBounds (top.removeFromLeft (100).withTrimmedLeft (10));

    area.removeFromTop (6);
    auto second = area.removeFromTop (26);
    hostLabel.setBounds (second.removeFromLeft (70));
    hostEditor.setBounds (second.removeFromLeft (230));
    portLabel.setBounds (second.removeFromLeft (70));
    portEditor.setBounds (second.removeFromLeft (60));
    formatLabel.setBounds (second.removeFromLeft (95));
    formatBox.setBounds (second.removeFromLeft (150));

    statusLabel.setBounds (area.removeFromBottom (24));
    area.removeFromTop (8);
    cameraView.setBounds (area);
}
