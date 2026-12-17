# TL-Odd5

<img height="580" alt="TL-Odd5 panel" src="https://github.com/user-attachments/assets/223f5412-6eda-4add-8398-42c21999d3ec" />

TL-Odd5 is a triple CV sequencer with fixed odd lengths of 3, 5 and 7 steps. Each row has its own trigger and output, so the three rows phase against each other and against even-length patterns.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| Step knobs (3 + 5 + 7) | -1..+1 (0) | Value of each step, scaled by SPREAD. |
| SPREAD | 1..5 V (1 V) | Output range for all rows: a step at +1 outputs +SPREAD volts. |
| RANDOM | Off/On (Off) | On: each trigger jumps to a random step of the row instead of the next one. |

## Inputs

| Input | Description |
| --- | --- |
| TRIGGERS (3) | One per row (3, 5, 7 steps). Each rising edge above 1 V advances that row; it rearms once the input is back at 0 V. An unpatched row does not move. |

## Outputs

| Output | Description |
| --- | --- |
| SEQUENCES (3) | CV of the current step of each row: step knob x SPREAD, so up to +/-5 V. |

## Lights

| Light | Shows |
| --- | --- |
| Step LEDs | Current step of each row. |

## Behavior

- Rows are independent; there is no reset, so they free-run and drift against each other.
- RANDOM only changes which step comes next; the step values stay as set.

## Patch ideas

1. The same clock into all three triggers: a 3-5-7 polyrhythm that repeats every 105 steps.
2. Row outputs into TL-Bass V/OCT (small SPREAD) and TL-Bass FILTER for an evolving line.
3. Outputs into the P inputs of TL-Mixes to move three voices around the stereo field.

---

[Back to module index](../README.md)
