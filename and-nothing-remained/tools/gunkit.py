# What tools/weapons.py builds guns with: hard-edged solids (outlines pushed through, tubes, turned things) with cut-outs and rounded edges, painted per
# point with wear on the edges and dark in the corners, and the writer of the animated GLB files ../gg3d22d bakes. Meters, -z is forward, y up, x right.
import bpy, math, json, struct
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import clay_soldier as cs
from clay_soldier import noise, curve, rgb

#            metal, rough
MATS = [(0, .62), (0, .50), (0, .80), (0, .52), (.55, .40), (.85, .28), (0, .90), (.75, .30), (0, .06), (0, .46), (0, .38)]
SKIN, LEATHER, HAIR, POLY, STEEL, BRIGHT, MATTE, BRASSY, GLASS, WOOD, PLASTIC = range(11)
def At(x, y, z): return Matrix.Translation((x, y, z))
def Ro(rx=0, ry=0, rz=0): return Matrix.Rotation(math.radians(ry), 4, 'Y') @ Matrix.Rotation(math.radians(rx), 4, 'X') @ Matrix.Rotation(math.radians(rz), 4, 'Z')
I4 = Matrix.Identity(4)

# ---------------------------------------------------------------- solids: (points, faces)
def extr(P, x0, x1, M=I4):                     # an outline of (z, y) pushed from x0 to x1
    n = len(P); a = sum(P[i][0] * P[(i + 1) % n][1] - P[(i + 1) % n][0] * P[i][1] for i in range(n)); P = P if a > 0 else P[::-1]
    v = [(x0, y, z) for z, y in P] + [(x1, y, z) for z, y in P]; f = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    return [tuple(M @ Vector(p)) for p in v], f
def box(c, h, rot=(0, 0, 0)):
    M = At(*c) @ Ro(*rot); v, f = extr([(-h[2], -h[1]), (h[2], -h[1]), (h[2], h[1]), (-h[2], h[1])], -h[0], h[0]); return [tuple(M @ Vector(p)) for p in v], f
def frame(axis): w = np.array(axis, float); w /= np.linalg.norm(w); e = np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0)); e /= np.linalg.norm(e); return e, np.cross(w, e), w
def turned(at, axis, prof, seg=32):            # prof: (height along the axis, radius), closed at both ends
    e, f, w = frame(axis); at = np.array(at, float); v = []; m = len(prof)
    for h, r in prof: v += [tuple(at + w * h + (e * math.cos(a) + f * math.sin(a)) * max(r, 1e-5)) for a in np.arange(seg) * 2 * math.pi / seg]
    F = [tuple(range(seg))[::-1], tuple(range((m - 1) * seg, m * seg))]
    for i in range(m - 1): F += [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for j in range(seg)]
    return v, F
def cyl(a, b, r, r2=None, seg=32): a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); return turned(a, b - a, [(0, r), (l, r if r2 is None else r2)], seg)
def zcyl(z0, z1, r, y=0, x=0, r2=None, seg=32): return cyl((x, y, z0), (x, y, z1), r, r2, seg)
def pipe(P, r, n=5, seg=12, flat=1.):          # a rod bent through points
    Q = curve(P, n) if len(P) > 2 else np.array(P, float); r = np.interp(np.linspace(0, 1, len(Q)), np.linspace(0, 1, len(P)), np.full(len(P), r) if np.ndim(r) == 0 else r); v, F, m = [], [], len(Q); up = None
    for i in range(m):
        w = Q[min(i + 1, m - 1)] - Q[max(i - 1, 0)]; w /= np.linalg.norm(w)
        if up is None: up = frame(w)[0]
        e = up - w * (up @ w); e /= np.linalg.norm(e); up = e; f = np.cross(w, e); v += [tuple(Q[i] + (e * math.cos(a) + f * math.sin(a) * flat) * r[i]) for a in np.arange(seg) * 2 * math.pi / seg]
    F = [tuple(range(seg))[::-1], tuple(range((m - 1) * seg, m * seg))]
    for i in range(m - 1): F += [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for j in range(seg)]
    return v, F
def rrect(z0, y0, z1, y1, r, n=4):             # an outline with round corners
    P = []
    for cz, cy, a in ((z1 - r, y1 - r, 0), (z0 + r, y1 - r, 90), (z0 + r, y0 + r, 180), (z1 - r, y0 + r, 270)): P += [(cz + r * math.cos(math.radians(a + 90 * i / n)), cy + r * math.sin(math.radians(a + 90 * i / n))) for i in range(n + 1)]
    return P
def smooth(P, n=4): Q = curve([(a, b, 0) for a, b in P] + [(P[0][0], P[0][1], 0)], n)[:-1]; return [(q[0], q[1]) for q in Q]      # a rounder outline through the same corners

def obj(s):
    me = bpy.data.meshes.new('m'); me.from_pydata(s[0], [], s[1]); me.validate(); me.update(); o = bpy.data.objects.new('o', me); bpy.context.scene.collection.objects.link(o); return o

class Part:
    def __init__(s, name, alone=False): s.name, s.alone = name, alone; s.P, s.N, s.C, s.M, s.W = [], [], [], [], []      # alone: other parts throw no shade on it (it moves away from them)
    def add(s, solid, col, mat, bev=.0008, cuts=(), seg=2, wear=1., ang=38, M=None, mirror=False):
        if mirror: s.add(solid, col, mat, bev, cuts, seg, wear, ang, M); solid = ([(-x, y, z) for x, y, z in solid[0]], [f[::-1] for f in solid[1]]); cuts = [([(-x, y, z) for x, y, z in c[0]], [f[::-1] for f in c[1]]) for c in cuts]
        o = obj(solid); kill = [o]; bpy.context.view_layer.update()
        o.data.materials.append(None); o.data.materials.append(None)
        for c in cuts: k = obj(c); kill.append(k); b = o.modifiers.new('c', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = k; b.solver = 'EXACT'
        if bev: b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(35); b.material = 1; b.use_clamp_overlap = True
        e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); V = np.array([v.co[:] for v in e.vertices]).reshape(-1, 3)
        if M is not None: m = np.array(M); V = V @ m[:3, :3].T + m[:3, 3]
        n = len(e.polygons); polys = [tuple(p.vertices) for p in e.polygons]; edge = np.array([p.material_index for p in e.polygons]) == 1; e.calc_loop_triangles(); tris = np.array([(*t.vertices, t.polygon_index) for t in e.loop_triangles]).reshape(-1, 4)
        # normals that keep flat things flat: every corner takes what lies next to it within an angle, weighted by size
        tv = V[tris[:, :3]]; cr = np.cross(tv[:, 1] - tv[:, 0], tv[:, 2] - tv[:, 0]); fn = np.zeros((n, 3)); np.add.at(fn, tris[:, 3], cr); ar = np.linalg.norm(fn, axis=1); fu = fn / np.maximum(ar, 1e-15)[:, None]
        around = [[] for _ in V]
        for i, p in enumerate(polys):
            for q in p: around[q].append(i)
        lim = math.cos(math.radians(ang)); nn = np.zeros((len(tris), 3, 3)); memo = {}
        for i, (a, b_, c, f) in enumerate(tris):
            for j, q in enumerate((a, b_, c)):
                k = (q, f)
                if k not in memo: w = [x for x in around[q] if fu[x] @ fu[f] > lim]; v = (fn[w]).sum(0) if w else fu[f]; l = np.linalg.norm(v); memo[k] = v / l if l > 1e-15 else fu[f]
                nn[i, j] = memo[k]
        good = np.linalg.norm(cr, axis=1) > 1e-13; k = int(good.sum()); s.P.append(tv[good]); s.N.append(nn[good]); s.C.append(np.tile(rgb(col) if isinstance(col, str) else col, (k, 1))); s.M.append(np.full(k, mat)); s.W.append(edge[tris[:, 3]][good] * wear)
        for q in kill: bpy.data.objects.remove(q)
        return s
    def done(s): s.P, s.N, s.C, s.M, s.W = [np.concatenate(q) for q in (s.P, s.N, s.C, s.M, s.W)]; return s
    def finer(s, L=.007):                     # long triangles are halved until paint and shade have points to sit on
        for _ in range(16):
            e = np.stack([np.linalg.norm(s.P[:, (i + 1) % 3] - s.P[:, i], axis=1) for i in range(3)], 1); k = e.argmax(1); b = e.max(1) > L
            if not b.any(): break
            i = np.flatnonzero(b); k = k[b]; n = len(i); r = np.arange(n); a, c, d = [np.stack([Q[i][r, (k + j) % 3] for Q in (s.P, s.N)]) for j in range(3)]; m = (a + c) / 2; m[1] /= np.maximum(np.linalg.norm(m[1], axis=1, keepdims=True), 1e-9)
            keep = ~b; s.P = np.concatenate([s.P[keep], np.stack([a[0], m[0], d[0]], 1), np.stack([m[0], c[0], d[0]], 1)]); s.N = np.concatenate([s.N[keep], np.stack([a[1], m[1], d[1]], 1), np.stack([m[1], c[1], d[1]], 1)])
            for q in 'CMW': v = getattr(s, q); setattr(s, q, np.concatenate([v[keep], v[i], v[i]]))
        return s

_g = np.random.default_rng(3); RAYS = _g.normal(size=(16, 3)); RAYS /= np.linalg.norm(RAYS, axis=1, keepdims=True)
def paint(parts, hands):                       # shade, wear and grime. Gives every part 'mesh': points, normals, colors, triangles, materials
    for p in parts: p.finer()
    def tree(ps): v = np.concatenate([p.P.reshape(-1, 3) for p in ps]); return BVHTree.FromPolygons(v.tolist(), np.arange(len(v)).reshape(-1, 3).tolist())
    still = [p for p in parts if not p.alone]; whole = tree(still) if still else None; near = [BVHTree.FromPolygons(h['v'].tolist(), h['t'][h['m'] < 2].tolist()) for h in hands]
    for p in parts:
        t = tree([p]) if p.alone else whole; v, n = p.P.reshape(-1, 3), p.N.reshape(-1, 3); c = np.repeat(p.C, 3, 0); w = np.repeat(p.W, 3); m = np.repeat(p.M, 3); key = np.concatenate([np.round(v * 2e4), np.round(n * 20), np.round(c * 255), w[:, None] * 9, m[:, None]], 1).astype(np.int64); _, first, back = np.unique(key, axis=0, return_index=True, return_inverse=True); back = back.reshape(-1)
        v, n, c, w = v[first], n[first], c[first].copy(), w[first]; sh = np.ones(len(v))
        for i in range(len(v)):
            o = Vector(v[i] + n[i] * .0004); q = 0; tot = 0
            for d in RAYS:
                k = float(d @ n[i]); d = d if k > 0 else -d; k = abs(k); tot += k; h = t.ray_cast(o, Vector(d), .05)
                if h[0] is not None: q += k * (1 - h[3] / .05) ** .7
            sh[i] = 1 - .86 * q / tot
            if not p.alone:
                for b in near:
                    h = b.find_nearest(o, .012)
                    if h[0] is not None: sh[i] *= .55 + .45 * h[3] / .012
        a, b, d = noise(v, 18, 0), noise(v, 70, 1), noise(v, 6, 2); c *= (1 + .055 * a + .045 * b + .05 * d)[:, None]; rub = np.clip(w, 0, 1) * np.clip(.55 + .30 * a + .25 * d, 0, 1); lum = c.mean(1, keepdims=True); c = c + (lum * .5 + .085) * rub[:, None] * np.array((1, .98, .95)) * np.where(p.M.size and np.isin(m[first], (GLASS, SKIN)), 0, 1)[:, None]
        p.mesh = dict(v=v, n=n, c=np.clip(c * sh[:, None], .004, 1), t=back.reshape(-1, 3), m=p.M)
        print('PART', p.name, len(v), 'points', len(p.M), 'triangles', flush=True)
def touch(h, tree):                            # a hand gets dark where it lies on something
    v = h['v']; k = np.ones(len(v))
    for i in range(len(v)):
        q = tree.find_nearest(Vector(v[i]), .010)
        if q[0] is not None: k[i] = .42 + .58 * q[3] / .010
    h['c'] = h['c'] * k[:, None]

# ---------------------------------------------------------------- movement
def key(t, K):                                 # values over time, easing in and out
    K = [(a, np.array(b, float)) for a, b in K]
    if t <= K[0][0]: return K[0][1]
    for (a, x), (b, y) in zip(K[:-1], K[1:]):
        if t <= b: f = (t - a) / max(b - a, 1e-6); f = f * f * (3 - 2 * f); return x + (y - x) * f
    return K[-1][1]
def move(p, r=(0, 0, 0), about=(0, 0, 0)): return At(*p) @ At(*about) @ Ro(*r) @ At(*[-q for q in about])

# ---------------------------------------------------------------- the file
def lin(c): return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def glb(path, meshes, clips, step=.1):         # meshes: name -> mesh or None (just a place). clips: name -> frames of name -> matrix; what a frame leaves out is hidden
    bin_, views, acc = bytearray(), [], []
    def put(a, typ, comp, rng=False, target=None):
        while len(bin_) % 4: bin_.append(0)
        d = a.astype({5126: '<f4', 5125: '<u4'}[comp]); views.append(dict(buffer=0, byteOffset=len(bin_), byteLength=d.nbytes, **({'target': target} if target else {}))); bin_.extend(d.tobytes()); q = dict(bufferView=len(views) - 1, componentType=comp, count=len(a), type=typ)
        if rng: q['min'], q['max'] = np.atleast_1d(d.min(0)).astype(float).tolist(), np.atleast_1d(d.max(0)).astype(float).tolist()
        acc.append(q); return len(acc) - 1
    nodes, ms, names = [], [], list(meshes)
    for n in names:
        m = meshes[n]; node = dict(name=n)
        if m:
            pr = []
            for k in range(len(MATS)):
                t = m['t'][m['m'] == k]
                if not len(t): continue
                u, b = np.unique(t.reshape(-1), return_inverse=True); pr.append(dict(attributes=dict(POSITION=put(m['v'][u], 'VEC3', 5126, True), NORMAL=put(m['n'][u], 'VEC3', 5126), COLOR_0=put(lin(m['c'][u]), 'VEC3', 5126)), indices=put(b.reshape(-1), 'SCALAR', 5125), material=k))
            ms.append(dict(primitives=pr)); node['mesh'] = len(ms) - 1
        nodes.append(node)
    an = []
    for c, frames in clips.items():
        F = frames if len(frames) > 1 else frames * 2; ti = put(np.arange(len(F)) * step, 'SCALAR', 5126, True); S, H = [], []
        for i, n in enumerate(names):
            T, Q, Z = [], [], []; last = next((f[n] for f in F if n in f), I4); pq = None
            for f in F:
                last = f.get(n, last); t, q, _ = last.decompose()
                if pq is not None and q.dot(pq) < 0: q.negate()
                pq = q.copy(); T.append(t[:]); Q.append((q.x, q.y, q.z, q.w)); Z.append((1.,) * 3 if n in f else (1e-4,) * 3)
            for path_, a, ty in (('translation', T, 'VEC3'), ('rotation', Q, 'VEC4'), ('scale', Z, 'VEC3')): S.append(dict(input=ti, output=put(np.array(a), ty, 5126))); H.append(dict(sampler=len(S) - 1, target=dict(node=i, path=path_)))
        an.append(dict(name=c, samplers=S, channels=H))
    js = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=ms, materials=[dict(pbrMetallicRoughness=dict(baseColorFactor=[1, 1, 1, 1], metallicFactor=a, roughnessFactor=b)) for a, b in MATS], animations=an, accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(bin_))])
    j = json.dumps(js, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); bin_ += b'\0' * (-len(bin_) % 4)
    with open(path, 'wb') as f: f.write(struct.pack('<4sIII4s', b'glTF', 2, 28 + len(j) + len(bin_), len(j), b'JSON') + j + struct.pack('<I4s', len(bin_), b'BIN\0') + bytes(bin_))
