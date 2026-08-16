#pragma once

#include "../Params.h"

// A simple (non-freeform) modulation matrix: a fixed number of slots, each
// routing one modulation source to one destination with a bipolar amount.
// This is deliberately not a full NxM matrix -- it covers the common case
// (a handful of active routings) with much simpler GUI and state.
class ModMatrix
{
public:
    enum Source { SrcNone = 0, SrcLFO1, SrcLFO2, SrcLFO3, SrcFilterEnv, SrcVelocity, SrcModWheel, SrcPitchBend };
    enum Destination { DstNone = 0, DstOsc1Pitch, DstOsc2Pitch, DstOsc1Morph, DstOsc2Morph, DstFilterCutoff, DstAmpLevel, DstSubLevel };

    struct Values
    {
        float lfo[Params::numLFOs] { 0.0f, 0.0f, 0.0f };
        float filterEnv = 0.0f;
        float velocity = 0.0f;
        float modWheel = 0.0f;
        float pitchBend = 0.0f;
    };

    struct Slot
    {
        int source = SrcNone;
        int destination = DstNone;
        float amount = 0.0f;
    };

    void setSlot (int index, int source, int destination, float amount) noexcept;

    // Sums amount * sourceValue for every slot routed to `destination`.
    float getModulation (int destination, const Values& values) const noexcept;

private:
    static float sourceValue (int source, const Values& values) noexcept;

    std::array<Slot, (size_t) Params::numModSlots> slots;
};
