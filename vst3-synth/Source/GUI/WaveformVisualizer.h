#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "NovaLookAndFeel.h"

// A thin, styled wrapper around JUCE's built-in oscilloscope component.
// The audio processor calls pushBuffer() with the final output block each
// processBlock() call so this repaints in real time.
class WaveformVisualizer : public juce::AudioVisualiserComponent
{
public:
    WaveformVisualizer() : juce::AudioVisualiserComponent (1)
    {
        setBufferSize (512);
        setSamplesPerBlock (16);
        setColours (juce::Colour (0xff0e1216), NovaLookAndFeel::accent);
        setRepaintRate (30);
    }
};
