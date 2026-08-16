/*
  ==============================================================================

    PatternAnalyzer.cpp

  ==============================================================================
*/

#include "PatternAnalyzer.h"

#include <cmath>
#include <cstdio>

namespace dfg
{

GrooveInfo PatternAnalyzer::analyse (const FillPattern& pattern)
{
    GrooveInfo info;

    const auto& notes = pattern.getNotes();

    if (notes.size() < 3)
        return info;

    info.valid    = true;
    info.numSteps = pattern.getNumSteps();
    info.density  = pattern.density();

    //--------------------------------------------------------------------------
    // Channel histogram
    float total = 0.0f;

    for (const auto& n : notes)
    {
        if (n.drum < 0 || n.drum >= kNumDrums)
            continue;

        info.channelWeight[static_cast<size_t> (n.drum)] += 1.0f;
        total += 1.0f;
    }

    if (total > 0.0f)
        for (auto& w : info.channelWeight)
            w /= total;

    //--------------------------------------------------------------------------
    // Velocity statistics
    float velSum = 0.0f;
    int   minVel = 127;
    int   maxVel = 1;

    for (const auto& n : notes)
    {
        velSum += static_cast<float> (n.velocity);
        minVel = std::min (minVel, n.velocity);
        maxVel = std::max (maxVel, n.velocity);
    }

    info.averageVelocity = velSum / static_cast<float> (notes.size());
    info.dynamicRange    = std::clamp (static_cast<float> (maxVel - minVel) / 100.0f, 0.0f, 1.0f);

    //--------------------------------------------------------------------------
    // Swing: how late the off-beat 8ths sit compared to the on-beat ones.
    // A shuffled pattern pushes every odd 8th (step 2, 6, 10 ...) forwards.
    float offbeatOffsetSum = 0.0f;
    int   offbeatCount     = 0;
    float jitterSum        = 0.0f;

    for (const auto& n : notes)
    {
        jitterSum += std::fabs (n.offset);

        if ((n.step % 4) == 2)
        {
            offbeatOffsetSum += n.offset;
            ++offbeatCount;
        }
    }

    info.humanJitter = jitterSum / static_cast<float> (notes.size());

    if (offbeatCount > 0)
    {
        // A full shuffle delays the off-beat by 1/3 of a step.
        const float mean = offbeatOffsetSum / static_cast<float> (offbeatCount);
        info.swing = std::clamp (mean / 0.3333f, 0.0f, 1.0f);
    }

    //--------------------------------------------------------------------------
    // Syncopation + accent map
    float onBeatEnergy  = 0.0f;
    float offBeatEnergy = 0.0f;
    float peak          = 0.0f;

    for (const auto& n : notes)
    {
        const float energy = static_cast<float> (n.velocity);

        if ((n.step % 4) == 0)
            onBeatEnergy += energy;
        else
            offBeatEnergy += energy;

        const size_t idx = static_cast<size_t> (std::clamp (n.step, 0, kMaxSteps - 1));
        info.accentMap[idx] += energy;
        peak = std::max (peak, info.accentMap[idx]);
    }

    if (peak > 0.0f)
        for (auto& a : info.accentMap)
            a /= peak;

    const float energySum = onBeatEnergy + offBeatEnergy;

    if (energySum > 0.0f)
        info.syncopation = std::clamp (offBeatEnergy / energySum, 0.0f, 1.0f);

    //--------------------------------------------------------------------------
    // Backbeat detection: snare (or clap) on beats 2 and 4 of the first bar.
    const int snare = drumIndex (Drum::Snare);
    const int clap  = drumIndex (Drum::Clap);

    auto hitOn = [&] (int step)
    {
        return pattern.hasNoteAt (snare, step) || pattern.hasNoteAt (clap, step);
    };

    info.hasBackbeat = hitOn (4) && hitOn (12);

    return info;
}

//==============================================================================
std::string GrooveInfo::describe() const
{
    if (! valid)
        return "No input pattern detected - fills use the panel settings only.";

    char buffer[320];

    const char* feel = swing > 0.55f ? "shuffled"
                     : swing > 0.2f  ? "lightly swung"
                                     : "straight";

    const char* weight = density > 1.2f ? "busy"
                       : density > 0.6f ? "medium"
                                        : "sparse";

    std::snprintf (buffer, sizeof (buffer),
                   "%d steps, %s feel (swing %.0f%%), %s groove (%.2f hits/step), "
                   "syncopation %.0f%%, %s backbeat, avg velocity %.0f.",
                   numSteps, feel, swing * 100.0f, weight, density,
                   syncopation * 100.0f, hasBackbeat ? "clear" : "no", averageVelocity);

    return buffer;
}

//==============================================================================
std::string PatternAnalyzer::explainFill (const FillPattern& fill,
                                          const GrooveInfo& groove,
                                          FillType type,
                                          float complexity,
                                          float intensity)
{
    const auto& spec = templateSpec (type);

    std::string text;
    text.reserve (700);

    char line[320];

    std::snprintf (line, sizeof (line), "%s - %s\n\n", spec.name, spec.description);
    text += line;

    // Where the energy sits.
    const int half = fill.getNumSteps() / 2;
    float firstHalf = 0.0f, secondHalf = 0.0f;

    for (const auto& n : fill.getNotes())
        (n.step < half ? firstHalf : secondHalf) += static_cast<float> (n.velocity);

    const float totalEnergy = firstHalf + secondHalf;
    const float buildRatio  = totalEnergy > 0.0f ? secondHalf / totalEnergy : 0.5f;

    std::snprintf (line, sizeof (line),
                   "- %d hits over %d steps (%.2f per step) across %d channels.\n",
                   fill.size(), fill.getNumSteps(), fill.density(), fill.activeDrumCount());
    text += line;

    std::snprintf (line, sizeof (line),
                   "- %.0f%% of the energy sits in the second half, so it %s into the landing.\n",
                   buildRatio * 100.0f,
                   buildRatio > 0.62f ? "clearly builds"
                                      : (buildRatio < 0.42f ? "front-loads and releases"
                                                            : "stays level"));
    text += line;

    // Ghost notes / dynamics.
    int ghosts = 0, accents = 0;

    for (const auto& n : fill.getNotes())
    {
        if (n.velocity < 55)
            ++ghosts;

        if (n.accent)
            ++accents;
    }

    std::snprintf (line, sizeof (line),
                   "- %d accents and %d ghost notes give it dynamic shape rather than a flat wall.\n",
                   accents, ghosts);
    text += line;

    std::snprintf (line, sizeof (line),
                   "- Complexity %.0f/10 sets the sub-division, Intensity %.0f/10 sets the "
                   "velocity floor and how much the top end opens up.\n",
                   complexity, intensity);
    text += line;

    if (groove.valid)
    {
        std::snprintf (line, sizeof (line),
                       "- Input groove: %s\n  The fill borrows that swing and keeps its "
                       "accent positions, which is why it sits in the pocket.\n",
                       groove.describe().c_str());
        text += line;
    }
    else
    {
        text += "- No input pattern connected: send MIDI to the plugin and the fill will "
                "inherit the groove's swing and accents.\n";
    }

    if (fill.hasLanding)
        text += "- A landing hit is placed on beat 1 of the next pattern so the transition resolves.\n";

    return text;
}

} // namespace dfg
