# The inside of the museum: a big entrance hall on two floors with a door for every wing, and eleven small rooms. Used by export.py.
# x to the east, y to the north, z up. Every room is open to the south, where the camera is, like a doll's house.
# game.h knows the size of the stairs, the landing, the big gate, the room behind it and of the walkable floor; change both together.
import math, random
import numpy as np
import styles as st, wii as W, items as I
from styles import C, hexc, T, R, S, curve
from items import at, leafy
from mathutils import Vector
pi = math.pi
ball, box, tube, lathe, prism = st.ball, st.box, W.tube, W.lathe, st.prism

NAMES = 'bugs sea animals plants fossils rocks artifacts history art science oddities'.split()
C.update({k: hexc(v) for k, v in dict(chk1='f4ecda', chk2='e0b27c',
    w0='7fae45', w1='2f8fc4', w2='b0703c', w3='3f9f62', w4='cfa766', w5='8f74c8', w6='d8743a', w7='a8344a', w8='e9bb3e', w9='38569a', w10='643f86', w11='b4633a', w12='6bb548', w13='1f9fa6', w14='b3924a',
    hwall='f0e6cf', hpanel='7fa79e', bugw='7f9f62', bugp='54713f', seaw='3f86ad', seap='28597c', aniw='a87c50', anip='7c5230', plaw='cfe6e2', foss='dcc08e', fosp='b28a56', roc='77727e', rocp='5a5563', artw='e0a878', artp='b8663a', hisw='8c3445', hisp='5e3420', whitew='f4f1ea', pale='d8b88a', sciw='36507c', scip='6a4a34', oddw='564668', oddp='3c3048',
    honey='eaa52c', honey2='f6c95a', honey3='a8651c', deep='1c6f9c', deep2='58b7d0', sandy='ecd8a4', coral='f2776a', coral2='f7a84c', coral3='c86ab8', kelp='4f8f3c', sky1='7fc0e4', sky2='a8d8ec', sky3='d4eef2', hill1='8fb9a2', hill2='6c9f6c', hill3='4f8648', moss='739a42', birch='efe9dc', soil='5c3e26', tile='c9c2b2', gpane='bfe4e4', st1='c79a5e', st2='e2c48c', st3='a8764a', st4='8c6a56', st5='d8b27a',
    amber='f0902c', teal='3fb8b0', cloth1='c23a3c', book1='3f6f9c', book2='b0503c', book3='4c8a5c', book4='d8a43c', book5='6a4a86', paper='f2e4c0', ink='3a3028', board1='2f4a44', chalk='e8f0ea', copperp='c9763e', candle='f6ecd0', flame='ffd060', curtain='7a2f52', iron2='474a54', marble='f2efe8', lampy='fff0b0', slime='9fd05c', frond='4a9a34', frond2='74bb3c').items()})
I.kind('w0 w1 w2 w3 w4 w5 w6 w7 w8 w9 w10 w11 w12 w13 w14','cloth', 1.4, 'box', 0); I.kind('hwall', 'stone', 2.8, 'box', .05); I.kind('hpanel anip hisp scip aniw oddp', 'wood', 1.5, 'box', .15); I.kind('bugw seaw hisw sciw whitew artw curtain cloth1', 'cloth', 2.4, 'box', 0); I.kind('bugp seap', 'wood', 1.5, 'box', .2)
I.kind('plaw gpane', 'glass', 1.6, 'box', .5); I.kind('foss fosp st1 st2 st3 st4 st5 roc rocp', 'rock', 2.4, 'box', 0); I.kind('artp tile marble chk1 chk2', 'stone', 1.7, 'box', .1); I.kind('oddw', 'blocks', 2.2, 'box', 0); I.kind('pale', 'boards', 2.6, 'box', .3)
I.kind('honey honey2 honey3 amber', 'soft', .5, 'box', .6); I.kind('teal', 'gem', .5, 'uv', .8); I.kind('coral coral2 coral3', 'clay', .5, 'box', .1); I.kind('moss kelp frond frond2','leaf', 1.1, 'box', 0); I.kind('soil', 'rock', .7, 'box', 0); I.kind('birch', 'bark', .9, 'uv', 0); I.kind('book1 book2 book3 book4 book5', 'leather', .4, 'box', .2); I.kind('copperp iron2', 'soft', .5, 'box', .7); I.kind('board1', 'soft', 1.4, 'box', 0)

def c(k): return C[k]
def quadring(x, z, w, h, y, t, col, d=.09):  # a frame on the back wall
    for s in (-1, 1): box((x + s * (w / 2 + t / 2), y, z), (t, d, h + 2 * t), c(col)); box((x, y, z + s * (h / 2 + t / 2)), (w, d, t), c(col))
def table(x, y, w, d, h, col='wood'):
    box((x, y, h - .04), (w, d, .08), c(col))
    for a in (-1, 1):
        for b in (-1, 1): box((x + a * (w / 2 - .08), y + b * (d / 2 - .08), (h - .08) / 2), (.08, .08, h - .08), c('wood2'))
class fine:
    """round things stay round in here, for the big ones"""
    def __enter__(s): s.k = st.seg; st.seg = lambda n: n
    def __exit__(s, *a): st.seg = s.k
def _urn(x, y, r, h, col):
    with at(T(x, y, 0)): lathe([(r * .7, 0), (r * .72, .03), (r, h * .8), (r * 1.08, h * .82), (r * 1.08, h), (r * .92, h), (r * .9, h * .88)], c(col), 28)
    ball((x, y, h * .86), (r * .92, r * .92, .05), c('soil'), 16)
FROND = dict(leaf='frond', leaf2='frond2')  # the plain leaf colors grow leaf cards, single leaves should not
def fronds(x, y, z, n, l, wd, col, up=.9, sd=0):  # leaves arching out of one point
    r = random.Random(sd); col = FROND.get(col, col)
    for i in range(n):
        a = 2 * pi * i / n + r.uniform(-.25, .25); k = l * r.uniform(.8, 1.15); dx, dy = math.cos(a), math.sin(a); u = up * r.uniform(.75, 1.2)
        tube([(x, y, z), (x + dx * k * .3, y + dy * k * .3, z + k * u * .75)], [.022, .014], c('stem'), 6); leafy([(x + dx * k * .2, y + dy * k * .2, z + k * u * .5), (x + dx * k * .55, y + dy * k * .55, z + k * u), (x + dx * k, y + dy * k, z + k * u * .62)], wd, c(col))
def rock(x, y, z, r, col, sd, sq=.75): ball((x, y, z), (r, r * .9, r * sq), c(col), 18, .22, 2.3, sd, smooth=False)
def book(x, y, z, w, h, col): box((x, y, z + h / 2), (w, .26, h), c(col)); box((x, y - .131, z + h * .78), (w * .98, .006, .02), c('gold'))
def disc(x, y, z, r, h, col, n=28):  # a round plate on the back wall, facing south
    with fine(), at(T(x, y, z), R(90, 'X')): lathe([(.004, 0), (r, 0), (r, h), (.004, h)], c(col), n)
def brassed(fn, M, size, col='brass', flat=.4):
    """any model as a relief in one color, size wide"""
    keep = st.B; st.B = W.Bag(); st.B.push(M); fn(); V = np.concatenate(st.B.v); st.B = keep; lo, hi = V.min(0), V.max(0); s = size / max(hi[0] - lo[0], hi[2] - lo[2]); m = (lo + hi) / 2; n = len(st.B.c)
    with at(S(s, s * flat, s), T(*-m), M): fn()
    for i in range(n, len(st.B.c)): st.B.c[i] = (*c(col)[:3], st.B.c[i][3])
def palette_():
    P = [(.62 * math.cos(a) * (1 + .1 * math.sin(2 * a)), .46 * math.sin(a) * (1 + .12 * math.cos(3 * a))) for a in np.linspace(0, 2 * pi, 26, False)]; prism(P, .1, c('wood'))
    for i in range(5): a = .5 + i * .62; ball((.40 * math.cos(a), -.07, .28 * math.sin(a)), (.085, .05, .085), c('w%d' % i), 12)
    tube([(-.1, -.12, -.5), (.75, -.12, .5)], [.035, .02], c('wood2'), 8)
def eye_():
    P = [(.7 * math.cos(a), .42 * math.sin(a) * abs(math.sin(a)) ** .3) for a in np.linspace(0, 2 * pi, 30, False)]; prism(P, .1, c('white')); ball((0, -.05, 0), (.27, .1, .27), c('teal'), 20); ball((0, -.12, 0), (.13, .06, .13), c('black'), 16)
    for i in range(5): a = math.radians(40 + 25 * i); tube([(.62 * math.cos(a), 0, .42 * math.sin(a)), (.78 * math.cos(a), 0, .62 * math.sin(a))], .03, c('black'), 6)
def fish_():
    P = [(-.7 * math.cos(a), .30 * math.sin(a) * (1 - .25 * math.cos(a) * -1)) for a in np.linspace(0, 2 * pi, 30, False)]; prism(P, .12, c('brass')); prism([(.55, 0), (1.02, .34), (.90, 0), (1.02, -.34)], .10, c('brass')); prism([(-.25, .26), (.05, .56), (.38, .20)], .08, c('brass')); prism([(-.1, -.24), (.12, -.48), (.28, -.20)], .08, c('brass')); ball((-.44, -.07, .07), (.05, .04, .05), c('brass'), 12)
    for s in (0, .2, .4): tube([(-.2 + s, -.065, .15 - s * .2), (-.12 + s, -.075, 0), (-.2 + s, -.065, -.15 + s * .2)], .018, c('brass'), 6)
UP = R(90, 'X') @ R(180)
def EMBLEM(): return [(I.morpho, UP), (fish_, R(0)), (I.antler, R(0)), (I.sunflower, R(0)), (I.ammonite, R(0)), (I.amethyst, R(0)), (I.mask, R(0)), (I.watch, R(0)), (palette_, R(0)), (I.microscope, R(0)), (eye_, R(0))]

# ------------------------------------------------------------------ the hall
# A big open entrance hall: 34 wide, 24 deep, 9 high. Wide stairs in the middle lead up to a landing with the big gate, and the doors are far apart on two floors.
OW, OH = 1.5, 2.35; XW, YS, Y0, TOP = 17., -9., 15., 9.  # the doors; half the width of the hall, its open south edge, its back wall, its height
LAND, LX, LY, SX, SY = 3., 6.3, 9.5, 2.5, 3.9; HH = TOP - LAND  # the landing: height, half its width, front edge; the stairs: half their width, their foot
GX, SP, AX, YB = 2.4, 2.6, 3.3, 18.8  # the big gate: half its width, where the arch starts, half the width of the room behind it, that room's back wall
DOORS = [(-XW, -2, 0, 90), (-XW, 6, 0, 90), (-11.5, Y0, 0, 0), (-4.6, Y0, LAND, 0), (4.6, Y0, LAND, 0), (11.5, Y0, 0, 0), (XW, 6, 0, -90), (XW, -2, 0, -90), (-2.1, YB, LAND, 0), (0, YB, LAND, 0), (2.1, YB, LAND, 0)]  # x, y, z, turn; in the order of NAMES. The last three are behind the gate
RDOORS = [(-XW, -6.7, 0, 90), (-XW, 10.65, 0, 90), (XW, 10.65, 0, -90), (XW, -6.7, 0, -90)]  # restoration office, greenhouse, aquarium, archive; see rooms.py
def arch(x): return SP + math.sqrt(max(0, GX * GX - x * x))
def plaque(z, col, r=.52, x=0., y=0.):
    with fine(), at(T(x, y - .02, z), R(90, 'X')): lathe([(.01, 0), (r, 0), (r, .06), (r * .93, .09), (r * .86, .07), (.01, .07)], c('brass'), 34); lathe([(.01, .072), (r * .85, .072), (r * .85, .078), (.01, .078)], c(col), 34)
def surround(w, h, col):
    for s in (-1, 1): box((s * (w / 2 + .09), -.04, h / 2), (.18, .16, h), c(col)); box((s * (w / 2 + .09), -.05, .14), (.24, .2, .28), c('stone'))
    box((0, -.04, h + .1), (w + .52, .18, .2), c(col)); box((0, -.07, h + .1), (.26, .2, .28), c('stone'))
def opening(i, h, w=2.0):  # a door to a wing, in a wall that is h high
    col = 'w%d' % i
    for s in (-1, 1): box((s * (OW / 2 + .04), .8, OH / 2), (.1, 1.6, OH), c(col))
    box((0, .15, (OH + h) / 2), (OW, .3, h - OH), c('hwall')); box((0, 1.55, OH / 2), (OW, .1, OH), c(col)); box((0, .8, -.052), (OW, 1.6, .1), c('floor')); box((0, .8, OH + .04), (OW, 1.6, .1), c(col)); surround(OW, OH, col); plaque(3.32, col)
def wall(a, b, z0, doors, sky, posts=(), windows=()):  # along x from a to b, facing south, up to the top of the hall. doors: (x, wing)
    E = [a] + [x + s * OW / 2 for x, _ in sorted(doors) for s in (-1, 1)] + [b]
    for p, q in zip(E[::2], E[1::2]): box(((p + q) / 2, .15, (z0 + TOP) / 2), (q - p, .3, TOP - z0), c('hwall'))
    G = [a] + [x + s * (OW / 2 + .2) for x, _ in sorted(doors) for s in (-1, 1)] + [b]
    for p, q in zip(G[::2], G[1::2]): box(((p + q) / 2, -.03, z0 + .55), (q - p, .06, 1.1), c('hpanel')); box(((p + q) / 2, -.04, z0 + 1.13), (q - p, .1, .08), c('wood2')); box(((p + q) / 2, -.05, z0 + .09), (q - p, .1, .18), c('wood2'))
    for x, i in doors:
        with at(T(x, 0, z0)): opening(i, TOP - z0)
    box(((a + b) / 2, -.07, TOP - .12), (b - a, .5, .24), c('stone'))
    if sky:  # a painted sky all around, above the doors
        L = b - a; m = (a + b) / 2; r = random.Random(int(a * 7 + b * 13) + 500); box((m, -.01, 7.0), (L, .05, 3.4), c('sky2')); box((m, -.08, 5.24), (L, .3, .16), c('stone')); box((m, -.05, 5.10), (L, .16, .14), c('brass'))
        for col, y, h, n in (('hill1', -.040, 1.0, 5), ('hill2', -.044, .72, 7), ('hill3', -.048, .42, 9)):
            P = [(a + L * t, 5.32 + h * (.62 + .22 * math.sin(t * n + r.random() * .2 + h * 9) + .16 * math.sin(t * n * 2.3 + h * 5))) for t in np.linspace(0, 1, 40)]
            for u, v in zip(P, P[1:]): st.B.add([(u[0], y, 5.3), (v[0], y, 5.3), (v[0], y, v[1]), (u[0], y, u[1])], [(0, 1, 2, 3)], c(col), None, False)
        x = a + 1.6
        while x < b - 1.4:
            z = r.uniform(7.0, 8.0); k = r.uniform(.8, 1.25)
            for dx, dz, w, h in ((0, 0, .95, .26), (-.35, .2, .42, .34), (.25, .28, .5, .42), (.62, .1, .34, .24)): e = np.linspace(0, 2 * pi, 22, False); st.B.add([(x + k * (dx + w * math.cos(t)), -.05 - .002 * dx, z + k * (dz + h * math.sin(t))) for t in e], [tuple(range(22))], c('white'), None, False)
            x += r.uniform(2.6, 4.2)
    for x in posts:
        h = 5.1 if sky else TOP - .2; box((x, -.1, z0 + .2), (.62, .36, .4), c('stone')); box((x, -.08, (z0 + h) / 2), (.42, .26, h - z0), c('marble')); box((x, -.1, h - .12), (.62, .38, .24), c('stone'))
        if sky: box((x, -.08, 7.0), (.30, .2, 3.5), c('marble'))
    for x in windows:
        box((x, -.05, 3.05), (1.9, .1, 2.9), c('white')); box((x, -.09, 3.05), (1.66, .06, 2.66), c('glass')); box((x, -.13, 3.05), (.07, .05, 2.66), c('white')); box((x, -.18, 1.55), (1.5, .3, .1), c('white'))
        for z in (2.2, 3.05, 3.9): box((x, -.13, z), (1.66, .05, .06), c('white'))
        tube([(x - 1.4, -.24, 4.7), (x + 1.4, -.24, 4.7)], .045, c('brass'), 10)
        for s in (-1, 1): ball((x + s * 1.43, -.24, 4.7), .09, c('brass'), 14); [tube([(x + s * (.86 + k * .13), -.24 - .05 * (k % 2), 4.66), (x + s * (.90 + k * .13), -.22 - .05 * (k % 2), 1.35)], [.075, .10], c('cloth1'), 10) for k in range(4)]
def baluster(x, y, z): lathe_z(x, y, z, [(.09, 0), (.09, .06), (.045, .10), (.08, .28), (.04, .50), (.075, .62), (.075, .68)], 'marble')
def lathe_z(x, y, z, prof, col, n=14):
    with at(T(x, y, z)): lathe(prof, c(col), n)
def newel(x, y, z): box((x, y, z + .5), (.34, .34, 1.0), c('marble')); box((x, y, z + 1.03), (.44, .44, .1), c('stone')); ball((x, y, z + 1.22), .17, c('brass'), 20)
def ring(r0, r1, z, col, n=64, fy=1.):
    A = np.linspace(0, 2 * pi, n, False); st.B.add([(q * math.cos(a), q * math.sin(a) * fy, z) for q in (r0, r1) for a in A], [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)], c(col), None, False)
def hall():
    def tiles(x0, x1, y0, y1, z, s):  # a checkered floor
        for i in range(int(round((x1 - x0) / s))):
            for j in range(int(round((y1 - y0) / s))): x, y = x0 + i * s, y0 + j * s; st.B.add([(x, y, z), (x + s, y, z), (x + s, y + s, z), (x, y + s, z)], [(0, 1, 2, 3)], c('chk2' if (i + j) % 2 else 'chk1'), None, False)
    tiles(-XW, XW, YS, Y0, 0, 2.); box((0, YS - .12, -.24), (2 * XW + .6, .28, .52), c('stone2')); box((0, 3, -.3), (2 * XW, 24, .5), c('stone2'))
    side = dict(posts=(-8.75, -4.6, .5, 3.5, 8.6, 12.7), windows=(2.0,))
    with at(T(-XW, 0, 0), R(90)): wall(YS, Y0, 0, [(-2, 0), (6, 1), (-6.7, 11), (10.65, 12)], True, **side)
    with at(T(XW, 0, 0), R(-90)): wall(-Y0, -YS, 0, [(-6, 6), (2, 7), (-10.65, 13), (6.7, 14)], True, **{k: [-x for x in v] for k, v in side.items()})
    with at(T(0, Y0, 0)):
        for s, i in ((-1, 2), (1, 5)): wall(*sorted((s * XW, s * LX)), 0, [(s * 11.5, i)], True, posts=(s * 14.4, s * 8.6))
        for s, i in ((-1, 3), (1, 4)): wall(*sorted((s * LX, s * 2.88)), LAND, [(s * 4.6, i)], False)
    # the landing, two more doors on it, and columns that carry a beam above
    box((0, (LY + Y0) / 2, LAND / 2 - .03), (2 * LX, Y0 - LY, LAND - .06), c('hwall')); tiles(-LX, LX, LY, LY + 5.4, LAND, 1.8 / 2); box((0, Y0 - .03, LAND - .03), (2 * LX, .3, .055), c('stone')); box((0, LY - .04, LAND - .12), (2 * LX + .1, .2, .24), c('stone')); box((0, LY - .04, .16), (2 * LX + .1, .2, .32), c('stone'))
    for s in (-1, 1):
        box((s * (LX + .03), (LY + Y0) / 2, LAND - .12), (.16, Y0 - LY, .24), c('stone')); box((s * (LX + .03), (LY + Y0) / 2, .16), (.16, Y0 - LY, .32), c('stone')); m = s * (LX + SX) / 2 - s * .05
        box((m, LY - .02, 1.52), (2.5, .06, 1.7), c('hpanel')); quadring(m, 1.52, 2.5, 1.7, LY - .04, .1, 'brass', .1); disc(m, LY - .05, 1.52, .62, .08, 'brass'); disc(m, LY - .12, 1.52, .52, .03, 'carpet'); star(m, LY - .17, 1.52, .42)
        for k in range(8): baluster(s * (SX + .38 + k * .42), LY + .12, LAND)
        for k in range(12): baluster(s * (LX - .12), LY + .5 + k * .42, LAND)
        box((s * (SX + LX) / 2, LY + .12, LAND + .74), (LX - SX, .2, .12), c('stone')); box((s * (LX - .12), (LY + Y0) / 2, LAND + .74), (.2, Y0 - LY, .121), c('stone'))
        with fine(), at(T(s * 6.75, LY - .25, 0)): lathe([(.52, 0), (.52, .22), (.44, .30), (.44, .42), (.34, .52), (.36, 3.), (.30, 7.7), (.36, 7.76), (.30, 7.84), (.44, 8.06), (.44, 8.2)], c('marble'), 32); box((0, 0, 8.3), (1.0, 1.0, .22), c('stone'))
        box((s * 6.75, (LY + Y0) / 2, 8.68), (.7, Y0 - LY + .8, .6), c('hwall')); _urn(s * 7.9, 9.2, .34, .6, 'clay'); fronds(s * 7.9, 9.2, .52, 9, .85, .15, 'leaf2', 1.1, 14 + s)
        for x, y, q in ((15.8, 13.8, 1), (15.9, 2.0, 3)): _urn(s * x, y, .42, .72, 'clay'); fronds(s * x, y, .64, 11, 1.2, .18, 'leaf2', 1.2, 4 + s + q)
    box((0, LY - .25, 8.68), (14.2, .7, .6), c('hwall')); box((0, LY - .25, 8.99), (14.5, .95, .12), c('stone')); box((0, LY - .62, 8.44), (13, .06, .1), c('brass'))
    # the stairs
    n = 18
    for i in range(n): z = LAND * (i + 1) / n; h = LAND / n; y = SY + (LY - SY) * i / n; d = LY - y; box((0, y + d / 2, z - h / 2), (2 * SX, d, h), c('marble')); box((0, y + .16, z + .006), (2.2, .32, .012), c('brass')); box((0, y + .16, z + .009), (2.0, .325, .018), c('carpet')); box((0, y - .006, z - h / 2), (2.0, .012, h), c('carpet'))
    for s in (-1, 1):
        x = s * (SX - .1); Q = lambda y: LAND * min(1, max(0, (y - SY) / (LY - SY))) + .08
        for k in range(12): y = SY + .55 + k * .43; baluster(x, y, Q(y) - .02)
        tube([(x, SY + .1, Q(SY + .1) + .72), (x, LY, Q(LY) + .70)], .09, c('stone'), 12); newel(x, SY + .02, 0); newel(x, LY + .12, LAND)
        newel(s * (LX - .12), LY + .12, LAND)
    # a big arch for the gate, and behind it a small room with three more doors
    X = 2.88; n = 24; A = [math.pi * k / n for k in range(n + 1)]
    with at(T(0, Y0 + .15, LAND)):
        g = GX + .02  # the wall sits a little behind the marble
        for s in (-1, 1): box((s * (g + X) / 2, 0, HH / 2), (X - g, .3, HH), c('hwall')); box((s * (GX + .11), -.03, SP / 2), (.22, .44, SP), c('marble')); box((s * (GX + .11), -.05, .17), (.30, .52, .34), c('stone')); box((s * (GX + .10), -.05, SP - .02), (.34, .54, .16), c('stone'))
        for a, b in zip(A, A[1:]):
            p, q = -g * math.cos(a), -g * math.cos(b); prism([(p, SP + g * math.sin(a)), (q, SP + g * math.sin(b)), (q, HH), (p, HH)], .3, c('hwall'))
        for k in range(11):  # the stones of the arch
            a, b = math.pi * k / 11 + .012, math.pi * (k + 1) / 11 - .012; t = .22; D = [a, (a + b) / 2, b]
            if k != 5: prism_at0(0, -.03, 0, [(-GX * math.cos(u), SP + GX * math.sin(u)) for u in D] + [(-(GX + t) * math.cos(u), SP + (GX + t) * math.sin(u)) for u in D[::-1]], .44, 'marble')
        prism_at0(0, -.06, 0, [(-.26, SP + GX - .06), (.26, SP + GX - .06), (.33, SP + GX + .36), (-.33, SP + GX + .36)], .54, 'stone'); ball((0, -.35, SP + GX + .16), (.11, .06, .11), c('brass'), 16)
    B0 = Y0 + .28; ym, yl = (B0 + YB) / 2, YB - B0
    with at(T(0, 0, LAND)):
        box((0, Y0 - .07, HH - .12), (2 * X, .5, .24), c('stone')); box((0, ym, -.052), (2 * AX + .3, yl + .5, .1), c('floor'))
        for s in (-1, 1):
            box((s * (AX + .15), ym + .15, HH / 2), (.3, yl + .3, HH), c('hwall')); box((s * (AX - .03), ym, .55), (.06, yl, 1.1), c('hpanel')); box((s * (AX - .04), ym, 1.13), (.1, yl, .08), c('wood2')); box((s * (AX - .05), ym, HH - .087), (.5, yl, .18), c('stone'))
            with at(T(s * (AX - .02), YB - .7, 2.75)): box((0, 0, 0), (.06, .16, .34), c('brass')); tube(curve([(0, 0, -.08), (-s * .16, 0, -.12), (-s * .2, 0, .04)], 5), .02, c('brass'), 8); ball((-s * .2, 0, .15), .12, c('lampy'), 20)
        jamb = AX - 2.1 - OW / 2
        with at(T(0, YB, 0)):
            for x, w in ((-1.05, .6), (1.05, .6), (-AX + jamb / 2, jamb), (AX - jamb / 2, jamb)): box((x, .15, HH / 2), (w, .3, HH), c('hwall'))
            for x, i in ((-2.1, 8), (0, 9), (2.1, 10)):
                with at(T(x, 0, 0)): opening(i, HH, 2.08)
            box((0, -.05, HH - .083), (2 * AX, .5, .18), c('stone'))
    def runner(y0, y1, z): box((0, (y0 + y1) / 2, z + .009), (2.2, y1 - y0, .018), c('brass')); box((0, (y0 + y1) / 2, z + .012), (2.0, y1 - y0 + .01, .024), c('carpet'))
    runner(YS, -5, 0); runner(1.05, SY, 0); runner(LY, YB, LAND)
    with at(T(0, -2, 0)): middle()
def star(x, y, z, r, col='gold'): prism_at0(0, y, 0, [(x + (r if k % 2 == 0 else r * .45) * math.sin(k * pi / 5), z + (r if k % 2 == 0 else r * .45) * math.cos(k * pi / 5)) for k in range(9, -1, -1)], .05, col)
def middle():  # the round spot in front of the stairs is kept free for something very big; a sun around it
    for k in range(24):
        a, d, r = 2 * pi * k / 24, .115, 4.6 if k % 2 else 4.0; st.B.add([(3.0 * math.cos(a - d), 3.0 * math.sin(a - d), .006), (r * math.cos(a), r * math.sin(a), .006), (3.0 * math.cos(a + d), 3.0 * math.sin(a + d), .006)], [(0, 1, 2)], c('honey2' if k % 2 else 'w8'), None, False)
    ring(1.9, 3.0, .010, 'carpet'); ring(1.82, 1.9, .012, 'brass'); ring(3.0, 3.09, .012, 'brass')
    with fine(): lathe([(1.5, 0), (1.5, .14), (1.42, .18), (1.42, .30), (1.48, .34), (1.48, .40)], c('stone'), 64)
    ring(.0, 1.36, .405, 'wood2'); P = [(1.68 * math.cos(a), 1.68 * math.sin(a)) for a in np.linspace(pi / 8, 2 * pi + pi / 8, 9)]
    for i in range(8):
        x, y = P[i]; q = P[i + 1]; lathe_at(x, y, [(.12, 0), (.12, .03), (.03, .06), (.026, .8), (.05, .84), (.01, .9)], 'brass'); tube(curve([(x, y, .76), ((x + q[0]) / 2, (y + q[1]) / 2, .54), (*q, .76)], 5), .028, c('cloth1'), 8)
def lathe_at(x, y, prof, col, n=20):
    with at(T(x, y, 0)): lathe(prof, c(col), n)
def emblems():
    for e, (x, y, z, a) in zip(EMBLEM(), DOORS):
        with at(T(x, y, z), R(a), T(0, -.15, 3.32)): brassed(*e, .62)
    for e, (x, y, z, a) in zip([(I.brush, R(0)), (I.tulip, R(0)), (I.scallop, R(0)), (envelope_, R(0))], RDOORS):
        with at(T(x, y, z), R(a), T(0, -.15, 3.32)): brassed(*e, .60)
def envelope_():
    box((0, 0, 0), (1.3, .10, .86), c('paper')); tube([(-.62, -.07, .40), (0, -.07, -.08), (.62, -.07, .40)], .03, c('ink'), 6); ball((0, -.08, -.06), (.13, .05, .13), c('w7'), 14)
def doors():  # shut and boarded up
    for s in (-1, 1): box((s * .375, .12, OH / 2), (.74, .08, OH - .02), c('board')); box((s * .375, .07, .5), (.5, .03, .6), c('wood2')); box((s * .375, .07, 1.6), (.5, .03, 1.1), c('wood2')); ball((s * .09, .03, 1.12), .045, c('brass'), 12)
    for z, a, l in ((.55, 7, 1.95), (1.15, -9, 2.0), (1.78, 5, 1.9)):
        with at(T(0, -.17, z), R(a, 'Y')):
            box((0, 0, 0), (l, .06, .24), c('trunk'))
            for s in (-1, 1): ball((s * (l / 2 - .1), -.035, .05), .022, c('iron2'), 8); ball((s * (l / 2 - .1), -.035, -.05), .022, c('iron2'), 8)
def gate(s):  # one half of the big gate, s: -1 the left one, 1 the right one. Its hinge is at x = 0, it reaches to the middle at -s * GX
    X = lambda u: -s * (GX - u)  # u: how far from the middle of the gate
    top = lambda u: arch(u) - .07; iron, gold = c('iron2'), c('brass')
    box((X(GX - .06), 0, (SP + .30) / 2), (.10, .11, SP + .30), iron); box((X(.045), 0, (top(.05) + .04) / 2), (.08, .11, top(.05) - .04), iron)
    for z, h in ((.12, .14), (1.02, .09), (1.34, .09), (SP - .02, .11)): box((X(GX / 2), 0, z), (GX - .1, .085, h), iron)
    tube([(X(GX * math.sin(a) * .963 + .02), 0, SP + GX * math.cos(a) * .963) for a in np.linspace(0, pi / 2, 16)], .05, iron, 10)
    U = np.linspace(.24, GX - .24, 9)
    for u in U: tube([(X(u), 0, .1), (X(u), 0, top(u) - .02)], .027, iron, 10); ball((X(u), 0, 1.92), (.05, .05, .075), gold, 14)
    for u in (U[:-1] + U[1:]) / 2: tube([(X(u), 0, .1), (X(u), 0, .80)], .02, iron, 8); lathe_y0(X(u), .80, gold)  # short bars with points between the long ones
    for k in range(10): u = .20 + k * (GX - .40) / 9; ring_xz(X(u), 1.18, .098, .017, gold)  # a row of rings between the two rails
    for u, r in ((.48, .32), (1.10, .26), (1.60, .20)):  # rings in the arch
        ring_xz(X(u), SP + .06 + r, r, .026, gold); ball((X(u), 0, SP + .06 + r), (.05, .04, .05), gold, 14)
    for z in (.45, 1.75, SP - .02): box((X(GX - .02), 0, z), (.11, .16, .15), gold)  # hinges
def ring_xz(x, z, r, w, col): tube([(x + r * math.cos(a), 0, z + r * math.sin(a)) for a in np.linspace(0, 2 * pi, 25)], w, col, 8)
def lathe_y0(x, z, col):
    with at(T(x, 0, z)): lathe([(.022, 0), (.045, .03), (.035, .06), (.004, .17)], col, 12)
def gate_l(): gate(-1)
def gate_r(): gate(1)
def gatelock():  # chains across the middle and a lock as big as a head
    b = .24 + 6 * (GX - .48) / 8  # the bar the ends are slung around
    for z0, z1 in ((1.50, 2.30), (2.30, 1.50)):
        P = [(-b + 2 * b * t, -.075 - .03 * math.sin(pi * t) - .015 * (k % 2), z0 + (z1 - z0) * t - .10 * math.sin(pi * t)) for k, t in enumerate(np.linspace(0, 1, 45))]
        for k in range(44): tube([P[k], P[k + 1]], .026 if k % 2 else .038, c('steel2'), 6)
        for x, z in ((-b, z0), (b, z1)):
            Q = [(x + .072 * math.cos(a), .072 * math.sin(a), z + .012 * math.sin(2 * a)) for a in np.linspace(0, 2 * pi, 9)]
            for k in range(8): tube([Q[k], Q[k + 1]], .026 if k % 2 else .036, c('steel2'), 6)
    with fine(), at(T(0, -.12, 1.66), R(90, 'X')): lathe([(.01, 0), (.30, 0), (.32, .03), (.32, .13), (.29, .17), (.24, .17), (.22, .15), (.01, .15)], c('brass'), 40)
    tube(curve([(-.18, -.20, 1.90), (-.18, -.20, 2.12), (0, -.20, 2.28), (.18, -.20, 2.12), (.18, -.20, 1.90)], 6), .045, c('steel'), 12); ball((0, -.275, 1.71), (.06, .012, .06), c('black'), 16); prism_at0(0, -.275, 0, [(-.025, 1.70), (-.05, 1.54), (.05, 1.54), (.025, 1.70)], .02, 'black')

# ------------------------------------------------------------------ the rooms. 9.2 wide; the back wall is at y = 3.9 and people stay south of 2.8
WW, DD, HR = 4.6, 3.9, 3.6
def shell(wall, panel, floor, mat, trim='wood2', back=True, side=None):
    side = side or wall; box((0, .15, -.1), (9.8, 7.5, .2), c(floor)); box((0, -3.72, -.2), (9.8, .24, .42), c('stone2'))
    if back:
        box((0, DD + .15, HR / 2), (9.8, .3, HR), c(wall)); box((0, DD + .1, HR + .05), (9.8, .5, .12), c(trim))
        if panel: box((0, DD - .02, .5), (9.2, .06, 1.0), c(panel)); box((0, DD - .04, 1.03), (9.2, .12, .08), c(trim)); box((0, DD - .04, .08), (9.2, .1, .16), c(trim))
    for s in (-1, 1):
        with at(T(s * (WW + .15), 0, 0), R(90)): prism([(-3.4, 0), (DD, 0), (DD, HR), (-.4, HR), (-3.4, 1.1)], .3, c(side)); prism([(-.42, HR), (DD, HR), (DD, HR + .1), (-.42, HR + .1)], .38, c(trim)); prism([(-3.44, 1.1), (-.42, HR), (-.42, HR + .1), (-3.44, 1.2)], .38, c(trim))
        if panel: box((s * (WW - .02), .25, .5), (.06, 7.3, 1.0), c(panel)); box((s * (WW - .04), .25, 1.03), (.12, 7.3, .08), c(trim)); box((s * (WW - .04), .25, .08), (.1, 7.3, .16), c(trim))
    box((0, -2.55, .008), (2.1, 2.1, .016), c('brass')); box((0, -2.55, .012), (1.9, 1.9, .024), c(mat)); ring_at(0, .9, 1.02, 1.12, .010, 'brass'); ring_at(0, .9, 0, 1.02, .008, mat)
def ring_at(x, y, a, b, z, col):
    with at(T(x, y, 0)): ring(a, b, z, col, 40)

def s_bugs(): shell('bugw', 'bugp', 'floor', 'w0')
def s_sea(): shell('seaw', 'seap', 'tile', 'w1', 'white')
def s_animals(): shell('aniw', 'anip', 'floor', 'w2')
def s_plants():
    shell('plaw', None, 'tile', 'w3', 'white')
    for x in np.arange(-4.6, 4.7, 1.15): box((x, DD - .03, HR / 2), (.08, .1, HR), c('white'))
    for z in (.9, 1.8, 2.7): box((0, DD - .03, z), (9.2, .1, .07), c('white'))
    for s in (-1, 1):
        for y in np.arange(-3.0, 3.9, 1.15): h = HR if y > -.4 else 1.1 + (y + 3.4) / 3 * 2.5; box((s * (WW - .03), y, h / 2), (.1, .08, h), c('white'))
        for z, y0 in ((.9, -3.4), (1.8, -2.5), (2.7, -1.5)): box((s * (WW - .03), (y0 + DD) / 2, z), (.1, DD - y0, .07), c('white'))
    for y in (3.85, 2.6): tube(curve([(-4.7, y, HR), (-3.4, y, HR + .75), (0, y, HR + 1.15), (3.4, y, HR + .75), (4.7, y, HR)], 6), .05, c('white'), 8)
    for x in (-3.0, 0, 3.0): z = HR + 1.13 - abs(x) * .14 - (.06 if x else 0); tube([(x, 3.85, z), (x, 2.6, z)], .035, c('white'), 8)
def s_fossils(): shell('foss', None, 'st1', 'w4', 'stone2')
def s_rocks(): shell('roc', None, 'rocp', 'w5', 'rocp')
def s_artifacts(): shell('artw', None, 'tile', 'w6', 'artp')
def s_history(): shell('hisw', 'hisp', 'floor', 'w7')
def s_art(): shell('whitew', None, 'pale', 'w8', 'marble')
def s_science(): shell('sciw', 'scip', 'floor', 'w9', 'brass')
def s_oddities(): shell('oddw', None, 'oddp', 'w10', 'oddp')

def d_bugs():
    r = random.Random(5)
    for q in range(-4, 5):  # a honeycomb across the wall
        for k in range(-3, 4):
            x = q * .47; z = 2.3 + (k + (q % 2) * .5) * .54; d = math.hypot(x / 1.25, z - 2.35)
            if d > 1.12 + r.uniform(-.12, .12) or z > 3.45 or z < 1.25: continue
            h = r.choice((.10, .16, .22)); P = [(x + .295 * math.cos(a), z + .295 * math.sin(a)) for a in np.linspace(0, 2 * pi, 6, False)]
            with at(T(0, 3.88 - h / 2, 0)): prism(P, h, c('honey')); prism([(x + (a - x) * .74, z + (b - z) * .74) for a, b in P], h + .012, c('honey3' if r.random() < .4 else 'honey2'))
    tube(curve([(-4.6, 3.7, 2.9), (-3, 3.55, 3.25), (0, 3.6, 3.42), (3, 3.55, 3.2), (4.6, 3.7, 2.8)], 6), [.09 - .002 * i for i in range(25)], c('bark'), 10)
    for i in range(30): x = r.uniform(-4.4, 4.4); z = 3.3 - .035 * x * x * .6; l = r.uniform(.3, .5); d = r.uniform(-.3, .3); leafy([(x, 3.55, z), (x + d * .5, 3.4, z - l * .5), (x + d, 3.32, z - l)], .11, c('frond2' if i % 3 else 'frond'), up=(0, -1, 0))
    for s in (-1, 1):
        table(s * 3.25, 3.3, 1.9, .85, .8); x0 = s * 3.25  # a terrarium: only the brass edges, no panes
        box((x0, 3.3, .87), (1.5, .62, .14), c('soil')); box((x0, 3.6, 1.35), (1.5, .03, .9), c('gpane'))
        for a in (-1, 1):
            for b in (-1, 1): tube([(x0 + a * .75, 3.3 + b * .31, .8), (x0 + a * .75, 3.3 + b * .31, 1.82)], .022, c('brass'), 6)
            for z in (.81, 1.82): tube([(x0 - .75, 3.3 + a * .31, z), (x0 + .75, 3.3 + a * .31, z)], .022, c('brass'), 6); tube([(x0 + a * .75, 2.99, z), (x0 + a * .75, 3.61, z)], .022, c('brass'), 6)
        tube(curve([(x0 - .5, 3.3, .9), (x0 - .2, 3.35, 1.25), (x0 + .15, 3.25, 1.4), (x0 + .5, 3.3, 1.66)], 5), .04, c('bark'), 8); fronds(x0 - .35, 3.25, .92, 6, .4, .06, 'leaf2', 1.0, 7); fronds(x0 + .4, 3.35, .92, 6, .36, .06, 'leaf', 1.1, 9); rock(x0 + .1, 3.2, .95, .16, 'rock', 3)
        with at(T(x0 + .05 * s, 3.12, .92), S(.3)): st.mushroom(.6, .45)
        _urn(s * 4.15, 1.6, .3, .5, 'clay'); fronds(s * 4.15, 1.6, .45, 8, .8, .13, 'leaf2', 1.3, 11 + s)
        for y in (.3, 2.5):  # leaf prints
            with at(T(s * 4.55, y, 2.1), R(-90 * s)): box((0, 0, 0), (.8, .06, 1.0), c('wood2')); box((0, -.035, 0), (.66, .03, .86), c('paper')); leafy([(0, -.06, -.34), (.02, -.06, 0), (0, -.06, .36)], .17, c('frond'), up=(0, -1, 0)); tube([(0, -.075, -.4), (0, -.075, .3)], .008, c('frond2'), 5)

def coral(x, y, z, l, r0, col, sd, n=3):
    g = random.Random(sd)
    def br(p, d, l, r_, n):
        q = p + d * l; tube([p, q], [r_, r_ * .82], c(col), 7)
        if not n: ball(q, r_ * 1.05, c(col), 8); return
        for k in range(3 if n > 1 else 2): br(q, (d + Vector((g.uniform(-.75, .75), g.uniform(-.35, .35), g.uniform(-.05, .5)))).normalized(), l * g.uniform(.62, .85), r_ * .78, n - 1)
    br(Vector((x, y, z)), Vector((0, 0, 1)), l, r0, n)
def d_sea():
    g = random.Random(8)
    for x0, w in ((-3.05, 2.5), (0, 3.0), (3.05, 2.5)):
        z0, h = .8, 1.95; box((x0, 3.55, z0 / 2), (w + .24, .66, z0), c('seap')); quadring(x0, z0 + h / 2, w, h, 3.28, .12, 'steel', .1); box((x0, 3.86, z0 + h * .3), (w, .06, h * .6), c('deep')); box((x0, 3.86, z0 + h * .8), (w, .06, h * .4), c('w1'))
        for s in (-1, 1): box((x0 + s * (w / 2 + .03), 3.58, z0 + h / 2), (.06, .6, h), c('deep'))
        box((x0, 3.58, z0 + h + .06), (w + .24, .62, .12), c('steel2')); ball((x0, 3.6, z0), (w * .5, .3, .16), c('sandy'), 26, .1, 3, int(x0 * 3) + 20); box((x0, 3.56, z0 + .03), (w, .6, .08), c('sandy'))
        for k in range(5): x = x0 + g.uniform(-w / 2 + .2, w / 2 - .2); H = g.uniform(.8, 1.5); P = [(x + .07 * math.sin(t * 5 + k), 3.7, z0 + .05 + H * t) for t in np.linspace(0, 1, 9)]; tube(P, [(.055 * (1 - t) + .012, .012) for t in np.linspace(0, 1, 9)], c('kelp'), 6, up=(0, 1, 0))
        for k, (cc, dx) in enumerate((('coral', -.32), ('coral2', .30), ('coral3', .06))): coral(x0 + dx * w, 3.5, z0 + .08, .22, .05, cc, int(x0 * 7) + k * 5 + 31)
        rock(x0 - .1 * w, 3.45, z0 + .12, .2, 'rock', 6); rock(x0 + .42 * w, 3.55, z0 + .15, .24, 'roc', 9)
        for k in range(9): ball((x0 + .2 * w + g.uniform(-.06, .06), 3.5, z0 + .4 + k * .16), g.uniform(.015, .035), c('glass'), 8)
    n = 23; w = 9.2 / n  # waves along the top
    for i in range(n): x = -4.6 + (i + .5) * w; st.B.add([(x + w / 2 * math.cos(a), 3.84, 3.16 - .15 * math.sin(a)) for a in np.linspace(0, pi, 9)], [tuple(range(9))], c('white'), None, False)
    box((0, 3.86, 3.3), (9.2, .05, .28), c('white'))
    for s in (-1, 1):
        for y in (.6, 2.3):
            with at(T(s * 4.58, y, 2.1), R(-90 * s)):
                with fine(), at(R(90, 'X')): lathe([(.36, 0), (.46, 0), (.48, .05), (.44, .1), (.36, .08)], c('brass'), 28); lathe([(.004, .085), (.35, .085), (.35, .092), (.004, .092)], c('deep2'), 28)
                for k in range(8): a = k * pi / 4; ball((.42 * math.cos(a), -.10, .42 * math.sin(a)), .025, c('brass'), 8)
    with at(T(-4.1, 1.0, .02), R(20), R(12, 'X')):  # an anchor against the wall
        tube([(0, 0, .15), (0, 0, 1.35)], .055, c('iron2'), 10); tube([(-.34, 0, 1.12), (.34, 0, 1.12)], .045, c('iron2'), 10); tube(curve([(-.5, 0, .45), (-.3, 0, .16), (0, 0, .06), (.3, 0, .16), (.5, 0, .45)], 5), .055, c('iron2'), 10); tube([(.12 * math.cos(a), 0, 1.46 + .12 * math.sin(a)) for a in np.linspace(0, 2 * pi, 15)], .03, c('iron2'), 8)
        for s in (-1, 1): prism([(s * .5 - .11, .38), (s * .5 + .11, .38), (s * .52, .62)], .09, c('iron2'))
    for k in range(4): tube([(4.05 + (.34 - .02 * k) * math.cos(a), 1.2 + (.34 - .02 * k) * math.sin(a), .06 + k * .085) for a in np.linspace(0, 2 * pi, 21)], .05, c('ropec'), 8)

def d_animals():
    for i, k in enumerate(('sky3', 'sky2', 'sky1')): box((0, 3.87, 1.25 + i * .7 + .35), (8.6, .04, .72), c(k))
    H1 = [(-4.3, 1.0), (4.3, 1.0), (4.3, 1.9), (3.2, 2.3), (2.0, 1.9), (.9, 2.55), (-.3, 2.0), (-1.7, 2.7), (-3.0, 2.0), (-4.3, 2.35)]; H2 = [(-4.3, .9), (4.3, .9), (4.3, 2.0), (3.4, 1.6), (2.2, 1.95), (.6, 1.45), (-1.0, 1.8), (-2.4, 1.4), (-3.6, 1.85), (-4.3, 1.5)]
    for P, y, k in ((H1, 3.82, 'hill1'), (H2, 3.74, 'hill2')):
        with at(T(0, y, 0)): prism(P, .05, c(k))
    quadring(0, 2.1, 8.6, 2.4, 3.8, .16, 'wood2', .2); box((0, 3.36, .16), (8.9, 1.05, .32), c('anip'))
    r = random.Random(12); st.height = lambda x, y: 0.
    for i in range(9): ball((-4 + i * 1.0, 3.42, .3), (.75, .46, .16 + .07 * (i % 3)), c('moss'), 18, .1, 3, i)
    for x, s in ((-3.6, .62), (-2.75, .48), (3.7, .66), (2.95, .46), (1.75, .36)):
        with at(T(x, 3.5, .36), S(s)): st.pine(0, 0, 1, 0)
    for x in (-1.9, -1.45, 1.2):  # birches
        tube([(x, 3.55, .2), (x + .04, 3.55, 1.6), (x - .02, 3.6, 3.2)], [.085, .075, .06], c('birch'), 12)
        for k in range(7): z = .55 + k * .37; tube([(x + .02 - .06, 3.475, z), (x + .02 + .05, 3.468, z + .02)], .013, c('black'), 5)
    with at(T(.1, 3.32, .46), R(90, 'Y')): lathe([(.0, -.7), (.17, -.7), (.18, 0), (.16, .7), (.0, .7)], c('bark'), 16)
    rock(-3.1, 3.15, .42, .3, 'rock', 4); rock(2.35, 3.15, .4, .24, 'rock', 7)
    for i in range(34):
        x = r.uniform(-4.2, 4.2); y = r.uniform(2.98, 3.35)
        for k in range(4): a = r.uniform(0, 6.28); tube([(x, y, .3), (x + .05 * math.cos(a), y + .05 * math.sin(a), .5), (x + .13 * math.cos(a), y + .1 * math.sin(a), .62)], [.02, .015, .003], c('stem2' if i % 2 else 'stem'), 5)
    for i in range(7):  # a trail of paw prints
        y = -2.2 + i * .42; x = .17 * (-1) ** i + .9
        with at(T(x, y, .014), R(-8)):
            for px, py, a, b in ((0, 0, .085, .07), (-.09, .11, .03, .04), (-.03, .15, .03, .045), (.035, .15, .03, .045), (.095, .11, .03, .04)): st.B.add([(px + a * math.cos(t), py + b * math.sin(t), 0) for t in np.linspace(0, 2 * pi, 12, False)], [tuple(range(12))], c('soil'), None, False)
    for s in (-1, 1):
        box((s * 4.2, 1.5, .24), (.6, 1.5, .48), c('wood')); box((s * 4.2, 1.5, .5), (.66, 1.56, .06), c('cloth1'))
        for y in (.9, 2.1):
            with at(T(s * 4.56, y, 2.15), R(-90 * s)): box((0, 0, 0), (.9, .07, .7), c('wood2')); box((0, -.04, 0), (.76, .03, .56), c('sky2')); prism([(-.38, -.28), (.38, -.28), (.38, -.05), (.1, .1), (-.15, -.08), (-.38, .04)], .13, c('hill3'))

def d_plants():
    r = random.Random(21)
    def bed(x, y, w, d): box((x, y, .24), (w, d, .48), c('wood')); box((x, y, .49), (w - .1, d - .1, .04), c('soil')); box((x, y - d / 2, .46), (w + .06, .05, .06), c('wood2'))
    bed(0, 3.35, 8.9, .9); [bed(s * 4.2, 1.35, .62, 2.6) for s in (-1, 1)]
    for x, l, w, k, n in ((-3.9, 1.5, .26, 'leaf2', 8), (-2.4, 1.0, .16, 'leaf', 10), (-.9, .75, .13, 'leaf2', 9), (.7, 1.0, .2, 'leaf', 8), (2.3, .8, .14, 'leaf2', 10), (3.8, 1.45, .27, 'leaf2', 8)): fronds(x, 3.4, .48, n, l, w, k, 1.45, int(x * 10) + 60)
    for x in (-3.1, 1.5, 3.1): ball((x, 3.42, .72), (.4, .32, .34), c('leaf'), 20, .1, 4, int(x * 5) + 30)
    for i in range(26):  # flowers along the front
        x = -4.2 + i * .336 + r.uniform(-.08, .08); y = 3.02 + r.uniform(0, .1); h = r.uniform(.14, .34); tube([(x, y, .48), (x + .02, y, .5 + h)], .012, c('stem'), 5)
        with at(T(x + .02, y - .01, .52 + h), R(35, 'X')):
            for k in range(6): a = k * pi / 3; ball((.06 * math.cos(a), .06 * math.sin(a), 0), (.045, .045, .016), c(('pink', 'coral2', 'white', 'petalb')[i % 4]), 8)
            ball((0, 0, .015), (.032, .032, .022), c('gold'), 8)
    for s in (-1, 1):
        for y, k in ((.5, 'leaf2'), (1.35, 'leaf'), (2.2, 'leaf2')): fronds(s * 4.2, y, .5, 8, .62, .12, k, 1.4, int(y * 7) + 5 + s)
    for x in (-2.0, 2.0):  # hanging baskets
        z = 2.75; tube([(x, 2.6, z + .3), (x, 2.6, HR + 1.0)], .012, c('iron2'), 5)
        with at(T(x, 2.6, z - .12)): lathe([(.02, 0), (.2, .06), (.3, .24), (.31, .28), (.27, .27)], c('trunk'), 20); ball((0, 0, .3), (.3, .3, .16), c('leaf'), 16, .1, 4, 3)
        for k in range(4): a = k * pi / 2 + .4; tube([(x + .3 * math.cos(a), 2.6 + .3 * math.sin(a), z + .15), (x, 2.6, z + .62)], .008, c('iron2'), 4)
        for i in range(9):
            a = i * .7; l = r.uniform(.4, .8); X, Y = x + .28 * math.cos(a), 2.6 + .28 * math.sin(a); tube([(X, Y, z + .2), (X + .08 * math.cos(a), Y + .08 * math.sin(a), z), (X + .1 * math.cos(a), Y + .1 * math.sin(a), z - l)], .012, c('stem'), 5)
            for k in range(4): zz = z - l * k / 4; d = .09 * (-1) ** k; leafy([(X + .1 * math.cos(a), Y + .1 * math.sin(a), zz), (X + .1 * math.cos(a) + d, Y - .05, zz - .05), (X + .1 * math.cos(a) + d * 1.8, Y - .07, zz - .13)], .05, c('frond2'),up=(0, -1, 0))
    with at(T(3.2, 2.45, 0), R(-30)):  # a watering can
        lathe([(.2, 0), (.2, .02), (.19, .36), (.17, .38), (.15, .37)], c('w9'), 22); tube([(.17, 0, .1), (.4, 0, .36), (.46, 0, .44)], [.045, .03, .028], c('w9'), 10); ball((.49, 0, .47), (.05, .07, .05), c('w9'), 12); tube(curve([(-.18, 0, .08), (-.36, 0, .22), (-.3, 0, .44), (-.12, 0, .42)], 5), .02, c('w9'), 8)

def d_fossils():
    r = random.Random(4); xs = np.linspace(-4.6, 4.6, 40); lev = [0, .55, 1.0, 1.55, 2.0, 2.55, 3.05, 3.55]; f = lambda k, x: lev[k] + (0 if k in (0, 7) else .13 * math.sin(x * .9 + k * 1.3) + .06 * math.sin(x * 2.3 + k))
    for k, q in enumerate(('st4', 'st3', 'st1', 'st5', 'st2', 'st1', 'st2')):  # layers of old ground
        d = (.32, .16, .26, .12, .22, .10, .18)[k]; P = [(x, f(k, x)) for x in xs] + [(x, f(k + 1, x)) for x in xs[::-1]]; y0 = 3.9 - d; n = len(xs); V = [(x, y0 + .03 * math.sin(x * 3 + k), z) for x, z in P]; F = [(i, i + 1, 2 * n - 2 - i, 2 * n - 1 - i) for i in range(n - 1)]; st.B.add(V, F, c(q), None, False)
        for a, b in ((k, 1), (k + 1, 0)): st.B.add([(x, y0 + .03 * math.sin(x * 3 + k), f(a if b else k + 1, x)) for x in xs] + [(x, 3.92, f(a if b else k + 1, x)) for x in xs], [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], c(q), None, False)
    P = [Vector(p) for p in curve([(-3.9, 3.58, 1.0), (-3.2, 3.55, 1.5), (-2.2, 3.55, 1.95), (-1.0, 3.55, 2.25), (.4, 3.55, 2.3), (1.5, 3.55, 2.5), (2.3, 3.55, 2.95), (2.8, 3.55, 3.0)], 7)]; m = len(P)  # a long skeleton lying in them
    tube(P, [.03 + .06 * math.sin(pi * i / (m - 1)) for i in range(m)], c('bone'), 10)
    for i in range(0, m, 1): k = math.sin(pi * i / (m - 1)); ball(P[i], (.055 + .04 * k, .09, .05 + .09 * k), c('bone'), 10); tube([P[i], P[i] + Vector((-.05, -.03, .1 + .16 * k))], [.03, .015], c('bone'), 6)
    for i in range(16, 32):
        k = math.sin(pi * (i - 15) / 18); p = P[i]; tube(curve([tuple(p), (p.x + .10, 3.42, p.z - .32 * k), (p.x - .02, 3.40, p.z - .72 * k), (p.x - .22, 3.46, p.z - .98 * k)], 4), [.036 - .0016 * j for j in range(13)], c('bone'), 7)
    for x, z in ((-1.25, 2.1), (.95, 2.2)):
        for dx in (0, .22): tube(curve([(x + dx, 3.46, z), (x + dx + .16, 3.42, z - .5), (x + dx - .06, 3.42, z - .98), (x + dx + .1, 3.42, z - 1.22)], 4), [.075, .06, .05, .045, .055, .045, .04, .035, .035, .045, .04, .035, .05], c('bone'), 8); [tube([(x + dx + .1, 3.42, z - 1.22), (x + dx + .24, 3.40, z - 1.3 - j * .05)], [.03, .012], c('bone'), 6) for j in range(3)]
    with at(T(3.05, 3.5, 3.0), R(18, 'Y')):  # the skull
        ball((.02, 0, .02), (.26, .13, .2), c('bone'), 20); prism([(.1, -.02), (.78, -.12), (.86, -.02), (.7, .1), (.2, .2)], .2, c('bone')); prism([(-.02, -.12), (.2, -.2), (.74, -.27), (.76, -.2), (.2, -.08)], .16, c('bone2')); ball((.1, -.12, .06), (.07, .04, .06), c('black'), 12); ball((.62, -.1, .03), (.03, .02, .025), c('black'), 8)
        for i in range(6): tube([(.3 + i * .08, -.08, -.05 - i * .012), (.31 + i * .08, -.08, -.14 - i * .012)], [.02, .003], c('white'), 5)
    for x, z, s in ((-2.9, .55, .42), (2.4, .8, .5), (3.7, 1.45, .3), (-4.0, 2.4, .36)):
        with at(T(x, 3.6, z)): brassed(I.ammonite, R(r.uniform(0, 90), 'Y'), s, 'bone2', .7)
    for s in (-1, 1):  # digging trays
        box((s * 4.05, 1.4, .3), (.95, 1.7, .6), c('wood2')); box((s * 4.05, 1.4, .61), (.85, 1.6, .04), c('sandy')); rock(s * 4.0, 1.8, .66, .2, 'st3', 5); tube([(s * 4.2, .9, .67), (s * 3.9, 1.25, .67)], [.05, .03], c('bone'), 8); ball((s * 4.2, .9, .67), .07, c('bone'), 10); ball((s * 3.9, 1.25, .67), .055, c('bone'), 10)
    rock(-3.6, 3.1, .15, .34, 'st3', 8); rock(3.4, 3.15, .12, .3, 'st4', 3); rock(-1.9, 3.2, .1, .22, 'st1', 6)

def cluster(x, y, z, s, a, b, n, sd, up=(0, 0)):
    r = random.Random(sd); rock(x, y, z, s * .5, 'rocp', sd, .5)
    for i in range(n): t = i * 2.4; q = .26 * math.sqrt(i / n) * s; I.crystal(x + q * math.cos(t), y + q * math.sin(t), s * r.uniform(.55, 1.15) * (1.25 - i / n * .6), s * r.uniform(.10, .15), up[0] + r.uniform(-14, 14) - q * 60 * math.sin(t), up[1] + q * 70 * math.cos(t), c(a), c(b), z, r.uniform(0, 60))
def d_rocks():
    r = random.Random(9)
    for i in range(26): x = -4.6 + i * .37; z = r.uniform(.3, 3.2); rock(x, 3.95, z, r.uniform(.45, .7), 'roc' if i % 3 else 'rocp', i, 1.1)
    for i in range(16): rock(-4.6 + i * .62, 3.95, r.uniform(3.2, 3.6), r.uniform(.4, .55), 'roc', i + 40, .8)
    for s in (-1, 1):
        for i in range(9): rock(s * 4.68, 3.5 - i * .5, r.uniform(.4, 2.6) * (1 if i < 6 else .4), r.uniform(.4, .55), 'roc' if i % 2 else 'rocp', i + 60 + s, 1.1)
    cluster(-3.3, 3.25, .1, 1.7, 'gem', 'gem2', 9, 3); cluster(3.35, 3.3, .1, 1.45, 'teal', 'glass', 8, 5); cluster(-1.3, 3.5, 1.2, .8, 'emerald', 'emerald2', 7, 7, (50, 0)); cluster(1.2, 3.5, 2.1, .9, 'gem', 'gem2', 7, 8, (55, 10)); cluster(4.0, 1.2, .05, .8, 'amber', 'honey2', 7, 11); cluster(-4.1, .6, .05, .7, 'teal', 'glass', 6, 12); cluster(-2.6, 3.5, 2.6, .7, 'amber', 'honey2', 6, 13, (60, 0))
    for x, h in ((-2.1, 1.1), (2.3, 1.4), (-4.1, 1.7), (4.2, 1.5)): lathe_at(x, 3.35, [(.3, 0), (.2, .2), (.12, h * .5), (.05, h * .85), (.01, h)], 'roc', 14)
    for y in (2.75, 3.15): tube([(-.9, y, .07), (1.9, y, .07)], .03, c('iron2'), 8)
    for i in range(6): box((-.75 + i * .5, 2.95, .03), (.16, .7, .06), c('wood2'))
    with at(T(.75, 2.95, 0)):  # a mine cart full of ore
        prism([(-.42, .3), (.42, .3), (.56, .86), (-.56, .86)], .62, c('wood2')); [box((0, s * .32, z), (1.0 if z < .5 else 1.14, .04, .06), c('iron2')) for s in (-1, 1) for z in (.36, .84)]
        for a in (-.26, .26):
            for s in (-1, 1): disc(a, s * .30 + .04, .19, .15, .06, 'iron2', 20)
        for i in range(9): ball((-.36 + .36 * (i % 3), -.16 + .16 * (i // 3), .88), .17, c(('gold', 'copper', 'iron')[i % 3]), 10, .25, 4, i, smooth=False)
    tube([(-4.3, 2.2, 0), (-4.3, 2.2, 1.6), (-3.95, 2.1, 1.68)], .05, c('wood2'), 8); lathe2(-3.95, 2.1, 1.2, [(.02, .4), (.1, .34), (.11, .3)], 'iron2'); lathe2(-3.95, 2.1, 1.2, [(.085, .06), (.095, .18), (.085, .3)], 'lampy'); lathe2(-3.95, 2.1, 1.2, [(.11, 0), (.12, .03), (.09, .07)], 'iron2')
def lathe2(x, y, z, prof, col, n=16):
    with at(T(x, y, z)): lathe(prof, c(col), n)

def column(x, y, h, col='artp'): lathe_at(x, y, [(.42, 0), (.42, .12), (.36, .2), (.29, .28), (.26, h - .4), (.27, h - .36), (.34, h - .22), (.42, h - .16), (.42, h)], col, 28); [tube([(x + .275 * math.cos(a), y + .275 * math.sin(a), .3), (x + .25 * math.cos(a), y + .25 * math.sin(a), h - .42)], .035, c(col), 6) for a in np.linspace(0, 2 * pi, 12, False)]
def d_artifacts():
    n = 22; w = 9.2 / n
    for i in range(n):  # a painted border
        x = -4.6 + i * w; q = ('w6', 'teal', 'honey', 'artp')[i % 4]
        with at(T(0, 3.87, 0)): prism([(x + .03, 2.98), (x + w - .03, 2.98), (x + w / 2, 3.28)], .05, c(q))
    for z in (2.9, 3.36): box((0, 3.86, z), (9.2, .08, .08), c('artp'))
    for i in range(3): box((0, 3.6 - i * .0, .1 + i * .2), (9.0 - i * .5, .62 - i * .12, .2), c('tile'))
    for x in (-4.0, -1.55, 1.55, 4.0): column(x, 3.4, 2.85)
    for x, w in ((-2.78, 1.5), (2.78, 1.5)):  # stone tablets with signs nobody can read
        with at(T(x, 3.78, 1.75)):
            P = [(-w / 2, -.95), (w / 2, -.95), (w / 2, .5)] + [(w / 2 * math.cos(a), .5 + .4 * math.sin(a)) for a in np.linspace(0, pi, 11)[1:-1]] + [(-w / 2, .5)]; prism(P, .16, c('stone2')); r = random.Random(int(x * 10))
            for j in range(5):
                for i in range(6):
                    X = -.55 + i * .22; Z = .42 - j * .27; k = r.randrange(4)
                    if k == 0: ball((X, -.09, Z), (.055, .02, .055), c('st4'), 10)
                    elif k == 1: prism_y(X, Z, [(-.06, -.06), (.06, -.06), (0, .07)], 'st4')
                    elif k == 2: box((X, -.09, Z), (.03, .03, .14), c('st4')); box((X + .05, -.09, Z + .03), (.06, .03, .03), c('st4'))
                    else: tube([(X - .06, -.09, Z), (X - .02, -.09, Z + .05), (X + .02, -.09, Z - .05), (X + .06, -.09, Z)], .014, c('st4'), 5)
    disc(0, 3.88, 1.9, .82, .06, 'w6', 48); disc(0, 3.83, 1.9, .62, .05, 'honey', 40); disc(0, 3.80, 1.9, .3, .06, 'w6', 32)
    for i in range(16):
        a = i * pi / 8
        with at(T(0, 3.82, 1.9), R(math.degrees(a), 'Y')): prism([(-.07, .62), (.07, .62), (0, .98)], .05, c('honey' if i % 2 else 'teal'))
    for x, s, k in ((-3.2, .55, 0), (-2.45, .4, 1), (2.4, .45, 1), (3.2, .6, 0)):
        with at(T(x, 3.35, .6), S(s)): lathe([(.2, 0), (.24, .08), (.42, .4), (.44, .66), (.26, .94), (.2, 1.02), (.27, 1.12), (.2, 1.1)], c('clay'), 26, colf=lambda v, k=k: C['clay3'] if .5 < v[2] < .72 else C['clay2'] if v[2] > 1.05 or (k and .3 < v[2] < .4) else C['clay'])
    for s in (-1, 1):
        _urn(s * 4.1, 1.7, .36, .7, 'artp'); fronds(s * 4.1, 1.7, .62, 10, 1.0, .11, 'palm', 1.35, 3 + s)
        with at(T(s * 4.1, .2, 0), R(25 * s)): box((0, 0, .18), (.7, .6, .36), c('tile')); lathe2(0, 0, .36, [(.24, 0), (.24, .5), (.22, .5)], 'tile', 22)
def prism_y(x, z, P, col): prism([(x + a, z + b) for a, b in P], .2, c(col))

def d_history():
    for i in range(20): x = -4.4 + i * .463; [ball((x, 3.895, 1.35 + k * .5 + (i % 2) * .25), (.045, .012, .06), c('gold'), 8) for k in range(4)]  # wallpaper
    quadring(0, 2.2, 2.7, 1.55, 3.84, .11, 'wood2', .14); box((0, 3.86, 2.2), (2.7, .04, 1.55), c('deep2')); r = random.Random(6)  # an old map
    for x, z, a, b, sd in ((-.75, 2.4, .42, .34, 3), (-.55, 1.9, .24, .32, 5), (.25, 2.35, .34, .26, 8), (.35, 1.9, .2, .28, 2), (.95, 2.3, .3, .3, 4), (1.0, 1.75, .18, .13, 9)): prism_blob(x, 3.82, z, a, b, sd, 'paper')
    tube(curve([(-.6, 3.80, 1.95), (-.2, 3.80, 1.65), (.3, 3.80, 1.72), (.95, 3.80, 2.05)], 6)[::1], .012, c('w7'), 5); [ball((x, 3.79, z), .035, c('w7'), 8) for x, z in ((-.6, 1.95), (.95, 2.05))]
    with at(T(-2.55, 3.45, 0)):  # a tall clock
        box((0, .1, .3), (.78, .5, .6), c('wood2')); box((0, .12, 1.2), (.58, .4, 1.3), c('wood')); box((0, -.09, 1.2), (.36, .03, 1.05), c('slot')); box((0, .08, 2.12), (.8, .5, .72), c('wood2')); prism_at0(0, .08, 2.48, [(-.45, 0), (.45, 0), (.2, .16), (0, .3), (-.2, .16)], .5, 'wood2'); disc(0, -.16, 2.12, .29, .03, 'brass', 32); disc(0, -.18, 2.12, .25, .02, 'paper', 32)
        for i in range(12): a = i * pi / 6; tube([(.18 * math.cos(a), -.205, 2.12 + .18 * math.sin(a)), (.22 * math.cos(a), -.205, 2.12 + .22 * math.sin(a))], .009, c('ink'), 4)
        tube([(0, -.21, 2.12), (-.09, -.21, 2.2)], .013, c('ink'), 5); tube([(0, -.21, 2.12), (.06, -.21, 2.3)], .009, c('ink'), 5); tube([(0, -.12, 1.68), (.05, -.12, .95)], .012, c('brass'), 5); ball((.05, -.13, .92), (.1, .03, .1), c('brass'), 18)
    with at(T(3.0, 3.6, 0)):  # books
        box((0, .22, 1.35), (2.2, .05, 2.7), c('hisp'))
        for s in (-1, 1): box((s * 1.1, 0, 1.35), (.08, .5, 2.7), c('wood2'))
        for k in range(5): box((0, 0, .08 + k * .65), (2.2, .5, .06), c('wood2'))
        box((0, -.02, 2.74), (2.4, .58, .1), c('wood2'))
        for k in range(4):
            x = -1.02
            while x < .98:
                w = r.uniform(.06, .13); h = r.uniform(.36, .52)
                if r.random() < .12: x += .2; continue
                book(x + w / 2, -.06, .11 + k * .65, w - .008, h, 'book%d' % r.randrange(1, 6)); x += w
    with at(T(-3.8, 3.2, 0)):  # a globe
        lathe([(.3, 0), (.3, .05), (.06, .1), (.045, .62)], c('wood2'), 20); tube([(.42 * math.cos(a), 0, 1.0 + .42 * math.sin(a)) for a in np.linspace(-1.9, 1.3, 15)], .025, c('brass'), 8)
        with at(T(0, 0, 1.0), R(-23, 'Y')): ball((0, 0, 0), .36, c('deep2'), 30, colf=lambda v: C['paper'] if math.sin(v[0] * 5 + 1) + math.sin(v[1] * 6) + math.sin(v[2] * 5 + 2) > .75 else C['deep2'])
    with at(T(-4.52, 1.6, 2.2), R(90)):  # a ship's wheel
        with fine(), at(R(90, 'X')): tube([(.40 * math.cos(a), .40 * math.sin(a), .05) for a in np.linspace(0, 2 * pi, 33)], .045, c('wood'), 10); lathe([(.004, 0), (.12, 0), (.12, .1), (.004, .1)], c('brass'), 20)
        for i in range(8): a = i * pi / 4; tube([(.1 * math.cos(a), -.05, .1 * math.sin(a)), (.62 * math.cos(a), -.05, .62 * math.sin(a))], [.022, .03], c('wood'), 8)
    with at(T(4.05, 1.4, 0), R(-90)): chair()
    with at(T(4.55, 1.4, 2.2), R(-90)): box((0, 0, 0), (.9, .08, 1.1), c('brass')); box((0, -.05, 0), (.72, .03, .92), c('ink')); ball((0, -.06, .1), (.15, .03, .19), c('skin'), 18); ball((0, -.05, -.32), (.3, .03, .26), c('book1'), 18); ball((0, -.06, .25), (.17, .035, .1), c('gray'), 14); tube(curve([(-.09, -.095, .02), (0, -.1, .045), (.09, -.095, .02)], 4), .022, c('gray'), 6)
def chair():
    box((0, 0, .46), (.62, .58, .12), c('cloth1')); box((0, .27, .9), (.62, .08, .8), c('wood2')); box((0, .22, .92), (.48, .05, .6), c('cloth1'))
    for a in (-.27, .27):
        for b in (-.25, .25): box((a, b, .2), (.07, .07, .4), c('wood2'))
def prism_blob(x, y, z, a, b, sd, col): P = [(x + a * math.cos(t) * (1 + .22 * math.sin(3 * t + sd) + .1 * math.sin(7 * t + sd * 2)), z + b * math.sin(t) * (1 + .2 * math.sin(2 * t + sd) + .08 * math.sin(5 * t))) for t in np.linspace(0, 2 * pi, 26, False)]; st.B.add([(p, y, q) for p, q in P], [tuple(range(26))], c(col), None, False)
def prism_at0(x, y, z, P, d, col):
    with at(T(x, y, z)): prism(P, d, c(col))

def d_art():
    def fr(x, z, w, h, bg, col='brass', y=3.84): quadring(x, z, w, h, y, .1, col, .12); quadring(x, z, w - .06, h - .06, y - .03, .03, 'gold', .1); box((x, y + .02, z), (w, .04, h), c(bg))
    r = random.Random(14); Y = 3.83
    fr(-3.35, 2.15, 1.7, 1.25, 'sky2'); fr(-1.55, 2.3, 1.05, 1.45, 'paper', 'wood2'); fr(.85, 2.25, 2.5, 1.5, 'w9'); fr(3.35, 2.2, 1.35, 1.35, 'white', 'black')
    with at(T(0, Y - .005, 0)): prism([(-4.2, 1.53), (-2.5, 1.53), (-2.5, 1.95), (-2.9, 2.2), (-3.3, 1.9), (-3.7, 2.35), (-4.2, 1.9)], .05, c('hill2')); prism([(-4.2, 1.53), (-2.5, 1.53), (-2.5, 1.72), (-3.4, 1.86), (-4.2, 1.7)], .06, c('hill3'))
    disc(-2.85, Y, 2.5, .13, .03, 'w8', 24)
    ball((-1.55, Y - .01, 2.32), (.27, .03, .36), c('w6'), 20); ball((-1.55, Y - .02, 2.62), (.3, .03, .16), c('ink'), 18); prism_at0(-1.55, Y - .01, 1.58, [(-.42, 0), (.42, 0), (.24, .3), (-.24, .3)], .05, 'w3')
    for s in (-1, 1): ball((-1.55 + s * .1, Y - .04, 2.36), (.035, .012, .02), c('ink'), 8)
    tube([(-1.55, Y - .045, 2.36), (-1.52, Y - .05, 2.24), (-1.57, Y - .045, 2.23)], .01, c('ink'), 5); tube([(-1.64, Y - .04, 2.13), (-1.47, Y - .04, 2.14)], .012, c('w7'), 5)
    for k in range(4):  # a night sky full of curls
        x, z, q = ((.1, 2.6, .24), (1.0, 2.55, .3), (1.7, 2.7, .2), (.55, 2.15, .18))[k]; P = [(x + q * t * math.cos(t * 13), Y - .015, z + q * t * math.sin(t * 13)) for t in np.linspace(.08, 1, 40)]; tube(P, .022, c('sky1' if k % 2 else 'honey2'), 5); ball((x, Y - .02, z), (.05, .02, .05), c('lampy'), 12)
    prism_at0(.85, Y - .01, 1.5, [(-1.25, 0), (1.25, 0), (1.25, .3), (.5, .42), (-.3, .25), (-1.25, .45)], .05, 'hill3'); prism_at0(-.1, Y - .03, 1.5, [(-.12, 0), (.12, 0), (.07, .5), (0, .98), (-.07, .5)], .05, 'board1')
    for x, z, w, h, k in ((-.33, .33, .56, .56, 'w7'), (.33, .36, .5, .5, 'white'), (.35, -.35, .55, .45, 'w1'), (-.35, -.3, .5, .55, 'w8')): box((3.35 + x, Y - .02, 2.2 + z), (w, .03, h), c(k))
    for x in (0., ): box((3.35 + x, Y - .03, 2.2), (.07, .04, 1.35), c('black')); box((3.35, Y - .03, 2.23), (1.35, .04, .07), c('black'))
    for x in (-3.35, -1.55, .85, 3.35): tube(curve([(x, 3.88, 3.3), (x, 3.6, 3.36), (x, 3.55, 3.22)], 4), .014, c('brass'), 6); tube([(x - .22, 3.54, 3.2), (x + .22, 3.54, 3.2)], .045, c('brass'), 10); tube([(x - .2, 3.52, 3.17), (x + .2, 3.52, 3.17)], .03, c('lampy'), 8)
    for s in (-1, 1): tube([(s * 2.55, 3.1, .8), (s * 4.3, 3.1, .8)], .02, c('cloth1'), 6); [lathe_at(s * x, 3.1, [(.13, 0), (.13, .03), (.03, .05), (.025, .82), (.045, .86), (.01, .9)], 'brass') for x in (2.55, 3.4, 4.3)]
    with at(T(-4.05, 1.0, 0)):  # a head of marble
        box((0, 0, .5), (.55, .55, 1.0), c('marble')); lathe2(0, 0, 1.0, [(.2, 0), (.2, .05), (.1, .1), (.1, .16)], 'marble'); ball((0, 0, 1.3), (.26, .17, .17), c('marble'), 20); lathe2(0, 0, 1.36, [(.085, 0), (.08, .2)], 'marble'); ball((0, -.01, 1.72), (.16, .18, .21), c('marble'), 24); ball((0, -.19, 1.70), (.03, .04, .055), c('marble'), 10); ball((0, .03, 1.82), (.18, .19, .15), c('marble'), 18, .08, 9, 2)
        for s in (-1, 1): ball((s * .065, -.155, 1.755), (.035, .02, .018), c('tile'), 8); ball((s * .165, 0, 1.71), (.02, .035, .045), c('marble'), 8)
        tube(curve([(-.05, -.175, 1.61), (0, -.185, 1.605), (.05, -.175, 1.61)], 3), .014, c('tile'), 5)
    with at(T(4.0, 1.5, 0), R(-55)):  # an easel, somebody is still at work
        for s in (-1, 1): tube([(s * .42, -.05, 0), (s * .08, 0, 1.8)], .028, c('wood'), 8)
        tube([(0, .6, 0), (0, .02, 1.7)], .028, c('wood'), 8); box((0, -.06, .72), (.9, .1, .05), c('wood')); box((0, -.06, 1.2), (.85, .04, .9), c('white')); prism_at0(0, -.09, .78, [(-.4, 0), (.4, 0), (.4, .25), (0, .4), (-.4, .2)], .02, 'w3'); disc(.18, -.08, 1.4, .1, .02, 'w8', 18)
    box((2.35, -.35, .42), (1.5, .55, .1), c('book1')); [box((2.35 + a, -.35 + b, .18), (.06, .06, .37), c('black')) for a in (-.66, .66) for b in (-.2, .2)]

def gear(x, z, r, n, col, y=3.84):
    P = []
    for i in range(n * 4): a = 2 * pi * (i + .5) / (n * 4); q = r if i % 4 in (0, 1) else r * .84; P.append((q * math.cos(a), q * math.sin(a)))
    with at(T(x, y, z)): prism(P, .08, c(col)); disc(0, -.04, 0, r * .55, .03, 'iron2', 24); disc(0, -.06, 0, r * .16, .06, 'brass', 16)
def d_science():
    r = random.Random(2)
    box((-.3, 3.86, 2.2), (3.3, .06, 1.5), c('wood')); box((-.3, 3.83, 2.2), (3.1, .05, 1.32), c('board1')); box((-.3, 3.76, 1.46), (3.1, .16, .05), c('wood')); y = 3.80  # sums and an orbit on the blackboard
    for a, b in ((.95, .4), (.62, .26), (.3, .13)): tube([(-.75 + a * math.cos(t), y, 2.22 + b * math.sin(t)) for t in np.linspace(0, 2 * pi, 33)], .008, c('chalk'), 4)
    for x, z, q in ((-.75, 2.22, .075), (-.45, 2.22, .035), (-1.1, 2.43, .045), (.12, 2.05, .06)): ball((x, y, z), (q, .012, q), c('chalk'), 12)
    for j in range(5):
        x = .45
        while x < 1.1: w = r.uniform(.05, .14); tube([(x, y, 2.68 - j * .22), (x + w * .5, y, 2.72 - j * .22), (x + w, y, 2.67 - j * .22)], .008, c('chalk'), 4); x += w + .05
    for x, z, q, n, k in ((-3.55, 2.55, .55, 14, 'brass'), (-2.75, 1.95, .4, 11, 'copperp'), (-3.7, 1.62, .32, 9, 'steel2')): gear(x, z, q, n, k)
    table(-3.0, 3.35, 2.6, .8, .92, 'wood')  # the workbench
    for x, q, k in ((-3.9, .13, 'slime'), (-3.5, .1, 'coral'), (-2.35, .12, 'w1')): lathe2(x, 3.3, .92, [(.02, 0), (q, .03), (q * .95, q), (.04, q * 2.1), (.035, q * 3), (.05, q * 3.1)], k, 20)
    for i in range(4): lathe2(-3.15 + i * .1, 3.25, .92, [(.025, .04), (.027, .3), (.03, .31)], ('coral2', 'slime', 'w1', 'coral3')[i], 10)
    box((-3.0, 3.25, 1.09), (.46, .1, .03), c('wood2')); box((-3.0, 3.25, .94), (.46, .12, .04), c('wood2')); tube([(-2.05, 3.35, .94), (-2.05, 3.35, 1.45)], .015, c('iron2'), 6); tube(curve([(-2.05, 3.35, 1.42), (-1.9, 3.3, 1.6), (-1.8, 3.2, 1.42)], 5), .02, c('brass'), 8); lathe2(-1.78, 3.18, 1.28, [(.12, 0), (.05, .12), (.02, .16)], 'w3', 16)
    for k, (n, q) in enumerate((('brass', .55), ('steel', .85), ('copperp', 1.15))):  # planets going round under the ceiling
        tube([(q * math.cos(a) + .1, 2.95 + .55 * q * math.sin(a), 3.2 + .06 * math.sin(a + k)) for a in np.linspace(0, 2 * pi, 41)], .012, c(n), 6); a = 3.6 + k * 1.7; ball((q * math.cos(a) + .1, 2.95 + .55 * q * math.sin(a), 3.2), .07 + .035 * k, c(('w6', 'w1', 'honey')[k]), 14)
    ball((.1, 2.95, 3.2), .19, c('lampy'), 20); tube([(.1, 2.95, 3.3), (.1, 2.95, 3.7)], .015, c('brass'), 6)
    cx, cy = 3.35, 3.0; tube([(cx, cy, 0), (cx, cy, 4.3)], .07, c('iron2'), 12); n = 15; RL = []  # winding stairs up to the dome, which is not built yet
    for i in range(n):
        a = math.radians(-120 + i * 27); z = .26 * (i + 1)
        with at(T(cx, cy, z), R(math.degrees(a))): prism_flat([(.05, -.05), (.78, -.21), (.78, .21), (.05, .05)], .05, 'iron2'); tube([(.74, 0, .02), (.74, 0, .8)], .014, c('brass'), 6)
        RL.append((cx + .74 * math.cos(a), cy + .74 * math.sin(a), z + .8))
    tube(curve(RL, 4), .026, c('brass'), 8)
    for i in range(40):  # stars on the walls
        s = r.choice((-1, 1)); y_ = r.uniform(-.3, 3.6); (s < 0 or y_ > 1.9) and ball((s * 4.585, y_, r.uniform(1.4, 3.4)), r.uniform(.012, .035), c('lampy'), 6)
    with at(T(4.58, .75, 0), R(-90)):  # the way into the lab
        surround(1.3, 2.2, 'steel2'); box((0, -.02, 1.1), (1.3, .05, 2.2), c('scip')); [box((s * .33, -.055, 1.1), (.60, .05, 2.14), c('w9')) for s in (-1, 1)]
        for s in (-1, 1): quadring(s * .33, 1.55, .34, .50, -.09, .04, 'brass', .04); box((s * .33, -.085, 1.55), (.34, .02, .50), c('gpane')); tube([(s * .09, -.13, .90), (s * .09, -.13, 1.16)], .016, c('brass'), 8)
        with at(T(0, -.10, 2.66), S(.30)): lathe([(.30, -.7), (.62, -.7), (.66, -.6), (.17, .25), (.17, .55), (.24, .6), (.2, .62)], c('brass'), 22)
    for s, L in ((-1, [(.3, 2.0), (.9, 2.6), (1.5, 2.4), (2.1, 2.9), (2.6, 2.5), (2.1, 2.0), (1.5, 2.4)]),): tube([(s * 4.585, a, b) for a, b in L], .008, c('brass'), 4); [ball((s * 4.58, a, b), .045, c('lampy'), 10) for a, b in L]
    with at(T(-4.05, .9, 0)): box((0, 0, .35), (.6, .9, .7), c('scip')); [box((-.0 + .305, 0, z), (.02, .7, .18), c('brass')) for z in (.2, .5)]; [book(-.1 + .0 * i, -.0, .7 + i * .07, .4, .06, 'book%d' % (i + 1)) for i in range(4)]
def prism_flat(P, h, col):
    n = len(P); st.B.add([(x, y, z) for z in (0, h) for x, y in P], [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)], c(col), None, False)

def d_oddities():
    r = random.Random(13)
    for s in (-1, 1):  # heavy curtains, drawn aside
        for i in range(7): x = s * (4.35 - i * .2); q = .13 + .02 * math.sin(i * 2); tube([(x, 3.72, 3.4), (x + s * .03 * i, 3.7, 2.2), (x + s * .1 * i, 3.72, 1.35), (x + s * .05 * i, 3.7, .05)], [q, q * .95, q * .7, q], c('curtain'), 9)
        tube([(s * 4.4, 3.52, 1.36), (s * 3.3, 3.5, 1.3)], .05, c('gold'), 8)
    tube([(-4.6, 3.72, 3.42), (4.6, 3.72, 3.42)], .05, c('brass'), 10)
    with at(T(-1.75, 3.62, 0)):  # a shelf of jars that look back
        for z in (.75, 1.5, 2.25): box((0, 0, z), (2.1, .5, .06), c('wood2'))
        for s in (-1, 1): box((s * 1.05, 0, 1.3), (.07, .5, 2.6), c('wood2'))
        for k, z in enumerate((.78, 1.53, 2.28)):
            for i in range(4):
                x = -.75 + i * .5 + r.uniform(-.05, .05); q = r.uniform(.13, .18); h = r.uniform(.28, .42); lathe2(x, -.02, z, [(q, 0), (q, h), (q * .7, h + .04), (q * .72, h + .08)], ('slime', 'teal', 'amber', 'w10')[(i + k) % 4], 18); lathe2(x, -.02, z + h + .05, [(q * .78, 0), (q * .78, .05), (.02, .06)], 'brass', 16)
                if (i * 5 + k) % 3 != 1: ball((x, -.02 - q * .82, z + h * .5), (.085, .05, .085), c('white'), 14); ball((x + .01, -.02 - q * .82 - .045, z + h * .5), (.04, .015, .04), c('w7'), 10); ball((x + .01, -.02 - q * .82 - .057, z + h * .5), (.02, .008, .02), c('black'), 8)
    with at(T(1.55, 3.86, .0)):  # a very small door. Something behind it has the light on
        box((0, 0, .42), (.62, .08, .84), c('wood2')); box((0, -.03, .40), (.48, .06, .74), c('w7')); ball((.17, -.08, .4), .03, c('brass'), 10); box((0, -.06, .035), (.48, .03, .035), c('lampy'))
    with at(T(2.35, 3.2, 3.55), R(180, 'Y'), R(12)): chair()  # the chair is on the ceiling and nobody asks
    with at(T(1.5, 3.84, 2.15)):  # a portrait of the wrong end
        quadring(0, 0, .95, 1.2, 0, .1, 'brass', .12); box((0, .02, 0), (.95, .04, 1.2), c('ink'))
        with at(R(180, 'Y')): ball((0, -.03, .14), (.2, .04, .25), c('skin'), 20); ball((0, -.03, -.42), (.38, .04, .24), c('w10'), 18); ball((0, -.03, .36), (.23, .05, .11), c('hair'), 14); [ball((s * .07, -.07, .18), (.025, .01, .03), c('black'), 8) for s in (-1, 1)]; tube([(-.07, -.075, .03), (.07, -.075, .03)], .011, c('w7'), 5)
    for x, y, z, w, a in ((3.65, 2.95, 0, .9, 12), (3.75, 2.95, .9, .6, -14), (-4.05, 1.3, 0, .75, 8), (4.1, 1.5, 0, .7, -10)):  # crates
        with at(T(x, y, z), R(a)):
            box((0, 0, w / 2), (w * .96, w * .96, w * .96), c('trunk')); [box((s * w * .46, t * w * .485, w / 2), (.1, .04, w), c('wood2')) for s in (-1, 1) for t in (-1, 1)]; [box((0, t * w * .485, q), (w, .045, .1), c('wood2')) for q in (.05, w - .05) for t in (-1, 1)]
    for x, y, z in ((-4.05, 1.3, .75), (-3.9, 1.12, .75), (4.05, 1.4, .7), (-3.55, 3.2, 0), (-3.35, 3.05, 0), (-3.72, 3.02, 0)): h = r.uniform(.16, .42); lathe2(x, y, z, [(.09, 0), (.1, .01), (.055, .03), (.05, h), (.02, h + .005)], 'candle', 14); ball((x, y, z + h + .06), (.02, .02, .05), c('flame'), 10)
    for s in (-1, 1):  # cobwebs
        o = Vector((s * 4.58, 3.2, 3.5)); D = [Vector((0, -math.cos(a), -math.sin(a))) for a in np.linspace(.05, 1.5, 6)]
        for d in D: tube([o, o + d * 1.1], .005, c('white'), 4)
        for q in (.3, .55, .8, 1.02):
            for i in range(5): tube([o + D[i] * q, o + (D[i] + D[i + 1]) * q * .47, o + D[i + 1] * q], .004, c('white'), 4)
    for i in range(9):  # footprints that begin in the middle of the room
        y = -.9 + i * .33; x = -2.1 + .13 * (-1) ** i; st.B.add([(x + .05 * math.cos(t), y + .12 * math.sin(t), .013) for t in np.linspace(0, 2 * pi, 12, False)], [tuple(range(12))], c('slime'), None, False)

ROOMS = [(globals()['s_' + n], globals()['d_' + n]) for n in NAMES]
LEAFY = ('bugs', 'animals', 'plants')  # these get leaf cards
