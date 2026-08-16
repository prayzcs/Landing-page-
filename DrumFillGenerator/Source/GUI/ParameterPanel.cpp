/*
  ==============================================================================

    ParameterPanel.cpp

  ==============================================================================
*/

#include "ParameterPanel.h"

#include "../Parameters.h"

namespace dfg::gui
{

ParameterPanel::ParameterPanel (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    setupBigSlider (complexitySlider, complexityLabel, "COMPLEXITY", params::complexityId, col::cyan);
    setupBigSlider (intensitySlider,  intensityLabel,  "INTENSITY",  params::intensityId,  col::orange);

    setupKnob (velRandomKnob, velRandomLabel, "VEL RANDOM", params::velRandomId, col::cyan);
    setupKnob (swingKnob,     swingLabel,     "SWING",      params::swingId,     col::orange);
    setupKnob (jitterKnob,    jitterLabel,    "JITTER",     params::jitterId,    col::cyan);
    setupKnob (velCurveKnob,  velCurveLabel,  "VEL CURVE",  params::velCurveId,  col::orange);

    setupCombo (lengthBox,      lengthLabel,      "FILL LENGTH", params::lengthId,      params::lengthNames());
    setupCombo (transitionBox,  transitionLabel,  "TRANSITION",  params::transitionId,  params::transitionNames());
    setupCombo (autoTriggerBox, autoTriggerLabel, "AUTO FILL",   params::autoTriggerId, params::autoTriggerNames());
    setupCombo (morphTypeBox,   morphTypeLabel,   "MORPH TO",    params::morphTypeId,   params::templateNames());

    setupBigSlider (crossfadeSlider,   crossfadeLabel,   "CROSSFADE",    params::crossfadeId,   col::orange);
    setupBigSlider (morphAmountSlider, morphAmountLabel, "MORPH AMOUNT", params::morphAmountId, col::cyan);

    setupToggle (morphOnButton,      "Fill Morphing",       params::morphOnId,       col::cyan);
    setupToggle (landingButton,      "Landing Hit",         params::landingId,       col::orange);
    setupToggle (followGrooveButton, "Follow Input Groove", params::followGrooveId,  col::cyan);
    setupToggle (matchLengthButton,  "Match Input Length",  params::matchLengthId,   col::cyan);

    //--------------------------------------------------------------------------
    // Drum Focus - a multi-select chip per channel.
    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        auto* button = focusButtons.add (new juce::TextButton (drumInfo (drum).shortName));
        button->setClickingTogglesState (true);
        button->setColour (juce::TextButton::buttonColourId, drumColour (drum));
        button->setColour (juce::TextButton::buttonOnColourId, drumColour (drum));
        button->setTooltip (juce::String (drumInfo (drum).name)
                                + " - include this channel in generated fills");
        button->onClick = [this] { if (onSettingChanged != nullptr) onSettingChanged(); };
        addAndMakeVisible (button);

        buttonAttachments.add (new ButtonAttachment (apvts, params::focusId (drum), *button));
    }
}

ParameterPanel::~ParameterPanel() = default;

//==============================================================================
void ParameterPanel::setupBigSlider (juce::Slider& slider, juce::Label& label,
                                     const juce::String& name, const juce::String& paramID,
                                     juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
    slider.setColour (juce::Slider::thumbColourId, accent);
    slider.setColour (juce::Slider::textBoxTextColourId, accent);
    slider.onValueChange = [this] { if (onSettingChanged != nullptr) onSettingChanged(); };
    addAndMakeVisible (slider);

    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, col::textDim);
    label.setFont (font (10.5f, true));
    addAndMakeVisible (label);

    sliderAttachments.add (new SliderAttachment (apvts, paramID, slider));
}

void ParameterPanel::setupKnob (juce::Slider& slider, juce::Label& label,
                                const juce::String& name, const juce::String& paramID,
                                juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 54, 15);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxTextColourId, col::text);
    slider.onValueChange = [this] { if (onSettingChanged != nullptr) onSettingChanged(); };
    addAndMakeVisible (slider);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, col::textDim);
    label.setFont (font (9.5f, true));
    addAndMakeVisible (label);

    sliderAttachments.add (new SliderAttachment (apvts, paramID, slider));
}

void ParameterPanel::setupCombo (juce::ComboBox& box, juce::Label& label,
                                 const juce::String& name, const juce::String& paramID,
                                 const juce::StringArray& items)
{
    box.addItemList (items, 1);
    box.onChange = [this] { if (onSettingChanged != nullptr) onSettingChanged(); };
    addAndMakeVisible (box);

    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, col::textDim);
    label.setFont (font (9.5f, true));
    addAndMakeVisible (label);

    comboAttachments.add (new ComboAttachment (apvts, paramID, box));
}

void ParameterPanel::setupToggle (juce::ToggleButton& button, const juce::String& name,
                                  const juce::String& paramID, juce::Colour accent)
{
    button.setButtonText (name);
    button.setColour (juce::ToggleButton::tickColourId, accent);
    button.onClick = [this] { if (onSettingChanged != nullptr) onSettingChanged(); };
    addAndMakeVisible (button);

    buttonAttachments.add (new ButtonAttachment (apvts, paramID, button));
}

//==============================================================================
void ParameterPanel::paint (juce::Graphics& g)
{
    drawNeonPanel (g, getLocalBounds().toFloat().reduced (1.0f), col::cyan, 4.0f, 0.25f);

    g.setColour (col::textDim);
    g.setFont (font (10.0f, true));
    g.drawText ("DRUM FOCUS", focusRow.withY (focusRow.getY() - 13).withHeight (12),
                juce::Justification::centredLeft);
}

void ParameterPanel::resized()
{
    auto bounds = getLocalBounds().reduced (10, 8);

    //--------------------------------------------------------------------------
    // The two headline sliders.
    auto bigRow = bounds.removeFromTop (46);
    auto complexityArea = bigRow.removeFromLeft (bigRow.getWidth() / 2).reduced (2, 0);
    auto intensityArea = bigRow.reduced (2, 0);

    complexityLabel.setBounds (complexityArea.removeFromTop (14));
    complexitySlider.setBounds (complexityArea);
    intensityLabel.setBounds (intensityArea.removeFromTop (14));
    intensitySlider.setBounds (intensityArea);

    bounds.removeFromTop (6);

    //--------------------------------------------------------------------------
    // Humanisation knobs.
    auto knobRow = bounds.removeFromTop (66);
    juce::Slider* knobs[] = { &velRandomKnob, &swingKnob, &jitterKnob, &velCurveKnob };
    juce::Label*  knobLabels[] = { &velRandomLabel, &swingLabel, &jitterLabel, &velCurveLabel };

    const int knobWidth = knobRow.getWidth() / 4;

    for (int i = 0; i < 4; ++i)
    {
        auto cell = knobRow.removeFromLeft (knobWidth).reduced (3, 0);
        knobLabels[i]->setBounds (cell.removeFromTop (12));
        knobs[i]->setBounds (cell);
    }

    bounds.removeFromTop (4);

    //--------------------------------------------------------------------------
    // Length / transition / auto trigger.
    auto comboRow = bounds.removeFromTop (34);
    const int comboWidth = comboRow.getWidth() / 4;

    auto placeCombo = [&comboRow, comboWidth] (juce::Label& label, juce::ComboBox& box)
    {
        auto cell = comboRow.removeFromLeft (comboWidth).reduced (3, 0);
        label.setBounds (cell.removeFromTop (12));
        box.setBounds (cell.reduced (0, 1));
    };

    placeCombo (lengthLabel, lengthBox);
    placeCombo (transitionLabel, transitionBox);
    placeCombo (autoTriggerLabel, autoTriggerBox);

    auto crossfadeCell = comboRow.reduced (3, 0);
    crossfadeLabel.setBounds (crossfadeCell.removeFromTop (12));
    crossfadeSlider.setBounds (crossfadeCell.reduced (0, 1));

    bounds.removeFromTop (6);

    //--------------------------------------------------------------------------
    // Morphing.
    auto morphRow = bounds.removeFromTop (34);
    morphOnButton.setBounds (morphRow.removeFromLeft (120).reduced (0, 8));

    auto morphTypeCell = morphRow.removeFromLeft (150).reduced (3, 0);
    morphTypeLabel.setBounds (morphTypeCell.removeFromTop (12));
    morphTypeBox.setBounds (morphTypeCell.reduced (0, 1));

    auto morphAmountCell = morphRow.reduced (3, 0);
    morphAmountLabel.setBounds (morphAmountCell.removeFromTop (12));
    morphAmountSlider.setBounds (morphAmountCell.reduced (0, 1));

    bounds.removeFromTop (4);

    //--------------------------------------------------------------------------
    // Context toggles.
    auto toggleRow = bounds.removeFromTop (22);
    followGrooveButton.setBounds (toggleRow.removeFromLeft (165));
    matchLengthButton.setBounds (toggleRow.removeFromLeft (160));
    landingButton.setBounds (toggleRow.removeFromLeft (120));

    bounds.removeFromTop (14);

    //--------------------------------------------------------------------------
    // Drum focus chips.
    focusRow = bounds.removeFromTop (24);
    auto chips = focusRow;
    const int chipWidth = chips.getWidth() / juce::jmax (1, focusButtons.size());

    for (auto* button : focusButtons)
        button->setBounds (chips.removeFromLeft (chipWidth).reduced (2, 0));
}

} // namespace dfg::gui
