/*
  ==============================================================================

    TemplateSelector.h
    The prominent row of template buttons at the top of the plugin, one colour
    per fill type, with the selected template's description underneath.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "FillLookAndFeel.h"

namespace dfg::gui
{

class TemplateSelector : public juce::Component
{
public:
    TemplateSelector (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID);
    ~TemplateSelector() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Pulls the current selection back out of the parameter. */
    void refresh();

    /** Called when the user picks a template (the editor regenerates on this). */
    std::function<void (int)> onTemplateChosen;

private:
    class TemplateButton : public juce::Button
    {
    public:
        TemplateButton (int typeIndex);

        void paintButton (juce::Graphics&, bool highlighted, bool down) override;

        int type = 0;
        float glow = 0.0f;
    };

    void select (int index, bool notify);

    juce::AudioProcessorValueTreeState& apvts;
    juce::String paramID;
    juce::OwnedArray<TemplateButton> buttons;
    int selected = 0;
    int hovered = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TemplateSelector)
};

} // namespace dfg::gui
