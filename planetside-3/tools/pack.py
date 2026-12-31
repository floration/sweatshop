# pack.py - puts everything the other scripts made (obj/bake/*.npz) into assets/models.pak, which goes into the exe. Little-endian:
#   "LWM3", sheets, models
#   per sheet: size n, then three lengths and three JPEGs: color (n x n); normal x over normal y (n x 2n, gray); roughness, metal and the owner's mask (n/2 x 3n/2, gray)
#   per model: 16 letters of name, then for 3 finenesses: points, corners, two lengths and two gray PNGs: a row of 24 bytes for every point, a row of 2 for every corner.
#   PNG because Windows can open it and it squeezes numbers that resemble the row above
import struct, time, zlib
from kit import *
import soldiers
ORDER = ['soldier_h', 'soldier_v', 'soldier_a', 'hands', 'rifles', 'arms', 'bigs', 'extras', 'packs', 'wheels', 'tank', 'buggy', 'ship', 'apc', 'camp']

def jpeg(a, q, gray=False):
    im = image('p', a[::-1] if a.ndim == 3 else np.repeat(a[::-1, :, None], 3, 2)); sc = bpy.context.scene; sc.render.image_settings.file_format = 'JPEG'; sc.render.image_settings.color_mode = 'BW' if gray else 'RGB'; sc.render.image_settings.quality = q; sc.view_settings.view_transform = 'Raw' if gray else 'Standard'; sc.view_settings.look = 'None'
    f = os.path.join(ROOT, 'obj', 'pack_tmp.jpg'); im.filepath_raw = f; im.file_format = 'JPEG'; im.save(filepath=f, quality=q); bpy.data.images.remove(im); return open(f, 'rb').read()
def png(b, w):                                 # bytes in rows of w, each row stored as the difference to the one above
    a = np.frombuffer(b, np.uint8).reshape(-1, w); d = a.copy(); d[1:] = a[1:] - a[:-1]; raw = np.concatenate([np.full((len(a), 1), 2, np.uint8), d], 1).tobytes()
    ch = lambda t, x: struct.pack('>I', len(x)) + t + x + struct.pack('>I', zlib.crc32(t + x)); return b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, len(a), 8, 0, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw, 9)) + ch(b'IEND', b'')
def make(_):
    sheets, models = [], []
    def rough(n):
        try: return np.load(os.path.join(OUT, n + '.npz'))['tex'].shape[1] < 1024
        except Exception: return True
    for _ in range(27 if 'whole' in sys.argv else 0):
        left = [n for n in ORDER if rough(n)]
        if not left: break
        time.sleep(20)
    if 'whole' in sys.argv and left: raise Exception('still rough: ' + ' '.join(left))
    for n in ORDER:
        f = os.path.join(OUT, n + '.npz')
        for _ in range(500):                   # another run may still be making it
            if os.path.exists(f): break
            time.sleep(1)
        else: raise Exception('not made yet: ' + n)
        z = np.load(f); base = len(sheets)
        for t in z['tex']:                     # the first row is v = 0, which is also the picture's top row
            t = t.astype(F4) / 255; k = 1024 // t.shape[0]; t = t.repeat(k, 0).repeat(k, 1)
            t[..., :3] = srgb(lin(t[..., :3]) * mix(1, .16, t[..., 3:4]))     # the owner's parts are kept as dark as they will be, so that their edges do not turn pale; mesh.frag takes it out again
            half = lambda a: a.reshape(512, 2, 512, 2).mean((1, 3))
            s = jpeg(t[..., :3], 86), jpeg(np.concatenate([t[..., 4], t[..., 5]], 0), 76, True), jpeg(np.concatenate([half(t[..., i]) for i in (6, 7, 3)], 0), 84, True); sheets.append((t.shape[0], s)); say(n, 'rough' if k > 1 else '', *[len(x) // 1024 for x in s], 'KB')
        for m in z['names']:
            L = []
            for i in range(3):
                v = z[f'{m}_{i}'].copy(); b = v['m'] == 100
                if str(m).startswith('M_SOLDIER'):    # whatever bends, bends as soldiers.py says now
                    w = np.flatnonzero(b & (v['c'][:, 0] != v['c'][:, 1])); b0, b1, k = soldiers.bones(v['p'][w]); v['c'][w, 0], v['c'][w, 1], v['c'][w, 2] = b0, b1, np.rint(k * 255)
                v['c'][b, 3] += base; v['p'] = np.rint(v['p'] * 16384) / 16384; _, first, idx = np.unique(v.view('V24'), return_index=True, return_inverse=True); idx = idx.reshape(-1); o = np.argsort(first); rank = np.empty(len(o), int); rank[o] = np.arange(len(o)); u = v[first[o]]; idx = rank[idx]
                if len(u) > 65535: raise Exception(f'{m}: too many points')
                L.append((len(u), len(idx), png(u.tobytes(), 24), png(idx.astype('<u2').tobytes(), 2)))
            models.append((str(m), L))
    f = os.path.join(ROOT, 'assets', 'models.pak')
    with open(f, 'wb') as o:
        o.write(b'LWM3' + struct.pack('<II', len(sheets), len(models)))
        for S, s in sheets: o.write(struct.pack('<IIII', S, *map(len, s)) + b''.join(s))
        for m, L in models:
            o.write(m.encode().ljust(16, b'\0'))
            for nu, ni, u, i in L: o.write(struct.pack('<IIII', nu, ni, len(u), len(i)) + u + i)
    say('PACKED', len(sheets), 'sheets', sum(len(x) for _, s in sheets for x in s) // 1024, 'KB,', len(models), 'models', sum(len(u) + len(i) for _, L in models for _, _, u, i in L) // 1024, 'KB, together', os.path.getsize(f) // 1024, 'KB')
