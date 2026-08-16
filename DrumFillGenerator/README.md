# Drum Fill Generator

A VST3 / AU plugin that generates drum fills from ten musical templates, built with JUCE and C++17.
Same design language as the Loop Generator: dark grey `#1a1a1a` with neon cyan `#00FFFF` and orange `#FF6600`.

The plugin listens to the pattern you feed it, learns its groove, and writes a fill that lands in the same
pocket — then hands the result back as MIDI, as audio through its own drum synth, or as a `.mid` file.

---

## Highlights

| | |
|---|---|
| **10 fill templates** | Snare Roll, Tom Fill, HiHat Chop, Kick Roll, Cymbal Crash, Swing, Triplet, Polyrhythmic, Shuffle, Freestyle Random |
| **Two headline controls** | Complexity 1–10 (sub-division and layering) and Intensity 1–10 (velocity floor and how far the top opens up) |
| **Deterministic** | A seed plus the settings always reproduce exactly the same fill, bit-for-bit, on every platform |
| **Groove aware** | Incoming MIDI is analysed for swing, accents, density and backbeat; generated fills inherit all four |
| **256 preset slots** | Filed by template type, by vibe (Minimal / Groove / Peak / Breakdown / Intro) and by genre, with 8 Quick Fill favourites |
| **Live editing** | Click, drag and wheel over the 32-step grid; hand-edited notes survive Evolve and regeneration |
| **Fully automatable** | Every control is a real parameter, so a fill can be swept from the DAW timeline |

---

## Building

Requires **CMake 3.22+** and a C++17 compiler. JUCE is downloaded automatically on first configure.

```bash
cmake -S DrumFillGenerator -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Artefacts land in `build/DrumFillGenerator_artefacts/Release/`:

| Platform | Output |
|---|---|
| Windows | `VST3/Drum Fill Generator.vst3` |
| macOS | `VST3/Drum Fill Generator.vst3` and `AU/Drum Fill Generator.component` (universal x86_64 + arm64) |
| Both | `Standalone/` application, unless `-DDFG_BUILD_STANDALONE=OFF` |

### Useful options

| Option | Default | Meaning |
|---|---|---|
| `DFG_JUCE_PATH` | *(empty)* | Point at a local JUCE checkout instead of downloading one |
| `DFG_JUCE_TAG` | `8.0.4` | JUCE tag to fetch when downloading |
| `DFG_BUILD_PLUGIN` | `ON` | Build the VST3/AU targets |
| `DFG_BUILD_TESTS` | `ON` | Build the headless engine test runner |
| `DFG_BUILD_STANDALONE` | `ON` | Also build the standalone app |

### Engine only (no JUCE needed)

The generator, the preset library and the drum synth have no JUCE dependency, so they build and test
anywhere with just a compiler:

```bash
cmake -S DrumFillGenerator -B build-core -DDFG_BUILD_PLUGIN=OFF
cmake --build build-core
cd build-core && ctest --output-on-failure
```

> **Linux note:** the plugin targets additionally need the usual JUCE system packages
> (`libasound2-dev libx11-dev libxext-dev libxinerama-dev libxrandr-dev libxcursor-dev`
> `libfreetype6-dev libfontconfig1-dev libgl1-mesa-dev`). The engine-only build above needs none of them.

---

## How a fill is generated

Generation is a pipeline. Each stage takes its randomness from a seed derived from `settings.seed`, so
changing the humanisation does not reshuffle the underlying rhythmic idea.

```
 1. skeleton      template-specific - this is where the musical idea lives
 2. morph         optional deterministic crossfade with a second template
 3. groove        borrow swing and accent positions from the analysed input
 4. dynamics      intensity shaping + velocity curve (S-curve or compressed)
 5. humanisation  velocity randomness, micro-timing jitter, per-channel swing
 6. transition    seamless / build-up / breakdown + the landing hit
 7. locks         locked lanes are restored from the previous fill
```

**Why it sounds musical rather than random.** A template is not a fixed pattern but a bundle of biases —
channel weights, density, build strength, ratchet propensity, triplet feel, phrase grouping, syncopation
and ghost-note amount. Each template then has its own skeleton routine on top: the tom fill walks a
melodic descent in phrase groups with a snare answer, the snare roll tightens its sub-division as it
approaches the landing, the polyrhythmic template runs a 3-step cycle against a 5-step cycle that only
resolve together on the final hit. Freestyle builds one motif cell and repeats it with growing variation,
so even the "random" template states an idea instead of spraying notes.

**Determinism.** `Rng` is a hand-written xorshift64\* with explicit value mapping. `std::random`'s
distributions are implementation-defined, so the same seed would drift between Windows and macOS —
this one does not.

---

## Controls

### Templates
Ten colour-coded buttons across the top; the selected template's description sits underneath.

### Parameters page
| Control | Range | Effect |
|---|---|---|
| Complexity | 1–10 | Grid sub-division (quarters → 8ths → 16ths → ratchets), layer count, ghost density |
| Intensity | 1–10 | Velocity floor and ceiling, crescendo depth, cymbal and open-hat probability |
| Fill Length | 8 / 16 / 32 steps | Length of the fill in 16th steps |
| Vel Random | 0–100 % | Human velocity error, scaled so accents stay accents |
| Swing | 0–100 % | Off-beat delay; 100 % is a full 1/3-step shuffle |
| Jitter | 0–100 % | Micro-timing drift; cymbals drift more, kicks stay tight |
| Vel Curve | 0–100 % | Below 50 % compresses dynamics, above 50 % applies an S-curve |
| Transition | None / Seamless / Build-Up Intro / Breakdown | How the fill hands over to the next pattern |
| Crossfade | 0–4 steps | Size of the window cleared before the landing in Seamless mode |
| Auto Fill | Manual / every 2, 4, 8, 16 bars | Fires the fill automatically so it *ends* on the bar line |
| Fill Morphing | on/off + target + 0–100 % | Deterministic crossfade between two templates |
| Drum Focus | per channel | Multi-select: which of the ten channels may play |
| Follow Input Groove | on/off | Inherit swing, accents and timing feel from incoming MIDI |
| Match Input Length | on/off | Fill length follows the analysed pattern |

### Actions
`GENERATE FILL` · `REGENERATE` · `EVOLVE` · `UNDO` / `REDO` (20 deep) · `CLEAR` · `EXPORT MIDI`

Moving any slider re-renders the current fill with the *same* seed, so the controls feel live without
throwing away the idea you were listening to. Only Generate/Regenerate roll a new seed.

### Sequencer (before / after)
Left is the analysed input pattern, right is the generated fill.

* **Click** an empty cell to add a hit, click a hit to remove it
* **Drag** a hit to another lane or step; **drag across empty cells** to paint a run
* **Mouse wheel** over a hit changes its velocity
* **Lock icon** in each lane header freezes that channel through regeneration
* Note bars show velocity as height and brightness, micro-timing as a real horizontal shift, ratchets as
  tick marks, and hand-edited notes with an orange cap
* The playhead sweeps during playback, and the strip underneath scrolls the live output waveform

### Fill Deck (8×8)
Row 1 triggers the eight Quick Fill favourites. Rows 2–8 are generator pads: the column picks the
template, the row picks a complexity/intensity pairing, running from minimal at the top to chaotic at the
bottom. Every pad generates a fresh fill and previews it immediately.

### Analyze
Explains the current fill in plain language: hit count and density, where the energy sits, how many
accents and ghost notes carry the dynamics, and how the fill relates to the detected input groove.

---

## Pattern context

Send the plugin MIDI — from a DAW clip, the Loop Generator, or a keyboard — and it captures a rolling
one-bar picture of the incoming pattern, folding late hits into an offset rather than a quantisation
error. `PatternAnalyzer` then extracts:

* **swing** — how far the off-beat 8ths sit behind the grid
* **accent map** — per-step emphasis, time-scaled so a 16-step groove still guides a 32-step fill
* **channel histogram**, **density**, **syncopation**, **dynamic range**, **backbeat presence**

With *Follow Input Groove* on, the fill borrows the swing, keeps the accent positions, protects a detected
backbeat in templates that promise to keep it, and inherits a little of the source's own timing looseness.

Incoming notes are consumed for analysis, not echoed to the output — the plugin's MIDI out carries the
generated fill only, on channel 10 using the General MIDI drum map.

---

## File formats

| What | Format |
|---|---|
| Plugin state | APVTS as XML, with the current fill and the whole library embedded as JSON |
| Single preset | `.dfgfill` — pretty-printed JSON (`format: "drumfill-preset"`) |
| Fill export | Standard MIDI file, format 0, 960 ticks per quarter, with tempo and track name |
| Batch export | One `.mid` per stored preset into a chosen folder |

The JSON parser/serialiser is part of the engine (`Json.h/.cpp`) rather than JUCE's `var`, which is what
lets the whole preset system be exercised from the headless tests.

---

## Source layout

```
DrumFillGenerator/
├── CMakeLists.txt
├── Source/
│   ├── Core/                  pure C++17, no JUCE - fully unit tested
│   │   ├── DrumKit.h          10 channels, GM notes, lane colours
│   │   ├── Rng.h              deterministic, platform-stable RNG
│   │   ├── FillPattern.*      note model, manual editing, MIDI writer, JSON
│   │   ├── FillTemplates.*    the ten archetypes and their rule sets
│   │   ├── FillGenerator.*    skeletons + the shaping pipeline, evolve, morph
│   │   ├── PatternAnalyzer.*  groove detection and the "Analyze Fill" text
│   │   ├── FillLibrary.*      256 slots, genre packs, favourites, import/export
│   │   ├── FillHistory.h      20-deep undo/redo
│   │   ├── DrumSynth.*        synthesised preview kit
│   │   └── Json.*             minimal JSON value type
│   ├── Parameters.h           APVTS layout - every control is automatable
│   ├── PluginProcessor.*      transport, scheduling, MIDI in/out, state
│   ├── PluginEditor.*         layout and wiring
│   └── GUI/                   look and feel, selector, panel, grid, browser, pads
└── Tests/CoreTests.cpp        headless engine tests
```

**Threading.** Fills are generated on the message thread. The audio thread only ever reads a published
snapshot through a small triple buffer, so it never blocks and never allocates. Incoming MIDI goes into a
lock-free ring that a timer drains on the message thread for analysis.

---

## Tests

`Tests/CoreTests.cpp` covers the engine end to end — roughly 79,000 assertions across 21 groups:

* the RNG is deterministic and stays in range
* the same seed reproduces an identical fill for all ten templates
* every template produces notes at every length, with all notes in range
* templates lead with their signature drum, tom fills use toms, cymbal builds reach a cymbal
* complexity raises density, intensity raises velocity
* Drum Focus never leaks onto an excluded lane
* locked lanes survive regeneration while unlocked lanes change
* Evolve mutates without destroying the fill and never touches hand-edited notes
* morphing at 0 % equals template A, at 100 % brings in template B
* breakdown thins the fill, build-up back-loads the energy, transitions place the landing hit correctly
* swing delays the off-beats by the expected amount, including swing learned from the input
* the analyser detects swing, backbeat and channel balance, and rejects too-thin input
* manual editing: toggle, move, velocity, out-of-range rejection, shrinking the grid
* MIDI export is a structurally valid format 0 file
* JSON round trips settings, patterns (including micro-timing) and the whole library
* the preset library: factory packs, filters, BPM suggestions, export/import, persistence
* the undo history is exactly 20 deep and drops its redo tail on a new push
* every synth voice makes finite, audible, non-clipping sound and releases when it decays

```
$ ./build-core/DrumFillGeneratorTests
79147 checks, 0 failed
```

### Verification status

| Layer | Status |
|---|---|
| Engine (`Source/Core`, `Tests`) | Compiled with `-Wall -Wextra`; all 79,147 assertions pass |
| Plugin + GUI (`Source`, `Source/GUI`) | Every translation unit type-checks against JUCE 8.0.4 |
| VST3 on Windows | Configures, compiles and links in CI; `.vst3` uploaded as a build artefact |
| VST3 + AU on macOS | Configures, compiles and links in CI (universal x86_64 + arm64); uploaded as a build artefact |

CI (`.github/workflows/drum-fill-generator.yml`) runs the engine tests on Linux and builds the plugin on
both shipping targets on every push that touches this folder, publishing the built plugins as downloadable
artefacts.

---

## Not yet implemented

* "Trending Fills" community browser — listed as optional in the brief; there is no backend to talk to
* Direct plugin-to-plugin link with the Loop Generator. The integration path today is MIDI: route the Loop
  Generator's output into this plugin and *Follow Input Groove* / *Match Input Length* handle the rest
