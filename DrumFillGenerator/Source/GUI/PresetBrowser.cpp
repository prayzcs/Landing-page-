/*
  ==============================================================================

    PresetBrowser.cpp

  ==============================================================================
*/

#include "PresetBrowser.h"

namespace dfg::gui
{

namespace
{
    // Filter menu item ids.
    constexpr int kFilterAll        = 1;
    constexpr int kFilterFavourites = 2;
    constexpr int kFilterBpm        = 3;
    constexpr int kFilterEmpty      = 4;
    constexpr int kFilterTypeBase   = 10;   // + FillType index
    constexpr int kFilterVibeBase   = 30;   // + Vibe index
    constexpr int kFilterGenreBase  = 50;   // + Genre index
}

PresetBrowser::PresetBrowser (FillLibrary& libraryToUse)
    : library (libraryToUse)
{
    //--------------------------------------------------------------------------
    filterBox.addItem ("All Presets", kFilterAll);
    filterBox.addItem ("Quick Fill Favourites", kFilterFavourites);
    filterBox.addItem ("Matching Host BPM", kFilterBpm);
    filterBox.addItem ("Empty Slots", kFilterEmpty);

    filterBox.addSeparator();
    filterBox.addSectionHeading ("BY TYPE");

    for (int i = 0; i < kNumFillTypes; ++i)
        filterBox.addItem (templateSpec (i).name, kFilterTypeBase + i);

    filterBox.addSeparator();
    filterBox.addSectionHeading ("BY VIBE");

    for (int i = 0; i < static_cast<int> (Vibe::NumVibes); ++i)
        filterBox.addItem (vibeName (static_cast<Vibe> (i)), kFilterVibeBase + i);

    filterBox.addSeparator();
    filterBox.addSectionHeading ("BY GENRE");

    for (int i = 1; i < static_cast<int> (Genre::NumGenres); ++i)
        filterBox.addItem (genreName (static_cast<Genre> (i)), kFilterGenreBase + i);

    filterBox.setSelectedId (kFilterAll, juce::dontSendNotification);
    filterBox.onChange = [this] { rebuildFilter(); };
    addAndMakeVisible (filterBox);

    //--------------------------------------------------------------------------
    for (int i = 0; i < static_cast<int> (Vibe::NumVibes); ++i)
        vibeBox.addItem (vibeName (static_cast<Vibe> (i)), i + 1);

    vibeBox.setSelectedId (static_cast<int> (Vibe::Groove) + 1, juce::dontSendNotification);
    vibeBox.setTooltip ("Vibe category the next saved preset gets filed under");
    addAndMakeVisible (vibeBox);

    for (int i = 0; i < static_cast<int> (Genre::NumGenres); ++i)
        genreBox.addItem (genreName (static_cast<Genre> (i)), i + 1);

    genreBox.setSelectedId (1, juce::dontSendNotification);
    genreBox.setTooltip ("Genre tag for the next saved preset");
    addAndMakeVisible (genreBox);

    //--------------------------------------------------------------------------
    list.setRowHeight (26);
    list.setColour (juce::ListBox::backgroundColourId, col::panelDark);
    list.setMultipleSelectionEnabled (false);
    addAndMakeVisible (list);

    nameEditor.setTextToShowWhenEmpty ("Preset name (blank = auto)", col::textDim);
    nameEditor.setFont (font (12.0f));
    addAndMakeVisible (nameEditor);

    notesEditor.setMultiLine (true, true);
    notesEditor.setReturnKeyStartsNewLine (true);
    notesEditor.setTextToShowWhenEmpty ("Notes / tags", col::textDim);
    notesEditor.setFont (font (11.0f));
    addAndMakeVisible (notesEditor);

    //--------------------------------------------------------------------------
    auto styleButton = [this] (juce::TextButton& button, juce::Colour accent,
                               const juce::String& tooltip)
    {
        button.setColour (juce::TextButton::buttonColourId, accent);
        button.setTooltip (tooltip);
        addAndMakeVisible (button);
    };

    styleButton (loadButton,   col::cyan,   "Load the selected preset into the editor");
    styleButton (saveButton,   col::orange, "Save the current fill into the selected slot");
    styleButton (favButton,    col::orange, "Toggle Quick Fill favourite");
    styleButton (clearButton,  col::danger, "Empty the selected slot");
    styleButton (exportButton, col::cyan,   "Export the selected preset as a .dfgfill file");
    styleButton (importButton, col::cyan,   "Import a .dfgfill preset");
    styleButton (batchButton,  col::cyan,   "Export every stored preset as a MIDI file");

    loadButton.onClick = [this]
    {
        const int slot = selectedSlot();

        if (slot >= 0 && onLoadSlot != nullptr)
            onLoadSlot (slot);
    };

    saveButton.onClick = [this]
    {
        if (onSaveSlot == nullptr)
            return;

        const int slot = selectedSlot();
        const auto vibe = static_cast<Vibe> (juce::jmax (0, vibeBox.getSelectedId() - 1));
        const auto genre = static_cast<Genre> (juce::jmax (0, genreBox.getSelectedId() - 1));

        onSaveSlot (slot, nameEditor.getText(), vibe, genre);
        refresh();
    };

    favButton.onClick = [this]
    {
        const int slot = selectedSlot();

        if (slot >= 0 && library.isSlotUsed (slot) && onFavouriteChanged != nullptr)
        {
            onFavouriteChanged (slot, ! library.getSlot (slot).favourite);
            refresh();
        }
    };

    clearButton.onClick = [this]
    {
        const int slot = selectedSlot();

        if (slot >= 0 && onClearSlot != nullptr)
        {
            onClearSlot (slot);
            refresh();
        }
    };

    exportButton.onClick = [this]
    {
        const int slot = selectedSlot();

        if (slot >= 0 && onExportSlot != nullptr)
            onExportSlot (slot);
    };

    importButton.onClick = [this] { if (onImportPreset != nullptr) onImportPreset(); };
    batchButton.onClick  = [this] { if (onBatchExport != nullptr) onBatchExport(); };

    rebuildFilter();
}

PresetBrowser::~PresetBrowser() = default;

//==============================================================================
void PresetBrowser::setHostBpm (double bpm)
{
    if (std::abs (bpm - hostBpm) < 0.51)
        return;

    hostBpm = bpm;

    if (filterBox.getSelectedId() == kFilterBpm)
        rebuildFilter();
}

void PresetBrowser::setSuggestedName (const juce::String& name)
{
    if (! nameEditor.hasKeyboardFocus (false))
        nameEditor.setTextToShowWhenEmpty (name + "  (auto)", col::textDim);
}

void PresetBrowser::refresh()
{
    rebuildFilter();
}

int PresetBrowser::selectedSlot() const
{
    const int row = list.getSelectedRow();

    if (row < 0 || row >= static_cast<int> (visibleSlots.size()))
        return -1;

    return visibleSlots[static_cast<size_t> (row)];
}

void PresetBrowser::rebuildFilter()
{
    const int previous = selectedSlot();
    const int id = filterBox.getSelectedId();

    visibleSlots.clear();

    if (id == kFilterAll)
    {
        visibleSlots = library.allUsedSlots();
    }
    else if (id == kFilterFavourites)
    {
        visibleSlots = library.favouriteSlots();
    }
    else if (id == kFilterBpm)
    {
        visibleSlots = library.suggestionsForBpm (static_cast<float> (hostBpm), 24);
    }
    else if (id == kFilterEmpty)
    {
        for (int i = 0; i < FillLibrary::kNumSlots; ++i)
            if (! library.isSlotUsed (i))
                visibleSlots.push_back (i);
    }
    else if (id >= kFilterGenreBase)
    {
        visibleSlots = library.slotsOfGenre (static_cast<Genre> (id - kFilterGenreBase));
    }
    else if (id >= kFilterVibeBase)
    {
        visibleSlots = library.slotsOfVibe (static_cast<Vibe> (id - kFilterVibeBase));
    }
    else if (id >= kFilterTypeBase)
    {
        visibleSlots = library.slotsOfType (static_cast<FillType> (id - kFilterTypeBase));
    }

    list.updateContent();

    // Try to keep the previous selection visible after a filter change.
    for (size_t i = 0; i < visibleSlots.size(); ++i)
    {
        if (visibleSlots[i] == previous)
        {
            list.selectRow (static_cast<int> (i), true, true);
            break;
        }
    }

    list.repaint();
    repaint();
}

//==============================================================================
int PresetBrowser::getNumRows()
{
    return static_cast<int> (visibleSlots.size());
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int width, int height,
                                      bool selected)
{
    if (row < 0 || row >= static_cast<int> (visibleSlots.size()))
        return;

    const int slot = visibleSlots[static_cast<size_t> (row)];
    const auto& preset = library.getSlot (slot);
    auto bounds = juce::Rectangle<int> (0, 0, width, height);

    if (selected)
    {
        g.setColour (col::cyan.withAlpha (0.16f));
        g.fillRect (bounds);
        g.setColour (col::cyan.withAlpha (0.65f));
        g.drawRect (bounds, 1);
    }
    else if ((row % 2) == 1)
    {
        g.setColour (juce::Colours::white.withAlpha (0.02f));
        g.fillRect (bounds);
    }

    auto content = bounds.reduced (6, 2);

    // Slot number.
    g.setColour (col::textDim.withAlpha (0.8f));
    g.setFont (font (9.5f));
    g.drawText (juce::String (slot + 1).paddedLeft ('0', 3),
                content.removeFromLeft (24), juce::Justification::centredLeft);

    if (! preset.used)
    {
        g.setColour (col::textDim.withAlpha (0.5f));
        g.setFont (font (11.0f));
        g.drawText ("- empty -", content, juce::Justification::centredLeft);
        return;
    }

    // Template colour chip.
    const auto accent = templateColour (static_cast<int> (preset.settings.type));
    auto chip = content.removeFromLeft (5).reduced (0, 4);
    g.setColour (accent);
    g.fillRoundedRectangle (chip.toFloat(), 1.5f);

    content.removeFromLeft (6);

    if (preset.favourite)
    {
        g.setColour (col::orange);
        g.setFont (font (11.0f, true));
        g.drawText ("*", content.removeFromLeft (9), juce::Justification::centredLeft);
    }

    auto textArea = content;
    auto topLine = textArea.removeFromTop (textArea.getHeight() / 2);

    g.setColour (selected ? col::cyan : col::text);
    g.setFont (font (11.5f, selected));
    g.drawText (juce::String (preset.name), topLine, juce::Justification::centredLeft, true);

    g.setColour (col::textDim);
    g.setFont (font (9.5f));
    g.drawText (juce::String (vibeName (preset.vibe)) + " / " + genreName (preset.genre)
                    + " / " + juce::String (preset.settings.lengthSteps) + " steps / "
                    + juce::String (preset.bpmHint, 0) + " BPM"
                    + (preset.factory ? " / factory" : ""),
                textArea, juce::Justification::centredLeft, true);
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= static_cast<int> (visibleSlots.size()))
        return;

    const int slot = visibleSlots[static_cast<size_t> (row)];

    if (library.isSlotUsed (slot) && onLoadSlot != nullptr)
        onLoadSlot (slot);
}

void PresetBrowser::selectedRowsChanged (int)
{
    const int slot = selectedSlot();

    if (slot >= 0 && library.isSlotUsed (slot))
    {
        const auto& preset = library.getSlot (slot);
        nameEditor.setText (preset.name, juce::dontSendNotification);
        notesEditor.setText (preset.description, juce::dontSendNotification);
        vibeBox.setSelectedId (static_cast<int> (preset.vibe) + 1, juce::dontSendNotification);
        genreBox.setSelectedId (static_cast<int> (preset.genre) + 1, juce::dontSendNotification);
        favButton.setToggleState (preset.favourite, juce::dontSendNotification);
    }

    repaint();
}

//==============================================================================
void PresetBrowser::paint (juce::Graphics& g)
{
    drawNeonPanel (g, getLocalBounds().toFloat().reduced (1.0f), col::cyan, 4.0f, 0.3f);

    g.setColour (col::cyan);
    g.setFont (font (11.0f, true));
    g.drawText ("FILL LIBRARY", getLocalBounds().withHeight (20).reduced (10, 0),
                juce::Justification::centredLeft);

    g.setColour (col::textDim);
    g.setFont (font (9.5f));
    g.drawText (juce::String (library.numUsedSlots()) + " / "
                    + juce::String (FillLibrary::kNumSlots),
                getLocalBounds().withHeight (20).reduced (10, 0),
                juce::Justification::centredRight);
}

void PresetBrowser::resized()
{
    auto bounds = getLocalBounds().reduced (8, 6);
    bounds.removeFromTop (16);

    filterBox.setBounds (bounds.removeFromTop (24));
    bounds.removeFromTop (5);

    //--------------------------------------------------------------------------
    auto bottom = bounds.removeFromBottom (128);

    auto nameRow = bottom.removeFromTop (24);
    nameEditor.setBounds (nameRow);
    bottom.removeFromTop (4);

    auto categoryRow = bottom.removeFromTop (24);
    vibeBox.setBounds (categoryRow.removeFromLeft (categoryRow.getWidth() / 2).reduced (0, 0));
    categoryRow.removeFromLeft (4);
    genreBox.setBounds (categoryRow);
    bottom.removeFromTop (4);

    notesEditor.setBounds (bottom.removeFromTop (34));
    bottom.removeFromTop (4);

    auto buttonRow = bottom.removeFromTop (22);
    const int quarter = buttonRow.getWidth() / 4;
    loadButton.setBounds (buttonRow.removeFromLeft (quarter).reduced (1, 0));
    saveButton.setBounds (buttonRow.removeFromLeft (quarter).reduced (1, 0));
    favButton.setBounds (buttonRow.removeFromLeft (quarter).reduced (1, 0));
    clearButton.setBounds (buttonRow.reduced (1, 0));

    bottom.removeFromTop (4);

    auto ioRow = bottom.removeFromTop (22);
    const int third = ioRow.getWidth() / 3;
    exportButton.setBounds (ioRow.removeFromLeft (third).reduced (1, 0));
    importButton.setBounds (ioRow.removeFromLeft (third).reduced (1, 0));
    batchButton.setBounds (ioRow.reduced (1, 0));

    //--------------------------------------------------------------------------
    bounds.removeFromBottom (6);
    list.setBounds (bounds);
}

} // namespace dfg::gui
