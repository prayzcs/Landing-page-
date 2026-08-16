/*
  ==============================================================================

    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginEditor.h"

using namespace dfg;
using namespace dfg::gui;

//==============================================================================
DrumFillGeneratorAudioProcessorEditor::DrumFillGeneratorAudioProcessorEditor (
        DrumFillGeneratorAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      templateSelector (p.apvts, params::templateId),
      parameterPanel (p.apvts),
      performancePads (p.getLibrary()),
      presetBrowser (p.getLibrary())
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (transportBar);
    addAndMakeVisible (templateSelector);
    addAndMakeVisible (parameterPanel);
    addAndMakeVisible (performancePads);
    addAndMakeVisible (presetBrowser);
    addAndMakeVisible (sequencer);

    //--------------------------------------------------------------------------
    analysisView.setMultiLine (true, true);
    analysisView.setReadOnly (true);
    analysisView.setScrollbarsShown (true);
    analysisView.setCaretVisible (false);
    analysisView.setFont (font (12.5f));
    analysisView.setColour (juce::TextEditor::backgroundColourId, col::panel);
    analysisView.setColour (juce::TextEditor::outlineColourId, col::cyan.withAlpha (0.4f));
    addChildComponent (analysisView);

    //--------------------------------------------------------------------------
    // Page tabs
    for (auto* tab : { &parametersTab, &performanceTab, &analysisTab })
    {
        tab->setClickingTogglesState (true);
        tab->setRadioGroupId (7001);
        tab->setColour (juce::TextButton::buttonColourId, col::cyan);
        addAndMakeVisible (tab);
    }

    parametersTab.onClick  = [this] { showPage (Page::Parameters); };
    performanceTab.onClick = [this] { showPage (Page::Performance); };
    analysisTab.onClick    = [this] { showPage (Page::Analysis); };

    //--------------------------------------------------------------------------
    // Action bar
    auto styleAction = [this] (juce::TextButton& button, juce::Colour accent,
                               const juce::String& tooltip)
    {
        button.setColour (juce::TextButton::buttonColourId, accent);
        button.setTooltip (tooltip);
        addAndMakeVisible (button);
    };

    styleAction (generateButton,   col::cyan,   "Generate a brand new fill from the current settings");
    styleAction (regenerateButton, col::cyan,   "Roll a new fill with exactly the same settings");
    styleAction (evolveButton,     col::orange, "Mutate the current fill slightly");
    styleAction (undoButton,       col::panel,  "Step back through the last 20 fills");
    styleAction (redoButton,       col::panel,  "Step forward again");
    styleAction (clearButton,      col::danger, "Empty the fill so you can draw one by hand");
    styleAction (exportMidiButton, col::orange, "Write the current fill to a .mid file");

    generateButton.onClick   = [this] { processor.generateFill (true); };
    regenerateButton.onClick = [this] { processor.generateFill (true); };
    evolveButton.onClick     = [this] { processor.evolveFill(); };
    undoButton.onClick       = [this] { processor.undo(); };
    redoButton.onClick       = [this] { processor.redo(); };
    clearButton.onClick      = [this] { processor.clearFill(); };
    exportMidiButton.onClick = [this] { exportCurrentFill(); };

    //--------------------------------------------------------------------------
    transportBar.onPreviewToggled = [this]
    {
        if (processor.isPreviewing())
            processor.stopPreview();
        else
            processor.startPreview();
    };

    templateSelector.onTemplateChosen = [this] (int) { processor.generateFill (true); };

    // Moving a control re-renders the same fill idea with the same seed, so the
    // sliders feel live without throwing away what you were listening to.
    parameterPanel.onSettingChanged = [this] { settingsDirty = true; };

    //--------------------------------------------------------------------------
    sequencer.onToggleStep = [this] (int drum, int step) { processor.toggleStep (drum, step); };
    sequencer.onMoveStep   = [this] (int fromDrum, int fromStep, int toDrum, int toStep)
                             { processor.moveStep (fromDrum, fromStep, toDrum, toStep); };
    sequencer.onVelocityChange = [this] (int drum, int step, int delta)
                                 { processor.nudgeVelocity (drum, step, delta); };
    sequencer.onLockChanged = [this] (int drum, bool locked)
    {
        if (auto* param = processor.apvts.getParameter (params::lockId (drum)))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (locked ? 1.0f : 0.0f);
            param->endChangeGesture();
        }
    };

    //--------------------------------------------------------------------------
    performancePads.onQuickFill = [this] (int index) { processor.triggerQuickFill (index); };
    performancePads.onGeneratePad = [this] (int templateIndex, float complexity, float intensity)
    {
        auto settings = processor.getSettings();
        settings.type = static_cast<FillType> (templateIndex);
        settings.complexity = complexity;
        settings.intensity = intensity;
        processor.applySettings (settings);
        processor.generateFill (true);
        processor.startPreview();
    };

    //--------------------------------------------------------------------------
    presetBrowser.onLoadSlot = [this] (int slot)
    {
        processor.loadPresetFromSlot (slot);
        refreshFromProcessor();
    };

    presetBrowser.onSaveSlot = [this] (int slot, juce::String name, Vibe vibe, Genre genre)
    {
        processor.savePresetToSlot (slot, name, vibe, genre, {});
    };

    presetBrowser.onFavouriteChanged = [this] (int slot, bool favourite)
    {
        processor.setSlotFavourite (slot, favourite);
        performancePads.refresh();
    };

    presetBrowser.onClearSlot = [this] (int slot)
    {
        processor.getLibrary().clearSlot (slot);
        performancePads.refresh();
    };

    presetBrowser.onExportSlot  = [this] (int slot) { exportSelectedPreset (slot); };
    presetBrowser.onImportPreset = [this] { importPreset(); };
    presetBrowser.onBatchExport  = [this] { batchExportMidi(); };

    //--------------------------------------------------------------------------
    processor.addChangeListener (this);

    showPage (Page::Parameters);
    refreshFromProcessor();

    setResizable (true, true);
    setResizeLimits (1080, 720, 2200, 1500);
    setSize (1240, 812);

    startTimerHz (30);
}

DrumFillGeneratorAudioProcessorEditor::~DrumFillGeneratorAudioProcessorEditor()
{
    processor.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void DrumFillGeneratorAudioProcessorEditor::showPage (Page page)
{
    currentPage = page;

    parameterPanel.setVisible (page == Page::Parameters);
    performancePads.setVisible (page == Page::Performance);
    analysisView.setVisible (page == Page::Analysis);

    parametersTab.setToggleState (page == Page::Parameters, juce::dontSendNotification);
    performanceTab.setToggleState (page == Page::Performance, juce::dontSendNotification);
    analysisTab.setToggleState (page == Page::Analysis, juce::dontSendNotification);

    if (page == Page::Analysis)
        updateAnalysisText();
}

void DrumFillGeneratorAudioProcessorEditor::updateAnalysisText()
{
    analysisView.setText (processor.describeCurrentFill(), false);
}

//==============================================================================
void DrumFillGeneratorAudioProcessorEditor::refreshFromProcessor()
{
    const auto settings = processor.getSettings();

    templateSelector.refresh();
    sequencer.setPatterns (processor.getInputPattern(), processor.getCurrentFill());
    sequencer.setLocks (settings.locked);

    presetBrowser.setSuggestedName (juce::String (FillLibrary::autoName (settings)));
    presetBrowser.refresh();
    performancePads.refresh();

    undoButton.setEnabled (processor.canUndo());
    redoButton.setEnabled (processor.canRedo());

    if (currentPage == Page::Analysis)
        updateAnalysisText();

    const auto groove = processor.getGroove();
    transportBar.setStatusText (groove.valid ? juce::String (groove.describe())
                                             : juce::String ("Send MIDI to learn the groove"));
}

void DrumFillGeneratorAudioProcessorEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshFromProcessor();
}

//==============================================================================
void DrumFillGeneratorAudioProcessorEditor::timerCallback()
{
    // Debounced live re-render while a slider is being dragged.
    if (settingsDirty)
    {
        const auto now = juce::Time::getMillisecondCounter();

        if (now - lastRegenerateTime > 70)
        {
            settingsDirty = false;
            lastRegenerateTime = now;
            processor.refreshFillFromSettings();
        }
    }

    sequencer.setPlayhead (processor.getPlayheadSteps());
    sequencer.pushLevel (processor.getOutputLevel());

    for (int drum = 0; drum < kNumDrums; ++drum)
        sequencer.setLaneLevel (drum, processor.getDrumLevel (drum));

    transportBar.setHostState (processor.getHostBpm(), processor.isHostPlaying());
    transportBar.setPreviewing (processor.isPreviewing() || processor.getPlayheadSteps() >= 0.0f);
    transportBar.setLevel (processor.getOutputLevel());

    presetBrowser.setHostBpm (processor.getHostBpm());
}

//==============================================================================
void DrumFillGeneratorAudioProcessorEditor::exportCurrentFill()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Export fill as MIDI",
        juce::File::getSpecialLocation (juce::File::userMusicDirectory)
            .getChildFile (juce::File::createLegalFileName (
                juce::String (FillLibrary::autoName (processor.getSettings())) + ".mid")),
        "*.mid");

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();

                                  if (file != juce::File{})
                                      processor.exportCurrentFillAsMidi (file);
                              });
}

void DrumFillGeneratorAudioProcessorEditor::exportSelectedPreset (int slot)
{
    if (! processor.getLibrary().isSlotUsed (slot))
        return;

    const auto name = juce::String (processor.getLibrary().getSlot (slot).name);

    fileChooser = std::make_unique<juce::FileChooser> (
        "Export preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile (juce::File::createLegalFileName (name) + ".dfgfill"),
        "*.dfgfill");

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, slot] (const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();

                                  if (file != juce::File{})
                                      processor.exportPresetToFile (slot, file);
                              });
}

void DrumFillGeneratorAudioProcessorEditor::importPreset()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Import preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
        "*.dfgfill;*.json");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();

                                  if (file != juce::File{})
                                  {
                                      processor.importPresetFromFile (file);
                                      presetBrowser.refresh();
                                  }
                              });
}

void DrumFillGeneratorAudioProcessorEditor::batchExportMidi()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Choose a folder for the MIDI files",
        juce::File::getSpecialLocation (juce::File::userMusicDirectory));

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  const auto folder = chooser.getResult();

                                  if (folder != juce::File{})
                                      processor.batchExportMidi (folder);
                              });
}

//==============================================================================
void DrumFillGeneratorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::background);

    // Subtle vignette so the neon panels read as lit objects on a dark desk.
    juce::ColourGradient gradient (col::background.brighter (0.05f),
                                   getWidth() * 0.5f, 0.0f,
                                   col::background.darker (0.4f),
                                   getWidth() * 0.5f, static_cast<float> (getHeight()),
                                   false);
    g.setGradientFill (gradient);
    g.fillRect (getLocalBounds());
}

void DrumFillGeneratorAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced (10);

    transportBar.setBounds (bounds.removeFromTop (46));
    bounds.removeFromTop (8);

    templateSelector.setBounds (bounds.removeFromTop (78));
    bounds.removeFromTop (8);

    //--------------------------------------------------------------------------
    auto middle = bounds.removeFromTop (juce::jmax (220, bounds.getHeight() / 2 - 40));
    auto browserArea = middle.removeFromRight (322);
    presetBrowser.setBounds (browserArea);
    middle.removeFromRight (8);

    auto tabRow = middle.removeFromTop (24);
    parametersTab.setBounds (tabRow.removeFromLeft (110).reduced (1, 2));
    performanceTab.setBounds (tabRow.removeFromLeft (100).reduced (1, 2));
    analysisTab.setBounds (tabRow.removeFromLeft (90).reduced (1, 2));

    pageArea = middle;
    parameterPanel.setBounds (pageArea);
    performancePads.setBounds (pageArea);
    analysisView.setBounds (pageArea.reduced (2));

    bounds.removeFromTop (8);

    //--------------------------------------------------------------------------
    auto actionRow = bounds.removeFromTop (34);

    auto place = [&actionRow] (juce::TextButton& button, int width)
    {
        button.setBounds (actionRow.removeFromLeft (width).reduced (2, 0));
    };

    place (generateButton, 150);
    place (regenerateButton, 120);
    place (evolveButton, 100);
    actionRow.removeFromLeft (12);
    place (undoButton, 78);
    place (redoButton, 78);
    actionRow.removeFromLeft (12);
    place (clearButton, 84);

    exportMidiButton.setBounds (actionRow.removeFromRight (128).reduced (2, 0));

    bounds.removeFromTop (8);

    //--------------------------------------------------------------------------
    sequencer.setBounds (bounds);
}
