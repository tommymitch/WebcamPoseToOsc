#include "Style.h"

#include "AppAssets.h"

const juce::Colour Style::charcoal { 0xff3d3b3e }, Style::darkCharcoal { 0xff232124 }, Style::grey { 0xff4a474b },
    Style::outline { 0xff6b666c }, Style::paleGrey { 0xffd5cfd6 }, Style::pink { 0xfff5c4c4 };

const juce::Colour Style::leftHand { 0xff93c2dc }, Style::rightHand { 0xfff9b876 }, Style::body { 0xffa7c88a }, Style::face { 0xfff2aad5 };

Style::Style()
    : LookAndFeel_V4 (ColourScheme { charcoal, grey, grey, outline, juce::Colours::white, outline, charcoal, pink, juce::Colours::white })
{
    setDefaultSansSerifTypeface (juce::Typeface::createSystemTypefaceFor (AppAssets::QuestrialRegular_ttf, AppAssets::QuestrialRegular_ttfSize));

    setColour (juce::TextButton::textColourOffId, pink);
    setColour (juce::TextButton::textColourOnId, charcoal);
    setColour (juce::ComboBox::arrowColourId, paleGrey);
    setColour (juce::TextEditor::focusedOutlineColourId, pink);
    setColour (juce::TextEditor::highlightColourId, pink);
    setColour (juce::CaretComponent::caretColourId, pink);
    setColour (juce::ScrollBar::thumbColourId, outline);
}

/** An outline, filled while the button is switched on. */
void Style::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool isHighlighted, bool isDown)
{
    const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
    const auto colour = pink.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.4f);

    if (button.getToggleState())
        g.setColour (colour);
    else
        g.setColour (colour.withMultipliedAlpha (isDown ? 0.25f : isHighlighted ? 0.12f : 0.0f));

    g.fillRoundedRectangle (area, cornerSize);
    g.setColour (colour);
    g.drawRoundedRectangle (area, cornerSize, button.hasKeyboardFocus (false) ? 2.0f : 1.0f);
}

void Style::drawTickBox (juce::Graphics& g, juce::Component&, float x, float y, float width, float height,
                         bool isTicked, bool isEnabled, bool isHighlighted, bool)
{
    const auto box = juce::Rectangle<float> (x, y, width, height).reduced (0.5f);
    const float opacity = isEnabled ? 1.0f : 0.4f;

    if (! isTicked)
    {
        g.setColour (grey.withMultipliedAlpha (opacity));
        g.fillRoundedRectangle (box, cornerSize);
        g.setColour ((isHighlighted ? pink : paleGrey).withMultipliedAlpha (opacity));
        g.drawRoundedRectangle (box, cornerSize, 1.0f);
        return;
    }

    g.setColour (pink.withMultipliedAlpha (opacity));
    g.fillRoundedRectangle (box, cornerSize);

    const auto tick = getTickShape (0.75f);
    g.setColour (charcoal);
    g.fillPath (tick, tick.getTransformToScaleToFit (box.reduced (width * 0.2f), true));
}

void Style::fillTextEditorBackground (juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    g.fillAll (charcoal);
    g.setColour (editor.findColour (juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle (juce::Rectangle<int> (width, height).toFloat().reduced (0.5f), cornerSize);
}

void Style::drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    const bool isFocused = editor.hasKeyboardFocus (true) && ! editor.isReadOnly();
    g.setColour (editor.findColour (isFocused ? juce::TextEditor::focusedOutlineColourId : juce::TextEditor::outlineColourId));
    g.drawRoundedRectangle (juce::Rectangle<int> (width, height).toFloat().reduced (0.5f), cornerSize, 1.0f);
}

int Style::getSliderThumbRadius (juce::Slider&)
{
    return 1;
}

/** A bar that fills up, with a thin line at the end. */
void Style::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float position, float minPosition, float maxPosition,
                              juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, position, minPosition, maxPosition, style, slider);
        return;
    }

    const auto bar = juce::Rectangle<int> (x, y, width, height).toFloat().withSizeKeepingCentre ((float) width, 12.0f);
    juce::Path shape;
    shape.addRoundedRectangle (bar, cornerSize);

    const juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (shape);
    g.setColour (outline);
    g.fillRect (bar);
    g.setColour (pink);
    g.fillRect (bar.withRight (position));
    g.setColour (juce::Colours::white);
    g.fillRect (juce::Rectangle<float> (2.0f, bar.getHeight()).withCentre ({ position, bar.getCentreY() }));
}
