# TL-Mixes

<img height="580" alt="TL-Mixes panel" src="https://github.com/user-attachments/assets/f4b45c7f-c55b-43fe-9d27-dc20cbc95213" />

TL-Mixes is a 7-channel mono/stereo mixer. Each channel has CUT (high-pass), pan, volume with CV, mute and solo; the stereo sum goes through a master level and a soft limiter, with VU meters on the output.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| CUT | Off/On (Off) | First-order high-pass at 180 Hz on the channel. |
| PAN | -1..+1 (0) | Mono source: equal-power pan. Stereo source: equal-power balance (turns down the opposite side). |
| VOL | 0..100% (0%) | Channel level. Starts at 0: raise it to hear the channel. |
| M (mute) | Off/On (Off) | Silences the channel. |
| S (solo) | Off/On (Off) | While any channel is soloed, only soloed channels play. |
| MASTER | 0..100% (0%) | Level of the stereo sum before the limiter. Starts at 0: raise it to hear the mix. |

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
- TL-Treex is the 3-channel version, with the same channel strip.

## Patch ideas

1. Each module of the set into its own channel: TL-Drum5 L/R, TL-Bass, TL-Deck, TL-Static.
2. CUT on everything except the kick and bass to keep the low end clean.
3. TL-LowF outputs into the P inputs for slow stereo movement; TL-Shape CV OUT into a V input to gate a channel.

---

[Back to module index](../README.md)
