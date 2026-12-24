# You, from the head to the belly: the skeleton in the character window and everything it can wear, run by render.py after the monsters.
# The model has hips, legs and hands too, they are just below the picture. Only a hand that holds a weapon is up in it, see GRIP.
# "-- me": the skeleton and its hoods, "-- worn": all worn gear, "-- worn_body", "-- worn_head", "-- worn_weapon", "-- worn_off": one kind,
# "-- w_l_metal_crusader": just that. Pictures: art/me*.png and art/w_<item>.png.
#
# Gear isn't pasted on. Every piece is its item's own model (WEAR, ITEMS), put on the skeleton in 3D. The skeleton is in there too, but only
# as a hole: where a bone is in front of the piece, the piece is cut away, and the picture of the skeleton underneath shows through.
# That is how the neck comes out of a collar, the arms out of the sleeves and the fingers close around a grip.
# Everything is 136 x 168, so it all lies at 0, 0 in the game (drawHero in src/gear.js), apart from helmets: they are placed by src/heads.js.
ME_W, ME_H, ME_X, ME_Y, ME_S = 136, 168, 68, 142, 50    # size, where the armor's 0, 0 is, pixels for one unit of armor. The picture ends at the belly, the hands are just below it
ME_HEAD, HEAD_AT = 32, 62                               # pixels for one unit of helmet and skull, how far down the middle of the skull is
LIFT = 2.9                                               # the soles are this far below the armor's 0, 0
HANDS = {-1: (-.93, -.88, .34), 1: (.95, -.88, .3)}      # where the fists are, in armor units
GRIP = (-.84, -.21, .5)                                 # where the fist is that holds a weapon: that arm is bent, so the hand is in the picture
TILT = 4                                               # how far a weapon leans outward

def Abones(armed=False):                                 # armed: the arm on the left of the picture ends at GRIP, its hand comes with the weapon
    global Y0, Y1, YM
    Y0, Y1, YM = YTONE['ivory']
    for i in range(23): Zb((.012 * math.sin(i * 1.3), 1.98 + i * .104, -.05), (.1, .058, .11), Y1, .02)      # the spine, up into the skull
    for i in range(7):                                   # ribs
        y, w = 3.72 - i * .132, (.27, .37, .42, .44, .43, .38, .29)[i]
        for s in (-1, 1):
            P = [(s * .04, y + .03, -.14), (s * w, y + .01, -.08), (s * w * .97, y - .08, .12), (s * (.07 + .05 * max(0, i - 4)), y - .02 - .03 * i, .25)]; Zt(P[:3] if i == 6 else P, [.04, .042, .024] if i == 6 else .04, Y0, .012, **YS)
    Zt([(0, 3.76, .24), (0, 3.2, .26)], [.07, .045], Y1, .02)
    for s in (-1, 1): Zt([(s * .04, 3.8, .2), (s * .28, 3.89, .12), (s * .53, 3.8, .0)], .05, Y0, .02, **YS); Zt([(s * .2, 3.72, -.2), (s * .42, 3.6, -.16), (s * .3, 3.3, -.18)], .06, Y1, .05)
    for s in (-1, 1):                                    # hips: two wings, open in the middle
        Zb((s * .23, 2.1, -.02), (.2, .21, .1), Y0, .05, **YS); Zb((s * .2, 2.13, .09), (.12, .13, .06), Y1, .04, op='cut', skin=0)
        Zt([(s * .3, 1.94, .02), (s * .17, 1.78, .08), (s * .02, 1.83, .12)], [.08, .06, .05], Y0, .03, **YS); Zb((s * .31, 1.93, .02), .1, Y0, .03, **YS)
    Zt([(0, 2.14, -.02), (0, 1.86, -.06)], [.13, .05], Y1, .04)
    Yleg(-1, (.3, 1.05, .22), (.38, .22, .04), toe=(.12, .36), hip=(.31, 1.9, .02)); Yleg(1, (.42, 1.02, .08), (.52, .2, -.06), toe=(.22, .3), hip=(.31, 1.9, .02))
    for s, elbow, wrist in ((-1, (-.79, 3.0, -.04), (-.87, 2.22, .18)), (1, (.8, 3.02, -.04), (.89, 2.22, .14))):
        if armed and s < 0: Yarm(s, elbow, (GRIP[0] + .01, GRIP[1] + LIFT + .1, .2), sh=(.55, 3.76, .0)); continue
        Yarm(s, elbow, wrist, sh=(.55, 3.76, .0)); x, y, z = HANDS[s]; Yhold((x, y + LIFT, z), None, s, tilt=-s * TILT)
def Afist():
    global Y0, Y1, YM
    Y0, Y1, YM = YTONE['ivory']; Yhold((GRIP[0], GRIP[1] + LIFT, GRIP[2]), None, -1)
ASCULPT = {'me': Abones, 'mearmed': lambda: Abones(True), 'mefist': Afist}
def bones(hole=True, part='me'):
    global Zbase
    if part not in ZCACHE or ZCACHE[part][0] not in bpy.data.meshes: keep, Zbase = Zbase, (lambda *a: None); Zsculpt(part, ASCULPT[part], Zlumpy, 'stone', .75, .6, .3, 4.6); Zbase = keep
    o = bpy.data.objects.new(part, bpy.data.meshes[ZCACHE[part][0]]); bpy.context.scene.collection.objects.link(o); o.parent = G; o.matrix_basis = At(0, -LIFT, 0); o.is_holdout = hole
def onme(f, hole=True, part='me'): return lambda: sub(At((ME_X - ME_W / 2) / PX, (ME_H / 2 - ME_Y) / PX, 0) @ Matrix.Scale(ME_S / PX, 4), lambda: (f(), part and bones(hole, part)))

def me_hood(mat):                                        # for the robes that have one, worn while there is no helmet. The skull is deep inside
    def f():                                             # it ends above the shoulders, so it never hides what the armor has there
        mid, low, top, wide = .34, .82, .62, .53; w = lambda Y: wide * np.where(Y < mid, np.clip(1 - np.abs((Y - mid) / low) ** 1.7, 0, 1), np.sqrt(np.clip(1 - np.abs((Y - mid) / top) ** 1.9, 0, 1)))
        def hood(X, Y):
            z = smax(ell(X, Y, 0, .42, .82, 1.0, .95), cap(X, Y, 0, .75, .06, 1.12, .74, .42, .7), cap(X, Y, 0, .2, 0, -.4, .7, .6, .75), ell(X, Y, 0, -.42, .72, .42, .75), k=.12); d = np.hypot(X / wide, (Y - mid) / np.where(Y < mid, low, top)); near = np.exp(-((d - 1.5) / .45) ** 2)
            z = z + (.08 * np.sin(X * 9 + np.sin(Y * 2) * 1.5) + .04 * np.sin(X * 19 + Y * 3)) * np.clip(-.1 - Y, 0, .5) * 2 + .05 * np.sin(d * 13 + X * 1.5) * near - 9 * np.maximum(-.64 + .08 * np.sin(X * 11 + 1) + .06 * np.sin(X * 23) - Y, 0)
            return np.where(np.abs(X) < w(Y), -9, z)
        def cloth(): relief(hood, mat, -1.2, 1.2, -1.4, 1.8, 60, rough=.03); box(0, .4, 1.1, 1.5, 'black', .02, -.5, 0); ys = mid + np.array([-low * math.cos(t) if t < math.pi / 2 else -top * math.cos(t) for t in np.linspace(0, math.pi, 26)]); side = [(float(w(y)), float(y)) for y in ys]; path([(x, y, .8 + .3 * max(0, (y - mid) / top) ** 2) for x, y in side + [(-x, y) for x, y in side[::-1]]], .065, mat)
        sub(At(0, -.27, 0) @ Matrix.Diagonal((1.27, 1.25, 1.25, 1)), cloth); skull('bone', 0, .15, .88, .1, nod=6, gape=0, bold=False)      # the same skull in the same place as without a hood (meskull)
    return lambda: sub(At(0, (ME_H / 2 - HEAD_AT) / PX, 0) @ Matrix.Scale(ME_HEAD / PX, 4) @ At(0, -.3, .9), f)
ME = {'mebody': (ME_W, ME_H, onme(lambda: None, False)), 'mebodyarmed': (ME_W, ME_H, onme(lambda: None, False, 'mearmed')),'mehood_cultist': (ME_W, ME_H, me_hood('black cloth')), 'mehood_hermit': (ME_W, ME_H, me_hood('gray cloth')),
      'meskull': (48, 64,lambda: sub(Matrix.Scale(ME_HEAD / PX, 4), lambda: skull('bone', 0, -.06, .88, 0, nod=6, gape=0, bold=False)))}

# ---- putting things on
def longer(y0, k):                                       # everything below y0 is drawn out to k times its length, small ornaments only move along
    bpy.context.view_layer.update(); inv = G.matrix_world.inverted(); to = lambda y: np.where(y < y0, y0 + (y - y0) * k, y)
    def go(o, small):
        for c in list(o.children):
            if c.type != 'MESH':
                ys = [(inv @ m.matrix_world @ Vector(b)).y for m in c.children_recursive if m.type == 'MESH' for b in m.bound_box]
                if ys: y = (min(ys) + max(ys)) / 2; c.matrix_basis = At(0, float(to(y)) - y, 0) @ c.matrix_basis
                continue
            m = np.array(inv @ c.matrix_world); v = np.empty(len(c.data.vertices) * 3, np.float32); c.data.vertices.foreach_get('co', v); p = v.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3]; lo, hi = p[:, 1].min(), p[:, 1].max()
            if hi < y0 and hi - lo < .3: y = (lo + hi) / 2; c.matrix_basis = At(0, float(to(y)) - y, 0) @ c.matrix_basis; continue
            p[:, 1] = to(p[:, 1]); c.data.vertices.foreach_set('co', ((p - m[:3, 3]) @ np.linalg.inv(m[:3, :3]).T).astype(np.float32).ravel()); c.data.update()
    go(G, 0)
def dressed(k, m=None, after=None, hole=True):           # an item's own model, under its own name: the robes throw their dice by it
    f = {**ITEMS, **WEAR}[k][2]
    def go():
        global G, CLAY
        old, was = G, CLAY; G = bpy.data.objects.new(k, None); bpy.context.scene.collection.objects.link(G); G.parent = old; G.matrix_basis = m or Matrix.Identity(4); CLAY = True; f(); after and after(); knead(); CLAY = was; G = old
    return onme(go) if hole else go
WORN = {'body': {}, 'head': {}, 'weapon': {}, 'off': {}}
# armor. A few need a hand: scale and place, and how much longer a robe gets
MEFIT = {'g_cbox': At(0, -.12, 0) @ Matrix.Diagonal((.74, .9, .74, 1))}
for _k in [k for k in WEAR if k.startswith(('l_leather_', 'l_metal_', 'l_robe_'))] + ['g_robe', 'g_vest', 'g_cbox']:
    def _worn(k=_k):
        f = dressed(k, Matrix.Diagonal((1.11, 1, 1, 1)) if k.startswith('l_robe') else MEFIT.get(k), (lambda: longer(-.44, 1.95)) if k.startswith('l_robe') else None)
        def go():                                        # hoods that lie on the chest in the bag are up now, see me_hood
            global hoodie
            keep, hoodie = hoodie, (lambda mat: None); f(); hoodie = keep
        return go
    WORN['body'][_k] = (ME_W, ME_H, _worn())
OWNSKULL = {'l_helmet_caged_head': .88 / .74, 'l_helmet_lich_crown': .88 / .8, 'l_helmet_horned_skull': .88 / .84}      # these bring a skull of their own, it has to be as big as yours (meskull, .88)
for _k in [k for k in WEAR if k.startswith('l_helmet_')] + ['g_cone', 'g_buck', 'g_prop', 'g_gogg']: WORN['head'][_k] = (72, 72,(lambda k=_k: sub(Matrix.Scale(ME_HEAD / PX * OWNSKULL.get(k, 1), 4), dressed(k, hole=False))))
# weapons: where the fist closes on them, how far they have to be turned to stand upright, and their size
GRIPS = {'dagger': (0, -.6, 0, 1), 'sword': (0, -1.05, 0, 1), 'g_plng': (0, -1.02, 0, 1), 'g_self': (0, -.2, 0, 1.05), 'g_foam': (0, -.95, 0, 1), 'g_bagu': (0, -.72, 90, 1), 'g_shiv': (0, -.74, 45, 1), 'g_bow': (-.42, 0, 0, 1), 'g_axe': (0, -.82, 45, 1), 'g_axe2': (0, -.95, 0, 1), 'g_shov': (0, -.55, 0, 1), 'g_rod': (.3, -1.12, 0, 1)}
SIZES = {'dagger': 1, 'sword': .95, 'bigsword': .78, 'g_axe': .8, 'g_axe2': .66, 'g_self': .8, 'g_bagu': .8, 'g_bow': .8}      # so they fit into the picture
UP = {'dagger': .06, 'sword': .07, 'bigsword': .08, 'l_dagger_grave_robber': .32, 'l_sword_dead_king': .32, 'l_bigsword_skull_cleaver': .34, 'l_sword_ember': .3, 'l_bigsword_lava_cracked': .28, 'l_sword_rapier': .2, 'l_dagger_ruby_stiletto': .1, 'l_sword_dragon': .12, 'l_bigsword_holy_sun': .14, 'l_bigsword_dragon_tooth': .14}      # how much higher, so no guard, skull or lava lies on the fingers
LEANS = {'g_axe': 2, 'g_axe2': -4, 'g_self': 0, 'g_bagu': 0, 'g_plng': -2, 'g_shov': 0, 'g_rod': -6}
def held(k):                                             # the weapon with a whole bone hand closed around it, both in one picture. It lies over everything else, so nothing is cut out of it
    x, y, turn, s = GRIPS.get(k) or GRIPS.get(k.split('_')[1]) or (0, -1.5, 32, 1); s *= SIZES.get(k) or SIZES.get(k.split('_')[1], .8); out = Rot(180, 'Y') if k == 'l_dagger_meat_cleaver' else Matrix.Identity(4)
    lean = At(*GRIP) @ Rot(LEANS.get(k, TILT), 'Z')      # the fist leans along with what is in it
    f = dressed(k, lean @ At(0, UP.get(k, UP.get(k.split('_')[1], 0)), {'l_sword_katana': -.05, 'g_bagu': -.3}.get(k, .01)) @ out @ Matrix.Scale(s, 4) @ At(-x, -y, 0) @ Rot(turn, 'Z'), hole=False)
    return onme(lambda: (f(), sub(lean @ At(-GRIP[0], -GRIP[1], -GRIP[2]), lambda: bones(False, 'mefist'))), part=None)
for _k in [k for k in WEAR if k.startswith(('l_dagger_', 'l_sword_', 'l_bigsword_'))] + ['g_' + n for n in 'plng self foam bagu shiv bow axe axe2 shov rod'.split()]: WORN['weapon'][_k] = (ME_W, ME_H, held(_k))
OFFS = {'large': (.76, -.12, .66), 'small': (.76, -.02, .68), 'g_lid': (.76, -.02, .68), 'g_pizz': (.76, -.02, .68), 'g_lapt': (.76, -.02, .6), 'g_door': (.74, -.12, .66)}      # on the arm: place, size
for _k in [k for k in WEAR if k.startswith(('l_smallshield_', 'l_largeshield_'))] + ['g_lid', 'g_pizz', 'g_lapt', 'g_door']:
    x, y, s = OFFS.get(_k) or OFFS[_k.split('_')[1][:5]]; WORN['off'][_k] = (ME_W, ME_H, dressed(_k, At(x, y, 1.1) @ Rot(-3, 'Z') @ Matrix.Scale(s, 4)))

if not WANT or 'me' in WANT: sheet(ME, 'me', .05, lambda k: 1, 800)      # all in one row, the legs go on below the picture
for _g, _all in WORN.items():
    _some = {'w_' + k: v for k, v in _all.items() if not WANT or 'worn' in WANT or 'worn_' + _g in WANT or 'w_' + k in WANT}
    if _some: sheet(_some, 'worn_' + _g, .045, lambda k: 1, gap=0 if _g == 'head' else 130)      # legs and hems go on below the picture
