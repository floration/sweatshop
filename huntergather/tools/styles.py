# Renders the same little town in five art styles so one can be picked.
# Run through build.bat (styles.req holds: "<draft|final> <numbers>").
# Every style only uses things a Vulkan game can do each frame: a few data
# passes (color, id, position, normal, light) and a full screen shader on top.
import bpy, sys, os, math, random
import numpy as np
from mathutils import Matrix, Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ = os.path.join(ROOT, 'obj'); OUT = os.path.join(ROOT, 'styles')
os.makedirs(OBJ, exist_ok=True); os.makedirs(OUT, exist_ok=True)
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
DRAFT = 'draft' in args
WHICH = [int(a) for a in args if a.isdigit()] or [1, 2, 3, 4, 5]
NAMES = {1: 'FIELD PLATE', 2: 'DIORAMA', 3: 'WOODBLOCK', 4: 'CARTRIDGE', 5: 'ENAMEL'}
W, H, SH = (800, 450, 160) if DRAFT else (1600, 900, 320)
SS = 2

# ------------------------------------------------------------------ meshes
LOW = False
STYLE = 1

class Bag:
    def __init__(s):
        s.v = []; s.f = []; s.c = []; s.sm = []; s.n = 0; s.id = 10; s.g = None; s.k = 0
        s.m = [Matrix.Identity(4)]
    def group(s, base=None):
        s.k += 1; s.g = None if base is None else base + s.k
    def push(s, m): s.m.append(s.m[-1] @ m)
    def pop(s): s.m.pop()
    def add(s, V, F, col, mid=None, smooth=True):
        V = np.asarray(V, float)
        M = np.array(s.m[-1])
        V = V @ M[:3, :3].T + M[:3, 3]
        if mid is None and s.g: mid = s.g
        if mid is None: s.id += 1; mid = s.id
        s.v.append(V)
        flip = np.linalg.det(M[:3, :3]) < 0
        arr = isinstance(col, np.ndarray) and col.ndim == 2
        for i, f in enumerate(F):
            s.f.append(tuple(a + s.n for a in (reversed(f) if flip else f)))
            cc = col[i] if arr else col
            s.c.append((cc[0], cc[1], cc[2], mid)); s.sm.append(smooth)
        s.n += len(V)

B = None
def T(x=0, y=0, z=0): return Matrix.Translation((x, y, z))
def R(deg, ax='Z'): return Matrix.Rotation(math.radians(deg), 4, ax)
def S(x, y=None, z=None):
    y = x if y is None else y; z = x if z is None else z
    return Matrix.Diagonal((x, y, z, 1))
def seg(n): return max(5, min(8, n // 4)) if LOW else n

def hexc(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return np.array([x / 12.92 if x < .04045 else ((x + .055) / 1.055) ** 2.4 for x in c])

def wob(V, amp, fr, sd=0):
    x, y, z = V[:, 0] * fr + sd, V[:, 1] * fr + sd * 1.7, V[:, 2] * fr + sd * .6
    return amp * (np.sin(x * 1.9 + 1.3 * np.sin(y * 1.7)) + np.sin(y * 2.3 + 1.1 * np.sin(z * 1.9)) + np.sin(z * 2.1 + 1.2 * np.sin(x * 1.6))) / 3

def lathe(prof, col, n=28, mid=None, smooth=True, colf=None):
    n = seg(n); V = []; F = []
    for r, z in prof:
        for i in range(n):
            a = 2 * math.pi * i / n; V.append((r * math.cos(a), r * math.sin(a), z))
    for j in range(len(prof) - 1):
        for i in range(n):
            k = (i + 1) % n
            F.append((j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i))
    F.append(tuple(range(n - 1, -1, -1))); F.append(tuple((len(prof) - 1) * n + i for i in range(n)))
    V = np.array(V)
    if colf: col = np.array([colf(V[list(f)].mean(0)) for f in F])
    B.add(V, F, col, mid, smooth)

def ball(c, r, col, n=28, amp=0, fr=1, sd=0, mid=None, colf=None, smooth=True):
    if not hasattr(r, '__len__'): r = (r, r, r)
    m = seg(n); k = max(4, m // 2 + (0 if LOW else 2)); V = [(0, 0, -1)]; F = []
    for j in range(1, k):
        p = -math.pi / 2 + math.pi * j / k
        for i in range(m):
            a = 2 * math.pi * i / m
            V.append((math.cos(p) * math.cos(a), math.cos(p) * math.sin(a), math.sin(p)))
    V.append((0, 0, 1)); V = np.array(V); t = len(V) - 1
    for i in range(m):
        q = (i + 1) % m
        F.append((0, 1 + q, 1 + i)); F.append((t, 1 + (k - 2) * m + i, 1 + (k - 2) * m + q))
        for j in range(k - 2): F.append((1 + j * m + i, 1 + j * m + q, 1 + (j + 1) * m + q, 1 + (j + 1) * m + i))
    if amp: V = V * (1 + wob(V, amp, fr, sd))[:, None]
    if colf: col = np.array([colf(V[list(f)].mean(0)) for f in F])
    B.add(V * np.array(r) + np.array(c), F, col, mid, smooth)

def box(c, s, col, mid=None):
    x, y, z = [a / 2 for a in s]
    V = np.array([(i * x, j * y, k * z) for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)]) + np.array(c)
    B.add(V, [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)], col, mid, False)

def prism(poly, d, col, mid=None, smooth=False):
    """polygon in xz (counter clockwise seen from -y), thick along y"""
    n = len(poly); V = [(x, -d / 2, z) for x, z in poly] + [(x, d / 2, z) for x, z in poly]
    F = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
    F += [((i + 1) % n, i, i + n, (i + 1) % n + n) for i in range(n)]
    B.add(V, F, col, mid, smooth)

def tube(P, rad, col, n=12, mid=None, colf=None, up=(0, 0, 1)):
    P = [Vector(p) for p in P]; n = seg(n) if n > 8 else (4 if LOW else n)
    if not hasattr(rad, '__len__'): rad = [rad] * len(P)
    V = []; F = []; u = Vector(up)
    for i, p in enumerate(P):
        t = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized()
        u = u - t * u.dot(t)
        if u.length < 1e-4: u = t.orthogonal()
        u.normalize(); w = t.cross(u)
        a, b = rad[i] if hasattr(rad[i], '__len__') else (rad[i], rad[i])
        for k in range(n):
            q = 2 * math.pi * k / n
            V.append(tuple(p + w * (a * math.cos(q)) + u * (b * math.sin(q))))
    for j in range(len(P) - 1):
        for k in range(n):
            q = (k + 1) % n; F.append((j * n + k, (j + 1) * n + k, (j + 1) * n + q, j * n + q))      # the points run clockwise round the way of the tube
    F.append(tuple(range(n))); F.append(tuple((len(P) - 1) * n + k for k in range(n - 1, -1, -1)))
    V = np.array(V)
    if colf: col = np.array([colf(V[list(f)].mean(0)) for f in F])
    B.add(V, F, col, mid)

def curve(P, n=8):
    """Catmull-Rom through the points"""
    P = [np.array(p, float) for p in P]; Q = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; o = []
    if LOW: n = max(1, n // 3)
    for i in range(1, len(Q) - 2):
        for k in range(n):
            t = k / n; a, b, c, d = Q[i - 1:i + 3]
            o.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    o.append(P[-1]); return o

# ------------------------------------------------------------------ palette
C = {k: hexc(v) for k, v in dict(
    grass='7fa548', path='d3b27c', sand='ead9a4', water='4fa3b5', sea='3f8fae', dirt='7a5636',
    leaf='5b8f3c', leaf2='6fa142', pine='2f6b4e', bark='7b5537', wood='b07a48', wood2='8d5d35',
    stone='d9d0bd', stone2='b9ae9a', roof='b5523b', roof2='46708a', wall='efe2c2', wall2='e3c08c', door='8e2f2b',
    apple='d23b2e', skin='e8b48c', coat='c49a56', pants='56493c', boot='3a2a20', hat='ead7a2', lamp='ead7a4', band='a83a30',
    hair='5c3420', scarf='c8402f', bag='7d4a26', net='f3efe2', rock='9a978f', gold='e0ac38', gem='8f4fc4',
    gem2='c48af0', beetle='1f7a5c', beetle2='2fa57c', black='1e1a1c', fish='e8873a', fishb='f6e3bb', fin='cf5a2a',
    shell='c98f5a', shell2='8c5a36', wing='2f6fc4', wing2='8fd0ee', mush='c9362c', white='f6f0e2', glass='9fd0d8',
    isle='6f9a6a', isle2='7f9aa8', lily='4f9a58', pink='ee9fb4').items()}

# ------------------------------------------------------------------ specimens (about 1.6 wide, standing on z=0)
def beetle():
    for s in (-1, 1):
        ball((s * .13, .22, .24), (.27, .48, .22), C['beetle'], 28, colf=lambda v, s=s: C['beetle2'] if abs(v[0] * s + .1 - .25 * v[1]) < .12 else C['beetle'])
        for k, (y, a, l) in enumerate(((-.2, -38, .62), (.12, 4, .62), (.4, 40, .7))):
            a = math.radians(a); dx, dy = math.cos(a) * s, math.sin(a)
            tube([(s * .2, y, .2), (s * .2 + dx * l * .55, y + dy * l * .55, .36), (s * .2 + dx * l * .95, y + dy * l * .95, .03), (s * .2 + dx * l * 1.15, y + dy * l * 1.2, .02)], [.05, .05, .035, .02], C['black'], 8)
        tube(curve([(s * .1, -.62, .2), (s * .3, -.8, .22), (s * .3, -1.02, .24), (s * .1, -1.16, .26)]), .045 if LOW else [.065 - .0021 * i for i in range(25)], C['black'], 10)
        tube([(s * .24, -.84, .22), (s * .13, -.9, .23)], [.04, .015], C['black'], 8)
        ball((s * .19, -.55, .25), .05, C['gold'], 12)
    ball((0, -.32, .23), (.34, .2, .19), C['black'], 26)
    ball((0, -.56, .2), (.2, .15, .13), C['black'], 22)

def fish():
    xs = np.linspace(-.72, .62, 6 if LOW else 26); P = []; Rr = []
    for x in xs:
        t = (x + .72) / 1.34; h = .40 * math.sin(math.pi * min(1, t ** .75 * .97 + .02)) ** .75
        P.append((x, 0, 0)); Rr.append((max(.015, h * .52), max(.02, h + .05 * t)))
    def cf(v):
        if v[2] < -.14: return C['fishb']
        if abs(v[0] + .28) < .07 or abs(v[0] - .08) < .07 or abs(v[0] - .38) < .05: return C['white']
        return C['fish']
    tube(P, Rr, C['fish'], 26, colf=cf)
    prism([(.55, 0), (.95, -.34), (.84, 0), (.98, .36)], .04, C['fin'])
    prism([(-.25, .3), (.42, .17), (.38, .4), (.05, .55), (-.18, .5)], .035, C['fin'])
    prism([(-.05, -.32), (.08, -.56), (.3, -.5), (.26, -.24)], .035, C['fin'])
    for s in (-1, 1):
        ball((-.5, s * .125, .08), (.075, .04, .075), C['white'], 16); ball((-.51, s * .155, .08), (.042, .025, .042), C['black'], 12)
        B.push(T(-.16, s * .2, -.08) @ R(s * 25, 'X') @ R(s * -24)); prism([(0, .06), (.02, -.08), (.28, -.16), (.3, .04)], .03, C['fin']); B.pop()

def crystals(sd=3):
    rnd = random.Random(sd)
    ball((0, 0, .12), (.72, .55, .26), C['rock'], 22, .22, 2.4, 2, smooth=not LOW)
    for i, (x, y, h, r, tx, ty) in enumerate([(0, .02, 1.25, .2, 2, -3), (-.27, .02, .85, .15, -4, -20), (.28, -.02, .95, .16, -3, 19), (.1, -.24, .62, .13, 20, 8), (-.14, -.26, .5, .11, 24, -14), (.48, .1, .55, .1, 0, 34), (-.5, .08, .5, .1, 2, -36)]):
        B.push(T(x, y, .18) @ R(ty, 'Y') @ R(tx, 'X') @ R(rnd.random() * 60))
        V = [(r * math.cos(k * math.pi / 3) * q, r * math.sin(k * math.pi / 3) * q, z) for q, z in ((.85, 0), (1, h * .74)) for k in range(6)] + [(0, 0, h)]
        F = [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)] + [(6 + k, 6 + (k + 1) % 6, 12) for k in range(6)]
        B.add(V, F, np.array([C['gem'] if k % 2 else C['gem'] * .5 + C['gem2'] * .5 for k in range(6)] + [C['gem2']] * 6), None, False); B.pop()

def ammonite():
    n = 40 if LOW else 260; P = []; Rr = []; turns = 2.7
    for i in range(n + 1):
        a = i / n * turns * 2 * math.pi; r = .045 * math.exp(.158 * a)
        rib = 1 if LOW else 1 + .07 * math.sin(a * 13)
        P.append((r * math.cos(a), 0, r * math.sin(a))); Rr.append((r * .40 * rib, r * .37 * rib))
    k = seg(20)
    cols = np.array([C['shell'] if (i // (2 if LOW else 5)) % 2 else C['shell'] * .55 + C['shell2'] * .45 for i in range(n) for _ in range(k)] + [C['shell2']] * 2)
    tube(P, Rr, cols, 20, up=(1, 0, 0))

def butterfly(fold=22):
    outer = [(.03, .06), (.3, .5), (.62, .72), (.84, .66), (.8, .36), (.56, .08), (.05, -.03)]
    lower = [(.05, .0), (.5, .02), (.66, -.2), (.58, -.44), (.42, -.4), (.34, -.62), (.24, -.44), (.05, -.14)]
    for s in (-1, 1):
        B.push(S(s, 1, 1) @ R(-fold, 'Y'))
        for poly, cin in ((outer, C['wing']), (lower, C['wing2'])):
            p = curve([(x, y, 0) for x, y in poly] + [(poly[0][0], poly[0][1], 0)], 6)[:-1]
            c = np.mean(p, 0); m = len(p)
            B.add(p, [tuple(range(m))], C['black'], None, False)
            q = [c + (a - c) * .74 + np.array([0, 0, .012]) for a in p]
            B.add(q, [tuple(range(m))], cin, None, False)
        for x, y in ((.68, .56), (.52, -.3)):
            lathe([(.001, .02), (.06, .02), (.06, .024)], C['white'], 14) if False else B.add([(x + .055 * math.cos(a), y + .055 * math.sin(a), .025) for a in np.linspace(0, 2 * math.pi, 10, False)], [tuple(range(10))], C['white'], None, False)
        B.pop()
        tube(curve([(s * .03, .3, .03), (s * .1, .46, .1), (s * .2, .56, .12)]), .012, C['black'], 6)
        ball((s * .2, .56, .12), .025, C['black'], 8)
    tube([(0, -.36, 0), (0, -.2, .01), (0, 0, .02), (0, .16, .02), (0, .28, .02), (0, .34, .02)], [.02, .045, .05, .065, .055, .02], C['black'], 12)

def mushroom(h=.6, r=.45):
    lathe([(.17 * r / .45, 0), (.12 * r / .45, h * .4), (.1 * r / .45, h)], C['white'], 20)
    own = B.g is None
    if own: B.group(5000)
    lathe([(.1 * r, h * .92), (r * .97, h * .86), (r, h * .95), (r * .88, h + r * .3), (r * .55, h + r * .58), (r * .2, h + r * .68), (.005, h + r * .7)], C['mush'], 28)
    for a, q in ((-1.6, .66), (-.5, .7), (-2.8, .72), (.7, .6), (1.9, .7), (-1.1, .28)):
        z = h + r * (.7 - .78 * q * q); ball((r * q * math.cos(a), r * q * math.sin(a), z - .01), (.075 * r / .45, .075 * r / .45, .035), C['white'], 12)
    if own: B.group()

# ------------------------------------------------------------------ the town
POND = (6.0, -2.6, 3.7, 2.3)
PATHS = [[(-.6, 4.4), (-.7, 1.5), (-1.1, -1.5), (-1.9, -5), (-1.6, -9), (-1.2, -15)], [(-1.0, -1.0), (1.2, -1.9), (2.6, -2.5)], [(-.8, 2.4), (-4, 3.2), (-8, 4.2), (-13, 5)], [(-.7, 2.6), (4, 3.5), (8.5, 4.6), (14, 5)]]
DIG = (3.9, 6.9)
def height(x, y):
    d = np.sqrt(((x - POND[0]) / POND[2]) ** 2 + ((y - POND[1]) / POND[3]) ** 2)
    h = .13 * np.sin(x * .45 + 1) * np.cos(y * .5) + .05 * np.sin(x * 1.1 + y * .7)
    h = h - .75 * np.clip((1.18 - d) / .4, 0, 1) ** 1.2
    k = np.clip((y - 11) / 7, 0, 1)
    return h * (1 - k) - 1.6 * k * k + .3 * np.sin(math.pi * k)

def ground():
    st = .85 if LOW else (.1 if DRAFT else .07)
    xs = np.arange(-24, 24 + st, st); ys = np.arange(-15, 18 + st, st)
    X, Y = np.meshgrid(xs, ys); Z = height(X, Y); n, m = X.shape
    V = np.stack([X, Y, Z], -1).reshape(-1, 3); I = np.arange(n * m).reshape(n, m)
    F = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4)
    c = V[F].mean(1); x, y = c[:, 0], c[:, 1]
    wv = .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6)
    pts = np.array([p[:2] for q in PATHS for p in curve([(a, b, 0) for a, b in q], 14 if not LOW else 40)])
    dp = np.full(len(x), 99.)
    for p in pts: dp = np.minimum(dp, np.hypot(x - p[0], y - p[1]))
    d = np.sqrt(((x - POND[0]) / POND[2]) ** 2 + ((y - POND[1]) / POND[3]) ** 2)
    col = np.tile(C['grass'], (len(x), 1)); mid = np.full(len(x), 1.)
    if STYLE in (2, 4):
        g = .88 + .12 * np.sin(x * .9 + 2 * np.sin(y * .6)) * np.cos(y * .8); col = col * g[:, None]
    def put(k, name, i): col[k] = C[name]; mid[k] = i
    put(dp + wv * .7 < .72, 'path', 2); put((d + wv * .22 < 1.24) | (y > 14.2 + wv * 3), 'sand', 3)
    put(np.hypot(x + DIG[0], (y + DIG[1]) * 1.3) + wv * .3 < .72, 'dirt', 6)
    if not LOW:  # pull the staircase corners between two regions onto the real border
        lo = np.full(len(V), 99.); hi = np.zeros(len(V));
        for k in range(4): np.minimum.at(lo, F[:, k], mid); np.maximum.at(hi, F[:, k], mid)
        b = np.where(lo != hi)[0]; q = V[b, :2].copy(); top = hi[b]
        def wv_(x, y): return .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6)
        def fld(q):
            x, y = q[:, 0], q[:, 1]; w = wv_(x, y)
            a = np.min(np.hypot(x[:, None] - pts[None, :, 0], y[:, None] - pts[None, :, 1]), 1) + w * .7 - .72
            c1 = np.sqrt(((x - POND[0]) / POND[2]) ** 2 + ((y - POND[1]) / POND[3]) ** 2) + w * .22 - 1.24; c2 = 14.2 + w * 3 - y
            e = np.hypot(x + DIG[0], (y + DIG[1]) * 1.3) + w * .3 - .72
            return np.where(top == 6, e, np.where(top == 3, np.where(y > 8, c2, c1), a))
        for _ in range(4):
            v = fld(q); gx = (fld(q + [.01, 0]) - v) / .01; gy = (fld(q + [0, .01]) - v) / .01; g2 = np.maximum(gx * gx + gy * gy, .02)
            q -= np.clip(np.stack([v * gx / g2, v * gy / g2], 1), -st, st)
        V[b, :2] = np.clip(q, V[b, :2] - st, V[b, :2] + st); V[b, 2] = height(V[b, 0], V[b, 1])
    return V, F, col, mid

def tree(x, y, s=1, fruit=True, sd=0):
    rnd = random.Random(sd); z = float(height(x, y)); B.push(T(x, y, z - .05) @ S(s) @ R(sd * 47))
    lathe([(.36, 0), (.25, .18), (.19, .6), (.18, 1.3), (.24, 1.9)], C['bark'], 16)
    for a in (0, 2.1, 4.2): tube([(0, 0, 1.2), (.4 * math.cos(a), .4 * math.sin(a), 1.9)], [.11, .06], C['bark'], 8)
    L = [(0, 0, 2.75, 1.0), (.75, .1, 2.3, .78), (-.7, .25, 2.35, .8), (.1, -.7, 2.25, .78), (-.1, .72, 2.4, .74), (.35, -.2, 3.2, .7), (-.42, -.35, 2.95, .66)]
    for i, (a, b, c, r) in enumerate(L): ball((a, b, c), (r, r, r * .88), C['leaf2'] if i in (0, 5, 6) else C['leaf'], 32, .10, 4.2, sd + i, mid=B.id + 1 if i == 0 else None)
    if fruit:
        for i in range(11):
            a, b, c, r = L[1 + i % 6]; q = rnd.random() * 6.28; e = rnd.uniform(-.5, .5)
            ball((a + r * 1.0 * math.cos(q) * math.cos(e), b + r * 1.0 * math.sin(q) * math.cos(e), c + r * .88 * math.sin(e)), .125, C['apple'], 14)
    B.pop()

def pine(x, y, s=1, sd=0):
    B.push(T(x, y, float(height(x, y)) - .05) @ S(s) @ R(sd * 31)); lathe([(.2, 0), (.14, .9)], C['bark'], 12)
    for i in range(4):
        r = 1.12 - i * .24; z = .7 + i * .72
        lathe([(r * .3, z + .1), (r, z), (r * .92, z + .1), (r * .4, z + .75), (.02, z + 1.15)], C['pine'], 22)
    B.pop()

def bush(x, y, s=1, sd=0):
    z = float(height(x, y))
    for i, (a, b, r) in enumerate(((0, 0, .5), (.42, .08, .38), (-.4, .1, .4))): ball((x + a * s, y + b * s, z + r * s * .6), r * s, C['leaf'] if i else C['leaf2'], 26, .1, 4, sd + i)

def gable(w, d, h, over, col, th=.14):
    k = math.hypot(w / 2 + over, h * (1 + over / (w / 2))); a = math.degrees(math.atan2(h, w / 2))
    for s in (-1, 1):
        B.push(S(s, 1, 1) @ T(0, 0, h) @ R(a, 'Y')); box((k / 2, 0, th / 2), (k, d + over * 2, th), col); B.pop()
    e = d / 2 + over; tube([(0, y, h + th * .45) for y in (-e - .01, -e, -e + .06, e - .06, e, e + .01)], [th * .1, th * .5, th * .72, th * .72, th * .5, th * .1], col, 12)  # ridge

def house(x, y, rot, wall, roof, s=1):
    B.push(T(x, y, float(height(x, y))) @ R(rot) @ S(s)); w, d, h = 3.4, 2.8, 1.9
    box((0, 0, h / 2), (w, d, h), wall); box((0, 0, .12), (w + .1, d + .1, .3), C['stone2'])
    B.push(T(0, 0, h)); prism([(-w / 2, 0), (w / 2, 0), (0, 1.3)], d, wall); gable(w, d, 1.3, .32, roof); B.pop()
    box((1.0, .3, h + 1.35), (.42, .42, 1.1), C['stone2']); y0 = -d / 2
    box((-.75, y0 - .03, .72), (.72, .1, 1.3), C['door']); ball((-.52, y0 - .1, .7), .045, C['gold'], 10)
    box((.75, y0 - .03, 1.1), (.92, .1, .8), C['white']); box((.75, y0 - .07, 1.1), (.74, .06, .62), C['glass'])
    box((.75, y0 - .11, 1.1), (.05, .05, .62), C['white']); box((.75, y0 - .16, .62), (.95, .25, .16), C['wood2'])
    for i in range(4): ball((.42 + i * .22, y0 - .18, .76), .1, C['pink'] if i % 2 else C['apple'], 10)
    B.pop()

def museum(x, y):
    B.push(T(x, y, float(height(x, y)))); w, d = 6.0, 3.6
    for i in range(3): box((0, -.5 + i * .14, .08 + i * .16), (w + .9 - i * .3, d + 1.7 - i * .3, .18), C['stone2'] if i % 2 else C['stone'])
    box((0, .45, 1.75), (w - .5, d - .9, 2.6), C['wall2'])
    y0 = -d / 2 + .1
    for i, cx in enumerate((-2.45, -1.05, 1.05, 2.45)):
        B.push(T(cx, y0, .5)); box((0, 0, .07), (.62, .62, .14), C['stone'])
        lathe([(.25, .14), (.27, .2), (.22, .28), (.2, 1.4), (.185, 2.2), (.24, 2.28), (.26, 2.36)], C['stone'], 22)
        box((0, 0, 2.43), (.6, .6, .14), C['stone']); B.pop()
    box((0, 0, 3.17), (w, d, .36), C['stone'])
    B.push(T(0, 0, 3.35)); prism([(-w / 2, 0), (w / 2, 0), (0, 1.15)], d - .1, C['wall']); gable(w, d, 1.15, .22, C['roof2'], .17); B.pop()
    B.push(T(0, -d / 2 - .02, 3.72) @ S(.42)); ammonite(); B.pop()
    yy = .45 - (d - .9) / 2
    box((0, yy - .04, 1.45), (1.25, .12, 2.0), C['stone2'])
    for s in (-1, 1):
        box((s * .27, yy - .1, 1.38), (.5, .1, 1.78), C['door']); ball((s * .08, yy - .17, 1.35), .045, C['gold'], 10)
        box((s * 1.75, yy - .04, 1.75), (.8, .1, 1.25), C['white']); box((s * 1.75, yy - .09, 1.75), (.62, .06, 1.05), C['glass'])
        box((s * 1.75, yy - .13, 1.75), (.05, .05, 1.05), C['white']); box((s * 1.75, yy - .13, 1.75), (.62, .05, .05), C['white'])
        box((s * 1.75, y0 - .02, 2.45), (.62, .05, .85), C['band']); B.push(T(s * 1.75, y0 - .05, 2.45)); lathe([(.001, 0), (.001, .01)], C['gold'], 6); B.pop()
        ball((s * 1.75, y0 - .05, 2.5), (.15, .03, .15), C['gold'], 18)
        box((s * 1.75, y0, 2.9), (.8, .07, .07), C['wood2'])
    B.pop()

def curator(x, y, rot):
    B.push(T(x, y, float(height(x, y))) @ R(rot) @ S(1.34))
    for s in (-1, 1):
        tube([(s * .13, 0, .62), (s * .14, -.01, .32), (s * .14, 0, .12)], [.13, .11, .1], C['pants'], 14)
        lathe_at = T(s * .14, -.05, 0); B.push(lathe_at); ball((0, -.02, .09), (.115, .19, .1), C['boot'], 18); tube([(0, .05, .08), (0, .05, .3)], [.115, .125], C['boot'], 14); B.pop()
    lathe([(.27, .5), (.3, .56), (.25, .8), (.23, .98), (.21, 1.12), (.1, 1.2)], C['coat'], 26)
    lathe([(.262, .76), (.268, .8), (.258, .84)], C['bag'], 26); box((0, -.262, .8), (.09, .03, .09), C['gold'])
    for z in (.92, 1.02): ball((0, -.225, z), .022, C['boot'], 10)
    tube(curve([(-.2, -.02, 1.13), (-.05, -.235, .98), (.14, -.27, .8), (.3, -.12, .62)]), [(.035, .02)] * (7 if LOW else 25), C['bag'], 8)
    B.push(T(.36, -.04, .56) @ R(12, 'Y')); box((0, 0, 0), (.15, .32, .26), C['bag']); box((.08, 0, .05), (.03, .33, .17), C['wood2']); B.pop()
    lathe([(.13, 1.13), (.175, 1.17), (.17, 1.23), (.11, 1.26)], C['scarf'], 20); B.push(T(-.08, -.17, 1.06) @ R(-8, 'Y')); box((0, -.03, -.03), (.09, .04, .24), C['scarf']); B.pop()
    ball((0, .06, 1.47), (.275, .24, .25), C['hair'], 26); B.group(5000)
    ball((0, 0, 1.45), (.26, .25, .25), C['skin'], 30)
    for s in (-1, 1): ball((s * .095, -.238, 1.455), (.026, .018, .04), C['black'], 12); ball((s * .25, .0, 1.42), (.04, .05, .06), C['skin'], 12)
    ball((0, -.258, 1.40), (.035, .035, .032), C['skin'], 12)
    B.group(); B.push(T(0, .035, 1.6) @ R(-15, 'X') @ T(0, 0, -1.545))
    lathe([(.24, 1.565), (.43, 1.53), (.45, 1.55), (.27, 1.61), (.25, 1.78), (.18, 1.86), (.02, 1.88)], C['hat'], 30)
    lathe([(.272, 1.60), (.275, 1.63), (.262, 1.68), (.25, 1.69)], C['band'], 30)
    B.pop()
    # the left arm hangs by the bag, the right one is up with the net: pole runs through the closed fist
    tube(curve([(.2, 0, 1.08), (.33, -.03, .92), (.36, -.12, .76)]), .085 if LOW else [.09 - .0012 * i for i in range(17)], C['coat'], 14)
    ball((.36, -.15, .71), (.062, .07, .075), C['skin'], 14)
    G = np.array((-.44, -.2, 1.0)); D = np.array((-.16, -.12, .98)); D /= np.linalg.norm(D)
    tube(curve([(-.2, 0, 1.08), (-.36, .0, .90), (-.43, -.13, .955)]), .085 if LOW else [.09 - .0012 * i for i in range(17)], C['coat'], 14)
    tube([G - D * .75, G + D * .95], .024, C['wood'], 10)
    ball(G + np.array((.03, .045, 0)), (.065, .055, .08), C['skin'], 14)
    for i in range(4):
        c = G + D * (-.055 + .037 * i)
        tube([c + np.array(p) for p in ((.045, .02, 0), (.03, -.035, 0), (-.02, -.045, 0), (-.045, -.01, 0), (-.03, .03, 0))], .021, C['skin'], 8)
    tube([G + D * .06 + np.array(p) for p in ((.055, .02, 0), (.035, -.03, .03), (-.005, -.05, .045))], .023, C['skin'], 8)
    K = G + D * .95; U = Vector(D); A = U.cross(Vector((0, 1, 0))).normalized(); A = (Matrix.Rotation(math.radians(58), 3, U) @ A).normalized(); r = .29; cen = Vector(K) + U * r
    ring = [cen + (U * -math.cos(a) + A * math.sin(a)) * r for a in np.linspace(0, 2 * math.pi, 9 if LOW else 33)]
    tube(ring, .022, C['wood2'], 8); N = A.cross(U).normalized() * -1
    if N.x > 0: N = -N
    n = 8 if LOW else 24; V = []; F = []
    for j in range(7):
        t = j / 6; rr = r * (1 - t ** 2.2) * .97 + .01; cc = cen + N * (.62 * t) + Vector((0, 0, -.3 * t * t))
        V += [tuple(cc + (U * math.cos(2 * math.pi * k / n) + A * math.sin(2 * math.pi * k / n)) * rr) for k in range(n)]
    for j in range(6): F += [(j * n + k, j * n + (k + 1) % n, (j + 1) * n + (k + 1) % n, (j + 1) * n + k) for k in range(n)]
    if LOW: B.add(V, F, np.array([C['net'] * (1 if (i + i // n) % 2 else .62) for i in range(len(F))]), None, False)
    else:
        B.group(7000)
        for k in range(0, n, 2): tube([V[j * n + (k + j) % n] for j in range(7)], .0095, C['net'], 5); tube([V[j * n + (k - j) % n] for j in range(7)], .0095, C['net'], 5)
        B.group()
    B.pop()

def at(x, y, s, rot, fn, dz=0, *a):
    B.push(T(x, y, float(height(x, y)) + dz) @ R(rot) @ S(s)); fn(*a); B.pop()

def town():
    V, F, col, mid = ground()
    for i in (1, 2, 3, 6):
        k = np.where(mid == i)[0]
        if len(k): u, inv = np.unique(F[k], return_inverse=True); B.add(V[u], inv.reshape(-1, 4).tolist(), col[k], i, True)
    # water
    a = np.linspace(0, 2 * math.pi, 40, False)
    B.add([(POND[0] + 1.14 * POND[2] * math.cos(t), POND[1] + 1.14 * POND[3] * math.sin(t), -.3) for t in a], [tuple(range(40))], C['water'], 4, False)
    B.add([(-400, 13, -.75), (400, 13, -.75), (400, 420, -.75), (-400, 420, -.75)], [(0, 1, 2, 3)], C['sea'], 5, False)
    for i, (x, y, r, h) in enumerate(((-38, 100, 21, 13), (-17, 125, 13, 7), (34, 95, 17, 8.5), (58, 118, 24, 16))):
        ball((x, y, -1), (r, r * .6, h), C['isle'] if i % 2 == 0 else C['isle2'], 48, .16, 3, i + 2)
    museum(-.6, 6.6); house(-9.2, 6.6, 14, C['wall'], C['roof']); house(8.6, 7.4, -12, C['wall2'], C['roof'], 1.02)
    for i, p in enumerate(((-6.0, -1.6, 1.12), (-9.2, 1.0, 1.05), (4.6, 1.6, .95), (12.4, 1.8, 1.1))): tree(p[0], p[1], p[2], True, i + 1)
    for i, p in enumerate(((-5.6, 9.4, 1.15), (-13.6, 8.2, 1.35), (4.9, 10.4, 1.2), (13.2, 9.6, 1.4), (-12.4, 3.2, 1.0), (12.4, 11.6, 1.2))): pine(*p, i)
    for i, p in enumerate(((-4.6, 4.7, .9), (3.4, 4.9, .9), (-7.6, -4.6, .9), (10.6, -.2, 1.0), (2.4, 1.2, .7))): bush(*p, i)
    # dock and boat
    B.push(T(2.75, -2.5, 0) @ R(-4))
    for i in range(9): box((.15 + i * .27, 0, .1), (.24, 1.0, .07), C['wood'] if i % 2 else C['wood'] * .85)
    for px in (.2, 1.3, 2.4):
        for s in (-1, 1): tube([(px, s * .5, -.7), (px, s * .5, .32)], .075, C['wood2'], 12)
    B.pop()
    B.push(T(6.9, -2.5, -.33) @ R(24)); n = 5 if LOW else 21; V = []; k = 7
    for i in range(n):
        t = -1 + 2 * i / (n - 1); w = .5 * (1 - abs(t) ** 2.6) + .03; l = 1.25 * t; z = .42 + .16 * t * t
        V += [(l, w * q, z * (abs(q) ** 2.2) + .02) for q in np.linspace(-1, 1, k)]
    F = [(i * k + j, (i + 1) * k + j, (i + 1) * k + j + 1, i * k + j + 1) for i in range(n - 1) for j in range(k - 1)]
    B.add(V, F, C['door'])
    for s in (0, k - 1): tube([V[i * k + s] for i in range(n)], .04, C['wood'], 8)
    for x in (-.45, .4): box((x, 0, .3), (.22, .84, .05), C['wood'])
    B.pop()
    for i, (x, y, r) in enumerate(((4.5, -4.3, .34), (5.2, -4.0, .27), (8.9, -1.7, .32), (8.4, -4.0, .3))):
        a = np.linspace(.3, 6.0, 9 if LOW else 26); B.add([(x, y, -.275)] + [(x + r * math.cos(t + i), y + r * math.sin(t + i), -.275) for t in a], [tuple(range(len(a) + 1))], C['lily'], None, False)
        if i % 2 == 0: ball((x + .05, y, -.2), (.13, .13, .1), C['pink'], 12, .25, 6)
    for i, (x, y, r) in enumerate(((5.7, -3.6, 20), (7.6, -3.9, 200), (6.0, -1.3, 160))):  # fish shadows
        B.push(T(x, y, -.285) @ R(r)); B.add([(a * .8, b * .8, 0) for a, b in ((-.5, 0), (-.3, .13), (0, .17), (.3, .07), (.5, .17), (.45, 0), (.5, -.17), (.3, -.07), (0, -.17), (-.3, -.13))], [tuple(range(10))], C['water'] * .4, None, False); B.pop()
    rnd = random.Random(5)
    for i in range(18):
        a = rnd.uniform(-.5, .9) if i % 2 else rnd.uniform(2.6, 3.4) + 1.1; x = POND[0] + 1.02 * POND[2] * math.cos(a); y = POND[1] + 1.02 * POND[3] * math.sin(a); h = rnd.uniform(.7, 1.1)
        if x < 5.6: continue
        B.group(7000); tube([(x, y, -.5), (x + .03, y, h * .6 - .3), (x + rnd.uniform(-.1, .1), y, h)], [.022, .02, .012], C['leaf'], 6); ball((x + .02, y, h * .82), (.05, .05, .15), C['bark'], 10)
    B.group()
    # fence, lamp, noticeboard crate
    for i in range(6): x = -8.4 + i * .8; z = float(height(x, 3.9 - 4.6 + .0));
    for i in range(7):
        x = 9 + i * .75; y = 2.9; z = float(height(x, y)); box((x, y, z + .32), (.12, .12, .72), C['white']);
        if i < 6: box((x + .375, y, z + .28), (.75, .05, .1), C['white']); box((x + .375, y, z + .5), (.75, .05, .1), C['white'])
    B.push(T(1.0, -.9, float(height(1, -.9)))); lathe([(.13, 0), (.13, .14), (.05, .2), (.045, 2.1), (.1, 2.15)], C['black'], 14); lathe([(.1, 2.15), (.16, 2.5)], C['lamp'], 6, smooth=False); lathe([(.22, 2.5), (.03, 2.72)], C['black'], 6, smooth=False); B.pop()
    # things to find
    at(1.7, -6.9, .7, 12, crystals); at(-6.5, -6.3, 1.05, 0, mushroom); at(-5.95, -6.75, .66, 0, mushroom); at(-7.0, -6.8, .55, 0, mushroom)
    B.push(T(-3.9, -6.9, float(height(-3.9, -6.9)) + .16) @ R(18) @ R(-52, 'X') @ S(.5)); ammonite(); B.pop()
    for x, y in ((-6.7, -3.0), (-5.0, -2.8), (-5.9, -3.6)):
        z = float(height(x, y)); ball((x, y, z + .13), .15, C['apple'], 18); tube([(x, y, z + .25), (x + .03, y, z + .36)], .015, C['bark'], 6)
    B.push(T(.75, -4.9, float(height(.75, -4.9)))); lathe([(.52, 0), (.42, .12), (.38, .5)], C['bark'], 24, .3 and None); lathe([(.36, .5), (.36, .515)], C['wall2'], 24); lathe([(.2, .515), (.2, .52)], C['wood'], 20)
    B.push(T(0, .02, .52) @ R(28) @ S(.36)); B.group(7000); beetle(); B.group(); B.pop(); B.pop()
    B.push(T(-.45, -5.9, 2.35) @ R(24) @ R(48, 'X') @ S(.42)); B.group(7000); butterfly(28); B.pop()
    B.push(T(4.0, -6.0, 1.3) @ R(-30) @ R(50, 'X') @ S(.34)); B.group(7000); butterfly(35); B.group(); B.pop()
    for i, (x, y, r) in enumerate(((3.1, -7.1, .3), (3.55, -6.9, .2), (-8.6, -5.4, .42), (.6, 1.0, .2), (7.6, -6.1, .33))): ball((x, y, float(height(x, y)) + r * .4), (r * 1.2, r, r * .8), C['rock'], 20, .25, 2.2, i * 3, smooth=not LOW)
    for i in range(46):
        x = rnd.uniform(-9, 9); y = rnd.uniform(-9, 1)
        if abs(x + 1.5) < 1.5 or ((x - POND[0]) / POND[2]) ** 2 + ((y - POND[1]) / POND[3]) ** 2 < 1.7 or (1 < x < 4 and -4 < y < 0) or (abs(x + 3.9) < 1 and abs(y + 6.9) < .9): continue
        z = float(height(x, y))
        B.group(7000)
        if i % 3 == 0:
            tube([(x, y, z), (x, y, z + .24)], .014, C['leaf'], 6); q = [C['pink'], C['white'], C['gold']][i // 3 % 3]
            for k in range(5): ball((x + .06 * math.cos(k * 1.256), y - .02 + .02 * math.sin(k), z + .26 + .06 * math.sin(k * 1.256)), (.045, .025, .045), q, 10)
            ball((x, y - .035, z + .26), .032, C['gold'] if q is not C['gold'] else C['bark'], 8)
        else:
            for k in range(5): a = (k - 2) * .35; tube([(x + k * .03 - .06, y, z - .02), (x + k * .03 - .06 + a * .12, y, z + .14), (x + k * .03 - .06 + a * .3, y, z + .26 - abs(a) * .08)], [.02, .015, .004], C['leaf'], 5)
    B.group(); curator(-1.75, -6.35, 14)

def shelf():
    for i, f in enumerate((beetle, fish, crystals, ammonite, butterfly)):
        B.push(T(-2.2 + i * 1.98, 0, 0) @ S(.9)); lathe([(.98, 0), (1.0, .03), (1.0, .13), (.95, .16)], C['wood2'], 56)
        if f is beetle: B.push(T(0, .02, .16) @ R(28) @ S(.86))
        elif f is fish: tube([(0, 0, .1), (0, 0, .5)], .035, C['gold'], 10); B.push(T(0, 0, .78) @ R(-12) @ S(.98))
        elif f is crystals: B.push(T(0, 0, .16) @ S(.92))
        elif f is ammonite: tube([(0, 0, .1), (0, 0, .4)], .035, C['gold'], 10); B.push(T(-.04, 0, .82) @ R(-15) @ S(.94))
        else: tube([(0, 0, .1), (0, 0, .7)], .03, C['gold'], 10); B.push(T(0, -.05, .78) @ R(56, 'X') @ S(.98))
        f(); B.pop(); B.pop()

# ------------------------------------------------------------------ rendering
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pr = bpy.context.preferences.addons['cycles'].preferences; sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; gpu = False
    for t in ('OPTIX', 'CUDA'):
        try:
            pr.compute_device_type = t; pr.get_devices()
            for d in pr.devices: d.use = d.type == t; gpu |= d.use
            if gpu: break
        except TypeError: pass
    sc.cycles.device = 'GPU' if gpu else 'CPU'
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 10
    sc.render.film_transparent = True; sc.view_settings.view_transform = 'Raw'
    if hasattr(sc.render.image_settings, 'media_type'): sc.render.image_settings.media_type = 'IMAGE'
    sc.render.image_settings.file_format = 'OPEN_EXR'; sc.render.image_settings.color_depth = '32'; sc.render.image_settings.color_mode = 'RGBA'
    sc.cycles.max_bounces = 6; return sc

def mesh(name):
    V = np.concatenate(B.v); me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], B.f)
    me.polygons.foreach_set('use_smooth', np.array(B.sm, bool))
    cnt = np.array([len(f) for f in B.f]); cc = np.repeat(np.array(B.c, np.float32), cnt, 0)
    at_ = me.attributes.new('col', 'FLOAT_COLOR', 'CORNER'); at_.data.foreach_set('color', cc.ravel())
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); return ob

def material(mode):
    m = bpy.data.materials.new(mode); m.use_nodes = True; nt = m.node_tree; N = nt.nodes; N.clear(); L = nt.links.new
    out = N.new('ShaderNodeOutputMaterial'); a = N.new('ShaderNodeAttribute'); a.attribute_name = 'col'; g = N.new('ShaderNodeNewGeometry')
    def surf(s): L(s.outputs[0], out.inputs['Surface'])
    def math_(op, x, y=None):
        n = N.new('ShaderNodeMath'); n.operation = op
        for i, q in enumerate((x, y)):
            if q is None: continue
            if isinstance(q, (int, float)): n.inputs[i].default_value = q
            else: L(q, n.inputs[i])
        return n.outputs[0]
    if mode in ('albedo', 'id', 'pos', 'nrm', 'low'):
        e = N.new('ShaderNodeEmission'); surf(e)
        if mode == 'albedo': L(a.outputs['Color'], e.inputs[0])
        if mode == 'id': L(a.outputs['Alpha'], e.inputs[0])
        if mode == 'pos': L(g.outputs['Position'], e.inputs[0])
        if mode == 'nrm': L(g.outputs['Normal'], e.inputs[0])
        if mode == 'low':  # vertex lit, blocky texels locked to the surface
            d = N.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; L(g.outputs['Normal'], d.inputs[0]); d.inputs[1].default_value = Vector((-.5, -.5, .75)).normalized()
            sh = math_('ADD', math_('MULTIPLY', math_('MAXIMUM', d.outputs['Value'], -.35), .62), .5)
            f = N.new('ShaderNodeVectorMath'); f.operation = 'SNAP'; L(g.outputs['Position'], f.inputs[0]); f.inputs[1].default_value = (.115,) * 3
            w = N.new('ShaderNodeTexWhiteNoise'); L(f.outputs[0], w.inputs[0])
            k = math_('MULTIPLY', sh, math_('ADD', math_('MULTIPLY', w.outputs['Value'], .26), .87))
            v = N.new('ShaderNodeVectorMath'); v.operation = 'SCALE'; L(a.outputs['Color'], v.inputs[0]); L(k, v.inputs['Scale']); L(v.outputs[0], e.inputs[0])
        return m
    p = N.new('ShaderNodeBsdfPrincipled'); surf(p); p.inputs['Roughness'].default_value = .9; p.inputs['Specular IOR Level'].default_value = .2
    if mode == 'light': p.inputs['Base Color'].default_value = (.8, .8, .8, 1); p.inputs['Specular IOR Level'].default_value = 0; return m
    bv = N.new('ShaderNodeBevel'); bv.samples = 6; bv.inputs['Radius'].default_value = .03
    if mode == 'gloss':
        L(a.outputs['Color'], p.inputs['Base Color']); L(bv.outputs[0], p.inputs['Normal'])
        p.inputs['Roughness'].default_value = .22; p.inputs['Specular IOR Level'].default_value = .5; p.inputs['Coat Weight'].default_value = 1; p.inputs['Coat Roughness'].default_value = .06; return m
    # clay: painted miniature. brush mottling, plaster grain, resin water
    n1 = N.new('ShaderNodeTexNoise'); n1.inputs['Scale'].default_value = 3.2; n1.inputs['Detail'].default_value = 6; L(g.outputs['Position'], n1.inputs['Vector'])
    n2 = N.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value = 34; n2.inputs['Detail'].default_value = 4; L(g.outputs['Position'], n2.inputs['Vector'])
    k = math_('ADD', math_('MULTIPLY', n1.outputs[0], .75), math_('ADD', math_('MULTIPLY', n2.outputs[0], .45), .4))
    v = N.new('ShaderNodeVectorMath'); v.operation = 'SCALE'; L(a.outputs['Color'], v.inputs[0]); L(k, v.inputs['Scale']); L(v.outputs[0], p.inputs['Base Color'])
    isw = math_('MULTIPLY', math_('GREATER_THAN', a.outputs['Alpha'], 3.5), math_('LESS_THAN', a.outputs['Alpha'], 5.5))
    L(math_('SUBTRACT', .72, math_('MULTIPLY', isw, math_('SUBTRACT', .66, math_('MULTIPLY', math_('GREATER_THAN', a.outputs['Alpha'], 4.5), .3)))), p.inputs['Roughness']); L(math_('MULTIPLY', isw, math_('LESS_THAN', a.outputs['Alpha'], 4.5)), p.inputs['Coat Weight'])
    bm = N.new('ShaderNodeBump'); bm.inputs['Strength'].default_value = .35; bm.inputs['Distance'].default_value = .03
    L(n2.outputs[0], bm.inputs['Height']); L(bv.outputs[0], bm.inputs['Normal']); L(bm.outputs[0], p.inputs['Normal'])
    return m

def lights(sc, sun=3.2, amb=.75, col=(1, .93, .82), sky=(.62, .76, 1), rot=(48, 0, -42), ang=3):
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = sun; l.angle = math.radians(ang); l.color = col
    o = bpy.data.objects.new('sun', l); o.rotation_euler = [math.radians(a) for a in rot]; sc.collection.objects.link(o)
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    b = w.node_tree.nodes.get('Background') or w.node_tree.nodes.new('ShaderNodeBackground'); b.inputs[0].default_value = (*sky, 1); b.inputs[1].default_value = amb

CAM = Vector((.2, -21.5, 7.0)); AIM = Vector((.2, 0, 2.62))
def camera(sc, strip, w, h, dof=0):
    c = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); sc.camera = o; c.clip_end = 1000
    if strip: p = Vector((0, -12, 8.2)); t = Vector((0, 0, .66)); c.type = 'ORTHO'; c.ortho_scale = 14
    else: p, t = CAM, AIM; c.angle = math.radians(55)
    o.location = p; o.rotation_euler = (t - p).to_track_quat('-Z', 'Y').to_euler()
    if dof: c.dof.use_dof = True; c.dof.focus_distance = 15.6; c.dof.aperture_fstop = dof
    sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.resolution_percentage = 100
    return (t - p).normalized()

def shoot(sc, name, spp, sharp):
    sc.cycles.samples = spp; sc.cycles.use_denoising = not sharp; sc.cycles.use_adaptive_sampling = False
    if sharp: sc.cycles.pixel_filter_type = 'BOX'; sc.cycles.filter_width = .01
    else: sc.cycles.pixel_filter_type = 'BLACKMAN_HARRIS'; sc.cycles.filter_width = 1.3
    f = os.path.join(OBJ, name + '.exr'); sc.render.filepath = f; bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(f, check_existing=False); w, h = im.size; a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a)
    bpy.data.images.remove(im); return a.reshape(h, w, 4)[::-1].copy()

FLOCK_MAT = 'mini'
def extra(sc, strip): pass  # variants.py puts lamps here
def flock(ob, strip=False):
    """model railway grass and leaf crumbs: hundreds of thousands of loose triangles"""
    global B
    if strip: return None
    rng = np.random.default_rng(4); keep = B; me = ob.data; me.calc_loop_triangles()
    tri = np.empty(len(me.loop_triangles) * 3, int); me.loop_triangles.foreach_get('vertices', tri); tri = tri.reshape(-1, 3)
    pi = np.empty(len(tri), int); me.loop_triangles.foreach_get('polygon_index', pi)
    co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); c = np.array(B.c)[pi]
    P = co[tri]; nr = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(nr, axis=1) / 2; nr /= np.maximum(ar * 2, 1e-9)[:, None]
    def like(n): return np.abs(c[:, :3] - C[n]).sum(1) < 1e-4
    leaf = like('leaf') | like('leaf2') | like('pine'); gr = c[:, 3] == 1; ctr = P.mean(1)
    dens = np.where(gr, np.clip(1500 / np.maximum(1, (ctr[:, 1] + 13) / 3.2) ** 1.5, 40, 1500), 0) + np.where(leaf & (ar > 1e-6), 520, 0)
    if DRAFT: dens = dens * .4
    k = np.repeat(np.arange(len(tri)), rng.poisson(ar * dens)); n = len(k); r1 = np.sqrt(rng.random(n)); r2 = rng.random(n)
    p = P[k, 0] * (1 - r1)[:, None] + P[k, 1] * (r1 * (1 - r2))[:, None] + P[k, 2] * (r1 * r2)[:, None]
    g = gr[k]; far = np.clip((p[:, 1] + 13) / 14, .8, 2.2); ln = np.where(g, rng.uniform(.05, .12, n), rng.uniform(.05, .1, n)) * far; wd = np.where(g, .011, .035) * far
    d = nr[k] * 1.0 + rng.normal(0, .42, (n, 3)) * np.where(g, .8, 1.6)[:, None]; d /= np.linalg.norm(d, axis=1)[:, None]
    s = np.cross(d, rng.normal(0, 1, (n, 3))); s /= np.maximum(np.linalg.norm(s, axis=1), 1e-6)[:, None]
    V = np.stack([p - s * wd[:, None], p + s * wd[:, None], p + d * ln[:, None]], 1).reshape(-1, 3)
    B = Bag(); B.v = [V]; B.f = np.arange(n * 3).reshape(-1, 3).tolist(); B.sm = [False] * n
    tint = rng.uniform(.72, 1.3, n)[:, None] * np.array([1, 1, 1]) + rng.normal(0, .06, (n, 3)); B.c = np.concatenate([c[k, :3] * tint, np.full((n, 1), 9.)], 1).clip(0, 9).tolist()
    o = mesh('flock'); B = keep; print('flock', n); return o

def scene_passes(strip, modes, spp, low=False, dof=0, light=None):
    global B, LOW
    LOW = low; sc = reset(); B = Bag(); (shelf if strip else town)(); ob = mesh('all'); obs = [ob]
    h = SH if strip else H; light = light or {}; lights(sc, **light); r = {}
    fl = flock(ob, strip) if 'mini' in modes else None
    if fl: obs.append(fl)
    extra(sc, strip)
    k = 4 if DRAFT else 4
    for m in modes:
        for o in obs: q = FLOCK_MAT if o is fl and m == 'mini' else m; o.data.materials.clear(); o.data.materials.append(bpy.data.materials.get(q) or material(q))
        sharp = m in ('albedo', 'id', 'pos', 'nrm', 'low')
        sz = (1600 // 4, (320 if strip else 900) // 4) if low else ((W * SS, h * SS) if sharp or m in ('light', 'gloss') else (W, h))
        for o in [o for o in bpy.data.objects if o.type == 'CAMERA']: bpy.data.objects.remove(o)
        r['dir'] = camera(sc, strip, *sz, dof=dof if m == 'mini' and not strip else 0)
        a = shoot(sc, 'p%d_%s_%s' % (STYLE, 'strip' if strip else 'town', m), 1 if sharp else spp, sharp); r[m] = np.round(a[..., :3]) if m == 'id' else a[..., :3]; r['a_' + m] = a[..., 3]
    return r

# ------------------------------------------------------------------ picture helpers
def enc(x): x = np.clip(x, 0, 1); return np.where(x < .0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - .055)
def hx(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)])
def lum(a): return a @ np.array([.3, .59, .11])
def mix(a, b, t): t = t[..., None] if np.ndim(t) == 2 else t; return a * (1 - t) + b * t
def sst(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def noise(h, w, cx, cy, sd):
    rng = np.random.default_rng(sd); gx = int(w / cx) + 3; gy = int(h / cy) + 3; g = rng.random((gy, gx)); x = np.arange(w) / cx; y = np.arange(h) / cy
    i = x.astype(int); j = y.astype(int); fx = x - i; fy = (y - j)[:, None]; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy)
    a = g[j][:, i] * (1 - fx) + g[j][:, i + 1] * fx; b = g[j + 1][:, i] * (1 - fx) + g[j + 1][:, i + 1] * fx; return a * (1 - fy) + b * fy
def fbm(h, w, s, sd): return sum(noise(h, w, s / 2 ** i, s / 2 ** i, sd + i) * .5 ** (i + 1) for i in range(5)) / .97
def down(a):
    h, w = a.shape[:2]; return a.reshape(h // SS, SS, w // SS, SS, *a.shape[2:]).mean((1, 3))
def sh(a, dy, dx): return np.roll(a, (dy, dx), (0, 1))
def blur(a, r):
    for ax in (0, 1):
        for _ in range(2):
            c = np.cumsum(np.concatenate([np.repeat(a.take([0], ax), r + 1, ax), a, np.repeat(a.take([-1], ax), r, ax)], ax), ax)
            n = a.shape[ax]; a = (c.take(np.arange(2 * r + 1, 2 * r + 1 + n), ax) - c.take(np.arange(0, n), ax)) / (2 * r + 1)
    return a
def widen(m, r):
    m = m.astype(np.float32); return blur(m, r) > .5 / (2 * r + 1)

def edges(p, strip, crease=.45):
    """outlines between things, silhouettes inside one thing, sharp folds"""
    i = p['id'][..., 0]; tiny = (i >= 7000) & (i < 9000); d = (p['pos'] - np.array(CAM)) @ np.array(p['dir']) if not strip else p['pos'] @ np.array(p['dir']); d = np.where(i == 0, 900, d); n = p['nrm']
    e = np.zeros(i.shape, bool); f = np.zeros(i.shape, bool)
    for dy, dx in ((0, 1), (1, 0)):
        e |= np.abs(i - sh(i, dy, dx)) > .5
        lap = np.abs(sh(d, dy, dx) + sh(d, -dy, -dx) - 2 * d) / np.maximum(1 if strip else 4, np.abs(d)); f |= (lap > .03) & (i > 9) & (i < 5000)
        f |= ((n * sh(n, dy, dx)).sum(-1) < 1 - crease) & (i > 9) & (i < 5000)
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): tiny = tiny | sh(tiny, dy, dx)
    p['hair'] = e & tiny; e &= ~tiny; e[0] = e[:, 0] = f[0] = f[:, 0] = False; return e, f & ~e, d

def label(num):
    sc = reset(); f = bpy.data.fonts.load('C:/Windows/Fonts/' + ('consolab.ttf' if num == 4 else 'georgiab.ttf'))
    m = material('albedo'); N = m.node_tree.nodes; N['Emission'].inputs[0].default_value = (1, 1, 1, 1)
    for l in list(m.node_tree.links):
        if l.to_node == N['Emission']: m.node_tree.links.remove(l)
    big = ((str(num), -6.55, -.4, 1.45), (NAMES[num], -4.88, -.1, .225)) if isinstance(num, str) else ((str(num), -6.55, -.52, 1.9), (NAMES[num], -5.15, -.18, .30 if num in (1, 3, 4) else .36))
    for t, x, y, s in big:
        c = bpy.data.curves.new('t', 'FONT'); c.body = t; c.font = f; c.size = s; o = bpy.data.objects.new('t', c); o.location = (x, y, 0); sc.collection.objects.link(o); c.materials.append(m)
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = 14; o = bpy.data.objects.new('c', c); o.location = (0, 0, 5); sc.collection.objects.link(o); sc.camera = o
    q = 4 if num == 4 else 1; sc.render.resolution_x = W // (1 if num != 4 else 1); sc.render.resolution_y = SH; return shoot(sc, 'label', 16, False)[..., 3]

def save(num, town_, strip_, ink):
    a = label(num)
    strip_ = mix(strip_, ink, np.clip(a, 0, 1)); im = np.concatenate([town_, strip_]); h, w = im.shape[:2]
    o = np.ones((h, w, 4), np.float32); o[..., :3] = np.clip(im, 0, 1); b = bpy.data.images.new('out', w, h, alpha=False); b.colorspace_settings.name = 'sRGB'
    b.pixels.foreach_set(o[::-1].ravel()); b.filepath_raw = os.path.join(OUT, '%s_%s.png' % (num,NAMES[num].lower().replace(' ', '_'))); b.file_format = 'PNG'; b.save(); print('STYLE', num, b.filepath_raw)

G5 = ['albedo', 'id', 'pos', 'nrm', 'light']
def lightmap(p):
    l = lum(p['light']); s = p['id'][..., 0] > 0; return np.where(s, np.clip(l / np.percentile(l[s], 93), 0, 1.15), 1)

# 1 ---------------------------------------------------------------- copper engraving with watercolor washes
def style1(strip):
    p = scene_passes(strip, G5, 48); i = p['id'][..., 0]; h, w = i.shape; q = w / 3200; y, x = np.mgrid[0:h, 0:w].astype(np.float32); y /= q; x /= q
    e, f, d = edges(p, strip); L = lightmap(p); al = enc(p['albedo']); sky = i == 0; n = p['nrm']
    sheet = hx('f0e4c8') * (1 - .10 * (fbm(h, w, 300 * q, 1)[..., None] - .3)) * (1 - .05 * noise(h, w, 3, 2, 9)[..., None]); fox = sst(.62, .8, fbm(h, w, 140 * q, 20))[..., None]; sheet = sheet * (1 - fox * np.array([.05, .10, .2]))
    dark = np.clip(1 - L * (.42 + .58 * lum(al) ** .7), 0, 1); skin = np.abs(p['albedo'] - C['skin']).sum(-1) < .02; dark = np.where(sky, 0, np.where(skin, dark * .42, dark)); grd = (i < 6.5) & ~sky; dark = np.where(grd, dark * .72, dark)
    bend = 46 * n[..., 2] + 30 * n[..., 0]; wv = 2.2 * np.sin(x / 90) + 2 * np.sin(x / 41 + y / 60)
    v1 = np.where(grd, y + wv, y * .82 + x * .57 + bend); v2 = np.where(grd, y * .8 - x * .6, y * .5 - x * .87 + bend)
    t1 = np.abs((v1 / 8.5) % 1 - .5) * 2; t2 = np.abs((v2 / 8.5) % 1 - .5) * 2
    ink = np.maximum(sst(-.12, .12, (dark - .16) * 1.12 - t1), sst(-.12, .12, (dark - .44) * 1.3 - t2))
    wat = (i == 4) | (i == 5); ink = np.where(wat, np.maximum(ink * .6, sst(-.1, .1, .28 + .2 * np.sin(x / 130 + y / 17) - np.abs((y / (11 if strip else 12)) % 1 - .5) * 2)), ink)
    if not strip:  # engraved sky: ruled lines that open up into clouds
        cl = noise(h, w, 330 * q, 62 * q, 41) * .6 + fbm(h, w, 240 * q, 40) * .4; top = sst(520, 0, y); s = np.abs((y / 9) % 1 - .5) * 2; ink = np.where(sky, sst(-.12, .12, (.10 + .22 * top) * sst(.60, .40, cl) - s), ink)
    lines = np.maximum(widen(e, max(1, int(2.4 * q))) * 1., np.maximum(widen(f, 1) * .8, p['hair'] * .85))
    wash = mix(np.ones(3) * lum(al)[..., None], al, .62); wash = np.clip(wash * .55 + .52, 0, 1); wash = mix(wash, np.ones(3), sst(.82, 1.05, L) * .45); wash = np.where(sky[..., None], hx('eef0ee') if not strip else 1., wash)
    pool = .82 + .3 * fbm(h, w, 190 * q, 60); wash = 1 - (1 - wash) * pool[..., None] * 1.12; wash = sh(wash, int(3 * q), int(4 * q))
    im = sheet * wash; im = mix(im, hx('2b2119'), np.clip(np.maximum(ink * .78, lines * .92), 0, 1))
    b = np.minimum(np.minimum(x, 3200 - x), np.minimum(y, (h / q) - y)); im = np.where((b < 44)[..., None], sheet, im); im = np.where((((b > 44) & (b < 49)) | ((b > 32) & (b < 35)))[..., None], hx('2b2119'), im)
    return down(im)

# 2 ---------------------------------------------------------------- museum diorama
def style2(strip):
    p = scene_passes(strip, ['mini'], 40 if DRAFT else 160, dof=.55, light=dict(sun=4.2, amb=.55, col=(1, .84, .62), sky=(.55, .68, 1), rot=(50, 0, -48), ang=5)); a = p['a_mini'][..., None]; c = p['mini']; h, w = c.shape[:2]; y = np.linspace(0, 1, h)[:, None]
    c = c * 1.05; c = c * (1 + c * .18) / (1 + c * .62) * 1.22  # soft shoulder
    if strip:
        v = np.linspace(-1, 1, w)[None]; bg = hx('2f2a26')[None, None] * (1.25 - .5 * v[..., None] ** 2) * (1.1 - .3 * y[..., None])
    else:  # a painted backdrop: brushy clouds on a curved board
        cl = sst(.46, .66, fbm(h, w, w * .16, 5) * .75 + noise(h, w, w * .11, h * .035, 9) * .35); bg = mix(hx('6fa6c4'), hx('e9dfc6'), sst(0, .27, y) * np.ones((h, w))); bg = mix(bg, hx('f5ecda'), cl * .75); bg = bg * (.97 + .06 * noise(h, w, 9, 2.5, 3)[..., None])
    c = p['mini'] / np.maximum(a, .004) * 1.05; c = c * (1 + c * .18) / (1 + c * .62) * 1.22; im = enc(c) * np.clip(a, 0, 1) + bg * (1 - np.clip(a, 0, 1)); yy, xx = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]
    if not strip: im = im * (1 - .22 * np.clip(xx ** 2 * .7 + yy ** 2 * .6 - .25, 0, 1))[..., None]
    return im

# 3 ---------------------------------------------------------------- japanese woodblock
PAL = [hx(c) for c in '7f9e55 5e8150 3c6650 e2c589 f1e2b8 4d8ea0 2f6a8c 8a6242 b98552 5e4230 efe4cc c9bfa8 a9a294 c1472f 8e2f2a d99a3c eab98f 33302f 7a559b b495c8 2e7a66 e79aa8 f0e8d6 41668a e27f3f 9cc4c8'.split()]
def style3(strip):
    p = scene_passes(strip, G5, 48, light=dict(sun=3.6, amb=.6, ang=.6)); i = p['id'][..., 0]; h, w = i.shape; q = w / 3200; y, x = np.mgrid[0:h, 0:w].astype(np.float32); y /= q; x /= q; sky = i == 0
    e, f, d = edges(p, strip, .5); L = lightmap(p); al = enc(p['albedo']); best = np.full(i.shape, 9.); flat = np.zeros_like(al)
    for c in PAL: k = ((al - c) ** 2).sum(-1); m = k < best; best = np.where(m, k, best); flat[m] = c
    grain = np.sin((y + 26 * noise(h, w, 700 * q, 60 * q, 3) * 6) / 5.2) * .5 + .5; grain = grain * noise(h, w, 260 * q, 5 * q, 8)
    shd = (L < .52) & (np.abs(p['albedo'] - C['skin']).sum(-1) > .02); im = np.where(shd[..., None], flat * hx('7f8fc0') * 1.02, flat); hi = (L > .93) & (i > 9); im = np.where(hi[..., None], mix(flat, hx('f6ecd2'), .22), im)
    if not strip:
        z = p['pos']; sea = i == 5; t = sst(20, 180, z[..., 1]); im = np.where(sea[..., None], mix(hx('2c5f86'), hx('a9c9c4'), t), im)
        wv = np.abs(((z[..., 1] * 1.0 + .35 * np.sin(z[..., 0] * 1.4)) / 2.3) % 1 - .5) < .05; im = np.where((sea & wv & (z[..., 1] < 46))[..., None], hx('e8e4d0'), im)
        r = np.hypot((z[..., 0] - POND[0]) / POND[2], (z[..., 1] - POND[1]) / POND[3]); pw = (i == 4); im = np.where(pw[..., None], mix(hx('6fb0b0'), hx('2c6288'), sst(1.05, .25, r)), im); im = np.where((pw & (np.abs((r * 6 + .15 * np.sin(z[..., 0] * 5)) % 1 - .5) < .045))[..., None], hx('dfe6d2'), im)
        far = (z[..., 1] > 60) & (i > 9); im = np.where(far[..., None], mix(hx('4f7f8c'), hx('b9cdbf'), sst(9, 0, z[..., 2])), im)
        gr = i == 1; im = np.where(gr[..., None], mix(hx('b9b45c'), hx('3f7f68'), sst(-7, 9, z[..., 1])) * np.where(shd[..., None], hx('8a9cc4'), 1.), im)
        s = mix(hx('27507c'), hx('9cc0c4'), sst(0, 200, y)); s = mix(s, hx('f0c9a0'), sst(130, 330, y)); s = mix(s, hx('e58f6b'), sst(300, 420, y))
        for cy, cx, l in ((95, 700, 620), (150, 1000, 420), (120, 2450, 560), (178, 2150, 380), (60, 1750, 330)): s = np.where((np.hypot(np.maximum(np.abs(x - cx) - l, 0), y - cy) < 17)[..., None], hx('f3e8cf'), s)
        im = np.where(sky[..., None], s, im)
    else: im = np.where(sky[..., None], mix(hx('efe3c6'), hx('d9b98a'), sst(330, 640, y)), im)
    im = im * (1 - .13 * grain[..., None]); im = sh(im, int(2 * q), int(3 * q)); sp = noise(h, w, 2.2, 2.2, 5) > .965; im = np.where(sp[..., None], im * .5 + hx('f0e6cc') * .5, im)
    near = d < (24 if not strip else 1e9); ln = np.where(near, widen(e, max(1, int(2.2 * q))), e) | (widen(f, max(1, int(1.2 * q))) & near) | p['hair']; im = np.where(ln[..., None], hx('1f2a44'), im)
    pap = hx('f1e7cf') * (1 - .06 * fbm(h, w, 200 * q, 2)[..., None]); b = np.minimum(np.minimum(x, 3200 - x), np.minimum(y, h / q - y)) + 3 * noise(h, w, 40 * q, 40 * q, 7); im = np.where((b < 40)[..., None], pap, im)
    return down(im)

# 4 ---------------------------------------------------------------- 1997 cartridge
def style4(strip):
    p = scene_passes(strip, ['low', 'id', 'pos'], 1, low=True); c = enc(p['low']); i = p['id'][..., 0]; h, w = i.shape; y, x = np.mgrid[0:h, 0:w]; z = p['pos']
    if not strip:
        d = np.hypot(z[..., 1] - CAM.y, z[..., 0]); fog = np.where(i > 0, sst(24, 78, d) * .85, 0); t = y / h; s = mix(hx('3f78d8'), hx('bfe0f4'), sst(0, .23, t)); cl = fbm(h, w, 90, 12); s = mix(s, np.ones(3), sst(.5, .62, cl) * .8)
        g = lambda cx, cy, r: sst(1, .55, np.hypot((z[..., 0] - cx) / r, (z[..., 1] - cy) / r)) * (i < 6.5) * (i > 0) * .5
        for a in ((-1.75, -6.35, .75), (-6, -1.6, 2), (-9.2, 1, 1.9), (4.6, 1.6, 1.7), (12.4, 1.8, 2), (1.7, -6.9, .7), (-6.4, -6.4, .9), (.75, -4.9, .75), (-.3, -6.2, .3), (4.0, -6.0, .25), (-8.6, -5.4, .7), (3.3, -7, .6)): c = c * (1 - g(*a))[..., None]
        wt = (i == 4) | (i == 5); rp = np.sin(z[..., 0] * 5 + 2 * np.sin(z[..., 1] * 4)) + np.sin(z[..., 1] * 9 + z[..., 0] * 2); c = np.where((wt & (rp > 1.35) & (d < 45))[..., None], c * .4 + .6, c)
        c = mix(c, hx('bfe0f4'), fog); c = np.where((i == 0)[..., None], s, c)
    else: c = np.where((i == 0)[..., None], mix(hx('243a86'), hx('1a1f4a'), y / h) + ((x // 8 + y // 8) % 2)[..., None] * .025, c)
    c = np.clip((c - .5) * 1.12 + .52, 0, 1); g = lum(c)[..., None]; c = np.clip(g + (c - g) * 1.22, 0, 1)
    by = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16; c = np.floor(c * 23 + by[y % 4, x % 4][..., None] * .9 + .05) / 23
    k = W // w; return np.clip(np.repeat(np.repeat(c, k, 0), k, 1), 0, 1)

# 5 ---------------------------------------------------------------- cloisonne enamel, gold wire between glass cells
def style5(strip):
    p = scene_passes(strip, ['albedo', 'id', 'pos', 'nrm', 'gloss'], 48, light=dict(sun=2.6, amb=.9, col=(1, .9, .75), sky=(.7, .78, 1), ang=9)); i = p['id'][..., 0].copy(); h, w = i.shape; q = w / 3200; y, x = np.mgrid[0:h, 0:w].astype(np.float32); y /= q; x /= q; sky = i == 0; z = p['pos']
    def scal(u, v, r):  # fish scale cells, returns a cell number and how far down the scale we are
        row = np.floor(v / (r * .5)); best = np.zeros(u.shape); dd = np.zeros(u.shape); done = np.zeros(u.shape, bool)
        for k in (2, 1, 0):
            rr = row - k; ox = np.where(rr % 2 == 0, 0, r); cx = np.round((u - ox) / (2 * r)) * 2 * r + ox; cy = rr * r * .5; dst = np.hypot(u - cx, v - cy); m = (dst < r) & ~done; best = np.where(m, rr * 1000 + np.round(cx / r) * 7 + .5, best); dd = np.where(m, dst / r, dd); done |= m
        return best, dd
    al = enc(p['albedo']); g = lum(al)[..., None]; al = np.clip(g + (al - g) * 1.45, 0, 1) ** 1.12; e, f, d = edges(p, strip, .5); tone = np.ones(i.shape)
    cells = np.zeros(i.shape)
    if not strip:
        gr = i == 1; c, dd = scal(z[..., 0], z[..., 1] * -.62, 1.15); cells = np.where(gr, c, cells); al = np.where(gr[..., None], mix(hx('1f7a52'), hx('86bb4a'), dd ** 1.5), al)
        wt = (i == 4) | (i == 5); r = np.where(i == 5, 3.2, .62); c1, d1 = scal(z[..., 0], -z[..., 1], .62); c2, d2 = scal(x, y * 2.6, 130.); cells = np.where(i == 4, c1, np.where((i == 5), c2, cells)); dw = np.where(i == 4, d1, d2); al = np.where(wt[..., None], mix(hx('0f4f8c'), hx('4cc0c4'), dw ** 1.6), al)
        c, dd = scal(x, y, 150.); cells = np.where(sky, c, cells); t = sst(0, 430, y); al = np.where(sky[..., None], mix(mix(hx('1a2560'), hx('3f58b0'), dd ** 2), mix(hx('c4507a'), hx('f4b070'), dd ** 2), t), al)
    ce = (np.abs(cells - sh(cells, 0, 1)) > .5) | (np.abs(cells - sh(cells, 1, 0)) > .5); same = (np.abs(i - sh(i, 0, 1)) < .5) & (np.abs(i - sh(i, 1, 0)) < .5); ce &= same; ce &= (d < 34) | (i == 0) | (i == 5)
    ga = p['albedo'] * 1.0; base = np.maximum(ga, .03); shade = lum(p['gloss']) / np.maximum(lum(base), .03); shade = np.where(sky, 1, np.clip(shade, 0, 1.6)); refl = np.clip(p['gloss'] - base * 1.25, 0, 1)
    im = al * (.42 + .58 * np.clip(shade / np.percentile(shade[~sky], 80), 0, 1.25))[..., None] + np.where(sky[..., None], 0, refl * .35); im = im * (.94 + .1 * fbm(h, w, 60 * q, 3)[..., None])
    im = np.where(((i > 9) & (z[..., 1] > 60) & (not strip))[..., None], al * (.5 + .5 * np.clip(shade, 0, 1.1))[..., None], im)
    if strip: im = np.where(sky[..., None], hx('14183a') * (1.25 - y / 900)[..., None], im)
    big = widen(e & (d < 60) if not strip else e, max(1, int(3.2 * q))) | widen(e, 1); wire = np.maximum(blur((big).astype(np.float32), max(1, int(2 * q))), blur(widen(ce | (f & (d < 26 if not strip else True)), max(1, int(1.4 * q))).astype(np.float32), 1) * .95); wire = np.maximum(wire, p['hair'] * .5)
    gx = wire - sh(wire, 3, 3); sp = np.clip(.52 + gx * .9 + .22 * np.sin((x + y * .6) / 260), 0, 1); gold = mix(hx('7a4a14'), hx('f0c25a'), sst(.1, .7, sp)); gold = mix(gold, hx('fff3c4'), sst(.78, 1., sp)); im = mix(im * (1 - .35 * sst(0, .3, sh(wire, 4, 4)))[..., None], gold, sst(.3, .6, wire))
    return down(im)

INK = {1: hx('2b2119'), 2: hx('e8c987'), 3: hx('1f2a44'), 4: hx('ffe14a'), 5: hx('f0c25a')}
if __name__ == '__main__':
    for STYLE in WHICH:
        fn = globals()['style%d' % STYLE]; a = fn(False); b = fn(True); save(STYLE, a, b, INK[STYLE])
    print('STYLES DONE')
