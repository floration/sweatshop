# More small shields, leather and metal. Run by render.py last ("-- wear_smallshield"). Helpers start with sh_: every tools/*.py shares one set of names.
# Kneading swallows whatever lies lower than about .06 on the face, so everything here sits on sh_h(radius) plus a lift.
def sh_h(r): return .36 - .2 * r * r
def sh_face(R=lambda a: .86 + 0 * a, bump=None):                          # a domed face with any outline: R(angle) is how far out it goes
    def z(X, Y):
        r, a = np.hypot(X, Y), np.arctan2(Y, X); h = sh_h(r) - 12 * np.maximum(r - R(a), 0)
        return h + (bump(X, Y, r, a) * (r < R(a) - .06) if bump else 0)
    return z
def sh_rim(mat, r=.07, R=lambda a: .86 + 0 * a, z=.02, n=72): path([(R(a) * math.cos(a), R(a) * math.sin(a), sh_h(R(a)) - .13 + z + r) for a in np.linspace(-math.pi, math.pi, n + 1)], r, mat)
def shieldy(name, face, rim=None, r=.07, R=lambda a: .86 + 0 * a, bump=None, rough=.03, n=72):
    def deco(f):
        @wear('smallshield', name)
        def _(): z = sh_face(R, bump); skin(z, face, b=SQ, res=100, rough=rough); rim and sh_rim(rim, r, R, n=n); f(z)
        return f
    return deco
def sh_on(z, mat, mask, lift=.05): skin(z, mat, mask, lift, .02, b=SQ, res=100)
def sh_studs(n, R, r, mat, a0=0, lift=.07): [ball(R * math.cos(a), R * math.sin(a), r, mat, sh_h(R) + lift) for a in a0 + np.linspace(0, 2 * math.pi, n + 1)[:-1]]
def sh_ring(R, r, mat, lift=.05): ring(0, 0, R, r, mat, sh_h(R) + lift)
def sh_boss(mat, r=.22, rim=None, lift=0): ball(0, 0, r, mat, .36 + lift, (1, 1, .75)); rim and ring(0, 0, r * 1.12, r * .22, rim, .41 + lift)
def sh_spikes(n, R0, R1, r, mat, a0=0, lift=.05): [rod((R0 * math.cos(a), R0 * math.sin(a), sh_h(R0) + lift), (R1 * math.cos(a), R1 * math.sin(a), sh_h(min(R1, .9)) + lift), r, mat, .008) for a in a0 + np.linspace(0, 2 * math.pi, n + 1)[:-1]]
def sh_band(z, x0, y0, x1, y1, w, mat, lift=.08):                         # a strap from edge to edge
    d = math.hypot(x1 - x0, y1 - y0); sh_on(z, mat, lambda X, Y: (np.abs((X - x0) * (y1 - y0) - (Y - y0) * (x1 - x0)) / d < w) & (z(X, Y) > .1), lift)
def sh_buckle(x, y, s, a, mat): sub(At(x, y, sh_h(math.hypot(x, y)) + .14) @ Rot(a, 'Z'), lambda: ([box(e * s, 0, s * .34, s * 1.9, mat, .1) for e in (-1, 1)], [box(0, e * s * .8, s * 2.2, s * .34, mat, .1) for e in (-1, 1)], rod((-s, 0, .06), (s, 0, .08), s * .13, mat)))
def sh_stitch(p, q, n, mat='straw', w=.07, lift=.1):                      # a row of short threads across a seam
    p, q = np.array(p, float), np.array(q, float); d = (q - p) / math.hypot(*(q - p)); o = np.array((-d[1], d[0])) * w
    for t in np.linspace(.08, .92, n): c = p + (q - p) * t; path([(*(c - o), sh_h(math.hypot(*(c - o))) + lift), (*(c + o + d * .03), sh_h(math.hypot(*(c + o))) + lift)], .024, mat)
def sh_emboss(motif, mat, s=.5, y=0, lift=.1): Lmotif(motif, mat, 0, y, s, 0, .3 + lift)
def sh_poly(n, k=.88, off=0): return lambda a: k * math.cos(math.pi / n) / np.cos((a + off) % (2 * math.pi / n) - math.pi / n)

# ------------------------------------------------------------------ leather
@shieldy('riveted_leather', 'leather', 'darkleather', .08)
def _(z): sh_on(z, 'darkleather', lambda X, Y: np.abs(np.hypot(X, Y) - .48) < .07); sh_studs(16, .86, .042, 'bronze', lift=.05); sh_studs(10, .48, .045, 'bronze', lift=.1); sh_boss('bronze', .2, 'darkleather')
@shieldy('layered_leather', 'redleather', 'darkleather', .06, bump=lambda X, Y, r, a: .12 * ((a * 8 / (2 * math.pi) + r * .8) % 1) * np.clip(r * 2.5 - .3, 0, 1))
def _(z): sh_studs(8, .7, .045, 'iron', .25, .12); sh_boss('iron', .24, 'blackiron')
@shieldy('crossed_straps', 'tan', 'darkleather', .06)
def _(z): sh_band(z, -.6, -.6, .6, .6, .1, 'darkleather'); sh_band(z, -.6, .6, .6, -.6, .1, 'darkleather', .13); sh_buckle(0, 0, .17, 45, 'steel'); [ball(s * k, e * k, .035, 'steel', sh_h(k * 1.4) + .15) for k in (.34, .48) for s in (-1, 1) for e in (-1, 1)]
@shieldy('laced_rim', 'hide brown', 'tan', .09)
def _(z): sh_ring(.6, .03, 'darkleather', .06); [path([(.7 * math.cos(a), .7 * math.sin(a), .32), (.87 * math.cos(a + .06), .87 * math.sin(a + .06), .33), (.95 * math.cos(a + .1), .95 * math.sin(a + .1), .16)], .03, 'straw') for a in np.linspace(0, 6.283, 23)[:-1]]; sh_emboss('paw', 'darkleather', .4)
sh_heart = lambda a: .9 - .26 * np.exp(-((np.abs(a - math.pi / 2)) / .34) ** 2) - .2 * np.exp(-((np.abs(a + math.pi / 2)) / .34) ** 2)
@shieldy('moorish_leather', 'hide red', 'gold', .045, sh_heart)
def _(z): around(8, lambda: (path(bend([(0, .26, .42), (.05, .38, .41), (0, .5, .38)]), .03, 'gold'), ball(0, .54, .05, 'gold', .37)), math.pi / 8); sh_boss('gold', .16, 'bronze', .04); [ball(s * x, y, .045, 'gold', sh_h(math.hypot(x, y)) + .08) for s in (-1, 1) for x, y in ((.66, .3), (.74, .0), (.66, -.3))]
@shieldy('quilted_leather', 'tan', 'leather', .08, bump=lambda X, Y, r, a: .09 * np.sqrt(np.abs(np.sin((X + Y) * 7.4) * np.sin((X - Y) * 7.4))))
def _(z): [ball(x, y, .036, 'bronze', sh_h(math.hypot(x, y)) + .09) for i in range(-4, 5) for j in range(-4, 5) for x, y in (((i + j) * .2123, (i - j) * .2123),) if math.hypot(x, y) < .74]
@shieldy('patched_leather', 'leather', 'darkleather', .06)
def _(z):
    sh_on(z, 'tan', lambda X, Y: (Y > .06 + .35 * X) & (X < .06 - .2 * Y), .05); sh_on(z, 'redleather', lambda X, Y: (Y < -.02 + .35 * X) & (X > -.08 + .3 * Y), .06); sh_on(z, 'greenleather', lambda X, Y: (np.abs(X - .4) + np.abs(Y - .42) * .9 < .27), .07)
    sh_stitch((-.72, -.2), (.0, .06), 6); sh_stitch((.02, .06), (-.08, .72), 5); sh_stitch((.02, .0), (.76, .26), 6); sh_stitch((-.03, -.04), (-.25, -.72), 5)
@shieldy('lizard_hide', 'greenleather', 'bronze', .06, bump=lambda X, Y, r, a: scales(None, X, Y, .19, .16, .11))
def _(z): [rod((0, y, sh_h(abs(y)) + .06), (0, y - .1, sh_h(abs(y)) + .34), .07, 'bone', .008) for y in (.62, .4, .18, -.04, -.26, -.48)]
@shieldy('fur_trimmed', 'darkleather', 'darkleather', .06)
def _(z):
    q = random.Random(4)
    for i in range(110): a = i * 2.399; R = q.uniform(.7, .86); d = q.uniform(-.16, .16); rod((R * math.cos(a), R * math.sin(a), sh_h(R) + .06), ((R + .15) * math.cos(a + d), (R + .15) * math.sin(a + d), .12 + q.uniform(0, .08)), .06, 'fur' if i % 4 else 'gray fur', .008, 7)
    sh_band(z, -.6, .3, .6, -.3, .055, 'tan'); sh_band(z, -.6, -.3, .6, .3, .055, 'tan', .11); sh_boss('bone', .2, 'leather', .06)
@shieldy('clawed_leather', 'hide brown', 'darkleather', .07)
def _(z): [sh_on(z, 'black', lambda X, Y, c=c: np.abs(X - c - .25 * Y + .05 * np.sin(Y * 5)) < .055 * np.sqrt(np.clip(1 - (Y / l) ** 2, 0, 1)), .055) for c, l in ((-.3, .5), (-.02, .62), (.26, .52))]; sh_studs(12, .86, .045, 'iron', lift=.05)
@shieldy('tooled_leather', 'leather', 'bronze', .06)
def _(z): around(6, lambda: (do(lambda: swirl(.17, 1.3, -1.2, 0, .035, 'tan', .02), .0, .54, 1, 0, .32), leaf(-.18, .34, .06, .3, 28, 'tan', .36))); sh_ring(.28, .035, 'bronze', .06); do(lambda: cut(ngon(8, .9), 'garnet'), 0, 0, .2, 0, .38)
@shieldy('snake_leather', 'hide green', 'darkleather', .07)
def _(z): path([((.13 + .034 * t) * math.cos(t), (.13 + .034 * t) * math.sin(t), sh_h(.13 + .034 * t) + .1) for t in np.linspace(0, 14.6, 70)], .085, 'snake', .085); sub(At(-.28, .56, .38) @ Rot(65, 'Z'), lambda: (ball(0, .06, .13, 'snake', .02, (1, 1.4, .8)), both(lambda s: ball(s * .07, .1, .028, 'black', .12)), rod((0, .2, .02), (0, .33, .02), .018, 'red')))
@shieldy('woven_leather', 'tan', 'darkleather', .08, bump=lambda X, Y, r, a: .1 * np.where((np.floor(X * 4.6) + np.floor(Y * 4.6)) % 2 == 0, np.abs(np.sin(Y * 4.6 * math.pi)), np.abs(np.sin(X * 4.6 * math.pi))) ** .5)
def _(z): sh_on(z, 'leather', lambda X, Y: ((np.floor(X * 4.6) + np.floor(Y * 4.6)) % 2 == 0) & (np.hypot(X, Y) < .78), .015); sh_studs(8, .86, .05, 'iron', lift=.05)
@shieldy('rawhide_drum', 'hide white', 'wood', .075)
def _(z): sh_ring(.5, .035, 'darkleather', .08); [rod((.5 * math.cos(a), .5 * math.sin(a), .4), (.84 * math.cos(b), .84 * math.sin(b), .3), .022, 'darkleather') for i in range(12) for a in (i * math.pi / 6,) for b in (a - .16, a + .16)]; [do(lambda: leaf(0, 0, .055, .42, 0, 'black', .02), x, -.84, 1, a, .16) for x, a in ((-.2, 172), (0, 180), (.2, 188))]; sh_emboss('sun', 'hide red', .27, 0, .06)
@shieldy('studded_black', 'hide black', 'blackiron', .065)
def _(z): [sh_studs(n, R, .042, 'steel', a, .08) for n, R, a in ((22, .72, 0), (16, .54, .1), (10, .36, 0))]; sh_boss('blackiron', .17); rod((0, 0, .45), (.03, .08, .85), .1, 'steel', .008)
@shieldy('thorned_leather', 'redleather', 'darkleather', .08)
def _(z): sh_spikes(14, .84, 1.0, .06, 'bone', 0, .04); [rod((R * math.cos(a), R * math.sin(a), sh_h(R)), (R * 1.22 * math.cos(a), R * 1.22 * math.sin(a), .62), .075, 'bone', .008) for n, R, o in ((7, .56, 0), (4, .24, .4)) for a in o + np.linspace(0, 6.283, n + 1)[:-1]]
@shieldy('belted_leather', 'hide brown', 'leather', .07)
def _(z): sh_band(z, -.9, .3, .9, .3, .105, 'darkleather'); sh_band(z, -.9, -.3, .9, -.3, .105, 'darkleather'); sh_buckle(.22, .3, .13, 0, 'bronze'); sh_buckle(-.24, -.3, .13, 0, 'bronze'); [ball(x, y, .028, 'bronze', sh_h(math.hypot(x, y)) + .13) for y in (.3, -.3) for x in (-.55, -.02, .55)]; sh_studs(14, .86, .036, 'bronze', lift=.05)
@shieldy('scalloped_leather', 'leather', 'bronze', .05, lambda a: .8 + .11 * np.abs(np.cos(a * 4)), n=120)
def _(z): around(8, lambda: (path([(0, .22, .4), (0, .66, .33)], .03, 'darkleather'), ball(0, .74, .05, 'bronze', .3)), math.pi / 8); sh_boss('darkleather', .22, 'bronze', .04); ball(0, 0, .1, 'bronze', .55)
@shieldy('winged_leather', 'darkleather', 'leather', .07)
def _(z): sh_emboss('bat', 'redleather', .72, .02); sh_studs(20, .86, .036, 'steel', lift=.05)
@shieldy('horned_leather', 'tan', 'iron', .06)
def _(z): sh_band(z, 0, -.9, 0, .9, .12, 'leather'); both(lambda s: path(bend([(s * .16, .08, .42), (s * .5, .08, .5), (s * .68, .36, .46), (s * .56, .66, .42)]), .13, 'oldbone', .012)); sh_boss('iron', .22, 'blackiron', .05); [ball(0, y, .045, 'iron', sh_h(abs(y)) + .13) for y in (-.7, -.52, -.36, .4, .56, .72)]

# ------------------------------------------------------------------ metal
@shieldy('fluted_steel', 'plate', 'steel', .055, bump=lambda X, Y, r, a: .11 * np.abs(np.cos(a * 8)) ** .7 * np.clip(r * 3 - .7, 0, 1))
def _(z): sh_boss('plate', .2, 'gold'); sh_studs(16, .86, .032, 'gold', math.pi / 16, .05)
@shieldy('hammered_bronze', 'bronze plate', 'bronze', .06, bump=lambda X, Y, r, a: -.07 * np.clip(np.sin(X * 15 + 2 * np.sin(Y * 4)) * np.sin(Y * 14 + 2 * np.sin(X * 5)), 0, 1) ** .6)
def _(z): sh_ring(.5, .04, 'bronze', .06); sh_boss('bronze', .24, 'gold')
@shieldy('iron_cross', 'dark plate', 'iron', .07)
def _(z): sh_on(z, 'plate', lambda X, Y: (np.minimum(np.abs(X), np.abs(Y)) < .07 + .1 * np.maximum(np.abs(X), np.abs(Y))) & (np.hypot(X, Y) < .8), .08); [ball(x * k, y * k, .045, 'blackiron', sh_h(k) + .13) for x, y in ((1, 0), (-1, 0), (0, 1), (0, -1)) for k in (.44, .68)]; sh_boss('iron', .2, 'steel', .05)
@shieldy('saw_blade', 'plate', None, 0, lambda a: .8 + .17 * ((a * 14 / (2 * math.pi)) % 1), rough=.02)
def _(z): sh_ring(.66, .035, 'iron', .05); sh_studs(7, .48, .055, 'blackiron', lift=.07); disc(.3, 'blackiron', .16, 0, 0, .4); disc(.13, 'black', .1, 0, 0, .5); ring(0, 0, .15, .03, 'steel', .53)
@shieldy('whirl_steel', 'plate', 'blackiron', .06, bump=lambda X, Y, r, a: .13 * ((a * 7 / (2 * math.pi) + r * 1.3) % 1) * np.clip(r * 3 - .5, 0, 1))
def _(z): sh_boss('blackiron', .18, 'steel'); rod((0, 0, .4), (.02, .06, .8), .08, 'steel', .008)
@shieldy('iron_octagon', 'old plate', 'iron', .06, sh_poly(8, .93, math.pi / 8), n=64)
def _(z): sh_ring(.52, .04, 'iron', .06); [rod((.52 * math.cos(a), .52 * math.sin(a), .34), (.84 * math.cos(a), .84 * math.sin(a), .27), .04, 'iron') for a in np.linspace(0, 6.283, 9)[:-1] + math.pi / 8]; sh_studs(8, .7, .055, 'steel', 0); sh_boss('iron', .24, 'blackiron')
@shieldy('bolted_plates', 'black', 'blackiron', .065)
def _(z):
    for s, e, m in ((1, 1, 'plate'), (-1, 1, 'dark plate'), (-1, -1, 'plate'), (1, -1, 'dark plate')): sh_on(z, m, lambda X, Y: (X * s > .035) & (Y * e > .035) & (np.hypot(X, Y) < .83), .08); [ball(s * x, e * y, .042, 'steel' if 'dark' in m else 'blackiron', sh_h(math.hypot(x, y)) + .13) for x, y in ((.14, .66), (.66, .14), (.5, .5), (.3, .3))]
    sh_boss('iron', .2, 'blackiron', .06)
@shieldy('rusted_through', 'bad rust', 'rust', .06, bump=lambda X, Y, r, a: .25 * noise(X, Y, 1.1, 2), rough=.07)
def _(z): sh_on(z, 'old plate', lambda X, Y: noise(X, Y, .8, 1) > .1, .02); sh_on(z, 'black', lambda X, Y: (np.hypot(X - .36, Y + .34) + .5 * noise(X, Y, 2, 1) < .17) | (np.hypot(X + .42, Y - .4) + .5 * noise(X, Y, 2, 2) < .08), .06); sh_boss('rust', .22, 'bad rust'); sh_studs(9, .86, .045, 'rust', lift=.05)
@shieldy('iron_maw', 'dark plate', 'blackiron', .07)
def _(z):
    sh_on(z, 'black', lambda X, Y: np.hypot(X, Y) < .56, .06); sh_ring(.6, .06, 'iron', .06)                         # a round throat, teeth all the way around
    [rod((.6 * math.cos(a), .6 * math.sin(a), .4), (r * math.cos(a + .12), r * math.sin(a + .12), .5), .085, 'steel', .008) for i, a in enumerate(np.linspace(0, 6.283, 15)[:-1]) for r in (.2 if i % 2 else .34,)]
    sh_studs(16, .86, .04, 'steel', lift=.05)
@shieldy('gold_laurel', 'gold plate', 'gold', .065)
def _(z): both(lambda s: [leaf(s * .56 * math.sin(t), -.56 * math.cos(t), .075, .27, math.degrees(-s * (math.pi - t)) + s * 180 + d * s, 'greenleather' if d > 0 else 'bronze', sh_h(.56) + .09) for t in np.linspace(.25, 2.7, 9) for d in (62, 118)]); sh_emboss('star', 'bronze', .3, 0, .1)
sh_heater = lambda a: np.minimum(np.minimum(.8 / np.maximum(np.abs(np.cos(a)), 1e-3), .84 / np.maximum(np.sin(a), 1e-3)), np.where(np.sin(a) < 0, .95 - .13 * np.abs(np.sin(2 * a)), 9))
@shieldy('steel_heater', 'plate', 'gold', .05, sh_heater, n=160)
def _(z): [sh_on(z, 'blue plate', lambda X, Y, y=y: (np.abs(Y - y + .7 * np.abs(X)) < .1) & (z(X, Y) > .12), .08) for y in (.5, .1)]; sh_studs(1, 0, .1, 'gold', lift=.14); [ball(x, .72, .04, 'gold', .32) for x in (-.6, -.3, 0, .3, .6)]
@shieldy('five_blades', 'dark plate', 'steel', .06, lambda a: .64 + 0 * a)
def _(z): [sub(Rot(k, 'Z'), lambda: slab([(r * math.cos(t), r * math.sin(t)) for t, r in [(2.2 - 1.25 * i / 9, .66 + .36 * (i / 9) ** .8) for i in range(10)] + [(1.02 + 1.1 * i / 8, .86 - .24 * (i / 8) ** .6) for i in range(9)]], 'steel', .14, .2, .03)) for k in range(0, 360, 72)]; sh_ring(.42, .035, 'steel', .06); sh_boss('blackiron', .2, 'steel'); do(lambda: cut(ngon(8, .9), 'ruby'), 0, 0, .17, 0, .54)
@shieldy('chained_iron', 'old plate', 'blackiron', .07)
def _(z): [sub(Rot(k, 'Z'), lambda: [ring(x, 0, .085, .03, 'steel', sh_h(abs(x)) + l + .02 * (i % 2), 40 * (i % 2)) for i, x in enumerate(np.linspace(-.76, .76, 12))]) for k, l in ((40, .11), (-40, .15))]; box(0, -.02, .32, .3, 'bronze', .2, .5, .05); path(arc(0, .12, .11, 0, 180, z=.5), .04, 'steel'); ball(0, .0, .05, 'black', .61); box(0, -.07, .035, .12, 'black', .04, .6, .0)
@shieldy('stepped_steel', 'dark plate', 'steel', .055, bump=lambda X, Y, r, a: .2 * (np.floor((.86 - r) * 5.2) / 4))
def _(z): [ring(0, 0, R, .028, 'gold', sh_h(R) + .2 * (math.floor((.85 - R) * 5.2) / 4) + .07) for R in (.66, .47, .28)]; do(lambda: cut(ngon(8, .9), 'sapphire'), 0, 0, .19, 0, .62)
@shieldy('verdigris_shell', 'green plate', 'bronze', .05, lambda a: .84 + .07 * np.abs(np.cos((a - math.pi / 2) * 6)) - .22 * np.exp(-((np.abs(a + math.pi / 2)) / .5) ** 2), n=140, bump=lambda X, Y, r, a: .14 * np.abs(np.cos(np.arctan2(X, Y + .78) * 9)) ** .6)
def _(z): ball(0, -.6, .17, 'bronze', .26, (1.4, .9, .7)); sh_on(z, 'verdigris', lambda X, Y: noise(X, Y, .9, 3) > .12, .015); ball(0, -.42, .11, 'pearl', .42)
@shieldy('iron_grate', 'black', 'iron', .085)
def _(z): [(rod((x, -h, .34), (x, h, .34), .045, 'iron'), rod((-h, x, .4), (h, x, .4), .045, 'blackiron')) for x in (-.5, -.25, 0, .25, .5) for h in (math.sqrt(.7 - x * x),)]; [ball(x, y, .042, 'steel', .46) for x in (-.5, -.25, 0, .25, .5) for y in (-.5, -.25, 0, .25, .5) if math.hypot(x, y) < .72]
@shieldy('blood_star', 'red plate', 'blackiron', .07)
def _(z): [sub(Rot(k, 'Z'), lambda k=k: ridge([(.1, .17, .06), (.78 if k % 90 == 0 else .56, .008, .01)], 'blackiron', .42)) for k in range(0, 360, 45)]; sh_boss('blackiron', .2, 'steel', .08); do(lambda: cut(ngon(8, .9), 'ruby'), 0, 0, .17, 0, .62); sh_spikes(8, .86, 1.0, .06, 'steel', math.pi / 8)
@shieldy('serpent_ring', 'plate', None, 0, lambda a: .78 + 0 * a)
def _(z): path([(.82 * math.cos(a), .82 * math.sin(a), .2) for a in np.linspace(1.9, 8.0, 60)], .035, 'gold', .12); sub(At(-.05, .83, .28) @ Rot(98, 'Z'), lambda: (ball(0, 0, .17, 'gold', 0, (.95, 1.35, .7)), both(lambda s: ball(s * .09, .02, .035, 'black', .1)))); sh_ring(.5, .03, 'gold', .06); sh_emboss('eye', 'gold', .32, 0, .12)
@shieldy('bolted_square', 'dark plate', 'steel', .05, lambda a: np.minimum(.8 / np.maximum(np.maximum(np.abs(np.cos(a)), np.abs(np.sin(a))), .1), 1.0), n=160)
def _(z): sh_on(z, 'bronze plate', lambda X, Y: (np.abs(np.abs(X) - np.abs(Y)) < .1), .07); [ball(s * k, e * k, .055, 'steel', sh_h(k * 1.4) + .12) for k in (.35, .6) for s in (-1, 1) for e in (-1, 1)]; sh_boss('steel', .22, 'bronze', .06)
@shieldy('horned_iron', 'black plate', 'iron', .07)
def _(z): both(lambda s: path(bend([(s * .2, .1, .44), (s * .56, .2, .54), (s * .82, .52, .4), (s * .7, .92, .3)]), .13, 'steel', .01)); sh_on(z, 'plate', lambda X, Y: (np.abs(X) < .09 + .1 * np.clip(-Y, 0, 1)) & (np.hypot(X, Y) < .8), .08); [ball(0, y, .045, 'blackiron', sh_h(abs(y)) + .13) for y in (-.7, -.5, .5, .7)]; sh_boss('iron', .24, 'steel', .06)
