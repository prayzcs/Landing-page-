/*
  ==============================================================================

    TransportBar.h
    The header strip: branding, host tempo / sync state, the preview transport
    and an output level meter.

  ==============================================================================
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "FillLookAndFeel.h"

namespace dfg::gui
{

class TransportBar : public juce::Component
{
public:
    TransportBar();

    void paint (juce::Graphics&) override;
    void resized() override;

    void setHostState (double bpm, bool playing);
    void setPreviewing (bool previewing);
    void setLevel (float level);
    void setStatusText (const juce::String& text);

    std::function<void()> onPreviewToggled;

private:
    juce::TextButton previewButton { "PREVIEW" };

    double hostBpm = 128.0;
    bool   hostPlaying = false;
    bool   previewing = false;
    float  level = 0.0f;
    float  meterPeak = 0.0f;
    juce::String status;

    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransportBar)
};

} // namespace dfg::gui
