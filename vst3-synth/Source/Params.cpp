#include "Params.h"

namespace Params
{
    const juce::StringArray waveNames    { "Sine", "Triangle", "Saw", "Square" };
    const juce::StringArray lfoWaveNames { "Sine", "Triangle", "Saw", "Square", "Sample & Hold" };
    const juce::StringArray syncDivNames { "1/1", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T", "1/4D", "1/8D" };
    const juce::StringArray modSourceNames { "None", "LFO 1", "LFO 2", "LFO 3", "Filter Env", "Velocity", "Mod Wheel", "Pitch Bend" };
    const juce::StringArray modDestNames   { "None", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 1 Morph", "Osc 2 Morph", "Filter Cutoff", "Amp Level", "Sub Level" };

    static juce::String hzToText (float v, int)       { return juce::String (v, 2) + " Hz"; }
    static juce::String msToText (float v, int)       { return v < 1000.0f ? juce::String (v, 1) + " ms" : juce::String (v / 1000.0f, 2) + " s"; }
    static juce::String pctToText (float v, int)      { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
    static juce::String semiToText (float v, int)     { return juce::String (juce::roundToInt (v)) + " st"; }
    static juce::String centsToText (float v, int)    { return juce::String (juce::roundToInt (v)) + " ct"; }
    static juce::String dbToText (float v, int)       { return juce::String (v, 1) + " dB"; }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        auto addFloat = [&params] (const juce::String& id, const juce::String& name,
                                    juce::NormalisableRange<float> range, float def,
                                    std::function<juce::String (float, int)> toText = nullptr)
        {
            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, 1 }, name, range, def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText)));
        };

        auto addChoice = [&params] (const juce::String& id, const juce::String& name,
                                     const juce::StringArray& choices, int def)
        {
            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { id, 1 }, name, choices, def));
        };

        auto addBool = [&params] (const juce::String& id, const juce::String& name, bool def)
        {
            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { id, 1 }, name, def));
        };

        // Oscillator 1
        addChoice (osc1Wave, "Osc 1 Wave", waveNames, 2);
        addFloat  (osc1Morph, "Osc 1 Morph", { 0.0f, 1.0f }, 0.0f, pctToText);
        addFloat  (osc1Coarse, "Osc 1 Coarse", { -24.0f, 24.0f, 1.0f }, 0.0f, semiToText);
        addFloat  (osc1Fine, "Osc 1 Fine", { -100.0f, 100.0f }, 0.0f, centsToText);
        addFloat  (osc1Level, "Osc 1 Level", { 0.0f, 1.0f }, 0.8f, pctToText);

        // Oscillator 2
        addChoice (osc2Wave, "Osc 2 Wave", waveNames, 2);
        addFloat  (osc2Morph, "Osc 2 Morph", { 0.0f, 1.0f }, 0.0f, pctToText);
        addFloat  (osc2Coarse, "Osc 2 Coarse", { -24.0f, 24.0f, 1.0f }, 0.0f, semiToText);
        addFloat  (osc2Fine, "Osc 2 Fine", { -100.0f, 100.0f }, 7.0f, centsToText);
        addFloat  (osc2Level, "Osc 2 Level", { 0.0f, 1.0f }, 0.5f, pctToText);

        // Sub oscillator
        addFloat  (subLevel, "Sub Level", { 0.0f, 1.0f }, 0.4f, pctToText);
        addChoice (subOctave, "Sub Octave", { "-1", "-2" }, 0);

        // Filter
        addFloat (filterCutoff, "Cutoff", juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 8000.0f, hzToText);
        addFloat (filterResonance, "Resonance", { 0.0f, 1.0f }, 0.2f, pctToText);
        addFloat (filterEnvAmount, "Filter Env Amount", { -1.0f, 1.0f }, 0.5f, pctToText);
        addFloat (filterKeytrack, "Keytrack", { 0.0f, 1.0f }, 0.3f, pctToText);
        addFloat (filterDrive, "Drive", { 1.0f, 4.0f }, 1.0f, dbToText);

        // Amp envelope
        addFloat (ampAttack, "Amp Attack", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 5.0f, msToText);
        addFloat (ampDecay, "Amp Decay", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 200.0f, msToText);
        addFloat (ampSustain, "Amp Sustain", { 0.0f, 1.0f }, 0.8f, pctToText);
        addFloat (ampRelease, "Amp Release", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 300.0f, msToText);

        // Filter envelope
        addFloat (filtAttack, "Filter Attack", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 5.0f, msToText);
        addFloat (filtDecay, "Filter Decay", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 400.0f, msToText);
        addFloat (filtSustain, "Filter Sustain", { 0.0f, 1.0f }, 0.3f, pctToText);
        addFloat (filtRelease, "Filter Release", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 300.0f, msToText);

        // Master
        addFloat (masterGain, "Master Gain", juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f), -6.0f, dbToText);
        addFloat (voiceGlide, "Glide", juce::NormalisableRange<float> (0.0f, 2000.0f, 1.0f, 0.4f), 0.0f, msToText);

        // LFOs
        for (int i = 0; i < numLFOs; ++i)
        {
            addChoice (lfoWave (i), "LFO " + juce::String (i + 1) + " Wave", lfoWaveNames, 0);
            addFloat  (lfoRate (i), "LFO " + juce::String (i + 1) + " Rate",
                       juce::NormalisableRange<float> (0.01f, 20.0f, 0.001f, 0.4f), 1.0f + (float) i, hzToText);
            addBool   (lfoSync (i), "LFO " + juce::String (i + 1) + " Sync", false);
            addChoice (lfoSyncDiv (i), "LFO " + juce::String (i + 1) + " Sync Div", syncDivNames, 2);
        }

        // Modulation matrix
        for (int i = 0; i < numModSlots; ++i)
        {
            addChoice (modSource (i), "Mod " + juce::String (i + 1) + " Source", modSourceNames, 0);
            addChoice (modDest (i), "Mod " + juce::String (i + 1) + " Dest", modDestNames, 0);
            addFloat  (modAmount (i), "Mod " + juce::String (i + 1) + " Amount", { -1.0f, 1.0f }, 0.0f, pctToText);
        }

        return { params.begin(), params.end() };
    }
}
