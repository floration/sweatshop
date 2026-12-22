# 30 more chests for the tower, run by render.py right before it draws the chests ("-- chests").
# Each one is built once around the measures of chest(): x -1.05 to 1.05, the body from y -.85 to -.05, the front at z .6,
# the lid above that. Hfit() then tips it like the others and scales it to the same height, so they all stack.
# Any width up to the tower's 90 px (60 on narrow screens) is fine. Helpers start with H.
for _k, _v in {'frost': ('#d8f0f8', '#78a8c8', 0, .5, 4, .3, .05), 'stained red': ('#e04038', '#801420', 0, .2, 2, 0, .5), 'stained blue': ('#5098e0', '#1c4090', 0, .2, 2, 0, .5), 'stained gold': ('#f8c850', '#b06818', 0, .2, 2, 0, .5),
               'parched': ('#d0b080', '#7a5a38', 0, .9, 9, .5, 0), 'wickerwork': ('#b88848', '#5c3c1c', 0, .85, 6, .5, 0), 'scale green': ('#5c7c4c', '#1c3024', .1, .4, 6, .5, 0), 'thorn green': ('#66803c', '#2c3818', 0, .7, 4, .4, 0),
               'deep red': ('#8c2024', '#380c14', 0, .5, 3, .3, 0), 'worn tin': ('#a8a49c', '#4c4a4c', .5, .5, 4, .4, 0), 'lava rock': ('#4c4448', '#1c1618', 0, .85, 3, .9, 0), 'crack glow': ('#ff8828', '#d83810', 0, .5, 2, 0, .3)}.items(): SPEC.setdefault(_k, _v)

def Hfit(f, wide, high):
    global G
    top = G; new = lambda up: (o := bpy.data.objects.new('fit', None), bpy.context.scene.collection.objects.link(o), setattr(o, 'parent', up))[0]
    G = fit = new(top); G = tip = new(fit); tip.matrix_basis = Rot(20, 'X'); f(); G = top
    bpy.context.view_layer.update(); inv = fit.matrix_world.inverted(); lo, hi = np.full(2, 9.), np.full(2, -9.)
    dg = bpy.context.evaluated_depsgraph_get()
    for o in tip.children_recursive:
        if o.type != 'MESH': continue
        me = o.evaluated_get(dg).data; v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', v)      # with the edges already rounded off
        m = np.array(inv @ o.matrix_world); p = v.reshape(-1, 3) @ m[:2, :3].T + m[:2, 3]; lo = np.minimum(lo, p.min(0)); hi = np.maximum(hi, p.max(0))
    w, h = hi - lo; s = min(wide / PX / w, high / PX / h); sx, sy = min(wide / PX / w, s * 1.15), min(high / PX / h, s * 1.3); mid = (lo + hi) / 2
    print('CHEST', round(w * sx * PX), 'x', round(h * sy * PX), 'stretched', round(sx / s, 2), round(sy / s, 2))
    fit.matrix_basis = Matrix.Diagonal((sx, sy, s, 1)) @ At(-mid[0], -mid[1], 0)
def Hchest(name, wide=90, tips=0):      # tips: pixels lost to thin points at the top and bottom
    def add(f):
        UI['chest_' + name] = (96, 88, lambda: Hfit(f, wide - .4, 65.6 + tips)); UI['small_' + name] = (64, 58, lambda: Hfit(f, wide * 2 / 3 - .4, 43.6 + tips)); return f
    return add

def Hf(f): sub(At(0, -.45, .6), f)                                           # on the front of the body: x -1 to 1, y -.4 to .4
def Hl(f, a=38, x=0, ry=.47, rz=.6): sub(At(x, -.05 + ry * math.sin(math.radians(a)), rz * math.cos(math.radians(a))) @ Rot(-a, 'X'), f)      # on a round lid, a degrees up from its front edge
def Ht(y, f): sub(At(0, y, 0) @ Rot(-90, 'X'), f)                            # lying on top, y goes to the back
def Hbody(mat, w=2.04, d=1.2, bev=.03): box(0, -.45, w, .8, mat, d, 0, bev)
def Hplanks(mat, n=3, w=2.04, d=1.2): [box(0, -.85 + .8 * (i + .5) / n, w, .8 / n - .02, mat, d, 0, .03) for i in range(n)]
def Hrims(mat, w=2.14, t=.1): box(0, -.82, w, t, mat, 1.3, 0, .03); box(0, -.07, w, t, mat, 1.3, 0, .03)
def Hstraps(mat, xs, t=.14, ry=.47, nail=None):
    for x in xs:
        box(x, -.45, t, .8, mat, 1.27, 0, .03); Qhalf(.645, ry + .04, t, mat, x, -.05, 14)
        if nail: [ball(x, y, .045, nail, .645) for y in (-.7, -.45, -.2)]; [Hl(lambda: ball(0, 0, .045, nail, .05), a, x, ry) for a in (25, 60)]
def Hpad(mat, x=0, y=-.16, s=1, hole='black'): sub(At(x, y, .66) @ Matrix.Scale(s, 4), lambda: (path(arc(0, .1, .13, 0, 180, 8, .04), .045, 'steel'), box(0, -.08, .4, .36, mat, .16, .04, .05), ball(0, -.04, .065, hole, .12, (1, 1, .3)), box(0, -.14, .05, .13, hole, .03, .12, 0)))
def Hchain(a, b, mat='steel', n=None, r=.085, sag=0):                       # links from a to b
    a, b = np.array(a, float), np.array(b, float); d = b - a; L_ = float(np.linalg.norm(d)); n = n or max(2, round(L_ / (r * 1.45))); t = math.degrees(math.atan2(d[1], d[0]))
    for i in range(n): k = (i + .5) / n; p = a + d * k; sub(At(p[0], p[1] - sag * math.sin(math.pi * k), p[2]) @ Rot(t, 'Z') @ Rot(62 * (i % 2), 'X'), lambda: ring(0, 0, r, r * .34, mat, 0, 0, 'X', .72))

@Hchest('coffin')
def _():
    o = lambda k: [(x * k, y * k) for x, y in ((-1.06, -.36), (-.42, -.64), (1.06, -.38), (1.06, .38), (-.42, .64), (-1.06, .36))]
    Ht(-.45, lambda: slab(o(.96), 'black wood', .8, 0, .02)); Ht(-.8, lambda: slab(o(1.01), 'darkwood', .12, 0, .03)); Ht(-.06, lambda: slab(o(1.02), 'darkwood', .14, 0, .04)); Ht(.05, lambda: slab(o(.88), 'black wood', .12, 0, .04))
    Ht(.13, lambda: (box(.08, 0, 1.5, .13, 'old gold', .08, 0, .02), box(-.36, 0, .14, .8, 'old gold', .08, 0, .02), ball(-.36, 0, .15, 'gold', .04, (1, 1, .5)), [ball(x, y, .05, 'gold', -.1) for x, y in o(.95)]))
    a = math.degrees(math.atan2(-.26, 1.48)); [sub(At(x, -.42, .64 - (x + .42) * .176) @ Rot(-a * -1, 'Y'), lambda: (box(0, .09, .3, .1, 'old gold', .06, 0, .02), path(arc(0, .08, .14, 180, 360, 10, .07), .04, 'gold'))) for x in (-.12, .62)]
    sub(At(-.72, -.4, .5) @ Rot(-23, 'Y'), lambda: Lmotif('cross', 'old gold', 0, 0, .2, 0, .02))
@Hchest('sarcophagus')
def _():
    box(0, -.42, 1.94, .74, 'stone', 1.1, 0, .03); box(0, -.8, 2.12, .15, 'darkstone', 1.3, 0, .04); box(0, -.0, 2.12, .2, 'stone', 1.3, 0, .05); box(0, .15, 1.8, .16, 'darkstone', 1.0, 0, .06)
    for x in (-.64, 0, .64): slab([(x - .22, -.7), (x + .22, -.7), (x + .22, -.38), (x + .13, -.21), (x, -.15), (x - .13, -.21), (x - .22, -.38)], 'black', .04, .56, 0); path([(x - .24, -.7, .57), (x - .24, -.36, .57), (x - .14, -.2, .57), (x, -.13, .57), (x + .14, -.2, .57), (x + .24, -.36, .57), (x + .24, -.7, .57)], .045, 'stone')
    skull('oldbone', 0, -.45, .27, .54); [Lmotif('bones', 'oldbone', x, -.48, .19, 0, .58) for x in (-.64, .64)]; Ht(.24, lambda: Lmotif('cross', 'stone', 0, 0, .42, -90, 0))
    q = random.Random(4); [ball(x, y, r, 'moss', z, (1.5, .6, 1)) for x, y, z, r in ((-.95, .1, .56, .13), (-.8, .12, .6, .09), (.9, -.72, .62, .12), (.72, .2, .5, .1), (1.0, .08, .4, .1), (-1.0, -.74, .6, .1))]; path([(.3, .1, .66), (.36, -.02, .665), (.3, -.1, .66)], .02, 'black')
@Hchest('ribcage')
def _():
    box(0, -.45, 1.86, .74, 'darkleather', 1.1, 0, .06); Qhalf(.54, .42, 1.86, 'darkleather', 0, -.06); [rod((-1.0, y, z), (1.0, y, z), .085, 'oldbone') for y, z in ((-.83, .58), (-.08, .6), (-.83, -.5))]; [ball(s * 1.0, y + d, .11, 'oldbone', .6) for s in (-1, 1) for y in (-.83, -.08) for d in (-.05, .05)]
    for x in (-.88, -.62, -.36, .36, .62, .88): path(bend([(x * .97, .42, -.1), (x, .34, .32), (x * 1.02, .06, .62), (x * 1.03, -.3, .7), (x * .98, -.62, .66), (x * .86, -.76, .62)]), .075, 'bone', .05)
    [ball(x, .45, .105, 'oldbone', 0, (.8, .7, 1.4)) for x in np.linspace(-.92, .92, 9)]; skull('bone', 0, -.3, .42, .62)
@Hchest('ossuary')
def _():      # full already
    box(0, -.45, 1.9, .74, 'black', 1.0, 0, 0); box(0, -.82, 2.12, .12, 'darkwood', 1.3, 0, .03); [box(x, -.4, .12, .86, 'darkwood', 1.24, 0, .03) for x in (-1.0, 1.0)]
    q = random.Random(6); [skull(q.choice(('bone', 'oldbone')), x, -.5 + q.uniform(-.02, .03), .36, .36, turn=q.uniform(-16, 16)) for x in (-.7, -.235, .235, .7)]; [skull('oldbone', x, -.16, .3, .22, turn=q.uniform(-25, 25)) for x in (-.47, 0, .47)]
    box(0, .02, 2.12, .1, 'darkwood', 1.3, 0, .03)
    for i, z in enumerate((.48, .22, -.06, -.34)): y = .14 + .05 * i; rod((-.84, y, z), (.84, y, z), .09, 'oldbone' if i % 2 else 'bone'); [ball(s * .88, y + d, .12, 'oldbone' if i % 2 else 'bone', z) for s in (-1, 1) for d in (-.05, .06)]
    [Hchain((s * .5, .2, .58), (s * .5, .0, .68), 'iron', 3, .07) for s in (-1, 1)]
@Hchest('mimic')
def _():      # leave it alone
    Hplanks('wood'); [box(x, -.45, .16, .82, 'blackiron', 1.28, 0, .03) for x in (-.96, .96)]; box(0, -.82, 2.14, .1, 'blackiron', 1.3, 0, .03); box(0, -.02, 1.92, .16, 'black', 1.14, 0, 0); box(0, -.05, 1.7, .1, 'flesh', .9, .06, .04)
    [rod((x, -.12, .56), (x + .02, .14 + .05 * (i % 2), .62), .085, 'tooth', .008) for i, x in enumerate(np.linspace(-.86, .86, 9))]
    sub(At(0, .1, -.55) @ Rot(-13, 'X') @ At(0, 0, .55), lambda: (Qhalf(.6, .45, 2.04, 'wood', 0, .06), [Qhalf(.645, .49, .16, 'blackiron', x, .06, 14) for x in (-.96, .96)], box(0, .06, 2.12, .1, 'blackiron', 1.28, 0, .03), [rod((x, .03, .58), (x, -.22 - .05 * (i % 2), .62), .085, 'tooth', .008) for i, x in enumerate(np.linspace(-.76, .76, 8))],
        [sub(At(0, .34, .5) @ Rot(-38, 'X'), lambda: (slab([(s * .16, -.13), (s * .3, -.17), (s * .62, -.02), (s * .7, .15), (s * .42, .06)], 'black', .06, .06, 0), path(bend([(s * .1, -.12, .06), (s * .4, .09, .1), (s * .76, .2, .04)]), .06, 'darkwood', .035))) for s in (-1, 1)]))
    path(bend([(.12, -.04, .5), (.16, -.02, .72), (.2, -.26, .78), (.16, -.5, .76), (.24, -.66, .8)]), .16, 'meat', .1)
@Hchest('strongbox', 88)
def _():
    box(0, -.4, 1.96, .88, 'slate', 1.16, 0, .04); box(0, .13, 2.04, .26, 'slate', 1.24, 0, .05); [box(x, -.4, .2, .9, 'worn tin', 1.24, 0, .03) for x in (-.93, .93)]; box(0, -.8, 2.08, .16, 'worn tin', 1.28, 0, .03); box(0, .02, 2.1, .1, 'worn tin', 1.3, 0, .02)
    [ball(x, y, .05, 'steel', .63) for x in (-.93, .93) for y in (-.62, -.38, -.14)]; [ball(x, -.8, .05, 'steel', .65) for x in np.linspace(-.7, .7, 7)]; [ball(x, .14, .05, 'steel', .63) for x in np.linspace(-.9, .9, 9)]
    sub(At(0, -.36, .6), lambda: (disc(.34, 'iron', .12), ring(0, 0, .31, .05, 'steel', .07), around(5, lambda: (rod((0, 0, .12), (0, .3, .12), .04, 'steel'), ball(0, .32, .065, 'steel', .12))), disc(.12, 'old gold', .1, 0, 0, .14))); [box(x, -.36, .3, .1, 'blackiron', .06, .61, .02) for x in (-.6, .6)]
    path([(-.3, .24, 0), (-.3, .4, 0), (.3, .4, 0), (.3, .24, 0)], .06, 'worn tin')
@Hchest('crate')
def _():
    box(0, -.32, 1.9, .98, 'black', 1.1, 0, 0); [box(0, -.72 + i * .27, 2.0, .24, 'crate', 1.2, 0, .02) for i in range(4)]; [box(x, -.32, .22, 1.06, 'oak', 1.3, 0, .03) for x in (-.94, .94)]; [box(0, y, 2.1, .2, 'oak', 1.28, 0, .03) for y in (-.76, .14)]
    box(0, -.31, 1.78, .19, 'oak', .08, .63, .02, 19); [ball(x, y, .045, 'iron', .67) for x in (-.94, .94) for y in (-.8, -.7, .1, .2)]; [box(x, .26, .36, .06, 'crate', 1.24, 0, .02) for x in (-.84, -.42, 0, .42, .84)]
    [box(0, .31, 2.04, .06, 'oak', .18, z, .02) for z in (-.38, .38)]
@Hchest('wicker', 86)
def _():
    box(0, -.42, 1.9, .8, 'twig', 1.1, 0, .05); Qhalf(.53, .42, 1.9, 'twig', 0, -.02)
    for j in range(6):
        for i in range(15): x = -.93 + i * .133; ball(x, -.75 + j * .125, .088, 'wickerwork' if (i + j) % 2 else 'straw', .56, (1.05, .72, .62))
    for a in range(14, 90, 19):
        for i in range(15): Hl(lambda: ball(0, 0, .09, 'wickerwork' if (i + a // 19) % 2 else 'straw', -.01, (1.0, .8, .55)), a, -.93 + i * .133, .43, .54)
    for y in (-.82, -.04): [rod((-1.02 + i * .17, y - .04, .6), (-.87 + i * .17, y + .05, .6), .07, 'straw') for i in range(12)]
    for x in (-.5, .5): box(x, -.42, .17, .82, 'leather', 1.25, 0, .03); Qhalf(.63, .5, .17, 'leather', x, -.02, 14); box(x, -.26, .27, .24, 'brass', .08, .65, .03); box(x, -.26, .15, .12, 'leather', .06, .68, .01); rod((x, -.26, .72), (x, -.15, .72), .025, 'brass')
@Hchest('trunk')
def _():
    box(0, -.38, 2.0, .9, 'redleather', 1.18, 0, .07); box(0, .14, 2.04, .28, 'redleather', 1.22, 0, .09); box(0, .0, 2.08, .07, 'brass', 1.26, 0, .02)
    for x in (-1, 1):
        for y, h in ((-.72, .2), (.17, .22)): box(x * .92, y, .28, h, 'brass', 1.27, 0, .06); ball(x * .92, y, .045, 'darkleather', .65)
    for x in (-.5, .5): box(x, -.3, .2, 1.18, 'darkleather', 1.26, 0, .03); box(x, -.2, .3, .24, 'gold', .07, .65, .03); box(x, -.2, .17, .12, 'darkleather', .08, .66, .01); rod((x, -.2, .72), (x + .0, -.08, .72), .028, 'gold'); [ball(x, y, .025, 'black', .635) for y in (-.42, -.54, -.66)]
    box(0, -.04, .34, .3, 'brass', .1, .64, .05); ball(0, -.02, .05, 'black', .7, (1, 1, .3)); box(0, -.09, .035, .1, 'black', .03, .69, 0); path(bend([(-.24, .28, .1), (-.2, .42, .1), (.2, .42, .1), (.24, .28, .1)]), .06, 'darkleather')
@Hchest('frozen')
def _():
    Hbody('deep ice', bev=.08); Qhalf(.6, .47, 2.02, 'deep ice', 0, -.05, 7, .05); Hstraps('worn tin', (-.62, .62), .13); box(0, -.06, 2.1, .07, 'worn tin', 1.27, 0, .02); Hf(lambda: (Qlines('frost', [(-.98, .1), (-.8, -.05), (-.85, -.35)], [(-.45, .3), (-.25, .0), (-.35, -.3)], [(-.25, 0), (0, -.15), (.1, -.38)], [(.8, .3), (.88, 0), (.78, -.2)], r=.024),))
    q = random.Random(2); [Hl(lambda: ball(0, 0, q.uniform(.12, .17), 'white', -.02, (1.3, 1, .5), .2), a + q.uniform(-7, 7) * (a < 50), x) for a in (38, 55, 75, 95, 115) for x in np.linspace(-.95, .95, 12)]
    [rod((x, -.06, .66), (x + .01, -.06 - l, .67), .06, 'ice', .008) for x, l in ((-.98, .32), (-.82, .5), (-.44, .24), (-.3, .46), (-.16, .2), (.3, .5), (.44, .26), (.82, .4), (.98, .24))]; [ball(x, -.05, .08, 'white', .63, (1.6, .8, .8)) for x in np.linspace(-.95, .95, 11)]; skull('steel', .06, -.24, .24, .7)
@Hchest('molten')
def _():
    box(0, -.45, 2.04, .8, 'lava rock', 1.2, 0, .1); Qhalf(.6, .47, 2.04, 'lava rock', 0, -.03, 6, .06); box(0, -.04, 1.98, .07, 'crack glow', 1.2, 0, 0)
    q = random.Random(3); [chunk(x, y, q.uniform(.12, .19), 'lava rock', i, .56, (1.2, .9, .6)) for i, (x, y) in enumerate(((-.9, -.7), (-.55, -.26), (-.5, -.72), (-.92, -.3), (.9, -.66), (.86, -.26), (.5, -.72), (.45, -.28), (0, -.76)))]
    Hf(lambda: Qlines('crack glow', [(-1.0, -.06), (-.72, -.02), (-.6, -.2), (-.3, -.1), (-.2, .15), (.05, .05), (.2, -.18), (.5, -.05), (.68, -.12), (1.0, .02)], [(-.72, -.02), (-.72, .3)], [(-.3, -.1), (-.26, -.4)], [(.2, -.18), (.28, -.42)], [(.05, .05), (.1, .36)], [(.68, -.12), (.7, .32)], r=.04, z=.04))
    [Hl(lambda: Qlines('crack glow', *ls, r=.036, z=.01), 38, x) for x, ls in ((-.55, ([(-.35, -.2), (-.1, 0), (-.18, .22)], [(-.1, 0), (.25, .05), (.4, -.15)])), (.45, ([(-.3, .15), (0, .02), (.1, -.2)], [(0, .02), (.35, .2)])))]; [box(x, -.45, .14, .84, 'blackiron', 1.3, 0, .03) for x in (-.98, .98)]; [Qhalf(.655, .52, .14, 'blackiron', x, -.03) for x in (-.98, .98)]
@Hchest('geode')
def _():
    box(0, -.5, 2.0, .66, 'granite', 1.2, 0, .13); q = random.Random(5); [chunk(x, y, q.uniform(.2, .28), 'granite', i + 3, z, (1.2, 1, .7)) for i, (x, y, z) in enumerate(((-.82, -.6, .5), (-.3, -.66, .52), (.3, -.62, .52), (.84, -.6, .5), (.0, -.5, .5)))]
    sub(At(0, .1, 0), lambda: (Qhalf(.58, .36, 2.0, 'granite', 0, .06, 6, .1), [chunk(x, .2, q.uniform(.2, .27), 'granite', i + 20, z, (1.3, .8, .9)) for i, (x, z) in enumerate(((-.8, .25), (-.35, .3), (.15, .28), (.7, .25), (-.5, -.2), (.4, -.2)))])); box(0, -.02, 1.8, .28, 'amethyst#1', 1.04, 0, 0)
    for i, x in enumerate(np.linspace(-.9, .9, 15)): sub(At(x, -.2, .5) @ Rot(q.uniform(28, 55), 'X'), lambda: crystal('amethyst', 0, .05, q.uniform(.075, .11), q.uniform(.2, .36), q.uniform(-22, 22))); sub(At(x + .05, .2, .5) @ Rot(q.uniform(118, 140), 'X'), lambda: crystal('amethyst', 0, .02, q.uniform(.06, .09), q.uniform(.12, .22), q.uniform(-22, 22)))
@Hchest('rooted')
def _():
    Hplanks('swamp wood'); Qhalf(.6, .47, 2.04, 'swamp wood', 0, -.05, 7); Hrims('bark', 2.1); q = random.Random(9)
    for x0, x1, x2 in ((-1.0, -.7, -.85), (-.75, -.3, -.5), (-.3, -.62, -.2), (.25, .5, .2), (.55, .3, .75), (.98, .72, .9)): path(bend([(x0, -.84, .68), (x0 * .9 + .05, -.6, .7), (x1, -.3, .72), (x2, .02, .69), (x2 * .9, .28, .5), (x1 * .9, .43, .1), (x0 * .8, .4, -.2)]), q.uniform(.085, .115), 'root', .04)
    [path(bend([(a, -.2, .7), ((a + b) / 2, -.34 + q.uniform(-.1, .1), .76), (b, -.5, .7)]), .06, 'root', .04) for a, b in ((-.8, -.2), (.1, .7), (.8, .3))]; [leaf(x, y, .11, .27, a, 'leafy', z) for x, y, a, z in ((-.7, .3, 40, .52), (-.6, .32, -30, .5), (.2, .3, 20, .52), (.32, .3, -60, .54), (.86, .1, -30, .7), (-.24, -.3, 150, .8), (.68, -.5, 200, .78))]
    [ball(x, .4 - .3 * abs(z), .13, 'moss', z, (1.6, .5, 1)) for x, z in ((-.2, .1), (.55, .2), (.9, 0), (-.9, .05))]; [sub(At(x, y, .72), lambda: (rod((0, -.12, 0), (0, .04, 0), .045, 'bone'), ball(0, .07, .12, 'mushroom', 0, (1, .65, 1)))) for x, y in ((-.04, -.66), (.12, -.7))]; Hpad('old bronze', 0, -.12, .9)
@Hchest('dragon')
def _():
    Hbody('dragon', bev=.08); Qhalf(.6, .47, 2.04, 'dragon', 0, -.05); [sub(At(x, -.55 + r * .2, .62) @ Rot(-14, 'X'), lambda: leaf(0, .05, .125, .3, 180, 'red plate', .05)) for r in range(3) for x in np.linspace(-.88, .88, 8) + .11 * (r % 2) - .055]
    [Hl(lambda: leaf(0, .13, .135, .27, 180, 'red plate', .03), a, x + .1 * (k % 2) - .05) for k, a in enumerate((72, 48, 24)) for x in np.linspace(-.92, .92, 9)]; [box(x, -.45, .13, .82, 'blackiron', 1.3, 0, .03) for x in (-1.0, 1.0)]; [Qhalf(.66, .52, .13, 'blackiron', x, -.05) for x in (-1.0, 1.0)]; box(0, -.82, 2.12, .1, 'blackiron', 1.3, 0, .03); box(0, -.05, 2.12, .08, 'blackiron', 1.32, 0, .03)
    [rod((x, .38, .02), (x * 1.03, .62 - .1 * abs(x), -.06), .1, 'bone', .008) for x in (-.72, -.36, 0, .36, .72)]
    for s in (-1, 1): [path(bend([(s * (.12 + i * .15), .1, .66), (s * (.12 + i * .15), .02, .8), (s * (.1 + i * .13), -.16, .8), (s * (.08 + i * .11), -.34 + .05 * i, .7)]), .07, 'horn' if 'horn' in SPEC else 'bone', .01) for i in range(3)]
@Hchest('clockwork')
def _():
    Hbody('darkwood'); Qhalf(.6, .47, 2.0, 'darkwood', 0, -.05); Hrims('brass'); [box(x, -.45, .16, .82, 'brass', 1.3, 0, .03) for x in (-.98, .98)]; [Qhalf(.65, .52, .16, 'brass', x, -.05) for x in (-.98, .98)]; box(0, -.45, 1.74, .6, 'black', .04, .6, 0)
    Hf(lambda: [(sub(At(x, y, z), lambda: (gear(R, n, m, .09), ring(0, 0, R * .5, .025, 'darkwood', .05), disc(R * .22, 'steel', .1, 0, 0, .05)))) for x, y, R, n, m, z in ((0, -.02, .38, 12, 'brass', .08), (-.5, .08, .27, 9, 'copper', .05), (.5, -.1, .27, 9, 'bronze', .05), (-.74, -.2, .17, 7, 'gold', .1), (.76, .16, .18, 7, 'worn tin', .1), (-.36, -.26, .14, 6, 'worn tin', .11), (.33, .24, .14, 6, 'gold', .11))])
    [Hl(lambda: (gear(.24, 9, m, .1, .04), disc(.07, 'steel', .1, 0, 0, .1)), 40, x) for x, m in ((-.5, 'bronze'), (.5, 'copper'))]; Hl(lambda: (disc(.22, 'cream', .06, 0, 0, .05), ring(0, 0, .22, .045, 'gold', .07), rod((0, 0, .1), (0, .16, .1), .022, 'black'), rod((0, 0, .1), (.1, -.05, .1), .022, 'black')), 42)
@Hchest('chained')
def _():      # somebody really meant it
    Hplanks('darkwood', 3); Qhalf(.6, .47, 2.04, 'darkwood', 0, -.05, 7); Hrims('rust'); [box(x, -.45, .15, .82, 'rust', 1.29, 0, .03) for x in (-.97, .97)]; [Qhalf(.65, .51, .15, 'rust', x, -.05) for x in (-.97, .97)]
    Hchain((-1.0, -.72, .74), (1.0, .0, .74), 'worn tin', r=.1); Hchain((-1.0, .0, .72), (1.0, -.72, .72), 'worn tin', r=.1)
    for x in (-.5, .5): [Hl(lambda: sub(Rot(62 * (i % 2), 'Y'), lambda: ring(0, 0, .1, .034, 'worn tin', .06, 0, 'X', 1.35)), a, x) for i, a in enumerate((8, 30, 52, 74, 96))]
    Hpad('old gold', 0, -.34, 1.25)
@Hchest('royal')
def _():
    Hbody('velvet', bev=.05); Qhalf(.6, .47, 2.04, 'velvet', 0, -.05, 16); Hrims('gold', 2.14, .11); Hstraps('gold', (-.98, .98), .15); Hstraps('gold', (-.34, .34), .09)
    Hf(lambda: (cutgem('ruby', 0, .0, .24, .08), ring(0, 0, .25, .045, 'gold', .06), [(cutgem(c, x, 0, .16, .06), ring(x, 0, .17, .035, 'gold', .04), [do(lambda: swirl(.12, 1.3, 0, 0, .026, 'gold', .015), x + dx, dy, 1, a, .03) for dx, dy, a in ((-.17, .2, 0), (.17, .2, 90), (-.17, -.2, 270), (.17, -.2, 180))]) for x, c in ((-.66, 'sapphire'), (.66, 'emerald'))]))
    [Hl(lambda: (cutgem(c, 0, 0, .13, .05), ring(0, 0, .14, .035, 'gold', .03)), 40, x) for x, c in ((-.66, 'emerald'), (0, 'sapphire'), (.66, 'ruby'))]; [ball(x, .44, .075, 'pearl') for x in np.linspace(-.85, .85, 9)]
@Hchest('cathedral')
def _():      # the lights are on
    box(0, -.5, 1.96, .66, 'darkstone', 1.04, 0, .02); box(0, -.82, 2.12, .13, 'stone', 1.26, 0, .03); box(0, -.14, 2.1, .09, 'stone', 1.2, 0, .03); sub(Rot(90, 'Y'), lambda: slab([(-.6, -.12), (.6, -.12), (0, .46)], 'slate', 1.94, 0, .02)); [sub(At(x, 0, 0) @ Rot(90, 'Y'), lambda: slab([(-.68, -.12), (.68, -.12), (0, .56)], 'stone', .12, 0, .03)) for x in (-.98, .98)]
    for i, x in enumerate((-.72, -.36, 0, .36, .72)): m = ('stained blue', 'stained red', 'stained gold')[(i + i // 3) % 3]; slab([(x - .11, -.74), (x + .11, -.74), (x + .11, -.42), (x, -.23), (x - .11, -.42)], m, .04, .53, 0); path([(x - .12, -.74, .55), (x - .12, -.42, .55), (x, -.21, .55), (x + .12, -.42, .55), (x + .12, -.74, .55)], .032, 'stone'); rod((x, -.74, .56), (x, -.24, .56), .016, 'blackiron'); rod((x - .1, -.52, .56), (x + .1, -.52, .56), .016, 'blackiron')
    for x in (-.9, -.54, -.18, .18, .54, .9): box(x, -.5, .09, .64, 'stone', .22, .56, .02); rod((x, -.18, .62), (x, .06, .62), .06, 'stone', .008)
    sub(At(0, .17, .3) @ Rot(-44, 'X'), lambda: ([box(x, y, .2, .03, 'darkstone', .03, .0, .005) for y in (-.24, -.08, .08, .24) for x in np.linspace(-.8, .8, 8) + (.05 if y in (-.08, .24) else -.05)], disc(.2, 'stone', .1, 0, 0, .02), disc(.14, 'stained red', .1, 0, 0, .04), around(6, lambda: rod((0, 0, .1), (0, .16, .1), .02, 'stone')))); rod((-1.0, .47, 0), (1.0, .47, 0), .05, 'stone')
@Hchest('kraken')
def _():
    Hplanks('darkwood'); Qhalf(.6, .47, 2.0, 'darkwood', 0, -.05, 7); Hrims('old bronze', 2.08); Hf(lambda: Lmotif('anchor', 'old bronze', .02, -.02, .26, 0, .05))
    for p, r in (([(-.7, .42, -.2), (-.66, .4, .3), (-.76, .1, .7), (-.6, -.25, .74), (-.86, -.5, .72), (-.7, -.72, .74), (-.5, -.64, .76)], .15), ([(.62, .42, -.2), (.72, .4, .28), (.58, .12, .7), (.78, -.16, .74), (.56, -.42, .74), (.72, -.7, .76), (.92, -.6, .74)], .15), ([(-.1, .45, -.1), (.06, .44, .3), (-.08, .2, .62), (.14, .04, .76), (.3, .1, .72), (.28, .2, .7)], .12), ([(1.0, -.8, .5), (.9, -.84, .72), (.4, -.8, .76), (.24, -.66, .76), (.34, -.58, .78)], .1)):
        c = bend(p); path(c, r, 'kraken', .035); [ball(c[i][0] + r * .1, c[i][1] - .02, r * (.42 - .22 * i / len(c)), 'sucker', c[i][2] + r * (.86 - .6 * i / len(c)), (1, 1, .5)) for i in range(4, len(c) - 1, 2)]
@Hchest('spider', 88)
def _():
    box(0, -.45, 2.0, .8, 'gray leather', 1.18, 0, .03); box(0, .08, 2.08, .24, 'gray leather', 1.26, 0, .05); [box(x, -.42, .14, .86, 'tarnish', 1.26, 0, .03) for x in (-.95, .95)]; box(0, -.82, 2.08, .1, 'tarnish', 1.28, 0, .03); box(0, -.03, 2.1, .06, 'tarnish', 1.3, 0, .02)
    def web(x0, y0, R, a0, a1, n, z, mat='white'):
        A = np.linspace(math.radians(a0), math.radians(a1), n); [rod((x0, y0, z), (x0 + R * math.cos(a), y0 + R * math.sin(a), z), .018, mat) for a in A]
        for k in (.32, .56, .8): P = [(x0 + R * k * c * math.cos(a), y0 + R * k * c * math.sin(a), z) for i in range(n - 1) for a, c in ((A[i], 1), ((A[i] + A[i + 1]) / 2, .86))] + [(x0 + R * k * math.cos(A[-1]), y0 + R * k * math.sin(A[-1]), z)]; path(P, .016, mat)
    web(-.98, -.06, .86, -88, -2, 5, .67); web(.98, -.8, .7, 92, 178, 5, .67); Ht(.215, lambda: web(1.0, -.6, 1.0, 92, 178, 5, 0))
    sub(At(.1, -.38, .66) @ Matrix.Scale(.86, 4), lambda: (ball(0, -.12, .23, 'spider red', .08, (1, 1.2, .8)), ball(0, .17, .14, 'spider red', .1), Lmotif('hourglass', 'black', 0, -.12, .1, 0, .25), [path(bend([(s * .1, .16 - i * .05, .1), (s * .32, .34 - i * .2, .24), (s * .52, .2 - i * .27, .03)]), .042, 'spider red', .018) for s in (-1, 1) for i in range(4)]))
    sub(At(-.45, .24, .1), lambda: (ball(0, .05, .17, 'white', 0, (1.6, .8, .9), .2), [ring(x, .05, .14, .02, 'linen', 0, 90, 'Y') for x in (-.12, .02, .14)]))
@Hchest('thorns', tips=1.4)
def _():
    Hbody('black wood'); Qhalf(.6, .47, 2.0, 'black wood', 0, -.05, 7); Hrims('blackiron', 2.08); q = random.Random(12)
    for k, y in enumerate((-.62, -.3)):
        P = [(x, y + .15 * math.sin(x * 5 + k * 2.4), .71 + .04 * math.cos(x * 5)) for x in np.linspace(-1.02, 1.02, 26)]; path(P, .062, 'thorn green'); [rod(p, (p[0] + .06, p[1] + (.17 if i % 2 else -.17), p[2] + .05), .042, 'thorn green', .004) for i, p in enumerate(P[1::3])]
    P = [(x, .1 + .13 * math.sin(x * 4.2), .6) for x in np.linspace(-1.0, 1.0, 22)]; path(P, .062, 'thorn green'); [rod(p, (p[0] - .05, p[1] + (.18 if i % 2 else -.15), p[2] + .08), .042, 'thorn green', .004) for i, p in enumerate(P[1::3])]
    P = [(x, .4 + .05 * math.cos(x * 6), .12 + .18 * math.sin(x * 4.6)) for x in np.linspace(1.0, -1.0, 22)]; path(P, .06, 'thorn green', .045); [rod(p, (p[0] - .05, p[1] + .16, p[2] + (.14 if i % 2 else -.06)), .042, 'thorn green', .004) for i, p in enumerate(P[1::3])]
    for x, y, z, r in ((-.72, -.34, .78, .19), (-.1, -.58, .8, .22), (.62, -.38, .78, .2), (.2, .06, .68, .2), (-.5, .14, .64, .16), (.86, .12, .6, .14)):
        sub(At(x, y, z) @ Matrix.Scale(r, 4), lambda: (ball(0, 0, .7, 'deep red', -.1), around(5, lambda: ball(0, .55, .5, 'deep red', .0, (1, .8, .5))), around(5, lambda: ball(0, .3, .4, 'seal wax', .3, (1, .8, .5)), 36), swirl(.34, 1.4, 0, .6, .07, 'deep red'))); [leaf(x, y, .1, .3, a, 'leafy', z - .1) for a in (70, 200)]
@Hchest('flesh', 88)
def _():      # still warm
    ball(0, -.47, 1, 'flesh', 0, (1.0, .42, .62), .12); box(0, -.45, 1.86, .74, 'flesh', 1.14, 0, .2); Qhalf(.56, .43, 1.9, 'flesh', 0, .0, 14, .12); path([(x, -.03 + .03 * math.sin(x * 9), .62) for x in np.linspace(-.96, .96, 18)], .075, 'meat')
    [do(lambda: rod((0, -.14, 0), (0, .14, 0), .032, 'ink'), x, -.03, 1, q_, .7) for x, q_ in zip(np.linspace(-.86, .86, 9), (12, -9, 6, -14, 10, -5, 15, -8, 5))]
    def seam(pts, k=.13):
        path(pts, .035, 'ink')
        for a, b in zip(pts, pts[1:]):
            a, b = np.array(a, float), np.array(b, float); d = b - a; n = max(1, round(np.linalg.norm(d) / .16)); t = math.degrees(math.atan2(d[1], d[0]))
            for i in range(n): p = a + d * (i + .5) / n; sub(At(*p) @ Rot(t + 90 + 14 * (i % 2 * 2 - 1), 'Z'), lambda: rod((-k, 0, .03), (k, 0, .03), .028, 'linen'))
    slab([(-.9, -.8), (-.32, -.8), (-.45, -.16), (-.9, -.2)], 'fat', .06, .62, .03); slab([(.3, -.42), (.9, -.3), (.9, -.8), (.42, -.8)], 'tan', .06, .62, .03)      # patched up from different owners
    seam([(-.9, -.18, .66), (-.45, -.16, .67), (-.32, -.8, .66)]); seam([(.42, -.8, .66), (.3, -.42, .67), (.9, -.3, .66)]); seam([(-.35, -.02, .62), (-.25, .2, .52), (-.4, .4, .15)]); seam([(.9, .2, .5), (.45, .26, .46), (.25, .42, .1)])
    slab([(-.13, .12), (.13, .12), (.15, -.42), (0, -.55), (-.15, -.42)], 'darkleather', .1, .66, .03); ring(0, -.3, .13, .045, 'worn tin', .75); ball(0, .02, .055, 'worn tin', .74); [path(bend([(s * .62, .2, .55), (s * .62, .08, .74), (s * .6, -.16, .74), (s * .5, -.18, .68)]), .05, 'worn tin', .02) for s in (-1, 1)]
@Hchest('sunken')
def _():
    Hplanks('swamp wood'); Qhalf(.6, .47, 2.04, 'swamp wood', 0, -.05, 7); Hrims('copper'); Hstraps('copper', (-.96, -.4, .4, .96), .14); Hpad('old bronze', 0, -.14, 1); q = random.Random(8)
    for x, y, r in ((-.72, -.6, .13), (-.56, -.7, .1), (-.82, -.38, .09), (.7, -.3, .12), (.82, -.16, .09), (.2, -.7, .1), (.34, -.62, .07)): ball(x, y, r, 'oldbone', .63, (1, 1, .7), .5); ball(x, y, r * .5, 'black', .63 + r * .52, (1, 1, .5))
    for x, z, s in ((.68, .3, 1), (-.66, .32, .85)): [path(bend([(x, .22, z), (x + .13 * a, .42 * s, z + .06), (x + .27 * a, (.62 - .07 * abs(a)) * s, z + .04)]), .065, 'coral', .035) for a in (-1, 0, 1)]
    [path([(x + .05 * math.sin(k * 1.7 + x * 7), .32 - .11 * k, .5 + .24 * min(1, k * .3)) for k in range(n)], .06, 'kelp', .02) for x, n in ((-.2, 8), (-.08, 5), (.14, 6), (.96, 8))]; sub(At(-.18, -.62, .7) @ Rot(20, 'Z'), lambda: (around(5, lambda: rod((0, 0, 0), (0, .24, 0), .085, 'orange', .025)), ball(0, 0, .09, 'orange', .02)))
@Hchest('runestone')
def _():
    box(0, -.42, 2.0, .84, 'darkstone', 1.18, 0, .07); box(0, .12, 2.08, .3, 'darkstone', 1.28, 0, .1); box(0, -.03, 1.96, .06, 'rune', 1.2, 0, 0)
    g = (([(0, -.24), (0, .24), (.17, .08)], [(0, .06), (-.17, .2)]), ([(-.13, -.24), (-.13, .24), (.14, .06), (-.13, -.04)],), ([(-.15, 0), (0, .24), (.15, 0), (0, -.24), (-.15, 0)], [(0, -.08), (0, .08)]), ([(-.13, -.24), (.13, .24)], [(.13, -.24), (-.13, .24)], [(-.15, 0), (.15, 0)]), ([(.12, -.24), (-.12, .0), (.12, .24)], [(-.12, -.24), (-.12, .24)]))
    Hf(lambda: [(slab([(x - .17, -.33), (x + .17, -.33), (x + .17, .33), (x - .17, .33)], 'slate', .06, .0, .03), sub(At(x, 0, 0), lambda: Qlines('rune', *g[i], r=.034, z=.05))) for i, x in enumerate((-.78, -.39, 0, .39, .78))]); Ht(.28, lambda: (ring(0, 0, .42, .03, 'rune'), [do(lambda: Qlines('rune', *g[i % 5], r=.03, z=0), x, 0, .8) for i, x in enumerate((-.78, 0, .78))]))
    [ball(x, y, .1, 'moss', z, (1.5, .5, 1)) for x, y, z in ((-.9, .28, .5), (.7, .27, .55), (.98, -.76, .56))]
@Hchest('marble')
def _():
    box(0, -.42, 1.86, .7, 'marble', 1.06, 0, .03); box(0, -.8, 2.12, .14, 'marble', 1.3, 0, .04); box(0, -.03, 2.12, .14, 'marble', 1.3, 0, .04); Qhalf(.54, .38, 1.96, 'marble', 0, .04, 16); box(0, -.12, 2.02, .05, 'gold', 1.24, 0, .01); box(0, -.71, 2.02, .05, 'gold', 1.24, 0, .01)
    for x in (-.92, -.42, .42, .92): rod((x, -.7, .55), (x, -.14, .55), .09, 'marble'); [rod((x + d, -.68, .63 - abs(d) * .3), (x + d, -.16, .63 - abs(d) * .3), .014, 'granite') for d in (-.045, .045)]; [box(x, y, .22, .07, 'gold', .22, .56, .02) for y in (-.67, -.17)]
    Hf(lambda: (Lmotif('laurel' if 'laurel' in MOTIFS else 'crown', 'gold', 0, .02, .24, 0, .0), [(ring(x, 0, .13, .03, 'gold', -.04), ball(x, 0, .08, 'gold', -.04, (1, 1, .5))) for x in (-.67, .67)])); Hl(lambda: (Qlines('granite', [(-.8, -.1), (-.5, .05), (-.35, -.08)], [(-.5, .05), (-.4, .22)], [(.35, .1), (.55, -.05), (.8, .06)], r=.014, z=.02)), 40, 0, .4, .54); [Qhalf(.575, .415, .08, 'gold', x, .04, 16) for x in (-.9, .9)]
@Hchest('lacquer', 86)
def _():
    box(0, -.45, 1.96, .72, 'lacquer', 1.16, 0, .06); box(0, -.03, 2.08, .1, 'black wood', 1.28, 0, .03); box(0, .12, 2.0, .24, 'lacquer', 1.2, 0, .09); box(0, -.82, 2.04, .09, 'black wood', 1.24, 0, .03); [box(x, -.87, .3, .12, 'black wood', 1.2, 0, .03) for x in (-.8, .8)]
    c = lambda x, y, r: [path(arc(x + dx * r, y + dy * r, r * .62, a0, a0 + 200, 8), .024, 'gold') for dx, dy, a0 in ((-.8, -.05, 60), (0, .3, 0), (.8, -.05, -80))]
    Hf(lambda: (sub(At(0, 0, -.01), lambda: (c(-.62, .1, .19), c(.66, -.1, .19), c(-.44, -.2, .13), c(.42, .2, .13))), disc(.25, 'gold', .08, 0, .02, .01), ring(0, .02, .25, .035, 'old gold', .05), box(0, -.02, .1, .22, 'black wood', .06, .07, .02), ring(0, -.16, .09, .03, 'old gold', .11)))
    for x in (-.86, .86): [(box(x + (.02 if x > 0 else -.02), y, .22, .2, 'gold', 1.2, 0, .04)) for y in (-.7, -.2)]
    Ht(.24, lambda: [c(x, y, .2) for x, y in ((-.55, -.1), (.55, -.1), (0, .15))])
@Hchest('demon')
def _():      # do not kiss it
    Hbody('worn tin', bev=.06); Qhalf(.6, .47, 2.04, 'worn tin', 0, -.05); Hstraps('blackiron', (-.96, .96), .16, nail='steel'); box(0, -.82, 2.12, .1, 'blackiron', 1.3, 0, .03)
    for s in (-1, 1):
        slab([(s * .1, .02), (s * .56, .24), (s * .52, .04), (s * .24, -.08)], 'black', .06, .62, 0); path(bend([(s * .05, .0, .68), (s * .3, .18, .7), (s * .64, .34, .62)]), .085, 'worn tin', .05); path(bend([(s * .5, .28, .44), (s * .82, .38, .5), (s * .92, .56, .44), (s * .78, .7, .4)]), .12, 'bone', .012); ball(s * .36, -.2, .14, 'worn tin', .58, (1.3, .7, .5))
    ball(0, -.12, .13, 'worn tin', .64, (1, 1.2, .8)); [ball(s * .06, -.18, .04, 'black', .72, (1, 1, .6)) for s in (-1, 1)]; m = lambda x, k: -.31 - k * x * x      # a snarl: the corners hang down
    slab([(x, m(x, .55)) for x in np.linspace(-.62, .62, 9)] + [(x, -.7 - .14 * x * x) for x in np.linspace(.62, -.62, 9)], 'black', .06, .62, 0); path([(x, m(x, .55), .69) for x in np.linspace(-.66, .66, 13)], .055, 'worn tin'); path([(x, -.73 - .1 * x * x, .68) for x in np.linspace(-.66, .66, 13)], .05, 'worn tin'); [path(bend([(s * .16, -.2, .68), (s * .42, -.3, .68), (s * .74, -.62, .64)]), .045, 'worn tin', .03) for s in (-1, 1)]
    [rod((x, m(x, .55), .68), (x, m(x, .55) - l, .72), .058, 'bone', .008) for x, l in ((-.48, .22), (-.31, .34), (-.1, .17), (.1, .17), (.31, .34), (.48, .22))]; [rod((x, -.73, .67), (x, -.73 + l, .71), .05, 'bone', .008) for x, l in ((-.42, .14), (-.2, .22), (0, .17), (.2, .22), (.42, .14))]
@Hchest('spiked', tips=1.4)
def _():
    Hbody('rust'); Qhalf(.56, .4, 2.0, 'rust', 0, -.05, 7); Hrims('worn tin', 2.1); [box(x, -.45, .13, .8, 'worn tin', 1.27, 0, .03) for x in (-.96, -.32, .32, .96)]; [Qhalf(.6, .44, .13, 'worn tin', x, -.05) for x in (-.96, -.32, .32, .96)]
    spike = lambda x, y, z, dx, dy, dz: (ball(x, y, .12, 'worn tin', z, (1, 1, .7)), rod((x, y, z), (x + dx, y + dy, z + dz), .09, 'steel', .006))
    [spike(x, y, .6, x * .06, -.17, .34) for x in (-.64, .64) for y in (-.28, -.62)]; [spike(x, -.62, .6, 0, -.17, .34) for x in (0,)]; [Hl(lambda: spike(0, 0, 0, 0, .0, .36), a, x, .4, .56) for x in (-.64, 0, .64) for a in (36, 78)]; Hpad('blackiron', 0, -.18, .95)
@Hchest('keg')
def _():      # sounds full
    P = lambda r: [(r * (.9 + .13 * (1 - (y / 1.0) ** 2)), y) for y in np.linspace(-1, 1, 13)]; cy = -.2
    sub(At(0, cy, 0) @ Rot(90, 'Z'), lambda: (lathe(P(.62), 'black', 40), [sub(Rot(a, 'Y'), lambda: mesh([(x * .62 * math.tan(.128) * d, y, x * .63) for x, y in [(r / .62, y) for r, y in P(.62)] for d in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(12)], 'oak' if k % 3 else 'wood', False)) for k, a in enumerate(range(0, 360, 15))],
        [lathe([(.62 * (.9 + .13 * (1 - y * y)) + .02, y - w), (.62 * (.9 + .13 * (1 - y * y)) + .05, y), (.62 * (.9 + .13 * (1 - y * y)) + .02, y + w)], 'worn tin', 40) for y, w in ((-.92, .07), (-.42, .065), (.42, .065), (.92, .07))]))
    [(slab([(x - .3, -.86), (x + .3, -.86), (x + .2, -.56), (x - .2, -.56)], 'darkwood', 1.1, 0, .03)) for x in (-.66, .66)]; box(0, -.84, 2.0, .1, 'darkwood', 1.0, 0, .03); sub(At(0, -.24, .66) @ Matrix.Scale(1.35, 4), lambda: (disc(.18, 'brass', .08), ring(0, 0, .17, .035, 'gold', .05), rod((0, 0, 0), (0, -.05, .24), .065, 'gold'), rod((0, -.05, .22), (0, -.24, .24), .06, 'gold', .075), rod((0, .02, .16), (0, .2, .18), .04, 'gold'), box(0, .22, .3, .08, 'gold', .08, .18, .03)))
    path([(.0, -.56, .96), (.0, -.74, .92)], .035, 'red'); [ball(x, .03, .04, 'steel', .66) for x in (-.42, .42)]; [ball(x, cy, .04, 'steel', .68) for x in (-.42, .42)]
@Hchest('grimoire', 88)
def _():      # nobody has finished it
    box(0, -.78, 2.1, .14, 'greenleather', 1.3, 0, .05); box(0, .2, 2.1, .14, 'greenleather', 1.3, 0, .05); box(.0, -.29, 1.92, .86, 'parched', 1.14, 0, .02)
    q = random.Random(10); [box(q.uniform(-.02, .02), -.68 + i * .052, 1.94 + q.uniform(-.04, .02), .02, 'parched' if i % 3 else 'darkwood', 1.16 + q.uniform(-.02, .03), 0, .004) for i in range(16)]
    for x in (-1, 1): [box(x * .9, y, .32, .19, 'old gold', 1.36, 0, .05) for y in (-.78, .2)]
    for x in (-.45, .45): box(x, -.29, .2, 1.08, 'darkleather', .08, .65, .02); box(x, -.29, .29, .28, 'old gold', .1, .67, .04); ball(x, -.29, .07, 'ruby', .73, (1, 1, .6)); [ball(x, y, .05, 'gold', .7) for y in (.2, -.78)]
    Ht(.28, lambda: (Lmotif('pentagram', 'old gold', 0, 0, .46, 0, .01), [ball(x * .86, y * .46, .07, 'gold', .02, (1, 1, .6)) for x in (-1, 1) for y in (-1, 1)])); slab([(-.07, .0), (.07, .0), (.07, -.42), (0, -.34), (-.07, -.42)], 'redcloth', .04, .62, .0)
