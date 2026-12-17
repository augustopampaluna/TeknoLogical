# TL-Seq4

<img height="580" alt="TL-Seq4 panel" src="https://github.com/user-attachments/assets/a454ecbe-6cd2-4d8a-8617-de1156a016d9" />

TL-Seq4 is a two-track trigger sequencer. Track A runs 4 or 8 steps, track B 8 or 16. Each step is on or off, and every clock that lands on an active step fires a trigger.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| Step buttons | Off/On (Off) | 8 for track A, 16 for track B. |
| STEPS A | 4 / 8 (4) | Length of track A. |
| STEPS B | 8 / 16 (8) | Length of track B. |
| REVERSE A, B | Off/On (Off) | Plays the track backwards. |

## Inputs

| Input | Description |
| --- | --- |
| STEP A, STEP B | Clock. Each rising edge above 1 V moves one step (backwards when Reverse is on). |
| STEPS CV A, B | Each rising edge above 1 V toggles the length switch; it rearms once the input is back at 0 V. The switch shows the result. |
| REVERSE CV A, B | Each rising edge above 1 V toggles Reverse; it rearms once the input is back at 0 V. The switch shows the result. |

## Outputs

| Output | Description |
| --- | --- |
| OUT A, OUT B | 10 V, 1 ms trigger on every active step. |

## Lights

| Light | Shows |
| --- | --- |
| Rings | Current step of each track. |
| Step LEDs | Which steps are on. |

## Behavior

- Resets come only from a TL-Reseter placed directly next to the module (no reset jack). A reset sends the track to its first step, or its last step with Reverse on.
- Shortening a track while the playhead is beyond the new length wraps it back on the next clock.

## Patch ideas

1. 16th-note clock into both tracks: kick pattern on A, hats on B, into TL-Drum5.
2. TL-Odd5 or an LFO square into REVERSE CV for patterns that flip direction.
3. TL-Reseter next to it with a bar pulse to keep both tracks on the bar.

---

[Back to module index](../README.md)
