#include "OscOutput.h"

namespace wpo
{

namespace
{
void addLandmarks (juce::OSCMessage& message, const TrackedHand& hand, bool mirrored)
{
    for (const auto& landmark : hand.landmarks)
    {
        message.addFloat32 (mirrored ? 1.0f - landmark.x : landmark.x);
        message.addFloat32 (landmark.y);
        message.addFloat32 (landmark.z);
    }
}
}  // namespace

bool OscOutput::connect (const juce::String& host, int port)
{
    const juce::ScopedLock scopedLock (lock);
    sender.disconnect();
    connected = sender.connect (host, port);
    return connected;
}

void OscOutput::setFormat (Format newFormat)
{
    const juce::ScopedLock scopedLock (lock);
    format = newFormat;
}

void OscOutput::setMirrored (bool shouldBeMirrored)
{
    const juce::ScopedLock scopedLock (lock);
    mirrored = shouldBeMirrored;
}

bool OscOutput::send (const TrackingResult& result)
{
    const juce::ScopedLock scopedLock (lock);

    if (! connected)
        return false;

    bool ok = true;

    for (const auto& message : makeMessages (result, format, mirrored))
        ok = sender.send (message) && ok;

    return ok;
}

std::vector<juce::OSCMessage> OscOutput::makeMessages (const TrackingResult& result, Format format, bool mirrored)
{
    std::vector<juce::OSCMessage> messages;

    if (format == Format::mediapipe2osc)
    {
        for (const auto& hand : result.hands)
        {
            juce::OSCMessage message { juce::OSCAddressPattern (hand.isRight ? "/right" : "/left") };
            addLandmarks (message, hand, mirrored);
            messages.push_back (std::move (message));
        }

        return messages;
    }

    for (const bool isRight : { false, true })
    {
        const juce::String address (isRight ? "/hand/right" : "/hand/left");
        const TrackedHand* best = nullptr;  // one per side, if two look the same

        for (const auto& hand : result.hands)
            if (hand.isRight == isRight && (best == nullptr || hand.confidence > best->confidence))
                best = &hand;

        // Sent with every frame, as a single "lost" message could go missing.
        messages.emplace_back (juce::OSCAddressPattern (address + "/present"), best != nullptr ? 1 : 0);

        if (best == nullptr)
            continue;

        juce::OSCMessage landmarks { juce::OSCAddressPattern (address + "/landmarks") };
        addLandmarks (landmarks, *best, mirrored);
        messages.push_back (std::move (landmarks));
        messages.emplace_back (juce::OSCAddressPattern (address + "/gesture"),
                               juce::String (best->gesture.empty() ? "None" : best->gesture),
                               best->gestureScore);
    }

    return messages;
}

}  // namespace wpo
