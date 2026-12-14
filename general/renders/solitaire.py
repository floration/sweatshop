# Infinitely looping "you won solitaire" bouncing-card cascade, with bounce marimba + launch whooshes.
# Pure numpy compositing inside headless Blender (no 3D render), then the Blender sequencer muxes
# frames + audio to mp4. Original card art drawn procedurally.
#
# Loop trick: the cascade is a steady state. Every event (card launch, trail stamp, bounce sound)
# is placed on a circular timeline of length T, and trail stamps fade out after LIFE seconds, so
# frame T == frame 0 and the audio tails wrap around.
# Run: blender -b -P solitaire.py [-- STILL_FRAME]
import bpy, os, sys, math
import numpy as np

OUT = os.path.dirname(os.path.abspath(__file__))
FR_DIR = os.path.join(OUT, "solitaire_frames")
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

W, H = 720, 720
FPS = 30
DT_LAUNCH = 0.35
NCARDS = 52
T = DT_LAUNCH * NCARDS            # 18.2 s: the whole deck goes once per loop
FRAMES = int(round(T * FPS))
LIFE = 4.0                        # seconds a trail stamp stays
FADE = 1.2
STAMP_HZ = 45
CW, CH = 80, 112
SS = 4                            # supersampling for sprites
GRAV, REST = 1500.0, 0.78
rng = np.random.default_rng(7)

# ------------------------------------------------------------------ card sprites
FONT = {  # 5x7 pixel glyphs
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "2": ["01110", "10001", "00001", "00110", "01000", "10000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "6": ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
    "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "9": ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    "1": ["010", "110", "010", "010", "010", "010", "111"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "J": ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
    "Q": ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
}
RANKS = ["A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"]
SUITS = ["spade", "heart", "club", "diamond"]
RED = np.array([0.82, 0.06, 0.12]); BLACK = np.array([0.07, 0.07, 0.09])

def suit_mask(kind, size, cx, cy, h, w):
    """Anti-alias-ready boolean mask of a suit shape centred at (cx,cy), in supersampled px."""
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    x = (xx - cx) / (size / 2); y = (yy - cy) / (size / 2)
    if kind == "diamond":
        return np.abs(x) * 1.25 + np.abs(y) <= 1.0
    if kind == "heart":
        X, Y = x * 1.15, -(y * 1.15 + 0.1)
        return (X * X + Y * Y - 1) ** 3 - X * X * Y ** 3 <= 0
    if kind == "spade":
        X, Y = x * 1.2, (y * 1.2 - 0.15)
        body = (X * X + Y * Y - 1) ** 3 - X * X * Y ** 3 <= 0
        stem = (np.abs(x) < 0.12 + (y - 0.45) * 0.5) & (y > 0.4) & (y < 1.0)
        return body | stem
    if kind == "club":
        r = 0.36
        c = ((x) ** 2 + (y + 0.42) ** 2 < r * r) | ((x - 0.42) ** 2 + (y + 0.02) ** 2 < r * r) | ((x + 0.42) ** 2 + (y + 0.02) ** 2 < r * r)
        c |= (x * x + (y + 0.1) ** 2 < 0.06)
        stem = (np.abs(x) < 0.1 + (y - 0.3) * 0.45) & (y > 0.2) & (y < 1.0)
        return c | stem

def text_mask(s, ox, oy, px, h, w):
    m = np.zeros((h, w), bool)
    for ch in s:
        g = FONT[ch]
        for r, row in enumerate(g):
            for c, bit in enumerate(row):
                if bit == "1":
                    m[oy + r * px: oy + (r + 1) * px, ox + c * px: ox + (c + 1) * px] = True
        ox += (len(g[0]) + 1) * px
    return m

def make_card(rank, suit):
    h, w = CH * SS, CW * SS
    col = RED if suit in ("heart", "diamond") else BLACK
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    rad = 7 * SS
    dx = np.maximum(np.maximum(rad - xx, xx - (w - 1 - rad)), 0)
    dy = np.maximum(np.maximum(rad - yy, yy - (h - 1 - rad)), 0)
    d = np.sqrt(dx * dx + dy * dy)
    alpha = (d <= rad).astype(np.float32)
    border = (d > rad - 1.2 * SS) & (d <= rad)
    edge = (xx < 1.2 * SS) | (xx > w - 1 - 1.2 * SS) | (yy < 1.2 * SS) | (yy > h - 1 - 1.2 * SS)
    rgb = np.ones((h, w, 3), np.float32) * np.array([0.98, 0.97, 0.93], np.float32)
    # faint paper gradient
    rgb *= (1.0 - 0.06 * (yy / h))[..., None]
    rgb[(border | edge) & (alpha > 0)] = [0.35, 0.35, 0.38]

    corner = text_mask(RANKS[rank], 5 * SS, 6 * SS, 2 * SS, h, w)
    corner |= suit_mask(suit, 11 * SS, 10 * SS, 29 * SS, h, w)
    corner |= corner[::-1, ::-1]
    big = suit_mask(suit, 38 * SS, w / 2, h / 2, h, w)
    rgb[corner | big] = col
    if rank >= 10:   # face cards get a gold frame around the centre pip
        fr = (np.abs(xx - w / 2) < 27 * SS) & (np.abs(yy - h / 2) < 38 * SS)
        fr &= ~((np.abs(xx - w / 2) < 25 * SS) & (np.abs(yy - h / 2) < 36 * SS))
        rgb[fr] = [0.85, 0.62, 0.15]
        crown = text_mask(RANKS[rank], int(w / 2 - 5 * SS), int(h / 2 - 34 * SS), 2 * SS, h, w)
        rgb[crown] = [0.85, 0.62, 0.15]
    # downsample
    rgb = rgb.reshape(CH, SS, CW, SS, 3).mean(axis=(1, 3))
    alpha = alpha.reshape(CH, SS, CW, SS).mean(axis=(1, 3))
    # soft drop shadow baked in, 2px down-right
    return rgb.astype(np.float32), alpha.astype(np.float32)

SPR = {}
for s in range(4):
    for r in range(13):
        SPR[(r, s)] = make_card(r, SUITS[s])
print("sprites done")

# ------------------------------------------------------------------ cascade simulation
PILE_X = [W - 4 * (CW + 14) - 10 + p * (CW + 14) for p in range(4)]
PILE_Y = 30
launches = []
for i in range(NCARDS):
    pile = i % 4
    rank = 12 - (i // 4)            # K first, down to A, like clearing the foundations
    vx = rng.uniform(140, 380) * (1 if rng.random() < 0.5 else -1)
    vy = rng.uniform(-320, 40)
    x, y = float(PILE_X[pile]), float(PILE_Y)
    t, dt, k = 0.0, 1 / (STAMP_HZ * 4), 0
    stamps, bounces = [], []
    while -CW < x < W and t < 12:
        if k % 4 == 0:
            stamps.append((t, x, y))
        vy += GRAV * dt; x += vx * dt; y += vy * dt; t += dt; k += 1
        if y > H - CH:
            y = H - CH
            if vy > 60:
                bounces.append((t, vy, x))
            vy = -vy * REST
    launches.append(dict(t0=i * DT_LAUNCH, pile=pile, rank=rank, suit=pile, stamps=np.array(stamps), bounces=bounces))
print("sim done, longest flight %.1fs" % max(l["stamps"][-1, 0] for l in launches))

# ------------------------------------------------------------------ frames
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
felt = np.zeros((H, W, 3), np.float32)
felt[:] = [0.02, 0.36, 0.15]
felt += (rng.random((H, W, 1)).astype(np.float32) - 0.5) * 0.035
vig = 1.0 - 0.45 * (((xx - W / 2) / W) ** 2 + ((yy - H / 2) / H) ** 2)
felt *= vig[..., None]

def blit(canvas, spr, x, y, a=1.0):
    rgb, al = spr
    x, y = int(round(x)), int(round(y))
    x0, y0 = max(x, 0), max(y, 0)
    x1, y1 = min(x + CW, W), min(y + CH, H)
    if x0 >= x1 or y0 >= y1: return
    sr = rgb[y0 - y:y1 - y, x0 - x:x1 - x]
    sa = al[y0 - y:y1 - y, x0 - x:x1 - x, None] * a
    reg = canvas[y0:y1, x0:x1]
    reg += (sr - reg) * sa

def slot(canvas, x, y):
    reg = canvas[y:y + CH, x:x + CW]
    reg *= 0.8
    reg[:2] = reg[-2:] = [0.1, 0.5, 0.25]; reg[:, :2] = reg[:, -2:] = [0.1, 0.5, 0.25]

def frame(t):
    c = felt.copy()
    for p in range(4):
        slot(c, PILE_X[p], PILE_Y)
    # next card waiting on each foundation
    for p in range(4):
        best, bd = None, 1e9
        for L in launches:
            if L["pile"] != p: continue
            d = (L["t0"] - t) % T
            if 0 < d < bd: bd, best = d, L
        if best is not None:
            blit(c, SPR[(best["rank"], best["suit"])], PILE_X[p], PILE_Y)
    items = []
    for L in launches:
        st = L["stamps"]
        age = (t - (L["t0"] + st[:, 0])) % T
        vis = age < LIFE
        if not vis.any(): continue
        for a, x, y in zip(age[vis], st[vis, 1], st[vis, 2]):
            items.append((a, x, y, L))
    items.sort(key=lambda it: -it[0])           # oldest first
    for a, x, y, L in items:
        alpha = min(1.0, (LIFE - a) / FADE)
        blit(c, SPR[(L["rank"], L["suit"])], x, y, alpha)
    return np.clip(c, 0, 1)

def save_png(arr, path):
    img = bpy.data.images.get("fr") or bpy.data.images.new("fr", W, H, alpha=False)
    rgba = np.ones((H, W, 4), np.float32); rgba[..., :3] = arr
    img.pixels.foreach_set(rgba[::-1].ravel())
    img.filepath_raw = path; img.file_format = 'PNG'; img.save()

if argv:
    save_png(frame(float(argv[0]) / FPS), os.path.join(OUT, "solitaire_still.png"))
    print("DONE still"); sys.exit(0)

os.makedirs(FR_DIR, exist_ok=True)
names = []
for f in range(FRAMES):
    nm = "f_%04d.png" % f
    save_png(frame(f / FPS), os.path.join(FR_DIR, nm))
    names.append(nm)
    if f % 50 == 0: print("frame", f, "/", FRAMES, flush=True)

# ------------------------------------------------------------------ audio (wrapped)
SR = 44100
N = int(SR * T)
buf = np.zeros((N, 2), np.float32)
PENTA = [0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28, 31, 33, 36, 38, 40]
def add(sig, t0, pan):
    idx = (int(t0 * SR) + np.arange(len(sig))) % N
    np.add.at(buf[:, 0], idx, sig * math.cos(pan * math.pi / 2))
    np.add.at(buf[:, 1], idx, sig * math.sin(pan * math.pi / 2))

tt = np.arange(int(SR * 0.9)) / SR
for L in launches:
    # whoosh: filtered noise swell
    n = int(SR * 0.18)
    nz = rng.standard_normal(n).astype(np.float32)
    nz = np.convolve(nz, np.ones(12) / 12, mode="same")
    env = np.sin(np.linspace(0, math.pi, n)) ** 2
    add(nz * env * 0.12, L["t0"], 0.5 + 0.4 * (L["pile"] - 1.5) / 1.5)
    for b, (bt, vy, bx) in enumerate(L["bounces"]):
        step = max(0, 4 + L["rank"] // 2 + 6 - b)      # each bounce steps down the scale
        f0 = 196.0 * 2 ** (PENTA[min(step, len(PENTA) - 1)] / 12)
        amp = min(1.0, vy / 1400.0) * 0.5
        tone = (np.sin(2 * math.pi * f0 * tt) * np.exp(-tt / 0.22)
                + 0.35 * np.sin(2 * math.pi * f0 * 4.0 * tt) * np.exp(-tt / 0.04)
                + 0.15 * np.sin(2 * math.pi * f0 * 9.2 * tt) * np.exp(-tt / 0.015))
        tone[:40] *= np.linspace(0, 1, 40)
        add(tone.astype(np.float32) * amp, L["t0"] + bt, min(1, max(0, (bx + CW / 2) / W)))
buf *= 0.85 / np.abs(buf).max()
import wave
wav = os.path.join(OUT, "solitaire.wav")
with wave.open(wav, "wb") as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((buf * 32767).astype("<i2").tobytes())
print("audio done")

# ------------------------------------------------------------------ mux with the sequencer
sc = bpy.context.scene
sc.render.fps = FPS
sc.frame_start, sc.frame_end = 1, FRAMES
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = W, H, 100
try: sc.view_settings.view_transform = 'Standard'
except Exception: pass
se = sc.sequence_editor_create()
coll = se.strips if hasattr(se, "strips") else se.sequences
strip = coll.new_image("frames", os.path.join(FR_DIR, names[0]), 1, 1)
for nm in names[1:]:
    strip.elements.append(nm)
coll.new_sound("sfx", wav, 2, 1)
r = sc.render
r.use_sequencer = True
try: r.image_settings.media_type = 'VIDEO'
except Exception: pass
r.image_settings.file_format = 'FFMPEG'
r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'; r.ffmpeg.constant_rate_factor = 'HIGH'
r.ffmpeg.audio_codec = 'AAC'; r.ffmpeg.audio_bitrate = 192
try: r.ffmpeg.audio_channels = 'STEREO'
except Exception: pass
r.filepath = os.path.join(OUT, "solitaire.mp4")
bpy.ops.render.render(animation=True)
print("DONE")
