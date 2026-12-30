#include "MainComponent.h"

#include "AppAssets.h"

MainComponent::MainComponent (juce::PropertiesFile& settingsToUse)
    : settings (settingsToUse),
      oscPanel (settings.containsKey ("messages") ? wpo::OscSelection::fromString (settings.getValue ("messages")) : wpo::OscSelection())
{
    juce::LookAndFeel::setDefaultLookAndFeel (&style);
    statusLabel.setColour (juce::Label::textColourId, Style::paleGrey);

    for (auto* label : { &cameraLabel, &handsLabel, &smoothingLabel, &hostLabel, &portLabel, &formatLabel })
    {
        label->setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (label);
    }

    for (auto* component : std::initializer_list<juce::Component*> { &cameraBox, &handsBox, &formatBox, &smoothingSlider, &hostEditor,
                                                                     &portEditor, &mirrorButton, &statusLabel, &cameraView })
        addAndMakeVisible (component);

    oscPanel.onChange = [this] (const wpo::OscSelection& selection)
    {
        settings.setValue ("messages", selection.toString());
        osc.setSelection (selection);
    };
    osc.setSelection (oscPanel.getSelection());
    addChildComponent (oscPanel);

    panelButton.setClickingTogglesState (true);
    panelButton.onClick = [this]
    {
        oscPanel.setVisible (panelButton.getToggleState());
        resized();
    };
    addAndMakeVisible (panelButton);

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
        oscPanel.setHandsFixed (formatBox.getSelectedId() == 2);
    };
    formatBox.setSelectedId (settings.getIntValue ("format", 1) == 2 ? 2 : 1, juce::sendNotificationSync);

    smoothingSlider.setRange (0.0, 1.0);
    smoothingSlider.setValue (settings.getDoubleValue ("smoothing", 0.3), juce::dontSendNotification);
    smoothingSlider.onValueChange = [this]
    {
        settings.setValue ("smoothing", smoothingSlider.getValue());
        setSmoothing();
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

    logoButton.setImages (juce::Drawable::createFromImageData (AppAssets::micalab_svg, AppAssets::micalab_svgSize).get());
    logoButton.setEdgeIndent (0);
    logoButton.setTooltip ("Open micalab.org");
    logoButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    logoButton.onClick = [] { juce::URL ("https://micalab.org").launchInDefaultBrowser(); };
    addAndMakeVisible (logoButton);

    setSize (960, 640);
    cameraView.setMessage ("Starting the camera...");

    for (auto& slot : trackers)
    {
        slot.button.setButtonText (slot.name);
        slot.button.setToggleState (settings.getBoolValue (juce::String ("track") + slot.name, slot.kind == wpo::TrackingKind::hands),
                                    juce::dontSendNotification);
        slot.button.onClick = [this, &slot]
        {
            settings.setValue (juce::String ("track") + slot.name, slot.button.getToggleState());
            updateTracker (slot);
        };
        addAndMakeVisible (slot.button);
        updateTracker (slot);
    }

    camera = std::make_unique<wpo::CameraInput> (
        [this] (const wpo::Frame& frame)
        {
            const juce::ScopedLock scopedLock (workerLock);
            bool isTracking = false;

            for (auto& slot : trackers)
            {
                if (slot.worker != nullptr)
                {
                    slot.worker->submit (frame);
                    isTracking = true;
                }
            }

            if (! isTracking)
                cameraView.show (wpo::CameraInput::getImage (frame), frame.timeSeconds);
        },
        [safeThis = SafePointer (this)] (const juce::String& error)
        {
            if (safeThis != nullptr)
                safeThis->showError (error);
        });
    startCamera();
    startTimer (1000);
}

MainComponent::~MainComponent()
{
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

std::unique_ptr<wpo::Tracker> MainComponent::makeTracker (wpo::TrackingKind kind)
{
    if (kind == wpo::TrackingKind::body)
        return wpo::makeBodyTracker();

    if (kind == wpo::TrackingKind::face)
        return wpo::makeFaceTracker();

    auto tracker = wpo::makeHandTracker();
    tracker->setNumHands (handsBox.getSelectedId());
    handTracker = tracker.get();
    return tracker;
}

/** Starts or stops a tracker to match its button. */
void MainComponent::updateTracker (TrackerSlot& slot)
{
    if (slot.button.getToggleState() == (slot.worker != nullptr))
        return;

    std::unique_ptr<wpo::TrackingWorker> worker;

    if (slot.button.getToggleState())
    {
        try
        {
            worker = std::make_unique<wpo::TrackingWorker> (
                makeTracker (slot.kind),
                [this, &slot] (const wpo::Frame& frame, const wpo::TrackingResult& result)
                {
                    if (! osc.send (result))
                        sendFailed = true;

                    ++slot.framesTracked;
                    slot.processingMs = result.processingMs;
                    cameraView.show (wpo::CameraInput::getImage (frame), frame.timeSeconds, result);
                },
                [safeThis = SafePointer (this)] (const std::string& error)
                {
                    juce::MessageManager::callAsync ([safeThis, error]
                    {
                        if (safeThis != nullptr)
                            safeThis->showError ("Tracking stopped: " + error);
                    });
                });
        }
        catch (const std::exception& e)
        {
            slot.button.setToggleState (false, juce::dontSendNotification);
            showError (juce::String ("Could not load the tracking models: ") + e.what());
            return;
        }
    }
    else if (slot.kind == wpo::TrackingKind::hands)
    {
        handTracker = nullptr;
    }

    {
        const juce::ScopedLock scopedLock (workerLock);
        std::swap (slot.worker, worker);
    }

    worker.reset();  // waits for its last frame, so not while holding the lock
    cameraView.clear (slot.kind);
    oscPanel.setTrackingOn (slot.kind, slot.worker != nullptr);
    setSmoothing();
}

void MainComponent::setSmoothing()
{
    for (auto& slot : trackers)
        if (slot.worker != nullptr)
            slot.worker->getSmoother().setAmount ((float) smoothingSlider.getValue());
}

void MainComponent::showError (const juce::String& error)
{
    cameraView.setMessage (error);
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
    juce::String status;

    for (auto& slot : trackers)
    {
        const int fps = slot.framesTracked.exchange (0);

        if (slot.worker != nullptr)
            status << slot.name << ": " << fps << " fps, " << juce::String (slot.processingMs.load(), 1) << " ms  |  ";
    }

    const bool failed = sendFailed.exchange (false);

    statusLabel.setText (status + oscStatus + (failed ? " (sending failed)" : ""), juce::dontSendNotification);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (8);

    // To the right of both rows of controls.
    logoButton.setBounds (area.withHeight (58).removeFromRight (144).withSizeKeepingCentre (144, 32));

    auto row = area.removeFromTop (26);
    cameraLabel.setBounds (row.removeFromLeft (70));
    cameraBox.setBounds (row.removeFromLeft (230));
    row.removeFromLeft (12);

    for (auto& slot : trackers)
        slot.button.setBounds (row.removeFromLeft (74));

    handsLabel.setBounds (row.removeFromLeft (90));
    handsBox.setBounds (row.removeFromLeft (60));
    row.removeFromLeft (12);
    mirrorButton.setBounds (row.removeFromLeft (90));

    area.removeFromTop (6);
    row = area.removeFromTop (26);
    hostLabel.setBounds (row.removeFromLeft (70));
    hostEditor.setBounds (row.removeFromLeft (140));
    portLabel.setBounds (row.removeFromLeft (50));
    portEditor.setBounds (row.removeFromLeft (60));
    formatLabel.setBounds (row.removeFromLeft (70));
    formatBox.setBounds (row.removeFromLeft (150));
    smoothingLabel.setBounds (row.removeFromLeft (95));
    smoothingSlider.setBounds (row.removeFromLeft (150));

    row = area.removeFromBottom (30).withTrimmedTop (4);
    panelButton.setBounds (row.removeFromRight (180));
    statusLabel.setBounds (row);
    area.removeFromTop (8);

    if (oscPanel.isVisible())
        oscPanel.setBounds (area.removeFromRight (320).withTrimmedLeft (8));

    cameraView.setBounds (area);
}
