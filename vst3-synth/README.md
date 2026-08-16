# NovaWave

A VST3 wavetable synthesizer built with JUCE 8 (C++17). Standalone build is
also included for testing without a DAW.

## Features

- **2 wavetable oscillators** with continuous morphing (Sine → Triangle →
  Saw → Square) via band-limited, mip-mapped wavetables (11 harmonic-count
  levels per waveform) for alias-free playback across the full keyboard
  range.
- **Sub-oscillator** (sine, -1 or -2 octaves).
- **24 dB/octave Moog-style ladder filter** (Stilson/Smith topology) with
  resonance up to self-oscillation and a saturating drive stage.
- **16-voice polyphony.**
- **2 ADSR envelopes** (amp + filter).
- **3 LFOs** with waveform choice and host-tempo sync (including triplets
  and dotted divisions).
- **4-slot modulation matrix** (source → destination → bipolar amount).
- **GUI**: real-time wavetable display per oscillator, live output
  oscilloscope, a preset bar, and knobs/combo boxes for every parameter,
  styled with a minimal dark look-and-feel.
- **Presets**: full plugin state saved/loaded as XML; ships with a few
  factory presets (Init, Warm Pad, Acid Bass, Pluck Lead).

## Building

Requires CMake ≥ 3.22 and a C++17 compiler. JUCE 8.0.4 is fetched
automatically via `FetchContent` on first configure (needs network access).

```sh
cmake -B build
cmake --build build --config Release -j
```

Outputs land under `build/NovaWaveSynth_artefacts/Release/` (`VST3/` and
`Standalone/`).

### Linux dependencies

On Linux, JUCE's GUI modules require X11 development headers that aren't
installed by default on a minimal system:

```sh
sudo apt install libx11-dev libxext-dev libxrandr-dev libxinerama-dev \
                  libxcursor-dev libxcomposite-dev libfreetype-dev \
                  libfontconfig1-dev libasound2-dev libcurl4-openssl-dev
```

### Windows / macOS

No extra system packages are needed — CMake + Visual Studio (Windows) or
Xcode/clang (macOS) via `cmake --build` works out of the box. Copy or
symlink the built `.vst3` into your system's VST3 folder if
`COPY_PLUGIN_AFTER_BUILD` isn't enabled.

## Project layout

```
Source/
  Params.h/.cpp          Single source of truth for every parameter ID + layout
  PluginProcessor.h/.cpp AudioProcessor: voice management, DSP glue, state save/load
  PluginEditor.h/.cpp    GUI layout
  PresetManager.h/.cpp   XML preset save/load + factory presets
  DSP/
    Wavetables.h/.cpp        Band-limited mip-mapped wavetable generation
    WavetableOscillator.h    Morphing oscillator (reads Wavetables)
    MoogLadderFilter.h       24 dB/oct ladder filter
    LFO.h                    Free-run / tempo-synced LFO
    ModMatrix.h/.cpp         4-slot modulation matrix
    SynthVoice.h/.cpp        Per-voice signal chain (osc1+osc2+sub -> filter -> amp)
  GUI/
    NovaLookAndFeel.h/.cpp   Look and feel
    WavetableDisplay.h/.cpp  Per-oscillator waveform preview
    WaveformVisualizer.h     Output oscilloscope (wraps juce::AudioVisualiserComponent)
```

## Validation notes

This plugin was developed in a sandboxed CI-style container without
package-manager access and without Windows/macOS available to test a real
VST3 load in a DAW. What *was* verified in this environment:

- The full JUCE 8.0.4 source was fetched successfully.
- Every DSP source file (`Wavetables`, `WavetableOscillator`,
  `MoogLadderFilter`, `LFO`, `ModMatrix`, `SynthVoice`) was compiled
  standalone against the real JUCE headers (`juce_core`, `juce_audio_basics`,
  `juce_audio_formats`, `juce_dsp`) with zero errors/warnings.
- A numeric smoke test (see below) exercised the wavetable generator, the
  oscillator, the ladder filter under high resonance, and all five LFO
  waveforms, and confirmed finite output, correct unity-peak normalisation,
  correct mip-level ordering, and filter stability (no NaN/blow-up) even
  near self-oscillation.
- Every JUCE API call in `PluginProcessor`, `PluginEditor`, `PresetManager`,
  and the GUI classes was cross-checked by hand against the actual JUCE
  8.0.4 headers fetched into this environment (constructor signatures,
  member names, deprecation status), and two real issues found this way
  were fixed (`AudioProcessor::copyXmlToBinary`/`getXmlFromBinary` needed
  qualification; a few `juce::Font` calls used a deprecated constructor and
  were switched to `FontOptions`).

What was **not** possible here: building the actual VST3/Standalone CMake
target end-to-end. JUCE's GUI modules need X11 development headers
(`libxrandr-dev`, `libxinerama-dev`, `libxcursor-dev`, `libxfixes-dev`) that
this container's package manager could not reach (outbound access to the
Ubuntu package mirrors is blocked by the sandbox's egress policy, while
GitHub — used for the JUCE source fetch — is allowed). Before relying on
this in production, run a full `cmake --build` on a normal Windows, macOS,
or fully-provisioned Linux machine and load the resulting `.vst3` in a DAW.
