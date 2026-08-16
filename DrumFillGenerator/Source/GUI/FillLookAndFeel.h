/*
  ==============================================================================

    FillLookAndFeel.h
    The dark / neon look shared with the Loop Generator:
      background #1a1a1a, cyan #00FFFF and orange #FF6600 accents,
      everything inactive sits in a muted grey.

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Core/DrumKit.h"
#include "../Core/FillTemplates.h"

namespace dfg::gui
{

namespace col
{
    const juce::Colour background { 0xff1a1a1a };
    const juce::Colour panel      { 0xff212125 };
    const juce::Colour panelDark  { 0xff141416 };
    const juce::Colour grid       { 0xff2b2b31 };
    const juce::Colour gridBeat   { 0xff3a3a42 };
    const juce::Colour inactive   { 0xff3a3a40 };
    const juce::Colour text       { 0xffe8e8ee };
    const juce::Colour textDim    { 0xff8b8b96 };
    const juce::Colour cyan       { 0xff00ffff };
    const juce::Colour orange     { 0xffff6600 };
    const juce::Colour danger     { 0xffff3355 };
}

/** Font helper - keeps us on the non-deprecated path on JUCE 8 while still
    compiling against JUCE 7.
*/
inline juce::Font font (float height, bool bold = false)
{
   #if JUCE_MAJOR_VERSION >= 8
    auto options = juce::FontOptions().withHeight (height);

    if (bold)
        options = options.withStyle ("Bold");

    return juce::Font (options);
   #else
    return juce::Font (height, bold ? juce::Font::bold : juce::Font::plain);
   #endif
}

inline juce::Colour fromRgb (uint32_t rgb)
{
    return juce::Colour (static_cast<juce::uint8> ((rgb >> 16) & 0xFF),
                         static_cast<juce::uint8> ((rgb >> 8) & 0xFF),
                         static_cast<juce::uint8> (rgb & 0xFF));
}

inline juce::Colour drumColour (int drum)      { return fromRgb (drumInfo (drum).colour); }
inline juce::Colour templateColour (int index) { return fromRgb (templateSpec (index).colour); }

/** Neon outline + soft inner glow, used all over the panel. */
void drawNeonPanel (juce::Graphics& g, juce::Rectangle<float> bounds,
                    juce::Colour accent, float cornerSize = 4.0f,
                    float glowStrength = 0.35f);

//==============================================================================
class FillLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FillLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
};

} // namespace dfg::gui
