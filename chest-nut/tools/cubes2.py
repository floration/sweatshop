# 30 more cubes, boxes and small chests, run by render.py right after cubes.py and built with its Q helpers ("-- wear_cube" does all 60).
for _k, _v in {'spider red': ('#a83430', '#4c1418', 0, .35, 4, .3, .03), 'lacquer': ('#b02420', '#54100c', 0, .14, 2, .05, .02), 'marble': ('#e4dcd4', '#a09490', 0, .3, 5, .1, 0), 'bark': ('#745840', '#2c2018', 0, .95, 6, .9, 0), 'honey glow': ('#f8b030', '#c06c10', 0, .1, 2, 0, .35), 'door glow': ('#a0e8ff', '#4090d0', 0, .5, 2, 0, 1.3)}.items(): SPEC.setdefault(_k, _v)
def Qat(y, f): sub(At(0, y, 0), f)
def Qflat(y, f): sub(At(0, y, 0) @ Rot(-90, 'X'), f)                      # lying down, x across and y to the back
def Qnails(mat, w, h, n, r=.035, z=.01): [ball(x * w, y * h, r, mat, z) for x in np.linspace(-1, 1, n) for y in (-1, 1)]; [ball(x * w, y * h, r, mat, z) for y in np.linspace(-1, 1, n)[1:-1] for x in (-1, 1)]

@Qcube('little_coffin')
def _():
    o = lambda k: [(x * k, y * k) for x, y in ((-.26, -.82), (.26, -.82), (.46, .34), (.26, .82), (-.26, .82), (-.46, .34))]
    sub(Rot(-32, 'Y') @ Matrix.Scale(1.12, 4), lambda: (Qflat(-.24, lambda: slab(o(.94), 'black wood', .5, 0, .02)), Qflat(.06, lambda: slab(o(1.04), 'darkwood', .12, 0, .04)), Qflat(.15, lambda: slab(o(.8), 'black wood', .08, 0, .03)),
        Qflat(.2, lambda: (box(0, 0, .1, .96, 'gold', .06, .01, .02), box(0, .2, .44, .1, 'gold', .06, .01, .02), ring(0, .2, .13, .03, 'gold', .03), [ball(x * .98, y * .98, .045, 'steel', -.08) for x, y in o(.92)]))))
@Qcube('music_box')
def _():      # it only knows one tune
    box(0, -.42, 1.24, .5, 'cherry wood', 1.0, 0, .03); Qat(-.42, lambda: (Qedges('gold', 1.24, .5, 1.0, t=.07), Qon('front', lambda: (Lmotif('note', 'gold', 0, 0, .19, 0, .02), [do(lambda: swirl(.14, 1.4, 0, 0, .028, 'gold', .015), x, 0, 1, 0, .02) for x in (-.4, .4)]), 1.24, .5, 1.0)))
    box(0, -.15, 1.1, .04, 'velvet', .86); sub(At(0, -.14, -.5) @ Rot(-68, 'X') @ At(0, .05, .5), lambda: (box(0, 0, 1.24, .1, 'cherry wood', 1.0, 0, .03), box(0, -.05, 1.08, .03, 'velvet', .84)))
    lathe([(.24, -.13), (.24, -.07), (.05, -.05)], 'gold', 24); sub(At(0, .18, 0) @ Rot(33, 'Y'), lambda: (skull('bone', 0, .3, .24, .02), rod((0, .17, 0), (0, -.06, 0), .035, 'bone'), [rod((-.09, y, .02), (.09, y, .02), .022, 'bone') for y in (.12, .06, 0)], lathe([(.22, -.12), (.04, -.02)], 'pink cloth', 20), rod((0, -.1, 0), (0, -.3, 0), .025, 'bone'), path([(.02, .13, 0), (.18, .22, 0), (.1, .46, 0)], .022, 'bone'), path([(-.02, .13, 0), (-.2, .06, .04), (-.3, .16, .06)], .022, 'bone')))
    path([(.62, -.42, 0), (.78, -.42, 0), (.78, -.22, 0), (.9, -.22, 0)], .04, 'steel'); ball(.9, -.22, .075, 'bone')
@Qcube('amber_cube')
def _():      # something got stuck in it a long time ago
    box(0, 0, 1.16, 1.16, 'amber', 1.16, 0, .1); Qon('front', lambda: (do(lambda: Lspider('ink'), 0, 0, .36, 24, -.03), ball(-.36, .4, .06, 'honey glow', .0, (1, 1, .3)), ball(.38, -.38, .045, 'honey glow', 0, (1, 1, .3))), 1.16)
    Qon('right', lambda: (Lmotif('leaf', 'brown ink', 0, 0, .36, -30, -.02), [ball(x, y, .04, 'honey glow', 0, (1, 1, .3)) for x, y in ((-.35, .3), (.3, .38), (.38, -.2))]), 1.16); Qon('top', lambda: (Qlines('honey glow', [(-.5, .1), (-.2, -.1), (.05, .05)], [(-.2, -.1), (-.1, -.45)], r=.025, z=.0), Lmotif('moth', 'brown ink', .2, .15, .24, 30, -.01)), 1.16)
@Qcube('spider_box')
def _():
    box(0, -.14, 1.16, .92, 'black wood', 1.16, 0, .03); Qat(-.14, lambda: Qedges('tarnish', 1.16, .92, 1.16, t=.1)); box(0, .36, 1.24, .1, 'black wood', 1.24, 0, .03)
    web = lambda: ([rod((-.56, .42, .02), (-.56 + .8 * math.cos(a), .42 - .8 * math.sin(a), .02), .016, 'white') for a in (0, .5, 1.05, 1.57)], [path([(-.56 + k * c * math.cos(a), .42 - k * c * math.sin(a), .02) for a, c in ((0, 1), (.25, .86), (.5, 1), (.78, .86), (1.05, 1), (1.3, .86), (1.57, 1))], .015, 'white') for k in (.24, .44, .64)])
    Qat(-.14, lambda: (Qon('front', web, 1.16, .92, 1.16), Qon('right', lambda: sub(Matrix.Scale(-1, 4, (1, 0, 0)), web), 1.16, .92, 1.16)))
    sub(At(.02, .5, .06) @ Rot(20, 'Y'), lambda: (ball(0, .1, .24, 'spider red', -.14, (1, .85, 1.15)), ball(0, .04, .15, 'spider red', .2), box(0, .3, .07, .02, 'black', .26, -.1), [ball(x, .1, .035, 'black', .33) for x in (-.05, .05)], [path([(s * .1, .04, .16 - i * .1), (s * .4, .3, .3 - i * .22), (s * .62, -.08, .42 - i * .3)], .045, 'spider red', .018) for s in (-1, 1) for i in range(4)]))
@Qcube('dragon_egg_crate')
def _():
    [box(x, -.38, .12, .8, 'oak', .12, z, .02) for x in (-.56, .56) for z in (-.46, .46)]; [(box(0, y, 1.2, .2, 'oak', .07, .5, .02), box(.6, y, .07, .2, 'oak', 1.0, 0, .02), box(0, y, 1.2, .2, 'darkwood', .07, -.5, .02), box(-.6, y, .07, .2, 'darkwood', 1.0, 0, .02)) for y in (-.66, -.42, -.18)]; box(0, -.3, 1.1, .5, 'straw', .9, 0, .05)
    q = random.Random(3); [rod((x, -.06, z), (x + q.uniform(-.2, .2), q.uniform(-.02, .14), z + q.uniform(-.1, .2)), .022, 'straw', .012, 6) for x, z in ((q.uniform(-.55, .55), q.uniform(-.4, .5)) for _ in range(46))]
    ball(0, .28, .4, 'dragon', 0, (1, 1.32, 1)); [leaf(.4 * math.cos(b) * math.sin(a), .28 + .53 * math.sin(b), .075, .17, 180, 'red plate', .4 * math.cos(b) * math.cos(a)) for j, b in enumerate(np.linspace(-.6, 1.3, 8)) for a in np.linspace(-.9, 1.5, 7) + .17 * (j % 2)]
@Qcube('knight_tomb')
def _():
    sub(Rot(-12, 'Y'), lambda: (box(0, -.44, 1.5, .5, 'darkstone', .8, 0, .03), box(0, -.7, 1.62, .12, 'stone', .94, 0, .03), box(0, -.14, 1.62, .12, 'stone', .94, 0, .04), [(box(x, -.42, .26, .36, 'black', .03, .4, 0), path([(x - .14, -.6, .42), (x - .14, -.36, .42), (x, -.24, .42), (x + .14, -.36, .42), (x + .14, -.6, .42)], .03, 'stone')) for x in (-.48, 0, .48)],
        box(.16, .0, .96, .2, 'stone', .42, 0, .08), ball(-.5, .06, .2, 'stone', 0, (1.05, .85, .9)), box(-.44, .215, .05, .05, 'black', .24, 0, 0), box(-.34, .19, .2, .05, 'black', .04, 0, 0), [ball(.0, .06, .13, 'stone', z, (1.2, .8, .8)) for z in (-.24, .24)], ball(.68, .06, .1, 'stone', .1), ball(.68, .06, .1, 'stone', -.1), box(.16, .12, .9, .05, 'steel', .07, 0, .01), box(-.16, .12, .06, .06, 'steel', .32, 0, .01), Lmotif('cross', 'mossy', 0, 0, 0)))
@Qcube('iron_strongbox')
def _():
    box(0, 0, 1.16, 1.12, 'slate', 1.12, 0, .04); Qedges('lead', 1.16, 1.12, 1.12, t=.17); Qon('front', lambda: (Qnails('steel', .5, .49, 5, .042, .04), disc(.32, 'iron', .1, 0, 0, .03), ring(0, 0, .3, .045, 'steel', .08), around(6, lambda: rod((0, 0, .12), (0, .3, .12), .03, 'steel')), around(6, lambda: ball(0, .33, .05, 'gold', .12)), disc(.1, 'gold', .1, 0, 0, .14)), 1.16, 1.12, 1.12)
    Qon('right', lambda: (Qnails('steel', .48, .49, 5, .042, .04), [box(0, y, .76, .07, 'blackiron', .06, .02, .02) for y in (-.2, 0, .2)]), 1.16, 1.12, 1.12); Qon('top', lambda: (Qnails('steel', .5, .48, 5, .042, .04), path([(-.24, 0, 0), (-.24, 0, .16), (.24, 0, .16), (.24, 0, 0)], .05, 'steel')), 1.16, 1.12, 1.12)
@Qcube('root_cube')
def _():      # roots that will not let go of what they grew around
    box(0, .02, .92, .92, 'emerald#2', .92, 0, .05); Qon('front', lambda: cutgem('emerald', 0, 0, .42, -.01), .92); q = random.Random(12)
    for s, n in (('front', 5), ('right', 5), ('top', 4)):
        Qon(s, lambda: [path(bend([(x, -.58, .04), (x + q.uniform(-.2, .2), -.2, .1), (x + q.uniform(-.3, .3), .2, .1), (x + q.uniform(-.2, .2), .58, .03)]), q.uniform(.05, .09), 'root', .045) for x in np.linspace(-.52, .52, n) if s != 'front' or abs(x) > .1], .96)
        Qon(s, lambda: [path(bend([(-.56, y, .03), (-.1, y + q.uniform(-.2, .2), .12), (.56, y + q.uniform(-.15, .15), .03)]), .055, 'root') for y in ((-.46, .46) if s == 'front' else (-.3, .3))], .96)
    [path(bend([(x, -.5, z), (x * 1.25, -.68, z * 1.25), (x * 1.6, -.72, z * 1.5)]), .08, 'root', .015) for x, z in ((-.45, .48), (0, .5), (.46, .46), (.48, 0), (.46, -.4))]; [leaf(x, .5, .1, .26, a, 'leafy', z) for x, a, z in ((-.3, 30, .4), (.12, -20, .5), (.4, -50, .1), (-.05, 10, .05))]
@Qcube('sun_cube')
def _(): box(0, 0, 1.18, 1.18, 'marble', 1.18, 0, .04); Qedges('gold', 1.18, t=.07, out=.02); Qall(lambda: (around(12, lambda: slab([(-.07, .27), (.07, .27), (0, .5)], 'gold', .05, .02, .01)), disc(.27, 'gold', .09, 0, 0, .02), cutgem('citrine', 0, 0, .2, .06), [Lmotif('star', 'gold', x, y, .07, 0, .01) for x in (-.45, .45) for y in (-.45, .45)]), 1.18)
@Qcube('gambler_cube')
def _():      # a chess board that folds up into itself
    s = .3
    for k in ('front', 'right', 'top'): Qon(k, lambda: [box((i - 1.5) * s, (j - 1.5) * s, s - .012, s - .012, ('ebony wood', 'cream')[(i + j) % 2], .06, 0, .008) for i in range(4) for j in range(4)], 1.16)
    box(0, 0, 1.15, 1.15, 'black', 1.15); Qedges('gold', 1.18, t=.06, out=.03); sub(At(-.14, .6, .16), lambda: (lathe([(.17, 0), (.17, .06), (.1, .12), (.07, .32), (.13, .36), (.1, .4), (.02, .42)], 'ebony wood', 20), ball(0, .48, .09, 'ebony wood')))
    sub(At(.3, .6, -.12), lambda: (lathe([(.17, 0), (.17, .06), (.1, .12), (.07, .28), (.14, .38), (.12, .4)], 'bone', 20), rod((0, .36, 0), (0, .56, 0), .03, 'bone'), rod((-.07, .49, 0), (.07, .49, 0), .03, 'bone')))
@Qcube('kraken_box')
def _():
    box(0, -.32, 1.2, .66, 'swamp wood', 1.0, 0, .03); Qat(-.32, lambda: (Qedges('old bronze', 1.2, .66, 1.0, t=.11), Qon('front', lambda: Lmotif('anchor', 'old bronze', 0, 0, .25, 0, .02), 1.2, .66, 1.0))); box(0, .03, 1.12, .06, 'black', .92)
    sub(At(0, .04, -.52) @ Rot(-26, 'X') @ At(0, .08, .52), lambda: (box(0, 0, 1.26, .14, 'swamp wood', 1.06, 0, .03), [box(x, 0, .11, .19, 'old bronze', 1.1, 0, .02) for x in (-.5, .5)]))
    for p, r in (([(-.42, .06, .3), (-.5, .16, .6), (-.62, -.2, .72), (-.5, -.5, .66), (-.68, -.62, .7)], .1), ([(.02, .06, .3), (.02, .2, .62), (.12, -.08, .72), (.0, -.36, .68), (.16, -.5, .74), (.28, -.4, .72)], .11), ([(.4, .06, .2), (.62, .22, .3), (.82, .02, .34), (.78, -.3, .3), (.9, -.46, .2)], .1), ([(.3, .1, .1), (.44, .5, .3), (.3, .72, .36), (.16, .56, .4), (.26, .48, .42)], .085)):
        c = bend(p); path(c, r, 'kraken', .025); [ball(c[i][0] - .02, c[i][1] - .01, r * (.5 - .3 * i / len(c)), 'sucker', c[i][2] + r * (.85 - .7 * i / len(c)), (1, 1, .5)) for i in range(2, len(c) - 2, 2)]
@Qcube('snake_basket')
def _():
    [ring(0, -.7 + i * .115, .56 + .13 * math.sin(i * .42), .075, 'husk' if i % 2 else 'straw', 0, 90) for i in range(8)]; [rod(((.6 + .1) * math.cos(a), -.7, .7 * math.sin(a)), (.64 * math.cos(a), .1, .64 * math.sin(a)), .028, 'twig') for a in np.linspace(0, 6.283, 17)[:-1]]; lathe([(.55, .06), (.01, .05)], 'black', 28)
    path(bend([(-.3, .02, .2), (-.42, .3, .3), (-.1, .42, .34), (.14, .2, .3), (.3, .3, .1), (.16, .62, .1), (-.02, .78, .24)], 7), .1, 'snake', .085); sub(At(-.05, .82, .3) @ Rot(33, 'Y'), lambda: (ball(0, -.12, .27, 'snake', -.08, (1, 1.15, .3)), [ball(s * .13, -.1, .05, 'black', .0, (1, 1.3, .5)) for s in (-1, 1)], slab([(-.13, .1), (.13, .1), (.15, .0), (.07, -.1), (-.07, -.1), (-.15, .0)], 'snake', .24, .06, .05), [slab([(s * .03, .02), (s * .12, .07), (s * .12, .02)], 'red', .03, .19, .0) for s in (-1, 1)], [rod((s * .05, -.07, .16), (s * .05, -.19, .19), .02, 'tooth', .004) for s in (-1, 1)], rod((0, -.03, .17), (0, -.06, .3), .016, 'red'), [rod((0, -.06, .3), (s * .05, -.08, .37), .013, 'red') for s in (-1, 1)]))
    path(bend([(.3, .04, .36), (.62, .1, .42), (.72, -.2, .4), (.66, -.45, .46)], 6), .075, 'snake', .012)
@Qcube('geode_cube')
def _():      # plain rock outside, one corner knocked off
    s = .59; [box(x * .3, y * .3, s, s, 'granite', s, z * .3, .05) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1) if (x, y, z) not in ((-1, 1, 1), (1, 1, 1), (-1, -1, 1))]; box(-.3, -.3, s, s, 'granite', s, .3, .05); q = random.Random(9)
    for i in range(26): x, z = q.uniform(-.52, .52), q.uniform(.06, .52); sub(At(x, .04, z) @ Rot(q.uniform(-26, 26), 'X'), lambda: crystal('amethyst', 0, q.uniform(.02, .1), q.uniform(.06, .11), q.uniform(.12, .32), q.uniform(-26, 26)))
    for i in range(16): x, y = q.uniform(-.5, .5), q.uniform(.08, .5); sub(At(x, y, .04) @ Rot(70, 'X'), lambda: crystal('amethyst', 0, .04, .075, q.uniform(.1, .2), q.uniform(-20, 20)))
@Qcube('stone_idol')
def _():
    box(0, 0, 1.12, 1.16, 'basalt', 1.1, 0, .09); face = lambda: (box(0, .34, 1.0, .16, 'slate', .2, .04, .05), box(0, .06, .22, .46, 'slate', .3, .04, .05), [box(s * .3, .12, .28, .2, 'black', .06, .0, .02) for s in (-1, 1)], [box(s * .34, -.1, .3, .12, 'slate', .16, .02, .04) for s in (-1, 1)], box(0, -.36, .74, .26, 'black', .06, 0, .02), [box(x, -.29, .12, .13, 'stone', .1, .03, .02) for x in np.linspace(-.28, .28, 5)], [box(x, -.44, .13, .11, 'stone', .1, .03, .02) for x in np.linspace(-.22, .22, 4)])
    Qon('front', face, 1.12, 1.16, 1.1); Qon('right', lambda: do(lambda: swirl(.32, 2.2, 0, 0, .05, 'slate', .035), 0, .02, 1, 0, .01), 1.12, 1.16, 1.1); box(0, .64, .9, .16, 'slate', .88, 0, .05); [ball(x, .6, r, 'moss', z, (1.2, .6, 1)) for x, z, r in ((-.4, .44, .13), (.44, .3, .15), (.46, -.1, .1), (-.1, .46, .08))]
@Qcube('ember_box')
def _():
    box(0, -.08, .98, .96, 'ember', .98, 0, .02); Qat(-.08, lambda: Qedges('blackiron', 1.06, 1.0, 1.06, t=.17)); Qat(-.08, lambda: [Qon(s, lambda: ([box(x, 0, .075, 1.0, 'iron', .07, .0, .01) for x in (-.27, 0, .27)], box(0, 0, 1.0, .09, 'iron', .08, .02, .01)), 1.06, 1.0, 1.06) for s in ('front', 'right')]); box(0, .44, .9, .06, 'coal', .9)
    [ball(x, .47, r, m, z, (1, .7, 1), .2) for x, z, r, m in ((-.25, .2, .16, 'coal'), (.15, .28, .15, 'ember'), (.25, -.15, .18, 'coal'), (-.2, -.2, .17, 'ember'), (0, 0, .15, 'coal'))]
    [sub(At(x, .66 + .1 * s, z) @ Rot(33, 'Y'), lambda: Lmotif('flame', 'flame', 0, 0, .34 * s)) for x, z, s in ((-.22, .1, .75), (.18, .1, 1), (.02, -.3, .8))]; [ball(x, -.66, .1, 'blackiron', z) for x in (-.46, .46) for z in (-.46, .46)]
@Qcube('hourglass_cube')
def _():
    Qedges('brass', 1.26, t=.1, knob='gold', r=.1); box(0, -.58, 1.2, .07, 'cherry wood', 1.2, 0, .02); [rod((-.58, .57, -z), (.58, .57, z), .04, 'brass') for z in (-.58, .58)]; lathe([(.3, .52), (.3, .6), (.2, .63)], 'gold', 28)
    lathe([(.34, -.53), (.4, -.42), (.36, -.24), (.07, 0), (.36, .24), (.4, .42), (.34, .53)], 'crystal', 32); lathe([(.37, -.52), (.43, -.42), (.415, -.3), (.3, -.2)], 'turmeric', 32); lathe([(.09, .02), (.38, .23), (.41, .31)], 'turmeric', 32); [ring(0, y, .37, .04, 'gold', 0, 90) for y in (-.51, .51)]; ring(0, 0, .09, .04, 'gold', 0, 90)
@Qcube('honeycomb')
def _():
    box(0, 0, 1.12, 1.12, 'turmeric', 1.12, 0, .1); r = .165
    for s, sd in (('front', 1), ('right', 2), ('top', 3)):
        q = random.Random(sd); cells = [((i + .5 * (j % 2)) * r * 1.78, j * r * 1.55) for i in range(-2, 3) for j in range(-2, 3)]
        Qon(s, lambda: [sub(At(x, y, 0), lambda: (slab(ngon(6, r, off=0), 'wax', .08, .01, .01), slab(ngon(6, r * .72, off=0), q.choice(('honey glow', 'honey glow', 'choco', 'amber')), .07, .03, 0))) for x, y in cells if abs(x) < .46 and abs(y) < .5], 1.12)
    [(path([(x, y0, .57), (x, y0 - l, .59)], .055, 'honey glow'), ball(x, y0 - l, .08, 'honey glow', .59)) for x, y0, l in ((-.36, -.42, .34), (.0, -.5, .16), (.3, -.45, .38))]; [(path([(.57, -.45, z), (.59, -.45 - l, z)], .055, 'honey glow'), ball(.59, -.45 - l, .075, 'honey glow', z)) for z, l in ((.1, .3), (-.3, .18))]
    sub(At(-.05, .66, .1) @ Rot(20, 'Y'), lambda: (ball(0, 0, .13, 'yolk', -.1, (1, .9, 1.5)), [ring(0, 0, .125 - .02 * abs(i), .028, 'ink', -.1 - .1 * i) for i in (-.6, .4, 1.3)], ball(0, .01, .1, 'ink', .13), [ball(s * .17, .12, .16, 'ghost', -.05, (1, .15, .55)) for s in (-1, 1)]))
@Qcube('apothecary_box')
def _():      # nine drawers, one of them is never empty
    box(0, 0, 1.16, 1.16, 'darkwood', .96, 0, .03); Qedges('oak', 1.16, 1.16, .96, t=.08); q = random.Random(7)
    for i in range(9):
        x, y = (i % 3 - 1) * .345, (i // 3 - 1) * .345; o = .2 if i == 4 else .0
        Qon('front', lambda: (box(x, y, .3, .3, 'oak', .08 + o * 2, .02, .02), ball(x, y, .045, 'brass', .09 + o), o and box(x, y + .13, .24, .04, 'black', .3, .05, 0)), 1.16, 1.16, .96)
    [ball(q.uniform(-.09, .09), .13, .05, 'witch', .6 + q.uniform(-.06, .07)) for _ in range(9)]; [sub(At(x, .6, z), lambda: (lathe([(.13, 0), (.14, .16), (.05, .24), (.05, .34)], m, 18), lathe([(.055, .32), (.05, .42)], 'cream', 12))) for x, z, m in ((-.32, .12, 'green'), (.02, .05, 'red'), (.34, .1, 'purple'))]; Qon('right', lambda: Lmotif('mushroom', 'oak', 0, 0, .3, 0, .01), 1.16, 1.16, .96)
SPEC['oxblood'] = ('#7c1a20', '#280608', 0, .22, 3, .25, .02); STONES['heartblood'] = ('#30040a', '#7c0a18', '#c4142a', '#f03c40')
for _i, _h in enumerate(STONES['heartblood']): SPEC[f'heartblood#{_i}'] = (_h, _h, 0, .25, 1, 0, (.02, .05, .12, .2)[_i])
@Qcube('heart_casket')
def _():
    # x and y along the lid, z up. The lid is a puffed pillow, the sides bulge, the straps run over both
    N = 64; S = .86; H = heart2(N, S)[::-1]
    lid = lambda k: .06 + .3 * (1 - k ** 2.6) ** .6
    wall = [(.84, -.6), (.9, -.5), (.95, -.34), (.95, -.18), (.91, -.04)]
    def skin(rings, mat):
        v = [(x * k, y * k, z) for k, z in rings for x, y in H]; m = len(rings)
        mesh(v, [(i * N + j, i * N + (j + 1) % N, (i + 1) * N + (j + 1) % N, (i + 1) * N + j) for i in range(m - 1) for j in range(N)] + [tuple(range((m - 1) * N, m * N))], mat)
    def rim(k, z, r, mat): path([(x * k, y * k, z) for x, y in H + H[:1]], r, mat)
    def strap(j, r=.05):
        x, y = H[j % N]; path([(x * k, y * k, lid(k) + .01) for k in np.linspace(.34, 1, 10)], r, 'old gold'); path([(x * k * 1.01, y * k * 1.01, z) for k, z in wall[::-1]], r, 'old gold')
    def build():
        skin(wall, 'oxblood'); skin([(.93, -.06), (.93, .06)], 'black'); skin([(k, lid(k)) for k in (1, .985, .95, .9, .82, .72, .6, .46, .3)], 'oxblood')
        rim(.87, -.58, .075, 'old gold'); rim(.97, -.07, .045, 'old gold'); rim(1.0, .055, .065, 'gold')
        [strap(j) for j in (10, 22, 42, 54)]
        [ball(H[j][0] * .84, H[j][1] * .84, .11, 'old gold', -.68) for j in (10, 22, 42, 54, 32)]
        sub(At(0, -.09, lid(.45)) @ Matrix.Scale(.94, 4), lambda: (slab(heart2(40, .47), 'old gold', .12, .0, .03), slab(heart2(40, .39), 'black', .04, .06, 0), path([(x, y, .07) for x, y in heart2(40, .45) + heart2(40, .45)[:1]], .04, 'gold'), cutgem('heartblood', 0, 0, .47, .06, heart2(14))))
        # the lock hangs over the tip
        sub(At(0, -.97 * S - .03, -.12) @ Rot(90, 'X'), lambda: (slab([(-.17, .2), (.17, .2), (.19, -.04), (0, -.3), (-.19, -.04)], 'gold', .1, .02, .03), ball(0, .04, .055, 'black', .08, (1, 1, .4)), box(0, -.06, .045, .15, 'black', .04, .07, 0)))
    sub(Rot(-90, 'X'), build)
WEAR['l_cube_heart_casket'] = (64, 64, lambda f=_: sub(At(0, .06, 0) @ Rot(50, 'X') @ Rot(-16, 'Y'), f))      # seen from higher up than the others, or it doesn't look like a heart
@Qcube('porcelain_box')
def _():
    box(0, -.14, 1.14, .86, 'porcelain', 1.14, 0, .07); box(0, .36, 1.24, .2, 'porcelain', 1.24, 0, .09); box(0, .26, 1.2, .045, 'gold', 1.2, 0, .01); box(0, -.55, 1.2, .07, 'gold', 1.2, 0, .02); lathe([(.05, .44), (.05, .52)], 'gold', 16); ball(0, .58, .12, 'cobalt')
    flower = lambda x, y, s: do(lambda: (around(5, lambda: ball(0, .55, .32, 'cobalt', 0, (.8, 1.1, .2))), ball(0, 0, .22, 'gold', .04, (1, 1, .4))), x, y, s, 12, .01); vine = lambda: Qlines('cobalt', [(-.44, -.26), (-.2, -.06), (.08, -.2), (.26, .08), (.42, .26)], [(-.2, -.06), (-.3, .2)], r=.022, z=.0)
    [Qat(-.14, lambda: Qon(s, lambda: (vine(), flower(-.3, .22, .19), flower(.1, -.2, .22), flower(.32, .2, .15), [leaf(x, y, .06, .16, a, 'cobalt', 0) for x, y, a in ((-.4, -.22, 60), (-.05, -.08, 20), (.24, .02, -60), (.0, .2, 200))]), 1.14, .86, 1.14)) for s in ('front', 'right')]; Qon('top', lambda: [flower(.36 * math.cos(a), .36 * math.sin(a), .13) for a in np.linspace(.4, 6.683, 6)[:-1]], 1.24, .92, 1.24)
@Qcube('devil_box')
def _():      # do not shake hands with it
    box(0, -.06, 1.12, 1.0, 'liver', 1.0, 0, .04); Qat(-.06, lambda: Qon('front', lambda: ([slab([(s * .1, .02), (s * .46, .28), (s * .44, .04), (s * .2, -.08)], 'black', .05, .0, .01) for s in (-1, 1)], [path(bend([(s * .04, .1, .06), (s * .28, .3, .1), (s * .52, .42, .06)]), .07, 'demon', .04) for s in (-1, 1)], [slab([(s * .02, -.1), (s * .09, -.13), (s * .04, .02)], 'black', .04, 0, .0) for s in (-1, 1)], slab([(-.46, -.12), (-.2, -.22), (.2, -.22), (.46, -.12), (.32, -.42), (-.32, -.42)], 'ember', .04, .0, .01), [slab([(x - .055, -.2 + .1 * abs(x)), (x + .055, -.2 + .1 * abs(x)), (x, -.33 + .1 * abs(x))], 'tooth', .07, .02, .01) for x in np.linspace(-.33, .33, 6)], [slab([(x - .05, -.43), (x + .05, -.43), (x, -.31)], 'tooth', .07, .02, .01) for x in np.linspace(-.24, .24, 5)]), 1.12, 1.0, 1.0))
    both(lambda s: path(bend([(s * .44, .4, .2), (s * .66, .62, .2), (s * .6, .92, .28), (s * .44, 1.0, .34)]), .12, 'blackiron', .015)); Qat(-.06, lambda: Qon('right', lambda: Lmotif('pentagram', 'blackiron', 0, 0, .34, 0, .0), 1.12, 1.0, 1.0)); [rod((0, .42, z), (0, .62 - .05 * abs(i), z - .06), .07, 'blackiron', .01) for i, z in enumerate((.3, .08, -.14, -.36))]
    Qat(-.06, lambda: Qedges('blackiron', 1.12, 1.0, 1.0, t=.09, out=.02))
@Qcube('hollow_log')
def _():
    sub(At(0, -.12, 0), lambda: sub(Rot(-90, 'Z'), lambda: (lathe([(.01, -.72), (.5, -.72), (.54, -.4), (.5, 0), (.55, .4), (.52, .72)], 'bark', 30, z=0), lathe([(.52, .72), (.46, .735)], 'bark', 30), lathe([(.46, .73), (.01, .74)], 'birch', 30), [sub(At(0, .745, 0) @ Rot(90, 'X'), lambda: ring(0, 0, r, .016, 'wood')) for r in (.1, .2, .3, .4)], [lathe([(.57, y - .06), (.585, y), (.57, y + .06)], 'iron', 30) for y in (-.45, .45)])))
    box(0, -.02, 1.3, .035, 'black', .06, .52); box(0, -.06, .24, .3, 'gold', .09, .55, .04); ball(0, -.03, .045, 'black', .61, (1, 1, .3)); box(0, -.11, .035, .1, 'black', .03, .6, 0); path(bend([(-.2, .34, .1), (-.26, .6, .12), (-.14, .8, .1)]), .075, 'bark', .035); [leaf(x, y, .1, .26, a, 'leafy', .14) for x, y, a in ((-.15, .76, -40), (-.16, .78, 30), (-.26, .58, 70))]
    [ball(x, .36 - .3 * abs(z), .11, 'moss', z, (1.4, .6, 1)) for x, z in ((.12, .1), (.26, .22), (-.5, .2), (.6, 0))]; [sub(At(x, -.52, .5), lambda: (rod((0, -.12, 0), (0, .06, 0), .04, 'white'), ball(0, .08, .1, 'mushroom', 0, (1, .6, 1)))) for x in (-.66, -.16)]
@Qcube('clam_box')
def _():
    def half(m, up):
        n = 13
        for i in range(n):                                                 # ribs from the hinge over the hump to the rim
            a = math.radians(-80 + 160 * i / (n - 1)); path([(math.sin(a) * .86 * t, up * .36 * math.sin(math.pi * t ** .8) * (1 - .35 * abs(math.sin(a))), -.5 + 1.12 * math.cos(a) * t) for t in np.linspace(.02, 1, 12)], .05, m, .1)
    Qat(-.42, lambda: (half('shell', -1), ball(0, .02, .7, 'meat', .1, (1, .1, .72)), ball(.02, .16, .2, 'pearl', .24), shine(-.06, .26, .38, .6), sub(At(0, .1, -.5) @ Rot(-46, 'X') @ At(0, 0, .5), lambda: (half('shell', 1), ball(0, -.0, .68, 'rose#2', .1, (1, .06, .7)))))); [ball(x, y, .07, 'coral', z) for x, y, z in ((-.6, -.62, .3), (.58, -.6, .4), (.66, -.55, .28))]; path(bend([(.6, -.55, .2), (.8, -.3, .2), (.72, -.05, .16)]), .05, 'kelp', .02)
@Qcube('candle_shrine')
def _():
    box(0, -.32, 1.16, .74, 'darkstone', 1.0, 0, .04); box(0, .08, 1.28, .12, 'stone', 1.12, 0, .04); box(0, -.7, 1.28, .12, 'stone', 1.12, 0, .04); Qat(-.32, lambda: (Qon('front', lambda: (slab([(-.26, -.32), (.26, -.32), (.26, .08), (0, .28), (-.26, .08)], 'black', .04, .0, 0), skull('bone', 0, -.06, .4, .02)), 1.16, .74, 1.0), Qon('right', lambda: Lmotif('ankh', 'stone', 0, 0, .28, 0, .0), 1.16, .74, 1.0)))
    for x, z, h, r in ((-.4, .24, .34, .13), (-.1, .1, .56, .14), (.22, .3, .22, .13), (.42, -.04, .42, .12), (-.3, -.26, .5, .12), (.12, -.3, .3, .12)): sub(At(x, .13, z), lambda: (lathe([(r * 1.25, 0), (r, .06), (r, h), (r * .7, h - .03)], 'wax', 20), ball(0, h + .13, .075, 'flame2', 0, (.8, 1.7, .8)), ball(0, h + .09, .085, 'flame', -.02, (.8, 1.3, .7)), [path([(r * math.cos(a), h - .02, r * math.sin(a)), (r * 1.05 * math.cos(a), h - l, r * 1.05 * math.sin(a))], .03, 'wax', .04) for a, l in ((1.2, .16), (2.2, .1), (.3, .2))]))
    [(path([(x, .16, .55), (x, .1 - l, .59)], .055, 'wax'), ball(x, .1 - l, .065, 'wax', .59)) for x, l in ((-.46, .24), (-.34, .12), (.2, .2), (.32, .08))]
@Qcube('arrow_box')
def _():      # it has seen worse days than you
    box(0, -.06, 1.16, 1.0, 'crate', 1.1, 0, .02); Qat(-.06, lambda: (Qedges('oak', 1.16, 1.0, 1.1, t=.14), Qon('front', lambda: (path([(-.44, -.36, .02), (.44, .36, .02)], .07, 'oak'), Qlines('black', [(-.4, .28), (-.2, .1), (-.24, -.02)], r=.02)), 1.16, 1.0, 1.1), Qon('right', lambda: [box(x, 0, .02, .8, 'black', .03, .0, 0) for x in (-.18, .18)], 1.16, 1.0, 1.1)))
    def arrow(m): rod((0, 0, 0), (0, .62, 0), .028, 'birch'); [sub(At(0, .42, 0) @ Rot(a, 'Y'), lambda: slab([(0, .0), (.11, .08), (.11, .24), (0, .2)], m, .02, 0, .004)) for a in (0, 120, 240)]
    for x, y, z, rx, rz, m in ((-.3, .1, .52, 68, 12, 'feather'), (.12, -.2, .52, 60, -6, 'redcloth'), (.3, .2, .52, 76, -18, 'feather'), (-.2, .42, .1, 14, 20, 'redcloth'), (.16, .42, -.1, -4, -16, 'feather'), (.34, .42, .24, 20, -34, 'redcloth')): sub(At(x, y, z) @ Rot(rz, 'Z') @ Rot(rx, 'X'), lambda: arrow(m))
    sub(At(.56, .02, -.1) @ Rot(-62, 'Z') @ Rot(6, 'X'), lambda: arrow('feather'))
@Qcube('patchwork_box')
def _():
    q = random.Random(21); box(0, 0, 1.12, 1.12, 'hide', 1.12, 0, .14)
    seam = lambda pts: (path([(x, y, .015) for x, y in pts], .025, 'black'), [do(lambda: rod((-.07, 0, 0), (.07, 0, 0), .022, 'linen'), a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, 1, math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + 90 + q.uniform(-14, 14), .035) for a, b in zip(pts, pts[1:]) for t in np.linspace(.12, .88, max(2, int(math.hypot(b[0] - a[0], b[1] - a[1]) / .13)))])
    Qon('front', lambda: (slab([(-.5, .06), (.08, .1), (.02, .5), (-.5, .5)], 'redleather', .05, -.0, .01), slab([(.1, .04), (.5, .0), (.5, -.5), (.0, -.5)], 'darkleather', .05, 0, .01), seam([(-.52, .06), (.08, .08), (.02, .52)]), seam([(.08, .08), (.52, .0)]), seam([(.08, .08), (.0, -.52)]), disc(.13, 'bone', .06, -.24, .28, .04), [ball(-.24 + a, .28, .022, 'black', .08) for a in (-.04, .04)]), 1.12)
    Qon('right', lambda: (slab([(-.5, -.5), (-.05, -.5), (.1, .12), (-.5, .2)], 'greenleather', .05, 0, .01), slab([(.14, .14), (.5, .1), (.5, .5), (-.02, .5)], 'tan', .05, 0, .01), seam([(-.52, .2), (.1, .12), (-.05, -.52)]), seam([(.52, .1), (.12, .13), (-.02, .52)])), 1.12); Qon('top', lambda: (slab([(-.5, -.5), (.1, -.5), (.0, .5), (-.5, .5)], 'leather', .05, 0, .01), seam([(.1, -.52), (.04, 0), (.0, .52)]), seam([(.04, 0), (.52, .1)]), path([(.18, -.3, .0), (.2, -.3, .14), (.4, -.3, .14), (.42, -.3, 0)], .035, 'black')), 1.12)
@Qcube('ziggurat')
def _():
    for i, (w, y) in enumerate(((1.36, -.58), (1.06, -.3), (.76, -.02), (.46, .24))): box(0, y, w, .28, 'sandstone', w, 0, .02); box(0, y + .13, w + .06, .06, 'old gold', w + .06, 0, .01); [sub(At(0, y, 0), lambda: Qon(s, lambda: [box(x, -.02, .07, .13, ('turq', 'black')[i % 2], .02, .0, 0) for x in np.linspace(-w / 2 + .12, w / 2 - .12, 7 - 2 * i) if abs(x) > .16], w)) for s in ('front', 'right')]
    [(box(0, -.69 + k * .105, .22, .1, 'sand', .12, .72 - k * .05, .01), box(.72 - k * .05, -.69 + k * .105, .12, .1, 'sand', .22, 0, .01)) for k in range(10)]; box(0, .4, .3, .06, 'gold', .3, 0, .01); sub(At(0, .62, 0) @ Rot(20, 'Y'), lambda: (mesh([(0, .22, 0), (0, -.2, 0), (-.17, 0, .1), (.1, 0, .17), (.17, 0, -.1), (-.1, 0, -.17)], [(0, 2, 3), (1, 3, 2)], 'ruby#2', False), mesh([(0, .22, 0), (0, -.2, 0), (.1, 0, .17), (.17, 0, -.1)], [(0, 2, 3), (1, 3, 2)], 'ruby#1', False), mesh([(0, .22, 0), (0, -.2, 0), (-.17, 0, .1), (-.1, 0, -.17)], [(0, 3, 2), (1, 2, 3)], 'ruby#3', False)))
@Qcube('bottled_sea')
def _():      # there is weather in there
    box(0, -.12, 1.08, .88, 'blue slime', 1.08, 0, .02); Qedges('brass', 1.14, t=.09, knob='gold', r=.08); [path([(x, .33 + .05 * math.sin(x * 11 + z * 5), z) for x in np.linspace(-.5, .5, 14)], .06, 'white' if i % 2 == 0 else 'blue slime') for i, z in enumerate(np.linspace(-.46, .5, 7))]
    fish = lambda m, s: (ball(0, 0, .3, m, 0, (1.3, .75, .2)), slab([(.3, 0), (.6, .24), (.52, 0), (.6, -.24)], m, .06, 0, .01), ball(-.22, .06, .05, 'black', .06)); Qon('front', lambda: (do(lambda: fish('orange', 1), -.12, -.02, .56, 6, .0), do(lambda: fish('white', 1), .22, -.32, .36, -8, .0), [ball(x, y, r, 'white', 0, (1, 1, .3)) for x, y, r in ((-.4, .12, .035), (-.36, .2, .025), (.05, -.2, .025))], [path([(x, -.52, .0), (x + .05, -.38, .02), (x - .03, -.24, .0)], .035, 'kelp', .012) for x in (-.42, -.32, .4)]), 1.08); Qon('right', lambda: (do(lambda: fish('sunny', 1), .05, -.06, .5, 0, 0), [path([(x, -.52, .0), (x + .05, -.36, .02), (x - .03, -.18, .0)], .035, 'kelp', .012) for x in (-.3, .3, .38)]), 1.08)
    sub(At(.04, .5, .04) @ Rot(12, 'Y') @ Rot(-9, 'Z'), lambda: (slab([(-.32, .1), (.34, .14), (.22, -.1), (-.2, -.1)], 'darkwood', .2, 0, .04), rod((0, .05, 0), (0, .56, 0), .025, 'wood'), slab([(-.2, .16), (.22, .18), (.16, .5), (-.12, .48)], 'white cloth', .04, .03, .01), ball(0, .57, .03, 'gold')))
@Qcube('lacquer_box')
def _():
    for i, y in enumerate((-.46, -.1, .26)): box(0, y, 1.14, .33, 'lacquer' if i != 1 else 'black wood', 1.0, 0, .05); box(0, y - .165, 1.18, .035, 'gold', 1.04, 0, .01)
    box(0, .47, 1.22, .13, 'lacquer', 1.08, 0, .05); f = lambda x, y, s: do(lambda: (around(5, lambda: ball(0, .5, .34, 'gold', 0, (.9, 1, .2))), ball(0, 0, .16, 'red', .08)), x, y, s, 0, .01)
    Qat(0, lambda: Qon('front', lambda: (Qlines('gold', [(-.52, -.5), (-.3, -.3), (-.1, -.12), (.12, .06), (.4, .16)], [(-.3, -.3), (-.4, -.04)], [(.12, .06), (.1, .3)], [(-.1, -.12), (.2, -.2)], r=.028, z=.0), f(-.4, .02, .15), f(.08, .3, .15), f(.28, -.22, .17), f(.42, .16, .12)), 1.14, 1.1, 1.0)); Qon('right', lambda: do(lambda: swirl(.27, 2.0, 0, 0, .035, 'gold', .025), 0, -.1, 1, 0, 0), 1.14, 1.1, 1.0)
    Qflat(.55, lambda: (path([(-.62, 0, .0), (.62, 0, .0)], .045, 'gold cloth'), path([(0, -.55, .0), (0, .55, .0)], .045, 'gold cloth'), disc(.17, 'gold', .06, 0, 0, .05), cutgem('jet', 0, 0, .13, .07))); [path(bend([(s * .04, .58, .06), (s * .2, .6, .36), (s * .26, .4, .58), (s * .22, .1, .56)]), .035, 'gold cloth') for s in (-1, 1)]
@Qcube('doorway_cube')
def _():      # the doors do not lead into the cube
    box(0, 0, 1.18, 1.18, 'slate', 1.18, 0, .04); q = random.Random(17); door = [(-.24, -.48), (.24, -.48), (.24, .1)] + [(.24 * math.cos(a), .1 + .24 * math.sin(a)) for a in np.linspace(.3, 2.84, 7)] + [(-.24, .1)]
    for s in ('front', 'right'): Qon(s, lambda: (slab(door, 'door glow', .03, .0, 0), [box(e * .31, y, .16, .17, 'stone', .13, .01, .03) for e in (-1, 1) for y in (-.4, -.21, -.02)], [do(lambda: box(0, .33, .17, .16, 'stone', .13, .01, .03), 0, .1, 1, a) for a in (-72, -36, 0, 36, 72)], [box(0, -.55 + .06 * k, .5 - .06 * k, .07, 'stone', .3 - .1 * k, .06, .01) for k in range(2)], [box(x, y, .2, .1, 'granite', .04, .0, .02) for x, y in ((-.44, .48), (.42, .44), (-.47, -.1))]), 1.18)
    Qon('top', lambda: (slab(ngon(24, .34), 'door glow', .03, 0, 0), around(10, lambda: box(0, .4, .2, .15, 'stone', .12, .01, .03)), do(lambda: swirl(.28, 2, 0, 0, .025, 'white', .015), 0, 0, 1, 0, .01)), 1.18); [ball(x, y, .1, 'moss', z, (1, .8, 1)) for x, y, z in ((-.5, .56, .52), (-.38, .58, .56), (.56, .55, .3), (.57, -.5, -.4))]
