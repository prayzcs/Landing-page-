/*
  ==============================================================================

    DrumKit.h
    Drum channel definitions shared by the generator, the synth and the GUI.
    Pure C++17 - no JUCE dependency, so the engine stays unit-testable.

  ==============================================================================
*/

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dfg
{

/** The drum channels the fill generator writes to.
    Note numbers follow the General MIDI drum map so fills drop straight into
    any drum sampler / DAW kit.
*/
enum class Drum : int
{
    Kick = 0,
    Snare,
    Clap,
    Rim,
    ClosedHat,
    OpenHat,
    TomLow,
    TomMid,
    TomHigh,
    Crash,
    NumDrums
};

inline constexpr int kNumDrums = static_cast<int> (Drum::NumDrums);

struct DrumInfo
{
    const char* id;       // stable id used in preset files
    const char* name;     // display name
    const char* shortName;// GUI lane label
    int         midiNote; // General MIDI drum note
    uint32_t    colour;   // 0xRRGGBB accent colour for the lane
};

/** Static drum table. Order must match the Drum enum. */
inline const std::array<DrumInfo, kNumDrums>& drumTable() noexcept
{
    static const std::array<DrumInfo, kNumDrums> table = { {
        { "kick",   "Kick",       "KCK", 36, 0xFF6600 },
        { "snare",  "Snare",      "SNR", 38, 0x00FFFF },
        { "clap",   "Clap",       "CLP", 39, 0xFF2E88 },
        { "rim",    "Rim / Perc", "RIM", 37, 0xFFC24B },
        { "chat",   "Closed Hat", "CHH", 42, 0x8BFF3D },
        { "ohat",   "Open Hat",   "OHH", 46, 0x3DFFB0 },
        { "tomlo",  "Low Tom",    "TML", 41, 0x4D7CFF },
        { "tommid", "Mid Tom",    "TMM", 45, 0x8A6BFF },
        { "tomhi",  "High Tom",   "TMH", 48, 0xC24BFF },
        { "crash",  "Crash",      "CRS", 49, 0xFFE84B },
    } };

    return table;
}

inline const DrumInfo& drumInfo (int index) noexcept
{
    const auto& t = drumTable();
    if (index < 0 || index >= kNumDrums)
        return t[0];

    return t[static_cast<size_t> (index)];
}

inline const DrumInfo& drumInfo (Drum d) noexcept { return drumInfo (static_cast<int> (d)); }

inline constexpr int drumIndex (Drum d) noexcept { return static_cast<int> (d); }

/** Maps an incoming MIDI note back onto one of our channels.
    Returns -1 when the note is not part of the kit.
*/
inline int drumForMidiNote (int noteNumber) noexcept
{
    const auto& t = drumTable();

    for (int i = 0; i < kNumDrums; ++i)
        if (t[static_cast<size_t> (i)].midiNote == noteNumber)
            return i;

    // Tolerate common alternative mappings so external patterns still analyse.
    switch (noteNumber)
    {
        case 35: return drumIndex (Drum::Kick);       // acoustic bass drum
        case 40: return drumIndex (Drum::Snare);      // electric snare
        case 43: case 47: return drumIndex (Drum::TomLow);
        case 44: return drumIndex (Drum::ClosedHat);  // pedal hat
        case 50: return drumIndex (Drum::TomHigh);
        case 51: case 52: case 53: case 55: case 57: case 59:
            return drumIndex (Drum::Crash);
        default: break;
    }

    return -1;
}

/** True for channels that should be treated as "cymbal-ish" (long decay,
    never ratcheted into fast rolls).
*/
inline bool isCymbal (int drum) noexcept
{
    return drum == drumIndex (Drum::Crash) || drum == drumIndex (Drum::OpenHat);
}

inline bool isTom (int drum) noexcept
{
    return drum == drumIndex (Drum::TomLow)
        || drum == drumIndex (Drum::TomMid)
        || drum == drumIndex (Drum::TomHigh);
}

} // namespace dfg
