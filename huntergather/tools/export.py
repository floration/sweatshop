# Builds data\pack.bin for the game: models, the island, textures, icons, sky. Same meshes and textures as style 2F.
# export.req through build.bat: "all", or "keep" to leave the pictures (textures, icons, sky) as they are.
import bpy, sys, os, math, random, struct
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as st, wii as W, items as I, museum as Mu, rooms as Ro, items2 as I2, places as Pl
from styles import C, hexc, hx, mix, sst, fbm, enc, blur, T, R, S, curve
from mathutils import Vector
from mathutils.bvhtree import BVHTree
pi = math.pi; ROOT = st.ROOT; DATA = os.path.join(ROOT, 'data'); os.makedirs(DATA, exist_ok=True); KEEP = 'keep' in sys.argv; WL = -.35
ball, box, tube, lathe, prism, at = st.ball, st.box, W.tube, W.lathe, st.prism, I.at
REAL_MATERIAL = W.material

# a few more colors and textures than the picture had
def d_clay(): h = W.tf(9, 9, 201, 5); return W.g3((.86 + .16 * W.tf(5, 5, 206, 3)) * W.relief(W.tblur(h, 1), 1.6, 2))
def d_boards():  # floor boards, long ones lying along x
    N = W.N; y = np.arange(N)[:, None] / N * 6; r = y.astype(int) % 6; x = np.arange(N)[None] / N; off = np.random.default_rng(5).random(6)[r]; e = np.abs(((x + off) % 1) - .5) * 2; i = y % 1; tint = np.random.default_rng(6).random((6, 2))[r, ((x + off) % 1 > .5).astype(int)]
    return W.d_wood() * (.84 + .3 * tint)[..., None] * (1 - .55 * np.exp(-(np.minimum(i, 1 - i) / .018) ** 2))[..., None]
W.d_clay = d_clay; W.d_boards = d_boards
C.update({k: hexc(v) for k, v in dict(inwall='e9e2cf', inwall2='6f9a94', floor='c08a58', carpet='b23a34', shirt='5b8fc4', shirt2='d98a9c', skirt='4f6f9a', apron='f4ead2', tan='c98d64', dskin='8a5a3c', blond='d9a84a', gray='8f8c88', capg='4c9a6a', palm='6aa83a', trunk='a9825c', awn='d9483a', awnw='fbf4e6', brass='d9b04a', slot='2c2a2e', ropec='d8c49a', board='a8794c', petalb='7f8fe8', dirt2='6a4a2e', fishy='1d5570', stem='6cb83a', stem2='8bd04a', typha='7d4a26').items()}); I.kind('typha', 'soft', .5, 'box', .05)
I.kind('star star2 clay clay2 clay3', 'clay', .7, 'box', .12); I.kind('inwall', 'plaster', 3.2, 'box', 0); I.kind('inwall2', 'wood', 1.4, 'box', .15); I.kind('stem stem2', 'soft', .5, 'box', 0); I.kind('floor', 'boards', 2.6, 'box', .25); I.kind('carpet shirt shirt2 skirt apron awn awnw capg', 'cloth', 1.1, 'box', 0); I.kind('tan dskin', 'soft', .8, 'box', .1); I.kind('blond gray hair', 'bark', .45, 'box', .1); I.kind('palm', 'leaf', 1., 'box', 0); I.kind('trunk', 'bark', .8, 'uv', 0); I.kind('brass', 'soft', .4, 'box', .85); I.kind('board ropec', 'planks', 1.05, 'uv', 0); I.kind('petalb pink', 'soft', .5, 'box', 0); I.kind('dirt2', 'rock', .8, 'box', 0)
I2.add()
import kinds as K, halls as Ha, gallery as Ga, ships as Se, palms as Pa, hands as Hd, island as Is, alien as Al, greens as Gr, dress as Dr, dress2 as Dr2
W.KEYS = list(C)
import palette as Pal
Pal.PICK.update(Al.PICK); Pal.PICK.update(Gr.PICK); Pal.PICK.update(Dr.PICK); Pal.ready(); W.TINT = lambda n, a: a if n in ('gem', 'glass', 'plaster') else Pal.neutral(a)
if 'pal' in sys.argv: Pal.table(os.path.join(ROOT, 'test_results', 'palette.png')); bpy.ops.wm.quit_blender(); os._exit(0)
if 'kinds' in sys.argv: import kindshot; kindshot.main(); bpy.ops.wm.quit_blender(); os._exit(0)
W.material = lambda k: None
FULL = ['grass', 'path', 'sand', 'soil', 'water', 'leafcard']
DET = ['soft', 'leaf', 'bark', 'wood', 'planks', 'shingle', 'stone', 'blocks', 'plaster', 'cloth', 'straw', 'leather', 'rock', 'isle', 'scales', 'wing', 'gem', 'shell', 'glass', 'clay', 'boards']
LAYER = {n: i for i, n in enumerate(FULL + DET)}

# ------------------------------------------------------------------ mesh out of Blender: triangles with everything the game wants
def grab(me, uv, cols, layer, mode, gloss, drop=None, nrm=None):
    me.calc_loop_triangles(); nt = len(me.loop_triangles); lt = np.empty(nt * 3, int); me.loop_triangles.foreach_get('loops', lt); pi_ = np.empty(nt, int); me.loop_triangles.foreach_get('polygon_index', pi_)
    li = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', li); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    if nrm is None: nrm = np.empty(len(me.loops) * 3); me.corner_normals.foreach_get('vector', nrm); nrm = nrm.reshape(-1, 3)
    if drop is not None: k = ~drop[pi_]; lt = lt.reshape(-1, 3)[k].ravel(); pi_ = pi_[k]
    f = np.repeat(pi_, 3); return dict(p=co[li[lt]], n=nrm[lt], uv=uv[lt], c=cols[f], m=np.stack([layer[f], mode[f], gloss[f]], 1))
def bvh_of(p, ground):
    v = p.tolist(); f = np.arange(len(p)).reshape(-1, 3).tolist()
    if ground: n = len(v); v += [[-60, -60, -.004], [60, -60, -.004], [60, 60, -.004], [-60, 60, -.004]]; f += [[n, n + 1, n + 2], [n, n + 2, n + 3]]
    return BVHTree.FromPolygons(v, f, all_triangles=True)
DIRS = None
def occl(tree, P, N, dist, rays=28):
    """how much of the sky each point sees"""
    global DIRS
    if DIRS is None: g = np.random.default_rng(3); i = np.arange(64) + .5; r = np.sqrt((i * .618034) % 1); a = i * 2.39996; DIRS = np.stack([r * np.cos(a), r * np.sin(a), np.sqrt(1 - r * r)], 1)
    out = np.empty(len(P)); D = DIRS[:rays]; up = np.where(np.abs(N[:, 2:]) > .9, [[1., 0, 0]], [[0, 0, 1.]]); t = np.cross(up, N); t /= np.maximum(np.linalg.norm(t, axis=1), 1e-9)[:, None]; b = np.cross(N, t); cast = tree.ray_cast
    for k in range(len(P)):
        d = D[:, :1] * t[k] + D[:, 1:2] * b[k] + D[:, 2:] * N[k]; o = Vector(P[k] + N[k] * .012); h = 0.
        for q in d.tolist():
            s = cast(o, q, dist)[3]
            if s is not None: h += 1 - s / dist
        out[k] = 1 - h / rays
    return out
def occl_clean(tree, P, N, dist, pos, tri):
    """the same for bodies. A corner that lies inside another part (the face under an eye, the chin in the beard) sees nothing and would smear a dark patch over the
    skin around it, so it takes the light of its neighbors instead; then everything is smoothed a little. pos: which corners are in the same place, tri: the triangles between those places"""
    o = occl(tree, P, N, dist, 48); D = DIRS[:48]; up = np.where(np.abs(N[:, 2:]) > .9, [[1., 0, 0]], [[0, 0, 1.]]); t = np.cross(up, N); t /= np.maximum(np.linalg.norm(t, axis=1), 1e-9)[:, None]; b = np.cross(N, t); inside = np.zeros(len(P), bool)
    for k in range(len(P)):
        p = Vector(P[k] + N[k] * .002); q = (D[::3, :1] * t[k] + D[::3, 1:2] * b[k] + D[::3, 2:] * N[k]).tolist(); back = 0
        for r in q: h = tree.ray_cast(p, r, .8); back += h[1] is not None and h[1].dot(Vector(r)) > 0
        inside[k] = back > .6 * len(q)
    n = int(tri.max()) + 1; e = np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]]); e = np.concatenate([e, e[:, ::-1]]); e = np.unique(e, axis=0); e = e[e[:, 0] != e[:, 1]]
    good = np.bincount(pos, ~inside, n); v = np.bincount(pos, o * ~inside, n) / np.maximum(good, 1); ok = good > 0
    for _ in range(60):
        if ok.all(): break
        w = np.bincount(e[:, 0], ok[e[:, 1]], n); s = np.bincount(e[:, 0], v[e[:, 1]] * ok[e[:, 1]], n); new = ~ok & (w > 0)
        if not new.any(): break
        v[new] = s[new] / w[new]; ok |= new
    v[~ok] = 1; w = np.bincount(e[:, 0], None, n); has = w > 0
    for _ in range(3): s = np.bincount(e[:, 0], v[e[:, 1]], n); v[has] = v[has] * .5 + s[has] / w[has] * .5
    print('PACK   of %d corners %d are inside something' % (len(P), inside.sum())); return v
TREES = ('tree', 'pine', 'bush', 'palm', 'jtree', 'swtree')      # the same names are in Pack::open (src\pack.h): of these the game only draws the outside
def is_tree(name): return any(name == t or name[:-1] == t for t in TREES) or name == 'treebare'
def outside(tree, a, name):
    """for the trees: turns triangles that look inward around, and leaves out the parts of the crown that lie inside another part of the crown.
    A point in front of a triangle is inside something when a ray from there leaves more surfaces than it enters. Holes in the models fool some rays, so nine of them vote"""
    P = a['p'].reshape(-1, 3, 3); fn = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); fn /= np.maximum(np.linalg.norm(fn, axis=1), 1e-12)[:, None]; g = np.random.default_rng(8); D = g.normal(0, 1, (9, 3)); D /= np.linalg.norm(D, axis=1)[:, None]; D = [Vector(d) for d in D]
    def around(p):
        votes = []
        for d in D:
            o = Vector(p); w = 0
            for _ in range(60):
                h = tree.ray_cast(o, d)
                if h[0] is None: break
                w += 1 if h[1].dot(d) > 0 else -1; o = h[0] + d * 1e-4
            votes.append(w)
        return float(np.median(votes))
    ctr = P.mean(1); front = np.array([around(p) for p in ctr + fn * .003]); turned = front < 0
    leaf = np.min([np.abs(a['c'][::3] - np.array(C[k][:3])).sum(1) for k in ('leaf', 'leaf2', 'pine')], axis=0) < 1e-4; deep = leaf & (front > 0)
    for i in np.where(deep)[0]: deep[i] = all(around(q + fn[i] * .003) > 0 for q in P[i] * .98 + ctr[i] * .02)      # one that is only partly inside stays
    for k in a: v = a[k].reshape(len(P), 3, *a[k].shape[1:]).copy(); v[turned] = v[turned][:, ::-1]; a[k] = v[~deep].reshape(-1, *a[k].shape[1:])
    t = np.repeat(turned[~deep], 3); a['n'] = np.where(t[:, None], -a['n'], a['n']); print('PACK   %s: %d of %d triangles were inside the crown, %d looked inward' % (name, deep.sum(), len(P), turned.sum())); return a
MODELS = {}; SOLID = {}
def is_mask(q): return (q.min(1) < 5e-4) & (q.max(1) > .3)
def model(name, fn, cards=False, ground=True, stand=False, ao=2.0, scale=1., body=False):
    st.B = W.Bag()
    if scale != 1: st.B.push(S(scale))
    fn(); B = st.B; ob = W.ORIG['mesh'](name); me = ob.data; cc = np.array(B.c); lib = np.array([C[k] for k in W.KEYS]); u, inv = np.unique(np.round(cc[:, :3], 6), axis=0, return_inverse=True); kk = [W.KEYS[int(np.argmin(np.abs(lib - q).sum(1)))] for q in u]
    if name.startswith('f_'):  # a family: the areas are pure red, green and blue, the game paints them. Mixed ones keep how much of each they have and take the texture of an area next to them
        mk = list(K.MASK.values()); ml = np.array([C[k] for k in mk]); near = [int(np.argmin(np.abs(ml - q).sum(1))) for q in u]; exact = [np.abs(ml[j] - q).max() < 4e-4 for j, q in zip(near, u)]; used = {mk[j][1]: mk[j] for j, e in zip(near, exact) if e}
        for i, q in enumerate(u):
            if exact[i]: kk[i] = mk[near[i]]
            elif is_mask(q[None])[0]: kk[i] = used.get('ABC'[int(np.argmax(q))], 'k' + 'ABC'[int(np.argmax(q))] + '0')
        snap = np.array(exact)[inv.ravel()]; cc[snap, :3] = np.round(cc[snap, :3])
    info = [W.KIND.get(k, ('soft', 1, 'box', 0)) for k in kk]; inv = inv.ravel(); layer = np.array([LAYER[q[0]] for q in info])[inv]; mode = np.array([1 if q[2] == 'box' else 0 for q in info])[inv]; gloss = np.array([q[3] * 255 for q in info])[inv]; size = np.array([1 / q[1] for q in info])[inv]
    cnt = np.array([len(f) for f in B.f]); fl = np.repeat(np.arange(len(cnt)), cnt); uv = np.array([x for f in B.uv for x in f], float); uv = np.where((mode[fl] == 1)[:, None], np.stack([size[fl], size[fl] * 0], 1), uv)
    drop = None; cob = None
    if cards: cob = W.cards(ob); drop = np.abs(cc[:, :3] - C['apple']).sum(1) < 1e-4
    a = grab(me, uv, cc[:, :3], layer, mode, gloss, drop); a['c'] = fn.paint(a['p']) if hasattr(fn, 'paint') else a['c'] * fn.shade(a['p'])[:, None] if hasattr(fn, 'shade') else a['c']; tree = bvh_of(a['p'], ground); SOLID[name] = a['p']
    if is_tree(name): a = outside(bvh_of(a['p'], False), a, name)
    if cob:
        m = cob.data; n = len(m.polygons); u2 = np.empty(n * 8); m.uv_layers[0].data.foreach_get('uv', u2); c2 = np.empty(n * 16); m.attributes['col'].data.foreach_get('color', c2); s2 = np.empty(n * 12); m.attributes['sn'].data.foreach_get('vector', s2); s2 = s2.reshape(-1, 3)
        q = grab(m, u2.reshape(-1, 2), c2.reshape(-1, 4, 4)[:, 0, :3], np.full(n, LAYER['leafcard']), np.full(n, 2), np.zeros(n), None, s2); ctr = q['p'].reshape(-1, 6, 3).mean(1); see = occl(tree, ctr, q['n'].reshape(-1, 6, 3)[:, 0], .6, 12) > .42; k = np.repeat(see, 6); q = {j: v[k] for j, v in q.items()}; a = {j: np.concatenate([a[j], q[j]]) for j in a}
    if stand: lo = a['p'].min(0); hi = a['p'].max(0); off = np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]]); a['p'] = a['p'] - off; tree = bvh_of(a['p'][a['m'][:, 1] < 2], ground)
    # same corners share one vertex, in the order they are first used
    pk = np.round(np.concatenate([a['p'] * 4096, a['n'] * 100, a['uv'] * 2048, a['c'] * 1020, a['m']], 1)).astype(np.int64); _, first, iv = np.unique(pk, axis=0, return_index=True, return_inverse=True); iv = iv.ravel(); order = np.argsort(first); rank = np.empty_like(order); rank[order] = np.arange(len(order)); idx = rank[iv]; f = first[order]; p, n, uvv, c, m = (a[k][f] for k in ('p', 'n', 'uv', 'c', 'm'))
    n = n / np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; pn = np.round(np.concatenate([p * 512, n * 16], 1)).astype(int); _, fi, ii = np.unique(pn, axis=0, return_index=True, return_inverse=True); o = occl(tree, p[fi], n[fi], ao, 24)[ii.ravel()] if ao and not body else np.ones(len(p))
    if body: _, pi_ = np.unique(np.round(p * 4096).astype(int), axis=0, return_inverse=True); pi_ = pi_.ravel(); o = occl_clean(tree, p[fi], n[fi], ao, pi_[fi], pi_[idx.reshape(-1, 3)])[pi_]
    face = body and name.endswith('_head')      # heads take no shadow from their own hat (world.frag, by the normal's w), and hats, eyes and noses darken the skin only a little: on a face both look like dirt
    if face: sk = np.min([np.abs(c - np.array(C[k][:3])).sum(1) for k in ('skin', 'tan', 'dskin', 'alskin')], axis=0) < 4e-3; print('PACK   %s: %d corners of skin, the darkest %.2f' % (name, sk.sum(), o[sk].min() if sk.any() else 1)); o = np.where(sk, 1 - (1 - np.clip(o, 0, 1)) * .3, o)
    v = np.zeros(len(p), dtype=[('p', '<f4', 3), ('n', 'i1', 4), ('uv', '<f4', 2), ('c', 'u1', 4), ('m', 'u1', 4)]); g = np.stack([p[:, 0], p[:, 2], -p[:, 1]], 1); v['p'] = g; v['n'][:, :3] = np.round(np.stack([n[:, 0], n[:, 2], -n[:, 1]], 1) * 127); v['n'][:, 3] = 127 if face else 0; v['uv'] = uvv; pc = c if hasattr(fn, 'paint') else c.copy(); own = ~is_mask(c) if name.startswith('f_') else np.ones(len(c), bool)
    if not hasattr(fn, 'paint') and own.any(): pc[own] = Pal.of(c[own], name)      # the palms are painted with the palette already
    v['c'][:, :3] = np.round(enc(pc) * 255); v['c'][:, 3] = np.where(is_mask(c), 0, 255) if name.startswith('f_') else 255;v['m'][:, :3] = m; v['m'][:, 3] = np.round(np.clip(o, 0, 1) * 255)
    lo = g.min(0); hi = g.max(0); ctr = (lo + hi) / 2; assert len(p) < 65536, name; MODELS[name] = dict(v=v, i=idx.astype(np.uint16), b=(*ctr, float(np.linalg.norm(g - ctr, axis=1).max()), *lo, *hi)); bpy.data.objects.remove(ob); cob and bpy.data.objects.remove(cob); print('PACK model %-12s %6d vertices %6d triangles' % (name, len(p), len(idx) // 3))

# ------------------------------------------------------------------ the island. x to the east, y to the north
POND = (17., -4., 6., 3.8); ISLE = (128., -8.); QUARTER = (6.5, 56.)      # the green in the middle of the new quarter, where the houses of those stand who move here
def coast(x, y):
    a = np.arctan2(y * 1.3, x + 5); d1 = (1 - np.hypot((x + 5) / 47, y / 36) + .05 * np.sin(3 * a + 1) + .035 * np.sin(5 * a + 2.3) + .015 * np.sin(11 * a)) * 36 + 11 * np.exp(-((x - 35) ** 2 + (y - 25) ** 2) / 50)      # and the point in the north east, for the lighthouse
    a = np.arctan2(y - 57, x - 6); d3 = (1 - np.hypot((x - 6) / 40, (y - 57) / 32) + .035 * np.sin(3 * a + 1) + .03 * np.sin(5 * a + .4) + .012 * np.sin(11 * a)) * 32; d1 = .5 * (d1 + d3 + np.sqrt((d1 - d3) ** 2 + 9))      # the land in the north
    a = np.arctan2(y - ISLE[1], x - ISLE[0]); d2 = (1 - np.hypot((x - ISLE[0]) / 39, (y - ISLE[1]) / 35) + .06 * np.sin(3 * a + .5) + .04 * np.sin(5 * a) + .015 * np.sin(11 * a)) * 35 - 13 * np.exp(-((x - 133) ** 2 + (y + 44) ** 2) / 130); return np.maximum(d1, d2)
LOTS = []      # x, y, and which way the door looks: eight houses round the loop
for q_ in (5, 38, 70, 110, 146, 184, 226, 314): a_ = math.radians(q_); x_, y_ = QUARTER[0] + 26.2 * math.cos(a_), QUARTER[1] + 21.2 * math.sin(a_); u_, v_ = math.cos(a_) / 20, math.sin(a_) / 15; LOTS.append((x_, y_, math.degrees(math.atan2(-u_, v_))))
def pondr(x, y): a = np.arctan2(y - POND[1], x - POND[0]); return np.hypot((x - POND[0]) / POND[2], (y - POND[1]) / POND[3]) * (1 + .05 * np.sin(3 * a + .7))
HOUSE = (33.5, 23.2); HUT = (-18.5, -18.4); CHEST = (-36.4, 10.4); WEST = (-30.4, -4.); LOOK = (-36.2, .4); NEST = (-5., 21.2)      # the lighthouse, Skip's hut, the chest, the top of the hill, the gull's tree
FLAT = [(0, 13.5, 7.5, 6.5, .52), (13.5, 8, 4, 3, .5), (-15, 11, 4.2, 3.6, .55), (30, 9, 4, 3.4, .5), (128, -2, 9, 7, .95), (-24.6, 17.4, 4.8, 3.3, .9), *[(a, b, 3.3, 3.0, .55) for a, b, c in LOTS], (*HOUSE, 4.2, 4., 2.9), (*HUT, 4.0, 3.6, .55), (*LOOK, 3.2, 2.8, 6.2), (*CHEST, 2.6, 2.4, 3.6)]
def hillr(x, y): return np.hypot((x + 37) / 13, (y - 1) / 12) * (1 + .05 * np.sin(3 * np.arctan2(y - 1, x + 37) + .6))      # 1: about its foot
def land(x, y):
    x = np.asarray(x, float); y = np.asarray(y, float); d = coast(x, y); h = np.interp(d, [-16, -8, -3, 0, 2.5, 5, 8, 100], [-3.4, -2.6, -1.3, -.37, .0, .26, .5, .5]); inl = sst(5, 12, d)
    h = h + inl * (.16 * np.sin(x * .24 + 1) * np.cos(y * .27) + .07 * np.sin(x * .61 + y * .4)) + inl * (3.4 * np.exp(-((x + 25) ** 2 / 70 + (y - 20) ** 2 / 26)) + 1.5 * np.exp(-((x - 20) ** 2 / 60 + (y - 21) ** 2 / 20))) + sst(2.3, 6.3, d) * (5.7 * sst(1.18, .36, hillr(x, y)) + 2.4 * np.exp(-((x - 33.5) ** 2 / 60 + (y - 23.5) ** 2 / 46))) + inl * (4.6 * np.exp(-((x - 146) ** 2 / 110 + (y - 8) ** 2 / 90)) + 2.0 * np.exp(-((x - 112) ** 2 / 90 + (y - 12) ** 2 / 50)) + 1.6 * np.exp(-((x - 37) ** 2 / 60 + (y - 66) ** 2 / 90)) + 1.2 * np.exp(-((x - 8) ** 2 / 40 + (y - 80) ** 2 / 14)))
    for cx, cy, rx, ry, z in FLAT: e = np.hypot((x - cx) / rx, (y - cy) / ry); h = h + (z - h) * sst(1.35, .9, e)
    e = pondr(x, y); h = h + (.08 - h) * sst(1.75, 1.12, e); return h - 1.15 * np.clip((1.14 - e) / .5, 0, 1) ** 1.1
# the paths that climb: up the hill, down to the quarry, along the north, to the lighthouse. The ground is cut and filled along them, so they rise evenly
TRAILS = [[(-9, -9.5), (-17, -10.2), (-23, -12.2), (-29, -13), (-34.5, -11.8), (-38.6, -8.4), (-40.2, -4.4), (-38.6, -1.6), (LOOK[0] + .6, LOOK[1])], [(LOOK[0] + .6, LOOK[1]), (-33, 3.6), (-29.4, 7.4), (-26.2, 10.6), (-23.4, 14)],
          [(-21, 9.6), (-17.6, 16), (-11, 20.6), (-3, 24.4), (6, 25), (14, 23.6), (21, 20.6), (27, 19.4)], [(22, 4), (20.8, 9), (22, 14.6), (27, 19.4), (HOUSE[0] - 1.9, HOUSE[1] - 1.9)]]
def rise(q):
    P = np.array([p[:2] for p in curve([(a, b, 0) for a, b in q], 14)]); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(P, axis=0).T))]); u = np.arange(0, s[-1] + .3, .6); P = np.stack([np.interp(u, s, P[:, k]) for k in (0, 1)], 1); z = land(P[:, 0], P[:, 1]); k = np.exp(-(np.arange(-15, 16) * .6 / 3.) ** 2 / 2); k /= k.sum(); z = np.convolve(np.pad(z, 15, mode='edge'), k, 'valid')
    print('PACK trail %3.0f m long, from %.1f up to %.1f, steepest %.2f' % (u[-1], z[0], z.max(), np.abs(np.diff(z)).max() / .6)); return np.column_stack([P, z])
CLIMB = np.concatenate([rise(q) for q in TRAILS])
def height(x, y):
    x = np.asarray(x, float); y = np.asarray(y, float); h = land(x, y); X = x.ravel(); Y = y.ravel(); near = np.empty(len(X)); z = np.empty(len(X))
    for k in range(0, len(X), 4096): q = (X[k:k + 4096, None] - CLIMB[:, 0]) ** 2 + (Y[k:k + 4096, None] - CLIMB[:, 1]) ** 2; near[k:k + 4096] = np.sqrt(q.min(1)); w = np.exp(-q / 1.1) + 1e-30; z[k:k + 4096] = (w * CLIMB[:, 2]).sum(1) / w.sum(1)
    return h + (z.reshape(x.shape) - h) * sst(2.7, 1.2, near).reshape(x.shape)
def steep(x, y): return np.hypot(height(x + .4, y) - height(x - .4, y), height(x, y + .4) - height(x, y - .4)) / .8
def shore(y, side, lo, hi):  # where a line going out to sea leaves the dry sand
    xs = np.linspace(lo, hi, 800); h = height(xs, np.full(800, y)); k = np.where(h > -.02)[0]; return float(xs[k[-1] if side > 0 else k[0]])
DOCK1 = shore(-9., 1, 20, 50); DOCK2 = shore(-8., -1, 76, 128)
q_ = np.linspace(75, 98, 800); NORTH = float(q_[np.where(height(np.full(800, 5.), q_) > -.02)[0][-1]])      # the beach in the north
PUNTX = 13.2; q_ = np.linspace(-24, -44, 800); PUNTY = float(q_[np.where(height(np.full(800, PUNTX), q_) > -.02)[0][-1]])      # the pier on the south beach, where the swamp boat waits
# every path meets another one or ends at a door, a pier or a beach. One can walk all the way round without turning back
LOOP = [(QUARTER[0] + 20 * math.cos(a), QUARTER[1] + 15 * math.sin(a)) for a in np.arange(-3, 9) * pi / 6]
PATHS = [[(0, 9), (0, 5), (1, 1), (.5, -4), (-1, -10), (-1, -17), (-.6, -25), (-1, -31.5), (-.8, -33.6)], [(1, 2), (6, 3.6), (10, 4.4), (14, 4.6), (22, 4), (27, 1), (29, -5), (32, -8.6), (DOCK1 + .5, -9)], [(0, 4), (-6, 4), (-12, 5.6), (-15, 7.2), (-15.5, 8.4)], [(-10, 5), (-17, 5), (-21, 9), (-23, 14), (-24.4, 18.6)], [(22, 4), (26, 4.4), (28.3, 5.4), (28.7, 7.2)], [(-1, -8), (-9, -9.5)], [(DOCK2 - .5, -8), (102, -8.4), (114, -6), (121, -4)],
         [(114, -6), (117, -19), (130, -27), (146, -21), (152, -6), (145, 8), (131, 13), (119, 8), (114, -6)], [(145, 8), (147, 15)], LOOP + LOOP[:1], [(-3, 24.4), (-3.4, 32), (1, 37.6), (6.5, 41)], [(6.5, 41), (6.5, 53)], [(6.5, 59), (6.5, 71)], [(6.5, 71), (5.6, 78), (5, NORTH - 1.4)],
         [(-1, -19.5), (5, -20.6), (11.5, -19.6), (18.5, -17), (24.5, -13.4), (29, -9.6), (32, -8.6)], [(-1, -20.5), (-8, -22), (-14, -24.6), (-17.4, -28), (-18, -32.4)], [(-14, -24.6), (-19.6, -22.8), (-25, -19), (-25.6, -15), (-23, -12.2)], [(-19.6, -22.8), (-19.4, -20.6)],
         [(11.5, -19.6), (12.5, -22.6), (PUNTX, -26.5), (PUNTX, PUNTY + .8)], [(18.5, -17), (21.6, -19.2), (24, -22.6)], [(-23.4, 14), (-30, 16.4), (-32.6, 20.5), (-33, 24.5), (-32, 27.4)]] + TRAILS      # the last three go to the beaches where Cliff, Sandy and Pearl skip stones
SEEN = np.concatenate([Pl.line(q) for q in PATHS])
def fields(x, y):
    d = np.concatenate([np.sqrt(((x[k:k + 4096, None] - SEEN[:, 0]) ** 2 + (y[k:k + 4096, None] - SEEN[:, 1]) ** 2).min(1)) for k in range(0, len(x), 4096)])
    w = .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6); h = height(x, y); path = np.maximum(.95 - d, 3.4 - np.hypot(x, y - 5.2) * 1.0) - w * .5
    sand = np.maximum((.17 - h) * 3.2, (1.42 - pondr(x, y)) * 2.2) - w * .4; soil = np.maximum(1 - np.hypot((x + 25) / 7, (y - 19) / 5), 1 - np.hypot((x - 128) / 9, (y + 2) / 7)) * 3 - w
    soil = np.maximum(soil, np.where((x < 200) & (h > .35), np.minimum(1., (steep(x, y) - 1.0) * 3 - w), -9.)); return np.stack([path, sand, soil], 1)      # bare ground where it is too steep for grass
X0, Y0, STEP, NX, NY = -64., -48., .5, 501, 305

# ------------------------------------------------------------------ props
def flat0(): st.height = lambda x, y: 0.; st.PATHS = PATHS
def tree_(leafs, sd, marks):
    def f():
        lathe([(.36, -.1), (.25, .18), (.19, .6), (.18, 1.3), (.24, 1.9)], C['bark'], 16)
        for a in (0, 2.1, 4.2): tube([(0, 0, 1.2), (.4 * math.cos(a), .4 * math.sin(a), 1.9)], [.11, .06], C['bark'], 8)
        for i in range(5): a = i * 1.257 + sd; tube([(.12 * math.cos(a), .12 * math.sin(a), .16), (.34 * math.cos(a), .34 * math.sin(a), .02), (.5 * math.cos(a + .2), .5 * math.sin(a + .2), -.08)], [.1, .07, .03], C['bark'], 8)
        for i, (a, b, c, r) in enumerate([(0, 0, 2.75, 1.0), (.75, .1, 2.3, .78), (-.7, .25, 2.35, .8), (.1, -.7, 2.25, .78), (-.1, .72, 2.4, .74), (.35, -.2, 3.2, .7), (-.42, -.35, 2.95, .66)]): ball((a, b, c), (r, r, r * .88), C[leafs[i in (0, 5, 6)]], 24, .10, 4.2, sd + i)
        for p in marks:
            for k in range(3): ball(p, .06, C['apple'], 8)
    return f
def bare():  # what is left of a leafy tree in winter
    rnd = random.Random(6); lathe([(.36, -.1), (.25, .18), (.19, .6), (.18, 1.3), (.20, 1.6)], C['bark'], 16)
    for i in range(5): a = i * 1.257 + 1; tube([(.12 * math.cos(a), .12 * math.sin(a), .16), (.34 * math.cos(a), .34 * math.sin(a), .02), (.5 * math.cos(a + .2), .5 * math.sin(a + .2), -.08)], [.1, .07, .03], C['bark'], 8)
    def grow(p, d, l, r, n):
        q = p + d * l * .5 + Vector((rnd.uniform(-.06, .06), rnd.uniform(-.06, .06), .03)) * l; e = p + d * l; tube([p - d * r * .6, q, e], [r, r * .82, r * .62], C['bark'], 9 if n > 1 else 6)
        if not n: return
        s = d.orthogonal().normalized(); t = d.cross(s); a0 = rnd.uniform(0, 6.28); m = 3 if n > 1 else 2
        for k in range(m): a = a0 + k * 2 * pi / m + rnd.uniform(-.3, .3); w = rnd.uniform(.45, .75); g = (d + (s * math.cos(a) + t * math.sin(a)) * w + Vector((0, 0, .22))).normalized(); grow(e, g, l * rnd.uniform(.66, .80), r * .62, n - 1)
    for k in range(4): a = k * 1.571 + .4; grow(Vector((0, 0, 1.42 + .07 * k)), Vector((math.cos(a) * .72, math.sin(a) * .72, .70)).normalized(), .82, .105, 3)
    grow(Vector((0, 0, 1.55)), Vector((.05, .02, 1)).normalized(), .74, .13, 3)
FRUIT = [(.55, -1.12, 2.02), (-.62, -1.02, 2.34), (1.36, -.42, 2.42), (-1.36, -.16, 2.18), (.05, -1.30, 2.62)]
def pine(): flat0(); st.pine(0, 0, 1, 0)
def bush(sd): return lambda: st.bush(0, 0, 1, sd)
def museum(): flat0(); st.museum(0, 0)
def cottage(wall, roof): return lambda: (flat0(), st.house(0, 0, 0, C[wall], C[roof]))
def stall():
    box((0, -.35, .46), (3.0, .75, .92), C['wall2'] * .0 + C['wood'], None); box((0, -.38, .96), (3.2, .95, .09), C['wood2']); box((0, -.735, .5), (2.7, .03, .55), C['awnw'])
    for x in (-1.45, 1.45): tube([(x, -.62, 0), (x, -.62, 2.35)], .06, C['wood2'], 10); tube([(x, 1.2, 0), (x, 1.2, 2.75)], .06, C['wood2'], 10)
    n = 8; w = 3.5 / n
    for i in range(n):
        x = -1.75 + i * w; c = C['awn'] if i % 2 == 0 else C['awnw']; V = [(x, -1.15, 2.22), (x + w, -1.15, 2.22), (x + w, 1.3, 2.82), (x, 1.3, 2.82)]; st.B.add(V, [(0, 1, 2, 3)], c, None, False); st.B.add([(a, b, z - .03) for a, b, z in V], [(3, 2, 1, 0)], c, None, False)
        q = [(x + w / 2 - w / 2 * math.cos(a), -1.15, 2.22 - .24 * math.sin(a)) for a in np.linspace(0, pi, 9)]; st.B.add(q, [tuple(range(9))[::-1]], c, None, False); st.B.add([(a, b + .02, z) for a, b, z in q], [tuple(range(9))], c, None, False)
    for x, f, k in ((-1.0, 'apple', 0), (-.42, 'pear', 1)):
        box((x, -.40, 1.05), (.5, .5, .1), C['board'])
        for i in range(9): ball((x - .14 + .14 * (i % 3), -.54 + .14 * (i // 3), 1.14), .075, C[f], 10)
    tube([(-.62, -.66, 2.36), (-.62, -.66, 2.12)], .012, C['black'], 6); st.B.push(T(-.62, -.66, 1.78)); lathe([(.05, .0), (.085, .02), (.085, .04)], C['black'], 8); lathe([(.075, .04), (.10, .16), (.075, .27)], C['lamp'], 8, smooth=False); lathe([(.12, .27), (.03, .35)], C['black'], 8, smooth=False); st.B.pop(); tube([(-1.45, -.62, 2.35), (1.45, -.62, 2.35)], .035, C['wood2'], 8)  # a lantern for the evening
    with at(T(.85, -.35, 1.0)): lathe([(.2, 0), (.2, .05), (.03, .06), (.03, .3)], C['brass'], 18); tube([(-.3, 0, .3), (.3, 0, .3)], .018, C['brass'], 8); [lathe_at(x, C['brass']) for x in (-.28, .28)]
def lathe_at(x, c):
    with at(T(x, 0, .1)): lathe([(.02, 0), (.13, .03), (.14, .06), (.12, .05), (.01, .03)], c, 16)
    for a in (0, 2.1, 4.2): tube([(x, 0, .3), (x + .12 * math.cos(a), .12 * math.sin(a), .15)], .005, c, 4)
def dock(n):
    def f():
        for i in range(n): box((.15 + i * .27, 0, .1), (.24, 1.7, .07), C['wood'] if i % 2 else C['wood'] * .85)
        for px in np.arange(.2, n * .27, 1.5):
            for s in (-1, 1): tube([(px, s * .8, -2.2), (px, s * .8, .42)], .085, C['wood2'], 12); lathe_top(px, s * .8)
    return f
def lathe_top(x, y): ball((x, y, .43), (.095, .095, .04), C['wood'], 12)
def boat():
    n = 21; V = []; k = 9
    for i in range(n): t = -1 + 2 * i / (n - 1); w = .62 * (1 - abs(t) ** 2.6) + .03; V += [(1.55 * t, w * q, (.44 + .18 * t * t) * (abs(q) ** 2.2) - .1) for q in np.linspace(-1, 1, k)]
    F = [(i * k + j, (i + 1) * k + j, (i + 1) * k + j + 1, i * k + j + 1) for i in range(n - 1) for j in range(k - 1)]; st.B.add(V, F, C['door']); st.B.add([(x, y * 1.03, z - .03) for x, y, z in V], [f[::-1] for f in F], C['door'])
    for s in (0, k - 1): tube([V[i * k + s] for i in range(n)], .045, C['wood'], 8)
    for s in (-1, 1): tube([(1.56 * s, 0, -.14), (1.57 * s, 0, .20), (1.56 * s, 0, .56)], .05, C['wood'], 8)
    fl = []  # a floor inside, above the water outside
    for i in range(n): t = -1 + 2 * i / (n - 1); w = .62 * (1 - abs(t) ** 2.6) + .03; fl.append((1.55 * t * .985, w * (.162 / (.44 + .18 * t * t)) ** (1 / 2.2) + .012))
    m = len(fl); st.B.add([(x, -w, .054) for x, w in fl] + [(x, w, .054) for x, w in fl], [(i, i + 1, m + i + 1, m + i) for i in range(m - 1)], C['wood2'] * .7, None, False)  # dark under the gaps
    for y0 in range(-3, 3):  # six boards along the hull
        a, b = y0 * .14 + .004, y0 * .14 + .136; o = [(x, max(-w, min(w, a)), max(-w, min(w, b))) for x, w in fl]; o = [q for q in o if q[2] - q[1] > .01]; m = len(o); st.B.add([(x, p, .062) for x, p, q in o] + [(x, q, .062) for x, p, q in o], [(i, i + 1, m + i + 1, m + i) for i in range(m - 1)], C['wood'] * (.92 + .1 * (y0 % 2)), None, False)
    for x in (-.6, .35): box((x, 0, .2), (.26, 1.02, .05), C['wood'])
def oar(): tube([(0, 0, -.55), (0, 0, .95)], .024, C['wood'], 8); st.B.push(T(0, 0, 1.12)); ball((0, 0, 0), (.095, .018, .24), C['wood'], 14); st.B.pop()
def lamp(): lathe([(.13, 0), (.13, .14), (.05, .2), (.045, 2.1), (.1, 2.15)], C['black'], 14); lathe([(.1, 2.15), (.16, 2.5)], C['lamp'], 6, smooth=False); lathe([(.22, 2.5), (.03, 2.72)], C['black'], 6, smooth=False)
def fence():
    for x in (0, 1.): box((x, 0, .32), (.12, .12, .8), C['white'])
    for z in (.28, .5): box((.5, 0, z), (1., .05, .1), C['white'])
def reeds(sd):
    def f():
        r = random.Random(sd)
        for i in range(6):  # cattails: the brown spike is threaded on its own stem, which comes out again at the top
            x, y, h = r.uniform(-.35, .35), r.uniform(-.3, .3), r.uniform(.8, 1.3); P = curve([(x, y, -.5), (x + .03, y, h * .55 - .1), (x + r.uniform(-.1, .1), y, h)], 12); m = len(P); Z = [q[2] for q in P]; on = lambda z: tuple(np.interp(z, Z, [q[k] for q in P]) for k in range(3))
            tube(P, [.022 - .013 * k / (m - 1) for k in range(m)], C['stem'], 8); a, b = h * .84 - .15, h * .84 + .13; tube([on(a + (b - a) * (.5 - .5 * math.cos(pi * k / 12))) for k in range(13)], [.012 + .040 * math.sin(pi * k / 12) ** .55 if 0 < k < 12 else .010 for k in range(13)], C['typha'], 14)
        for i in range(9): a = r.uniform(0, 6.28); x, y = .3 * math.cos(a), .25 * math.sin(a); tube([(x, y, -.3), (x * 1.3, y * 1.3, .35), (x * 1.9, y * 1.9, .62)], [.03, .024, .003], C['stem2'], 5)
    return f
def tuft(sd):
    def f():
        r = random.Random(sd)
        for k in range(9): a = r.uniform(0, 6.28); l = r.uniform(.2, .36); q = r.uniform(.04, .16); tube([(.04 * math.cos(a), .04 * math.sin(a), -.03), (q * .6 * math.cos(a), q * .6 * math.sin(a), l * .6), (q * 1.5 * math.cos(a), q * 1.5 * math.sin(a), l)], [.024, .018, .003], C['stem2'] if k % 3 else C['stem'], 5)
    return f
def flower(col, mid):
    def f():
        for j, (x, y, h) in enumerate(((0, 0, .34), (.16, .1, .26), (-.13, .12, .22))):
            tube([(x, y, -.02), (x + .02, y, h)], .014, C['stem'], 6)
            with at(T(x + .02, y, h), R(-28 if j != 1 else 20, 'X'), R(j * 25)):
                for k in range(6): a = k * pi / 3; ball((.062 * math.cos(a), .062 * math.sin(a), .008), (.044, .044, .016), C[col], 10)
                ball((0, 0, .02), (.032, .032, .022), C[mid], 8)
    return f
def lily():
    a = np.linspace(.3, 6.0, 26); V = [(0, 0, 0)] + [(.36 * math.cos(t), .36 * math.sin(t), .012) for t in a]; st.B.add(V, [tuple(range(27))], C['lily'], None, False)
    for k in range(8): b = k * pi / 4; ball((.12 + .07 * math.cos(b), .07 * math.sin(b), .06), (.06, .03, .05), C['pink'], 8)
def rocky(sd, col, big=False):
    def f():
        ball((0, 0, .28), (.62, .52, .42), C[col], 20, .22, 2.2, sd); ball((.48, .14, .12), (.3, .28, .22), C[col], 16, .22, 2.4, sd + 3)
        if big: ball((-.3, .2, .52), (.42, .4, .46), C[col], 18, .22, 2.4, sd + 9)
    return f
def ore():
    rocky(4, 'rock', True)()
    for i, (x, y, z, r) in enumerate(((-.12, -.44, .42, .12), (.22, -.42, .26, .1), (-.46, -.16, .56, .11), (.34, -.2, .55, .09), (-.05, -.16, .86, .1))): ball((x, y, z), (r, r * .8, r), C[('copper', 'gold', 'iron')[i % 3]], 12, .25, 4, i)
def darkore():
    rocky(14, 'dark', True)()
    for i, (x, y, z, r, tx, ty) in enumerate(((-.12, -.4, .42, .10, 60, -10), (.24, -.36, .34, .09, 55, 20), (-.52, -.05, .62, .09, 10, -50), (.05, .02, .84, .1, 8, 8))): I.crystal(x, y, .4, r, tx, ty, C['emerald'], C['emerald2'], z - .1)
def crack():  # something is buried here
    for i in range(7): a = i * .9; ball((.24 * math.cos(a), .2 * math.sin(a), -.02), (.17, .15, .085), C['dirt2'], 12, .2, 4, i)
    ball((0, 0, .02), (.2, .18, .09), C['dirt'], 12, .2, 4, 9)
    for s in (-1, 1): tube([(-.17 * s, -.13, .1), (.17 * s, .13, .1)], .022, C['quartz'], 6)
def hole(): ball((0, 0, -.02), (.36, .32, .05), C['dirt2'], 18, .06, 3, 2); ball((0, 0, .015), (.25, .22, .03), C['slot'], 16)
def ruin():
    box((0, 0, .1), (1.0, 1.0, .3), C['stone2']); lathe([(.36, .24), (.38, .34), (.31, .44), (.29, 1.5), (.285, 1.9)], C['stone'], 20)
    with at(T(1.35, .5, .24), R(70), R(90, 'Y')): lathe([(.29, -.7), (.285, .7)], C['stone'], 20)
def signpost(): tube([(0, 0, -.1), (0, 0, 1.25)], .055, C['wood2'], 10); prism([(-.12, .82), (.62, .82), (.8, .98), (.62, 1.14), (-.12, 1.14)], .06, C['wood']); st.B.push(T(0, .07, -.40)); prism([(.12, .82), (.12, 1.14), (-.55, 1.14), (-.72, .98), (-.55, .82)], .06, C['wood']); st.B.pop()
def bench():
    for y, z in ((-.16, .42), (0, .42), (.16, .42)): box((0, y, z), (1.5, .14, .05), C['wood'])
    for z in (.64, .82): box((0, .27, z), (1.5, .05, .13), C['wood'])
    for x in (-.62, .62): box((x, 0, .2), (.07, .42, .42), C['black']); box((x, .27, .46), (.07, .06, .92), C['black'])
def stump(): lathe([(.56, -.05), (.45, .12), (.40, .5)], C['bark'], 24); lathe([(.38, .5), (.38, .515)], C['wall2'], 24); lathe([(.2, .515), (.2, .52)], C['wood'], 20)
def isle(k, amp, sd): return lambda: ball((0, 0, -.05), (1, .62, .55), C[k], 48, amp, 3, sd)
def shadowfish(): V = [(a, b, 0) for a, b in ((-.5, 0), (-.3, .13), (0, .17), (.3, .07), (.5, .17), (.45, 0), (.5, -.17), (.3, -.07), (0, -.17), (-.3, -.13))]; st.B.add(V, [tuple(range(10))[::-1]], C['fishy'], None, False)

# loose things inside the museum; the rooms themselves are in museum.py
def plinth(): box((0, 0, .06), (.86, .86, .12), C['stone2']); box((0, 0, .42), (.68, .68, .62), C['stone']); box((0, 0, .76), (.82, .82, .08), C['stone']); lathe([(.36, .8), (.37, .82), (.37, .86), (.34, .88)], C['wood2'], 40); box((0, -.355, .5), (.36, .03, .16), C['brass'])
def post(): tube([(0, 0, 0), (0, 0, 1)], .028, C['brass'], 10)
def guestbook():  # visitors write down what they think
    box((0, 0, .04), (.52, .46, .08), C['wood2']); box((0, 0, .10), (.36, .32, .05), C['wood']); box((0, .02, .52), (.13, .13, .84), C['wood']); box((0, .02, .92), (.22, .2, .07), C['wood2'])
    with I.at(T(0, 0, 1.02), R(24, 'X')):
        box((0, 0, 0), (.70, .50, .05), C['wood2']); box((0, -.245, .035), (.70, .02, .05), C['wood']); box((0, 0, .035), (.60, .40, .02), C['carpet'])
        for s in (-1, 1):
            I.grid(lambda u, v: (s * (.004 + .275 * u), -.185 + .37 * v, .050 + .034 * math.sin(min(1, u * 1.5 + .12) * pi * .82)), 9, 2, C['white'], thick=(0, 0, -.004))
            for k in range(6): box((s * (.155 + (.02 if k % 3 == 2 else 0)), .13 - k * .05, .088 - (.004 if k % 2 else .005)), (.16 - (.04 if k % 3 == 2 else 0), .009, .004), C['black'])
        box((.03, -.02, .092), (.012, .40, .006), C['band']); tube([(.24, .02, .100), (.33, .17, .16)], [.006, .011], C['gold'], 8)
def workbench():  # the office: brushes, a lamp, and a mat where the piece stands
    Mu.table(0, 0, 2.1, .85, .95); box((0, -.30, .82), (1.7, .06, .16), C['wood2']); [ball((x, -.345, .82), .025, C['brass'], 10) for x in (-.5, .5)]; box((0, -.02, .958), (.86, .62, .016), C['camb']); box((0, -.02, .960), (.80, .56, .016), C['w3'])
    with I.at(T(-.78, .16, .95)):
        lathe([(.005, 0), (.09, 0), (.10, .02), (.10, .19), (.09, .20), (.085, .185), (.005, .18)], C['clay'], 24)
        for x, y, h, c in ((-.03, .01, .40, 'redb'), (.03, -.02, .46, 'gold'), (.0, .035, .43, 'w1'), (.045, .03, .36, 'wood')): tube([(x, y, .15), (x * 2.2, y * 1.6, h)], .010, C[c], 8); lathe_at_(x * 2.35, y * 1.7, h, C['steel'], C['bone2'])
    with I.at(T(-.74, -.20, .95), R(24)): box((0, 0, .03), (.30, .20, .06), C['linen']); box((.01, 0, .075), (.27, .18, .03), C['linen'])
    with I.at(T(.74, -.16, .95), R(-14)): box((0, 0, .09), (.40, .24, .18), C['redb']); box((0, 0, .19), (.42, .26, .03), C['steel']); tube(curve([(-.09, 0, .20), (-.07, 0, .27), (.07, 0, .27), (.09, 0, .20)], 4), .013, C['camb'], 8)
    with I.at(T(.72, .24, .95)): lathe([(.13, 0), (.13, .02), (.03, .035), (.004, .036)], C['iron2'], 24); tube(curve([(0, 0, .03), (.10, 0, .36), (-.06, -.03, .66)], 6), .014, C['iron2'], 8); st.B.push(T(-.13, -.06, .63) @ R(28, 'Y')); lathe([(.03, .10), (.05, .08), (.135, -.06), (.125, -.06), (.03, .08)], C['w3'], 24); ball((0, 0, -.02), .05, C['lampy'], 12); st.B.pop()
def lathe_at_(x, y, z, a, b):
    with I.at(T(x, y, z)): lathe([(.014, -.02), (.016, .02), (.004, .021)], a, 10); ball((0, 0, .045), (.018, .018, .035), b, 10)
def board():  # holds the photo of the piece, taken where it was found; the photo itself is "sheet"
    box((0, .035, 1.36), (.88, .02, .68), C['wood2'])
    for s in (-1, 1): box((s * .43, 0, 1.36), (.06, .07, .72), C['wood']); box((0, 0, 1.36 + s * .33), (.80, .07, .06), C['wood'])
    tube([(0, .05, .04), (0, .05, 1.1)], .028, C['brass'], 12); lathe([(.24, 0), (.24, .025), (.05, .05), (.035, .10)], C['brass'], 30); box((0, -.045, 1.03), (.20, .012, .035), C['brass'])
def sheet(): box((0, 0, 0), (.80, .012, .60), C['white'])
def counterdesk(): box((0, 0, .5), (2.2, .7, 1.0), C['wood']); box((0, 0, 1.03), (2.4, .85, .08), C['wood2']); box((.6, 0, 1.12), (.5, .36, .1), C['carpet'])

# ------------------------------------------------------------------ people: every part hangs from its joint. They look to -y; their right hand is at -x
def person(pre, coat, pants, boot, skin, hair, hat, extra):
    alien = extra == 'tourist'      # the visitor, tools\alien.py
    def head():
        if alien: Al.head(); return
        ball((0, .06, .25), (.275, .24, .25), C[hair], 26); ball((0, 0, .23), (.26, .25, .25), C[skin], 30); ball((0, -.258, .18), (.035, .035, .032), C[skin], 12); tube([(0, 0, -.08), (0, 0, .06)], .09, C[skin], 14)
        for s in (-1, 1): ball((s * .095, -.238, .235), (.026, .018, .04), C['black'], 12); ball((s * .25, .0, .2), (.04, .05, .06), C[skin], 12)
        if hat == 'straw':
            with at(T(0, .04, .30), R(-11, 'X'), T(0, 0, -1.545)): lathe([(.24, 1.565), (.43, 1.53), (.45, 1.55), (.27, 1.61), (.25, 1.78), (.18, 1.86), (.02, 1.88)], C['hat'], 30); lathe([(.272, 1.60), (.275, 1.63), (.262, 1.68), (.25, 1.69)], C['band'], 30)
        if hat == 'bun': ball((0, .1, .30), (.285, .25, .245), C[hair], 26, .02, 9, 1); ball((0, .2, .56), (.14, .14, .13), C[hair], 18); lathe_ring((0, .17, .47), .10, C['scarf']); [ball((s * .15, -.13, .43), (.14, .13, .085), C[hair], 16) for s in (-1, 1)]
        if hat == 'cap': ball((0, .03, .33), (.29, .28, .20), C['capg'], 26); ball((0, -.27, .345), (.17, .16, .022), C['capg'], 18); ball((0, .03, .53), .03, C['white'], 8)
        crown = lambda prof, c, tilt=-6: (st.B.push(T(0, .035, .34) @ R(tilt, 'X')), lathe(prof, C[c], 32), st.B.pop())
        if hat == 'guide':  # Atlas': a blue cap with a stiff peak, a gold band and a badge
            crown([(.24, .02), (.291, .005), (.296, .085), (.345, .150), (.352, .175), (.325, .200), (.18, .222), (.005, .226)], 'shirt'); crown([(.290, .012), (.302, .020), (.305, .066), (.294, .074)], 'gold'); ball((0, -.262, .372), (.222, .165, .026), C['camb'], 28)
            ball((0, -.318, .492), (.048, .022, .048), C['gold'], 18); ball((0, -.336, .492), (.022, .012, .022), C['redb'], 12)
        glass = lambda x: tube([(x + .058 * math.cos(q), -.266, .235 + .058 * math.sin(q)) for q in np.linspace(0, 2 * pi, 19)], .009, C['gold'], 6)
        if hat == 'bowler':
            crown([(.23, .02), (.35, -.005), (.385, .025), (.36, .042), (.283, .046), (.280, .15), (.225, .25), (.11, .305), (.005, .31)], 'tweed'); crown([(.284, .048), (.288, .060), (.286, .095), (.280, .10)], 'wine')
            for s in (-1, 1): tube(curve([(s * .008, -.262, .140), (s * .055, -.266, .124), (s * .105, -.245, .138), (s * .135, -.222, .165)], 4), .019, C[hair], 10); ball((s * .137, -.221, .168), .019, C[hair], 10)
        if hat == 'kerchief':
            ball((0, .065, .295), (.290, .262, .235), C['w8'], 28); ball((0, .29, .20), (.07, .05, .06), C['w8'], 12); [ball((0, .31 - i * .006, .13 - i * .075), (.062 - i * .006, .055 - i * .005, .058), C[hair], 14) for i in range(4)]; glass(-.095); glass(.095); tube([(-.037, -.268, .24), (.037, -.268, .24)], .008, C['gold'], 6)
            with I.at(T(.17, -.17, .43), R(20, 'Y')): [ball((.045 * math.cos(q), -.01, .045 * math.sin(q)), (.030, .016, .030), C['white'], 10) for q in np.linspace(0, 2 * pi, 6)[:5]]; ball((0, -.022, 0), (.024, .016, .024), C['gold'], 10)
        if hat == 'pith': crown([(.23, .03), (.38, -.045), (.415, -.040), (.405, -.018), (.30, .045), (.287, .13), (.235, .225), (.12, .285), (.005, .295)], 'khaki'); crown([(.299, .046), (.303, .058), (.297, .092), (.290, .096)], 'band'); crown([(.03, .29), (.035, .31), (.004, .325)], 'khaki')
        if hat == 'bucket':  # Skip's: a soft fishing hat, and a short gray beard
            crown([(.23, .02), (.40, -.06), (.412, -.045), (.29, .045), (.275, .06), (.243, .19), (.20, .222), (.005, .235)], 'khaki'); crown([(.284, .050), (.290, .064), (.281, .100), (.272, .104)], 'wine')
            ball((0, -.150, .055), (.185, .125, .125), C[hair], 26, .010, 12, 2); [ball((s * .185, -.085, .125), (.055, .080, .100), C[hair], 26) for s in (-1, 1)]
            for s in (-1, 1): tube(curve([(s * .006, -.266, .138), (s * .055, -.264, .126), (s * .110, -.236, .108)], 4), .021, C[hair], 10); ball((s * .111, -.235, .107), .021, C[hair], 10)
        def plait(s, x, y, z, n, c):  # a braid that hangs down from x, y, z, with a band at its end
            for i in range(n): ball((s * (x + .012 * math.sin(i * 1.6)), y, z - i * .058), (.056 - i * .004, .054 - i * .004, .046), C[hair], 16)
            ball((s * x, y, z - n * .058 + .018), (.032, .032, .018), C[c], 14); ball((s * x, y, z - n * .058 - .026), (.028, .028, .038), C[hair], 14)
        if hat == 'visor':  # Brook's: two braids and a sun visor
            ball((0, .035, .335), (.284, .272, .185), C[hair], 28, .010, 12, 2); [plait(s, .262, .030, .150, 5, 'capg') for s in (-1, 1)]
            crown([(.281, .010), (.294, .016), (.294, .074), (.281, .082)], 'capg', -4); ball((0, -.300, .350), (.190, .165, .018), C['capg'], 28)
        if hat == 'beanie':  # Cliff's: a knitted cap with a turned up edge, and a big moustache
            crown([(.24, .02), (.283, .015), (.306, .035), (.309, .065), (.303, .095), (.285, .108)], 'wine'); crown([(.285, .09), (.276, .150), (.235, .225), (.150, .280), (.005, .305)], 'wine'); ball((0, .075, .665), (.062, .062, .056), C['white'], 18, .012, 14, 3)
            for s in (-1, 1): tube(curve([(s * .004, -.264, .140), (s * .060, -.268, .126), (s * .115, -.246, .100), (s * .140, -.224, .060)], 4), [.030 - .0014 * i for i in range(len(curve([(s * .004, -.264, .140), (s * .060, -.268, .126), (s * .115, -.246, .100), (s * .140, -.224, .060)], 4)))], C[hair], 12); tube(curve([(s * .060, -.262, .322), (s * .100, -.256, .334), (s * .138, -.240, .318)], 4), .013, C[hair], 10)
        if hat == 'band':  # Sandy's: short on top, a high pony tail and a sweat band
            ball((0, .035, .335), (.284, .272, .185), C[hair], 28, .010, 12, 2); crown([(.280, -.004), (.295, .004), (.295, .058), (.280, .066)], 'redb', -4); ball((0, .285, .440), (.050, .045, .050), C['redb'], 16)
            P = curve([(0, .28, .44), (0, .385, .455), (.01, .43, .36), (.03, .425, .23), (.02, .40, .13)], 5); tube(P, [.040 + .046 * math.sin(pi * min(1, .12 + .88 * i / (len(P) - 1))) for i in range(len(P))], C[hair], 16)
        if hat == 'pearl':  # Pearl's: a silver bun with a stick through it, round glasses, pearls in the ears
            ball((0, .045, .320), (.288, .275, .205), C[hair], 28, .010, 12, 2); ball((0, .16, .555), (.135, .135, .115), C[hair], 24, .010, 12, 2); lathe_ring((0, .14, .480), .098, C['petalb']); tube([(-.19, .12, .60), (.19, .20, .53)], .013, C['wood2'], 10); [ball((s * .105, -.145, .420), (.122, .100, .070), C[hair], 26) for s in (-1, 1)]
            glass(-.095); glass(.095); tube([(-.037, -.268, .24), (.037, -.268, .24)], .008, C['gold'], 6); [ball((s * .272, -.012, .128), .024, C['white'], 14) for s in (-1, 1)]
        if hat == 'top': crown([(.23, .02), (.345, -.005), (.37, .022), (.345, .034), (.268, .036), (.255, .10), (.262, .33), (.268, .36), (.255, .372), (.005, .374)], 'camb', -7); crown([(.268, .038), (.270, .046), (.262, .095), (.257, .10)], 'wine', -7); glass(.095); tube([(.153, -.262, .225), (.20, -.235, .10), (.19, -.22, .0)], .006, C['gold'], 6); ball((0, -.225, .055), (.085, .05, .075), C[hair], 16); [tube(curve([(s * .006, -.262, .138), (s * .05, -.262, .125), (s * .095, -.242, .115)], 4), .017, C[hair], 8) for s in (-1, 1)]
        if hat == 'miner':  # Bram's: a hard hat with a lamp on it, and a full beard
            crown([(.23, .02), (.33, -.005), (.345, .012), (.300, .034), (.296, .10), (.262, .185), (.18, .248), (.005, .275)], 'gold'); ball((0, .02, .615), (.035, .20, .025), C['gold'], 18)
            with at(T(0, -.275, .44), R(80, 'X')): lathe([(.07, -.03), (.07, .03), (.055, .045), (.01, .046)], C['iron2'], 20); lathe([(.052, .047), (.01, .055)], C['lamp'], 20)
            ball((0, -.150, .045), (.195, .130, .145), C[hair], 26, .010, 12, 2); [ball((s * .185, -.085, .125), (.055, .080, .100), C[hair], 26) for s in (-1, 1)]; [tube(curve([(s * .004, -.264, .140), (s * .060, -.268, .126), (s * .115, -.246, .104)], 4), .024, C[hair], 12) for s in (-1, 1)]
        if hat == 'fur':  # Inga's: white fur, and two braids
            ball((0, .035, .335), (.284, .272, .185), C[hair], 28, .010, 12, 2); [plait(s, .262, .030, .150, 6, 'redb') for s in (-1, 1)]; crown([(.24, .02), (.30, .0), (.345, .03), (.350, .09), (.315, .125), (.285, .13)], 'white', -6); crown([(.285, .12), (.265, .20), (.17, .26), (.005, .275)], 'redb', -6)
        if hat == 'goggles':  # Rocco's: short hair, a moustache, and goggles pushed up on the forehead
            ball((0, .045, .325), (.288, .275, .195), C[hair], 28, .010, 12, 2); crown([(.280, -.002), (.293, .004), (.293, .040), (.280, .046)], 'bag', -8)
            for s in (-1, 1):
                with at(T(s * .085, -.262, .395), R(72, 'X')): lathe([(.074, -.03), (.074, .035), (.058, .042), (.056, .020), (.01, .020)], C['brass'], 24); lathe([(.056, .024), (.01, .030)], C['winb'], 24)
                tube(curve([(s * .004, -.264, .142), (s * .060, -.268, .130), (s * .118, -.244, .122), (s * .140, -.224, .146)], 4), .026, C[hair], 12)
        if hat == 'curls':
            for i in range(26): t = i / 26; z = .16 + .34 * t; r = .27 * math.sqrt(max(.02, 1 - ((z - .24) / .32) ** 2)); a = i * 2.39996; y = r * math.sin(a) + .06; (y > -.02 or z > .40) and ball((r * math.cos(a), y, z), .098, C[hair], 12)
    def bag():  # the curator's, on its own because it stays behind when diving
        for pts in (((182, 1.150), (212, 1.12), (240, 1.04), (270, .93), (310, .82), (355, .72), (404, .67)), ((182, 1.150), (155, 1.12), (135, 1.03), (122, .93), (112, .84), (105, .75), (98, .67))):  # the strap lies on the coat all the way round
            A = np.interp(np.linspace(0, 6, 31), range(7), [p[0] for p in pts]); Z = np.interp(np.linspace(0, 6, 31), range(7), [p[1] for p in pts]); rr = np.interp(Z, [.56, .8, .98, 1.12, 1.2], [.30, .268, .235, .212, .115]) + .006; tube([(r * math.cos(math.radians(a)), r * math.sin(math.radians(a)), z) for a, z, r in zip(A, Z, rr)], .021, C['bag'], 8)
        with at(R(72), T(.345, 0, .56), R(8, 'Y')): box((0, 0, 0), (.13, .32, .26), C['bag']); box((.07, 0, .05), (.03, .33, .17), C['wood2'])      # behind the hip, so the left arm swings past it
    if extra == 'curator': model(pre + '_bag', bag, ground=False, ao=.5)
    def roll():  # Atlas' map, on its own because it stays behind when diving, too
        with at(T(0, .285, .90), R(38, 'Y')): tube([(0, 0, -.27), (0, 0, .27)], .062, C['linen'], 20); [tube([(0, 0, z - .018), (0, 0, z + .018)], .068, C['redb'], 20) for z in (-.15, .15)]; [lathe([(.044, s * .270), (.044, s * .276), (.030, s * .276), (.030, s * .270)][::s], C['wood2'], 16) for s in (-1, 1)]
    if extra == 'guide': model(pre + '_map', roll, ground=False, ao=.5)
    def knot(c, k=1.):  # a knot on the scarf and its two ends, which come out of the knot and lie on the chest. k: how long they are
        ball((-.055, -.166, 1.172), (.042, .036, .040), C[c], 24)
        for x, l, d in ((-.034, .115, 0), (.030, .185, .004)):
            P = [(-.055, -.170, 1.165)]
            for u in (.25, .5, .75, 1.): z = 1.165 - l * k * u; q = -.055 + x * -1 * u * .9 - (.045 * u if x > 0 else 0); r = float(np.interp(z, [.56, .8, .98, 1.12, 1.165], [.30, .25, .23, .212, .186])); P.append((q, -math.sqrt(r * r - q * q) - .008 - d, z))
            tube(curve(P, 4), [(.016 + (.010 - .016) * min(1, u * 2), .020 + .026 * min(1, u * 1.6)) for u in np.linspace(0, 1, len(curve(P, 4)))], C[c], 16, up=(1, 0, 0))
    def torso():
        lathe([(.27, .5), (.3, .56), (.25, .8), (.23, .98), (.21, 1.12), (.1, 1.2)], C[coat], 26); ball((0, 0, .54), (.255, .21, .10), C[pants], 20)
        if alien: Al.torso()
        if extra == 'curator':
            lathe([(.262, .76), (.268, .8), (.258, .84)], C['bag'], 26); box((0, -.262, .8), (.09, .03, .09), C['gold']); lathe([(.13, 1.13), (.175, 1.17), (.17, 1.23), (.11, 1.26)], C['scarf'], 20)
            for z in (.92, 1.02): ball((0, -.225, z), .022, C['boot'], 10)
            knot('scarf')
        if extra == 'apron': lathe([(.31, .40), (.315, .56), (.262, .8), (.262, .84)], C['skirt'], 26); grid_apron(); lathe([(.262, .80), (.27, .82), (.258, .86)], C['apron'], 26)
        VEST = [(.287, .50), (.314, .56), (.265, .8), (.245, .98), (.232, 1.05)]; strap = lambda c: tube([((np.interp(z, [.56, .8, .98, 1.12, 1.2], [.30, .268, .240, .216, .118]) + .008) * math.cos(math.radians(a)), (np.interp(z, [.56, .8, .98, 1.12, 1.2], [.30, .268, .240, .216, .118]) + .008) * math.sin(math.radians(a)), z) for a, z in zip(np.interp(np.linspace(0, 12, 61), range(13), [182, 212, 240, 270, 310, 355, 404, 458, 465, 472, 482, 495, 515]), np.interp(np.linspace(0, 12, 61), range(13), [1.150, 1.12, 1.04, .93, .82, .72, .67, .67, .75, .84, .93, 1.03, 1.12]))], .019, C[c], 8)
        if extra == 'vest': lathe(VEST, C['tweed'], 28); [ball((0, -.258 - .02 * (z < .75), z), .018, C['gold'], 10) for z in (.68, .79, .90)]; box((-.13, -.215, .93), (.09, .03, .07), C['wine']); ball((0, -.215, 1.10), (.06, .04, .035), C['wine'], 12); ball((0, -.225, 1.10), (.022, .03, .022), C['wine'], 10)
        if extra == 'garden': lathe([(.31, .40), (.318, .56), (.266, .8), (.264, .84)], C['pants'], 28); grid_apron('w3'); lathe([(.266, .80), (.274, .82), (.262, .86)], C['w3'], 26); box((0, -.335, .62), (.24, .035, .13), C['frond2']); [tube([(x, -.345, .66), (x * 1.4, -.355, .78)], .010, C[c], 8) for x, c in ((-.05, 'redb'), (.03, 'wood2'))]; lathe([(.13, 1.13), (.17, 1.17), (.165, 1.21), (.11, 1.24)], C['white'], 20)
        if extra == 'digger': lathe([(.300, .60), (.308, .63), (.294, .67)], C['bag'], 26); box((0, -.300, .635), (.08, .03, .07), C['gold']); strap('bag'); [box((s * .11, -.215 - .012 * (s > 0), .96), (.10, .035, .10), C['khaki']) for s in (-1, 1)]; lathe([(.13, 1.13), (.178, 1.17), (.172, 1.23), (.11, 1.26)], C['w6'], 20); st.B.push(R(72) @ T(.345, 0, .56) @ R(8, 'Y')); box((0, 0, 0), (.12, .28, .22), C['bag']); box((.065, 0, .04), (.02, .29, .14), C['wood2']); st.B.pop()
        if extra == 'dealer': lathe([(.375, .34), (.335, .50), (.312, .57), (.300, .60)], C[coat], 28); ball((0, -.205, 1.09), (.075, .05, .06), C['white'], 14); ball((0, -.230, 1.02), (.05, .035, .055), C['white'], 14); [ball((0, -.262 - .012 * (z < .8), z), .018, C['gold'], 10) for z in (.72, .82, .92)]; tube(curve([(0, -.275, .76), (.07, -.285, .70), (.15, -.245, .77)], 4), .009, C['gold'], 6); box((-.13, -.215, .94), (.075, .03, .06), C['w8'])
        if extra == 'skipper':  # a striped shirt, a belt with a pouch full of flat stones, a red kerchief
            stripe, kerch = dict(brook=('capg', 'w8'), cliff=('wine', 'skirt'), sandy=('redb', 'petalb'), pearl=('petalb', 'wine')).get(pre, ('drag', 'redb'))      # everybody who skips stones wears one, each in another color
            rr = lambda z: float(np.interp(z, [.5, .56, .8, .98, 1.12], [.27, .30, .25, .23, .21]))
            for z in (.72, .79, .86, .93, 1.0, 1.07): lathe([(rr(z - .017) - .004, z - .019), (rr(z - .012) + .005, z - .012), (rr(z + .012) + .005, z + .012), (rr(z + .017) - .004, z + .019)], C[stripe], 26)      # as many corners as the shirt, or it pokes through
            lathe([(.290, .60), (.300, .612), (.290, .662), (.280, .668)], C['bag'], 26); box((0, -.294, .637), (.08, .03, .065), C['gold']); lathe([(.13, 1.13), (.178, 1.17), (.172, 1.23), (.11, 1.26)], C[kerch], 20)
            knot(kerch, .72)
            with at(R(58), T(.335, 0, .56)): ball((0, 0, 0), (.075, .125, .110), C['bag'], 20); tube([(.0 + .066 * math.cos(q), .108 * math.sin(q), .078) for q in np.linspace(0, 2 * pi, 21)], .017, C['wood2'], 8); [ball((x, y, .095), (.040, .048, .016), C[c], 14) for x, y, c in ((.018, -.045, 'skips'), (-.012, .035, 'rock'))]
        if extra == 'guide':  # a jacket with gold buttons, a red scarf, and a rolled up map on a strap over the back
            lathe([(.335, .44), (.322, .56), (.300, .60)], C[coat], 28); lathe([(.292, .60), (.302, .612), (.292, .662), (.282, .668)], C['bag'], 26); box((0, -.296, .637), (.08, .03, .065), C['gold']); [ball((0, -.262 + .022 * (z > .85), z), .019, C['gold'], 10) for z in (.74, .84, .94)]
            strap('bag'); lathe([(.13, 1.13), (.178, 1.17), (.172, 1.23), (.11, 1.26)], C['redb'], 20); knot('redb', .72)
        if extra == 'dress': lathe([(.40, .28), (.33, .5), (.262, .8), (.25, .84)], C[coat], 28); lathe([(.262, .78), (.268, .81), (.258, .84)], C['white'], 26)
        if extra == 'shirt': lathe([(.262, .60), (.27, .63), (.262, .66)], C['bag'], 26); tube([(0, -.235, .96), (0, -.27, .64)], .014, C['white'], 6)
    def capsule(z0, r0, z1, r1, c, n=40):  # one skin from the lower ball to the upper one, so nothing shows at the joints
        a = np.linspace(-pi / 2, 0, 11); b = np.linspace(0, pi / 2, 11); lathe([(max(.003, r0 * math.cos(q)), z0 + r0 * math.sin(q)) for q in a] + [(max(.003, r1 * math.cos(q)), z1 + r1 * math.sin(q)) for q in b], C[c], n)
    def thigh(): capsule(-.27, .106, 0, .124, pants)
    def shin():
        capsule(-.14, .100, 0, .105, pants); lathe([(.02, -.290), (.060, -.283), (.090, -.262), (.106, -.232), (.114, -.200), (.119, -.115), (.124, -.105), (.122, -.085), (.106, -.080), (.04, -.082)], C[boot], 24)
    def foot(): ball((0, -.045, -.015), (.112, .178, .078), C[boot], 26); ball((0, 0, 0), (.108, .104, .085), C[boot], 22); ball((0, -.043, -.063), (.100, .162, .032), C['black'], 26)      # turns round the ankle, .225 below the knee
    def uarm(): capsule(-.21, .080, 0, .098, coat)
    def fore():  # one skin: the bottom of the hole in the sleeve, its inside, the cuff around it, then the sleeve up to the elbow
        lathe([(.015, -.134), (.060, -.135), (.065, -.142), (.0675, -.158), (.0695, -.176), (.0735, -.188), (.0790, -.1925), (.0845, -.190), (.0870, -.182), (.0860, -.157), (.0820, -.150), (.0735, -.1475), (.0722, -.135)] + [(max(.003, .063 * math.cos(q)), .063 * math.sin(q)) for q in np.linspace(0, pi / 2, 11)], C[coat], 40)
    def farmR():  # a fist: the pole goes through at (.028, y, -.29), thumb in front (-y), palm toward the body (+x)
        fore(); Hd.put('fist', skin)
    def farmL():  # open and relaxed, palm toward the body (-x), thumb in front
        fore(); Hd.put('relaxed', skin)
    def shade(p):  # the hole fades into darkness, and the wrist with it
        r = np.hypot(p[:, 0], p[:, 1]); q = np.clip((p[:, 2] + .190) / .046, 0, 1); q = q * q * (3 - 2 * q); return np.where((r < .0712) & (p[:, 2] < -.1335) | (r < .055) & (p[:, 2] < -.10), 1 - .97 * q, 1.)
    if alien: fore = Al.fore      # short sleeves: no hole to look into
    else: farmR.shade = farmL.shade = shade
    for n, f in (('head', head), ('torso', torso), ('thigh', thigh), ('shin', Al.shin if alien else shin), ('foot', Al.foot if alien else foot),('uarm', uarm), ('armR', farmR), ('armL', farmL)): model(pre + '_' + n, f, ground=False, ao=.5, body=True)
def lathe_ring(p, r, c): tube([(p[0] + r * math.cos(a), p[1] + r * math.sin(a), p[2]) for a in np.linspace(0, 2 * pi, 17)], .025, c, 8)
def grid_apron(col='apron'):
    def f(u, v): a = math.radians(-52 + 104 * u) - pi / 2; z = .44 + .66 * v; r = np.interp(z, [.40, .56, .8, .98, 1.12], [.322, .327, .275, .243, .224]) + .004; k = 1 if z < .84 else .55; a = -pi / 2 + (a + pi / 2) * k; return (r * math.cos(a), r * math.sin(a), z)
    I.grid(f, 15, 12, C[col])

# ------------------------------------------------------------------ where everything stands
INST = []; RECT = []; PTS = []
KINDS = dict(still=0, apple=1, pear=2, palm=3, ore=4, dark=5, pine=6, hall=7, deco=10, water=11, plain=12)
def put(name, x, y, yaw=0, s=1., rad=0, kind='still', z=None): INST.append((name, x, y, float(height(x, y)) if z is None else z, yaw, s, rad, KINDS[kind]))
def rect(cx, cy, hx, hy, yaw=0, h=0, surf=0): RECT.append((cx, -cy, hx, hy, math.radians(yaw), h, surf))
def benches(spots, fields, height, oy=0):
    """The rule for every park bench: it never stands on a path, but on the grass right next to one, facing it. spots: roughly where; each one goes to the nearest place that fits.
    fields, height: of the place, in its own coordinates; oy: where the place lies"""
    F = lambda P: fields(np.array([p[0] for p in P], float), np.array([p[1] for p in P], float)); foot = [(a, b) for a in np.linspace(-.80, .80, 7) for b in (-.30, 0., .33)]
    for wx, wy in spots:
        best = None; C_ = sorted((math.hypot(i, j) * .2, wx + i * .2, wy + j * .2) for i in range(-25, 26) for j in range(-25, 26))
        for d, x, y in C_:
            e = F([(x + .15, y), (x - .15, y), (x, y + .15), (x, y - .15), (x, y)])[:, 0]
            if e[4] > -.3 or e[4] < -1.1: continue
            gx, gy = e[0] - e[1], e[2] - e[3]; l = math.hypot(gx, gy)
            if l < .05: continue
            gx /= l; gy /= l; spot = lambda a, b: (x - gy * a - gx * b, y + gx * a - gy * b)      # a along the bench, b toward its back
            q = F([spot(a, b) for a, b in foot])
            if q[:, 0].max() > -.24 or q[:, 1:].max() > -.01 or F([spot(0, -.98)])[0, 0] < .02: continue
            if any(k not in (10, 11) and abs(px - x) < 60 and math.hypot(px - x, py - oy - y) < (2.6 if n == 'bench' else r + 1.0 if r else 0) for n, px, py, pz, w, s, r, k in INST): continue
            if any(abs(p[1] - x) < 60 and math.hypot(p[1] - x, -p[3] - oy - y) < 1.5 for p in PTS): continue
            def inside(R):
                cx, cy, hx, hy, w = R[0], -R[1] - oy, R[2], R[3], R[4]; c, s = math.cos(w), math.sin(w)
                return any(abs((a - cx) * c + (b - cy) * s) < hx + .25 and abs(-(a - cx) * s + (b - cy) * c) < hy + .25 for a, b in (spot(*f) for f in foot))
            if any(inside(R) for R in RECT if math.hypot(R[0] - x, -R[1] - oy - y) < 40): continue
            best = (x, y, math.degrees(math.atan2(gx, -gy)), d); break
        if not best: raise Exception('no place next to a path for the bench at %s' % ((wx, wy),))
        x, y, a, d = best; c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); under = lambda px, py: abs((px - x) * c + (py - y) * s) < 1.0 and abs(-(px - x) * s + (py - y) * c) < .55
        INST[:] = [q for q in INST if q[7] != 10 or not under(q[1], q[2] - oy)]      # nothing grows through the seat
        INST.append(('bench', x, y + oy, float(height(x, y)), a, 1., .6, KINDS['still'])); print('PACK bench at %.1f %.1f, turned %.0f, %.1f from where it was wanted' % (x, y, a, d))
LAMPS = ((-4.3, 7.6), (4.3, 7.6), (9.5, 5.8), (24, 5.8), (-11, 7), (1.9, -7), (30.6, -6.6), (.9, -18.4), (-12.4, -22.4), (-23.4, -21.6), (-20.4, -13), (24.1, 14), (28.4, 17.8), (23.4, -11.6), (-19, 11), (1.6, 23.4), (14.9, -28.4), (22.1, 62.5), (-9.1, 62.5), (-9.1, 49.5), (22.1, 49.5), (3.4, 35.8), (-5.4, 29.5), (7.8, 77), (104, -6.4), (119.5, -1.4))
def layout():
    rnd = random.Random(8); mz = .52; k = 1.3; mx, my = 0, 14
    put('museum', mx, my, 0, k, 0, z=mz); rect(mx, my + .45 * k, 2.75 * k + .1, 1.35 * k + .1)
    for i in range(3): rect(mx, my + (-.5 + i * .14) * k, (6.9 - i * .3) / 2 * k, (5.3 - i * .3) / 2 * k, 0, mz + (.17 + i * .16) * k, 1)
    for x in (-2.45, -1.05, 1.05, 2.45): RECT.append((mx + x * k, -(my - 1.7 * k), .34, .34, 0, 0, 0))
    PTS.append(('door', mx, mz + .64, -(my - 1.5 * k), 0)); PTS.append(('front', mx, mz, -(my - 5.6), 0))
    put('stall', 13.5, 8, 0, 1.15); rect(13.5, 7.6, 1.85, .6); PTS.append(('stall', 13.5, float(height(13.5, 6.2)), -6.0, 0)); PTS.append(('keeper', 13.5, float(height(13.5, 8.6)), -8.55, 0))
    put('cottage1', -15, 11, 14, 1.3); rect(-15, 11, 2.3, 1.95, 14); put('cottage2', 30, 9.5, -10, 1.3); rect(30, 9.5, 2.3, 1.95, -10)
    n1 = 30; put('dock1', DOCK1 - 1.2, -9, 0, 1, z=0); rect(DOCK1 - 1.2 + n1 * .27 / 2, -9, n1 * .27 / 2, .85, 0, .14, 1); e1 = DOCK1 - 1.2 + n1 * .27; n2 = 26; put('dock2', DOCK2 + 1.2, -8, 180, 1, z=0); rect(DOCK2 + 1.2 - n2 * .27 / 2, -8, n2 * .27 / 2, .85, 0, .14, 1); e2 = DOCK2 + 1.2 - n2 * .27
    PTS.append(('dock1', e1 - .9, .14, 9, 0)); PTS.append(('dock2', e2 + .9, .14, 8, 0)); PTS.append(('boat1', e1 - .9, WL, 9 + 1.7, 0)); PTS.append(('boat2', e2 + .9, WL, 8 + 1.7, 0)); PTS.append(('isle', ISLE[0], 0, -ISLE[1], 37)); PTS.append(('pond', POND[0], 0, -POND[1], 6)); print('PACK docks from', round(e1, 1), 'to', round(e2, 1))
    pd = shore(-3.5, 1, 4, 11.6); put('dock3', pd - .8, -3.5, 0, 1, z=0); rect(pd - .8 + 14 * .27 / 2, -3.5, 14 * .27 / 2, .85, 0, .14, 1)
    taken = [(0, 13, 7.5), (13.5, 8, 4.5), (-15, 11, 3.8), (30, 9.5, 3.8), (17, -4, 7.6), (-25, 19, 7), (0, 5, 4), (25.4, -2.6, 2.8), (*HOUSE, 4.6), (*HUT, 3.4), (*LOOK, 2.6), (*CHEST, 1.9), (*NEST, 2.6), (-19.5, -8.8, 1.2), (11, -17.4, 1.2), (-20.4, 14.2, 1.2), (29.6, 22.6, 1.4), (-17, -28, 3), (CHEST[0] + 1.3, CHEST[1] - 1.2, 1.1), (-19.4, -12.4, 2.2), (PUNTX, PUNTY + .4, 2.2), (PUNTX + .8, PUNTY - 3, 3.4)] + [(a, b, .5) for a, b in LAMPS] + [(a, b, 4.2) for a, b, c in LOTS] + [(*QUARTER, 3.), (5, NORTH - 2, 3)]
    for i, (a, b, c) in enumerate(LOTS): PTS.append(('lot%d' % i, a, float(height(a, b)), -b, math.radians(c)))      # the game puts the houses there when somebody moves in
    put('well', *QUARTER, 20, 1.15, 1.2); PTS.append(('green', QUARTER[0], float(height(*QUARTER)), -QUARTER[1], 0)); PTS.append(('sandy', 5., float(height(5., NORTH - 1.6)), -(NORTH - 1.6), 0)); put('cavemouth', -24.6, 21.5, 0, 1., 0, z=.86); rect(-24.6, 22.3, 3.7, 2.0); PTS.append(('mouth0', -24.6, float(height(-24.6, 18.4)), -18.4, 0)); taken.append((-24.6, 18, 3))
    put('dock2', PUNTX, PUNTY + 1.2, -90, 1, z=0); L = n2 * .27; rect(PUNTX, PUNTY + 1.2 - L / 2, .85, L / 2, 0, .14, 1); e = PUNTY + 1.2 - L; PTS.append(('puntdock0', PUNTX, .14, -(e + 1.0), pi)); PTS.append(('punt0', PUNTX + 1.62, WL, -(e + .5), 0)); put('sign', 13.8, -21.6, -90, 1, .15); taken.append((13.8, -21.6, .7)); print('PACK swamp boat at the pier from %.1f to %.1f' % (PUNTY, e))
    put('cottage2', *HUT, 4, 1.3); rect(*HUT, 2.3, 1.95, 4); a = math.radians(-45); put('lighthouse', *HOUSE, -45, 1., 2.32, z=2.9); PTS.append(('lighthouse', HOUSE[0] + 2.5 * math.sin(a), 2.9, -(HOUSE[1] - 2.5 * math.cos(a)), 0)); PTS.append(('lantern', HOUSE[0], 2.9 + Is.LAMP, -HOUSE[1], 0))
    put('chest', *CHEST, 48, 1., .62); PTS.append(('chest', CHEST[0], float(height(*CHEST)), -CHEST[1], math.radians(48))); put('pine', *NEST, 0, 2., .62, 'pine'); PTS.append(('nest', NEST[0] + .72, float(height(*NEST)) + 5.22, -(NEST[1] + .20), 0)); q = PTS[-1]; put('nest', q[1], -q[3], 90, 1., 0, z=q[2]); put('gull', q[1], -q[3], 112, 1., 0, z=q[2] + .02)
    for dx, dy, a, s in ((-1.9, 1.0, 20, 1.7), (-.5, 2.1, 140, 1.3)): x = CHEST[0] + dx; y = CHEST[1] + dy; put('rock2', x, y, a, s, .55 * s); taken.append((x, y, s))
    for dx, dy in ((1.5, 1.7), (-1.2, -1.9)): x = CHEST[0] + dx; y = CHEST[1] + dy; put('bush2', x, y, rnd.uniform(0, 360), 1.3, .55, z=float(height(x, y)) - .14); taken.append((x, y, .9))
    def free(x, y, r): return all(math.hypot(x - a, y - b) > r + c for a, b, c in taken) and fields(np.array([x]), np.array([y]))[0].max() < -.35 - r * .25 and height(x, y) > .3
    for x, y in ((-8, -4), (-12.5, -2.5), (-6.5, -13), (-12, -14)): put('tree1', x, y, rnd.uniform(-30, 30), rnd.uniform(1.0, 1.15), .4, 'apple'); taken.append((x, y, 1.6))
    for x, y in ((6, -10.5), (10.5, -14), (4.5, -16.5)): put('tree2', x, y, rnd.uniform(-30, 30), rnd.uniform(1.0, 1.15), .4, 'pear'); taken.append((x, y, 1.6))
    for x, y in ((8, 14), (-7.5, 10.5), (17.4, 13), (37, 4), (-22.5, 1), (36, -3), (23.5, -19), (17.6, -24.6), (-9, -27), (-28, -22.6), (-32, -18), (17, 26.6), (4, 28.6), (-13, 26), (-34, 18), (33.6, 14.8), (28.6, -15.8), (31, -12.6), (7.6, -28.2), (-26.4, -26), (-37.6, -15.8)): fields(np.array([float(x)]), np.array([float(y)]))[0].max() < -.4 and put('tree3', x, y, rnd.uniform(0, 360), rnd.uniform(1.05, 1.25), .4, 'plain'); taken.append((x, y, 1.6))
    a = 0
    taken += [(-4.4, -7., 1.), (*WEST, 1.3)]
    for x, y in ((2.2, 1.1), (-20.6, -14.4), (20.4, 6.2), (-2.8, -18.6)): put('sign', x, y, 0, 1, .15); taken.append((x, y, .7))
    def tree(x, y, pines, gap, lo, hi): n = 'pine' if rnd.random() < pines else 'tree3'; put(n, x, y, rnd.uniform(0, 360), rnd.uniform(lo, hi), .4, 'pine' if n == 'pine' else 'plain'); taken.append((x, y, gap))
    for i in range(9000):  # the forest on the hill: as dense as one can still walk through. Open only at the top, toward the sea
        x, y = rnd.uniform(-51, -23), rnd.uniform(-12, 14); r = float(hillr(x, y))
        if a >= 96 or r > 1.12 or (x < LOOK[0] - 1 and abs(y - LOOK[1]) < 1.2 + .32 * (LOOK[0] - x)) or any(math.hypot(x - p, y - q) < c + .95 for p, q, c in taken) or height(x, y) < .4: continue
        f = fields(np.array([x]), np.array([y]))[0]
        if f[0] > -.5 or f[1] > -.5 or steep(np.array([x]), np.array([y]))[0] > 1.15: continue
        tree(x, y, .62, .98, 1.0, 1.45); a += 1
    print('PACK forest', a, 'trees'); a = 0
    for i in range(6000):  # looser woods around its foot, and single trees and pines along the north
        x, y = (rnd.uniform(-34, -17), rnd.uniform(-19, 9)) if i % 5 < 3 else (rnd.uniform(-34, 24), rnd.uniform(19, 32))
        if a >= 30 or not free(x, y, 1.5): continue
        tree(x, y, .7, 1.5, .95, 1.35); a += 1
    print('PACK woods', a, 'trees'); a = 0
    for i in range(3000):  # rocks in the cliff under the hill, and in the water around the lighthouse
        x, y = (rnd.uniform(-51, -40), rnd.uniform(-12, 12)) if i % 2 else (rnd.uniform(30, 45), rnd.uniform(18, 38)); h = float(height(x, y)); s = rnd.uniform(1.5, 2.7)
        if a >= 30 or not (.5 < h < 4.2 and steep(np.array([x]), np.array([y]))[0] > 1.15 if i % 2 else -1.5 < h < -.15) or any(math.hypot(x - p, y - q) < 1.0 * s + c * .6 for p, q, c in taken) or (i % 2 == 0 and x < 33 and y < 30): continue
        put(('rock1', 'rock2')[i // 2 % 2], x, y, rnd.uniform(0, 360), s, .55 * s, z=h - .22 * s); taken.append((x, y, .8 * s)); a += 1
    print('PACK cliff', a, 'rocks')
    for x, y, r in ((-29.4, 14.6, 1.15), (-19.6, 15.6, 1.2)): put('ore', x, y, rnd.uniform(-40, 40), r, .85 * r, 'ore'); taken.append((x, y, 1.4))      # the rest is down in the cave
    put('darkore', 134.4, 1.2, 10, 1.15, .95, 'dark'); taken.append((134.4, 1.2, 1.5))
    for x, y, a in ((122, 1, 20), (128, 3, 200), (134, -4.4, 100), (124, -7, 60), (131, -7.4, 300), (150, 4, 30), (104, -17, 80), (143, -30, 140)): put('ruin', x, y, a, 1.1, .55); taken.append((x, y, 1.3))
    for x, y in LAMPS: put('lamp', x, y, 0, 1, .15); taken.append((x, y, .6))
    def grow(names, n, x0, y0, x1, y1, r, kind='still', lo=1., hi=1.25, gap=1., rad=.4):  # n of them, wherever there is room in that stretch of land
        m = 0
        for _ in range(n * 50):
            x, y = rnd.uniform(x0, x1), rnd.uniform(y0, y1)
            if m < n and free(x, y, r): s = rnd.uniform(lo, hi); put(rnd.choice(names), x, y, rnd.uniform(0, 360), s, rad * s, kind); taken.append((x, y, gap)); m += 1
        print('PACK %d of %d %s' % (m, n, names[0]))
    def shorepalms(n):
        m = 0
        for _ in range(n * 80):
            x, y = rnd.uniform(88, 168), rnd.uniform(-44, 28); d = float(coast(np.array(x), np.array(y)))
            if m < n and 3 < d < 9 and all(math.hypot(x - p, y - q) > c + 1.6 for p, q, c in taken) and fields(np.array([x]), np.array([y]))[0][0] < -.8 and abs(y + 8) > 3: put('palm', x, y, rnd.uniform(0, 360), rnd.uniform(1., 1.3), .3, 'palm'); taken.append((x, y, 1.)); m += 1
    shorepalms(30); grow(('palm',), 26, 92, -40, 164, 24, 1.2, 'palm', 1., 1.3, 1.2, .3); grow(('fern1', 'fern2'), 46, 92, -40, 164, 24, .4, rad=0, gap=.5); grow(('broad1', 'broad2'), 26, 92, -40, 164, 24, .4, rad=0, gap=.5); grow(('rock1', 'rock2'), 16, 92, -40, 164, 24, .8, rad=.6)
    grow(('tree3',), 26, -34, 30, 46, 86, 1.6, 'plain', 1.05, 1.3, 1.7); grow(('pine',), 14, -34, 30, 46, 86, 1.5, 'pine', .95, 1.35, 1.6); grow(('tree1',), 3, -12, 44, 24, 68, 1.4, 'apple', 1., 1.15, 1.6); grow(('tree2',), 2, -12, 44, 24, 68, 1.4, 'pear', 1., 1.15, 1.6)
    for x, y in ((-3.9, 4.4), (4.0, 3.2), (11.6, -9.4)): taken.append((x, y, 1.))      # the benches come last, see below
    put('stump', -4.4, -7.0, 0, 1, .5); PTS.append(('stump', -4.4, float(height(-4.4, -7)) + .52, 7., 0)); put('stump', *WEST, 0, 1.1, .55, z=float(height(*WEST)) - .06); PTS.append(('stump', WEST[0], float(height(*WEST)) + .51, -WEST[1], 0))
    for i in range(3): put('fence', 24. + i, 7.4, 0, 1, 0);
    rect(25.5, 7.4, 1.6, .12)
    for i in range(5): put('fence', -20.5 + i, 7.6, 0, 1, 0)
    rect(-18, 7.6, 2.6, .12); a = 0
    for i in range(3000):
        if a >= 72: break
        x, y = rnd.uniform(-46, 42), rnd.uniform(-31, 84)
        if free(x, y, .8): put(rnd.choice(('bush1', 'bush2')), x, y, rnd.uniform(0, 360), rnd.uniform(.85, 1.35), .55); taken.append((x, y, .9)); a += 1
    a = 0
    for i in range(9000):
        if a >= 820: break
        x, y = (rnd.uniform(-49, 44), rnd.uniform(-34, 86)) if a % 5 else (rnd.uniform(92, 164), rnd.uniform(-40, 24)); f = fields(np.array([x]), np.array([y]))[0]
        if f.max() > -.2 or height(x, y) < .2 or any(math.hypot(x - p, y - q) < c * .75 for p, q, c in taken[:10]) or any(math.hypot(x - p, y - q) < c * .5 for p, q, c in taken[10:]): continue
        put(rnd.choice(('tuft1', 'tuft2', 'tuft1', 'flowerp', 'flowerw', 'flowery', 'flowerb')) if a % 5 else rnd.choice(('tuft1', 'tuft2')), x, y, rnd.uniform(0, 360), rnd.uniform(.9, 1.5), 0, 'deco'); a += 1
    for i in range(40):
        t = rnd.uniform(-1.3, 2.4); x = POND[0] + POND[2] * 1.03 * math.cos(t); y = POND[1] + POND[3] * 1.03 * math.sin(t)
        if i < 11: put(rnd.choice(('reeds1', 'reeds2')), x, y, rnd.uniform(0, 360), rnd.uniform(.9, 1.2), 0, 'deco')
    for x, y in ((14.2, -5.8), (15.6, -6.3), (19.8, -2.2), (20.6, -5.2), (18.4, -6.2)): put('lily', x, y, rnd.uniform(0, 360), rnd.uniform(.9, 1.3), 0, 'water', z=WL + .02)
    for i in range(420):
        x, y = (rnd.uniform(-50, 46), rnd.uniform(-37, 90)) if i % 3 else (rnd.uniform(88, 168), rnd.uniform(-44, 28)); d = float(coast(np.array(x), np.array(y)))
        if .5 < d < 5 and all(math.hypot(x - p, y - q) > c + .9 for p, q, c in taken) and fields(np.array([x]), np.array([y]))[0][0] < -.6 and abs(y + 9) > 2.4 and not (-24 < x < -10 and y < -24): taken.append((x, y, .8)); put(rnd.choice(('rock1', 'rock2')), x, y, rnd.uniform(0, 360), rnd.uniform(.7, 1.4), .6);
    for x, y in ((-3.4, -1.), (-11.6, 14), (33, 1)): put('rock2', x, y, rnd.uniform(0, 360), .8, .5)
    benches(((-4.4, 2.6), (4.6, 1.8), (11.6, 2.6), (-36, 2.4), (29, 16.6), (3, 26.8), (15, -16.6), (-8.4, -24), (4.4, 49), (8.6, 63), (-11, 56), (24, 57), (112, -8), (133, 15)), fields, height)
    for x, y, n, s, a in ((-107, 210, 'isle1', 38, 0), (-20, 270, 'isle2', 34, 20), (136, 256, 'isle1', 38, 40), (266, 153, 'isle2', 44, 0), (-194, 44, 'isle1', 32, 80), (25, -229, 'isle2', 44, 10), (272, -102, 'isle1', 34, 70), (-140, -136, 'isle2', 34, 50)): put(n, x, y, a, s, 0, z=-.6)
    # the museum: the hall at x = 300, then a wing every 40 meters. Never seen together, one walks through a fade
    H = 300.; q = lambda n, x, y, yaw=0: put(n, x, y, yaw, 1, 0, 'hall', z=0); block = lambda x, y, r: PTS.append(('block', x, 0, -y, r)); q('hall', H, 0); q('emblems', H, 0); q('guestbook', H + 3.3, -6.0); wa = math.radians(20); q('workbench', H - 10., -5.2, 20); PTS.append(('work', H - 10., .966, 5.2, wa)); [block(H - 10. + k * math.cos(wa), -5.2 + k * math.sin(wa), .48) for k in (-.72, 0, .72)]; PTS.append(('hall', H, 0, 0, 0)); PTS.append(('guestbook', H + 3.3, 0, 6.0, 0)); block(H + 3.3, -6.0, .45)
    q('desk', H + 10., -5.2, -20); PTS.append(('desk', H + 10., 0, 5.2, 0)); [block(H + 10. + k * math.cos(wa), -5.2 - k * math.sin(wa), .5) for k in (-.8, 0, .8)]; PTS.append(('middle', H, 0, 2, 0)); block(H, -2, 1.75); [block(H + s * x, y, r) for s in (-1, 1) for x, y, r in ((7.9, 9.2, .4), (6.75, 9.25, .5), (15.8, 13.8, .5), (15.9, 2.0, .5))]
    for x, y, z, a in Mu.DOORS: PTS.append(('wdoor', H + x, z, -y, math.radians(a)))
    for x, y, z, a in Mu.RDOORS: PTS.append(('rdoor', H + x, z, -y, math.radians(a)))
    row = lambda X, x, y, a, l, r: [block(X + x + k * l * math.cos(math.radians(a)), y + k * l * math.sin(math.radians(a)), r) for k in (-1, 0, 1)]
    for i, n in enumerate(Ro.NAMES):  # the rooms come after the wings
        X = H + 40 * (len(Mu.NAMES) + i + 1); q('s_' + n, X, 0); q('d_' + n, X, 0)
        if n == 'office': row(X, 0, .9, 0, .62, .60)
        if n == 'green': block(X, .9, .72)
        if n == 'tank': row(X, -2.3, -.2, 0, .6, .28); row(X, 2.3, -.2, 0, .6, .28)
        if n == 'archive': row(X, 0, .9, 0, .62, .60); block(X + 1.55, .35, .36)
        if n == 'obs': block(X, .9, .58); row(X, -3.0, 1.95, 52, .55, .42); row(X, 2.95, 1.75, -48, .58, .40); block(X - 2.35, 1.35, .22)
    for i, n in enumerate(Mu.NAMES): X = H + 40 * (i + 1); q('s_' + n, X, 0); q('d_' + n, X, 0); PTS.append(('stand', X, 0, -.9, 0)); block(X, .9, .55); Ga.layout(q, X, n)
    for i, p in enumerate(FRUIT): PTS.append(('fruit', p[0], p[2], -p[1], 0))
    Pl.layout(sys.modules['__main__'])

def landing():
    """a clearing on the green of the quarter, west of the well: where the saucer comes down. Taken out of the finished layout, so everything else stays where it was"""
    cx, cy = -4.2, QUARTER[1]; near = lambda q, r: math.hypot(q[1] - cx, q[2] - cy) < r
    def by(q, x, y, r): k = max(0, min(1, ((q[1] - cx) * x + (q[2] - cy) * y) / (x * x + y * y))); return math.hypot(q[1] - cx - x * k, q[2] - cy - y * k) < r      # that close to the line from the saucer to there
    view = lambda q: q[0].startswith(('tree', 'pine')) and (by(q, 10.6, -5.6, 2.8) or by(q, 7.5, 0, 3.6))      # no crown in front of the landing, nor over the ramp and the steps
    gone = [q for q in INST if near(q, 3.9 if q[6] or q[0].startswith(('tree', 'pine', 'bush', 'rock')) else 2.9) or view(q) or by(q, 7.2, 0, .85)]; INST[:] = [q for q in INST if q not in gone]
    print('PACK landing place cleared of', ' '.join(q[0] for q in gone) or 'nothing', 'on ground from %.2f to %.2f' % (min(float(height(cx + a, cy + b)) for a in (-2, 0, 2) for b in (-2, 0, 2)), max(float(height(cx + a, cy + b)) for a in (-2, 0, 2) for b in (-2, 0, 2)))); PTS.append(('ufo', cx, float(height(cx, cy)), -cy, 0))

# ------------------------------------------------------------------ pictures
def jpg(name, a, q, size=None):
    """numpy picture, top row first, 0..1, saved as it is"""
    h, w = a.shape[:2]; px = np.ones((h, w, 4), np.float32); px[..., :3] = np.clip(a[..., :3], 0, 1); b = bpy.data.images.new(name, w, h, alpha=False); b.colorspace_settings.name = 'sRGB'; b.pixels.foreach_set(px[::-1].ravel()); f = os.path.join(DATA, name + '.jpg')
    if size: b.scale(*size)
    b.file_format = 'JPEG'; b.filepath_raw = f; b.save(filepath=f, quality=q); bpy.data.images.remove(b); print('PACK picture', name, os.path.getsize(f) // 1024, 'KB')
def load(path):
    b = bpy.data.images.load(path, check_existing=False); w, h = b.size; a = np.empty(w * h * 4, np.float32); b.pixels.foreach_get(a); bpy.data.images.remove(b); return a.reshape(h, w, 4)[::-1].copy()
def textures():
    for n in FULL + DET:
        f = os.path.join(W.TEX, n + '.png')
        W.MADE.discard(n); W.image(n)
        a = load(f); big = n in ('grass', 'path', 'sand', 'soil', 'water', 'leafcard', 'shingle', 'blocks', 'bark', 'stone', 'plaster', 'rock', 'boards', 'planks', 'wood'); jpg('t_' + n, a, 70 if n in FULL else 72, None if big else (512, 512))
        if n == 'leafcard': jpg('t_leafalpha', np.repeat(a[..., 3:], 3, 2), 85, (512, 512))
def sky():  # clouds all the way round: red says where, green how bright. Bottom edge is the horizon
    h, w = 512, 2048; y, x = np.mgrid[0:h, 0:w].astype(float); m = np.zeros((h, w)); hg = np.zeros((h, w)); rng = np.random.default_rng(12); wx = (fbm(h, w, 60, 3) - .5) * 20; wy = (fbm(h, w, 60, 8) - .5) * 16
    for c in range(17):
        cx = (c + rng.uniform(-.3, .3)) * w / 17; far = rng.random(); cy = 455 - 330 * far ** 1.4; s = .5 + .75 * far + rng.uniform(-.1, .25)
        for i in range(26): a = float(np.clip(rng.normal(0, 1), -1.7, 1.7)); r = rng.uniform(16, 40) * s * math.exp(-a * a * .35); px = cx + a * 74 * s; py = cy - rng.random() * 52 * s * math.exp(-a * a * .8); dx = (x + wx * sst(0, 80, np.minimum(x, w - x)) - px + w / 2) % w - w / 2; d = 1 - (dx ** 2 + (y + wy - py) ** 2) / r ** 2; hg = np.maximum(hg, np.sqrt(np.clip(d, 0, 1)) * r); m = np.maximum(m, sst(0, .35, d) * sst(cy + 9 * s, cy - 4 * s, y + wy * .3))
    q = np.concatenate([hg[:, -64:], hg, hg[:, :64]], 1).astype(np.float32); q = blur(q, 4)[:, 64:-64]; l = np.clip(.72 + (q - np.roll(q, (5, 5), (0, 1))) * .05, 0, 1); jpg('sky', np.stack([m, l, m * 0], 2), 88)
def tool_icon(n, f):  # the same tools, only stubbier, so they can be told apart when small
    def g():
        if n.startswith('net'): I.net(n == 'net2', -.42); return
        k, turn = dict(rod=((3.4, 1, 3.4), 90), shovel=((1.75, 1, 1.75), 0), pick=((2.1, 1, 1.25), 90), det=((1.7, 1, 1.7), 0), dart=((1.9, 1, 1.9), -90))[n.rstrip('2')]      # the rifle lies with its scope up
        with at(R(108 if n.startswith('shovel') else 0), R(turn, 'Y'), S(*k)): f()      # the shovel stands on its blade, down on the left where the key's number doesn't cover it
    return g
def icons():
    W.material = REAL_MATERIAL; W.MADE.update(f[:-4] for f in os.listdir(W.TEX)); W.C.update(C); sc = st.reset(); W.material = REAL_MATERIAL; st.B = W.Bag(); nx, ny = 8, 17; cells = [(f, I.FLAT.get(n, (0, 0))) for n, f in zip(I.NAMES, I.ITEMS)] + [((lambda b=n == 'cam2': I.camera_(b)), (-24, 6)) if n.startswith('cam') else (tool_icon(n, f), 'tool') for n, f in I.TOOLS.items()] + [(hand, (0, 0)), (I.coin, (0, 0)), (boat, (30, 0)), (lambda: (flat0(), st.museum(0, 0)), (0, 0)), (I.apple, (0, 0)), (I.brush, (0, 0)), (I.star, (0, 0))] + [(f, (0, 0)) for f in I.EXTRA] + Pl.icons() + Al.icons()      # 17 rows: IC_ROWS in src\ui.h
    spans = []; real = W.ORIG['mesh']
    def painted(name):  # every icon gets its palette colors by itself, the textures are still found by the old ones
        B = st.B; c0 = B.c; c = np.array(c0, float)
        for a, b in spans: c[a:b, :3] = Pal.of(c[a:b, :3], 'icon')
        B.c = c; ob = real(name); B.c = c0; return ob
    cam = Vector((0, -8, 4.4)).normalized(); up = Vector((0, 0, 1)); right = Vector((1, 0, 0)); cu = right.cross(-cam).normalized() * -1; cu = cu if cu.z > 0 else -cu
    for i, (f, pose) in enumerate(cells):
        keep = st.B; st.B = W.Bag(); M = R(-38, 'Y') @ R(-90, 'X') @ R(180, 'Y') if pose == 'tool' else R(pose[1], 'X') @ R(pose[0]); st.B.push(M); f(); V = np.concatenate(st.B.v); r = np.array(right); u = np.array(cu); a = V @ r; b = V @ u; k = .80 / max(np.ptp(a), np.ptp(b)); ox = (i % nx + .5) - nx / 2; oy = ny / 2 - (i // nx + .5)
        c = right * (ox - k * (a.max() + a.min()) / 2) + cu * (oy - k * (b.max() + b.min()) / 2); st.B = keep; st.B.push(T(*c) @ S(k) @ M); n0 = len(st.B.c); f(); st.B.pop(); spans.append((n0, len(st.B.c)))
    old = W.ORIG['mesh']; W.ORIG['mesh'] = painted; ob = W.mesh('icons'); W.ORIG['mesh'] = old; st.lights(sc, sun=4.4, amb=.95, col=(1, .93, .78), sky=(.72, .85, 1), rot=(47, 0, -40), ang=4); ob.visible_shadow = True; cd = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', cd); sc.collection.objects.link(o); sc.camera = o; cd.type = 'ORTHO'; cd.ortho_scale = max(nx, ny); o.location = cam * 30; o.rotation_euler = (-cam).to_track_quat('-Z', 'Y').to_euler(); cd.clip_end = 100; sc.render.resolution_x = 1024; sc.render.resolution_y = 128 * ny; sc.render.resolution_percentage = 100
    a = st.shoot(sc, 'icons', 96, False); al = np.clip(a[..., 3:], 0, 1); c = a[..., :3] / np.maximum(al, .02) * .80; c = c * (1 + c * .22) / (1 + c * .60) * 1.2; im = np.clip(enc(c), 0, 1); g = st.lum(im)[..., None]; im = np.clip(g + (im - g) * 1.13, 0, 1)
    m = al[..., 0]; fill = blur((im * al).astype(np.float32), 3) / np.maximum(blur(al.astype(np.float32), 3), .01); jpg('icons', im * al + fill * (1 - al), 90); jpg('iconsa', np.repeat(al, 3, 2), 90); jpg('sheet', (im * al + hx('dfe9ef') * (1 - al)), 92)
def hand():
    Hd.put('icon', 'skin'); lathe([(.02, -.34), (.23, -.33), (.255, -.29), (.255, -.12), (.23, -.08), (.15, -.075)], C['coat'], 24)

# ------------------------------------------------------------------ all of it
def squeeze(raw):
    """Windows' own compression (LZMS), which the game undoes with cabinet.dll"""
    import ctypes as ct
    d = ct.WinDLL('cabinet'); h = ct.c_void_p(); n = ct.c_size_t(); buf = ct.create_string_buffer(len(raw) + 65536); d.Compress.argtypes = [ct.c_void_p, ct.c_char_p, ct.c_size_t, ct.c_void_p, ct.c_size_t, ct.POINTER(ct.c_size_t)]
    if not d.CreateCompressor(5, None, ct.byref(h)) or not d.Compress(h, raw, len(raw), buf, len(buf), ct.byref(n)): raise SystemExit('cannot compress')
    return buf.raw[:n.value]
def main():
    st.LOW = False; sc = st.reset()
    marks = FRUIT; model('tree1', tree_(('leaf', 'leaf2'), 1, marks), True); model('tree2', tree_(('leaf', 'leaf'), 5, marks), True); model('tree3', tree_(('leaf', 'leaf2'), 9, []), True); model('treebare', bare, ao=0); model('pine', pine, True); model('bush1', bush(1), True); model('bush2', bush(4), True); [model(n, f) for n, f in Pa.models().items()]
    model('museum', museum); model('cottage1', cottage('wall', 'roof')); model('cottage2', cottage('wall2', 'roof')); model('cottage3', cottage('wall', 'roof2')); model('cottage4', cottage('awna', 'roof')); model('cottage5', cottage('petalb', 'slate2')); model('cottage6', cottage('scarf', 'slate')); model('stall', stall); model('dock1', dock(30), ground=False); model('dock2', dock(26), ground=False); model('dock3', dock(14), ground=False); model('boat', boat, ground=False); model('oar', oar, ground=False, ao=0)
    for n, f in dict(lamp=lamp, fence=fence, reeds1=reeds(1), reeds2=reeds(2), tuft1=tuft(1), tuft2=tuft(2), flowerp=flower('pink', 'gold'), flowerw=flower('white', 'gold'), flowery=flower('gold', 'bark'), flowerb=flower('petalb', 'white'), rock1=rocky(2, 'rock'), rock2=rocky(8, 'rock'), ore=ore, darkore=darkore, crack=crack, hole=hole, ruin=ruin, sign=signpost, bench=bench, stump=stump, plinth=plinth, guestbook=guestbook, workbench=workbench, board=board, sheet=sheet, desk=counterdesk).items(): model(n, f, ao=0 if n in ('tuft1', 'tuft2', 'flowerp', 'flowerw', 'flowery', 'flowerb', 'plinth', 'guestbook', 'workbench', 'board', 'sheet', 'desk', 'bench', 'fence') else 1.2)
    model('hall', Mu.hall, ground=False, ao=0); model('emblems', Mu.emblems, ground=False, ao=.2); model('doors', Mu.doors, ground=False, ao=.3); model('gate_l', Mu.gate_l, ground=False, ao=0); model('gate_r', Mu.gate_r, ground=False, ao=0); model('gatelock', Mu.gatelock, ground=False, ao=0)  # big flat boxes get no ao: their hidden corners would darken whole walls
    for n, (s, d) in zip(Mu.NAMES, Mu.ROOMS): model('s_' + n, s, ground=False, ao=0); flat0(); model('d_' + n, d, n in Mu.LEAFY, ground=False, ao=.7)
    for n, (s, d) in zip(Ro.NAMES, Ro.ROOMS): model('s_' + n, s, ground=False, ao=0); flat0(); model('d_' + n, d, n == 'green', ground=False, ao=.7)
    for n, f in dict(sprout=Ro.sprout, shrub=Ro.shrub, slitday=Ro.slit(False), slitnight=Ro.slit(True), scope1=Ro.scope1, scope2=Ro.scope2, skyframe=Ro.skyframe).items(): model(n, f, ground=False, ao=.3 if 'scope' in n else 0)
    model('post', post, ground=False, ao=0); model('lily', lily, ground=False, ao=.3); model('isle1', isle('isle', .16, 2), ground=False, ao=0); model('isle2', isle('isle2', .2, 5), ground=False, ao=0); model('fishshadow', shadowfish, ground=False, ao=0); model('bobber', I.bobber, ground=False, ao=0)
    for n, f in zip(I.NAMES, I.ITEMS): model('i_' + n, f, stand=True, ao=.8)
    for n in K.names(): model('f_' + n, K.FAMS[n], stand=True, ao=.8)
    for n, (f, ao) in {**Ha.models(), **Ga.models(), **Se.models(), **Is.models()}.items(): flat0(); model(n, f, ground=False, ao=ao)
    for n, f in I.TOOLS.items(): model('h_' + n, f, ground=False, ao=.25)
    for n in (1, 2): model('h_nethang%d' % n, lambda: I.net(n == 2, hang=True), ground=False, ao=.25)
    person('cur', 'coat', 'pants', 'boot', 'skin', 'hair', 'straw', 'curator'); person('shop', 'shirt2', 'skirt', 'boot', 'tan', 'gray', 'bun', 'apron'); person('va', 'shirt', 'pants', 'bag', 'dskin', 'seed', 'cap', 'shirt'); person('vb', 'petalb', 'white', 'band', 'skin', 'blond', 'curls', 'dress')
    person('taxi', 'linen', 'tweed', 'boot', 'skin', 'rusty', 'bowler', 'vest'); person('bota', 'linen', 'pants', 'w3', 'dskin', 'seed', 'kerchief', 'garden'); person('arch', 'khaki', 'pants', 'bag', 'tan', 'seed', 'pith', 'digger'); person('anti', 'plum', 'camb', 'camb', 'skin', 'silver', 'top', 'dealer')
    person('skip', 'white', 'pants', 'bag', 'tan', 'silver', 'bucket', 'skipper'); person('brook', 'white', 'skirt', 'boot', 'skin', 'rusty', 'visor', 'skipper'); person('cliff', 'white', 'camb', 'boot', 'dskin', 'seed', 'beanie', 'skipper'); person('sandy', 'white', 'khaki', 'bag', 'tan', 'blond', 'band', 'skipper'); person('pearl', 'white', 'plum', 'camb', 'skin', 'silver', 'pearl', 'skipper'); 
    # those one meets elsewhere and who may move to town (src\neighbors.inc), and three who walk the streets of the city
    person('marlo', 'shirt', 'khaki', 'bag', 'tan', 'rusty', 'bucket', 'shirt'); person('bram', 'skirt', 'tweed', 'boot', 'skin', 'rusty', 'miner', 'vest'); person('zara', 'awnc', 'wine', 'bag', 'dskin', 'seed', 'kerchief', 'dress'); person('odet', 'plum', 'camb', 'camb', 'skin', 'silver', 'bun', 'dress')
    person('tomas', 'capg', 'khaki', 'boot', 'dskin', 'seed', 'pith', 'shirt'); person('inga', 'scarf', 'linen', 'boot', 'skin', 'blond', 'fur', 'dress'); person('rocco', 'linen', 'tweed', 'camb', 'tan', 'seed', 'goggles', 'garden'); person('willa', 'awna', 'pants', 'boot', 'skin', 'silver', 'straw', 'garden')
    person('citya', 'awnb', 'tweed', 'camb', 'tan', 'seed', 'bowler', 'dealer'); person('cityb', 'awn', 'camb', 'boot', 'dskin', 'seed', 'bun', 'dress'); person('cityc', 'khaki', 'pants', 'bag', 'skin', 'blond', 'curls', 'shirt')
    person('ollo', 'alshirt', 'khaki', 'alstrap', 'alskin', 'alskin2', 'none', 'tourist')      # who comes out of the saucer (src\alien.inc)
    person('atlas', 'shirt', 'khaki', 'bag', 'tan', 'rusty', 'guide', 'guide')      # the travel guide next to the museum (src\guide.inc)
    model('skipstone', I.skipstone, ground=False, ao=0); model('perfectstone', I.perfectstone, ground=False, ao=0)
    flat0()
    for n, (f, cards, ao) in Pl.models().items(): model(n, f, bool(cards), ground=n not in Pl.FREE and not n.startswith('a_'), ao=ao)
    for n, (f, ao) in Al.models().items(): model(n, f, ground=n in ('ufolegs', 'ufocamp'), ao=ao)
    for n, (f, cards, ao) in [*Gr.models().items(), *Dr2.models().items()]: model(n, f, cards, ground=False, ao=ao)
    layout(); landing(); Pa.share(INST)
    # the ground: height, what grows there, and how much sky it sees
    def grid_of(x0, y0, step, nx, ny, height, fields, oy, mine):
        x = x0 + np.arange(nx) * step; y = y0 + np.arange(ny) * step; X, Y = np.meshgrid(x, y); H = height(X.ravel(), Y.ravel()); F = fields(X.ravel(), Y.ravel()); V = []
        for n, px, py, pz, yaw, s, rad, k in INST:
            if not mine(px, py) or k in (10, 11) or n.startswith('isle') or n == 'ropeline' or n not in SOLID: continue
            a = math.radians(yaw); p = SOLID[n] * s; V.append(np.stack([p[:, 0] * math.cos(a) - p[:, 1] * math.sin(a) + px, p[:, 0] * math.sin(a) + p[:, 1] * math.cos(a) + py - oy, p[:, 2] + pz], 1))
        gx, gy = np.gradient(H.reshape(ny, nx), step)[::-1]; N = np.stack([-gx.ravel(), -gy.ravel(), np.ones(nx * ny)], 1); N /= np.linalg.norm(N, axis=1)[:, None]; P = np.stack([X.ravel(), Y.ravel(), H + .02], 1); A = np.ones(nx * ny); land = (H > -.8) & (H < 12)
        lo = np.array([v[:, :2].min(0) for v in V]); hi = np.array([v[:, :2].max(0) for v in V]); B = 40.; tx = np.floor((P[:, 0] - x0) / B).astype(int); ty = np.floor((P[:, 1] - y0) / B).astype(int)
        for i in range(tx.max() + 1):  # square by square, all of it at once would take gigabytes
            for j in range(ty.max() + 1):
                a = np.array([x0 + i * B, y0 + j * B]) - 2.7; near = [v for v, l, h in zip(V, lo, hi) if (h > a).all() and (l < a + B + 5.4).all()]
                if not near: continue
                me = land & (tx == i) & (ty == j); t = np.zeros(len(P), bool); q = P[:, :2]
                for v, l, h in zip(V, lo, hi):      # only what has something close by
                    if (h > a).all() and (l < a + B + 5.4).all(): t |= me & (q > l - 2.6).all(1) & (q < h + 2.6).all(1)
                if t.any(): A[t] = occl(bvh_of(np.concatenate(near), False), P[t], N[t], 2.6, 24)
        print('PACK ground', nx, ny, 'height', round(float(H.min()), 2), round(float(H.max()), 2))
        # written with north at the top, the way the game's z runs
        idx = np.arange(nx * ny).reshape(ny, nx)[::-1].ravel(); return struct.pack('<IIfff', nx, ny, x0, -(y0 + oy + (ny - 1) * step), step) + (np.round(H[idx] * 512).astype('<i2').tobytes()) + b''.join(np.round(np.clip(F[idx][:, k], -1, 1) * 127).astype('i1').tobytes() for k in range(3)) + np.round(np.clip(A[idx], 0, 1) * 255).astype('u1').tobytes()
    GR = [grid_of(X0, Y0, STEP, NX, NY, height, fields, 0, lambda x, y: x < 200 and y > -400)]
    for k in range(2, Pl.PLACES): h = Pl.STEP * (Pl.N - 1) / 2; GR.append(grid_of(-h, -h, Pl.STEP, Pl.N, Pl.N, lambda x, y, k=k: Pl.height(k, x, y), lambda x, y, k=k: Pl.fields(k, x, y), -1000. * k, lambda x, y, k=k: abs(y + 1000 * k) < 100 and abs(x) < 100))
    if not KEEP: textures(); sky()
    if not KEEP or 'icons' in sys.argv or not os.path.exists(os.path.join(DATA, 'icons.jpg')): icons()
    pics = ['t_' + n for n in FULL + DET] + ['t_leafalpha', 'sky', 'icons', 'iconsa']; o = [struct.pack('<I', len(MODELS))]; vo = io = 0; names = list(MODELS)
    for n in names: m = MODELS[n]; o.append(struct.pack('<16s4I10f', n.encode(), vo, len(m['v']), io, len(m['i']), *[float(q) for q in m['b']])); vo += len(m['v']); io += len(m['i'])
    # places and texture places as 16 bit steps inside each model's own box, a third smaller than floats
    def small(m):
        v = m['v']; w = np.zeros(len(v), dtype=[('p', '<u2', 3), ('uv', '<u2', 2), ('n', 'i1', 4), ('c', 'u1', 4), ('m', 'u1', 4)]); head = []
        for k in ('p', 'uv'): a = v[k].astype(np.float64); lo = a.min(0); st = np.maximum((a.max(0) - lo) / 65535, 1e-12); w[k] = np.clip(np.round((a - lo) / st), 0, 65535); head += [*lo, *st]
        for k in ('n', 'c', 'm'): w[k] = v[k]
        return struct.pack('<10f', *head), w
    # one kind of number after the other, each as the step from the one before it: that packs to half the size
    def steps(a): a = a.astype('<u2'); d = np.diff(a, prepend=a.dtype.type(0)).astype('<u2'); return (d >> 8).astype('u1').tobytes() + (d & 255).astype('u1').tobytes()
    S = [small(MODELS[n]) for n in names]; o.append(struct.pack('<II', vo, io)); o += [s[0] for s in S]; A = np.concatenate([s[1] for s in S])
    for k, c in (('p', 3), ('uv', 2)): o += [steps(A[k][:, j]) for j in range(c)]
    for k in ('n', 'c', 'm'): o += [A[k][:, j].tobytes() for j in range(4)]
    o.append(steps(np.concatenate([MODELS[n]['i'] for n in names]))); q = sum(len(b) for b in o); o.append(b'\0' * (-q % 4)); o.append(struct.pack('<I', len(GR))); o += GR; o.append(struct.pack('<I', len(INST)))
    for n, px, py, pz, yaw, s, rad, k in INST: o.append(struct.pack('<I6fI', names.index(n), px, pz, -py, math.radians(yaw), s, rad, k))
    o.append(struct.pack('<I', len(RECT))); o += [struct.pack('<7f', *r) for r in RECT]; o.append(struct.pack('<I', len(PTS))); o += [struct.pack('<16s4f', p[0].encode(), *p[1:]) for p in PTS]; raw = b''.join(o); z = squeeze(raw); print('PACK models and ground %.2f MB, squeezed %.2f MB' % (len(raw) / 1e6, len(z) / 1e6)); o = [struct.pack('<4sII', b'HGP3', len(raw), len(z)), z, b'\0' * (-len(z) % 4), struct.pack('<I', len(pics))]
    for n in pics: b = open(os.path.join(DATA, n + '.jpg'), 'rb').read(); o.append(struct.pack('<16sI', n.encode(), len(b))); o.append(b + b'\0' * (-len(b) % 4))
    b = b''.join(o); open(os.path.join(DATA, 'pack.bin'), 'wb').write(b); print('PACK vertices %d indices %d instances %d, %.2f MB' % (vo, io, len(INST), len(b) / 1e6)); print('PACK DONE')
main()
