/*
  ==============================================================================

    StepSequencerComponent.h
    Side by side "Before / After": the analysed input pattern on the left, the
    generated fill on the right. The fill side is editable - click to toggle,
    drag to move a hit, wheel to change velocity - and shows the playhead plus
    a scrolling output waveform while a fill plays.

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Core/FillPattern.h"
#include "FillLookAndFeel.h"

#include <array>
#include <functional>

namespace dfg::gui
{

class StepSequencerComponent : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    StepSequencerComponent();

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    //==========================================================================
    void setPatterns (const FillPattern& input, const FillPattern& fill);
    void setLocks (const std::array<bool, kNumDrums>& locks);

    /** Playhead position in steps, or a negative value when idle. */
    void setPlayhead (float steps);

    /** Feeds the scrolling waveform strip (call from the editor's timer). */
    void pushLevel (float level);

    /** Per-lane level, used for the lane glow. */
    void setLaneLevel (int drum, float level);

    //==========================================================================
    std::function<void (int drum, int step)> onToggleStep;
    std::function<void (int fromDrum, int fromStep, int toDrum, int toStep)> onMoveStep;
    std::function<void (int drum, int step, int delta)> onVelocityChange;
    std::function<void (int drum, bool locked)> onLockChanged;

private:
    struct Cell
    {
        int drum = -1;
        int step = -1;
        bool valid() const noexcept { return drum >= 0 && step >= 0; }
        bool operator== (const Cell& o) const noexcept { return drum == o.drum && step == o.step; }
    };

    void paintGrid (juce::Graphics&, juce::Rectangle<int> area, const FillPattern&,
                    const juce::String& title, juce::Colour accent, bool isFill);
    void paintWaveform (juce::Graphics&, juce::Rectangle<int> area);

    juce::Rectangle<int> gridArea (bool isFill) const;
    juce::Rectangle<float> cellBounds (juce::Rectangle<int> area, const FillPattern&,
                                       int drum, int step) const;
    Cell cellAt (juce::Point<int> position, bool& isFillSide) const;
    int  lockAt (juce::Point<int> position) const;

    static float laneHeight (juce::Rectangle<int> area);

    FillPattern inputPattern { 16 };
    FillPattern fillPattern { 32 };
    std::array<bool, kNumDrums> lockStates { };
    std::array<float, kNumDrums> laneLevels { };

    float playheadSteps = -1.0f;
    std::array<float, 192> waveform { };
    int waveformWritePos = 0;

    Cell hoverCell;
    Cell dragSource;
    bool dragging = false;
    bool dragMoved = false;
    bool paintMode = false;

    juce::Rectangle<int> inputArea, fillArea, waveArea;

    static constexpr int kTitleHeight = 17;
    static constexpr int kRulerHeight = 15;
    static constexpr int kNameWidth   = 58;
    static constexpr int kWaveHeight  = 26;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StepSequencerComponent)
};

} // namespace dfg::gui
