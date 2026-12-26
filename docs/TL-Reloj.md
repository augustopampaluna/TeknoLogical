# TL-Reloj

TL-Reloj is a master clock. It gives you the usual x1, x2 and x4 clocks, one output with a ratio of your choice, and two slower pulses named after the hands of a clock. Every output comes from one master position, so they never drift apart.

---

## Controls

| Control | Range (default) | Description |
| --- | --- | --- |
| RUN (button) | - | Play / pause. |
| RESET (button) | - | Sends every output back to beat 1. |
| Center knob | 60 to 200 (120) | Tempo in whole BPM. |
| FINE | 0.00 to 0.99 BPM (0.00) | Added to the tempo. No effect at 200, the maximum. |
| CUSTOM | /16, /8, /4, /3, /2, x1, x1.5, x2, x2.5, x3, x4, x6, x8 (x1) | Ratio of the CUSTOM output. |
| SWING | 0 to 100% (0%) | Delays the even 16ths of the x4 output, up to a third of a 16th (triplet feel). |
| WIDTH | 1 to 30 ms (10 ms) | Pulse length of all the clock outputs. |

## Inputs

| Input | Description |
| --- | --- |
| RUN | Trigger. High above 1 V, low again below 0.1 V. Each rising edge toggles play / pause. |
| RESET | Trigger, same thresholds. Each rising edge resets the clock. |

## Outputs

| Output | Description |
| --- | --- |
| x1, x2, x4 | 1, 2 and 4 pulses per beat, 10 V. Only x4 follows SWING. |
| CUSTOM | Pulses at the CUSTOM ratio, 10 V. |
| MIN | 3 pulses every 2 beats, 10 V. |
| HOUR | 1 pulse every 8 beats, 10 V. |
| RUN | 1 ms, 10 V trigger on every play and every pause. |
| RESET | 1 ms, 10 V trigger on every reset. |

## Lights

| Light | Shows |
| --- | --- |
| RUN | Lit while the clock runs. |
| RESET | Flashes on every reset. |
| Outer ring | x4 output: one LED per pulse, one turn per 4/4 bar. |
| Middle ring | x2 output: one turn every 2 bars. |
| Inner ring | x1 output: one turn every 4 bars. |
| Minute hand (long) | Turns once every 8 beats and passes a number on every MIN pulse. |
| Hour hand (short) | Turns once every 96 beats and passes a number on every HOUR pulse. |

## Behavior

- The display shows the tempo with two decimals. Turning CUSTOM shows its ratio for one second.
- Play after a pause continues from where the clock stopped.
- Reset while running jumps to beat 1 and fires every clock output at once. Reset while paused waits for play.
- WIDTH is a fixed time, not a percentage, so the longest pulse still ends before the next one at 200 BPM and x8.
- If an output has to fire while its previous pulse is still high (a reset, for example), it goes low for 1 ms first, so the next module always sees a new trigger.
- Turning CUSTOM while running moves to the new ratio on the same grid, without an extra pulse.
- The hands move smoothly, stop on pause and sweep back to 12 on a reset.
- The knobs are saved with the patch. The clock always opens paused, at beat 1.

## Patch ideas

1. x4 into a TL-Seq4 trigger input and SWING up a little for shuffled hats, with x1 on the kick.
2. HOUR into the trigger of a TL-Deck to restart a two-bar loop in time.
3. MIN into a TL-Odd5 for a three-against-two line over the beat.

---

[Back to module index](../README.md)
