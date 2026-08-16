#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Wavetables.h"
#include "WavetableOscillator.h"
#include "MoogLadderFilter.h"
#include "ModMatrix.h"

class SynthSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

// Everything that's constant for the duration of one audio block gets
// pushed into the voice once via prepareBlock() -- per-sample work inside
// renderNextBlock() then only has to step envelopes/oscillators and read
// from the shared LFO buffers, keeping the hot path cheap.
struct VoiceBlockParams
{
    int osc1Wave = Wavetables::Saw, osc2Wave = Wavetables::Saw;
    float osc1Morph = 0.0f, osc2Morph = 0.0f;
    float osc1Semis = 0.0f, osc2Semis = 0.0f;
    float osc1Level = 0.8f, osc2Level = 0.5f;

    float subLevel = 0.4f;
    int subOctave = 0; // 0 -> -1 oct, 1 -> -2 oct

    float filterCutoffHz = 8000.0f;
    float filterResonance = 0.2f;
    float filterEnvAmount = 0.5f;
    float filterKeytrack = 0.3f;
    float filterDrive = 1.0f;

    juce::ADSR::Parameters ampEnvParams;
    juce::ADSR::Parameters filterEnvParams;

    float masterGainLinear = 0.5f;
    float glideSeconds = 0.0f;
    float pitchBendRangeSemitones = 2.0f;
    float modWheel01 = 0.0f;

    const ModMatrix* modMatrix = nullptr;
    const juce::AudioBuffer<float>* lfoBuffers = nullptr; // 3 channels, bipolar
};

class SynthVoice : public juce::SynthesiserVoice
{
public:
    explicit SynthVoice (const Wavetables& tables);

    bool canPlaySound (juce::SynthesiserSound* sound) override { return dynamic_cast<SynthSound*> (sound) != nullptr; }

    void prepare (double sampleRate);
    void prepareBlock (const VoiceBlockParams& params) noexcept { blockParams = params; }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override;

private:
    static float noteToHz (float noteNumber) noexcept
    {
        return 440.0f * std::pow (2.0f, (noteNumber - 69.0f) / 12.0f);
    }

    const Wavetables& wavetables;

    WavetableOscillator osc1, osc2, subOsc;
    MoogLadderFilter filter;
    juce::ADSR ampEnvelope, filterEnvelope;

    juce::SmoothedValue<float> noteNumberGlide;
    bool voiceWasActive = false;

    float currentVelocity = 1.0f;
    float currentPitchBendSemitones = 0.0f;

    VoiceBlockParams blockParams;
    double sampleRate = 44100.0;
};
