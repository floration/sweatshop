# 2G: a marionette theater. Carved puppets on strings, plywood cutout scenery, sawdust floor,
# a sea of crumpled foil, cotton wool clouds and a cloth sky under stage lights.
# styles.req: "final 2G" (or "draft 2G")
import bpy, sys, os, math, random
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as st
from styles import T, R, S, C, hexc, hx, mix, sst, noise, fbm, enc, blur, lum, W, H, SH, DRAFT, POND, curve
from variants import soft_box
from mathutils import Vector, Matrix

st.NAMES['2G'] = 'MARIONETTES'; st.STYLE = 1
C.update({k: hexc(v) for k, v in dict(grass='7d8f45', path='d8bd8a', sand='e6d6ae', dirt='6e4c30', water='69b2d6', sea='5f9fce', leaf='2f7a3c', leaf2='4f9a44', pine='24583c', bark='9a6236', wood='a8743f', wood2='835530', stone='d8cdb4', stone2='a89c86', roof='b0492f', roof2='41627f', wall='ead9b0', wall2='dcb277', door='8e3226', apple='c8281e', skin='dfa566', coat='b08a4a', pants='34496b', boot='2a1c16', hat='dcc58e', band='9c2f28', hair='3e2416', scarf='c23c2a', bag='7a4526', rock='8f8a80', gold='c99a3a', isle='5f8f52', isle2='6f86a0', mush='b92f24', pink='dd8b9e',
    ply='d2a86c', sky='86a8d6', cotton='f3f1ea', eye='f2eee2', iris='3b6a86', lip='a82c22', shirt='e9e0cc', stripe='2f7a78', stripe2='b8402f', dress='a8362f', apron='ece4d0', blond='b8862f', string='3a332c').items()})
SOFT = ('coat', 'pants', 'scarf', 'band', 'shirt', 'stripe', 'stripe2', 'dress', 'apron', 'pink', 'hair', 'blond', 'net')
KIND = {**{k: 'cloth' for k in SOFT}, 'skin': 'carved', 'ply': 'ply', 'cotton': 'cotton', 'sky': 'sky', 'eye': 'gloss', 'iris': 'gloss', 'black': 'gloss', 'boot': 'gloss', 'lip': 'gloss', 'bag': 'leather', 'hat': 'straw', 'gold': 'metal', 'gem': 'gem', 'gem2': 'gem', 'string': 'plain', 'grass': 'dust', 'path': 'dust', 'sand': 'dust', 'dirt': 'dust', 'glass': 'gloss', 'rock': 'mache', 'leaf': 'leafp', 'leaf2': 'leafp', 'pine': 'leafp', 'isle': 'leafp'}
KEYS = list(C); ORIG = {k: getattr(st, k) for k in ('ball', 'mesh', 'town')}

# ------------------------------------------------------------------ mesh helpers
def crumple(x, y, sd, k=1.):
    rng = np.random.default_rng(sd); h = np.zeros_like(x)
    for i in range(11): a = rng.random() * math.pi; f = k * rng.uniform(1.6, 7.5); p = (x * math.cos(a) + y * math.sin(a)) * f + rng.random() * 9 + .8 * np.sin(x * rng.uniform(.4, 1.4) + y * rng.uniform(.4, 1.4)); h += (np.abs(np.sin(p)) - .6) / f
    return h
def grid(X, Y, Z):
    n, m = X.shape; I = np.arange(n * m).reshape(n, m); return np.stack([X, Y, Z], -1).reshape(-1, 3), np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4).tolist()

class Bag(st.Bag):
    def __init__(s): super().__init__(); s.a = []; s.paint = None; s.kindnow = None; s.kinds = []
    def add(s, V, F, col, mid=None, smooth=True):
        if mid == 4 and len(V) == 40:  # the pond is a sheet of crumpled foil
            q, t = np.meshgrid(np.linspace(.0002, 1.14, 60), np.linspace(0, 2 * math.pi, 240)); X, Y = POND[0] + q * POND[2] * np.cos(t), POND[1] + q * POND[3] * np.sin(t); V, F = grid(Y * 0 + X, Y, -.26 + .15 * crumple(X, Y, 3, .8)); F = [f[::-1] for f in F]; smooth = False
        if mid == 5: X, Y = np.meshgrid(np.arange(-19, 19.1, .11), np.arange(12.6, 19.3, .11)); V, F = grid(X, Y, -.62 + .55 * crumple(X, Y, 7, .8) + (Y - 13) * .06); smooth = False
        V = np.asarray(V, float); p, s.paint = s.paint, None; s.a.append(np.tile([1., 0., 0.], (len(V), 1)) if p is None else p(V)); s.kinds += [s.kindnow or ''] * len(F); super().add(V, F, col, mid, smooth)

def cut(poly, col, y=0, th=.07, mid0=None, k=.6, light=(-.25, .35)):
    """plywood cutout, airbrushed darker toward the rim. poly is x,z around, star shaped seen from mid0"""
    B = st.B; P = np.array(poly, float); c = P.mean(0) if mid0 is None else np.array(mid0, float); n = len(P); rho = (.001, .3, .55, .75, .9, 1.); V = []; A = []; ext = np.ptp(P, axis=0) / 2
    for q in rho:
        for p in P: v = c + (p - c) * q; V.append((v[0], y - th / 2, v[1])); A.append((1 - k * q ** 2.6 + .30 * float(np.dot((v - c) / ext, light)), 0, 0))
    F = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(rho) - 1) for i in range(n)]
    nn = np.cross(np.subtract(V[F[-1][1]], V[F[-1][0]]), np.subtract(V[F[-1][2]], V[F[-1][0]])); flip = nn[1] > 0; F = [f[::-1] for f in F] if flip else F
    B.paint = lambda _: np.array(A); B.add(V, F, col, None, False)
    E = [(p[0], y - th / 2, p[1]) for p in P] + [(p[0], y + th / 2, p[1]) for p in P]; G = [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]; G = G if flip else [f[::-1] for f in G]; G.append(tuple(range(2 * n - 1, n - 1, -1)) if not flip else tuple(range(n, 2 * n))); B.add(E, G, C['ply'], None, False)

def scallop(cx, cz, rx, rz, n, sd=0, d=.17): return [(cx + rx * q * math.cos(a), cz + rz * q * math.sin(a)) for a in np.linspace(0, 2 * math.pi, n * 9, False) for q in ((1 - d) + d * abs(math.sin(a * n / 2 + sd)) ** .7,)]
def string(p, top=(0, 0), z=13., r=.0036):
    st.tube([p, (p[0] + top[0], p[1] + top[1], z)], r, C['string'], 5)

# ------------------------------------------------------------------ scenery
def brace(w=.9): B = st.B; st.box((0, .32, .05), (.16, .8, .1), C['ply']); st.box((0, .06, .05), (w, .14, .1), C['ply']); st.tube([(0, .62, .08), (0, .06, 1.1)], .035, C['ply'], 6)
def tree(x, y, s=1, fruit=True, sd=0):
    B = st.B; B.push(T(x, y, float(st.height(x, y)) - .03) @ S(s * 1.08) @ R((sd % 3 - 1) * 5)); brace()
    cut([(-.30, 0), (.32, 0), (.20, .5), (.17, 1.1), (.24, 1.5), (.55, 2.1), (.40, 2.2), (.10, 1.8), (-.08, 2.3), (-.2, 2.2), (-.14, 1.75), (-.5, 2.1), (-.6, 2.0), (-.22, 1.4), (-.17, .6)], C['bark'], 0, .08, (0, 1.2), .45)
    cut(scallop(0, 2.75, 1.38, 1.18, 11, sd), C['pine'] * .4 + C['leaf'] * .6, .10, k=.5); L = [(-.62, 2.45, .72, .56), (.60, 2.5, .74, .58), (.02, 3.05, .84, .62), (.0, 2.35, .56, .42)]
    for i, (a, b, c, d) in enumerate(L): cut(scallop(a, b, c, d, 8, sd + i), C['leaf2'] if i % 2 else C['leaf'], -.07 - .055 * i, .045, k=.62)
    if fruit:
        for i, (a, b) in enumerate(((-.8, 2.35), (-.35, 2.75), (.25, 3.2), (.75, 2.75), (.95, 2.3), (.1, 2.3), (-.45, 3.2))[sd % 2:]): st.tube([(a, -.24, b), (a, -.30, b)], .02, C['bark'], 6); ORIG['ball']((a, -.36, b), .115, C['apple'], 20)
    B.pop()
def pine(x, y, s=1, sd=0):
    B = st.B; B.push(T(x, y, float(st.height(x, y)) - .03) @ S(s * 1.05) @ R((sd % 3 - 1) * 6)); brace(.7); cut([(-.14, 0), (.14, 0), (.11, 1.), (-.11, 1.)], C['bark'], 0)
    for i in range(4):
        w = 1.15 - .24 * i; z = .7 + .74 * i; q = [(-w * (1 - 2 * t / 10), z + (-.10 if t % 2 else .06) + .16 * abs(1 - t / 5) ** 2) for t in range(11)]; cut(q + [(w * .42, z + .62), (.05, z + 1.30), (-.05, z + 1.30), (-w * .42, z + .62)], C['pine'] * (.85 + .13 * i), -.03 - .05 * i, .05, (0, z + .4), .55)
    B.pop()
def bush(x, y, s=1, sd=0):
    B = st.B; B.push(T(x, y, float(st.height(x, y)) - .06) @ S(s))
    for i, (a, w, h) in enumerate(((.38, .55, .62), (-.42, .56, .66), (0, .62, .82))): q = [(a - w, 0)] + [(a - w * math.cos(t) * (.86 + .16 * abs(math.sin(t * 3.5))), h * math.sin(t) * (.86 + .16 * abs(math.sin(t * 3.5)))) for t in np.linspace(0, math.pi, 50)] + [(a + w, 0)]; cut(q, C['leaf2'] if i == 2 else C['leaf'], .1 - .09 * i, .05, (a, h * .35), .6)
    B.pop()
def ball(c, r, col, n=28, amp=0, fr=1, sd=0, mid=None, colf=None, smooth=True):
    if n != 48: ORIG['ball'](c, r, col, n, amp, fr, sd, mid, colf, smooth)

def hill(cx, y, w, h, col, sd):
    t = np.linspace(0, math.pi, 70); bump = 1 + .10 * np.sin(t * 5 + sd) + .05 * np.sin(t * 11 + sd * 2); cut([(cx - w * math.cos(a), -.9 + h * math.sin(a) ** .75 * b) for a, b in zip(t, bump)], col, y, .1, (cx, -.4), .35, (-.15, .5))

# ------------------------------------------------------------------ puppets, about 2.1 tall before scaling, looking toward -y
HC = np.array((0, 0, 1.68)); HR = np.array((.365, .30, .315))
def onface(x, z, out=0): return np.array((x, -(HR[1] * math.sqrt(max(0, 1 - (x / HR[0]) ** 2 - (z / HR[2]) ** 2)) + out), HC[2] + z))
def hand(p, side, m=None):
    """open carved hand: fingers up, palm toward the audience, thumb toward the head. side is +1 on the puppet's left"""
    B = st.B; B.push(T(*p) @ (m or Matrix.Identity(4)) @ S(1.15)); ORIG['ball']((0, 0, 0), (.072, .034, .08), C['skin'], 22)
    for i in range(4): x = -.051 + .034 * i; l = (.135, .165, .17, .14)[i if side > 0 else 3 - i]; st.tube([(x, 0, .02), (x * 1.08, -.004, l * .7), (x * 1.12, -.018, l), (x * 1.12, -.022, l + .012)], [(.0185, .021), (.0185, .02), (.016, .017), (.006, .007)], C['skin'], 12)
    st.tube([(-side * .045, 0, -.035), (-side * .088, -.012, .005), (-side * .108, -.022, .055), (-side * .110, -.024, .07)], [.026, .024, .02, .007], C['skin'], 12); st.tube([(0, 0, -.07), (0, 0, -.16)], .03, C['skin'], 14); B.pop()
def sleeve(P, cols, r0=.095, r1=.105):
    q = curve(P, 12); n = len(q); st.tube(q, [r0 + (r1 - r0) * i / n + .010 * math.sin(i * 1.15) * (.4 + i / n) for i in range(n)], np.array([C[cols[(j // 3) % len(cols)]] for j in range(n - 1) for _ in range(20)] + [C[cols[0]]] * 2), 20)

def head(hair):
    B = st.B; st.lathe([(.075, 1.12), (.06, 1.2), (.06, 1.42)], C['skin'], 24)
    def rouge(V):
        q = V - HC; ch = sum(np.exp(-(((q[:, 0] - s * .185) / .078) ** 2 + ((q[:, 2] + .055) / .066) ** 2)) for s in (-1, 1)) * (q[:, 1] < 0); return np.stack([np.ones(len(V)), ch, np.zeros(len(V))], 1)
    B.paint = rouge; ORIG['ball'](tuple(HC), tuple(HR), C['skin'], 72)
    for s in (-1, 1):
        ORIG['ball']((s * .365, .02, HC[2] - .01), (.045, .055, .075), C['skin'], 20); ORIG['ball']((s * .385, -.012, HC[2] - .01), (.022, .03, .045), C['skin'] * .72, 14)
        e = onface(s * .118, .055, -.026); ORIG['ball'](tuple(e), .054, C['eye'], 30); d = np.array((s * -.01, -1, -.03)); d /= np.linalg.norm(d); f = e + d * .038; ORIG['ball'](tuple(f), (.029, .0195, .029), C['iris'], 24); ORIG['ball'](tuple(e + d * .049), (.017, .012, .017), C['black'], 20); ORIG['ball'](tuple(e + d * .058 + np.array((-.010, 0, .011))), .0055, C['eye'], 10)
        st.tube([onface(s * .118 + .060 * math.cos(a), .055 + .056 * math.sin(a), .001) for a in np.linspace(.12, math.pi - .12, 14)], [.003] + [.0075] * 12 + [.003], C['hair'], 8)
        st.tube([onface(s * (.055 + .13 * t), .138 + .035 * math.sin(math.pi * (.25 + .6 * t)), .002) for t in np.linspace(0, 1, 10)], [.004, .009, .011, .012, .012, .011, .01, .008, .006, .003], C[hair], 8)
    b, l, r, t = onface(0, .05, -.004), onface(-.058, -.052, -.004), onface(.058, -.052, -.004), onface(0, -.035, .125); B.add([b, l, r, t], [(0, 1, 3), (0, 3, 2), (1, 2, 3)], C['skin'], None, False)
    a = np.linspace(-1, 1, 21); up = [onface(.150 * q, -.118 + .040 * q * q, .0015) for q in a]; lo = [onface(.150 * q, -.172 + .094 * q * q, .0015) for q in a]; B.add(up + lo, [(i, 21 + i, 22 + i, i + 1) for i in range(20)], C['eye'])
    for q in (up, lo): st.tube(q, [.004] + [.0095] * 19 + [.004], C['lip'], 8)
    rnd = random.Random(4)
    for i in range(420):  # wool curls
        v = Vector((rnd.gauss(0, 1), rnd.gauss(0, 1), rnd.gauss(0, 1))).normalized()
        if v.y < -.18 - .5 * max(0, v.z - .55) or v.z < -.42 or v.z > .93: continue
        p = HC + np.array(v) * HR * 1.03; r = rnd.uniform(.03, .045); o = rnd.random() * 6; st.tube([p + np.array((r * math.cos(o + k * 1.3), r * math.sin(o + k * 1.3) * .8, (k - 2) * .012)) for k in range(5)], .014, C[hair], 6)

def strings(pts):
    for p, t in pts: st.tube([(p[0] + .016 * math.cos(a), p[1], p[2] + .016 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 9)], .0045, C['gold'], 5); string((p[0], p[1], p[2] + .014), t, 9.)

def legs(col, x=.145):
    for s in (-1, 1):
        q = curve([(s * .12, .02, .74), (s * (x + .02), 0, .52), (s * x, -.03, .34), (s * (x + .01), .0, .13)], 9); n = len(q); st.tube(q, [.135 + .018 * math.sin(i * .9) - .025 * (i / n) + .02 * (i > n - 4) for i in range(n)], C[col], 24)
        ORIG['ball']((s * (x + .02), -.07, .055), (.092, .165, .075), C['boot'], 26); st.tube([(s * (x + .015), .01, .08), (s * (x + .01), .01, .2)], .065, C['boot'], 14)

def curator(x, y, rot):
    B = st.B; B.push(T(x, y, float(st.height(x, y))) @ R(rot) @ S(1.62)); legs('pants')
    st.lathe([(.27, .50), (.315, .53), (.30, .62), (.285, .72), (.262, .80), (.275, .90), (.268, 1.0), (.235, 1.10), (.15, 1.17), (.07, 1.19)], C['coat'], 40)
    st.lathe([(.274, .765), (.283, .78), (.283, .835), (.272, .85)], C['bag'], 40); st.box((0, -.288, .807), (.10, .03, .095), C['gold'])
    for z in (.66, .93, 1.03): ORIG['ball']((.0, -.278 if z < 1 else -.265, z), (.022, .012, .022), C['wood2'], 12)
    for s in (-1, 1): st.box((s * .145, -.255, .97), (.11, .04, .10), C['coat'] * .82); st.box((s * .145, -.263, 1.02), (.12, .04, .025), C['coat'] * .7)
    st.tube(curve([(-.19, -.10, 1.145), (-.10, -.265, 1.03), (.10, -.31, .86), (.28, -.18, .66), (.34, -.05, .60)]), [(.035, .014)] * 33, C['bag'], 8); B.push(T(.375, -.02, .53) @ R(10, 'Y')); st.box((0, 0, 0), (.14, .32, .25), C['bag']); st.box((.075, 0, .055), (.03, .33, .15), C['bag'] * .75); st.box((.095, 0, -.02), (.02, .05, .05), C['gold']); B.pop()
    st.lathe([(.09, 1.13), (.165, 1.15), (.175, 1.19), (.13, 1.235), (.07, 1.24)], C['scarf'], 30); ORIG['ball']((.0, -.175, 1.15), (.045, .035, .04), C['scarf'], 18)
    for s in (-1, 1): B.push(T(s * .015, -.215, 1.13) @ R(s * -24, 'Y') @ R(-16, 'X')); st.prism([(-.02, 0), (-.075, -.19), (.0, -.23), (.06, -.17), (.02, 0)], .014, C['scarf']); B.pop()
    head('hair')
    B.push(T(0, .03, 1.86) @ R(-13, 'X')); st.lathe([(.30, -.03), (.40, -.055), (.415, -.04), (.40, -.025), (.315, .01), (.30, .14), (.27, .20), (.20, .195), (.10, .175), (.01, .17)], C['hat'], 48); st.lathe([(.318, .0), (.322, .012), (.316, .065), (.31, .07)], C['band'], 48); B.pop()
    # right hand: carved fist closed around the pole of the net
    G = np.array((-.55, -.24, 1.06)); D = np.array((-.10, -.10, .98)); D /= np.linalg.norm(D); sleeve([(-.20, 0, 1.10), (-.37, .02, .97), (-.44, -.01, .87), (-.50, -.12, .94), (-.525, -.17, .985)], ('shirt', 'stripe', 'shirt', 'stripe2')); st.tube([(-.52, -.16, .98), G + np.array((.02, .045, -.01))], .034, C['skin'], 14)
    st.tube([G - D * .92, G + D * .80], .021, C['wood'], 14); ORIG['ball'](tuple(G + np.array((.03, .042, 0))), (.062, .05, .085), C['skin'], 22)
    for i in range(4): c = G + D * (-.060 + .040 * i); st.tube([c + np.array(p) for p in ((.055, .02, 0), (.034, -.030, 0), (-.012, -.044, 0), (-.045, -.014, 0), (-.032, .028, 0))], [.022, .023, .023, .022, .016], C['skin'], 12)
    st.tube([G + D * .075 + np.array(p) for p in ((.06, .025, -.02), (.042, -.022, .012), (.0, -.045, .03), (-.02, -.042, .034))], [.026, .025, .022, .009], C['skin'], 12)
    U = Vector(D); A = U.cross(Vector((0, 1, 0))).normalized(); A = (Matrix.Rotation(math.radians(52), 3, U) @ A).normalized(); r = .25; cen = Vector(G + D * .80) + U * r; st.tube([cen + (U * -math.cos(a) + A * math.sin(a)) * r for a in np.linspace(0, 2 * math.pi, 41)], .017, C['wood2'], 10); Nn = A.cross(U).normalized(); Nn = -Nn if Nn.x > 0 else Nn; n = 24; V = []
    for j in range(8): t = j / 7; rr = r * (1 - t ** 2.2) * .97 + .01; cc = cen + Nn * (.5 * t) + Vector((0, 0, -.30 * t * t)); V += [tuple(cc + (U * math.cos(2 * math.pi * k / n) + A * math.sin(2 * math.pi * k / n)) * rr) for k in range(n)]
    for k in range(0, n, 2): st.tube([V[j * n + (k + j) % n] for j in range(8)], .0065, C['net'], 5); st.tube([V[j * n + (k - j) % n] for j in range(8)], .0065, C['net'], 5)
    # left hand: open, palm to the audience
    sleeve([(.20, 0, 1.10), (.38, .02, .96), (.47, -.03, .88), (.57, -.14, .95), (.605, -.18, 1.0)], ('shirt', 'stripe', 'shirt', 'stripe2')); hand((.645, -.225, 1.155), 1, R(14, 'Y') @ R(10, 'X'))
    strings([((-.43, .02, 1.69), (0, .0)), ((.43, .02, 1.69), (0, .0)), ((.655, -.18, 1.12), (.05, .05)), ((-.50, -.13, 1.09), (.0, .12)), ((.09, .25, 1.08), (.0, 1.7)), ((-.09, .25, 1.08), (.0, 1.7))]); B.pop()

def villager(x, y, rot):
    B = st.B; B.push(T(x, y, float(st.height(x, y))) @ R(rot) @ S(1.36))
    for s in (-1, 1): st.tube([(s * .10, 0, .45), (s * .105, 0, .08)], .05, C['skin'], 16); ORIG['ball']((s * .11, -.06, .05), (.078, .145, .066), C['boot'], 24)
    n = 60; V = []; pf = [(.40, .26), (.405, .28), (.36, .45), (.29, .62), (.205, .78), (.20, .84), (.235, .98), (.215, 1.08), (.12, 1.16), (.06, 1.18)]
    for i, (r, z) in enumerate(pf): V += [((r * (1 + (.075 * math.cos(9 * a) * max(0, 1 - i / 4)))) * math.cos(a), (r * (1 + (.075 * math.cos(9 * a) * max(0, 1 - i / 4)))) * math.sin(a), z) for a in np.linspace(0, 2 * math.pi, n, False)]
    F = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(pf) - 1) for i in range(n)]; ap = [C['apron'] if j < 4 and 40 <= i < 50 else C['dress'] for j in range(len(pf) - 1) for i in range(n)]; B.add(V, F, np.array(ap)); st.lathe([(.206, .78), (.216, .79), (.216, .835), (.206, .845)], C['apron'], 40); st.lathe([(.08, 1.12), (.17, 1.11), (.18, 1.13), (.10, 1.17)], C['apron'], 34); head('blond')
    for s in (-1, 1): st.tube([(s * .33, .03, 1.56), (s * .40, .0, 1.44), (s * .40, -.02, 1.32), (s * .385, -.02, 1.2)], [.05, .052, .045, .03], C['blond'], 14); st.tube([(s * .392, -.02, 1.255), (s * .388, -.02, 1.225)], .05, C['scarf'], 14)
    sleeve([(-.18, 0, 1.08), (-.36, .02, 1.02), (-.47, -.04, 1.06), (-.54, -.10, 1.18), (-.56, -.12, 1.25)], ('apron', 'apron')); hand((-.585, -.135, 1.41), -1, R(-12, 'Y')); sleeve([(.18, 0, 1.08), (.33, .02, .98), (.40, -.01, .82), (.41, -.04, .74)], ('apron', 'apron')); hand((.415, -.05, .575), 1, R(180, 'X') @ R(180, 'Z') @ R(80, 'Z'))
    strings([((-.43, .02, 1.69), (0, 0)), ((.43, .02, 1.69), (0, 0)), ((-.62, -.10, 1.38), (-.1, .05)), ((.47, -.02, .73), (.35, .1))]); B.pop()

def town():
    B = st.B; ORIG['town'](); villager(3.35, -5.0, -16)
    for a in ((-9.5, 16.2, 6.6, 4.6, C['isle'], 1), (9.8, 16.6, 6.2, 4.0, C['isle'] * .9, 2), (-1.5, 17.6, 6.5, 2.9, C['isle2'], 4), (15.5, 17.8, 6., 5.6, C['isle2'] * .92, 5)): hill(*a)
    X, Zz = np.meshgrid(np.arange(-26, 26.1, .12), np.linspace(-3, 16, 30)); V, F = grid(X, 19.4 + .10 * np.sin(X * 1.9 + .7 * np.sin(X * .8)) + .05 * np.sin(X * 4.7), Zz); B.add(V, F, C['sky'])
    for i, (x, y, z, s) in enumerate(((-11.8, 15, 8.0, 1.15), (-4.4, 16.5, 7.3, .95), (4.9, 15.6, 8.1, 1.1), (11.6, 16, 7.4, .85))):  # cotton wool on threads
        B.group(5000)
        for dx, dz, r in ((-1.3, -.15, .55), (-.6, .12, .72), (.2, .28, .85), (.95, .05, .68), (1.5, -.18, .46), (.2, -.2, .6)): ORIG['ball']((x + dx * s, y, z + dz * s), (r * s, r * s * .7, r * s * .8), C['cotton'], 60, .22, 3.6, i * 3 + dx)
        B.group()
        for dx in (-.7, .8): string((x + dx * s, y, z + .5 * s), z=14., r=.006)
    for p in ((-.45, -5.9, 2.35), (4.0, -6.0, 1.3)):
        for dx in (-.16, .16): string((p[0] + dx, p[1], p[2] + .08), (.02, .05))

def shelf():
    B = st.B; top = 8
    for i, f in enumerate((st.beetle, st.fish, st.crystals, st.ammonite, st.butterfly)):
        B.push(T(-2.2 + i * 1.98, 0, 0) @ S(.9)); st.lathe([(.98, 0), (1.0, .03), (1.0, .13), (.95, .16)], C['wood2'], 56)
        if i == 0: B.push(T(0, .02, .16) @ R(28) @ S(.86))
        elif i == 1: [string(p, (0, 0), top) for p in ((-.36, .08, 1.10), (.12, -.03, 1.30))]; B.push(T(0, 0, .78) @ R(-12) @ S(.98))
        elif i == 2: B.push(T(0, 0, .16) @ S(.92))
        elif i == 3: [string(p, (0, 0), top) for p in ((-.42, .1, 1.16), (.28, -.07, 1.32))]; B.push(T(-.04, 0, .82) @ R(-15) @ S(.94))
        else: [string(p, (0, 0), top) for p in ((-.62, .30, 1.36), (.62, .30, 1.36), (0, .02, .93))]; B.push(T(0, -.05, .78) @ R(56, 'X') @ S(.98))
        f(); B.pop(); B.pop()

# ------------------------------------------------------------------ mesh, floor crumbs, materials
MADE = {}
def mesh(name):
    B = st.B
    for V in B.v: x, y, z = V.T.copy(); k = np.where(np.abs(y) < (99 if 'fish' in st.args else 12), .045, 0) * sst(.0, 1.2, z) * (name == 'town'); V[:, 0] += k * np.sin(z * 1.1 + y * .9 + x * .5); V[:, 2] += k * np.sin(x * 1.2 + y * .4)
    ob = ORIG['mesh'](name); me = ob.data; at = me.attributes.new('paint', 'FLOAT_VECTOR', 'POINT'); at.data.foreach_set('vector', np.concatenate(B.a).astype(np.float32).ravel()); cc = np.array(B.c); lib = np.array([C[k] for k in KEYS]); u, inv = np.unique(np.round(cc[:, :3], 6), axis=0, return_inverse=True); kk = np.array([KIND.get(KEYS[int(np.argmin(np.abs(lib - q).sum(1)))], 'paint') for q in u])[inv.ravel()]; kk = kk.astype('<U8')
    kk[(cc[:, 3] == 4) | (cc[:, 3] == 5)] = 'foil'; kk[(cc[:, 3] < 4) | (cc[:, 3] == 6)] = 'dust'; own = np.array(B.kinds, '<U8'); kk = np.where(own != '', own, kk); idx = np.zeros(len(cc), np.int32)
    for i, k in enumerate(np.unique(kk)): me.materials.append(material(str(k))); idx[kk == k] = i
    me.polygons.foreach_set('material_index', idx); print('STYLE mesh', name, len(cc)); return ob

def crumbs():
    rng = np.random.default_rng(5); n = 60000 if DRAFT else 190000; d = rng.random(n) ** 1.7; y = -9 + 18 * d; x = rng.uniform(-1, 1, n) * (7.5 + (y + 9) * .62); V, F, col, mid = st.ground(); g = np.full((400, 500), 0); c = V[F].mean(1); g[np.clip(((c[:, 1] + 15) * 10).astype(int), 0, 399), np.clip(((c[:, 0] + 24) * 10).astype(int), 0, 499)] = mid; m = g[np.clip(((y + 15) * 10).astype(int), 0, 399), np.clip(((x + 24) * 10).astype(int), 0, 499)]; z = st.height(x, y); ok = (z > -.2) & (m > 0); x, y, z, m = x[ok], y[ok], z[ok], m[ok]; n = len(x)
    base = np.array([C['grass'], C['grass'], C['path'], C['sand'], C['sand'], C['sand'], C['dirt']])[m]; col = base * rng.uniform(.6, 1.45, (n, 1)); mixd = (m == 1) & (rng.random(n) < .22); col[mixd] = np.array([hexc('b79a5c'), hexc('5d7434'), hexc('9aa552')])[rng.integers(0, 3, mixd.sum())]
    r = rng.uniform(.010, .026, n) * (1 + .05 * (y + 9)); a = rng.random(n) * 6.28; t = rng.uniform(0, .9, n) * r; P = np.stack([x, y, z + .008], 1); off = [np.stack([r * np.cos(a + q) * w, r * np.sin(a + q) * w, t * s], 1) for q, w, s in ((0, 1.5, 1), (1.7, .6, .4), (3.14, 1.4, .2), (4.8, .6, .9))]; V = np.stack([P + o for o in off], 1).reshape(-1, 3); me = bpy.data.meshes.new('crumbs'); me.from_pydata(V.tolist(), [], np.arange(n * 4).reshape(-1, 4).tolist()); at = me.attributes.new('col', 'FLOAT_COLOR', 'CORNER'); at.data.foreach_set('color', np.repeat(np.concatenate([col.clip(0, 1), np.ones((n, 1))], 1), 4, 0).astype(np.float32).ravel()); o = bpy.data.objects.new('crumbs', me); bpy.context.collection.objects.link(o); me.materials.append(material('plain'))

def material(kind):
    if kind in bpy.data.materials: return bpy.data.materials[kind]
    m = bpy.data.materials.new(kind); m.use_nodes = True; nt = m.node_tree; Q = nt.nodes; Q.clear(); L = nt.links.new; out = Q.new('ShaderNodeOutputMaterial'); p = Q.new('ShaderNodeBsdfPrincipled'); L(p.outputs[0], out.inputs['Surface']); I = p.inputs; g = Q.new('ShaderNodeNewGeometry'); pos = g.outputs['Position']; a = Q.new('ShaderNodeAttribute'); a.attribute_name = 'col'; col = a.outputs['Color']; pa = Q.new('ShaderNodeAttribute'); pa.attribute_name = 'paint'; ps = Q.new('ShaderNodeSeparateXYZ'); L(pa.outputs['Vector'], ps.inputs[0])
    def M(op, x, y=0.):
        n = Q.new('ShaderNodeMath'); n.operation = op
        for i, q in enumerate((x, y)):
            if isinstance(q, (int, float)): n.inputs[i].default_value = q
            else: L(q, n.inputs[i])
        return n.outputs[0]
    def mul(v, k):
        n = Q.new('ShaderNodeVectorMath'); n.operation = 'MULTIPLY' if isinstance(k, tuple) else 'SCALE'; L(v, n.inputs[0])
        if isinstance(k, tuple): n.inputs[1].default_value = k
        elif isinstance(k, (int, float)): n.inputs['Scale'].default_value = k
        else: L(k, n.inputs['Scale'])
        return n.outputs[0]
    def nz(scale, det=4, v=None, dis=0): n = Q.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = det; n.inputs['Distortion'].default_value = dis; L(v or pos, n.inputs['Vector']); return n.outputs[0]
    def blend(f, x, y):
        n = Q.new('ShaderNodeMix'); n.data_type = 'RGBA'; q = [s for s in n.inputs if s.type == 'RGBA']; L(f, n.inputs[0])
        for s, v in zip(q, (x, y)):
            if isinstance(v, np.ndarray): s.default_value = (*v, 1)
            else: L(v, s)
        return [s for s in n.outputs if s.type == 'RGBA'][0]
    def bump(h, s, d, nr=None):
        n = Q.new('ShaderNodeBump'); n.inputs['Strength'].default_value = s; n.inputs['Distance'].default_value = d; L(h, n.inputs['Height'])
        if nr: L(nr, n.inputs['Normal'])
        return n.outputs[0]
    def bevel(r): n = Q.new('ShaderNodeBevel'); n.samples = 6; n.inputs['Radius'].default_value = r; return n.outputs[0]
    I['Roughness'].default_value = .8; I['Specular IOR Level'].default_value = .25; c = col; grain = lambda: nz(1., 5, mul(pos, (16, 16, 1.6)), .5)
    if kind in ('paint', 'ply', 'leafp'):  # distemper paint brushed on rough wood, worn through at the edges
        gr = grain(); br = nz(1., 4, mul(pos, (5, 5, 14)), .8); c = mul(col, M('MULTIPLY', M('ADD', .42, M('MULTIPLY', ps.outputs[0], .66)), M('ADD', .66, M('ADD', M('MULTIPLY', gr, .28), M('MULTIPLY', br, .42)))))
        if kind == 'leafp':  # leaves dabbed on with a stiff brush
            q = nz(1., 2, mul(pos, (4.6, 4.6, 7.5)), 1.4); q2 = nz(1., 2, mul(pos, (7.5, 7.5, 5.)), 1.2); c = mul(c, M('ADD', M('SUBTRACT', 1., M('MULTIPLY', M('GREATER_THAN', q, .575), .34)), M('MULTIPLY', M('GREATER_THAN', q2, .60), .34)))
        bv = bevel(.03); d = Q.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; L(bv, d.inputs[0]); L(g.outputs['Normal'], d.inputs[1]); w = M('MULTIPLY', M('LESS_THAN', d.outputs['Value'], .95), M('GREATER_THAN', nz(6, 4), .47)); w = M('MAXIMUM', w, M('GREATER_THAN', nz(4.3, 7), .705)); c = blend(M('MULTIPLY', w, .0 if kind == 'ply' else .75), c, mul_c(Q, hexc('a98254'))); L(bump(M('ADD', gr, M('MULTIPLY', br, .7)), .35, .02, bv), I['Normal']); I['Roughness'].default_value = .68
    elif kind == 'carved':
        gr = nz(1., 4, mul(pos, (9, 9, 2.4)), .7); f = Q.new('ShaderNodeTexVoronoi'); f.feature = 'SMOOTH_F1'; f.inputs['Scale'].default_value = 9.; L(pos, f.inputs['Vector']); c = mul(col, M('ADD', .80, M('MULTIPLY', gr, .38))); c = blend(M('MULTIPLY', ps.outputs[1], .72), c, hexc('d2432c')); L(bump(M('ADD', M('MULTIPLY', gr, .35), f.outputs['Distance']), .22, .03), I['Normal']); I['Roughness'].default_value = .36; I['Coat Weight'].default_value = .35; I['Coat Roughness'].default_value = .25; I['Specular IOR Level'].default_value = .4
    elif kind == 'cloth':
        fold = nz(2.6, 2, mul(pos, (1.5, 1.5, .55)), 1.1); wv = nz(95, 2); c = mul(col, M('ADD', .70, M('ADD', M('MULTIPLY', wv, .34), M('MULTIPLY', fold, .26)))); L(bump(wv, .35, .006, bump(fold, 1., .13)), I['Normal']); I['Roughness'].default_value = .95; I['Sheen Weight'].default_value = .25; I['Specular IOR Level'].default_value = .05
    elif kind == 'sky':
        c = mul(col, M('ADD', .90, M('MULTIPLY', nz(.25, 4), .2))); L(bump(nz(60, 2), .12, .01), I['Normal']); I['Roughness'].default_value = 1; I['Specular IOR Level'].default_value = 0.
    elif kind == 'cotton':
        f = nz(9, 7, None, 1.5); L(bump(f, 1., .14), I['Normal']); I['Roughness'].default_value = 1; I['Subsurface Weight'].default_value = .5; I['Subsurface Radius'].default_value = (.4, .4, .4); I['Subsurface Scale'].default_value = .5; I['Specular IOR Level'].default_value = 0.
    elif kind == 'foil':
        c = mul(col, M('ADD', .75, M('MULTIPLY', nz(.8, 3), .5))); I['Metallic'].default_value = .7; I['Roughness'].default_value = .11; I['Specular IOR Level'].default_value = .7; I['Coat Weight'].default_value = .8; I['Coat Roughness'].default_value = .05
    elif kind == 'dust':
        f = nz(48, 3); c = mul(col, M('ADD', .52, M('ADD', M('MULTIPLY', f, .6), M('MULTIPLY', nz(1.1, 4), .4)))); L(bump(f, .8, .03, bump(nz(5, 4), .7, .09)), I['Normal']); I['Roughness'].default_value = 1; I['Specular IOR Level'].default_value = .05
    elif kind == 'mache': c = mul(col, M('ADD', .6, M('MULTIPLY', nz(3.5, 6), .8))); L(bump(nz(7, 5), .8, .06), I['Normal'])
    elif kind == 'leather': c = mul(col, M('ADD', .7, M('MULTIPLY', nz(6, 5), .6))); L(bump(nz(60, 3), .3, .01, bevel(.02)), I['Normal']); I['Roughness'].default_value = .45
    elif kind == 'straw': f = nz(1., 2, mul(pos, (16, 16, 90))); c = mul(col, M('ADD', .55, M('MULTIPLY', f, .9))); L(bump(f, .8, .015), I['Normal'])
    elif kind == 'gloss': I['Roughness'].default_value = .12; I['Coat Weight'].default_value = .8; I['Specular IOR Level'].default_value = .6
    elif kind == 'metal': I['Metallic'].default_value = .8; I['Roughness'].default_value = .35
    elif kind == 'gem': I['Roughness'].default_value = .1; I['Transmission Weight'].default_value = .35; I['Coat Weight'].default_value = 1.
    # household things of makeshift.py
    elif kind == 'birch':  # paint: 1 - juice stain, along, across
        gr = nz(1., 4, mul(pa.outputs['Vector'], (0., 3.5, 70.)), .4); c = mul(col, M('ADD', .72, M('ADD', M('MULTIPLY', gr, .42), M('MULTIPLY', nz(9, 4), .14)))); c = blend(M('MULTIPLY', M('SUBTRACT', 1., ps.outputs[0]), M('ADD', .35, M('MULTIPLY', nz(7, 4), .8))), c, hexc('c22f4c')); L(bump(gr, .25, .006), I['Normal']); I['Roughness'].default_value = .62
    elif kind == 'corr':  # the edge of corrugated cardboard. paint: 1, along, across
        v = M('SUBTRACT', ps.outputs[2], .5); wv = M('ABSOLUTE', M('SUBTRACT', v, M('MULTIPLY', M('SINE', M('MULTIPLY', ps.outputs[1], 80.)), .30))); f = M('MAXIMUM', M('LESS_THAN', wv, .12), M('GREATER_THAN', M('ABSOLUTE', v), .38)); c = mul(col, M('ADD', .20, M('MULTIPLY', f, .85))); L(bump(f, .8, .02), I['Normal']); I['Roughness'].default_value = .95
    elif kind == 'kraft':
        sp = Q.new('ShaderNodeSeparateXYZ'); L(pos, sp.inputs[0]); rib = M('SINE', M('MULTIPLY', sp.outputs[0], 80.)); c = mul(col, M('MULTIPLY', M('ADD', .55, M('MULTIPLY', ps.outputs[0], .45)), M('ADD', .74, M('ADD', M('MULTIPLY', nz(70, 3), .28), M('ADD', M('MULTIPLY', nz(1.6, 4), .24), M('MULTIPLY', rib, .025)))))); L(bump(rib, .25, .006), I['Normal']); I['Roughness'].default_value = .9
    elif kind == 'paper': c = mul(col, M('ADD', .84, M('MULTIPLY', nz(14, 6), .3))); L(bump(nz(30, 4), .15, .01), I['Normal']); I['Roughness'].default_value = .75
    elif kind in ('matt', 'swab'): c = mul(col, M('ADD', .7, M('MULTIPLY', nz(45, 3), .6))); L(bump(nz(70, 3), .5, .01), I['Normal']); I['Roughness'].default_value = .95
    elif kind == 'enamel': I['Roughness'].default_value = .22; I['Coat Weight'].default_value = .6; I['Coat Roughness'].default_value = .1; I['Specular IOR Level'].default_value = .5
    elif kind == 'tin': L(bump(nz(16, 5), .25, .02), I['Normal']); I['Metallic'].default_value = .95; I['Roughness'].default_value = .24
    elif kind == 'thread': sp = Q.new('ShaderNodeSeparateXYZ'); L(pos, sp.inputs[0]); f = M('SINE', M('ADD', M('MULTIPLY', sp.outputs[2], 260.), M('MULTIPLY', nz(5, 2), 5.))); c = mul(col, M('ADD', .85, M('MULTIPLY', f, .22))); L(bump(f, .6, .012), I['Normal']); I['Roughness'].default_value = .6; I['Sheen Weight'].default_value = .3
    elif kind == 'sponge': f = M('GREATER_THAN', nz(17, 2, None, .6), .56); f2 = M('GREATER_THAN', nz(48, 2), .58); q = M('ADD', M('MULTIPLY', f, .55), M('MULTIPLY', f2, .25)); c = mul(col, M('SUBTRACT', 1.05, q)); L(bump(M('SUBTRACT', 1., q), 1., .04), I['Normal']); I['Roughness'].default_value = 1.
    elif kind == 'scour': f = nz(60, 6, None, 2.); c = mul(col, M('MULTIPLY', M('ADD', .5, M('MULTIPLY', ps.outputs[0], .5)), M('ADD', .25, M('MULTIPLY', f, 1.5)))); L(bump(f, 1., .04), I['Normal']); I['Roughness'].default_value = 1.
    elif kind == 'cork': f = nz(26, 5, None, .5); c = mul(col, M('SUBTRACT', M('ADD', .75, M('MULTIPLY', f, .5)), M('MULTIPLY', M('GREATER_THAN', nz(15, 3), .62), .5))); L(bump(f, .7, .02), I['Normal']); I['Roughness'].default_value = .9
    elif kind == 'sugar': f = nz(75, 2); c = mul(col, M('ADD', .85, M('MULTIPLY', f, .25))); L(bump(f, .8, .015), I['Normal']); I['Roughness'].default_value = .5
    elif kind == 'pasta': c = mul(col, M('ADD', .8, M('MULTIPLY', nz(22, 4), .35))); L(bump(nz(40, 3), .2, .01), I['Normal']); I['Roughness'].default_value = .5
    L(c, I['Base Color']); return m
def mul_c(Q, v): n = Q.new('ShaderNodeRGB'); n.outputs[0].default_value = (*v, 1); return n.outputs[0]

# ------------------------------------------------------------------ stage lights and the picture
def spot(sc, p, t, e, col, ang, bl=.5, r=.12):
    l = bpy.data.lights.new('s', 'SPOT'); l.energy = e; l.color = col; l.spot_size = math.radians(ang); l.spot_blend = bl; l.shadow_soft_size = r; o = bpy.data.objects.new('s', l); o.location = p; o.rotation_euler = (Vector(t) - Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
def picture(strip):
    st.LOW = False; sc = st.reset(); st.B = Bag(); (shelf if strip else town)(); mesh('strip' if strip else 'town'); h = SH if strip else H
    if strip: st.lights(sc, sun=.4, amb=.35, col=(1, .9, .75), sky=(.85, .88, 1)); spot(sc, (-4, -7, 10), (1.2, 0, .4), 2300, (1, .88, .70), 62); spot(sc, (8, -7, 7), (2, 0, .4), 600, (.8, .88, 1), 60)
    else:
        crumbs(); st.lights(sc, sun=.35, amb=.34, col=(1, .92, .8), sky=(.82, .88, 1), rot=(55, 0, 20), ang=8)
        spot(sc, (-9.5, -17, 13), (-.8, -4.5, 1.2), 9500, (1, .90, .74), 50, .7, .16); spot(sc, (10, -16, 11), (3, -2, 1), 4600, (1, .93, .82), 56, .8, .2); spot(sc, (0, -12, 12.5), (0, 7, 2), 7500, (1, .90, .74), 62, .8, .2); spot(sc, (-13, 4, 13), (-6, 18, 3), 5200, (.95, .97, 1), 95, .9, .25); spot(sc, (13, 4, 13), (6, 18, 3), 5200, (.95, .97, 1), 95, .9, .25)
    st.camera(sc, strip, W, h, dof=0 if strip else .8)
    if not strip: sc.camera.data.dof.focus_distance = 13.4
    if not strip and 'close' in st.args:
        for i, (t, an) in enumerate((((-1.75, -6.35, 2.6), 12), ((3.35, -5.0, 1.7), 11), ((-2.6, -6.5, 1.8), 5), ((-.7, -6.6, 2.0), 5), ((3.9, -5.1, .9), 5), ((2.6, -5.1, 2.0), 5))):
            o = sc.camera; ang, fd, rot = o.data.angle, o.data.dof.focus_distance, o.rotation_euler.copy(); d = Vector(t) - o.location; o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); o.data.angle = math.radians(an); o.data.dof.focus_distance = d.length; sc.render.resolution_x = sc.render.resolution_y = 800; q = st.shoot(sc, 'close', 64, False); z = np.ones((800, 800, 4), np.float32); e = q[..., :3] * 1.22; z[..., :3] = np.clip(enc(e * (1 + e * .16) / (1 + e * .62) * 1.24), 0, 1); b = bpy.data.images.new('c', 800, 800); b.pixels.foreach_set(z[::-1].ravel()); b.filepath_raw = os.path.join(st.OBJ, 'close_%d.png' % i); b.file_format = 'PNG'; b.save(); o.data.angle = ang; o.data.dof.focus_distance = fd; o.rotation_euler = rot
        sc.render.resolution_x = W; sc.render.resolution_y = h
    a = st.shoot(sc, 'p2g_' + ('strip' if strip else 'town'), 48 if DRAFT else 224, False); al = np.clip(a[..., 3:], 0, 1); c = a[..., :3] / np.maximum(a[..., 3:], .004); y, x = np.mgrid[0:h, 0:W].astype(float); k = W / 1600
    c = c * 1.22; c = c * (1 + c * .16) / (1 + c * .62) * 1.24; im = np.clip(enc(c), 0, 1); im = im + .05 * np.sin((im - .5) * 2 * math.pi) * .6
    if strip:  # red velvet behind the shelf
        u = x / k + 10 * np.sin(x / k / 71) + 7 * np.sin(x / k / 33 + 1); f = .5 + .5 * np.sin(u / 11.5); f2 = .5 + .5 * np.sin(u / 29. + .7); bg = mix(hx('2c0608'), hx('9a1c1f'), (f ** 1.6 * .65 + f2 * .35)) * (.92 + .16 * noise(h, W, 2.2, 2.2, 3))[..., None] * (1.12 - .5 * y / h)[..., None]; q = np.exp(-(((x / k - 190) / 230) ** 4)); bg = bg * (1 - .35 * q)[..., None]
        im = im * al + bg * (1 - al)
    else: im = im * al + hx('86a8d6') * .6 * (1 - al); v = ((x / W - .5) * 2) ** 2 * .6 + ((y / h - .5) * 2) ** 2 * .5; im = im * (1 - .30 * np.clip(v - .22, 0, 1))[..., None]
    return im + (np.random.default_rng(1).normal(0, .011, (h, W)))[..., None]

st.Bag, st.ball, st.tree, st.pine, st.bush, st.curator, st.box = Bag, ball, tree, pine, bush, curator, soft_box(.02)
st.CAM = Vector((.2, -19.2, 4.9)); st.AIM = Vector((.2, 0, 2.62))
if 'fish' not in st.args: a = picture(False); b = picture(True); st.save('2G', a, b, hx('f0cf8a')); print('STYLES DONE')
