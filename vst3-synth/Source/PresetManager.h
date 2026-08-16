#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// Saves/loads the full plugin state (the AudioProcessorValueTreeState tree)
// as XML preset files on disk, and ships a handful of factory presets so
// the plugin is immediately usable after loading.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& stateToUse);

    void savePreset (const juce::String& name);
    bool loadPreset (const juce::String& name);
    void deletePreset (const juce::String& name);

    juce::StringArray getAllPresetNames() const;
    juce::String getCurrentPresetName() const noexcept { return currentPresetName; }

    // Loads the preset before/after the current one in the sorted list;
    // returns the new preset name, or an empty string if there was none.
    juce::String loadNext();
    juce::String loadPrevious();

    juce::File getPresetsDirectory() const { return presetsDirectory; }

private:
    void createFactoryPresetsIfMissing();
    juce::File getFileForPreset (const juce::String& name) const;

    juce::AudioProcessorValueTreeState& apvts;
    juce::File presetsDirectory;
    juce::String currentPresetName { "Init" };
};
