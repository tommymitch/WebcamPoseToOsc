#include "OscOutput.h"

#include <span>

namespace wpo
{

namespace
{
void addLandmarks (juce::OSCMessage& message, std::span<const Landmark> landmarks, bool mirrored)
{
    for (const auto& landmark : landmarks)
    {
        message.addFloat32 (mirrored ? 1.0f - landmark.x : landmark.x);
        message.addFloat32 (landmark.y);
        message.addFloat32 (landmark.z);
    }
}

juce::OSCMessage makeLandmarkMessage (const juce::String& address, std::span<const Landmark> landmarks, bool mirrored)
{
    juce::OSCMessage message { juce::OSCAddressPattern (address) };
    addLandmarks (message, landmarks, mirrored);
    return message;
}

juce::OSCMessage makeFloatMessage (const juce::String& address, std::span<const float> values)
{
    juce::OSCMessage message { juce::OSCAddressPattern (address) };

    for (const float value : values)
        message.addFloat32 (value);

    return message;
}

// Sent with every frame, as a single "lost" message could go missing.
juce::OSCMessage makePresentMessage (const juce::String& address, bool isPresent)
{
    return { juce::OSCAddressPattern (address), isPresent ? 1 : 0 };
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

    if (result.kind == TrackingKind::body)
    {
        messages.push_back (makePresentMessage ("/body/present", result.body.has_value()));

        if (result.body)
        {
            messages.push_back (makeLandmarkMessage ("/body/landmarks", result.body->landmarks, mirrored));
            messages.push_back (makeFloatMessage ("/body/visibility", result.body->visibility));
        }

        return messages;
    }

    if (result.kind == TrackingKind::face)
    {
        messages.push_back (makePresentMessage ("/face/present", result.face.has_value()));

        if (result.face)
        {
            messages.push_back (makeLandmarkMessage ("/face/landmarks", result.face->landmarks, mirrored));
            messages.push_back (makeFloatMessage ("/face/expressions", result.face->expressions));
        }

        return messages;
    }

    if (format == Format::mediapipe2osc)
    {
        for (const auto& hand : result.hands)
            messages.push_back (makeLandmarkMessage (hand.isRight ? "/right" : "/left", hand.landmarks, mirrored));

        return messages;
    }

    for (const bool isRight : { false, true })
    {
        const juce::String address (isRight ? "/hand/right" : "/hand/left");
        const TrackedHand* best = nullptr;  // one per side, if two look the same

        for (const auto& hand : result.hands)
            if (hand.isRight == isRight && (best == nullptr || hand.confidence > best->confidence))
                best = &hand;

        messages.push_back (makePresentMessage (address + "/present", best != nullptr));

        if (best == nullptr)
            continue;

        messages.push_back (makeLandmarkMessage (address + "/landmarks", best->landmarks, mirrored));
        messages.emplace_back (juce::OSCAddressPattern (address + "/gesture"),
                               juce::String (best->gesture.empty() ? "None" : best->gesture),
                               best->gestureScore);
    }

    return messages;
}

}  // namespace wpo
