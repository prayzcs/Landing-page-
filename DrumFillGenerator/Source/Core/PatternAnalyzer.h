/*
  ==============================================================================

    PatternAnalyzer.h
    Listens to the incoming pattern (from a DAW clip, the Loop Generator, or
    live MIDI) and extracts the groove so generated fills can respect it.

  ==============================================================================
*/

#pragma once

#include "FillPattern.h"
#include "FillTemplates.h"

#include <array>
#include <string>

namespace dfg
{

struct GrooveInfo
{
    bool  valid          = false;
    int   numSteps       = 16;
    float swing          = 0.0f;   // 0 = straight, 1 = hard shuffle
    float density        = 0.0f;   // notes per step
    float syncopation    = 0.0f;   // 0 = all on-beat, 1 = all off-beat
    float averageVelocity = 100.0f;
    float dynamicRange   = 0.0f;   // 0 = flat, 1 = very dynamic
    float humanJitter    = 0.0f;   // average absolute micro-timing deviation (steps)
    bool  hasBackbeat    = false;  // snare on 2 & 4

    std::array<float, kNumDrums> channelWeight { };  // normalised histogram
    std::array<float, kMaxSteps> accentMap     { };  // 0..1 emphasis per step

    GrooveInfo()
    {
        channelWeight.fill (0.0f);
        accentMap.fill (0.0f);
    }

    /** Emphasis at a step of a fill of `fillSteps` length, time-scaled from
        the analysed pattern so a 16-step groove still guides a 32-step fill.
    */
    float accentAt (int step, int fillSteps) const noexcept
    {
        if (! valid || fillSteps <= 0 || numSteps <= 0)
            return 0.0f;

        const int mapped = (step * numSteps / fillSteps) % numSteps;
        return accentMap[static_cast<size_t> (std::clamp (mapped, 0, kMaxSteps - 1))];
    }

    /** One-line human readable description, shown by "Analyze Fill". */
    std::string describe() const;
};

class PatternAnalyzer
{
public:
    /** Analyses a captured pattern. Patterns with fewer than 3 notes are
        reported as invalid - there is not enough there to learn from.
    */
    static GrooveInfo analyse (const FillPattern& pattern);

    /** Explains, in plain language, why a generated fill works against the
        supplied groove (drives the "Analyze Fill" panel).
    */
    static std::string explainFill (const FillPattern& fill,
                                    const GrooveInfo& groove,
                                    FillType type,
                                    float complexity,
                                    float intensity);
};

} // namespace dfg
