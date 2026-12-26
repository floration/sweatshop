# The fishing moment of the game (test picture 26) in style 2, the painted diorama, and in style 2G, the marionettes.
# Same island, camera and things in the same spots as in the game. styles.req: "final fish" (or "draft fish 2", "draft fish 2G")
import bpy, sys, os, math, random, inspect
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as st
from styles import T, R, S, C, hexc, hx, mix, sst, noise, fbm, enc, blur, curve, DRAFT
from mathutils import Vector, Matrix

W, H = 1280, 720; WL = -.35; pi = math.pi; only = [a.upper() for a in st.args if a.upper() in ('2', '2G', '2H')] or ['2', '2G']; K = None  # K is makeshift.py for 2H, the props made of household things
C.update({k: hexc(v) for k, v in dict(awn='d9483a', awnw='fbf4e6', blue2='5b8fc4', capg='4c9a6a', brim='ecc92f', dskin='8a5a3c', blond2='d9a84a', dress2='6f86d6').items()})

# ------------------------------------------------------------------ the island, as in export.py
POND = (17., -4., 6., 3.8)
def coast(x, y): a = np.arctan2(y * 1.35, x); return (1 - np.hypot(x / 42, y / 31) + .05 * np.sin(3 * a + 1) + .035 * np.sin(5 * a + 2.3) + .015 * np.sin(11 * a)) * 31
def pondr(x, y): a = np.arctan2(y - POND[1], x - POND[0]); return np.hypot((x - POND[0]) / POND[2], (y - POND[1]) / POND[3]) * (1 + .05 * np.sin(3 * a + .7))
FLAT = [(0, 13.5, 7.5, 6.5, .52), (13.5, 8, 4, 3, .5), (-15, 11, 4.2, 3.6, .55), (30, 9, 4, 3.4, .5)]
def height(x, y):
    x = np.asarray(x, float); y = np.asarray(y, float); d = coast(x, y); h = np.interp(d, [-16, -8, -3, 0, 2.5, 5, 8, 100], [-3.4, -2.6, -1.3, -.37, .0, .26, .5, .5]); inl = sst(5, 12, d)
    h = h + inl * (.16 * np.sin(x * .24 + 1) * np.cos(y * .27) + .07 * np.sin(x * .61 + y * .4)) + inl * (3.4 * np.exp(-((x + 25) ** 2 / 70 + (y - 20) ** 2 / 26)) + 1.5 * np.exp(-((x - 20) ** 2 / 60 + (y - 21) ** 2 / 20)))
    for cx, cy, rx, ry, z in FLAT: e = np.hypot((x - cx) / rx, (y - cy) / ry); h = h + (z - h) * sst(1.35, .9, e)
    e = pondr(x, y); h = h + (.08 - h) * sst(1.75, 1.12, e); return h - 1.15 * np.clip((1.14 - e) / .5, 0, 1) ** 1.1
PATHS = [[(0, 9), (0, 5), (1, 1), (.5, -4), (-1, -10), (-1, -17), (0, -24)], [(1, 2), (6, 3.6), (10, 4.4), (14, 4.6), (22, 4), (27, 1), (29, -5), (32, -8.6), (40, -9)], [(0, 4), (-6, 4), (-12, 5.6), (-15, 7.4)], [(-10, 5), (-17, 5), (-21, 9), (-23, 14)], [(22, 4), (27, 5), (30, 6)], [(-1, -8), (-9, -9.5), (-18, -8), (-25, -5)]]
PP = np.array([p[:2] for q in PATHS for p in curve([(a, b, 0) for a, b in q], 14)])
def fields(x, y):  # above 0 is path, sand
    d = np.full(len(x), 99.)
    for p in PP: d = np.minimum(d, np.hypot(x - p[0], y - p[1]))
    w = .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6); path = np.maximum(.95 - d, 3.4 - np.hypot(x, y - 5.2)) - w * .5; sand = np.maximum((.17 - height(x, y)) * 3.2, (1.42 - pondr(x, y)) * 2.2) - w * .4; return path, sand
def kind(x, y): p, s = fields(x, y); return np.where(s > 0, 3, np.where(p > 0, 2, 1))

# ------------------------------------------------------------------ the game's camera
ME = np.array((18., -9.5)); MEZ = float(height(*ME)); LOOK = Vector((ME[0], ME[1], MEZ + 1.15)); CAM = LOOK + Vector((math.sin(.5) * math.cos(.42), -math.cos(.5) * math.cos(.42), math.sin(.42))) * 8.5
FF = (LOOK - CAM).normalized(); FR = FF.cross(Vector((0, 0, 1))).normalized(); FU = FR.cross(FF); BOB = Vector((17., -4.5, WL + .03))
def ground_at(sx, sy, z=None):
    """the spot on the ground behind a pixel of the game's picture"""
    d = FF + FR * ((sx / W * 2 - 1) * .64) + FU * ((1 - sy / H * 2) * .36); p = CAM
    if z is not None: return p + d * ((z - p.z) / d.z)
    t = 2.
    while t < 90 and (p + d * t).z > float(height((p + d * t).x, (p + d * t).y)): t += .02
    return p + d * t

AX, AY = CAM.x + 6 * math.sin(.5), CAM.y - 6 * math.cos(.5)  # the fan starts behind the camera, so the lower corners are covered too
def terrain():
    """a fan of quads around the camera, all about the same size in the picture"""
    a = np.radians(np.arange(-36, 36.01, .2 if DRAFT else .11)) + .5; n = 260 if DRAFT else 430; r = 6 + 3.2 * (75 / 3.2) ** (np.arange(n) / (n - 1)); A, D = np.meshgrid(a, r); X = AX - np.sin(A) * D; Y = AY + np.cos(A) * D; q = np.stack([X, Y], -1).reshape(-1, 2); lim = np.repeat(r * .004, len(a))[:, None]
    I = np.arange(len(q)).reshape(X.shape); F = np.stack([I[:-1, :-1], I[1:, :-1], I[1:, 1:], I[:-1, 1:]], -1).reshape(-1, 4); c = q[F].mean(1); m = kind(c[:, 0], c[:, 1])
    lo = np.full(len(q), 99); hi = np.zeros(len(q), int)
    for k in range(4): np.minimum.at(lo, F[:, k], m); np.maximum.at(hi, F[:, k], m)
    b = np.where(lo != hi)[0]; p = q[b].copy(); f = lambda p: np.where(hi[b] == 3, fields(p[:, 0], p[:, 1])[1], fields(p[:, 0], p[:, 1])[0])  # pull the corners onto the real border
    for _ in range(4): v = f(p); gx = (f(p + [.01, 0]) - v) / .01; gy = (f(p + [0, .01]) - v) / .01; g2 = np.maximum(gx * gx + gy * gy, .05); p -= np.clip(np.stack([v * gx / g2, v * gy / g2], 1), -lim[b], lim[b])
    q[b] = p; V = np.concatenate([q, height(q[:, 0], q[:, 1])[:, None]], 1); area = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])[:, 2]; F = F if np.median(area) > 0 else F[:, ::-1]
    for i, n_ in ((1, 'grass'), (2, 'path'), (3, 'sand')):
        k = np.where(m == i)[0]; u, inv = np.unique(F[k], return_inverse=True); st.B.add(V[u], inv.reshape(-1, 4).tolist(), C[n_], i, True)

# ------------------------------------------------------------------ props
def place(x, y, rot, s, fn, z=None):
    st.B.push(T(x, y, float(height(x, y)) if z is None else z) @ R(rot) @ S(s)); k = st.height; st.height = lambda x, y: 0.
    fn(); st.height = k; st.B.pop()
def stall():
    box, tube = st.box, st.tube; box((0, -.35, .46), (3.0, .75, .92), C['wood']); box((0, -.38, .96), (3.2, .95, .09), C['wood2']); box((0, -.735, .5), (2.7, .03, .55), C['awnw'])
    for x in (-1.45, 1.45): tube([(x, -.62, 0), (x, -.62, 2.35)], .06, C['wood2'], 10); tube([(x, 1.2, 0), (x, 1.2, 2.75)], .06, C['wood2'], 10)
    n = 8; w = 3.5 / n
    for i in range(n):
        x = -1.75 + i * w; c = C['awn'] if i % 2 == 0 else C['awnw']; V = [(x, -1.15, 2.22), (x + w, -1.15, 2.22), (x + w, 1.3, 2.82), (x, 1.3, 2.82)]; st.B.add(V, [(0, 1, 2, 3)], c, None, False); st.B.add([(a, b, z - .03) for a, b, z in V], [(3, 2, 1, 0)], c, None, False)
        q = [(x + w / 2 - w / 2 * math.cos(a), -1.15, 2.22 - .24 * math.sin(a)) for a in np.linspace(0, pi, 9)]; st.B.add(q, [tuple(range(9))[::-1]], c, None, False); st.B.add([(a, b + .02, z) for a, b, z in q], [tuple(range(9))], c, None, False)
    for i in range(9): st.ball((-1.1 + .14 * (i % 3), -.54 + .14 * (i // 3), 1.09), .08, C['apple'], 12)
def dock():
    for i in range(14): st.box((.15 + i * .27, 0, .1), (.24, 1.7, .07), C['wood'] if i % 2 else C['wood'] * .85)
    for px in (.2, 1.7, 3.2):
        for s in (-1, 1): st.tube([(px, s * .8, -1.4), (px, s * .8, .42)], .085, C['wood2'], 12)
def bench():
    for y in (-.16, 0, .16): st.box((0, y, .42), (1.5, .14, .05), C['wood'])
    for z in (.64, .82): st.box((0, .27, z), (1.5, .05, .13), C['wood'])
    for x in (-.62, .62): st.box((x, 0, .2), (.07, .42, .42), C['black']); st.box((x, .27, .46), (.07, .06, .92), C['black'])
def fence():
    for i in range(7):
        st.box((i, 0, .32), (.12, .12, .8), C['white'])
        for z in (.28, .5): st.box((i + .5, 0, z), (1., .05, .1), C['white'])
def lamp(): st.lathe([(.13, 0), (.13, .14), (.05, .2), (.045, 2.1), (.1, 2.15)], C['black'], 14); st.lathe([(.1, 2.15), (.16, 2.5)], C['lamp'], 6, smooth=False); st.lathe([(.22, 2.5), (.03, 2.72)], C['black'], 6, smooth=False)
def reeds(sd):
    def f():
        r = random.Random(sd); C = {k: v * 1.03 for k, v in st.C.items()}  # not quite leaf green, or leaf crumbs grow on it
        for i in range(6): x, y, h = r.uniform(-.35, .35), r.uniform(-.3, .3), r.uniform(.8, 1.3); st.tube([(x, y, -.5), (x + .03, y, h * .6 - .1), (x + r.uniform(-.1, .1), y, h)], [.022, .02, .012], C['leaf'], 6); st.ball((x + .02, y, h * .84), (.05, .05, .15), C['bark'], 12)
        for i in range(9): a = r.uniform(0, 6.28); x, y = .3 * math.cos(a), .25 * math.sin(a); st.tube([(x, y, -.3), (x * 1.3, y * 1.3, .35), (x * 1.9, y * 1.9, .62)], [.03, .024, .003], C['leaf2'], 5)
    return f
def tuft():
    r = random.Random(3)
    for k in range(9): a = r.uniform(0, 6.28); l = r.uniform(.2, .36); q = r.uniform(.04, .16); st.tube([(.04 * math.cos(a), .04 * math.sin(a), -.03), (q * .6 * math.cos(a), q * .6 * math.sin(a), l * .6), (q * 1.5 * math.cos(a), q * 1.5 * math.sin(a), l)], [.024, .018, .003], C['leaf2'] * 1.03, 5)
def flower(col):
    def f():
        for j, (x, y, h) in enumerate(((0, 0, .34), (.16, .1, .26), (-.13, .12, .22))):
            st.tube([(x, y, -.02), (x + .02, y, h)], .014, C['leaf'] * 1.03, 6); st.B.push(T(x + .02, y, h) @ R(28, 'X') @ R(j * 25))
            for k in range(6): a = k * pi / 3; st.ball((.062 * math.cos(a), .062 * math.sin(a), .008), (.044, .044, .016), C[col], 10)
            st.ball((0, 0, .02), (.032, .032, .022), C['gold'] if col != 'gold' else C['bark'], 8); st.B.pop()
    return f
def lily():
    a = np.linspace(.3, 6.0, 26); st.B.add([(0, 0, 0)] + [(.36 * math.cos(t), .36 * math.sin(t), .012) for t in a], [tuple(range(27))], C['lily'], None, False)
    for k in range(8): b = k * pi / 4; st.ball((.12 + .07 * math.cos(b), .07 * math.sin(b), .06), (.06, .03, .05), C['pink'], 10)
def rock(): st.ball((0, 0, .16), (.42, .35, .28), C['rock'], 22, .2, 2.2, 4)
def shadow(): st.B.add([(a, b, 0) for a, b in ((-.5, 0), (-.3, .13), (0, .17), (.3, .07), (.5, .17), (.45, 0), (.5, -.17), (.3, -.07), (0, -.17), (-.3, -.13))], [tuple(range(10))[::-1]], C['water'] * .28, None, False)

# ------------------------------------------------------------------ people
G = Vector((-.37, -.26, .88)); TILT = 55  # the right fist, and how far the rod leans forward
def fist(p, m, k=1., thumb=1):
    """a right hand closed around a pole that runs along z: palm on the outside, fingers under it and up the inside, thumb on top"""
    c = C['skin']; st.B.push(T(*p) @ m @ S(k)); st.ball((-.050, -.018, 0), (.036, .058, .074), c, 22)
    for i in range(4): z = -.057 + .038 * i; st.tube(curve([(-.052, -.035, z), (-.022, -.052, z), (.024, -.042, z), (.046, -.004, z), (.030, .026, z)], 4), .0205, c, 10); st.ball((.030, .026, z), .0205, c, 12); st.ball((-.052, -.035, z), .0215, c, 12)
    st.tube(curve([(-.062, .012, -.02), (-.046, .040, .030), (-.016, .046, .072), (.006, .044, .100)], 4), .0225, c, 10); st.ball((.006, .044, .100), .0225, c, 12); st.B.pop()
def rod(tilt):
    """its handle goes through the fist. gives back the tip"""
    st.B.push(T(*G) @ R(tilt, 'X')); P = [(0, .0 - .10 * max(0, (z - .4) / 1.55) ** 2, z) for z in np.linspace(.2, 1.95, 16)]; st.tube([(0, 0, -.36), (0, 0, .24)], .026, C['black'], 14); st.tube(P, [.017 - .0008 * i for i in range(16)], C['wood'], 10)
    for i in (4, 8, 12, 15): x, y, z = P[i]; st.tube([(x + .016 * math.cos(a), y - .02 + .016 * math.sin(a), z) for a in np.linspace(0, 2 * pi, 11)], .004, C['gold'], 5)
    st.B.push(T(0, -.065, .15) @ R(90, 'Y')); K.reel() if K else st.lathe([(.02, -.035), (.055, -.035), (.055, -.026), (.034, -.022), (.034, .022), (.055, .026), (.055, .035), (.02, .035)], C['gold'], 22); st.tube([(0, 0, .03), (0, 0, .07), (.045, 0, .07), (.045, 0, .10)], .008, C['black'], 6); st.B.pop(); st.tube([(0, 0, .15), (0, -.04, .15)], .012, C['gold'], 8); M = st.B.m[-1].copy(); st.B.pop(); return M @ Vector(P[-1])
TIP = [None]
def wrist(tilt): return G + R(tilt, 'X') @ Vector((-.045, -.020, -.075))

def body_of(mod, mark, size, new):  # the curator without the arms holding the net
    s = inspect.getsource(mod.curator); s = s[:s.index(mark)].replace('def curator', 'def body_').replace(size, new)
    if K: a = s.index("st.box((0, 0, 0), (.14, .32, .25)"); s = s[:a] + 'BAG(); ' + s[s.index('B.pop()', a):]  # the bag is a matchbox
    exec(s + '    ARMS()\n    B.pop()\n', vars(mod)); return mod.body_
def arms2():
    c = C['coat']; w = wrist(TILT); st.tube(curve([(-.2, 0, 1.08), (-.355, .055, .90), tuple(w)]), [.09 - .0015 * i for i in range(17)], c, 16); st.ball(tuple(w), (.05, .05, .05), C['skin'], 14); fist(G, R(TILT, 'X')); TIP[0] = rod(TILT)
    st.tube(curve([(.2, 0, 1.08), (.36, -.02, .88), (.20, -.29, .84)]), [.09 - .0012 * i for i in range(17)], c, 16); st.ball((.175, -.31, .845), .05, C['skin'], 16); fist((.105, -.325, .855), R(-42, 'Y') @ S(-1, 1, 1))  # the left one holds the strap
    st.tube(curve([(-.2, -.02, 1.13), (-.10, .222, 1.02), (.12, .272, .84), (.31, .10, .64)]), [(.035, .02)] * 25, C['bag'], 8)
def arms_hang():
    for s in (-1, 1): st.tube(curve([(s * .2, 0, 1.08), (s * .32, -.01, .88), (s * .33, -.09, .70)]), [.09 - .0012 * i for i in range(17)], C['coat'], 14); st.ball((s * .33, -.11, .64), (.055, .06, .075), C['skin'], 14)
def recolored(cols, fn):
    k = {a: C[a] for a in cols}; C.update({a: C[b] for a, b in cols.items()}); fn(); C.update(k)
def woman2():
    st.B.push(R(200)); st.lathe([(.40, .24), (.33, .5), (.25, .8), (.23, .98), (.2, 1.12), (.1, 1.2)], C['dress2'], 30); st.lathe([(.262, .78), (.268, .81), (.258, .84)], C['white'], 26); st.ball((0, 0, 1.45), (.26, .25, .25), C['skin'], 30); st.ball((0, -.258, 1.40), .035, C['skin'], 12)
    for s in (-1, 1): st.tube([(s * .12, 0, .3), (s * .12, 0, .1)], .07, C['skin'], 12); st.ball((s * .12, -.06, .08), (.1, .17, .08), C['door'], 16); st.ball((s * .095, -.238, 1.455), (.026, .018, .04), C['black'], 12); st.tube(curve([(s * .19, 0, 1.08), (s * .31, -.02, .88), (s * .30, -.10, .72)]), .075, C['dress2'], 12); st.ball((s * .30, -.12, .66), .06, C['skin'], 12)
    for i in range(26): t = i / 26; z = 1.38 + .34 * t; r = .27 * math.sqrt(max(.02, 1 - ((z - 1.46) / .32) ** 2)); a = i * 2.39996; y = r * math.sin(a) + .06; (y > -.02 or z > 1.62) and st.ball((r * math.cos(a), y, z), .098, C['blond2'], 14)
    st.B.pop()

# ------------------------------------------------------------------ everything
FACE = 28.65  # turns flat scenery to the camera
def scene(M):
    B = st.B; terrain(); a = np.linspace(0, 2 * pi, 40, False); B.push(T(0, 0, -.09 if M else 0)); B.add([(POND[0] + 1.14 * POND[2] * math.cos(t), POND[1] + 1.14 * POND[3] * math.sin(t), WL) for t in a], [tuple(range(40))], C['water'], 4, False); B.pop()
    if M:
        B.push(T(10, 2, .1) @ S(2.6, 2.2, 1)); B.add([(0, 0, 0)] * 4, [(0, 1, 2, 3)], C['sea'], 5, False); B.pop(); X, Z = np.meshgrid(np.arange(-60, 60, .3), np.linspace(-3, 26, 12)); V, F = M.grid(X, 44 + .25 * np.sin(X * 1.1 + .7 * np.sin(X * .5)), Z); B.add(V, F, C['sky'])
    else:
        for x0, x1, y0, y1 in ((-300, 300, 22, 400), (-300, -34, -40, 22)): B.add([(x0, y0, WL), (x1, y0, WL), (x1, y1, WL), (x0, y1, WL)], [(0, 1, 2, 3)], C['sea'], 5, False)
    flat = FACE if M else 0; place(0, 14, 0, 1.3, lambda: st.museum(0, 0), .52); place(-15, 11, 14, 1.3, lambda: st.house(0, 0, 0, C['wall'], C['roof'])); place(13.5, 8, 0, 1.15, stall)
    xs = np.linspace(4, 11.6, 800); h = height(xs, np.full(800, -3.5)); pd = float(xs[np.where(h > -.02)[0][-1]]); place(pd - .8, -3.5, 0, 1, dock, 0); place(11.6, -9.4, 170, 1, bench); place(4.0, 3.2, -70, 1, bench); place(21.5, 7.2, 0, 1, fence); place(4.3, 7.6, 0, 1, lamp); place(9.5, 5.8, 0, 1, lamp)
    for i, (x, y, s) in enumerate(((22, 9.5, 1.15), (8, 14, 1.2), (-7.5, 10.5, 1.1), (6, -10.5, 1.05), (10.5, -14, 1.1), (-8, -4, 1.05))): place(x, y, flat, s, lambda: st.tree(0, 0, 1, i == 5, i))
    for i, (x, y, s) in enumerate(((-3, 21, 1.3), (6, 22, 1.2), (12, 23, 1.35), (-20, 8, 1.2), (-23, 3, 1.3))): place(x, y, flat, s, lambda: st.pine(0, 0, 1, i))
    for i, (sx, sy, s) in enumerate(((436, 150, .95), (1110, 104, 1.1), (15, 200, 1.0), (640, 92, .8), (1010, 78, 1.))): p = ground_at(sx, sy); place(p.x, p.y, flat, s, lambda: st.bush(0, 0, 1, i))
    for sx, sy, s in ((512, 143, .9), (293, 203, .5), (962, 640, .0), (1290, 650, .8), (870, 180, .3)):
        if s: p = ground_at(sx, sy); place(p.x, p.y, sx, s, rock)
    for i, (sx, sy, s) in enumerate(((790, 466, 1.05), (830, 474, 1.15), (868, 482, .9), (1050, 492, .75), (1092, 496, 1.05), (1140, 492, 1.1), (1222, 470, 1.1), (1270, 462, 1.1), (1192, 342, 1.1), (1235, 352, 1.05), (1008, 288, .8), (1040, 284, .95))): p = ground_at(sx, sy, -.1); place(p.x, p.y, i * 70, s, reeds(i), -.1)
    for i, (x, y, s) in enumerate(((14.2, -5.8, 1.2), (15.6, -6.3, 1.0), (19.8, -2.2, 1.2), (20.6, -5.2, 1.3), (18.4, -6.2, .9))): place(x, y, i * 80, s, lily, WL + (.07 if M else .02))
    for sx, sy, r, s in () if K else ((738, 322, 200, .75), (883, 323, 95, .6), (965, 405, 150, .95)): p = ground_at(sx, sy, WL); place(p.x, p.y, r, s, shadow, WL + (.14 if M else .012))
    for sx, sy, s in ((265, 372, 1.1), (872, 598, 1.35), (905, 592, .9), (100, 640, 1.), (400, 620, .9), (330, 470, .8), (60, 330, 1.), (700, 640, .8)): p = ground_at(sx, sy); place(p.x, p.y, sx, s, tuft)
    for sx, sy, c in ((765, 160, 'pink'), (985, 185, 'pink'), (750, 202, 'white'), (1228, 222, 'white'), (1048, 118, 'white'), (245, 130, 'white'), (640, 160, 'gold'), (60, 160, 'pink'), (170, 230, 'gold'), (1215, 200, 'pink'), (1130, 215, 'gold'), (330, 590, 'pink'), (1080, 660, 'white'), (40, 580, 'gold')): p = ground_at(sx, sy); place(p.x, p.y, FACE, 1.25, flower(c))
    for sx, sy, z, s, r in ((152, 505, .95, .24, 70), (147, 158, 1.2, .24, 20)):
        p = ground_at(sx, sy, z); recolored(dict(wing='brim', wing2='brim'), lambda: place(p.x, p.y, FACE + r, 1, lambda: (B.push(R(40, 'X') @ S(s)), st.butterfly(34), B.pop()), z))
        if M: M.string((p.x, p.y, z + .03), (.02, .05))
    # the bobber, red above and white below
    if K: K.bobber(BOB + Vector((0, 0, .06))); p = ground_at(520, 505); place(p.x, p.y, 12, 1, K.tackle)
    else: st.ball(tuple(BOB + Vector((0, 0, .06 if M else .02))), .085, C['white'], 20, colf=lambda v: C['apple'] if v[2] > .05 else C['white']); st.tube([BOB, BOB + Vector((0, 0, .19 if M else .15))], .012, C['apple'], 8)
    body = body_of(M, '    # right hand: carved fist', 'S(1.62)', 'S(.98)') if M else body_of(st, '    # the left arm hangs by the bag', 'S(1.34)', 'S(1.04)'); mod = M or st
    mod.ARMS = (lambda: arms2g(M)) if M else arms2; st.height, k = height, st.height; body(ME[0], ME[1], 191.3); p = ground_at(930, 160)
    mod.ARMS = (lambda: hang2g(M)) if M else arms_hang; recolored(dict(coat='blue2', hat='capg', band='capg', skin='dskin', scarf='blue2'), lambda: body(p.x, p.y, 250)); p = ground_at(225, 97)
    if M: exec(inspect.getsource(M.villager).replace('def villager', 'def villager_').replace('S(1.36)', 'S(1.0)'), vars(M)); M.villager_(p.x, p.y, 330)
    else: place(p.x, p.y, 0, 1, woman2)
    st.height = k; b = BOB + Vector((0, 0, .19 if M else .15)); t = TIP[0]; st.tube([t.lerp(b, q) - Vector((0, 0, .75 * 4 * q * (1 - q) * (1 - .35 * q))) for q in np.linspace(0, 1, 26)], .0085, C['white'], 6)

def scalp(M): M.ORIG['ball']((0, .075, 1.70), (.374, .275, .30), C['hair'], 48, .03, 9)  # nobody saw the back of the head before
def arms2g(M):
    scalp(M)
    w = wrist(TILT); cols = ('shirt', 'stripe', 'shirt', 'stripe2'); M.sleeve([(-.20, 0, 1.10), (-.36, .06, .98), (-.41, -.02, .87), tuple(w + Vector((0, .05, -.02)))], cols); st.tube([w + Vector((0, .06, -.02)), w + Vector((.0, -.02, .01))], .034, C['skin'], 14); fist(G, R(TILT, 'X'), 1.12); TIP[0] = rod(TILT)
    M.sleeve([(.20, 0, 1.10), (.37, .03, .97), (.42, -.10, .86), (.36, -.30, .86)], cols); st.tube([(.36, -.28, .86), (.33, -.36, .89)], .034, C['skin'], 14); M.hand((.32, -.40, .95), 1, R(25, 'X') @ R(-10, 'Y'))
    st.tube(curve([(-.19, -.10, 1.145), (-.16, .15, 1.10), (-.02, .285, .93), (.18, .285, .75), (.35, .05, .61)]), [(.035, .014)] * 33, C['bag'], 8)
    M.strings([((-.43, .02, 1.69), (0, 0)), ((.43, .02, 1.69), (0, 0)), (tuple(G + Vector((-.05, .02, .07))), (0, .05)), ((.34, -.38, .93), (.05, .05)), ((.09, .28, 1.06), (0, .3)), ((-.09, .25, 1.10), (0, .3))]); t = st.B.m[-1].inverted() @ TIP[0]; M.string(tuple(t), (0, .1), 9.)
def hang2g(M):
    scalp(M)
    for s in (-1, 1): M.sleeve([(s * .2, 0, 1.10), (s * .36, .02, .97), (s * .42, 0, .84), (s * .42, -.05, .75)], ('shirt', 'shirt')); M.hand((s * .42, -.07, .60), s, R(180, 'Y'))
    M.strings([((-.43, .02, 1.69), (0, 0)), ((.43, .02, 1.69), (0, 0)), ((.42, -.03, .78), (.2, 0)), ((-.42, -.03, .78), (-.2, 0))])

# ------------------------------------------------------------------ loose stuff on the ground
def loose(name, V, per, cols, mat):
    me = bpy.data.meshes.new(name); n = len(V) // per; me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype(np.float32).ravel()); me.loops.add(n * per); me.loops.foreach_set('vertex_index', np.arange(n * per, dtype=np.int32)); me.polygons.add(n); me.polygons.foreach_set('loop_start', np.arange(0, n * per, per, dtype=np.int32)); me.update(calc_edges=True)
    at = me.attributes.new('col', 'FLOAT_COLOR', 'CORNER'); at.data.foreach_set('color', np.repeat(cols, per, 0).astype(np.float32).ravel()); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); me.materials.append(mat); print('STYLE', name, n)
def flock(ob, mat):  # static grass and leaf crumbs, thicker close to the camera
    rng = np.random.default_rng(4); me = ob.data; me.calc_loop_triangles(); tri = np.empty(len(me.loop_triangles) * 3, int); me.loop_triangles.foreach_get('vertices', tri); tri = tri.reshape(-1, 3); pi_ = np.empty(len(tri), int); me.loop_triangles.foreach_get('polygon_index', pi_); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); c = np.array(st.B.c)[pi_]
    P = co[tri]; nr = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(nr, axis=1) / 2; nr /= np.maximum(ar * 2, 1e-9)[:, None]; leaf = np.any([np.abs(c[:, :3] - C[n]).sum(1) < 1e-4 for n in ('leaf', 'leaf2', 'pine')], 0) & (ar > 1e-4); gr = c[:, 3] == 1; dist = np.linalg.norm(P.mean(1) - np.array(CAM), axis=1)
    dens = np.where(gr, np.clip(3400 / np.maximum(1, dist / 7) ** 1.8, 40, 3400), 0) + np.where(leaf, 520, 0); k = np.repeat(np.arange(len(tri)), rng.poisson(ar * dens * (.5 if DRAFT else 1))); n = len(k); r1 = np.sqrt(rng.random(n)); r2 = rng.random(n); p = P[k, 0] * (1 - r1)[:, None] + P[k, 1] * (r1 * (1 - r2))[:, None] + P[k, 2] * (r1 * r2)[:, None]
    g = gr[k]; far = np.clip(dist[k] / 13, .62, 2.4); ln = np.where(g, rng.uniform(.05, .12, n), rng.uniform(.05, .1, n)) * far; wd = np.where(g, .011, .035) * far; d = nr[k] + rng.normal(0, .42, (n, 3)) * np.where(g, .8, 1.6)[:, None]; d /= np.linalg.norm(d, axis=1)[:, None]; s = np.cross(d, rng.normal(0, 1, (n, 3))); s /= np.maximum(np.linalg.norm(s, axis=1), 1e-6)[:, None]
    V = np.stack([p - s * wd[:, None], p + s * wd[:, None], p + d * ln[:, None]], 1).reshape(-1, 3); tint = rng.uniform(.72, 1.3, n)[:, None] + rng.normal(0, .06, (n, 3)); loose('flock', V, 3, np.concatenate([(c[k, :3] * tint).clip(0, 1), np.full((n, 1), 9.)], 1), mat)
def crumbs(mat):  # dyed sawdust
    rng = np.random.default_rng(5); n = 120000 if DRAFT else 420000; r = 3.4 * (45 / 3.4) ** rng.random(n); a = np.radians(rng.uniform(-35, 35, n)) + .5; x = AX - np.sin(a) * (r + 6); y = AY + np.cos(a) * (r + 6); z = height(x, y); ok = z > WL - .05; x, y, z, r = x[ok], y[ok], z[ok], r[ok]; n = len(x); m = kind(x, y); base = np.array([C['grass'], C['grass'], C['path'], C['sand']])[m]; col = base * rng.uniform(.6, 1.45, (n, 1)); k = (m == 1) & (rng.random(n) < .22); col[k] = np.array([hexc('b79a5c'), hexc('5d7434'), hexc('9aa552')])[rng.integers(0, 3, k.sum())]
    q = rng.uniform(.010, .026, n) * (r / 11) ** .8; a = rng.random(n) * 6.28; t = rng.uniform(0, .9, n) * q; P = np.stack([x, y, z + .008], 1); V = np.stack([P + np.stack([q * np.cos(a + b) * w, q * np.sin(a + b) * w, t * s], 1) for b, w, s in ((0, 1.5, 1), (1.7, .6, .4), (3.14, 1.4, .2), (4.8, .6, .9))], 1).reshape(-1, 3); loose('crumbs', V, 4, np.concatenate([col.clip(0, 1), np.ones((n, 1))], 1), mat)

def camera(sc, stop, w=W, h=H):
    c = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); sc.camera = o; c.clip_end = 1000; c.angle = 2 * math.atan(.64); o.location = CAM; o.rotation_euler = FF.to_track_quat('-Z', 'Y').to_euler(); c.dof.use_dof = True; c.dof.focus_distance = 9.3; c.dof.aperture_fstop = stop; sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.resolution_percentage = 100
def closeup(sc, name, tone):  # to check the hands
    o = sc.camera; t = Vector((ME[0] + .25, ME[1] + .1, MEZ + 1.0))
    for i, p in enumerate((Vector((2.1, -1.5, .9)), Vector((-1.6, 2.6, .5)))): o.location = t + p; o.rotation_euler = (-p).to_track_quat('-Z', 'Y').to_euler(); o.data.angle = math.radians(44); o.data.dof.use_dof = False; sc.render.resolution_x = sc.render.resolution_y = 640; save(os.path.join(st.OBJ, 'fish_%s_%d.png' % (name, i)), tone(st.shoot(sc, 'close', 48, False)))
    for i, (sx, sy, k) in enumerate(((155, 330, 3.2), (500, 262, 4.6), (850, 470, 3.6), (340, 580, 1.8), (752, 335, 1.6), (1010, 440, 2.6), (560, 50, 7.), (20, 190, 3.), (1200, 150, 4.)) if K else ()):  # and the props
        t = BOB + Vector((0, 0, .1)) if i == 4 else ground_at(sx, sy) + Vector((0, 0, .35)); p = (CAM - t).normalized() * k; o.location = t + p; o.rotation_euler = (-p).to_track_quat('-Z', 'Y').to_euler(); save(os.path.join(st.OUT, 'makeshift_%s.png' % ('bench', 'dock')[i]) if i < 2 else os.path.join(st.OBJ, 'fish_%s_p%d.png' % (name, i)), tone(st.shoot(sc, 'close', 160 if i < 2 else 48, False)))

# ------------------------------------------------------------------ the game's interface on top
def load(path):
    b = bpy.data.images.load(path, check_existing=False); w, h = b.size; a = np.empty(w * h * 4, np.float32); b.pixels.foreach_get(a); bpy.data.images.remove(b); return a.reshape(h, w, 4)[::-1, :, :3].copy()
def save(path, im):
    h, w = im.shape[:2]; o = np.ones((h, w, 4), np.float32); o[..., :3] = np.clip(im[..., :3], 0, 1); b = bpy.data.images.new('out', w, h, alpha=False); b.colorspace_settings.name = 'sRGB'; b.pixels.foreach_set(o[::-1].ravel()); b.filepath_raw = path; b.file_format = 'PNG'; b.save(); print('STYLE', path)
HUD = [(24, 20, 153.5, 72), (24, 80, 129, 112), (918, 20, 1256, 64), (545.5, 568, 734.5, 612), (457, 626, 823, 708), (445, 103, 501, 159)]
def hud(im, paper, rim, strings):
    ui = load(os.path.join(st.ROOT, 'uploads', '26_fishing.png')); y, x = np.mgrid[0:H, 0:W] + .5; d = np.full((H, W), 99.)
    for x0, y0, x1, y1 in HUD: r = (y1 - y0) / 2; cx = np.clip(x, x0 + r, x1 - r); d = np.minimum(d, np.hypot(x - cx, y - (y0 + y1) / 2) - r)
    if strings:
        for x0, y1 in ((52, 20), (126, 20), (48, 80), (105, 80), (948, 20), (1226, 20), (473, 103)): im = np.where(((np.abs(x - x0) < .8) & (y < y1 + 1))[..., None], im * .3, im)
    a = np.clip(.5 - (d + 1.), 0, 1); sh = blur((d < 0).astype(np.float32), 5); im = im * (1 - .42 * np.roll(sh, 4, 0))[..., None]; g = (.955 + .07 * noise(H, W, 2.5, 2.5, 5))[..., None]; card = ui * hx(paper) * g; card = mix(card, hx(rim) * g, np.clip(d + 4.2, 0, 1) * (1 - np.clip(d + 1, 0, 1))); im = mix(im, card, a)
    box = (x > 449) & (x < 497) & (y > 163) & (y < 186); t = np.clip((ui.min(-1) - .52) / .3, 0, 1) * box; im = im * (1 - .5 * np.clip(blur(t.astype(np.float32), 2) * 2, 0, 1))[..., None]; return mix(im, hx(paper), t)

def turned(p, dx=0):  # a lamp of the first marionette picture, moved so that it stands the same way around this camera
    a = math.radians(FACE); x, y = p[0] + 1.75, p[1] + 6.35; return (ME[0] + x * math.cos(a) - y * math.sin(a), ME[1] + x * math.sin(a) + y * math.cos(a), p[2])
def diorama():
    st.STYLE = 2; sc = st.reset(); st.B = st.Bag(); scene(None); ob = st.mesh('all'); m = st.material('mini'); ob.data.materials.append(m); flock(ob, m); st.lights(sc, sun=4.2, amb=.55, col=(1, .84, .62), sky=(.55, .68, 1), rot=(50, 0, -48 + FACE), ang=5); camera(sc, .22)
    def tone(p): al = np.clip(p[..., 3:], 0, 1); c = p[..., :3] / np.maximum(p[..., 3:], .004) * 1.05; c = c * (1 + c * .18) / (1 + c * .62) * 1.22; return enc(c) * al + hx('6fa6c4') * (1 - al)
    im = tone(st.shoot(sc, 'fish2', 48 if DRAFT else 224, False)); yy, xx = np.mgrid[-1:1:H * 1j, -1:1:W * 1j]; im = im * (1 - .22 * np.clip(xx ** 2 * .7 + yy ** 2 * .6 - .25, 0, 1))[..., None]; save(os.path.join(st.OUT, 'fishing_2_diorama.png'), hud(im, 'f7ecd2', 'b98a4a', False)); closeup(sc, '2', tone)
def marionettes(tag='2G', name='marionettes', paper='f5e2b8', rim='9c2f28'):
    global K
    import marionette as M
    if tag == '2H': import makeshift as K; K.patch(); globals().update(K.PROPS)
    M.POND = POND; M.KIND.update(awn='cloth', awnw='cloth', blue2='cloth', capg='cloth', dskin='carved'); st.LOW = False; sc = st.reset(); st.B = M.Bag(); scene(M); M.mesh('town'); crumbs(M.material('plain')); K and K.hairs(loose, M.material('plain')); st.lights(sc, sun=.45, amb=.40, col=(1, .92, .8), sky=(.82, .88, 1), rot=(55, 0, 20 + FACE), ang=8)
    for p, t, e, c, an, bl, r in (((-9.5, -15, 13), (-.8, -4.0, .6), 9500, (1, .90, .74), 58, .8, .16), ((10, -14, 12), (2, 0, 0), 5200, (1, .93, .82), 66, .8, .2), ((0, -8, 15), (0, 8, 0), 8500, (1, .90, .74), 80, .9, .2), ((-10, 8, 16), (-7, 22, 0), 9500, (1, .95, .86), 95, .9, .25), ((9, 8, 16), (5, 22, 0), 9500, (1, .95, .86), 95, .9, .25)): M.spot(sc, turned(p), turned(t), e, c, an, bl, r)
    camera(sc, .25)
    def tone(p): al = np.clip(p[..., 3:], 0, 1); c = p[..., :3] / np.maximum(p[..., 3:], .004) * 1.22; c = c * (1 + c * .16) / (1 + c * .62) * 1.24; im = np.clip(enc(c), 0, 1); im = im + .03 * np.sin((im - .5) * 2 * pi); return im * al + hx('86a8d6') * .6 * (1 - al)
    im = tone(st.shoot(sc, 'fish2g', 48 if DRAFT else 256, False)); y, x = np.mgrid[0:H, 0:W].astype(float); v = ((x / W - .5) * 2) ** 2 * .6 + ((y / H - .5) * 2) ** 2 * .5; im = im * (1 - .30 * np.clip(v - .22, 0, 1))[..., None] + np.random.default_rng(1).normal(0, .011, (H, W))[..., None]; save(os.path.join(st.OUT, 'fishing_%s_%s.png' % (tag, name)), hud(im, paper, rim, True)); closeup(sc, tag, tone)
if '2' in only: diorama()
if '2G' in only: marionettes()
if '2H' in only: marionettes('2H', 'makeshift', 'ecd0a0', '8a5f35')
print('STYLES DONE')
