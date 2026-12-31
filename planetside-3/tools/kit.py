# kit.py - the workshop the models of LOW WATER are made in (runs inside Blender, see tools/make.py).
# Everything is made twice: a finely sculpted version nobody ever sees in the game, and a light one the game draws. The light one is unwrapped, then
# every spot of its texture looks outward-in at the fine one and writes down what is there: which way it faces, what it is made of, how deep it lies.
# From that the colors, wear and dirt are painted. Meters; y is up, +z is forward, +x is the figure's left, as in the game.
import bpy, bmesh, sys, os, math, time, heapq
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, 'obj', 'bake'); os.makedirs(OUT, exist_ok=True)
FAST = 'fast' in sys.argv                      # a rougher picture, for looking at shapes
F4 = np.float32

def go_easy():                                 # somebody is using this computer: 10 threads at most, idle priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
go_easy()
def say(*a): print('KIT', *a, flush=True)

# ---------------------------------------------------------------- numbers
def unit(v): v = np.asarray(v, float); return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def lin(c): c = np.asarray(c, float); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def srgb(c): c = np.clip(c, 0, 1); return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
def hexc(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)])
def At(x, y, z): return Matrix.Translation((x, y, z))
def Ro(rx=0, ry=0, rz=0): return Matrix.Rotation(math.radians(ry), 4, 'Y') @ Matrix.Rotation(math.radians(rx), 4, 'X') @ Matrix.Rotation(math.radians(rz), 4, 'Z')
I4 = Matrix.Identity(4); MIRROR = Matrix.Scale(-1, 4, (1, 0, 0))
def frame(o, u, v):                            # a place on a body: u and v run along it, w points out of it
    u = unit(u); v = np.asarray(v, float); v = unit(v - u * (v @ u)); w = np.cross(u, v); m = np.eye(4); m[:3, 0], m[:3, 1], m[:3, 2], m[:3, 3] = u, v, w, o; return Matrix(m.tolist())
def curve(P, n=6):                             # smooth through all points
    P = np.array(P, float)
    if len(P) < 3: return P
    Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n: a, b, c, d = Q[i - 1:i + 3]; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])
_r = np.random.default_rng(11); _f = np.fft.fftfreq(64) * 64; _q = np.sqrt(_f[:, None, None] ** 2 + _f[None, :, None] ** 2 + _f[None, None] ** 2); NV = []
for _ in range(3): _s = np.real(np.fft.ifftn(np.fft.fftn(_r.standard_normal((64, 64, 64))) * np.where(_q < 2, 0, 1 / np.maximum(_q, 1) ** 1.6))); NV.append((_s / _s.std()).astype(F4))
def noise(p, s, k=0, one=(1, 1, 1)):           # about -2 to 2, a lump is about 1 / s long
    q = np.mod(p * np.array(one) * s * 8 + 3.7, 64); i = q.astype(int) % 64; f = (q - np.floor(q)).astype(F4); f = f * f * (3 - 2 * f); V = NV[k]; out = 0
    for n in range(8):
        a, b, c = n & 1, n >> 1 & 1, n >> 2 & 1
        out = out + V[(i[:, 0] + a) % 64, (i[:, 1] + b) % 64, (i[:, 2] + c) % 64] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
    return out
def sample(V, p):
    n = np.array(V.shape[:3]); p = np.clip(p, 0, n - 1.001); i = p.astype(np.int64); f = (p - i).astype(F4); out = 0; W = V.reshape(-1); at = (i[..., 0] * n[1] + i[..., 1]) * n[2] + i[..., 2]
    for q in range(8):
        a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1
        out = out + W[at + (a * n[1] + b) * n[2] + c] * (f[..., 0] if a else 1 - f[..., 0]) * (f[..., 1] if b else 1 - f[..., 1]) * (f[..., 2] if c else 1 - f[..., 2])
    return out

# ---------------------------------------------------------------- what things are made of. col: as the screen shows it; own: takes the owner's color
MAT = []; MID = {}
def mat(name, col, rough, metal=0., own=0, wear=0., grime=1., bump=0., bscale=60., vary=.06, camo=None, height=None, under='#5a5c5e'):
    MID[name] = len(MAT); MAT.append(dict(name=name, col=lin(hexc(col)), rough=rough, metal=metal, own=own, wear=wear, grime=grime, bump=bump, bscale=bscale, vary=vary, camo=camo, height=height, under=lin(hexc(under)))); return name
def _groove(x, w): return -np.clip(1 - np.abs(x) / w, 0, 1) ** .7
def molle(p):                                  # rows of flat webbing, sewn down every 38 mm
    y = np.mod(p[:, 1], .038) - .019; row = step(.0132, .0118, np.abs(y)); x = np.mod(p[:, 0] + p[:, 2] * .8, .040) - .020; sew = step(.0022, .0008, np.abs(x)) * step(.0110, .0095, np.abs(y))
    return row * (.0020 + .0002 * np.sin(p[:, 1] * 6000)) - sew * .0014
def ribs(p): return .0006 * np.sin((p[:, 0] + p[:, 2]) * 900)
def checker(p): return .0004 * np.maximum(np.sin(p[:, 1] * 2600 + p[:, 2] * 2600), np.sin(p[:, 1] * 2600 - p[:, 2] * 2600))
def treadplate(p): a = np.mod(p[:, 0] * 14 + p[:, 2] * 14, 1); b = np.mod(p[:, 0] * 14 - p[:, 2] * 14, 1); return .003 * np.maximum(step(.35, .5, a) * step(.65, .5, a) * step(.2, .3, b) * step(.8, .7, b), 0)
mat('paint', '#d2d2d2', .52, 0, own=1, wear=1., bump=.00010, bscale=70)                 # armor in the owner's color
mat('paintdark', '#8c8c8c', .55, 0, own=1, wear=1., bump=.00010, bscale=70)
mat('hull', '#cfcfcf', .60, 0, own=1, wear=.9, bump=.0009, bscale=18, camo='two')
mat('hulldark', '#8a8a8a', .62, 0, own=1, wear=.9, bump=.0009, bscale=18)
mat('polymer', '#2b2d2f', .58, 0, wear=.35, bump=.00005, bscale=220)
mat('polymer2', '#3b3d3d', .62, 0, wear=.35, bump=.00005, bscale=220)
mat('tan', '#7d6a4c', .62, 0, wear=.5, bump=.00005, bscale=220)
mat('olive', '#4b4f36', .62, 0, wear=.5, bump=.00005, bscale=220)
mat('gunmetal', '#2a2c2f', .42, .55, wear=.62, bump=.00004, bscale=160, under='#85878a')
mat('steel', '#6d6f72', .34, .95, wear=.0, bump=.00005, bscale=120)
mat('darksteel', '#393b3e', .38, .90, wear=.5, bump=.00005, bscale=120, under='#8d8f92')
mat('blackhole', '#070708', .85, 0, grime=0)
mat('rubber', '#1c1c1d', .84, 0, bump=.00008, bscale=140)
mat('grip', '#1f2021', .86, 0, height=checker)
mat('brass', '#a8823c', .32, .95)
mat('shell', '#7c1c16', .48, 0, wear=.2)
mat('glass', '#0a1116', .04, 0, grime=.15, vary=0)
mat('amber', '#3a1c06', .04, 0, grime=.15, vary=0)
mat('white', '#c9c8c2', .60, 0, wear=.5)
mat('yellow', '#a87a16', .60, 0, wear=.7)
mat('red', '#8c1d14', .55, 0, wear=.3)
mat('teal', '#27605c', .45, 0, wear=.3)
mat('nylon', '#3a3a35', .92, 0, height=ribs)
mat('burlap', '#6a5a40', .97, 0, bump=.0010, bscale=60)
mat('track', '#3a3632', .62, .6, bump=.0008, bscale=50, wear=.9, under='#8a8784')
mat('tire', '#1b1b1c', .93, 0, bump=.0004, bscale=60)
mat('treadplate', '#55575a', .45, .6, height=treadplate, wear=.4)
mat('heat', '#4a3d38', .45, .8, bump=.0002, bscale=40)
mat('glow', '#ffffff', .5)                     # not baked: shines in the color given to the part
mat('mark', '#d9d6cb', .75, 0, wear=1.4, under='#555555')

# ---------------------------------------------------------------- sculpting: a field of distances, things are pressed onto it and dug out of it
def ell(x, y, z, r):
    a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2); return a * (a - 1) / np.maximum(b, 1e-6)
def rbox(x, y, z, h, rnd):
    q = [np.abs(v) - (h[i] - rnd) for i, v in enumerate((x, y, z))]; return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - rnd
def polydist(x, y, z, Q, R):
    d = np.full(x.shape, 9., F4)
    for a, b, ra, rb in zip(Q[:-1], Q[1:], R[:-1], R[1:]):
        u = b - a; l = max(float(u @ u), 1e-12); t = np.clip(((x - a[0]) * u[0] + (y - a[1]) * u[1] + (z - a[2]) * u[2]) / l, 0, 1)
        d = np.minimum(d, np.sqrt((x - a[0] - t * u[0]) ** 2 + (y - a[1] - t * u[1]) ** 2 + (z - a[2] - t * u[2]) ** 2) - (ra + (rb - ra) * t))
    return d
def both(a, b, r): return np.minimum(np.maximum(a + r, b + r), 0) + np.hypot(np.maximum(a + r, 0), np.maximum(b + r, 0)) - r      # where both are, with a round edge
def outline(x, y, P):                          # signed distance to a closed outline
    P = np.array(P, float); d = np.full(x.shape, 9., F4); s = np.ones(x.shape, F4); n = len(P)
    for i in range(n):
        a, b = P[i], P[i - 1]; e = b - a; wx, wy = x - a[0], y - a[1]; t = np.clip((wx * e[0] + wy * e[1]) / max(e @ e, 1e-12), 0, 1); d = np.minimum(d, (wx - e[0] * t) ** 2 + (wy - e[1] * t) ** 2)
        c1, c2, c3 = y >= a[1], y < b[1], e[0] * wy > e[1] * wx; s = np.where((c1 & c2 & c3) | (~c1 & ~c2 & ~c3), -s, s)
    return s * np.sqrt(d)
def line2(x, y, P):
    P = np.array(P, float); d = np.full(x.shape, 9., F4)
    for a, b in zip(P[:-1], P[1:]): e = b - a; wx, wy = x - a[0], y - a[1]; t = np.clip((wx * e[0] + wy * e[1]) / max(e @ e, 1e-12), 0, 1); d = np.minimum(d, np.hypot(wx - e[0] * t, wy - e[1] * t))
    return d

class Lump:
    def __init__(s, lo, hi, step=.004):
        s.lo, s.step = np.array(lo, float), step * (1.6 if FAST else 1); s.hi = np.array(hi, float); n = np.ceil((s.hi - s.lo) / s.step).astype(int) + 1; s.D = np.full(n, 1, F4); s.E = np.full(n, 1, F4); s.M = np.zeros(n, np.uint8)      # E: the same without what is marked `fine`, for the light version
    def field(s): return lambda x, y, z: sample(s.D, np.stack([(np.asarray(v) - s.lo[i]) / s.step for i, v in enumerate(np.broadcast_arrays(x, y, z))], -1))
    def ap(s, fn, lo, hi, mat, k=.004, op='add', M=None, fine=False):      # op: add, cut, paint. k: how soft the seam is
        m = np.array(M if M is not None else I4); L = np.linalg.inv(m); lo, hi = np.array(lo, float), np.array(hi, float)
        c = np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)]) @ m[:3, :3].T + m[:3, 3]; pad = k + 4 * s.step; n = np.array(s.D.shape)
        a = np.clip(np.floor((c.min(0) - pad - s.lo) / s.step).astype(int), 0, n); b = np.clip(np.ceil((c.max(0) + pad - s.lo) / s.step).astype(int), 0, n)
        if (b <= a).any(): return s
        x, y, z = [(s.lo[i] + s.step * np.arange(a[i], b[i], dtype=F4)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
        p = [np.broadcast_to(L[i, 0] * x + L[i, 1] * y + L[i, 2] * z + L[i, 3], tuple(b - a)).astype(F4) for i in range(3)]
        S = tuple(slice(a[i], b[i]) for i in range(3)); d = fn(*p).astype(F4)
        for V in (s.E, s.D) if not fine else (s.D,):
            D = V[S]
            if op == 'add': h = np.clip(.5 + .5 * (D - d) / k, 0, 1); w = d < D; V[S] = D * (1 - h) + d * h - k * h * (1 - h)
            elif op == 'cut': h = np.clip(.5 - .5 * (D + d) / k, 0, 1); w = -d > D; V[S] = D * (1 - h) - d * h + k * h * (1 - h)
            else: w = d < 0
        if mat: s.M[S] = np.where(w, MID[mat], s.M[S])
        return s
    def all(s, fn, mat, k=.004, op='add', fine=False): return s.ap(fn, s.lo, s.hi, mat, k, op, fine=fine)
    def ball(s, p, r, mat, k=.02, rot=(0, 0, 0), **o): r = np.array(r if np.ndim(r) else (r, r, r), float); return s.ap(lambda x, y, z: ell(x, y, z, r), -r, r, mat, k, M=At(*p) @ Ro(*rot), **o)
    def tube(s, P, r, mat, k=.02, n=6, **o):
        P = np.array(P, float); r = np.full(len(P), r, float) if np.ndim(r) == 0 else np.array(r, float); Q = curve(P, n); R = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); m = R.max()
        return s.ap(lambda x, y, z: polydist(x, y, z, Q, R), Q.min(0) - m, Q.max(0) + m, mat, k, **o)
    def box(s, p, h, mat, k=.004, rot=(0, 0, 0), rnd=.004, M=None, **o): h = np.array(h, float); return s.ap(lambda x, y, z: rbox(x, y, z, h, rnd), -h, h, mat, k, M=(M or I4) @ At(*p) @ Ro(*rot), **o)
    def disc(s, a, b, r, mat, k=.003, rnd=.003, r2=None, **o):       # a cylinder with flat ends
        a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); u = (b - a) / l; c = (a + b) / 2; r2 = r if r2 is None else r2; m = max(r, r2)
        def fn(x, y, z): h = (x - c[0]) * u[0] + (y - c[1]) * u[1] + (z - c[2]) * u[2]; q = np.sqrt(np.maximum((x - c[0]) ** 2 + (y - c[1]) ** 2 + (z - c[2]) ** 2 - h * h, 0)) - (r + (r2 - r) * np.clip(h / l + .5, 0, 1)); return both(q, np.abs(h) - l / 2, rnd)
        return s.ap(fn, np.minimum(a, b) - m, np.maximum(a, b) + m, mat, k, **o)
    def ring(s, p, R, r, mat, k=.003, rot=(0, 0, 0), sx=1, **o): e = np.array((R * sx + r, R + r, r)); return s.ap(lambda x, y, z: np.sqrt((np.hypot(x / sx, y) - R) ** 2 + z ** 2) - r, -e, e, mat, k, M=At(*p) @ Ro(*rot), **o)
    # what lies on another body: an outline in a frame's u and v, from `grow` to `grow + thick` above that body
    def plate(s, base, F, P, grow, thick, mat, rnd=.003, k=.0015, rc=0., op='add', near=.0, far=.30, fit=1.):
        P = np.array(P, float); m = np.array(F)
        def fn(u, v, w):
            q = outline(u, v, P) - rc; X, Y, Z = [m[i, 0] * u + m[i, 1] * v + m[i, 2] * w + m[i, 3] for i in range(3)]; b = base(X, Y, Z); t = np.abs(b - grow - thick / 2) - thick / 2; return np.maximum(both(t, q, rnd), near - w)
        return s.ap(fn, (P[:, 0].min() - rc, P[:, 1].min() - rc, near), (P[:, 0].max() + rc, P[:, 1].max() + rc, far), mat, k, op, F)
    def groove(s, base, F, L, w, grow, mat=None, k=.0008, far=.30):    # a line cut into it, down to `grow` above the body
        P = np.array(L, float); m = np.array(F)
        def fn(u, v, d): X, Y, Z = [m[i, 0] * u + m[i, 1] * v + m[i, 2] * d + m[i, 3] for i in range(3)]; return np.maximum(both(line2(u, v, P) - w / 2, grow - base(X, Y, Z), .0004), -d)
        return s.ap(fn, (P[:, 0].min() - w, P[:, 1].min() - w, 0), (P[:, 0].max() + w, P[:, 1].max() + w, far), mat, k, 'cut', F, True)
    def grad(s, g, e): return np.stack([sample(s.D, g + np.eye(3)[i] * e) - sample(s.D, g - np.eye(3)[i] * e) for i in range(3)], 1) / (2 * e)
    def nets(s, D=None):                       # surface nets
        D = s.D if D is None else D; I = D < 0; n = np.array(D.shape) - 1; cnt = np.zeros(n, np.int8)
        for q in range(8): a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1; cnt += I[a:n[0] + a, b:n[1] + b, c:n[2] + c]
        act = (cnt > 0) & (cnt < 8); ids = np.argwhere(act); num = np.full(n, -1, np.int32); num[act] = np.arange(len(ids)); acc = np.zeros((len(ids), 3)); m = np.zeros(len(ids))
        for ax in range(3):
            for q in range(4):
                o = np.zeros(3, int); u, v = [i for i in range(3) if i != ax]; o[u], o[v] = q & 1, q >> 1; e = o.copy(); e[ax] = 1; a, b = ids + o, ids + e; da, db = D[tuple(a.T)], D[tuple(b.T)]; x = (da < 0) != (db < 0)
                t = da[x] / (da[x] - db[x]); g = np.tile(o.astype(float), (len(t), 1)); g[:, ax] = t; acc[x] += g; m[x] += 1
        g = ids + acc / m[:, None]; faces = []
        for ax in range(3):
            u, w = (ax + 1) % 3, (ax + 2) % 3; A = np.moveaxis(I, ax, 0); e = np.argwhere(np.moveaxis(A[:-1] != A[1:], 0, ax)); e = e[(e[:, u] > 0) & (e[:, w] > 0) & (e[:, u] < n[u]) & (e[:, w] < n[w])]
            def off(du, dw): c = e.copy(); c[:, u] -= du; c[:, w] -= dw; return num[tuple(c.T)]
            f = np.stack([off(1, 1), off(0, 1), off(0, 0), off(1, 0)], 1); fl = ~I[tuple(e.T)]; f[fl] = f[fl][:, ::-1]; faces.append(f)
        return g, np.vstack(faces)
    def light(s):
        g, F = s.nets(s.E); G = np.stack([sample(s.E, g + np.eye(3)[i] * .6) - sample(s.E, g - np.eye(3)[i] * .6) for i in range(3)], 1) / 1.2; g = g - G * (sample(s.E, g) / np.maximum((G ** 2).sum(1), (.5 * s.step) ** 2))[:, None] * .7; v = g * s.step + s.lo; N = unit(G)
        return v, F[:, ::-1] if (np.cross(v[F[:, 1]] - v[F[:, 0]], v[F[:, 2]] - v[F[:, 0]]) * N[F[:, 0]]).sum() < 0 else F
    def solid(s):                              # points, four-cornered faces, normals, material of each face, how much each point sticks out
        g, F = s.nets()
        for _ in range(2): G = s.grad(g, .5); g = g - G * (sample(s.D, g) / s.step / np.maximum((G ** 2).sum(1), .3) * s.step)[:, None] / s.step * .8
        N = unit(s.grad(g, .7)); v = g * s.step + s.lo; c = g[F].mean(1) - unit(s.grad(g[F].mean(1), .7)) * .5; i = np.clip(np.rint(c).astype(int), 0, np.array(s.D.shape) - 1); m = s.M[tuple(i.T)]
        r = .0045 / s.step; t1 = unit(np.cross(N, np.where(np.abs(N[:, 1:2]) < .8, (0, 1, 0), (1, 0, 0)))); t2 = np.cross(N, t1); e = np.clip(sum(sample(s.D, g + d * r) for d in (t1, -t1, t2, -t2)) / (r * s.step) * 1.1 - .25, 0, 1); a = v[F[:, 1]] - v[F[:, 0]]; b = v[F[:, 2]] - v[F[:, 0]]
        if (np.cross(a, b) * N[F[:, 0]]).sum() < 0: F = F[:, ::-1]
        return v, F, N, m, e

# ---------------------------------------------------------------- hard things: (points, faces), a fine and a light version
def solid(v, f): return [((np.asarray(v, float), f), (np.asarray(v, float), f))]
def extr(P, x0, x1):                           # an outline of (z, y) pushed from x0 to x1
    n = len(P); a = sum(P[i][0] * P[(i + 1) % n][1] - P[(i + 1) % n][0] * P[i][1] for i in range(n)); P = P if a > 0 else P[::-1]
    return solid([(x0, y, z) for z, y in P] + [(x1, y, z) for z, y in P], [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)])
def slab(P, z0, z1):                           # an outline of (x, y), pushed from z0 to z1
    s = extr([(x, y) for x, y in P], z0, z1); return [tuple((q[0][:, [2, 1, 0]], [f[::-1] for f in q[1]]) for q in e) for e in s]
def top(P, y0, y1): s = extr([(z, x) for x, z in P], y0, y1); return [tuple((q[0][:, [1, 0, 2]], [f[::-1] for f in q[1]]) for q in e) for e in s]      # an outline of (x, z) seen from above
def put(s, M): m = np.array(M); fl = np.linalg.det(m[:3, :3]) < 0; return [tuple((q[0] @ m[:3, :3].T + m[:3, 3], [f[::-1] for f in q[1]] if fl else q[1]) for q in e) for e in s]
def box(c, h, rot=(0, 0, 0)): return put(extr([(-h[2], -h[1]), (h[2], -h[1]), (h[2], h[1]), (-h[2], h[1])], -h[0], h[0]), At(*c) @ Ro(*rot))
def hexa(c): return solid(c, [(0, 2, 6, 4), (1, 5, 7, 3), (0, 4, 5, 1), (2, 3, 7, 6), (0, 1, 3, 2), (4, 6, 7, 5)])       # corners numbered by bits x y z
def loft(rows): n = len(rows[0]); v = [p for r in rows for p in r]; m = len(rows); return solid(v, [tuple(range(n))[::-1], tuple(range((m - 1) * n, m * n))] + [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)])
def axes(axis): w = unit(axis); e = unit(np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0))); return e, np.cross(w, e), w
def turned(at, axis, prof, seg=48, ls=None):   # prof: (height along the axis, radius)
    e, f, w = axes(axis); at = np.array(at, float); m = len(prof); big = max(r for h, r in prof); ls = ls or (8 if big < .006 else 12 if big < .012 else 16 if big < .05 else 20 if big < .2 else 28); out = []
    for n in (seg, ls):
        a = np.arange(n) * 2 * math.pi / n + math.pi / n; v = np.concatenate([at + w * h + (np.cos(a)[:, None] * e + np.sin(a)[:, None] * f) * max(r, 1e-5) for h, r in prof])
        out.append((v, [tuple(range(n))[::-1], tuple(range((m - 1) * n, m * n))] + [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)]))
    return [tuple(out)]
def cyl(a, b, r, r2=None, seg=48, ls=None): a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); return turned(a, b - a, [(0, r), (l, r if r2 is None else r2)], seg, ls)
def zcyl(z0, z1, r, y=0, x=0, r2=None, **o): return cyl((x, y, z0), (x, y, z1), r, r2, **o)
def pipe(P, r, n=6, seg=14, ls=6, ln=2, flat=1.):    # a rod bent through points
    out = []
    for n_, seg_ in ((n, seg), (ln, ls)):
        Q = curve(P, n_) if len(P) > 2 else np.array(P, float); R = np.interp(np.linspace(0, 1, len(Q)), np.linspace(0, 1, len(P)), np.full(len(P), r) if np.ndim(r) == 0 else r); v = []; m = len(Q); up = None; a = np.arange(seg_) * 2 * math.pi / seg_
        for i in range(m):
            w = unit(Q[min(i + 1, m - 1)] - Q[max(i - 1, 0)]); up = axes(w)[0] if up is None else up; e = unit(up - w * (up @ w)); up = e; f = np.cross(w, e); v.append(Q[i] + (np.cos(a)[:, None] * e + np.sin(a)[:, None] * f * flat) * R[i])
        out.append((np.concatenate(v), [tuple(range(seg_))[::-1], tuple(range((m - 1) * seg_, m * seg_))] + [(i * seg_ + j, i * seg_ + (j + 1) % seg_, (i + 1) * seg_ + (j + 1) % seg_, (i + 1) * seg_ + j) for i in range(m - 1) for j in range(seg_)]))
    return [tuple(out)]
def rrect(z0, y0, z1, y1, r, n=4):             # an outline with round corners
    P = []
    for cz, cy, a in ((z1 - r, y1 - r, 0), (z0 + r, y1 - r, 90), (z0 + r, y0 + r, 180), (z1 - r, y0 + r, 270)): P += [(cz + r * math.cos(math.radians(a + 90 * i / n)), cy + r * math.sin(math.radians(a + 90 * i / n))) for i in range(n + 1)]
    return P
def smooth(P, n=4): Q = curve([(a, b, 0) for a, b in P] + [(P[0][0], P[0][1], 0)], n)[:-1]; return [(q[0], q[1]) for q in Q]
_fonts = {}
def letters(text, M, size, thick=.002, font='Hardpoint-Bold'):     # stencilled writing on the plane of M, its middle at the origin
    if font not in _fonts: _fonts[font] = bpy.data.fonts.load(os.path.join(ROOT, 'assets', font + '.ttf'))
    c = bpy.data.curves.new('t', 'FONT'); c.body = text; c.font = _fonts[font]; c.size = size; c.align_x, c.align_y = 'CENTER', 'CENTER'; c.extrude = thick; c.resolution_u = 3; o = bpy.data.objects.new('t', c); bpy.context.scene.collection.objects.link(o)
    me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); v = np.array([q.co[:] for q in me.vertices]); f = [tuple(p.vertices) for p in me.polygons]; bpy.data.objects.remove(o); return put(solid(v, f), M)

def joined(sols, k):                           # several into one
    v, f, n = [], [], 0
    for s in sols:
        for e in s: v.append(e[k][0]); f += [tuple(i + n for i in q) for q in e[k][1]]; n += len(e[k][0])
    return np.concatenate(v), f
def obj(v, f): me = bpy.data.meshes.new('m'); me.from_pydata(np.asarray(v).tolist(), [], [list(map(int, q)) for q in f]); me.validate(); me.update(); o = bpy.data.objects.new('o', me); bpy.context.scene.collection.objects.link(o); return o
def outward(o): b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(o.data); b.free(); return o      # every face looks out
def drop(o): d = o.data; bpy.data.objects.remove(o); (bpy.data.meshes.remove(d) if d and d.users == 0 and isinstance(d, bpy.types.Mesh) else 0)
def read(o, sharp=None):                       # triangles of an object as numbers: points, corners, corner normals, faces' slots
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = e.to_mesh(); me.calc_loop_triangles(); n = len(me.vertices); v = np.empty(n * 3, F4); me.vertices.foreach_get('co', v); t = len(me.loop_triangles); T = np.empty(t * 3, np.int32); me.loop_triangles.foreach_get('vertices', T); L = np.empty(t * 3, np.int32); me.loop_triangles.foreach_get('loops', L)
    N = np.empty(len(me.loops) * 3, F4); me.corner_normals.foreach_get('vector', N); m = np.empty(t, np.int32); me.loop_triangles.foreach_get('material_index', m); return v.reshape(-1, 3), T.reshape(-1, 3), N.reshape(-1, 3)[L].reshape(-1, 3, 3), m
def shaded(v, T, ang, m=None):                 # corner normals: smooth, but split where the edge is sharper than ang
    o = obj(v, T); me = o.data; me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(ang)); w = o.modifiers.new('w', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 60; r = read(o); drop(o); return r

class Part:
    """One piece: what is fine and what is light, and where it sits. mesh: which of the game's models it belongs to. place: copies of it. bone: number, or a function of points giving (bone, bone, weight of the first)."""
    def __init__(s, name, mesh, layer=0, bone=0, place=None, ext=.004, dens=1., keep=False, ang=45, split=()):
        s.split = split; s.name, s.mesh, s.layer, s.bone, s.place, s.ext, s.dens, s.keep, s.ang = name, mesh, layer, bone, place or [I4], ext, dens, keep, ang; s.H, s.L, s.G = [], [], []
    def add(s, sol, mat, bev=.0008, cuts=(), dig=(), seg=3, low=True, lowbev=None, M=None, mirror=False, warp=None, wear=1., ang=40):
        """cuts are only in the fine version, dig in both. low False: a detail that is only painted on."""
        if mirror: s.add(sol, mat, bev, cuts, dig, seg, low, lowbev, M, False, warp, wear, ang); R = MIRROR @ (M or I4); return s.add(sol, mat, bev, cuts, dig, seg, low, lowbev, R, False, (lambda p, w=warp: w(p * (-1, 1, 1)) * (-1, 1, 1)) if warp else None, wear, ang)
        if M is not None: sol = put(sol, M); cuts = [put(c, M) for c in cuts]; dig = [put(c, M) for c in dig]
        if mat == 'glow': v, f = joined([sol], 1); o = outward(obj(v, f)); r = read(o); drop(o); s.G.append((r[0][r[1]], r[2], np.array(wear if np.ndim(wear) else (1, 1, 1), float))); return s
        for k in (0, 1) if low else (0,):
            v, f = joined([sol], k); o = outward(obj(v, f)); kill = [o]; o.data.materials.append(None); o.data.materials.append(None); cs = list(cuts) * (k == 0) + list(dig)
            if cs: c = outward(obj(*joined(cs, k))); kill.append(c); b = o.modifiers.new('c', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = c; b.solver = 'EXACT'; b.use_self = len(cs) > 1; b.material_mode = 'INDEX'
            lb = lowbev if lowbev is not None else bev > .0016
            if bev and (k == 0 or lb): b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = seg if k == 0 else 1; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(30); b.material = 1; b.use_clamp_overlap = True
            bpy.context.view_layer.update(); V, T, _, m = read(o)
            for q in kill: drop(q)
            if warp: V = warp(V.astype(float))
            if not len(T): say('EMPTY', s.name, mat, 'fine' if k == 0 else 'light'); continue
            V2, T2, N2, _ = shaded(V, T, ang if k == 0 else s.ang)
            if k == 0: s.H.append((V2[T2], N2, np.full(len(T2), MID[mat]), np.repeat((m[:len(T2)] == 1).astype(F4)[:, None], 3, 1) * (wear if np.ndim(wear) == 0 else 1)))
            else: s.L.append((V2, T2))
        return s
    def sculpt(s, lump, tris, detail=None):    # a lump of clay: its light version keeps the shape with this many triangles
        t0 = time.time(); v, F, N, m, e = lump.solid(); return s.skin(v, F, N, m, e, tris, t0, lump.light())
    def skin(s, v, F, N, m, e, tris, t0=None, light=None):
        T = np.vstack([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]) if F.shape[1] == 4 else F; mm = np.concatenate([m, m]) if F.shape[1] == 4 else m; s.H.append((v[T].astype(F4), N[T].astype(F4), mm, e[T].astype(F4)))
        if light: v, F = light
        o = obj(v, F); b = bmesh.new(); b.from_mesh(o.data); bad = [q for q in b.edges if len(q.link_faces) > 2]; bmesh.ops.split_edges(b, edges=bad) if bad else 0      # where more than two faces meet nothing could be simplified
        seen = set()
        for q in b.faces:                      # crumbs are left to the texture
            if q.index in seen: continue
            isle, todo = [q], [q]; seen.add(q.index)
            while todo:
                for ed in todo.pop().edges:
                    for w in ed.link_faces:
                        if w.index not in seen: seen.add(w.index); isle.append(w); todo.append(w)
            if len(isle) < 40:
                for w in isle: w.tag = True
        gone = [q for q in b.faces if q.tag]; bmesh.ops.delete(b, geom=gone, context='FACES') if gone else 0; count = sum(len(q.verts) - 2 for q in b.faces); b.to_mesh(o.data); b.free()
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, tris / max(count, 1)); d.use_collapse_triangulate = True; bpy.context.view_layer.update(); V, T2, _, _ = read(o); drop(o); s.L.append((V, T2)); say('sculpted', s.name, len(T), '->', len(T2), f'{time.time() - (t0 or time.time()):.1f} s'); return s

# ---------------------------------------------------------------- from pieces to a model with a texture
def rays(n, seed=5): g = np.random.default_rng(seed); d = unit(g.normal(size=(n, 3))); return d
def tree(P): v = P.reshape(-1, 3); return BVHTree.FromPolygons(v.tolist(), np.arange(len(v)).reshape(-1, 3).tolist())
def raster(UV, S):                             # which triangle covers each spot of the texture, and where in it
    ID = np.full((S, S), -1, np.int32); B = np.zeros((S, S, 2), F4); U = UV * S - .5
    for i in range(len(U)):
        a, b, c = U[i]; lo = np.maximum(np.floor(U[i].min(0)).astype(int), 0); hi = np.minimum(np.ceil(U[i].max(0)).astype(int) + 1, S)
        if (hi <= lo).any(): continue
        d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(d) < 1e-9: continue
        x = np.arange(lo[0], hi[0])[None, :] - a[0]; y = np.arange(lo[1], hi[1])[:, None] - a[1]; u = (x * (c[1] - a[1]) - y * (c[0] - a[0])) / d; v = (y * (b[0] - a[0]) - x * (b[1] - a[1])) / d; e = .0; w = (u >= -e) & (v >= -e) & (u + v <= 1 + e)
        q = ID[lo[1]:hi[1], lo[0]:hi[0]]; r = B[lo[1]:hi[1], lo[0]:hi[0]]; q[w] = i; r[w] = np.stack([u[w], v[w]], 1)
    return ID, B

def charts(P, T, half, lim=.42):               # cut into pieces that lie nearly flat, as few as possible. Returns each triangle's piece and its place on that piece's plane
    n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(n, axis=1) / 2; n = unit(n); K = len(T); mid = P.mean(1); _, vid = np.unique(np.round(P.reshape(-1, 3), 6), axis=0, return_inverse=True); W = vid.reshape(-1, 3); ed = {}
    for i, t in enumerate(W.tolist()):
        for a, b in ((0, 1), (1, 2), (2, 0)): ed.setdefault((min(t[a], t[b]), max(t[a], t[b])), []).append(i)
    N = [[] for _ in range(K)]
    for q in ed.values():
        if len(q) == 2 and half[q[0]] == half[q[1]]: N[q[0]].append(q[1]); N[q[1]].append(q[0])
    def flood(seeds, dirs, lim):
        c = np.full(K, -1); h = [(0., i, k) for k, i in enumerate(seeds)]; heapq.heapify(h); D = n @ np.array(dirs).T; A = ar.tolist()
        while h:
            e, i, k = heapq.heappop(h)
            if c[i] >= 0: continue
            c[i] = k
            for j in N[i]:
                if c[j] < 0 and D[j, k] > lim: heapq.heappush(h, (e * .25 + (1 - D[j, k]) , j, k))
        return c
    seeds, dirs = [], []; c = np.full(K, -1)
    for turn in range(60):                     # new pieces where nothing reaches yet, the largest first
        left = np.flatnonzero(c < 0)
        if len(left):
            for i in left[np.argsort(-ar[left])][:max(1, len(left) // 60)]: seeds.append(int(i)); dirs.append(n[i])
            c = flood(seeds, dirs, lim)
        elif turn > 0: break
        ns, nd = [], []
        for k in range(len(seeds)):
            w = np.flatnonzero(c == k)
            if not len(w): continue
            d = unit((n[w] * ar[w][:, None]).sum(0) + 1e-12); nd.append(d); g = (mid[w] * ar[w][:, None]).sum(0) / max(ar[w].sum(), 1e-12); near = np.linalg.norm(mid[w] - g, axis=1); ns.append(int(w[np.argmin(near / (near.max() + 1e-9) + 2 * (1 - n[w] @ d))]))
        seeds, dirs = ns, nd; c = flood(seeds, dirs, lim)
    left = np.flatnonzero(c < 0); c[left] = np.arange(len(left)) + len(seeds); F = np.zeros((K, 3, 2)); more = c.max() + 1; todo = list(np.unique(c))
    while todo:
        k = todo.pop(); w = np.flatnonzero(c == k); d = unit((n[w] * ar[w][:, None]).sum(0) + 1e-12); e, f, _ = axes(d); q = P[w]; F[w, :, 0], F[w, :, 1] = q @ e, q @ f
        if len(w) < 3: continue
        A, B, C = F[w, 0], F[w, 1], F[w, 2]; m = F[w].mean(1)[:, None]; cr = lambda a, b: (b[None, :, 0] - a[None, :, 0]) * (m[..., 1] - a[None, :, 1]) - (b[None, :, 1] - a[None, :, 1]) * (m[..., 0] - a[None, :, 0]); s1, s2, s3 = cr(A, B), cr(B, C), cr(C, A); inn = ((s1 > 0) & (s2 > 0) & (s3 > 0)) | ((s1 < 0) & (s2 < 0) & (s3 < 0)); np.fill_diagonal(inn, False); z = mid[w] @ d; low = (inn & (z[None] > z[:, None])).any(1)
        if low.any(): c[w[low]] = more; todo.append(more); more += 1      # one lies above the other: the lower one gets its own piece
    return np.unique(c, return_inverse=True)[1], F

class Asset:
    def __init__(s, name, layers=1, S=1024, ao=.10, dust=None, cull=.0): s.name, s.layers, s.S, s.ao, s.dust, s.cull, s.parts, s.t0, s.sit = name, layers, S // (2 if FAST else 1), ao, dust, cull, [], time.time(), {}
    def part(s, name, mesh, **o): p = Part(name, mesh, **o); s.parts.append(p); return p
    def finish(s, look=None):
        t0 = time.time(); parts = s.parts; every = []
        for p in parts: p.HP, p.HN, p.HM, p.HE = [np.concatenate([h[i] for h in p.H]) if p.H else np.zeros((0, 3, 3)) for i in range(4)]
        def placed(P, M): m = np.array(M); return P @ m[:3, :3].T.astype(F4) + m[:3, 3].astype(F4)
        names = list(dict.fromkeys(p.mesh for p in parts)); SIT = {k: s.sit.get(k, At(i * 40 * s.ao, 0, 0)) for i, k in enumerate(names)}      # different models don't shade each other, unless they are told where they sit
        for p in parts: p.own, p.place = p.place, [SIT[p.mesh] @ M for M in p.place]
        for p in parts:
            for M in p.place:
                every.append(placed(p.HP, M)) if len(p.HP) else 0
        whole = tree(np.concatenate(every)); say(s.name, sum(map(len, every)), 'fine triangles')
        # light ones: joined, hidden ones left out, unwrapped
        R = rays(48); VV, TT, PI = [], [], []; base = 0
        for i, p in enumerate(parts):
            if not p.L: continue
            v = np.concatenate([l[0] for l in p.L]); k = np.cumsum([0] + [len(l[0]) for l in p.L]); T = np.concatenate([l[1] + k[j] for j, l in enumerate(p.L)])
            for ax, at in p.split: v, T = parted(v, T, ax, at)
            m0 = p.place[0]; n = np.cross(v[T[:, 1]] - v[T[:, 0]], v[T[:, 2]] - v[T[:, 0]]); T = T[np.linalg.norm(n, axis=1) > 2e-9 * (s.ao / .045) ** 2]; T = T[np.sort(np.unique(np.sort(T, 1), axis=0, return_index=True)[1])]
            if not p.keep:
                P = placed(v[T].astype(F4), m0); size = np.linalg.norm(P - np.roll(P, 1, 1), axis=2).max(1); n =unit(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])) * (-1 if np.linalg.det(np.array(m0)[:3, :3]) < 0 else 1); ok = np.zeros(len(T), bool)
                for q in range(len(T)):
                    m_ = int(np.clip(math.ceil(size[q] / (s.ao * .22)), 2, 14)); W3 = [(1 / 3, 1 / 3, 1 / 3)] + [((a + .33) / m_, (b + .33) / m_, 1 - (a + b + .66) / m_) for a in range(m_) for b in range(m_ - a)]      # a long one may only peep out somewhere
                    for w3 in W3:
                        o = Vector(np.array(w3) @ P[q] + n[q] * p.ext * 1.2)
                        for d in R:
                            if d @ n[q] < .08: continue
                            if whole.ray_cast(o, Vector(d), s.ao * 6)[0] is None: ok[q] = True; break
                        if ok[q]: break
                if (~ok).sum(): say(p.name, int((~ok).sum()), 'of', len(ok), 'light triangles are never seen'); T = T[ok]
            VV.append(v); TT.append(T + base); PI.append(np.full(len(T), i)); base += len(v)
        V, T, PI = np.concatenate(VV), np.concatenate(TT), np.concatenate(PI); layer = np.array([p.layer for p in parts])[PI]; dens = np.array([p.dens for p in parts])[PI]; UV = np.zeros((len(T), 3, 2)); mid = V[T].mean(1); half = np.zeros(len(T), int)
        for i, p in enumerate(parts):          # long pieces are unwrapped in several strips
            for ax, at in p.split: half[(PI == i) & (mid[:, ax] > at)] += 1
        chart = np.zeros(len(T), int); flat = np.zeros((len(T), 3, 2)); nc = 0
        for i in np.unique(PI):
            w = np.flatnonzero(PI == i); c, f = charts(V[T[w]].astype(float), T[w], half[w]); chart[w] = c + nc; flat[w] = f; nc += c.max() + 1
        for L in range(s.layers):              # every sheet is packed by itself
            sel = np.flatnonzero(layer == L); key, inv = np.unique(np.stack([np.repeat(chart[sel], 3), T[sel].ravel()], 1), axis=0, return_inverse=True); o = obj(V[key[:, 1]], inv.reshape(-1, 3)); me = o.data; n = len(sel); me.uv_layers.new(name='u'); view = bpy.context.view_layer; view.objects.active = o; o.select_set(True)
            if len(me.polygons) != n: raise Exception(f'{s.name}: faces lost, {n} {len(me.polygons)}')
            me.uv_layers[0].uv.foreach_set('vector', (flat[sel] * dens[sel][:, None, None]).astype(F4).ravel()); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_mode(type='FACE'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method='FRACTION', margin=3.0 / s.S, shape_method='CONCAVE')
            bpy.ops.object.mode_set(mode='OBJECT'); uv = np.empty(n * 6, F4); me.uv_layers[0].uv.foreach_get('vector', uv); UV[sel] = uv.reshape(-1, 3, 2); drop(o); say(s.name, 'layer', L, len(np.unique(chart[sel])), 'pieces')
        N = np.zeros((len(T), 3, 3), F4)
        for i, p in enumerate(parts):
            w = np.flatnonzero(PI == i)
            if len(w): N[w] = shaded(*compact(V, T[w]), p.ang)[2]
        N = np.round(N * 127) / 127; P = V[T].astype(F4); area = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1).sum() / 2; s.tex = []; S2 = s.S * 2
        say(s.name, len(T), 'light triangles', f'{area:.2f} m2, {time.time() - t0:.0f} s')
        trees = {}
        for L in range(s.layers):
            sel = np.flatnonzero(layer == L); ID, B = raster(UV[sel], S2); yx = np.argwhere(ID >= 0); t = sel[ID[ID >= 0]]; b = B[ID >= 0]; w = np.concatenate([1 - b.sum(1, keepdims=True), b], 1)[..., None]; p0 = (P[t] * w).sum(1); n0 = unit((N[t] * w).sum(1)).astype(F4); K = len(t)
            say(s.name, 'layer', L, f'{K / S2 / S2 * 100:.0f} % used,', f'{math.sqrt(area / max(K, 1) * 4) * 1000:.2f} mm a spot')
            hp, hn, hm, he = p0.copy(), n0.copy(), np.zeros(K, np.int32), np.zeros(K, F4); miss = 0; pt = PI[t]
            for i in np.unique(pt):
                p = parts[i]; q = np.flatnonzero(pt == i)
                if i not in trees: trees[i] = tree(p.HP)
                tr = trees[i]; cast = tr.ray_cast; near = tr.find_nearest; ext = p.ext; org = p0[q] + n0[q] * ext; dn = -n0[q]; hit = np.full(len(q), -1, np.int64); loc = np.zeros((len(q), 3), F4); OL, DL = org.tolist(), dn.tolist()
                for j in range(len(q)):
                    h = cast(OL[j], DL[j], ext * 2.6)
                    if h[2] is None: h = near(OL[j], ext * 5); miss += 1
                    if h[2] is not None: hit[j] = h[2]; loc[j] = h[0]
                ok = hit >= 0; f = hit[ok]; A = p.HP[f]; e1, e2, r = A[:, 1] - A[:, 0], A[:, 2] - A[:, 0], loc[ok] - A[:, 0]; d11, d12, d22, r1, r2 = [(x * y).sum(1).astype(float) for x, y in ((e1, e1), (e1, e2), (e2, e2), (r, e1), (r, e2))]; det = np.maximum(d11 * d22 - d12 * d12, 1e-24); u = np.clip((d22 * r1 - d12 * r2) / det, 0, 1); v = np.clip((d11 * r2 - d12 * r1) / det, 0, 1); w = np.stack([np.clip(1 - u - v, 0, 1), u, v], 1)
                g = q[ok]; hp[g] = loc[ok]; nn = unit((p.HN[f] * w[..., None]).sum(1)); back = (nn * n0[g]).sum(1) < -.15; nn[back] = n0[g][back]; hn[g] = nn; hm[g] = p.HM[f]; he[g] = (p.HE[f] * w).sum(1)
            # how much light gets there: every second spot looks around
            m0 = [np.array(p.place[0]) for p in parts]; half = np.flatnonzero((yx[:, 0] % 2 == 0) & (yx[:, 1] % 2 == 0)); RR = rays(20 if FAST else 30, 9); ao = np.ones(len(half), F4); cast = whole.ray_cast; RL = [Vector(r) for r in RR]; NL = [Vector(-r) for r in RR]
            mm = np.stack(m0)[pt[half]]; wp = np.einsum('nij,nj->ni', mm[:, :3, :3], hp[half]) + mm[:, :3, 3]; wn = unit(np.einsum('nij,nj->ni', mm[:, :3, :3], hn[half])); dots = wn @ RR.T; org = (wp + wn * s.ao * .010).tolist(); D = s.ao
            for j in range(len(half)):
                o_ = Vector(org[j]); q_ = 0.; tot = 0.; dj = dots[j]
                for k in range(len(RL)):
                    c = dj[k]; d = RL[k]
                    if c < 0: c = -c; d = NL[k]
                    tot += c; h = cast(o_, d, D)[3]
                    if h is not None: q_ += c * (1 - h / D) ** .6
                ao[j] = 1 - q_ / tot
            H = S2 // 2; img = np.full((H, H), np.nan, F4); img[yx[half, 0] // 2, yx[half, 1] // 2] = ao; img = grow(img, 6); img = blur(np.nan_to_num(img, nan=1.)); aa = img[np.minimum(yx[:, 0] // 2, H - 1), np.minimum(yx[:, 1] // 2, H - 1)]
            col, nrm, rough, metal, own = paint(hp, hn, hm, he, aa, s, wp=np.einsum('nij,nj->ni', np.stack(m0)[pt][:, :3, :3], hp) + np.stack(m0)[pt][:, :3, 3])
            # the normal, as the game will put it together again: from the triangle's own directions in the texture
            e1, e2 = P[t][:, 1] - P[t][:, 0], P[t][:, 2] - P[t][:, 0]; f1, f2 = UV[t][:, 1] - UV[t][:, 0], UV[t][:, 2] - UV[t][:, 0]; ta, tb = np.cross(e2, n0), np.cross(n0, e1); sg = np.sign((np.cross(e1, e2) * n0).sum(1, keepdims=True)); TU = (ta * f1[:, :1] + tb * f2[:, :1]) * sg; TV = (ta * f1[:, 1:] + tb * f2[:, 1:]) * sg
            k = 1 / np.sqrt(np.maximum(np.maximum((TU ** 2).sum(1), (TV ** 2).sum(1)), 1e-30))[:, None]; A = np.stack([TU * k, TV * k, n0], 2).astype(float); A[np.abs(np.linalg.det(A)) < 1e-3] = np.eye(3); c = np.linalg.solve(A, nrm.astype(float)[..., None])[..., 0]; c[:, 2] = np.maximum(c[:, 2], .12); c = unit(c)
            full = np.concatenate([col, own[:, None], c[:, :2] * .5 + .5, rough[:, None], metal[:, None]], 1).astype(F4); im = np.zeros((S2, S2, 8), F4); cov = np.zeros((S2, S2, 1), F4); im[yx[:, 0], yx[:, 1]] = full; cov[yx[:, 0], yx[:, 1]] = 1
            r = lambda x: x.reshape(s.S, 2, s.S, 2, -1).sum((1, 3)); a, c_ = r(im), r(cov); a = np.where(c_ > 0, a / np.maximum(c_, 1), np.nan); a = np.stack([grow(a[..., i], 24) for i in range(8)], -1); fill = np.nanmean(a.reshape(-1, 8), 0); a = np.where(np.isnan(a), fill, a); s.tex.append(np.clip(a, 0, 1)); say(s.name, 'layer', L, 'baked,', miss, 'spots saw nothing', f'{time.time() - t0:.0f} s')
        # out: every model with its copies in place, in three finenesses
        s.meshes = {}
        for mesh in dict.fromkeys(p.mesh for p in parts):
            lods = []
            for lod, keep in enumerate((1, .34, .11)):
                C = []
                for i, p in enumerate(parts):
                    if p.mesh != mesh: continue
                    w = np.flatnonzero(PI == i)
                    if len(w):
                        q, n, u = (P[w], N[w], UV[w]) if lod == 0 else fewer(V, T[w], UV[w], max(keep, min(1, 12 / len(w))), p.ang)
                        for M in p.own:
                            m = np.array(M); r_ = m[:3, :3]; x = placed(q, M); y = unit(n @ np.linalg.inv(r_)); flat = x.reshape(-1, 3)
                            if np.linalg.det(r_) < 0: x, y, u_ = x[:, ::-1], y[:, ::-1], u[:, ::-1]; flat = x.reshape(-1, 3)
                            else: u_ = u
                            b = p.bone(flat) if callable(p.bone) else (np.full(len(flat), p.bone), np.full(len(flat), p.bone), np.ones(len(flat))); C.append(corners(flat, y.reshape(-1, 3), 100, np.stack([b[0], b[1], np.rint(b[2] * 255), np.full(len(flat), p.layer)], 1), u_.reshape(-1, 2)))
                    for g, gn, gc in p.G:
                        for M in p.own:
                            m = np.array(M); r_ = m[:3, :3]; x = placed(g, M).reshape(-1, 3); b = p.bone if not callable(p.bone) else 1; C.append(corners(x, unit(gn @ np.linalg.inv(r_)).reshape(-1, 3), 127, np.tile([*np.rint(gc * 255), 255 if np.ndim(gc) else 0], (len(x), 1)), np.full((len(x), 2), b / 255.)))
                lods.append(np.concatenate(C))
            s.meshes[mesh] = lods; say('MODEL', mesh, ' / '.join(str(len(l) // 3) for l in lods), 'triangles')
        np.savez(os.path.join(OUT, s.name + '.npz'), tex=(np.stack(s.tex) * 255 + .5).astype(np.uint8), names=np.array(list(s.meshes)), **{f'{m}_{i}': l for m, ls in s.meshes.items() for i, l in enumerate(ls)})
        if look: preview(s, look)
        say(s.name, 'DONE in', f'{time.time() - s.t0:.0f} s'); return s

VTX = np.dtype([('p', '<f4', 3), ('n', 'i1', 3), ('m', 'i1'), ('c', 'u1', 4), ('u', '<u2', 2)])
def corners(p, n, m, c, u): a = np.zeros(len(p), VTX); a['p'] = p; a['n'] = np.clip(np.rint(n * 127), -127, 127); a['m'] = m; a['c'] = np.clip(c, 0, 255); a['u'] = np.clip(np.rint(np.asarray(u) * 65535), 0, 65535); return a
def parted(V, T, ax, at):                      # cut across, so that no triangle lies on both sides
    b = bmesh.new(); vs = [b.verts.new(q) for q in V.tolist()]
    for t in T.tolist():
        try: b.faces.new([vs[i] for i in t])
        except ValueError: pass
    co, no = [0, 0, 0], [0, 0, 0]; co[ax], no[ax] = at, 1; bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], dist=1e-5, plane_co=co, plane_no=no); bmesh.ops.triangulate(b, faces=b.faces[:]); b.verts.index_update(); r = np.array([v.co[:] for v in b.verts], F4), np.array([[v.index for v in f.verts] for f in b.faces]); b.free(); return r
def compact(V, T): u, i = np.unique(T, return_inverse=True); return V[u], i.reshape(-1, 3)
def fewer(V, T, UV, k, ang):                   # the same with fewer triangles, its place in the texture kept
    v, t = compact(V, T); o = obj(v, t); me = o.data; l = me.uv_layers.new(name='u'); l.uv.foreach_set('vector', UV.astype(F4).ravel()); d = o.modifiers.new('d', 'DECIMATE'); d.ratio = k; d.use_collapse_triangulate = True; bpy.context.view_layer.update()
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); m = e.to_mesh(); m.calc_loop_triangles(); n = len(m.loop_triangles); L = np.empty(n * 3, np.int32); m.loop_triangles.foreach_get('loops', L); Tn = np.empty(n * 3, np.int32); m.loop_triangles.foreach_get('vertices', Tn); vn = np.empty(len(m.vertices) * 3, F4); m.vertices.foreach_get('co', vn); uv = np.empty(len(m.loops) * 2, F4); m.uv_layers[0].uv.foreach_get('vector', uv); drop(o); vn = vn.reshape(-1, 3); Tn = Tn.reshape(-1, 3); uv = uv.reshape(-1, 2)[L].reshape(-1, 3, 2)
    ok = np.linalg.norm(np.cross(vn[Tn[:, 1]] - vn[Tn[:, 0]], vn[Tn[:, 2]] - vn[Tn[:, 0]]), axis=1) > 1e-10; Tn, uv = Tn[ok], uv[ok]; _, one = np.unique(np.sort(Tn, 1), axis=0, return_index=True); Tn, uv = Tn[np.sort(one)], uv[np.sort(one)]; r = shaded(vn, Tn, ang)
    return (r[0][r[1]], r[2], uv) if len(r[1]) == len(uv) else (V[T].astype(F4), shaded(v, t, ang)[2], UV)
def grow(a, n):                                # fills what is empty from its neighbours
    a = a.copy()
    for _ in range(n):
        e = np.isnan(a)
        if not e.any(): break
        t = np.zeros_like(a); c = np.zeros_like(a)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, -1), (1, -1), (-1, 1)): r = np.roll(a, (dy, dx), (0, 1)); ok = ~np.isnan(r); t[ok] += r[ok]; c[ok] += 1
        w = e & (c > 0); a[w] = t[w] / c[w]
    return a
def blur(a):
    for ax in (0, 1): a = (np.roll(a, 1, ax) + 2 * a + np.roll(a, -1, ax)) / 4
    return a

CAMO = {}                                      # name -> function of points giving a color (linear) for cloth
def paint(p, n, m, e, ao, s, wp):              # colors from places, directions, materials, edges and shade
    K = len(p); col = np.zeros((K, 3), F4); rough = np.zeros(K, F4); metal = np.zeros(K, F4); own = np.zeros(K, F4); n = n.copy(); scale = s.ao / .10
    for i in np.unique(m):
        q = np.flatnonzero(m == i); M = MAT[i]; x = p[q].astype(float); a = ao[q]; edge = e[q]; c = np.tile(M['col'], (len(q), 1)); r = np.full(len(q), M['rough']); mt = np.full(len(q), M['metal']); o = np.full(len(q), float(M['own'])); f = 1 / max(scale, .35)
        n1, n2, n3 = noise(x, 6 * f, 0), noise(x, 26 * f, 1), noise(x, 2 * f, 2)
        if M['camo'] == 'two': c = c * np.where(noise(x + .1 * np.stack([noise(x, .9, k) for k in range(3)], 1), .55, 1) > .35, .74, 1.)[:, None]
        elif M['camo']: c = CAMO[M['camo']](x)
        c = c * (1 + M['vary'] * (n1 + .7 * n2 + .8 * n3))[:, None]; r = r * (1 + .08 * n1 + .06 * n2); g = np.zeros((len(q), 3))
        def slope(h, d): z = h(x); return np.stack([(h(x + np.eye(3)[k] * d) - z) / d for k in range(3)], 1)
        if M['bump']: g += slope(lambda y: noise(y, M['bscale'] / 8, 1) * M['bump'], .15 / M['bscale'])
        if M['height']: H = M['height']; z = H(x); g += slope(H, .0004); c = c * (.80 + .35 * np.clip((z - z.min()) / max(np.ptp(z), 1e-9), 0, 1))[:, None]
        if M['wear']:                         # paint gone from edges, a few scratches and chips elsewhere
            w = edge * M['wear'] * .85 + .16 * n2 + .20 * n1 + .10 * n3; w = step(.66, .84, w); chip = step(2.35, 2.55, noise(x, 21 * f, 2) + .5 * n2) * (M['wear'] > .7) * .7; w = np.clip(np.maximum(w, chip), 0, 1) * min(1, M['wear'] * 1.6); halo = np.clip(edge * M['wear'] * .5, 0, 1) * (1 - w)
            c = mix(c, np.minimum(c * 1.35 + .012, 1), halo[:, None]); c = mix(c, M['under'] * (1 + .15 * n2)[:, None], w[:, None]); o = o * (1 - w); mt = mix(mt, .85, w); r = mix(r, .36, w)
        k = M['grime']; occ = np.clip(1 - a, 0, 1); G = np.clip(occ * 1.25 + .16 * n1 + .10 * n3 - .22, 0, 1) * k; dirt = np.array((.085, .066, .046)); lum = c.mean(1, keepdims=True); c = mix(c, dirt * .55 + c * .35, (G * .55)[:, None]); o = o * (1 - G * .35); r = mix(r, .92, G * .6); mt = mt * (1 - G * .5)
        if s.dust: d = np.clip(step(s.dust[1], s.dust[0], wp[q][:, 1] + .05 * scale * n1) * (.80 + .10 * n2), 0, 1) * k * .50; c = mix(c, np.array((.20, .155, .105)) * (1 + .12 * n2)[:, None], d[:, None]); o = o * (1 - d); r = mix(r, .95, d); mt = mt * (1 - d)
        up = np.clip(n[q][:, 1], 0, 1) ** 3 * np.clip(.35 + .4 * n1, 0, 1) * k * .10; c = mix(c, np.array((.24, .20, .15)), up[:, None])
        c = c * (mix(1, np.clip(a, 0, 1) ** 1.15, .88))[:, None]; g -= n[q] * (g * n[q]).sum(1, keepdims=True); n[q] = unit(n[q] - g); col[q] = np.clip(c, 0, 1); rough[q] = np.clip(r, .03 if M['rough'] < .1 else .2, 1); metal[q] = np.clip(mt, 0, 1); own[q] = np.clip(o, 0, 1)
    return srgb(col), n, rough, metal, own

# ---------------------------------------------------------------- a look at it before it goes into the game: obj/look_<name>.png
def gpu():
    p = bpy.context.preferences.addons['cycles'].preferences
    try: p.compute_device_type = 'OPTIX'; p.get_devices(); [setattr(d, 'use', d.type == 'OPTIX') for d in p.devices]; bpy.context.scene.cycles.device = 'GPU'
    except Exception as e: say('no gpu', e)
def image(name, a, linear=False): im = bpy.data.images.new(name, a.shape[1], a.shape[0], float_buffer=False, is_data=linear); q = np.ones((*a.shape[:2], 4), F4); q[..., :a.shape[2]] = a; im.pixels.foreach_set(q.ravel()); im.update(); return im
def preview(s, views, tint=(.30, .19, .08), W=760, H=760, only=None, name=None, offs={}):      # views: (direction the camera looks from, what it looks at, how big)
    if 'look' not in sys.argv and not FAST: return
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; gpu(); sc.cycles.samples = 40; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = W, H; sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; kill = []
    ms = []
    for L, t in enumerate(s.tex):
        c = lin(t[..., :3]) * (1 + (np.array(tint) * 1.0 - 1) * t[..., 3:4]); m = bpy.data.materials.new('b'); m.use_nodes = True; nt = m.node_tree; b = next(q for q in nt.nodes if q.type == 'BSDF_PRINCIPLED');
        def tex(a, linear): q = nt.nodes.new('ShaderNodeTexImage'); q.image = image('i', a, linear); return q
        nt.links.new(tex(srgb(c), False).outputs[0], b.inputs['Base Color']); nt.links.new(tex(np.repeat(t[..., 6:7], 3, 2), True).outputs[0], b.inputs['Roughness']); nt.links.new(tex(np.repeat(t[..., 7:8], 3, 2), True).outputs[0], b.inputs['Metallic']); nz = np.sqrt(np.clip(1 - ((t[..., 4:6] * 2 - 1) ** 2).sum(-1, keepdims=True), 0, 1)) * .5 + .5; nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(tex(np.concatenate([t[..., 4:6], nz], 2), True).outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], b.inputs['Normal']); ms.append(m)
    g = bpy.data.materials.new('g'); g.use_nodes = True; b = next(q for q in g.node_tree.nodes if q.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (.03, .03, .033, 1) if 'gun' in s.meshes else (1, .8, .5, 1); b.inputs['Emission Color'].default_value = (1, .7, .3, 1); b.inputs['Emission Strength'].default_value = 0 if 'gun' in s.meshes else 3
    for mesh, l in s.meshes.items():
        if only and mesh not in only: continue
        a = l[0]; o = obj(a['p'] + np.array(offs.get(mesh, (0, 0, 0))), np.arange(len(a)).reshape(-1, 3)); me = o.data; kill.append(o);
        if len(me.polygons) * 3 != len(a): say('look: faces lost', mesh); continue
        for m in ms + [g]: me.materials.append(m)
        me.polygons.foreach_set('material_index', np.where(a['m'][::3] == 127, len(ms), np.minimum(a['c'][::3, 3], len(ms) - 1)).astype(np.int32)); u = me.uv_layers.new(name='u'); u.uv.foreach_set('vector', (a['u'] / 65535).astype(F4).ravel()); me.shade_smooth(); me.normals_split_custom_set((a['n'] / 127.).tolist())
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.62, .70, .80, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .65
    for d, e, c in (((.55, .75, .60), 3.6, (1, .93, .82)), ((-.8, .3, -.5), 1.2, (.7, .8, 1))): l = bpy.data.lights.new('s', 'SUN'); l.energy = e; l.color = c; l.angle = .05; o = bpy.data.objects.new('s', l); sc.collection.objects.link(o); o.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler(); kill.append(o)
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam; cd.clip_start = .001; cd.clip_end = 200; pics = []; kill.append(cam)
    for d, at, size in views:
        z = unit(d); x = unit(np.cross((0, 1, 0) if abs(z[1]) < .95 else (0, 0, 1), z)); y = np.cross(z, x); cd.angle = math.radians(26); q = np.array(at) + z * size / 2 / math.tan(math.radians(13)); m = np.eye(4); m[:3, 0], m[:3, 1], m[:3, 2], m[:3, 3] = x, y, z, q; cam.matrix_world = Matrix(m.tolist()); f = os.path.join(ROOT, 'obj', f'tmp_{s.name}.png'); sc.render.filepath = f; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(f); pics.append(np.array(im.pixels[:], F4).reshape(H, W, 4)); bpy.data.images.remove(im)
    n = min(len(pics), 3)
    while len(pics) % n: pics.append(np.zeros_like(pics[0]))
    big = np.concatenate([np.concatenate(pics[i:i + n], 1) for i in range(0, len(pics), n)][::-1], 0); im = bpy.data.images.new('s', big.shape[1], big.shape[0]); im.pixels.foreach_set(big.ravel()); im.filepath_raw = os.path.join(ROOT, 'obj', f'look_{name or s.name}.png'); im.file_format = 'PNG'; im.save(); say('LOOK', name or s.name)
    for o in kill:
        try: bpy.data.objects.remove(o)
        except Exception: pass
