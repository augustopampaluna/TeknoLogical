# TL-Treex

<img height="580" alt="TL-Treex panel" src="../media/TL-Treex.png" />

TL-Treex is a 3-channel mono/stereo mixer with the same channel strip as [TL-Mixes](TL-Mixes.md): CUT (high-pass), pan, volume with CV, mute and solo, a soft limiter and VU meters. There is no master control: the channel volumes set the final level.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| CUT | Off/On (Off) | First-order high-pass at 180 Hz on the channel. |
| PAN | -1..+1 (0) | Mono source: equal-power pan. Stereo source: equal-power balance (turns down the opposite side). |
| VOL | 0..100% (0%) | Channel level. Starts at 0: raise it to hear the channel. |
| M (mute) | Off/On (Off) | Silences the channel. |
| S (solo) | Off/On (Off) | While any channel is soloed, only soloed channels play. |

## Inputs

| Input | Description |
| --- | --- |
| L, R (per channel) | Channel audio. With only one side patched the channel is mono and plays on both sides. |
| V (per channel) | 0..10 V, scales the level inside the maximum set by VOL (a simple VCA). |
| P (per channel) | -5..+5 V. When patched it replaces the PAN knob. |

## Outputs

| Output | Description |
| --- | --- |
| L, R (stereo out) | Stereo mix, soft-limited (tanh) to about +/-5 V. |

## Lights

| Light | Shows |
| --- | --- |
| CUT, M, S | Switch state, per channel. |
| VU L, R | Output level after the limiter, 5 segments at about 5, 12, 25, 50 and 90% of 5 V, fast release. |

## Behavior

- Channels with nothing patched are skipped.
- The soft limiter rounds peaks above about 5 V instead of clipping them.

## Patch ideas

1. A small submix (for example three TL-Static or synth voices) feeding one channel of TL-Mixes or TL-Pump.
2. Two stereo sources plus a mono voice for a compact live set.
3. Solo a channel to check it in the middle of a set without touching the volumes.

---

[Back to module index](../README.md)
