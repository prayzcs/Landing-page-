/*
  ==============================================================================

    FillTemplates.h
    The ten fill archetypes and the rule set that gives each one its character.

    A template is not a fixed pattern - it is a bundle of biases (which drums
    matter, how dense the grid gets, how hard it builds, how it swings). The
    generator turns those biases plus Complexity/Intensity into actual notes,
    which is why two fills from the same template never come out identical but
    always sound like the same idea.

  ==============================================================================
*/

#pragma once

#include "DrumKit.h"

#include <array>
#include <cstdint>
#include <string>

namespace dfg
{

enum class FillType : int
{
    SnareRoll = 0,
    TomFill,
    HiHatChop,
    KickRoll,
    CymbalCrash,
    SwingFill,
    TripletFill,
    Polyrhythmic,
    ShuffleFill,
    FreestyleRandom,
    NumTypes
};

inline constexpr int kNumFillTypes = static_cast<int> (FillType::NumTypes);

struct TemplateSpec
{
    const char* id;
    const char* name;
    const char* shortName;
    const char* description;
    uint32_t    colour;                     // 0xRRGGBB - each template has its own hue

    std::array<float, kNumDrums> weight;    // relative channel emphasis

    float baseDensity;    // hits per step at Complexity 5 (before focus/intensity)
    float buildAmount;    // 0..1 how strongly the fill crescendos towards the landing
    float ratchetChance;  // 0..1 likelihood of sub-step rolls
    float tripletFeel;    // 0..1 how much of the grid is triplet based
    float swingBias;      // 0..1 default swing added on top of the user's swing
    float crashOnLand;    // 0..1 probability of a landing crash
    int   grouping;       // phrase length in steps (motif cell size)
    float syncopation;    // 0..1 off-beat emphasis
    float ghostAmount;    // 0..1 amount of quiet in-between notes
    bool  keepsBackbeat;  // template preserves snare on beats 2 & 4
};

/** Static table of the ten templates - order matches FillType. */
const std::array<TemplateSpec, kNumFillTypes>& templateTable() noexcept;

const TemplateSpec& templateSpec (FillType type) noexcept;
const TemplateSpec& templateSpec (int index) noexcept;

inline const char* fillTypeName (FillType type) noexcept { return templateSpec (type).name; }

/** Parses a template id back to its enum (falls back to SnareRoll). */
FillType fillTypeFromId (const std::string& id) noexcept;

} // namespace dfg
