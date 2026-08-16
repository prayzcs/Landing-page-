/*
  ==============================================================================

    FillSettings.h
    Everything the generator needs to know, in one serialisable struct.

  ==============================================================================
*/

#pragma once

#include "DrumKit.h"
#include "FillTemplates.h"
#include "Json.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace dfg
{

/** How the fill hands over to the pattern that follows it. */
enum class TransitionMode : int
{
    None = 0,     // fill just stops
    Seamless,     // last sub-division is opened up so the downbeat breathes
    BuildUp,      // works as an intro: starts empty, ends full
    Breakdown,    // strips the fill back, minimal and dry
    NumModes
};

inline const char* transitionModeName (TransitionMode m) noexcept
{
    switch (m)
    {
        case TransitionMode::None:      return "None";
        case TransitionMode::Seamless:  return "Seamless";
        case TransitionMode::BuildUp:   return "Build-Up Intro";
        case TransitionMode::Breakdown: return "Breakdown";
        default:                        return "Seamless";
    }
}

struct FillSettings
{
    FillType type       = FillType::SnareRoll;
    int      lengthSteps = 16;              // 8, 16 or 32

    float complexity    = 5.0f;             // 1 .. 10
    float intensity     = 5.0f;             // 1 .. 10

    float velocityRandomness = 0.18f;       // 0 .. 1  (human error)
    float swing              = 0.0f;        // 0 .. 1  global swing
    float timingJitter       = 0.10f;       // 0 .. 1  micro-delay variation
    float velocityCurve      = 0.5f;        // 0 = soft/compressed, 0.5 linear, 1 = hard S-curve

    std::array<bool,  kNumDrums> focus       { };  // which drums may play
    std::array<bool,  kNumDrums> locked      { };  // locked lanes survive regeneration
    std::array<float, kNumDrums> channelSwing{ };  // per-channel swing offset, 0 .. 1

    // Fill morphing -----------------------------------------------------------
    bool     morphEnabled = false;
    FillType morphType    = FillType::TomFill;
    float    morphAmount  = 0.0f;           // 0 = template A, 1 = template B

    // Transition --------------------------------------------------------------
    TransitionMode transition     = TransitionMode::Seamless;
    float          crossfadeSteps = 1.0f;   // 0 .. 4 steps of overlap/space
    bool           landingCrash   = true;

    // Pattern context ---------------------------------------------------------
    bool followInputGroove = true;          // learn swing/accents from MIDI input
    bool matchInputLength  = false;         // fill length follows the input pattern

    uint64_t seed = 1;

    FillSettings()
    {
        focus.fill (true);
        locked.fill (false);
        channelSwing.fill (0.0f);
    }

    void clampAll()
    {
        lengthSteps        = lengthSteps <= 8 ? 8 : (lengthSteps <= 16 ? 16 : 32);
        complexity         = std::clamp (complexity, 1.0f, 10.0f);
        intensity          = std::clamp (intensity, 1.0f, 10.0f);
        velocityRandomness = std::clamp (velocityRandomness, 0.0f, 1.0f);
        swing              = std::clamp (swing, 0.0f, 1.0f);
        timingJitter       = std::clamp (timingJitter, 0.0f, 1.0f);
        velocityCurve      = std::clamp (velocityCurve, 0.0f, 1.0f);
        morphAmount        = std::clamp (morphAmount, 0.0f, 1.0f);
        crossfadeSteps     = std::clamp (crossfadeSteps, 0.0f, 4.0f);

        for (auto& s : channelSwing)
            s = std::clamp (s, 0.0f, 1.0f);

        // Never leave the generator with nothing to write to.
        if (std::none_of (focus.begin(), focus.end(), [] (bool b) { return b; }))
            focus.fill (true);
    }

    /** 0 .. 1 normalised knob values - handy for the curve maths. */
    float complexityNorm() const noexcept { return (complexity - 1.0f) / 9.0f; }
    float intensityNorm()  const noexcept { return (intensity  - 1.0f) / 9.0f; }

    bool anyLocked() const noexcept
    {
        return std::any_of (locked.begin(), locked.end(), [] (bool b) { return b; });
    }

    //==========================================================================
    JsonValue toJson() const
    {
        auto v = JsonValue::object();
        v.set ("template",  std::string (templateSpec (type).id));
        v.set ("length",    lengthSteps);
        v.set ("complexity", complexity);
        v.set ("intensity",  intensity);
        v.set ("velRandom",  velocityRandomness);
        v.set ("swing",      swing);
        v.set ("jitter",     timingJitter);
        v.set ("velCurve",   velocityCurve);
        v.set ("morphOn",    morphEnabled);
        v.set ("morphType",  std::string (templateSpec (morphType).id));
        v.set ("morphAmount", morphAmount);
        v.set ("transition", static_cast<int> (transition));
        v.set ("crossfade",  crossfadeSteps);
        v.set ("landing",    landingCrash);
        v.set ("followGroove", followInputGroove);
        v.set ("matchLength",  matchInputLength);
        v.set ("seed", static_cast<double> (seed));

        auto focusArray  = JsonValue::array();
        auto lockArray   = JsonValue::array();
        auto swingArray  = JsonValue::array();

        for (int i = 0; i < kNumDrums; ++i)
        {
            focusArray.append (JsonValue (focus[static_cast<size_t> (i)]));
            lockArray.append  (JsonValue (locked[static_cast<size_t> (i)]));
            swingArray.append (JsonValue (channelSwing[static_cast<size_t> (i)]));
        }

        v.set ("focus", focusArray);
        v.set ("locks", lockArray);
        v.set ("chanSwing", swingArray);
        return v;
    }

    static FillSettings fromJson (const JsonValue& v)
    {
        FillSettings s;

        if (! v.isObject())
            return s;

        s.type               = fillTypeFromId (v["template"].asString ("snare_roll"));
        s.lengthSteps        = v["length"].asInt (16);
        s.complexity         = v["complexity"].asFloat (5.0f);
        s.intensity          = v["intensity"].asFloat (5.0f);
        s.velocityRandomness = v["velRandom"].asFloat (0.18f);
        s.swing              = v["swing"].asFloat (0.0f);
        s.timingJitter       = v["jitter"].asFloat (0.1f);
        s.velocityCurve      = v["velCurve"].asFloat (0.5f);
        s.morphEnabled       = v["morphOn"].asBool (false);
        s.morphType          = fillTypeFromId (v["morphType"].asString ("tom_fill"));
        s.morphAmount        = v["morphAmount"].asFloat (0.0f);
        s.transition         = static_cast<TransitionMode> (
                                   std::clamp (v["transition"].asInt (1), 0,
                                               static_cast<int> (TransitionMode::NumModes) - 1));
        s.crossfadeSteps     = v["crossfade"].asFloat (1.0f);
        s.landingCrash       = v["landing"].asBool (true);
        s.followInputGroove  = v["followGroove"].asBool (true);
        s.matchInputLength   = v["matchLength"].asBool (false);
        s.seed               = static_cast<uint64_t> (std::max (0.0, v["seed"].asDouble (1.0)));

        for (int i = 0; i < kNumDrums; ++i)
        {
            const auto idx = static_cast<size_t> (i);

            if (v["focus"].size() > idx)
                s.focus[idx] = v["focus"].at (idx).asBool (true);

            if (v["locks"].size() > idx)
                s.locked[idx] = v["locks"].at (idx).asBool (false);

            if (v["chanSwing"].size() > idx)
                s.channelSwing[idx] = v["chanSwing"].at (idx).asFloat (0.0f);
        }

        s.clampAll();
        return s;
    }
};

} // namespace dfg
