# TL-VuLR

<img height="580" alt="TL-VuLR panel" src="https://github.com/user-attachments/assets/e851bcbc-5cb3-4459-887e-05438bf40565" />

TL-VuLR is a stereo level meter: two 14-segment LED columns for the left and right channels.

---

## Controls

None.

## Inputs

| Input | Description |
| --- | --- |
| L, R | Audio to measure. |

## Outputs

None.

## Lights

| Light | Shows |
| --- | --- |
| L, R columns | Peak level, 14 evenly spaced segments from 0 to 5 V (about 0.36 V each). Instant rise, about 300 ms fall. |

## Behavior

- Positive and negative peaks both count.
- The top segment means the signal reaches 5 V, the usual full level for Rack audio.

## Patch ideas

1. Master out of TL-Mixes into L/R to watch the final level.
2. Before and after TL-Pump to see how deep the ducking goes.

---

[Back to module index](../README.md)
