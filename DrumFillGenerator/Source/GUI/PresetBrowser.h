/*
  ==============================================================================

    PresetBrowser.h
    The right hand column: 256 preset slots, filtered by type / vibe / genre /
    favourites / BPM, with save, load, rename, favourite and import-export.

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Core/FillLibrary.h"
#include "FillLookAndFeel.h"

namespace dfg::gui
{

class PresetBrowser : public juce::Component,
                      private juce::ListBoxModel
{
public:
    explicit PresetBrowser (FillLibrary& libraryToUse);
    ~PresetBrowser() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Rebuilds the filtered slot list from the library. */
    void refresh();

    void setHostBpm (double bpm);

    /** Names the preset that the Save button will write. */
    void setSuggestedName (const juce::String& name);

    std::function<void (int slot)> onLoadSlot;
    std::function<void (int slot, juce::String name, Vibe, Genre)> onSaveSlot;
    std::function<void (int slot)> onExportSlot;
    std::function<void (int slot, bool favourite)> onFavouriteChanged;
    std::function<void()> onImportPreset;
    std::function<void()> onBatchExport;
    std::function<void (int slot)> onClearSlot;

private:
    //-- ListBoxModel ----------------------------------------------------------
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int lastRowSelected) override;

    void rebuildFilter();
    int  selectedSlot() const;

    FillLibrary& library;

    juce::ComboBox filterBox;
    juce::ComboBox vibeBox, genreBox;
    juce::ListBox  list { "presets", this };
    juce::TextEditor nameEditor;
    juce::TextEditor notesEditor;

    juce::TextButton loadButton   { "LOAD" };
    juce::TextButton saveButton   { "SAVE" };
    juce::TextButton favButton    { "FAV" };
    juce::TextButton clearButton  { "CLEAR" };
    juce::TextButton exportButton { "EXPORT" };
    juce::TextButton importButton { "IMPORT" };
    juce::TextButton batchButton  { "BATCH MIDI" };

    std::vector<int> visibleSlots;
    double hostBpm = 128.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
};

} // namespace dfg::gui
