# Renders every picture of the game in style A and packs them.
#   blender -b -P tools/assets.py -- [draft] [only name,name] [pack] [font]
# Pictures are kept in obj/spr, so one can be redone alone. Out come assets/atlas.png, assets/font.png and src/atlas.h.
# The game looks down at 30 degrees without perspective: one clay unit is U screen units wide.
import bpy, sys, os, math, random
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as K
from styles import Lump, plain, lin
K.ST = ST = K.S['A']; ROOT = K.ROOT; SPR = os.path.join(ROOT, 'obj', 'spr'); os.makedirs(SPR, exist_ok=True); os.makedirs(os.path.join(ROOT, 'assets'), exist_ok=True)
ARGS = K.ARGS; DRAFT = 'draft' in ARGS; ONLY = ARGS[ARGS.index('only') + 1].split(',') if 'only' in ARGS else None
U, PX = 80.0, 128.0; PIT = math.radians(30); BACK = Vector((0, -math.cos(PIT), math.sin(PIT))); UP = Vector((0, math.sin(PIT), math.cos(PIT)))
LAY = ['#6cc04a', '#f4b63a', '#e8604c', '#7a5bc4', '#35b8a6', '#e0609c']; HGT = [.8, .8, .8, .8, .8, 1.5]
WHITE, STEEL, GOLD, WOOD = '#f1efea', '#9ba0a5', '#f5c73d', '#a8703e'

def shot(name, at=(0, 0, 0), px=PX, samples=64):
    s = bpy.context.scene; at = Vector(at); xs, ys = [], []; bpy.context.view_layer.update()
    for o in s.objects:
        if o.type == 'MESH':
            n = len(o.data.vertices); a = np.empty(n * 3, np.float32); o.data.vertices.foreach_get('co', a); a = a.reshape(-1, 3) - np.array(at); xs += [a[:, 0].min(), a[:, 0].max()]; y = a @ np.array(UP); ys += [y.min(), y.max()]
    p = 5 / px; l, r, b, t = min(xs) - p, max(xs) + p, min(ys) - p, max(ys) + p; W, H = math.ceil((r - l) * px), math.ceil((t - b) * px); r = l + W / px; b = t - H / px
    cam = s.camera; cam.data.type = 'ORTHO'; cam.data.sensor_fit = 'HORIZONTAL'; cam.data.ortho_scale = r - l; cam.data.dof.use_dof = False
    cam.location = at + BACK * 40 + Vector((1, 0, 0)) * (l + r) / 2 + UP * (b + t) / 2; cam.rotation_euler = (-BACK).to_track_quat('-Z', 'Y').to_euler()
    q = s.render; q.resolution_x, q.resolution_y, q.resolution_percentage = W, H, 100; q.film_transparent = True; q.image_settings.color_mode = 'RGBA'; s.cycles.samples = 12 if DRAFT else samples; q.filepath = os.path.join(SPR, name + '.png'); bpy.ops.render.render(write_still=True)
    with open(os.path.join(SPR, name + '.txt'), 'w') as f: f.write(f'{l * U} {-t * U} {U / px}')
    print('SPRITE', name, W, H, flush=True)

def ball(p, r, col, M=None, mat=None, vox=None, dent=None, rot=(0, 0, 0)):
    l = Lump(); l.M = M or Matrix.Identity(4); l.ball(p, r, rot=rot); m = min(r) if hasattr(r, '__len__') else r; return l.done('ball', col, vox or max(.008, m * .11), mat=mat, dent=min(.02, m * .06) if dent is None else dent, size=max(.2, min(1, m * 2)), smooth=3)

def gub(p, s, col, w=1, h=1, hands=None, mouth=1, look=(0, 0), belly=None, eyes=2, extra=None, lean=0, brow=False, nub=0, fine=1, shut=False):
    g = Lump(); g.wob = .02 * fine if fine == 1 else 0; g.soft = 0 if fine == 1 else .022; M = g.M = Matrix.Translation(p) @ Matrix.Rotation(lean, 4, 'Y') @ Matrix.Diagonal((s * w, s * w, s * h, 1))
    g.ball((0, 0, .66), (.47, .42, .56)); g.ball((0, 0, .42), (.58, .50, .40))
    for q in (-1, 1): g.ball((q * .25, -.16, .09), (.19, .27, .11))
    if nub: g.tube([(0, 0, 1.15), (.02, .01, 1.30), (.09, 0, 1.42)], [.09, .055, .05]); g.ball((.11, 0, 1.46), .095)
    if nub == 2: g.tube([(-.1, 0, 1.12), (-.16, .01, 1.28), (-.26, 0, 1.36)], [.08, .055, .05]); g.ball((-.29, 0, 1.40), .095)
    for q, a in zip((-1, 1), hands or [(-.70, -.22, .36), (.70, -.22, .36)]):
        a = Vector(a); b = Vector((q * .40, -.05, .74)); e = (a + b) / 2 + Vector((q * .09, .03, .02)); g.tube([b, e, a], [.12, .10, .10]); g.ball(a, (.135, .135, .125)); g.tube([a, a + Vector((-q * .10, -.09, .06))], [.06, .05])
    mz = .60 if eyes == 2 else .52; mw, mh = {0: (.24, .028), 1: (.30, .085), 2: (.37, .20)}[mouth]; g.ball((0, -.50, mz), (mw, .26, mh), cut=True); B = belly or col
    g.paint = [((0, -.45, .30), (.33, .30, .22), B), ((0, -.50, mz), (mw + .010, .30, mh + .010), ST['dark'])]
    g.done('body', col, .019 * s * (.4 if fine < 1 else 1), size=max(.35, min(s, 1)), smooth=4 if fine == 1 else 10)
    if mouth:
        t = Lump(); t.M = M; t.ball((0, -.36, mz - mh * .75), (mw * .62, .13, mh * .42)); t.done('tongue', ST['acc'], .014 * s, dent=.004, size=.3)
        t = Lump(); t.M = M
        for i, x in enumerate((-.13, .10) if mouth == 1 else (-.26, -.13, .02, .15, .27)): y = -math.sqrt(max(.02, 1 - (x / .56) ** 2)) * .45; t.box((x, y + .02, mz - mh * (.75 - abs(x) * .9)), (.036, .025, .04 if mouth == 1 else .06 + .015 * (i % 2)), (0, .1 * (i % 3 - 1), 0), bev=.012)
        t.done('teeth', ST['pale'], .010 * s, dent=.003, size=.3, smooth=3)
    E = [((-.175, -.345, .90), .115), ((.175, -.345, .90), .102)] if eyes == 2 else [((0, -.34, .86), .185)]
    for c, r in E:
        c = Vector(c)
        if shut:                                    # lids down: a ball of skin with a dark lash line across it
            ball(c, r, col, M, vox=.012 * s, dent=.002); b = Lump(); b.M = M; b.tube([c + Vector((x * r * .85, -r * math.sqrt(max(.05, 1.10 - x * x * .72 - .16)), -r * (.42 - .30 * x * x))) for x in (-1, -.6, -.2, .2, .6, 1)], .020); b.done('lash', ST['dark'], .007 * s, dent=0, size=.3); continue
        ball(c, r, ST['pale'], M, vox=.012 * s, dent=.002); d = Vector((look[0], -1, look[1])).normalized(); ball(c + d * r * .80, r * .5, '#0c090c', M, plain('#0c090c', .12), .008 * s, 0)
        if brow: b = Lump(); b.M = M; q = -1 if c.x > 0 else 1; b.tube([c + Vector((-r * 1.1, -.03, r * (.80 + .35 * q))), c + Vector((r * 1.1, -.03, r * (.80 - .35 * q)))], .042); b.done('brow', col, .012 * s, dent=.004, size=.3)
    if extra: extra(M, s)
    return M

# ------------------------------------------------------------ what the eight sizes wear
def lumpy(M, s, col, f, vox=.016, mat=None, dent=.012): l = Lump(); l.M = M; f(l); l.done('part', col, vox * s, mat=mat, dent=dent, size=.4, smooth=3)
def hat(M, s): lumpy(M, s, '#f7d046', lambda l: (l.ball((0, -.02, 1.02), (.40, .38, .30)), l.cyl((0, -.06, .99), .50, .48, .06), l.box((0, -.02, 1.27), (.05, .30, .05)), l.box((0, 0, .70), (.7, .7, .27), cut=True)))
def horns(M, s): lumpy(M, s, ST['pale'], lambda l: [l.tube([(q * .24, 0, 1.08), (q * .36, -.02, 1.24), (q * .34, -.05, 1.42)], [.12, .08, .035]) for q in (-1, 1)])
def tufts3(M, s): lumpy(M, s, '#e23d4b', lambda l: [l.tube([(q * .08, 0, 1.14), (q * .16, 0, 1.32), (q * .30, -.02, 1.44)], [.08, .06, .03]) for q in (-1, 0, 1)])
def pothat(M, s): lumpy(M, s, '#d98a5c', lambda l: (l.cyl((0, 0, 1.30), .34, .24, .34), l.cyl((0, 0, 1.12), .40, .40, .09)))
def crown(M, s): lumpy(M, s, GOLD, lambda l: (l.cyl((0, 0, 1.17), .27, .31, .20), [l.tube([(math.cos(a) * .27, math.sin(a) * .27, 1.24), (math.cos(a) * .33, math.sin(a) * .33, 1.42)], [.075, .04]) for a in [i / 6 * math.tau + .26 for i in range(6)]], l.cyl((0, 0, 1.36), .20, .24, .3, cut=True)))
def cone(M, s): lumpy(M, s, '#e23d4b', lambda l: l.cyl((0, 0, 1.36), .34, .05, .62)); lumpy(M, s, GOLD, lambda l: (l.ball((0, 0, 1.70), .10), l.tube([(math.cos(a / 16 * math.tau) * .33, math.sin(a / 16 * math.tau) * .33, 1.08) for a in range(17)], .055)))
TIER = [('#58c58a', 1, .92, 2, None, 1), ('#f7d046', 1, 1, 2, None, 2), ('#f27ba5', 1.02, .98, 2, hat, 0), ('#ef8b3a', 1.06, 1, 2, horns, 0), ('#3fc3c9', 1, 1.05, 1, tufts3, 0), ('#9a78e0', 1.1, .96, 2, pothat, 0), ('#e8604c', 1.08, 1.04, 2, crown, 0), ('#eef0f6', 1.16, 1.05, 2, cone, 0)]
POSE = [[(-.70, -.22, .36), (.70, -.22, .36)], [(-.74, -.24, .98), (.72, -.26, .50)], [(-.70, -.26, .50), (.76, -.22, 1.0)]]

J = {}
def job(name): return lambda f: J.__setitem__(name, f)
def star(p, r, col, M=None): l = Lump(); l.M = M or Matrix.Identity(4); [l.tube([p, (p[0] + math.sin(a) * r, p[1], p[2] + math.cos(a) * r)], [r * .36, r * .14]) for a in [i / 5 * math.tau for i in range(5)]]; l.done('star', col, r * .06, dent=.01, size=.3)
def pot(p, s, col, crack=False):
    l = Lump(); l.M = Matrix.Translation(p) @ Matrix.Scale(s, 4); l.ball((0, 0, .34), (.33, .33, .30)); l.cyl((0, 0, .06), .19, .24, .12); l.cyl((0, 0, .68), .15, .22, .2); l.cyl((0, 0, .75), .13, .16, .5, cut=True)
    if crack: [l.box((x, -.3, z), (.022, .25, .11), (0, a, 0), cut=True) for x, z, a in ((-.05, .62, .5), (.02, .45, -.6), (-.04, .28, .6), (.10, .40, -1.2))]
    l.done('pot', col, .018 * s, dent=.018, size=.4, smooth=3)

for i, (c, w, h, ey, ex, nub) in enumerate(TIER):
    for f in range(3): J[f'g{i + 1}_{f}'] = lambda i=i, f=f, c=c, w=w, h=h, ey=ey, ex=ex, nub=nub: (gub((f * .41, 0, 0), .75, c, w, h, POSE[f], (0, 1, 1)[f] if i % 2 else (1, 0, 1)[f], ((.15, 0), (-.3, .15), (.35, -.1))[f], eyes=ey, extra=ex, lean=(0, -.07, .07)[f], nub=nub), shot(f'g{i + 1}_{f}', (f * .41, 0, 0)))
def player(f):
    o = Vector((f * .37, 0, 0)); k = .92; lean = (0, .06, 0, -.06)[f]; hand = Vector((.80, -.34 , .72 + .03 * (f % 2))); M = gub(o + Vector((-1.26, .42, 0)), k, '#3fa7e0', hands=[(-.70, -.24, (.42, .60, .74, .56)[f]), hand], belly='#bfe6f7', look=(.45, -.25), mouth=(1, 0, 1, 0)[f], lean=lean, nub=1)
    b = o + Vector((0, 0, .06)); h = M @ hand; a = h + (h - b) * .42
    l = Lump(); l.tube([a, b + Vector((0, 0, .05))], .040); l.done('pole', WOOD, .014, dent=.006, size=.4)
    l = Lump(); l.M = Matrix.Translation(b); l.box((.02, 0, .07), (.035, .34, .13), (0, -.35, 0), bev=.02); l.done('blade', STEEL, .014, mat=plain(STEEL, .32, 1), dent=.006, size=.4); shot(f'player_{f}', o)
for f in range(4): J[f'player_{f}'] = lambda f=f: player(f)

def slab(i):
    random.seed(20 + i); h = HGT[i]; X, Y = 3.6, 2.5; l = Lump(); l.box((0, 0, -h / 2), (X, Y, h / 2 + .01), bev=.10)
    if i == 5: l.box((0, -2.2, -.80), (1.45, 1.9, .56), cut=True, bev=.30)
    if i == 5: l.box((-2.6, -2.5, -.75), (.50, .5, .32), cut=True, bev=.2); l.box((2.6, -2.5, -.75), (.50, .5, .32), cut=True, bev=.2)
    l.done('slab', LAY[i], .034, smooth=5); F = -Y - .02
    def nug(x, z, r, c): ball((x, F, z), (r * 1.15, r * .7, r), c, rot=(0, x, 0))
    if i == 0:                                      # worms and pebbles
        for x, q in ((-2.3, 1), (1.5, -1)): l = Lump(); l.tube([(x + (k / 24 - .5) * .95 * q, F - .03, -.42 + math.sin(k / 24 * 11) * .11) for k in range(25)], [.050 + .022 * min(1, k / 6) for k in range(25)]); l.done('worm', '#f27ba5', .012, dent=.005, size=.3); [ball((x + .475 * q + e * .04, F - .10, -.42 + math.sin(11) * .11 + .03), .022, '#0c090c', dent=0) for e in (-1, 1)]
        for x, z, r in ((-3.1, -.5, .10), (-.7, -.35, .12), (.35, -.55, .09), (2.9, -.4, .13)): nug(x, z, r, WHITE)
    if i == 1:
        for x, z, r, c in ((-3.0, -.35, .13, WHITE), (-2.1, -.55, .10, '#f27ba5'), (-1.0, -.38, .16, '#ef8b3a'), (.1, -.52, .10, WHITE), (1.0, -.36, .13, '#58c58a'), (2.0, -.5, .16, '#ef8b3a'), (3.0, -.4, .11, '#f27ba5')): nug(x, z, r, c)
    if i == 2:                                      # old bones
        for x, a in ((-2.1, .3), (1.9, -.35)): l = Lump(); d = Vector((math.cos(a), 0, math.sin(a))); n = Vector((-d.z, 0, d.x)); c = Vector((x, F, -.42)); l.tube([c - d * .42, c + d * .42], .062); [l.ball(c + d * .44 * q + n * .075 * w, .095) for q in (-1, 1) for w in (-1, 1)]; l.done('bone', ST['pale'], .014, dent=.008, size=.3)
        l = Lump(); l.ball((0, F, -.36), (.26, .16, .22)); l.box((0, F, -.56), (.13, .10, .08), bev=.03); [l.ball((q * .10, F - .14, -.36), (.065, .08, .075), cut=True) for q in (-1, 1)]; l.paint = [((q * .10, F - .14, -.36), (.075, .10, .085), ST['dark']) for q in (-1, 1)]; l.done('skull', ST['pale'], .012, dent=.006, size=.3)
    if i == 3:                                      # crystals
        for x, c in ((-2.4, '#3fc3c9'), (-.3, '#f7d046'), (2.0, '#f27ba5')):
            for a, s, u in ((-.35, .75, -.21), (.05, 1.2, 0), (.42, .8, .22)): l = Lump(); l.M = Matrix.Translation((x + u, F, -.66 + abs(u) * .1)) @ Matrix.Rotation(a, 4, 'Y'); l.cyl((0, 0, .17 * s), .095 * s, .095 * s, .34 * s); l.cyl((0, 0, .40 * s), .095 * s, .01, .14 * s); l.done('crystal', c, .013, dent=.006, size=.3, smooth=2)
    if i == 4:                                      # shells
        for x, c in ((-2.5, '#f27ba5'), (.2, WHITE), (2.4, '#ef8b3a')): l = Lump(); l.tube([(x + math.cos(a) * r, F - .02, -.42 + math.sin(a) * r) for a, r in [(k * .42, .27 * (1 - k / 30) ** 1.1 + .02) for k in range(27)]], [.085 * (1 - k / 40) for k in range(27)]); l.done('shell', c, .013, dent=.006, size=.3)
        for x in (-1.2, 1.3): star((x, F - .02, -.42), .22, '#f7d046')
    if i == 5:
        for x, c in ((-2.6, '#f7d046'), (2.6, '#58c58a')): gub((x, -2.35, -1.06), .36, c, nub=1, look=(-x * .1, 0))
    shot(f'slab{i}', (0, 0, 0))
for i in range(6): J[f'slab{i}'] = lambda i=i: slab(i)

def tuft(v):
    random.seed(v); l = Lump()
    for k in range(4 + v % 2): a = random.uniform(0, 6.28); h = random.uniform(.20, .34); l.tube([(math.cos(a) * .03, math.sin(a) * .03, 0), (math.cos(a) * .08, math.sin(a) * .08, h * .6), (math.cos(a) * .17, math.sin(a) * .17, h)], [.062, .050, .026])
    l.done('tuft', WHITE, .013, dent=.008, smooth=2, size=.3); shot(f'tuft{v}')
for v in range(4): J[f'tuft{v}'] = lambda v=v: tuft(v)
def curl(v):
    l = Lump(); random.seed(v)
    if v < 2: [l.ball((math.cos(f * 7.5) * .13 * (1 - f * .72), 0, .13 + math.sin(f * 7.5) * .13 * (1 - f * .72)), (.03, .11, .03), sub=2) for f in [i / 29 for i in range(30)]]
    else: [l.ball((random.uniform(-.06, .06), random.uniform(-.06, .06), random.uniform(-.05, .05)), random.uniform(.07, .10)) for _ in range(3)]
    l.done('curl', WHITE, .012, dent=.01, size=.3, smooth=2); shot(f'crumb{v}')
for v in range(4): J[f'crumb{v}'] = lambda v=v: curl(v)

def kiln(f):
    l = Lump(); l.ball((0, 0, .50), (.92, .80, .78)); l.cyl((0, 0, .20), .95, .95, .40); l.cyl((.12, .1, 1.32), .20, .17, .40); l.cyl((.12, .1, 1.45), .11, .11, .4, cut=True); l.box((0, -.8, .30), (.33, .8, .26), cut=True); l.ball((0, -.5, .55), (.33, .85, .25), cut=True); l.done('kiln', '#d98a5c', .024, size=.7, smooth=3)
    l = Lump(); [l.box((math.cos(a) * .44, -.78, .42 + math.sin(a) * .40), (.09, .09, .062), (0, -a, 0), bev=.015) for a in [math.pi * i / 8 for i in range(9)]]; l.done('bricks', ST['pale'], .016, dent=.012, size=.4)
    if f:
        random.seed(f); l = Lump()
        for i in range(7): x = -.24 + i * .08; h = random.uniform(.16, .42); l.tube([(x, -.42, .06), (x + random.uniform(-.04, .04), -.44, .06 + h * .6), (x + random.uniform(-.06, .06), -.46, .06 + h)], [.085, .06, .02])
        l.done('fire', '#ff7a1e', .016, mat=plain('#ff5a10', .6, 0, 7), dent=0); q = bpy.data.lights.new('f', 'POINT'); q.color = (1, .42, .12); q.energy = 26 + f * 7; q.shadow_soft_size = .12; o = bpy.data.objects.new('f', q); o.location = (0, -.62, .42); bpy.context.scene.collection.objects.link(o)
    else: l = Lump(); [l.tube([(x, -.45, .10), (x + .3, -.52, .12)], .055) for x in (-.24, -.05)]; l.done('logs', WOOD, .014, dent=.008, size=.3)
    shot(f'kiln{f}')
for f in range(4): J[f'kiln{f}'] = lambda f=f: kiln(f)
GLAZE = ['#6cc04a', '#f5b52e', '#ee6a52', '#8a63d2', '#46aee6', '#f4efe4']
for i, c in enumerate(GLAZE): J[f'pot{i}'] = lambda i=i, c=c: (pot((0, 0, 0), 1.0, c), shot(f'pot{i}'))
J['potraw'] = lambda: (pot((0, 0, 0), 1.0, '#c98d66'), shot('potraw'))
def shard():
    for p, a, s in (((-.16, 0, .16), .5, 1), ((.17, -.1, .13), -.7, .85), ((.02, .12, .36), .2, .8)): l = Lump(); l.M = Matrix.Translation(p) @ Matrix.Rotation(a, 4, 'Y') @ Matrix.Rotation(.5, 4, 'X') @ Matrix.Scale(s, 4); l.cyl((0, 0, 0), .24, .06, .30); l.box((0, .16, 0), (.3, .13, .3), cut=True); l.done('shard', '#d98a5c', .012, dent=.008, size=.3, smooth=2)
    shot('shard')
J['shard'] = shard
def bite():
    l = Lump(); l.ball((0, 0, .32), (.34, .34, .32)); [l.ball((x, -.12, z), (.13, .5, .13), cut=True) for x, z in ((.13, .66), (.24, .50), (.30, .31))]; l.done('bite', '#f27ba5', .013, dent=.012, size=.3); shot('bite')
J['bite'] = bite
J['star'] = lambda: (star((0, 0, .35), .36, GOLD), shot('star'))

GIANT = '#ef8b3a'
for f, (m, h, lk) in enumerate(((0, [(-.72, -.24, .34), (.72, -.24, .34)], (0, -.1)), (2, [(-.76, -.24, .48), (.76, -.24, .48)], (0, .5)), (1, [(-.74, -.26, .42), (.70, -.30, .52)], (.3, .1)))): J[f'giant{f}'] = lambda f=f, m=m, h=h, lk=lk: (gub((f * .4, 0, 0), .88, GIANT, 1.12, .92, h, m, lk, brow=True), shot(f'giant{f}', (f * .4, 0, 0)))
J['sleep'] = lambda: (gub((0, 0, 0), .88, GIANT, 1.12, .92, [(-.72, -.24, .34), (.72, -.24, .34)], 1, shut=True), shot('sleep'))
for f, m in enumerate((2, 0, 1)): J[f'big{f}'] = lambda f=f, m=m: (gub((f * .4, 0, 0), 1.0, GIANT, 1.15, 1, [(-.82, -.30, .80), (.82, -.30, .80)], m, (0, -.3 if f == 0 else .2), brow=True, fine=.3), shot(f'big{f}', (f * .4, 0, 0), 520, 40))

PLAN = ['#6cc04a', '#f27ba5', '#f7d046', '#8fd3f2', '#e8604c', '#9a78e0']
def planet(i):
    random.seed(i + 3); r = [.44, .33, .40, .43, .42, .46][i]; l = Lump(); l.ball((0, 0, 0), r, sub=4)
    if i in (1, 5): [l.ball(Vector((random.uniform(-1, 1), -random.uniform(.4, 1), random.uniform(-.8, 1))).normalized() * r * 1.06, r * random.uniform(.14, .27), cut=True) for _ in range(7)]
    l.done('planet', PLAN[i], .014, size=.5)
    if i == 0: [ball(Vector(d).normalized() * r * .96, (r * a, r * a, r * a * .7), '#3fa7e0', dent=.01) for d, a in (((-.5, -.8, .4), .38), ((.6, -.8, -.1), .32), ((-.1, -.8, -.7), .30))]; l = Lump(); [l.tube([(x, -.05, r * .92), (x * 1.5, -.05, r * 1.2)], [.05, .025]) for x in (-.09, 0, .1)]; l.done('grass', '#3f9440', .012, dent=.004, size=.3)
    if i == 2: l = Lump(); l.M = Matrix.Rotation(.25, 4, 'X') @ Matrix.Rotation(.3, 4, 'Y'); l.tube([(math.cos(a / 28 * math.tau) * r * 1.6, math.sin(a / 28 * math.tau) * r * 1.6, 0) for a in range(29)], r * .13); l.done('ring', WHITE, .014, size=.4)
    if i == 3: l = Lump(); l.ball((0, 0, r * .62), (r * .84, r * .84, r * .45)); l.done('ice', WHITE, .014, size=.4); [ball(Vector(d).normalized() * r * .97, r * .16, WHITE, dent=.005) for d in ((-.6, -.8, -.2), (.5, -.8, -.3), (0, -.8, -.7))]
    if i == 4: [ball(Vector(d).normalized() * r * .93, r * a, '#ffb52e', mat=plain('#ff8a1e', .5, 0, 1.6), dent=.01) for d, a in (((-.4, -.8, .4), .26), ((.55, -.8, .1), .20), ((0, -.8, -.5), .30), ((.2, -.8, .75), .16))]
    shot(f'planet{i}')
for i in range(6): J[f'planet{i}'] = lambda i=i: planet(i)

# the giant's six organs
def organ(n, f): J[n] = lambda: (f(), shot(n))
def o_mouth(): l = Lump(); l.ball((0, 0, .3), (.42, .22, .28)); l.ball((0, -.2, .3), (.31, .2, .15), cut=True); l.paint = [((0, -.2, .3), (.32, .21, .16), ST['dark'])]; l.done('m', '#e8604c', .014, dent=.01, size=.3); t = Lump(); [t.box((x, -.14, z), (.045, .03, .05), bev=.012) for x in (-.15, -.03, .10) for z in (.40, .19)]; t.done('t', ST['pale'], .010, dent=.003, size=.3)
def o_throat(): l = Lump(); l.tube([(-.06, 0, .72), (-.04, 0, .45), (.05, 0, .2), (.04, 0, .06)], [.19, .13, .13, .17]); l.ball((-.06, 0, .84), (.12, .12, .12), cut=True); [l.tube([(math.cos(a) * .15 + x, math.sin(a) * .15, z) for a in [k / 10 * math.tau for k in range(11)]], .035) for x, z in ((-.03, .44), (.02, .32), (.05, .20))]; l.done('t', '#f27ba5', .013, dent=.01, size=.3)
def o_stomach(): l = Lump(); l.tube([(-.16, 0, .74), (-.14, 0, .56), (.02, 0, .36), (.10, 0, .24), (-.12, 0, .16), (-.30, 0, .20)], [.075, .10, .23, .21, .13, .07]); l.done('s', '#f0a090', .013, dent=.014, size=.3)
def o_liver(): l = Lump(); l.ball((-.12, 0, .34), (.32, .2, .24)); l.ball((.20, 0, .40), (.26, .16, .15)); l.done('l', '#8e4034', .013, dent=.014, size=.3); ball((-.02, -.16, .18), (.08, .07, .12), '#58c58a')
def o_heart(): l = Lump(); l.ball((-.15, 0, .46), (.21, .19, .20)); l.ball((.15, 0, .46), (.21, .19, .20)); l.tube([(0, 0, .40), (0, 0, .10)], [.27, .05]); l.tube([(.05, 0, .6), (.10, 0, .78), (.24, 0, .82)], .065); l.done('h', '#e23d4b', .013, dent=.012, size=.3)
def o_brain():
    l = Lump()
    for q in (-1, 1):
        l.ball((q * .18, 0, .36), (.20, .27, .27))
        for z in (.18, .31, .44, .56): P = [(q * (.07 + k * .055), z + math.sin(k * 1.9 + z * 12) * .035) for k in range(6)]; l.tube([(x, -.28 * math.sqrt(max(.03, 1 - ((x - q * .18) / .23) ** 2 - ((y - .36) / .30) ** 2)), y) for x, y in P], .040)
    l.tube([(0, .05, .2), (.02, .02, .02)], [.08, .05]); l.done('b', '#f5a0bc', .010, dent=.004, size=.3, smooth=2)
for n, f in (('org0', o_mouth), ('org1', o_throat), ('org2', o_stomach), ('org3', o_liver), ('org4', o_heart), ('org5', o_brain)): organ(n, f)
def gear(): l = Lump(); l.cyl((0, 0, 0), .26, .26, .16); [l.box((math.cos(a) * .30, math.sin(a) * .30, 0), (.075, .065, .08), (0, 0, a), bev=.02) for a in [i / 8 * math.tau for i in range(8)]]; l.cyl((0, 0, 0), .11, .11, .5, cut=True); l.M = Matrix.Identity(4); l.b.transform(Matrix.Rotation(math.radians(60), 4, 'X')); l.cut.transform(Matrix.Rotation(math.radians(60), 4, 'X')); l.done('gear', '#9ba4b0', .012, dent=.008, size=.3); shot('gear')
J['gear'] = gear
def scraper(): l = Lump(); l.tube([(.30, 0, .72), (-.18, 0, .16)], .045); l.done('p', WOOD, .012, dent=.006, size=.3); l = Lump(); l.box((-.22, 0, .11), (.045, .26, .12), (0, .7, .5), bev=.02); l.done('b', STEEL, .012, mat=plain(STEEL, .32, 1), dent=.004, size=.3); shot('scraper')
J['scraper'] = scraper
def ending(): ball((0, 0, 0), 1.0, PLAN[0], vox=.03, dent=.05); [ball(Vector(d).normalized() * .82, (.42, .42, .42), c, dent=.05, vox=.025) for d, c in (((-.7, -.6, .4), PLAN[1]), ((.7, -.7, .2), PLAN[2]), ((.1, -.9, -.6), PLAN[3]), ((-.2, -.7, .85), PLAN[4]), ((-.75, -.7, -.45), PLAN[5]), ((.65, -.6, .75), '#3fa7e0'))]; shot('allball', (0, 0, 0), 220)
J['allball'] = ending

if 'pack' not in ARGS and 'font' not in ARGS:
    for n, f in J.items():
        if ONLY and not any(n.startswith(o) for o in ONLY): continue
        K.PRNG = np.random.default_rng(sum(ord(c) * (i + 3) ** 2 for i, c in enumerate(n))); K.DRAFT = DRAFT; K.studio(); f()

# ------------------------------------------------------------ packing
def readpng(p): im = bpy.data.images.load(p); im.colorspace_settings.name = 'Non-Color'; im.alpha_mode = 'CHANNEL_PACKED'; W, H = im.size; a = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); return a.reshape(H, W, 4)[::-1]
def writepng(p, a): H, W = a.shape[:2]; im = bpy.data.images.new('o', W, H, alpha=True); im.colorspace_settings.name = 'Non-Color'; im.alpha_mode = 'CHANNEL_PACKED'; im.pixels.foreach_set(a[::-1].astype(np.float32).ravel()); im.filepath_raw = p; im.file_format = 'PNG'; im.save(); print('WROTE', p, W, H, flush=True)
def pack():
    W = 4096; it = []
    for n in J:
        p = os.path.join(SPR, n + '.png')
        if not os.path.exists(p): print('MISSING', n); continue
        a = readpng(p); l, t, k = map(float, open(p[:-4] + '.txt').read().split()); ys, xs = np.where(a[..., 3] > .02); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1; it.append((n, a[y0:y1, x0:x1], l + x0 * k, t + y0 * k, k))
    pos, x, y, row = {}, 4, 4, 0
    for q in sorted(it, key=lambda q: -q[1].shape[0]):
        h, w = q[1].shape[:2]
        if x + w + 4 > W: x = 4; y += row + 8; row = 0
        pos[q[0]] = (x, y); x += w + 8; row = max(row, h)
    H = (y + row + 4 + 63) // 64 * 64; sheet = np.zeros((H, W, 4), np.float32); L = ['// atlas.h - written by tools/assets.py: where each picture is, and where its anchor is in screen units.', '#pragma once', 'struct Spr { short x, y, w, h; float ox, oy, k; };', f'static const int ATLAS_W = {W}, ATLAS_H = {H};', 'enum { ' + ', '.join('SP_' + q[0].upper() for q in it) + ', SP_COUNT };', 'static const Spr SPR[SP_COUNT] = {']
    for n, a, l, t, k in it: x, y = pos[n]; h, w = a.shape[:2]; sheet[y:y + h, x:x + w] = a; L.append(f'    {{ {x}, {y}, {w}, {h}, {l:.3f}f, {t:.3f}f, {k:.5f}f }}, // {n}')
    q = np.ones((1024, 1024, 4), np.float32); q[..., :3] = K.F.gray(1024)[..., None]; writepng(os.path.join(ROOT, 'assets', 'prints.png'), q)       # the same fingerprints for the panel, see quad.frag
    writepng(os.path.join(ROOT, 'assets', 'atlas.png'), sheet); open(os.path.join(ROOT, 'src', 'atlas.h'), 'w').write('\n'.join(L + ['};', '']))

# ------------------------------------------------------------ "Coil", the game's own letters: every one is a rolled string of clay. L: a line through points, A: an arc (middle, radii, from, to)
C6 = 'A 2.7 3.3 2.7 3.3 0 360'
G = {'A': 'L 0 0 3.2 10 6.4 0|L 1.2 3.4 5.2 3.4', 'B': 'L 2.8 10 0 10 0 0 2.9 0|A 2.8 7.7 2.5 2.3 90 -90|L 0 5.4 2.8 5.4|A 2.9 2.7 3 2.7 90 -90', 'C': 'A 3.6 5 3.6 5 48 312', 'D': 'L 2.2 0 0 0 0 10 2.2 10|A 2.2 5 4.2 5 90 -90', 'E': 'L 5.2 10 0 10 0 0 5.2 0|L 0 5.2 4.2 5.2', 'F': 'L 5.2 10 0 10 0 0|L 0 5.2 4.2 5.2',
 'G': 'A 3.6 5 3.6 5 48 350|L 7.1 4.5 4.2 4.5', 'H': 'L 0 0 0 10|L 6 0 6 10|L 0 5.1 6 5.1', 'I': 'L 0 0 0 10', 'J': 'L 4.2 10 4.2 2.6|A 2.1 2.6 2.1 2.6 0 -165', 'K': 'L 0 0 0 10|L 5.6 10 .2 4.2|L 2 6 6 0', 'L': 'L 0 10 0 0 5 0', 'M': 'L 0 0 .5 10 4 3.6 7.5 10 8 0', 'N': 'L 0 0 0 10 6 0 6 10', 'O': 'A 3.8 5 3.8 5 0 360',
 'P': 'L 0 0 0 10 2.8 10|A 2.8 7.2 2.8 2.8 90 -90|L 2.8 4.4 0 4.4', 'Q': 'A 3.8 5 3.8 5 0 360|L 4.6 2.6 7.4 -.8', 'R': 'L 0 0 0 10 2.8 10|A 2.8 7.2 2.8 2.8 90 -90|L 0 4.4 2.8 4.4 6 0', 'S': 'A 3 7.5 2.7 2.5 35 270|A 3 2.5 2.9 2.5 90 -145', 'T': 'L 0 10 6.6 10|L 3.3 10 3.3 0', 'U': 'L 0 10 0 3.2|A 3.1 3.2 3.1 3.2 180 360|L 6.2 3.2 6.2 10', 'V': 'L 0 10 3.2 0 6.4 10', 'W': 'L 0 10 2 0 4.4 7 6.8 0 8.8 10', 'X': 'L 0 0 6 10|L 0 10 6 0', 'Y': 'L 0 10 3.1 5 6.2 10|L 3.1 5 3.1 0', 'Z': 'L 0 10 5.8 10 0 0 5.8 0',
 'a': C6 + '|L 5.4 6.6 5.4 0', 'b': C6 + '|L 0 10 0 0', 'c': 'A 2.8 3.3 2.8 3.3 50 310', 'd': C6 + '|L 5.4 10 5.4 0', 'e': 'A 2.8 3.3 2.8 3.3 0 312|L .2 3.3 5.6 3.3', 'f': 'A 3.2 7.8 1.9 2.2 40 180|L 1.3 7.8 1.3 0|L 0 6.2 3.3 6.2', 'g': C6 + '|L 5.4 6.6 5.4 -.8|A 2.8 -.8 2.6 2.5 0 -155', 'h': 'L 0 10 0 0|A 2.5 4.1 2.5 2.5 180 0|L 5 4.1 5 0', 'i': 'L 0 6.4 0 0|L 0 9.7 0 9.7', 'j': 'L 2 6.4 2 -1.2|A .4 -1.2 1.6 2 0 -110|L 2 9.7 2 9.7',
 'k': 'L 0 10 0 0|L 4.4 6.6 .2 2.6|L 1.7 4.1 4.8 0', 'l': 'L 0 10 0 1.5|A 1.5 1.5 1.5 1.5 180 275', 'm': 'L 0 6.6 0 0|A 2.05 4.5 2.05 2.1 180 0|L 4.1 4.5 4.1 0|A 6.15 4.5 2.05 2.1 180 0|L 8.2 4.5 8.2 0', 'n': 'L 0 6.6 0 0|A 2.5 4.1 2.5 2.5 180 0|L 5 4.1 5 0', 'o': 'A 2.9 3.3 2.9 3.3 0 360', 'p': C6 + '|L 0 6.6 0 -3.3', 'q': C6 + '|L 5.4 6.6 5.4 -3.3', 'r': 'L 0 6.6 0 0|A 2.3 4.3 2.3 2.3 180 55', 's': 'A 2.3 4.95 2.0 1.65 35 270|A 2.3 1.65 2.2 1.65 90 -145', 't': 'L 1.4 9 1.4 1.6|A 3 1.6 1.6 1.6 180 300|L 0 6.4 3.5 6.4',
 'u': 'L 0 6.6 0 2.5|A 2.5 2.5 2.5 2.5 180 360|L 5 6.6 5 0', 'v': 'L 0 6.6 2.6 0 5.2 6.6', 'w': 'L 0 6.6 1.8 0 3.8 5 5.8 0 7.6 6.6', 'x': 'L 0 0 4.8 6.6|L 0 6.6 4.8 0', 'y': 'L 0 6.6 2.7 .3|L 5.4 6.6 2.4 -2.8 .8 -3.2', 'z': 'L 0 6.6 4.8 6.6 0 0 4.8 0',
 '0': 'A 3 5 3 5 0 360', '1': 'L 1 8 3.2 10 3.2 0', '2': 'A 3 7.2 2.8 2.8 160 -38|L 5.2 5.5 .1 0 6 0', '3': 'A 2.8 7.6 2.5 2.4 150 -90|A 2.8 2.6 2.9 2.6 90 -150', '4': 'L 4.5 0 4.5 10 0 3 6.2 3', '5': 'L 5.2 10 .9 10 .5 5.4|A 2.8 3.2 2.9 3.2 142 -145', '6': 'A 3 3.1 2.9 3.1 0 360|A 5 3.4 4.9 6.6 180 98', '7': 'L 0 10 5.8 10 2 0', '8': 'A 3 7.6 2.3 2.4 0 360|A 3 2.6 2.9 2.6 0 360', '9': 'A 3 6.9 2.9 3.1 0 360|A 1 6.6 4.9 6.6 0 -82',
 '.': 'L 0 0 0 0', ',': 'L .5 0 -.1 -1.8', ':': 'L 0 .6 0 .6|L 0 5.6 0 5.6', ';': 'L .5 0 -.1 -1.8|L .4 5.6 .4 5.6', '!': 'L 0 10 0 3.6|L 0 0 0 0', '?': 'A 2.5 7.5 2.5 2.5 165 -60|L 3.7 5.3 2.5 4.4 2.5 3.4|L 2.5 0 2.5 0', "'": 'L 0 10 0 8', '"': 'L 0 10 0 8|L 2.6 10 2.6 8', '(': 'A 4.5 4.5 4.5 7.5 125 235', ')': 'A -2.4 4.5 4.5 7.5 55 -55', '+': 'L 0 4.6 5.6 4.6|L 2.8 7.4 2.8 1.8', '-': 'L 0 4.4 3.6 4.4', '=': 'L 0 6 5.4 6|L 0 2.8 5.4 2.8', '/': 'L 0 -1 4.4 10.6', '%': 'A 1.5 8.2 1.5 1.8 0 360|A 7 1.8 1.5 1.8 0 360|L 1.6 0 6.9 10', '&': 'L 7 0 1.4 6.6|A 2.9 8 1.8 2 200 -40|L 4.3 6.7 1.2 4.6|A 2.6 2.5 2.6 2.5 150 330|L 4.8 1.2 6.8 4.6', '*': 'L 2 9.8 2 5.8|L .2 8.8 3.8 6.8|L 3.8 8.8 .2 6.8', '>': 'L 0 8 4.4 4.6 0 1.2', '<': 'L 4.4 8 0 4.6 4.4 1.2', '_': 'L 0 -1.5 5 -1.5'}
def font():
    k, pad, W = 5.0, 3.4, 1024; X, Y, RH = 0, 0, int(21 * k); cells = []; rows = []
    for c in map(chr, range(33, 127)):
        if c not in G: continue
        segs = []; pts = []
        for s in G[c].split('|'):
            v = list(map(float, s[1:].split()))
            if s[0] == 'L': P = np.array(v).reshape(-1, 2)
            else: a = np.radians(np.linspace(v[4], v[5], 40)); P = np.stack([v[0] + np.cos(a) * v[2], v[1] + np.sin(a) * v[3]], 1)
            segs += list(zip(P[:-1], P[1:])); pts.append(P)
        P = np.vstack(pts); lo, hi = P[:, 0].min(), P[:, 0].max(); wide = hi - lo
        if c.isdigit(): lo, wide = (lo + hi) / 2 - 3.05, 6.1             # all digits as wide as each other, or counters jump about
        w = int((wide + 2 * pad) * k)
        if X + w > W: X = 0; Y += RH
        gx = lo - pad + (np.arange(w) + .5) / k; gy = 13.6 - (np.arange(RH) + .5) / k; gx, gy = np.meshgrid(gx, gy); d = np.full(gx.shape, 99.)
        for a, b in segs: u = b - a; q = max(u @ u, 1e-9); t = np.clip(((gx - a[0]) * u[0] + (gy - a[1]) * u[1]) / q, 0, 1); d = np.minimum(d, np.hypot(gx - a[0] - t * u[0], gy - a[1] - t * u[1]))
        cells.append((X, Y, np.clip(.5 + (1.0 - d) / 4.4, 0, 1))); rows.append((ord(c), X, Y, w, wide)); X += w
    H = Y + RH; sheet = np.ones((H, W, 4), np.float32)
    for x, y, a in cells: sheet[y:y + a.shape[0], x:x + a.shape[1], :3] = a[..., None]
    writepng(os.path.join(ROOT, 'assets', 'font.png'), sheet); g = {r[0]: r for r in rows}
    with open(os.path.join(ROOT, 'src', 'coil.h'), 'w') as f:
        f.write(f'// coil.h - written by tools/assets.py: the Coil letters. Place in the sheet, and width in tenths of a capital letter.\n#pragma once\nstruct CoilG {{ short x, y, w; float wide; }};\nstatic const int COIL_W = {W}, COIL_H = {H}, COIL_RH = {RH}; static const float COIL_K = {k}f, COIL_PAD = {pad}f;\nstatic const CoilG COIL[95] = {{\n')
        for c in range(32, 127): r = g.get(c); f.write(f'    {{ {r[1]}, {r[2]}, {r[3]}, {r[4]:.2f}f }}, // {chr(c) if chr(c) != chr(92) else "backslash"}\n' if r else '    { 0, 0, 0, 2.6f },\n')
        f.write('};\n')
if 'font' in ARGS or not ONLY: font()
if 'font' not in ARGS: pack()
