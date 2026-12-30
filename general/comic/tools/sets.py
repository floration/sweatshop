# sets.py - the places of the comic: the TALL ORDER diner inside and outside, and small sets for what the suspects tell.
from stage import *
T = 'tall-order'; F_ = 'dwc-1'; RX, RZ, CEIL = 7.6, 5.6, 4.0; HOLE = (-.6, .2)       # where the diver came through the ceiling
SETS = {}
def kept(name, f):               # build a set once, then only show or hide it
    for n, os_ in SETS.items():
        for o in os_: o.hide_render = n != name
    if name not in SETS:
        had = set(bpy.data.objects); f(); SETS[name] = [o for o in bpy.data.objects if o not in had]
def quad(p, n, kind, col=0xffffff):
    p = np.array(p, float); f = np.cross(p[1] - p[0], p[2] - p[0]) @ np.array(n, float) > 0; return Part(p, np.tile(n, (len(p), 1)), [(0, 1, 2), (0, 2, 3)] if f else [(0, 2, 1), (0, 3, 2)], col, kind, .5)
def holed(y, up, col, kind=0, r=.62, seed=3):     # a ceiling or a roof with a ragged hole
    R = np.random.RandomState(seed); n = 40; a = np.linspace(0, 2 * math.pi, n, False); rr = r * (.82 + .36 * R.rand(n)); inner = np.stack([HOLE[0] + np.cos(a) * rr, np.full(n, y), HOLE[1] + np.sin(a) * rr], 1); far = []
    for t in a: c, s = math.cos(t), math.sin(t); k = min((RX + .1 - HOLE[0] * np.sign(c)) / max(abs(c), 1e-6), (RZ + .2 - HOLE[1] * np.sign(s)) / max(abs(s), 1e-6)); far.append((HOLE[0] + c * k, y, HOLE[1] + s * k))
    cs = [(x * (RX + .1), y, z * (RZ + .2)) for x, z in ((1, 1), (-1, 1), (-1, -1), (1, -1))]; P = np.concatenate([inner, far, cs]); I = [(i, (i + 1) % n, n + (i + 1) % n) for i in range(n)] + [(i, n + (i + 1) % n, n + i) for i in range(n)]
    for j, c in enumerate(cs): ang = math.atan2(c[2] - HOLE[1], c[0] - HOLE[0]) % (2 * math.pi); i = int(ang / (2 * math.pi / n)); I.append((n + i, n + (i + 1) % n, 2 * n + j))
    I = np.array(I); f = np.cross(P[I[:, 1]] - P[I[:, 0]], P[I[:, 2]] - P[I[:, 0]])[:, 1] * up < 0; I[f] = I[f][:, ::-1]; return Part(P, np.tile((0, up, 0), (len(P), 1)), I, col, kind, .9)
def ceiling(hole):
    if not hole: add(quad([(-7.7, CEIL, -5.8), (7.7, CEIL, -5.8), (7.7, CEIL, 5.8), (-7.7, CEIL, 5.8)], (0, -1, 0), 0, 0xf0dcb4), name='ceil'); return
    add(holed(CEIL, -1, 0xf0dcb4), name='ceil'); add(holed(CEIL + .16, 1, 0x3a3038, seed=5), name='roof'); r = np.random.RandomState(8)
    for i in range(14): a = i / 14 * 2 * math.pi + r.rand() * .3; q = .60 * (.9 + .3 * r.rand()); add(box((0, 0, 0), (.035, .012, .13 + .1 * r.rand()), 0xb8854c if i % 2 else 0xd8c090, .003), at(HOLE[0] + math.cos(a) * q, CEIL + .06 - .05 * r.rand(), HOLE[1] + math.sin(a) * q, -a + math.pi / 2, pitch=.5 + .4 * r.rand()), 'splinter')
TABLES = [(-3.6, -2.3), (-.4, -2.6), (-4.2, 1.4), (3.4, 1.2), (.9, 3.4), (-1.9, 3.6)]
CHAIRC = [0xc85a22, 0x7a8232, 0xd89a2a, 0x9a3a28]
def diner():
    k = dict(keep=True); add(quad([(-7.7, 0, -5.8), (7.7, 0, -5.8), (7.7, 0, 5.8), (-7.7, 0, 5.8)], (0, 1, 0), 20), **k, name='floor')
    for n in ('BACK', 'FRONT', 'SIDE_WALL'): thing(T, n, **k)
    thing(T, 'SIDE_WALL', at(s=(-1, 1, 1)), **k); thing(T, 'DOOR', at(-.92, 0, -RZ - .06), **k); thing(T, 'DOOR', at(.92, 0, -RZ - .06, math.pi), **k); thing(T, 'COUNTER', at(4.4, 0, -4.6), **k); [thing(T, 'STOOL', at(2.35 + i * .85, 0, -3.92), **k) for i in range(6)]; thing(T, 'JUKE', at(-6.7, 0, -4.95), **k); [thing(T, 'PLANT', at(*p), **k) for p in ((-7.1, 0, 5.1), (7.1, 0, 5.1, 1), (-1.75, 0, -5.2, 2))]; thing(T, 'CLOCK', at(0, 3.38, -RZ, s=.84), **k); thing(T, 'HANDLE', at(0, 3.38, -RZ + .042, roll=-.2, s=.17), **k); thing(T, 'HANDLE', at(0, 3.38, -RZ + .046, roll=1.57, s=.115), **k)
    words('KITCHEN', at(0, 2.86, -RZ + .10), .26, 0xf6e6c4, keep=True); words('PIE', at(6.2, 3.18, -5.22) if False else at(50, 0, 0), .1, 0xffffff, keep=True)
    for i, (x, z) in enumerate(TABLES): thing(T, 'LAMP', at(x, 3.2, z), **k); lamp((x, 3.12, z), 42, .4, (1, .84, .66), keep=True)
    for x in (2.6, 4.4, 6.2): lamp((x, 3.5, -4.0), 36, .5, (1, .84, .64), keep=True)
    lamp((0, 3.8, 0), 80, 5, (1, .90, .80), keep=True)
def tables(skip=()):
    for i, (x, z) in enumerate(TABLES):
        if i in skip: continue
        thing(T, 'TABLE', at(x, 0, z, i * 1.3))
        for j in range(4):
            a = j * math.pi / 2 + i * .5; thing(T, 'CHAIR', at(x + math.sin(a) * .78, 0, z + math.cos(a) * .78, a + math.pi), tint=CHAIRC[(i * 3 + j) % 4])
def seat(i, j, r=.78): x, z = TABLES[i]; a = j * math.pi / 2 + i * .5; return dict(x=x + math.sin(a) * r, z=z + math.cos(a) * r, yaw=a + math.pi)
def inside(hole=True, skip=(), k=.75, cut=False, dim=1.):
    kept('diner', diner); world((.035, .045, .16), (.58, .50, .46), k); ceiling(hole); tables(range(6) if skip == 'all' else skip)
    for o in SETS['diner']:
        if o.name.startswith('FRONT'): o.hide_render = cut
        if o.type == 'LIGHT': o['e'] = o.get('e', o.data.energy); o.data.energy = o['e'] * dim

def stars(n=500, r=150, seed=1, low=-.1, size=.35):
    R = np.random.RandomState(seed); P = []; T_ = [];
    for i in range(n):
        d = R.randn(3); d /= np.linalg.norm(d)
        if d[1] < low: continue
        c = d * r; a = nrm(np.cross(d, (0.3, 1, .2))); b = np.cross(d, a); s = size * (.4 + R.rand() ** 3 * 1.6); k = len(P); P += [c + a * s, c + b * s, c - a * s, c - b * s]; T_ += [(k, k + 1, k + 2, k + 3)]
    m = bpy.data.meshes.new('stars'); m.from_pydata([tuple(p) for p in P], [], T_); m.materials.append(flat(0xfff4d8, 1, 3)); put(bpy.data.objects.new('stars', m))
def moon(p, r, col=0xaea68c): add(ball((0, 0, 0), r, col, 40, ro=1, kind=K_GLOW), at(*p));
def outside(sign=True, lit=True):       # the diner from the street and from above
    kept('street', lambda: None); world((.045, .055, .20), (.30, .34, .62), 1.0); stars(); add(quad([(-90, 0, -90), (90, 0, -90), (90, 0, 90), (-90, 0, 90)], (0, 1, 0), 0, 0x2c3446)); add(quad([(-90, .02, 9.5), (90, .02, 9.5), (90, .02, 16), (-90, .02, 16)], (0, 1, 0), 0, 0x1b1d28))
    for i in range(-9, 10): add(box((i * 4., .03, 12.7), (.9, .01, .08), 0xe8d9a0, .004))
    add(box((0, 2.05, 0), (7.8, 2.05, 5.8), 0xa8452a, .04)); add(box((0, .55, 5.86), (7.84, .55, .05), 0x5a2a1c, .01)); add(box((0, 4.2, 0), (8.0, .16, 6.0), 0xe8d9b0, .04)); add(box((0, 4.40, 0), (7.7, .06, 5.7), 0x4a4048, .02))
    for x in (-5.6, -2.9, 2.9, 5.6): add(box((x, 2.0, 5.84), (1.15, .90, .04), 0xffc060 if lit else 0x151a28, .01, kind=K_GLOW if lit else 0)); [add(box((x + d, 2.0, 5.90), (.05, .95, .04), 0xe8d9b0, .01)) for d in (-1.15, 0, 1.15)]
    add(box((0, 1.25, 5.84), (.85, 1.25, .05), 0x5a2a1c, .02)); add(box((0, 1.55, 5.90), (.60, .75, .02), 0xffc060 if lit else 0x151a28, .01, kind=K_GLOW if lit else 0)); add(slab([(-8.1, 0), (8.1, 0), (8.1, .1), (-8.1, .1)], 1.4, 0xd8582a, .02, R=rotx(.35), c=(0, 3.25, 6.4)))
    if sign: add(box((0, 5.75, 4.9), (4.6, .95, .14), 0x2a1420, .05)); [add(box((x, 4.7, 4.8), (.07, .5, .07), 0x4a4048, .01)) for x in (-3.5, 3.5)]; words('TALL ORDER', at(0, 5.70, 5.08), 1.28, 0xffd070 if lit else 0x6a5a48, glow=2.2 if lit else 0, depth=.05)
    lamp((0, 3.2, 9), 500 if lit else 0, 6, (1, .7, .35), (0, 1, 7)); lamp((-30, 40, 40), 2.6, .1, (.62, .72, 1), (0, 0, 0), kind='SUN')

def factory():
    k = dict(keep=True); w = lambda p, n, c: add(quad(p, n, 0, c), keep=True); w([(-8, 0, -5), (8, 0, -5), (8, 0, 8), (-8, 0, 8)], (0, 1, 0), 0xaab0aa); w([(-8, 0, -5), (8, 0, -5), (8, 1.5, -5), (-8, 1.5, -5)], (0, 0, 1), 0x3f7058); w([(-8, 1.5, -5), (8, 1.5, -5), (8, 5.5, -5), (-8, 5.5, -5)], (0, 0, 1), 0xc4cac4)
    for i in range(54): add(box((-8 + i * .3, 3.5, -4.97), (.045, 2.0, .03), 0xb4bab6, .01), keep=True)
    for z in (-1.0, 2.6): add(box((0, .004, z), (8, .004, .05), 0xe8b020, .001), keep=True)
    for x in (-4, 0, 4): add(box((x, 2.75, -4.9), (.09, 2.75, .09), 0x3f7f8c, .01), keep=True); thing(F_, 'LAMP', at(x, 3.7, -1.0), **k); lamp((x, 3.6, -1.0), 90, .5, (.95, 1, .92), keep=True)
    thing(F_, 'RACK', at(-5.2, 0, -4.1, math.pi / 2), **k); thing(F_, 'SPITTER', at(-3.0, 0, -3.0), **k); [thing(F_, 'BELT', at(-1.5 + i * 1.2, 0, -3.0), **k) for i in range(4)]; thing(F_, 'PRESS', at(3.6, 0, -3.3), **k); thing(F_, 'RAM', at(3.6, 1.50, -3.3), **k); [thing(F_, 'BARREL', at(*p), **k) for p in ((5.6, 0, -4.2), (6.2, 0, -3.9))]; thing(F_, 'CRATE', at(5.2, 0, -2.6, .3), **k)
    for i, n in enumerate(('DUCK', 'BOOT', 'TOASTER', 'GNOME', 'CHICKEN', 'TEAPOT')): thing(F_, n, at(-1.8 + i * .75, 1.0 if n != 'CHICKEN' else 1.04, -3.0, i * 1.1, 1.2), **k)
    lamp((0, 5, 3), 260, 5, (1, .97, .9), (0, 1, -2), keep=True)
def inwork(days='428'):
    kept('factory', factory); world((.5, .55, .52), (.62, .66, .64), .55); add(box((0, 4.0, -4.80), (2.5, .85, .05), 0x1f7a48, .03)); words('THIS FACTORY HAS WORKED', at(0, 4.52, -4.73), .30, 0xf6f0d8); words(days, at(0, 3.98, -4.73), .78, 0xffd23a, glow=.4); words('DAYS WITHOUT AN INCIDENT', at(0, 3.43, -4.73), .30, 0xf6f0d8)

def space():
    kept('space', lambda: None); world((.06, .035, .14), (.55, .45, .75), .8); stars(700, low=-1, seed=4); add(ball((0, 0, 0), 17, 0xe0a860, 60, ro=.9), at(-26, 9, -60)); r = np.random.RandomState(3)
    for i in range(7): add(lathe([(17.12 * math.cos(a), 17.12 * math.sin(a)) for a in np.linspace(-.75 + i * .25, -.75 + i * .25 + .07, 5)], 0xf0cc90 if i % 2 else 0xb87a40, 80), at(-26, 9, -60, roll=.3))
    for x in range(-3, 4):
        for z in range(-2, 2): g = 0xa8cf6a if (x + z) % 2 else 0x9cc55e; add(box((x * 1.2, -.6, z * 1.2), (.60, .60, .60), g if z > -9 else 0xd0906a, .05, 3, ro=.9))
    for p, c in (((-2.6, .6, -2.5), 0xb06a50), ((3.4, .2, -2.9), 0x7a6aa8), ((4.8, 1.4, -4.0), 0x4a8a8a), ((-4.6, 1.6, -4.2), 0xb06a50)): add(box(p, (.6, .6, .6), c, .05, 3, ro=.9)); [add(ball((p[0] + math.cos(j * 2.1) * .3, p[1] + math.sin(j * 2.1) * .3, p[2] + .6), (.10, .10, .015), hexc(c) * .75, 16)) for j in range(3)]
    add(lathe([(0, 0), (.24, .0), (.26, .03), (.26, .55), (.0, .8)], 0xc8242c, 32, ro=.35) if False else join([box((0, .55, 0), (.05, .55, .05), 0x5a3a2a, .01), tube([(0, 1.15, -.28), (0, 1.15, .28)], .24, 0xc8242c, 28, ro=.35), lathe([(0, 0), (.20, 0), (.20, .02), (0, .03)], 0xe8c25a, 28, (0, 1.15, .28), R=rotx(math.pi / 2), ro=.4)]), at(1.45, 0, -.5, .95)); lamp((-20, 30, 25), 3.2, .05, (1, .95, .85), (0, 0, 0), kind='SUN')

def underground():
    kept('clay', lambda: None); world((.66, .86, .93), (.80, .92, 1), .75)
    def b(K):
        import random; random.seed(4); L = K.ST['layers']
        for i, (z0, z1) in enumerate(((3.0, 2.25), (2.25, 1.15), (1.15, -.6), (-.6, -2.2))):
            l = K.Lump(); l.box((0, .6, (z0 + z1) / 2), (4.6, 1.3, (z0 - z1) / 2 + .02), bev=.10)
            if i == 2: l.box((0, -.9, .25), (1.75, 1.35, .72), cut=True, bev=.30)
            if i == 1: l.ball((2.6, -.9, 1.7), (.5, .7, .4), cut=True)
            l.done('layer', L[i], .045, smooth=5)
        for i, (x, z, r) in enumerate(((-3.3, 1.8, .16), (-1.9, 1.7, .13), (.6, 1.75, .17), (-2.7, .2, .20), (2.9, .5, .19), (2.4, -.1, .13), (-3.4, -1.2, .2), (.4, -1.2, .22), (1.9, -1.4, .15))): l = K.Lump(); l.ball((x, -.72, z), (r * 1.15, r * .7, r), rot=(0, i, 0)); l.done('nugget', [K.ST['pale'], *K.ST['tiers']][i % 4], .02, size=.4)
    claythings('ground', b, at()); lamp((-5, 8, 8), 900, 4, (1, .95, .86), (0, .5, 0)); lamp((6, 2, 8), 350, 6, (.75, .86, 1), (0, 0, 0))

def sky():
    kept('sky', lambda: None); world((.05, .07, .22), (.45, .50, .85), .7); stars(900, low=-1, seed=6); lamp((-15, 30, 22), 3.0, .06, (.95, .95, 1), (0, 0, 0), kind='SUN'); r = np.random.RandomState(5)
    return r
def cloud(p, s, seed=1, col=0x9aa6d8):
    r = np.random.RandomState(seed); add(join([ball(((r.rand() - .5) * 3.4, (r.rand() - .3) * .7, (r.rand() - .5) * 1.2), .45 + .5 * r.rand(), col, 20, ro=1) for _ in range(12)]), at(*p, s=s))
