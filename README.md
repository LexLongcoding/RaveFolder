# Rave Folder

A stereo wavefolder effect (VST3 + Standalone, JUCE) with a live oscilloscope, a fold-curve display,
a syncable LFO, all in a neon rave look.

![Rave Folder](docs/editor.png)

**[Download](https://github.com/LexLongcoding/RaveFolder/releases/latest)** (Windows, macOS, Linux) ·
**[User manual (PDF)](docs/RaveFolder-User-Manual.pdf)**

The folding core comes from the **WAVE FOLDER** section of
[Bassline YF-21](https://github.com/LexLongcoding/BasslineYF21) by LexLongcoding. The SINE mode is YF-21's curve
unchanged: the same `sin()` transfer, the `1 + FOLD x 7` gain law, `SYM x 0.9` offset, DC blocker and
"FOLD 0 = bypass" fade-in. Rave Folder builds out from there.

## Features

**Wave folder**
- **4 fold modes**: SINE (YF-21's smooth, vocal fold), TRIANGLE (linear folds, bright and buzzy),
  WARM (sine fold into soft saturation, rounder) and WRAP (the signal jumps to the other side, harsh and digital).
- **DRIVE** (-12 to +24 dB into the folder), **FOLD**, **SYMMETRY** (even harmonics), **STAGES** (1-4 cascaded
  folds, each one folds the folds again), **TONE** (low-pass on the folded signal), **MIX**, **OUTPUT**.
- **Oversampling** 1x / 2x / 4x / 8x (QUALITY menu) to keep fold aliasing down. The latency is reported to the host.
- Dry/wet mixing happens inside the oversampled stage, so the mix never comb-filters.

**LFO**
- 8 waves: sine, triangle, saw up, saw down, square, pulse, sample & hold, smooth random.
- **SYNC** on: 15 divisions from 4 bars to 1/32, including dotted and triplet. The phase locks to the host's bar
  position, so the wobble lands in the same place every time the song plays. **SYNC** off: free-running, 0.02-30 Hz.
- **PHASE** (start point) and **STEREO** (offsets the right channel's LFO by up to 180°, for wide, moving stereo).
- **Glowstick mod**: five bipolar depth sliders send the LFO to DRIVE, FOLD, SYMMETRY, TONE and MIX.
  Each modulated knob shows a white comet where the LFO is pushing it right now.

**Visuals**
- **Oscilloscope**: dry input (cyan) under the folded output (pink) with phosphor trails. It triggers on the input's
  rising zero crossing so steady notes stand still, and auto-scales. TIME sets 2-100 ms; FREEZE holds the picture;
  IN TRACE hides the dry trace. The input trace is delayed by the oversampling latency so both stay lined up.
- **Fold curve**: the transfer curve at the current LFO-modulated settings. The part your signal actually reaches is
  lit up, and a spark rides the curve at the current input sample. The display uses the same function as the audio
  code (the tests check that they match).
- **A light editor**: the window draws its still parts once and repaints only what moves (the scope, the curve, the
  meters, the knobs the LFO is moving), and slows its own frame rate on slow machines, so it never weighs on your DAW.
  (1.0.0's animated light show is gone: redrawing the whole window 30 times a second could freeze Cubase on Windows.)

**Presets**: INIT, ACID FOLD, GLOWSTICK WOBBLE, LASER SWEEP, WAREHOUSE GRIT, STROBE GATE, SUB HARMONICS,
HAPPY HARDCORE, CHILL OUT ROOM and BROKEN SPEAKER. Hosts also see them as programs.

## Installing
Download the zip for your system from [Releases](https://github.com/LexLongcoding/RaveFolder/releases/latest) and copy
`Rave Folder.vst3` to your VST3 folder (paths below). The macOS build is not notarised: if macOS refuses to load it, run
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Rave Folder.vst3"`. The
[manual](docs/RaveFolder-User-Manual.pdf) explains every control.

## Building

You need CMake 3.22+ and a C++17 compiler (Visual Studio 2022 on Windows, Xcode on macOS, GCC/Clang on Linux).
JUCE 8.0.4 downloads automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The plugin ends up in `build/RaveFolder_artefacts/Release/VST3/Rave Folder.vst3`. Copy it to:

- **Windows**: `C:\Program Files\Common Files\VST3\`
- **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
- **Linux**: `~/.vst3/`

**No compiler?** Push this folder to a GitHub repository. The included workflow (`.github/workflows/build.yml`)
builds Windows, macOS (universal, ad-hoc signed) and Linux versions on every push. Download them from the run's
*Artifacts* in the Actions tab.

Linux build dependencies (Ubuntu/Debian):
```bash
sudo apt-get install libasound2-dev libjack-jackd2-dev libfreetype6-dev libfontconfig1-dev libx11-dev \
  libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev
```

### Tests
```bash
cmake -B build -DRAVE_BUILD_TESTS=ON && cmake --build build --parallel
./build/RaveFolderTests_artefacts/Release/RaveFolderTests .            # DSP, LFO, sync, presets, state, editor.png
./build/RaveFolderHostTest_artefacts/Release/RaveFolderHostTest "build/RaveFolder_artefacts/Release/VST3/Rave Folder.vst3"
```

## Source map
| File | What it does |
|---|---|
| `Source/DSP/Folder.h` | Fold shapes, settings, per-channel folder (YF-21 core plus modes, stages, drive, tone) |
| `Source/DSP/RaveLfo.h` | LFO: 8 waves, host-lockable position, phase-offset reads for stereo |
| `Source/DSP/ScopeBuffer.h` | Lock-free audio-to-UI capture for the scope |
| `Source/PluginProcessor.*` | Oversampling, modulation at 16-sample control rate with per-sample ramps, presets, state |
| `Source/Parameters.h` / `Presets.h` | Parameter layout and factory presets |
| `Source/UI/Backdrop.*` | The still backdrop: background, floor grid, neon logo, glowstick ornaments |
| `Source/UI/Displays.*` | Oscilloscope and fold-curve views |
| `Source/UI/Controls.*` | Neon knob with mod comet, glowstick slider, wave buttons |
| `Source/UI/Theme.*` | Colours, fonts, glow helpers, LookAndFeel |
| `docs/manual/make_manual.py` | Builds the PDF manual (`pip install reportlab pillow`) |

## License
Rave Folder is a derivative of Bassline YF-21, which is licensed **GNU AGPL-3.0-or-later**, so Rave Folder is
AGPL-3.0-or-later too (see `LICENSE`). If you distribute it, the source has to be available under the same license.
See `THIRD-PARTY-NOTICES.md` for JUCE, the VST3 SDK and the fonts.

VST is a registered trademark of Steinberg Media Technologies GmbH.
