# A selection of gear to choose from, at its real size in the bag: blades, armor, robes, helmets, jewelry, belts, shoes, shields.
# Run by render.py inside its own names, after loot.py (blender -b -P tools/render.py -- wear, or just wear_dagger, wear_robe ...).
# 32 px is one unit, except for one-cell things, which run -1 to 1. art/l_<group>_<name>.png, listed by src/picks.js.
WEAR = {}
CELLS = {'dagger': (1, 2), 'sword': (1, 3), 'bigsword': (2, 3), 'leather': (2, 3), 'metal': (2, 3), 'robe': (2, 3), 'helmet': (2, 2), 'ring': (1, 1), 'amulet': (1, 1), 'belt': (2, 1), 'shoes': (2, 2), 'smallshield': (2, 2), 'largeshield': (2, 3)}
def wear(group, name):
    def add(f): WEAR[f'l_{group}_{name}'] = (CELLS[group][0] * 32, CELLS[group][1] * 32, f); return f
    return add
SPEC.update({
    'tan': ('#b88452', '#5c3a20', 0, .6, 5, .4, 0), 'darkleather': ('#4c3a34', '#1a1210', 0, .5, 5, .4, 0), 'redleather': ('#8c3028', '#340e0c', 0, .5, 5, .35, 0), 'greenleather': ('#5c7444', '#1e2a18', 0, .6, 5, .4, 0), 'hide': ('#a07a58', '#4a3222', 0, .9, 4, .6, 0),
    'blue cloth': ('#34509c', '#10183c', 0, .9, 4, .3, 0), 'purple cloth': ('#6c3c84', '#22102e', 0, .9, 4, .3, 0), 'white cloth': ('#dcd4c4', '#8c8274', 0, .9, 4, .3, 0), 'green cloth': ('#48703c', '#142414', 0, .9, 4, .3, 0),
    'black cloth': ('#38343c', '#100e12', 0, .9, 4, .3, 0), 'brown cloth': ('#805c3c', '#34221a', 0, .95, 4, .4, 0), 'gray cloth': ('#8c8480', '#3e3a3a', 0, .95, 4, .4, 0), 'gold cloth': ('#dcac48', '#7c5018', .2, .6, 5, .3, 0), 'orange cloth': ('#d87028', '#7a2c10', 0, .9, 4, .3, .05),
    'plate': ('#b4bac4', '#565a64', .55, .34, 3, .2, 0), 'dark plate': ('#5c5e6c', '#1e1e26', .55, .38, 3, .25, 0), 'gold plate': ('#e8b450', '#8a5a1c', .55, .34, 3, .2, 0), 'red plate': ('#a82c2c', '#400c10', .35, .3, 3, .2, 0), 'bronze plate': ('#c0844c', '#5c3618', .5, .4, 4, .3, 0), 'blue plate': ('#5878b0', '#1c2848', .45, .32, 3, .2, 0), 'green plate': ('#6aa088', '#2a4c40', .4, .45, 4, .35, 0),
    'rune': ('#ff5030', '#ff3018', 0, .5, 1, 0, 2.2), 'cold': ('#a8ecff', '#58b0e0', 0, .3, 2, 0, .9), 'snake': ('#7c9c48', '#2c3c18', 0, .35, 9, .6, 0),
})

# ------------------------------------------------------------------ helpers
def zat(z, x, y): return float(z(np.array([[float(x)]]), np.array([[float(y)]]))[0, 0])
ALL = (-1.05, 1.05, -1.5, 1.5); SQ = (-1, 1, -1, 1)
def skin(z, mat, mask=None, lift=0., rough=.03, b=ALL, res=75):  # a surface, or a part of it lying on top in another material
    relief(lambda X, Y: z(X, Y) + lift if mask is None else np.where(mask(X, Y), z(X, Y) + lift, -9), mat, *b, res, rough=rough)
def lace(z, pts, r, mat, lift=0.): path([(x, y, zat(z, x, y) + lift) for x, y in pts], r, mat)
def studs(z, pts, r, mat, lift=0.): [ball(x, y, r, mat, zat(z, x, y) + lift) for x, y in pts if zat(z, x, y) > .02]
def both(f): f(-1); f(1)
def fang(y0, y1, w, c=None, mat='steel', z=0, h=.4, n=28, spine=0):      # a blade from y0 to y1: half width w(t), middle c(t), ridge at spine
    v, f = [], []
    for i in range(n + 1):
        t = i / n; y = y0 + (y1 - y0) * t; m = c(t) if c else 0; a = max(w(t), .004); v += [(m - a, y, z), (m + spine * a, y, z + h * a + .012), (m + a, y, z)]
    for i in range(n): a, b = i * 3, i * 3 + 3; f += [(a, a + 1, b + 1, b), (a + 1, a + 2, b + 2, b + 1)]
    return mesh(v, f, mat, False)
def taper(w, tip=.22, k=.2, e=1): return lambda t: w * (1 - k * min(t, 1 - tip)) * min(1, max(0, (1 - t) / tip)) ** e
def hold(y0, y1, r=.075, mat='leather', wire='darkwood', step=.11):       # a wrapped grip
    rod((0, y0), (0, y1), r, mat); [ring(0, y0 + step * (i + .5), r, .02, wire, tilt=76) for i in range(int((y1 - y0) / step))]
def cutgem(col, x, y, s, z=0, out=None, **k): sub(At(x, y, z) @ Matrix.Scale(s, 4), lambda: cut(out or ngon(8, .9), col, **k))
def bar2(y, w, mat, h=.12, z=.02, d=.2, drop=0): path([(-w, y - drop, z), (-w * .5, y - drop * .2, z), (0, y, z), (w * .5, y - drop * .2, z), (w, y - drop, z)], h / 2, mat) if drop else box(0, y, w * 2, h, mat, d, z, .04)

# NOT USED: these first daggers, swords and big swords are replaced by the ones in arms.py.
# ------------------------------------------------------------------ daggers: 1 x 2, x to .5, y to 1
@wear('dagger', 'iron')
def _(): fang(-.32, .95, taper(.13)); bar2(-.36, .3, 'iron'); hold(-.82, -.4); ball(0, -.86, .1, 'iron')
@wear('dagger', 'rusty')
def _(): fang(-.32, .8, lambda t: .14 * (1 - .15 * t) * (1 if t < .82 else max(.1, (1 - t) / .18)) * (1 - .25 * (abs(t - .45) < .04) - .2 * (abs(t - .66) < .03)), mat='rust'); bar2(-.36, .26, 'rust'); hold(-.82, -.4, mat='darkwood', wire='rust'); ball(0, -.86, .09, 'rust')
@wear('dagger', 'bone')
def _(): fang(-.35, .95, taper(.15, .5, .1), lambda t: .06 * math.sin(t * 3), 'bone', h=.6); hold(-.85, -.3, .08, 'hide', 'straw'); both(lambda s: ball(s * .12, -.9, .11, 'bone')); both(lambda s: rod((0, -.34, .04), (s * .3, -.22, .04), .07, 'oldbone', .02))
@wear('dagger', 'wavy_kris')
def _(): fang(-.34, .96, taper(.13, .3, .3), lambda t: .075 * math.sin(t * 15) * (1 - .5 * t), 'steel', n=48); path([(-.32, -.26, 0), (-.2, -.36, .04), (0, -.38, .06), (.2, -.36, .04), (.32, -.26, 0)], .06, 'gold'); hold(-.8, -.42, .07, 'redleather', 'gold'); ball(0, -.86, .1, 'ruby')
@wear('dagger', 'stiletto')
def _(): fang(-.35, .97, taper(.055, .9, .1), h=1); bar2(-.38, .24, 'steel', .08); both(lambda s: ball(s * .26, -.38, .07, 'steel')); hold(-.82, -.42, .055, 'steel', 'blackiron', .08); ball(0, -.86, .08, 'steel')
@wear('dagger', 'skinning_knife')
def _(): fang(-.3, .82, lambda t: .15 * (1 + .55 * math.sin(t * 2.6)) * min(1, (1 - t) / .3) ** .6, lambda t: -.02 + .2 * t * t, spine=.55); box(0, -.34, .24, .1, 'bronze', .2, 0, .03); rod((0, -.38), (-.04, -.88), .09, 'wood', .11); [ball(-.01 - .02 * i, -.5 - .16 * i, .03, 'bronze', .1) for i in range(3)]
@wear('dagger', 'obsidian')
def _():
    fang(-.32, .92, lambda t: .17 * min(1, (1 - t) / .5) * (1 + .16 * (int(t * 12) % 2)), mat='obsidian', h=.7, n=12); hold(-.86, -.28, .08, 'hide', 'straw', .08); [slab([(x, -.88), (x + .1, -.8), (x + .02, -.98)], 'feather', .03, .06, 0) for x in (-.14, .0, .1)]
@wear('dagger', 'gold_and_ruby')
def _(): fang(-.3, .95, taper(.12)); box(0, .1, .04, .7, 'gold', .02, .06, 0); path([(-.36, -.44, 0), (-.28, -.32, .03), (0, -.34, .05), (.28, -.32, .03), (.36, -.44, 0)], .06, 'gold'); hold(-.74, -.4, .07, 'gold', 'bronze'); cutgem('ruby', 0, -.34, .13, .1); ball(0, -.84, .13, 'gold'); cutgem('ruby', 0, -.84, .1, .11)
@wear('dagger', 'skull')
def _(): fang(-.2, .96, taper(.12), mat='dark plate'); both(lambda s: path([(s * .12, -.32, 0), (s * .3, -.24, 0), (s * .36, -.08, 0)], .055, 'blackiron', .01)); hold(-.86, -.45, .07, 'darkleather', 'blackiron'); skull('bone', 0, -.3, .3, .1); ball(0, -.88, .09, 'blackiron')
@wear('dagger', 'venom')
def _():
    fang(-.32, .95, taper(.13, .4), lambda t: .05 * math.sin(t * 4), 'steel'); fang(.1, .97, lambda t: .09 * min(1, 5 * t) * (1 - t) ** .6 + .004, lambda t: .05 * math.sin((.33 + t * .67) * 4), 'acid', z=.05); path([(.1, .2, .08), (.1, -.08, .08)], .035, 'acid', .05)
    path([(-.3, -.26, 0), (0, -.38, .05), (.3, -.26, 0)], .055, 'copper'); hold(-.8, -.4, .07, 'snake', 'copper'); ball(0, -.85, .1, 'emerald')
@wear('dagger', 'parrying_fork')
def _():
    fang(-.32, .95, taper(.09)); both(lambda s: path([(s * .02, -.3, 0), (s * .28, -.2, 0), (s * .33, .05, 0), (s * .3, .38, 0)], .05, 'steel', .01)); hold(-.84, -.36, .07, 'darkleather', 'steel'); ball(0, -.88, .09, 'steel')
@wear('dagger', 'broken')
def _(): slab([(-.13, -.32), (.13, -.32), (.12, .3), (.05, .16), (-.02, .4), (-.1, .22)], 'plate', .08, 0, .03); box(0, -.08, .04, .4, 'iron', .02, .06, 0); bar2(-.36, .28, 'bronze'); hold(-.84, -.4, .07, 'tan', 'darkwood'); ball(0, -.88, .09, 'bronze'); slab([(.2, .5), (.34, .62), (.24, .95), (.12, .72)], 'plate', .06, 0, .02)

# ------------------------------------------------------------------ swords: 1 x 3, x to .5, y to 1.5
def hilt(w=.36, g='iron', wrap='leather', wire='darkwood', pom=None, y=-.82, h=.12, drop=0): bar2(y, w, g, h, drop=drop); hold(-1.3, y - .04, .075, wrap, wire); ball(0, -1.36, .11, pom or g)
@wear('sword', 'short')
def _(): fang(-.78, .95, taper(.16)); hilt(.34, 'bronze')
@wear('sword', 'long')
def _(): fang(-.78, 1.46, taper(.14, .14)); box(0, .15, .045, 1.6, 'iron', .02, .065, 0); hilt(.42, 'steel', 'darkleather')
@wear('sword', 'rusty')
def _(): fang(-.78, 1.3, lambda t: .14 * (1 - .12 * t) * min(1, max(.1, (1 - t) / .1)) * (1 - .3 * (abs(t - .3) < .025) - .25 * (abs(t - .55) < .03) - .3 * (abs(t - .74) < .02)), mat='rust', n=44); hilt(.36, 'rust', 'darkwood', 'rust')
@wear('sword', 'saber')
def _(): fang(-.8, 1.42, taper(.125, .25, 0), lambda t: -.12 + .52 * (t - .25) ** 2, spine=-.5); path([(.0, -.8, .04), (.3, -.86, .04), (.36, -1.1, .04), (.1, -1.36, .04)], .05, 'gold'); hold(-1.3, -.82, .07, 'redleather', 'gold'); ball(0, -.8, .12, 'gold', .02, (1.6, .5, 1)); ball(0, -1.36, .09, 'gold')
@wear('sword', 'katana')
def _(): fang(-.7, 1.45, taper(.085, .1, .1), lambda t: -.1 + .22 * t * t, spine=-.45, h=.6); ball(0, -.74, .2, 'blackiron', 0, (1.1, .35, 1)); rod((0, -1.42), (0, -.76), .08, 'black cloth'); [box(0, -1.35 + i * .115, .115, .06, 'white cloth', .06, .07, .01, 40 if i % 2 else -40) for i in range(6)]
@wear('sword', 'rapier')
def _(): fang(-.72, 1.47, taper(.055, .6, .1), h=1); [path(arc(0, -.86, r, 180, 360, 9, z), .028, 'gold') for r, z in ((.34, 0), (.24, .14))]; ball(0, -.82, .2, 'gold', -.02, (1.7, .45, 1)); path([(.33, -.86, 0), (.3, -1.15, 0), (.06, -1.34, 0)], .03, 'gold'); hold(-1.3, -.86, .06, 'darkleather', 'gold', .08); ball(0, -1.36, .09, 'gold')
@wear('sword', 'falchion')
def _(): fang(-.78, 1.38, lambda t: .12 + .15 * t ** 2 if t < .74 else (.12 + .15 * .5476) * max(0, (1 - t) / .26) ** .55, lambda t: .07 * t - (.12 * ((t - .74) / .26) ** 2 if t > .74 else 0), spine=-.6, h=.3); hilt(.32, 'iron', 'wood', 'iron')
@wear('sword', 'bone_saw')
def _():
    fang(-.75, 1.4, taper(.11, .2, .3), None, 'oldbone', h=.7); [both(lambda s, i=i: slab([(s * .08, -.6 + i * .2), (s * (.27 - i * .012), -.5 + i * .2), (s * .08, -.42 + i * .2)], 'bone', .05, .02, .01)) for i in range(9)]
    skull('oldbone', 0, -.78, .36, .06); hold(-1.38, -.96, .075, 'hide', 'straw'); ball(0, -1.4, .09, 'bone')
@wear('sword', 'burning')
def _(): fang(-.76, 1.46, taper(.17, .4, .1), lambda t: .05 * math.sin(t * 19), 'flame', n=56); fang(-.74, 1.2, taper(.09, .5, .1), lambda t: .05 * math.sin(t * .92 * 19), 'flame2', z=.08, n=50); hilt(.38, 'blackiron', 'darkleather', 'blackiron', 'ruby', drop=-.1)
@wear('sword', 'ice')
def _():
    fang(-.76, 1.46, lambda t: .15 * (1 + .18 * (int(t * 9) % 2)) * min(1, (1 - t) / .35), None, 'ice', h=.8, n=14); [crystal('aqua', s * .2, -.62, .07, .24, -s * 24, .06) for s in (-1, 1)]; hilt(.36, 'steel', 'blue cloth', 'steel', 'sapphire#2')
@wear('sword', 'black_rune')
def _():
    fang(-.78, 1.46, taper(.16, .16, .1), mat='dark plate', h=.25); [(box(0, -.45 + i * .3, .03, .17, 'rune', .02, .07, 0), box(.03 * (-1) ** i, -.42 + i * .3, .09, .025, 'rune', .02, .07, 0, 35 * (-1) ** i)) for i in range(5)]
    hilt(.4, 'blackiron', 'black cloth', 'blackiron', 'ruby', drop=.12)
@wear('sword', 'kings_gold')
def _():
    fang(-.72, 1.46, taper(.14, .16)); fang(-.72, .5, taper(.07, .5), None, 'gold', z=.05); path([(-.42, -.66, 0), (-.3, -.8, .03), (0, -.8, .05), (.3, -.8, .03), (.42, -.66, 0)], .065, 'gold'); hold(-1.26, -.84, .075, 'purple cloth', 'gold')
    cutgem('sapphire', 0, -.8, .14, .1); ball(0, -1.34, .13, 'gold'); both(lambda s: ball(s * .43, -.64, .08, 'ruby'))

# ------------------------------------------------------------------ big swords: 2 x 3, x to 1, y to 1.5
def bighilt(w, g='iron', wrap='leather', wire='darkwood', pom=None, y=-.62, h=.15, drop=0): bar2(y, w, g, h, drop=drop); hold(-1.3, y - .04, .085, wrap, wire); ball(0, -1.35, .14, pom or g)
@wear('bigsword', 'greatsword')
def _(): fang(-.6, 1.46, taper(.23, .16, .12)); box(0, .2, .07, 1.4, 'iron', .02, .095, 0); bighilt(.62, 'iron')
@wear('bigsword', 'claymore')
def _():
    fang(-.56, 1.46, taper(.19, .14, .12)); hold(-1.3, -.62, .08, 'darkleather', 'steel'); ball(0, -1.36, .12, 'steel')
    def arm(s): rod((0, -.62, .02), (s * .66, -.34, .02), .07, 'steel', .05); [ball(s * .7 + dx, -.3 + dy, .06, 'steel', .02) for dx, dy in ((-.05, .05), (.07, .03), (.02, -.07))]
    both(arm)
@wear('bigsword', 'executioner')
def _():
    slab([(-.28, -.56), (.28, -.56), (.34, 1.3), (.2, 1.42), (-.2, 1.42), (-.34, 1.3)], 'plate', .1, 0, .06); box(0, .35, .09, 1.5, 'iron', .02, .055, 0); [ball(x, y, .06, 'black', .04, (1, 1, .4)) for x, y in ((-.15, 1.2), (.15, 1.2), (0, 1.27))]
    slab([(-.33, 1.1), (-.2, 1.42), (.2, 1.42), (.33, 1.12), (.26, .7), (.2, .95), (.12, .55), (.02, .92), (-.1, .72), (-.2, .98)], 'red', .02, .06, 0); bighilt(.5, 'blackiron', 'redleather', 'blackiron')
@wear('bigsword', 'flamberge')
def _(): fang(-.56, 1.46, lambda t: (.2 - .05 * t) * min(1, (1 - t) / .14), lambda t: .06 * math.sin(t * 27) * (1 - .3 * t), n=80); both(lambda s: slab([(s * .1, -.42), (s * .4, -.3), (s * .1, -.2)], 'steel', .06, 0, .02)); bighilt(.6, 'gold', 'redleather', 'gold', drop=.14)
@wear('bigsword', 'skull_cleaver')
def _():
    fang(-.4, 1.44, lambda t: (.26 + .1 * t) * min(1, (1 - t) / .22) ** .7, None, 'dark plate', h=.25); [both(lambda s, y=y: slab([(s * .24, y), (s * .5, y + .22), (s * .27, y + .2)], 'dark plate', .07, .01, .02)) for y in (0, .4, .8)]
    both(lambda s: path([(s * .2, -.5, .05), (s * .55, -.45, .05), (s * .75, -.1, .05)], .12, 'oldbone', .02)); hold(-1.36, -.72, .09, 'darkleather', 'blackiron'); skull('bone', 0, -.45, .55, .14); ball(0, -1.38, .11, 'blackiron')
@wear('bigsword', 'dragon_tooth')
def _():
    fang(-.55, 1.44, lambda t: .27 * (1 - t) ** .7 + .004, lambda t: .45 * t * t - .1 * t, 'bone', h=.7); relief(lambda X, Y: ell(X, Y, 0, 0, .4, .24, .25), 'dragon', -.5, .5, -.4, .4, at=(0, -.6), rough=.1); both(lambda s: path([(s * .3, -.6, .05), (s * .55, -.55, .05), (s * .62, -.3, .05)], .08, 'dragon', .02)); hold(-1.36, -.8, .09, 'redleather', 'gold'); ball(0, -1.38, .12, 'gold')
@wear('bigsword', 'crystal')
def _():
    fang(-.55, 1.46, lambda t: .26 * (1 + .12 * (int(t * 8) % 2)) * min(1, (1 - t) / .4), None, 'amethyst#2', h=.6, n=11); fang(-.5, 1.1, lambda t: .13 * min(1, (1 - t) / .5), lambda t: -.05, 'amethyst#3', z=.09, h=.5, n=7); [crystal('amethyst', s * x, -.5, .09, h, -s * a, .05) for s in (-1, 1) for x, h, a in ((.28, .34, 38), (.42, .24, 62))]
    bighilt(.46, 'steel', 'purple cloth', 'steel', 'amethyst#2')
@wear('bigsword', 'holy_sun')
def _():
    fang(-.5, 1.46, taper(.2, .16, .12)); fang(-.4, 1.0, taper(.08, .6), None, 'gold', z=.07); [spin(ridge([(.2, .06, .03), (.46 if a % 60 else .58, .004, .01)], 'gold'), a).location.__setattr__('y', -.58) for a in range(0, 360, 30)]
    hold(-1.3, -.78, .085, 'white cloth', 'gold'); ball(0, -.58, .25, 'gold', .02, (1, 1, .5)); cutgem('topaz', 0, -.58, .18, .13); ball(0, -1.36, .13, 'gold')

# ------------------------------------------------------------------ body armor: 2 x 3
def torso(sleeve=.0, hem=-1.2, waist=.1, neck=.36, flare=0., extra=None):      # sleeve 0 none, 1 to the elbow, 1.7 long
    ex, ey = .5 + .3 * min(sleeve, 1) + .04 * max(sleeve - 1, 0), .85 - .7 * sleeve
    def z(X, Y):
        A = np.abs(X); k = 1 - waist * np.exp(-((Y + .3) / .35) ** 2) + flare * np.clip(-.4 - Y, 0, 2)
        b = ell(X / k, Y, 0, .1, .68, 1.6, .5) - 9 * np.maximum(hem - Y, 0) - 9 * np.maximum(Y - 1.05, 0)
        b = smax(b, cap(A, Y, .5, .85, ex, ey, .28, .18, .36), k=.04) if sleeve else b - 7 * np.maximum(.25 - np.hypot(A - .8, (Y - .5) * .6), 0)
        if extra: b = b + extra(X, Y)
        return b - 3 * np.maximum(neck - np.hypot(X, (Y - 1.22) * .9), 0)
    return z
def pads(mat, r=.29, x=.68, y=.8, n=1, rim=None, step=.17, sides=(-1, 1)): # shoulder plates, n of them down the arm
    for s in sides:                                                    # each is a dome with its lower edge cut off in a curve, the next one comes out from under it
        for i in range(n)[::-1]:
            k = r * (1.06 - .1 * i); cx, cy = s * (x + .015 * i), y - i * step - .06; low = lambda X, k=k: -.1 + .1 * (X / k) ** 2; f = lambda X, Y, k=k: ell(X, Y, 0, 0, k, k * 1.02, .3)
            relief(lambda X, Y: np.where(Y > low(X), f(X, Y), -9), mat, -.4, .4, -.2, .4, 80, z=.24 - .05 * i, at=(cx, cy), rough=.02)
            if rim: relief(lambda X, Y: np.where((Y > low(X) - .02) & (Y < low(X) + .045), f(X, Y) + .03, -9), rim, -.4, .4, -.2, .4, 80, z=.24 - .05 * i, at=(cx, cy))
def tuft(x, y, z, q, k=1): dx = q.uniform(-.07, .07); rod((x, y, z), (x + dx * k, y - q.uniform(.12, .2) * k, z + .05), .07 * k, 'fur', .006, 7)
def hoodie(mat):                                                          # an empty hood, about 2 tall
    relief(lambda X, Y: np.where(np.hypot(X / .4, (Y + .1) / .52) < 1, -9, smax(ell(X, Y, 0, .05, .7, .92, .7), cap(X, Y, 0, .7, .18, .98, .3, .06, .4), ell(X, Y, 0, -.62, .88, .32, .5), k=.08) + .03 * np.sin(np.hypot(X / .4, (Y + .1) / .52) * 14)), mat, -1, 1, -.9, 1.1, rough=.04); ball(0, -.1, .55, 'black', -.1, (.85, 1.05, .5))
def sash(z, y, h, mat, buckle=None, lift=.05): skin(z, mat, lambda X, Y: np.abs(Y - y) < h, lift); buckle and (box(0, y, .3, h * 2.3, buckle, .08, zat(z, 0, y) + lift, .04), box(0, y, .16, h * 1.1, 'black', .04, zat(z, 0, y) + lift + .04, .01))
def strap(z, x0, y0, x1, y1, w, mat, lift=.04):
    n = np.array([y0 - y1, x1 - x0]) / math.hypot(x1 - x0, y1 - y0); skin(z, mat, lambda X, Y: np.abs((X - x0) * n[0] + (Y - y0) * n[1]) < w, lift)
def scales(z, X, Y, sx=.2, sy=.17, h=.09):                                # rows of rounded scales hanging over each other
    r = np.floor(Y / sy); u = X / sx + .5 * (r % 2); u = u - np.floor(u) - .5; v = Y / sy - r
    return h * (1 - v) * (np.hypot(u * 1.7, np.clip(.45 - v, 0, 1) * 1.6) < .8) - .02
NECK = lambda X, Y: np.hypot(X, (Y - 1.22) * .9) < .47
def hemmed(hem, h=.1): return lambda X, Y: Y < hem + h

@wear('leather', 'jerkin')
def _(): z = torso(); skin(z, 'leather', rough=.05); [(lace(z, [(-.13, y), (.13, y - .13)], .025, 'paper', .03), lace(z, [(.13, y), (-.13, y - .13)], .025, 'paper', .03)) for y in (.62, .38, .14, -.1)]; sash(z, -.38, .08, 'darkleather', 'bronze'); skin(z, 'darkleather', NECK, .03)
@wear('leather', 'studded')
def _():
    z = torso(.7); skin(z, 'darkleather', rough=.04); studs(z, [(x + (.09 if j % 2 else 0), .72 - j * .2) for j in range(10) for x in np.linspace(-.72, .72, 9)], .045, 'steel', .01); sash(z, -.42, .07, 'leather', 'iron')
@wear('leather', 'dragon_scale')
def _():
    b = torso(.9, extra=lambda X, Y: scales(None, X, Y)); skin(b, 'dragon', rough=.02, res=90); z = torso(.9); sash(z, -.42, .08, 'darkleather', 'gold', .1); pads('dragon', .3, .66, .8); both(lambda s: path([(s * .72, .92, .4), (s * .85, 1.1, .4), (s * .82, 1.3, .35)], .08, 'bone', .01))
@wear('leather', 'buckled_straps')
def _():
    z = torso(); skin(z, 'tan', rough=.05); strap(z, -.5, .95, .5, -.5, .08, 'darkleather'); strap(z, .5, .95, -.5, -.5, .08, 'darkleather', .06); sash(z, -.55, .09, 'darkleather', 'iron'); ring(0, .22, .14, .045, 'iron', .56); [box(s * .3, .66, .16, .12, 'bronze', .06, .5, .02, s * 55) for s in (-1, 1)]; skin(z, 'darkleather', hemmed(-1.2), .03)
@wear('leather', 'fur_collar')
def _():
    z = torso(.75); skin(z, 'leather', rough=.05); sash(z, -.4, .08, 'darkleather', 'bronze'); q = random.Random(2)
    for i in range(150): a = math.pi * (1.0 + (i % 50) / 49); k = (.62, .52, .43)[i // 50]; tuft(k * math.cos(a) + q.uniform(-.03, .03), 1.2 + k * math.sin(a), .42 + .06 * (i // 50) - .2 * abs(math.cos(a)), q)
    for i in range(80): x = -.54 + (i % 40) * .0277; tuft(x, -1.04 - .06 * (1 - i // 40), .44 - .6 * x * x + .04 * (i // 40), q)
    both(lambda s: [tuft(s * (.72 + q.uniform(-.17, .17)), .42 - .05 * (i % 2), .3, q) for i in range(26)])
@wear('leather', 'quilted')
def _():
    z = torso(.8, extra=lambda X, Y: .05 * np.abs(np.sin((X + Y) * 9) * np.sin((X - Y) * 9)) ** .5); skin(z, 'tan', rough=.02, res=90); studs(z, [(0, y) for y in (.7, .45, .2, -.05, -.65, -.9)], .05, 'bronze', .03); sash(torso(.8), -.35, .07, 'redleather', 'bronze', .08); skin(z, 'redleather', NECK, .03)
@wear('leather', 'ragged_hide')
def _():
    z = torso(.0, waist=.02, extra=lambda X, Y: -9 * np.maximum(-1.05 + .14 * np.sin(X * 17) + .08 * np.sin(X * 31) - Y, 0)); skin(z, 'hide', rough=.12)
    for x, y, m, a in ((-.28, .35, 'leather', 10), (.3, -.45, 'tan', -14)): skin(z, m, lambda X, Y, x=x, y=y: (np.abs(X - x) < .21) & (np.abs(Y - y) < .23), .03); [lace(z, [(x + sx * .15, y + sy * .22), (x + sx * .27, y + sy * .22)], .02, 'paper', .05) for sx in (-1, 1) for sy in (-.7, 0, .7)]
    lace(z, [(-.5, .9), (-.2, .1), (.1, -.1), (.52, -.12)], .045, 'straw', .04); [rod((x, .02 - abs(x) * .4, .6), (x + .02, -.22 - abs(x) * .4, .6), .045, 'bone', .008) for x in (-.12, .02, .16)]
@wear('leather', 'assassin')
def _():
    z = torso(1.6, waist=.16); skin(z, 'darkleather', rough=.04); skin(z, 'black cloth', lambda X, Y: np.abs(X) < .16, .03); strap(z, -.5, .9, .45, -.3, .06, 'redleather'); sash(z, -.42, .12, 'redcloth'); slab([(-.36, -.42), (-.16, -.42), (-.12, -1.15), (-.3, -1.28), (-.44, -1.1)], 'redcloth', .06, .5, .02)
    [sub(At(-.3 + i * .22, .62 - i * .33, .56) @ Rot(35, 'Z'), lambda: (fang(-.02, .2, taper(.045), None, 'steel'), rod((0, -.12), (0, 0), .03, 'blackiron'))) for i in range(3)]; path([(-.34, .92, .3), (0, .78, .52), (.34, .92, .3)], .1, 'darkleather')
@wear('leather', 'banded')
def _():
    z = torso(); skin(z, 'darkleather'); [skin(z, 'leather' if i % 2 else 'tan', lambda X, Y, i=i: np.abs(Y - (.55 - i * .27)) < .115, .05 + .004 * i) for i in range(7)]; studs(z, [(s * .42, .55 - i * .27) for i in range(7) for s in (-1, 1)], .045, 'bronze', .06); pads('leather', n=3, rim=None)
@wear('leather', 'bone_ribs')
def _():
    z = torso(); skin(z, 'darkleather', rough=.05); [both(lambda s, i=i: path([(s * .05, .5 - i * .22, .57), (s * .3, .56 - i * .22, .52), (s * .5, .42 - i * .22, .36), (s * .56, .28 - i * .22, .24)], .055, 'bone', .03)) for i in range(4)]
    column([(0, .55), (0, 0), (0, -.45)], .2, .2, .5); skull('bone', 0, .72, .4, .5); sash(z, -.62, .08, 'hide', None); [ball(x, -.62, .06, 'bone', .56) for x in (-.4, -.2, 0, .2, .4)]

pec = lambda X, Y: .13 * np.exp(-((np.abs(X) - .27) / .21) ** 4 - ((Y - .42) / .24) ** 4) + .05 * np.exp(-((np.abs(X) - .13) / .1) ** 4) * np.clip(np.sin((Y + .02) * 15), 0, 1) * (Y < .12) * (Y > -.55)
keel = lambda X, Y: .12 * np.exp(-np.abs(X) / .12) * (Y > -.45)
def fauld(z, mat, y=-.42, n=4, step=.2, edge=None):                      # hoops below the waist
    for i in range(n): skin(z, mat, lambda X, Y, i=i: (Y < y - i * step + .04) & (Y > y - (i + 1) * step), .05 + .02 * (i % 2), .02); edge and skin(z, edge, lambda X, Y, i=i: np.abs(Y - y + (i + 1) * step - .02) < .025, .08 + .02 * (i % 2), 0)
@wear('metal', 'breastplate')
def _(): z = torso(0, -.75, .14, extra=keel); skin(torso(0, -1.15), 'leather'); skin(z, 'plate', None, .08, .02); skin(z, 'iron', NECK, .11, 0); sash(torso(0, -.75, .14), -.62, .07, 'darkleather', 'bronze', .08); studs(z, [(s * x, .86) for s in (-1, 1) for x in (.44,)], .06, 'bronze', .02)
@wear('metal', 'full_plate')
def _(): z = torso(1.2, extra=keel); skin(torso(1.5), 'chain'); skin(torso(0, -.5, .14, extra=keel), 'plate', None, .06, .02); fauld(torso(0, -1.2, .08, flare=.12), 'plate', edge='iron'); pads('plate', .31, .67, .8, 3, 'iron'); path([(-.33, .92, .32), (0, .8, .58), (.33, .92, .32)], .07, 'iron')
@wear('metal', 'black_and_gold')
def _():
    z = torso(0, -.5, .14, extra=keel); skin(torso(1.4), 'blackiron'); skin(z, 'dark plate', None, .05, .02); fauld(torso(0, -1.2, .08, flare=.12), 'dark plate', edge='gold plate'); pads('dark plate', .31, .67, .8, 2, 'gold')
    skin(z, 'gold plate', NECK, .09, 0); lace(z, [(-.45, .5), (-.2, .3), (0, .05), (.2, .3), (.45, .5)], .035, 'gold', .07); cutgem('ruby', 0, .42, .17, .66)
@wear('metal', 'chainmail')
def _():
    z = torso(1.6, waist=.05); skin(torso(1.6, waist=.05, extra=lambda X, Y: .035 * np.sin(X * 26 + math.pi * np.floor(Y * 8)) * np.abs(np.sin(Y * 8 * math.pi))), 'chain', res=90); sash(z, -.35, .08, 'leather', 'bronze')
@wear('metal', 'crusader')
def _():
    z = torso(1.6, waist=.05); skin(torso(1.6, waist=.05, extra=lambda X, Y: .035 * np.sin(X * 26 + math.pi * np.floor(Y * 8)) * np.abs(np.sin(Y * 8 * math.pi))), 'chain', res=90); tab = lambda X, Y: np.abs(X) < .43; skin(z, 'white cloth', tab, .05)
    skin(z, 'redcloth', lambda X, Y: ((np.abs(X) < .075) & (np.abs(Y - .3) < .42)) | ((np.abs(X) < .3) & (np.abs(Y - .4) < .075)), .07); sash(z, -.42, .08, 'leather', 'iron', .08)
@wear('metal', 'scale_mail')
def _(): skin(torso(1, extra=lambda X, Y: scales(None, X, Y, .16, .14, .1)), 'plate', rough=.01, res=100); z = torso(1); skin(z, 'leather', NECK, .06); sash(z, -.42, .08, 'leather', 'bronze', .1); skin(z, 'leather', hemmed(-1.2, .08), .09)
@wear('metal', 'splint_mail')
def _():
    z = torso(.8); skin(z, 'redleather', rough=.04); [skin(z, 'iron', lambda X, Y, x=x: (np.abs(X - x) < .075) & (Y < .68) & (Y > -1.1) & (np.abs(Y + .22) > .09), .06, .02) for x in np.linspace(-.5, .5, 6)]; studs(z, [(x, y) for x in np.linspace(-.5, .5, 6) for y in (.58, .0, -.42, -1.0)], .035, 'steel', .08); sash(z, -.22, .07, 'darkleather', 'steel'); pads('iron', n=2)
@wear('metal', 'rusty_plate')
def _():
    dentz = lambda X, Y: keel(X, Y) - .16 * np.exp(-((X - .25) / .16) ** 2 - ((Y - .1) / .16) ** 2) - 9 * np.maximum(.09 - np.hypot(X + .3, (Y + .3) * .7), 0); skin(torso(0, -1.1), 'darkleather'); skin(torso(0, -.8, .1, extra=dentz), 'rust', None, .06, .08); pads('rust', .29, .68, .8, 2); lace(torso(), [(-.1, .7), (.05, .5), (-.02, .35), (.1, .2)], .018, 'black', .09)
@wear('metal', 'skull_plate')
def _():
    skin(torso(1.3), 'black cloth'); skin(torso(0, -.55, .14), 'dark plate', None, .05, .03); fauld(torso(0, -1.2, .08, flare=.12), 'dark plate'); skull('bone', 0, .3, .66, .5); pads('dark plate', .31, .67, .78, 2)
    both(lambda s: [path([(s * x, y, .42), (s * (x + .06), y + .3, .4)], .085, 'iron', .008) for x, y in ((.55, .92), (.78, .86))])
@wear('metal', 'gold_muscle')
def _():
    z = torso(0, -.62, .1, extra=pec); [slab([(x - .075, -.5), (x + .075, -.5), (x + .08, -1.22 + .1 * x * x), (x - .08, -1.22 + .1 * x * x)], 'redleather', .08, .3 - .25 * x * x, .02) for x in np.linspace(-.54, .54, 7)]; studs(torso(), [(x, y) for x in np.linspace(-.54, .54, 7) for y in (-.85, -1.1)], .035, 'gold', .1)
    skin(z, 'gold plate', None, .06, .015); skin(z, 'bronze', NECK, .1, 0); lace(z, [(-.6, -.55), (-.3, -.62), (0, -.6), (.3, -.62), (.6, -.55)], .05, 'bronze', .06)
@wear('metal', 'red_dragon_plate')
def _():
    skin(torso(1.4), 'blackiron'); skin(torso(0, -.5, .14, extra=lambda X, Y: keel(X, Y) + scales(None, X, Y, .24, .2, .07)), 'red plate', None, .05, .01, res=90); fauld(torso(0, -1.2, .08, flare=.12), 'red plate', edge='gold plate'); pads('red plate', .31, .67, .8, 3, 'gold'); both(lambda s: path([(s * .7, .95, .4), (s * .9, 1.12, .4), (s * .86, 1.38, .35)], .09, 'bone', .01)); cutgem('topaz', 0, .55, .17, .62)
@wear('metal', 'brigandine')
def _(): z = torso(.75); skin(z, 'blue cloth', rough=.03); studs(z, [(x + dx, .62 - j * .21) for j in range(9) for x in np.linspace(-.48, .48, 5) for dx in (-.045, .045)], .034, 'gold', .012); skin(z, 'leather', lambda X, Y: np.abs(X) < .045, .04); skin(z, 'leather', NECK, .04); sash(z, -.42, .06, 'leather', 'gold')

# ------------------------------------------------------------------ robes: 2 x 3
# Every robe falls its own way: the item's name decides how many creases it has and where each one starts, ends, leans, how wide and how deep it is.
CLOTHFALL = {}
def clothfall():
    if G.name in CLOTHFALL: return CLOTHFALL[G.name]
    q = random.Random(zlib.crc32(G.name.encode()) + 5); U = q.uniform; c = CLOTHFALL[G.name] = {}
    kind_ = ('heavy', 'fine', 'mixed', 'swept')[zlib.crc32(G.name.encode()) % 4]; lean = U(.25, .5) * q.choice((-1, 1)) if kind_ == 'swept' else 0
    def deep(): return q.choices((U(.26, .36), U(.13, .2), U(.05, .09)), {'heavy': (5, 3, 2), 'fine': (1, 3, 6)}.get(kind_, (3, 3, 4)))[0]
    # (across at the top, across at the bottom, top, bottom, soft side, sharp side, depth, bow)
    at = [-.95]
    while at[-1] < .85: at.append(at[-1] + q.choice({'heavy': (.24, .36, .5), 'fine': (.11, .18, .3)}.get(kind_, (.12, .24, .45))) * U(.8, 1.2))
    c['skirt'] = []
    for u in at[1:]:
        if abs(u) > .92: continue
        full = U(0, 1); top, bot = (U(-.2, -.1), -1.7) if full < .5 else (U(-.75, -.4), -1.7) if full < .8 else (U(-.2, -.1), U(-1.4, -1.0))      # belt to hem, only the lower part, or dying out halfway
        d = deep(); c['skirt'].append((u * U(.5, .95), u + lean + U(-.08, .08), top, bot, q.choice((-1, 1)) * (d * U(.45, .9) + .04), U(.025, .05), d, U(-.1, .1)))
    c['chest'] = []
    for i in range(q.choice((2, 3, 4, 5))):                               # from a shoulder or the chest down to the belt, some across to the other side
        x = U(.08, .5) * q.choice((-1, 1)); c['chest'].append((x, x * U(-.5, .7) + lean * .4, U(.45, .95), U(-.12, .1), q.choice((-1, 1)) * U(.05, .17), U(.02, .045), U(.05, .17), U(-.12, .12)))
    c['arm'] = {s: [(U(-.2, .62), U(-.9, .6), U(.03, .1), U(.05, .15)) for _ in range(q.choice((1, 2, 3, 4)))] for s in (-1, 1)}      # height, slant, width, depth
    c['tuck'] = [(U(-.4, .4), U(.02, .05), U(.02, .07)) for _ in range(q.choice((3, 5, 7)))]
    c['hem'] = [(U(2, 4.5), U(0, 6.3), U(.01, .03)), (U(5, 9), U(0, 6.3), U(.0, .018))]; c['side'] = {s: (U(-.05, .07), U(2, 4), U(0, 6.3)) for s in (-1, 1)}; c['belt'] = U(.09, .16), U(-.09, .09)
    return c
def creased(X, Y, lines):                                                 # how deep the cloth is cut here: each crease is steep on one side and rolls off on the other
    o = np.zeros_like(X)
    for x0, x1, top, bot, soft, hard, d, bow in lines:
        t = np.clip((top - Y) / (top - bot), 0, 1); s = (X - x0 - (x1 - x0) * t - bow * np.sin(math.pi * t)) * np.sign(soft); grow = .55 + .7 * t
        o = np.maximum(o, d * np.exp(-np.abs(s / (np.where(s > 0, abs(soft), hard) * grow)) ** 1.5) * np.clip((top - Y) / .25, 0, 1) * np.clip((Y - bot) / .3, 0, 1))
    return o
def gathers():                                                            # where a tight rope bunches the cloth: across, width, depth, reach up, reach down. Its own dice, so the other folds stay as they were
    q = random.Random(zlib.crc32(G.name.encode()) + 11); U = q.uniform; out = []; x = -.5
    while x < .48: out.append((x, U(.022, .04), U(.12, .26), U(.14, .32), U(.25, .75))); x += U(.09, .18)
    return out
def gown(hem=-1.42, flare=.4, neck=.26, fold=.045, ragged=0, cinch=0):    # cinch: 1 = a rope pulled tight, the cloth is squeezed under it, bags out over it and fans out below
    c = clothfall(); k = fold / .045; pleats = gathers() if cinch else []
    def width(X, Y):
        side = lambda s: c['side'][s][0] * np.clip((-.2 - Y) / 1.1, 0, 1) + .022 * np.sin(Y * c['side'][s][1] * 2 + c['side'][s][2]) * np.clip(-.2 - Y, 0, .5) * 2
        return (.5 + flare * np.clip((.6 - Y) / 2, 0, 1) + np.where(X < 0, side(-1), side(1))) * (1 - .12 * np.exp(-((Y + .16) / .2) ** 2) - .1 * cinch * np.exp(-((Y - girdle_y(X)) / .11) ** 2))
    def skirt(X, Y): return k * creased(X / width(X, Y), Y, c['skirt'])
    def low(X): return hem + .2 * skirt(X, 0 * X + hem + .1) + sum(a * (1 + np.sin(X * f + p)) for f, p, a in c['hem'])
    def body(X, Y):                                                       # drawn in at the belt; every fold only cuts inward, so whatever lies on top still does
        d = (X / width(X, Y)) ** 2; g = Y - girdle_y(X); rag = ragged * (np.abs(np.sin(X * 9 + c['hem'][0][1])) + .5 * np.sin(X * 23 + c['hem'][1][1]))
        b = .46 * np.sqrt(np.maximum(1 - d, 0)) - 1.5 * np.maximum(d - 1, 0) - 9 * np.maximum(low(X) + rag - Y, 0) - 9 * np.maximum(Y - 1.12, 0)
        tuck = sum(e * np.exp(-((X - x) / w) ** 2) for x, w, e in c['tuck']) * np.exp(-((np.abs(g) - .17) / .09) ** 2)
        cut_ = skirt(X, Y) * np.clip((-.08 - g) / .15, 0, 1) + k * creased(X, Y, c['chest']) * np.clip((g - .08) / .15, 0, 1) + k * tuck
        if cinch:
            for x, w, e, up, down in pleats: r = np.where(g > 0, up, down); cut_ = np.maximum(cut_, cinch * e * np.exp(-np.abs((X / (1 + 1.1 * np.abs(g)) - x) / (w * (1 + 2 * np.abs(g)))) ** 1.6 - (g / r) ** 2))
            b = b + cinch * np.where(b > .05, .14 * np.exp(-((g - .17) / .1) ** 2) + .06 * np.exp(-((g + .2) / .11) ** 2) - .11 * np.exp(-(g / .065) ** 2), 0)
        return b - np.minimum(cut_, .82 * np.maximum(b, 0))                # never through to the other side, the outline stays whole
    def z(X, Y): return smax(body(X, Y), sleeves(X, Y), k=.03) - 3 * np.maximum(neck - np.hypot(X, (Y - 1.24) * .8), 0)
    z.body = body; z.low = low
    return z
def sleeves(X, Y):
    A = np.abs(X); o = np.zeros_like(X); c = clothfall()['arm']
    for s in (-1, 1):
        for y, a, w, d in c[s]: v = Y - y - a * (A - .6); o = np.maximum(o, np.where(X * s > 0, d * np.exp(-np.abs(v / np.where(v > 0, w, w * .4)) ** 1.5), 0))
    return cap(A, Y, .42, .9, .72, -.22, .2, .25, .4) - 9 * np.maximum(-.34 - Y, 0) - o * np.clip((.85 - Y) / .3, 0, 1)
def girdle_y(X): sag, tilt = clothfall()['belt']; return -.05 - sag * np.cos(X * 2.6) + tilt * X      # a belt hangs lower in the middle and never quite level
def robebelt(z, mat, buckle=None, h=.075, lift=.07):                         # around the waist only, the sleeves hang over its ends
    on = lambda X, Y: sleeves(X, Y) < z.body(X, Y) + .02
    skin(lambda X, Y: z(X, Y) + .035 * (1 - ((Y - girdle_y(X)) / h) ** 2), mat, lambda X, Y: (np.abs(Y - girdle_y(X)) < h * (1 + .14 * np.sin(X * 8 + 1))) & on(X, Y), lift, .02)
    if buckle:
        x, turn, end, f = next((c for n, c in CLASPS.items() if G.name.endswith(n)), (0, 4, (.2, -.72), lambda m: frame_(.15, .09, m)))
        if end:                                                            # its loose end: where it hangs and how far down
            ex, ey = end; s = 1 if ex > 0 else -1
            skin(z, mat, lambda X, Y: (np.abs(X - ex - s * .05 * np.sin(Y * 5)) < .05) & (Y < girdle_y(X)) & (Y > ey + .5 * np.abs(X - ex - s * .04)), lift - .01, .02)
        y = float(girdle_y(x)); sub(At(x, y, zat(z, x, y) + lift + .03) @ Rot(math.degrees(math.atan(clothfall()['belt'][1])) + turn, 'Z'), lambda: f(buckle))
# ---- buckles for the robes, around 0, 0. No two robes share one: some are plain and only sit crooked, some are ornaments.
def frame_(w, h, mat, out=None, hole_=.56, pin=False):                    # half width and height; or any outline; the pin lies over the hole
    out = out or [(-w, -h), (w, -h), (w, h), (-w, h)]; slab(out, mat, .09, 0, .035); slab([(a * hole_, b * hole_) for a, b in out], 'black', .05, .035, .005)
    if pin: rod((-w * .9, 0, .08), (w * .8, h * .12, .08), .024, mat)
def c_plate(m): slab([(-.27, -.1), (.27, -.1), (.27, .1), (-.27, .1)], m, .09, 0, .04); [cutgem('ruby', a, 0, r, .05) for a, r in ((-.17, .065), (0, .1), (.17, .065))]
def c_star(m): slab(star(8, .22, .11), m, .08, 0, .02); cutgem('amethyst', 0, 0, .11, .05)
def c_sun(m): slab(star(12, .25, .15), m, .07, 0, .015); ball(0, 0, .15, m, .03, (1, 1, .4)); cutgem('topaz', 0, 0, .115, .08)
def c_drop(m): ball(0, 0, .18, m, 0, (1, 1, .4)); ball(0, -.2, .08, m, .02, (1, 1.2, .5)); cutgem('garnet', 0, .01, .12, .07); ball(0, -.22, .045, 'ruby', .07)
def c_snow(m): [rod((-.21 * math.cos(a), -.21 * math.sin(a), .03), (.21 * math.cos(a), .21 * math.sin(a), .03), .034, m) for a in (math.pi / 2, math.pi / 6, -math.pi / 6)]; cutgem('sapphire', 0, 0, .115, .06, ngon(6, .9))
def c_cameo(m): slab(ngon(16, .125, .175), m, .09, 0, .03); cutgem('emerald', 0, 0, .125, .05, ngon(8, .65, .95))
def c_rhomb(m): slab([(-.24, 0), (0, -.16), (.24, 0), (0, .16)], m, .09, 0, .03); cutgem('emerald', 0, 0, .13, .05, [(-1.1, 0), (0, -.72), (1.1, 0), (0, .72)])
CLASPS = {      # where on the belt, how crooked, its loose end (or None), the buckle
    'red_and_gold': (0, 0, None, c_plate), 'starry_night': (0, 8, (-.2, -.6), c_star), 'fire_mage': (0, 0, None, c_sun), 'blood_priest': (0, 0, None, c_drop),
    'ice_queen': (0, 0, None, c_snow), 'raven_witch': (-.06, -16, (.14, -.5), c_cameo), 'white_and_gold': (0, 0, None, c_rhomb),
    'druid': (.05, 0, (.2, -.8), lambda m: (ball(0, 0, .13, 'black', 0, (1, 1, .3)), ring(0, 0, .15, .042, 'gold', .04), rod((-.15, -.05, .09), (.18, .07, .09), .03, 'gold'))),              # a plain ring and its pin
    'inquisitor': (0, -9, None, lambda m: frame_(.2, .16, m, None, .62, True)), 'storm_caller': (0, 3, (.27, -.62), lambda m: (frame_(.12, .11, m), box(-.18, 0, .05, .22, m, .08, .01, .02), box(.18, 0, .05, .22, m, .08, .01, .02))),
    'executioner_apron': (-.08, 17, None, lambda m: frame_(.15, .125, 'steel', None, .45)), 'tattered': (.1, -20, (.24, -.66), lambda m: frame_(.12, .1, m, [(-.15, -.14), (.04, -.14), (.16, -.06), (.16, .06), (.04, .14), (-.15, .14)], .5)),
}
def cuffs(mat, h=.12): relief(lambda X, Y: np.where(Y < -.34 + h, sleeves(X, Y) + .03, -9), mat, -1.05, 1.05, -.6, .2, 75, rough=.02); both(lambda s: ball(s * .72, -.36, .17, 'black', .14, (1.1, .35, 1)))
def opening(z, mat, w=.07, lift=.04): skin(z, mat, lambda X, Y: np.abs(X) < w, lift)
def robe(mat, trim=None, belt=None, buckle=None, **k):
    z = gown(**k); skin(z, mat); cuffs(trim or mat)
    if trim: opening(z, trim); skin(z, trim, lambda X, Y: Y < z.low(X) + .11, .03) if not k.get('ragged') else None; skin(z, trim, lambda X, Y: np.hypot(X, (Y - 1.24) * .8) < .36, .04)
    if belt: robebelt(z, belt, buckle)
    return z
def twine(pts, r=.043, turns=3.6, mats=('straw', 'straw')):                # two strands laid around each other along a line in space
    p = np.array(pts, float); run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; n = max(8, int(run[-1] * 45))
    for k, m in enumerate(mats):
        out = []
        for s in np.linspace(0, run[-1], n):
            q = np.array([np.interp(s, run, p[:, i]) for i in range(3)]); d = np.array([np.interp(min(s + .02, run[-1]), run, p[:, i]) - np.interp(max(s - .02, 0), run, p[:, i]) for i in range(3)]); a = s * turns * 6.283 + k * math.pi
            side = np.array([-d[1], d[0], 0]); side /= np.linalg.norm(side) + 1e-6; out.append(tuple(q + side * r * .75 * math.sin(a) + np.array([0, 0, r * .75 * math.cos(a)])))
        path(out, r, m)
def ropebelt(z, x=.12, long=-.86, short=-.52):                            # for a cinched gown: lies in the groove, runs around the back under the sleeves, tied at x
    f = lambda a, b: float(z.body(np.array([[a]]), np.array([[b]]))[0, 0]); top = lambda a, b: max(f(a + e, b) for e in (-.07, -.035, 0, .035, .07))
    twine([(a, float(girdle_y(a)), max(top(a, float(girdle_y(a))), -.1) + .03) for a in np.linspace(-.52, .52, 27)])
    y = float(girdle_y(x)); h = top(x, y) + .06
    for s, end in ((1, long), (-1, short)):                                # the ends come out of the knot, over the fold below it, then hang
        line = [(x + s * .015, y - .02, h)] + [(x + s * (.03 + .05 * math.sin(t * 2.2)), y - .06 + (end - y + .06) * t, top(x + s * .06, y - .06 + (end - y + .06) * t) + .035) for t in np.linspace(.08, 1, 9)]
        twine(line, .034); a, b, c = line[-1]; ball(a, b - .01, .07, 'straw', c); [rod((a, b - .03, c), (a + e, b - .15, c + .01), .026, 'straw', .01) for e in (-.045, 0, .045)]
    path([(x - .085, y + .04, h), (x, y + .065, h + .05), (x + .085, y - .035, h)], .046, 'straw'); path([(x - .08, y - .05, h), (x, y - .02, h + .07), (x + .08, y + .05, h)], .044, 'straw')
@wear('robe', 'monk')
def _():
    z = robe('brown cloth', cinch=1); ropebelt(z); path([(-.3, 1.0, .3), (-.2, .78, .45), (0, .68, .52), (.2, .78, .45), (.3, 1.0, .3)], .12, 'brown cloth')
@wear('robe', 'red_and_gold')
def _(): robe('redcloth', 'gold cloth', 'gold cloth', 'gold')
@wear('robe', 'starry_night')
def _():
    z = robe('blue cloth', 'purple cloth', 'purple cloth', 'steel'); q = random.Random(8)
    for i in range(24):
        x, y = q.uniform(-.75, .75), q.uniform(-1.25, .85)
        if abs(x) > .14 and zat(z, x, y) > .08: [slab([(x + r * math.cos(a), y + r * math.sin(a)) for a, r in ((k * math.pi / 4 + .39 + math.pi / 8 * 1, (.075, .025)[k % 2]) for k in range(8))], 'staryellow', .02, zat(z, x, y) + .05, 0)]
@wear('robe', 'moon_priest')
def _(): z = robe('purple cloth', 'gray cloth', 'gray cloth'); relief(lambda X, Y: np.where((np.hypot(X, Y) < .24) & (np.hypot(X - .11, Y - .05) > .2), .06, -9), 'pearl', -.3, .3, -.3, .3, 90, z=.54, at=(0, .3))
@wear('robe', 'white_and_gold')
def _(): z = robe('white cloth', None, 'gold cloth', 'gold'); cuffs('gold cloth', .16); [skin(z, 'gold cloth', lambda X, Y, s=s: (np.abs(X - s * .2) < .085) & (Y > -1.2), .05) for s in (-1, 1)]; [(box(s * .2, -.95, .035, .22, 'redcloth', .03, .56, 0), box(s * .2, -.91, .12, .035, 'redcloth', .03, .56, 0)) for s in (-1, 1)]
@wear('robe', 'cultist')
def _():
    robe('black cloth', 'redcloth', 'redcloth'); sub(At(0, .9, .32) @ Matrix.Scale(.56, 4), lambda: hoodie('black cloth')); skull('bone', 0, -.12, .32, .55)
@wear('robe', 'druid')
def _():
    z = robe('green cloth', 'brown cloth', 'leather', 'bronze'); q = random.Random(4)
    for i in range(30): a = math.pi * (1.0 + i / 29); x, y = .5 * math.cos(a), 1.1 + .42 * math.sin(a); o = ball(0, 0, .13, 'herb', 0, (.5, 1.1, .25)); o.matrix_basis = At(x, y, .5) @ Rot(math.degrees(a) + 90 + q.uniform(-40, 40), 'Z')
@wear('robe', 'tattered')
def _(): z = robe('gray cloth', None, 'hide', 'iron', ragged=.2, hem=-1.35); [skin(z, 'black', lambda X, Y, x=x, y=y: ((X - x) / .07) ** 2 + ((Y - y) / .13) ** 2 < 1, .005, 0) for x, y in ((-.35, -.65), (.4, .25), (.22, -.9))]; skin(z, 'brown cloth', lambda X, Y: (np.abs(X + .2) < .14) & (np.abs(Y - .38) < .15), .03)
@wear('robe', 'fire_mage')
def _():
    z = robe('redcloth', 'orange cloth', 'darkleather', 'gold')
    for m, k, l in (('orange cloth', 1, .04), ('flame', .72, .06), ('flame2', .42, .08)): skin(z, m, lambda X, Y, k=k: Y < -1.42 + k * (.3 + .24 * np.abs(np.sin(X * 6.5 + .6)) ** .7 + .1 * np.sin(X * 17)), l, .01)
@wear('robe', 'ice_queen')
def _():
    z = robe('white cloth', 'blue cloth', 'blue cloth', 'steel'); [crystal('aqua', x, y, .07, h, a, .4) for s in (-1, 1) for x, y, h, a in ((s * .4, 1.02, .28, -s * 18), (s * .56, .94, .24, -s * 36), (s * .7, .82, .18, -s * 56))]; cutgem('sapphire', 0, .55, .16, .55)
@wear('robe', 'jester')
def _():
    z = gown(); skin(z, 'redcloth'); skin(z, 'gold cloth', lambda X, Y: ((X > 0) ^ (Y < -.12)), .012); cuffs('green cloth', .14); sash(z, -.12, .06, 'green cloth', None); studs(z, [(0, y) for y in (.65, .4, .15)], .06, 'gold', .05)
    [(slab([(x - .13, .82 - abs(x) * .05), (x + .13, .82 - abs(x) * .05), (x * 1.15, .56 + abs(x) * .1)], 'green cloth', .05, .5 - .3 * abs(x), .01), ball(x * 1.15, .54 + abs(x) * .1, .05, 'gold', .54 - .3 * abs(x))) for x in (-.42, -.21, 0, .21, .42)]

# ------------------------------------------------------------------ helmets: 2 x 2
def brow(mat, y=-.02, h=.13): box(0, y, 1.26, h, mat, .12, .64, .04)
def slit(y, w=.46, h=.1, x=.27): both(lambda s: box(s * x, y, w, h, 'black', .08, .68, .02))
def crest(mat, y0=.55, n=11, h=.34, w=.05):                                # a brush from the brow over the top
    for i in range(n): t = i / (n - 1); x = 0; rod((0, .1 + t * .62, .7 - .4 * t * t), (0, .34 + t * .66, .78 - .5 * t), .11, mat, .05)
@wear('helmet', 'nose_guard')
def _(): helm('plate'); relief(lambda X, Y: np.where((Y < -.1) & (np.abs(X) < .47), .02, -9), 'black', -.7, .7, -.8, .1, 60, z=.76); brow('bronze', -.06); box(0, -.32, .14, .56, 'bronze', .12, .84, .03); box(0, .35, .1, .8, 'bronze', .1, .64, .03); [ball(x, -.06, .04, 'gold', .71) for x in (-.5, -.3, .3, .5)]
@wear('helmet', 'great_helm')
def _():
    lathe([(.6, -.82), (.64, 0), (.6, .62), (.02, .74)], 'plate', 36); slit(.12, .44, .08, .28); box(0, -.12, .13, 1.4, 'iron', .1, .6, .03); box(0, .12, .13, .3, 'iron', .1, .62, .03); [ball(s * (.2 + .13 * i), -.3 - .15 * j, .035, 'black', .58 - .05 * i) for s in (-1, 1) for i in range(3) for j in range(3)]; ring(0, .62, .59, .05, 'iron', tilt=85); ring(0, -.8, .6, .05, 'iron', tilt=85)
@wear('helmet', 'gold_wings')
def _():
    helm('gold plate'); slit(-.22, .34, .2, .28); brow('gold'); box(0, -.3, .13, .6, 'gold', .1, .74, .03); cutgem('ruby', 0, .14, .16, .72)
    for s in (-1, 1): [slab([(s * .58, -.1 + i * .12), (s * (.98 - i * .06), .32 + i * .19), (s * (.88 - i * .07), .36 + i * .19), (s * .56, .06 + i * .12)], 'feather', .06, .32 - i * .05, .015) for i in range(4)]
@wear('helmet', 'spartan')
def _():
    helm('bronze plate'); relief(lambda X, Y: np.where(((np.abs(np.abs(X) - .28) < .19) & (np.abs(Y + .1 - .12 * np.abs(X)) < .1)) | ((np.abs(X) < .07) & (Y < -.3)), .02, -9), 'black', -.7, .7, -.8, .3, 90, z=.7)
    box(0, -.12, .09, .34, 'bronze', .1, .74, .02); [rod((math.sin(a) * .1, .3 + math.cos(a) * .28, .5 - abs(a) * .1), (math.sin(a) * .72, .3 + math.cos(a) * .66, .35), .075, 'redcloth', .1) for a in np.linspace(-1.25, 1.25, 17)]; path([(math.sin(a) * .52, .2 + math.cos(a) * .42, .52) for a in np.linspace(-1.35, 1.35, 13)], .04, 'gold')
@wear('helmet', 'visored_knight')
def _():
    helm('plate'); relief(lambda X, Y: np.where(np.abs(Y + .16) < .36 - .3 * np.abs(X) ** 2, .32 * (1 - np.abs(X) / .66) + .1, -9), 'plate', -.66, .66, -.7, .3, 70, z=.45, rough=.02); both(lambda s: box(s * .24, .0, .36, .085, 'black', .16, .82, .02)); both(lambda s: [box(s * (.12 + .11 * i), -.27, .05, .2, 'black', .14, .82 - .05 * i, 0) for i in range(3)]); both(lambda s: ball(s * .6, -.05, .09, 'gold', .35))
    path([(0, .7, .1), (.12, .92, .05), (.42, .9, 0), (.7, .62, 0), (.8, .3, 0)], .15, 'redcloth', .05)
@wear('helmet', 'horned_skull')
def _(): skull('oldbone', 0, -.12, .84, .1); both(lambda s: (ball(s * .4, .3, .17, 'blackiron', .2), path([(s * .4, .32, .25), (s * .68, .32, .28), (s * .86, .52, .25), (s * .82, .92, .2)], .14, 'darkleather', .015)))
@wear('helmet', 'ram_horns')
def _():
    helm('dark plate'); slit(-.2, .36, .12, .28); brow('blackiron', .02)
    for s in (-1, 1): path([(s * (.55 + .2 * math.sin(t) + .035 * t), .08 + .34 * math.cos(t) - .02 * t, .35 + .05 * t) for t in np.linspace(-.7, 4.6, 17)], .16, 'oldbone', .04)
@wear('helmet', 'leather_cap')
def _():
    relief(lambda X, Y: np.where(Y > -.2, ell(X, Y, 0, -.2, .68, .82, .7), -9), 'leather', rough=.05); [lace(lambda X, Y: ell(X, Y, 0, -.2, .68, .82, .7), [(x * math.cos(t), -.15 + .74 * math.sin(t)) for t in np.linspace(.05, 1.5, 8)], .025, 'paper', .01) for x in (-.36, 0, .36)]
    both(lambda s: slab([(s * .66, -.14), (s * .4, -.14), (s * .42, -.62), (s * .56, -.78), (s * .68, -.5)], 'leather', .12, .3, .04)); box(0, -.2, 1.36, .16, 'fur', .3, .5, .07); ball(0, .62, .07, 'bronze', .2)
@wear('helmet', 'green_hood')
def _(): sub(At(0, -.1, 0), lambda: (hoodie('green cloth'), ball(0, -.68, .1, 'bronze', .55)))
@wear('helmet', 'wizard_hat')
def _():
    ball(0, -.55, .95, 'blue cloth', 0, (1, .26, .6), .05); path([(0, -.5, .1), (0, 0, .12), (.06, .4, .1), (.3, .7, .06), (.62, .62, .04)], .5, 'blue cloth', .03); lathe([(.54, -.5), (.49, -.3)], 'purple cloth', 32, z=.1); box(0, -.38, .26, .24, 'gold', .08, .62, .03)
    for x, y, z in ((-.18, .0, .5), (.2, -.12, .52), (.05, .3, .38)): [spin(ridge([(-.1, .004, .0), (0, .035, .02), (.1, .004, 0)], 'staryellow'), a).location.__setattr__('xyz', (x, y, z)) for a in (0, 90)]
@wear('helmet', 'crown')
def _():
    lathe([(.7, -.5), (.74, -.1)], 'gold', 40, squash=.8); ball(0, .02, .62, 'redcloth', 0, (1, .75, .8), .1); [ring(0, y, .73, .05, 'gold', tilt=84, sy=.8) for y in (-.48, -.12)]
    for x in (-.6, -.32, 0, .32, .6): zz = .58 * math.sqrt(1 - (x / .78) ** 2); slab([(x - .12, -.14), (x + .12, -.14), (x * 1.12 + .02, .38 - abs(x) * .16), (x * 1.12 - .02, .38 - abs(x) * .16)], 'gold', .08, zz, .02); ball(x * 1.12, .42 - abs(x) * .16, .075, 'pearl', zz)
    for x, c in ((-.42, 'emerald'), (0, 'ruby'), (.42, 'sapphire')): cutgem(c, x, -.3, .15, .6 - .25 * abs(x))
@wear('helmet', 'bucket_of_spikes')
def _():
    helm('iron'); relief(lambda X, Y: np.where((np.abs(X) < .5) & (np.abs(Y + .2) < .1), .02, -9), 'black', -.7, .7, -.8, .3, 60, z=.78); brow('blackiron', .02)
    for a, r, k in ((0, .74, .24), (-38, .72, .24), (38, .72, .24), (-74, .68, .24), (74, .68, .24)): t = math.radians(a); rod((math.sin(t) * .5, math.cos(t) * .62, .25), (math.sin(t) * .92, math.cos(t) * .97, .25), .1, 'steel', .008)
    rod((0, .36, .55), (0, .5, 1.0), .1, 'steel', .01); [ball(x, .02, .04, 'steel', .72) for x in (-.45, -.22, 0, .22, .45)]

# ------------------------------------------------------------------ rings: 1 x 1, drawn at twice the size
def band(mat, r=.1, R=.56): ring(0, -.26, R, r, mat)
def setting(mat, y=.42, r=.36): ball(0, y, r, mat, 0, (1, 1, .55)); both(lambda s: ball(s * .3, y - .3, .13, mat, .02))
@wear('ring', 'gold_ruby')
def _(): band('gold'); setting('gold'); cutgem('ruby', 0, .45, .4, .16)
@wear('ring', 'silver_sapphire')
def _(): band('steel'); setting('steel'); cutgem('sapphire', 0, .45, .42, .16, [(-.75, -.6), (.75, -.6), (.75, .6), (.6, .75), (-.6, .75), (-.75, .6)], step=True)
@wear('ring', 'emerald_claw')
def _(): band('blackiron'); cutgem('emerald', 0, .45, .4, .1, ngon(6, .95, off=0)); [path([(.15 * math.cos(a), .4 + .15 * math.sin(a) - .1, .0), (.44 * math.cos(a), .45 + .44 * math.sin(a), .1), (.3 * math.cos(a), .45 + .3 * math.sin(a), .32)], .07, 'blackiron', .02) for a in (.8, 2.34, 3.9, 5.5)]
@wear('ring', 'skull')
def _(): band('steel', .11); both(lambda s: ball(s * .36, .16, .13, 'steel', .05)); skull('steel', 0, .4, .62, .1)
@wear('ring', 'signet')
def _(): band('gold', .13); disc(.42, 'gold', .2, 0, .42, .1); disc(.32, 'gold dirt', .04, 0, .42, .2); slab([(-.2, .28), (.2, .28), (.24, .56), (.1, .43), (0, .62), (-.1, .43), (-.24, .56)], 'gold', .06, .24, .01)
@wear('ring', 'snake')
def _():
    path([(.56 * math.cos(a), -.2 + .56 * math.sin(a), .12 * math.sin(a * .5)) for a in np.linspace(1.9, 7.6, 26)], .12, 'snake', .05); ball(-.1, .44, .2, 'snake', .12, (1.35, .85, .8)); both(lambda s: ball(-.14 + s * .1, .52, .045, 'gold', .26)); path([(-.34, .4, .14), (-.52, .4, .14), (-.62, .48, .14)], .025, 'red')
@wear('ring', 'bone')
def _(): band('oldbone', .12); [rod((x, .22, .05), (x * 1.7, .66 - abs(x) * .4, .05), .1, 'bone', .015) for x in (-.24, 0, .24)]
@wear('ring', 'twisted')
def _(): [path([((.56 + .09 * math.cos(6 * a + p)) * math.cos(a), -.08 + (.56 + .09 * math.cos(6 * a + p)) * math.sin(a), .1 * math.sin(6 * a + p)) for a in np.linspace(0, 6.29, 50)], .08, m) for m, p in (('gold', 0), ('steel', math.pi))]
@wear('ring', 'black_rune')
def _(): ring(0, -.08, .6, .17, 'blackiron'); [box(.6 * math.cos(a), -.08 + .6 * math.sin(a), .05, .17, 'rune', .04, .17, 0, math.degrees(a) - 90 + (25 if i % 2 else -25)) for i, a in enumerate(np.linspace(0, 6.283, 11)[:-1])]
@wear('ring', 'three_stones')
def _(): band('gold'); ball(0, .36, .3, 'gold', 0, (1.7, .8, .5)); [cutgem(c, x, y, s, .16) for c, x, y, s in (('topaz', -.38, .3, .24), ('amethyst', .38, .3, .24), ('diamond', 0, .45, .32))]
@wear('ring', 'pearl')
def _(): band('steel', .08); [ball(.24 * math.cos(a), .4 + .24 * math.sin(a), .1, 'steel', .02) for a in np.linspace(0, 6.28, 9)[:-1]]; ball(0, .42, .28, 'pearl', .16); shine(-.09, .54, .4, .7)
@wear('ring', 'thorns')
def _(): ring(0, -.08, .58, .08, 'darkwood'); ring(0, -.08, .58, .06, 'herb', .06, 8); [rod((.58 * math.cos(a), -.08 + .58 * math.sin(a), .04), (.86 * math.cos(a + .2), -.08 + .86 * math.sin(a + .2), .06), .06, 'darkwood', .006) for a in np.linspace(0, 6.283, 10)[:-1]]; ball(.05, .52, .16, 'flesh', .14); ball(.05, .52, .08, 'red', .25)

# ------------------------------------------------------------------ amulets: 1 x 1, drawn at twice the size
def chainlet(mat, y=.12, beads=False): both(lambda s: [ball(s * .74 * t ** .72, y + (.82 - y) * t, .07 if beads else .05, mat, -.05) for t in np.linspace(0, 1, 9 if beads else 14)]); ring(0, y, .1, .035, mat)
@wear('amulet', 'ruby_drop')
def _(): chainlet('gold'); ball(0, -.38, .5, 'gold', -.05, (.88, 1.05, .3)); cutgem('ruby', 0, -.4, .46, .08, [(0, .95), (.45, .3), (.68, -.25), (.45, -.75), (0, -.92), (-.45, -.75), (-.68, -.25), (-.45, .3)])
@wear('amulet', 'skull')
def _(): chainlet('steel'); skull('bone', 0, -.36, .74)
@wear('amulet', 'iron_cross')
def _(): chainlet('blackiron', .2); box(0, -.38, .2, 1.05, 'iron', .16, 0, .04); box(0, -.22, .72, .2, 'iron', .16, 0, .04); cutgem('ruby', 0, -.22, .16, .1)
@wear('amulet', 'moon')
def _(): chainlet('steel', .2); relief(lambda X, Y: np.where((np.hypot(X, Y) < .56) & (np.hypot(X - .24, Y - .12) > .43), .2 * np.sqrt(np.clip(1 - (np.hypot(X, Y) / .6) ** 2, 0, 1)) + .08, -9), 'pearl', -.6, .6, -.6, .6, 80, at=(0, -.36)); ball(.18, -.28, .12, 'sapphire#2', .08)
@wear('amulet', 'sun')
def _(): chainlet('gold', .24); [sub(At(0, -.34, 0) @ Rot(a, 'Z'), lambda a=a: ridge([(.26, .1, .05), (.6 if a % 60 else .5, .005, .01)], 'gold')) for a in range(0, 360, 30)]; ball(0, -.34, .32, 'gold', .02, (1, 1, .5)); cutgem('topaz', 0, -.34, .24, .17)
@wear('amulet', 'claw')
def _(): chainlet('leather', .16, True); path([(.02, .0, .05), (.12, -.3, .1), (.04, -.62, .1), (-.2, -.88, .08)], .19, 'bone', .015); lathe([(.23, -.12), (.21, .1)], 'bronze', 20); both(lambda s: ball(s * .3, .28, .1, 'bone', 0))
@wear('amulet', 'blood_vial')
def _(): chainlet('steel', .3); sub(At(0, -.34, 0) @ Matrix.Scale(.66, 4), lambda: flask(TALL, 'red', .1, top='steel')); [ring(0, y, .24, .035, 'steel', tilt=80) for y in (-.12, -.78)]
@wear('amulet', 'spider')
def _():
    chainlet('blackiron', .24); ball(0, -.48, .3, 'obsidian', .05, (.9, 1.1, .8)); ball(0, -.1, .18, 'obsidian', .05); cutgem('ruby', 0, -.5, .16, .27)
    both(lambda s: [path([(s * .1, -.12 - i * .06, .05), (s * (.42 + .06 * (i in (1, 2))), .12 - i * .2, .1), (s * (.62 + .06 * (i in (1, 2))), -.12 - i * .24, .02)], .045, 'blackiron', .015) for i in range(4)])
@wear('amulet', 'heart_locket')
def _(): chainlet('gold', .2); sub(At(0, -.36, 0) @ Matrix.Scale(.62, 4), lambda: relief(heartz, 'gold', rough=.02)); ball(.0, -.34, .09, 'ruby', .33); both(lambda s: path([(s * .1, -.3, .32), (s * .24, -.2, .28), (s * .3, -.32, .22)], .025, 'bronze'))
@wear('amulet', 'jade_eye_stone')
def _(): chainlet('bronze', .2, True); ring(0, -.36, .38, .14, 'jade'); ball(0, -.36, .24, 'amber', .02, (1, 1, .6)); shine(-.08, -.28, .16, .7); [ball(.38 * math.cos(a), -.36 + .38 * math.sin(a), .05, 'gold', .13) for a in np.linspace(0, 6.283, 5)[:-1]]
@wear('amulet', 'old_key')
def _(): chainlet('straw', .3); ring(0, .02, .2, .075, 'bronze'); rod((0, -.16), (0, -.9), .075, 'bronze'); box(.17, -.82, .26, .11, 'bronze', .12, 0, .02); box(.14, -.62, .2, .1, 'bronze', .12, 0, .02); ring(0, -.24, .09, .04, 'bronze', tilt=80)
@wear('amulet', 'teeth')
def _():
    both(lambda s: [rod((s * x, y, .02), (s * x * .96, y - h, .1), .1, 'bone', .012) for x, y, h in ((.17, -.27, .56), (.42, -.08, .46), (.6, .2, .38))]); path([(-.74, .85, 0), (-.62, .25, .02), (-.4, -.08, .04), (0, -.26, .06), (.4, -.08, .04), (.62, .25, .02), (.74, .85, 0)], .055, 'leather'); rod((0, -.26, .1), (0, -.9, .16), .12, 'bone', .012); [ball(s * x, y, .08, 'red', .08) for s in (-1, 1) for x, y in ((.3, -.17), (.52, .05))]

# ------------------------------------------------------------------ belts: 2 x 1, x to 1, y to .5
BELT = (-1, 1, -.5, .5)
def girdle(h=.17, wave=0): return lambda X, Y: .3 * np.sqrt(np.clip(1 - (X / 1.0) ** 2, 0, 1)) + .08 - 9 * np.maximum(np.abs(Y - .12 * X ** 2 + .05 + wave * np.sin(X * 9)) - h, 0) - 9 * np.maximum(np.abs(X) - .97, 0)
lie = lambda x: .12 * x * x - .05
def buckle(mat, w=.34, h=.5, r=.045): z = .43; path([(-w / 2, -h / 2 - .05, z), (w / 2, -h / 2 - .05, z), (w / 2, h / 2 - .05, z), (-w / 2, h / 2 - .05, z), (-w / 2, -h / 2 - .05, z)], r, mat); rod((-w / 2, -.05, z + .04), (w / 2 + .03, -.05, z + .04), r * .8, mat)
@wear('belt', 'leather')
def _(): z = girdle(); skin(z, 'leather', b=BELT); [lace(z, [(x, lie(x) + s * .13) for x in np.linspace(-.92, .92, 12)], .013, 'paper', .01) for s in (-1, 1)]; [ball(x, lie(x), .035, 'black', zat(z, x, lie(x)), (1, 1, .4)) for x in (.34, .48, .62)]; buckle('bronze')
@wear('belt', 'studded')
def _(): z = girdle(.2); skin(z, 'darkleather', b=BELT); studs(z, [(x, lie(x) + s * .095) for x in np.linspace(-.88, .88, 13) for s in (-1, 1) if abs(x) > .2], .05, 'steel', .02); buckle('steel', .36, .56, .055)
@wear('belt', 'skull')
def _(): z = girdle(.19); skin(z, 'darkleather', b=BELT); [box(x, lie(x), .12, .42, 'blackiron', .08, zat(z, x, lie(x)) + .02, .02, 12 * x) for x in (-.82, -.56, .56, .82)]; disc(.36, 'blackiron', .1, 0, -.04, .38); skull('bone', 0, -.02, .42, .42)
@wear('belt', 'champion')
def _():
    z = girdle(.24); skin(z, 'redleather', b=BELT); ball(0, -.04, .42, 'gold', .34, (1.1, .98, .3)); cutgem('ruby', 0, -.04, .25, .46); [(ball(x, lie(x), .17, 'gold', zat(z, x, lie(x)), (1, 1.1, .4)), cutgem('sapphire', x, lie(x), .1, zat(z, x, lie(x)) + .07)) for x in (-.68, .68)]; [ball(.37 * math.cos(a), -.04 + .34 * math.sin(a), .035, 'gold', .43) for a in np.linspace(0, 6.283, 13)[:-1]]
@wear('belt', 'rope')
def _():
    for s in (0, 1): path([(x, lie(x) + .07 * math.sin(x * 16 + s * math.pi), .1 + .3 * math.sqrt(max(0, 1 - x * x)) + .06 * math.cos(x * 16 + s * math.pi)) for x in np.linspace(-.93, .93, 50)], .085, 'straw')
    ball(.05, -.06, .17, 'straw', .46); [path([(.05, -.1, .5), (.05 + dx, -.28, .52), (.05 + dx * 1.7, -.44, .5)], .06, 'straw', .075) for dx in (-.12, .1)]
@wear('belt', 'chain')
def _():
    for i, x in enumerate(np.linspace(-.86, .86, 11)): o = ring(0, 0, .12, .042, 'chain'); o.matrix_basis = At(x, lie(x), .1 + .3 * math.sqrt(1 - x * x)) @ Rot(20 * x, 'Z') @ Rot(62 if i % 2 else 0, 'X') @ Matrix.Diagonal((1.25, 1, 1, 1))
    path([(.18, -.1, .45), (.24, -.3, .46), (.2, -.42, .46)], .04, 'chain'); ball(0, -.05, .15, 'iron', .42)
@wear('belt', 'red_sash')
def _(): z0 = girdle(.24); z = lambda X, Y: z0(X, Y) + .035 * np.sin((Y - .12 * X ** 2) * 38 + X * 3); skin(z, 'redcloth', b=BELT); skin(z, 'gold cloth', lambda X, Y: np.abs(np.abs(Y - .12 * X ** 2 + .05) - .2) < .03, .02, b=BELT); ball(-.25, -.04, .2, 'redcloth', .4, (.8, 1.1, .7), .1); [slab([(-.3, -.1), (-.14, -.1), (-.1 + d, -.42), (-.32 + d, -.46)], 'redcloth', .06, .46 + d * .1, .02) for d in (0, -.16)]
@wear('belt', 'potions')
def _():
    z = girdle(.14); skin(z, 'leather', b=BELT)
    for x, m in ((-.74, 'green'), (-.42, 'red'), (.42, 'blue'), (.74, 'yellow')): zz = zat(z, x, lie(x)); lathe([(.05, -.3), (.12, -.24), (.12, .06), (.055, .14), (.055, .22)], m, 16, x, lie(x), zz + .08); ball(x, lie(x) + .27, .06, 'wood', zz + .08); box(x, lie(x) - .02, .29, .08, 'darkleather', .1, zz + .2, .02)
    buckle('bronze', .28, .42)
@wear('belt', 'pouches')
def _():
    z = girdle(.13); skin(z, 'darkleather', b=BELT); buckle('iron', .28, .4)
    for x, w in ((-.62, .44), (.42, .26), (.74, .28)): zz = zat(z, x, lie(x)); box(x, lie(x) - .1, w, .4, 'tan', .24, zz + .06, .06); box(x, lie(x) + .02, w + .02, .19, 'leather', .28, zz + .06, .05); ball(x, lie(x) - .05, .04, 'bronze', zz + .21)
@wear('belt', 'plated')
def _(): z = girdle(.16); skin(z, 'leather', b=BELT); [slab([(x - .13, lie(x) + .2), (x + .13, lie(x) + .2), (x + .13, lie(x) - .16), (x, lie(x) - .32), (x - .13, lie(x) - .16)], 'plate', .07, zat(z, x, lie(x)) + .04, .03) for x in np.linspace(-.8, .8, 6)]; studs(z, [(x, lie(x) + .07) for x in np.linspace(-.8, .8, 6)], .045, 'gold', .09)
@wear('belt', 'snakeskin')
def _():
    z0 = girdle(.17); skin(lambda X, Y: z0(X, Y) + .03 * np.abs(np.sin((X + Y) * 22) * np.sin((X - Y) * 22)), 'snake', b=BELT, res=90); ball(-.14, -.05, .19, 'snake', .42, (1.3, .9, .7)); both(lambda s: ball(-.2, -.05 + s * .1, .04, 'gold', .55)); path([(.1, -.05, .5), (.26, -.1, .47), (.42, -.24, .42), (.6, -.2, .4)], .07, 'snake', .02)

# ------------------------------------------------------------------ shoes: 2 x 2, a pair seen from the side
def bootz(tall, toe=.17, up=0): return lambda X, Y: smax(cap(X, Y, -.22, tall, -.2, -.4, .27, .22, .34), cap(X, Y, -.16, -.5, .42, -.6 + up, .24, toe, .36), k=.06) - 9 * np.maximum(-.76 - Y, 0) - 9 * np.maximum(Y - tall - .04, 0)
def boot(mat, tall=.6, sole='darkwood', toe=.17, up=0, heel=True):
    z = bootz(tall, toe, up); relief(z, mat, -.7, .8, -.9, 1.1, 75, rough=.04); ball(-.22, tall + .04, .25, 'black', -.02, (1, .24, 1))
    if sole: box(.12, -.72, .92, .1, sole, .5, .08, .03); heel and box(-.2, -.8, .28, .14, sole, .5, .08, .02)
    return z
def pair(f): sub(At(-.2, .16, -.6), f); sub(At(.22, -.02, .3), f)
def shaft(z, y0, y1, mat, lift=.03): relief(lambda X, Y: np.where((Y > y0) & (Y < y1) & (X < .1), z(X, Y) + lift, -9), mat, -.7, .3, -.9, 1.1, 75, rough=.02)
@wear('shoes', 'leather_boots')
def _(): pair(lambda: (lambda z: (shaft(z, .3, .55, 'tan'), [lace(z, [(-.02, y), (-.12, y - .08)], .022, 'paper', .03) for y in (.18, .02, -.14, -.3)]))(boot('leather', .5)))
@wear('shoes', 'black_riding_boots')
def _(): pair(lambda: (lambda z: (shaft(z, .5, .66, 'darkleather', .05), shaft(z, -.34, -.24, 'leather'), ball(-.02, -.29, .06, 'steel', .3), ring(-.46, -.48, .1, .03, 'gold', .1)))(boot('black cloth', .72, 'blackiron')))
@wear('shoes', 'sandals')
def _():
    def f(s):                                                             # seen from above, so the straps show
        slab([(s * (.3 * math.cos(a) * (1 + .14 * math.sin(a)) + .05 * math.sin(a)), .86 * math.sin(a)) for a in np.linspace(0, 6.283, 29)[:-1]], 'darkwood', .14, -.05, .04); slab([(s * (.25 * math.cos(a) * (1 + .14 * math.sin(a)) + .05 * math.sin(a)), .8 * math.sin(a)) for a in np.linspace(0, 6.283, 29)[:-1]], 'tan', .08, .03, .02)
        for p, q in (((-.31, .1), (.3, .42)), ((.31, .1), (-.26, .42)), ((-.27, -.3), (.27, -.3)), ((-.26, -.52), (.26, -.52))): path([(*p, .02), ((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, .26), (*q, .02)], .055, 'leather')
        path([(s * .04, .3, .24), (s * -.04, .56, .1)], .045, 'leather'); ball(0, .26, .08, 'bronze', .28); ball(s * .2, -.3, .06, 'bronze', .16)
    sub(At(-.42, .04, 0) @ Rot(5, 'Z'), lambda: f(1)); sub(At(.42, -.04, 0) @ Rot(-5, 'Z'), lambda: f(-1))
@wear('shoes', 'steel_sabatons')
def _():
    def f(): z = boot('iron', .55, 'blackiron'); [shaft(z, .5 - i * .28, .72 - i * .28, 'plate', .06 - .01 * i) for i in range(3)]; [relief(lambda X, Y, i=i: np.where(np.abs(X - .02 - i * .19) < .085, z(X, Y) + .06 - .012 * i, -9), 'plate', -.2, .8, -.8, -.2, 80) for i in range(4)]; ball(-.2, -.06, .12, 'steel', .32)
    pair(f)
@wear('shoes', 'fur_boots')
def _():
    def f():
        boot('hide', .4); q = random.Random(3); [tuft(-.22 + (x := q.uniform(-.27, .27)), .56 - .1 * (i // 22), .1 + .3 * math.sqrt(1 - (x / .3) ** 2) + .03 * (2 - i // 22), q, 1.1) for i in range(66)]; [lace(bootz(.4), [(-.44, y), (-.2, y - .07), (.02, y)], .03, 'straw', .02) for y in (.12, -.08, -.28)]
    pair(f)
@wear('shoes', 'jester')
def _():
    def f(m, c): boot(m, .12, None, .14, .02); path([(.42, -.6, .1), (.66, -.52, .1), (.72, -.32, .1), (.58, -.2, .1)], .13, m, .04); ball(.55, -.18, .09, 'gold', .12); [slab([(x - .09, .16), (x + .09, .16), (x, -.1)], c, .04, .34 - 3 * (x + .22) ** 2, .01) for x in (-.4, -.22, -.04)]
    sub(At(-.2, .3, -.6), lambda: f('green cloth', 'redcloth')); sub(At(.1, -.12, .3), lambda: f('redcloth', 'gold cloth'))
@wear('shoes', 'wizard_slippers')
def _(): sub(At(0, .1, 0), lambda: pair(lambda: (boot('purple cloth', -.12, 'leather', .15, .02, False), path([(.42, -.6, .1), (.62, -.55, .1), (.66, -.4, .1)], .12, 'purple cloth', .04), shaft(bootz(-.12), -.2, .0, 'gold cloth'), [spin(ridge([(-.09, .004, 0), (0, .035, .02), (.09, .004, 0)], 'staryellow'), a).location.__setattr__('xyz', (.2, -.52, .4)) for a in (0, 90)])))
@wear('shoes', 'wooden_clogs')
def _(): sub(At(0, .16, 0), lambda: pair(lambda: (relief(lambda X, Y: smax(ell(X, Y, -.25, -.52, .3, .3, .36), cap(X, Y, -.1, -.6, .38, -.56, .22, .2, .38), cap(X, Y, .4, -.54, .6, -.36, .16, .06, .3), k=.05) - 9 * np.maximum(-.82 - Y, 0), 'wood', -.7, .8, -.9, 0, 75, rough=.04), ball(-.24, -.3, .22, 'black', .1, (1.1, .4, 1)), [lace(lambda X, Y: 0 * X + .4, [(.1, -.55), (.24, -.45), (.38, -.55), (.24, -.65), (.1, -.55)], .025, 'redcloth')])))
@wear('shoes', 'winged')
def _():
    def f(): z = boot('gold cloth', .3, 'gold'); shaft(z, .12, .32, 'white cloth'); [slab([(-.36, -.2 + i * .1), (-.66 + i * .02, .22 + i * .2), (-.52 + i * .05, .26 + i * .2), (-.2, -.08 + i * .1)], 'feather', .05, .34 + .02 * i, .01) for i in range(3)]; ball(-.28, -.12, .08, 'ruby', .4)
    pair(f)
@wear('shoes', 'bone_boots')
def _():
    def f(): z = boot('darkleather', .55, 'oldbone'); rod((-.12, .5, .34), (-.1, -.35, .3), .065, 'bone'); [ball(-.12, y, .1, 'bone', .33) for y in (.5, -.36)]; [rod((.44, -.62 + i * .06, .3 - i * .14), (.78, -.72 + i * .05, .3 - i * .16), .065, 'bone', .008) for i in range(3)]; skull('bone', -.2, .12, .34, .34)
    pair(f)
@wear('shoes', 'red_plate')
def _():
    def f(): z = boot('blackiron', .6, 'blackiron'); shaft(z, -.1, .66, 'red plate', .06); shaft(z, .56, .68, 'gold plate', .09); relief(lambda X, Y: np.where(X > .08, z(X, Y) + .05, -9), 'red plate', -.2, .8, -.8, -.2, 80); path([(-.2, .05, .4), (-.12, .2, .5)], .12, 'gold', .01); shaft(z, -.16, -.08, 'gold plate', .08)
    pair(f)

# ------------------------------------------------------------------ small shields: 2 x 2
dome = lambda X, Y: ell(X, Y, 0, 0, .88, .88, .34)
def rivets(n, R, r, mat, z=.14, a0=0): [ball(R * math.cos(a), R * math.sin(a), r, mat, z) for a in a0 + np.linspace(0, 6.283, n + 1)[:-1]]
def boss(mat, r=.26): ring(0, 0, r, .045, mat, .32); ball(0, 0, r, mat, .3, (1, 1, .8))
@wear('smallshield', 'iron_buckler')
def _(): skin(dome, 'plate', b=SQ); ring(0, 0, .86, .07, 'iron', .06); ring(0, 0, .55, .03, 'iron', .27); boss('iron'); rivets(10, .7, .045, 'steel', .22)
@wear('smallshield', 'painted_wood')
def _():
    skin(dome, 'wood', b=SQ); skin(dome, 'redcloth', lambda X, Y: X * Y > 0, .02, b=SQ); skin(dome, 'white cloth', lambda X, Y: X * Y <= 0, .02, b=SQ); [skin(dome, 'black', lambda X, Y, x=x: np.abs(X - x) < .016, .055, 0, b=SQ) for x in (-.58, -.29, 0, .29, .58)]; ring(0, 0, .86, .08, 'iron', .06); boss('iron', .24); rivets(8, .86, .05, 'steel', .13)
@wear('smallshield', 'spiked')
def _(): skin(dome, 'dark plate', b=SQ); ring(0, 0, .8, .08, 'blackiron', .08); [rod((.74 * math.cos(a), .74 * math.sin(a), .12), (.98 * math.cos(a), .98 * math.sin(a), .12), .09, 'steel', .006) for a in np.linspace(0, 6.283, 13)[:-1]]; rivets(6, .5, .1, 'steel', .28, .5); [rod((.5 * math.cos(a), .5 * math.sin(a), .28), (.56 * math.cos(a), .56 * math.sin(a) + .06, .6), .08, 'steel', .006) for a in .5 + np.linspace(0, 6.283, 7)[:-1]]; ball(0, 0, .22, 'blackiron', .3); rod((0, 0, .4), (.04, .12, 1.0), .14, 'steel', .008)
@wear('smallshield', 'skull')
def _(): skin(dome, 'redleather', b=SQ); ring(0, 0, .85, .08, 'blackiron', .06); rivets(14, .85, .045, 'steel', .14); skull('bone', 0, .04, .72, .3)
@wear('smallshield', 'bronze_sun')
def _(): skin(dome, 'bronze plate', b=SQ); ring(0, 0, .86, .06, 'gold', .06); [sub(Rot(a, 'Z'), lambda a=a: ridge([(.26, .12, .03), (.74 if a % 45 else .6, .006, .0)], 'gold', .4)) for a in np.arange(0, 360, 22.5)]; ball(0, 0, .3, 'gold', .28, (1, 1, .6))
@wear('smallshield', 'turtle_shell')
def _():
    shell = lambda X, Y: ell(X, Y, 0, 0, .8, .88, .5); skin(shell, 'greenleather', b=SQ); cells = [(0, 0)] + [(.52 * math.sin(a), .56 * math.cos(a)) for a in np.linspace(0, 6.283, 7)[:-1]]
    for i, (x, y) in enumerate(cells): zz = zat(shell, x, y); o = slab([(.25 * math.sin(a), .27 * math.cos(a)) for a in np.linspace(0, 6.283, 7)[:-1] + .52], 'snake' if i % 2 else 'moss shell', .14, 0, .06); o.matrix_basis = At(x, y, zz) @ Rot(-x * 70, 'Y').inverted() @ Rot(-y * 60, 'X')
    ring(0, 0, .8, .07, 'tan', .06, sy=1.08)
SPEC['moss shell'] = ('#a09a58', '#4a4624', 0, .5, 5, .4, 0)
@wear('smallshield', 'scottish_targe')
def _(): skin(dome, 'leather', b=SQ); ring(0, 0, .86, .05, 'bronze', .06); [ring(0, 0, r, .025, 'bronze', .3 - .16 * r * r) for r in (.34, .62)]; rivets(16, .74, .04, 'gold', .2); rivets(8, .48, .055, 'gold', .3); boss('bronze', .2); rod((0, 0, .4), (.02, .06, .8), .08, 'gold', .01)
@wear('smallshield', 'bone')
def _():
    skin(dome, 'hide', b=SQ, rough=.08); [sub(Rot(a, 'Z'), lambda: (rod((0, .2, .33), (0, .82, .16), .07, 'bone'), both(lambda s: ball(s * .07, .85, .09, 'bone', .15)))) for a in range(0, 360, 45)]; ring(0, 0, .6, .045, 'straw', .3); skull('oldbone', 0, 0, .52, .34)
@wear('smallshield', 'gold_and_sapphire')
def _(): skin(dome, 'blue plate', b=SQ); ring(0, 0, .85, .08, 'gold', .06); [sub(Rot(a, 'Z'), lambda: (rod((0, .2, .34), (0, .82, .16), .05, 'gold'), cutgem('diamond', 0, .55, .1, .34))) for a in range(0, 360, 60)]; ring(0, 0, .28, .06, 'gold', .32); cutgem('sapphire', 0, 0, .3, .34)
@wear('smallshield', 'pot_lid')
def _(): skin(dome, 'bronze', b=SQ, rough=.05); [ring(0, 0, r, .018, 'bronze plate', .33 - .2 * r * r) for r in (.35, .55, .72)]; ring(0, 0, .87, .05, 'bronze', .03); path([(-.24, 0, .34), (-.2, .05, .6), (.2, .05, .6), (.24, 0, .34)], .075, 'darkwood'); ball(.35, -.4, .1, 'rust', .24, (1.3, .8, .2))
@wear('smallshield', 'dragon_eye_boss')
def _():
    skin(lambda X, Y: dome(X, Y) + scales(None, X, Y, .2, .17, .08) * (np.hypot(X, Y) < .8), 'dragon', b=SQ, rough=.01, res=95); ring(0, 0, .86, .07, 'gold', .06); ring(0, 0, .26, .07, 'gold', .32); cutgem('topaz', 0, 0, .28, .34); [path([(.84 * math.cos(a), .84 * math.sin(a), .12), (.7 * math.cos(a), .7 * math.sin(a), .34), (.5 * math.cos(a), .5 * math.sin(a), .38)], .08, 'bone', .01) for a in (.785, 2.356, 3.927, 5.498)]

# ------------------------------------------------------------------ large shields: 2 x 3
def form(w, top, bot, curve=.16, h=.34):                                   # w(Y) = half the width; k = how far in from the edge
    return lambda X, Y, k=0: h - curve * X ** 2 - 12 * np.maximum(np.abs(X) - w(Y) + k + .02, 0) - 12 * np.maximum(Y - top + k, 0) - 12 * np.maximum(bot + k - Y, 0)
HEATER = form(lambda Y: .88 * np.where(Y > .3, 1, np.sqrt(np.clip(1 - ((.3 - Y) / 1.72) ** 2, 0, 1))), 1.32, -1.42)
KITE = form(lambda Y: np.where(Y > .55, .82 * np.sqrt(np.clip(1 - ((Y - .55) / .85) ** 2, 0, 1)), .82 * np.clip((Y + 1.44) / 1.99, 0, 1) ** .72), 1.42, -1.44, .22)
TOWER = form(lambda Y: 0 * Y + .82, 1.38, -1.38, .3, .42)
OVAL = form(lambda Y: .84 * np.sqrt(np.clip(1 - (Y / 1.42) ** 2, 0, 1)), 1.42, -1.42, .2)
COFFIN = form(lambda Y: np.interp(Y, [-1.42, .6, 1.42], [.48, .86, .46]), 1.42, -1.42, .1)
SPIKY = form(lambda Y: np.interp(Y, [-1.45, -.7, -.55, .15, .3, 1.0, 1.42], [.0, .5, .72, .6, .92, .7, .98]), 1.42 , -1.45, .15)
def shield(z, rim, face, k=.1, lift=.02): skin(z, rim, None, .03, .02); skin(lambda X, Y: z(X, Y, k), face, None, lift + .03)
def field(z, mat, mask, k=.1, lift=.065): skin(lambda X, Y: z(X, Y, k), mat, mask, lift, .02)
@wear('largeshield', 'red_heater')
def _(): shield(HEATER, 'iron', 'redcloth'); field(HEATER, 'gold cloth', lambda X, Y: np.abs(Y - .35 + 1.0 * np.abs(X)) < .14); field(HEATER, 'gold cloth', lambda X, Y: np.abs(Y + .25 + 1.0 * np.abs(X)) < .14); studs(HEATER, [(x, 1.26) for x in (-.7, -.35, 0, .35, .7)] + [(s * .83, y) for s in (-1, 1) for y in (.8, .3)], .045, 'steel', .04)
@wear('largeshield', 'crusader_kite')
def _(): shield(KITE, 'iron', 'white cloth'); field(KITE, 'redcloth', lambda X, Y: (np.abs(X) < .11) | (np.abs(Y - .5) < .11)); ball(0, .5, .15, 'iron', .4, (1, 1, .7))
@wear('largeshield', 'wooden_tower')
def _():
    shield(TOWER, 'iron', 'wood'); [field(TOWER, 'black', lambda X, Y, x=x: np.abs(X - x) < .014, lift=.056) for x in (-.42, -.14, .14, .42)]; [field(TOWER, 'iron', lambda X, Y, y=y: np.abs(Y - y) < .1, .02, .09) for y in (-.8, .8)]; studs(TOWER, [(x, y) for x in (-.66, -.28, .28, .66) for y in (-.8, .8)], .05, 'steel', .11); ball(0, 0, .26, 'iron', .45, (1, 1, .7)); ring(0, 0, .27, .05, 'iron', .46)
@wear('largeshield', 'roman')
def _():
    shield(TOWER, 'gold plate', 'redcloth', .08); ball(0, 0, .22, 'gold', .48, (1, 1, .7)); [slab([(s * .06, t * .3), (s * .16, t * .3), (s * .1, t * .72), (s * .24, t * .72), (0, t * 1.2), (s * .04, t * .8)], 'gold', .04, .5, .01) for s in (-1, 1) for t in (-1, 1)]
    for s in (-1, 1): [slab([(s * .24, .04 * t), (s * .62, t * (.18 + .2 * i)), (s * .6, t * (.28 + .2 * i)), (s * .24, .12 * t)], 'gold', .04, .46, .01) for i in range(3) for t in (-1, 1)]
@wear('largeshield', 'full_steel')
def _(): z = lambda X, Y, k=0: HEATER(X, Y, k) + .14 * np.exp(-np.abs(X) / .16); shield(z, 'gold plate', 'plate', .08); field(z, 'iron', lambda X, Y: np.abs(np.abs(X) - .5) < .03, .08, .06); cutgem('sapphire', 0, .6, .2, .5); ring(0, .6, .2, .045, 'gold', .5)
@wear('largeshield', 'giant_skull')
def _(): shield(HEATER, 'blackiron', 'dark plate'); skull('bone', 0, .3, .98, .32); both(lambda s: path([(s * .4, .75, .4), (s * .62, .85, .45), (s * .66, 1.1, .4)], .1, 'bone', .012)); [rod((x, -.62, .34), (x * .8, -.98 + abs(x) * .5, .36), .07, 'bone', .008) for x in (-.33, -.11, .11, .33)]; studs(HEATER, [(s * .82, y) for s in (-1, 1) for y in (1.1, .6, .1)] + [(x, 1.25) for x in (-.4, 0, .4)], .05, 'steel', .04)
@wear('largeshield', 'dragon_scale')
def _(): z = lambda X, Y, k=0: KITE(X, Y, k) + (scales(None, X, Y, .26, .22, .1) if k else 0); shield(z, 'gold plate', 'dragon', .1, .02); both(lambda s: path([(s * .5, 1.05, .3), (s * .78, 1.15, .35), (s * .9, 1.4, .35)], .1, 'bone', .01)); cutgem('ruby', 0, .55, .2, .52); ring(0, .55, .2, .05, 'gold', .5)
@wear('largeshield', 'coffin_lid')
def _(): shield(COFFIN, 'darkwood', 'wood', .11); field(COFFIN, 'black', lambda X, Y: np.abs(np.abs(X) - .24) < .013, .11, .056); box(0, .3, .14, 1.35, 'bronze', .08, .42, .03); box(0, .55, .66, .14, 'bronze', .08, .42, .03); skull('oldbone', 0, .55, .34, .42); studs(COFFIN, [(s * w, y) for s in (-1, 1) for w, y in ((.42, 1.34), (.8, .6), (.62, -.4), (.46, -1.34))], .055, 'bronze', .04)
@wear('largeshield', 'black_spikes')
def _(): shield(SPIKY, 'blackiron', 'dark plate', .09); field(SPIKY, 'redleather', lambda X, Y: np.abs(X) < .16, .09, .06); [rod((0, y, .4), (.02, y + .1, .85), .1, 'steel', .008) for y in (-.7, -.15, .4, .95)]; [both(lambda s, y=y, x=x: rod((s * x, y, .35), (s * (x + .04), y + .06, .62), .07, 'steel', .008)) for x, y in ((.42, .75), (.42, .1), (.36, -.5))]
@wear('largeshield', 'gold_sunburst')
def _(): shield(OVAL, 'gold plate', 'blue plate', .09); [sub(At(0, .1, 0) @ Rot(a, 'Z'), lambda a=a: ridge([(.3, .1, .03), (.62 if (a / 20) % 2 else .78, .006, .0)], 'gold', .47)) for a in np.arange(0, 360, 20)]; ball(0, .1, .32, 'gold', .36, (1, 1, .5)); cutgem('topaz', 0, .1, .22, .5); [cutgem('ruby', 0, y, .12, .42) for y in (1.1, -.92)]
@wear('largeshield', 'broken_door')
def _():
    z = lambda X, Y, k=0: TOWER(X, Y, k) - 12 * np.maximum(Y - 1.1 - .28 * np.sin(X * 5 + 1) - .1 * np.sign(np.sin(X * 19)), 0) - 12 * np.maximum(.16 - np.hypot(X - .36, (Y + .35) * .8), 0); skin(z, 'darkwood', None, .0, .06); [skin(z, 'black', lambda X, Y, x=x: np.abs(X - x) < .02, .07, 0) for x in (-.42, 0, .42)]
    [skin(z, 'iron', lambda X, Y, y=y: np.abs(Y - y) < .09, .1, .02) for y in (-.95, .55)]; studs(z, [(x, y) for x in (-.6, -.2, .2, .6) for y in (-.95, .55)], .05, 'steel', .07); ring(-.4, -.25, .13, .04, 'bronze', .5); ball(-.4, -.12, .07, 'bronze', .46)
