#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "PresetManager.h"
#include "DSP/Wavetables.h"
#include "DSP/SynthVoice.h"
#include "DSP/ModMatrix.h"
#include "DSP/LFO.h"

class NovaWaveAudioProcessor : public juce::AudioProcessor
{
public:
    NovaWaveAudioProcessor();
    ~NovaWaveAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    const Wavetables& getWavetables() const noexcept { return wavetables; }
    PresetManager& getPresetManager() noexcept { return presetManager; }

    // Read by the GUI's oscilloscope component.
    juce::AudioVisualiserComponent* scopeSource = nullptr;

private:
    Wavetables wavetables;
    juce::Synthesiser synth;
    std::array<SynthVoice*, Params::numVoices> voices {};

    std::array<LFO, Params::numLFOs> lfos;
    juce::AudioBuffer<float> lfoBuffers;

    ModMatrix modMatrix;
    PresetManager presetManager;

    float smoothedModWheel = 0.0f;

    juce::AudioProcessorValueTreeState::ParameterLayout buildLayout() { return Params::createLayout(); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NovaWaveAudioProcessor)
};
