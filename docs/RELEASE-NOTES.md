## Rave Folder 1.0.0

First release. A stereo wavefolder with a live oscilloscope, a fold-curve display, a tempo-synced LFO and a rave light show.

**Downloads**
- **Windows** (64-bit): `RaveFolder-v1.0.0-Windows-x64.zip`. Copy `Rave Folder.vst3` to `C:\Program Files\Common Files\VST3\`
- **macOS** (Apple Silicon + Intel): `RaveFolder-v1.0.0-macOS.zip`. Copy `Rave Folder.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
  The build is not notarised: if macOS refuses to load it, run
  `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Rave Folder.vst3"`
- **Linux** (x86-64): `RaveFolder-v1.0.0-Linux-x86_64.tar.gz`. Copy `Rave Folder.vst3` to `~/.vst3/`
- **Manual**: `RaveFolder-v1.0.0-User-Manual.pdf` (also inside every download)

Each download also includes a standalone app.

**Features**
- Wave folder built on the Bassline YF-21 folder: SINE, TRIANGLE, WARM and WRAP modes, DRIVE, FOLD, SYMMETRY,
  1-4 cascaded STAGES, TONE, MIX, OUTPUT
- Oversampling 1x / 2x / 4x / 8x
- Oscilloscope (input + output, trigger, auto-zoom, freeze, phosphor trails) and a live fold-curve display
- LFO: 8 waves, host sync from 4 bars to 1/32 (dotted and triplet) or free 0.02-30 Hz, phase, stereo spread
- Glowstick mod: LFO depth to DRIVE, FOLD, SYMMETRY, TONE and MIX, with live modulation shown on the knobs
- 10 presets, and a light show with lasers, spotlights and glowsticks (LIGHTS knob dims or turns it off)

Free and open source under the GNU AGPL v3.0 or later.
