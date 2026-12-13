# Changelog

All notable changes to TeknoLogical are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project uses [Semantic Versioning](https://semver.org/).

## Unreleased

### Added
- **TL-Deck**: stereo WAV player with waveform display.
- **TL-Treex**: 3-channel stereo mixer with cutoff, pan, mute/solo and VU meters.
- **TL-Static**: four-color noise source (white, pink, brown, blue) with XY mix and shared low-pass filter.
- Manuals for TL-Deck, TL-Treex and TL-Static.
- New logo on the TL-Reseter and TL-VuLR panels.

### Changed
- TL-Pump: click-free envelope (short S-curve attack, ramped gain) and smoothed Dry/Wet.
- Module names unified as `TL-Xxx` in the module browser; descriptions and tags reviewed (#28). Slugs are unchanged, so existing patches load as before.

### Fixed
- TL-Deck: no clicks on Stop, on retrigger or at the end of the file (3 ms fade-out), and smoothed volume. Playback still starts on the exact trigger sample at full level (#12).
- TL-Deck: loading a WAV while playing no longer risks glitches or crashes; sample loading and transport are now real-time safe (#11).
- TL-Pump: the selected shape is now saved with the patch (#13).
- Bug fixes in TL-Drum5 and TL-Bass.
- README: module list, clone URL and TL-Drum5 description.

### Internal
- Reusable DSP and UI code moved to `src/tl/dsp`, `src/tl/ui` and `src/tl/expanders`, so our includes can't be confused with Rack's `dsp/` and `ui/`; the legacy `helpers/` folder was removed (#14, #23).
- Shared code uses a single `tl` namespace (`tl::ui` for widgets); dead code removed and panel screws added by one `addPanelScrews()` helper (#23).
- Line endings normalized with `.gitattributes` (#15).
- Manual release workflow for cross-platform builds.

## 2.0.6

- Current version in the VCV Library.
