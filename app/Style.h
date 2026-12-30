#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** The mica lab look: charcoal and pink, small round corners, and the Questrial font. */
class Style final : public juce::LookAndFeel_V4
{
public:
    Style();

    static constexpr float cornerSize = 4.0f;

    static const juce::Colour charcoal, darkCharcoal, grey, outline, paleGrey, pink;

    // Over the camera image. Bright colours, tinted towards the pink.
    static const juce::Colour leftHand, rightHand, body, face;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool isHighlighted, bool isDown) override;
    void drawTickBox (juce::Graphics&, juce::Component&, float x, float y, float width, float height,
                      bool isTicked, bool isEnabled, bool isHighlighted, bool isDown) override;
    void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    int getSliderThumbRadius (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float position, float minPosition, float maxPosition,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};
