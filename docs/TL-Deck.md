# TL-Deck

<img height="580" alt="TL-Deck panel" src="https://github.com/user-attachments/assets/b8f7f54f-a1fd-4484-8796-1a8e6265603e" />

TL-Deck is a stereo WAV player with a waveform display. It always plays the file from its first frame, on the exact sample of the trigger, so a loop or stem cut on beat 1 stays in time.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| VOL | 0..100% (80%) | Playback level. Smoothed (about 5 ms). |
| LOAD (button) | - | Opens a file dialog to choose a WAV file. Also in the context menu. |
| PLAY (button) | - | Starts from the beginning. While playing, restarts at once and the previous playback fades out underneath (3 ms). |
| STOP (button) | - | Stops with a 3 ms fade-out. |

## Inputs

| Input | Description |
| --- | --- |
| PLAY | Same as the PLAY button. A trigger fires when the voltage rises above 1 V; it must fall below 0.1 V before the next one. |
| STOP | Same as the STOP button. A trigger fires when the voltage rises above 1 V; it must fall below 0.1 V before the next one. |
| VOL | 0..10 V, scales the level inside the maximum set by VOL. Smoothed like the knob. |

## Outputs

| Output | Description |
| --- | --- |
| L, R | Stereo audio, clamped to +/-5 V. A mono file plays on both. |

## Lights

| Light | Shows |
| --- | --- |
| LOAD | A file is loaded. |
| PLAY / STOP | Playing / stopped. |
| Button lights | Light while the button is pressed. |
| Display | Waveform around the playhead. |

## Behavior

- No fade-in: playback starts at full level on its first frame.
- Stop, retrigger and the end of the file fade out over 3 ms, so a cut does not click.
- Loading a file while playing stops playback at once.
- The file path is saved with the patch and the file is reloaded if it still exists.
- Playback speed follows the file's sample rate and the engine's sample rate.

## Patch ideas

1. Bar-start pulse into PLAY to relaunch a stem in sync with the rest of the patch.
2. Slow LFO or TL-Shape envelope into VOL to bring a texture in and out.
3. L/R into a TL-Mixes channel and use CUT to clean the low end of the stem.

---

[Back to module index](../README.md)
