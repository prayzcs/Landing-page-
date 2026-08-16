/*
  ==============================================================================

    TransportBar.cpp

  ==============================================================================
*/

#include "TransportBar.h"

namespace dfg::gui
{

TransportBar::TransportBar()
{
    previewButton.setClickingTogglesState (true);
    previewButton.setColour (juce::TextButton::buttonColourId, col::cyan);
    previewButton.setTooltip ("Play the current fill through the built-in drum synth");
    previewButton.onClick = [this] { if (onPreviewToggled != nullptr) onPreviewToggled(); };
    addAndMakeVisible (previewButton);
}

void TransportBar::setHostState (double bpm, bool playing)
{
    if (std::abs (bpm - hostBpm) > 0.05 || playing != hostPlaying)
    {
        hostBpm = bpm;
        hostPlaying = playing;
        repaint();
    }
}

void TransportBar::setPreviewing (bool shouldBePreviewing)
{
    if (previewing != shouldBePreviewing)
    {
        previewing = shouldBePreviewing;
        previewButton.setToggleState (previewing, juce::dontSendNotification);
        repaint();
    }
}

void TransportBar::setLevel (float newLevel)
{
    level = juce::jlimit (0.0f, 1.0f, newLevel);
    meterPeak = juce::jmax (level, meterPeak * 0.94f);
    repaint (meterArea);
}

void TransportBar::setStatusText (const juce::String& text)
{
    if (status != text)
    {
        status = text;
        repaint();
    }
}

//==============================================================================
void TransportBar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour (col::panelDark);
    g.fillRoundedRectangle (bounds, 4.0f);

    // Title: "DRUM" in cyan, "FILL GENERATOR" in orange - the house style.
    auto textArea = bounds.reduced (14.0f, 0.0f);

    g.setFont (font (19.0f, true));

    g.setColour (col::cyan);
    g.drawText ("DRUM", textArea.removeFromLeft (62.0f).toNearestInt(),
                juce::Justification::centredLeft);

    g.setColour (col::orange);
    g.drawText ("FILL GENERATOR", textArea.toNearestInt(), juce::Justification::centredLeft);

    //--------------------------------------------------------------------------
    // Host state read-out.
    auto infoArea = bounds.withTrimmedRight (meterArea.getWidth() + 130.0f)
                          .withTrimmedLeft (240.0f);

    g.setColour (hostPlaying ? col::cyan : col::textDim);
    g.setFont (font (11.0f, true));
    g.drawText (juce::String (hostBpm, 1) + " BPM   "
                    + (hostPlaying ? "HOST PLAYING" : "HOST STOPPED"),
                infoArea.toNearestInt(), juce::Justification::centredLeft);

    if (status.isNotEmpty())
    {
        g.setColour (col::textDim);
        g.setFont (font (10.5f));
        g.drawText (status, infoArea.withTrimmedLeft (180.0f).toNearestInt(),
                    juce::Justification::centredLeft, true);
    }

    //--------------------------------------------------------------------------
    // Level meter.
    auto meter = meterArea.toFloat().reduced (0.0f, 14.0f);

    g.setColour (col::panel);
    g.fillRoundedRectangle (meter, 2.0f);

    if (level > 0.001f)
    {
        auto filled = meter.withWidth (meter.getWidth() * level);
        g.setColour (level > 0.9f ? col::danger : col::cyan);
        g.fillRoundedRectangle (filled, 2.0f);
    }

    if (meterPeak > 0.01f)
    {
        const float x = meter.getX() + meter.getWidth() * meterPeak;
        g.setColour (col::orange);
        g.fillRect (x - 1.0f, meter.getY(), 1.5f, meter.getHeight());
    }

    g.setColour (col::grid);
    g.drawRoundedRectangle (meter, 2.0f, 1.0f);
}

void TransportBar::resized()
{
    auto bounds = getLocalBounds().reduced (10, 0);

    previewButton.setBounds (bounds.removeFromRight (96).reduced (0, 12));
    bounds.removeFromRight (8);
    meterArea = bounds.removeFromRight (120);
}

} // namespace dfg::gui
