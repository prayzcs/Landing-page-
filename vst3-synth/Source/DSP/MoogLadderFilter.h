#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// A 4-pole (24 dB/octave) low-pass ladder filter modelled after the
// classic Moog transistor ladder (Stilson/Smith topology): four cascaded
// one-pole stages with a tanh-saturated feedback path that drives the
// filter into self-oscillation as resonance approaches its maximum.
class MoogLadderFilter
{
public:
    void setSampleRate (double newSampleRate) noexcept
    {
        sampleRate = juce::jmax (1000.0, newSampleRate);
    }

    void reset() noexcept
    {
        for (auto& s : stageOut) s = 0.0f;
        for (auto& s : stageIn)  s = 0.0f;
    }

    // cutoffHz: 20 - 20000 Hz. resonance: 0-1 UI range, internally scaled
    // towards the self-oscillation threshold. drive: pre-filter gain/saturation.
    void setParameters (float cutoffHz, float resonance01, float driveAmount) noexcept
    {
        cutoff = juce::jlimit (20.0f, 20000.0f, cutoffHz);
        resonance = juce::jlimit (0.0f, 1.0f, resonance01);
        drive = juce::jmax (1.0f, driveAmount);
    }

    float processSample (float input) noexcept
    {
        const float f = (float) (cutoff / sampleRate) * 1.16f;
        const float fClamped = juce::jlimit (0.0f, 1.0f, f);
        const float fb = resonance * 4.0f * (1.0f - 0.15f * fClamped * fClamped);

        float x = std::tanh (input * drive);
        x -= fb * stageOut[3];
        x *= 0.35013f * (fClamped * fClamped) * (fClamped * fClamped);

        stageOut[0] = x + 0.3f * stageIn[0] + (1.0f - fClamped) * stageOut[0];
        stageIn[0] = x;

        stageOut[1] = stageOut[0] + 0.3f * stageIn[1] + (1.0f - fClamped) * stageOut[1];
        stageIn[1] = stageOut[0];

        stageOut[2] = stageOut[1] + 0.3f * stageIn[2] + (1.0f - fClamped) * stageOut[2];
        stageIn[2] = stageOut[1];

        stageOut[3] = stageOut[2] + 0.3f * stageIn[3] + (1.0f - fClamped) * stageOut[3];
        stageIn[3] = stageOut[2];

        return stageOut[3];
    }

private:
    double sampleRate = 44100.0;
    float cutoff = 8000.0f;
    float resonance = 0.0f;
    float drive = 1.0f;

    std::array<float, 4> stageOut { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 4> stageIn  { 0.0f, 0.0f, 0.0f, 0.0f };
};
