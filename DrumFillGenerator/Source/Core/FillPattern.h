/*
  ==============================================================================

    FillPattern.h
    The data model for a fill (and for an analysed input pattern).

    A fill is stored as a note list rather than a boolean grid. That is what
    lets a fill contain flams, 32nd ratchets and triplets while the GUI still
    shows a tidy 32-step lane: every note carries a fractional `offset` in
    steps on top of its integer step index.

  ==============================================================================
*/

#pragma once

#include "DrumKit.h"
#include "Json.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace dfg
{

struct Note
{
    int   drum       = 0;     // index into drumTable()
    int   step       = 0;     // integer step [0, numSteps)
    float offset     = 0.0f;  // sub-step offset in steps, (-0.5 .. +0.99]
    int   velocity   = 100;   // 1 .. 127
    float lengthSteps = 0.5f; // note length for MIDI export
    bool  accent     = false; // marked accent - the GUI outlines these
    bool  userEdited = false; // hand placed: survives Evolve untouched

    float position() const noexcept { return static_cast<float> (step) + offset; }
};

inline bool noteBefore (const Note& a, const Note& b) noexcept
{
    if (a.position() != b.position())
        return a.position() < b.position();

    return a.drum < b.drum;
}

/** Valid fill lengths (in 16th steps). */
inline constexpr int kMinSteps = 8;
inline constexpr int kMaxSteps = 32;

class FillPattern
{
public:
    FillPattern() = default;
    explicit FillPattern (int steps) : numSteps (clampSteps (steps)) {}

    static int clampSteps (int steps) noexcept
    {
        if (steps <= 8)  return 8;
        if (steps <= 16) return 16;
        return 32;
    }

    //==========================================================================
    int  getNumSteps() const noexcept   { return numSteps; }
    void setNumSteps (int steps) noexcept
    {
        numSteps = clampSteps (steps);
        removeNotesOutsideRange();
    }

    /** Steps per quarter note. 4 == the fill grid is 16th notes. */
    int  getStepsPerBeat() const noexcept { return stepsPerBeat; }
    void setStepsPerBeat (int s) noexcept { stepsPerBeat = std::max (1, s); }

    double lengthInBeats() const noexcept
    {
        return static_cast<double> (numSteps) / static_cast<double> (stepsPerBeat);
    }

    //==========================================================================
    const std::vector<Note>& getNotes() const noexcept { return notes; }
    std::vector<Note>&       getNotes()       noexcept { return notes; }

    bool isEmpty() const noexcept { return notes.empty(); }
    int  size()    const noexcept { return static_cast<int> (notes.size()); }

    void clear() noexcept { notes.clear(); landing = Note(); hasLanding = false; }

    void addNote (const Note& n)
    {
        if (n.step < 0 || n.step >= numSteps)
            return;

        Note copy = n;
        copy.velocity = std::clamp (copy.velocity, 1, 127);
        copy.offset   = std::clamp (copy.offset, -0.49f, 0.99f);
        notes.push_back (copy);
    }

    void addNote (int drum, int step, int velocity, float offset = 0.0f, bool accent = false)
    {
        Note n;
        n.drum     = drum;
        n.step     = step;
        n.velocity = velocity;
        n.offset   = offset;
        n.accent   = accent;
        addNote (n);
    }

    /** True when the given lane/step cell already holds a note. */
    bool hasNoteAt (int drum, int step) const noexcept
    {
        for (const auto& n : notes)
            if (n.drum == drum && n.step == step)
                return true;

        return false;
    }

    int countAt (int drum, int step) const noexcept
    {
        int count = 0;

        for (const auto& n : notes)
            if (n.drum == drum && n.step == step)
                ++count;

        return count;
    }

    /** Highest velocity found in the cell, or 0 when empty. */
    int velocityAt (int drum, int step) const noexcept
    {
        int v = 0;

        for (const auto& n : notes)
            if (n.drum == drum && n.step == step)
                v = std::max (v, n.velocity);

        return v;
    }

    void removeNotesAt (int drum, int step)
    {
        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [drum, step] (const Note& n)
                                     { return n.drum == drum && n.step == step; }),
                     notes.end());
    }

    /** GUI cell click: adds a note when empty, clears the cell when not.
        Returns true when a note was added.
    */
    bool toggleNoteAt (int drum, int step, int velocity = 110)
    {
        if (hasNoteAt (drum, step))
        {
            removeNotesAt (drum, step);
            return false;
        }

        Note n;
        n.drum       = drum;
        n.step       = step;
        n.velocity   = velocity;
        n.userEdited = true;
        addNote (n);
        return true;
    }

    void clearDrum (int drum)
    {
        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [drum] (const Note& n) { return n.drum == drum; }),
                     notes.end());
    }

    /** Moves every note of one lane/step cell to another cell (drag editing). */
    void moveCell (int fromDrum, int fromStep, int toDrum, int toStep)
    {
        if (toStep < 0 || toStep >= numSteps || toDrum < 0 || toDrum >= kNumDrums)
            return;

        if (fromDrum == toDrum && fromStep == toStep)
            return;

        removeNotesAt (toDrum, toStep);

        for (auto& n : notes)
        {
            if (n.drum == fromDrum && n.step == fromStep)
            {
                n.drum       = toDrum;
                n.step       = toStep;
                n.userEdited = true;
            }
        }
    }

    void sort() { std::stable_sort (notes.begin(), notes.end(), noteBefore); }

    /** Number of lanes that carry at least one note. */
    int activeDrumCount() const noexcept
    {
        bool seen[kNumDrums] = {};

        for (const auto& n : notes)
            if (n.drum >= 0 && n.drum < kNumDrums)
                seen[n.drum] = true;

        int count = 0;

        for (bool b : seen)
            if (b)
                ++count;

        return count;
    }

    float density() const noexcept
    {
        if (numSteps <= 0)
            return 0.0f;

        return static_cast<float> (notes.size()) / static_cast<float> (numSteps);
    }

    //==========================================================================
    /** Optional crash/accent that lands on beat 1 of the *next* pattern.
        Stored separately because it sits outside the fill's own step range.
    */
    bool  hasLanding = false;
    Note  landing {};

    void setLanding (int drum, int velocity)
    {
        hasLanding      = true;
        landing         = Note();
        landing.drum    = drum;
        landing.velocity = std::clamp (velocity, 1, 127);
        landing.step    = 0;
        landing.accent  = true;
        landing.lengthSteps = 4.0f;
    }

    //==========================================================================
    std::string name;   // display / preset name
    std::string notesText; // free-form user description

private:
    void removeNotesOutsideRange()
    {
        const int limit = numSteps;
        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [limit] (const Note& n)
                                     { return n.step < 0 || n.step >= limit; }),
                     notes.end());
    }

    int numSteps     = 32;
    int stepsPerBeat = 4;
    std::vector<Note> notes;
};

//==============================================================================
/** Renders a pattern to a standard MIDI file (format 0) in memory.
    `includeLanding` appends the transition crash one step after the fill ends.
*/
std::vector<uint8_t> renderMidiFile (const FillPattern& pattern,
                                     double bpm,
                                     bool includeLanding = true);

/** Pattern <-> JSON, used by presets, the undo history and plugin state. */
JsonValue   patternToJson   (const FillPattern& pattern);
FillPattern patternFromJson (const JsonValue& json);

} // namespace dfg
