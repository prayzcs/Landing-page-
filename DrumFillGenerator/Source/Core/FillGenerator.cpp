/*
  ==============================================================================

    FillGenerator.cpp

  ==============================================================================
*/

#include "FillGenerator.h"

#include <cmath>

namespace dfg
{

//==============================================================================
struct FillGenerator::Context
{
    FillSettings  settings;
    TemplateSpec  spec;
    GrooveInfo    groove;

    int   numSteps  = 16;
    float cx        = 0.5f;   // normalised complexity
    float in        = 0.5f;   // normalised intensity
    int   stride    = 1;      // 4 = quarters, 2 = 8ths, 1 = 16ths
    float ratchet   = 0.0f;   // probability of a sub-step roll
    int   grouping  = 4;

    /** Template weight for a lane, zeroed when the lane is not in focus. */
    float weight (int drum) const noexcept
    {
        if (drum < 0 || drum >= kNumDrums)
            return 0.0f;

        if (! settings.focus[static_cast<size_t> (drum)])
            return 0.0f;

        return spec.weight[static_cast<size_t> (drum)];
    }

    bool allows (int drum) const noexcept { return weight (drum) > 0.0f; }

    /** The lane this template leans on hardest, honouring Drum Focus.
        Falls back to whatever lane is still available so a fill is never empty.
    */
    int primaryDrum (Drum preferred) const noexcept
    {
        const int wanted = drumIndex (preferred);

        if (allows (wanted))
            return wanted;

        int best = -1;
        float bestWeight = 0.0f;

        for (int i = 0; i < kNumDrums; ++i)
        {
            const float w = weight (i);

            if (w > bestWeight)
            {
                bestWeight = w;
                best = i;
            }
        }

        return best;
    }

    /** 0 at the start of the fill, 1 at the landing - the crescendo shape. */
    float build (int step) const noexcept
    {
        if (numSteps <= 1)
            return 1.0f;

        const float t = static_cast<float> (step) / static_cast<float> (numSteps - 1);
        return t * t * (3.0f - 2.0f * t); // smoothstep: patient, then commits
    }

    /** Base velocity for a hit, before accents and humanisation. */
    int velocity (int step, float emphasis) const noexcept
    {
        const float floorVel = 34.0f + 30.0f * in;
        const float ceilVel  = 86.0f + 41.0f * in;
        const float shape    = 0.32f + 0.68f * build (step) * spec.buildAmount
                             + (1.0f - spec.buildAmount) * 0.45f;

        float v = floorVel + (ceilVel - floorVel) * std::clamp (shape, 0.0f, 1.0f);
        v *= std::clamp (emphasis, 0.15f, 1.6f);

        return std::clamp (static_cast<int> (std::lround (v)), 1, 127);
    }
};

namespace
{
    constexpr float kTripletStep = 2.0f / 3.0f; // three notes across two 16th steps

    /** Adds a note, skipping exact duplicates so layered templates do not
        stack two identical hits on the same lane and position.
    */
    void place (FillPattern& p, int drum, int step, int velocity,
                float offset = 0.0f, bool accent = false)
    {
        if (drum < 0 || drum >= kNumDrums)
            return;

        if (step < 0 || step >= p.getNumSteps())
            return;

        for (const auto& n : p.getNotes())
            if (n.drum == drum && n.step == step && std::fabs (n.offset - offset) < 0.02f)
                return;

        Note n;
        n.drum     = drum;
        n.step     = step;
        n.velocity = std::clamp (velocity, 1, 127);
        n.offset   = offset;
        n.accent   = accent;
        n.lengthSteps = isCymbal (drum) ? 2.0f : 0.5f;
        p.addNote (n);
    }

    /** Places a fractional position (used by the triplet / poly templates). */
    void placeAt (FillPattern& p, int drum, float position, int velocity, bool accent = false)
    {
        const int step = static_cast<int> (std::floor (position));
        place (p, drum, step, velocity, position - static_cast<float> (step), accent);
    }

    /** A ratchet: `count` hits squeezed inside one step, ramping in velocity. */
    void placeRoll (FillPattern& p, int drum, int step, int count,
                    int startVelocity, int endVelocity)
    {
        count = std::clamp (count, 2, 4);

        for (int i = 0; i < count; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (count);
            const int   v = static_cast<int> (std::lround (
                                startVelocity + (endVelocity - startVelocity) * t));
            place (p, drum, step, v, t * 0.98f, i == 0);
        }
    }

    /** Kick anchors on the strong beats keep a busy fill grounded. */
    void addKickAnchors (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng,
                         float probability)
    {
        const int kick = drumIndex (Drum::Kick);

        if (! ctx.allows (kick))
            return;

        for (int step = 0; step < ctx.numSteps; step += 4)
        {
            const bool downbeat = (step % 8) == 0;

            if (rng.chance (probability * (downbeat ? 1.0f : 0.55f)))
                place (p, kick, step, ctx.velocity (step, downbeat ? 1.05f : 0.9f), 0.0f, downbeat);
        }
    }

    /** Snare (or clap) on 2 and 4, for templates that promise to keep it. */
    void addBackbeat (FillPattern& p, const FillGenerator::Context& ctx)
    {
        int drum = drumIndex (Drum::Snare);

        if (! ctx.allows (drum))
            drum = drumIndex (Drum::Clap);

        if (! ctx.allows (drum))
            return;

        for (int step = 4; step < ctx.numSteps; step += 8)
            place (p, drum, step, ctx.velocity (step, 1.1f), 0.0f, true);
    }

    /** Sub-division stride that tightens towards the landing.
        This is what makes a roll sound like it accelerates rather than just
        getting louder.
    */
    int strideAt (const FillGenerator::Context& ctx, int step)
    {
        const float t = ctx.build (step) * ctx.spec.buildAmount;
        const float s = static_cast<float> (ctx.stride) * (1.0f - 0.6f * t);
        return std::max (1, static_cast<int> (std::lround (s)));
    }

    /** Stable per-note hash in [0,1) - used by morphing so notes fade in and
        out monotonically as the slider moves instead of reshuffling.
    */
    float noteHash (const Note& n)
    {
        uint64_t h = static_cast<uint64_t> (n.drum) * 0x9E3779B97F4A7C15ull;
        h ^= static_cast<uint64_t> (n.step + 1) * 0xC2B2AE3D27D4EB4Full;
        h ^= static_cast<uint64_t> (std::lround (n.offset * 96.0f) + 64) * 0x165667B19E3779F9ull;
        h = (h ^ (h >> 31)) * 0xBF58476D1CE4E5B9ull;
        h ^= h >> 29;
        return static_cast<float> ((h >> 40) * (1.0 / 16777216.0));
    }

    //==========================================================================
    // Template skeletons
    //==========================================================================

    void skeletonSnareRoll (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int snare = ctx.primaryDrum (Drum::Snare);

        if (snare < 0)
            return;

        const int ghostDrum = ctx.allows (drumIndex (Drum::Rim)) && rng.chance (0.5f)
                                ? drumIndex (Drum::Rim) : snare;

        for (int step = 0; step < ctx.numSteps; ++step)
        {
            const int  localStride = strideAt (ctx, step);
            const bool onGrid      = (step % localStride) == 0;
            const bool groupStart  = (step % ctx.grouping) == 0;

            if (onGrid)
            {
                const float emphasis = groupStart ? 1.15f : 0.92f;
                place (p, snare, step, ctx.velocity (step, emphasis), 0.0f, groupStart);

                // Ratchets get more likely as the roll approaches the landing.
                const float rollChance = ctx.ratchet * (0.25f + 0.75f * ctx.build (step));

                if (! groupStart && rng.chance (rollChance))
                    placeRoll (p, snare, step, rng.chance (0.35f) ? 3 : 2,
                               ctx.velocity (step, 0.6f), ctx.velocity (step, 1.0f));
            }
            else if (rng.chance (ctx.spec.ghostAmount * (0.25f + 0.75f * ctx.cx)))
            {
                // Ghost notes between the main strokes - the human part.
                place (p, ghostDrum, step, ctx.velocity (step, 0.34f), 0.0f);
            }
        }

        addKickAnchors (p, ctx, rng, 0.45f + 0.3f * ctx.in);

        // At high complexity a second layer doubles the accents.
        if (ctx.cx > 0.6f)
        {
            const int layer = ctx.allows (drumIndex (Drum::Clap)) ? drumIndex (Drum::Clap)
                                                                 : drumIndex (Drum::Rim);

            if (ctx.allows (layer))
                for (int step = ctx.grouping; step < ctx.numSteps; step += ctx.grouping)
                    if (rng.chance (0.45f))
                        place (p, layer, step, ctx.velocity (step, 0.85f), 0.0f);
        }
    }

    void skeletonTomFill (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        int toms[3] = { drumIndex (Drum::TomHigh), drumIndex (Drum::TomMid), drumIndex (Drum::TomLow) };
        int available[3];
        int numAvailable = 0;

        for (int t : toms)
            if (ctx.allows (t))
                available[numAvailable++] = t;

        if (numAvailable == 0)
        {
            skeletonSnareRoll (p, ctx, rng);
            return;
        }

        // 0 = descending (the classic), 1 = ascending, 2 = zig-zag
        const int direction = rng.chance (0.68f) ? 0 : (rng.chance (0.6f) ? 1 : 2);
        const int numGroups = std::max (1, ctx.numSteps / ctx.grouping);
        const int snare     = drumIndex (Drum::Snare);

        for (int g = 0; g < numGroups; ++g)
        {
            int tomIndex;

            switch (direction)
            {
                case 1:  tomIndex = g % numAvailable; break;
                case 2:  tomIndex = (g % 2 == 0) ? (g / 2) % numAvailable
                                                 : numAvailable - 1 - (g / 2) % numAvailable; break;
                default: tomIndex = numAvailable - 1 - (g % numAvailable); break;
            }

            const int tom   = available[std::clamp (tomIndex, 0, numAvailable - 1)];
            const int start = g * ctx.grouping;

            for (int i = 0; i < ctx.grouping; ++i)
            {
                const int step = start + i;

                if (step >= ctx.numSteps)
                    break;

                const int localStride = strideAt (ctx, step);

                if ((i % localStride) != 0)
                {
                    // Fast doubles between the melodic hits at high complexity.
                    if (ctx.cx > 0.55f && rng.chance (0.22f * ctx.cx))
                        place (p, tom, step, ctx.velocity (step, 0.45f), 0.0f);

                    continue;
                }

                const bool first = (i == 0);
                place (p, tom, step, ctx.velocity (step, first ? 1.15f : 0.88f), 0.0f, first);

                if (! first && rng.chance (ctx.ratchet * ctx.build (step)))
                    placeRoll (p, tom, step, 2, ctx.velocity (step, 0.6f), ctx.velocity (step, 0.95f));
            }

            // Snare answers the tom phrase.
            const int answerStep = start + ctx.grouping - 1;

            if (ctx.allows (snare) && answerStep < ctx.numSteps
                && rng.chance (0.35f + 0.35f * ctx.cx))
            {
                place (p, snare, answerStep, ctx.velocity (answerStep, 1.0f), 0.0f, true);
            }
        }

        addKickAnchors (p, ctx, rng, 0.5f);
    }

    void skeletonHiHatChop (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int hat  = ctx.primaryDrum (Drum::ClosedHat);
        const int open = drumIndex (Drum::OpenHat);

        if (hat < 0)
            return;

        for (int step = 0; step < ctx.numSteps; ++step)
        {
            const int localStride = strideAt (ctx, step);

            if ((step % localStride) != 0)
                continue;

            const bool groupStart = (step % ctx.grouping) == 0;
            const bool groupEnd   = (step % ctx.grouping) == ctx.grouping - 1;

            if (groupEnd && ctx.allows (open) && rng.chance (0.5f + 0.3f * ctx.in))
            {
                place (p, open, step, ctx.velocity (step, 1.1f), 0.0f, true);
                continue;
            }

            place (p, hat, step, ctx.velocity (step, groupStart ? 1.1f : 0.75f), 0.0f, groupStart);

            // Chopped stutters - the signature of this template.
            if (! groupStart && rng.chance (ctx.ratchet * (0.4f + 0.6f * ctx.cx)))
                placeRoll (p, hat, step, rng.chance (0.4f) ? 3 : 2,
                           ctx.velocity (step, 0.5f), ctx.velocity (step, 0.95f));
        }

        addKickAnchors (p, ctx, rng, 0.7f);

        if (ctx.spec.keepsBackbeat)
            addBackbeat (p, ctx);
    }

    void skeletonKickRoll (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int kick = ctx.primaryDrum (Drum::Kick);

        if (kick < 0)
            return;

        for (int step = 0; step < ctx.numSteps; ++step)
        {
            const int localStride = std::max (1, strideAt (ctx, step));

            if ((step % localStride) != 0)
                continue;

            // Occasional rest so the low end can breathe.
            if (! ((step % ctx.grouping) == 0) && rng.chance (0.18f * (1.0f - ctx.cx)))
                continue;

            const bool groupStart = (step % ctx.grouping) == 0;
            place (p, kick, step, ctx.velocity (step, groupStart ? 1.15f : 0.9f), 0.0f, groupStart);

            if (rng.chance (ctx.ratchet * ctx.build (step) * 0.8f))
                placeRoll (p, kick, step, 2, ctx.velocity (step, 0.7f), ctx.velocity (step, 1.0f));
        }

        // Low tom shadows the kick, snare punctuates the end.
        const int tomLow = drumIndex (Drum::TomLow);

        if (ctx.allows (tomLow))
            for (int step = ctx.grouping; step < ctx.numSteps; step += ctx.grouping)
                if (rng.chance (0.3f + 0.3f * ctx.cx))
                    place (p, tomLow, step, ctx.velocity (step, 0.8f), 0.0f);

        const int snare = drumIndex (Drum::Snare);

        if (ctx.allows (snare) && ctx.numSteps > 0)
            place (p, snare, ctx.numSteps - 1, ctx.velocity (ctx.numSteps - 1, 1.2f), 0.0f, true);
    }

    void skeletonCymbalCrash (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int crash = ctx.primaryDrum (Drum::Crash);
        const int open  = drumIndex (Drum::OpenHat);
        const int hat   = drumIndex (Drum::ClosedHat);
        const int snare = drumIndex (Drum::Snare);

        // Sparse opening: a couple of markers only.
        for (int step = 0; step < ctx.numSteps / 2; step += ctx.grouping)
        {
            if (ctx.allows (hat))
                place (p, hat, step, ctx.velocity (step, 0.7f), 0.0f);

            if (step == 0 && ctx.allows (crash))
                place (p, crash, step, ctx.velocity (step, 0.85f), 0.0f, true);
        }

        // Second half: the swell.
        const int swellStart = ctx.numSteps / 2;
        const int swellStride = ctx.cx > 0.55f ? 1 : 2;

        for (int step = swellStart; step < ctx.numSteps; step += swellStride)
        {
            if (ctx.allows (hat))
                place (p, hat, step, ctx.velocity (step, 0.55f + 0.45f * ctx.build (step)), 0.0f);

            if (ctx.allows (snare) && rng.chance (0.25f + 0.5f * ctx.build (step)))
                place (p, snare, step, ctx.velocity (step, 0.75f), 0.0f);
        }

        // Crash markers accumulating towards the landing.
        const int markers[] = { ctx.numSteps / 2, (ctx.numSteps * 3) / 4, ctx.numSteps - 1 };

        for (int i = 0; i < 3; ++i)
        {
            const int step = markers[i];

            if (step <= 0 || step >= ctx.numSteps)
                continue;

            if (ctx.allows (crash) && rng.chance (0.6f + 0.4f * ctx.in))
                place (p, crash, step, ctx.velocity (step, 1.15f), 0.0f, true);
            else if (ctx.allows (open))
                place (p, open, step, ctx.velocity (step, 1.0f), 0.0f, true);
        }

        addKickAnchors (p, ctx, rng, 0.6f);

        if (ctx.spec.keepsBackbeat)
            addBackbeat (p, ctx);
    }

    void skeletonSwingFill (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int snare = ctx.primaryDrum (Drum::Snare);
        const int kick  = drumIndex (Drum::Kick);
        const int rim   = drumIndex (Drum::Rim);

        if (snare < 0)
            return;

        // Conversation: snare takes the syncopated positions, kick answers on
        // the strong ones. The swing offset itself is applied later.
        for (int step = 0; step < ctx.numSteps; ++step)
        {
            const bool strong  = (step % 4) == 0;
            const bool offbeat = (step % 4) == 2;
            const bool weak    = ! strong && ! offbeat;

            if (strong)
            {
                if (ctx.allows (kick) && rng.chance (0.6f + 0.25f * ctx.in))
                    place (p, kick, step, ctx.velocity (step, 1.05f), 0.0f, true);
            }
            else if (offbeat)
            {
                if (rng.chance (0.55f + 0.35f * ctx.spec.syncopation))
                    place (p, snare, step, ctx.velocity (step, 1.0f), 0.0f, true);
            }
            else if (weak && rng.chance (ctx.spec.ghostAmount * (0.4f + 0.6f * ctx.cx)))
            {
                const int lane = (ctx.allows (rim) && rng.chance (0.4f)) ? rim : snare;
                place (p, lane, step, ctx.velocity (step, 0.35f), 0.0f);
            }
        }

        if (ctx.spec.keepsBackbeat)
            addBackbeat (p, ctx);

        // Hat keeps the swung 8th pulse.
        const int hat = drumIndex (Drum::ClosedHat);

        if (ctx.allows (hat))
            for (int step = 0; step < ctx.numSteps; step += 2)
                if (rng.chance (0.7f))
                    place (p, hat, step, ctx.velocity (step, (step % 4) == 0 ? 0.85f : 0.6f), 0.0f);
    }

    void skeletonTripletFill (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int snare = ctx.primaryDrum (Drum::Snare);

        if (snare < 0)
            return;

        int lanes[4];
        int numLanes = 0;
        lanes[numLanes++] = snare;

        for (int d : { drumIndex (Drum::TomHigh), drumIndex (Drum::TomMid), drumIndex (Drum::TomLow) })
            if (ctx.allows (d) && numLanes < 4)
                lanes[numLanes++] = d;

        const float total = static_cast<float> (ctx.numSteps);
        const int   count = static_cast<int> (total / kTripletStep);
        const int   perGroup = 3;

        // Coarser triplets at low complexity: play every other triplet.
        const int skip = ctx.cx < 0.3f ? 2 : 1;

        for (int i = 0; i < count; i += skip)
        {
            const float position = static_cast<float> (i) * kTripletStep;

            if (position >= total)
                break;

            const int step    = static_cast<int> (position);
            const bool first  = (i % perGroup) == 0;
            const int  lane   = first ? lanes[0]
                                      : lanes[(i / perGroup + i) % std::max (1, numLanes)];

            if (! first && ! rng.chance (0.6f + 0.4f * ctx.cx))
                continue;

            placeAt (p, lane, position, ctx.velocity (step, first ? 1.15f : 0.8f), first);
        }

        addKickAnchors (p, ctx, rng, 0.45f);
    }

    void skeletonPolyrhythmic (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int hat   = ctx.allows (drumIndex (Drum::ClosedHat)) ? drumIndex (Drum::ClosedHat) : -1;
        const int snare = ctx.allows (drumIndex (Drum::Snare)) ? drumIndex (Drum::Snare) : -1;
        const int kick  = ctx.allows (drumIndex (Drum::Kick)) ? drumIndex (Drum::Kick) : -1;

        int tom = -1;

        for (int d : { drumIndex (Drum::TomMid), drumIndex (Drum::TomLow), drumIndex (Drum::TomHigh) })
        {
            if (ctx.allows (d))
            {
                tom = d;
                break;
            }
        }

        // Layer A: 3-step cycle. Layer B: 5-step cycle. Layer C: straight 4.
        // They only line up again on the landing, which is the whole point.
        const int cycleA = 3;
        const int cycleB = ctx.cx > 0.6f ? 5 : 6;

        for (int step = 0; step < ctx.numSteps; ++step)
        {
            if (hat >= 0 && (step % cycleA) == 0)
                place (p, hat, step, ctx.velocity (step, 0.95f), 0.0f, true);

            if (tom >= 0 && (step % cycleB) == 0)
                place (p, tom, step, ctx.velocity (step, 1.05f), 0.0f, true);

            if (snare >= 0 && (step % 4) == 2 && rng.chance (0.5f + 0.4f * ctx.cx))
                place (p, snare, step, ctx.velocity (step, 0.85f), 0.0f);

            if (kick >= 0 && (step % 8) == 0)
                place (p, kick, step, ctx.velocity (step, 1.0f), 0.0f, true);
        }

        // Everything resolves together on the last step.
        const int last = ctx.numSteps - 1;

        for (int d : { hat, tom, snare, kick })
            if (d >= 0)
                place (p, d, last, ctx.velocity (last, 1.2f), 0.0f, true);
    }

    void skeletonShuffleFill (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        const int snare = ctx.primaryDrum (Drum::Snare);
        const int kick  = drumIndex (Drum::Kick);
        const int hat   = drumIndex (Drum::ClosedHat);

        if (snare < 0)
            return;

        // Shuffle grid: the "1" and the "a" of every beat (0 and 2/3).
        for (int beat = 0; beat * 4 < ctx.numSteps; ++beat)
        {
            const float beatStart = static_cast<float> (beat * 4);
            const int   beatStep  = beat * 4;

            if (ctx.allows (hat))
            {
                placeAt (p, hat, beatStart, ctx.velocity (beatStep, 0.9f), true);
                placeAt (p, hat, beatStart + 2.0f + kTripletStep, ctx.velocity (beatStep, 0.65f));
            }

            if (ctx.allows (kick) && rng.chance (0.65f))
                placeAt (p, kick, beatStart, ctx.velocity (beatStep, 1.05f), true);

            // Syncopated kick on the shuffled "and".
            if (ctx.allows (kick) && rng.chance (ctx.spec.syncopation * 0.8f))
                placeAt (p, kick, beatStart + 2.0f + kTripletStep * 0.5f,
                         ctx.velocity (beatStep, 0.8f));

            if (rng.chance (0.6f + 0.3f * ctx.cx))
                placeAt (p, snare, beatStart + 2.0f, ctx.velocity (beatStep + 2, 1.05f), true);

            // Ghost shuffle underneath.
            if (rng.chance (ctx.spec.ghostAmount))
                placeAt (p, snare, beatStart + 1.0f + kTripletStep,
                         ctx.velocity (beatStep + 1, 0.35f));
        }

        if (ctx.spec.keepsBackbeat)
            addBackbeat (p, ctx);
    }

    void skeletonFreestyle (FillPattern& p, const FillGenerator::Context& ctx, Rng& rng)
    {
        // Freestyle is random, but it is not noise: we build one motif cell and
        // repeat it with growing variation, so the ear still hears an idea.
        const int cellLength = ctx.grouping;

        struct CellSlot { int drum; int level; }; // level 0 = none, 1 = ghost, 2 = hit, 3 = accent
        std::vector<CellSlot> cell (static_cast<size_t> (cellLength), CellSlot { -1, 0 });

        float weights[kNumDrums];

        for (int i = 0; i < kNumDrums; ++i)
            weights[i] = ctx.weight (i);

        const float density = std::clamp (ctx.spec.baseDensity * (0.45f + 0.9f * ctx.cx), 0.1f, 1.0f);

        for (int i = 0; i < cellLength; ++i)
        {
            const bool onBeat = (i % 2) == 0;
            const float p2    = density * (onBeat ? 1.0f : ctx.spec.syncopation + 0.35f);

            if (! rng.chance (p2))
                continue;

            const int drum = rng.pickWeighted (weights, kNumDrums);

            if (drum < 0)
                continue;

            const int level = (i == 0) ? 3 : (rng.chance (ctx.spec.ghostAmount) ? 1 : 2);
            cell[static_cast<size_t> (i)] = CellSlot { drum, level };
        }

        // At low complexity the cell can roll out completely empty - anchor it
        // so a Freestyle fill always has at least an idea to vary.
        if (cell[0].level == 0)
        {
            const int drum = rng.pickWeighted (weights, kNumDrums);

            if (drum >= 0)
                cell[0] = CellSlot { drum, 3 };
        }

        const float variation = 0.12f + 0.45f * ctx.cx;

        for (int step = 0; step < ctx.numSteps; ++step)
        {
            CellSlot slot = cell[static_cast<size_t> (step % cellLength)];

            // Variation grows through the fill, and the last group opens up.
            const float t = ctx.build (step);

            if (rng.chance (variation * (0.4f + 0.6f * t)))
            {
                if (slot.level == 0)
                {
                    const int drum = rng.pickWeighted (weights, kNumDrums);
                    slot = CellSlot { drum, rng.chance (0.4f) ? 1 : 2 };
                }
                else if (rng.chance (0.3f))
                {
                    slot.level = 0;
                }
                else
                {
                    slot.drum = rng.pickWeighted (weights, kNumDrums);
                }
            }

            if (slot.level == 0 || slot.drum < 0)
                continue;

            const float emphasis = slot.level == 1 ? 0.35f : (slot.level == 3 ? 1.15f : 0.9f);
            place (p, slot.drum, step, ctx.velocity (step, emphasis), 0.0f, slot.level == 3);

            if (slot.level >= 2 && ! isCymbal (slot.drum)
                && rng.chance (ctx.ratchet * t))
            {
                placeRoll (p, slot.drum, step, 2,
                           ctx.velocity (step, 0.6f), ctx.velocity (step, 1.0f));
            }
        }
    }
}

//==============================================================================
void FillGenerator::buildSkeleton (FillPattern& p, const Context& ctx, Rng& rng)
{
    switch (ctx.settings.type)
    {
        case FillType::SnareRoll:       skeletonSnareRoll   (p, ctx, rng); break;
        case FillType::TomFill:         skeletonTomFill     (p, ctx, rng); break;
        case FillType::HiHatChop:       skeletonHiHatChop   (p, ctx, rng); break;
        case FillType::KickRoll:        skeletonKickRoll    (p, ctx, rng); break;
        case FillType::CymbalCrash:     skeletonCymbalCrash (p, ctx, rng); break;
        case FillType::SwingFill:       skeletonSwingFill   (p, ctx, rng); break;
        case FillType::TripletFill:     skeletonTripletFill (p, ctx, rng); break;
        case FillType::Polyrhythmic:    skeletonPolyrhythmic(p, ctx, rng); break;
        case FillType::ShuffleFill:     skeletonShuffleFill (p, ctx, rng); break;
        case FillType::FreestyleRandom: skeletonFreestyle   (p, ctx, rng); break;
        default:                        skeletonSnareRoll   (p, ctx, rng); break;
    }
}

//==============================================================================
void FillGenerator::applyGroove (FillPattern& p, const Context& ctx, Rng& rng)
{
    if (! ctx.settings.followInputGroove || ! ctx.groove.valid)
        return;

    // Emphasise the positions the source pattern already emphasises: the fill
    // lands in the same pocket instead of fighting it.
    for (auto& n : p.getNotes())
    {
        const float accent = ctx.groove.accentAt (n.step, ctx.numSteps);
        const float gain   = 1.0f + 0.22f * (accent - 0.4f);
        n.velocity = std::clamp (static_cast<int> (std::lround (n.velocity * gain)), 1, 127);
    }

    // If the source has a clear backbeat, protect it inside the fill unless
    // the template is explicitly meant to abandon it.
    if (ctx.groove.hasBackbeat && ctx.spec.keepsBackbeat)
        addBackbeat (p, ctx);

    // Borrow a little of the source's own timing looseness.
    if (ctx.groove.humanJitter > 0.01f)
    {
        for (auto& n : p.getNotes())
            n.offset += rng.gaussian() * ctx.groove.humanJitter * 0.5f;
    }
}

//==============================================================================
void FillGenerator::applyDynamics (FillPattern& p, const Context& ctx)
{
    const float curve = ctx.settings.velocityCurve;

    for (auto& n : p.getNotes())
    {
        float x = static_cast<float> (n.velocity) / 127.0f;

        if (curve > 0.5f)
        {
            // S-curve: quiet notes get quieter, loud notes get louder.
            const float amount = (curve - 0.5f) * 2.0f;
            const float s = x * x * (3.0f - 2.0f * x);
            x = x + (s - x) * amount;
        }
        else if (curve < 0.5f)
        {
            // Compressed: everything moves towards the middle.
            const float amount = (0.5f - curve) * 2.0f;
            x = x + (std::sqrt (x) - x) * amount;
        }

        if (n.accent)
            x = std::min (1.0f, x + 0.06f + 0.06f * ctx.in);

        n.velocity = std::clamp (static_cast<int> (std::lround (x * 127.0f)), 1, 127);
    }
}

//==============================================================================
void FillGenerator::applyHumanisation (FillPattern& p, const Context& ctx, Rng& rng)
{
    const float swingAmount = std::clamp (ctx.settings.swing + ctx.spec.swingBias
                                          + (ctx.settings.followInputGroove && ctx.groove.valid
                                                 ? ctx.groove.swing * 0.7f : 0.0f),
                                          0.0f, 1.0f);

    const float velRandom = ctx.settings.velocityRandomness;
    const float jitter    = ctx.settings.timingJitter;

    for (auto& n : p.getNotes())
    {
        if (n.userEdited)
            continue;

        // Swing: push the off-beat sub-divisions later. Per-channel swing lets
        // the hats shuffle while the kick stays straight.
        const float channelSwing = ctx.settings.channelSwing[static_cast<size_t> (
                                       std::clamp (n.drum, 0, kNumDrums - 1))];
        const float totalSwing = std::clamp (swingAmount + channelSwing, 0.0f, 1.0f);

        if (totalSwing > 0.001f && (n.step % 2) == 1)
            n.offset += totalSwing * 0.3333f;

        // Micro timing. Cymbals drift a touch more, kicks stay tight.
        if (jitter > 0.0f)
        {
            const float scale = isCymbal (n.drum) ? 0.14f
                              : (n.drum == drumIndex (Drum::Kick) ? 0.05f : 0.09f);
            n.offset += rng.gaussian() * jitter * scale;
        }

        // Velocity randomness, scaled so accents stay accents.
        if (velRandom > 0.0f)
        {
            const float spread = n.accent ? 18.0f : 34.0f;
            const float delta  = rng.gaussian() * velRandom * spread;
            n.velocity = std::clamp (static_cast<int> (std::lround (n.velocity + delta)), 1, 127);
        }

        n.offset = std::clamp (n.offset, -0.45f, 0.95f);
    }
}

//==============================================================================
void FillGenerator::applyTransition (FillPattern& p, const Context& ctx, Rng& rng)
{
    auto& notes = p.getNotes();
    const int n = ctx.numSteps;

    switch (ctx.settings.transition)
    {
        case TransitionMode::Seamless:
        {
            // Clear the quiet clutter right before the downbeat so the landing
            // has room, but keep the accents that lead into it.
            const float window = ctx.settings.crossfadeSteps;
            const float cutoff = static_cast<float> (n) - window;

            notes.erase (std::remove_if (notes.begin(), notes.end(),
                                         [cutoff] (const Note& note)
                                         {
                                             return ! note.userEdited
                                                 && note.position() >= cutoff
                                                 && ! note.accent
                                                 && note.velocity < 70;
                                         }),
                         notes.end());
            break;
        }

        case TransitionMode::BuildUp:
        {
            // Intro shape: almost nothing at the start, everything at the end.
            notes.erase (std::remove_if (notes.begin(), notes.end(),
                                         [&] (const Note& note)
                                         {
                                             if (note.userEdited)
                                                 return false;

                                             const float t = static_cast<float> (note.step)
                                                           / static_cast<float> (std::max (1, n));
                                             return t < 0.33f && ! note.accent && rng.chance (0.55f);
                                         }),
                         notes.end());

            for (auto& note : notes)
            {
                if (note.userEdited)
                    continue;

                const float t = static_cast<float> (note.step) / static_cast<float> (std::max (1, n));
                const float ramp = 0.4f + 0.6f * t;
                note.velocity = std::clamp (static_cast<int> (std::lround (note.velocity * ramp)), 1, 127);
            }
            break;
        }

        case TransitionMode::Breakdown:
        {
            // Strip it back: keep the accents and the skeleton, drop the rest.
            notes.erase (std::remove_if (notes.begin(), notes.end(),
                                         [&] (const Note& note)
                                         {
                                             if (note.userEdited || note.accent)
                                                 return false;

                                             return note.velocity < 80 || rng.chance (0.45f);
                                         }),
                         notes.end());

            for (auto& note : notes)
                if (! note.userEdited)
                    note.velocity = std::clamp (static_cast<int> (std::lround (note.velocity * 0.82f)), 1, 127);
            break;
        }

        case TransitionMode::None:
        default:
            break;
    }

    // Landing hit on beat 1 of the next pattern.
    const bool wantsLanding = ctx.settings.landingCrash
                           && ctx.settings.transition != TransitionMode::None
                           && ctx.settings.transition != TransitionMode::Breakdown;

    if (wantsLanding && rng.chance (ctx.spec.crashOnLand))
    {
        int landingDrum = drumIndex (Drum::Crash);

        if (! ctx.settings.focus[static_cast<size_t> (landingDrum)])
            landingDrum = ctx.settings.focus[static_cast<size_t> (drumIndex (Drum::Kick))]
                            ? drumIndex (Drum::Kick) : drumIndex (Drum::Snare);

        p.setLanding (landingDrum, std::clamp (100 + static_cast<int> (ctx.in * 27.0f), 1, 127));
    }
}

//==============================================================================
void FillGenerator::restoreLockedLanes (FillPattern& p, const FillPattern& previous,
                                        const FillSettings& settings)
{
    if (! settings.anyLocked())
        return;

    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        if (! settings.locked[static_cast<size_t> (drum)])
            continue;

        p.clearDrum (drum);

        for (const auto& n : previous.getNotes())
            if (n.drum == drum && n.step < p.getNumSteps())
                p.addNote (n);
    }
}

//==============================================================================
FillPattern FillGenerator::morph (const FillPattern& a, const FillPattern& b, float amount)
{
    amount = std::clamp (amount, 0.0f, 1.0f);

    FillPattern out (a.getNumSteps());
    out.setStepsPerBeat (a.getStepsPerBeat());

    // Notes are kept or dropped by a stable per-note hash, so sweeping the
    // morph slider fades one fill into the other instead of re-rolling both.
    for (const auto& n : a.getNotes())
        if (noteHash (n) >= amount)
            out.addNote (n);

    for (const auto& n : b.getNotes())
    {
        if (noteHash (n) < amount)
        {
            // Where both fills hit the same cell, blend the velocities.
            const int existing = out.velocityAt (n.drum, n.step);

            if (existing > 0)
            {
                Note blended = n;
                blended.velocity = std::clamp (static_cast<int> (std::lround (
                                       existing * (1.0f - amount) + n.velocity * amount)), 1, 127);
                out.removeNotesAt (n.drum, n.step);
                out.addNote (blended);
            }
            else
            {
                out.addNote (n);
            }
        }
    }

    out.hasLanding = amount < 0.5f ? a.hasLanding : b.hasLanding;
    out.landing    = amount < 0.5f ? a.landing    : b.landing;
    out.sort();
    return out;
}

//==============================================================================
FillPattern FillGenerator::generate (const FillSettings& settingsIn,
                                     const GrooveInfo& groove,
                                     const FillPattern* previous)
{
    FillSettings settings = settingsIn;
    settings.clampAll();

    int steps = settings.lengthSteps;

    if (settings.matchInputLength && groove.valid)
        steps = FillPattern::clampSteps (groove.numSteps);

    auto makeContext = [&] (FillType type)
    {
        Context ctx { settings, templateSpec (type), groove };
        ctx.settings.type = type;
        ctx.numSteps = steps;
        ctx.cx = settings.complexityNorm();
        ctx.in = settings.intensityNorm();
        ctx.stride = ctx.cx < 0.18f ? 4 : (ctx.cx < 0.42f ? 2 : 1);
        ctx.ratchet = ctx.cx < 0.45f ? 0.0f
                                     : ctx.spec.ratchetChance * ((ctx.cx - 0.45f) / 0.55f);
        ctx.grouping = std::max (2, std::min (ctx.spec.grouping, steps));
        return ctx;
    };

    auto renderSkeleton = [&] (FillType type, uint64_t salt)
    {
        FillPattern p (steps);
        const Context ctx = makeContext (type);
        Rng rng (mixSeed (settings.seed, salt));
        buildSkeleton (p, ctx, rng);
        return p;
    };

    //--------------------------------------------------------------------------
    // 1 + 2: skeleton (and optional morph partner)
    FillPattern pattern = renderSkeleton (settings.type, 0x5F11ULL);

    if (settings.morphEnabled && settings.morphAmount > 0.0f
        && settings.morphType != settings.type)
    {
        FillPattern other = renderSkeleton (settings.morphType, 0xB0B2ULL);
        pattern = morph (pattern, other, settings.morphAmount);
    }

    const Context ctx = makeContext (settings.type);

    // Safety net: extreme settings (minimum complexity, a single focused lane,
    // a short fill) can leave the skeleton with nothing. A fill that generates
    // silence is never the right answer, so anchor the phrase instead.
    if (pattern.isEmpty())
    {
        const int drum = ctx.primaryDrum (Drum::Snare);

        if (drum >= 0)
        {
            place (pattern, drum, 0, ctx.velocity (0, 1.1f), 0.0f, true);

            if (steps > 1)
                place (pattern, drum, steps - 1, ctx.velocity (steps - 1, 1.2f), 0.0f, true);
        }
    }

    //--------------------------------------------------------------------------
    // 3 - 6: shaping stages, each with its own derived seed
    Rng grooveRng     (mixSeed (settings.seed, 0x6300ULL));
    Rng humaniseRng   (mixSeed (settings.seed, 0x4855ULL));
    Rng transitionRng (mixSeed (settings.seed, 0x7241ULL));

    applyGroove       (pattern, ctx, grooveRng);
    applyDynamics     (pattern, ctx);
    applyHumanisation (pattern, ctx, humaniseRng);
    applyTransition   (pattern, ctx, transitionRng);

    //--------------------------------------------------------------------------
    // 7: locked lanes win over anything the generator just wrote
    if (previous != nullptr)
        restoreLockedLanes (pattern, *previous, settings);

    pattern.sort();
    pattern.name = templateSpec (settings.type).name;
    return pattern;
}

//==============================================================================
FillPattern FillGenerator::evolve (const FillPattern& source,
                                   const FillSettings& settingsIn,
                                   const GrooveInfo& groove,
                                   uint64_t seed)
{
    FillSettings settings = settingsIn;
    settings.clampAll();

    FillPattern out = source;
    Rng rng (mixSeed (seed, 0xE701ULL));

    const float mutationRate = 0.12f + 0.18f * settings.complexityNorm();
    auto& notes = out.getNotes();

    for (auto& n : notes)
    {
        // Hand placed notes and locked lanes are never touched by Evolve.
        if (n.userEdited || settings.locked[static_cast<size_t> (std::clamp (n.drum, 0, kNumDrums - 1))])
            continue;

        if (! rng.chance (mutationRate))
            continue;

        const float roll = rng.nextFloat();

        if (roll < 0.45f)
        {
            // Velocity nudge.
            n.velocity = std::clamp (n.velocity + static_cast<int> (std::lround (rng.gaussian() * 22.0f)), 1, 127);
        }
        else if (roll < 0.72f)
        {
            // Timing shift by one step, staying inside the fill.
            const int shift = rng.chance (0.5f) ? -1 : 1;
            const int target = n.step + shift;

            if (target >= 0 && target < out.getNumSteps())
                n.step = target;
        }
        else if (roll < 0.86f)
        {
            // Move to a neighbouring lane in the same family (tom -> tom etc).
            if (isTom (n.drum))
            {
                const int toms[3] = { drumIndex (Drum::TomLow), drumIndex (Drum::TomMid), drumIndex (Drum::TomHigh) };
                const int pick = toms[rng.nextInt (3)];

                if (settings.focus[static_cast<size_t> (pick)])
                    n.drum = pick;
            }
            else
            {
                n.offset = std::clamp (n.offset + rng.bipolar() * 0.15f, -0.45f, 0.95f);
            }
        }
        else
        {
            n.velocity = 0; // marked for removal below
        }
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.velocity <= 0; }),
                 notes.end());

    //--------------------------------------------------------------------------
    // Add a couple of fresh hits so Evolve grows the fill as well as pruning it.
    float weights[kNumDrums];

    for (int i = 0; i < kNumDrums; ++i)
        weights[i] = settings.focus[static_cast<size_t> (i)]
                       ? templateSpec (settings.type).weight[static_cast<size_t> (i)] : 0.0f;

    const int additions = 1 + rng.nextInt (2 + static_cast<int> (settings.complexity / 3.0f));

    for (int i = 0; i < additions; ++i)
    {
        const int drum = rng.pickWeighted (weights, kNumDrums);

        if (drum < 0 || settings.locked[static_cast<size_t> (drum)])
            continue;

        const int step = rng.nextInt (out.getNumSteps());
        const float t  = static_cast<float> (step) / static_cast<float> (std::max (1, out.getNumSteps()));
        const int vel  = std::clamp (static_cast<int> (std::lround (
                             (54.0f + 46.0f * settings.intensityNorm()) * (0.7f + 0.5f * t))), 1, 127);

        place (out, drum, step, vel);
    }

    // Keep the groove promise: a light re-humanisation of the changed notes.
    if (groove.valid && settings.followInputGroove)
    {
        for (auto& n : notes)
        {
            if (n.userEdited)
                continue;

            const float accent = groove.accentAt (n.step, out.getNumSteps());
            n.velocity = std::clamp (static_cast<int> (std::lround (n.velocity * (1.0f + 0.1f * (accent - 0.5f)))), 1, 127);
        }
    }

    out.sort();
    return out;
}

} // namespace dfg
