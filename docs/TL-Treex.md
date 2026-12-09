# TL-Treex

<!-- TODO: panel image -->

A compact 3-channel mono/stereo audio mixer for VCV Rack 2. It is the small sibling of [TL-Mixes](TL-Mixes.md): each channel provides High-Pass (CUT), Pan, Volume, Mute, and Solo, with stereo summing, a soft output limiter, and stereo VU meters on the main output. There is no Master control: the channel volumes set the final level.

---

## Controls (per channel)

| Control | Description |
|---|---|
| CUT | Enables a first-order high-pass filter at 180 Hz on the channel. The small LED next to the switch indicates on/off. |
| Pan | -1..+1 pan. With mono sources, TL-Treex uses constant-power panning. With stereo sources, it acts as a balance control (attenuates the opposite side). The Pan CV input (P) replaces the knob with a range of -5..+5 V. |
| Vol | Channel volume. The knob sets the maximum (0..100%, default 0%: raise it to hear the channel). The Volume CV input (V) applies an absolute 0..1 value within that maximum, expected CV range 0..10 V. This makes each channel usable as a simple VCA. |
| Mute | Silences the channel. LED indicates state. |
| Solo | Isolates the channel. If any Solo is active, only soloed channels are heard. LED indicates state. |

---

## Inputs (per channel)

- L / R: Audio inputs. If only one side is connected (L or R), the channel runs in mono and is copied to the other side. If both are connected, the channel is treated as stereo.
- V (Vol CV): 0..10 V. Absolute volume control inside the maximum set by the knob.
- P (Pan CV): -5..+5 V. Replaces the pan knob. With mono sources it performs constant-power panning; with stereo sources it works as balance.

---

## Outputs

- Stereo Out (L / R): Post-limiter stereo mix. The summed signal passes a soft limiter (tanh) that holds around +/-5 V to avoid hard clipping.

---

## Indicators

- CUT LED (per channel): High-pass state.
- MUTE / SOLO LEDs (per channel): Channel state.
- VU L / R (5 segments): Post-limiter level. Segments light at about 5%, 12%, 25%, 50%, and 90% of 5 V; the top segment lights near full scale.

---

## Notes

- Channels with no input connected are skipped.
- The high-pass filter is recalculated when the sample rate changes and its internal state is cleared on module reset.
- Mono pan uses a constant-power law; with stereo, pan behaves as a balance control.
- The soft limiter (tanh) keeps peaks musical and prevents hard digital clipping.

---

## Quick start

1) Patch your sources into each channel L/R input. For mono sources, one jack is enough.
2) Raise the channel Vol (it starts at 0) and, if you want CV control, send 0..10 V to the V input.
3) Adjust Pan with the knob or drive it from the P input (-5..+5 V). With stereo sources, Pan behaves as balance.
4) Use CUT to clean up low end, and Mute and Solo to manage the mix. If any Solo is on, only soloed channels pass.
5) Watch the VU meters. The last LED indicates a level close to full scale.

---

[Back to module index](../README.md)
