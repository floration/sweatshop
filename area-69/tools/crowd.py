# The third batch of singles: thirty more. Same kneaded clay as guests.py, everybody with a silhouette of their own.
# Registered by cast.py. The other fifteen are in crowd2.py.
import math, random
import numpy as np
from clay import *
from guests import hand, gob, coin, unit, DARK, GOLD
from hands import paw, reach

def on(C, R, x, y): return C[2] + R[2] * math.sqrt(max(.0, 1 - ((x - C[0]) / R[0]) ** 2 - ((y - C[1]) / R[1]) ** 2))      # how far out an egg is at x, y
def arm(s, P, r, col, d, hc, hs=1, up=0, k=.06, skin=1, **h):                       # a sleeve through P (right side; s mirrors it) and a hand at its end
    P = [(s * x, y + up * (i / (len(P) - 1)) ** 2, z) for i, (x, y, z) in enumerate(P)]; Zt(P, r, col, k, skin=skin); hand(np.array(P[-1]) + unit((s * d[0], d[1], d[2])) * .05, (s * d[0], d[1], d[2]), hc, -s, hs, **h)
def brow(m, x, y, z, w, col, r=.05, side=1):                                      # an eyebrow over the eye at x
    a = .05 * (not m.mad) + .04 * m.love - .06 * m.mad; b = -.02 + .08 * m.mad; Zt([(x - side * w, y + a, z), (x, y + .05, z + .03), (x + side * w, y + b, z - .1)], [r * .7, r, r * .6], col, .03)

def fitted(being):                                                             # fit = (y, scale): the whole sculpture, moved into the frame
    def reg(name, fit=None, **k):
        def add(f): being(name, **k)((lambda m: Zin((0, fit[0], 0), lambda: f(m), s=fit[1])) if fit else f); return f
        return add
    return reg

def enter(being_):
    being = fitted(being_)
    @being('muslin', skin=lumpy, wash=.55, brush=.45, knead=.5, flecks=('#c8b8d0', '#b8c4b0'), rim=(.6, .5, 1), rim2=(.4, 1, .9))
    def _(m):                                          # a ghost in the good sheet, the one with the flowers
        c0, c1, fl, lf = '#d8d2c8', '#b8aec0', '#a8485c', '#5c7a58'; up = .14 * m.love + .12 * m.open - .05 * m.mad
        Zb((0, 1.95, .02), (.6, .66, .56), c0, .1); Zcloth([(2.0, .56, .5), (1.45, .68, .52), (.7, .86, .6), (.1, 1.02, .66), (-.4, 1.1, .7)], c0, folds=8, amp=.1, k=.12, seed=1)
        for s in (-1, 1):
            h = up + (.2 if s > 0 else 0); Zt([(s * .45, 1.42, .05), (s * .82, 1.3 + h * .5, .3), (s * 1.0, 1.34 + h, .56), (s * 1.0, 1.14 + h, .72)], [.24, .19, .15, .1], c0, .1)
            for i, (x, l) in enumerate(((.62, .75), (.78, .85), (.93, .72), (1.05, .5))): Zt([(s * x, 1.28 + h * x * .8, .25 + .3 * (x - .6)), (s * (x + .03), 1.28 - l * .5 + h * .5, .3 + .3 * (x - .6)), (s * (x + .08 - .04 * (i % 2)), 1.28 - l, .28)], [.13, .1, .055], c0, .07)
        q = random.Random(6)
        for x, y, r in ((-.42, 1.02, .1), (.18, 1.12, .085), (.5, .72, .1), (-.12, .62, .1), (-.62, .42, .09), (.22, .26, .1), (.74, .3, .08), (-.3, .1, .09), (-.34, 2.36, .075), (.3, 2.42, .07), (.44, 1.42, .07), (-.92, 1.2, .07), (.96, 1.3, .07)):
            for i in range(5): a = i * 1.2566 + x * 9; Zb((x + math.cos(a) * r * .8, y + math.sin(a) * r * .8, .5), (r * .5, r * .5, .55), fl, .015, op='paint', skin=.6)
            Zb((x, y, .5), (r * .4, r * .4, .55), '#d8a83c', .012, op='paint', skin=.6); Zb((x + r * 1.7, y - r * .9, .5), (r * .75, r * .32, .55), lf, .015, (0, 0, -30), op='paint', skin=.6)
        def head():
            at = lambda x, y, d=0: (x, y, on((0, .03, -.03), (.6, .66, .56), x, y) + d)
            for s in (-1, 1):
                x, y = s * .225, .12; z = .5
                if m.name == 'blink' or m.love: b = .07 if m.love else -.05; Zt([at(x + u * .13, y + b * (1 - u * u) - .02, .01) for u in (-1, -.5, 0, .5, 1)], [.02, .032, .036, .032, .02], DARK, .015, op='cut', skin=0); continue
                Zb((x, y, z), (.135, .2 - .05 * m.mad, .14), DARK, .025, (0, 0, s * (14 * m.mad - 8)), op='cut', skin=0); Zb((x + m.lx * .4, y - .02 + m.ly * .4, z - .02), .062 if not m.love else .08, '#8fd8ff' if not m.mad else '#ff5a48', .01, skin=0, wet=2.6)
                if m.mad: Zt([at(s * .05, y + .08, .0), at(x, y + .17, .0), at(s * .4, y + .25, .0)], [.045, .06, .04], c0, .06)
            if m.love: Zt([at(u * .15, -.27 + .07 * u * u, .01) for u in (-1, -.5, 0, .5, 1)], [.02, .034, .04, .034, .02], DARK, .015, op='cut', skin=0); [Zb((e * .36, -.1, .4), (.1, .07, .12), '#d08a98', .05, op='paint') for e in (-1, 1)]
            else: Zb((0, -.24, .53), (.07 + .05 * m.open + .03 * m.mad, .045 + .13 * m.open, .13), DARK, .025, op='cut', skin=0)
        Zin((0, 1.92, .05), head, turn=-8 + m.turn, nod=2, tilt=-5 + m.tilt)
        # a moth hole, neatly patched
        Zp([(-.13, -.11), (.12, -.13), (.13, .11), (-.11, .12)], .02, '#8a9aa8', (-.3, 1.4, .5), (-4, -20, 8), k=.012, skin=.5); [Zt([(-.3 + x, 1.4 + y, .535 + x * .3), (-.3 + x * 1.35, 1.4 + y * 1.35, .52 + x * .4)], .011, '#5a2a34', .008, skin=0) for x, y in ((-.12, .05), (-.12, -.05), (.12, .04), (.12, -.06), (.04, .12), (-.05, .12), (.04, -.12), (-.05, -.12))]

    @being('orlo', skin=lumpy, wash=.65, brush=.55, knead=.6, flecks=('#8a7a9a', '#7a8a80'), rim=(1, .2, .2), rim2=(.4, .5, 1))
    def _(m):                                          # a count of the old school
        s0, s1, s2, k0, k1, rd = '#b4b0a4', '#8c8690', '#5a4c60', '#2c2632', '#3c3442', '#8a1c28'
        Zcloth([(1.02, .4, .3), (.82, .78, .42), (.3, .94, .5), (-.4, 1.02, .58)], k0, folds=7, amp=.05, k=.06, skin=.6)
        for s in (-1, 1):
            Zp([(s * .1, .62), (s * .34, .7), (s * .78, 1.12), (s * .86, 1.78), (s * .56, 1.6), (s * .34, 1.2)], .035, rd, (0, 0, -.2), k=.03, skin=.3, bow=lambda x, y: .4 - .5 * np.abs(x)); Zt([(s * .34, .74, .1), (s * .78, 1.14, -.17), (s * .87, 1.8, -.24), (s * .56, 1.6, -.08)], .04, k1, .02, skin=.4)
            Zt([(s * .1, .82, .4), (s * .3, .3, .56), (s * .34, -.3, .62)], .05, k1, .03, skin=.6)
        Zb((0, .5, .42), (.16, .42, .14), '#c8c0b0', .03, skin=.3); [Zb((0, y, .57), .035, DARK, .01, skin=0, wet=.7) for y in (.52, .3, .08)]; Zb((0, .8, .48), (.1, .08, .06), rd, .015, skin=0, wet=.9); [Zp([(s * .02, 0), (s * .2, .1), (s * .2, -.1)], .035, rd, (0, .8, .46), k=.02, skin=.3) for s in (-1, 1)]
        up = .06 * m.love + .1 * m.mad + .05 * m.open
        for s in (-1, 1): reach(s, [(.72, .72, .05), (1.02, .3, .24), (.31, .24, .72)], [.2, .18, .13], k0, (-.2, 1, .02), (-.8, 0, .5), s0, 'flat', .98, up, skin=.6, cuff='#c8c0b0', long=1.25, fat=.85, claw=s2)      # the fingertips meet, he is thinking about it
        Zt([(0, .7, 0), (0, 1.3, .04)], [.17, .15], s1, .06)
        def head():
            Zb((0, .32, -.06), (.45, .56, .5), s0, .1); Zb((0, -.08, .1), (.34, .38, .34), s0, .1); Zb((0, -.38, .2), (.13, .13, .13), s0, .08)
            for s in (-1, 1):
                e = .07 * m.love - .08 * m.mad; Zp([(s * .02, -.14), (s * .24, -.06), (s * .46, .42 + e), (s * .2, .26), (s * .02, .16)], .045, s0, (s * .36, .1, -.04), (0, s * 28, 0), k=.05, skin=.6); Zp([(s * .06, -.06), (s * .2, .0), (s * .37, .3 + e), (s * .18, .18), (s * .06, .1)], .03, '#a86a68', (s * .37, .1, .01), (0, s * 28, 0), k=.02, skin=0)
                Zb((s * .19, .12, .36), (.17, .16, .14), s2, .1, op='paint'); Zeye((s * .185, .12, .33), .12, '#a82818', s1, m, s, white='#d8ccb0', pupil=(.2, .2), ir=.46, fat=1.2, skin=.4); Zt([(s * .04, .24 - .05 * m.mad, .46), (s * .2, .33 - .02 * m.mad, .44), (s * .4, .26 + .06 * m.mad, .24)], [.06, .07, .035], s1, .04); Zt([(s * .3, -.04, .3), (s * .24, -.2, .33), (s * .16, -.3, .32)], [.03, .035, .02], s1, .05)
            Zt([(0, .2, .44), (0, .06, .56), (.0, -.08, .62), (0, -.13, .54)], [.055, .06, .06, .05], s0, .04); [Zb((s * .035, -.13, .6), (.018, .015, .03), DARK, .01, op='cut', skin=0) for s in (-1, 1)]
            gob(m, -.24, .43, .19, '#7a5a62', r=.028, gape=.09, back=.1); [Zt([(s * .035, -.22, .45), (s * .04, -.37, .47)], [.036, .008], '#e2d8b8', .01, skin=0, wet=.6) for s in (-1, 1)]
        Zin((0, 1.72, .12), head, turn=9 + m.turn, nod=5, tilt=4 + m.tilt, s=1.1)

    @being('nefer', skin=lumpy, wash=.65, brush=.6, knead=.6, flecks=('#a8854c', '#7a8a78'), rim=(1, .7, .3), rim2=(.3, .6, 1))
    def _(m):                                          # a queen, gift wrapped
        l0, l1, bl, tq, sk = '#c4b48c', '#a08c64', '#28487c', '#3c8c84', '#8a6a4a'
        Zb((0, .15, 0), (.68, .8, .44), l0, .1); Zt([(-.62, .74, -.02), (0, .86, -.04), (.62, .74, -.02)], [.22, .24, .22], l0, .08); Zt([(0, .8, 0), (0, 1.25, .04)], [.17, .15], l0, .05)
        [Zt([(-.7, y + .04, .12), (-.3, y, .4 + .03 * (i % 2)), (.25, y + .03, .42), (.7, y - .03, .1)], .055, (l0, l1)[i % 2], .012, 4, flat=.5) for i, y in enumerate((-.12, .0, .13, .25))]
        for i, (R, c) in enumerate(((.6, GOLD), (.52, bl), (.44, '#a8402c'), (.36, tq), (.28, GOLD))): Zt([(math.sin(a) * R * 1.05, .98 - math.cos(a) * R * .85, .2 + .3 * math.cos(a)) for a in np.linspace(-1.35, 1.35, 11)], .046, c, .012, 2, skin=.2, wet=.45)
        up = .05 * m.love + .05 * m.open
        for s in (-1, 1):                              # arms crossed, out of habit
            z = .5 if s > 0 else .62; P = [(s * .7, .7, .02), (s * .92, .3, .3), (s * .4, .3, z + .04), (-s * .14, .48 + up, z + .06)]; Zt(P, [.17, .15, .13, .1], l0, .05); C = curve(P, 6)
            for i in range(2, 17): d = unit(C[i + 1] - C[i - 1]); Zt([C[i] + (0, .1, .06), C[i] + (d * .03) + (0, 0, .125), C[i] + (0, -.1, .06)], .034, (l0, l1)[i % 2], .01, 3, skin=.8)
            paw((-s * .1, .47 + up, z + .1), (-s * .8, .6, 0), (0, 0, -1), sk, s, .95, 'flat', tip='#b8923c')
        def head():
            # the striped cloth first
            Zap(lambda x, y, z: np.maximum(np.sqrt((x / .62) ** 2 + ((y - .12) / .66) ** 2 + ((z + .06) / .56) ** 2) - 1, np.maximum((z - .2 - .3 * np.clip(y - .3, 0, 1) * 3), -y - .5)) * .5, (-.64, -.52, -.64), (.64, .8, .52), GOLD, .02, skin=.3, wet=.35)
            for s in (-1, 1): Zt([(s * .52, .1, .1), (s * .64, -.3, .12), (s * .58, -.72, .34), (s * .5, -1.0, .46)], [.13, .15, .14, .12], GOLD, .05, flat=.55, skin=.3, wet=.35)
            Zap(lambda x, y, z: np.maximum(np.abs(((y + .3 * np.abs(x)) / .15 + 20) % 1 - .5) * .15 - .036, np.maximum(np.minimum(-y - .02, .41 - np.abs(x)), np.maximum(-y - .8, np.where(y < -.35, np.abs(x) - .7, -1)))), (-.85, -1.15, -.7), (.85, .85, .7), bl, .016, op='paint', skin=.3, wet=.35)
            Zb((0, .06, 0), (.42, .5, .42), l0, .03); Zb((0, -.24, .1), (.3, .24, .3), l0, .06); q = random.Random(2)
            Zb((0, .06, .1), (.37, .3, .34), sk, .04, skin=.6); Zt([(0, .16, .42), (0, .02, .5), (0, -.04, .46)], [.045, .055, .05], sk, .03, skin=.6)
            for i, (y, t) in enumerate(((.46, 6), (.36, -9), (.27, 4), (-.13, -7), (-.38, 6), (-.47, -5))): Zr((0, y, .03), .4 * math.sqrt(max(.1, 1 - (y / .66) ** 2)), .052, (l0, l1)[i % 2], .012, (90 + q.uniform(-4, 4), 0, t), skin=.9)
            for s in (-1, 1): Zeye((s * .17, .09, .29), .125, '#2f8f86', '#5c3a26', m, s, white='#e0d6b8', pupil=(.3, .3), ir=.55, fat=1.17, skin=.5); Zt([(s * .02, .08, .44), (s * .17, -.02, .45), (s * .33, .04, .36), (s * .46, .02, .22)], .018, '#141018', .01, op='paint', skin=0); brow(m, s * .19, .21, .4, .14, l1, .045, s)
            gob(m, -.27, .42, .16, '#7a4438', 0, r=.03, gape=.09, back=.09)
            # the snake
            Zt([(-.44, .3, .24), (0, .42, .5), (.44, .3, .24)], .05, GOLD, .015, skin=.2, wet=.6); Zt([(0, .42, .5), (0, .58, .6), (0, .7, .52), (0, .82, .6), (0, .84, .7)], [.05, .05, .075, .05, .03], GOLD, .015, skin=.2, wet=.6); [Zb((s * .03, .85, .68), .014, '#a82020', .006, skin=0, wet=1) for s in (-1, 1)]
        Zin((0, 1.72, .08), head, turn=-9 + m.turn, nod=1, tilt=-3 + m.tilt)

    @being('hobb', skin=lumpy, wash=.6, brush=.6, knead=.5, flecks=('#c88a30', '#8a5a2c'), rim=(1, .55, .15), rim2=(.4, .5, 1))
    def _(m):                                          # he keeps the birds company
        p0, p1, sh, st, hat = '#b8622a', '#94481c', '#4a5a70', '#c8a858', '#4c3a2c'; glow = '#ffa830' if not m.mad else '#ff5a20'
        Zcloth([(.9, .5, .36), (.7, .8, .46), (.2, .86, .5), (-.4, .9, .56)], sh, folds=6, amp=.05, k=.06, skin=.6); q = random.Random(3)
        for x in (-.4, .4): Zt([(x, .95, .3), (x * 1.05, .5, .52), (x, -.3, .58)], .075, '#6e4a2c', .02, skin=.5); Zb((x * 1.04, .42, .59), .06, GOLD, .012, skin=0, wet=.6)
        Zp([(-.16, -.14), (.15, -.16), (.17, .13), (-.14, .15)], .025, '#8a3a34', (.02, .22, .53), (-6, 0, 6), k=.015, skin=.5)
        for i in range(22): a = (i - 10.5) / 10.5 * 1.6; Zt([(math.sin(a) * .22, .98, .05 + math.cos(a) * .16), (math.sin(a) * .42, .94 + q.uniform(-.03, .06), .08 + math.cos(a) * .34), (math.sin(a) * q.uniform(.52, .68), .76 + q.uniform(-.1, .08), .1 + math.cos(a) * .48)], [.035, .032, .01], (st, '#a88438')[i % 2], .008, 3, skin=.2)
        up = .12 * m.love + .1 * m.open
        for s in (-1, 1):
            e = np.array((s * 1.08, .82 + up + (.12 if s > 0 else 0), .3)); Zt([(s * .6, .74, 0), (s * .94, .6, .1), e], [.18, .17, .18], sh, .06, skin=.6); Zr(e + (s * .02, .06, .02), .12, .035, '#a88a5c', .015, (70, 0, -s * 14), skin=.3)
            for i in range(11): a = (i - 5) * .21; d = np.array((math.sin(a) + s * .12, math.cos(a), .25 * math.sin(i * 2.4))); Zt([e + (0, .04, 0), e + d * .2, e + d * q.uniform(.34, .46)], [.04, .03, .01], (st, '#a88438')[i % 2], .008, 3, skin=.2)
        def head():
            for i in range(10): a = i / 10 * 6.283 + .314; Zb((math.sin(a) * .3, 0, math.cos(a) * .26), (.32, .5, .3), p0 if i % 2 else '#c0702c', .022, (0, math.degrees(a), 0))
            Zb((0, 0, 0), (.5, .44, .44), p1, .02); o = m.open
            for s in (-1, 1):                          # the face is carved again for every feeling
                x = s * .23
                if m.name == 'blink': Zp([(x - .14, .085), (x, .035), (x + .14, .085), (x + .13, .125), (x, .085), (x - .13, .125)], .3, glow, (0, 0, .5), k=.014, rnd=.006, op='cut', skin=0, wet=1.9); continue
                E = [(-.15, -.08), (.15, -.08), (s * .02, .17)] if not m.love else [(-.15, -.03), (0, .1), (.15, -.03), (.09, -.02), (0, .02), (-.09, -.02)]
                if m.mad: E = [(-s * .15, -.05), (s * .15, -.05), (s * .16, .18)]
                Zp([(x + a, .12 + b) for a, b in E], .28, glow, (0, 0, .5), k=.02, op='cut', skin=0, wet=2.1); Zp([(x + a * 1.35, .12 + b * 1.35) for a, b in E], .2, '#d8a050', (0, 0, .5), k=.03, op='paint', skin=.3) if 0 else None
            Zp([(-.05, -.04), (.05, -.04), (0, .06)], .28, glow, (0, -.04, .5), k=.015, op='cut', skin=0, wet=2.1)
            c = .1 if m.love else -.1 if m.mad else .05; h = .045 + .1 * o; N = 8; top, bot = [], []
            for i in range(N + 1): u = i / N * 2 - 1; y = -.26 + c * (u * u * 1.5 - .4) ; t = .06 if i % 2 else 0; top.append((u * .36, y + h * (1 - u ** 4) + .012 - t * .7)); bot.append((u * .36, y - h * (1 - u ** 4) - .012 + (0 if i % 4 else t * .5)))
            Zp(top + bot[::-1], .3, glow, (0, 0, .5), k=.014, rnd=.006, op='cut', skin=0, wet=2.1)
            Zt([(0, .4, 0), (.03, .6, 0)], [.11, .07], '#5c6a34', .03)
            Zr((0, .43, -.02), .52, .16, hat, .05, (84, 0, 0), flat=.32, skin=.8); Zb((0, .44, -.02), (.5, .08, .48), hat, .06, skin=.8); Zt([(0, .42, -.02), (.02, .72, -.04), (.12, .98, -.1), (.3, 1.06, -.12)], [.38, .28, .15, .04], hat, .06); Zr((0, .55, -.03), .345, .045, '#8a3a34', .02, (88, 0, 0), sy=1, skin=.4)
        Zin((0, 1.55, .12), head, turn=7 + m.turn, nod=3, tilt=7 + m.tilt)
        def crow():                                    # it was supposed to be scared
            Zb((0, 0, 0), (.13, .19, .13), '#24222c', .04, (0, 0, -14)); Zb((.06, .2, .04), (.1, .1, .1), '#24222c', .03); Zt([(.13, .2, .1), (.28, .16, .16)], [.045, .008], '#8a7a4c', .012, skin=0, wet=.4); Zt([(-.06, -.1, -.02), (-.2, -.3, -.06)], [.08, .05], '#1c1a24', .03, flat=.5); Zb((.09, .23, .125), .022, '#e0c040', .006, skin=0, wet=1)
        Zin((-.95, 1.1, .1), crow, turn=-20 if not m.love else 20, s=1.05)

    @being('lumen', skin=lumpy, wash=.6, brush=.55, knead=.75, flecks=('#6a4a7a', '#3a7a7a'), rim=(.3, .8, 1), rim2=(1, .4, .7))
    def _(m):                                          # she only turns the light on for company
        b0, b1, b2, lip, fin = '#3c4668', '#5c6488', '#262c48', '#8c3450', '#7a4c74'; C, R = (0, 1.02, -.05), (1.0, .98, .84); Zb(C, R, b0, .1); Zb((0, .3, .05), (.86, .6, .78), b1, .16)
        op = .16 + .26 * m.open + .03 * m.love
        Zb((0, .78, .62), (.72, op + .1, .5), '#2c0c18', .05, op='cut', skin=0, wet=.5); c = .1 * m.love - .1 * m.mad
        top = [(-.78, .86 + c, .3), (-.45, .82 + op * .9, .66), (0, .84 + op, .8), (.45, .82 + op * .9, .66), (.78, .86 + c, .3)]; low = [(-.78, .82 + c, .32), (-.48, .74 - op, .74), (0, .68 - op, .9), (.48, .74 - op, .74), (.78, .82 + c, .32)]
        Zt(top, [.05, .075, .08, .075, .05], lip, .04, skin=.5, wet=.4); Zt(low, [.06, .1, .115, .1, .06], lip, .05, skin=.5, wet=.4); Zb((0, .6 - op * .5, .5), (.38, .1, .3), '#a84a5c', .04, skin=0, wet=.7)
        Zteeth([(x * .93, y + .04, z - .03) for x, y, z in low], 11, .34 + op * .3, way=1, r=.036, lean=.12, seed=3, jit=.45, col='#dcdcc0'); Zteeth([(x * .86, y, z - .05) for x, y, z in top], 9, .24, way=-1, r=.032, seed=8, jit=.4, col='#dcdcc0')
        for s in (-1, 1):
            x, y = s * .46, 1.5; z = on(C, R, x, y); Zb((x, y, z - .08), (.23, .21, .17), b1, .08); Zeye((x, y, z - .02), .15, '#d0b84a', b2, m, s, white='#c8d0c0', pupil=(.42, .42), ir=.7, fat=1.2, look=(-s * .1, 0), skin=.6)
            w = .06 * m.open + .1 * m.love - .06 * m.mad
            for i in range(5): a = math.radians(64 - i * 30); d = np.array((s * math.cos(a), math.sin(a) + w, .1)); b = np.array((s * .86, .8 - i * .05, .1)); Zt([b, b + d * .26, b + d * .44 + (0, -.03, .06)], [.07, .05, .014], fin, .045, flat=.7)
            Zt([(s * .7, .28, .48), (s * .95, .1, .6), (s * 1.08, .2 + w, .72)], [.13, .1, .05], fin, .05, flat=.6); [Zt([(s * .86, .16, .58), (s * (.98 + .06 * i), .28 - .13 * i + w, .74)], [.05, .02], fin, .03) for i in range(3)]
        for i in range(6): a = math.radians(-40 + i * 16); Zt([(math.sin(a) * .5 - .25, 1.86, -.25), (math.sin(a) * .72 - .3, 2.2 - abs(i - 2) * .05, -.34)], [.07, .02], fin, .06, flat=.6)
        gl = {'idle': 1.9, 'idle2': 2.0, 'blink': 1.4, 'talk': 2.2, 'love': 2.8, 'mad': 1.5}[m.name]; e = np.array((.5 + .04 * m.tilt / 3, 2.3 + .06 * m.love - .08 * m.mad, .62)); Zt([(0, 1.88, .1), (-.04, 2.3, .16), (.12, 2.62, .32), (.4, 2.62, .52), e], [.09, .06, .045, .035, .04], b1, .06); Zb(e, (.15, .17, .15), '#a8ffd8' if not m.mad else '#ff9a5a', .015, skin=0, wet=gl); [Zt([e + (0, -.12, 0), e + (x, -.3, .02), e + (x * 1.7, -.4, .05)], [.025, .016, .008], '#5cb8a0', .015, skin=0) for x in (-.07, 0, .08)]
        q = random.Random(5)
        for i in range(24): x, y = q.uniform(-.85, .85), q.uniform(1.15, 1.9); Zb((x, y, on(C, R, x, y)), q.uniform(.02, .045), b1 if i % 3 else '#7ad8c0', .02, skin=.3, wet=0 if i % 3 else 1.3) if (x * x + (y - 1) ** 2 < .8 and abs(abs(x) - .46) > .24) else None

    @being('amani', skin=lumpy, wash=.5, brush=.5, knead=.5, crack=.35, flecks=('#a87a5c', '#8a9a6c'), rim=(1, .4, .3), rim2=(.5, 1, .6))
    def _(m):                                          # do not lick, everybody asks
        c0, c1, s0, s1, s2 = '#a02c24', '#7c1e20', '#d0c2a0', '#b0a07c', '#8c7c5c'
        Zt([(0, 1.7, 0), (0, 1.1, .02), (0, .5, .0), (0, -.3, 0)], [.4, .43, .56, .8], s0, .08)
        q = random.Random(8); Zap(lambda x, y, z: np.maximum(np.abs(np.hypot(x / 1, z / .86) - .42 - .62 * (.86 - y) - .025 * np.sin(np.arctan2(z, x) * 14)) * .6 - .035, np.maximum(.42 - y + .05 * np.sin(np.arctan2(z, x) * 5), y - .9)), (-.95, .34, -.8), (.95, .92, .8), s1, .04)      # the skirt
        up = .14 * m.love + .08 * m.open - .04 * m.mad
        reach(-1, [(.46, .98, .1), (.86, .74, .24), (.94, .92, .52)], [.12, .1, .085], s0, (-.06, 1, .1), (-.3, 0, 1), s0, 'point', 1.0, up); reach(1, [(.46, .98, .1), (1.04, .86, .2), (.86, .64, .56)], [.12, .1, .085], s0, (-.9, -.1, .25), (0, .1, -1), s0, 'rest', .95, up * .2)
        def head():
            Zap(lambda x, y, z: np.maximum(np.sqrt((x / 1.18) ** 2 + (y / .8) ** 2 + (z / .98) ** 2) - 1, (-y - .02) / .8) * .8, (-1.2, -.1, -1.0), (1.2, .82, 1.0), c0, .05); Zr((0, .02, 0), 1.08, .1, c1, .06, (90, 0, 0), sy=.84)
            for i in range(44): a = i / 44 * 6.283; x, z = math.sin(a), math.cos(a) * .83; Zt([(x * .42, -.07, z * .42), (x * .98, -.03, z * .98)], .026, s1, .012, 1, skin=.4)
            for i in range(30):
                a, e = q.uniform(-1.6, 1.6), q.uniform(.12, 1.35); d = np.array((math.sin(a) * math.cos(e) * 1.18, math.sin(e) * .8, math.cos(a) * math.cos(e) * .98)); r = q.uniform(.05, .125); Zb(d, (r, r * .8, r), '#d8ccac', .02, (0, 0, q.uniform(-30, 30)))
        def face():
            for s in (-1, 1): Zeye((s * .175, .1, .32), .135, '#7a5a8a', s2, m, s, white='#e4dcc4', pupil=(.36, .36), ir=.6, fat=1.18, bias=-.05, skin=.6); Zb((s * .33, -.06, .3), (.09, .06, .08), '#b86a5c', .05, op='paint')
            Zb((0, -.0, .44), (.06, .05, .06), s0, .04); gob(m, -.18, .43, .18, '#a87a64', r=.032, gape=.09, back=.09)
        Zin((0, 1.42, .06), face, turn=-6 + m.turn, tilt=-3 + m.tilt)
        Zin((0, 1.86, -.02), head, turn=m.turn, nod=-5, tilt=-6 + m.tilt)
        for x, y, z, r, t in ((-.66, .3, .5, .17, 18), (-.42, .12, .74, .12, 8), (.62, .14, .6, .14, -20)):       # the children
            def kid(r=r): Zt([(0, -.3, 0), (0, .1, 0)], [r * .55, r * .4], s0, .03); Zb((0, .14, 0), (r, r * .72, r), c0, .03); [Zb((dx * r, .14 + dy * r, dz * r), r * .2, '#d8ccac', .01) for dx, dy, dz in ((-.4, .4, .75), (.3, .2, .9), (.1, .62, .5), (.65, .3, .6))]
            Zin((x, y, z), kid, tilt=t)

    @being('vax', skin=lumpy, wash=.6, brush=.5, knead=.35, flecks=('#a8a088', '#8a8a7c'), rim=(.3, 1, .5), rim2=(1, .6, .3))
    def _(m):                                          # it dialed you itself
        c0, c1, c2, k = '#b8ac8c', '#968a6c', '#5c564a', '#2a2c30'; g = '#58ff88' if not m.mad else '#ff5040' ; g = '#ff78b8' if m.love else g
        Zx((0, .28, -.02), (.72, .62, .42), c0, .04, rnd=.1, skin=.6); Zx((0, .46, .41), (.54, .26, .04), c1, .02, rnd=.03, skin=.5)
        for r in range(3): [Zx((x * .105 + .02 * r, .6 - r * .125, .47), (.043, .046, .045), ('#d0c6a8' if (x + r) % 5 else '#a04830'), .008, rnd=.02, skin=.2) for x in range(-4, 5)]
        for y in (.1, .0, -.1): Zx((-.28, y, .42), (.28, .018, .03), k, .012, op='cut', skin=0)
        [Zb((x, .02, .42), .05, c, .01, skin=0, wet=w) for x, c, w in ((.18, '#e04030', 1.7 if m.mad else .8), (.34, '#e0b030', 1.6), (.5, '#40c060', 1.6))]
        up = .12 * m.love + .14 * m.open + .06 * m.mad
        for s in (-1, 1):                              # hoses for arms, and a hand of three pegs
            P = [(s * .7, .62, 0), (s * .98, .5, .1), (s * 1.06, .5 + (.2 if s > 0 else -.1), .34), (s * .98, .72 + up + (.22 if s > 0 else -.1), .5)]; Zt(P, .095, c2, .03, 5, skin=.2); [Zb(p, (.115, .115, .115), c1, .012, skin=.3) for p in curve(P, 4)[1:]]; e = np.array(P[-1]); Zt([e, e + (0, .1, .02)], [.12, .13], c0, .02)
            for dx in (-.095, 0, .095): Zt([e + (dx, .12, .03), e + (dx * 1.8, .27, .06), e + (dx * 1.5, .4, .1)], [.045, .045, .04], c2 if dx else c1, .012, 3, skin=.2); Zb(e + (dx * 1.5, .4, .1), .047, '#a04830', .01, skin=.2)
        Zt([(0, .8, -.05), (0, 1.2, -.05)], .16, c2, .02, skin=.2); [Zr((0, y, -.05), .17, .035, k, .012, (90, 0, 0), skin=.2) for y in (.94, 1.02, 1.1)]
        def head():
            Zx((0, .1, -.1), (.84, .66, .5), c0, .04, rnd=.12, skin=.6); Zx((0, .1, -.58), (.6, .46, .2), c1, .06, rnd=.1, skin=.6); Zx((0, .17, .37), (.7, .5, .06), c1, .03, rnd=.05, skin=.5)
            Zb((0, .17, .42), (.6, .42, .16), '#0c1a14', .015, skin=0, wet=.95); [Zt([(-.56 * math.sqrt(1 - (y / .43) ** 2), .17 + y, .5), (0, .17 + y, .6), (.56 * math.sqrt(1 - (y / .43) ** 2), .17 + y, .5)], .006, '#1c3a2a', .006, 3, op='paint', skin=0, wet=.95) for y in np.arange(-.36, .37, .072)]
            [Zx((.4 + i * .11, -.45, .4), (.035, .035, .04), (c2, '#a04830', '#40c060')[i], .008, rnd=.015, skin=0, wet=(0, 0, 1.7)[i]) for i in range(3)]; Zx((-.42, -.45, .4), (.2, .035, .025), GOLD, .008, rnd=.01, skin=0, wet=.5)
            G = dict(skin=0, wet=2.2); a, b = m.lx * .6, m.ly * .6
            def px(x, y, w, h): Zx((x + a, .17 + y + b, .565 - .16 * x * x - .12 * y * y), (w, h, .03), g, .006, rnd=.01, **G)
            for s in (-1, 1):                          # a face, 40 columns wide
                x = s * .22
                if m.name == 'blink': px(x, .06, .1, .02)
                elif m.love: [px(x + dx * .05, .08 + dy * .05, .026, .026) for dx, dy in ((-2, 1), (-1, 1), (1, 1), (2, 1), (-2, 0), (-1, 0), (0, 0), (1, 0), (2, 0), (-1, -1), (0, -1), (1, -1), (0, -2), (-1, 2), (1, 2))]
                elif m.mad: px(x, .04, .055, .055); [px(x + s * (i - 1) * .07, .13 + i * .035, .04, .02) for i in range(4)]
                else: px(x, .07, .055, .1)
            if m.open > .5: px(0, -.2, .13, .07)
            elif m.love: [px(i * .055, -.2 + .02 * i * i * .45, .03, .02) for i in range(-3, 4)]
            elif m.mad: [px(i * .055, -.17 - (i % 2) * .045, .03, .02) for i in range(-3, 4)]
            else: px(0, -.19, .15, .02); px(.17, -.16, .02, .02)
            for s, h in ((-1, .55), (1, .4)): Zt([(s * .14, .74, -.1), (s * (.34 + .1 * m.love), .74 + h, -.12)], [.022, .016], c2, .01, skin=0, wet=.6); Zb((s * (.34 + .1 * m.love), .75 + h, -.12), .05, '#a04830', .01, skin=0, wet=.5)
            Zp([(-.13, -.12), (.12, -.13), (.13, .11), (-.12, .13)], .012, '#d8c040', (-.64, .58, .44), (0, -6, 9), k=.008, skin=.3); [Zt([(-.71, .62 - i * .06, .46), (-.58 - .03 * (i % 2), .635 - i * .06, .46)], .009, '#5a4a20', .006, 1, op='paint', skin=0) for i in range(3)]
        Zin((0, 1.72, .08), head, turn=10 + m.turn * 1.5, nod=3, tilt=-3 + m.tilt)

    @being('helix', skin=lumpy, wash=.5, brush=.45, knead=.5, crack=.35, flecks=('#a87a8a', '#8a9a6c'), rim=(1, .6, .4), rim2=(.5, .7, 1))
    def _(m):                                          # she will be fashionably late
        b0, b1, b2, h0, h1 = '#b08a74', '#c8a48c', '#8a6454', '#8a4a2c', '#c08a48'; o = dict(wet=.35)
        S = [(-.42 + math.cos(t) * r, 1.32 + math.sin(t) * r, -.42 + .28 * (1 - r / .72)) for t in np.linspace(-1.4, 15, 60) for r in [.72 * math.exp(-(t + 1.4) * .115)]]; RR = [.36 * math.exp(-(t + 1.4) * .115) for t in np.linspace(-1.4, 15, 60)]
        Zt([(x + 0, y, z) for x, y, z in S], RR, h0, .02, 1); [Zb(np.array(S[i]) + (0, 0, RR[i] * .4), (RR[i] * .5, RR[i] * .5, RR[i] * .7), h1, .06, op='paint') for i in range(0, 60)]; Zb((-.42, 1.32, -.5), (.75, .75, .25), h0, .05)
        Zt([(.5, -.35, .1), (.32, .25, .12), (.28, .85, .12), (.36, 1.4, .16), (.34, 1.7, .2)], [.62, .5, .38, .33, .34], b0, .08, **o); Zb((-.3, .1, .05), (.72, .5, .5), b0, .15, **o); Zt([(.34, -.3, .7), (.24, .3, .6), (.24, .85, .47), (.34, 1.3, .46)], [.34, .28, .2, .15], b1, .08, **o)
        [Zt([(.24 + .1 * y - .28, y, .52), (.25 + .06 * y, y - .05, .78 - .2 * y), (.24 + .1 * y + .3, y, .5)], .014, b2, .02, 4, op='cut', skin=.3) for y in (.0, .16, .32, .48, .64, .8)]
        for i in range(13): a = (i - 6) / 6 * 1.7; Zb((.33 + math.sin(a) * .37, 1.16 - .13 * math.cos(a), .16 + math.cos(a) * .36), .062 if i != 6 else .08, '#dcd4c4', .008, skin=0, wet=.85)
        up = .1 * m.love + .1 * m.open
        reach(1, [(.62, .86, .2), (.86, .6, .4), (.82, .98, .52)], [.11, .09, .075], b0, (.4, -.35, .6), (-.1, -.75, -.6), b1, 'limp', .9, up, tip='#a84a60'); reach(-1, [(-.02, .8, .4), (.46, .44, .56), (.42, .62, .7)], [.11, .09, .075], b0, (-.75, .65, .12), (.1, .1, -1), b1, 'rest', .85, up * .3, tip='#a84a60')
        def head():
            Zb((0, 0, 0), (.42, .36, .4), b0, .08, **o); Zb((0, -.14, .14), (.36, .24, .32), b1, .08, **o); t = m.tilt * .02
            for s, h in ((-1, .72), (1, .86)): e = (s * (.34 + .05 * m.love) - t, h, .2); Zt([(s * .16, .22, .08), (s * .2, .5, .16), (e[0], e[1] - .1, e[2] - .02)], [.13, .08, .09], b0, .05, **o); Zeye(e, .17, '#5a7a6a', '#8a5a6c', m, s, white='#e4dac4', pupil=(.24, .38), ir=.56, fat=1.17, skin=.5); [Zt([(e[0] + s * .06 * i, e[1] + .1 + .02 * i, e[2] + .13), (e[0] + s * (.09 * i + .02), e[1] + .22, e[2] + .2)], [.016, .005], '#2a1820', .008, 1, skin=0) for i in range(4)] if m.up > -.5 else None
            for s in (-1, 1): Zt([(s * .2, .02, .34), (s * .34, -.02, .5), (s * .42, .06 + .06 * m.love, .58)], [.055, .045, .05], b1, .04, **o)
            gob(m, -.17, .44, .2, '#9a4654', r=.036, gape=.08, back=.1)
        Zin((.36, 1.78, .22), head, turn=-10 + m.turn, nod=2, tilt=-4 + m.tilt, s=1.02)

    @being('aster', skin=fur, knead=.35, wash=.6, brush=.7, mottle=.35, rim=(1, .45, .2), rim2=(.4, .5, 1))
    def _(m):                                          # good with his hands, bad with directions
        f0, f1, f2, hn, yr = '#5c3c2c', '#7c5a40', '#38241e', '#c4b08a', '#a82c30'
        Zb((0, .3, -.05), (.9, .82, .56), f0, .1); Zt([(-.86, .72, -.05), (0, .98, -.12), (.86, .72, -.05)], [.36, .4, .36], f0, .12); [Zb((s * .34, .34, .34), (.38, .32, .22), f1, .12) for s in (-1, 1)]
        Zt([(-.6, 1.05, .22), (-.1, .5, .56), (.55, -.2, .56)], .06, '#8a6a3c', .02, skin=.2); Zr((0, .42, .6), .1, .03, GOLD, .012, (0, 0, 0), skin=0, wet=.7)
        up = .06 * m.love + .05 * m.open; reach(-1, [(1.0, .62, 0), (1.1, .12, .3), (.6, .1, .62)], [.27, .2, .15], f0, (-.48, .84, .24), (-.4, 0, .8), f1, 'pinch', 1.2, n=3, tip=f2)
        reach(1, [(1.0, .62, 0), (1.12, .14, .26), (.86, .3, .5)], [.27, .2, .15], f0, (-.45, .1, .85), (-.05, 1, 0), f1, 'cup', 1.25, up, n=3, tip=f2, grab=((.62, .68 + up, .8), (0, .22, .2))); Y = np.array((.62, .68 + up, .8)); Zb(Y, .19, yr, .02, skin=.2)
        for i in range(9): a = i * 40; Zr(Y, .178, .024, ('#c03c3c', yr)[i % 2], .006, (a * 1.3, a, a * .7), skin=0)
        Zt([Y + (.1, -.15, .05), (.44, .36, .92), (.2, .2, .9), (-.02, .3, .94), (-.16, .46, .95), (-.2, .3, .95)], .02, yr, .008, skin=0)
        def head():
            Zb((0, .16, -.08), (.5, .46, .44), f0, .1); Zt([(0, .08, .12), (0, -.16, .4), (0, -.26, .52)], [.36, .28, .25], f1, .08, skin=.6); Zb((0, -.26, .62), (.27, .19, .16), '#8a6458', .05, skin=.3, wet=.35)
            for s in (-1, 1): Zb((s * .13, -.22, .76), (.05, .045, .06), DARK, .02, (0, 0, -s * 25), op='cut', skin=0)
            Zr((0, -.38, .78), .1, .024, GOLD, .008, (-14, 0, 0), skin=0, wet=.85)
            def jw(): Zt([(0, 0, 0), (0, -.02, .34)], [.2, .16], f1, .05, skin=.6); Zb((0, .1, .2), (.14, .06, .2), '#4a1018', .03, op='cut', skin=0, wet=.5); [Zb((x, .08, .34), (.03, .05, .025), '#dcd2b0', .008, skin=0, wet=.4) for x in (-.09, -.03, .03, .09)]
            Zin((0, -.44 - .1 * m.open, .28), jw, nod=4 + 34 * m.open)
            b = .05 if m.love else -.05 if m.mad else 0; Zt([(-.24, -.38 + b, .52), (0, -.42, .72), (.24, -.38 + b, .52)], .018, '#2a1210', .015, op='cut', skin=0)
            for s in (-1, 1):
                e = .06 * m.love - .1 * m.mad; Zt([(s * .4, .3, -.1), (s * .78, .36, -.08), (s * 1.0, .6, .02), (s * .98, .92, .12)], [.15, .13, .09, .012], hn, .04, skin=.3, wet=.3); [Zr((s * (.52 + .09 * i), .33 + .015 * i, -.09), .137 - .012 * i, .018, '#8a7450', .012, (0, 86, 0), skin=.2) for i in range(4)]; Zb((s * 1.0, .86, .1), (.1, .12, .1), '#4a3a30', .08, op='paint', skin=.2)
                Zt([(s * .42, .12, -.02), (s * .66, .02 + e, .06), (s * .84, -.1 + e * 1.8, .1)], [.1, .12, .03], f0, .04, flat=.55); Zt([(s * .5, .09, .06), (s * .74, -.03 + e, .12)], [.05, .04], '#a07060', .02, flat=.5, skin=0)
                Zeye((s * .25, .13, .31), .13, '#b0641c', f2, m, s, white='#e0d2b0', pupil=(.4, .26), ir=.66, fat=1.2, look=(-s * .05, 0), skin=.2); brow(m, s * .26, .3, .4, .16, f2, .055, s)
            q = random.Random(5); [Zt([(x, .5, .12), (x * 1.1, .6 - .04 * i % .1, .3), (x * 1.2, .47 + q.uniform(-.04, .04), .4), (x * 1.25 + .03, .48, .44)], [.09, .1, .07, .03], f2, .03) for i, x in enumerate((-.24, -.12, 0, .12, .24))]
        Zin((0, 1.66, .16), head, turn=-8 + m.turn, nod=4, tilt=-4 + m.tilt, s=1.12)

    @being('hulda', skin=fur, knead=.3, wash=.55, brush=.6, mottle=.25, flecks=('#a8b8c8', '#8a98a8'), rim=(.4, .7, 1), rim2=(1, .6, .4))
    def _(m):                                          # she runs warm
        f0, f1, sk, sk1, sc = '#c8ccca', '#98a4ac', '#5a7488', '#7690a0', '#9c3a34'
        Zb((0, .5, -.08), (1.02, 1.0, .66), f0, .12); Zb((0, 1.7, -.1), (.72, .82, .6), f0, .16); q = random.Random(7)
        for i in range(26): a = q.uniform(-1.4, 1.4); y = q.uniform(.0, 1.0); w = 1.02 * math.sqrt(max(.1, 1 - ((y - .5) / 1.0) ** 2)); Zt([(math.sin(a) * w * .95, y + .1, math.cos(a) * .6 - .08), (math.sin(a) * w * 1.05, y - .1, math.cos(a) * .68 - .06), (math.sin(a) * w * 1.04, y - .28, math.cos(a) * .7 - .04)], [.1, .09, .015], f0 if i % 3 else f1, .05)
        up = .22 * m.love + .1 * m.open - .05 * m.mad
        reach(-1, [(.88, .98, 0), (1.08, .5, .3), (.88, .56, .7)], [.28, .24, .17], f0, (.06, 1, .12), (-.2, 0, 1), sk, 'open', 1.2, up * .25, n=3, claw='#38424c', palm=sk1); reach(1, [(.88, .98, 0), (1.12, .44, .2), (.98, .5, .5)], [.28, .24, .16], f0, (-.3, .05, 1), (-1, 0, .1), sk, 'cup', 1.1, n=3, claw='#38424c', grab=((.72, .66 + up * .3, .84), (0, .22, .19)))
        c = np.array((.72, .66 + up * .3, .84)); Zt([c + (0, -.13, 0), c + (0, .13, 0)], [.13, .15], '#3c6a6c', .02, skin=.3, wet=.5); Zb(c + (0, .16, 0), (.12, .06, .12), '#4a2414', .015, op='cut', skin=0, wet=.9); Zr(c + (-.19, 0, 0), .08, .025, '#3c6a6c', .015, skin=.2, wet=.5); [Zb(c + (dx, .15, dz), (.045, .035, .045), '#e0d8d0', .01, skin=.2) for dx, dz in ((-.03, .03), (.05, -.01))]
        for s in (-1, 1):  [Zt([(s * (1.0 + .05 * i), .46 - .02 * i, .3 + .1 * i), (s * (1.04 + .04 * i), .12, .34 + .1 * i)], [.1, .02], f0, .05) for i in range(3)]
        def head():
            Zb((0, .0, .22), (.47, .5, .36), sk, .08, skin=.25); Zb((0, -.2, .4), (.36, .24, .24), sk1, .08, skin=.25)
            for i in range(60): a = i / 59 * 5.0 - 2.5 + q.uniform(-.04, .04); w = q.uniform(.9, 1.2); x, y = math.sin(a), math.cos(a); Zt([(x * .43 * w, y * .47 * w, .4 - .1 * abs(w - 1)), (x * .56 * w, y * .58 * w, .42), (x * .7 * w + .03 * math.sin(i * 2.1), y * .7 * w - .09, .3)], [.055, .06, .008], f0 if i % 3 else f1, .025, 3, skin=.4)
            for s in (-1, 1):
                Zeye((s * .18, .12, .45), .115, '#3c7ab0', '#46606e', m, s, white='#e0dcd0', pupil=(.34, .34), ir=.6, fat=1.2, skin=.2); brow(m, s * .2, .27, .56, .16, f0, .065, s); Zt([(s * .4, .66, -.05), (s * .56, .86, 0), (s * .52, 1.04, .1)], [.1, .07, .012], '#6c5c4c', .03, skin=.3)
                Zb((s * .3, -.06, .5), (.1, .07, .08), '#a8707c', .05, op='paint', skin=.2)
            Zb((0, .02, .62), (.1, .075, .08), '#38505e', .04, skin=.2, wet=.4); [Zb((s * .045, .0, .69), (.022, .018, .03), DARK, .01, op='cut', skin=0) for s in (-1, 1)]
            gob(m, -.25, .62, .28, '#46606e', r=.04, gape=.1, deep=m.name in ('talk', 'love', 'mad')); [Zt([(s * .17, -.29, .6 + .05 * m.open), (s * .19, -.13 + .04 * m.open, .67 + .07 * m.open)], [.045, .012], '#e0dac0', .012, skin=0, wet=.5) for s in (-1, 1)]
        Zin((0, 1.75, .1), head, turn=7 + m.turn, nod=3, tilt=5 + m.tilt)
        Zr((0, 1.13, .06), .56, .15, sc, .03, (80, 0, 0), sy=.82, skin=.5); [Zr((0, 1.13 + d, .06), .7 - abs(d) * .5, .022, '#d0b080', .012, (80, 0, 0), sy=.82, skin=.2) for d in (-.07, .06)]; Zt([(.3, 1.02, .58), (.38, .7, .72), (.34, .3, .76)], [.13, .14, .14], sc, .03, flat=.45, skin=.5); [Zt([(.22, y, .79), (.36, y - .01, .81), (.49, y, .78)], .022, '#d0b080', .01, op='paint', skin=.2) for y in (.72, .62, .42, .32)]; [Zt([(.22 + i * .06, .2, .76), (.21 + i * .065, .06, .78)], .025, sc, .01, 1, skin=.2) for i in range(5)]

    @being('wick', fit=(-.02, .95), skin=lumpy, wash=.4, brush=.3, knead=.25, flecks=('#d8b868', '#c8a07c'), rim=(1, .6, .2), rim2=(.6, .5, 1))
    def _(m):                                          # burning at one end only
        w0, w1, br = '#d8c898', '#c0a86c', '#a87a34'; o = dict(wet=.45); q = random.Random(12)
        Zt([(0, 1.95, 0), (0, 1.2, 0), (0, .3, 0)], [.5, .54, .6], w0, .08, **o); Zb((0, .18, 0), (.9, .2, .72), w0, .12, **o); Zb((0, 2.36, 0), (.36, .1, .34), w1, .06, op='cut', **o); Zr((0, 2.36, 0), .42, .08, w0, .06, (90, 0, 0), **o)
        for i in range(15):                            # drips, each with its own idea
            a = i / 15 * 6.283 + q.uniform(-.13, .13); l = q.uniform(.25, 1.5); r = q.uniform(.07, .125); x, z = math.sin(a), math.cos(a)
            if abs(x) < .72 and z > 0: l = min(l, .16 + .16 * (i % 2) + .3 * abs(x))
            Zt([(x * .4, 2.36, z * .4), (x * .47, 2.3, z * .47), (x * .475, 2.3 - l * .6, z * .475), (x * (.49 + l * .03), 2.3 - l, z * (.49 + l * .03))], [r, r, r * .75, r * 1.15], w0, .07, 3, **o)
        for i in range(12): a = (i - 5.5) / 5.5 * 1.5; Zt([(math.sin(a) * .62, .5, math.cos(a) * .56), (math.sin(a) * .8, .2, math.cos(a) * .7), (math.sin(a) * .92, .1, math.cos(a) * .8)], [.06, .1, .11], w0, .06, 3, **o)
        Zb((0, .0, 0), (1.12, .14, .92), br, .02, skin=.4, wet=.5); Zr((0, .06, 0), 1.08, .06, GOLD, .02, (90, 0, 0), sy=.84, skin=.3, wet=.6); Zr((1.16, .12, .0), .16, .045, GOLD, .02, (0, 0, 0), skin=.2, wet=.6)
        up = .14 * m.love + .1 * m.open + .1 * m.mad
        reach(-1, [(.5, 1.12, .1), (.74, .74, .28), (.8, .92, .46)], [.12, .09, .08], w0, (.62, .6, .3), (-.3, .3, .9), w0, 'rest', .95, up, tip=w1); reach(1, [(.5, 1.12, .1), (1.04, .92, .16), (.82, .62, .52)], [.12, .09, .08], w0, (-.8, -.25, .3), (0, .1, -1), w0, 'rest', .95, up * .3, tip=w1)
        f = {'idle': 1, 'idle2': 1.05, 'blink': .8, 'talk': 1.12, 'love': 1.3, 'mad': 1.4}[m.name]; ly = .05 * m.turn / 3; Zt([(0, 2.3, 0), (.02, 2.46, 0)], .025, '#2a1a14', .01, skin=0); fl = '#ff9a28' if not m.mad else '#ff4a18'; fl = '#ff7a6a' if m.love else fl
        F = [(0, 2.42, 0), (.03, 2.5, 0), (.01 + ly, 2.42 + .22 * f, 0), (.05 + ly, 2.42 + .4 * f, 0)]; Zt(F, [.06, .12 * f, .09 * f, .008], fl, .02, skin=0, wet=2.3); Zt([(0, 2.44, .08), (.02, 2.52, .11 * f), (.02 + ly, 2.42 + .2 * f, .06)], [.03, .055, .01], '#fff0a0', .02, skin=0, wet=2.8)
        def face():
            for s in (-1, 1): Zeye((s * .19, .1, .42), .135, '#6a4a2a', w1, m, s, white='#e8e0c8', pupil=(.36, .36), ir=.6, fat=1.18, bias=-.04, skin=.5, wet=.3); brow(m, s * .2, .27, .53, .14, w1, .042, s)
            Zt([(0, .06, .5), (.0, -.06, .6), (0, -.12, .56)], [.04, .06, .05], w0, .04, **o); gob(m, -.24, .55, .2, '#b88a50', r=.036, gape=.1, back=.1)
            Zt([(.27, -.0, .52), (.3, -.18, .52), (.29, -.3, .53)], [.02, .028, .04], w0, .03, **o)
        Zin((0, 1.68, .02), face, turn=-8 + m.turn, tilt=-4 + m.tilt)

    @being('nimba', skin=lumpy, wash=.55, brush=.5, knead=.3, flecks=('#8a9ab8', '#b0a0b0'), rim=(1, .8, .4), rim2=(.4, .6, 1))
    def _(m):                                          # partly cloudy, mostly her
        c0, c1, c2 = ('#8c94a4', '#a8aebc', '#646c80') if not m.mad else ('#5c6274', '#747a8c', '#3e4456'); q = random.Random(4)
        if m.love: c0, c1, c2 = '#a89ca8', '#c4b4bc', '#7a7088'
        Zb((0, 1.55, 0), (.72, .62, .5), c0, .15)
        for x, y, z, r in ((-.68, 1.3, .05, .34), (.7, 1.28, .0, .36), (-.4, 1.08, .24, .33), (.08, 1.0, .3, .35), (.48, 1.05, .2, .3), (-.62, 1.86, -.08, .35), (-.14, 2.14, -.05, .4), (.36, 2.06, -.02, .37), (.72, 1.74, -.1, .3), (-.98, 1.5, -.06, .2), (1.02, 1.48, -.1, .19), (.12, 2.44, -.12, .24), (-.44, 2.34, -.12, .2)): Zb((x, y, z), (r, r * .92, r * .9), c1 if y > 1.4 else c0, .07)
        for x, y, z, r in ((-.86, 1.1, .1, .2), (-.24, .82, .3, .2), (.32, .8, .28, .21), (.86, 1.02, .1, .2)): Zb((x, y, z), r, c2, .08)
        up = .16 * m.love + .14 * m.open + .12 * m.mad
        for s in (-1, 1): P = [(s * .84, 1.24, .1), (s * 1.02, .94, .3), (s * 1.06, 1.1 + up + (.1 if s > 0 else 0), .48 + .12 * (s < 0))]; Zt(P, [.17, .14, .12], c0, .05); [Zb(p, .15 - .01 * i, c1, .05) for i, p in enumerate(P)]; paw(np.array(P[-1]) + (-.08 * (s > 0), .06, .04), *(((-.3, .45, .7), (-.1, -.9, .3)) if s > 0 else ((.42, .9, .05), (.4, -.2, -.9))), c1, s, 1.0, 'limp' if s > 0 else 'flat')
        n = 0
        for x in (-.78, -.52, -.26, .0, .26, .52, .78):      # rain on wires, the old way
            for k in range(2): y = .62 - .42 * k - q.uniform(0, .22) - (.1 if n % 2 else 0); n += 1; z = .2 + q.uniform(-.1, .2); Zt([(x, y + .13, z), (x, y, z)], [.008, .055], '#5a86b8', .02, 2, skin=0, wet=.9)
        if m.mad or m.open > .5 or not m.love:
            w = 2.6 if m.mad else 1.7; Zp([(.02, .5), (.2, .5), (.08, .2), (.2, .2), (-.1, -.26), (-.02, .06), (-.13, .06)], .045, '#ffd040', (.62, .42, .42), (0, -10, -6), k=.012, skin=0, wet=w); (Zp([(.02, .45), (.18, .45), (.08, .16), (.18, .16), (-.08, -.26), (-.02, .04), (-.12, .04)], .045, '#ffd040', (-.6, .42, .42), (0, 10, 8), k=.012, skin=0, wet=w) if m.mad else None)
        def face():
            for s in (-1, 1): Zeye((s * .23, .06, .34), .16, '#4a7ab0', c2, m, s, white='#e4e2dc', pupil=(.32, .32), ir=.58, fat=1.18, bias=-.02, skin=.5); brow(m, s * .25, .27, .46, .17, c2, .055, s); Zb((s * .42, -.12, .42), (.13, .09, .1), '#b88088', .06, op='paint', skin=.4)
            Zb((0, -.06, .5), (.065, .055, .06), c1, .05); gob(m, -.23, .52, .22, c2, r=.038, gape=.1, back=.08, deep=True)
        Zin((0, 1.6, .16), face, turn=6 + m.turn, nod=2, tilt=4 + m.tilt, s=1.1)

    @being('corbel', skin=rocky, wash=.7, brush=.7, knead=.4, flecks=('#6a7a4c', '#8a8478'), rim=(1, .6, .3), rim2=(.4, .6, 1))
    def _(m):                                          # he has been leaning on that ledge since 1240
        g0, g1, g2, ms = '#80807a', '#9a988e', '#5a5a58', '#5e7038'
        for s in (-1, 1):
            f = .1 * m.love + .12 * m.mad + .04 * m.open; T = [(.3, 1.0), (.62, 1.95 + f), (1.12, 2.5 + f), (1.34, 1.5), (1.2, 1.62), (1.1, 1.0), (.92, 1.24), (.78, .7)]; Zp([(s * x, y) for x, y in T], .04, g2, (0, 0, -.5), k=.03, skin=.5, bow=lambda x, y: .2 * np.abs(x)); [Zt([(s * a[0], a[1], -.45 + .2 * a[0]), (s * (a[0] + b[0]) / 2 + s * .03, (a[1] + b[1]) / 2 + .04, -.42 + .1 * (a[0] + b[0])), (s * b[0], b[1], -.45 + .2 * b[0])], [.075, .06, .035], g0, .03, skin=.6) for a, b in ((T[0], T[1]), (T[1], T[2]), (T[1], T[3]), (T[1], T[5]), (T[1], T[7]))]; Zt([(s * .62, 1.95 + f, -.3), (s * .58, 2.2 + f, -.24)], [.06, .01], g1, .02)
        Zb((0, .5, -.05), (.62, .7, .5), g0, .1); Zx((0, .02, .3), (1.24, .16, .62), g1, .03, rnd=.05); Zx((0, -.18, .3), (1.16, .12, .56), g2, .02, rnd=.03)
        for s in (-1, 1): Zt([(s * .5, .95, 0), (s * .86, .62, .22), (s * (.68 - .1 * m.love), .24, .62)], [.24, .19, .14], g0, .07); hand((s * (.62 - .1 * m.love), .2, .7), (-s * .3, -.05, 1), g1, -s, 1.25, n=3, spread=.8, curl=.1, tip=g2) if 0 else None
        for s in (-1, 1):                              # hands on the ledge, claws over the edge
            x0 = s * (.66 - .1 * m.love); Zb((x0, .24, .72), (.2, .12, .2), g0, .05); [Zt([(x0 + dx, .26, .8), (x0 + dx * 1.35, .24, .95), (x0 + dx * 1.4, .1, 1.0)], [.07, .07, .055], g1, .025, 3) for dx in (-.14, 0, .14)]; [Zt([(x0 + dx * 1.4, .12, 1.02), (x0 + dx * 1.42, -.04, 1.03)], [.045, .01], g2, .01, skin=.2) for dx in (-.14, 0, .14)]
        def head():
            Zb((0, .1, 0), (.5, .44, .44), g0, .1); Zt([(0, .0, .2), (0, -.1, .5)], [.3, .23], g0, .08); Zb((0, .0, .66), (.12, .08, .08), g1, .04); [Zb((s * .06, -.01, .73), (.028, .022, .04), DARK, .012, op='cut', skin=0) for s in (-1, 1)]
            for s in (-1, 1):
                e = .08 * m.love - .1 * m.mad; Zt([(s * .28, .42, -.02), (s * .42, .72, -.04), (s * .36, .98, .06), (s * .22, 1.08, .16)], [.13, .1, .065, .012], g1, .04); Zt([(s * .42, .12, 0), (s * .72, .24 + e, .02), (s * .94, .22 + e * 2, .02)], [.12, .11, .015], g0, .05, flat=.5)
                Zeye((s * .21, .16, .34), .12, '#c89030', g2, m, s, white='#c8c4b0', pupil=(.24, .4), ir=.62, fat=1.24, skin=.4); brow(m, s * .22, .31, .44, .2, g1, .085, s); Zb((s * .36, -.1, .36), (.13, .11, .14), g1, .08)
            gob(m, -.24, .6, .3, g1, 0, r=.045, gape=.1, back=.22); [Zt([(s * .2, -.25, .54), (s * .21, -.09, .6)], [.05, .012], '#c8c0a4', .012, skin=.2) for s in (-1, 1)]
            Zb((-.24, .5, .1), (.24, .1, .24), ms, .06, (0, 0, 14), op='paint'); Zb((.3, -.3, .4), (.12, .16, .16), ms, .06, op='paint')
        Zin((0, 1.42, .24), head, turn=9 + m.turn, nod=6, tilt=6 + m.tilt, s=1.1)
        def dove(): Zb((0, 0, 0), (.13, .12, .19), '#8890a0', .04); Zb((.02, .13, .12), (.08, .085, .08), '#6a7a88', .04); Zt([(.02, .12, .18), (.03, .1, .27)], [.028, .008], '#c8a060', .01, skin=0); [Zb((.02 + s * .06, .15, .155), .016, '#d86030', .005, skin=0, wet=1) for s in (-1, 1)]; Zt([(0, .0, -.12), (0, -.02, -.32)], [.08, .05], '#5a6474', .03, flat=1)
        Zin((.02 - m.tilt * .012, 2.12, .22), dove, turn=-50 if not m.love else 50, s=1.15)
        for x, y, z, r in ((-.4, .18, .7, .2), (.95, .17, .5, .22), (.1, .18, .8, .16), (.4, .98, .1, .2)): Zb((x, y, z), (r, .07, r * .9), ms, .05, op='paint')

    @being('weft', skin=fur, knead=.35, wash=.6, brush=.7, mottle=.3, rim=(.8, .3, 1), rim2=(1, .6, .3))
    def _(m):                                          # eight eyes and she only has them for you
        f0, f1, f2, st, wool = '#4a3448', '#6e5068', '#2a1c2c', '#b08a5c', '#a83440'
        Zb((0, 1.0, -.55), (.95, 1.0, .48), f0, .1); [Zb((s * x, y, -.13), (.16, .1, .2), st, .05, (0, 0, s * 28), op='paint') for s in (-1, 1) for x, y in ((.62, 1.5), (.72, 1.15), (.66, .8))]
        Zb((0, .35, .0), (.52, .66, .42), f0, .1); Zb((0, .8, .1), (.42, .3, .34), f1, .1); up = .08 * m.love + .06 * m.open
        for s in (-1, 1):
            for j, (kx, ky, ex, ey, ez) in enumerate(((1.12, 1.95, 1.18, 1.2, .1), (1.18, 1.35, 1.16, .5, .3))): a = .08 * m.mad * (1 - j) + .06 * m.love; P = [(s * .4, .85 - j * .2, .0), (s * .8, (ky + .85) / 2 + .1, .02), (s * kx, ky + a, .06), (s * (ex + .03), (ky + ey) / 2, .14), (s * ex, ey, ez)]; Zt(P, [.09, .075, .07, .055, .02], f0, .03, 5); [Zb(np.array(p), .085, st, .04, op='paint') for p in (curve(P, 5)[7], curve(P, 5)[14])]
        # she knits like people do: needles low and nearly flat, held from above with the first finger along them, the points crossing in the
        # middle, the stitches sitting on both needles and the work hanging from them, the yarn running over a finger
        def pin(s, x): return np.array((s * x, .705 + up - .42 * (x + .1), .93 - .13 * x + .012 * s))      # a point on her needle, x from the middle outward
        for s in (-1, 1):
            Zt([pin(s, .92), pin(s, -.17), pin(s, -.24)], [.022, .022, .006], '#d0c09a', .006, 1, skin=0, wet=.5); Zb(pin(s, .93), .045, '#8a6a3c', .008, skin=0, wet=.3)
            T = unit(pin(1, 0) - pin(1, 1)); u = np.array((-.1, .2, 1)); u = unit(u - T * (u @ T)); g = pin(s, .53); reach(s, [(.42, .62, .12), (.94, .24, .28), (.5, .5, .5)], [.12, .1, .07], f1, u, np.cross(u, T), f1, 'knit', .9, skin=.3, fat=.92, long=1.05, grab=(g, (0, .2, .11)))
        for c in range(9):
            x = (c - 4) * .078; s = 1 if x >= 0 else -1; p = pin(s, abs(x)); w_ = .034 if c != 4 else .04
            Zr(p, .036, .014, wool, .005, (-math.degrees(math.asin(-.39 * -1)), s * 97, 0), skin=0)      # the loop on the needle
            Zb(p + (0, -.035, -.03), (.05, .05, .02), wool, .008, skin=0)      # no gaps to look through under the loops
            for r in range(10): y = p[1] - .07 - r * .066 - .02 * abs(x) * 0; zz = p[2] - .02 - .012 * min(r, 4); col = wool if (r // 2) % 2 == 0 else '#d0b890'; Zb((x, y + .012, zz - .014), (.05, .045, .02), col, .008, skin=0); [Zt([(x + q_ * w_, y + .045, zz), (x + q_ * .012, y - .022, zz + .008)], [.024, .021], col, .006, 1, skin=0) for q_ in (-1, 1)]
        tip = pin(-1, -.1); Zt([tip + (0, .03, 0), pin(-1, .2) + (0, .07, .05), pin(-1, .4) + (0, .075, .1), pin(-1, .66) + (0, -.06, .1), (-.7, .1, .9), (-.66, -.2, .86)], .014, wool, .005, 5, skin=0)
        def head():
            Zb((0, .08, 0), (.54, .48, .46), f1, .08); Zb((0, .38, -.06), (.36, .22, .34), f0, .1); q = random.Random(3); [Zt([(x, .48, .0), (x * 1.25 + q.uniform(-.03, .03), .64, .0), (x * 1.7 + q.uniform(-.04, .04), .78 + q.uniform(-.05, .07), -.03)], [.05, .032, .006], f0, .03, skin=.4) for x in (-.27, -.19, -.1, -.02, .07, .16, .25)]
            for s in (-1, 1):
                # every eye looks straight out of the head, in a smooth rim of its own
                def big(): Zb((0, 0, -.05), .19, f2, .03, skin=0); Zr((0, 0, -.01), .186, .026, '#1a1020', .006, skin=0, wet=.3); Zeye((0, 0, 0), .17, '#8a3f9c', f2, m, s, white='#f4ecdc', pupil=(.42, .42), ir=.74, fat=1.13, skin=0)
                Zin((s * .19, .05, .37), big, turn=s * 6)
                for x, y, z, r, turn, nod in ((.425, .11, .27, .1, 44, 0), (.15, .345, .36, .085, 14, -24), (.335, .335, .27, .07, 40, -24)):      # the small ones are shiny beads, no white: at this size it only smears
                    def bead(r=r):
                        Zr((0, 0, 0), r * 1.02, .024, '#1a1020', .012, skin=0, wet=.92)
                        if m.up < -.9: Zb((0, 0, 0), r, f2, .008, skin=0, wet=.92); Zt([(-r * .8, .01, r * .55), (0, -.012, r), (r * .8, .01, r * .55)], .009, '#0c060e', .01, op='paint', skin=0); return
                        Zb((0, 0, 0), r, '#5c2470', .006, skin=0, wet=1); Zb((s * -.1 * r + m.lx * r, m.ly * r, r), (r * .5, r * .5, r * .7), '#060308', .014, op='paint', skin=0, wet=1)
                        if m.love or m.mad: lidcap((0, 0, 0), r * 1.16, .25 if m.love else .3, -s * m.slant, f2, 1, skin=0, wet=.92)
                    Zin((s * x, y, z), bead, turn=s * turn, nod=nod)
                o = .06 * m.open + .05 * m.mad; Zt([(s * .13, -.22, .34), (s * (.17 + o), -.36, .42), (s * (.06 + o), -.52, .42)], [.1, .085, .012], f2, .03, skin=.5); Zt([(s * (.15 + o), -.42, .43), (s * (.05 + o), -.55, .43)], [.045, .008], '#c89060', .01, skin=0, wet=.6)
            b = .03 * m.love - .03 * m.mad; Zt([(-.09, -.2 + b, .43), (0, -.22 - b, .46), (.09, -.2 + b, .43)], .018 + .045 * m.open, DARK, .012, op='cut', skin=0)
        Zin((0, 1.42, .22), head, turn=-7 + m.turn, nod=3, tilt=-5 + m.tilt, s=1.14)

    @being('brine', skin=lumpy, wash=.6, brush=.6, knead=.6, crack=.35, flecks=('#d8a060', '#7a4a5c'), rim=(1, .5, .2), rim2=(.3, .7, 1))
    def _(m):                                          # emotionally he is all inside
        r0, r1, r2, b0 = '#b0482c', '#cc7040', '#7c2c28', '#d0b48c'; C, R = (0, .82, -.05), (.98, .56, .6); Zb(C, R, r0, .1); Zb((0, .56, .1), (.78, .44, .52), b0, .12); Zt([(-.92, .98, .0), (-.5, 1.24, .28), (0, 1.32, .36), (.5, 1.24, .28), (.92, .98, .0)], [.06, .09, .1, .09, .06], r1, .06)
        [Zt([(x * .9, 1.26 - .12 * abs(x), .32), (x * 1.0, 1.42 - .2 * abs(x), .34)], [.055, .012], r1, .025) for x in (-.72, -.5, .5, .72)]; [Zt([(-w, y, .56), (0, y - .05, .66), (w, y, .56)], .016, '#8a6a4c', .02, op='cut', skin=.3) for y, w in ((.3, .56), (.44, .64))]
        for s in (-1, 1):
            for j in range(3): y = .5 - j * .2; Zt([(s * .72, y, -.1), (s * 1.08, y + .12, .0), (s * 1.2, y - .3, .1)], [.1, .08, .015], r1 if j % 2 else r0, .03)
            up = .16 * m.love + .1 * m.open + .14 * m.mad + (.16 if s < 0 else 0); g = 14 + 16 * m.open + 10 * m.mad - 4 * m.love; big = 1.1 if s < 0 else .88
            Zt([(s * .74, .98, .15), (s * 1.0, .92, .4), (s * .98, 1.22 + up, .5)], [.16, .14, .12], r0, .05)
            def claw(s=s, g=g):
                Zb((0, .12, 0), (.24, .26, .17), r0, .05); [Zb((x, y, .15), .035, r1, .015) for x, y in ((-.1, .1), (.06, .2), (.08, .02), (-.03, -.05))]
                def fin(w): return lambda: (Zt([(w * .1, .0, 0), (w * .17, .2, .0), (w * .08, .44, .02), (-w * .02, .54, .03)], [.12, .11, .07, .012], r1, .04, flat=.8), [Zb((w * (.05 + .02 * i), .16 + .11 * i, .02), .035, b0, .012, skin=.2) for i in range(3)])
                Zin((-.06, .26, 0), fin(-1), tilt=g * .6); Zin((.06, .26, 0), fin(1), tilt=-g * .6)
            Zin((s * .98, 1.26 + up, .52), claw, turn=-s * 14, tilt=-s * 8, s=big)
        t = m.tilt * .02
        for s, h in ((-1, 1.98), (1, 2.12)): e = (s * .3 - t, h + .05 * m.love - .06 * m.mad, .32); Zt([(s * .24, 1.16, .2), (s * .24, 1.55, .26), (e[0], e[1] - .12, e[2] - .02)], [.1, .07, .09], r1, .05); Zeye(e, .19, '#3a6a72', r2, m, s, white='#e0d8bc', pupil=(.4, .24), ir=.58, fat=1.17, skin=.6)
        [Zt([(s * .1, 1.26, .3), (s * .16, 1.6, .42), (s * (.4 + .1 * m.love), 1.84, .62)], [.03, .02, .008], r1, .015) for s in (-1, 1)]
        def mouth():
            gob(m, 0, .56, .26, r2, r=.045, gape=.12, back=.08); [Zt([(s * .3, .06, .5), (s * .26, -.08, .62), (s * .1, -.16 - .06 * m.open, .66)], [.06, .06, .02], r1, .03) for s in (-1, 1)]
        Zin((0, .92, .04), mouth, tilt=m.tilt * .5)
        for x, y, r in ((.62, 1.06, .1), (.76, .9, .07), (.52, 1.18, .06)): z = on(C, R, x, y); Zt([(x, y, z - .03), (x * 1.05, y + .05, z + r * .9)], [r, r * .55], '#c8c0ac', .02); Zb((x * 1.06, y + .06, z + r * 1.0), r * .35, DARK, .01, op='cut', skin=0)
        Zp([(math.sin(i * .6283) * (.13 if i % 2 == 0 else .055), math.cos(i * .6283) * (.13 if i % 2 == 0 else .055)) for i in range(10)], .035, '#d89a40', (-.6, 1.0, .47), (-20, -34, 12), k=.02, skin=.5)

    import crowd2; crowd2.enter(being_)
