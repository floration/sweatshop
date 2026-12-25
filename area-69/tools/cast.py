# Everybody on AREA 69, as clay busts. Each gets six pictures: idle, idle2 (re-kneaded a little), blink, talk, love, mad.
#   blender -b -P tools/cast.py -- [draft] [one being] [another] [mood names]      -> obj/raw/<name>_<mood>.png and a sheet obj/cast_*.png
# The frame shows x -1.3..1.3, y 0..2.93.
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
import clay

WHO = {}
def being(name, skin=lumpy, rim=(1, .4, .15), rim2=(.35, .5, 1), **k):
    def add(f): WHO[name] = (f, skin, rim, rim2, k); return f
    return add
DARK, GUM, TONG = '#12080c', '#7a2830', '#a8404a'
sph = lambda x, y, R=1: math.sqrt(max(0, R * R - x * x - y * y))

@being('zib', knead=.55, flecks=('#8a9a70', '#9a7a78'), wash=.5, rim=(.3, 1, .5))
def _(m):                                              # a grey in a turtleneck
    s0, s1, wool, wool2 = '#a3a8a0', '#878d88', '#8c4a2c', '#6e3720'
    Zt([(-1.25, -.4, -.1), (-.8, .26, -.05), (0, .5, -.1), (.8, .26, -.05), (1.25, -.4, -.1)], [.3, .29, .3, .29, .3], wool, .1); Zb((0, -.05, 0), (.86, .62, .5), wool, .12)
    for i in range(25): x = (i - 12) * .095; zz = lambda y: .5 * math.sqrt(max(.02, 1 - (x / .98) ** 2 - ((y + .05) / .75) ** 2)) + .015; Zt([(x * 1.05, -.25, zz(-.2)), (x, .15, zz(.15)), (x * .86, .4, zz(.42) - .02), (x * .72, .55, zz(.5) - .1)], .03, wool2 if i % 2 else wool, .02, skin=.2)
    Zt([(0, .5, -.05), (0, 1.0, -.03)], [.3, .25], wool, .03); [Zt([(math.sin(a) * .3, .6, math.cos(a) * .29 - .05), (math.sin(a) * .27, 1.0, math.cos(a) * .26 - .04)], .036, wool2 if i % 2 else wool, .012, skin=.2) for i, a in enumerate(np.arange(20) * math.pi / 10)]; Zr((0, 1.02, -.03), .25, .055, wool, .02, (88, 0, 0), skin=.3)
    Zt([(0, .8, -.05), (0, 1.3, 0)], [.15, .14], s1, .06)
    # a fork on a string, his favorite thing
    Zt([(-.27, .78, .2), (-.2, .52, .47), (0, .42, .55), (.2, .52, .47), (.27, .78, .2)], .016, '#2c2022', .01, skin=0); Zt([(0, .44, .585), (.015, .3, .62)], [.03, .036], '#c8ccd2', .01, skin=0, wet=.95); Zb((.018, .25, .62), (.085, .075, .03), '#c8ccd2', .02, skin=0, wet=.95); [Zt([(.018 + x, .22, .62), (.018 + x, .06, .62)], .017, '#c8ccd2', .008, skin=0, wet=.95) for x in (-.066, -.022, .022, .066)]
    def head():
        Zb((0, .52, -.06), (.78, .68, .68), s0, .1); Zb((0, .02, .1), (.44, .5, .42), s0, .16); Zb((0, -.27, .2), (.2, .16, .18), s0, .1)
        for s in (-1, 1):
            Zb((s * .5, .02, .16), (.13, .1, .12), s1, .1); e, r = (s * .335, .27, .42), (.2, .335, .17); rot = (-8, s * 20, s * 28)
            if m.name == 'blink': Zb(e, (.215, .35, .16), s1, .04, rot); Zt([(s * .5, .5, .47), (s * .33, .24, .6), (s * .17, .04, .57)], .016, DARK, .01, op='cut', skin=0)
            else:
                Zb(e, (r[0] * 1.17, r[1] * 1.13, r[2]), s1, .05, rot); Zb((e[0], e[1], e[2] + .075), r, '#07060a', .008, rot, wet=1, skin=0)
                if m.mad: Zt([(s * .1, .36, .62), (s * .33, .54, .62), (s * .58, .7, .36)], [.07, .085, .05], s1, .05)
                if m.love: Zb((s * .33, -.02, .5), (.2, .1, .13), '#b98f88', .06, (0, 0, s * 20))
                if m.name in ('idle', 'idle2', 'talk'): Zt([(s * .14, .52, .58), (s * .36, .64, .54), (s * .56, .66, .36)], [.04, .055, .03], s1, .05)
        [Zb((s * .035, -.08, .52), (.014, .028, .05), DARK, .015, op='cut', skin=0) for s in (-1, 1)]
        if m.open > .5: Zb((0, -.25, .42), (.085, .075, .12), DARK, .02, op='cut', skin=0, wet=.5); Zr((0, -.25, .39), .085, .022, s1, .03)
        else: b = .05 if m.love else -.045 if m.mad else .012; Zt([(-.13, -.25 + b, .36), (0, -.25 - b * .4, .43), (.13, -.25 + b, .36)], .014, DARK, .012, op='cut', skin=0)
    Zin((0, 1.58, .08), head, turn=-6 + m.turn, nod=3, tilt=-6 + m.tilt)

@being('vesper', skin=fluff, knead=.35, wash=.5, brush=.7, rim=(1, .6, .2))
def _(m):                                              # a moth
    c0, c1, w0, w1, w2 = '#dccfb4', '#b59d7c', '#8a6848', '#4c3428', '#c9a878'
    for s in (-1, 1):
        lift = .1 * m.love - .1 * m.mad; wing = [(0, .55), (.35, 1.35), (.85, 1.95 + lift), (1.2, 2.12 + lift), (1.32, 1.8 + lift), (1.22, 1.2), (1.28, .7), (1.05, .2), (.7, -.2), (.1, -.2)]
        P = [(s * x, y) for x, y in wing]; Zp(P, .035, w0, (0, 0, -.42), k=.02, skin=.25, bow=lambda x, y: .22 * np.abs(x) - .1 * x * x)
        for pts, r, c in (([(1.18, 2.0 + lift), (1.2, 1.6), (1.08, 1.1), (1.14, .7), (.92, .25)], .07, w1), ([(.98, 1.92 + lift), (1.0, 1.5), (.88, 1.05), (.94, .7), (.75, .2)], .045, w2), ([(.3, 1.1), (.7, 1.5), (1.05, 1.98 + lift)], .035, w1), ([(.3, .8), (.7, .95), (1.2, 1.0)], .03, w1), ([(.3, .6), (.7, .5), (1.12, .4)], .03, w1)):
            Zt([(s * x, y, -.42 + .22 * x - .1 * x * x + .02) for x, y in pts], r, c, .05, op='paint', skin=.25)
        Zb((s * .78, 1.34, -.28), (.16, .2, .1), w1, .05, (0, 0, -s * 20), op='paint', skin=.3); Zb((s * .8, 1.36, -.28), (.07, .11, .1), '#c07a3c', .04, (0, 0, -s * 20), op='paint', skin=.3)
    Zb((0, .1, .0), (.62, .7, .5), c1, .1); Zb((0, .62, .06), (.68, .42, .52), c0, .12)
    q = random.Random(4)
    for i in range(17): a = (i - 8) / 8 * 1.45; Zt([(math.sin(a) * .42, .98, .1 + math.cos(a) * .24), (math.sin(a) * .66, .72 + q.uniform(-.03, .03), .1 + math.cos(a) * .5), (math.sin(a) * .74, .42 + q.uniform(-.06, .04), .1 + math.cos(a) * .52)], [.13, .13, .03], c0 if i % 2 else '#cbb996', .03)
    for s in (-1, 1): Zt([(s * .5, .4, .35), (s * .68, .12, .6), (s * .3, .02, .78)], [.12, .1, .08], c1, .05); Zt([(s * .3, .02, .78), (s * .12, .1, .84), (s * .03, .16, .82)], [.075, .06, .03], w1, .03)
    def head():
        Zb((0, .1, 0), (.46, .42, .42), c0, .08); Zb((0, .36, .1), (.3, .2, .26), c0, .08); Zb((0, -.1, .3), (.17, .15, .16), c1, .06)
        for s in (-1, 1):
            Zeye((s * .27, .1, .28), .215, '#7a1e1c', c1, m, s, white='#3c1014', pupil=(.36, .36), ir=.86, fat=1.13, skin=.2)
            # feelers: one even bend, strands at equal steps along it, both rows alike, shrinking to nothing at the tip
            # (a tight curl crowds the inner strands into a web, so the bend stays wider than a strand is long)
            L, N = (.88, 60) if s < 0 else (.84, 60); a0, a1 = (.34, 1.2) if s < 0 else (.40, 1.08); a1 += .22 * m.mad - .22 * m.love
            ang = lambda t: a0 + (a1 - a0) * t ** 1.2
            A = [np.array((s * .12, .46, .16))]
            for i in range(N): t = (i + .5) / N; A.append(A[-1] + np.array((s * math.sin(ang(t)), math.cos(ang(t)), .12 * t)) * L / N)
            Zt(A[::4], np.linspace(.036, .013, len(A[::4])), w1, .02, 1, skin=0); n = 13
            for i in range(n):
                t = .15 + .82 * i / (n - 1); a = ang(t); u = np.array((s * math.sin(a), math.cos(a), 0)); v = np.array((-u[1], u[0], 0)); o = A[round(t * N)]; l = .25 * min(1, .5 + 1.9 * (t - .15)) * min(1, (1.09 - t) / .52) ** .8
                for w in (-1, 1): d = v * w; e = w * s < 0; b, h = (.14, .3) if e else (.2, .5); Zt([o, o + (d * .5 + u * b + (0, 0, .1)) * l, o + (d * .92 + u * h + (0, 0, .24)) * l], [.018, .017, .012], w2, .005, 3, skin=0)
        L = [(math.cos(t) * (.10 - t * .012), -.3 + math.sin(t) * (.1 - t * .012), .44) for t in np.linspace(1.6, 7.4, 14)]
        if m.open > .5:                                # the mouth opens around the root of the tongue, which comes out over the lower lip
            Zb((0, -.185, .42), (.085, .06, .13), DARK, .025, op='cut', skin=0); L = [(0, -.2, .33), (0, -.2, .42)] + [(x, y - .05, z + .05) for x, y, z in L[1:]]
        if m.love: L = [(0, -.2, .44), (.05, -.34, .52), (.16, -.42, .56), (.27, -.38, .56), (.3, -.28, .55), (.24, -.24, .55)]
        Zt(L, .022, '#5c3a2c', .01, 2, skin=0, wet=.4)
    Zin((0, 1.42, .2), head, turn=6 + m.turn, nod=2, tilt=5 + m.tilt, s=1.12)

@being('glorb', skin=lumpy, knead=.12, wash=.3, brush=.25, mottle=.25, rim=(.5, 1, .2))
def _(m):                                              # a slime and what it has eaten
    g0, g1, g2 = '#66883a', '#8ca348', '#455f2c'; o = dict(wet=.93, skin=.5)
    Zb((0, .5, 0), (1.1, .95, .82), g0, .15, **o); Zb((-.1, 1.2, .0), (.8, .78, .66), g0, .2, **o); Zb((-.22, 1.75, 0), (.46, .4, .42), g1, .2, **o); Zb((.62, 1.25, -.1), (.36, .4, .36), g0, .15, **o)
    for x, y, z, l, r in ((-.95, .75, .35, .42, .1), (-.62, .5, .66, .34, .11), (.72, .62, .55, .4, .12), (1.0, .7, .1, .55, .09), (.2, .34, .84, .24, .1), (-.2, .2, .88, .2, .09)): Zt([(x * .9, y + .3, z * .85), (x, y, z), (x * 1.03, y - l, z * 1.06)], [r * .8, r, r * 1.25], g1, .07, **o)
    # leftovers
    def sku(): Zb((0, .06, 0), (.2, .19, .2), '#d6c79c', .03, skin=0, wet=.5); Zx((0, -.13, .06), (.1, .07, .09), '#d6c79c', .04, skin=0, wet=.5); [Zb((s * .085, .02, .17), (.055, .06, .06), DARK, .015, op='cut', skin=0) for s in (-1, 1)]; Zb((0, -.06, .2), (.02, .03, .04), DARK, .01, op='cut', skin=0); [Zt([(x, -.12, .16), (x, -.2, .15)], .008, DARK, .008, op='paint', skin=0) for x in (-.05, 0, .05)]
    Zin((.73, 1.32, .27), sku, 24, 0, -22, 1.05)
    Zt([(-.72, 1.9, -.1), (-.9, 2.32, -.12)], .045, '#6a4228', .012, skin=0); Zt([(-.98, 2.05, -.11), (-.68, 2.17, -.11)], .05, '#b8923c', .015, skin=0, wet=.8); Zb((-.92, 2.38, -.12), .075, '#b8923c', .02, skin=0, wet=.8)
    Zr((.3, .32, .8), .13, .035, '#b8923c', .015, (-12, 14, 0), skin=0, wet=.9); Zb((.3, .32, .8), (.12, .12, .035), '#e4dcc0', .015, (-12, 14, 0), skin=0, wet=.6); Zt([(.3, .32, .85), (.3, .39, .85)], .012, DARK, .006, skin=0); Zt([(.3, .32, .85), (.35, .3, .85)], .012, DARK, .006, skin=0)
    [Zb((x, y, z), r, g1, .02, **o) for x, y, z, r in ((-.7, 1.35, .42, .08), (-.62, 1.5, .4, .05), (.42, .82, .74, .07), (.55, .75, .68, .045), (-.45, .3, .85, .055), (0, 1.98, .28, .06))]
    # eyes on stalks, one big one small
    t = m.tilt * .012
    for x, y, tx, ty, r, s in ((-.42, 1.95, -.5 - t, 2.42, .235, -1), (.1, 1.95, .28 - t, 2.28, .165, 1)): Zt([(x, y - .1, .1), (x * .9 + tx * .1, (y + ty) / 2, .16), (tx, ty - .05, .2)], [.17, .1, r * .8], g0, .08, **o); Zeye((tx, ty, .26), r, '#c98a1e', g2, m, s, look=(.12 if s < 0 else -.1, 0), wet=.9, skin=.3, fat=1.2)
    h = .06 + .2 * m.open; w = .4 if not m.love else .46; b = .16 if m.love else -.1 if m.mad else .07
    Zt([(-w - .14, 1.24 + b, .5), (-.14, 1.2, .66), (w - .14, 1.24 + b, .54)], [h * .55, h, h * .5], '#1c3010', .03, op='cut', skin=0, wet=.8)
    if m.love or m.open > .4: Zb((-.1, 1.13, .56), (.16, .07, .16), '#b4c850', .03, wet=.9, skin=0)

@being('morty', skin=lumpy, wash=.7, brush=.7, mottle=.35, rim=(.7, .25, 1), rim2=(.3, .9, 1))
def _(m):                                              # a lich king
    b0, b1, r0, r1, au = '#d2c49c', '#a08c66', '#54305e', '#38203f', '#c8983c'
    Zcloth([(.95, .5, .36), (.62, .98, .48), (.1, 1.12, .58), (-.4, 1.2, .62)], r0, folds=8, amp=.07, k=.05, skin=.4)
    for s in (-1, 1):
        Zp([(s * .12, .55), (s * .4, .62), (s * .86, 1.3), (s * .98, 1.75), (s * .72, 1.62), (s * .42, 1.25), (s * .3, .95)], .04, r1, (0, 0, -.2), k=.03, skin=.3, bow=lambda x, y: .35 - .5 * np.abs(x) + 0 * y); Zt([(s * .42, 1.27, -.02), (s * .72, 1.63, -.19), (s * .98, 1.76, -.32)], .035, au, .015, skin=0, wet=.7); Zt([(s * .98, 1.75, -.32), (s * .87, 1.32, -.26), (s * .52, .72, .0)], .03, au, .015, skin=0, wet=.7)
        Zt([(s * .2, .84, .36), (s * .22, .4, .56), (s * .24, -.2, .64)], .05, au, .02, skin=0, wet=.6)
        Zb((s * .85, .7, -.02), (.32, .2, .34), r1, .06, skin=.4); [Zt([(s * (.7 + i * .16), .82 - i * .03, .08), (s * (.78 + i * .2), 1.06 - i * .1, .05)], [.05, .008], b0, .02, skin=.2, wet=.3) for i in range(3)]
    Zb((0, .5, .4), (.17, .5, .14), '#1c1220', .04, skin=0); [Zt([(-.16, .62 - i * .17, .5), (0, .57 - i * .17, .57), (.16, .62 - i * .17, .5)], .032, b0, .02, skin=.2) for i in range(4)]; Zt([(0, .8, .42), (0, .0, .54)], .04, b1, .02, skin=.2)
    Zt([(-.34, .86, .32), (-.2, .56, .6), (0, .42, .68), (.2, .56, .6), (.34, .86, .32)], .025, au, .01, skin=0, wet=.8); Zb((0, .32, .68), (.1, .13, .06), au, .02, skin=0, wet=.8); Zb((0, .32, .72), (.065, .09, .05), '#2fae5a', .01, skin=0, wet=1.25)
    Zt([(0, .7, -.02), (0, 1.25, 0)], [.13, .12], b1, .05); [Zr((0, .84 + i * .11, 0), .13, .035, b0, .03, (90, 0, 0), skin=.2) for i in range(4)]
    jaw = .04 + .08 * m.open
    def head():
        Zb((0, .34, -.12), (.58, .54, .62), b0, .1); Zb((0, .1, .22), (.42, .32, .3), b0, .12); Zb((0, -.16, .3), (.27, .17, .22), b0, .08)
        for s in (-1, 1):
            Zt([(s * .3, -.02, .4), (s * .47, .02, .26), (s * .53, .1, .0)], [.085, .075, .06], b0, .05); Zb((s * .58, .3, .12), (.12, .24, .22), b1, .12, op='cut')
            Zb((s * .215, .1, .46), (.165, .15, .2), DARK, .04, (0, 0, -s * 8), op='cut', skin=0)
            sl = m.slant * .004; Zt([(s * .05, .19 - sl, .55), (s * .22, .285 - sl * .1, .53), (s * .42, .2 + sl, .38)], [.06, .068, .05], b0, .04)
            rr = .06 if m.name != 'blink' else .02; rr *= 1.25 if m.love or m.mad else 1; Zb((s * .215 + m.lx * .4, .08 + m.ly * .4, .43), rr, '#6cf0d0' if not m.mad else '#ff5a28', .01, wet=3.2, skin=0)
        Zp([(0, .03), (-.085, -.1), (-.03, -.12), (0, -.08), (.03, -.12), (.085, -.1)], .2, DARK, (0, 0, .5), k=.02, op='cut', skin=0)
        for i in range(8): x = (i - 3.5) * .066; Zb((x, -.29, .47 - x * x * 1.6), (.033, .062, .035), '#e2d6b0', .008, skin=0, wet=.5) if i != 5 else None
        def jw():
            Zt([(-.4, .16, -.02), (-.36, -.12, .06), (-.2, -.24, .36), (0, -.28, .44), (.2, -.24, .36), (.36, -.12, .06), (.4, .16, -.02)], [.06, .085, .1, .105, .1, .085, .06], b0, .04)
            for i in range(8): x = (i - 3.5) * .062; Zb((x, -.135, .43 - x * x * 1.7), (.03, .058, .033), '#d8caa0', .008, skin=0, wet=.5) if i != 2 else None
        Zb((0, -.36, .3), (.24, .06 + jaw * .4, .2), DARK, .03, op='cut', skin=0); Zin((0, -.24 - jaw, .02), jw, nod=jaw * 45)
        Zt([(-.25, -.2, .36), (-.12, -.215, .44), (0, -.22, .465), (.12, -.215, .44), (.25, -.2, .36)], .05, b0, .03)      # gums, or the teeth hang in the air
        Zt([(.1, .82, .2), (.17, .64, .42), (.13, .5, .47), (.2, .4, .47)], .012, DARK, .012, op='cut', skin=0)
        # the crown, a bit crooked
        def crown():
            Zr((0, 0, 0), .525, .05, au, .02, (90, 0, 0), sy=1.08, flat=1.5, skin=0, wet=.75)
            for i in range(9): a = 2 * math.pi * i / 9 + .0; x, z = math.sin(a) * .53, math.cos(a) * .56; l = .4 if i % 3 == 0 else .25; Zt([(x, .02, z), (x * 1.06, l * .6, z * 1.06), (x * 1.14, l, z * 1.14)], [.07, .045, .012], au, .025, skin=0, wet=.75); Zb((x * 1.08, 0, z * 1.08), .048, ('#c01c30', '#2f7fd0', '#2fae5a')[i % 3], .01, skin=0, wet=1.15)
        Zin((.0, .6, -.1), crown, tilt=-5, nod=6)
    Zin((0, 1.5, .1), head, turn=8 + m.turn, nod=3, tilt=-4 + m.tilt, s=1.04)

@being('yth', skin=warts, knead=.7, flecks=('#6a5a86', '#8a9a50'), wash=.6, brush=.6, mottle=.4, rim=(.2, .9, .8), rim2=(.3, .4, 1))
def _(m):                                              # something from the trench in a captain's coat
    s0, s1, s2, k0, k1, br = '#4d8a80', '#77aa92', '#2f5c5c', '#27344a', '#182234', '#c09440'
    Zcloth([(.92, .56, .42), (.68, 1.0, .5), (.2, 1.08, .58), (-.4, 1.12, .62)], k0, folds=5, amp=.03, k=.06, skin=.1)
    for s in (-1, 1): Zp([(s * .05, -.3), (s * .08, .3), (s * .36, .96), (s * .62, .9), (s * .66, .55), (s * .42, .3), (s * .3, -.3)], .035, k1, (0, 0, .3), k=.02, skin=.1, bow=lambda x, y: .36 - .4 * x * x - .22 * y); Zx((s * .84, .78, .02), (.26, .06, .22), br, .02, (0, 0, -s * 14), skin=0, wet=.5); [Zt([(s * (.66 + i * .09), .76 - i * .03, .24), (s * (.67 + i * .095), .6 - i * .03, .32)], .024, br, .02, skin=0, wet=.5) for i in range(5)]
    [Zb((s * .5, y, .54), (.07, .07, .04), br, .012, skin=0, wet=.8) for s in (-1, 1) for y in (.16, -.08)]
    def head():
        Zb((0, .5, -.12), (.66, .74, .62), s0, .12); Zb((-.12, .9, -.3), (.48, .42, .48), s0, .15); Zb((0, .1, .14), (.5, .34, .38), s0, .12)
        q = random.Random(3)
        for i in range(16): a, h = q.uniform(-1.3, 1.3), q.uniform(.55, 1.12); r = .62 * math.sqrt(max(.05, 1 - ((h - .55) / .72) ** 2)); Zb((math.sin(a) * r, h, -.12 + math.cos(a) * r * .95), q.uniform(.04, .11), s1 if i % 3 else s2, .06, op='paint')
        for s in (-1, 1):
            Zeye((s * .33, .22, .36), .185, '#d8a02a', s0, m, s, white='#c8b468', pupil=(.62, .15), ir=.92, fat=1.22); Zt([(s * .1, .36, .5), (s * .32, .5 - .04 * m.mad, .5), (s * .56, .38, .28)], [.06, .08, .05], s2, .06)
            fin = [(s * .5, .28), (s * .86, .56 + .06 * m.love), (s * .8, .34), (s * .98, .26), (s * .8, .14), (s * .86, -.06), (s * .5, .02)]; Zp(fin, .035, s2, (0, 0, -.02), k=.03, skin=.4)
        wag = {'idle': 0, 'idle2': .05, 'blink': .02, 'talk': -.08, 'love': .12, 'mad': -.05}[m.name]
        for i in range(9):                              # the beard
            u = (i - 4) / 4; z0 = .5 - .28 * u * u; q = random.Random(20 + i); l = .85 + q.uniform(-.12, .2) - .2 * abs(u); cx = (q.uniform(-.1, .1) + wag * (1 if i % 2 else -1)); hook = q.choice((-1, 1)) * (1 if i % 2 else 1)
            P = [(u * .3, -.02, z0 - .04), (u * .42 + cx * .4, -.24, z0 + .08), (u * .56 + cx, -.24 - l * .4, z0 + .1), (u * .66 + cx + hook * .04, -.24 - l * .78, z0 + .12), (u * .66 + cx + hook * .17, -.24 - l * .82 + .02 * m.open, z0 + .17), (u * .66 + cx + hook * .17, -.24 - l * .66, z0 + .19)]
            Zt(P, [.12, .115, .095, .07, .05, .025], s0 if i % 2 else s1, .025, 5);
            for j in range(2, 4): Zb((P[j][0], P[j][1], P[j][2] + (.1, .07)[j - 2]), (.04, .045, .03), '#b9c0a0', .02, skin=0, wet=.6)
        if m.open > .5: Zb((0, .0, .56), (.17, .07, .14), DARK, .03, op='cut', skin=0, wet=.6)
        # an old diving bell badge of a barnacle or two
        for x, y, r in ((-.4, .86, .09), (-.27, .98, .065), (-.47, .7, .055)): z = -.12 + .62 * math.sqrt(max(.02, 1 - (x / .66) ** 2 - ((y - .55) / .74) ** 2)); Zb((x, y, z), r, '#b8ae94', .02, skin=0); Zb((x * 1.05, y + .02, z + r), r * .5, DARK, .02, op='cut', skin=0)
    Zin((0, 1.3, .12), head, turn=-7 + m.turn, nod=4, tilt=4 + m.tilt, s=1.04)

@being('ophan', skin=lumpy, wash=.55, brush=.5, rim=(1, .75, .3), rim2=(.6, .7, 1))
def _(m):                                              # be not afraid
    f0, f1, f2, au = '#e4dcc8', '#c4b696', '#9a8a6c', '#d0a040'
    def wing(s, x, y, a0, a1, L, n, z, seed):
        q = random.Random(seed)
        for row, (k, c, w) in enumerate(((1, f1, .1), (.72, f0, .1), (.45, f0, .11))):
            for i in range(n):
                a = math.radians(a0 + (a1 - a0) * i / (n - 1)); l = L * k * (.72 + .28 * math.sin(math.pi * (i + 1.5) / (n + 2))) * q.uniform(.95, 1.04); u = np.array((s * math.cos(a), math.sin(a), 0)); b = np.array((s * x, y, z + row * .05)); e = b + u * l; v = np.array((-u[1], u[0], 0)) * s
                Zt([b + u * l * .2, b + u * l * .6 + v * .02, e - u * w * .3 + v * .05, e + v * .07], [w * .55, w * .95, w * .7, w * .12], c, .012, 3, flat=.42, skin=.4); Zt([b + u * l * .35 + (0, 0, .035), e - u * w * .3 + v * .05 + (0, 0, .03)], .011, f2, .012, 2, op='paint', skin=0)
    up = 6 * m.love - 8 * m.mad + {'idle2': 2, 'talk': 3}.get(m.name, 0)
    for s in (-1, 1): wing(s, .3, 1.55, 28 + up + s, 84 + up, 1.2, 8, -.97, 3 + s); wing(s, .36, 1.35, -26 + up, 20 + up + s * 2, 1.03, 7, -.96, 6 + s); wing(s, .2, 1.15, -84 - up * .4, -36 - up * .4 + s * 2, 1.08, 7, -.95, 9 + s)
    Zt([(-.1, 1.45, -.2), (-.16, 1.45, -.6), (-.12, 1.45, -.92)], [.14, .12, .14], f2, .04); Zb((0, 1.4, -.94), (.42, .34, .06), f2, .04)
    ang = {'idle': 0, 'idle2': 6, 'blink': 3, 'talk': 12, 'love': 20, 'mad': -14}[m.name]
    def wheel(R, r, rx, ry, rz, n, ph):
        def w():
            Zr((0, 0, 0), R, r, au, .015, flat=1.9, skin=.15, wet=.7)
            for i in range(n):
                a = 2 * math.pi * i / n + ph + math.radians(ang); p = np.array((math.cos(a) * R, math.sin(a) * R, 0)); v = np.array(ZE(rx, ry, rz).inverted() @ Vector((-.1, .05, 1)))[:3]
                if m.name == 'blink' and i % 2: Zb(p, .1, '#a87c30', .02, skin=0, wet=.5); continue
                Zb(p, .1, '#ded6bc', .008, skin=0, wet=1); Zb(p + v * .09, .062, ('#3f7fb8', '#4f8a50', '#8a5a2c')[i % 3], .012, op='paint', skin=0, wet=1); Zb(p + v * .1, .036, '#040304', .01, op='paint', skin=0, wet=1)
        Zin((0, 1.45, .22), w, turn=ry, nod=rx, tilt=rz)
    wheel(.98, .06, 66, 14, 12, 12, 0); wheel(.76, .055, 14, 62, 0, 10, .3)
    c = np.array((0, 1.45, .12)); Zb(c, .52, '#e0c89c', .02, skin=.5); [Zt([c + (math.cos(a) * .42, math.sin(a) * .42, .1), c + (math.cos(a) * .57, math.sin(a) * .57, .02), c + (math.cos(a + .1) * .65, math.sin(a + .1) * .65, .0)], [.07, .05, .008], '#ffb84a', .03, 3, skin=0, wet=1.7) for a in np.arange(14) * math.pi / 7 + .1]
    Zin(tuple(c + (0, 0, .13)), lambda: Zeye((0, 0, 0), .43, '#4a8fc4' if not m.mad else '#c8542a', '#d8b88c', m, 1, look=(-.05, 0), pupil=(.24 if not m.love else .36,) * 2, ir=.55, fat=1.14, skin=.6), tilt=(m.tilt + 3) * 1.4)
    if m.name != 'blink':
        for i in range(7): a = math.radians(40 + i * 16.7); h = .43 * 1.14 * (max(m.up, .1) + .1); Zt([c + (math.cos(a) * .47, math.sin(a) * .34 + .05, .5 - .1 * abs(i - 3) * .3), c + (math.cos(a) * .52, math.sin(a) * .43 + .06, .53 - .1 * abs(i - 3) * .3)], [.022, .006], '#6a4a30', .01, 2, skin=0)
    for x, y, r in ((-.95, .35, .05), (.98, .5, .04), (.9, 2.6, .045), (-1.05, 2.3, .035)): Zb((x, y, .3), r, '#ffd070', .01, skin=0, wet=1.9)

@being('stheno', skin=scaly, knead=.3, wash=.6, brush=.45, mottle=.25, rim=(.6, 1, .3), rim2=(1, .3, .7))
def _(m):                                              # a gorgon who is considerate enough to wear sunglasses
    s0, s1, sn, sn2, cl = '#8ba06c', '#6f8656', '#4c7a44', '#a8a04c', '#b9ae98'
    Zt([(-1.05, -.4, -.1), (-.82, .42, -.08), (-.4, .72, -.08), (0, .78, -.08), (.4, .72, -.08), (.82, .42, -.08), (1.05, -.4, -.1)], [.2, .22, .19, .2, .19, .22, .2], s0, .1, skin=.5); Zb((0, .2, -.02), (.66, .6, .36), s0, .12, skin=.4)
    Zcloth([(.42, .7, .4), (.1, .76, .46), (-.4, .84, .54)], cl, folds=13, amp=.05, k=.05, skin=.1)
    for i in range(6):                                  # a chiton: folds from the pins at the shoulders down across the chest
        u = i / 5; [Zt([(s * (.74 - .05 * u), .68 - .04 * u, .1), (s * (.6 - .16 * u), .42 - .05 * u, .36 + .02 * u), (s * (.34 - .2 * u), .2 - .09 * u, .47), (-s * .05, .1 - .1 * u, .5), (-s * (.3 + .1 * u), .02 - .12 * u, .46)], [.05, .055, .055, .05, .04], cl if i % 2 else '#a59a82', .02, skin=.1) for s in ((-1, 1) if i % 2 else (1, -1))]
    for s in (-1, 1): Zb((s * .72, .66, .19), (.085, .085, .05), '#c8983c', .015, skin=0, wet=.8); Zb((s * .72, .66, .24), .035, '#8a2038', .008, skin=0, wet=1)
    Zt([(0, .7, -.05), (0, 1.25, .0)], [.18, .165], s0, .08, skin=.6); [Zr((0, .86 + i * .05, -.02), .185 - i * .006, .024, '#c8983c', .012, (82, 0, 0), skin=0, wet=.8) for i in range(3)]
    def snake(P, r, seed):
        Q = curve(P, 5); Zt(P, np.linspace(r * 1.15, r * .85, len(P)), sn if seed % 2 else '#5c8a50', .02, 5, skin=.7); d = Q[-1] - Q[-3]; d /= np.linalg.norm(d); h = Q[-1] + d * r * .7; e = np.cross(d, (0, 0, 1)); e = e / max(np.linalg.norm(e), .1)
        Zt([Q[-1] - d * r * .3, h, h + d * r * 1.5], [r, r * 1.4, r * .75], sn if seed % 2 else '#5c8a50', .02, 3, flat=.8, skin=.4); f = np.array((0, 0, r * .8))
        for w in (-1, 1): Zb(h + e * w * r * .75 + f, r * .36, '#e8b030', .008, skin=0, wet=1.2); Zb(h + e * w * r * .75 + f * 1.4, r * .15, '#040304', .006, op='paint', skin=0)
        [Zb(Q[i] + (0, 0, r * .8), (r * .7, r * .45, r * .5), sn2, .02, op='paint', skin=.7) for i in range(3, len(Q) - 3, 3)]
        if m.mad or seed % 3 == 0: t = h + d * r * 1.9; Zt([t, t + d * r * 1.3], r * .14, '#b02838', .005, skin=0); [Zt([t + d * r * 1.3, t + d * r * 2 + e * w * r * .5], r * .11, '#b02838', .005, skin=0) for w in (-1, 1)]
    w = {'idle': 0, 'idle2': .05, 'blink': -.05, 'talk': .08, 'love': -.1, 'mad': .02}[m.name]; up = .1 * m.mad
    def head():
        S = [([(-.3, .55, .1), (-.52, .82, .2), (-.42, 1.05, .22), (-.66 + w, 1.18 + up, .28)], .085), ([(-.1, .66, .1), (-.18, .95, .2), (-.02 + w, 1.12, .22), (-.14 + w, 1.36 + up, .3)], .09), ([(.14, .66, .1), (.24, .92, .24), (.1 - w, 1.08, .3), (.3 - w, 1.24 + up, .4)], .085), ([(.32, .55, .05), (.56, .78, .12), (.52, 1.02, .16), (.78 - w, 1.12 + up, .2)], .09),
             ([(-.46, .4, 0), (-.76, .5, .1), (-.8, .74, .14), (-1.05 + w, .72 + up, .2)], .08), ([(-.5, .15, 0), (-.8, .12, .14), (-.76, -.14, .24), (-1.0 + w, -.24, .32)], .08), ([(.46, .38, 0), (.78, .42, .08), (.86, .66, .1), (1.06 - w, .56 + up, .18)], .08), ([(.5, .12, 0), (.8, .04, .1), (.72, -.24, .2), (.94 - w, -.38, .3)], .085), ([(-.4, -.1, -.1), (-.62, -.34, .1), (-.56, -.5, .3), (-.76, -.56 + w, .42)], .075), ([(.4, -.1, -.1), (.56, -.4, .1), (.54, -.52, .32), (.74, -.6 - w, .42)], .075)]
        Zb((0, .3, -.12), (.56, .5, .52), sn, .06); [snake(P, r, i) for i, (P, r) in enumerate(S)]
        Zb((0, .16, .06), (.47, .54, .46), s0, .05, skin=.35); Zb((0, -.2, .16), (.33, .32, .32), s0, .12, skin=.3); Zb((0, -.42, .3), (.13, .1, .12), s0, .08, skin=.2)
        for s in (-1, 1): Zb((s * .28, -.08, .33), (.16, .12, .13), s0, .08, skin=.3)
        Zt([(0, .2, .49), (0, .0, .6), (0, -.06, .62)], [.045, .055, .065], s0, .05, skin=.2); [Zb((s * .05, -.075, .59), (.04, .035, .05), s0, .03, skin=.2) for s in (-1, 1)]; [Zb((s * .035, -.115, .62), (.016, .012, .03), DARK, .012, op='cut', skin=0) for s in (-1, 1)]
        lp, o = '#7a2c44', m.open; b = .035 if m.love else -.03 if m.mad else .012
        if o > .3 and not m.love: Zb((0, -.27, .5), (.13, .02 + .055 * o, .12), DARK, .02, op='cut', skin=0, wet=.5); [Zt([(s * .07, -.24, .52), (s * .068, -.32, .54)], [.016, .004], '#e8dcc0', .006, skin=0, wet=.5) for s in (-1, 1)]
        g = .05 * o * (not m.love); Zt([(-.15, -.255 + b, .44), (-.05, -.215 + g * .6, .535), (0, -.23 + g * .6, .54), (.05, -.215 + g * .6, .535), (.15, -.255 + b, .44)], [.014, .032, .026, .032, .014], lp, .014, skin=0, wet=.6); Zt([(-.14, -.262 + b, .44), (0, -.3 - g, .53), (.14, -.262 + b, .44)], [.014, .04, .014], lp, .014, skin=0, wet=.6)
        Zb((.2, -.2, .43), .018, DARK, .008, skin=0)
        # the glasses: cat eyes. In love they slide down, and the eyes are politely shut
        dy, dz = (-.1, .05) if m.love else (0, 0)
        for s in (-1, 1):
            if m.love: Zt([(s * .1, .2, .5), (s * .2, .16, .5), (s * .32, .22, .42)], .018, DARK, .012, op='cut', skin=0); [Zt([(s * x, y, z), (s * (x + .02), y - .05, z + .05)], .01, DARK, .006, skin=0) for x, y, z in ((.14, .17, .51), (.21, .16, .5), (.28, .18, .47))]
            y0 = .15 + dy; G = [(s * .055, y0 + .07), (s * .4, y0 + .16), (s * .5, y0 + .24), (s * .43, y0 - .02), (s * .32, y0 - .11), (s * .14, y0 - .1), (s * .06, y0 - .02)]
            Zp([(x * 1.04, y0 + (y - y0) * 1.18) for x, y in G], .035, '#2a1218', (0, 0, dz), k=.01, skin=0, wet=.8, bow=lambda x, y: .56 - .55 * x * x); Zp([(s * .085 + (x - s * .085) * .84, y0 + .02 + (y - y0 - .02) * .74) for x, y in G], .03, '#0a0810' if not m.mad else '#e83a28', (0, 0, dz + .022), k=.008, skin=0, wet=1 if not m.mad else 1.7, bow=lambda x, y: .56 - .55 * x * x)
            Zt([(s * .47, y0 + .18, .44 + dz), (s * .52, .18, .2), (s * .5, .14, -.05)], .022, '#2a1218', .01, skin=0, wet=.7); Zb((s * .44, y0 + .175, .5 + dz), .018, '#e8d8a0', .006, skin=0, wet=1); Zt([(s * .1, y0 + .19 + .03 * m.mad * -1, .5), (s * .26, y0 + .27, .47), (s * .42, y0 + .31, .36)], [.016, .024, .01], '#3c5230', .012, skin=0) if not m.love else None
        Zt([(-.07, .17 + dy, .57 + dz), (0, .19 + dy, .59 + dz), (.07, .17 + dy, .57 + dz)], .022, '#2a1218', .01, skin=0, wet=.8)
    Zin((0, 1.5, .08), head, turn=7 + m.turn, nod=2, tilt=-4 + m.tilt, s=.94)

@being('tktk', skin=lumpy, knead=.7, flecks=('#b08a40', '#4c7a68'), wash=.6, brush=.5, mottle=.35, rim=(1, .5, .2), rim2=(.4, 1, .5))
def _(m):                                              # a mantis with pearls
    g0, g1, g2 = '#82903f', '#abab62', '#525c2e'
    for s in (-1, 1): Zp([(s * .1, .75), (s * .5, .68), (s * .74, .1), (s * .8, -.4), (s * .1, -.4)], .04, g2, (0, 0, -.35), k=.03, skin=.5, bow=lambda x, y: .2 - .5 * x * x)
    Zt([(0, -.4, -.1), (0, .25, .02), (.02, .8, .08), (0, 1.35, .1)], [.4, .33, .23, .15], g0, .06); Zt([(0, -.3, .3), (0, .3, .34), (.02, .8, .28), (0, 1.25, .22)], .028, g2, .03, op='cut')
    [Zr((0, y, .02), .33 - (y) * .1, .03, g1, .04, (90, 0, 0), skin=.5) for y in (-.05, .16, .38)]
    c = .07 * m.love - .05 * m.mad
    for s in (-1, 1):                                   # folded arms with a saw edge
        hx = .42 + (.05 if s > 0 else 0) + (.12 * m.mad); hy = 1.12 + (.1 if s > 0 else 0) + c + .1 * m.mad
        Zt([(s * .2, .68, .2), (s * .62, .5, .32), (s * .88, .16, .42)], [.12, .1, .1], g0, .05); Zt([(s * .88, .16, .42), (s * .78, .62, .55), (s * (hx + .2), hy, .56)], [.1, .15, .085], g0, .04)
        [Zt([(s * (.88 - .24 * t - .13), .2 + (hy - .2) * t, .5 + .06), (s * (.88 - .24 * t - .26), .24 + (hy - .2) * t, .5 + .1)], [.032, .005], '#d8cc98', .012, 2, skin=0, wet=.4) for t in (.25, .4, .55, .7, .85)]
        Zt([(s * (hx + .2), hy, .56), (s * (hx + .02), hy - .3, .68), (s * (hx - .02), hy - .62, .72), (s * (hx + .06), hy - .78, .7)], [.085, .07, .05, .008], g1, .03); Zb((s * (hx + .2), hy, .56), .1, g2, .03)
    for i in range(15): a = (i - 7) / 7 * 1.6; Zb((math.sin(a) * .235, .98 - .13 * math.cos(a), .1 + math.cos(a) * .25), .046, '#e8e0d0', .008, skin=0, wet=1)
    def head():
        Zb((0, .1, 0), (.42, .27, .26), g0, .08); Zt([(0, .02, .1), (0, -.2, .2), (0, -.4, .22)], [.24, .17, .09], g0, .06); Zb((0, .27, .1), (.2, .1, .14), g1, .06)
        for s in (-1, 1):
            e = (s * .43, .2, .1); er = (.255, .31, .26); rot = (0, 0, -s * 24)
            if m.name == 'blink': Zb(e, er, g2, .03, rot); Zt([(s * .64, .32, .2), (s * .46, .18, .37), (s * .26, .05, .32)], .016, DARK, .01, op='cut', skin=0)
            else:
                Zb(e, er, '#b8c070' if not m.mad else '#c08048', .02, rot, wet=1, skin=0); px, py = s * .43 + .02 + m.lx * .5 - s * .06, .16 + m.ly * .4; Zb((px, py, .36), (.05, .075, .08), '#0c0a08', .03, op='paint', wet=1, skin=0)
                [Zb((s * .43 + x, .2 + y, .34), (.03, .012, .1), '#8f9c50', .02, rot, op='paint', wet=1, skin=0) for x, y in ((.1, .14), (-.1, .16), (.12, -.1), (-.1, -.12), (0, .24))]
                sl = m.slant * .004; Zt([(s * .2, .33 - sl, .3), (s * .42, .46 - sl * .3, .28), (s * .66, .46 + sl * .6, .1)], [.05, .065, .04], g2, .03) if not m.love else Zt([(s * .24, .4, .28), (s * .44, .52, .22), (s * .64, .5, .08)], [.04, .05, .03], g2, .03)
            A = [(s * .09, .3, .22), (s * .2, .62, .3), (s * (.42 + .1 * m.love), .92, .28), (s * (.76 + .1 * m.love), 1.05 - .16 * m.mad, .2)]; Zt(A, [.026, .02, .015, .008], '#6a5a30', .01, 6, skin=0)
        [Zb((x, y, .34), .03, '#c8542a', .01, skin=0, wet=.9) for x, y in ((0, .21), (-.06, .14), (.06, .14))]
        o = .035 + .07 * m.open
        for s in (-1, 1): Zt([(s * .09, -.33, .28), (s * (.09 + o), -.44, .32), (s * (.02 + o * .5), -.56, .33)], [.055, .045, .01], '#8a6a34', .015, 4, skin=.2, wet=.4); Zt([(s * .13, -.28, .24), (s * (.24 + o), -.46, .3), (s * (.2 + o), -.64, .34)], [.028, .024, .014], g1, .012, 4, skin=.2)
        if m.open > .5: Zb((0, -.42, .3), (.05, .06, .08), DARK, .015, op='cut', skin=0)
    Zin((0, 1.68, .12), head, turn=9 + m.turn, nod=5, tilt=8 + m.tilt * 1.3, s=1.16)

@being('dionaea', skin=lumpy, knead=.6, flecks=('#a89a4c', '#7a4a48'), wash=.55, brush=.55, mottle=.3, rim=(1, .4, .6), rim2=(.5, 1, .4))
def _(m):                                              # a flytrap in a pot
    g0, g1, p0, p1 = '#6d8240', '#4c5f32', '#a03c4a', '#7c2030'; tc, tc2 = '#a8603c', '#8a4a2c'
    Zap(lambda x, y, z: np.maximum(np.hypot(x, z) - (.5 + .24 * (y + .3)), np.maximum(-.4 - y, y - .4)) * .95, (-.75, -.4, -.75), (.75, .4, .75), tc, .03, skin=.4); Zr((0, .4, 0), .68, .085, tc2, .03, (90, 0, 0), skin=.4); Zb((0, .42, 0), (.6, .1, .6), '#3a2a20', .03)
    q = random.Random(2)
    for i in range(12): a = q.uniform(0, 6.28); r = q.uniform(.1, .5); Zb((math.cos(a) * r, .5, math.sin(a) * r), q.uniform(.05, .1), '#4c382a' if i % 3 else '#8c8478', .02)
    def trap(o, seed, big=True):                        # hinge at the back, the jaws run toward the viewer
        q = random.Random(seed)
        for way in (1, -1):
            def jaw():
                Zap(lambda x, y, z: np.maximum(np.abs(np.sqrt((x / .7) ** 2 + (y / .42) ** 2 + (z / .74) ** 2) - 1) * .42 - .055, -y * way + .0), (-.75, -.46, -.78), (.75, .46, .78), g0, .03, M=Matrix.Identity(4)); Zap(lambda x, y, z: np.maximum(np.sqrt((x / .66) ** 2 + (y / .385) ** 2 + (z / .7) ** 2) - 1, -.02 - y * way) * .38, (-.7, -.44, -.74), (.7, .44, .74), p0, .05, op='paint', skin=.2, wet=.75)
                for i in range(13 if big else 9):
                    a = -1.75 + 3.5 * i / (12 if big else 8); x, z = math.sin(a) * .69, math.cos(a) * .73; Zt([(x, 0, z), (x * 1.12, -way * .13, z * 1.14), (x * 1.13, -way * .33 * (1 + q.uniform(-.15, .1)), z * 1.17)], [.05, .036, .006], '#d4d08c', .018, 3, skin=0, wet=.4)
                [Zt([(x, way * .3, z), (x * .96, way * .16, z + .02)], [.022, .007], p1, .012, 2, skin=0, wet=.8) for x, z in ((-.24, .3), (.22, .34), (0, .12))]
            Zin((0, 0, 0), lambda: Zin((0, 0, .7), jaw), nod=-way * o)
        Zb((0, 0, .02), (.3, .16, .16), g1, .08)
    o = {'idle': 25, 'idle2': 28, 'blink': 14, 'talk': 30, 'love': 29, 'mad': 31}[m.name]
    Zt([(.05, .4, -.1), (-.16, .8, -.4), (-.06, 1.3, -.62), (0, 1.75, -.45)], [.15, .12, .11, .13], g1, .05); Zt([(-.1, .62, -.3), (-.5, .74, -.2), (-.88, .69, .08)], [.07, .06, .055], g1, .05); Zt([(.05, .5, -.1), (.5, .66, -.14), (.88, .82, .06)], [.08, .065, .06], g1, .05)
    def leaf(a, l, h, z=0):
        u = np.array((math.sin(a), 0, math.cos(a))); P = [np.array((0, .45, 0)) + u * .25, u * l * .7 + (0, .45 + h, 0), u * l + (0, .4 + h * .3, 0)]; Zt(P, [.1, .16, .02], g0, .03, 5, flat=.5, skin=.6); Zt([p + (0, .01, .07) for p in P], .02, '#a8b860', .02, op='paint')
    leaf(-.72, .95, .1); leaf(.95, 1.1, .15); leaf(.38, .85, .1); leaf(-.18, .9, .14)
    Zin((-.9, .7, .12), lambda: trap(o * .7, 4, False), turn=-32, nod=-4, tilt=12 + m.tilt * 2, s=.3); Zin((.9, .84, .1), lambda: trap(o * .6 + 5, 5, False), turn=32, nod=-4, tilt=-18 - m.tilt * 2, s=.31)
    Zin((0, 1.87, -.49), lambda: trap(o, 1), turn=-9 + m.turn, nod=9 - 6 * m.mad, tilt=6 + m.tilt * 1.3, s=1.05)
    if m.love: [Zt([(x, y, z), (x, y + .13, z + .02)], .02, '#6a8a40', .01, skin=0) or [Zb((x + math.cos(a) * .06, y + .16 + math.sin(a) * .06, z + .03), .042, '#e8b8c4', .01, skin=0) for a in np.arange(5) * 1.257] and Zb((x, y + .16, z + .06), .035, '#e0b040', .01, skin=0) for x, y, z in ((-.5, .4, .5), (-.33, .37, .68), (.09, .37, .76), (.47, .36, .66))]

@being('obb', skin=rocky, knead=1, flecks=('#a87a50', '#5c6a5c'), wash=.7, brush=.6, mottle=.45, rim=(1, .35, .1), rim2=(.4, .5, .9))
def _(m):                                              # four and a half billion years old
    r0, r1, r2, lava, moss = '#8a817c', '#6e6662', '#a39a90', '#ff7a1c', '#5f7440'; q = random.Random(6); G = 1.9 if not m.love else 2.6
    Zb((0, .55, -.25), (.75, .6, .3), lava, .04, skin=0, wet=G)      # what is inside
    for x, y, z, a, b, c, rz, col in ((-.42, .3, .1, .42, .4, .4, 5, r0), (.4, .26, .12, .42, .42, .4, -7, r1), (-.02, .76, .06, .36, .22, .38, 3, r2), (-.98, .62, -.05, .34, .3, .36, 14, r1), (.98, .58, -.05, .33, .32, .36, -11, r0), (-.62, .84, -.1, .22, .16, .28, 24, r0), (.6, .84, -.12, .22, .17, .28, -20, r2), (-1.1, .1, .1, .26, .28, .3, 4, r2), (1.12, .06, .1, .26, .28, .3, -6, r1)): Zx((x, y, z), (a, b, c), col, .015, (q.uniform(-8, 8), q.uniform(-8, 8), rz), rnd=.09)
    Zb((-.95, .92, .0), (.3, .08, .3), moss, .06, (0, 0, 14)); Zb((.52, 1.0, .0), (.17, .05, .2), moss, .06, (0, 0, -20)); [Zb((x, y, .28), (.05, .12, .05), moss, .05) for x, y in ((-1.02, .8), (-.88, .82), (-.8, .86))]
    def head():
        Zb((0, .3, -.1), (.42, .5, .3), lava, .02, skin=0, wet=G); jaw = .02 + .11 * m.open
        Zx((-.27, .72, -.02), (.3, .27, .42), r0, .012, (4, 6, 8), rnd=.1); Zx((.29, .7, -.02), (.29, .29, .42), r1, .012, (0, -8, -6), rnd=.1)
        sl = m.slant * .5; Zx((-.24, .475 - .03 * m.mad, .33), (.26, .075, .15), r2, .012, (0, 0, 4 - sl), rnd=.05); Zx((.25, .475 - .03 * m.mad, .33), (.26, .075, .15), r0, .012, (0, 0, -4 + sl), rnd=.05)
        Zx((-.42, .2, .1), (.17, .21, .34), r1, .012, (0, 10, 4), rnd=.08); Zx((.43, .2, .1), (.17, .22, .34), r0, .012, (0, -10, -5), rnd=.08); Zx((0, .22, .32), (.1, .21, .2), r2, .012, (-12, 0, 3), rnd=.06)
        for s in (-1, 1):
            Zx((s * .24, .27, .24), (.17, .16, .1), DARK, .01, skin=0, rnd=.03)
            if m.name != 'blink': Zb((s * .225 + m.lx * .3, .315 + m.ly * .3, .365), (.088, .058 if not m.love else .075, .04), '#ffc040', .008, skin=0, wet=2.7)
            else: Zx((s * .235, .31, .37), (.13, .075, .05), r1, .01, rnd=.04)
        Zx((0, -.02, .24), (.34, .075, .27), r1, .012, (0, 0, -2), rnd=.05); Zx((.01, -.2 - jaw, .22), (.36, .13, .29), r0, .012, (3, 0, 2 + m.tilt * .3), rnd=.07)
        [Zx((x, -.095 - jaw * .3, .46), (.045, .05, .04), '#c4bca8', .008, (0, 0, x * 40), rnd=.02) for x in (-.2, -.07, .1, .22)]
        Zb((-.2, .98, .02), (.32, .07, .32), moss, .07, (0, 0, 8)); Zb((.35, .98, -.05), (.18, .05, .22), moss, .06); [Zb((x, y, .38), (.045, .11, .05), moss, .05) for x, y in ((-.42, .9), (-.3, .86), (-.14, .92))]
        # one daisy, recent
        Zt([(.2, .95, .1), (.26, 1.14, .12), (.22 + .04 * m.love, 1.32, .16)], .018, '#6a8a3c', .01, skin=0); f = np.array((.22 + .04 * m.love, 1.34, .19)); [Zb(f + (math.cos(a) * .075, math.sin(a) * .075, 0), (.05, .026, .02), '#ece6d4', .008, (0, 0, math.degrees(a)), skin=0) for a in np.arange(9) * 2 * math.pi / 9]; Zb(f + (0, 0, .02), .04, '#e0a830', .008, skin=0)
    Zin((0, 1.24, .1), head, turn=-8 + m.turn, nod=3, tilt=3 + m.tilt * .8, s=1.1)

@being('dale', skin=fur, knead=.4, wash=.55, brush=.85, mottle=.35, rim=(1, .55, .25), rim2=(.4, .55, 1))
def _(m):                                              # a werewolf in a flannel shirt
    f0, f1, f2, sh = '#665448', '#a89070', '#382c28', '#74302a'
    Zcloth([(.86, .5, .4), (.66, .96, .5), (.2, 1.08, .56), (-.4, 1.12, .6)], sh, folds=5, amp=.035, k=.06, skin=.08)
    def plaid(x, y, z, per=.3, w=.05): return lambda a: np.abs((a / per) % 1 - .5) * per
    band = lambda per, wd, ph, ax: (lambda x, y, z: np.maximum(np.maximum(np.abs((((x + .12 * z) if ax else (y + .1 * np.abs(x))) / per + ph) % 1 - .5) * per - wd, y - 1.0), -z - .2))
    for ax in (0, 1): Zap(band(.34, .055, .1, ax), (-1.3, -.2, -.3), (1.3, 1.0, .9), '#2c1a20', .03, op='paint', skin=.08)
    for ax in (0, 1): Zap(band(.34, .012, .6, ax), (-1.3, -.2, -.3), (1.3, 1.0, .9), '#c8a868', .02, op='paint', skin=.08)
    Zb((0, .62, .34), (.26, .36, .2), f1, .06); Zt([(0, .5, .52), (0, -.3, .62)], .02, '#200c10', .02, op='cut', skin=0); [Zb((.07, y, .62), .032, '#d8ccb0', .008, skin=0, wet=.5) for y in (.2, -.05)]
    for s in (-1, 1): Zp([(s * .1, .36), (s * .28, .92), (s * .56, .86), (s * .5, .42)], .035, sh, (0, 0, .3), k=.02, skin=.05, bow=lambda x, y: .28 - .3 * x * x - .1 * y); Zt([(s * .1, .36, .55), (s * .5, .42, .47), (s * .56, .86, .4)], .012, '#c8a868', .015, op='paint', skin=0)
    Zt([(0, .7, -.08), (0, 1.3, -.05)], [.36, .36], f0, .1)
    def head():
        Zb((0, .16, -.1), (.5, .46, .48), f0, .1); Zt([(0, .06, .12), (0, -.05, .44), (0, -.07, .66)], [.29, .2, .165], f1, .07, skin=.6); Zb((0, .02, .8), (.115, .085, .085), '#141012', .02, skin=0, wet=.95); o = m.open
        def jw(): Zt([(0, -.06, .0), (0, -.12, .28), (0, -.1, .48)], [.2, .145, .115], f1, .05, skin=.5); Zb((0, .0, .3), (.12, .05, .24), '#4a1018', .03, op='cut', skin=0, wet=.6); Zt([(0, -.02, .1), (0, .0, .34), (.02 if not m.love else .1, -.02 - .22 * m.love, .52 + .06 * m.love)], [.08, .08, .055], TONG, .02, skin=0, wet=.8, flat=.6); Zteeth([(-.09, .0, .3), (0, .02, .46), (.09, .0, .3)], 5, .07, way=1, r=.02)
        Zin((0, -.16, .1), jw, nod=6 + 20 * o + 4 * m.love)
        Zteeth([(-.15, -.18, .4), (-.12, -.2, .64), (0, -.21, .74), (.12, -.2, .64), (.15, -.18, .4)], 7, .075, r=.022) if o > .3 or m.love else None
        for s in (-1, 1):
            er = -.12 * m.mad + .03 * m.love; Zt([(s * .26, .46, -.1), (s * (.38 - er), .74, -.12), (s * (.44 - er * 2), 1.02 + er, -.14)], [.2, .15, .015], f0, .05, flat=.5); Zt([(s * .29, .52, .0), (s * (.385 - er), .8 + er * .5, -.05)], [.1, .035], '#a8706a', .03, skin=0)
            Zeye((s * .215, .2, .33), .125, '#e8a01c', f2, m, s, white='#c8b070', pupil=(.36, .36), ir=.8, fat=1.22, skin=.1); sl = m.slant * .004; Zt([(s * .05, .3 - sl, .36), (s * .2, .4 - sl * .4, .36), (s * .38, .4 + sl * .5, .2)], [.055, .075, .05], f2, .04, skin=.5)
            Zt([(s * .34, -.02, .04), (s * .52, -.18, -.05), (s * .6, -.36, -.1)], [.2, .16, .03], f0, .08); Zt([(s * .3, -.16, .08), (s * .4, -.32, .02), (s * .43, -.47, -.0)], [.15, .12, .02], f1, .06); [Zb((s * (.1 + .04 * i), -.06 - .03 * i, .7 - .06 * i), .011, DARK, .006, skin=0) for i in range(3)]
        [Zt([(x, .56, .12), (x * 1.3 + .03, .7, .16), (x * 1.6 + .1, .66 - abs(x) * .3, .28)], [.09, .07, .012], f2, .04) for x in (-.2, -.08, .04, .16)]      # a tuft
        Zt([(-.24, -.17, .3), (-.13, -.215, .6), (0, -.17, .79), (.13, -.215, .6), (.24, -.17, .3)], .02, '#1a0c0e', .015, op='cut', skin=0); Zt([(0, -.02, .86), (0, -.17, .82)], .014, '#1a0c0e', .012, op='cut', skin=0)
    Zin((0, 1.55, .12), head, turn=-10 + m.turn, nod=3, tilt=-5 + m.tilt, s=1.08)

@being('chester', skin=grain, wash=.65, brush=.7, mottle=.35, rim=(1, .6, .2), rim2=(.6, .35, 1))
def _(m):                                              # a mimic
    w0, w1, ir, au = '#8c5c34', '#6a4226', '#5e5c60', '#c8983c'; o = {'idle': 38, 'idle2': 41, 'blink': 30, 'talk': 54, 'love': 47, 'mad': 60}[m.name]
    Zx((0, .52, 0), (1.05, .56, .66), w0, .02, rnd=.07); Zx((0, 1.0, -.02), (.9, .3, .5), DARK, .03, op='cut', skin=0, rnd=.1)
    [Zt([(-1.05, y, .655), (1.05, y, .655)], .014, '#2a1810', .014, 2, op='cut') for y in (.3, .62)]
    for x in (-.72, .72): Zx((x, .5, .02), (.11, .575, .69), ir, .012, skin=.0, wet=.35, rnd=.03); [Zb((x, y, .71), .042, '#8a888c', .012, skin=0, wet=.5) for y in (.14, .5, .88)]
    Zx((0, 1.03, .635), (1.08, .065, .06), ir, .012, skin=0, wet=.35, rnd=.03); Zx((0, .02, .64), (1.08, .07, .06), ir, .012, skin=0, wet=.35, rnd=.03)
    Zt([(-1.0, .5, .1), (-1.22, .55, .2), (-1.25, .3, .34), (-1.1, .2, .4)], .045, ir, .015, skin=0, wet=.4); Zt([(1.0, .5, .1), (1.22, .55, .2), (1.25, .3, .34), (1.1, .2, .4)], .045, ir, .015, skin=0, wet=.4)
    q = random.Random(8); mouth = '#6a1c28'; Zb((0, .92, -.05), (.84, .16, .46), mouth, .04, skin=0, wet=.6)
    for i in range(18): Zb((q.uniform(-.8, .8), 1.03 + q.uniform(-.02, .04), q.uniform(-.42, .05)), (.1, .03, .1), au, .012, (q.uniform(-50, 50), 0, q.uniform(-40, 40)), skin=0, wet=.85)
    Zteeth([(-.95, 1.1, .54), (-.45, 1.1, .62), (.0, 1.1, .64), (.45, 1.1, .62), (.95, 1.1, .54)], 11, .21, way=1, r=.066, seed=5)
    def lid():
        Zap(lambda x, y, z: np.maximum(np.maximum(np.sqrt((y / .52) ** 2 + ((z - .66) / .68) ** 2) - 1, -y / .6), np.abs(x) - 1.05) * .52, (-1.07, 0, -.05), (1.07, .54, 1.36), w0, .03); Zap(lambda x, y, z: np.maximum(np.maximum(np.sqrt((y / .4) ** 2 + ((z - .66) / .55) ** 2) - 1, -y / .5 - .2), np.abs(x) - .92) * .42, (-.95, -.1, .1), (.95, .42, 1.24), mouth, .04, op='cut', skin=0, wet=.5)
        for x in (-.72, .72): Zap(lambda X, y, z, x=x: np.maximum(np.maximum(np.abs(np.sqrt((y / .53) ** 2 + ((z - .66) / .69) ** 2) - 1) * .5 - .035, -y), np.abs(X - x) - .11), (x - .12, 0, -.08), (x + .12, .6, 1.4), ir, .012, skin=0, wet=.35)
        Zx((0, .05, 1.32), (1.08, .065, .06), ir, .012, skin=0, wet=.35, rnd=.03)
        Zteeth([(-.95, .0, 1.2), (-.45, .0, 1.27), (.0, .0, 1.29), (.45, .0, 1.27), (.95, .0, 1.2)], 12, .22, way=-1, r=.066, seed=6)
    Zin((0, 1.13, -.66), lid, nod=-o, tilt=m.tilt * .5)
    # eyes in the dark of the lid
    for s in (-1, 1): y = 1.5 + .004 * o; Zt([(s * .3, 1.0, -.3), (s * .33, y - .1, -.12)], [.08, .1], mouth, .04, skin=0, wet=.6); Zeye((s * .34, y, .02), .19, '#c8a020', '#8a3440', m, s, white='#d8c890', pupil=(.16, .5), ir=.74, fat=1.2, skin=0, wet=.5)
    # the tongue, and the lock it wears like a nose ring
    T = [(0, 1.0, .1), (.06, 1.16, .5), (.12, 1.05, .82), (.18, .72, .93), (.14, .42, .9), (.24, .24 + .2 * m.love, .98)] if not m.mad else [(0, 1.0, .1), (-.05, 1.2, .5), (-.16, 1.2, .88), (-.3, .98, 1.02), (-.4, .92, 1.06), (-.52, 1.0, 1.06)]
    Zt(T, [.2, .2, .19, .17, .14, .06], '#b04a58', .03, 6, flat=.55, skin=0, wet=.85); Zt([(x, y, z + .1) for x, y, z in T[1:]], .018, '#7a2432', .02, 5, op='paint', skin=0, wet=.8)
    Zx((-.36, .72, .7), (.13, .17, .05), au, .015, skin=0, wet=.7, rnd=.03); Zb((-.36, .76, .75), (.035, .035, .05), DARK, .01, op='cut', skin=0); Zt([(-.36, .74, .75), (-.36, .64, .75)], .016, DARK, .01, op='cut', skin=0)

import guests, crowd, aliens
guests.enter(being); crowd.enter(being); aliens.enter(being)

@being('you', knead=.3, wash=.5, brush=.4, rim=(.4, .7, 1), rim2=(1, .5, .3))
def _(m):                                              # the human
    w0, w1, w2, au = '#d6d2c6', '#a8a498', '#6a6860', '#c87a2c'
    Zt([(-1.2, -.4, -.05), (-.9, .4, -.05), (0, .62, -.1), (.9, .4, -.05), (1.2, -.4, -.05)], [.36, .35, .4, .35, .36], w0, .1, skin=.7); Zb((0, .1, 0), (.86, .64, .52), w0, .12, skin=.7)
    for s in (-1, 1): Zt([(s * .62, .7, .2), (s * .6, .3, .5), (s * .52, -.3, .6)], .035, au, .02, skin=0); [Zt([(s * (.95 + .03 * i), .28 - .15 * i, .28), (s * (1.12 + .03 * i), .24 - .15 * i, .2)], .02, w1, .03, op='cut') for i in range(3)]
    Zx((0, .14, .53), (.3, .2, .07), w1, .02, rnd=.04, skin=.2); [Zb((x, .22, .61), .04, c, .01, skin=0, wet=w) for x, c, w in ((-.18, '#e03838', 1.8), (-.05, '#e8b030', 1.8), (.08, '#50d060', 1.8))]; [Zx((x, .07, .6), (.045, .03, .03), w2, .01, rnd=.012, skin=0) for x in (-.18, -.05, .08, .2)]
    # a heart shaped patch on the shoulder
    Zb((.7, .53, .27), (.12, .12, .06), '#e8e0d0', .015, (-20, 25, 0), skin=0); [Zb((.7 + dx, .55, .33), (.036, .036, .03), '#c02840', .01, skin=0) for dx in (-.03, .03)]; Zb((.7, .515, .335), (.036, .045, .025), '#c02840', .012, (0, 0, 45), skin=0)
    Zt([(-.5, .2, .52), (-.8, .5, .62), (-.86, .95, .5), (-.66, 1.2, .3)], .06, w2, .02, skin=0); [Zr((x, y, z), .06, .018, w1, .01, (80, 0, r), skin=0) for x, y, z, r in ((-.72, .4, .61, 40), (-.82, .6, .61, 20), (-.87, .8, .56, 0), (-.82, 1.02, .45, -20))]
    Zr((0, .86, 0), .52, .1, w1, .03, (86, 0, 0), skin=.3, wet=.3); Zr((0, .97, 0), .5, .06, au, .02, (86, 0, 0), skin=0, wet=.4)
    def head():
        Zb((0, 0, 0), (.8, .8, .76), w0, .03, skin=.6); Zb((0, .0, .3), (.66, .54, .52), '#101a28', .006, skin=0, wet=1); Zap(lambda x, y, z: np.hypot((np.hypot(x / .69, y / .57) - 1) * .62, z - .44 + .2 * (x / .69) ** 2) - .06, (-.8, -.7, .1), (.8, .7, .6), au, .012, skin=.1, wet=.3)
        [Zb((s * .8, 0, 0), (.1, .22, .22), w2, .03, skin=0) for s in (-1, 1)]; Zt([(.82, .15, 0), (.95, .55, -.05), (.96, .86, -.06)], [.03, .02, .016], w2, .01, skin=0); Zb((.96, .9, -.06), .05, '#e03838', .01, skin=0, wet=2)
        # what one can see of the eyes
        [Zb((s * .2, .04, .79), (.075, .03 if m.name == 'blink' else .1, .06), '#bfe8ff', .012, skin=0, wet=1.9) for s in (-1, 1)]
        Zt([(-.62, .5, .42), (0, .7, .5), (.62, .5, .42)], .03, w2, .02, op='cut')
    Zin((0, 1.72, .02), head, turn=8 + m.turn, nod=2, tilt=-4 + m.tilt)

SIZE = (312, 352)
if __name__ == '__main__':
    names = [w for w in WANT if w in WHO] or list(WHO); moods = [w for w in WANT if w in MOODS] or (['idle'] if DRAFT else MOODS); ss = 1 if DRAFT else 2
    for n in names:
        f, skin, rim, rim2, kw = WHO[n]; studio(*SIZE, ss, 24 if DRAFT else 36, rim, rim2)
        for k in moods:
            if n == 'you' and k not in ('idle', 'blink'): continue
            m = Mood(k); o = sculpt(lambda: f(m), skin, boil=m.boil, **kw); shoot(os.path.join(RAW, f'{n}_{k}.png')); drop(o)
    W_, H_ = SIZE; per = 5 if len(moods) == 1 else len(moods); cells = [(n, k) for n in names for k in moods if not (n == 'you' and k not in ('idle', 'blink'))]
    out = np.zeros((-(-len(cells) // per) * H_, per * W_, 3)); yy = np.linspace(0, 1, H_)[:, None, None]
    for i, (n, k) in enumerate(cells):
        a = shrink(load(os.path.join(RAW, f'{n}_{k}.png')), ss); y, x = i // per * H_, i % per * W_; bg = np.array([.16, .17, .22]) * (1 - .5 * yy); out[y:y + H_, x:x + W_] = a[..., :3] * a[..., 3:] + bg * (1 - a[..., 3:])
    store(os.path.join(OBJ, 'cast_' + (names[0] if len(names) == 1 else 'some' if len(names) < len(WHO) else 'all') + '.png'), out); print('SHEET OK')
