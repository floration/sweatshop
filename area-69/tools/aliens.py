# The fourth batch: twelve who are really from somewhere else (goochie: "too many monsters already, we need more aliens"), after the
# space puppets on goochie's sheets. Registered by cast.py, their profiles are in crowd_d.txt.
import math, random
import numpy as np
from mathutils import Vector
from clay import *
from guests import hand, gob, coin, unit, DARK, GOLD
from hands import paw, reach
from crowd import on, arm, brow, fitted

def bands(lo, hi, col, step, share=.5, lean=.15, wob=.05, **o):                    # stripes worked into whatever is there already
    Zap(lambda x, y, z: (np.abs(((y + lean * x + wob * np.sin(x * 4 + z * 3)) / step) % 1 - .5) - share / 2) * step, lo, hi, col, .03, op='paint', **o)
def gem(p, r, col, seed=1, n=16, k=.02, rot=(0, 0, 0), **o):                       # a cut stone
    q = np.random.default_rng(seed); i = np.arange(n) + .5; a = np.arccos(1 - 2 * i / n); b = i * 2.39996 + q.uniform(0, 6); V = np.stack([np.cos(b) * np.sin(a), np.cos(a), np.sin(b) * np.sin(a)], 1) + q.normal(0, .12, (n, 3)); V /= np.linalg.norm(V, axis=1, keepdims=True); R = q.uniform(.86, 1.0, n); r = np.array(r if np.ndim(r) else (r, r, r), float)
    def fn(x, y, z):
        d = np.full(x.shape, -9., np.float32)
        for v, w in zip(V, R): d = np.maximum(d, (x / r[0] * v[0] + y / r[1] * v[1] + z / r[2] * v[2]) - w)
        return d * r.min()
    Zap(fn, -r * 1.2, r * 1.2, col, k, M=At(*p) @ ZE(*rot), **o)
def spar(p, d, r, l, col, turn=0, k=.02, **o):                                     # a six sided crystal with a point, from p toward d
    M = At(*p) @ Vector((0, 1, 0)).rotation_difference(Vector(unit(d))).to_matrix().to_4x4() @ Rot(turn, 'Y')
    def fn(x, y, z):
        h = np.maximum(np.maximum(np.abs(x), np.abs(x * .5 + z * .866)), np.abs(x * .5 - z * .866)); return np.maximum(np.maximum(h - r, (h * 1.5 + y - l) * .55), -y)
    Zap(fn, (-r * 1.2, 0, -r * 1.2), (r * 1.2, l, r * 1.2), col, k, M=M, **o)

def enter(being_):
    being = fitted(being_)
    @being('oolo', fit=(-.04, .93), skin=lumpy, wash=.6, brush=.55, knead=.55, crack=.4, flecks=('#c88a3c', '#6a4a78'), rim=(1, .6, .2), rim2=(.5, .5, 1))
    def _(m):                                          # stamps your passport, then you
        p0, p1, y0, y1, lip = '#6a4c84', '#8a6aa0', '#c8943c', '#dab060', '#b87a3c'
        Zt([(.03, 1.7, 0), (.04, 1.2, 0), (-.03, .55, .02), (.05, -.35, .06)], [.52, .6, .8, .92], p0, .1); bands((-1.1, -.4, -1), (1.1, 1.42, 1), y0, .34, .46, .22)
        up = .14 * m.love + .1 * m.open - .04 * m.mad
        reach(-1, [(.62, .98, .1), (1.0, .6, .3), (.98, .82, .5)], [.17, .14, .11], y0, (-.05, 1, .1), (-.3, 0, 1), y1, 'show', 1.1, up, n=3, hold=lambda: Zin((.11, .485, .08), lambda: (Zx((0, 0, 0), (.16, .215, .017), '#7a2834', .008, rnd=.012, skin=.3), Zb((0, .06, .014), (.062, .062, .016), GOLD, .008, skin=.1, wet=.45), Zb((0, .06, .03), (.03, .03, .012), '#8a5a1c', .006, skin=0, wet=.5), [Zx((0, y, .017), (w, .009, .012), GOLD, .005, rnd=.004, op='paint', skin=0) for y, w in ((.165, .1), (-.045, .07))])))
        reach(1, [(.62, .92, .1), (1.04, .5, .24), (.86, .6, .5)], [.17, .14, .11], y0, (-.1, 0, 1), (-1, 0, 0), y1, 'grip', 1.05, n=3, grab=((.7, .8 + up * .4, .81), (0, .2, .11)))
        Zt([(.7, .62 + up * .4, .8), (.7, .98 + up * .4, .82)], [.05, .06], '#5a3424', .02, skin=.3); Zb((.7, 1.05 + up * .4, .82), (.08, .08, .08), '#7a4a30', .02, skin=.3); Zb((.7, .56 + up * .4, .8), (.17, .06, .13), '#5a3424', .02, skin=.3); Zb((.7, .5 + up * .4, .8), (.15, .03, .11), '#a82c34', .01, skin=0, wet=.4)
        coin((-.12, .72, .78), .13, mid='#2f7f8a')
        def head():
            Zb((0, 0, 0), (.62, .46, .54), p0, .12); Zb((0, -.16, .16), (.54, .26, .42), p1, .1)
            for x, y, x2, y2, r in ((-.32, .3, -.62, .72, .2), (.02, .4, .06, .98, .22), (.34, .3, .68, .66, .19)): Zt([(x, y, 0), ((x + x2) / 2 + .04, (y + y2) / 2, .06), (x2, y2 - .1, .08)], [.14, .095, .11], p0 if x else p1, .06); Zeye((x2, y2, .12), r, '#7a4a1c', y0, m, 1 if x2 > .1 else -1, white='#e4dabc', pupil=(.34, .34), ir=.55, fat=1.16, look=(-x2 * .15, 0), skin=.5)
            gob(m, -.16, .58, .36, lip, r=.055, gape=.14, deep=True); h = .028 + .14 * m.open; [Zx((x, -.16 + h * .8, .53 - abs(x) * .25), (.045, .055 + .02 * m.open, .035), '#e6dcb4', .01, (0, 0, x * 20), rnd=.02, skin=0, wet=.4) for x in (-.15, .02, .2)]
        Zin((.03, 1.7, .08), head, turn=6 + m.turn, nod=2, tilt=4 + m.tilt)

    @being('praxa', skin=lumpy, wash=.6, brush=.55, knead=.55, crack=.38, flecks=('#c07a4c', '#7aa08c'), rim=(1, .6, .3), rim2=(.3, .8, 1))
    def _(m):                                          # surrendered to everybody, beautifully
        g0, g1, g2, r0, r1, bd = '#4a7c78', '#74a094', '#2c5456', '#3a6a5c', '#a0803c', '#d07844'
        Zcloth([(1.02, .24, .22), (.84, .56, .36), (.4, .72, .46), (-.4, 1.02, .62)], r0, folds=9, amp=.08, k=.06, skin=.6); Zcloth([(1.0, .3, .28), (.84, .62, .42), (.66, .7, .48)], r1, folds=7, amp=.05, k=.02, seed=2, skin=.6)
        Zt([(0, .85, 0), (.05, 1.25, .04), (0, 1.6, .06)], [.17, .125, .15], g0, .05)
        [Zb((math.sin(a) * .46, .92 - .22 * math.cos(a), .12 + .42 * math.cos(a)), .085, bd, .015, skin=.3) for a in np.linspace(-1.5, 1.5, 11)]; [Zb((.02 * i, .58 - .17 * i, .58 + .03 * i), .1 - .012 * i, bd, .015, skin=.3) for i in range(3)]; Zb((0, .58, .66), .05, '#3a8a94', .01, skin=0, wet=.8)
        up = .12 * m.love + .1 * m.open + .04 * m.mad
        reach(-1, [(.52, .74, .06), (.96, .44, .2), (.98, .9, .42)], [.12, .085, .07], g0, (.04, 1, .08), (-.2, 0, 1), g1, 'flat', .95, up, fat=.88, long=1.15, tip=bd); reach(1, [(.52, .74, .06), (.96, .34, .2), (.9, .7, .42)], [.12, .085, .07], g0, (.06, 1, .08), (-.2, 0, 1), g1, 'open', .95, up, fat=.88, long=1.15, tip=bd)      # she surrenders
        def head():
            w = .16 * m.love - .12 * m.mad + .03 * m.open
            Zt([(-1.14, -.02 + w, -.02), (-.6, .1 + w * .4, .02), (0, .16, .02), (.6, .1 + w * .4, .02), (1.14, .04 + w, -.02)], [.03, .15, .27, .15, .03], g0, .08); Zt([(-1.0, .0 + w, .08), (-.5, .12 + w * .4, .16)], [.03, .06], g2, .05, op='cut'); Zt([(1.0, .05 + w, .08), (.5, .12 + w * .4, .16)], [.03, .06], g2, .05, op='cut')
            Zt([(0, .2, .02), (0, -.15, .12), (0, -.42, .2)], [.32, .27, .14], g0, .1); Zt([(0, .1, .3), (.0, -.08, .42), (0, -.16, .4)], [.05, .075, .06], g1, .06); [Zb((s * .04, -.15, .47), (.016, .022, .03), DARK, .01, op='cut', skin=0) for s in (-1, 1)]
            for s in (-1, 1): Zeye((s * .23, .22, .26), .185, '#d07428', g1, m, s, white='#e0d4ae', pupil=(.3, .3), ir=.62, fat=1.18, bias=-.18 if not (m.love or m.mad) else -.05, skin=.6)
            gob(m, -.31, .36, .15, g1, r=.032, gape=.07, back=.09)
            Zt([(0, .4, .06), (.02, .56, .02), (.1, .68, .0)], [.09, .06, .035], g0, .05); Zb((.12, .72, .0), .065, bd, .02, skin=.3)
        Zin((0, 1.92, .08), head, turn=-7 + m.turn, nod=3, tilt=-5 + m.tilt, s=1.1)

    @being('soll', fit=(-.04, .93), skin=lumpy, wash=.6, brush=.55, knead=.6, crack=.38, flecks=('#c89a4c', '#7a86a8'), rim=(1, .75, .3), rim2=(.4, .6, 1))
    def _(m):                                          # has been looking at you since you were light
        b0, b1, b2, y0, y1 = '#56708c', '#84969c', '#34486a', '#c89c48', '#deb870'
        Zcloth([(.42, .46, .4), (.2, .66, .5), (-.4, 1.12, .66)], '#3a4a80', folds=8, amp=.12, k=.08, skin=.7); [Zb((math.sin(i * 1.3 + m.boil) * .03, .3 + i * .155, 0), (.47 - .018 * i, .115, .42 - .015 * i), (b0, y0, b1)[i % 3], .02, (0, 0, 4 * (-1) ** i)) for i in range(7)]
        up = .16 * m.love + .1 * m.open + .04 * m.mad
        reach(-1, [(.36, .92, .05), (.72, .5, .22), (.86, .62, .46)], [.1, .075, .065], y0, (.6, .7, .3), (.1, -.3, 1), y1, 'et', 1.0, up); reach(1, [(.36, .9, .05), (.9, .52, .2), (.62, .36, .62)], [.1, .075, .065], y0, (-.92, .3, .05), (0, 0, -1), y1, 'rest', .95, up * .5)
        Zb((0, 1.36, .08), (.4, .19, .4), b1, .06)
        Zin((0, 1.35, 0), lambda: gob(m, 0, .47, .2, y0, r=.036, gape=.09, back=.1), turn=m.turn)
        def head():
            Zb((0, 0, 0), (.64, .55, .46), b0, .08); q = random.Random(6)
            for i in range(15):
                a = (i - 7) / 7 * 2.45; d = np.array((math.sin(a), math.cos(a), 0)); v = np.array((d[1], -d[0], 0)); L = q.uniform(.4, .56) * (1.12 if m.love else .82 if m.mad else 1); w = .08 if m.mad else .07 * (-1) ** i; b = d * (.56, .47, 0) + (0, 0, -.06); Zt([b, b + d * L * .33 + v * w, b + d * L * .66 - v * w, b + d * L + v * w * .8], [.08, .055, .045, .035], y0, .035, 4, skin=.4); Zb(b + d * L + v * w * .8, .05, '#c8603c', .02, skin=.3)
            Zeye((0, .02, .2), .37, '#8a5a24', b1, m, m.mad, white='#e6dcb8', pupil=(.24, .24), ir=.5, fat=1.14, skin=.6); [Zb((math.sin(a) * .53, .02 + math.cos(a) * .45, .24), .045, y0, .015, skin=.3) for a in np.arange(12) * .5236 + .26]
        Zin((0, 2.0, .06), head, turn=-5 + m.turn, nod=-2, tilt=-5 + m.tilt)

    @being('kerrax', fit=(-.02, .97), skin=lumpy, wash=.65, brush=.6, knead=.6, crack=.4, flecks=('#d8a04c', '#7a3a48'), rim=(1, .5, .2), rim2=(.4, .6, 1))
    def _(m):                                          # invaded in 1953. Nobody noticed
        o0, o1, o2, c0, c1, a0, a1 = '#c0703c', '#d89858', '#7a3c28', '#8a2c44', '#a84458', '#5a5648', '#7c7660'
        Zb((0, .3, 0), (.68, .78, .46), a0, .08); [Zt([(-.66, .5 - i * .24, .14), (0, .4 - i * .24, .5), (.66, .5 - i * .24, .14)], .085, a1 if i % 2 else a0, .02, skin=.7) for i in range(4)]
        Zt([(-.6, .92, .02), (0, .8, .36), (.6, .92, .02)], [.15, .13, .15], c0, .05, skin=.6); Zt([(-.6, 1.02, .02), (0, .9, .4), (.6, 1.02, .02)], .04, GOLD, .015, skin=.3, wet=.3)
        for s in (-1, 1): Zb((s * .74, .84, .02), (.28, .22, .28), a1, .02, (0, 0, -s * 20), skin=.7); [Zb((s * (.6 + .13 * i), .98 - .07 * i, .2 - .02 * i), .045, GOLD, .01, skin=0, wet=.6) for i in range(3)]
        for i, (x, y) in enumerate(((-.34, .62), (-.18, .56), (-.36, .4))): Zx((x, y + .08, .5 + .05 * (i == 1)), (.05, .06, .03), ('#38609a', '#a82a2a', '#3a7a4a')[i], .01, rnd=.015, skin=0); coin((x, y - .04, .52 + .05 * (i == 1)), .075)
        up = .12 * m.love + .1 * m.open + .12 * m.mad
        reach(-1, [(.8, .74, .04), (1.08, .3, .26), (.98, .6, .56)], [.17, .16, .13], o0, (0, 1, .1), (-.35, 0, 1), o0, 'fist', 1.4, up, n=3, palm=o1); reach(1, [(.8, .74, .04), (1.12, .36, .14), (.86, .48, .5)], [.17, .16, .13], o0, (-.5, -.15, .85), (-.1, -1, -.1), o0, 'fist', 1.3, up * .3, n=3)
        Zt([(0, .85, .0), (0, 1.25, .06)], [.24, .2], o2, .05)
        def head():
            f = 1 + .07 * m.love + .1 * m.mad + .03 * m.open - .05 * (m.name == 'blink'); N = 9; A = [(i - 4) / 4 * 1.42 for i in range(N)]; O = []
            for i, a in enumerate(A):
                O.append((math.sin(a) * 1.06 * f, -.02 + math.cos(a) * 1.0 * f))
                if i < N - 1: b = (a + A[i + 1]) / 2; O.append((math.sin(b) * .93 * f, -.02 + math.cos(b) * .88 * f))
            Zp([(-.3, -.2), *O, (.3, -.2)], .05, c0, (0, 0, -.16), k=.04, skin=.7, bow=lambda x, y: -.12 * (x * x + y * y)); Zt([(x, y, -.16 - .12 * (x * x + y * y)) for x, y in O], .05, o1, .03, 2, skin=.5)
            for i, a in enumerate(A): d = np.array((math.sin(a), math.cos(a), 0)); Zt([d * .3 + (0, 0, .02), d * .66 * f + (0, 0, -.09), d * 1.02 * f + (0, 0, -.2)], [.075, .05, .035], o1 if i % 2 else o0, .03, 3, skin=.5); Zb(d * .72 * f + (.06, .05, -.08), (.05, .05, .04), '#d8a04c', .02, op='paint')
            Zb((0, 0, 0), (.44, .4, .4), o0, .1); Zb((0, -.24, .1), (.36, .2, .32), o0, .08)
            for s in (-1, 1): Zeye((s * .22, .1, .28), .155, '#c08a20', o2, m, s, white='#e4d8b4', pupil=(.26, .34), ir=.58, fat=1.18, skin=.6); Zt([(s * .03, .13 - .04 * m.mad, .46), (s * .24, .29, .42), (s * .46, .34 + .05 * m.mad, .2)], [.05, .08, .04], o1, .03)
            Zt([(0, .16, .34), (0, .02, .56), (.0, -.12, .6), (0, -.21, .53)], [.08, .105, .08, .02], '#dab468', .03, skin=.3); [Zb((s * .06, .0, .61), (.018, .014, .03), DARK, .008, op='cut', skin=0) for s in (-1, 1)]
            gob(m, -.29, .42, .24, o0, 0 if m.mad else 6, r=.036, gape=.1, back=.12)
        Zin((0, 1.72, .1), head, turn=8 + m.turn, nod=4, tilt=5 + m.tilt, s=1.08)

    @being('umbo', skin=lumpy, wash=.6, brush=.55, knead=.55, crack=.36, flecks=('#b8803c', '#6a9a98'), rim=(1, .5, .3), rim2=(.3, .9, 1))
    def _(m):                                          # there is nobody inside. She IS the saucer
        t0, t1, t2, y0, r0 = '#44707c', '#74989a', '#284a5c', '#d0a848', '#b8483c'
        Zt([(0, 1.6, 0), (0, 1.0, .02), (0, .4, .04), (0, -.35, .08)], [.3, .32, .42, .66], t0, .08); C = lambda y: np.interp(y, (-.35, .4, 1, 1.6), (.74, .46, .34, .3))
        for i, (x, y, r) in enumerate(((.13, .93, .09), (-.14, .76, .1), (.1, .56, .12), (.36, .3, .1), (-.3, .32, .12), (.04, .14, .13))): z = C(y) * math.sqrt(max(.1, 1 - (x / C(y)) ** 2)) + .04; Zb((x, y, z), (r, r, .05), y0, .02, (0, x * 80, 0), skin=.4); Zb((x, y, z + .05), (r * .5, r * .5, .05), r0, .015, (0, x * 80, 0), op='paint', skin=.3); Zr((x, y, z + .04), r * .8, .028, y0, .012, (0, x * 80, 0), skin=.4)
        w = {'idle': 0, 'idle2': .05, 'blink': .02, 'talk': .08, 'love': .12, 'mad': -.1}[m.name]
        for s in (-1, 1):
            for j, (x1, y1, x2, y2, h) in enumerate(((.8, 1.3, 1.02, .86, 1), (.62, 1.1, .82, .42, -1))):
                z = .08 + j * .26; e = np.array((s * (x2 + w * (1 - 2 * j)), y2 + (.12 * m.love + .1 * m.open) * (1 - j) + .08 * (s > 0), z + .24)); P = [(s * .36, 1.72, .04), (s * x1, y1 + .12, z), (s * (x2 - .16), (y1 + y2) / 2, z + .1), e, e + (s * h * .06, -.15, .04), e + (s * h * .2, -.17, .06), e + (s * h * .25, -.04, .06)]; Zt(P, [.12, .11, .095, .08, .068, .055, .035], t1 if j else t0, .03, 5); [Zb(p, .12, r0, .08, op='paint') for p in P[4:]]; [Zb(np.array(P[k]) + (0, 0, .09), (.045, .045, .025), y0, .01) for k in (1, 2, 3)]
        def head():
            Zb((0, 0, 0), (1.12, .3, .86), t0, .05); Zb((0, .06, 0), (.86, .3, .68), t1, .05); Zb((0, .3, .02), (.6, .56, .54), t0, .06); Zr((0, -.01, 0), .98, .07, t2, .03, (90, 0, 0), sy=.78, skin=.6)
            for i in range(13): a = (i - 6) / 6 * 1.45; k = (i + {'idle': 0, 'idle2': 1, 'blink': 1, 'talk': 0, 'love': 0, 'mad': 0}[m.name]) % 2; Zb((math.sin(a) * 1.05, .0, math.cos(a) * .82), .062, '#e05030' if m.mad else '#f080a0' if m.love else '#e8b040', .012, skin=0, wet=1.0 + .8 * (k or m.love or m.mad))
            Zeye((0, .34, .28), .34, '#c8a020', t1, m, m.mad, white='#e0c860', pupil=(.3, .3), ir=.5, fat=1.14, skin=.6)
            for x, y in ((-.5, .52), (.5, .5), (-.3, .8), (.32, .78)): Zb((x, y, .1), .05, y0, .02, skin=.4)
            Zt([(0, .82, 0), (.03, 1.0, -.02), (-.02, 1.1, .0)], [.05, .03, .025], t2, .03); Zb((-.03, 1.13, 0), .06, '#e05030' if m.mad else '#e8b040', .01, skin=0, wet=1.7)
        Zin((0, 1.27, .0), lambda: gob(m, 0, .37, .17, t1, r=.038, gape=.08, back=.07), turn=m.turn)
        Zin((0, 1.76, -.06), head, turn=5 + m.turn, nod=-2, tilt=7 + m.tilt * 1.2, s=.93)

    @being('fen', fit=(-.02, .97), skin=lumpy, wash=.55, brush=.55, knead=.6, crack=.38, flecks=('#d8a44c', '#8a3a3c'), rim=(1, .5, .2), rim2=(.4, .9, .8))
    def _(m):                                          # yesterday, today, tomorrow and Tuesday
        y0, y1, y2, r0, r1 = '#c89c54', '#dcbc80', '#8a6434', '#a8403c', '#c4605c'
        Zt([(0, 1.35, 0), (.02, .85, .02), (0, .35, .06), (0, -.35, .1)], [.22, .3, .4, .62], y0, .08); q = random.Random(8)
        for i in range(9):                             # the hem, and it walks
            a = (i - 4) / 4 * 1.5; x, z = math.sin(a), math.cos(a); k = m.boil * .06 * (-1) ** i; Zt([(x * .2, .95, .05 + z * .22), (x * .38, .4, z * .38 + .04), (x * (.8 + .1 * (i % 2)), .0 + k, z * .56 + .05), (x * 1.2, .1 * (i % 2) - .06 + k, z * .66 + .08), (x * 1.36, .22 * (i % 2) + k, z * .62)], [.07, .11, .15, .1, .03], r0 if i % 2 else r1, .05, 5, skin=.7)
        for x, y, r in ((.02, .98, .075), (-.08, .72, .08), (.09, .5, .09), (-.05, .24, .09)): Zb((x, y, on((0, y, .0), (np.interp(y, (-.35, .35, .85, 1.35), (.7, .46, .36, .26)),) * 3, x, y) + .02), (r, r * .85, .05), r0, .02, skin=.5)
        up = .16 * m.love + .1 * m.open - .1 * m.mad
        reach(-1, [(.2, 1.12, .04), (.56, .66, .16), (.74, .72, .42)], [.1, .075, .06], y0, (.5, .2, .75), (0, .9, .1), y1, 'cup', 1.0, up, tip=r1, hold=lambda: (Zb((0, .24, .2), .135, '#d87a28', .012, skin=.5), Zb((.03, .24, .34), (.05, .025, .012), '#5a7a38', .006, (0, 40, 0), skin=0))); reach(1, [(.2, 1.12, .04), (.66, .84, .18), (.94, 1.06, .36)], [.1, .075, .06], y0, (.08, 1, .1), (-.3, 0, 1), y1, 'ok', 1.0, up, tip=r1)
        def head():
            Zt([(0, .36, -.04), (0, .0, .02), (0, -.34, .08)], [.26, .25, .19], y0, .08); Zt([(0, .2, .2), (0, .02, .34), (0, -.08, .34)], [.08, .1, .06], y1, .06); [Zb((s * .05, -.05, .41), (.02, .026, .03), DARK, .01, op='cut', skin=0) for s in (-1, 1)]
            for i, (x, y, r, c) in enumerate(((-.72, .42, .17, '#5a7a3a'), (-.3, .8, .19, '#7a4a20'), (.26, .84, .18, '#3a6a80'), (.72, .5, .17, '#8a3a5a'))): s = 1 if x > 0 else -1; lk = (0, 0) if m.love or m.mad else ((-.3, .05), (0, 0), (.24, .12), (.1, -.32))[i]; Zt([(x * .22, .34, -.02), (x * .72, .3 + (y - .3) * .4, .03), (x, y - .1, .06)], [.11, .07, .085], y0, .05); Zeye((x, y, .1), r, c, y2, m, s, white='#e6dcb8', pupil=(.32, .32), ir=.55, fat=1.16, look=lk, bias=(-.1, .05, .1, -.05)[i], skin=.5)
            for s in (-1, 1): Zt([(s * .2, .02, .06), (s * .36, -.06 + .06 * m.love, .06), (s * .42, -.2 + .1 * m.love, .06)], [.07, .05, .015], r1, .03)
            gob(m, -.24, .32, .15, r1, r=.032, gape=.08, back=.1)
        Zin((0, 1.76, .05), head, turn=-6 + m.turn, nod=2, tilt=5 + m.tilt)

    @being('tubb', fit=(0, .98), skin=lumpy, wash=.65, brush=.6, knead=.65, crack=.45, flecks=('#c07a48', '#8a98a0'), rim=(1, .55, .25), rim2=(.4, .6, 1))
    def _(m):                                          # moves planets. Lifts with the legs
        s0, s1, s2, k0, k1 = '#64767c', '#8c9a98', '#404e58', '#b8703c', '#d09050'; CC, RR = (0, 1.05, 0), (.92, .95, .66)
        Zb(CC, RR, s0, .12); Zb((0, .3, .05), (.62, .5, .5), s0, .12); up = .1 * m.love + .05 * m.open; q = random.Random(3)
        for s in (-1, 1):
            j = up * (2.6 if s < 0 else .3); Zb((s * .92, 1.36, -.02), (.38, .38, .38), s0, .1); Zt([(s * .98, 1.2, .02), (s * 1.12, .75, .18), (s * 1.0, .34 + j, .46)], [.27, .27, .28], s0, .08); p = np.array((s * .96, .26 + j, .56))
            Zb(p, (.29, .25, .24), s0, .06); [Zt([p + (s * (-.2 + .13 * i), .06, .16), p + (s * (-.22 + .14 * i), -.02, .27), p + (s * (-.2 + .13 * i), -.17, .23)], [.075, .08, .075], s1, .02, 3) for i in range(4)]; Zt([p + (-s * .22, .06, .08), p + (-s * .33, -.04, .2), p + (-s * .22, -.12, .3)], [.085, .08, .07], s1, .025, 3)
            for x, y, z, r in ((1.02, 1.52, .3, .13), (1.24, 1.16, .2, .1), (1.2, .8, .4, .11), (.8, 1.58, .3, .09), (1.02, .58 + j * .5, .66, .08)): Zb((s * x, y, z), r * q.uniform(.9, 1.15), k0 if q.random() < .5 else k1, .025)
        for x, y, r in ((-.52, 1.66, .12), (-.05, 1.82, .13), (.44, 1.64, .1), (.62, 1.22, .13), (-.68, 1.14, .1), (-.3, .52, .12), (.34, .46, .1), (.04, .3, .13), (-.44, .2, .08), (.02, 1.5, .08), (.56, .74, .09), (-.62, .76, .11)): Zb((x, y, on(CC, RR, x, y) - .01 if y > .55 else .5 + .02), (r, r, r * .7), k0 if q.random() < .5 else k1, .025)
        Zin((0, 1.04, 0), lambda: gob(m, 0, .72, .4, s1, 5, r=.065, gape=.13, up=True, deep=True), tilt=m.tilt * .5)
        for s, h, r in ((-1, 2.44, .2), (1, 2.58, .21)): t = m.tilt * .012; e = np.array((s * .34 - t, h - .08 * m.mad, .24)); Zt([(s * .26, 1.84, .05), (s * .27 - t * .4, 2.12, .16), e - (0, .12, .04)], [.14, .09, .11], s0, .05); Zeye(e, r, '#9a5a24', s1, m, s, white='#e4dabc', pupil=(.32, .32), ir=.54, fat=1.17, look=(-s * .12, -.1), skin=.6)
        Zt([(-.3, 1.98, .12), (-.34, 2.02, .14)], .13, k0, .03)

    @being('velm', fit=(-.02, .92), skin=lumpy, wash=.5, brush=.5, knead=.5, crack=.36, flecks=('#d0b060', '#8a5a78'), rim=(1, .5, .6), rim2=(.3, .9, 1))
    def _(m):                                          # sings in a color you haven't got
        g0, g1, g2, c0, c1, l0 = '#74a088', '#a4c0a0', '#3e6a64', '#983858', '#b85c70', '#3a7a84'
        for s in (-1, 1):                              # a cape like four petals
            for j, (x, y, z, c) in enumerate(((1.28, .9, -.3, c0), (1.24, .1, -.1, l0))): Zp([(s * .1, 1.0), (s * .6, 1.22 - .2 * j), (s * x, y), (s * (x - .14), y - .5), (s * .5, .1 - .3 * j)], .045, c, (0, -.02, z * .5), k=.05, skin=.7, bow=lambda x, y: .1 * np.sin(x * 7 + y * 3)); Zt([(s * .3, 1.06, -.05), (s * (x * .6), y + .1, z * .5 + .05), (s * (x - .06), y - .2, z * .5 + .06)], [.05, .045, .02], c1 if not j else g1, .03, 4)
        Zcloth([(.7, .26, .24), (.42, .4, .34), (-.4, .86, .56)], l0, folds=8, amp=.12, k=.06, seed=1, skin=.6); Zt([(0, 1.0, 0), (0, .6, .03)], [.24, .3], g0, .08); Zt([(-.44, 1.0, .08), (0, .84, .34), (.44, 1.0, .08)], [.1, .09, .1], c1, .03, skin=.7); [Zb((x, .82 + x * x * .7, .44 - x * x), .055, GOLD, .012, skin=0, wet=.6) for x in (-.26, -.13, 0, .13, .26)]
        g = .95 + .8 * m.open + .2 * m.love; b = .27 + .1 * m.open + .04 * m.love; Zt([(0, .92, 0), (.02, 1.4, .02), (0, 1.95, .02)], [.17, .13, .11], g0, .05); Zb((.01, 1.3, .1), (b, b * 1.15, b), ('#d8a850' if not m.mad else '#d86040') if not m.love else '#e07890', .05, skin=0, wet=g); [Zt([(math.sin(a) * b * .3, 1.3 + b * 1.12, .1 + b * .35), (math.sin(a) * b * 1.0, 1.3, .1 + math.cos(a) * b * 1.0), (math.sin(a) * b * .3, 1.3 - b * 1.12, .1 + b * .35)], .02, g0, .015, 5, skin=.3) for a in (-1.2, -.6, 0, .6, 1.2)]
        up = .14 * m.love + .16 * m.open
        reach(-1, [(.26, .9, .08), (.66, .5, .34), (.86, .72, .52)], [.085, .06, .05], g0, (.72, .62, .2), (-.3, .3, .9), g1, 'rest', .95, up, fat=.85, long=1.2, tip=c1); reach(1, [(.26, .9, .08), (.68, .36, .34), (.4, .42, .66)], [.085, .06, .05], g0, (-.62, .78, 0), (0, 0, -1), g1, 'flat', .9, up * .5, fat=.85, long=1.15, tip=c1)
        def head():
            Zb((0, .04, 0), (.32, .3, .3), g0, .08); Zt([(0, -.02, .12), (0, -.1, .34), (0, -.12, .42)], [.24, .17, .13], g1, .07); [Zb((s * .05, -.03, .53), (.016, .02, .03), DARK, .008, op='cut', skin=0) for s in (-1, 1)]
            for s in (-1, 1):
                Zin((s * .2, .12, .16), lambda s=s: Zeye((0, 0, 0), .165, '#8a3a6a', g2, m, s, white='#e2dcc0', pupil=(.3, .4), ir=.62, fat=1.18, bias=-.08, skin=.5), turn=s * 16); w = .1 * m.love - .1 * m.mad
                E = [(s * .14, .26, -.04), (s * .26, .5, -.02), (s * .54, .62 + w, .0), (s * .76, .52 + w * 1.6, .02)]; Zt(E, [.07, .05, .042, .035], g0, .03, 5); [Zb(p, .085, c1, .02, skin=.4) for p in ((s * .8, .46 + w * 1.6, .04), (s * .66, .74 + w, .02), (s * .38, .78, .0))]; Zt([(s * .5, .6 + w, 0), (s * .66, .74 + w, .02)], .032, g0, .02); Zt([(s * .3, .54, -.02), (s * .38, .78, 0)], .032, g0, .02)
            gob(m, -.17, .5, .13, c1, r=.028, gape=.08, back=.14)
        Zin((0, 2.08, .06), head, turn=14 + m.turn, nod=-2 - 6 * m.open, tilt=5 + m.tilt, s=1.0)

    @being('kevin', skin=lumpy, wash=.6, brush=.5, knead=.4, crack=.35, flecks=('#b0946c', '#8a8c94'), rim=(1, .6, .25), rim2=(.4, .7, 1))
    def _(m):                                          # a perfectly normal human, eleven of them
        w0, w1, o0, d0 = '#c4bca4', '#a49c88', '#c8682c', '#3c4048'
        def egg(c, r):
            def fn(x, y, z): X, Y, Z = x - c[0], y - c[1], z - c[2]; k_ = np.sqrt((X / r[0]) ** 2 + (Y / r[1]) ** 2 + (Z / r[2]) ** 2); return k_ * (k_ - 1) / np.maximum(np.sqrt((X / r[0] ** 2) ** 2 + (Y / r[1] ** 2) ** 2 + (Z / r[2] ** 2) ** 2), 1e-6)
            return fn
        hull, room, door = egg((0, 0, 0), (.86, .8, .72)), egg((0, 0, .05), (.76, .71, .64)), egg((0, .02, .62), (.7, .62, .5)); inside = lambda x, y, z: np.minimum(room(x, y, z), door(x, y, z)); L0, L1 = (-.9, -.85, -.76), (.9, .85, .76)
        def trim(): Zap(lambda x, y, z: -(inside(x, y, z) + .008), (-1.4, -1.3, -1.1), (1.4, 1.2, 1.2), None, .01, op='cut')
        def helm():
            Zap(lambda x, y, z: np.maximum(np.maximum(hull(x, y, z) + .035, inside(x, y, z)), -(inside(x, y, z) + .03)), L0, L1, d0, .006, skin=0); Zap(lambda x, y, z: np.maximum(hull(x, y, z), -inside(x, y, z)), L0, L1, w0, .012, skin=.4, wet=.3)
            Zr((0, .02, .36), .69, .055, o0, .02, sy=.9, skin=.3); Zr((0, -.72, 0), .5, .11, d0, .03, (88, 0, 0), sy=.85, skin=.4)
            Zb((-.86, .04, .0), (.1, .2, .2), o0, .03, skin=.3); Zt([(-.92, .16, 0), (-.98, .6, -.02), (-.94, .84, 0)], [.03, .022, .02], d0, .02, skin=0); Zb((-.94, .88, 0), .06, '#d84030', .01, skin=0, wet=1.6)
        q = random.Random(2)
        def one(c, c2, eyes, k, horn):
            def f():
                Zb((0, 0, 0), (.2, .2, .18), c, .03); Zb((0, -.16, -.02), (.17, .16, .15), c, .06); o = m.open if k != 2 else m.love * .5
                if eyes == 1: Zeye((0, .06, .13), .1, '#7a4a1c', c2, m, 1, white='#e6dcbc', pupil=(.36, .36), ir=.58, fat=1.18, bias=(k % 3 - 1) * .1, skin=.4)
                else: [Zeye((s * .085, .07, .12), .08, '#3a5a7a', c2, m, s, white='#e6dcbc', pupil=(.38, .38), ir=.6, fat=1.18, bias=(k % 3 - 1) * .1, look=((k % 3 - 1) * .2, 0), skin=.4) for s in (-1, 1)]
                b = .02 * m.love - .015 * m.mad; Zt([(-.07, -.075 + b, .16), (0, -.085 - b * .5, .19), (.07, -.075 + b, .16)], [.012, .016 + .035 * o, .012], DARK, .012, op='cut', skin=0)
                if horn: [Zt([(s * .08, .16, 0), (s * .13, .28, .02)], [.035, .025], c, .02) or Zb((s * .14, .31, .02), .035, c2, .01) for s in (-1, 1)]
            return f
        L = (((-.35, 1.62, .14), '#5a8a4c', '#3c6434', 2, 0, 1.3, -8), ((.35, 1.66, .15), '#b85a44', '#8a3c30', 1, 1, 1.3, 10), ((0, 1.6, .29), '#c89a3c', '#94682c', 2, 0, 1.25, 4), ((-.26, 2.03, .05), '#8a5a8c', '#603c64', 1, 1, 1.25, 12), ((.24, 2.09, .06), '#4a7c8a', '#305864', 2, 0, 1.25, -14))
        for k, (p, c, c2, e, h, z, t) in enumerate(L): Zin((p[0], p[1] + .04 * m.love * (k % 2) + .02 * m.open * (k % 3), p[2]), one(c, c2, e, k, h), tilt=t + m.tilt * (-1) ** k, turn=-t + m.turn, s=z)
        Zin((0, 1.86, 0), trim, turn=m.turn * .6, tilt=m.tilt * .6)
        Zb((0, .3, 0), (.8, .84, .54), w0, .1); [Zt([(-.7, y, .22), (0, y - .06, .56), (.7, y, .22)], .03, w1, .03, op='add', skin=.6) for y in (.02, .24)]; Zt([(-.62, .88, 0), (0, 1.0, -.04), (.62, .88, 0)], .24, w0, .08); Zx((0, .36, .56), (.32, .2, .1), d0, .02, (4, 0, 0), rnd=.05, skin=.3)
        for i, (x, y, c) in enumerate(((-.2, .44, '#d84030'), (-.06, .44, '#e0a030'), (.1, .44, '#50b060'))): Zb((x, y, .66), .045, c, .008, skin=0, wet=1.0 + .8 * ((i + (m.name == 'idle2')) % 3 == 0 or m.love))
        Zr((.18, .3, .64), .07, .022, w0, .01, skin=.2, wet=.5); Zt([(-.24, .28, .67), (.02, .28, .67)], .02, o0, .008, skin=0)
        up = .16 * m.love + .12 * m.open + .06 * m.mad
        for s in (-1, 1):                              # sleeve, orange cuff, glove: one after the other along the same line
            d = unit((-.02, 1, .1) if s < 0 else (-.5, .05, .85)); e = np.array([(-.95, .54 + up, .48), (.95, .32 + up * .3, .42)][s > 0]); Zt([(s * .72, .84, 0), (s * 1.06, .42, .16), e - d * .08, e], [.24, .21, .18, .165], w0, .07)
            Zr(e + d * .12, .125, .045, o0, .012, (-math.degrees(math.asin(d[1])), math.degrees(math.atan2(d[0], d[2])), 0), flat=1.25, skin=.3); paw(e + d * .23, d, (.25, 0, 1) if s < 0 else (-.85, 0, -.5), '#8c4a30', s, 1.15, 'vulcan' if s < 0 else 'thumb')
        Zin((0, 1.86, 0), helm, turn=m.turn * .6, tilt=m.tilt * .6)
        [Zt([(s * .17, 1.4, .36), (s * .18, 1.345, .46), (s * .185, 1.25, .475)], [.05, .055, .05], '#c89a3c', .012, skin=.4) for s in (-1, 1)]      # fingers over the edge
        Zin((.52, 1.02 + .03 * m.open, .44), one('#7a8c3c', '#54642a', 1, 5, 1), tilt=-18 - m.tilt, turn=8, s=.95)       # and one who wants to see

    @being('ixi', skin=lumpy, wash=.5, brush=.7, knead=.3, crack=.25, mottle=.2, flecks=('#b87ab0', '#5a9aa0'), rim=(1, .4, .8), rim2=(.3, 1, .9))
    def _(m):                                          # has been growing toward you, at a tenth of an inch a year
        v0, v1, v2, t0, t1, ma = '#7a5a94', '#a084b0', '#4e3868', '#4a8a90', '#80b4ac', '#6c5648'; o = dict(skin=.12, wet=.55)
        Zb((0, -.2, 0), (1.1, .34, .7), ma, .1); gem((0, .5, 0), (.56, .66, .44), v0, 3, 18, .03, **o); q = random.Random(7)
        for x, y, z, dx, dy, dz, r, l, c in ((-.5, .0, .3, -.6, 1, .3, .14, .62, t0), (.5, .0, .3, .5, 1, .35, .15, .6, v1), (-.75, -.05, .1, -1, .8, 0, .12, .62, v0), (.8, -.05, .1, 1, .9, .1, .12, .6, t1), (-.2, -.1, .5, -.25, 1, .5, .13, .46, v1), (.2, -.1, .52, .3, 1, .4, .1, .4, t0)): spar((x, y, z), (dx, dy, dz), r, l, c, q.uniform(0, 50), **o)
        for s in (-1, 1):
            for dx, dy, dz, r, l, c in ((.95, .75, -.1, .15, .62, v1), (.6, 1.1, -.2, .13, .62, v0), (1.1, .25, 0, .12, .5, t0)): spar((s * .4, .86, .0), (s * dx, dy, dz), r, l, c, 15, **o)
        up = .16 * m.love + .12 * m.open + .06 * m.mad                     # arms of separate stones: whatever holds them together, it isn't glue
        for s in (-1, 1):
            e = np.array((s * .98, .86 + up, .5) if s < 0 else (.92, .5 + up * .5, .58)); el = np.array((s * .94, .4, .24)); gem((s * .72, .62, .12), (.16, .2, .15), v0, 5, 14, **o); gem(el, (.15, .19, .15), v1, 6, 14, **o); gem((el + e) / 2 + (0, .02, .02), (.12, .15, .12), t0, 8, 12, **o); gem(e, (.16, .14, .12), v1, 9, 14, **o); d0 = 1 if s < 0 else .7
            for i in range(4): a = math.radians((-34, -10, 14, 38)[i]) - s * (.5 if s > 0 else 0); spar(e + (math.sin(a) * .12, math.cos(a) * .1, .03), (math.sin(a), math.cos(a), .15 + .3 * (s > 0)), .045, .3 - .03 * abs(i - 1.5), t1 if i % 2 else v1, 10, .015, **o)
            spar(e + (-s * .12, .0, .05), (-s * 1, .55, .3), .045, .22, t1, 10, .015, **o)
        gem((0, 1.2, .02), (.2, .2, .18), t0, 4, 14, **o); hot = '#e060a0' if m.love else '#e05a30' if m.mad else '#60c8c0'
        Zb((0, .56, .43), (.13, .17, .07), v2, .02, op='cut', skin=0); gem((0, .56, .4), (.09, .13, .07), hot, 2, 12, .01, skin=0, wet=1.3 + .5 * m.open + .5 * m.love)
        def head():
            gem((0, 0, 0), (.6, .54, .48), v0, 11, 20, .02, **o)
            for x, y, z, dx, dy, dz, r, l, c in ((0, .28, -.05, .05, 1, 0, .17, .74, v1), (-.24, .24, -.05, -.42, 1, 0, .14, .66, t0), (.26, .24, -.05, .5, 1, 0, .13, .54, v0), (-.42, .1, -.08, -1, .7, 0, .11, .5, v1), (.42, .1, -.08, 1, .62, 0, .11, .56, t1), (.1, .3, .1, .2, 1, .4, .09, .42, t1), (-.12, .3, .1, -.25, 1, .4, .08, .34, v1)): spar((x, y, z), (dx, dy, dz), r, l, c, 20, **o)
            for s in (-1, 1): Zb((s * .23, .06, .42), (.2, .18, .14), v2, .03, op='cut', skin=0); Zeye((s * .23, .06, .36), .165, '#2f8a88', v1, m, s, white='#ddd4cc', pupil=(.22, .4), ir=.6, fat=1.16, skin=.15)
            b = .07 * m.love - .06 * m.mad; h = .022 + .09 * m.open; Zt([(-.24, -.25 + b, .36), (-.08, -.28 - b * .2, .43), (.08, -.25 - b * .4, .43), (.24, -.27 + b, .36)], .05 + h, v1, .02, 1, **o); Zt([(-.24, -.25 + b, .43), (-.08, -.28 - b * .2, .5), (.08, -.25 - b * .4, .5), (.24, -.27 + b, .43)], h, '#241030', .012, 1, op='cut', skin=0); Zt([(-.24, -.25 + b, .36), (.24, -.27 + b, .36)], h * .7, hot, .01, 1, op='paint', skin=0, wet=1.2) if m.open > .2 else None
        Zin((0, 1.72, .08), head, turn=-8 + m.turn, nod=3, tilt=-6 + m.tilt)

    @being('skrit', skin=lumpy, wash=.6, brush=.55, knead=.6, crack=.4, flecks=('#c0904c', '#7a8a6c'), rim=(1, .55, .3), rim2=(.4, .8, 1))
    def _(m):                                          # the small one does the talking. The big one is Bob
        b0, b1, b2, k0, k1, k2, cl = '#8a7a54', '#b09c70', '#5c5038', '#a84c5c', '#c87878', '#6c2c3c', '#33607a'
        Zb((0, .2, -.15), (1.16, .82, .66), b0, .12); Zb((0, .82, -.1), (.8, .5, .55), b0, .12)
        def bob():
            Zb((0, .1, 0), (.66, .5, .5), b0, .1); Zb((0, -.2, .28), (.6, .32, .42), b1, .12); [Zb((s * .17, -.03, .7), (.05, .04, .08), DARK, .015, op='cut', skin=0) for s in (-1, 1)]
            for s in (-1, 1):
                Zeye((s * .4, .24, .4), .155, '#8a5a24', b2, m, s, white='#ddd0ac', pupil=(.4, .34), ir=.62, fat=1.2, bias=-.04, skin=.6); e = .16 * m.love - .06 * m.mad; Zt([(s * .56, .26, -.05), (s * .86, .18 + e, .0), (s * 1.08, -.08 + e * 2, .06)], [.13, .13, .05], b1, .06, flat=.6); Zt([(s * .3, -.34, .56), (s * .36, -.56, .6), (s * .3, -.72, .58)], [.05, .04, .015], b1, .03, skin=.4)
            c = .07 * m.love + .02; h = .012 + .05 * m.love; Zt([(-.44, -.24 + c, .46), (-.2, -.31, .66), (0, -.32, .7), (.2, -.31, .66), (.44, -.24 + c, .46)], [.012, h * 1.4, h * 1.6, h * 1.4, .012], DARK, .025, op='cut', skin=0); [Zb((x, y, z), r, b2, .02) for x, y, z, r in ((-.3, .44, .3, .06), (.26, .48, .28, .05), (.5, -.04, .4, .045))]
        Zin((0, .82, .42), bob, turn=-5, nod=4, tilt=-m.tilt * .5)
        Zcloth([(1.5, .4, .3), (1.32, .56, .42), (1.02, .66, .5)], cl, at=(0, -.02, .02), folds=9, amp=.05, k=.03, skin=.5); Zt([(-.6, 1.03, .16), (0, 1.0, .56), (.6, 1.03, .16)], .045, GOLD, .015, skin=.3, wet=.3); [Zt([(x, .98, .54 - x * x * .8), (x, .88, .57 - x * x * .8)], [.03, .045], GOLD, .01, skin=0, wet=.4) for x in (-.4, -.2, 0, .2, .4)]
        Zb((0, 1.5, .0), (.4, .16, .3), '#8c4a34', .04, skin=.4)
        Zt([(0, 1.5, .04), (0, 1.86, .06)], [.24, .16], k0, .05); [Zt([(-.2 + .03 * i, 1.56 + .08 * i, .22), (0, 1.53 + .08 * i, .28 - .03 * i), (.2 - .03 * i, 1.56 + .08 * i, .22)], .035, k2, .02, skin=.6) for i in range(3)]; up = .12 * m.love + .1 * m.open + .1 * m.mad
        for s in (-1, 1):                              # reins in one hand, the other makes the point
            if s > 0: h = np.array((.46, 1.5 + up * .3, .5)); Zt([(.16, 1.73, .1), (.48, 1.62, .24), h], [.07, .05, .045], k0, .03); paw(h, (-.2, .1, 1), (-.5, -.85, 0), k1, 1, .72, 'grip'); [Zt([h + (0, -.02, .06), (x, 1.2, .72), (x * 1.3, .98, .86)], .018, '#4a2c20', .01, 4, skin=0) for x in (.3, .42)]
            else: Zt([(-.16, 1.73, .1), (-.56, 1.56, .2), (-.78, 1.8 + up, .38)], [.07, .05, .045], k0, .03); paw((-.79, 1.87 + up, .39), (-.08, 1, .2), (.3, 0, 1), k1, -1, .85, 'claw')
        def head():
            Zb((0, .2, -.06), (.48, .36, .4), k1, .06); [Zt([(s * .05, .52, .1), (s * (.14 + .1 * i), .5 - .08 * i, .22 - .04 * i), (s * (.1 + .16 * i), .28, .3 - .08 * i), (s * (.24 + .1 * i), .16, .24 - .1 * i)], .055, k1, .02, 4, skin=.5) for s in (-1, 1) for i in range(3)]; Zb((0, -.1, .06), (.27, .25, .25), k0, .07)
            for s in (-1, 1): Zeye((s * .145, -.02, .24), .125, '#d0a030', k2, m, s, white='#e6dcbc', pupil=(.22, .3), ir=.58, fat=1.18, skin=.5); Zt([(s * .16, .46, .06), (s * .3, .74 - .05 * m.love, .08), (s * .46, .8 - .05 * m.love - .06 * m.mad, .12)], [.05, .032, .028], k0, .02); Zb((s * .48, .8 - .05 * m.love - .06 * m.mad, .12), .055, '#d0a848', .015, skin=.3)
            Zb((0, -.2, .16), (.2, .13, .16), k0, .05); gob(m, -.21 - .03 * m.love, .33, .12, k1, r=.028, gape=.045, back=.06, deep=m.love)
        Zin((0, 2.02, .1), head, turn=7 + m.turn, nod=2, tilt=6 + m.tilt, s=.98)

    @being('nozza', fit=(0, .98), skin=lumpy, wash=.6, brush=.55, knead=.6, crack=.42, flecks=('#c08a4c', '#7a98a0'), rim=(1, .5, .25), rim2=(.4, .6, 1))
    def _(m):                                          # she can smell where you were on Thursday
        b0, b1, b2, r0, r1, s0, s1 = '#5e8488', '#8aa694', '#3a5a68', '#a0423a', '#bc6048', '#404a8c', '#5a68a4'
        Zcloth([(.5, .82, .5), (.1, .96, .58), (-.4, 1.16, .68)], s0, folds=11, amp=.1, k=.06, skin=.6); Zb((.05, .78, -.05), (.76, .62, .52), r0, .1); [Zt([(-.66, .62 + i * .2, .1), (.0, .46 + i * .21, .5 - .04 * i), (.72, .72 + i * .17, .05)], [.1, .13, .1], r1 if i % 2 else r0, .05, skin=.7) for i in range(4)]
        for i in range(12): a = (i - 5.5) / 5.5 * 1.35; coin((.04 + math.sin(a) * .74, .56 - .2 * math.cos(a) + .1 * math.sin(a), .1 + .53 * math.cos(a)), .095, rot=(0, a * 50, 0), mid='#2f7f8a' if i % 3 == 0 else None)
        up = .12 * m.love + .1 * m.open + .05 * m.mad
        reach(-1, [(.62, .98, .05), (1.06, .66, .32), (.76, .3, .68)], [.17, .13, .095], b0, (.1, .15, .9), (0, 1, 0), b1, 'cup', 1.05, up * .4, n=3, tip=b2, hold=lambda: (Zt([(0, .24, .1), (0, .24, .36)], [.125, .125], '#9ab0a8', .02, 1, skin=.1, wet=.8), Zt([(0, .24, .4), (0, .24, .44)], .11, GOLD, .012, 1, skin=.2, wet=.5), Zb((0, .13, .24), (.07, .03, .06), '#d8ccac', .006, skin=.2))); reach(1, [(.7, 1.0, .02), (1.18, .68, .12), (.92, .36, .53)], [.19, .16, .11], b0, (-.85, -.15, .2), (0, .1, -1), b1, 'rest', 1.1, up * .2, n=3, tip=b2)
        Zt([(.05, 1.1, -.02), (.05, 1.5, .02)], [.36, .32], b0, .1)
        def head():
            Zb((0, .06, -.02), (.5, .48, .48), b0, .1); l = .3 * m.love; o = .1 * m.open; d = .08 * m.mad
            T = [(0, .0, .3), (-.06, -.1, .62), (-.16, -.4 + l * .5 + o, .84), (-.34 - l * .3, -.7 + l * 1.6 + o * 1.5, .84 + d), (-.56 - l * .3, -.77 + l * 2.6 + o * 2, .8 + d)]; Zt(T, [.33, .25, .185, .14, .125], b0, .1, 6); C = curve(T, 6); [Zr(C[i], np.interp(i, (4, 24), (.29, .125)), .022, b2, .03, (90 - 20 * i / 24 if i < 15 else 60, -40 * (i > 14), 0), op='paint') for i in range(6, 22, 3)]
            u = unit(C[-1] - C[-3]); Zr(np.array(T[-1]) + u * .1, .1, .045, b1, .025, (0, math.degrees(math.atan2(u[0], max(.05, u[2]))), 0), skin=.5); Zb(np.array(T[-1]) + u * .13, (.07, .07, .09), DARK, .02, op='cut', skin=0)
            for s in (-1, 1):
                Zeye((s * .3, .16, .3), .13, '#a87020', b1, m, s, white='#e4dabc', pupil=(.3, .3), ir=.6, fat=1.2, skin=.6); Zt([(s * .2, .42, .02), (s * .24, .66, .06)], [.1, .075], b0, .05); Zeye((s * .25, .82, .1), .15, '#7a4a1c', b1, m, s, white='#e4dabc', pupil=(.32, .32), ir=.56, fat=1.17, look=(-s * .1 - .1, 0), bias=.08, skin=.5); Zb((s * .47, .02, -.02), (.08, .16, .14), b1, .05, op='add')
            Zt([(.16, -.24, .3), (.3, -.24 + .04 * m.love, .24), (.42, -.14 + .1 * m.love - .06 * m.mad, .12)], [.05 + .05 * m.open, .05 + .05 * m.open, .03], b1, .04); Zt([(.13, -.24, .42), (.32, -.24 + .04 * m.love, .34), (.46, -.13 + .1 * m.love - .06 * m.mad, .18)], [.02 + .055 * m.open, .02 + .055 * m.open, .012], '#2a0c14', .015, op='cut', skin=0, wet=.3)
        Zin((.05, 1.82, .1), head, turn=-24 + m.turn, nod=2, tilt=3 + m.tilt, s=1.0)
