# The second batch of singles, after goochie's sheets of space puppets: kneaded, cracked clay with other colors worked through it,
# robes, stalks, medallions and hands that talk. Registered by cast.py.
import math, random
import numpy as np
from clay import *
from hands import paw, reach
DARK, GOLD = '#12080c', '#c8983c'

def unit(v): v = np.array(v, float); return v / max(np.linalg.norm(v), 1e-6)
def hand(p, d, col, side=1, s=1, n=3, spread=.55, curl=.25, tip=None, **o):      # a clay hand at wrist p, fingers toward d; side: where the thumb sits
    p, d = np.array(p, float), unit(d); v = unit(np.cross(d, (0, 0, 1))); w = unit(np.cross(v, d)); w = w if w[2] > 0 else -w
    Zt([p - d * .06 * s, p + d * .12 * s], [.085 * s, .125 * s], col, .05, 2, flat=.8, **o)
    for i in range(n):
        u = (i - (n - 1) / 2) / max(1, (n - 1) / 2); b = p + (d * .15 + v * u * .095) * s; m = b + (d + v * u * spread) * .16 * s + w * curl * .04 * s; t = m + (d * (1 - curl) + v * u * spread * .5 + w * curl) * .16 * s
        Zt([b, m, t], [.055 * s, .056 * s, .046 * s], col, .025, 3, **o)
        if tip: Zb(t, .05 * s, tip, .02, **o)
    b = p + (d * .06 + v * side * .1) * s; Zt([b, b + (d * .09 + v * side * .13) * s, b + (d * .2 + v * side * .17 + w * .05) * s], [.055 * s, .055 * s, .045 * s], col, .03, 3, **o)
def gob(m, y, z, w, lip, n=0, back=.16, gape=.11, r=.05, up=False, deep=False):              # a mouth: a rolled lip and what is dug out of it
    b = .09 if m.love else -.07 if m.mad else .02; h = .028 + gape * m.open; P = [(-w, y + b, z - back), (-w * .5, y - b * .25, z - back * .22), (0, y - b * .45, z), (w * .5, y - b * .25, z - back * .22), (w, y + b, z - back)]
    Zt(P, [r * .7 + h * .4, r + h, r + h * 1.1, r + h, r * .7 + h * .4], lip, .04)
    if deep: Zb((0, y - b * .3, z - .02), (w * .74, h * 1.05, .3), '#1c080e', .02, op='cut', skin=0, wet=.3)      # on a big belly the tubes below would leave shells
    else: [Zt([(x * .92, yy, zz + dz) for x, yy, zz in P], [h * .4, h, h * 1.1, h, h * .4], '#2a0c12', .02, op='cut', skin=0, wet=.4) for dz in (.05, -.07)]
    if n:                                              # every tooth is rooted in the lip where it stands, or it comes out through the chin
        W.tag = (0, 'teeth', 8); q = random.Random(n); m_ = np.array(W.M); u = -1 if up else 1
        for t in np.linspace(-.72, .72, n):
            i = t * 2 + 2; yy, zz = np.interp(i, range(5), [p[1] for p in P]), np.interp(i, range(5), [p[2] for p in P]); hl = np.interp(i, range(5), [h * .4, h, h * 1.1, h, h * .4]); e = np.array((t * w, yy - u * hl * .85, zz - .02)); l = min(.05 + h * .45, hl * 1.6) * q.uniform(.75, 1.1)
            Zt([e - (0, u * .008, 0), e + (q.uniform(-.015, .015), u * l, 0)], [.026, .006], '#e6d9ae', .01, skin=0, wet=.4); W.teeth.append(m_[:3, :3] @ (e - (0, u * .02, 0)) + m_[:3, 3])
        W.tag = None
    W.tag = (0, 'tongue', 0)
    if m.open > .5: Zb((0, y - h * .8, z - .06), (w * .45, h * .45, .1), '#a8404a', .02, skin=0, wet=.6)
    W.tag = None
def coin(p, r, col=GOLD, rot=(0, 0, 0), mid=None): Zb(p, (r, r, r * .4), col, .015, rot, skin=.2, wet=.45); Zr((p[0], p[1], p[2] + r * .3), r * .72, r * .16, col, .012, rot, skin=.1, wet=.5); mid and Zb((p[0], p[1], p[2] + r * .38), r * .36, mid, .01, skin=0, wet=.7)

def enter(being):
    @being('orgo', skin=lumpy, wash=.65, brush=.55, knead=1, flecks=('#c8883c', '#6a3a5c'), rim=(1, .5, .2), rim2=(.4, .5, 1))
    def _(m):                                          # a cyclops, soft inside
        c0, c1, c2, h0, h1 = '#b04a38', '#c8684a', '#7c2f30', '#6e5a40', '#8c7650'
        Zb((0, .3, -.02), (.74, .8, .52), c0, .1); Zt([(-.62, .86, -.05), (0, 1.0, -.08), (.62, .86, -.05)], [.24, .28, .24], c0, .1)
        lift = .08 * m.love - .05 * m.mad + .03 * m.open
        reach(-1, [(.68, .84, 0), (1.06, .34, .1), (.84, .36, .5)], [.2, .17, .15], c0, (-.5, .1, .85), (-.1, -1, 0), c0, 'fist', 1.3, n=3)
        def flower(): Zt([(.13, .16, .2), (.14, .32, .2), (.17, .56, .2)], .02, '#5a7a38', .008, 3, skin=0); [Zb((.17 + math.sin(a) * .07, .6 + math.cos(a) * .07, .2), (.055, .055, .03), '#d8b0c0', .012, skin=.1) for a in np.arange(6) * 1.047]; Zb((.17, .6, .235), .04, '#d8a030', .01, skin=0)
        reach(1, [(.68, .84, 0), (1.04, .46, .16), (.92, .7 + lift, .46)], [.2, .17, .14], c0, (-.1, 1, .1), (-.35, 0, 1), c0, 'tea', 1.2, n=3, hold=flower)      # soft inside
        q = random.Random(4)
        for row in range(6):                           # a hide vest of flakes
            y = .82 - row * .19
            for i in range(9): x = (i - 4 + .5 * (row % 2)) * .155; e = 1 - (x / .82) ** 2 - ((y - .3) / .95) ** 2; Zb((x, y + q.uniform(-.02, .02), .5 * math.sqrt(max(.05, e)) + .04), (.1, .14, .065), h1 if q.random() < .35 else h0, .008, (-22, x * 40, q.uniform(-12, 12)), skin=.2) if abs(x) < .68 else None
        for s in (-1, 1): Zt([(s * .3, .98, .28), (s * .56, .95, .1), (s * .66, .8, -.1)], [.1, .12, .1], h0, .04, skin=.8)
        Zt([(-.42, .98, .3), (0, .74, .56), (.42, .98, .3)], .035, '#3a2a20', .015, skin=.3); coin((0, .66, .62), .15, mid='#8a2a30')
        def head():
            Zb((0, .12, 0), (.62, .56, .5), c0, .1); Zb((0, -.24, .1), (.56, .32, .44), c0, .14)
            for x, y, x2, y2, r in ((-.36, .5, -.5, .84, .12), (.02, .6, .04, .96, .12), (.38, .5, .56, .8, .12)): Zt([(x, y, 0), ((x + x2) / 2 - .02, (y + y2) / 2, .02), (x2, y2, .03)], [r, r * .8, .03], '#c8a45c', .03, skin=.6)
            for s in (-1, 1): Zt([(s * .52, .1, 0), (s * .78, .2 + .06 * m.love - .06 * m.mad, .02), (s * .94, .16 + .1 * m.love - .1 * m.mad, .04)], [.14, .1, .025], c1, .05, flat=.6)
            Zeye((0, .17, .3), .3, '#7a4a20', c2, m, 1, white='#ddd4b4', pupil=(.25, .25), ir=.5, fat=1.16, skin=.7); Zt([(-.34, .46 + .06 * m.mad, .32), (0, .57 - .05 * m.mad, .42), (.34, .46 + .06 * m.mad, .32)], [.06, .1, .06], c1, .05)
            gob(m, -.32, .54, .36, c1); [Zt([(s * .2, -.33, .52), (s * .22, -.19, .57)], [.045, .012], '#e2d6ae', .012, skin=0, wet=.4) for s in (-1, 1)]
            [Zb((x, y, z), r, c1, .02) for x, y, z, r in ((-.5, -.12, .3, .05), (-.43, -.24, .4, .035), (.5, -.1, .3, .045), (.2, .55, .28, .04))]
        Zin((0, 1.58, .12), head, turn=-7 + m.turn, nod=2, tilt=-4 + m.tilt, s=1.0)

    @being('dibdab', skin=lumpy, wash=.6, brush=.55, knead=.9, flecks=('#d8a848', '#7a4a34'), rim=(1, .6, .25), rim2=(.4, .6, 1))
    def _(m):                                          # two opinions in one robe
        y0, y1, y2, r0, r1 = '#b8823c', '#d0a45a', '#6c4a2c', '#8e2c22', '#a83c2a'
        Zcloth([(.98, .3, .26), (.78, .62, .38), (.3, .76, .46), (-.4, 1.0, .58)], r0, folds=9, amp=.08, k=.06, skin=.7)
        for s in (-1, 1):                              # sleeves and a big shrug
            up = .1 * m.open + .1 * m.love; Zt([(s * .5, .74, 0), (s * .84, .38, .16), (s * .98, .36 + up * .4, .42)], [.17, .19, .2], r1, .07, skin=.7); Zt([(s * .95, .4, .42), (s * 1.03, .56 + up, .56)], [.09, .075], y0, .03); paw((s * 1.02, .6 + up, .6), (-s * .5, .05, .85), (.85, 0, -.5 if s < 0 else .5), y0, s, 1.1, 'thumb')
            Zt([(s * .08, .92, .3), (s * .2, .5, .47), (s * .24, -.3, .62)], .045, GOLD, .02, skin=.4, wet=.3)
        Zr((0, .92, .02), .32, .085, GOLD, .03, (84, 0, 0), skin=.5, wet=.25); coin((0, .68, .47), .15, mid='#2f7f8a')
        def one(s, big):
            def head():
                Zb((0, .06, 0), (.33, .25, .3), y0, .08); Zb((0, -.08, .26), (.27, .17, .26), y1, .08)
                for e in (-1, 1): Zeye((e * .17, .24, .14), .165, '#4a2c18' if s < 0 else '#2c4a4c', y2, m, e, white='#ddd4b4', pupil=(.34, .34), ir=.55, fat=1.17, look=(-s * .22 if not (m.love or m.mad) else 0, 0), bias=.2 if s > 0 else 0, skin=.6)
                gob(m, -.12, .5, .19, y1, r=.03, gape=.07, back=.14); [Zb((e * .05, .02, .5), (.018, .024, .04), DARK, .012, op='cut', skin=0) for e in (-1, 1)]
                [Zb((x, y, z), r, y2, .03, op='paint') for x, y, z, r in ((-.24, .0, .2, .05), (.26, -.02, .16, .045), (0, .28, -.1, .1))]
            top = (s * (.5 - .1 * m.love), 1.9 + .16 * (s > 0), .16); Zt([(s * .1, .8, 0), (s * .2, 1.15, .1), (s * .52, 1.42, .06), top], [.17, .145, .125, .135], y0, .05)
            [Zb((s * (.1 + .42 * t * t) + .09 * w, .98 + .75 * t, .15), (.05, .04, .05), y2, .03, op='paint') for t, w in ((.1, 1), (.35, -.6), (.6, .5), (.85, -.4))]
            Zin(top, head, turn=-s * 12 + m.turn, nod=4, tilt=s * 7 + m.tilt * (1 if s < 0 else -1), s=big)
        one(-1, 1.22); one(1, 1.12)

    @being('spindle', skin=lumpy, wash=.6, brush=.6, knead=.8, flecks=('#6f8a5c', '#a8503c'), rim=(1, .4, .3), rim2=(.5, .8, 1))
    def _(m):                                          # an urchin nobody hugs
        f0, f1, sp, sp2, b0 = '#b89a58', '#cdb478', '#a83428', '#d0683c', '#4c4a66'
        Zb((0, .1, 0), (.48, .7, .38), f0, .1); Zt([(-.42, .66, -.02), (0, .78, -.02), (.42, .66, -.02)], .16, f0, .08); Zt([(0, .7, 0), (0, 1.1, .04)], [.15, .13], f0, .06)
        [Zr((0, y, 0), r, .05, b0, .03, (88, 0, 4), sy=.8, skin=.8) for y, r in ((-.1, .47), (.1, .48), (.3, .47), (.5, .42))]
        up = .1 * m.love + .06 * m.open - .06 * m.mad
        for s in (-1, 1):
            Zt([(s * .44, .66, 0), (s * .72, .3, .16), (s * .84, .56 + up + .14 * (s > 0), .4)], [.115, .09, .08], f0, .05); [Zr((s * x, y, z), .1, .03, b0, .02, (0, s * 60, s * 50), skin=.7) for x, y, z in ((.62, .43, .12),)]; paw((s * .87, .62 + up + .14 * (s > 0), .44), (s * (.4 if s > 0 else .5), .85 if s > 0 else .6, .45), (-s * .5, .15, .85), f1, s, 1.0, 'open' if s > 0 else 'cup', tip=sp2)
        def head():
            Zb((0, 0, 0), (.5, .46, .44), f0, .06); q = random.Random(9); N = 74; puff = 1.12 if m.mad else .86 if m.love else 1
            for i in range(N):
                y = 1 - 2 * (i + .5) / N; a = i * 2.39996; r = math.sqrt(1 - y * y); d = np.array((math.cos(a) * r, y, math.sin(a) * r))
                if d[2] > .42 or (d[2] > .1 and abs(d[0]) < .5 and d[1] < .5 and d[1] > -.8) or d[1] < -.72: continue
                l = q.uniform(.4, .58) * puff; b = d * np.array((.46, .43, .4)); Zt([b, b + d * l * .5, b + d * l + (0, -.02, 0)], [.075, .05, .01], sp, .025, 2, skin=.6); Zb(b + d * l * .72, .045, sp2, .05, op='paint')
            for s in (-1, 1): Zeye((s * .2, .1, .32), .165, '#5a7a30', sp, m, s, white='#e0d8bc', pupil=(.22, .22), ir=.45, fat=1.16, bias=.18, skin=.6); Zt([(s * .06, .3 + .05 * (not m.mad), .42), (s * .22, .33, .42), (s * .38, .24 - .05 * (not m.mad), .3)], [.03, .045, .025], sp2, .03)
            gob(m, -.2, .43, .27, f1, 7, gape=.09); Zb((0, -.03, .45), (.05, .04, .05), f1, .04)
        Zin((0, 1.62, .1), head, turn=6 + m.turn, nod=3, tilt=5 + m.tilt, s=1.05)

    @being('bubo', skin=lumpy, wash=.6, brush=.55, knead=.9, flecks=('#8a5a6c', '#5c8a8c'), rim=(1, .5, .5), rim2=(.4, .8, 1))
    def _(m):                                          # it has seen your profile. All of it
        b0, b1, b2 = '#66698c', '#8c86a4', '#42466a'; C, RR = np.array((0, .92, 0)), np.array((.94, .92, .76)); Zb(C, RR, b0, .1)
        wv = .08 * m.love + .05 * m.open
        for s in (-1, 1): f = .16 * (s < 0); Zt([(s * .82, .8, .1), (s * 1.08, .5, .3 + f * .6), (s * 1.06 + f * .28, .74 + wv + (.2 if s > 0 else 0), .52 + f)], [.13, .11, .095], b0, .06); paw((s * 1.05 + f * .28, .8 + wv + (.2 if s > 0 else 0), .54 + f), (-s * .05, 1, .1), (-s * .25, 0, 1), b1, s, .84 if s < 0 else .95, 'horns' if s < 0 else 'peace')
        def on(x, y): u = (x / RR[0]) ** 2 + ((y - C[1]) / RR[1]) ** 2; return RR[2] * math.sqrt(max(0, 1 - u))
        for i, (x, y, r) in enumerate(((-.62, 1.2, .13), (-.56, .86, .11), (-.52, .5, .14), (-.14, .34, .12), (.27, .42, .15), (.62, .6, .12), (.76, .98, .11), (.6, 1.32, .13), (.05, .08, .1), (-.38, .14, .1), (.5, .16, .11), (-.3, 1.5, .11), (.24, 1.52, .1))):
            Zr((x, y, on(x, y) - .02), r * 1.15, .04, b1, .04, (-(y - .92) * 50, x * 55, 0)); Zeye((x, y, on(x, y) - .0), r, ('#8a5a20', '#3a6a7a', '#6a7a2c')[i % 3], b2 if i % 2 else b1, m, 1 if x > 0 else -1, look=(-x * .3, -(y - .95) * .3), white='#ddd4b8', pupil=(.32, .32), ir=.55, fat=1.17, bias=(.1, .3, 0, .2)[i % 4], skin=.6)
        t = m.tilt * .012
        for i, (x, y, r) in enumerate(((-.78, 2.12, .15), (-.38, 2.5, .17), (.06, 2.66, .19), (.48, 2.44, .16), (.8, 2.08, .14))): e = (x - t * y, y, .2); Zt([(x * .55, 1.62, .05), (x * .72, (1.62 + y) / 2, .16), (e[0], y - r * .7, .16)], [.12, .075, .08], b0, .05); Zeye(e, r, ('#8a5a20', '#6a7a2c', '#3a6a7a')[i % 3], b1, m, 1 if x > 0 else -1, look=(-x * .25, -.12), white='#ddd4b8', pupil=(.3, .3), ir=.52, fat=1.17, skin=.6)
        Zin((0, 1.06, .0), lambda: gob(m, 0, .8, .32, '#8a4c5c', gape=.12, r=.06, deep=True), tilt=m.tilt * .5)
        [Zb((x, y, on(x, y)), r, '#a87a5c', .02) for x, y, r in ((-.3, .72, .05), (.4, .8, .05), (.04, .66, .045), (-.05, 1.36, .05), (.42, 1.14, .04), (-.44, 1.02, .04))]

    @being('ossira', skin=lumpy, wash=.65, brush=.55, knead=.9, flecks=('#c87a3c', '#5c6a4c'), rim=(1, .45, .3), rim2=(.6, .5, 1))
    def _(m):                                          # she knew you would swipe right
        y0, y1, q0, r0, r1 = '#c49a3c', '#a87830', '#9c3430', '#7c3040', '#963c44'
        Zcloth([(1.0, .26, .24), (.82, .54, .36), (.3, .78, .48), (-.4, 1.04, .62)], r0, folds=7, amp=.06, k=.06, skin=.8)
        for x, y, z, r in ((-.42, .56, .4, .1), (-.62, .22, .38, .12), (-.2, .24, .53, .1), (.3, .5, .46, .11), (.56, .14, .44, .12), (.12, -.0, .6, .1)): Zb((x, y, z), (r, r, .06), '#c08a4c', .02, (0, x * 60, 0)); Zr((x, y, z + .05), r * .55, .025, '#4c6a6a', .015, (0, x * 60, 0), skin=.6)
        Zt([(-.56, .8, .1), (0, .92, .3), (.56, .8, .1)], [.1, .13, .1], r1, .05, skin=.8); [coin((x, .74 - .1 * (1 - (x / .4) ** 2), .44 - x * x * .6), .075 if x else .12, mid='#2f7f6a' if not x else None) for x in (-.34, -.18, 0, .18, .34)]
        up = .06 * m.love - .06 * m.mad + .03 * m.open
        Zt([(-.5, .72, .08), (-.84, .38, .28), (-.78, .52, .56)], [.17, .19, .18], r1, .06, skin=.8); Zt([(-.8, .5, .52), (-.86, .8 + up, .66)], [.075, .06], y0, .03); paw((-.86, .88 + up, .67), (-.1, 1, .15), (.3, 0, 1), y0, -1, 1.1, 'claw', n=3, claw='#4a3424', long=1.1)
        Zt([(.52, .74, .05), (.86, .3, .2), (.62, .1, .56)], [.17, .18, .17], r1, .06, skin=.8); paw((.52, .14, .64), (-.92, .3, .05), (0, -.1, -1), y0, 1, 1.0, 'rest', n=3, claw='#4a3424')
        Zt([(0, .85, 0), (.12, 1.2, .1), (.3, 1.52, .02), (.24, 1.82, .02)], [.17, .13, .125, .15], y0, .05); [Zr((x, y, z), .135, .025, y1, .02, (80, 0, a), skin=.8) for x, y, z, a in ((.06, 1.08, .07, -14), (.16, 1.26, .09, -18), (.25, 1.42, .05, -14))]
        def head():
            Zb((0, .04, 0), (.31, .32, .38), y0, .08); o = m.open * .16
            Zt([(0, .02, .26), (0, .05, .62), (0, -.05, .98), (0, -.27, 1.24)], [.19, .125, .085, .02], '#d2b050', .04, skin=.6, wet=.15); Zt([(0, -.08, .24), (0, -.1 - o * .5, .58), (0, -.18 - o, .9), (0, -.34 - o, 1.08)], [.14, .08, .055, .015], '#a88434', .015, skin=.6); Zt([(s0 := .13, -.03, .3), (.1, -.045, .62), (.07, -.13, .95)], .014, DARK, .012, op='cut', skin=0); Zt([(-.13, -.03, .3), (-.1, -.045, .62), (-.07, -.13, .95)], .014, DARK, .012, op='cut', skin=0)
            for s in (-1, 1): Zb((s * .1, .1, .5), (.02, .018, .05), DARK, .01, op='cut', skin=0); Zin((s * .2, .13, .12), lambda s=s: Zeye((0, 0, 0), .175, '#a84a1c', '#8a5c28', m, s, white='#ddd4b0', pupil=(.3, .3), ir=.55, fat=1.18, skin=.6), turn=s * 38); Zt([(s * .1, .3 - .05 * m.mad, .34), (s * .26, .34, .2), (s * .3, .3 + .05 * m.mad, -.02)], [.03, .05, .03], y1, .03)
            f = .12 * m.mad - .05 * m.love
            for i, (x, l, a) in enumerate(((0, .74, 78), (-.1, .7, 60), (.1, .72, 52), (-.06, .7, 38), (.09, .68, 26), (0, .62, 10), (-.12, .6, 92), (.13, .56, 8))): a = math.radians(a + f * 90); u = np.array((x * .9, math.sin(a), -math.cos(a))); b = np.array((x, .22, -.12)); Zt([b, b + u * l * .5 + (0, .05, 0), b + u * l + (0, -.05, 0)], [.085, .07, .025], q0 if i % 2 else '#b84c38', .02, 4, skin=.6)
        Zin((.24, 1.98, .06), head, turn=-52 + m.turn * 1.5, nod=4 - m.tilt, tilt=m.tilt * .5, s=1.02)

    @being('moloo', skin=lumpy, wash=.55, brush=.55, knead=.75, flecks=('#5a8a4c', '#b07a4c'), rim=(1, .5, .7), rim2=(.4, 1, .9))
    def _(m):                                          # no brain, lots of heart (none)
        t0, t1, t2, c0, tip = '#3c7a80', '#6aa098', '#2a5564', '#a8a070', '#c05a3c'; w = {'idle': 0, 'idle2': .05, 'blink': .02, 'talk': .08, 'love': .13, 'mad': -.08}[m.name]
        Zt([(0, 1.9, 0), (.02, 1.15, .06), (0, .6, .04), (0, -.3, .1)], [.36, .34, .36, .56], c0, .08); q = random.Random(3)
        for i in range(13): a = (i - 6) / 6 * 1.35; x, z = math.sin(a), math.cos(a); Zt([(x * .32, .7, z * .32 + .04), (x * .42 + w * .3, .42, z * .4 + .06), (x * .6 - w * .4, .1, z * .5 + .08), (x * .78, -.3, z * .6 + .1)], [.07, .085, .1, .1], ('#8a4c5c', c0, '#7a6a80')[i % 3], .025)
        for s in (-1, 1):                              # long arms with a curl at the end
            for j, (x1, y1, x2, y2, h) in enumerate(((.86, 1.16, 1.08, .72, 1), (.66, .92, .78, .3, -1))):
                z = .1 + j * .3; a = w * (1 if j else -1); e = np.array((s * (x2 + a), y2 + .3 * m.love * (1 - j), z + .2)); P = [(s * .42, 1.66, .06), (s * (x1 - .12), 1.5 - .2 * j, z), (s * (x1 + a * .5), y1, z + .06), e, e + (s * h * .07, -.14, .04), e + (s * h * .19, -.13, .06), e + (s * h * .2, -.02, .06), e + (s * h * .12, -.0, .06)]
                Zt(P, [.09, .095, .085, .075, .065, .055, .045, .03], t1, .025, 5); [Zb(p, .1, tip, .06, op='paint') for p in P[4:]]; [Zb(np.array(P[k]) + (0, 0, .075), (.04, .04, .025), '#d0bc88', .012) for k in (1, 2, 3)]
        def head():
            Zap(lambda x, y, z: np.maximum(np.sqrt((x / .98) ** 2 + (y / .72) ** 2 + (z / .84) ** 2) - 1, (-y - .02 - .05 * np.sin(np.arctan2(z, x) * 9)) / .72) * .72, (-1, -.12, -.88), (1, .74, .88), t0, .05); Zr((0, .02, 0), .93, .075, t1, .05, (90, 0, 0), sy=.86, skin=1)
            for i in range(26): a, e = q.uniform(-1.5, 1.5), q.uniform(.12, 1.3); d = np.array((math.sin(a) * math.cos(e) * .97, math.sin(e) * .71, math.cos(a) * math.cos(e) * .83)); Zb(d, q.uniform(.035, .085), ('#c08a4c', t1, t2)[i % 3], .03)
            for i in range(15): a = i / 15 * 6.283; x, z = math.sin(a) * .9, math.cos(a) * .78; Zt([(x, .02, z), (x * 1.02, -.13 - .04 * (i % 2), z * 1.02)], [.07, .03], t1, .04)
        for s in (-1, 1): Zeye((s * .18, 1.16, .34), .185, '#8a4a6c', '#8a8458', m, s, white='#ddd8bc', pupil=(.4, .4), ir=.68, fat=1.2, bias=-.14, skin=.6)
        Zin((0, .79, .01), lambda: gob(m, 0, .42, .15, '#b8906c', r=.035, gape=.06, back=.05), tilt=m.tilt)
        Zin((0, 1.88, -.1), head, turn=5 + m.turn, nod=-3, tilt=-5 + m.tilt * 1.3, s=1.02)
