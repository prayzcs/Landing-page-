#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// Central registry of every automatable parameter ID and the layout used to
// build the AudioProcessorValueTreeState. Every other module (voice, GUI,
// mod matrix) reads parameter values by these string IDs, so this file is
// the single source of truth for the plugin's parameter set.
namespace Params
{
    static constexpr int numModSlots = 4;
    static constexpr int numLFOs = 3;
    static constexpr int numVoices = 16;

    // Oscillator 1
    static constexpr auto osc1Wave   = "osc1Wave";
    static constexpr auto osc1Morph  = "osc1Morph";
    static constexpr auto osc1Coarse = "osc1Coarse";
    static constexpr auto osc1Fine   = "osc1Fine";
    static constexpr auto osc1Level  = "osc1Level";

    // Oscillator 2
    static constexpr auto osc2Wave   = "osc2Wave";
    static constexpr auto osc2Morph  = "osc2Morph";
    static constexpr auto osc2Coarse = "osc2Coarse";
    static constexpr auto osc2Fine   = "osc2Fine";
    static constexpr auto osc2Level  = "osc2Level";

    // Sub oscillator
    static constexpr auto subLevel  = "subLevel";
    static constexpr auto subOctave = "subOctave";

    // Filter
    static constexpr auto filterCutoff    = "filterCutoff";
    static constexpr auto filterResonance = "filterResonance";
    static constexpr auto filterEnvAmount = "filterEnvAmount";
    static constexpr auto filterKeytrack  = "filterKeytrack";
    static constexpr auto filterDrive     = "filterDrive";

    // Amp envelope
    static constexpr auto ampAttack  = "ampAttack";
    static constexpr auto ampDecay   = "ampDecay";
    static constexpr auto ampSustain = "ampSustain";
    static constexpr auto ampRelease = "ampRelease";

    // Filter envelope
    static constexpr auto filtAttack  = "filtAttack";
    static constexpr auto filtDecay   = "filtDecay";
    static constexpr auto filtSustain = "filtSustain";
    static constexpr auto filtRelease = "filtRelease";

    // Master
    static constexpr auto masterGain = "masterGain";
    static constexpr auto voiceGlide = "voiceGlide";

    inline juce::String lfoWave(int i)    { return "lfo" + juce::String(i + 1) + "Wave"; }
    inline juce::String lfoRate(int i)    { return "lfo" + juce::String(i + 1) + "Rate"; }
    inline juce::String lfoSync(int i)    { return "lfo" + juce::String(i + 1) + "Sync"; }
    inline juce::String lfoSyncDiv(int i) { return "lfo" + juce::String(i + 1) + "SyncDiv"; }

    inline juce::String modSource(int i) { return "mod" + juce::String(i + 1) + "Source"; }
    inline juce::String modDest(int i)   { return "mod" + juce::String(i + 1) + "Dest"; }
    inline juce::String modAmount(int i) { return "mod" + juce::String(i + 1) + "Amount"; }

    extern const juce::StringArray waveNames;
    extern const juce::StringArray lfoWaveNames;
    extern const juce::StringArray syncDivNames;
    extern const juce::StringArray modSourceNames;
    extern const juce::StringArray modDestNames;

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
