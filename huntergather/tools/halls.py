# The large halls that hold a whole collection: one behind the entrance of every wing, in front of the small room with the best piece (museum.py),
# the cases that stand in them, and the skeleton on the big stand in the entrance hall. Used by export.py.
# x to the east, y to the north, z up, like museum.py. game.h knows the size of a hall, where the cases stand (caseAt) and where a piece stands
# in a case (slotAt); change both together.
import math, random
import numpy as np
import styles as st, wii as W, items as I, museum as Mu
from styles import C, T, R, S, curve
from items import at, leafy
from mathutils import Vector
pi = math.pi; ball, box, tube, lathe, prism = st.ball, st.box, W.tube, W.lathe, st.prism; c, fine, brassed = Mu.c, Mu.fine, Mu.brassed
HX, HN, HS, HH, OPEN, LINTEL = 14.8, -3.75, -24.3, 5.2, 4.62, 4.05  # half its width, its north and south edge, its height; half the width and the height of the way into the small room
ROWS = (-8.2, -11.6, -15.0, -18.4); COLS = (-11., -4.9, 4.9, 11.); LONG, DEEP, LOW, HIGH, GAP = 5.4, 1.5, .80, 1.15, .74  # the cases, their two steps, from one piece to the next
#        wall, panel, floor, carpet, trim, columns
LOOK = dict(bugs=('bugw', 'bugp', 'floor', 'w0', 'wood2', 'bugp'), sea=('seaw', 'seap', 'tile', 'w1', 'white', 'white'), animals=('aniw', 'anip', 'floor', 'w2', 'wood2', 'anip'), plants=('plaw', 'white', 'tile', 'w3', 'white', 'white'),
    fossils=('foss', 'fosp', 'st1', 'w4', 'stone2', 'stone2'), rocks=('roc', 'rocp', 'rocp', 'w5', 'rocp', 'rocp'), artifacts=('artw', 'artp', 'tile', 'w6', 'artp', 'artp'), history=('hisw', 'hisp', 'floor', 'w7', 'wood2', 'hisp'),
    art=('whitew', None, 'pale', 'w8', 'marble', 'marble'), science=('sciw', 'scip', 'floor', 'w9', 'brass', 'scip'), oddities=('oddw', 'oddp', 'oddp', 'w10', 'oddp', 'oddp'))

def post_(x, y, col, turn):  # half a column against a wall, with a lamp on it
    with at(T(x, y, 0), R(turn)):
        box((0, -.10, .22), (.66, .40, .44), c('stone2')); box((0, -.08, HH / 2), (.44, .28, HH), c(col)); box((0, -.10, HH - .16), (.68, .44, .3), c(col)); box((0, -.24, 2.62), (.16, .06, .34), c('brass'))
        tube(curve([(0, -.25, 2.52), (0, -.42, 2.48), (0, -.46, 2.66)], 5), .022, c('brass'), 8); ball((0, -.46, 2.80), .14, c('lampy'), 20)
def wall_(L, wall, panel, trim):  # L long, its middle at x = 0, facing south
    box((0, .15, HH / 2), (L, .3, HH), c(wall)); box((0, .08, HH + .06), (L, .5, .12), c(trim)); box((0, -.04, .10), (L, .1, .2), c(trim))
    if panel: box((0, -.02, .62), (L, .06, 1.24), c(panel)); box((0, -.05, 1.28), (L, .13, .09), c(trim))
def flagcloth(x, y, turn, col, i):  # a long banner with the sign of the wing
    with at(T(x, y, 0), R(turn)):
        tube([(-.82, -.12, 4.55), (.82, -.12, 4.55)], .035, c('brass'), 10); [ball((s * .84, -.12, 4.55), .065, c('brass'), 12) for s in (-1, 1)]
        prism0(-.10, [(-.68, 4.52), (-.68, 2.05), (0, 1.72), (.68, 2.05), (.68, 4.52)], .03, 'brass'); prism0(-.125, [(-.61, 4.52), (-.61, 2.10), (0, 1.80), (.61, 2.10), (.61, 4.52)], .03, col)
        with at(T(0, -.17, 3.25)): brassed(*Mu.EMBLEM()[i], .84)
def prism0(y, P, t, col):
    with at(T(0, y, 0)): prism(P, t, c(col))
def bench_(x, y, turn, col):
    with at(T(x, y, 0), R(turn)):
        box((0, 0, .44), (2.0, .56, .14), c(col)); box((0, 0, .34), (1.9, .46, .08), c('wood2')); [box((sx * .82, sy * .16, .16), (.1, .1, .32), c('brass')) for sx in (-1, 1) for sy in (-1, 1)]
def hall_(i, name):
    wall, panel, floor, mat, trim, col = LOOK[name]; mid = (HN + HS) / 2; deep = HN - HS
    def f():
        box((0, mid, -.1), (2 * HX + .6, deep, .2), c(floor)); box((0, HS - .12, -.2), (2 * HX + .6, .24, .42), c('stone2'))
        box((0, mid, .008), (2.5, deep, .016), c('brass')); box((0, mid, .012), (2.26, deep, .024), c(mat))  # the carpet, straight through to the best piece
        for y in [(a + b) / 2 for a, b in zip(ROWS, ROWS[1:])]: [box((s * 7.6, y, .006), (12.2, .10, .012), c('brass')) for s in (-1, 1)]
        side = (HX - OPEN) / 2; m = (HX + OPEN) / 2
        for s in (-1, 1):
            with at(T(s * m, HN, 0)): wall_(2 * side, wall, panel, trim)
            box((s * (OPEN + .10), HN - .02, LINTEL / 2), (.26, .46, LINTEL), c(col)); box((s * (OPEN + .10), HN - .04, .2), (.36, .56, .4), c('stone2'))
            box((s * (OPEN + .46), HN / 2 + 1.95, LINTEL / 2 + .1), (.3, 7.65 - HN - 3.75, LINTEL + .2), c(wall))  # closes what the low walls of the small room leave open
            with at(T(s * HX, mid, 0), R(-90 * s)): wall_(deep, wall, panel, trim)
            for y in (-3.9 - .3, -9.9, -16.7, -23.9): post_(s * HX, y, col, -90 * s)
            for y in (-6.9, -13.3, -20.3): flagcloth(s * HX, y, -90 * s, mat, i)
            for x in (7.2, 12.2): flagcloth(s * x, HN, 0, mat, i)
            post_(s * 9.7, HN, col, 0); bench_(s * 13.6, -21.9, 90, mat)
            for x, y in ((14.0, -4.6), (14.0, -23.2)): Mu._urn(s * x, y, .36, .62, 'clay'); Mu.fronds(s * x, y, .56, 10, 1.0, .15, 'leaf2', 1.2, int(-y) + s)
        box((0, HN + .15, (LINTEL + HH) / 2), (2 * OPEN + .1, .3, HH - LINTEL), c(wall)); box((0, HN + .08, HH + .06), (2 * OPEN + .1, .5, .12), c(trim)); box((0, HN - .02, LINTEL + .10), (2 * OPEN + .46, .46, .22), c(col))
        with at(T(0, HN, 0)): Mu.disc(0, -.0, 4.70, .50, .07, 'brass', 36); Mu.disc(0, -.07, 4.70, .43, .02, mat, 36)
        with at(T(0, HN - .13, 4.70)): brassed(*Mu.EMBLEM()[i], .60)
    return f

# ------------------------------------------------------------------ the cases. South is the front; seven pieces on the low step, seven behind them on the high one
XS = [(k - 3) * GAP for k in range(7)]
def steps(body, top, trim='brass', back=None):
    F = DEEP / 2
    box((0, -F / 2, LOW / 2 - .03), (LONG, F, LOW - .06), c(body)); box((0, F / 2, HIGH / 2 - .03), (LONG, F, HIGH - .06), c(body)); box((0, 0, .06), (LONG + .1, DEEP + .1, .12), c(back or body))
    box((0, -F / 2 - .02, LOW - .03), (LONG + .08, F + .04, .06), c(trim)); box((0, F / 2, HIGH - .03), (LONG + .08, F + .04, .06), c(trim)); box((0, -F / 2, LOW + .004), (LONG - .06, F - .06, .012), c(top)); box((0, F / 2, HIGH + .004), (LONG - .06, F - .08, .012), c(top))
def labels(col='brass'):
    for x in XS: box((x, -DEEP / 2 - .055, LOW - .035), (.26, .02, .085), c(col)); box((x, -DEEP / 2 - .066, LOW - .035), (.21, .012, .05), c('paper')); box((x, -.03, HIGH - .035), (.26, .02, .085), c(col)); box((x, -.041, HIGH - .035), (.21, .012, .05), c('paper'))
def drawers(cols, n=7, rows=2, pull='brass', z0=.16, z1=.70):
    w = LONG / n; h = (z1 - z0) / rows; r = random.Random(n * 10 + rows)
    for k in range(n):
        for j in range(rows):
            x = -LONG / 2 + (k + .5) * w; z = z0 + (j + .5) * h; box((x, -DEEP / 2 - .012, z), (w - .07, .05, h - .05), c(cols[(k * 3 + j) % len(cols)] if len(cols) < 3 else r.choice(cols))); box((x, -DEEP / 2 - .045, z), (.14, .03, .03), c(pull))
def c_bugs(): steps('bugp', 'w0'); drawers(['wood', 'wood2'], 7, 3); labels()
def c_sea():
    steps('seap', 'sandy', 'steel'); labels('steel'); box((0, -DEEP / 2 - .01, .42), (LONG - .2, .04, .50), c('deep2')); box((0, -DEEP / 2 - .02, .24), (LONG - .2, .04, .14), c('sandy')); r = random.Random(3)
    for k in range(5): box((-LONG / 2 + .1 + k * (LONG - .2) / 4, -DEEP / 2 - .03, .42), (.06, .07, .56), c('steel'))
    Y = -DEEP / 2 - .036
    for k in range(24):  # weed in tufts, some coral with round tips and pebbles
        x = -2.50 + k * .218 + r.uniform(-.04, .04); h = r.uniform(.14, .33)
        if k % 4 == 3: [tube(curve([(x, Y, .28), (x + s * .03, Y, .28 + h * .3), (x + s * .07, Y - .004, .28 + h * f)], 4), .017, c('coral' if k % 8 == 3 else 'coral2'), 8) or ball((x + s * .07, Y - .004, .28 + h * f), .024, c('coral' if k % 8 == 3 else 'coral2'), 10) for s, f in ((-1, .55), (1, .7), (.1, .9))]
        else: [tube(curve([(x + j * .035, Y, .28)] + [(x + j * .045 + .022 * math.sin(i * 1.9 + k + j), Y - .003, .28 + h * g * i / 4) for i in range(1, 5)], 4), [(.015 * (1 - (i / 16) ** 3) + .002, .006) for i in range(17)], c('kelp' if (k + j) % 3 else 'moss'), 6) for j, g in ((-1, .7), (0, 1.), (1, .55))]
        ball((x + .1, Y - .004, .295), (r.uniform(.02, .04), .012, .02), c('stone2' if k % 2 else 'st3'), 10)
def c_animals():
    steps('anip', 'moss', 'wood2'); drawers(['wood'], 4, 1, 'brass', .16, .70); labels(); r = random.Random(6)
    for k in range(26):
        x = r.uniform(-2.6, 2.6); y, z = ((.70, HIGH) if k % 2 else (-.04, LOW))
        for j in range(3): a = r.uniform(0, 6.3); tube([(x, y - .02, z), (x + .03 * math.cos(a), y - .03, z + .07), (x + .07 * math.cos(a), y - .03, z + .13)], [.012, .009, .002], c('stem2' if k % 3 else 'stem'), 5)
def c_plants():
    steps('white', 'soil', 'white', 'w3'); labels(); r = random.Random(8)
    for k in range(4): x = -LONG / 2 + (k + .5) * LONG / 4; box((x, -DEEP / 2 - .012, .42), (LONG / 4 - .16, .04, .46), c('plaw')); box((x, -DEEP / 2 - .03, .42), (.04, .03, .46), c('white'))
    for s in (-1, 1): Mu.fronds(s * 2.58, .60, HIGH, 6, .30, .06, 'leaf2', 1.0, 5 + s)
def c_fossils():
    steps('st1', 'sandy', 'stone2', 'st4'); labels(); F = DEEP / 2
    for z, h, k in ((.21, .10, 'st3'), (.39, .13, 'st5'), (.60, .09, 'st4')): box((0, -F - .006, z), (LONG + .02, .03, h), c(k)); [box((s * LONG / 2, 0, z), (.03, DEEP, h), c(k)) for s in (-1, 1)]
    for k, x in enumerate((-2.1, -.7, .75, 2.2)):
        with at(T(x, -F - .03, .40)): brassed(I.ammonite, R(k * 40, 'Y'), .26, 'bone2', .4)
def c_rocks():
    steps('rocp', 'w5', 'brass', 'roc'); labels(); r = random.Random(5)
    for k in range(19): x = -2.6 + k * .29; Mu.rock(x, -DEEP / 2 + .02, r.uniform(.14, .56), r.uniform(.13, .20), 'roc' if k % 3 else 'rocp', k, 1.)
def c_artifacts():
    steps('tile', 'artp', 'artp', 'stone2'); labels(); F = DEEP / 2; n = 22; w = LONG / n
    for k in range(n): x = -LONG / 2 + (k + .5) * w; prism0(-F - .012, [(x - w * .42, .26), (x + w * .42, .26), (x, .54)], .03, ('w6', 'teal', 'honey', 'artp')[k % 4])
    for z in (.21, .59): box((0, -F - .012, z), (LONG, .04, .05), c('artp'))
def c_history(): steps('hisp', 'w7'); drawers(['wood2', 'hisp'], 5, 2); labels(); [box((s * (LONG / 2 + .02), 0, .5), (.05, DEEP + .04, 1.), c('brass')) for s in ()]
def c_art():  # a white block for every piece
    F = DEEP / 2; box((0, 0, .04), (LONG + .06, DEEP + .06, .08), c('marble'))
    for x in XS: box((x, -F / 2, LOW / 2), (.66, F - .08, LOW), c('white')); box((x, F / 2, HIGH / 2), (.66, F - .08, HIGH), c('white')); box((x, -F + .034, LOW - .12), (.26, .02, .08), c('brass')); box((x, .034, HIGH - .12), (.26, .02, .08), c('brass'))
def c_science():
    F = DEEP / 2; steps_ = [(-F / 2, LOW), (F / 2, HIGH)]
    for y, z in steps_:
        box((0, y, z - .04), (LONG + .04, F - .01, .08), c('steel2')); box((0, y, z + .004), (LONG - .08, F - .10, .012), c('w9')); box((0, y, .30), (LONG - .1, F - .06, .04), c('scip'))
        for x in (-LONG / 2 + .1, 0, LONG / 2 - .1): [tube([(x, y + s * (F / 2 - .08), 0), (x, y + s * (F / 2 - .08), z - .06)], .035, c('brass'), 10) for s in (-1, 1)]
    r = random.Random(9)
    for k in range(12):
        x = -2.4 + k * .43; q = r.randrange(3)
        if q == 0: Mu.book(x, -F / 2, .32, .10, .26, 'book%d' % (k % 5 + 1)); Mu.book(x + .11, -F / 2, .32, .09, .22, 'book%d' % ((k + 2) % 5 + 1))
        elif q == 1: Mu.lathe2(x, -F / 2, .32, [(.10, 0), (.11, .02), (.11, .17), (.05, .24), (.05, .30)], 'glass')
        else: box((x, -F / 2, .41), (.26, .30, .18), c('scip')); box((x, -F / 2 - .155, .41), (.12, .012, .05), c('brass'))
    labels()
def c_oddities():
    steps('oddp', 'w10', 'wood2'); labels(); r = random.Random(12); x = -LONG / 2 + .03
    while x < LONG / 2 - .2:  # no two drawers are alike
        w = min(r.uniform(.3, .85), LONG / 2 - .03 - x); n = r.choice((1, 2, 3))
        for j in range(n): h = .54 / n; box((x + w / 2, -DEEP / 2 - .012 - .03 * (r.random() < .2), .16 + (j + .5) * h), (w - .04, .05, h - .04), c(r.choice(('wood', 'w10', 'teal', 'w7', 'honey3', 'w1', 'wood2')))); ball((x + w / 2, -DEEP / 2 - .06, .16 + (j + .5) * h), .028, c('brass'), 10)
        x += w
def layout(q, X, name):
    q('h_' + name, X, 0); [q('c_' + name, X + x, y) for y in ROWS for x in COLS]

# ------------------------------------------------------------------ the something very big: a dinosaur that is dug up piece by piece. It looks to the left, its feet are on the stand
SPINE = [Vector(p) for p in curve([(3.55, .30, 1.62), (2.75, .16, 1.98), (1.75, .02, 2.32), (.85, 0, 2.52), (.35, 0, 2.58), (-.25, 0, 2.66), (-.85, 0, 2.74), (-1.35, 0, 2.92), (-1.70, 0, 3.26), (-1.98, 0, 3.52)], 8)]
def along(t): f = t * (len(SPINE) - 1); k = min(int(f), len(SPINE) - 2); return SPINE[k].lerp(SPINE[k + 1], f - k), (SPINE[k + 1] - SPINE[k]).normalized()
def vert_(t, r, up, side=1.):
    p, d = along(t); u = Vector((-d.z, 0, d.x)); u = u if u.z > 0 else -u; ball(p, (r, r * .95, r * .92), c('bone'), 14)
    tube([p + u * r * .5, p + u * (r + up * .6) + d * -.02, p + u * (r + up) + d * -.05], [r * .42, r * .30, r * .22], c('bone'), 8)
    if side: [tube([p, p + Vector((0, s * (r + .11 * side), .03))], [r * .4, r * .16], c('bone'), 7) for s in (-1, 1)]
def bone_(P, r0, r1, k0=1.5, k1=1.4, col='bone'):  # a long bone with thick ends
    Q = curve(P, 5); n = len(Q); tube(Q, [r0 + (r1 - r0) * i / (n - 1) - .18 * min(r0, r1) * math.sin(pi * i / (n - 1)) for i in range(n)], c(col), 12); ball(Q[0], r0 * k0, c(col), 16); ball(Q[-1], r1 * k1, c(col), 16)
def g_frame():  # what carries it
    for x, t in ((.62, .39), (-.62, .66)):
        p, _ = along(t); lathe_(x, 0, .40, [(.20, 0), (.20, .03), (.06, .07)], 'iron2'); tube([(x, 0, .42), (x, 0, p.z - .16)], .035, c('iron2'), 10); tube([(p.x, -.14, p.z - .04), (x, 0, p.z - .16), (p.x, .14, p.z - .04)], .024, c('iron2'), 8)
    # a rod goes through the whole spine, so whatever is found first has something to hang on: the vertebrae, the ribs, the skull
    tube([tuple(along(.03 + .97 * k / 40)[0]) for k in range(41)], [.010 + .020 * min(1, k / 14) for k in range(41)], c('iron2'), 8); e, _ = along(1.); tube([tuple(e), (-2.02, 0, 3.60)], .03, c('iron2'), 8); tube([(-1.99, -.19, 3.43), (-1.99, 0, 3.50), (-1.99, .19, 3.43)], .02, c('iron2'), 8)
    for x, y, z in ((.38, .30, 2.42), (-.88, .42, 2.52)): q = min(SPINE, key=lambda v: abs(v.x - x)); tube([(x, -y, z), (q.x, 0, q.z), (x, y, z)], .022, c('iron2'), 8)  # to the hips and the shoulders
    box((-.02, -1.47, .27), (.62, .04, .14), c('brass'))
def lathe_(x, y, z, prof, col, n=20):
    with at(T(x, y, z)): lathe(prof, c(col), n)
def skull(f):
    def g():
        with fine(), at(T(-2.02, 0, 3.58), R(-9, 'Y')): f()
    return g
def g_skull():
    ball((-.02, 0, .02), (.25, .23, .25), c('bone'), 28)  # the back of the head
    for s in (-1, 1):
        tube(curve([(.04, s * .17, .18), (-.26, s * .21, .27), (-.58, s * .16, .20), (-1.02, s * .09, .10), (-1.18, s * .03, .02)], 6), [.075, .08, .085, .085, .085, .08, .08, .075, .075, .07, .07, .07, .07, .065, .065, .065, .06, .06, .06, .06, .055, .055, .055, .05, .05], c('bone'), 12)
        tube(curve([(.05, s * .19, -.06), (-.30, s * .21, -.12), (-.70, s * .15, -.14), (-1.08, s * .08, -.10), (-1.19, s * .02, -.04)], 6), .058, c('bone'), 12)
        tube([(-.20, s * .215, .22), (-.24, s * .215, -.10)], [.05, .045], c('bone'), 10); tube([(-.62, s * .155, .18), (-.66, s * .155, -.12)], [.055, .05], c('bone'), 10)
        ball((-.42, s * .10, .05), (.15, .05, .12), c('black'), 18); ball((-.86, s * .05, .02), (.11, .05, .08), c('black'), 16); ball((-1.08, s * .075, .06), (.035, .02, .025), c('black'), 10)
        for i in range(10): x = -.42 - i * .075; y = s * (.19 - .105 * (i / 9) ** 1.3); l = .13 + .05 * math.sin(i * 1.9) - .03 * (i > 7); tube([(x, y, -.13), (x - .01, y, -.13 - l * .6), (x + .02, y * .97, -.13 - l)], [.030, .022, .003], c('white'), 8)
    ball((-.80, 0, .08), (.36, .07, .09), c('bone'), 18); ball((-.30, 0, .19), (.28, .16, .08), c('bone'), 18)
def g_jaw():
    for s in (-1, 1):
        tube(curve([(.06, s * .19, -.16), (-.26, s * .19, -.40), (-.70, s * .13, -.50), (-1.04, s * .06, -.50), (-1.12, s * .01, -.47)], 6), [.05, .06, .07, .075, .08, .08, .08, .078, .076, .074, .072, .07, .068, .066, .064, .062, .06, .058, .056, .054, .052, .05, .05, .05, .05], c('bone'), 12); ball((.06, s * .19, -.15), .065, c('bone'), 14)
        for i in range(8): x = -.44 - i * .082; y = s * (.17 - .10 * (i / 7) ** 1.3); z = -.40 - .035 * min(1, i / 4); l = .11 + .03 * math.sin(i * 2.3 + 1); tube([(x, y, z), (x, y, z + l * .6), (x + .02, y * .97, z + l)], [.026, .018, .003], c('white'), 8)
def g_neck():
    for i in range(6): vert_(.775 + i * .038, .125 - .006 * i, .13 - .01 * i, .5)
def g_back():
    for i in range(9): vert_(.47 + i * .034, .125, .24 - .012 * abs(i - 4), .6)
def ribs(s):
    def f():
        for i in range(8):
            p, d = along(.50 + i * .033); k = (1.0, 1.0, .98, .95, .88, .80, .68, .54)[7 - i]; k = .55 + .45 * k if i > 4 else k; w = .46 * k; h = .92 * k
            tube(curve([tuple(p + Vector((0, s * .06, 0))), (p.x + .04, s * w * .82, p.z - h * .16), (p.x + .02, s * w, p.z - h * .52), (p.x - .06, s * w * .74, p.z - h * .88), (p.x - .12, s * w * .22, p.z - h * 1.02)], 5), [.042 - .0009 * j for j in range(21)], c('bone'), 9)
        P = curve([(along(.50)[0].x - .10, s * .10, 1.80), (-.30, s * .10, 1.66), (-.86, s * .09, 1.92)], 6); tube(P, .035, c('bone2'), 8)
    return f
def g_pelvis():
    for t in (.385, .415, .445): vert_(t, .13, .16, .2)
    for s in (-1, 1):
        H_ = [(-.46, .05, .02), (-.38, .13, .05), (-.24, .19, .07), (-.06, .22, .07), (.12, .22, .05), (.28, .18, .03), (.42, .12, .0), (.50, .04, -.02)]
        with at(T(.40, s * .20, 2.62), R(-s * 12, 'X')): tube([(x, 0, z) for x, h, z in H_], [(h, .038 + .02 * h) for x, h, z in H_], c('bone'), 18, up=(0, s, 0)); tube(curve([(x, 0, z + h * .93) for x, h, z in H_], 2), .034, c('bone'), 9)
        ball((.38, s * .24, 2.42), (.11, .07, .11), c('bone2'), 16); tube(curve([(.36, s * .20, 2.42), (.10, s * .10, 2.05), (-.12, s * .03, 1.80)], 5), [.07, .06, .05, .045, .045, .045, .045, .05, .055, .06, .075], c('bone'), 10); tube(curve([(.42, s * .20, 2.42), (.74, s * .10, 2.12), (.98, s * .03, 1.98)], 5), [.06, .05, .045, .04, .04, .035, .035, .035, .03, .03, .03], c('bone'), 10)
def leg(s, fw):
    def f():
        hip = (.38, s * .30, 2.42); knee = (-.18 + fw, s * .42, 1.72); ank = (.44 + fw, s * .46, 1.02); ball_ = (.08 + fw, s * .50, .54)
        bone_([hip, (.16 + fw * .5, s * .40, 2.08), knee], .095, .10); bone_([knee, (.16 + fw, s * .45, 1.40), ank], .078, .062); tube([(knee[0] + .05, s * .52, knee[2] - .06), (ank[0] - .02, s * .53, ank[2] + .05)], [.035, .022], c('bone'), 8)
        for d in (-.055, 0, .055): bone_([(ank[0], ank[1] + d, ank[2]), ((ank[0] + ball_[0]) / 2, ank[1] + d * 1.3 + s * .02, .77), (ball_[0], ball_[1] + d * 1.8, ball_[2])], .036, .038, 1.3, 1.3)
        for a in (-26, 0, 26):  # three toes with claws
            v = Vector((-math.cos(math.radians(a)), math.sin(math.radians(a)), 0)); p = Vector((ball_[0], ball_[1] + math.sin(math.radians(a)) * .16, .52)); q = p + v * .20 + Vector((0, 0, -.045)); r_ = p + v * .36 + Vector((0, 0, -.065)); bone_([p, (p + q) / 2, q], .040, .034, 1.25, 1.25); bone_([q, (q + r_) / 2, r_], .033, .028, 1.2, 1.2); tube(curve([tuple(r_), tuple(r_ + v * .10 + Vector((0, 0, .02))), tuple(r_ + v * .20 + Vector((0, 0, -.025)))], 4), [.034, .032, .030, .026, .022, .017, .012, .007, .002], c('bone2'), 8)
        tube([(ball_[0] + .02, ball_[1] - s * .07, .60), (ball_[0] + .13, ball_[1] - s * .10, .48)], [.026, .008], c('bone2'), 7)
    return f
def g_arms():
    for s in (-1, 1):
        prism_side(s); a = (-1.12, s * .40, 2.24); b = (-.98, s * .47, 1.94); h = (-1.24, s * .44, 1.78); bone_([a, (-1.03, s * .45, 2.10), b], .045, .038); bone_([b, (-1.10, s * .47, 1.84), h], .033, .028); bone_([(b[0], b[1] - s * .05, b[2]), (-1.10, s * .41, 1.87), h], .020, .020, 1.2, 1.2)
        for d in (-.035, .035): bone_([h, (h[0] - .08, h[1] + d, h[2] - .05), (h[0] - .15, h[1] + d * 1.6, h[2] - .10)], .022, .020, 1.3, 1.3); tube(curve([(h[0] - .15, h[1] + d * 1.6, h[2] - .10), (h[0] - .21, h[1] + d * 1.8, h[2] - .11), (h[0] - .25, h[1] + d * 1.8, h[2] - .17)], 4), [.022, .021, .020, .017, .014, .011, .008, .005, .002], c('bone2'), 8)
def prism_side(s): tube(curve([(-.62, s * .34, 2.74), (-.88, s * .42, 2.52), (-1.12, s * .40, 2.26), (-1.20, s * .16, 2.08)], 6), [(.10, .028)] * 7 + [(.075, .032)] * 6 + [(.085, .04)] * 6, c('bone'), 10, up=(0, s, 0))
def g_tail1():
    for i in range(9): vert_(.355 - i * .021, .115 - .006 * i, .17 - .010 * i, .7)
def g_tail2():
    for i in range(12): vert_(.165 - i * .015, .062 - .0036 * i, .07 - .005 * i, .3 if i < 6 else 0)
SKELETON = dict(g_frame=g_frame, g_0=skull(g_skull), g_1=skull(g_jaw), g_2=g_neck, g_3=g_back, g_4=ribs(-1), g_5=ribs(1), g_6=g_pelvis, g_7=leg(-1, .0), g_8=leg(1, .42), g_9=g_arms, g_10=g_tail1, g_11=g_tail2)
def models():
    o = {'h_' + n: (hall_(i, n), 0) for i, n in enumerate(Mu.NAMES)}; o.update({'c_' + n: (globals()['c_' + n], .35) for n in Mu.NAMES}); o.update({k: (f, .4) for k, f in SKELETON.items()}); return o
