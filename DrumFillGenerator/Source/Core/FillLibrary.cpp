/*
  ==============================================================================

    FillLibrary.cpp

  ==============================================================================
*/

#include "FillLibrary.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace dfg
{

//==============================================================================
JsonValue FillPreset::toJson() const
{
    auto v = JsonValue::object();
    v.set ("used", used);
    v.set ("name", name);
    v.set ("description", description);
    v.set ("vibe", static_cast<int> (vibe));
    v.set ("genre", static_cast<int> (genre));
    v.set ("favourite", favourite);
    v.set ("bpm", bpmHint);
    v.set ("factory", factory);
    v.set ("settings", settings.toJson());
    v.set ("pattern", patternToJson (pattern));
    return v;
}

FillPreset FillPreset::fromJson (const JsonValue& v)
{
    FillPreset p;
    p.used        = v["used"].asBool (false);
    p.name        = v["name"].asString();
    p.description = v["description"].asString();
    p.vibe        = static_cast<Vibe> (std::clamp (v["vibe"].asInt (1), 0,
                                                   static_cast<int> (Vibe::NumVibes) - 1));
    p.genre       = static_cast<Genre> (std::clamp (v["genre"].asInt (0), 0,
                                                    static_cast<int> (Genre::NumGenres) - 1));
    p.favourite   = v["favourite"].asBool (false);
    p.bpmHint     = v["bpm"].asFloat (128.0f);
    p.factory     = v["factory"].asBool (false);
    p.settings    = FillSettings::fromJson (v["settings"]);
    p.pattern     = patternFromJson (v["pattern"]);
    return p;
}

//==============================================================================
FillLibrary::FillLibrary()
{
    slots.resize (kNumSlots);
    quickFills.fill (-1);
    loadFactoryPresets();
}

const FillPreset& FillLibrary::getSlot (int index) const
{
    static const FillPreset empty;

    if (index < 0 || index >= kNumSlots)
        return empty;

    return slots[static_cast<size_t> (index)];
}

FillPreset& FillLibrary::getSlot (int index)
{
    static FillPreset fallback;

    if (index < 0 || index >= kNumSlots)
        return fallback;

    return slots[static_cast<size_t> (index)];
}

bool FillLibrary::isSlotUsed (int index) const { return getSlot (index).used; }

int FillLibrary::firstEmptySlot() const
{
    for (int i = 0; i < kNumSlots; ++i)
        if (! slots[static_cast<size_t> (i)].used)
            return i;

    return -1;
}

int FillLibrary::numUsedSlots() const
{
    int count = 0;

    for (const auto& s : slots)
        if (s.used)
            ++count;

    return count;
}

//==============================================================================
int FillLibrary::store (int index,
                        const FillPattern& pattern,
                        const FillSettings& settings,
                        const std::string& name,
                        Vibe vibe,
                        Genre genre,
                        float bpmHint)
{
    if (index < 0)
        index = firstEmptySlot();

    if (index < 0 || index >= kNumSlots)
        return -1;

    auto& slot = slots[static_cast<size_t> (index)];

    const bool keepFavourite = slot.used && slot.favourite;

    slot          = FillPreset();
    slot.used     = true;
    slot.name     = name.empty() ? autoName (settings) : name;
    slot.vibe     = vibe;
    slot.genre    = genre;
    slot.bpmHint  = bpmHint;
    slot.settings = settings;
    slot.pattern  = pattern;
    slot.pattern.name = slot.name;
    slot.favourite = keepFavourite;

    return index;
}

void FillLibrary::clearSlot (int index)
{
    if (index < 0 || index >= kNumSlots)
        return;

    slots[static_cast<size_t> (index)] = FillPreset();

    for (auto& q : quickFills)
        if (q == index)
            q = -1;
}

//==============================================================================
std::vector<int> FillLibrary::allUsedSlots() const
{
    std::vector<int> result;

    for (int i = 0; i < kNumSlots; ++i)
        if (slots[static_cast<size_t> (i)].used)
            result.push_back (i);

    return result;
}

std::vector<int> FillLibrary::slotsOfType (FillType type) const
{
    std::vector<int> result;

    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& s = slots[static_cast<size_t> (i)];

        if (s.used && s.settings.type == type)
            result.push_back (i);
    }

    return result;
}

std::vector<int> FillLibrary::slotsOfVibe (Vibe vibe) const
{
    std::vector<int> result;

    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& s = slots[static_cast<size_t> (i)];

        if (s.used && s.vibe == vibe)
            result.push_back (i);
    }

    return result;
}

std::vector<int> FillLibrary::slotsOfGenre (Genre genre) const
{
    std::vector<int> result;

    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& s = slots[static_cast<size_t> (i)];

        if (s.used && (genre == Genre::Any || s.genre == genre))
            result.push_back (i);
    }

    return result;
}

std::vector<int> FillLibrary::favouriteSlots() const
{
    std::vector<int> result;

    for (int i = 0; i < kNumSlots; ++i)
        if (slots[static_cast<size_t> (i)].used && slots[static_cast<size_t> (i)].favourite)
            result.push_back (i);

    return result;
}

std::vector<int> FillLibrary::suggestionsForBpm (float bpm, int maxResults) const
{
    std::vector<std::pair<float, int>> scored;

    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& s = slots[static_cast<size_t> (i)];

        if (! s.used)
            continue;

        scored.emplace_back (std::fabs (s.bpmHint - bpm), i);
    }

    std::stable_sort (scored.begin(), scored.end(),
                      [] (const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<int> result;

    for (const auto& entry : scored)
    {
        if (static_cast<int> (result.size()) >= maxResults)
            break;

        result.push_back (entry.second);
    }

    return result;
}

//==============================================================================
int FillLibrary::getQuickFillSlot (int quickIndex) const
{
    if (quickIndex < 0 || quickIndex >= kNumQuick)
        return -1;

    return quickFills[static_cast<size_t> (quickIndex)];
}

void FillLibrary::setQuickFillSlot (int quickIndex, int slotIndex)
{
    if (quickIndex < 0 || quickIndex >= kNumQuick)
        return;

    quickFills[static_cast<size_t> (quickIndex)] =
        (slotIndex >= 0 && slotIndex < kNumSlots) ? slotIndex : -1;
}

//==============================================================================
std::string FillLibrary::autoName (const FillSettings& settings)
{
    char buffer[96];
    std::snprintf (buffer, sizeof (buffer), "%s %d C%d I%d",
                   templateSpec (settings.type).name,
                   settings.lengthSteps,
                   static_cast<int> (std::lround (settings.complexity)),
                   static_cast<int> (std::lround (settings.intensity)));
    return buffer;
}

//==============================================================================
JsonValue FillLibrary::toJson() const
{
    auto root = JsonValue::object();
    root.set ("version", 1);

    auto array = JsonValue::array();

    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& s = slots[static_cast<size_t> (i)];

        if (! s.used)
            continue;

        auto entry = s.toJson();
        entry.set ("slot", i);
        array.append (entry);
    }

    root.set ("presets", array);

    auto quick = JsonValue::array();

    for (int q : quickFills)
        quick.append (JsonValue (q));

    root.set ("quick", quick);
    return root;
}

void FillLibrary::fromJson (const JsonValue& v)
{
    if (! v.isObject())
        return;

    slots.assign (kNumSlots, FillPreset());
    quickFills.fill (-1);

    const auto& presets = v["presets"];

    for (size_t i = 0; i < presets.size(); ++i)
    {
        const auto& entry = presets.at (i);
        const int slot = entry["slot"].asInt (-1);

        if (slot < 0 || slot >= kNumSlots)
            continue;

        slots[static_cast<size_t> (slot)] = FillPreset::fromJson (entry);
    }

    const auto& quick = v["quick"];

    for (size_t i = 0; i < quick.size() && i < kNumQuick; ++i)
    {
        const int slot = quick.at (i).asInt (-1);
        quickFills[i] = (slot >= 0 && slot < kNumSlots) ? slot : -1;
    }
}

//==============================================================================
std::string FillLibrary::exportPreset (int index) const
{
    if (! isSlotUsed (index))
        return {};

    auto root = JsonValue::object();
    root.set ("format", std::string ("drumfill-preset"));
    root.set ("version", 1);
    root.set ("preset", getSlot (index).toJson());
    return root.toString (2);
}

int FillLibrary::importPreset (const std::string& jsonText, int preferredSlot)
{
    const auto root = JsonValue::parse (jsonText);

    if (! root.isObject())
        return -1;

    // Accept both a wrapped export and a bare preset object.
    const JsonValue& presetJson = root.has ("preset") ? root["preset"] : root;

    if (! presetJson.isObject() || ! presetJson.has ("pattern"))
        return -1;

    int slot = preferredSlot;

    if (slot < 0 || slot >= kNumSlots || slots[static_cast<size_t> (slot)].used)
        slot = firstEmptySlot();

    if (slot < 0)
        return -1;

    auto preset = FillPreset::fromJson (presetJson);
    preset.used    = true;
    preset.factory = false;

    if (preset.name.empty())
        preset.name = autoName (preset.settings);

    slots[static_cast<size_t> (slot)] = preset;
    return slot;
}

//==============================================================================
namespace
{
    struct GenrePack
    {
        Genre  genre;
        float  bpm;
        float  swing;
        float  complexityBias;   // added to the base complexity
        float  intensityBias;
        float  velocityRandom;
        int    preferredLength;
    };

    /** Genre packs shape the same ten templates into four different accents:
        techno is tight and hard, deep house swings, acid is busy and wiry,
        minimal leaves space.
    */
    const GenrePack& packFor (Genre g)
    {
        static const GenrePack packs[] = {
            { Genre::Techno,    132.0f, 0.00f,  0.5f,  1.5f, 0.12f, 16 },
            { Genre::DeepHouse, 122.0f, 0.35f, -0.5f, -0.5f, 0.25f, 16 },
            { Genre::Acid,      134.0f, 0.10f,  1.5f,  1.0f, 0.20f, 32 },
            { Genre::Minimal,   126.0f, 0.15f, -1.5f, -1.5f, 0.18f,  8 }
        };

        for (const auto& p : packs)
            if (p.genre == g)
                return p;

        return packs[0];
    }

    Vibe vibeFor (FillType type, float intensity)
    {
        if (type == FillType::CymbalCrash)
            return Vibe::Intro;

        if (intensity >= 8.0f)
            return Vibe::Peak;

        if (intensity <= 3.5f)
            return Vibe::Breakdown;

        if (type == FillType::HiHatChop || type == FillType::SwingFill)
            return Vibe::Groove;

        return Vibe::Minimal;
    }
}

void FillLibrary::loadFactoryPresets()
{
    const Genre genres[] = { Genre::Techno, Genre::DeepHouse, Genre::Acid, Genre::Minimal };

    uint64_t seed = 0x10CA1F1ULL;
    int slot = 0;

    for (Genre genre : genres)
    {
        const auto& pack = packFor (genre);

        for (int t = 0; t < kNumFillTypes; ++t)
        {
            if (slot >= kNumSlots)
                return;

            // Skip user content - factory presets only ever fill empty slots.
            while (slot < kNumSlots && slots[static_cast<size_t> (slot)].used)
                ++slot;

            if (slot >= kNumSlots)
                return;

            FillSettings settings;
            settings.type        = static_cast<FillType> (t);
            settings.lengthSteps = pack.preferredLength;
            settings.complexity  = std::clamp (5.0f + pack.complexityBias
                                               + static_cast<float> (t % 3) - 1.0f, 1.0f, 10.0f);
            settings.intensity   = std::clamp (6.0f + pack.intensityBias
                                               + static_cast<float> (t % 4) * 0.5f, 1.0f, 10.0f);
            settings.swing              = pack.swing;
            settings.velocityRandomness = pack.velocityRandom;
            settings.timingJitter       = 0.12f;
            settings.transition         = TransitionMode::Seamless;
            settings.seed               = seed;
            settings.clampAll();

            seed = mixSeed (seed, static_cast<uint64_t> (t + 1));

            auto& preset = slots[static_cast<size_t> (slot)];
            preset          = FillPreset();
            preset.used     = true;
            preset.factory  = true;
            preset.genre    = genre;
            preset.vibe     = vibeFor (settings.type, settings.intensity);
            preset.bpmHint  = pack.bpm;
            preset.settings = settings;
            preset.pattern  = FillGenerator::generate (settings);

            char name[128];
            std::snprintf (name, sizeof (name), "%s %s",
                           genreName (genre), templateSpec (settings.type).name);
            preset.name = name;
            preset.pattern.name = preset.name;

            char description[192];
            std::snprintf (description, sizeof (description),
                           "%s factory preset - %d steps, complexity %d, intensity %d, %.0f BPM.",
                           genreName (genre), settings.lengthSteps,
                           static_cast<int> (std::lround (settings.complexity)),
                           static_cast<int> (std::lround (settings.intensity)),
                           pack.bpm);
            preset.description = description;

            ++slot;
        }
    }

    // The first eight factory presets become the default Quick Fill pads.
    const auto used = allUsedSlots();

    for (int i = 0; i < kNumQuick && i < static_cast<int> (used.size()); ++i)
    {
        quickFills[static_cast<size_t> (i)] = used[static_cast<size_t> (i)];
        slots[static_cast<size_t> (used[static_cast<size_t> (i)])].favourite = true;
    }
}

} // namespace dfg
