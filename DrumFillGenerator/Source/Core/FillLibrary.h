/*
  ==============================================================================

    FillLibrary.h
    256 preset slots, the genre packs, the eight Quick Fill favourites and
    single-preset import/export.

  ==============================================================================
*/

#pragma once

#include "FillGenerator.h"
#include "FillPattern.h"
#include "FillSettings.h"

#include <string>
#include <vector>

namespace dfg
{

/** Second axis of categorisation, next to "by template type". */
enum class Vibe : int
{
    Minimal = 0,
    Groove,
    Peak,
    Breakdown,
    Intro,
    NumVibes
};

inline const char* vibeName (Vibe v) noexcept
{
    switch (v)
    {
        case Vibe::Minimal:   return "Minimal";
        case Vibe::Groove:    return "Groove";
        case Vibe::Peak:      return "Peak";
        case Vibe::Breakdown: return "Breakdown";
        case Vibe::Intro:     return "Intro";
        default:              return "Groove";
    }
}

enum class Genre : int
{
    Any = 0,
    Techno,
    DeepHouse,
    Acid,
    Minimal,
    NumGenres
};

inline const char* genreName (Genre g) noexcept
{
    switch (g)
    {
        case Genre::Any:       return "Any";
        case Genre::Techno:    return "Techno";
        case Genre::DeepHouse: return "Deep House";
        case Genre::Acid:      return "Acid";
        case Genre::Minimal:   return "Minimal";
        default:               return "Any";
    }
}

//==============================================================================
struct FillPreset
{
    bool         used = false;
    std::string  name;
    std::string  description;   // free-form notes / tags
    Vibe         vibe   = Vibe::Groove;
    Genre        genre  = Genre::Any;
    bool         favourite = false;
    float        bpmHint = 128.0f;
    bool         factory = false;

    FillSettings settings;
    FillPattern  pattern;

    JsonValue toJson() const;
    static FillPreset fromJson (const JsonValue& v);
};

//==============================================================================
class FillLibrary
{
public:
    static constexpr int kNumSlots  = 256;
    static constexpr int kNumQuick  = 8;   // Quick Fill favourites

    FillLibrary();

    //--------------------------------------------------------------------------
    const FillPreset& getSlot (int index) const;
    FillPreset&       getSlot (int index);

    bool isSlotUsed (int index) const;
    int  firstEmptySlot() const;
    int  numUsedSlots() const;

    /** Stores a fill. Pass an empty name to auto-name it. Returns the slot
        actually written, or -1 when the library is full / index invalid.
    */
    int store (int index,
               const FillPattern& pattern,
               const FillSettings& settings,
               const std::string& name = {},
               Vibe vibe = Vibe::Groove,
               Genre genre = Genre::Any,
               float bpmHint = 128.0f);

    void clearSlot (int index);

    //--------------------------------------------------------------------------
    // Browsing
    std::vector<int> allUsedSlots() const;
    std::vector<int> slotsOfType (FillType type) const;
    std::vector<int> slotsOfVibe (Vibe vibe) const;
    std::vector<int> slotsOfGenre (Genre genre) const;
    std::vector<int> favouriteSlots() const;

    /** Presets whose stored BPM hint is close to the host tempo, best first. */
    std::vector<int> suggestionsForBpm (float bpm, int maxResults = 8) const;

    //--------------------------------------------------------------------------
    // Quick Fill pads (top 8)
    int  getQuickFillSlot (int quickIndex) const;
    void setQuickFillSlot (int quickIndex, int slotIndex);

    //--------------------------------------------------------------------------
    /** "Snare Roll · C6 I8 · 16" style automatic naming. */
    static std::string autoName (const FillSettings& settings);

    //--------------------------------------------------------------------------
    // Persistence
    JsonValue toJson() const;
    void      fromJson (const JsonValue& v);

    /** Single preset export/import (the .dfgfill format is just this JSON). */
    std::string exportPreset (int index) const;
    int         importPreset (const std::string& jsonText, int preferredSlot = -1);

    /** Fills the empty slots with the factory genre packs. */
    void loadFactoryPresets();

private:
    std::vector<FillPreset> slots;
    std::array<int, kNumQuick> quickFills { };
};

} // namespace dfg
