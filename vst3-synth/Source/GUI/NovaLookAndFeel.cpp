#include "NovaLookAndFeel.h"

const juce::Colour NovaLookAndFeel::background { 0xff14181d };
const juce::Colour NovaLookAndFeel::panel      { 0xff1c222a };
const juce::Colour NovaLookAndFeel::accent     { 0xff33e0c9 };
const juce::Colour NovaLookAndFeel::accentDim  { 0xff1f7a6c };
const juce::Colour NovaLookAndFeel::text       { 0xffe7edf2 };

NovaLookAndFeel::NovaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, panel.brighter (0.15f));
    setColour (juce::Slider::thumbColourId, accent);
    setColour (juce::Slider::trackColourId, accent);
    setColour (juce::Slider::backgroundColourId, panel);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, panel.brighter (0.2f));
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, accentDim);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, text);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentDim);
    setColour (juce::GroupComponent::outlineColourId, panel.brighter (0.25f));
    setColour (juce::GroupComponent::textColourId, accent);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, accent);
    setColour (juce::ToggleButton::tickDisabledColourId, panel.brighter (0.3f));
}

void NovaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (diameter, diameter);
    const auto radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto lineWidth = juce::jmax (2.0f, radius * 0.16f);

    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - lineWidth, radius - lineWidth,
                          0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.strokePath (track, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (! slider.isEnabled())
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId).withAlpha (0.3f));
    else
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - lineWidth, radius - lineWidth,
                          0.0f, rotaryStartAngle, angle, true);
    g.strokePath (value, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const auto pointerLength = radius - lineWidth - 2.0f;
    juce::Path pointer;
    pointer.startNewSubPath (centre.x, centre.y);
    pointer.lineTo (centre.x + pointerLength * std::sin (angle), centre.y - pointerLength * std::cos (angle));
    g.setColour (NovaLookAndFeel::text);
    g.strokePath (pointer, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (NovaLookAndFeel::accent.withAlpha (0.9f));
    g.fillEllipse (centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
}

void NovaLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float minSliderPos, float maxSliderPos,
                                         juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const bool horizontal = style == juce::Slider::LinearHorizontal;
    auto trackBounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
    const float thickness = 4.0f;
    auto track = horizontal
        ? trackBounds.withSizeKeepingCentre (trackBounds.getWidth(), thickness)
        : trackBounds.withSizeKeepingCentre (thickness, trackBounds.getHeight());

    g.setColour (slider.findColour (juce::Slider::backgroundColourId));
    g.fillRoundedRectangle (track, thickness * 0.5f);

    g.setColour (slider.findColour (juce::Slider::trackColourId));
    if (horizontal)
        g.fillRoundedRectangle (track.withRight (sliderPos), thickness * 0.5f);
    else
        g.fillRoundedRectangle (track.withTop (sliderPos), thickness * 0.5f);

    const float thumbSize = 12.0f;
    juce::Point<float> thumbCentre = horizontal ? juce::Point<float> (sliderPos, trackBounds.getCentreY())
                                                 : juce::Point<float> (trackBounds.getCentreX(), sliderPos);
    g.setColour (slider.findColour (juce::Slider::thumbColourId));
    g.fillEllipse (juce::Rectangle<float> (thumbSize, thumbSize).withCentre (thumbCentre));
}

void NovaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0, 0, (float) width, (float) height);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    juce::Rectangle<int> arrowZone (buttonX, buttonY, buttonW, buttonH);
    juce::Path arrow;
    arrow.startNewSubPath ((float) arrowZone.getX() + 3.0f, (float) arrowZone.getCentreY() - 2.0f);
    arrow.lineTo ((float) arrowZone.getCentreX(), (float) arrowZone.getCentreY() + 3.0f);
    arrow.lineTo ((float) arrowZone.getRight() - 3.0f, (float) arrowZone.getCentreY() - 2.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void NovaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                             bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = backgroundColour;
    if (isDown)
        colour = colour.brighter (0.15f);
    else if (isHighlighted)
        colour = colour.brighter (0.08f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (colour.brighter (0.25f));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
}

juce::Font NovaLookAndFeel::getLabelFont (juce::Label& label)
{
    return label.getFont().withHeight (13.0f);
}
