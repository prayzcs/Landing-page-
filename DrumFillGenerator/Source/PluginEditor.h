/*
  ==============================================================================

    PluginEditor.h

    Layout:
      top     - transport / branding / level meter
      then    - the template selector row
      middle  - parameters | fill deck | analysis   +   preset browser (right)
      then    - the action bar (generate, regenerate, evolve, undo, ...)
      bottom  - the before / after 32-step sequencer

  ==============================================================================
*/

#pragma once

#include "PluginProcessor.h"

#include "GUI/FillLookAndFeel.h"
#include "GUI/ParameterPanel.h"
#include "GUI/PerformancePads.h"
#include "GUI/PresetBrowser.h"
#include "GUI/StepSequencerComponent.h"
#include "GUI/TemplateSelector.h"
#include "GUI/TransportBar.h"

//==============================================================================
class DrumFillGeneratorAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                    private juce::Timer,
                                                    private juce::ChangeListener
{
public:
    explicit DrumFillGeneratorAudioProcessorEditor (DrumFillGeneratorAudioProcessor&);
    ~DrumFillGeneratorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class Page { Parameters, Performance, Analysis };

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void showPage (Page page);
    void refreshFromProcessor();
    void updateAnalysisText();

    void exportCurrentFill();
    void exportSelectedPreset (int slot);
    void importPreset();
    void batchExportMidi();

    DrumFillGeneratorAudioProcessor& processor;

    dfg::gui::FillLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips { this, 700 };

    dfg::gui::TransportBar           transportBar;
    dfg::gui::TemplateSelector       templateSelector;
    dfg::gui::ParameterPanel         parameterPanel;
    dfg::gui::PerformancePads        performancePads;
    dfg::gui::PresetBrowser          presetBrowser;
    dfg::gui::StepSequencerComponent sequencer;

    juce::TextEditor analysisView;

    juce::TextButton parametersTab { "PARAMETERS" };
    juce::TextButton performanceTab { "FILL DECK" };
    juce::TextButton analysisTab { "ANALYZE" };

    juce::TextButton generateButton   { "GENERATE FILL" };
    juce::TextButton regenerateButton { "REGENERATE" };
    juce::TextButton evolveButton     { "EVOLVE" };
    juce::TextButton undoButton       { "UNDO" };
    juce::TextButton redoButton       { "REDO" };
    juce::TextButton clearButton      { "CLEAR" };
    juce::TextButton exportMidiButton { "EXPORT MIDI" };

    std::unique_ptr<juce::FileChooser> fileChooser;

    Page currentPage = Page::Parameters;
    bool settingsDirty = false;
    juce::uint32 lastRegenerateTime = 0;

    juce::Rectangle<int> pageArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumFillGeneratorAudioProcessorEditor)
};
