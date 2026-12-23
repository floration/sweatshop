# Second tries. Things that were too dark to see, flat, goofy or didn't read at game size, built again. Run by render.py after
# all the other item files, so whatever is in here replaces the older recipe of the same name. "-- redo" draws all of them,
# "-- l_helmet_dragon" just one. What went wrong the first time, so it doesn't happen again:
#   black iron, obsidian and black cloth vanish on the inventory's dark stone: go two shades lighter and give them a light edge
#   one flat slab reads as a sticker: tilt it, bend it, give it a thickness and a second layer
#   colored stripes aren't runes, blood or fire: carve a sign, let it run and drip, let it glow in cracks
#   nothing floats: teeth sit in a jaw, straps go around something
_had = dict(LOOT), dict(WEAR)
SPEC.update({
    'hangman': ('#742428', '#260a0e', 0, .9, 4, .45, 0), 'ghost rune': ('#90f0d8', '#30b8a0', 0, .4, 1, 0, 1.3), 'spider hair': ('#8c6450', '#38221c', 0, .85, 8, .7, 0), 'fang': ('#8c3428', '#2c0c0c', 0, .16, 3, .15, .02), 'dark horn': ('#a08878', '#40302c', 0, .35, 5, .4, 0),
    'pale lead': ('#a4acb8', '#50545f', .45, .55, 4, .35, 0), 'bar iron': ('#b0aeb4', '#5a5458', .5, .42, 4, .4, 0), 'flint': ('#94909c', '#403c48', 0, .3, 3, .3, 0), 'dusk metal': ('#74689c', '#2c2444', .55, .35, 4, .3, 0), 'pale basalt': ('#76727e', '#34303a', 0, .8, 5, .6, 0), 'dark wool': ('#6c6070', '#2a222e', 0, 1, 8, .7, 0),
    'charred cloth': ('#3c3030', '#141010', 0, 1, 6, .6, 0), 'coal glow': ('#f07820', '#a02c10', 0, .6, 6, .3, 1.0), 'window': ('#88a8b4', '#48646c', 0, .1, 2, .05, .08), 'skull bone': ('#d4c49c', '#75603f', 0, .55, 4, .4, 0), 'horn dragon': ('#c4543c', '#5c1814', 0, .4, 7, .5, 0),
})

# ------------------------------------------------------------------ helmets
@wear('helmet', 'executioner_hood')
def _():      # sackcloth pulled over a head and tied with the rope
    z = lambda X, Y: smax(ell(X, Y, 0, .16, .54, .66, .6), cap(X, Y, .04, .6, .3, .86, .26, .07, .36), ell(X, Y, 0, -.72, .9, .3, .42), k=.09) - .05 * np.exp(-((Y + .43) / .07) ** 2) - .035 * np.abs(np.sin(X * 8 + 1.3 * np.sin(Y * 2.6))) ** 4 * np.clip(.1 - Y, 0, 1)
    shellof(z, 'hangman', rough=.05); eyes(z, .23, .17, .17, .085, .5)
    [lace(z, [(x - .035, -.1 + d, ), (x + .035, -.2 - d)], .02, 'straw', .05) for x, d in ((-.18, .02), (-.09, 0), (0, .02), (.09, -.01), (.18, .02))]; lace(z, [(-.23, -.15), (0, -.17), (.23, -.15)], .022, 'black', .03)
    twine([(x, -.44 - .1 * (1 - (x / .5) ** 2), .46 * math.sqrt(max(.02, 1 - (x / .56) ** 2)) + .14) for x in np.linspace(-.52, .52, 15)], .05); ball(.16, -.54, .1, 'straw', .62); twine([(.16, -.55, .66), (.24, -.72, .62), (.2, -.93, .56)], .045); twine([(.14, -.55, .66), (.05, -.7, .62), (.07, -.82, .58)], .04)
@wear('helmet', 'iron_mask')
def _():      # riveted shut, a prisoner's
    z = lambda X, Y: smax(ell(X, Y, 0, .02, .62, .88, .58), cap(X, Y, 0, .22, 0, -.14, .07, .13, .74), k=.04) + .07 * np.exp(-((Y - .3 - .22 * np.abs(X)) / .06) ** 2) * (np.abs(X) < .5) + .05 * np.exp(-((np.abs(X) - .34) / .15) ** 2 - ((Y + .1) / .1) ** 2)
    shellof(z, 'old plate', rough=.05); eyes(z, .25, .14, .15, .07, .35); hole(z, lambda X, Y: (np.abs(X) < .3 - .1 * np.abs(Y + .44)) & (np.abs(Y + .44) < .12)); [rod((x, -.58, .56), (x, -.3, .66), .035, 'iron') for x in (-.2, -.07, .07, .2)]
    shellof(z, 'bar iron', lambda X, Y: np.abs(X) < .075 * (Y > .4), .05); shellof(z, 'bar iron', lambda X, Y: np.abs(Y - .5) < .075, .06); [shellof(z, 'rust', lambda X, Y, s=s: np.abs(X - s * .27 - .02 * np.sin(Y * 15)) < .05 * np.clip((Y + .28) * 4, 0, 1) * (Y < .06), .012) for s in (-1, 1)]
    studs(z, [(x, .5) for x in (-.4, -.2, .2, .4)] + [(0, .7), (0, .5)] + [(s * x, y) for s in (-1, 1) for x, y in ((.5, .12), (.5, -.2), (.4, -.5), (.22, -.7))], .045, 'bronze', .08); both(lambda s: box(s * .6, .02, .14, .3, 'iron', .3, .06, .04))
@wear('helmet', 'stag_antlers')
def _():      # a deer's skull over a leather cap
    z = shell(.58, .74, -.24, .52); shellof(z, 'leather', rough=.05); hole(z, lambda X, Y: ((X / .36) ** 2 + ((Y + .56) / .34) ** 2 < 1)); f = lambda X, Y: smax(ell(X, Y, 0, .1, .44, .34, .72), cap(X, Y, 0, .05, 0, -.52, .3, .13, .86), k=.05)
    shellof(f, 'skull bone', rough=.04); eyes(f, .25, .03, .12, .1, .3); hole(f, lambda X, Y: (np.abs(np.abs(X) - .06) < .035) & (np.abs(Y + .5) < .08)); lace(f, [(0, .38), (.03, .2), (-.02, .05), (.01, -.1)], .014, 'black', .02)
    both(lambda s: (path(bend([(s * .2, .3, .4), (s * .42, .46, .4), (s * .78, .5, .3), (s * .86, .96, .2)]), .085, 'dark horn', .02), [path(bend([(s * x, y, .36), (s * (x + d), y + .22, .34), (s * (x + d * .6), y + h, .3)]), .06, 'dark horn', .012) for x, y, d, h in ((.4, .44, -.06, .42), (.62, .5, -.04, .44))], rod((s * .82, .66, .26), (s * .98, .8, .22), .05, 'dark horn', .01)))
    q = random.Random(4); [leaf(.52 * math.cos(a), -.3 + .6 * math.sin(a), .05, q.uniform(.12, .24), math.degrees(a) - 90 + q.uniform(-24, 24), ('gray fur', 'black fur')[i % 3 == 0], .3 + .02 * (i % 3)) for i, a in enumerate(np.linspace(math.pi * 1.02, math.pi * 1.98, 34))]
@wear('helmet', 'plague_doctor')
def _():      # turned to the side a little, or the beak looks like a carrot
    def f():
        relief(lambda X, Y: ell(X, Y, 0, -.02, .52, .72, .56), 'gray leather', rough=.04); ball(0, 0, .52, 'darkleather', 0, (1, 1.3, 1)); path(bend([(0, -.06, .42), (0, -.12, .8), (0, -.27, 1.12), (0, -.52, 1.4)]), .27, 'tan', .035)
        path(bend([(0, .22, .5), (0, .1, .85), (0, -.12, 1.14), (0, -.46, 1.4)]), .024, 'darkleather'); [ring(0, -.09 - .14 * i ** 1.5, .245 - .06 * i, .022, 'darkleather', .66 + .22 * i, 14 + 14 * i) for i in range(3)]
        both(lambda s: (sub(At(s * .3, .17, .47) @ Rot(s * 32, 'Y'), lambda: (ball(0, 0, .15, 'black', 0, (1, 1, .4)), ring(0, 0, .16, .05, 'bronze', .04), shine(-.05, .05, .07, .45))), ball(s * .13, -.17, .03, 'black', .94)))
        lathe([(.88, .44), (.9, .49)], 'darkleather', 36); lathe([(.5, .46), (.47, .92), (.42, .95)], 'gray leather', 30); lathe([(.515, .5), (.51, .62)], 'hangman', 30); box(0, .56, .16, .16, 'bronze', .06, .53, .02)
    sub(At(.12, 0, 0) @ Rot(10, 'X') @ Rot(-46, 'Y'), f)
@wear('helmet', 'dragon')
def _():      # you look out of its mouth
    z = lambda X, Y: smax(ell(X, Y, 0, .14, .62, .62, .56), ell(X, Y, 0, -.0, .3, .34, .9), cap(X, Y, .5, .05, .42, -.76, .2, .12, .4), cap(X, Y, -.5, .05, -.42, -.76, .2, .12, .4), k=.05) + scales(None, X, Y, .19, .16, .07) * (Y > -.0) * (np.abs(X) > .16) + .08 * np.exp(-((Y - .3 - .5 * np.abs(X)) / .06) ** 2) * (np.abs(X) > .1) * (np.abs(X) < .45)
    ball(0, -.42, .42, 'black', -.05, (1, 1, .5)); shellof(z, 'horn dragon', rough=.02); eyes(z, .27, .2, .13, .055, .55); both(lambda s: ball(s * .1, -.1, .045, 'black', .8))
    [rod((x, -.22 + .25 * x * x, .62 - abs(x) * .5), (x * .96, -.22 - l, .64 - abs(x) * .5), .05, 'bone', .008) for x, l in ((-.24, .26), (-.12, .16), (0, .13), (.12, .16), (.24, .26))]; both(lambda s: [rod((s * x, y, .4), (s * (x - .1), y + .2, .46), .045, 'bone', .008) for x, y in ((.36, -.56), (.34, -.74))])
    both(lambda s: (path(bend([(s * .4, .46, .3), (s * .72, .52, .2), (s * .86, .96, .05)]), .13, 'dark horn', .012), path(bend([(s * .56, .12, .2), (s * .8, .16, .14), (s * .94, .34, .05)]), .075, 'dark horn', .01))); [rod((0, .34 + i * .17, .56 - i * .14), (0, .5 + i * .19, .62 - i * .16), .065, 'dark horn', .008) for i in range(3)]

# ------------------------------------------------------------------ shoes
@shoes('mossy_stone')
def _():      # a golem's: slabs of rock on a boot
    z = boot('darkstone', .46, 'rock'); [chunk(x, y, r, 'rock', i + 3, zat(z, x, y) + .0, (1.1, .9, .5), 16) for i, (x, y, r) in enumerate(((-.34, .3, .19), (-.08, .28, .17), (-.24, .0, .2), (.02, -.02, .15), (-.3, -.3, .19), (-.03, -.32, .18), (.2, -.5, .2), (.5, -.58, .2), (-.18, -.58, .18)))]
    [ball(x, y, r, 'moss', zz, (1.5, .7, .9), .3) for x, y, r, zz in ((-.36, .47, .13, .16), (-.12, .5, .12, .2), (.28, -.36, .11, .34), (.5, -.44, .09, .32), (-.2, -.16, .07, .42))]; [path(bend([(x, .44, .32), (x + .03, .3, .36), (x - .01, .3 - l, .36)]), .035, 'moss', .015) for x, l in ((-.32, .16), (-.1, .22))]
@shoes('vampire_court', 0, 0)
def _():      # tall, pointed, turned down in red silk
    z = boot('gray leather', .5, 'red', .12, .03); shaft(z, .26, .54, 'hangman', .07); relief(lambda X, Y: np.where((np.abs(Y - .25 + .12 * np.sin((X + .22) * 9)) < .035) & (X < .1), z(X, Y) + .1, -9), 'gold', -.7, .3, -.1, .5, 90); [lace(z, [(x, y), (x + .24, y - .05)], .026, 'darkleather', .03) for x, y in ((-.3, -.02), (-.3, -.16))]
    sub(At(.0, -.3, .4), lambda: (slab([(0, .06), (.1, .14), (.24, .1), (.17, -.0), (.12, -.08), (0, -.12), (-.12, -.08), (-.17, 0), (-.24, .1), (-.1, .14)], 'steel', .06, 0, .01), cutgem('ruby', 0, .0, .07, .04)))

# ------------------------------------------------------------------ shields
def batz(m, skin_, s=1):      # a bat with real wings: skin stretched between fingers
    def f():
        both(lambda k: (slab([(k * .08, .22), (k * .36, .5), (k * .92, .3), (k * .84, -.14), (k * .64, -.02), (k * .52, -.34), (k * .34, -.12), (k * .2, -.36), (k * .06, -.1)], skin_, .07, 0, .015), [path([(k * .36, .5, .06), (k * x, y, .05)], .04, m, .012) for x, y in ((.92, .3), (.84, -.14), (.52, -.34), (.2, -.36))], path([(k * .06, .18, .06), (k * .36, .5, .07)], .06, m)))
        ball(0, .0, .15, m, .08, (.95, 1.9, .9)); ball(0, .32, .14, m, .14); both(lambda k: (lathe([(.06, 0), (.005, .2)], m, 10, k * .09, .4, .12), ball(k * .055, .34, .03, 'black', .26)))
    do(f, 0, 0, s)
@shieldy('winged_leather', 'darkleather', 'leather', .07)
def _(z): do(lambda: batz('gunmetal', 'red plate', .82), 0, -.02, 1, 0, .42); sh_studs(20, .86, .036, 'steel', lift=.05)
@shieldy('rawhide_drum', 'hide white', 'wood', .075)
def _(z):
    sh_ring(.52, .03, 'darkleather', .06); [rod((.52 * math.cos(a), .52 * math.sin(a), .4), (.84 * math.cos(b), .84 * math.sin(b), .3), .022, 'darkleather') for i in range(12) for a in (i * math.pi / 6,) for b in (a - .16, a + .16)]
    do(lambda: skull('oldbone', 0, 0, .42, .0), 0, .12, 1, 0, .36); [(leaf(x, y, .085, .58, a, m, .46), ball(x, y, .045, 'turq', .52)) for x, y, a, m in ((-.2, -.18, 192, 'feather'), (0, -.24, 180, 'red plate'), (.2, -.18, 168, 'feather'))]
@large('stained_glass', GOTHIC, 'blackiron', 'black')
def _(z):      # a chapel window: small red and blue panes, a golden sword in the middle
    q = random.Random(9); mid = lambda X, Y: (X / .42) ** 2 + ((Y + .15) / .95) ** 2; U = lambda X, Y: (X * 2.6 + Y * 1.7); V = lambda X, Y: (X * 2.6 - Y * 1.7); edge_ = lambda X, Y: (np.abs(U(X, Y) % 1 - .5) < .42) & (np.abs(V(X, Y) % 1 - .5) < .42)
    for i, m in enumerate(('ruby#1', 'ruby#2', 'garnet#1', 'amethyst#1')): field(z, m, lambda X, Y, i=i: edge_(X, Y) & (mid(X, Y) > 1.16) & ((np.floor(U(X, Y)) * 3 + np.floor(V(X, Y)) * 5) % 4 == i), .13, .07)
    for i, m in enumerate(('sapphire#1', 'sapphire#2')): field(z, m, lambda X, Y, i=i: (mid(X, Y) < .9) & (np.abs(Y * 3 % 1 - .5) < .44) & (np.floor(Y * 3) % 2 == i), .13, .07)
    path([(.43 * math.cos(a), -.15 + .97 * math.sin(a), .42) for a in np.linspace(0, 6.283, 33)], .035, 'gunmetal'); slab([(-.07, .1), (.07, .1), (.06, -.85), (0, -1.0), (-.06, -.85)], 'steel', .08, .46, .02); box(0, .14, .44, .09, 'gold', .1, .47, .02); rod((0, .16, .47), (0, .42, .47), .045, 'leather'); ball(0, .47, .08, 'gold', .47); ring(0, 1.02, .19, .045, 'gunmetal', .3); cutgem('ruby', 0, 1.02, .2, .28)
@large('feathered_wing', NOTCH, 'gold plate', 'redcloth')
def _(z):      # one big wing, folded down over the shield
    for r, (m, n, L, w, zz) in enumerate((('gray cloth', 7, 1.72, .15, .4), ('feather', 7, 1.12, .14, .48), ('white', 6, .62, .12, .56))):
        for i in range(n): t = i / (n - 1); x = -.56 + 1.02 * t; l = L * (1 - .42 * t); do(lambda: ridge([(0, w * .5, .03), (l * .3, w, .07), (l * .8, w * .85, .06), (l, .02, .01)], m), x, .78 + .16 * math.sin(t * 2.6), 1, 174 + 20 * t, zz + .012 * i)
    path(bend([(-.68, .62, .5), (-.5, .95, .62), (.0, 1.0, .64), (.52, .84, .56)]), .11, 'white', .06); ball(-.62, .72, .13, 'gold', .56); cutgem('sapphire', -.62, .72, .1, .68)

# ------------------------------------------------------------------ robes
@wear('robe', 'fire_mage')
def _():      # it has been on fire and still is, a little
    z = robe('redcloth', None, 'darkleather', 'gold', ragged=.2, hem=-1.38); opening(z, 'gold cloth', .06); skin(z, 'gold cloth', lambda X, Y: np.hypot(X, (Y - 1.24) * .8) < .36, .04)
    burn = lambda X, Y: Y + 1.02 - .13 * np.sin(X * 6 + .8) - .09 * np.sin(X * 15 + 2) - .8 * noise(X, Y, .7, 1); skin(z, 'coal glow', lambda X, Y: burn(X, Y) < .055, .025, .01); skin(z, 'charred cloth', lambda X, Y: burn(X, Y) < -.01, .04, .03)
    q = random.Random(8); [ball(x, y, r, 'coal glow', zat(z, x, y) + .05) for x, y, r in ((q.uniform(-.62, .62), q.uniform(-1.28, -.95), q.uniform(.018, .036)) for _ in range(16)) if zat(z, x, y) > .05]
@wear('robe', 'storm_caller')
def _():      # lightning that starts at the stone and splits on its way down
    z = robe('night', 'gray cloth', 'darkleather', 'steel'); q = random.Random(12)
    def bolt(x, y, dx, n, r):
        P = [(x, y)]
        for i in range(n): x += dx + q.uniform(-.08, .08); y -= q.uniform(.1, .16); P.append((x, y)); i in (2, 4) and r > .02 and bolt(x, y, dx + (.07 if i == 2 else -.07), 3, r * .6)
        [lace(z, [a, b], r * (1 - .6 * i / n), 'bolt', .07) for i, (a, b) in enumerate(zip(P, P[1:]))]
    bolt(-.1, .4, -.05, 4, .026); bolt(.1, .4, .05, 4, .026); bolt(-.2, -.24, -.03, 7, .028); bolt(.22, -.24, .035, 7, .028); pads('plate', .27, .6, .86, 2, 'steel'); cutgem('sapphire', 0, .5, .19, .56); ring(0, .5, .19, .035, 'steel', .56)

# ------------------------------------------------------------------ blades
def runny(P, r, mat, z=.09):      # something wet that runs along a blade: thick at the start, a drop at the end
    Q = bend([(x, y, z) for x, y in P]); path(Q, r, mat, r * .45); ball(*Q[-1][:2], r * .95, mat, z, (1, 1.35, .8))
def glyph(k, s, mat, x=0, y=0, z=.1, r=.03): [path([(x + a * s, y + b * s, z), (x + c * s, y + d * s, z)], r, mat) for a, b, c, d in (((-.5, -1, -.5, 1), (-.5, 1, .6, .4), (.6, .4, -.5, -.1)), ((0, -1, 0, 1), (0, .2, -.7, .9), (0, .2, .7, .9)), ((-.5, -1, -.5, 1), (.5, -1, .5, 1), (-.5, .5, .5, -.2)), ((-.6, -.9, .6, .9), (-.6, .9, .6, -.9)), ((-.4, -1, -.4, 1), (-.4, .9, .6, .3), (-.4, .2, .6, -.4)))[k % 5]]
@wear('sword', 'black_rune')
def _():
    edge(-.7, 1.47, prof(0, .2, .84, .165, 1, 0), 'oldsteel', groove=None); [glyph(i, .095, 'ghost rune', 0, -.42 + i * .31, .09, .024) for i in range(5)]
    quill(-.77, [(0, 0), (.22, .03), (.4, -.06), (.44, -.24)], .085, 'gunmetal', .015); cutgem('emerald', 0, -.77, .12, .1); Bgrip(-1.24, -.84, 'gray leather', 'gunmetal'); lathe([(.03, -1.49), (.14, -1.35), (.08, -1.24)], 'gunmetal', 8, smooth=False)
@wear('sword', 'vampire')
def _():
    edge(-.66, 1.48, prof(0, .14, .8, .11, 1, 0), 'steel'); runny([(0, -.62), (.01, -.2), (-.02, .2), (.01, .56)], .06, 'gore'); runny([(-.08, -.62), (-.07, -.3), (-.085, -.06)], .036, 'gore'); runny([(.08, -.62), (.07, -.42), (.08, -.3)], .034, 'gore')
    do(lambda: batz('gunmetal', 'red plate', .54), 0, -.74, 1, 0, .06); cutgem('ruby', 0, -.76, .09, .24); Bgrip(-1.24, -.9, 'redleather', 'gunmetal'); lathe([(.02, -1.49), (.12, -1.34), (.07, -1.23)], 'gunmetal', 8, smooth=False)
@wear('dagger', 'cult_ritual')
def _():
    edge(-.26, .98, prof(0, .1, .15, .115, .5, .16, 1, 0), 'oldsteel', groove=None); runny([(.0, .9), (.02, .55), (-.01, .2), (0, -.02)], .05, 'gore'); runny([(.06, .55), (.09, .35), (.08, .2)], .032, 'gore'); quill(-.34, [(0, 0), (.2, -.03), (.37, .06), (.4, .28)], .085, 'oldbone', .012); ball(0, -.33, .12, 'gunmetal', .04); cutgem('ruby', 0, -.33, .09, .15)
    Bgrip(-.82, -.42, 'redleather', 'gunmetal'); lathe([(.02, -.99), (.11, -.88), (.07, -.8)], 'gunmetal', 8, smooth=False)

# ------------------------------------------------------------------ rings and amulets
pend('rune_stone', 'leather', lambda: (chunk(0, 0, .95, 'stone', 12, 0, (.8, 1.1, .45), 30), [glyph(4, .62, m, .02, 0, z, r) for m, z, r in (('black', .4, .13), ('ghost rune', .47, .075))]), .62, beads=True)
pend('bat', 'steel', lambda: batz('steel', 'gunmetal', 1.25), .68); pend('thunderbolt', 'gold', lambda: (slab([(.3, 1), (-.62, -.1), (-.1, .0), (-.38, -1), (.64, .28), (.1, .2), (.62, 1)], 'gold', .26, 0, .07), slab([(.28, .8), (-.36, .02), (.06, .1), (-.18, -.6), (.36, .16), (-.02, .06), (.42, .8)], 'cold', .04, .15, .01)), .66)
@wear('amulet', 'spider')
def _():
    chainlet('steel', .24); both(lambda s: [path(bend([(s * .1, -.2 - i * .07, .08), (s * (.4 + .04 * i), .1 - i * .22, .18), (s * (.56 - .05 * abs(i - 1)), -.16 - i * .24, .04)]), .042, 'steel', .02) for i in range(4)]); ball(0, -.18, .15, 'steel', .1); ball(0, -.56, .3, 'steel', .05, (.9, 1.1, .8)); cutgem('ruby', 0, -.57, .24, .24)
@wear('ring', 'spider')
def _(): band('steel'); both(lambda s: [path(bend([(s * .1, .5 - i * .06, .15), (s * (.42 + .03 * i), .86 - i * .24, .25), (s * .62, .56 - i * .3, .1)]), .045, 'gunmetal', .022) for i in range(4)]); ball(0, .66, .15, 'gunmetal', .16); ball(0, .32, .29, 'gunmetal', .15, (.9, 1.1, .8)); cutgem('ruby', 0, .32, .22, .33)
@wear('ring', 'bat')
def _(): band('gunmetal'); do(lambda: batz('steel', 'red plate', .92), 0, .42, 1, 0, .14)

# ------------------------------------------------------------------ materials
@loot('mat_dragon_scales')
def _():      # three big ones, dropped on a heap. Side by side with the round ends up they look like a heart
    P = [(-.42, .36), (-.2, .5), (.2, .5), (.42, .36), (.44, -.02), (.24, -.36), (0, -.6), (-.24, -.36), (-.44, -.02)]
    for i, (x, y, a, m) in enumerate(((.02, .44, 4, 'horn dragon'), (-.46, -.24, -9, 'dragon'), (.46, -.3, 12, 'dragon'))): do(lambda: sub(Rot(-16, 'X'), lambda: (slab([(u * 1.12, v * 1.1) for u, v in P], 'black', .06, -.06, .01), slab(P, m, .16, .04, .06), ridge([(-.62, .02, .02), (-.3, .11, .12), (.2, .12, .13), (.46, .03, .02)], 'dark horn', .1))), x, y, 1.02, a, .22 * i)
@wear('mat', 'glass_shards')
def _():      # thick, broken, each turned its own way
    for i, (x, y, a, t, n, P) in enumerate(((-.36, .22, 10, 24, 14, [(-.3, -.6), (.28, -.42), (.1, .7)]), (.42, .1, -24, -30, 10, [(-.24, -.5), (.26, -.3), (.2, .3), (-.1, .6)]), (-.1, -.55, 70, 18, -26, [(-.24, -.46), (.24, -.3), (.02, .56)]), (.5, -.66, 20, -20, 22, [(-.2, -.2), (.22, -.14), (.0, .3)]))):
        sub(At(x, y, .16 * i) @ Rot(a, 'Z') @ Rot(t, 'Y') @ Rot(n, 'X'), lambda: (slab(P, 'window', .13, 0, .03), path([(*p, .07) for p in P + P[:1]], .022, 'crystal'), path([(P[0][0] * .3, P[0][1] * .4, .08), (P[2][0] * .5, P[2][1] * .5, .08)], .03, 'white', .01)))
@wear('mat', 'spider_legs')
def _(): [sub(At(x, y, .16 * i) @ Rot(a, 'Z'), lambda: (path(bend([(-.5, -.72, 0), (-.42, .1, .12), (-.12, .62, .16)]), .13, 'spider hair', .1), ball(-.12, .64, .125, 'fang', .16), path(bend([(-.12, .64, .16), (.3, .5, .14), (.52, -.12, .08)]), .09, 'spider hair', .012), [rod((-.44 + .05 * k, -.5 + .28 * k, .05), (-.62 + .05 * k, -.4 + .28 * k, .08), .022, 'spider hair', .004) for k in range(4)], ball(-.5, -.76, .15, 'gore', 0, (1, .6, 1), .15))) for i, (x, y, a) in enumerate(((-.2, .16, 10), (.16, -.04, -8), (.46, -.18, -28)))]
@wear('mat', 'claws')
def _(): [do(lambda: (path(bend([(0, .5, .05), (.16, .08, .2), (-.06, -.78, .1)]), .19, 'dark horn', .01), ball(-.02, .56, .22, 'hide', .02, (1, .75, 1), .2), ball(-.03, .72, .13, 'gore', 0, (1, .5, 1), .15), path(bend([(-.09, .4, .2), (.04, .05, .34), (-.08, -.45, .18)]), .025, 'bone', .008)), x, y, s, a, zz) for x, y, s, a, zz in ((-.54, .02, .92, -12, 0), (.04, .1, 1.05, 2, .15), (.6, .0, .88, 14, 0))]
@wear('mat', 'lead_plates')
def _(): sub(LEAN(34, -30), lambda: ([box(.05 * (-1) ** i, -.4 + i * .23, 1.3, .17, 'pale lead', .9, .04 * i, .05) for i in range(4)], box(-.05, -.04, .13, .96, 'leather', 1.02, .04, .03), sub(At(.3, .4, .14) @ Rot(-90, 'X'), lambda: slab(ngon(12, .2), 'lead', .05, 0, .02))))
@loot('mat_steel_bars')
def _(): sub(At(0, -.08, 0) @ LEAN(30, -30) @ Matrix.Scale(.78, 4), lambda: (bar('bar iron', 0, -.3, -.4), bar('bar iron', 0, -.3, .4), bar('bar iron', 0, .12, 0)))
@wear('mat', 'flint')
def _():      # the stone and the steel it is struck with
    chunk(-.28, -.16, .62, 'flint', 9, 0, (1, 1.05, .7), 13); chunk(-.62, -.6, .24, 'flint', 5, .3, n=10); sub(At(.46, -.08, .3) @ Rot(-24, 'Z'), lambda: path(bend([(-.16, .5, 0), (.12, .56, 0), (.2, .2, 0), (.2, -.4, 0), (.08, -.66, 0), (-.18, -.56, 0)]), .09, 'bar iron', .07)); q = random.Random(2)
    [rod((.2, .4, .6), (.2 + l * math.cos(a), .4 + l * math.sin(a), .6), .035, 'flame2', .008) for a, l in ((.5, .4), (1.1, .52), (1.7, .42), (2.3, .5))]; ball(.2, .4, .09, 'flame2', .6)
ingot('iron_pyramid', lambda: tip(lambda: ([box(0, -.62 + .24 * i, 1.4 - .34 * i, .22, 'dusk metal', 1.4 - .34 * i, 0, .04) for i in range(4)], lathe([(.24, .24), (.01, .56)], 'gold', 4, smooth=False)), 26, .1, 32))
ingot('dark_metal_bars', lambda: ingotx('dusk metal', 3))
ingot('star_metal', lambda: (chunk(0, -.05, .82, 'dusk metal', 71, 0, (1.05, .9, .8)), [sub(At(x, y, .72) @ Matrix.Scale(s, 4), lambda: slab(star(4, 1, .22), 'staryellow', .1, 0, 0)) for x, y, s in ((-.3, .2, .3), (.3, .3, .2), (.15, -.3, .28), (-.35, -.35, .16), (.55, -.05, .15))]))
craft('basalt_block', lambda: tip(lambda: [lathe([(.27, -.9), (.27, h)], 'pale basalt', 6, x, 0, z, smooth=False) for x, z, h in ((-.5, -.3, .5), (.0, -.3, .78), (.5, -.3, .3), (-.25, .13, .28), (.25, .13, .48), (-.5, .56, -.2), (.0, .56, .02), (.5, .56, -.36))], 28, .06, 10))
craft('black_wool', lambda: ([ball(.62 * math.sqrt(i / 18) * math.cos(i * 2.4), .02 + .52 * math.sqrt(i / 18) * math.sin(i * 2.4), .3, 'dark wool', .34 - .3 * i / 18, bump=.3) for i in range(19)], path(bend([(-.8, -.1, .3), (-.3, -.24, .66), (.3, -.2, .66), (.8, .02, .3)]), .055, 'straw'), do(lambda: both(lambda s: path(bend([(0, 0, 0), (s * .16, .12, .06), (s * .2, -.08, .04), (0, 0, 0)]), .04, 'straw')), .06, -.22, 1, 0, .7)))
craft('window_glass', lambda: sub(LEAN(8, -24), lambda: (box(0, 0, 1.36, 1.6, 'black', .05, -.08, .02), [slab([(x - .19, y), (x, y - .27), (x + .19, y), (x, y + .27)], ('window', 'crystal', 'frost')[(i * 2 + j) % 3], .06, .02 * ((i + j) % 2), .02) for i, x in enumerate((-.42, 0, .42)) for j, y in enumerate((-.52, 0, .52)) if (i, j) != (2, 2)], [slab([(x - .19, y), (x, y - .27), (x + .19, y), (x, y + .27)], 'window', .06, 0, .02) for x in (-.21, .21) for y in (-.26, .26)], [box(s * .68, 0, .13, 1.72, 'bar iron', .2, 0, .03) for s in (-1, 1)], [box(0, s * .8, 1.48, .13, 'bar iron', .2, 0, .03) for s in (-1, 1)], [ball(a * .68, b * .8, .07, 'iron', .12) for a in (-1, 1) for b in (-1, 1)])))
craft('blank_paper', lambda: sub(LEAN(40, -24), lambda: ([box(.03 * math.sin(i * 2.3), -.5 + i * .085, 1.36, .07, 'paper' if i % 3 else 'cream', 1.6, .03 * math.cos(i * 1.7), .015, 0) for i in range(9)], sub(At(0, .24, 0) @ Rot(-90, 'X') @ Rot(6, 'Z'), lambda: relief(lambda X, Y: np.where((np.abs(X) < .68 + .015 * np.sin(Y * 21)) & (np.abs(Y) < .8 + .015 * np.sin(X * 25)), .06 + .5 * np.clip(X + Y - .85, 0, 1) ** 1.3, -9), 'cream', rough=.02)))))

# ------------------------------------------------------------------ scrap
scrap('ripped_rag', lambda: (relief(lambda X, Y: np.where((np.abs(X + .07 * np.sin(Y * 11)) < .8 - .12 * np.abs(np.sin(Y * 5))) & (Y < .72 + .06 * np.sin(X * 9)) & (Y > -.5 - .36 * np.abs(np.sin(X * 6.5)) ** .6) & (np.hypot((X - .3 - .3 * Y) * 2.6, Y - .1) > .26), .3 + .16 * np.sin(X * 6.5 + Y * 2.4) + .07 * np.sin(X * 13 - Y * 5), -9), 'linen', rough=.05), relief(lambda X, Y: np.where((np.hypot(X + .3, (Y + .02) * .9) + .5 * noise(X, Y, .6, 1) < .32), .315 + .16 * np.sin(X * 6.5 + Y * 2.4) + .07 * np.sin(X * 13 - Y * 5), -9), 'blood dust', rough=.05)))
scrap('broken_plate', lambda: [sub(At(x, y, .14 * i) @ Rot(a, 'Z') @ Rot(t, 'Y') @ Rot(20, 'X'), lambda: (slab(P, 'porcelain', .12, 0, .03), path([(*p, .07) for p in P[:3]], .05, 'cobalt'), ball(P[3][0] * .4, P[3][1] * .4 - .02, .08, 'cobalt', .06, (1.3, 1, .3)))) for i, (x, y, a, t, P) in enumerate(((-.36, .32, 14, 16, [(-.5, -.2), (-.42, .3), (.02, .52), (.32, -.12), (-.1, -.42)]), (.44, .16, -70, -18, [(-.42, -.2), (-.32, .26), (.1, .42), (.34, -.2), (.0, -.3)]), (-.08, -.52, 100, 12, [(-.34, -.26), (-.3, .22), (.06, .46), (.36, .02), (.05, -.24)])))])
scrap('old_boot', lambda: do(lambda: (lambda z: (shaft(z, .3, .5, 'tan', .05), hole(z, lambda X, Y: ((X - .5) / .15) ** 2 + ((Y + .54) / .09) ** 2 < 1, .03), ball(.52, -.55, .075, 'ham', zat(z, .5, -.54) + .04), [lace(z, [(-.12 + d, y), (.06 + d, y - .09)], .032, 'straw', .05) for y, d in ((.2, 0), (.04, 0), (-.12, .02), (-.26, .08))], path(bend([(.0, .22, .4), (.24, .3, .42), (.36, .08, .36)]), .032, 'straw', .02), lace(z, [(-.42, -.1), (-.3, -.2), (-.32, -.34)], .02, 'black', .02)))(boot('leather', .5, 'darkwood', .19)), -.06, .1, 1.12, 6))

# ------------------------------------------------------------------ parts of bodies and monsters
body('beard', lambda: ([path(bend([(x, .5 + .34 * abs(x) ** 1.4, .1), (x * 1.05, .0, .3 - .2 * abs(x)), (x * (.42 + .1 * (i % 2)) + .03, -.45 - .3 * (1 - abs(x)), .24)]), .12, ('gray hair', 'white fur')[i % 3 == 1], .02) for i, x in enumerate(np.linspace(-.78, .78, 13))], [path(bend([(s * .05, .52, .34), (s * .34, .46, .36), (s * .56, .2, .26)]), .11, 'white fur', .02) for s in (-1, 1)], ring(0, -.42, .17, .055, 'gold', .3, 76), ball(0, .36, .13, 'black', .36, (1.7, .5, .5))))
body('guts_bucket', lambda: tip(lambda: (lathe([(.44, -.95), (.64, -.1)], 'oak', 12, smooth=False), [ring(0, y, r, .055, 'bar iron', tilt=90) for y, r in ((-.72, .52), (-.18, .645))], ball(0, -.12, .58, 'gore', 0, (1, .22, 1)), path(bend([(-.4, .0, .2), (-.1, .16, .45), (.35, .06, .3), (.3, .2, -.15), (-.2, .24, -.25), (-.42, .2, .1), (-.05, .34, .2), (.22, .32, .0)]), .15, 'gut', .13), path(bend([(.1, .12, .5), (.3, .02, .68), (.34, -.4, .72), (.2, -.62, .68), (.36, -.8, .62)]), .13, 'gut', .1), ball(-.28, .08, .13, 'liver', .5)), 32, .16))
body('handful_of_teeth', lambda: [toothz(m, r, x, y, .6, a, z) for x, y, a, z, m, r in ((-.56, .5, 100, 0, 'tooth', 'bone'), (.2, .42, 16, .1, 'gold', 'gold'), (.68, .5, 200, .0, 'tooth', 'bone'), (-.4, -.3, -22, .4, 'tooth', 'oldbone'), (.42, -.52, 74, .5, 'tooth', 'bone'))])
monster('giant_spider_fangs', lambda: do(lambda: [(ball(s * .34, .3, .38, 'spider hair', 0, (.92, 1.75, .9), .3), [rod((s * (.34 + .3 * math.cos(a)), .3 + .58 * math.sin(a), .1), (s * (.34 + .46 * math.cos(a)), .3 + .76 * math.sin(a), .12), .03, 'spider hair', .005) for a in np.linspace(-.9, 1.9, 9)], [rod((s * (.2 + .1 * i), -.24, .26), (s * (.2 + .1 * i), -.4, .32), .035, 'oldbone', .006) for i in range(3)], path(bend([(s * .5, -.16, .22), (s * .66, -.46, .3), (s * .4, -.8, .3 + .1 * s), (s * -.06, -.9 + .06 * s, .26 + .1 * s)]), .16, 'obsidian', .012), path(bend([(s * .55, -.22, .36), (s * .62, -.46, .44), (s * .4, -.72, .42 + .1 * s)]), .035, 'dark horn', .01)) for s in (-1, 1)], 0, .06, .95, 7))
monster('dragon_tongue', lambda: do(lambda: (lambda mid, w: (relief(lambda X, Y: np.where(Y > -.42, .34 * np.sqrt(np.clip(1 - ((X - mid(Y)) / w(Y)) ** 2, 0, 1)) - .06 * np.exp(-((X - mid(Y)) / .05) ** 2) + .02 * np.sin(Y * 30) - 9 * (np.abs(X - mid(Y)) > w(Y)), -9), 'demon', -1, 1, -.5, .8, 100, rough=.02), [path(bend([(mid(-.4) + s * .06, -.34, .16), (mid(-.4) + s * .16, -.56, .2), (mid(-.4) + s * .46, -.74 + .1 * (s > 0), .16), (mid(-.4) + s * .72, -.6 + .16 * (s > 0), .1)]), .15, 'demon', .012) for s in (-1, 1)], [ball(mid(.76) + x, .78, .17, 'gore', .05, (1, .8, 1), .2) for x in (-.24, 0, .24)], shine(mid(.2) - .2, .2, .32, .9)))(lambda Y: .13 * np.sin(Y * 3.4), lambda Y: .2 + .2 * np.clip(Y + .4, 0, 1.2)), 0, .06, 1, 12))
monster('gargoyle_chip', lambda: do(lambda: (relief(lambda X, Y: np.where((X + .5 * Y < .52 + .07 * np.sin(Y * 13)) & (Y > -.72 + .1 * np.sin(X * 9)), smax(ell(X, Y, -.05, 0, .74, .78, .5), ell(X, Y, .08, -.12, .2, .3, .72), k=.05) + .13 * np.exp(-((Y - .22 + .4 * (X - .1)) / .09) ** 2) * (X < .06) * (X > -.66) - .12 * np.exp(-((X + .3) / .17) ** 2 - ((Y - .04) / .11) ** 2), -9), 'stone', rough=.07, res=100), ball(-.28, .05, .13, 'black', .38, (1.35, .75, .4)), slab([(-.5, -.34), (.18, -.4), (.12, -.52), (-.42, -.48)], 'black', .06, .42, .01), [rod((x, -.38, .46), (x + .02, -.56, .5), .055, 'stone', .01) for x in (-.36, -.14, .04)], hornx('stone', [(-.3, .5, .25), (-.52, .78, .25), (-.24, 1.02, .15)], .17, 'darkstone', 4), slab([(-.66, .2), (-.98, .5), (-.74, -.12)], 'stone', .16, .1, .03)), .1, -.08, .96, -6))
REDO = sorted(k for D, old in ((LOOT, _had[0]), (WEAR, _had[1])) for k in D if D[k] is not old.get(k))
