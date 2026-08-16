#include "PluginProcessor.h"
#include "PluginEditor.h"

NovaWaveAudioProcessor::NovaWaveAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , apvts (*this, nullptr, "PARAMS", Params::createLayout())
    , presetManager (apvts)
{
    synth.addSound (new SynthSound());

    for (auto& voicePtr : voices)
    {
        auto* voice = new SynthVoice (wavetables);
        synth.addVoice (voice);
        voicePtr = voice;
    }
}

void NovaWaveAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (auto* voice : voices)
        voice->prepare (sampleRate);

    for (auto& lfo : lfos)
    {
        lfo.setSampleRate (sampleRate);
        lfo.reset();
    }

    lfoBuffers.setSize (Params::numLFOs, juce::jmax (1, samplesPerBlock));
}

bool NovaWaveAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}

void NovaWaveAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isController() && msg.getControllerNumber() == 1)
            smoothedModWheel = (float) msg.getControllerValue() / 127.0f;
    }

    double hostBpm = 120.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
            if (auto bpm = position->getBpm())
                hostBpm = *bpm;
    }

    const auto getParam = [this] (const juce::String& id)
    {
        return apvts.getRawParameterValue (id)->load();
    };

    lfoBuffers.setSize (Params::numLFOs, numSamples, false, false, true);
    for (int i = 0; i < Params::numLFOs; ++i)
    {
        lfos[(size_t) i].setWaveform ((int) getParam (Params::lfoWave (i)));
        lfos[(size_t) i].updateRate (getParam (Params::lfoSync (i)) > 0.5f,
                                      getParam (Params::lfoRate (i)),
                                      hostBpm,
                                      (int) getParam (Params::lfoSyncDiv (i)));

        auto* dest = lfoBuffers.getWritePointer (i);
        for (int s = 0; s < numSamples; ++s)
            dest[s] = lfos[(size_t) i].renderNextSample();
    }

    for (int i = 0; i < Params::numModSlots; ++i)
        modMatrix.setSlot (i,
                            (int) getParam (Params::modSource (i)),
                            (int) getParam (Params::modDest (i)),
                            getParam (Params::modAmount (i)));

    VoiceBlockParams vp;
    vp.osc1Wave = (int) getParam (Params::osc1Wave);
    vp.osc2Wave = (int) getParam (Params::osc2Wave);
    vp.osc1Morph = getParam (Params::osc1Morph);
    vp.osc2Morph = getParam (Params::osc2Morph);
    vp.osc1Semis = getParam (Params::osc1Coarse) + getParam (Params::osc1Fine) / 100.0f;
    vp.osc2Semis = getParam (Params::osc2Coarse) + getParam (Params::osc2Fine) / 100.0f;
    vp.osc1Level = getParam (Params::osc1Level);
    vp.osc2Level = getParam (Params::osc2Level);
    vp.subLevel = getParam (Params::subLevel);
    vp.subOctave = (int) getParam (Params::subOctave);
    vp.filterCutoffHz = getParam (Params::filterCutoff);
    vp.filterResonance = getParam (Params::filterResonance);
    vp.filterEnvAmount = getParam (Params::filterEnvAmount);
    vp.filterKeytrack = getParam (Params::filterKeytrack);
    vp.filterDrive = getParam (Params::filterDrive);
    vp.ampEnvParams = { getParam (Params::ampAttack) / 1000.0f, getParam (Params::ampDecay) / 1000.0f,
                         getParam (Params::ampSustain), getParam (Params::ampRelease) / 1000.0f };
    vp.filterEnvParams = { getParam (Params::filtAttack) / 1000.0f, getParam (Params::filtDecay) / 1000.0f,
                            getParam (Params::filtSustain), getParam (Params::filtRelease) / 1000.0f };
    vp.masterGainLinear = juce::Decibels::decibelsToGain (getParam (Params::masterGain));
    vp.glideSeconds = getParam (Params::voiceGlide) / 1000.0f;
    vp.pitchBendRangeSemitones = 2.0f;
    vp.modWheel01 = smoothedModWheel;
    vp.modMatrix = &modMatrix;
    vp.lfoBuffers = &lfoBuffers;

    for (auto* voice : voices)
        voice->prepareBlock (vp);

    synth.renderNextBlock (buffer, midiMessages, 0, numSamples);

    if (scopeSource != nullptr)
        scopeSource->pushBuffer (buffer);
}

juce::AudioProcessorEditor* NovaWaveAudioProcessor::createEditor()
{
    return new NovaWaveAudioProcessorEditor (*this);
}

void NovaWaveAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        juce::AudioProcessor::copyXmlToBinary (*xml, destData);
}

void NovaWaveAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid() && tree.getType() == apvts.state.getType())
            apvts.replaceState (tree);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NovaWaveAudioProcessor();
}
