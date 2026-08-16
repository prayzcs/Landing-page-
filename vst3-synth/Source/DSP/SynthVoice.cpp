#include "SynthVoice.h"

SynthVoice::SynthVoice (const Wavetables& tables)
    : wavetables (tables), osc1 (tables), osc2 (tables), subOsc (tables)
{
}

void SynthVoice::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;

    osc1.setSampleRate (sampleRate);
    osc2.setSampleRate (sampleRate);
    subOsc.setSampleRate (sampleRate);

    filter.setSampleRate (sampleRate);
    filter.reset();

    ampEnvelope.setSampleRate (sampleRate);
    filterEnvelope.setSampleRate (sampleRate);

    noteNumberGlide.reset (sampleRate, 0.0);
}

void SynthVoice::startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    currentVelocity = velocity;
    currentPitchBendSemitones = ((float) currentPitchWheelPosition - 8192.0f) / 8192.0f * blockParams.pitchBendRangeSemitones;

    ampEnvelope.setParameters (blockParams.ampEnvParams);
    filterEnvelope.setParameters (blockParams.filterEnvParams);
    ampEnvelope.noteOn();
    filterEnvelope.noteOn();

    noteNumberGlide.reset (sampleRate, (double) juce::jmax (0.0f, blockParams.glideSeconds));

    const auto targetNote = (float) midiNoteNumber;
    if (! voiceWasActive)
        noteNumberGlide.setCurrentAndTargetValue (targetNote);
    else
        noteNumberGlide.setTargetValue (targetNote);

    voiceWasActive = true;
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnvelope.noteOff();
        filterEnvelope.noteOff();
    }
    else
    {
        ampEnvelope.reset();
        filterEnvelope.reset();
        filter.reset();
        voiceWasActive = false;
        clearCurrentNote();
    }
}

void SynthVoice::pitchWheelMoved (int newPitchWheelValue)
{
    currentPitchBendSemitones = ((float) newPitchWheelValue - 8192.0f) / 8192.0f * blockParams.pitchBendRangeSemitones;
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    ampEnvelope.setParameters (blockParams.ampEnvParams);
    filterEnvelope.setParameters (blockParams.filterEnvParams);

    osc1.setWaveIndex (blockParams.osc1Wave);
    osc2.setWaveIndex (blockParams.osc2Wave);
    subOsc.setWaveIndex (Wavetables::Sine);
    subOsc.setMorph (0.0f);

    const auto* lfo1 = blockParams.lfoBuffers != nullptr ? blockParams.lfoBuffers->getReadPointer (0) : nullptr;
    const auto* lfo2 = blockParams.lfoBuffers != nullptr ? blockParams.lfoBuffers->getReadPointer (1) : nullptr;
    const auto* lfo3 = blockParams.lfoBuffers != nullptr ? blockParams.lfoBuffers->getReadPointer (2) : nullptr;

    constexpr float pitchModRangeSemitones = 12.0f;
    constexpr float filterModRangeOctaves = 4.0f;
    constexpr float filterEnvRangeOctaves = 6.0f;

    const int numOutChannels = outputBuffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        const int sampleIndex = startSample + i;

        const float noteNumber = noteNumberGlide.getNextValue();
        const float ampEnvValue = ampEnvelope.getNextSample();
        const float filterEnvValue = filterEnvelope.getNextSample();

        ModMatrix::Values values;
        values.lfo[0] = lfo1 != nullptr ? lfo1[sampleIndex] : 0.0f;
        values.lfo[1] = lfo2 != nullptr ? lfo2[sampleIndex] : 0.0f;
        values.lfo[2] = lfo3 != nullptr ? lfo3[sampleIndex] : 0.0f;
        values.filterEnv = filterEnvValue;
        values.velocity = currentVelocity;
        values.modWheel = blockParams.modWheel01;
        values.pitchBend = blockParams.pitchBendRangeSemitones > 0.0f
                                ? currentPitchBendSemitones / blockParams.pitchBendRangeSemitones
                                : 0.0f;

        const auto getMod = [this, &values] (int dest)
        {
            return blockParams.modMatrix != nullptr ? blockParams.modMatrix->getModulation (dest, values) : 0.0f;
        };

        const float baseNote = noteNumber + currentPitchBendSemitones;

        const float osc1PitchMod = getMod (ModMatrix::DstOsc1Pitch) * pitchModRangeSemitones;
        const float osc2PitchMod = getMod (ModMatrix::DstOsc2Pitch) * pitchModRangeSemitones;

        osc1.setMorph (juce::jlimit (0.0f, 1.0f, blockParams.osc1Morph + getMod (ModMatrix::DstOsc1Morph)));
        osc2.setMorph (juce::jlimit (0.0f, 1.0f, blockParams.osc2Morph + getMod (ModMatrix::DstOsc2Morph)));

        osc1.setFrequency (noteToHz (baseNote + blockParams.osc1Semis + osc1PitchMod));
        osc2.setFrequency (noteToHz (baseNote + blockParams.osc2Semis + osc2PitchMod));

        const float subDivisor = blockParams.subOctave == 0 ? 2.0f : 4.0f;
        subOsc.setFrequency (noteToHz (baseNote) / subDivisor);

        const float sample1 = osc1.renderNextSample() * blockParams.osc1Level;
        const float sample2 = osc2.renderNextSample() * blockParams.osc2Level;

        const float subLevelFinal = juce::jlimit (0.0f, 1.0f, blockParams.subLevel * (1.0f + getMod (ModMatrix::DstSubLevel)));
        const float sampleSub = subOsc.renderNextSample() * subLevelFinal;

        const float mixed = sample1 + sample2 + sampleSub;

        const float keytrackOctaves = (noteNumber - 60.0f) * blockParams.filterKeytrack / 12.0f;
        const float cutoffModOctaves = getMod (ModMatrix::DstFilterCutoff) * filterModRangeOctaves;
        const float envModOctaves = blockParams.filterEnvAmount * filterEnvValue * filterEnvRangeOctaves;

        const float cutoffHz = juce::jlimit (20.0f, 20000.0f,
            blockParams.filterCutoffHz * std::pow (2.0f, keytrackOctaves + cutoffModOctaves + envModOctaves));

        filter.setParameters (cutoffHz, blockParams.filterResonance, blockParams.filterDrive);
        const float filtered = filter.processSample (mixed);

        const float ampModMul = juce::jmax (0.0f, 1.0f + getMod (ModMatrix::DstAmpLevel));
        const float outSample = filtered * ampEnvValue * currentVelocity * blockParams.masterGainLinear * ampModMul;

        for (int ch = 0; ch < numOutChannels; ++ch)
            outputBuffer.addSample (ch, sampleIndex, outSample);

        if (! ampEnvelope.isActive())
        {
            voiceWasActive = false;
            clearCurrentNote();
            break;
        }
    }
}
