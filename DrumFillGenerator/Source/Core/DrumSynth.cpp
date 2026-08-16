/*
  ==============================================================================

    DrumSynth.cpp

  ==============================================================================
*/

#include "DrumSynth.h"

#include <algorithm>
#include <cmath>

namespace dfg
{

namespace
{
    constexpr float kTwoPi = 6.28318530718f;

    /** Decay coefficient for an exponential envelope reaching -60 dB in
        `seconds`, evaluated per sample.
    */
    float decayCoeff (float seconds, double sampleRate)
    {
        seconds = std::max (0.001f, seconds);
        return std::exp (-6.9078f / (seconds * static_cast<float> (sampleRate)));
    }

    float whiteNoise (uint32_t& state)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float> (state) * (2.0f / 4294967295.0f) - 1.0f;
    }

    /** One-pole coefficient for a cutoff in Hz. */
    float onePoleCoeff (float cutoffHz, double sampleRate)
    {
        const float x = std::exp (-kTwoPi * cutoffHz / static_cast<float> (sampleRate));
        return std::clamp (1.0f - x, 0.0005f, 1.0f);
    }

    float softClip (float x)
    {
        if (x > 1.2f)  return 1.0f;
        if (x < -1.2f) return -1.0f;

        return x - (x * x * x) * (1.0f / 4.32f);
    }
}

//==============================================================================
DrumSynth::DrumSynth()
{
    drumLevels.fill (0.0f);
}

void DrumSynth::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void DrumSynth::reset()
{
    for (auto& v : voices)
        v = Voice();

    drumLevels.fill (0.0f);
    levelFollower = 0.0f;
}

int DrumSynth::getActiveVoiceCount() const noexcept
{
    int count = 0;

    for (const auto& v : voices)
        if (v.active)
            ++count;

    return count;
}

DrumSynth::Voice& DrumSynth::allocateVoice()
{
    for (auto& v : voices)
        if (! v.active)
            return v;

    // Steal the oldest voice.
    auto* oldest = &voices[0];

    for (auto& v : voices)
        if (v.age < oldest->age)
            oldest = &v;

    return *oldest;
}

//==============================================================================
void DrumSynth::configureVoice (Voice& v, int drum, float velocity)
{
    const float vel = std::clamp (velocity, 0.0f, 1.0f);
    const float sr  = static_cast<float> (sampleRate);

    v = Voice();
    v.active   = true;
    v.drum     = drum;
    v.age      = ++voiceCounter;
    v.amp      = 0.85f * (0.25f + 0.75f * vel);
    v.noiseState = 0x2545F491u ^ (static_cast<uint32_t> (voiceCounter) * 2654435761u);
    v.lowpassCoeff = 1.0f;
    v.pan = 0.5f;

    auto setLowpass  = [&] (float hz) { v.useHighpass = false; v.lowpassCoeff = onePoleCoeff (hz, sampleRate); };
    auto setHighpass = [&] (float hz) { v.useHighpass = true;  v.highpassCoeff = std::clamp (1.0f - onePoleCoeff (hz, sampleRate), 0.0f, 0.9999f); };

    switch (static_cast<Drum> (drum))
    {
        case Drum::Kick:
            v.toneLevel     = 1.0f;
            v.noiseLevel    = 0.05f;
            v.pitchHz       = 105.0f + 35.0f * vel;
            v.pitchTargetHz = 41.0f;
            v.pitchCoeff    = decayCoeff (0.045f, sampleRate);
            v.ampCoeff      = decayCoeff (0.34f + 0.1f * vel, sampleRate);
            v.click         = 0.55f * vel;
            v.clickCoeff    = decayCoeff (0.004f, sampleRate);
            setLowpass (2600.0f);
            break;

        case Drum::Snare:
            v.toneLevel     = 0.45f;
            v.noiseLevel    = 0.95f;
            v.pitchHz       = 205.0f;
            v.pitchTargetHz = 168.0f;
            v.pitchCoeff    = decayCoeff (0.03f, sampleRate);
            v.ampCoeff      = decayCoeff (0.16f + 0.06f * vel, sampleRate);
            v.click         = 0.3f * vel;
            v.clickCoeff    = decayCoeff (0.002f, sampleRate);
            setHighpass (320.0f);
            break;

        case Drum::Clap:
            v.toneLevel     = 0.0f;
            v.noiseLevel    = 1.0f;
            v.ampCoeff      = decayCoeff (0.19f, sampleRate);
            v.burstsLeft    = 3;
            v.burstCountdown = static_cast<int> (sr * 0.009f);
            v.burstAmp      = v.amp;
            v.amp          *= 0.75f;
            setHighpass (900.0f);
            v.pan = 0.56f;
            break;

        case Drum::Rim:
            v.toneLevel     = 0.5f;
            v.noiseLevel    = 0.6f;
            v.pitchHz       = 1750.0f;
            v.pitchTargetHz = 1200.0f;
            v.pitchCoeff    = decayCoeff (0.006f, sampleRate);
            v.ampCoeff      = decayCoeff (0.045f, sampleRate);
            v.click         = 0.5f * vel;
            v.clickCoeff    = decayCoeff (0.0015f, sampleRate);
            setHighpass (700.0f);
            v.pan = 0.42f;
            break;

        case Drum::ClosedHat:
            v.noiseLevel    = 1.0f;
            v.ampCoeff      = decayCoeff (0.035f + 0.02f * vel, sampleRate);
            setHighpass (7200.0f);
            v.pan = 0.58f;
            break;

        case Drum::OpenHat:
            v.noiseLevel    = 1.0f;
            v.ampCoeff      = decayCoeff (0.34f, sampleRate);
            setHighpass (6200.0f);
            v.pan = 0.6f;
            break;

        case Drum::TomLow:
        case Drum::TomMid:
        case Drum::TomHigh:
        {
            const bool low  = static_cast<Drum> (drum) == Drum::TomLow;
            const bool high = static_cast<Drum> (drum) == Drum::TomHigh;
            const float base = low ? 110.0f : (high ? 225.0f : 160.0f);

            v.toneLevel     = 1.0f;
            v.noiseLevel    = 0.14f;
            v.pitchHz       = base * 1.35f;
            v.pitchTargetHz = base * 0.72f;
            v.pitchCoeff    = decayCoeff (0.07f, sampleRate);
            v.ampCoeff      = decayCoeff (low ? 0.42f : (high ? 0.26f : 0.33f), sampleRate);
            v.click         = 0.22f * vel;
            v.clickCoeff    = decayCoeff (0.003f, sampleRate);
            setLowpass (3400.0f);
            v.pan = low ? 0.38f : (high ? 0.64f : 0.5f);
            break;
        }

        case Drum::Crash:
            v.noiseLevel    = 1.0f;
            v.toneLevel     = 0.12f;
            v.pitchHz       = 3300.0f;
            v.pitchTargetHz = 2600.0f;
            v.pitchCoeff    = decayCoeff (0.4f, sampleRate);
            v.ampCoeff      = decayCoeff (1.6f, sampleRate);
            v.amp          *= 0.7f;
            setHighpass (2600.0f);
            v.pan = 0.46f;
            break;

        default:
            v.noiseLevel = 1.0f;
            v.ampCoeff   = decayCoeff (0.1f, sampleRate);
            setHighpass (1000.0f);
            break;
    }
}

void DrumSynth::trigger (int drum, int velocity)
{
    if (drum < 0 || drum >= kNumDrums)
        return;

    configureVoice (allocateVoice(), drum, static_cast<float> (std::clamp (velocity, 1, 127)) / 127.0f);
    drumLevels[static_cast<size_t> (drum)] = 1.0f;
}

//==============================================================================
void DrumSynth::process (float* left, float* right, int numSamples)
{
    if (left == nullptr || right == nullptr || numSamples <= 0)
        return;

    const float sr = static_cast<float> (sampleRate);
    const float levelCoeff = std::exp (-1.0f / (0.035f * sr));
    const float laneCoeff  = std::exp (-1.0f / (0.09f * sr));

    for (int i = 0; i < numSamples; ++i)
    {
        float mixL = 0.0f;
        float mixR = 0.0f;

        for (auto& v : voices)
        {
            if (! v.active)
                continue;

            // Clap retriggers.
            if (v.burstsLeft > 0)
            {
                if (--v.burstCountdown <= 0)
                {
                    v.amp = v.burstAmp * (0.65f + 0.15f * static_cast<float> (v.burstsLeft));
                    v.burstCountdown = static_cast<int> (sr * 0.0095f);
                    --v.burstsLeft;
                }
            }

            // Tonal part with its pitch sweep.
            float sample = 0.0f;

            if (v.toneLevel > 0.0f)
            {
                v.pitchHz = v.pitchTargetHz + (v.pitchHz - v.pitchTargetHz) * v.pitchCoeff;
                v.phase += kTwoPi * v.pitchHz / sr;

                if (v.phase >= kTwoPi)
                    v.phase -= kTwoPi;

                sample += std::sin (v.phase) * v.toneLevel;
            }

            if (v.noiseLevel > 0.0f)
                sample += whiteNoise (v.noiseState) * v.noiseLevel;

            if (v.click > 0.0f)
            {
                sample += whiteNoise (v.noiseState) * v.click * 1.6f;
                v.click *= v.clickCoeff;
            }

            // Single pole tone shaping.
            if (v.useHighpass)
            {
                const float filtered = v.highpassCoeff * (v.highpassState + sample - v.highpassPrev);
                v.highpassPrev  = sample;
                v.highpassState = filtered;
                sample = filtered;
            }
            else
            {
                v.lowpassState += v.lowpassCoeff * (sample - v.lowpassState);
                sample = v.lowpassState;
            }

            sample *= v.amp;
            v.amp  *= v.ampCoeff;

            if (v.amp < 0.0002f && v.burstsLeft <= 0)
                v.active = false;

            const float panL = std::sqrt (1.0f - v.pan);
            const float panR = std::sqrt (v.pan);

            mixL += sample * panL;
            mixR += sample * panR;

            if (v.drum >= 0 && v.drum < kNumDrums)
            {
                auto& lane = drumLevels[static_cast<size_t> (v.drum)];
                lane = std::max (lane, std::fabs (sample));
            }
        }

        mixL = softClip (mixL * gain);
        mixR = softClip (mixR * gain);

        left[i]  += mixL;
        right[i] += mixR;

        const float peak = std::max (std::fabs (mixL), std::fabs (mixR));
        levelFollower = peak > levelFollower ? peak
                                             : levelFollower * levelCoeff;
    }

    for (auto& lane : drumLevels)
        lane *= std::pow (laneCoeff, static_cast<float> (numSamples));
}

} // namespace dfg
