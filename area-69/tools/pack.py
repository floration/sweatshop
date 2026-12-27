# Packs the finished renders into assets/art.bin (baked into the exe) and makes assets/icon.ico.
#   blender -b -P tools/pack.py
# Pictures are JPEGs with a hard edged mask, the chassis is kept exactly as it is.
import os, sys, struct, zlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from cast import WHO, MOODS
from places import PLACE
from check import passed
if not passed() and 'unchecked' not in WANT:
    print('NOT PACKED: the sculptures have changed since their last clean check. Run tools/check.py, then look at tools/check.py -- look'); sys.exit(1)

QUALITY = 80      # the limit is 20 MB for area69_prebuilt.exe
NEW = {n for n in WHO if os.path.exists(os.path.join(RAW, f'new_{n}_idle.png'))}; FULL = [n for n in NEW if all(os.path.exists(os.path.join(RAW, f'new_{n}_{k}.png')) for k in (MOODS if n != 'you' else ('idle', 'blink')))]; print('NEW CLAY', len(NEW), 'STILL OLD', [n for n in WHO if n not in NEW], 'ALL MOODS', len(FULL), 'RESTING FACE ONLY', [n for n in WHO if n in NEW and n not in FULL], flush=True)      # tools/clay_new.py -- cast missing ...; old and new clay are never mixed in one being
AS = os.path.join(ROOT, 'assets'); os.makedirs(AS, exist_ok=True); OUT = []
def half(n):      # drafts are already small; while the full renders are still running a missing mood borrows the resting one
    p = os.path.join(RAW, n + '.png')
    if not os.path.exists(p): print('MISSING', n, flush=True); p = os.path.join(RAW, n.rsplit('_', 1)[0] + '_idle.png')
    a = load(p)
    if a.shape[1] < 600: print('DRAFT', n, flush=True); return a
    return shrink(a, 2)
def add(name, kind, w, h, raw): OUT.append((name.encode().ljust(24, b'\0'), w, h, kind, zlib.compress(raw, 9), len(raw)))
def photo(name, a, q=QUALITY):                         # a JPEG and one bit a pixel for what is there; color bled past the edge, so the rim stays clean
    h, w = a.shape[:2]; mask = b''; rgb = a[..., :3]
    if a.shape[2] == 4:
        on = a[..., 3] >= .5; mask = np.packbits(on, axis=1).tobytes(); f = on.astype(np.float32)[..., None]; c = rgb * f; k = f.copy(); fill = rgb * f + .2 * (1 - f); done = on.copy()
        for r in (1, 2, 4, 8, 16):
            for _ in range(2):
                for ax in (0, 1): c = (c + np.roll(c, r, ax) + np.roll(c, -r, ax)) / 3; k = (k + np.roll(k, r, ax) + np.roll(k, -r, ax)) / 3
            new = ~done & (k[..., 0] > .02); fill[new] = (c / np.maximum(k, 1e-4))[new]; done |= new
        rgb = fill
    im = bpy.data.images.new('j', w, h); im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(np.dstack([np.clip(rgb, 0, 1), np.ones((h, w))])[::-1].astype(np.float32).ravel()); f = os.path.join(OBJ, 'pack.jpg'); im.filepath_raw = f; im.file_format = 'JPEG'; im.save(filepath=f, quality=q); bpy.data.images.remove(im); d = open(f, 'rb').read()
    OUT.append((name.encode().ljust(24, b'\0'), w, h, 2, struct.pack('<I', len(d)) + d + (zlib.compress(mask, 9) if mask else b''), len(mask)))
def blur(a, s): p = 8; b = np.pad(a, ((p, p), (p, p), (0, 0)), mode='edge'); f = np.exp(-2 * (math.pi * s) ** 2 * (np.fft.fftfreq(b.shape[0])[:, None] ** 2 + np.fft.fftfreq(b.shape[1])[None] ** 2)); return np.real(np.fft.ifft2(np.fft.fft2(b, axes=(0, 1)) * f[..., None], axes=(0, 1)))[p:-p, p:-p]

for n in ('skin', 'skin_down'):
    a = (np.clip(load(os.path.join(OBJ, n + '.png')), 0, 1) * 255 + .5).astype(np.uint8); d = a.copy(); d[:, 1:] = a[:, 1:] - a[:, :-1]; add(n, 0, a.shape[1], a.shape[0], d.transpose(2, 0, 1).tobytes())
for n in ('off', 'on', 'hot', 'down'):                 # the big buttons in four lights, alpha = glow
    a = (np.clip(load(os.path.join(OBJ, f'deck_{n}.png')), 0, 1) * 255 + .5).astype(np.uint8); d = a.copy(); d[:, 1:] = a[:, 1:] - a[:, :-1]; add('deck_' + n, 0, a.shape[1], a.shape[0], d.transpose(2, 0, 1).tobytes())
for n in PLACE:
    a = blur(half('place_' + n)[..., :3], .8); y = np.linspace(-1, 1, a.shape[0])[:, None]; x = np.linspace(-1, 1, a.shape[1])[None]; a = np.clip(a * (.86 - .34 * np.clip((x * x + y * y) / 2, 0, 1))[..., None], 0, 1); photo('bg_' + n, a)
for n in WHO:
    for k in MOODS:
        if n != 'you' or k in ('idle', 'blink'): photo(f'{n}_{k}', half(('new_' if n in NEW else '') + f'{n}_{k}'))
    print('PACKED', n, flush=True)
head = b'A69A' + struct.pack('<I', len(OUT)); at = len(head) + 40 * len(OUT); body = b''
for n, w, h, k, z, raw in OUT: head += n + struct.pack('<HHIII', w, h, k, at + len(body), raw); body += z
open(os.path.join(AS, 'art.bin'), 'wb').write(head + body); print('ART', len(OUT), len(head + body))
# the icon: Zib, a bit close
a = load(os.path.join(RAW, ('new_' if 'zib' in NEW else '') + 'zib_idle.png')); a = a[20:420, 90:490]; ims = []
for s in (48, 32, 16):
    u = np.linspace(0, 400, s + 1).astype(int); pre = np.dstack([a[..., :3] * a[..., 3:], a[..., 3:]]); c = np.array([[pre[u[j]:u[j + 1], u[i]:u[i + 1]].mean((0, 1)) for i in range(s)] for j in range(s)]); bg = np.array([.1, .22, .06]); rgb = c[..., :3] + bg * (1 - c[..., 3:]); px = np.dstack([rgb[..., ::-1], np.ones((s, s))]); px = (np.clip(px, 0, 1) * 255).astype(np.uint8)[::-1]
    ims.append((s, struct.pack('<IiiHHIIiiII', 40, s, s * 2, 1, 32, 0, 0, 0, 0, 0, 0) + px.tobytes() + bytes(((s + 31) // 32 * 4) * s)))
o = struct.pack('<HHH', 0, 1, len(ims)); at = 6 + 16 * len(ims)
for s, d in ims: o += struct.pack('<BBBBHHII', s, s, 0, 0, 1, 32, len(d), at); at += len(d)
open(os.path.join(AS, 'icon.ico'), 'wb').write(o + b''.join(d for s, d in ims)); print('PACK OK')
