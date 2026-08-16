#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// A single LFO producing a bipolar (-1..1) signal, either free-running at a
// fixed rate in Hz or synced to the host tempo using standard note
// divisions (including triplets and dotted values).
class LFO
{
public:
    enum Waveform { Sine = 0, Triangle, Saw, Square, SampleHold };

    void setSampleRate (double newSampleRate) noexcept { sampleRate = newSampleRate; }
    void setWaveform (int newWaveform) noexcept { waveform = newWaveform; }

    // Call once per block with the current host tempo; recomputes the
    // internal phase increment from either the free-run rate or the
    // selected sync division.
    void updateRate (bool synced, float freeRateHz, double hostBpm, int syncDivisionIndex) noexcept
    {
        double frequency = freeRateHz;

        if (synced)
        {
            const double beats = beatsForDivision (syncDivisionIndex);
            const double bpm = hostBpm > 0.0 ? hostBpm : 120.0;
            const double cycleSeconds = beats * (60.0 / bpm);
            frequency = cycleSeconds > 0.0 ? 1.0 / cycleSeconds : freeRateHz;
        }

        phaseIncrement = sampleRate > 0.0 ? frequency / sampleRate : 0.0;
    }

    void reset() noexcept { phase = 0.0; heldValue = 0.0f; }

    float renderNextSample() noexcept
    {
        float value = 0.0f;

        switch (waveform)
        {
            case Sine:
                value = std::sin (2.0 * juce::MathConstants<double>::pi * phase);
                break;
            case Triangle:
                value = phase < 0.5 ? (float) (4.0 * phase - 1.0) : (float) (3.0 - 4.0 * phase);
                break;
            case Saw:
                value = (float) (2.0 * phase - 1.0);
                break;
            case Square:
                value = phase < 0.5 ? 1.0f : -1.0f;
                break;
            case SampleHold:
                value = heldValue;
                break;
            default:
                break;
        }

        const double previousPhase = phase;
        phase += phaseIncrement;

        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            if (waveform == SampleHold)
                heldValue = random.nextFloat() * 2.0f - 1.0f;
        }
        else if (waveform == SampleHold && previousPhase == 0.0)
        {
            heldValue = random.nextFloat() * 2.0f - 1.0f;
        }

        return value;
    }

private:
    static double beatsForDivision (int index) noexcept
    {
        // Matches Params::syncDivNames: 1/1, 1/2, 1/4, 1/8, 1/16, 1/4T, 1/8T, 1/4D, 1/8D
        static constexpr double beats[] { 4.0, 2.0, 1.0, 0.5, 0.25,
                                           2.0 / 3.0, 1.0 / 3.0, 1.5, 0.75 };
        return beats[(size_t) juce::jlimit (0, 8, index)];
    }

    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;
    int waveform = Sine;
    float heldValue = 0.0f;
    juce::Random random;
};
