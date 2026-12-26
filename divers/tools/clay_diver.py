# DIVERS clay art: the skydiver, the rig, the lines and the canopy, sculpted as clay and rendered with Cycles.
#   blender -b -P tools/clay_diver.py -- [sculpt | sculpt:body,head,hand,slider,canopy] [draft] [whole] [diver] [hands] [detail]
# The freefall poses (box position to track) are in clay_box.py, their game sprites in clay_sprites.py, both run through this script.
# Sculpted lumps are kept in obj/clay/*.npz, so changing one doesn't mean redoing all. Pictures go to renders/.
# Measures are meters. y is up, the diver looks toward +z, so his right hand is at -x.
# Every lump is a distance field on a grid that shapes are pressed onto and dug out of, then turned into one mesh.
import bpy, sys, os, math, time
import numpy as np
from mathutils import Vector, Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ, OUT = os.path.join(ROOT, 'obj', 'clay'), os.path.join(ROOT, 'renders')
os.makedirs(OBJ, exist_ok=True); os.makedirs(OUT, exist_ok=True)
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
DRAFT = 'draft' in ARGS

def go_easy():                      # somebody is using this computer: 10 threads at most, idle priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
    return few
THREADS = go_easy()

# ---------------------------------------------------------------- colors
SUIT, TRIM, RIG, RIG2, WEB = '#d8622a', '#27364f', '#34363b', '#d8622a', '#4a4d54'
GLOVE, PALM, SKIN, STEEL, RED, YELLOW = '#7d8187', '#54575d', '#c98f6c', '#a9adb3', '#b8242a', '#e0b43a'
CREAM, CAN_A, CAN_N, BLACK = '#e8dcc2', '#d4502a', '#2b3b58', '#0b0a0b'
def lin(h): return np.array([(c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4) for c in (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))], np.float32)

# ---------------------------------------------------------------- noise
_r = np.random.default_rng(11); _f = np.fft.fftfreq(64) * 64; _q = np.sqrt(_f[:, None, None] ** 2 + _f[None, :, None] ** 2 + _f[None, None] ** 2); NV = []
for _ in range(3): _s = np.real(np.fft.ifftn(np.fft.fftn(_r.standard_normal((64, 64, 64))) * np.where(_q < 2, 0, 1 / np.maximum(_q, 1) ** 1.6))); NV.append((_s / _s.std()).astype(np.float32))
def sample(V, p):
    p = np.clip(p, 0, np.array(V.shape[:3]) - 1.001); i = p.astype(int); f = (p - i).astype(np.float32); out = 0
    for q in range(8):
        a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1; w = (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
        g = V[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c]; out = out + (g * w if g.ndim == 1 else g * w[:, None])
    return out
def noise(p, s, k=0, one=(1, 1, 1)):          # about -2 to 2, a lump is about 1 / s long
    q = np.mod(p * np.array(one) * s * 8 + 3.7, 64); i = q.astype(int); f = (q - i).astype(np.float32); V = NV[k]; out = 0
    for n in range(8):
        a, b, c = n & 1, n >> 1 & 1, n >> 2 & 1
        out = out + V[(i[:, 0] + a) % 64, (i[:, 1] + b) % 64, (i[:, 2] + c) % 64] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
    return out

# ---------------------------------------------------------------- sculpting
def At(x, y, z): return Matrix.Translation((x, y, z))
def Ro(rx=0, ry=0, rz=0): return Matrix.Rotation(math.radians(ry), 4, 'Y') @ Matrix.Rotation(math.radians(rx), 4, 'X') @ Matrix.Rotation(math.radians(rz), 4, 'Z')
def curve(P, n=6):                             # smooth through all points
    P = np.array(P, float)
    if len(P) < 3: return P
    Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n: a, b, c, d = Q[i - 1:i + 3]; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])
def polydist(x, y, z, Q, R):
    d = np.full(x.shape, 9., np.float32)
    for a, b, ra, rb in zip(Q[:-1], Q[1:], R[:-1], R[1:]):
        u = b - a; l = max(float(u @ u), 1e-12); t = np.clip(((x - a[0]) * u[0] + (y - a[1]) * u[1] + (z - a[2]) * u[2]) / l, 0, 1)
        d = np.minimum(d, np.sqrt((x - a[0] - t * u[0]) ** 2 + (y - a[1] - t * u[1]) ** 2 + (z - a[2] - t * u[2]) ** 2) - (ra + (rb - ra) * t))
    return d
def ell(x, y, z, r):
    a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2); return a * (a - 1) / np.maximum(b, 1e-6)
def rbox(x, y, z, h, rnd):
    q = [np.abs(v) - (h[i] - rnd) for i, v in enumerate((x, y, z))]; return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - rnd

class Lump:
    def __init__(s, lo, hi, step):
        s.lo, s.step = np.array(lo, float), step; n = np.ceil((np.array(hi, float) - s.lo) / step).astype(int) + 1
        s.D = np.full(n, 1, np.float32); s.C = np.zeros((*n, 5), np.float32); s.M = Matrix.Identity(4); s.base = None
    # op: add, cut, paint. k: how soft the seam is. wet: shine 0..1, cloth: how much it wrinkles 0..1
    def ap(s, fn, lo, hi, col, k=.02, op='add', wet=.15, cloth=0, M=None, edge=None):
        m = np.array(s.M @ M if M is not None else s.M); L = np.linalg.inv(m); lo, hi = np.array(lo, float), np.array(hi, float)
        c = np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)]) @ m[:3, :3].T + m[:3, 3]; pad = k + 4 * s.step; n = np.array(s.D.shape)
        a = np.clip(np.floor((c.min(0) - pad - s.lo) / s.step).astype(int), 0, n); b = np.clip(np.ceil((c.max(0) + pad - s.lo) / s.step).astype(int), 0, n)
        if (b <= a).any(): return
        x, y, z = [(s.lo[i] + s.step * np.arange(a[i], b[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
        p = [np.broadcast_to(L[i, 0] * x + L[i, 1] * y + L[i, 2] * z + L[i, 3], tuple(b - a)).astype(np.float32) for i in range(3)]
        S = tuple(slice(a[i], b[i]) for i in range(3)); s.S = S; d = fn(*p).astype(np.float32); D = s.D[S]; e = edge or .8 * s.step
        if op == 'add': h = np.clip(.5 + .5 * (D - d) / k, 0, 1); w = np.clip(.5 + .5 * (D - d) / e, 0, 1); s.D[S] = D * (1 - h) + d * h - k * h * (1 - h)
        elif op == 'cut': h = np.clip(.5 - .5 * (D + d) / k, 0, 1); w = np.clip(.5 - .5 * (D + d) / e, 0, 1); s.D[S] = D * (1 - h) - d * h + k * h * (1 - h)
        else: w = np.clip(.5 - .5 * d / e, 0, 1)
        if col: v = np.array([*lin(col), wet, cloth], np.float32); w = w[..., None]; s.C[S] = s.C[S] * (1 - w) + v * w
    def ball(s, p, r, col, k=.02, rot=(0, 0, 0), **o): r = np.array(r if np.ndim(r) else (r, r, r), float); s.ap(lambda x, y, z: ell(x, y, z, r), -r, r, col, k, M=At(*p) @ Ro(*rot), **o)
    def tube(s, P, r, col, k=.02, n=6, **o):
        P = np.array(P, float); r = np.full(len(P), r, float) if np.ndim(r) == 0 else np.array(r, float); Q = curve(P, n); R = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); m = R.max()
        s.ap(lambda x, y, z: polydist(x, y, z, Q, R), Q.min(0) - m, Q.max(0) + m, col, k, **o)
    def box(s, p, h, col, k=.01, rot=(0, 0, 0), rnd=.01, **o): h = np.array(h, float); s.ap(lambda x, y, z: rbox(x, y, z, h, rnd), -h, h, col, k, M=At(*p) @ Ro(*rot), **o)
    def ring(s, p, R, r, col, k=.004, rot=(0, 0, 0), sx=1, **o):
        e = np.array((R * sx + r, R + r, r)); s.ap(lambda x, y, z: np.sqrt((np.hypot(x / sx, y) - R) ** 2 + z ** 2) - r, -e, e, col, k, M=At(*p) @ Ro(*rot), **o)
    def freeze(s): s.base = s.D.copy()
    def strap(s, P, w, t, col, k=.004, **o):   # webbing that lies on whatever was there at freeze(): the points only have to be near
        Q = curve(P, 8); g = lambda q: sample(s.base, (q - s.lo) / s.step)
        for _ in range(8): G = np.stack([g(Q + np.eye(3)[i] * s.step) - g(Q - np.eye(3)[i] * s.step) for i in range(3)], 1); Q = Q - G / np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6) * np.clip(g(Q), -.03, .03)[:, None] * .8
        Q[1:-1] = (Q[:-2] + 2 * Q[1:-1] + Q[2:]) / 4; R = np.zeros(len(Q))
        def fn(x, y, z): a = polydist(x, y, z, Q, R) - w; b = s.base[s.S] - t; r = .004; return np.hypot(np.maximum(a + r, 0), np.maximum(b + r, 0)) + np.minimum(np.maximum(a + r, b + r), 0) - r
        s.ap(fn, Q.min(0) - w, Q.max(0) + w, col, k, **o); return Q
    def on(s, p, up=0):                        # the matrix of a spot on the frozen surface: y stays up, z points out
        p = np.array([p], float); g = lambda q: sample(s.base, (q - s.lo) / s.step)
        for _ in range(25): G = np.stack([g(p + np.eye(3)[i] * s.step * 2) - g(p - np.eye(3)[i] * s.step * 2) for i in range(3)], 1); G /= max(np.linalg.norm(G), 1e-6); p = p - G * np.clip(g(p), -.02, .02)[:, None] * .7
        z = Vector(G[0]).normalized(); x = Vector((0, 1, 0)).cross(z).normalized(); y = z.cross(x); return Matrix.Translation(Vector(p[0]) + z * up) @ Matrix((x, y, z)).transposed().to_4x4()
    def disc(s, a, b, r, col, k=.004, rnd=.004, **o):          # a cylinder with flat ends
        a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); u = (b - a) / l; c = (a + b) / 2
        def fn(x, y, z): h = (x - c[0]) * u[0] + (y - c[1]) * u[1] + (z - c[2]) * u[2]; q = np.sqrt(np.maximum((x - c[0]) ** 2 + (y - c[1]) ** 2 + (z - c[2]) ** 2 - h * h, 0)) - r + rnd; e = np.abs(h) - l / 2 + rnd; return np.hypot(np.maximum(q, 0), np.maximum(e, 0)) + np.minimum(np.maximum(q, e), 0) - rnd
        s.ap(fn, np.minimum(a, b) - r, np.maximum(a, b) + r, col, k, **o)
    def ribbon(s, P, N, w, t, col, k=.006, **o):               # a free strip of webbing: points, which way its flat side faces at each, half width, half thickness at each
        P, N, t = np.array(P, float), np.array(N, float), np.array(t, float); n = 8 * (len(P) - 1) + 1; f = np.linspace(0, len(P) - 1, n); Q = curve(P, 8); N = np.stack([np.interp(f, range(len(P)), N[:, i]) for i in range(3)], 1); t = np.interp(f, range(len(P)), t)
        def fn(x, y, z):
            best = np.full(x.shape, 9., np.float32); near = best.copy(); r = .004
            for i in range(n - 1):
                u = Q[i + 1] - Q[i]; l = np.linalg.norm(u); u = u / l; h = (x - Q[i][0]) * u[0] + (y - Q[i][1]) * u[1] + (z - Q[i][2]) * u[2]; c = np.clip(h / l, 0, 1); m = N[i] - u * (N[i] @ u); m /= np.linalg.norm(m); m2 = N[i + 1] - u * (N[i + 1] @ u); m2 /= np.linalg.norm(m2)
                nx, ny, nz = [m[j] * (1 - c) + m2[j] * c for j in range(3)]; dx, dy, dz = [v - Q[i][j] - u[j] * l * c for j, v in enumerate((x, y, z))]; far_ = dx * dx + dy * dy + dz * dz
                b = np.abs(dx * nx + dy * ny + dz * nz); a = np.abs(dx * (u[1] * nz - u[2] * ny) + dy * (u[2] * nx - u[0] * nz) + dz * (u[0] * ny - u[1] * nx)); e = np.abs(h - l * c)
                a, b = a - w + r, b - (t[i] * (1 - c) + t[i + 1] * c) + r; d = np.sqrt(np.maximum(a, 0) ** 2 + np.maximum(b, 0) ** 2 + e ** 2) + np.minimum(np.maximum(a, b), 0) - r; take = far_ < near; best = np.where(take, d, best); near = np.where(take, far_, near)
            return best
        s.ap(fn, Q.min(0) - w, Q.max(0) + w, col, k, **o)
    def mesh(s, name, skin=None, bend=None):
        t0 = time.time(); D = s.D; I = D < 0; n = np.array(D.shape) - 1; cnt = np.zeros(n, np.int8)
        for q in range(8): a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1; cnt += I[a:n[0] + a, b:n[1] + b, c:n[2] + c]
        act = (cnt > 0) & (cnt < 8); ids = np.argwhere(act); num = np.full(n, -1, np.int32); num[act] = np.arange(len(ids)); acc = np.zeros((len(ids), 3)); m = np.zeros(len(ids))
        for ax in range(3):
            for q in range(4):
                o = np.zeros(3, int); u, v = [i for i in range(3) if i != ax]; o[u], o[v] = q & 1, q >> 1; e = o.copy(); e[ax] = 1; a, b = ids + o, ids + e; da, db = D[tuple(a.T)], D[tuple(b.T)]; x = (da < 0) != (db < 0)
                t = da[x] / (da[x] - db[x]); g = np.tile(o.astype(float), (len(t), 1)); g[:, ax] = t; acc[x] += g; m[x] += 1
        g = ids + acc / m[:, None]; faces = []
        for _ in range(3): G = np.stack([sample(D, g + np.eye(3)[i] * .7) - sample(D, g - np.eye(3)[i] * .7) for i in range(3)], 1) / 1.4; g = g - G * np.clip(sample(D, g) / np.maximum((G ** 2).sum(1), 1e-9), -.5 / s.step, .5 / s.step)[:, None] * .8      # onto the real surface, or flat parts come out in terraces
        for ax in range(3):
            u, w = (ax + 1) % 3, (ax + 2) % 3; A = np.moveaxis(I, ax, 0); e = np.argwhere(np.moveaxis(A[:-1] != A[1:], 0, ax)); e = e[(e[:, u] > 0) & (e[:, w] > 0) & (e[:, u] < n[u]) & (e[:, w] < n[w])]
            def off(du, dw): c = e.copy(); c[:, u] -= du; c[:, w] -= dw; return num[tuple(c.T)]
            f = np.stack([off(1, 1), off(0, 1), off(0, 0), off(1, 0)], 1); fl = ~I[tuple(e.T)]; f[fl] = f[fl][:, ::-1]; faces.append(f)
        F = np.vstack(faces); p = g * s.step + s.lo; G = np.stack([sample(D, g + np.eye(3)[i]) - sample(D, g - np.eye(3)[i]) for i in range(3)], 1); N = G / np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        wob = np.stack([noise(p, 45, i) for i in range(3)], 1) * .5 * s.step; c = sample(s.C, g + wob / s.step)          # where two colors of clay meet the edge is never quite straight
        col, wet, cloth = c[:, :3], np.clip(c[:, 3], 0, 1), np.clip(c[:, 4], 0, 1)
        if skin: p = p + N * skin(p, N, cloth)[:, None]
        col = col * (1 + .05 * np.clip(noise(p, 9, 2), -2, 2))[:, None]
        if bend: p = bend(p)
        np.savez(os.path.join(OBJ, name + '.npz'), p=p.astype(np.float32), f=F.astype(np.int32), c=np.hstack([np.clip(col, 0, 1), wet[:, None]]).astype(np.float32)); print('LUMP', name, D.shape, len(p), f'{time.time() - t0:.1f} s', flush=True)

# ---------------------------------------------------------------- where things are
SH, EL, WR = (.185, 1.45, -.01), (.418, 1.580, .125), (.322, 1.842, .055)
RING3, LINKF, LINKR = (.150, 1.43, .100), (.205, 2.23, .045), (.215, 2.23, -.075)
RINGY, RINGZ = 1.420, .0825                               # the big ring on each shoulder
GROM = {1: (.25, 2.45, .13), -1: (.255, 2.45, -.15)}      # slider corners, front and rear
def sx(p, s): return (p[0] * s, p[1], p[2])
HS = 1.12; HW = Vector((0, -.088, -.012))                 # hand size, wrist in the hand's own space
def hand_matrix(s):
    e, w = Vector(sx(EL, s)), Vector(sx(WR, s)); y = ((w - e).normalized() + Vector((0, 1.1, 0))).normalized(); x = Vector((1, 0, 0)); x = (x - y * x.dot(y)).normalized(); z = x.cross(y)
    R = Matrix((x, y, z)).transposed().to_4x4(); return Matrix.Translation(w - (R @ (HW * HS))) @ R @ Matrix.Scale(HS, 4)

# ---------------------------------------------------------------- poses: hanging under the canopy here, the freefall box position and its sprites in clay_box.py
STAND = dict(name='body', box=False, lo=(-.52, -.02, -.34), hi=(.52, 1.94, .32), EL=EL, WR=WR, leg=[(.092, .94, -.005), (.114, .72, .045), (.126, .50, .075), (.131, .32, .015), (.134, .15, -.04)], pad=(.128, .505, .128), padrot=0)
for _n in ('clay_box.py', 'clay_aero.py', 'clay_hurl.py', 'clay_sprites.py', 'clay_splat.py'):
    with open(os.path.join(ROOT, 'tools', _n), encoding='utf8') as _s: exec(compile(_s.read(), _n, 'exec'))

# ---------------------------------------------------------------- body, harness and container in one lump
JOINTS = [(s * a, b, c, r) for s in (-1, 1) for a, b, c, r in ((.115, .50, .04, .10), (.12, .17, -.03, .07), (.09, .86, .06, .09), (.418, 1.58, .11, .09), (.21, 1.46, .0, .08), (.335, 1.79, .065, .05))] + [(0, 1.08, .08, .12)]
def body_skin(p, n, cloth):
    w = np.full(len(p), .22)
    for x, y, z, r in JOINTS: w = np.maximum(w, np.exp(-((p - (x, y, z)) ** 2).sum(1) / (2 * r * r)))
    q = p + .012 * np.stack([noise(p, 7, i) for i in range(3)], 1); folds = 1 - np.minimum(np.abs(noise(q, 7, 0, (.45, 1.25, .45))), 1.2) / .6
    return cloth * (w * folds * .0095 + noise(p, 5, 1) * .0028) + noise(p, 14, 2) * .0009
def body(P=STAND):
    global JOINTS
    EL, WR, leg, box = P['EL'], P['WR'], P['leg'], P['box']; b = Lump(P['lo'], P['hi'], .004); C = dict(cloth=1)
    if box: JOINTS = boxjoints()
    for s in (-1, 1):
        b.tube([sx(p, s) for p in leg], [.102, .090, .067, .067, .053], SUIT, .04, **C)
        b.ball((s * .075, .93, -.055), (.088, .10, .085), SUIT, .05, **C)
    b.ball((0, .98, 0), (.165, .13, .112), SUIT, .06, **C); b.ball((0, 1.12, .005), (.142, .17, .102), SUIT, .06, **C); b.ball((0, 1.31, 0), (.172, .19, .118), SUIT, .06, **C)
    b.tube([(-.14, 1.45, -.02), (0, 1.475, -.025), (.14, 1.45, -.02)], [.066, .075, .066], SUIT, .05, **C)
    for s in (-1, 1):
        b.ball((s * .185, 1.45, -.01), (.072, .072, .070), SUIT, .05, **C)
        E, W = np.array(sx(EL, s)), np.array(sx(WR, s)); b.tube([sx(SH, s), (np.array(sx(SH, s)) + E) / 2 + (0, -.01, 0), E, E * .55 + W * .45 + ((s * .012, 0, 0) if box else (s * .006, 0, -.004)), W * .87 + E * .13], [.064, .057, .048, .047, .037], SUIT, .035, **C)
        # colored panels: outer leg and arm, knees, yoke
        b.tube([(s * .215, 1.0, -.01), *[(s * (p[0] + o), p[1], p[2]) for p, o in zip(leg[1:], (.098, .082, .078, .062))]] if box else [(s * .215, 1.0, -.01), (s * .218, .72, .035), (s * .205, .50, .05), (s * .211, .32, .01), (s * .197, .12, -.04)], [.038, .046, .04, .042, .04], TRIM, .01, op='paint', **C)
        b.tube([sx(p, s) for p in P['trim']] if box else [(s * .22, 1.40, -.03), (s * .33, 1.47, .05), E + (s * .03, -.045, .0)], [.03, .036, .042], TRIM, .01, op='paint', **C)
        b.ball(sx(P['pad'], s), (.046, .066, .026), TRIM, .014, (P['padrot'], 0, 0), cloth=.4)
        if box: a, c = np.array(sx(leg[4], s)), np.array(sx(leg[3], s)); u = (a - c) / np.linalg.norm(a - c); b.disc(a + u * .012, a + u * .036, .0585, TRIM, .008, .009, cloth=.3)
        else: b.ring((s * .134, .128, -.042), .050, .010, TRIM, .008, (80, 0, 0), cloth=.3)
        d = W - E; d /= np.linalg.norm(d); b.disc(W - d * .050, W - d * .018, .0415, TRIM, .004, cloth=.2)
    b.ring((0, 1.518, -.012), .064, .018, TRIM, .012, (78, 0, 0), cloth=.2)      # collar
    # container: the reserve is still packed (full, on top), the main tray below it is empty and slack
    if box: container(b)
    else:
        b.box((0, 1.27, -.115), (.128, .235, .05), RIG, .02, rnd=.035); b.box((0, 1.365, -.172), (.122, .125, .068), RIG, .02, (-6, 0, 0), rnd=.045); b.box((0, 1.135, -.155), (.118, .108, .034), RIG, .015, (7, 0, 0), rnd=.028)
        b.box((0, 1.385, -.238), (.058, .088, .010), RIG2, .005, (-6, 0, 0), rnd=.008); b.box((0, 1.31, -.247), (.030, .022, .008), RIG, .004, (-6, 0, 0), rnd=.007)      # pin cover and its tuck tab
        for s in (-1, 1):
            b.box((s * .060, 1.135, -.192), (.053, .088, .007), RIG, .003, (7, s * 9, s * 3), rnd=.006)      # the main's side flaps, hanging open
            b.tube([(s * .120, 1.47, -.17), (s * .127, 1.36, -.19), (s * .124, 1.24, -.17), (s * .121, 1.12, -.165), (s * .11, 1.04, -.15)], .0065, RIG2, .004)
        b.box((0, 1.045, -.185), (.075, .05, .008), RIG, .004, (24, 0, 0), rnd=.007); b.tube([(-.105, 1.245, -.205), (0, 1.236, -.216), (.105, 1.245, -.205)], .005, BLACK, .004, op='cut')
        b.tube([(-.088, 1.02, -.168), (0, 1.008, -.176), (.088, 1.02, -.168)], [.014, .017, .014], WEB, .006)          # empty pilot chute pouch
    # harness
    b.freeze(); b.strap([(0, 1.49, .075), (0, 1.40, .118), (0, 1.25, .128), (0, 1.08, .115), (0, .92, .118)], .009, .0045, TRIM)      # zip
    for s in (-1, 1):
        q = lambda *P: [(s * x, y, z) for x, y, z in P]
        b.strap(q((.100, .885, .115), (.052, .848, .075), (.036, .835, -.01), (.062, .855, -.13), (.13, .90, -.12), (.198, .965, -.03), (.175, .985, .06), (.150, 1.0, .09)), .024, .013, WEB)      # leg strap, all around the thigh
        b.strap(q((.150, 1.0, .09), (.130, .94, .115), (.100, .885, .115)), .028, .021, RIG)                        # its pad
        Q = b.strap(q((.146, 1.28, .115), (.142, 1.22, .115), (.140, 1.10, .10), (.150, 1.0, .09)), .022, .014, WEB)   # main lift web. Further up it leaves the chest and turns to face forward, straight into the big ring
        at = [b.on(p, u) for p, u in ((Q[6], .004), (Q[2], .0065), ((Q[0][0] * 1.015, 1.325, Q[0][2]), .008))]; b.ribbon([*[m.translation for m in at], (s * .147, 1.368, (at[2].translation.z + RINGZ) / 2 + .002), (s * .150, RINGY - .017, RINGZ)], [*[m.col[2][:3] for m in at], at[2].col[2].xyz * .4 + Vector((0, 0, .6)), (0, 0, 1)], .0215, [.0075, .0075, .0080, .0095, .0112], WEB)
        b.strap(q((.150, 1.39, .09), (.150, 1.43, .09), (.145, 1.51, .03), (.120, 1.52, -.05), (.10, 1.47, -.13)), .026, .015, RIG)      # over the shoulder into the container
        b.strap(q((.148, 1.03, .09), (.172, 1.05, .02), (.155, 1.06, -.07), (.125, 1.07, -.13)), .018, .011, WEB)     # lateral
        b.M = b.on((s * .150, 1.015, .10), .019); b.ring((0, 0, 0), .021, .0055, STEEL, .003, wet=.7)
        b.M = b.on((s * .117, .912, .115), .023); b.box((0, 0, 0), (.029, .015, .006), STEEL, .003, (0, 0, -s * 32), rnd=.005, wet=.7); b.M = Matrix.Identity(4)
    b.strap([(-.142, 1.30, .11), (-.07, 1.295, .125), (0, 1.292, .13), (.07, 1.295, .125), (.142, 1.30, .11)], .017, .012, WEB); b.M = b.on((-.085, 1.297, .11), .013); b.box((0, 0, 0), (.021, .021, .006), STEEL, .003, rnd=.005, wet=.7); b.M = Matrix.Identity(4)
    b.tube([tuple(b.on(p, .007).translation) for p in ((-.100, 1.290, .11), (-.104, 1.25, .11), (-.101, 1.205, .11))], [.010, .010, .009], WEB, .004)          # loose end
    b.M = b.on((-.140, 1.185, .10), .020); b.box((0, 0, 0), (.021, .043, .014), RED, .004, rnd=.012)                             # cutaway pillow, his right
    b.M = b.on((.140, 1.185, .10), .020); b.ring((0, 0, 0), .032, .0078, STEEL, .003, sx=.72, wet=.7); b.box((0, .036, -.002), (.019, .013, .010), RED, .003, rnd=.008); b.M = Matrix.Identity(4)      # reserve handle, his left
    if box: stowed(b)
    b.mesh(P['name'], body_skin, arch if box else None)
    if box: return
    r = Lump((-.32, 1.28, -.20), (.32, 2.30, .22), .003)          # risers
    for s in (-1, 1):
        # how they hold on: the harness webbing loops through the big ring from below, the riser from above, the two small rings lie on the riser
        Y, Z = RINGY, RINGZ
        r.ring((s * .150, Y, Z), .027, .0062, STEEL, .002, wet=.7)
        def web(P, w, t, col):
            Q = curve([sx(p, s) for p in P], 8)
            def fn(x, y, z): cx, cz = np.interp(y, Q[:, 1], Q[:, 0]), np.interp(y, Q[:, 1], Q[:, 2]); return rbox(x - cx, y - (Q[0, 1] + Q[-1, 1]) / 2, z - cz, (w, (Q[-1, 1] - Q[0, 1]) / 2, t), .0045)
            r.ap(fn, Q.min(0) - w, Q.max(0) + w, col, .003)
        web([(.150, Y + .017, Z), (.151, Y + .05, Z - .001), (.160, 1.62, .110), (.185, 1.95, .070), LINKF], .020, .0068, WEB); web([(.150, Y + .017, Z - .005), (.151, Y + .05, Z - .009), (.163, 1.62, .082), (.192, 1.95, -.015), LINKR], .020, .0068, WEB)
        r.box((s * .150, Y + .030, Z), (.020, .014, .0115), WEB, .003, rnd=.005)
        r.ring((s * .1505, Y + .052, Z + .0095), .017, .0050, STEEL, .002, (4, 0, 0), wet=.7); r.ring((s * .152, Y + .079, Z + .009), .0105, .0042, STEEL, .002, (6, 0, 0), wet=.7); r.tube([(s * .152, Y + .086, Z + .006), (s * .1522, Y + .092, Z + .015), (s * .1525, Y + .102, Z + .005)], .0032, CREAM, .002)
        for L in (LINKF, LINKR): x, y, z = sx(L, s); r.ring((x, y + .014, z), .015, .0048, STEEL, .003, (0, 25, 0), sx=.75, wet=.7); r.box((x, y - .015, z), (.022, .014, .009), RIG2, .003, rnd=.006)
        r.ring((s * .213, 2.13, -.072), .011, .0042, STEEL, .002, (90, 0, 0), wet=.7); r.box((s * .205, 2.09, -.062), (.021, .035, .009), YELLOW, .003, (-14, 0, 0), rnd=.007)
    r.mesh('risers', lambda p, n, c: noise(p, 14, 2) * .0009)

# ---------------------------------------------------------------- sneakers, in a finer lump of their own
def shoes(box=False, one=0, name=None):    # one: only that side, unbent and around its own ankle
    global BOXFOOT
    if one: BOXFOOT = (0, 0, 0, 0)
    if box: c = np.array([At(q * BOXFOOT[0], *BOXFOOT[1:3]) @ Ro(BOXFOOT[3], 0, 0) @ Vector((x, y, z)) for q in (-1, 1) for x in (-.085, .085) for y in (-.135, .055) for z in (-.105, .20)]); b = Lump(c.min(0), c.max(0), .002)
    else: b = Lump((-.23, -.03, -.17), (.23, .175, .18), .002)
    U, SO, GUM = '#4b4e55', '#ddd6c8', '#8a6a4a'
    for s in ((one,) if one else (-1, 1)):          # own space: ankle at 0, toes toward z, the big toe on the -s side
        b.M = At(s * BOXFOOT[0], *BOXFOOT[1:3]) @ Ro(BOXFOOT[3], 0, 0) if box else At(s * .134, .125, -.045) @ Ro(20, s * 8, 0)
        b.tube([(0, -.004, -.004), (0, -.04, .012), (s * .001, -.060, .080), (-s * .005, -.066, .130)], [.035, .046, .042, .034], U, .015); b.ball((0, -.045, -.032), (.036, .044, .036), U, .015)
        # the footprint: round heel, narrow arch, wide ball, rounded toe that leans inward
        foot = curve([(0, 0, -.044), (s * .004, 0, .020), (s * .001, 0, .088), (-s * .007, 0, .131)], 8); R = np.interp(np.linspace(0, 3, len(foot)), range(4), [.0345, .0315, .0445, .0365])
        spring = lambda z: 3.2 * np.maximum(z - .095, 0) ** 2 + 1.6 * np.maximum(-.045 - z, 0) ** 2                              # toe and heel curl up a little
        def slab(lo, hi, grow, rnd):
            def fn(x, y, z): y = y - spring(z); a = polydist(x, y * 0, z, foot, R + grow) + rnd; e = np.abs(y - (lo + hi) / 2) - (hi - lo) / 2 + rnd; return np.hypot(np.maximum(a, 0), np.maximum(e, 0)) + np.minimum(np.maximum(a, e), 0) - rnd
            return fn
        L, H = (-.07, -.13, -.10), (.07, -.03, .20)
        b.ap(lambda x, y, z: y - spring(z) + .092, (-.07, -.15, -.10), (.07, -.05, .20), None, .002, op='cut')
        b.ap(slab(-.100, -.073, 0, .007), L, H, SO, .003); b.ap(slab(-.106, -.097, -.0025, .003), L, H, GUM, .0015)                 # midsole, and the rubber under it
        def tread(x, y, z):                         # bent grooves across, none under the arch
            g = np.abs((z + 7 * x * x + .5) % .0165 - .00825) - .0018; return np.maximum.reduce([g, y - spring(z) + .1022, polydist(x, y * 0, z, foot, R) + .008, .022 - np.abs(z - .022)])
        b.ap(tread, L, H, None, .001, op='cut')
        b.ap(lambda x, y, z: np.abs(y - spring(z) + .0865) - .0009 + np.maximum(-polydist(x, y * 0, z, foot, R) - .002, 0), L, H, None, .001, op='cut')      # a line around the midsole
        b.ap(lambda x, y, z: np.maximum(.128 + 9 * x * x - z, np.maximum(y - spring(z) + .052, -.0965 - y + spring(z))), (-.06, -.10, .10), (.06, -.03, .20), SO, .003, op='paint')        # toe cap
        b.tube([(0, .008, .030), (0, -.012, .054), (0, -.026, .078)], [.016, .017, .015], '#5c6068', .006)                       # tongue
        for i in range(4): t = i / 3; b.tube([(-.027, -.020 - .022 * t, .042 + .043 * t), (0, .006 - .029 * t, .053 + .043 * t), (.027, -.020 - .022 * t, .042 + .043 * t)], .0044, SO, .002)
        for q in (-1, 1): b.tube([(q * .040, -.045, -.030), (q * .046, -.062, .015), (q * .043, -.040, .058)], .007, SUIT, .003, op='paint')
    b.mesh(name or ('boxshoes' + TAG if box else 'shoes'), lambda p, n, c: noise(p, 16, 1) * .0009 + noise(p, 50, 2) * .0002, arch if box and not one else None)

# ---------------------------------------------------------------- head: an open helmet, goggles, a grown up face
def head(box=False):
    h = Lump((-.15, -.20, -.23 if box else -.17), (.15, .175, .16), .003 if box and POSE >= FIRST else .0022); S = dict(wet=.25); K = SKIN
    if box: back = min(1, max(0, math.degrees(-BOXHEAD.to_euler().x) / 52)); h.tube([(0, -.050, -.020 * back), (0, -.095, -.012 - .063 * back), tuple(BOXHEAD.inverted() @ Vector(BOXNECK))], [.056, .057, .062], K, .02, **S)      # head thrown back: the neck comes out behind
    else: h.tube([(0, -.075, -.012), (0, -.18, -.03)], [.056, .062], K, .02, **S)
    h.ball((0, .02, -.008), (.077, .102, .097), K, .02, **S); h.ball((0, -.045, .030), (.058, .066, .060), K, .03, **S); h.tube([(-.056, -.045, .0), (-.044, -.083, .035), (0, -.100, .062), (.044, -.083, .035), (.056, -.045, .0)], [.018, .018, .019, .018, .018], K, .02, **S)
    h.ball((0, -.096, .074), (.021, .016, .015), K, .014, **S)
    for s in (-1, 1): h.ball((s * .042, -.018, .062), (.024, .021, .022), K, .02, **S); h.tube([(s * .021, -.030, .099), (s * .031, -.050, .091), (s * .033, -.068, .083)], .0022, None, .008, op='cut')
    h.ball((0, -.060, .076), (.034, .020, .018), K, .012, **S)
    h.tube([(-.026, -.0655, .080), (-.012, -.0585, .0925), (-.004, -.0565, .0965), (0, -.058, .097), (.004, -.0565, .0965), (.012, -.0585, .0925), (.026, -.0655, .080)], [.003, .0052, .0056, .005, .0056, .0052, .003], '#a8624e', .004, wet=.35)
    h.tube([(-.023, -.068, .081), (-.010, -.0735, .0925), (0, -.0745, .095), (.010, -.0735, .0925), (.023, -.068, .081)], [.003, .0062, .0068, .0062, .003], '#b06a55', .004, wet=.35)
    h.tube([(-.027, -.0665, .084), (-.012, -.0655, .0985), (0, -.066, .102), (.012, -.0655, .0985), (.027, -.0665, .084)], .0016, '#4a201a', .002, op='cut')
    # helmet
    H = (.106, .124, .128); HC = (0, .026, -.014)
    def shell(x, y, z):
        d = ell(x - HC[0], y - HC[1], z - HC[2], H); o = rbox(x, y + .085, z - .135, (.083, .137, .125), .045); low = -.082 + .03 * np.clip((-z) / .1, 0, 1) - y; return np.maximum(np.maximum(d, -o), low)
    h.ap(shell, (-.11, -.10, -.145), (.11, .152, .12), '#e4dccb', .003, wet=.5)
    def rim(x, y, z): d = ell(x - HC[0], y - HC[1], z - HC[2], H); o = rbox(x, y + .085, z - .135, (.083, .137, .125), .045); return np.maximum(np.hypot(d, np.abs(o)) - .0058, -.080 - y)
    h.ap(rim, (-.12, -.09, -.02), (.12, .09, .135), RIG, .003)
    def stripe(x, y, z): return np.maximum(np.abs(np.abs(x) - .026) - .010, -(y - .05))
    h.ap(stripe, (-.05, .05, -.15), (.05, .16, .13), SUIT, .004, op='paint', wet=.5)
    # goggles
    h.freeze(); bend = lambda x: 5.5 * x * x
    h.ap(lambda x, y, z: rbox(x, y - .018 - .15 * np.abs(x), z - .092 + bend(x), (.074, .031, .020), .018), (-.08, -.03, .03), (.08, .07, .13), RIG, .004, wet=.2)
    h.ap(lambda x, y, z: rbox(x, y - .018 - .15 * np.abs(x), z - .116 + bend(x), (.064, .0225, .008), .0075), (-.075, -.02, .05), (.075, .06, .14), None, .002, op='cut')
    h.ap(lambda x, y, z: rbox(x, y - .018 - .15 * np.abs(x), z - .094 + bend(x), (.066, .025, .0155), .012), (-.075, -.02, .05), (.075, .06, .14), '#241c1a', .001, wet=1)
    for s in (-1, 1): h.strap([(s * .073, .028, .060), (s * .094, .032, .040), (s * .106, .030, -.01), (s * .090, .026, -.08), (s * .045, .022, -.128), (0, .022, -.142)], .011, .0055, RIG)
    h.tube([(0, .010, .098), (0, -.008, .108), (0, -.024, .1165)], [.0085, .0085, .0105], K, .009, **S)
    for s in (-1, 1): h.ball((s * .0115, -.0275, .104), (.0075, .0065, .0085), K, .005, **S); h.ball((s * .0062, -.0345, .1085), (.0036, .0025, .0045), '#3a1a14', .002, op='cut')
    h.strap([(-.074, -.050, .030), (-.055, -.088, .030), (-.03, -.108, .035), (0, -.114, .038), (.03, -.108, .035), (.055, -.088, .030), (.074, -.050, .030)], .0075, .0045, WEB)      # chin strap
    h.box((.050, -.094, .036), (.010, .008, .005), RIG, .002, (30, 40, 40), rnd=.004)
    h.mesh('boxhead' + TAG if box else 'head',lambda p, n, c: noise(p, 16, 1) * .0010 + noise(p, 45, 2) * .0003)

# ---------------------------------------------------------------- a gloved fist closed around the toggle's bar (the bar runs along x through 0, palm forward, thumb inward)
def hand(side):                                     # side: where the arm is, -1 = his right. The thumb points to the head
    h = Lump((-.075, -.155, -.085),(.075, .105, .065), .0014); t = -side; G = dict(wet=.12)
    h.tube([(0, -.088, -.012), (0, -.118, -.012)], [.0265, .028], GLOVE, .01, **G)
    for i in range(4): x = t * (.031 - .0205 * i); h.tube([(x * .55, -.080, -.012), (x * .9, -.030, -.024), (x, [.021, .025, .022, .015][i], -.026)], [.015, .0145, .0125], GLOVE, .010, **G)
    h.ball((t * .024, -.045, -.006), (.017, .027, .015), GLOVE, .010, **G); h.ball((-t * .024, -.045, -.007), (.013, .030, .014), GLOVE, .010, **G)
    h.tube([(-.056, 0, 0), (.056, 0, 0)], .0095, YELLOW, .001, wet=.15)
    for s in (-1, 1): h.tube([(s * .054, 0, 0), (s * .050, .035, 0), (s * .022, .072, 0), (0, .088, 0)], [.0095, .0075, .0065, .0075], YELLOW, .003, wet=.15)
    for i in range(4):                              # knuckle, over the bar, down in front of it, tip tucked in under
        x = t * (.031 - .0205 * i); l = [.96, 1.04, 1, .86][i]; u = [.021, .025, .022, .015][i]; r = [.0103, .0106, .0102, .0092][i]
        h.tube([(x, u, -.027), (x, .0225 * l + .002, -.004), (x * .99, .0205 * l, .0185 * l), (x * .97, -.002, .0255 * l), (x * .95, -.0195 * l, .0165)], [r * 1.12, r * 1.02, r * 1.04, r, r * .9], GLOVE, .0028, 5, **G)
        h.ball((x, u + .002, -.0285), (r * 1.08, r * .95, r * .9), GLOVE, .006, **G)
        h.tube([(x - .008, .0205 * l + .011, .0205 * l + .005), (x + .008, .0205 * l + .011, .0205 * l + .005)], .0010, None, .003, op='cut')
    h.tube([(t * .026, -.066, -.006), (t * .041, -.043, .006), (t * .038, -.026, .0265), (t * .017, -.0175, .0365), (t * .000, -.0145, .0375)], [.0165, .0145, .0122, .0114, .0098], GLOVE, .0035, 6, **G)
    h.disc((0, -.083, -.0125), (0, -.101, -.0125), .0315, PALM, .002, **G); h.box((-t * .012, -.092, -.044), (.012, .0075, .0035), RIG, .002, rnd=.003)
    if side > 0:                                    # altimeter on the left, dial toward his face
        h.M = At(0, -.046, -.046) @ Ro(-4, 180, 0); h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0275, np.abs(z - .007) - .015), (-.03, -.03, -.01),(.03, .03, .024), RIG, .003, wet=.3)
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0235, np.abs(z - .024) - .0035), (-.03, -.03, .018), (.03, .03, .03), None, .001, op='cut')
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0228, .016 - z), (-.03, -.03, .014), (.03, .03, .03), CREAM, .001, op='paint', wet=.5)
        for i in range(12): a = i / 12 * math.tau; h.tube([(math.sin(a) * .0175, math.cos(a) * .0175, .0205), (math.sin(a) * .0215, math.cos(a) * .0215, .0205)], .0013 if i % 3 else .002, RED if 5 <= i <= 6 else BLACK, .001, op='paint')
        h.tube([(-.003, -.004, .0215), (.011, .013, .0215)], [.0022, .0011], RED, .001); h.ball((0, 0, .0215), .0032, RIG, .001); h.M = Matrix.Identity(4)
    h.mesh('hand_r' if side < 0 else 'hand_l', lambda p, n, c: noise(p, 24, 1) * .0005 + noise(p, 70, 2) * .00018)

# ---------------------------------------------------------------- slider: a small sheet with a grommet at each corner
def slider():
    s = Lump((-.33, 2.38, -.24), (.33, 2.58, .22), .004)
    def sheet(x, y, z): u, v = np.clip(x / .25, -1.2, 1.2), np.clip((z + .01) / .14, -1.2, 1.2); top = 2.452 + .055 * (1 - u * u) * (1 - .5 * v * v) + .02 * (1 - v * v) + .006 * np.sin(u * 9 + v * 2); return rbox(x, y - top, z + .01, (.278 - .03 * (1 - np.clip(v * v, 0, 1)), .0085, .168 - .03 * (1 - np.clip(u * u, 0, 1))), .007)
    s.ap(sheet, (-.29, 2.42, -.19), (.29, 2.56, .17), CAN_N, .003)
    for a in (-1, 1):
        for g in GROM.values(): x, y, z = sx(g, a); s.tube([(x, y - .03, z), (x, y + .03, z)], .013, None, .002, op='cut'); s.ring((x, y, z), .018, .0068, STEEL, .002, (90, 0, 0), wet=.7)
    s.mesh('slider', lambda p, n, c: noise(p, 10, 1) * .0016)

# ---------------------------------------------------------------- canopy: nine cells on an arc
O, RAD, CELL, NC, CH = np.array((0, 1.95, 0)), 3.45, .185, 9, 2.45      # center of the arc, its radius, one cell's angle, cells, chord
def planform(t):                                     # nose z and chord at this angle: a little elliptical
    e = np.clip(np.abs(t) / (CELL * NC / 2), 0, 1.1); c = CH * (1 - .20 * e ** 2.4); return 1.0 - .30 * (CH - c), c
def thick(u): u = np.clip(u, 0, 1); return 2.969 * np.sqrt(u) - 1.26 * u - 3.516 * u ** 2 + 2.843 * u ** 3 - 1.036 * u ** 4
def under(t, u, down=0):                             # a point on the lower skin
    n, c = planform(t); r = RAD - .10 * u * u - down; return O + np.array((math.sin(t) * r, math.cos(t) * r, n - u * c))
CELLS = [CAN_A, CAN_A, CAN_A, CREAM, CAN_N, CREAM, CAN_A, CAN_A, CAN_A]
def canopy():
    w = Lump((-2.78, 3.95, -1.60), (2.78, 6.06, 1.12), .0125); half = CELL * NC / 2; T = .036
    def coords(x, y, z):
        X, Y = x - O[0], y - O[1]; t = np.arctan2(X, Y); r = np.hypot(X, Y); n, c = planform(t); u = (n - z) / c; q = t / CELL + NC / 2; i = np.clip(np.floor(q), 0, NC - 1); v = 2 * (q - i) - 1; return t, r, u, c, i, v
    def skins(u, c, v, t):
        e = np.clip(1 - (np.abs(t) / half) ** 6 * .35, .5, 1); b = np.sqrt(np.clip(1 - v * v, 0, 1)); mid = .012 * np.exp(-(v / .10) ** 2); env = np.clip((1 - u) * 5, 0, 1) * np.clip(u * 14 + .3, 0, 1)
        lo = RAD - .10 * u * u - (.028 * b) * env; return RAD - .10 * u * u + .165 * c * thick(u) * e + (.105 * b - 1.6 * mid) * env + .006, lo
    def outer(x, y, z):
        t, r, u, c, i, v = coords(x, y, z); hi, lo = skins(u, c, v, t); lip = (.012 + .075 * np.clip((hi - r) / .28, 0, 1) - u) * c
        return np.maximum.reduce([(r - hi - T / 2), (lo - T / 2 - r), lip, (u - 1) * c, (np.abs(t) - half) * RAD - T / 2])
    w.ap(outer, (-2.75, 3.95, -1.58), (2.75, 6.04, 1.10), CAN_A, .012, wet=.18)
    def hollow(x, y, z): t, r, u, c, i, v = coords(x, y, z); hi, lo = skins(u, c, v, t); return np.maximum.reduce([r - hi + T, lo + T - r, (u - .90) * c, (np.abs(v) - 1) * CELL / 2 * RAD + T])
    w.ap(hollow, (-2.75, 3.95, -1.58), (2.75, 6.04, 1.10), None, .010, op='cut')
    t, r, u, c, i, v = coords(*np.meshgrid(*[(w.lo[a] + w.step * np.arange(w.D.shape[a], dtype=np.float32)) for a in range(3)], indexing='ij', sparse=True)); u, i, v, r = [np.broadcast_to(a, w.D.shape) for a in (u, i, v, r)]
    hi, lo = skins(u, c, v, np.broadcast_to(t, w.D.shape)); inside = np.minimum(hi - r, r - lo)
    P = np.array([lin(h) for h in CELLS], np.float32)[i.astype(int)]; P[u > .915] = lin(CAN_N); w.C[..., :3] = P
    dark = np.clip((inside - T * .5) / .006, 0, 1) * np.clip((u - .03) / .10, 0, 1); w.C[..., :3] = w.C[..., :3] * (1 - dark[..., None]) + lin('#080607') * dark[..., None]; w.C[..., 3] = .18 * (1 - dark)
    del t, r, u, c, i, v, hi, lo, inside, P, dark
    for s in (-1, 1):                                # stabilizers: the outer ribs' skirts
        def flap(x, y, z): t, r, u, c, i, v = coords(x, y, z); return np.maximum.reduce([np.abs(t * s - half) * RAD - .015, r - RAD - .02, RAD - .24 * np.clip(1.15 - u * 1.1, .15, 1) - .04 * np.cos(u * 21) - r, (.09 - u) * c, (u - .86) * c])
        w.ap(flap, (min(s * 2.75, s * 1.9), 3.95, -1.5), (max(s * 2.75, s * 1.9), 5.0, 1.05), CREAM, .012, wet=.18)
    w.mesh('canopy', lambda p, n, c: noise(p, 1.6, 1) * .007 + noise(p, 5, 0) * .0035 + noise(p, 13, 2) * .0012)

# ---------------------------------------------------------------- rolled clay strings
LV, LF, LC = [], [], []
def string(P, r, col, seg=None, sag=0):
    P = np.array(P, float); n0 = sum(len(v) for v in LV)
    if len(P) == 2: L = np.linalg.norm(P[1] - P[0]); seg = seg or max(2, int(L / .05)); t = np.linspace(0, 1, seg + 1)[:, None]; P = P[0] * (1 - t) + P[1] * t; P = P + np.stack([noise(P, 1.2, i) for i in range(3)], 1) * .0035 * np.sin(t * math.pi) - np.array((0, sag, 0)) * 4 * t * (1 - t)
    T = np.gradient(P, axis=0); T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9); up = np.array((0, 0, 1.)) if abs(T[0][2]) < .8 else np.array((1., 0, 0)); A = np.cross(T, up); A /= np.linalg.norm(A, axis=1, keepdims=True); B = np.cross(T, A)
    a = np.arange(8) / 8 * math.tau; R = r * (1 + .10 * noise(P * 1.0 + r, 7, 1)); V = P[:, None] + (A[:, None] * np.cos(a)[None, :, None] + B[:, None] * np.sin(a)[None, :, None]) * R[:, None, None]; LV.append(V.reshape(-1, 3))
    m = len(P); i, j = np.meshgrid(np.arange(m - 1), np.arange(8), indexing='ij'); k = (j + 1) % 8; LF.append(n0 + np.stack([i * 8 + j, i * 8 + k, i * 8 + 8 + k, i * 8 + 8 + j], -1).reshape(-1, 4)); LC.append(np.tile([*lin(col), .2], (m * 8, 1)))
def flush(name):
    p, f, c = np.vstack(LV), np.vstack(LF), np.vstack(LC); LV.clear(); LF.clear(); LC.clear(); return build(name, p, f, c)
def lines():
    W, W2 = '#d9d4c6', '#cfa93a'; half = NC / 2
    for s in (-1, 1):
        for g, link, us in ((1, LINKF, (.11, .34)), (-1, LINKR, (.59, .82))):
            G = np.array(sx(GROM[g], s)); k0 = np.array(sx(link, s)) + (0, .028, 0)
            for n in range(5):
                t = s * (n + .5) * CELL; a, b = under(t, us[0], -.01), under(t, us[1], -.01); o = np.array(((n - 2) * .0035, 0, 0)); J = G * .34 + (a + b) / 2 * .66
                string([k0 + o * .8, G + o], .0042, W); string([G + o, J], .0058, W); string([J, a], .0052, W); string([J, b], .0052, W); string([J - (a - G) * .004, J + (a - G) * .004], .0095, W)
                for q in (a, b): string([q - (q - J) / np.linalg.norm(q - J) * .05, q], .013, WEB)
        # brakes: four tail lines gather into one that runs through the slider and the ring on the riser down to the toggle
        G = np.array(sx(GROM[-1], s)) + (0, 0, -.004); J = G * .45 + under(s * 2.6 * CELL, 1.0) * .55; J2 = G * .70 + J * .30
        for n in (1.5, 2.5, 3.5, 4.4): q = under(s * n * CELL, .985, -.004); string([J, q], .0050, W2); string([q - (q - J) / np.linalg.norm(q - J) * .04, q], .011, WEB)
        string([G, J], .0060, W2); string([J - (J - G) * .008, J + (J - G) * .008], .0105, W2); R = np.array((s * .213, 2.13, -.072)); string([R, G], .0050, W2)
        A = np.array(hand_matrix(s) @ Vector((0, .088, 0))); string([A, R], .0050, W2)
    # bridle and pilot chute, trailing behind the middle of the canopy
    n, c = planform(0); u = .52; top = O + np.array((0, RAD - .1 * u * u + .165 * c * thick(u) + .04, n - u * c)); B = curve([top, top + (.02, .10, -.35), top + (-.03, .04, -.95), top + (.02, -.12, -1.5), top + (0, -.26, -1.95)], 14); string(B, .0085, CAN_N); return B[-1]
def pilot():
    p = Lump((-.24, -.22, -.40), (.24, .22, .10), .005)             # collapsed: a soft teardrop, mesh toward the bridle
    p.ball((0, 0, -.19), (.155, .125, .13), CAN_A, .03); p.tube([(0, 0, .02), (0, 0, -.06), (0, 0, -.14)], [.02, .055, .11], '#8f8c86', .02); p.ring((0, 0, -.175), .118, .014, CAN_N, .008, sx=1.16); p.ball((0, .0, -.325), (.035, .028, .025), YELLOW, .008)
    for i in range(8): a = i / 8 * math.tau + .3; p.tube([(math.cos(a) * .045, math.sin(a) * .035, -.32), (math.cos(a) * .12, math.sin(a) * .095, -.285), (math.cos(a) * .168, math.sin(a) * .136, -.2)], .005, None, .016, op='cut')
    p.mesh('pilot', lambda q, n, c: noise(q, 8, 1) * .004)

# ---------------------------------------------------------------- scene
def clay():
    if 'clay' in bpy.data.materials: return bpy.data.materials['clay']
    m = bpy.data.materials.new('clay'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); new = N.new
    c = new('ShaderNodeAttribute'); c.attribute_name = 'Col'; co = new('ShaderNodeTexCoord').outputs['Object']
    ao = new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .05; ao.samples = 8; g = new('ShaderNodeValToRGB'); g.color_ramp.elements[0].position = .15; g.color_ramp.elements[1].position = .75; g.color_ramp.elements[0].color = (.30, .24, .22, 1); L.new(ao.outputs['AO'], g.inputs[0])
    x = new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(c.outputs['Color'], x.inputs[6]); L.new(g.outputs[0], x.inputs[7]); L.new(x.outputs[2], p.inputs['Base Color'])
    r = new('ShaderNodeMapRange'); r.inputs['To Min'].default_value = .60; r.inputs['To Max'].default_value = .10; L.new(c.outputs['Alpha'], r.inputs['Value'])
    sm = new('ShaderNodeTexNoise'); sm.inputs['Scale'].default_value = 14; sm.inputs['Detail'].default_value = 4; L.new(co, sm.inputs['Vector']); ad = new('ShaderNodeMath'); ad.operation = 'MULTIPLY_ADD'; ad.inputs[1].default_value = .22; L.new(sm.outputs[0], ad.inputs[0]); su = new('ShaderNodeMath'); su.operation = 'SUBTRACT'; su.inputs[1].default_value = .11; L.new(r.outputs[0], su.inputs[0]); L.new(su.outputs[0], ad.inputs[2]); L.new(ad.outputs[0], p.inputs['Roughness'])
    p.inputs['Specular IOR Level'].default_value = .5; p.inputs['Subsurface Weight'].default_value = .08; p.inputs['Subsurface Radius'].default_value = (1, .5, .3); p.inputs['Subsurface Scale'].default_value = .008
    # thumb dents, grit, and fingerprints in some places
    t = new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 38; t.inputs['Detail'].default_value = 5; L.new(co, t.inputs['Vector']); b = new('ShaderNodeBump'); b.inputs['Strength'].default_value = .5; b.inputs['Distance'].default_value = .004; L.new(t.outputs[0], b.inputs['Height'])
    def mth(op, a, b=0.): q = new('ShaderNodeMath'); q.operation = op; [L.new(v, q.inputs[i]) if hasattr(v, 'links') else setattr(q.inputs[i], 'default_value', v) for i, v in enumerate((a, b))]; return q.outputs[0]
    vo = new('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = 24; L.new(co, vo.inputs['Vector']); mk = new('ShaderNodeTexNoise'); mk.inputs['Scale'].default_value = 40; mk.inputs['Detail'].default_value = 0; L.new(co, mk.inputs['Vector'])
    whorl = mth('SINE', mth('ADD', mth('MULTIPLY', vo.outputs['Distance'], 95.), mth('MULTIPLY', mk.outputs[0], 14.))); se = new('ShaderNodeSeparateColor'); L.new(vo.outputs['Color'], se.inputs[0])
    some = mth('MULTIPLY', mth('GREATER_THAN', se.outputs[0], .72), mth('MAXIMUM', mth('SUBTRACT', .5, vo.outputs['Distance']), 0.))      # one print here and there, fading out at its edge
    b2 = new('ShaderNodeBump'); b2.inputs['Distance'].default_value = .0009; L.new(mth('MULTIPLY', some, .9), b2.inputs['Strength']); L.new(whorl, b2.inputs['Height']); L.new(b.outputs[0], b2.inputs['Normal']); L.new(b2.outputs[0], p.inputs['Normal'])
    return m
def build(name, p, F, c):
    me = bpy.data.meshes.new(name); me.vertices.add(len(p)); me.vertices.foreach_set('co', np.asarray(p, np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', np.asarray(F, np.int32).ravel()); me.polygons.add(len(F))
    me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True); me.validate(); a = me.attributes.new('Col', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.asarray(c, np.float32).ravel())
    me.materials.append(clay()); o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o
def load(name, M=None):
    z = np.load(os.path.join(OBJ, name + '.npz')); o = build(name, z['p'], z['f'], z['c'])
    if M is not None: o.matrix_world = M
    return o
def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; s.render.threads_mode = 'FIXED'; s.render.threads = THREADS
    try:
        p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices()
        if 'cuda' in ARGS or not any(d.type == 'OPTIX' for d in p.devices): p.compute_device_type = 'CUDA'; p.get_devices()       # an older driver
        for d in p.devices: d.use = d.type == p.compute_device_type
        print('RENDERS ON', p.compute_device_type, sum(d.use for d in p.devices), flush=True)
        c.device = 'GPU'
    except Exception as e: print('cpu', e)
    c.samples = 32 if DRAFT else 192; c.use_denoising = True; c.max_bounces = 5; s.render.film_transparent = True; s.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.62, .70, .82, 1); bg.inputs[1].default_value = .42
    rig = bpy.data.objects.new('lights', None); s.collection.objects.link(rig)
    for col, e, ang, d in (((1, .94, .85), 3.0, 14, (.62, -.62, -.72)), ((.75, .85, 1), .7, 40, (-.9, -.1, -.5)), ((1, .92, .82), 1.6, 12, (-.45, -.45, .85))):      # soft key from the left, fill, a rim from behind
        l = bpy.data.lights.new('sun', 'SUN'); l.color = col; l.energy = e; l.angle = math.radians(ang); o = bpy.data.objects.new('sun', l); o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector(d).to_track_quat('-Z', 'Y'); s.collection.objects.link(o); o.parent = rig
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); cam.data.type = 'ORTHO'; cam.data.clip_end = 100; s.collection.objects.link(cam); s.camera = cam; return rig, cam
VIEWS = {'front': (Ro(0, 0), 0), 'side': (Ro(0, -90), -90), 'back': (Ro(0, 180), 180), 'top': (Ro(0, 180) @ Ro(-90, 0), 80)}
def shot(name, view, at, size, w, h, hide=()):         # size: how many meters the picture is high
    V, yaw = VIEWS[view] if isinstance(view, str) else (Ro(*view), view[1]); LIGHTS.matrix_world = Ro(0, yaw); CAM.matrix_world = At(*at) @ V @ At(0, 0, 30); CAM.data.sensor_fit = 'VERTICAL'; CAM.data.ortho_scale = size
    for o in bpy.data.objects:
        if o.type == 'MESH': o.hide_render = o.name in hide
    r = bpy.context.scene.render; k = .5 if DRAFT else 1; r.resolution_x, r.resolution_y, r.resolution_percentage = int(w * k), int(h * k), 100
    if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
    r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = os.path.join(OBJ, 'raw.png'); bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; W, H = im.size; a = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); a = a.reshape(H, W, 4)[::-1]
    y, x = np.mgrid[:H, :W]; d = np.hypot((x / W - .5) * 1.1, y / H - .45); g = np.clip(1 - d * .75, 0, 1)[..., None] * np.array((.50, .54, .58)) + (np.random.default_rng(1).random((H, W, 1)) - .5) * .004
    print('SHOT', name, flush=True); return a[..., :3] * a[..., 3:] + g * (1 - a[..., 3:])
def save(name, a):
    H, W = a.shape[:2]; im = bpy.data.images.new(name, W, H); b = np.ones((H, W, 4), np.float32); b[..., :3] = np.clip(a, 0, 1); im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(b[::-1].ravel()); im.filepath_raw = os.path.join(OUT, name + '.png'); im.file_format = 'PNG'; im.save(); print('SAVED', name, W, H, flush=True)
def grid(rows): return np.vstack([np.hstack(r) for r in rows])

PARTS = {'body': body, 'shoes': shoes,'head': head, 'hand': lambda: (hand(-1), hand(1)), 'slider': slider, 'pilot': pilot, 'canopy': canopy}
want = next((a for a in ARGS if a.startswith('sculpt')), '')
for k, f in (*PARTS.items(), *BOXPARTS.items()):
    if want == 'sculpt' or k in want[7:].split(','): t0 = time.time(); f(); print('SCULPT', k, f'{time.time() - t0:.1f} s', flush=True)
boxjobs(); aerojobs(); hurljobs(); splatjobs()
if any(k in ARGS for k in ('whole', 'diver', 'hands', 'detail', 'risers', 'feet')):
    LIGHTS, CAM = scene(); load('body'); load('shoes');load('risers'); load('head', At(0, 1.665, .012) @ Ro(4, 0, 0)); load('hand_r', hand_matrix(-1)); load('hand_l', hand_matrix(1)); load('slider'); load('canopy'); end = lines(); flush('lines'); load('pilot', At(*end))
    if 'whole' in ARGS: c = (0, 2.98, -.1); P = [shot('whole ' + v, v, c if v != 'top' else (0, 3, -1.0), 6.5 if v != 'top' else 6.5, 1000, 1000) for v in VIEWS]; save('clay_whole', grid([P[:2], P[2:]]))
    if 'diver' in ARGS: P = [shot('diver ' + v, v, (0, 1.255, 0) if v != 'top' else (0, 1.2, -.02), 2.70 if v != 'top' else 1.5, 1000, 1000, () if v != 'top' else ('canopy', 'lines', 'slider', 'pilot')) for v in VIEWS]; save('clay_diver', grid([P[:2], P[2:]]))
    if 'hands' in ARGS:
        N = ('canopy',); P = []
        for s in (-1, 1): m = hand_matrix(s) @ Vector((0, -.01, 0)); P.append([shot('hand', v, m, .34, 640, 640, N) for v in ('front', (0, -s * 60, 0), 'back', (0, s * 90, 0))])
        save('clay_hands', grid(P))
    if 'feet' in ARGS: P = [shot('feet', v, (x, .075, .0), h, 800, 800) for v, x, h in ((( -20, 35, 0), 0, .50), ((0, -90, 0), 0, .36), ((70, 180, 0), 0, .46), ('back', 0, .46))]; save('clay_feet', grid([P[:2], P[2:]]))
    if 'risers' in ARGS: N = ('canopy',); P = [shot('risers', v, c, h, 1000, 1000, N) for v, c, h in (('front', (0, 1.43, .1), .56), ((-6, -40, 0), (-.15, 1.43, .1), .42), ((0, -90, 0), (0, 1.40, .03), .56), ((-25, 25, 0), (.15, 1.43, .1), .42))]; save('clay_risers', grid([P[:2], P[2:]]))
    if 'detail' in ARGS: N = ('canopy',); P = [shot('face', (-4, 28, 0), (0, 1.60, .02), .62, 1000, 1000, N), shot('harness', (-4, -22, 0), (0, 1.18, .05), .78, 1000, 1000, N), shot('container', (-8, 205, 0), (0, 1.27, -.1), .78, 1000, 1000, N), shot('canopy', (18, 24, 0), (0, 4.9, 0), 3.9, 1000, 1000)]; save('clay_detail', grid([P[:2], P[2:]]))
