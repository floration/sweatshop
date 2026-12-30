# kit.py - the modeling kit. Runs inside Blender (numpy, bmesh, Cycles). Units are meters, y is up, things look toward +z, like in the game.
# Soft things are distance fields melted together (Sculpt); hard things are bmesh with beveled edges (Hard). Both end up as a Part.
import bpy, bmesh, math, numpy as np
from mathutils import Vector, Matrix
F = np.float32
K_NONE, K_WOOD, K_GLASS, K_FORM, K_VINYL, K_CLOTH, K_SKIN, K_HAIR, K_GLOW, K_GLAZE, K_FOOD, K_EYE, K_KNIT, K_DENIM, K_CORD, K_METAL, K_STRAW, K_LEATHER = 0, 4, 6, 24, 25, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39


def V(*a): return np.array(a, dtype=np.float64)
def nrm(a): a = np.asarray(a, dtype=np.float64); return a / max(1e-9, np.linalg.norm(a))
def mix(a, b, t): return a + (b - a) * t
def hexc(h): return np.array([(h >> 16 & 255) / 255, (h >> 8 & 255) / 255, (h & 255) / 255])
def sstep(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def rotx(a): c, s = math.cos(a), math.sin(a); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def roty(a): c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def rotz(a): c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def frame(y, z):  # a frame whose y axis is y and whose z axis is as close to z as possible (columns x y z)
    y = nrm(y); x = nrm(np.cross(y, nrm(z))); return np.stack([x, y, np.cross(x, y)], 1)


# ------------------------------------------------------------------ noise
def _h(i, j, k, s):
    n = (i.astype(np.int64) * 374761393 + j.astype(np.int64) * 668265263 + k.astype(np.int64) * 2147483647 + s * 1274126177) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff).astype(F) / 65535
def noise(x, y, z, s=0):
    x, y, z = np.broadcast_arrays(x, y, z); i, j, k = np.floor(x), np.floor(y), np.floor(z); a, b, c = x - i, y - j, z - k; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c); r = 0
    for q in range(8):
        u, v, w = q & 1, q >> 1 & 1, q >> 2; r = r + (a if u else 1 - a) * (b if v else 1 - b) * (c if w else 1 - c) * _h(i + u, j + v, k + w, s)
    return r


# ------------------------------------------------------------------ soft shapes
class Sculpt:
    """Shapes are added one after another; each melts into what is already there by k. cut() carves. fn() bends the finished field."""
    def __init__(s, res=0.006): s.ops = []; s.res = res; s.c = hexc(0xffffff); s.lo = V(9, 9, 9); s.hi = V(-9, -9, -9)
    def col(s, h): s.c = hexc(h) if isinstance(h, int) else np.array(h); return s
    def _add(s, f, lo, hi, k, op, soft=None):
        lo, hi = np.array(lo, float), np.array(hi, float); s.ops.append((f, lo - k - .012, hi + k + .012, k, op, s.c.copy(), soft))
        if op == '+': s.lo = np.minimum(s.lo, lo); s.hi = np.maximum(s.hi, hi)
        return s
    @staticmethod
    def _loc(R, c): R = np.array(R, float); c = np.array(c, float); return lambda x, y, z: ((x - c[0]) * R[0, 0] + (y - c[1]) * R[1, 0] + (z - c[2]) * R[2, 0], (x - c[0]) * R[0, 1] + (y - c[1]) * R[1, 1] + (z - c[2]) * R[2, 1], (x - c[0]) * R[0, 2] + (y - c[1]) * R[1, 2] + (z - c[2]) * R[2, 2])
    def ell(s, c, r, k=.02, R=None, op='+', soft=None):
        r = np.array([r] * 3 if np.isscalar(r) else r, float); R = np.eye(3) if R is None else R; L = s._loc(R, c); e = np.abs(np.array(R)) @ r
        def f(x, y, z): a, b, d = L(x, y, z); k0 = np.sqrt((a / r[0]) ** 2 + (b / r[1]) ** 2 + (d / r[2]) ** 2); k1 = np.sqrt((a / r[0] ** 2) ** 2 + (b / r[1] ** 2) ** 2 + (d / r[2] ** 2) ** 2); return np.where(k0 < 1e-3, -r.min(), k0 * (k0 - 1) / np.maximum(k1, 1e-6))
        return s._add(f, np.array(c) - e, np.array(c) + e, k, op, soft)
    def cone(s, a, b, ra, rb, k=.02, op='+', flat=1.0, side=None, soft=None):
        """round cone; flat < 1 squeezes it along `side`"""
        a, b = np.array(a, float), np.array(b, float); d = b - a; l = max(np.linalg.norm(d), 1e-6); u = d / l; sd = None if side is None else nrm(np.array(side) - u * np.dot(side, u)); m = max(ra, rb)
        def f(x, y, z):
            px, py, pz = x - a[0], y - a[1], z - a[2]; t = px * u[0] + py * u[1] + pz * u[2]; h = np.clip(t / l, 0, 1); qx, qy, qz = px - u[0] * h * l, py - u[1] * h * l, pz - u[2] * h * l
            if sd is not None: w = (qx * sd[0] + qy * sd[1] + qz * sd[2]) * (1 / flat - 1); qx, qy, qz = qx + sd[0] * w, qy + sd[1] * w, qz + sd[2] * w
            r = ra + (rb - ra) * h; q = np.sqrt(qx * qx + qy * qy + qz * qz) - r; return q if sd is None else q * (.5 + .5 * flat)
        return s._add(f, np.minimum(a, b) - m, np.maximum(a, b) + m, k, op, soft)
    def chain(s, p, r, k=.02, op='+', **kw):
        r = [r] * len(p) if np.isscalar(r) else r
        for i in range(len(p) - 1): s.cone(p[i], p[i + 1], r[i], r[i + 1], k, op, **kw)
        return s
    def box(s, c, h, rd=.01, k=.01, R=None, op='+', soft=None):
        h = np.array(h, float); R = np.eye(3) if R is None else R; L = s._loc(R, c); e = np.abs(np.array(R)) @ h
        def f(x, y, z): a, b, d = L(x, y, z); a, b, d = np.abs(a) - h[0] + rd, np.abs(b) - h[1] + rd, np.abs(d) - h[2] + rd; return np.sqrt(np.maximum(a, 0) ** 2 + np.maximum(b, 0) ** 2 + np.maximum(d, 0) ** 2) + np.minimum(np.maximum(a, np.maximum(b, d)), 0) - rd
        return s._add(f, np.array(c) - e, np.array(c) + e, k, op, soft)
    def ring(s, c, axis, Rr, r, k=.004, op='+', soft=None):
        u = nrm(axis); Rm = Rr + r
        def f(x, y, z): px, py, pz = x - c[0], y - c[1], z - c[2]; t = px * u[0] + py * u[1] + pz * u[2]; q = np.sqrt(np.maximum(px * px + py * py + pz * pz - t * t, 0)) - Rr; return np.sqrt(q * q + t * t) - r
        return s._add(f, np.array(c) - Rm, np.array(c) + Rm, k, op, soft)
    def cut(s, how, *a, **kw): return getattr(s, how)(*a, op='-', **kw)
    def fn(s, f, lo=(-9, -9, -9), hi=(9, 9, 9)): s.ops.append((f, np.array(lo, float), np.array(hi, float), 0, 'f', None, None)); return s
    def shell(s, other, off, k=.0): # another sculpt, grown by off
        return s._add(lambda x, y, z: other._run(x, y, z) - off, other.lo - max(off, 0), other.hi + max(off, 0), k, '+')

    def layer(s, base, off, t, mask, lo, hi, k=.0, rd=.003):
        """a sheet of cloth t thick lying `off` above another sculpt, only where mask(x, y, z) < 0"""
        def f(x, y, z): a = np.abs(base._run(x, y, z) - off) - t / 2; m = np.broadcast_to(mask(x, y, z), a.shape); h = np.maximum(rd - np.abs(a - m), 0) / rd; return np.maximum(a, m) + h * h * rd * .25
        return s._add(f, lo, hi, k, '+')

    def _run(s, x, y, z):   # x, y, z: anything that broadcasts together; used for points and for whole grids
        shp = np.broadcast(x, y, z).shape; d = np.full(shp, .5, F); pts = len(shp) == 1 and shp[0] > 200 and len(s.ops) > 12
        for f, lo, hi, k, op, c, soft in s.ops:
            if op == 'f': d = d + f(x, y, z, d).astype(F); continue
            if pts:
                m = (x > lo[0] - .03) & (x < hi[0] + .03) & (y > lo[1] - .03) & (y < hi[1] + .03) & (z > lo[2] - .03) & (z < hi[2] + .03)
                if not m.any(): continue
                q = np.full(shp, .5 if op == '+' else 9., F); q[m] = f(x[m], y[m], z[m])
            else: q = f(x, y, z).astype(F)
            if op == '+': h = np.maximum(k - np.abs(d - q), 0) / k if k > 0 else 0; d = np.minimum(d, q) - h * h * k * .25
            else: q = -q; h = np.maximum(k - np.abs(d - q), 0) / k if k > 0 else 0; d = np.maximum(d, q) + h * h * k * .25
        return d
    def at(s, P): P = np.asarray(P, F); return s._run(P[:, 0], P[:, 1], P[:, 2])
    def grad(s, P, e=.0012): g = np.stack([s.at(P + np.eye(3)[i] * e) - s.at(P - np.eye(3)[i] * e) for i in range(3)], 1); l = np.linalg.norm(g, axis=1, keepdims=True); return g / np.maximum(l, 1e-9)
    def colors(s, P):
        P = np.asarray(P, F); d = np.full(len(P), .5, F); C = np.ones((len(P), 3)); x, y, z = P.T
        for f, lo, hi, k, op, c, soft in s.ops:
            if op == 'f': continue
            q = f(x, y, z).astype(F); w = k if soft is None else soft
            if op == '+': m = np.clip(.5 + .5 * (d - q) / max(w * .5, 1e-4), 0, 1)[:, None]; C = C * (1 - m) + c * m; h = np.maximum(k - np.abs(d - q), 0) / max(k, 1e-6); d = np.minimum(d, q) - h * h * k * .25
            else:
                if soft is not None: m = np.clip(.5 + .5 * (-q - d) / max(soft, 1e-4), 0, 1)[:, None]; C = C * (1 - m) + c * m   # a cut with `soft` paints its inside
                h = np.maximum(k - np.abs(d + q), 0) / max(k, 1e-6); d = np.maximum(d, -q) + h * h * k * .25
        return C
    def grid(s, res):
        lo, hi = s.lo - res * 3 - .01, s.hi + res * 3 + .01; n = np.ceil((hi - lo) / res).astype(int) + 1; ax = [(lo[i] + np.arange(n[i]) * res).astype(F) for i in range(3)]; d = np.full(n, .5, F)
        for f, blo, bhi, k, op, c, soft in s.ops:
            a = [max(0, int((blo[i] - lo[i]) / res) - 2) for i in range(3)]; b = [min(n[i], int((bhi[i] - lo[i]) / res) + 3) for i in range(3)]
            if any(a[i] >= b[i] for i in range(3)): continue
            sl = tuple(slice(a[i], b[i]) for i in range(3)); x, y, z = ax[0][sl[0]][:, None, None], ax[1][sl[1]][None, :, None], ax[2][sl[2]][None, None, :]; e = d[sl]
            if op == 'f': d[sl] = e + f(x, y, z, e); continue
            q = np.broadcast_to(f(x, y, z), e.shape).astype(F)
            if op == '+': h = np.maximum(k - np.abs(e - q), 0) / k if k > 0 else 0; d[sl] = np.minimum(e, q) - h * h * k * .25
            else: q = -q; h = np.maximum(k - np.abs(e - q), 0) / k if k > 0 else 0; d[sl] = np.maximum(e, q) + h * h * k * .25
        return lo, d
    def surf(s, o, d, far=1.0, n=60):
        """where a ray from outside first meets the shape"""
        o = np.array(o, float); d = nrm(d); t = 0.
        for _ in range(n):
            q = float(s.at((o + d * t)[None])[0]); t += q * .8
            if abs(q) < 1e-4 or t > far: break
        return o + d * t
    def mesh(s, faces=6000, kind=K_NONE, ro=.6, me=0., em=0, res=None, colors=True, keep=None):
        res = res or s.res; lo, d = s.grid(res); P, T = nets(lo, d, res)
        for _ in range(3): q = s.at(P)[:, None]; P = P - s.grad(P, res * .35) * np.clip(q, -res, res) * .8
        P, T = decimate(P, T, faces, None if keep is None else keep(P)); N = s.grad(P); C = s.colors(P) if colors else np.tile(s.c, (len(P), 1))
        # the field's normal is wrong where the outside of a thin thing faces the other way
        A = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); fn = np.zeros_like(P); [np.add.at(fn, T[:, i], A) for i in range(3)]; bad = (fn * N).sum(1) < 0; N[bad] = fn[bad] / np.maximum(np.linalg.norm(fn[bad], axis=1, keepdims=True), 1e-12)
        return Part(P, N, T, C, kind, ro, me, em)


def nets(lo, d, res):
    s = d < 0; nx, ny, nz = d.shape; c = [s[i:nx - 1 + i, j:ny - 1 + j, k:nz - 1 + k] for i in (0, 1) for j in (0, 1) for k in (0, 1)]; tot = sum(q.astype(np.int8) for q in c); act = (tot > 0) & (tot < 8); idx = np.argwhere(act); num = np.full(act.shape, -1, np.int64); num[act] = np.arange(len(idx))
    P = np.zeros((len(idx), 3)); W = np.zeros(len(idx)); i0, j0, k0 = idx.T; cor = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]; val = {q: d[i0 + q[0], j0 + q[1], k0 + q[2]] for q in cor}
    for a in cor:
        for ax in range(3):
            if a[ax]: continue
            b = tuple(1 if i == ax else a[i] for i in range(3)); va, vb = val[a], val[b]; m = (va < 0) != (vb < 0); t = np.where(m, va / np.where(m, va - vb, 1), 0)
            for i in range(3): P[:, i] += np.where(m, a[i] + (t if i == ax else 0), 0)
            W += m
    P = (P / W[:, None] + idx) * res + lo; Q = []
    for ax in range(3):
        a = [slice(1, -1)] * 3; a[ax] = slice(0, -1); b = [slice(1, -1)] * 3; b[ax] = slice(1, None); x, y = s[tuple(a)], s[tuple(b)]; m = np.argwhere(x != y); m = m + np.array([0 if i == ax else 1 for i in range(3)])
        if not len(m): continue
        fl = s[m[:, 0], m[:, 1], m[:, 2]]; u, w = (ax + 1) % 3, (ax + 2) % 3; e = np.eye(3, dtype=int); q = [m - e[u] * du - e[w] * dw for du, dw in ((1, 1), (0, 1), (0, 0), (1, 0))]; q = np.stack([num[r[:, 0], r[:, 1], r[:, 2]] for r in q], 1); q[~fl] = q[~fl][:, ::-1]; Q.append(q)
    Q = np.concatenate(Q); Q = Q[(Q >= 0).all(1)]; return P, np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])


def tomesh(P, T): m = bpy.data.meshes.new('t'); m.from_pydata(P.tolist(), [], T.tolist()); m.update(); return m
def decimate(P, T, faces, keep=None):   # keep: 0..1 per point, where the fine triangles should stay
    if len(T) <= faces: return P, T
    o = bpy.data.objects.new('t', tomesh(P, T)); bpy.context.scene.collection.objects.link(o); m = o.modifiers.new('d', 'DECIMATE'); m.ratio = faces / len(T)
    if keep is not None: g = o.vertex_groups.new(name='k'); q = np.clip((keep * 10).astype(int), 0, 10); [g.add(np.where(q == i)[0].tolist(), i / 10, 'REPLACE') for i in range(1, 11)]; m.vertex_group = 'k'; m.invert_vertex_group = True; m.vertex_group_factor = 6
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); k = e.to_mesh(); k.calc_loop_triangles(); n = len(k.vertices); Q = np.empty(n * 3); k.vertices.foreach_get('co', Q); I = np.empty(len(k.loop_triangles) * 3, int); k.loop_triangles.foreach_get('vertices', I); e.to_mesh_clear(); me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me); return Q.reshape(-1, 3), I.reshape(-1, 3)


# ------------------------------------------------------------------ finished pieces
class Part:
    def __init__(s, P, N, T, C, kind=0, ro=.6, me=0., em=0):
        n = len(P); s.P, s.N, s.T = np.array(P, float), np.array(N, float), np.array(T, int); C = hexc(C) if isinstance(C, int) else np.asarray(C, float); s.C = np.tile(C, (n, 1)) if C.ndim == 1 else C.copy(); s.M = np.tile([ro, me, kind, em], (n, 1)).astype(float); s.UV = np.zeros((n, 2)); s.B = np.zeros((n, 2), int); s.W = np.zeros(n); s.S = np.zeros(n, int); s.AO = np.ones(n)
    def moved(s, R, t):
        q = s.copy(); R =np.array(R, float); q.P = q.P @ R.T + np.array(t, float); Ri = np.linalg.inv(R).T; q.N = q.N @ Ri.T; q.N /= np.maximum(np.linalg.norm(q.N, axis=1, keepdims=True), 1e-9);
        # a mirrored piece must keep its outside outside
        if np.linalg.det(R) < 0: q.T = q.T[:, ::-1]
        return q
    def at(s, x=0, y=0, z=0): return s.moved(np.eye(3), (x, y, z))
    def flip(s): return s.moved(np.diag([-1., 1, 1]), (0, 0, 0))
    def copy(s): q = Part.__new__(Part); [setattr(q, k, getattr(s, k).copy()) for k in ('P', 'N', 'T', 'C', 'M', 'UV', 'B', 'W', 'S', 'AO')]; return q
    def bone(s, a, b=None, w=0): s.B[:, 0] = a; s.B[:, 1] = a if b is None else b; s.W[:] = w; return s
    def slot(s, k): s.S[:] = k; return s
    def em(s, e): s.M[:, 3] = e; return s
def join(ps):
    ps = [p for p in ps if p is not None and len(p.P)]; q = ps[0].copy(); off = np.cumsum([0] + [len(p.P) for p in ps[:-1]]); q.T = np.concatenate([p.T + o for p, o in zip(ps, off)]); [setattr(q, k, np.concatenate([getattr(p, k) for p in ps])) for k in ('P', 'N', 'C', 'M', 'UV', 'B', 'W', 'S', 'AO')]; return q


# ------------------------------------------------------------------ hard shapes
def frombm(bm, col, kind=0, ro=.4, me=0., em=0, sharp=40, bevel=0, seg=2, sub=0):
    """bmesh to Part; edges sharper than `sharp` degrees stay crisp, bevel rounds them first"""
    m = bpy.data.meshes.new('h'); bm.normal_update(); bm.to_mesh(m); bm.free(); o = bpy.data.objects.new('h', m); bpy.context.scene.collection.objects.link(o)
    if bevel: b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(35); b.harden_normals = False; b.use_clamp_overlap = True
    if sub: q = o.modifiers.new('s', 'SUBSURF'); q.levels = sub
    m.shade_smooth(); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); k = bpy.data.meshes.new_from_object(e); k.shade_smooth(); k.set_sharp_from_angle(angle=math.radians(sharp)); k.calc_loop_triangles(); nl = len(k.loops); vi = np.empty(nl, int); k.loops.foreach_get('vertex_index', vi); P = np.empty(len(k.vertices) * 3); k.vertices.foreach_get('co', P); P = P.reshape(-1, 3); N = np.empty(nl * 3); k.corner_normals.foreach_get('vector', N); N = N.reshape(-1, 3); T = np.empty(len(k.loop_triangles) * 3, int); k.loop_triangles.foreach_get('loops', T); T = T.reshape(-1, 3)
    key = np.concatenate([vi[:, None], np.round(N * 60).astype(int)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1); bpy.data.objects.remove(o); bpy.data.meshes.remove(m); p = Part(P[vi[first]], N[first], inv[T], col, kind, ro, me, em); bpy.data.meshes.remove(k); return p


def box(c, h, col, bevel=.006, seg=2, R=None, **kw):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=2); [setattr(v, 'co', Vector((v.co.x * h[0], v.co.y * h[1], v.co.z * h[2]))) for v in bm.verts]; p = frombm(bm, col, bevel=min(bevel, min(h) * .9), seg=seg, **kw); return p.moved(np.eye(3) if R is None else R, c)


def lathe(prof, col, n=32, c=(0, 0, 0), sharp=35, wob=None, R=None, arc=None, **kw):
    """spin (radius, height) round y"""
    bm = bmesh.new(); rows = []; full = arc is None; a0, a1 = (0, 2 * math.pi) if full else arc; m = n if full else n + 1
    for r, y in prof:
        if r < 1e-6: rows.append([bm.verts.new((0, y, 0))]); continue
        rows.append([bm.verts.new((math.sin(a) * r * (wob(a, r, y) if wob else 1), y, math.cos(a) * r * (wob(a, r, y) if wob else 1))) for a in [a0 + (a1 - a0) * i / n for i in range(m)]])
    for a, b in zip(rows, rows[1:]):
        for i in range(n):
            j = (i + 1) % m
            if len(a) == 1 and len(b) == 1: continue
            if len(a) == 1: q = (a[0], b[j], b[i])
            elif len(b) == 1: q = (a[i], a[j], b[0])
            else: q = (a[i], a[j], b[j], b[i])
            try: bm.faces.new(q)
            except ValueError: pass
    p = frombm(bm, col, sharp=sharp, **kw); return p.moved(np.eye(3) if R is None else R, c)


def rounded(pts, rad, seg=5, closed=False):
    """a polyline with its corners turned into arcs"""
    pts = [np.array(p, float) for p in pts]; o = []; n = len(pts)
    for i in range(n):
        if not closed and i in (0, n - 1): o.append(pts[i]); continue
        a, b, c = pts[i - 1], pts[i], pts[(i + 1) % n]; r = rad[i] if hasattr(rad, '__len__') else rad; u, w = a - b, c - b; r = min(r, np.linalg.norm(u) * .49, np.linalg.norm(w) * .49); p, q = b + nrm(u) * r, b + nrm(w) * r
        for k in range(seg + 1): t = k / seg; o.append((1 - t) ** 2 * p + 2 * t * (1 - t) * b + t * t * q)
    return o


def curve(p, sub=6):
    p = [np.array(q, float) for q in p]; o = []; m = len(p)
    for i in range(m - 1):
        a, b, c, d = p[max(0, i - 1)], p[i], p[i + 1], p[min(m - 1, i + 2)]
        for k in range(sub): t = k / sub; o.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return o + [p[-1]]


def tube(path, r, col, n=10, closed=False, flat=1, side=None, cap=True, sharp=50, sect=None, **kw):
    """sweep a circle (or sect: list of (a, b) in side/up units) along a path; r may be a list"""
    P = [np.array(p, float) for p in path]; m = len(P); r = [r] * m if np.isscalar(r) else list(r)
    if len(r) != m: r = np.interp(np.linspace(0, 1, m), np.linspace(0, 1, len(r)), r)
    bm = bmesh.new(); rows = []; u = None; sect = sect or [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n) * flat) for k in range(n)]; n = len(sect)
    for i in range(m):
        d = nrm(P[(i + 1) % m] - P[i - 1]) if closed else nrm(P[min(m - 1, i + 1)] - P[max(0, i - 1)])
        if u is None or side is not None: s0 = np.array(side(i) if callable(side) else side, float) if side is not None else (V(0, 1, 0) if abs(d[1]) < .9 else V(1, 0, 0)); u = s0
        u = nrm(u - d * np.dot(u, d)); w = np.cross(d, u); rows.append([bm.verts.new(P[i] + (u * a + w * b) * r[i]) for a, b in sect])
    for i in range(m if closed else m - 1):
        a, b = rows[i], rows[(i + 1) % m]
        for k in range(n): bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    if cap and not closed: bm.faces.new(rows[0][::-1]); bm.faces.new(rows[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return frombm(bm, col, sharp=sharp, **kw)


def ball(c, r, col, n=16, R=None, **kw):
    r = [r] * 3 if np.isscalar(r) else r; bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=n, v_segments=max(6, n * 2 // 3), radius=1); p = frombm(bm, col, sharp=180, **kw).moved(np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]]), (0, 0, 0)); return p.moved((np.eye(3) if R is None else np.array(R)) @ np.diag(r), c)


def slab(outline, h, col, bevel=.004, R=None, c=(0, 0, 0), seg=2, **kw):
    """a flat plate: outline in x/y, thickness h along z, centered"""
    bm = bmesh.new(); f = bm.faces.new([bm.verts.new((p[0], p[1], -h / 2)) for p in outline]); e = bmesh.ops.extrude_face_region(bm, geom=[f]); [setattr(v, 'co', v.co + Vector((0, 0, h))) for v in e['geom'] if isinstance(v, bmesh.types.BMVert)]; bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return frombm(bm, col, bevel=bevel, seg=seg, **kw).moved(np.eye(3) if R is None else R, c)


def rrect(w, h, r, n=5):
    o = []
    for cx, cy, a0 in ((w - r, h - r, 0), (-w + r, h - r, 90), (-w + r, -h + r, 180), (w - r, -h + r, 270)): o += [(cx + math.cos(math.radians(a0 + 90 * k / n)) * r, cy + math.sin(math.radians(a0 + 90 * k / n)) * r) for k in range(n + 1)]
    return o


# ------------------------------------------------------------------ baked shade: how much of the room each point can see
def bake_ao(parts, dist=.35, samples=96, blockers=(), low=.0):
    """parts: Parts that shade each other and themselves. Glass neither casts nor gets any."""
    sc = bpy.context.scene; objs = []; sc.render.engine = 'CYCLES'; gpu(); sc.cycles.samples = samples
    w = sc.world or bpy.data.worlds.new('w'); sc.world = w; w.light_settings.distance = dist
    for p in list(parts) + list(blockers):
        m = tomesh(p.P, p.T); m.shade_smooth(); m.normals_split_custom_set_from_vertices(p.N.tolist()); o = bpy.data.objects.new('ao', m); sc.collection.objects.link(o); objs.append(o); a = m.color_attributes.new('ao', 'FLOAT_COLOR', 'POINT'); m.color_attributes.active_color = a; mt = bpy.data.materials.get('ao') or bpy.data.materials.new('ao'); m.materials.append(mt)
    for o, p in zip(objs, parts):
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.bake(type='AO', target='VERTEX_COLORS'); q = np.empty(len(p.P) * 4, F); o.data.color_attributes['ao'].data.foreach_get('color', q); p.AO = np.clip(low + (1 - low) * q.reshape(-1, 4)[:, 0].astype(float), 0, 1)
    for o in objs: m = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(m)


_gpu = False
def gpu():
    global _gpu
    if _gpu: return
    _gpu = True; p = bpy.context.preferences.addons['cycles'].preferences
    try: p.compute_device_type = 'OPTIX'; p.get_devices(); [setattr(d, 'use', d.type == 'OPTIX') for d in p.devices]; bpy.context.scene.cycles.device = 'GPU'
    except Exception as e: print('PACK no gpu', e)


def clean(): bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.threads_mode = 'FIXED'; bpy.context.scene.render.threads = 10
