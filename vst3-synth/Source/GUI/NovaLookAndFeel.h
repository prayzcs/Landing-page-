#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// A minimal dark look-and-feel: flat rotary knobs with a single accent
// colour arc, no bevels/gradients/skeuomorphism -- kept intentionally
// plain so the GUI stays readable at a glance.
class NovaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NovaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                            juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPos, float minSliderPos, float maxSliderPos,
                            juce::Slider::SliderStyle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                        int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    juce::Font getLabelFont (juce::Label&) override;

    static const juce::Colour background;
    static const juce::Colour panel;
    static const juce::Colour accent;
    static const juce::Colour accentDim;
    static const juce::Colour text;
};
