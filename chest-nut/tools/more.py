# More things for the Items tab, run by render.py after wear.py and arms.py: materials, rings, amulets, belts, shoes, helmets, shields.
CELLS['mat'] = (1, 1)
SPEC.update({'mud': ('#5c4430', '#2c1e14', 0, .8, 4, .5, 0), 'cheese': ('#e8b848', '#a86c1c', 0, .5, 3, .2, 0), 'meat': ('#a83434', '#5c1218', 0, .35, 5, .5, 0), 'moss': ('#7c9444', '#34481c', 0, .95, 7, .6, 0), 'nut': ('#8a4420', '#3c180c', 0, .28, 2, .15, 0),
             'web': ('#d4d4dc', '#9c9ca8', 0, .8, 4, .1, .05), 'gray fur': ('#8c8a90', '#3c3a42', 0, 1, 7, .5, 0), 'white fur': ('#e4e0dc', '#9c96a0', 0, 1, 7, .5, 0), 'night': ('#4c5c9c', '#1c2450', 0, .4, 5, .2, .05), 'lava': ('#ff7a20', '#d83008', 0, .6, 4, .3, 1.2)})
def star(n, R, r, off=90): return [((R, r)[k % 2] * math.cos(math.radians(off + k * 180 / n)), (R, r)[k % 2] * math.sin(math.radians(off + k * 180 / n))) for k in range(2 * n)]
def around(n, f, a0=0):                                                   # f built n times around the middle
    for i in range(n): sub(Rot(a0 + i * 360 / n, 'Z'), f)
def leaf(x, y, w, h, a=0, mat='herb', z=.1): o = ridge([(0, .01, .01), (h * .35, w, .05), (h * .7, w * .7, .04), (h, .005, .01)], mat); o.matrix_basis = At(x, y, z) @ Rot(a, 'Z')
def gear(R, n, mat, d=.2, z=0): disc(R * .82, mat, d, 0, 0, z); around(n, lambda: box(0, R * .88, R * .26, R * .28, mat, d, z, .02))
def moonz(X, Y): return np.where((np.hypot(X, Y) < .9) & (np.hypot(X - .36, Y - .16) > .7), .3 * np.sqrt(np.clip(1 - (np.hypot(X, Y) / .95) ** 2, 0, 1)) + .1, -9)
def swirl(R, turns, a0=0, z=0, r=.08, mat='gold', r1=.03): path([(R * (1 - .9 * t) * math.cos(a0 + turns * 6.283 * t), R * (1 - .9 * t) * math.sin(a0 + turns * 6.283 * t), z + .1 * t) for t in np.linspace(0, 1, 34)], r, mat, r1)

# ------------------------------------------------------------------ materials
@wear('mat', 'bronze_nuggets')
def _(): [chunk(x, y, r, 'bronze', i, z) for i, (x, y, r, z) in enumerate(((-.4, -.35, .46, 0), (.42, -.4, .4, .1), (.05, .2, .42, 0), (.0, -.6, .28, .4)))]
@wear('mat', 'gold_dust')
def _(): pile('gold', 5, 90, .85, .7, .1); [shine(x, y, .7, .6) for x, y in ((-.2, -.2), (.25, -.45), (-.45, -.6))]
@wear('mat', 'lead_plates')
def _(): sub(LEAN(34, -30), lambda: [box(.05 * (-1) ** i, -.36 + i * .2, 1.3, .15, 'dark plate', .9, .04 * i, .03) for i in range(4)])
@wear('mat', 'steel_wire')
def _(): [ring(0, -.12 + i * .02, .62 - .05 * (i % 3), .05, 'steel', .1 * i, 12 * (i % 3), sy=.9) for i in range(6)]; path(bend([(.5, .2, .4), (.75, .5, .4), (.5, .85, .4)]), .05, 'steel'); [box(.62 * math.cos(a), -.08 + .54 * math.sin(a), .26, .09, 'bronze', .5, .3, .02, math.degrees(a)) for a in (2.4, 5.2)]
@wear('mat', 'gears')
def _(): sub(At(-.28, .26, 0) @ Matrix.Scale(.68, 4), lambda: (gear(.9, 10, 'bronze'), disc(.25, 'black', .05, 0, 0, .1))); sub(At(.42, -.42, .1) @ Rot(12, 'Z') @ Matrix.Scale(.52, 4), lambda: (gear(.95, 8, 'steel'), disc(.3, 'black', .05, 0, 0, .1)))
@wear('mat', 'screws')
def _():
    def f(): lathe([(.01, -.85), (.13, -.6), (.14, .5)], 'steel', 12); [ring(0, -.55 + i * .15, .15, .035, 'steel', tilt=80) for i in range(7)]; disc(.32, 'steel', .16).matrix_basis = At(0, .6, 0) @ Rot(20, 'X'); box(0, .66, .4, .08, 'black', .06, .28, 0)
    sub(At(-.3, 0, 0) @ Rot(22, 'Z'), f); sub(At(.34, -.05, .2) @ Rot(-28, 'Z') @ Matrix.Scale(.85, 4), f)
@wear('mat', 'tar_bucket')
def _(): lathe([(.52, -.88), (.7, .2)], 'wood', 24); [ring(0, y, r, .05, 'iron', tilt=84) for y, r in ((-.65, .58), (0, .68))]; ball(0, .2, .66, 'oil', 0, (1, .22, 1)); [path([(x, .16, .62), (x, -h, .68)], .08, 'oil', .06) for x, h in ((-.2, .4), (.1, .15))]; path(arc(0, .2, .68, 0, 180, 12), .04, 'iron')
@wear('mat', 'sand_pouch')
def _(): relief(lambda X, Y: ell(X, Y, 0, -.35, .8, .55, .5), 'tan', rough=.06); ball(0, .08, .5, 'cheese', .1, (1, .45, .8), .05); ring(0, .08, .54, .1, 'tan', .1, 74); path(bend([(-.5, -.1, .4), (-.75, -.4, .4), (-.6, -.7, .4)]), .05, 'straw')
@wear('mat', 'glass_shards')
def _(): [slab([(x + math.cos(a + k) * r, y + math.sin(a + k) * r * m) for k, m in ((0, 1), (1.9, 1.3), (3.6, .8), (4.7, 1.1))], 'crystal' if i % 2 else 'aqua#2', .07, .1 * i, .01) for i, (x, y, r, a) in enumerate(((-.35, .2, .5, .4), (.4, -.1, .48, 2), (-.15, -.55, .4, 3.3), (.35, .6, .28, 1), (-.7, -.5, .22, 4)))]
@wear('mat', 'marble_slab')
def _(): sub(LEAN(30, -32), lambda: (box(0, -.1, 1.45, .42, 'white', 1.05, 0, .05), [path(bend([(x, -.2, .55), (x + .1, .0, .56), (x + .3, .12, .5)]), .02, 'ink') for x in (-.5, .1)]))
@wear('mat', 'flint')
def _(): chunk(-.25, -.05, .66, 'obsidian', 9, 0, (.8, 1.1, .6), 12); chunk(.45, -.45, .4, 'rock', 4, .2); sub(At(.5, .42, .5), lambda: (slab(star(4, .4, .08), 'flame', .04, 0, 0), slab(star(4, .24, .06), 'flame2', .04, .05, 0)))
@wear('mat', 'meteorite')
def _(): ball(0, -.05, .78, 'coal', 0, (1, .9, .8), .5); q = random.Random(4); [ball(.6 * math.sqrt(i / 9) * math.cos(i * 2.4), -.05 + .55 * math.sqrt(i / 9) * math.sin(i * 2.4), q.uniform(.08, .15), 'lava', .62 - .35 * i / 9, (1.2, .8, .4)) for i in range(9)]
@wear('mat', 'stardust')
def _(): pile('night', 7, 60, .8, .65, .12); [sub(At(x, y, .8) @ Matrix.Scale(s, 4), lambda: slab(star(4, 1, .25), 'staryellow', .1, 0, 0)) for x, y, s in ((-.4, -.45, .2), (.3, -.55, .16), (0, -.1, .22), (.5, .3, .18), (-.35, .45, .15), (.1, .7, .12))]
@wear('mat', 'ice_block')
def _(): sub(LEAN(30, -36), lambda: (box(0, 0, 1.15, 1.0, 'ice', 1.05, 0, .06), box(-.1, .1, .5, .04, 'white', .02, .54, 0, 40), box(.2, -.2, .4, .03, 'white', .02, .54, 0, 40)))
@wear('mat', 'amber_resin')
def _(): chunk(0, -.15, .8, 'darkwood', 5, -.1, (1.1, .8, .5)); [chunk(x, y, r, 'amber', i + 3, z) for i, (x, y, r, z) in enumerate(((-.3, .1, .42, .3), (.32, .22, .36, .3), (.05, -.38, .38, .35), (-.55, -.4, .22, .3), (.6, -.35, .24, .3)))]; shine(-.38, .25, .7); shine(.0, -.26, .72, .8)
@wear('mat', 'bark')
def _(): relief(lambda X, Y: np.where((np.abs(X - .12 * np.sin(Y * 3)) < .55 + .06 * np.sin(Y * 11)) & (np.abs(Y) < .85 + .08 * np.sin(X * 13)), .35 - .5 * X ** 2 + .1 * np.abs(np.sin(X * 11 + 1.6 * np.sin(Y * 3))), -9), 'darkwood', rough=.08); [ball(x, y, .14, 'moss', .35, (1.3, .8, .5), .2) for x, y in ((-.3, .4), (-.15, .5), (.25, -.5))]
@wear('mat', 'gnarled_root')
def _(): path(bend([(-.1, .85, 0), (.1, .4, .1), (-.15, 0, .15), (.1, -.4, .1), (0, -.9, 0)]), .26, 'wood', .04); [path(bend([(0, y, .1), (s * .4, y - .1, .15), (s * .5, y - .4, .1), (s * .8, y - .5, 0)]), .13, 'wood', .02) for s, y in ((1, .3), (-1, .05), (1, -.3), (-1, .55))]; [leaf(-.05, .8, .12, .35, a) for a in (-50, 10, 60)]
@wear('mat', 'mushrooms')
def _():
    for x, y, s in ((-.25, .1, 1), (.42, -.25, .7), (-.62, -.42, .45)): lathe([(.14 * s, -.88), (.11 * s, y)], 'white', 16, x); o = ball(x, y, .5 * s, 'mushroom', .05, (1, .62, .9)); [ball(x + .5 * s * a, y + .5 * s * b, .08 * s, 'white', .05 + .45 * s * c) for a, b, c in ((-.4, .2, .75), (.15, .35, .7), (.5, .05, .7), (-.05, -.05, .9))]
@wear('mat', 'glow_caps')
def _():
    for x, y, s, a in ((-.4, .25, .7, 8), (.25, .5, .8, -6), (.55, -.1, .55, -14), (0, -.2, .5, 4)): path(bend([(x * .3, -.9, 0), (x * .7, y - .4, .05), (x, y, .05)]), .06, 'pearl'); lathe([(.4 * s, 0), (.36 * s, .16 * s), (.18 * s, .4 * s), (.02, .48 * s)], 'aqua#2', 20, x, y, .05); ring(x, y, .37 * s, .05, 'aqua#3', .05, 80)
@wear('mat', 'four_leaf_clover')
def _(): path(bend([(.0, 0, 0), (.12, -.5, 0), (.4, -.9, 0)]), .06, 'herb'); [sub(At(0, .1, 0) @ Rot(a, 'Z') @ At(0, .4, .05) @ Matrix.Scale(.46, 4), lambda: relief(heartz, 'moss', rough=.03)) for a in (45, 135, 225, 315)]; ball(0, .1, .1, 'herb', .2)
@wear('mat', 'dead_rose')
def _():
    path(bend([(.1, .3, 0), (-.1, -.3, 0), (.15, -.92, 0)]), .05, 'darkwood'); leaf(-.05, -.35, .13, .4, 70, 'moss'); leaf(.0, -.55, .13, .4, -65, 'moss'); [rod((x, y, .05), (x + s * .12, y + .06, .08), .035, 'darkwood', .005) for x, y, s in ((-.08, -.2, -1), (.03, -.65, 1))]
    ball(0, .42, .38, 'red', 0, (1, 1, .8)); [sub(At(0, .42, .1 + i * .06) @ Rot(i * 74, 'Z') @ At(0, .2 - i * .025, 0), lambda i=i: ball(0, 0, .26 - i * .022, 'redcloth' if i % 2 else 'flesh', 0, (1.1, .6, .6))) for i in range(9)]
@wear('mat', 'wheat')
def _():
    for i in range(7):
        a = (i - 3) * .15; tip = np.array([math.sin(a) * 1.2, .5 - abs(a) * .3]); rod((-a * .3, -.9, .03 * i), (*tip, .03 * i), .03, 'straw')
        for k in range(5): x, y = tip + np.array([a * .5, 1]) * (k - 1) * .11; [ball(x + s * .06, y, .075, 'cheese', .05 + .03 * i, (.7, 1.3, .7)) for s in (-1, 1)]
    ring(0, -.38, .2, .07, 'redleather', .1, 80)
@wear('mat', 'garlic')
def _(): [relief(lambda X, Y, s=s: ell(X, Y, s * .3, -.3, .36, .52 - abs(s) * .06, .5 - abs(s) * .12), 'white', rough=.03) for s in (-1, 0, 1)]; path(bend([(0, .1, .2), (.03, .5, .15), (-.1, .9, .1)]), .16, 'paper', .05); [path([(x, -.82, .1), (x * 1.6, -.95, .15)], .025, 'straw') for x in (-.15, 0, .15)]
@wear('mat', 'chestnuts')
def _():
    for x, y, s, a in ((-.38, -.35, .8, 12), (.42, -.42, .72, -20), (0, .28, .85, 4)): sub(At(x, y, .1 * s) @ Rot(a, 'Z') @ Matrix.Scale(s, 4), lambda: (relief(lambda X, Y: smax(ell(X, Y, 0, -.06, .52, .42, .42), cap(X, Y, 0, .1, 0, .46, .28, .05, .3), k=.06), 'nut', -.7, .7, -.6, .7), relief(lambda X, Y: np.where(Y < -.2 + .3 * X * X, ell(X, Y, 0, -.06, .53, .43, .44), -9), 'tan', -.7, .7, -.6, .7), shine(-.18, .1, .42, .8)))
@wear('mat', 'raw_meat')
def _():                                                                  # a T-bone steak
    z = lambda X, Y, k=0: smax(ell(X, Y, -.05, .3, .82 - k, .5 - k, .35), ell(X, Y, .1, -.3, .5 - k, .6 - k, .35), k=.06); relief(z, 'fat', rough=.04); relief(lambda X, Y: z(X, Y, .09) + .06, 'meat', rough=.06)
    path(bend([(-.7, .45, .36), (-.1, .5, .44), (.55, .42, .36)]), .07, 'bone'); path(bend([(-.1, .5, .44), (.02, .0, .44), (-.02, -.4, .4)]), .06, 'bone', .03); [path(bend(p), .025, 'fat') for p in ([(.2, .25, .42), (.35, .1, .41), (.3, -.1, .41)], [(-.55, .25, .38), (-.4, .1, .4), (-.25, .15, .42)], [(.2, -.35, .41), (.3, -.5, .38)])]
@wear('mat', 'heart_organ')
def _(): sub(Rot(-14, 'Z') @ At(0, -.12, 0), lambda: (relief(lambda X, Y: heartz(X * 1.05, Y), 'meat', rough=.08), path(bend([(.05, .3, .3), (.0, .7, .2), (.3, .95, .1)]), .15, 'redleather'), path([(-.25, .4, .3), (-.32, .85, .15)], .12, 'lapis'), [path(bend(p), .03, 'red') for p in ([(0, .2, .5), (-.2, -.1, .5), (-.1, -.45, .35)], [(.1, .2, .5), (.3, -.05, .45), (.2, -.35, .35)])]))
@wear('mat', 'troll_teeth')
def _(): [sub(At(x, y, z) @ Rot(a, 'Z'), lambda: (lathe([(.16, .5), (.2, .25), (.18, 0), (.08, -.4), (.01, -.62)], 'bone', 16), ball(0, .5, .17, 'oldbone', 0, (1, .5, 1)))) for x, y, z, a in ((-.45, .1, 0, 20), (.05, .25, .1, -8), (.5, -.05, 0, -30), (-.1, -.4, .3, 75))]
@wear('mat', 'antler')
def _(): path(bend([(-.35, -.85, 0), (-.15, -.35, .1), (.05, .2, .1), (.0, .9, 0)]), .15, 'oldbone', .03); [path(bend([(x, y, .1), (x + s * .3, y + .1, .12), (x + s * .45, y + .45, .05)]), .1, 'oldbone', .015) for x, y, s in ((-.2, -.45, 1), (0, .05, -1), (.06, .2, 1))]; ball(-.37, -.85, .2, 'bone', 0, (1, .6, 1), .2)
@wear('mat', 'claws')
def _(): [path(bend([(x, .5 - abs(x) * .3, .1), (x + .12, .0, .2), (x + .02, -.55 + abs(x) * .3, .1)]), .16, 'obsidian', .01) for x in (-.6, -.05, .5)]; [ball(x, .55 - abs(x) * .3, .2, 'hide', .1, (1, .8, 1), .2) for x in (-.6, -.05, .5)]
@wear('mat', 'bat_wing')
def _(): sub(At(-.85, .2, 0), lambda: (slab([(0, .3), (.5, .55), (1.65, .4), (1.5, -.15), (1.25, -.05), (1.1, -.55), (.8, -.3), (.55, -.75), (.35, -.2), (.05, -.1)], 'darkleather', .05, 0, .01), [path([(.45, .5, .05), (*p, .05)], .05, 'hide', .015) for p in ((1.65, .4), (1.5, -.15), (1.1, -.55), (.55, -.75))], rod((0, .15, .05), (.5, .55, .05), .08, 'hide')))
@wear('mat', 'spider_legs')
def _(): [sub(At(x, -.1, .05 * i) @ Rot(a, 'Z'), lambda: (path([(-.1, -.8, 0), (-.3, 0, .1), (.15, .75, .1)], .1, 'obsidian', .05), path([(.15, .75, .1), (.4, .3, .05)], .05, 'obsidian', .01), ball(-.3, 0, .12, 'coal', .1))) for i, (x, a) in enumerate(((-.35, 12), (.1, -2), (.5, -16)))]; ring(-.05, -.6, .34, .06, 'web', .15, 76)
@wear('mat', 'cobweb')
def _():
    n = 8; [rod((0, 0, 0), (.92 * math.cos(k * math.pi / 4 + .2), .92 * math.sin(k * math.pi / 4 + .2), 0), .03, 'web') for k in range(n)]
    for r in (.25, .48, .72): path([((r * (1 if k % 2 == 0 else .82)) * math.cos(k * math.pi / 8 + .2), (r * (1 if k % 2 == 0 else .82)) * math.sin(k * math.pi / 8 + .2), .02) for k in range(17)], .028, 'web')
    ball(.2, -.12, .15, 'obsidian', .1)
@wear('mat', 'snake_skin')
def _(): z = lambda X, Y: np.where(np.abs(X - .35 * np.sin(Y * 3.4)) < .3 * np.clip((.95 - np.abs(Y)) * 3, 0, 1), .25 + .05 * np.abs(np.sin((X + Y) * 14) * np.sin((X - Y) * 14)), -9); relief(z, 'snake', res=100); relief(lambda X, Y: np.where(np.abs(X - .35 * np.sin(Y * 3.4)) < .07 * (1 + np.sin(Y * 20)), z(X, Y) + .02, -9), 'darkwood', res=100)
@wear('mat', 'fish')
def _(): sub(Rot(24, 'Z'), lambda: (relief(lambda X, Y: ell(X, Y, -.1, 0, .72, .36, .3) + scales(None, Y, X, .16, .13, .04) * (X > -.45), 'fish', rough=.01, res=100), slab([(.5, 0), (.95, .38), (.82, 0), (.95, -.38)], 'fish', .06, .05, .01), slab([(-.2, .32), (.1, .56), (.3, .26)], 'fish', .05, .05, .01), ball(-.55, .08, .08, 'white', .24), path([(-.4, .24, .24), (-.34, 0, .3), (-.4, -.24, .24)], .025, 'dark plate')))
@wear('mat', 'eggs')
def _(): [ball(x, y, .36, m, z, (.82, 1.1, .82)) for x, y, z, m in ((-.4, -.1, 0, 'white'), (.4, -.05, 0, 'turq'), (0, .1, .25, 'bread'))]; q = random.Random(3); [path([(a, -.55 + q.uniform(-.2, .15), .5), (a + q.uniform(-.4, .4), -.6 + q.uniform(-.25, .2), .6)], .04, 'straw' if i % 2 else 'wood') for i, a in enumerate(np.linspace(-.7, .7, 26))]
@wear('mat', 'dragon_egg')
def _(): relief(lambda X, Y: ell(X, Y, 0, -.05 - .0 * Y, .62 - .1 * np.clip(Y, -1, 1), .9, .5) + scales(None, X, Y, .24, .2, .08) - .03, 'dragon', rough=.01, res=100); shine(-.22, .4, .5)
@wear('mat', 'honeycomb')
def _():
    pts = [(x * .42 + (y % 2) * .21, y * .37) for y in range(-2, 3) for x in range(-2, 3) if abs(x * .42 + (y % 2) * .21) < .75]; [o.__setattr__('location', (x, y, 0)) for x, y in pts for o in (slab(ngon(6, .27), 'cheese', .3, 0, .01), slab(ngon(6, .17), 'amber', .05, .15, 0))]; path([(.1, -.75, .3), (.1, -.92, .3)], .1, 'amber', .06)
@wear('mat', 'cheese')
def _(): sub(LEAN(32, -20), lambda: (lambda o: o)(slab([(-.8, -.45), (.8, -.45), (.8, .1), (-.8, .1)], 'cheese', .9, 0, .03))); [ball(x, y, r, 'nut', .52, (1.2, .8, .3)) for x, y, r in ((-.35, -.3, .12), (.1, -.1, .09), (.4, -.42, .13))]
@wear('mat', 'bread')
def _(): sub(Rot(24, 'Z'), lambda: (relief(lambda X, Y: ell(X, Y, 0, 0, .9, .46, .45), 'bread', rough=.05), [path(bend([(x - .1, .22, .38), (x, 0, .47), (x + .12, -.2, .4)]), .05, 'fat') for x in (-.5, -.16, .18, .5)]))
@wear('mat', 'ink_and_quill')
def _(): lathe([(.45, -.88), (.48, -.8), (.45, -.35), (.2, -.2), (.2, -.05)], 'oil', 24, -.2); ring(-.2, -.05, .22, .05, 'gold', tilt=80); sub(At(-.18, .0, .1) @ Rot(-34, 'Z'), lambda: (ridge([(.2, .02, .02), (.4, .15, .06), (.8, .2, .08), (1.1, .02, .02)], 'feather'), rod((0, -.05, .06), (0, 1.0, .1), .025, 'white')))
@wear('mat', 'book_pages')
def _(): [box(.03 * i, -.1 + .02 * i, 1.1, 1.4, 'paper', .05, .06 * i, .01, a) for i, a in enumerate((14, -8, 3))]; [box(-.05 + .04 * (i % 2), .42 - i * .18, .7 - .12 * (i % 3), .04, 'ink', .02, .17, 0, 3) for i in range(6)]
@wear('mat', 'spell_scroll')
def _(): sub(Rot(38, 'Z'), lambda: (rod((-.8, 0, 0), (.8, 0, 0), .3, 'paper'), [ball(s * .84, 0, .16, 'gold') for s in (-1, 1)], box(0, 0, .2, .64, 'redcloth', .62, 0, .08), ball(0, 0, .16, 'red', .3, (1, 1, .5))))
@wear('mat', 'silk_bolt')
def _(): sub(LEAN(18, -34) @ Rot(10, 'Z'), lambda: (rod((-.75, 0, 0), (.75, 0, 0), .42, 'purple cloth'), rod((-.9, 0, 0), (.9, 0, 0), .12, 'wood'), slab([(-.7, 0), (.7, 0), (.72, -.75), (-.68, -.8)], 'purple cloth', .06, .4, .02), box(.02, -.7, 1.38, .07, 'gold cloth', .08, .41, .01, 2)))
@wear('mat', 'buttons')
def _(): [(disc(r, m, .12, x, y, z), ring(x, y, r - .05, .05, m, z + .06), [ball(x + a, y + b, .05, 'black', z + .07) for a in (-.08, .08) for b in (-.08, .08)]) for x, y, r, z, m in ((-.38, .3, .42, 0, 'bone'), (.42, .18, .36, .1, 'redleather'), (-.1, -.45, .4, .2, 'gold plate'))]
@wear('mat', 'needle_and_pins')
def _(): ball(0, -.3, .58, 'redcloth', 0, (1.2, .8, .9)); [ring(0, -.3, .5, .03, 'straw', .1, a, 'Y') for a in (0, 50, -50, 90)]; [(rod((x * .5, -.1, .3), (x, y, .35), .03, 'steel'), ball(x, y, .09, m, .35)) for x, y, m in ((-.6, .6, 'pearl'), (-.15, .85, 'ruby'), (.35, .7, 'sapphire#2'), (.7, .35, 'gold'))]
@wear('mat', 'soap')
def _(): sub(LEAN(32, -28), lambda: box(0, -.15, 1.3, .5, 'jade', .8, 0, .16)); [ball(x, y, r, 'pearl', .6) for x, y, r in ((-.3, .4, .2), (.1, .55, .14), (.35, .35, .1), (-.55, .25, .1))]
@wear('mat', 'moon_stones')
def _(): [ball(x, y, r, 'pearl', z, (1, .85, .7), .08) for x, y, r, z in ((-.4, -.35, .42, 0), (.42, -.4, .38, 0), (0, .15, .42, .1))]; relief(moonz, 'aqua#2', z=.25, at=(0, .15), s=.24)
@wear('mat', 'magnet_ore')
def _(): chunk(0, -.1, .7, 'blackiron', 8); q = random.Random(2); [rod((.6 * math.cos(a), -.1 + .6 * math.sin(a), .2), (q.uniform(.8, .95) * math.cos(a), -.1 + q.uniform(.8, .95) * math.sin(a), .25), .05, 'steel', .01) for a in np.linspace(0, 6.283, 22)[:-1]]

# ------------------------------------------------------------------ rings
def solitaire(name, metal, col, out=None, s=.4, y=.45, **k):
    @wear('ring', name)
    def _(): band(metal); setting(metal, r=.32); cutgem(col, 0, y, s, .16, out, **k)
SQ4 = [(-.75, -.85), (.75, -.85), (.85, -.75), (.85, .75), (.75, .85), (-.75, .85), (-.85, .75), (-.85, -.75)]
solitaire('amethyst_oval', 'gold', 'amethyst', ngon(10, .95, .7), .5); solitaire('topaz_square', 'steel', 'topaz', SQ4, .42, step=True); solitaire('big_diamond', 'gold', 'diamond', ngon(10, .95), .5); solitaire('rose_heart', 'gold', 'rose', heart2(), .48)
solitaire('aquamarine', 'steel', 'aqua', [(-.95, 0), (-.5, .5), (.5, .5), (.95, 0), (.5, -.5), (-.5, -.5)], .56); solitaire('onyx_coffin', 'blackiron', 'onyx', [(-.35, -.95), (.35, -.95), (.65, .35), (.35, .95), (-.35, .95), (-.65, .35)], .52, step=True); solitaire('peridot_drop', 'bronze', 'peridot', [(0, .95), (.4, .3), (.62, -.25), (.4, -.75), (-.4, -.75), (-.62, -.25), (-.4, .3)], .5)
@wear('ring', 'plain_gold')
def _(): ring(0, -.05, .6, .17, 'gold')
@wear('ring', 'jade_band')
def _(): ring(0, -.05, .56, .22, 'jade')
@wear('ring', 'iron_nut')
def _(): relief(lambda X, Y: np.where((np.maximum.reduce([np.abs(X * math.cos(a) + Y * math.sin(a)) for a in (0, 1.0472, 2.0944)]) < .72) & (np.hypot(X, Y) > .42), .3 - .5 * np.maximum(np.hypot(X, Y) - .66, 0), -9), 'iron', res=100, rough=.02); [ring(0, 0, .42, .03, 'black', z) for z in (.1, .2)]
@wear('ring', 'braided_leather')
def _(): [path([((.58 + .1 * math.cos(9 * a + p)) * math.cos(a), -.05 + (.58 + .1 * math.cos(9 * a + p)) * math.sin(a), .1 * math.sin(9 * a + p)) for a in np.linspace(0, 6.29, 60)], .085, m) for m, p in (('leather', 0), ('tan', 2.1), ('darkleather', 4.2))]
@wear('ring', 'spider')
def _(): band('blackiron'); ball(0, .38, .26, 'obsidian', .15, (.9, 1.1, .8)); ball(0, .7, .15, 'obsidian', .15); cutgem('ruby', 0, .38, .14, .33); both(lambda s: [path([(s * .1, .6 - i * .08, .15), (s * .42, .85 - i * .22, .25), (s * .6, .55 - i * .26, .1)], .045, 'blackiron', .015) for i in range(4)])
@wear('ring', 'dragon')
def _(): path([(.58 * math.cos(a), -.2 + .58 * math.sin(a), 0) for a in np.linspace(1.9, 7.4, 30)], .15, 'dragon', .03); sub(At(-.05, .42, .1), lambda: (relief(lambda X, Y: smax(ell(X, Y, 0, 0, .3, .24, .3), ell(X, Y, -.3, -.06, .26, .14, .24), k=.05), 'dragon', -.7, .5, -.4, .4, rough=.05), [path(bend([(.1, y, .2), (.35, y + .16, .2), (.55, y + .12, .1)]), .07, 'bone', .01) for y in (.08, -.05)]))
@wear('ring', 'little_crown')
def _(): band('gold', .09); lathe([(.32, .15), (.38, .45)], 'gold', 28, squash=.7); [slab([(x - .11, .42), (x + .11, .42), (x * 1.2, .85 - abs(x) * .3)], 'gold', .06, .26 - .4 * abs(x), .01) for x in (-.27, 0, .27)]; [ball(x, .3, .065, m, .3 - .4 * abs(x)) for x, m in ((-.2, 'sapphire#2'), (0, 'ruby'), (.2, 'emerald'))]
@wear('ring', 'gold_skull')
def _(): band('gold', .11); skull('gold', 0, .36, .56, .12); both(lambda s: path(bend([(s * .2, .55, .1), (s * .45, .6, .1), (s * .5, .92, .1)]), .08, 'gold', .01))
@wear('ring', 'rose')
def _(): band('bronze', .08); ball(0, .42, .3, 'red', .05); [sub(At(0, .42, .1 + i * .04) @ Rot(i * 74, 'Z') @ At(0, .16 - i * .02, 0), lambda i=i: ball(0, 0, .2 - i * .018, 'redcloth' if i % 2 else 'flesh', 0, (1.1, .6, .6))) for i in range(7)]; both(lambda s: leaf(s * .2, .2, .12, .36, -s * 75, 'herb'))
@wear('ring', 'leafy_twig')
def _(): path([((.56 + .05 * math.sin(5 * a)) * math.cos(a), -.08 + (.56 + .05 * math.sin(5 * a)) * math.sin(a), 0) for a in np.linspace(0, 6.4, 40)], .08, 'wood'); [leaf(.56 * math.cos(a), -.08 + .56 * math.sin(a), .13, .4, math.degrees(a) - 90 + b, 'herb') for a, b in ((1.2, 40), (1.9, -40), (.3, 50), (2.9, -40), (4.2, 40), (5.3, -30))]; [ball(x, y, .09, 'red', .15) for x, y in ((-.05, .5), (.1, .58))]
@wear('ring', 'claw_and_pearl')
def _(): band('bronze'); ball(0, .46, .27, 'pearl', .1); shine(-.08, .56, .34, .6); [path(bend([(.12 * math.cos(a), .2, .05), (.38 * math.cos(a), .45 + .1 * math.sin(a), .15), (.2 * math.cos(a), .5 + .26 * math.sin(a), .36)]), .07, 'bronze', .015) for a in (.5, 2.64, 4.71, 1.57)]
@wear('ring', 'spiked')
def _(): ring(0, 0, .56, .15, 'steel'); around(9, lambda: rod((0, .62, 0), (0, .98, 0), .11, 'steel', .008))
@wear('ring', 'sun')
def _(): band('gold', .09); sub(At(0, .4, .08) @ Matrix.Scale(.52, 4), lambda: (slab(star(12, 1, .6), 'gold', .1, 0, .01), ball(0, 0, .52, 'gold', .05, (1, 1, .5)))); cutgem('topaz', 0, .4, .2, .2)
@wear('ring', 'moon')
def _(): band('steel', .09); relief(moonz, 'pearl', at=(0, .42), s=.48, z=.05); cutgem('sapphire', .13, .47, .13, .15)
@wear('ring', 'frost')
def _(): band('ice'); [crystal('aqua', x, y, .11, h, a, .1) for x, y, h, a in ((0, .55, .4, 0), (-.24, .45, .3, 32), (.24, .45, .3, -32), (-.4, .28, .2, 62), (.4, .28, .2, -62))]
@wear('ring', 'burning')
def _(): ring(0, -.12, .54, .15, 'coal'); [ball(.54 * math.cos(a), -.12 + .54 * math.sin(a), .07, 'lava', .13, (1.3, 1, .5)) for a in np.linspace(0, 6.283, 9)[:-1]]; relief(flamez(.55), 'flame', z=.05, at=(0, .48), s=.8); relief(flamez(.34), 'flame2', z=.2, at=(0, .4), s=.8)
@wear('ring', 'armored')
def _(): ring(0, -.05, .56, .12, 'iron'); [sub(At(0, -.05, 0) @ Rot(a, 'Z'), lambda: slab([(-.2, .5), (.2, .5), (.26, .82), (0, .9), (-.26, .82)], 'plate', .2, .08, .03)) for a in range(0, 360, 45)]
@wear('ring', 'poison_locket')
def _(): band('bronze'); ball(0, .4, .36, 'bronze', 0, (1.1, 1, .5)); ball(0, .4, .26, 'acid', .1, (1.1, 1, .4)); ring(0, .4, .29, .045, 'gold', .14); skull('bone', 0, .41, .26, .2)
@wear('ring', 'wedding_pair')
def _(): ring(-.24, -.1, .46, .1, 'gold', 0, 24, 'Y'); ring(.26, .08, .46, .1, 'steel', .08, -20, 'Y')
@wear('ring', 'barbed_wire')
def _(): [path([((.58 + .05 * math.cos(12 * a + p)) * math.cos(a), (.58 + .05 * math.cos(12 * a + p)) * math.sin(a), .05 * math.sin(12 * a + p)) for a in np.linspace(0, 6.29, 60)], .045, 'iron') for p in (0, math.pi)]; around(7, lambda: [rod((-.02, .58, .05), (x, .58 + y, .1), .04, 'steel', .006) for x, y in ((-.16, .28), (.16, .26), (.08, -.22))])
@wear('ring', 'opal')
def _(): band('steel', .08); ball(0, .42, .36, 'pearl', 0, (1.25, .9, .6)); [ball(x, .42 + y, .1, m, .19, (1.2, .8, .3)) for x, y, m in ((-.2, .06, 'turq'), (.05, -.1, 'rose#2'), (.2, .08, 'aqua#3'), (-.05, .14, 'jade'))]; ring(0, .42, .4, .045, 'steel', .02, sy=.76)
@wear('ring', 'gear')
def _(): relief(lambda X, Y: np.where((np.hypot(X, Y) > .42) & (np.hypot(X, Y) < np.where(np.sin(np.arctan2(Y, X) * 10) > 0, .88, .7)), .25, -9), 'bronze', res=110, rough=.02); ring(0, 0, .45, .06, 'gold', .2)
@wear('ring', 'bat')
def _(): band('blackiron'); sub(At(0, .42, .1) @ Matrix.Scale(1.7, 4), lambda: wings(0, .5, .22, 'dark plate')); ball(0, .45, .16, 'blackiron', .2, (1, 1.2, 1)); cutgem('ruby', 0, .42, .15, .34)
@wear('ring', 'two_snakes')
def _(): [path([(s * .56 * math.cos(a), -.2 + .56 * math.sin(a), .1 * s) for a in np.linspace(-1.2, 1.9, 18)], .1, m, .07) for s, m in ((1, 'gold'), (-1, 'steel'))]; ball(-.2, .4, .15, 'gold', .15, (1.3, .9, .8)); ball(.2, .4, .15, 'steel', .15, (1.3, .9, .8)); cutgem('emerald', 0, .56, .2, .2)
@wear('ring', 'amber_bug')
def _(): band('gold'); ball(0, .4, .38, 'amber', 0, (1.05, 1, .6)); ball(0, .36, .09, 'ink', .22, (1, 1.5, .4)); ball(0, .53, .06, 'ink', .22); both(lambda s: [rod((0, .4 - i * .07, .24), (s * .18, .45 - i * .12, .24), .02, 'ink') for i in range(3)]); shine(-.16, .56, .2, .7)

# ------------------------------------------------------------------ amulets
def pend(name, metal, f, s=.58, y=-.36, top=.2, beads=False):
    @wear('amulet', name)
    def _(): chainlet(metal, top, beads); sub(At(0, y, 0) @ Matrix.Scale(s, 4), f)
def framed(col, out, metal, step=False): return lambda: (slab([(x * 1.0, y * 1.0) for x, y in out], metal, .2, -.05, .04), cutgem(col, 0, 0, .78, .04, out, step=step))
pend('sapphire_star', 'steel', lambda: (slab(star(8, 1, .6), 'steel', .2, 0, .03), cutgem('sapphire', 0, 0, .55, .1))); pend('emerald_step', 'gold', framed('emerald', [(-.5, -1), (.5, -1), (.75, -.75), (.75, .75), (.5, 1), (-.5, 1), (-.75, .75), (-.75, -.75)], 'gold', True)); pend('amethyst_point', 'steel', lambda: (crystal('amethyst', 0, -.15, .36, .95, 180, .1), lathe([(.42, .35), (.3, .75)], 'steel', 20)), .62)
pend('diamond_drop', 'gold', framed('diamond', [(0, 1), (.42, .3), (.68, -.25), (.45, -.75), (0, -.95), (-.45, -.75), (-.68, -.25), (-.42, .3)], 'gold'), .62); pend('onyx_kite', 'blackiron', framed('onyx', [(0, 1), (.65, .3), (0, -1), (-.65, .3)], 'blackiron'), .62); pend('rose_heart', 'gold', lambda: cut(heart2(), 'rose', .5), .62)
pend('ankh', 'gold', lambda: (ring(0, .5, .32, .13, 'gold', sy=1.25), box(0, -.42, .26, 1.1, 'gold', .2, 0, .05), box(0, -.05, 1.2, .26, 'gold', .2, .02, .05)), .6)
pend('bat', 'blackiron', lambda: (sub(Matrix.Scale(2, 4), lambda: wings(0, .5, .3, 'dark plate')), ball(0, 0, .28, 'blackiron', .15, (.8, 1.3, .8)), both(lambda s: slab([(s * .06, .3), (s * .26, .3), (s * .22, .62)], 'blackiron', .1, .15, .01))), .66)
pend('scarab', 'gold', lambda: (ball(0, -.15, .62, 'lapis', 0, (.9, 1.15, .6)), ball(0, .6, .32, 'gold', 0, (1.2, .7, .8)), rod((0, .4, .38), (0, -.8, .28), .05, 'gold'), both(lambda s: [path([(s * .4, y, .1), (s * .85, y + d, .1), (s * .95, y + d - .25, 0)], .08, 'gold', .04) for y, d in ((.35, .3), (-.1, .1), (-.5, -.1))])))
pend('coiled_snake', 'bronze', lambda: (swirl(.8, 2.2, 1.2, 0, .16, 'snake', .1), ball(.3, .8, .2, 'snake', .1, (1.3, .9, .9))), .62); pend('axe', 'leather', lambda: (rod((0, -1, 0), (0, 1, 0), .1, 'wood'), both(lambda s: slab([(s * .08, .7), (s * .75, .95), (s * .9, .4), (s * .7, -.1), (s * .08, .15)], 'plate', .16, .05, .05)), box(0, .42, .3, .5, 'iron', .3, 0, .04)), .6, beads=True)
pend('hammer', 'chain', lambda: (rod((0, .8, 0), (0, -.1, 0), .15, 'darkleather'), box(0, -.4, 1.35, .66, 'plate', .5, 0, .1), box(0, -.4, .3, .7, 'gold', .54, 0, .03)), .6); pend('tiny_sword', 'steel', lambda: (blade(.1, -1, prof(0, .2, .8, .16, 1, 0)), box(0, .18, .9, .16, 'gold', .2, 0, .03), rod((0, .2, 0), (0, .7, 0), .1, 'redleather'), ball(0, .8, .16, 'gold')), .62)
pend('horseshoe', 'leather', lambda: (path([(.62 * math.cos(a), -.1 + .8 * math.sin(a), 0) for a in np.linspace(2.2 + 2.1, 2.2 + 2.1 - 5.5, 26)][::-1], .2, 'iron'), [ball(.62 * math.cos(a), -.1 + .8 * math.sin(a), .06, 'black', .18) for a in (.1, .8, 2.3, 3.0, 3.8, 5.6)]), .58, beads=True)
pend('hourglass', 'gold', lambda: (lathe([(.5, -.8), (.45, -.5), (.08, 0), (.45, .5), (.5, .8)], 'glass', 24), lathe([(.42, -.8), (.36, -.55), (.03, -.3)], 'cheese', 24), [box(0, y, 1.3, .18, 'gold', .8, 0, .05) for y in (-.85, .85)], both(lambda s: rod((s * .56, -.8, .1), (s * .56, .8, .1), .07, 'gold'))), .54); pend('bell', 'bronze', lambda: (lathe([(.78, -.6), (.6, -.35), (.45, .2), (.3, .6), (.1, .72)], 'gold', 28), ball(0, -.72, .2, 'iron', .1), ring(0, -.45, .67, .05, 'bronze', tilt=84)), .6)
pend('sea_shell', 'straw', lambda: (relief(lambda X, Y: np.where((np.hypot(X, Y + .7) < 1.5) & (np.abs(np.arctan2(X, Y + .8)) < .75), .3 + .09 * np.cos(np.arctan2(X, Y + .8) * 22) - .12 * np.hypot(X, Y), -9), 'pearl', rough=.01, res=100), ball(0, -.72, .25, 'pearl', .1)), .62); pend('chestnut', 'gold', lambda: (relief(lambda X, Y: smax(ell(X, Y, 0, -.1, .85, .72, .6), cap(X, Y, 0, .1, 0, .85, .45, .05, .45), k=.06), 'nut'), relief(lambda X, Y: np.where(Y < -.35 + .3 * X * X, ell(X, Y, 0, -.1, .86, .73, .62), -9), 'tan'), shine(-.3, .15, .6, 1.4), lathe([(.3, .62), (.16, .9)], 'gold', 16)), .6)
pend('oak_leaf', 'bronze', lambda: (relief(lambda X, Y: np.where(np.abs(X) < (.42 + .22 * np.sin(Y * 11 + 1.2)) * np.sqrt(np.clip(1 - Y * Y, 0, 1)), .15, -9), 'golden~11', res=100), rod((0, -1.0, .12), (0, .8, .16), .05, 'bronze'), [path([(0, y, .17), (s * .4, y + .25, .16)], .03, 'bronze') for y in (-.45, -.05, .35) for s in (-1, 1)]), .62)
pend('ice_flake', 'steel', lambda: around(6, lambda: (rod((0, 0, 0), (0, 1, 0), .09, 'ice'), both(lambda s: rod((0, .5, 0), (s * .3, .82, 0), .07, 'ice')))), .6); pend('living_flame', 'blackiron', lambda: (relief(flamez(1), 'flame', z=0), relief(flamez(.62), 'flame2', z=.25, at=(0, -.2))), .62); pend('cogwheel', 'bronze', lambda: (gear(.95, 9, 'bronze'), ring(0, 0, .5, .07, 'gold', .1), cutgem('ruby', 0, 0, .34, .12)), .6)
pend('rune_stone', 'leather', lambda: (ball(0, 0, .85, 'stone', 0, (.8, 1.1, .4), .12), box(0, 0, .11, 1.05, 'rune', .05, .36, 0), box(.16, .3, .42, .1, 'rune', .05, .36, 0, 40), box(.16, -.1, .42, .1, 'rune', .05, .36, 0, 40)), .58, beads=True); pend('pentagram', 'iron', lambda: (ring(0, 0, .85, .1, 'iron'), [rod((.82 * math.cos(a), .82 * math.sin(a), .02 * i), (.82 * math.cos(a + 2.513), .82 * math.sin(a + 2.513), .05), .065, 'steel') for i, a in enumerate(math.pi / 2 + k * 1.2566 for k in range(5))]), .62)
pend('stag_skull', 'leather', lambda: (skull('oldbone', 0, -.25, 1.1), both(lambda s: (path(bend([(s * .25, .3, .1), (s * .6, .55, .1), (s * .7, 1.05, .05)]), .1, 'hide', .02), rod((s * .55, .5, .1), (s * .95, .7, .05), .07, 'hide', .02)))), .6, beads=True); pend('gold_skull', 'gold', lambda: (disc(.95, 'blackiron', .14), ring(0, 0, .9, .1, 'gold', .05), skull('gold', 0, 0, 1.15, .1)), .56)
pend('feathers', 'leather', lambda: [sub(At(x * .3, .6, z) @ Rot(180 + x * 24, 'Z'), lambda m=m: (ridge([(0, .03, .02), (.4, .2, .07), (1.1, .22, .08), (1.6, .02, .02)], m), rod((0, -.1, .06), (0, 1.4, .1), .035, 'white'))) for x, z, m in ((-1, 0, 'feather'), (1, 0, 'obsidian'), (0, .15, 'red plate'))], .56, beads=True)
pend('compass', 'gold', lambda: (disc(.92, 'gold', .2), disc(.74, 'white', .04, 0, 0, .12), slab([(0, .66), (.15, 0), (-.15, 0)], 'red', .05, .18, 0), slab([(0, -.66), (.15, 0), (-.15, 0)], 'dark plate', .05, .18, 0), ball(0, 0, .09, 'gold', .2)), .6); pend('toadstool', 'straw', lambda: (lathe([(.3, -.9), (.22, 0)], 'white', 18), ball(0, .1, .85, 'mushroom', 0, (1, .75, .8)), [ball(x, y, r, 'white', z) for x, y, r, z in ((-.4, .25, .16, .5), (.15, .4, .18, .5), (.5, .05, .13, .5), (-.05, -.02, .12, .66))]), .6)
pend('thunderbolt', 'steel', lambda: slab([(.3, 1), (-.6, -.05), (-.08, .0), (-.35, -1), (.6, .25), (.1, .2), (.6, 1)], 'bolt', .2, 0, .05), .62); pend('rosary', 'nut', lambda: (box(0, -.1, .22, 1.7, 'gold', .2, 0, .04), box(0, .25, 1.05, .22, 'gold', .2, 0, .04), ball(0, .25, .2, 'ruby', .1)), .56, beads=True); pend('little_shield', 'gold', lambda: (relief(lambda X, Y: shieldz(X, Y), 'blue plate'), box(0, 0, .16, 1.5, 'gold', .1, .3, .02), box(0, .3, 1.3, .16, 'gold', .1, .3, .02)), .64)
pend('crossed_bones', 'straw', lambda: [(rod((-s * .7, -.7, .05 * s), (s * .7, .7, .05 * s), .13, 'bone'), [ball(s * e * .72 + d * .1, e * .72 - s * d * .1, .18, 'bone', .05 * s) for e in (-1, 1) for d in (-1, 1)]) for s in (-1, 1)], .58, beads=True)
@wear('amulet', 'jade_beads')
def _(): n = 17; [ball(.74 * math.cos(a), .08 + .86 * math.sin(a), .1 + .05 * max(0, -math.sin(a)), 'jade' if i % 2 else 'gold', .05) for i, a in enumerate(np.linspace(math.pi * .9, math.pi * 2.1, n))]; ball(0, -.72, .24, 'jade', .15); shine(-.07, -.64, .36, .6)
@wear('amulet', 'gold_collar')
def _(): [relief(lambda X, Y, i=i: np.where((np.abs(np.hypot(X, (Y - .75) * .9) - (.62 + i * .26)) < .115) & (Y < .55), .2 - .03 * i, -9), m, -1.05, 1.05, -.95, .8, 90, at=(0, .05)) for i, m in enumerate(('gold plate', 'lapis', 'gold plate'))]; cutgem('ruby', 0, -.2, .22, .2)
# ------------------------------------------------------------------ belts
def belt(name, mat, h=.17, wave=0, rough=.03):
    def deco(f):
        @wear('belt', name)
        def _(): z = girdle(h, wave); skin(z, mat, rough=rough, b=BELT); f(z)
        return f
    return deco
def row(z, xs, f, dy=0, lift=0): [sub(At(x, lie(x) + dy, zat(z, x, lie(x)) + lift) @ Rot(14 * x, 'Z'), f) for x in xs]
X6 = (-.84, -.6, -.36, .36, .6, .84)
@belt('gold_square', 'darkleather')
def _(z): box(0, -.05, .52, .5, 'gold', .1, .44, .05); box(0, -.05, .34, .32, 'black', .05, .49, .02); cutgem('emerald', 0, -.05, .17, .5, SQ4, step=True); row(z, X6, lambda: box(0, 0, .09, .34, 'gold', .06, .02, .02))
@belt('horned_demon', 'redleather', .19)
def _(z): skull('oldbone', 0, -.06, .38, .42); both(lambda s: path(bend([(s * .14, .06, .4), (s * .36, .1, .42), (s * .42, .42, .36)]), .075, 'bone', .008)); row(z, X6, lambda: rod((0, 0, 0), (0, .02, .3), .08, 'steel', .008))
@belt('spine', 'darkleather', .1)
def _(z): row(z, np.linspace(-.88, .88, 11), lambda: (ball(0, 0, .095, 'oldbone', .05, (.75, 1.1, 1)), rod((0, .02, .06), (0, .28, .1), .055, 'bone', .012), rod((0, -.05, .06), (0, -.22, .08), .05, 'bone', .012)))
@belt('ivy', 'wood', .07)
def _(z): q = random.Random(4); [leaf(x, lie(x), .1, .3, q.uniform(-70, 70) + (180 if i % 2 else 0), 'herb', zat(z, x, lie(x)) + .02) for i, x in enumerate(np.linspace(-.9, .9, 22))]; row(z, (-.55, .1, .62), lambda: ball(0, 0, .08, 'red', .12))
@belt('double_strap', 'black cloth', .22)
def _(z): [skin(z, 'leather', lambda X, Y, d=d: np.abs(Y - .12 * X ** 2 + .05 - d) < .07, .04, b=BELT) for d in (-.12, .12)]; [(path([(x - .1, y - .1, .46), (x + .1, y - .1, .46), (x + .1, y + .1, .46), (x - .1, y + .1, .46), (x - .1, y - .1, .46)], .03, 'steel'), rod((x - .1, y, .48), (x + .12, y, .48), .025, 'steel')) for x, y in ((-.14, .08), (.14, -.18))]
@belt('throwing_knives', 'darkleather', .13)
def _(z): row(z, X6, lambda: (blade(.0, -.36, prof(0, .07, .6, .06, 1, 0), 'steel', z=.08), box(0, .03, .15, .05, 'bronze', .08, .08, .01), rod((0, .04, .08), (0, .26, .08), .045, 'blackiron'), ball(0, .29, .05, 'steel', .08))); buckle('bronze', .24, .34)
@belt('gold_coins', 'redcloth', .13)
def _(z): row(z, np.linspace(-.86, .86, 9), lambda: (disc(.12, 'gold', .04, 0, -.13, .06), ring(0, -.13, .1, .02, 'bronze', .08))); row(z, np.linspace(-.76, .76, 8), lambda: (disc(.12, 'gold', .04, 0, .05, .04), ring(0, .05, .1, .02, 'bronze', .06)))
@belt('wolf_fur', 'gray fur', .2, rough=.12)
def _(z): q = random.Random(3); [rod((x, lie(x) + y, zat(z, x, lie(x))), (x + q.uniform(-.05, .05), lie(x) + y - .14, zat(z, x, lie(x)) + .05), .055, 'gray fur', .006, 7) for y in (.18, .06, -.08) for x in np.linspace(-.92, .92, 34)]; disc(.2, 'bronze', .08, 0, -.05, .5); ring(0, -.05, .17, .03, 'gold', .54); [path(bend([(s * .06, .02, .56), (s * .1, -.08, .6), (s * .05, -.2, .56)]), .035, 'bone', .006) for s in (-1, 1)]
@belt('dragon_buckle', 'dragon', .18, rough=.06)
def _(z): sub(At(0, -.05, .42), lambda: (disc(.3, 'gold', .08), relief(lambda X, Y: smax(ell(X, Y, 0, .04, .2, .16, .2), ell(X, Y, 0, -.12, .12, .15, .18), k=.04), 'dragon', -.4, .4, -.4, .4, 100), both(lambda s: path(bend([(s * .1, .12, .12), (s * .24, .2, .12), (s * .26, .4, .06)]), .05, 'bone', .008))))
@belt('moon_silver', 'night', .16)
def _(z): sub(At(0, -.05, .42), lambda: (disc(.29, 'steel', .08), relief(moonz, 'pearl', z=.02, s=.26))); row(z, X6, lambda: slab(star(4, .1, .03), 'steel', .04, .03, 0))
@belt('laced_corset', 'redcloth', .3, rough=.02)
def _(z): skin(z, 'black', lambda X, Y: np.abs(X) < .13, .01, b=BELT); [path([(-.18, y, .47), (.18, y - .1, .47)], .025, 'white') for y in (.2, .07, -.06, -.19)]; [path([(.18, y, .48), (-.18, y - .1, .48)], .025, 'white') for y in (.2, .07, -.06, -.19)]; [skin(z, 'gold cloth', lambda X, Y, x=x: np.abs(np.abs(X) - x) < .02, .03, b=BELT) for x in (.24, .55, .85)]
@belt('iron_links', 'black', .06)
def _(z): row(z, np.linspace(-.8, .8, 6), lambda: (box(0, 0, .28, .38, 'iron', .08, .04, .04), box(0, 0, .15, .22, 'dark plate', .06, .07, .02), ball(0, 0, .045, 'steel', .11)))
@belt('trophy_teeth', 'hide', .11, rough=.06)
def _(z): row(z, np.linspace(-.88, .88, 12), lambda: path(bend([(0, -.04, .06), (.03, -.2, .1), (-.02, -.36, .06)]), .065, 'bone', .008)); row(z, np.linspace(-.8, .8, 11), lambda: ball(0, .06, .04, 'red', .03))
@belt('jailer_keys', 'leather', .15)
def _(z): buckle('iron', .28, .42); ring(-.55, -.12, .17, .03, 'iron', .42); [sub(At(-.55, -.24, .44) @ Rot(a, 'Z'), lambda: (rod((0, 0, 0), (0, -.24, 0), .03, m), box(.05, -.2, .1, .05, m, .04, 0, .005), ring(0, .02, .045, .02, m))) for a, m in ((-35, 'bronze'), (0, 'iron'), (32, 'gold'))]
@belt('bat_buckle', 'black cloth', .16)
def _(z): sub(At(0, -.05, .44) @ Matrix.Scale(.85, 4), lambda: (wings(0, .5, .3, 'steel'), ball(0, .02, .12, 'dark plate', .08, (.8, 1.3, .8)))); cutgem('ruby', 0, -.05, .1, .55)
@belt('blue_plates', 'leather', .14)
def _(z): row(z, np.linspace(-.78, .78, 5), lambda: (ball(0, 0, .2, 'blue plate', 0, (.95, 1.15, .4)), ring(0, 0, .17, .03, 'gold', .06, sy=1.2), cutgem('sapphire', 0, 0, .09, .08)))
@belt('bandage', 'paper', .2, rough=.02)
def _(z): [skin(z, 'paper', lambda X, Y, k=k: np.abs(Y - .12 * X ** 2 + .05 - .25 * np.sin(X * 1.5 + k)) < .06, .035 + .01 * k, b=BELT) for k in range(4)]; skin(z, 'red', lambda X, Y: np.hypot((X - .3) / 1.3, Y + .05) < .13 + .03 * np.sin(np.arctan2(Y + .05, X - .3) * 5), .075, b=BELT)
@belt('bone_and_rubies', 'darkleather', .15)
def _(z): row(z, np.linspace(-.8, .8, 5), lambda: (rod((-.1, 0, .06), (.1, 0, .06), .05, 'bone'), [ball(sx * .12, sy * .05, .06, 'bone', .06) for sx in (-1, 1) for sy in (-1, 1)])); row(z, (-.6, -.2, .2, .6), lambda: cutgem('ruby', 0, 0, .1, .03))
@belt('champion_lion', 'purple cloth', .22)
def _(z): sub(At(0, -.05, .4), lambda: (around(14, lambda: rod((0, .16, 0), (0, .4, 0), .07, 'gold', .015)), ball(0, 0, .24, 'gold', .05, (1, 1, .6)), ball(0, -.08, .1, 'bronze', .2), [ball(s * .17, .17, .07, 'gold', .1) for s in (-1, 1)])); row(z, (-.7, .7), lambda: (ball(0, 0, .19, 'gold', 0, (1, 1.1, .4)), cutgem('ruby', 0, 0, .11, .07)))
@belt('candles', 'hide', .12)
def _(z): row(z, X6, lambda: (lathe([(.06, -.2), (.055, .12)], 'wax', 14, z=.1), ball(0, .22, .05, 'flame', .1, (.8, 1.7, .8)), ball(0, .2, .03, 'flame2', .15, (.8, 1.5, .8)))); skull('bone', 0, -.05, .34, .44)

# ------------------------------------------------------------------ shoes
def shoes(name, x=0, y=0):
    def deco(f): WEAR['l_shoes_' + name] = (64, 64, lambda: sub(At(x, y, 0), lambda: pair(f))); return f
    return deco
def vamp(z, mat, x0=.05, lift=.05): relief(lambda X, Y: np.where((X > x0) & (Y > -.7), z(X, Y) + lift, -9), mat, -.2, .9, -.8, 0, 80, rough=.02)      # over the toes
@shoes('pirate_cuffs')
def _(): z = boot('darkleather', .42, 'black'); ball(-.22, .46, .4, 'leather', .05, (1, .42, .85)); ball(-.22, .56, .34, 'black', .08, (1, .2, .85)); box(.12, -.38, .16, .18, 'gold', .1, .36, .03); box(.12, -.38, .08, .09, 'black', .06, .4, .01)
@shoes('green_suede')
def _(): z = boot('green cloth', .1, 'tan'); shaft(z, .0, .14, 'moss', .05); [lace(z, [(.0, y), (-.12, y - .07)], .025, 'straw', .04) for y in (.0, -.14, -.28)]
@shoes('spiked')
def _(): z = boot('blackiron', .5, 'blackiron'); [rod((x, y, .3), (x + dx, y + dy, .42), .07, 'steel', .008) for x, y, dx, dy in ((-.4, .35, -.14, .08), (-.42, .05, -.14, .06), (.0, .3, .14, .08), (.0, .02, .16, .1), (.25, -.42, .06, .2), (.45, -.46, .12, .16), (.64, -.6, .24, .04))]; shaft(z, .42, .55, 'dark plate', .06)
@shoes('dragon_scale')
def _(): f = bootz(.6); z = boot('black cloth', .6, 'blackiron'); relief(lambda X, Y: np.where(Y > -.7, f(X, Y) + scales(None, X, Y, .17, .14, .08), -9), 'dragon', -.7, .8, -.7, .64, 100); [rod((.55, -.62, .3 - i * .16), (.8, -.7, .32 - i * .18), .055, 'bone', .008) for i in range(3)]
@shoes('chainmail')
def _(): f = bootz(.55); z = boot('leather', .55); relief(lambda X, Y: np.where(Y > -.64, f(X, Y) + .03 + .03 * np.sin(X * 30 + math.pi * np.floor(Y * 9)) * np.abs(np.sin(Y * 9 * math.pi)), -9), 'chain', -.7, .8, -.7, .6, 100); shaft(z, .44, .58, 'leather', .09)
@shoes('splinted')
def _(): z = boot('redleather', .6); [relief(lambda X, Y, x=x: np.where((np.abs(X - x) < .055) & (Y > -.25) & (Y < .52), z(X, Y) + .06, -9), 'steel', -.7, .3, -.4, .6, 90) for x in (-.38, -.22, -.06)]; [shaft(z, y, y + .07, 'darkleather', .09) for y in (.36, -.12)]; vamp(z, 'iron')
@shoes('split_toe')
def _(): z = boot('black cloth', .45, None); [shaft(z, y, y + .06, 'redcloth', .03) for y in (.36, .16, -.04, -.24)]; path([(.36, -.56, .34), (.68, -.6, .3)], .03, 'black'); box(.12, -.76, .9, .06, 'straw', .5, .06, .02)
@shoes('ice', 0, .02)
def _(): boot('ice', .45, 'aqua#1'); [crystal('aqua', x, y, .08, h, a, .3) for x, y, h, a in ((-.44, .42, .2, 25), (-.22, .5, .24, 0), (.0, .42, .2, -25), (.35, -.38, .16, -20), (.55, -.45, .14, -35))]
@shoes('burning')
def _(): z = boot('coal', .5, 'lava'); shaft(z, -.05, .02, 'lava', .02); [path(bend(p), .03, 'lava') for p in ([(-.35, .35, .28), (-.2, .15, .36), (-.3, -.1, .3)], [(.0, -.3, .36), (.2, -.45, .36), (.45, -.5, .3)])]; [relief(flamez(.3), 'flame' if i % 2 else 'flame2', z=.1 + .05 * i, at=(-.4 + i * .18, .62), s=.7) for i in range(3)]
@shoes('gold_plate')
def _(): z = boot('blackiron', .6, 'gold'); [shaft(z, .5 - i * .28, .72 - i * .28, 'gold plate', .06 - .01 * i) for i in range(3)]; [relief(lambda X, Y, i=i: np.where(np.abs(X - .02 - i * .19) < .085, z(X, Y) + .06 - .012 * i, -9), 'gold plate', -.2, .8, -.8, -.2, 80) for i in range(4)]; cutgem('sapphire', -.14, -.05, .13, .38)
@shoes('hobo')
def _(): z = boot('hide', .35, 'tan'); box(-.24, .1, .22, .2, 'green cloth', .04, .34, .01, 12); box(.24, -.46, .2, .16, 'redcloth', .04, .36, .01, -16); ball(.62, -.58, .13, 'fat', .2); ball(.62, -.58, .16, 'black', .12); shaft(z, .3, .38, 'straw', .02); path([(-.5, -.3, .2), (.0, -.35, .42)], .035, 'straw')
@shoes('chicken_feet')
def _(): lathe([(.13, -.6), (.11, .3)], 'cheese', 14, -.2); [ring(-.2, -.5 + i * .14, .12, .025, 'amber', tilt=80) for i in range(6)]; [path(bend([(-.2, -.6, .05), (x, -.62, z), (x * 1.5, -.78, z)]), .1, 'cheese', .05) for x, z in ((.3, .3), (.36, .05), (.3, -.2), (-.4, .1))]; [rod((x * 1.45, -.76, z), (x * 1.75, -.84, z), .05, 'bone', .008) for x, z in ((.3, .3), (.36, .05), (.3, -.2), (-.4, .1))]; q = random.Random(2); [ball(-.2 + q.uniform(-.24, .24), .5 + q.uniform(-.18, .2), .16, 'white fur', q.uniform(-.1, .2), bump=.3) for _ in range(14)]
@shoes('yeti_fluff')
def _():
    boot('white fur', .3, 'gray cloth', .2); q = random.Random(5); f = bootz(.3, .2)
    for _ in range(170):
        x, y = q.uniform(-.5, .62), q.uniform(-.68, .36); zz = zat(f, x, y)
        if zz > .08: rod((x, y, zz - .02), (x + q.uniform(-.06, .06), y - q.uniform(.1, .18), zz + .04), .055, 'white fur', .006, 6)
@shoes('snakeskin')
def _(): f = bootz(.6, .13, .02); z = boot('snake', .6, 'black', .13, .02); relief(lambda X, Y: f(X, Y) + .03 * np.abs(np.sin((X + Y) * 20) * np.sin((X - Y) * 20)), 'snake', -.7, .8, -.7, .64, 110); shaft(z, .5, .64, 'black cloth', .06); rod((-.46, -.5, .1), (-.62, -.46, .1), .035, 'steel'); sub(At(-.7, -.44, .1), lambda: slab(star(6, .14, .06), 'steel', .04, 0, 0))
@shoes('vampire_court', 0, .1)
def _(): boot('oil', -.2, None, .14, 0); box(-.2, -.82, .2, .24, 'red', .4, .06, .02); box(.22, -.75, .72, .05, 'red', .46, .06, .02); box(.08, -.38, .22, .2, 'steel', .08, .32, .03); cutgem('ruby', .08, -.38, .09, .37)
@shoes('mossy_stone')
def _(): sub(At(0, 0, 0), lambda: (chunk(-.22, .1, .38, 'rock', 3, 0, (.85, 1.35, .9), 22), chunk(.15, -.58, .42, 'rock', 6, .08, (1.35, .6, .9), 22), [ball(x, y, .12, 'moss', z, (1.5, .7, .7), .3) for x, y, z in ((-.3, .5, .2), (-.12, .54, .25), (.3, -.38, .3), (.1, -.36, .36))]))
@shoes('wrapped_bandages')
def _(): z = boot('paper', .45, 'hide'); [relief(lambda X, Y, k=k: np.where((np.abs(Y * .95 + X * .3 * (-1) ** k + .72 - k * .15) < .05) & (Y > -.68), z(X, Y) + .03, -9), 'white cloth', -.7, .8, -.72, .5, 90) for k in range(9)]; path(bend([(-.45, .2, .2), (-.65, .05, .2), (-.6, -.25, .2)]), .035, 'white cloth')
@shoes('steel_toe_work')
def _(): z = boot('tan', .3, 'black'); vamp(z, 'steel', .28); [lace(z, [(-.02 + d, y + .0), (-.16 + d, y - .06)], .024, 'redcloth', .04) for y, d in ((.16, 0), (.02, 0), (-.12, 0), (-.26, .04))]; shaft(z, .22, .34, 'leather', .05)
@wear('shoes', 'geta')
def _(): both(lambda s: sub(At(s * .44, 0, 0) @ Rot(-4 * s, 'Z'), lambda: (box(0, 0, .64, 1.75, 'wood', .16, 0, .1), [box(0, y, .6, .1, 'darkwood', .04, .09, .01) for y in (.45, -.45)], path(bend([(-.26, -.05, .1), (-.12, .3, .26), (0, .52, .1)]), .06, 'redcloth'), path(bend([(.26, -.05, .1), (.12, .3, .26), (0, .52, .1)]), .06, 'redcloth'))))

# ------------------------------------------------------------------ helmets
@wear('helmet', 'samurai')
def _():
    [relief(lambda X, Y, i=i: np.where((np.abs(Y + .25 + i * .2 + .25 * X * X) < .11) & (np.abs(X) > .42 - .02 * i) & (np.abs(X) < .68 + .08 * i), .42 - .1 * i + .1 * (Y + .3 + i * .2), -9), 'red plate', -1, 1, -1, .2, 90) for i in range(3)]; relief(lambda X, Y: np.where(Y > -.08, ell(X, Y, 0, -.08, .62, .72, .7) + .03 * np.cos(np.arctan2(X, Y + .3) * 18), -9), 'dark plate', res=90)
    box(0, -.1, 1.3, .13, 'gold plate', .2, .6, .04); ball(0, -.38, .4, 'black', .1, (1, .8, .6)); relief(lambda X, Y: np.where((np.abs(X) < .42) & (Y < -.42 + .1 * np.cos(X * 9)) & (Y > -.85 + .5 * X * X), .4, -9), 'red plate', -.6, .6, -1, 0, 90, rough=.03); both(lambda s: path(bend([(s * .08, .08, .75), (s * .4, .3, .7), (s * .55, .85, .5)]), .075, 'gold', .015)); disc(.13, 'gold', .08, 0, .08, .74)
@wear('helmet', 'plague_doctor')
def _():
    relief(lambda X, Y: ell(X, Y, 0, .0, .6, .8, .6), 'darkleather', rough=.04); path(bend([(0, -.05, .55), (.08, -.3, .85), (.2, -.62, .95), (.36, -.92, .9)]), .3, 'leather', .03); both(lambda s: (ring(s * .27, .16, .17, .05, 'bronze', .55), ball(s * .27, .16, .16, 'black', .5, (1, 1, .4))))
    lathe([(.98, .42), (.98, .47)], 'black cloth', 32, squash=.5); lathe([(.5, .44), (.46, .92)], 'black cloth', 30); lathe([(.51, .5), (.5, .62)], 'redcloth', 30)
@wear('helmet', 'jester_cap')
def _():
    relief(lambda X, Y: np.where(Y > -.35, ell(X, Y, 0, -.3, .6, .75, .6), -9), 'purple cloth', rough=.03); [(path(bend([(x * .3, .1, .2), (x * .8, .7 - abs(x) * .1, .2), (x * 1.25, .45 - abs(x) * .2, .2), (x * 1.3, .1, .2)] if x else [(0, .1, .3), (.0, .5, .3), (.05, .8, .3)]), .27, m, .05), ball(x * 1.3 or .05, .02 if x else .86, .11, 'gold', .2)) for x, m in ((-.68, 'redcloth'), (.68, 'green cloth'), (0, 'gold cloth'))]
    [slab([(x - .12, -.3), (x + .12, -.3), (x, -.62)], 'gold cloth', .06, .55 - .6 * x * x, .01) for x in (-.46, -.23, 0, .23, .46)]; box(0, -.32, 1.18, .12, 'gold', .3, .4, .04); [ball(x, -.64, .06, 'gold', .56 - .6 * x * x) for x in (-.46, -.23, 0, .23, .46)]
@wear('helmet', 'executioner_hood')
def _(): relief(lambda X, Y: smax(ell(X, Y, 0, .1, .56, .72, .6), cap(X, Y, 0, .5, .08, .95, .3, .05, .4), ell(X, Y, 0, -.6, .85, .36, .45), k=.08) + .03 * np.sin(X * 14) * (Y < -.3), 'redcloth', -1, 1, -.98, 1, rough=.04); both(lambda s: ball(s * .22, .12, .13, 'black', .52, (1.2, .8, .4))); [path([(-.05 + .02 * (i % 2), y, .6), (.06, y - .05, .6)], .02, 'black') for i, y in enumerate((-.1, -.2, -.3))]
@wear('helmet', 'pharaoh')
def _():
    stripe = lambda X, Y: np.hypot(X, Y - .3) * 7 % 1 < .5; f = lambda X, Y: np.where(np.abs(X) < .5 + .32 * np.clip(.7 - Y, 0, 1.5), smax(ell(X, Y, 0, .1, .75, .82, .55), ell(X, Y, 0, -.5, .95, .5, .4), k=.06), -9); relief(lambda X, Y: f(X, Y), 'gold plate', res=90); relief(lambda X, Y: np.where(stripe(X, Y), f(X, Y) + .03, -9), 'lapis', res=100); ball(0, -.12, .42, 'black', .42, (.95, 1.25, .7)); box(0, .38, .92, .12, 'gold', .2, .55, .04); path(bend([(0, .4, .65), (.0, .62, .8), (0, .78, .7)]), .09, 'gold', .06); ball(0, .8, .1, 'gold', .74)
@wear('helmet', 'turban')
def _(): relief(lambda X, Y: ell(X, Y, 0, 0, .8, .62, .6) + .07 * np.abs(np.sin((Y + .5 * np.abs(X)) * 11)), 'white cloth', res=90, rough=.03); ball(0, .55, .22, 'redcloth', .1); cutgem('ruby', 0, .02, .2, .66); ring(0, .02, .2, .05, 'gold', .66); [leaf(0, .15, .13, .8, a, m, .7) for a, m in ((-14, 'turq'), (12, 'feather'))]
@wear('helmet', 'bishop')
def _(): slab([(-.55, -.7), (.55, -.7), (.68, .1), (0, .98), (-.68, .1)], 'white cloth', .5, 0, .08); box(0, .05, .16, 1.4, 'gold cloth', .06, .26, .02); box(0, -.58, 1.12, .2, 'gold cloth', .56, 0, .04); box(0, .12, .7, .15, 'gold cloth', .06, .27, .02); [cutgem(c, x, -.58, .1, .28) for x, c in ((-.38, 'ruby'), (0, 'sapphire'), (.38, 'ruby'))]
@wear('helmet', 'iron_mask')
def _(): relief(lambda X, Y: smax(ell(X, Y, 0, 0, .62, .88, .6), cap(X, Y, 0, .15, 0, -.18, .08, .13, .72), k=.04) - .1 * dent(X, Y, 0, -.42, .24, .05), 'iron', res=90, rough=.04); both(lambda s: relief(lambda X, Y: ell(X, Y, s * .26, .16, .16, .09, .05), 'black', -.6, .6, -.2, .4, 90, z=.52)); [box(x, -.44, .05, .17, 'black', .04, .56, 0) for x in (-.18, -.09, 0, .09, .18)]; [ball(.58 * math.cos(a), .82 * math.sin(a), .05, 'bronze', .12) for a in np.linspace(0, 6.283, 15)[:-1]]; box(0, .56, .9, .1, 'dark plate', .1, .46, .02)
@wear('helmet', 'barbute')
def _(): relief(lambda X, Y: ell(X, Y, 0, -.05, .62, .9, .7), 'plate', res=90, rough=.03); relief(lambda X, Y: np.where(((np.abs(X) < .1) & (Y < .05)) | ((np.abs(X) < .46) & (np.abs(Y - .08 + .2 * np.abs(X)) < .13)), ell(X, Y, 0, -.05, .62, .9, .7) + .1, -9), 'black', -.7, .7, -.98, .4, 110); path([(0, .86, .1), (0, .6, .5), (0, .25, .7)], .05, 'gold'); [ball(s * x, y, .04, 'gold', z) for s in (-1, 1) for x, y, z in ((.5, .35, .4), (.55, -.35, .3), (.42, -.62, .3))]
@wear('helmet', 'frog_mouth')
def _(): lathe([(.7, -.9), (.62, -.5), (.6, .05)], 'plate', 36); relief(lambda X, Y: np.where(Y > .05, ell(X, Y, 0, .02, .6, .72, .58), -9), 'plate', res=90); box(0, .06, 1.1, .1, 'black', .3, .5, .02); slab([(-.62, -.02), (.62, -.02), (.0, -.5)], 'plate', .2, .62, .05); [ball(x, -.78, .05, 'gold', .66 - .5 * x * x) for x in (-.45, -.15, .15, .45)]; path([(0, .1, .65), (0, .72, .2)], .05, 'gold')
@wear('helmet', 'pointed_officer')
def _(): relief(lambda X, Y: np.where(Y > -.25, ell(X, Y, 0, -.25, .62, .72, .62), -9), 'oil', res=90); slab([(-.55, -.24), (.55, -.24), (.4, -.46), (-.4, -.46)], 'oil', .1, .62, .03); box(0, -.26, 1.22, .09, 'gold', .2, .5, .03); lathe([(.2, .42), (.1, .52), (.06, .7), (.01, .98)], 'gold', 16); skull('gold', 0, .06, .42, .52)
@wear('helmet', 'conquistador')
def _(): ball(0, -.3, .95, 'plate', 0, (1, .2, .7)); [path(bend([(s * .5, -.32, .3), (s * .9, -.2, .2), (s * .99, .1, 0)]), .07, 'plate', .03) for s in (-1, 1)]; relief(lambda X, Y: np.where(Y > -.25, ell(X, Y, 0, -.25, .56, .72, .56), -9), 'plate', res=90); path(bend([(0, -.15, .62), (0, .35, .58), (0, .72, .2)]), .08, 'gold'); box(0, -.22, 1.1, .1, 'gold', .3, .4, .03); [ball(x, -.22, .05, 'bronze', .56) for x in (-.4, -.2, .2, .4)]; leaf(.4, .0, .16, .95, -14, 'red plate', .5)
@wear('helmet', 'laurel_wreath')
def _():                                                                  # two twigs from the bottom up, leaves along them on both sides
    for s in (-1, 1):
        path([(s * .68 * math.sin(a), -.05 - .62 * math.cos(a), .05) for a in np.linspace(.05, 2.6, 16)], .035, 'bronze', .02)
        for i, a in enumerate(np.linspace(.2, 2.55, 8)): [leaf(s * .68 * math.sin(a), -.05 - .62 * math.cos(a), .1, .34, math.degrees(math.atan2(-s * math.cos(a), math.sin(a))) + d, 'golden~11' if d > 0 else 'gold plate', .08 + .02 * i) for d in (-34, 34)]
    ball(0, -.68, .11, 'ruby', .2)
@wear('helmet', 'cooking_pot')
def _(): lathe([(.66, -.5), (.68, .3), (.6, .5), (.02, .54)], 'blackiron', 36); ring(0, -.48, .68, .07, 'iron', tilt=84); both(lambda s: path(arc(s * .72, .1, .17, 90, -90 if s > 0 else 270, 8), .05, 'iron')); path(bend([(-.68, -.4, .1), (-.4, -.85, .2), (.4, -.85, .2), (.68, -.4, .1)]), .035, 'leather'); ball(.25, .2, .12, 'rust', .56, (1.4, .8, .3)); ball(-.2, .05, .1, 'black', .62, (1.2, .9, .2))
@wear('helmet', 'pumpkin')
def _(): relief(lambda X, Y: ell(X, Y, 0, -.1, .85, .72, .7) + .05 * np.cos(X / np.sqrt(np.clip(1 - ((Y + .1) / .8) ** 2, .1, 1)) * 11), 'orange cloth', res=90, rough=.01); both(lambda s: slab([(s * .14, .0), (s * .5, .06), (s * .32, .32)], 'black', .05, .66, 0)); slab([(-.08, -.12), (.08, -.12), (0, .02)], 'black', .05, .74, 0); slab([(-.55, -.25), (-.3, -.34), (-.22, -.24), (-.1, -.38), (.1, -.38), (.22, -.24), (.3, -.34), (.55, -.25), (.35, -.55), (.12, -.64), (0, -.52), (-.12, -.64), (-.35, -.55)], 'black', .05, .7, 0); path([(0, .55, .1), (.1, .85, .1)], .11, 'herb', .08)
@wear('helmet', 'stag_antlers')
def _(): relief(lambda X, Y: np.where(Y > -.7, smax(ell(X, Y, 0, -.35, .5, .6, .6), k=.05), -9), 'hide', res=90, rough=.09); both(lambda s: ball(s * .22, -.35, .12, 'black', .52, (1.2, .8, .4))); both(lambda s: (path(bend([(s * .25, .05, .3), (s * .5, .35, .3), (s * .75, .5, .2), (s * .8, .95, .1)]), .1, 'oldbone', .02), [path(bend([(s * x, y, .28), (s * (x - .05), y + .3, .25)]), .07, 'oldbone', .01) for x, y in ((.42, .28), (.64, .44))], rod((s * .74, .55, .2), (s * .97, .75, .15), .06, 'oldbone', .01)))
@wear('helmet', 'dragon')
def _(): relief(lambda X, Y: smax(ell(X, Y, 0, 0, .6, .7, .6), ell(X, Y, 0, -.45, .42, .4, .62), k=.06) + scales(None, X, Y, .2, .17, .07) * (Y > -.1), 'dragon', res=100, rough=.02); both(lambda s: (relief(lambda X, Y: np.where(np.abs(Y - .02 - s * X * .45) < .07 * (np.abs(X - s * .28) < .17), .03, -9), 'black', -.6, .6, -.2, .4, 100, z=.6), path(bend([(s * .4, .35, .3), (s * .75, .45, .2), (s * .85, .95, .1)]), .13, 'bone', .01), ball(s * .12, -.5, .05, 'black', .66), [rod((s * x, -.7, .5), (s * x, -.92, .52), .06, 'bone', .008) for x in (.1, .28)])); [rod((0, .2 + i * .18, .6 - i * .12), (0, .42 + i * .2, .72 - i * .14), .08, 'bone', .008) for i in range(3)]
@wear('helmet', 'wolf_pelt')
def _():
    relief(lambda X, Y: smax(ell(X, Y, 0, .15, .62, .6, .6), ell(X, Y, 0, -.05, .26, .32, .85), cap(X, Y, .5, .1, .62, -.7, .25, .16, .3), cap(X, Y, -.5, .1, -.62, -.7, .25, .16, .3), k=.06), 'gray fur', res=90, rough=.1); both(lambda s: (slab([(s * .2, .55), (s * .56, .5), (s * .52, .98)], 'gray fur', .16, .2, .04), ball(s * .24, .2, .07, 'black', .55, (1.3, .7, .5)), rod((s * .16, -.3, .6), (s * .16, -.52, .62), .06, 'bone', .008))); ball(0, -.16, .11, 'black', .86, (1.2, .8, .8)); ball(0, -.55, .34, 'black', .0, (1, .8, .5))
@wear('helmet', 'tricorn')
def _(): relief(lambda X, Y: np.where(Y > -.1, ell(X, Y, 0, -.1, .56, .6, .5), -9), 'black cloth', res=80, rough=.03); relief(lambda X, Y: np.where((np.abs(X) < .97) & (Y < .1 + .42 * np.abs(X) ** 1.6) & (Y > -.45 + .55 * np.abs(X) ** 1.5), .62 - .3 * np.abs(X), -9), 'black cloth', res=90, rough=.03); path(bend([(-.96, .48, .36), (-.5, .24, .5), (0, .1, .64), (.5, .24, .5), (.96, .48, .36)]), .035, 'gold'); skull('bone', 0, -.15, .34, .62); leaf(.5, .2, .16, .8, -18, 'feather', .3)
@wear('helmet', 'witch_hat')
def _(): ball(0, -.55, .97, 'black cloth', 0, (1, .24, .6), .05); path(bend([(0, -.5, .1), (.0, .0, .12), (-.1, .45, .1), (-.4, .75, .06), (-.72, .62, .04)]), .48, 'black cloth', .03); lathe([(.54, -.5), (.49, -.32)], 'green cloth', 32, z=.1); box(0, -.41, .24, .22, 'gold', .08, .62, .03); box(0, -.41, .13, .11, 'black', .06, .65, .01); path([(.3, -.35, .5), (.44, -.12, .5)], .05, 'mushroom', .1)
@wear('helmet', 'chain_coif')
def _(): h = lambda X, Y: np.where(np.hypot(X / .36, (Y - .02) / .42) < 1, -9, smax(ell(X, Y, 0, .1, .6, .82, .6), ell(X, Y, 0, -.6, .88, .36, .45), k=.08)); relief(lambda X, Y: h(X, Y) + .035 * np.sin(X * 26 + math.pi * np.floor(Y * 9)) * np.abs(np.sin(Y * 9 * math.pi)), 'chain', -1, 1, -.95, 1, 100); ball(0, 0, .5, 'black', -.1, (.85, 1, .5)); path([(.38 * math.cos(a), .02 + .44 * math.sin(a), .5) for a in np.linspace(0, 6.3, 30)], .04, 'leather')
@wear('helmet', 'lich_crown')
def _(): skull('oldbone', 0, -.3, .8); lathe([(.5, .18), (.56, .4)], 'blackiron', 32, squash=.9); [slab([(x - .1, .34), (x + .1, .34), (x * 1.2, .98 - abs(x) * .3)], 'blackiron', .08, .5 - abs(x) * .6, .02) for x in (-.48, -.25, 0, .25, .48)]; cutgem('emerald', 0, .3, .13, .52); both(lambda s: cutgem('emerald', s * .33, .3, .08, .4))
@wear('helmet', 'silver_wings')
def _():
    relief(lambda X, Y: np.where(Y > -.3, ell(X, Y, 0, -.3, .56, .85, .6), -9), 'plate', res=90, rough=.02); box(0, -.32, 1.16, .13, 'steel', .3, .4, .04); cutgem('sapphire', 0, -.1, .17, .6)
    for s in (-1, 1): [slab([(s * .5, -.35 + i * .1), (s * (.97 - i * .07), .2 + i * .19), (s * (.85 - i * .08), .28 + i * .19), (s * .46, -.15 + i * .12)], 'steel' if i % 2 else 'feather', .06, .42 - i * .04, .015) for i in range(5)]
@wear('helmet', 'caged_head')
def _(): [ring(0, y, r, .045, 'iron', tilt=80) for y, r in ((-.75, .6), (-.2, .64), (.3, .52))]; [path([(.62 * math.sin(a) * k, y, .62 * math.cos(a) * k) for y, k in ((-.78, .95), (-.2, 1.02), (.3, .84), (.62, .4), (.7, .02))], .045, 'iron') for a in np.linspace(-1.5, 1.5, 7)]; ring(0, .82, .11, .04, 'iron'); skull('oldbone', 0, -.22, .74, -.1); box(0, -.76, .22, .24, 'bronze', .12, .62, .04); ball(0, -.77, .04, 'black', .7)
@wear('helmet', 'gold_circlet')
def _(): ring(0, -.15, .78, .07, 'gold', 0, 62); path(bend([(-.7, -.4, .4), (-.3, -.3, .65), (0, .1, .75), (.3, -.3, .65), (.7, -.4, .4)]), .05, 'gold'); cutgem('diamond', 0, -.22, .22, .75, [(0, 1), (.65, .3), (0, -1), (-.65, .3)]); both(lambda s: cutgem('aqua', s * .42, -.46, .1, .62))

# ------------------------------------------------------------------ small shields
ANG = lambda X, Y: np.arctan2(Y, X); RAD = lambda X, Y: np.hypot(X, Y)
def round_shield(name, face, rim='iron', r=.08):
    def deco(f):
        @wear('smallshield', name)
        def _(): skin(dome, face, b=SQ); ring(0, 0, .86, r, rim, .06); f()
        return f
    return deco
def paint(mat, mask, lift=.03): skin(dome, mat, lambda X, Y: mask(X, Y) & (RAD(X, Y) < .84), lift, .01, b=SQ, res=100)
@round_shield('blue_moon', 'night', 'steel')
def _(): relief(moonz, 'pearl', z=.28, s=.55, at=(-.05, 0)); [sub(At(x, y, .41) @ Matrix.Scale(.1, 4), lambda: slab(star(4, 1, .3), 'staryellow', .2, 0, 0)) for x, y in ((.35, .4), (.5, .0), (.3, -.35), (.12, .1))]
@round_shield('red_spiral', 'white cloth')
def _(): paint('redcloth', lambda X, Y: np.sin(ANG(X, Y) * 3 + RAD(X, Y) * 7) > 0); boss('iron', .22); rivets(12, .86, .045, 'steel', .13)
@round_shield('wagon_wheel', 'black', 'wood', .11)
def _(): around(8, lambda: rod((0, .1, .4), (0, .82, .28), .07, 'wood')); ball(0, 0, .22, 'darkwood', .28, (1, 1, .7)); ball(0, 0, .1, 'iron', .42); rivets(8, .86, .05, 'iron', .15, .39)
@round_shield('checkered', 'gold cloth', 'blackiron')
def _(): paint('black cloth', lambda X, Y: (np.floor(X * 3.4) + np.floor(Y * 3.4)) % 2 == 0); boss('gold', .2)
@round_shield('spider_web', 'darkstone', 'blackiron')
def _():
    around(8, lambda: rod((0, 0, .33), (0, .8, .17), .025, 'web')); [path([(r * k * math.cos(a), r * k * math.sin(a), .37 - .2 * r * r) for a, k in ((i * math.pi / 8 + math.pi / 2, 1 if i % 2 == 0 else .84) for i in range(17))], .024, 'web') for r in (.25, .45, .66)]
    ball(.18, -.2, .17, 'obsidian', .42); ball(.1, -.02, .1, 'obsidian', .44); both(lambda s: [path([(.16, -.12, .42), (.16 + s * .28, .02 - i * .14, .5), (.16 + s * .4, -.12 - i * .17, .34)], .028, 'obsidian', .01) for i in range(4)])
@round_shield('stitched_hide', 'hide', 'darkleather', .06)
def _(): paint('leather', lambda X, Y: (X > .05 + .1 * np.sin(Y * 4)) & (Y > -.1)); paint('tan', lambda X, Y: (Y < -.15) & (X < .2)); [path([(-.08 + x, y, .36), (.12 + x, y + .04, .36)], .022, 'straw') for x, y in ((.06, .1), (.12, .25), (.13, .4), (.1, .55))]; [path([(x, -.05, .35), (x + .03, -.24, .34)], .022, 'straw') for x in (-.6, -.42, -.24, -.06, .1)]
@round_shield('frozen', 'ice', 'steel', .06)
def _(): around(6, lambda: (rod((0, .1, .34), (0, .76, .2), .05, 'white'), both(lambda s: rod((0, .42, .3), (s * .2, .64, .24), .04, 'white')))); cutgem('aqua', 0, 0, .24, .34); [sub(Rot(a, 'Z'), lambda: crystal('aqua', 0, .86, .08, .18, 0, .1)) for a in range(30, 390, 60)]
SPEC.update({'sun petal': ('#f4c034', '#b8681a', 0, .6, 4, .25, 0), 'sun petal back': ('#c87a1c', '#6e360c', 0, .7, 4, .25, 0), 'sun seed': ('#6a4426', '#24120a', 0, .6, 5, .3, 0)})
def petals(n, r1, w, mat, lift, turn=0):                                    # a ring of whole petals that follows the curve of the shield
    def z(X, Y):
        r, d = RAD(X, Y), (ANG(X, Y) - turn + math.pi / n) % (2 * math.pi / n) - math.pi / n; t = np.clip((r - .12) / (r1 - .12), 0, 1); half = w * np.sin(math.pi * t ** .8) ** .75; off = np.abs(r * np.sin(d))
        return np.where((off < half) & (r > .14) & (r < r1), dome(X, Y) + lift + .05 * (1 - (off / np.maximum(half, .01)) ** 2) - .035 * np.exp(-(off / .018) ** 2), -9)
    relief(z, mat, res=130)
@round_shield('sunflower', 'blackiron', 'blackiron', .06)
def _():
    petals(12, .8, .15, 'sun petal back', .05, math.pi / 12); petals(12, .72, .135, 'sun petal', .13); ball(0, 0, .3, 'sun seed', .46, (1, 1, .6))
    for i in range(1, 46): r = .285 * math.sqrt(i / 46); a = i * 2.39996; ball(r * math.cos(a), r * math.sin(a), .032, 'sun petal back' if i > 32 else 'darkwood', .47 + .18 * math.sqrt(max(0, 1 - (r / .3) ** 2)))
@round_shield('oak_leaves', 'green cloth', 'bronze')
def _(): around(6, lambda: leaf(0, .2, .16, .58, 0, 'golden~11', .3)); ball(0, 0, .2, 'nut', .34, (1, 1, .8)); ring(0, 0, .22, .05, 'gold', .33)
@round_shield('clock', 'white', 'gold', .1)
def _(): around(12, lambda: box(0, .68, .05, .14, 'ink', .03, .27, 0)); path([(0, 0, .4), (-.26, .3, .36)], .05, 'blackiron', .02); path([(0, 0, .42), (.42, .3, .36)], .035, 'blackiron', .015); ball(0, 0, .08, 'gold', .42)
@round_shield('dinner_plate', 'white', 'white', .04)
def _(): ring(0, 0, .58, .035, 'lapis', .25); around(16, lambda: ball(0, .73, .045, 'lapis', .2, (1, 1, .5))); ball(.1, -.05, .28, 'meat', .3, (1.3, .9, .5), .2); rod((-.35, -.3, .4), (.1, -.05, .4), .06, 'bone')
@round_shield('tree_slice', 'tan', 'darkwood', .1)
def _(): [ring(.05, .03, r, .014, 'wood', .345 - .2 * r * r, sy=.95) for r in (.1, .22, .34, .47, .6, .72)]; path([(.05, .03, .36), (.4, .5, .28), (.55, .62, .2)], .025, 'darkwood', .04); ball(-.55, -.66, .15, 'moss', .12, (1.4, .8, .6), .3)
@round_shield('bronze_ram', 'bronze plate', 'bronze')
def _(): both(lambda s: path([(s * (.3 + .26 * math.sin(t) + .03 * t), .12 + .3 * math.cos(t) - .02 * t, .38) for t in np.linspace(-.8, 4.8, 18)], .13, 'gold', .03)); relief(lambda X, Y: smax(ell(X, Y, 0, .1, .26, .3, .35), ell(X, Y, 0, -.25, .18, .32, .38), k=.05), 'bronze', -.5, .5, -.7, .6, 90, z=.25); both(lambda s: ball(s * .08, -.42, .035, 'black', .56))
@round_shield('thorny_rose', 'black cloth', 'darkwood', .07)
def _(): around(9, lambda: rod((0, .84, .1), (.1, 1.0, .12), .06, 'darkwood', .006)); [sub(At(0, 0, .3 + i * .03) @ Rot(i * 74, 'Z') @ At(0, .34 - i * .035, 0), lambda i=i: ball(0, 0, .3 - i * .024, 'redcloth' if i % 2 else 'flesh', 0, (1.1, .6, .4))) for i in range(10)]; around(5, lambda: leaf(0, .4, .14, .36, 0, 'herb', .26))
@wear('smallshield', 'gold_star')
def _(): slab(star(8, .98, .72), 'gold plate', .16, 0, .04); disc(.68, 'red plate', .1, 0, 0, .1); ring(0, 0, .66, .06, 'gold', .14); sub(At(0, 0, .2) @ Matrix.Scale(.52, 4), lambda: [slab([(0, 0), (.0 + math.cos(a) * 1, math.sin(a)), (.4 * math.cos(a + s * .628), .4 * math.sin(a + s * .628))], 'golden~13' if s > 0 else 'golden~7', .1, 0, 0) for a in (math.pi / 2 + k * 1.2566 for k in range(5)) for s in (-1, 1)])
@wear('smallshield', 'crescent_blade')
def _(): relief(lambda X, Y: np.where((np.hypot(X, Y) < .95) & (np.hypot(X, Y - .62) > .5), .3 - .2 * np.hypot(X, Y) ** 2 + .1, -9), 'dark plate', res=100, rough=.03); path([(.93 * math.cos(a), .93 * math.sin(a), .12) for a in np.linspace(math.radians(132), math.radians(408), 40)], .045, 'steel'); ball(0, -.3, .24, 'gold', .3, (1, 1, .6)); cutgem('ruby', 0, -.3, .17, .42); both(lambda s: rod((s * .3, -.2, .32), (s * .66, .3, .2), .05, 'gold'))

# ------------------------------------------------------------------ large shields
def large(name, shape, rim, face, k=.1):
    def deco(f):
        @wear('largeshield', name)
        def _(): shield(shape, rim, face, k); f(shape)
        return f
    return deco
GOTHIC = form(lambda Y: np.where(Y > .3, .85 * np.clip(1 - np.clip((Y - .2) / 1.24, 0, 1) ** 1.8, 0, 1), .85), 1.44, -1.4, .08)
ROUNDTOP = form(lambda Y: np.where(Y > .6, .84 * np.sqrt(np.clip(1 - ((Y - .6) / .84) ** 2, 0, 1)), .84), 1.44, -1.4, .06)
NOTCH = lambda X, Y, k=0: HEATER(X, Y, k) - 12 * np.maximum(.3 + k - np.hypot(X - .85, Y - 1.3), 0)
def stud_edge(z, mat='steel', r=.045): studs(z, [(s * .81, y) for s in (-1, 1) for y in (1.0, .6, .2)] + [(x, 1.24) for x in (-.55, 0, .55)], r, mat, .04)
@large('gold_cross', HEATER, 'steel', 'green cloth')
def _(z): field(z, 'gold cloth', lambda X, Y: (np.abs(X) < .1 + .12 * np.abs(Y - .25)) & (np.abs(Y - .25) < .98) | (np.abs(Y - .25) < .1 + .12 * np.abs(X))); stud_edge(z)
@large('blue_checkers', HEATER, 'gold plate', 'white cloth')
def _(z): field(z, 'blue cloth', lambda X, Y: (np.floor(X * 2.6 + .5) + np.floor(Y * 2.6)) % 2 == 0)
def around_at(n, r, cx, cy, f): [f(cx + r * math.cos(k * 2 * math.pi / n), cy + r * math.sin(k * 2 * math.pi / n)) for k in range(n)]
@large('half_and_half', HEATER, 'blackiron', 'redcloth')
def _(z): field(z, 'black cloth', lambda X, Y: X > -Y * .6 + .1); disc(.4, 'iron', .1, 0, .2, .46); ring(0, .2, .38, .05, 'steel', .5); ball(0, .2, .29, 'steel', .5, (1, 1, .8)); ball(0, .2, .11, 'steel', .74, (1, 1, 1.1)); around_at(8, .38, 0, .2, lambda x, y: ball(x, y, .05, 'steel', .56)); stud_edge(z)
@large('gold_lily', KITE, 'gold plate', 'blue cloth')
def _(z): sub(At(0, .42, .44), lambda: (relief(lambda X, Y: ell(X, Y, 0, .1, .17, .55, .12), 'gold', -.6, .6, -.7, .8, 80), both(lambda s: path(bend([(s * .08, -.2, .03), (s * .3, .1, .05), (s * .42, .3, .05), (s * .54, .08, .02)]), .1, 'gold', .04)), box(0, -.22, .56, .12, 'gold', .12, .05, .03), slab([(-.12, -.28), (.12, -.28), (.2, -.62), (0, -.5), (-.2, -.62)], 'gold', .1, .04, .02))); cutgem('ruby', 0, -.7, .11, .4)
@large('stained_glass', GOTHIC, 'blackiron', 'black')
def _(z):
    cols = ('ruby#2', 'sapphire#2', 'emerald#2', 'topaz#2', 'amethyst#2'); q = random.Random(6)
    for i in range(3):
        for j in range(6): field(z, cols[(i * 2 + j * 3 + (j > 2)) % 5], lambda X, Y, i=i, j=j: (np.abs(X - (i - 1) * .47) < .2) & (np.abs(Y + 1.05 - j * .42) < .18), .13, .07)
    ring(0, .55, .3, .05, 'blackiron', .42); cutgem('topaz', 0, .55, .3, .4)
@large('tombstone', ROUNDTOP, 'stone', 'darkstone', .12)
def _(z): skull('oldbone', 0, .72, .56, .36); [box(.04 * (-1) ** i, .1 - i * .22, w, .06, 'stone', .04, .4, .01) for i, w in enumerate((.9, .7, .8, .45))]; path(bend([(.7, .3, .4), (.45, -.1, .42), (.55, -.5, .4), (.3, -.95, .4)]), .025, 'black'); [ball(x, y, .16, 'moss', .3, (1.5, .7, .6), .3) for x, y in ((-.6, -1.2), (-.35, -1.28), (.6, -1.25), (-.72, .9))]
@large('living_tree', KITE, 'wood', 'green cloth')
def _(z):
    path(bend([(0, -1.1, .3), (.03, -.5, .4), (0, .2, .44)]), .13, 'wood', .08); [path(bend([(0, y, .43), (s * .25, y + .2, .43), (s * .45, y + .5, .38)]), .06, 'wood', .02) for s, y in ((1, .0), (-1, .1), (1, .3), (-1, .4))]; q = random.Random(3); [leaf(x, y, .1, .26, q.uniform(0, 360), 'moss', .46) for x, y in ((q.uniform(-.5, .5), q.uniform(.45, 1.15)) for _ in range(34))]; [ball(x, y, .07, 'red', .54) for x, y in ((-.3, .7), (.25, .95), (.35, .55), (-.05, 1.05))]
@large('rib_cage', OVAL, 'darkleather', 'redleather')
def _(z): both(lambda s: [path(bend([(s * .06, .75 - i * .3, .42), (s * .45, .8 - i * .3, .44), (s * (.7 - .03 * i), .5 - i * .3, .3)]), .07, 'bone', .03) for i in range(5)]); column([(0, .95), (0, 0), (0, -1.1)], .24, .2, .42); skull('bone', 0, 1.0, .46, .4)
SPEC.update({'crystal deep': ('#2f7fa8', '#0e2c4c', 0, .22, 3, .12, 0), 'crystal mid': ('#5fb4d4', '#1f5c88', 0, .2, 3, .12, 0), 'crystal pale': ('#b4e8f4', '#4c9cc0', 0, .18, 3, .12, 0)})
def ice_column(x, y, w, h, tilt, mat, z, low=1.0, turn=.35):                      # a six-sided column, pointed at both ends, lit like the solid thing it is
    b = bmesh.new()
    for yy, k in ((h - w * 1.5, 1), (-h * low + w * 1.8, .86)): [b.verts.new((w * k * math.cos(a), yy + .12 * w * math.sin(2 * a), w * k * math.sin(a))) for a in (turn + i * math.pi / 3 for i in range(6))]
    b.verts.new((w * .18, h, w * .1)); b.verts.new((-w * .1, -h * low, 0)); bmesh.ops.convex_hull(b, input=b.verts); b.verts.index_update()
    v = [tuple(p.co) for p in b.verts]; f = [tuple(p.index for p in g.verts) for g in b.faces]; b.free(); o = mesh(v, f, mat, False); o.matrix_basis = At(x, y, z) @ Rot(tilt, 'Z')
@wear('largeshield', 'glacier')
def _():                                                                    # nothing but crystal: columns side by side, the longest in the middle
    slab([(-.6, .8), (0, 1.1), (.6, .8), (.62, 0), (.3, -.8), (0, -1.2), (-.3, -.8), (-.62, 0)], 'crystal deep', .1, -.1, .02)
    ice_column(0, 0, .34, 1.45, 0, 'crystal mid', .4)
    for s in (-1, 1):
        for x, y, w, h, a, m, zz in ((.36, .1, .27, 1.12, 6, 'crystal pale' if s < 0 else 'crystal deep', .26), (.62, .28, .21, .86, 10, 'crystal mid', .12), (.8, .5, .14, .55, 15, 'crystal pale' if s > 0 else 'crystal deep', .02), (.24, -.42, .16, .56, 9, 'crystal mid' if s < 0 else 'crystal pale', .62), (.47, -.3, .11, .36, 17, 'crystal pale' if s < 0 else 'crystal mid', .5)): ice_column(s * x, y + .04 * s, w, h * (1 + .05 * s), -s * a, m, zz, turn=.35 + .3 * (s > 0))
    ice_column(-.02, -.62, .17, .52, 2, 'crystal pale', .84)
@large('lava', TOWER, 'blackiron', 'coal')
def _(z): field(z, 'lava', lambda X, Y: (np.abs(np.sin(X * 4 + 1.6 * np.sin(Y * 2.3)) - .35 * np.sin(Y * 5 + X * 3)) < .13), .1, .07); ball(0, 0, .28, 'blackiron', .5, (1, 1, .6)); cutgem('topaz', 0, 0, .2, .64)
@large('iron_gate', ROUNDTOP, 'iron', 'black')
def _(z): [rod((x, -1.3, .42), (x, 1.32 - .9 * abs(x) ** 2.4, .42), .055, 'iron') for x in (-.6, -.3, 0, .3, .6)]; [box(0, y, 1.55, .13, 'iron', .1, .46, .02) for y in (-.8, 0, .75)]; [ball(x, y, .05, 'steel', .53) for x in (-.6, -.3, 0, .3, .6) for y in (-.8, 0, .75)]; box(0, 0, .42, .5, 'bronze', .12, .52, .05); ball(0, .06, .08, 'black', .58, (1, 1, .3)); slab([(-.03, .03), (.03, .03), (.07, -.15), (-.07, -.15)], 'black', .02, .59, 0)
@large('beetle', OVAL, 'dark plate', 'green plate', .06)
def _(z): field(z, 'black', lambda X, Y: (np.abs(X) < .025) & (Y < .74), .06, .1); field(z, 'dark plate', lambda X, Y: Y > .72 + .15 * X * X, .06, .09); both(lambda s: (path(bend([(s * .15, 1.2, .3), (s * .5, 1.3, .3), (s * .3, 1.46, .3)]), .08, 'blackiron', .015), [ball(s * x, y, .1, 'gold', .4, (1, 1, .3)) for x, y in ((.36, .4), (.45, -.15), (.33, -.7))]))
@large('feathered_wing', NOTCH, 'gold plate', 'redcloth')
def _(z): [sub(At(-.5 + i * .16, .82 + .02 * i, .42 + .05 * r + .008 * i) @ Rot(178 + i * 6, 'Z'), lambda L=L * (1 - .05 * i), m=m: (ridge([(0, .07, .03), (L * .4, .12, .05), (L * .85, .1, .05), (L, .01, .01)], m), rod((0, 0, .04), (0, L * .9, .06), .015, 'gray cloth'))) for r, m, L in ((0, 'gray cloth', 1.75), (1, 'feather', 1.15), (2, 'white', .6)) for i in range(6)]; path(bend([(-.62, .8, .55), (-.1, .98, .58), (.45, .85, .55)]), .09, 'gold')
@large('orange_stripes', TOWER, 'wood', 'orange cloth')
def _(z): field(z, 'black cloth', lambda X, Y: np.sin((Y + .5 * np.abs(X)) * 9) > .35); ball(0, 0, .24, 'gold', .48, (1, 1, .6)); ring(0, 0, .27, .05, 'bronze', .48)
@large('banded_oak', KITE, 'bronze plate', 'wood')
def _(z): [field(z, 'black', lambda X, Y, x=x: np.abs(X - x) < .014, lift=.056) for x in (-.45, -.15, .15, .45)]; [field(z, 'bronze plate', lambda X, Y, y=y: np.abs(Y - y + .2 * np.abs(X)) < .09, .02, .09) for y in (.95, .25, -.45)]; studs(z, [(x, y - .2 * abs(x)) for x in (-.5, -.2, .2, .5) for y in (.95, .25)] + [(0, -.45)], .05, 'gold', .11); ball(0, .25, .17, 'gold', .5, (1, 1, .6))
# A damned soul screaming its way out: face, horns and the skin torn taut around it are one surface with the shield.
def dfbump(X, Y, x, y, rx, ry, h): return h * np.exp(-((X - x) / rx) ** 2 - ((Y - y) / ry) ** 2)
def dfline(X, Y, pts, w0, w1, h):                                         # a soft ridge (or a groove) along a bent line, thinner toward its end
    p = bend([(x, y, 0) for x, y in pts]); o = np.zeros_like(X); n = len(p) - 1
    for i in range(n):
        (x0, y0), (x1, y1) = p[i][:2], p[i + 1][:2]; dx, dy = x1 - x0, y1 - y0; t = np.clip(((X - x0) * dx + (Y - y0) * dy) / (dx * dx + dy * dy + 1e-9), 0, 1); f = (i + t) / n
        o = np.maximum(o, np.exp(-(np.hypot(X - x0 - dx * t, Y - y0 - dy * t) / (w0 + (w1 - w0) * f)) ** 2) * (1 - .45 * f))
    return h * o
def dfeye(X, Y): A = np.abs(X); u, v = (A - .3) * .9 + (Y - .32) * .44, (Y - .32) * .9 - (A - .3) * .44; return np.hypot(u / .235, v / np.where(v > 0, .1, .15))
def dfmouth(X, Y): return np.hypot((X - .02 * np.sin(Y * 6)) / (.27 + .07 * np.clip(-(Y + .55), -.4, .4)), (Y + .6) / .43)
SPEC.update({'damned': ('#a02824', '#581014', 0, .45, 3, .3, 0), 'damned dark': ('#48101a', '#1c060c', 0, .7, 4, .3, 0), 'damned pale': ('#d86048', '#a03428', 0, .4, 4, .2, 0)})
def dfhorn(X, Y): return dfline(np.abs(X), Y, [(.26, .7), (.55, .84), (.7, 1.04), (.56, 1.26)], .13, .05, 1)
def dfdark(X, Y):                                                         # where the dirt sits: around the eyes, in the cheeks, between the folds
    A = np.abs(X); r = np.hypot(X / .62, (Y + .1) / .95); a = np.arctan2(Y + .1, X); f = np.sin(a * 13 + 1.4 * np.sin(a * 3))
    return (dfeye(X, Y) < 1.45) & (Y < .5) | (dfbump(A, Y, .46, -.36, .1, .27, 1) > .45) | (r > .95) & (f < -.62) | (dfline(A, Y, [(.05, .5), (.07, .9)], .035, .02, 1) > .4) | (np.abs(dfhorn(X, Y) - .2) < .1) & (Y < .95) | (dfbump(A, Y, .07, -.07, .045, .035, 1) > .4)
def dfpale(X, Y):                                                         # where it is worn: brows, nose, cheekbones, lips, the top of the folds
    A = np.abs(X); m = dfmouth(X, Y); r = np.hypot(X / .62, (Y + .1) / .95); a = np.arctan2(Y + .1, X); f = np.sin(a * 13 + 1.4 * np.sin(a * 3))
    return (dfline(A, Y, [(.07, .33), (.3, .54), (.6, .73)], .06, .04, 1) > .5) | (dfbump(X, Y, 0, .12, .05, .2, 1) > .5) | (dfbump(A, Y, .45, .03, .13, .06, 1) > .5) | (np.abs(m - 1.13) < .07) & (Y > -.95) | (r > 1) & (f > .86) & (dfhorn(X, Y) < .1)
def dfskin(X, Y, k=0):
    A = np.abs(X); r = np.hypot(X / .62, (Y + .1) / .95); a = np.arctan2(Y + .1, X)
    h = .34 * np.exp(-np.maximum(r - .25, 0) ** 2 * 2.6)                                                            # the head pushes out
    h = h + .075 * np.sin(a * 13 + 1.4 * np.sin(a * 3)) * np.clip((r - .8) * 2.2, 0, 1)                           # skin pulled into folds, out to the rim
    h = h + dfline(A, Y, [(.05, .3), (.3, .5), (.62, .72)], .1, .07, .24) + .42 * dfhorn(X, Y)     # brows, horns
    h = h + dfbump(X, Y, 0, .12, .075, .26, .2) + dfbump(A, Y, .1, -.06, .06, .05, .1) + dfbump(A, Y, .47, .02, .14, .1, .17)      # nose, cheekbones
    h = h - dfbump(A, Y, .43, -.32, .1, .24, .2) + dfline(A, Y, [(.13, -.02), (.33, -.2), (.4, -.6), (.27, -1.0)], .06, .05, .13)      # hollow cheeks, the crease beside the mouth
    h = h + dfbump(X, Y, 0, -1.14, .2, .09, .16) - dfline(A, Y, [(.05, .5), (.06, .85)], .03, .02, .1) - dfline(A, Y, [(.14, .66), (.02, .74)], .03, .03, .07)
    e, m = dfeye(X, Y), dfmouth(X, Y); h = h - .22 * np.exp(-np.maximum(e - .7, 0) ** 2 * 6) + .13 * np.exp(-((m - 1.13) / .13) ** 2)
    return HEATER(X, Y, k) + .05 * np.logaddexp(0, (h + .05) / .05)                                               # never under the iron behind it
@wear('largeshield', 'demon_face')
def _():
    skin(HEATER, 'blackiron', None, .03, .02); skin(lambda X, Y: dfskin(X, Y, .09), 'damned', None, .05, .02, res=100)
    for m, f, l in (('damned dark', dfdark, .058), ('damned pale', dfpale, .062), ('oldbone', lambda X, Y: dfhorn(X, Y) > .3 + .5 * np.clip(.86 - Y, 0, 1) * 3, .066)): skin(lambda X, Y: dfskin(X, Y, .1), m, f, l, .02, res=110)
    for f in (dfeye, dfmouth): skin(lambda X, Y: dfskin(X, Y, .1), 'black', lambda X, Y: f(X, Y) < 1, .08, 0, res=110)
    for x, l in ((-.19, .36), (-.065, .2), (.065, .22), (.19, .34)): rod((x, -.2 - 1.6 * x * x, .76), (x * .85, -.2 - l - 1.6 * x * x, .84), .066, 'bone', .008)
    for x, l in ((-.17, .3), (0, .2), (.17, .27)): rod((x, -1.03 + 1.6 * x * x, .72), (x * .9, -1.03 + l + 1.6 * x * x, .82), .066, 'bone', .008)
