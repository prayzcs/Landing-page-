/*
  ==============================================================================

    Parameters.h
    Parameter IDs and the APVTS layout. Every control on the panel is a real
    automatable parameter, so a fill can be swept from the DAW timeline.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Core/DrumKit.h"
#include "Core/FillSettings.h"

namespace dfg::params
{

//==============================================================================
inline constexpr const char* templateId   = "template";
inline constexpr const char* lengthId     = "length";
inline constexpr const char* complexityId = "complexity";
inline constexpr const char* intensityId  = "intensity";
inline constexpr const char* velRandomId  = "velRandom";
inline constexpr const char* swingId      = "swing";
inline constexpr const char* jitterId     = "jitter";
inline constexpr const char* velCurveId   = "velCurve";

inline constexpr const char* morphOnId     = "morphOn";
inline constexpr const char* morphTypeId   = "morphType";
inline constexpr const char* morphAmountId = "morphAmount";

inline constexpr const char* transitionId  = "transition";
inline constexpr const char* crossfadeId   = "crossfade";
inline constexpr const char* landingId     = "landing";

inline constexpr const char* followGrooveId = "followGroove";
inline constexpr const char* matchLengthId  = "matchLength";

inline constexpr const char* autoTriggerId = "autoTrigger";
inline constexpr const char* previewSynthId = "previewSynth";
inline constexpr const char* midiOutId     = "midiOut";
inline constexpr const char* outputGainId  = "outputGain";

inline juce::String focusId   (int drum) { return "focus_"  + juce::String (drumInfo (drum).id); }
inline juce::String lockId    (int drum) { return "lock_"   + juce::String (drumInfo (drum).id); }
inline juce::String chanSwingId (int drum) { return "cswing_" + juce::String (drumInfo (drum).id); }

//==============================================================================
inline juce::StringArray templateNames()
{
    juce::StringArray names;

    for (int i = 0; i < kNumFillTypes; ++i)
        names.add (templateSpec (i).name);

    return names;
}

inline juce::StringArray lengthNames()  { return { "8 Steps", "16 Steps", "32 Steps" }; }

inline juce::StringArray transitionNames()
{
    juce::StringArray names;

    for (int i = 0; i < static_cast<int> (TransitionMode::NumModes); ++i)
        names.add (transitionModeName (static_cast<TransitionMode> (i)));

    return names;
}

/** How often a fill fires by itself while the host is playing. */
inline juce::StringArray autoTriggerNames()
{
    return { "Manual", "Every 2 Bars", "Every 4 Bars", "Every 8 Bars", "Every 16 Bars" };
}

inline int autoTriggerBars (int index)
{
    switch (index)
    {
        case 1:  return 2;
        case 2:  return 4;
        case 3:  return 8;
        case 4:  return 16;
        default: return 0;   // manual
    }
}

inline int lengthFromIndex (int index)
{
    switch (index)
    {
        case 0:  return 8;
        case 2:  return 32;
        default: return 16;
    }
}

inline int indexFromLength (int steps)
{
    if (steps <= 8)  return 0;
    if (steps <= 16) return 1;
    return 2;
}

//==============================================================================
inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;

    AudioProcessorValueTreeState::ParameterLayout layout;

    auto percentRange = NormalisableRange<float> (0.0f, 100.0f, 0.1f);

    auto addFloat = [&layout] (const char* id, const String& name,
                               NormalisableRange<float> range, float defaultValue,
                               const String& suffix = {})
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, range, defaultValue,
            AudioParameterFloatAttributes().withLabel (suffix)));
    };

    auto addChoice = [&layout] (const char* id, const String& name,
                                const StringArray& choices, int defaultIndex)
    {
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id, 1 }, name, choices, defaultIndex));
    };

    auto addBool = [&layout] (const String& id, const String& name, bool defaultValue)
    {
        layout.add (std::make_unique<AudioParameterBool> (
            ParameterID { id, 1 }, name, defaultValue));
    };

    //--------------------------------------------------------------------------
    addChoice (templateId, "Fill Template", templateNames(), 0);
    addChoice (lengthId,   "Fill Length",   lengthNames(),   1);

    addFloat (complexityId, "Complexity", NormalisableRange<float> (1.0f, 10.0f, 0.01f), 5.0f);
    addFloat (intensityId,  "Intensity",  NormalisableRange<float> (1.0f, 10.0f, 0.01f), 5.0f);

    addFloat (velRandomId, "Velocity Randomness", percentRange, 18.0f, "%");
    addFloat (swingId,     "Timing Swing",        percentRange, 0.0f,  "%");
    addFloat (jitterId,    "Timing Jitter",       percentRange, 10.0f, "%");
    addFloat (velCurveId,  "Velocity Curve",      percentRange, 50.0f, "%");

    addBool   (morphOnId,   "Morph Enable", false);
    addChoice (morphTypeId, "Morph Target", templateNames(), 1);
    addFloat  (morphAmountId, "Morph Amount", percentRange, 0.0f, "%");

    addChoice (transitionId, "Transition", transitionNames(), 1);
    addFloat  (crossfadeId,  "Crossfade", NormalisableRange<float> (0.0f, 4.0f, 0.05f), 1.0f, "steps");
    addBool   (landingId,    "Landing Hit", true);

    addBool (followGrooveId, "Follow Input Groove", true);
    addBool (matchLengthId,  "Match Input Length",  false);

    addChoice (autoTriggerId, "Auto Trigger", autoTriggerNames(), 0);
    addBool   (previewSynthId, "Preview Synth", true);
    addBool   (midiOutId,      "MIDI Output",   true);

    addFloat (outputGainId, "Output Gain",
              NormalisableRange<float> (-40.0f, 6.0f, 0.1f), -3.0f, "dB");

    //--------------------------------------------------------------------------
    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        const auto& info = drumInfo (drum);

        addBool (focusId (drum), String (info.name) + " Focus", true);
        addBool (lockId (drum),  String (info.name) + " Lock",  false);

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { chanSwingId (drum), 1 },
            String (info.name) + " Swing",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("%")));
    }

    return layout;
}

} // namespace dfg::params
