/*
  ==============================================================================

    StepSequencerComponent.cpp

  ==============================================================================
*/

#include "StepSequencerComponent.h"

namespace dfg::gui
{

namespace
{
    constexpr int kLockWidth = 13;
}

StepSequencerComponent::StepSequencerComponent()
{
    lockStates.fill (false);
    laneLevels.fill (0.0f);
    waveform.fill (0.0f);
    setTooltip ("Click a step to toggle it, drag it to another lane, "
                "mouse wheel over a step to change its velocity.");
}

//==============================================================================
void StepSequencerComponent::setPatterns (const FillPattern& input, const FillPattern& fill)
{
    inputPattern = input;
    fillPattern = fill;
    repaint();
}

void StepSequencerComponent::setLocks (const std::array<bool, kNumDrums>& locks)
{
    if (locks != lockStates)
    {
        lockStates = locks;
        repaint();
    }
}

void StepSequencerComponent::setPlayhead (float steps)
{
    if (std::abs (steps - playheadSteps) > 0.01f)
    {
        playheadSteps = steps;
        repaint (fillArea);
    }
}

void StepSequencerComponent::pushLevel (float level)
{
    waveform[static_cast<size_t> (waveformWritePos)] = juce::jlimit (0.0f, 1.0f, level);
    waveformWritePos = (waveformWritePos + 1) % static_cast<int> (waveform.size());
    repaint (waveArea);
}

void StepSequencerComponent::setLaneLevel (int drum, float level)
{
    if (drum >= 0 && drum < kNumDrums)
        laneLevels[static_cast<size_t> (drum)] = level;
}

//==============================================================================
float StepSequencerComponent::laneHeight (juce::Rectangle<int> area)
{
    return static_cast<float> (area.getHeight() - kTitleHeight - kRulerHeight)
         / static_cast<float> (kNumDrums);
}

juce::Rectangle<int> StepSequencerComponent::gridArea (bool isFill) const
{
    return isFill ? fillArea : inputArea;
}

juce::Rectangle<float> StepSequencerComponent::cellBounds (juce::Rectangle<int> area,
                                                           const FillPattern& pattern,
                                                           int drum, int step) const
{
    const int steps = juce::jmax (1, pattern.getNumSteps());
    const float x0 = static_cast<float> (area.getX() + kNameWidth);
    const float usable = static_cast<float> (area.getWidth() - kNameWidth);
    const float stepWidth = usable / static_cast<float> (steps);
    const float lane = laneHeight (area);
    const float y0 = static_cast<float> (area.getY() + kTitleHeight + kRulerHeight);

    return { x0 + stepWidth * static_cast<float> (step),
             y0 + lane * static_cast<float> (drum),
             stepWidth, lane };
}

StepSequencerComponent::Cell StepSequencerComponent::cellAt (juce::Point<int> position,
                                                             bool& isFillSide) const
{
    isFillSide = fillArea.contains (position);
    const auto area = isFillSide ? fillArea : inputArea;

    if (! area.contains (position))
        return {};

    const auto& pattern = isFillSide ? fillPattern : inputPattern;
    const int steps = juce::jmax (1, pattern.getNumSteps());
    const float usable = static_cast<float> (area.getWidth() - kNameWidth);
    const float stepWidth = usable / static_cast<float> (steps);
    const float lane = laneHeight (area);

    const float relX = static_cast<float> (position.x - area.getX() - kNameWidth);
    const float relY = static_cast<float> (position.y - area.getY() - kTitleHeight - kRulerHeight);

    if (relX < 0.0f || relY < 0.0f || stepWidth <= 0.0f || lane <= 0.0f)
        return {};

    const int step = static_cast<int> (relX / stepWidth);
    const int drum = static_cast<int> (relY / lane);

    if (step < 0 || step >= steps || drum < 0 || drum >= kNumDrums)
        return {};

    return { drum, step };
}

int StepSequencerComponent::lockAt (juce::Point<int> position) const
{
    if (! fillArea.contains (position))
        return -1;

    const int lockX = fillArea.getX() + kNameWidth - kLockWidth - 2;

    if (position.x < lockX || position.x > lockX + kLockWidth)
        return -1;

    const float lane = laneHeight (fillArea);
    const float relY = static_cast<float> (position.y - fillArea.getY() - kTitleHeight - kRulerHeight);

    if (relY < 0.0f || lane <= 0.0f)
        return -1;

    const int drum = static_cast<int> (relY / lane);
    return (drum >= 0 && drum < kNumDrums) ? drum : -1;
}

//==============================================================================
void StepSequencerComponent::resized()
{
    auto bounds = getLocalBounds();
    waveArea = bounds.removeFromBottom (kWaveHeight);

    const int gap = 10;
    const int half = (bounds.getWidth() - gap) / 2;

    inputArea = bounds.removeFromLeft (half);
    bounds.removeFromLeft (gap);
    fillArea = bounds;
}

//==============================================================================
void StepSequencerComponent::paint (juce::Graphics& g)
{
    paintGrid (g, inputArea, inputPattern, "BEFORE  /  INPUT PATTERN", col::orange, false);
    paintGrid (g, fillArea, fillPattern, "AFTER  /  GENERATED FILL", col::cyan, true);
    paintWaveform (g, waveArea);
}

void StepSequencerComponent::paintGrid (juce::Graphics& g, juce::Rectangle<int> area,
                                        const FillPattern& pattern, const juce::String& title,
                                        juce::Colour accent, bool isFill)
{
    if (area.isEmpty())
        return;

    drawNeonPanel (g, area.toFloat().reduced (1.0f), accent, 4.0f, isFill ? 0.55f : 0.25f);

    const int steps = juce::jmax (1, pattern.getNumSteps());
    const float lane = laneHeight (area);
    const float stepWidth = static_cast<float> (area.getWidth() - kNameWidth)
                          / static_cast<float> (steps);
    const float gridTop = static_cast<float> (area.getY() + kTitleHeight + kRulerHeight);
    const float gridBottom = gridTop + lane * static_cast<float> (kNumDrums);

    //--------------------------------------------------------------------------
    // Title
    g.setColour (accent);
    g.setFont (font (11.0f, true));
    g.drawText (title, area.withHeight (kTitleHeight).reduced (8, 0),
                juce::Justification::centredLeft);

    g.setColour (col::textDim);
    g.setFont (font (10.0f));
    g.drawText (pattern.isEmpty() ? juce::String ("empty")
                                  : juce::String (pattern.size()) + " hits / "
                                        + juce::String (steps) + " steps",
                area.withHeight (kTitleHeight).reduced (8, 0),
                juce::Justification::centredRight);

    //--------------------------------------------------------------------------
    // Step ruler
    for (int step = 0; step < steps; step += 4)
    {
        const float x = static_cast<float> (area.getX() + kNameWidth) + stepWidth * static_cast<float> (step);
        g.setColour (col::textDim.withAlpha (0.8f));
        g.setFont (font (9.0f));
        g.drawText (juce::String (step + 1),
                    juce::Rectangle<float> (x, static_cast<float> (area.getY() + kTitleHeight),
                                            stepWidth * 4.0f, static_cast<float> (kRulerHeight))
                        .toNearestInt(),
                    juce::Justification::centredLeft);
    }

    //--------------------------------------------------------------------------
    // Lanes
    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        const float y = gridTop + lane * static_cast<float> (drum);
        const auto colour = drumColour (drum);
        const float level = laneLevels[static_cast<size_t> (drum)];

        // Lane background, lit up while that drum is sounding.
        g.setColour (colour.withAlpha (0.05f + 0.18f * level));
        g.fillRect (juce::Rectangle<float> (static_cast<float> (area.getX() + kNameWidth), y,
                                            stepWidth * static_cast<float> (steps), lane - 1.0f));

        // Lane name + colour chip.
        auto nameArea = juce::Rectangle<float> (static_cast<float> (area.getX() + 4), y,
                                                static_cast<float> (kNameWidth - 6), lane);

        g.setColour (colour.withAlpha (0.85f));
        g.fillRoundedRectangle (nameArea.removeFromLeft (3.0f).reduced (0.0f, 2.0f), 1.5f);

        g.setColour (col::text.withAlpha (0.75f));
        g.setFont (font (juce::jmin (10.0f, lane * 0.62f)));
        g.drawText (drumInfo (drum).shortName, nameArea.withTrimmedLeft (4.0f).toNearestInt(),
                    juce::Justification::centredLeft);

        // Lock toggle, fill side only.
        if (isFill)
        {
            const bool locked = lockStates[static_cast<size_t> (drum)];
            auto lockBounds = juce::Rectangle<float> (static_cast<float> (area.getX() + kNameWidth - kLockWidth - 2),
                                                      y + (lane - 10.0f) * 0.5f, 10.0f, 10.0f);

            g.setColour (locked ? col::orange : col::inactive);
            g.drawRoundedRectangle (lockBounds, 2.0f, 1.0f);

            if (locked)
            {
                g.setColour (col::orange);
                g.fillRoundedRectangle (lockBounds.reduced (2.5f), 1.0f);
            }
        }
    }

    //--------------------------------------------------------------------------
    // Grid lines
    for (int step = 0; step <= steps; ++step)
    {
        const float x = static_cast<float> (area.getX() + kNameWidth) + stepWidth * static_cast<float> (step);
        const bool beat = (step % 4) == 0;
        const bool bar  = (step % 16) == 0;

        g.setColour (bar ? col::gridBeat.brighter (0.3f) : (beat ? col::gridBeat : col::grid));
        g.fillRect (x, gridTop, bar ? 1.4f : 1.0f, gridBottom - gridTop);
    }

    for (int drum = 0; drum <= kNumDrums; ++drum)
    {
        const float y = gridTop + lane * static_cast<float> (drum);
        g.setColour (col::grid.withAlpha (0.7f));
        g.fillRect (static_cast<float> (area.getX() + kNameWidth), y,
                    stepWidth * static_cast<float> (steps), 1.0f);
    }

    //--------------------------------------------------------------------------
    // Notes
    for (const auto& note : pattern.getNotes())
    {
        if (note.drum < 0 || note.drum >= kNumDrums || note.step < 0 || note.step >= steps)
            continue;

        auto cell = cellBounds (area, pattern, note.drum, note.step);
        const float velocityScale = static_cast<float> (note.velocity) / 127.0f;
        const auto colour = drumColour (note.drum);

        // Micro-timing is shown as a real horizontal shift inside the cell.
        cell.translate (note.offset * cell.getWidth(), 0.0f);
        auto bar = cell.reduced (cell.getWidth() * 0.16f, cell.getHeight() * 0.16f);

        // Velocity drives both height and brightness so ghosts read as ghosts.
        const float barHeight = bar.getHeight() * (0.32f + 0.68f * velocityScale);
        bar = bar.withHeight (barHeight).withY (bar.getBottom() - barHeight);

        if (note.velocity > 90)
        {
            g.setColour (colour.withAlpha (0.28f));
            g.fillRoundedRectangle (bar.expanded (1.6f), 2.5f);
        }

        g.setColour (colour.withAlpha (0.4f + 0.6f * velocityScale));
        g.fillRoundedRectangle (bar, 1.8f);

        if (note.accent)
        {
            g.setColour (juce::Colours::white.withAlpha (0.75f));
            g.drawRoundedRectangle (bar, 1.8f, 1.0f);
        }

        if (note.userEdited)
        {
            g.setColour (col::orange);
            g.fillRect (bar.getX(), bar.getY() - 2.0f, bar.getWidth(), 1.4f);
        }
    }

    // Ratchets: a cell holding more than one hit gets tick marks.
    for (int drum = 0; drum < kNumDrums; ++drum)
    {
        for (int step = 0; step < steps; ++step)
        {
            const int count = pattern.countAt (drum, step);

            if (count < 2)
                continue;

            const auto cell = cellBounds (area, pattern, drum, step);
            g.setColour (juce::Colours::white.withAlpha (0.55f));

            for (int i = 1; i < count; ++i)
            {
                const float x = cell.getX() + cell.getWidth() * static_cast<float> (i)
                                                / static_cast<float> (count);
                g.fillRect (x, cell.getY() + 1.0f, 1.0f, cell.getHeight() - 2.0f);
            }
        }
    }

    //--------------------------------------------------------------------------
    // Hover highlight and playhead (fill side only)
    if (isFill)
    {
        if (hoverCell.valid())
        {
            const auto cell = cellBounds (area, pattern, hoverCell.drum, hoverCell.step);
            g.setColour (col::cyan.withAlpha (0.28f));
            g.drawRoundedRectangle (cell.reduced (1.0f), 2.0f, 1.2f);
        }

        if (playheadSteps >= 0.0f && playheadSteps <= static_cast<float> (steps))
        {
            const float x = static_cast<float> (area.getX() + kNameWidth)
                          + stepWidth * playheadSteps;

            g.setColour (col::cyan.withAlpha (0.18f));
            g.fillRect (x - 3.0f, gridTop, 6.0f, gridBottom - gridTop);
            g.setColour (col::cyan);
            g.fillRect (x - 0.7f, gridTop, 1.4f, gridBottom - gridTop);
        }

        if (pattern.hasLanding)
        {
            const float x = static_cast<float> (area.getX() + kNameWidth)
                          + stepWidth * static_cast<float> (steps);
            g.setColour (drumColour (pattern.landing.drum));
            juce::Path arrow;
            arrow.addTriangle (x - 7.0f, gridTop + 2.0f, x - 1.0f, gridTop + 7.0f,
                               x - 7.0f, gridTop + 12.0f);
            g.fillPath (arrow);
        }
    }
}

//==============================================================================
void StepSequencerComponent::paintWaveform (juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    auto bounds = area.toFloat().reduced (1.0f);

    g.setColour (col::panelDark);
    g.fillRoundedRectangle (bounds, 3.0f);

    const int count = static_cast<int> (waveform.size());
    const float width = bounds.getWidth() / static_cast<float> (count);
    const float centre = bounds.getCentreY();

    juce::Path top, bottom;
    top.startNewSubPath (bounds.getX(), centre);
    bottom.startNewSubPath (bounds.getX(), centre);

    for (int i = 0; i < count; ++i)
    {
        const int index = (waveformWritePos + i) % count;
        const float value = waveform[static_cast<size_t> (index)];
        const float x = bounds.getX() + width * static_cast<float> (i);
        const float half = value * bounds.getHeight() * 0.46f;

        top.lineTo (x, centre - half);
        bottom.lineTo (x, centre + half);
    }

    g.setColour (col::cyan.withAlpha (0.75f));
    g.strokePath (top, juce::PathStrokeType (1.2f));
    g.strokePath (bottom, juce::PathStrokeType (1.2f));

    g.setColour (col::cyan.withAlpha (0.12f));
    g.fillRect (bounds.withSizeKeepingCentre (bounds.getWidth(), 1.0f));

    g.setColour (col::textDim);
    g.setFont (font (9.0f));
    g.drawText ("OUTPUT", bounds.reduced (6, 0).toNearestInt(), juce::Justification::centredRight);
}

//==============================================================================
void StepSequencerComponent::mouseMove (const juce::MouseEvent& event)
{
    bool isFillSide = false;
    const auto cell = cellAt (event.getPosition(), isFillSide);
    const Cell newHover = isFillSide ? cell : Cell {};

    if (! (newHover == hoverCell))
    {
        hoverCell = newHover;
        repaint (fillArea);
    }
}

void StepSequencerComponent::mouseExit (const juce::MouseEvent&)
{
    if (hoverCell.valid())
    {
        hoverCell = {};
        repaint (fillArea);
    }
}

void StepSequencerComponent::mouseDown (const juce::MouseEvent& event)
{
    // Lock toggles live in the lane header of the fill grid.
    const int lockDrum = lockAt (event.getPosition());

    if (lockDrum >= 0)
    {
        const bool newState = ! lockStates[static_cast<size_t> (lockDrum)];
        lockStates[static_cast<size_t> (lockDrum)] = newState;

        if (onLockChanged != nullptr)
            onLockChanged (lockDrum, newState);

        repaint();
        return;
    }

    bool isFillSide = false;
    const auto cell = cellAt (event.getPosition(), isFillSide);

    if (! isFillSide || ! cell.valid())
        return;

    dragSource = cell;
    dragging = true;
    dragMoved = false;
    paintMode = ! fillPattern.hasNoteAt (cell.drum, cell.step);

    if (paintMode && onToggleStep != nullptr)
        onToggleStep (cell.drum, cell.step);
}

void StepSequencerComponent::mouseDrag (const juce::MouseEvent& event)
{
    if (! dragging)
        return;

    bool isFillSide = false;
    const auto cell = cellAt (event.getPosition(), isFillSide);

    if (! isFillSide || ! cell.valid() || cell == dragSource)
        return;

    dragMoved = true;

    if (paintMode)
    {
        // Paint mode: dragging across empty cells fills them in.
        if (! fillPattern.hasNoteAt (cell.drum, cell.step) && onToggleStep != nullptr)
        {
            onToggleStep (cell.drum, cell.step);
            dragSource = cell;
        }
    }
    else if (onMoveStep != nullptr)
    {
        onMoveStep (dragSource.drum, dragSource.step, cell.drum, cell.step);
        dragSource = cell;
    }
}

void StepSequencerComponent::mouseUp (const juce::MouseEvent&)
{
    // A click on an existing note without dragging removes it.
    if (dragging && ! dragMoved && ! paintMode && dragSource.valid() && onToggleStep != nullptr)
        onToggleStep (dragSource.drum, dragSource.step);

    dragging = false;
    dragMoved = false;
    paintMode = false;
    dragSource = {};
}

void StepSequencerComponent::mouseWheelMove (const juce::MouseEvent& event,
                                             const juce::MouseWheelDetails& wheel)
{
    bool isFillSide = false;
    const auto cell = cellAt (event.getPosition(), isFillSide);

    if (! isFillSide || ! cell.valid() || onVelocityChange == nullptr)
        return;

    if (! fillPattern.hasNoteAt (cell.drum, cell.step))
        return;

    const int delta = wheel.deltaY > 0.0f ? 6 : -6;
    onVelocityChange (cell.drum, cell.step, delta);
}

} // namespace dfg::gui
