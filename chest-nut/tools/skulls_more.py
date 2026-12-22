# The skull items ("-- wear_skull"): no two with the same outline or pose, many of them set with gems, and the animals. Helpers start with K.
# Run by render.py after library.py, whose stones it uses. Eyes always stay empty and black, gems go on foreheads, crowns, cheeks and teeth.
Kskull = kind('skull')
for _k in [k for k in LOOT if k.startswith('l_skull_') and k[8:] in ('bone', 'old', 'blood', 'gold', 'silver', 'bronze', 'black_iron', 'obsidian', 'crystal', 'jade', 'mossy_stone')]: del LOOT[_k]      # the same skull in eleven colors
for _k, _v in {'char': ('#4a4248', '#141014', 0, .8, 5, .6, 0), 'pale': ('#f0ece4', '#a89c94', 0, .45, 4, .2, 0), 'rose red': ('#c02838', '#5c0c18', 0, .5, 5, .3, .03), 'horn dark': ('#a08470', '#54403a', 0, .5, 5, .5, 0), 'moss': ('#6c8c3c', '#2c4418', 0, 1, 8, .7, 0),
               'demon bone': ('#b04438', '#4c100e', 0, .4, 5, .4, 0), 'yellow bone': ('#d8b878', '#7c5a30', 0, .55, 4, .4, 0), 'gray bone': ('#b0aaa4', '#5c5450', 0, .6, 4, .4, 0), 'dark bone': ('#8c7058', '#3c2a20', 0, .6, 4, .5, 0)}.items(): SPEC.setdefault(_k, _v)
def Kit(name): return lambda f: (Kskull(name, f), f)[1]
def Kpose(f, roll=0, sx=1, sy=1, x=0, y=0): sub(At(x, y, 0) @ Rot(roll, 'Z') @ Matrix.Diagonal((sx, sy, 1, 1)), f)
def Kset(col, x, y, s, z=.75, mat='gold', out=None): ball(x, y, s * 1.32, mat, z - .06, (1, 1, .3)); cutgem(col, x, y, s, z, out)      # a stone in a metal setting
def Kcrack(*pts, r=.028, z=.72): path([(x, y, z) for x, y in pts], r, 'black', r * .5)
def Khole(x, y, rx, ry, z=.6, rot=0): ball(0, 0, 1, 'black').matrix_basis = At(x, y, z) @ Rot(rot, 'Z') @ Matrix.Diagonal((rx, ry, .12, 1))
def Kband(y, w, mat, h=.1, sag=.1, z=.62): path(bend([(-w, y + sag, .1), (-w * .6, y + .02, z * .8), (0, y, z), (w * .6, y + .02, z * .8), (w, y + sag, .1)]), h / 2, mat)
def Kfang(x, y, L, r=.05, mat='pale', z=.6, dx=0): path([(x, y, z), (x + dx * .4, y - L * .5, z), (x + dx, y - L, z)], r, mat, .012)

# ------------------------------------------------------------------ people
@Kit('cracked')
def _(): Kpose(lambda: skull('bone', 0, .04, .95, turn=-14, gape=5), 8); Kcrack((.1, .92), (.02, .7), (.16, .58), (.06, .4), (.12, .28)); Kcrack((.16, .58), (.34, .5), (.4, .36)); Khole(-.3, .62, .13, .1, .66, 20)
@Kit('old')
def _(): Kpose(lambda: skull('yellow bone', 0, .1, .98, turn=-42, nod=16, jaw=False), -10); Kcrack((-.2, .8), (-.06, .62), (-.16, .46))
@Kit('blood')
def _():
    skull('bone', 0, .1, .88, nod=12, gape=8); relief(lambda X, Y: ell(X, Y, 0, .52, .62, .42, .66), 'bloodbone', -.7, .7, .05, 1)
    [path([(x, .4, .62), (x * 1.02, .1 - l * .4, .66), (x, .1 - l, .62)], .06, 'bloodbone', .045) for x, l in ((-.5, .3), (-.04, .1), (.12, .75), (.52, .55))]; ball(.12, -.86, .07, 'bloodbone', .5, (1, 1.4, 1))
@Kit('gold')
def _(): skull('gold', 0, .0, .95, gape=6); Kset('ruby', 0, .46, .2, .74, 'bronze', heart2(12)); both(lambda s: cutgem('ruby', s * .44, -.3, .085, .66))
@Kit('silver')
def _():
    Kpose(lambda: skull('steel', 0, .02, .95, turn=30, nod=2), 6); path(bend([(-.42, .5, .62), (-.2, .34, .72), (.1, .36, .76), (.34, .5, .7)]), .03, 'gold'); Kset('sapphire', .1, .52, .16, .8, 'steel', [(0, .95), (.6, .1), (.45, -.6), (0, -.85), (-.45, -.6), (-.6, .1)])
@Kit('bronze')
def _():
    skull('bronze', 0, -.02, .92); box(0, .5, .09, .8, 'copper', .1, .62, .02); Kband(.3, .66, 'copper', .11, .04, .7); [ball(x, y, .045, 'gold', .74) for x, y in ((0, .82), (0, .56), (-.34, .33), (.34, .33), (-.56, .35), (.56, .35))]
@Kit('black_iron')
def _():
    skull('gunmetal', 0, -.16, .8); [rod((x * .8, .34 + .24 * (1 - abs(x)), .2), (x * 1.5, .7 + .28 * (1 - abs(x)), .2), .085, 'iron', .012) for x in (-.62, -.32, 0, .32, .62)]; Kband(.2, .6, 'iron', .12, .06, .62)
@Kit('amethyst_crown')
def _(): skull('gunmetal', 0, -.22, .78); [crystal('amethyst', x, y, r, h, a, z) for x, y, r, h, a, z in ((0, .42, .16, .5, 0, .3), (-.28, .36, .13, .42, 24, .3), (.28, .36, .13, .42, -24, .3), (-.5, .2, .1, .32, 52, .2), (.5, .2, .1, .32, -52, .2), (.13, .28, .1, .24, -8, .5), (-.14, .26, .1, .22, 12, .5))]
@Kit('crystal')
def _(): Kpose(lambda: skull('crystal', 0, .02, .95, turn=24, gape=4), -8); [crystal('aqua', x, y, r, h, a, .6) for x, y, r, h, a in ((-.3, .62, .1, .3, 30), (-.12, .74, .11, .34, 8), (-.5, .42, .08, .24, 56))]
@Kit('jade')
def _():
    Kpose(lambda: skull('jade', 0, 0, .95), 0, .82, 1.0); Kband(.4, .56, 'gold', .13, .05, .7); [cutgem('citrine' if i % 2 else 'ruby', x, .41 + .1 * x * x, .08, .8) for i, x in enumerate((-.34, 0, .34))]; both(lambda s: (disc(.2, 'gold', .1, s * .68, -.12, .3), disc(.1, 'turq', .12, s * .68, -.12, .34)))
@Kit('mossy_stone')
def _():
    Kpose(lambda: skull('mossy', 0, -.04, .92, turn=-22), -7); [ball(x, y, r, 'moss', z, (1.3, .8, .7), .5) for x, y, r, z in ((-.34, .62, .24, .4), (.1, .76, .2, .3), (-.56, .3, .15, .4), (.42, -.5, .13, .5))]
    for x, y, r in ((.34, .66, .17), (.56, .42, .12)): rod((x - .04, y - .2, .5), (x, y, .55), .045, 'pale'); ball(x, y, r, 'mushroom', .55, (1, .62, 1))
@Kit('painted')
def _():      # for the day of the dead
    skull('pale', 0, .02, .96); [[ball(s * .27 + .27 * math.cos(a), .02 + .25 * math.sin(a), .055, ('rose red', 'turq')[i % 2], .62) for i, a in enumerate(np.linspace(0, 2 * math.pi, 10, endpoint=False))] for s in (-1, 1)]
    [ball(.13 * math.cos(a), .56 + .13 * math.sin(a), .085, 'rose red', .7) for a in np.linspace(.3, 6.58, 5, endpoint=False)]; ball(0, .56, .07, 'gold', .8); both(lambda s: path(bend([(s * .3, .5, .66), (s * .46, .6, .55), (s * .52, .44, .55)]), .028, 'blue'))
@Kit('turquoise_mosaic')
def _():
    skull('turq', 0, .02, .95); [Kband(y, w, 'ink', .13, .02, z) for y, w, z in ((.4, .62, .72), (-.3, .5, .72))]; q = random.Random(4); [box(q.uniform(-.45, .45), q.choice((.56, .66, .2, .76)), .1, .08, q.choice(('jade', 'coal', 'pale')), .05, .7, .0, q.uniform(-20, 20)) for _ in range(9)]; both(lambda s: cutgem('fireopal', s * .46, .05, .08, .7))
@Kit('gold_plated')
def _():
    Kpose(lambda: skull('oldbone', 0, .02, .95, turn=14, gape=7), -5); relief(lambda X, Y: np.where(X > .08 + .06 * np.sin(Y * 14), ell(X, Y, 0, .4, .72, .57, .92), -1), 'gold', -.1, .8, .22, .98); [ball(x, y, .035, 'bronze', .9) for x, y in ((.2, .82), (.2, .56), (.24, .32), (.46, .3), (.58, .46))]; box(.1, -.42, .09, .13, 'gold', .06, .72, .01)
@Kit('pirate')
def _():
    skull('oldbone', 0, -.12, .86, turn=10); relief(lambda X, Y: np.where(Y > .16 + .1 * X, ell(X, Y, 0, .28, .68, .6, .74), -1), 'redcloth', -.75, .75, .05, .95); [ball(x, y, .05, 'pale', .76 - .3 * abs(x), (1, 1, .4)) for x, y in ((-.3, .5), (.04, .66), (.32, .5), (-.08, .36), (-.44, .28))]
    path([(.6, .3, .2), (.8, .14, .2), (.74, -.1, .2)], .09, 'redcloth', .04); path([(.6, .3, .2), (.9, .34, .2)], .08, 'redcloth', .04); ring(-.64, -.3, .12, .04, 'gold', .3); box(-.06, -.5, .1, .12, 'gold', .06, .68, .01)
@Kit('pharaoh')
def _():
    both(lambda s: slab([(0, .92), (s * .5, .84), (s * .74, .4), (s * .9, -.7), (s * .5, -.78), (s * .46, .1)], 'gold', .2, -.1, .04)); both(lambda s: [path([(s * (.5 + i * .02), y, .1), (s * (.76 + i * .04), y - .06, .06)], .045, 'lapis') for i, y in enumerate((.2, 0, -.2, -.4, -.6))])
    skull('oldbone', 0, -.12, .78, .05); relief(lambda X, Y: np.where(Y > .24, ell(X, Y, 0, .2, .62, .7, .8), -1), 'gold', -.65, .65, .2, .95); [path([(x, .3, .74), (x * .8, .62, .7), (x * .5, .86, .45)], .04, 'lapis') for x in (-.4, -.2, .2, .4)]; Kset('ruby', 0, .42, .12, .92)
@Kit('rose_crown')
def _():
    skull('bone', 0, -.16, .84, gape=4)
    for x, y, r in ((-.52, .34, .19), (-.2, .5, .22), (.2, .5, .22), (.52, .34, .19)): ball(x, y, r, 'rose red', .5, (1, .9, .8), .25); path([(x + r * .55 * math.cos(t) * (1 - t / 9), y + r * .5 * math.sin(t) * (1 - t / 9), .5 + r * .85) for t in np.linspace(0, 7, 14)], .022, 'flesh')
    [slab([(x, y), (x + dx * .6 - dy * .3, y + dy * .6 + dx * .3), (x + dx, y + dy), (x + dx * .6 + dy * .3, y + dy * .6 - dx * .3)], 'herb', .05, .45, .01) for x, y, dx, dy in ((0, .6, 0, .32), (-.4, .55, -.2, .26), (.4, .55, .2, .26), (-.64, .26, -.24, -.08), (.64, .26, .24, -.08))]
@Kit('serpent')
def _():
    skull('gray bone', 0, .08, .84); path(bend([(-.7, -.8, .3), (-.1, -.82, .7), (.6, -.62, .6), (.74, -.2, .2), (.5, .2, -.3)]), .11, 'snake'); path(bend([(-.6, .1, -.2), (-.62, .5, .3), (-.2, .56, .78), (.24, .4, .84), (.42, .62, .8)]), .1, 'snake'); ball(.46, .7, .15, 'snake', .85, (.8, 1.2, .7)); path([(.5, .84, .85), (.54, .96, .85)], .025, 'red')
@Kit('nailed')
def _():
    Kpose(lambda: skull('oldbone', 0, -.12, .86, turn=-10, gape=16), 5)
    for x, y, a in ((-.5, .5, 42), (-.2, .66, 16), (.12, .7, -8), (.44, .54, -36), (.6, .2, -72)): dx, dy = -math.sin(math.radians(a)), math.cos(math.radians(a)); rod((x - dx * .15, y - dy * .15, .35), (x + dx * .22, y + dy * .22, .35), .04, 'iron'); sub(At(x + dx * .24, y + dy * .24, .35) @ Rot(a, 'Z'), lambda: box(0, 0, .2, .07, 'iron', .2, 0, .01))
@Kit('frozen')
def _():
    # the ice grows out of the bone, the sockets and the mouth: root (inside the head), direction, thickness, length
    def grow(p, d, r, l): sub(At(*p) @ Vector((0, 1, 0)).rotation_difference(Vector(d)).to_matrix().to_4x4(), lambda: crystal('icy', 0, l / 2, r, l / 2))
    def ice():
        skull('bone', 0, 0, 1, gape=16, bold=True)
        for p, d, r, l in (((.08, .7, 0), (.12, 1, .1), .17, .72), ((-.26, .62, 0), (-.42, 1, .1), .14, .6), ((.4, .52, 0), (.8, 1, 0), .15, .62), ((-.45, .4, 0), (-1, .55, 0), .12, .54), ((.4, -.1, -.1), (1, -.25, 0), .13, .6),
                           ((-.3, -.05, .35), (-.75, -.5, 1), .095, .85), ((.3, -.03, .35), (.75, .55, 1), .095, .85),      # out of the lower and the upper half of a socket, the rest stays black
                           ((.02, -.55, .35), (.08, -1, .8), .11, .85), ((-.17, -.55, .35), (-.5, -1, .8), .08, .65), ((.19, -.55, .3), (.55, -1, .8), .085, .7)): grow(p, d, r, l)
    sub(Matrix.Scale(.8, 4) @ Rot(8, 'Y'), ice)
@Kit('burning')
def _():
    [path(bend([(x, y, -.3), (x * 1.2 + .06, y + h * .5, -.3), (x * 1.05 - .08, y + h, -.3)]), r, m, .02) for x, y, h, r, m in ((-.55, -.2, .9, .2, 'flame'), (-.26, .1, .82, .24, 'flame'), (.08, .2, .78, .24, 'flame'), (.38, .1, .74, .22, 'flame'), (.6, -.2, .8, .18, 'flame'), (-.36, .2, .5, .15, 'flame2'), (0, .3, .5, .16, 'flame2'), (.34, .2, .42, .14, 'flame2'))]; skull('char', 0, -.22, .78, gape=14)
@Kit('vampire')
def _(): Kpose(lambda: skull('pale', 0, .08, .92, turn=-26, nod=-2, gape=20), 6, .94); both(lambda s: Kfang(-.13 + s * .15, -.3, .3, .055, 'white', .85)); path([(-.3, -.56, .86), (-.3, -.76, .8)], .04, 'bloodbone', .02)
@Kit('demon')
def _(): skull('demon bone', 0, -.2, .78, gape=10); both(lambda s: (path(bend([(s * .36, .2, .3), (s * .72, .34, .3), (s * .8, .66, .25), (s * .56, .94, .2)]), .13, 'horn dark', .015), path(bend([(s * .16, .38, .5), (s * .24, .6, .55), (s * .2, .82, .5)]), .08, 'horn dark', .012), Kfang(s * .15, -.46, .2, .05, 'pale', .7))); cutgem('fireopal', 0, .22, .13, .78)
@Kit('long_head')
def _(): sub(At(0, .2, 0) @ Rot(-30, 'Z'), lambda: ball(0, .26, .5, 'dark bone', 0, (.86, 1.15, .8))); Kpose(lambda: skull('dark bone', 0, -.26, .76, nod=10), -8); Kcrack((.3, .7), (.16, .5), (.24, .3))
@Kit('two_faced')
def _(): Kpose(lambda: skull('oldbone', 0, 0, .74, .0, turn=-32), 10, 1, 1, -.34, -.02); Kpose(lambda: skull('gray bone', 0, 0, .74, .12, turn=32), -10, 1, 1, .34, -.02); Kcrack((0, .6), (.05, .4), (-.03, .24), z=.9)
@Kit('cyclops')
def _():
    z = lambda X, Y: smax(ell(X, Y, 0, .3, .72, .64, .6), ell(np.abs(X), Y, .4, -.12, .28, .26, .5), cap(X, Y, 0, -.2, 0, -.7, .46, .36, .5), k=.05) - .1 * dent(np.abs(X), Y, .62, -.38, .14, .2)
    relief(z, 'yellow bone', -1, 1, -1, 1); ring(0, .14, .31, .08, 'yellow bone', .55); Khole(0, .14, .28, .28, .62); both(lambda s: Khole(s * .07, -.28, .05, .1, .56, s * -14)); Khole(0, -.62, .34, .05, .52); [box(x, y, .11, .15, 'bone', .08, .56, .02) for x in (-.26, -.13, 0, .13, .26) for y in (-.53, -.72)]; both(lambda s: Kfang(s * .34, -.86, -.34, .07))
# ------------------------------------------------------------------ jeweled
@Kit('saint')
def _():      # out of a crypt, dressed for the occasion
    [rod((.66 * math.cos(a), .06 + .66 * math.sin(a), -.35), (.97 * math.cos(a), .03 + .92 * math.sin(a), -.35), .06, 'gold', .015) for a in np.linspace(-.3, math.pi + .3, 13)]; skull('oldbone', 0, -.1, .84); Kband(.34, .6, 'gold', .13, .05, .66); Kset('emerald', 0, .42, .15, .84)
    both(lambda s: (cutgem('ruby', s * .34, .4, .09, .72), [ball(s * x, y, .05, 'pearl', .7) for x, y in ((.56, -.2), (.5, -.34), (.42, -.47))]))
@Kit('diamond')
def _():
    skull('steel', 0, 0, .95); [cutgem('diamond', x, y, .1, .7) for x, y in ((-.48, .5), (-.3, .68), (-.08, .78), (.16, .78), (.38, .66), (.52, .46), (-.32, .44), (.32, .42), (-.56, .28), (.58, .24), (-.5, -.28), (.5, -.28), (-.36, -.46), (.36, -.46))]; cutgem('rose', 0, .48, .2, .76, [(0, .95), (.6, .1), (.45, -.6), (0, -.85), (-.45, -.6), (-.6, .1)])
@Kit('third_eye')
def _(): Kpose(lambda: skull('gray bone', 0, -.06, .9, nod=10), 0, 1.04, .98); ring(0, .42, .24, .055, 'gold', .74, sy=.72); cutgem('amethyst', 0, .42, .2, .74, ngon(10, 1.0, .74)); [ball(x, y, .045, 'gold', .74) for x, y in ((-.36, .42), (.36, .42), (0, .68), (0, .19))]
@Kit('emerald_teeth')
def _():
    skull('dark bone', 0, .14, .9, gape=18); skullteeth = [(x, y) for x in (-.24, -.08, .08, .24) for y in (-.34, -.64)]; [cutgem('emerald', x, y, .1, .74, [(-.62, -.8), (.62, -.8), (.62, .8), (-.62, .8)]) for x, y in skullteeth]; cutgem('emerald', 0, .6, .15, .72)
@Kit('queen')
def _():
    skull('pale', 0, -.18, .8, turn=-12); Kband(.24, .56, 'steel', .09, .1, .66); [path([(x, .28, .66 - abs(x) * .5), (x * 1.08, .28 + h, .5 - abs(x) * .5)], .045, 'steel', .02) for x, h in ((-.44, .34), (-.23, .46), (0, .6), (.23, .46), (.44, .34))]
    [cutgem('sapphire' if i % 2 else 'aqua', x * 1.08, .3 + h, r, .66) for i, (x, h, r) in enumerate(((-.44, .34, .08), (-.23, .46, .09), (0, .56, .13), (.23, .46, .09), (.44, .34, .08)))]; both(lambda s: (rod((s * .54, -.3, .2), (s * .56, -.5, .2), .02, 'steel'), cutgem('sapphire', s * .56, -.6, .1, .3)))
@Kit('sun')
def _():
    [slab([(math.cos(a - .15) * .55, math.sin(a - .15) * .55), (math.cos(a) * (.98 if i % 2 else .8), math.sin(a) * (.98 if i % 2 else .8)), (math.cos(a + .15) * .55, math.sin(a + .15) * .55)], 'gold' if i % 2 else 'bronze', .1, -.3, .02) for i, a in enumerate(np.linspace(0, 2 * math.pi, 16, endpoint=False))]; disc(.62, 'bronze', .1, 0, 0, -.25); skull('gold', 0, .0, .62, .1); cutgem('topaz', 0, .32, .13, .66)
@Kit('geode')
def _():      # stone outside, something better inside
    Kpose(lambda: skull('rock', 0, 0, .94, turn=-16), 6); Khole(.24, .52, .32, .27, .64, -20); q = random.Random(6); [crystal('spinel' if i % 3 else 'amethyst', .24 + .22 * math.cos(i * 2.4) * math.sqrt(i / 11), .5 + .18 * math.sin(i * 2.4) * math.sqrt(i / 11), .075, .16, q.uniform(-40, 40), .8) for i in range(11)]
@Kit('jeweled_dagger')
def _():
    Kpose(lambda: skull('bone', 0, 0, .8, turn=18, gape=9), 0, 1, 1, 0, -.18); sub(At(.18, .36, .5) @ Rot(-24, 'Z'), lambda: (box(0, -.06, .12, .3, 'steel', .06, 0, .01), box(0, .12, .46, .1, 'gold', .14, .04, .03), rod((0, .14, .04), (0, .44, .04), .065, 'redleather'), ball(0, .5, .1, 'gold', .04), cutgem('emerald', 0, .5, .075, .14), cutgem('ruby', 0, .12, .07, .14)))
@Kit('opal_mask')
def _():
    skull('oldbone', 0, -.02, .94, jaw=False); relief(lambda X, Y: np.where((Y > -.32) & (Y < .4) & (((np.abs(X) - .27) / .23) ** 2 + ((Y - .0) / .21) ** 2 > 1), ell(X, Y, 0, .05, .7, .46, .78), -1), 'gold', -.75, .75, -.4, .5); [cutgem(c, x, y, .085, .84) for c, x, y in (('fireopal', 0, .27), ('teal', -.3, .3), ('teal', .3, .3), ('teal', -.56, .1), ('teal', .56, .1))]
# ------------------------------------------------------------------ animals
def Kbeast(mat, w=.42, y=.3, h=.4, sw=.2, end=-.78, ex=.36, ey=.18, er=.13, nose=.1, brow=.2, teeth=True):      # a long face from the front: brain case, snout, brows
    relief(lambda X, Y: smax(ell(X, Y, 0, y, w, h, .5), cap(X, Y, 0, y - .1, 0, end + sw, w * .78, sw, .46), ell(np.abs(X), Y, ex, ey, brow, brow * .95, .46), k=.05) - .05 * np.exp(-(X / .035) ** 2) * (Y < ey), mat, -1, 1, -1, 1, 90, rough=.04)
    both(lambda s: (Khole(s * ex, ey, er, er * 1.05, .5, s * -20), Khole(s * nose * .8, end + sw * 1.25, nose * .55, nose * 1.3, .47, s * -16)))
@Kit('steer')
def _(): both(lambda s: path(bend([(s * .3, .52, 0), (s * .66, .5, 0), (s * .92, .66, .05), (s * .9, .94, .1)]), .13, 'horn dark', .015)); Kbeast('bone', .46, .3, .38, .3, -.94, .42, .16, .15, .15, .22); Kcrack((0, .6), (.05, .4), (-.02, .24), z=.56)
@Kit('jeweled_steer')
def _():
    both(lambda s: (path(bend([(s * .3, .4, 0), (s * .74, .42, 0), (s * .9, .16, .05), (s * .82, -.12, .1)]), .14, 'gold', .02))); Kbeast('gray bone', .46, .3, .4, .3, -.92, .42, .14, .15, .15, .22); Kset('teal', 0, .42, .18, .62); [cutgem('ruby', 0, y, .07, .56) for y in (.12, -.08, -.26)]
@Kit('stag')
def _():
    both(lambda s: (path(bend([(s * .16, .3, 0), (s * .4, .46, 0), (s * .66, .62, 0), (s * .7, .94, 0)]), .065, 'horn dark', .02), [path([(s * x, y, .02), (s * (x + dx), y + dy, .04)], .05, 'horn dark', .012) for x, y, dx, dy in ((.3, .4, -.06, .32), (.5, .52, -.06, .4), (.64, .6, .28, .06), (.7, .76, .2, .16))])); Kbeast('bone', .38, .1, .34, .22, -.95, .34, .0, .13, .11, .2)
@Kit('goat')
def _(): both(lambda s: path(bend([(s * .16, .36, .2), (s * .3, .7, .1), (s * .6, .84, .0), (s * .88, .62, -.1), (s * .92, .34, -.1)]), .13, 'horn dark', .02)); Kbeast('oldbone', .42, .18, .36, .23, -.94, .38, .06, .14, .12, .21); cutgem('ruby', 0, .32, .13, .6, [(0, .95), (.62, 0), (0, -.95), (-.62, 0)])
@Kit('unicorn')
def _(): path([(0, .3, .5), (.02, .62, .5), (.04, .97, .5)], .1, 'gold', .015); [path([(-.09 + i * .012, .42 + i * .13, .58), (.1 - i * .008, .48 + i * .13, .58)], .022, 'bronze') for i in range(4)]; Kbeast('pale', .42, .1, .38, .29, -.95, .38, .02, .14, .14, .21)
@Kit('wolf')
def _():
    Kbeast('oldbone', .46, .36, .42, .24, -.62, .4, .2, .15, .13, .24); both(lambda s: (path([(s * .3, .56, .1), (s * .42, .84, .1)], .13, 'oldbone', .03), Kfang(s * .19, -.5, .42, .065, 'pale', .5), Kfang(s * .33, -.3, .2, .045, 'pale', .4))); [Kfang(x, -.6, .14, .035, 'pale', .5) for x in (-.07, .07)]
@Kit('saber_tooth')
def _(): Kbeast('yellow bone', .54, .38, .42, .32, -.42, .42, .22, .16, .13, .26); both(lambda s: path(bend([(s * .24, -.24, .5), (s * .28, -.62, .56), (s * .18, -.96, .56)]), .1, 'pale', .012)); [Kfang(x, -.36, .13, .04, 'pale', .5) for x in (-.09, 0, .09)]
@Kit('cat')
def _(): Kbeast('bone', .56, .26, .54, .3, -.52, .34, .1, .22, .09, .3); both(lambda s: Kfang(s * .17, -.42, .32, .05, 'pale', .5)); [Kfang(x, -.48, .1, .03, 'pale', .5) for x in (-.05, .05)]
def Kside(mat, z, eye, r, zz=.55, s=(1, 1)): relief(z, mat, -1, 1, -1, 1, 90, rough=.04); ring(*eye, r, .05, mat, zz - .08, sy=s[1]); Khole(*eye, r, r * s[1], zz)
@Kit('raven')
def _():
    relief(lambda X, Y: smax(cap(X, Y, -.1, .08, .88, -.2, .3, .035, .4), k=.05), 'gunmetal', -.3, 1, -1, 1, 90); relief(lambda X, Y: cap(X, Y, -.2, -.36, .72, -.46, .1, .025, .2), 'gunmetal', -.5, 1, -1, .2, 90)
    Kside('bone', lambda X, Y: smax(ell(X, Y, -.42, .2, .52, .5, .5), cap(X, Y, -.4, -.1, -.1, -.3, .2, .12, .35), k=.05), (-.16, .16), .19); Khole(.24, .06, .11, .035, .5, -14)
@Kit('jeweled_raven')
def _():
    relief(lambda X, Y: cap(-X, Y, -.1, .08, .88, -.2, .3, .035, .4), 'gold', -1, .3, -1, 1, 90); Kside('char', lambda X, Y: ell(X, Y, .42, .16, .52, .52, .5), (.16, .14), .18); Kset('sapphire', .56, .4, .14, .62); Khole(-.24, .06, .11, .035, .5, 14); both(lambda s: ball(.56 + s * .2, .36, .04, 'gold', .6))
@Kit('dragon')
def _():
    [path(bend([(-.4, .3 + i * .1, .1 - i * .2), (-.7, .56 + i * .16, 0), (-.96, .56 + i * .3, 0)]), .11, 'horn dark', .015) for i in (0, 1)]; relief(lambda X, Y: cap(X, Y, -.5, -.3, .7, -.62, .16, .09, .3), 'dark bone', -1, 1, -1, 1, 90)
    Kside('dark bone', lambda X, Y: smax(ell(X, Y, -.36, .16, .44, .38, .5), cap(X, Y, -.2, .1, .76, -.06, .28, .15, .42), ell(X, Y, .78, .0, .16, .18, .4), k=.05), (-.22, .18), .13); Khole(.76, .04, .06, .04, .5); [Kfang(x, -.12 - .06 * x, .2, .045, 'pale', .45) for x in (.0, .18, .36, .54, .74)]; [Kfang(x, -.52 - .14 * x, -.16, .04, 'pale', .4) for x in (.1, .28, .46, .64)]
@Kit('snake')
def _():
    relief(lambda X, Y: smax(ell(X, Y, 0, .44, .5, .4, .5), cap(X, Y, 0, .4, 0, .0, .44, .28, .45), k=.05), 'oldbone', -1, 1, -1, 1, 90); Khole(0, -.2, .27, .3, .2); both(lambda s: (Khole(s * .3, .32, .13, .16, .52, s * 24), Khole(s * .08, .04, .04, .07, .5), path(bend([(s * .2, -.04, .5), (s * .27, -.32, .55), (s * .18, -.64, .5)]), .065, 'pale', .012), path(bend([(s * .44, .16, .1), (s * .44, -.4, .15), (s * .16, -.88, .2)]), .075, 'oldbone', .06)))
@Kit('fish')
def _():
    Kside('gray bone', lambda X, Y: smax(ell(X, Y, -.06, .12, .74, .52, .45), cap(X, Y, .3, .1, .82, .0, .34, .1, .4), k=.05), (.16, .22), .17); path(bend([(-.4, -.28, .2), (.2, -.62, .3), (.84, -.32, .3)]), .1, 'gray bone', .05); [Kfang(x, -.02 - .1 * (1 - x), .2, .035, 'pale', .5) for x in (.34, .5, .66, .8)]; [Kfang(x, -.46 + .1 * x, -.16, .03, 'pale', .45) for x in (.3, .46, .62)]; Kcrack((-.24, .5), (-.34, .2), (-.26, -.16), r=.05, z=.5)
@Kit('bat')
def _(): both(lambda s: slab([(s * .2, .4), (s * .34, .94), (s * .84, .72), (s * .6, .2)], 'dark bone', .08, 0, .03)); Kbeast('oldbone', .54, .16, .5, .32, -.5, .28, .08, .18, .08, .26); Khole(0, -.52, .24, .13, .5); both(lambda s: Kfang(s * .15, -.42, .26, .045, 'pale', .6))

# ------------------------------------------------------------------ no two heads alike
# All the people come out of one sculpt (skull.py). In here each gets its own head shape, crooked jaw, missing teeth,
# cracks and holes, and the finished item is tilted a little. What KFLAW doesn't say is rolled from the item's name, so it stays put.
#   tilt: degrees nodding, looking aside, leaning   shape: how tall, how wide on top, how wide and how long the jaw, how far it leans over
#   jaw: shift, twist, gape (None: lost it)   out: teeth knocked out, 'u' above or 'l' below, 0 to 7 from left to right
#   cracks: c down from the crown, l/r out of an eye socket, k/m across a cheek, b along the brow   bite: (x, y, size) broken out of the head
from mathutils.bvhtree import BVHTree
KFLAW = {
    'cracked': dict(tilt=(4, 4, 9), jaw=(.08, 9, 6), out='u2 u3 l5', cracks='cl', bite=(.42, .72, .24)), 'old': dict(tilt=(0, 0, -6), out='u1 u4 u5', cracks='r', shape=(1.0, 1.05, .9, 1, 0)),
    'blood': dict(tilt=(-4, 12, -9), jaw=(-.08, -9, 8), out='u5 u6 l3', cracks='m'), 'gold': dict(tilt=(4, -12, 6), jaw=(.03, 4, 2), out='l2', cracks='m'),
    'silver': dict(tilt=(0, 0, 3), jaw=(.06, 6, 5), out='u3', cracks='k'), 'bronze': dict(tilt=(-6, 14, 7), jaw=(0, -5, 10), out='u1 l4 l5', cracks='r'),
    'black_iron': dict(tilt=(3, -16, -8), jaw=(-.05, -7, 4), out='u4', cracks='l'), 'amethyst_crown': dict(tilt=(-3, 14, 6), jaw=None, out='u2 u5', cracks='lr'),
    'crystal': dict(tilt=(0, 0, -3), jaw=(.04, 5, 6), out='', cracks='r'), 'jade': dict(tilt=(2, 8, -5), jaw=(0, 0, 8), out='u3 l3', cracks='m'),
    'mossy_stone': dict(tilt=(3, 0, -4), jaw=(-.06, -8, 3), out='u2 u3 u4', cracks='lk'), 'painted': dict(tilt=(-3, 10, -8), jaw=(0, 3, 4), out='u6', cracks='c'),
    'turquoise_mosaic': dict(tilt=(3, -14, 9), jaw=(.05, 7, 7), out='u2', cracks=''), 'gold_plated': dict(tilt=(-4, 4, -5), jaw=(.09, 11, 5), out='u1 l5 l6', cracks='l'),
    'pirate': dict(tilt=(3, 4, 10), jaw=(-.09, -11, 9), out='u4 u5 l1', cracks='k'), 'pharaoh': dict(tilt=(0, 9, 3), jaw=(0, 2, 5), out='u3', cracks='l'),
    'rose_crown': dict(tilt=(5, -13, -10), jaw=(.07, 8, 7), out='u2 l4', cracks='m'), 'serpent': dict(tilt=(-3, 9, -6), jaw=(-.05, -7, 5), out='u1 u2 u6', cracks='l'),
    'nailed': dict(tilt=(0, 0, -5), jaw=(-.1, -13, 4), out='u3 u4 l2 l3', cracks='r', shape=(1.1, .92, .92, 1, 0)), 'frozen': dict(tilt=(3, 0, 5), jaw=(0, 0, 6), out='u5', cracks='l'),
    'burning': dict(tilt=(-5, -14, 6), jaw=(.06, 10, 8), out='u2 u6 l4', cracks=''), 'vampire': dict(tilt=(0, 4, -4), jaw=(-.04, -6, 2), out='l3 l4', cracks='l', shape=(1.08, .94, .86, 1.05, .0)),
    'demon': dict(tilt=(4, 12, -5), jaw=(0, 5, 6), out='', cracks='k', shape=(1, 1, .86, 1.08, 0)), 'long_head': dict(tilt=(0, 6, 4), jaw=(.07, 9, 7), out='u4 u5', cracks='k'),
    'two_faced': dict(tilt=(0, 0, 4), jaw=(.05, 6, 6), out='u3 l1', cracks='k'), 'saint': dict(tilt=(5, -10, 7), jaw=None, out='u4', cracks='m'),
    'diamond': dict(tilt=(-3, 13, -6), jaw=(.04, 6, 9), out='', cracks=''), 'third_eye': dict(tilt=(4, -8, 5), jaw=(-.08, -10, 6), out='u5 u6', cracks='k', shape=(1.04, 1.08, .84, .95, 0)),
    'emerald_teeth': dict(tilt=(-3, -12, 7), jaw=(0, 0, 0), out='', cracks='lr', shape=(1, 1, 1, 1, 0)), 'queen': dict(tilt=(3, 0, -7), jaw=(.03, 4, 5), out='l5', cracks='l', shape=(1, .96, .8, 1.02, 0)),
    'sun': dict(tilt=(0, 9, 5), jaw=(0, 0, 9), out='u3 u4', cracks=''), 'geode': dict(tilt=(0, 0, 4), jaw=None, out='u1 u2 u3', cracks='l'),
    'jeweled_dagger': dict(tilt=(0, -4, -7), jaw=(-.08, -10, 5), out='u5', cracks='lk', shape=(1.1, .93, .88, 1, 0)), 'opal_mask': dict(tilt=(3, 14, -10), out='u3 u6', cracks='c'),
    'no_jaw': dict(tilt=(-6, 17, 12), out='u0 u3 u4', cracks='cb', bite=(-.45, .66, .2), shape=(.9, 1.1, 1, 1, .06)), 'side': dict(size=.83, tilt=(-3, 4, 9), jaw=(0, 0, 9), out='u5 l6', cracks='r', bite=(-.2, .56, .17), shape=(1.06, 1, .92, 1, 0)),
    'screaming': dict(tilt=(-7, -10, -11), jaw=(.05, 7, 6), out='u1 u4 l2', cracks='l', shape=(1.1, .93, .9, 1.05, 0)), 'horned': dict(tilt=(4, 10, -9), jaw=(.09, 12, 6), out='u3 u4', cracks='cr', shape=(.92, 1.05, .95, 1, 0)),
    'ram': dict(tilt=(5, -12, 6), jaw=None, out='u5', cracks='l', shape=(1.05, .95, .85, 1.12, 0)), 'king': dict(tilt=(-3, -13, 10), jaw=(-.08, -9, 11), out='u1 u2 l5', cracks='m', shape=(1, 1, .86, 1.05, 0)),
    'candle': dict(tilt=(0, 12, 0), jaw=None, out='u2 u3 u6', cracks='rb', shape=(.95, 1.1, 1, 1, 0)), 'dagger': dict(tilt=(3, -10, -8), jaw=(.08, 10, 13), out='u4 u5 l2', cracks='l', shape=(1, 1.06, .9, 1, 0)),
    'arrow': dict(tilt=(-4, -14, 5), jaw=(-.07, -9, 9), out='u2 l3 l4', cracks='k', shape=(1.02, 1, .88, 1, 0)), 'crossbones': dict(tilt=(0, 0, 3), jaw=None, out='u3 u6', cracks='cr', shape=(.92, 1.1, 1, 1, -.05)),
    'three': dict(tilt=(0, 0, 3), jaw=(.06, 8, 8), out='u2 u4 l5', cracks='c')}
for _k in [k for k in LOOT if k.startswith('l_skull_')]: WEAR.setdefault(_k, LOOT[_k]); del LOOT[_k]      # the first ones, from loot.py
Kplain, Know, Kcount = skull, {}, 0
def Kblank(mat, x=0, y=0, s=1, z=0, nod=6, turn=0, gape=3, bold=None, jaw=True):      # skull(), but damaged
    global G, Kcount
    q = random.Random(f"{Know['name']} {Kcount}"); first = Kcount == 0; Kcount += 1; F = Know if first else {}      # the second head of an item rolls its own
    if bold is None: bold = s * PX * (.5 if IN_CELL else 1) < 22
    tall, wide, jw, long, lean = F.get('shape') or (q.uniform(.94, 1.06), q.uniform(.95, 1.07), q.uniform(.82, 1.06), q.uniform(.95, 1.07), q.uniform(-.04, .04))
    out = F['out'].split() if 'out' in F else [q.choice('ul') + str(q.randrange(8)) for _ in range(3)]; cracks = F.get('cracks', q.choice(('cl', 'r', 'k', 'cr'))); J = F.get('jaw', (q.choice((-1, 1)) * .07, q.choice((-1, 1)) * 9, q.uniform(3, 9)))
    if J is None or not jaw: jaw = False; J = (0, 0, 0)
    step = lambda a, b, v: np.clip((v - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((v - a) / (b - a), 0, 1))
    def warp(v):
        v = np.array(v, float); X, Y = v[:, 0].copy(), v[:, 1].copy()
        v[:, 0] = X * (1 + (wide - 1) * step(.1, .5, Y)) * (1 + (jw - 1) * step(-.2, -.6, Y)) + lean * (Y - .1); v[:, 1] = np.where(Y > .12, .12 + (Y - .12) * tall, np.where(Y < -.2, -.2 + (Y + .2) * long, Y)); return v
    old = G; G = root = bpy.data.objects.new('skull', None); bpy.context.scene.collection.objects.link(G); G.parent = old
    G.matrix_basis = At(x, y, z) @ Matrix.Scale(s, 4) @ Rot(turn, 'Y') @ Rot(nod, 'X'); P = skulls.parts(bold, OBJ); jawed = At(J[0], 0, 0) @ At(*skulls.JOINT) @ Rot(J[1], 'Z') @ Rot(-J[1] * .5, 'Y') @ Rot(gape + J[2], 'X') @ At(*[-c for c in skulls.JOINT])
    teeth_ = lambda m: 'bone' if m == 'oldbone' else m
    hv, hf = warp(P['head'][0]), np.array(P['head'][1]); tree = BVHTree.FromPolygons(hv.tolist(), hf.tolist())
    if F.get('bite'):                                                        # a piece is gone, it is dark inside
        bx, by, br = F['bite']; mid = hv[hf].mean(1); a = np.arctan2(mid[:, 1] - by, mid[:, 0] - bx); hf = hf[(np.hypot(mid[:, 0] - bx, mid[:, 1] - by) > br * (1 + .22 * np.sin(a * 5 + 1) + .14 * np.sin(a * 9))) | (mid[:, 2] < -.35)]
        ball(0, 0, 1, 'black').matrix_basis = At(lean * .2, .3, -.2) @ Matrix.Diagonal((.6 * wide, .56 * tall, .8, 1))
    mesh(hv, hf.tolist(), mat)
    for k in ('upper',) + ('lower',) * jaw:
        v, f = warp(P[k][0]), np.array(P[k][1]); n = 16 * 12; m = len(v) // n; mids = v.reshape(m, n, 3).mean(1); order = np.argsort(mids[:, 0]); gone = {order[int(o[1])] for o in out if o[0] == k[0] and int(o[1]) < m}
        if k == 'lower': G = bpy.data.objects.new('jaw', None); bpy.context.scene.collection.objects.link(G); G.parent = root; G.matrix_basis = jawed; mesh(warp(P['jaw'][0]), np.array(P['jaw'][1]).tolist(), mat)
        keep = [i for i in range(len(f)) if f[i][0] // n not in gone]; mesh(v, f[keep].tolist(), teeth_(mat))
        for i in gone: ball(0, 0, 1, 'black').matrix_basis = At(mids[i][0], mids[i][1], mids[i][2] + .0) @ Matrix.Diagonal((.085, .1, .055, 1))
        G = root
    def on(px, py): h = tree.ray_cast(Vector((px, py, 3)), Vector((0, 0, -1))); return tuple(h[0] + Vector((0, 0, .004))) if h[0] else None
    def crack(px, py, a, n, r=.034, fork=True):
        pts = []
        for i in range(n):
            p = on(px, py)
            if not p: break
            pts.append(p); b = math.radians(a + (38 if i % 2 else -38) + q.uniform(-14, 14)); d = q.uniform(.1, .15); px += d * math.cos(b); py += d * math.sin(b)
            if fork and i == n // 2: crack(px, py, a + q.choice((-60, 60)), 3, r * .8, False)
        if len(pts) > 1: path(pts, r, 'black', r * .5)
    for c in cracks: crack(*{'c': (q.uniform(-.25, .25), .86, -90 + q.uniform(-20, 20), 6), 'l': (-.36, .2, 105 + q.uniform(-15, 15), 5), 'r': (.36, .2, 75 + q.uniform(-15, 15), 5), 'k': (-.36, -.2, -80, 3), 'm': (.36, -.2, -100, 3), 'b': (-.5, .42, 8, 7)}[c])
    if jaw: ball(0, 0, 1, 'black').matrix_basis = At(J[0] * .5, -.5, .02) @ Matrix.Diagonal((.36 * jw, .28, .26, 1))      # no looking through the mouth
    for e in (-1, 1): ball(e * .28 - lean * .1, -.01, .23, 'black', .2, (1, .9, .95))
    G = old
def Kbuild(name, f):
    global skull, Know, Kcount, G
    old = G; G = fit = bpy.data.objects.new('fit', None); bpy.context.scene.collection.objects.link(G); G.parent = old
    q = random.Random(name); Know = dict(KFLAW.get(name, {}), name=name); Kcount = 0; t = Know.get('tilt') or (q.uniform(-7, 7), q.choice((-1, 1)) * q.uniform(5, 13), q.choice((-1, 1)) * q.uniform(4, 9))
    skull = Kblank
    try: sub(Rot(t[2], 'Z') @ Rot(t[1], 'Y') @ Rot(t[0], 'X') @ Matrix.Scale(Know.get('size', .96), 4), f)
    finally: skull = Kplain; G = old
    # nothing may stick out of the cell (-1 to 1): what does is made smaller and moved back in
    bpy.context.view_layer.update(); inv = fit.matrix_world.inverted(); lo, hi, room = np.full(2, 9.), np.full(2, -9.), .95
    for o in fit.children_recursive:
        if o.type != 'MESH': continue
        v = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get('co', v); m = np.array(inv @ o.matrix_world); p = v.reshape(-1, 3) @ m[:2, :3].T + m[:2, 3]; lo = np.minimum(lo, p.min(0)); hi = np.maximum(hi, p.max(0))
    k = min(1, 2 * room / (hi - lo).max()); lo, hi = lo * k, hi * k; d = np.maximum(-room - lo, 0) - np.maximum(hi - room, 0)
    if k < 1 or np.abs(d).max() > 0: print('FIT', name, round(k, 2), d.round(2)); fit.matrix_basis = At(d[0], d[1], 0) @ Matrix.Scale(k, 4)
for _k in [k for k in WEAR if k.startswith('l_skull_')]: WEAR[_k] = (32, 32, lambda n=_k[8:], f=WEAR[_k][2]: Kbuild(n, f))
