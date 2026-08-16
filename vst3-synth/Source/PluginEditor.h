#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/NovaLookAndFeel.h"
#include "GUI/WavetableDisplay.h"
#include "GUI/WaveformVisualizer.h"

class NovaWaveAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit NovaWaveAudioProcessorEditor (NovaWaveAudioProcessor&);
    ~NovaWaveAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label nameLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void resized() override
        {
            auto area = getLocalBounds();
            nameLabel.setBounds (area.removeFromTop (16));
            slider.setBounds (area);
        }
    };

    struct Choice : public juce::Component
    {
        juce::ComboBox box;
        juce::Label nameLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

        void resized() override
        {
            auto area = getLocalBounds();
            nameLabel.setBounds (area.removeFromTop (16));
            box.setBounds (area.removeFromTop (24));
        }
    };

    struct Toggle : public juce::Component
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;

        void resized() override { button.setBounds (getLocalBounds()); }
    };

    Knob& addKnob (juce::Component& parent, const juce::String& paramId, const juce::String& labelText);
    Choice& addChoice (juce::Component& parent, const juce::String& paramId, const juce::String& labelText);
    Toggle& addToggle (juce::Component& parent, const juce::String& paramId, const juce::String& labelText);
    juce::GroupComponent& addGroup (juce::Component& parent, const juce::String& name);
    juce::Label& addSectionCaption (juce::Component& parent, const juce::String& text);

    void refreshPresetBox();
    void promptSavePreset();

    NovaWaveAudioProcessor& processor;
    NovaLookAndFeel novaLookAndFeel;

    juce::Viewport viewport;
    juce::Component content;

    juce::Label titleLabel;
    juce::ComboBox presetBox;
    juce::TextButton prevPresetButton { "<" }, nextPresetButton { ">" }, savePresetButton { "Save" };

    WaveformVisualizer scope;
    WavetableDisplay osc1Display, osc2Display;

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Choice> choices;
    juce::OwnedArray<Toggle> toggles;
    juce::OwnedArray<juce::GroupComponent> groups;
    juce::OwnedArray<juce::Label> captions;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NovaWaveAudioProcessorEditor)
};
