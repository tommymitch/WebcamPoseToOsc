#include "MainComponent.h"

class WebcamPoseToOscApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override
    {
        juce::PropertiesFile::Options options;
        options.applicationName = getApplicationName();
        options.filenameSuffix = "settings";
        options.folderName = getApplicationName();
        options.osxLibrarySubFolder = "Application Support";
        settings.setStorageParameters (options);

        window = std::make_unique<MainWindow> (getApplicationName(), *settings.getUserSettings());
    }

    void shutdown() override
    {
        window.reset();
        settings.closeFiles();
    }

    void systemRequestedQuit() override { quit(); }

private:
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow (const juce::String& name, juce::PropertiesFile& settingsFile)
            : DocumentWindow (name, juce::Colours::darkgrey, allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent (settingsFile), true);
            setResizable (true, true);
            setResizeLimits (800, 480, 4000, 3000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    juce::ApplicationProperties settings;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (WebcamPoseToOscApplication)
