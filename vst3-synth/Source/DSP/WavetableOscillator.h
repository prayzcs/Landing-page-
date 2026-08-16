#pragma once

#include "Wavetables.h"

// A single wavetable-morphing oscillator. `waveIndex` selects a base
// waveform (Sine/Triangle/Saw/Square, in that cyclic order) and `morph`
// crossfades towards the next waveform in the cycle, so one knob sweeps
// the timbre continuously instead of hard-switching between shapes.
class WavetableOscillator
{
public:
    explicit WavetableOscillator (const Wavetables& tablesToUse) : tables (tablesToUse) {}

    void setSampleRate (double newSampleRate) noexcept { sampleRate = newSampleRate; }
    void setWaveIndex (int index) noexcept { waveIndex = juce::jlimit (0, Wavetables::NumWaveforms - 1, index); }
    void setMorph (float amount) noexcept { morph = juce::jlimit (0.0f, 1.0f, amount); }

    // Called once per audio block (or whenever pitch changes materially) --
    // recomputing the mip level per-sample would be wasted CPU since it
    // only needs to track the note frequency, not the audio-rate signal.
    void setFrequency (float frequencyHz) noexcept
    {
        frequency = juce::jmax (0.0f, frequencyHz);
        mipLevel = tables.pickMipLevel (frequency, sampleRate);
        phaseIncrement = sampleRate > 0.0 ? (double) frequency / sampleRate : 0.0;
    }

    void resetPhase (double startPhase = 0.0) noexcept { phase = startPhase; }

    float renderNextSample() noexcept
    {
        const auto* tableA = tables.getTable (waveIndex, mipLevel);
        const auto* tableB = tables.getTable ((waveIndex + 1) % Wavetables::NumWaveforms, mipLevel);

        const double tablePos = phase * (double) Wavetables::tableSize;
        const int index0 = (int) tablePos;
        const float frac = (float) (tablePos - (double) index0);

        const float sampleA = tableA[index0] + frac * (tableA[index0 + 1] - tableA[index0]);
        const float sampleB = tableB[index0] + frac * (tableB[index0 + 1] - tableB[index0]);
        const float out = sampleA + morph * (sampleB - sampleA);

        phase += phaseIncrement;
        if (phase >= 1.0)
            phase -= 1.0;

        return out;
    }

    // Returns a single-cycle snapshot of the current (morphed) waveform at
    // its lowest mip level, for the GUI's wavetable display -- doesn't
    // touch playback phase.
    void renderPreviewCycle (float* dest, int numSamples) const noexcept
    {
        const auto* tableA = tables.getTable (waveIndex, 0);
        const auto* tableB = tables.getTable ((waveIndex + 1) % Wavetables::NumWaveforms, 0);

        for (int i = 0; i < numSamples; ++i)
        {
            const double tablePos = (double) i / (double) numSamples * (double) Wavetables::tableSize;
            const int index0 = (int) tablePos;
            const float frac = (float) (tablePos - (double) index0);

            const float sampleA = tableA[index0] + frac * (tableA[index0 + 1] - tableA[index0]);
            const float sampleB = tableB[index0] + frac * (tableB[index0 + 1] - tableB[index0]);
            dest[i] = sampleA + morph * (sampleB - sampleA);
        }
    }

private:
    const Wavetables& tables;

    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;
    float frequency = 440.0f;
    float morph = 0.0f;
    int waveIndex = Wavetables::Saw;
    int mipLevel = 0;
};
