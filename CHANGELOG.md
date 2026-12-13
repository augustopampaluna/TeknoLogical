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
- TL-Bass, TL-Pump, TL-Deck and TL-Shape: the trigger jacks and buttons share one rule: high above 1 V, low again below 0.1 V. TL-Pump and TL-Deck used to rearm at 0 V; the TL-Shape gate now has the same hysteresis (#21).
- TL-Pump: click-free envelope (short S-curve attack, ramped gain) and smoothed Dry/Wet.
- Module names unified as `TL-Xxx` in the module browser; descriptions and tags reviewed (#28). Slugs are unchanged, so existing patches load as before.

### Fixed
- TL-Bass: no click on triggers, most audible on timbre 1. A retrigger no longer cuts the previous note, and the attack is a 2 ms S-curve from the current level. Sweeping the filter across the centre (bypass) no longer clicks either (#46).
- TL-Deck: no clicks on Stop, on retrigger or at the end of the file (3 ms fade-out), and smoothed volume. Playback still starts on the exact trigger sample at full level (#12).
- TL-Deck: loading a WAV while playing no longer risks glitches or crashes; sample loading and transport are now real-time safe (#11).
- TL-Pump: the selected shape is now saved with the patch (#13).
- Bug fixes in TL-Drum5 and TL-Bass.
- README: module list, clone URL and TL-Drum5 description.

### Internal
- Reusable DSP and UI code moved to `src/tl/dsp`, `src/tl/ui` and `src/tl/expanders`, so our includes can't be confused with Rack's `dsp/` and `ui/`; the legacy `helpers/` folder was removed (#14, #23).
- Shared code uses a single `tl` namespace (`tl::ui` for widgets); dead code removed and panel screws added by one `addPanelScrews()` helper (#23).
- Line endings normalized with `.gitattributes` (#15).
- TL-Mixes and TL-Treex share `tl::StereoChannelStrip` and `tl::StereoBus`; same output, bit for bit (#18).
- One `tl::SegmentMeter<N>` for the meters of TL-Mixes, TL-Treex, TL-VuLR and TL-Shape, written at light rate (#20).
- `tl::TriggerSource` for "trigger jack or button" (#21).
- Lights are written every 32 samples instead of every sample in TL-Bass, TL-Bool, TL-Deck, TL-Drum5, TL-Mixes, TL-Odd5, TL-Pump, TL-Reseter, TL-Seq4 and TL-Treex. TL-Seq4 writes its Steps/Reverse switches only when they change (#25).
- TL-Static generates only the noise colors in use (own output patched, or weighted into MIX). TL-Mixes, TL-Treex and TL-Static no longer check the sample rate every sample (#26).
- TL-Bass CPU: filter coefficients at control rate (/16) from a smoothed knob + CV, only the active timbre's waveforms computed, and `tl::fastTanh` instead of `std::tanh`; also used by the shared ±5 V soft limiter (#24).
- TL-Drum5: one `DrumVoice` per voice instead of a 19-argument function; Push and Link are switches in the context menu (#22).
- TL-Seq4 tracks use `StepTrack`, TL-Odd5 rows use `CvStepRow`; TL-Reseter talks to TL-Seq4 through the standard Rack expander message flip (#19).
- Manual release workflow for cross-platform builds.

## 2.0.6

- Current version in the VCV Library.
