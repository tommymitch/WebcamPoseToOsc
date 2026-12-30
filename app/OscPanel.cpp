#include "OscPanel.h"

using Group = wpo::OscItem::Group;

namespace
{
constexpr Group groups[] { Group::leftHand, Group::rightHand, Group::body, Group::face, Group::expressions };
const char* const groupNames[] { "Left hand", "Right hand", "Body", "Face", "Face expressions" };
}  // namespace

OscPanel::OscPanel (const wpo::OscSelection& initialSelection)
    : selection (initialSelection)
{
    searchBox.setTextToShowWhenEmpty ("Search, such as smile or index", juce::Colours::grey);
    searchBox.setTitle ("Search messages");
    searchBox.onTextChange = [this] { updateRows(); };
    searchBox.onEscapeKey = [this] { searchBox.clear(); };

    defaultsButton.setTooltip ("Send whole hands, body and face, and no single points");
    defaultsButton.onClick = [this] { setSelection ({}); };
    noneButton.onClick = [this]
    {
        wpo::OscSelection none;
        none.clear();
        setSelection (none);
    };

    list.setRowHeight (36);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);

    for (auto* component : std::initializer_list<juce::Component*> { &searchBox, &list, &defaultsButton, &noneButton })
        addAndMakeVisible (component);

    updateRows();
}

void OscPanel::setTrackingOn (wpo::TrackingKind kind, bool isOn)
{
    isTrackingOn[(size_t) kind] = isOn;
    list.repaint();
}

void OscPanel::setHandsFixed (bool areFixed)
{
    handsFixed = areFixed;
    list.repaint();
}

void OscPanel::setSelection (const wpo::OscSelection& newSelection)
{
    selection = newSelection;
    list.repaint();

    if (onChange != nullptr)
        onChange (selection);
}

/** Without a search, shows the groups that are open. With one, shows every match. */
void OscPanel::updateRows()
{
    const auto words = juce::StringArray::fromTokens (searchBox.getText(), " ", {});
    const bool isSearching = searchBox.getText().trim().isNotEmpty();
    const auto& items = wpo::getOscItems();
    rows.clear();

    for (const auto group : groups)
    {
        const auto heading = rows.size();
        rows.push_back ({ group });

        for (size_t i = 0; i < items.size(); ++i)
        {
            if (items[i].group != group)
                continue;

            const auto text = juce::String (groupNames[(int) group]) + " " + items[i].name + " " + items[i].address;
            const bool matches = std::all_of (words.begin(), words.end(), [&text] (const auto& word) { return text.containsIgnoreCase (word); });

            if (isSearching ? matches : isOpen[(size_t) group])
                rows.push_back ({ group, (int) i });
        }

        if (isSearching && rows.size() == heading + 1)
            rows.pop_back();
    }

    list.deselectAllRows();
    list.updateContent();
    list.repaint();
}

void OscPanel::press (int rowNumber)
{
    if (! juce::isPositiveAndBelow (rowNumber, (int) rows.size()))
        return;

    const auto row = rows[(size_t) rowNumber];

    if (row.item < 0)
    {
        if (searchBox.getText().trim().isEmpty())
        {
            isOpen[(size_t) row.group] = ! isOpen[(size_t) row.group];
            updateRows();
            list.selectRow (rowNumber);
        }
    }
    else if (! isFixed (row))
    {
        auto changed = selection;
        changed.set ((size_t) row.item, ! selection.contains ((size_t) row.item));
        setSelection (changed);
    }
}

bool OscPanel::isFixed (const Row& row) const
{
    return handsFixed && (row.group == Group::leftHand || row.group == Group::rightHand);
}

juce::String OscPanel::describeGroup (Group group) const
{
    const auto& items = wpo::getOscItems();
    int numChosen = 0;
    auto kind = wpo::TrackingKind::hands;

    for (size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].group == group)
        {
            numChosen += selection.contains (i) ? 1 : 0;
            kind = items[i].getKind();
        }
    }

    if (! isTrackingOn[(size_t) kind])
        return "tracking is off";

    if (isFixed ({ group }))
        return group == Group::leftHand ? "sent as /left" : "sent as /right";

    return numChosen == 0 ? juce::String ("nothing sent") : juce::String (numChosen) + " sent";
}

juce::String OscPanel::getNameForRow (int rowNumber)
{
    if (! juce::isPositiveAndBelow (rowNumber, (int) rows.size()))
        return {};

    const auto& row = rows[(size_t) rowNumber];

    if (row.item < 0)
        return juce::String (groupNames[(int) row.group]) + ", " + describeGroup (row.group);

    const auto& item = wpo::getOscItems()[(size_t) row.item];
    return item.name + ", " + item.address + (selection.contains ((size_t) row.item) ? ", sent" : ", not sent");
}

void OscPanel::paintListBoxItem (int rowNumber, juce::Graphics& g, int width, int height, bool isSelected)
{
    if (! juce::isPositiveAndBelow (rowNumber, (int) rows.size()))
        return;

    const auto& row = rows[(size_t) rowNumber];
    auto area = juce::Rectangle<int> (width, height);
    const auto textColour = findColour (juce::Label::textColourId);

    if (row.item < 0)
    {
        g.setColour (juce::Colours::white.withAlpha (isSelected ? 0.16f : 0.09f));
        g.fillRect (area.reduced (0, 1));

        const bool open = isOpen[(size_t) row.group] || searchBox.getText().trim().isNotEmpty();
        juce::Path arrow;
        arrow.addTriangle (0.0f, 0.0f, 1.0f, 0.5f, 0.0f, 1.0f);

        if (open)
            arrow.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi));

        g.setColour (textColour);
        g.fillPath (arrow, arrow.getTransformToScaleToFit (area.removeFromLeft (26).withSizeKeepingCentre (9, 9).toFloat(), true));
        area.removeFromRight (8);
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText (groupNames[(int) row.group], area, juce::Justification::centredLeft);
        g.setColour (textColour.withMultipliedAlpha (0.6f));
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (describeGroup (row.group), area, juce::Justification::centredRight);
        return;
    }

    if (isSelected)
        g.fillAll (juce::Colours::white.withAlpha (0.06f));

    const auto& item = wpo::getOscItems()[(size_t) row.item];
    const bool enabled = ! isFixed (row);
    const auto box = area.removeFromLeft (40).withTrimmedLeft (14).withSizeKeepingCentre (18, 18).toFloat();
    getLookAndFeel().drawTickBox (g, *this, box.getX(), box.getY(), box.getWidth(), box.getHeight(),
                                  selection.contains ((size_t) row.item), enabled, false, false);

    area.reduce (4, 2);
    g.setColour (textColour.withMultipliedAlpha (enabled ? 1.0f : 0.4f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (item.name, area.removeFromTop (area.getHeight() / 2), juce::Justification::centredLeft);
    g.setColour (textColour.withMultipliedAlpha (enabled ? 0.6f : 0.3f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (item.address, area, juce::Justification::centredLeft);
}

void OscPanel::resized()
{
    auto area = getLocalBounds();
    searchBox.setBounds (area.removeFromTop (26));
    auto buttons = area.removeFromBottom (26);
    defaultsButton.setBounds (buttons.removeFromLeft (buttons.getWidth() / 2).withTrimmedRight (3));
    noneButton.setBounds (buttons.withTrimmedLeft (3));
    list.setBounds (area.reduced (0, 6));
}
