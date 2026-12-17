# TL-Bass

<img height="580" alt="TL-Bass panel" src="https://github.com/user-attachments/assets/5289203c-840d-498c-b15e-f5150527e039" />

TL-Bass is a trigger-driven mono bass voice: one-shot notes with a decay envelope, 1 V/Oct pitch, two timbres and a bipolar macro filter (low-pass to the left, bypass at the centre, high-pass to the right).

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| TRIG (button) | - | Fires a note, like a trigger at the TRIG input. |
| FILTER | -10..+10 (0) | Macro filter. Below 0: low-pass from 20 kHz down to 20 Hz. 0: bypass. Above 0: high-pass from 20 Hz up to 20 kHz. Resonance rises towards both ends. FILTER CV adds to the knob. |
| DECAY | -10..+10 (0) | Decay time constant, from about 80 ms (-10) to 800 ms (+10). DECAY CV adds to the knob. |
| 1 / 2 | 1 or 2 (1) | Timbre. 1: round, near-sine voice with light drive. 2: polyBLEP square and saw with sub, drive and fixed tone shaping. |

## Inputs

| Input | Description |
| --- | --- |
| TRIG | Starts a note. A trigger fires when the voltage rises above 1 V; it must fall below 0.1 V before the next one. |
| V/OCT | 1 V/Oct, clamped to +/-2 octaves around the default note (C2, about 65.4 Hz). Unplugging it retriggers the default note. |
| FILTER | CV added to the FILTER knob, clamped to -10..+10. |
| DECAY | CV added to the DECAY knob, clamped to -10..+10. Read when a note starts. |

## Outputs

| Output | Description |
| --- | --- |
| OUT | Mono audio, DC-blocked and soft-limited to about +/-5 V. |

## Lights

| Light | Shows |
| --- | --- |
| TRIG | Flashes on every note. |

## Behavior

- Triggers do not reset the oscillator phase, so repeated notes sound slightly different, like an analog voice.
- Each trigger moves the level from where it is to the new note over a 2 ms S-curve: a retrigger never cuts the previous note, and the attack does not click.
- The filter crossfades over 5 ms when it passes through the bypass point, so sweeping across the centre does not click. FILTER CV is smoothed (about 1 ms).

## Patch ideas

1. Clock or sequencer gate into TRIG, sequencer pitch into V/OCT.
2. Short DECAY and timbre 1 for a tight minimal-techno sub; longer DECAY and timbre 2 for a growling line.
3. Slow LFO (TL-LowF) into FILTER for movement; the high-pass side tightens the low end under a kick.

---

[Back to module index](../README.md)
