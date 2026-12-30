# stage.py - borrows the real models of the sweatshop's games, poses them and renders comic panels. Runs inside Blender, only reads from the other projects.
# Meters, y up, everybody looks toward +z (their right hand is at -x), like in the games. put() turns that into Blender's z-up world.
import sys, os, math, struct, json, time, importlib.util, numpy as np
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); SHOP = os.path.dirname(os.path.dirname(HERE)); OUT = os.path.join(HERE, 'obj'); os.makedirs(OUT, exist_ok=True)
MYARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
if '--' in sys.argv: sys.argv = sys.argv[:sys.argv.index('--')]
sys.path.insert(0, os.path.join(SHOP, 'tall-order', 'tools'))
from kit import *
import bpy
from mathutils import Matrix, Vector, Quaternion
import OpenImageIO as oiio
FONTS = os.path.join(SHOP, 'fonts', 'ttf')
UP = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))      # y-up to z-up
def module(name, path):
    s = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m

def gpu():                       # OPTIX needs a newer driver than this PC has, CUDA works
    p = bpy.context.preferences.addons['cycles'].preferences
    for k in ('CUDA', 'OPTIX'):
        try: p.compute_device_type = k; p.get_devices()
        except Exception: continue
        if any(d.type == k for d in p.devices):
            for d in p.devices: d.use = d.type == k
            bpy.context.scene.cycles.device = 'GPU'; print('GPU', k, flush=True); return
# ---------------------------------------------------------------- materials
def lin(c): c = np.clip(np.asarray(c, float), 0, 1); return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def nodes(name):
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; return m, t, next(x for x in t.nodes if x.type == 'BSDF_PRINCIPLED')
_mat = {}
def vmat(glass=False):          # color, roughness, metal and glow come from the points
    k = 'glass' if glass else 'solid'
    if k in _mat: return _mat[k]
    m, t, b = nodes(k); a = t.nodes.new('ShaderNodeAttribute'); a.attribute_name = 'c'; t.links.new(a.outputs['Color'], b.inputs['Base Color']); t.links.new(a.outputs['Alpha'], b.inputs['Roughness']); c = t.nodes.new('ShaderNodeAttribute'); c.attribute_name = 'm'; s = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(c.outputs['Color'], s.inputs[0]); t.links.new(s.outputs[0], b.inputs['Metallic']); t.links.new(s.outputs[1], b.inputs['Emission Strength']); t.links.new(a.outputs['Color'], b.inputs['Emission Color'])
    if glass: b.inputs['Alpha'].default_value = .30
    _mat[k] = m; return m
def flat(col, ro=.8, glow=0., me=0., alpha=1.):
    k = (col, ro, glow, me, alpha)
    if k in _mat: return _mat[k]
    m, t, b = nodes('flat'); c = (*lin(hexc(col)), 1); b.inputs['Base Color'].default_value = c; b.inputs['Roughness'].default_value = ro; b.inputs['Metallic'].default_value = me; b.inputs['Alpha'].default_value = alpha
    if glow: b.inputs['Emission Color'].default_value = c; b.inputs['Emission Strength'].default_value = glow
    _mat[k] = m; return m
def picture(name, A):           # numpy picture (h, w, 3), first row at the top, to an image
    h, w = A.shape[:2]; im = bpy.data.images.new(name, w, h); q = np.ones((h, w, 4), np.float32); q[..., :A.shape[2]] = A; im.pixels.foreach_set(q[::-1].reshape(-1)); im.pack(); return im
def texmat(name, im, ro=.8, glow=0., alpha=False, near=False):
    m, t, b = nodes(name); i = t.nodes.new('ShaderNodeTexImage'); i.image = im; u = t.nodes.new('ShaderNodeUVMap'); u.uv_map = 'uv'; t.links.new(u.outputs[0], i.inputs[0]); t.links.new(i.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = ro
    if glow: t.links.new(i.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = glow
    if alpha: t.links.new(i.outputs[1], b.inputs['Alpha'])
    return m
def _walls():
    y, x = np.mgrid[0:512, 0:512]; q = np.stack([x, y], 2) / 256.; q[..., 1] = 2 - q[..., 1]; i = np.floor(q); f = q - i - .5; fl = (i.sum(2) % 2); f[..., 1] += (fl - .5) * .16; d = np.abs(f) - .16; r = np.hypot(np.maximum(d[..., 0], 0), np.maximum(d[..., 1], 0)) + np.minimum(d.max(2), 0)
    A, B, C, D = [np.array(c) for c in ((.94, .84, .64), (.86, .52, .18), (.68, .27, .11), (.36, .17, .09))]; o = np.tile(A, (512, 512, 1)); m = lambda e: np.clip((e - r) / .012 + .5, 0, 1)[..., None]
    for e, c in ((.20, B), (.11, C), (.02, None), (-.07, B)): k = np.where(fl[..., None] > .5, D, A) if c is None else c; o = o * (1 - m(e)) + k * m(e)
    paper = picture('paper', o); ck = np.floor(x / 256) + np.floor(y / 256); n = noise(x / 60., y / 60., x * 0., 3) * .6 + noise(x / 18., y / 18., x * 0., 5) * .4; g = np.minimum(np.abs((x + 128) % 256 - 128), np.abs((y + 128) % 256 - 128)) < 3
    fl2 = np.where((ck % 2)[..., None] > .5, np.array((.70, .24, .15)), np.array((.95, .86, .68))) * (.86 + .24 * n)[..., None]; fl2[g] *= .6; lino = picture('lino', fl2)
    w = np.floor(x / 64); gr = noise(x / 4., y / 90., w * 7, 2) * .6 + noise(x / 12., y / 140., w * 3, 4) * .4; pn = np.array((.46, .22, .12)) * ((.70 + .5 * gr) * (.85 + .3 * ((w * 37 % 11) / 11)))[..., None]; pn[np.abs((x + 32) % 64 - 32) < 3] *= .35; wood = picture('panel', pn)
    return {22: (texmat('paper', paper, .9), 1.12), 20: (texmat('lino', lino, .35), 1.2), 21: (texmat('panel', wood, .5), 1.28)}

# ---------------------------------------------------------------- objects
LIVE = []; _index = [1]
def put(o, M=None, keep=False, index=None):
    o.matrix_world = UP @ (Matrix(M) if M is not None else Matrix.Identity(4))
    if index is None: _index[0] += 1; index = _index[0]
    o.pass_index = index
    if o.name not in bpy.context.scene.collection.objects: bpy.context.scene.collection.objects.link(o)
    if not keep: LIVE.append(o)
    return o
def at(x=0, y=0, z=0, yaw=0, s=1., pitch=0, roll=0): return Matrix.Translation((x, y, z)) @ Matrix.Rotation(yaw, 4, 'Y') @ Matrix.Rotation(pitch, 4, 'X') @ Matrix.Rotation(roll, 4, 'Z') @ Matrix.Diagonal((*((s, s, s) if np.isscalar(s) else s), 1))
WALLMAT = None
def mesh(p, name='part', col=None):
    """a kit Part to a mesh; walls and floors get their pattern"""
    global WALLMAT
    m = bpy.data.meshes.new(name); T = p.T; k = p.M[T[:, 0], 2].astype(int); m.vertices.add(len(p.P)); m.vertices.foreach_set('co', p.P.astype(np.float32).ravel()); m.loops.add(T.size); m.loops.foreach_set('vertex_index', T.astype(np.int32).ravel()); m.polygons.add(len(T)); m.polygons.foreach_set('loop_start', np.arange(0, T.size, 3, dtype=np.int32)); m.polygons.foreach_set('use_smooth', np.ones(len(T), bool)); slot = np.zeros(len(T), np.int32); m.materials.append(vmat()); m.materials.append(vmat(True)); slot[k == K_GLASS] = 1
    if np.isin(k, (20, 21, 22)).any():
        WALLMAT = WALLMAT or _walls(); uv = np.zeros((len(p.P), 2)); n = 2
        for kk in (20, 21, 22):
            w = p.M[:, 2].astype(int) == kk; a = np.where(np.abs(p.N[:, 0]) > .5, p.P[:, 2], p.P[:, 0]); mt, sc = WALLMAT[kk]; q = np.stack([a, p.P[:, 1]], 1) if kk != 20 else p.P[:, [0, 2]]; uv[w] = q[w] / sc; m.materials.append(mt); slot[k == kk] = n; n += 1
        l = m.uv_layers.new(name='uv'); l.data.foreach_set('uv', uv[T.ravel()].astype(np.float32).ravel())
    m.polygons.foreach_set('material_index', slot); m.update(calc_edges=True); m.normals_split_custom_set_from_vertices(p.N.tolist()); C = lin(p.C if col is None else col); a = m.color_attributes.new('c', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.concatenate([C, p.M[:, :1]], 1).astype(np.float32).ravel()); b = m.color_attributes.new('m', 'FLOAT_COLOR', 'POINT'); kk = p.M[:, 2].astype(int); em = np.where(kk == K_GLOW, 2.5, 0); b.data.foreach_set('color', np.stack([p.M[:, 1], em, em * 0, em * 0 + 1], 1).astype(np.float32).ravel()); return m
def add(p, M=None, name='part', keep=False, index=None): return put(bpy.data.objects.new(name, mesh(p, name) if isinstance(p, Part) else p), M, keep, index)
_cache = {}
def raw(game, name):
    f = (game, name)
    if f not in _cache: _cache[f] = np.load(os.path.join(SHOP, game, 'obj', 'cache', name.split('/')[0] + '.npz'))
    z = _cache[f]; p = Part(z[name + '|P'], z[name + '|N'], z[name + '|T'], z[name + '|C']); [setattr(p, q, z[name + '|' + q]) for q in ('M', 'UV', 'B', 'W', 'S', 'AO')]; return p
_model = {}
def model(game, name, tint=None):
    k = (game, name, tint)
    if k not in _model:
        p = raw(game, name)
        if tint is not None: p.C = p.C * np.where((p.C.min(1) > .85)[:, None], hexc(tint), 1)
        _model[k] = mesh(p, name)
    return _model[k]
def thing(game, name, M=None, tint=None, keep=False, index=None): return put(bpy.data.objects.new(name, model(game, name, tint)), M, keep, index)

# ---------------------------------------------------------------- people of TALL ORDER and ZERO INCIDENTS
B_BODY, B_HEAD, B_UAR, B_FAR, B_HAR, B_UAL, B_FAL, B_HAL, B_THR, B_SHR, B_FTR, B_THL, B_SHL, B_FTL, B_EYR, B_EYL, B_LIR, B_LIL, B_BRR, B_BRL, B_N = range(21)
UARM, FARM, THIGH, SHIN = .26, .24, .41, .40
FACTORY = ('boss', 'gus', 'dale', 'linda', 'marge', 'kev', 'big')
def joint(a, b, l1, l2, pole):
    a, b = np.array(a, float), np.array(b, float); d = b - a; l = np.linalg.norm(d); mx = (l1 + l2) * .995
    if l > mx: b = a + d * (mx / l); l = mx; d = b - a
    u = d / l; x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); q = np.array(pole, float) - u * np.dot(pole, u); return a + u * x + nrm(q) * h, b
def turn(a, b): a, b = nrm(a), nrm(b); c = np.cross(a, b); k = np.array([[0, -c[2], c[1]], [c[2], 0, -c[0]], [-c[1], c[0], 0]]); return np.eye(3) + k + k @ k / max(1e-6, 1 + a @ b)
def person(name, x=0, z=0, yaw=0, y=0, mood=2, head=(0, 0, 0), gaze=(0, 0), brow=(0, 0), lid=0., lean=0., twist=0., side=0., R=None, L=None, feet=None, hands=None, scale=1.):
    """head: yaw (+ to his left), pitch (+ down), roll. gaze: the same for the eyes. brow: up in meters, tilt (+ angry). R, L: (wrist, fingers point, palm faces, hand kind) in his own frame. Gives back a dict of where things are, in the world."""
    g = 'dwc-1' if name in FACTORY else 'tall-order'; body, face = raw(g, name), raw(g, '%s/%d' % (name, mood)); e = _cache[(g, name)]['!' + name]; H, belly, stand = float(e[0]), float(e[1]), e[2] > .5; cols = e[3:15].reshape(4, 3); fr = e[15:].reshape(-1, 12); T0 = [(f[:9].reshape(3, 3).T.astype(float), f[9:].astype(float)) for f in fr]; T = [None] * B_N
    O = T0[B_BODY][1]; RB = rotx(lean) @ rotz(side) @ roty(twist); go = lambda p: RB @ (p - O) + O; T[B_BODY] = (RB, O); hp = go(T0[B_HEAD][1]); RH = RB @ roty(head[0]) @ rotx(head[1]) @ rotz(head[2]); T[B_HEAD] = (RH, hp)
    for i, sx in ((0, -1), (1, 1)):
        S0, E0, W0 = (T0[B_UAR + 3 * i][1], T0[B_FAR + 3 * i][1], T0[B_HAR + 3 * i][1]); S = go(S0); h = (R, L)[i]
        if h is None: h = (V(sx * (.285 + .05 * belly), H - .02, .05), (0, -1, .25), (-sx, 0, 0), 'relax') if stand else (V(sx * .175, H + .165 + .03, .285 + .06 * belly), (-sx * .35, -.05, 1), (0, -1, 0), 'relax')
        W, F, N = np.array(h[0], float), h[1], h[2]; pole = h[4] if len(h) > 4 else V(sx * .55, -1, -.45); E, W = joint(S, W, UARM, FARM, pole); RU = turn(E0 - S0, E - S) @ T0[B_UAR + 3 * i][0]; T[B_UAR + 3 * i] = (RU, S); r0 = turn(E0 - S0, W0 - E0); Rf = turn(E - S, W - E) @ RU; T[B_FAR + 3 * i] = (Rf, E); yy = nrm(F); zz = nrm(np.array(N, float) - yy * (np.array(N, float) @ yy)); T[B_HAR + 3 * i] = (np.stack([np.cross(yy, zz) * -sx, yy, zz], 1), W, h[3] if len(h) > 3 else 'relax')
        A0, K0, f0 = (T0[B_THR + 3 * i][1], T0[B_SHR + 3 * i][1], T0[B_FTR + 3 * i][1])
        if feet and feet[i] is not None:
            f = np.array(feet[i][:3], float); K, f = joint(A0, f, THIGH, SHIN, V(sx * .1, .1, 1)); RT = turn(K0 - A0, K - A0) @ T0[B_THR + 3 * i][0]; T[B_THR + 3 * i] = (RT, A0); T[B_SHR + 3 * i] = (turn(K - A0, f - K) @ turn(K0 - A0, K - A0) @ turn(K0 - A0, f0 - K0).T @ T0[B_SHR + 3 * i][0] if False else turn(f0 - K0, f - K) @ T0[B_SHR + 3 * i][0], K); T[B_FTR + 3 * i] = (rotx(feet[i][3] if len(feet[i]) > 3 else 0), f)
        else:
            for b in (B_THR, B_SHR, B_FTR): T[b + 3 * i] = T0[b + 3 * i]
        onhead = lambda b: hp + RH @ (T0[b][1] - T0[B_HEAD][1]); T[B_EYR + i] = (RH @ roty(gaze[0]) @ rotx(gaze[1]), onhead(B_EYR + i)); T[B_LIR + i] = (RH @ rotx(-.85 + 1.55 * lid + max(0, gaze[1]) * .5), onhead(B_LIR + i)); T[B_BRR + i] = (RH @ rotz(-sx * -brow[1]), onhead(B_BRR + i) + RH @ V(0, brow[0] - .004 * max(0, brow[1]), .002))
    A = np.stack([T[b][0] @ T0[b][0].T for b in range(B_N)]); t = np.stack([T[b][1] - A[b] @ T0[b][1] for b in range(B_N)]); ps = []
    for p in (body, face):
        w = p.W[:, None]; a, b = p.B.T; P = (np.einsum('nij,nj->ni', A[a], p.P) + t[a]) * (1 - w) + (np.einsum('nij,nj->ni', A[b], p.P) + t[b]) * w; N = np.einsum('nij,nj->ni', A[a], p.N) * (1 - w) + np.einsum('nij,nj->ni', A[b], p.N) * w; q = p.copy(); q.P, q.N = P, N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9); ps.append(q)
    for i in (0, 1):
        if hands and not hands[i]: continue
        Rh, W, kind = T[B_HAR + 3 * i]; ps.append(raw('dwc-1', 'hand_' + kind).moved(Rh, W))
    for q in ps:
        for k in range(4): m = q.S == k + 1; q.C[m] = q.C[m] * cols[k]
    M = at(x, y, z, yaw, scale); add(join(ps), M, name); w = lambda p: np.array(M @ Vector(p))
    return dict(M=M, head=w(hp + RH @ V(0, .2, .1)), top=w(hp + RH @ V(0, .42, 0)), mouth=w(hp + RH @ V(0, .11, .13)), hands=[w(T[B_HAR + 3 * i][1] + T[B_HAR + 3 * i][0] @ V(0, .06, .02)) for i in (0, 1)], frames=[M @ Matrix.Translation(T[B_HAR + 3 * i][1]) @ Matrix(T[B_HAR + 3 * i][0].tolist()).to_4x4() for i in (0, 1)])

# ---------------------------------------------------------------- dishes, pie, crumbs
RISE = dict(PLATTER=.032, PLATE=.028, SIDE=.022, BOWL=.056, CUP=.070, TUMBLER=.096, SUNDAE=.125); NEST = dict(PLATTER=.030, PLATE=.025, SIDE=.019, BOWL=.026, CUP=.058, TUMBLER=.034, SUNDAE=.125)
TINTS = (0xffffff, 0xf0b070, 0xd86a3a, 0xa8b46a, 0xf4e0b0, 0x7ab0a0)
def stack(M, height, seed=1, sway=.02, lean=(0, 0)):
    """a pile of dishes on M, at least that high; gives back where its top is. It bends like in TALL ORDER."""
    r = np.random.RandomState(seed); h = 0; last = None; n = 0; idx = _index[0] + 1; _index[0] += 1
    while h < height:
        k = ('PLATTER', 'PLATE', 'PLATE', 'BOWL', 'SIDE', 'CUP', 'TUMBLER')[r.randint(7)]; run = r.randint(2, 6) if k in ('PLATTER', 'PLATE', 'BOWL', 'SIDE') else 1; c = TINTS[r.randint(len(TINTS))]
        for j in range(run):
            t = h / max(height, 1e-3); ox = sway * math.sin(h * 3.1 + seed) * min(1, h * 2) + lean[0] * t * t + r.randn() * .004; oz = sway * .6 * math.sin(h * 2.3 + seed * 2) * min(1, h * 2) + lean[1] * t * t + r.randn() * .004
            thing('tall-order', k, M @ at(ox, h, oz, r.rand() * 6.28, pitch=r.randn() * .012, roll=r.randn() * .012), tint=c if k != 'TUMBLER' else None, index=idx + n % 2 * 500); n += 1; h += NEST[k] if j < run - 1 else RISE[k]
        if k in ('CUP', 'TUMBLER', 'BOWL') and h < height: thing('tall-order', 'PLATE', M @ at(ox, h, oz, 0), tint=TINTS[r.randint(len(TINTS))], index=idx + n % 2 * 500); n += 1; h += RISE['PLATE']
    return M @ at(ox, h, oz)
_pie = {}
def pie(M, slices=0, s=1.15, empty=False):
    """a cherry pie with a lattice. slices: how many eighths are gone. empty: only the tin"""
    k = (slices, empty)
    if k not in _pie:
        gone = slices * math.pi / 4; CR, FI, TI = 0xd9953f, 0x9c1420, 0xc4c8cc; inside = lambda a: (a % (2 * math.pi)) >= gone; q = [lathe([(0, 0), (.115, 0), (.150, .042), (.162, .044), (.162, .047), (.148, .046), (.113, .004), (0, .004)], TI, 56, kind=K_METAL, ro=.3, me=.8)]
        if empty: q += [ball((math.cos(i * 2.4) * .02 * i ** .55, .006, math.sin(i * 2.4) * .02 * i ** .55), (.006 + .003 * (i % 3), .004, .006), CR if i % 3 else FI, 8, ro=.8) for i in range(26)]
        else:
            arc = (gone, 2 * math.pi) if slices else None; q.append(lathe([(0, .046), (.10, .046), (.142, .042), (.112, .006), (0, .006)], FI, 48, arc=arc, ro=.25))
            wob = lambda a, r, y: 1 + .030 * math.cos(a * 26) if r > .13 else 1; q.append(lathe([(.128, .040), (.132, .056), (.150, .064), (.166, .058), (.168, .046), (.150, .040)], CR, 156, arc=arc, wob=wob, ro=.55, sharp=180))
            for d in (0, 1):
                for i in range(-2, 3):
                    o = i * .052; L = math.sqrt(.136 ** 2 - o * o); run = []
                    for t in np.linspace(-L, L, 33):
                        px, pz = (t, o) if d == 0 else (o, t); ok = inside(math.atan2(px, pz)) or not slices; z = .052 + .005 * math.cos(t / .052 * math.pi + (i + d) * math.pi)
                        if ok: run.append((px, z, pz))
                        if (not ok or t == L) and len(run) > 2: q.append(tube(run, .013, CR if d else 0xe2a450, 8, flat=.45, side=(0, 0, 1) if d == 0 else (1, 0, 0), ro=.55)); run = []
                        elif not ok: run = []
            r = np.random.RandomState(2)
            for i in range(26): a = r.rand() * 6.28; rr = .125 * math.sqrt(r.rand()); (inside(a) or not slices) and q.append(ball((math.sin(a) * rr, .047, math.cos(a) * rr), .0125, 0xb81826, 12, ro=.12))
            if slices:
                for a, sg in ((0, 1), (gone, -1)): q.append(slab([(0, .006), (.112, .006), (.140, .040), (.14, .048), (0, .048)], .003, 0x8a1420, .0005, R=roty(a - math.pi / 2), ro=.3));
        _pie[k] = mesh(join(q), 'pie')
    return put(bpy.data.objects.new('pie', _pie[k]), M @ at(s=s))
def crumbs(pts, seed=1, size=.011, y=0.):
    r = np.random.RandomState(seed); put(bpy.data.objects.new('crumbs', mesh(join([ball((p[0], y + size * .5 + (p[2] if len(p) > 2 else 0), p[1]), np.array((1, .7, 1)) * size * (.6 + r.rand()), 0xd9953f if r.rand() < .8 else 0xa81824, 8, ro=.8) for p in pts]), 'crumbs')))
def trail(P, n, w=.12, seed=1):
    r = np.random.RandomState(seed); P = [np.array(p, float) for p in P]; o = []
    for _ in range(n): i = r.randint(len(P) - 1); t = r.rand(); q = P[i] * (1 - t) + P[i + 1] * t; o.append((q[0] + r.randn() * w, q[1] + r.randn() * w))
    return o

# ---------------------------------------------------------------- Binny, the trash can of DOORWAYS 97. His numbers come from binny3d.h
def grid(f, nu, nv, col, kind=0, ro=.4, me=0., paint=None, keep=None):
    u, v = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1)); u, v = u.ravel(), v.ravel(); P = np.stack(np.broadcast_arrays(*f(u, v)), 1).astype(float); e = .0015; w = np.clip(v, .004, .996); g = lambda a, b: np.stack(np.broadcast_arrays(*f(a, b)), 1).astype(float); N = np.cross(g(u + e, w) - g(u - e, w), g(u, w + e) - g(u, w - e)); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    i, j = np.meshgrid(np.arange(nu), np.arange(nv)); a = (j * (nu + 1) + i).ravel(); b = a + nu + 1; T = np.concatenate([np.stack([a, a + 1, b], 1), np.stack([a + 1, b + 1, b], 1)])
    if keep is not None: T = T[keep(P)[T].all(1)]
    F_ = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); fl = (F_ * N[T[:, 0]]).sum(1) < 0; T[fl] = T[fl][:, ::-1]; return Part(P, N, T, paint(P) if paint else col, kind, ro, me)
def ringg(R, y, t, col=0xc4ccd4, z=None, **k): return grid(lambda u, v: ((R + t * np.cos(v * 2 * np.pi)) * np.cos(u * 2 * np.pi), y + t * np.sin(v * 2 * np.pi), (R + t * np.cos(v * 2 * np.pi)) * np.sin(u * 2 * np.pi)), 72, 10, col, K_METAL, .28, .9)
MOODS = dict(calm=(0, 0, 10, 0, 0, 10), wow=(14, -.1, 14, 14, -.1, 14), angry=(-10, .55, 0, -10, .55, 0), smug=(-8, .25, 2, 14, -.1, 13), worry=(4, -.45, 4, 4, -.45, 4), think=(-10, .30, 0, 6, .1, 10), sad=(0, -.5, 2, 0, -.5, 2))
def binny(x, z, yaw=0, y=0, s=.34, mood='calm', gaze=(0, 0), lid=0., top=0., lean=0., flip=0., shut=0., crumby=False, mark=0.):
    """lid: how far the lid of the can is up. shut: eyelids. gaze: -1..1"""
    ST = 0xb9c2cb; wall = lambda y: .705 + .085 * y; ss = lambda a, b, t: sstep(a, b, t); q = []; tau = 2 * np.pi
    def body(u, v): y = -.96 + 1.76 * v; a = u * tau; win = ss(-.86, -.76, y) * (1 - ss(.60, .70, y)); c = .5 + .5 * np.cos(a * 13); r = wall(y) + win * (.075 * ss(.25, .75, c) - .035); return r * np.cos(a), y, r * np.sin(a)
    q.append(grid(body, 280, 40, ST, K_METAL, .30, .85)); q.append(grid(lambda u, v: ((wall(.8 + .2 * v) + .012) * np.cos(u * tau), .8 + .2 * v, (wall(.8 + .2 * v) + .012) * np.sin(u * tau)), 72, 3, ST, K_METAL, .30, .85)); q.append(grid(lambda u, v: ((wall(-.9 + 1.9 * v) - .065) * np.cos(u * tau), -.9 + 1.9 * v, (wall(-.9 + 1.9 * v) - .065) * np.sin(u * tau)), 72, 8, 0x30343a, 0, .7)); q.append(lathe([(0, -.5), (.6, -.5)], 0x15171a, 40))
    q += [ringg(.80, 1, .055), ringg(.785, .79, .03), ringg(.635, -.99, .06), ringg(.645, -.86, .024)] + [grid(lambda u, v, k=k: (k * (.80 + (.19 + .04 * np.cos(v * tau)) * np.cos(u * tau)), .46 + 1.2 * (.19 + .04 * np.cos(v * tau)) * np.sin(u * tau), .04 * np.sin(v * tau)), 40, 8, 0xd0d6dc, K_METAL, .25, .9) for k in (-1, 1)]
    cap = [grid(lambda u, v: (.86 * np.cos(v * tau / 4) * np.cos(u * tau), .30 * np.sin(v * tau / 4), .86 * np.cos(v * tau / 4) * np.sin(u * tau)), 72, 16, 0xccd3da, K_METAL, .30, .85), grid(lambda u, v: (.82 * np.cos(v * tau / 4) * np.cos(u * tau), .25 * np.sin(v * tau / 4) - .01, .82 * np.cos(v * tau / 4) * np.sin(u * tau)), 72, 8, 0x40464c, 0, .6), grid(lambda u, v: (.875 * np.cos(u * tau), -.11 + .11 * v, .875 * np.sin(u * tau)), 72, 2, 0xccd3da, K_METAL, .3, .85), ringg(.87, 0, .05), ringg(.52, .235, .03), grid(lambda u, v: ((.20 + .042 * np.cos(v * tau)) * np.cos(u * tau / 2), .25 + 1.05 * (.20 + .042 * np.cos(v * tau)) * np.sin(u * tau / 2), .05 * np.sin(v * tau)), 28, 8, 0xd0d6dc, K_METAL, .25, .9)]
    if crumby: r = np.random.RandomState(4); cap += [ball((math.cos(a) * .80, .10 - .02 * (i % 3), math.sin(a) * .80), .020 + .022 * r.rand(), 0xd9953f if i % 4 else 0xa81824, 8, ro=.8) for i, a in enumerate(np.linspace(.5, 2.6, 17) + r.randn(17) * .05)]
    c = join(cap).at(0, 0, .87).moved(rotx(-lid), (0, 1.06, -.87)); q.append(c)
    if crumby: q += [ball((math.cos(a) * .86, .99 + .05 * r.rand(), math.sin(a) * .86), .02 + .02 * r.rand(), 0xd9953f if i % 3 else 0xa81824, 8, ro=.8) for i, a in enumerate(np.linspace(.6, 2.5, 13))] + [tube(curve([(.42, .96, .80), (.44, .80, .80), (.43, .62, .765)], 5), [.055, .045, .040, .050, .060], 0xa81824, 10, ro=.2, sharp=180)]
    for e in (0, 1):
        ry = .375 if e else .35; cen = V(.30, .33, .77) if e else V(-.29, .25, .77)
        def paint(P, ry=ry):
            o = P / V(.265, ry, .25); C = np.tile(V(.98, .98, 1), (len(P), 1)); f = o[:, 2] > 0; g0, g1 = gaze[0] * .42, gaze[1] * .42; m = lambda a, b, r1, r2: (((o[:, 0] - a) / r1) ** 2 + ((o[:, 1] - b) / r2) ** 2 < 1) & f; C[m(g0, g1, .43, .40)] = .02; C[m(g0 - .17, g1 + .16, .15, .12)] = 1; return C
        el = lambda k, u, v, ry=ry: (.265 * k * np.cos((v - .5) * np.pi) * np.cos(u * tau), ry * k * np.sin((v - .5) * np.pi), .25 * k * np.cos((v - .5) * np.pi) * np.sin(u * tau)); q.append(grid(lambda u, v: el(1, u, v), 220, 140, 0xffffff, K_EYE, .12, paint=paint).at(*cen))
        if shut > 0: cut = 1.15 - 2 * shut; q.append(grid(lambda u, v: el(1.07, u, v), 90, 60, 0xa8b2bc, K_METAL, .35, .6, keep=lambda P, ry=ry: P[:, 1] / (ry * 1.07) + .25 * P[:, 2] / .2675 > cut).at(*cen))
        up, tl, ar = MOODS[mood][3 * e:3 * e + 3] if not isinstance(mood, tuple) else mood[3 * e:3 * e + 3]; d = -1 if e else 1; cx = .33 if e else -.33; cy = (.86 if e else .77) + up / 42 * .45; pts = []
        for t in np.linspace(-1, 1, 19): X = cx + t * .27 * d; Y = cy - t * .27 * tl + ar / 42 * (1 - t * t); pts.append((X, Y, 1.02 - .28 * X * X))
        q.append(tube(pts, [(.036 + .040 * (i / 18)) * math.sqrt(max(.03, 1 - abs(i / 9 - 1) ** 7)) for i in range(19)], 0x08080a, 10, ro=.3, sharp=180))
    M = at(x, y, z, yaw) @ Matrix.Rotation(flip, 4, 'X') @ Matrix.Rotation(-lean, 4, 'Z') @ at(0, 1.05 * s, 0, 0, s); add(join(q), M, 'binny'); return dict(M=M, head=np.array(M @ Vector((0, .3, .8))), top=np.array(M @ Vector((0, 1.5, 0))))

# ---------------------------------------------------------------- the travelling spaceman, after the game's man: boxes, a round helmet, a postman's cap
def spaceman(x, z, yaw=0, y=0, s=1., M=None, R=None, L=None, head=(0, 0), lean=0., walk=0.):
    W, OR, NAVY, TEAL, YEL, BR = 0xf2f2f6, 0xe8672a, 0x2b2f6e, 0x1fa3ad, 0xe8c25a, 0x7a4a30; q = []; b = lambda c, h, col, R=None, bv=.022, **k: box(c, h, col, bv, 3, R=R, **dict(dict(ro=.55), **k))
    for sx in (-1, 1): w = walk * sx; q += [b((sx * .072, .245 - abs(w) * .02, w * .10), (.060, .125, .070), W, rotx(-w * .5)), b((sx * .076, .060 + max(0, -w) * .05, .020 + w * .22), (.072, .056, .105), OR, rotx(max(0, -w) * .5), .026)]
    up = [b((0, .505, 0), (.148, .150, .098), W), b((0, .375, 0), (.150, .026, .101), NAVY, bv=.008), b((0, .375, .102), (.028, .024, .008), YEL, bv=.004), b((0, .53, .098), (.026, .105, .008), OR, bv=.004), b((0, .66, 0), (.085, .022, .075), OR, bv=.012), b((0, .50, -.150), (.125, .130, .055), TEAL)] + [lathe([(0, 0), (.040, .004), (.046, .02), (.046, .19), (.040, .206), (0, .21)], YEL, 20, (sx * .062, .395, -.215), ro=.4) for sx in (-1, 1)]
    up += [tube([(.120, .655, .0), (.118, .662, .070), (.108, .640, .106), (.0, .515, .108), (-.110, .392, .108), (-.150, .372, .100), (-.172, .365, .05)], .016, BR, 8, flat=.5, ro=.7), tube([(.135, .645, .03), (.10, .60, -.09), (-.10, .45, -.09), (-.170, .37, .0)], .014, BR, 6, flat=.5, ro=.7), b((-.215, .315, .02), (.040, .075, .098), BR, bv=.014, ro=.7), b((-.258, .335, .02), (.008, .045, .100), 0x643a24, bv=.005, ro=.7), b((-.268, .300, .02), (.006, .014, .016), YEL, bv=.003)]
    H = []; H.append(ball((0, .17, 0), (.185, .178, .180), W, 40, ro=.18)); vis = ball((0, .150, .034), (.160, .108, .160), 0xc8783a, 48, ro=.06); vy = vis.P[:, 1] - .150 - .25 * vis.P[:, 0]; vis.C[:] = np.where((vy > .022)[:, None], hexc(0x2f6fb0), np.where((vy > .010)[:, None], hexc(0x9cc4e0), hexc(0xc8783a) * (.62 + 3.2 * np.clip(vy + .11, 0, .12))[:, None])); H.append(vis); H += [lathe([(.150, .285), (.186, .275), (.186, .325), (.180, .33), (0, .33)], OR, 48, ro=.6), lathe([(0, .330), (.196, .328), (.214, .350), (.205, .372), (0, .385)], 0x2a62c8, 48, ro=.6, sharp=60), b((0, .300, .190), (.032, .024, .008), YEL, bv=.004), slab([(math.sin(a) * .17, math.cos(a) * .115 - .02) for a in np.linspace(-1.5, 1.5, 15)], .012, NAVY, .004, R=rotx(math.pi / 2 + .25) , c=(0, .272, .150), ro=.3)]
    up.append(join(H).moved(roty(head[0]) @ rotx(head[1]), (0, .665, 0))); hold = []
    for i, sx in ((0, -1), (1, 1)):
        S = V(sx * .178, .605, 0); t = (R, L)[i]; t = V(sx * .235, .36, .03) if t is None else np.array(t, float); E, t = joint(S, t, .135, .130, V(sx * .6, -1, -.4)); f1, f2 = frame(E - S, V(0, 0, 1)), frame(t - E, V(0, 0, 1)); up += [box((S + E) / 2, (.050, np.linalg.norm(E - S) / 2 + .030, .054), W, .022, 3, R=f1, ro=.55), box((E + t) / 2, (.047, np.linalg.norm(t - E) / 2 + .020, .050), W, .020, 3, R=f2, ro=.55), box(t, (.053, .012, .056), OR, .006, 2, R=f2, ro=.5), box(t + nrm(t - E) * .042, (.042, .040, .046), 0xfafafe, .018, 3, R=f2, ro=.5), box(t + nrm(t - E) * .038 + f2 @ V(-sx * .040, .0, .022), (.016, .028, .018), 0xfafafe, .010, 2, R=f2, ro=.5)]; hold.append(t + nrm(t - E) * .05)
    q.append(join(up).at(0, -.37, 0).moved(rotx(lean), (0, .37, 0))); M = at(x, y, z, yaw, s) if M is None else M; add(join(q), M, 'spaceman'); return dict(M=M, head=np.array(M @ Vector((0, .85, .15))), hands=[np.array(M @ Vector(h)) for h in hold])

# ---------------------------------------------------------------- the cat of GATO, with a small version of its solver (cat.h)
_cat = None
def catmodel():
    global _cat
    if _cat: return _cat
    b = open(os.path.join(SHOP, 'gato', 'data', 'cat.bin'), 'rb').read(); _, nj, nv, ni = struct.unpack_from('<4I', b, 4); J = [struct.unpack_from('<24si3f', b, 20 + i * 40) for i in range(nj)]; o = 20 + nj * 40; eye = np.frombuffer(b, '<f4', 12, o).reshape(4, 3); o += 48; v = np.frombuffer(b, np.dtype([('p', '<f4', 3), ('n', '<f4', 3), ('k', 'u1', 4), ('j', 'u1', 4), ('w', 'u1', 4)]), nv, o); I = np.frombuffer(b, '<u4', ni, o + nv * 36).reshape(-1, 3).astype(int)
    W = np.zeros((nv, nj), np.float32); [np.add.at(W, (np.arange(nv), v['j'][:, c].astype(int)), v['w'][:, c] / 255.) for c in range(4)]; P, N, K, T = v['p'].astype(float), v['n'].astype(float), v['k'][:, 0].astype(int), I
    for _ in range(2):          # finer, so the painted stripes get clean edges
        E = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1); u, inv = np.unique(E, axis=0, return_inverse=True); inv = inv.reshape(-1) + len(P); a, b_ = u.T; P = np.concatenate([P, (P[a] + P[b_]) / 2]); N = np.concatenate([N, N[a] + N[b_]]); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9); W = np.concatenate([W, (W[a] + W[b_]) / 2]); K = np.concatenate([K, K[a]]); n = len(T); x, y, z = inv[:n], inv[n:2 * n], inv[2 * n:]; T = np.concatenate([np.stack([T[:, 0], x, z], 1), np.stack([x, T[:, 1], y], 1), np.stack([z, y, T[:, 2]], 1), np.stack([x, y, z], 1)])
    W /= W.sum(1, keepdims=True); _cat = dict(P=P, N=N, K=K, T=T, W=W, name={j[0].split(b'\0')[0].decode(): i for i, j in enumerate(J)}, par=[j[1] for j in J], r=[Vector(j[2:]) for j in J], eye=eye); return _cat
def coat(r, RN, K, eye, lid, jaw, pupil):
    S = lambda a, b, x: sstep(a, b, x); A = lambda d, w=.0008: np.clip(.5 - d / w, 0, 1); lc = lambda h: lin(hexc(h)); base, dark, white, iris, collar = [lc(h) for h in (0xfd84f9, 0x8f46dc, 0xfff0fb, 0x72f8e3, 0x0a4bff)]; el = lambda c, q: np.sqrt((((r - np.array(c)) / np.array(q)) ** 2).sum(1)) - 1; x, y, z = r.T; ax = np.abs(x); wob = (noise(x * 60, y * 60, z * 60) - .5) * .010 + (noise(x * 25 + 9, y * 25 + 9, z * 25 + 9) - .5) * .014; ec, er = eye[0], eye[1]; nose = V(0, .2590, .3400); tail = (z < -.178) & (y > .19); hd = S(.195, .225, z + (y - .25) * .6)
    bz = z + wob * 1.3 + (y - .2) * .12 * np.sign(z); hoop = np.sin(bz * 128) - .28 - 1.3 * S(-.17, -.115, -y) - 2 * hd - 2 * S(.45, .8, -RN[:, 2]) * (z < -.12); AA = lambda d: np.clip(.5 - d / .12, 0, 1); t = AA(-hoop) * ~tail; ring = np.sin(z * 135 + 1) - .15; t = np.where(tail, np.maximum(AA(-ring), z < -.455), t); leg = np.sin(y * 175 + wob * 60) - .45; t = np.where((y < .135) & ~tail, np.maximum(t, AA(-leg) * (y > .036)), t); t = np.maximum(t, A(ax - .010 - wob * .5) * (y > .20) * (1 - hd) * (z < .16) * ~tail)
    hy = y - ec[1]; m = np.cos(ax * 330) - .25 - 3 * S(-.030, -.020, -hy) - 3 * S(.040, .046, ax) - 2 * S(-.235, -.20, -z); ck = np.sin((y + (z - .28) * .55) * 260 + 1) - .35 - 4 * (1 - S(.041, .047, ax)) - 4 * S(-.004, .006, hy) - 3 * S(.050, .060, -hy); t = np.where(hd > .5, np.maximum(AA(-m), AA(-ck)), t); c = base * (1 - t[:, None]) + dark * t[:, None]
    w = el((0, nose[1] - .014, nose[2] - .026), V(.036, .024, .034) * 1.3) * .03; w = np.minimum(w, np.maximum(np.maximum(ax + .001 - .17 * np.maximum(0, ec[1] + .034 - y), nose[1] - .004 - y), .262 - z)); q = r + wob[:, None] * .5; el2 = lambda c, k: np.sqrt((((q - np.array(c)) / np.array(k)) ** 2).sum(1)) - 1; w = np.minimum(w, el2((0, .175, .215), (.046, .062, .060)) * .04); w = np.minimum(w, el2((0, .115, .015), (.050, .036, .110)) * .04); w = np.minimum(w, y + wob * .6 - .034); w = np.where(tail, np.minimum(w, z + .492 - .05 + wob), w); f = A(w)[:, None]; c = c * (1 - f) + white * f
    nn = np.maximum(el(nose + V(0, .0005, -.002), (.0088, .0056, .012)), (nose[1] - .0035 - y) * 300 + ax * 120); f = (AA(nn) * (hd > .5))[:, None]; c = c * (1 - f) + V(.90, .10, .55) * f; pad = (y < .0045) & (RN[:, 1] < -.35); c[pad] = (.93, .24, .72); inn = np.maximum(-RN[:, 2] + .25, np.sqrt((((np.stack([ax, y, z], 1) - V(.047, .345, .262)) / V(.017, .026, .02)) ** 2).sum(1)) - 1); f = (AA(inn) * .85 * ((hd > .5) & (y > .322)))[:, None]; c = c * (1 - f) + V(.95, .42, .82) * f; c[K == 4] = (.95, .46, .85)
    for k in (1, 2):
        m = K == k; cc = ec * (V(1, 1, 1) if k == 1 else V(-1, 1, 1)); e = (r[m] - cc) / er; sg = 1 if k == 1 else -1; e[:, 0] *= sg; rad = np.hypot(e[:, 0], e[:, 1]); u = iris * 1.25 * (1 - S(.15, .78, rad))[:, None] + iris * .55 * S(.15, .78, rad)[:, None]; u[rad > .75] = (.018, .010, .12); u[np.hypot(e[:, 0] / mix(.10, .60, pupil), e[:, 1] / .6) < 1] = (.012, .007, .07); u[np.hypot(e[:, 0] + .20 * sg, e[:, 1] - .30) < .15] = 1; ly = mix(1.05, -.62, lid) + .10 * e[:, 0] ** 2; u[e[:, 1] > ly - .13 * (lid > .02)] = (.03, .015, .18); u[e[:, 1] > ly] = mix(base, dark, .18); u[e[:, 1] < -1.05 + .3 * lid] = mix(base, dark, .18); c[m] = u
    c[K == 5] = collar; c[K == 6] = 1; c[K == 7] = (.78, .93, .20); c[K == 8] = (.30, .03, .22); c[K == 9] = (1, .30, .66); c[K == 10] = (1, .95, 1); return np.clip(c, 0, 1)
CATS = dict(stand=dict(hipY=-.010, chestY=-.013, spineP=-.06, neckP=-.10, tailP=.55, tailC=.75), sit=dict(hipY=-.130, hipZ=.055, chestY=.014, spineP=.55, neckP=-.12, splay=.40, tailP=-.75, tailC=.15, tailY=.55, tailW=2.5, feet=((-.016, 0, -.002), (.016, 0, -.002), (.007, 0, .232), (-.007, 0, .232))),
            reach=dict(hipY=0, chestY=.058, spineP=-.18, neckP=-.1, tailP=-.05, tailC=.2, feet=((0, .10, .075), (0, .02, .02), (0, 0, -.02), (0, 0, -.02))), leap=dict(hipY=0, chestY=.034, spineP=-.42, neckP=.12, tailP=.05, feet=((.02, .115, .095), (-.02, .115, .095), (0, -.012, -.135), (0, -.012, -.135)), pitch=(-.25, -.25, .9, .9), on=0),
            arch=dict(hipY=-.002, hipZ=.03, chestY=.002, spineP=1.35, neckP=.10, earP=1., earS=.25, tailP=1.25, tailC=-.5, feet=((0, 0, -.045), (0, 0, -.045), (0, 0, .055), (0, 0, .055))))
def cat(x, z, yaw=0, y=0, s=1.25, pose='stand', head=(0, 0, 0), jaw=0., lid=0., pupil=.35, pitch=0., **over):
    """head: yaw (+ to its left), pitch (+ down), tilt, measured from level"""
    C = catmodel(); g = dict(hipX=0, hipY=0, hipZ=0, chestY=0, yaw=0, roll=0, spineP=0, spineY=0, spineR=0, neckP=0, tailP=0, tailC=0, tailY=0, tailW=0, earP=0, earS=0, splay=0, feet=((0, 0, 0),) * 4, pitch=(0,) * 4, on=1); g.update(CATS[pose]); g.update(over); r, par, id_ = C['r'], C['par'], C['name']; n = len(r); q, p = [None] * n, [None] * n; X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1)); qX, qY, qZ = [lambda a, u=u: Quaternion(u, a) for u in (X, Y, Z)]
    def hang(i, Q): a = par[i]; q[i] = Q; p[i] = p[a] + q[a] @ (r[i] - r[a])
    SP = [id_[k] for k in ('RootPart1_M', 'RootPart2_M', 'Spine1_M', 'Spine2_M', 'Spine3_M', 'Chest_M')]; root = id_['Root_M']; ch = SP[5]
    def spine(c):
        q[root] = qY(g['yaw']) @ qX(-c) @ qZ(g['roll']); p[root] = r[root] + Vector((g['hipX'], g['hipY'], g['hipZ']))
        for i, w in zip(SP, (.08, .12, .20, .22, .20, .18)): hang(i, q[par[i]] @ qY(g['spineY'] * w) @ qX(g['spineP'] * w) @ qZ(g['spineR'] * w))
    lo, hi, want = -1.4, 1.5, r[ch].y + g['chestY']
    for _ in range(15):
        c = (lo + hi) / 2; spine(c)
        if p[ch].y < want: lo = c
        else: hi = c
    spine((lo + hi) / 2); CQ, RQ = q[ch], q[root]; H = qY(head[0]) @ qX(head[1]) @ qZ(head[2])
    for i, k in enumerate(('Neck_M', 'Neck1_M', 'Neck2_M')): hang(id_[k], CQ.slerp(H, .22 + .2 * i) @ qX(g['neckP'] * (.45 + .275 * i)))
    hd = id_['Head_M']; hang(hd, H); follow = lambda P, d0, d1: ((P @ d0).rotation_difference(d1) @ P)
    def bend(a, t, l1, l2, pole):
        d = t - a; D = max(min(d.length, (l1 + l2) * .998), abs(l1 - l2) * 1.04 + .002); u = d.normalized(); t = a + u * D; c = max(-1, min(1, (l1 * l1 + D * D - l2 * l2) / (2 * l1 * D))); k = pole - u * pole.dot(u); return a + u * (l1 * c) + k.normalized() * (l1 * math.sqrt(1 - c * c)), t
    def lift(o, e, l, f):
        if e.y >= f: return e
        h = Vector((e.x - o.x, 0, e.z - o.z)); dy = max(-l, min(l, f - o.y)); rr = math.sqrt(max(1e-6, l * l - dy * dy)); h = h.normalized() if h.length > 1e-4 else -Z; return o + h * rr + Vector((0, dy, 0))
    done = {root, hd, *SP, *[id_[k] for k in ('Neck_M', 'Neck1_M', 'Neck2_M')]}
    for i, (sd, sg) in enumerate((('_L', 1.), ('_R', -1.))):
        a, b, c_, d_, e_ = [id_[k + sd] for k in ('Scapula', 'Shoulder', 'Elbow', 'Wrist', 'Fingers1')]; T = r[e_] + Vector(g['feet'][i]); fq = qX(g['pitch'][i]); w = T + fq @ (r[d_] - r[e_]); hang(a, CQ); l = CQ.conjugated() @ (w - p[a]); l0 = r[d_] - r[a]; da = max(-1.3, min(1.3, math.atan2(l.z, -l.y) - math.atan2(l0.z, -l0.y))); q[a] = CQ @ qX(-da * .42); p[a] += (CQ @ Y) * max(-.012, min(.020, (l0.length - l.length) * .42)); hang(b, q[a]); l1, l2 = (r[c_] - r[b]).length, (r[d_] - r[c_]).length; st = max(1, min(1.09, (w - p[b]).length / ((l1 + l2) * .998))); E, w2 = bend(p[b], w, l1 * st, l2 * st, CQ @ Vector((sg * (.10 + .2 * g['splay']), .12 + .5 * g['splay'], -1))); E = lift(p[b], E, l1 * st, .021); T += w2 - w; q[b] = follow(q[a], r[c_] - r[b], E - p[b]); p[c_] = E; q[c_] = follow(q[b], r[d_] - r[c_], w2 - E); p[d_] = w2; q[d_] = q[c_].slerp(fq, .75); q[e_] = qX(g['pitch'][i] * .5); p[e_] = T; done |= {a, b, c_, d_, e_}
        a, b, c_, d_ = [id_[k + sd] for k in ('Hip', 'Knee', 'Ankle', 'Toes1')]; T = r[d_] + Vector(g['feet'][2 + i]); hang(a, RQ); h0 = p[a]; d0 = r[d_] - r[a]; d1 = T - h0; ln = max(-1.2, min(1.2, math.atan2(d1.z, max(.02, -d1.y)) - math.atan2(d0.z, -d0.y))); th = g['pitch'][2 + i] - ln * .5 * (.55 if ln > 0 else 1) + max(-1.25, min(.22, (d1.length / d0.length - 1) * 1.9)) * g['on']; an = T + qX(th) @ (r[c_] - r[d_]); an.y = max(an.y, T.y + .006) if g['on'] else an.y; l1, l2 = (r[b] - r[a]).length, (r[c_] - r[b]).length; rx = RQ @ X; pole = (an - h0).normalized().cross(rx) + rx * (sg * (.10 + .14 * g['splay'])); st = max(1, min(1.12, (an - h0).length / ((l1 + l2) * .998))); kn, a2 = bend(h0, an, l1 * st, l2 * st, pole); kn = lift(h0, kn, l1 * st, .024)
        q[a] = follow(RQ, r[b] - r[a], kn - h0); p[b] = kn; q[b] = follow(q[a], r[c_] - r[b], a2 - kn); p[c_] = a2; q[c_] = (r[d_] - r[c_]).rotation_difference(T - a2); q[d_] = qX(0 if g['on'] else th * .8); p[d_] = T; done |= {a, b, c_, d_}
    j = id_['Jaw_M']; hang(j, H @ qX(jaw)); done.add(j)
    for sd, sg in (('_L', -1.), ('_R', 1.)): j = id_['Ear' + sd]; hang(j, H @ qZ(sg * g['earS']) @ qX(-g['earP']) @ qY(sg * g['earP'] * .5)); done.add(j)
    down = 1 - float(sstep(-.6, -.3, g['tailP'])); tq = RQ.slerp(qY(g['yaw']), down) @ qY(-g['tailY']) @ qX(g['tailP']); t0 = id_['Tail0_M']; P0 = p[root] + RQ @ (r[t0] - r[root]); last = RQ
    for i in range(10):
        j = id_['Tail%d_M' % i]; sl = .0311
        if i: tq = tq @ qY(-g['tailW'] / 9) @ qX(g['tailC'] / 9)
        Q1 = P0 + tq @ (-Z * sl)
        if down > 0 and i: Q1.y = Q1.y + (min(Q1.y, .016) - Q1.y) * down
        Q1.y = max(Q1.y, .016) if pose != 'leap' else Q1.y; d = (Q1 - P0).normalized(); last = (last @ -Z).rotation_difference(d) @ last; q[j] = last; p[j] = P0; P0 = P0 + d * sl; done.add(j)
    for i in range(n):
        if i not in done: hang(i, q[par[i]])
    A = np.stack([np.array(k.to_matrix()) for k in q]); t = np.stack([np.array(p[i] - q[i] @ r[i]) for i in range(n)]); P = np.einsum('vj,jab,vb->va', C['W'], A, C['P'], optimize=True) + C['W'] @ t; N = np.einsum('vj,jab,vb->va', C['W'], A, C['N'], optimize=True); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9); c = coat(C['P'], C['N'], C['K'], C['eye'], lid, jaw, pupil); T = C['T']; fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); T = T[:, ::-1] if (fn * N[T[:, 0]]).sum() < 0 else T
    pt = Part(P, N, T, np.where(c < .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055), 0, .4); pt.M[np.isin(C['K'], (1, 2)), 0] = .08; M = at(x, y, z, yaw, s, pitch); add(pt, M, 'cat'); return dict(M=M, head=np.array(M @ (p[hd] + H @ Vector((0, .02, .08)))))

# ---------------------------------------------------------------- the gubbies of GUBBY'S LAYERS, built by their own script
_gub = None; _gubs = {}
def gubbies():
    global _gub
    if _gub is None: sys.path.insert(0, os.path.join(SHOP, 'gubbys-layers', 'tools')); _gub = module('styles', os.path.join(SHOP, 'gubbys-layers', 'tools', 'styles.py')); _gub.ST = _gub.S['A']
    return _gub
def claythings(key, build, M):          # build makes objects in the z-up world around the origin; they are kept and used again
    if key not in _gubs:
        had = set(bpy.data.objects); build(gubbies()); _gubs[key] = [o.data for o in bpy.data.objects if o not in had]; [bpy.data.objects.remove(o) for o in list(bpy.data.objects) if o not in had]
    _index[0] += 1; idx = _index[0]
    for i, d in enumerate(_gubs[key]): o = bpy.data.objects.new('clay', d); put(o, M, index=idx); o.matrix_world = UP @ Matrix(M) @ UP.inverted()
def gubby(x, z, yaw=0, y=0, s=.62, col='#3fa7e0', belly='#bfe6f7', hands=None, mouth=1, look=(0, 0), nub=True): M = at(x, y, z, yaw, s); claythings((col, str(hands), mouth, look, nub), lambda K: K.gubby((0, 0, 0), 1, col, 0, hands, nub, mouth, look, belly), M); return dict(M=M, head=np.array(M @ Vector((0, .9, .45))))

# ---------------------------------------------------------------- the diver of DIVERS, only read
_div = None
def diver(M, pose='stand', head=None, index=None):
    global _div
    if _div is None:
        d = os.path.join(SHOP, 'divers', 'tools'); here = os.getcwd(); _div = module('clay_diver', os.path.join(d, 'clay_diver.py'))
    D = _div; k = {'stand': D.FRAMES, 'box': 0, 'crouch': D.FRAMES + 2, 'push': D.FRAMES + 4}.get(pose); D.setpose(D.FIRST + D.AERO.index(pose) if k is None else k); inv = D.LAY.inverted(); _index[0] += 1; low = 9
    for n, m in D.pieces():
        if (n, 'd') not in _model: o = D.load(n); _model[(n, 'd')] = o.data; bpy.data.objects.remove(o)
        m = inv @ m
        if head and 'head' in n: c = Matrix.Translation(m.translation); m = c @ Matrix.Rotation(head[0], 4, 'Y') @ Matrix.Rotation(head[1], 4, 'X') @ c.inverted() @ m
        put(bpy.data.objects.new('diver', _model[(n, 'd')]), M @ m, index=_index[0])
    return dict(M=M)

# ---------------------------------------------------------------- pictures standing in the scene: the guests from AREA 69, who only exist as renders
def card(path, x, z, h, y=0, yaw=0, flip=False, glow=.35):
    im = bpy.data.images.load(os.path.join(SHOP, path), check_existing=True); w = h * im.size[0] / im.size[1]; k = ('card', path)
    if k not in _mat: _mat[k] = texmat('card', im, .9, glow, True)
    m = bpy.data.meshes.new('card'); a = -1 if flip else 1; m.from_pydata([(-w / 2 * a, 0, 0), (w / 2 * a, 0, 0), (w / 2 * a, h, 0), (-w / 2 * a, h, 0)], [], [(0, 1, 2, 3)]); l = m.uv_layers.new(name='uv'); l.data.foreach_set('uv', (0, 0, 1, 0, 1, 1, 0, 1)); m.materials.append(_mat[k]); return put(bpy.data.objects.new('card', m), at(x, y, z, yaw))
def words(text, M, size, col, font='09-fighting/Brawlhaus-Bold.ttf', glow=0., depth=.02, keep=False):
    c = bpy.data.curves.new('t', 'FONT'); c.body = text; c.font = bpy.data.fonts.load(os.path.join(FONTS, font), check_existing=True); c.size = size; c.extrude = depth; c.align_x = 'CENTER'; c.align_y = 'CENTER'; o = bpy.data.objects.new('t', c); c.materials.append(flat(col, .5, glow)); return put(o, M, keep)
def plane(P, col, keep=False, glow=0., ro=.9): m = bpy.data.meshes.new('plane'); m.from_pydata([tuple(p) for p in P], [], [tuple(range(len(P)))]); m.materials.append(flat(col, ro, glow) if isinstance(col, int) else col); return put(bpy.data.objects.new('plane', m), None, keep)

# ---------------------------------------------------------------- light, camera, picture
def lamp(p, e, size=.5, col=(1, .86, .68), to=None, keep=False, kind='AREA'):
    l = bpy.data.lights.new('l', kind); l.energy = e; l.color = col
    if kind == 'AREA': l.size = size
    elif kind == 'SUN': l.angle = size
    else: l.shadow_soft_size = size
    o = bpy.data.objects.new('l', l); put(o, None, keep); a = Vector((p[0], -p[2], p[1])); b = Vector((to[0], -to[2], to[1])) if to is not None else a - Vector((0, 0, 1)); o.location = a; o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = (b - a).to_track_quat('-Z', 'Y'); return o
def world(cam=(.03, .03, .10), amb=(.45, .36, .30), k=.7):       # what the camera sees behind everything, and the light from all around
    s = bpy.context.scene; w = s.world or bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; t = w.node_tree; t.nodes.clear(); o = t.nodes.new('ShaderNodeOutputWorld'); a, b = t.nodes.new('ShaderNodeBackground'), t.nodes.new('ShaderNodeBackground'); a.inputs[0].default_value = (*amb, 1); a.inputs[1].default_value = k; b.inputs[0].default_value = (*cam, 1); m = t.nodes.new('ShaderNodeMixShader'); l = t.nodes.new('ShaderNodeLightPath'); t.links.new(l.outputs['Is Camera Ray'], m.inputs[0]); t.links.new(a.outputs[0], m.inputs[1]); t.links.new(b.outputs[0], m.inputs[2]); t.links.new(m.outputs[0], o.inputs[0])
DRAFT = 'draft' in MYARGS
def setup():
    clean(); s = bpy.context.scene; s.render.engine = 'CYCLES'; gpu(); c = s.cycles; c.samples = 16 if DRAFT else 28; c.use_adaptive_sampling = True; c.adaptive_threshold = .05; c.use_denoising = True; c.max_bounces = 5; c.transparent_max_bounces = 12; s.view_settings.view_transform = 'Standard'; s.render.use_persistent_data = True; v = s.view_layers[0]; v.use_pass_z = True; v.use_pass_normal = True; v.use_pass_object_index = True
    k = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(k); s.camera = k; world()
def view(eye, to, fov=.7, roll=0.):
    c = bpy.context.scene.camera; e, a = Vector((eye[0], -eye[2], eye[1])), Vector((to[0], -to[2], to[1])); c.location = e; c.rotation_mode = 'QUATERNION'; c.rotation_quaternion = (a - e).to_track_quat('-Z', 'Y') @ Quaternion((0, 0, 1), roll); c.data.sensor_fit = 'VERTICAL'; c.data.angle_y = fov; c.data.clip_start = .02; c.data.clip_end = 400
def screen(p):                   # where a point of the world lands in the picture, 0..1 from the top left: for the tails of the balloons
    from bpy_extras.object_utils import world_to_camera_view; bpy.context.view_layer.update(); q = world_to_camera_view(bpy.context.scene, bpy.context.scene.camera, Vector((p[0], -p[2], p[1]))); return round(q.x, 3), round(1 - q.y, 3)
def blur(a, s):
    r = max(1, int(s * 3)); k = np.exp(-.5 * (np.arange(-r, r + 1) / s) ** 2); k /= k.sum()
    for ax in (0, 1): p = np.pad(a, [(r, r) if i == ax else (0, 0) for i in range(a.ndim)], 'edge'); a = sum(w * np.take(p, np.arange(i, i + a.shape[ax]), ax) for i, w in enumerate(k))
    return a
def ink(path, out, line=1., dots=1., gain=.88, sc=1.):
    """from render to comic: flat steps of light, black lines where things end or fold, dots in the shade"""
    line = line * sc; i = oiio.ImageInput.open(path); ch = {}
    while True:
        s = i.spec(); a = i.read_image(oiio.FLOAT).reshape(s.height, s.width, -1); ch.update({n: a[..., k] for k, n in enumerate(s.channelnames)})
        if not i.seek_subimage(i.current_subimage() + 1, 0): break
    i.close(); f = lambda *e: next(ch[k] for k in ch if any(k.endswith(x) for x in e)); C = np.stack([f('Combined.R', 'Image.R'), f('Combined.G', 'Image.G'), f('Combined.B', 'Image.B')], 2) * gain * V(.95, 1.0, 1.14); Z = np.minimum(f('Depth.Z', 'Depth.V', '.Z'), 1e3); N = np.stack([f('Normal.X'), f('Normal.Y'), f('Normal.Z')], 2); I = f('IndexOB.X', 'IndexOB.V', 'Index.X', 'Object Index.X'); C = np.clip(C, 0, 1); C = np.where(C < .0031308, C * 12.92, 1.055 * np.maximum(C, 1e-9) ** (1 / 2.4) - .055)
    h, w = Z.shape; L = C @ V(.3, .59, .11); l = blur(L, 1.6); n = 6; q = l * n; b = np.floor(q); t = q - b; st = (b + sstep(.36, .64, t)) / n; st = st * .62 + l * .38; C = np.clip(C * ((st + .02) / (l + .02))[..., None], 0, 1); g = C.mean(2, keepdims=True); C = np.clip(g + (C - g) * 1.18, 0, 1)
    d = lambda a, k, ax: np.abs(np.roll(a, k, ax) - a); e = np.zeros((h, w)); z = np.log(np.maximum(Z, .01))
    for ax in (0, 1):
        idx = (d(I, 1, ax) > .5); jump = np.abs(np.roll(z, 1, ax) + np.roll(z, -1, ax) - 2 * z); nn = np.abs(np.roll(N, 1, ax) - N).sum(2); e = np.maximum(e, (np.minimum(Z, np.roll(Z, 1, ax)) < 110) * np.maximum.reduce([idx * (d(z, 1, ax) > .004) * 1., sstep(.020, .05, jump) * (Z < 900), sstep(.75, 1.25, nn) * .75]))
    e[:2] = e[-2:] = 0; e[:, :2] = e[:, -2:] = 0; k = 1.15 * line; e = np.clip(blur(e, k) * 2.5 * max(1, k), 0, 1); busy = blur(e, 9 * line); e = e * (1 - .72 * sstep(.30, .62, busy)); y, x = np.mgrid[:h, :w]; c = 9. * sc; u, v = (x + y) / c / 1.4142, (x - y) / c / 1.4142; r = np.hypot(u - np.round(u), v - np.round(v)); dark = np.clip((.40 - blur(L, 3)) / .40, 0, 1) ** .8 * .62; dot = np.clip((dark - r) * c / 1.2 + .5, 0, 1) * (dark > .06) * .55 * dots; dot = dot * (1 - .6 * sstep(.25, .5, busy)); C = C * (1 - dot[..., None]) + np.array((.05, .03, .09)) * dot[..., None]; C = C * (1 - e[..., None]) + np.array((.045, .03, .07)) * e[..., None]
    o = oiio.ImageOutput.create(out); s = oiio.ImageSpec(w, h, 3, oiio.UINT8); s.attribute('Compression', 'jpeg:80') if out.endswith('.jpg') else None; o.open(out, s); o.write_image((np.clip(C, 0, 1) * 255 + .5).astype(np.uint8)); o.close()
def shoot(name, w, h, marks=None, **k):
    t0 = time.time()
    s = bpy.context.scene; r = s.render; r.resolution_x, r.resolution_y, r.resolution_percentage = w, h, 50 if DRAFT else 100; im = r.image_settings
    if hasattr(im, 'media_type'): im.media_type = 'MULTI_LAYER_IMAGE'
    im.file_format = 'OPEN_EXR_MULTILAYER'; im.color_depth = '32'; p = os.path.join(OUT, name + '.exr'); r.filepath = p; bpy.ops.render.render(write_still=True)
    t1 = time.time(); json.dump({a: screen(b) for a, b in (marks or {}).items()}, open(os.path.join(OUT, name + '.json'), 'w'))
    os.makedirs(os.path.join(HERE, 'img'), exist_ok=True); ink(p, os.path.join(OUT, name + '.png') if DRAFT else os.path.join(HERE, 'img', name + '.jpg'), sc=.5 if DRAFT else 1., **k); os.remove(p); print('PANEL %s render %.0f s, ink %.0f s' % (name, t1 - t0, time.time() - t1), flush=True)
def clear():
    for o in LIVE:
        try: bpy.data.objects.remove(o)
        except ReferenceError: pass
    LIVE.clear(); _index[0] = 1; bpy.data.orphans_purge(do_recursive=False) if False else None
