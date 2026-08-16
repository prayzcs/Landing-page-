/*
  ==============================================================================

    TemplateSelector.cpp

  ==============================================================================
*/

#include "TemplateSelector.h"

namespace dfg::gui
{

//==============================================================================
TemplateSelector::TemplateButton::TemplateButton (int typeIndex)
    : juce::Button (templateSpec (typeIndex).name), type (typeIndex)
{
    setClickingTogglesState (false);
    setTooltip (juce::String (templateSpec (typeIndex).name) + " - "
                    + templateSpec (typeIndex).description);
}

void TemplateSelector::TemplateButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto accent = templateColour (type);
    auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    const bool on = getToggleState();

    if (on)
    {
        g.setColour (accent.withAlpha (0.18f));
        g.fillRoundedRectangle (bounds, 4.0f);

        for (int i = 3; i >= 1; --i)
        {
            g.setColour (accent.withAlpha (0.13f / static_cast<float> (i)));
            g.drawRoundedRectangle (bounds.expanded (static_cast<float> (i)),
                                    4.0f + static_cast<float> (i), 1.5f);
        }

        g.setColour (accent);
        g.drawRoundedRectangle (bounds, 4.0f, 1.8f);
    }
    else
    {
        g.setColour (down ? col::panel.brighter (0.3f)
                          : (highlighted ? col::panel.brighter (0.15f) : col::panelDark));
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (accent.withAlpha (highlighted ? 0.75f : 0.3f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
    }

    // Colour chip so the template hue is readable even when it is not selected.
    auto chip = bounds.removeFromTop (5.0f).reduced (bounds.getWidth() * 0.22f, 1.2f);
    g.setColour (accent.withAlpha (on ? 1.0f : 0.55f));
    g.fillRoundedRectangle (chip, 1.5f);

    g.setColour (on ? accent : col::text.withAlpha (highlighted ? 0.95f : 0.65f));
    g.setFont (font (11.5f, on));
    g.drawFittedText (juce::String (templateSpec (type).shortName),
                      bounds.toNearestInt(), juce::Justification::centred, 1);
}

//==============================================================================
TemplateSelector::TemplateSelector (juce::AudioProcessorValueTreeState& state,
                                    const juce::String& parameterID)
    : apvts (state), paramID (parameterID)
{
    for (int i = 0; i < kNumFillTypes; ++i)
    {
        auto* button = buttons.add (new TemplateButton (i));
        addAndMakeVisible (button);

        button->onClick = [this, i] { select (i, true); };
        button->onStateChange = [this, i, button]
        {
            const int newHover = button->isOver() ? i : (hovered == i ? -1 : hovered);

            if (newHover != hovered)
            {
                hovered = newHover;
                repaint();
            }
        };
    }

    refresh();
}

TemplateSelector::~TemplateSelector() = default;

void TemplateSelector::select (int index, bool notify)
{
    index = juce::jlimit (0, kNumFillTypes - 1, index);
    selected = index;

    for (auto* b : buttons)
        b->setToggleState (b->type == index, juce::dontSendNotification);

    if (notify)
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (index)));
            param->endChangeGesture();
        }

        if (onTemplateChosen != nullptr)
            onTemplateChosen (index);
    }

    repaint();
}

void TemplateSelector::refresh()
{
    if (auto* raw = apvts.getRawParameterValue (paramID))
    {
        const int value = juce::jlimit (0, kNumFillTypes - 1, static_cast<int> (raw->load()));

        if (value != selected)
            select (value, false);
    }
}

//==============================================================================
void TemplateSelector::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto strip = bounds.removeFromBottom (18.0f);

    const int described = hovered >= 0 ? hovered : selected;
    const auto& spec = templateSpec (described);

    g.setColour (templateColour (described).withAlpha (0.85f));
    g.setFont (font (11.0f, true));
    g.drawText (juce::String (spec.name).toUpperCase(),
                strip.removeFromLeft (150.0f).toNearestInt(),
                juce::Justification::centredLeft);

    g.setColour (col::textDim);
    g.setFont (font (11.0f));
    g.drawText (juce::String (spec.description), strip.toNearestInt(),
                juce::Justification::centredLeft);
}

void TemplateSelector::resized()
{
    auto bounds = getLocalBounds().withTrimmedBottom (20);
    const int count = buttons.size();

    if (count == 0)
        return;

    const float width = static_cast<float> (bounds.getWidth()) / static_cast<float> (count);

    for (int i = 0; i < count; ++i)
    {
        buttons[i]->setBounds (juce::Rectangle<float> (bounds.getX() + width * static_cast<float> (i),
                                                       static_cast<float> (bounds.getY()),
                                                       width, static_cast<float> (bounds.getHeight()))
                                   .toNearestInt());
    }
}

} // namespace dfg::gui
