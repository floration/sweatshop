# What grows in the plants wing of the museum: the more pieces stand in there, the more of it (src\decor.inc says what comes at which stage and where).
# x to the east, y to the north, z up. Things for a wall have its surface at y = 0 and look to -y; the ones that hang from its upper edge have
# that edge at z = 0. Leaves are real leaves with a fold, no cards, except for the round shrubs. Used by export.py.
import math, random
import numpy as np
import styles as st, wii as W, items as I, museum as Mu
from styles import C, hexc, T, R, S, curve
from items import at, kind
from mathutils import Vector
pi = math.pi; ball, box, tube, lathe = st.ball, st.box, W.tube, W.lathe; UP = Vector((0, 0, 1)); FRONT = Vector((0, -1, 0))
C.update({k: hexc(v) for k, v in dict(ivy1='2f8a4a', ivy2='56a83c', ivy3='246b42', ivy4='93cc4c', ivys='7a6a34', flpink='f48ab4', flmag='e24aa0', fllil='9a8cf0', flviol='7c5ed8', flpale='dcc4f8', flyel='f6cc62', flwht='fbf8f2', flred='e8503c', potw='f0e4e0', potb='5a86d8', soil2='5a3a2a').items()})
kind('ivy1 ivy2 ivy3 ivy4', 'leaf', .9, 'box', .16); kind('ivys', 'bark', .5, 'uv', 0); kind('flpink flmag fllil flviol flpale flyel flwht flred', 'wing', .5, 'uv', .1); kind('potw potb', 'clay', .7, 'box', .35); kind('soil2', 'rock', .6, 'box', 0)
PICK = dict(ivy1='1cad6c', ivy2='5ac949', ivy3='188163', ivy4='9fe551', ivys='brown1', flpink='ff87ba', flmag='f450b3', fllil='9593ff', flviol='9d80ff', flpale='e2c5ff', flyel='ffcf70', flwht='ffffff', flred='ff725e', potw='ffe3e2', potb='4884fc', soil2='7e3749')
IVY = ('ivy1', 'ivy1', 'ivy2', 'ivy3', 'ivy2', 'ivy4')

HEART = [(0, 0, 0), (0, .5, .08), (0, 1.05, -.10), (-.24, -.14, -.02), (-.52, .14, -.06), (-.38, .58, -.05), (.24, -.14, -.02), (.52, .14, -.06), (.38, .58, -.05)]
HF = [(0, 1, 4, 3), (1, 2, 5, 4), (0, 6, 7, 1), (1, 7, 8, 2)]
def leaf(p, t, o, s, k, thin=1.):  # its stalk is at p, the tip points to t, its face to o
    t = Vector(t).normalized(); o = Vector(o); o = (o - t * o.dot(t)).normalized(); b = t.cross(o); p = Vector(p); st.B.add([tuple(p + b * (x * s * thin) + t * (y * s) + o * (z * s)) for x, y, z in HEART], HF, C[k])
def flower(p, o, r, k, mid='flyel'):  # five round petals
    o = Vector(o).normalized(); a = o.orthogonal().normalized(); b = o.cross(a); p = Vector(p); V = [tuple(p)]
    for i in range(20): q = 2 * pi * i / 20; w = (.42, .86, 1., .86)[i % 4]; V.append(tuple(p + (a * math.cos(q) + b * math.sin(q)) * (r * w) + o * (r * (.10 + .22 * w))))
    st.B.add(V, [(0, 1 + i, 1 + (i + 1) % 20) for i in range(20)], C[k])
    if mid: ball(tuple(p + o * r * .16), r * .24, C[mid], 8)
def strand(P, r, gap, size, g, out=FRONT, keys=IVY, skip=None, r1=.4, down=.55):
    """a vine along the points P with leaves on both sides. out: which way the leaves look, a direction or a function of the place"""
    Q = [Vector(q) for q in curve(P, 6)]; m = len(Q); tube([tuple(q) for q in Q], [r * (1 - (1 - r1) * i / (m - 1)) for i in range(m)], C['ivys'], 5); s = 1; left = gap * .4
    for i in range(m - 1):
        d = Q[i + 1] - Q[i]; l = d.length
        if l < 1e-6: continue
        d /= l
        while left < l:
            p = Q[i] + d * left; left += gap * g.uniform(.75, 1.25); s = -s
            if skip and skip(p): continue
            o = Vector(out(p) if callable(out) else out).normalized(); side = d.cross(o).normalized() * s; t = d * g.uniform(.1, .5) + side * g.uniform(.6, 1.) - UP * g.uniform(.2, 1.) * down
            leaf(p + o * (r + .012), t, o + side * g.uniform(-.1, .45) + UP * g.uniform(-.1, .45), size * g.uniform(.72, 1.25), g.choice(keys))
        left -= l
    return Q
def lathe_at(x, y, z, prof, k, n=28):
    with at(T(x, y, z)): lathe(prof, C[k], n)

# ------------------------------------------------------------------ on the walls
def hang(sd, wide, short, long_):  # lies on top of the wall and falls down in front of it. The upper edge of the wall is .12 thick and sticks out by .17
    def f():
        g = random.Random(sd); n = max(3, int(wide / .24)); strand([(-wide / 2 + wide * i / 5, -.10 + .05 * math.sin(i * 2.1 + sd), .15) for i in range(6)], .026, .085, .20, g, FRONT * .7 + UP, r1=1.)
        for i in range(n):
            x = -wide / 2 + wide * (i + .5) / n + g.uniform(-.05, .05); u = abs(2 * (i + .5) / n - 1); l = short + (long_ - short) * (u ** 1.5 if sd % 2 else 1 - u ** 1.5) * g.uniform(.75, 1.1) + g.uniform(0, .25); w = g.uniform(-.08, .08)
            strand([(x, -.08, .15), (x, -.215, .10), (x + w * .3, -.20, -.10), (x + w, -.07, -.34 - .10 * l), (x - w * .5, -.055, -.30 - l * .55), (x + w * .6, -.055, -.30 - l)], .013, .115, .185, g)
    return f
def climb(sd, high, wide):  # comes up from the floor and spreads. Around the panels of the wall (up to 1.33) it keeps a little more distance
    def f():
        g = random.Random(sd); y = lambda z: -.045 - .10 * (1 if z < 1.30 else max(0, 1 - (z - 1.30) / .22))
        def way(x0, z0, x1, z1, n=7): return [(x0 + (x1 - x0) * (i / n) ** 1.3 + (.07 * math.sin(i * 1.7 + sd + x1 * 5) if 0 < i else 0), y(z0 + (z1 - z0) * i / n), z0 + (z1 - z0) * i / n) for i in range(n + 1)]
        for k, (u, h) in enumerate(((-.85, .62), (-.45, .86), (0, 1.), (.40, .80), (.9, .55))):
            Q = strand(way(u * .16, 0, u * wide / 2, high * h * g.uniform(.94, 1.04)), .024, .10, .20, g)
            for j in (len(Q) // 3, len(Q) // 2, len(Q) * 3 // 4): q = Q[j]; s = 1 if (j + k) % 2 else -1; e = g.uniform(.25, .45) * wide / 1.6; strand([(q.x, q.y, q.z), (q.x + s * e * .5, y(q.z + .12), q.z + .14), (q.x + s * e, y(q.z + .12), q.z + .12)], .013, .10, .17, g)
    return f
DW, DZ = 1.92, 3.10  # the ivy runs on the frame of the doorway
def doorpath(s): return [(s * (DW + .03), -.05, 0), (s * (DW - .02), -.04, .8), (s * (DW + .05), -.04, 1.7), (s * DW, -.04, 2.5), (s * (DW - .04), -.06, 3.02), (s * 1.35, -.07, DZ + .04), (s * .70, -.07, DZ - .03), (0, -.07, DZ + .05)]
def door():
    g = random.Random(4)
    for s in (-1, 1):
        strand([(s * 1.775, .06 + .03 * math.sin(i * 1.9), 3.0 * i / 8) for i in range(9)], .014, .085, .18, g, Vector((-s, -.35, 0)), r1=.8)  # the inside of the frame
        strand(doorpath(s), .020, .075, .20, g, r1=.8); strand([(x + s * .07 * math.sin(i * 2.), y - .01, z + .03 * math.cos(i * 1.7)) for i, (x, y, z) in enumerate(doorpath(s))], .02, .10, .17, g)
        for x, l in ((1.62, .62), (1.40, .40), (1.10, .27), (.72, .20), (.30, .16)): strand([(s * x, -.13, DZ - .02), (s * x + .02, -.17, DZ - .02 - l * .5), (s * x - .02, -.15, DZ - .02 - l)], .011, .09, .15, g)
        for z, l in ((1.2, .28), (2.2, .34), (2.75, .42)): strand([(s * DW, -.09, z), (s * (DW + l * .6), -.05, z + .16), (s * (DW + l), -.03, z + .12)], .013, .09, .17, g)
def doorfl():
    g = random.Random(9)
    for s in (-1, 1):
        Q = curve(doorpath(s), 6)
        for i in range(4, len(Q), 2): q = Q[i]; flower((q[0] + g.uniform(-.09, .09), q[1] - g.uniform(.10, .15), q[2] + g.uniform(-.08, .08)), (g.uniform(-.4, .4), -1, g.uniform(-.1, .5)), g.uniform(.085, .13), g.choice(('flpink', 'flwht', 'flmag', 'flpink')))
def around(z, a): foot = z < .46; q = min((.350 if foot else .250) / max(abs(math.cos(a)), abs(math.sin(a))), .485 if foot else .345); return (q * math.cos(a), q * math.sin(a), z)  # the column is square and its foot is wider
def colpath(): return [around(.10 + 4.55 * i / 40, pi / 2 + (.10 + 4.55 * i / 40 - 2.65) * 2 * pi / 1.62) for i in range(41)]
def lampside(p): return 2.25 < p.z < 3.05 and p.y < -.12
def pillar():  # around one of the columns, away from its lamp, which looks to -y at 2.6
    g = random.Random(6); out = lambda p: Vector((p.x, p.y, 0)); strand(colpath(), .026, .085, .19, g, out, skip=lampside)
    for a, b in ((.02, 2.05), (3.12, 4.60)): strand([around(z, -pi / 2 + (z - 2.65) * 2 * pi / 1.62) for z in np.linspace(a, b, 20)], .020, .085, .18, g, out, skip=lampside)  # and a second one, not where the lamp is
    strand([around(z, a) for z, a in ((.0, 2.2), (.5, 2.5), (1.0, 2.3), (1.5, 2.8), (2.1, 3.1))], .018, .10, .17, g, out, skip=lampside); strand([around(z, a) for z, a in ((.0, .6), (.6, .3), (1.2, .7), (1.9, .4), (2.7, .8), (3.5, .5))], .018, .10, .17, g, out, skip=lampside)
def pillarfl():
    g = random.Random(12)
    for i, p in enumerate(curve(colpath(), 1)):
        p = Vector(p)
        if i % 2 or lampside(p) or p.z < .6: continue
        o = Vector((p.x, p.y, 0)).normalized(); flower(p + o * .13 + UP * g.uniform(-.08, .08), o + UP * .25, g.uniform(.085, .12), g.choice(('fllil', 'flwht', 'fllil', 'flpale')))
def wisteria(sd, wide, n, long_):  # the same vine in bloom
    def f():
        g = random.Random(sd); strand([(-wide / 2 + wide * i / 4, -.17 + .03 * math.sin(i * 2.), .13) for i in range(5)], .022, .12, .19, g, FRONT + UP, r1=1.)
        for i in range(n):
            x = -wide / 2 + wide * (i + .5) / n + g.uniform(-.05, .05); a = g.uniform(.12, .55); l = long_ * g.uniform(.75, 1.15); y = -.23; m = int(l * 46); tube([(x, -.17, .13), (x, y, .02), (x, y, -a), (x, y, -a - l)], [.012, .011, .009, .004], C['ivys'], 5)
            for j in range(m): u = j / (m - 1); q = j * 2.4 + i; r = .14 * (1 - u) ** .7 + .012; o = Vector((math.cos(q), math.sin(q), .25)); flower((x + math.cos(q) * r, y + math.sin(q) * r * .8, -a - l * u), o, .088 * (1 - .45 * u), 'flpale' if u < .22 else 'fllil' if (j % 3 and u < .75) else 'flviol', None)
            for s in (-1, 1): leaf((x, y, -a + .06), (s, -.2, -.5), (s * .2, -1, .5), .17, g.choice(IVY))
    return f
def trailing(g, x0, x1, y0, z0, n, lo, hi, size=.13):
    for i in range(n): x = x0 + (x1 - x0) * (i + .5) / n; l = g.uniform(lo, hi); w = g.uniform(-.05, .05); strand([(x, y0 + .08, z0 + .02), (x, y0 - .03, z0), (x + w, y0 - .05, z0 - l * .5), (x - w, y0 - .04, z0 - l)], .010, .085, size, g)
def blooms(g, x0, x1, y0, y1, z, n, cols, lo=.14, hi=.30, r=(.075, .11)):
    for i in range(n):
        x = g.uniform(x0, x1); y = g.uniform(y0, y1); h = g.uniform(lo, hi); e = (x + g.uniform(-.05, .05), y - .03, z + h); tube([(x, y, z - .02), (x, y, z + h * .5), e], .009, C['stem'], 5); flower(e, (g.uniform(-.4, .4), -.75, .8), g.uniform(*r), g.choice(cols))
        for s in (-1, 1): leaf((x, y, z + h * .15), (s, g.uniform(-.6, .3), .7), (0, -.4, 1), .13, g.choice(IVY), .7)
def planter(sd, cols):  # a box on the wall, its bottom at z = 0
    def f():
        g = random.Random(sd); box((0, -.20, .14), (1.70, .34, .28), C['wood2']); box((0, -.20, .275), (1.78, .40, .05), C['wood']); box((0, -.20, .295), (1.62, .28, .03), C['soil2'])
        for s in (-1, 1): box((s * .60, -.17, -.04), (.06, .32, .06), C['brass']); box((s * .60, -.03, -.14), (.06, .05, .26), C['brass'])
        blooms(g, -.76, .76, -.31, -.12, .30, 17, cols); trailing(g, -.80, .80, -.38, .30, 9, .22, .62)
        for i in range(12): x = -.75 + i * .136; leaf((x, -.16, .30), (g.uniform(-.7, .7), g.uniform(-.6, .1), 1), (0, -1, .4), g.uniform(.17, .25), g.choice(IVY), .7)
    return f
def basket(sd, cols):  # hangs from an arm on the wall; z = 0 is where the arm is
    def f():
        g = random.Random(sd); X, Y, Z = 0, -.50, -.78; box((0, -.02, -.06), (.10, .04, .34), C['brass']); tube([(0, -.02, .02), (0, Y - .05, .02)], .018, C['brass'], 8); tube(curve([(0, -.03, -.18), (0, -.20, -.13), (0, -.36, .01)], 5), .013, C['brass'], 6); ball((0, Y - .06, .02), .032, C['brass'], 10)
        for k in range(3): a = k * 2.094 + .5; tube([(X, Y, .02), (X + .245 * math.cos(a), Y + .245 * math.sin(a), Z + .22)], .007, C['brass'], 5)
        lathe_at(X, Y, Z, [(.02, 0), (.15, .03), (.235, .12), (.265, .22), (.275, .24), (.245, .24), (.23, .20), (.01, .20)], 'wood', 24); ball((X, Y, Z + .25), (.25, .25, .14), C['leaf2'], 18, .10, 4, sd)
        for i in range(11): a = i * 2 * pi / 11 + .2; c, s = math.cos(a), math.sin(a) * .85; l = g.uniform(.35, .85); o = Vector((c, s, 0)); strand([(X + c * .18, Y + s * .18, Z + .27), (X + c * .30, Y + s * .30, Z + .24), (X + c * .33, Y + s * .33, Z - l * .4), (X + c * .31, Y + s * .31, Z - l)], .010, .085, .135, g, o)
        for i in range(12): a = i * 2.4; r = .27 * math.sqrt((i + .5) / 12); flower((X + r * math.cos(a), Y + r * math.sin(a), Z + .42 - r * .45), (math.cos(a) * r * 3, math.sin(a) * r * 3 - .5, 1), g.uniform(.07, .10), g.choice(cols))
    return f

# ------------------------------------------------------------------ on the floor. The wall is behind them (y > 0), so all the long leaves go to the front and to the sides
def pot(r, h, k, sq=False):
    if sq: box((0, 0, h / 2), (r * 1.8, r * 1.8, h), C[k]); box((0, 0, h - .04), (r * 2, r * 2, .09), C[k]); box((0, 0, h + .008), (r * 1.7, r * 1.7, .02), C['soil2']); return
    lathe_at(0, 0, 0, [(r * .70, 0), (r * .72, .03), (r, h * .80), (r * 1.10, h * .82), (r * 1.10, h), (r * .93, h), (r * .91, h - .06), (.01, h - .05)], k, 30); ball((0, 0, h - .05), (r * .92, r * .92, .035), C['soil2'], 18)
def blade(P, wd, k, notch=0, out=None):  # a long smooth leaf with a rib, in two greens
    Q = [Vector(q) for q in curve(P, 7 if notch else 4)]; m = len(Q); V = []
    for i, p in enumerate(Q):
        t = (Q[min(i + 1, m - 1)] - Q[max(i - 1, 0)]).normalized(); s = t.cross(UP if abs(t.z) < .93 else (out or FRONT)); s = s.normalized(); n = s.cross(t); u = i / (m - 1); w = wd * math.sin(pi * min(1, .05 + .95 * u)) ** .75 * (1 if not notch or i % notch else .62); w = max(w, .004); V += [tuple(p - s * w + n * w * .30), tuple(p - s * w * .5 + n * w * .06), tuple(p), tuple(p + s * w * .5 + n * w * .06), tuple(p + s * w + n * w * .30)]
    st.B.add(V, [(i * 5 + a, i * 5 + a + 1, i * 5 + a + 6, i * 5 + a + 5) for i in range(m - 1) for a in range(4)], C[k]); tube([tuple(q - UP * .008) for q in Q[:-1]], [.016 * (1 - .8 * i / m) for i in range(m - 1)], C['ivy4'], 5)
def fan(i, n, wide=150):  # which way the leaf i of n goes: to the front, at most wide degrees to a side
    a = math.radians(-90 + wide * (2 * (i + .5) / n - 1)); return Vector((math.cos(a), math.sin(a), 0))
def pfern():
    g = random.Random(3); pot(.30, .44, 'potb')
    for i in range(15):
        d = fan(i * 7 % 15, 15, 170); back = max(0, d.y); l = g.uniform(.62, .85) * (1 - .55 * back); h = g.uniform(.42, .72); Q = curve([(0, 0, .42), tuple(d * l * .35 + UP * (.42 + h * .8)), tuple(d * l * .75 + UP * (.42 + h * .85)), tuple(d * l * 1.05 + UP * (.42 + h * .35))], 6); k = 'ivy2' if i % 3 else 'ivy4'; tube(Q, [.013 - .0005 * j for j in range(len(Q))], C['ivy1'], 5); s = Vector((-d.y, d.x, 0)); m = len(Q)
        for j in range(3, m):
            w = .20 * math.sin(pi * (.14 + .82 * j / m)); t = (Vector(Q[j]) - Vector(Q[j - 1])).normalized()
            for e in (-1, 1): leaf(Q[j], s * e + t * .55 - UP * .15, UP + d * .2, w, k, .55)
def pmon():  # big leaves with notches
    g = random.Random(5); pot(.34, .52, 'potw')
    for i in range(11):
        d = fan(i * 4 % 11, 11, 125); back = max(0, d.y); r = (.18 + .16 * (i % 3)) * (1 - .6 * back); z = .95 + .30 * (i % 4) + g.uniform(-.08, .08); a = d * r + UP * z; tube(curve([(0, 0, .48), tuple(d * r * .3 + UP * (z * .62)), tuple(a)], 5), .020, C['ivy2'], 6); l = g.uniform(.55, .72) * (1 - .45 * back)
        blade([tuple(a), tuple(a + d * l * .45 + UP * .07), tuple(a + d * l * .85 - UP * .10), tuple(a + d * l * 1.05 - UP * .30)], .26, 'ivy1' if i % 3 else 'ivy2', 4)
def psnake():
    g = random.Random(8); pot(.25, .42, 'flyel')
    for i in range(13): a = i * 2.4; r = .035 * math.sqrt(i) * 1.1; h = g.uniform(.62, 1.15); d = Vector((math.cos(a), math.sin(a) * .7, 0)); p = d * r + UP * .38; blade([tuple(p), tuple(p + d * .03 + UP * h * .4), tuple(p + d * .06 + UP * h * .75), tuple(p + d * .11 + UP * h)], .062, 'ivy3' if i % 3 else 'ivy1', 0, d if d.length > .1 else None)
def pbanana():  # the tall one for the corners
    g = random.Random(2); pot(.40, .58, 'clay'); tube(curve([(0, 0, .50), (.02, 0, 1.0), (-.01, -.02, 1.55)], 6), [.115 - .0045 * i for i in range(13)], C['ivy4'], 14)
    for i in range(10):
        d = fan(i * 3 % 10, 10, 112); back = max(0, d.y); b = Vector((0, -.02, 1.35 + .03 * i)); l = g.uniform(1.0, 1.25) * (1 - .5 * back) * (1 if i < 7 else .72); e = g.uniform(.55, .95) if i < 7 else 1.35; a = b + d * .16 * l + UP * .42; tube([tuple(b), tuple(b + d * .05 + UP * .22), tuple(a)], [.045, .032, .02], C['ivy4'], 7)
        blade([tuple(a), tuple(a + d * l * .35 + UP * .42 * e), tuple(a + d * l * .75 + UP * .36 * e), tuple(a + d * l * 1.02 - UP * .12 * (1.4 - e))], .235, ('ivy1', 'ivy2', 'ivy1', 'ivy3')[i % 4], 5)
def pshrub(sd, cols, k):  # a round one full of flowers
    def f():
        g = random.Random(sd); pot(.30, .46, k, sd % 2 == 1); ball((0, 0, .78), (.40, .40, .36), C['leaf'], 22, .08, 4, sd)
        for i in range(34):
            z = 1 - 1.55 * (i + .5) / 34; a = i * 2.39996; r = math.sqrt(max(0, 1 - z * z)); o = Vector((r * math.cos(a), r * math.sin(a), z)); flower(Vector((0, 0, .78)) + Vector((o.x * .47, o.y * .47, o.z * .43)), o, g.uniform(.075, .11), g.choice(cols))
    return f
def trough(sd, cols):  # 1.9 long, .44 deep, its back at y = 0
    def f():
        g = random.Random(sd); box((0, -.22, .19), (1.86, .40, .34), C['potw']); box((0, -.22, .36), (1.94, .46, .07), C['potw']); box((0, -.22, .39), (1.76, .32, .03), C['soil2']); [box((s * .72, -.22, .02), (.14, .36, .05), C['wood2']) for s in (-1, 1)]
        for i in range(5):
            x = -.72 + i * .36; h = (.95, .62, 1.10, .66, .90)[i]
            for j in range(8): d = fan(j, 8, 125) + Vector((g.uniform(-.2, .2), 0, 0)); d = d.normalized(); l = h * g.uniform(.34, .50) * (.55 if j % 2 else 1); q = h * g.uniform(.85, 1.1) * (1.12 if j % 2 else 1); p = Vector((x, -.20, .39)) + d * .05; blade([tuple(p), tuple(p + d * l * .42 + UP * q * .55), tuple(p + d * l * .85 + UP * q * .78), tuple(p + d * l * 1.25 + UP * q * .60)], .040 if i % 2 else .050, ('ivy1', 'ivy2', 'ivy3', 'ivy4', 'ivy1')[i])
        if cols: blooms(g, -.84, .84, -.36, -.24, .40, 13, cols, .10, .30)
        trailing(g, -.86, .86, -.46, .39, 9, .12, .30, .12)
    return f
def models():
    A, B_ = ('flpink', 'flwht', 'flmag'), ('fllil', 'flwht', 'flyel'); E = ('flyel', 'flred', 'flwht')
    m = dict(hang1=hang(1, 1.7, .25, .75), hang2=hang(2, 1.7, .35, 1.15), hang3=hang(3, 1.15, .7, 2.0), hang4=hang(4, .50, 1.9, 2.6),climb1=climb(1, 2.0, 1.1), climb2=climb(2, 3.3, 1.7), door=door, doorfl=doorfl, pillar=pillar, pillarfl=pillarfl, wist1=wisteria(1, 1.6, 5, .55), wist2=wisteria(5, 1.1, 4, .85), plant1=planter(1, A), plant2=planter(2, E), bask1=basket(1, A), bask2=basket(4, B_),
        pfern=pfern, pmon=pmon, psnake=psnake, pbanana=pbanana, pshrub1=pshrub(2, A, 'potb'), pshrub2=pshrub(3, E, 'potw'), trough1=trough(1, None), trough2=trough(2, B_))
    return {'vg_' + k: (f, k.startswith(('pshrub', 'bask')), .30) for k, f in m.items()}
