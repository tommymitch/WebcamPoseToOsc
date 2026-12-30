#pragma once

#include "tracking/Types.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace wpo
{

/** One message that can be sent, or not. */
struct OscItem
{
    enum class Group
    {
        leftHand,
        rightHand,
        body,
        face,
        expressions
    };

    enum class Type
    {
        present,      // int, sent even when nothing is visible
        landmarks,    // x, y, z of every landmark
        gesture,      // string and score
        visibility,   // one float for every body landmark
        expressions,  // all the expression values
        landmark,     // x, y, z of landmark `index`
        expression    // the value of expression `index`
    };

    Group group;
    Type type;
    juce::String name;  // for people
    juce::String address;
    int index = 0;

    /** Whether it is sent unless chosen otherwise: true for the messages about a whole. */
    bool isOnByDefault() const { return type != Type::landmark && type != Type::expression; }

    TrackingKind getKind() const;
};

/** Everything that can be sent in the standard format, in the order it is sent. */
const std::vector<OscItem>& getOscItems();

/** Which of getOscItems() to send. */
class OscSelection
{
public:
    /** The default choice. */
    OscSelection();

    bool contains (size_t item) const { return chosen[item]; }
    void set (size_t item, bool shouldBeSent) { chosen[item] = shouldBeSent; }
    void clear() { chosen.assign (chosen.size(), false); }

    /** The addresses, separated by spaces. Addresses that don't exist are ignored. */
    juce::String toString() const;
    static OscSelection fromString (const juce::String&);

private:
    std::vector<bool> chosen;
};

}  // namespace wpo
