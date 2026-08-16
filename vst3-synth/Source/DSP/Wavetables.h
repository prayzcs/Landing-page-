#pragma once

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

// Generates a mip-mapped set of band-limited wavetables (one per classic
// waveform, at several harmonic-count levels) using additive synthesis.
// Picking the right mip level for a given note frequency keeps every
// partial below Nyquist, which is what gives the oscillators their
// anti-aliasing at high frequencies instead of relying on brute-force
// oversampling.
class Wavetables
{
public:
    enum Waveform { Sine = 0, Triangle, Saw, Square, NumWaveforms };

    static constexpr int tableSize   = 2048;
    static constexpr int numMipLevels = 11;

    Wavetables();

    // Returns a pointer to tableSize + 1 samples (last sample duplicates the
    // first, so interpolation never needs to branch on wraparound).
    const float* getTable (int waveform, int mipLevel) const noexcept;

    // Picks the highest-fidelity mip level that still keeps all harmonics
    // below Nyquist for the given fundamental frequency.
    int pickMipLevel (float frequencyHz, double sampleRate) const noexcept;

private:
    std::array<std::array<juce::AudioSampleBuffer, (size_t) numMipLevels>, (size_t) NumWaveforms> tables;
    std::array<int, (size_t) numMipLevels> maxHarmonicsForLevel;

    void generate();
    static float harmonicAmplitude (Waveform wave, int harmonic);
};
