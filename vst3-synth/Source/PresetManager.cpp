#include "PresetManager.h"
#include "Params.h"

namespace
{
    void writeTreeToFile (const juce::ValueTree& tree, const juce::File& file)
    {
        if (auto xml = tree.createXml())
            xml->writeTo (file);
    }

    void overrideParam (juce::ValueTree& tree, const juce::String& id, float value)
    {
        auto child = tree.getChildWithProperty ("id", id);
        if (child.isValid())
            child.setProperty ("value", value, nullptr);
    }

    using Overrides = std::vector<std::pair<juce::String, float>>;

    std::vector<std::pair<juce::String, Overrides>> getFactoryPresets()
    {
        return {
            { "Warm Pad", {
                { Params::osc1Wave, 1 }, { Params::osc1Morph, 0.3f },
                { Params::osc2Wave, 1 }, { Params::osc2Morph, 0.2f }, { Params::osc2Fine, 6.0f },
                { Params::filterCutoff, 3500.0f }, { Params::filterResonance, 0.15f },
                { Params::ampAttack, 800.0f }, { Params::ampDecay, 1200.0f }, { Params::ampSustain, 0.8f }, { Params::ampRelease, 1500.0f },
                { Params::filtAttack, 600.0f }, { Params::filtDecay, 1000.0f }, { Params::filtSustain, 0.6f }, { Params::filtRelease, 1200.0f },
                { Params::lfoRate (0), 0.4f },
                { Params::modSource (0), 1 }, { Params::modDest (0), 5 }, { Params::modAmount (0), 0.15f },
            } },
            { "Acid Bass", {
                { Params::osc1Wave, 3 }, { Params::osc1Morph, 0.0f }, { Params::osc2Level, 0.0f },
                { Params::subLevel, 0.6f },
                { Params::filterCutoff, 800.0f }, { Params::filterResonance, 0.75f }, { Params::filterEnvAmount, 0.9f },
                { Params::filtAttack, 2.0f }, { Params::filtDecay, 250.0f }, { Params::filtSustain, 0.1f }, { Params::filtRelease, 120.0f },
                { Params::ampAttack, 2.0f }, { Params::ampDecay, 150.0f }, { Params::ampSustain, 0.7f }, { Params::ampRelease, 80.0f },
                { Params::lfoRate (0), 3.0f },
            } },
            { "Pluck Lead", {
                { Params::osc1Wave, 2 }, { Params::osc2Wave, 2 }, { Params::osc2Fine, 9.0f }, { Params::osc2Level, 0.6f },
                { Params::filterCutoff, 6000.0f }, { Params::filterResonance, 0.3f }, { Params::filterEnvAmount, 0.6f },
                { Params::ampAttack, 1.0f }, { Params::ampDecay, 300.0f }, { Params::ampSustain, 0.0f }, { Params::ampRelease, 200.0f },
                { Params::filtAttack, 1.0f }, { Params::filtDecay, 350.0f }, { Params::filtSustain, 0.0f }, { Params::filtRelease, 200.0f },
                { Params::modSource (0), 6 }, { Params::modDest (0), 5 }, { Params::modAmount (0), 0.4f },
            } },
        };
    }
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& stateToUse) : apvts (stateToUse)
{
    presetsDirectory = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                           .getChildFile ("NovaWave")
                           .getChildFile ("Presets");
    presetsDirectory.createDirectory();

    createFactoryPresetsIfMissing();
}

void PresetManager::createFactoryPresetsIfMissing()
{
    if (! presetsDirectory.findChildFiles (juce::File::findFiles, false, "*.xml").isEmpty())
        return;

    const auto initTree = apvts.copyState();
    writeTreeToFile (initTree, getFileForPreset ("Init"));

    for (const auto& [name, overrides] : getFactoryPresets())
    {
        auto tree = initTree.createCopy();
        for (const auto& [id, value] : overrides)
            overrideParam (tree, id, value);

        writeTreeToFile (tree, getFileForPreset (name));
    }
}

juce::File PresetManager::getFileForPreset (const juce::String& name) const
{
    return presetsDirectory.getChildFile (juce::File::createLegalFileName (name) + ".xml");
}

void PresetManager::savePreset (const juce::String& name)
{
    if (name.isEmpty())
        return;

    writeTreeToFile (apvts.copyState(), getFileForPreset (name));
    currentPresetName = name;
}

bool PresetManager::loadPreset (const juce::String& name)
{
    auto file = getFileForPreset (name);
    if (! file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr)
        return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid() || tree.getType() != apvts.state.getType())
        return false;

    apvts.replaceState (tree);
    currentPresetName = name;
    return true;
}

void PresetManager::deletePreset (const juce::String& name)
{
    getFileForPreset (name).deleteFile();
}

juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    for (const auto& file : presetsDirectory.findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (file.getFileNameWithoutExtension());

    names.sort (true);
    return names;
}

juce::String PresetManager::loadNext()
{
    auto names = getAllPresetNames();
    if (names.isEmpty())
        return {};

    auto index = names.indexOf (currentPresetName);
    index = (index + 1) % names.size();
    loadPreset (names[index]);
    return names[index];
}

juce::String PresetManager::loadPrevious()
{
    auto names = getAllPresetNames();
    if (names.isEmpty())
        return {};

    auto index = names.indexOf (currentPresetName);
    index = index <= 0 ? names.size() - 1 : index - 1;
    loadPreset (names[index]);
    return names[index];
}
