#pragma once

#include "osc/OscItems.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** A searchable list for choosing which OSC messages to send. */
class OscPanel final : public juce::Component,
                       private juce::ListBoxModel
{
public:
    explicit OscPanel (const wpo::OscSelection& initialSelection);

    const wpo::OscSelection& getSelection() const { return selection; }

    /** Called when the user changes what is sent. */
    std::function<void (const wpo::OscSelection&)> onChange;

    /** Shows whether anything can be sent for this kind of tracking. */
    void setTrackingOn (wpo::TrackingKind, bool isOn);

    /** In the mediapipe2osc format, what is sent for hands can't be chosen. */
    void setHandsFixed (bool areFixed);

    void resized() override;

private:
    struct Row
    {
        wpo::OscItem::Group group;
        int item = -1;  // -1 for the heading of the group
    };

    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool isSelected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override { press (row); }
    void returnKeyPressed (int row) override { press (row); }
    juce::String getNameForRow (int row) override;

    void press (int row);
    void setSelection (const wpo::OscSelection&);
    void updateRows();
    bool isFixed (const Row&) const;
    juce::String describeGroup (wpo::OscItem::Group) const;

    wpo::OscSelection selection;
    std::vector<Row> rows;  // those on show
    std::array<bool, 5> isOpen {};
    std::array<bool, 3> isTrackingOn {};
    bool handsFixed = false;

    juce::TextEditor searchBox;
    juce::ListBox list { "OSC messages", this };
    juce::TextButton defaultsButton { "Defaults" }, noneButton { "Untick all" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OscPanel)
};
