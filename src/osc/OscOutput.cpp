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

void OscOutput::setSelection (const OscSelection& newSelection)
{
    const juce::ScopedLock scopedLock (lock);
    selection = newSelection;
}

bool OscOutput::send (const TrackingResult& result)
{
    const juce::ScopedLock scopedLock (lock);

    if (! connected)
        return false;

    bool ok = true;

    for (const auto& message : makeMessages (result, format, mirrored, selection))
        ok = sender.send (message) && ok;

    return ok;
}

std::vector<juce::OSCMessage> OscOutput::makeMessages (const TrackingResult& result, Format format, bool mirrored,
                                                       const OscSelection& selection)
{
    std::vector<juce::OSCMessage> messages;

    if (result.kind == TrackingKind::hands && format == Format::mediapipe2osc)
    {
        for (const auto& hand : result.hands)
            messages.push_back (makeLandmarkMessage (hand.isRight ? "/right" : "/left", hand.landmarks, mirrored));

        return messages;
    }

    const TrackedHand* hands[] { nullptr, nullptr };  // one per side, if two look the same

    for (const auto& hand : result.hands)
        if (auto*& best = hands[hand.isRight ? 1 : 0]; best == nullptr || hand.confidence > best->confidence)
            best = &hand;

    const auto& items = getOscItems();

    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& item = items[i];

        if (item.getKind() != result.kind || ! selection.contains (i))
            continue;

        const TrackedHand* hand = nullptr;
        std::span<const Landmark> landmarks;  // empty if not visible

        if (result.kind == TrackingKind::hands)
        {
            hand = hands[item.group == OscItem::Group::rightHand ? 1 : 0];

            if (hand != nullptr)
                landmarks = hand->landmarks;
        }
        else if (result.kind == TrackingKind::body && result.body)
        {
            landmarks = result.body->landmarks;
        }
        else if (result.kind == TrackingKind::face && result.face)
        {
            landmarks = result.face->landmarks;
        }

        if (item.type == OscItem::Type::present)
        {
            messages.push_back (makePresentMessage (item.address, ! landmarks.empty()));
            continue;
        }

        if (landmarks.empty())
            continue;

        const auto index = (size_t) item.index;

        switch (item.type)
        {
            case OscItem::Type::present:
                break;
            case OscItem::Type::landmarks:
                messages.push_back (makeLandmarkMessage (item.address, landmarks, mirrored));
                break;
            case OscItem::Type::landmark:
                messages.push_back (makeLandmarkMessage (item.address, landmarks.subspan (index, 1), mirrored));
                break;
            case OscItem::Type::gesture:
                messages.emplace_back (juce::OSCAddressPattern (item.address),
                                       juce::String (hand->gesture.empty() ? "None" : hand->gesture), hand->gestureScore);
                break;
            case OscItem::Type::visibility:
                messages.push_back (makeFloatMessage (item.address, result.body->visibility));
                break;
            case OscItem::Type::expressions:
                messages.push_back (makeFloatMessage (item.address, result.face->expressions));
                break;
            case OscItem::Type::expression:
                messages.push_back (makeFloatMessage (item.address, std::span (result.face->expressions).subspan (index, 1)));
                break;
        }
    }

    return messages;
}

}  // namespace wpo
