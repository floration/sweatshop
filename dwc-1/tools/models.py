# models.py - builds everything and either takes preview pictures or writes data/pack.bin.
#   blender -b -P tools/models.py -- look <names...>     pictures into obj/look_*.png
#   blender -b -P tools/models.py -- pack                everything into data/pack.bin
import sys, os, math, time, struct, zlib, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from kit import *
import people, cast
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else ['look']


def paint(p, s):   # what the game does with the instance's colors
    q = p.C.copy()
    for k, c in ((people.S_SKIN, s.skin), (people.S_HAIR, s.hair), (people.S_TOP, s.top), (people.S_LEGS, s.legs)): m = p.S == k; q[m] *= hexc(c)
    return q


def lin(c): c = np.clip(c, 0, 1); return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def toblender(p, col, name):
    P = p.P[:, [0, 2, 1]] * [1, -1, 1]; N = p.N[:, [0, 2, 1]] * [1, -1, 1]; o = []
    for g in (0, 1):
        t = p.T[(p.M[p.T[:, 0], 2] == K_GLASS) == bool(g)]
        if not len(t): continue
        m = bpy.data.meshes.new(name); m.from_pydata(P.tolist(), [], t.tolist()); m.shade_smooth(); m.normals_split_custom_set_from_vertices(N.tolist()); a = m.color_attributes.new('c', 'FLOAT_COLOR', 'POINT'); C = np.concatenate([lin(col), p.M[:, :1]], 1); a.data.foreach_set('color', C.reshape(-1).astype(np.float32)); b = m.color_attributes.new('m', 'FLOAT_COLOR', 'POINT'); b.data.foreach_set('color', np.stack([p.M[:, 1], (p.M[:, 2] == K_GLOW) * 1., (p.M[:, 2] == K_SKIN) * 1., np.ones(len(P))], 1).reshape(-1).astype(np.float32)); m.materials.append(material(g)); ob = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(ob); o.append(ob)
    return o


def material(glass):
    n = 'glass' if glass else 'solid'; m = bpy.data.materials.get(n)
    if m: return m
    m = bpy.data.materials.new(n); m.use_nodes = True; t = m.node_tree; b = next(x for x in t.nodes if x.type == 'BSDF_PRINCIPLED'); a = t.nodes.new('ShaderNodeAttribute'); a.attribute_name = 'c'; t.links.new(a.outputs['Color'], b.inputs['Base Color']); t.links.new(a.outputs['Alpha'], b.inputs['Roughness']); c = t.nodes.new('ShaderNodeAttribute'); c.attribute_name = 'm'; s = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(c.outputs['Color'], s.inputs[0]); t.links.new(s.outputs[0], b.inputs['Metallic']); t.links.new(s.outputs[1], b.inputs['Emission Strength'])
    if glass: b.inputs['Alpha'].default_value = .35
    return m


def camera(eye, at, fov, w, h, path, samples=40):
    sc = bpy.context.scene; e, a = Vector((eye[0], -eye[2], eye[1])), Vector((at[0], -at[2], at[1])); c = bpy.data.objects.get('cam')
    if not c:
        c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(c); sc.camera = c
        for loc, en, sz, col in (((1.6, -2.2, 2.6), 90, 1.2, (1, .86, .68)), ((-2.2, -1.2, 1.6), 34, 1.6, (.72, .82, 1)), ((.5, 2.4, 2.3), 70, 1.0, (1, .75, .5))): l = bpy.data.lights.new('l', 'AREA'); l.energy = en; l.size = sz; l.color = col; o = bpy.data.objects.new('l', l); o.location = loc; o.rotation_euler = (Vector((0, 0, 1)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
        wd = sc.world or bpy.data.worlds.new('w'); sc.world = wd; wd.use_nodes = True; bg = wd.node_tree.nodes.get('Background') or wd.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.42, .36, .30, 1); bg.inputs[1].default_value = .8
    c.location = e; c.rotation_euler = (a - e).to_track_quat('-Z', 'Y').to_euler(); c.data.angle = fov; c.data.clip_start = .01; sc.render.engine = 'CYCLES'; gpu(); sc.cycles.samples = samples; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = w, h; sc.view_settings.view_transform = 'Standard'; im = sc.render.image_settings
    if hasattr(im, 'media_type'): im.media_type = 'IMAGE'
    im.file_format = 'PNG'; sc.render.filepath = path; bpy.ops.render.render(write_still=True)


HAND = {}
def hands(k):
    if k not in HAND: HAND[k] = people.hand(k)
    return HAND[k]
def assembled(s, mood=2, h=('relax', 'relax')):
    ps = [p.at(*-s.T[p.B[0, 0]][1]).moved(people.rotx(-.85), s.T[p.B[0, 0]][1]) if p.B[0, 0] in (people.B_LIR, people.B_LIL) else p for p in s.parts] + s.heads[mood]
    for i in (0, 1): R, t = s.T[people.B_HAR + 3 * i]; ps.append(hands(h[i]).moved(R, t))
    return join(ps)


def look(names):
    clean(); every = {f.__name__: f for f in cast.CAST}; names = names or list(every); objs = []; x = 0
    for i, n in enumerate(names):
        t = time.time(); s = every[n](); a = assembled(s, i % 3 if len(names) > 1 else 2, ('flat', 'relax') if s.pose == 'waiter' else ('relax', 'relax')); col = paint(a, s); print('PACK %s %d verts %d faces %.1f s' % (n, len(a.P), len(a.T), time.time() - t)); ob = toblender(a, col, n)
        H = s.H; c = H + .32; cam = [((.95, c + .18, 1.75), (0, c - .16, .08), .62, 'a'), ((-.16, H + .70, .82), (0, H + .66, .04), .44, 'f'), ((-1.5, c + .35, -1.25), (0, c - .10, .08), .62, 'b')]
        if s.stand: cam[0] = ((1.2, 1.25, 2.3), (0, .82, 0), .72, 'a'); cam[2] = ((-1.4, 1.35, -2.1), (0, .85, 0), .72, 'b')
        for e, at, fov, w in cam: camera(e, at, fov, 640, 760, os.path.join(ROOT, 'obj', 'look_%s_%s.png' % (n, w)))
        for m in (0, 1): [bpy.data.objects.remove(o) for o in ob]; a = assembled(s, m); ob = toblender(a, paint(a, s), n); camera((.20, H + .70, .80), (0, H + .66, .04), .44, 640, 760, os.path.join(ROOT, 'obj', 'look_%s_%s.png' % (n, 'gs'[m] if m else 'g')))
        [bpy.data.objects.remove(o) for o in ob]
    sheet(names)


def sheet(names):   # put the pictures of one person side by side
    for n in names:
        W = []
        for w in 'afbgs':
            f = os.path.join(ROOT, 'obj', 'look_%s_%s.png' % (n, w))
            if os.path.exists(f): im = bpy.data.images.load(f, check_existing=False); q = np.empty(im.size[0] * im.size[1] * 4, np.float32); im.pixels.foreach_get(q); W.append(q.reshape(im.size[1], im.size[0], 4)); bpy.data.images.remove(im); os.remove(f)
        q = np.concatenate(W, 1); im = bpy.data.images.new('s', q.shape[1], q.shape[0]); im.pixels.foreach_set(q.reshape(-1)); im.filepath_raw = os.path.join(ROOT, 'obj', 'sheet_%s.png' % n); im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)


# ------------------------------------------------------------------ data/pack.bin
CLOTHS = (K_CLOTH, K_KNIT, K_DENIM, K_CORD); WALLS = (20, 21, 22, 23); CACHE = os.path.join(ROOT, 'obj', 'cache')
def tess(p, L, skip=WALLS):
    """split long edges, so that baked shade has points to live on; both sides of an edge split it alike"""
    ok = ~np.isin(p.M[:, 2], skip + (K_GLASS, K_GLOW))
    for _ in range(7):
        T = p.T; e = np.stack([T, np.roll(T, -1, 1)], 2); l = np.linalg.norm(p.P[e[:, :, 0]] - p.P[e[:, :, 1]], axis=2); s = (l > L * 1.0001) & ok[T].all(1)[:, None]
        if not s.any(): break
        k = np.sort(e.reshape(-1, 2), 1); f = s.reshape(-1); u, inv = np.unique(k[f], axis=0, return_inverse=True); inv = inv.reshape(-1); n = len(p.P); mid = np.full(len(f), -1); mid[f] = inv + n; mid = mid.reshape(-1, 3)
        for q in ('P', 'N', 'C', 'M', 'UV', 'W', 'AO'): a = getattr(p, q); setattr(p, q, np.concatenate([a, (a[u[:, 0]] + a[u[:, 1]]) / 2]))
        for q in ('B', 'S'): a = getattr(p, q); setattr(p, q, np.concatenate([a, a[u[:, 0]]]))
        p.N /= np.maximum(np.linalg.norm(p.N, axis=1, keepdims=True), 1e-9); ok = np.concatenate([ok, np.ones(len(u), bool)]); o = [T[~s.any(1)]]; c = s.sum(1)
        for r in range(3):
            i = [r, (r + 1) % 3, (r + 2) % 3]; a, b, d = T[:, i[0]], T[:, i[1]], T[:, i[2]]; m = mid[:, i[0]]; m2 = mid[:, i[1]]
            w = (c == 1) & s[:, i[0]]; o += [np.stack([a[w], m[w], d[w]], 1), np.stack([m[w], b[w], d[w]], 1)]
            w = (c == 2) & s[:, i[0]] & s[:, i[1]]; o += [np.stack([m[w], b[w], m2[w]], 1), np.stack([a[w], m[w], m2[w]], 1), np.stack([a[w], m2[w], d[w]], 1)]
        w = c == 3; a, b, d = T[w].T; x, y, z = mid[w].T; o += [np.stack(q, 1) for q in ((a, x, z), (x, b, y), (z, y, d), (x, y, z))]; p.T = np.concatenate(o)
    return p


def shade(p, dist, blockers=(), low=0., samples=64):
    solid = p.T[p.M[p.T[:, 0], 2] != K_GLASS]
    if not len(solid): return p
    use = np.unique(solid); num = np.zeros(len(p.P), int); num[use] = np.arange(len(use)); q = Part(p.P[use], p.N[use], num[solid], p.C[use]); bake_ao([q], dist, samples, blockers, low); a = p.AO.copy(); a[use] = q.AO; k = p.M[:, 2]; a[np.isin(k, WALLS + (K_GLOW,))] = 1; g = k == K_GLASS; a[g] = p.AO[g]; p.AO = a; return p


def store(name, parts, extra=None):
    os.makedirs(CACHE, exist_ok=True); d = {}
    for m, p in parts.items():
        for q in ('P', 'N', 'T', 'C', 'M', 'UV', 'B', 'W', 'S', 'AO'): d[m + '|' + q] = getattr(p, q)
    if extra is not None: d['!' + name] = np.array(extra, np.float32)
    np.savez(os.path.join(CACHE, name + '.npz'), **d)


def packperson(f):
    t = time.time(); s = f(); n = s.name; opened = [p.at(*-s.T[p.B[0, 0]][1]).moved(people.rotx(-.85), s.T[p.B[0, 0]][1]) if p.B[0, 0] in (people.B_LIR, people.B_LIL) else p for p in s.parts]; body = join(opened); still = join(s.parts); heads = [join(h) for h in s.heads]; hs = [hands('flat' if s.pose == 'waiter' and i == 0 else 'relax').moved(*s.T[people.B_HAR + 3 * i]) for i in (0, 1)]
    shade(body, .22, [heads[2]] + hs); still.AO = body.AO; b = still.B[:, 0]; still.AO[np.isin(b, (people.B_LIR, people.B_LIL))] = .80; e = np.isin(b, (people.B_EYR, people.B_EYL)); still.AO[e] = .55 + .45 * still.AO[e]; still.AO[e & (still.C.min(1) < .8)] = .9
    for h in heads: shade(h, .16, [body])
    x = [s.H, s.belly, float(s.stand)] + [c for h in (s.skin, s.hair, s.top, s.legs) for c in hexc(h)]
    for k in range(people.B_N): R, o = s.T[k]; x += list(R.T.reshape(-1)) + list(o)   # columns x y z, then the place
    store(n, dict([(n, still)] + [(n + '/%d' % i, h) for i, h in enumerate(heads)]), x); print('PACK %s: %d points, %d triangles, %.1f s' % (n, len(still.P) + sum(len(h.P) for h in heads), len(still.T) + sum(len(h.T) for h in heads), time.time() - t))


def packprops(only=None):
    import props
    import things
    for n, p in list(props.build(only).items()) + list(things.build(only)):
        small = p.P.max(0) - p.P.min(0); p = tess(p, .13 if small.max() > .6 else 9)
        if n not in ('PUFF', 'FLAME'): shade(p, .30 if small.max() > .6 else .08)
        store(n, {n: p}); print('PACK %s: %d points, %d triangles, size %.2f %.2f %.2f' % (n, len(p.P), len(p.T), *small))
    if only: return
    for k in ('relax', 'fork', 'flat', 'rod', 'cup'): h = people.hand(k); shade(h, .07); store('hand_' + k, {'hand_' + k: h})


def lookthings(names):   # contact sheets of machines and parts, 24 to a picture
    import props, things
    clean(); every = list(props.build(names or None).items()) + list(things.build(names or None)); W = []
    if not names or 'hands' in names: every += [('hand_' + k, tint(people.hand(k))) for k in ('relax', 'fork', 'flat', 'rod', 'cup')]
    every = [(n, p) for n, p in every if n not in ('PUFF',)]
    for i, (n, p) in enumerate(every):
        lo, hi = p.P.min(0), p.P.max(0); r = float(np.linalg.norm(hi - lo)) / 2; p = p.at(*(-(lo + hi) / 2)).moved(np.eye(3) / r, (0, 0, 0)); ob = toblender(p, p.C, n); f = os.path.join(ROOT, 'obj', '_t.png'); camera((1.6, 1.5, 3.2), (0, 0, 0), .52, 360, 360, f, 24); [bpy.data.objects.remove(o) for o in ob]; im = bpy.data.images.load(f, check_existing=False); q = np.empty(360 * 360 * 4, np.float32); im.pixels.foreach_get(q); W.append(q.reshape(360, 360, 4)); bpy.data.images.remove(im); print('PACK %d %s' % (i, n))
    for k in range(0, len(W), 24):
        c = W[k:k + 24]; c += [np.zeros((360, 360, 4), np.float32)] * (-len(c) % 6); rows = [np.concatenate(c[j:j + 6], 1) for j in range(0, len(c), 6)]; q = np.concatenate(rows[::-1], 0); im = bpy.data.images.new('s', q.shape[1], q.shape[0]); im.pixels.foreach_set(q.reshape(-1)); im.filepath_raw = os.path.join(ROOT, 'obj', 'things_%d.png' % (k // 24)); im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)
def tint(h): h.C = h.C * hexc(0xeab08c); return h


def planes(a):   # small numbers next to each other pack better
    a = np.asarray(a); d = np.diff(a.astype(np.int64), axis=0, prepend=np.zeros((1,) + a.shape[1:], np.int64)); d = d.T.reshape(-1); return d
def by16(d): d = d & 0xffff; return (d & 255).astype(np.uint8).tobytes() + (d >> 8).astype(np.uint8).tobytes()
def mesh(name, p):
    g = p.M[p.T[:, 0], 2] == K_GLASS; T = np.concatenate([p.T[~g], p.T[g]]); used, first = np.unique(T.reshape(-1), return_index=True); order = used[np.argsort(first)]; num = np.zeros(len(p.P), int); num[order] = np.arange(len(order)); T = num[T]; P, N, C, M, UV, B, W, S, AO = (getattr(p, q)[order] for q in ('P', 'N', 'C', 'M', 'UV', 'B', 'W', 'S', 'AO')); n = len(P)
    lo, hi = P.min(0), P.max(0); sc = np.maximum((hi - lo) / 65535, 8e-5 if n > 5000 else 1e-9); q = np.round((P - lo) / sc).astype(int); N = N / np.maximum(np.abs(N).sum(1, keepdims=True), 1e-9); o = N[:, :2].copy(); neg = N[:, 2] < 0; o[neg] = (1 - np.abs(N[neg][:, [1, 0]])) * np.where(N[neg][:, :2] >= 0, 1, -1); o = np.round(o * 511).astype(int) * 64
    uv = np.round(np.clip(UV / 2, -1, 1) * 4095).astype(int) * 8; by = lambda a: np.clip(np.round(a * 255), 0, 255).astype(int); cl = np.isin(M[:, 2], CLOTHS); em = np.where(cl, np.round(M[:, 3]), by(M[:, 3])).astype(int); rows = np.stack([by(C[:, 0]), by(C[:, 1]), by(C[:, 2]), by(AO), by(M[:, 0]), by(M[:, 1]), np.round(M[:, 2]).astype(int), em, B[:, 0], B[:, 1], by(W), S], 1)
    i = T.reshape(-1); top = np.maximum.accumulate(np.concatenate([[-1], i[:-1]])); d = top + 1 - i; data = by16(planes(q)) + by16(planes(o)) + by16(planes(uv)) + (planes(rows) & 255).astype(np.uint8).tobytes() + b''.join((d >> k & 255).astype(np.uint8).tobytes() for k in (0, 8, 16)); return struct.pack('<16sIII6f', name.encode(), n, len(i), int((~g).sum()) * 3, *lo, *sc) + data


def pack(names):
    clean(); every = {f.__name__: f for f in cast.CAST}; have = lambda n: os.path.exists(os.path.join(CACHE, n + '.npz')); al = 'all' in names
    for n, f in every.items():
        if al or n in names or 'people' in names or not have(n): packperson(f)
    big = [n for n in names if n.isupper()]
    if al or 'props' in names or big or not have('PRESS'): packprops(big if big and not al and 'props' not in names else None)
    M, X = [], []
    for f in sorted(os.listdir(CACHE)):
        z = np.load(os.path.join(CACHE, f))
        for m in sorted({k.split('|')[0] for k in z.files if '|' in k}): p = Part(z[m + '|P'], z[m + '|N'], z[m + '|T'], z[m + '|C']); [setattr(p, q, z[m + '|' + q]) for q in ('M', 'UV', 'B', 'W', 'S', 'AO')]; M.append(mesh(m, p))
        X += [struct.pack('<16sI', k[1:].encode(), len(z[k])) + z[k].tobytes() for k in z.files if k[0] == '!']
    raw = struct.pack('<4sII', b'TOPK', len(M), len(X)) + b''.join(M) + b''.join(X); os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True); c = zlib.compressobj(9, zlib.DEFLATED, -15); out = c.compress(raw) + c.flush(); open(os.path.join(ROOT, 'data', 'pack.bin'), 'wb').write(struct.pack('<I', len(raw)) + out); print('PACK %d models, %.1f MB, packed %.1f MB' % (len(M), len(raw) / 1e6, len(out) / 1e6))


if ARGS[0] == 'look': look(ARGS[1:])
if ARGS[0] == 'things': lookthings(ARGS[1:])
if ARGS[0] == 'pack': pack(ARGS[1:])
