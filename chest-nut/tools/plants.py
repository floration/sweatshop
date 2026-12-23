# The plants of the monster column, sculpted like everything in mobs.py ("-- plants" draws all, "-- mob_flytrap" one).
# Every one has an outline and an idea of its own. Uses the J helpers of insects.py too, its own start with Bt.
PLANTS = set()
def Btskin(p, n): return Znoise(p, 1.2, 0, (1, .35, 1)) * .011 + Znoise(p, 2.6, 1) * .004      # fibers that run upward
def Btany(name, turn=0, lean=0, **o):      # turn and lean pose the whole plant on its slab, so that it doesn't stand there like its own mirror image
    PLANTS.add(name); add = Zmob(name, **{'skin': Btskin, 'base': 'moss', 'wash': .65, 'brush': .7, 'mottle': .4, **o})
    def posed(f):
        def g():
            global ZM
            old = ZM; ZM = old @ Matrix(((1, lean, 0, -lean * 1.1), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1))) @ Rot(turn, 'Y'); f(); ZM = old
        return add(g)
    return posed
def Btabout(p, f, turn=0, nod=0, tilt=0): Zin(p, lambda: Zin((-p[0], -p[1], -p[2]), f), turn, nod, tilt)      # turns a finished part around p
def Btleaf(p, L, w, c, turn=0, nod=0, tilt=0, vein=None, jag=0, n=8, curl=0, fold=.25, t=.028, wet=.25, skin=.4, hole=None):      # grows up from p; tilt > 0 leans to the left, nod > 0 to the viewer, curl bends its tip forward
    half = lambda u: w * max(.02, math.sin(math.pi * min(1, .08 + .92 * u) ** .8)); bow = lambda x, y: curl * L * np.clip(y / L, 0, 1.1) ** 2 + fold * np.abs(x)
    E = [(half(i / n) * (1 - (jag if i % 2 else 0)), L * i / n) for i in range(n)]; pts = [*E, (0, L * 1.04), *[(-x, y - (.0 if not jag else .02)) for x, y in E[::-1]]]
    def f():
        Zp(pts, t, c, k=.015, rnd=.012, bow=bow, wet=wet, skin=skin)
        if vein: Zt([(0, L * u, curl * L * u * u + t * .8) for u in (0, .33, .66, .97)], [.034, .028, .02, .008], vein, .015, 4, skin=.1, wet=wet); [Zt([(0, L * u, curl * L * u * u + t), (s * half(u + .1) * .75, L * (u + .12), curl * L * (u + .12) ** 2 + fold * half(u + .1) * .75 + t)], [.018, .008], vein, .012, skin=.1) for s in (-1, 1) for u in (.2, .42, .64)]
        if hole: Zb((hole[0], hole[1] * L, 0), (hole[2], hole[2] * 1.4, .5), None, .01, op='cut')
    Zin(p, f, turn, nod, tilt)
def Btstem(P, r, c, thorns=0, tc=None, l=.13, seed=1, k=.03, n=6, **o):      # thorns wind around it
    Zt(P, r, c, k, n, **{'skin': .5, 'wet': .2, **o}); Q = Zcurve(P, 10); R = np.interp(np.linspace(0, 1, len(Q)), np.linspace(0, 1, max(2, np.size(r))), np.broadcast_to(r, max(2, np.size(r))))
    for i in range(thorns):
        j = int((i + .5) / thorns * (len(Q) - 1)); d = Q[min(j + 1, len(Q) - 1)] - Q[max(j - 1, 0)]; d /= np.linalg.norm(d); a = np.cross(d, (.3, .2, 1)); a /= np.linalg.norm(a); b = np.cross(d, a); g = (i * 2.4 + seed) % 6.283; v = a * math.cos(g) + b * math.sin(g); v = v if v[2] > -.6 else -v; p = Q[j]; Zt([p + v * R[j] * .7, p + v * (R[j] + l) + (0, .03, 0)], [R[j] * .45 + .012, .006], tc or c, .015, skin=0, wet=.4)
def Btroots(c, r=.09, y=.4, X=(-1.1, -.62, -.2, .3, .75, 1.15), z=.45, w=.12, skin=.6):      # run out over the slab and end in it
    for i, x in enumerate(X): e = z * (.5 + .5 * math.cos(x * 1.2)) + .12 * (i % 2); Zt([(x * w, y, .0), (x * .45, y * .5 + .04, e * .5), (x * .8, .06, e * .9 + .05), (x, -.02, e + .12 * (1 if i % 2 else -.4))], [r * 1.3, r, r * .75, r * .3], c, .05, 6, skin=skin)
def Btmaw(r, d, n, l=.4, col='#5a1820', teeth=JBONE, sy=1, r1=.036):      # a round mouth that looks along z
    Zb((0, 0, .02), (r, r * sy, d), col, .03, op='cut', skin=0, wet=.7); Zb((0, 0, -d * .6), (r * 1.2, r * 1.2 * sy, .07), Zdark, .02, skin=0)
    for i in range(n): a = 6.283 * (i + .5) / n; q = 1 + .25 * math.sin(i * 2.7); Zt([(math.cos(a) * r * 1.02, math.sin(a) * r * sy * 1.02, .0), (math.cos(a) * r * (1 - l * q), math.sin(a) * r * sy * (1 - l * q), .05)], [r1, .006], teeth, .012, skin=0, wet=.5)

@Btany('flytrap', base='mud')
def _():      # three heads, one of them is eating
    c, d, r = '#7c8c4c', '#56683c', '#8c3438'
    def trap():
        Zb((0, 0, -.08), (.62, .5, .42), c, .04, wet=.4); Zb((0, .0, .26), (.53, .29, .5), r, .03, op='cut', skin=.2, wet=.9); [Zt([(s * .2, .1, -.1), (s * .3, -.08, -.1)], .03, '#6c2430', .04, op='paint', skin=0) for s in (-1, 1)]
        for w in (1, -1):      # long fingers of both lids, those below reach further out
            P = Zcurve([(-.54, .02, .12), (-.36, .25 * w, .2), (0, .32 * w, .25), (.36, .25 * w, .2), (.54, .02, .12)], 5); Zt(P, .05, '#a88a58', .02, 1, skin=.2); q = np.linspace(1, len(P) - 2, 9 if w > 0 else 8)
            for u in q: p = np.array([np.interp(u, range(len(P)), P[:, j]) for j in range(3)]); Zt([p, p + (p[0] * .16, -w * .12, .13), p + (p[0] * .05, -w * .27, .16)], [.036, .028, .005], '#d0c48c', .012, 4, skin=0, wet=.4)
    Btstem([(0, .2, -.1), (.12, .8, -.3), (-.05, 1.4, -.25), (0, 1.85, -.05)], [.16, .13, .12, .15], d); Zin((0, 2.08, .22), trap, nod=6, s=1.1); Jskull((0, 2.0, .56), .27, 'oldbone', 14, 6, 12, 4)
    for s, y, t, z in ((-1, 1.2, 14, .36), (1, 1.0, -18, .44)): Btstem([(s * .1, .2, 0), (s * .62, .3, .0), (s * .92, y - .5, .0), (s * .82, y - .1, .12)], [.12, .1, .09, .11], d); Zin((s * .82, y, z), trap, turn=s * 16, tilt=t, nod=6, s=.7)
    for x, tl, L, n in ((-.3, 74, 1.0, 20), (.3, -76, 1.0, 20), (-.1, 34, .75, 50), (.15, -30, .75, 52)): Btleaf((x, .14, .1), L, .2, d, tilt=tl, nod=n, vein=c, curl=.1)
    Zb((0, .1, .05), (.4, .22, .3), d, .08)

@Btany('pitcher', turn=-12, lean=.13, base='mud')
def _():      # soup
    c, r, d, a = '#8c8448', '#84383a', '#5c6438', '#a8a83c'
    Zt([(0, .1, -.05), (0, .5, .02), (0, 1.0, .04), (0, 1.5, -.02), (0, 1.86, -.04)], [.24, .54, .64, .52, .5], c, .05, 6, wet=.5)
    q = random.Random(5); [Zb((x, y, .3), (q.uniform(.04, .1), q.uniform(.1, .24), .5), r, .06, (0, 0, q.uniform(-25, 25)), op='paint', skin=.5, wet=.5) for x, y in [(q.uniform(-.55, .55), q.uniform(.35, 1.7)) for _ in range(26)]]
    def rim(): Zr((0, 0, 0), .5, .12, r, .03, wet=.8, sy=.95, skin=.3); [Zt([(math.cos(t) * .42, math.sin(t) * .4, .08), (math.cos(t) * .6, math.sin(t) * .57, .06)], .02, '#5c2028', .015, op='paint', skin=0, wet=.8) for t in np.arange(26) * .2417]; Zb((0, 0, .06), (.43, .41, .34), '#4c2024', .03, op='cut', skin=0, wet=.7); Zb((0, 0, -.2), (.44, .42, .09), a, .02, skin=0, wet=1); [Zb((x, y, -.12), r1, a, .02, skin=0, wet=1) for x, y, r1 in ((-.24, -.1, .06), (-.16, -.2, .04), (.26, .1, .05))]
    Zin((0, 1.92, .16), rim, nod=-48); Jskull((-.1, 2.02, .14), .3, 'moss bone', -14, -8, 16, 10)
    Zt([(.1, 1.55, .12), (.13, 1.9, .16), (.2, 2.19, .2)], [.05, .045, .055], '#a0a078', .015, 4, skin=.1); Zb((.21, 2.2, .21), .075, '#b8b888', .02, skin=.1); Zt([(.21, 2.2, .21), (.31, 2.06, .46), (.33, 1.84, .65)], [.055, .045, .06], '#b8b888', .015, 4, skin=.1); Zin((.33, 1.84, .66), lambda: Zbonehand('#c0c090', -1, .9), tilt=4)      # climbs out: his left arm comes up from the soup and hangs over the rim, thumb toward his middle
    Btleaf((-.08, 2.12, -.42), .84, .5, c, turn=-24, tilt=24, nod=8, vein=r, curl=.4, fold=.2, wet=.5); Zt([(0, 1.7, -.42), (0, 2.2, -.42)], [.14, .08], c, .05)
    for s in (-1, 1):
        P = [(s * .2, 1.56, .5), (s * .26, 1.1, .66), (s * .22, .6, .56), (s * .1, .25, .3)]; Zt(P, [.045, .06, .05, .03], d, .02, 5); [Zt([p, p + (s * .1, .02, .09)], [.03, .006], d, .012, skin=0) for p in Zcurve(P, 4)[1:-2]]
        y = .82 if s < 0 else .2; Btstem([(s * .2, .15, .0), (s * .7, .12, .1), (s * 1.06, .1, .1)], .05, d); Zt([(s * 1.06, .1, .12), (s * 1.02, y, .14), (s * 1.0, y + .34, .12)], [.1, .22, .17], c, .03, wet=.5); Zin((s * 1.0, y + .4, .16), lambda: (Zr((0, 0, 0), .16, .05, r, .02, wet=.8, skin=.2), Zb((0, 0, .04), (.13, .13, .16), Zdark, .02, op='cut', skin=0)), nod=-48); Btleaf((s * 1.0, y + .42, -.02), .3, .16, c, nod=10, curl=.35, tilt=-s * 8)
    Btroots(d, .07, .25)

@Btany('rafflesia', base='gore')
def _():      # smells like it looks
    c, w, d, r = '#7c3a34', '#a87c5c', '#54302c', '#5c2426'
    def bloom():
        q = random.Random(3)
        for i in range(5):
            a = math.pi / 2 + i * 1.2566; x, y = math.cos(a) * .74, math.sin(a) * .74
            def petal(i=i):
                Zb((0, .04, 0), (.54 + .05 * (i % 2), .52, .17), c, .05, wet=.5, skin=1.6); Zb((q.uniform(-.12, .12), .6, .0), (.16, .12, .4), None, .12, op='cut'); Zt([(0, -.2, .17), (0, .1, .19), (.03, .45, .1)], [.07, .04, .02], r, .06, op='paint'); [Zb((u, v, .16 - .25 * (u * u + v * v)), (e * 1.5, e * .7, .035), w, .05, (0, 0, q.uniform(-60, 60)), skin=1, wet=.4) for u, v, e in [(q.uniform(-.4, .4), q.uniform(-.25, .38), q.uniform(.03, .1)) for _ in range(9)]]
            e = (1, .72, 1.06, .95, 1.1)[i]; Zin((x * e, y * e, -.1 + .04 * (i % 2)), petal, tilt=math.degrees(a) - 90 + (0, 9, -6, 5, -8)[i], nod=(0, 34, -6, 0, 12)[i], s=e)      # one is wilting, none like the other
        Zr((0, 0, .06), .47, .17, c, .05, wet=.6, skin=.8); [Zt([(math.cos(a) * .4, math.sin(a) * .4, .2), (math.cos(a) * .6, math.sin(a) * .6, .16)], [.02, .035], r, .03, op='paint') for a in np.arange(17) * .3696]; Btmaw(.4, .42, 13, .42, r, r1=.05); [Zt([(math.cos(a) * .27, math.sin(a) * .27, -.12), (math.cos(a) * .12, math.sin(a) * .12, -.02)], [.035, .005], JBONE, .01, skin=0, wet=.5) for a in np.arange(8) * .785]
    Zin((-.08, 1.36, .06), bloom, nod=-8, turn=28, tilt=17)
    Btstem([(0, .0, -.2), (0, .4, -.28), (0, .8, -.36)], [.34, .26, .24], d); Btroots(d, .1, .42)
    for x, y, z, r1 in ((-.92, .22, .4, .2), (.98, .18, .36, .17), (.72, .12, .55, .11)):      # buds like cabbages
        Zb((x, y, z), (r1, r1 * 1.05, r1), '#7c4038', .02, wet=.4); [Zt([(x + r1 * 1.0 * math.sin(a), y - r1 * .5, z + r1 * .6 * math.cos(a)), (x + r1 * 1.0 * math.sin(a), y + r1 * .3, z + r1 * .85 * math.cos(a)), (x, y + r1 * 1.05, z + r1 * .1)], [.02, .022, .012], d, .015, 4, skin=0) for a in (-1.1, -.4, .4, 1.1)]

@Btany('mandrake', turn=-14, lean=-.13, base='dirt', skin=Zbark)
def _():      # don't pull it out
    c, d, l, v = '#a07c58', '#7c5c40', '#5c7440', '#94a060'
    Zt([(0, .82, .0), (.02, 1.2, .04), (0, 1.62, .04), (0, 1.94, .08)], [.27, .36, .36, .42], c, .08, 6, skin=.5)
    for s in (-1, 1):
        X, k0 = (.44, .3) if s < 0 else (.72, .5); Zt([(s * .14, .85, .0), (s * (.4 + .18 * (s > 0)), .56, .16), (s * k0, .3, .1 - .1 * (s > 0)), (s * X, .05, .26)], [.19, .15, .11, .08], c, .06, 6, skin=.6); [Zt([(s * X, .1, .24), (s * (X + x), .04, .24 + z), (s * (X + x * 1.7), .0, .24 + z * 1.6)], [.06, .045, .01], d, .02, 4, skin=.4) for x, z in ((-.1, .2), (.12, .16), (.26, .0))]      # it backs away
        if s < 0:      # one hand on its head while it screams, the other one on its belly
            Zt([(s * .26, 1.42, .06), (s * .66, 1.18, .14), (s * .92, 1.4, .26), (s * .62, 1.72, .42)], [.15, .12, .1, .08], c, .05, 7, skin=.5)
            for y, x, e in ((.0, .34, 1.98), (-.05, .28, 1.86), (-.09, .27, 1.74)): Zt([(s * .62, 1.72 + y * .5, .42), (s * .48, (1.74 + e) / 2, .5), (s * x, e, .5)], [.055, .045, .02], d, .015, 4, skin=.3)
        else:
            Zt([(.26, 1.44, .06), (.72, 1.3, .06), (.82, 1.0, .2), (.38, 1.0, .46)], [.15, .12, .1, .085], c, .04, 7, skin=.5)
            for y, x, e in ((.05, .02, 1.1), (.0, -.04, .99), (-.05, .02, .88)): Zt([(.4, 1.0 + y, .47), (.2, (1.0 + e) / 2 + y * .5, .53), (x, e, .45)], [.055, .045, .02], d, .015, 4, skin=.3)
            Zt([(.4, 1.04, .46), (.33, 1.17, .5), (.24, 1.25, .46)], [.05, .042, .018], d, .015, 4, skin=.3)
        Zb((s * .17, 2.06, .46), (.095, .13, .16), Zdark, .03, (0, 0, s * 22), op='cut', skin=0); Zt([(s * .05, 2.14, .47), (s * .2, 2.27, .42), (s * .34, 2.24, .3)], [.04, .05, .03], d, .03, skin=.4)
    Zb((0, 1.7, .46), (.135, .24, .24), Zdark, .03, op='cut', skin=0); Zr((0, 1.7, .4), .15, .04, d, .04, sy=1.65, skin=.4); Zteeth([(-.09, 1.88, .47), (.09, 1.88, .47)], 3, .08, r=.026); Zt([(0, 1.98, .5), (0, 2.1, .48)], [.045, .03], c, .03)
    for y, w in ((1.42, .3), (1.22, .33), (1.0, .27)): Zt([(-w, y + .03, .16), (0, y - .03, .4), (w, y + .02, .16)], .016, '#5c4030', .02, op='paint', skin=.3)
    for x, y, z, dx, dy in ((-.3, 1.05, .15, -.24, -.14), (.32, 1.1, .1, .26, -.1), (-.34, 1.3, .1, -.2, .02), (.33, .92, .1, .2, -.12)): Zt([(x, y, z), (x + dx * .6, y + dy * .4, z + .06), (x + dx, y + dy, z + .08)], [.05, .03, .006], d, .025, 4, skin=.2)
    for tl, L, w, n in ((70, .86, .2, 8), (-44, .7, .18, 10), (40, .84, .2, -6), (-18, .82, .2, -4), (12, .7, .19, 4), (102, .7, .16, 20), (-98, .74, .17, 16)): Btleaf((-.004 * tl, 2.22, .02), L, w, l, tilt=tl, nod=n, vein=v, jag=.16, n=9, curl=.22)

@Btany('cactus', base='dirt')
def _():      # somebody leaned on it
    c, d, s0 = '#6c8458', '#4c6444', '#d0c098'
    def column(x, z, y0, y1, r, ribs):
        def fn(X, Y, Z): a = np.arctan2(X, Z); t = np.clip(Y, y0 + r, y1 - r); return np.sqrt(X * X + Z * Z + (Y - t) ** 2) - r - .1 * r * np.cos(a * ribs)
        Zap(fn, (-r * 1.12, y0, -r * 1.12), (r * 1.12, y1, r * 1.12), c, .05, M=At(x, 0, z), wet=.25, skin=.5)
        for i in range(ribs):
            a = 6.283 * i / ribs
            if math.cos(a) < -.35: continue
            for j in range(int((y1 - y0 - r) / .21)):
                y = y0 + r * .5 + .21 * j + .1 * (i % 2); k = math.sqrt(max(.05, 1 - (max(0, y - (y1 - r)) / r) ** 2)); p = np.array((x + math.sin(a) * r * 1.08 * k, y, z + math.cos(a) * r * 1.08 * k))
                if abs(p[0]) < .37 and 1.28 < y < 2.14 and x == 0: continue
                Zb(p, .035, '#b8a878', .01, skin=0); [Zt([p, p + np.array((math.sin(a + u) * .15, v, math.cos(a + u) * .15))], [.014, .004], s0, .006, skin=0) for u, v in ((-.6, .07), (.6, .05), (0, -.06))]
    column(0, -.05, -.1, 2.52, .52, 10)
    Zt([(-.4, .96, -.05), (-.84, .98, -.02), (-.98, 1.2, .0)], [.22, .23, .22], c, .05, wet=.25); column(-.98, 0, 1.0, 2.05, .24, 7); Zt([(.4, 1.3, -.05), (.82, 1.28, .0), (1.0, 1.1, .02)], [.2, .21, .2], c, .05, wet=.25); column(1.02, .02, .42, 1.3, .22, 7)
    Zb((0, 1.72, .5), (.34, .44, .34), '#3c2c24', .05, op='cut', skin=0); Zr((0, 1.72, .4), .36, .075, d, .05, sy=1.22, skin=.6); Jskull((0, 1.74, .38), .42, 'yellow bone', -8, 6, 14, -7)
    [Zt([(math.cos(a) * .37, 1.72 + math.sin(a) * .45, .44), (math.cos(a) * .27, 1.72 + math.sin(a) * .34, .62)], [.026, .005], s0, .01, skin=0, wet=.4) for a in np.arange(13) * .4833 + .2]
    [Btleaf((0, 2.46, -.02), .3, .1, '#a84440', tilt=t, nod=n, curl=.3, wet=.4) for t, n in ((60, 20), (24, 30), (-24, 30), (-60, 20), (0, -10), (40, -20), (-40, -20))]; Zb((0, 2.54, .04), .07, '#c8a050', .02, skin=0)
    [Btleaf((-.98, 2.02, 0), .2, .07, '#a84440', tilt=t, nod=16, curl=.3, wet=.4) for t in (40, 0, -40)]
    for x, z, r in ((-.75, .45, .13), (.66, .5, .11), (1.12, .4, .09)): Zb((x, .03, z), (r * 1.4, r, r), '#74583e', .04)

@Btany('sunflower', base='dirt')
def _():      # it doesn't follow the sun
    y0, y1, k, g, d = '#b88434', '#8c5c2c', '#3c2820', '#64703c', '#4c5830'
    Btstem([(.3, .0, -.2), (.55, .8, -.34), (.5, 1.7, -.42), (.22, 2.42, -.3), (.0, 2.3, .06)], [.17, .14, .13, .14, .17], g, 0)
    def head():
        q = random.Random(11)
        for ring, (n, L, z, c) in enumerate(((13, .62, -.06, y1), (14, .56, .0, y0))):
            for i in range(n): a = 360 * (i + .5 * ring) / n + q.uniform(-7, 7); t = math.radians(a); l = L * q.uniform(.72, 1.1); Btleaf((-math.sin(t) * .5, math.cos(t) * .5, z), l, .13, c, tilt=a, nod=q.uniform(-14, 22), curl=q.uniform(-.1, .4), vein=y1 if ring else None, n=6, t=.024)
        Zb((0, 0, -.08), (.62, .62, .2), g, .04); Zb((0, 0, .02), (.57, .57, .19), k, .03, skin=.6)
        for i in range(120):      # seeds in a spiral, as in nature, and then teeth
            r = .56 * math.sqrt((i + 45) / 165); a = i * 2.39996; Zb((math.cos(a) * r, math.sin(a) * r, .03 + .17 * math.sqrt(max(0, 1 - (r / .6) ** 2))), (.032, .032, .035), '#7c5c3c' if i % 3 else '#a48858', .008, skin=0, wet=.3)
        Zin((0, 0, .15), lambda: Btmaw(.3, .34, 10, .5, '#5a1c20', r1=.06))
    Zin((-.12, 1.74, .4), head, nod=10, turn=-10)
    Btleaf((.55, .95, -.3), .95, .3, g, tilt=-112, nod=16, vein='#94985c', jag=.14, curl=.2, hole=(.1, .5, .05)); Btleaf((.5, .62, -.28), 1.2, .32, g, tilt=104, nod=14, vein='#94985c', jag=.14, curl=.16, hole=(-.1, .62, .06)); Btroots(d, .08, .3, (-.7, -.2, .15, .6, 1.0), w=.6)

@Btany('briar', base='ash')
def _():      # what's left of the prince
    c, d, t, r = '#74503c', '#5c4038', '#b89c74', '#782834'
    Jskull((0, 1.4, .3), .62, 'oldbone', 8, 2, 12, -8)
    q = random.Random(21)
    for i, (R, rx, ry, rz, x, y) in enumerate(((.98, 12, 8, 0, 0, 1.4), (.9, 62, 20, 10, 0, 1.36), (.92, -58, -24, 0, 0, 1.4), (.95, 8, 66, 0, 0, 1.4), (.94, 20, -62, 0, .02, 1.42), (.72, -20, 24, 0, -.12, 1.5), (1.0, 84, 6, 14, 0, 1.0))):
        def ring(R=R, i=i):
            P = [(math.cos(a) * R * (1 + .07 * math.sin(3 * a + i)), math.sin(a) * R * (1 + .06 * math.cos(2 * a + i)), .06 * math.sin(4 * a + i)) for a in np.linspace(0, 6.283, 17)]; Btstem(P, .07 + .012 * (i % 3), c if i % 2 else d, 17, t, .15, i, .015, 3)
        Zin((x, y, -.12), ring, ry, rx, rz, .92)
    for x, s in ((-.9, -1), (-.35, -1), (.4, 1), (.95, 1)): Btstem([(x * .55, .75, .0), (x * .75, .4, .25), (x, .1, .3), (x + s * .3, .0, .4)], [.09, .08, .07, .03], d, 7, t, .12, abs(x))
    for x, y, z, e in ((-.82, 1.92, .35, 1), (.86, 1.02, .5, .9), (.42, 2.24, .2, .75), (-.72, .72, .62, .7)):      # its roses
        def bud():
            for u, n, o, w, z in ((.15, 5, 0, .15, .0), (.09, 4, .4, .12, .07), (.03, 3, .9, .085, .13)):
                for a in np.arange(n) * 6.283 / n + o: Zin((math.cos(a) * u, math.sin(a) * u, z), lambda: (Zb((0, 0, 0), (w, w * .85, .07), '#74242e', .006, wet=.3, skin=.3), Zb((0, -.25 * w, .06), (w * .8, w * .75, .06), '#4c1820', .015, op='cut', skin=0)), tilt=math.degrees(a) - 90)
            [Btleaf((0, 0, -.06), .32, .1, '#546038', tilt=a, nod=10, n=6) for a in (110, -120)]
        Zin((x, y, z), bud, turn=x * 20, nod=-(y - 1.4) * 20, s=e * 1.15)

@Btany('rose', base='dirt')
def _():      # a snake that thinks it's a flower
    r, r1, r2, g, d = '#782630', '#8c3038', '#54202a', '#5c6c40', '#445030'
    Btstem([(1.05, .1, .1), (.5, .14, .42), (-.3, .15, .46), (-.85, .3, .12), (-.5, .72, -.22), (.25, .82, -.2), (.55, 1.2, -.24), (.1, 1.6, -.26), (.0, 2.0, .0)], [.03, .11, .15, .16, .16, .15, .14, .13, .15], g, 26, '#a8845c', .14, k=.015)
    def bloom():
        for a in (18, 90, 162, 234, 306): Btleaf((0, 0, -.16), .96, .15, g, tilt=a, nod=6, curl=.12, vein=d)
        for u, n, o, z, w, c in ((.5, 5, .3, -.06, .38, r2), (.42, 5, .95, .06, .34, r), (.3, 5, .35, .16, .27, r1), (.2, 4, .8, .24, .2, r)):
            for j in range(n): a = 6.283 * j / n + o; Zin((math.cos(a) * u, math.sin(a) * u, z), lambda: (Zb((0, 0, 0), (w, w * .92, .13), c, .012, wet=.5, skin=.6), Zb((0, -.3 * w, .13), (w * .95, w * .9, .1), r2, .06, op='cut', skin=.3, wet=.5)), tilt=math.degrees(a) - 90 + 9 * math.sin(j * 2.3 + n), nod=8 * math.sin(j * 1.7))
        Zin((0, 0, .32), lambda: Btmaw(.25, .34, 11, .5, '#3c1018', r1=.045))
    Zin((.0, 2.02, .24), bloom, nod=6, turn=-8, tilt=8, s=.95)
    Btleaf((.52, 1.2, -.2), .62, .22, g, tilt=-66, nod=12, vein='#8c9458', jag=.15, n=11, curl=.2); Btleaf((-.46, .74, -.16), .66, .23, g, tilt=52, nod=10, vein='#8c9458', jag=.15, n=11, curl=.2)
    for x, z in ((-.55, .62), (.2, .66), (.75, .55)): Btleaf((x, .03, z), .2, .1, r2, nod=78, tilt=x * 90, curl=.2, n=6)      # it is shedding

@Btany('belladonna', turn=22, lean=.1, base='stone')
def _():      # wears its own flower
    c, d, g, b = '#54404c', '#3c2c38', '#5c6844', '#2c2430'
    Zcloth([(1.7, .28, .24), (1.2, .46, .36), (.6, .74, .5), (.08, 1.0, .62)], c, folds=5, amp=.16, jag=.4, seed=2, skin=.5, wet=.35); [Jline([(x * .3, 1.5, .3), (x * .62, .9, .45), (x * .95, .4, .55)], d, .024) for x in (-.9, -.45, 0, .45, .9)]
    def hood():
        Zcloth([(2.52, .12, .12), (2.36, .36, .34), (2.0, .47, .46), (1.5, .68, .52)], c, folds=5, amp=.14, jag=.26, seed=4.4, skin=.4, wet=.35); Zb((0, 1.94, .46), (.27, .34, .34), Zdark, .05, op='cut', skin=0); Zb((0, 1.93, .22), (.2, .25, .14), b, .04, skin=.2); Jglare(.1, 1.98, .37, .04, b, 'eye violet')
        Btstem([(-.06, 2.4, .0), (-.2, 2.64, -.05), (-.52, 2.72, -.04), (-.72, 2.54, .0), (-.62, 2.42, .03)], [.09, .065, .05, .035, .015], g, 5, None, .09, -1); Btstem([(.06, 2.42, .0), (.16, 2.62, -.05), (.34, 2.7, -.04)], [.08, .06, .045], g, 3, None, .09, 1); Zb((.35, 2.7, -.04), (.03, .055, .045), '#a8a07c', .01, skin=0)      # one horn is snapped off
        [Btleaf((0, 2.46, .02), l, .13, g, tilt=a, nod=n, curl=.3, vein='#8c9464') for a, n, l in ((112, 30, .62), (-124, 26, .46), (34, 74, .55), (-38, 74, .5))]
    Btabout((0, 1.6, 0), hood, turn=6, nod=6, tilt=-9)
    for s in (-1, 1):      # its arms are twigs full of berries, one hangs down with its load, the other one is offering some
        if s < 0: Btstem([(-.38, 1.56, .1), (-.72, 1.36, .24), (-.96, .98, .34), (-.94, .6, .44)], [.08, .07, .06, .045], g); Btleaf((-.74, 1.36, .22), .42, .15, g, tilt=66, nod=6, vein='#8c9464', curl=.25)
        else: Btstem([(.4, 1.62, .1), (.74, 1.5, .3), (.98, 1.62, .5), (1.04, 1.46, .6)], [.08, .07, .06, .045], g); Btleaf((.74, 1.5, .28), .5, .17, g, tilt=-128, nod=6, vein='#8c9464', curl=.25); Btleaf((.98, 1.62, .48), .36, .13, g, tilt=-24, nod=6, vein='#8c9464', curl=.25)
        for x, y, z in ((.94, .42, .5), (.78, .58, .5), (1.08, .62, .46), (.9, .76, .48), (.7, .78, .46)) if s < 0 else ((1.02, 1.12, .62), (.88, 1.28, .62), (1.16, 1.3, .58)): [Zt([(s * x, y + .1, z), (s * x + math.cos(a) * .15, y + .06 + math.sin(a) * .07, z + .05)], [.04, .006], g, .015, skin=0) for a in np.arange(5) * 1.2566 + .3]; Zb((s * x, y, z + .03), .115, '#3c2c44', .01, skin=0, wet=1)

@Btany('ivy', base='stone')
def _():      # the cross is only holding it up. or the other way round
    s0, s1, v = '#94908a', '#74706c', '#5c4a34'; G = ('#5c7444', '#4c6038', '#74844c', '#8c6c3c')
    Zx((0, .12, -.25), (.62, .16, .32), s1, .03, rnd=.05); Zx((0, 1.4, -.28), (.21, 1.36, .15), s0, .03, rnd=.05); Zx((0, 1.92, -.28), (.74, .2, .15), s0, .03, rnd=.05); Zr((0, 1.92, -.28), .52, .085, s1, .03); Zb((.76, 2.1, -.2), (.16, .14, .3), None, .04, op='cut')
    Btstem([(-.9, .02, .4), (-.4, .2, .3), (.3, .55, .08), (.34, .95, -.3), (-.28, 1.2, -.3), (-.34, 1.45, .0), (.2, 1.62, .1), (.62, 1.86, .0), (.9, 1.72, .1), (1.02, 1.36, .16)], [.05, .08, .08, .08, .08, .08, .075, .06, .05, .02], v, k=.02); Btstem([(.95, .02, .35), (.35, .25, .25), (-.32, .7, .05), (-.32, 1.1, -.2), (.28, 1.3, -.1), (.1, 1.75, .1), (-.5, 1.95, .02), (-.86, 1.82, .1), (-.98, 1.4, .18)], [.04, .07, .075, .075, .075, .07, .06, .05, .02], v, k=.02)
    Zb((0, 1.82, .0), (.5, .46, .3), '#3c4028', .08, skin=1)      # a dark head in the leaves
    def leaf(c, e): Zp([(0, -.1), (.13, -.13), (.22, -.02), (.13, .04), (.14, .17), (.05, .13), (0, .3), (-.05, .13), (-.14, .17), (-.13, .04), (-.22, -.02), (-.13, -.13)], .024, c, k=.01, rnd=.01, skin=.2, wet=.5, bow=lambda x, y: -.35 * np.abs(x)); [Zt([(0, -.08, .025), (x * .9, y * .9, .02 - .3 * abs(x))], [.014, .007], '#a8a878', .008, skin=0) for x, y in ((0, .28), (.2, -.02), (-.2, -.02))]
    q = random.Random(8); spots = [(math.cos(a) * u, 1.84 + math.sin(a) * u * .92, .28 - .25 * u) for a, u in [(i * .698 + .2, .47) for i in range(9)] + [(i * 1.05 + .5, .3) for i in range(6) if i not in (0, 2, 4)]] + [(-.86, 1.8, .16), (-.98, 1.52, .22), (.92, 1.72, .16), (1.02, 1.42, .2), (.0, 2.44, -.05), (-.14, 2.66, -.08), (.16, 1.3, .06), (-.2, 1.14, .02), (.18, 1.0, .02), (-.16, .82, .08), (.22, .62, .16), (-.1, .46, .22), (.34, .3, .32), (-.36, .24, .36), (-.74, .1, .44), (.76, .1, .42), (.62, 1.98, .08), (-.62, 2.06, .06)]
    for i, p in enumerate(spots): Zin(p, lambda: leaf(G[q.randrange(4) if i % 5 == 0 else i % 3], 1), q.uniform(-22, 22), q.uniform(-5, 30), q.uniform(140, 220) if p[1] < 2.2 else q.uniform(-30, 30), q.uniform(.85, 1.2))
    Zb((0, 1.68, .36), (.2, .1, .18), Zdark, .03, op='cut', skin=0); Zteeth([(-.15, 1.76, .33), (0, 1.77, .36), (.15, 1.76, .33)], 5, .1, '#b8a070', r=.03); Zteeth([(-.13, 1.6, .33), (0, 1.58, .36), (.13, 1.6, .33)], 4, .09, '#b8a070', way=1, r=.03); Jglare(.14, 1.9, .36, .05, '#4c5830', 'eye amber')

@Btany('maize', turn=-24, lean=.16, base='dirt')
def _():      # count its teeth
    c, h, h1, s0 = '#8c7038', '#8c8c50', '#a89c64', '#7c3c30'
    body = lambda y: .47 * math.sqrt(max(.02, 1 - ((y - 1.5) / 1.12) ** 2)) ** .8; Zb((0, 1.5, .0), (.42, 1.1, .4), '#6c3830', .04, wet=.6)
    q = random.Random(2)
    for j in range(15):
        y = .66 + .128 * j; r = body(y)
        for i in range(-5, 6):
            a = i * .3 + .04 * (j % 2); x, z = math.sin(a) * r, math.cos(a) * r
            if q.random() < .06 or abs(x) < .27 and 1.22 < y < 1.5 or abs(abs(x) - .2) < .125 and 1.66 < y < 1.94 and z > 0: continue
            Zin((x, y, z), lambda: Zx((0, 0, 0), (.062 * (r / .47) ** .5, .062, .06), ('#d8cc9c', '#d0bc84', '#c8b070', '#a07840')[min(3, int(q.random() ** 2 * 4))], .008, rnd=.024, skin=0, wet=.7), math.degrees(a), q.uniform(-8, 8), q.uniform(-7, 7))
    Zb((0, 1.36, .42), (.27, .12, .26), Zdark, .02, op='cut', skin=0); Zteeth([(-.21, 1.47, .43), (0, 1.48, .5), (.21, 1.47, .43)], 6, .13, r=.036); Zteeth([(-.2, 1.26, .43), (0, 1.24, .5), (.2, 1.26, .43)], 5, .12, way=1, r=.036); [Zb((s * .2, 1.8, .42), (.12, .13, .22), Zdark, .02, (0, 0, s * 20), op='cut', skin=0) for s in (-1, 1)]
    for tl, L, w, n, cu in ((44, 1.5, .32, 4, .05), (-74, 1.15, .3, 8, .05), (16, 2.15, .34, -14, .0), (-36, 1.35, .32, -10, .0), (84, 1.0, .24, 24, .2), (-104, .8, .22, 24, .2)): Btleaf((-.0035 * tl, .52, -.1 if abs(tl) < 40 else .05), L, w, h if n < 10 else h1, tilt=tl, nod=n, curl=cu, vein=h1, fold=.4, n=9)
    Btleaf((-.04, .42, .3), .66, .3, h, tilt=9, nod=22, vein=h1, curl=-.1)
    for i in range(22): a = i * 2.4 if i % 3 else i * .3 - 1; u = .25 + .75 * ((i * 7) % 11) / 11; Zt([(math.cos(a) * .08, 2.5, math.sin(a) * .08), (math.cos(a) * .25 * u, 2.74 + .06 * math.sin(i), .05 + math.sin(a) * .2), (math.cos(a) * .55 * u, 2.6 - .3 * u, .1 + math.sin(a) * .3), (math.cos(a) * .62 * u, 2.32 - .4 * u, .14 + math.sin(a) * .34)], [.024, .02, .016, .006], s0 if i % 3 else '#a0643c', .012, 4, skin=0)
    Zt([(0, .0, .0), (0, .55, .0)], [.2, .26], h, .05); Btroots('#6c5838', .075, .42)

@Btany('sundew', base='mud')
def _():      # sticky
    g, r, k = '#74803c', '#7c3438', '#a8783c'
    def pad(R, n, seed, stuck=False):
        Zb((0, 0, -.05), (R, R, .15), g, .03, wet=.4); Zb((0, 0, .06), (R * .8, R * .8, .08), '#8c9450', .1, op='paint', wet=.5, skin=.4); q = random.Random(seed)
        for ring, (u, m, l) in enumerate(((.95, n, .34), (.66, n * 2 // 3, .24), (.32, n // 3, .18))):
            if stuck and ring or ring == 1: continue
            for i in range(m): a = 6.283 * (i + .5 * ring) / m; v = np.array((math.cos(a), math.sin(a), 0)); L = l * q.uniform(.75, 1.2) * (.45 + R); p = v * R * u + (0, 0, .05); w = v * (1 - .3 * ring) + (0, 0, .35 + .4 * ring); e = p + w / np.linalg.norm(w) * L; Zt([p, (p + e) / 2 + (0, -.02, .02), e], [.028, .02, .018], r, .01, 3, skin=0); Zb(e, .03 + .035 * R + .008 * (i % 3), k, .008, skin=0, wet=1)
    Btstem([(0, .2, -.1), (-.1, .9, -.24), (.05, 1.5, -.16), (0, 1.9, .0)], [.12, .09, .085, .1], g); Zin((0, 2.0, .16), lambda: pad(.52, 20, 1, True), nod=6)
    def fly():      # as big as a cat, head down
        [Btleaf((s * .06, .08, .06), .62, .17, '#a89c80', tilt=-s * t, nod=n, vein='#5c4c3c', curl=.1, fold=.1, wet=.7, skin=.1) for s, t, n in ((-1, 38, 14), (1, 52, 10), (-1, 74, 4), (1, 88, 6))]
        Zt([(0, .4, .06), (0, .22, .12), (0, .05, .12)], [.05, .15, .12], '#4c4438', .02, 5, wet=.6); [Zr((0, y, .1), .12 + .02 * (y < .3), .018, '#2c2824', .02, rot=(90, 0, 0), op='paint') for y in (.16, .25, .34)]; Zb((0, -.08, .13), (.14, .13, .14), '#3c4440', .02, wet=.6); Zb((0, -.25, .15), (.1, .08, .09), '#3c3430', .015, wet=.5); [Zb((s * .085, -.26, .18), (.06, .075, .065), '#64242c', .008, skin=0, wet=1) for s in (-1, 1)]
        [Zt([(s * .08, -.02 - .07 * i, .16), (s * (.24 + .03 * i), .04 - .13 * i, .3), (s * (.32 + .04 * i), -.1 - .15 * i, .16)], [.026, .02, .01], '#3c3430', .01, 3, skin=0) for s in (-1, 1) for i in range(3)]
    Zin((.02, 2.04, .28), fly, tilt=14, nod=4, s=1.0)
    for a in (.5, 1.9, 2.8, 3.9, 5.4): Zt([(math.cos(a) * .52, 2.02 + math.sin(a) * .52, .28), (math.cos(a) * .36, 2.02 + math.sin(a) * .36, .46), (math.cos(a) * .16, 2.02 + math.sin(a) * .18, .46)], [.035, .014, .03], k, .02, 5, skin=0, wet=1)      # glue pulled into strings
    for x, y, R, t, b in ((-.84, 1.22, .3, 10, .3), (.86, 1.36, .3, -8, .35), (-.52, .6, .21, 14, .1), (.62, .64, .22, -10, .15)): Btstem([(x * .1, .16, .0), (x * .6, .2 + b, -.1), (x, y - .2, .0)], [.09, .07, .07], g); Zin((x, y, .22), lambda: pad(R, 13, int(y * 100)), turn=x * 18, tilt=t, nod=2)
    Zb((0, .1, .0), (.36, .2, .28), g, .06)

@Btany('lotus', turn=-30, lean=-.16, base='mud')
def _():      # every hole is taken
    p0, p1, g, d, w = '#a88c84', '#84585c', '#74804c', '#4c5c40', '#38504c'
    Zb((0, .03, .1), (1.3, .07, .6), w, .02, skin=0, wet=1)
    for x, z, r, a in ((-.86, .38, .36, 20), (.9, .34, .38, -30), (.1, .55, .27, 80)): Zb((x, .1, z), (r, .035, r * .75), d, .01, wet=.6, skin=.4); Zt([(x, .1, z), (x + r * 1.1 * math.cos(a), .1, z + r * math.sin(a))], [.01, .07], None, .01, op='cut')
    Btstem([(0, .0, -.1), (.06, .5, -.16), (0, 1.0, -.1)], [.12, .11, .14], g, 12, d, .07)
    q = random.Random(6)
    def petal(a, L, w1, c, z, b, u):      # a spoon with a point, rises and closes over the pod
        x, y = -math.sin(math.radians(a)), math.cos(math.radians(a))
        def f(): Zt([(0, 0, 0), (0, L * .35, b * .1), (0, L * .7, b * .5), (0, L, b * 1.1)], [w1 * .5, w1 * .95, w1 * .85, .035], c, .015, 8, flat=.3, wet=.3, skin=.8); Zt([(0, .05, .09), (0, L * .4, b * .15 + .1), (0, L * .75, b * .58 + .09)], w1 * .55, p1 if c == p0 else '#64404c', .09, 6, op='paint'); Zt([(0, L * .85, b * .8 + .02), (0, L * 1.02, b * 1.12)], .06, '#64343c', .06, op='paint')
        Zin((x * u, 1.38 + y * u, z), f, tilt=a + q.uniform(-5, 5), nod=0)
    for i in range(11): petal(i * 32.7 + 10, .8 * q.uniform(.92, 1.06), .24, p1, -.22, .1, .26)
    for i in range(9): petal(i * 40, .62 * q.uniform(.92, 1.08), .23, p0, -.06, .34, .3)
    def pod():
        Zt([(0, 0, -.5), (0, 0, -.1), (0, 0, .06)], [.2, .5, .56], g, .03, 5, wet=.3); Zb((0, 0, .62), (.9, .9, .42), None, .03, op='cut'); Zb((0, 0, .2), (.6, .6, .03), '#a09c60', .05, op='paint', skin=.5)
        for i, (x, y) in enumerate([(0, 0)] + [(math.cos(a) * .24, math.sin(a) * .24) for a in np.arange(6) * 1.047 + .3] + [(math.cos(a) * .44, math.sin(a) * .44) for a in np.arange(10) * .6283]):
            e = .1 if i < 7 else .072; Zr((x, y, .17), e * .95, .025, '#8c8450', .015, skin=.1); Zb((x, y, .18), (e, e, .12), Zdark, .012, op='cut', skin=0)
            if i in (0, 2, 5, 9, 12, 15): Zb((x, y, .11), e * .66, '#b8a884', .008, skin=0, wet=1); Zb((x + .012, y - .014, .11 + e * .6), (e * .17, e * .45, .03), '#2c1418', .008, op='paint', skin=0, wet=1)
            else: Zb((x, y, .09), e * .6, '#4c3828', .008, skin=0, wet=.8)
    Zin((0, 1.4, .24), pod, nod=-10, s=.84)

@Btany('snapdragon', turn=16, lean=.2, base='stone')
def _():      # look up what its seed pods look like
    g, d, b = '#7c7448', '#5c5838', '#8c6c48'
    Btstem([(.0, .0, .0), (-.06, .9, -.1), (.05, 1.8, -.12), (0, 2.5, -.08), (.05, 2.86, -.04)], [.13, .11, .09, .06, .02], g)
    L = [(-.42, .92, .3, .4, -16, 'yellow bone'), (.42, 1.04, .3, .38, 18, 'oldbone'), (.0, 1.3, .42, .38, 4, 'yellow bone'), (-.42, 1.58, .22, .33, -18, 'oldbone'), (.4, 1.66, .22, .32, 20, 'red bone'), (.0, 1.9, .3, .3, -6, 'oldbone'), (-.27, 2.16, .14, .25, -14, 'yellow bone'), (.25, 2.22, .12, .23, 16, 'oldbone'), (.0, 2.42, .14, .2, 2, 'yellow bone')]
    for i, (x, y, z, s, t, m) in enumerate(L):
        Btstem([(x * .1, y - .22, -.06), (x * .6, y - .02, z * .3), (x, y + s * .45, z - s * .25)], [.05, .042, .045], g); Jskull((x, y, z), s, m, t, 8, -x * 20, 20 if i % 2 else 28)
        for a in (-50, -16, 20, 54): Btleaf((x, y + s * .5, z - s * .2), s * .62, s * .17, b, tilt=a, nod=-20 + 8 * (i % 3), n=5, curl=.2, t=.022)      # the dry calyx sits on it like hair
    for x, tl, l, n in ((-.1, 66, 1.15, 16), (.1, -68, 1.15, 16), (-.05, 40, .95, 40), (.05, -42, .95, 40), (-.05, 84, .8, 40), (.05, -86, .8, 40)): Btleaf((x, .12, .05), l, .12, d if n > 20 else g, tilt=tl, nod=n, vein=g, curl=.12)
    Btroots(d, .07, .22, (-.7, -.25, .3, .75))

@Btany('bloodroot', turn=-20, lean=-.17, base='gore')
def _():      # it still beats
    c, d, v, g, r = '#6c2c30', '#4c2026', '#94584c', '#5c6c44', '#641820'
    def on(x, y): R = np.interp(y, (.2, .55, .95, 1.45), (.1, .2, .42, .62)); return .1 + max([math.sqrt(max(0, R * R - (x - np.interp(y, (.2, .55, .95, 1.45), (.05, .12, .06, 0))) ** 2 - max(0, y - 1.45) ** 2))] + [e * math.sqrt(max(0, 1 - ((x - a) / b) ** 2 - ((y - h) / l) ** 2)) for a, h, b, l, e in ((-.34, 1.62, .52, .54, .44), (.32, 1.54, .5, .56, .46))])
    Zb((-.34, 1.62, .0), (.52, .54, .44), c, .08, wet=.8); Zb((.32, 1.54, .04), (.5, .56, .42), c, .1, wet=.8); Zt([(0, 1.45, .06), (.06, .95, .08), (.12, .55, .02), (.05, .2, .05)], [.62, .42, .2, .1], c, .12, 6, wet=.8)
    for P in ([(-.1, 1.95, .3), (-.3, 1.6, .46), (-.24, 1.2, .5), (-.02, .8, .44)], [(-.28, 1.62, .46), (-.6, 1.4, .34), (-.62, 1.15, .22)], [(.5, 1.95, .24), (.62, 1.5, .34), (.4, 1.05, .42), (.2, .7, .26)], [(.62, 1.5, .34), (.8, 1.3, .1)], [(-.24, 1.24, .5), (-.36, 1.0, .3)], [(-.3, 1.6, .4), (-.12, 1.45, .4), (-.1, 1.2, .4)], [(-.55, 1.45, .4), (-.72, 1.55, .4)], [(.62, 1.5, .4), (.5, 1.25, .4), (.52, 1.05, .4)], [(-.24, 1.9, .4), (-.5, 1.85, .4), (-.7, 1.7, .4)]): P = [(x, y, on(x, y) - .055) for x, y, z in Zcurve(P, 5)]; Zt(P,[.012, .03, *np.linspace(.038, .012, len(P) - 2)], '#743436', .06, 6, skin=.2, wet=.8)
    def gash(): Zb((0, 0, .02), (.15, .42, .3), r, .04, op='cut', skin=0, wet=1); [Zt([(s * .02, -.4, .06), (s * .19, -.1, .1), (s * .18, .14, .1), (s * .02, .42, .02)], .05, d, .03, 5, wet=.8) for s in (-1, 1)]; [Zt([(s * .15, y, .08), (s * -.01, y - .03, .13)], [.04, .006], JBONE, .012, skin=0, wet=.6) for s in (-1, 1) for y in ((-.24, -.08, .08, .24) if s < 0 else (-.16, 0, .16, .3))]
    Zin((.12, 1.42, .46), gash, tilt=-14); Zt([(.04, 1.02, .54), (.05, .72, .5), (.06, .5, .36), (.08, .1, .4)], [.05, .04, .035, .055], r, .03, 6, skin=0, wet=1); Zb((.1, .03, .42), (.36, .05, .2), r, .03, skin=0, wet=1)
    for x, y, dx, h in ((-.42, 2.0, -.24, .26), (-.05, 1.98, -.08, .58), (.36, 1.98, .26, .36)): Zt([(x, y - .1, -.02), (x + dx * .5, y + h * .55, -.04), (x + dx, y + h, .0)], [.15, .12, .11], v, .05, 5, wet=.6); Zb((x + dx, y + h + .08, .02), (.075, .1, .075), Zdark, .02, op='cut', skin=0)
    for x, y, tl, L in ((-.62, 2.12, 74, .62), (.62, 2.1, -40, .85), (-.24, 2.3, 28, .42), (.3, 2.3, -84, .5)): Btleaf((x * .8, y - .1, -.12), L, .23, g, tilt=tl, nod=4, vein='#a04848', curl=.25, jag=.08, hole=(.08, .55, .045))
    for P in ([(-.5, 1.2, .0), (-.98, 1.12, .12), (-1.12, .7, .34), (-.98, .34, .52)], [(.55, 1.15, .0), (.9, .85, .05), (.86, .4, .25), (1.18, .0, .3)], [(.1, .5, .0), (-.3, .3, .2), (-.6, .0, .45)], [(.12, .45, .0), (.45, .26, .15), (.66, .0, .5)]): Zt(P, [.12, .085, .06, .025][:len(P)] if len(P) == 4 else [.1, .07, .025], d, .05, 7, wet=.6, skin=.4)

@Btany('thistle', turn=24, lean=.08, base='stone')
def _():      # a mace with a temper
    g, d, p, t = '#74845c', '#54644c', '#7c5488', '#c8b888'
    Zb((0, 1.42, .0), (.7, .66, .6), d, .05); n = 150
    for i in range(n):      # bracts, one over the other
        y = 1 - 1.75 * (i + .5) / n; a = i * 2.39996; u = math.sqrt(max(0, 1 - y * y)); v = np.array((math.cos(a) * u, y, math.sin(a) * u))
        if v[2] < -.3 or (abs(v[0]) < .5 and -.42 < v[1] < .28 and v[2] > 0): continue
        q = np.array((0, 1.42, 0)) + v * (.66, .62, .56); o = v + (0, .55, .1); o /= np.linalg.norm(o); Zt([q - o * .06, q + o * .12, q + o * .22 + v * .1], [.085, .055, .006], g if i % 3 else '#8c9468', .012, 3, skin=.2, wet=.2); Zt([q + o * .2 + v * .08, q + o * .24 + v * .17], [.016, .004], t, .006, skin=0)
    for i in range(70): a = i * 2.39996; u = math.sqrt(i / 70); Zt([(math.cos(a) * u * .36, 1.96, math.sin(a) * u * .34), (math.cos(a) * u * .46 - .1, 2.33, math.sin(a) * u * .42), (math.cos(a) * u * .7 - .38, 2.78 + .14 * math.cos(a) * u- .3 * u * u - .1 * (i % 3) / 2, math.sin(a) * u * .6)], [.05, .036, .012], p if i % 3 else '#9c78a0', .015, 3, skin=0)
    Zb((0, 1.38, .5), (.38, .28, .14), d, .06, skin=.5); Zb((0, 1.22, .62), (.27, .1, .2), Zdark, .03, op='cut', skin=0); Zteeth([(-.21, 1.31, .6), (0, 1.33, .65), (.21, 1.31, .6)], 6, .12, r=.034); Zteeth([(-.2, 1.14, .59), (0, 1.11, .64), (.2, 1.14, .59)], 5, .11, way=1, r=.034); Jglare(.17, 1.48, .62, .055, g, 'eye')
    for s in (-1, 1):
        fx, fy, fz = (-.92, .0, .12) if s < 0 else (.6, .3, .74)      # it stalks: one paw is still in the air
        Btstem([(s * .3, .95, .0), (s * .62, .74 + .06 * (s > 0), .15 + .1 * (s > 0)), ((s * .66 + fx) / 2, .38 + .16 * (s > 0), fz * .6 + .08), (fx, fy, fz)], [.17, .14, .11, .08], g, 9, t, .13, s); Btstem([(s * .2, .9, -.1), (s * .4 + .1, .5, -.1), (s * .3 + .14, .02, -.05)], [.14, .1, .07], d, 5, t, .1)
        Btleaf((s * .5, 1.05, -.1), 1.0 if s < 0 else .8, .3, g, tilt=54 if s < 0 else -104, nod=10, vein=t, jag=.5, n=11, curl=.15); [Zt([(fx, fy + .04, fz), (fx + s * x, fy - .04 * (s > 0), fz + z)], [.07, .012], d, .02, skin=.2) for x, z in ((.2, .02), (.08, .18), (-.14, .14))]

@Btany('agave', base='dirt')
def _():      # a rack of swords
    c, d, e, k = '#64805c', '#445c40', '#8c9c64', '#3c2a26'
    def blade(L, w, bend, cc):
        P = [(0, 0, 0), (0, L * .35, .02), (0, L * .7, bend * .4), (0, L, bend)]; Zt(P, [w * .75, w, w * .7, .03], cc, .025, 6, flat=.42, wet=.4); Zt([(0, .1, w * .4), (0, L * .5, bend * .2 + w * .38), (0, L * .85, bend * .7 + w * .2)], .02, d, .05, op='paint', skin=.2)
        for s in (-1, 1):
            for i in range(int(L / .17)): y = .2 + .165 * i; u = y / L; x = np.interp(u, (0, .35, .7, 1), (w * .75, w, w * .7, .03)); z = np.interp(u, (0, .35, .7, 1), (0, .02, bend * .4, bend)); u < .93 and Zt([(s * x * .92, y, z), (s * (x + .085), y + .05, z + .01)], [.03, .005], k, .01, skin=0, wet=.4)
        Zt([(0, L * .97, bend * .95), (0, L + .16, bend * 1.15)], [.034, .005], k, .012, skin=0, wet=.5)
    for tl, L, w, n, b in ((0, 2.25, .24, -8, 0), (24, 2.15, .23, -6, 0), (-26, 2.1, .23, -6, 0), (52, 1.7, .21, -2, .1), (-54, 1.72, .21, -2, .1), (78, 1.28, .19, 6, .12), (-79, 1.28, .19, 6, .12), (12, 1.62, .22, 12, .06), (-14, 1.55, .22, 13, .06), (40, 1.25, .2, 18, .14), (-42, 1.28, .2, 18, .14)): Zin((-tl * .003, .3, -.15 if n < 0 else .05), lambda: blade(L, w, b, c if n < 0 else e if n > 14 else c), 0, n, tl)
    Zb((0, .3, .05), (.5, .32, .36), d, .06)
    Jskull((-.96, 2.0, -.06), .36, 'oldbone', -20, 4, 24, 18); Zin((-.885, 2.0 - .02, -.1), lambda: (Zt([(0, .1, 0), (0, .5, .0), (0, .62, 0)], [.13, .055, .03], c, .01, flat=.5, wet=.4), Zt([(0, .6, 0), (0, .76, .0)], [.034, .005], k, .01, skin=0, wet=.5)), tilt=24)      # it went right through
    Jskull((.32, .4, .5), .4, 'bone', 16, -4, -10, 10); [Zt([(x, y, z), (x + dx, y + dy, z + .06)], .045, JBONE, .012, skin=.1) for x, y, z, dx, dy in ((-.62, .12, .5, .42, .06),)]; [Zb((x, y, z), .066, JBONE, .015, skin=.1) for x, y, z in ((-.65, .09, .5), (-.63, .17, .5), (-.19, .15, .56), (-.17, .22, .56))]
    for x, y, z, l in ((-.76, 1.68, .02, .3), (-.72, 1.5, .02, .22)): Zt([(x, y, z), (x + .06, y - l, z + .03)], [.05, .02], Zblood, .03, op='paint', skin=0, wet=.9)

@Btany('fern', turn=-20, lean=-.1, base='moss')
def _():      # the forest put it back together
    b, b1, g, d = '#c0b08c', '#8c7c60', '#6c7c44', '#4c5c38'
    def frond(p, L, w, c, tl, nod, curl): Btleaf(p, L, w, c, tilt=tl, nod=nod, vein='#7c6040', jag=.62, n=17, curl=curl, fold=.1)
    for tl, L, w, n in ((38, 1.0, .26, -16), (-20, 1.35, .28, -16), (74, 1.25, .28, -6), (-50, 1.3, .28, -10), (118, 1.2, .27, 6), (-86, 1.2, .28, -4), (-126, .9, .24, 10)): frond((-.004 * tl, 1.18, -.25), L, w, g if n > -10 else d, tl, n, .1)
    Zt([(0, .1, -.2), (0, .7, -.22), (0, 1.3, -.15)], [.42, .36, .34], d, .1, skin=1); Zb((0, .1, .0), (.8, .22, .5), d, .1, skin=1)
    for i, (x0, x1, x2) in enumerate(((-.95, -.4, -.2), (-.6, -.12, -.26), (-.2, -.34, .1), (.25, .02, .24), (.6, .3, .02), (1.0, .42, .22))): Zt([(x0, .0, .4 + .06 * (i % 2)), (x0 * .62, .22, .32), (x1, .62, .2 - .5 * x1 * x1), (x2, 1.2, .18)], [.05, .1, .085, .06], '#6c5840' if i % 2 else '#5c4c38', .03, 7, skin=1.6)      # its neck is roots
    # the skull of a stag
    Zb((0, 1.56, .1), (.34, .32, .34), b, .06, skin=.3); Zt([(0, 1.44, .3), (0, 1.12, .52), (0, .78, .66)], [.27, .2, .135], b, .08, 6, skin=.3); [Zb((s * .24, 1.42, .4), (.12, .1, .16), Zdark, .03, (0, 0, s * -24), op='cut', skin=0) for s in (-1, 1)]; [Zt([(s * .1, 1.56, .42), (s * .27, 1.55, .38), (s * .37, 1.42, .28)], [.05, .06, .04], b, .03, skin=.2) for s in (-1, 1)]
    Zb((0, .9, .78), (.07, .15, .12), Zdark, .025, op='cut', skin=0); Zt([(0, 1.03, .7), (0, .86, .8)], [.03, .02], b, .015, skin=.1); Zteeth([(-.1, .7, .7), (0, .68, .76), (.1, .7, .7)], 4, .07, b, r=.03, jit=.1); Zt([(.0, 1.78, .3), (.04, 1.62, .42), (-.02, 1.5, .46)], .014, '#4c3c30', .012, op='paint', skin=0); [Zt([(s * .13, 1.24, .5), (s * .1, .92, .66)], .02, b1, .03, op='paint', skin=.2) for s in (-1, 1)]
    for s in (-1, 1):      # antlers that are still unrolling
        def roll(P, c0, R, turns, r, dirn=1):
            a0 = math.atan2(P[-1][1] - c0[1], P[-1][0] - c0[0]); S = [(c0[0] + math.cos(a0 + dirn * t) * R * (1 - .13 * t), c0[1] + math.sin(a0 + dirn * t) * R * (1 - .13 * t), P[-1][2] + .012 * t) for t in np.arange(0, turns * 6.283, .5)]; Q = [*P, *S[1:]]; Btstem([(s * x, y, z) for x, y, z in Q], np.interp(np.linspace(0, 1, len(Q)), (0, .4, 1), (r, r * .85, r * .5)), g if dirn > 0 else '#848c50', 0, k=.012, n=3); [Zt([(s * x, y, z + .02), (s * (x + (x - c0[0]) * .22), y + (y - c0[1]) * .22, z + .04)], [.026, .006], '#8c6c44', .01, skin=0) for x, y, z in S[1:-3]]
        if s > 0: Btstem([(.16, 1.76, .1), (.3, 2.02, .06), (.52, 2.16, .06)], [.085, .08, .07], g); Zb((.53, 2.165, .06), (.04, .07, .06), '#b8b078', .01, (0, 0, 32), skin=0); roll([(.24, 1.72, .14), (.5, 1.78, .2), (.72, 1.66, .26)], (.74, 1.8), .14, .8, .055); continue      # half of this side broke off
        roll([(.16, 1.76, .1), (.3, 2.06, .06), (.62, 2.24, .06), (.98, 2.34, .1)], (.92, 2.52), .2, .95, .085); roll([(.2, 1.78, .12), (.18, 2.1, .1), (.32, 2.4, .1)], (.42, 2.62), .23, 1.0, .07, -1); roll([(.24, 1.72, .14), (.56, 1.86, .2), (.84, 1.82, .26)], (.88, 1.99), .165, .95, .06)

@Btany('dandelion', base='ash')
def _():      # make a wish
    g, d, w, f = '#6c7448', '#50583c', '#b8b0a0', '#7c6c58'
    Btstem([(.12, .0, -.05), (-.08, .5, -.1), (.04, 1.1, -.06), (0, 1.75, .0)], [.12, .1, .09, .1], '#8c7c58'); Zb((0, 1.76, .0), (.25, .24, .24), f, .03, skin=1); n = 58
    for i in range(n):
        y = 1 - 2 * (i + .5) / n; a = i * 2.39996 + .5; u = math.sqrt(1 - y * y); v = np.array((math.cos(a) * u, y, math.sin(a) * u))
        if v[2] < -.45: continue
        c = np.array((0, 1.76, 0)); L = .92 if v[2] < .55 else .86; e = c + v * L * (1, 1, .86); Zt([c + v * .2, e], [.022, .016], '#a89878', .01, skin=0)
        if v[2] > .12 and i % 2 == 0 or v[2] > .6: Jskull(e + v * (.03, .03, .03), .19 + .02 * (i % 3), ('oldbone', 'bone', 'pale')[i % 3], math.degrees(math.asin(np.clip(v[0], -1, 1))) * .7, -v[1] * 22, v[0] * -10, 14)
        else:
            s1 = np.cross(v, (.2, .3, 1)); s1 /= np.linalg.norm(s1); s2 = np.cross(v, s1); [Zt([e, e + (v * .55 + s1 * math.cos(t) + s2 * math.sin(t)) * .15], [.018, .008], w, .008, skin=0) for t in np.arange(7) * .8976]
    for tl, L, n in ((70, 1.2, 14), (-70, 1.2, 14), (46, .95, 40), (-44, .95, 42), (88, .9, 40), (-90, .9, 40), (8, .62, 66)): Btleaf((-.002 * tl, .1, .05), L, .24, g if n < 30 else d, tilt=tl, nod=n, vein='#948c5c', jag=.55, n=11, curl=.12)

@Btany('arum', base='mud')
def _():      # nobody planted it
    o, i0, s0, g, d = '#74804c', '#54222c','#a0805c', '#5c6840', '#6c5038'
    Zb((0, .16, -.05), (.62, .3, .46), d, .06, skin=1)
    def cup(): Zcloth([(1.32, .3, .28), (.95, .44, .38), (.5, .74, .52), (.0, 1.16, .7)], o, folds=8, amp=.13, jag=.26, seed=1.3, skin=.5, wet=.3); Zcloth([(.95, .2, .18), (.6, .5, .36), (.2, .86, .52), (-.2, 1.12, .66)], i0, folds=8, amp=.1, jag=.1, seed=1.3, skin=.4, wet=.6, op='cut', k=.03)
    Btabout((0, .5, 0), lambda: Zin((0, 1.66, -.05), cup, nod=180 + 14), tilt=9)      # a skirt upside down, open to the viewer
    S = Zcurve([(-.2, 1.0, -.1), (-.12, 1.5, -.12), (.0, 2.0, -.12), (.12, 2.42, -.08), (.24, 2.72, .02)], 6); n = len(S); b0, b1 = '#b8a47c', '#94805c'      # someone's back grows out of it, ribs and all
    for i in range(0, n, 3):
        e = 1.35 - .6 * i / n; v = S[min(i + 1, n - 1)] - S[max(i - 1, 0)]; tl = math.degrees(math.atan2(-v[0], v[1]))
        def bone(): Zx((0, 0, 0), (.115 * e, .062 * e + .012, .1 * e), b0, .02, rnd=.03, skin=.5); Zt([(0, .0, .08 * e), (0, -.03, .22 * e)], [.05 * e, .014], b0, .02, skin=.2); [Zt([(s * .08 * e, 0, 0), (s * .24 * e, .02, .0)], [.045 * e, .022 * e], b0, .02, skin=.2) for s in (-1, 1)]
        Zin(S[i], bone, tilt=tl)
        if i in (9, 12, 15, 18): w = {9: .74, 12: .7, 15: .6, 18: .46}[i]; Zin(S[i], lambda: [Zt([(s * .1, 0, 0), (s * w * .6, .1, .06), (s * w, .03, .24), (s * w * .86, -.1, .46), (s * w * .5, -.13, .56)][:2 if i == 15 and s > 0 else 5], [.062, .06, .056, .05, .02][:2 if i == 15 and s > 0 else 5], b1 if i % 2 else b0, .015, 6, skin=.3) for s in (-1, 1)], tilt=tl)      # they follow the bend, one is snapped off
    Zt(S, np.linspace(.09, .03, n), '#6c3034', .02, 2, wet=.6); Zt([S[-1], S[-1] + (0, .13, .02)], [.06, .008], b0, .015, skin=.1)
    [Btleaf((x, .2, .1), L, .24, g, tilt=tl, nod=n, vein='#98985c', curl=.15) for x, tl, L, n in ((-.3, 58, 1.0, 16), (.3, -82, .95, 22), (-.2, 78, .7, 40), (.24, -40, .5, 50))]; Btroots(d, .09, .28)