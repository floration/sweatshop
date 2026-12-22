# 30 mythical cubes, boxes and small chests, 2 x 2 cells. Run by render.py last ("-- wear_cube").
# Real 3D boxes seen from the front left and above. Helpers start with Q: every tools/*.py shares one set of names.
CELLS['cube'] = (2, 2)
SPEC.update({
    'void glow': ('#c868f0', '#7828c0', 0, .5, 2, 0, 1.3), 'soul glow': ('#70f0d0', '#18a898', 0, .5, 2, 0, 1.2), 'gold glow': ('#ffe890', '#f0a830', 0, .5, 2, 0, 1.3), 'blue glow': ('#80c0ff', '#2868d8', 0, .5, 2, 0, 1.2),
    'void': ('#241830', '#0a0610', 0, .35, 3, .2, 0), 'old bronze': ('#a87440', '#3c5c4c', .55, .45, 4, .4, 0), 'old gold': ('#d8a040', '#6c4418', .55, .4, 4, .35, 0), 'sandstone': ('#b89468', '#64482c', 0, .9, 4, .6, 0),
    'swamp wood': ('#5c6048', '#24281c', 0, .8, 2, .5, 0), 'cherry wood': ('#84342c', '#381014', 0, .5, 2, .3, 0), 'black wood': ('#443a40', '#181216', 0, .5, 2, .35, 0), 'deep ice': ('#70b0d8', '#2c6498', 0, .12, 2, .15, .05),
})
def Qcube(name):
    def add(f): WEAR['l_cube_' + name] = (64, 64, lambda: sub(At(0, .01, 0) @ Rot(32, 'X') @ Rot(-33, 'Y'), f)); return f
    return add
# build f on one side of a box of w x h x d: x and y along that side, z sticks out of it
def Qon(side, f, w=1.2, h=None, d=None):
    h, d = h or w, d or w; sub({'front': At(0, 0, d / 2), 'right': Rot(90, 'Y') @ At(0, 0, w / 2), 'top': Rot(-90, 'X') @ At(0, 0, h / 2)}[side], f)
def Qall(f, w=1.2): [Qon(s, f, w) for s in ('front', 'right', 'top')]
def Qedges(mat, w=1.2, h=None, d=None, t=.13, out=.03, knob=None, r=.12):      # a bar along every edge you can see, and something on the corners
    h, d = h or w, d or w; a, b, c = w / 2 + out - t / 2, h / 2 + out - t / 2, d / 2 + out - t / 2
    for y in (-1, 1): [box(0, y * b, w + out * 2, t, mat, t, z * c, .02) for z in (-1, 1)]; [box(x * a, y * b, t, t, mat, d + out * 2, 0, .02) for x in (-1, 1)]
    [box(x * a, 0, t, h + out * 2, mat, t, z * c, .02) for x in (-1, 1) for z in (-1, 1)]
    if knob: [ball(x * a, y * b, r, knob, z * c) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]
def Qpanel(mat, s, z=.0, t=.05, r=.035): path([(-s, -s, z), (s, -s, z), (s, s, z), (-s, s, z), (-s, -s, z)], r, mat)
def Qlines(mat, *ls, r=.032, z=.015): [path([(x, y, z) for x, y in l], r, mat) for l in ls]
def Qhalf(rz, ry, w, mat, x=0, y=0, n=12, bev=.02): sub(At(x, y, 0) @ Rot(90, 'Y'), lambda: slab([(rz * math.cos(math.pi * k / n), ry * math.sin(math.pi * k / n)) for k in range(n + 1)], mat, w, 0, bev))      # a round lid, lying along x
def Qchest(mat, trim, w=1.4, h=.62, d=.9, ry=.36, straps=(-.45, .45), lock='gold', y=-.3, rim=True):
    sub(At(0, y, 0), lambda: (box(0, 0, w, h, mat, d, 0, .03), rim and (Qhalf(d / 2 + .025, ry + .025, .1, trim, -w / 2 + .03, h / 2), Qhalf(d / 2 + .025, ry + .025, .1, trim, w / 2 - .03, h / 2)), Qhalf(d / 2, ry, w, mat, 0, h / 2),
        box(0, h / 2, w + .05, .075, trim, d + .05, 0, .02), box(0, -h / 2 + .03, w + .05, .09, trim, d + .05, 0, .02), [box(x * (w / 2 - .03), 0, .1, h, trim, d + .05, 0, .02) for x in (-1, 1)],
        [(Qhalf(d / 2 + .02, ry + .02, .11, trim, x, h / 2), box(x, 0, .11, h, trim, d + .04, 0, .02)) for x in straps],
        lock and (box(0, h / 2 - .06, .24, .28, lock, .08, d / 2 + .05, .04), ball(0, h / 2 - .04, .045, 'black', d / 2 + .1, (1, 1, .4)), box(0, h / 2 - .12, .035, .1, 'black', .03, d / 2 + .09, 0))))

@Qcube('cube_of_making')
def _(): box(0, 0, 1.12, 1.12, 'cherry wood', 1.12); Qedges('old gold', 1.12, t=.17, knob='old gold', r=.13); Qall(lambda: (ring(0, 0, .3, .05, 'old gold', .03), Lset('ruby', s=.22, z=.02), [Qlines('old gold', [(a * .24, b * .24), (a * .42, b * .42)], r=.04) for a in (-1, 1) for b in (-1, 1)]), 1.12)
@Qcube('rune_cube')
def _():
    box(0, 0, 1.2, 1.2, 'darkstone', 1.2, 0, .07); Qall(lambda: Qpanel('stone', .47, .0, r=.045))
    Qon('front', lambda: Qlines('rune', [(0, -.33), (0, .33), (.22, .12)], [(0, .05), (-.22, .26)], [(-.2, -.33), (.2, -.33)], r=.04)); Qon('right', lambda: Qlines('rune', [(-.18, -.33), (-.18, .33), (.18, .05), (-.18, -.05)], [(-.05, -.02), (.2, -.33)], r=.04)); Qon('top', lambda: Qlines('rune', [(-.24, 0), (0, .3), (.24, 0), (0, -.3), (-.24, 0)], [(0, -.1), (0, .1)], r=.04))
@Qcube('puzzle_box')
def _(): box(0, 0, 1.2, 1.2, 'black wood', 1.2, 0, .02); Qedges('gold', t=.05, out=.012); Qall(lambda: (ring(0, 0, .42, .03, 'gold', .01), ring(0, 0, .22, .03, 'gold', .01), disc(.1, 'gold', .06, 0, 0, .01), around(4, lambda: Qlines('gold', [(.22, 0), (.42, 0)], [(.42, .42), (.3, .3)], [(.52, .3), (.52, .52), (.3, .52)], r=.024))))
@Qcube('star_cube')
def _():
    box(0, 0, 1.2, 1.2, 'night', 1.2); Qedges('steel', t=.08); q = random.Random(4)
    Qall(lambda: (Lmotif('star8', 'staryellow', q.uniform(-.12, .12), q.uniform(-.12, .12), .23, 0, .03), [ball(q.uniform(-.46, .46), q.uniform(-.46, .46), q.choice((.025, .04)), 'gold glow', .01) for _ in range(12)]))
@Qcube('frozen_cube')
def _():
    box(0, -.06, 1.1, 1.1, 'deep ice', 1.1, 0, .06); Qon('front', lambda: Qlines('ice', [(-.5, .1), (-.2, .2), (0, -.05), (.25, .05), (.4, -.3)], [(0, -.05), (-.1, -.42)], [(-.2, .2), (-.12, .5)], r=.022), 1.1); Qon('right', lambda: Qlines('ice', [(-.5, -.2), (-.1, 0), (.1, -.3)], [(-.1, 0), (.1, .4), (.5, .45)], r=.022), 1.1)
    for x, z, h, a in ((-.25, .2, .52, 14), (.1, .1, .62, -6), (.36, .3, .4, -24), (-.42, -.2, .36, 24), (.3, -.3, .4, -16)): sub(At(0, .42, z), lambda: crystal('icy', x, .1, .12, h, a))
    [rod((x, -.55, .56), (x, -.55 - l, .56), .07, 'ice', .01) for x, l in ((-.42, .22), (-.2, .34), (.06, .18), (.32, .3))]; [rod((.56, -.55, z), (.56, -.55 - l, z), .07, 'ice', .01) for z, l in ((.3, .2), (0, .32), (-.3, .2))]
@Qcube('lava_cube')
def _():
    box(0, 0, 1.2, 1.2, 'coal', 1.2, 0, .1); Qon('front', lambda: Qlines('lava', [(-.6, .3), (-.3, .2), (-.1, .32), (.15, .05), (.4, .12), (.6, -.1)], [(-.3, .2), (-.35, -.15), (-.1, -.35), (-.15, -.6)], [(.15, .05), (.1, -.25), (.35, -.45)], r=.045, z=0)); Qon('right', lambda: Qlines('lava', [(-.6, -.1), (-.3, -.2), (-.1, .1), (.2, .1), (.35, .4), (.6, .45)], [(-.1, .1), (-.2, .6)], [(.2, .1), (.3, -.3), (.15, -.6)], r=.045, z=0)); Qon('top', lambda: (Qlines('lava', [(-.6, -.2), (-.25, -.05), (.1, -.15), (.4, .1), (.6, 0)], [(.1, -.15), (.05, -.6)], [(-.25, -.05), (-.2, .6)], r=.045, z=0), ball(.02, .12, .24, 'lava', -.02, (1, 1, .35)), ball(.02, .12, .13, 'flame2', .05, (1, 1, .35))))
@Qcube('clockwork_cube')
def _():
    box(0, 0, 1.12, 1.12, 'black', 1.12); Qedges('bronze', 1.16, t=.13, knob='gold', r=.09)
    Qon('front', lambda: (do(lambda: gear(.36, 9, 'gold', .1), -.13, .1, 1, 8, .04), do(lambda: gear(.23, 7, 'copper', .1), .27, -.26, 1, 0, .07), disc(.09, 'steel', .1, -.13, .1, .09), disc(.06, 'steel', .1, .27, -.26, .12)), 1.12); Qon('right', lambda: (do(lambda: gear(.4, 10, 'bronze', .1), .05, -.05, 1, 5, .04), disc(.1, 'gold', .1, .05, -.05, .1)), 1.12); Qon('top', lambda: (do(lambda: gear(.3, 8, 'copper', .1), -.18, -.14, 1, 5, .04), do(lambda: gear(.26, 8, 'gold', .1), .24, .2, 1, 15, .06), ball(-.18, -.14, .09, 'ruby', .1), ball(.24, .2, .07, 'steel', .12)), 1.12)
@Qcube('bone_box')
def _():
    box(0, -.12, 1.1, .86, 'oldbone', 1.0, 0, .05); box(0, .4, 1.2, .16, 'bone', 1.1, 0, .06); [rod((x, -.62, z), (x, .3, z), .1, 'bone') for x in (-.52, .52) for z in (-.47, .47)]; [ball(x, y, .15, 'bone', z) for x in (-.52, .52) for z in (-.47, .47) for y in (-.6, .3)]
    skull('bone', 0, -.1, .5, .52); [sub(At(.6, -.14, z), lambda: rod((0, -.32, 0), (0, .3, 0), .06, 'bone')) for z in (-.24, 0, .24)]; sub(At(0, .52, 0), lambda: sub(Rot(-90, 'X'), lambda: Lmotif('bones', 'bone', 0, 0, .42, 0, 0)))
@Qcube('flesh_cube')
def _():
    box(0, 0, 1.12, 1.12, 'flesh', 1.12, 0, .16); Qon('front', lambda: (ring(0, .04, .33, .1, 'meat', .0), eyeball('red', 0, .04, .3, -.14, True, 'fat')), 1.12)
    Qon('right', lambda: (Qlines('meat', [(-.5, .3), (-.2, .15), (.1, .25), (.5, .1)], [(-.2, .15), (-.1, -.2), (.2, -.5)], r=.05), [rod((x, y - .09, .03), (x + .03, y + .1, .03), .022, 'ink') for x, y in ((-.36, .23), (-.05, .19), (.25, .2))]), 1.12); Qon('top', lambda: (Qlines('meat', [(-.5, -.3), (-.1, -.1), (.2, -.2), (.5, .2)], [(-.1, -.1), (-.1, .5)], r=.05), ball(.22, .22, .12, 'fat', 0, (1, 1, .5)), ball(-.35, .2, .08, 'fat', 0, (1, 1, .5))), 1.12)
@Qcube('skull_cube')
def _(): box(0, 0, 1.12, 1.12, 'blackiron', 1.12); Qedges('iron', 1.12, t=.14, out=.04); [Qon(s, lambda: (Qpanel('black', .36, .0, r=.05), skull('bone', 0, .02, .5, .02)), 1.12) for s in ('front', 'right')]; Qon('top', lambda: Lmotif('pentagram', 'seal wax', 0, 0, .4, 0, .02), 1.12)
@Qcube('caged_spirit')
def _():
    Qedges('old bronze', 1.24, t=.13, knob='bronze', r=.11); ball(0, -.12, .25, 'soul glow'); [path([(.3 * math.cos(a + t * 4) * (1 - .8 * t), -.3 + .8 * t, .3 * math.sin(a + t * 4) * (1 - .8 * t)) for t in np.linspace(0, 1, 12)], .06, 'soul glow', .015) for a in (0, 2.1, 4.2)]
    [(rod((x, -.55, .56), (x, .55, .56), .034, 'iron'), rod((.56, -.55, x), (.56, .55, x), .034, 'iron')) for x in (-.27, .27)]; box(0, -.57, 1.2, .06, 'blackiron', 1.2)
@Qcube('cube_of_fate')
def _():      # a die nobody should roll
    box(0, 0, 1.16, 1.16, 'bone', 1.16, 0, .16)
    for s, ps in (('front', [(0, 0), (-.32, .32), (.32, -.32), (.32, .32), (-.32, -.32)]), ('right', [(x, y) for x in (-.25, .25) for y in (-.33, 0, .33)]), ('top', [(-.28, .28), (0, 0), (.28, -.28)])): Qon(s, lambda: [(ball(x, y, .125, 'black', -.02, (1, 1, .4)), ball(x, y, .085, 'red', .03, (1, 1, .5))) for x, y in ps], 1.16)
def Qstone(col, s=.56):       # one big stepped cut to a side
    [Qon(k, lambda: cutgem(col, 0, 0, s, -.02, [(-.86, -1), (.86, -1), (1, -.86), (1, .86), (.86, 1), (-.86, 1), (-1, .86), (-1, -.86)], step=True), 1.02) for k in ('front', 'right', 'top')]
@Qcube('emerald_cube')
def _(): box(0, 0, 1.06, 1.06, 'emerald#1', 1.06); Qstone('emerald', .5); Qedges('gold', 1.1, t=.1, knob='gold', r=.1)
@Qcube('blood_cube')
def _():
    box(0, 0, 1.0, 1.0, 'red', 1.0, 0, .08); Qon('front', lambda: (ball(-.22, .22, .08, 'white', .0, (1.4, .8, .2)), ball(.1, -.1, .06, 'ruby#3', 0, (1, 1, .3)), ball(.22, .1, .04, 'ruby#3', 0, (1, 1, .3))), 1.0)
    for x, z in ((-1, 1), (1, 1), (1, -1), (-1, -1)): [path([(x * a, y, z * a) for a, y in p], .085, 'iron', .015) for p in ([(.5, .74), (.6, .56), (.58, .34), (.5, .1)], [(.5, -.74), (.6, -.56), (.58, -.34), (.5, -.12)])]
    [box(0, y, 1.12, .12, 'blackiron', 1.12, 0, .03) for y in (-.56, .56)]; sub(At(0, .62, 0), lambda: (lathe([(.3, 0), (.18, .08), (.05, .2)], 'blackiron', 20), ball(0, .24, .1, 'ruby'))); [path([(x, -.55, .56), (x, -.55 - l, .57)], .05, 'red', .06) for x, l in ((-.2, .16), (.12, .26))]
@Qcube('shifting_cube')
def _():      # 27 small ones that don't stay put
    q = random.Random(11); s = .4
    for i in range(27):
        x, y, z = (i % 3 - 1), (i // 3 % 3 - 1), (i // 9 - 1); m = q.choices(('dark plate', 'plate', 'gold', 'amethyst#2'), (4, 3, 3, 2))[0]; o = q.choice((0, 0, .05, .13)); a = q.choice([k for k in range(3) if (x, y, z)[k] > 0] or [0]) if max(x, y, z) > 0 else None
        box(x * s + o * (a == 0), y * s + o * (a == 1), s - .03, s - .03, m, s - .03, z * s + o * (a == 2), .035)
@Qcube('broken_cube')
def _():      # eight pieces held apart by the light in the middle
    ball(0, 0, .3, 'gold glow')
    for x in (-1, 1):
        for y in (-1, 1):
            for z in (-1, 1): sub(At(x * .37, y * .37, z * .37), lambda: (box(0, 0, .55, .55, 'sandstone', .55, 0, .04), box(-x * .01, -y * .01, .5, .5, 'gold glow', .5, -z * .06, 0), z > 0 and Lmotif('spiral', 'old gold', 0, 0, .17, 0, .28), x > 0 and sub(Rot(90, 'Y') @ At(0, 0, .28), lambda: Lmotif('spiral', 'old gold', 0, 0, .17))))
@Qcube('spiked_cube')
def _(): box(0, 0, .98, .98, 'rust', .98); Qedges('iron', .98, t=.13, out=.03); Qall(lambda: [(ball(x, y, .11, 'blackiron', 0, (1, 1, .5)), rod((x, y, 0), (x, y, .36 if x or y else .46), .085, 'steel', .008)) for x, y in ((-.27, -.27), (.27, -.27), (-.27, .27), (.27, .27), (0, 0))], .98)
@Qcube('chained_box')
def _():
    box(0, 0, 1.16, 1.06, 'darkwood', 1.16, 0, .03); Qedges('rust', 1.16, 1.06, 1.16, t=.13)
    link = lambda n, L_: [ring(-L_ / 2 + L_ * (i + .5) / n, 0, .08, .03, 'steel', .02 * (i % 2), 50 * (i % 2)) for i in range(n)]
    for a in (38, -38): Qon('front', lambda: do(lambda: link(12, 1.45), 0, 0, 1, a, .06), 1.16)
    Qon('right', lambda: do(lambda: link(10, 1.2), 0, .02, 1, 0, .06), 1.16); [Qon('top', lambda: do(lambda: link(10, 1.2), 0, 0, 1, a, .06), 1.16, 1.06) for a in (0, 90)]
    Qon('front', lambda: (path(arc(0, .1, .12, 0, 180, 8, .16), .04, 'steel'), box(0, -.06, .38, .34, 'gold', .16, .16, .05), ball(0, -.03, .055, 'black', .25, (1, 1, .3)), box(0, -.12, .045, .13, 'black', .03, .24, 0)), 1.16)
@Qcube('hungry_chest')
def _():      # it opens by itself
    box(0, -.42, 1.4, .56, 'darkwood', .9, 0, .03); [box(x, -.42, .12, .6, 'blackiron', .95, 0, .02) for x in (-.64, 0, .64)]; box(0, -.16, 1.36, .06, 'black', .86); box(0, -.1, 1.2, .1, 'flesh', .7, -.05, .05)
    [rod((x, -.16, .42), (x + .01, .1 + .05 * (i % 2), .45), .062, 'bone', .006) for i, x in enumerate(np.linspace(-.6, .6, 8))]; [rod((.66, -.16, z), (.68, .08, z), .055, 'bone', .006) for z in (.2, -.02, -.24)]
    slab([(-.17, 0), (.17, 0), (.2, -.4), (.0, -.56), (-.2, -.4)], 'meat', .1, .5, .04).matrix_basis = At(.1, -.1, 0) @ Rot(0, 'X'); ball(.1, -.1, .19, 'meat', .4, (1, .5, 1.1))
    sub(At(0, -.12, -.45) @ Rot(-32, 'X') @ At(0, .0, .45), lambda: (Qhalf(.45, .38, 1.4, 'darkwood', 0, .06), [Qhalf(.475, .405, .12, 'blackiron', x, .06) for x in (-.64, 0, .64)], box(0, .05, 1.34, .06, 'black', .84), box(0, .07, 1.44, .07, 'blackiron', .94), [rod((x, .06, .42), (x, -.18 - .05 * (i % 2), .45), .062, 'bone', .006) for i, x in enumerate(np.linspace(-.53, .53, 7))], [do(lambda: (ball(0, 0, .17, 'black', 0, (1, .5, .6)), ball(0, 0, .11, 'rune', .06, (1, .34, .6))), x, .26, 1, 60 * x, .38) for x in (-.32, .32)]))
@Qcube('royal_casket')
def _():
    Qchest('old gold', 'gold', 1.36, .6, .9, .34, (), None, -.28); sub(At(0, -.28, 0), lambda: (Qon('front', lambda: (cutgem('ruby', 0, .02, .2, .02), [cutgem(c, x, .02, .13, .02) for c, x in (('sapphire', -.4), ('sapphire', .4))]), 1.36, .6, .9), Qon('right', lambda: cutgem('emerald', 0, 0, .18, .02), 1.36, .6, .9)))
    [sub(At(x, .02, 0) @ Rot(a, 'X') @ At(0, 0, .4), lambda: cutgem(c, 0, 0, .1, .01)) for x, c in ((-.4, 'ruby'), (0, 'emerald'), (.4, 'ruby')) for a in (-32, -72)]; [ball(x, -.66, .11, 'gold', z) for x in (-.6, .6) for z in (-.38, .38)]; sub(At(0, .42, 0), lambda: Lmotif('crown', 'gold', 0, .12, .24))
@Qcube('saint_reliquary')
def _():      # a small golden house with something holy in it
    box(0, -.28, 1.3, .7, 'old gold', .8, 0, .02); box(0, -.65, 1.44, .12, 'gold', .94, 0, .03); box(0, .08, 1.4, .07, 'gold', .9, 0, .02)
    sub(Rot(90, 'Y'), lambda: slab([(-.46, .1), (.46, .1), (0, .62)], 'cherry wood', 1.34, 0, .01)); [sub(At(x, 0, 0) @ Rot(90, 'Y'), lambda: slab([(-.5, .08), (.5, .08), (0, .68)], 'gold', .08, 0, .02)) for x in (-.66, .66)]; rod((-.68, .65, 0), (.68, .65, 0), .05, 'gold'); [ball(x, .68, .085, 'gold') for x in (-.66, 0, .66)]
    [(box(x, -.32, .24, .46, 'black', .04, .4, .0), path([(x - .13, -.55, .42), (x - .13, -.2, .42), (x, -.06, .42), (x + .13, -.2, .42), (x + .13, -.55, .42)], .03, 'gold')) for x in (-.42, 0, .42)]; skull('bone', 0, -.34, .26, .44); [Lmotif('cross', 'gold', x, -.33, .16, 0, .44) for x in (-.42, .42)]; sub(Rot(90, 'Y') @ At(0, -.28, .67), lambda: Lmotif('cross', 'ruby', 0, 0, .24)); sub(At(0, .36, .24) @ Rot(-49, 'X'), lambda: [cutgem(c, x, 0, .09, .02) for c, x in (('sapphire', -.4), ('ruby', 0), ('sapphire', .4))])
@Qcube('forbidden_box')
def _():      # somebody lifted the lid a little
    box(0, -.3, 1.2, .74, 'black wood', 1.04, 0, .02); Qon_ = lambda s, f: sub(At(0, -.3, 0), lambda: Qon(s, f, 1.2, .74, 1.04)); sub(At(0, -.3, 0), lambda: Qedges('old bronze', 1.2, .74, 1.04, t=.1)); box(0, .1, 1.1, .1, 'void glow', .94, 0, 0)
    Qon_('front', lambda: Lmotif('eye', 'old bronze', 0, 0, .34, 0, .02)); Qon_('right', lambda: Lmotif('spiral', 'old bronze', 0, 0, .26, 0, .02)); sub(At(0, .12, -.52) @ Rot(-15, 'X') @ At(0, .08, .52), lambda: (box(0, 0, 1.28, .16, 'black wood', 1.12, 0, .03), box(0, 0, 1.32, .06, 'old bronze', 1.16, 0, .02), Qon('top', lambda: Lset('amethyst', s=.22, z=.02, mat='old bronze'), 1.28, .16, 1.12)))
    [path([(x + .07 * math.sin(t * 6 + x * 9), .12 + .62 * t * k, .5 + .16 * math.sin(t * 3)) for t in np.linspace(0, 1, 9)], .055, 'void glow', .012) for x, k in ((-.45, .8), (-.12, 1.1), (.24, .7), (.5, 1.0))]
@Qcube('dragon_chest')
def _():
    Qchest('dragon', 'blackiron', 1.36, .6, .9, .38, (), None, -.28); [leaf(x, -.5 + r * .16, .1, .2, 180, 'red plate', .46) for r in range(4) for x in np.linspace(-.5, .5, 6) + .09 * (r % 2)]; both(lambda s: path(bend([(s * .62, .2, .3), (s * .82, .42, .3), (s * .66, .72, .34)]), .1, 'bone', .01)); [rod((0, .38 - .05 * i, .06 + .13 * i), (0, .56 - .03 * i, .1 + .15 * i), .06, 'bone', .006) for i in range(-1, 3)]
    ball(0, -.06, .19, 'blackiron', .44, (1, 1, .5)); ball(0, -.06, .14, 'flame2', .5, (1, 1, .6)); ball(0, -.06, .13, 'black', .56, (.28, 1, .4)); [path([(x * 1.7, -.4, .5), (x * 1.5, -.22, .56), (x * .9, -.12, .58)], .045, 'bone', .008) for x in (-.16, 0, .16)]
@Qcube('sunken_chest')
def _():
    q = random.Random(8); Qchest('swamp wood', 'copper', 1.36, .6, .9, .36, (-.36, .36), 'old bronze', -.28); [(ball(x, y, r, 'oldbone', .45, (1, 1, .5), .5), ball(x + .06, y + .05, r * .6, 'oldbone', .45, (1, 1, .6), .5)) for x, y, r in ((-.55, -.4, .09), (-.42, -.5, .065), (.52, -.05, .07), (.18, -.48, .06), (-.14, -.4, .05))]
    for x, y, z in ((.5, .24, .16), (-.52, .22, .2)): [path([(x, y - .1, z), (x + .1 * a, y + .16, z + .04), (x + .22 * a, y + .36 + .06 * abs(a), z + .02)], .05, 'coral', .028) for a in (-1, 0, 1)]
    [path([(x + .04 * math.sin(k * 1.9 + x * 7), .22 - .1 * k, .3 + .19 * min(1, k * .4)) for k in range(n)], .05, 'kelp', .02) for x, n in ((-.2, 7), (.14, 5), (.66, 6))]; sub(Rot(90, 'Y') @ At(.02, -.3, .71), lambda: around(5, lambda: rod((0, 0, 0), (0, .24, 0), .075, 'orange', .025)))
@Qcube('hex_box')
def _():      # six sides, for witches
    lathe([(.72, -.56), (.72, .2)], 'hide purple', 6, smooth=False); [lathe([(.78, y), (.78, y + .11)], 'blackiron', 6, smooth=False) for y in (-.62, .1)]; lathe([(.76, .24), (.7, .38)], 'hide purple', 6, smooth=False); sub(At(0, .39, 0) @ Rot(-90, 'X'), lambda: (ring(0, 0, .5, .03, 'steel', .01), Lmotif('pentagram', 'steel', 0, 0, .46, 0, .02)))
    [rod((.76 * math.cos(a), -.55, .76 * math.sin(a)), (.76 * math.cos(a), .2, .76 * math.sin(a)), .055, 'steel') for a in [math.pi / 3 * (i + .5) for i in range(6)]]; [sub(Rot(a, 'Y') @ At(0, -.18, .63), lambda: Lmotif(m, c, 0, 0, .25, 0, .02)) for a, m, c in ((30, 'moon', 'pearl'), (90, 'star', 'steel'), (-30, 'key', 'steel'))]
@Qcube('storm_cube')
def _():
    box(0, 0, 1.06, 1.06, 'hide teal', 1.06); Qedges('steel', 1.06, t=.1); Qon('front', lambda: Lmotif('bolt', 'bolt', 0, 0, .42, 0, .03), 1.06); Qon('right', lambda: Lmotif('bolt', 'bolt', 0, 0, .42, 0, .03), 1.06)
    c = .5; [(ball(x * c, .62, .12, 'copper', z * c),) for x, z in ((-1, 1), (1, 1), (1, -1), (-1, -1))]; q = random.Random(5)
    arc_ = lambda a, b: path([tuple(a[i] + (b[i] - a[i]) * t / 6 + (q.uniform(-.08, .1) if i == 1 and 0 < t < 6 else 0) for i in range(3)) for t in range(7)], .028, 'bolt'); arc_((-c, .64, c), (c, .64, c)); arc_((c, .64, c), (c, .64, -c)); arc_((-c, .64, c), (c, .64, -c))
@Qcube('void_cube')
def _():
    box(0, 0, .84, .84, 'black', .84, 0, .0); Qedges('void glow', .84, t=.05, out=.02); [sub(Rot(a, 'X') @ Rot(b, 'Z') @ Rot(90, 'X'), lambda: ring(0, 0, .84, .035, m)) for a, b, m in ((14, 24, 'obsidian'), (-20, -20, 'amethyst#2'))]; q = random.Random(2); [ball(q.uniform(-.8, .8), q.uniform(-.7, .75), q.choice((.03, .045)), 'void glow', .6) for _ in range(9)]
@Qcube('pharaoh_box')
def _():
    box(0, -.1, 1.14, .96, 'old gold', 1.0, 0, .02); [box(0, y, 1.17, .1, 'lapis', 1.03, 0, .01) for y in (-.52, -.3, .16)]; box(0, .42, 1.28, .14, 'gold', 1.14, 0, .03); sub(Rot(90, 'Y'), lambda: slab([(-.5, .48), (.5, .48), (.3, .66), (-.3, .66)], 'lapis', 1.1, 0, .02)); box(0, .66, 1.16, .05, 'gold', .58, 0, .01)
    Qon('front', lambda: (disc(.32, 'gold', .08, 0, -.08, .02), Lmotif('eye', 'lapis', 0, -.08, .27, 0, .08)), 1.0); sub(Rot(90, 'Y') @ At(0, -.08, .59), lambda: Lmotif('ankh', 'gold', 0, 0, .36, 0, .02))
@Qcube('forest_shrine')
def _():
    q = random.Random(6); box(0, -.08, 1.14, 1.04, 'mossy', 1.14, 0, .09); box(0, .42, 1.18, .12, 'moss', 1.18, 0, .06); [ball(x, .36 - q.uniform(0, .2), q.uniform(.08, .15), 'moss', .56, (1, 1.4, .5)) for x in np.linspace(-.55, .55, 9)]; [ball(.56, .36 - q.uniform(0, .2), q.uniform(.08, .15), 'moss', z, (.5, 1.4, 1)) for z in np.linspace(-.5, .5, 8)]
    Qon('front', lambda: Qlines('acid', [(0, -.42), (0, .12)], [(-.24, .1), (0, -.14), (.24, .1)], [(-.2, -.1), (0, -.32), (.2, -.1)], r=.038), 1.14); Qon('right', lambda: do(lambda: swirl(.28, 1.8, 0, 0, .04, 'acid', .035), 0, -.14, 1, 0, .01), 1.14)
    for x, z, s in ((-.25, .2, 1), (.08, .35, .66), (.26, -.12, .85)): sub(At(x, .46, z) @ Matrix.Scale(s, 4), lambda: (rod((0, 0, 0), (0, .26, 0), .07, 'white', .055), lathe([(.24, .2), (.22, .3), (.12, .4), (.01, .43)], 'mushroom', 20), [ball(.15 * math.cos(a), .35, .035, 'white', .15 * math.sin(a)) for a in (.5, 1.6, 2.7)]))
@Qcube('moon_chest')
def _(): Qchest('hide blue', 'steel', 1.36, .6, .9, .38, (-.45, .45), None, -.28); disc(.23, 'steel', .1, 0, -.02, .48); Lmotif('moon', 'pearl', 0, -.02, .2, 0, .52); [Lmotif('star', 'white', x, y, .085, 10, .47) for x, y in ((-.26, -.36), (.28, -.42), (.24, -.2), (-.24, -.12))]; sub(Rot(90, 'Y') @ At(0, -.28, .7), lambda: Lmotif('star8', 'steel', 0, 0, .2))
