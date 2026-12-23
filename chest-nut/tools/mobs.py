# The monsters of the left column, run by render.py ("-- mobs" draws all, "-- mob_ghoul mob_troll" just those).
# They are sculpted, not assembled: every monster is a lump of clay (a distance field on a grid) that balls, tubes and plates
# are pressed onto and dug out of, with soft seams. The finished lump gets its skin (fur, bark, bandages, warts), a dark wash
# in the dents and a dry brush over the edges, like a painted miniature.
# Measures: the floor is y 0, x -1.4 to 1.4, y up to about 2.8, z toward the viewer. 1 unit = 32 px. Helpers start with Z.
import time as Ztime
Zstep = .018; Zlo = np.array([-1.5, -.34, -1.0]); Zhi = np.array([1.5, 3.05, 1.12])
ZD = ZC = None; ZM = Matrix.Identity(4); ZGLOW = []; ZCACHE = {}
_a = np.random.default_rng(5); _f3 = np.fft.fftfreq(64) * 64; _q = np.sqrt(_f3[:, None, None] ** 2 + _f3[None, :, None] ** 2 + _f3[None, None] ** 2)
ZN = []
for _i in range(3): _s = np.real(np.fft.ifftn(np.fft.fftn(_a.standard_normal((64, 64, 64))) * np.where(_q < 2, 0, 1 / np.maximum(_q, 1) ** 1.6))); ZN.append((_s / _s.std()).astype(np.float32))
def Zsample(V, p):                                     # trilinear, p in grid steps
    p = np.clip(p, 0, np.array(V.shape[:3]) - 1.001); i = p.astype(int); f = (p - i).astype(np.float32); out = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                w = (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2]); g = V[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c]; out = out + (g * w if g.ndim == 1 else g * w[:, None])
    return out
def Znoise(p, s=1, k=0, one=(1, 1, 1)):                # about -2 to 2, one lump is about 1 / s long
    q = np.mod(p * np.array(one) * s * 8 + 3.7, 64); i = q.astype(int); f = (q - i).astype(np.float32); V = ZN[k]; out = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): out = out + V[(i[:, 0] + a) % 64, (i[:, 1] + b) % 64, (i[:, 2] + c) % 64] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
    return out
def Zcol(h): return lin(h)[:3]
# op: add, cut (dig out), paint (color only). k = how soft the seam is. wet 0..1 shines, skin 0..1 = how much of the monster's own skin it gets
def Zap(fn, lo, hi, col, k=.06, op='add', wet=0, skin=1, M=None):
    m = np.array(ZM @ M if M is not None else ZM); s = abs(np.linalg.det(m[:3, :3])) ** (1 / 3); L = np.linalg.inv(m)
    c = np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)], float) @ m[:3, :3].T + m[:3, 3]
    pad = k + .13; n = np.array(ZD.shape); a = np.clip(np.floor((c.min(0) - pad - Zlo) / Zstep).astype(int), 0, n); b = np.clip(np.ceil((c.max(0) + pad - Zlo) / Zstep).astype(int), 0, n)
    if (b <= a).any(): return
    x, y, z = [(Zlo[i] + Zstep * np.arange(a[i], b[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
    p = [L[i, 0] * x + L[i, 1] * y + L[i, 2] * z + L[i, 3] for i in range(3)]; p = [q.astype(np.float32) for q in np.broadcast_arrays(*p)]
    d = (fn(*p) * s).astype(np.float32); S = tuple(slice(a[i], b[i]) for i in range(3)); D = ZD[S]; ck = max(k * .35, .02)
    if op == 'add': h = np.clip(.5 + .5 * (D - d) / k, 0, 1); w = np.clip(.5 + .5 * (D - d) / ck, 0, 1); ZD[S] = D * (1 - h) + d * h - k * h * (1 - h)
    elif op == 'cut': h = np.clip(.5 - .5 * (D + d) / k, 0, 1); w = np.clip(.5 - .5 * (D + d) / ck, 0, 1); ZD[S] = D * (1 - h) - d * h + k * h * (1 - h)
    else: w = np.clip(.5 - d / k, 0, 1)
    if col: v = np.array([*Zcol(col), wet, skin], np.float32); w = w[..., None]; ZC[S] = ZC[S] * (1 - w) + v * w
def ZE(rx=0, ry=0, rz=0): return Rot(ry, 'Y') @ Rot(rx, 'X') @ Rot(rz, 'Z')
def Zb(p, r, col, k=.08, rot=(0, 0, 0), **o):          # ellipsoid
    r = np.array(r if np.ndim(r) else (r, r, r), float)
    def fn(x, y, z): a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2); return a * (a - 1) / np.maximum(b, 1e-6)
    Zap(fn, -r, r, col, k, M=At(*p) @ ZE(*rot), **o)
def Zcurve(P, n=5):                                    # smooth through all points
    P = np.array(P, float)
    if len(P) < 3: return P
    Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        for t in np.arange(n) / n: a, b, c, d = Q[i - 1:i + 3]; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [P[-1]])
def Zt(P, r, col, k=.08, n=5, flat=1, **o):            # a tube through the points; r: one radius, or one for each point. flat < 1 squashes it in z
    P = np.array(P, float); r = np.broadcast_to(np.array(r, float), len(P)) if np.ndim(r) == 0 else np.array(r, float)
    Q = Zcurve(P, n); R = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); m = R.max()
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
def Zr(p, R, r, col, k=.04, rot=(0, 0, 0), sy=1, **o):          # ring facing z
    def fn(x, y, z): return np.sqrt((np.hypot(x, y / sy) - R) ** 2 + z ** 2) - r
    e = np.array((R + r, (R + r) * max(sy, 1), r)); Zap(fn, -e, e, col, k, M=At(*p) @ ZE(*rot), **o)
def Zp(pts, t, col, at=(0, 0, 0), rot=(0, 0, 0), k=.03, rnd=.015, bow=None, **o):      # flat plate from an outline; bow(x, y) lifts it in z; t may be a function, too
    P = np.array(pts if tuple(pts[0]) != tuple(pts[-1]) else pts[:-1], float)
    def fn(x, y, z):
        d = np.full(x.shape, 9e9, np.float32); s = np.ones(x.shape, np.float32); j = len(P) - 1
        for i in range(len(P)):
            ex, ey = P[j] - P[i]; wx, wy = x - P[i][0], y - P[i][1]; q = np.clip((wx * ex + wy * ey) / (ex * ex + ey * ey), 0, 1); d = np.minimum(d, (wx - ex * q) ** 2 + (wy - ey * q) ** 2)
            c = np.stack([y >= P[i][1], y < P[j][1], ex * wy > ey * wx]); s = np.where(c.all(0) | ~c.any(0), -s, s); j = i
        d = np.sqrt(d) * s + rnd; e = np.abs(z - (bow(x, y) if bow else 0)) - (t(x, y) if callable(t) else t) + rnd
        return np.hypot(np.maximum(d, 0), np.maximum(e, 0)) + np.minimum(np.maximum(d, e), 0) - rnd
    m = .5 if bow else .15; Zap(fn, (*P.min(0), -m), (*P.max(0), m), col, k, M=At(*at) @ ZE(*rot), **o)
def Zcloth(rows, col, at=(0, 0, 0), folds=9, amp=.09, jag=.15, k=.05, seed=0, rot=(0, 0, 0), **o):   # a hanging skirt or robe: rows of (y, half width, half depth) from the top down
    R = np.array(rows, float)[::-1]; y0, y1 = R[0, 0], R[-1, 0]
    def fn(x, y, z):
        rx, rz = np.interp(y, R[:, 0], R[:, 1]), np.interp(y, R[:, 0], R[:, 2]); a = np.arctan2(z / rz, x / rx); low = np.clip((y1 - y) / (y1 - y0), 0, 1)
        f = np.sin(a * folds + seed + .7 * np.sin(a * 2 + seed) + y * .8) * .6 + np.sin(a * folds * 1.7 + seed * 2.3) * .4
        d = (np.hypot(x / rx, z / rz) - 1 - amp * f * (.25 + low)) * np.minimum(rx, rz) * .75
        return np.maximum(d, np.maximum(y0 + jag * (.5 + .5 * np.sin(a * folds * .9 + seed * 3) * np.cos(a * 5 + seed)) - y, y - y1))
    w = R[:, 1].max() * 1.25; e = R[:, 2].max() * 1.25; Zap(fn, (-w, y0, -e), (w, y1, e), col, k, M=At(*at) @ ZE(*rot), **o)
def Zin(p, f, turn=0, nod=0, tilt=0, s=1):             # build f in a corner of its own, a head for example
    global ZM
    old = ZM; ZM = old @ At(*p) @ ZE(nod, turn, tilt) @ Matrix.Scale(s, 4); f(); ZM = old
def Zglow(p, r, mat='eye'): v = ZM @ Vector(p); ZGLOW.append((v[0], v[1], v[2], r * ZM.to_scale()[0], mat))
ZPUTS = []
def Zput(f): ZPUTS.append((ZM.copy(), f))              # something ready-made that isn't clay, a skull() for example
def Zeye(p, r=.075, mat='eye', hole=1.7): Zb(p, r * hole, '#0c0608', .04, op='cut', skin=0); Zglow((p[0], p[1], p[2] - r * .7), r, mat)      # a hole with something burning in it
def Zteeth(P, n, size, col='#e6d9ae', way=-1, r=.035, lean=0, z=0, seed=1, jit=.3):         # pointed teeth along a line, way: up or down
    P = Zcurve(P, 6); q = random.Random(seed); t = np.linspace(0, len(P) - 1, n)
    for i in t:
        a = np.array([np.interp(i, range(len(P)), P[:, j]) for j in range(3)]); l = size * (1 + q.uniform(-jit, jit)); u = (i / (len(P) - 1) - .5) * lean
        Zt([a - (0, way * .03, 0), a + (u + q.uniform(-.02, .02), way * l, z)], [r, .006], col, .012, skin=0, wet=.35)
def Zhand(p, aim, up, size, col, claw='#d8c898', spread=1, curl=.5, n=4, thumb=1, k=.05, long=1, **o):         # p = wrist, up = back of the hand
    p, aim, up = (np.array(v, float) for v in (p, aim, up)); aim /= np.linalg.norm(aim)
    if aim[2] > .75 and up[1] > .7 and .8 < curl < 1.05: aim, up, curl = np.array((aim[0] * .8, -.62, .72)), np.array((0, .8, .6)), .4      # stretched out at the viewer it hangs down, or there'd be nothing but fingertips to see
    aim /= np.linalg.norm(aim); up -= aim * (up @ aim); up /= np.linalg.norm(up); side = np.cross(up, aim); s = size      # thumb 1: his right hand (left in the picture), -1: his left. With the back of the hand up it points inward
    Zt([p, p + aim * .16 * s], [.11 * s, .15 * s], col, k, **o)
    for i in range(n + (thumb != 0)):
        u = i - (n - 1) / 2 if i < n else thumb * (n / 2 + .35); l = (1 - .1 * abs(u) if i < n else .55) * long; b = p + aim * (.2 if i < n else .04) * s + side * u * .085 * s
        a1 = aim + side * u * .22 * spread * (1 if i < n else 1.25); a1 /= np.linalg.norm(a1); m = b + a1 * .2 * l * s + up * .03 * s; e = m + (a1 - up * curl) * .17 * l * s; c = e + (a1 * .6 - up * (curl + .35)) * .2 * s
        Zt([b, m, e] if i < n else [p + aim * .1 * s, b, m, e], [.062 * s, .058 * s, .05 * s] if i < n else [.08 * s, .07 * s, .06 * s, .05 * s], col, .03, 3, **o); Zt([e - (c - e) * .15, e + (c - e) * .5 + up * .02 * s, c], [.045 * s, .035 * s, .006], claw, .012, 3, skin=0, wet=.4)
def Zfist(col, dark, thumb=1, s=1, **o):               # a fat fist closed around a handle that runs along y through 0, fingers toward the viewer
    Zb((0, 0, -.05 * s), (.19 * s, .27 * s, .15 * s), dark, .04, **o)
    for i in range(4): y, w = (i - 1.5) * .128 * s, (1, 1.06, 1.03, .92)[i] * s; Zt([(-thumb * .17 * w, y, -.04 * s), (-thumb * .17 * w, y, .11 * s), (-thumb * .02, y, .19 * w), (thumb * .12 * w, y, .13 * s)], [.066 * w, .07 * w, .066 * w, .056 * w], col, .012, 4, **o)
    Zt([(thumb * .15 * s, .02 * s, -.02 * s), (thumb * .2 * s, .16 * s, .1 * s), (thumb * .06 * s, .27 * s, .17 * s)], [.08 * s, .075 * s, .06 * s], col, .015, 4, **o)
def Zclench(col, dark, thumb=1, s=1, **o):             # an empty fist from the front, the arm comes from above: back of the hand, four knuckles, fingers tucked under, thumb across them
    Zb((0, .13 * s, -.1 * s), (.27 * s, .2 * s, .2 * s), col, .06, **o); Zb((0, -.06 * s, -.02 * s), (.24 * s, .15 * s, .14 * s), dark, .02, **o)
    for i in range(4):
        x, h = (i - 1.5) * .137 * s, (.0, .035, .03, -.01)[i if thumb < 0 else 3 - i] * s; Zt([(x, .1 * s + h, .06 * s), (x * 1.02, -.07 * s, .15 * s), (x * .94, -.17 * s, .03 * s)], [.08 * s, .074 * s, .066 * s], col, .012, 4, **o); Zb((x, .1 * s + h, .1 * s), (.08 * s, .072 * s, .07 * s), col, .025, **o)
    Zt([(thumb * .27 * s, .06 * s, -.04 * s), (thumb * .28 * s, -.09 * s, .12 * s), (thumb * .03 * s, -.13 * s, .24 * s)], [.085 * s, .08 * s, .06 * s], col, .012, 5, **o)
def Zfoot(p, aim, size, col, claw='#d8c898', n=3, **o):          # p = ankle
    p, aim = np.array(p, float), np.array(aim, float); aim[1] = 0; aim /= np.linalg.norm(aim); side = np.array([aim[2], 0, -aim[0]]); s = size; g = np.array((p[0], 0, p[2]))
    Zt([p, g + aim * .1 * s + (0, .1 * s, 0), g + aim * .3 * s + (0, .08 * s, 0)], [.13 * s, .14 * s, .12 * s], col, .06, **o)
    for i in range(n): u = i - (n - 1) / 2; a = aim + side * u * .35; b = g + aim * .26 * s + side * u * .12 * s + (0, .07 * s, 0); e = b + a * .2 * s; Zt([b, e], [.085 * s, .07 * s], col, .03, **o); Zt([e + (0, .01, 0), e + a * .1 * s + (0, .02, 0), e + a * .2 * s - (0, .05 * s, 0)], [.05 * s, .035 * s, .006], claw, .012, 3, skin=0, wet=.4)
def Zhorn(P, r, col='#b09a78', rings=0, **o): Zt(P, np.linspace(r, .012, len(P)), col, .03, 6, skin=.15, wet=.25, **o)

# skins: (points, normals) -> how far the clay is pushed out
def Zlumpy(p, n): return Znoise(p, .7) * .012 + Znoise(p, 2.2, 1) * .005
def Zfur(p, n): return np.abs(Znoise(p + .05 * Znoise(p, .6, 2)[:, None], 1.9, 0, (1, .22, 1))) * .05 - .03 + Znoise(p, .5, 1) * .01
def Zwarts(p, n): return np.clip(Znoise(p, 1.1, 1) - .9, 0, 1) * .06 + Znoise(p, .7) * .015
def Zbark(p, n): return -np.exp(-(Znoise(p, 1.0, 0, (1, .18, 1)) / .3) ** 2) * .06 + Znoise(p, 1.6, 1, (1, .4, 1)) * .012
def Zwrap(p, n): w = p[:, 1] * 8.5 + p[:, 0] * 2.2 * np.sin(p[:, 1] * 3) + Znoise(p, .35) * .7; f = w - np.floor(w); return f * .05 - .02 - .035 * (f < .14) + Znoise(p, 2.5, 1) * .004
def Zscaly(p, n):
    u = p[:, 0] * 8.5 + p[:, 2] * 5; v = p[:, 1] * 8.5; r = np.floor(v); a = (u + .5 * (r % 2)) % 1 - .5; b = v - r; return np.clip(1 - (a * a * 2.6 + (1 - b) ** 2 * .9), 0, 1) * .045 - .02 + Znoise(p, .7) * .008

def Zbase(kind='stone', seed=1):                       # the slab they stand on, always as wide as the column
    c, c2 = {'stone': ('#857c76', '#5f5854'), 'dirt': ('#6b4f38', '#4c3828'), 'moss': ('#6c7058', '#566238'), 'gore': ('#7a6660', '#682026'), 'ash': ('#6c686c', '#4c484e'), 'mud': ('#5e4a34', '#3f3a24')}[kind]; q = random.Random(seed)
    xs = [-1.4, q.uniform(-.75, -.35), q.uniform(.3, .75), 1.4]
    for a, b in zip(xs, xs[1:]): Zx(((a + b) / 2, -.13 + q.uniform(-.015, .01), 0), ((b - a) / 2 - .012, .13, .72 + q.uniform(-.03, .03)), c, .012, rnd=.045)
    for i in range(9): x, z, r = q.uniform(-1.3, 1.3), q.uniform(.1, .66), q.uniform(.05, .12); Zb((x, .0, z), (r * 1.5, r * .5, r), c2, .05)
def Zslabskin(p): return np.clip(1 - (p[:, 1] - .0) / .03, 0, 1)

def Zmesh():                                           # surface nets
    D = ZD; I = D < 0; n = np.array(D.shape) - 1; cnt = np.zeros(n, np.int8)
    for q in range(8): a, b, c = q & 1, q >> 1 & 1, q >> 2 & 1; cnt += I[a:n[0] + a, b:n[1] + b, c:n[2] + c]
    act = (cnt > 0) & (cnt < 8); ids = np.argwhere(act); num = np.full(n, -1, np.int32); num[act] = np.arange(len(ids)); acc = np.zeros((len(ids), 3)); m = np.zeros(len(ids))
    for ax in range(3):
        for q in range(4):
            o = np.zeros(3, int); u, v = [i for i in range(3) if i != ax]; o[u], o[v] = q & 1, q >> 1; e = o.copy(); e[ax] = 1; a, b = ids + o, ids + e; da, db = D[tuple(a.T)], D[tuple(b.T)]; x = (da < 0) != (db < 0)
            t = da[x] / (da[x] - db[x]); g = np.tile(o.astype(float), (len(t), 1)); g[:, ax] = t; acc[x] += g; m[x] += 1
    v = ids + acc / m[:, None]; faces = []
    for ax in range(3):
        u, w = (ax + 1) % 3, (ax + 2) % 3; A = np.moveaxis(I, ax, 0); e = np.argwhere(np.moveaxis(A[:-1] != A[1:], 0, ax)); e = e[(e[:, u] > 0) & (e[:, w] > 0) & (e[:, u] < n[u]) & (e[:, w] < n[w])]
        off = lambda du, dw: (lambda c: (c.__setitem__((slice(None), u), c[:, u] - du), c.__setitem__((slice(None), w), c[:, w] - dw), num[tuple(c.T)])[2])(e.copy())
        f = np.stack([off(1, 1), off(0, 1), off(0, 0), off(1, 0)], 1); fl = ~I[tuple(e.T)]; f[fl] = f[fl][:, ::-1]; faces.append(f)
    return v, np.vstack(faces)
def Zclay():                                           # what everything is made of
    if 'zclay' in bpy.data.materials: return bpy.data.materials['zclay']
    m = bpy.data.materials.new('zclay'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    c = N.new('ShaderNodeAttribute'); c.attribute_name = 'Col'; geo = N.new('ShaderNodeTexCoord'); t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 7; t.inputs['Detail'].default_value = 6; L.new(geo.outputs['Object'], t.inputs['Vector'])
    ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .5; ao.samples = 8; g = N.new('ShaderNodeValToRGB'); g.color_ramp.elements[0].position = .18; g.color_ramp.elements[1].position = .8; g.color_ramp.elements[0].color = (.06, .045, .05, 1); L.new(ao.outputs['AO'], g.inputs[0])
    x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(c.outputs['Color'], x.inputs[6]); L.new(g.outputs[0], x.inputs[7]); L.new(x.outputs[2], p.inputs['Base Color'])
    r = N.new('ShaderNodeMapRange'); r.inputs['To Min'].default_value = .62; r.inputs['To Max'].default_value = .12; L.new(c.outputs['Alpha'], r.inputs['Value']); L.new(r.outputs[0], p.inputs['Roughness']); p.inputs['Specular IOR Level'].default_value = .45
    b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = .35; b.inputs['Distance'].default_value = .05; L.new(t.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    return m
def Zsculpt(name, f, skin, base, wash, brush, mottle, top=3.05):
    global ZD, ZC, ZM
    t0 = Ztime.time(); n = np.ceil((np.array([Zhi[0], top, Zhi[2]]) - Zlo) / Zstep).astype(int) + 1; ZD = np.full(n, 1, np.float32); ZC = np.zeros((*n, 5), np.float32); ZM = Matrix.Identity(4); ZGLOW.clear(); ZPUTS.clear()
    f(); Zbase(base, sum(map(ord, name.replace('hurt', ''))))
    g, F = Zmesh(); p = g * Zstep + Zlo; e = 1.2; grad = np.stack([Zsample(ZD, g + np.eye(3)[i] * e) - Zsample(ZD, g - np.eye(3)[i] * e) for i in range(3)], 1); nrm = grad / np.maximum(np.linalg.norm(grad, axis=1, keepdims=True), 1e-6)
    c = Zsample(ZC, g); col, wet, sk = c[:, :3], np.clip(c[:, 3], 0, 1), np.clip(c[:, 4], 0, 1); floor_ = p[:, 1] < .02
    if hasattr(skin, 'tint'): col = skin.tint(p, nrm, col, sk)      # what grows on it
    s = np.where(floor_, Znoise(p, .8) * .02 + Znoise(p, 2.4, 1) * .012, skin(p, nrm) * sk + Znoise(p, .7) * .004)
    r1 = .09; dig = 1 - np.clip(Zsample(ZD, g + nrm * r1 / Zstep) / r1, 0, 1); out = np.clip(-Zsample(ZD, g - nrm * .07 / Zstep) / .07, 0, 1)      # dig: how deep in a dent, out: 1 on broad parts, 0 on thin edges
    k = (1 + mottle * np.clip(Znoise(p, .55, 2), -2, 2) * .5) * (1 - wash * np.clip(dig * 1.5, 0, 1)) * (1 + brush * (1 - out)) * (1 + 9 * np.clip(s, -.05, .05) * (1 - .5 * floor_)) * (.72 + .28 * np.clip(p[:, 1] / .5 + floor_, 0, 1))
    k = k * (1 - .22 * np.clip(Znoise(p, .95, 0) * .8, 0, 1) * (.4 + .6 * sk)); gray = col.mean(1, keepdims=True); col = col + (gray - col) * (.2 * sk)[:, None]      # grime, and nothing too colorful
    col = np.clip(col * k[:, None] * np.where(floor_, .9, 1.18)[:, None], 0, 1); p = p + nrm * s[:, None]      # brighter, because the game's post processing darkens them again
    fit = min(1, 1.385 / np.abs(p[p[:, 1] > .04, 0]).max()); p[:, 0] *= 1 - (1 - fit) * np.clip(p[:, 1] / .04, 0, 1); p[:, 0] = np.clip(p[:, 0], -1.4, 1.4)      # long arms are pulled in until they fit between the spines, the slab stays as it is
    ZGLOW[:] = [(x * fit, *o) for x, *o in ZGLOW]; ZPUTS[:] = [(Matrix.Diagonal((fit, 1, 1, 1)) @ m, q) for m, q in ZPUTS]
    me = bpy.data.meshes.new('mob ' + name); me.vertices.add(len(p)); me.vertices.foreach_set('co', p.astype(np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True); me.validate()
    a = me.attributes.new('Col', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.hstack([col, wet[:, None]]).astype(np.float32).ravel()); me.materials.append(Zclay())
    ZCACHE[name] = (me.name, list(ZGLOW), list(ZPUTS)); ZD = ZC = None; print('MOB', name, len(p), f'{Ztime.time() - t0:.1f} s', flush=True)
MOBS = {}
def Zmob(name, skin=Zlumpy, base='stone', wash=.6, brush=.7, mottle=.35, high=3.05, px=108):      # high: how high the clay may reach, px: the height of its cell. Only the boss needs more
    def add(f):
        def build(scale):
            global G
            if name not in ZCACHE or ZCACHE[name][0] not in bpy.data.meshes: Zsculpt(name, f, skin, base, wash, brush, mottle, high)
            me, glows, more = ZCACHE[name]; top = G; G = bpy.data.objects.new('mob', None); bpy.context.scene.collection.objects.link(G); G.parent = top; G.matrix_basis = At(0, (.3575 - px / 64) * scale, 0) @ Matrix.Scale(scale, 4) @ Rot(14, 'X')
            o = bpy.data.objects.new('mob', bpy.data.meshes[me]); bpy.context.scene.collection.objects.link(o); o.parent = G
            for x, y, z, r, m in glows: ball(x, y, r, m, z)
            for m, q in more: sub(m, q)
            G = top
        MOBS['mob_' + name] = (96, px, lambda: build(1)); MOBS['wee_' + name] = (64, px * 2 // 3, lambda: build(2 / 3)); return f
    return add
for _k, _v in {'eye amber': ('#ffb020', '#ff8010', 0, .5, 1, 0, 4), 'eye green': ('#a0ff50', '#50e020', 0, .5, 1, 0, 2.6), 'eye ice': ('#a8f0ff', '#50b8f0', 0, .5, 1, 0, 2.6), 'eye pale': ('#fff4d0', '#e8d8a0', 0, .4, 1, 0, 1.2), 'eye violet': ('#e088ff', '#b040f0', 0, .5, 1, 0, 3)}.items(): SPEC.setdefault(_k, _v)

# ---------------------------------------------------------------- the monsters
Zgum, Zblood, Zdark = '#7a2830', '#8c1018', '#140a0e'

@Zmob('ghoul', base='dirt')
def _():
    s0, s1 = '#96998a', '#7c7f74'
    for s in (-1, 1):
        Zt([(s * .22, .62, -.15), (s * .72, .98, .3), (s * .62, .5, .2), (s * .7, .13, .12)], [.24, .17, .12, .1], s0, .07); Zfoot((s * .7, .16, .14), (s * .35, 0, 1), .95, s1)
    Zb((0, .62, -.15), (.36, .3, .3), s1, .1); Zt([(0, .7, -.2), (0, 1.1, -.12), (0, 1.5, .02)], [.24, .27, .4], s0, .12, flat=.8); Zb((0, 1.02, .22), (.2, .2, .12), '#5c6450', .1, op='cut')
    for i in range(4):
        y = 1.5 - i * .125
        for s in (-1, 1): Zt([(s * .04, y - .02, .38 - i * .05), (s * .26, y + .02, .33 - i * .05), (s * .4, y + .1, .1)], [.034, .042, .035], '#c2c6a6', .035)
    [Zb((0, .72 + i * .14, -.42 - .03 * i), .07, '#b8bc9c', .04) for i in range(6)]
    Zt([(-.36, 1.62, .02), (-.8, 1.35, .1), (-1.0, .85, .35), (-.72, .3, .62)], [.2, .13, .11, .09], s0, .08); Zhand((-.72, .3, .62), (.05, -1, .3), (-.3, .3, 1), 1.15, s1, curl=.35, spread=1.2)
    Zt([(.36, 1.62, .02), (.85, 1.6, .02), (1.1, 1.3, .2), (.98, 1.5, .6)], [.2, .13, .11, .085], s0, .08); Zhand((.98, 1.5, .6), (-.25, .35, .9), (0, 1, -.3), 1.3, s1, curl=1.0, spread=1.5, thumb=-1)
    [Zb((s * x, y, z), (.1, .16, .1), Zblood, .1, op='paint', wet=.6) for s, x, y, z in ((1, .95, 1.0, 1.0), (-1, .74, .12, .7))]
    def head():
        Zb((0, .1, -.05), (.4, .4, .42), s0, .08); Zb((0, -.08, .16), (.29, .28, .26), s0, .08); Zt([(-.34, .1, .22), (-.16, .19, .34), (0, .12, .38), (.16, .19, .34), (.34, .1, .22)], .07, '#aab294', .05)
        for s in (-1, 1): Zt([(s * .36, .0, -.02), (s * .47, .08, -.08), (s * .5, .2, -.12)], [.08, .06, .012], s1, .05, flat=.6); Zb((s * .29, -.07, .26), (.09, .06, .08), '#b4ba9c', .05)
        Zt([(-.04, .5, .1), (.1, .4, .26), (.13, .3, .33), (.24, .22, .32)], .03, '#5c1c20', .03, op='cut', wet=.5, skin=0)      # an old axe wound
        Zb((0, -.34, .3), (.22, .25, .24), Zdark, .05, op='cut', wet=.5, skin=0); Zt([(-.27, -.14, .1), (-.2, -.5, .28), (0, -.6, .38), (.2, -.5, .28), (.27, -.14, .1)], [.07, .075, .085, .075, .07], s1, .05)
        Zb((0, .0, .4), (.05, .07, .07), Zdark, .03, op='cut', skin=0);
        Zteeth([(-.2, -.13, .28), (0, -.13, .42), (.2, -.13, .28)], 6, .15, seed=3); Zteeth([(-.19, -.47, .27), (0, -.55, .4), (.19, -.47, .27)], 5, .13, way=1, seed=4)
        [Zeye((s * .16, .07, .33), .062, 'eye pale', 1.75) for s in (-1, 1)]; Zb((0, -.68, .36), (.16, .1, .12), Zblood, .1, op='paint', wet=.7); Zb((-.2, .3, .25), (.1, .05, .1), '#6c3034', .1, op='paint')
    Zin((0, 1.98, .28), head, turn=-9, nod=8, tilt=8, s=1.12)

@Zmob('werewolf', skin=Zfur, base='moss', brush=.9)
def _():
    f0, f1, f2 = '#6e5644', '#8f7458', '#4c3a30'
    for s in (-1, 1): Zt([(s * .28, .85, -.1), (s * .56, .72, .22), (s * .5, .4, -.12), (s * .56, .14, .06)], [.27, .23, .13, .11], f0, .08); Zfoot((s * .56, .16, .06), (s * .3, 0, 1), 1.05, f2)
    Zt([(0, .85, -.12), (0, 1.2, -.05), (0, 1.62, .0)], [.32, .33, .5], f0, .14, flat=.8); Zb((0, 1.5, .3), (.36, .34, .16), f1, .08); Zb((0, 1.08, .22), (.2, .3, .13), f1, .08); [Zb((s * .19, 1.52, .4), (.2, .17, .1), f1, .05) for s in (-1, 1)]
    for s in (-1, 1): Zb((s * .55, 1.78, -.02), (.32, .3, .3), f0, .1); Zt([(s * .45, 1.95, -.1), (s * .3, 2.1, -.1)], [.2, .2], f2, .1)
    Zt([(-.62, 1.72, .05), (-1.0, 1.32, .15), (-1.04, 1.06, .42)], [.21, .16, .13], f0, .08); Zhand((-1.04, 1.06, .42), (.12, -.55, .8), (-.2, .8, .4), 1.35, f2, spread=1.4, curl=.5)
    Zt([(.62, 1.72, .05), (1.12, 1.5, .0), (1.02, 1.62, .45)], [.21, .16, .13], f0, .08); Zhand((1.02, 1.62, .45), (-.2, .25, .9), (0, 1, -.2), 1.4, f2, spread=1.5, curl=1.0, thumb=-1)
    def head():
        Zb((0, .08, -.08), (.36, .34, .36), f0, .08); Zt([(0, .02, .1), (0, -.08, .42), (0, -.1, .62)], [.24, .17, .135], f1, .06); Zb((0, -.02, .74), (.09, .07, .07), '#1a1214', .02, skin=0, wet=.9)
        Zt([(0, -.24, .08), (0, -.4, .34), (0, -.44, .54)], [.17, .12, .09], f1, .05); Zb((0, -.25, .42), (.13, .09, .27), '#3a0a10', .03, (14, 0, 0), op='cut', wet=.7, skin=0); Zt([(0, -.3, .2), (0, -.31, .45), (.03, -.35, .66)], [.07, .06, .03], '#b04050', .02, wet=.8, skin=0, flat=.6)
        Zteeth([(-.13, -.15, .3), (-.11, -.16, .55), (0, -.17, .66), (.11, -.16, .55), (.13, -.15, .3)], 8, .13, r=.03); Zteeth([(-.09, -.35, .38), (0, -.36, .56), (.09, -.35, .38)], 5, .12, way=1, r=.028)
        for s in (-1, 1):
            Zt([(s * .2, .28, -.05), (s * .3, .5, -.08), (s * .36, .74, -.1)], [.15, .12, .015], f0, .05, flat=.5); Zt([(s * .22, .32, .04), (s * .31, .56, .0)], [.07, .03], '#a06860', .03, skin=0)
            Zt([(s * .04, .16, .3), (s * .18, .22, .28), (s * .3, .3, .14)], [.06, .065, .04], f2, .04); Zt([(s * .28, -.1, .05), (s * .44, -.28, -.05), (s * .5, -.5, -.1)], [.16, .12, .02], f1, .08); Zeye((s * .165, .1, .26), .058, 'eye amber', 1.5)
    Zin((0, 2.05, .3), head, turn=14, nod=4, tilt=-5, s=1.1)
    Zt([(-.2, 1.7, .36), (.05, 1.55, .46), (.22, 1.36, .42)], .022, Zblood, .03, wet=.8, skin=0); Zt([(-.1, 1.78, .38), (.13, 1.64, .46), (.3, 1.46, .42)], .022, Zblood, .03, wet=.8, skin=0)

@Zmob('butcher', skin=Zwarts, base='gore', mottle=.45)
def _():
    s0, s1 = '#b08c7c', '#966a5e'; ap = '#92805f'
    for s in (-1, 1): Zt([(s * .4, .6, 0), (s * .46, .15, .1)], [.33, .24], '#4c3c38', .06); Zb((s * .5, .12, .3), (.24, .15, .32), '#3a2c28', .05)
    Zb((0, 1.0, .05), (.86, .66, .62), s0, .1); Zb((0, 1.62, -.05), (.72, .42, .46), s0, .14); [Zb((s * .3, 1.55, .3), (.27, .2, .2), s0, .07) for s in (-1, 1)]
    Zap(lambda x, y, z: np.maximum(np.abs(np.sqrt((x / .9) ** 2 + ((y - 1.0) / .7) ** 2 + (z / .67) ** 2) - 1) * .6 - .03, np.maximum(np.abs(x) - (.5 + .1 * np.sin(y * 9)), np.maximum(y - 1.34, -z))), (-.7, .3, .1), (.7, 1.36, .75), ap, .03, skin=.2)
    Zt([(-.42, 1.3, .56), (-.34, 1.62, .47), (-.24, 1.95, .2)], .05, '#6a4a34', .02, skin=0); Zt([(.42, 1.3, .56), (.34, 1.62, .47), (.24, 1.95, .2)], .05, '#6a4a34', .02, skin=0)
    q = random.Random(8)      # splashed, not dotted
    for x, y, r in ((-.2, 1.12, .15), (.22, .8, .17)):
        Zb((x, y, .62), (r, r * .8, .2), '#701016', .1, op='paint', wet=.6, skin=.3)
        for i in range(13): a, d = q.uniform(0, 6.28), r * q.uniform(.7, 2.3); Zb((x + math.cos(a) * d, y + math.sin(a) * d * .9, .6), (q.uniform(.02, .075), q.uniform(.02, .1), .25), '#701016', .04, (0, 0, q.uniform(0, 90)), op='paint', wet=.6, skin=.3)
    [Zt([(x, y, .68), (x + .02, y - .3, .67)], [.035, .02], Zblood, .05, op='paint', wet=.8) for x, y in ((-.12, .85), (.3, .6), (.05, 1.1))]
    # one hand hangs down with a butcher's hook: the fist is closed around a wooden crossbar, the steel comes out between the fingers
    Zt([(-.66, 1.72, 0), (-1.08, 1.42, .1), (-1.0, 1.02, .5)], [.29, .23, .17], s0, .09)
    def hook():
        Zt([(0, -.36, 0), (0, .36, 0)], .075, '#7a5030', .015, skin=0)
        Zt([(-.1, 0, .04), (-.32, 0, .06), (-.42, .07, .06), (-.56, .17, .06), (-.74, .13, .06), (-.82, -.03, .06), (-.74, -.19, .06), (-.55, -.24, .06)], [.055, .055, .056, .058, .06, .058, .045, .008], '#9a9ea8', .012, 6, skin=0, wet=.8)
        Zb((-.79, -.12, .08), (.1, .13, .12), Zblood, .03, op='paint', wet=.9, skin=0)
        Zin((0, 0, 0), lambda: Zfist(s0, s1, thumb=1, s=1.05, skin=.3), tilt=180)      # from above: knuckles on top, thumb on the inside
    Zin((-1.02, 1.0, .66), hook, tilt=90)
    # the other holds a cleaver up, blade above the fist, cutting edge to the left
    Zt([(.66, 1.72, 0), (1.1, 1.2, .12), (1.06, 1.36, .5)], [.29, .24, .17], s0, .09)
    Zb((.48, 1.25, .56), (.12, .12, .22), ap, .03, op='paint', skin=.2)      # the arm pushes the belly's skin through the corner of the apron
    def cleaver():
        Zt([(0, -.4, 0), (0, .34, 0)], .07, '#7a5030', .012, skin=0); Zb((0, -.4, 0), .085, '#7a5030', .02, skin=0)
        Zt([(0, .28, 0), (0, .4, 0)], .085, '#8a6a3a', .01, skin=0, wet=.5)
        Zp([(-.4, .36), (.07, .4), (.16, 1.34), (-.5, 1.42)], .05, '#5c5e68', skin=.6, wet=.5, k=.012)
        Zp([(-.34, .3), (-.3, .36), (-.4, 1.41), (-.62, 1.44), (-.66, 1.2), (-.62, .8), (-.52, .48)], .028, '#b4b8c0', skin=.2, wet=.8, k=.012)
        Zb((.04, 1.22, 0), (.045, .045, .3), Zdark, .01, op='cut', skin=0)
        for x, y, r in ((-.1, .62, .1), (.04, .9, .09), (-.2, 1.24, .08)): Zb((x, y, .05), (r, r * .7, .1), '#5e4438', .08, op='paint', skin=.6)      # rust
        for x, y, a, b in ((-.62, .84, .11, .34), (-.5, .52, .16, .13), (-.42, .98, .14, .06), (-.36, .74, .16, .05), (-.24, .48, .05, .07), (-.12, .86, .035, .03)): Zb((x, y, .04), (a, b, .12), Zblood, .035, op='paint', wet=.9, skin=0)
        [Zt([(x, y, .03), (x, y - l, .04)], [.026, .036], Zblood, .02, wet=.9, skin=0) for x, y, l in ((-.47, .46, .24), (-.36, .34, .1))]
        Zfist(s0, s1, thumb=-1, s=1.1, skin=.3)
    Zin((1.08, 1.5, .66), cleaver, tilt=-4)
    def head():      # it wears the face of a pig, or it is one
        p0, p1 = '#a88078', '#835650'
        Zb((0, .04, 0), (.4, .4, .36), p0, .08); Zb((0, -.24, .04), (.44, .24, .34), p0, .1); Zt([(0, -.08, .2), (0, -.1, .46)], [.24, .19], p1, .05); Zb((0, -.1, .52), (.2, .16, .07), p0, .03)
        for s in (-1, 1):
            Zb((s * .08, -.1, .59), (.045, .065, .06), Zdark, .02, op='cut', skin=0); Zt([(s * .24, .3, -.02), (s * .42, .44, .04), (s * .52, .2, .2)], [.14, .13, .02], p1, .05, flat=.45)
            Zt([(s * .17, -.32, .32), (s * .27, -.33, .46), (s * .31, -.12, .52)], [.06, .05, .008], '#dcc890', .015, skin=0, wet=.5); Zt([(s * .05, .1, .38), (s * .17, .19, .36), (s * .33, .24, .2)], [.05, .065, .05], p1, .04); Zeye((s * .17, .07, .36), .05, 'eye', 1.9)
        Zb((0, -.34, .32), (.17, .055, .14), Zdark, .03, op='cut', skin=0); Zteeth([(-.13, -.37, .34), (0, -.38, .42), (.13, -.37, .34)], 5, .08, '#c8b070', way=1, r=.028)
        [Zt([(math.sin(a) * .4, -.4, math.cos(a) * .32), (math.sin(a) * .47, -.56, math.cos(a) * .4)], .017, '#2a1a18', .01, skin=0) for a in np.linspace(-1.3, 1.3, 8)]; Zb((.12, .34, .3), (.05, .2, .1), Zblood, .08, op='paint', wet=.8)
    Zin((-.14, 2.12, .16), head, turn=8, nod=4, tilt=4, s=1.1)

def Zpose(turn=0, tilt=0, y=1.0):      # goes under @Zmob: turns the whole sculpture on its slab and tips it around the height y, so it isn't its own mirror image. Never more than 8 degrees, it has to look at the player
    def posed(f): return lambda: Zin((0, y, 0), lambda: Zin((0, -y, 0), f), turn, 0, tilt)
    return posed
@Zmob('spider', skin=Zfur, base='ash', brush=.9)
@Zpose(6)
def _():
    c0, c1, c2 = '#64524c', '#74382e', '#443632'
    Zb((0, 1.58, -.38), (.84, .84, .56), c0, .08)
    # the mark on its back is a skull
    Zb((0, 1.86, .06), (.3, .28, .16), '#b09a78', .06, skin=.3); Zb((0, 1.6, .1), (.19, .17, .14), '#b09a78', .06, skin=.3); [Zb((s * .125, 1.82, .22), (.09, .095, .1), Zdark, .03, op='cut', skin=0) for s in (-1, 1)]; Zb((0, 1.67, .24), (.035, .05, .06), Zdark, .02, op='cut', skin=0); [Zt([(x, 1.57, .25), (x, 1.44, .23)], .016, Zdark, .01, op='paint', skin=0) for x in (-.11, -.04, .04, .11)]
    Zb((0, .82, .3), (.42, .36, .4), c2, .1)
    for s in (-1, 1):
        for kx, ky, kz, fx, fz in ((.68, 1.08, .74, .57, .95), (.93, 1.48, .5, .83, .75), (1.13, 1.88, .28, 1.08, .5), (1.27, 2.28, .06, 1.33, .2)):      # all eight are one roll of clay, equally thick from the body to the claw, with air between them
            if s < 0 and kx == .93: r = .088; Zt([(-.3, .85, .25), (-.62, 1.5, .5), (-.93, 1.72, .5)], r, c0, .015, 5, skin=.15); Zt([(-.93, 1.72, .5), (-.98, 1.26, .68), (-.92, .84, .8)], r, c0, .015, 5, skin=.15); [Zb(p, r * 1.22, c1, .015, skin=.1) for p in ((-.93, 1.72, .5), (-.98, 1.26, .68))]; Zt([(-.92, .87, .79), (-.9, .77, .82), (-.87, .64, .86)], [r * .95, r * .7, .012], '#2c2022', .01, 3, skin=0, wet=.5); continue      # one leg is up, feeling for you
            r = .088; ax, ay, az =kx + (fx - kx) * .5 + .05, ky * .5 + .03, (kz + fz) / 2; Zt([(s * .3, .85, .25), (s * kx * .66, ky * .8 + .16, kz + .03), (s * kx, ky, kz)], r, c0, .015, 5, skin=.15); Zt([(s * kx, ky, kz), (s * ax, ay, az), (s * fx, .17, fz)], r, c0, .015, 5, skin=.15)
            [Zb((s * x, y, z), r * 1.22, c1, .015, skin=.1) for x, y, z in ((kx, ky, kz), (ax, ay, az))]; Zt([(s * fx, .2, fz), (s * fx, .1, fz + .02), (s * (fx - .02), -.01, fz + .05)], [r * .95, r * .7, .012], '#2c2022', .01, 3, skin=0, wet=.5)
    for s in (-1, 1): Zt([(s * .14, .72, .62), (s * .22, .62, .82), (s * .15, .42, .86)], [.15, .14, .1], c1, .05, skin=.15); Zt([(s * .15, .46, .87), (s * .12, .28, .9), (s * .03, .16, .84)], [.07, .05, .008], '#e0cfa0', .015, skin=0, wet=.7); Zt([(s * .3, .66, .55), (s * .46, .5, .82), (s * .36, .2, .95)], [.07, .065, .04], c2, .02, skin=.1)      # little fur on anything thin: it adds up to .09
    for x, y, r in ((.1, 1.0, .075), (.26, .98, .06), (.09, .86, .05), (.23, .84, .045), (.36, .9, .04)):
        for s in (-1, 1): z = .3 + .4 * math.sqrt(max(0, 1 - (x / .42) ** 2 - ((y - .82) / .36) ** 2)); Zb((s * x, y, z), r * 1.3, Zdark, .03, op='cut', skin=0); Zglow((s * x, y, z + .005), r * .95, 'eye')

@Zmob('worm', skin=Zlumpy, base='dirt', mottle=.3)
def _():
    c0, c1 = '#b07a78', '#8c5458'
    P = Zcurve([(.55, -.2, -.3), (.62, .5, -.4), (.3, 1.05, -.45), (-.05, 1.6, -.2), (0, 1.88, .2)], 6); Q = len(P) - 1
    for i, p in enumerate(P): r = .46 + .16 * i / Q; Zt([p - (0, .03, 0), p + (0, .03, 0)], r - .05 * (i % 2), c0 if i % 2 else c1, .06)
    def maw():
        Zb((0, 0, -.2), (.78, .78, .4), c0, .1); Zr((0, 0, .06), .66, .15, c1, .06); Zb((0, 0, .18), (.56, .56, .55), '#5a1018', .05, op='cut', wet=.8, skin=0); Zb((0, 0, -.1), (.3, .3, .5), Zdark, .06, op='cut', skin=0)
        for R, n, l, z, w in ((.6, 15, .26, .14, .055), (.45, 12, .2, -.05, .045), (.3, 9, .16, -.2, .038)):
            for i in range(n): a = 2 * math.pi * (i + .3 * (n % 2)) / n; u = np.array((math.cos(a), math.sin(a), 0)); Zt([u * (R + .04) + (0, 0, z), u * (R - l * .5) + (0, 0, z + .1), u * (R - l) + (0, 0, z + .08)], [w, w * .7, .006], '#eadfb8', .015, 3, skin=0, wet=.5)
        for i in range(7): a = 2 * math.pi * (i + .5) / 7; u = np.array((math.cos(a), math.sin(a), 0)); Zt([u * .74, u * .92 + (0, 0, .12), u * .98 + (0, 0, .3)], [.09, .06, .015], c1, .05)
    Zin((-.02, 1.82, .42), maw, turn=-10, nod=-4, s=.98)
    Zt([(-1.05, -.2, .1), (-1.1, .3, .1), (-.86, .62, .2), (-.62, .4, .35), (-.66, -.1, .4)], [.17, .19, .19, .16, .12], c1, .05); [Zr((x, y, z), .185, .03, c0, .04, (90, 0, r)) for x, y, z, r in ((-1.08, .2, .1, 5), (-1.02, .45, .13, 25))]
    for x, z, r in ((.1, .3, .16), (.3, .5, .13), (.75, .4, .18), (1.1, .1, .16), (-.3, .1, .13), (-1.2, .4, .11), (-.5, .62, .12), (1.0, .55, .1)): Zb((x, .02, z), (r, r * .8, r), '#6b4f38', .05)
