#include "OscItems.h"

namespace wpo
{

namespace
{
using Group = OscItem::Group;
using Type = OscItem::Type;

struct NamedLandmark
{
    const char* name;
    const char* address;
    int index;
};

constexpr NamedLandmark bodyLandmarks[] {
    { "Nose", "nose", 0 },
    { "Left eye, inner corner", "left/eye_inner", 1 },
    { "Left eye", "left/eye", 2 },
    { "Left eye, outer corner", "left/eye_outer", 3 },
    { "Right eye, inner corner", "right/eye_inner", 4 },
    { "Right eye", "right/eye", 5 },
    { "Right eye, outer corner", "right/eye_outer", 6 },
    { "Left ear", "left/ear", 7 },
    { "Right ear", "right/ear", 8 },
    { "Left corner of the mouth", "left/mouth", 9 },
    { "Right corner of the mouth", "right/mouth", 10 },
    { "Left shoulder", "left/shoulder", 11 },
    { "Right shoulder", "right/shoulder", 12 },
    { "Left elbow", "left/elbow", 13 },
    { "Right elbow", "right/elbow", 14 },
    { "Left wrist", "left/wrist", 15 },
    { "Right wrist", "right/wrist", 16 },
    { "Left little finger", "left/pinky", 17 },
    { "Right little finger", "right/pinky", 18 },
    { "Left index finger", "left/index", 19 },
    { "Right index finger", "right/index", 20 },
    { "Left thumb", "left/thumb", 21 },
    { "Right thumb", "right/thumb", 22 },
    { "Left hip", "left/hip", 23 },
    { "Right hip", "right/hip", 24 },
    { "Left knee", "left/knee", 25 },
    { "Right knee", "right/knee", 26 },
    { "Left ankle", "left/ankle", 27 },
    { "Right ankle", "right/ankle", 28 },
    { "Left heel", "left/heel", 29 },
    { "Right heel", "right/heel", 30 },
    { "Left toes", "left/toes", 31 },
    { "Right toes", "right/toes", 32 },
};
static_assert (std::size (bodyLandmarks) == numBodyLandmarks);

constexpr NamedLandmark faceLandmarks[] {
    { "Forehead", "forehead", 10 },
    { "Tip of the nose", "nose", 4 },
    { "Chin", "chin", 152 },
    { "Upper lip", "lip/upper", 13 },
    { "Lower lip", "lip/lower", 14 },
    { "Left corner of the mouth", "left/mouth", 291 },
    { "Right corner of the mouth", "right/mouth", 61 },
    { "Left iris", "left/iris", 473 },
    { "Right iris", "right/iris", 468 },
    { "Left eye, inner corner", "left/eye_inner", 362 },
    { "Left eye, outer corner", "left/eye_outer", 263 },
    { "Right eye, inner corner", "right/eye_inner", 133 },
    { "Right eye, outer corner", "right/eye_outer", 33 },
};

void addHand (std::vector<OscItem>& items, Group group, const juce::String& address)
{
    items.push_back ({ group, Type::present, "Visible or not", address + "/present" });
    items.push_back ({ group, Type::landmarks, "All 21 landmarks", address + "/landmarks" });
    items.push_back ({ group, Type::gesture, "Gesture", address + "/gesture" });
    items.push_back ({ group, Type::landmark, "Wrist", address + "/wrist", 0 });

    struct Joint { const char* name; const char* address; };
    static constexpr Joint thumbJoints[] { { "base (CMC)", "cmc" }, { "knuckle (MCP)", "mcp" }, { "joint (IP)", "ip" }, { "tip", "tip" } };
    static constexpr Joint fingerJoints[] { { "knuckle (MCP)", "mcp" }, { "middle joint (PIP)", "pip" }, { "end joint (DIP)", "dip" }, { "tip", "tip" } };
    static constexpr Joint fingers[] { { "Thumb", "thumb" }, { "Index finger", "index" }, { "Middle finger", "middle" },
                                       { "Ring finger", "ring" }, { "Little finger", "pinky" } };
    int index = 1;

    for (const auto& finger : fingers)
        for (const auto& joint : index <= 4 ? thumbJoints : fingerJoints)
            items.push_back ({ group, Type::landmark, juce::String (finger.name) + " " + joint.name,
                               address + "/" + finger.address + "/" + joint.address, index++ });
}

/** "mouthSmileLeft" becomes "Mouth smile left". */
juce::String makeReadable (const juce::String& expression)
{
    juce::String name;

    for (const auto c : expression)
    {
        if (juce::CharacterFunctions::isUpperCase (c))
            name << ' ';

        name << juce::String::charToString (juce::CharacterFunctions::toLowerCase (c));
    }

    return name.substring (0, 1).toUpperCase() + name.substring (1);
}

std::vector<OscItem> makeItems()
{
    std::vector<OscItem> items;
    addHand (items, Group::leftHand, "/hand/left");
    addHand (items, Group::rightHand, "/hand/right");

    items.push_back ({ Group::body, Type::present, "Visible or not", "/body/present" });
    items.push_back ({ Group::body, Type::landmarks, "All 33 landmarks", "/body/landmarks" });
    items.push_back ({ Group::body, Type::visibility, "How visible each landmark is", "/body/visibility" });

    for (const auto& landmark : bodyLandmarks)
        items.push_back ({ Group::body, Type::landmark, landmark.name, juce::String ("/body/") + landmark.address, landmark.index });

    items.push_back ({ Group::face, Type::present, "Visible or not", "/face/present" });
    items.push_back ({ Group::face, Type::landmarks, "All 478 landmarks", "/face/landmarks" });

    for (const auto& landmark : faceLandmarks)
        items.push_back ({ Group::face, Type::landmark, landmark.name, juce::String ("/face/") + landmark.address, landmark.index });

    items.push_back ({ Group::expressions, Type::expressions, "All 52 expressions", "/face/expressions" });

    // The first one, _neutral, means nothing on its own.
    for (int i = 1; i < numExpressions; ++i)
    {
        const juce::String name (expressionNames[(size_t) i].data(), expressionNames[(size_t) i].size());
        items.push_back ({ Group::expressions, Type::expression, makeReadable (name), "/face/expression/" + name, i });
    }

    return items;
}
}  // namespace

TrackingKind OscItem::getKind() const
{
    switch (group)
    {
        case Group::leftHand:
        case Group::rightHand:   return TrackingKind::hands;
        case Group::body:        return TrackingKind::body;
        case Group::face:
        case Group::expressions: break;
    }

    return TrackingKind::face;
}

const std::vector<OscItem>& getOscItems()
{
    static const auto items = makeItems();
    return items;
}

OscSelection::OscSelection()
{
    for (const auto& item : getOscItems())
        chosen.push_back (item.isOnByDefault());
}

juce::String OscSelection::toString() const
{
    juce::StringArray addresses;

    for (size_t i = 0; i < chosen.size(); ++i)
        if (chosen[i])
            addresses.add (getOscItems()[i].address);

    return addresses.joinIntoString (" ");
}

OscSelection OscSelection::fromString (const juce::String& text)
{
    const auto addresses = juce::StringArray::fromTokens (text, " ", {});
    OscSelection selection;

    for (size_t i = 0; i < selection.chosen.size(); ++i)
        selection.chosen[i] = addresses.contains (getOscItems()[i].address);

    return selection;
}

}  // namespace wpo
