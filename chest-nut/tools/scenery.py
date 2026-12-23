# What stands on the other maps ("-- scenery" draws all of it, "-- map_snow" one map, "-- p_snow_pine p_swamp_boat" just those).
# Built like the props in render.py: y is up, the ground is y = 0, 32 pixels are one unit, a crate is about 1.5 high.
# Seen from 30 degrees up. turn: how far it is turned around, 45 is the angle of the floor's stones, 0 faces the player.
# The list the game uses, with how often each stands around, is MAPS in src/art.js.
SPEC.update({
    'snow': ('#e2e9f2', '#a4b2c8', 0, .75, 1.6, .2, 0), 'bark': ('#7a5e48', '#2e2018', 0, .95, 4, .9, 0), 'deadbark': ('#8c8078', '#3e342e', 0, .95, 4, .9, 0), 'pine': ('#4e6c44', '#182c1c', 0, .95, 7, .6, 0),
    'leafg': ('#6a8438', '#2c4420', 0, .9, 6, .3, 0), 'leafy': ('#b08a34', '#64421a', 0, .9, 6, .3, 0), 'leafr': ('#a85226', '#54221a', 0, .9, 6, .3, 0), 'fern': ('#6c9440', '#2a4a20', 0, .8, 5, .2, 0),
    'jungle': ('#4c8c44', '#164020', 0, .55, 3, .2, 0), 'jungle2': ('#8cae48', '#3a6428', 0, .55, 3, .2, 0), 'moss': ('#728c38', '#34481c', 0, 1, 6, .6, 0), 'hangmoss': ('#8a9264', '#464e30', 0, 1, 7, .5, 0),
    'mud': ('#5a4834', '#261e16', 0, .55, 3, .6, 0), 'reed': ('#a09a54', '#545028', 0, .9, 4, .2, 0), 'cattail': ('#74482a', '#38200f', 0, .95, 8, .4, 0), 'murk': ('#2c4238', '#16241e', 0, .12, 2, .05, .02), 'lily': ('#7ca04a', '#3e6428', 0, .5, 4, .2, 0),
    'sand': ('#c89c5e', '#946a3a', 0, 1, 3, .35, 0), 'sandstone': ('#c89a68', '#805838', 0, .95, 3, .7, 0), 'cactus': ('#6c8c50', '#2e4a26', 0, .75, 4, .3, 0), 'spine': ('#e0d0a0', '#b09a68', 0, .7, 4, 0, 0),
    'basalt': ('#686064', '#262226', 0, .75, 3, .8, 0), 'gore': ('#762a28', '#3c1214', 0, .35, 4, .2, 0), 'obsidian': ('#6a6080', '#221c2c', 0, .38, 2, .1, 0), 'ash': ('#7a7270', '#3e3634', 0, 1, 4, .4, 0), 'pot': ('#b86e40', '#643420', 0, .8, 4, .3, 0),
    'pale': ('#d8ccb0', '#94806a', 0, .55, 4, .2, 0), 'petal': ('#b84458', '#561828', 0, .6, 4, .2, 0), 'plum': ('#8c4c84', '#3e1c40', 0, .6, 4, .2, 0), 'char': ('#5a4e48', '#1e1816', 0, .9, 4, .7, 0), 'wisp': ('#a8d850', '#68a030', 0, .5, 1, 0, 1.6), 'rot': ('#7c6e4c', '#3a3222', 0, .85, 4, .6, 0),
})
_M0 = M
def M(name):                                   # 'rock+snow': the first, with the second lying on whatever faces up
    if '+' not in name: return _M0(name)
    if name in bpy.data.materials: return bpy.data.materials[name]
    base, top = name.split('+'); m = _M0(base).copy(); m.name = name; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); inp = p.inputs['Base Color']; src = inp.links[0].from_socket
    geo = N.new('ShaderNodeNewGeometry'); dot = N.new('ShaderNodeVectorMath'); dot.operation = 'DOT_PRODUCT'; dot.inputs[1].default_value = (0, .866, .5); L.new(geo.outputs['Normal'], dot.inputs[0])
    t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 2.6; t.inputs['Detail'].default_value = 4; a = N.new('ShaderNodeMath'); a.operation = 'MULTIPLY_ADD'; a.inputs[1].default_value = 1.1; a.inputs[2].default_value = -.55; L.new(t.outputs[0], a.inputs[0])
    add = N.new('ShaderNodeMath'); add.operation = 'ADD'; L.new(dot.outputs['Value'], add.inputs[0]); L.new(a.outputs[0], add.inputs[1]); lo = {'snow': .34, 'sand': .55, 'moss': .5}.get(top, .55)
    r = N.new('ShaderNodeMapRange'); r.inputs['From Min'].default_value = lo; r.inputs['From Max'].default_value = lo + .12; L.new(add.outputs[0], r.inputs['Value'])
    c = N.new('ShaderNodeValToRGB'); c.color_ramp.elements[0].position = .32; c.color_ramp.elements[1].position = .66; c.color_ramp.elements[0].color = lin(SPEC[top][1]); c.color_ramp.elements[1].color = lin(SPEC[top][0]); t2 = N.new('ShaderNodeTexNoise'); t2.inputs['Scale'].default_value = 6; L.new(t2.outputs[0], c.inputs[0])
    x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; L.new(r.outputs[0], x.inputs[0]); L.new(src, x.inputs[6]); L.new(c.outputs[0], x.inputs[7]); L.new(x.outputs[2], inp); return m

SCENERY = {}
def on(which, w, h, turn=45, foot=None):       # foot: how far the ground reaches in front of the middle, in pixels
    def deco(f):
        k = f.__name__; b = (w * .27 if foot is None else foot) / 32
        def build(): global SIDE; SIDE = (math.cos(math.radians(turn)), 0, math.sin(math.radians(turn))); rng.seed(k); sub(At(0, -h / 64 + b, 0) @ Rot(30, 'X') @ Rot(turn, 'Y'), f)
        SCENERY.setdefault(which, {})[k] = (w, h, build); return f
    return deco
U_ = rng.uniform
def strip(P, W, side, mat, fold=0):            # a flat blade along P; side: which way it is wide. fold: like a leaf along its middle rib
    P, s = np.array(P, float), np.array(side, float); s = s / np.linalg.norm(s); v, f = [], []
    for p, w in zip(P, W): v += [p - s * w + [0, fold * w, 0], p, p + s * w + [0, fold * w, 0]]
    for i in range(len(P) - 1): a = i * 3; f += [(a, a + 1, a + 4, a + 3), (a + 1, a + 2, a + 5, a + 4)]
    return mesh(v, f, mat, False)
def blade(x, y, z, a, L, w, mat, up=1.0, droop=1.0, n=7, jag=0, fold=.5):      # one leaf from a point outward in direction a (degrees), arching over
    a = math.radians(a); d = np.array([math.cos(a), 0, math.sin(a)]); T = np.linspace(0, 1, n)
    P = [np.array([x, y, z]) + d * L * t * (1 - .15 * droop * t) + np.array([0, (up * t - droop * t * t) * L, 0]) for t in T]
    W = [w * max(.04, math.sin(math.pi * min(1, t ** .75 * .97 + .03))) * (1 if not jag or i % 2 else 1 - jag) for i, t in enumerate(T)]
    strip(P, W, (-math.sin(a), 0, math.cos(a)), mat, fold)
def fern(x, z, n, L, mat='fern', y=0): [blade(x, y, z, 360 / n * i + U_(-14, 14), L * U_(.8, 1.1), L * .19, mat, U_(.8, 1.15), U_(.8, 1.1), 19, .72, .2) for i in range(n)]
def tuft(x, z, n, h, mat='reed', spread=.35, w=.035, y=0): [strip([(px, y, pz), (px + dx * .4, y + hh * .6, pz + dz * .4), (px + dx, y + hh, pz + dz)], [w, w * .8, .004], SIDE, mat) for px, pz, dx, dz, hh in [(x + U_(-.14, .14), z + U_(-.14, .14), U_(-1, 1) * spread * h, U_(-1, 1) * spread * h, h * U_(.6, 1.1)) for _ in range(n)]]
def leaves(p, R, n, size, mat, s=(1, 1, 1)):    # a cloud of small leaves around p
    r = np.random.default_rng(rng.randrange(1 << 30)); d = r.normal(size=(n, 3)); d /= np.linalg.norm(d, axis=1, keepdims=True); c = np.array(p) + d * np.array(s) * R * r.uniform(.72, 1.12, (n, 1)); nn = d + r.normal(size=(n, 3)) * .45; a = np.cross(nn, r.normal(size=(n, 3))); a /= np.linalg.norm(a, axis=1, keepdims=True); b = np.cross(nn, a); b /= np.linalg.norm(b, axis=1, keepdims=True); k = size * r.uniform(.7, 1.3, (n, 1))
    v = np.stack([c - a * k, c - b * k * .5, c + a * k, c + b * k * .5], 1).reshape(-1, 3); return mesh(v, [(i * 4, i * 4 + 1, i * 4 + 2, i * 4 + 3) for i in range(n)], mat, False)
def bush(p, R, mats, n=260, size=.12, s=(1, .85, 1), core='pine'):
    ball(p[0], p[1], R * .8, core, p[2], s, .5)
    for i, m in enumerate(mats): leaves(p, R, n if i == 0 else n // 3, size, m, s)
def limb(p, d, L, r, mat, depth=3, gnarl=.35, kids=2, up=.15, ends=None):     # a branch that splits; ends collects its tips
    p, d = Vector(p), Vector(d).normalized(); pts = [tuple(p)]; n = 4
    for i in range(n): d = (d + Vector((U_(-1, 1), U_(-.6, 1) + up, U_(-1, 1))) * gnarl).normalized(); p = p + d * L / n; pts.append(tuple(p))
    path(pts, r, mat, r * .62)
    if depth == 0:
        rod(pts[-1], tuple(p + d * L * .35), r * .62, mat, .006, 6); ends is not None and ends.append(tuple(p)); return
    for i in range(kids + (rng.random() < .35)): limb(pts[-1 - (i % 2)], d + Vector((U_(-1, 1), U_(-.2, .8), U_(-1, 1))) * .95, L * U_(.62, .85), r * .6, mat, depth - 1, gnarl, kids, up, ends)
def roots(n, r, L, mat, h=.45, x=0, z=0):
    for i in range(n): a = 6.283 / n * i + U_(-.3, .3); k = L * U_(.7, 1.15); path([(x + math.cos(a + .25 * t) * (r * .4 + k * t), h * (1 - t) ** 2.2 - .04, z + math.sin(a + .25 * t) * (r * .4 + k * t)) for t in np.linspace(0, 1, 7)], r * .5, mat, .03)
def pile(rx, rz, h, mat, seed=1, bits=None):    # heap() without its stones, or with bits of something else
    def f(X, Y): e = np.hypot(X / rx, Y / rz) + .7 * blurp(noise(X + seed, Y, .5), 1.5); return h * np.clip(1.05 - e, 0, 1) ** .7 + .16 * blurp(noise(X, Y + seed, .9), 1.2) * np.clip(1.1 - e, 0, 1)
    sub(Rot(-90, 'X'), lambda: relief(f, mat, -rx * 1.4, rx * 1.4, -rz * 1.4, rz * 1.4, 36, cut=.012))
    if bits:
        for i in range(int(9 * rx * rz) + 3): a, d = U_(0, 6.3), U_(.5, 1.1); rock(rx * d * math.cos(a), rz * d * math.sin(a), U_(.04, .11), .8, bits)
def bonerod(p, q, r=.05, mat='oldbone'):
    p, q = Vector(p), Vector(q); d = (q - p).normalized(); s = d.cross(Vector((0, 1, .3))).normalized(); rod(tuple(p), tuple(q), r, mat)
    for e in (p, q): [ball(*(e + s * r * k)[:2], r * 1.45, mat, (e + s * r * k)[2]) for k in (-.8, .8)]
def ribs(n, R, mat='oldbone', r=.07, L=2.0, x=0, z=0):   # a rib cage lying on its back, half in the ground
    for i in range(n):
        t = i / (n - 1); k = R * (.62 + .38 * math.sin(math.pi * (t * .8 + .15))); X = x - L / 2 + L * t
        for s in (-1, 1): path([(X + .25 * math.sin(a) * k, k * 1.25 * math.sin(a) - .05, z + s * k * (.25 + .75 * math.sin(min(a, 1.57)) if a < 1.57 else .12 + .88 * math.sin(a))) for a in np.linspace(.0, 2.55, 11)], r, mat, r * .35)
def links(P, r=.09, mat='chain'):               # a chain along P
    P = [Vector(p) for p in P]; out = []
    for a, b in zip(P[:-1], P[1:]): n = max(1, round((b - a).length / (r * 2.1))); out += [(a + (b - a) * i / n, (b - a).normalized()) for i in range(n)]
    for i, (p, d) in enumerate(out): q = Vector((1, 0, 0)).rotation_difference(d).to_matrix().to_4x4(); sub(At(*p) @ q @ Rot(90 * (i % 2), 'X'), lambda: ring(0, 0, r * 1.05, r * .3, mat, sy=.68))
def headstone(w, h, mat): slab([(-w, -.1), (-w, h * .7)] + [(w * math.cos(a), h * .7 + h * .3 * math.sin(a)) for a in np.linspace(math.pi * .95, .15, 9)] + [(w, h * .66), (w, -.1)], mat, .3, 0, .04)
def block(x, y, z, w, h, d, mat, bev=.05, rot=0): sub(At(x, y + h / 2, z) @ Rot(rot, 'Y'), lambda: box(0, 0, w, h, mat, d, 0, bev))
def column(x, z, r, h, mat, broken=True, y=0, v=20):
    ob = lathe([(r * 1.12, y), (r * 1.12, y + .12), (r, y + .16), (r * .97, y + h * .5), (r * .94, y + h)], mat, v, x, 0, z)
    for i, p in enumerate(ob.data.vertices):
        if i % 2 and i >= 2 * v: p.co.x = x + (p.co.x - x) * .93; p.co.z = z + (p.co.z - z) * .93
        if broken and i >= 4 * v: p.co.y += r * .7 * math.sin(i * .7 + h) + U_(-.12, .12)
    lathe([(.01, y + h * .82), (r * .93, y + h * .84)], mat, v, x, 0, z)
def spike(x, z, h, r, mat, lean=0, a=0, seg=6): sub(At(x, -.05, z) @ Rot(a, 'Y') @ Rot(lean, 'Z'), lambda: lathe([(r, 0), (r * U_(.85, 1.1), h * .55), (r * .5, h * .85), (.01, h)], mat, seg, smooth=False))
def vine(p, L, mat='jungle', leaf='jungle2', sway=.12):
    P = [(p[0] + sway * math.sin(t * 5 + p[0] * 3), p[1] - L * t, p[2] + sway * .5 * math.cos(t * 4)) for t in np.linspace(0, 1, 8)]; path(P, .03, mat, .015)
    for q in P[1:]: blade(*q, U_(0, 360), .22, .07, leaf, .1, .7, 5)

# ------------------------------------------------------------------ snow field
def snowtree(x, z, h, tiers=6, r=.95):
    rod((x, 0, z), (x, h * .5, z), .13, 'bark', .09)
    for i in range(tiers):
        t = i / (tiers - 1); y = h * (.12 + .7 * t); R = r * (1 - .8 * t) * U_(.92, 1.06); H = h * .3 * (1 - .35 * t); n = 13; v, f = [(x + .03, y + H, z)], []; o = U_(0, 6)
        for k in range(2 * n): a = 6.283 * k / (2 * n) + o; q = R * (U_(.95, 1.12) if k % 2 else .7); v.append((x + q * math.cos(a), y - (.2 * R if k % 2 else .02), z + q * math.sin(a)))
        v.append((x, y + H * .25, z)); f = [(0, 1 + (k + 1) % (2 * n), 1 + k) for k in range(2 * n)] + [(2 * n + 1, 1 + k, 1 + (k + 1) % (2 * n)) for k in range(2 * n)]; mesh(v, f, 'pine', False)
        c = [(x + .03, y + H + .05, z)] + [(x + (p[0] - x) * .8, p[1] + (y + H - p[1]) * .2 + .06, z + (p[2] - z) * .8) for p in v[1:-1]]; mesh(c, f[:2 * n], 'snow', True)
@on('snow', 120, 210, foot=26)
def p_snow_pine(): snowtree(0, 0, 4.9, 7, 1.35); pile(.8, .8, .22, 'snow', 3)
@on('snow', 150, 160, foot=30)
def p_snow_pines(): snowtree(-.7, -.4, 3.5, 6, .95); snowtree(.75, .35, 2.4, 5, .78); pile(1.3, .9, .2, 'snow', 5)
@on('snow', 190, 200, 20, 26)
def p_snow_dead(): roots(5, .3, .7, 'deadbark+snow'); path([(0, -.1, 0), (.1, .7, .05), (-.05, 1.4, 0), (.12, 2.0, 0)], .3, 'deadbark+snow', .2); [limb((.12 * s, 1.9, 0), (s, 1.0, .25 * s), 1.15, .16, 'deadbark+snow', 2, .3, 2) for s in (-1, 1)]; limb((-.05, 1.3, 0), (-1, .35, .5), .8, .1, 'deadbark+snow', 1); pile(.9, .8, .2, 'snow', 8)
@on('snow', 150, 110)
def p_snow_rocks(): rock(-.4, -.3, 1.0, 1.05, 'rock+snow'); rock(.85, .15, .62, .85, 'rock+snow'); rock(.1, .9, .4, .8, 'rock+snow'); rock(-1.2, .6, .3, .8, 'rock+snow'); pile(1.4, 1.0, .16, 'snow', 2)
@on('snow', 140, 130)
def p_snow_ice():
    pile(1.2, 1.0, .25, 'snow', 4)
    for x, z, h, r, l, a in ((0, 0, 2.3, .34, 6, 0), (.45, .1, 1.6, .26, -22, 20), (-.45, .15, 1.7, .27, 24, -15), (.15, .5, 1.1, .2, -14, 80), (-.2, -.5, 1.5, .24, 12, 60), (.8, -.3, .9, .18, -36, 10), (-.85, .4, .8, .17, 38, -20)): spike(x, z, h, r, 'ice', l, a)
@on('snow', 110, 140, 15)
def p_snow_grave():                            # a knight's sword and helmet
    pile(1.1, .8, .42, 'snow', 6, 'rock+snow'); sub(At(-.1, 1.5, 0) @ Rot(-7, 'Z') @ Rot(180, 'Z'), lambda: (ridge([(-.7, .13, .06), (.9, .11, .05), (1.4, .05, .02)], 'steel'), ridge([(-.7, .13, -.06), (.9, .11, -.05), (1.4, .05, -.02)], 'steel'), box(0, -.76, .9, .14, 'iron+snow', .18, 0, .04), rod((0, -.8), (0, -1.25), .07, 'leather'), ball(0, -1.32, .13, 'bronze')))
    sub(At(.55, .42, .35) @ Rot(-15, 'Y') @ Rot(14, 'Z'), lambda: (lathe([(.3, -.22), (.33, .0), (.3, .2), (.17, .36), (.01, .4)], 'iron+snow', 20), box(0, .02, .42, .07, 'black', .2, .24, 0), box(0, -.12, .07, .3, 'iron', .1, .31, .02)))
@on('snow', 150, 100)
def p_snow_fence():
    for i, x in enumerate((-1.5, -.5, .5, 1.45)): sub(At(x, 0, 0) @ Rot((8, -5, 14, -20)[i], 'Z'), lambda: rod((0, -.1, 0), (0, (1.25, 1.35, 1.1, .8)[i], 0), .1, 'deadbark+snow', .08, 8))
    sub(At(-.6, .8, .08) @ Rot(3, 'Z'), lambda: box(0, 0, 2.1, .17, 'ashwood+snow', .07)); sub(At(-.5, .4, .08) @ Rot(-6, 'Z'), lambda: box(0, 0, 2.2, .17, 'ashwood+snow', .07)); plank(1.1, .5, 1.3, 40, .12, 14, .2, 'ashwood+snow'); pile(1.7, .5, .2, 'snow', 9)
@on('snow', 90, 110, 0)
def p_snow_cairn(): [sub(At(x, y, 0) @ Rot(a, 'Z'), lambda: rock(0, 0, r, .5, 'rock+snow')) for x, y, r, a in ((0, 0, .8, 0), (.05, .42, .62, 4), (-.06, .78, .48, -5), (.05, 1.06, .36, 6), (0, 1.3, .24, -4), (.02, 1.46, .15, 0))]; pile(1.0, .8, .14, 'snow', 12)
@on('snow', 140, 80, 30)
def p_snow_ribs(): pile(1.5, 1.0, .22, 'snow', 14); ribs(6, .72, 'oldbone', .07, 1.7); sub(At(1.25, .3, .35) @ Rot(25, 'Y') @ Rot(-20, 'X'), lambda: skull('oldbone', 0, 0, .38))
@on('snow', 150, 76)
def p_snow_drift(): pile(1.7, 1.2, .55, 'snow', 21)
@on('snow', 80, 50)
def p_snow_grass(): pile(.8, .6, .14, 'snow', 17); tuft(0, 0, 26, .6, 'reed', .5, .025); tuft(.3, .2, 14, .45, 'reed', .5, .025)

# ------------------------------------------------------------------ forest
def bigtree(mat, h, r, crown, core='leafg', R=.75, n=300, size=.14, depth=1, moss=True):
    m = mat + ('+moss' if moss else ''); ends = []; roots(6, r * 1.3, .75, m, .6); path([(0, -.1, 0), (.08, h * .3, .04), (-.06, h * .65, 0), (.03, h, 0)], r * 1.15, m, r * .75)
    for i in range(5): a = 1.257 * i + .4; limb((.03, h * U_(.8, 1), 0), (math.cos(a), .75, math.sin(a)), h * .42, r * .42, mat, depth, .25, 1, .15, ends)
    limb((.03, h, 0), (0, 1, 0), h * .4, r * .55, mat, depth, .2, 2, .3, ends)
    for p in ends: bush(p, R * U_(.8, 1.1), crown, n, size, (1.1, .8, 1.1), core)
@on('forest', 200, 230, 45, 34)
def p_forest_oak(): bigtree('bark', 2.6, .36, ['leafy', 'leafr'], 'leafg', .85)
@on('forest', 170, 200, 45, 30)
def p_forest_tree(): bigtree('bark', 2.2, .28, ['leafg', 'leafy'], 'pine', .75, 280)
@on('forest', 190, 200, 0, 30)
def p_forest_dead():                           # a face has grown into it
    m = 'deadbark+moss'; roots(7, .5, 1.0, m, .7)
    def trunk(X, Y): w = .5 + .22 * np.exp(-Y * 2.2) - .05 * Y; z = np.sqrt(np.maximum(w * w - X * X, 0)) * .9 + .05 * np.sin(X * 26 + 3 * np.sin(Y * 2.3)); return z - .3 * dent(X, Y, -.2, 1.45, .12, .1, 2) - .3 * dent(X, Y, .2, 1.4, .12, .1, 2) - .34 * dent(X, Y, 0, .95, .2, .2, 2) - 5 * np.maximum(np.abs(X) - w, 0)
    relief(trunk, m, -.9, .9, -.1, 2.3, 60, rough=.04, cut=-.2); rod((0, -.1, -.2), (0, 2.2, -.1), .55, m, .4)
    for s in (-1, 1): sub(At(s * .2, 1.44 - .02 * s, .22), lambda: ball(0, 0, .1, 'black')); limb((s * .25, 2.0, -.05), (s, .8, .1), 1.2, .2, 'deadbark', 2, .32, 2)
    sub(At(0, .95, .15), lambda: ball(0, 0, .19, 'black', 0, (1, .9, 1)))
@on('forest', 110, 96)
def p_forest_stump():
    roots(6, .5, .6, 'bark+moss', .4); ob = lathe([(.62, -.1), (.54, .35), (.52, .72), (.5, .76)], 'bark+moss', 22); lathe([(.01, .74), (.49, .75)], 'crate', 22); [ring(0, 0, q, .012, 'bark') for q in ()]
    sub(At(.05, 1.12, .05) @ Rot(-20, 'Y') @ Rot(38, 'Z'), lambda: (rod((0, -.42), (0, 1.0), .05, 'wood'), slab([(-.08, -.42), (.28, -.62), (.34, -.2), (.08, -.16), (-.12, -.18)], 'iron', .1, 0, .03)))
@on('forest', 170, 136, 62)
def p_forest_log(): sub(At(0, .42, 0) @ Rot(4, 'Z'), lambda: (rod((-1.7, 0, 0), (1.6, 0, 0), .44, 'bark+moss', .36, 18), rod((1.59, 0, 0), (1.62, 0, 0), .33, 'crate', .3, 18), rod((1.6, 0, 0), (1.64, 0, 0), .19, 'black', .17, 14))); limb((-.6, .7, 0), (-.3, 1, .4), .5, .1, 'bark', 0); [(rod((x, .75, .15), (x, .95, .2), .04, 'pale'), sub(At(x, .94, .2), lambda: lathe([(.17, 0), (.15, .06), (.08, .12), (.01, .14)], 'mushroom', 14))) for x in (.3, .55, .8)]; fern(-1.3, .6, 6, .55)
def shroom(x, z, h, r, cap='mushroom', stem='pale', lean=0, spots=True):
    def f():
        lathe([(r * .32, 0), (r * .2, h * .3), (r * .22, h * .8), (r * .3, h)], stem, 14); lathe([(r * .25, h * .9), (r * .95, h * .86), (r, h * .95), (r * .85, h + r * .35), (r * .5, h + r * .6), (.01, h + r * .7)], cap, 22)
        if spots: [ball(math.cos(a) * r * q, h + r * (.62 - q * q * .55), r * .11, 'white', math.sin(a) * r * q, (1, .5, 1)) for a, q in ((.8, .55), (2.0, .7), (3.2, .5), (4.4, .75), (5.5, .45), (1.5, .3), (0, .85))]
    sub(At(x, 0, z) @ Rot(lean, 'Z'), f)
@on('forest', 120, 110, 20)
def p_forest_shrooms(): pile(1.0, .8, .15, 'moss', 3); shroom(-.15, 0, 1.15, .72, lean=5); shroom(.75, .25, .65, .42, lean=-10); shroom(-.85, .4, .5, .34, lean=12); shroom(.3, .75, .3, .2)
@on('forest', 130, 100)
def p_forest_bush(): bush((-.3, .55, -.1), .78, ['leafg', 'leafy'], 420, .11, (1.1, .85, 1)); bush((.65, .4, .3), .52, ['leafg', 'leafr'], 240, .1); [ball(-.3 + .75 * math.cos(a), .75 + .3 * math.sin(a * 3), .07, 'ruby', .1 + .7 * abs(math.sin(a))) for a in np.linspace(.2, 3, 9)]
@on('forest', 140, 110)
def p_forest_rocks(): rock(-.3, -.2, 1.0, 1.0, 'rock+moss'); rock(.9, .2, .55, .85, 'rock+moss'); rock(-.9, .8, .32, .8, 'rock+moss'); fern(.5, .9, 6, .6); leaves((0, .05, .2), 1.5, 60, .1, 'leafy', (1, .03, .8))
@on('forest', 100, 170, 0, 20)
def p_forest_totem():                          # a warning on a pole
    pile(.8, .6, .2, 'dirt', 5, 'rock'); path([(0, -.1, 0), (.05, 1.2, 0), (-.02, 2.6, 0)], .1, 'bark', .07); rod((-.75, 2.05, .02), (.75, 2.15, .02), .055, 'bark')
    sub(At(0, 2.75, .12) @ Rot(-24, 'X'), lambda: skull('oldbone', 0, 0, .5)); [path([(s * .28, 3.05, 0), (s * .62, 3.35, 0), (s * .72, 3.8, .05), (s * .55, 4.2, .1)], .06, 'bone', .015) or path([(s * .66, 3.5, 0), (s * .98, 3.75, .05)], .04, 'bone', .012) for s in (-1, 1)]
    for x, L in ((-.62, .5), (-.35, .75), (.35, .6), (.62, .8)): rod((x, 2.1, .06), (x, 2.1 - L, .08), .012, 'leather'); bonerod((x, 2.1 - L, .08), (x + .02, 1.85 - L, .08), .03) if x < 0 else [strip([(x, 2.1 - L, .08), (x + .03, 1.95 - L, .1), (x, 1.7 - L, .08)], [.03, .07, .01], (1, 0, 0), 'feather')]
    ring(0, 2.1, .14, .035, 'leather', .02, 90, 'X')
@on('forest', 110, 66)
def p_forest_fern(): fern(-.15, 0, 9, 1.0); fern(.7, .4, 7, .6)
@on('forest', 130, 76)
def p_forest_litter(): pile(1.3, .9, .22, 'dirt', 7); leaves((0, .08, 0), 1.25, 420, .13, 'leafy', (1, .14, .75)); leaves((.1, .1, 0), 1.1, 260, .13, 'leafr', (1, .16, .75))

# ------------------------------------------------------------------ jungle
@on('jungle', 230, 230, 45, 36)
def p_jungle_tree():
    ends = []; m = 'bark+moss'
    for i in range(7): a = .9 * i; path([(math.cos(a) * r, y, math.sin(a) * r) for r, y in ((1.15, -.08), (.7, .35), (.42, .95), (.3, 1.7))], .16, m, .2)      # buttress roots
    path([(0, 0, 0), (.06, 1.2, 0), (-.03, 2.4, 0), (.02, 3.3, 0)], .4, m, .28)
    for i in range(6): a = 1.05 * i; limb((0, 3.0 + .1 * (i % 3), 0), (math.cos(a), .45, math.sin(a)), 1.15, .15, 'bark', 0, .2, 1, .2, ends)
    ends.append((0, 4.0, 0)); [bush(p, U_(.7, .95), ['jungle', 'jungle2'], 260, .19, (1.15, .7, 1.15), 'pine') for p in ends]; [vine((p[0] * .9, p[1] - .4, p[2] * .9), U_(1.2, 2.2)) for p in ends[:5]]
@on('jungle', 200, 210, 45, 26)
def p_jungle_palm():
    P = [(-.7, 0, 0), (-.5, 1.0, 0), (-.15, 2.0, 0), (.3, 3.0, 0), (.5, 3.5, 0)]; path(P, .22, 'bark', .14); [ring(*[a + (b - a) * t for a, b in zip(P[i][:2], P[i + 1][:2])], .2 - .015 * i, .035, 'bark', 0, 78, 'X') for i in range(4) for t in (.2, .5, .8)]
    [blade(.5, 3.5, 0, 40 * i + U_(-8, 8), U_(1.6, 2.0), .34, 'jungle' if i % 3 else 'jungle2', U_(.5, .8), U_(.95, 1.3), 23, .62, .35) for i in range(9)]; [ball(.5 + .16 * math.cos(a), 3.32, .13, 'darkwood', .16 * math.sin(a)) for a in (0, 1.6, 3.1, 4.7)]; fern(-.9, .3, 6, .5, 'jungle2')
@on('jungle', 150, 140, 45, 30)
def p_jungle_banana(): lathe([(.2, 0), (.15, .5), (.12, 1.0)], 'jungle2', 14); [blade(0, U_(.55, 1.0), 0, 45 * i + U_(-10, 10), U_(1.25, 1.7), .3, 'jungle' if i % 2 else 'jungle2', U_(1.1, 1.8), U_(1.1, 1.5), 12, .16, .4) for i in range(9)]
def idolz(X, Y):                               # a stone head: brow, long nose, open mouth
    z = .45 * np.clip(1 - np.abs(X / .92) ** 5, 0, 1) - 4 * np.maximum(np.abs(X) - .9, 0) + .1; z = smax(z, ell(X, Y, 0, .52, .82, .16, .68), ell(X, Y, 0, .12, .19, .5, .85), ell(X, Y, 0, -.18, .3, .15, .82), ell(X, Y, 0, -.58, .5, .24, .72), ell(X, Y, -.55, -.1, .26, .28, .62), ell(X, Y, .55, -.1, .26, .28, .62))
    return z - .5 * dent(X, Y, -.42, .28, .22, .13) - .5 * dent(X, Y, .42, .28, .22, .13) - .6 * dent(X, Y, 0, -.58, .34, .11) - .2 * dent(X, Y, 0, .8, .9, .03, 2) + .06 * np.sin(X * 14) * (Y > .84)
@on('jungle', 130, 150, 25)
def p_jungle_idol(): block(0, 0, -.1, 2.0, .3, 1.5, 'stone+moss'); block(0, .3, -.25, 1.7, 2.1, .9, 'stone+moss', .1); sub(At(0, 1.25, .1), lambda: relief(idolz, 'stone+moss', -.95, .95, -1, 1.1, 60, rough=.03)); [ball(s * .42, 1.52, .13, 'black', .42, (1.4, .8, .5)) for s in (-1, 1)]; ball(0, .67, .2, 'black', .4, (1.6, .5, .5)); [vine((x, 2.45, .3), L) for x, L in ((-.8, 1.6), (.78, 1.0))]; fern(1.1, .7, 7, .6, 'jungle2'); fern(-1.1, .8, 6, .45, 'jungle')
@on('jungle', 130, 170, 30)
def p_jungle_column(): block(0, 0, 0, 1.5, .28, 1.5, 'stone+moss'); block(0, .28, 0, 1.2, .16, 1.2, 'stone+moss'); column(0, 0, .46, 2.3, 'stone+moss', True, .4); [path([(.5 * math.cos(a), .45 + a * .19, .5 * math.sin(a)) for a in np.linspace(o, o + 8, 30)], .045, 'jungle') for o in (0, 2.4)]; [blade(.52 * math.cos(a), .5 + a * .19, .52 * math.sin(a), math.degrees(a), .32, .1, 'jungle2', .3, .8, 5) for a in np.linspace(.3, 9, 30)]; rock(1.1, .6, .36, .8, 'stone+moss'); fern(-.9, .8, 7, .6, 'jungle2')
@on('jungle', 150, 110)
def p_jungle_altar():
    for i, (w, h) in enumerate(((2.3, .35), (1.8, .32), (1.35, .4))): block(0, (0, .35, .67)[i], 0, w, h, w, 'stone+moss', .05)
    sub(At(0, 1.3, 0) @ Rot(-45, 'Y'), lambda: skull('gold', 0, 0, .32)); [ball(x, 1.07, r, 'gore', z, (1.3, .15, 1)) for x, z, r in ((.3, .35, .16), (.45, .1, .1), (.1, .5, .12))]; [vine((x, 1.05, z), .9) for x, z in ((-.68, .3), (.3, .7), (.69, -.2))]
@on('jungle', 130, 100)
def p_jungle_flower():                         # one huge bloom that eats
    [blade(0, .1, 0, 72 * i + 20, 1.25, .42, 'petal', .5, .55, 9, 0, .25) for i in range(5)]; lathe([(.3, .05), (.5, .3), (.46, .55), (.36, .6), (.33, .4), (.01, .2)], 'petal', 24); [rod((.4 * math.cos(a), .56, .4 * math.sin(a)), (.26 * math.cos(a), .82, .26 * math.sin(a)), .04, 'bone', .005, 7) for a in np.linspace(0, 6.28, 14)[:-1]]
    leaves((0, .3, 0), .95, 45, .05, 'pale', (1, .25, 1)); [blade(0, .03, 0, 72 * i + 56, 1.35, .3, 'jungle', .2, .3, 9) for i in range(5)]
@on('jungle', 130, 200, 45, 28)
def p_jungle_bamboo():
    for i in range(13):
        x, z, h, l = U_(-.7, .7), U_(-.6, .6), U_(2.4, 4.4), U_(-5, 5)
        def cane(h=h): [(rod((0, y, 0), (0, y + .42, 0), .075, 'jungle2', .07, 9), ring(0, y + .42, .075, .018, 'jungle', 0, 90, 'X')) for y in np.arange(0, h, .44)]; [blade(0, h * U_(.55, 1), 0, U_(0, 360), U_(.4, .7), .055, 'jungle', .5, 1, 5) for _ in range(9)]
        sub(At(x, 0, z) @ Rot(l, 'Z'), cane)
@on('jungle', 130, 80)
def p_jungle_fern(): fern(0, 0, 11, 1.25, 'jungle'); fern(.2, .1, 6, .8, 'jungle2', .1)
@on('jungle', 100, 60)
def p_jungle_leaves(): [blade(U_(-.2, .2), 0, U_(-.2, .2), 51 * i + U_(-9, 9), U_(.75, 1.05), .27, 'jungle2' if i % 3 else 'jungle', U_(.6, 1.0), .9, 8) for i in range(7)]
@on('jungle', 120, 60)
def p_jungle_slab(): sub(Rot(5, 'Z'), lambda: block(-.2, -.12, 0, 1.6, .35, 1.2, 'stone+moss', .06, 12)); block(1.0, -.1, .5, .7, .3, .6, 'stone+moss', .06, -20); fern(-.9, .7, 6, .45, 'jungle2')

# ------------------------------------------------------------------ swamp
def drape(p, L, n=5, w=.2):                    # moss that hangs from a branch
    for _ in range(n): x, z, k = p[0] + U_(-w, w), p[2] + U_(-w, w), L * U_(.5, 1.1); strip([(x + .03 * math.sin(t * 9), p[1] - k * t, z) for t in np.linspace(0, 1, 7)], [.035, .07, .05, .065, .04, .03, .005], (1, 0, .4), 'hangmoss')
@on('swamp', 220, 220, 45, 36)
def p_swamp_cypress():
    ends = []; m = 'deadbark+moss'
    for i in range(8): a = .785 * i + .2; path([(math.cos(a) * r, y, math.sin(a) * r) for r, y in ((1.05 + U_(-.1, .2), -.1), (.85, .5), (.5, 1.0), (.18, 1.35))], .09, m, .15)      # stands on its roots
    path([(0, 1.1, 0), (.1, 2.0, 0), (-.02, 2.9, 0)], .3, m, .2)
    for i in range(6): a = 1.05 * i + .3; limb((0, 2.4 + .12 * i, 0), (math.cos(a), .4, math.sin(a)), 1.0, .13, 'deadbark', 1, .28, 1, .1, ends)
    for p in ends: bush((p[0], p[1] + .1, p[2]), .42, ['hangmoss', 'leafg'], 120, .1, (1.3, .55, 1.3)); drape(p, 1.5, 6, .3)
@on('swamp', 180, 200, 10, 28)
def p_swamp_dead(): roots(6, .4, .9, 'rot+moss', .5); path([(0, -.1, 0), (-.15, .8, 0), (.1, 1.6, 0), (.35, 2.3, 0)], .32, 'rot+moss', .17); e = []; [limb((.1, 1.6, 0), (-1, .7, .2), 1.0, .14, 'rot', 1, .3, 2, .1, e), limb((.35, 2.2, 0), (.8, .9, 0), 1.0, .13, 'rot', 1, .3, 2, .1, e), limb((-.1, .9, 0), (-1, .5, .5), .6, .09, 'rot', 0, .3, 1, .1, e)]; [drape(p, 1.0, 4, .15) for p in e]
@on('swamp', 110, 120, 45, 24)
def p_swamp_reeds(): pile(.9, .7, .12, 'mud', 3); tuft(0, 0, 40, 1.9, 'reed', .16, .035); tuft(.45, .2, 22, 1.4, 'reed', .2, .035); [(rod((x, 0, z), (x + l, h, z), .022, 'reed'), rod((x + l * .8, h * .82, z), (x + l, h, z), .075, 'cattail'), rod((x + l, h, z), (x + l * 1.1, h + .2, z), .014, 'reed')) for x, z, h, l in ((-.3, .1, 2.0, -.15), (.1, -.1, 2.3, .06), (.4, .2, 1.8, .2), (-.05, .3, 1.6, -.05), (.65, -.1, 2.0, .28))]
@on('swamp', 190, 100, 60, 44)
def p_swamp_boat():                            # half sunk
    def f():
        n = 22; T = np.linspace(-1, 1, n)
        for k in range(5):
            a0, a1 = k / 5 * 1.45, (k + 1.12) / 5 * 1.45
            for s in (-1, 1): mesh([(1.75 * t * (1 + .06 * math.sin(a)), .62 * (1 - math.cos(a)) + .28 * abs(t) ** 3 + (k % 2) * .012, s * .68 * math.sin(a) * max(.02, 1 - abs(t) ** 2.6)) for a in (a0, a1) for t in T], [(i, i + 1, n + i + 1, n + i) for i in range(n - 1) if not (s > 0 and k > 1 and 5 < i < 9)], 'rot+moss', False)
        for x in (-.65, .5): box(x, .42, .28, .07, 'ashwood', 1.15)
        path([(1.75 * t, .56 + .3 * abs(t) ** 3, .68 * (1 - abs(t) ** 2.6)) for t in T], .04, 'rot'); path([(1.75 * t, .56 + .3 * abs(t) ** 3, -.68 * (1 - abs(t) ** 2.6)) for t in T], .04, 'rot')
    sub(At(0, .02, 0) @ Rot(12, 'X') @ Rot(-7, 'Z'), f); pile(1.7, 1.0, .1, 'mud', 4); tuft(-1.2, .8, 18, .8, 'reed', .3); sub(At(.5, .62, .9) @ Rot(24, 'Y') @ Rot(-16, 'Z'), lambda: (rod((-1.1, 0, 0), (.7, 0, 0), .035, 'wood'), box(.95, 0, .55, .05, 'wood', .22)))
@on('swamp', 100, 180, 0, 18)
def p_swamp_lantern(): pile(.7, .5, .15, 'mud', 6); path([(0, -.1, 0), (-.06, 1.5, 0), (.05, 2.9, 0), (.35, 3.25, 0), (.75, 3.2, 0)], .1, 'rot+moss', .06); rod((.72, 3.2, 0), (.72, 2.95, 0), .015, 'chain'); sub(At(.72, 2.55, 0), lambda: (lathe([(.26, -.3), (.26, -.24)], 'rust', 6, smooth=False), lathe([(.27, .26), (.16, .38), (.02, .44)], 'rust', 6, smooth=False), [rod((.23 * math.cos(a), -.28, .23 * math.sin(a)), (.23 * math.cos(a), .28, .23 * math.sin(a)), .025, 'rust') for a in np.linspace(0, 6.283, 7)[:-1]], ball(0, -.02, .16, 'wisp', 0, (.8, 1.2, .8)))); drape((.35, 3.2, 0), .8, 4, .1); sub(At(.0, 1.7, .16) @ Rot(-24, 'X') @ Rot(-6, 'Z'), lambda: skull('oldbone', 0, 0, .26))
@on('swamp', 170, 90, 50)
def p_swamp_planks(): [(rod((x, -.1, z), (x, h, z), .09, 'rot+moss', .08, 8)) for x, z, h in ((-1.5, -.45, .75), (-1.5, .45, .6), (.1, -.45, .55), (.1, .45, .8), (1.5, .45, .4))]; [sub(At(-1.6 + .29 * i, .36 - (.0 if i < 8 else .05 * (i - 7)), U_(-.05, .05)) @ Rot(U_(-7, 7), 'Y') @ Rot(U_(-4, 4), 'X'), lambda: box(0, 0, .25, .07, 'rot+moss', U_(1.15, 1.35), 0, .02)) for i in range(11) if i not in (4, 9)]
@on('swamp', 110, 110, 20)
def p_swamp_shrooms(): pile(.9, .7, .15, 'mud', 8); [shroom(x, z, h, r, 'plum' if i % 2 else 'pale', 'pale', l, False) for i, (x, z, h, r, l) in enumerate(((-.2, -.1, 1.3, .5, -8), (.35, 0, 1.0, .42, 12), (-.65, .3, .75, .34, -18), (.1, .5, .55, .3, 5), (.75, .4, .5, .25, 20), (-.3, .7, .3, .2, 0)))]
@on('swamp', 90, 130, 0, 18)
def p_swamp_stake(): pile(1.05, .65, .18, 'mud', 9); [(sub(At(x, 0, z) @ Rot(l, 'Z'), lambda: (rod((0, -.1, 0), (0, h, 0), .07, 'rot', .05, 8), sub(At(0, h - .15, .06) @ Rot(-24, 'X') @ Rot(t, 'Y'),lambda: skull('oldbone', 0, 0, s, jaw=j))))) for x, z, l, h, s, t, j in ((-.05, 0, 3, 2.4, .42, -10, True), (-.65, .2, 9, 1.5, .33, 18, False), (.6, .15, -10, 1.75, .35, -25, True))]
@on('swamp', 160, 90, 65)
def p_swamp_log(): sub(At(0, .32, 0) @ Rot(-6, 'Z'), lambda: (rod((-1.6, 0, 0), (1.5, 0, 0), .4, 'rot+moss', .32, 16), rod((1.49, 0, 0), (1.53, 0, 0), .24, 'black', .22, 14), rod((-.3, .2, 0), (-.5, .85, .2), .1, 'rot', .05))); [sub(At(x, .6 - .02 * i, .3) @ Rot(-70, 'X'), lambda: lathe([(.01, 0), (.2, .03), (.19, .08), (.01, .1)], 'pale', 14)) for i, x in enumerate((-.9, -.6, .4))]; tuft(-1.2, .6, 16, .8); pile(1.5, .8, .1, 'mud', 10)
@on('swamp', 150, 80, 45, 34)
def p_swamp_lilies():
    sub(Rot(-90, 'X'), lambda: relief(lambda X, Y: .05 - .5 * np.maximum(np.hypot(X / 1.5, Y / 1.05) + .3 * noise(X, Y, .5) - .9, 0), 'murk', -1.9, 1.9, -1.5, 1.5, 30, cut=.012))
    for x, z, r, a in ((-.5, .1, .42, 20), (.4, -.35, .34, 140), (.45, .4, .3, 260), (-.35, -.55, .24, 80), (1.0, .1, .22, 200), (-1.05, -.1, .2, 310)): n = 18; mesh([(x, .08, z)] + [(x + r * math.cos(math.radians(a) + t), .09 + .02 * math.sin(5 * t), z + r * math.sin(math.radians(a) + t)) for t in np.linspace(.22, 6.06, n)], [(0, i + 2, i + 1) for i in range(n - 1)], 'lily', False)
    [blade(-.5, .1, .1, 45 * i, .24, .07, 'white' if i % 2 else 'petal', 1.2, .5, 5) for i in range(8)]; tuft(1.15, -.5, 12, .7)
@on('swamp', 80, 60)
def p_swamp_grass(): pile(.7, .5, .12, 'mud', 12); tuft(0, 0, 34, .85, 'reed', .4, .03); tuft(.3, .2, 16, .6, 'leafg', .5, .03)

# ------------------------------------------------------------------ lava dungeon
@on('lava', 160, 170)
def p_lava_basalt():                           # six-sided columns, grown side by side
    for i in range(-3, 4):
        for j in range(-3, 4):
            x, z = (i + .5 * j) * .5, j * .433; d = math.hypot(x, z)
            if d > 1.15: continue
            h = max(.2, 2.9 - d * 2.0 + U_(-.4, .4)); sub(At(x, 0, z) @ Rot(30, 'Y'), lambda: bevel(lathe([(.285, -.1), (.285, h), (.01, h + .01)], 'basalt', 6, smooth=False), .02))
    rock(1.3, .6, .3, .8, 'basalt'); rock(-.9, 1.1, .24, .8, 'basalt')
@on('lava', 150, 90, 45, 38)
def p_lava_pool():                             # stands thick in a ring of black stone
    [rock(1.35 * math.cos(a), .95 * math.sin(a), U_(.22, .4), .8, 'basalt') for a in np.linspace(0, 6.28, 17)[:-1]]
    Vsculpt('pool', lambda: ([Vb((x, y, z), (rx, .16, rz), h, .16) for x, y, z, rx, rz, h in ((0, .1, 0, 1.15, .78, .75), (-.4, .16, .1, .45, .36, 1), (.45, .15, -.15, .4, .3, .95), (.15, .15, .4, .3, .2, .9))], [Vb(p, r, 1, .06) for p, r in (((-.35, .3, .1), .15), ((.5, .26, -.1), .11), ((.1, .24, .42), .09), ((-.75, .2, -.1), .08))]), skin=Vscabs(.75, .75, .5), size=.8)
@on('lava', 140, 130, 0, 34)
def p_lava_vent():                             # a small cone that boils over
    def z(X, Y): d = np.hypot(X, Y * 1.0); return 1.55 * np.clip(1 - d / 1.45, 0, 1) ** 1.3 - 1.4 * np.clip(1 - d / .42, 0, 1) + .36 * noise(X, Y, .9) * np.clip((1.4 - d) * 2, 0, 1) - .6 * np.clip(d - 1.3, 0, 1)
    sub(Rot(-90, 'X'), lambda: relief(z, 'basalt', -1.45, 1.45, -1.45, 1.45, 44, rough=.05, cut=.01)); s = lambda d: 1.55 * max(0, 1 - d / 1.45) ** 1.3
    Vsculpt('vent', lambda: (Vb((0, 1.0, .02), (.42, .22, .42), 1, .1), Vb((.06, 1.16, .05), (.17, .12, .17), 1, .08), Vb((-.14, 1.13, .16), .09, 1, .04), [Vt([(math.sin(a + b * d) * d, s(d) + .02, math.cos(a + b * d) * d) for d in np.linspace(.2, e, 7)], np.array([1.2, 1.05, .9, .85, 1.0, 1.25, 1.5]) * r, h, .16) for a, b, e, r, h in ((.05, .25, 1.15, .2, 1), (-.5, -.3, .8, .13, .95), (.75, .2, .62, .15, .95), (-1.5, .3, 1.0, .12, .9))], Vb((.36, .16, 1.2), (.42, .1, .26), .95, .14)), skin=Vscabs(1.7, .8, .5), size=.7); rock(1.2, .5, .22, .8, 'basalt'); rock(-1.15, .6, .28, .8, 'basalt')
@on('lava', 130, 140, 20)
def p_lava_glass(): [spike(x, z, h, r, 'obsidian', l, a, 5) for x, z, h, r, l, a in ((0, 0, 2.6, .36, 5, 0), (.5, .1, 1.7, .28, -20, 20), (-.5, .1, 1.9, .3, 20, -10), (.2, .5, 1.1, .22, -12, 70), (-.3, -.4, 1.5, .25, 14, 50), (.95, .2, .9, .18, -34, 0), (-1.0, .3, .8, .18, 34, 0))]; [rock(x, z, r, .7, 'basalt') for x, z, r in ((.9, .8, .25), (-.7, .8, .3), (0, .95, .18))]
@on('lava', 130, 110)
def p_lava_rock():                             # still liquid inside
    Vshell('lavarock', lambda col, grow=0, **o: LAVA['Zb']((0, .55, 0), (1.05 + grow, .8 + grow, .9 + grow), col, .05, **o), .62, .07, .09, .2, 3); [rock(x, z, r, .8, 'basalt') for x, z, r in ((1.2, .5, .28), (-1.1, .7, .24), (.3, 1.15, .2))]
@on('lava', 140, 170, 45)
def p_lava_pillar():
    block(0, 0, 0, 1.6, .3, 1.6, 'basalt'); block(0, .3, 0, 1.25, .25, 1.25, 'basalt'); column(0, 0, .5, 2.1, 'basalt', True, .55, 8); ring(0, 1.35, .53, .06, 'blackiron', 0, 90, 'X'); links([(.52, 1.35, .1), (.75, .8, .45), (.85, .1, .85), (1.35, .07, .95)], .1, 'blackiron')
    sub(At(-.36, 1.55, .38) @ Rot(-45, 'Y'), lambda: skull('oldbone', 0, 0, .34)); rock(-1.1, .8, .3, .8, 'basalt')
@on('lava', 100, 140, 45, 24)
def p_lava_brazier():
    [path([(math.cos(a) * r, y, math.sin(a) * r) for r, y in ((.62, 0), (.38, .5), (.22, 1.05), (.4, 1.4))], .075, 'rust') for a in (.5, 2.6, 4.7)]; ring(0, .8, .3, .045, 'rust', 0, 90, 'X'); lathe([(.1, 1.2), (.5, 1.35), (.68, 1.7), (.72, 1.72), (.66, 1.62), (.01, 1.5)], 'rust', 20)
    [rock(.4 * math.cos(a), .4 * math.sin(a), .17, .8, 'char', 1.62) for a in np.linspace(0, 6, 7)]; [sub(At(x, 1.7, z) @ Rot(l, 'Z'), lambda: lathe([(.12, 0), (.2, .22), (.12, .5), (.05, .72), (.005, h)], m, 10)) for x, z, h, l, m in ((0, 0, 1.15, 4, 'flame'), (.22, .1, .8, -10, 'flame'), (-.24, .05, .85, 12, 'flame'), (.02, .16, .62, -3, 'flame2'), (-.12, .22, .45, 8, 'flame2'))]
@on('lava', 170, 120, 0, 40)
def p_lava_demon():                            # something big died here
    pile(1.7, .9, .25, 'ash', 3, 'basalt'); sub(At(0, .85, .1) @ Rot(-12, 'X') @ Rot(9, 'Z'), lambda: (skull('oldbone', 0, 0, 1.02, turn=-14, jaw=False), [path([(s * .55, .42, 0), (s * 1.1, .62, .05), (s * 1.6, 1.05, .15), (s * 1.75, 1.6, .35)], .22, 'char', .02) for s in (-1, 1)]))
@on('lava', 120, 80, 30)
def p_lava_bones(): pile(1.2, .8, .16, 'ash', 6); ribs(5, .5, 'oldbone', .06, 1.1, -.2); sub(At(.85, .28, .35) @ Rot(30, 'Y') @ Rot(-20, 'X'), lambda: skull('oldbone', 0, 0, .33)); bonerod((-.9, .1, .75), (-.1, .1, .95), .05)
@on('lava', 130, 66)
def p_lava_ash(): pile(1.4, 1.0, .42, 'ash', 11, 'basalt')
@on('lava', 100, 56)
def p_lava_stones(): [rock(x, z, r, .8, 'basalt') for x, z, r in ((-.6, -.1, .36), (.2, .3, .26), (.7, -.3, .3), (-.1, -.55, .18), (.9, .4, .14), (-.75, .6, .16))]

# ------------------------------------------------------------------ desert
def saguaro(x, z, h, r, arms):
    def stem(P, r):
        P = [Vector(p) for p in P]
        for i in range(len(P) - 1): rod(tuple(P[i]), tuple(P[i + 1]), r, 'cactus', r, 14); ball(*P[i + 1][:2], r, 'cactus', P[i + 1][2])
        for k in range(9):                     # ribs with spines
            a = .698 * k; u = [p + Vector((math.cos(a) * r, 0, math.sin(a) * r)) for p in P if 1]; path([tuple(q) for q in u], r * .14, 'cactus')
            for q0, q1 in zip(u[:-1], u[1:]):
                for t in np.arange(.1, 1, .16 / max(.2, (q1 - q0).length)): q = q0.lerp(q1, t); o = Vector((math.cos(a), .2, math.sin(a))) * .1; rod(tuple(q), tuple(q + o), .012, 'spine', .002, 5)
    stem([(x, -.1, z), (x + .03, h * .5, z), (x, h, z)], r)
    for s, y, w, t in arms: stem([(x, y, z), (x + s * w * .8, y + .02, z), (x + s * w, y + .18, z), (x + s * w, y + t, z)], r * .68)
@on('desert', 120, 170, 0, 20)
def p_desert_cactus(): pile(.8, .6, .14, 'sand', 3, 'sandstone'); saguaro(0, 0, 3.1, .34, ((-1, 1.2, .85, 1.1), (1, 1.6, .8, .95)))
@on('desert', 100, 80)
def p_desert_cacti():
    pile(.9, .7, .12, 'sand', 5, 'sandstone')
    for x, z, r in ((-.3, 0, .5), (.45, .2, .36), (.05, .65, .25)):
        ball(x, r * .8, r, 'cactus', z, (1, .95, 1)); [path([(x + r * 1.0 * math.sin(b) * math.cos(a), r * .8 + r * .95 * math.cos(b), z + r * math.sin(b) * math.sin(a)) for b in np.linspace(.15, 2.2, 9)], r * .09, 'cactus') for a in np.linspace(0, 6.283, 13)[:-1]]
        [rod(tuple(np.array([x, r * .8, z]) + r * 1.05 * d), tuple(np.array([x, r * .8, z]) + r * 1.28 * d), .012, 'spine', .002, 5) for a in np.linspace(0, 6.283, 13)[:-1] for b in (.4, .8, 1.2, 1.6) for d in [np.array([math.sin(b) * math.cos(a), math.cos(b), math.sin(b) * math.sin(a)])]]; [ball(x + .1 * math.cos(a), r * 1.78, .08, 'petal', z + .1 * math.sin(a)) for a in (0, 2, 4)]
@on('desert', 160, 130)
def p_desert_rocks():                          # layered, the wind has rounded it
    def stack(x, z, r, n):
        for i in range(n): k = r * (1 - .12 * i) * U_(.85, 1.1); ob = lathe([(k * .9, i * .3 - .05), (k, i * .3 + .06), (k * .98, i * .3 + .2), (k * .86, i * .3 + .29), (.01, i * .3 + .3)], 'sandstone+sand', 14, x + U_(-.06, .06), 0, z); [setattr(p, 'co', Vector((x + (p.co.x - x) * (1 + .16 * math.sin(j % 14 * 1.7 + i * .6)), p.co.y, z + (p.co.z - z) * (1 + .16 * math.cos(j % 14 * 1.3 + i * .5))))) for j, p in enumerate(ob.data.vertices)]
    stack(-.3, -.2, 1.0, 5); stack(.95, .35, .6, 3); rock(-.2, 1.1, .28, .8, 'sandstone+sand'); pile(1.5, 1.1, .16, 'sand', 7)
@on('desert', 110, 200, 35, 28)
def p_desert_obelisk():
    block(0, -.05, 0, 1.4, .35, 1.4, 'sandstone+sand')
    def f(): ob = lathe([(.62, 0), (.42, 3.2), (.01, 3.65)], 'sandstone', 4, smooth=False); bevel(ob, .03)
    sub(At(0, .3, 0) @ Rot(5, 'Z') @ Rot(45, 'Y'), f)
    signs = [[(-.1, 0), (.1, 0), (0, .16)], [(-.12, .0), (.12, .0), (.12, .05), (-.12, .05)], [(0, -.02), (.1, .09), (0, .2), (-.1, .09)]]
    sub(At(0, .3, 0) @ Rot(5, 'Z'), lambda: [sub(Rot(a, 'Y') @ At(0, .55 + i * .42, .44 - (.55 + i * .42) * .044 - .01) @ Rot(-2.5, 'X'), lambda: (slab(signs[(i + (a > 0)) % 3], 'char', .03, 0, .005), ring(0, .27, .05, .015, 'char'))) for a in (0, -90) for i in range(6)]); pile(1.1, .9, .3, 'sand', 9, 'sandstone')
@on('desert', 150, 150, 40)
def p_desert_ruin():
    block(-.9, 0, 0, .75, .25, .75, 'sandstone+sand'); column(-.9, 0, .3, 2.2, 'sandstone', False, .25); block(.9, 0, 0, .75, .25, .75, 'sandstone+sand'); column(.9, 0, .3, 1.2, 'sandstone', True, .25); block(-.9, 2.45, 0, .85, .2, .8, 'sandstone+sand'); sub(At(-.45, 2.66, 0) @ Rot(0, 'Z'), lambda: block(-.15, 0, 0, 1.4, .3, .65, 'sandstone+sand', .07)); sub(At(1.0, .15, 1.0) @ Rot(25, 'Y') @ Rot(90, 'Z') @ At(0, -.6, 0), lambda: column(0, 0, .28, 1.1, 'sandstone+sand', True)); pile(1.6, 1.1, .22, 'sand', 12, 'sandstone')
@on('desert', 170, 126, 0, 36)
def p_desert_skull():                          # a horned beast, picked clean
    pile(1.6, .9, .28, 'sand', 15)
    def f():
        def z(X, Y): w = np.interp(Y, [-1.25, -.9, -.3, .25, .6, .85], [.2, .26, .34, .56, .5, .28]); q = .5 * np.sqrt(np.clip(1 - (X / w) ** 2, 0, 1)) - 6 * np.maximum(np.abs(X) - w, 0) - 5 * np.maximum(np.abs(Y + .2) - 1.05, 0); return q - .5 * dent(X, Y, -.35, .2, .14, .16, 2) - .5 * dent(X, Y, .35, .2, .14, .16, 2) - .3 * dent(X, Y, -.09, -.95, .06, .16, 2) - .3 * dent(X, Y, .09, -.95, .06, .16, 2) + .05 * np.exp(-(X / .05) ** 2)
        relief(z, 'bone', -.7, .7, -1.3, .95, 70, rough=.02); [(ball(s * .36, .2, .12, 'black', .12, (1, 1.15, .7)), path([(s * .42, .55, .1), (s * .95, .68, .1), (s * 1.45, .95, .15), (s * 1.6, 1.4, .3)], .17, 'oldbone', .02)) for s in (-1, 1)]
    sub(At(0, 1.0, .25) @ Rot(-32, 'X') @ Rot(-10, 'Z'), f)
@on('desert', 220, 130, 30, 46)
def p_desert_ribs(): pile(2.3, 1.2, .2, 'sand', 18, 'sandstone'); ribs(7, 1.15, 'bone', .12, 3.2); [ball(-2.0 + .33 * i, .12, .15, 'oldbone', 0, (.8, 1, 1.1)) for i in range(13)]
@on('desert', 140, 90, 30, 30)
def p_desert_pots():
    pot_ = lambda s: lathe([(.18 * s, 0), (.42 * s, .3 * s), (.46 * s, .6 * s), (.3 * s, .92 * s), (.18 * s, 1.0 * s), (.17 * s, 1.15 * s), (.25 * s, 1.24 * s), (.2 * s, 1.24 * s), (.13 * s, 1.1 * s)], 'pot', 24)
    sub(At(-.45, 0, 0), lambda: (pot_(1.15), ring(0, .7, .53, .03, 'char', 0, 90, 'X'), ring(0, .5, .53, .02, 'char', 0, 90, 'X'), ball(0, 1.32, .16, 'black', 0, (1, .2, 1)), [path([(s * .24, 1.3, 0), (s * .48, 1.25, 0), (s * .47, .98, 0)], .045, 'pot') for s in (-1, 1)])); sub(At(.6, .36, .35) @ Rot(-35, 'Y') @ Rot(-82, 'Z'), lambda: (pot_(.85), ball(0, 1.06, .17, 'black', 0, (1, .1, 1)))); [slab([(x, 0), (x + .2, .05), (x + .1, .2)], 'pot', .05, z) for x, z in ((.1, .8), (.9, .9))]; pile(1.1, .8, .13, 'sand', 20)
@on('desert', 170, 170, 10, 26)
def p_desert_tree(): pile(.9, .7, .14, 'sand', 22); roots(5, .28, .8, 'deadbark', .35); path([(0, -.1, 0), (.18, .6, 0), (.0, 1.2, 0), (.15, 1.7, 0)], .24, 'deadbark', .15); limb((.1, 1.6, 0), (-1, .55, .1), 1.05, .12, 'deadbark', 2, .3, 2); limb((.15, 1.7, 0), (1, .7, 0), .95, .11, 'deadbark', 2, .3, 2)
@on('desert', 160, 76)
def p_desert_dune(): pile(1.8, 1.2, .5, 'sand', 25); tuft(.9, .5, 12, .5, 'straw', .5, .02)
@on('desert', 90, 60)
def p_desert_bush(): [limb((0, 0, 0), (math.cos(a), 1.0, math.sin(a)), .42, .03, 'deadbark', 1, .4, 2) for a in np.linspace(0, 6, 9)]; tuft(0, 0, 26, .6, 'straw', .7, .02)

# ------------------------------------------------------------------ prison
def ironbars(w, h, n, mat='iron', y=0): [rod((-w / 2 + w * i / (n - 1), y, 0), (-w / 2 + w * i / (n - 1), y + h, 0), .035, mat, None, 8) for i in range(n)]; [box(0, y + t, w + .1, .1, mat, .1) for t in (.05, h * .5, h - .05)]
@on('prison', 120, 170, 35)
def p_prison_cage():                           # someone stayed
    a = 1.5; box(0, .06, a + .15, .12, 'blackiron', a + .15); [sub(Rot(90 * k, 'Y') @ At(0, 0, a / 2), lambda: ironbars(a, 2.3, 7)) for k in range(4)]; sub(At(0, 2.35, 0) @ Rot(-90, 'X'), lambda: ironbars(a, a, 6, y=-a / 2)); ring(0, 2.6, .16, .04, 'blackiron')
    sub(At(-.1, 0, -.1) @ Rot(-25, 'Y'), lambda: (path([(0, .15, -.15), (0, .6, -.3), (.03, 1.05, -.2)], .07, 'oldbone'), [path([(0, y, -.25), (s * .28, y - .02, -.1), (s * .16, y - .1, .15)], .035, 'oldbone', .02) for y in (.55, .7, .85, 1.0) for s in (-1, 1)], skull('oldbone', .05, 1.35, .3, -.1), [(bonerod((s * .15, .18, -.1), (s * .3, .55, .3), .045), bonerod((s * .3, .55, .3), (s * .28, .12, .55), .04)) for s in (-1, 1)]))
@on('prison', 130, 130, 25)
def p_prison_stocks():
    [(rod((s * 1.0, -.1, 0), (s * 1.0, 2.1, 0), .12, 'darkwood', .11, 8), box(s * 1.0, .08, .3, .16, 'darkwood', .9)) for s in (-1, 1)]; box(0, 1.35, 2.1, .4, 'wood', .16); box(0, 1.78, 2.1, .4, 'wood', .16)
    [(sub(At(x, 1.565, .085), lambda: ball(0, 0, r, 'black', 0, (1, 1, .15))), ring(x, 1.565, r, .03, 'iron', .09)) for x, r in ((-.58, .12), (0, .2), (.58, .12))]; [box(x, 1.565, .1, .75, 'iron', .2) for x in (-.88, .88)]; sub(At(.88, 1.3, .16), lambda: (box(0, 0, .2, .2, 'bronze', .1), ring(0, .13, .07, .025, 'iron')))
@on('prison', 120, 200, 20, 30)
def p_prison_guillotine():
    [(box(s * .62, 1.95, .2, 3.9, 'darkwood', .24), box(s * .62, .1, .24, .2, 'darkwood', 1.5), sub(At(s * .62, .6, .42) @ Rot(-32, 'X'), lambda: box(0, 0, .13, 1.2, 'darkwood', .13))) for s in (-1, 1)]; box(0, 3.95, 1.7, .24, 'darkwood', .3); slab([(-.5, 3.35), (.5, 3.35), (.5, 2.55), (-.5, 2.95)], 'steel', .06, 0, .012); box(0, 3.38, 1.04, .26, 'iron', .2)
    slab([(-.5, 2.95), (.5, 2.55), (.5, 2.66), (-.5, 3.06)], 'bloodbone', .075, 0, .005); box(0, .72, 1.05, .34, 'wood', .2); box(0, 1.08, 1.05, .34, 'wood', .2); ball(0, .92, .19, 'black', .1, (1, 1, .12)); box(0, .62, .7, .1, 'wood', 1.4, -.8); rod((0, 3.5, 0), (0, 3.9, 0), .025, 'straw')
    sub(At(0, 0, .75), lambda: (lathe([(.3, 0), (.38, .4), (.34, .4), (.28, .1)], 'ashwood', 18), ball(0, .3, .29, 'gore', 0, (1, .3, 1))))
@on('prison', 110, 150, 15)
def p_prison_maiden():                         # open, so you can see the inside
    sub(At(-.1, 0, -.1), lambda: (lathe([(.62, 0), (.66, .1), (.6, .9), (.68, 1.6), (.5, 2.05), (.34, 2.2), (.36, 2.5), (.22, 2.75), (.01, 2.82)], 'blackiron', 24), box(0, 1.05, .8, 1.9, 'black', .3, .52, .06), [rod((x, y, .55), (x, y, .85), .035, 'iron', .004, 7) for x in (-.24, 0, .24) for y in (.35, .75, 1.15, 1.55)], relief(lambda X, Y: ell(X, Y, 0, 0, .24, .3, .16) - .15 * dent(X, Y, -.09, .05, .06, .03, 2) - .15 * dent(X, Y, .09, .05, .06, .03, 2) - .12 * dent(X, Y, 0, -.14, .09, .025, 2), 'iron', -.3, .3, -.35, .35, 90, .26, (0, 2.42))))
    sub(At(.55, 0, .35) @ Rot(-62, 'Y'), lambda: (slab([(0, .05), (.85, .05), (.85, 1.6), (.7, 1.95), (0, 2.0)], 'blackiron', .1, 0, .03), [rod((x, y, -.03), (x, y, -.34), .035, 'iron', .004, 7) for x in (.2, .45, .68) for y in (.35, .75, 1.15, 1.55)], [box(.42, y, .86, .1, 'iron', .13) for y in (.3, 1.0, 1.7)]))
@on('prison', 170, 110, 30)
def p_prison_rack():
    [box(0, .7, 2.9, .16, 'darkwood', .16, z) for z in (-.5, .5)]; [rod((x, 0, z), (x, .75, z), .09, 'darkwood', None, 8) for x in (-1.35, 1.35) for z in (-.5, .5)]; [box(x, .72, .16, .08, 'wood', 1.0) for x in np.arange(-.95, 1.0, .27)]
    for x in (-1.3, 1.3): sub(At(x, .92, 0) @ Rot(90, 'X'), lambda: (rod((0, -.7, 0), (0, .7, 0), .13, 'wood', None, 12), [rod((0, y, 0), (.42 * math.cos(a), y, .42 * math.sin(a)), .03, 'iron') for y in (.68,) for a in (.6, 2.2, 3.7, 5.3)]))
    [links([(s * 1.2, .98, z), (s * .75, .82, z)], .07) for s in (-1, 1) for z in (-.22, .22)]; [ring(s * .65, .84, .1, .03, 'iron', z, 90) for s in (-1, 1) for z in (-.22, .22)]
@on('prison', 170, 150, 45, 30)
def p_prison_wall():                           # what is left of a cell: bars in broken masonry
    def masonry(x, h):
        for r in range(int(h / .34)):
            for c in range(2): r % 2 and c and rng.random() < .15 or block(x + (c - .5) * .42 + (r % 2) * .06, r * .34, 0, .4, .32, .55, 'stone', .04)
    masonry(-1.35, 2.7); masonry(1.35, 1.6); sub(At(0, .05, 0), lambda: [rod((-.85 + .28 * i, 0, 0), (-.85 + .28 * i + (0, 0, .0, .22, -.1, 0, 0)[i], (2.3, 2.3, 2.2, 1.3, 1.7, 1.5, 1.4)[i], (0, 0, 0, .35, .12, 0, 0)[i]), .045, 'rust', None, 8) for i in range(7)]); box(-.3, 1.35, 1.7, .11, 'rust', .11); box(0, .12, 2.0, .12, 'rust', .12); rock(1.9, .6, .25, .8, 'stone'); rock(1.3, .8, .32, .7, 'stone'); links([(-1.35, 1.9, .3), (-1.32, 1.2, .36)], .08); ring(-1.31, 1.08, .12, .03, 'iron', .38)
@on('prison', 110, 110, 30)
def p_prison_block():                          # chopping block, axe still in it
    lathe([(.62, 0), (.56, .15), (.55, .7), (.58, .8), (.01, .8)], 'wood', 20); [ball(x, .8, r, 'gore', z, (1.1, .07, .9)) for x, z, r in ((.05, .1, .3), (.28, .2, .2), (-.2, .25, .14))]; [ball(.57 * math.cos(a), y, .07, 'gore', .57 * math.sin(a), (.8, k, .8)) for a, y, k in ((.5, .62, 2.6), (.75, .54, 3.6), (1.1, .66, 2))]; sub(At(-.12, 1.02, .05) @ Rot(-28, 'Y') @ Rot(-48, 'Z'), lambda: (rod((0, -.1), (0, 1.55), .055, 'darkwood'), slab([(-.1, .2), (-.35, .42), (-.52, .1), (-.42, -.3), (-.12, -.12), (.12, -.1), (.12, .2)], 'iron', .1, 0, .03))); sub(At(.75, .26, .55) @ Rot(-10, 'Y') @ Rot(20, 'Z'), lambda: skull('bone', 0, 0, .3, jaw=False))
@on('prison', 110, 70)
def p_prison_ball(): ball(-.5, .4, .42, 'blackiron', 0); ring(-.32, .72, .1, .03, 'iron', .15, 40, 'Y'); links([(-.25, .75, .2), (.05, .3, .45), (.3, .08, .6), (.8, .08, .3), (1.0, .08, -.1), (1.25, .08, .1)], .1); ring(1.35, .1, .19, .045, 'iron', .2, 75)
@on('prison', 100, 90)
def p_prison_bucket(): lathe([(.36, 0), (.48, .75), (.44, .75), (.34, .1)], 'ashwood', 14, smooth=False); [lathe([(r, y - .05), (r + .025, y - .04), (r + .025, y + .04), (r, y + .05)], 'rust', 24) for y, r in ((.15, .385), (.58, .46))]; ball(0, .6, .43, 'murk', 0, (1, .08, 1)); path([(math.cos(a) * .47, .75 + math.sin(a) * .32, .15 * math.sin(a)) for a in np.linspace(0, math.pi, 12)], .025, 'iron'); sub(At(.85, .1, .4), lambda: (lathe([(.32, 0), (.38, .1), (.34, .1), (.01, .04)], 'ashwood', 16), ball(.05, .12, .13, 'bread', 0, (1.3, .7, 1))))
@on('prison', 150, 70)
def p_prison_straw():
    pile(1.4, .9, .16, 'straw', 4)
    for _ in range(170): a, x, z = U_(0, 3.14), U_(-1.4, 1.4), U_(-.85, .85); (x / 1.5) ** 2 + (z / .95) ** 2 < 1 and rod((x, U_(.05, .2), z), (x + .4 * math.cos(a), U_(.05, .26), z + .4 * math.sin(a)), .016, 'straw' if _ % 4 else 'reed', None, 4)
    sub(At(-.6, .16, .1) @ Rot(20, 'Y') @ Rot(-90, 'X'), lambda: relief(lambda X, Y: .12 + .05 * np.sin(X * 9 + Y * 4) - .8 * np.maximum(np.abs(X) - .5, 0) - .8 * np.maximum(np.abs(Y) - .4, 0), 'cloth', -.7, .7, -.6, .6, 40, rough=.06))
@on('prison', 100, 56)
def p_prison_bones(): sub(At(-.4, .3, .1) @ Rot(-40, 'Y') @ Rot(14, 'Z'), lambda: skull('oldbone', 0, 0, .33)); bonerod((.0, .08, .4), (.9, .08, .2)); bonerod((.2, .08, -.3), (.8, .1, .35)); bonerod((-.8, .08, .6), (-.1, .08, .8), .045); [path([(.3 + .15 * i, .04, -.5), (.35 + .15 * i, .22, -.35), (.3 + .15 * i, .05, -.1)], .025, 'oldbone') for i in range(3)]

for _k, _all2 in SCENERY.items():
    _t = _all2 if 'scenery' in WANT or 'map_' + _k in WANT else {k: v for k, v in _all2.items() if k in WANT}
    if _t: keep_old(_t); sheet(_t, 'map_' + _k, .055, lambda k: 1, 900)
