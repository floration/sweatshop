# The boss of the left column: a colossus of mossy boulders, as wide as the others and almost twice as tall. Same clay as in
# mobs.py. There are two of it, whole and cracked open (the game shows the second one when it has taken half its hits).
def Zrock(p, r, seed, col='#77736c', rot=(0, 0, 0), k=.012, chip=.2, **o):      # a boulder: an ellipsoid with flat faces cut all around it
    q = np.random.default_rng(seed); r = np.array(r, float); N = q.standard_normal((22, 3)); N /= np.linalg.norm(N, axis=1, keepdims=True)
    N = np.vstack([N, [[0, .25, 1], [.55, .1, .8], [-.55, .15, .8], [0, 1, .2], [0, -1, 0], [1, 0, 0], [-1, 0, 0]]]); N /= np.linalg.norm(N, axis=1, keepdims=True); H = np.sqrt(((N * r) ** 2).sum(1)) * q.uniform(1 - chip, 1, len(N))
    def fn(x, y, z):
        d = np.full(x.shape, -9., np.float32)
        for (a, b, c), h in zip(N, H): d = np.maximum(d, a * x + b * y + c * z - h)
        return np.maximum(d, (np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2) - 1.02) * r.min())
    Zap(fn, -r, r, col, k, M=At(*p) @ ZE(*rot), **o)
def Zstone(p, n):                                      # pitted, with hairline cracks, and moss that lies on it like a rug
    return Znoise(p, .9) * .008 + Znoise(p, 3, 1) * .007 - .035 * np.exp(-(Znoise(p, .55, 2) / .07) ** 2) + Zmossy(p, n) * (.03 + .018 * Znoise(p, 3.2, 0))
def Zmossy(p, n): return np.clip((n[:, 1] * 1.15 + Znoise(p, .45, 1) * .3 + Znoise(p, 1.8, 2) * .13 - .62) * 5, 0, 1)
def _tint(p, n, col, sk):
    m = (Zmossy(p, n) * np.clip(sk * 1.6 - .5, 0, 1))[:, None]; t = np.clip(.5 + Znoise(p, 1.3, 2) * .35, 0, 1)[:, None]; green = Zcol('#34501e') * (1 - t) + Zcol('#617c2e') * t
    v = np.clip((Znoise(p, .5, 0) - .6) * 1.5, 0, 1)[:, None] * .35 * sk[:, None]; col = col * (1 - v) + Zcol('#5e6a48') * v      # and old lichen on the rest
    return col * (1 - m) + green * m
Zstone.tint = _tint
def Zfront(x, y):                                      # how far the clay reaches toward the viewer there
    i, j = [int(round((v - Zlo[a]) / Zstep)) for a, v in ((0, x), (1, y))]; k = np.nonzero(ZD[i, j] < 0)[0]; return Zlo[2] + Zstep * k[-1] if len(k) else -1
def Zlava(name, runs, pools=(), more=None, size=.8):   # real lava over whatever is there by now: runs go down and end in a drop, pools lie across. Both ([(x, y), ...], radius)
    if ZD is None: return
    def lay(P, r, drop):
        Q = Zcurve([(x, y, 0) for x, y in P], 4); t = np.linspace(0, 1, len(Q)); Z = np.array([max(Zfront(x + d, y) for d in (-r * .5, r * .5)) for x, y, _ in Q])
        for i in range(1, len(Z)): Z[i] = max(Z[i], Z[i - 1] - .1)      # over a ledge it hangs free
        for i in range(len(Z) - 1)[::-1]: Z[i] = max(Z[i], Z[i + 1] - .16)
        R = r * (np.interp(t, [0, .55, .88, 1], [1.2, .8, 1, 1.35]) if drop else 1 + .15 * np.sin(t * 9)); return [(x, y, z + .3 * r) for (x, y, _), z in zip(Q, Z)], R
    L = [lay(P, r, 1) for P, r in runs] + [lay(P, r, 0) for P, r in pools]; Zput(lambda: Vsculpt(name, lambda: ([Vt(S, R, 1, .1, n=1) for S, R in L], more and more()), 'lava', Vscabs(1.35, .7, .8), size))
def Zstonefist(thumb, s, seed, c0, c1):                # a clenched fist of hewn blocks, seen from the front: back of the hand, four fingers bent down, their ends tucked under, the thumb across
    Zrock((0, .15 * s, -.08 * s), (.42 * s, .27 * s, .33 * s), seed, c0, chip=.12); Zx((0, -.05 * s, .06 * s), (.35 * s, .17 * s, .2 * s), '#66625e', .02, rnd=.08 * s, skin=.2)
    for i in range(4):      # one stone for each finger, all cut the same
        x = (i - 1.5) * .19 * s; h = (.0, .03, .025, -.015)[i if thumb < 0 else 3 - i] * s
        Zrock((x, .035 * s + h, .23 * s), (.108 * s, .135 * s, .15 * s), 7, c1, k=.006, chip=.1, skin=.35); Zrock((x * .97, -.13 * s + h * .5, .16 * s), (.1 * s, .09 * s, .14 * s), 7, c0, k=.006, chip=.1, skin=.2)
    Zrock((thumb * .39 * s, -.0 * s, .1 * s), (.12 * s, .16 * s, .17 * s), 9, c0, chip=.1, skin=.4); Zrock((thumb * .2 * s, -.12 * s, .33 * s), (.21 * s, .085 * s, .1 * s), 9, c1, (0, 0, -thumb * 8), k=.006, chip=.1, skin=.2)
def Zstonefoot(p, s, turn, seed, c0, c1):              # a block with three broad toes, all alike
    def f():
        Zrock((0, .2 * s, .0), (.4 * s, .27 * s, .4 * s), seed, c0, chip=.12)
        for i in (-1, 0, 1): Zrock((i * .235 * s, .1 * s, (.35 - .05 * abs(i)) * s), (.135 * s, .13 * s, .2 * s), 7, c1, (0, i * 9, 0), k=.01, chip=.1, skin=.4)
    Zin((p[0], 0, p[1]), f, turn=turn)

def Zcolossus(cracked):
    a, b, c, dk = '#7a766f', '#8c877e', '#66625e', '#4a4642'
    # the mountain on its back
    for x, y, z, r, h, tilt, sd in ((-.62, 3.75, -.5, .24, 1.0, 14, 3), (-.18, 4.0, -.6, .27, 1.32, 5, 5), (.3, 3.95, -.55, .25, 1.12, -7, 8), (.72, 3.7, -.45, .22, .84, -16, 11), (-.98, 3.7, -.3, .17, .62, 24, 14), (1.02, 3.75, -.25, .15, .55, -26, 17)):
        q = random.Random(sd); P = [(-r, 0), (r, 0), (r * .92, h * q.uniform(.45, .6)), (r * .35, h * q.uniform(.86, .94)), (r * q.uniform(-.2, .1), h), (-r * .5, h * q.uniform(.7, .82)), (-r * .95, h * q.uniform(.35, .5))]
        Zp(P, lambda x, y, r=r, h=h: r * .75 * np.clip(1.15 - y / h, .1, 1) * (1 - .45 * np.abs(x) / r), c, (x, y, z), (0, 0, tilt), k=.02, rnd=.02, bow=lambda x, y: x * .15)
    Zrock((0, 3.45, -.4), (.95, .62, .42), 21, c)
    # legs like gateposts
    for s in (-1, 1):
        Zstonefoot((s * .5, .16), 1.05, s * 10, 30 + s, c, b)
        Zrock((s * .47, .66, .02), (.33, .37, .33), 40 + s, a, (0, 0, s * 4)); Zrock((s * .46, 1.1, .16), (.28, .2, .26), 50 + s, b); Zrock((s * .4, 1.47, -.02), (.36, .34, .34), 60 + s, a)
    # belly of stacked slabs, the chest above it
    Zrock((0, 1.78, .0), (.56, .27, .4), 71, c); Zrock((-.16, 2.12, .1), (.46, .27, .4), 72, a, (0, 0, 6)); Zrock((.24, 2.2, .08), (.42, .28, .38), 73, b, (0, 0, -8))
    Zrock((0, 2.95, -.05), (.98, .74, .52), 74, c); Zrock((-.44, 3.08, .28), (.5, .46, .3), 75, a, (0, 0, 8)); Zrock((.45, 3.06, .28), (.49, .46, .3), 76, b, (0, 0, -8)); Zrock((0, 2.46, .28), (.44, .2, .26), 77, a)
    # shoulders like hills
    for s in (-1, 1): Zrock((s * .98, 3.55, -.06), (.46, .46, .46), 80 + s, b, (0, 0, -s * 18), chip=.16); Zrock((s * 1.08, 3.28, .1), (.33, .24, .36), 84 + s, a, (0, 0, -s * 14))
    # arms, forearms heavier than its head
    for s, fy, fz in ((-1, 1.12, .5), (1, 1.34, .56)):
        Zrock((s * 1.08, 2.86, .02), (.27, .34, .28), 90 + s, c); Zrock((s * 1.1, 2.48, .1), (.24, .2, .24), 94 + s, b); Zrock((s * 1.03, (2.42 + fy) / 2 + .2, .26), (.38, .46, .37), 98 + s, a, (0, 0, -s * 5), chip=.15); Zrock((s * 1.05, fy + .42, .34), (.33, .17, .33), 104 + s, c)
        Zin((s * 1.0, fy, fz), lambda: Zstonefist(-s, 1.02, 110 + s, a, b))
    # an iron shackle, the chain it was held by hangs off it
    Zap(lambda x, y, z: np.maximum(np.abs(np.hypot(x / .42, z / .4) - 1) * .4 - .035, np.abs(y) - .085), (-.46, -.09, -.46), (.46, .09, .46), '#7c787e', .01, M=At(1.03, 2.08, .27) @ ZE(6, 0, -5), wet=.5, skin=.1); Zb((1.03, 2.06, .7), .06, '#a09c98', .01, skin=0, wet=.6); Zchain([(1.03, 1.98, .72), (.98, 1.8, .8), (1.0, 1.62, .84)], 4, .06)
    # the heart: a hollow in the chest with fire inside
    Zb((0, 2.86, .62), (.27, .3, .34), '#2a1410', .03, op='cut', skin=0)
    for i in range(7): t = i / 7 * 2 * math.pi + .3; Zrock((math.cos(t) * .34, 2.86 + math.sin(t) * .37, .55), (.14, .13 + .03 * (i % 3), .15), 120 + i, dk if i % 2 else c, (0, 0, math.degrees(t)))
    # head: a boulder sunk between the shoulders, a heavy brow over burning eyes, a jaw like a drawer
    def head():
        Zrock((0, .1, -.04), (.38, .4, .34), 131, a, chip=.14); Zrock((0, -.3, .1), (.34, .17, .3), 132, c, chip=.12); Zx((0, -.13, .2), (.27, .045, .2), '#1a1010', .012, op='cut', skin=0)
        for s in (-1, 1):
            Zb((s * .155, .06, .33), (.12, .085, .16), Zdark, .02, op='cut', skin=0); Zglow((s * .155, .055, .25), .07 if cracked else .062, 'eye amber'); Zx((s * .17, .2, .28), (.2, .075, .12), b, .01, (0, s * 12, s * 17), rnd=.03, skin=1)
            [Zx((s * x, -.17, .33 - .04 * j), (.05, .06, .05), b, .006, rnd=.02, skin=0) for j, x in enumerate((.06, .18))]
        Zx((0, .02, .33), (.065, .13, .08), a, .012, (-8, 0, 0), rnd=.025, skin=.5)
    Zin((0, 3.82, .36), head, turn=-5, nod=7, s=1.08)
    # what has grown on it since it last stood up
    hang = lambda x, y, l, w=.05: [Zt([(x + dx, y, Zfront(x + dx, y) - .02), (x + dx * 1.2, y - l * m * .5, max(Zfront(x + dx, y - l * m * .5), Zfront(x + dx, y) - .1) + .02), (x + dx, y - l * m, max(Zfront(x + dx, y - l * m), Zfront(x + dx, y) - .12) + .03)], [w, w * .7, .012], g, .03, 4, skin=.0) for dx, m, g in ((-.09, .7, '#5c7a30'), (0, 1, '#4c6a28'), (.08, .6, '#6c8a36'))]
    for x, y, l in ((-.95, 3.3, .5), (-.42, 2.78, .4), (.62, 2.76, .5), (1.2, 3.22, .42), (-1.12, 1.72, .34), (-.2, 1.72, .42), (.22, 1.68, .34)): hang(x, y, l)
    Zt([(-1.0, 3.9, -.1), (-1.02, 4.22, -.08), (-.94, 4.5, -.1), (-1.0, 4.8, -.12)], [.07, .05, .038, .01], '#5e4a38', .02, skin=.1); [Zt(P, [.034, .022, .006], '#5e4a38', .015, skin=.1) for P in ([(-1.01, 4.25, -.08), (-1.2, 4.42, -.04), (-1.26, 4.64, -.04)], [(-.95, 4.45, -.1), (-.8, 4.58, -.06), (-.78, 4.76, -.06)], [(-1.2, 4.42, -.04), (-1.32, 4.46, -.02), (-1.36, 4.52, -.02)])]      # a dead tree
    # the ones before you
    for x, z, s, t in ((-.02, .56, .17, 14), (1.2, .52, .15, -20)): Zin((x, .1, z), lambda s=s, t=t: Zput(lambda: skull('oldbone', 0, 0, s, turn=t)))
    # its heart is a pool of lava, brim-full. Whole it only spills over a little, cracked open it pours out of every joint
    heart = lambda: (Vb((0, 2.86, .32), (.34, .37, .22)), Vb((.0, 2.7, .5), (.2, .1, .14)))
    if not cracked: Zlava('golem lava', [([(-.07, 2.66), (-.08, 2.36)], .065), ([(.1, 2.64), (.1, 2.5)], .05)], (), heart)
    else:
        Zlava('golem lava hurt', [([(-.16, 2.7), (-.24, 2.3), (-.25, 1.9)], .085), ([(.02, 2.66), (.03, 2.2), (.0, 1.62)], .13), ([(.18, 2.7), (.27, 2.36), (.31, 2.12)], .075),
            ([(-.92, 3.42), (-.98, 3.1), (-.98, 2.7)], .085), ([(-1.14, 3.4), (-1.16, 3.16)], .065), ([(.94, 3.42), (.98, 3.14), (1.0, 2.86)], .085), ([(1.16, 3.4), (1.16, 3.2)], .06),
            ([(-.42, 1.34), (-.44, 1.0), (-.42, .62)], .08), ([(.36, 1.34), (.36, 1.0), (.38, .8)], .075)],
            [([(-1.2, 3.42), (-1.0, 3.42), (-.78, 3.4)], .075), ([(.78, 3.4), (1.0, 3.42), (1.2, 3.42)], .075)], heart)
        def drool(): Vb((0, -.14, .26), (.25, .05, .15)); [Vt([(x, -.14, .4), (x, -.2, .45), (x, y, .45)], [r, r * .85, r * 1.3]) for x, y, r in ((-.13, -.38, .038), (.04, -.52, .05), (.18, -.3, .034))]
        Zin((0, 3.82, .36), lambda: Zput(lambda: Vsculpt('golem drool', drool, 'lava', None, .6)), turn=-5, nod=7, s=1.08)      # and out between its teeth
for _n, _c in (('colossus', False), ('colossushurt', True)): Zmob(_n, skin=Zstone, base='moss', wash=.75, brush=.75, mottle=.35, high=5.6, px=192)(lambda c=_c: Zcolossus(c))
for _k in ('mob', 'wee'): MOBS[_k + 'hurt_colossus'] = MOBS.pop(_k + '_colossushurt')
