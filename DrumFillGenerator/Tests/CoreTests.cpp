/*
  ==============================================================================

    CoreTests.cpp
    Headless tests for the fill engine. No JUCE, no audio device - just the
    generator, the library and the synth maths.

    Build & run:
        cmake -S DrumFillGenerator -B build -DDFG_BUILD_TESTS=ON -DDFG_BUILD_PLUGIN=OFF
        cmake --build build --target DrumFillGeneratorTests
        ./build/DrumFillGeneratorTests

  ==============================================================================
*/

#include "../Source/Core/DrumSynth.h"
#include "../Source/Core/FillGenerator.h"
#include "../Source/Core/FillHistory.h"
#include "../Source/Core/FillLibrary.h"
#include "../Source/Core/PatternAnalyzer.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace dfg;

//==============================================================================
namespace
{
    int testsRun = 0;
    int testsFailed = 0;
    std::string currentTest;

    void check (bool condition, const std::string& what)
    {
        ++testsRun;

        if (! condition)
        {
            ++testsFailed;
            std::printf ("  FAIL  [%s] %s\n", currentTest.c_str(), what.c_str());
        }
    }

    void checkNear (double a, double b, double tolerance, const std::string& what)
    {
        check (std::fabs (a - b) <= tolerance,
               what + "  (got " + std::to_string (a) + ", expected " + std::to_string (b) + ")");
    }

    void runTest (const std::string& name, const std::function<void()>& body)
    {
        currentTest = name;
        const int before = testsFailed;
        body();
        std::printf ("%s  %s\n", testsFailed == before ? "  ok  " : "  --  ", name.c_str());
    }

    bool patternsIdentical (const FillPattern& a, const FillPattern& b)
    {
        if (a.getNumSteps() != b.getNumSteps() || a.size() != b.size())
            return false;

        for (size_t i = 0; i < a.getNotes().size(); ++i)
        {
            const auto& x = a.getNotes()[i];
            const auto& y = b.getNotes()[i];

            if (x.drum != y.drum || x.step != y.step || x.velocity != y.velocity
                || std::fabs (x.offset - y.offset) > 1.0e-6f)
                return false;
        }

        return true;
    }

    int countForDrum (const FillPattern& p, Drum d)
    {
        int count = 0;

        for (const auto& n : p.getNotes())
            if (n.drum == drumIndex (d))
                ++count;

        return count;
    }

    float averageVelocity (const FillPattern& p)
    {
        if (p.isEmpty())
            return 0.0f;

        float sum = 0.0f;

        for (const auto& n : p.getNotes())
            sum += static_cast<float> (n.velocity);

        return sum / static_cast<float> (p.size());
    }

    /** A plausible 16-step techno loop, used as the "input pattern". */
    FillPattern makeInputLoop (bool swung)
    {
        FillPattern p (16);

        for (int step = 0; step < 16; step += 4)
            p.addNote (drumIndex (Drum::Kick), step, 118, 0.0f, true);

        p.addNote (drumIndex (Drum::Snare), 4, 110, 0.0f, true);
        p.addNote (drumIndex (Drum::Snare), 12, 112, 0.0f, true);

        for (int step = 2; step < 16; step += 4)
            p.addNote (drumIndex (Drum::ClosedHat), step, 80, swung ? 0.3333f : 0.0f);

        for (int step = 0; step < 16; step += 4)
            p.addNote (drumIndex (Drum::ClosedHat), step, 64);

        return p;
    }
}

//==============================================================================
int main()
{
    std::printf ("\nDrum Fill Generator - core tests\n================================\n");

    //--------------------------------------------------------------------------
    runTest ("RNG is deterministic and in range", []
    {
        Rng a (42), b (42);

        for (int i = 0; i < 500; ++i)
            check (a.nextRaw() == b.nextRaw(), "same seed diverged");

        Rng r (7);

        for (int i = 0; i < 5000; ++i)
        {
            const float f = r.nextFloat();
            check (f >= 0.0f && f < 1.0f, "nextFloat out of range");
            const int n = r.nextInt (13);
            check (n >= 0 && n < 13, "nextInt out of range");
        }

        Rng c (1), d (2);
        check (c.nextRaw() != d.nextRaw(), "different seeds collided");
    });

    //--------------------------------------------------------------------------
    runTest ("Same seed reproduces the identical fill", []
    {
        for (int t = 0; t < kNumFillTypes; ++t)
        {
            FillSettings s;
            s.type = static_cast<FillType> (t);
            s.seed = 12345;
            s.complexity = 7.0f;
            s.intensity = 6.0f;

            const auto a = FillGenerator::generate (s);
            const auto b = FillGenerator::generate (s);

            check (patternsIdentical (a, b),
                   std::string ("template ") + templateSpec (s.type).name + " is not reproducible");
        }
    });

    //--------------------------------------------------------------------------
    runTest ("Different seeds produce different fills", []
    {
        FillSettings s;
        s.complexity = 6.0f;

        int differences = 0;

        for (uint64_t seed = 1; seed <= 20; ++seed)
        {
            s.seed = seed;
            const auto a = FillGenerator::generate (s);
            s.seed = seed + 1000;
            const auto b = FillGenerator::generate (s);

            if (! patternsIdentical (a, b))
                ++differences;
        }

        check (differences >= 18, "seeds are not decorrelating");
    });

    //--------------------------------------------------------------------------
    runTest ("Every template generates notes at every length", []
    {
        for (int t = 0; t < kNumFillTypes; ++t)
        {
            for (int length : { 8, 16, 32 })
            {
                for (uint64_t seed = 1; seed <= 8; ++seed)
                {
                    FillSettings s;
                    s.type = static_cast<FillType> (t);
                    s.lengthSteps = length;
                    s.seed = seed;

                    const auto p = FillGenerator::generate (s);

                    check (! p.isEmpty(),
                           std::string ("empty fill from ") + templateSpec (s.type).name);
                    check (p.getNumSteps() == length, "wrong step count");

                    for (const auto& n : p.getNotes())
                    {
                        check (n.step >= 0 && n.step < length, "note outside the fill");
                        check (n.velocity >= 1 && n.velocity <= 127, "velocity out of range");
                        check (n.drum >= 0 && n.drum < kNumDrums, "invalid drum index");
                        check (n.offset > -0.5f && n.offset < 1.0f, "offset out of range");
                    }
                }
            }
        }
    });

    //--------------------------------------------------------------------------
    runTest ("Templates lean on their signature drum", []
    {
        struct Expectation { FillType type; Drum drum; };

        const Expectation expectations[] = {
            { FillType::SnareRoll, Drum::Snare },
            { FillType::HiHatChop, Drum::ClosedHat },
            { FillType::KickRoll,  Drum::Kick }
        };

        for (const auto& e : expectations)
        {
            int wins = 0;

            for (uint64_t seed = 1; seed <= 12; ++seed)
            {
                FillSettings s;
                s.type = e.type;
                s.seed = seed;
                s.complexity = 6.0f;

                const auto p = FillGenerator::generate (s);
                int counts[kNumDrums] = {};

                for (const auto& n : p.getNotes())
                    ++counts[n.drum];

                int best = 0;

                for (int d = 1; d < kNumDrums; ++d)
                    if (counts[d] > counts[best])
                        best = d;

                if (best == drumIndex (e.drum))
                    ++wins;
            }

            check (wins >= 10, std::string (templateSpec (e.type).name)
                                   + " does not lead with " + drumInfo (e.drum).name);
        }

        // Tom fills must actually use toms, cymbal builds must reach a cymbal.
        for (uint64_t seed = 1; seed <= 10; ++seed)
        {
            FillSettings tomSettings;
            tomSettings.type = FillType::TomFill;
            tomSettings.seed = seed;
            const auto tomFill = FillGenerator::generate (tomSettings);

            const int toms = countForDrum (tomFill, Drum::TomLow)
                           + countForDrum (tomFill, Drum::TomMid)
                           + countForDrum (tomFill, Drum::TomHigh);
            check (toms >= 4, "tom fill has too few tom hits");

            FillSettings crashSettings;
            crashSettings.type = FillType::CymbalCrash;
            crashSettings.seed = seed;
            crashSettings.intensity = 8.0f;
            const auto crashFill = FillGenerator::generate (crashSettings);

            check (countForDrum (crashFill, Drum::Crash)
                       + countForDrum (crashFill, Drum::OpenHat) >= 1,
                   "cymbal build has no cymbal");
        }
    });

    //--------------------------------------------------------------------------
    runTest ("Complexity raises density, intensity raises velocity", []
    {
        float lowDensity = 0.0f, highDensity = 0.0f;
        float lowVelocity = 0.0f, highVelocity = 0.0f;
        const int trials = 24;

        for (uint64_t seed = 1; seed <= trials; ++seed)
        {
            FillSettings low;
            low.seed = seed;
            low.complexity = 2.0f;
            low.intensity = 2.0f;
            low.velocityRandomness = 0.0f;

            FillSettings high = low;
            high.complexity = 9.0f;
            high.intensity = 9.0f;

            const auto a = FillGenerator::generate (low);
            const auto b = FillGenerator::generate (high);

            lowDensity  += a.density();
            highDensity += b.density();
            lowVelocity  += averageVelocity (a);
            highVelocity += averageVelocity (b);
        }

        check (highDensity > lowDensity * 1.25f,
               "complexity 9 is not denser than complexity 2");
        check (highVelocity > lowVelocity * 1.1f,
               "intensity 9 is not louder than intensity 2");
    });

    //--------------------------------------------------------------------------
    runTest ("Drum focus excludes lanes", []
    {
        FillSettings s;
        s.type = FillType::FreestyleRandom;
        s.complexity = 9.0f;
        s.focus.fill (false);
        s.focus[static_cast<size_t> (drumIndex (Drum::Snare))] = true;
        s.focus[static_cast<size_t> (drumIndex (Drum::Kick))]  = true;

        for (uint64_t seed = 1; seed <= 15; ++seed)
        {
            s.seed = seed;
            const auto p = FillGenerator::generate (s);

            check (! p.isEmpty(), "focused fill came out empty");

            for (const auto& n : p.getNotes())
                check (n.drum == drumIndex (Drum::Snare) || n.drum == drumIndex (Drum::Kick),
                       std::string ("focus leaked onto ") + drumInfo (n.drum).name);
        }
    });

    //--------------------------------------------------------------------------
    runTest ("Locked lanes survive regeneration", []
    {
        FillSettings s;
        s.type = FillType::TomFill;
        s.seed = 5;

        const auto first = FillGenerator::generate (s);

        s.locked[static_cast<size_t> (drumIndex (Drum::TomLow))] = true;
        s.seed = 999;

        const auto second = FillGenerator::generate (s, GrooveInfo(), &first);

        std::vector<std::pair<int, int>> before, after;

        for (const auto& n : first.getNotes())
            if (n.drum == drumIndex (Drum::TomLow))
                before.emplace_back (n.step, n.velocity);

        for (const auto& n : second.getNotes())
            if (n.drum == drumIndex (Drum::TomLow))
                after.emplace_back (n.step, n.velocity);

        check (before == after, "locked lane was regenerated");
        check (! patternsIdentical (first, second), "unlocked lanes did not change");
    });

    //--------------------------------------------------------------------------
    runTest ("Evolve mutates without destroying the fill", []
    {
        FillSettings s;
        s.seed = 77;
        s.complexity = 6.0f;

        auto original = FillGenerator::generate (s);

        // A hand placed note must survive Evolve untouched.
        original.toggleNoteAt (drumIndex (Drum::Clap), 3, 99);

        const auto evolved = FillGenerator::evolve (original, s, GrooveInfo(), 4242);

        check (! patternsIdentical (original, evolved), "evolve changed nothing");
        check (evolved.size() > original.size() / 2, "evolve destroyed the fill");

        bool foundUserNote = false;

        for (const auto& n : evolved.getNotes())
            if (n.drum == drumIndex (Drum::Clap) && n.step == 3 && n.velocity == 99)
                foundUserNote = true;

        check (foundUserNote, "evolve overwrote a hand edited note");

        // Deterministic for a given seed.
        const auto again = FillGenerator::evolve (original, s, GrooveInfo(), 4242);
        check (patternsIdentical (evolved, again), "evolve is not reproducible");
    });

    //--------------------------------------------------------------------------
    runTest ("Morphing crossfades between two templates", []
    {
        FillSettings s;
        s.seed = 31;
        s.type = FillType::SnareRoll;

        FillSettings morphed = s;
        morphed.morphEnabled = true;
        morphed.morphType = FillType::TomFill;

        morphed.morphAmount = 0.0f;
        const auto atZero = FillGenerator::generate (morphed);
        const auto plain  = FillGenerator::generate (s);
        check (patternsIdentical (atZero, plain), "morph 0% is not the source template");

        morphed.morphAmount = 1.0f;
        const auto atOne = FillGenerator::generate (morphed);

        const int tomsAtOne = countForDrum (atOne, Drum::TomLow)
                            + countForDrum (atOne, Drum::TomMid)
                            + countForDrum (atOne, Drum::TomHigh);
        const int tomsAtZero = countForDrum (atZero, Drum::TomLow)
                             + countForDrum (atZero, Drum::TomMid)
                             + countForDrum (atZero, Drum::TomHigh);

        check (tomsAtOne > tomsAtZero, "morph 100% did not bring in the second template");

        morphed.morphAmount = 0.5f;
        const auto atHalf = FillGenerator::generate (morphed);
        check (! atHalf.isEmpty(), "half morph is empty");
        check (! patternsIdentical (atHalf, atZero) && ! patternsIdentical (atHalf, atOne),
               "half morph equals one of the endpoints");
    });

    //--------------------------------------------------------------------------
    runTest ("Transition modes shape the fill", []
    {
        int breakdownTotal = 0, seamlessTotal = 0;
        float buildUpFirstHalf = 0.0f, buildUpSecondHalf = 0.0f;

        for (uint64_t seed = 1; seed <= 16; ++seed)
        {
            FillSettings s;
            s.seed = seed;
            s.complexity = 7.0f;

            s.transition = TransitionMode::Seamless;
            seamlessTotal += FillGenerator::generate (s).size();

            s.transition = TransitionMode::Breakdown;
            breakdownTotal += FillGenerator::generate (s).size();

            s.transition = TransitionMode::BuildUp;
            const auto build = FillGenerator::generate (s);

            for (const auto& n : build.getNotes())
                (n.step < build.getNumSteps() / 2 ? buildUpFirstHalf : buildUpSecondHalf)
                    += static_cast<float> (n.velocity);
        }

        check (breakdownTotal < seamlessTotal, "breakdown is not more minimal than seamless");
        check (buildUpSecondHalf > buildUpFirstHalf * 1.4f, "build-up does not build");

        FillSettings landing;
        landing.type = FillType::CymbalCrash;   // crashOnLand == 1.0
        landing.seed = 3;
        landing.transition = TransitionMode::Seamless;
        check (FillGenerator::generate (landing).hasLanding, "seamless transition has no landing hit");

        landing.transition = TransitionMode::None;
        check (! FillGenerator::generate (landing).hasLanding, "transition None still placed a landing");
    });

    //--------------------------------------------------------------------------
    runTest ("Swing pushes the off-beats late", []
    {
        FillSettings straight;
        straight.type = FillType::HiHatChop;
        straight.complexity = 8.0f;
        straight.seed = 21;
        straight.swing = 0.0f;
        straight.timingJitter = 0.0f;

        FillSettings swung = straight;
        swung.swing = 1.0f;

        // A ratchet stacks extra hits inside a step at rising offsets, and the
        // grid hit is always the earliest one in its cell. Taking the minimum
        // offset per cell therefore measures the grid, not the roll.
        auto offbeatOffset = [] (const FillPattern& p)
        {
            std::vector<float> earliest (static_cast<size_t> (kNumDrums * p.getNumSteps()), 9.0f);

            for (const auto& n : p.getNotes())
            {
                if ((n.step % 2) != 1)
                    continue;

                auto& slot = earliest[static_cast<size_t> (n.drum * p.getNumSteps() + n.step)];
                slot = std::min (slot, n.offset);
            }

            float sum = 0.0f;
            int count = 0;

            for (float v : earliest)
            {
                if (v < 8.0f)
                {
                    sum += v;
                    ++count;
                }
            }

            return count > 0 ? sum / static_cast<float> (count) : 0.0f;
        };

        const float a = offbeatOffset (FillGenerator::generate (straight));
        const float b = offbeatOffset (FillGenerator::generate (swung));

        // HiHat Chop carries a 10% swing bias of its own, hence the tolerance.
        checkNear (a, templateSpec (FillType::HiHatChop).swingBias * 0.3333, 0.02,
                   "straight fill is not straight");
        check (b > 0.28f, "full swing did not delay the off-beats");
        check (b - a > 0.25f, "swing knob had little effect");
    });

    //--------------------------------------------------------------------------
    runTest ("Pattern analyzer reads the groove", []
    {
        const auto straight = PatternAnalyzer::analyse (makeInputLoop (false));
        const auto swung    = PatternAnalyzer::analyse (makeInputLoop (true));

        check (straight.valid, "straight loop was not analysed");
        check (straight.hasBackbeat, "backbeat not detected");
        checkNear (straight.swing, 0.0, 0.05, "straight loop reported as swung");
        check (swung.swing > 0.8f, "shuffled loop not detected as swung");
        check (straight.channelWeight[static_cast<size_t> (drumIndex (Drum::Kick))] > 0.15f,
               "kick weight missing from histogram");
        check (! PatternAnalyzer::analyse (FillPattern (16)).valid,
               "empty pattern reported as valid");

        // The analysed groove must actually reach the generated fill.
        FillSettings s;
        s.seed = 8;
        s.followInputGroove = true;
        s.swing = 0.0f;
        s.timingJitter = 0.0f;
        s.type = FillType::HiHatChop;
        s.complexity = 8.0f;

        const auto withGroove = FillGenerator::generate (s, swung);
        float sum = 0.0f;
        int count = 0;

        for (const auto& n : withGroove.getNotes())
        {
            if ((n.step % 2) == 1)
            {
                sum += n.offset;
                ++count;
            }
        }

        check (count > 0 && (sum / static_cast<float> (count)) > 0.1f,
               "fill did not inherit swing from the input pattern");
    });

    //--------------------------------------------------------------------------
    runTest ("Manual step editing", []
    {
        FillPattern p (16);
        check (p.toggleNoteAt (drumIndex (Drum::Snare), 4), "toggle did not add");
        check (p.hasNoteAt (drumIndex (Drum::Snare), 4), "note not found after add");
        check (! p.toggleNoteAt (drumIndex (Drum::Snare), 4), "second toggle did not remove");
        check (! p.hasNoteAt (drumIndex (Drum::Snare), 4), "note still there after remove");

        p.toggleNoteAt (drumIndex (Drum::Kick), 0, 120);
        p.moveCell (drumIndex (Drum::Kick), 0, drumIndex (Drum::TomHigh), 7);
        check (! p.hasNoteAt (drumIndex (Drum::Kick), 0), "moved note left behind");
        check (p.hasNoteAt (drumIndex (Drum::TomHigh), 7), "moved note did not arrive");
        check (p.velocityAt (drumIndex (Drum::TomHigh), 7) == 120, "velocity lost in the move");

        p.addNote (drumIndex (Drum::Snare), 99, 100);   // out of range
        check (p.size() == 1, "out of range note was accepted");

        p.setNumSteps (8);
        for (const auto& n : p.getNotes())
            check (n.step < 8, "shrinking the pattern left a stale note");
    });

    //--------------------------------------------------------------------------
    runTest ("MIDI export is a valid format 0 file", []
    {
        FillSettings s;
        s.seed = 11;
        s.type = FillType::TomFill;

        const auto fill = FillGenerator::generate (s);
        const auto midi = renderMidiFile (fill, 128.0);

        check (midi.size() > 22, "midi file is too short");
        check (midi[0] == 'M' && midi[1] == 'T' && midi[2] == 'h' && midi[3] == 'd',
               "missing MThd header");

        const uint32_t headerLength = (static_cast<uint32_t> (midi[4]) << 24)
                                    | (static_cast<uint32_t> (midi[5]) << 16)
                                    | (static_cast<uint32_t> (midi[6]) << 8)
                                    | static_cast<uint32_t> (midi[7]);
        checkNear (headerLength, 6.0, 0.0, "header length is not 6");
        check (midi[8] == 0 && midi[9] == 0, "not format 0");
        check (midi[10] == 0 && midi[11] == 1, "expected exactly one track");
        check (midi[14] == 'M' && midi[15] == 'T' && midi[16] == 'r' && midi[17] == 'k',
               "missing MTrk chunk");

        // One note-on + one note-off per note, plus the landing when present.
        int noteOns = 0;

        for (size_t i = 22; i < midi.size(); ++i)
            if (midi[i] == 0x99)
                ++noteOns;

        check (noteOns >= fill.size(), "not every note reached the midi file");

        // Last three bytes are the end-of-track meta event.
        check (midi[midi.size() - 3] == 0xFF && midi[midi.size() - 2] == 0x2F,
               "missing end of track");
    });

    //--------------------------------------------------------------------------
    runTest ("JSON round trip", []
    {
        auto obj = JsonValue::object();
        obj.set ("name", std::string ("Peak \"Roll\"\n#1"));
        obj.set ("count", 42);
        obj.set ("ratio", 0.625);
        obj.set ("on", true);

        auto arr = JsonValue::array();
        arr.append (JsonValue (1));
        arr.append (JsonValue (std::string ("two")));
        obj.set ("list", arr);

        const auto parsed = JsonValue::parse (obj.toString (2));
        check (parsed.isObject(), "pretty printed JSON did not parse back");
        check (parsed["name"].asString() == "Peak \"Roll\"\n#1", "string escaping broke");
        check (parsed["count"].asInt() == 42, "int round trip failed");
        checkNear (parsed["ratio"].asDouble(), 0.625, 1.0e-9, "double round trip failed");
        check (parsed["on"].asBool(), "bool round trip failed");
        check (parsed["list"].size() == 2, "array round trip failed");
        check (JsonValue::parse ("{ bad json ").isNull(), "malformed JSON was accepted");

        // Settings + pattern.
        FillSettings s;
        s.type = FillType::Polyrhythmic;
        s.complexity = 8.5f;
        s.intensity = 3.5f;
        s.lengthSteps = 32;
        s.swing = 0.42f;
        s.morphEnabled = true;
        s.morphType = FillType::ShuffleFill;
        s.morphAmount = 0.3f;
        s.transition = TransitionMode::BuildUp;
        s.focus[3] = false;
        s.locked[5] = true;
        s.channelSwing[2] = 0.6f;
        s.seed = 987654321;

        const auto restored = FillSettings::fromJson (JsonValue::parse (s.toJson().toString()));
        check (restored.type == s.type, "template lost");
        checkNear (restored.complexity, s.complexity, 1.0e-4, "complexity lost");
        checkNear (restored.swing, s.swing, 1.0e-4, "swing lost");
        check (restored.morphEnabled && restored.morphType == s.morphType, "morph settings lost");
        check (restored.transition == s.transition, "transition lost");
        check (! restored.focus[3] && restored.locked[5], "focus/lock flags lost");
        checkNear (restored.channelSwing[2], 0.6, 1.0e-4, "per-channel swing lost");
        check (restored.seed == s.seed, "seed lost");

        const auto fill = FillGenerator::generate (s);
        const auto fillBack = patternFromJson (JsonValue::parse (patternToJson (fill).toString()));
        check (patternsIdentical (fill, fillBack), "pattern round trip changed the notes");
        check (fillBack.hasLanding == fill.hasLanding, "landing flag lost");
    });

    //--------------------------------------------------------------------------
    runTest ("Preset library", []
    {
        FillLibrary library;

        check (library.numUsedSlots() == 40, "expected 40 factory presets (4 genres x 10 templates)");
        check (library.favouriteSlots().size() == FillLibrary::kNumQuick,
               "quick fill favourites not initialised");
        check (library.getQuickFillSlot (0) >= 0, "quick fill pad 0 is empty");
        check (library.slotsOfGenre (Genre::Techno).size() == kNumFillTypes,
               "techno pack is incomplete");
        check (library.slotsOfType (FillType::SnareRoll).size() == 4,
               "expected one snare roll per genre");
        check (! library.slotsOfVibe (Vibe::Peak).empty(), "no peak-time presets");

        for (int slot : library.allUsedSlots())
            check (! library.getSlot (slot).pattern.isEmpty(), "factory preset has no notes");

        FillSettings s;
        s.type = FillType::TripletFill;
        s.seed = 4;
        const auto fill = FillGenerator::generate (s);

        const int slot = library.store (-1, fill, s, {}, Vibe::Peak, Genre::Acid, 140.0f);
        check (slot >= 0, "store failed");
        check (library.getSlot (slot).name == FillLibrary::autoName (s), "auto naming failed");
        check (library.getSlot (slot).used, "stored slot not marked used");

        // BPM suggestions should surface the closest hints first.
        const auto suggestions = library.suggestionsForBpm (140.0f, 3);
        check (! suggestions.empty(), "no bpm suggestions");
        check (library.getSlot (suggestions.front()).bpmHint >= 132.0f,
               "bpm suggestion is not the closest match");

        // Export / import.
        const auto exported = library.exportPreset (slot);
        check (! exported.empty(), "export produced nothing");

        FillLibrary target;
        const int imported = target.importPreset (exported);
        check (imported >= 0, "import failed");
        check (patternsIdentical (target.getSlot (imported).pattern, fill),
               "imported preset lost its notes");
        check (target.getSlot (imported).settings.type == FillType::TripletFill,
               "imported preset lost its settings");
        check (target.importPreset ("not json at all") == -1, "garbage import was accepted");

        // Whole library persistence.
        FillLibrary reloaded;
        reloaded.fromJson (JsonValue::parse (library.toJson().toString()));
        check (reloaded.numUsedSlots() == library.numUsedSlots(), "library slot count changed");
        check (reloaded.getQuickFillSlot (3) == library.getQuickFillSlot (3), "quick fills lost");
        check (patternsIdentical (reloaded.getSlot (slot).pattern, fill),
               "library round trip changed a pattern");

        library.clearSlot (slot);
        check (! library.isSlotUsed (slot), "clearSlot did not clear");
    });

    //--------------------------------------------------------------------------
    runTest ("Undo history is 20 deep", []
    {
        FillHistory history;
        FillSettings s;

        check (! history.canUndo() && ! history.canRedo(), "fresh history is not empty");

        for (int i = 0; i < 30; ++i)
        {
            s.seed = static_cast<uint64_t> (i + 1);
            history.push (FillGenerator::generate (s), s);
        }

        check (history.size() == FillHistory::kMaxDepth, "history grew past its limit");

        HistoryEntry entry;
        check (history.undo (entry), "undo failed");
        check (entry.settings.seed == 29, "undo returned the wrong entry");
        check (history.canRedo(), "redo unavailable after undo");
        check (history.redo (entry), "redo failed");
        check (entry.settings.seed == 30, "redo returned the wrong entry");

        // A new push after undoing drops the redo tail.
        history.undo (entry);
        s.seed = 4242;
        history.push (FillGenerator::generate (s), s);
        check (! history.canRedo(), "redo tail survived a new push");

        int undos = 0;

        while (history.undo (entry))
            ++undos;

        check (undos == FillHistory::kMaxDepth - 1, "could not walk the whole history back");
    });

    //--------------------------------------------------------------------------
    runTest ("Drum synth renders clean audio", []
    {
        DrumSynth synth;
        synth.prepare (48000.0);

        std::vector<float> left (4800, 0.0f), right (4800, 0.0f);

        for (int drum = 0; drum < kNumDrums; ++drum)
        {
            synth.reset();
            std::fill (left.begin(), left.end(), 0.0f);
            std::fill (right.begin(), right.end(), 0.0f);

            synth.trigger (drum, 120);
            check (synth.getActiveVoiceCount() == 1, "trigger did not start a voice");

            synth.process (left.data(), right.data(), static_cast<int> (left.size()));

            float peak = 0.0f;

            for (size_t i = 0; i < left.size(); ++i)
            {
                check (std::isfinite (left[i]) && std::isfinite (right[i]),
                       std::string ("non-finite sample from ") + drumInfo (drum).name);
                peak = std::max (peak, std::fabs (left[i]) + std::fabs (right[i]));
            }

            check (peak > 0.05f, std::string ("silent voice: ") + drumInfo (drum).name);
            check (peak <= 2.0f, std::string ("clipping voice: ") + drumInfo (drum).name);
        }

        // Everything must decay to silence and free its voice.
        synth.reset();
        synth.trigger (drumIndex (Drum::Crash), 127);
        std::vector<float> tail (48000 * 6, 0.0f), tailR (48000 * 6, 0.0f);
        synth.process (tail.data(), tailR.data(), static_cast<int> (tail.size()));
        check (synth.getActiveVoiceCount() == 0, "voice never released");

        // Voice stealing must stay within the pool.
        synth.reset();

        for (int i = 0; i < DrumSynth::kMaxVoices * 3; ++i)
            synth.trigger (i % kNumDrums, 100);

        check (synth.getActiveVoiceCount() <= DrumSynth::kMaxVoices, "voice pool overflowed");
    });

    //--------------------------------------------------------------------------
    runTest ("Analyze Fill produces an explanation", []
    {
        FillSettings s;
        s.seed = 19;
        const auto fill = FillGenerator::generate (s);
        const auto groove = PatternAnalyzer::analyse (makeInputLoop (true));

        const auto text = PatternAnalyzer::explainFill (fill, groove, s.type, s.complexity, s.intensity);
        check (text.size() > 120, "explanation is suspiciously short");
        check (text.find ("Snare Roll") != std::string::npos, "explanation does not name the template");
        check (groove.describe().find ("swing") != std::string::npos,
               "groove description does not mention swing");
    });

    //--------------------------------------------------------------------------
    std::printf ("--------------------------------\n%d checks, %d failed\n\n",
                 testsRun, testsFailed);

    return testsFailed == 0 ? 0 : 1;
}
