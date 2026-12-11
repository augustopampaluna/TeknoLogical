# CPU baseline

Reference CPU usage for every TeknoLogical module, measured before the v2.2.0 refactors (#10).
Every refactor or performance PR re-measures with the same method and adds its numbers next to the baseline, so it can prove it does not make CPU usage worse.

## Method

Always measure the same way, or the numbers are not comparable.

### Build
- Branch `develop` (or the PR branch being checked), built with the normal `make` / `make dist` / `make install`. The Rack SDK already builds with optimizations (`-O3`); do not build a debug version.
- Restart VCV Rack so the freshly installed plugin is loaded.

### Rack settings
- **Engine → Sample rate**: 48000 Hz.
- **Engine → Threads**: 1.
- Block size / audio device: unchanged between runs. Note the audio driver and device in the results.

### Measurement conditions
Same conditions on every run, baseline and PRs alike:
- Only VCV Rack and the Claude desktop app open. Close everything else (browser, DAW, games, video).
- No build running (`make` finished before Rack starts), no antivirus scan or Windows Update in progress.
- Laptop plugged in, same Windows power plan every time (Best performance / High performance).

### Patch
Open [`cpu-benchmark.vcv`](cpu-benchmark.vcv). It holds one instance of each of the 14 modules, wired to VCV Fundamental sources (included with Rack):

| Source | Settings | Used for |
|---|---|---|
| VCO | default (C4) | audio into TL-Treex |
| LFO "clock" | 2 Hz, unipolar square | triggers and clocks (120 BPM quarter notes) |
| LFO "slow" | 0.25 Hz, bipolar | moving CV into filter, volume, pan, length inputs |
| Noise | pink | audio into TL-Shape |
| Audio (Core) | driver and device chosen by hand | not wired: only sets the audio driver for the whole patch |

Wiring per module, chosen so each module does its usual work, with CV inputs moving and its outputs connected:

| Module | Inputs | Outputs |
|---|---|---|
| TL-Drum5 | all 5 trigger inputs from the clock | L/R → TL-Mixes ch 2 |
| TL-Seq4 | Trigger A/B from the clock; Steps A/B CV from the slow LFO | Seq A → TL-Bool B, TL-Bass V/Oct; Seq B → TL-Reseter B |
| TL-Reseter | placed right of TL-Seq4; Gate A from the clock, Gate B from Seq4 B | — |
| TL-Odd5 | all 3 inputs from the clock | 3 outputs → TL-Mixes pan CV ch 1–3 |
| TL-Bool | A from the clock, B from Seq4 A | AND → TL-Shape trigger, XOR → TL-Pump trigger |
| TL-Bass | trigger from the clock, V/Oct from Seq4 A, filter CV from the slow LFO | → TL-Mixes ch 1 L |
| TL-LowF | amplitude and frequency CV from the slow LFO | 4 outputs → TL-Mixes volume CV ch 1–4 |
| TL-Mixes | 7 channels in use, volume and pan CV on several channels; all channel volumes and master at max | L/R → TL-VuLR |
| TL-Treex | ch 1–2 from the VCO, ch 3 from TL-Static brown/blue; volume and pan CV on ch 1; all volumes at max | L/R → TL-Pump |
| TL-Pump | trigger from TL-Bool XOR, audio from TL-Treex | L/R → TL-Mixes ch 5 |
| TL-Shape | trigger from TL-Bool AND, CV OUT → VCA CV IN, pink noise in | L/R → TL-Mixes ch 6 |
| TL-Static | filter and volume CV from the slow LFO | all 5 outputs connected (Mixes ch 4 and 7, Treex ch 3) |
| TL-Deck | volume CV from the slow LFO | L/R → TL-Mixes ch 3 |
| TL-VuLR | master out of TL-Mixes | — |

**Before the first run**, set up a local copy of the patch:
1. In the Audio module, pick the audio driver and device. The module needs no cables, but without an audio device Rack does not run the engine: nothing plays and the numbers are not real.
2. Load a stereo WAV in TL-Deck (always the same file; write its name below) and press Play.
3. **File → Save as** outside the repo (e.g. `Documents\Rack2\patches\cpu-benchmark-local.vcv`). Use this copy for every later measurement.

Apart from the mixer volumes, all knobs stay at their defaults, so every run starts from the same state.

### Reading the numbers
1. Open the patch, wait about 10 s for it to settle.
2. Turn on **Engine → Performance meters** (F3).
3. For each module, write down the percentage shown at the bottom right of the module. The meter moves, so take the typical value over a few seconds, not a peak.
4. Repeat steps 1–3 once more and keep the average of both runs.

The VCV Fundamental sources also show a meter; they are not part of the table.

### What the percentage means
Rack shows the share of the per-sample time budget each module uses. At 48 kHz the budget is 1/48000 s ≈ 20.8 µs, so **1 % ≈ 208 ns per sample** (0.1 % ≈ 21 ns).
The meter has one decimal. Modules that read 0.0–0.1 % are below its resolution: a change there cannot be proven with this method, only that they stay at that level.

TL-LowF moves between about 0.1 % and 0.9 % with the 4 s cycle of the slow LFO. This is expected: its amplitude CV input clamps the bipolar LFO to 0..10 V, so for half of the cycle the amplitude is 0 and `process()` returns early. Write down the typical value and the range.

## Results

Machine: Acer Nitro V15 ANV15-51, Intel Core i7-13620H, 16 GB DDR5-5200, Windows 11, NitroSense "Performance" mode
TL-Deck sample: `Adrian909 - Emotions.wav` (stereo, 5:56)

| Module | Baseline % | ≈ ns/sample | After % | PR | Notes |
|---|---|---|---|---|---|
| TL-Bass | 1.2 | 250 | | |  |
| TL-Bool | 0.0 | < 10 | | | below meter resolution |
| TL-Deck | 0.2 | 42 | | | playing |
| TL-Drum5 | 0.4 | 83 | | |  |
| TL-LowF | 0.4 | 83 | | | varies 0.1–0.9 with the slow LFO |
| TL-Mixes | 0.9 | 187 | | |  |
| TL-Odd5 | 0.1 | 21 | | | below meter resolution |
| TL-Pump | 0.3 | 62 | | |  |
| TL-Reseter | 0.1 | 21 | | | below meter resolution |
| TL-Seq4 | 0.3 | 62 | | |  |
| TL-Shape | 0.1 | 21 | | | below meter resolution |
| TL-Static | 0.2 | 42 | | |  |
| TL-Treex | 0.5 | 104 | | |  |
| TL-VuLR | 0.1 | 21 | | | below meter resolution |

Baseline: commit `f6093bc` on `develop` (v2.1.0 code), measured on 2026-12-11. All modules stable over several seconds except TL-LowF (see above).

## Regenerating the patch

`cpu-benchmark.vcv` is generated by [`make_cpu_benchmark.py`](make_cpu_benchmark.py) (needs `pip install zstandard`):

```
python docs/dev/make_cpu_benchmark.py docs/dev/cpu-benchmark.vcv 2.1.0
```

Only regenerate it if a module's inputs/outputs change. A different patch means a new baseline.
