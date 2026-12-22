# Lists the item pictures that run into the edge of their cell, worst first:   blender -b -P tools/edges.py
# A pixel or two is a tip that just fits, a long run means something got cut off.
import bpy, os
import numpy as np
ART = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'art'); found = {}
for f in sorted(os.listdir(ART)):
    if not f.startswith('l_'): continue
    im = bpy.data.images.load(os.path.join(ART, f)); w, h = im.size; a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a); a = a.reshape(h, w, 4)[::-1, :, 3] > .5; bpy.data.images.remove(im)
    n = {'top': a[0].sum(), 'bottom': a[-1].sum(), 'left': a[:, 0].sum(), 'right': a[:, -1].sum()}
    if max(n.values()) > 0: found.setdefault(f.split('_')[1], []).append((int(max(n.values())), f[:-4].split('_', 2)[2], ' '.join(f'{k} {v}' for k, v in n.items() if v)))
for g, l in found.items(): print(f'EDGE {g} ({len(l)}):', '; '.join(f'{n} [{e}]' for _, n, e in sorted(l, reverse=True)))
