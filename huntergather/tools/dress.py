# What decorates the other wings of the museum, part 1: the tools for it, and bugs, sea life, animals, fossils and rocks. dress2.py has the rest, greens.py the plants.
# Every wing has the same set of names, src\decor.inc knows where each goes and at which stage. x to the east, y to the north, z up; a wall has its surface at y = 0
# and one looks at it from -y. What hangs from the upper edge of a wall has that edge at z = 0.
#   a  hangs from the edge, up to 2.2 wide     b  goes up a wall from the floor, 1.1 wide      c, d  small things on the floor (radius .33, .28)
#   e  hangs from the edge, narrow and long    g  the tall one for the corner (.44)            h  in the gallery (.38)
#   i  a long one along a wall, 1.9 x .44      door, doorfl  around a doorway                  pillar, pillarfl  around a column
#   l, m  on the wall above the cases, 1.7 x 1.4 from z = 0    o  on an arm, z = 0 is the arm    p, q  in the middle of a room (.44)
#   v  above the doorway, 3.4 x 1.4 from z = 0      x, y  small ones all over the walls, their middle at 0
import math, random
import numpy as np
import styles as st, wii as W, items as I, museum as Mu, greens as Gr
from styles import C, hexc, T, R, S, curve
from items import at, kind
from mathutils import Vector
pi = math.pi; ball, box, tube, lathe, prism = st.ball, st.box, W.tube, W.lathe, st.prism; UP = Vector((0, 0, 1)); sin, cos = math.sin, math.cos
C.update({k: hexc(v) for k, v in dict(xred='dc3a4a', xora='fc8b55', xyel='fccb6c', xgrn='58c648', xtea='12c2b2', xblu='4681f8', xnav='3238a0', xvio='9b7efb', xpnk='fc84b7', xwht='fcfcfa', xblk='141a32', xcre='fce0de', xpal='c2e6fb', xdrk='7b3648', xlil='c591f6',
    fred='da3848', fora='fa8954', fyel='facd6d', fgrn='1aab6a', ftea='0c9fa5', fblu='3356c0', fvio='6e3f9e', fwht='faf9fd', mred='a22e37', goldy='f9cc71').items()})
kind('xred xora xyel xgrn xtea xblu xnav xvio xpnk xwht xblk xcre xpal xdrk xlil', 'soft', .6, 'box', .35); kind('fred fora fyel fgrn ftea fblu fvio fwht mred', 'cloth', 1.1, 'box', 0); kind('goldy', 'soft', .5, 'box', .85)
PICK = dict(xred='de3d4d', xora='ff8d57', xyel='ffcf70', xgrn='5ac949', xtea='13c5b5', xblu='4884fc', xnav='333ba0', xvio='9d80ff', xpnk='ff87ba', xwht='ffffff', xblk='151b33', xcre='ffe3e2', xpal='c5e8fe', xdrk='7e3749', xlil='c894f9',
    fred='de3d4d', fora='ff8d57', fyel='ffcf70', fgrn='1cad6c', ftea='0ba0a7', fblu='3358c2', fvio='7043a0', fwht='ffffff', mred='a42f38', goldy='ffcf70')

# ------------------------------------------------------------------ tools
def flat(P, d, k, y=0.):  # a flat shape on the wall, whichever way round its points run
    a = sum(P[i - 1][0] * P[i][1] - P[i][0] * P[i - 1][1] for i in range(len(P))); prism(list(P) if a > 0 else list(P)[::-1], d, C[k]) if not y else at_y(P if a > 0 else P[::-1], d, k, y)
def at_y(P, d, k, y):
    with at(T(0, y, 0)): prism(list(P), d, C[k])
def oval(x, z, a, b, n=20, t=0.): c, s = cos(t), sin(t); return [(x + a * cos(q) * c - b * sin(q) * s, z + a * cos(q) * s + b * sin(q) * c) for q in np.linspace(0, 2 * pi, n, False)]
def lump(x, y, z, r, k, n=16, amp=0, fr=2, sd=0, smooth=True): ball((x, y, z), r, C[k], n, amp, fr, sd, smooth=smooth)
def bx(x, y, z, a, b, c, k): box((x, y, z), (a, b, c), C[k])
def tb(P, r, k, n=6, up=(0, 0, 1)): tube(P, r, C[k], n, up=up)
def cv(P, r, k, m=4, n=6, r1=None, up=(0, 0, 1)): Q = curve(P, m); w = len(Q) - 1; tube(Q, r if r1 is None else [r + (r1 - r) * i / w for i in range(w + 1)], C[k], n, up=up)
def lt(x, y, z, prof, k, n=20): Gr.lathe_at(x, y, z, prof, k, n)
def ringy(x, y, z, r, w, k, n=20, m=6, a=1.): tb([(x + r * cos(q), y, z + r * a * sin(q)) for q in np.linspace(0, 2 * pi, n + 1)], w, k, m, up=(0, 1, 0))
def ringz(x, y, z, r, w, k, n=16, m=6): tb([(x + r * cos(q), y + r * sin(q), z) for q in np.linspace(0, 2 * pi, n + 1)], w, k, m)
def plate(x, y, z, r, h, k, n=24): Mu.disc(x, y, z, r, h, k, n)
def frame(w, h, k, bg, t=.10):  # a picture frame that stands on z = 0
    for s in (-1, 1): bx(s * (w / 2 - t / 2), -.05, h / 2, t, .10, h, k); bx(0, -.05, h / 2 + s * (h / 2 - t / 2), w - 2 * t, .10, t, k)
    bx(0, -.02, h / 2, w - 2 * t, .04, h - 2 * t, bg)
def arm(l=.50):  # of brass, for whatever hangs from it at (0, -l, 0)
    bx(0, -.02, -.06, .10, .04, .34, 'brass'); tb([(0, -.02, .02), (0, -l - .05, .02)], .018, 'brass', 8); cv([(0, -.03, -.18), (0, -.20, -.13), (0, -.36, .01)], .013, 'brass'); lump(0, -l - .06, .02, .032, 'brass', 10)
def plinth(r, h, k, k2='brass'): lt(0, 0, 0, [(r, 0), (r, .08), (r * .84, .12), (r * .80, h - .10), (r * .94, h - .06), (r * .94, h), (.01, h)], k, 28); lt(0, 0, h, [(r * .80, 0), (r * .80, .02), (.01, .02)], k2, 24)
def grass(g, x, y, z, n, h, spread, k=('xgrn', 'ivy1', 'ivy4')):
    for i in range(n): a = g.uniform(0, 2 * pi); q = g.uniform(.3, 1) * spread; l = h * g.uniform(.6, 1); cv([(x + cos(a) * q * .3, y + sin(a) * q * .3, z), (x + cos(a) * q * .6, y + sin(a) * q * .5, z + l * .6), (x + cos(a) * q * 1.3, y + sin(a) * q * .7 - .02, z + l)], .024, g.choice(k), 2, 4, .003)
def twig(g, w, k='bark', r=.05, y=-.14, z=.04, leaves=('ivy1', 'ivy2', 'ivy4'), n=14, size=.24):  # a branch along the upper edge of a wall
    P = curve([(-w / 2, y + .06, z + .06), (-w * .28, y - .05, z - .04), (0, y - .02, z + .05), (w * .27, y - .06, z - .05), (w / 2, y + .05, z + .08)], 5); m = len(P); tb(P, [r * (1 - .45 * i / m) for i in range(m)], k, 8)
    for i in range(n): q = Vector(P[(i * 7 + 2) % m]); s = -1 if i % 2 else 1; Gr.leaf(q + Vector((0, -.04, -.02)), (s * g.uniform(.3, 1), g.uniform(-.5, -.1), -g.uniform(.3, 1.2)), (g.uniform(-.3, .3), -1, .5), size * g.uniform(.8, 1.25), g.choice(leaves), .85)
    return P
def shroom(x, y, z, h, r, k, spots='xwht'):
    lt(x, y, z, [(r * .34, 0), (r * .24, h * .4), (r * .22, h)], 'xcre', 12); lt(x, y, z + h * .86, [(r * .3, .0), (r, -.02), (r * .98, r * .18), (r * .72, r * .52), (r * .3, r * .70), (.01, r * .74)], k, 20)
    for i in range(6): a = i * 1.05 + r * 9; q = .62 if i % 2 else .86; lump(x + cos(a) * r * q, y + sin(a) * r * q, z + h * .86 + r * (.60 if i % 2 else .34), (r * .12, r * .12, r * .09), spots, 8)
def bfly(k1, k2, s=1., tilt=18):  # looks up the wall
    with at(S(s)):
        for e in (-1, 1):
            with at(T(0, -.04, 0), S(e, 1, 1), R(tilt)):
                for P, k, q in (([(.02, .02), (.10, .30), (.42, .40), (.46, .22), (.32, .02), (.04, -.03)], k1, 0), ([(.03, .0), (.32, -.01), (.38, -.18), (.24, -.36), (.08, -.22)], k1, .012)):
                    P = [(p[0], p[2]) for p in curve([(a, 0, b) for a, b in P] + [(P[0][0], 0, P[0][1])], 3)[:-1]]; m = np.mean(P, 0); flat(P, .018, 'xblk', q); flat([tuple(m + (np.array(a) - m) * .76) for a in P], .030, k, q)
                flat(oval(.33, .27, .05, .04, 10), .036, k2); flat(oval(.25, -.20, .05, .05, 10), .036, k2, .012)
        tb([(0, -.05, -.22), (0, -.06, -.05), (0, -.06, .10), (0, -.05, .17)], [.012, .034, .038, .015], 'xblk', 8); [cv([(e * .01, -.06, .16), (e * .05, -.08, .26), (e * .11, -.08, .31)], .008, 'xblk', 2, 4) for e in (-1, 1)]
def beetle(k, s=1., spots=None, horn=0, k2='xblk'):  # on a wall, its head up, its back to -y
    with at(S(s)):
        lump(0, -.06, -.02, (.17, .12, .22), k, 18); lump(0, -.055, .21, (.11, .08, .08), k2, 12); lump(0, -.045, .30, (.07, .055, .05), k2, 10); bx(0, -.178, -.04, .012, .02, .34, k2)
        for e in (-1, 1):
            for z, d in ((.14, .10), (0, .0), (-.13, -.12)): tb([(e * .13, -.03, z), (e * .26, -.06, z + d * .6), (e * .33, -.005, z + d * 1.4)], .013, k2, 4)
            tb([(e * .03, -.05, .33), (e * .09, -.07, .42)], .008, k2, 4)
            if spots: [lump(e * a, -.06 - .12 * math.sqrt(max(0, 1 - (a / .17) ** 2 - ((b + .02) / .22) ** 2)), b, (.032, .014, .032), spots, 8) for a, b in ((.075, .08), (.105, -.06), (.05, -.14))]
        if horn: cv([(0, -.06, .32), (0, -.16, .50), (0, -.08, .66)], .035, k2, 4, 8, .008); cv([(0, -.12, .20), (0, -.24, .36), (0, -.20, .52)], .03, k2, 3, 8, .008)
def fish(k, k2, s=1.):  # to the left, flat against a wall
    with at(T(0, -.05, 0), S(s)):
        lump(-.04, -.03, 0, (.46, .08, .22), k, 18); flat([(.36, .02), (.66, .24), (.58, 0), (.66, -.24), (.36, -.02)], .05, k2); flat([(-.20, .16), (.02, .36), (.22, .12)], .04, k2); flat([(-.06, -.16), (.10, -.32), (.20, -.12)], .04, k2)
        lump(-.30, -.085, .05, (.05, .03, .05), 'xwht', 10); lump(-.31, -.112, .05, (.026, .015, .026), 'xblk', 8); [lump(x, -.03, 0, (.038, .088, h), k2, 12) for x, h in ((-.15, .222), (.13, .212))]; flat([(-.06, -.03), (.09, .035), (.07, -.03), (.09, -.10)], .03, k2, -.115)
def starf(k, s=1., k2='xcre'):
    with at(S(s)):
        for i in range(5): a = pi / 2 + i * 2 * pi / 5; tb([(0, -.03, 0), (cos(a) * .14, -.045, sin(a) * .14), (cos(a) * .30, -.02, sin(a) * .30)], [.09, .07, .02], k, 8); [lump(cos(a) * q, -.105 + q * .16, sin(a) * q, .016, k2, 6) for q in (.08, .15, .22)]
def bird(k, k2, x=0., y=0., z=0., s=1., turn=0):  # sits on z, looks to -y
    with at(T(x, y, z), R(turn), S(s)):
        lump(0, .02, .15, (.13, .16, .14), k, 14); lump(0, -.05, .13, (.10, .11, .10), k2, 12); lump(0, -.07, .31, (.095, .10, .095), k, 14); tb([(0, -.15, .30), (0, -.24, .285)], [.028, .003], 'xora', 6); tb([(0, .12, .14), (0, .30, .08)], [(.07, .02), (.05, .012)], k, 6)
        for e in (-1, 1): lump(e * .062, -.145, .335, .020, 'xblk', 8); lump(e * .125, .04, .15, (.03, .12, .08), k, 10); tb([(e * .05, -.02, .04), (e * .05, -.04, -.01)], .011, 'xora', 4)
def around(z, a): return Gr.around(z, a)
def spiral(z0, z1, n, off=0., turn=0.):  # round a column; at the height of its lamp it is behind it
    o = []
    for z in np.linspace(z0, z1, n): a = pi / 2 + turn + (z - 2.65) * 2 * pi / 1.62; p = Vector(around(z, a)); d = Vector((p.x, p.y, 0)).normalized(); o.append((p + d * off, d))
    return o
def doorway(n):  # points on the frame, up one side, over the top and down the other: place, which way is out, 0..1
    o = []
    for i in range(n):
        u = i / (n - 1); l = u * (2 * 3.0 + 3.9) - 4.95; e = -1 if l < 0 else 1; a = abs(l)
        o.append((Vector((e * 1.92, -.05, 4.95 - a)), Vector((e, 0, 0)), u) if a > 1.95 else (Vector((l, -.07, 3.11)), UP, u))
    return o
def jewel(x, y, z, h, r, tx, ty, a, b): I.crystal(x, y, h, r, tx, ty, C[a], C[b], z, 15)
def burst(g, n, h, r, a, b, lean=30, x=0., y=0., z=0., wall=False):  # crystals out of one spot; wall: out of a wall
    for i in range(n): t = i * 2.4; q = math.sqrt((i + .3) / n); l = h * (1.15 - .55 * q) * g.uniform(.85, 1.1); e = lean * q; tx, ty = -e * sin(t) + (90 if 0 else 0), e * cos(t); jewel(x + q * r * 1.5 * cos(t), y + (q * r * 1.5 * sin(t)) * (.5 if wall else 1), z, l, r * g.uniform(.75, 1.1), tx + (62 if wall else 0), ty, a, b)
def rock(x, y, z, r, k, sd, sq=.75): Mu.rock(x, y, z, r, k, sd, sq)
def picture(w, h, k, bg, f):
    def g():
        frame(w, h, k, bg)
        with at(T(0, -.045, 0)): f()
    return g
def one(f, *a, **k): return lambda: f(*a, **k)

# ------------------------------------------------------------------ bugs: a meadow one is very small in
def bugs():
    def a():
        g = random.Random(1); P = twig(g, 2.2, n=20, size=.26)
        for x, l, k in ((-.62, .42, 'xgrn'), (.55, .55, 'xyel')): tb([(x, -.17, .02), (x, -.18, -l)], .008, 'xcre', 4); lt(x, -.18, -l - .30, [(.01, 0), (.05, .05), (.075, .16), (.05, .27), (.015, .31)], k, 10); [ringz(x, -.18, -l - .30 + q, .068 if q < .2 else .055, .010, 'ivy1', 10, 4) for q in (.10, .16, .22)]
    def b():
        g = random.Random(2)
        for i in range(11): x = -.45 + i * .09; h = g.uniform(1.3, 3.1); q = g.uniform(-.30, .30); cv([(x, -.16, 0), (x + q * .15, -.15, h * .4), (x + q * .5, -.11, h * .75), (x + q * 1.3, -.10, h)], (.055, .012) if 0 else .045, ('ivy1', 'xgrn', 'ivy3', 'ivy4')[i % 4], 4, 5, .004)
        with at(T(.05, -.17, 1.55), R(-18, 'Y')): beetle('xred', .9, 'xblk')
        with at(T(-.28, -.17, .80), R(25, 'Y')): beetle('xyel', .6, 'xblk')
    def c(): g = random.Random(3); lump(0, 0, .0, (.33, .33, .10), 'moss', 18); shroom(-.05, .06, .05, .62, .27, 'xred'); shroom(.18, -.12, .05, .34, .16, 'xora'); shroom(-.20, -.15, .05, .24, .12, 'xred'); grass(g, 0, 0, .04, 9, .30, .28)
    def d():
        for i, k in enumerate(('xyel', 'xcre', 'xyel')): bx(0, 0, .22 + i * .25, .46, .44, .235, k); bx(0, 0, .335 + i * .25, .49, .47, .025, 'wood2'); bx(0, -.24, .22 + i * .25, .16, .03, .04, 'wood2')
        bx(0, 0, .88, .56, .54, .06, 'wood2'); [bx(x * .17, y * .16, .05, .06, .06, .10, 'wood2') for x in (-1, 1) for y in (-1, 1)]; bx(0, -.235, .13, .22, .03, .035, 'xblk')
        for x, y, z in ((.12, -.25, .30), (-.13, -.25, .50), (.10, -.10, .945), (-.12, -.25, .17)): lump(x, y, z, (.045, .032, .032), 'xyel', 8); bx(x, y, z, .018, .066, .066, 'xblk')
    def e():
        g = random.Random(5); r = .155
        for j in range(8):
            for i in range(-2, 3):
                x = i * r * 1.5; z = -.14 - j * r * 1.74 - (i % 2) * r * .87
                if abs(i) + j * .38 > 3.1 + g.uniform(-.5, .5): continue
                h = g.choice((.08, .12, .16)); P = [(x + r * .94 * cos(q), z + r * .94 * sin(q)) for q in np.linspace(0, 2 * pi, 6, False)]; flat(P, h, 'honey', -h / 2); flat([(x + (p - x) * .72, z + (q - z) * .72) for p, q in P], .02, 'honey3' if g.random() < .4 else 'honey2', -h)
        for x, z, l in ((-.24, -1.05, .30), (.22, -.95, .42), (0, -1.75, .30)): tb([(x, -.13, z), (x, -.15, z - l * .7), (x, -.15, z - l)], [.05, .03, .055], 'honey2', 8)
    def g_():
        g = random.Random(6); Gr.pot(.36, .42, 'clay')
        for x, y, h, r, e in ((-.04, .06, 2.25, .36, -.10), (.20, -.10, 1.62, .27, .22)):
            cv([(x * .3, y * .5, .36), (x + e * .3, y, h * .5), (x, y, h)], .04, 'ivy2', 4, 8); c = Vector((x, y - .06, h))
            with at(T(*c), R(-12, 'X')):
                for i in range(15): q = 2 * pi * i / 15; Gr.leaf((cos(q) * r * .42, -.02 - .02 * (i % 2), sin(q) * r * .42), (cos(q), -.15, sin(q)), (0, -1, 0), r * .72, 'xyel' if i % 2 else 'xora', .62)
                lump(0, -.03, 0, (r * .50, .06, r * .50), 'xdrk', 18); lump(0, -.07, 0, (r * .30, .04, r * .30), 'seed', 14)
            for z, s in ((.42, 1), (.60, -1)): Gr.leaf((x * .8, y, h * z), (s, -.4, .1), (0, -.3, 1), .42, 'ivy1', 1.1)
    def h(): g = random.Random(7); rock(0, .03, .22, .34, 'rock', 4, .85); lump(-.05, .0, .46, (.24, .23, .08), 'moss', 14); grass(g, .20, -.22, 0, 8, .55, .16); grass(g, -.24, -.14, 0, 6, .45, .12); at_(T(.04, -.30, .26), R(-32, 'X'), f=lambda: beetle('xred', .62, 'xblk')); at_(T(-.10, -.10, .53), R(-78, 'X'), R(40, 'Y'), f=lambda: beetle('xblu', .55, 'xyel'))
    def i():
        g = random.Random(8)
        with at(T(0, -.22, .24), R(90, 'Y')): lathe([(.17, -.92), (.22, -.90), (.21, -.3), (.225, .2), (.21, .9), (.16, .92)], C['bark'], 18); [lathe([(.01, e * .925), (.17, e * .925), (.17, e * .93), (.01, e * .93)][::int(e)], C['trunk'], 16) for e in (1,)]
        for x, w in ((-.55, .34), (.05, .42), (.62, .28)): lump(x, -.22, .42, (w, .18, .07), 'moss', 14)
        shroom(-.30, -.26, .44, .34, .17, 'xred'); shroom(-.08, -.16, .44, .22, .11, 'xred'); shroom(.52, -.24, .43, .26, .14, 'xora'); grass(g, -.72, -.32, .02, 8, .55, .16); grass(g, .80, -.30, .02, 7, .50, .14); at_(T(.22, -.42, .36), R(-30, 'X'), R(60, 'Y'), f=lambda: beetle('xtea', .62, None, 1)); at_(T(-.72, -.38, .36), R(-30, 'X'), R(-50, 'Y'), f=lambda: beetle('xred', .5, 'xblk'))
    def door():
        g = random.Random(9)
        for e in (-1, 1):
            cv([(e * 1.98, -.08, 0), (e * 1.88, -.09, .9), (e * 1.98, -.08, 1.8), (e * 1.90, -.10, 2.7), (e * 1.55, -.12, 3.14), (e * .8, -.12, 3.10), (0, -.12, 3.20)], .085, 'bark', 5, 8, .035); cv([(e * 1.86, -.10, 0), (e * 1.99, -.13, .8), (e * 1.86, -.12, 1.7), (e * 1.98, -.10, 2.6)], .05, 'trunk', 5, 6, .02)
            for x, z, l in ((1.95, 1.9, .5), (1.92, .9, .4)): cv([(e * x, -.1, z), (e * (x + l * .6), -.08, z + .20), (e * (x + l), -.06, z + .18)], .03, 'bark', 3, 5, .01)
            x = e * 1.40; tb([(x, -.14, 3.08), (x, -.19, 2.74)], .010, 'bark', 4); lt(x, -.19, 2.42, [(.06, 0), (.10, .02), (.11, .20), (.07, .27), (.075, .32)], 'glass', 14); lt(x, -.19, 2.74, [(.085, 0), (.085, .04), (.01, .05)], 'brass', 12); [lump(x + dx, -.19 - .10, z, .028, 'lampy', 8) for dx, z in ((-.03, 2.50), (.04, 2.58), (0, 2.65))]
        for p, d, u in doorway(34): s = g.choice((-1, 1)); Gr.leaf(p + Vector((0, -.10, 0)), d * g.uniform(.2, 1) + d.cross(Vector((0, 1, 0))) * s - UP * .3, (0, -1, .3), g.uniform(.18, .28), g.choice(('ivy1', 'ivy2', 'ivy4')), .8)
    def doorfl():
        g = random.Random(10)
        for i, (p, d, u) in enumerate(doorway(15)):
            if i % 3 == 1: at_(T(p.x + d.x * .06, -.20, p.z + d.z * .10), R(g.uniform(-40, 40), 'Y'), f=lambda k=('xblu', 'xora', 'xpnk')[i // 3 % 3]: bfly(k, 'xwht', .55, 26))
            else: Gr.flower(p + Vector((g.uniform(-.1, .1), -.20, g.uniform(-.05, .05))), (0, -1, .25), .12, g.choice(('flpink', 'flwht', 'flyel')))
    def pillar():
        Q = spiral(.70, 4.0, 27, .11); n = len(Q)
        for i, (p, d) in enumerate(Q): lump(*p, .125 - .03 * max(0, 1 - i / 6), ('xgrn', 'ivy4')[i % 2], 12); [tb([p - UP * .06 + d.cross(UP) * e * .05, p - UP * .13 - d * .05], .016, 'xora', 4) for e in (-1, 1) if i % 2 and i < n - 1]; i % 2 or lump(*(p + d * .10), .032, 'xyel', 6)
        p, d = Q[-1]; q = p + d * .05 + UP * .16; lump(*q, .165, 'xgrn', 16); s = d.cross(UP)
        for e in (-1, 1): lump(*(q + d * .13 + s * e * .065 + UP * .04), (.05, .05, .055), 'xwht', 10); lump(*(q + d * .175 + s * e * .065 + UP * .035), .024, 'xblk', 8); cv([tuple(q + UP * .13 + s * e * .05), tuple(q + UP * .28 + s * e * .10), tuple(q + UP * .33 + s * e * .18)], .012, 'xblk', 3, 5); lump(*(q + UP * .33 + s * e * .18), .028, 'xred', 8)
        for z, a in ((1.2, .3), (2.1, 2.6), (3.0, .9), (3.6, 2.2), (.9, 4.4)): p = Vector(around(z, a)); o = Vector((p.x, p.y, 0)); Gr.leaf(p, (o.y, -o.x, .3), o, .34, 'ivy1', 1)
    def pillarfl():
        for k, (z, a) in enumerate(((1.35, -pi / 2), (2.15, -.2), (3.45, -pi / 2 - .5), (3.95, .2), (1.75, pi), (2.9, pi + .2), (3.2, pi / 2))): p = Vector(around(z, a)); at_(T(*p), R(math.degrees(a) + 90), R(k * 47 % 60 - 30, 'Y'), f=lambda k=k: bfly(('xblu', 'xyel', 'xpnk', 'xora')[k % 4], 'xwht', .62, 30))
    def l():
        frame(1.7, 1.3, 'wood2', 'paper')
        for i in range(6): at_(T(-.50 + (i % 3) * .50, -.05, .92 - (i // 3) * .52), f=lambda i=i: bfly(('xblu', 'xyel', 'xred', 'xpnk', 'xtea', 'xora')[i], ('xwht', 'xora', 'xyel', 'xwht', 'xyel', 'xwht')[i], .52, 8)); [bx(-.50 + i * .50, -.045, z, .16, .02, .04, 'brass') for i in range(3) for z in (.16, .66)]
    def m():
        frame(1.7, 1.3, 'wood', 'paper')
        for i in range(6): at_(T(-.50 + (i % 3) * .50, -.05, .88 - (i // 3) * .52), f=lambda i=i: beetle(('xred', 'xtea', 'xvio', 'xblu', 'xyel', 'xgrn')[i], .52, ('xblk', None, 'xyel', None, 'xblk', None)[i], i in (1, 5)))
    def o():
        arm(); lt(0, -.50, -.92, [(.05, 0), (.20, .02), (.25, .10), (.20, .19), (.27, .20), (.29, .30), (.22, .39), (.27, .40), (.27, .50), (.18, .58), (.21, .59), (.18, .68), (.05, .76), (.03, .78)], 'honey2', 22); tb([(0, -.50, -.16), (0, -.50, .02)], .02, 'wood2', 6); lump(0, -.76, -.66, (.07, .04, .07), 'xblk', 12)
        for x, y, z in ((.12, -.74, -.56), (-.16, -.72, -.76), (.22, -.62, -.40), (-.06, -.78, -.50)): lump(x, y, z, (.045, .035, .032), 'xyel', 8); bx(x, y, z, .018, .072, .066, 'xblk'); lump(x, y - .02, z + .035, (.02, .04, .012), 'xwht', 6)
    def p():
        plinth(.42, .34, 'stone'); lump(0, 0, .60, (.40, .40, .30), 'xred', 24); lump(0, -.34, .54, (.20, .16, .17), 'xblk', 16); bx(0, .02, .885, .03, .62, .04, 'xblk')
        for e in (-1, 1): lump(e * .08, -.47, .60, .05, 'xwht', 10); lump(e * .085, -.51, .60, .024, 'xblk', 8); cv([(e * .07, -.42, .68), (e * .12, -.52, .82), (e * .20, -.54, .86)], .014, 'xblk', 3, 5); lump(e * .20, -.54, .86, .03, 'xblk', 8); [lump(e * x, y, .60 + .30 * math.sqrt(max(0, 1 - (x / .40) ** 2 - (y / .40) ** 2)), (.07, .07, .03), 'xblk', 10) for x, y in ((.15, -.14), (.22, .08), (.12, .25))]; [tb([(e * .30, y, .46), (e * .41, y * 1.15, .44), (e * .40, y * 1.2, .35)], .028, 'xblk', 6) for y in (-.18, .02, .20)]
    def q():
        g = random.Random(4); plinth(.42, .30, 'wood2'); lump(0, .02, .62, (.40, .40, .40), 'ivy1', 20, .08, 4, 2)
        for i in range(12): z = 1 - 1.4 * (i + .5) / 12; a = i * 2.4; r = math.sqrt(1 - z * z); o = Vector((r * cos(a), r * sin(a), z)); Gr.flower(Vector((0, .02, .62)) + o * .42, o, .09, g.choice(('flwht', 'flyel', 'flpink')))
        for a, z, k in ((-1.7, .72, 'xblu'), (-.5, .92, 'xora'), (-2.7, .95, 'xpnk'), (1.4, .80, 'xyel')): r = .42 * math.sqrt(max(0, 1 - ((z - .62) / .42) ** 2)) + .02; at_(T(r * cos(a), .02 + r * sin(a), z), R(math.degrees(a) + 90), R(-25, 'X'), f=lambda k=k: bfly(k, 'xwht', .55, 28))
    def v(): at_(T(0, -.06, .68), f=lambda: bfly('xblu', 'xpal', 1.75, 10)); at_(T(-1.25, -.05, .55), R(18, 'Y'), f=lambda: bfly('xora', 'xyel', .92, 14)); at_(T(1.25, -.05, .80), R(-20, 'Y'), f=lambda: bfly('xpnk', 'xwht', .92, 14))
    def f():
        g = random.Random(12)
        for i in range(9): x = -.95 + i * .24; Gr.flower((x, -.24 - .05 * (i % 2), -.04 + .10 * sin(i * 2.3)), (0, -1, .3), .125, ('flwht', 'flpink', 'flyel')[i % 3])
    return dict(a=a, b=b, c=c, d=d, e=e, g=g_, h=h, i=i, door=door, doorfl=doorfl, pillar=pillar, pillarfl=pillarfl, l=l, m=m, o=o, p=p, q=q, v=v, f=f, x=one(bfly, 'xblu', 'xwht', .72, 24), y=one(bfly, 'xyel', 'xora', .60, 24), z=one(beetle, 'xred', .60, 'xblk'))
def at_(*M, f):
    with at(*M): f()

# ------------------------------------------------------------------ sea life: the bottom of the sea
def coral(x, y, z, l, r, k, sd, n=2): Mu.coral(x, y, z, l, r, k, sd, n)
def shell(x, y, z, r, k, k2, tilt=0):  # a scallop, upright
    with at(T(x, y, z), R(tilt, 'Y')):
        for i in range(7): a = math.radians(30 + 20 * i); tb([(0, -.02, 0), (cos(a) * r * .55, -.05, sin(a) * r * .55), (cos(a) * r, -.02, sin(a) * r)], [r * .06, r * .13, r * .13], k if i % 2 else k2, 6)
        bx(0, -.02, 0, r * .5, .05, r * .16, k)
def octo(k, k2):  # sits on the front of a column, its arms go around it
    lump(0, -.40, 1.92, (.24, .21, .27), k, 20); lump(0, -.36, 1.70, (.19, .16, .14), k, 16)
    for e in (-1, 1): lump(e * .10, -.565, 1.80, (.062, .04, .07), 'xwht', 12); lump(e * .095, -.60, 1.795, (.032, .02, .042), 'xblk', 8); lump(e * .16, -.53, 1.70, (.03, .015, .02), 'xred', 8)
    cv([(-.04, -.555, 1.69), (0, -.565, 1.67), (.04, -.555, 1.69)], .010, 'xblk', 2, 4)
    for i in range(8):
        e = -1 if i % 2 else 1; j = i // 2; z1 = (1.35, 1.10, .82, 2.15)[j]; m = 13; P = []
        for q in range(m): t = q / (m - 1); a = -pi / 2 + e * (.10 + t * (2.3, 2.0, 1.5, 2.2)[j]); p = Vector(around(1.62 + (z1 - 1.62) * t + .05 * sin(t * 9 + i), a)); d = Vector((p.x, p.y, 0)).normalized(); P.append(tuple(p + d * (.06 + .06 * (1 - t))))
        tb(P, [.075 * (1 - t / (m - 1)) + .014 for t in range(m)], k, 7); [lump(*(Vector(P[q]) - UP * .05 * (1 - q / m) + Vector((P[q][0], P[q][1], 0)).normalized() * .04), .020, k2, 6) for q in range(2, m - 2, 3)]
def sea():
    def a():  # a net with floats
        X = np.linspace(-1.1, 1.1, 9); f_ = lambda x, t: (x * (1 - .06 * t), -.20 + .10 * (t > .1) + .02 * sin(x * 5), .08 - t * (.95 - .55 * (x / 1.1) ** 2) - .02)
        for x in X: tb([f_(x, t) for t in np.linspace(0, 1, 5)], .011, 'ropec', 4)
        for t in np.linspace(0, 1, 6): tb([f_(x, t) for x in X], .018 if t in (0, 1) else .011, 'ropec', 4)
        for x, k in ((-1.0, 'xora'), (-.45, 'xtea'), (.12, 'xora'), (.62, 'xtea')): p = f_(x, 1); lump(p[0], -.14, p[2] - .06, .095, k, 14)
        at_(T(.30, -.13, -.42), R(20, 'Y'), f=lambda: starf('xora', .8)); shell(-.42, -.13, -.45, .16, 'xpnk', 'xcre', -15)
    def b():
        g = random.Random(2)
        for i in range(8): x = -.42 + i * .12; h = g.uniform(1.3, 3.2); P = [(x + .11 * sin(t * h * 2.6 + i), -.12 - .03 * (i % 3), h * t) for t in np.linspace(0, 1, 13)]; tube(P, [((.085 if i % 2 else .06) * (1 - t ** 3) + .006, .012) for t in np.linspace(0, 1, 13)], C[('ivy1', 'kelp', 'ivy2', 'moss')[i % 4]], 6, up=(0, 1, 0))
        at_(T(.10, -.20, 1.45), S(-1, 1, 1), f=lambda: fish('xora', 'xwht', .5)); at_(T(-.12, -.20, 2.15), f=lambda: fish('xyel', 'xblu', .42)); rock(-.25, -.12, .08, .20, 'rock', 3); rock(.24, -.12, .06, .17, 'roc', 5)
    def c(): rock(0, 0, .10, .30, 'rock', 3, .6); coral(-.04, .04, .18, .27, .06, 'xpnk', 4); coral(.17, -.10, .14, .15, .042, 'xora', 9); at_(T(-.12, -.27, .15), R(-35, 'X'), f=lambda: starf('xyel', .5, 'xora'))
    def d():
        lt(0, 0, 0, [(.20, 0), (.20, .04), (.13, .08), (.12, .62), (.18, .68), (.18, .76), (.01, .80)], 'iron2', 18)
        for i in range(4): ringz(.004 * i, 0, .20 + i * .075, .165, .042, 'ropec', 16, 6)
        cv([(.16, 0, .22), (.24, -.08, .10), (.18, -.20, .035), (-.02, -.24, .035), (-.20, -.14, .035)], .04, 'ropec', 4, 6)
    def e():
        for j, (x, l) in enumerate(((-.30, 1.45), (.02, 1.85), (.32, 1.25))):
            tb([(x, -.05, .15), (x, -.20, .10), (x, -.12, -.1), (x, -.11, -l)], .014, 'ropec', 5)
            for q in range(4):
                z = -.28 - q * (l - .3) / 3.2; w = (q + j) % 4
                if w == 0: at_(T(x, -.12, z), f=lambda: starf('xora', .55))
                elif w == 1: shell(x, -.13, z - .06, .15, 'xpnk', 'xcre')
                elif w == 2: lump(x, -.14, z, .085, 'xtea', 12); ringz(x, -.14, z, .086, .010, 'ropec', 10, 4)
                else: lt(x, -.14, z - .10, [(.02, 0), (.07, .03), (.07, .09)], 'xred', 12); lt(x, -.14, z - .01, [(.07, 0), (.07, .06), (.02, .09)], 'xwht', 12)
    def g_():
        rock(0, .04, .14, .40, 'rock', 6, .6); coral(-.06, .06, .22, .62, .10, 'xora', 12, 3)
        for x, y, h, r in ((.22, -.12, .95, .085), (.33, .02, .70, .07), (.12, -.24, .60, .07), (-.26, -.20, .50, .075)): lt(x, y, .10, [(r * .7, 0), (r, h * .6), (r * 1.25, h), (r * .85, h), (r * .7, h - .12), (.01, h - .13)], 'xvio', 14)
    def h():
        lump(0, .02, .05, (.38, .34, .06), 'sandy', 18)
        for up in (0, 1):
            with at(T(0, .22, .20), R(-52 if up else 4, 'X')):
                for i in range(7): x = (i - 3) * .105; w = math.sqrt(1 - (x / .42) ** 2); cv([(x * .4, 0, .02 * up), (x * .9, -.24 * w, .10 if up else -.07), (x * 1.05, -.46 * w, .02 + .035 * (i % 2))], .068, 'xlil' if i % 2 else 'xvio', 3, 7, .05)
        lump(0, .0, .22, (.28, .20, .06), 'xpnk', 16); lump(0, -.06, .33, .095, 'xwht', 18)
    def i():  # a tank
        bx(0, -.22, .24, 1.86, .42, .48, 'seap'); bx(0, -.22, .49, 1.92, .46, .05, 'steel2'); bx(0, -.03, .92, 1.80, .03, .82, 'deep2'); bx(0, -.22, .55, 1.80, .38, .08, 'sandy'); bx(0, -.22, 1.34, 1.92, .46, .06, 'steel2')
        for x in (-.92, .92): [bx(x, y, .92, .04, .04, .82, 'steel2') for y in (-.42, -.03)]
        g = random.Random(5); [cv([(x, -.12, .56), (x + .04, -.12, .56 + h_ * .5), (x - .03, -.12, .56 + h_)], .030, 'ivy2' if q % 2 else 'ivy1', 4, 5, .006) for q, (x, h_) in enumerate(((-.80, .55), (-.72, .40), (-.10, .62), (-.02, .45), (.06, .56), (.78, .60), (.84, .38)))]
        coral(-.45, -.24, .57, .13, .032, 'xpnk', 3); coral(.42, -.24, .57, .15, .034, 'xora', 8); rock(.15, -.26, .60, .11, 'rock', 2)
        for x, z, k, k2, s, e in ((-.55, 1.12, 'xora', 'xwht', .34, 1), (.18, .98, 'xyel', 'xblu', .30, 1), (.62, 1.16, 'xblu', 'xyel', .28, -1), (-.22, .86, 'xpnk', 'xwht', .24, -1)): at_(T(x, -.24, z), S(e, 1, 1), f=lambda: fish(k, k2, s))
    def door():
        g = random.Random(9); D = doorway(29); tb([tuple(p + d * .01) for p, d, u in D if u <= .5], .075, 'xpnk', 7); tb([tuple(p + d * .01) for p, d, u in D if u >= .5], .075, 'xpnk', 7)
        for i, (p, d, u) in enumerate(D):
            k = ('xpnk', 'xora', 'xpnk', 'xvio')[i % 4]; o = d.cross(Vector((0, 1, 0)))
            for j in range(2): l = g.uniform(.20, .38) * (.7 if d.z else 1); w = d * l * (1 if j else .25) + o * g.uniform(-.22, .22) + Vector((0, -g.uniform(.05, .16), 0)); tb([tuple(p), tuple(p + w * .6), tuple(p + w)], [.052, .042, .038], k, 6); lump(*(p + w), .048, k, 8)
        for e in (-1, 1): rock(e * 1.98, -.10, .10, .26, 'rock', 5 + e, .7); lump(e * 1.98, -.22, .62, (.16, .14, .16), 'xtea', 14, .10, 9, 3)
    def doorfl():
        for x, z, k, k2, s, e in ((-2.02, 2.30, 'xyel', 'xblu', .62, 1), (1.98, 1.55, 'xora', 'xwht', .62, -1), (-.62, 3.22, 'xblu', 'xyel', .55, -1), (.85, 3.20, 'xora', 'xwht', .55, 1), (-1.96, 1.15, 'xora', 'xwht', .50, -1)): at_(T(x, -.24, z), S(e, 1, 1), f=lambda: fish(k, k2, s))
        for x, z, k in ((-1.95, 1.72, 'xred'), (1.96, 2.28, 'xyel'), (1.94, .95, 'xred'), (1.5, 3.12, 'xred'), (-1.45, 3.12, 'xyel')): at_(T(x, -.18, z), R(x * 30, 'Y'), f=lambda: starf(k, .72))
        shell(.08, -.20, 3.06, .24, 'xcre', 'xpnk')
    def pillar(): [tb([tuple(p) for p, d in spiral(z0, z1, n, .02, t)], .042, 'ropec', 6) for z0, z1, n, t in ((.10, 4.75, 56, 0),)]; g = random.Random(3); [tb([tuple(p) for p, d in spiral(z0, z0 + .30, 24, .02, k)], .042, 'ropec', 6) for z0, k in ()]; [ringz_(z, 'ropec') for z in (.56, .64, 4.50, 4.58)]; at_(T(0, -.27, 3.45), R(12, 'Y'), f=lambda: starf('xora', .8)); at_(T(.27, 0, 1.6), R(90), f=lambda: starf('xyel', .8, 'xora')); at_(T(-.27, 0, 2.7), R(-90), f=lambda: starf('xred', .8))
    def l():
        with at(T(0, 0, .70)):
            plate(0, -.01, 0, .56, .03, 'deep2', 30); ringy(0, -.06, 0, .60, .085, 'brass', 28, 8); [lump(.60 * cos(q), -.15, .60 * sin(q), .032, 'goldy', 8) for q in np.linspace(0, 2 * pi, 8, False)]
            flat([(-.42, -.34), (.42, -.34), (.20, -.50), (-.20, -.50)], .04, 'sandy', -.05); [cv([(x, -.07, -.38), (x + .05, -.07, -.1), (x - .03, -.07, h_)], .035, k, 3, 5, .008) for x, h_, k in ((-.30, .20, 'ivy1'), (-.20, .02, 'ivy2'), (.34, .12, 'ivy1'))]; at_(T(-.02, -.07, .12), f=lambda: fish('xora', 'xwht', .56)); at_(T(.18, -.07, -.20), S(-1, 1, 1), f=lambda: fish('xyel', 'xblu', .36))
    def m():
        with at(T(0, -.08, .70)):
            ringy(0, 0, 0, .50, .055, 'wood', 24, 8); ringy(0, 0, 0, .20, .04, 'wood', 14, 6); plate(0, -.02, 0, .12, .06, 'brass', 18)
            for j in range(8): q = j * pi / 4; tb([(.10 * cos(q), 0, .10 * sin(q)), (.50 * cos(q), 0, .50 * sin(q)), (.60 * cos(q), 0, .60 * sin(q)), (.68 * cos(q), 0, .68 * sin(q))], [.025, .03, .04, .028], 'wood2', 7)
    def o():
        arm(); tb([(0, -.50, .02), (0, -.50, -.20)], .008, 'brass', 4); lt(0, -.50, -.56, [(.20, .02), (.27, .0), (.28, .10), (.22, .26), (.10, .35), (.01, .37)], 'xlil', 22); lt(0, -.50, -.55, [(.01, .03), (.20, .03), (.20, .0)], 'xpnk', 18); g = random.Random(4)
        for j in range(9): q = j * 2 * pi / 9; r = .20; l_ = g.uniform(.35, .62); cv([(r * cos(q), -.50 + r * sin(q), -.55), (r * cos(q) * 1.1 + .03, -.50 + r * sin(q) * 1.1, -.55 - l_ * .4), (r * cos(q) - .03, -.50 + r * sin(q), -.55 - l_)], .014, 'xpnk' if j % 2 else 'xlil', 4, 5, .005)
    def p():  # a chest full of gold
        bx(0, 0, .24, .74, .48, .44, 'wood'); [bx(x, 0, .24, .07, .50, .46, 'brass') for x in (-.30, .30)]; bx(0, 0, .45, .78, .52, .05, 'brass')
        with at(T(0, .22, .48), R(-62, 'X')):
            with at(T(0, -.24, 0), R(90, 'Y')): lathe([(.01, -.37), (.24, -.37), (.24, .37), (.01, .37)], C['wood'], 18); [lathe([(.25, x - .035), (.255, x), (.25, x + .035)], C['brass'], 18) for x in (-.30, .30)]
        lump(0, -.02, .46, (.32, .20, .13), 'goldy', 18, .12, 7, 1); g = random.Random(6)
        for j in range(14): x, y = g.uniform(-.27, .27), g.uniform(-.19, .10); at_(T(x, y, .53 + .06 * (1 - abs(x) * 3)), R(g.uniform(-50, 50), 'X'), R(g.uniform(-40, 40), 'Y'), f=lambda: lathe([(.01, 0), (.055, 0), (.055, .016), (.01, .016)], C['gold'], 12))
        jewel(.16, -.12, .52, .14, .05, 20, 25, 'xred', 'xpnk'); jewel(-.14, -.10, .54, .13, .05, 10, -25, 'xtea', 'xpal'); lump(.02, -.18, .56, .05, 'xwht', 10); lump(0, -.27, .30, (.07, .03, .08), 'brass', 10)
    def q():  # a diver's helmet on a crate
        bx(0, 0, .24, .56, .56, .46, 'trunk'); [bx(x * .25, y * .285, .24, .08, .03, .48, 'wood2') for x in (-1, 1) for y in (-1, 1)]; [bx(0, y * .285, z, .56, .03, .08, 'wood2') for z in (.05, .43) for y in (-1, 1)]
        lt(0, 0, .48, [(.32, 0), (.33, .05), (.24, .13), (.22, .17), (.24, .19), (.24, .23)], 'goldy', 24); lump(0, 0, .92, (.28, .28, .29), 'copperp', 24); [lump(.29 * cos(q), .29 * sin(q), .56, .025, 'copperp', 6) for q in np.linspace(0, 2 * pi, 10, False)]
        for t, x, y in ((0, 0, -.26), (75, .26, -.07), (-75, -.26, -.07)): at_(T(x, y, .93), R(t), f=lambda: (plate(0, .0, 0, .115, .03, 'xblk', 16), ringy(0, -.035, 0, .125, .024, 'goldy', 16, 6), [bx(d_, -.05, 0, .014, .014, .22, 'goldy') for d_ in (-.045, .045)]))
        lt(0, 0, 1.19, [(.07, 0), (.07, .06), (.03, .08)], 'goldy', 12)
    def v():  # a whale
        P = [(p[0], p[2]) for p in curve([(-1.35, 0, .42), (-1.22, 0, .86), (-.70, 0, 1.12), (0, 0, 1.06), (.62, 0, .72), (1.02, 0, .62), (1.22, 0, .92), (1.50, 0, 1.10), (1.40, 0, .78), (1.52, 0, .50), (1.20, 0, .50), (.80, 0, .30), (.20, 0, .12), (-.60, 0, .06), (-1.20, 0, .16)], 4)]; flat(P, .12, 'xblu', -.06); lump(-.52, -.08, .60, (.72, .10, .40), 'xblu', 22)
        flat([(p[0], p[2]) for p in curve([(-1.33, 0, .36), (-.80, 0, .34), (-.20, 0, .36), (.70, 0, .30), (.20, 0, .13), (-.60, 0, .07), (-1.20, 0, .17)], 3)], .22, 'xwht', -.10); [cv([(-1.18 + j * .10, -.215, .14 - j * .010), (-1.0 + j * .16, -.215, .26)], .009, 'xpal', 2, 4) for j in range(8)]
        lump(-.98, -.17, .52, (.055, .03, .06), 'xwht', 10); lump(-.99, -.195, .52, (.03, .015, .035), 'xblk', 8); flat([(-.42, .34), (-.10, .28), (.02, -.02), (-.24, .06)], .05, 'xnav', -.24)
        for e in (-1, 1): cv([(-.62, -.08, 1.10), (-.62 + e * .06, -.08, 1.34), (-.62 + e * .24, -.08, 1.42), (-.62 + e * .32, -.08, 1.28)], .035, 'xpal', 4, 6, .02)
    def f():
        for j in range(7): x = -.95 + j * .32; z = -.10 - .24 * (j % 2) - .1 * sin(j); j % 3 == 1 and at_(T(x, -.24, z - .1), f=lambda: starf('xred', .6)); j % 3 == 0 and shell(x, -.24, z - .12, .16, 'xcre', 'xpnk'); j % 3 == 2 and at_(T(x, -.24, z - .1), f=lambda: fish('xyel', 'xblu', .42))
    return dict(a=a, b=b, c=c, d=d, e=e, g=g_, h=h, i=i, door=door, doorfl=doorfl, pillar=pillar, pillarfl=one(octo, 'xred', 'xcre'), l=l, m=m, o=o, p=p, q=q, v=v, f=f, x=one(fish, 'xora', 'xwht', .72), y=one(starf, 'xred', .85), z=one(fish, 'xyel', 'xblu', .60))
def ringz_(z, k, r=.04, off=.02): P = [Vector(around(z, a)) for a in np.linspace(0, 2 * pi, 29)]; tb([tuple(p + Vector((p.x, p.y, 0)).normalized() * off) for p in P], r, k, 6)  # once around a column

# ------------------------------------------------------------------ animals: a forest lodge
def owl(x, y, z, s=1., k='xdrk', k2='fur_fen'):
    with at(T(x, y, z), S(s)):
        lump(0, 0, .26, (.20, .18, .27), k, 18); lump(0, -.06, .23, (.15, .14, .21), k2, 16); lump(0, -.01, .58, (.20, .17, .17), k, 18); [flat([(x_ - .025, z_), (x_ + .025, z_), (x_, z_ - .04)], .02, k, -.195 + abs(z_ - .23) * .10) for z_ in (.34, .25, .16) for x_ in (-.05, .05)]
        for e in (-1, 1): plate(e * .085, -.135, .59, .085, .035, k2, 16); lump(e * .085, -.17, .59, (.052, .03, .052), 'xyel', 12); lump(e * .085, -.195, .59, (.028, .015, .03), 'xblk', 8); tb([(e * .12, -.02, .68), (e * .19, -.03, .84)], [.055, .004], k, 6); lump(e * .19, .02, .27, (.055, .13, .20), k, 12); tb([(e * .07, -.10, .02), (e * .07, -.17, .0)], .025, 'xora', 5)
        tb([(0, -.17, .56), (0, -.225, .50)], [.03, .004], 'xora', 6)
def conetree(x, y, z, h, r, sd, k=('pine', 'ivy3')):
    lt(x, y, z, [(r * .18, 0), (r * .12, h * .3)], 'bark', 10)
    for j in range(4):
        q = 1 - j * .22; z0 = z + h * (.16 + j * .195); m = 14; V = [(x, y, z0 + h * .30)] + [(x + r * q * (1 if i % 2 else .78) * cos(2 * pi * i / m + j), y + r * q * (1 if i % 2 else .78) * sin(2 * pi * i / m + j), z0 - (.05 * h * q if i % 2 else 0)) for i in range(m)] + [(x, y, z0 + .06 * h)]
        st.B.add(V, [(0, 1 + i, 1 + (i + 1) % m) for i in range(m)] + [(m + 1, 1 + (i + 1) % m, 1 + i) for i in range(m)], C[k[j % 2]], None, False)
def pawflat(k, s=1., d=.03):
    flat(oval(0, -.05, .12 * s, .10 * s, 14), d, k, -d / 2); [flat(oval(x * s, z * s, .042 * s, .06 * s, 10), d, k, -d / 2) for x, z in ((-.135, .07), (-.05, .14), (.05, .14), (.135, .07))]
def feather(k, k2, s=1.):
    with at(S(s)):
        P = [(p[0], p[2]) for p in curve([(0, 0, -.30), (.09, 0, -.12), (.10, 0, .12), (0, 0, .34), (-.09, 0, .12), (-.08, 0, -.12), (0, 0, -.30)], 3)[:-1]]; flat(P, .025, k, -.03); flat([(x * .9, z) for x, z in P if z > .1], .032, k2, -.03); tb([(0, -.05, -.46), (0, -.05, .28)], [.012, .005], 'xcre', 4)
def wingrelief(k, n=9, l=1.35, up=24, w=.13):  # one wing to the right, feathers in three rows
    for r, (kk, ll, y, m) in enumerate(((k[0], 1., -.02, n), (k[1], .72, -.045, n), (k[2], .45, -.07, n - 1))):
        for i in range(m): t = i / (m - 1); a = math.radians(up - 100 * t); x0, z0 = l * .55 * (1 - t) + .04, .10 * (1 - t) ** 2 + (1 - t) * .16; q = l * ll * (.52 + .10 * sin(pi * t)); dx, dz = cos(a), sin(a); nx, nz = -dz * w * .52, dx * w * .52; e = (x0 + dx * q, z0 + dz * q); flat([(x0 - nx, z0 - nz), (e[0] - nx - dx * w * .4, e[1] - nz - dz * w * .4), e, (e[0] + nx - dx * w * .4, e[1] + nz - dz * w * .4), (x0 + nx, z0 + nz)], .03, kk, y - .002 * (i % 2))
def animals():
    OAK = ('xora', 'ivy2', 'xyel', 'ivy1', 'xred')
    def a(): g = random.Random(1); twig(g, 2.2, 'bark', .06, leaves=OAK, n=20, size=.25); bird('xblu', 'xora', -.35, -.16, .05, .85, 20); bird('xred', 'xcre', .30, -.16, .05, .8, -25)
    def b():
        P = [(0, -.17, 0), (.04, -.17, 1.2), (-.03, -.16, 2.4), (.02, -.15, 3.5)]; cv(P, .155, 'birch', 4, 12, .10); g = random.Random(2)
        for j in range(13): z = .25 + j * .25; a_ = g.uniform(-2.4, -.7); r = .155 - .055 * z / 3.5 + .003; x = .03 * sin(z * 1.7); tb([(x + r * cos(a_ - .25), -.165 + r * sin(a_ - .25), z), (x + r * cos(a_ + .25), -.165 + r * sin(a_ + .25), z + .01)], .016, 'xblk', 4)
        for z, e, l_ in ((1.9, 1, .42), (2.5, -1, .45), (3.0, 1, .36)): cv([(0, -.16, z), (e * l_ * .5, -.13, z + .18), (e * l_, -.10, z + .26)], .035, 'birch', 3, 6, .012); [Gr.leaf((e * l_ * (.55 + q * .15), -.13, z + .20 + q * .02), (e * (.5 - q * .4), -.2, -1 + q), (0, -1, .3), .21, OAK[(q + int(z * 4)) % 5], .85) for q in range(4)]
        with at(T(-.02, -.32, 1.45)): lump(0, 0, 0, (.08, .08, .15), 'xblk', 12); lump(0, .02, .20, (.075, .08, .075), 'xred', 12); tb([(0, .08, .19), (0, .16, .17)], [.02, .004], 'xblk', 5); lump(0, -.055, -.02, (.055, .04, .10), 'xwht', 10); tb([(0, .02, -.12), (0, .10, -.26)], [.035, .012], 'xblk', 5)
    def c():
        g = random.Random(3); lump(0, .02, 0, (.33, .31, .09), 'moss', 18); lump(0, 0, .22, (.20, .25, .17), 'xdrk', 16)
        for j in range(44): z = 1 - 1.15 * (j + .5) / 44; t = j * 2.4; r = math.sqrt(1 - z * z); o = Vector((r * cos(t), r * sin(t) + .12, z)); p = Vector((0, .03, .22)); q = p + Vector((o.x * .19, o.y * .24, o.z * .16)); o.y > -.70 and tb([tuple(q), tuple(q + o * .10 + Vector((0, .04, 0)))], [.020, .002], 'fur_fen', 4)
        lump(0, -.24, .17, (.10, .13, .09), 'fur_fen', 12); lump(0, -.365, .18, .028, 'xblk', 8); [lump(e * .055, -.31, .235, .018, 'xblk', 8) for e in (-1, 1)]; [lump(e * .10, -.17, .27, .035, 'fur_fen', 8) for e in (-1, 1)]; grass(g, .22, .10, .04, 6, .34, .10); shroom(-.24, .04, .04, .20, .10, 'xora')
    def d(): lump(0, 0, .02, (.26, .26, .08), 'moss', 16); conetree(0, 0, .03, .98, .27, 2)
    def e():  # a ring with a web in it, feathers below
        tb([(0, -.08, .13), (0, -.20, .10), (0, -.12, -.12)], .012, 'ropec', 4); ringy(0, -.10, -.46, .34, .030, 'wood2', 22, 6); W_ = [(.33 * cos(q), -.10, -.46 + .33 * sin(q)) for q in np.linspace(0, 2 * pi, 10, False)]; [tb([W_[j], W_[(j + 3) % 10]], .006, 'xcre', 4) for j in range(10)]; lump(0, -.11, -.46, .04, 'xtea', 10)
        for x, l_, k in ((-.24, .30, 'xred'), (0, .55, 'xblu'), (.24, .34, 'xyel')): z = -.46 - math.sqrt(.34 ** 2 - x * x); tb([(x, -.10, z), (x, -.10, z - l_)], .008, 'ropec', 4); lump(x, -.10, z - l_ * .5, .036, 'xora', 8); lump(x, -.10, z - l_ * .5 - .08, .028, 'xtea', 8); at_(T(x, -.07, z - l_ - .26), R(180, 'Y'), f=lambda: feather(k, 'xcre', .85))
    def g_(): rock(.10, -.22, .06, .16, 'rock', 3); lump(0, 0, .02, (.42, .42, .10), 'moss', 20); conetree(0, .03, .04, 2.55, .43, 5); shroom(-.24, -.26, .05, .20, .10, 'xred')
    def h():
        lt(0, 0, 0, [(.36, 0), (.31, .06), (.28, .24), (.29, .52), (.01, .52)], 'bark', 18); lt(0, 0, .52, [(.26, 0), (.26, .012), (.01, .012)], 'trunk', 18); [ringz(0, 0, .533, r, .006, 'bark', 14, 4) for r in (.09, .17)]; [tb([(.26 * cos(q), .26 * sin(q), .10), (.38 * cos(q), .38 * sin(q), .02)], [.08, .04], 'bark', 6) for q in (-2.6, -1.7, -.5, .8, 2.2)]
        owl(0, 0, .53, .95); lump(-.20, -.18, .30, (.10, .10, .08), 'moss', 10); shroom(.27, -.20, .02, .20, .10, 'xora')
    def i():  # a fence with two little houses for birds
        g = random.Random(6); [bx(x, -.16, .42, .09, .09, .84, 'wood2') for x in (-.80, 0, .80)]; [bx(0, -.21, z, 1.86, .04, .13, 'wood') for z in (.30, .62)]
        for x, k, k2 in ((-.80, 'xred', 'xcre'), (.80, 'xblu', 'xyel')): bx(x, -.16, .99, .26, .24, .30, k2); flat([(x - .20, 1.12), (x + .20, 1.12), (x, 1.36)], .32, k, -.16); lump(x, -.285, 1.03, (.05, .012, .05), 'xblk', 10); tb([(x, -.28, .93), (x, -.36, .93)], .012, 'wood2', 5)
        bird('xyel', 'xcre', -.12, -.16, .84, .72, 25); [grass(g, x, -.28, 0, 7, .42, .16) for x in (-.52, .10, .52)]; [Gr.flower((x, -.36, .34), (0, -1, .5), .07, 'flwht') or tb([(x, -.33, 0), (x, -.35, .34)], .009, 'stem', 4) for x in (-.36, .30, .68)]
    def door():
        g = random.Random(9)
        for e in (-1, 1):
            cv([(e * 1.97, -.13, 0), (e * 1.93, -.13, 1.1), (e * 1.97, -.13, 2.2), (e * 1.95, -.13, 3.30)], .135, 'bark', 3, 10, .115); [tb([(e * 1.97, -.13, .16), (e * (1.97 + dx), -.13 - dy, .02)], [.10, .035], 'bark', 6) for dx, dy in ((.24, .02), (.12, .14), (-.10, .10))]; lump(e * 1.97, -.20, .55, (.10, .07, .20), 'moss', 10); lump(e * 1.95, -.13, 3.31, (.12, .12, .03), 'trunk', 12)
            for k, z in enumerate((1.15, 1.32, 1.47)): lump(e * (1.85 + .05 * k), -.25, z, (.11 - .015 * k, .09, .028), 'xora' if k % 2 else 'xcre', 10)
        with at(T(0, -.15, 3.14), R(90, 'Y')): lathe([(.01, -2.18), (.115, -2.18), (.12, -.8), (.11, .4), (.12, 2.18), (.01, 2.18)], C['bark'], 12)
        for x, w in ((-1.35, .42), (-.2, .55), (1.1, .48)): lump(x, -.15, 3.24, (w, .10, .05), 'moss', 12)
    def doorfl():
        g = random.Random(4)
        for i_, (p, d, u) in enumerate(doorway(24)): Gr.leaf(p + Vector((d.x * .12, -.22, .05)), (d.x + g.uniform(-.5, .5), -.2, -g.uniform(.3, 1)), (0, -1, .3), g.uniform(.20, .28), OAK[i_ % 5], .85)
        for x, k, k2, t in ((-1.0, 'xblu', 'xora', 15), (.35, 'xyel', 'xcre', -10), (1.55, 'xred', 'xcre', -20)): bird(k, k2, x, -.15, 3.27, .9, t)
        lt(-.38, -.16, 3.24, [(.10, 0), (.18, .05), (.21, .12), (.17, .11), (.12, .06), (.01, .05)], 'wood2', 14); [lump(-.38 + x, -.16 + y, 3.34, (.04, .04, .055), 'xpal', 8) for x, y in ((-.06, 0), (.06, -.02), (0, .06))]
    def pillar():
        g = random.Random(6); Gr.strand([tuple(p) for p, d in spiral(.08, 4.65, 44)], .030, .085, .20, g, lambda p: Vector((p.x, p.y, 0)), OAK, Gr.lampside)
        for z, a_ in ((.62, -1.9), (.86, -1.6), (1.08, -1.95), (1.5, .3), (1.7, .0), (3.4, -1.4), (3.6, -1.7)): p = Vector(around(z, a_)); lump(*p, (.13, .13, .032), 'xora', 12); lump(p.x, p.y, z - .02, (.115, .115, .024), 'xcre', 10)
    def pillarfl():  # a squirrel climbs up the front, an owl sits on the capital
        with at(T(0, -.25, 1.55)):
            lump(0, -.10, .0, (.12, .11, .19), 'xora', 16); lump(0, -.13, .25, (.095, .10, .09), 'xora', 14); lump(0, -.10, -.0, (.125, .07, .14), 'xora', 10); lump(0, -.215, .22, (.045, .05, .04), 'xcre', 10); lump(0, -.262, .235, .014, 'xblk', 6)
            for e in (-1, 1): lump(e * .065, -.195, .28, .020, 'xblk', 8); tb([(e * .06, -.11, .31), (e * .075, -.10, .42)], [.035, .004], 'xora', 6); tb([(e * .09, -.07, .11), (e * .17, -.03, .17), (e * .19, .0, .22)], [.04, .03, .025], 'xora', 6); tb([(e * .09, -.07, -.10), (e * .18, -.05, -.12), (e * .19, .0, -.04)], [.055, .04, .025], 'xora', 6)
            cv([(0, -.10, -.16), (.02, -.24, -.30), (.03, -.36, -.18), (.03, -.36, .02), (.02, -.44, .14)], .06, 'xora', 5, 9, .035); lump(.03, -.36, -.08, (.085, .09, .15), 'xora', 12); lump(.02, -.44, .10, (.055, .06, .07), 'xcre', 10)
        for z, a_, k in ((3.62, -1.2, 'xblu'), (2.1, .2, 'xred'), (3.1, 3.2, 'xyel')): p = Vector(around(z, a_)); d = Vector((p.x, p.y, 0)).normalized(); tb([tuple(p), tuple(p + d * .24)], .025, 'bark', 6); at_(T(*(p + d * .16 + UP * .03)), R(math.degrees(a_) + 90 + 60), f=lambda: bird(k, 'xcre', s=.8))
    def l():
        frame(1.7, 1.25, 'wood2', 'sky2'); Y = -.045
        for P, k, d_ in (([(-.75, .10), (.75, .10), (.75, .62), (.45, .92), (.20, .60), (-.12, 1.02), (-.45, .58), (-.75, .78)], 'hill1', .03), ([(-.75, .10), (.75, .10), (.75, .40), (.30, .56), (-.20, .38), (-.75, .52)], 'hill2', .05), ([(-.75, .10), (.75, .10), (.75, .24), (0, .32), (-.75, .22)], 'hill3', .07)): flat(P, d_, k, Y)
        plate(.48, -.04, .98, .09, .03, 'xyel', 14); [flat([(x - .10 * s, z), (x + .10 * s, z), (x, z + .34 * s)], .10, 'pine', Y) for x, z, s in ((-.55, .28, 1), (-.40, .24, .8), (.50, .24, 1.1), (.62, .22, .7))]
    def m():
        frame(1.7, 1.25, 'wood2', 'paper'); [at_(T(x, -.045, z), R(t, 'Y'), f=lambda: pawflat(k, s)) for x, z, t, k, s in ((-.48, .88, -15, 'xdrk', 1.15), (.0, .90, 10, 'xora', .85), (.48, .88, 15, 'xblk', 1.0), (-.48, .36, 12, 'xora', .8), (.0, .36, -8, 'xblk', 1.2), (.48, .36, -12, 'xdrk', .9))]
    def o():
        arm(); tb([(0, -.50, .02), (0, -.50, -.24)], .010, 'ropec', 4); flat([(-.26, -.42), (.26, -.42), (0, -.22)], .40, 'xred', -.50); bx(0, -.50, -.60, .36, .32, .36, 'trunk'); bx(0, -.50, -.80, .44, .40, .04, 'wood2'); lump(0, -.665, -.56, (.065, .015, .065), 'xblk', 12); tb([(0, -.66, -.70), (0, -.78, -.70)], .014, 'wood2', 5); bird('xblu', 'xora', 0, -.76, -.69, .62, 10)
    def p():  # a bear out of wood
        plinth(.42, .22, 'stone2'); K = 'wood2'; lump(0, .02, .56, (.29, .25, .34), K, 20); lump(0, -.10, .53, (.20, .16, .24), 'trunk', 16); lump(0, -.03, 1.04, (.225, .21, .20), K, 20); lump(0, -.21, .99, (.11, .11, .085), 'trunk', 14); lump(0, -.31, 1.02, (.042, .03, .032), 'xblk', 10)
        for e in (-1, 1): lump(e * .165, .02, 1.21, (.075, .05, .075), K, 12); lump(e * .165, -.02, 1.21, (.045, .035, .045), 'trunk', 10); lump(e * .085, -.215, 1.09, .024, 'xblk', 8); tb([(e * .24, -.02, .74), (e * .32, -.14, .58), (e * .22, -.26, .48)], [.10, .085, .08], K, 10); lump(e * .21, -.27, .47, .085, K, 12); tb([(e * .17, -.06, .36), (e * .24, -.26, .31)], [.13, .11], K, 10); lump(e * .245, -.33, .33, (.10, .065, .115), K, 12); lump(e * .245, -.385, .32, (.055, .02, .06), 'trunk', 10)
    def q():  # penguins on ice
        rock(0, 0, .10, .43, 'xpal', 4, .42); lump(0, 0, .22, (.36, .34, .07), 'xwht', 18)
        for x, y, s, t in ((-.10, .06, 1., 12), (.21, -.14, .62, -20)):
            with at(T(x, y, .26), R(t), S(s)):
                lump(0, 0, .36, (.20, .18, .36), 'xblk', 18); lump(0, -.055, .33, (.155, .145, .29), 'xwht', 16); lump(0, 0, .74, (.15, .15, .14), 'xblk', 16); [lump(e * .055, -.085, .74, (.07, .075, .08), 'xwht', 10) for e in (-1, 1)]; [lump(e * .062, -.155, .765, .020, 'xblk', 8) for e in (-1, 1)]; tb([(0, -.14, .72), (0, -.25, .70)], [.035, .004], 'xora', 6)
                for e in (-1, 1): tb([(e * .17, 0, .56), (e * .27, -.01, .36), (e * .28, -.02, .22)], [(.03, .06), (.03, .07), (.012, .03)], 'xblk', 7); lump(e * .085, -.12, .015, (.065, .10, .03), 'xora', 10)
    def v():  # a big bird with its wings open
        for e in (-1, 1): at_(T(e * .10, -.02, .62), S(e, 1, 1), f=lambda: wingrelief(('xdrk', 'wood', 'fur_fen'), 11, 1.55, 26, .20))
        lump(0, -.10, .62, (.22, .13, .40), 'wood', 18); [flat([(x - .07, .32), (x + .07, .32), (x * 1.9 + .06, -.02), (x * 1.9 - .06, -.02)], .03, 'xdrk', -.05 - .01 * abs(x)) for x in (-.14, -.07, 0, .07, .14)]; lump(0, -.15, 1.12, (.145, .13, .15), 'xwht', 16); lump(0, -.13, .96, (.16, .12, .13), 'xwht', 14); cv([(0, -.25, 1.13), (0, -.36, 1.10), (0, -.37, 1.00)], .05, 'xyel', 3, 7, .008); [lump(e * .075, -.25, 1.16, .022, 'xblk', 8) for e in (-1, 1)]
        for e in (-1, 1): [tb([(e * .10, -.16, .26), (e * .10 + dx, -.22, .13)], [.032, .008], 'xyel', 5) for dx in (-.05, 0, .05)]
    def f(): g = random.Random(8); [Gr.leaf((-1.0 + j * .125, -.22, -.02 + .08 * sin(j * 2)), (g.uniform(-.6, .6), -.3, -1), (0, -1, .4), g.uniform(.22, .30), OAK[j % 5], .85) for j in range(17)]; [lt(x, -.24, -.36, [(.01, 0), (.05, .05), (.07, .13), (.05, .20), (.01, .22)], 'xdrk', 10) for x in (-.62, .10, .74)]
    return dict(a=a, b=b, c=c, d=d, e=e, g=g_, h=h, i=i, door=door, doorfl=doorfl, pillar=pillar, pillarfl=pillarfl, l=l, m=m, o=o, p=p, q=q, v=v, f=f, x=one(pawflat, 'xcre', 1.5), y=one(feather, 'xblu', 'xwht', .8), z=one(feather, 'xora', 'xcre', .8))

# ------------------------------------------------------------------ fossils: a dig, millions of years deep
def bone(P, r, k='bone', m=4, e=1.5):
    Q = curve(P, m) if len(P) > 2 else P; tb(Q, r, k, 8)
    for q, o in ((Q[0], Q[1]), (Q[-1], Q[-2])): d = (Vector(q) - Vector(o)).normalized(); s = d.orthogonal().normalized(); [lump(*(Vector(q) + s * r * .8 * j), r * e, k, 8) for j in (-1, 1)]
def ammon(s, k='bone2', k2='xdrk'):  # a snail shell, flat on the wall
    P = []; L = []
    for i in range(46): t = i / 45; q = t * 5.2 * pi; r = .055 + .40 * t ** 1.5; P.append((r * cos(q) * s, -.07 * s, r * sin(q) * s)); L.append((.022 + .115 * t ** 1.4) * s)
    tb(P, L, k, 7, up=(0, 1, 0)); [tb([(P[i][0] * (1 - .22), -.07 * s - L[i] * .75, P[i][2] * (1 - .22)), (P[i][0], -.07 * s - L[i] * 1.0, P[i][2]), (P[i][0] * 1.22, -.07 * s - L[i] * .65, P[i][2] * 1.22)], .011 * s, k2, 4) for i in range(27, 46, 2)]
def dskull(s=1., k='bone'):  # of a meat eater, seen from the side, looks to the left
    with at(S(s)):
        flat([(p[0], p[2]) for p in curve([(-.62, 0, .02), (-.58, 0, .16), (-.25, 0, .28), (.05, 0, .36), (.32, 0, .34), (.40, 0, .14), (.30, 0, .0), (0, 0, -.02), (-.35, 0, .0), (-.62, 0, .02)], 3)[:-1]], .14, k, -.07); lump(.12, -.07, .18, (.26, .09, .15), k, 14); flat([(-.52, -.16), (-.46, -.27), (0, -.24), (.32, -.08), (.38, .04), (.28, .04), (.0, -.12)], .10, k, -.06)
        lump(.10, -.145, .22, (.075, .03, .08), 'xblk', 12); lump(-.18, -.13, .16, (.085, .025, .05), 'xblk', 10); lump(-.50, -.13, .13, (.03, .02, .025), 'xblk', 8)
        for i in range(8): x = -.56 + i * .065; flat([(x - .025, .02), (x + .025, .02), (x, -.09 - .03 * (i % 2))], .05, 'xwht', -.11); i < 7 and flat([(x + .01, -.16 + i * .008), (x + .05, -.16 + i * .008), (x + .03, -.08)], .04, 'xwht', -.09)
def fernflat(s, k): [Gr.leaf((0, -.035, z * s), (e, 0, .55), (0, -1, 0), s * .30 * (1 - z * 1.05), k, .55) for z in np.linspace(0, .72, 7) for e in (-1, 1)]; tb([(0, -.03, -.16 * s), (0, -.03, .86 * s)], [.014 * s, .004], k, 4)
def cycad(g, z, n, l, w, h=.55):
    for i in range(n): a = i * 2.4; d = Vector((cos(a), sin(a) * (.55 if sin(a) > 0 else 1), 0)); q = l * g.uniform(.85, 1.1); e = h * (1.3 if i > n * .6 else .8); Gr.blade([(0, 0, z), tuple(d * q * .35 + UP * (z + e * .6)), tuple(d * q * .75 + UP * (z + e * .55)), tuple(d * q + UP * (z + e * .05))], w, ('ivy1', 'ivy2', 'ivy3')[i % 3], 3)
def spike(x, y, z, r, k='bone', up=.16): lump(x, y, z, (r * 1.1, r, r), k, 10); tb([(x, y - r * .4, z + r * .5), (x + .02, y - r * .4, z + r + up)], [r * .45, r * .14], k, 5)
def fossils():
    def a():
        for i in range(11): x = -1.0 + i * .2; z = .02 - .16 * (1 - (x / 1.0) ** 2); spike(x, -.21, z, .078, up=.10); i % 2 and i not in (0, 10) and [cv([(x, -.21, z), (x + e * .02, -.21 - .03, z - .2), (x + .05, -.13, z - .42 - .20 * (1 - x * x))], .026, 'bone', 3, 6, .010) for e in (1,)]
        tb([(x, -.21, .02 - .16 * (1 - x * x)) for x in np.linspace(-1.05, 1.05, 12)], .03, 'bone2', 5)
    def b():
        for i in range(6):
            x = .20 * (-1) ** i; z = .55 + i * .50; y = -.17 if z < 1.35 else -.03
            with at(T(x, y, z), R(8 * (-1) ** i, 'Y')): [flat([(dx * .1 - .055, -.04), (dx * .1 + .055, -.04), (dx * .72 + .035, .15), (dx * .85, .26 if not dx else .21), (dx * .72 - .035, .15)], .04, 'xdrk') for dx in (-.21, 0, .21)]; flat(oval(0, -.07, .085, .08, 10), .04, 'xdrk')
    def c(): rock(0, .06, .14, .30, 'st3', 5, .8); rock(.16, -.14, .08, .17, 'st1', 2, .8); at_(T(-.05, -.18, .28), R(-22, 'X'), f=lambda: ammon(.42, 'bone')); g = random.Random(3); cycad(g, .24, 5, .34, .05, .35)
    def d():  # a bug in amber
        plinth(.26, .40, 'stone2'); lump(0, 0, .64, (.20, .18, .24), 'amber', 14, .06, 3, 2); at_(T(0, -.165, .64), f=lambda: beetle('xblk', .42))
    def e():
        for j, (z, k) in enumerate(((-.42, 'st1'), (-1.05, 'st3'), (-1.62, 'st1'))): s = 1 - .1 * j; rock_ = [(p * s, z + q * s) for p, q in ((-.36, -.20), (-.10, -.27), (.24, -.25), (.37, -.05), (.33, .20), (.05, .27), (-.30, .23), (-.39, .02))]; flat(rock_, .09, k, -.07); at_(T(0, -.10, z), R(j * 70, 'Y'), f=lambda: ammon(.46 * s, 'bone'))
        for x in (-.24, .24): tb([(x, -.06, .14), (x, -.20, .10), (x, -.09, -.1), (x * .85, -.09, -1.45)], .013, 'ropec', 4)
    def g_():
        g = random.Random(7); rock(-.22, -.24, .06, .17, 'st3', 2); lump(0, 0, .02, (.40, .40, .09), 'soil2', 16); lt(0, .03, .04, [(.19, 0), (.16, .3), (.15, 1.0), (.13, 1.5), (.01, 1.54)], 'bark', 14)
        for i in range(27): z = .15 + i * .052; a = i * 2.4; r = .175 - .03 * z / 1.5; Gr.leaf((r * cos(a) * .9, .03 + r * sin(a) * .9, z), (cos(a) * .7, sin(a) * .7, 1), (cos(a), sin(a), -.2), .13, 'trunk', 1.1)
        with at(T(0, .03, 0)): cycad(g, 1.52, 13, 1.02, .11, .62)
    def h():
        g = random.Random(8)
        for j in range(3):
            for i in range(9): a = i * .70 + j * .3; r = .30 - .015 * j; d = Vector((cos(a), sin(a), 0)); s = d.cross(UP); p = d * r + UP * (.05 + j * .055); tb([tuple(p - s * .17 + UP * g.uniform(-.02, .03)), tuple(p + d * .02), tuple(p + s * .17 + UP * g.uniform(-.02, .03))], .026, ('wood2', 'bark', 'trunk')[(i + j) % 3], 5)
        lump(0, 0, .05, (.27, .27, .05), 'straw' if 'straw' in C else 'sandy', 14); [lump(x, y, .19, (.10, .10, .14), 'xcre' if k else 'bone2', 14, 0) for k, (x, y) in enumerate(((-.13, .08), (.02, .15), (-.10, -.12)))]
        with at(T(.13, -.04, .12)):  # one of them is awake
            lump(0, 0, .02, (.115, .115, .11), 'xcre', 14); [flat([(cos(q) * .10 - .03, .08), (cos(q) * .10 + .03, .08), (cos(q) * .10, .16)], .02, 'xcre', sin(q) * .10) for q in np.linspace(0, 2 * pi, 7, False)]; tb([(0, 0, .05), (0, -.01, .25)], [.06, .05], 'xgrn', 8); lump(0, -.04, .29, (.075, .11, .07), 'xgrn', 12); [lump(e * .055, -.07, .335, (.028, .028, .032), 'xwht', 8) for e in (-1, 1)]; [lump(e * .062, -.095, .337, .015, 'xblk', 6) for e in (-1, 1)]
    def i():
        for x in (-.92, .92): bx(x, -.22, .22, .06, .44, .44, 'wood2')
        for y in (-.42, -.02): bx(0, y, .22, 1.9, .05, .44, 'wood');
        bx(0, -.22, .30, 1.80, .36, .10, 'sandy'); lump(-.35, -.20, .34, (.40, .15, .07), 'sandy', 14, .1, 5, 1); [tb([(-.62 + j * .10, -.32 + .02 * j, .38), (-.62 + j * .10, -.22, .47 - .004 * j * j), (-.60 + j * .10, -.10, .37)], .018, 'bone', 5) for j in range(6)]; tb([(-.72, -.22, .43), (.02, -.21, .40)], .026, 'bone', 6); at_(T(.32, -.24, .40), R(-70, 'X'), S(.38), f=dskull)
        for x in (-.92, -.30, .32, .92): tb([(x, -.42, .40), (x, -.42, .72)], .014, 'wood2', 5); lump(x, -.42, .73, .024, 'xred', 6)
        cv([(-.92, -.42, .68), (-.30, -.42, .64), (.32, -.42, .64), (.92, -.42, .68)], .006, 'xred', 3, 4); tb([(.62, -.18, .38), (.80, -.12, .43)], .02, 'xblu', 6); bx(.58, -.195, .375, .09, .07, .03, 'bone2')
    def door():
        for e in (-1, 1):
            cv([(e * 2.02, -.10, 0), (e * 2.12, -.12, .8), (e * 2.08, -.12, 1.8), (e * 1.90, -.12, 2.7), (e * 1.30, -.12, 3.22), (e * .45, -.12, 3.36)], .13, 'bone', 5, 10, .035); cv([(e * 1.90, -.12, .02), (e * 1.94, -.16, .7), (e * 1.90, -.16, 1.5), (e * 1.72, -.14, 2.5), (e * 1.2, -.12, 3.02)], .07, 'bone2', 5, 8, .02); lump(e * 2.0, -.12, .06, (.20, .14, .12), 'bone', 14)
        for j in range(7): spike(-.60 + j * .20, -.13, 3.13, .085, up=.09)
        rock(-2.05, -.14, .06, .20, 'st3', 3); rock(2.12, -.14, .06, .17, 'st1', 8)
    def doorfl():
        g = random.Random(2); at_(T(.04, -.22, 3.12), f=lambda: dskull(.62))
        for e in (-1, 1): at_(T(e * 1.98, -.20, .02), f=lambda: [Gr.blade([(0, 0, 0), (d * .22, -.06, .45 * h_), (d * .42, -.10, .62 * h_), (d * .62, -.10, .42 * h_)], .055, k, 3) for d, h_, k in ((-.5, 1, 'ivy2'), (.9, 1.1, 'ivy1'), (-1, .8, 'ivy3'), (.45, 1.5, 'ivy2'), (.1, 1.8, 'ivy1'))]); at_(T(e * 2.02, -.20, 1.35), f=lambda: ammon(.46, 'xora')); at_(T(e * 1.88, -.22, 2.30), f=lambda: ammon(.36, 'bone2')); at_(T(e * 1.18, -.16, 3.16), R(-e * 60, 'Y'), f=lambda: fernflat(.55, 'ivy2'))
    def pillar():
        Q = spiral(.62, 4.15, 34, .05); tb([tuple(p) for p, d in Q], .03, 'bone2', 5)
        for i, (p, d) in enumerate(Q): r = .078 - .001 * abs(i - 17); lump(*p, r, 'bone', 9); tb([tuple(p + d * .04), tuple(p + d * .18 + UP * .05)], [.035, .010], 'bone', 5); i % 3 == 0 and [tb([tuple(p), tuple(p + UP * .16 * e + d * .02), tuple(Vector(around(p.z + e * .30, math.atan2(p.y, p.x) + .25)))], [.024, .020, .008], 'bone', 5) for e in (-1,)]
    def pillarfl():
        g = random.Random(5); at_(T(0, -.26, 3.72), f=lambda: dskull(.50))
        for z, a, s in ((1.0, .1, .8), (1.1, pi, .8), (.95, -pi / 2, .75), (3.0, .1, .8), (2.7, pi, .75), (1.9, pi / 2, .8), (3.2, pi / 2, .8)): p = Vector(around(z, a)); at_(T(*p), R(math.degrees(a) + 90), R(g.uniform(-25, 25), 'Y'), f=lambda: fernflat(s, g.choice(('ivy1', 'ivy2'))))
        at_(T(0, -.26, 1.95), f=lambda: ammon(.40, 'xora'))
    def slab(k, f):
        def r(): flat([(-.80, .04), (-.30, -.02), (.40, .02), (.82, .06), (.85, .70), (.78, 1.26), (.25, 1.32), (-.35, 1.27), (-.83, 1.20), (-.86, .55)], .10, k, -.05); at_(T(0, -.10, .64), f=f)
        return r
    def trilo(s=1., k='xdrk', k2='bone2'):
        with at(S(s)): [tb([(-w, -.02, z - .04), (-w * .4, -.06, z), (0, -.10, z + .01), (w * .4, -.06, z), (w, -.02, z - .04)], .042, k if j % 2 else k2, 6) for j, (z, w) in enumerate((.20 - .068 * q, .24 - .017 * q) for q in range(9))]; lump(0, -.03, .30, (.27, .08, .14), k, 14); lump(0, -.09, .31, (.11, .06, .10), k2, 12); [lump(e * .15, -.10, .31, .032, 'xblk', 8) for e in (-1, 1)]
    def l3(): trilo(1.15); at_(T(-.55, 0, .22), R(30, 'Y'), f=lambda: trilo(.55)); at_(T(.56, 0, -.25), R(-25, 'Y'), f=lambda: trilo(.62)); at_(T(.55, 0, .36), f=lambda: ammon(.30, 'bone'))
    def o():
        arm(); tb([(0, -.50, .02), (0, -.50, -.18)], .010, 'ropec', 4); bone([(-.36, -.50, -.20), (.36, -.50, -.20)], .035)
        for x, l_ in ((-.30, .30), (0, .42), (.30, .26)): tb([(x, -.50, -.20), (x, -.50, -.20 - l_)], .008, 'ropec', 4)
        bone([(-.30, -.50, -.50), (-.27, -.50, -.74)], .028); bone([(.30, -.50, -.46), (.33, -.50, -.76)], .028); at_(T(.02, -.46, -.76), f=lambda: ammon(.32, 'xora'))
    def p():  # three horns
        plinth(.42, .40, 'stone2'); lump(0, .06, .78, (.24, .24, .20), 'bone', 18); lump(0, -.18, .68, (.15, .22, .13), 'bone', 16); [flat([(cos(q) * .30 - sin(q) * .11, 1.0 + sin(q) * .30 + cos(q) * .11), (cos(q) * .30 + sin(q) * .11, 1.0 + sin(q) * .30 - cos(q) * .11), (cos(q) * .47, 1.0 + sin(q) * .47)], .05, 'bone2', .20) for q in np.linspace(-.35, pi + .35, 9)]; flat([(.36 * cos(q), 1.0 + .34 * sin(q)) for q in np.linspace(-.6, pi + .6, 15)], .08, 'bone', .19)
        for e in (-1, 1): cv([(e * .13, -.02, .92), (e * .19, -.20, 1.10), (e * .20, -.40, 1.22)], .055, 'bone2', 4, 8, .006); lump(e * .17, -.10, .80, (.045, .06, .05), 'xblk', 10); lump(e * .062, -.355, .70, (.012, .02, .012), 'xdrk', 6)
        tb([(0, -.30, .78), (0, -.40, .95)], [.045, .005], 'bone2', 7); tb([(0, -.36, .66), (0, -.42, .57)], [.05, .008], 'bone2', 6)
    def q(): plinth(.42, .34, 'st3'); tb([(0, .03, .34), (0, .03, .76)], .045, 'iron2', 8); at_(T(0, .13, .92), f=lambda: ammon(1.05, 'xora', 'bone')); at_(T(0, -.0, .92), R(180), f=lambda: ammon(1.05, 'xora', 'bone'))
    def v():  # with wings
        K = 'bone'
        for e in (-1, 1): cv([(e * .10, -.08, .72), (e * .42, -.08, 1.02), (e * .80, -.08, .86)], .045, K, 4, 7, .035); lump(e * .80, -.08, .86, .055, K, 8); cv([(e * .80, -.08, .86), (e * 1.18, -.08, 1.14), (e * 1.62, -.07, .86), (e * 1.72, -.06, .42)], .035, K, 5, 7, .008); [cv([(e * .80, -.08, .88), (e * (.88 + d * .05), -.12, 1.0 - d * .02), (e * (.90 + d * .08), -.12, .92)], .014, K, 2, 5, .004) for d in range(3)]; flat([(e * x, z) for x, z in ((.10, .68), (.44, .98), (.80, .82), (1.18, 1.10), (1.60, .84), (1.70, .44), (1.30, .50), (.95, .34), (.60, .42), (.14, .26))], .02, 'st5', -.02); bone([(e * .07, -.08, .30), (e * .22, -.08, .02)], .022); [cv([(0, -.10, .74 - j * .085), (e * (.17 - j * .012), -.12, .70 - j * .09), (e * .10, -.13, .58 - j * .08)], .014, K, 3, 5) for j in range(5)]
        [lump(0, -.09, .84 - j * .07, (.045, .045, .036), K, 8) for j in range(10)]; cv([(0, -.09, .82), (-.06, -.10, 1.02), (-.02, -.12, 1.16)], .035, K, 4, 7); at_(T(.02, -.09, 1.20), f=lambda: (flat([(.10, -.05), (.05, .09), (-.10, .07), (-.62, -.06), (-.60, -.09), (-.10, -.06)], .08, K, -.02), flat([(.0, .06), (.42, .22), (.40, .16), (.08, -.02)], .05, 'bone2', -.02), lump(-.02, -.07, .02, (.035, .02, .035), 'xblk', 8)))
    def f(): g = random.Random(4); [at_(T(-.95 + j * .32, -.22, .06), R(180 + g.uniform(-28, 28), 'Y'), f=lambda: fernflat(g.uniform(.6, .85), ('ivy1', 'ivy2', 'ivy3')[j % 3])) for j in range(7)]
    return dict(a=a, b=b, c=c, d=d, e=e, g=g_, h=h, i=i, door=door, doorfl=doorfl, pillar=pillar, pillarfl=pillarfl, l=slab('st5', l3), m=slab('st1', lambda: at_(T(.12, .02, -.02), f=lambda: dskull(1.15))), o=o, p=p, q=q, v=v, f=f, x=one(ammon, .52, 'xora'), y=one(fernflat, .60, 'xdrk'), z=lambda: trilo(.72))

# ------------------------------------------------------------------ rocks: down in the mine
def nugget(k, s=1.): lump(0, -.05 * s, 0, (.17 * s, .11 * s, .14 * s), k, 10, .20, 4, 2, False); lump(.12 * s, -.05 * s, -.06 * s, (.09 * s, .08 * s, .08 * s), k, 8, .2, 4, 5, False)
def xtal(p, d, h, r, k, k2):  # one crystal from p in any direction
    with at(T(*p), Vector(d).to_track_quat('Z', 'Y').to_matrix().to_4x4()): I.crystal(0, 0, h, r, 0, 0, C[k], C[k2], 0, 15)
def outburst(sd, k, k2, h=.42, r=.055, n=8):  # out of a wall
    g = random.Random(sd)
    for i in range(n): t = i * 2.4; q = math.sqrt((i + .2) / n); xtal((cos(t) * q * r * 2.2, .01, sin(t) * q * r * 2.2), (cos(t) * q * 1.25, -1, sin(t) * q * 1.25), h * (1.1 - .5 * q) * g.uniform(.85, 1.1), r * g.uniform(.8, 1.15), k, k2)
def lantern(x, y, z, s=1.):  # hangs from z
    with at(T(x, y, z), S(s)): ringy(0, 0, -.05, .05, .012, 'iron2', 10, 5); lt(0, 0, -.18, [(.13, 0), (.10, .04), (.04, .09), (.01, .09)], 'iron2', 14); lt(0, 0, -.40, [(.085, 0), (.095, .10), (.085, .22)], 'lampy', 14); lt(0, 0, -.46, [(.13, 0), (.13, .04), (.10, .06)], 'iron2', 14); [tb([(.105 * cos(q), .105 * sin(q), -.42), (.105 * cos(q), .105 * sin(q), -.17)], .010, 'iron2', 4) for q in np.linspace(.4, 2 * pi + .4, 4, False)]
def pickaxe(s=1.): tb([(0, -.05, -.52 * s), (0, -.05, .46 * s)], .032 * s, 'wood', 7); cv([(-.36 * s, -.05, .24 * s), (-.16 * s, -.05, .40 * s), (0, -.05, .43 * s), (.16 * s, -.05, .40 * s), (.36 * s, -.05, .24 * s)], .045 * s, 'steel2', 3, 7); bx(0, -.05, .42 * s, .13 * s, .10 * s, .11 * s, 'steel2')
def rocks():
    def a():
        g = random.Random(1)
        for i in range(14): x = -1.05 + i * .162; l_ = g.uniform(.25, .85) * (1.1 - .5 * abs(x)); r = g.uniform(.08, .12); lt(x, -.17, .10 - l_, [(.004, 0), (r * .3, l_ * .3), (r * .75, l_ * .72), (r * 1.3, l_)], ('stone2', 'rock', 'roc')[i % 3], 9)
        rock(-.6, -.12, .10, .20, 'rock', 3, .5); rock(.1, -.12, .10, .22, 'roc', 4, .5); rock(.75, -.12, .10, .20, 'rock', 8, .5); [at_(T(x, -.26, .0), R(-60, 'X'), f=lambda: outburst(j, 'xvio', 'gem2', .26, .035, 5)) for j, x in enumerate((-.35, .52))]
    def b():
        g = random.Random(2)
        for i in range(20): z = i * .115; w = .42 * (1 - z / 2.9); rock(g.uniform(-w, w), -.10, z + .05, g.uniform(.15, .23) * (1 - z / 5), ('rock', 'roc', 'stone2')[i % 3], i, .85)
        for x, z, k, k2, h in ((-.15, .75, 'xvio', 'gem2', .42), (.22, 1.35, 'xtea', 'xpal', .36), (-.08, 1.95, 'xvio', 'gem2', .34), (.26, .35, 'xora', 'xyel', .30)): at_(T(x, -.17, z), f=lambda: outburst(int(z * 9), k, k2, h, .05, 7))
    def c(): g = random.Random(3); rock(0, 0, .04, .32, 'rock', 3, .4); burst(g, 9, .68, .085, 'xvio', 'gem2', 34, z=.05)
    def d(): g = random.Random(5); rock(0, 0, .04, .27, 'roc', 7, .4); burst(g, 8, .52, .07, 'xtea', 'xpal', 36, z=.05)
    def e():
        for j in range(8): z = .04 - j * .235; rock(.10 * sin(j * 2.1), -.07, z, .25 - j * .021, ('roc', 'rock', 'stone2')[j % 3], j + 2, .8)
        [at_(T(x, -.16 + j * .012, z), S(s), f=lambda: nugget('goldy')) for j, (x, z, s) in enumerate(((.12, -.20, .95), (-.12, -.62, .85), (.10, -1.08, .75), (-.02, -1.60, .60)))]; at_(T(-.10, -.18, -.28), f=lambda: outburst(3, 'xora', 'xyel', .26, .04, 5)); at_(T(.12, -.14, -.80), f=lambda: outburst(5, 'xvio', 'gem2', .26, .04, 5))
    def g_(): g = random.Random(6); rock(0, 0, .08, .43, 'rock', 11, .5); burst(g, 9, 2.1, .16, 'xvio', 'gem2', 13, z=.06); burst(g, 5, .62, .08, 'xpnk', 'xcre', 45, .05, -.22, .06)
    def h():  # a stone that is hollow and full of crystals
        with at(T(0, .04, .36), R(-14, 'X')):
            Q = [(.36 * cos(q), .36 * sin(q)) for q in np.linspace(0, 2 * pi, 15)]; tb([(x, -.04, z) for x, z in Q], .055, 'xwht', 6, up=(0, 1, 0)); tb([(x * .86, -.05, z * .86) for x, z in Q], .035, 'xlil', 5, up=(0, 1, 0)); lump(0, .10, 0, (.39, .22, .39), 'roc', 16, .10, 3, 2, False); plate(0, -.03, 0, .32, .03, 'xnav', 18)
            for i in range(12): t = i * 2.4; r = .29 * math.sqrt((i + .4) / 12); xtal((cos(t) * r, -.03, sin(t) * r), (-cos(t) * r * 1.6, -1, -sin(t) * r * 1.6), .24 - .12 * r / .3, .05, 'xvio', 'gem2')
        rock(-.22, -.05, .05, .15, 'rock', 4); rock(.24, .0, .05, .14, 'rock', 9)
    def i():  # a cart on its rails
        [tb([(-.94, y, .06), (.94, y, .06)], .024, 'iron2', 6) for y in (-.36, -.08)]; [bx(-.75 + j * .30, -.22, .02, .13, .42, .04, 'wood2') for j in range(6)]
        with at(T(0, -.22, 0)):
            prism([(-.44, .24), (.44, .24), (.60, .76), (-.60, .76)], .40, C['wood2']); [bx(0, s * .205, z, w, .03, .05, 'iron2') for s in (-1, 1) for z, w in ((.28, .94), (.74, 1.22))]; [plate(x, s * .20 + .02, .16, .12, .05, 'iron2', 16) for x in (-.27, .27) for s in (-1, 1)]; g = random.Random(4); [ball((-.42 + .21 * (j % 5), -.09 + .17 * (j // 5), .80 + .05 * (j % 2)), .125, C[('goldy', 'xtea', 'xora', 'roc', 'xvio')[(j * 2 + j // 5) % 5]], 9, .25, 4, j, smooth=False) for j in range(10)]; burst(g, 5, .30, .045, 'xpnk', 'xcre', 30, .05, -.02, .84)
        rock(-.82, -.24, .06, .14, 'rock', 3); rock(.84, -.22, .06, .13, 'roc', 6)
    def door():
        for e in (-1, 1): bx(e * 1.98, -.12, 1.52, .27, .24, 3.04, 'wood'); [bx(e * 1.98, -.12, z, .30, .27, .07, 'iron2') for z in (.35, 2.62)]; tb([(e * 1.90, -.12, 2.35), (e * 1.42, -.12, 3.02)], .085, 'wood2', 4); rock(e * 2.05, -.14, .06, .24, 'rock', 4 + e); rock(e * 1.80, -.16, .04, .14, 'roc', 6 + e); lantern(e * 1.14, -.20, 3.02, .95)
        bx(0, -.13, 3.17, 4.5, .27, .25, 'wood'); [bx(x, -.13, 3.17, .09, .30, .28, 'iron2') for x in (-1.75, 1.75)]; [tb([(x, -.13, 3.03), (x, -.20, 2.99)], .012, 'iron2', 4) for x in (-1.14, 1.14)]
    def doorfl():
        for x, z, k, k2, h_, t in ((-2.0, .30, 'xvio', 'gem2', .60, 0), (2.02, .28, 'xtea', 'xpal', .60, 0), (-1.98, 1.65, 'xpnk', 'xcre', .36, 0), (1.98, 1.15, 'xora', 'xyel', .36, 0), (2.0, 2.15, 'xvio', 'gem2', .32, 0), (-1.55, 3.22, 'xtea', 'xpal', .36, 0), (.0, 3.22, 'xvio', 'gem2', .46, 0), (1.55, 3.22, 'xpnk', 'xcre', .36, 0)): at_(T(x, -.24, z), f=lambda: outburst(int(z * 7 + x * 3), k, k2, h_, .055 * h_ / .4, 8))
        at_(T(-.62, -.26, 3.20), f=lambda: nugget('goldy')); at_(T(.66, -.26, 3.16), f=lambda: nugget('goldy'))
    def onpillar(L):
        for z, a_, f_ in L: p = Vector(around(z, a_)); at_(T(*p), R(math.degrees(a_) + 90), f=f_)
    def pillar():
        g = random.Random(8)
        for i, (p, d) in enumerate(spiral(.10, 4.60, 40, -.02)):
            if not Gr.lampside(p): rock(*p, g.uniform(.13, .20), ('rock', 'roc', 'stone2')[i % 3], i, .9)
        onpillar([(z, a_, lambda k=k: outburst(int(z * 9), *k, .34, .045, 6)) for z, a_, k in ((1.0, .2, ('xvio', 'gem2')), (1.75, -1.5, ('xtea', 'xpal')), (3.5, -1.6, ('xvio', 'gem2')), (2.2, 2.9, ('xtea', 'xpal')))])
    def pillarfl(): onpillar([(z, a_, lambda k=k, h_=h_: outburst(int(z * 7), *k, h_, .055 * h_ / .4, 8)) for z, a_, k, h_ in ((.75, -1.5, ('xpnk', 'xcre'), .50), (1.30, 3.0, ('xora', 'xyel'), .40), (3.95, -1.4, ('xora', 'xyel'), .42), (2.95, .1, ('xpnk', 'xcre'), .45), (3.35, 3.1, ('xvio', 'gem2'), .42), (1.9, .2, ('xvio', 'gem2'), .36), (2.6, 1.6, ('xtea', 'xpal'), .45))])
    def gemc(k, k2, r, n):  # a cut stone from above
        P = [(r * cos(q), r * sin(q)) for q in np.linspace(pi / n, 2 * pi + pi / n, n, False)]; flat(P, .05, k, -.025); flat([(x * .82, z * .82) for x, z in P], .08, k2, -.04); flat([(x * .55, z * .55) for x, z in P], .11, k, -.055)
    def l(): frame(1.7, 1.25, 'brass', 'xnav'); [at_(T(-.50 + (j % 3) * .50, -.04, .88 - (j // 3) * .50), f=lambda: gemc(*G)) for j, G in enumerate((('xred', 'xpnk', .17, 8), ('xtea', 'xpal', .19, 6), ('xyel', 'xcre', .17, 10), ('xvio', 'gem2', .19, 5), ('xora', 'xyel', .17, 8), ('xblu', 'xpal', .18, 7)))]
    def m():
        with at(T(0, 0, .66)): plate(0, -.01, -.02, .56, .06, 'xnav', 28); ringy(0, -.06, -.02, .56, .045, 'brass', 24, 6); at_(T(0, -.08, -.05), R(56, 'Y'), f=lambda: pickaxe(.90)); at_(T(0, -.15, -.05), R(-56, 'Y'), f=lambda: pickaxe(.90)); lump(0, -.18, .02, (.20, .14, .15), 'xyel', 16); bx(0, -.22, -.09, .46, .20, .035, 'xyel'); lump(0, -.32, .05, (.06, .04, .06), 'lampy', 12)
    def o(): arm(); lantern(0, -.50, .02, 1.55)
    def p(): g = random.Random(9); rock(0, 0, .10, .42, 'roc', 9, .55); burst(g, 9, .98, .12, 'xora', 'xyel', 30, z=.10); at_(T(.24, -.30, .24), f=lambda: nugget('goldy', .9))
    def q():
        z = .0
        for j, (r, k) in enumerate(((.40, 'rock'), (.32, 'xlil'), (.27, 'stone2'), (.20, 'xtea'), (.14, 'rock'))): h_ = r * .46; z += h_ * .92; lump(.03 * (-1) ** j, .02 * (j % 3 - 1), z, (r, r * .92, h_), k, 20, .06, 3, j); ringz(.03 * (-1) ** j, .02 * (j % 3 - 1), z, r * .97, .012, 'xwht', 18, 4); z += h_ * .90
        jewel(.02, 0, z - .02, .34, .07, 0, 0, 'xpnk', 'xcre')
    def v():  # an agate, cut in half
        g = random.Random(2)
        for j, (r, k) in enumerate(((1., 'roc'), (.90, 'xwht'), (.80, 'xblu'), (.68, 'xpal'), (.58, 'xvio'), (.46, 'xlil'), (.34, 'xcre'))): flat([(1.12 * r * cos(q) * (1 + .05 * sin(3 * q + 1)), .68 + .62 * r * sin(q) * (1 + .06 * sin(2 * q))) for q in np.linspace(0, 2 * pi, 30, False)], .06 + j * .022, k, -.03 - j * .011)
        at_(T(0, -.12, .68), S(1.5, 1, 1), f=lambda: outburst(3, 'xvio', 'gem2', .30, .055, 9))
        for e in (-1, 1): at_(T(e * 1.32, -.02, .55), f=lambda: outburst(5 + e, 'xtea' if e < 0 else 'xpnk', 'xpal' if e < 0 else 'xcre', .52, .075, 9)); rock(e * 1.35, -.02, .36, .20, 'rock', 3 + e, .8)
    def f(): [at_(T(x, -.24, z), f=lambda: outburst(j, k, k2, .36, .05, 7)) for j, (x, z, k, k2) in enumerate(((-.85, .02, 'xpnk', 'xcre'), (-.28, -.08, 'xtea', 'xpal'), (.30, .02, 'xora', 'xyel'), (.86, -.05, 'xvio', 'gem2')))]
    return dict(a=a, b=b, c=c, d=d, e=e, g=g_, h=h, i=i, door=door, doorfl=doorfl, pillar=pillar, pillarfl=pillarfl, l=l, m=m, o=o, p=p, q=q, v=v, f=f, x=lambda: outburst(3, 'xvio', 'gem2', .40, .05, 8), y=lambda: outburst(6, 'xtea', 'xpal', .34, .045, 7), z=lambda: nugget('goldy', 1.1))
