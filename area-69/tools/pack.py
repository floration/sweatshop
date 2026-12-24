# Packs the finished renders into assets/art.bin (baked into the exe) and makes assets/icon.ico.
#   blender -b -P tools/pack.py
# Pictures get 255 colors each, like a proper GIF of the time; all six of one being share a palette. The chassis keeps full color.
import os, sys, struct, zlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from cast import WHO, MOODS
from places import PLACE

AS = os.path.join(ROOT, 'assets'); os.makedirs(AS, exist_ok=True); OUT = []
B = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .47
def half(n):      # drafts are already small; while the full renders are still running a missing mood borrows the resting one
    p = os.path.join(RAW, n + '.png')
    if not os.path.exists(p): print('MISSING', n, flush=True); p = os.path.join(RAW, n.split('_')[0] + '_idle.png')
    a = load(p)
    if a.shape[1] < 600: print('DRAFT', n, flush=True); return a
    return shrink(a, 2)
def add(name, kind, w, h, raw): OUT.append((name.encode().ljust(24, b'\0'), w, h, kind, zlib.compress(raw, 9), len(raw)))
def palette(px, n=255):
    r = np.random.default_rng(1); px = px[r.choice(len(px), min(len(px), 24000), False)]; c = px[r.choice(len(px), n, False)].copy()
    for _ in range(14):
        i = nearest(px, c)
        for ch in range(3): s = np.bincount(i, px[:, ch], n); k = np.bincount(i, minlength=n); c[:, ch] = np.where(k > 0, s / np.maximum(k, 1), px[r.integers(0, len(px), n), ch])
    return c
def nearest(px, c):
    w = np.array([1.0, 1.3, .8]); out = np.empty(len(px), np.int64); cw = c * w; c2 = (cw ** 2).sum(1)
    for i in range(0, len(px), 30000): p = px[i:i + 30000] * w; out[i:i + 30000] = (c2[None] - 2 * p @ cw.T).argmin(1)
    return out
def indexed(name, a, pal, dither=.03):
    h, w = a.shape[:2]; d = np.tile(B, (h // 4 + 1, w // 4 + 1))[:h, :w, None] * dither; i = nearest((a[..., :3] + d).reshape(-1, 3), pal).reshape(h, w) + 1
    if a.shape[2] == 4: i[a[..., 3] < .5] = 0
    add(name, 1, w, h, bytes(3) + (np.clip(pal, 0, 1) * 255 + .5).astype(np.uint8).tobytes() + i.astype(np.uint8).tobytes())
def blur(a, s): p = 8; b = np.pad(a, ((p, p), (p, p), (0, 0)), mode='edge'); f = np.exp(-2 * (math.pi * s) ** 2 * (np.fft.fftfreq(b.shape[0])[:, None] ** 2 + np.fft.fftfreq(b.shape[1])[None] ** 2)); return np.real(np.fft.ifft2(np.fft.fft2(b, axes=(0, 1)) * f[..., None], axes=(0, 1)))[p:-p, p:-p]

for n in ('skin', 'skin_down'):
    a = (np.clip(load(os.path.join(OBJ, n + '.png')), 0, 1) * 255 + .5).astype(np.uint8); d = a.copy(); d[:, 1:] = a[:, 1:] - a[:, :-1]; add(n, 0, a.shape[1], a.shape[0], d.transpose(2, 0, 1).tobytes())
for n in ('off', 'on', 'hot', 'down'):                 # the big buttons in four lights, alpha = glow
    a = (np.clip(load(os.path.join(OBJ, f'deck_{n}.png')), 0, 1) * 255 + .5).astype(np.uint8); d = a.copy(); d[:, 1:] = a[:, 1:] - a[:, :-1]; add('deck_' + n, 0, a.shape[1], a.shape[0], d.transpose(2, 0, 1).tobytes())
for n in PLACE:
    a = blur(half('place_' + n)[..., :3], .8); y = np.linspace(-1, 1, a.shape[0])[:, None]; x = np.linspace(-1, 1, a.shape[1])[None]; a = np.clip(a * (.86 - .34 * np.clip((x * x + y * y) / 2, 0, 1))[..., None], 0, 1); indexed('bg_' + n, a, palette(a.reshape(-1, 3)))
for n in WHO:
    ks = [k for k in MOODS if n != 'you' or k in ('idle', 'blink')]; im = [half(f'{n}_{k}') for k in ks]; pal = palette(np.concatenate([a[a[..., 3] > .5][:, :3] for a in im]))
    for k, a in zip(ks, im): indexed(f'{n}_{k}', a, pal)
    print('PACKED', n, flush=True)
head = b'A69A' + struct.pack('<I', len(OUT)); at = len(head) + 40 * len(OUT); body = b''
for n, w, h, k, z, raw in OUT: head += n + struct.pack('<HHIII', w, h, k, at + len(body), raw); body += z
open(os.path.join(AS, 'art.bin'), 'wb').write(head + body); print('ART', len(OUT), len(head + body))
# the icon: Zib, a bit close
a = load(os.path.join(RAW, 'zib_idle.png')); a = a[20:420, 90:490]; ims = []
for s in (48, 32, 16):
    u = np.linspace(0, 400, s + 1).astype(int); pre = np.dstack([a[..., :3] * a[..., 3:], a[..., 3:]]); c = np.array([[pre[u[j]:u[j + 1], u[i]:u[i + 1]].mean((0, 1)) for i in range(s)] for j in range(s)]); bg = np.array([.1, .22, .06]); rgb = c[..., :3] + bg * (1 - c[..., 3:]); px = np.dstack([rgb[..., ::-1], np.ones((s, s))]); px = (np.clip(px, 0, 1) * 255).astype(np.uint8)[::-1]
    ims.append((s, struct.pack('<IiiHHIIiiII', 40, s, s * 2, 1, 32, 0, 0, 0, 0, 0, 0) + px.tobytes() + bytes(((s + 31) // 32 * 4) * s)))
o = struct.pack('<HHH', 0, 1, len(ims)); at = 6 + 16 * len(ims)
for s, d in ims: o += struct.pack('<BBBBHHII', s, s, 0, 0, 1, 32, len(d), at); at += len(d)
open(os.path.join(AS, 'icon.ico'), 'wb').write(o + b''.join(d for s, d in ims)); print('PACK OK')
