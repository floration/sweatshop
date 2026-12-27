# Rebuilt after goochie's list of December 27: Obb's face, Nefer as a proper mummy, Wick's wax, Sir Aldous really holding his head,
# Lunette asleep on her crescent, Umbo with a beam instead of a body. Registered by cast.py, everybody keeps their old place in the list.
import math, random
import numpy as np
from clay import *
from guests import gob, coin, unit, DARK, GOLD
from hands import paw, reach
from crowd import on, brow, fitted

def enter(being_):
    being = fitted(being_)
    @being('obb', skin=rocky, knead=1, flecks=('#a87a50', '#5c6a5c'), wash=.7, brush=.6, mottle=.45, rim=(1, .35, .1), rim2=(.4, .5, .9))
    def _(m):                                          # four and a half billion years old
        r0, r1, r2, lava, moss = '#8a817c', '#6e6662', '#a89e92', '#ff7a1c', '#5f7440'; q = random.Random(6); G = 1.9 if not m.love else 2.6
        Zb((0, .55, -.25), (.75, .6, .3), lava, .04, skin=0, wet=G)      # what is inside
        for x, y, z, a, b, c, rz, col in ((-.42, .3, .1, .42, .4, .4, 5, r0), (.4, .26, .12, .42, .42, .4, -7, r1), (-.02, .76, .06, .36, .22, .38, 3, r2), (-.98, .62, -.05, .34, .3, .36, 14, r1), (.98, .58, -.05, .33, .32, .36, -11, r0), (-.62, .84, -.1, .22, .16, .28, 24, r0), (.6, .84, -.12, .22, .17, .28, -20, r2), (-1.1, .1, .1, .26, .28, .3, 4, r2), (1.12, .06, .1, .26, .28, .3, -6, r1)): Zx((x, y, z), (a, b, c), col, .015, (q.uniform(-8, 8), q.uniform(-8, 8), rz), rnd=.09)
        Zb((-.95, .92, .0), (.3, .08, .3), moss, .06, (0, 0, 14)); Zb((.52, 1.0, .0), (.17, .05, .2), moss, .06, (0, 0, -20)); [Zb((x, y, .28), (.05, .12, .05), moss, .05) for x, y in ((-1.02, .8), (-.88, .82), (-.8, .86))]
        def head():                                    # a face put together from stones: brow, lids, nose, cheeks, two lips
            jaw = .01 + .13 * m.open; sl = m.slant * .55; b = .03 * m.love - .02 * m.mad
            Zb((0, .3, -.12), (.44, .5, .3), lava, .02, skin=0, wet=G); Zx((0, .3, .1), (.44, .24, .2), '#1c1210', .01, skin=0, rnd=.05)
            Zx((-.01, .77, -.04), (.55, .25, .42), r0, .012, (4, 3, 3), rnd=.11); [Zb((x, y, z), (.12, .1, .1), None, .02, op='cut') for x, y, z in ((.53, 1.0, .3), (-.56, .62, .36))]
            Zt([(-.16, 1.0, .33), (-.12, .84, .405), (-.2, .72, .41), (-.17, .6, .4)], [.012, .02, .016, .01], '#3a302c', .008, 3, op='cut', skin=0)
            for s in (-1, 1):
                e = np.array((s * .235, .33, .33)); R = .14
                if m.name != 'blink': Zb(e, R, '#ffb545', .008, skin=0, wet=2.1); Zb(e + (s * .0 + m.lx * .1, m.ly * .1 - .005, R), (.05, .062, .05), '#2a0d04', .01, op='paint', skin=0, wet=.9)
                up = -.95 if m.name == 'blink' else m.up; lidcap(e, R * 1.14, up if m.name == 'blink' else up + .12, -s * m.slant, r1, 1, .01, skin=.5); lidcap(e, R * 1.14, up if m.name == 'blink' else m.low - .1, s * m.slant * .3, r2, -1, .01, skin=.5)
                Zx((s * .265, .56 - .035 * m.mad + .03 * m.love, .36), (.25, .07, .16), r2 if s < 0 else r1, .01, (8, 0, s * (4 - sl)), rnd=.05)
                Zx((s * .47, .16, .12), (.14, .2, .33), r1 if s < 0 else r0, .01, (0, s * 12, s * 5), rnd=.07); Zx((s * .3, .1, .36), (.13, .075, .1), r0 if s < 0 else r2, .01, (0, s * 18, s * (14 + 60 * b)), rnd=.05)
            Zx((0, .34, .4), (.075, .16, .13), r0, .01, (-10, 0, 2), rnd=.05); Zx((.0, .17, .47), (.135, .085, .15), r2, .01, (-6, 0, -2), rnd=.055); [Zb((s * .062, .1, .59), (.032, .024, .05), '#1c1210', .008, op='cut', skin=0) for s in (-1, 1)]
            Zx((0, -.11, .2), (.3, .1, .2), '#1c0c08', .01, skin=0, rnd=.03)
            Zx((0, -.02, .3), (.31, .055, .24), r1, .01, (0, 0, -2), rnd=.045); [Zx((x, -.085, .47), (.045, .045, .04), '#d0c6ae', .006, (0, 0, x * 30), rnd=.015, skin=.2) for x in (-.17, -.06, .06, .18)]
            Zx((.01, -.25 - jaw, .2), (.38, .13, .29), r0, .01, (3, 0, 2 + m.tilt * .3), rnd=.07); Zx((0, -.165 - jaw, .4), (.27, .05, .14), r2, .01, (0, 0, 1), rnd=.04)
            [Zt([(s * .27, -.15 - jaw, .46), (s * .33, -.12 - jaw * .6 + b * 1.6, .43)], .04, r2, .012, 1) for s in (-1, 1)]
            Zb((-.22, 1.02, -.02), (.32, .07, .32), moss, .04, (0, 0, 6)); Zb((.35, 1.0, -.05), (.18, .06, .22), moss, .04); [Zt([(x, .99, .34), (x + .01, y, .4)], [.06, .03], moss, .03, 1) for x, y in ((-.44, .84), (-.33, .78), (-.04, .88))]
            # one daisy, recent
            Zt([(.2, .97, .1), (.26, 1.14, .12), (.22 + .04 * m.love, 1.32, .16)], .02, '#6a8a3c', .01, skin=0); f = np.array((.22 + .04 * m.love, 1.32, .19)); [Zb(f + (math.cos(a) * .08, math.sin(a) * .08, 0), (.052, .026, .02), '#ece6d4', .006, (0, 0, math.degrees(a)), skin=0) for a in np.arange(9) * 2 * math.pi / 9]; Zb(f + (0, 0, .02), .042, '#e0a830', .006, skin=0)
        Zin((0, 1.22, .1), head, turn=-8 + m.turn, nod=3, tilt=3 + m.tilt * .8, s=1.1)

    @being('nefer', skin=lumpy, wash=.65, brush=.6, knead=.6, flecks=('#a8854c', '#7a8a78'), rim=(1, .7, .3), rim2=(.2, .9, .7))
    def _(m):                                          # a queen, gift wrapped three thousand years ago. Some of it has come loose
        l0, l1, l2, bl, tq, sk, sk1 = '#c4b48c', '#a59268', '#857450', '#28487c', '#3c8c84', '#5a4632', '#3c2c20'
        Zb((0, .15, 0), (.68, .8, .44), l0, .1); Zt([(-.62, .74, -.02), (0, .86, -.04), (.62, .74, -.02)], [.22, .24, .22], l0, .08); Zt([(0, .8, 0), (0, 1.25, .04)], [.17, .15], sk, .05)
        [Zt([(-.7, y + .04, .12), (-.3, y, .4 + .03 * (i % 2)), (.25, y + .03, .42), (.7, y - .03, .1)], .055, (l0, l1)[i % 2], .012, 4, flat=.5) for i, y in enumerate((-.12, .0, .13, .25))]
        for i, (R, c) in enumerate(((.6, GOLD), (.52, bl), (.44, '#a8402c'), (.36, tq), (.28, GOLD))): Zt([(math.sin(a) * R * 1.05, .98 - math.cos(a) * R * .85, .2 + .3 * math.cos(a)) for a in np.linspace(-1.35, 1.35, 11)], .046, c, .012, 2, skin=.2, wet=.45)
        up = .05 * m.love + .05 * m.open
        for s in (-1, 1):                              # arms crossed, out of habit
            z = .5 if s > 0 else .62; P = [(s * .7, .7, .02), (s * .92, .3, .3), (s * .4, .3, z + .04), (-s * .14, .48 + up, z + .06)]; Zt(P, [.16, .14, .115, .085], sk, .05); C = curve(P, 6)
            RR = np.interp(np.linspace(0, 3, len(C)), range(4), (.16, .14, .115, .085)); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]); n_ = int(L[-1] / .058)
            for i in range(1, n_):                     # linen, wound round and round the arm, turn over turn. Two turns are gone
                if i in (n_ // 2, n_ // 2 + 1, n_ - 1): continue
                l = L[-1] * i / n_; c = np.array([np.interp(l, L, C[:, j]) for j in range(3)]); e = np.array([np.interp(l + .03, L, C[:, j]) - np.interp(l - .03, L, C[:, j]) for j in range(3)]); e = unit(e); u = unit(np.cross(e, (0, 0, 1))); v = np.cross(e, u); r = np.interp(l, L, RR) - .006; t = .35 * math.sin(i * 1.9)
                Zt([c + (u * math.cos(x) + v * math.sin(x)) * r + e * (t * .09 * math.cos(x)) for x in np.linspace(0, 2 * math.pi, 9)], .036, (l0, l1, l0, l2, l1)[i % 5], .008, 2, skin=.8)
            Zt([C[7] + (0, -.1, .08), C[7] + (s * .03, -.24, .1), C[7] + (s * .0, -.36, .08)], [.04, .038, .02], l1, .008, 3, flat=.4, skin=.8)
            paw((-s * .1, .47 + up, z + .1), (-s * .8, .6, 0), (0, 0, -1), sk, s, .98, 'flat', fat=.8, long=1.12, claw='#1c1410')
        def head():
            Zap(lambda x, y, z: np.maximum(np.sqrt((x / .62) ** 2 + ((y - .12) / .66) ** 2 + ((z + .06) / .56) ** 2) - 1, np.maximum((z - .2 - .3 * np.clip(y - .3, 0, 1) * 3), -y - .5)) * .5, (-.64, -.52, -.64), (.64, .8, .52), GOLD, .02, skin=.3, wet=.35)
            for s in (-1, 1): Zt([(s * .52, .1, .1), (s * .64, -.3, .12), (s * .58, -.72, .34), (s * .5, -1.0, .46)], [.13, .15, .14, .12], GOLD, .05, flat=.55, skin=.3, wet=.35)
            Zap(lambda x, y, z: np.maximum(np.abs(((y + .3 * np.abs(x)) / .15 + 20) % 1 - .5) * .15 - .036, np.maximum(np.minimum(-y - .02, .41 - np.abs(x)), np.maximum(-y - .8, np.where(y < -.35, np.abs(x) - .7, -1)))), (-.85, -1.15, -.7), (.85, .85, .7), bl, .016, op='paint', skin=.3, wet=.35)
            # what is left of her: hide over bone, no nose, teeth without lips
            o = m.open * .12; Zb((0, .1, .06), (.4, .42, .4), sk, .03, skin=.6); Zb((0, -.3 - o * .7, .12), (.24, .17, .27), sk, .05, skin=.6); [Zb((s * .27, -.06, .29), (.13, .07, .12), sk, .05, skin=.6) for s in (-1, 1)]; [Zb((s * .31, -.24, .3), (.11, .12, .13), None, .06, op='cut') for s in (-1, 1)]
            for s in (-1, 1):
                e = np.array((s * .175, .09, .36)); Zb(e + (0, 0, .04), (.135, .115, .14), '#0c0806', .03, op='cut', skin=0)
                if m.name != 'blink': Zb(e + (m.lx * .05, m.ly * .05, -.035), (.07, .07, .06), '#ff5a30' if m.mad else '#58ffc0', .008, skin=0, wet=2.5); Zb(e + (m.lx * .05, m.ly * .05, .025), (.022, .028, .03), '#eafff4', .006, op='paint', skin=0, wet=2.8)
                lidcap(e + (0, 0, -.02), .125, .1 if m.name == 'blink' else m.up + .16, -s * (m.slant + 6), sk1, 1, .014, skin=.4)
                if m.name == 'blink': lidcap(e + (0, 0, -.02), .125, .14, 0, sk1, -1, .014, skin=.4)
                Zb((s * .035, -.055, .46), (.022, .045, .07), '#0c0806', .012, (0, 0, s * 14), op='cut', skin=0)
            Zx((0, -.235 - o * .5, .33), (.17, .06 + o * .55, .1), '#0c0606', .02, skin=0, rnd=.04)
            for i in range(7): x = (i - 3) * .05; z = .43 - x * x * 1.4; Zx((x, -.195, z), (.02, .034 + .006 * (i % 2), .02), '#d8c89a', .005, (0, x * 90, x * 40), rnd=.01, skin=.1, wet=.3); i != 4 and Zx((x, -.272 - o * 1.1, z - .01), (.019, .032, .02), '#cbb988', .005, (0, x * 90, -x * 40), rnd=.01, skin=.1, wet=.3)
            # wrapped, more or less: strips over brow, one across the cheek, chin and neck
            def strip(P, c, r=.05):                    # lies on what is under it, smoothed so it spans the hollows like cloth does
                Q = curve([(x, y, 0) for x, y in P], 4); z = np.array([land((x, y, 0), (0, 0, 1), .7)[2] for x, y, _ in Q]); z = np.maximum(z, .16); z = np.maximum(z, np.convolve(np.pad(z, 2, mode='edge'), np.ones(5) / 5, 'valid')); Zt([(x, y, w_ + .004) for (x, y, _), w_ in zip(Q, z)], r, c, .008, 1, flat=.45, skin=.9)
            strip([(-.4, .37), (0, .33), (.4, .37)], l1, .06); strip([(-.4, .25), (-.1, .28), (.2, .33), (.4, .3)], l0, .055)
            strip([(.03, .3), (.17, .2), (.3, .06), (.37, -.06)], l0, .055); strip([(.1, .31), (.24, .24), (.38, .1)], l2, .04)      # across half of one eye
            strip([(-.37, -.02), (-.28, -.1), (-.18, -.13), (-.09, -.11)], l1, .045); strip([(-.36, -.12), (-.27, -.19), (-.2, -.22)], l0, .04)
            strip([(-.3, -.36 - o), (0, -.4 - o), (.3, -.35 - o)], l0, .055); strip([(-.26, -.45 - o), (0, -.49 - o), (.26, -.44 - o)], l1, .05)
            Zt([(.2, -.38 - o, .28), (.27, -.5 - o, .36), (.27, -.6 - o * .7, .42), (.24, -.7, .44)], [.05, .048, .042, .02], l0, .006, 3, flat=.4, skin=.8)
            Zt([(-.46, .33, .24), (0, .45, .52), (.46, .33, .24)], .05, GOLD, .012, skin=.2, wet=.6); Zt([(0, .45, .52), (0, .6, .62), (0, .72, .54), (0, .83, .62), (0, .85, .72)], [.05, .05, .08, .05, .03], GOLD, .012, skin=.2, wet=.6); [Zb((s * .03, .865, .7), .015, '#d82020', .005, skin=0, wet=1) for s in (-1, 1)]      # the snake
        Zin((0, 1.72, .08), head, turn=-9 + m.turn, nod=1, tilt=-3 + m.tilt)

    @being('wick', fit=(-.02, .95), skin=lumpy, wash=.4, brush=.3, knead=.25, flecks=('#d8b868', '#c8a07c'), rim=(1, .6, .2), rim2=(.6, .5, 1))
    def _(m):                                          # burning at one end only
        w0, w1, w2, br = '#e0d2a6', '#cbb67c', '#e8dcb8', '#a87a34'; o = dict(wet=.42); q = random.Random(12); ry, rr = (-.1, .3, .9, 1.6, 2.4), (.56, .52, .49, .47, .45); R = lambda y: float(np.interp(y, ry, rr)); lip = lambda a: 2.36 + .06 * math.cos(a * 2 + 1) - .13 * math.exp(-((a - 1.15) / .4) ** 2)
        Zt([(0, y, 0) for y in (1.92, 1.5, .9, .3, -.1)], [.46, .47, .49, .52, .56], w0, .04, 3, **o); Zt([(0, 1.8, 0), (0, 2.18, 0)], [.42, .2], w0, .03, 1, **o); [Zr((0, y, 0), .36, .1, w0, .05, (90, 0, 0), **o) for y in (2.08, 2.2, 2.3)]; Zt([(math.sin(a) * .39, lip(a), math.cos(a) * .39) for a in np.linspace(0, 6.283, 17)], .075, w0, .05, 2, **o); Zb((0, 2.46, 0), (.33, .17, .32), w1, .03, op='cut', **o); Zb((0, 2.28, 0), (.33, .04, .32), w2, .02, wet=.8, skin=.2)      # a pool on top, the rim has given way on one side
        # wax runs: thin where it ran, a heavy drop where it stopped, new runs over old ones
        def run(a, y0, l, r, c, k=.018):
            P = []; b = a
            for t in np.linspace(0, 1, 6): y = y0 - l * t; b += q.uniform(-.035, .035); e = R(y) + (.012 if y < 2.28 else -.02); P.append((math.sin(b) * e, y, math.cos(b) * e))
            Zt(P, [r * 1.25, r, r * .8, r * .72, r * .85, r * 1.1], c, k, 3, **o); x, y, z = P[-1]; Zb((x * 1.03, y - r * .35, z * 1.03), (r * 1.35, r * 1.8, r * 1.35), c, k, **o)
        for i in range(24):
            a = (i / 24 - .5) * 6.0 + q.uniform(-.08, .08); front = abs(a) < .95; l = (.16, .34, .2, .42, .26)[i % 5] if front else q.uniform(.4, 1.95); run(a, lip(a) + .03, l, q.uniform(.04, .062), (w0, w2)[i % 2])
        for a, l, r in ((1.12, 1.7, .07), (1.3, 1.1, .06), (-1.2, 1.45, .065), (-1.42, 2.0, .05), (.98, .5, .05), (-1.02, .62, .05)): run(a, lip(a) + .05, l, r, w2, .012)
        # what has reached the dish: flat puddles, one on the other
        Zb((0, -.0, 0), (1.12, .13, .92), br, .02, skin=.4, wet=.5); Zr((0, .06, 0), 1.08, .06, GOLD, .02, (90, 0, 0), sy=.84, skin=.3, wet=.6); Zr((1.16, .14, .0), .16, .045, GOLD, .02, (0, 0, 0), skin=.2, wet=.6)
        for a, d, s, h, c in ((0, .3, .5, .13, w1), (-.9, .52, .34, .13, w0), (.8, .55, .36, .12, w0), (-1.5, .62, .27, .15, w2), (1.45, .6, .29, .16, w2), (-.35, .6, .27, .15, w2), (.35, .64, .22, .13, w0), (.05, .5, .2, .19, w2)): Zb((math.sin(a) * d, h, math.cos(a) * d * .84), (s, .075, s * .8), c, .02, **o)
        up = .14 * m.love + .1 * m.open + .1 * m.mad
        reach(-1, [(.44, 1.12, .1), (.74, .74, .28), (.8, .92, .46)], [.12, .09, .08], w0, (.22, .95, .1), (-.1, 0, 1), w0, 'open', .98, up, tip=w1); reach(1, [(.44, 1.12, .1), (1.04, .92, .16), (.82, .62, .52)], [.12, .09, .08], w0, (-.8, -.25, .3), (0, .1, -1), w0, 'rest', .95, up * .3, tip=w1)
        f = {'idle': 1, 'idle2': 1.05, 'blink': .8, 'talk': 1.12, 'love': 1.3, 'mad': 1.4}[m.name]; ly = .05 * m.turn / 3; Zt([(0, 2.24, 0), (.0, 2.36, 0), (.03, 2.48, 0)], .026, '#1c120e', .006, skin=0); fl = '#ff8420' if not m.mad else '#ff3c10'; fl = '#ff7a6a' if m.love else fl
        F = [(.02, 2.44, 0), (.03, 2.53, 0), (.01 + ly, 2.45 + .22 * f, 0), (.05 + ly, 2.45 + .42 * f, 0)]; Zt(F, [.05, .11 * f, .085 * f, .008], fl, .02, skin=0, wet=1.6); Zt([(.02, 2.46, .07), (.03, 2.54, .1 * f), (.02 + ly, 2.45 + .2 * f, .06)], [.025, .05, .01], '#ffd860', .02, skin=0, wet=1.9)
        def face():
            for s in (-1, 1): Zeye((s * .19, .1, .4), .135, '#6a4a2a', w1, m, s, white='#e8e0c8', pupil=(.36, .36), ir=.6, fat=1.18, bias=-.04, skin=.5, wet=.3); brow(m, s * .2, .27, .5, .14, w1, .042, s)
            Zt([(0, .06, .46), (.0, -.06, .57), (0, -.12, .53)], [.04, .06, .05], w0, .04, **o); gob(m, -.24, .52, .2, '#b88a50', r=.036, gape=.1, back=.1)
        Zin((0, 1.52, .02), face, turn=-8 + m.turn, tilt=-4 + m.tilt)

    @being('aldous', skin=lumpy, wash=.65, brush=.65, knead=.3, crack=.4, flecks=('#8a7a5c', '#5a6a7a'), rim=(1, .7, .4), rim2=(.4, .6, 1))
    def _(m):                                          # has kept his head
        a0, a1, a2, sk, sk1, hr = '#848a92', '#a4a8ac', '#5a606a', '#a8b0a0', '#8a9488', '#c8bca0'; o = dict(skin=.7, wet=.4)
        Zb((0, 1.0, -.1), (.74, .84, .5), a0, .08, **o); Zt([(0, 1.7, .32), (0, 1.1, .42), (0, .4, .36)], [.05, .09, .05], a1, .06, **o); Zt([(-.6, .5, .2), (0, .36, .42), (.6, .5, .2)], .08, a2, .03, **o); Zt([(-.64, .3, .18), (0, .14, .42), (.64, .3, .18)], .09, a1, .03, **o); Zb((0, -.05, 0), (.8, .3, .55), '#5c2c34', .06, skin=.5)
        # where a head would go: a collar, a dark hole and a poppy
        Zr((0, 1.86, -.08), .27, .1, a1, .03, (80, 0, 0), sy=.85, **o); Zr((0, 1.98, -.09), .24, .05, GOLD, .02, (80, 0, 0), sy=.85, skin=.2, wet=.6); Zb((0, 2.02, -.08), (.2, .22, .17), DARK, .03, op='cut', skin=0)
        w = .1 * m.love - .05 * m.mad + .012 * m.tilt; Zt([(.0, 1.74, -.08), (.03, 2.2, -.05), (-.03 - w * .5, 2.44, .0), (-.02 - w, 2.6 - .1 * m.mad, .05)], .024, '#5a7a3c', .01, skin=0); Zb((.07, 2.26, -.04), (.1, .035, .03), '#5a7a3c', .01, (0, 0, 30), skin=0); f = np.array((-.02 - w, 2.62 - .1 * m.mad, .08)); [Zb(f + (math.sin(a) * .105, math.cos(a) * .1, 0), (.105, .1, .04), '#b02c24', .01, (0, 0, 0), skin=.2) for a in np.arange(5) * 1.2566]; Zb(f + (0, 0, .045), .045, '#1c1418', .01, skin=0)
        up = .04 * m.love + .03 * m.open; H = np.array((0, .9 + up, .62))
        def head():
            Zb((0, .1, 0), (.42, .48, .42), sk, .08, skin=.5); Zb((0, -.2, .08), (.34, .26, .32), sk, .08, skin=.5); Zb((0, -.38, .2), (.14, .1, .12), sk, .06, skin=.5); Zb((0, -.46, -.04), (.2, .1, .2), '#7a3a3c', .03, skin=.3)
            for i in range(17): a = (i - 8) / 8 * 1.75; x, z = math.sin(a), math.cos(a); Zt([(x * .16, .62, z * .12 - .04), (x * .4, .46, z * .38), (x * .5, .2 - .02 * abs(x), z * .4 - .06)] if abs(a) > .75 else [(x * .16, .62, z * .12 - .04), (x * .38, .5, z * .38), (x * .46 + .06, .4, z * .42)], [.08, .09, .025], hr, .035, 4, skin=.6)
            for s in (-1, 1):
                Zeye((s * .165, .1, .32), .11, '#4a7a9a', sk1, m, s, white='#e0dcc8', pupil=(.36, .36), ir=.6, fat=1.2, skin=.3); brow(m, s * .17, .25, .43, .13, hr, .05, s)
                c = .08 * m.love - .06 * m.mad; Zt([(s * .02, -.13, .5), (s * .15, -.18, .5), (s * .26, -.13 + c, .46), (s * .31, -.03 + c, .45)], [.055, .072, .04, .01], hr, .02, 5, skin=.6)
            Zt([(0, .14, .4), (.0, -.0, .54), (0, -.06, .5)], [.05, .075, .06], sk, .04, skin=.4)
            Zb((0, -.25, .4), (.1 + .03 * m.open, .025 + .09 * m.open, .12), DARK, .02, op='cut', skin=0, wet=.4); Zt([(-.1, -.31 - .08 * m.open, .37), (0, -.33 - .08 * m.open, .41), (.1, -.31 - .08 * m.open, .37)], .03, '#9a7a74', .02, skin=.3); Zt([(0, -.4, .3), (.0, -.6, .34), (.02, -.72, .3)], [.1, .07, .01], hr, .03, skin=.6)
        Zin(H, head, turn=-6 + m.turn * .5, nod=-2, tilt=-4 + m.tilt * .7)
        for s in (-1, 1):                              # both gauntlets flat on his cheeks, the fingers reach round to the front, thumbs by the temples
            [Zb((s * (.76 + .08 * i), 1.52 - .16 * i, -.05), (.32 - .03 * i, .2, .34 - .02 * i), a1 if i % 2 == 0 else a0, .012, (0, 0, -s * (24 + 12 * i)), **o) for i in range(3)]; Zt([(s * .6, 1.68, .14), (s * .8, 1.66, .2), (s * 1.0, 1.5, .18)], .02, GOLD, .01, skin=0, wet=.7)
            Zt([(s * .98, 1.15, 0), (s * 1.06, .7, .22)], [.17, .15], a0, .03, **o); Zb((s * 1.07, .62, .26), (.17, .17, .17), a1, .012, **o)
            reach(s, [(1.05, .56, .22), (.84, .4, .44), (.55, .42 + up, .68)], [.14, .125, .095], a0, (-.13, .9, .3), (-.82, .16, -.5), a1, 'flat', 1.12, skin=.7, wet=.35, fat=1.08)
            Zr((s * .69, .41 + up * .6, .56), .135, .035, GOLD, .01, (0, s * 62, 0), skin=.1, wet=.6)

    @being('lunette', fit=(-.02, .9), skin=lumpy, wash=.55, brush=.5, knead=.6, flecks=('#b8a87c', '#a8a0b0'), rim=(1, .85, .5), rim2=(.4, .5, 1))
    def _(m):                                          # out most nights, and it shows
        y0, y1, y2, n0, n1 = '#d8cb98', '#b8a878', '#6a6048', '#2c3460', '#3c4678'
        Zcloth([(.92, .3, .26), (.74, .62, .4), (.3, .84, .5), (-.4, 1.04, .6)], n0, folds=8, amp=.07, k=.06, skin=.6); Zt([(-.5, .74, .14), (0, .82, .4), (.5, .74, .14)], [.11, .15, .11], n1, .04, skin=.6)
        star = lambda r, k=.42: [(math.sin(i * .6283) * (r if i % 2 == 0 else r * k), math.cos(i * .6283) * (r if i % 2 == 0 else r * k)) for i in range(10)]
        for x, y, r in ((-.5, .42, .1), (.3, .46, .08), (-.16, .22, .07), (.6, .12, .1), (-.72, .04, .08), (.12, -.02, .1), (-.36, -.08, .07)): Zp([(x + a, y + b) for a, b in star(r)], .3, '#e0c050', (0, 0, .5), k=.01, op='paint', skin=.2, wet=.5)
        up = .12 * m.love + .1 * m.open - .02 * m.mad; reach(-1, [(.58, .66, .02), (.98, .36, .24), (.86, .56, .5)], [.17, .18, .17], n1, (.35, .25, .85), (0, .95, .05), y0, 'cup', 1.1, up, skin=.6, cuff='#d8d0bc', hold=lambda: [Zt([(0, .24, .2), (math.sin(a) * .1, .24 - math.cos(a) * .02, .2 + math.cos(a) * .1), (math.sin(a) * .17, .24 - math.cos(a) * .03, .2 + math.cos(a) * .17)], [.07, .05, .014], '#e0b030', .02, 2, skin=.2) for a in np.arange(5) * 1.2566]); reach(1, [(.58, .66, .02), (.98, .26, .24), (.7, .28, .62)], [.17, .18, .16], n1, (-.9, .22, .05), (0, 0, -1), y0, 'rest', 1.05, up * .5, skin=.6, cuff='#d8d0bc')
        Zt([(-.1, .7, -.02), (-.12, 1.05, .0)], [.15, .15], y1, .05)
        def head():                                    # the moon from the old engraving goochie sent: a crescent with a sleeping face in profile
            Zap(lambda x, y, z: np.maximum(np.sqrt(x * x + y * y + (z / .5) ** 2) - .92, .7 - np.sqrt((x - .80) ** 2 + y ** 2 + (z / 2.8) ** 2)) * .62, (-.95, -.95, -.5), (.95, .95, .5), y0, .05)
            [Zt([(.3, w * .77, 0), (.56, w * .7, .02), (.8, w * .5, .04)], [.14, .09, .012], y0, .06) for w in (-1, 1)]
            for x, y, r in ((-.7, .26, .08), (-.62, -.4, .1), (-.4, .62, .07), (-.8, -.08, .05), (-.24, -.74, .06), (-.55, .5, .04), (-.02, -.8, .035), (.3, -.74, .03), (-.74, .08, .03), (-.46, -.6, .045), (.34, .75, .035), (-.62, -.2, .03)): z = land((x, y, 0), (0, 0, 1))[2]; Zb((x, y, z + .02), (r, r, .045), y1, .012, op='cut', skin=.4); Zr((x, y, z - .012), r * 1.12, .017 + r * .08, y0, .01, (-y * 45, x * 45, 0), skin=.4)
            c = .05 * m.love - .05 * m.mad; h = .012 + .1 * m.open
            Zt([(.0, .42, .12), (.10, .27, .16), (.12, .17, .16)], [.15, .13, .11], y0, .08)                                    # forehead and the root of the nose
            Zt([(.10, .22, .18), (.23, .05, .2), (.35, -.07, .2)], [.075, .085, .08], y0, .05); Zb((.36, -.085, .2), (.095, .075, .09), y0, .04); Zb((.23, -.115, .28), (.085, .06, .07), y0, .03); Zb((.27, -.155, .3), (.04, .022, .045), y2, .012, op='cut', skin=0)
            Zb((.12, -.21, .16), (.13, .09, .16), y0, .05); Zb((.10, -.52 - h * .4, .14), (.17, .13, .17), y0, .06); Zb((-.24, -.14, .3), (.21, .2, .16), y0, .1)                 # upper lip, chin, cheek
            Zt([(-.08, -.27 + c, .36), (.08, -.275, .37), (.22, -.255, .3), (.27, -.27, .2)], [.018, .04, .05, .045], '#b8806c', .012, skin=.3); Zt([(-.06, -.30 + c - h * .5, .35), (.09, -.355 - h, .36), (.2, -.35 - h, .29), (.23, -.345 - h, .2)], [.018, .045, .052, .045], '#b8806c', .012, skin=.3)
            Zt([(-.13, -.265 + c * 1.5, .4), (-.02, -.30 + c * .5 - h * .4, .41), (.12, -.312 - h * .5, .41), (.30, -.305 - h * .5, .3)], [.01, .012 + h * .3, .014 + h * .45, .014 + h * .45], '#3a1a18', .008, op='cut', skin=0); Zt([(-.15, -.21 + c * 1.5, .4), (-.175, -.27 + c, .4), (-.15, -.33 + c, .38)], .01, y2, .012, op='cut', skin=0)
            # the eye: shut, a heavy lid and long lashes. Awake enough to talk, just
            e = np.array((-.15, .13, .27)); awake = m.name in ('talk', 'mad')
            if awake: Zeye(e, .16, '#5a6aa8', y1, m, -1, white='#eae4cc', pupil=(.34, .34), ir=.58, fat=1.16, look=(.2, -.1), bias=-.36 - .1 * m.mad, skin=.5); L = [(x, .13 + (.03 if m.mad else .02) + (x + .15) * (-.4 if m.mad else 0)) for x in (-.32, -.24, -.15, -.06, .02)]
            else: Zb(e, (.185, .15, .165), y1, .03, skin=.5); L = [(x, .035 + 2.4 * (x + .15) ** 2 + (.02 if m.love else 0)) for x in (-.32, -.24, -.15, -.06, .02)]
            P = [land((x, y, 0), (0, 0, 1)) for x, y in L]; Zt([p + (0, 0, .006) for p in P], [.012, .02, .022, .02, .014], '#2c2420', .006, 4, skin=0); C = curve(P, 4); [Zt([C[i], C[i] + ((i - 9) * .006, -.035, .03), C[i] + ((i - 9) * .009, -.05, .055)], [.012, .009, .003], '#2c2420', .004, 2, skin=0) for i in range(1, len(C), 2)]
            a = .03 * m.love - .05 * m.mad; B = [land((x, y, 0), (0, 0, 1)) for x, y in ((-.42, .22), (-.32, .34 + a * .5), (-.17, .385 + a), (-.02, .33 + a))]; Zt([p + (0, 0, .01) for p in B], [.012, .03, .036, .022], y2, .008, 5, skin=.4)
            z = land((-.36, -.1, 0), (0, 0, 1))[2]; Zb((-.34, -.1, z), (.12, .09, .08), '#d09070', .05, op='paint', skin=.5)
            Zt([(-.64, .6, 0), (-.36, .86, .02), (-.02, .98, 0)], [.17, .2, .13], n0, .04, skin=.6); Zt([(-.34, .92, 0), (-.5, 1.12, -.02), (-.82, 1.1, .0), (-.98, .86 + .05 * m.love, .06)], [.2, .15, .1, .05], n0, .06, skin=.6); Zt([(-.76, .46, .16), (-.46, .76, .26), (-.06, .9, .2), (.12, .94, .04)], .065, '#d8d0bc', .015, skin=.5); Zp([(a_, b) for a_, b in star(.13, .5)], .035, '#e8c850', (-1.0, .74 + .05 * m.love, .1), (0, 0, 10), k=.01, skin=0, wet=1.35)
        Zin((.0, 1.92, .06), head, turn=4 + m.turn, nod=0, tilt=-10 + m.tilt, s=1.04)

    @being('umbo', skin=lumpy, wash=.6, brush=.55, knead=.55, crack=.36, flecks=('#b8803c', '#6a9a98'), rim=(1, .5, .3), rim2=(.3, .9, 1))
    def _(m):                                          # there is nobody inside. She IS the saucer, and this is what she does with cows
        t0, t1, t2, y0, r0 = '#44707c', '#74989a', '#284a5c', '#d0a848', '#b8483c'; w = {'idle': 0, 'idle2': .05, 'blink': .02, 'talk': .08, 'love': .12, 'mad': -.1}[m.name]
        g0, g1, g2 = ('#ff9a5a', '#ffb070', '#ffd8a0') if m.mad else ('#ff9ac0', '#ffb4d0', '#ffe0ee') if m.love else ('#b8e85a', '#cdf078', '#f0ffc0')
        B = [(0, 1.7, -.08), (0, 1.0, -.08), (0, .35, -.06), (0, -.4, -.04)]; Zt(B, [.27, .42, .58, .78], g0, .04, 3, flat=.6, skin=0, wet=1.42)
        [Zt([(x * .2, 1.6, .06), (x * .5, .7, .16 + .1 * (1 - abs(x))), (x * .74, -.4, .3 * (1 - x * x * .8) + .06)], [.02, .035, .05], g1, .01, 3, op='paint', skin=0, wet=1.75) for x in (-.8, -.45, -.12, .22, .55, .86)]
        rise = {'idle': 0, 'idle2': .33, 'blink': .1, 'talk': .5, 'love': .2, 'mad': .7}[m.name]
        for i in range(4): y = 1.3 - ((i + rise) % 4) * .42; r = float(np.interp(y, (-.4, .35, 1, 1.7), (.80, .6, .44, .29))); Zr((0, y, -.07), r, .026, g2, .008, (82, 0, 0), sy=.62, skin=0, wet=1.75)      # rings of light, going up
        def cow():                                     # on her way
            c0, c1, pk = '#ece6da', '#2a2422', '#d89a94'; Zb((0, 0, 0), (.25, .165, .16), c0, .03, skin=.3); Zb((-.2, .02, 0), (.12, .14, .14), c0, .04, skin=.3); [Zb((x, y, z), (a, b, .1), c1, .012, op='paint', skin=.3) for x, y, z, a, b in ((-.06, .07, .13, .085, .07), (.14, -.02, .12, .06, .08), (-.24, -.02, .1, .05, .06))]
            for x, z, dx, dy in ((-.17, .08, -.07, -.2), (-.12, -.06, .0, -.24), (.13, .09, .02, -.23), (.18, -.05, .1, -.19)): Zt([(x, -.08, z), (x + dx * .5, -.08 + dy * .55, z + .01), (x + dx, -.08 + dy, z)], [.05, .036, .034], c0, .012, 3, skin=.3); Zb((x + dx * 1.03, -.09 + dy, z), (.042, .032, .042), c1, .008, skin=.2)
            Zb((0.02, -.15, .02), (.07, .05, .06), pk, .012, skin=.3); Zt([(-.3, .08, 0), (-.4, .12, .02), (-.44, .02, .04), (-.42, -.06, .04)], [.018, .014, .012, .03], c1, .008, 3, skin=.2)
            Zt([(.18, .06, .0), (.3, .13, .05)], [.1, .09], c0, .03, 1, skin=.3); Zb((.35, .15, .07), (.105, .1, .1), c0, .02, skin=.3); Zb((.42, .1, .12), (.085, .065, .08), pk, .012, skin=.3); [Zb((.45, .11, .12 + dz), (.014, .018, .014), c1, .004, op='paint', skin=0) for dz in (.05, .075)]
            for s in (-1, 1): Zb((.35 + s * .055, .19, .165), .03, '#f4f0e6', .006, skin=0, wet=.9); Zb((.355 + s * .055, .19, .195), .013, '#0a0808', .004, op='paint', skin=0, wet=.9); Zb((.34 + s * .13, .2, .03), (.06, .03, .025), c1 if s < 0 else c0, .008, (0, 0, s * 18), skin=.2); Zt([(.34 + s * .05, .235, .05), (.34 + s * .085, .3, .05)], [.02, .007], '#d8c890', .006, 1, skin=.1)
        Zin((-.03 + .02 * m.tilt * .2, .52 + rise * .1, .42), cow, tilt=14 + 6 * math.sin(rise * 9), turn=-8, s=1.12)
        for s in (-1, 1):
            for j, (x1, y1, x2, y2, h) in enumerate(((.8, 1.3, .96, .86, 1), (.70, 1.14, .92, .42, 1))):
                z = .08 + j * .2; e = np.array((s * (x2 + w * (1 - 2 * j) * .6), y2 + (.12 * m.love + .1 * m.open) * (1 - j) + .1 * (s > 0) - .06 * j * (s > 0), z + .2)); P = [(s * .5, 1.66, .04), (s * x1, y1 + .12, z), (s * (x2 - .1), (y1 + y2) / 2, z + .1), e, e + (s * h * .03, -.14, .04), e + (s * h * .13, -.18, .05), e + (s * h * .19, -.08, .05), e + (s * h * .14, -.02, .05)]; Q = [.115, .11, .1, .085, .072, .058, .045, .034]; Zt(P, Q, t1 if j else t0, .02, 6); Zt(P[4:], [r * 1.25 + .01 for r in Q[4:]], r0, .01, 6, op='paint'); [Zb(np.array(P[k]) + (0, 0, Q[k] * .92), (.045, .045, .025), y0, .008) for k in (1, 2, 3)]
        def head():
            Zb((0, 0, 0), (1.12, .33, .86), t0, .05); Zb((0, .08, 0), (.86, .3, .68), t1, .03); Zb((0, .3, .02), (.6, .56, .54), t0, .04); Zr((0, -.01, 0), .98, .07, t2, .02, (90, 0, 0), sy=.78, skin=.6); Zr((0, -.27, 0), .42, .055, y0, .015, (90, 0, 0), sy=.78, skin=.3, wet=.5)
            for i in range(13): a = (i - 6) / 6 * 1.45; k = (i + {'idle': 0, 'idle2': 1, 'blink': 1, 'talk': 0, 'love': 0, 'mad': 0}[m.name]) % 2; Zb((math.sin(a) * 1.05, .0, math.cos(a) * .82), .058, '#e05030' if m.mad else '#f080a0' if m.love else '#e8b040', .008, skin=0, wet=1.0 + .8 * (k or m.love or m.mad))
            Zeye((0, .36, .28), .34, '#c8a020', t1, m, m.mad, white='#e0c860', pupil=(.3, .3), ir=.5, fat=1.14, skin=.6)
            for x, y in ((-.5, .52), (.5, .5), (-.3, .8), (.32, .78)): p = land((x * .9, y, 0), (0, 0, 1)); Zb(p, .045, y0, .01, skin=.4)
            Zt([(0, .82, 0), (.03, 1.0, -.02), (-.02, 1.1, .0)], [.05, .03, .025], t2, .02); Zb((-.03, 1.13, 0), .06, '#e05030' if m.mad else '#e8b040', .01, skin=0, wet=1.7)
            gob(m, -.165, .77, .22, t1, r=.034, gape=.075, back=.05)
        Zin((0, 1.76, -.06), head, turn=5 + m.turn, nod=-6, tilt=7 + m.tilt * 1.2, s=.93)
