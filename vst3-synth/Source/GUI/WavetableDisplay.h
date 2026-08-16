#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/Wavetables.h"
#include "../DSP/WavetableOscillator.h"

// Draws a single-cycle snapshot of an oscillator's current (morphed)
// waveform, polling its wave/morph parameters at a modest rate. Purely a
// preview -- it owns its own oscillator instance and never touches the
// audio-thread signal path.
class WavetableDisplay : public juce::Component, private juce::Timer
{
public:
    WavetableDisplay (const Wavetables& tables, juce::AudioProcessorValueTreeState& state,
                       juce::String waveParamId, juce::String morphParamId, juce::Colour colour);
    ~WavetableDisplay() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState& apvts;
    juce::String waveParamId, morphParamId;
    juce::Colour drawColour;

    WavetableOscillator previewOsc;
    std::array<float, 256> cycleSamples {};

    int lastWaveIndex = -1;
    float lastMorph = -1.0f;
};
