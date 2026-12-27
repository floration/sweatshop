# The clay workshop. Everything in AREA 69 that is alive is sculpted here as one lump (a distance field on a grid) that balls,
# tubes and plates are pressed onto and dug out of, then washed and dry brushed like a painted puppet, and rendered with Cycles.
# Grew out of ../chest-nut/tools/mobs.py. x right, y up, z toward the viewer.
import bpy, sys, os, math, random, time
import numpy as np
from mathutils import Vector, Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ = os.path.join(ROOT, 'obj'); RAW = os.path.join(OBJ, 'raw'); os.makedirs(RAW, exist_ok=True)
WANT = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
DRAFT = 'draft' in WANT

def go_easy():                         # somebody is using this computer: at most 10 threads, lowest priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
    return few
THREADS = go_easy()

def At(x, y, z): return Matrix.Translation((x, y, z))
def Rot(d, a): return Matrix.Rotation(math.radians(d), 4, a)
def ZE(rx=0, ry=0, rz=0): return Rot(ry, 'Y') @ Rot(rx, 'X') @ Rot(rz, 'Z')
def lin(h): return [(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4) for c in (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))]

class W: pass
W = W(); W.step = .024 if DRAFT else .0145; W.lo = np.array([-1.5, -.2, -1.05]); W.hi = np.array([1.5, 3.02, 1.25]); W.D = W.C = None; W.M = Matrix.Identity(4); W.boil = 0.0; W.seam = .3; W.E = W.F = None; W.pick = W.eye = False; W.tag = None; W.hands = []; W.teeth = []      # tag and hands: what check.py looks at

_a = np.random.default_rng(5); _f = np.fft.fftfreq(64) * 64; _q = np.sqrt(_f[:, None, None] ** 2 + _f[None, :, None] ** 2 + _f[None, None] ** 2); ZN = []
for _i in range(3): _s = np.real(np.fft.ifftn(np.fft.fftn(_a.standard_normal((64, 64, 64))) * np.where(_q < 2, 0, 1 / np.maximum(_q, 1) ** 1.6))); ZN.append((_s / _s.std()).astype(np.float32))

def sample(V, p):                      # trilinear, p in grid steps
    p = np.clip(p, 0, np.array(V.shape[:3]) - 1.001); i = p.astype(int); f = (p - i).astype(np.float32); out = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                w = (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2]); g = V[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c]; out = out + (g * w if g.ndim == 1 else g * w[:, None])
    return out
def noise(p, s=1, k=0, one=(1, 1, 1)):  # about -2 to 2, one lump is about 1 / s long
    q = np.mod(p * np.array(one) * s * 8 + 3.7 + W.boil, 64); i = q.astype(int); f = (q - i).astype(np.float32); V = ZN[k]; out = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): out = out + V[(i[:, 0] + a) % 64, (i[:, 1] + b) % 64, (i[:, 2] + c) % 64] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
    return out

# op: add, cut (dig out), paint (color only). k = softness of the seam. wet 0..1 shines, 1..3 glows. skin 0..1 = how much of the being's own skin it gets
def Zap(fn, lo, hi, col, k=.06, op='add', wet=0, skin=1, M=None):
    m = np.array(W.M @ M if M is not None else W.M); s = abs(np.linalg.det(m[:3, :3])) ** (1 / 3); L = np.linalg.inv(m)
    c = np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)], float) @ m[:3, :3].T + m[:3, 3]
    pad = k + .1; n = np.array(W.D.shape); a = np.clip(np.floor((c.min(0) - pad - W.lo) / W.step).astype(int), 0, n); b = np.clip(np.ceil((c.max(0) + pad - W.lo) / W.step).astype(int), 0, n)
    if (b <= a).any(): return
    x, y, z = [(W.lo[i] + W.step * np.arange(a[i], b[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
    p = [L[i, 0] * x + L[i, 1] * y + L[i, 2] * z + L[i, 3] for i in range(3)]; p = [q.astype(np.float32) for q in np.broadcast_arrays(*p)]
    d = (fn(*p) * s).astype(np.float32); S = tuple(slice(a[i], b[i]) for i in range(3)); D = W.D[S]; ck = max(k * W.seam, W.step * (.9 if W.seam > .2 else .5))
    if op == 'add' and col and W.E is not None and W.pick is not None:        # where a piece meets clay of another color, or a finger the next finger: a line drawn with a toothpick, and less melting
        f = D - d; band = (np.abs(D) < .07) & (np.abs(d) < .07)
        if band.any():
            id_ = W.tag[2] if W.tag and W.tag[1] in ('finger', 'thumb') else 0; old = W.F[S]; dif = np.abs(W.C[S][..., :3] - np.array(lin(col), np.float32)).sum(-1) > .05; dif = dif | ((old != id_) & (old > 0) & (id_ > 0)) | W.pick
            soft = min(1, max(.25, (.12 - k) / .08)); size = float(min(np.array(hi, float) - np.array(lo, float)) * s) * .5; g = np.sqrt(sum(v ** 2 for v in np.gradient(f, W.step))) if min(f.shape) > 1 else 1.
            if (dif & band).sum() > .5 * band.sum(): k = min(k, .012 + k * .35); ck = max(k * W.seam, W.step * (.9 if W.seam > .2 else .5))
            h = np.clip(.5 + .5 * f / k, 0, 1); W.E[S] = W.E[S] * (1 - h) + np.where(dif & band, min(.022, size * .3) * soft * np.exp(-(f / np.maximum(g, .1) / .0125) ** 2), 0)
        W.F[S] = np.where(d < D, W.tag[2] if W.tag and W.tag[1] in ('finger', 'thumb') else 0, W.F[S])
    if op == 'add': h = np.clip(.5 + .5 * (D - d) / k, 0, 1); w = np.clip(.5 + .5 * (D - d) / ck, 0, 1); W.D[S] = D * (1 - h) + d * h - k * h * (1 - h)
    elif op == 'cut': h = np.clip(.5 - .5 * (D + d) / k, 0, 1); w = np.clip(.5 - .5 * (D + d) / ck, 0, 1); W.D[S] = D * (1 - h) - d * h + k * h * (1 - h)
    else: w = np.clip(.5 - d / k, 0, 1) * (W.C[S][..., 3] > .96 if W.eye else 1)      # an iris stays on its eyeball
    if col: v = np.array([*lin(col), wet, skin], np.float32); w = w[..., None]; W.C[S] = W.C[S] * (1 - w) + v * w

def Zb(p, r, col, k=.08, rot=(0, 0, 0), **o):          # ellipsoid
    r = np.array(r if np.ndim(r) else (r, r, r), float)
    def fn(x, y, z): a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2); return a * (a - 1) / np.maximum(b, 1e-6)
    Zap(fn, -r, r, col, k, M=At(*p) @ ZE(*rot), **o)
def land(p, d, far=1.3):                               # from outside toward p along d: where the clay begins, so things lie on it and not in it or over it
    p, d = np.array(p, float), np.array(d, float); d = d / np.linalg.norm(d); m = np.array(W.M); t = np.arange(far, 0, -W.step * .4); q = (p + d * t[:, None]) @ m[:3, :3].T + m[:3, 3]; v = sample(W.D, (q - W.lo) / W.step); i = np.flatnonzero(v < 0); return p + d * (t[i[0]] if len(i) else 0)
def shingle(y0, y1, w, h, base, cols, t=.02, lean=11, seed=1, skip=()):       # precut plates laid row over row like roof tiles, wherever the front of the figure is still bare clay of the color base
    if W.C.shape[0] < 9: return                        # (not in check.py)
    old = W.M; skip = [(np.array(old @ Vector(p)), r) for p, r in skip]; W.M = Matrix.Identity(4); q = random.Random(seed); base = np.array(lin(base)); X = np.arange(-1.35, 1.35, .01); row = 0; y = y0; zs = np.arange(W.hi[2] - .02, W.lo[2] + .02, -W.step * .5); D0, C0 = W.D.copy(), W.C[..., :3].copy()
    P = [(-.5, .5), (.5, .5), (.52, 0), (.4, -.3), (0, -.62), (-.4, -.3), (-.52, 0)]
    while y < y1:
        g = np.array([[x, y, z] for x in X for z in zs]); v = sample(D0, (g - W.lo) / W.step).reshape(len(X), len(zs)); hit = (v < 0).any(1); Z = np.where(hit, zs[(v < 0).argmax(1)], np.nan); l = np.concatenate([[0], np.cumsum(np.hypot(.01, np.clip(np.nan_to_num(np.diff(Z)), -.03, .03)))]); l = l - np.interp(0, X, l) + (row % 2) * w * .5
        for i in np.flatnonzero(np.diff(np.floor(l / w)) != 0):
            if not hit[i]: continue
            p = np.array((X[i], y, Z[i])); a = (p - W.lo) / W.step; n = np.array([float(sample(D0, (a + e)[None])[0] - sample(D0, (a - e)[None])[0]) for e in np.eye(3) * 2]); n /= np.linalg.norm(n) + 1e-6
            if n[2] < .12 or np.abs(sample(C0, (a - n * 1.0)[None])[0] - base).sum() > .035: continue
            if any(np.linalg.norm(p - c) < r_ for c, r_ in skip): continue
            u = np.array((0, 1, 0)) - n * n[1]; u /= np.linalg.norm(u) + 1e-6; r = np.cross(u, n); M = Matrix.Identity(4)
            for j in range(3): M[j][0], M[j][1], M[j][2], M[j][3] = r[j], u[j], n[j], p[j] + n[j] * t * .6
            W.M = M; W.pick = True; Zp([(x * w * .98, v_ * h * 1.7) for x, v_ in P], t, cols[(row + q.randrange(2)) % len(cols)], rot=(-lean + q.uniform(-2, 2), 0, q.uniform(-3, 3)), k=.006, rnd=.012, skin=.25); W.pick = False
        y += h; row += 1
    W.M = old
def curve(P, n=5):                                     # smooth through all points
    P = np.array(P, float)
    if len(P) < 3: return P
    Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n: a, b, c, d = Q[i - 1:i + 3]; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])
def Zt(P, r, col, k=.08, n=5, flat=1, **o):            # a tube through the points; r: one radius or one per point. flat < 1 squashes it in z
    P = np.array(P, float); r = np.broadcast_to(np.array(r, float), len(P)) if np.ndim(r) == 0 else np.array(r, float)
    Q = curve(P, n); R = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); m = R.max()
    def fn(x, y, z):
        d = np.full(x.shape, 9., np.float32)
        for a, b, ra, rb in zip(Q[:-1], Q[1:], R[:-1], R[1:]):
            u = b - a; l = max(float(u @ u), 1e-9); t = np.clip(((x - a[0]) * u[0] + (y - a[1]) * u[1] + (z - a[2]) * u[2]) / l, 0, 1)
            d = np.minimum(d, np.sqrt((x - a[0] - t * u[0]) ** 2 + (y - a[1] - t * u[1]) ** 2 + ((z - a[2] - t * u[2]) / flat) ** 2) - (ra + (rb - ra) * t))
        return d
    Zap(fn, Q.min(0) - m, Q.max(0) + m, col, k, **o)
def Zx(p, size, col, k=.04, rot=(0, 0, 0), rnd=.04, **o):       # box, size = half measures
    h = np.array(size, float) - rnd
    def fn(x, y, z): q = [np.abs(v) - h[i] for i, v in enumerate((x, y, z))]; return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - rnd
    Zap(fn, -np.array(size), np.array(size), col, k, M=At(*p) @ ZE(*rot), **o)
def Zr(p, R, r, col, k=.04, rot=(0, 0, 0), sy=1, flat=1, **o):          # ring facing z; flat > 1 makes it a band
    def fn(x, y, z): return np.sqrt((np.hypot(x, y / sy) - R) ** 2 + (z / flat) ** 2) - r
    e = np.array((R + r, (R + r) * max(sy, 1), r * flat)); Zap(fn, -e, e, col, k, M=At(*p) @ ZE(*rot), **o)
def Zp(pts, t, col, at=(0, 0, 0), rot=(0, 0, 0), k=.03, rnd=.015, bow=None, **o):      # flat plate from an outline; bow(x, y) lifts it in z
    P = np.array(pts, float)
    def fn(x, y, z):
        d = np.full(x.shape, 9e9, np.float32); s = np.ones(x.shape, np.float32); j = len(P) - 1
        for i in range(len(P)):
            ex, ey = P[j] - P[i]; wx, wy = x - P[i][0], y - P[i][1]; q = np.clip((wx * ex + wy * ey) / (ex * ex + ey * ey), 0, 1); d = np.minimum(d, (wx - ex * q) ** 2 + (wy - ey * q) ** 2)
            c = np.stack([y >= P[i][1], y < P[j][1], ex * wy > ey * wx]); s = np.where(c.all(0) | ~c.any(0), -s, s); j = i
        d = np.sqrt(d) * s + rnd; e = np.abs(z - (bow(x, y) if bow else 0)) - t + rnd
        return np.hypot(np.maximum(d, 0), np.maximum(e, 0)) + np.minimum(np.maximum(d, e), 0) - rnd
    m = .5 if bow else t + .05; Zap(fn, (*P.min(0), -m), (*P.max(0), m), col, k, M=At(*at) @ ZE(*rot), **o)
def Zcloth(rows, col, at=(0, 0, 0), folds=9, amp=.09, k=.05, seed=0, rot=(0, 0, 0), **o):   # hanging cloth: rows of (y, half width, half depth) from the top down
    R = np.array(rows, float)[::-1]; y0, y1 = R[0, 0], R[-1, 0]
    def fn(x, y, z):
        rx, rz = np.interp(y, R[:, 0], R[:, 1]), np.interp(y, R[:, 0], R[:, 2]); a = np.arctan2(z / rz, x / rx); low = np.clip((y1 - y) / (y1 - y0), 0, 1)
        f = np.sin(a * folds + seed + .7 * np.sin(a * 2 + seed) + y * .8) * .6 + np.sin(a * folds * 1.7 + seed * 2.3) * .4
        d = (np.hypot(x / rx, z / rz) - 1 - amp * f * (.25 + low)) * np.minimum(rx, rz) * .75; return np.maximum(d, np.maximum(y0 - y, y - y1))
    w = R[:, 1].max() * 1.25; e = R[:, 2].max() * 1.25; Zap(fn, (-w, y0, -e), (w, y1, e), col, k, M=At(*at) @ ZE(*rot), **o)
def Zin(p, f, turn=0, nod=0, tilt=0, s=1):             # build f in a corner of its own, a head for example
    old = W.M; W.M = old @ At(*p) @ ZE(nod, turn, tilt) @ Matrix.Scale(s, 4); f(); W.M = old
def Zteeth(P, n, size, col='#e6d9ae', way=-1, r=.035, lean=0, z=0, seed=1, jit=.25):         # pointed teeth along a line, way: up or down
    P = curve(P, 6); q = random.Random(seed)
    for i in np.linspace(0, len(P) - 1, n):
        a = np.array([np.interp(i, range(len(P)), P[:, j]) for j in range(3)]); l = size * (1 + q.uniform(-jit, jit)); u = (i / (len(P) - 1) - .5) * lean
        Zt([a - (0, way * .03, 0), a + (u + q.uniform(-.02, .02), way * l, z)], [r, .006], col, .012, skin=0, wet=.4)

def lidcap(p, R, h, ang, col, way, k=.018, **o):       # half a shell over an eye. way 1 = upper lid, everything above h * R; -1 = lower
    c, s = math.cos(math.radians(ang)), math.sin(math.radians(ang))
    def fn(x, y, z): return np.maximum(np.sqrt(x * x + y * y + z * z) - R, way * (h * R - (y * c + x * s)))
    Zap(fn, (-R, -R, -R), (R, R, R), col, k, M=At(*p), **o)
def Zeye(p, r, iris, lid, m, side=1, look=(0, 0), white='#d8cfae', pupil=(.3, .3), ir=.6, fat=1.16, lids=True, bias=0, **o):     # an eyeball with heavy lids that carry the mood. side -1 = left in the picture
    p = np.array(p, float); fat_ = r * fat
    if m.up < -.9 and lids:
        Zb(p, fat_, lid, .03, **o); a = [(-.86, .12), (-.45, -.16), (0, -.26), (.45, -.16), (.86, .12)]
        Zt([p + (x * fat_, y * fat_, math.sqrt(max(0, 1 - x * x - y * y)) * fat_ * .98) for x, y in a], r * .07, '#181012', .02, op='cut', skin=0); return
    Zb(p, r, white, .012, wet=1, skin=0); dx, dy = look[0] + m.lx, look[1] + m.ly; c = p + np.array((dx, dy, math.sqrt(max(.1, 1 - dx * dx - dy * dy)))) * r
    W.eye = True; Zb(c, (r * ir, r * ir, r * .7), iris, .02, op='paint', wet=1, skin=0); Zb(c, (r * pupil[0], r * pupil[1], r * .7), '#040304', .016, op='paint', wet=1, skin=0); W.eye = False
    if lids: lidcap(p, fat_, m.up + bias, -side * m.slant, lid, 1, **o); lidcap(p, fat_, m.low, side * m.slant * .3, lid, -1, **o)

class Mood:
    #            open  up    low  slant lx   ly   tilt turn boil
    ALL = dict(idle=(0, .30, -.72, 4, 0, 0, 0, 0, 0), idle2=(.04, .27, -.70, 3, .03, .02, 1.1, 1.5, .35), blink=(0, -1, 0, 0, 0, 0, .3, 0, .2),
               talk=(.75, .42, -.75, 2, -.03, .04, -1.2, -1, .5), love=(.3, .27, -.24, -13, .05, .06, 5, 3, .7), mad=(.45, .16, -.62, 24, 0, -.05, -3, -3, .9))
    def __init__(s, n): s.name = n; s.open, s.up, s.low, s.slant, s.lx, s.ly, s.tilt, s.turn, s.boil = Mood.ALL[n]; s.love, s.mad = n == 'love', n == 'mad'
MOODS = list(Mood.ALL)

# skins: (points, normals) -> how far the clay is pushed out
def lumpy(p, n): return noise(p, .7) * .012 + noise(p, 2.2, 1) * .005
def fur(p, n): return np.abs(noise(p + .05 * noise(p, .6, 2)[:, None], 1.9, 0, (1, .22, 1))) * .045 - .027 + noise(p, .5, 1) * .01
def fluff(p, n): return np.abs(noise(p + .07 * noise(p, .8, 2)[:, None], 1.5, 0, (1, .4, 1))) * .06 - .035 + noise(p, .5, 1) * .012
def warts(p, n): return np.clip(noise(p, 1.1, 1) - .9, 0, 1) * .05 + noise(p, .7) * .012
def grain(p, n): return -np.exp(-(noise(p, 1.2, 0, (.16, 1, 1)) / .3) ** 2) * .03 + noise(p, 1.6, 1, (.4, 1, 1)) * .008
def rocky(p, n): return noise(p, .9) * .022 + noise(p, 2.4, 1) * .012 - np.exp(-(noise(p, .8, 2) / .12) ** 2) * .02
def scaly(p, n):
    u = p[:, 0] * 9.5 + p[:, 2] * 5; v = p[:, 1] * 9.5; r = np.floor(v); a = (u + .5 * (r % 2)) % 1 - .5; b = v - r; return np.clip(1 - (a * a * 2.6 + (1 - b) ** 2 * .9), 0, 1) * .03 - .012 + noise(p, .7) * .008

def cells(p, s, k=0):                                  # cracked into lumps: distance to the nearest crack, and a random number per lump
    q = p * s + k * 17.3 + .22 * np.stack([noise(p, .9, i) for i in range(3)], 1); i = np.floor(q); a = np.full(len(p), 9.); b = a.copy(); num = np.zeros(len(p))
    for o in np.ndindex(3, 3, 3):
        c = i + np.array(o) - 1; h = [np.mod(np.sin(c @ np.array(v)) * 43758.5453, 1) for v in ((127.1, 311.7, 74.7), (269.5, 183.3, 246.1), (113.5, 271.9, 124.6))]; d = np.sqrt(sum((c[:, j] + .15 + .7 * h[j] - q[:, j]) ** 2 for j in range(3)))
        near = d < a; b = np.where(near, a, np.minimum(b, d)); num = np.where(near, h[0], num); a = np.where(near, d, a)
    return b - a, num

def nets():                                            # surface nets
    D = W.D; I = D < 0; n = np.array(D.shape) - 1; cnt = np.zeros(n, np.int8)
    for q in range(8): a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1; cnt += I[a:n[0] + a, b:n[1] + b, c:n[2] + c]
    act = (cnt > 0) & (cnt < 8); ids = np.argwhere(act); num = np.full(n, -1, np.int32); num[act] = np.arange(len(ids)); acc = np.zeros((len(ids), 3)); m = np.zeros(len(ids))
    for ax in range(3):
        for q in range(4):
            o = np.zeros(3, int); u, v = [i for i in range(3) if i != ax]; o[u], o[v] = q & 1, q >> 1; e = o.copy(); e[ax] = 1; a, b = ids + o, ids + e; da, db = D[tuple(a.T)], D[tuple(b.T)]; x = (da < 0) != (db < 0)
            t = da[x] / (da[x] - db[x]); g = np.tile(o.astype(float), (len(t), 1)); g[:, ax] = t; acc[x] += g; m[x] += 1
    v = ids + acc / m[:, None]; faces = []
    for ax in range(3):
        u, w = (ax + 1) % 3, (ax + 2) % 3; A = np.moveaxis(I, ax, 0); e = np.argwhere(np.moveaxis(A[:-1] != A[1:], 0, ax)); e = e[(e[:, u] > 0) & (e[:, w] > 0) & (e[:, u] < n[u]) & (e[:, w] < n[w])]
        def off(du, dw): c = e.copy(); c[:, u] -= du; c[:, w] -= dw; return num[tuple(c.T)]
        f = np.stack([off(1, 1), off(0, 1), off(0, 0), off(1, 0)], 1); fl = ~I[tuple(e.T)]; f[fl] = f[fl][:, ::-1]; faces.append(f)
    return v, np.vstack(faces)

def claymat():
    if 'zclay' in bpy.data.materials: return bpy.data.materials['zclay']
    m = bpy.data.materials.new('zclay'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    c = N.new('ShaderNodeAttribute'); c.attribute_name = 'Col'; g_ = N.new('ShaderNodeAttribute'); g_.attribute_name = 'Glow'
    geo = N.new('ShaderNodeTexCoord'); t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 7; t.inputs['Detail'].default_value = 7; L.new(geo.outputs['Object'], t.inputs['Vector'])
    ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .4; ao.samples = 8; g = N.new('ShaderNodeValToRGB'); g.color_ramp.elements[0].position = .15; g.color_ramp.elements[1].position = .75; g.color_ramp.elements[0].color = (.09, .06, .075, 1); L.new(ao.outputs['AO'], g.inputs[0])
    x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(c.outputs['Color'], x.inputs[6]); L.new(g.outputs[0], x.inputs[7]); L.new(x.outputs[2], p.inputs['Base Color'])
    r = N.new('ShaderNodeMapRange'); r.inputs['To Min'].default_value = .6; r.inputs['To Max'].default_value = .1; L.new(c.outputs['Alpha'], r.inputs['Value']); L.new(r.outputs[0], p.inputs['Roughness']); p.inputs['Specular IOR Level'].default_value = .5
    # thumbprints: fine curved ridges, only here and there
    wv = N.new('ShaderNodeTexWave'); wv.wave_type = 'RINGS'; wv.inputs['Scale'].default_value = 8; wv.inputs['Distortion'].default_value = 5; wv.inputs['Detail'].default_value = 0; wv.inputs['Detail Scale'].default_value = .6; L.new(geo.outputs['Object'], wv.inputs['Vector'])
    t2 = N.new('ShaderNodeTexNoise'); t2.inputs['Scale'].default_value = 2.6; L.new(geo.outputs['Object'], t2.inputs['Vector']); mk = N.new('ShaderNodeMapRange'); mk.inputs['From Min'].default_value = .52; mk.inputs['From Max'].default_value = .66; mk.inputs['To Max'].default_value = .07; L.new(t2.outputs[0], mk.inputs['Value'])
    mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY_ADD'; L.new(wv.outputs[1], mu.inputs[0]); L.new(mk.outputs[0], mu.inputs[1]); L.new(t.outputs[0], mu.inputs[2])
    b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = .4; b.inputs['Distance'].default_value = .05; L.new(mu.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    L.new(g_.outputs['Color'], p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = 1
    return m

def sculpt(f, skin=lumpy, wash=.6, brush=.6, mottle=.3, boil=0.0, knead=.45, flecks=('#b08a50', '#5a6a72'), crack=1., dull=.2, blot=.2, tint=None, mat=None):      # runs f, returns a mesh object. crack: 1 = old cracked lumps, near 0 = smooth thumbed clay with a crease here and there
    t0 = time.time(); W.boil = 0; n = np.ceil((W.hi - W.lo) / W.step).astype(int) + 1; W.D = np.full(n, 1, np.float32); W.C = np.zeros((*n, 5), np.float32); W.E = np.zeros(n, np.float32); W.F = np.zeros(n, np.int16); W.M = Matrix.Identity(4)
    f(); W.boil = boil; st = W.step
    g, F = nets(); e = 1.2
    for it in range(3):                                # off the grid's steps: relax, then back onto the surface
        if it < 2: a = np.zeros_like(g); q = g[F].mean(1); [np.add.at(a, F[:, j], q) for j in range(4)]; cn = np.bincount(F.ravel(), minlength=len(g))[:, None]; g = np.where(cn > 0, a / np.maximum(cn, 1), g)
        d = sample(W.D, g); gr = np.stack([sample(W.D, g + np.eye(3)[i] * .8) - sample(W.D, g - np.eye(3)[i] * .8) for i in range(3)], 1) / 1.6; l2 = np.maximum((gr ** 2).sum(1), (st * .3) ** 2); g = g - gr * np.clip(d / l2, -1 / st, 1 / st)[:, None] * .8
    p = g * st + W.lo; grad = np.stack([sample(W.D, g + np.eye(3)[i] * e) - sample(W.D, g - np.eye(3)[i] * e) for i in range(3)], 1); nrm = grad / np.maximum(np.linalg.norm(grad, axis=1, keepdims=True), 1e-6)
    lost = np.abs(sample(W.D, g)) > st * .25; c = sample(W.C, g); c[lost] = sample(W.C, (g - nrm * 1.5)[lost])      # caught in a gap narrower than the grid: no color of its own there
    col, wet, sk = c[:, :3], np.clip(c[:, 3], 0, 4), np.clip(c[:, 4], 0, 1); hot = np.clip(wet - 1, 0, 3)
    s = skin(p, nrm) * sk + noise(p, .7) * .004 * (wet < .9)
    if knead:                                          # pressed together from many bits: creases, facets, and other clays worked in
        gap, num = cells(p * (1, .8, 1) + .05 * noise(p, 2.1, 2)[:, None], 4.4); g2, n2 = cells(p, 10, 1); cr = np.exp(-(gap / (.08 + .04 * noise(p, 1.1, 0).clip(-1, 1))) ** 2) * np.clip(noise(p, .75, 1) * .9 + .3 - (1 - crack) * .7, 0, 1) * (.4 + .6 * crack); s = s + knead * sk * (((num - .5) * .012 - np.exp(-(g2 / .14) ** 2) * .006) * crack ** 1.5 - cr * .026 + (1 - crack) * noise(p, .45, 2) * .007)
        for h_, v in zip(flecks, (noise(p, 1.5, 1) * .7 + (num - .5) * 1.1 * crack, noise(p, 1.3, 2) * .7 + (n2 - .5) * 1.1 * crack)): t_ = (np.clip((v - .75) * 2.2, 0, 1) * (.2 + .4 * crack) * knead * sk)[:, None]; col = col * (1 - t_) + np.array(lin(h_)) * t_
    else: cr, num = 0, .5
    e_ = sample(W.E, g) * (hot < .1); s = s - e_
    if tint: col = tint(p, col, sk)                    # other clays folded in, see clay_new.py
    dig = 1 - np.clip(sample(W.D, g + nrm * .09 / st) / .09, 0, 1); out = np.clip(-sample(W.D, g - nrm * .07 / st) / .07, 0, 1)
    k = (1 + mottle * np.clip(noise(p, .55, 2), -2, 2) * .5 * (.3 + .7 * sk)) * (1 - wash * np.clip(dig * 1.5, 0, 1)) * (1 + brush * (1 - out) * (wet < .9)) * (1 + 9 * np.clip(s, -.05, .05))
    k = k * (1 - .5 * np.clip(e_ / .02, 0, 1)); k = k * (1 - .42 * knead * cr * sk) * (1 + (num - .5) * .22 * knead * sk * crack)
    k = k * (1 - blot * np.clip(noise(p, .95, 0) * .8, 0, 1) * sk); glow = col * hot[:, None] * 1.6
    gray = col @ np.array([.3, .55, .15]); col = col + (gray[:, None] - col) * (dull * (hot < .1))[:, None]
    col = np.clip(col * np.where(hot > .1, 1, k)[:, None] * 1.02, 0, 1); room = np.clip((sample(W.D, g + nrm * .03 / st) / .03 - .35) / .3, 0, 1); p = p + nrm * np.where(lost, 0, s * room)[:, None]      # in the narrow place between two fingers nothing moves, or one side comes out of the other
    me = bpy.data.meshes.new('clay'); me.vertices.add(len(p)); me.vertices.foreach_set('co', p.astype(np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True); me.validate()
    me.attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.hstack([col, np.clip(wet, 0, 1)[:, None]]).astype(np.float32).ravel())
    me.attributes.new('Glow', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.hstack([glow, np.ones((len(p), 1))]).astype(np.float32).ravel()); me.materials.append(mat() if mat else claymat())
    W.D = W.C = W.E = W.F = None; o = bpy.data.objects.new('clay', me); bpy.context.scene.collection.objects.link(o); print('CLAY', len(p), f'{time.time() - t0:.1f} s', flush=True); return o

def studio(w, h, ss, samples, rim=(1, .4, .15), rim2=(.35, .5, 1), amb=.35, transparent=True, view=2.6, cy=1.467):
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; s.render.threads_mode = 'FIXED'; s.render.threads = THREADS
    try:
        p = bpy.context.preferences.addons['cycles'].preferences; kind = None
        for kind in ('CUDA', 'OPTIX'):
            p.compute_device_type = kind; p.get_devices(); on = [d for d in p.devices if d.type == kind]
            if on: break
        for d in p.devices: d.use = d.type == kind
        if on: c.device = 'GPU'
        print('RENDERS ON', kind if on else 'CPU')
    except Exception as e: print('cpu', e)
    c.samples = samples; c.use_denoising = False; c.max_bounces = 4; s.render.film_transparent = transparent; s.view_settings.view_transform = 'Standard'
    wd = bpy.data.worlds.new('w'); s.world = wd; wd.use_nodes = True; bg = next(n for n in wd.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.5, .55, .7, 1); bg.inputs[1].default_value = amb
    for col, e, ang, d in (((1, .93, .84), 3.6, 9, (.55, -.75, -.8)), (rim, 2.6, 14, (-.95, -.25, .35)), (rim2, 1.3, 14, (.95, -.1, .4)), ((.7, .75, 1), .5, 40, (-.5, -.2, -1))):
        l = bpy.data.lights.new('sun', 'SUN'); l.color = col; l.energy = e; l.angle = math.radians(ang); o = bpy.data.objects.new('sun', l); o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector(d).to_track_quat('-Z', 'Y'); s.collection.objects.link(o)
    cam = bpy.data.cameras.new('c'); cam.sensor_fit = 'HORIZONTAL'; cam.clip_end = 100; dist = 9.0; cam.angle = 2 * math.atan(view / 2 / dist); o = bpy.data.objects.new('c', cam); o.location = (0, cy, dist); s.collection.objects.link(o); s.camera = o
    r = s.render; r.resolution_x, r.resolution_y, r.resolution_percentage = w * ss, h * ss, 100
    if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
    r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.image_settings.color_depth = '8'
def shoot(path):                                       # somebody may be looking at the old picture just now: then save it again a little later
    bpy.context.scene.render.filepath = path
    for i in range(10):
        try: bpy.ops.render.render(write_still=True); return
        except RuntimeError as e:
            if 'cannot save' not in str(e) or i == 9: raise
            import time; time.sleep(2)
def drop(o): me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
def load(path):                                        # -> h, w, 4 floats, top row first, straight alpha, values as stored
    im = bpy.data.images.load(path); im.colorspace_settings.name = 'Non-Color'; im.alpha_mode = 'STRAIGHT'; w, h = im.size
    a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); return a.reshape(h, w, 4)[::-1].copy()
def store(path, a):
    h, w = a.shape[:2]
    if a.shape[2] == 3: a = np.dstack([a, np.ones((h, w))])
    im = bpy.data.images.new('o', w, h, alpha=True); im.colorspace_settings.name = 'Non-Color'; im.alpha_mode = 'STRAIGHT'; im.pixels.foreach_set(np.clip(a, 0, 1)[::-1].astype(np.float32).ravel()); im.filepath_raw = path; im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)
def shrink(a, ss):                                     # premultiplied box filter, a touch of sharpening
    h, w = a.shape[0] // ss, a.shape[1] // ss; pre = np.dstack([a[..., :3] * a[..., 3:], a[..., 3:]]).reshape(h, ss, w, ss, 4).mean((1, 3)); al = pre[..., 3:]; rgb = pre[..., :3] / np.maximum(al, 1e-4)
    blur = sum(np.roll(rgb, d, (0, 1)) for d in ((0, 1), (0, -1), (1, 0), (-1, 0))) / 4; solid = al[..., 0] > .95; inner = solid & np.roll(solid, 1, 0) & np.roll(solid, -1, 0) & np.roll(solid, 1, 1) & np.roll(solid, -1, 1)
    return np.dstack([np.clip(np.where(inner[..., None], rgb + (rgb - blur) * .35, rgb), 0, 1), al])
