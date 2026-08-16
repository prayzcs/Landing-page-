#include "ModMatrix.h"

void ModMatrix::setSlot (int index, int source, int destination, float amount) noexcept
{
    if (index < 0 || index >= (int) slots.size())
        return;

    slots[(size_t) index] = { source, destination, amount };
}

float ModMatrix::sourceValue (int source, const Values& values) noexcept
{
    switch (source)
    {
        case SrcLFO1:      return values.lfo[0];
        case SrcLFO2:      return values.lfo[1];
        case SrcLFO3:      return values.lfo[2];
        case SrcFilterEnv: return values.filterEnv;
        case SrcVelocity:  return values.velocity;
        case SrcModWheel:  return values.modWheel;
        case SrcPitchBend: return values.pitchBend;
        default:           return 0.0f;
    }
}

float ModMatrix::getModulation (int destination, const Values& values) const noexcept
{
    float total = 0.0f;

    for (const auto& slot : slots)
        if (slot.destination == destination && slot.source != SrcNone)
            total += slot.amount * sourceValue (slot.source, values);

    return total;
}
