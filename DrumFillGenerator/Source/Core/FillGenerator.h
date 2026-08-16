/*
  ==============================================================================

    FillGenerator.h
    Turns a template + Complexity/Intensity + an analysed groove into notes.

    Generation runs as a pipeline:

      1. skeleton     - template specific, this is where the musical idea lives
      2. morph        - optional crossfade with a second template's skeleton
      3. groove       - borrow swing and accent positions from the input pattern
      4. dynamics     - intensity shaping + velocity curve
      5. humanisation - velocity randomness, micro timing, per-channel swing
      6. transition   - seamless / build-up / breakdown handling + landing hit
      7. locks        - locked lanes are restored from the previous fill

    Every stage draws from a seed derived from settings.seed, so the same seed
    with the same settings always produces exactly the same fill - on every
    platform, because Rng does not rely on <random> distributions.

  ==============================================================================
*/

#pragma once

#include "FillPattern.h"
#include "FillSettings.h"
#include "PatternAnalyzer.h"
#include "Rng.h"

namespace dfg
{

class FillGenerator
{
public:
    /** Derived per-generation state shared by the template skeletons. */
    struct Context;

    /** Generates a fill.
        @param settings   the panel state
        @param groove     analysed input pattern (pass a default GrooveInfo when none)
        @param previous   previous fill - only used to restore locked lanes
    */
    static FillPattern generate (const FillSettings& settings,
                                 const GrooveInfo& groove = GrooveInfo(),
                                 const FillPattern* previous = nullptr);

    /** Slightly mutates an existing fill: nudges velocities, shifts a few hits,
        drops and adds a couple of notes. Hand-edited notes are left alone.
    */
    static FillPattern evolve (const FillPattern& source,
                               const FillSettings& settings,
                               const GrooveInfo& groove,
                               uint64_t seed);

    /** Deterministic crossfade between two note sets (used by fill morphing). */
    static FillPattern morph (const FillPattern& a,
                              const FillPattern& b,
                              float amount);

private:
    static void buildSkeleton      (FillPattern&, const Context&, Rng&);
    static void applyGroove        (FillPattern&, const Context&, Rng&);
    static void applyDynamics      (FillPattern&, const Context&);
    static void applyHumanisation  (FillPattern&, const Context&, Rng&);
    static void applyTransition    (FillPattern&, const Context&, Rng&);
    static void restoreLockedLanes (FillPattern&, const FillPattern& previous, const FillSettings&);
};

} // namespace dfg
