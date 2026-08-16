/*
  ==============================================================================

    FillTemplates.cpp

    Weight order matches the Drum enum:
    Kick, Snare, Clap, Rim, ClosedHat, OpenHat, TomLow, TomMid, TomHigh, Crash

  ==============================================================================
*/

#include "FillTemplates.h"

namespace dfg
{

const std::array<TemplateSpec, kNumFillTypes>& templateTable() noexcept
{
    static const std::array<TemplateSpec, kNumFillTypes> table = { {
        //----------------------------------------------------------------------
        {
            "snare_roll", "Snare Roll", "SNARE",
            "Classic crescendo roll. Sub-divides harder towards the landing, "
            "alternating hand accents and ghost notes in between.",
            0x00FFFF,
            { 0.35f, 1.00f, 0.15f, 0.25f, 0.20f, 0.05f, 0.05f, 0.05f, 0.05f, 0.10f },
            0.75f, 0.85f, 0.60f, 0.00f, 0.00f, 0.80f, 4, 0.15f, 0.50f, false
        },
        //----------------------------------------------------------------------
        {
            "tom_fill", "Tom Fill", "TOM",
            "Melodic descent across the three toms, phrased in groups with a "
            "snare answer and kick anchors on the strong beats.",
            0x8A6BFF,
            { 0.40f, 0.45f, 0.05f, 0.10f, 0.08f, 0.05f, 1.00f, 0.95f, 0.90f, 0.15f },
            0.60f, 0.70f, 0.25f, 0.10f, 0.00f, 0.85f, 4, 0.25f, 0.25f, false
        },
        //----------------------------------------------------------------------
        {
            "hihat_chop", "HiHat Chop", "HIHAT",
            "Fast closed-hat chopping with open-hat releases at the end of each "
            "phrase. Keeps the kick pulse and the backbeat intact.",
            0x8BFF3D,
            { 0.55f, 0.35f, 0.10f, 0.20f, 1.00f, 0.45f, 0.05f, 0.05f, 0.05f, 0.10f },
            0.85f, 0.50f, 0.55f, 0.00f, 0.10f, 0.50f, 4, 0.35f, 0.45f, true
        },
        //----------------------------------------------------------------------
        {
            "kick_roll", "Kick Roll", "KICK",
            "Sub-heavy kick roll. Doubles and triples the low end into the drop, "
            "with a snare punctuation on the last hit.",
            0xFF6600,
            { 1.00f, 0.30f, 0.08f, 0.10f, 0.25f, 0.10f, 0.15f, 0.10f, 0.05f, 0.15f },
            0.65f, 0.90f, 0.50f, 0.05f, 0.00f, 0.70f, 4, 0.20f, 0.15f, false
        },
        //----------------------------------------------------------------------
        {
            "cymbal_crash", "Cymbal Crash", "CYMBAL",
            "Sparse build-up that stacks crashes and open hats. Starts almost "
            "empty and opens right up on the landing.",
            0xFFE84B,
            { 0.50f, 0.40f, 0.15f, 0.10f, 0.35f, 0.70f, 0.20f, 0.20f, 0.20f, 1.00f },
            0.40f, 1.00f, 0.15f, 0.00f, 0.00f, 1.00f, 8, 0.10f, 0.20f, true
        },
        //----------------------------------------------------------------------
        {
            "swing_fill", "Swing Fill", "SWING",
            "Syncopated snare and kick conversation over a swung grid, with a "
            "healthy dose of ghost notes.",
            0xFF2E88,
            { 0.70f, 0.90f, 0.20f, 0.45f, 0.50f, 0.20f, 0.25f, 0.25f, 0.25f, 0.20f },
            0.55f, 0.50f, 0.30f, 0.35f, 0.55f, 0.55f, 4, 0.65f, 0.60f, true
        },
        //----------------------------------------------------------------------
        {
            "triplet_fill", "Triplet Fill", "TRIPLET",
            "Everything lands on the triplet grid - three hits where the eye "
            "expects two. Snare and toms trade off.",
            0x3DFFB0,
            { 0.45f, 0.85f, 0.10f, 0.20f, 0.30f, 0.10f, 0.60f, 0.55f, 0.50f, 0.20f },
            0.70f, 0.75f, 0.35f, 1.00f, 0.00f, 0.75f, 6, 0.20f, 0.30f, false
        },
        //----------------------------------------------------------------------
        {
            "polyrhythmic", "Polyrhythmic", "POLY",
            "Two independent layers - a 3-against-4 hat cycle over a 5-step tom "
            "cycle - that resolve together on the landing.",
            0x4D7CFF,
            { 0.60f, 0.60f, 0.25f, 0.40f, 0.80f, 0.30f, 0.50f, 0.50f, 0.50f, 0.25f },
            0.80f, 0.60f, 0.40f, 0.35f, 0.00f, 0.60f, 3, 0.70f, 0.40f, false
        },
        //----------------------------------------------------------------------
        {
            "shuffle_fill", "Shuffle Fill", "SHUFFLE",
            "Heavy shuffle feel: swung sub-divisions, syncopated kick and a "
            "trailing snare shuffle underneath.",
            0xFFC24B,
            { 0.75f, 0.80f, 0.20f, 0.35f, 0.60f, 0.25f, 0.30f, 0.30f, 0.30f, 0.20f },
            0.60f, 0.55f, 0.30f, 0.60f, 0.70f, 0.50f, 4, 0.60f, 0.55f, true
        },
        //----------------------------------------------------------------------
        {
            "freestyle", "Freestyle Random", "FREE",
            "Anything goes - every channel is in play. Still quantised and "
            "accent-aware, so it stays musical instead of noisy.",
            0xFF4FD8,
            { 0.65f, 0.70f, 0.45f, 0.50f, 0.70f, 0.40f, 0.55f, 0.55f, 0.55f, 0.40f },
            0.70f, 0.50f, 0.45f, 0.20f, 0.15f, 0.60f, 4, 0.50f, 0.35f, false
        }
    } };

    return table;
}

const TemplateSpec& templateSpec (int index) noexcept
{
    const auto& t = templateTable();

    if (index < 0 || index >= kNumFillTypes)
        return t[0];

    return t[static_cast<size_t> (index)];
}

const TemplateSpec& templateSpec (FillType type) noexcept
{
    return templateSpec (static_cast<int> (type));
}

FillType fillTypeFromId (const std::string& id) noexcept
{
    const auto& t = templateTable();

    for (int i = 0; i < kNumFillTypes; ++i)
        if (id == t[static_cast<size_t> (i)].id)
            return static_cast<FillType> (i);

    return FillType::SnareRoll;
}

} // namespace dfg
