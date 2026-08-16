/*
  ==============================================================================

    ParameterPanel.h
    The control surface: the two big Complexity / Intensity sliders, the
    humanisation knobs, fill length, transition, morphing and the multi-select
    drum focus chips.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "FillLookAndFeel.h"

namespace dfg::gui
{

class ParameterPanel : public juce::Component
{
public:
    explicit ParameterPanel (juce::AudioProcessorValueTreeState& state);
    ~ParameterPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Called whenever a control is moved, so the editor can re-generate. */
    std::function<void()> onSettingChanged;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void setupBigSlider (juce::Slider&, juce::Label&, const juce::String& name,
                         const juce::String& paramID, juce::Colour accent);
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name,
                    const juce::String& paramID, juce::Colour accent);
    void setupCombo (juce::ComboBox&, juce::Label&, const juce::String& name,
                     const juce::String& paramID, const juce::StringArray& items);
    void setupToggle (juce::ToggleButton&, const juce::String& name,
                      const juce::String& paramID, juce::Colour accent);

    juce::AudioProcessorValueTreeState& apvts;

    juce::Slider complexitySlider, intensitySlider;
    juce::Label  complexityLabel, intensityLabel;

    juce::Slider velRandomKnob, swingKnob, jitterKnob, velCurveKnob;
    juce::Label  velRandomLabel, swingLabel, jitterLabel, velCurveLabel;

    juce::ComboBox lengthBox, transitionBox, autoTriggerBox, morphTypeBox;
    juce::Label    lengthLabel, transitionLabel, autoTriggerLabel, morphTypeLabel;

    juce::Slider crossfadeSlider, morphAmountSlider;
    juce::Label  crossfadeLabel, morphAmountLabel;

    juce::ToggleButton morphOnButton, landingButton, followGrooveButton, matchLengthButton;

    juce::OwnedArray<juce::TextButton> focusButtons;

    juce::OwnedArray<SliderAttachment> sliderAttachments;
    juce::OwnedArray<ComboAttachment>  comboAttachments;
    juce::OwnedArray<ButtonAttachment> buttonAttachments;

    juce::Rectangle<int> focusRow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParameterPanel)
};

} // namespace dfg::gui
