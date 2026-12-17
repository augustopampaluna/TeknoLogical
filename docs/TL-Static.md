# TL-Static

<img height="580" alt="TL-Static panel" src="https://github.com/user-attachments/assets/567ab78f-3dab-4653-b242-f71536208b03" />

TL-Static is a four-color noise source (white, pink, brown, blue) with one output per color and an XY pad that blends them on the MIX output. Volume and a low-pass filter are shared by all colors.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| XY pad | centre | Blend for MIX: white top-left, pink top-right, brown bottom-left, blue bottom-right. Saved with the patch. |
| VOLUME | 0..100% (80%) | Level of all colors. |
| FILTER | 20 Hz..20 kHz (20 kHz) | Low-pass cutoff for all colors, logarithmic. |

## Inputs

| Input | Description |
| --- | --- |
| VOL | 0..10 V, scales the level inside the maximum set by VOLUME. |
| FILTER | 0..10 V covers the full cutoff range. When patched it replaces the knob. |

## Outputs

| Output | Description |
| --- | --- |
| WHITE, PINK, BROWN, BLUE | Each color after volume and filter, clipped to +/-5 V. |
| MIX | XY blend of the four colors, clipped to +/-5 V. |

## Lights

None.

## Behavior

- Each color has its own generator and filter, so they never collapse into the same signal.
- Only the colors in use are generated: a color whose output is unpatched and that has no weight in MIX costs no CPU.
- The cutoff is limited to 45% of the sample rate.

## Patch ideas

1. MIX into a TL-Pump channel with shape C for gated noise sweeps.
2. Slow LFO into FILTER for wind or surf textures; brown and pink for depth, blue for air.
3. White output into TL-Shape for a short envelope: a hand-made hat.

---

[Back to module index](../README.md)
