# Everything that can be found, plus the tools. Models face -y and are about 1 to 1.6 wide; export.py stands them on z = 0.
import math, random
import numpy as np
import styles as st, wii as W
from styles import C, hexc, T, R, S, curve
from mathutils import Vector
pi = math.pi

C.update({k: hexc(v) for k, v in dict(
    iron='5c6470', rust='9a5638', copper='e07a45', patina='4fae92', quartz='f2ede6', emerald='1fa45c', emerald2='6fe09a', dark='4b4a52',
    pear='c3c93f', pear2='dfd86a', cone='8a5a36', cone2='c08a58', petal='f7bd22', seed='4a2d18', husk='6e4a2c', cocow='fbf7ee', star='ee7f4a', star2='fbb98a', scal='f2a79a', scal2='fbe0d2', conch='f0c9a4', conch2='e58f7c',
    brim='f3d63a', brim2='fbee8c', brimspot='e8862a', drag='2a8fa8', drag2='7fd3d8', dwing='cfeef5', lady='dd2f22', scarab='d9a21e', scarab2='f6d35c',
    perch='8f9f3c', perch2='4d5d2a', perchf='d8492c', koi='fdf7ee', koi2='ef6a22', puff='e3b94a', puff2='fbf3dc', puffs='8a6a3a', mack='3f7fa6', mack2='21455f', mackb='e4eef0',
    trilo='7d6a58', trilo2='a28c74', bone='efe3c4', bone2='b99a6c', clay='c8693c', clay2='3a2620', clay3='eccfa0', coin='e6b53a', coin2='b9852a', maskg='efb72e', maskt='2fa8a0',
    steel='b4bec8', steel2='7f8b98', polew='c08a52', grip='5a3a28', netb='4fa9d8', redb='e2382c').items()})
def kind(names, *k):
    for n in names.split(): W.KIND[n] = k
kind('iron steel steel2', 'soft', .6, 'box', .85); kind('copper gold coin coin2 maskg scarab scarab2', 'soft', .5, 'box', .85); kind('rust patina dark', 'rock', .9, 'box', .1); kind('quartz', 'gem', .6, 'box', .6); kind('emerald emerald2', 'gem', .5, 'uv', .9)
kind('pear pear2 lady maskt redb', 'soft', .5, 'box', .55); kind('cone cone2 bone bone2 polew', 'wood', .8, 'uv', .1); kind('petal brim brim2 dwing', 'wing', .7, 'uv', .15); kind('seed grip', 'leather', .4, 'box', .1); kind('husk', 'bark', .5, 'box', 0); kind('cocow', 'soft', .5, 'box', .1)
kind('scal scal2 conch conch2', 'shell', .7, 'uv', .4); kind('brimspot drag drag2', 'soft', .4, 'box', .7); kind('perch perch2 koi koi2 mack mack2 mackb puff puff2', 'scales', .8, 'uv', .5); kind('perchf puffs', 'wing', .5, 'uv', .3); kind('trilo trilo2', 'stone', .8, 'box', .2); kind('netb', 'cloth', .3, 'uv', 0)
W.KEYS = list(C)

ball, box, tube, lathe, prism = st.ball, st.box, W.tube, W.lathe, st.prism
def B(): return st.B
class at:
    """with at(matrix, ...): builds inside that frame"""
    def __init__(s, *m): s.m = m
    def __enter__(s):
        for m in s.m: st.B.push(m)
    def __exit__(s, *a):
        for m in s.m: st.B.pop()

def grid(fn, nu, nv, col, wrap=False, colf=None, thick=0):
    """a surface from a function of two numbers 0..1"""
    us = np.linspace(0, 1, nu, endpoint=not wrap); V = [fn(u, v) for v in np.linspace(0, 1, nv) for u in us]; F = []
    for j in range(nv - 1):
        for i in range(nu if wrap else nu - 1): k = (i + 1) % nu; F.append((j * nu + i, j * nu + k, (j + 1) * nu + k, (j + 1) * nu + i))
    V = np.array(V, float)
    if colf: col = np.array([colf(((f[0] % nu) + .5) / nu, (f[0] // nu + .5) / (nv - 1)) for f in F])
    st.B.add(V, F, col)
    if thick: st.B.add(V + np.array(thick), [tuple(reversed(f)) for f in F], col)

def crystal(x, y, h, r, tx, ty, a, b, z=.18, rot=0):
    with at(T(x, y, z), R(ty, 'Y'), R(tx, 'X'), R(rot)):
        V = [(r * math.cos(k * pi / 3) * q, r * math.sin(k * pi / 3) * q, zz) for q, zz in ((.85, 0), (1, h * .74)) for k in range(6)] + [(0, 0, h)]
        F = [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)] + [(6 + k, 6 + (k + 1) % 6, 12) for k in range(6)]
        st.B.add(V, F, np.array([a if k % 2 else a * .5 + b * .5 for k in range(6)] + [b] * 6), None, False)

# ------------------------------------------------------------------ rocks and gems
def riverstone():
    ball((0, 0, .32), (.62, .46, .33), C['rock'], 34)  # smooth from the water, with two veins of quartz going round it
    for d, r in ((.10, .050), (.46, .024)):
        q = math.sqrt(1 - d * d); P = []
        for a in np.linspace(0, 2 * pi, 49): u = (.848 * d - .530 * q * math.cos(a), q * math.sin(a), .530 * d + .848 * q * math.cos(a)); P.append((u[0] * .605, u[1] * .448, .32 + u[2] * .321))
        tube(P, r, C['quartz'], 10)
def skipstone(): ball((0, 0, 0), (.084, .066, .026), C['rock'], 24, .004, 9, 3)  # to throw: flat, a little uneven
def perfectstone():  # as smooth as they come, with one fine white ring
    ball((0, 0, 0), (.088, .072, .030), C['skips'], 34); d = .30; q = math.sqrt(1 - d * d); c, s = math.cos(.3), math.sin(.3); tube([(.088 * (d * c - q * math.cos(a) * s), .072 * (d * s + q * math.cos(a) * c), .030 * q * math.sin(a)) for a in np.linspace(0, 2 * pi, 49)], .0042, C['quartz'], 8)
def iron():
    ball((0, 0, .3), (.62, .5, .36), C['rust'], 20, .22, 2.3, 7, smooth=False); rnd = random.Random(4)
    for i, (x, y, z, s) in enumerate(((-.2, -.22, .5, .38), (.22, -.18, .5, .32), (.02, .05, .62, .36), (.42, -.16, .3, .26), (-.45, -.1, .34, .28), (.1, -.42, .28, .26))):
        with at(T(x, y, z), R(rnd.uniform(0, 90)), R(rnd.uniform(10, 50), 'X'), R(rnd.uniform(0, 60), 'Y')): box((0, 0, 0), (s, s, s), C['iron'])
def copper():
    ball((0, 0, .26), (.6, .48, .32), C['rock'], 20, .22, 2.6, 11, smooth=False)
    for i, (x, y, z, r) in enumerate(((-.12, -.18, .5, .24), (.12, -.1, .66, .2), (.28, -.24, .44, .2), (-.32, -.12, .4, .17), (.02, .02, .84, .14), (-.24, .05, .62, .16), (.02, -.4, .32, .15))): ball((x, y, z), (r, r * .9, r * 1.05), C['copper'], 18, .28, 3.4, i * 3)
    for i, (x, y, z, r) in enumerate(((.4, -.06, .5, .13), (-.36, -.26, .3, .14), (.2, -.42, .22, .12), (-.06, -.1, .74, .1))): ball((x, y, z), r, C['patina'], 14, .25, 4, i + 40)
def amethyst(): st.crystals()
def gold():
    ball((0, 0, .32), (.58, .46, .4), C['quartz'], 18, .24, 2.4, 21, smooth=False)
    for i, (x, y, z, r) in enumerate(((-.1, -.3, .5, .2), (.18, -.28, .38, .17), (.05, -.1, .72, .19), (-.32, -.22, .3, .13), (.38, -.12, .5, .13), (.2, .05, .66, .12), (-.02, -.42, .24, .12))): ball((x, y, z), (r, r * .85, r * .9), C['gold'], 18, .3, 3.1, i * 5)
def emerald():
    ball((0, 0, .14), (.66, .5, .28), C['dark'], 18, .24, 2.4, 9, smooth=False)
    for i, (x, y, h, r, tx, ty) in enumerate(((0, 0, 1.05, .26, 3, 4), (-.32, -.05, .7, .17, 4, -18), (.33, .02, .78, .19, 0, 20), (.06, -.28, .48, .14, 24, 6), (-.12, .2, .7, .14, -14, -6), (.52, -.12, .4, .1, 10, 36))):
        with at(T(x, y, .16), R(ty, 'Y'), R(tx, 'X'), R(i * 23)):
            V = [(r * math.cos(k * pi / 3), r * math.sin(k * pi / 3), z) for z in (0, h * .9) for k in range(6)] + [(r * .78 * math.cos(k * pi / 3), r * .78 * math.sin(k * pi / 3), h) for k in range(6)]
            F = [(j * 6 + k, j * 6 + (k + 1) % 6, j * 6 + 6 + (k + 1) % 6, j * 6 + 6 + k) for j in (0, 1) for k in range(6)] + [tuple(range(12, 18))]; st.B.add(V, F, np.array([C['emerald'] if k % 2 else C['emerald'] * .6 + C['emerald2'] * .4 for k in range(6)] + [C['emerald2']] * 7), None, False)

# ------------------------------------------------------------------ plants
def leafy(P, wd, col, up=(0, 0, 1), n=7):
    """a pointed leaf along a line of points"""
    P = [Vector(p) for p in curve(P, 4)]; m = len(P); V = []; u = Vector(up)
    for i, p in enumerate(P):
        t = (P[min(i + 1, m - 1)] - P[max(i - 1, 0)]).normalized(); s = t.cross(u).normalized(); w = wd * math.sin(pi * min(1, (i / (m - 1)) * .93 + .05)) ** .8; k = u * (w * .28); V += [tuple(p - s * w + k), tuple(p), tuple(p + s * w + k)]
    F = [(i * 3 + a, i * 3 + a + 1, i * 3 + a + 4, i * 3 + a + 3) for i in range(m - 1) for a in (0, 1)]; st.B.add(V, F, col)
def apple():
    lathe([(.02, .10), (.18, .02), (.36, .06), (.50, .24), (.55, .46), (.50, .68), (.36, .82), (.20, .86), (.08, .78), (.01, .74)], C['apple'], 30); tube(curve([(0, 0, .72), (.02, 0, .9), (.09, 0, 1.06)]), .035, C['bark'], 8); leafy([(.05, 0, .92), (.2, -.05, 1.04), (.42, -.08, .98)], .11, C['leaf2'])
def pear():
    lathe([(.02, .06), (.16, .0), (.36, .06), (.50, .26), (.52, .44), (.42, .66), (.29, .86), (.23, 1.04), (.18, 1.16), (.08, 1.21), (.01, 1.19)], C['pear'], 30); tube(curve([(0, 0, 1.17), (.02, 0, 1.3), (-.05, 0, 1.44)]), .035, C['bark'], 8); leafy([(.0, 0, 1.28), (.18, -.05, 1.36), (.38, -.08, 1.26)], .1, C['leaf'])
def mushroom():
    with at(T(-.12, .05, 0)): st.mushroom(.62, .46)
    with at(T(.40, -.10, 0), R(8, 'Y')): st.mushroom(.36, .27)
    with at(T(.06, -.42, 0), R(-10, 'Y')): st.mushroom(.22, .18)
def pinecone():
    with at(T(0, 0, .02), R(8, 'Y')):
        lathe([(.02, .0), (.24, .1), (.36, .35), (.30, .7), (.12, .98), (.01, 1.06)], C['cone'], 20)
        for i in range(74):
            t = i / 74; z = .08 + .92 * t; r = .40 * math.sin(pi * min(1, .20 + .78 * t)) ** .8; a = i * 2.39996
            with at(T(0, 0, z), R(math.degrees(a)), T(r * .82, 0, 0), R(-28 + 50 * t, 'Y')): ball((.05, 0, 0), (.135 * (1.05 - .5 * t), .12 * (1.05 - .55 * t), .032), C['cone2'] if i % 3 else C['cone'], 12)
def sunflower():
    tube(curve([(0, .1, 0), (.03, .1, .4), (0, .05, .86)]), .035, C['leaf'], 10); leafy([(.02, .1, .3), (.2, .02, .42), (.42, -.04, .36)], .12, C['leaf2']); leafy([(.0, .1, .22), (-.2, .04, .34), (-.4, 0, .30)], .11, C['leaf'])
    with at(T(0, 0, .98), R(72, 'X')):
        for ring, (n, l, w, z) in enumerate(((15, .52, .085, 0), (15, .44, .08, .035))):
            for i in range(n): a = 2 * pi * (i + ring * .5) / n; d = (math.cos(a), math.sin(a)); leafy([(d[0] * .16, d[1] * .16, z), (d[0] * l * .65, d[1] * l * .65, z + .04), (d[0] * l, d[1] * l, z - .01)], w, C['petal'])
        ball((0, 0, .03), (.235, .235, .085), C['seed'], 24)
        for i in range(60): a = i * 2.39996; r = .022 * math.sqrt(i) * 1.28; ball((r * math.cos(a), r * math.sin(a), .115 - r * r * .8), .017, C['cone2'] if i < 34 else C['petal'], 6)
def coconut():
    ball((-.14, .1, .44), (.44, .44, .46), C['husk'], 30, .03, 6, 3)
    for a in (90, 210, 330): ball((-.14 + .13 * math.cos(math.radians(a)) + .06, -.315, .55 + .11 * math.sin(math.radians(a))), (.05, .03, .05), C['black'], 10)
    with at(T(.52, -.24, .16), R(-28, 'Y'), R(24, 'X')):
        lathe([(.02, -.2), (.18, -.17), (.30, -.05), (.34, .1), (.335, .13), (.29, .13), (.285, .12)], C['husk'], 26); lathe([(.292, .125), (.27, .125), (.25, .06), (.16, -.06), (.01, -.1)], C['cocow'], 26)

# ------------------------------------------------------------------ the beach
def scallop():
    n = 65
    def f(u, v, s=1):
        a = math.radians(-78 + 156 * u); r = v * (1.0 + .035 * math.cos(u * 11 * 2 * pi)) * (.86 + .14 * math.cos(a)); d = .26 * math.sin(pi * min(1, v * .86 + .06)) * (1 + .13 * math.cos(u * 11 * 2 * pi) * v); return (r * math.sin(a) * .72, -d * s, r * math.cos(a) * .92)
    with at(T(0, .1, .1), R(-12, 'X')):
        grid(f, n, 12, C['scal'], colf=lambda u, v: C['scal2'] if (v * 5.2) % 1 > .52 else C['scal']); grid(lambda u, v: f(u, v, .12), n, 6, C['scal2'])
        for s in (-1, 1): prism([(0, -.02), (s * .26, -.02), (s * .22, .13), (s * .05, .16)][::s], .06, C['scal'])
        ball((0, -.02, .02), (.09, .05, .08), C['scal'], 14)
def starfish():
    def rad(a): return .27 + .45 * ((math.cos(5 * a) + 1) / 2) ** 2.4
    def f(u, v):
        a = u * 2 * pi + pi / 2; r = rad(a - pi / 2) * v; ridge = (max(0, math.cos(5 * (a - pi / 2))) ** 3); return (r * math.cos(a), r * math.sin(a), .20 * (1 - v ** 2.2) * (.55 + .45 * (1 - v)) + .10 * ridge * (1 - v ** 3))
    grid(f, 80, 12, C['star'], True); grid(lambda u, v: (lambda p: (p[0], p[1], 0))(f(u, v)), 80, 2, C['star2'], True)
    for k in range(5):
        a = 2 * pi * k / 5 + pi / 2
        for i in range(8): r = .06 + i * .078; z = f((a - pi / 2) / (2 * pi) % 1, min(1, r / .72))[2]; ball((r * math.cos(a), r * math.sin(a), z), .03 - .0022 * i, C['star2'], 8)
        for i in range(4):
            for s in (-1, 1): r = .16 + i * .1; b = a + s * (.42 - i * .075); v = min(.96, r / rad(b - pi / 2)); z = f(((b - pi / 2) / (2 * pi)) % 1, v)[2]; ball((r * math.cos(b), r * math.sin(b), z), .018, C['star2'], 6)
def conch():
    P = []; Rr = []; n = 110
    for i in range(n + 1): t = i / n; a = t * 4.6 * 2 * pi; g = math.exp(2.6 * (t - 1)); P.append((.36 * g * math.cos(a), .36 * g * math.sin(a), .95 * (1 - g) + .1)); Rr.append((.33 * g + .01, .30 * g + .01))
    with at(T(-.05, 0, .42), R(100, 'Y'), R(200)):
        tube(P, Rr, C['conch'], 18, colf=None)
        for i in range(12): t = .58 + i * .037; a = t * 4.6 * 2 * pi; g = math.exp(2.6 * (t - 1)); r = .36 * g + .30 * g; c = Vector((r * math.cos(a), r * math.sin(a), .95 * (1 - g) + .1 + .14 * g)); d = Vector((math.cos(a), math.sin(a), .5)).normalized(); tube([c - d * .04, c + d * .05 * (.6 + g), c + d * .2 * g], [.07 * g, .05 * g, .005], C['conch'], 8)
        a = 4.6 * 2 * pi; c = Vector((.36 * math.cos(a), .36 * math.sin(a), .1)); tng = Vector((-math.sin(a), math.cos(a), 0))
        with at(T(*(c + tng * .0))): ball((0, 0, -.12), (.30, .30, .34), C['conch2'], 20); tube(curve([(0, 0, -.2), (.03, .02, -.5), (.1, .02, -.78)]), [.22 - .009 * i for i in range(17)], C['conch'], 12)

# ------------------------------------------------------------------ insects
def wings(outer, lower, c1, c2, spots, edge='black', fold=0, body='black'):
    for s in (-1, 1):
        with at(S(s, 1, 1), R(-fold, 'Y')):
            for poly, cin, k in ((lower, c2, .0), (outer, c1, .012)):
                p = curve([(x, y, k) for x, y in poly] + [(poly[0][0], poly[0][1], k)], 6)[:-1]; c = np.mean(p, 0); m = len(p); inn = [c + (a - c) * (.8 if edge == 'black' else .92) for a in p]
                for z, rv in ((0, False), (.016, True)):  # both sides
                    o = [tuple(q + np.array((0, 0, -z))) for q in p]; i2 = [tuple(q + np.array((0, 0, .006 if not z else -z - .006))) for q in inn]; f = tuple(range(m)); f = tuple(reversed(f)) if rv else f; st.B.add(o, [f], C[edge], None, False); st.B.add(i2, [f], C[cin], None, False)
            for x, y, r, cc in spots: st.B.add([(x + r * math.cos(a), y + r * math.sin(a), .026) for a in np.linspace(0, 2 * pi, 12, False)], [tuple(range(12))], C[cc], None, False)
        tube(curve([(s * .03, .3, .03), (s * .1, .46, .1), (s * .2, .56, .12)]), .012, C['black'], 6); ball((s * .2, .56, .12), .025, C['black'], 8)
    tube([(0, -.36, 0), (0, -.2, .01), (0, 0, .02), (0, .16, .02), (0, .28, .02), (0, .34, .02)], [.02, .045, .05, .065, .055, .02], C[body], 12)
def turned(f):
    def g():
        with at(R(180)): f()
    return g
@turned
def morpho(): wings([(.03, .06), (.3, .5), (.62, .72), (.84, .66), (.8, .36), (.56, .08), (.05, -.03)], [(.05, .0), (.5, .02), (.66, -.2), (.58, -.44), (.42, -.4), (.34, -.62), (.24, -.44), (.05, -.14)], 'wing', 'wing2', [(.72, .57, .04, 'white'), (.76, .43, .03, 'white'), (.54, -.3, .04, 'white')])
@turned
def brimstone(): wings([(.03, .08), (.26, .46), (.56, .62), (.86, .74), (.76, .46), (.62, .14), (.05, -.02)], [(.05, .02), (.52, .06), (.60, -.14), (.66, -.36), (.42, -.42), (.2, -.36), (.05, -.12)], 'brim', 'brim2', [(.46, .32, .045, 'brimspot'), (.36, -.14, .045, 'brimspot')], 'brim2', body='seed')
@turned
def dragonfly():
    P = [(0, .1 - .1 * i, .06 + .006 * i) for i in range(11)]; tube(P, [.075, .06, .05, .045, .043, .042, .042, .042, .045, .05, .03], C['drag'], 12, colf=None)
    for i in range(1, 10): tube([(0, .06 - .1 * i, .06 + .006 * i), (0, .035 - .1 * i, .06 + .006 * i)], .053, C['drag2'], 12)
    ball((0, .2, .08), (.105, .16, .105), C['drag'], 18); ball((0, .40, .08), (.09, .07, .08), C['drag'], 14)
    for s in (-1, 1):
        ball((s * .075, .42, .10), (.075, .075, .085), C['drag2'], 14)
        for poly in ([(.05, .24), (.35, .36), (.8, .40), (.94, .33), (.78, .24), (.4, .2), (.05, .18)], [(.05, .12), (.4, .14), (.78, .08), (.86, -.02), (.66, -.08), (.35, -.04), (.05, .05)]):
            p = curve([(s * x, y, .14) for x, y in poly] + [(s * poly[0][0], poly[0][1], .14)], 5)[:-1]; f = tuple(range(len(p))); st.B.add(p, [f if s > 0 else f[::-1]], C['dwing'], None, False); st.B.add([(a, b, .13) for a, b, c in p], [f[::-1] if s > 0 else f], C['dwing'], None, False); tube([(s * .05, poly[0][1], .14), (s * .4, (poly[1][1]) * .99, .142), (s * .8, poly[2][1] - .02, .14)], .012, C['drag'], 6)
        for y in (.14, .22, .3): tube([(s * .06, y, .02), (s * .16, y + .04, -.03), (s * .2, y + .08, -.08)], [.016, .012, .008], C['black'], 6)
def legs(ys, r, reach, c='black', z=.2):
    for s in (-1, 1):
        for y, a in ys: a = math.radians(a); dx, dy = math.cos(a) * s, math.sin(a); tube([(s * r * .6, y, z), (s * r + dx * reach * .45, y + dy * reach * .5, z + .1), (s * r + dx * reach * .85, y + dy * reach * .9, .04), (s * r + dx * reach, y + dy * reach * 1.1, .015)], [.045, .042, .03, .016], C[c], 8)
def ladybug():
    ball((0, .06, .12), (.46, .52, .40), C['lady'], 34, colf=lambda v: C['black'] if v[2] < -.02 or abs(v[0]) < .035 and v[1] > -.75 else C['lady'])
    for x, y, r in ((.2, -.18, .09), (.29, .12, .1), (.16, .36, .085)):
        for s in (-1, 1): q = Vector((s * x / .46, y / .52, 0)); z = math.sqrt(max(0, 1 - q.x ** 2 - q.y ** 2)); nz = Vector((q.x / .46, q.y / .52, z / .4)).normalized(); c = Vector((s * x, .06 + y, .12 + .4 * z)); a = nz.orthogonal().normalized(); b = nz.cross(a); st.B.add([tuple(c + nz * .012 - nz * (.0) + a * r * math.cos(t) + b * r * math.sin(t) - nz * .02) for t in np.linspace(0, 2 * pi, 12, False)] + [tuple(c + nz * .03)], [(i, (i + 1) % 12, 12) for i in range(12)], C['black'])
    ball((0, -.46, .2), (.26, .17, .2), C['black'], 22); ball((0, -.40, .27), (.30, .16, .17), C['black'], 20)
    for s in (-1, 1): ball((s * .16, -.52, .30), (.075, .05, .06), C['white'], 12); tube(curve([(s * .08, -.58, .28), (s * .15, -.7, .36), (s * .24, -.76, .36)]), .016, C['black'], 6)
    legs(((-.2, -30), (.08, 5), (.36, 38)), .34, .34, z=.12)
stag = st.beetle
def scarab():
    for s in (-1, 1): ball((s * .14, .18, .22), (.30, .46, .28), C['scarab'], 30, colf=lambda v: C['scarab2'] if (abs(v[0]) * 5 + .15) % 1 < .3 else C['scarab'])
    ball((0, -.28, .23), (.37, .22, .22), C['scarab2'], 26); ball((0, -.5, .19), (.24, .15, .13), C['scarab'], 22); tube(curve([(0, -.56, .24), (0, -.72, .38), (0, -.68, .58)]), [.06 - .003 * i for i in range(17)], C['scarab'], 10)
    for s in (-1, 1): ball((s * .18, -.54, .22), .045, C['black'], 12); [ball((s * (.05 + k * .08), -.635 + k * .025, .16), (.035, .05, .03), C['scarab2'], 8) for k in range(3)]
    legs(((-.22, -36), (.1, 4), (.36, 38)), .36, .46, 'scarab')

# ------------------------------------------------------------------ fish: heads to the left (-x)
def body(ln, ht, wd, colf, blunt=.75):
    xs = np.linspace(-.72, .62, 52); P = []; Rr = []; keep = st.seg; st.seg = lambda n: n  # fine enough for the pattern to have smooth edges
    for x in xs: t = (x + .72) / 1.34; h = ht * math.sin(pi * min(1, t ** blunt * .97 + .02)) ** .75; P.append((x * ln, 0, 0)); Rr.append((max(.015, h * wd), max(.02, h + .05 * t)))
    tube(P, Rr, colf((0, 0, 0)), 36, colf=colf); st.seg = keep
def eyes(x, z, y, r=.072, iris='gold'):
    for s in (-1, 1): ball((x, s * y, z), (r, r * .55, r), C['white'], 16); ball((x - .008, s * (y + r * .42), z), (r * .62, r * .3, r * .62), C[iris] if iris else C['black'], 12); ball((x - .012, s * (y + r * .60), z), (r * .38, r * .2, r * .38), C['black'], 10)
def sidefin(x, z, c, k=1, y=.18):
    for s in (-1, 1):
        with at(T(x, s * y, z), R(s * 28, 'X'), R(s * -26)): prism([(0, .06 * k), (.02, -.08 * k), (.28 * k, -.16 * k), (.32 * k, .04 * k)], .025, C[c])
def perch():
    body(1.1, .34, .5, lambda v: C['puff2'] if v[2] < -.17 else C['perch2'] if abs(((v[0] + .5) * 4.4) % 1 - .5) < .19 and v[0] > -.45 and v[2] > -.1 else C['perch'])
    prism([(.62, .02), (1.04, -.34), (.92, 0), (1.06, .34)], .035, C['perchf']); prism([(-.36, .28), (-.2, .56), (-.08, .50), (.02, .57), (.12, .46), (.22, .28)], .03, C['perch2']); prism([(.28, .22), (.36, .42), (.56, .32), (.52, .12)], .03, C['perchf']); prism([(.12, -.26), (.2, -.5), (.44, -.42), (.38, -.16)], .03, C['perchf']); sidefin(-.2, -.08, 'perchf', .9); eyes(-.58, .07, .10)
def koi():
    def c(v): q = math.sin(v[0] * 5.1 + 1.2) + math.sin(v[1] * 9 + v[0] * 3) * .5; return C['koi2'] if q > .35 and v[2] > -.16 else C['koi']
    body(1.18, .32, .66, c, .7); prism(curve2([(.68, .03), (1.1, -.42), (1.04, -.1), (1.16, .02), (1.04, .14), (1.12, .44)]), .03, C['koi2']); prism([(-.2, .28), (-.02, .5), (.36, .34), (.42, .18)], .03, C['koi2']); prism([(.2, -.24), (.32, -.46), (.5, -.38), (.44, -.16)], .03, C['koi']); sidefin(-.28, -.12, 'koi', 1.1, .2); eyes(-.62, .06, .125, .06, None)
    for s in (-1, 1): tube(curve([(-.80, s * .05, -.08), (-.92, s * .1, -.16), (-.9, s * .14, -.26)]), .012, C['koi2'], 6)
def curve2(P): return P
clownfish = st.fish
def puffer():
    keep = st.seg; st.seg = lambda n: n; ball((0, 0, 0), (.52, .46, .46), C['puff'], 34, colf=lambda v: C['puff2'] if v[2] < -.12 else C['puff']); st.seg = keep
    for a, b, r in ((-40, 50, .085), (15, 62, .10), (70, 48, .09), (130, 55, .085), (200, 52, .09), (255, 40, .08), (-85, 30, .075), (20, 22, .07), (95, 16, .075), (160, 20, .07), (225, 14, .065), (-35, 14, .06)):  # round spots lying on the skin
        a = math.radians(a); b = math.radians(b); n = Vector((math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b))); p = Vector((n.x * .52, n.y * .46, n.z * .46)); n = Vector((n.x / .52, n.y / .46, n.z / .46)).normalized(); q = n.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        with at(T(*p), q): ball((0, 0, 0), (r, r, .012), C['puffs'], 18)
    n = 90
    for i in range(n):
        z = 1 - 2 * (i + .5) / n; r = math.sqrt(1 - z * z); a = i * 2.39996; d = Vector((r * math.cos(a), r * math.sin(a), z))
        if d.x < -.78 or d.x > .86: continue
        p = Vector((d.x * .52, d.y * .46, d.z * .46)); tube([p * .97, p + d * .11], [.026, .004], C['puff2'] if d.z < -.1 else C['puffs'], 6)
    prism([(.46, .06), (.80, .24), (.76, 0), (.80, -.24), (.46, -.06)], .035, C['puffs']); prism([(.16, .42), (.3, .62), (.46, .5), (.38, .28)], .03, C['puffs']); eyes(-.34, .17, .30, .10, 'gold'); ball((-.52, 0, -.02), (.07, .10, .055), C['puff2'], 14); ball((-.575, 0, -.02), (.02, .05, .012), C['black'], 10)
    for s in (-1, 1):
        with at(T(.02, s * .43, -.02), R(s * 34, 'X'), R(s * -40)): prism([(0, .08), (0, -.08), (.24, -.13), (.26, .1)], .025, C['puffs'])
def mackerel():
    body(1.24, .22, .72, lambda v: C['mackb'] if v[2] < -.03 else C['mack2'] if abs((v[0] * 7 + v[2] * 5) % 1 - .5) < .17 and v[2] > .02 else C['mack'], .62)
    prism([(.72, .02), (1.12, -.36), (.92, 0), (1.14, .38)], .03, C['mack2']); prism([(-.3, .18), (-.22, .42), (-.05, .2)], .025, C['mack2']); prism([(.18, .16), (.24, .32), (.4, .12)], .025, C['mack2']); prism([(.2, -.14), (.28, -.3), (.42, -.1)], .025, C['mack'])
    for i in range(4): x = .48 + i * .08; prism([(x, .09 - i * .012), (x + .03, .15 - i * .012), (x + .06, .08 - i * .012)], .02, C['mack2']); prism([(x, -.08 + i * .012), (x + .06, -.07 + i * .012), (x + .03, -.14 + i * .012)], .02, C['mack'])
    sidefin(-.34, -.02, 'mack2', .7, .14); eyes(-.70, .04, .10, .062)

# ------------------------------------------------------------------ under the ground
ammonite = st.ammonite
def trilobite():
    with at(T(0, 0, .0)):
        ball((0, 0, .03), (.62, .84, .10), C['rock'], 26, .10, 2, 5)
        for i in range(12):
            t = i / 11; y = -.24 + .78 * t; w = .46 * math.sqrt(max(.02, 1 - ((t - .12) / .98) ** 2)) + .03; z = .13
            tube(curve([(-w, y + .1, z - .02), (-w * .62, y + .015, z + .07), (-w * .36, y, z + .07), (0, y - .02, z + .155), (w * .36, y, z + .07), (w * .62, y + .015, z + .07), (w, y + .1, z - .02)], 3), [.036] * 19, C['trilo'] if i % 2 else C['trilo2'], 8)
        ball((0, -.44, .11), (.50, .26, .13), C['trilo'], 26); ball((0, -.44, .17), (.19, .21, .15), C['trilo2'], 22); ball((0, .60, .10), (.2, .13, .08), C['trilo'], 18)
        for s in (-1, 1): ball((s * .27, -.44, .21), (.075, .10, .075), C['black'], 14); tube(curve([(s * .44, -.38, .12), (s * .52, -.1, .1), (s * .5, .16, .09)]), [.05 - .0024 * i for i in range(17)], C['trilo'], 8)
def tooth():
    with at(T(-.1, 0, .0), R(0)):
        P = curve([(0, 0, .02), (-.06, 0, .3), (.0, 0, .66), (.22, 0, 1.0), (.42, 0, 1.16)], 8); m = len(P); tube(P, [(.30 * (1 - i / m) ** .62 + .004, .21 * (1 - i / m) ** .7 + .004) for i in range(m)], C['bone'], 20, colf=lambda v: C['bone2'] if v[2] < .30 else C['bone'], up=(0, 1, 0)); ball((-.02, 0, .06), (.33, .25, .13), C['bone2'], 18, .14, 3, 2)
def pot():
    lathe([(.01, .02), (.2, 0), (.22, .05), (.2, .09), (.34, .26), (.47, .52), (.46, .74), (.30, .92), (.19, 1.0), (.17, 1.14), (.25, 1.22), (.255, 1.26), (.19, 1.25), (.13, 1.12), (.12, 1.0)], C['clay'], 40, colf=lambda v: C['clay2'] if .50 < v[2] < .56 or .70 < v[2] < .78 or v[2] < .06 or v[2] > 1.2 else C['clay3'] if .56 < v[2] < .70 else C['clay'])
    for i in range(12): a = 2 * pi * i / 12; r = .478; prism_at((r * math.cos(a), r * math.sin(a), .635), a, .055)
    for s in (-1, 1): tube(curve([(s * .17, 0, 1.12), (s * .40, 0, 1.12), (s * .46, 0, .94), (s * .38, 0, .84)]), .042, C['clay'], 10)
def prism_at(p, a, r):
    with at(T(*p), R(math.degrees(a) + 90)): prism([(-r, -.05), (r, -.05), (0, .06)], .012, C['clay2'])
def coin():
    with at(T(0, 0, .52), R(90, 'X')):
        lathe([(.01, -.045), (.50, -.045), (.52, -.03), (.52, .03), (.50, .045), (.44, .045), (.43, .025), (.01, .025)], C['coin'], 48)
        for i in range(30): a = 2 * pi * i / 30; ball((.475 * math.cos(a), .475 * math.sin(a), .045), .014, C['coin2'], 6)
        ball((0, .06, .02), (.17, .20, .05), C['coin2'], 20); ball((-.16, .03, .02), (.06, .045, .04), C['coin2'], 12); ball((.02, -.2, .02), (.2, .09, .04), C['coin2'], 16)
        for i in range(5): a = math.radians(30 + 32 * i); tube([(.16 * math.cos(a), .08 + .18 * math.sin(a), .03), (.27 * math.cos(a), .08 + .30 * math.sin(a), .03)], [.026, .008], C['coin2'], 6)
def mask():
    with at(T(0, 0, .62)):
        for i in range(13):
            a = math.radians(-30 + 20 * i); d = (math.cos(a), math.sin(a)); l = .74 if i % 2 else .62; n = (-d[1], d[0]); prism([(d[0] * .36 - n[0] * .085, d[1] * .36 - n[1] * .085), (d[0] * l, d[1] * l), (d[0] * .36 + n[0] * .085, d[1] * .36 + n[1] * .085)][::1], .05, C['maskt'] if i % 2 else C['coin'])
        ball((0, 0, 0), (.40, .2, .50), C['maskg'], 36); lathe_y(.43, .05, C['coin'])
        ball((0, -.19, -.02), (.055, .09, .15), C['maskg'], 16); ball((0, -.215, -.12), (.085, .06, .05), C['maskg'], 14)
        for s in (-1, 1):
            ball((s * .155, -.172, .07), (.095, .035, .045), C['black'], 16); tube(curve([(s * .05, -.205, .13), (s * .16, -.205, .19), (s * .28, -.15, .14)]), .022, C['maskt'], 8); ball((s * .21, -.145, -.13), (.05, .03, .05), C['maskt'], 14); ball((s * .4, .0, -.1), (.05, .05, .09), C['coin'], 12)
        tube(curve([(-.13, -.16, -.27), (0, -.185, -.30), (.13, -.16, -.27)]), .026, C['black'], 8); ball((0, -.165, .34), (.06, .04, .06), C['redb'], 16)
def lathe_y(r, h, c):
    P = [(r * .98 * math.cos(a), .05, r * 1.24 * math.sin(a)) for a in np.linspace(0, 2 * pi, 41)]; tube(P, h, c, 8)

# ------------------------------------------------------------------ one each for the wings that had nothing yet
C.update({k: hexc(v) for k, v in dict(antl='9c7650', antl2='e6d3ae', dial='f7f0dc', dialink='33302f', canv='cfe6ea', seaa='3f8fae', seab='2c6d92', sail='f8f2e2', spud='b58a4e', spud2='8a6236', spud3='cda466', brassy='d8a83e', enam='2f3238').items()})
kind('antl antl2', 'bark', .55, 'uv', .1); kind('dial canv seaa seab sail', 'soft', .6, 'box', .1); kind('brassy enam dialink', 'soft', .5, 'box', .8); kind('spud spud2 spud3', 'clay', .6, 'box', .1)
def antler():
    def beam(P, r0, r1, n=8):
        Q = curve(P, n); m = len(Q); tube(Q, [r0 + (r1 - r0) * (i / (m - 1)) ** 1.1 for i in range(m)], C['antl'], 12, colf=lambda v: C['antl2'] if v[2] > .98 or v[0] < -.62 else C['antl'])
        ball(Q[-1], r1 * 1.0, C['antl2'], 10)
    with at(T(0, 0, .08)):
        beam([(.34, 0, .02), (.16, .03, .2), (-.12, .06, .52), (-.22, .05, .88), (.02, 0, 1.18), (.36, -.06, 1.34)], .085, .022)  # the main beam and what branches off it
        beam([(.10, .03, .27), (-.18, -.10, .28), (-.46, -.17, .40), (-.66, -.17, .62)], .056, .012); beam([(-.12, .06, .53), (-.36, -.04, .66), (-.58, -.10, .88), (-.66, -.10, 1.06)], .052, .012); beam([(-.22, .05, .90), (-.36, .02, 1.12), (-.36, -.03, 1.40)], .046, .012); beam([(-.02, 0, 1.16), (.02, -.03, 1.34), (.10, -.06, 1.52)], .036, .011)
        ball((.36, 0, .0), (.14, .13, .06), C['antl'], 18, .12, 7, 2); ball((.40, 0, -.03), (.09, .085, .05), C['antl2'], 14)
def watch():
    with at(T(0, 0, .56), R(6, 'X'), R(90, 'X')):
        lathe([(.01, -.09), (.42, -.09), (.50, -.05), (.52, .0), (.50, .05), (.455, .075), (.44, .055), (.01, .055)], C['brassy'], 40); lathe([(.01, .056), (.44, .056), (.44, .06), (.01, .062)], C['dial'], 40)
        for i in range(12): a = i * pi / 6; k = .32 if i % 3 == 0 else .36; tube([(k * math.sin(a), k * math.cos(a), .068), (.41 * math.sin(a), .41 * math.cos(a), .068)], .014 if i % 3 == 0 else .008, C['dialink'], 5)
        for a, l, w in ((-55, .22, .018), (62, .33, .012)): a = math.radians(a); tube([(-.05 * math.sin(a), -.05 * math.cos(a), .078), (l * math.sin(a), l * math.cos(a), .078)], [w, w * .5], C['dialink'], 6)
        ball((0, 0, .08), .026, C['brassy'], 10); lathe_ring2((0, -.22, .066), .085, .007, 'dialink'); tube([(0, -.22, .07), (.035, -.165, .07)], .006, C['dialink'], 5)
        tube([(0, .50, 0), (0, .60, 0)], [.05, .045], C['brassy'], 12); ball((0, .635, 0), (.085, .055, .085), C['brassy'], 18); lathe_ring2((0, .74, 0), .105, .018, 'brassy')
    P = curve([(.10, .0, 1.32), (.30, -.02, 1.22), (.56, -.04, .72), (.60, -.10, .20), (.46, -.36, .035), (.12, -.44, .035), (-.24, -.40, .035), (-.40, -.46, .035)], 7)  # the chain runs down and lies on the stand
    for i in range(0, len(P) - 1): p = Vector(P[i]); q = Vector(P[i + 1]); tube([p - (q - p) * .15, q + (q - p) * .15], .026 if i % 2 else .017, C['brassy'], 6)
def lathe_ring2(p, r, w, k): tube([(p[0] + r * math.cos(a), p[1] + r * math.sin(a), p[2]) for a in np.linspace(0, 2 * pi, 21)], w, C[k], 7)
def painting():
    with at(R(-8, 'X'), T(0, 0, .52)):
        for s in (-1, 1): box((s * .66, 0, 0), (.13, .12, 1.03), C['brassy']); box((0, 0, s * .45), (1.2, .12, .13), C['brassy']); box((s * .585, -.05, 0), (.03, .06, .80), C['gold']); box((0, -.05, s * .375), (1.18, .06, .03), C['gold'])
        for a in (-1, 1):
            for b in (-1, 1): ball((a * .66, -.055, b * .45), (.085, .04, .085), C['gold'], 14)
        box((0, .02, 0), (1.2, .06, .8), C['canv']); ball((.30, -.012, .17), (.10, .012, .10), C['puff'], 20)
        prism_at2([(-.58, -.38), (.58, -.38), (.58, -.05), (-.58, -.05)], -.014, .02, 'seaa'); prism_at2([(-.58, -.38), (.58, -.38), (.58, -.20), (.3, -.15), (.05, -.21), (-.25, -.15), (-.58, -.22)], -.026, .02, 'seab')
        prism_at2([(-.33, -.12), (-.27, -.19), (.0, -.19), (.08, -.12)], -.036, .02, 'redb'); tube([(-.12, -.036, -.12), (-.12, -.036, .25)], .009, C['grip'], 5); prism_at2([(-.10, -.08), (.10, -.08), (-.10, .23)], -.036, .012, 'sail'); prism_at2([(-.14, -.08), (-.14, .17), (-.28, -.08)], -.036, .012, 'sail')
        for x, z in ((-.40, .26), (-.28, .20), (.02, .30)): tube([(x - .05, -.014, z + .02), (x, -.014, z), (x + .05, -.014, z + .025)], .006, C['dialink'], 4)
    tube([(0, .38, .0), (0, .10, .66)], .03, C['polew'], 6)  # it leans on its own leg
def prism_at2(P, y, d, k):
    with at(T(0, y, 0)): prism(P, d, C[k])
def microscope():
    prism_flat2([(-.34, -.40), (-.14, -.40), (-.12, .02), (.12, .02), (.14, -.40), (.34, -.40), (.36, .30), (.2, .42), (-.2, .42), (-.36, .30)], .0, .10, 'enam')
    box((0, .26, .34), (.17, .16, .52), C['brassy']); tube(curve([(0, .26, .56), (0, .36, .80), (0, .32, 1.06), (0, .10, 1.18)], 6), .062, C['brassy'], 12); box((0, -.08, .47), (.46, .44, .045), C['enam']); box((0, -.10, .497), (.13, .32, .012), C['glass']); [box((s * .13, -.06, .505), (.035, .26, .014), C['brassy']) for s in (-1, 1)]
    with at(T(0, -.08, .56), R(-13, 'X')):  # the tube leans toward whoever looks in
        lathe([(.022, 0), (.032, .07), (.052, .08), (.055, .20), (.075, .21), (.078, .30), (.094, .31), (.094, .98), (.110, .99), (.110, 1.03), (.080, 1.04), (.080, 1.16), (.100, 1.17), (.100, 1.22), (.06, 1.22)], C['brassy'], 26); lathe([(.096, .50), (.098, .51), (.098, .86), (.096, .87)], C['enam'], 26); lathe([(.004, 1.215), (.06, 1.215), (.06, 1.222), (.004, 1.224)], C['black'], 18)
    for s in (-1, 1):
        with at(T(s * .10, .33, .82), R(90 * s, 'Y')): lathe([(.03, 0), (.03, .05), (.105, .055), (.105, .10), (.02, .105)], C['brassy'], 20)
    with at(T(0, -.12, .24), R(38, 'X')): lathe([(.01, 0), (.13, 0), (.14, .02), (.12, .035), (.01, .03)], C['steel'], 22)
    for s in (-1, 1): tube([(s * .145, -.12, .24), (s * .15, .05, .20), (s * .07, .20, .18)], .014, C['brassy'], 6)
def prism_flat2(P, z, h, k): n = len(P); st.B.add([(x, y, q) for q in (z, z + h) for x, y in P], [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)], C[k], None, False)
def potato():  # a potato that looks like somebody
    keep = st.seg; st.seg = lambda n: n
    with at(T(0, 0, .56), R(5, 'Y')):
        ball((0, 0, 0), (.44, .35, .56), C['spud'], 40, .10, 1.9, 3); ball((.02, -.30, -.02), (.085, .13, .12), C['spud'], 20, .06, 4, 1); ball((.02, -.375, -.075), (.095, .075, .07), C['spud3'], 18, .06, 5, 2)
        for s in (-1, 1):
            ball((s * .16 + .01, -.285, .17), (.13, .075, .045), C['spud'], 18, .1, 5, 4 + s); ball((s * .155 + .01, -.295, .085), (.082, .045, .05), C['spud3'], 18); tube(curve([(s * .09 + .01, -.332, .085), (s * .155 + .01, -.345, .07), (s * .225 + .01, -.318, .088)], 4), .0095, C['spud2'], 6)
            ball((s * .23, -.235, -.12), (.12, .09, .10), C['spud'], 18, .06, 4, 6); ball((s * .425, .01, .03), (.055, .075, .12), C['spud'], 16, .08, 5, 8)
        tube(curve([(-.13, -.300, -.215), (-.05, -.340, -.235), (.05, -.342, -.228), (.15, -.290, -.195)], 4), .012, C['spud2'], 6); ball((.01, -.300, -.275), (.10, .06, .035), C['spud3'], 16); ball((0, -.215, -.40), (.15, .10, .09), C['spud'], 18, .05, 4, 3)
        for x, y, z in ((.28, -.22, .33), (-.33, -.14, .30), (-.10, -.30, .36), (.30, -.18, -.33), (-.31, -.17, -.28)): ball((x, y, z), (.022, .018, .015), C['spud2'], 10)
        for x, l in ((-.05, .13), (.04, .18), (.11, .10)): tube(curve([(x, 0, .50), (x * 1.3, -.02, .54 + l * .6), (x * 2.2, -.03, .54 + l)], 4), [.02 - .0015 * i for i in range(9)], C['stem' if 'stem' in C else 'leaf2'], 7)
    st.seg = keep

# ------------------------------------------------------------------ finds of one season, one time of day or one kind of weather
C.update({k: hexc(v) for k, v in dict(tulip='e2436a', tulip2='f7a24a', robin='6fc4cf', robin2='f4f6ee', twig='8a6844', berry='dc2b32', bseed='f4cf6a', ffly='2c2a30', fflye='c9a24a', fthor='d8603a', fglow='d6f25a', pump='e67f22', pump2='c9641a', pstem='6d7a3a', salm='c2ccd2', salm2='d9604e', salm3='4f6e74', holly='1f7a3e', holly2='49a55c', hberry='d01f2a',
    mitt='c43a3e', mitt2='f3ece0', luna='a9dfa6', luna2='cdeebb', lunae='9a4f6e', dmoth='6a5a5c', dmoth2='a08c84', dmothe='e2d2b8', eelt='4d5a34', eelb='c9c08a', bottle='6fae8e', cork='b98a58', scroll='f0e2bf', amber='e08a1c', amber2='f6b84a', snaily='b98f6c', shs='c98a4a', shs2='7a4a2a', metal='4a4648', metal2='6c5a50').items()})
kind('tulip tulip2 berry hberry holly holly2', 'soft', .5, 'box', .45); kind('robin robin2', 'soft', .6, 'box', .3); kind('twig cork', 'bark', .35, 'uv', 0); kind('ffly fthor', 'soft', .4, 'box', .7); kind('fflye fglow bseed', 'soft', .4, 'box', .5); kind('pump pump2', 'soft', .7, 'box', .35); kind('pstem', 'bark', .4, 'uv', 0); kind('salm salm2 salm3', 'scales', .7, 'uv', .6); kind('mitt mitt2', 'cloth', .55, 'box', 0)
kind('luna luna2 dmoth dmoth2', 'wing', .7, 'uv', .1); kind('lunae dmothe scroll', 'soft', .5, 'box', .1); kind('eelt eelb snaily', 'soft', .5, 'box', .75); kind('bottle amber amber2', 'soft', .6, 'box', .95); kind('shs shs2', 'shell', .6, 'uv', .5); kind('metal metal2', 'rock', .7, 'box', .4)
W.KEYS = list(C)
def tulip():
    tube(curve([(0, .02, 0), (.03, .02, .35), (0, 0, .82)]), .034, C['leaf2'], 10); leafy([(.02, .02, .04), (.20, -.03, .40), (.34, -.08, .86)], .10, C['leaf2']); leafy([(-.02, .02, .02), (-.22, -.04, .30), (-.42, -.10, .60)], .11, C['leaf'])
    with at(T(0, 0, .80)):
        ball((0, 0, .06), (.12, .12, .08), C['leaf2'], 16)
        for r, z, k, c in ((.085, .23, 0, 'tulip2'), (.115, .21, 60, 'tulip')):
            for i in range(3):
                with at(R(k + 120 * i), T(r, 0, z), R(7, 'Y')): ball((0, 0, 0), (.055, .135, .215), C[c], 20, colf=lambda v, c=c: C['tulip2'] if v[2] < -.62 else C[c]); ball((.005, 0, .19), (.03, .045, .07), C[c], 12)
def eggshell():
    def half(cut, sd, inner=True):
        def f(k):
            def g(u, v): j = abs(((u * 9 + sd) % 1) - .5) * 2; t = math.pi - v * (math.pi - cut - .30 * j * (.6 + .4 * math.sin(u * 23 + sd))); return (.36 * k * math.sin(t) * math.cos(u * 2 * pi), .36 * k * math.sin(t) * math.sin(u * 2 * pi), .47 * k * math.cos(t) + .46)
            return g
        grid(f(1), 46, 14, C['robin'], True); grid(f(.94), 46, 14, C['robin2'], True)
        for i in range(16): a = i * 2.39996; t = pi - .5 - (i % 6) * .16; ball((.362 * math.sin(t) * math.cos(a), .362 * math.sin(t) * math.sin(a), .47 * math.cos(t) + .46), (.018, .018, .014), C['twig'], 6)
    with at(T(-.20, .06, .02), R(-12, 'Y')): half(1.42, 1)
    with at(T(.46, -.18, .02), R(20), R(58, 'Y'), T(0, 0, -.12)): half(1.72, 4)
    for a, b in (((-.72, -.30, .03), (.10, -.46, .05)), ((-.50, .44, .03), (.62, .34, .04)), ((.02, -.36, .04), (.78, -.52, .03))): tube(curve([a, tuple((np.array(a) + np.array(b)) / 2 + np.array((0, .05, .02))), b], 4), .022, C['twig'], 7)
def strawberry():
    P = [(.01, .0), (.10, .03), (.22, .15), (.35, .36), (.42, .56), (.38, .72), (.24, .81), (.05, .83), (.01, .83)]; lathe(P, C['berry'], 30); pr = np.array(P)
    for i in range(46): z = .08 + .66 * ((i + .5) / 46) ** .85; r = float(np.interp(z, pr[:7, 1], pr[:7, 0])); a = i * 2.39996; ball((r * math.cos(a), r * math.sin(a), z), (.019, .019, .028), C['bseed'], 7)
    for i in range(7): a = 2 * pi * i / 7; d = (math.cos(a), math.sin(a)); leafy([(d[0] * .02, d[1] * .02, .84), (d[0] * .22, d[1] * .22, .90), (d[0] * .43, d[1] * .43, .76)], .085, C['leaf2'])
    tube(curve([(0, 0, .82), (.01, 0, .96), (.10, 0, 1.10)]), .028, C['leaf2'], 8)
def firefly():
    legs(((-.16, -34), (.06, 4), (.26, 36)), .20, .26, 'ffly', z=.10)
    for s in (-1, 1): ball((s * .10, .12, .17), (.125, .44, .11), C['ffly'], 26, colf=lambda v, s=s: C['fflye'] if v[0] * s > .62 or v[0] * s < -.72 else C['ffly'])
    ball((0, .40, .12), (.175, .26, .105), C['fglow'], 24); ball((0, .56, .12), (.12, .13, .08), C['fglow'], 18); ball((0, -.36, .17), (.20, .13, .10), C['fthor'], 22); ball((0, -.36, .25), (.075, .09, .035), C['ffly'], 14); ball((0, -.50, .15), (.12, .09, .085), C['ffly'], 18)
    for s in (-1, 1): ball((s * .085, -.53, .17), .045, C['black'], 12); tube(curve([(s * .04, -.56, .19), (s * .14, -.74, .28), (s * .28, -.88, .26)]), .014, C['ffly'], 6)
def pumpkin():
    for i in range(10): a = 2 * pi * i / 10; ball((.25 * math.cos(a), .25 * math.sin(a), .38), (.27, .27, .38), C['pump'], 22, colf=lambda v: C['pump2'] if v[2] < -.72 else C['pump'])
    ball((0, 0, .36), (.40, .40, .30), C['pump2'], 20); tube(curve([(0, 0, .66), (.02, 0, .84), (.12, -.03, .96)]), [.085 - .0024 * i for i in range(17)], C['pstem'], 9)
    leafy([(.03, 0, .78), (.24, -.14, .86), (.44, -.24, .76)], .13, C['leaf']); tube(curve([(-.02, -.02, .76), (-.16, -.10, .84), (-.26, -.18, .76), (-.20, -.22, .68), (-.28, -.27, .64)]), .013, C['leaf2'], 6)
def salmon():
    body(1.22, .27, .66, lambda v: C['salm3'] if v[2] > .10 else C['salm2'] if v[2] > -.10 and v[0] > -.50 else C['salm'], .64)
    prism([(.70, .02), (1.08, -.36), (.96, 0), (1.10, .36)], .035, C['salm3']); prism([(-.18, .20), (-.08, .44), (.10, .42), (.24, .20)], .03, C['salm3']); prism([(.44, .10), (.50, .24), (.58, .22), (.56, .06)], .028, C['salm3']); prism([(.22, -.18), (.32, -.40), (.48, -.32), (.44, -.12)], .03, C['salm2']); sidefin(-.34, -.10, 'salm3', .85, .15); eyes(-.68, .05, .11, .055)
    tube(curve([(-.84, 0, -.05), (-.94, 0, -.06), (-.98, 0, -.01), (-.94, 0, .03)], 4), .024, C['salm3'], 8)
def holly():
    def leaf(l, w):
        def f(u, v):
            t = v * .98 + .01; sp = abs(math.sin(t * pi * 4)) ** 1.6; k = w * (math.sin(pi * t ** .9) ** .6 * .72 + .34 * sp * math.sin(pi * t) ** .4); x = (u * 2 - 1); return (x * k, -l * t, .05 * math.sin(pi * t) + .10 * abs(x) ** 1.5 * (.35 + sp) * math.sin(pi * t) + .012 * math.cos(x * pi))
        grid(f, 9, 40, C['holly'], thick=(0, 0, -.014)); tube([(0, -.02, .02), (0, -l * .5, .066), (0, -l * .96, .02)], [.018, .013, .005], C['holly2'], 6)
    with at(T(0, .10, .30), R(38, 'X')):
        for a, l in ((0, .74), (68, .70), (-68, .70), (142, .58), (-142, .58)):
            with at(R(a), R(9, 'X')): leaf(l, .20)
        for x, y, z in ((-.10, -.02, .10), (.10, -.03, .10), (0, .12, .10), (.01, -.05, .23)): ball((x, y, z), .098, C['hberry'], 18); ball((x, y - .03, z + .088), .017, C['black'], 7)
        tube([(0, .02, .0), (0, .10, -.30)], .03, C['bark'], 8)
def mitten():
    with at(T(-.06, 0, .10)):
        lathe([(.20, .0), (.25, .02), (.265, .12), (.26, .24), (.23, .27), (.20, .27)], C['mitt2'], 30)
        for i in range(15): a = 2 * pi * i / 15; tube([(.258 * math.cos(a), .258 * math.sin(a), .03), (.268 * math.cos(a), .268 * math.sin(a), .13), (.252 * math.cos(a), .252 * math.sin(a), .245)], .021, C['mitt2'], 6)
        lathe([(.21, .25), (.27, .36), (.325, .55), (.325, .78), (.27, .97), (.16, 1.08), (.01, 1.11)], C['mitt'], 32, colf=lambda v: C['mitt2'] if .58 < v[2] < .66 or .74 < v[2] < .80 else C['mitt'])
        with at(T(.24, 0, .46), R(42, 'Y')): lathe([(.13, -.08), (.135, .10), (.125, .24), (.08, .34), (.01, .37)], C['mitt'], 20)
        tube(curve([(-.26, 0, .12), (-.44, -.06, .05), (-.52, -.22, -.06), (-.30, -.42, -.075), (.05, -.38, -.075)], 6), .022, C['mitt2'], 7)
@turned
def lunamoth():
    wings([(.03, .10), (.24, .40), (.52, .60), (.90, .72), (.80, .44), (.58, .14), (.05, -.02)], [(.05, .02), (.46, .06), (.52, -.16), (.40, -.42), (.46, -.74), (.56, -1.02), (.40, -1.06), (.28, -.74), (.18, -.40), (.05, -.12)], 'luna', 'luna2', [(.52, .36, .05, 'lunae'), (.52, .36, .026, 'bseed'), (.32, -.16, .05, 'lunae'), (.32, -.16, .026, 'bseed')], 'lunae', body='white')
    ball((0, .16, .04), (.085, .15, .075), C['white'], 18); ball((0, .32, .04), (.06, .06, .055), C['white'], 14)
    for s in (-1, 1):
        for i in range(6): t = .25 + i * .13; x = s * (.03 + .19 * t); y = .32 + .26 * t; tube([(x, y, .05 + .08 * t), (x + s * .07, y - .03, .05 + .08 * t)], .008, C['bseed'], 4)
@turned
def wintermoth():
    wings([(.03, .10), (.22, .36), (.50, .50), (.74, .48), (.72, .22), (.54, .02), (.05, -.04)], [(.05, .0), (.44, .0), (.54, -.18), (.44, -.36), (.24, -.40), (.05, -.14)], 'dmoth', 'dmoth2', [(.38, .22, .05, 'dmothe'), (.60, .34, .032, 'dmothe'), (.60, .24, .028, 'dmothe'), (.32, -.16, .034, 'dmothe')], 'dmothe', body='seed')
    ball((0, .14, .045), (.10, .17, .085), C['seed'], 20); ball((0, -.12, .04), (.075, .20, .065), C['dmoth2'], 16); ball((0, .32, .045), (.065, .06, .06), C['seed'], 14)
def eel():
    P = curve([(-.78, 0, .02), (-.52, .02, .05), (-.24, .10, -.04), (.06, .02, -.10), (.34, -.10, .0), (.60, .0, .08), (.90, .08, .02)], 8); m = len(P); h = lambda i: .100 * min(1, .62 + i / 9) * (1 - .82 * max(0, i / (m - 1) - .35) / .65)
    keep = st.seg; st.seg = lambda n: n; tube(P, [(h(i), h(i) * 1.12) for i in range(m)], C['eelt'], 20, colf=lambda v: C['eelb'] if v[2] < np.interp(v[0], [p[0] for p in P], [p[2] for p in P]) - .035 else C['eelt']); st.seg = keep
    for sg, a, b, k in ((1, 14, m, .075), (-1, 22, m, .055)):
        Q = [P[i] + np.array((0, 0, sg * h(i) * .9)) for i in range(a, m)]; V = [tuple(q) for q in Q] + [tuple(q + np.array((.02, 0, sg * k * min(1, i / 4) * (1 - .3 * i / len(Q))))) for i, q in enumerate(Q)]; n = len(Q); st.B.add(V, [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], C['eelt'])
    ball((-.80, 0, .015), (.075, .062, .062), C['eelt'], 18); eyes(-.79, .045, .056, .024); sidefin(-.52, .03, 'eelt', .42, .085); tube(curve([(-.872, 0, -.005), (-.81, .062, -.008), (-.73, .082, .0)], 4), .007, C['black'], 5); tube(curve([(-.872, 0, -.005), (-.81, -.062, -.008), (-.73, -.082, .0)], 4), .007, C['black'], 5)
def bottle():
    with at(T(-.10, .10, .22), R(-6), R(82, 'Y')): lathe([(.01, -.62), (.17, -.62), (.215, -.58), (.22, -.50), (.22, .10), (.19, .22), (.09, .34), (.075, .40), (.075, .58), (.095, .60), (.095, .66), (.07, .67)], C['bottle'], 32); lathe([(.066, .60), (.070, .76), (.055, .78), (.01, .78)], C['cork'], 16); lathe([(.223, -.40), (.226, -.39), (.226, -.10), (.223, -.09)], C['scroll'], 32)
    with at(T(.06, -.36, .10), R(14), R(90, 'Y')): lathe([(.01, -.44), (.085, -.44), (.095, -.43), (.095, .43), (.085, .44), (.01, .44)], C['scroll'], 22); lathe([(.030, .445), (.058, .446), (.058, .449), (.030, .450)], C['twig'], 18); lathe([(.030, -.445), (.058, -.446), (.058, -.449), (.030, -.450)], C['twig'], 18); lathe([(.097, -.035), (.108, -.03), (.108, .03), (.097, .035)], C['redb'], 22)
    with at(T(.06, -.475, .13)): ball((0, 0, 0), (.032, .022, .032), C['redb'], 10); [ball((s * .06, .0, .015), (.05, .016, .032), C['redb'], 12) for s in (-1, 1)]
def amber():
    ball((0, 0, .40), (.52, .38, .42), C['amber'], 34, .16, 1.9, 5, colf=lambda v: C['amber2'] if v[2] > .25 or v[1] < -.70 else C['amber'])
    with at(T(-.02, -.345, .44), R(90, 'X'), R(24)):  # a gnat that sat down in the wrong place
        ball((0, .09, .02), (.042, .085, .03), C['black'], 14); ball((0, -.03, .025), (.05, .05, .035), C['black'], 14); ball((0, -.105, .02), (.035, .032, .028), C['black'], 12)
        for s in (-1, 1):
            for y, a in ((-.05, -40), (-.01, 6), (.04, 46)): a = math.radians(a); tube([(s * .03, y, .03), (s * (.03 + .10 * math.cos(a)), y + .10 * math.sin(a), .045), (s * (.03 + .17 * math.cos(a)), y + .19 * math.sin(a), .02)], .0085, C['black'], 5)
            st.B.add([(s * .02, -.02, .058), (s * .10, .08, .056), (s * .10, .20, .052), (s * .04, .17, .054)], [(0, 1, 2, 3)], C['dwing'], None, False)
def snail():
    P = curve([(-.62, 0, .17), (-.46, 0, .10), (-.20, 0, .09), (.20, 0, .08), (.50, 0, .06), (.76, 0, .025)], 6); m = len(P); tube(P, [((.10 + .075 * math.sin(pi * min(1, i / (m - 1) * 1.05))) * (1 - .8 * max(0, i / (m - 1) - .7) / .3), .10 * (1 - .75 * max(0, i / (m - 1) - .6) / .4)) for i in range(m)], C['snaily'], 18)
    ball((-.63, 0, .20), (.12, .105, .115), C['snaily'], 20)
    for s in (-1, 1): tube(curve([(-.64, s * .045, .28), (-.70, s * .085, .42), (-.75, s * .11, .54)]), .020, C['snaily'], 8); ball((-.755, s * .112, .56), .034, C['black'], 12); tube([(-.72, s * .04, .15), (-.82, s * .07, .10)], [.018, .012], C['snaily'], 7)
    n = 120; Q = []; Rr = []
    for i in range(n + 1): t = i / n; a = -.5 * pi - t * 2.75 * 2 * pi + 2.75 * 2 * pi; g = math.exp(2.0 * (t - 1)); Q.append((.265 * g * math.cos(a), .10 * (1 - g), .265 * g * math.sin(a))); Rr.append((.205 * g + .006, .185 * g + .006))
    with at(T(.12, 0, .52)):
        k = st.seg(22); tube(Q, Rr, np.array([C['shs2'] if j in (3, 4) or i % 13 == 0 else C['shs'] for i in range(n) for j in range(k)] + [C['shs2']] * 2), 22, up=(0, 1, 0))
        with at(S(1, -1, 1)): tube(Q[:86], Rr[:86], C['shs'], 22, up=(0, 1, 0))
def meteorite():
    ball((0, .04, .42), (.58, .42, .44), C['metal'], 34, .20, 2.6, 13, colf=lambda v: C['metal2'] if math.sin(v[0] * 9 + v[2] * 7) > .82 else C['metal'])
    with at(T(-.02, -.40, .42), R(-6, 'X'), R(90, 'X')):  # one side is cut and polished, which shows the pattern no metal from Earth has
        lathe([(.01, -.10), (.355, -.10), (.36, .0), (.35, .012), (.01, .014)], C['steel'], 34)
        for a in (12, 72, 132):
            for j in range(-4, 5):
                o = j * .072 + (a % 5) * .008; l = math.sqrt(max(0, .335 ** 2 - o * o)); d = (math.cos(math.radians(a)), math.sin(math.radians(a))); q = (-d[1] * o, d[0] * o)
                if l > .05: tube([(q[0] - d[0] * l, q[1] - d[1] * l, .013), (q[0] + d[0] * l, q[1] + d[1] * l, .013)], .0085 if j % 2 else .013, C['steel2'] if j % 2 else C['iron'], 5)

def lump():  # something in a coat of clay. The lab can tell what
    ball((0, 0, .38), (.56, .46, .40), C['dirt2'], 22, .26, 2.4, 31, smooth=False); ball((-.30, -.16, .24), (.26, .24, .20), C['rust'], 16, .26, 3, 4, smooth=False); ball((.32, -.10, .26), (.24, .24, .22), C['dark'], 16, .26, 3, 9, smooth=False)
    for x, y, z, r in ((.06, -.40, .46, .085), (-.12, -.40, .34, .05), (.17, -.36, .60, .05)): ball((x, y, z), (r, r * .7, r), C['quartz'], 10, .2, 4, 3, smooth=False)
    ball((.02, -.02, .72), (.20, .18, .08), C['clay'], 14, .2, 3, 12, smooth=False)
def cut(a, b, n, sq=1.):  # a cut stone in a small brass stand
    def f():
        with at(S(1, sq, 1)): lathe([(.30, 0), (.34, 0), (.34, .06), (.26, .10), (.22, .10)], C['coin'], 28)
        for k in range(4): t = k * pi / 2 + pi / 4; tube(curve([(.28 * math.cos(t), .28 * sq * math.sin(t), .08), (.30 * math.cos(t), .30 * sq * math.sin(t), .28), (.44 * math.cos(t), .44 * sq * math.sin(t), .56), (.47 * math.cos(t), .47 * sq * math.sin(t), .68)], 4), .028, C['coin'], 8)
        with at(T(0, 0, .10), R(-16, 'X'), S(1, sq, 1), R(180 / n)):
            P = [(.012, 0), (.30, .30), (.50, .50), (.50, .56), (.40, .70), (.26, .77)]; V = [(r * math.cos((k + (.5 if j % 2 else 0)) * 2 * pi / n), r * math.sin((k + (.5 if j % 2 else 0)) * 2 * pi / n), z) for j, (r, z) in enumerate(P) for k in range(n)]; F = []; col = []
            for j in range(len(P) - 1):
                for k in range(n):
                    k1 = (k + 1) % n; q0, q1 = j * n, j * n + n; tri = [(q0 + k, q0 + k1, q1 + k), (q0 + k1, q1 + k1, q1 + k)] if j % 2 == 0 else [(q0 + k, q0 + k1, q1 + k1), (q0 + k, q1 + k1, q1 + k)]
                    for m, t in enumerate(tri): F.append(t); g = ((k * 5 + j * 3 + m * 2) % 7) / 6; col.append(a * (1 - g) + b * g)
            F.append(tuple(range((len(P) - 1) * n, len(P) * n))); col.append(b); st.B.add(V, F, np.array(col), None, False)
    return f
def quant(k, l): return C[k] * .62 + C[l] * .38
def cutamethyst(): cut_('gem', 'gem2', 8)
def cutemerald(): cut_('emerald', 'emerald2', 6, .80)
def cutamber(): cut_('amber', 'amber2', 10)
def cut_(a, b, n, sq=1.):  # only library colors, so every facet keeps its texture
    global GEMS; f = cut(np.zeros(3), np.ones(3), n, sq); keep = st.B.add
    def add(V, F, col, *r):
        if isinstance(col, np.ndarray) and col.ndim == 2 and len(col) == len(F): col = np.array([C[b] if q[0] > .5 else C[a] for q in col])
        return keep(V, F, col, *r)
    st.B.add = add
    try: f()
    finally: del st.B.add
# pictures only, for the menus
def i_chisel():
    with at(R(40, 'Y')): tube([(0, 0, .05), (0, 0, .62)], [.085, .10], C['polew'], 14); lathe([(.105, .60), (.115, .64), (.09, .70), (.01, .71)], C['steel2'], 18); tube([(0, 0, .06), (0, 0, -.38)], [.05, .045], C['steel'], 10); prism([(-.05, -.36), (.05, -.36), (.12, -.66), (-.12, -.66)], .05, C['steel'])
def i_glue():
    lathe([(.01, 0), (.34, 0), (.44, .30), (.38, .60), (.41, .64), (.35, .62), (.01, .50)], C['redb'], 30); ball((0, 0, .56), (.34, .34, .06), C['quartz'], 20); tube([(.05, 0, .5), (.36, 0, 1.15)], .045, C['polew'], 10); box((0, -.42, .30), (.36, .03, .22), C['quartz'])
def i_polish():
    lathe([(.01, 0), (.52, 0), (.54, .04), (.54, .20), (.01, .20)], C['gold'], 34); lathe([(.50, .20), (.50, .26), (.01, .28)], C['cocow'], 30)
    with at(T(.16, -.05, .34), R(20)): ball((0, 0, 0), (.42, .26, .12), C['mack'], 22, .16, 4, 2); ball((.26, .12, .10), (.20, .16, .12), C['mack'], 16, .2, 4, 8)
def i_scope():
    with at(T(0, 0, .75), R(35, 'Y')): lathe([(.01, -.70), (.07, -.70), (.07, -.50), (.11, -.46), (.11, -.20), (.15, -.16), (.16, .48), (.20, .50), (.20, .72), (.17, .72), (.01, .66)], C['gold'], 28); lathe([(.162, -.10), (.18, -.08), (.18, .0), (.162, .02)], C['copper'], 28)
    for a in (0, 2.1, 4.2): tube([(0, 0, .62), (.38 * math.cos(a), .38 * math.sin(a), -.05)], .035, C['polew'], 8)
def i_flask():
    lathe([(.01, 0), (.48, 0), (.52, .06), (.16, .66), (.15, .98), (.21, 1.0), (.21, 1.05), (.13, 1.05)], C['glass'], 30); lathe([(.485, .05), (.525, .08), (.30, .44), (.01, .44)], C['emerald2'], 30); [ball((x, -.36, z), .04, C['cocow'], 10) for x, z in ((-.1, .2), (.12, .30), (.02, .12))]
def i_letter():
    with at(T(0, 0, .5), R(-12, 'Y')): box((0, 0, 0), (1.3, .08, .86), C['cocow']); tube([(-.62, -.06, .40), (0, -.06, -.06), (.62, -.06, .40)], .025, C['bone2'], 6); ball((0, -.07, -.05), (.14, .05, .14), C['redb'], 16)
EXTRA = [i_chisel, i_glue, i_polish, i_scope, i_flask, i_letter]

ITEMS = [riverstone, iron, copper, amethyst, gold, emerald, apple, pear, mushroom, pinecone, sunflower, coconut, scallop, starfish, conch, morpho, brimstone, stag, dragonfly, ladybug, scarab, perch, koi, clownfish, puffer, mackerel, ammonite, trilobite, tooth, pot, coin, mask, antler, watch, painting, microscope, potato,
         tulip, eggshell, strawberry, firefly, pumpkin, salmon, holly, mitten, lunamoth, wintermoth, eel, bottle, amber, snail, meteorite, lump, cutamethyst, cutemerald, cutamber]
NAMES = 'riverstone iron copper amethyst gold emerald apple pear mushroom pinecone sunflower coconut scallop starfish conch morpho brimstone stag dragonfly ladybug scarab perch koi clownfish puffer mackerel ammonite trilobite tooth pot coin mask antler watch painting microscope potato tulip eggshell strawberry firefly pumpkin salmon holly mitten lunamoth wintermoth eel bottle amber snail meteorite lump cutamethyst cutemerald cutamber'.split()
FLAT = dict(morpho=(180, 58), brimstone=(180, 58), dragonfly=(180, 52), starfish=(0, 64), stag=(28, 14), ladybug=(28, 10), scarab=(28, 10), trilobite=(0, 58), firefly=(150, 16), lunamoth=(180, 58), wintermoth=(180, 58), eggshell=(0, 18))  # how things that lie flat are shown: turn, tilt

# ------------------------------------------------------------------ tools: the pole runs along -y through the fist at the origin
def pole(a, b, r=.021, c='polew'): tube([(0, a, 0), (0, b, 0)], r, C[c], 10)
def net(big=False, end=.42, hang=False):  # end: where the handle stops, shorter in the icons. hang: the bag droops toward the handle, for carrying it upright
    r = .33 if big else .25; e = -1.02; hoop = 'steel' if big else 'wood2'; mesh_ = 'netb' if big else 'net'
    pole(end, e); tube([(0, end - .12, 0), (0, end, 0)], .028, C['grip'], 10); tube([(0, -.93, 0), (0, -1.05, 0)], .03, C['gold' if big else 'grip'], 10); cen = Vector((0, e - r - .02, 0))
    ring = [cen + Vector((math.sin(a) * r, math.cos(a) * r, 0)) for a in np.linspace(0, 2 * pi, 33)]; tube(ring, .017, C[hoop], 8); n = 24; V = []
    for j in range(8): t = j / 7; rr = r * (1 - t ** 2.2) * .97 + .008; V += [tuple(cen + Vector((math.sin(2 * pi * k / n) * rr, math.cos(2 * pi * k / n) * rr + (.10 * t + .46 * t * t if hang else .10 * t * t), -(.40 * t - .12 * t * t if hang else .52 * t)))) for k in range(n)]
    for k in range(0, n, 2): tube([V[j * n + (k + j) % n] for j in range(8)], .007, C[mesh_], 5); tube([V[j * n + (k - j) % n] for j in range(8)], .007, C[mesh_], 5)
def net2(): net(True)
def rod(c='polew', reel='steel2', g='grip'):
    P = [(0, .34, 0), (0, -.3, 0), (0, -.9, 0), (0, -1.5, .0), (0, -2.0, -.03)]; tube(P, [.024, .022, .016, .011, .006], C[c], 8); tube([(0, .36, 0), (0, .08, 0)], .032, C[g], 10); tube([(0, -.06, 0), (0, -.22, 0)], .031, C[g], 10)
    with at(T(0, .0, -.075), R(90, 'Y')): lathe([(.01, -.045), (.055, -.045), (.055, -.03), (.035, -.03), (.035, .03), (.055, .03), (.055, .045), (.01, .045)], C[reel], 18)
    tube([(0, 0, -.02), (0, 0, -.06)], .012, C[reel], 6); tube([(.045, 0, -.075), (.085, 0, -.075), (.085, -.05, -.075)], .009, C[reel], 6); ball((.095, -.055, -.075), .018, C['redb'], 8)
    for y in (-.5, -.95, -1.4, -1.75): tube([(0, y, -.012), (0, y, -.04), (0, y - .015, -.045)], .006, C['steel'], 5)
def rod2(): rod('drag', 'gold', 'redb')
def shovel(b='steel2', g='polew'):
    pole(.44, -.72, .022, g); tube([(-.09, .46, 0), (.09, .46, 0)], .022, C[g], 8); tube([(0, .44, 0), (0, .40, 0)], .028, C[b], 8); tube([(0, -.62, 0), (0, -.80, .0)], .031, C[b], 10)
    def f(u, v): w = .15 * (1 - max(0, (v - .55) / .45) ** 2 * .98) * (1 if v > .06 else .8); x = (u * 2 - 1) * w; return (x, -.76 - .36 * v, .035 * (x / .15) ** 2 + .02 * math.sin(v * pi) - .012)
    grid(f, 11, 10, C[b], thick=(0, 0, -.014))
def shovel2(): shovel('coin', 'grip')
def pick(b='steel2', g='polew', k=1.):
    pole(.34, -.70, .025, g); tube([(0, -.60, 0), (0, -.73, 0)], .045, C[b], 10)
    with at(T(0, -.665, 0)): P = curve([(0, .10, .40 * k), (0, .02, .22 * k), (0, 0, 0), (0, .02, -.22 * k), (0, .10, -.40 * k)], 5); m = len(P); tube(P, [(.036 * (1 - abs(2 * i / (m - 1) - 1) ** 2.2) + .007, .038 * (1 - abs(2 * i / (m - 1) - 1) ** 2.2 * .8) + .004) for i in range(m)], C[b], 10)
def pick2(): pick('steel', 'redb', 1.15)
def bobber(): ball((0, 0, 0), (.07, .07, .07), C['redb'], 18, colf=lambda v: C['redb'] if v[2] > 0 else C['white']); tube([(0, 0, .06), (0, 0, .15)], .01, C['white'], 6)
C.update({k: hexc(v) for k, v in dict(khaki='b99f66', tweed='6e5a44', linen='ece3cf', wine='7a2f48', plum='5a4a7c', rusty='93502c', silver='c9ccd0', camb='2f3338', skips='5f7890').items()}); kind('skips', 'soft', .5, 'box', .5)
kind('khaki tweed linen wine plum', 'cloth', 1.4, 'box', 0); kind('camb', 'leather', .5, 'box', .3); kind('silver', 'soft', .5, 'box', .5); W.KEYS = list(C)
def camera_(big=False):  # .30 wide around the origin, the lens looks to -y
    top = 'gold' if big else 'steel'; box((0, 0, -.02), (.30, .10, .15), C['camb']); box((0, 0, .072), (.302, .102, .036), C[top]); box((0, 0, .105), (.10, .09, .04), C[top]); box((0, -.047, .107), (.06, .004, .022), C['glass'])
    with at(T(-.10, 0, .088)): lathe([(.026, 0), (.026, .020), (.004, .022)], C['redb'], 16)
    with at(T(.10, 0, .088)): lathe([(.034, 0), (.034, .016), (.004, .018)], C['camb'], 18)
    l = .13 if big else .065
    with at(T(0, -.045, -.018), R(90, 'X')): lathe([(.004, 0), (.074, 0), (.074, .022), (.066, .026), (.066, l), (.058, l + .006), (.050, l), (.047, l - .014), (.004, l - .014)], C['camb'], 28); lathe([(.0675, l - .022), (.0700, l - .020), (.0700, l - .008), (.0675, l - .006)], C[top], 28); lathe([(.046, l - .012), (.030, l - .004), (.004, l)], C['glass'], 24)
def cam(big=False):  # hangs from the fist by its strap, the lens away from the leg
    with at(T(0, 0, -.20), R(-90)): camera_(big)
    tube(curve([(0, .150, -.135), (0, .115, -.050), (0, .048, .0), (0, -.048, .0), (0, -.115, -.050), (0, -.150, -.135)], 4), .011, C['grip'], 8)
def cam2(): cam(True)
def brush():
    with at(R(38, 'Y')): tube([(0, 0, -.7), (0, 0, -.45), (0, 0, .05)], [.035, .06, .045], C['redb'], 14); lathe([(.05, .03), (.075, .06), (.085, .22), (.08, .24)], C['steel'], 20); lathe([(.078, .22), (.11, .40), (.085, .56), (.02, .66)], C['bone2'], 20)
def star(): prism([(math.sin(a) * r, math.cos(a) * r) for a, r in ((i * pi / 5, .5 if i % 2 == 0 else .225) for i in range(10))], .16, C['gold'])
TOOLS = dict(net=net, net2=net2, rod=rod, rod2=rod2, shovel=shovel, shovel2=shovel2, pick=pick, pick2=pick2, cam=cam, cam2=cam2)
