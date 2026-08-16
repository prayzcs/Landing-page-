#include "WavetableDisplay.h"

WavetableDisplay::WavetableDisplay (const Wavetables& tables, juce::AudioProcessorValueTreeState& state,
                                     juce::String waveParam, juce::String morphParam, juce::Colour colour)
    : apvts (state), waveParamId (std::move (waveParam)), morphParamId (std::move (morphParam)),
      drawColour (colour), previewOsc (tables)
{
    startTimerHz (30);
}

WavetableDisplay::~WavetableDisplay() { stopTimer(); }

void WavetableDisplay::timerCallback()
{
    const int waveIndex = (int) apvts.getRawParameterValue (waveParamId)->load();
    const float morph = apvts.getRawParameterValue (morphParamId)->load();

    if (waveIndex != lastWaveIndex || ! juce::approximatelyEqual (morph, lastMorph))
    {
        lastWaveIndex = waveIndex;
        lastMorph = morph;
        repaint();
    }
}

void WavetableDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1216));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    previewOsc.setWaveIndex (lastWaveIndex);
    previewOsc.setMorph (lastMorph);
    previewOsc.renderPreviewCycle (cycleSamples.data(), (int) cycleSamples.size());

    auto plotArea = bounds.reduced (8.0f);
    if (plotArea.isEmpty())
        return;

    // Centre line
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawHorizontalLine ((int) plotArea.getCentreY(), plotArea.getX(), plotArea.getRight());

    juce::Path wavePath;
    const int n = (int) cycleSamples.size();
    for (int i = 0; i < n; ++i)
    {
        const float px = plotArea.getX() + plotArea.getWidth() * ((float) i / (float) (n - 1));
        const float py = plotArea.getCentreY() - cycleSamples[(size_t) i] * plotArea.getHeight() * 0.45f;
        if (i == 0)
            wavePath.startNewSubPath (px, py);
        else
            wavePath.lineTo (px, py);
    }

    g.setColour (drawColour);
    g.strokePath (wavePath, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
