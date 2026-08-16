/*
  ==============================================================================

    PluginProcessor.h
    The VST3 / AU wrapper around the fill engine.

    Threading model:
      - Fills are generated on the message thread (they allocate).
      - The audio thread only ever reads a published snapshot of the current
        fill through a small triple buffer, so it never blocks and never
        allocates.
      - Incoming MIDI is captured into a lock-free ring by the audio thread and
        drained by a timer on the message thread, where it is analysed.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Core/DrumSynth.h"
#include "Core/FillGenerator.h"
#include "Core/FillHistory.h"
#include "Core/FillLibrary.h"
#include "Core/PatternAnalyzer.h"
#include "Parameters.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

//==============================================================================
class DrumFillGeneratorAudioProcessor final : public juce::AudioProcessor,
                                              public juce::ChangeBroadcaster,
                                              private juce::Timer
{
public:
    DrumFillGeneratorAudioProcessor();
    ~DrumFillGeneratorAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Editor facing API - all of this is message thread only.
    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

    /** Reads the current panel state out of the parameters. */
    dfg::FillSettings getSettings() const;

    /** Pushes a settings struct back into the parameters (used by presets). */
    void applySettings (const dfg::FillSettings& settings);

    /** Generates a fill. `newSeed` rolls a fresh seed ("Generate"/"Regenerate"),
        otherwise the current seed is reused so the result is reproducible.
    */
    void generateFill (bool newSeed);

    /** Re-renders the current fill with the same seed after a control moved.
        Keeps the sliders feeling live without filling the undo stack with one
        entry per pixel of slider travel.
    */
    void refreshFillFromSettings();

    /** Mutates the current fill slightly. */
    void evolveFill();

    bool undo();
    bool redo();
    bool canUndo() const { return history.canUndo(); }
    bool canRedo() const { return history.canRedo(); }

    dfg::FillPattern getCurrentFill() const   { return currentFill; }
    dfg::FillPattern getInputPattern() const  { return inputPattern; }
    dfg::GrooveInfo  getGroove() const        { return groove; }

    //-- manual step editing ---------------------------------------------------
    void toggleStep (int drum, int step);
    void moveStep (int fromDrum, int fromStep, int toDrum, int toStep);
    void nudgeVelocity (int drum, int step, int delta);
    void clearFill();

    //-- playback --------------------------------------------------------------
    void startPreview();
    void stopPreview();
    bool isPreviewing() const { return previewActive.load(); }

    /** Position of the playhead in steps, or -1 when nothing is playing. */
    float getPlayheadSteps() const { return playheadSteps.load(); }

    float getOutputLevel() const { return synth.getLevel(); }
    float getDrumLevel (int drum) const { return synth.getDrumLevel (drum); }
    double getHostBpm() const { return hostBpm.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }

    //-- library ---------------------------------------------------------------
    dfg::FillLibrary& getLibrary() { return library; }

    int  savePresetToSlot (int slot, const juce::String& name,
                           dfg::Vibe vibe, dfg::Genre genre, const juce::String& description);
    bool loadPresetFromSlot (int slot);
    void triggerQuickFill (int quickIndex);
    void setSlotFavourite (int slot, bool shouldBeFavourite);

    //-- import / export -------------------------------------------------------
    bool exportCurrentFillAsMidi (const juce::File& file) const;
    bool exportPresetToFile (int slot, const juce::File& file) const;
    bool importPresetFromFile (const juce::File& file);
    int  batchExportMidi (const juce::File& folder) const;

    /** Plain language explanation of the current fill ("Analyze Fill"). */
    juce::String describeCurrentFill() const;

private:
    //==========================================================================
    void timerCallback() override;

    void publishFill();
    void pushHistory();
    void drainCapturedNotes();
    void updateInputAnalysis();

    dfg::FillSettings makeSettingsFromParameters() const;

    //==========================================================================
    // Message thread state
    dfg::FillPattern  currentFill { 16 };
    dfg::FillPattern  inputPattern { 16 };
    dfg::GrooveInfo   groove;
    dfg::FillLibrary  library;
    dfg::FillHistory  history;
    juce::Random      seedSource;
    uint64_t          currentSeed = 1;

    //==========================================================================
    // Shared with the audio thread
    struct PatternPublisher
    {
        void publish (const dfg::FillPattern& pattern)
        {
            const int next = (writeIndex + 1) % 3;
            slots[static_cast<size_t> (next)] = pattern;
            live.store (next, std::memory_order_release);
            writeIndex = next;
        }

        const dfg::FillPattern& read() const noexcept
        {
            return slots[static_cast<size_t> (live.load (std::memory_order_acquire))];
        }

        std::array<dfg::FillPattern, 3> slots { dfg::FillPattern (16),
                                                dfg::FillPattern (16),
                                                dfg::FillPattern (16) };
        std::atomic<int> live { 0 };
        int writeIndex = 0;
    };

    PatternPublisher published;

    struct CapturedNote
    {
        int   drum = 0;
        float positionSteps = 0.0f;
        int   velocity = 100;
    };

    static constexpr int kCaptureSize = 512;
    std::array<CapturedNote, kCaptureSize> captureRing;
    std::atomic<int> captureWritePos { 0 };
    int captureReadPos = 0;

    struct PendingNoteOff
    {
        int noteNumber = 0;
        int samplesLeft = 0;
    };

    std::vector<PendingNoteOff> pendingNoteOffs;

    dfg::DrumSynth synth;

    std::atomic<bool>   previewActive { false };
    std::atomic<bool>   triggerRequested { false };
    std::atomic<float>  playheadSteps { -1.0f };
    std::atomic<double> hostBpm { 128.0 };
    std::atomic<bool>   hostPlaying { false };

    // Audio thread only
    bool   fillActive = false;
    double fillStartBeat = 0.0;
    double previewBeat = 0.0;
    bool   wasHostPlaying = false;
    double lastHostPpq = 0.0;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumFillGeneratorAudioProcessor)
};
