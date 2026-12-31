# pack.py - puts everything the other scripts made (obj/bake/*.npz) into assets/models.pak, which goes into the exe. Little-endian:
#   "LWM2", sheets, models | per sheet: size, bytes of the color picture, bytes of the gray one, both JPEG; the gray one is five pictures on top of each other:
#   normal x, normal y, roughness, metal, the owner's mask | per model: 16 letters of name, 3 levels: points, corners, then points (24 bytes each) and corners (u16)
import struct
from kit import *
ORDER = ['soldier_h', 'soldier_v', 'soldier_a', 'hands', 'rifles', 'arms', 'bigs', 'extras', 'packs', 'wheels', 'tank', 'buggy', 'ship', 'apc', 'camp']

def jpeg(a, q, gray=False):
    im = image('p', a[::-1] if a.ndim == 3 else np.repeat(a[::-1, :, None], 3, 2)); sc = bpy.context.scene; sc.render.image_settings.file_format = 'JPEG'; sc.render.image_settings.color_mode = 'BW' if gray else 'RGB'; sc.render.image_settings.quality = q; sc.view_settings.view_transform = 'Raw' if gray else 'Standard'; sc.view_settings.look = 'None'
    f = os.path.join(ROOT, 'obj', 'pack_tmp.jpg'); im.filepath_raw = f; im.file_format = 'JPEG'; im.save(filepath=f, quality=q); bpy.data.images.remove(im); return open(f, 'rb').read()
def make(_):
    sheets, models = [], []
    for n in ORDER:
        f = os.path.join(OUT, n + '.npz')
        if not os.path.exists(f): raise Exception('not made yet: ' + n)
        z = np.load(f); base = len(sheets)
        for t in z['tex']:                     # the first row is v = 0, which is also the picture's top row
            t = t.astype(F4) / 255; rgb = jpeg(t[..., :3], 88); g = jpeg(np.concatenate([t[..., i] for i in (4, 5, 6, 7, 3)], 0), 86, True); sheets.append((t.shape[0], rgb, g)); say(n, t.shape[0], len(rgb) // 1024, 'and', len(g) // 1024, 'KB')
        for m in z['names']:
            L = []
            for i in range(3):
                v = z[f'{m}_{i}'].copy(); b = v['m'] == 100; v['c'][b, 3] += base; u, idx = np.unique(v.view('V24'), return_inverse=True)
                if len(u) > 65535: raise Exception(f'{m}: too many points')
                L.append((u, idx.reshape(-1).astype('<u2')))
            models.append((str(m), L))
    f = os.path.join(ROOT, 'assets', 'models.pak')
    with open(f, 'wb') as o:
        o.write(b'LWM2' + struct.pack('<II', len(sheets), len(models)))
        for S, a, b in sheets: o.write(struct.pack('<III', S, len(a), len(b)) + a + b)
        for m, L in models:
            o.write(m.encode().ljust(16, b'\0'))
            for u, i in L: o.write(struct.pack('<II', len(u), len(i)) + u.tobytes() + i.tobytes())
    say('PACKED', len(sheets), 'sheets,', len(models), 'models,', os.path.getsize(f) // 1024, 'KB')
