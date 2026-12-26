# MULTIPLAYER64 clay: the hazmat soldier, sculpted the way ../divers, ../area-69 and ../chest-nut do it (balls, tubes and slabs pressed
# onto and dug out of a distance field), then washed, dry brushed and boiled down to small meshes the game can pose.
#   blender -b -P tools/clay_soldier.py           writes src/clay_soldier.inc      (build.bat does this when obj\clay.req exists)
# Measures are meters, in the space of the game's own bones: x right, y up, the soldier looks toward -z. Limbs hang down from their joint;
# only the right ones are sculpted (outside = +x), the game mirrors them.
import bpy, sys, os, math, time
import numpy as np
from mathutils import Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def go_easy():                      # somebody is using this computer: 10 threads at most, idle priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
go_easy()

# the clays: color as the screen shows it, shine 0..1, how much it wrinkles 0..1, body heat for the thermal scope 0..1
SUIT = ('#2b2e27', .18, 1, .76); SUIT2 = ('#22241f', .15, 1, .66); RUBBER = ('#141516', .62, .25, .55); PLATE = ('#41443f', .35, .35, .50)
STRAP = ('#33291c', .10, .4, .40); TAPE = ('#6e561b', .12, .5, .45); STEEL = ('#4a4b47', .60, .2, .35); RUST = ('#4b2c1b', .15, .5, .35)
BOOT = ('#1b1918', .40, .4, .42); SOLE = ('#0f0f10', .15, .3, .30); GLOVE = ('#1c1d1c', .45, .35, .88); RAG = ('#24241c', .05, .8, .34); HOLE = ('#060607', .0, 0, .5)
def rgb(h): return [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]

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
    mottle = 1.                                # how badly mixed the clay is
    def __init__(s, lo, hi, step=.0045, wash=1.):      # wash: how far the shading in dents and on edges reaches, smaller for smaller things
        s.wash = wash; s.lo, s.step = np.array(lo, float), step; n = np.ceil((np.array(hi, float) - s.lo) / step).astype(int) + 1
        s.D = np.full(n, 1, np.float32); s.C = np.zeros((*n, 6), np.float32); s.turned = []      # rims added after the sculpting, see turn()
    # op: add, cut, paint. k: how soft the seam is
    def ap(s, fn, lo, hi, col, k=.012, op='add', M=None):
        m = np.array(M if M is not None else Matrix.Identity(4)); L = np.linalg.inv(m); lo, hi = np.array(lo, float), np.array(hi, float)
        c = np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)]) @ m[:3, :3].T + m[:3, 3]; pad = k + 4 * s.step; n = np.array(s.D.shape)
        a = np.clip(np.floor((c.min(0) - pad - s.lo) / s.step).astype(int), 0, n); b = np.clip(np.ceil((c.max(0) + pad - s.lo) / s.step).astype(int), 0, n)
        if (b <= a).any(): return
        x, y, z = [(s.lo[i] + s.step * np.arange(a[i], b[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
        p = [np.broadcast_to(L[i, 0] * x + L[i, 1] * y + L[i, 2] * z + L[i, 3], tuple(b - a)).astype(np.float32) for i in range(3)]
        S = tuple(slice(a[i], b[i]) for i in range(3)); d = fn(*p).astype(np.float32); D = s.D[S]; e = .6 * s.step
        if op == 'add': h = np.clip(.5 + .5 * (D - d) / k, 0, 1); w = np.clip(.5 + .5 * (D - d) / e, 0, 1); s.D[S] = D * (1 - h) + d * h - k * h * (1 - h)
        elif op == 'cut': h = np.clip(.5 - .5 * (D + d) / k, 0, 1); w = np.clip(.5 - .5 * (D + d) / e, 0, 1); s.D[S] = D * (1 - h) - d * h + k * h * (1 - h)
        else: w = np.clip(.5 - .5 * d / e, 0, 1)
        if col: v = np.array([*rgb(col[0]), *col[1:]], np.float32); w = w[..., None]; s.C[S] = s.C[S] * (1 - w) + v * w
    def ball(s, p, r, col, k=.02, rot=(0, 0, 0), **o): r = np.array(r if np.ndim(r) else (r, r, r), float); s.ap(lambda x, y, z: ell(x, y, z, r), -r, r, col, k, M=At(*p) @ Ro(*rot), **o)
    def tube(s, P, r, col, k=.02, n=6, **o):
        P = np.array(P, float); r = np.full(len(P), r, float) if np.ndim(r) == 0 else np.array(r, float); Q = curve(P, n); R = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); m = R.max()
        s.ap(lambda x, y, z: polydist(x, y, z, Q, R), Q.min(0) - m, Q.max(0) + m, col, k, **o)
    def hose(s, P, r, col, n=9, k=.004):       # a corrugated hose
        Q = curve(P, n); R = r * (1 + .16 * np.where(np.arange(len(Q)) % 2, 1, -1)); s.ap(lambda x, y, z: polydist(x, y, z, Q, R), Q.min(0) - r * 1.2, Q.max(0) + r * 1.2, col, k)
    def box(s, p, h, col, k=.008, rot=(0, 0, 0), rnd=.01, **o): h = np.array(h, float); s.ap(lambda x, y, z: rbox(x, y, z, h, rnd), -h, h, col, k, M=At(*p) @ Ro(*rot), **o)
    def band(s, y0, y1, grow, col, at=(0, 0), k=.004, **o):    # something wound around a limb: whatever is there already, a little fatter, between two heights
        B = s.D.copy(); lo, st, n = s.lo, s.step, s.D.shape
        def fn(x, y, z): i = [np.clip(np.rint((v - lo[j]) / st).astype(int), 0, n[j] - 1) for j, v in enumerate((x, y, z))]; return np.maximum(B[i[0], i[1], i[2]] - grow, np.abs(y - (y0 + y1) / 2) - (y1 - y0) / 2)
        s.ap(fn, (lo[0], y0, lo[2]), (lo[0] + st * n[0], y1, lo[2] + st * n[2]), col, k, **o)
    def ring(s, p, R, r, col, k=.004, rot=(0, 0, 0), sx=1, **o):
        e = np.array((R * sx + r, R + r, r)); s.ap(lambda x, y, z: np.sqrt((np.hypot(x / sx, y) - R) ** 2 + z ** 2) - r, -e, e, col, k, M=At(*p) @ Ro(*rot), **o)
    def disc(s, a, b, r, col, k=.004, rnd=.006, **o):          # a cylinder with flat ends
        a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); u = (b - a) / l; c = (a + b) / 2
        def fn(x, y, z): h = (x - c[0]) * u[0] + (y - c[1]) * u[1] + (z - c[2]) * u[2]; q = np.sqrt(np.maximum((x - c[0]) ** 2 + (y - c[1]) ** 2 + (z - c[2]) ** 2 - h * h, 0)) - r + rnd; e = np.abs(h) - l / 2 + rnd; return np.hypot(np.maximum(q, 0), np.maximum(e, 0)) + np.minimum(np.maximum(q, e), 0) - rnd
        s.ap(fn, np.minimum(a, b) - r, np.maximum(a, b) + r, col, k, **o)

    def grad(s, g, e): return np.stack([sample(s.D, g + np.eye(3)[i] * e) - sample(s.D, g - np.eye(3)[i] * e) for i in range(3)], 1) / (2 * e)
    def knead(s, amount):                      # the maker's hands: folds where it is cloth, thumb dents everywhere
        near = np.argwhere(np.abs(s.D) < 5 * s.step); t = tuple(near.T); p = near * s.step + s.lo; c = s.C[t][:, 4]
        q = p + .012 * np.stack([noise(p, 7, i) for i in range(3)], 1); folds = 1 - np.minimum(np.abs(noise(q, 6, 0, (.5, 1.3, .5))), 1.2) / .6
        s.D[t] -= (amount * (c * (folds * .0050 + noise(p, 4.5, 1) * .0030) + noise(p, 9, 2) * .0012)).astype(np.float32)
    def nets(s):                               # surface nets, then back onto the real surface
        D = s.D; I = D < 0; n = np.array(D.shape) - 1; cnt = np.zeros(n, np.int8)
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
    def bake(s, name, tris, knead=1., fine=None):      # fine: which points (n, 3) are worth most of the triangles
        t0 = time.time(); s.knead(knead); g, F = s.nets(); p = g * s.step + s.lo
        me = bpy.data.meshes.new(name); me.from_pydata(p.tolist(), [], F.tolist()); me.update(); o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, tris / (2 * len(F))); d.use_collapse_triangulate = True
        if fine:                               # weight 1 is simplified first, a low one last, and 0 would never be touched at all
            f = fine(p); vg = o.vertex_groups.new(name='w'); vg.add(np.flatnonzero(~f).tolist(), 1., 'REPLACE'); vg.add(np.flatnonzero(f).tolist(), .3, 'REPLACE'); d.vertex_group = 'w'; d.vertex_group_factor = FINE
        e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); v = np.array([q.co[:] for q in e.vertices]); T = np.array([t.vertices[:] for t in e.loop_triangles]); bpy.data.objects.remove(o)
        st = s.step; g = (v - s.lo) / st; N = s.grad(g, 1.8); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-6)
        # wash: dark in every dent and seam, near and far. dry brush: light on whatever sticks out. mottle: badly mixed clay
        w = s.wash; near = 1 - np.clip(sample(s.D, g + N * .018 * w / st) / (.018 * w), 0, 1); far = 1 - np.clip(sample(s.D, g + N * .05 * w / st) / (.05 * w), 0, 1); out = 1 - np.clip(-sample(s.D, g - N * .022 * w / st) / (.022 * w), 0, 1)
        shade = (1 - .50 * np.clip(near * 1.6, 0, 1)) * (1 - .45 * np.clip(far * 1.2, 0, 1)) * (1 + .75 * np.clip(out - .10, 0, 1)) * (1 + .09 * s.mottle * np.clip(noise(v, 5, 2), -2, 2))
        # the color of a face is the clay under its middle, so two clays meet at an edge and don't smear
        c = (v[T].mean(1) - s.lo) / st; G = s.grad(c, 1.); c = c - G / np.maximum((G ** 2).sum(1), (.3 * st) ** 2)[:, None] * np.clip(sample(s.D, c), -3 * st, 3 * st)[:, None]; C = sample(s.C, c); C[:, :3] *= (1 + .07 * s.mottle * np.clip(noise(v[T].mean(1), 14, 1), -2, 2))[:, None]
        side = np.sign((np.cross(v[T[:, 1]] - v[T[:, 0]], v[T[:, 2]] - v[T[:, 0]]) * N[T].mean(1)).sum())      # which way round the triangles go
        for q in s.turned: tv, tn, ts, tt, tc = turn(*q[:4], side, *q[4:]); T = np.vstack([T, tt + len(v)]); v = np.vstack([v, tv]); N = np.vstack([N, tn]); shade = np.concatenate([shade, ts]); C = np.vstack([C, tc])
        PARTS.append((name, v, N, shade, T, C))
        if fine: print('CLAY', name, 'fine part', int(fine(v[T].mean(1)).sum()), 'triangles')
        print('CLAY', name, s.D.shape, len(F) * 2, '->', len(T), f'{time.time() - t0:.1f} s', flush=True)
PARTS = []; FINE = 3.
def turn(at, axis, prof, col, side, first=HOLE, tone=(.55, .85, 1.30, 1.40, 1.15, .70), n=24):     # a rim turned on a lathe, exactly round, never simplified. prof: (radius, height along the axis) from the inside over the lip to the outside; first: the clay of its first strip
    at, w = np.array(at, float), np.array(axis, float); w /= np.linalg.norm(w); e = np.cross(w, (0, 1, 0)); e /= np.linalg.norm(e); f = np.cross(e, w); P = np.array(prof, float); m = len(P)
    d = np.diff(P, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); d = np.stack([-d[:, 1], d[:, 0]], 1); q = np.vstack([d[:1], d[:-1] + d[1:], d[-1:]]); q /= np.linalg.norm(q, axis=1, keepdims=True)
    v, N, sh, T, C = [], [], [], [], []
    for i in range(m):
        for j in range(n): a = 2 * math.pi * j / n; r = e * math.cos(a) + f * math.sin(a); v.append(at + r * P[i, 0] + w * P[i, 1]); N.append(r * q[i, 0] + w * q[i, 1]); sh.append(tone[i])
    v, N = np.array(v), np.array(N)
    for i in range(m - 1):
        for j in range(n):
            a, b = i * n + j, i * n + (j + 1) % n; c = first if i == 0 else col
            for t in ((a, b, b + n), (a, b + n, a + n)): g = np.cross(v[t[1]] - v[t[0]], v[t[2]] - v[t[0]]) @ N[list(t)].mean(0); T.append(t if g * side > 0 else t[::-1]); C.append([*rgb(c[0]), *c[1:]])
    return v, N, np.array(sh), np.array(T), np.array(C)

# ---------------------------------------------------------------- the soldier
def torso():                                   # origin at the waist, shoulders at (+-.215, .42), neck at .54
    b = Lump((-.36, -.09, -.27), (.36, .62, .32))
    b.ball((0, .06, 0), (.160, .15, .118), SUIT, .04); b.ball((0, .27, .004), (.196, .20, .136), SUIT, .05); b.tube([(-.170, .420, 0), (0, .452, .015), (.170, .420, 0)], [.074, .088, .074], SUIT, .05)
    b.ball((0, .47, .005), (.118, .058, .106), SUIT2, .025); b.ring((0, .497, .0), .083, .024, RUBBER, .010, (84, 0, 0), sx=1.08)      # the hood's collar
    b.box((.004, .285, -.128), (.128, .118, .026), PLATE, .008, (-3, 0, 1.5), rnd=.022); b.box((0, .405, -.112), (.086, .026, .022), PLATE, .006, (18, 0, -2), rnd=.016)     # chest plate, throat plate
    b.tube([(-.13, .312, -.158), (0, .300, -.166), (.13, .318, -.158)], .0055, HOLE, .004, op='cut'); b.box((.062, .345, -.158), (.040, .010, .012), TAPE, .003, (0, 0, 8), rnd=.004)          # a crack across it, a strip of old hazard tape
    for x, y in ((-.100, .375), (.106, .380), (-.104, .195), (.100, .190)): b.ball((x, y, -.152), .0115, STEEL, .003)
    for s in (-1, 1): b.tube([(s * .092, .475, .080), (s * .104, .497, .0), (s * .112, .455, -.085), (s * .118, .37, -.128)], .0175, STRAP, .005); b.tube([(s * .125, .20, -.120), (s * .172, .165, -.05), (s * .165, .16, .06)], .014, STRAP, .005)
    for x, w, h, t in ((-.098, .040, .050, 4), (-.008, .036, .044, -3), (.084, .042, .056, 2)):      # pouches, stuffed to different sizes
        b.box((x, .108, -.142), (w, h, .032), STRAP, .006, (4, 0, t), rnd=.016); b.box((x, .108 + h * .62, -.152), (w * 1.05, h * .36, .029), SUIT2, .003, (4, 0, t), rnd=.012)
    b.box((0, .27, .135), (.120, .15, .030), STRAP, .012, rnd=.02)                                    # the frame the tanks hang on
    for x, c, y0, y1, r in ((-.074, STEEL, .085, .425, .062), (.076, RUST, .105, .405, .058)):
        b.disc((x, y0, .205), (x, y1, .205), r, c, .006, .034); b.disc((x, y1 - .01, .205), (x, y1 + .036, .205), .021, RUBBER, .005); b.ring((x, y0 + .085, .205), r, .0095, STRAP, .003, (90, 0, 0)); b.ring((x, y1 - .085, .205), r, .0095, STRAP, .003, (90, 0, 0))
    b.hose([(.076, .435, .205), (.112, .505, .15), (.146, .520, .03), (.142, .455, -.09), (.082, .385, -.150)], .0185, RUBBER, 7); b.disc((.082, .388, -.135), (.076, .372, -.180), .028, STEEL, .004)
    b.ball((-.228, .447, .0), (.088, .056, .104), PLATE, .008, (0, 0, 24)); b.ball((-.268, .405, .0), (.052, .052, .088), PLATE, .010, (0, 0, 40))     # one shoulder is armored, the other lost its plate
    b.bake('TORSO', 900)

def pelvis():                                  # hips at (+-.095, -.04)
    b = Lump((-.30, -.20, -.24), (.30, .17, .26))
    b.ball((0, .025, 0), (.162, .115, .116), SUIT, .04); b.ball((0, -.075, 0), (.085, .070, .088), SUIT2, .04)
    for s in (-1, 1): b.ball((s * .082, -.045, .012), (.088, .092, .102), SUIT, .04)
    b.ring((0, .070, 0), .116, .023, STRAP, .006, (90, 0, 0), sx=1.40); b.box((.006, .070, -.138), (.036, .028, .012), STEEL, .003, (0, 0, 3), rnd=.008); b.box((.006, .070, -.150), (.020, .013, .008), HOLE, .002, rnd=.003, op='cut')
    b.box((-.118, .012, -.116), (.040, .046, .030), STRAP, .006, (0, 34, -4), rnd=.014); b.box((-.121, .040, -.121), (.042, .020, .030), SUIT2, .003, (0, 34, -4), rnd=.011)
    b.box((.192, -.022, .012), (.027, .075, .050), RUBBER, .006, (0, 0, 6), rnd=.018); b.box((.186, .046, .012), (.031, .020, .054), STRAP, .004, (0, 0, 6), rnd=.010)        # holster
    b.ball((-.182, -.002, .052), (.044, .060, .054), RUST, .006); b.disc((-.182, .050, .052), (-.182, .076, .052), .016, RUBBER, .003)                  # canteen
    b.box((.045, .010, .138), (.052, .044, .032), SUIT2, .006, (0, 0, -5), rnd=.018)
    b.bake('PELVIS', 380)

def head():                                    # origin at the neck, the lamps are built in the game at (+-.041, .118, -.17)
    b = Lump((-.21, -.10, -.27), (.21, .34, .24), .0034)
    b.tube([(0, -.05, .02), (0, .08, .01)], .066, SUIT2, .02)
    b.ball((0, .142, .028), (.121, .134, .134), SUIT, .03); b.ball((0, .005, .030), (.128, .062, .122), SUIT, .035); b.tube([(.004, .225, .06), (.012, .238, .115), (.020, .205, .158)], [.062, .050, .028], SUIT, .03)      # the hood, slumped back to a point
    b.ball((0, .108, -.128), (.084, .100, .062), HOLE, .010, op='cut')
    b.ring((0, .112, -.092), .098, .0195, SUIT, .010, (-6, 0, 0), sx=.93); b.ring((0, .112, -.106), .090, .0060, SUIT2, .003, (-6, 0, 0), sx=.93)       # its rolled rim
    # the mask: one smooth rubber face, cheeks drawn in to a chin and a muzzle that carries the valve
    b.ball((0, .118, -.078), (.083, .086, .066), RUBBER, .010); b.ball((0, .062, -.092), (.062, .056, .062), RUBBER, .030); b.tube([(0, .078, -.120), (0, .056, -.158)], [.046, .036], RUBBER, .026)
    b.tube([(0, .182, -.112), (0, .160, -.140), (0, .118, -.150), (0, .084, -.158)], [.0095, .0095, .0080, .0150], RUBBER, .012)       # a seam down the forehead into the bridge of the nose
    a = np.array((0, .050, -.150)); u = np.array((0, -.20, -.98)); u /= np.linalg.norm(u); deg = (math.degrees(math.asin(.20)), 0, 0)      # the valve, looking a little down
    b.turned.append((a, u, [(.0218, .024), (.0225, .037), (.0245, .0410), (.0290, .0415), (.0328, .0380), (.0335, .026)], STEEL))
    b.disc(a, a + u * .035, .0320, STEEL, .004, .005); b.disc(a + u * .028, a + u * .060, .0262, HOLE, .002, .003, op='cut'); b.disc(a + u * .020, a + u * .037, .0115, STEEL, .002, .004); b.ring(a + u * .012, .0335, .0045, RUBBER, .003, deg)
    c = np.array((.040, .048, -.118)); w = np.array((.80, -.36, -.48)); w /= np.linalg.norm(w)                            # the filter, a fat can screwed on one side
    b.disc(c - w * .01, c + w * .030, .033, RUBBER, .006, .006); b.turned.append((c, w, [(.0340, .073), (.0350, .0880), (.0378, .0920), (.0430, .0920), (.0472, .0875), (.0478, .072)], PLATE)); b.disc(c + w * .024, c + w * .084, .0465, PLATE, .003, .006); b.turned.append((c, w, [(.0455, .0630), (.0490, .0620), (.0496, .0540), (.0490, .0460), (.0455, .0450)], TAPE, TAPE, (.7, 1.2, 1.1, 1.1, .6))); b.disc(c + w * .077, c + w * .110, .0390, HOLE, .002, .003, op='cut'); b.disc(c + w * .070, c + w * .084, .0150, STEEL, .002, .004)
    e = np.array((-.040, .052, -.122)); w = np.array((-.74, -.30, -.60)); w /= np.linalg.norm(w); b.disc(e - w * .01, e + w * .026, .0300, RUBBER, .006, .006); b.turned.append((e, w, [(.0004, .0350), (.0130, .0345), (.0150, .0375), (.0215, .0365), (.0250, .0320), (.0256, .0180)], STEEL, STEEL, (.85, .70, 1.15, 1.25, 1.05, .60)))       # and a blank cap on the other
    for s in (-1, 1):
        b.disc((s * .040, .118, -.105), (s * .042, .118, -.160), .0385, RUBBER, .008, .006); b.turned.append(((s * .042, .118, 0), (0, 0, -1), [(.0275, .158), (.0318, .1700), (.0335, .1745), (.0372, .1755), (.0402, .1720), (.0406, .145)], ('#292a28', .60, .2, .35))); b.disc((s * .042, .118, -.150), (s * .042, .118, -.195), .0345, HOLE, .001, .002, op='cut')      # eyepieces, each lens held by a steel ring
        b.tube([(s * .004, .146, -.148), (s * .040, .163, -.149), (s * .068, .164, -.134), (s * .082, .152, -.108)], [.0100, .0105, .0105, .0090], RUBBER, .012)    # a heavy brow that scowls, low over the inner corners
        for y, z in ((.142, -.088), (.082, -.080)): b.tube([(s * .066, y, z - .010), (s * .078, y + .002, z + .004)], .0080, STRAP, .003)      # its straps, going back under the hood
    b.bake('HEAD', 3000, .3, lambda p: (p[:, 2] < -.100) & (np.abs(p[:, 0]) < .13) & (p[:, 1] < .20))

def arms():
    b = Lump((-.12, -.36, -.12), (.13, .10, .12))
    b.ball((0, -.004, 0), (.074, .072, .076), SUIT, .02); b.tube([(0, 0, 0), (.006, -.14, .003), (0, -.28, 0)], [.068, .061, .049], SUIT, .02); b.ball((0, -.280, .006), (.053, .050, .055), SUIT2, .02)
    for y in (-.205, -.232): b.tube([(-.045, y, -.045), (0, y - .008, -.062), (.045, y, -.045)], .006, None, .012, op='cut')        # the crook of the elbow
    b.band(-.150, -.112, .0065, TAPE); b.box((.062, -.060, .0), (.013, .040, .042), SUIT2, .006, (0, 0, 5), rnd=.010)
    b.bake('UARM', 230)
    b = Lump((-.12, -.33, -.12), (.13, .08, .12))
    b.tube([(0, 0, .004), (.002, -.10, 0), (0, -.255, 0)], [.050, .054, .038], SUIT, .02); b.tube([(0, -.150, 0), (0, -.235, 0)], [.049, .053], GLOVE, .006); b.band(-.164, -.138, .0065, TAPE); b.band(-.246, -.226, .0060, GLOVE)      # gauntlet, taped shut over the sleeve
    b.box((.047, -.080, -.012), (.014, .062, .036), PLATE, .006, (0, 14, -2), rnd=.011)
    b.bake('LARM', 220)
    for fist in (1, 0):                        # origin at the wrist, the thumb is forward (-z), the palm faces -x
        b = Lump((-.11, -.24, -.10), (.09, .05, .10), .0028); G = GLOVE
        b.tube([(0, .02, 0), (0, -.03, 0)], [.037, .033], G, .01); b.box((.006, -.064, .002), (.0215, .042, .043), G, .012, rnd=.017); b.box((.027, -.070, .002), (.008, .026, .032), PLATE, .004, rnd=.007)
        for i in range(4):
            z = -.031 + .0215 * i; l = (.95, 1.05, 1, .85)[i]
            if fist: b.tube([(.010, -.092, z), (.000, -.116, z), (-.030, -.121 * l, z), (-.053, -.100, z), (-.047, -.072, z)], [.0140, .0142, .0135, .0130, .0115], G, .0032)
            else: b.tube([(.006, -.090, z), (.004, -.090 - .038 * l, z * 1.12), (-.010, -.090 - .068 * l, z * 1.16), (-.030, -.090 - .088 * l, z * 1.12)], [.0140, .0132, .0122, .0100], G, .0040)
        if fist: b.tube([(.000, -.030, -.034), (-.028, -.046, -.054), (-.056, -.080, -.045)], [.0165, .0150, .0125], G, .006)
        else: b.tube([(-.002, -.030, -.034), (-.022, -.062, -.062), (-.034, -.098, -.068)], [.0165, .0145, .0110], G, .008)
        b.bake('FIST' if fist else 'PALM', 280, .5)

def legs():
    b = Lump((-.14, -.52, -.15), (.15, .10, .15))
    b.ball((0, -.010, .004), (.094, .090, .104), SUIT, .03); b.tube([(0, 0, 0), (.004, -.20, .004), (0, -.43, 0)], [.092, .079, .061], SUIT, .02); b.ball((0, -.428, .004), (.064, .058, .066), SUIT2, .02)
    b.box((.004, -.195, -.078), (.056, .098, .017), PLATE, .008, (-3, 0, 2), rnd=.014); b.tube([(-.04, -.235, -.094), (.05, -.225, -.094)], .005, HOLE, .003, op='cut'); b.band(-.305, -.280, .0065, STRAP); b.band(-.112, -.092, .0055, STRAP)
    b.box((.083, -.215, .018), (.018, .056, .046), SUIT2, .006, (0, 0, 4), rnd=.013); b.box((.088, -.172, .018), (.018, .017, .049), SUIT, .003, (0, 0, 4), rnd=.009)
    b.bake('THIGH', 280)
    b = Lump((-.13, -.51, -.15), (.13, .11, .14))
    b.tube([(0, 0, .004), (.002, -.13, .014), (0, -.29, .004), (0, -.44, 0)], [.060, .067, .056, .047], SUIT, .02); b.ball((0, -.262, .002), (.070, .040, .072), SUIT2, .02)     # trousers bunched up over the boot
    b.ball((0, .006, -.050), (.060, .074, .036), PLATE, .008); b.box((0, -.088, -.064), (.040, .044, .013), PLATE, .006, (4, 0, 0), rnd=.011); b.band(-.026, -.006, .0060, STRAP)
    b.tube([(0, -.300, .002), (0, -.44, 0)], [.061, .055], BOOT, .006); b.ring((0, -.300, .002), .059, .011, BOOT, .004, (90, 0, 0)); b.band(-.385, -.362, .0060, STRAP); b.box((.060, -.373, -.006), (.009, .015, .014), STEEL, .002, rnd=.004)
    b.bake('SHIN', 260)
    b = Lump((-.10, -.11, -.23), (.10, .08, .12), .0036)       # origin at the ankle, the sole at -.075
    b.tube([(0, .02, .002), (0, -.02, .004)], [.054, .053], BOOT, .01); b.tube([(0, -.028, .030), (.002, -.026, -.050), (.004, -.032, -.125)], [.049, .049, .043], BOOT, .02); b.ball((0, .000, -.030), (.045, .036, .050), BOOT, .02)
    foot = curve([(0, 0, .042), (.004, 0, -.030), (.006, 0, -.128)], 8); R = np.interp(np.linspace(0, 2, len(foot)), range(3), [.050, .046, .055])
    def slab(lo, hi):
        def fn(x, y, z): y = y - 1.1 * np.maximum(-z - .10, 0) ** 2 * 4; a = polydist(x, y * 0, z, foot, R) + .006; e = np.abs(y - (lo + hi) / 2) - (hi - lo) / 2 + .006; return np.hypot(np.maximum(a, 0), np.maximum(e, 0)) + np.minimum(np.maximum(a, e), 0) - .006
        return fn
    b.ap(lambda x, y, z: y + .056, (-.09, -.12, -.22), (.09, -.056, .11), None, .003, op='cut'); b.ap(slab(-.075, -.050), (-.08, -.08, -.20), (.08, -.02, .10), SOLE, .003); b.box((0, -.066, -.004), (.08, .012, .010), None, .003, rnd=.003, op='cut')
    b.ball((.004, -.034, -.142), (.052, .030, .040), PLATE, .004)                                       # steel toe
    for z, y in ((-.052, .012), (-.076, .004)): b.tube([(-.034, y - .012, z), (0, y + .004, z - .004), (.034, y - .012, z)], .0052, STRAP, .002)
    b.bake('BOOT', 260, .6)

def coat():                                    # what's left of a long coat: one half of its tail. Hinge at the origin, the middle of the back is x = 0, it wraps forward around the hip
    b = Lump((-.05, -.56, -.20), (.24, .06, .10), .0040)
    def sheet(x, y, z):
        low = np.clip(-y / .45, 0, 1); f = .003 + .016 * low; bow = -.13 * np.clip(x / .17, 0, 1.3) ** 2.2; a = np.abs(z - bow - f * np.sin(x * 44 + 2.5 * low) - .012 * low) * .62 - .0085
        hem = -.42 + .055 * np.sin(x * 47 + 1) + .035 * np.sin(x * 113) + .30 * np.clip(x - .06, 0, 1); return np.maximum.reduce([a, -.012 - x, x - .182 - .02 * low, hem - y, y - .015])
    b.ap(sheet, (-.03, -.54, -.19), (.22, .03, .09), RAG, .003)
    for p, r in (((.055, -.300, .02), (.016, .034, .2)), ((.128, -.215, -.05), (.012, .022, .2))): b.ball(p, r, None, .004, op='cut')      # torn
    b.bake('CLOAK', 240, .22)

def sleeves():                                 # first person: the hand at the origin, the forearm runs back along +z
    G = GLOVE
    def sleeve(b, w):
        b.tube([w, (.004, -.012, .115), (0, -.012, .150)], [.034, .038, .044], G, .008); b.tube([(.002, -.012, .135), (0, -.012, .215)], [.046, .055], G, .006); b.tube([(0, -.012, .200), (0, -.013, .32), (0, -.014, .46)], [.049, .060, .070], SUIT, .008)
        b.disc((0, -.012, .196), (0, -.012, .222), .0585, TAPE, .003, .007); b.box((.0, .046, .300), (.034, .012, .052), PLATE, .006, (-4, 0, 3), rnd=.010)
    b = Lump((-.10, -.12, -.10), (.11, .09, .47), .0036)       # a fist around an upright grip
    b.box((.029, -.005, .016), (.0165, .042, .036), G, .012, rnd=.014); b.box((.046, -.002, .004), (.007, .030, .024), PLATE, .004, rnd=.006)
    for i in range(4): y = .029 - .0215 * i; b.tube([(.034, y, -.004), (.026, y, -.027), (.000, y, -.0325), (-.024, y, -.024), (-.0305, y, -.002), (-.0270, y, .010)], [.0140, .0142, .0135, .0130, .0116, .0105], G, .0030)
    b.tube([(.018, .024, .034), (.012, .000, .036), (.016, -.026, .034)], [.0165, .0180, .0165], G, .010)      # the heel of the hand, against what it holds
    b.tube([(.018, .034, .034), (-.012, .040, .032), (-.031, .041, .006), (-.0280, .040, -.022)], [.0170, .0150, .0130, .0115], G, .006); b.tube([(.024, -.006, .040), (.014, -.010, .075)], [.036, .034], G, .012); sleeve(b, (.014, -.010, .070)); b.bake('VARM', 620, .5)
    # the hands that hold guns are in clay_weapons.py, sculpted around the grip they hold

# ---------------------------------------------------------------- out: positions in 1/10000 m, corner colors come from face color * the shade of its corners
def write(file, pre):                          # everything in PARTS, as src/<file>.inc with arrays called <pre>_V, _T and _PART
    V_, T_, H_, at = [], [], [], [0, 0]
    for name, v, n, sh, T, C in PARTS:
        H_.append(f'    {{ M_{name}, {at[0]}, {at[1]}, {len(T)} }},'); at[0] += len(v); at[1] += len(T)
        V_ += [','.join(map(str, (*np.rint(p * 10000).astype(int), *np.rint(q * 127).astype(int), int(np.clip(s * 128, 8, 255))))) for p, q, s in zip(v, n, sh)]
        T_ += [','.join(map(str, (*t, *np.clip(np.rint(c[:3] * 255), 0, 255).astype(int), int(np.clip(c[5] * 250, 0, 255)), 104 if c[3] > 1.01 else int(np.clip(c[3] * 100, 0, 100))))) for t, c in zip(T, C)]
    def rows(a, k): return ',\n'.join(','.join(a[i:i + k]) for i in range(0, len(a), k))
    with open(os.path.join(ROOT, 'src', file + '.inc'), 'w', newline='\n') as f:
        f.write(f'// made by tools/{file}.py, do not edit. Vertices: x y z (1/10000 m), normal, shade (128 = 1). Triangles: three corners, r g b, heat, shine (0..100, 104: smooth leather)\n')
        f.write(f'static const short {pre}_V[][7] = {{\n' + rows(['{' + a + '}' for a in V_], 8) + f'\n}};\nstatic const unsigned short {pre}_T[][8] = {{\n' + rows(['{' + a + '}' for a in T_], 8) + '\n};\n')
        f.write(f'static const int {pre}_PART[][4] = {{   // mesh, first vertex, first triangle, triangles\n' + '\n'.join(H_) + '\n};\n')
    print('CLAY WRITTEN', file, at[0], 'vertices', at[1], 'triangles', flush=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
if __name__ == '__main__':                     # clay_weapons.py borrows everything above
    for f in (torso, pelvis, head, arms, legs, coat, sleeves): f()
    write('clay_soldier', 'CLAY')
