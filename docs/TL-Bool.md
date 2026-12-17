# TL-Bool

<img height="580" alt="TL-Bool panel" src="https://github.com/user-attachments/assets/f8840884-8ec7-4ef3-b9bc-09f06b081e52" />

TL-Bool combines two gates (A and B) into six logic outputs at once (AND, NAND, OR, NOR, XOR, XNOR), with a probability control that thins out the results without shifting their timing.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| A, B (switches) | Off/On (Off) | On forces that input high, whatever the jack does. |
| PROBABILITY | 0..100% (100%) | Chance that each new logic event passes to its output. |

## Inputs

| Input | Description |
| --- | --- |
| A | Gate. High at 1 V or more. Unpatched reads low. |
| B | Gate. High at 1 V or more. Unpatched reads low. |

## Outputs

| Output | Description |
| --- | --- |
| AND | 10 V while A and B are high. |
| NAND | 10 V unless A and B are both high. |
| OR | 10 V while A or B is high. |
| NOR | 10 V while neither is high. |
| XOR | 10 V while A and B differ. |
| XNOR | 10 V while A and B are equal. |

## Lights

| Light | Shows |
| --- | --- |
| A, B | Switch state. |
| AND ... XNOR | Output state. |

## Behavior

- Outputs are gates: they stay high as long as their condition holds.
- Probability is decided once per event, on the rising edge of each output's condition, and that decision holds until the condition ends. Each output decides on its own, with the same probability.
- NAND, NOR and XNOR are high while both inputs are low.
- Meant for gates and triggers, not audio-rate logic.

## Patch ideas

1. A: kick clock, B: a TL-Seq4 track. AND hits only where both play; XOR fills the gaps.
2. Lower PROBABILITY on the XOR output to drop some fills, for variation that stays on the grid.
3. Use the A/B switches live to force a side high and open the gate on purpose.

---

[Back to module index](../README.md)
