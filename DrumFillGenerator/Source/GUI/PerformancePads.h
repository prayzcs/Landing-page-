/*
  ==============================================================================

    PerformancePads.h
    The Fill Deck: an 8x8 pad grid for live use.

      row 0      - the eight Quick Fill favourites
      rows 1..7  - randomisation pads. The column picks the template, the row
                   picks a complexity / intensity pairing, so the grid runs
                   from minimal on top to chaotic at the bottom.

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Core/FillLibrary.h"
#include "FillLookAndFeel.h"

#include <array>

namespace dfg::gui
{

class PerformancePads : public juce::Component,
                        private juce::Timer
{
public:
    static constexpr int kColumns = 8;
    static constexpr int kRows    = 8;

    explicit PerformancePads (FillLibrary& libraryToUse);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    /** Fired by a pad in the top row. */
    std::function<void (int quickIndex)> onQuickFill;

    /** Fired by a generator pad: template, complexity and intensity to use. */
    std::function<void (int templateIndex, float complexity, float intensity)> onGeneratePad;

    void refresh() { repaint(); }

private:
    void timerCallback() override;

    juce::Rectangle<float> padBounds (int column, int row) const;
    int padIndexAt (juce::Point<int>) const;

    static int   templateForColumn (int column);
    static float complexityForRow (int row);
    static float intensityForRow (int row);

    FillLibrary& library;
    std::array<float, kColumns * kRows> flash { };
    int hovered = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PerformancePads)
};

} // namespace dfg::gui
