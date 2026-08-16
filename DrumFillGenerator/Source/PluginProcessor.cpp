/*
  ==============================================================================

    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace dfg;

//==============================================================================
DrumFillGeneratorAudioProcessor::DrumFillGeneratorAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "state", params::createParameterLayout())
{
    pendingNoteOffs.reserve (64);
    inputPattern.setNumSteps (16);

    // Start with something on screen rather than an empty grid.
    generateFill (true);

    startTimer (80);
}

DrumFillGeneratorAudioProcessor::~DrumFillGeneratorAudioProcessor()
{
    stopTimer();
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    synth.prepare (sampleRate);
    pendingNoteOffs.clear();
    fillActive = false;
    previewBeat = 0.0;
    playheadSteps.store (-1.0f);
}

void DrumFillGeneratorAudioProcessor::releaseResources()
{
    synth.reset();
    pendingNoteOffs.clear();
}

bool DrumFillGeneratorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

//==============================================================================
FillSettings DrumFillGeneratorAudioProcessor::makeSettingsFromParameters() const
{
    FillSettings s;

    auto value = [this] (const juce::String& id)
    {
        if (auto* raw = apvts.getRawParameterValue (id))
            return raw->load();

        return 0.0f;
    };

    s.type        = static_cast<FillType> (juce::jlimit (0, kNumFillTypes - 1,
                                                         static_cast<int> (value (params::templateId))));
    s.lengthSteps = params::lengthFromIndex (static_cast<int> (value (params::lengthId)));
    s.complexity  = value (params::complexityId);
    s.intensity   = value (params::intensityId);

    s.velocityRandomness = value (params::velRandomId) * 0.01f;
    s.swing              = value (params::swingId)     * 0.01f;
    s.timingJitter       = value (params::jitterId)    * 0.01f;
    s.velocityCurve      = value (params::velCurveId)  * 0.01f;

    s.morphEnabled = value (params::morphOnId) > 0.5f;
    s.morphType    = static_cast<FillType> (juce::jlimit (0, kNumFillTypes - 1,
                                                          static_cast<int> (value (params::morphTypeId))));
    s.morphAmount  = value (params::morphAmountId) * 0.01f;

    s.transition = static_cast<TransitionMode> (
        juce::jlimit (0, static_cast<int> (TransitionMode::NumModes) - 1,
                      static_cast<int> (value (params::transitionId))));
    s.crossfadeSteps = value (params::crossfadeId);
    s.landingCrash   = value (params::landingId) > 0.5f;

    s.followInputGroove = value (params::followGrooveId) > 0.5f;
    s.matchInputLength  = value (params::matchLengthId) > 0.5f;

    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        const auto idx = static_cast<size_t> (drum);
        s.focus[idx]        = value (params::focusId (drum)) > 0.5f;
        s.locked[idx]       = value (params::lockId (drum)) > 0.5f;
        s.channelSwing[idx] = value (params::chanSwingId (drum)) * 0.01f;
    }

    s.clampAll();
    return s;
}

FillSettings DrumFillGeneratorAudioProcessor::getSettings() const
{
    auto s = makeSettingsFromParameters();
    s.seed = currentSeed;
    return s;
}

void DrumFillGeneratorAudioProcessor::applySettings (const FillSettings& settings)
{
    auto set = [this] (const juce::String& id, float plainValue)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
    };

    set (params::templateId,   static_cast<float> (static_cast<int> (settings.type)));
    set (params::lengthId,     static_cast<float> (params::indexFromLength (settings.lengthSteps)));
    set (params::complexityId, settings.complexity);
    set (params::intensityId,  settings.intensity);
    set (params::velRandomId,  settings.velocityRandomness * 100.0f);
    set (params::swingId,      settings.swing * 100.0f);
    set (params::jitterId,     settings.timingJitter * 100.0f);
    set (params::velCurveId,   settings.velocityCurve * 100.0f);
    set (params::morphOnId,    settings.morphEnabled ? 1.0f : 0.0f);
    set (params::morphTypeId,  static_cast<float> (static_cast<int> (settings.morphType)));
    set (params::morphAmountId, settings.morphAmount * 100.0f);
    set (params::transitionId, static_cast<float> (static_cast<int> (settings.transition)));
    set (params::crossfadeId,  settings.crossfadeSteps);
    set (params::landingId,    settings.landingCrash ? 1.0f : 0.0f);
    set (params::followGrooveId, settings.followInputGroove ? 1.0f : 0.0f);
    set (params::matchLengthId,  settings.matchInputLength ? 1.0f : 0.0f);

    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        const auto idx = static_cast<size_t> (drum);
        set (params::focusId (drum),     settings.focus[idx] ? 1.0f : 0.0f);
        set (params::lockId (drum),      settings.locked[idx] ? 1.0f : 0.0f);
        set (params::chanSwingId (drum), settings.channelSwing[idx] * 100.0f);
    }

    currentSeed = settings.seed;
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::generateFill (bool newSeed)
{
    if (newSeed)
        currentSeed = static_cast<uint64_t> (seedSource.nextInt64()) | 1ull;

    auto settings = getSettings();

    const FillPattern previous = currentFill;
    currentFill = FillGenerator::generate (settings, groove, &previous);

    pushHistory();
    publishFill();
    sendChangeMessage();
}

void DrumFillGeneratorAudioProcessor::refreshFillFromSettings()
{
    const auto settings = getSettings();
    const FillPattern previous = currentFill;

    currentFill = FillGenerator::generate (settings, groove, &previous);

    history.replaceCurrent (currentFill, settings);
    publishFill();
    sendChangeMessage();
}

void DrumFillGeneratorAudioProcessor::evolveFill()
{
    const auto settings = getSettings();
    const uint64_t mutationSeed = static_cast<uint64_t> (seedSource.nextInt64()) | 1ull;

    currentFill = FillGenerator::evolve (currentFill, settings, groove, mutationSeed);

    pushHistory();
    publishFill();
    sendChangeMessage();
}

bool DrumFillGeneratorAudioProcessor::undo()
{
    HistoryEntry entry;

    if (! history.undo (entry))
        return false;

    currentFill = entry.pattern;
    currentSeed = entry.settings.seed;
    applySettings (entry.settings);
    publishFill();
    sendChangeMessage();
    return true;
}

bool DrumFillGeneratorAudioProcessor::redo()
{
    HistoryEntry entry;

    if (! history.redo (entry))
        return false;

    currentFill = entry.pattern;
    currentSeed = entry.settings.seed;
    applySettings (entry.settings);
    publishFill();
    sendChangeMessage();
    return true;
}

void DrumFillGeneratorAudioProcessor::pushHistory()
{
    history.push (currentFill, getSettings());
}

void DrumFillGeneratorAudioProcessor::publishFill()
{
    published.publish (currentFill);
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::toggleStep (int drum, int step)
{
    const auto settings = getSettings();
    currentFill.toggleNoteAt (drum, step,
                              juce::jlimit (1, 127, 70 + static_cast<int> (settings.intensity * 5.0f)));
    history.replaceCurrent (currentFill, settings);
    publishFill();
    sendChangeMessage();
}

void DrumFillGeneratorAudioProcessor::moveStep (int fromDrum, int fromStep, int toDrum, int toStep)
{
    currentFill.moveCell (fromDrum, fromStep, toDrum, toStep);
    history.replaceCurrent (currentFill, getSettings());
    publishFill();
    sendChangeMessage();
}

void DrumFillGeneratorAudioProcessor::nudgeVelocity (int drum, int step, int delta)
{
    for (auto& n : currentFill.getNotes())
    {
        if (n.drum == drum && n.step == step)
        {
            n.velocity = juce::jlimit (1, 127, n.velocity + delta);
            n.userEdited = true;
        }
    }

    history.replaceCurrent (currentFill, getSettings());
    publishFill();
    sendChangeMessage();
}

void DrumFillGeneratorAudioProcessor::clearFill()
{
    currentFill.clear();
    pushHistory();
    publishFill();
    sendChangeMessage();
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::startPreview()
{
    previewActive.store (true);
    triggerRequested.store (true);
}

void DrumFillGeneratorAudioProcessor::stopPreview()
{
    previewActive.store (false);
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::timerCallback()
{
    drainCapturedNotes();
}

void DrumFillGeneratorAudioProcessor::drainCapturedNotes()
{
    const int writePos = captureWritePos.load (std::memory_order_acquire);

    if (writePos == captureReadPos)
        return;

    bool changed = false;

    while (captureReadPos != writePos)
    {
        const auto& note = captureRing[static_cast<size_t> (captureReadPos % kCaptureSize)];
        captureReadPos = (captureReadPos + 1) % (kCaptureSize * 64);

        const int steps = inputPattern.getNumSteps();
        const int step  = static_cast<int> (std::floor (note.positionSteps)) % steps;

        if (step < 0 || note.drum < 0)
            continue;

        // A new hit on a lane/step replaces the old one: the capture window is
        // a rolling picture of the incoming loop, not a growing pile.
        inputPattern.removeNotesAt (note.drum, step);

        Note n;
        n.drum     = note.drum;
        n.step     = step;
        n.velocity = note.velocity;
        n.offset   = note.positionSteps - std::floor (note.positionSteps);

        // Fold a late hit that is nearly on the next step back onto this one,
        // so swing shows up as an offset instead of a quantisation error.
        if (n.offset > 0.75f)
        {
            n.step   = (step + 1) % steps;
            n.offset -= 1.0f;
        }

        inputPattern.addNote (n);
        changed = true;
    }

    if (changed)
        updateInputAnalysis();
}

void DrumFillGeneratorAudioProcessor::updateInputAnalysis()
{
    inputPattern.sort();
    groove = PatternAnalyzer::analyse (inputPattern);
    sendChangeMessage();
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    //--------------------------------------------------------------------------
    // Transport
    double bpm = hostBpm.load();
    double beatAtBlockStart = previewBeat;
    bool playing = false;
    double beatsPerBar = 4.0;

    if (auto* playHead = getPlayHead())
    {
        if (const auto position = playHead->getPosition())
        {
            if (const auto hostTempo = position->getBpm())
                bpm = *hostTempo;

            playing = position->getIsPlaying();

            if (const auto ppq = position->getPpqPosition())
                beatAtBlockStart = *ppq;

            if (const auto sig = position->getTimeSignature())
                if (sig->denominator > 0)
                    beatsPerBar = 4.0 * static_cast<double> (sig->numerator)
                                      / static_cast<double> (sig->denominator);
        }
    }

    bpm = juce::jlimit (20.0, 999.0, bpm);
    hostBpm.store (bpm);
    hostPlaying.store (playing);

    if (! playing)
        beatAtBlockStart = previewBeat;

    const double beatsPerSample = bpm / (60.0 * currentSampleRate);
    const double blockBeats = beatsPerSample * static_cast<double> (numSamples);
    const double beatAtBlockEnd = beatAtBlockStart + blockBeats;

    //--------------------------------------------------------------------------
    // MIDI input capture: what the DAW / Loop Generator is feeding us.
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (! message.isNoteOn())
            continue;

        const int drum = drumForMidiNote (message.getNoteNumber());

        if (drum < 0)
            continue;

        const double beat = beatAtBlockStart
                          + beatsPerSample * static_cast<double> (metadata.samplePosition);
        const double stepsPerBeat = 4.0;
        const double barSteps = beatsPerBar * stepsPerBeat;
        double positionSteps = std::fmod (beat * stepsPerBeat, barSteps);

        if (positionSteps < 0.0)
            positionSteps += barSteps;

        const int writePos = captureWritePos.load (std::memory_order_relaxed);
        captureRing[static_cast<size_t> (writePos % kCaptureSize)] =
            CapturedNote { drum, static_cast<float> (positionSteps), message.getVelocity() };
        captureWritePos.store ((writePos + 1) % (kCaptureSize * 64), std::memory_order_release);
    }

    //--------------------------------------------------------------------------
    const auto& fill = published.read();
    const int stepsPerBeat = juce::jmax (1, fill.getStepsPerBeat());
    const double fillBeats = static_cast<double> (fill.getNumSteps())
                           / static_cast<double> (stepsPerBeat);

    // Host relocated (loop wrap, rewind): drop the armed fill so it re-arms
    // against the new position instead of firing in the wrong place.
    if (playing && std::abs (beatAtBlockStart - lastHostPpq) > blockBeats * 4.0 + 0.05)
        fillActive = false;

    if (playing != wasHostPlaying)
    {
        fillActive = false;
        wasHostPlaying = playing;
    }

    lastHostPpq = beatAtBlockEnd;

    //--------------------------------------------------------------------------
    // Arm the fill: manual preview trigger, or the auto trigger grid.
    if (triggerRequested.exchange (false))
    {
        fillActive = true;
        fillStartBeat = beatAtBlockStart;
    }
    else if (playing && ! fillActive)
    {
        const int bars = params::autoTriggerBars (
            static_cast<int> (apvts.getRawParameterValue (params::autoTriggerId)->load()));

        if (bars > 0)
        {
            const double period = beatsPerBar * static_cast<double> (bars);

            if (period > 0.0)
            {
                const double boundary = std::ceil ((beatAtBlockStart + 1.0e-9) / period) * period;
                const double start = boundary - fillBeats;

                if (beatAtBlockEnd > start)
                {
                    fillActive = true;
                    fillStartBeat = start;
                }
            }
        }
    }

    //--------------------------------------------------------------------------
    // Collect the note events that fall inside this block.
    struct Event { int sampleOffset; int drum; int velocity; float lengthSteps; };
    std::array<Event, 128> events;
    int numEvents = 0;

    auto addEvent = [&] (double noteBeat, int drum, int velocity, float lengthSteps)
    {
        if (numEvents >= static_cast<int> (events.size()))
            return;

        if (noteBeat < beatAtBlockStart || noteBeat >= beatAtBlockEnd)
            return;

        const int offset = juce::jlimit (0, numSamples - 1,
                                         static_cast<int> ((noteBeat - beatAtBlockStart) / beatsPerSample));
        events[static_cast<size_t> (numEvents++)] = Event { offset, drum, velocity, lengthSteps };
    };

    if (fillActive)
    {
        for (const auto& note : fill.getNotes())
        {
            const double noteBeat = fillStartBeat
                                  + static_cast<double> (note.position())
                                        / static_cast<double> (stepsPerBeat);
            addEvent (noteBeat, note.drum, note.velocity, note.lengthSteps);
        }

        if (fill.hasLanding)
            addEvent (fillStartBeat + fillBeats, fill.landing.drum, fill.landing.velocity, 4.0f);

        // Playhead read-out for the GUI.
        const double relative = (beatAtBlockStart - fillStartBeat) * static_cast<double> (stepsPerBeat);
        playheadSteps.store (static_cast<float> (relative));

        if (beatAtBlockEnd > fillStartBeat + fillBeats + (1.0 / static_cast<double> (stepsPerBeat)))
        {
            fillActive = false;
            playheadSteps.store (-1.0f);

            if (! playing)
                previewActive.store (false);
        }
    }
    else
    {
        playheadSteps.store (-1.0f);
    }

    std::sort (events.begin(), events.begin() + numEvents,
               [] (const Event& a, const Event& b) { return a.sampleOffset < b.sampleOffset; });

    //--------------------------------------------------------------------------
    // Emit MIDI and render the preview synth in segments between the events.
    const bool wantsMidiOut = apvts.getRawParameterValue (params::midiOutId)->load() > 0.5f;
    const bool wantsSynth   = apvts.getRawParameterValue (params::previewSynthId)->load() > 0.5f;
    const float gain = juce::Decibels::decibelsToGain (
        apvts.getRawParameterValue (params::outputGainId)->load(), -40.0f);

    synth.setGain (gain);

    juce::MidiBuffer generated;

    float* left  = buffer.getNumChannels() > 0 ? buffer.getWritePointer (0) : nullptr;
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;

    int rendered = 0;

    auto renderTo = [&] (int targetSample)
    {
        const int count = juce::jlimit (0, numSamples - rendered, targetSample - rendered);

        if (count <= 0 || left == nullptr)
            return;

        if (wantsSynth)
            synth.process (left + rendered, right + rendered, count);

        rendered += count;
    };

    for (int i = 0; i < numEvents; ++i)
    {
        const auto& e = events[static_cast<size_t> (i)];
        renderTo (e.sampleOffset);

        const int noteNumber = drumInfo (e.drum).midiNote;

        generated.addEvent (juce::MidiMessage::noteOn (10, noteNumber,
                                                       static_cast<juce::uint8> (e.velocity)),
                            e.sampleOffset);

        const int lengthSamples = juce::jmax (16, static_cast<int> (
            static_cast<double> (e.lengthSteps) / static_cast<double> (stepsPerBeat)
                / beatsPerSample));

        pendingNoteOffs.push_back ({ noteNumber, e.sampleOffset + lengthSamples });

        if (wantsSynth)
            synth.trigger (e.drum, e.velocity);
    }

    renderTo (numSamples);

    // Note-offs, carried across block boundaries.
    for (auto it = pendingNoteOffs.begin(); it != pendingNoteOffs.end();)
    {
        if (it->samplesLeft < numSamples)
        {
            generated.addEvent (juce::MidiMessage::noteOff (10, it->noteNumber),
                                juce::jmax (0, it->samplesLeft));
            it = pendingNoteOffs.erase (it);
        }
        else
        {
            it->samplesLeft -= numSamples;
            ++it;
        }
    }

    // The plugin is the source of the fill, so the incoming pattern is consumed
    // for analysis rather than echoed back out.
    midiMessages.clear();

    if (wantsMidiOut)
        midiMessages.swapWith (generated);

    if (buffer.getNumChannels() == 1 && left != nullptr)
    {
        // Mono host: fold the pair down.
        juce::FloatVectorOperations::multiply (left, 0.7071f, numSamples);
    }

    previewBeat = beatAtBlockEnd;
}

//==============================================================================
int DrumFillGeneratorAudioProcessor::savePresetToSlot (int slot, const juce::String& name,
                                                       Vibe vibe, Genre genre,
                                                       const juce::String& description)
{
    const int written = library.store (slot, currentFill, getSettings(),
                                       name.toStdString(), vibe, genre,
                                       static_cast<float> (hostBpm.load()));

    if (written >= 0 && description.isNotEmpty())
        library.getSlot (written).description = description.toStdString();

    sendChangeMessage();
    return written;
}

bool DrumFillGeneratorAudioProcessor::loadPresetFromSlot (int slot)
{
    if (! library.isSlotUsed (slot))
        return false;

    const auto& preset = library.getSlot (slot);

    applySettings (preset.settings);
    currentFill = preset.pattern;
    pushHistory();
    publishFill();
    sendChangeMessage();
    return true;
}

void DrumFillGeneratorAudioProcessor::triggerQuickFill (int quickIndex)
{
    const int slot = library.getQuickFillSlot (quickIndex);

    if (slot < 0)
        return;

    if (loadPresetFromSlot (slot))
        startPreview();
}

void DrumFillGeneratorAudioProcessor::setSlotFavourite (int slot, bool shouldBeFavourite)
{
    if (! library.isSlotUsed (slot))
        return;

    library.getSlot (slot).favourite = shouldBeFavourite;
    sendChangeMessage();
}

//==============================================================================
bool DrumFillGeneratorAudioProcessor::exportCurrentFillAsMidi (const juce::File& file) const
{
    const auto bytes = renderMidiFile (currentFill, hostBpm.load());

    if (bytes.empty())
        return false;

    return file.replaceWithData (bytes.data(), bytes.size());
}

bool DrumFillGeneratorAudioProcessor::exportPresetToFile (int slot, const juce::File& file) const
{
    const auto text = library.exportPreset (slot);

    if (text.empty())
        return false;

    return file.replaceWithText (juce::String (text));
}

bool DrumFillGeneratorAudioProcessor::importPresetFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    const int slot = library.importPreset (file.loadFileAsString().toStdString());

    if (slot < 0)
        return false;

    sendChangeMessage();
    return true;
}

int DrumFillGeneratorAudioProcessor::batchExportMidi (const juce::File& folder) const
{
    if (! folder.isDirectory())
        return 0;

    int written = 0;

    for (int slot : library.allUsedSlots())
    {
        const auto& preset = library.getSlot (slot);
        const auto bytes = renderMidiFile (preset.pattern, preset.bpmHint);

        if (bytes.empty())
            continue;

        const auto file = folder.getChildFile (
            juce::File::createLegalFileName (juce::String (preset.name)) + ".mid");

        if (file.replaceWithData (bytes.data(), bytes.size()))
            ++written;
    }

    return written;
}

juce::String DrumFillGeneratorAudioProcessor::describeCurrentFill() const
{
    const auto settings = getSettings();
    return juce::String (PatternAnalyzer::explainFill (currentFill, groove, settings.type,
                                                       settings.complexity, settings.intensity));
}

//==============================================================================
void DrumFillGeneratorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();

    state.setProperty ("seed", juce::String (static_cast<juce::int64> (currentSeed)), nullptr);
    state.setProperty ("fill", juce::String (patternToJson (currentFill).toString()), nullptr);
    state.setProperty ("library", juce::String (library.toJson().toString()), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DrumFillGeneratorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);

    if (! state.isValid() || state.getType() != apvts.state.getType())
        return;

    const auto fillJson    = state.getProperty ("fill").toString();
    const auto libraryJson = state.getProperty ("library").toString();
    const auto seedText    = state.getProperty ("seed").toString();

    apvts.replaceState (state);

    if (seedText.isNotEmpty())
        currentSeed = static_cast<uint64_t> (seedText.getLargeIntValue());

    if (libraryJson.isNotEmpty())
        library.fromJson (JsonValue::parse (libraryJson.toStdString()));

    if (fillJson.isNotEmpty())
        currentFill = patternFromJson (JsonValue::parse (fillJson.toStdString()));

    history.clear();
    pushHistory();
    publishFill();
    sendChangeMessage();
}

//==============================================================================
juce::AudioProcessorEditor* DrumFillGeneratorAudioProcessor::createEditor()
{
    return new DrumFillGeneratorAudioProcessorEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumFillGeneratorAudioProcessor();
}
