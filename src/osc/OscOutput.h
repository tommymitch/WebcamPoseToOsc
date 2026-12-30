#pragma once

#include "OscItems.h"
#include "tracking/Types.h"

#include <juce_osc/juce_osc.h>

#include <vector>

namespace wpo
{

/** Sends tracking results as OSC over UDP. The README documents the messages.
    All functions can be called from any thread. */
class OscOutput
{
public:
    enum class Format
    {
        standard,      // /hand/left/..., /hand/right/...
        mediapipe2osc  // /left and /right, as the original mediapipe2osc sent hands
    };

    /** Returns false if the socket could not be opened. */
    bool connect (const juce::String& host, int port);

    void setFormat (Format newFormat);

    /** Chooses the messages to send. In the mediapipe2osc format it does not affect hands. */
    void setSelection (const OscSelection& newSelection);

    /** Flips x, so that it follows a mirror image. */
    void setMirrored (bool shouldBeMirrored);

    /** Returns false if anything could not be sent. */
    bool send (const TrackingResult& result);

    static std::vector<juce::OSCMessage> makeMessages (const TrackingResult& result, Format format, bool mirrored,
                                                      const OscSelection& selection = {});

private:
    juce::CriticalSection lock;
    juce::OSCSender sender;
    bool connected = false;
    Format format = Format::standard;
    bool mirrored = true;
    OscSelection selection;
};

}  // namespace wpo
