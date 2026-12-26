# A look at every family of finds in the colors of the first species in its list. export.req "kinds" through build.bat; writes test_results\kinds_*.png.
import os, traceback
import numpy as np
import styles as st, wii as W, kinds as K
from styles import C, hexc, T, R, S
from mathutils import Vector
import bpy
ROOT = st.ROOT; NX = 10
def first():
    """the colors of one species for every family"""
    o = {}; d = os.path.join(ROOT, 'data', 'kinds')
    for f in sorted(os.listdir(d)):
        if f == 'FORMAT.txt': continue
        for l in open(os.path.join(d, f), encoding='ascii'):
            q = l.rstrip('\n').split('|')
            if len(q) == 9 and l[0] != '#': o.setdefault(q[1], []).append(q[2].split())
    return {k: v[len(v) // 3] for k, v in o.items()}
def main():
    col = first(); names = K.names(); bad = 0; missing = [k for k in col if k not in names]; print('PACK families', len(names), 'without a model:', missing, 'never used:', [n for n in names if n not in col])
    keep = {n: C[n] for n in K.MASK.values()}; good = []
    for n in names:
        st.B = W.Bag()
        try: K.FAMS[n](); B = st.B; good.append(n); nv = sum(len(f) for f in B.f); print('PACK family %-14s %6d corners' % (n, nv))
        except Exception: bad += 1; print('PACK BROKEN', n, traceback.format_exc().strip().split('\n')[-1], [l.strip() for l in traceback.format_exc().split('\n') if 'kinds.py' in l][-1:])
    cam = Vector((0, -8, 4.4)).normalized(); right = Vector((1, 0, 0)); cu = right.cross(-cam).normalized() * -1; cu = cu if cu.z > 0 else -cu; page = NX * 6
    for g in range(0, len(good), page):
        sc = st.reset(); st.B = W.Bag(); part = good[g:g + page]
        for i, n in enumerate(part):
            abc = [hexc(h) for h in col.get(n, ['cccccc'] * 3)]
            for (l, kd), k in K.MASK.items(): C[k] = abc['ABC'.index(l)] * (1 + 1e-5 * (int(k[2:]) + 1))
            B0 = st.B; st.B = W.Bag(); M = R(-26); st.B.push(M); K.FAMS[n](); V = np.concatenate(st.B.v); a = V @ np.array(right); b = V @ np.array(cu); k = .86 / max(np.ptp(a), np.ptp(b)); c = right * ((i % NX + .5) - NX / 2 - k * (a.max() + a.min()) / 2) + cu * (3 - (i // NX + .5) - k * (b.max() + b.min()) / 2)
            st.B = B0; st.B.push(T(*c) @ S(k) @ M); K.FAMS[n](); st.B.pop()
        C.update(keep); ob = W.ORIG['mesh']('sheet'); me = ob.data
        m = bpy.data.materials.new('m'); m.use_nodes = True; nt = m.node_tree; bs = nt.nodes['Principled BSDF']; at = nt.nodes.new('ShaderNodeAttribute'); at.attribute_name = me.color_attributes[0].name if len(me.color_attributes) else 'col'; nt.links.new(at.outputs['Color'], bs.inputs['Base Color']); bs.inputs['Roughness'].default_value = .4; me.materials.clear(); me.materials.append(m)
        me.polygons.foreach_set('material_index', np.zeros(len(me.polygons), np.int32)); st.lights(sc, sun=3.6, amb=.95, col=(1, .95, .85), sky=(.8, .9, 1), rot=(47, 0, -40), ang=4); cd = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', cd); sc.collection.objects.link(o); sc.camera = o; cd.type = 'ORTHO'; cd.ortho_scale = NX; o.location = cam * 30; o.rotation_euler = (-cam).to_track_quat('-Z', 'Y').to_euler(); cd.clip_end = 100
        sc.render.resolution_x = 1800; sc.render.resolution_y = 1080; sc.render.resolution_percentage = 100; a = st.shoot(sc, 'kinds', 32, False); al = np.clip(a[..., 3:], 0, 1); im = np.clip(st.enc(a[..., :3]), 0, 1) * al + np.array([.86, .9, .92]) * (1 - al); px = np.ones((1080, 1800, 4), np.float32); px[..., :3] = im
        b = bpy.data.images.new('o', 1800, 1080); b.colorspace_settings.name = 'sRGB'; b.pixels.foreach_set(px[::-1].ravel()); b.file_format = 'PNG'; b.filepath_raw = os.path.join(ROOT, 'test_results', 'kinds_%d.png' % (g // page)); b.save(); print('PACK sheet', g // page, ', '.join(part))
    print('PACK broken families:', bad)
