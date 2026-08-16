/*
  ==============================================================================

    PerformancePads.cpp

  ==============================================================================
*/

#include "PerformancePads.h"

namespace dfg::gui
{

PerformancePads::PerformancePads (FillLibrary& libraryToUse)
    : library (libraryToUse)
{
    flash.fill (0.0f);
    startTimerHz (30);
}

//==============================================================================
int PerformancePads::templateForColumn (int column)
{
    // Eight columns over ten templates: the two extra archetypes are folded in
    // on the columns that would otherwise repeat a similar idea.
    static const int mapping[kColumns] = {
        static_cast<int> (FillType::SnareRoll),
        static_cast<int> (FillType::TomFill),
        static_cast<int> (FillType::HiHatChop),
        static_cast<int> (FillType::KickRoll),
        static_cast<int> (FillType::CymbalCrash),
        static_cast<int> (FillType::TripletFill),
        static_cast<int> (FillType::ShuffleFill),
        static_cast<int> (FillType::FreestyleRandom)
    };

    return mapping[juce::jlimit (0, kColumns - 1, column)];
}

float PerformancePads::complexityForRow (int row)
{
    // Rows 1..7 walk from sparse to chaotic.
    return juce::jlimit (1.0f, 10.0f, 1.5f + static_cast<float> (row - 1) * 1.35f);
}

float PerformancePads::intensityForRow (int row)
{
    return juce::jlimit (1.0f, 10.0f, 2.5f + static_cast<float> (row - 1) * 1.15f);
}

//==============================================================================
juce::Rectangle<float> PerformancePads::padBounds (int column, int row) const
{
    auto bounds = getLocalBounds().reduced (8, 6).toFloat();
    bounds.removeFromTop (14.0f); // header

    const float w = bounds.getWidth() / static_cast<float> (kColumns);
    const float h = bounds.getHeight() / static_cast<float> (kRows);

    return juce::Rectangle<float> (bounds.getX() + w * static_cast<float> (column),
                                   bounds.getY() + h * static_cast<float> (row),
                                   w, h).reduced (2.0f);
}

int PerformancePads::padIndexAt (juce::Point<int> position) const
{
    for (int row = 0; row < kRows; ++row)
        for (int column = 0; column < kColumns; ++column)
            if (padBounds (column, row).contains (position.toFloat()))
                return row * kColumns + column;

    return -1;
}

//==============================================================================
void PerformancePads::paint (juce::Graphics& g)
{
    drawNeonPanel (g, getLocalBounds().toFloat().reduced (1.0f), col::orange, 4.0f, 0.3f);

    g.setColour (col::orange);
    g.setFont (font (11.0f, true));
    g.drawText ("FILL DECK", getLocalBounds().withHeight (18).reduced (10, 0),
                juce::Justification::centredLeft);

    g.setColour (col::textDim);
    g.setFont (font (9.5f));
    g.drawText ("row 1: quick fills   -   below: template x intensity",
                getLocalBounds().withHeight (18).reduced (10, 0),
                juce::Justification::centredRight);

    for (int row = 0; row < kRows; ++row)
    {
        for (int column = 0; column < kColumns; ++column)
        {
            const int index = row * kColumns + column;
            const auto bounds = padBounds (column, row);
            const float glow = flash[static_cast<size_t> (index)];
            const bool isHovered = hovered == index;

            juce::Colour accent;
            juce::String topText, bottomText;
            bool available = true;

            if (row == 0)
            {
                const int slot = library.getQuickFillSlot (column);
                available = slot >= 0 && library.isSlotUsed (slot);

                if (available)
                {
                    const auto& preset = library.getSlot (slot);
                    accent = templateColour (static_cast<int> (preset.settings.type));
                    topText = juce::String ("Q") + juce::String (column + 1);
                    bottomText = juce::String (preset.name);
                }
                else
                {
                    accent = col::inactive;
                    topText = juce::String ("Q") + juce::String (column + 1);
                    bottomText = "empty";
                }
            }
            else
            {
                const int type = templateForColumn (column);
                accent = templateColour (type);
                topText = templateSpec (type).shortName;
                bottomText = "C" + juce::String (juce::roundToInt (complexityForRow (row)))
                           + " I" + juce::String (juce::roundToInt (intensityForRow (row)));
            }

            // Intensity of the pad's tint follows its row, so the grid reads as
            // a gradient from calm at the top to full-on at the bottom.
            const float weight = row == 0 ? 0.9f : (0.25f + 0.5f * static_cast<float> (row) / 7.0f);

            g.setColour (col::panelDark);
            g.fillRoundedRectangle (bounds, 3.0f);

            g.setColour (accent.withAlpha ((available ? 0.1f : 0.04f) * weight + 0.35f * glow));
            g.fillRoundedRectangle (bounds, 3.0f);

            if (glow > 0.01f)
            {
                g.setColour (accent.withAlpha (0.5f * glow));
                g.drawRoundedRectangle (bounds.expanded (2.0f * glow), 4.0f, 1.5f);
            }

            g.setColour (accent.withAlpha (isHovered ? 0.95f : (available ? 0.5f : 0.2f)));
            g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

            auto textArea = bounds.reduced (4.0f, 3.0f);

            g.setColour (available ? accent : col::textDim.withAlpha (0.5f));
            g.setFont (font (juce::jmin (10.0f, textArea.getHeight() * 0.42f), true));
            g.drawText (topText, textArea.removeFromTop (textArea.getHeight() * 0.52f).toNearestInt(),
                        juce::Justification::centredLeft, false);

            g.setColour (col::textDim);
            g.setFont (font (juce::jmin (9.0f, textArea.getHeight() * 0.8f)));
            g.drawText (bottomText, textArea.toNearestInt(), juce::Justification::centredLeft, true);
        }
    }
}

//==============================================================================
void PerformancePads::mouseDown (const juce::MouseEvent& event)
{
    const int index = padIndexAt (event.getPosition());

    if (index < 0)
        return;

    flash[static_cast<size_t> (index)] = 1.0f;

    const int row = index / kColumns;
    const int column = index % kColumns;

    if (row == 0)
    {
        if (onQuickFill != nullptr)
            onQuickFill (column);
    }
    else if (onGeneratePad != nullptr)
    {
        onGeneratePad (templateForColumn (column), complexityForRow (row), intensityForRow (row));
    }

    repaint();
}

void PerformancePads::mouseMove (const juce::MouseEvent& event)
{
    const int index = padIndexAt (event.getPosition());

    if (index != hovered)
    {
        hovered = index;
        repaint();
    }
}

void PerformancePads::mouseExit (const juce::MouseEvent&)
{
    if (hovered >= 0)
    {
        hovered = -1;
        repaint();
    }
}

void PerformancePads::timerCallback()
{
    bool needsRepaint = false;

    for (auto& f : flash)
    {
        if (f > 0.001f)
        {
            f *= 0.85f;
            needsRepaint = true;
        }
        else if (f != 0.0f)
        {
            f = 0.0f;
            needsRepaint = true;
        }
    }

    if (needsRepaint)
        repaint();
}

} // namespace dfg::gui
