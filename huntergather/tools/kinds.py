# The families of step 3: one model each, that hundreds of finds share. Every model has three areas, A, B and C, painted in pure red, green
# and blue here; the game puts the colors and the pattern of the find in (data\kinds\*.txt, shaders\world.frag). Anything else keeps its color.
# Same rules as items.py: they face -y, are 1 to 1.6 wide, and export.py stands them on z = 0. FORMAT.txt says what A, B and C are for.
import math, random
import numpy as np
import styles as st, wii as W, items as I, items2 as J
from styles import C, hexc, T, R, S, curve
from items import ball, box, tube, lathe, prism, at, grid, crystal, leafy, legs, body, eyes, sidefin, lathe_ring2
from mathutils import Vector
pi = math.pi; sin, cos = math.sin, math.cos
TEX = dict(soft=('soft', .5, 'box', .30), shiny=('soft', .5, 'box', .85), scale=('scales', .8, 'uv', .5), wing=('wing', .6, 'uv', .15), wood=('wood', .7, 'uv', .3), cloth=('cloth', .4, 'box', 0), stone=('stone', 1., 'box', .15), rock=('rock', .8, 'box', .05), gem=('gem', .5, 'box', .9), matte=('soft', .6, 'box', .05), bark=('bark', .6, 'uv', .1), leather=('leather', .4, 'box', .2), shell=('shell', .7, 'uv', .45), clay=('clay', .6, 'box', .1), leaf=('leaf', 1., 'box', 0), glass=('soft', .7, 'box', .95))
MASK = {}; FAMS = {}
def mask(l, kind):
    """the color of area l with this texture. Every pair is a color of its own, so export.py finds the texture again"""
    k = (l, kind)
    if k not in MASK: n = 'k' + l + str(sum(q[0] == l for q in MASK)); v = np.zeros(3); v['ABC'.index(l)] = 1 - .002 * sum(q[0] == l for q in MASK); C[n] = v; W.KIND[n] = kind; MASK[k] = n
    return MASK[k]
class Area:
    def __init__(s, l): s.l = l; [mask(l, t) for t in TEX.values()]
    def __getattr__(s, t): return C[mask(s.l, TEX[t])]
A, B, D = Area('A'), Area('B'), Area('C')  # C is the library of colors, so the third area is called D here
def fam(f): FAMS[f.__name__.rstrip('_')] = f; return f
def re(name, fn, how, pre=None):
    """an existing model with some of its colors turned into areas: "scarab:A scarab2:B" """
    m = [q.split(':') for q in how.split()]; keys = [(k, mask(l, W.KIND.get(k, ('soft', .5, 'box', .2)))) for k, l in m]
    def g():
        old = {k: C[k] for k, _ in keys}; C.update({k: C[n] for k, n in keys})
        try:
            if pre:
                with at(*pre): fn()
            else: fn()
        finally: C.update(old)
    FAMS[name] = g
class fine:
    """enough corners for a pattern to have smooth edges"""
    def __enter__(s): s.k = st.seg; st.seg = lambda n: n
    def __exit__(s, *a): st.seg = s.k
def rnd(sd): return random.Random(sd)
def ringy(c, r, w, col, n=24, k=8): tube([(c[0] + r * cos(a), c[1], c[2] + r * sin(a)) for a in np.linspace(0, 2 * pi, n + 1)], w, col, k)  # stands upright
def flat(c, r, w, col, n=24, k=8): tube([(c[0] + r * cos(a), c[1] + r * sin(a), c[2]) for a in np.linspace(0, 2 * pi, n + 1)], w, col, k)
def foot(col=None, w=.5, d=.34, h=.08): box((0, 0, h / 2), (w, d, h), C['walnut'] if col is None else col)
def turn(p, prof, col, n=26, tilt=None, colf=None):
    with at(T(*p), *([tilt] if tilt else [])): lathe(prof, col, n, colf=colf)

# ------------------------------------------------------------------ bugs
re('butterfly', I.morpho, 'wing:A wing2:A black:B white:C'); re('pointed', I.brimstone, 'brim:A brim2:A brimspot:B seed:C')
re('moth', I.wintermoth, 'dmoth:A dmoth2:A dmothe:B seed:C'); re('bigmoth', I.lunamoth, 'luna:A luna2:A lunae:B bseed:B white:C')
re('dragonfly', I.dragonfly, 'drag:A drag2:B dwing:C'); re('ladybug', I.ladybug, 'lady:A black:B white:C'); re('scarab', I.scarab, 'scarab:A scarab2:B black:C')
re('stag', st.beetle, 'beetle:A beetle2:B black:C'); re('hercules', J.hercules, 'herc2:A herc:B'); re('scorpion', J.scorpion, 'scorp:A scorp2:B black:C')
@fam
def swallowtail():
    with at(R(180)): I.wings([(.03, .08), (.28, .52), (.60, .78), (.92, .80), (.84, .46), (.56, .12), (.05, -.02)], [(.05, .02), (.46, .04), (.60, -.18), (.52, -.40), (.50, -.62), (.54, -.86), (.44, -.90), (.38, -.62), (.26, -.46), (.05, -.14)], 'kA3', 'kA3', [(.76, .62, .04, 'kC3'), (.72, .46, .035, 'kC3'), (.46, -.30, .05, 'kC3'), (.36, -.38, .035, 'kC3')], 'kB3', body='kB3')
def six(z=.2, r=.2, reach=.42, c=None, ys=((-.2, -34), (.04, 4), (.3, 36))): legs(ys, r, reach, c, z)
@fam
def longhorn():
    for s in (-1, 1): ball((s * .09, .24, .24), (.17, .56, .19), A.shiny, 24); tube(curve([(s * .08, -.52, .26), (s * .44, -.74, .46), (s * .66, -.30, .56), (s * .74, .40, .50), (s * .66, .86, .40)], 6), [.032 - .0008 * i for i in range(25)], D.shiny, 7)
    ball((0, -.24, .25), (.19, .17, .18), B.shiny, 22); ball((0, -.44, .24), (.13, .13, .13), B.shiny, 18); six(.2, .16, .52, 'kB1')
    for s in (-1, 1): ball((s * .10, -.49, .29), .042, C['black'], 10)
@fam
def grasshopper():
    ball((0, .10, .36), (.13, .56, .16), A.shiny, 24); ball((0, -.36, .42), (.15, .20, .19), A.shiny, 20); ball((0, -.56, .44), (.12, .11, .17), A.shiny, 18)
    for s in (-1, 1):
        ball((s * .09, .22, .46), (.035, .56, .11), D.wing, 18); ball((s * .10, -.60, .52), (.045, .05, .065), C['black'], 12); tube(curve([(s * .05, -.64, .58), (s * .12, -.90, .78), (s * .22, -1.08, .80)], 4), .012, B.shiny, 5)
        tube(curve([(s * .14, -.06, .36), (s * .26, .26, .66), (s * .30, .50, .90)], 5), [.075 - .005 * i for i in range(11)], B.shiny, 10); tube([(s * .30, .50, .90), (s * .32, .70, .46), (s * .33, .84, .03)], [.028, .022, .018], B.shiny, 8); tube([(s * .33, .84, .03), (s * .34, .66, .015)], .018, B.shiny, 6)
        for y in (-.44, -.20): tube([(s * .10, y, .34), (s * .30, y - .06, .34), (s * .38, y - .10, .02)], [.026, .022, .014], B.shiny, 7)
@fam
def mantis():
    P = curve([(0, .84, .42), (0, .42, .46), (0, .04, .52), (0, -.22, .80), (0, -.34, 1.10)], 6); tube(P, [.05, .09, .12, .14, .15, .155, .15, .14, .13, .11, .10, .09, .08, .072, .066, .062, .06, .06, .06, .06, .062, .066, .07, .06, .05], A.shiny, 14); ball((0, -.40, 1.18), (.15, .08, .09), A.shiny, 18); ball((0, .36, .55), (.12, .50, .06), A.wing, 18)
    for s in (-1, 1):
        ball((s * .13, -.42, 1.22), (.055, .06, .07), D.shiny, 14); tube(curve([(s * .04, -.44, 1.25), (s * .12, -.56, 1.44), (s * .24, -.66, 1.52)], 4), .009, B.shiny, 5)
        tube([(s * .06, -.26, .94), (s * .18, -.42, .74), (s * .16, -.74, .92)], [.03, .038, .045], B.shiny, 9); tube([(s * .16, -.74, .92), (s * .15, -.62, .72), (s * .14, -.52, .60)], [.036, .026, .008], B.shiny, 8)
        for y, dy in ((.02, -.24), (.22, .26)): tube([(s * .08, y, .50), (s * .36, y + dy * .6, .66), (s * .50, y + dy, .02)], [.022, .02, .012], B.shiny, 7)
@fam
def bee():
    ball((0, .28, .40), (.27, .42, .27), A.cloth, 30, .04, 9, 2, colf=lambda v: B.cloth if (v[1] * 2.6 + .3) % 1 < .42 else A.cloth); ball((0, -.20, .44), (.26, .25, .25), A.cloth, 26, .05, 9, 5); ball((0, -.50, .40), (.18, .14, .17), B.cloth, 20); six(.28, .18, .30, 'kB1', ((-.30, -30), (-.12, 4), (.08, 34)))
    for s in (-1, 1):
        ball((s * .12, -.56, .43), (.06, .06, .10), C['black'], 14); tube(curve([(s * .05, -.62, .50), (s * .10, -.76, .58), (s * .17, -.80, .50)], 4), .014, C['black'], 6)
        with at(T(s * .14, -.08, .64), R(-s * 26, 'Y')): leafy([(0, 0, 0), (s * .36, .16, .10), (s * .66, .42, .08)], .17, D.wing); leafy([(0, .08, -.02), (s * .24, .30, .02), (s * .40, .52, 0)], .11, D.wing)
@fam
def cicada():
    ball((0, .12, .24), (.24, .46, .19), A.shiny, 24); ball((0, -.28, .27), (.28, .20, .19), A.shiny, 24); ball((0, -.46, .24), (.26, .13, .14), B.shiny, 20); six(.16, .18, .30, 'kB1', ((-.34, -30), (-.14, 6)))
    for s in (-1, 1): ball((s * .25, -.47, .27), .075, B.shiny, 14); leafy([(s * .16, -.22, .40), (s * .40, .30, .30), (s * .36, .98, .14)], .22, D.wing, (s * .5, 0, 1)); tube(curve([(s * .16, -.22, .41), (s * .56, .24, .24), (s * .38, .98, .15)], 5), .016, B.shiny, 6)
@fam
def shieldbug():
    P = [(0, -.52), (.20, -.46), (.30, -.32), (.56, -.22), (.52, .10), (.36, .46), (0, .66), (-.36, .46), (-.52, .10), (-.56, -.22), (-.30, -.32), (-.20, -.46)]; Q = curve([(x, y, 0) for x, y in P] + [(P[0][0], P[0][1], 0)], 4)[:-1]; n = len(Q)
    for k, (z, s, h, col) in enumerate(((.10, 1.0, .06, B.shiny), (.16, .88, .10, A.shiny))): V = [(q[0] * s, q[1] * s, z) for q in Q] + [(q[0] * s * .96, q[1] * s * .96, z + h) for q in Q] + [(0, 0, z + h + .07)]; st.B.add(V, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n) for i in range(n)], col)
    prism_flat([(-.16, -.14), (.16, -.14), (0, .34)], .30, .03, B.shiny); ball((0, -.52, .16), (.12, .10, .06), A.shiny, 16); six(.12, .30, .36, 'kC1')
    for s in (-1, 1): tube(curve([(s * .06, -.58, .17), (s * .24, -.78, .22), (s * .34, -1.0, .16)], 4), .016, D.shiny, 6); ball((s * .11, -.52, .18), .03, C['black'], 8)
def prism_flat(P, z, h, col): n = len(P); st.B.add([(x, y, q) for q in (z, z + h) for x, y in P], [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)], col, None, False)
@fam
def stick():
    P = curve([(-.02, -.80, .36), (.02, -.30, .40), (0, .20, .40), (.02, .84, .30)], 8); tube(P, .045, A.bark, 10); [ball(tuple(P[i]), (.06, .035, .06), B.bark, 10) for i in range(3, 24, 4)]; ball((-.02, -.86, .36), (.055, .09, .055), A.bark, 12)
    for s in (-1, 1):
        tube(curve([(s * .02, -.92, .38), (s * .08, -1.12, .46), (s * .16, -1.30, .44)], 4), .010, D.matte, 5); ball((s * .045, -.90, .38), .018, C['black'], 8)
        for y, dy in ((-.56, -.34), (-.06, -.14), (.26, .36)): tube([(s * .03, y, .38), (s * .36, y + dy * .6, .56), (s * .60, y + dy, .02)], [.022, .018, .014], A.bark, 7); ball((s * .36, y + dy * .6, .56), .026, B.bark, 8); ball((s * .60, y + dy, .02), (.04, .05, .02), D.matte, 8)
@fam
def spider():
    ball((0, .34, .32), (.34, .40, .30), A.cloth, 28); ball((0, -.18, .26), (.22, .24, .17), B.cloth, 22); [ball((x, y, .60 - abs(y - .3) * .4), (.07, .05, .03), D.matte, 12) for x, y in ((0, .16), (0, .34), (0, .50))]
    for s in (-1, 1):
        for k, a in enumerate((-58, -20, 18, 54)): a = math.radians(a); d = Vector((cos(a) * s, sin(a), 0)); p = Vector((s * .15, -.18 + .06 * (k - 1.5), .26)); tube([p, p + d * .36 + Vector((0, 0, .28)), p + d * .66 + Vector((0, 0, .06)), p + d * .84 + Vector((0, 0, -.24))], [.04, .036, .026, .013], B.cloth, 8)
        for x, z, r in ((.05, .36, .034), (.13, .34, .026)): ball((s * x, -.36, z), r, C['black'], 10)
        ball((s * .07, -.42, .20), (.045, .08, .06), B.cloth, 10)

# ------------------------------------------------------------------ sea life
def fishy(fn): return fn
@fam
def perch(): body(1.1, .36, .5, lambda v: A.scale); prism([(-.40, .28), (-.22, .60), (-.08, .52), (.04, .60), (.14, .48), (.24, .28)], .03, B.wing); prism([(.62, .02), (1.04, -.34), (.92, 0), (1.06, .34)], .035, D.wing); prism([(.28, .22), (.36, .42), (.56, .32), (.52, .12)], .03, B.wing); prism([(.12, -.26), (.2, -.5), (.44, -.42), (.38, -.16)], .03, D.wing); sidefin(-.2, -.08, 'kC3', .9); eyes(-.58, .07, .10)
@fam
def carp():
    def c(v): q = sin(v[0] * 5.1 + 1.2) + sin(v[1] * 9 + v[0] * 3) * .5; return B.scale if q > .55 and v[2] > -.12 else A.scale
    body(1.18, .32, .66, c, .7); prism([(.68, .03), (1.1, -.42), (1.04, -.1), (1.16, .02), (1.04, .14), (1.12, .44)], .03, B.wing); prism([(-.2, .28), (-.02, .5), (.36, .34), (.42, .18)], .03, D.wing); prism([(.2, -.24), (.32, -.46), (.5, -.38), (.44, -.16)], .03, D.wing); sidefin(-.28, -.12, 'kC3', 1.1, .2); eyes(-.62, .06, .125, .06)
    for s in (-1, 1): tube(curve([(-.80, s * .05, -.08), (-.92, s * .1, -.16), (-.9, s * .14, -.26)]), .012, D.soft, 6)
@fam
def mackerel():
    body(1.24, .22, .72, lambda v: D.scale if v[2] < -.04 else B.scale if abs((v[0] * 7 + v[2] * 5) % 1 - .5) < .15 and v[2] > .05 else A.scale, .62); prism([(.72, .02), (1.12, -.36), (.92, 0), (1.14, .38)], .03, B.wing); prism([(-.3, .18), (-.22, .42), (-.05, .2)], .025, B.wing); prism([(.18, .16), (.24, .32), (.4, .12)], .025, B.wing); prism([(.2, -.14), (.28, -.3), (.42, -.1)], .025, A.wing); sidefin(-.34, -.02, 'kB3', .7, .14); eyes(-.70, .04, .10, .062)
@fam
def salmon():
    body(1.22, .27, .66, lambda v: D.scale if v[2] < -.09 else A.scale, .64); prism([(.70, .02), (1.08, -.36), (.96, 0), (1.10, .36)], .035, A.wing); prism([(-.18, .20), (-.08, .44), (.10, .42), (.24, .20)], .03, A.wing); prism([(.44, .10), (.50, .24), (.58, .22), (.56, .06)], .028, B.wing); prism([(.22, -.18), (.32, -.40), (.48, -.32), (.44, -.12)], .03, D.wing); sidefin(-.34, -.10, 'kA3', .85, .15); eyes(-.68, .05, .11, .055)
    r = rnd(3)
    for i in range(16):
        x = -.40 + .055 * i; z = r.uniform(.04, .16) * (1 - .5 * max(0, x)); [ball((x, s * (.27 * .66 * .92 * math.sqrt(max(.05, 1 - (z / .27) ** 2)) * sin(pi * min(1, ((x / 1.22 + .72) / 1.34) ** .64 * .97 + .02)) ** .75), z), (.026, .012, .026), B.soft, 8) for s in (-1, 1)]
re('reeffish', st.fish, 'fish:A fishb:A white:B fin:C')
@fam
def angelfish():
    P = curve([(-.66, 0, .02), (-.40, 0, .30), (0, 0, .46), (.36, 0, .34), (.52, 0, .06), (.52, 0, -.06), (.36, 0, -.34), (0, 0, -.46), (-.40, 0, -.28), (-.66, 0, .02)], 5)[:-1]; n = len(P)
    for s in (-1, 1):
        V = [tuple(p) for p in P] + [(p[0] * .66, s * .10, p[2] * .66) for p in P] + [(-.02, s * .13, 0)]; F = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n) for i in range(n)]; st.B.add(V, [f if s > 0 else f[::-1] for f in F], A.scale)
    prism([(.48, .05), (.82, .28), (.76, 0), (.82, -.28), (.48, -.05)], .03, B.wing); prism([(-.18, .40), (.20, .84), (.72, 1.02), (.46, .52), (.42, .26)], .03, A.wing); prism([(.42, -.26), (.46, -.52), (.72, -1.02), (.20, -.84), (-.18, -.40)], .03, A.wing); tube(curve([(-.18, 0, .42), (.20, 0, .84), (.72, 0, 1.02)], 5), .022, B.wing, 6); tube(curve([(-.18, 0, -.42), (.20, 0, -.84), (.72, 0, -1.02)], 5), .022, B.wing, 6)
    ball((-.66, 0, .01), (.09, .05, .05), D.soft, 14); sidefin(-.18, -.04, 'kB3', .7, .11); eyes(-.42, .08, .09, .06)
    for s in (-1, 1): tube(curve([(-.24, s * .08, -.36), (-.18, s * .12, -.70), (-.02, s * .12, -.98)], 4), [.02 - .0016 * i for i in range(9)], B.wing, 6)
re('puffer', I.puffer, 'puff:A puffs:B puff2:C'); re('eel', I.eel, 'eelt:A eelb:C'); re('seahorse', J.seahorse, 'shorse:A shorse2:B'); re('coral', J.coral, 'corr:A corr2:B rock:C')
@fam
def flatfish():
    P = curve([(-.70, 0, 0), (-.42, .30, 0), (.06, .44, 0), (.52, .20, 0), (.68, .06, 0), (.68, -.06, 0), (.52, -.20, 0), (.06, -.44, 0), (-.42, -.30, 0), (-.70, 0, 0)], 5)[:-1]; n = len(P)
    with at(R(58, 'X')):
        V = [(p[0] * 1.03, p[1] * 1.34, .015) for p in P]; st.B.add(V + [(x, y, 0) for x, y, _ in V], [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))], B.wing, None, False)
        V = [(p[0], p[1], .02) for p in P] + [(p[0] * .72, p[1] * .72, .09) for p in P] + [(-.05, 0, .12)]; st.B.add(V, [(i, n + i, n + (i + 1) % n, (i + 1) % n)[::-1] for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n)[::1] for i in range(n)], A.scale); prism_flat([(.62, -.05), (.98, -.24), (.94, .24), (.62, .05)], .005, .03, B.wing)
        for y in (-.09, .10): ball((-.44, y, .13), (.075, .065, .06), D.shiny, 14); ball((-.455, y, .18), (.032, .032, .02), C['black'], 10)
        tube(curve([(-.70, -.05, .05), (-.62, -.12, .06), (-.54, -.14, .07)], 4), .012, C['black'], 5); leafy([(-.10, .02, .12), (.10, .08, .18), (.28, .10, .12)], .07, B.wing)
@fam
def shark():
    body(1.36, .24, .82, lambda v: D.soft if v[2] < -.05 else A.soft, .62); prism([(-.18, .20), (.06, .62), (.18, .56), (.22, .16)], .045, B.soft); prism([(.74, -.02), (1.00, -.30), (1.02, -.02), (1.30, .52), (1.12, .44), (.82, .08)], .045, B.soft); prism([(.46, .10), (.56, .24), (.66, .06)], .035, B.soft); prism([(.40, -.10), (.56, -.24), (.60, -.06)], .035, B.soft)
    for s in (-1, 1):
        with at(T(-.20, s * .16, -.10), R(s * 58, 'X')): prism([(-.04, 0), (.24, -.52), (.36, -.50), (.26, 0)], .04, B.soft)
        ball((-.76, s * .115, .05), (.034, .02, .034), C['black'], 12); [tube([(-.50 + .055 * k, s * .188, -.04), (-.48 + .055 * k, s * .186, .09)], .008, C['black'], 4) for k in range(4)]; tube(curve([(-.90, 0, -.08), (-.82, s * .08, -.11), (-.70, s * .11, -.09)], 4), .011, C['black'], 5)
@fam
def ray():
    n = 40; V = []
    for k, f in enumerate((1.0, .55)):
        for i in range(n): a = 2 * pi * i / n; r = .34 + .56 * abs(cos(a)) ** 2.2; V.append((r * f * cos(a) * 1.0, (.46 * sin(a) * (1 if sin(a) > 0 else 1.05) - .10 * abs(cos(a))) * f, .06 + .20 * (1 - f) + (.12 * abs(cos(a)) ** 3 if k == 0 else 0)))
    V.append((0, 0, .24))
    with at(R(38, 'X')):
        st.B.add(V, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n) for i in range(n)], A.soft); st.B.add([(x, y, z - .03) for x, y, z in V[:n]], [tuple(range(n - 1, -1, -1))], B.soft, None, False); tube([V[i % n] for i in range(n + 1)], .022, B.soft, 6)
        tube(curve([(0, .42, .10), (.05, .80, .12), (-.03, 1.16, .08), (.06, 1.50, .06)], 6), [.05 - .0024 * i for i in range(19)], D.soft, 9)
        for s in (-1, 1): ball((s * .13, -.27, .20), (.05, .05, .045), C['black'], 12); ball((s * .09, -.50, .06), (.04, .10, .025), B.soft, 10)
@fam
def jellyfish():
    lathe([(.02, .62), (.30, .60), (.44, .64), (.52, .74), (.50, .92), (.40, 1.08), (.22, 1.19), (.01, 1.22)], A.glass, 32); lathe([(.01, .60), (.24, .58), (.30, .64), (.01, .66)], D.glass, 24); r = rnd(4)
    for i in range(12): a = 2 * pi * i / 12; ball((.50 * cos(a), .50 * sin(a), .67), (.05, .05, .045), B.glass, 8); l = r.uniform(.45, .62); tube(curve([(.46 * cos(a), .46 * sin(a), .66), (.42 * cos(a) + .06 * sin(3 * a), .42 * sin(a), .66 - l * .5), (.44 * cos(a) - .05, .44 * sin(a), .66 - l)], 4), [.018 - .0015 * k for k in range(9)], B.glass, 5)
    for i in range(4): a = pi / 4 + i * pi / 2; tube(curve([(.12 * cos(a), .12 * sin(a), .62), (.18 * cos(a), .18 * sin(a), .42), (.10 * cos(a), .10 * sin(a), .24), (.16 * cos(a), .16 * sin(a), .06)], 5), [.07 - .0035 * k for k in range(16)], D.glass, 8)
@fam
def octopus():
    ball((0, .10, .62), (.30, .32, .38), A.soft, 28, .04, 5, 2); ball((0, -.04, .34), (.26, .24, .18), A.soft, 22)
    for i in range(8):
        a = -pi / 2 + (i + .5) * pi / 4; d = Vector((cos(a), sin(a), 0)); s = Vector((-d.y, d.x, 0)) * (1 if i % 2 else -1); P = curve([d * .14 + Vector((0, 0, .30)), d * .42 + Vector((0, 0, .16)), d * .66 + s * .06 + Vector((0, 0, .06)), d * .80 + s * .24 + Vector((0, 0, .07)), d * .66 + s * .34 + Vector((0, 0, .09))], 5); m = len(P); tube(P, [.095 * (1 - .82 * k / m) for k in range(m)], A.soft, 10)
        for k in range(8, m - 2, 2): ball(tuple(Vector(P[k]) + Vector((0, 0, .055 * (1 - .8 * k / m))) - s * .03), .024 * (1.2 - k / m), B.soft, 7)
    for s in (-1, 1): ball((s * .16, -.20, .46), (.085, .07, .085), D.shiny, 16); ball((s * .165, -.265, .46), (.05, .02, .026), C['black'], 10)
@fam
def crab():
    ball((0, .04, .30), (.52, .34, .20), A.shiny, 30, .05, 4, 3); ball((0, -.06, .22), (.46, .30, .13), B.shiny, 22)
    for s in (-1, 1):
        tube([(s * .15, -.26, .40), (s * .17, -.31, .52)], .022, A.shiny, 8); ball((s * .17, -.32, .55), .05, C['black'], 12); tube(curve([(s * .40, -.12, .26), (s * .62, -.30, .30), (s * .56, -.52, .30)], 5), .06, D.shiny, 10); ball((s * .50, -.66, .30), (.15, .20, .11), B.shiny, 20)
        tube(curve([(s * .58, -.78, .30), (s * .54, -.96, .30), (s * .40, -1.02, .30)], 4), [.07 - .006 * i for i in range(9)], B.shiny, 9); tube(curve([(s * .40, -.76, .30), (s * .32, -.88, .30), (s * .34, -1.0, .30)], 4), [.05 - .0045 * i for i in range(9)], B.shiny, 9)
        for k, a in enumerate((-14, 12, 38, 60)): a = math.radians(a); d = Vector((cos(a) * s, sin(a), 0)); p = Vector((s * .40, .02 + .07 * k, .26)); tube([p, p + d * .26 + Vector((0, 0, .14)), p + d * .50 + Vector((0, 0, -.24))], [.045, .038, .014], D.shiny, 8)
@fam
def lobster():
    ball((0, -.18, .26), (.20, .40, .19), A.shiny, 26); [ball((0, .22 + .12 * i, .24 - .015 * i), (.185 - .014 * i, .095, .16 - .012 * i), A.shiny, 20) for i in range(5)]
    for a, l in ((90, .30), (60, .28), (120, .28), (32, .24), (148, .24)): a = math.radians(a); leafy([(0, .78, .12), (cos(a) * l * .6, .78 + sin(a) * l * .6, .12), (cos(a) * l, .78 + sin(a) * l, .06)], .085, B.shiny)
    for s in (-1, 1):
        tube(curve([(s * .14, -.42, .24), (s * .36, -.62, .28), (s * .32, -.84, .26)], 5), .05, D.shiny, 10); ball((s * .33, -.98, .26), (.13 + .02 * s, .20, .09), B.shiny, 18); tube(curve([(s * .40, -1.10, .26), (s * .40, -1.28, .26), (s * .30, -1.36, .26)], 4), [.06 - .005 * i for i in range(9)], B.shiny, 8); tube(curve([(s * .26, -1.10, .26), (s * .22, -1.22, .26), (s * .26, -1.32, .26)], 4), [.045 - .004 * i for i in range(9)], B.shiny, 8)
        tube(curve([(s * .06, -.54, .32), (s * .30, -.90, .60), (s * .66, -.60, .66), (s * .90, .20, .50)], 6), [.02 - .0008 * i for i in range(19)], D.shiny, 6); ball((s * .10, -.52, .36), .038, C['black'], 10)
        for y, a in ((-.30, -10), (-.12, 12), (.04, 34)): a = math.radians(a); tube([(s * .14, y, .20), (s * (.16 + .26 * cos(a)), y + .2 * sin(a), .26), (s * (.16 + .44 * cos(a)), y + .4 * sin(a), .02)], [.032, .026, .012], D.shiny, 7)
@fam
def urchin():
    ball((0, 0, .46), (.32, .32, .27), A.clay, 28); ball((0, 0, .72), (.10, .10, .04), D.clay, 14); n = 110
    for i in range(n):
        z = 1 - 2 * (i + .5) / n; r = math.sqrt(1 - z * z); a = i * 2.39996; d = Vector((r * cos(a), r * sin(a), z)); l = .36 if z > -.5 else .16; p = Vector((d.x * .31, d.y * .31, .46 + d.z * .26)); tube([p, p + d * l], [.024, .006], B.soft, 5)
@fam
def starfish():
    def rad(a): return .20 + .54 * ((cos(5 * a) + 1) / 2) ** 2.6
    def f(u, v): a = u * 2 * pi; r = rad(a) * v; return (r * sin(a), r * cos(a), .19 * (1 - v ** 2.2) + .09 * max(0, cos(5 * a)) ** 3 * (1 - v ** 3))
    grid(lambda u, v: f(1 - u, v), 80, 11, A.clay, True); grid(lambda u, v: (f(u, v)[0], f(u, v)[1], 0), 80, 2, D.clay, True)
    for k in range(5):
        a = 2 * pi * k / 5
        for i in range(9): r = .05 + i * .074; z = f(a / (2 * pi), min(1, r / .74))[2]; ball((r * sin(a), r * cos(a), z), .032 - .0024 * i, B.clay, 8)
re('scallop', I.scallop, 'scal:A scal2:B'); re('conch', I.conch, 'conch:A conch2:B')
@fam
def spiral():
    n = 150; P = []; Rr = []
    for i in range(n + 1): t = i / n; a = t * 6.5 * 2 * pi; g = math.exp(2.3 * (t - 1)); P.append((.17 * g * cos(a), .17 * g * sin(a), 1.25 * (1 - g))); Rr.append((.17 * g + .006, .15 * g + .006))
    with at(T(-.55, 0, .30), R(74, 'Y'), R(150)): tube(P, Rr, A.shell, 16); tube([(p[0] * 2.0, p[1] * 2.0, p[2] - .02) for p in P], [.022 * math.exp(2.3 * (i / n - 1)) + .004 for i in range(n + 1)], B.shell, 5); ball((P[-1][0] * 1.0, P[-1][1], -.10), (.15, .15, .16), D.shell, 18)
@fam
def cowrie():
    lathe([(.24, 0), (.24, .05), (.14, .12), (.01, .12)], C['walnut'], 24)  # stands on its end and shows both sides; lying down it looked like a mouth
    with at(T(0, 0, .60), R(52), R(8, 'Y')):
        ball((0, .03, 0), (.37, .31, .54), A.shiny, 36); ball((0, -.09, 0), (.345, .235, .51), D.shiny, 32); ball((0, -.30, 0), (.030, .045, .40), C['seed'], 16)
        for i in range(11):
            z = -.35 + .07 * i; y = -.09 - .235 * math.sqrt(1 - (z / .51) ** 2) - .004
            for s in (-1, 1): tube([(s * .035, y - .004, z), (s * .11, y + .012, z)], .013, B.shiny, 5)
@fam
def braincoral():
    ball((0, 0, .02), (.62, .56, .10), D.rock, 22, .12, 3, 2); n = 52
    with fine(): ball((0, 0, .10), (.55, .50, .48), A.clay, n, .02, 9, 4)  # the grooves are a pattern, see src\kinds.h

# ------------------------------------------------------------------ animals
re('snail', I.snail, 'shs:A shs2:B snaily:C')
@fam
def frog():
    ball((0, .10, .28), (.28, .40, .22), A.shiny, 28); ball((0, -.28, .36), (.24, .23, .17), A.shiny, 24); ball((0, -.26, .26), (.21, .20, .10), C['linen'], 18); tube(curve([(-.18, -.42, .31), (0, -.505, .305), (.18, -.42, .31)], 5), .010, C['black'], 6)
    for s in (-1, 1):
        ball((s * .155, -.33, .50), .085, A.shiny, 16); ball((s * .172, -.372, .515), (.058, .05, .058), D.shiny, 14); ball((s * .180, -.41, .518), (.034, .018, .022), C['black'], 10); tube(curve([(s * .18, -.16, .24), (s * .34, -.24, .20), (s * .30, -.40, .04)], 5), .055, B.shiny, 10); ball((s * .32, .24, .20), (.13, .26, .13), B.shiny, 20); tube(curve([(s * .34, .42, .16), (s * .52, .26, .10), (s * .44, .10, .04)], 5), .05, B.shiny, 10)
        for x, y, a0 in ((.30, -.42, -90), (.44, .06, -80)):
            for k in (-34, 0, 34): a = math.radians(a0 + k); q = (s * (x + .15 * cos(a)), y + .15 * sin(a), .022); tube([(s * x, y, .035), q], .02, B.shiny, 6); ball(q, (.034, .034, .02), B.shiny, 8)
re('newt', J.salamander, 'sala:A sala2:B')
@fam
def lizard():
    P = curve([(-.10, -.60, .17), (.02, -.28, .18), (-.06, .06, .17), (.06, .44, .10), (.34, .74, .05), (.20, 1.06, .04), (-.06, 1.20, .035)], 6); m = len(P); tube(P, [(np.interp(i / m, [0, .12, .3, .45, 1], [.07, .12, .15, .10, .012]), np.interp(i / m, [0, .12, .3, .45, 1], [.06, .09, .11, .08, .012])) for i in range(m)], A.scale, 16); ball((-.12, -.74, .19), (.11, .17, .085), A.scale, 20)
    for i in range(2, m - 6, 2): h = np.interp(i / m, [0, .12, .3, .45, 1], [.06, .09, .11, .08, .012]); p = P[i]; ball((p[0], p[1], p[2] + h), (.022, .045, .03), B.scale, 7)
    for s in (-1, 1): ball((-.12 + s * .085, -.76, .235), .034, D.shiny, 12); ball((-.12 + s * .10, -.775, .24), (.017, .017, .02), C['black'], 8)
    for x, y, s, k in ((-.02, -.36, 1, -1), (-.06, -.36, -1, -1), (.0, .22, 1, 1), (-.02, .22, -1, 1)):
        q = (x + s * .36, y + k * .20, .025); tube(curve([(x + s * .08, y, .15), (x + s * .26, y - k * .06, .20), q], 4), .034, A.scale, 9)
        for a in (-50, -18, 14, 46, 78): b = math.radians(a * k); tube([q, (q[0] + s * .15 * cos(b), q[1] + .15 * sin(b), .015)], [.016, .007], A.scale, 5)
@fam
def snake():
    P = [((.64 - .155 * t) * cos(t * 2 * pi), (.56 - .135 * t) * sin(t * 2 * pi), .09 + .115 * max(0, t - .5)) for t in np.linspace(0, 3.0, 96)]; P += [tuple(p) for p in curve([P[-1], (.10, .12, .47), (-.06, -.02, .62), (-.10, -.22, .72), (-.10, -.42, .70)], 6)[1:]]; m = len(P); w = lambda i: np.interp(i / m, [0, .12, .5, .82, .92, 1], [.012, .055, .105, .09, .06, .055])  # coiled up tight, or it looks like a swim ring
    tube(P, [w(i) for i in range(m)], np.array([B.scale if i % 5 < 2 else A.scale for i in range(m - 1) for _ in range(14)] + [A.scale] * 2), 14)
    q = P[-1]; ball((q[0] + .02, q[1] - .08, q[2] + .01), (.10, .16, .075), A.scale, 20); [ball((q[0] + .02 + s * .07, q[1] - .13, q[2] + .045), .03, D.shiny, 12) for s in (-1, 1)]; [ball((q[0] + .02 + s * .082, q[1] - .145, q[2] + .05), (.013, .014, .022), C['black'], 8) for s in (-1, 1)]
    t = (q[0] + .02, q[1] - .23, q[2] - .01); tube([t, (t[0], t[1] - .10, t[2] - .01)], .010, C['redb'], 5); [tube([(t[0], t[1] - .10, t[2] - .01), (t[0] + s * .035, t[1] - .17, t[2])], .007, C['redb'], 4) for s in (-1, 1)]
@fam
def turtle():
    ball((0, .04, .22), (.46, .54, .32), B.shell, 32); ball((0, .04, .16), (.49, .57, .11), D.leather, 26); n = 13
    for i in range(n):
        r = 0 if i == 0 else (.42 if i < 7 else .74); a = i * pi / 3 + (.52 if i >= 7 else 0); x, y = r * cos(a), r * sin(a); z = math.sqrt(max(0, 1 - r * r)); nn = Vector((x / .46, y / .54, z / .32)).normalized(); s = .165 if i < 7 else .125
        with at(T(x * .46, .04 + y * .54, .22 + z * .32), nn.to_track_quat('Z', 'Y').to_matrix().to_4x4()): lathe([(s, -.02), (s * .98, .016), (s * .72, .035), (.005, .042)], A.shell, 6, smooth=False)
    tube(curve([(0, -.44, .18), (0, -.62, .24), (0, -.72, .32)], 5), .085, D.leather, 12); ball((0, -.78, .35), (.115, .15, .10), D.leather, 20); [ball((s * .085, -.84, .39), .028, C['black'], 10) for s in (-1, 1)]; tube(curve([(-.07, -.90, .33), (0, -.93, .325), (.07, -.90, .33)], 4), .007, C['black'], 5)
    for s in (-1, 1):
        for y, k in ((-.32, -1), (.40, 1)): tube(curve([(s * .34, y, .14), (s * .54, y + k * .10, .10), (s * .60, y + k * .20, .04)], 4), .085, D.leather, 10); ball((s * .61, y + k * .22, .045), (.10, .12, .045), D.leather, 12)
    tube([(0, .58, .12), (.03, .74, .06)], [.05, .01], D.leather, 8)
def nesty(col, r=.46, z0=0., sd=3, n=60):
    g = rnd(sd); lathe([(.02, z0), (r * .75, z0 + .01), (r * 1.02, z0 + .16), (r * .98, z0 + .26), (r * .78, z0 + .24), (r * .6, z0 + .12), (.02, z0 + .08)], col, 26)
    for i in range(n): a = g.uniform(0, 2 * pi); b = a + g.uniform(.5, 1.1); q = r * g.uniform(.84, 1.10); z = z0 + g.uniform(.04, .28); tube([(q * cos(a), q * sin(a), z), (q * 1.08 * cos((a + b) / 2), q * 1.08 * sin((a + b) / 2), z + g.uniform(-.02, .04)), (q * cos(b), q * sin(b), z + g.uniform(-.05, .05))], .014, col, 4)
@fam
def egg():
    nesty(D.bark)
    with at(T(0, 0, .52), R(10, 'Y')): lathe([(.01, -.42), (.12, -.40), (.24, -.31), (.315, -.14), (.32, .02), (.27, .22), (.17, .38), (.07, .455), (.01, .47)], A.soft, 34)
    for x, y, a in ((-.30, -.30, 20), (.34, -.22, -40)):
        with at(T(x, y, .26), R(a), R(18, 'X')): leafy([(0, 0, 0), (.02, -.12, .06), (.0, -.26, .03)], .065, B.wing)
@fam
def feather():
    P = curve([(0, 0, .06), (-.05, 0, .40), (.0, 0, .84), (.20, 0, 1.36)], 10); m = len(P); n = 26
    for s in (-1, 1):
        V = []
        for i in range(n):
            t = i / (n - 1); p = Vector(P[int(4 + t * (m - 6))]); w = .19 * sin(pi * min(1, .10 + .86 * t)) ** .6 * (1.15 if s < 0 else .8) * (1 - .10 * (i % 6 == 4)); V += [tuple(p), (p.x + s * w * .6, -.05 * sin(pi * t), p.z + w * .32), (p.x + s * w, .02, p.z + w * .75)]
        F = [(i * 3 + a, i * 3 + a + 1, i * 3 + a + 4, i * 3 + a + 3) for i in range(n - 1) for a in (0, 1)]; col = np.array([B.wing if i > (n - 1) * .72 else A.wing for i in range(n - 1) for a in (0, 1)]); st.B.add(V, F if s > 0 else [f[::-1] for f in F], col); st.B.add([(x, y + .012, z) for x, y, z in V], F if s < 0 else [f[::-1] for f in F], col)
    tube(P, [.022 - .0006 * i for i in range(m)], D.soft, 7); lathe([(.20, 0), (.20, .05), (.10, .09), (.04, .10)], C['walnut'], 24)
re('antler', I.antler, 'antl:A antl2:C')
@fam
def horn():
    prism([(-.26, .02), (.26, .02), (.30, .30), (.20, .52), (0, .60), (-.20, .52), (-.30, .30)], .10, D.wood); P = curve([(0, -.06, .30), (-.06, -.24, .50), (-.10, -.34, .86), (.06, -.26, 1.18), (.34, -.16, 1.34)], 7); m = len(P); tube(P, [.135 * (1 - i / m) ** .8 + .006 for i in range(m)], A.bark, 18)
    for i in range(1, m - 6, 2): p, q = Vector(P[i]), Vector(P[i + 1]); t = (q - p).normalized(); r = .135 * (1 - i / m) ** .8 + .006; tube([p - t * .012, p + t * .012], r * 1.10, B.bark, 16)
    box((0, .04, .03), (.52, .30, .06), D.wood)
@fam
def skull():
    foot(D.wood, .70, .46, .08); ball((0, .12, .44), (.25, .30, .24), A.bark, 28); ball((0, -.22, .36), (.15, .30, .13), A.bark, 22); ball((0, -.16, .20), (.13, .32, .055), A.bark, 18)
    for s in (-1, 1): ball((s * .165, -.10, .47), (.075, .10, .09), C['seed'], 16); tube(curve([(s * .10, -.20, .44), (s * .30, -.02, .36), (s * .22, .22, .34)], 5), .032, A.bark, 8); ball((s * .045, -.50, .38), (.025, .03, .035), C['seed'], 8); [tube([(s * (.05 + .012 * k), -.47 + .075 * k, .27), (s * (.05 + .012 * k), -.48 + .075 * k, .27 - (.11 if k == 0 else .05))], [.024, .005 if k == 0 else .018], B.soft, 6) for k in range(6)]
    tube([(0, .08, .08), (0, .08, .24)], .04, C['brassy'], 8)
@fam
def track():
    with at(R(-14, 'X'), T(0, 0, .48)):
        prism([(.52 * cos(a) , .46 * sin(a)) for a in np.linspace(0, 2 * pi, 30, False)], .10, D.wood); prism([(.46 * cos(a), .40 * sin(a)) for a in np.linspace(0, 2 * pi, 30, False)], .13, A.clay)
        ball((0, -.066, -.10), (.16, .02, .125), B.clay, 20); [ball((x, -.066, z), (.058, .02, .08), B.clay, 14) for x, z in ((-.21, .05), (-.08, .16), (.08, .16), (.21, .05))]; [ball((x, -.066, z), (.014, .014, .03), B.clay, 7) for x, z in ((-.24, .165), (-.09, .28), (.09, .28), (.24, .165))]
    tube([(0, .30, .0), (0, .10, .50)], .03, C['walnut'], 6)
@fam
def nest():
    nesty(A.bark, .56, .06, 7, 90); lathe([(.02, .15), (.30, .16), (.42, .24), (.43, .30)], B.cloth, 24); tube(curve([(-.72, .10, .04), (-.2, .06, .02), (.3, .12, .05), (.78, .0, .10)], 5), .055, C['bark'], 9)
    with at(T(.20, -.16, .26), R(-34), R(-24, 'Y')): leafy([(0, 0, 0), (.16, 0, .06), (.38, 0, .05)], .075, D.wing); tube([(-.06, 0, 0), (.34, 0, .065)], .008, C['linen'], 4)
@fam
def bird():
    lathe([(.24, 0), (.24, .06), (.10, .10), (.05, .12)], C['walnut'], 24); [tube([(s * .06, .0, .10), (s * .07, .02, .36)], .016, D.soft, 6) for s in (-1, 1)]
    with at(T(0, 0, .58), R(28, 'Y')): ball((0, 0, 0), (.40, .24, .25), A.wood, 30, colf=lambda v: B.wood if v[2] < -.02 - .4 * v[0] else A.wood)
    ball((-.30, 0, .92), (.20, .185, .19), A.wood, 26); ball((-.36, 0, .85), (.155, .165, .13), B.wood, 20); tube([(-.46, 0, .92), (-.66, 0, .89)], [.055, .006], D.shiny, 10); [ball((-.38, s * .155, .965), .03, C['black'], 10) for s in (-1, 1)]
    for s in (-1, 1): leafy([(-.10, s * .22, .72), (.16, s * .27, .58), (.50, s * .16, .36)], .15, A.wood, (0, s, .3))
    prism([(.24, .44), (.72, .20), (.80, .30), (.36, .58)], .12, A.wood)

# ------------------------------------------------------------------ plants
@fam
def roundfruit():
    lathe([(.02, .10), (.18, .03), (.36, .07), (.49, .24), (.53, .44), (.49, .65), (.35, .80), (.18, .85), (.07, .79), (.01, .76)], A.shiny, 32); [ball((.53 * sin(i * 2.4) * .92 * cos(b), -.53 * abs(cos(i * 2.4)) * .92 * cos(b), .45 + .38 * sin(b)), .014, B.shiny, 6) for i in range(16) for b in ((i % 5) * .22 - .3,)]
    tube(curve([(0, 0, .74), (.02, 0, .92), (.09, 0, 1.06)]), .032, C['bark'], 8); leafy([(.05, 0, .92), (.24, -.06, 1.06), (.50, -.10, .98)], .13, D.leaf); leafy([(.04, 0, .90), (-.16, -.08, .98), (-.34, -.12, .90)], .10, D.leaf)
re('pear', I.pear, 'pear:A leaf:C')
@fam
def berries():
    tube(curve([(-.62, .04, .98), (-.20, .02, 1.02), (.10, 0, .92), (.24, 0, .74)], 6), .03, C['bark'], 8); r = rnd(6); leafy([(-.36, .02, 1.0), (-.52, -.12, 1.16), (-.62, -.26, 1.06)], .15, D.leaf); leafy([(-.04, .0, .98), (.24, -.10, 1.18), (.56, -.16, 1.10)], .17, D.leaf); leafy([(.10, 0, .90), (.40, -.06, .92), (.64, -.12, .74)], .13, D.leaf)
    for i in range(26): t = i / 26; z = .86 - .72 * t; q = .30 * sin(pi * min(1, .22 + .74 * t)); a = i * 2.39996; p = (.08 + q * cos(a), q * sin(a) * .9, z); ball(p, .105, A.shiny, 14); ball((p[0] - .03, p[1] - .075, p[2] + .045), (.03, .022, .03), B.shiny, 7); (i % 3 == 0) and tube([(.12, 0, min(.9, z + .16)), p], .010, D.leaf, 4)
re('strawberry', I.strawberry, 'berry:A bseed:B leaf2:C'); re('gourd', I.pumpkin, 'pump:A pump2:B pstem:C leaf:C leaf2:C'); re('cone', I.pinecone, 'cone:C cone2:A')
@fam
def nut():
    for x, y, a, k in ((-.20, 0, -14, 1.), (.36, -.22, 62, .82)):
        with at(T(x, y, .06 if a < 0 else .28), R(a, 'Y'), S(k)):
            lathe([(.01, .0), (.05, .01), (.16, .10), (.25, .28), (.27, .48), (.25, .60), (.01, .62)], A.shiny, 28); lathe([(.29, .54), (.335, .56), (.33, .66), (.24, .78), (.10, .84), (.01, .85)], B.bark, 28); [ball((.31 * cos(i * 2.4) * (1 - .5 * (i / 34)), .31 * sin(i * 2.4) * (1 - .5 * (i / 34)), .60 + .20 * (i / 34)), (.045, .045, .03), B.bark, 7) for i in range(34)]; tube(curve([(0, 0, .82), (.02, 0, .94), (.08, 0, 1.04)], 4), .032, D.bark, 8)
@fam
def root():
    with at(T(-.10, 0, .0), R(8, 'Y')):
        lathe([(.005, 0), (.02, .06), (.07, .24), (.15, .46), (.23, .66), (.26, .80), (.22, .90), (.10, .95), (.01, .95)], A.clay, 28); r = rnd(4)
        for i in range(7): z = .28 + .085 * i; q = np.interp(z, [.24, .46, .66, .80, .90], [.07, .15, .23, .26, .22]); a0 = r.uniform(0, 6); tube([(q * 1.005 * cos(a), q * 1.005 * sin(a), z) for a in np.linspace(a0, a0 + r.uniform(1.2, 3.4), 9)], .009, B.clay, 5)
        for i in range(7): a = 2 * pi * i / 7; d = (cos(a), sin(a)); l = r.uniform(.40, .62); tube([(0, 0, .92), (d[0] * .10, d[1] * .10, .92 + l * .6)], .016, D.leaf, 5); leafy([(d[0] * .07, d[1] * .07, 1.0), (d[0] * .16, d[1] * .16, 1.0 + l * .6), (d[0] * .34, d[1] * .34, 1.0 + l)], .085, D.leaf)
re('toadstool', I.mushroom, 'mush:A white:B')
@fam
def toadstool():
    for x, y, h, r, t in ((-.12, .05, .62, .46, 0), (.40, -.10, .36, .27, 8), (.06, -.42, .22, .18, -10)):
        with at(T(x, y, 0), R(t, 'Y')):
            lathe([(.17 * r / .45, 0), (.12 * r / .45, h * .4), (.1 * r / .45, h)], D.soft, 20); flat((0, 0, h * .66), .13 * r / .45, .022, D.soft, 16, 6); lathe([(.1 * r, h * .92), (r * .97, h * .86), (r, h * .95), (r * .88, h + r * .3), (r * .55, h + r * .58), (r * .2, h + r * .68), (.005, h + r * .7)], A.shiny, 28)
            for a, q in ((-1.6, .66), (-.5, .7), (-2.8, .72), (.7, .6), (1.9, .7), (-1.1, .28)): z = h + r * (.7 - .78 * q * q); ball((r * q * cos(a), r * q * sin(a), z - .01), (.075 * r / .45, .075 * r / .45, .035), B.matte, 10)
@fam
def bolete():
    for x, y, h, r, t in ((-.14, .05, .50, .44, -3), (.42, -.14, .30, .25, 9)):
        with at(T(x, y, 0), R(t, 'Y')): lathe([(.10 * r / .4, 0), (.24 * r / .4, .06), (.22 * r / .4, h * .5), (.15 * r / .4, h)], D.soft, 24); lathe([(.12 * r, h * .92), (r * .90, h * .86), (r * .96, h * .94), (.02, h)], B.clay, 28); lathe([(r * .95, h * .92), (r * 1.02, h), (r * .96, h + r * .28), (r * .72, h + r * .54), (r * .36, h + r * .68), (.005, h + r * .71)], A.leather, 30)
@fam
def tallcap():
    for x, y, h, r, t in ((-.10, .06, .86, .22, -4), (.24, -.06, .66, .18, 10), (.0, -.26, .44, .14, -8), (-.34, -.10, .52, .15, -14)):
        with at(T(x, y, 0), R(t, 'Y')): tube([(0, 0, 0), (.02, 0, h * .5), (0, 0, h)], .045 * r / .2, D.soft, 12); lathe([(.02, h * .84), (r * .92, h * .66), (r, h * .66), (r * .82, h * .84), (r * .50, h + .06), (r * .20, h + .17), (.005, h + .20)], A.soft, 26); [tube([(.05 * cos(a), .05 * sin(a), h * .80), (r * .88 * cos(a), r * .88 * sin(a), h * .668)], .012, B.matte, 4) for a in np.linspace(0, 2 * pi, 14, False)]
def stem(h, c=None, w=.032, bend=.03): tube(curve([(0, .02, 0), (bend, .02, h * .45), (0, 0, h)]), w, D.leaf if c is None else c, 9)
def bladed(c=None):
    c = D.leaf if c is None else c; leafy([(.02, .02, .04), (.20, -.03, .40), (.34, -.08, .82)], .10, c); leafy([(-.02, .02, .02), (-.22, -.04, .30), (-.42, -.10, .58)], .11, c)
@fam
def tulip():
    stem(.82); bladed()
    with at(T(0, 0, .80)):
        ball((0, 0, .06), (.12, .12, .08), A.wing, 16)
        for r, z, k, c in ((.085, .23, 0, B.wing), (.115, .21, 60, A.wing)):
            for i in range(3):
                with at(R(k + 120 * i), T(r, 0, z), R(7, 'Y')): ball((0, 0, 0), (.055, .135, .215), c, 20); ball((.005, 0, .19), (.03, .045, .07), c, 10)
@fam
def daisy():
    stem(.90); leafy([(.02, .02, .22), (.2, -.03, .36), (.42, -.08, .32)], .10, D.leaf); leafy([(.0, .02, .14), (-.2, -.02, .28), (-.40, -.05, .24)], .10, D.leaf)
    with at(T(0, 0, .96), R(66, 'X')):
        for ring, (n, l, w, z) in enumerate(((13, .46, .085, 0), (13, .40, .075, .03))):
            for i in range(n): a = 2 * pi * (i + ring * .5) / n; d = (cos(a), sin(a)); leafy([(d[0] * .10, d[1] * .10, z), (d[0] * l * .65, d[1] * l * .65, z + .04), (d[0] * l, d[1] * l, z - .01)], w, A.wing)
        ball((0, 0, .03), (.155, .155, .075), B.clay, 22); [ball((.024 * math.sqrt(i) * cos(i * 2.4), .024 * math.sqrt(i) * sin(i * 2.4), .105 - i * .0008), .015, B.clay, 5) for i in range(34)]
@fam
def bellflower():
    P = curve([(-.04, .02, 0), (-.06, .02, .55), (.04, 0, 1.02), (.34, -.02, 1.14)], 7); tube(P, .028, D.leaf, 8); bladed()
    for i, k in ((9, .8), (13, .95), (17, 1.0), (21, .8)):
        p = Vector(P[i]); s = 1 if i % 8 == 1 else -1; q = p + Vector((s * .17, -.10, .02)); tube(curve([p, p + Vector((s * .10, -.05, .07)), q], 4), .014, D.leaf, 5)
        with at(T(*q), R(s * 16, 'Y'), S(k)): lathe([(.01, .02), (.07, .0), (.11, -.09), (.125, -.20), (.185, -.29), (.165, -.285), (.10, -.18), (.02, -.06)], A.wing, 20); flat((0, 0, -.288), .176, .014, B.wing, 16, 5); ball((0, 0, -.25), (.022, .022, .05), C['gold'], 8)
@fam
def rose():
    stem(.80, w=.036); leafy([(.02, .02, .36), (.22, -.04, .54), (.44, -.08, .48)], .13, D.leaf); leafy([(0, .02, .24), (-.2, -.02, .42), (-.42, -.08, .38)], .13, D.leaf); [leafy([(0, 0, .82), (.20 * cos(a), .20 * sin(a), .78), (.32 * cos(a), .32 * sin(a), .70)], .06, D.leaf) for a in np.linspace(0, 2 * pi, 5, False)]
    with at(T(0, 0, .98), R(26, 'X')):
        ball((0, 0, .02), (.11, .11, .15), B.wing, 16)
        for ring, (n, r, z, sx, sz) in enumerate(((3, .07, .04, .10, .15), (4, .13, .02, .14, .16), (5, .20, -.02, .17, .16), (6, .27, -.07, .18, .14))):
            for i in range(n):
                with at(R(360 * i / n + ring * 31), T(r, 0, z), R(10 + ring * 16, 'Y')): ball((0, 0, 0), (.034, sx, sz), B.wing if ring < 2 else A.wing, 14)
re('orchid', J.orchid, 'orch2:A orch:B leaf:C leaf2:C'); re('star', J.edelweiss, 'edel:A edel2:A edely:B edelg:C'); re('holly', I.holly, 'holly:A holly2:A hberry:B bark:C')
@fam
def lily():
    stem(.84); [leafy([(0, .02, z), (s * .18, -.03, z + .16), (s * .36, -.08, z + .10)], .07, D.leaf) for z, s in ((.15, 1), (.28, -1), (.42, 1), (.56, -1))]
    with at(T(0, -.04, .90), R(58, 'X')):
        for i in range(6): a = i * pi / 3; d = (cos(a), sin(a)); k = .13 if i % 2 else .10; leafy([(d[0] * .02, d[1] * .02, 0), (d[0] * .20, d[1] * .20, .24), (d[0] * .46, d[1] * .46, .28), (d[0] * .60, d[1] * .60, .14)], k, A.wing)
        for i in range(6): a = i * pi / 3 + .4; q = (cos(a) * .15, sin(a) * .15, .42); tube([(0, 0, .04), q], .010, A.wing, 5); ball(q, (.028, .028, .045), B.clay, 8)
@fam
def spike():
    stem(1.30, bend=.01); r = rnd(8); [leafy([(0, .02, z), (s * .20, -.04, z + .22), (s * .30, -.08, z + .44)], .06, D.leaf) for z, s in ((.04, 1), (.06, -1), (.16, 1), (.20, -1))]
    for i in range(54): t = i / 54; z = .58 + .74 * t; q = .15 * (1 - .8 * t); a = i * 2.39996; d = Vector((cos(a), sin(a), .15)); p = Vector((0, 0, z)); ball(tuple(p + d * q), (.058 * (1.1 - .55 * t),) * 3, A.wing, 9); ball(tuple(p + d * (q + .05 * (1.1 - .55 * t))), .024, B.wing, 6)
@fam
def fern():
    for a0, l, k in ((-10, 1.25, 1.), (34, .95, .8), (-52, .98, .85)):
        with at(R(a0, 'Y')):
            P = curve([(0, 0, 0), (.03, .02, l * .5), (.10, -.08, l)], 10); m = len(P); tube(P, [.022 - .0009 * i for i in range(m)], D.leaf, 6)
            for i in range(4, m):
                t = i / m; w = .36 * k * sin(pi * min(1, .16 + .82 * t)) ** .8; p = Vector(P[i]); [leafy([p, p + Vector((s * w * .55, -.03, w * .22)), p + Vector((s * w, -.04, w * .12))], .042 * k, A.leaf if (i + (s > 0)) % 5 else B.leaf, (0, -1, 0)) for s in (-1, 1)]
@fam
def broadleaf():
    with at(R(-10, 'X'), T(0, 0, .22)):
        def f(u, v): t = v; w = .44 * sin(pi * t ** .8) ** .8; return ((u * 2 - 1) * w, -.03 - .07 * (1 - abs(u * 2 - 1)) * 0 + .06 * abs(u * 2 - 1) ** 2, 1.12 * t)
        grid(f, 15, 26, A.leaf, thick=(0, .014, 0)); tube([(0, -.035, -.22), (0, -.04, .5), (0, -.04, 1.10)], [.028, .02, .006], D.leaf, 7)
        for i in range(6):
            t = .14 + .13 * i; w = .44 * sin(pi * min(1, t + .10) ** .8) ** .8 * .86; [tube(curve([(0, -.04, 1.12 * t), (s * w * .5, -.026, 1.12 * t + .10), (s * w, .016, 1.12 * t + .17)], 3), [.013, .012, .011, .009, .007, .006, .004], B.leaf, 5) for s in (-1, 1)]
    lathe([(.22, 0), (.22, .05), (.09, .10), (.04, .12)], C['walnut'], 22)
@fam
def cactus():
    n = 10
    def rib(h, r, n=10):
        def f(u, v): a = u * 2 * pi; q = r * (1 + .10 * cos(n * a)) * (1 - max(0, (v - .72) / .28) ** 2.2) ** .5 * (.86 + .14 * min(1, v * 5)); return (q * cos(a), q * sin(a), h * v)
        grid(lambda u, v: f(u, min(v, .999)), 60, 16, A.soft, True)
        for i in range(n):
            for k in range(1, 7): p = f((i) / n, k / 8); d = Vector((p[0], p[1], .02)).normalized() if abs(p[0]) + abs(p[1]) > .01 else Vector((0, 0, 1)); [tube([Vector(p), Vector(p) + (d + Vector((x, 0, y))).normalized() * .085], [.008, .003], B.matte, 4) for x, y in ((-.4, .3), (.4, .3), (0, -.5))]
    lathe([(.30, 0), (.36, .24), (.39, .25), (.39, .31), (.33, .31), (.32, .27), (.01, .27)], C['clay'], 26)
    with at(T(0, 0, .24)): rib(.86, .25)
    with at(T(0, 0, 1.08)): [leafy([(0, 0, 0), (.10 * cos(a), .10 * sin(a), .08), (.19 * cos(a), .19 * sin(a), .07)], .05, D.wing) for a in np.linspace(0, 2 * pi, 8, False)]; ball((0, 0, .05), .04, C['gold'], 10)
@fam
def rosette():
    lathe([(.28, 0), (.34, .20), (.37, .21), (.37, .27), (.31, .27), (.01, .25)], C['clay'], 26)
    for ring, (n, l, up, w) in enumerate(((9, .60, .20, .125), (8, .48, .34, .115), (6, .34, .44, .10), (4, .20, .48, .075))):
        for i in range(n): a = 2 * pi * i / n + ring * .5; d = Vector((cos(a), sin(a), 0)); p = Vector((0, 0, .27)); e = p + d * l + Vector((0, 0, up)); ball(tuple(p + (e - p) * .55), (.01, .01, .01), A.soft, 5); leafy([p, p + d * l * .6 + Vector((0, 0, up * .35)), e], w, A.soft if ring < 3 else D.soft); ball(tuple(e), .032, B.soft, 7)

# ------------------------------------------------------------------ fossils
re('ammonite', st.ammonite, 'shell:A shell2:B'); re('trilobite', I.trilobite, 'trilo:A trilo2:B rock:C'); re('tooth', I.tooth, 'bone:A bone2:B'); re('claw', J.raptorclaw, 'claw:A claw2:B rock:C ivory2:C'); re('amber', I.amber, 'amber:A amber2:B black:C'); re('tusk', J.tusk, 'ivory:A ivory2:B')
SL = [(-.66, .02), (-.30, -.02), (.28, .0), (.64, .05), (.72, .38), (.62, .72), (.66, .92), (.30, 1.0), (-.12, .95), (-.46, 1.02), (-.70, .84), (-.64, .48)]
class slab:
    """a piece of stone that stands leaning back a little; its face is at y = 0 inside"""
    def __enter__(s):
        st.B.push(R(-12, 'X')); prism(SL, .20, D.rock)
        P = [(x * .955, .5 + (z - .5) * .94) for x, z in SL]; prism(P, .23, A.rock); tube([(0, .34, 0), (0, .10, .60)], .035, C['walnut'], 6); st.B.push(T(0, -.118, .5))
    def __exit__(s, *a): st.B.pop(); st.B.pop()
def on(P, r, col=None, n=6): tube([(x, -.005, z) for x, z in P], r, B.bark if col is None else col, n)
@fam
def fishslab():
    with slab():
        on([(p[0], p[2]) for p in curve([(-.34, 0, .02), (0, 0, .05), (.42, 0, 0)], 6)], .022); ball((-.42, 0, .02), (.13, .03, .115), B.bark, 18); ball((-.46, -.03, .05), (.03, .012, .03), A.rock, 8); on([(-.54, -.03), (-.42, -.06)], .010)
        for i in range(12): x = -.26 + .052 * i; l = .22 * sin(pi * (.22 + .06 * i)) + .03; on([(x, .05), (x + .07, .05 + l)], .010, n=5); on([(x, .02), (x + .07, .02 - l)], .010, n=5)
        for k in range(7): on([(.42, 0), (.60, -.20 + .066 * k)], .011, n=5)
        for k in range(5): on([(-.05 + .05 * k, .24), (.0 + .055 * k, .33 - .02 * k)], .009, n=4)
@fam
def fernslab():
    with slab():
        for a0, l, x0 in ((8, .84, -.10), (-34, .62, .18)):
            with at(T(x0, 0, -.38), R(a0, 'Y')):
                on([(0, 0), (.02, l * .5), (0, l)], .014)
                for i in range(12): t = (i + 1) / 13; w = .24 * sin(pi * min(1, .25 + .72 * t)); [leafy([(0, -.004, l * t), (s * w * .5, -.014, l * t + w * .30), (s * w, -.006, l * t + w * .34)], .034, B.matte, (0, -1, 0)) for s in (-1, 1)]
@fam
def footslab():
    with slab():
        for a, l in ((-34, .34), (0, .42), (34, .34)):
            with at(T(0, 0, -.12), R(a, 'Y')): ball((0, .0, l * .52), (.075, .022, l * .50), B.clay, 16); ball((0, 0, l * 1.05), (.035, .02, .08), B.clay, 10)
        ball((0, 0, -.18), (.13, .022, .15), B.clay, 16)
@fam
def shellslab():
    with slab():
        for x, z, k, t in ((-.28, .12, 1., 10), (.24, .20, .85, -24), (.06, -.24, .92, 36)):
            with at(T(x, 0, z - .16 * k), R(t, 'Y'), S(k)):
                n = 9; V = [(0, -.02, 0)] + [(.26 * sin(a), -.02 - (.07 if i % 2 else .045), .34 * cos(a) * .95 + .0) for i, a in enumerate(np.linspace(-1.25, 1.25, 2 * n + 1))]; st.B.add(V, [(0, i + 1, i) for i in range(1, 2 * n + 1)], B.shell); V2 = [(x_, 0, z_) for x_, _, z_ in V[1:]]; m = len(V2); st.B.add(V[1:] + V2, [(i, i + 1, m + i + 1, m + i) for i in range(m - 1)], B.shell); ball((0, -.03, .0), (.07, .035, .04), B.shell, 10)
@fam
def bugslab():
    with slab():
        ball((0, 0, .18), (.055, .02, .06), B.matte, 12); ball((0, 0, .06), (.07, .025, .10), B.matte, 14); on([(0, -.04), (.01, -.20), (-.01, -.42)], .032)
        for s in (-1, 1): [leafy([(s * .04, -.004, z0), (s * .28, -.012, z0 + dz * .6), (s * .56, -.004, z0 + dz)], .085, B.wing, (0, -1, 0)) for z0, dz in ((.10, .16), (.04, -.06))]; on([(s * .02, .22), (s * .08, .32)], .008, n=4); [on([(s * .05, z), (s * .14, z - .10), (s * .16, z - .20)], .009, n=4) for z in (.06, .0)]
@fam
def sealily():
    with slab():
        on([(p[0], p[2]) for p in curve([(.16, 0, -.42), (-.02, 0, -.26), (-.06, 0, -.02)], 7)], .026); [ball((p[0], -.005, p[2]), (.040, .022, .012), B.clay, 8) for p in curve([(.16, 0, -.42), (-.02, 0, -.26), (-.06, 0, -.02)], 7)[::2]]; ball((-.06, -.01, .05), (.08, .035, .08), B.clay, 14)
        for a in (-62, -40, -20, 0, 20, 40, 62):
            q = math.radians(a); P = curve([(-.06, 0, .08), (-.06 + .22 * sin(q), 0, .08 + .20 * cos(q)), (-.06 + .30 * sin(q * .8), 0, .08 + .38 * cos(q * .8))], 5); on([(p[0], p[2]) for p in P], .015)
            for i in range(2, len(P), 2): [on([(P[i][0], P[i][2]), (P[i][0] + s * .035, P[i][2] + .045)], .006, n=4) for s in (-1, 1)]
@fam
def vertebra():
    foot(D.wood, .60, .46); tube([(0, .02, .08), (0, .02, .30)], .035, C['brassy'], 8)
    with at(T(0, 0, .56), R(90, 'X')): lathe([(.01, -.20), (.24, -.22), (.29, -.18), (.24, 0), (.29, .18), (.24, .22), (.20, .19), (.01, .17)], A.bark, 30, colf=lambda v: B.bark if v[2] > .165 and v[0] ** 2 + v[1] ** 2 < .042 else A.bark)
    ringy((0, 0, .90), .12, .055, A.bark, 18); prism([(-.05, .98), (.05, .98), (.07, 1.40), (-.03, 1.44)], .16, A.bark)
    for s in (-1, 1): tube(curve([(s * .14, 0, .88), (s * .38, .02, .96), (s * .60, .04, .90)], 4), [.075 - .003 * i for i in range(9)], A.bark, 10); ball((s * .62, .04, .895), (.06, .06, .07), B.bark, 10)
@fam
def longbone():
    foot(D.wood, 1.1, .40); [tube([(s * .36, 0, .08), (s * .36, 0, .34)], .03, C['brassy'], 8) for s in (-1, 1)]; P = [(-.62, 0, .46), (-.40, 0, .44), (0, 0, .42), (.40, 0, .45), (.62, 0, .47)]; tube(curve(P, 5), [.15 - .06 * sin(pi * i / 20) for i in range(21)], A.bark, 18)
    for s in (-1, 1): [ball((s * .68, y, .46 + z), (.14, .13, .14), B.bark, 18, .05, 4, 2) for y, z in ((-.10, .04), (.10, -.02))]
@fam
def dinoskull():
    foot(D.wood, .90, .46); tube([(.14, .02, .08), (.14, .02, .34)], .035, C['brassy'], 8); ball((.26, 0, .60), (.30, .20, .24), A.bark, 26); tube(curve([(.20, 0, .60), (-.24, 0, .58), (-.68, 0, .48)], 6), [(.17 - .0065 * i, .19 - .0075 * i) for i in range(13)], A.bark, 18); tube(curve([(.40, 0, .42), (.0, 0, .28), (-.56, 0, .26)], 6), [(.12 - .003 * i, .06) for i in range(13)], A.bark, 14)
    for s in (-1, 1):
        ball((.16, s * .165, .68), (.085, .05, .085), C['seed'], 16); ball((-.14, s * .125, .64), (.10, .03, .055), C['seed'], 12); ball((.42, s * .15, .56), (.07, .06, .11), C['seed'], 12); ball((-.60, s * .07, .52), (.04, .03, .03), C['seed'], 8); tube([(.04, s * .135, .755), (.26, s * .155, .775)], .045, A.bark, 8)
        for i in range(11): x = -.64 + .068 * i; y = s * (.055 + .009 * i); tube([(x, y, .47 - .004 * i + .02), (x + .012, y, .37 - .012 * (i % 2))], [.024, .003], B.soft, 6); i % 2 and tube([(x + .03, y, .30), (x + .035, y, .385)], [.02, .003], B.soft, 6)
@fam
def dinoegg():
    ball((0, 0, .06), (.66, .56, .12), D.rock, 22, .1, 4, 3)
    def f(k):
        def g(u, v): j = abs(((u * 8) % 1) - .5) * 2; t = pi - v * (pi - .86 - .26 * j * (.6 + .4 * sin(u * 25))); return (.36 * k * sin(t) * cos(u * 2 * pi), .36 * k * sin(t) * sin(u * 2 * pi), .50 * k * cos(t) + .56)
        return g
    grid(f(1), 48, 16, A.clay, True); grid(lambda u, v: f(.93)(1 - u, v), 48, 16, B.clay, True); ball((0, 0, .60), (.26, .26, .20), B.clay, 16)
    for x, y, a in ((.52, -.30, 20), (-.50, -.28, 70), (.34, -.46, 130)):
        with at(T(x, y, .15), R(a), R(14, 'X')): prism_flat([(-.12, -.06), (.05, -.10), (.13, .02), (.0, .10)], 0, .035, A.clay)
@fam
def wood():
    with at(R(-10, 'X'), T(0, 0, .56)):
        n = 40; r = lambda a: .50 * (1 + .05 * sin(3 * a + 1) + .03 * sin(7 * a)); P = [(r(a) * cos(a), r(a) * sin(a)) for a in np.linspace(0, 2 * pi, n, False)]; prism(P, .20, D.bark, None, False); prism([(x * .90, z * .90) for x, z in P], .225, A.gem)
        for k in (.76, .60, .46): tube([(r(a) * k * cos(a), -.114, r(a) * k * sin(a)) for a in np.linspace(0, 2 * pi, 33)], .011, B.gem, 5)
        ball((.03, -.105, .02), (.15, .02, .14), B.gem, 16); tube([(.05, -.12, .05), (.20, -.12, .22), (.36, -.12, .28)], .008, D.bark, 4)
    tube([(0, .34, 0), (0, .10, .60)], .035, C['walnut'], 6); [tube([(s * .26, -.10, .0), (s * .26, .06, .14)], .03, C['walnut'], 6) for s in (-1, 1)]
@fam
def fossilurchin():
    ball((0, .02, .10), (.58, .50, .14), D.rock, 22, .14, 3, 5); ball((0, 0, .22), (.44, .42, .30), A.clay, 32)
    for k in range(5):
        a = -pi / 2 + 2 * pi * k / 5
        for i in range(9): t = .10 + .105 * i; x, y, z = .44 * sin(t * 1.5) * cos(a), .42 * sin(t * 1.5) * sin(a), .30 * cos(t * 1.5); s = Vector((-sin(a), cos(a), 0)) * (.022 + .035 * sin(pi * min(1, t))); [ball((x + e * s.x, y + e * s.y, .22 + z + .004), (.026, .026, .018), B.clay, 7) for e in (-1, 1)]
    ball((0, 0, .53), (.05, .05, .025), B.clay, 10)

# ------------------------------------------------------------------ rocks
re('crystals', st.crystals, 'gem:A gem2:B rock:C'); re('rosetta', J.desertrose, 'drose:A drose2:B'); 
def bed(col=None, r=(.60, .46, .22), sd=2): ball((0, 0, .12), r, D.rock if col is None else col, 22, .2, 2.4, sd, smooth=False)
@fam
def columns():
    bed()
    for x, y, h, r, tx, ty in ((0, .04, .86, .20, 2, -2), (-.30, -.04, .62, .15, 0, -14), (.30, .0, .70, .16, -2, 14), (.06, -.26, .46, .13, 14, 4), (-.18, .22, .58, .13, -10, -8), (.46, -.20, .36, .10, 12, 24), (-.46, -.20, .34, .10, 12, -26)):
        with at(T(x, y, .16), R(ty, 'Y'), R(tx, 'X')): V = [(r * cos(k * pi / 3), r * sin(k * pi / 3), z) for z in (0, h) for k in range(6)] + [(r * .86 * cos(k * pi / 3), r * .86 * sin(k * pi / 3), h + .03) for k in range(6)]; st.B.add(V, [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)] + [(6 + k, 6 + (k + 1) % 6, 12 + (k + 1) % 6, 12 + k) for k in range(6)] + [tuple(range(12, 18))], np.array([A.gem] * 6 + [B.gem] * 7), None, False)
@fam
def cubes():
    bed(sd=5); r = rnd(11)
    for x, y, z, s in ((0, .02, .42, .44), (-.32, -.06, .32, .30), (.34, .0, .36, .34), (.10, -.30, .24, .24), (-.16, .10, .66, .22), (.22, .12, .66, .20), (-.12, -.34, .18, .16), (.48, -.22, .18, .16)):
        with at(T(x, y, z), R(r.uniform(-50, 50)), R(r.uniform(-14, 14), 'X'), R(r.uniform(-14, 14), 'Y')): h = s / 2; st.B.add([(i * h, j * h, k * h) for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)], np.array([A.shiny, B.shiny, A.shiny, A.shiny, B.shiny, B.shiny]), None, False)
@fam
def needles():
    bed(); n = 90
    for i in range(n):
        z = 1 - .92 * (i + .5) / n; r = math.sqrt(1 - z * z); a = i * 2.39996; d = Vector((r * cos(a), r * sin(a), z)); l = .62 + .22 * sin(i * 1.7); p = Vector((0, 0, .18)); e = p + d * l; tube([p, p + d * l * .72], .022, A.gem, 5); tube([p + d * l * .70, e], [.022, .004], B.gem, 5)
@fam
def bubbles():
    bed(); r = rnd(5)
    for i in range(26): t = i / 26; a = i * 2.39996; q = .46 * math.sqrt(t); s = .23 - .10 * t + r.uniform(-.02, .02); z = .28 + .30 * (1 - t); ball((q * cos(a) * 1.1, q * sin(a) * .85, z), s, A.shiny, 18); ball((q * cos(a) * 1.1 - s * .30, q * sin(a) * .85 - s * .52, z + s * .62), (s * .42, s * .36, s * .34), B.shiny, 10)
@fam
def lump():
    ball((0, 0, .40), (.58, .46, .42), A.rock, 26, .22, 2.3, 8, smooth=False)
    for i in range(3): a = .6 + i * 2.0; tube([Vector((.52 * cos(a + t * .9), .41 * sin(a + t * .9), .40 + .22 * sin(t * 2.2 + i))) for t in np.linspace(-.8, .8, 9)], .075, B.rock, 7)
    r = rnd(9)
    for i in range(24): z = r.uniform(-.5, .9); a = r.uniform(0, 6.28); q = math.sqrt(1 - z * z); ball((.56 * q * cos(a), .45 * q * sin(a), .40 + .41 * z), r.uniform(.03, .055), D.gem, 6, smooth=False)
@fam
def nugget():
    bed(r=(.56, .44, .30), sd=9)
    for x, y, z, s in ((-.10, -.20, .42, .26), (.20, -.10, .50, .24), (.02, .06, .62, .22), (-.30, -.02, .44, .18), (.36, -.26, .26, .16), (-.22, -.36, .22, .13)): ball((x, y, z), (s, s * .85, s * .8), A.shiny, 20, .16, 4, int(s * 100)); ball((x + s * .4, y - s * .4, z - s * .35), s * .55, B.shiny, 12, .2, 5, 3)
@fam
def pebble():
    ball((0, 0, .30), (.62, .44, .30), A.stone, 34, .05, 1.6, 3)
    for d, w in ((-.36, .040), (.22, .020)): tube([(.62 * (d + .10 * cos(t)), .432 * math.sqrt(1 - (d + .10 * cos(t)) ** 2) * cos(t), .30 + .292 * math.sqrt(1 - (d + .10 * cos(t)) ** 2) * sin(t)) for t in np.linspace(0, 2 * pi, 41)], w, B.stone, 8)
@fam
def geode():
    with at(T(0, 0, .52), R(78, 'X')):
        for r0, r1, z, col in ((.60, .54, 0, D.rock), (.55, .48, .01, B.gem), (.49, .42, .02, C['linen']), (.43, .36, .0, B.gem)):
            n = 44; k = lambda a: 1 + .05 * sin(3 * a) + .03 * sin(5 * a + 1); V = [(q * k(a) * cos(a), q * k(a) * sin(a), z) for q in (r0, r1) for a in np.linspace(0, 2 * pi, n, False)]; st.B.add(V, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], col)
        n = 44; k = lambda a: 1 + .05 * sin(3 * a) + .03 * sin(5 * a + 1); V = []
        for j, (q, z) in enumerate(((.60, 0), (.58, -.16), (.46, -.34), (.24, -.44), (.02, -.46))): V += [(q * k(a) * cos(a), q * k(a) * sin(a), z) for a in np.linspace(0, 2 * pi, n, False)]
        st.B.add(V, [(j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n) for j in range(4) for i in range(n)], D.rock)
        lathe([(.40, -.02), (.34, -.14), (.18, -.22), (.01, -.24)][::-1], A.gem, 24); r = rnd(2)
        for i in range(60): t = math.sqrt((i + .5) / 60); a = i * 2.39996; p = (.37 * t * cos(a), .37 * t * sin(a)); crystal(p[0], p[1], r.uniform(.12, .20), r.uniform(.03, .05), -50 * t * sin(a) * -1, -50 * t * cos(a), A.gem, A.gem, z=-.22 + .17 * t * t)
@fam
def agate():
    with at(R(-10, 'X'), T(0, 0, .52)):
        n = 40; k = lambda a: .52 * (1 + .07 * sin(2 * a + .6) + .04 * sin(5 * a)); P = lambda s: [(k(a) * s * cos(a) * 1.12, k(a) * s * sin(a) * .92) for a in np.linspace(0, 2 * pi, n, False)]; prism(P(1), .12, D.rock); prism(P(.93), .135, A.gem)
        for i, s in enumerate((.80, .68, .56, .44)): prism(P(s), .145 + .010 * i, B.gem if i % 2 == 0 else A.gem)
    tube([(0, .30, 0), (0, .06, .55)], .03, C['walnut'], 6); [tube([(s * .24, -.08, .0), (s * .24, .05, .13)], .028, C['walnut'], 6) for s in (-1, 1)]
@fam
def layers():
    r = rnd(6); z = 0
    for i, (h, c) in enumerate(((.14, A), (.07, B), (.12, D), (.05, A), (.13, B), (.06, D), (.12, A), (.05, B), (.08, D))):
        w = .56 - .022 * i; n = 16; P = [(w * (1 + r.uniform(-.06, .06)) * cos(a), w * .74 * (1 + r.uniform(-.06, .06)) * sin(a)) for a in np.linspace(0, 2 * pi, n, False)]; prism_flat([(x + .015 * i, y) for x, y in P], z, h, c.rock); z += h
@fam
def shard():
    V = [(-.40, -.20, 0), (.36, -.24, 0), (.46, .16, 0), (-.30, .24, 0), (-.34, -.10, .62), (.18, -.22, .70), (.40, .06, .46), (-.12, .16, .84), (.02, -.04, 1.22)]; F = [(3, 2, 1, 0), (0, 1, 5, 4), (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7), (4, 5, 8), (5, 6, 8), (6, 7, 8), (7, 4, 8)]
    st.B.add(V, F, A.gem, None, False); E = {tuple(sorted((f[i], f[(i + 1) % len(f)]))) for f in F for i in range(len(f))}; [tube([V[a], V[b]], .014, B.gem, 5) for a, b in E]
@fam
def gem():
    lathe([(.30, 0), (.34, 0), (.34, .06), (.26, .10), (.22, .10)], D.shiny, 28); n = 8
    for k in range(4): t = k * pi / 2 + pi / 4; tube(curve([(.28 * cos(t), .28 * sin(t), .08), (.30 * cos(t), .30 * sin(t), .28), (.44 * cos(t), .44 * sin(t), .56), (.47 * cos(t), .47 * sin(t), .68)], 4), .028, D.shiny, 8)
    with at(T(0, 0, .10), R(-16, 'X'), R(180 / n)):
        P = [(.012, 0), (.30, .30), (.50, .50), (.50, .56), (.40, .70), (.26, .77)]; V = [(r * cos((k + (.5 if j % 2 else 0)) * 2 * pi / n), r * sin((k + (.5 if j % 2 else 0)) * 2 * pi / n), z) for j, (r, z) in enumerate(P) for k in range(n)]; F = []; col = []
        for j in range(len(P) - 1):
            for k in range(n):
                k1 = (k + 1) % n; q0, q1 = j * n, j * n + n; tri = [(q0 + k, q0 + k1, q1 + k), (q0 + k1, q1 + k1, q1 + k)] if j % 2 == 0 else [(q0 + k, q0 + k1, q1 + k1), (q0 + k, q1 + k1, q1 + k)]
                for h, f in enumerate(tri): F.append(f); col.append(B.gem if (h + j + k) % 3 == 0 else A.gem)
        F.append(tuple(range(5 * n, 6 * n))); col.append(B.gem); st.B.add(V, F, np.array(col), None, False)
@fam
def sphere(): lathe([(.30, 0), (.34, .03), (.30, .10), (.20, .13), (.24, .18), (.18, .16), (.01, .14)], D.shiny, 30); ball((0, 0, .56), .44, A.shiny, 40)

# ------------------------------------------------------------------ artifacts
def vessel(prof, a, b, c, lo, hi, rim, n=36, **k): lathe(prof, a, n, colf=lambda v: c if v[2] > rim else b if lo < v[2] < hi else a, **k)
@fam
def pot(): vessel([(.01, .02), (.2, 0), (.22, .05), (.2, .09), (.34, .26), (.42, .40), (.47, .52), (.475, .60), (.47, .70), (.44, .78), (.30, .92), (.19, 1.0), (.17, 1.14), (.25, 1.22), (.255, 1.26), (.19, 1.25), (.13, 1.12), (.12, 1.0)], A.clay, B.clay, D.clay, .52, .71, 1.13)
@fam
def amphora():
    vessel([(.01, 0), (.12, 0), (.14, .04), (.08, .08), (.16, .26), (.28, .50), (.34, .72), (.34, .84), (.32, .94), (.22, 1.06), (.11, 1.14), (.10, 1.34), (.17, 1.38), (.17, 1.42), (.10, 1.42), (.08, 1.20)], A.clay, B.clay, A.clay, .70, .95, 9)
    for s in (-1, 1): tube(curve([(s * .10, 0, 1.30), (s * .28, 0, 1.32), (s * .36, 0, 1.12), (s * .29, 0, .94)], 6), .036, D.clay, 10)
@fam
def bowl():
    with at(R(16, 'X'), T(0, 0, .02)): lathe([(.01, 0), (.18, 0), (.18, .05), (.36, .14), (.52, .32), (.57, .50)], A.clay, 40); lathe([(.54, .50), (.49, .33), (.33, .17), (.01, .09)], B.clay, 40); flat((0, 0, .50), .555, .024, D.clay, 40, 8)
@fam
def coin():
    with at(T(0, 0, .52), R(90, 'X')):
        lathe([(.01, -.045), (.50, -.045), (.52, -.03), (.52, .03), (.50, .045), (.44, .045), (.43, .025), (.01, .025)], A.shiny, 48, colf=lambda v: D.shiny if v[0] ** 2 + v[1] ** 2 > .19 else A.shiny); [ball((.475 * cos(a), .475 * sin(a), .045), .014, D.shiny, 6) for a in np.linspace(0, 2 * pi, 30, False)]
        ball((0, .06, .02), (.17, .20, .05), B.shiny, 20); ball((-.16, .03, .02), (.06, .045, .04), B.shiny, 12); ball((.02, -.2, .02), (.2, .09, .04), B.shiny, 16); [tube([(.16 * cos(a), .08 + .18 * sin(a), .03), (.27 * cos(a), .08 + .30 * sin(a), .03)], [.026, .008], B.shiny, 6) for a in (.52, 1.08, 1.64, 2.2, 2.76)]
re('lamp', J.oillamp, 'lampc:A lampc2:B black:C'); re('figurine', J.jade, 'jade:A jade2:B gold:C'); re('ring', J.ring, 'ringm:A ruby:B')
@fam
def mask_():
    with at(R(-8, 'X'), T(0, 0, .66)):
        ball((0, 0, 0), (.40, .20, .54), A.wood, 36); ball((0, -.19, -.02), (.055, .09, .17), A.wood, 16); ball((0, -.215, -.12), (.085, .06, .05), A.wood, 14); prism([(-.42, .30), (.42, .30), (.34, .52), (.14, .56), (0, .78), (-.14, .56), (-.34, .52)], .14, B.wood); [ball((x, -.09, .42), .045, B.wood, 10) for x in (-.26, -.13, 0, .13, .26)]
        for s in (-1, 1): ball((s * .155, -.172, .08), (.10, .035, .05), D.matte, 16); tube(curve([(s * .05, -.205, .16), (s * .16, -.205, .22), (s * .28, -.15, .16)]), .024, B.wood, 8); [tube([(s * .20, -.17 + .03 * k, -.10 - .07 * k), (s * .32, -.11 + .03 * k, -.08 - .07 * k)], .018, B.wood, 6) for k in range(3)]; ball((s * .40, .02, -.05), (.06, .06, .12), B.wood, 12)
        ball((0, -.165, -.30), (.15, .045, .055), D.matte, 16)
    tube([(0, .34, 0), (0, .10, .60)], .03, C['walnut'], 6)
@fam
def beast():
    foot(D.stone, 1.0, .50, .10); tube([(-.40, 0, .56), (-.10, 0, .52), (.22, 0, .54), (.40, 0, .52)], [.16, .20, .21, .17], A.clay, 20); ball((.42, 0, .52), (.14, .17, .17), A.clay, 16); tube(curve([(-.40, 0, .60), (-.54, 0, .74), (-.60, 0, .84)], 4), .11, A.clay, 14); ball((-.66, 0, .86), (.18, .11, .115), A.clay, 20); tube(curve([(.54, 0, .56), (.66, 0, .44), (.62, 0, .26)], 4), .028, B.clay, 8)
    for s in (-1, 1): [tube([(x, s * .12, .46), (x + d, s * .13, .10)], [.075, .06], A.clay, 12) for x, d in ((-.36, -.02), (.36, .03))]; tube(curve([(-.58, s * .07, .95), (-.52, s * .18, 1.06), (-.62, s * .22, 1.16)], 4), [.035 - .003 * i for i in range(9)], B.clay, 8); ball((-.74, s * .085, .90), .02, C['black'], 8)
    [tube([(x, .0 + r * cos(a), .53 + r * sin(a)) for a in np.linspace(0, 2 * pi, 17)], .020, B.clay, 6) for x, r in ((-.22, .19), (.0, .21), (.20, .22))]
def onstand(col=None): foot(D.wood if col is None else col, .52, .30); tube([(0, .05, .08), (0, .05, .30)], .025, C['brassy'], 8); [tube(curve([(0, .05, .28), (s * .09, .0, .32), (s * .10, -.09, .38)], 4), .018, C['brassy'], 6) for s in (-1, 1)]
def chipped(P, y, col, edge, sd=1):
    n = len(P); cx = sum(p[0] for p in P) / n; cz = sum(p[1] for p in P) / n; r = rnd(sd); V = [(x, 0, z) for x, z in P]; m1 = [(cx + (x - cx) * .55 + r.uniform(-.03, .03), y, cz + (z - cz) * .62) for x, z in P]; m2 = [(x, -q, z) for x, q, z in m1]
    for M, f in ((m1, 1), (m2, -1)): st.B.add(V + M, [((i + 1) % n, i, n + i, n + (i + 1) % n)[::-f] for i in range(n)] + [tuple(range(n, 2 * n))[::-f]], np.array([edge if i % 2 else col for i in range(n)] + [col]), None, False)
@fam
def arrowhead(): onstand(); P = [(0, 1.28), (.12, 1.06), (.20, .84), (.27, .62), (.32, .46), (.14, .46), (.11, .30), (-.11, .30), (-.14, .46), (-.32, .46), (-.27, .62), (-.20, .84), (-.12, 1.06)]; chipped(P[::-1], -.10, A.gem, B.gem)
@fam
def axe():
    foot(C['walnut'], .8, .30)
    with at(T(.10, 0, .06), R(-10, 'Y')):
        tube(curve([(0, 0, 0), (.03, 0, .6), (0, 0, 1.36)], 5), .055, B.wood, 12); prism([(-.12, 1.02), (.14, 1.00), (.14, 1.24), (-.12, 1.24), (-.40, 1.40), (-.54, 1.12), (-.42, .82)][::-1], .12, A.stone); [flat((0, 0, z), .075, .024, D.cloth, 14, 6) for z in (.94, .985, 1.27, 1.31)]; tube([(-.08, -.075, .98), (.09, -.075, 1.28)], .024, D.cloth, 6); tube([(.09, -.075, .98), (-.08, -.075, 1.28)], .024, D.cloth, 6)
@fam
def dagger():
    foot(C['walnut'], .9, .32); [tube([(s * .34, 0, .06), (s * .34, 0, .32)], .024, C['brassy'], 8) for s in (-1, 1)]
    with at(T(0, 0, .38), R(90, 'Y')): V = [(0, -.10, -.80), (.10, 0, -.62), (0, -.0, 0)]; st.B.add([(0, 0, -.84), (.10, 0, -.62), (.12, 0, .04), (-.12, 0, .04), (-.10, 0, -.62), (0, -.035, -.60), (0, -.035, .04), (0, .035, -.60), (0, .035, .04)], [(0, 1, 5), (1, 2, 6, 5), (0, 5, 4), (4, 5, 6, 3), (0, 7, 1), (1, 7, 8, 2), (0, 4, 7), (4, 3, 8, 7)], A.shiny, None, False); box((0, 0, .07), (.42, .10, .07), D.shiny); tube([(0, 0, .10), (0, 0, .28), (0, 0, .46)], [.055, .068, .055], B.leather, 12); [flat((0, 0, z), .066, .012, D.shiny, 14, 5) for z in (.18, .28, .38)]; ball((0, 0, .52), .085, D.shiny, 16)
@fam
def helmet():
    foot(C['walnut'], .6, .5); tube([(0, .02, .08), (0, .02, .50)], .06, C['walnut'], 10); lathe([(.40, .40), (.42, .44), (.42, .62), (.38, .82), (.27, .98), (.12, 1.06), (.01, 1.08)], A.shiny, 34); flat((0, 0, .42), .415, .035, D.shiny, 34, 8); box((0, -.42, .34), (.075, .045, .34), A.shiny)
    for s in (-1, 1): box((s * .36, -.17, .28), (.045, .26, .30), A.shiny)
    P = [(.44 * cos(a), .62 + .62 * sin(a) * .98) for a in np.linspace(.35, pi - .1, 18)]; V = [(0, -x, z - .06) for x, z in P] + [(0, -x * 1.18, .62 + (z - .62) * 1.30) for x, z in P]; n = len(P)
    for e in (-1, 1): st.B.add([(e * .05, y, z) for _, y, z in V], [(i, i + 1, n + i + 1, n + i)[::e] for i in range(n - 1)], B.cloth)
    st.B.add([(e * .05, y, z) for e in (-1, 1) for _, y, z in V[n:]], [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], B.cloth)
def bustform(col=None): lathe([(.24, 0), (.24, .05), (.09, .10), (.08, .34), (.20, .44), (.30, .62), (.24, .84), (.11, .98), (.10, 1.10), (.01, 1.12)], C['felt'] if col is None else col, 28)
@fam
def necklace():
    bustform(D.cloth); n = 24
    for i in range(n): a = 2 * pi * i / n; k = (1 - sin(a)) / 2; r = .15 + .15 * k; ball((r * cos(a) * 1.02, r * sin(a) * 1.02 - .01, .96 - .30 * k ** 1.2), .042 + .012 * k, A.shiny, 12)
    with at(T(0, -.335, .56), R(8, 'X')): ball((0, 0, -.02), (.10, .04, .13), B.shiny, 18); ball((0, -.035, -.03), (.045, .02, .06), A.shiny, 10)
@fam
def tablet():
    onstand()
    with at(R(-8, 'X'), T(0, -.06, .72)):
        P = [(p[0], p[2]) for p in curve([(-.40, 0, -.44), (.0, 0, -.48), (.40, 0, -.44), (.45, 0, 0), (.40, 0, .46), (0, 0, .50), (-.40, 0, .46), (-.45, 0, 0), (-.40, 0, -.44)], 4)[:-1]]; prism(P, .15, A.clay); r = rnd(7)
        for j in range(9):
            x = -.35
            while x < .32: w = r.uniform(.03, .06); z = .36 - .088 * j; st.B.add([(x, -.082, z + .025), (x + w, -.082, z + .010), (x + w * .3, -.082, z - .03)], [(0, 2, 1)], B.clay, None, False); r.random() < .5 and tube([(x + .01, -.08, z), (x + w, -.08, z - .02)], .006, B.clay, 4); x += w + r.uniform(.012, .035)
@fam
def scarabseal():
    foot(D.wood, .8, 1.0, .10); ball((0, .12, .24), (.34, .44, .24), A.shiny, 30); ball((0, -.32, .24), (.29, .17, .19), A.shiny, 24); ball((0, -.48, .20), (.19, .12, .12), A.shiny, 18); tube(curve([(-.30, -.20, .32), (0, -.16, .46), (.30, -.20, .32)], 5), .016, B.shiny, 6); tube(curve([(0, -.16, .46), (0, .15, .485), (0, .52, .30)], 5), .014, B.shiny, 6)
    for s in (-1, 1): [tube(curve([(s * (.12 + .07 * k), -.14, .44 - .04 * k), (s * (.15 + .08 * k), .16, .45 - .06 * k), (s * (.08 + .06 * k), .46, .32 - .03 * k)], 4), .008, B.shiny, 4) for k in range(3)]; [tube(curve([(s * .26, y, .18), (s * .42, y + d, .17), (s * .38, y + 2.2 * d, .12)], 4), .035, B.shiny, 7) for y, d in ((-.34, -.08), (.05, .06), (.30, .10))]
@fam
def comb():
    onstand()
    with at(R(-6, 'X'), T(0, -.05, .34)): prism([(-.42, .42), (.42, .42), (.44, .66), (.24, .84), (0, .92), (-.24, .84), (-.44, .66)], .09, A.wood); [prism([(x - .017, .44), (x - .010, 0), (x + .010, 0), (x + .017, .44)], .07, A.wood) for x in np.linspace(-.38, .38, 15)]; ringy((0, -.05, .66), .11, .022, B.wood, 18, 6); ball((0, -.045, .66), (.05, .02, .05), B.wood, 10); [ringy((s * .27, -.05, .60), .065, .016, B.wood, 14, 5) for s in (-1, 1)]; tube([(-.40, -.05, .46), (.40, -.05, .46)], .014, B.wood, 5)
@fam
def idol():
    box((0, 0, .08), (.62, .56, .16), D.stone); prism([(-.25, .16), (.25, .16), (.27, .62), (.24, 1.18), (.16, 1.36), (-.16, 1.36), (-.24, 1.18), (-.27, .62)], .36, A.stone); prism([(-.255, 1.02), (.255, 1.02), (.22, 1.14), (-.22, 1.14)], .50, A.stone); prism([(-.06, 1.04), (.06, 1.04), (.09, .72), (-.09, .72)], .54, B.stone); box((0, -.19, .60), (.26, .05, .05), B.stone); box((0, -.19, .54), (.22, .04, .03), D.stone)
    for s in (-1, 1): ball((s * .14, -.18, .92), (.07, .03, .05), B.stone, 12); prism([(s * .27 - .035, .74), (s * .27 + .035, .74), (s * .27 + .035, 1.08), (s * .27 - .035, 1.08)], .20, B.stone)

# ------------------------------------------------------------------ history
re('watch', I.watch, 'brassy:A dial:B dialink:C'); re('key', J.oldkey, 'keym:A keym2:B'); re('medal', J.medal, 'medalg:A medalr:B medalw:C'); re('bell', J.shipbell, 'bellb:A bellp:B walnut:C'); re('typewriter', J.typewriter, 'enamel:A keycap:B paperw:C')
@fam
def key():
    with at(R(-10, 'Y')):
        tube([(-.16, 0, .30), (.62, 0, .30)], .048, A.shiny, 14); [turn((x, 0, .30), [(.01, 0), (.072, 0), (.072, .035), (.01, .035)], B.shiny, 16, R(90, 'Y')) for x in (-.14, -.04, .52)]; [ringy((-.40 + .13 * cos(a), 0, .30 + .13 * sin(a)), .13, .034, D.shiny, 18) for a in (pi / 2, 3.67, 5.76)]
        box((.50, 0, .16), (.15, .05, .24), A.shiny); box((.53, 0, .13), (.05, .06, .07), B.shiny); box((.36, 0, .19), (.08, .05, .18), A.shiny)
@fam
def badge():
    with at(R(-10, 'X'), T(0, 0, .52)):
        with at(R(90, 'X')): lathe([(.01, -.04), (.46, -.04), (.50, 0), (.46, .05), (.43, .035), (.01, .035)], A.shiny, 40, colf=lambda v: D.shiny if v[0] ** 2 + v[1] ** 2 > .185 else A.shiny); V = [(r * sin(k * pi / 5), r * cos(k * pi / 5), .045) for k in range(10) for r in ((.30 if k % 2 == 0 else .13),)] + [(0, 0, .085)]; st.B.add(V, [((k + 1) % 10, k, 10) for k in range(10)], B.shiny, None, False); lathe_ring2((0, 0, .04), .37, .012, mask('C', TEX['shiny']))
    tube([(0, .28, 0), (0, .06, .5)], .028, C['walnut'], 6)
re('bottle', I.bottle, 'bottle:A scroll:B cork:C')
@fam
def bottle(): lathe([(.01, 0), (.22, 0), (.26, .04), (.265, .10), (.265, .66), (.23, .80), (.11, .94), (.085, 1.0), (.085, 1.20), (.11, 1.22), (.11, 1.28), (.08, 1.28)], A.glass, 34); lathe([(.268, .22), (.272, .23), (.272, .56), (.268, .57)], B.matte, 34); lathe([(.08, 1.20), (.085, 1.40), (.07, 1.42), (.01, 1.42)], D.clay, 18)
@fam
def lantern():
    lathe([(.30, 0), (.32, .04), (.30, .14), (.22, .20), (.01, .20)], A.shiny, 30); lathe([(.16, .20), (.235, .34), (.25, .48), (.20, .66), (.14, .74)], B.glass, 28); lathe([(.20, .72), (.24, .76), (.18, .88), (.10, .96), (.08, 1.04), (.01, 1.05)], A.shiny, 28); ball((0, 0, .38), (.035, .035, .09), C['flame'], 10)
    for s in (-1, 1): tube(curve([(s * .28, 0, .10), (s * .36, 0, .46), (s * .22, 0, .80)], 6), .026, A.shiny, 8)
    [flat((0, 0, z), .256, .012, A.shiny, 26, 5) for z in (.40, .52)]; tube(curve([(-.24, 0, .80), (-.22, -.04, 1.14), (0, -.06, 1.30), (.22, -.04, 1.14), (.24, 0, .80)], 6), .020, D.shiny, 7)
@fam
def teacup():
    lathe([(.01, .02), (.20, .0), (.24, .03), (.44, .07), (.56, .13), (.55, .15), (.40, .10), (.01, .06)], A.shiny, 40, colf=lambda v: D.shiny if v[0] ** 2 + v[1] ** 2 > .27 else A.shiny); lathe([(.01, .08), (.15, .08), (.15, .12), (.25, .20), (.335, .36), (.36, .50), (.37, .60)], A.shiny, 38, colf=lambda v: B.shiny if .32 < v[2] < .50 else A.shiny); lathe([(.345, .60), (.33, .48), (.22, .24), (.01, .18)], A.shiny, 34); lathe([(.01, .515), (.33, .515)], C['bag'], 26); flat((0, 0, .60), .357, .016, D.shiny, 34, 6); tube(curve([(.34, 0, .52), (.52, 0, .54), (.52, 0, .34), (.28, 0, .26)], 6), .030, A.shiny, 9)
@fam
def teapot():
    lathe([(.01, 0), (.20, 0), (.22, .03), (.34, .14), (.44, .32), (.43, .50), (.32, .66), (.20, .72)], A.shiny, 38); lathe([(.22, .71), (.20, .76), (.10, .82), (.01, .83)], B.shiny, 28); ball((0, 0, .88), .055, D.shiny, 14); tube(curve([(-.36, 0, .28), (-.58, 0, .36), (-.66, 0, .60), (-.80, 0, .70)], 6), [.10 - .0032 * i for i in range(19)], B.shiny, 12); tube(curve([(.36, 0, .54), (.66, 0, .62), (.68, 0, .32), (.38, 0, .22)], 6), .036, A.shiny, 9); flat((0, 0, .70), .21, .016, D.shiny, 26, 6)
@fam
def cutlery():
    ball((0, 0, .06), (.66, .56, .10), D.cloth, 26); [ball((x, y, .07), .05, D.cloth, 8) for x, y in ((-.6, 0), (.6, 0), (0, -.5), (0, .5))]
    with at(T(0, 0, .17), R(32), R(4, 'Y')): tube([(-.04, .0, .02), (.34, 0, .0), (.66, 0, .02)], [.026, .032, .045], B.shiny, 9); tube([(-.30, 0, .03), (-.02, 0, .02)], .026, A.shiny, 9); ball((-.46, 0, .03), (.19, .12, .045), A.shiny, 18); ball((-.46, 0, .055), (.15, .09, .03), A.matte, 14)
    with at(T(0, 0, .23), R(148), R(4, 'Y')): tube([(-.04, .0, .02), (.34, 0, .0), (.66, 0, .02)], [.026, .032, .045], B.shiny, 9); tube([(-.28, 0, .03), (-.02, 0, .02)], .026, A.shiny, 9); ball((-.34, 0, .03), (.09, .10, .025), A.shiny, 14); [tube([(-.38, y, .03), (-.64, y, .06)], .016, A.shiny, 6) for y in (-.075, -.025, .025, .075)]
@fam
def book():
    with at(R(-12, 'X'), T(0, 0, .02)):
        box((0, 0, .56), (.74, .22, 1.02), D.matte); [box((.02, y, .56), (.84, .035, 1.12), A.leather) for y in (-.125, .125)]; tube([(-.39, 0, 0), (-.39, 0, 1.12)], .135, A.leather, 14); [box((x, -.147, z), (.16, .012, .16), B.shiny) for x in (.36, -.24) for z in (.08, 1.04)]; ringy((.05, -.147, .58), .17, .018, B.shiny, 22, 6); prism([(.05, .47), (.13, .58), (.05, .69), (-.03, .58)], .31, B.shiny); [tube([(-.39 + .14 * cos(a) , .14 * sin(a), z) for a in np.linspace(pi * .5, pi * 1.5, 9)], .018, B.shiny, 5) for z in (.24, .56, .88)]
    tube([(.10, .42, 0), (.10, .12, .70)], .03, C['walnut'], 6)
def framed(w, h, t=.09, rim=None):
    rim = D.wood if rim is None else rim
    for s in (-1, 1): box((s * (w / 2 + t / 2), 0, 0), (t, .11, h + 2 * t), rim); box((0, 0, s * (h / 2 + t / 2)), (w, .11, t), rim); box((s * (w / 2 + .012), -.045, 0), (.028, .06, h + .05), rim); box((0, -.045, s * (h / 2 + .012)), (w + .05, .06, .028), rim)
    box((0, .02, 0), (w, .05, h), A.matte)
def leg(h=.6): tube([(0, .40, 0), (0, .15, h * .92)], .028, C['walnut'], 6)
@fam
def stamp():
    with at(R(-10, 'X'), T(0, 0, .58)):
        framed(.92, 1.0, .07); box((0, .045, 0), (.92, .02, 1.0), C['linen']); [ball((x, -.012, z), (.022, .012, .022), C['linen'], 7) for x in (-.44, .44) for z in np.linspace(-.46, .46, 12)]; [ball((x, -.012, z), (.022, .012, .022), C['linen'], 7) for z in (-.48, .48) for x in np.linspace(-.40, .40, 11)]
    leg()
@fam
def toycar():
    prism([(-.66, .18), (.66, .18), (.68, .38), (.58, .46), (.30, .48), (.18, .70), (-.22, .70), (-.36, .48), (-.62, .44), (-.70, .32)], .52, A.shiny); prism([(-.30, .49), (.25, .49), (.155, .67), (-.20, .67)], .54, B.shiny); box((-.02, 0, .71), (.42, .48, .035), B.shiny); [box((s * .69, 0, .24), (.05, .56, .07), C['steel']) for s in (-1, 1)]; [ball((-.66, y, .36), (.05, .06, .06), C['lampy'], 10) for y in (-.18, .18)]
    for x in (-.40, .42):
        for s in (-1, 1): turn((x, s * .27, .17), [(.01, -.05), (.16, -.05), (.17, 0), (.16, .05), (.01, .05)], D.matte, 24, R(90, 'X')); turn((x, s * .32, .17), [(.01, -.01), (.07, -.01), (.07, .01), (.01, .015)], C['steel'], 14, R(90, 'X'))
@fam
def horseshoe():
    with at(R(-10, 'X'), T(0, 0, .60)):
        prism([(-.56, -.58), (.56, -.58), (.56, .58), (-.56, .58)], .07, D.wood); P = curve([(-.24, 0, -.42), (-.38, 0, -.10), (-.34, 0, .24), (0, 0, .42), (.34, 0, .24), (.38, 0, -.10), (.24, 0, -.42)], 6); tube([(p[0], -.07, p[2]) for p in P], [(.10, .035)] * len(P), A.shiny, 12, up=(0, 1, 0)); [ball((P[i][0], -.11, P[i][2]), (.026, .014, .026), B.shiny, 8) for i in (5, 9, 13, 23, 27, 31)]
    leg()
@fam
def telephone():
    prism([(-.46, .06), (.46, .06), (.40, .18), (.24, .46), (.20, .56), (-.20, .56), (-.24, .46), (-.40, .18)], .52, A.shiny); [ball((x, y, .04), .055, D.matte, 10) for x in (-.36, .36) for y in (-.18, .18)]
    with at(T(0, -.27, .32), R(74, 'X')): lathe([(.01, -.02), (.21, -.02), (.21, .03), (.01, .035)], B.shiny, 30); [ball((.145 * cos(a), .145 * sin(a), .035), (.030, .030, .012), D.matte, 10) for a in np.linspace(.6, 5.6, 10)]; ball((0, 0, .04), (.07, .07, .02), A.shiny, 14)
    for s in (-1, 1): tube([(s * .14, 0, .54), (s * .16, 0, .68)], .035, A.shiny, 8); ball((s * .46, 0, .68), (.13, .13, .10), A.shiny, 18); turn((s * .46, 0, .58), [(.01, 0), (.10, 0), (.12, .06), (.01, .06)], D.matte, 18)
    tube(curve([(-.46, 0, .74), (-.2, 0, .82), (.2, 0, .82), (.46, 0, .74)], 5), .065, A.shiny, 12); P = [(.52 + .05 * cos(t * 9) + .10 * t, .05 * sin(t * 9) + .10, .56 - .13 * t) for t in np.linspace(0, 4, 70)]; tube(P, .014, D.matte, 5)
@fam
def camera():
    box((0, .10, .44), (.86, .16, .80), A.leather); box((0, -.02, .03), (.80, .62, .05), A.leather)
    for i in range(7): w = .56 - .035 * i; y = .0 - .062 * i; [box((0, y - .014 * j, .46), (w - .05 * j, .034, (w - .05 * j) * .98), B.leather) for j in (0, 1)]
    box((0, -.46, .44), (.44, .05, .50), D.shiny); turn((0, -.48, .46), [(.01, 0), (.15, 0), (.16, .10), (.12, .12), (.01, .08)], D.shiny, 26, R(90, 'X')); ball((0, -.57, .46), (.10, .03, .10), C['black'], 16); box((.22, .10, .88), (.20, .13, .08), D.shiny); tube(curve([(-.36, .10, .84), (-.2, .10, .98), (.04, .10, .98), (.14, .10, .84)], 5), .022, A.leather, 7)
@fam
def radio():
    prism([(-.52, .02), (.52, .02), (.52, .62), (.42, .84), (.22, .96), (-.22, .96), (-.42, .84), (-.52, .62)], .40, A.wood); prism([(-.38, .40), (.38, .40), (.38, .62), (.30, .76), (.16, .85), (-.16, .85), (-.30, .76), (-.38, .62)], .415, B.cloth); [box((x, -.215, .62), (.022, .02, .46 - abs(x) * .55), A.wood) for x in (-.24, -.12, 0, .12, .24)]; box((0, -.21, .28), (.44, .03, .12), D.shiny); box((.06, -.23, .28), (.012, .012, .10), C['redb']); [turn((x, -.20, .14), [(.01, 0), (.065, 0), (.06, .06), (.01, .07)], D.shiny, 16, R(90, 'X')) for x in (-.34, 0, .34)]
@fam
def clock():
    box((0, 0, .05), (1.0, .42, .10), A.wood); prism([(-.42, .10), (.42, .10), (.34, .30), (.36, .74), (.20, .96), (0, 1.02), (-.20, .96), (-.36, .74), (-.34, .30)], .32, A.wood)
    with at(T(0, -.165, .60), R(90, 'X')):
        lathe([(.01, 0), (.27, 0), (.27, .02), (.01, .025)], B.matte, 34); lathe_ring2((0, 0, .02), .275, .025, mask('C', TEX['shiny'])); [tube([(.20 * sin(a), .20 * cos(a), .028), (.24 * sin(a), .24 * cos(a), .028)], .010, D.shiny, 5) for a in np.linspace(0, 2 * pi, 12, False)]; tube([(0, 0, .035), (-.10, .10, .035)], .013, D.shiny, 5); tube([(0, 0, .04), (.09, .18, .04)], .009, D.shiny, 5)
    [ball((x, y, .02), .05, D.shiny, 10) for x in (-.42, .42) for y in (-.14, .14)]
@fam
def hat():
    lathe([(.01, .04), (.34, .02), (.58, .05), (.64, .10), (.60, .11), (.36, .10), (.34, .16), (.32, .44), (.28, .54), (.16, .55), (.01, .50)], A.cloth, 40, colf=lambda v: B.cloth if .13 < v[2] < .27 and v[0] ** 2 + v[1] ** 2 < .14 else A.cloth); leafy([(.30, -.14, .20), (.40, -.10, .46), (.36, .02, .80)], .08, D.wing, (0, -1, 0)); tube(curve([(.30, -.14, .18), (.40, -.10, .46), (.36, .02, .80)], 4), .010, C['linen'], 4)
@fam
def spectacles():
    ball((0, .04, .05), (.70, .44, .09), D.cloth, 24)
    for s in (-1, 1): ringy((s * .27, -.20, .34), .20, .024, A.shiny, 26, 8); turn((s * .27, -.20, .34), [(.01, -.012), (.19, -.012), (.19, .012), (.01, .016)], B.glass, 26, R(90, 'X')); tube(curve([(s * .47, -.20, .38), (s * .50, .06, .36), (s * .48, .34, .28), (s * .46, .42, .14)], 5), .020, A.shiny, 7)
    tube(curve([(-.09, -.21, .40), (0, -.23, .46), (.09, -.21, .40)], 5), .022, A.shiny, 7)
@fam
def tin(): lathe([(.01, 0), (.40, 0), (.42, .02), (.42, .62), (.01, .62)], A.shiny, 40, colf=lambda v: B.shiny if .16 < v[2] < .46 else A.shiny); lathe([(.44, .56), (.45, .58), (.45, .70), (.42, .73), (.01, .75)], D.shiny, 40); [flat((0, 0, z), .424, .012, D.shiny, 36, 5) for z in (.15, .47)]; ball((0, 0, .77), (.07, .07, .035), D.shiny, 14)

# ------------------------------------------------------------------ art
@fam
def painting():
    with at(R(-8, 'X'), T(0, 0, .56)): framed(1.24, .84, .12, D.shiny)
    leg()
@fam
def portrait():
    with at(R(-8, 'X'), T(0, 0, .72)): framed(.86, 1.14, .11, D.shiny)
    leg(.7)
@fam
def roundpicture():
    with at(R(-8, 'X'), T(0, 0, .62)):
        with at(R(90, 'X')): lathe([(.01, -.02), (.49, -.02), (.49, .024), (.485, .026), (.01, .026)], A.matte, 44); lathe([(.48, -.04), (.60, -.04), (.61, .02), (.56, .07), (.50, .05), (.48, .015)], D.shiny, 44)
    leg(.6)
@fam
def tile():
    with at(R(-10, 'X'), T(0, 0, .56)): box((0, .01, 0), (1.02, .09, 1.02), D.clay); box((0, -.02, 0), (.92, .09, .92), A.shiny)
    leg(); [tube([(s * .30, -.10, 0), (s * .30, .06, .10)], .03, C['walnut'], 6) for s in (-1, 1)]
re('bust', J.bust, 'marble:A marble2:C')
@fam
def statue():
    box((0, 0, .07), (.62, .56, .14), D.stone); lathe([(.24, .14), (.22, .40), (.16, .72), (.19, .92), (.17, 1.04), (.07, 1.10), (.06, 1.16)], A.stone, 28); [tube(curve([(.23 * cos(a), .23 * sin(a), .14), (.21 * cos(a + .15), .21 * sin(a + .15), .42), (.15 * cos(a + .3), .15 * sin(a + .3), .74), (.17 * cos(a + .1), .17 * sin(a + .1), .98)], 4), .022, B.stone, 6) for a in np.linspace(0, 2 * pi, 12, False)]
    ball((0, -.01, 1.26), (.105, .115, .135), A.stone, 24); ball((0, .04, 1.30), (.12, .12, .12), B.stone, 18, .1, 8, 3); ball((0, .15, 1.28), .06, B.stone, 12); tube([(0, -.115, 1.27), (0, -.145, 1.235)], .016, A.stone, 6); tube(curve([(.17, 0, 1.0), (.28, -.10, .82), (.12, -.24, .84)], 5), .048, A.stone, 10); tube(curve([(-.17, 0, 1.0), (-.30, -.06, 1.12), (-.30, -.16, 1.34)], 5), .046, A.stone, 10); ball((-.30, -.18, 1.40), .06, A.stone, 12); ball((-.30, -.20, 1.48), (.10, .10, .05), B.stone, 14)
@fam
def animalstatue():
    box((0, 0, .06), (1.16, .46, .12), D.stone); tube(curve([(-.34, 0, .66), (0, 0, .62), (.36, 0, .68)], 5), [.17, .175, .18, .175, .17, .165, .17, .175, .18, .185, .16], A.stone, 20); ball((.38, 0, .66), (.15, .17, .18), A.stone, 18); tube(curve([(-.36, 0, .70), (-.52, 0, .94), (-.58, 0, 1.16)], 5), [.16 - .006 * i for i in range(11)], A.stone, 16)
    with at(T(-.64, 0, 1.18), R(-38, 'Y')): ball((-.06, 0, 0), (.21, .085, .10), A.stone, 20); [tube([(.08, s * .05, .08), (.12, s * .06, .20)], [.035, .005], A.stone, 7) for s in (-1, 1)]; [ball((-.06, s * .078, .035), .018, C['black'], 7) for s in (-1, 1)]
    P = curve([(-.56, 0, 1.32), (-.42, 0, 1.12), (-.30, 0, .88)], 5); [ball((p[0], 0, p[2]), (.07, .045, .085), B.stone, 10) for p in P]; tube(curve([(.50, 0, .74), (.68, 0, .66), (.66, 0, .34)], 5), [.05, .06, .065, .07, .07, .065, .06, .05, .04, .03, .01], B.stone, 9)
    for s in (-1, 1): [tube(curve([(x, s * .10, .60), (x + d, s * .11, .36), (x + e, s * .11, .12)], 4), [.075 - .004 * i for i in range(9)], A.stone, 10) for x, d, e in ((-.34, -.04 - .10 * (s > 0), -.02 - .16 * (s > 0)), (.36, .06, .02))]
@fam
def vase(): vessel([(.01, 0), (.17, 0), (.18, .03), (.22, .16), (.33, .40), (.38, .60), (.36, .80), (.24, .98), (.13, 1.10), (.11, 1.24), (.20, 1.38), (.18, 1.38), (.09, 1.22), (.09, 1.10)], A.shiny, B.shiny, D.shiny, .46, .78, 1.30, 40)
@fam
def plate():
    with at(T(0, 0, .56), R(78, 'X')): lathe([(.01, .0), (.30, .0), (.36, .03), (.52, .07), (.52, .09), (.36, .055), (.30, .03), (.01, .03)], A.shiny, 44, colf=lambda v: B.shiny if .148 < v[0] ** 2 + v[1] ** 2 < .225 else A.shiny); flat((0, 0, .082), .52, .015, D.shiny, 44, 6); [ball((.40 * cos(a), .40 * sin(a), .066), (.028, .028, .010), A.shiny, 8) for a in np.linspace(0, 2 * pi, 12, False)]
    foot(C['walnut'], .5, .34, .05); leg(.5); [tube([(s * .16, -.12, .03), (s * .16, .0, .12)], .025, C['walnut'], 6) for s in (-1, 1)]
@fam
def carving():
    with at(R(-8, 'X'), T(0, 0, .60)):
        framed(.92, .96, .08); box((0, -.005, 0), (.92, .04, .96), A.wood); tube(curve([(0, -.03, -.44), (.10, -.035, -.20), (-.08, -.035, .06), (.04, -.035, .30)], 6), .028, B.wood, 8)
        for i, (x, z, d) in enumerate(((.06, -.30, 1), (.08, -.14, -1), (-.02, .0, 1), (-.06, .12, -1), (.02, .24, 1))): leafy([(x, -.03, z), (x + d * .18, -.06, z + .10), (x + d * .34, -.03, z + .06)], .075, B.wood, (0, -1, 0))
        ball((.04, -.035, .34), (.075, .04, .075), B.wood, 14); [ball((.04 + .10 * cos(a), -.035, .34 + .10 * sin(a)), (.045, .025, .045), B.wood, 9) for a in np.linspace(0, 2 * pi, 7, False)]
    leg()
@fam
def carpet():
    [tube([(s * .56, .02, 0), (s * .56, .02, 1.36)], .03, C['walnut'], 8) for s in (-1, 1)]; [box((s * .56, .02, .03), (.10, .40, .06), C['walnut']) for s in (-1, 1)]; tube([(-.62, .0, 1.34), (.62, .0, 1.34)], .04, C['walnut'], 10)
    f = lambda k, y0: lambda u, v: ((u - .5) * .96 * k, y0 - .05 - .025 * sin(v * 9) , .66 + (v - .5) * 1.20 * (1 - (1 - k) * .7)); grid(f(1, 0), 9, 18, B.cloth, thick=(0, .02, 0)); grid(f(.84, -.006), 9, 18, A.cloth)
    with at(T(0, -.10, .66)): [prism([(0, -d), (d * .75, 0), (0, d), (-d * .75, 0)], .03 + .012 * i, c) for i, (d, c) in enumerate(((.34, B.cloth), (.25, D.cloth), (.15, A.cloth)))]
    [tube([(x, -.05, .07), (x, -.06, -.02 + .02)], .010, D.cloth, 4) for x in np.linspace(-.46, .46, 22)]
@fam
def mobile():
    foot(C['walnut'], .5, .4); tube(curve([(0, .10, .08), (.02, .10, .80), (0, .06, 1.34), (0, -.02, 1.40)], 6), .022, D.shiny, 7); r = rnd(3)
    def arm(x, z, w, dy): tube(curve([(x - w, dy, z - .03), (x, dy, z), (x + w, dy, z - .03)], 4), .012, D.shiny, 5)
    tube([(0, -.02, 1.40), (0, -.02, 1.28)], .008, D.shiny, 4); arm(0, 1.28, .52, -.02); arm(-.52, 1.02, .24, -.02); arm(.50, .94, .28, -.02); tube([(-.52, -.02, 1.25), (-.52, -.02, 1.02)], .007, D.shiny, 4); tube([(.52, -.02, 1.25), (.50, -.02, .94)], .007, D.shiny, 4)
    for x, z, k, c in ((-.76, .78, .15, A), (-.28, .72, .13, B), (.22, .62, .17, A), (.78, .66, .13, B), (0, 1.02, .10, B)): tube([(x, -.02, z + .24), (x, -.02, z)], .006, D.shiny, 4); prism([(x + k * (1 + .25 * sin(3 * a + x * 9)) * cos(a), z - .06 + k * (1 + .25 * cos(2 * a + z * 7)) * sin(a)) for a in np.linspace(0, 2 * pi, 22, False)], .025, c.shiny)
@fam
def abstract():
    box((0, 0, .08), (.74, .50, .16), D.stone); P = [(.36 * sin(t) + .10 * sin(2 * t), .16 * sin(2 * t + .6), .78 + .50 * cos(t) * (1 - .12 * sin(t))) for t in np.linspace(0, 2 * pi, 60)]; tube(P, [(.13 + .05 * sin(i / 59 * 4 * pi), .08) for i in range(60)], A.shiny, 18); Q = [(.20 * sin(t), .10 * cos(t), .72 + .24 * cos(t)) for t in np.linspace(0, 2 * pi, 40)]; tube(Q, .055, B.shiny, 12); tube([(0, 0, .14), (0, .02, .34)], .06, D.stone, 10)
@fam
def musicbox():
    box((0, 0, .20), (.90, .64, .40), A.wood); [box((0, -.325, z), (.92, .03, .04), C['brassy']) for z in (.03, .37)]; box((0, 0, .405), (.80, .54, .02), C['felt']); lathe([(.12, .41), (.13, .45), (.01, .46)], C['brassy'], 20)
    with at(T(0, .32, .40), R(-16, 'X')): box((0, 0, .32), (.90, .07, .64), B.wood); box((0, -.038, .32), (.78, .01, .52), C['felt'])
    tube([(.0, 0, .46), (0, 0, .62)], .014, D.shiny, 6); lathe([(.20, .66), (.16, .70), (.06, .78), (.055, .90), (.01, .91)], D.shiny, 22); ball((0, 0, .98), (.055, .055, .07), D.shiny, 14); [tube(curve([(s * .05, 0, .88), (s * .17, 0, 1.0), (s * .05, 0, 1.18)], 5), .016, D.shiny, 6) for s in (-1, 1)]; tube([(.45, -.05, .20), (.58, -.05, .20), (.58, -.05, .10)], .018, C['brassy'], 6); ball((.58, -.05, .08), .035, C['brassy'], 8)
@fam
def fan():
    foot(C['walnut'], .5, .3); tube([(0, .04, .08), (0, .02, .22)], .03, C['walnut'], 8); n = 14
    with at(T(0, 0, .20)):
        a = np.linspace(-1.22, 1.22, 2 * n + 1); V = [(r * sin(q), (-.05 if i % 2 else 0.), r * cos(q)) for r in (.42, 1.02) for i, q in enumerate(a)]; m = len(a); F = [(i, i + 1, m + i + 1, m + i) for i in range(m - 1)]; st.B.add(V, F, A.matte, None, False); st.B.add([(x, y + .012, z) for x, y, z in V], [f[::-1] for f in F], B.matte, None, False); [tube([(0, 0, 0), (1.0 * sin(q), .012, 1.0 * cos(q))], .013, D.wood, 5) for q in a[::2]]; ball((0, -.02, 0), .045, D.wood, 10)
@fam
def glasswork():
    lathe([(.24, 0), (.24, .04), (.07, .09), (.035, .20)], D.glass, 26); tube(curve([(0, 0, .16), (.05, 0, .46), (0, 0, .80)], 5), .032, D.glass, 10)
    with at(T(0, 0, .80), R(20, 'X')):
        f = lambda k: lambda u, v: ((.06 + .44 * v ** 1.7) * k * (1 + .16 * v * cos(6 * u * 2 * pi)) * cos(u * 2 * pi), (.06 + .44 * v ** 1.7) * k * (1 + .16 * v * cos(6 * u * 2 * pi)) * sin(u * 2 * pi), .46 * v + .06 * v * v * cos(6 * u * 2 * pi)); grid(lambda u, v: f(1)(u, v), 60, 14, A.glass, True); grid(lambda u, v: f(.96)(1 - u, v), 60, 14, B.glass, True); ball((0, 0, .16), (.06, .06, .14), B.glass, 12)
@fam
def puppet():
    foot(D.wood, .7, .44); tube([(.30, .10, .08), (.30, .10, 1.42)], .026, D.wood, 8); tube([(.30, .10, 1.42), (-.20, -.02, 1.42)], .022, D.wood, 7); tube([(0, -.16, 1.40), (0, .14, 1.44)], .018, D.wood, 6); [tube([a, b], .005, D.cloth, 4) for a, b in (((0, .02, 1.42), (0, 0, 1.20)), ((-.20, -.02, 1.42), (-.30, -.16, .84)), ((.16, .04, 1.42), (.26, -.10, .60)))]
    ball((0, 0, 1.08), (.13, .13, .15), B.wood, 22); tube([(0, -.12, 1.07), (0, -.24, 1.06)], [.026, .018], B.wood, 8); [ball((s * .05, -.115, 1.12), .018, C['black'], 7) for s in (-1, 1)]; lathe([(.15, 1.14), (.12, 1.22), (.02, 1.36), (.005, 1.38)], A.cloth, 20); lathe([(.20, .50), (.16, .62), (.11, .90), (.06, .95)], A.cloth, 24)
    for s, e, h in ((-1, (-.26, -.08, .70), (-.30, -.16, .84)), (1, (.24, -.04, .74), (.26, -.10, .58))): tube([(s * .10, 0, .88), e], .042, A.cloth, 9); ball(e, .040, B.wood, 10); tube([e, h], .026, B.wood, 8); ball(h, .042, B.wood, 10)
    for s in (-1, 1): tube([(s * .08, 0, .52), (s * .10, -.05, .32)], .036, B.wood, 9); ball((s * .10, -.05, .31), .038, B.wood, 9); tube([(s * .10, -.05, .31), (s * .10, 0, .12)], .028, B.wood, 8); ball((s * .10, -.05, .11), (.045, .085, .035), A.leather, 12)

# ------------------------------------------------------------------ science
re('microscope', I.microscope, 'brassy:A enam:C'); re('sextant', J.sextant, 'brassy:A black:B steel:C'); re('gramophone', J.gramophone, 'horn:A horn2:A walnut:B keyrim:C'); re('meteorite', I.meteorite, 'metal:A steel:B metal2:C')
@fam
def globe():
    lathe([(.30, 0), (.30, .04), (.12, .09), (.05, .12), (.045, .24)], D.wood, 28)
    with fine(): ball((0, 0, .72), .40, A.shiny, 40); P = [(.47 * sin(a) * cos(.4), .0, .72 + .47 * cos(a)) for a in np.linspace(.3, pi + .3, 22)]; tube(P, [(.018, .035)] * 22, D.shiny, 8, up=(0, 1, 0)); [ball(P[i], .035, D.shiny, 8) for i in (0, -1)]
@fam
def flask():
    foot(D.wood, .66, .50); tube([(.26, .12, .06), (.26, .12, 1.10)], .022, D.wood, 7); tube([(.26, .12, .80), (.06, .02, .80)], .018, C['brassy'], 6); lathe([(.01, .10), (.24, .10), (.34, .18), (.36, .30), (.33, .38), (.01, .38)], A.glass, 34); lathe([(.335, .375), (.24, .54), (.10, .70), (.085, .96), (.12, 1.0)], B.glass, 34); lathe([(.075, .93), (.085, 1.06), (.06, 1.08), (.01, 1.08)], D.clay, 14); [ball((x, y, z), r, B.glass, 8) for x, y, z, r in ((-.10, -.24, .32, .03), (.06, -.26, .28, .022), (.0, -.28, .22, .018))]
@fam
def telescope():
    [tube([(0, 0, .74), (.42 * cos(a), .42 * sin(a), 0)], [.030, .022], D.wood, 8) for a in (.5, 2.6, 4.7)]; ball((0, 0, .76), .065, B.shiny, 12)
    with at(T(0, 0, .86), R(-62, 'Y')): lathe([(.01, -.62), (.055, -.62), (.055, -.34), (.075, -.33), (.075, -.02), (.10, 0), (.10, .52), (.125, .53), (.125, .66), (.09, .66), (.09, .60), (.01, .60)], A.shiny, 28, colf=lambda v: B.shiny if v[2] < -.56 or -.36 < v[2] < -.30 or -.03 < v[2] < .04 or v[2] > .52 else A.shiny); ball((0, 0, .60), (.085, .085, .02), C['glass'], 14)
@fam
def compass():
    lathe([(.01, 0), (.50, 0), (.54, .04), (.54, .16), (.48, .18), (.46, .13), (.01, .13)], A.shiny, 44); lathe([(.01, .134), (.45, .134)], B.matte, 40); [tube([(.36 * cos(a), .36 * sin(a), .14), (.43 * cos(a), .43 * sin(a), .14)], .012 if i % 4 == 0 else .006, D.shiny, 5) for i, a in enumerate(np.linspace(0, 2 * pi, 16, False))]; prism_flat([(-.045, 0), (.045, 0), (0, .34)], .16, .012, D.shiny); prism_flat([(.045, 0), (-.045, 0), (0, -.34)], .16, .012, C['steel']); ball((0, 0, .17), .03, A.shiny, 10)
    with at(T(0, .53, .17), R(66, 'X')):
        with at(T(0, .53, 0)): lathe([(.01, -.030), (.30, -.030), (.47, -.030), (.50, -.030), (.53, 0), (.50, .035), (.465, .035), (.450, .030), (.445, .004), (.435, .002), (.30, .002), (.10, .002), (.01, .002)], A.shiny, 44); [lathe([(r - .012, .001), (r, .010), (r + .012, .001)], A.shiny, 40) for r in (.12, .36)]
@fam
def balance():
    lathe([(.30, 0), (.30, .05), (.10, .10), (.045, .16), (.04, 1.02), (.06, 1.06), (.01, 1.12)], A.shiny, 26, colf=lambda v: D.wood if v[2] < .09 else A.shiny); tube(curve([(-.56, 0, 1.0), (-.2, 0, 1.06), (.2, 0, 1.03), (.56, 0, .92)], 5), .028, A.shiny, 8)
    for x, z in ((-.56, 1.0), (.56, .92)): [tube([(x, 0, z), (x + .22 * cos(a), .22 * sin(a), z - .52)], .007, A.shiny, 4) for a in (.5, 2.6, 4.7)]; lathe_off = [(.01, z - .60), (.14, z - .585), (.235, z - .52), (.22, z - .52), (.01, z - .57)]; turn((x, 0, 0), lathe_off, B.shiny, 26)
    ball((-.56, 0, .47), .07, B.shiny, 12)
@fam
def hourglass():
    [box((0, 0, z), (.72, .72, .08), D.wood) for z in (.04, 1.24)]; [tube([(x, y, .08), (x, y, 1.20)], .032, D.wood, 9) for x in (-.29, .29) for y in (-.29, .29)]; lathe([(.02, .09), (.24, .12), (.26, .26), (.20, .46), (.035, .62), (.035, .66), (.20, .82), (.26, 1.02), (.24, 1.16), (.02, 1.19)], B.glass, 30); lathe([(.275, .10), (.285, .24), (.275, .27), (.02, .40)], A.clay, 28); lathe([(.02, .72), (.13, .74), (.225, .84), (.24, .92), (.02, .90)], A.clay, 28)
@fam
def bulb():
    foot(C['walnut'], .6, .5, .10); lathe([(.20, .10), (.20, .18), (.15, .20), (.15, .40), (.17, .41), (.01, .42)], D.shiny, 26); [flat((0, 0, z), .152, .014, D.shiny, 20, 5) for z in (.24, .29, .34)]; lathe([(.14, .41), (.17, .52), (.30, .72), (.34, .90), (.28, 1.08), (.14, 1.18), (.03, 1.21), (.01, 1.26)], A.glass, 34)
    P = [(-.18 + .36 * t, -.30 - .03 * sin(pi * t), .88 + .05 * sin(t * 6 * 2 * pi)) for t in np.linspace(0, 1, 40)]; tube(P, .013, B.shiny, 5); [tube([(s * .05, -.16, .46), (s * .18, -.30, .88)], .010, B.shiny, 4) for s in (-1, 1)]
@fam
def magnet():
    foot(D.wood, .70, .36); P = curve([(-.30, 0, 1.20), (-.32, 0, .70), (-.20, 0, .36), (0, 0, .28), (.20, 0, .36), (.32, 0, .70), (.30, 0, 1.20)], 6); m = len(P); tube(P, [(.115, .085)] * m, np.array([B.shiny if i < 5 or i > m - 7 else A.shiny for i in range(m - 1) for _ in range(st.seg(14))] + [B.shiny] * 2), 14, up=(0, 1, 0)); tube([(0, 0, .08), (0, 0, .24)], .05, C['brassy'], 8); r = rnd(4)
    [tube([(s * .30 + r.uniform(-.08, .08), r.uniform(-.06, .06), 1.20), (s * .30 + r.uniform(-.16, .16), r.uniform(-.12, .12), 1.34)], .008, C['iron'], 4) for s in (-1, 1) for _ in range(12)]
@fam
def gears():
    foot(D.wood, 1.1, .34); [box((s * .52, .06, .64), (.05, .10, 1.12), D.shiny) for s in (-1, 1)]; box((0, .06, 1.20), (1.09, .10, .05), D.shiny)
    def gear(x, z, r, n, c, y=-.02):
        P = []
        for k in range(n):
            for d, q in ((-.30, r * .88), (-.18, r), (.18, r), (.30, r * .88)): a = (k + d) * 2 * pi / n; P.append((x + q * cos(a), z + q * sin(a)))
        with at(T(0, y, 0)): prism(P, .08, c.shiny)
        ringy((x, y - .045, z), r * .58, .022, c.shiny, 20, 6); ball((x, y - .05, z), (r * .20, .04, r * .20), D.shiny, 12)
    gear(-.18, .56, .34, 16, A); gear(.28, .84, .26, 12, B); gear(.24, .36, .20, 9, B, -.06); gear(-.26, 1.0, .15, 8, B, -.06)
@fam
def thermometer():
    with at(R(-6, 'X')): box((0, .05, .72), (.40, .07, 1.36), D.wood); tube([(0, -.02, .26), (0, -.02, 1.26)], .036, B.glass, 10); tube([(0, -.045, .24), (0, -.045, .86)], .024, A.shiny, 8); ball((0, -.03, .20), .075, A.shiny, 16); [box((x, .012, .36 + .06 * i), (.07 if i % 5 == 0 else .04, .006, .008), C['black']) for i in range(15) for x in (-.09, .09)]
    leg(.8)
@fam
def molecule():
    foot(C['walnut'], .5, .4); tube([(0, 0, .08), (0, 0, .50)], .022, C['brassy'], 7); N = [(0, 0, .66, .19, 0), (.42, -.04, .82, .13, 1), (-.40, -.08, .74, .13, 1), (.05, .30, .90, .13, 1), (.02, -.16, 1.10, .17, 0), (.36, -.22, 1.32, .12, 1), (-.30, -.20, 1.28, .12, 1)]
    for a, b in ((0, 1), (0, 2), (0, 3), (0, 4), (4, 5), (4, 6)): tube([N[a][:3], N[b][:3]], .034, D.shiny, 8)
    for x, y, z, r, c in N: ball((x, y, z), r, (B if c else A).shiny, 24)
@fam
def orrery():
    lathe([(.32, 0), (.32, .05), (.12, .10), (.05, .14), (.04, .76)], D.shiny, 28); ball((0, 0, .86), .15, A.shiny, 26)
    for a, r, z, s, m in ((.5, .30, .52, .055, 0), (2.4, .44, .44, .075, 0), (4.5, .58, .36, .085, 1), (5.9, .72, .28, .10, 2)):
        x, y = r * cos(a), r * sin(a); tube(curve([(0, 0, z), (x * .6, y * .6, z), (x, y, z + .02), (x, y, .80)], 4), .013, D.shiny, 6); ball((x, y, .84), s, B.shiny, 18)
        if m == 1: ball((x + .12, y, .90), .03, A.shiny, 8)
        if m == 2: flat((x, y, .84), .16, .014, A.shiny, 22, 5)
    flat((0, 0, .60), .76, .010, D.shiny, 44, 5)
@fam
def rocket():
    foot(D.wood, .5, .5); tube([(0, 0, .08), (0, 0, .30)], .04, C['brassy'], 8); lathe([(.10, .26), (.14, .32), (.20, .50), (.22, .74), (.19, 1.0), (.14, 1.16)], A.shiny, 32); lathe([(.142, 1.155), (.09, 1.30), (.01, 1.44)], B.shiny, 28); lathe([(.08, .20), (.12, .28), (.01, .29)], C['steel'], 20); turn((0, -.205, .84), [(.01, 0), (.075, 0), (.075, .02), (.055, .025), (.01, .015)], C['steel'], 18, R(90, 'X')); ball((0, -.225, .84), (.05, .012, .05), C['deep2'], 12)
    for i in range(4):
        with at(R(45 + 90 * i)): prism([(.17, .36), (.40, .16), (.42, .38), (.21, .70)], .035, B.shiny)
@fam
def abacus():
    [box((s * .60, 0, .46), (.06, .12, .92), D.wood) for s in (-1, 1)]; [box((0, 0, z), (1.26, .12, .06), D.wood) for z in (.03, .89)]; [box((s * .56, 0, .02), (.10, .40, .05), D.wood) for s in (-1, 1)]
    for j in range(5):
        z = .18 + .145 * j; tube([(-.58, 0, z), (.58, 0, z)], .010, C['steel'], 5); k = (3, 6, 2, 5, 8)[j]
        for i in range(10): x = -.50 + .078 * i if i < k else .50 - .078 * (9 - i); ball((x, 0, z), (.038, .062, .062), (A if i % 10 < 5 else B).shiny, 12)
@fam
def battery():
    foot(C['walnut'], 1.06, .46)
    for i, x in enumerate((-.32, 0, .32)):
        with at(T(x, 0, .08)): lathe([(.01, 0), (.135, 0), (.145, .02), (.145, .50), (.13, .52)], A.glass, 24); lathe([(.01, .02), (.12, .02), (.12, .36), (.01, .36)], A.glass, 16); [box((s * .055, 0, .42), (.035, .10, .44), B.shiny if s > 0 else C['copper']) for s in (-1, 1)]
        if i < 2: tube(curve([(x + .055, 0, .72), (x + .16, 0, .88), (x + .265, 0, .72)], 5), .014, D.matte, 6)
    tube(curve([(-.375, 0, .72), (-.56, -.10, .80), (-.52, -.24, .10)], 5), .014, D.matte, 6); tube(curve([(.375, 0, .72), (.56, -.10, .80), (.52, -.24, .10)], 5), .014, D.matte, 6)
@fam
def prism_():
    lathe([(.26, 0), (.26, .04), (.08, .09), (.035, .14), (.035, .36), (.09, .40), (.01, .40)], D.shiny, 26); prism([(-.42, .42), (.42, .42), (0, 1.12)], .42, A.glass); R_ = [C['redb'], C['brimspot'], C['petal'], C['leaf2'], C['w1'], C['w5']]
    for i in range(6): z0 = .82 - .055 * i; st.B.add([(.22 + .005 * i, -.218, z0 + .02), (.75, -.218, z0 - .02 - .02 * i), (.75, -.218, z0 - .075 - .02 * i), (.22 + .005 * i, -.218, z0 - .03)], [(3, 2, 1, 0), (0, 1, 2, 3)], R_[i] if i % 3 else B.shiny, None, False)
    st.B.add([(-.75, -.218, .60), (-.24, -.218, .76), (-.24, -.218, .73), (-.75, -.218, .57)], [(3, 2, 1, 0), (0, 1, 2, 3)], C['white'], None, False)
@fam
def circuit():
    with at(R(-14, 'X'), T(0, 0, .52)):
        box((0, 0, 0), (1.10, .05, .84), A.soft); r = rnd(6); [turn((x, -.02, z), [(.01, 0), (.075, 0), (.08, .04), (.075, .20), (.03, .25), (.01, .25)], B.glass, 18, R(90, 'X')) for x, z in ((-.36, .22), (-.12, .22), (.36, -.20))]; [box((x, -.055, z), (w, .06, h), B.shiny) for x, z, w, h in ((.18, .20, .22, .10), (.40, .10, .08, .24), (-.30, -.20, .30, .09), (.04, -.24, .10, .18))]
        for i in range(14): x, z = r.uniform(-.48, .48), r.uniform(-.36, .36); x2, z2 = r.uniform(-.48, .48), r.uniform(-.36, .36); tube([(x, -.035, z), (x2, -.038 - .004 * i, z), (x2, -.035, z2)], .009, D.shiny, 5); ball((x, -.035, z), .017, D.shiny, 6); ball((x2, -.035, z2), .017, D.shiny, 6)
    leg()
@fam
def jar():
    lathe([(.01, 0), (.30, 0), (.33, .03), (.33, .72), (.28, .80), (.28, .86)], A.glass, 34); lathe([(.31, .84), (.32, .86), (.32, .96), (.29, .98), (.01, .98)], D.shiny, 30); lathe([(.334, .10), (.336, .11), (.336, .24), (.334, .25)], C['linen'], 34)
    P = curve([(-.16, -.30, .62), (-.02, -.345, .70), (.12, -.32, .58), (.02, -.35, .46), (-.10, -.33, .36)], 6); tube(P, [.055 - .0016 * i for i in range(25)], B.soft, 10); ball((-.17, -.30, .60), (.08, .05, .07), B.soft, 14); ball((-.20, -.345, .62), .022, C['white'], 8); ball((-.205, -.365, .62), .011, C['black'], 6)

# ------------------------------------------------------------------ oddities
re('potato', I.potato, 'spud:A spud3:A spud2:B stem:C'); re('soldier', J.toysoldier, 'soldr:A soldb:B black:B leaf:C soldk:C'); re('mitten', I.mitten, 'mitt:A mitt2:B')
@fam
def carrotman():
    tube(curve([(0, 0, 1.12), (0, 0, .90), (.02, 0, .62)], 5), [.10, .16, .20, .215, .22, .215, .205, .195, .18, .17, .16], A.clay, 22); [tube(curve([(s * .06, 0, .64), (s * .14, 0, .36), (s * (.10 + .10 * (s > 0)), -.04, .02)], 5), [.125 - .0105 * i for i in range(11)], A.clay, 16) for s in (-1, 1)]; tube(curve([(-.17, 0, .86), (-.36, -.03, .82), (-.46, -.06, 1.02)], 5), [.055 - .0045 * i for i in range(11)], A.clay, 10); tube(curve([(.17, 0, .84), (.38, -.03, .70), (.36, -.10, .52)], 5), [.055 - .0045 * i for i in range(11)], A.clay, 10)
    for s in (-1, 1): ball((s * .075, -.185, .98), (.03, .015, .038), C['black'], 10)
    tube(curve([(-.07, -.205, .87), (0, -.215, .84), (.07, -.205, .87)], 4), .012, C['black'], 5); r = rnd(2); [tube([(q * cos(a), q * sin(a), z) for a in np.linspace(a0, a0 + .9, 6)], .008, B.clay, 4) for z, q, a0 in ((.78, .222, 4.2), (.70, .212, 5.0), (.60, .20, 3.9), (1.04, .14, 3.7))]
    [leafy([(0, 0, 1.12), (.14 * cos(a), .14 * sin(a), 1.32), (.30 * cos(a), .30 * sin(a), 1.44)], .06, D.leaf) for a in np.linspace(.3, 6.0, 7)]
@fam
def sock():
    with at(T(.06, 0, .04)): tube(curve([(.16, 0, 1.10), (.16, 0, .70), (.14, 0, .34), (-.10, 0, .17), (-.46, 0, .15)], 7), [(.19, .19)] * 15 + [(.185, .185)] * 6 + [(.175, .17), (.17, .165), (.165, .155), (.16, .15), (.15, .14), (.14, .13), (.12, .11), (.10, .09)], A.cloth, 24); ball((.20, 0, .20), (.17, .185, .18), B.cloth, 20); ball((-.52, 0, .16), (.19, .17, .145), B.cloth, 20); lathe_at = [(.19, .98), (.215, 1.0), (.22, 1.20), (.20, 1.24), (.15, 1.24), (.14, 1.10)]; turn((.16, 0, 0), lathe_at, D.cloth, 26); [ball((.16 + .218 * cos(a), .218 * sin(a), 1.10), (.02, .02, .10), D.cloth, 6) for a in np.linspace(0, 2 * pi, 16, False)]
@fam
def shoe():
    prism_flat([(p[0], p[1]) for p in curve([(-.74, 0, 0), (-.60, -.18, 0), (-.30, -.23, 0), (.10, -.18, 0), (.44, -.22, 0), (.62, 0, 0), (.44, .22, 0), (.10, .18, 0), (-.30, .23, 0), (-.60, .18, 0), (-.74, 0, 0)], 3)[:-1]], .05, .06, B.leather); prism_flat([(p[0], p[1]) for p in curve([(.22, -.20, 0), (.46, -.21, 0), (.61, 0, 0), (.46, .21, 0), (.22, .20, 0)], 3)], 0, .06, B.leather); tube(curve([(-.62, 0, .17), (-.36, 0, .21), (-.02, 0, .28), (.36, 0, .34), (.54, 0, .32)], 5), [(.14, .09), (.18, .11), (.20, .13), (.205, .14), (.21, .15), (.21, .16), (.21, .17), (.20, .18), (.19, .19), (.18, .20), (.18, .21), (.18, .22), (.18, .22), (.18, .22), (.18, .22), (.18, .22), (.17, .22), (.16, .21), (.15, .20), (.14, .19), (.10, .15)], A.leather, 20)
    turn((.38, 0, 0), [(.20, .40), (.205, .60), (.22, .74), (.19, .75), (.17, .60), (.02, .52)], A.leather, 24)
    for i in range(5): x = -.16 + .085 * i; z = .40 + .055 * i; tube(curve([(x, -.13, z - .05), (x, 0, z + .03), (x, .13, z - .05)], 4), .018, D.cloth, 6)
    for s in (-1, 1): tube(curve([(.18, 0, .68), (.10, s * .14, .74), (.04, s * .16, .60)], 4), .016, D.cloth, 5)
@fam
def duck():
    ball((.06, 0, .30), (.48, .34, .30), A.shiny, 32); tube(curve([(.44, 0, .38), (.60, 0, .52), (.62, 0, .62)], 4), [.16 - .017 * i for i in range(9)], A.shiny, 14); ball((-.26, 0, .74), (.25, .235, .245), A.shiny, 28); ball((-.18, 0, .50), (.22, .20, .16), A.shiny, 18); ball((-.50, 0, .70), (.15, .13, .045), B.shiny, 18); ball((-.49, 0, .655), (.12, .11, .03), B.shiny, 16)
    for s in (-1, 1): ball((-.38, s * .165, .82), (.055, .045, .06), C['white'], 12); ball((-.405, s * .19, .82), (.032, .025, .038), D.shiny, 10); leafy([(-.10, s * .30, .36), (.16, s * .37, .40), (.42, s * .28, .48)], .14, A.shiny, (0, s, .2))
@fam
def marble(): lathe([(.24, 0), (.26, .03), (.20, .08), (.01, .06)], C['felt'], 24); ball((0, 0, .50), .44, A.glass, 44)
@fam
def die():
    with at(T(0, 0, .46), R(24), R(0, 'X')):
        h = .40; k = .34; box((0, 0, 0), (2 * h, 2 * k, 2 * k), A.shiny); box((0, 0, 0), (2 * k, 2 * h, 2 * k), A.shiny); box((0, 0, 0), (2 * k, 2 * k, 2 * h), A.shiny); [tube([(a * k if ax != 0 else -k, b * k if ax != 1 and ax != 0 else (a * k if ax == 0 else -k), b * k if ax != 2 else -k), (a * k if ax != 0 else k, b * k if ax == 2 else (a * k if ax == 0 else k), b * k if ax != 2 else k)], h - k, A.shiny, 12) for ax in range(3) for a in (-1, 1) for b in (-1, 1)]; [ball((a * k, b * k, c * k), h - k, A.shiny, 12) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)]
        for x, z in ((-.18, -.18), (.18, .18), (0, 0), (-.18, .18), (.18, -.18)): ball((x, -h, z), (.062, .012, .062), B.shiny, 12)
        for y, z in ((-.18, .18), (0, 0), (.18, -.18)): [ball((s * h, y, z), (.012, .062, .062), B.shiny, 12) for s in (-1, 1)]
        for x, y in ((-.18, -.18), (.18, .18), (-.18, .18), (.18, -.18), (-.18, 0), (.18, 0)): ball((x, y, h), (.062, .062, .012), B.shiny, 12)
@fam
def button():
    with at(R(-14, 'X'), T(0, 0, .52)):
        with at(R(90, 'X')): lathe([(.01, -.05), (.44, -.05), (.50, -.01), (.50, .04), (.44, .07), (.38, .04), (.01, .03)], A.shiny, 44); lathe_ring2((0, 0, .055), .43, .022, mask('B', TEX['shiny'])); [ball((x, y, .028), (.055, .055, .012), B.shiny, 12) for x in (-.11, .11) for y in (-.11, .11)]; [tube([(x, y, .03), (0, 0, .055), (-x, -y, .03)], .020, D.cloth, 6) for x, y in ((-.11, -.11), (.11, -.11))]; tube(curve([(.11, -.11, .04), (.30, -.34, .10), (.52, -.46, .02)], 5), .014, D.cloth, 5)
    leg(.5)
@fam
def bear():
    ball((0, .02, .40), (.30, .25, .32), A.cloth, 26); ball((0, -.13, .38), (.19, .13, .21), B.cloth, 20); ball((0, -.02, .88), (.27, .24, .24), A.cloth, 26); ball((0, -.22, .82), (.12, .10, .09), B.cloth, 16); ball((0, -.315, .855), (.04, .025, .03), C['black'], 10); tube(curve([(-.05, -.31, .79), (0, -.325, .775), (.05, -.31, .79)], 3), .009, C['black'], 4)
    for s in (-1, 1): ball((s * .21, .0, 1.08), (.095, .055, .095), A.cloth, 16); ball((s * .21, -.045, 1.08), (.055, .025, .055), B.cloth, 12); ball((s * .10, -.225, .93), .030, C['black'], 10); tube(curve([(s * .24, 0, .58), (s * .38, -.10, .46), (s * .36, -.20, .32)], 4), .085, A.cloth, 12); ball((s * .36, -.21, .30), (.085, .085, .085), B.cloth, 12); tube(curve([(s * .16, -.02, .16), (s * .22, -.24, .12), (s * .24, -.40, .14)], 4), .105, A.cloth, 14); ball((s * .24, -.46, .15), (.10, .055, .12), B.cloth, 14); leafy([(0, -.24, .66), (s * .12, -.28, .72), (s * .22, -.25, .66)], .06, D.cloth, (0, -1, 0))
    ball((0, -.25, .66), .035, D.cloth, 10)
@fam
def globeglass():
    lathe([(.42, 0), (.44, .04), (.36, .16), (.32, .20), (.01, .20)], D.wood, 32); lathe([(.32, .19), (.34, .22), (.01, .34)], B.matte, 28); prism([(-.12, .30), (.12, .30), (.12, .52), (0, .66), (-.12, .52)], .22, A.soft); prism([(-.16, .50), (0, .64), (.16, .50), (.16, .56), (0, .71), (-.16, .56)], .26, B.matte); box((0, -.115, .38), (.06, .02, .13), C['door'])
    turn((.22, .02, 0), [(.09, .28), (.01, .60)], C['pine'], 12); r = rnd(8); [ball((.36 * q * cos(a), .36 * q * sin(a) - .06, .58 + z), .013, B.matte, 5) for q, a, z in ((r.uniform(.2, .95), r.uniform(0, 6.28), r.uniform(-.2, .3)) for _ in range(40))]
    for k in range(3): a = k * pi / 3; tube([(.40 * sin(t) * cos(a), .40 * sin(t) * sin(a), .58 - .40 * cos(t)) for t in np.linspace(.35, 2 * pi - .35, 34)], .008, C['glass'], 5)
@fam
def gnome():
    lathe([(.01, 0), (.26, .0), (.30, .06), (.27, .36), (.17, .62), (.01, .66)], A.cloth, 26); flat((0, 0, .30), .285, .028, C['black'], 24, 6); box((0, -.29, .30), (.09, .04, .08), C['brassy']); ball((0, -.02, .74), (.20, .19, .17), D.soft, 22); lathe([(.24, .82), (.22, .86), (.14, 1.10), (.05, 1.34), (.01, 1.42)], B.cloth, 26); flat((0, 0, .83), .225, .030, B.cloth, 24, 7); ball((0, -.215, .74), (.055, .06, .05), C['pink'], 12)
    for s in (-1, 1): ball((s * .08, -.185, .79), .022, C['black'], 8); tube(curve([(s * .22, 0, .54), (s * .36, -.08, .40), (s * .26, -.20, .32)], 4), .062, A.cloth, 10); ball((s * .25, -.22, .31), .06, D.soft, 10); ball((s * .13, -.12, .05), (.10, .17, .07), C['boot'], 14)
    for i in range(16): a = -pi / 2 + (i % 8 - 3.5) * .22; z = .66 - .05 * (i // 8); tube(curve([(.18 * cos(a), .18 * sin(a), z), (.24 * cos(a), .26 * sin(a), z - .14), (.13 * cos(a), .25 * sin(a), z - .30)], 3), [.045, .043, .04, .036, .03, .02, .008], D.cloth, 6)
@fam
def mug():
    lathe([(.01, 0), (.30, 0), (.34, .03), (.35, .74), (.34, .77), (.30, .77)], A.shiny, 36); lathe([(.30, .77), (.29, .20), (.01, .14)], D.shiny, 32); lathe([(.01, .60), (.292, .60)], C['bag'], 24); tube(curve([(.33, 0, .62), (.58, 0, .64), (.60, 0, .26), (.33, 0, .18)], 6), .045, A.shiny, 10); [ball((s * .12, -.335, .50), (.045, .025, .06), B.shiny, 12) for s in (-1, 1)]; [tube([(s * .06, -.345, .60), (s * .17, -.32, .62 + .02 * s)], .014, B.shiny, 5) for s in (-1, 1)]; tube(curve([(-.14, -.325, .30), (0, -.355, .24), (.14, -.325, .30)], 5), .020, B.shiny, 6); ball((0, -.355, .40), (.045, .05, .04), A.shiny, 12)
@fam
def toast():
    P = [(p[0], p[2]) for p in curve([(-.40, 0, 0), (.40, 0, 0), (.42, 0, .30), (.42, 0, .56), (.52, 0, .74), (.40, 0, .92), (0, 0, .98), (-.40, 0, .92), (-.52, 0, .74), (-.42, 0, .56), (-.42, 0, .30), (-.40, 0, 0)], 4)[:-1]]
    with at(R(-10, 'X'), T(0, 0, .04)): prism(P, .15, D.clay); prism([(x * .90, .49 + (z - .49) * .90) for x, z in P], .17, A.clay)
    foot(C['walnut'], .7, .34, .06); leg(.5)
@fam
def top():
    with at(T(0, 0, .04), R(14, 'Y')): lathe([(.008, 0), (.03, .10), (.10, .16), (.34, .36), (.46, .50), (.46, .56), (.34, .68), (.12, .78), (.05, .84), (.05, 1.06), (.07, 1.10), (.01, 1.12)], A.shiny, 38, colf=lambda v: D.shiny if v[2] < .47 else B.shiny if v[2] < .585 else A.shiny); flat((0, 0, .70), .27, .016, B.shiny, 30, 5)
@fam
def spoon():
    foot(D.wood, .6, .36); P = curve([(0, 0, .08), (.02, 0, .40), (-.16, 0, .62), (.12, 0, .74), (.10, 0, .52), (-.10, -.06, .60), (.0, -.04, .96)], 7); tube(P, [(.045, .022)] * len(P), A.shiny, 10)
    with at(T(0, -.04, 1.14), R(-12, 'X')): ball((0, 0, 0), (.155, .05, .22), A.shiny, 22); ball((0, -.030, .01), (.125, .035, .18), B.shiny, 18)
@fam
def puzzle():
    r = rnd(3)
    with at(T(0, 0, .56), R(30), R(18, 'X')): [box((.26 * (i - 1), .26 * (j - 1), .26 * (k - 1)), (.245, .245, .245), (A, B, D)[(i * 2 + j + k * 2 + (i * j)) % 3].wood) for i in range(3) for j in range(3) for k in range(3) if (i, j, k) not in ((1, 1, 1), (2, 0, 2))]
    with at(T(.60, -.42, .122), R(52)): box((0, 0, 0), (.245, .245, .245), B.wood)
    lathe([(.30, 0), (.30, .05), (.14, .10), (.01, .10)], C['walnut'], 24)
@fam
def figure():
    ball((0, .02, .42), (.28, .24, .32), A.soft, 26); ball((0, -.12, .38), (.19, .14, .22), B.soft, 20); ball((0, -.02, .88), (.34, .26, .27), A.soft, 28); ball((0, -.265, .92), (.13, .06, .13), C['white'], 18); ball((0, -.31, .92), (.075, .03, .075), D.shiny, 14); ball((0, -.335, .92), (.035, .014, .045), C['black'], 10); tube(curve([(-.12, -.245, .75), (0, -.27, .72), (.13, -.24, .77)], 4), .012, C['black'], 5); ball((.05, -.265, .705), (.022, .014, .03), C['white'], 7)
    for s in (-1, 1): tube(curve([(s * .14, 0, 1.08), (s * .24, 0, 1.24), (s * .18, -.02, 1.38)], 4), .026, A.soft, 7); ball((s * .18, -.02, 1.40), .055, D.shiny, 12); tube(curve([(s * .24, 0, .54), (s * .42, -.06, .48), (s * .46, -.16, .60)], 4), .045, A.soft, 9); [ball((s * .46 + e, -.17, .65), (.022, .022, .035), B.soft, 7) for e in (-.04, 0, .04)]; ball((s * .15, -.08, .06), (.13, .20, .07), A.soft, 14)
    tube(curve([(0, .22, .20), (.18, .42, .14), (.36, .40, .24)], 5), [.07 - .006 * i for i in range(11)], A.soft, 9)
def names(): return [n for n, f in FAMS.items() if f]
