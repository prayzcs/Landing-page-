/*
  ==============================================================================

    Rng.h
    Deterministic random source.

    We deliberately avoid <random> distributions: their implementations are
    not specified by the standard, so the same seed would produce different
    fills on Windows and macOS. This xorshift64* generator plus hand written
    mapping gives bit-identical results everywhere, which is what makes
    "same seed -> same fill" a promise we can keep.

  ==============================================================================
*/

#pragma once

#include <cstdint>
#include <cmath>

namespace dfg
{

class Rng
{
public:
    explicit Rng (uint64_t seed = 0x2545F4914F6CDD1Dull) noexcept { reseed (seed); }

    void reseed (uint64_t seed) noexcept
    {
        // splitmix64 the seed first so small/sequential seeds still decorrelate.
        uint64_t z = seed + 0x9E3779B97F4A7C15ull;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z = z ^ (z >> 31);
        state = z != 0 ? z : 0x9E3779B97F4A7C15ull;
    }

    uint64_t nextRaw() noexcept
    {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return state * 0x2545F4914F6CDD1Dull;
    }

    /** Uniform float in [0, 1). */
    float nextFloat() noexcept
    {
        return static_cast<float> ((nextRaw() >> 40) * (1.0 / 16777216.0)); // 24 bits
    }

    /** Uniform integer in [0, n). Returns 0 for n <= 0. */
    int nextInt (int n) noexcept
    {
        if (n <= 0)
            return 0;

        return static_cast<int> ((nextRaw() >> 33) % static_cast<uint64_t> (n));
    }

    /** Uniform integer in [lo, hi] inclusive. */
    int nextIntRange (int lo, int hi) noexcept
    {
        if (hi <= lo)
            return lo;

        return lo + nextInt (hi - lo + 1);
    }

    bool chance (float probability) noexcept { return nextFloat() < probability; }

    float range (float lo, float hi) noexcept { return lo + (hi - lo) * nextFloat(); }

    /** Symmetric value in [-1, 1]. */
    float bipolar() noexcept { return nextFloat() * 2.0f - 1.0f; }

    /** Roughly gaussian (mean 0, sd ~0.4) - nicer for humanisation than flat noise. */
    float gaussian() noexcept
    {
        return (nextFloat() + nextFloat() + nextFloat() - 1.5f) * 0.8f;
    }

    /** Picks an index from a weight table (weights need not be normalised).
        Returns -1 when every weight is zero.
    */
    int pickWeighted (const float* weights, int count) noexcept
    {
        float total = 0.0f;

        for (int i = 0; i < count; ++i)
            if (weights[i] > 0.0f)
                total += weights[i];

        if (total <= 0.0f)
            return -1;

        float target = nextFloat() * total;

        for (int i = 0; i < count; ++i)
        {
            if (weights[i] <= 0.0f)
                continue;

            target -= weights[i];

            if (target <= 0.0f)
                return i;
        }

        for (int i = count; --i >= 0;)
            if (weights[i] > 0.0f)
                return i;

        return -1;
    }

    uint64_t currentState() const noexcept { return state; }

private:
    uint64_t state = 0x9E3779B97F4A7C15ull;
};

/** Mixes two values into a new seed - used for deriving per-stage seeds so
    that changing e.g. the humanisation stage does not reshuffle the skeleton.
*/
inline uint64_t mixSeed (uint64_t seed, uint64_t salt) noexcept
{
    uint64_t z = seed ^ (salt * 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 33)) * 0xFF51AFD7ED558CCDull;
    z = (z ^ (z >> 33)) * 0xC4CEB9FE1A85EC53ull;
    return z ^ (z >> 33);
}

} // namespace dfg
