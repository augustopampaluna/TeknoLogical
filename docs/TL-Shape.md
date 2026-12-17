# TL-Shape

<img height="580" alt="TL-Shape panel" src="https://github.com/user-attachments/assets/34e102dc-d7c2-4404-a743-4fbad4df1c57" />

TL-Shape is an ADSR envelope with a built-in stereo VCA. The envelope and the VCA are independent: patch CV OUT into CV IN when you want the envelope to drive the VCA.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| ATTACK, DECAY, RELEASE | 1 ms..10 s (1 ms) | Segment times, exponential knob. The segments themselves are linear. |
| SUSTAIN | 0..100% (0%) | Level held while the gate is high. |
| TRIG (button) | - | Manual gate: the envelope holds while it is pressed. |
| VOL | 0..100% (100%) | Final VCA level, after the CV. |

## Inputs

| Input | Description |
| --- | --- |
| TRIG | Gate. Goes high above 1 V and low again below 0.1 V. |
| CV IN | VCA control, 0..10 V = closed..open. Unpatched: the VCA is open. |
| L, R | Audio. With one side patched, it plays on both outputs. |

## Outputs

| Output | Description |
| --- | --- |
| CV OUT | Envelope, 0..10 V. |
| L, R | Audio after the VCA (CV IN x VOL). |

## Lights

| Light | Shows |
| --- | --- |
| TRIG | Gate state. |
| Level (7 segments, both sides) | CV IN level when patched, otherwise the envelope level. |

## Behavior

- A new gate restarts the attack from the current level.
- The envelope does not touch the audio unless CV OUT is patched into CV IN (or into another VCA).

## Patch ideas

1. TL-Bool AND into TRIG, CV OUT into CV IN, a pad through L/R: gated accents.
2. CV OUT into TL-Bass FILTER or a TL-Mixes V input.
3. Long SUSTAIN with the TRIG button held for a manual swell.

---

[Back to module index](../README.md)
