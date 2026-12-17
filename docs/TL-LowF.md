# TL-LowF

<img height="580" alt="TL-LowF panel" src="https://github.com/user-attachments/assets/9a91fdc4-a0e1-4741-a25f-8e306b498f27" />

TL-LowF is a four-output LFO with outputs spaced 90 degrees apart, each with its own waveform and rate multiplier, all from one master rate and depth.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| FREQ | 0.004 Hz..1 kHz (2 Hz) | Master rate, exponential (knob -8..+10 = 2^x Hz). |
| AMP | 0..5 V (2.5 V) | Peak level of all outputs. |
| MULT 1-4 | x1, x2, x3 (x1) | Rate multiplier per output. |
| WAVE 1-4 | Sine, Triangle, Square (Sine) | Waveform per output. |

## Inputs

| Input | Description |
| --- | --- |
| FREQ | 0..10 V covers the full FREQ range (exponential). When patched it replaces the knob. |
| AMP | 0..10 V maps to 0..5 V peak. When patched it replaces the knob. |

## Outputs

| Output | Description |
| --- | --- |
| OUT 1-4 | Bipolar, +/-AMP. Phase offsets 0, 90, 180 and 270 degrees. |

## Lights

| Light | Shows |
| --- | --- |
| LED 1-4 | Level of each output (brightest at +/-5 V). |

## Behavior

- The phase offsets are applied after each output's multiplier, so outputs with different multipliers drift against each other in a repeating cycle.
- With AMP at 0 all outputs sit at 0 V.

## Patch ideas

1. Outputs 1-4 into the VOL CV of four TL-Mixes channels: a slow rotating mix.
2. Out 1 and 3 into the PAN CV of two channels for opposite stereo movement.
3. Square at x3 on one output against sines on the others for a stepped accent pattern.

---

[Back to module index](../README.md)
