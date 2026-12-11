"""Generate docs/dev/cpu-benchmark.vcv (Rack 2 patch: zstd-compressed tar with patch.json).

Usage: python make_cpu_benchmark.py <out.vcv> <TeknoLogical version>
"""
import io, json, sys, tarfile, zstandard

TL_VERSION = sys.argv[2] if len(sys.argv) > 2 else "2.1.0"
out_path = sys.argv[1]

modules, cables = [], []
def mod(mid, plugin, model, x, y, params=None, version=None):
    m = {"id": mid, "plugin": plugin, "model": model,
         "version": version or (TL_VERSION if plugin == "TeknoLogical" else "2.0.0"),
         "pos": [x, y]}
    if params: m["params"] = [{"id": i, "value": v} for i, v in params.items()]
    modules.append(m); return mid
COLORS = ["#f3374b", "#ffb437", "#00b56e", "#3695ef", "#8b4ade"]
def cable(om, oi, im, ii):
    cables.append({"id": len(cables) + 1, "outputModuleId": om, "outputId": oi,
                   "inputModuleId": im, "inputId": ii, "color": COLORS[len(cables) % 5]})

# --- Sources (VCV Fundamental), row 0 ---
VCO, CLK, SLOW, NOISE = 1, 2, 3, 4
mod(VCO, "Fundamental", "VCO", 0, 0)                       # default C4
mod(CLK, "Fundamental", "LFO", 10, 0)                      # default 2 Hz = 120 BPM quarters, unipolar
mod(SLOW, "Fundamental", "LFO", 20, 0, {0: 0.0, 2: -2.0})  # bipolar, 0.25 Hz
mod(NOISE, "Fundamental", "Noise", 30, 0)
SIN, TRI, SAW, SQR = 0, 1, 2, 3

# --- TeknoLogical, rows 1-2 (widths in HP from the panel SVGs) ---
x = 0
def place(mid, model, hp, row):
    global x
    mod(mid, "TeknoLogical", model, x, row); x += hp
BASS, BOOL, DECK, DRUM, LOWF, MIXES, ODD, PUMP, RES, SEQ, SHAPE, STATIC, TREEX, VU = range(10, 24)
place(DRUM, "TL-Drum5", 24, 1); place(SEQ, "TL_Seq4", 18, 1); place(RES, "TL_Reseter", 3, 1)
place(ODD, "TL_Odd5", 12, 1); place(BOOL, "TL_Bool", 6, 1); place(BASS, "TL_Bass", 6, 1)
place(LOWF, "TL_LowF", 9, 1)
x = 0
place(MIXES, "TL_Mixes", 24, 2); place(TREEX, "TL_Treex", 12, 2); place(PUMP, "TL_Pump", 6, 2)
place(SHAPE, "TL_Shape", 6, 2); place(STATIC, "TL_Static", 6, 2); place(DECK, "TL_Deck", 6, 2)
place(VU, "TL_VULR", 3, 2)
# Core Audio 2, not wired: Rack only runs the engine (and TL-Deck playback) with an audio
# device selected. Pick the driver/device by hand; it is saved in the local copy of the patch.
AUDIO = 30
mod(AUDIO, "Core", "AudioInterface2", x + 1, 2, version="2.0.0")
# Mixer volumes at maximum, otherwise nothing reaches the outputs.
modules[[m["id"] for m in modules].index(MIXES)]["params"] = (
    [{"id": 14 + i, "value": 10.0} for i in range(7)] + [{"id": 35, "value": 100.0}])
modules[[m["id"] for m in modules].index(TREEX)]["params"] = (
    [{"id": 6 + i, "value": 10.0} for i in range(3)])

# Drum5: all 5 voices triggered at 120 BPM; stereo out -> Mixes ch2
for i in range(5): cable(CLK, SQR, DRUM, i)
cable(DRUM, 5, MIXES, 1); cable(DRUM, 6, MIXES, 8)
# Seq4: both tracks clocked, steps/reverse CV moving
cable(CLK, SQR, SEQ, 0); cable(CLK, SQR, SEQ, 3)
cable(SLOW, SIN, SEQ, 1); cable(SLOW, TRI, SEQ, 4)
# Reseter (right of Seq4): gates
cable(CLK, SQR, RES, 0); cable(SEQ, 1, RES, 1)
# Odd5: three rows clocked; outs -> Mixes pan CV ch1-3
for i in range(3): cable(CLK, SQR, ODD, i); cable(ODD, i, MIXES, 21 + i)
# Bool: A = clock, B = Seq4 A; XOR -> Pump trigger, AND -> Shape trigger
cable(CLK, SQR, BOOL, 0); cable(SEQ, 0, BOOL, 1)
# Bass: trigger, V/Oct and filter CV moving; out -> Mixes ch1 L
cable(CLK, SQR, BASS, 0); cable(SEQ, 0, BASS, 1); cable(SLOW, SIN, BASS, 2)
cable(BASS, 0, MIXES, 0)
# LowF: freq/amp CV moving; 4 outs -> Mixes volume CV ch1-4
cable(SLOW, SIN, LOWF, 0); cable(SLOW, TRI, LOWF, 1)
for i in range(4): cable(LOWF, i, MIXES, 14 + i)
# Static: filter/volume CV moving, all 5 outputs connected
cable(SLOW, SIN, STATIC, 0); cable(SLOW, TRI, STATIC, 1)
cable(STATIC, 2, MIXES, 3)                                   # MIX -> ch4 L
cable(STATIC, 4, MIXES, 6); cable(STATIC, 3, MIXES, 13)      # white/pink -> ch7 L/R
cable(STATIC, 1, TREEX, 2); cable(STATIC, 0, TREEX, 5)       # brown/blue -> Treex ch3 L/R
# Treex: ch1-2 VCO, vol/pan CV moving on ch1; out -> Pump
cable(VCO, SAW, TREEX, 0); cable(VCO, SIN, TREEX, 3)
cable(VCO, SQR, TREEX, 1); cable(VCO, TRI, TREEX, 4)
cable(SLOW, SIN, TREEX, 6); cable(SLOW, TRI, TREEX, 9)
# Pump: XOR trigger, stereo through; out -> Mixes ch5
cable(BOOL, 4, PUMP, 0); cable(TREEX, 0, PUMP, 1); cable(TREEX, 1, PUMP, 2)
cable(PUMP, 0, MIXES, 4); cable(PUMP, 1, MIXES, 11)
# Shape: AND trigger, CV OUT -> CV IN (user-routed VCA), pink noise through; out -> Mixes ch6
cable(BOOL, 0, SHAPE, 0); cable(SHAPE, 0, SHAPE, 1)
cable(NOISE, 1, SHAPE, 2); cable(NOISE, 1, SHAPE, 3)
cable(SHAPE, 1, MIXES, 5); cable(SHAPE, 2, MIXES, 12)
# Deck: volume CV moving (load a WAV and press play by hand); out -> Mixes ch3
cable(SLOW, SIN, DECK, 2); cable(DECK, 0, MIXES, 2); cable(DECK, 1, MIXES, 9)
# Mixes master -> VuLR
cable(MIXES, 0, VU, 0); cable(MIXES, 1, VU, 1)

patch = {"version": "2.0.0", "zoom": 1.0, "gridOffset": [0.0, 0.0],
         "modules": modules, "cables": cables}
data = json.dumps(patch, indent=2).encode()
buf = io.BytesIO()
with tarfile.open(fileobj=buf, mode="w", format=tarfile.USTAR_FORMAT) as tar:
    ti = tarfile.TarInfo("patch.json"); ti.size = len(data); ti.mode = 0o644
    tar.addfile(ti, io.BytesIO(data))
open(out_path, "wb").write(zstandard.ZstdCompressor(level=19).compress(buf.getvalue()))
print(len(modules), "modules,", len(cables), "cables")
