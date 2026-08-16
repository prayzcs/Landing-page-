#include "PluginEditor.h"

namespace
{
    constexpr int knobW = 74, knobH = 86;
    constexpr int choiceW = 96, choiceH = 42;
    constexpr int gap = 8;
    constexpr int margin = 16;
    constexpr int contentWidth = 1000;
}

NovaWaveAudioProcessorEditor::Knob& NovaWaveAudioProcessorEditor::addKnob (juce::Component& parent, const juce::String& paramId, const juce::String& labelText)
{
    auto* k = knobs.add (new Knob());
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, knobW - 4, 16);
    k->nameLabel.setText (labelText, juce::dontSendNotification);
    k->nameLabel.setJustificationType (juce::Justification::centred);
    k->nameLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k->slider);
    parent.addAndMakeVisible (*k);
    return *k;
}

NovaWaveAudioProcessorEditor::Choice& NovaWaveAudioProcessorEditor::addChoice (juce::Component& parent, const juce::String& paramId, const juce::String& labelText)
{
    auto* c = choices.add (new Choice());
    c->nameLabel.setText (labelText, juce::dontSendNotification);
    c->nameLabel.setJustificationType (juce::Justification::centred);
    c->nameLabel.setFont (juce::Font (juce::FontOptions (11.0f)));

    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (paramId)))
        c->box.addItemList (choiceParam->choices, 1);

    c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, paramId, c->box);
    parent.addAndMakeVisible (*c);
    return *c;
}

NovaWaveAudioProcessorEditor::Toggle& NovaWaveAudioProcessorEditor::addToggle (juce::Component& parent, const juce::String& paramId, const juce::String& labelText)
{
    auto* t = toggles.add (new Toggle());
    t->button.setButtonText (labelText);
    t->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, paramId, t->button);
    parent.addAndMakeVisible (*t);
    return *t;
}

juce::GroupComponent& NovaWaveAudioProcessorEditor::addGroup (juce::Component& parent, const juce::String& name)
{
    auto* g = groups.add (new juce::GroupComponent ({}, name));
    parent.addAndMakeVisible (*g);
    return *g;
}

juce::Label& NovaWaveAudioProcessorEditor::addSectionCaption (juce::Component& parent, const juce::String& text)
{
    auto* l = captions.add (new juce::Label ({}, text));
    l->setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    l->setColour (juce::Label::textColourId, NovaLookAndFeel::accent);
    parent.addAndMakeVisible (*l);
    return *l;
}

NovaWaveAudioProcessorEditor::NovaWaveAudioProcessorEditor (NovaWaveAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      osc1Display (p.getWavetables(), p.apvts, Params::osc1Wave, Params::osc1Morph, juce::Colour (0xff33e0c9)),
      osc2Display (p.getWavetables(), p.apvts, Params::osc2Wave, Params::osc2Morph, juce::Colour (0xffe0a233))
{
    setLookAndFeel (&novaLookAndFeel);

    processor.scopeSource = &scope;

    titleLabel.setText ("NovaWave", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, NovaLookAndFeel::text);
    addAndMakeVisible (titleLabel);

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this]
    {
        auto name = presetBox.getText();
        if (name.isNotEmpty())
            processor.getPresetManager().loadPreset (name);
    };

    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (nextPresetButton);
    addAndMakeVisible (savePresetButton);
    prevPresetButton.onClick = [this] { processor.getPresetManager().loadPrevious(); refreshPresetBox(); };
    nextPresetButton.onClick = [this] { processor.getPresetManager().loadNext(); refreshPresetBox(); };
    savePresetButton.onClick = [this] { promptSavePreset(); };

    addAndMakeVisible (viewport);
    viewport.setViewedComponent (&content, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (content);

    // --- Output scope --------------------------------------------------
    addGroup (content, "OUTPUT");
    content.addAndMakeVisible (scope);

    // --- Oscillators -----------------------------------------------------
    addGroup (content, "OSCILLATORS");
    addChoice (content, Params::osc1Wave, "Osc 1 Wave");
    addKnob (content, Params::osc1Morph, "Morph");
    addKnob (content, Params::osc1Coarse, "Coarse");
    addKnob (content, Params::osc1Fine, "Fine");
    addKnob (content, Params::osc1Level, "Level");
    content.addAndMakeVisible (osc1Display);

    addChoice (content, Params::osc2Wave, "Osc 2 Wave");
    addKnob (content, Params::osc2Morph, "Morph");
    addKnob (content, Params::osc2Coarse, "Coarse");
    addKnob (content, Params::osc2Fine, "Fine");
    addKnob (content, Params::osc2Level, "Level");
    content.addAndMakeVisible (osc2Display);

    addKnob (content, Params::subLevel, "Sub Level");
    addChoice (content, Params::subOctave, "Sub Octave");

    // --- Filter ------------------------------------------------------------
    addGroup (content, "FILTER (24 dB/oct Moog Ladder)");
    addKnob (content, Params::filterCutoff, "Cutoff");
    addKnob (content, Params::filterResonance, "Resonance");
    addKnob (content, Params::filterEnvAmount, "Env Amt");
    addKnob (content, Params::filterKeytrack, "Keytrack");
    addKnob (content, Params::filterDrive, "Drive");

    // --- Envelopes -----------------------------------------------------------
    addGroup (content, "ENVELOPES");
    addSectionCaption (content, "AMP");
    addKnob (content, Params::ampAttack, "A");
    addKnob (content, Params::ampDecay, "D");
    addKnob (content, Params::ampSustain, "S");
    addKnob (content, Params::ampRelease, "R");
    addSectionCaption (content, "FILTER");
    addKnob (content, Params::filtAttack, "A");
    addKnob (content, Params::filtDecay, "D");
    addKnob (content, Params::filtSustain, "S");
    addKnob (content, Params::filtRelease, "R");

    // --- LFOs ------------------------------------------------------------
    addGroup (content, "LFOs");
    for (int i = 0; i < Params::numLFOs; ++i)
    {
        addSectionCaption (content, "LFO " + juce::String (i + 1));
        addChoice (content, Params::lfoWave (i), "Wave");
        addKnob (content, Params::lfoRate (i), "Rate");
        addToggle (content, Params::lfoSync (i), "Sync");
        addChoice (content, Params::lfoSyncDiv (i), "Division");
    }

    // --- Mod matrix ---------------------------------------------------------
    addGroup (content, "MOD MATRIX");
    for (int i = 0; i < Params::numModSlots; ++i)
    {
        addSectionCaption (content, "Slot " + juce::String (i + 1));
        addChoice (content, Params::modSource (i), "Source");
        addChoice (content, Params::modDest (i), "Destination");
        addKnob (content, Params::modAmount (i), "Amount");
    }

    // --- Master --------------------------------------------------------------
    addGroup (content, "MASTER");
    addKnob (content, Params::masterGain, "Gain");
    addKnob (content, Params::voiceGlide, "Glide");

    refreshPresetBox();

    setResizable (false, false);
    setSize (1040, 760);
}

NovaWaveAudioProcessorEditor::~NovaWaveAudioProcessorEditor()
{
    processor.scopeSource = nullptr;
    setLookAndFeel (nullptr);
}

void NovaWaveAudioProcessorEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    auto names = processor.getPresetManager().getAllPresetNames();
    presetBox.addItemList (names, 1);

    auto current = processor.getPresetManager().getCurrentPresetName();
    auto index = names.indexOf (current);
    if (index >= 0)
        presetBox.setSelectedItemIndex (index, juce::dontSendNotification);
}

void NovaWaveAudioProcessorEditor::promptSavePreset()
{
    auto* alert = new juce::AlertWindow ("Save Preset", "Enter a name for this preset:", juce::MessageBoxIconType::NoIcon);
    alert->addTextEditor ("name", processor.getPresetManager().getCurrentPresetName());
    alert->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    alert->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    alert->enterModalState (true, juce::ModalCallbackFunction::create ([this, alert] (int result)
    {
        if (result == 1)
        {
            auto name = alert->getTextEditorContents ("name");
            if (name.isNotEmpty())
            {
                processor.getPresetManager().savePreset (name);
                refreshPresetBox();
            }
        }
        delete alert;
    }));
}

void NovaWaveAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (NovaLookAndFeel::background);
}

void NovaWaveAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto topBar = area.removeFromTop (44).reduced (margin, 6);

    titleLabel.setBounds (topBar.removeFromLeft (160));
    savePresetButton.setBounds (topBar.removeFromRight (64));
    topBar.removeFromRight (gap);
    nextPresetButton.setBounds (topBar.removeFromRight (28));
    topBar.removeFromRight (gap);
    presetBox.setBounds (topBar.removeFromRight (200));
    topBar.removeFromRight (gap);
    prevPresetButton.setBounds (topBar.removeFromRight (28));

    viewport.setBounds (area);

    int y = margin;
    int gi = 0, ki = 0, ci = 0, ti = 0, capi = 0;

    auto placeRow = [&] (int x, int rowY, int count, int w, int h) { return juce::Rectangle<int> (x, rowY, w, h); };
    juce::ignoreUnused (placeRow);

    // OUTPUT
    {
        auto& group = *groups[gi++];
        int groupH = 26 + 90 + 12;
        group.setBounds (margin, y, contentWidth - 2 * margin, groupH);
        scope.setBounds (margin + 12, y + 26, contentWidth - 2 * margin - 24, 90);
        y += groupH + gap * 2;
    }

    // OSCILLATORS
    {
        auto& group = *groups[gi++];
        int groupTop = y;
        int rowY = y + 26;
        const int displayW = 220, displayH = knobH;

        auto layoutOscRow = [&] (int rowTop)
        {
            int x = margin + 12;
            choices[ci]->setBounds (x, rowTop, choiceW, choiceH); ++ci; x += choiceW + gap;
            for (int n = 0; n < 4; ++n) { knobs[ki]->setBounds (x, rowTop, knobW, knobH); ++ki; x += knobW + gap; }
            x += gap;
            return x;
        };

        int afterOsc1 = layoutOscRow (rowY);
        osc1Display.setBounds (afterOsc1, rowY, displayW, displayH);
        rowY += knobH + gap;

        int afterOsc2 = layoutOscRow (rowY);
        osc2Display.setBounds (afterOsc2, rowY, displayW, displayH);
        rowY += knobH + gap;

        int x = margin + 12;
        knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap;
        choices[ci]->setBounds (x, rowY, choiceW, choiceH); ++ci;
        rowY += knobH + 12;

        group.setBounds (margin, groupTop, contentWidth - 2 * margin, rowY - groupTop);
        y = rowY + gap * 2;
    }

    // FILTER
    {
        auto& group = *groups[gi++];
        int rowY = y + 26;
        int x = margin + 12;
        for (int n = 0; n < 5; ++n) { knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap; }
        int groupH = 26 + knobH + 12;
        group.setBounds (margin, y, contentWidth - 2 * margin, groupH);
        y += groupH + gap * 2;
    }

    // ENVELOPES
    {
        auto& group = *groups[gi++];
        int groupTop = y;
        int rowY = y + 26;

        captions[capi]->setBounds (margin + 12, rowY + 34, 50, 20); ++capi;
        int x = margin + 12 + 56;
        for (int n = 0; n < 4; ++n) { knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap; }
        rowY += knobH + gap;

        captions[capi]->setBounds (margin + 12, rowY + 34, 50, 20); ++capi;
        x = margin + 12 + 56;
        for (int n = 0; n < 4; ++n) { knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap; }
        rowY += knobH + 12;

        group.setBounds (margin, groupTop, contentWidth - 2 * margin, rowY - groupTop);
        y = rowY + gap * 2;
    }

    // LFOs
    {
        auto& group = *groups[gi++];
        int groupTop = y;
        int rowY = y + 26;

        for (int i = 0; i < Params::numLFOs; ++i)
        {
            captions[capi]->setBounds (margin + 12, rowY + 34, 60, 20); ++capi;
            int x = margin + 12 + 66;
            choices[ci]->setBounds (x, rowY, choiceW, choiceH); ++ci; x += choiceW + gap;
            knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap;
            toggles[ti]->setBounds (x, rowY + 30, 70, 24); ++ti; x += 70 + gap;
            choices[ci]->setBounds (x, rowY, 120, choiceH); ++ci;
            rowY += knobH + gap;
        }
        rowY += 4;

        group.setBounds (margin, groupTop, contentWidth - 2 * margin, rowY - groupTop);
        y = rowY + gap * 2;
    }

    // MOD MATRIX
    {
        auto& group = *groups[gi++];
        int groupTop = y;
        int rowY = y + 26;

        for (int i = 0; i < Params::numModSlots; ++i)
        {
            captions[capi]->setBounds (margin + 12, rowY + 34, 50, 20); ++capi;
            int x = margin + 12 + 56;
            choices[ci]->setBounds (x, rowY, 170, choiceH); ++ci; x += 170 + gap;
            choices[ci]->setBounds (x, rowY, 170, choiceH); ++ci; x += 170 + gap;
            knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki;
            rowY += knobH + gap;
        }
        rowY += 4;

        group.setBounds (margin, groupTop, contentWidth - 2 * margin, rowY - groupTop);
        y = rowY + gap * 2;
    }

    // MASTER
    {
        auto& group = *groups[gi++];
        int rowY = y + 26;
        int x = margin + 12;
        knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki; x += knobW + gap;
        knobs[ki]->setBounds (x, rowY, knobW, knobH); ++ki;
        int groupH = 26 + knobH + 12;
        group.setBounds (margin, y, contentWidth - 2 * margin, groupH);
        y += groupH + margin;
    }

    content.setSize (contentWidth, y);
}
