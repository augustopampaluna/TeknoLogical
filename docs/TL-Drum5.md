# TL-Drum5

<img height="580" alt="TL-Drum5 panel" src="https://github.com/user-attachments/assets/41dd1fff-a9fb-4948-80be-6d3f84c7f06b" />

TL-Drum5 is a five-voice drum module with fixed samples: kick, snare, clap, closed hat and open hat. Each voice has its own trigger, decay, filter, push, volume, pan, individual output and a switch to leave the stereo mix.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| PUSH | Off/On (Off) | Boosts the voice 1.5x, clipped at full scale. |
| LINK | Off/On (Off) | On: the voice leaves the stereo mix and plays only on its own output. |
| PAN | -1..+1 (0) | Position in the stereo mix. Linear: the far side fades out, the near side stays at full level. |
| VOL | 0..100% (50%) | Voice level. |
| DECAY | -10..+10 (0) | Decay time constant, from about 80 ms (-10) to 800 ms (+10). Read on each trigger. |
| FILTER | -10..+10 (0) | Macro filter: low-pass below 0, bypass at 0, high-pass above 0 (20 Hz..20 kHz, resonance rises towards both ends). |

## Inputs

| Input | Description |
| --- | --- |
| KICK, SNARE, CLAP, CLOSED HAT, OPEN HAT | Trigger for that voice. Each rising edge above 1 V restarts its sample and envelope; it rearms once the input is back at 0 V. |

## Outputs

| Output | Description |
| --- | --- |
| Individual outputs (5) | Each voice after push, filter and volume, about +/-5 V. |
| L, R | Stereo mix of the voices with LINK off, soft-limited to about +/-5 V. |

## Lights

| Light | Shows |
| --- | --- |
| Voice LEDs | Level of each voice. |

## Behavior

- The chain per voice is: sample, decay envelope, push, filter, volume, then pan into the mix.
- The samples are built in and cannot be replaced; this keeps the kit's character fixed.
- Linked voices still play on their individual outputs.

## Patch ideas

1. Five TL-Seq4 / TL-Bool outputs into the five triggers.
2. LINK the kick and send its individual output through TL-Pump or an external chain; the rest of the kit stays on L/R.
3. High-pass the hats (FILTER right) and shorten the open hat with DECAY for a tight minimal groove.

---

[Back to module index](../README.md)
