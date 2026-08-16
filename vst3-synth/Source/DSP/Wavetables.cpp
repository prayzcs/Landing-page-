#include "Wavetables.h"

Wavetables::Wavetables()
{
    // Level 0 carries the most harmonics a 2048-sample table can hold
    // without folding back on itself (tableSize / 2), each subsequent
    // level halves the harmonic count -- which is exactly what's needed
    // for a fundamental frequency one octave higher.
    int harmonics = tableSize / 2;
    for (int level = 0; level < numMipLevels; ++level)
    {
        maxHarmonicsForLevel[(size_t) level] = harmonics;
        harmonics = juce::jmax (1, harmonics / 2);
    }

    generate();
}

float Wavetables::harmonicAmplitude (Waveform wave, int n)
{
    switch (wave)
    {
        case Sine:     return n == 1 ? 1.0f : 0.0f;
        case Triangle: return (n % 2 == 1) ? (1.0f / (float) (n * n)) * ((n % 4 == 1) ? 1.0f : -1.0f) : 0.0f;
        case Saw:      return 1.0f / (float) n;
        case Square:   return (n % 2 == 1) ? 1.0f / (float) n : 0.0f;
        default:       return 0.0f;
    }
}

void Wavetables::generate()
{
    for (int w = 0; w < NumWaveforms; ++w)
    {
        for (int level = 0; level < numMipLevels; ++level)
        {
            auto& buffer = tables[(size_t) w][(size_t) level];
            buffer.setSize (1, tableSize + 1);
            auto* data = buffer.getWritePointer (0);

            const int harmonics = maxHarmonicsForLevel[(size_t) level];

            for (int i = 0; i < tableSize; ++i)
            {
                const double phase = (double) i / (double) tableSize;
                double sample = 0.0;

                for (int n = 1; n <= harmonics; ++n)
                {
                    const float amp = harmonicAmplitude ((Waveform) w, n);
                    if (amp != 0.0f)
                        sample += (double) amp * std::sin (2.0 * juce::MathConstants<double>::pi * (double) n * phase);
                }

                data[i] = (float) sample;
            }

            // Normalise to unity peak so every waveform / mip level sits at
            // the same perceived level.
            float peak = 0.0f;
            for (int i = 0; i < tableSize; ++i)
                peak = juce::jmax (peak, std::abs (data[i]));

            if (peak > 0.0f)
                buffer.applyGain (1.0f / peak);

            data[tableSize] = data[0];
        }
    }
}

const float* Wavetables::getTable (int waveform, int mipLevel) const noexcept
{
    waveform = juce::jlimit (0, NumWaveforms - 1, waveform);
    mipLevel = juce::jlimit (0, numMipLevels - 1, mipLevel);
    return tables[(size_t) waveform][(size_t) mipLevel].getReadPointer (0);
}

int Wavetables::pickMipLevel (float frequencyHz, double sampleRate) const noexcept
{
    if (frequencyHz <= 0.0f)
        return numMipLevels - 1;

    const int maxSafeHarmonics = (int) std::floor ((sampleRate * 0.5) / (double) frequencyHz);

    for (int level = 0; level < numMipLevels; ++level)
        if (maxHarmonicsForLevel[(size_t) level] <= maxSafeHarmonics)
            return level;

    return numMipLevels - 1;
}
