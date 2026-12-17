# TL-Pump

<img height="580" alt="TL-Pump panel" src="https://github.com/user-attachments/assets/647e1f94-6325-47f2-a95e-f732187b419a" />

TL-Pump is a trigger-driven stereo ducker: each trigger runs one of four fixed sidechain-style gain curves on the audio passing through. There is no threshold or audio detection; the pumping follows the triggers.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| SHAPE (button) | A, B, C, D (A) | Steps to the next curve. Saved with the patch. |
| TRIG (button) | - | Fires the curve, like a trigger at the TRIG input. |
| DRY/WET | 0..100% (100%) | Linear crossfade between the input and the ducked signal. Smoothed (about 5 ms). |

## Inputs

| Input | Description |
| --- | --- |
| L, R | Stereo audio. With R unpatched, L is used for both sides. |
| TRIG | Fires the selected curve. A trigger fires when the voltage rises above 1 V; it must fall below 0.1 V before the next one. |

## Outputs

| Output | Description |
| --- | --- |
| L, R | Ducked stereo audio. |

## Lights

| Light | Shows |
| --- | --- |
| A, B, C, D | Selected curve. |
| TRIG | Amount of ducking (brighter = lower gain). |
| SHAPE | Lights while the button is pressed. |

## Behavior

- A: down to -30 dB, hold 40 ms, then a 280 ms return that starts fast and eases in. For long kicks.
- B: hold 40 ms, then a 200 ms return that starts slow and snaps back at the end. A sharper groove.
- C: fades to silence over 350 ms and stays silent until the next trigger, or until another shape is selected. For rhythmic cuts.
- D: hold 20 ms, then a 140 ms return. For short kicks.
- Every trigger goes into the duck with an 8 ms S-curve from the current level, so retriggers do not click.

## Patch ideas

1. Kick trigger into TRIG, a pad or bass bus through L/R, shape A or D to match the kick length.
2. Shape C on a TL-Bool output for gated cuts.
3. DRY/WET around 50% for a subtle pump on a full mix.

---

[Back to module index](../README.md)
