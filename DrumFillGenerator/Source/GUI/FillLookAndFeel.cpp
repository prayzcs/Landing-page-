/*
  ==============================================================================

    FillLookAndFeel.cpp

  ==============================================================================
*/

#include "FillLookAndFeel.h"

namespace dfg::gui
{

void drawNeonPanel (juce::Graphics& g, juce::Rectangle<float> bounds,
                    juce::Colour accent, float cornerSize, float glowStrength)
{
    g.setColour (col::panel);
    g.fillRoundedRectangle (bounds, cornerSize);

    // A couple of expanding translucent outlines fake the neon bloom cheaply.
    for (int i = 3; i >= 1; --i)
    {
        const float inset = static_cast<float> (i) * 0.9f;
        g.setColour (accent.withAlpha (glowStrength * 0.16f / static_cast<float> (i)));
        g.drawRoundedRectangle (bounds.expanded (inset), cornerSize + inset, 1.4f);
    }

    g.setColour (accent.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerSize, 1.0f);
}

//==============================================================================
FillLookAndFeel::FillLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::background);
    setColour (juce::Label::textColourId,                 col::text);
    setColour (juce::Slider::textBoxTextColourId,         col::text);
    setColour (juce::Slider::textBoxBackgroundColourId,   col::panelDark);
    setColour (juce::Slider::textBoxOutlineColourId,      col::grid);
    setColour (juce::Slider::rotarySliderFillColourId,    col::cyan);
    setColour (juce::Slider::thumbColourId,               col::cyan);
    setColour (juce::TextButton::buttonColourId,          col::panel);
    setColour (juce::TextButton::textColourOffId,         col::textDim);
    setColour (juce::TextButton::textColourOnId,          col::background);
    setColour (juce::ComboBox::backgroundColourId,        col::panelDark);
    setColour (juce::ComboBox::textColourId,              col::text);
    setColour (juce::ComboBox::outlineColourId,           col::grid);
    setColour (juce::ComboBox::arrowColourId,             col::cyan);
    setColour (juce::PopupMenu::backgroundColourId,       col::panelDark);
    setColour (juce::PopupMenu::textColourId,             col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::cyan.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId,  col::cyan);
    setColour (juce::ScrollBar::thumbColourId,            col::cyan.withAlpha (0.5f));
    setColour (juce::TooltipWindow::backgroundColourId,   col::panelDark);
    setColour (juce::TooltipWindow::textColourId,         col::text);
    setColour (juce::TextEditor::backgroundColourId,      col::panelDark);
    setColour (juce::TextEditor::textColourId,            col::text);
    setColour (juce::TextEditor::outlineColourId,         col::grid);
    setColour (juce::TextEditor::highlightColourId,       col::cyan.withAlpha (0.3f));
    setColour (juce::ListBox::backgroundColourId,         col::panelDark);
    setColour (juce::ListBox::textColourId,               col::text);
}

//==============================================================================
void FillLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float centreX = bounds.getCentreX();
    const float centreY = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float lineWidth = juce::jmax (2.5f, radius * 0.14f);
    const float arcRadius = radius - lineWidth * 0.5f;

    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    juce::Path track;
    track.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (col::inactive);
    g.strokePath (track, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    if (sliderPos > 0.0f)
    {
        juce::Path value;
        value.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                             rotaryStartAngle, angle, true);

        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (lineWidth * 2.2f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    juce::Point<float> thumb (centreX + arcRadius * std::cos (angle - juce::MathConstants<float>::halfPi),
                              centreY + arcRadius * std::sin (angle - juce::MathConstants<float>::halfPi));

    g.setColour (accent);
    g.fillEllipse (juce::Rectangle<float> (lineWidth * 1.15f, lineWidth * 1.15f).withCentre (thumb));

    g.setColour (col::panelDark);
    g.fillEllipse (bounds.reduced (lineWidth * 1.8f));
}

//==============================================================================
void FillLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float, float,
                                        juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const auto accent = slider.findColour (juce::Slider::thumbColourId);
    const bool vertical = style == juce::Slider::LinearVertical
                       || style == juce::Slider::LinearBarVertical;

    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();

    if (vertical)
    {
        const float trackWidth = juce::jmin (8.0f, bounds.getWidth() * 0.35f);
        auto track = bounds.withSizeKeepingCentre (trackWidth, bounds.getHeight());

        g.setColour (col::panelDark);
        g.fillRoundedRectangle (track, trackWidth * 0.5f);

        auto filled = track.withTop (sliderPos);
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (filled.expanded (2.0f, 0.0f), trackWidth * 0.5f);
        g.setColour (accent);
        g.fillRoundedRectangle (filled, trackWidth * 0.5f);

        g.setColour (col::text);
        g.fillRoundedRectangle (juce::Rectangle<float> (bounds.getWidth(), 5.0f)
                                    .withCentre ({ bounds.getCentreX(), sliderPos }), 2.5f);
    }
    else
    {
        const float trackHeight = juce::jmin (10.0f, bounds.getHeight() * 0.45f);
        auto track = bounds.withSizeKeepingCentre (bounds.getWidth(), trackHeight);

        g.setColour (col::panelDark);
        g.fillRoundedRectangle (track, trackHeight * 0.5f);

        auto filled = track.withRight (sliderPos);

        // Glow, then the solid bar - the "big slider" identity of the panel.
        g.setColour (accent.withAlpha (0.22f));
        g.fillRoundedRectangle (filled.expanded (0.0f, 3.0f), trackHeight * 0.6f);
        g.setColour (accent);
        g.fillRoundedRectangle (filled, trackHeight * 0.5f);

        const float thumbSize = trackHeight + 8.0f;
        auto thumb = juce::Rectangle<float> (thumbSize, thumbSize)
                         .withCentre ({ sliderPos, track.getCentreY() });

        g.setColour (accent.withAlpha (0.3f));
        g.fillEllipse (thumb.expanded (3.0f));
        g.setColour (col::text);
        g.fillEllipse (thumb);
        g.setColour (accent);
        g.fillEllipse (thumb.reduced (thumbSize * 0.3f));
    }
}

//==============================================================================
void FillLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    juce::Colour accent = backgroundColour;

    if (accent == col::panel)
        accent = col::cyan;

    if (on || shouldDrawButtonAsDown)
    {
        g.setColour (accent.withAlpha (shouldDrawButtonAsDown ? 0.95f : 0.85f));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (accent.withAlpha (0.35f));
        g.drawRoundedRectangle (bounds.expanded (1.5f), 4.5f, 1.4f);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? col::panel.brighter (0.25f) : col::panel);
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (accent.withAlpha (shouldDrawButtonAsHighlighted ? 0.8f : 0.4f));
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
    }
}

void FillLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                      bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    const bool on = button.getToggleState() || shouldDrawButtonAsDown;

    juce::Colour accent = button.findColour (juce::TextButton::buttonColourId);

    if (accent == col::panel)
        accent = col::cyan;

    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (on ? col::background
                    : (shouldDrawButtonAsHighlighted ? accent : col::text.withAlpha (0.82f)));

    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (4, 0),
                      juce::Justification::centred, 2);
}

//==============================================================================
void FillLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                        bool shouldDrawButtonAsHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    const float boxSize = juce::jmin (16.0f, bounds.getHeight() - 2.0f);
    auto box = juce::Rectangle<float> (boxSize, boxSize)
                   .withCentre ({ bounds.getX() + boxSize * 0.5f + 2.0f, bounds.getCentreY() });

    const auto accent = button.findColour (juce::ToggleButton::tickColourId);

    g.setColour (col::panelDark);
    g.fillRoundedRectangle (box, 2.5f);

    if (button.getToggleState())
    {
        g.setColour (accent.withAlpha (0.3f));
        g.fillRoundedRectangle (box.expanded (2.0f), 3.5f);
        g.setColour (accent);
        g.fillRoundedRectangle (box.reduced (3.0f), 1.5f);
    }

    g.setColour (accent.withAlpha (button.getToggleState() ? 0.9f
                                                          : (shouldDrawButtonAsHighlighted ? 0.7f : 0.35f)));
    g.drawRoundedRectangle (box, 2.5f, 1.0f);

    g.setColour (button.getToggleState() ? col::text : col::textDim);
    g.setFont (font (12.0f));
    g.drawFittedText (button.getButtonText(),
                      bounds.withTrimmedLeft (boxSize + 9.0f).toNearestInt(),
                      juce::Justification::centredLeft, 1);
}

//==============================================================================
void FillLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);

    g.setColour (col::panelDark);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (box.isMouseOver() ? col::cyan.withAlpha (0.7f) : col::grid);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    juce::Path arrow;
    const float cx = bounds.getRight() - 13.0f;
    const float cy = bounds.getCentreY();
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
    arrow.lineTo (cx, cy + 3.0f);
    arrow.lineTo (cx + 4.0f, cy - 2.0f);

    g.setColour (col::cyan);
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void FillLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 26, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
juce::Font FillLookAndFeel::getLabelFont (juce::Label& label)
{
    return font (juce::jlimit (11.0f, 16.0f, static_cast<float> (label.getHeight()) * 0.7f));
}

juce::Font FillLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (13.0f); }

juce::Font FillLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return font (juce::jlimit (10.0f, 14.0f, static_cast<float> (buttonHeight) * 0.42f), true);
}

juce::Font FillLookAndFeel::getPopupMenuFont() { return font (13.0f); }

void FillLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (col::panelDark);
    g.setColour (col::cyan.withAlpha (0.35f));
    g.drawRect (0, 0, width, height, 1);
}

} // namespace dfg::gui
