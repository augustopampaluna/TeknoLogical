# TL-Reseter

<img height="580" alt="TL-Reseter panel" src="https://github.com/user-attachments/assets/55cd2374-f72e-4c5d-a9e4-db1361fd3193" />

TL-Reseter is a reset expander for TL-Seq4. Placed right next to a TL-Seq4, it resets track A and track B independently, from buttons or gates, to the left or the right neighbour.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| PUSH A, PUSH B (buttons) | - | Send one reset to the selected side. |
| SIDE A, SIDE B | Left/Right (Left) | Which neighbouring TL-Seq4 receives the reset. |

## Inputs

| Input | Description |
| --- | --- |
| IN A, IN B | Gate. High when its magnitude is above 1 V (negative pulses work too). Each rising edge sends one reset. |

## Outputs

None.

## Lights

| Light | Shows |
| --- | --- |
| PUSH A, PUSH B | Lit while the button or gate is high, then fade out over about 200 ms. Even a one-sample gate makes them flash. |

## Behavior

- Resets go through Rack's expander bus to the TL-Seq4 directly next to the module, and arrive on the next sample. With no TL-Seq4 on that side, nothing happens.
- Holding a button or a high gate sends one reset only; the next one needs a new rising edge.
- A reset sends the TL-Seq4 track to its first step (its last step when Reverse is on).

## Patch ideas

1. Bar-start pulse into IN A to keep a TL-Seq4 track aligned to the bar.
2. One TL-Reseter between two TL-Seq4s: SIDE A left, SIDE B right.
3. Press PUSH live for fills that restart the pattern on the next clock.

---

[Back to module index](../README.md)
