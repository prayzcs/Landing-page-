/*
  ==============================================================================

    DrumSynth.h
    A compact synthesised drum kit used for previewing fills.

    Synthesis instead of samples keeps the plugin self-contained (no sample
    library to ship or license) and makes the preview instant. The voice
    parameters follow the classic analogue drum recipes: pitch-swept sine for
    kick and toms, tuned noise for snare/hats, band-passed noise bursts for
    clap and cymbals.

  ==============================================================================
*/

#pragma once

#include "DrumKit.h"

#include <array>
#include <cstdint>

namespace dfg
{

class DrumSynth
{
public:
    static constexpr int kMaxVoices = 24;

    DrumSynth();

    void prepare (double sampleRate);
    void reset();

    /** Fires a voice. Velocity is 1..127. */
    void trigger (int drum, int velocity);

    /** Renders into (and adds to) an interleaved-free stereo pair. */
    void process (float* left, float* right, int numSamples);

    void  setGain (float linearGain) noexcept { gain = linearGain; }
    float getGain() const noexcept            { return gain; }

    /** Smoothed output level, drives the GUI waveform animation. */
    float getLevel() const noexcept { return levelFollower; }

    /** Per-lane level, drives the lane glow in the sequencer. */
    float getDrumLevel (int drum) const noexcept
    {
        if (drum < 0 || drum >= kNumDrums)
            return 0.0f;

        return drumLevels[static_cast<size_t> (drum)];
    }

    int getActiveVoiceCount() const noexcept;

private:
    struct Voice
    {
        bool  active = false;
        int   drum   = 0;
        uint64_t age = 0;

        // Amplitude envelope
        float amp = 0.0f;
        float ampCoeff = 0.99f;

        // Tonal component
        float phase = 0.0f;
        float pitchHz = 100.0f;
        float pitchTargetHz = 100.0f;
        float pitchCoeff = 0.99f;
        float toneLevel = 0.0f;

        // Noise component
        float noiseLevel = 0.0f;
        uint32_t noiseState = 0x12345678u;

        // Filtering
        float lowpassState = 0.0f;
        float highpassState = 0.0f;
        float highpassPrev = 0.0f;
        float lowpassCoeff = 1.0f;
        float highpassCoeff = 0.0f;
        bool  useHighpass = false;

        // Transient click
        float click = 0.0f;
        float clickCoeff = 0.5f;

        // Clap style retriggers
        int   burstsLeft = 0;
        int   burstCountdown = 0;
        float burstAmp = 0.0f;

        float pan = 0.5f;
    };

    void configureVoice (Voice& v, int drum, float velocity);
    Voice& allocateVoice();

    std::array<Voice, kMaxVoices> voices;
    std::array<float, kNumDrums>  drumLevels { };

    double sampleRate = 44100.0;
    float  gain = 0.8f;
    float  levelFollower = 0.0f;
    uint64_t voiceCounter = 0;
};

} // namespace dfg
