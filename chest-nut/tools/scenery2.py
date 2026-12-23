# The second batch of maps: spider's lair, blood river, pyramid, temple, oasis, misty graveyard.
# Same rules and helpers as scenery.py ("-- map_spider", "-- p_mist_crypt", all of both files with "-- scenery").
SPEC.update({
    'silk': ('#e4e0da', '#a8a29e', 0, .8, 5, .3, 0), 'spider': ('#705848', '#241a18', 0, .6, 6, .6, 0), 'cave': ('#827a8a', '#38323e', 0, .9, 3, .9, 0), 'water': ('#4c94a0', '#1c4c5c', 0, .1, 2, .05, .02), 'glowcap': ('#78c0d4', '#28527c', 0, .5, 7, .4, .22),
    'blood': ('#8c1e22', '#4c0c10', 0, .12, 3, .15, .03), 'meat': ('#a8483e', '#581c1c', 0, .3, 5, .6, 0), 'bloodbark': ('#74423c', '#2c1414', 0, .7, 4, .9, 0),
    'lapis': ('#40629e', '#1e305e', 0, .5, 4, .2, 0), 'marble': ('#c4beb4', '#787270', 0, .45, 2, .25, 0), 'wax': ('#e8dcb4', '#b49c6c', 0, .5, 4, .2, 0), 'jackal': ('#5c6070', '#24262e', .1, .4, 4, .3, 0),
    'canvas': ('#c8a878', '#785c3a', 0, .95, 5, .4, 0), 'dyed': ('#96383a', '#4c181c', 0, .95, 5, .4, 0), 'grave': ('#90949a', '#42464c', 0, .9, 3, .8, 0), 'raven': ('#444858', '#14141c', 0, .35, 5, .5, 0), 'gloom': ('#787078', '#2c282e', 0, .95, 4, .9, 0),
    'lamp': ('#ffd870', '#e89c38', 0, .5, 1, 0, 1.5), 'agave': ('#7ca488', '#345844', 0, .6, 4, .2, 0), 'blossom': ('#e080a0', '#983c60', 0, .6, 4, .2, 0),
})
def scale(s): return Matrix.Scale(s, 4)
def candle(x, z, h, r=.07, y=0): lathe([(r * 1.7, y), (r * 1.5, y + .03), (r, y + .08), (r * .95, y + h), (r * .5, y + h - .02)], 'wax', 12, x, 0, z); rod((x + r * .8, y + h, z + r * .4), (x + r * .95, y + h * .55, z + r * .5), r * .3, 'wax'); lathe([(r * .35, 0), (r * .6, .06), (r * .3, .15), (.004, .24)], 'flame2', 8, x, y + h + .02, z)
def web(R, n=9, turns=6, mat='silk', w=.017, hole=.1, sag=.12, seed=1):      # in the plane x y, its middle at 0
    r = random.Random(seed); A = [6.283 * i / n + r.uniform(-.13, .13) for i in range(n)]; L = [R * r.uniform(.85, 1.2) for _ in A]; P = lambda i, q: (math.cos(A[i % n]) * L[i % n] * q, math.sin(A[i % n]) * L[i % n] * q, 0)
    for i in range(n): rod((0, 0, 0), P(i, 1), w * 1.2, mat, w * 1.2, 5)
    for k in range(turns):
        q = hole + (.93 - hole) * (k + 1) / turns
        for i in range(n):
            if r.random() < .08: continue
            a, b = P(i, q), P(i + 1, q); m = ((a[0] + b[0]) / 2 * (1 - sag), (a[1] + b[1]) / 2 * (1 - sag), 0); rod(a, m, w, mat, w, 5); rod(m, b, w, mat, w, 5)
def spiderly(x, z, s, turn=0, y=0, thick=.075, mark=True):     # a live one, it looks along +z
    def f():
        ball(0, .72, .62, 'spider', -.8, (.95, .82, 1.15), .12); ball(0, .55, .36, 'spider', .12, (1, .7, 1.1), .1)
        if mark: [ball(0, 1.17 - .1 * i, .13 - .03 * i, 'bloodbone', -.78 - .27 * i, (1, .4, 1)) for i in range(2)]
        for sd in (-1, 1):
            for a, l, up in ((58, 1.5, 1.15), (24, 1.35, 1.05), (-14, 1.35, 1.1), (-50, 1.6, 1.2)):
                a = math.radians(a + U_(-5, 5)); c, d = sd * math.cos(a), math.sin(a); path([(c * .22, .5, .1 + d * .22), (c * l * .45, up, .1 + d * l * .45), (c * l * .8, .55, .1 + d * l * .8), (c * l, -.03, .1 + d * l)], thick, 'spider', thick * .35)
            [ball(sd * u, v, r, 'eye', w) for u, v, r, w in ((.09, .66, .055, .45), (.2, .7, .04, .36))]; path([(sd * .11, .5, .44), (sd * .15, .3, .58), (sd * .07, .14, .52)], .07, 'char', .012)
    sub(At(x, y, z) @ Rot(turn, 'Y') @ scale(s), f)
def stalag(x, z, h, r, mat='cave', lean=0): sub(At(x, -.05, z) @ Rot(lean, 'Z'), lambda: drip(h, r, mat))
def drip(h, r, mat):                           # grown drop by drop: bulges, runs down the sides, never quite round
    T = np.linspace(0, 1, 30); o = U_(0, 9); ob = lathe([(max(.012, r * (1.35 * (1 - t) ** 1.5 + .3 * (1 - t) ** .5) * (1 + .13 * math.sin(t * h * 7 + o) + .07 * math.sin(t * h * 17 + o * 2))), h * t) for t in T], mat, 26)
    for p in ob.data.vertices: a = math.atan2(p.co.z, p.co.x); k = 1 + .13 * math.sin(a * 3 + o + p.co.y * .8) + .09 * math.sin(a * 7 + o * 3); t = p.co.y / h; p.co.x = p.co.x * k + .1 * r * math.sin(t * 5 + o) ; p.co.z = p.co.z * k + .1 * r * math.cos(t * 4 + o)

# ------------------------------------------------------------------ spider's lair
@on('spider', 140, 160)
def p_spider_stalagmites(): [stalag(*a) for a in ((-.1, -.2, 3.5, .5), (.75, .2, 2.1, .4, 'cave', -4), (-.9, .25, 1.6, .36, 'cave', 5), (.2, .8, .9, .28), (1.2, .85, .6, .2))]; [rod(a, b, .018, 'silk', None, 5) for a, b in (((-.05, 2.5, 0), (.72, 1.6, .3)), ((-.05, 2.0, .1), (.7, 1.1, .4)), ((-.1, 1.6, .1), (-.85, 1.1, .4)), ((0, 2.2, .1), (.74, 1.35, .35)))]
@on('spider', 170, 150, 20)
def p_spider_web(): stalag(-1.75, 0, 3.4, .42, 'cave', -3); stalag(1.7, 0, 2.9, .4, 'cave', 4); sub(At(-.05, 1.75, .05), lambda: web(1.45, 11, 7, seed=4)); spiderly(.3, .1, .3, 0, 1.7, .1); sub(At(-.55, 1.3, .1) @ Rot(20, 'Z'), lambda: lathe([(.02, -.3), (.14, -.15), (.16, .1), (.02, .3)], 'silk', 12))
@on('spider', 130, 110)
def p_spider_eggs():
    for x, y, z, r in ((-.45, .45, -.2, .56), (.45, .4, -.1, .48), (0, .38, .5, .46), (-.85, .28, .45, .33), (.85, .3, .5, .35), (.05, 1.0, .0, .42)): ball(x, y, r, 'silk', z, (.92, 1.12, .92), .16)
    ball(.02, .46, .2, 'black', .87, (1, .8, .3)); [ball(x, y, .045, 'eye', .95) for x, y in ((-.05, .5), (.08, .47))]; [rod((U_(-.8, .8), .5, U_(-.3, .4)), (a * 1.5, .0, b * 1.3), .02, 'silk', None, 5) for a, b in ((-1, .4), (-.8, .8), (.2, 1), (.9, .7), (1, -.1), (-1, -.4), (.55, 1))]
@on('spider', 100, 170, 10)
def p_spider_cocoon():                         # somebody hangs in it, wrapped up to the chin
    path([(-.95, -.1, -.3), (-.85, 1.6, -.3), (-.6, 3.1, -.25), (.0, 3.9, -.1), (.5, 3.8, .1)], .24, 'cave', .13); rod((.12, 3.85, .0), (.12, 3.2, .05), .035, 'silk'); lathe([(.03, -1.25), (.2, -1.1), (.33, -.6), (.42, .0), (.44, .4), (.34, .75), (.2, .95), (.06, 1.25)], 'silk', 18, .12, 2.0, .05)
    for i in range(9): ring(.12, .95 + .22 * i, [.27, .33, .38, .42, .44, .44, .4, .33, .24][i], .03, 'silk', .05, 90 + U_(-16, 16), 'X')
    sub(At(.12, 2.62, .34) @ Rot(-18, 'X') @ Rot(12, 'Z'), lambda: skull('oldbone', 0, 0, .27)); pile(1.0, .7, .15, 'cave', 5, 'cave')
@on('spider', 170, 120, 24, 40)
def p_spider_mother(): spiderly(0, 0, 1.25, 0, 0, .085)
@on('spider', 140, 110)
def p_spider_burrow():                         # a funnel of silk goes down between the rocks
    sub(Rot(-90, 'X'), lambda: relief(lambda X, Y: .75 * np.exp(-((np.hypot(X, Y * 1.1) - .75) / .34) ** 2) + .3 * noise(X, Y, .9) * np.clip(1.5 - np.hypot(X, Y), 0, 1), 'cave+silk', -1.5, 1.5, -1.4, 1.4, 40, rough=.05, cut=.02)); ball(0, .42, .56, 'black', 0, (1, .14, .92)); [ball(x, .52, .065, 'eye', z) for x, z in ((-.13, .12), (.09, .1), (-.03, -.04), (.16, -.06))]
    [rock(1.3 * math.cos(a), 1.15 * math.sin(a), U_(.25, .5), .9, 'cave') for a in np.linspace(.4, 6.3, 9)]; path([(.2, .3, .3), (.45, .95, .5), (.75, .7, .75), (.9, .35, .95)], .08, 'spider', .025); path([(-.15, .3, .3), (-.3, .95, .6), (-.4, .65, .95), (-.45, .3, 1.1)], .08, 'spider', .025)
@on('spider', 110, 110, 20)
def p_spider_shrooms(): rock(-.2, -.3, .7, .6, 'cave'); [shroom(x, z, h, r, 'glowcap', 'pale', l, False) for x, z, h, r, l in ((-.1, .2, 1.3, .42, 4), (.5, .25, .9, .32, -10), (-.6, .4, .75, .28, 12), (.15, .65, .5, .22, -4), (.85, .5, .4, .17, -14))]
@on('spider', 140, 110)
def p_spider_rocks(): rock(-.35, -.2, 1.0, 1.1, 'cave+silk'); rock(.85, .15, .6, .9, 'cave+silk'); rock(-.8, .85, .3, .8, 'cave'); [rod(a, b, .018, 'silk', None, 5) for a, b in (((-.1, 1.0, .1), (.9, .55, .4)), ((.1, .8, .2), (.8, .3, .7)), ((-.3, .9, .4), (.3, .05, 1.1)), ((-.7, .8, .3), (-.85, .3, .9)))]
@on('spider', 130, 76)
def p_spider_silk(): sub(At(0, .06, 0) @ Rot(-90, 'X'), lambda: web(1.45, 12, 6, seed=9, w=.02)); ball(.35, .14, .2, 'silk', .2, (1.5, .7, .8), .2); ball(-.4, .1, .14, 'silk', -.3, (1.2, .7, .9), .2)
@on('spider', 110, 64, 30)
def p_spider_bones(): ribs(4, .42, 'oldbone', .05, .8, -.2); sub(At(.6, .28, .3) @ Rot(-10, 'Y') @ Rot(-14, 'X'), lambda: skull('oldbone', 0, 0, .3)); bonerod((-.8, .08, .6), (.0, .08, .75)); [rod((U_(-.6, .5), .4, U_(-.3, .3)), (1.0 * math.cos(a), .02, .8 * math.sin(a)), .016, 'silk', None, 5) for a in (.3, 1.2, 2.2, 3.3, 5.5)]
@on('spider', 120, 60)
def p_spider_babies(): [spiderly(x, z, s * 1.35, t, 0, .12, False) for x, z, s, t in ((-.75, 0, .27, 30), (.1, .45, .22, -50), (.75, -.25, .25, 80), (.15, -.5, .18, 10), (-.35, .8, .17, -20))]

# ------------------------------------------------------------------ blood river
@on('blood', 180, 190, 45, 30)
def p_blood_tree():                            # it drinks from the river
    roots(7, .38, 1.0, 'bloodbark', .6); path([(0, -.1, 0), (-.15, .8, 0), (.12, 1.6, .05), (0, 2.3, 0)], .38, 'bloodbark', .22); e = []; [limb((0, 1.5 + .16 * i, 0), (math.cos(1.26 * i), .5, math.sin(1.26 * i)), 1.05, .15, 'bloodbark', 1, .34, 2, .15, e) for i in range(5)]
    for p in e: L = U_(.25, .6); rod(p, (p[0], p[1] - L, p[2]), .02, 'blood', .03); ball(p[0], p[1] - L - .09, .1, 'blood', p[2], (.9, 1.35, .9))
@on('blood', 140, 170, 15, 30)
def p_blood_stakes():                          # what became of the last visitors
    pile(1.35, .8, .2, 'mud', 3)
    for x, z, h, l, t, s in ((-.85, 0, 2.6, 5, 14, .36), (.0, -.2, 3.4, -2, -6, .4), (.85, .1, 2.2, -8, -20, .36), (.4, .5, 1.3, 9, 8, .32)): sub(At(x, 0, z) @ Rot(l, 'Z'), lambda: (rod((0, -.1, 0), (0, h, 0), .075, 'bloodbark', .035, 8), rod((0, h - .7, 0), (0, h - .25, 0), .078, 'blood', .06, 8), sub(At(0, h - .2, .08) @ Rot(-24, 'X') @ Rot(t, 'Y'), lambda: skull('oldbone', 0, 0, s, jaw=s > .35))))
@on('blood', 130, 130, 30)
def p_blood_font():                            # a basin that never runs dry
    block(0, 0, 0, 1.7, .25, 1.7, 'darkstone'); lathe([(.5, .25), (.3, .45), (.26, .95), (.5, 1.2), (.95, 1.45), (1.0, 1.65), (.86, 1.65), (.7, 1.5), (.01, 1.45)], 'darkstone', 28); ball(0, 1.58, .85, 'blood', 0, (1, .05, 1))
    for a, y in ((.8, .7), (1.9, .95), (3.0, .6), (.1, 1.0)): c, s = math.cos(a), math.sin(a); path([(c * .82, 1.63, s * .82), (c * 1.02, 1.62, s * 1.02), (c * 1.0, 1.4, s * 1.0), (c * .9, y + .3, s * .9)], .07, 'blood', .045)
    [sub(Rot(a, 'Y') @ At(0, 1.42, .98), lambda: skull('oldbone', 0, 0, .23)) for a in (0, 72, -72)]; ball(.3, .27, .4, 'blood', .7, (1.1, .06, .5))
@on('blood', 130, 130, 0, 34)
def p_blood_heart():                           # as big as an ox, and still beating
    Z, T, r = LAVA['Zb'], LAVA['Zt'], '#a03a38'
    Vsculpt('bigheart', lambda: (Z((-.08, 1.0, 0), (.82, .85, .68), r, .2, wet=.8), Z((.3, 1.25, .05), (.62, .62, .58), '#ac4440', .2, wet=.8), Z((.12, .5, .1), (.45, .5, .42), '#8c2c2e', .2, wet=.8), T([(.1, 1.7, 0), (.2, 2.2, 0), (.62, 2.4, .05), (.95, 2.15, .1)], [.27, .24, .2, .19], '#b8625a', .1, wet=.7), T([(-.35, 1.6, .1), (-.5, 2.1, .1), (-.75, 2.35, .15)], [.2, .17, .16], '#6c3450', .1, wet=.7), T([(-.05, 1.65, .25), (-.02, 2.15, .3)], [.17, .15], '#b8625a', .1, wet=.7),
        T([(.15, 1.7, .5), (.05, 1.3, .72), (.2, .9, .66), (.1, .5, .52)], [.06, .055, .045, .03], '#6c2038', .05, wet=.8), T([(.05, 1.3, .7), (-.35, 1.05, .7), (-.5, .7, .55)], [.05, .04, .025], '#6c2038', .05, wet=.8), T([(-.6, 1.5, .35), (-.72, 1.0, .35)], [.05, .03], '#6c2038', .05, wet=.8)), 'clay')
    pile(1.4, .9, .3, 'mud', 6, 'darkstone'); ball(.1, .22, .8, 'blood', .5, (1.25, .1, .6)); [path([(x * .5, .5, z * .5), (x, .3, z), (x * 1.4, .05, z * 1.3)], .1, 'meat', .035) for x, z in ((-1, .4), (-.8, -.3), (1, .3), (.9, -.4), (-.5, .8))]
@on('blood', 180, 130, 34, 36)
def p_blood_ferry():                           # a boat of ribs and hide
    path([(1.8 * t, .1 + .75 * abs(t) ** 2.6, 0) for t in np.linspace(-1, 1, 13)], .1, 'oldbone', .09)
    for t in np.linspace(-.78, .78, 8): w = .7 * (1 - abs(t) ** 2.4); [path([(1.8 * t, .12 + .4 * abs(t) ** 2.6, 0), (1.8 * t, .28 + .4 * abs(t) ** 2.6, s * w * .7), (1.8 * t, .85 + .3 * abs(t) ** 2.6, s * w)], .06, 'oldbone', .035) for s in (-1, 1)]
    n = 18; T = np.linspace(-.97, .97, n)
    for s in (-1, 1): mesh([(1.78 * t, (.1 + .08 * k) + (.13 * k) + .5 * abs(t) ** 2.6 * (1 - .1 * k), s * .66 * (1 - abs(t) ** 2.4) * math.sin(.4 + k * .39)) for k in range(4) for t in T], [(k * n + i, k * n + i + 1, k * n + n + i + 1, k * n + n + i) for k in range(3) for i in range(n - 1)], 'leather', False)
    box(-.4, .5, .25, .07, 'ashwood', 1.0); sub(At(-1.78, 1.0, 0) @ Rot(-58, 'Y') @ Rot(-14, 'X'), lambda: skull('oldbone', 0, 0, .3)); path([(1.55, .6, 0), (1.72, 1.6, 0), (1.6, 2.15, 0), (1.3, 2.2, 0)], .05, 'oldbone', .035); rod((1.3, 2.2, 0), (1.3, 1.95, 0), .015, 'chain'); lathe([(.1, 1.6), (.13, 1.66), (.13, 1.86), (.04, 1.96)], 'lamp', 8, 1.3); [ring(1.3, y, .14, .025, 'rust', 0, 90, 'X') for y in (1.63, 1.87)]; pile(1.6, .9, .08, 'blood', 5)
@on('blood', 140, 130, 20)
def p_blood_fangs(): [path([(x + q * x * .28, h * (1 - (1 - t) ** 1.5) - .1, z - .25 * math.sin(t * 2.2) * h * .3) for t in np.linspace(0, 1, 9) for q in [t * t]], r, 'bone', .012) for x, z, h, r in ((-1.0, .1, 2.1, .3), (-.35, -.25, 2.9, .34), (.4, -.25, 2.6, .33), (1.05, .15, 1.9, .28), (-.6, .65, 1.0, .2), (.65, .7, 1.1, .2))]; [ball(x, .1, r, 'meat', z, (1, .6, 1), .2) for x, z, r in ((-1.0, .1, .48), (-.35, -.2, .55), (.4, -.2, .55), (1.05, .15, .45), (-.6, .65, .34), (.65, .7, .34), (0, .3, .5))]
@on('blood', 130, 166, 20)
def p_blood_eyes():                            # they follow you
    for x, z, h, r, l, t in ((-.1, -.2, 2.5, .36, 5, -8), (.65, .1, 1.7, .29, -13, 16), (-.8, .2, 1.4, .27, 16, -18), (.15, .6, .85, .22, -5, 5)):
        def f(): path([(0, -.05, 0), (.08, h * .4, .04), (-.04, h * .75, 0), (0, h, 0)], r * .42, 'meat', r * .34); sub(At(0, h + r * .7, .02) @ Rot(-22, 'X') @ Rot(t, 'Y'), lambda: (ball(0, 0, r * 1.12, 'meat', -.05), ball(0, 0, r, 'white', .06), ball(0, 0, r * .5, 'yellow', .06 + r * .6, (1, 1, .95)), ball(0, 0, r * .3, 'black', .06 + r * .84, (.5, 1, .9))))
        sub(At(x, 0, z) @ Rot(l, 'Z'), f)
    ball(0, .05, .8, 'meat', .15, (1.2, .3, .9), .25)
@on('blood', 140, 110)
def p_blood_rocks(): rock(-.35, -.2, 1.0, 1.1, 'darkstone+gore'); rock(.85, .1, .6, .9, 'darkstone+gore'); rock(-.8, .8, .32, .8, 'darkstone'); [ball(x, .06, r, 'blood', z, (1.2, .12, 1)) for x, z, r in ((.3, .85, .4), (.75, .9, .22))]
@on('blood', 130, 70)
def p_blood_pool(): sub(Rot(-90, 'X'), lambda: relief(lambda X, Y: .07 - .5 * np.maximum(np.hypot(X / 1.4, Y / 1.0) + .5 * noise(X, Y, .6) - .85, 0), 'blood', -1.8, 1.8, -1.4, 1.4, 30, cut=.012)); [ball(x, .08, r, 'blood', z, (1, .8, 1)) for x, z, r in ((-.5, .1, .16), (.2, -.2, .11), (.45, .25, .2), (-.1, .4, .08))]; sub(At(-.1, .08, -.2) @ Rot(20, 'Y') @ Rot(-30, 'X'), lambda: skull('oldbone', 0, 0, .3, jaw=False))
@on('blood', 110, 70)
def p_blood_skulls(): [sub(At(x, y, z) @ Rot(t, 'Y') @ Rot(-18 + n, 'X'), lambda: skull('oldbone', 0, 0, s, jaw=False)) for x, y, z, t, n, s in ((-.55, .26, .1, -60, 0, .32), (.1, .26, .35, -20, 6, .33), (.65, .24, -.1, 5, -4, .3), (.05, .25, -.4, -80, 0, .3), (.08, .62, .0, -40, 5, .31))]; pile(1.1, .8, .1, 'mud', 8)
@on('blood', 110, 60)
def p_blood_guts():
    r = random.Random(3); P = [(-.8 + 1.6 * t + .22 * math.sin(t * 19), .13 + .07 * math.sin(t * 27), .42 * math.sin(t * 23)) for t in np.linspace(0, 1, 60)]; path(P, .11, 'meat', .1); ball(0, .03, .85, 'blood', 0, (1.2, .06, .8))

# ------------------------------------------------------------------ pyramid
def signs(w, h, n, seed, z, mat='char', s=.09):  # a column of picture writing on the plane x y
    r = random.Random(seed)
    for i in range(n):
        for j in range(max(1, round(w / .26))): x, y, k = (j - (round(w / .26) - 1) / 2) * .26, h * (i + .5) / n, r.randrange(6); [lambda: ring(x, y, s * .75, .018, mat, z), lambda: box(x, y, .035, s * 2, mat, .02, z, 0), lambda: slab([(x - s, y - s), (x + s, y - s), (x, y + s)], mat, .02, z, .004), lambda: [box(x, y + q, s * 1.8, .035, mat, .02, z, 0) for q in (-.05, .05)], lambda: (ball(x, y, s * .5, mat, z, (1.6, .8, .3)), box(x, y - s, .03, s, mat, .02, z, 0)), lambda: path([(x - s, y, z), (x - s * .3, y + s * .6, z), (x + s * .3, y - s * .3, z), (x + s, y + s * .3, z)], .02, mat)][k]()
@on('pyramid', 110, 160, 24)
def p_pyramid_sarcophagus():                   # stands open enough to show who is inside: gold outside, lid leaning beside it
    w = lambda Y: np.interp(Y, [0, .12, .5, 1.6, 2.1, 2.35, 2.5, 2.9, 3.12], [.4, .46, .44, .68, .7, .55, .46, .44, .2]); g = lambda X, Y: .5 * np.sqrt(np.clip(1 - (X / w(Y)) ** 4, 0, 1)) - 4 * np.maximum(np.abs(X) - w(Y), 0) - 4 * np.maximum(np.abs(Y - 1.56) - 1.56, 0)
    face = lambda X, Y: np.maximum(g(X, Y), smax(ell(X, Y, 0, 2.62, .27, .34, .34, .34), ell(X, Y, 0, 2.58, .06, .14, .14, .62)) - .06 * dent(X, Y, -.11, 2.68, .07, .03, 2) - .06 * dent(X, Y, .11, 2.68, .07, .03, 2) - .05 * dent(X, Y, 0, 2.42, .09, .02, 2)); block(0, 0, -.1, 1.5, .25, 1.4, 'sandstone')
    def lid(): relief(face, 'gilt', -.8, .8, -.05, 3.2, 70); relief(lambda X, Y: np.where((np.sin(Y * 21) > .35) & (Y < 1.5) | (np.abs(np.sin(Y * 13 + np.abs(X) * 5)) > .8) & (Y > 2.15) & (np.abs(X) > .27), g(X, Y) + .025, -1), 'lapis', -.8, .8, -.05, 3.2, 70); [path([(s * .5, 1.95, .5), (s * .1, 1.65, .62), (-s * .22, 1.85, .62)], .085, 'gilt', .06) for s in (-1, 1)]; [ball(s * .11, 2.68, .055, 'black', .62, (1.5, .6, .5)) for s in (-1, 1)]; rod((0, 2.32, .58), (0, 2.02, .66), .05, 'lapis', .03)
    sub(At(0, .25, -.1) @ Rot(-4, 'X'), lid); pile(1.1, .8, .14, 'sand', 4, 'sandstone')
@on('pyramid', 130, 150, 40, 34)
def p_pyramid_jackal():                        # the keeper of the door, lying on his chest
    block(0, 0, 0, 1.15, .75, 2.5, 'sandstone'); [sub(At(s * .585, .1, 0) @ Rot(90 * s, 'Y'), lambda: signs(2.2, .55, 2, 5, .0)) for s in (-1, 1)]; sub(At(0, .1, 1.26), lambda: signs(.9, .55, 2, 8, .0)); m = 'jackal'
    path([(0, 1.05, -.95), (0, 1.12, -.2), (0, 1.2, .45)], .3, m, .27); ball(0, 1.05, .37, m, -.85, (1.05, .9, 1.1)); path([(0, 1.25, .45), (0, 1.65, .62), (0, 1.98, .72)], .22, m, .16); ball(0, 2.12, .22, m, .76, (.95, .9, 1.15)); path([(0, 2.1, .85), (0, 2.02, 1.2), (0, 1.99, 1.38)], .14, m, .07)
    for s in (-1, 1): sub(At(s * .13, 2.22, .66) @ Rot(-s * 9, 'Z'), lambda: lathe([(.1, 0), (.105, .2), (.06, .45), (.005, .68)], m, 10, squash=.55)); ball(s * .13, 2.16, .045, 'lamp', .95); path([(s * .24, 1.0, .5), (s * .26, .88, .85), (s * .26, .84, 1.22)], .11, m, .09); path([(s * .34, 1.0, -.85), (s * .4, .9, -.4), (s * .38, .84, -.05)], .14, m, .08)
    ring(0, 1.62, .22, .055, 'gilt', .6, 70, 'X'); ring(0, 1.48, .26, .05, 'gilt', .55, 70, 'X'); path([(.1, 1.0, -1.2), (.3, .75, -1.35), (.3, .35, -1.32)], .07, m, .04)
@on('pyramid', 110, 180, 30)
def p_pyramid_pillar():                        # a painted papyrus column
    lathe([(.7, 0), (.7, .25), (.5, .3), (.44, .5), (.52, 1.0), (.5, 2.4), (.42, 2.9), (.6, 3.2), (.78, 3.5), (.8, 3.6), (.6, 3.62)], 'sandstone', 26); block(0, 3.6, 0, 1.05, .3, 1.05, 'sandstone+sand')
    for y, r, m in ((.95, .53, 'dyed'), (1.08, .535, 'lapis'), (2.45, .505, 'lapis'), (2.58, .49, 'gilt'), (2.7, .47, 'dyed')): ring(0, y, r, .045, m, 0, 90, 'X')
    for a in np.linspace(0, 6.283, 13)[:-1]: c, s = math.cos(a), math.sin(a); path([(c * .46, 2.95, s * .46), (c * .63, 3.2, s * .63), (c * .8, 3.5, s * .8)], .05, 'agave', .09)
    [sub(Rot(a, 'Y') @ At(0, 1.2, .53), lambda: signs(.26, 1.15, 5, 3 + a, 0)) for a in (-62, -20, 22, 64)]; pile(1.0, .8, .14, 'sand', 9, 'sandstone')
@on('pyramid', 140, 110, 20)
def p_pyramid_jars():                          # four jars with four heads, better not opened
    m = ('marble', 'pot', 'sandstone', 'marble')
    for i, (x, z, s) in enumerate(((-1.05, 0, 1), (-.35, .1, 1.08), (.4, .05, 1), (1.1, .15, .95))):
        def f():
            lathe([(.2, 0), (.24, .05), (.35, .55), (.33, .85), (.24, 1.0), (.26, 1.05), (.22, 1.1)], m[i], 22); sub(At(0, .25, .32) @ Rot(-6, 'X'), lambda: signs(.26, .6, 3, i, .02)); ring(0, 1.03, .27, .04, 'lapis' if i % 2 else 'gilt', 0, 90, 'X'); ball(0, 1.28, .23, m[i], .02)
            if i == 0: path([(0, 1.28, .1), (0, 1.2, .42)], .13, m[i], .07); [path([(s2 * .12, 1.4, 0), (s2 * .15, 1.72, 0)], .07, m[i], .01) for s2 in (-1, 1)]
            if i == 1: [ball(s2 * .21, 1.32, .09, m[i], 0) for s2 in (-1, 1)]; [rod((s2 * .13, 1.42, .05), (s2 * .2, 1.02, .16), .07, 'lapis') for s2 in (-1, 1)]
            if i == 2: path([(0, 1.3, .15), (0, 1.27, .32), (0, 1.15, .38)], .08, 'gilt', .01)
            if i == 3: ball(0, 1.22, .15, m[i], .17, (1.1, .75, 1)); [ball(s2 * .17, 1.44, .07, m[i], 0) for s2 in (-1, 1)]
            [ball(s2 * .09, 1.33, .035, 'black', .22) for s2 in (-1, 1)]
        sub(At(x, 0, z) @ scale(s), f)
    pile(1.5, .7, .1, 'sand', 11)
@on('pyramid', 90, 150, 30, 22)
def p_pyramid_brazier(): block(0, 0, 0, .9, .22, .9, 'sandstone'); lathe([(.3, .22), (.17, .4), (.14, 1.5), (.2, 1.62), (.55, 1.85), (.62, 2.0), (.52, 2.0), (.01, 1.85)], 'gilt', 22); [ring(0, y, .16, .035, 'lapis', 0, 90, 'X') for y in (.6, 1.3)]; [rock(.3 * math.cos(a), .3 * math.sin(a), .14, .8, 'char', 1.88) for a in np.linspace(0, 6, 6)]; [sub(At(x, 1.95, z) @ Rot(l, 'Z'), lambda: lathe([(.12, 0), (.19, .2), (.12, .48), (.05, .7), (.005, h)], m, 10)) for x, z, h, l, m in ((0, 0, 1.1, 4, 'flame'), (.2, .1, .8, -10, 'flame'), (-.2, .05, .85, 12, 'flame'), (.02, .16, .6, -3, 'flame2'))]
@on('pyramid', 150, 110)
def p_pyramid_treasure():                      # what the thieves came for
    pile(1.35, 1.0, .75, 'gilt', 7); r = random.Random(5)
    for _ in range(170): a, d = r.uniform(0, 6.3), r.uniform(0, 1.25) ** .8; x, z = d * 1.2 * math.cos(a), d * .9 * math.sin(a); sub(At(x, max(.04, .82 - d * .62) + r.uniform(-.02, .08), z) @ Rot(r.uniform(0, 180), 'Y') @ Rot(r.uniform(-50, 50), 'X'), lambda: lathe([(.1, 0), (.1, .025)], 'gold', 10))
    sub(At(-.35, .95, .15) @ Rot(20, 'Z'), lambda: lathe([(.16, 0), (.05, .06), (.05, .22), (.2, .36), (.22, .6), (.18, .6), (.01, .4)], 'gold', 18)); sub(At(.45, .8, .25) @ Rot(-20, 'Y') @ Rot(-10, 'X'), lambda: skull('gold', 0, 0, .3)); [sub(At(x, y, z), lambda: gem(m, r=.12, h=.14)) for x, y, z, m in ((-.7, .5, .6, 'ruby'), (.05, .6, .75, 'emerald'), (.9, .4, .55, 'blue'), (.1, .98, -.1, 'ruby'))]
    path([(.7, .72, -.1), (.9, 1.2, -.1), (.88, 1.65, -.1), (.68, 1.85, -.1), (.52, 1.7, -.1)], .06, 'gold'); [ring(.88, y, .07, .02, 'lapis', -.1, 90, 'X') for y in (1.0, 1.25, 1.5)]
@on('pyramid', 130, 110, 40)
def p_pyramid_scarab():                        # a stone beetle with the sun between its feet
    block(0, 0, 0, 1.6, .5, 2.0, 'sandstone'); m = 'agave'; ball(0, .82, .72, m, -.15, (.9, .62, 1.15)); ball(0, .8, .5, m, .6, (1.1, .62, .6)); ball(0, .76, .3, m, .95, (1.1, .6, .7)); path([(0, 1.27, -.95), (0, 1.29, -.2), (0, 1.17, .42)], .03, 'gilt'); path([(.6, .92, .32), (.32, 1.15, .38), (0, 1.19, .4), (-.32, 1.15, .38), (-.6, .92, .32)], .035, 'gilt')
    [path([(s * .5, .7, z), (s * .85, .8, z + d), (s * .92, .52, z + d * 2.2)], .08, m, .05) for s in (-1, 1) for z, d in ((-.55, -.15), (0, .05), (.5, .2))]; ball(0, .85, .28, 'gold', 1.25); pile(1.2, 1.1, .1, 'sand', 13)
@on('pyramid', 100, 140, 20)
def p_pyramid_stele(): slab([(-.7, 0), (-.7, 2.2)] + [(.7 * math.cos(a), 2.2 + .6 * math.sin(a)) for a in np.linspace(math.pi * .95, .05, 9)] + [(.7, 2.2), (.7, 1.2), (.62, 0)], 'sandstone', .35, 0, .05); sub(At(0, .2, .19), lambda: signs(1.1, 1.75, 7, 21, 0)); ball(0, 2.35, .2, 'gilt', .18, (1, 1, .4)); [slab([(s * .2, 2.4), (s * .62, 2.5), (s * .58, 2.3), (s * .22, 2.25)], 'lapis', .05, .19, .01) for s in (-1, 1)]; pile(1.0, .7, .3, 'sand', 15, 'sandstone')
@on('pyramid', 140, 110)
def p_pyramid_blocks(): block(-.4, 0, -.3, 1.2, .75, 1.0, 'sandstone+sand', .07, 6); block(.85, 0, .1, .85, .6, .8, 'sandstone+sand', .07, -16); block(-.3, .75, -.35, .95, .6, .8, 'sandstone+sand', .07, -9); sub(At(-.3, .25, .95) @ Rot(20, 'Y') @ Rot(-28, 'X'), lambda: (box(0, 0, .8, .55, 'sandstone', .5, 0, .06), signs(.55, .4, 2, 31, .26))); pile(1.5, 1.1, .15, 'sand', 17, 'sandstone')
@on('pyramid', 130, 66)
def p_pyramid_sand(): pile(1.4, 1.0, .45, 'sand', 19, 'sandstone')
@on('pyramid', 90, 56)
def p_pyramid_coins():
    r = random.Random(8)
    for _ in range(34): sub(At(r.gauss(0, .42), .04 + r.random() * .06, r.gauss(0, .34)) @ Rot(r.uniform(0, 180), 'Y') @ Rot(r.uniform(-28, 28), 'X'), lambda: lathe([(.1, 0), (.1, .03)], 'gold', 10))
    sub(At(-.35, .14, .2) @ Rot(80, 'Z'), lambda: lathe([(.02, 0), (.16, .08), (.2, .3), (.17, .3), (.01, .12)], 'gold', 16)); ring(.45, .06, .14, .03, 'gold', .25, 80)

# ------------------------------------------------------------------ temple
def fluted(x, z, r, h, mat='marble', y=0, broken=False):
    ob = column(x, z, r, h, mat, broken, y, 24)
    if not broken: lathe([(r, y + h - .1), (r * 1.25, y + h + .1), (r * 1.3, y + h + .16)], mat, 24, x, 0, z); block(x, y + h + .14, z, r * 2.7, .18, r * 2.7, mat)
@on('temple', 100, 190, 30)
def p_temple_column(): block(0, 0, 0, 1.4, .25, 1.4, 'marble'); lathe([(.62, .25), (.65, .35), (.52, .46)], 'marble', 26); fluted(0, 0, .47, 3.3, 'marble', .42); [ring(0, y, .5, .04, 'gilt', 0, 90, 'X') for y in (.58, 3.5)]
@on('temple', 160, 120, 35)
def p_temple_fallen():                         # its drums rolled apart
    block(-1.1, 0, -.4, 1.2, .25, 1.2, 'marble'); fluted(-1.1, -.4, .45, .9, 'marble', .25, True); sub(At(.35, .45, .1) @ Rot(18, 'Y') @ Rot(90, 'Z') @ At(0, -.6, 0), lambda: column(0, 0, .45, 1.1, 'marble', False, 0, 24)); sub(At(1.35, .4, .95) @ Rot(-40, 'Y') @ Rot(78, 'Z') @ At(0, -.3, 0), lambda: column(0, 0, .43, .6, 'marble', True, 0, 24)); [rock(x, z, r, .8, 'marble') for x, z, r in ((-.2, 1.1, .24), (-1.2, .75, .3), (.55, 1.2, .14))]
@on('temple', 100, 170, 15)
def p_temple_statue():                         # a mourner in stone, hands inside the sleeves
    block(0, 0, 0, 1.5, .6, 1.4, 'marble'); block(0, .6, 0, 1.2, .15, 1.1, 'marble')
    def f():
        ob = lathe([(.52, 0), (.46, .5), (.38, 1.2), (.42, 1.6), (.36, 1.9), (.17, 2.05), (.14, 2.15)], 'marble', 48)
        for p in ob.data.vertices: a = math.atan2(p.co.z, p.co.x); k = 1 + .09 * math.sin(a * 9 + p.co.y * 1.1) * max(0, 1 - p.co.y / 1.7) + .03 * math.sin(a * 5 + 2); p.co.x *= k; p.co.z *= k * .85
        for s in (-1, 1): path([(s * .36, 1.72, .02), (s * .45, 1.38, .18), (s * .12, 1.2, .42)], .15, 'marble', .17)
        relief(lambda X, Y: smax(ell(X, Y, 0, 2.3, .32, .42, .42), ell(X, Y, 0, 2.0, .4, .25, .3)) - .8 * dent(X, Y, 0, 2.24, .17, .24, 4), 'marble', -.5, .5, 1.75, 2.8, 70, -.05, cut=-.25); ball(0, 2.24, .19, 'black', .1, (.9, 1.25, .5)); ball(0, 2.38, .31, 'marble', -.12, (1, 1.05, .9))
    sub(At(0, .75, 0) @ Rot(-10, 'X'), f); candle(-.55, .55, .3, .06, .6); candle(.5, .5, .2, .06, .6)
@on('temple', 150, 130, 30)
def p_temple_altar():
    block(0, 0, 0, 2.8, .2, 1.6, 'marble'); block(0, .2, 0, 2.2, .8, 1.0, 'marble'); block(0, 1.0, 0, 2.6, .18, 1.3, 'marble'); box(0, .78, .8, 1.0, 'dyed', .04, .67, .01); box(0, 1.2, .8, .035, 'dyed', 1.32, 0, .01); box(0, .32, .8, .07, 'gilt', .05, .68, .01); sub(At(0, .8, .7), lambda: (ring(0, 0, .2, .03, 'gilt'), box(0, 0, .05, .4, 'gilt', .03), box(0, 0, .4, .05, 'gilt', .03)))
    sub(At(0, 1.24, .05) @ Rot(-14, 'X'), lambda: skull('gold', 0, .22, .36)); [candle(x, z, h, .07, 1.18) for x, z, h in ((-1.05, 0, .55), (-.85, .3, .3), (-.75, -.2, .45), (1.05, .05, .5), (.82, .32, .35), (.78, -.2, .6))]
@on('temple', 110, 150, 10)
def p_temple_candles():                        # an iron tree with too many candles
    lathe([(.45, 0), (.4, .08), (.12, .16), (.07, .3), (.06, 2.2)], 'rust', 16); candle(0, 0, .4, .075, 2.2)
    for y, R, n in ((1.05, .95, 7), (1.7, .6, 5)):
        for i in range(n): a = 6.283 * i / n + y; c, s = math.cos(a), math.sin(a); path([(0, y - .3, 0), (c * R * .55, y - .32, s * R * .55), (c * R, y, s * R)], .045, 'rust', .035); lathe([(.05, y), (.13, y + .05), (.13, y + .07)], 'rust', 12, c * R, 0, s * R); candle(c * R, s * R, U_(.2, .42), .06, y + .06)
@on('temple', 130, 160, 25, 26)
def p_temple_gong():
    [(box(s * 1.15, 1.45, .2, 2.9, 'darkwood', .2), box(s * 1.15, .1, .28, .2, 'darkwood', 1.0)) for s in (-1, 1)]; box(0, 2.9, 2.9, .22, 'darkwood', .26); [ball(s * 1.45, 2.95, .16, 'gilt') for s in (-1, 1)]; [rod((s * .45, 2.8, 0), (s * .45, 2.25, 0), .03, 'straw') for s in (-1, 1)]
    relief(lambda X, Y: np.where(np.hypot(X, Y) < .88, .1 + .05 * np.cos(np.hypot(X, Y) * 21) * np.exp(-np.hypot(X, Y)) + .22 * np.exp(-(np.hypot(X, Y) / .2) ** 4), -1), 'bronze', -.9, .9, -.9, .9, 60, 0, (0, 1.5)); ring(0, 1.5, .86, .06, 'bronze', .06); sub(At(1.3, .55, .45) @ Rot(-16, 'Z'), lambda: (rod((0, -.5, 0), (0, .5, 0), .04, 'wood'), ball(0, .6, .16, 'dyed')))
@on('temple', 170, 180, 35, 26)
def p_temple_arch():                           # the rest of the wall is gone
    for s in (-1, 1): block(s * 1.15, 0, 0, .8, .22, .8, 'marble'); [block(s * 1.15, .22 + .42 * i, 0, .58, .41, .58, 'marble', .05, U_(-3, 3)) for i in range(5)]
    for i in range(7):
        if i != 5: a = math.radians(180 - 180 * (i + .5) / 7); sub(At(1.15 * math.cos(a), 2.36 + 1.0 * math.sin(a), 0) @ Rot(math.degrees(a) - 90, 'Z'), lambda: box(0, 0, .5, .5, 'marble', .56, 0, .05))
    sub(At(0, 3.42, .3), lambda: skull('marble', 0, 0, .27)); block(.2, -.02, .85, .5, .42, .5, 'marble', .05, 30); rock(-.45, .9, .2, .8, 'marble')
@on('temple', 110, 100, 30)
def p_temple_basin(): lathe([(.55, 0), (.5, .1), (.24, .25), (.22, .7), (.5, .85), (.85, 1.0), (.9, 1.2), (.78, 1.2), (.01, 1.02)], 'marble', 30); ball(0, 1.12, .78, 'water', 0, (1, .03, 1)); ring(0, 1.2, .85, .05, 'gilt', 0, 90, 'X'); [ball(x, 1.15, .09, 'petal', z, (1.3, .2, 1)) for x, z in ((-.3, .1), (.2, .3), (.35, -.2), (-.1, -.35))]
@on('temple', 110, 60)
def p_temple_wax(): [candle(x, z, h, r) for x, z, h, r in ((0, 0, .55, .1), (-.35, .1, .32, .09), (.3, .2, .4, .08), (-.1, .4, .2, .1), (.55, -.15, .25, .09), (-.6, -.2, .18, .09), (.15, -.35, .3, .08))]; [ball(x, .02, r, 'wax', z, (1.3, .15, 1)) for x, z, r in ((0, .1, .4), (.4, .1, .3), (-.45, 0, .3))]
@on('temple', 110, 60)
def p_temple_rubble(): [rock(x, z, r, .8, 'marble') for x, z, r in ((-.6, -.1, .36), (.2, .3, .28), (.7, -.3, .3), (-.1, -.55, .18), (.9, .4, .14), (-.75, .6, .16))]; sub(At(.0, .2, -.05) @ Rot(50, 'Y') @ Rot(80, 'Z'), lambda: column(0, 0, .2, .5, 'marble', True, 0, 16))
@on('temple', 120, 60, 30)
def p_temple_offerings(): lathe([(.3, 0), (.5, .16), (.46, .16), (.01, .06)], 'bronze', 20, -.35); [ball(-.35 + x, .24, .13, m, z) for x, z, m in ((-.15, .05, 'dyed'), (.12, .1, 'dyed'), (0, -.15, 'straw'), (.02, .02, 'petal'))]; sub(At(.6, 0, .1), lambda: lathe([(.12, 0), (.18, .2), (.1, .38), (.06, .45), (.09, .5)], 'gilt', 16)); candle(.15, .45, .25, .07); candle(1.0, -.1, .18, .07); [ball(x, .03, .07, 'petal', z, (1.4, .3, 1)) for x, z in ((-.9, .4), (.3, .75), (.85, .5), (-.2, .7), (-1.0, -.2))]

# ------------------------------------------------------------------ oasis
def datepalm(x, z, lean, h, n=11, L=1.7, dates=True):
    P = [(x + lean * t * t, h * t, z) for t in np.linspace(0, 1, 7)]; path(P, .2, 'bark', .14); [ring(*[a + (b - a) * t for a, b in zip(P[i][:2], P[i + 1][:2])], .195 - .01 * i, .04, 'bark', z, 80, 'X') for i in range(6) for t in (.1, .6)]; tx, ty = P[-1][:2]
    [blade(tx, ty, z, 360 / n * i + U_(-9, 9), U_(.85, 1.15) * L, .3, 'agave' if i % 3 == 0 else 'jungle', U_(.55, 1.0), U_(1.0, 1.35), 21, .66, .35) for i in range(n)]
    if dates: [ball(tx + .26 * math.cos(a) + U_(-.07, .07), ty - .22 - .07 * j, .075, 'pot', z + .26 * math.sin(a) + U_(-.07, .07)) for a in (.5, 1.7, 2.8, 5.4) for j in range(5)]
@on('oasis', 170, 200, 30, 28)
def p_oasis_palm(): datepalm(-.4, 0, .75, 3.7); pile(.9, .7, .14, 'sand', 3); fern(-.8, .4, 7, .5, 'agave')
@on('oasis', 200, 200, 30, 32)
def p_oasis_palms(): datepalm(-.45, -.2, -.75, 3.4, 10, 1.45); datepalm(.45, .1, .85, 2.6, 10, 1.35); pile(1.1, .8, .14, 'sand', 5); tuft(0, .55, 26, .55, 'jungle2', .4, .035); rock(1.0, .6, .25, .7, 'sandstone')
@on('oasis', 184, 158, 20, 48)
def p_oasis_tent():                            # striped, the door is open
    n, R, h = 14, 1.6, 1.25; A = [6.283 * (i - .5) / n + math.pi / 2 for i in range(n + 1)]; q = lambda a, r, y: (r * math.cos(a), y, r * math.sin(a)); top = (0, 2.75, 0)
    for i in range(n):
        m = 'dyed' if i % 2 else 'canvas'; a, b = A[i], A[i + 1]; c = (a + b) / 2; mesh([q(a, R * 1.12, h), q(c, R * 1.16, h - .05), q(b, R * 1.12, h), q(b, R * .5, 1.9), q(a, R * .5, 1.9), q(b, .06, 2.75), q(a, .06, 2.75)], [(0, 1, 2, 3, 4), (4, 3, 5, 6)], m, False); mesh([q(a, R * 1.12, h + .01), q(c, R * 1.16, h - .04), q(b, R * 1.12, h + .01), q(c, R * 1.17, h - .32)], [(0, 1, 3), (1, 2, 3)], 'gilt' if i % 2 else 'dyed', False)
        if i not in (0,): mesh([q(a, R * 1.04, -.02), q(b, R * 1.04, -.02), q(b, R, h), q(a, R, h)], [(0, 1, 2, 3)], m, False)
    lathe([(R * .93, .02), (R * .93, h)], 'black', 20); sub(At(0, 0, R * .98), lambda: [slab([(s * .36, 0), (s * .1, 1.0 if s < 0 else .9), (s * .14, h), (s * .42, h)], 'canvas', .07, .06, .01) for s in (-1, 1)]); ball(0, 2.85, .13, 'gilt'); rod((0, 2.9, 0), (0, 3.3, 0), .025, 'wood'); mesh([(0, 3.3, 0), (0, 3.05, 0), (.5, 3.12, .05)], [(0, 1, 2)], 'dyed', False)
    [rod(q(a, R * 1.1, h), q(a, R * 1.75, .0), .018, 'straw', None, 5) for a in (.3, 1.1, 2.1, 2.9)]; slab([(-.4, 0), (.4, 0), (.4, .9), (-.4, .9)], 'dyed', .04).matrix_basis = At(0, .03, R + .75) @ Rot(-90, 'X') @ At(0, -.4, 0)
@on('oasis', 120, 140, 30)
def p_oasis_well():
    for k in range(3): [sub(Rot(360 / 11 * i + 16 * (k % 2), 'Y') @ At(0, .16 + .3 * k, .72), lambda: box(0, 0, .42, .29, 'sandstone', .3, 0, .05)) for i in range(11)]
    ball(0, .72, .58, 'black', 0, (1, .04, 1)); [rod((s * .85, 0, 0), (s * .82, 2.2, 0), .08, 'wood') for s in (-1, 1)]; rod((-1.05, 1.95, 0), (1.05, 1.95, 0), .07, 'wood'); rod((-.3, 1.95, 0), (.3, 1.95, 0), .13, 'straw'); rod((.1, 1.9, .1), (.1, 1.25, .1), .025, 'straw'); lathe([(.14, 0), (.19, .3), (.16, .3), (.13, .05)], 'wood', 14, .1, .95, .1); ring(.1, 1.25, .15, .02, 'iron', .1)
    [sub(At(0, 2.2, 0) @ Rot(s * 38, 'X'), lambda: [box(-.88 + .25 * i, s * -.0, .24, .05, 'straw', .95, s * .45, .02) for i in range(8)]) for s in (-1, 1)]; pile(1.2, 1.0, .1, 'sand', 7, 'sandstone')
@on('oasis', 140, 90, 25)
def p_oasis_camp():                            # pillows, a rug and a pipe, whoever sat here left in a hurry
    sub(Rot(-90, 'X'), lambda: (slab([(-1.5, -.8), (1.5, -.8), (1.5, .8), (-1.5, .8)], 'dyed', .06, .03, .01), [slab([(x - .12, -.72), (x + .12, -.72), (x + .12, .72), (x - .12, .72)], m, .065, .032, .005) for x, m in ((-1.25, 'gilt'), (-.95, 'lapis'), (.95, 'lapis'), (1.25, 'gilt'))], slab([(-.4, 0), (0, -.45), (.4, 0), (0, .45)], 'gilt', .065, .034, .005)))
    [ball(x, .25, .3, m, z, (1.15, .62, .9)) for x, z, m in ((-1.0, -.5, 'lapis'), (-.4, -.6, 'canvas'), (.35, -.62, 'dyed'))]; lathe([(.22, .05), (.26, .2), (.12, .4), (.05, .5), (.05, .95), (.13, 1.0), (.15, 1.1), (.02, 1.12)], 'gilt', 16, .9, 0, -.1); path([(.95, .55, -.05), (1.2, .7, .2), (1.0, .2, .5), (.5, .1, .4), (.2, .12, .25)], .03, 'leather', .025); lathe([(.12, .05), (.16, .15), (.14, .15), (.02, .08)], 'bronze', 14, -.3, 0, .3)
@on('oasis', 110, 100)
def p_oasis_agave(): [blade(0, 0, 0, 360 / 13 * i, U_(1.0, 1.3), .2, 'agave', 1.05, .55, 9, 0, .5) for i in range(13)]; [blade(0, .05, 0, 360 / 8 * i + 10, U_(.8, 1.0), .17, 'agave', 1.9, .5, 9, 0, .5) for i in range(8)]; pile(.8, .7, .1, 'sand', 9)
@on('oasis', 110, 130, 45, 24)
def p_oasis_reeds(): pile(.9, .7, .1, 'sand', 11); [tuft(x, z, n, h, m, .17, .04) for x, z, n, h, m in ((-.2, 0, 34, 2.3, 'jungle2'), (.35, .2, 24, 1.8, 'agave'), (-.5, .35, 16, 1.2, 'jungle2'))]; [(rod((x, 0, z), (x + l, h, z), .025, 'jungle2'), leaves((x + l, h + .15, z), .16, 40, .1, 'straw', (.7, 1.5, .7))) for x, z, h, l in ((-.3, .1, 2.8, -.2), (.1, -.1, 3.1, .05), (.4, .2, 2.5, .22))]
@on('oasis', 140, 110)
def p_oasis_rocks(): rock(-.35, -.25, .95, 1.0, 'sandstone+moss'); rock(.8, .1, .6, .85, 'sandstone+moss'); rock(-.9, .75, .3, .8, 'sandstone'); fern(.2, .85, 7, .6, 'agave'); tuft(-.3, .7, 18, .5, 'jungle2', .4, .035)
@on('oasis', 110, 66)
def p_oasis_flowers():
    [tuft(x, z, 12, .5, 'jungle2', .4, .035) for x, z in ((-.5, 0), (.1, .3), (.5, -.2))]
    for i in range(11): x, z, h = U_(-.85, .85), U_(-.5, .6), U_(.35, .7); rod((x, 0, z), (x, h, z), .02, 'jungle'); [blade(x, h, z, 72 * k, .17, .07, 'blossom' if i % 3 else 'canvas', .5, .4, 5) for k in range(5)]; ball(x, h + .03, .05, 'lamp' if i % 3 else 'pot', z)
@on('oasis', 100, 60)
def p_oasis_grass(): tuft(0, 0, 40, .75, 'jungle2', .45, .035); tuft(.45, .2, 22, .5, 'agave', .5, .035); tuft(-.45, .25, 20, .5, 'jungle', .5, .035)
@on('oasis', 110, 60, 30)
def p_oasis_melons(): [ball(x, r * .85, r, 'jungle2', z, (1.15, .92, 1)) or [path([(x + r * 1.17 * math.cos(b), r * .85 + r * .94 * math.sin(b) * math.sin(a), z + r * 1.02 * math.sin(b) * math.cos(a)) for b in np.linspace(.2, 2.94, 9)], r * .09, 'pine') for a in np.linspace(-.3, 3.4, 6)] for x, z, r in ((-.45, 0, .34), (.35, .2, .3))]; path([(-.9, .05, .5), (-.2, .06, .65), (.4, .05, .7), (1.0, .05, .3)], .03, 'jungle'); [blade(x, .04, z, a, .4, .17, 'jungle', .5, .5, 7) for x, z, a in ((-.8, .5, 200), (-.2, .6, 80), (.4, .7, 60), (.9, .4, -10), (0, -.4, 250))]

# ------------------------------------------------------------------ misty graveyard
@on('mist', 250, 210, 10, 28)
def p_mist_tree():                             # bent over by a hundred years of wind
    roots(7, .45, 1.1, 'gloom+moss', .55); path([(0, -.1, 0), (-.28, .8, 0), (-.1, 1.6, 0), (.35, 2.3, 0), (.95, 2.75, 0)], .42, 'gloom+moss', .2); e = []; [limb(p, d, L, r, 'gloom', 2, .34, 2, .02, e) for p, d, L, r in (((.95, 2.75, 0), (1, .35, .1), 1.05, .17), ((.35, 2.3, 0), (.1, 1, -.2), 1.1, .16), ((-.1, 1.6, 0), (-1, .7, .2), .95, .13))]; [drape(p, .8, 3, .12) for p in e[::2]]; ball(-.16, 1.15, .17, 'black', .33, (.8, 1.4, .5))
@on('mist', 140, 100, 25)
def p_mist_graves(): pile(1.7, .9, .12, 'dirt', 3); [sub(At(x, 0, z) @ Rot(l, 'Z') @ Rot(-6, 'X'), lambda: (headstone(w, h, 'grave+moss'), box(0, h * .62, w * .9, .05, 'char', .02, .16, 0), box(0, h * .48, w * 1.1, .05, 'char', .02, .16, 0), box(0, h * .34, w * .7, .05, 'char', .02, .16, 0))) for x, z, l, w, h in ((-1.1, -.1, 7, .42, 1.3), (.05, -.3, -4, .48, 1.6), (1.15, .1, -12, .4, 1.1))]
@on('mist', 100, 160, 20)
def p_mist_cross():
    m = 'grave+moss'; block(0, 0, 0, 1.3, .3, .9, m); block(0, .3, 0, .9, .25, .65, m); slab([(-.2, .5), (-.16, 3.3), (.16, 3.3), (.2, .5)], m, .26, 0, .04); box(0, 2.6, 1.5, .3, m, .26, 0, .04); ring(0, 2.6, .52, .085, m); sub(At(0, 2.6, .16), lambda: (ring(0, 0, .13, .035, m), [ring(s * .45, 0, .07, .025, m) for s in (-1, 1)])); path([(-.35, .6, .3), (.1, 1.1, .22), (-.18, 1.7, .2), (.12, 2.2, .2)], .04, 'jungle', .02); [blade(x, y, .24, a, .24, .1, 'leafg', .3, .7, 5) for x, y, a in ((-.2, .8, 120), (.1, 1.1, 40), (0, 1.4, 90), (-.18, 1.7, 150), (.05, 2.0, 60), (-.3, .6, 180))]
@on('mist', 140, 180, 12)
def p_mist_angel():                            # her face has worn off
    m = 'grave+moss'; block(0, 0, 0, 1.6, .7, 1.4, m); block(0, .7, 0, 1.2, .15, 1.0, m)
    def f():
        ob = lathe([(.55, 0), (.46, .5), (.3, 1.2), (.33, 1.5), (.28, 1.75), (.11, 1.88), (.1, 1.98)], 'grave', 48)
        for p in ob.data.vertices: a = math.atan2(p.co.z, p.co.x); k = 1 + .1 * math.sin(a * 8 + p.co.y * .9) * max(0, 1 - p.co.y / 1.5); p.co.x *= k; p.co.z *= k * .85
        ball(0, 2.14, .2, 'grave', .05, (.88, 1.12, .95)); ball(0, 2.2, .235, 'grave', -.05, (1, 1, .95), .15); [path([(s * .27, 1.62, 0), (s * .36, 1.3, .16), (s * .08, 1.42, .36), (0, 1.62, .36)], .085, 'grave', .06) for s in (-1, 1)]
        for s in (-1, 1):                      # feathers hang from the arm of each wing, long ones at the tip
            q = 1 if s < 0 else .8; path([(s * .1, 1.65, -.2), (s * .55, 2.1 * q + .1, -.3), (s * .95, 2.45 * q + .1, -.3)], .11, 'grave', .06)
            for i in range(9): t = i / 8; x, y = s * (.16 + .82 * t), 1.68 + (.88 * q - .08) * t; L = .7 + .85 * t; sub(At(x, y, -.28 - .012 * i) @ Rot(s * (6 + 16 * t), 'Z'), lambda: slab([(-.075, 0), (.075, 0), (.085, -L * .75), (0, -L), (-.085, -L * .75)], 'grave', .05, 0, .015))
    sub(At(0, .85, 0) @ Rot(-8, 'X'), f)
@on('mist', 180, 170, 30, 40)
def p_mist_crypt():
    m = 'grave+moss'; block(0, 0, 0, 2.9, .25, 2.5, m); block(0, .25, -.1, 2.4, 1.8, 2.0, m); block(0, 2.05, -.1, 2.7, .16, 2.3, m); slab([(-1.35, 2.2), (1.35, 2.2), (0, 3.15)], m, 2.2, -.1, .05); slab([(-.9, 2.3), (.9, 2.3), (0, 2.92)], 'char', .04, 1.01, .01); sub(At(0, 2.5, 1.06), lambda: skull('oldbone', 0, 0, .25))
    box(0, 1.05, .9, 1.6, 'black', .1, .9, 0); [rod((x, .27, .97), (x, 1.85, .97), .03, 'rust') for x in (-.3, -.1, .1, .3)]; box(0, 1.1, .85, .07, 'rust', .06, .97); [column(s * .75, 1.05, .17, 1.65, 'grave', False, .25, 14) for s in (-1, 1)]; [column(s * 1.15, 1.05, .15, 1.65, 'grave', False, .25, 14) for s in (-1, 1)]; block(0, 1.88, 1.03, 2.7, .18, .5, m); box(0, 3.45, .1, .55, 'grave', .1, .9); box(0, 3.52, .36, .1, 'grave', .1, .9)
@on('mist', 170, 110, 35, 30)
def p_mist_fence():
    for x, h in ((-1.75, 1.7), (1.7, 1.5)): block(x, 0, 0, .45, h, .45, 'grave+moss'); block(x, h, 0, .56, .12, .56, 'grave')
    for i in range(10):
        if i != 6: x = -1.4 + .31 * i; l = (0, 0, 2, 0, -3, 5, 0, -14, 4, 0)[i]; sub(At(x, 0, 0) @ Rot(l, 'Z'), lambda: (rod((0, 0, 0), (0, 1.55, 0), .035, 'iron', None, 8), lathe([(.07, 1.53), (.075, 1.6), (.005, 1.85)], 'iron', 8)))
    [box(0, y, 3.1, .07, 'iron', .07) for y in (.35, 1.3)]; tuft(-1.1, .3, 20, .5, 'reed'); tuft(1.2, .3, 16, .45, 'reed')
@on('mist', 80, 170, 20, 20)
def p_mist_lamp():                             # still lit, nobody knows by whom
    lathe([(.36, 0), (.34, .15), (.16, .28), (.1, .45), (.07, .6), (.065, 2.9), (.12, 3.0)], 'iron', 14); path([(0, 2.85, 0), (.25, 2.75, 0), (.3, 2.95, 0)], .03, 'iron'); lathe([(.16, 3.0), (.27, 3.5), (.32, 3.52), (.18, 3.75), (.05, 3.82), (.03, 3.98)], 'iron', 6, smooth=False); lathe([(.17, 3.06), (.255, 3.44)], 'lamp', 6, smooth=False).scale = (1.06, 1, 1.06); [rod((.19 * math.cos(a), 3.02, .19 * math.sin(a)), (.3 * math.cos(a), 3.5, .3 * math.sin(a)), .022, 'iron') for a in np.linspace(math.pi / 6, 6.8, 7)[:-1]]; tuft(.25, .25, 16, .45, 'reed')
@on('mist', 150, 100, 35)
def p_mist_coffin():                           # dug up, or climbed out
    s = [(-1.3, -.28), (-.55 + .9, -.28 - .0), (1.3, -.3), (1.3, .3), (.5, .5), (-1.3, .3)]; P = [(-1.35, -.27), (.55, -.5), (1.3, -.3), (1.3, .3), (.55, .5), (-1.35, .27)]
    def f(): slab(P, 'darkwood', .5, .25, .03); slab([(x * .9, y * .84) for x, y in P], 'black', .1, .47, 0)
    pile(1.7, 1.1, .3, 'dirt', 7, 'rock'); sub(At(0, .2, 0) @ Rot(-90, 'X'), f); sub(At(.3, .55, 1.0) @ Rot(8, 'Y') @ Rot(-58, 'X'), lambda: (slab(P, 'darkwood', .09, 0, .02), box(.35, 0, .08, .6, 'gilt', .05, .06), box(.4, 0, .9, .08, 'gilt', .05, .06)))
    sub(At(.85, .78, -.02) @ Rot(-35, 'Y') @ Rot(-40, 'X'), lambda: skull('oldbone', 0, 0, .26)); bonerod((-.6, .74, .05), (.2, .76, -.08), .045)
@on('mist', 90, 130, 10, 22)
def p_mist_raven():                            # sits on a leaning post and waits
    pile(.7, .5, .15, 'dirt', 9); sub(Rot(5, 'Z'), lambda: (rod((0, -.1, 0), (0, 2.1, 0), .14, 'gloom', .11, 9), box(.1, 1.6, 1.1, .15, 'gloom', .1, .12, .02, -9))); m = 'raven'
    def f():
        sub(Rot(28, 'X'), lambda: (ball(0, .32, .27, m, 0, (.85, 1.15, .85)), ball(0, .32, .25, m, -.12, (1.1, 1.25, .7)), slab([(-.13, .1), (.13, .1), (.17, -.55), (-.17, -.55)], m, .07, -.2, .02))); ball(.03, .74, .17, m, .2, (.95, .95, 1.05)); rod((.04, .74, .33), (.09, .68, .66), .07, 'char', .01); [ball(.03 + s * .13, .79, .035, 'lamp', .29) for s in (-1, 1)]; [rod((s * .09, .12, .05), (s * .1, -.08, .08), .028, 'char') for s in (-1, 1)]
    sub(At(-.18, 2.15, 0) @ Rot(24, 'Y') @ scale(1.15), f)
@on('mist', 120, 66, 30)
def p_mist_mound(): pile(1.3, .7, .38, 'dirt', 13, 'rock'); sub(At(-.95, .1, .1) @ Rot(12, 'Z'), lambda: (rod((0, 0, 0), (0, .95, 0), .05, 'ashwood', None, 8), rod((-.3, .65, 0), (.3, .7, 0), .045, 'ashwood', None, 8)))
@on('mist', 100, 60)
def p_mist_grass(): tuft(0, 0, 40, .85, 'reed', .4, .032); tuft(.45, .2, 24, .6, 'moss', .5, .035); tuft(-.45, .25, 20, .55, 'reed', .5, .032)

for _k, _all2 in SCENERY.items():
    _t = _all2 if 'scenery' in WANT or 'map_' + _k in WANT else {k: v for k, v in _all2.items() if k in WANT}
    if _t: keep_old(_t); sheet(_t, 'map_' + _k, .055, lambda k: 1, 900)
