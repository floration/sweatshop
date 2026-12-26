# The bigger world (step 5): six more places, what stands in them, and what one gets there with. All of them lie in the same world as the
# town, 1000 meters apart to the south, each with its own small grid of ground. The order is the one of PLACE in src\places.inc.
import math, random
import numpy as np
import styles as st, wii as W, items as I, animals as An
from styles import C, hexc, T, R, S, curve, sst
from mathutils import Vector
from items import ball, box, tube, lathe, prism, at, leafy, grid, kind, crystal, lathe_ring2
pi = math.pi; DESERT, JUNGLE, SNOW, VOLCANO, CITY, REEF, SWAMP = range(2, 9); PLACES = 9; STEP, N = .7, 128; WL = -.35
C.update({k: hexc(v) for k, v in dict(cact='5f8f46', cact2='86b05c', cactf='e8508a', mesa='c97a4a', mesa2='e2a472', sandst='d9b27c', sandst2='b98a58', drybush='a98452', jtrunk='7a5a3c', vine='4f8a34', bigleaf='3f8f3a', bigleaf2='74b43e', temple='9a9c84', temple2='7c8468', bloom='e0523e', snowc='eef4fa', ice='bfe4f4', ice2='e6f8ff', logc='8a5a34', basalt='3c3a42', basalt2='56525c', lavac='ff7a1e',
    brick='b5573e', brick2='d8a05c', brick3='7f9aa8', brick4='d9c7a0', slate='4a5566', slate2='7a4a3e', trim='f3ece0', winb='6fa9c4', doorg='2f5f4a', doorr='8f2f34', awna='3f8f6a', awnb='4a78b8', awnc='e0a02e', iron_='2e3238', corp='c86ad0', corp2='f2a6e2', coro='f08a34', coro2='ffd08a', cory='d8b84a', cory2='f4e49a', kelp='4f8a3a', kelp2='8ab04a', wreckw='6a5644', wreckw2='8f7a5e',
    trk='3f8f8a', trk2='f1e8d2', tire='26262a', chrome='c9d2d8', leatherc='7a4a2c', bike='d23f35', mbw='f6f2e8', mbr='c8402f', deckw='b9783e', planey='f0b429', planew='f7f2e6', planer='c93a2e', rubber='33363c', canvasg='c9b98c').items()})
kind('cact cact2', 'soft', .5, 'box', .1); kind('cactf bloom', 'wing', .5, 'uv', .1); kind('mesa mesa2 basalt basalt2', 'rock', 1.4, 'box', 0); kind('sandst sandst2 temple temple2', 'blocks', 1.5, 'box', 0); kind('drybush', 'straw', .5, 'uv', 0); kind('jtrunk', 'bark', 1.1, 'uv', 0); kind('vine', 'bark', .5, 'uv', 0); kind('bigleaf bigleaf2 kelp kelp2', 'leaf', .9, 'box', .15); kind('snowc', 'plaster', 2.2, 'box', .1); kind('ice ice2', 'gem', .9, 'box', .9); kind('logc deckw wreckw wreckw2', 'wood', .9, 'uv', .05); kind('lavac', 'soft', .5, 'box', .3)
kind('brick brick2 brick3', 'blocks', 1.5, 'box', 0); kind('brick4 trim', 'stone', 2.4, 'box', 0); kind('slate slate2', 'shingle', 1.0, 'uv', 0); kind('winb', 'glass', .8, 'box', .85); kind('doorg doorr', 'planks', .8, 'box', .2); kind('awna awnb awnc canvasg', 'cloth', 1.1, 'box', 0); kind('iron_ tire rubber', 'soft', .5, 'box', .3); kind('corp corp2 coro coro2 cory cory2', 'clay', .5, 'box', .1)
kind('trk trk2 bike mbw mbr planey planew planer', 'soft', .8, 'box', .8); kind('chrome', 'soft', .5, 'box', .95); kind('leatherc', 'leather', .6, 'box', .2)
C.update({k: hexc(v) for k, v in dict(swbark='6d6252', swbark2='544a3c', moss1='8d9a64', moss2='6f7d4a', rotw='5d4a35', rotw2='7d6546', thatch='8f7d4c', thatch2='6e6038', shroom='c9793a', shroom2='e6c79a').items()})
kind('swbark swbark2', 'bark', 1.0, 'uv', 0); kind('moss1 moss2', 'leaf', .7, 'box', 0); kind('rotw', 'bark', .8, 'uv', 0); kind('rotw2', 'wood', .6, 'box', 0); kind('thatch thatch2', 'straw', .9, 'box', 0); kind('shroom shroom2', 'soft', .5, 'box', .2)

# ------------------------------------------------------------------ the ground. Everything in local meters, x east, y north, the middle at 0 0
def wob(x, y, s): a = np.arctan2(y, x); return .05 * np.sin(3 * a + s) + .035 * np.sin(5 * a + 2.1 * s) + .015 * np.sin(11 * a + s)
def coast(k, x, y): a, b = {JUNGLE: (37, 35), SNOW: (36, 36), VOLCANO: (36, 35), SWAMP: (38, 36)}[k]; return (1 - np.hypot(x / a, y / b) + wob(x, y, k * 1.7)) * min(a, b)
def shorel(d): return np.interp(d, [-16, -8, -3, 0, 2.5, 5, 8, 100], [-3.4, -2.6, -1.3, -.37, .0, .26, .5, .5])
def bump(x, y, cx, cy, rx, ry, h): return h * np.exp(-((x - cx) ** 2 / rx ** 2 + (y - cy) ** 2 / ry ** 2))
PONDS = {DESERT: (13., 9., 5.2, 4.2), JUNGLE: (-13., 5., 6.0, 4.6), SNOW: (12., -3., 6.4, 5.0)}
FLATS = {DESERT: [(-13, 14, 9, 8, .75)], JUNGLE: [(9, 15, 9, 8, .9)], SNOW: [(-11, 3, 5, 4.2, .9), (3, 18, 4, 4, 1.2)], VOLCANO: [(-17, -10, 4, 4, .7)]}
CONE = (3., 9.)
def pondr(k, x, y): cx, cy, rx, ry = PONDS[k]; a = np.arctan2(y - cy, x - cx); return np.hypot((x - cx) / rx, (y - cy) / ry) * (1 + .06 * np.sin(3 * a + k))
# The swamp: big puddles one wades through, (x, y, half width, half depth). Their water stands at SW, see src\swamp.inc
SW = .10; PUDS = [(1, -17.5, 7.5, 4.0), (-13, -11, 7.5, 5.0), (13.5, -10, 7.0, 5.2), (0, -4.5, 8.5, 5.0), (-17, 3.5, 6.5, 6.0), (16, 4, 7.0, 6.0), (-1.5, 8.5, 8.0, 5.0), (9.5, 17.5, 7.0, 4.8), (-13, 16.5, 6.5, 5.0), (-1, 22.5, 4.5, 3.0)]
def pudr(x, y):  # below 1: in one of them
    u = x + .8 * np.sin(y * .55 + 1) + .35 * np.sin(y * 1.3); v = y + .7 * np.sin(x * .5 + 2) + .3 * np.sin(x * 1.2 + 1); e = np.full(np.broadcast(x, y).shape, 9.)
    for cx, cy, rx, ry in PUDS: e = np.minimum(e, np.hypot((u - cx) / rx, (v - cy) / ry))
    return e
def height(k, x, y):
    x = np.asarray(x, float); y = np.asarray(y, float); r = np.hypot(x, y)
    if k == CITY: return np.full(np.broadcast(x, y).shape, .5)
    if k == REEF: return .55 + .28 * np.sin(x * .21 + 1) * np.cos(y * .24) + .10 * np.sin(x * .7 + y * .5) + bump(x, y, -20, 16, 8, 6, 1.6) + bump(x, y, 22, 8, 7, 9, 1.3) + 5.0 * sst(31, 44, r) * (1 + .3 * np.sin(np.arctan2(y, x) * 5))
    if k == DESERT: q = x * .8 + y * .5 + 3 * np.sin(y * .11); h = .75 + .55 * np.abs(np.sin(q * .13)) ** 1.6 + .10 * np.sin(x * .5 + y * .2) + 6.5 * sst(31, 44, r) * (1 + .35 * np.sin(np.arctan2(y, x) * 7 + 1)); s = sst(4, 2, np.abs(x)) * sst(-14, -20, y); h = h + (.6 - h) * s
    else:
        d = coast(k, x, y); h = shorel(d); inl = sst(4, 12, d); h = h + inl * (.16 * np.sin(x * .24 + k) * np.cos(y * .27) + .07 * np.sin(x * .61 + y * .4))
        if k == JUNGLE: h = h + inl * (bump(x, y, -18, 20, 9, 7, 2.6) + bump(x, y, 24, -4, 7, 9, 1.4))
        if k == SNOW: h = h + inl * (bump(x, y, -20, 18, 9, 8, 3.2) + bump(x, y, 22, 16, 9, 7, 2.4) + bump(x, y, -22, -10, 7, 7, 1.0))
        if k == VOLCANO: e = np.hypot(x - CONE[0], y - CONE[1]) * (1 + .05 * np.sin(5 * np.arctan2(y - CONE[1], x - CONE[0]))); h = h + sst(4, 12, d) * np.interp(e, [0, 3.0, 3.6, 4.4, 5.4, 9, 13, 18], [6.6, 6.6, 7.4, 9.6, 9.2, 3.6, .9, 0]) + inl * bump(x, y, -20, 8, 6, 7, 1.2)
        if k == SWAMP: h = h + inl * (bump(x, y, -23, 23, 7, 6, 1.5) + bump(x, y, 25, -16, 6, 6, 1.0)); e = pudr(x, y); h = h + (-.12 + .035 * np.sin(x * .9) * np.sin(y * .8) - h) * sst(1.20, .74, e) * sst(5, 7.5, d)
    for cx, cy, rx, ry, z in FLATS.get(k, []): e = np.hypot((x - cx) / rx, (y - cy) / ry); h = h + (z - h) * sst(1.5, .95, e)
    if k in PONDS: e = pondr(k, x, y); h = h + (.08 - h) * sst(2.1, 1.12, e); h = h - 1.15 * np.clip((1.14 - e) / .5, 0, 1) ** 1.1
    return h
def beach(k):  # the y where the dry land ends in the south
    ys = np.linspace(-44, -26 if k == SWAMP else 0, 900)      # not as far as the puddles of the swamp, they lie below the sand too
    h = height(k, np.zeros(900), ys); return float(ys[np.where(h < -.02)[0][-1]])
BEACH = {k: beach(k) for k in (JUNGLE, SNOW, VOLCANO, SWAMP)}
TRAILS = {DESERT: [[(0, -44), (0, -26), (-2, -12), (-8, 0), (-13, 8)], [(-2, -12), (6, -4), (10, 2)]], JUNGLE: [[(0, BEACH[JUNGLE] - .3), (-1, -20), (2, -8), (0, 2), (8, 9)], [(0, 2), (-6, 1)]], SNOW: [[(0, BEACH[SNOW] - .3), (0, -20), (-4, -8), (-9, -1)], [(-4, -8), (4, -5)], [(-9, -1), (-4, 10), (2, 14)]],
    VOLCANO: [[(0, BEACH[VOLCANO] - .3), (-1, -20), (-10, -14), (-17, -8), (-18, 4), (-14, 16)], [(-1, -20), (12, -12), (20, 0)]], CITY: [], REEF: [],
    SWAMP: [[(0, BEACH[SWAMP] - .3), (-.4, -25), (-6.6, -17.6), (-7, -9.6), (-1, -4), (5.6, 1.4), (7.4, 9), (9.4, 13.2)], [(-.4, -25), (7.6, -16), (7, -9), (5.6, 1.4)], [(5.6, 1.4), (-1, 2.6), (-9.2, 1.4), (-10, 9.6), (-5, 15.4), (1.2, 15.6), (7.4, 9)]]}
LAVA = [(20.5, 14., 2.3), (-6.0, -8.6, 1.8), (13., -20., 1.7)]      # pools beside the volcano, walled in by their own rim
def fields(k, x, y):
    """path, sand, soil. What they look like in each place is up to shaders\\ground.frag"""
    w = .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6); h = height(k, x, y); d = np.full(len(x), 99.)
    for q in TRAILS[k]:
        for p in curve([(a, b, 0) for a, b in q], 14): d = np.minimum(d, np.hypot(x - p[0], y - p[1]))
    path = .95 - d - w * .5; sand = np.full(len(x), -1.) if k == CITY else (.17 - h) * 3.2 - w * .4; soil = np.full(len(x), -1.)
    if k in PONDS: sand = np.maximum(sand, (1.42 - pondr(k, x, y)) * 2.2 - w * .4)
    if k == DESERT: e = pondr(k, x, y); sand = np.minimum(1, np.maximum((e - 2.05) * 1.6 - w, (1.32 - e) * 2.2)); path = 1.5 - d - w * .5; soil = 1 - np.maximum(np.abs(x + 13) / 6.4, np.abs(y - 15) / 5.4) - w * .3
    if k == JUNGLE: soil = (1 - np.hypot((x - 9) / 8, (y - 14) / 7)) * 2 - w
    if k == VOLCANO:
        e = np.hypot(x - CONE[0], y - CONE[1]); soil = np.maximum((3.5 - e) * 1.2, .9 - np.abs(x - CONE[0] + 1.2 * np.sin(y * .55)) * 1.5 - .25 * (y < CONE[1] - 9.4) * 9); soil = np.where((y < CONE[1]) | (e < 4), soil, -1); soil = np.where((y < CONE[1] - 9) & (e > 4), -1, soil)
        for a, b, r in LAVA: soil = np.maximum(soil, (r - np.hypot(x - a, y - b)) * 1.1 - w)
    if k == CITY: soil = np.maximum(3.2 - np.abs(x), 0) * np.where(y < -17, 1, -1) - .02; path = np.where(np.hypot((x + 14) / 7.4, (y - 3) / 6.4) > 1, 1., -1.) * np.minimum(1, np.abs(np.hypot((x + 14) / 7.4, (y - 3) / 6.4) - 1) * 6)
    if k == SWAMP: e = pudr(x, y); c = coast(k, x, y); soil = np.where(c > 5, (1.24 - e) * 3.2 - w * .5, -1.); path = np.minimum(path, (e - 1.04) * 5); sand = sand - sst(4, 6.5, c) * 3      # soil: wet mud, the water of the puddles stands only there
    if k == REEF: path = np.full(len(x), -1.); sand = .55 - 1.5 * (np.sin(x * .33 + 2) * np.sin(y * .29 + 1)) - w
    return np.clip(np.stack([path, sand, soil], 1), -1, 1)

# ------------------------------------------------------------------ desert
def cactus(sd):
    def f():
        g = random.Random(sd); h = 2.3 + .3 * sd
        def col(P, r):
            Q = curve(P, 6); m = len(Q); n = 48; keep = st.seg; st.seg = lambda q: q; V = []; F = []
            for i, p in enumerate(Q):
                t = (Q[min(i + 1, m - 1)] - Q[max(i - 1, 0)]); t = Vector(t).normalized(); a = t.cross(Vector((0, 1, 0))); a = a.normalized() if a.length > .1 else Vector((1, 0, 0)); b = t.cross(a).normalized(); e = min(1, (m - 1 - i) / 3.); rr = r * math.sqrt(max(0.02, 1 - (1 - e) ** 2))
                for k in range(n): c = 2 * pi * k / n; q = rr * (1 + .09 * math.cos(12 * c)); V.append(tuple(Vector(p) + a * q * math.cos(c) + b * q * math.sin(c)))
            F = [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for i in range(m - 1) for k in range(n)] + [tuple((m - 1) * n + k for k in range(n))]; st.B.add(V, F, np.array([C['cact2'] if (k % 4) < 2 else C['cact'] for i in range(m - 1) for k in range(n)] + [C['cact2']])); st.seg = keep
        col([(0, 0, -.1), (0, 0, h * .5), (.02, 0, h)], .24); s = 1 if sd % 2 else -1
        col([(s * .10, 0, .95), (s * .55, 0, 1.0), (s * .62, 0, 1.35), (s * .62, 0, 1.85)], .15); col([(-s * .10, 0, 1.25), (-s * .46, 0, 1.30), (-s * .52, 0, 1.6), (-s * .52, 0, 1.95 + .1 * sd)], .13)
        for x, z in ((.02, h), (s * .62, 1.85)):
            for i in range(5): a = i * 1.257; leafy([(x, 0, z - .02), (x + .07 * math.cos(a), .07 * math.sin(a), z + .07), (x + .15 * math.cos(a), .15 * math.sin(a), z + .06)], .05, C['cactf'])
    return f
def mesa(sd):  # layered rock with flat steps
    def f():
        for i, (r, z, h) in enumerate(((1.0, 0, .62), (.90, .55, .60), (.72, 1.08, .55), (.60, 1.55, .42))): ball((.06 * math.sin(sd + i * 2), .05 * math.cos(sd + i), z + h * .45), (r, r * .82, h * .62), C['mesa2' if i % 2 else 'mesa'], 26, .13, 2.6, sd + i * 0)
    return f
def tumble():
    g = random.Random(3)
    for i in range(34):
        a, b = g.uniform(0, 6.28), g.uniform(.1, 1.45); p = Vector((math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b))); q = p.orthogonal().normalized(); tube(curve([tuple(Vector((0, 0, .30)) + p * .34 * math.cos(t) + q * .34 * math.sin(t)) for t in (0, .5, 1.0, 1.5)], 3), .012, C['drybush'], 5)
def ribs():  # a whale's worth of bones, a very long way from the sea
    tube(curve([(0, 1.9, .22), (0, .8, .34), (0, -.6, .34), (0, -1.6, .20)], 6), .11, C['bone'], 12); [ball((0, 1.7 - i * .30, .30 + .07 * math.sin(i / 11 * pi)), (.15, .085, .15), C['bone'], 12) for i in range(12)]
    for i in range(7):
        y = 1.3 - i * .38; k = math.sin((i + 1.2) / 8.2 * pi)
        for s in (-1, 1): Q = curve([(s * .08, y, .36), (s * .62 * k, y - .05, .95 * k + .30), (s * .92 * k, y - .12, .75 * k), (s * .80 * k, y - .18, -.08)], 5); tube(Q, [.062 - .0024 * j for j in range(len(Q))], C['bone'], 9)
    with at(T(.15, -2.3, .30), R(12)): ball((0, 0, 0), (.42, .60, .32), C['bone'], 24, .05, 3, 2); ball((0, -.62, -.10), (.24, .52, .16), C['bone'], 20); [ball((s * .30, -.30, .10), (.11, .13, .10), C['black'], 12) for s in (-1, 1)]
def arch():
    for s in (-1, 1): lathe_box(s * 1.35, 0, .46, 2.3); box((s * 1.35, 0, 2.36), (.66, .66, .16), C['sandst2'])
    box((-.62, 0, 2.64), (2.1, .58, .42), C['sandst'])
    with at(T(.95, -.62, .16), R(24), R(9, 'X')): box((0, 0, 0), (1.0, .55, .40), C['sandst'])
def lathe_box(x, y, w, h):
    for i in range(5): q = h / 5; box((x + .015 * (-1) ** i, y, q * (i + .5)), (w + .03 * (i % 2), w, q * .97), C['sandst' if i % 2 else 'sandst2'])
def tent():
    P = [(-1.5, -1.2), (1.5, -1.2), (1.5, 1.2), (-1.5, 1.2)]; top = [(0, -1.25, 1.75), (0, 1.25, 1.75)]
    for s in (-1, 1): grid(lambda u, v, s=s: (s * (1.62 * (1 - v) - .0), -1.3 + 2.6 * u, .02 + 1.74 * v - .16 * math.sin(pi * v) + .02 * math.sin(u * 22) * (1 - v)), 16, 10, C['canvasg']); grid(lambda u, v, s=s: (s * (1.60 * (1 - v) - .0), 1.3 - 2.6 * u, .0 + 1.74 * v - .18 * math.sin(pi * v)), 16, 10, C['canvasg'])
    st.B.add([(-1.55, 1.28, .02), (1.55, 1.28, .02), (0, 1.28, 1.74)], [(0, 1, 2), (2, 1, 0)], C['canvasg'], None, False); [tube([(0, y, 0), (0, y, 1.86)], .04, C['wood2'], 8) for y in (-1.3, 1.3)]; box((0, .2, .06), (2.1, 1.7, .06), C['carpet']); tube([(0, -1.35, 1.80), (0, 1.35, 1.80)], .035, C['wood2'], 8)
    for s in (-1, 1): tube([(s * 1.55, -1.3, .1), (s * 2.1, -1.5, 0)], .012, C['ropec'], 5); tube([(s * 1.55, 1.3, .1), (s * 2.1, 1.5, 0)], .012, C['ropec'], 5)

# ------------------------------------------------------------------ jungle
def bigtree(sd):
    def f():
        for i in range(6): a = i * 1.047 + sd; d = (math.cos(a), math.sin(a)); st_ = [(d[0] * 1.15, d[1] * 1.15, -.08), (d[0] * .62, d[1] * .62, .28), (d[0] * .34, d[1] * .34, 1.0), (d[0] * .22, d[1] * .22, 1.9)]; tube(curve(st_, 5), [(.09 + .010 * k, .16 + .004 * k) for k in range(16)], C['jtrunk'], 10)
        tube(curve([(0, 0, -.1), (.05, .03, 1.6), (-.04, 0, 3.2), (.05, 0, 4.6)], 5), [.44 - .012 * i for i in range(16)], C['jtrunk'], 18)
        for a in (0.4, 2.4, 4.6): tube(curve([(0, 0, 3.5), (.8 * math.cos(a + sd), .8 * math.sin(a + sd), 4.3), (1.5 * math.cos(a + sd), 1.5 * math.sin(a + sd), 4.7)], 4), .13, C['jtrunk'], 9)
        for i, (x, y, z, r) in enumerate(((0, 0, 5.5, 1.5), (1.45, .2, 4.9, 1.15), (-1.3, .6, 5.0, 1.2), (.1, -1.4, 4.8, 1.1), (-.3, 1.35, 4.9, 1.1), (-1.0, -.9, 5.2, 1.0), (1.0, 1.0, 5.4, 1.0))): ball((x, y, z), (r, r, r * .62), C['leaf' if (i + sd) % 3 else 'leaf2'], 22, .12, 3.4, sd + i)
        g = random.Random(sd)
        for i in range(7): a = g.uniform(0, 6.28); r = g.uniform(.7, 1.6); x, y = r * math.cos(a), r * math.sin(a); l = g.uniform(1.6, 3.2); tube(curve([(x, y, 4.7), (x * 1.04, y, 4.7 - l * .5), (x * .97, y * 1.03, 4.7 - l)], 4), .022, C['vine'], 5)
    return f
def fern(sd):
    def f():
        for i in range(9):
            a = i * .698 + sd; d = Vector((math.cos(a), math.sin(a), 0)); s = Vector((-d.y, d.x, 0)); m = 15; l = .85 + .15 * math.sin(i * 2.1); Q = [d * (l * t) + Vector((0, 0, .62 * math.sin(t * 2.5) * (1 - .25 * t) - .10 * t)) for t in np.linspace(.04, 1, m)]; tube(Q, [.016 - .0009 * j for j in range(m)], C['stem'], 5); V = []; F = []
            for k in range(1, m):
                p = Q[k]; t = (Q[k] - Q[k - 1]).normalized(); w = .26 * math.sin(pi * (.12 + .84 * k / m)) ** .9
                for sg in (-1, 1): n = len(V); o = s * sg; V += [tuple(p - t * .028), tuple(p + t * .028), tuple(p + o * w + t * .07 + Vector((0, 0, -.12 * w)))]; F.append((n, n + 1, n + 2) if sg < 0 else (n + 2, n + 1, n))
            st.B.add(V, F, C['bigleaf2' if i % 2 else 'palm']); st.B.add([(x, y, z - .005) for x, y, z in V], [q[::-1] for q in F], C['bigleaf2' if i % 2 else 'palm'])
    return f
def broad(sd):  # big split leaves on stalks
    def f():
        for i in range(8):
            a = i * .785 + sd; d = (math.cos(a), math.sin(a)); r = .30 + .22 * (i % 3) / 2; z = .75 + .38 * (i % 3); P = curve([(0, 0, 0), (d[0] * r * .4, d[1] * r * .4, z * .7), (d[0] * r, d[1] * r, z)], 4); tube(P, .020, C['stem'], 6); L = curve([(d[0] * r, d[1] * r, z), (d[0] * (r + .36), d[1] * (r + .36), z + .05), (d[0] * (r + .70), d[1] * (r + .70), z - .22)], 7); m = len(L); s = Vector((-d[1], d[0], 0)); V = []; F = []
            for j, p in enumerate(L):
                p = Vector(p); w = .30 * math.sin(pi * min(1, .10 + .88 * j / (m - 1))) ** .7 * (1 if j % 3 else .80); V += [tuple(p - s * w + Vector((0, 0, .05))), tuple(p), tuple(p + s * w + Vector((0, 0, .05)))]
            F = [(j * 3 + k, j * 3 + k + 1, j * 3 + k + 4, j * 3 + k + 3) for j in range(m - 1) for k in (0, 1)]; c = C['bigleaf' if i % 2 else 'bigleaf2']; st.B.add(V, F, c); st.B.add([(x, y, q - .008) for x, y, q in V], [q[::-1] for q in F], c)
    return f
def pyramid():  # the temple: steps, a doorway and a face over it. The front is at y = -3.6
    for i in range(5): w = 7.2 - i * 1.25; z = i * .85; box((0, 0, z + .42), (w, w, .84), C['temple' if i % 2 else 'temple2']); box((0, 0, z + .80), (w + .14, w + .14, .12), C['temple'])
    box((0, 0, 4.85), (1.9, 1.9, 1.2), C['temple']); box((0, 0, 5.55), (2.4, 2.4, .26), C['temple2']); box((0, -.93, 4.75), (.70, .12, 1.0), C['black'])
    for i in range(13): box((0, -3.72 + i * .235, .165 + i * .33), (1.7, .26, .33), C['temple'])
    for s in (-1, 1):
        box((s * 1.02, -3.55, .62), (.42, .60, 1.24), C['temple2']); ball((s * 1.02, -3.62, 1.44), (.30, .30, .28), C['temple'], 18, .06, 4, 1); [ball((s * 1.02 + e * .11, -3.88, 1.50), .05, C['black'], 8) for e in (-1, 1)]
    g = random.Random(4)
    for i in range(16): a = g.choice((0, 1, 2, 3)) * pi / 2; j = g.randrange(1, 5); w = (7.2 - (j - 1) * 1.25) / 2; u = g.uniform(-w * .85, w * .85); ball((math.cos(a) * w - math.sin(a) * u, math.sin(a) * w + math.cos(a) * u, (j) * .85 - .12), (.30, .30, .10), C['leaf2' if i % 3 else 'leaf'], 12, .2, 4, i)
def bigbloom():
    ball((0, 0, .16), (.30, .30, .18), C['bloom'], 22, .06, 4, 2); ball((0, 0, .29), (.17, .17, .05), C['maskt'] * .0 + C['black'], 18)
    for i in range(5): a = i * 1.257 + .3; d = (math.cos(a), math.sin(a)); ball((d[0] * .55, d[1] * .55, .10), (.36, .36, .055), C['bloom'], 20, .10, 4, i); [ball((d[0] * (.42 + .10 * j) - d[1] * o, d[1] * (.42 + .10 * j) + d[0] * o, .150), (.04, .04, .012), C['orch2'], 8) for j, o in ((0, .1), (1, -.12), (2, .08), (3, -.05))]

# ------------------------------------------------------------------ snow
def igloo():
    for j in range(6):
        b0, b1 = j / 6.6 * pi / 2, (j + .93) / 6.6 * pi / 2; n = max(5, int(17 * math.cos(b0)))
        for i in range(n):
            a0 = 2 * pi * (i + .5 * (j % 2)) / n; a1 = a0 + 2 * pi / n * .95; m = (a0 + a1) / 2; dm = (m + pi / 2 + pi) % (2 * pi) - pi
            if abs(dm) < .42 and j < 3: continue
            V = [(r * math.cos(b) * math.cos(a), r * math.cos(b) * math.sin(a), 1.35 / 1.5 * r * math.sin(b)) for r in (1.40, 1.56) for b in (b0, b1) for a in (a0, (a0 + a1) / 2, a1)]; st.B.add(V, [(6, 7, 10, 9), (7, 8, 11, 10), (9, 10, 4, 3), (10, 11, 5, 4), (0, 1, 7, 6), (1, 2, 8, 7), (0, 6, 9, 3), (8, 2, 5, 11), (1, 0, 3, 4), (2, 1, 4, 5)], C['snowc'], None, False)
    ball((0, 0, 1.28), (.42, .42, .16), C['snowc'], 18); ball((0, .1, .55), (1.33, 1.33, .80), C['ice'], 20)
    for i in range(7): a = pi * i / 6; q = .62; box((q * math.cos(a), -1.75, q * math.sin(a) * 1.1 + .12), (.30, .75, .26), C['snowc']) if i in (0, 6) else ball((q * math.cos(a), -1.75, q * math.sin(a) * 1.1 + .12), (.20, .42, .17), C['snowc'], 14)
def iceberg():
    for i, (x, y, h, r, tx, ty) in enumerate(((0, 0, 2.0, .62, 4, 6), (-.62, .1, 1.25, .46, 6, -16), (.60, .05, 1.4, .48, 0, 18), (.10, -.55, .9, .40, 24, 4), (-.3, .55, 1.1, .42, -18, -6))): crystal(x, y, h, r, tx, ty, C['ice'], C['ice2'], -.15, i * 27)
def snowman():
    ball((0, 0, .42), (.50, .50, .46), C['snowc'], 26, .03, 3, 1); ball((0, 0, 1.08), (.36, .36, .34), C['snowc'], 24, .03, 3, 2); ball((0, 0, 1.58), .25, C['snowc'], 22); tube([(0, -.22, 1.57), (0, -.50, 1.54)], [.045, .006], C['orangec' if 'orangec' in C else 'pump'], 10); [ball((s * .09, -.225, 1.66), .028, C['black'], 8) for s in (-1, 1)]; [ball((0, -.355 + .02 * i, 1.22 - .14 * i), .03, C['black'], 8) for i in range(3)]
    for s in (-1, 1): tube(curve([(s * .30, 0, 1.15), (s * .60, -.04, 1.34), (s * .84, -.06, 1.62)], 4), .022, C['bark'], 6); tube([(s * .66, -.045, 1.40), (s * .86, -.05, 1.44)], .014, C['bark'], 5)
    lathe([(.01, 1.76), (.30, 1.76), (.30, 1.79), (.19, 1.80), (.18, 2.06), (.01, 2.07)], C['black'], 22); lathe([(.186, 1.81), (.19, 1.87), (.184, 1.88)], C['redb'], 22); lathe([(.22, 1.36), (.28, 1.38), (.27, 1.44), (.21, 1.45)], C['redb'], 20)
def cabin(roof='snowc'):
    n = 9; w, d = 3.6, 3.0
    for j in range(n):
        z = .12 + j * .215; r = .118
        for s in (-1, 1): tube([(s * w / 2, -d / 2 - .22, z + .1), (s * w / 2, d / 2 + .22, z + .1)], r, C['logc'], 12)
        tube([(-w / 2 - .22, d / 2, z), (w / 2 + .22, d / 2, z)], r, C['logc'], 12)
        if j < 7: [tube([(s * .48, -d / 2, z), (s * (w / 2 + .22), -d / 2, z)], r, C['logc'], 12) for s in (-1, 1)]
        else: tube([(-w / 2 - .22, -d / 2, z), (w / 2 + .22, -d / 2, z)], r, C['logc'], 12)
    box((0, -d / 2 + .04, .78), (.92, .08, 1.56), C['doorg']); box((0, 0, 1.0), (w - .2, d - .2, 1.8), C['logc']); z0 = .12 + n * .215
    for y in (-d / 2, d / 2): st.B.add([(-w / 2, y, z0 - .06), (w / 2, y, z0 - .06), (0, y, z0 + 1.15)], [(0, 1, 2), (2, 1, 0)], C['logc'], None, False)
    for s in (-1, 1): st.B.add([(s * (w / 2 + .45), -d / 2 - .5, z0 - .36), (s * (w / 2 + .45), d / 2 + .5, z0 - .36), (0, d / 2 + .5, z0 + 1.22), (0, -d / 2 - .5, z0 + 1.22), (s * (w / 2 + .45), -d / 2 - .5, z0 - .22), (s * (w / 2 + .45), d / 2 + .5, z0 - .22), (0, d / 2 + .5, z0 + 1.38), (0, -d / 2 - .5, z0 + 1.38)], [(4, 5, 6, 7)[::s], (3, 2, 1, 0)[::s], (0, 4, 7, 3)[::s], (1, 2, 6, 5)[::s], (0, 1, 5, 4)[::s]], C[roof], None, False)
    box((1.0, .6, z0 + 1.0), (.42, .42, 1.3), C['stone']); box((1.0, .6, z0 + 1.68), (.52, .52, .10), C['stone2'])
    for x in (-1.12, 1.12): box((x, -d / 2 - .10, 1.12), (.62, .06, .56), C['trim']); box((x, -d / 2 - .125, 1.12), (.50, .03, .44), C['winb'])

# ------------------------------------------------------------------ volcano
def basalts(sd):
    def f():
        g = random.Random(sd)
        for i in range(13):
            a = i * 2.39996; r = .235 * math.sqrt(i) * 1.05; h = max(.35, 1.9 - .30 * r * 3 + g.uniform(-.35, .35)); x, y = r * math.cos(a), r * math.sin(a); V = [(x + .235 * math.cos(k * pi / 3), y + .235 * math.sin(k * pi / 3), z) for z in (-.15, h) for k in range(6)]; st.B.add(V, [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)] + [tuple(range(6, 12))], C['basalt2' if i % 3 == 0 else 'basalt'], None, False)
    return f
def rim(r):  # a wall of cooled lava round a pool, r is where it stands
    def f():
        for i in range(18): a = i * pi / 9; q = r + .10 * math.sin(i * 2.7); ball((q * math.cos(a), q * math.sin(a), .10), (.40, .34, .34 + .10 * math.sin(i * 1.9)), C['basalt' if i % 3 else 'basalt2'], 14, .22, 3, i)
    return f

# ------------------------------------------------------------------ the swamp
def rag(x, y, z, l, w, a, k='moss1'):  # a beard of moss that hangs from a branch
    c, s = math.cos(a), math.sin(a)
    for j, (o, q) in enumerate(((-.62, .62), (-.22, 1.0), (.2, .84), (.6, .5))):
        P = [(x + c * o * w, y + s * o * w, z + .04), (x + c * o * w * 1.1 + .03 * s, y + s * o * w * 1.1, z - l * q * .5), (x + c * o * w * .8, y + s * o * w * .8, z - l * q)]
        leafy(P, w * .26, C[k], (-s, c, 0)); leafy([(a_ - s * .012, b_ + c * .012, c_) for a_, b_, c_ in P], w * .26, C[k], (s, -c, 0))
def swamptree(sd):  # stands on roots like stilts, leans, and carries flat crowns with moss under them
    def f():
        g = random.Random(sd * 7); lean = (.30 if sd % 2 else -.36); n = 7
        for i in range(n): a = i * 2 * pi / n + sd; d = (math.cos(a), math.sin(a)); r = g.uniform(.95, 1.35); tube(curve([(d[0] * r, d[1] * r, -.45), (d[0] * r * .82, d[1] * r * .82, .16), (d[0] * .42, d[1] * .42, .72), (d[0] * .08 + lean * .33, d[1] * .08 + .05, 1.72)], 5), [.085 + .0095 * k - .0225 * max(0, k - 9) for k in range(16)], C['swbark2' if i % 3 == 0 else 'swbark'], 9)
        trunk = [(0, 0, .55), (lean * .3, .05, 1.6), (lean * 1.1, -.06, 2.7), (lean * 1.0, .04, 3.7), (lean * 1.7, 0, 4.7)]; tube(curve(trunk, 5), [.34 - .0115 * i for i in range(21)], C['swbark'], 16)
        for i in range(3): a = i * 2.1 + sd; z = 1.5 + i * .62; ball((lean * (.3 + .3 * i) + .26 * math.cos(a), .26 * math.sin(a), z), (.13, .13, .16), C['swbark2'], 12, .2, 5, i)      # burls
        for i, (z, l, up) in enumerate(((2.5, 1.7, .75), (3.0, 1.9, .7), (3.5, 1.55, .8), (4.0, 1.5, .7), (4.6, 1.0, .5))):
            a = i * 2.4 + sd * 1.3; d = (math.cos(a), math.sin(a)); x0 = float(np.interp(z, [.55, 1.6, 2.7, 3.7, 4.7], [q[0] for q in trunk])); Q = curve([(x0, 0, z), (x0 + d[0] * l * .4, d[1] * l * .4, z + up * .25), (x0 + d[0] * l * .72, d[1] * l * .72, z + up * .85), (x0 + d[0] * l * 1.1, d[1] * l * 1.1, z + up)], 5); tube(Q, [.125 - .005 * k for k in range(len(Q))], C['swbark'], 9)
            e = Q[-1]; r = .95 + .16 * math.sin(i * 2 + sd); ball((float(e[0]), float(e[1]), float(e[2]) + .10), (r, r * .88, .34), C['leaf' if i % 2 else 'leaf2'], 20, .14, 3.2, sd + i); ball((float(e[0]) - d[0] * .55 + d[1] * .3, float(e[1]) - d[1] * .55 - d[0] * .3, float(e[2]) + .30), (r * .66, r * .6, .28), C['leaf2' if i % 2 else 'leaf'], 16, .14, 3.6, sd + i + 9)
            for j in range(5): b = g.uniform(0, 6.28); q = g.uniform(.25, .85) * r; rag(float(e[0]) + q * math.cos(b), float(e[1]) + q * math.sin(b) * .88, float(e[2]) - .04, g.uniform(.7, 1.6), g.uniform(.16, .26), g.uniform(0, 3.1), 'moss1' if j % 2 else 'moss2')
            p = Q[8]; rag(float(p[0]), float(p[1]), float(p[2]) - .04, .8, .16, a, 'moss2')
    return f
def knees():  # the breathing roots that come up around such a tree
    g = random.Random(5)
    for i in range(9): a = i * 2.4; r = .16 * math.sqrt(i) * 1.3; h = g.uniform(.22, .62); x, y = r * math.cos(a), r * math.sin(a); tube([(x, y, -.4), (x, y, h * .4), (x + .02, y, h * .8), (x + .02, y + .01, h)], [.12, .085, .06, .03], C['swbark' if i % 3 else 'swbark2'], 9)
def bogstump():
    for i in range(6): a = i * 1.047 + .4; d = (math.cos(a), math.sin(a)); tube(curve([(d[0] * .85, d[1] * .85, -.35), (d[0] * .55, d[1] * .55, .08), (d[0] * .28, d[1] * .28, .42)], 4), [.07 + .012 * k for k in range(9)], C['swbark2'], 8)
    lathe([(.42, -.35), (.40, .15), (.35, .50), (.36, .74), (.33, .77), (.01, .75)], C['swbark'], 24); lathe([(.30, .775), (.01, .765)], C['rotw2'], 24); [lathe_ring2((0, 0, .772), r, .008, 'swbark2') for r in (.09, .17, .24)]
    ball((-.16, .20, .77), (.22, .16, .06), C['moss1'], 16, .2, 4, 2)
    for a, z, r in ((-1.17, .50, .16), (-.80, .63, .13), (-1.55, .64, .10)): d = (math.cos(a), math.sin(a)); ball((d[0] * .36, d[1] * .36, z), (r, r, .035), C['shroom'], 16, .05, 4, 1); ball((d[0] * .36, d[1] * .36, z - .02), (r * .9, r * .9, .02), C['shroom2'], 14)
def driftlog():  # floats: the water line is at z = 0, it lies along x
    tube(curve([(-1.15, .02, .03), (-.4, 0, .05), (.4, .03, .04), (1.2, -.03, .05)], 5), [.175, .185, .19, .19, .192, .195, .195, .195, .19, .19, .186, .18, .18, .175, .17, .165], C['rotw'], 16)
    for x, y, s in ((-1.15, .02, -1), (1.2, -.03, 1)):
        with at(T(x + s * .004, y, .04), R(s * 90, 'Y')): lathe([(.17, -.005), (.13, .012), (.01, .010)], C['rotw2'], 20); lathe_ring2((0, 0, .012), .08, .006, 'swbark2')
    tube(curve([(.35, 0, .16), (.42, -.10, .34), (.40, -.22, .50)], 4), [.055 - .003 * k for k in range(9)], C['rotw'], 8); tube([(-.5, .05, .16), (-.55, .14, .32)], [.045, .025], C['rotw'], 8)
    ball((-.25, .03, .215), (.42, .13, .05), C['moss1'], 18, .2, 3, 1); ball((.78, 0, .20), (.24, .11, .045), C['moss2'], 16, .2, 3, 4)
def stilthut():  # a hut on legs above the water. The door is at -y, the ladder leads up to it
    H0 = 1.25
    for x in (-1.75, 0, 1.75):
        for y in (-2.05, 1.35): tube([(x, y, -.6), (x * .985, y, H0 + .02)], .095, C['rotw'], 10)
    for s in (-1, 1): tube([(-1.75, s * 1.7 - .35, .15), (1.75, s * 1.7 - .35, H0 - .12)][::s], .045, C['rotw2'], 7)
    for i in range(17): box((-2.0 + i * .25, -.35, H0 + .05), (.225, 3.75, .07), C['rotw2' if i % 3 else 'rotw'])
    with at(T(0, .15, H0 + .06), S(.86)): cabin('thatch')
    for s in (-1, 1): tube([(s * 1.98, -2.12, H0), (s * 1.98, -2.12, H0 + .82)], .045, C['rotw'], 8); tube([(s * 1.98, -2.12, H0 + .78), (s * .46, -2.12, H0 + .78)], .038, C['rotw'], 7); tube([(s * .46, -2.12, H0), (s * .46, -2.12, H0 + .82)], .040, C['rotw'], 8); tube([(s * .30, -2.75, -.35), (s * .30, -2.20, H0 + .12)], .042, C['rotw'], 8)
    for i in range(6): z = .02 + i * .235; tube([(-.34, -2.62 + z * .36, z), (.34, -2.62 + z * .36, z)], .030, C['rotw2'], 7)
    for i in range(8): rag(1.90 if i % 2 else -1.90, -1.35 + i * .39, H0 + 1.53, .34 + .13 * (i % 3), .2, pi / 2, 'moss2' if i % 3 else 'moss1')      # from the eaves

# ------------------------------------------------------------------ the city
def window(x, y, z, w, h, frame='trim'):
    box((x, y - .03, z), (w + .16, .10, h + .16), C[frame]); box((x, y - .075, z), (w, .03, h), C['winb']); box((x, y - .10, z), (.05, .03, h), C[frame]); box((x, y - .10, z + h * .12), (w, .03, .05), C[frame]); box((x, y - .10, z - h / 2 - .10), (w + .30, .22, .07), C[frame])
def townhouse(w, floors, wall, roof, awn=None, door='doorg', gable_=False):
    """stands with its front at y = 0 and looks to -y"""
    def f():
        d = 5.0; h0 = 2.9; hf = 2.5; H = h0 + hf * floors; box((0, d / 2, H / 2), (w, d, H), C[wall]); box((0, d / 2, .14), (w + .12, d + .12, .28), C['stone2']); box((0, -.03, h0), (w + .10, .20, .18), C['trim']); n = 2 if w < 5.2 else 3; xs = [(i - (n - 1) / 2) * w / n for i in range(n)]
        box((xs[-1], -.02, 1.12), (1.10, .16, 2.24), C['trim']); box((xs[-1], -.09, 1.06), (.90, .06, 2.0), C[door]); ball((xs[-1] - .32, -.15, 1.02), .045, C['brass'], 10); box((xs[-1], -.30, .10), (1.3, .5, .2), C['stone2'])
        lw = w * (n - 1) / n - .35; lx = (xs[0] + xs[-2]) / 2; box((lx, -.03, 1.35), (lw, .12, 1.75), C['trim']); box((lx, -.085, 1.35), (lw - .16, .04, 1.58), C['winb']); [box((lx + (i + 1 - (n + 1) / 2) * lw / (n + 1) * 1.0, -.11, 1.35), (.05, .03, 1.6), C['trim']) for i in range(n)]
        if awn:
            m = 9; ww = lw + .3
            for i in range(m): x = lx - ww / 2 + i * ww / m; c = C[awn if i % 2 == 0 else 'awnw']; V = [(x, -1.05, 2.22), (x + ww / m, -1.05, 2.22), (x + ww / m, -.02, 2.72), (x, -.02, 2.72)]; st.B.add(V, [(0, 1, 2, 3)], c, None, False); st.B.add([(a, b, z - .03) for a, b, z in V], [(3, 2, 1, 0)], c, None, False); st.B.add([(x, -1.05, 2.22), (x + ww / m, -1.05, 2.22), (x + ww / m, -1.05, 2.04), (x, -1.05, 2.04)], [(0, 3, 2, 1), (1, 2, 3, 0)], c, None, False)
        for j in range(floors):
            for x in xs: window(x, 0, h0 + hf * j + 1.35, .86 if n == 3 else 1.0, 1.35); j == 0 and box((x, -.18, h0 + .50), (1.05, .24, .20), C['drybush'] * 0 + C['wood2']); j == 0 and [ball((x + o, -.20, h0 + .66), (.17, .14, .13), C['leaf2' if o else 'redb'], 12, .15, 5, 3) for o in (-.33, 0, .33)]
        if gable_:
            k = 1.7; st.B.add([(-w / 2, 0, H), (w / 2, 0, H), (0, 0, H + k)], [(0, 1, 2)], C[wall], None, False); st.B.add([(-w / 2, d, H), (w / 2, d, H), (0, d, H + k)], [(2, 1, 0)], C[wall], None, False); window(0, 0, H + .62, .6, .7)
            for s in (-1, 1): V = [(s * (w / 2 + .25), -.3, H - .22), (s * (w / 2 + .25), d + .3, H - .22), (0, d + .3, H + k + .10), (0, -.3, H + k + .10)]; V += [(x, y, z - .14) for x, y, z in V]; st.B.add(V, [(0, 1, 2, 3)[::s], (7, 6, 5, 4)[::s], (0, 3, 7, 4)[::s], (0, 4, 5, 1)[::s]], C[roof], None, False)
        else:
            box((0, d / 2 - .06, H + .10), (w + .36, d + .36, .22), C['trim']); [box((-w / 2 + (i + .5) * w / 9, -.12, H - .10), (.14, .20, .20), C['trim']) for i in range(9)]
            for s in (0, 1): V = [(-w / 2, 0, H + .2), (w / 2, 0, H + .2), (w / 2 - .3, .9, H + 1.5), (-w / 2 + .3, .9, H + 1.5)]; st.B.add(V if not s else [(-x, d - y, z) for x, y, z in V], [(0, 1, 2, 3)], C[roof], None, False)
            for s in (-1, 1): st.B.add([(s * w / 2, 0, H + .2), (s * w / 2, d, H + .2), (s * (w / 2 - .3), d - .9, H + 1.5), (s * (w / 2 - .3), .9, H + 1.5)], [(0, 1, 2, 3)[::s]], C[roof], None, False)
            box((0, d / 2, H + 1.5), (w - .5, d - 1.7, .10), C[roof])
        box((w * .28, d * .7, H + 1.5), (.6, .6, 1.5), C['brick']); [lathe_at2((w * .28 + o, d * .7, H + 2.25), .11, .3) for o in (-.14, .14)]
    return f
def lathe_at2(p, r, h):
    with at(T(*p)): lathe([(r, 0), (r * .85, h), (r * .6, h), (.01, h * .8)], C['clay'], 14)
def fountain():
    lathe([(2.0, 0), (2.05, .10), (1.95, .16), (1.92, .50), (2.04, .54), (2.04, .62), (1.78, .62), (1.76, .30), (.01, .28)], C['stone'], 48); lathe([(1.77, .50), (.01, .50)], C['winb'], 40); lathe([(.42, .28), (.30, .50), (.20, .80), (.24, 1.15), (.90, 1.38), (.96, 1.46), (.84, 1.46), (.01, 1.34)], C['stone2'], 36); lathe([(.86, 1.43), (.01, 1.43)], C['winb'], 30); lathe([(.16, 1.34), (.12, 1.75), (.40, 1.95), (.42, 2.0), (.01, 1.92)], C['stone2'], 26)
    with at(T(0, 0, 1.95), S(.55)): ball((0, .05, .42), (.30, .22, .30), C['patina'], 20); tube(curve([(0, -.10, .62), (0, -.18, .92), (0, -.34, .98)], 4), [.13 - .005 * i for i in range(9)], C['patina'], 12); ball((0, -.36, .98), (.13, .17, .12), C['patina'], 16); tube([(0, -.50, .97), (0, -.68, .93)], [.06, .03], C['patina'], 10); [leafy([(s * .20, .05, .55), (s * .52, .16, .80), (s * .72, .30, .62)], .20, C['patina']) for s in (-1, 1)]  # a duck that takes itself seriously
def fleastall(sd, c1):
    """a table under a cloth, the goods are put on it by the game: the top is .86 high"""
    def f():
        box((0, 0, .80), (2.3, .95, .08), C['wood']); [tube([(x, y, 0), (x, y, .80)], .045, C['wood2'], 8) for x in (-1.05, 1.05) for y in (-.38, .38)]; grid(lambda u, v: (-1.17 + 2.34 * u, -.485 - .012 * math.sin(u * 40) * v, .85 - .55 * v), 40, 4, C[c1]); box((0, 0, .85), (2.34, .97, .02), C[c1])
        for x in (-1.2, 1.2): tube([(x, -.45, 0), (x, -.45, 2.05)], .035, C['wood2'], 8); tube([(x, .75, 0), (x, .75, 2.45)], .035, C['wood2'], 8)
        n = 9
        for i in range(n): x = -1.35 + i * .3; c = C[c1 if i % 2 == 0 else 'awnw']; V = [(x, -.85, 1.98), (x + .3, -.85, 1.98), (x + .3, .85, 2.50), (x, .85, 2.50)]; st.B.add(V, [(0, 1, 2, 3)], c, None, False); st.B.add([(a, b, z - .03) for a, b, z in V], [(3, 2, 1, 0)], c, None, False); st.B.add([(x, -.85, 1.98), (x + .3, -.85, 1.98), (x + .3, -.85, 1.80), (x, -.85, 1.80)], [(0, 3, 2, 1), (1, 2, 3, 0)], c, None, False)
        g = random.Random(sd); box((.8, .65, .18), (.55, .40, .36), C['planks' if 'planks' in C else 'board']); box((-.75, .70, .15), (.60, .42, .30), C['board'])
    return f
def crates():
    for x, y, z, s, a in ((0, 0, .30, .60, 6), (.68, .08, .26, .52, -12), (.10, .02, .85, .48, 24)):
        with at(T(x, y, z), R(a)): box((0, 0, 0), (s, s, s), C['board']); [box((p * s / 2, q * s / 2, 0), (.07, .07, s + .02), C['wood2']) for p in (-1, 1) for q in (-1, 1)]; [box((0, p * s / 2, q * s * .46), (s, .07, .07), C['wood2']) for p in (-1, 1) for q in (-1, 1)]
def hydrant():
    lathe([(.17, 0), (.17, .05), (.11, .07), (.11, .46), (.15, .48), (.15, .52), (.11, .58), (.04, .66), (.03, .70), (.01, .70)], C['redb'], 20)
    for s in (-1, 1): tube([(0, 0, .38), (s * .19, 0, .38)], .055, C['redb'], 12)

# ------------------------------------------------------------------ the reef
def coralbush(c1, c2, sd):
    def f():
        g = random.Random(sd); ball((0, 0, .05), (.40, .36, .12), C['rock'], 16, .16, 3, 3)
        def grow(p, d, l, r, n):
            e = p + d * l; tube([p - d * r * .5, e], [r, r * .82], C[c1], 8); ball(tuple(e), r * .88, C[c2 if not n else c1], 8)
            if n:
                for k in range(3): q = Vector((g.uniform(-.8, .8), g.uniform(-.8, .8), .35)); grow(e, (d + q).normalized(), l * g.uniform(.68, .85), r * .76, n - 1)
        for k in range(4): a = k * 1.57 + .5; grow(Vector((.12 * math.cos(a), .12 * math.sin(a), .06)), Vector((math.cos(a) * .55, math.sin(a) * .55, 1)).normalized(), .38, .085, 2)
    return f
def coralfan():
    ball((0, 0, .04), (.30, .24, .10), C['rock'], 16, .16, 3, 3)
    def grow(p, a, l, r, n):
        e = (p[0] + l * math.sin(a), p[1] + .03 * math.sin(a * 9), p[2] + l * math.cos(a)); tube([p, e], [r, r * .8], C['corp'], 6)
        if n: [grow(e, a + b, l * .80, r * .74, n - 1) for b in (-.42, .06, .46)[:3 if n > 1 else 2]]
        else: ball(e, .026, C['corp2'], 6)
    for a in (-.55, 0, .5): grow((0, 0, .06), a, .34, .038, 4)
def brain():
    V, F = An.melt(lambda: ball((0, 0, .26), (.62, .56, .44), C['cory'], 48, .06, 2, 3), .03, 3, .6); An.paint(V, F, 'cory', [(lambda v: (math.sin(v[0] * 19 + 3 * math.sin(v[1] * 9)) + math.sin(v[1] * 17 + 3 * math.sin(v[2] * 8 + v[0] * 5)) - .1) * .1, 'cory2')])
def kelp(sd):
    def f():
        g = random.Random(sd)
        for i in range(6):
            x, y = g.uniform(-.35, .35), g.uniform(-.35, .35); h = g.uniform(2.2, 3.9); P = curve([(x, y, 0), (x + g.uniform(-.2, .2), y + .1, h * .35), (x + g.uniform(-.35, .35), y - .1, h * .7), (x + g.uniform(-.3, .3), y, h)], 7); tube(P, .018, C['kelp'], 5)
            for j in range(2, len(P), 2): p = P[j]; a = j * 1.9 + i; d = (math.cos(a), math.sin(a)); q = [(p[0], p[1], p[2]), (p[0] + d[0] * .20, p[1] + d[1] * .20, p[2] + .10), (p[0] + d[0] * .42, p[1] + d[1] * .42, p[2] - .02)]; leafy(q, .075, C['kelp2' if j % 4 else 'kelp']); leafy([(a_, b_, c_ - .006) for a_, b_, c_ in q], .075, C['kelp2' if j % 4 else 'kelp'], (0, 0, -1))
    return f
def anemone():
    ball((0, 0, .10), (.24, .24, .15), C['corr' if 'corr' in C else 'coro'], 18)
    for i in range(38): r = .036 * math.sqrt(i) ; a = i * 2.39996; d = (math.cos(a), math.sin(a)); k = i / 38; Q = curve([(d[0] * r, d[1] * r, .20), (d[0] * (r + .06 + .10 * k), d[1] * (r + .06 + .10 * k), .40 - .06 * k), (d[0] * (r + .10 + .20 * k), d[1] * (r + .10 + .20 * k), .50 - .20 * k)], 3); tube(Q, [.026, .025, .024, .023, .021, .019, .017], C['corp2'], 6); ball(Q[-1], .026, C['corp'], 6)
def wreck():  # half a wooden ship lying on its side
    with at(T(0, 0, .2), R(24, 'Y'), R(4, 'X')):
        def hull(u, v, o=0): y = -4.2 + 6.4 * u; w = (1.75 - o) * math.sin(min(1, (u + .02) * 1.35) * pi / 2) ** .7; a = -.12 + 1.34 * v; z = -.55 + 2.2 * v + .75 * (1 - u) ** 3; return (w * math.sin(min(pi / 2, a * 1.25)), y - .9 * v * (1 - u) ** 2, z)
        for s in (-1, 1): grid(lambda u, v, s=s: (lambda p: (s * p[0], p[1], p[2]))(hull(u if s > 0 else 1 - u, v)), 30, 11, C['wreckw'], colf=lambda u, v: C['wreckw2'] if int(v * 11) % 2 else C['wreckw']); grid(lambda u, v, s=s: (lambda p: (s * p[0], p[1], p[2]))(hull(1 - u if s > 0 else u, v, .07)), 30, 11, C['wreckw'])
        for i in range(8):
            u = .16 + i * .115
            for s in (-1, 1): Q = [tuple((s * hull(u, v, .10)[0], hull(u, v)[1], hull(u, v)[2])) for v in np.linspace(.02, 1.10, 9)]; tube(Q, .062, C['wreckw2'], 7)
        grid(lambda u, v: (lambda p: (p[0] * (2 * v - 1) * .97, p[1], 1.10))(hull(u, .72)), 24, 8, C['wreckw2']); tube([(0, -.6, .4), (.15, -.9, 4.4)], [.15, .10], C['wreckw'], 12); tube([(-1.1, -.95, 3.5), (1.3, -.85, 3.7)], .07, C['wreckw2'], 9); tube([(0, -4.6, 2.2), (0, -6.2, 3.0)], [.11, .06], C['wreckw'], 9)
def ropeline():  # from the seabed up to the boat
    tube([(0, 0, .1), (0, 0, 11)], .022, C['ropec'], 6); prism([(-.42, .30), (-.34, .10), (-.05, .0), (.05, .0), (.34, .10), (.42, .30), (.24, .20), (.05, .16), (.04, .95), (-.04, .95), (-.05, .16), (-.24, .20)], .08, C['iron_']); tube([(-.26, 0, .82), (.26, 0, .82)], .035, C['wood2'], 8)

# ------------------------------------------------------------------ things to get around with. All look to -y, the ground (or the water line) is at z = 0
def tirew(r, w, hub, spokes=False):
    with at(R(90, 'Y')):
        lathe([(r * .70, -w / 2), (r * .93, -w / 2), (r, -w * .28), (r, w * .28), (r * .93, w / 2), (r * .70, w / 2)], C['tire'], 40); lathe([(.01, -w * .34), (r * .50, -w * .34), (r * .72, -w * .46), (r * .72, w * .46), (r * .50, w * .34), (.01, w * .34)], C[hub], 30)
        for s in (-1, 1): lathe([(.01, s * w * .50), (r * .20, s * w * .48), (r * .24, s * w * .34)][::s], C['chrome'], 20)
def truck():
    def sweep(P, w, col, r=.10):  # a side outline, w wide, with rounded shoulders
        n = len(P); V = []; F = []
        for x, k in ((-w / 2, .0), (-w / 2, r * .0), (-w / 2 + r, 1), (w / 2 - r, 1), (w / 2, 0), (w / 2, 0)): cy = sum(p[0] for p in P) / n; cz = sum(p[1] for p in P) / n; V += [(x, y + (0 if k else (cy - y) * r * .55), z + (0 if k else (cz - z) * r * .9)) for y, z in P]
        F = [(j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n) for j in range(1, 4) for i in range(n)]; F += [tuple(range(n, 2 * n)), tuple(range(5 * n - 1, 4 * n - 1, -1))]; st.B.add(V, F, C[col], None, False)
    sweep([(-2.05, .62), (-2.08, .95), (-1.95, 1.12), (-.86, 1.20), (-.62, 1.20), (-.62, .50), (-1.95, .50)], 1.10, 'trk', .16); sweep([(-.90, .46), (-.90, 1.18), (-.60, 1.82), (-.45, 1.92), (.34, 1.92), (.44, 1.84), (.44, .46)], 1.56, 'trk', .16)
    prism_yz([(-.905, 1.25), (-.668, 1.76), (-.55, 1.76), (-.78, 1.25)], 1.18, 'winb'); box((0, .45, 1.52), (.96, .05, .36), C['winb'])
    for s in (-1, 1): prism_yz([(-.58, 1.24), (-.40, 1.74), (.26, 1.74), (.26, 1.24)], .04, 'winb', s * .772); box((s * .785, .18, 1.10), (.03, .16, .035), C['chrome']); tube(curve([(s * .80, -.60, 1.25), (s * .96, -.66, 1.34)], 3), .014, C['chrome'], 6); ball((s * 1.0, -.66, 1.40), (.09, .03, .11), C['chrome'], 14)
    box((0, 0, .44), (1.0, 4.0, .16), C['iron_']); box((0, 1.38, .72), (1.70, 1.86, .10), C['deckw'])
    for s in (-1, 1): box((s * .86, 1.38, .92), (.07, 1.90, .42), C['trk2']); box((s * .88, 1.38, 1.14), (.12, 1.94, .06), C['deckw'])
    for y in (.45, 2.32): box((0, y, .92), (1.72, .07, .42), C['trk2'])
    for y, w in ((-1.35, .16), (1.55, .10)):
        for s in (-1, 1): grid(lambda u, v, s=s, y=y: (s * (.52 + .40 * (v if s > 0 else 1 - v)), y - .56 * math.cos(pi * u), .40 + .50 * math.sin(pi * u) ** .8 - .02), 18, 5, C['trk']); grid(lambda u, v, s=s, y=y: (s * (.52 + .40 * (1 - v if s > 0 else v)), y - .54 * math.cos(pi * u), .37 + .50 * math.sin(pi * u) ** .8 - .02), 18, 5, C['iron_'])
        for s in (-1, 1):
            grid(lambda u, v, s=s, y=y: (s * .92, y - .56 * math.cos(pi * (u if s < 0 else 1 - u)) * (1 - .10 * v), .40 + (.50 * math.sin(pi * u) ** .8 - .02) * (1 - .16 * v)), 18, 3, C['trk'])
            with at(T(s * .77, y, .40)): tirew(.40, .22, 'trk2')
            with at(T(s * .875, y, .40), R(s * 90, 'Y')): lathe([(.255, -.02), (.262, .010), (.240, .018), (.200, .004), (.004, .010)], C['trk2'], 30); lathe([(.105, -.01), (.105, .026), (.080, .044), (.004, .050)], C['chrome'], 24)
    for s in (-1, 1): box((s * .82, .10, .42), (.22, 1.6, .05), C['iron_']); ball((s * .66, -1.92, 1.02), (.15, .16, .15), C['chrome'], 20); ball((s * .66, -2.03, 1.02), (.115, .06, .115), C['trk2'], 18); ball((s * .78, 2.38, .80), (.06, .03, .06), C['redb'], 12)
    for i in range(6): box((0, -2.09, .66 + i * .062), (.74 - .03 * i, .04, .028), C['chrome'])
    tube(curve([(-.92, -2.14, .52), (-.5, -2.24, .52), (.5, -2.24, .52), (.92, -2.14, .52)], 4), .055, C['chrome'], 10); tube([(-.86, 2.44, .50), (.86, 2.44, .50)], .05, C['chrome'], 10); box((-.45, 1.0, .92), (.5, .5, .36), C['board']); tube(curve([(.35, 1.6, .84), (.60, 1.6, .84), (.60, 1.85, .84), (.35, 1.85, .84), (.35, 1.62, .87)], 5), .05, C['ropec'], 8)
def prism_yz(P, w, k, x=0):
    with at(T(x, 0, 0), R(90)): prism([(y, z) for y, z in P], w, C[k])
WR = .34; HUBR = (0, .52, WR); HUBF = (0, -.56, WR); BB = (0, .10, .29); SEAT = (0, .27, .82); HEAD = (0, -.38, .80)
def bicycle():
    t = lambda a, b, r=.017, c='bike': tube([a, b], r, C[c], 10); top = (0, .22, .70); hd = (0, -.41, .62)
    t(BB, top); t(top, HEAD); t(BB, hd, .020); t(hd, (0, -.355, .87), .022); t(top, SEAT, .013, 'chrome')
    for s in (-1, 1): t((s * .012, .22, .68), (s * .055, .52, WR), .009); t((s * .02, .10, .29), (s * .055, .52, WR), .010); tube(curve([(s * .035, -.415, .60), (s * .05, -.47, .48), (s * .05, -.56, WR)], 4), .012, C['bike'], 8); tube(curve([(0, -.35, .93), (s * .16, -.36, .97), (s * .27, -.24, .95), (s * .29, -.10, .92)], 5), .011, C['chrome'], 8); tube([(s * .283, -.19, .938), (s * .29, -.08, .915)], .018, C['leatherc'], 10)
    ball((0, -.35, .93), .025, C['chrome'], 12); ball((0, .33, .84), (.095, .12, .040), C['leatherc'], 18); ball((0, .20, .835), (.040, .14, .032), C['leatherc'], 14); ball((0, -.45, .78), (.05, .06, .05), C['chrome'], 14)
    for y in (.52, -.56): grid(lambda u, v, y=y: ((v - .5) * .07, y + (WR + .035) * math.cos(pi * (.08 + .72 * u) + (0 if y > 0 else .3)), WR + (WR + .035) * math.sin(pi * (.08 + .72 * u) + (0 if y > 0 else .3))), 22, 3, C['bike'], thick=(0, 0, -.004))
    box((0, .62, .755), (.18, .36, .014), C['chrome']); [t((s * .07, .72, .75), (s * .055, .52, WR), .007, 'chrome') for s in (-1, 1)]
    with at(T(0, -.64, .82)): lathe([(.10, -.10), (.135, .08), (.128, .08), (.095, -.09), (.01, -.09)], C['hat'], 20); lathe_ring2((0, 0, .08), .132, .012, 'leatherc')
def bikewheel():
    with at(R(90, 'Y')): lathe_ring2((0, 0, 0), WR - .02, .020, 'tire'); lathe_ring2((0, 0, 0), WR - .045, .011, 'chrome'); lathe([(.01, -.035), (.022, -.035), (.022, .035), (.01, .035)], C['chrome'], 12); [tube([(.018 * math.cos(a), .018 * math.sin(a), (.02 if i % 2 else -.02)), ((WR - .045) * math.cos(a + .3), (WR - .045) * math.sin(a + .3), 0)], .0028, C['chrome'], 4) for i in range(16) for a in (i * pi / 8,)]
def bikecrank():  # round the bottom bracket; pedals .17 away from it, .11 to the side
    with at(R(90, 'Y')): lathe_ring2((0, 0, .045), .085, .010, 'chrome'); [tube([(0, 0, .045), (.085 * math.cos(a), .085 * math.sin(a), .045)], .007, C['chrome'], 5) for a in np.linspace(0, 6.28, 5, False)]
    tube([(-.06, 0, 0), (.06, 0, 0)], .018, C['chrome'], 10)
    for s in (-1, 1): tube([(s * .06, 0, 0), (s * .07, 0, s * -.17)], .011, C['chrome'], 8)
def bikepedal(): box((0, 0, 0), (.09, .075, .022), C['black']); tube([(-.05, 0, 0), (.05, 0, 0)], .007, C['chrome'], 6)
def motorboat():
    def hull(u, v): y = -2.25 + 4.3 * u; w = .92 * min(1, math.sin(min(1, u * 1.75 + .01) * pi / 2) ** .75); z0 = -.28 + .55 * max(0, 1 - u * 2.4) ** 2; z1 = .52 + .24 * (1 - u) ** 2; k = v ** .55; return (w * math.sin(k * pi / 2) ** .8, y - .28 * v * max(0, 1 - u * 2.5), z0 + (z1 - z0) * v)
    for s in (-1, 1): grid(lambda u, v, s=s: (lambda p: (s * p[0], p[1], p[2]))(hull(u if s > 0 else 1 - u, v)), 30, 12, C['mbw'], colf=lambda u, v: C['mbr'] if v < .34 else C['mbw'] if v < .86 else C['deckw']); grid(lambda u, v, s=s: (lambda p: (s * p[0] * .95, p[1] * .985, p[2] + .02))(hull(1 - u if s > 0 else u, .30 + .70 * v)), 30, 6, C['mbw'])
    grid(lambda u, v: (lambda p: (p[0] * .955 * (2 * v - 1), p[1] * .985, .12))(hull(.10 + .89 * u, .55)), 20, 6, C['deckw']); m = [hull(.985, v) for v in np.linspace(0, 1, 9)]; st.B.add([(p[0], 2.03, p[2]) for p in m] + [(-p[0], 2.03, p[2]) for p in m[::-1]], [tuple(range(18)), tuple(range(17, -1, -1))], C['mbw'], None, False)
    grid(lambda u, v: (lambda p: (p[0] * .985 * (2 * v - 1), p[1], p[2] + .015 + .07 * math.sin(pi * v)))(hull(.005 + .36 * u, 1)), 18, 9, C['deckw'])  # the covered bow
    tube(curve([tuple(Vector(hull(u, 1)) * 1) for u in np.linspace(.99, 0.0, 9)], 3), .030, C['mbr'], 8); tube(curve([(-hull(u, 1)[0], *hull(u, 1)[1:]) for u in np.linspace(.99, 0.0, 9)], 3), .030, C['mbr'], 8)
    st.B.add([(-.66, -.70, .70), (.66, -.70, .70), (.56, -.52, 1.06), (-.56, -.52, 1.06), (-.80, -.30, .62), (.80, -.30, .62), (.66, -.28, 1.0), (-.66, -.28, 1.0)], [(0, 1, 2, 3), (3, 2, 1, 0), (4, 0, 3, 7), (7, 3, 0, 4), (1, 5, 6, 2), (2, 6, 5, 1)], C['winb'], None, False); tube([(-.70, -.28, 1.01), (-.57, -.52, 1.07), (.57, -.52, 1.07), (.70, -.28, 1.01)], .016, C['chrome'], 8)
    box((0, .30, .30), (1.30, .42, .36), C['leatherc']); box((0, .50, .62), (1.30, .12, .36), C['leatherc']); box((0, 1.45, .26), (1.36, .40, .28), C['leatherc'])
    with at(T(.30, -.42, .70), R(62, 'X')): lathe_ring2((0, 0, 0), .15, .013, 'chrome'); tube([(0, 0, 0), (0, 0, -.18)], .016, C['chrome'], 8); [tube([(0, 0, 0), (.15 * math.cos(a), .15 * math.sin(a), 0)], .009, C['chrome'], 6) for a in (.5, 2.6, 4.7)]
    box((0, 2.20, .62), (.34, .40, .42), C['iron_']); box((0, 2.20, .86), (.36, .44, .10), C['mbr']); box((0, 2.18, .10), (.13, .22, .80), C['iron_']); ball((0, 2.20, -.34), (.09, .24, .09), C['iron_'], 14); [leafy([(0, 2.46, -.34), (.10 * math.cos(a), 2.47, -.34 + .10 * math.sin(a)), (.19 * math.cos(a), 2.50, -.34 + .19 * math.sin(a))], .06, C['brass'], (0, 1, 0)) for a in (.4, 2.5, 4.6)]; box((0, 2.05, .56), (.24, .16, .16), C['iron_'])
def swampboat():  # a flat green skiff with a lantern on its bow and a small engine. The water line is at z = 0, it looks to -y
    n = 17; o, q = [], []
    for i in range(n): t = -1 + 2 * i / (n - 1); w = .62 - .14 * abs(t) ** 2.2; b = -.12 + .34 * max(0, (abs(t) - .5) / .5) ** 1.5; h = .34 + .08 * t * t; o += [(-w, 1.7 * t, h), (-w * .84, 1.7 * t, b), (w * .84, 1.7 * t, b), (w, 1.7 * t, h)]; y = 1.66 * t; q += [(-w + .045, y, h), (-w * .84 + .045, y, b + .035), (w * .84 - .045, y, b + .035), (w - .045, y, h)]
    F = [(i * 4 + k, (i + 1) * 4 + k, (i + 1) * 4 + k + 1, i * 4 + k + 1) for i in range(n - 1) for k in range(3)]; e = 4 * (n - 1); st.B.add(o, F + [(0, 1, 2, 3), (e + 3, e + 2, e + 1, e)], C['doorg'], None, False); st.B.add(q, [f[::-1] for f in F] + [(3, 2, 1, 0), (e, e + 1, e + 2, e + 3)], C['rotw2'], None, False)
    for k in (0, 3): tube([(o[i * 4 + k][0] * .965, o[i * 4 + k][1], o[i * 4 + k][2] + .005) for i in range(n)], .040, C['rotw2'], 9)
    for s in (-1, 1): box((0, s * 1.63, .425), (.98, .20, .05), C['rotw2'])
    W_ = lambda y, f: (.62 - .14 * abs(y / 1.7) ** 2.2) * f - .05
    for i in range(11): y = -1.10 + i * .22; box((0, y, .07), (2 * W_(y, .90), .20, .04), C['deckw' if i % 3 else 'rotw2'])
    for y in (-.60, .62): box((0, y, .345), (2 * W_(y, .985), .30, .05), C['deckw']); [box((s * .30, y, .20), (.05, .22, .25), C['rotw2']) for s in (-1, 1)]
    tube(curve([(0, -1.62, .36), (0, -1.63, .95), (0, -1.70, 1.28), (0, -1.88, 1.36)], 5), .026, C['iron_'], 9); tube([(0, -1.86, 1.36), (0, -1.86, 1.24)], .010, C['iron_'], 6)
    with at(T(0, -1.86, .90)): lathe([(.01, .0), (.085, .0), (.085, .04)], C['iron_'], 12); lathe([(.072, .04), (.10, .15), (.075, .25)], C['lamp'], 10, smooth=False); lathe([(.12, .25), (.03, .34)], C['iron_'], 12, smooth=False)
    for r, z in ((.15, .108), (.125, .128), (.15, .148)): lathe_ring2((.20, -.98, z), r, .018, 'ropec')
    box((0, 1.80, .54), (.24, .28, .28), C['iron_']); box((0, 1.80, .70), (.26, .30, .06), C['doorr']); box((0, 1.80, .10), (.09, .15, .66), C['iron_']); ball((0, 1.80, -.24), (.06, .17, .06), C['iron_'], 12); [leafy([(0, 1.965, -.24), (.07 * math.cos(a), 1.975, -.24 + .07 * math.sin(a)), (.13 * math.cos(a), 1.99, -.24 + .13 * math.sin(a))], .045, C['brass'], (0, 1, 0)) for a in (.4, 2.5, 4.6)]; tube([(.06, 1.68, .56), (.14, 1.36, .60)], .020, C['iron_'], 8)
def plane():  # the water line of the floats is at z = 0
    F = [(-2.55, 1.45, .40, .42), (-2.35, 1.45, .50, .52), (-1.6, 1.46, .55, .58), (-.6, 1.52, .56, .66), (.5, 1.52, .50, .60), (1.6, 1.56, .34, .42), (2.7, 1.66, .18, .24), (3.3, 1.72, .06, .14)]; P = curve([(0, a, b) for a, b, c, d in F], 5); m = len(P); u = np.linspace(0, len(F) - 1, m); rr = [(float(np.interp(k, range(len(F)), [f[2] for f in F])), float(np.interp(k, range(len(F)), [f[3] for f in F]))) for k in u]; keep = st.seg; st.seg = lambda q: q; tube(P, rr, C['planey'], 30, colf=lambda v: C['planew'] if v[2] < 1.34 + .05 * v[1] else C['planer'] if 1.34 + .05 * v[1] <= v[2] < 1.44 + .05 * v[1] else C['planey']); st.seg = keep
    with at(T(0, -2.55, 1.45), R(90, 'X')): lathe([(.44, -.02), (.46, .10), (.40, .20), (.20, .22), (.01, .22)], C['chrome'], 30); [tube([(.25 * math.cos(a), .25 * math.sin(a), .16), (.37 * math.cos(a), .37 * math.sin(a), .20)], .055, C['iron_'], 8) for a in np.linspace(0, 6.28, 9, False)]
    def wing(half, y, z, ch, th, up, col):
        for s in (-1, 1):
            n = 10; A = [(math.cos(t), math.sin(t)) for t in np.linspace(0, 2 * pi, 20, False)]; V = []
            for i in range(n + 1): t = i / n; c = ch * (1 - .30 * t ** 2) * (1 if t < .96 else .72); V += [(s * half * t, y + c / 2 * a * (1 if a < 0 else 1), z + up * t + th * b * (1 - .5 * t) * (1 - .45 * (a + 1) / 2)) for a, b in A]
            Fc = [(i * 20 + k, i * 20 + (k + 1) % 20, (i + 1) * 20 + (k + 1) % 20, (i + 1) * 20 + k) for i in range(n) for k in range(20)] + [tuple(n * 20 + k for k in range(20))]; Fc = [f[::-1] for f in Fc] if s > 0 else Fc; st.B.add(V, Fc, np.array([C['planer'] if .74 < (f // 20) / n < .88 else C[col] for f in range(n * 20)] + [C[col]]))
    wing(4.1, -.72, 2.26, 1.36, .10, .22, 'planey'); wing(1.35, 2.95, 1.78, .78, .045, .02, 'planey'); prism_yz([(2.55, 1.78), (3.02, 2.62), (3.34, 2.64), (3.42, 1.70)], .06, 'planer')
    prism_yz([(-1.42, 1.96), (-1.02, 2.20), (-.10, 2.22), (.62, 1.96)], .80, 'winb'); box((0, -.70, 2.16), (.86, .9, .06), C['planey']); [box((s * .555, -.45, 1.56), (.02, .62, .80), C['planew']) for s in (-1, 1)]; [box((s * .562, .42, 1.78), (.02, .46, .30), C['winb']) for s in (-1, 1)]
    for s in (-1, 1):
        x = s * 1.12; keep = st.seg; st.seg = lambda q: q; Q = curve([(x, -2.7, .30), (x, -2.3, .14), (x, -1.2, .06), (x, .4, .06), (x, 1.5, .16), (x, 2.0, .24)], 5); k = len(Q); tube(Q, [(.27 * math.sin(pi * min(1, .06 + .93 * i / (k - 1))) ** .45, .25 * math.sin(pi * min(1, .06 + .93 * i / (k - 1))) ** .45) for i in range(k)], C['planew'], 22, colf=lambda v: C['planer'] if v[2] < -.02 else C['planew']); st.seg = keep
        for y in (-1.3, .45): tube([(x, y, .26), (s * .42, y * .8 - .05, 1.12)], .036, C['chrome'], 8)
        tube([(x, -1.3, .26), (s * .42, .31, 1.12)], .020, C['chrome'], 6); tube([(s * .50, -.60, 1.30), (s * 2.3, -.70, 2.32)], .032, C['planew'], 8); prism_yz([(1.75, .30), (2.05, .56), (2.14, .30)], .03, 'planer', x)
    for y in (-1.3, .45): tube([(-1.12, y, .24), (1.12, y, .24)], .026, C['chrome'], 8)
def prop():
    lathe_y([(.01, -.24), (.07, -.18), (.11, -.06), (.12, .06), (.01, .06)], 'planer')
    for s in (-1, 1): leafy([(0, .0, s * .05), (s * .05, -.015, s * .42), (s * .02, .0, s * .92)], .115, C['board'], (0, -1, 0)); leafy([(0, .012, s * .05), (s * .05, .0, s * .42), (s * .02, .012, s * .92)], .115, C['board'], (0, 1, 0))
def lathe_y(P, k):
    with at(R(-90, 'X')): lathe(P, C[k], 20)
def helmet():  # round the middle of the head
    ball((0, .01, .01), (.255, .265, .265), C['bellb'], 34); lathe([(.19, -.30), (.205, -.29), (.200, -.20), (.205, -.13), (.18, -.12)], C['bellb'], 34); lathe([(.20, -.21), (.275, -.24), (.30, -.29), (.33, -.33), (.32, -.36), (.18, -.36)], C['brassy'], 34); lathe_ring2((0, 0, -.225), .262, .018, 'brassy')
    with at(T(0, -.225, .02), R(90, 'X')): lathe([(.105, -.03), (.135, -.02), (.135, .045), (.112, .05), (.105, .03)], C['brassy'], 28); lathe([(.108, .034), (.06, .044), (.004, .047)], C['winb'], 24); [ball((.123 * math.cos(a), .123 * math.sin(a), .05), .010, C['coin2'], 6) for a in np.linspace(0, 6.28, 10, False)]
    for s in (-1, 1):
        with at(T(s * .225, -.03, .05), R(s * 90, 'Y')): lathe([(.062, -.03), (.085, -.02), (.085, .04), (.066, .045), (.062, .025)], C['brassy'], 22); lathe([(.064, .035), (.004, .042)], C['winb'], 18)
    tube(curve([(0, .20, .16), (0, .36, .12), (0, .39, -.10), (0, .27, -.345)], 5), .034, C['rubber'], 10); ball((0, .01, .275), (.05, .05, .03), C['brassy'], 12)
def airtank():  # on the back, the middle of the back is the origin
    for s in (-1, 1): lathe_t(s * .085, .10)
    tube([(-.085, .10, .30), (.085, .10, .30)], .020, C['chrome'], 10); tube([(0, .10, .29), (0, .115, .34)], .036, C['chrome'], 14)
    box((0, -.02, .02), (.34, .05, .05), C['leatherc']); box((0, -.02, -.20), (.34, .05, .05), C['leatherc'])
def lathe_t(x, y):
    with at(T(x, y, -.30)): lathe([(.01, 0), (.06, .01), (.078, .05), (.078, .50), (.05, .56), (.022, .58), (.022, .63), (.01, .63)], C['planey'], 22); lathe([(.079, .38), (.081, .39), (.081, .44), (.079, .45)], C['iron_'], 22)
def puddle():  # what a leaking roof leaves on the floor, and a bucket would be nice
    ball((0, 0, .0), (.62, .46, .022), C['winb'], 30, .14, 2.2, 3); ball((.72, .34, .0), (.17, .13, .016), C['winb'], 18, .1, 3, 1)
def shards():
    g = random.Random(6)
    for i in range(16): a, r = g.uniform(0, 6.28), g.uniform(.08, .60); s = g.uniform(.05, .13); b = g.uniform(0, 6.28); st.B.add([(r * math.cos(a) + s * math.cos(b + k * 2.1) * q, r * math.sin(a) + s * math.sin(b + k * 2.1) * q, z) for z in (.006, .02) for k, q in ((0, 1.3), (1, .8), (2, 1))], [(3, 4, 5), (2, 1, 0), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], C['ice2'], None, False)
def looseboard():
    box((0, 0, .012), (1.25, .26, .024), C['black'])
    with at(T(-.02, .02, .10), R(8), R(-9, 'Y')): box((0, 0, 0), (1.20, .22, .035), C['board'])
    [tube([(x, .05, .02), (x + .02, .05, .12)], .008, C['steel'], 5) for x in (-.5, .1, .52)]
def track():  # a paw print, nearly flat
    ball((0, .03, .004), (.060, .052, .010), C['seed'], 14); [ball((x, y, .004), (.023, .030, .009), C['seed'], 10) for x, y in ((-.062, -.040), (-.024, -.075), (.024, -.075), (.062, -.040))]
def dart():  # flies to -y
    tube([(0, -.13, 0), (0, -.045, 0)], .0045, C['steel'], 6); tube([(0, -.05, 0), (0, .035, 0)], .017, C['corr'], 12); tube([(0, -.012, 0), (0, .004, 0)], .0185, C['brassy'], 12); lathe_y = curve([(0, .035, 0), (0, .06, 0), (0, .115, 0)], 4); tube(lathe_y, [(.015 + .024 * k / 8, .015 + .024 * k / 8) for k in range(len(lathe_y))], C['corr2'], 12)
def bitten():  # leaves something has been chewing on
    for i in range(5): a = i * 1.257; leafy([(0, 0, 0), (.16 * math.cos(a), .16 * math.sin(a), .20), (.26 * math.cos(a), .26 * math.sin(a), .22)], .075, C['leaf2']); ball((.27 * math.cos(a), .27 * math.sin(a), .222), (.035, .035, .008), C['wood2'], 8)
    [ball((.34 * math.cos(b), .34 * math.sin(b), .02), (.05, .03, .012), C['leaf'], 8) for b in (.5, 2.0, 3.8, 5.2)]
def post_(): tube([(0, 0, 0), (0, 0, 1.0)], .05, C['wood2'], 8)

# ------------------------------------------------------------------ all models. (function, leaf cards, sky it sees: 0 for none)
def models():
    b = 'brick brick2 brick3 brick4'.split(); H = {'house1': townhouse(6.2, 2, 'brick', 'slate', 'awna'), 'house2': townhouse(5.0, 3, 'brick4', 'slate2', 'awnb', 'doorr', True), 'house3': townhouse(6.6, 1, 'brick2', 'slate', 'awn', 'doorg', True), 'house4': townhouse(4.8, 3, 'brick3', 'slate2', None, 'doorr')}
    M = {n: (f, False, .8) for n, f in H.items()}
    M.update(cactus1=(cactus(1), 0, 1.2), cactus2=(cactus(2), 0, 1.2), mesa1=(mesa(1), 0, 1.2), mesa2=(mesa(7), 0, 1.2), tumble=(tumble, 0, 0), ribs=(ribs, 0, 1.2), arch=(arch, 0, 1.2), tent=(tent, 0, 1.0), jtree1=(bigtree(1), 1, 2.), jtree2=(bigtree(4), 1, 2.), fern1=(fern(1), 0, 0), fern2=(fern(2), 0, 0), broad1=(broad(1), 0, 0), broad2=(broad(3), 0, 0), pyramid=(pyramid, 0, 1.5), bigbloom=(bigbloom, 0, .6),
        igloo=(igloo, 0, 1.0), iceberg=(iceberg, 0, 0), snowman=(snowman, 0, .8), cabin=(cabin, 0, 1.0), hut=(lambda: cabin('slate2'), 0, 1.0), basalt1=(basalts(1), 0, 1.2), basalt2=(basalts(5), 0, 1.2), rim=(rim(1.), 0, .8), fountain=(fountain, 0, .9), flea1=(fleastall(1, 'awna'), 0, .9), flea2=(fleastall(2, 'awn'), 0, .9), flea3=(fleastall(3, 'awnb'), 0, .9), crates=(crates, 0, .8), hydrant=(hydrant, 0, .5),
        coral1=(coralbush('coro', 'coro2', 1), 0, .8), coral2=(coralbush('corr', 'corr2', 5), 0, .8), coralfan=(coralfan, 0, 0), brain=(brain, 0, .6), kelp1=(kelp(1), 0, 0), kelp2=(kelp(4), 0, 0), anemone=(anemone, 0, .4), swtree1=(swamptree(1), 1, 2.), swtree2=(swamptree(4), 1, 2.), knees=(knees, 0, .5), bogstump=(bogstump, 0, .8), driftlog=(driftlog, 0, .3), stilthut=(stilthut, 0, 1.2), wreck=(wreck, 0, 1.2), ropeline=(ropeline, 0, 0),
        truck=(truck, 0, .9), bicycle=(bicycle, 0, 0), bikewheel=(bikewheel, 0, 0), bikecrank=(bikecrank, 0, 0), bikepedal=(bikepedal, 0, 0), motorboat=(motorboat, 0, .8), swampboat=(swampboat, 0, .5), plane=(plane, 0, .8), prop=(prop, 0, 0), helmet=(helmet, 0, .2), airtank=(airtank, 0, .2), puddle=(puddle, 0, 0), shards=(shards, 0, 0), looseboard=(looseboard, 0, .3), track=(track, 0, 0), dart=(dart, 0, 0), bitten=(bitten, 0, 0))
    for n in An.NAMES: M['a_%s_b' % n] = (lambda n=n: An.trunk(n), 0, .3); M['a_%s_f' % n] = (lambda n=n: An.leg(n, 1), 0, 0); M['a_%s_h' % n] = (lambda n=n: An.leg(n, 0), 0, 0); M['a_%s_l' % n] = (lambda n=n: An.lids(n), 0, 0)
    return M
FREE = set('bicycle bikewheel bikecrank bikepedal motorboat swampboat plane prop helmet airtank puddle shards looseboard track dart driftlog'.split())      # nothing under them that takes light away
def icons():  # pictures for the menus, behind the ones of items.py
    import items2 as J
    bike = lambda: (bicycle(), [(st.B.push(T(*h)), bikewheel(), st.B.pop()) for h in (HUBR, HUBF)], (st.B.push(T(*BB)), bikecrank(), st.B.pop()))
    return [(truck, (56, 0)), (bike, (72, 0)), (motorboat, (56, 0)), (helmet, (24, 0)), (lambda: (plane(), (st.B.push(T(0, -2.82, 1.45)), prop(), st.B.pop())), (48, 0)), (J.mapicon, (0, 0)), (J.paw, (0, 0)), (J.wrench, (0, 0))]

# ------------------------------------------------------------------ where everything stands
def layout(X):
    """X: export.py, for its lists INST, RECT, PTS and KINDS"""
    K = X.KINDS; mz = lambda k: -1000. * k
    for k in range(2, PLACES):
        g = random.Random(k * 31); oy = mz(k); taken = []; H = lambda x, y: float(height(k, x, y))
        def put(n, x, y, yaw=0, s=1., rad=0, kind='still', z=None, r=None): X.INST.append((n, x, y + oy, H(x, y) if z is None else z, yaw, s, rad, K[kind])); taken.append((x, y, r if r is not None else rad + .4))
        def rect(x, y, hx, hy, yaw=0, h=0, surf=0): X.RECT.append((x, -(y + oy), hx, hy, math.radians(yaw), h, surf))
        def pt(n, x, y, z=None, w=0.): X.PTS.append((n, x, H(x, y) if z is None else z, -(y + oy), w))
        def free(x, y, r): f = fields(k, np.array([x]), np.array([y]))[0]; return all(math.hypot(x - a, y - b) > r + c for a, b, c in taken) and f[0] < -.35 - r * .2 and f[2] < -.2
        def dry(x, y): return H(x, y) > .3
        def scatter(names, n, smin, smax, rad, kind='still', near=33., gap=.5, ok=None, sand=None):
            m = 0
            for _ in range(n * 60):
                if m >= n: break
                a, r = g.uniform(0, 6.283), near * math.sqrt(g.random()); x, y = r * math.cos(a), r * math.sin(a)
                if not free(x, y, rad + gap + (1.0 if kind in ('ore', 'dark') else 0)) or not dry(x, y) or (ok and not ok(x, y)): continue
                if sand is not None and (fields(k, np.array([x]), np.array([y]))[0][1] > 0) != sand: continue
                s = g.uniform(smin, smax); put(g.choice(names), x, y, g.uniform(0, 360), s, rad * s, kind, r=rad * s + (.8 if kind in ('ore', 'dark') else .3 if rad else .05)); m += 1
        if k in BEACH:  # everybody comes ashore on a small pier in the south
            by = BEACH[k]; L = 26 * .27; put('dock2', 0, by + 1.2, -90, 1, z=0, r=2.4); rect(0, by + 1.2 - L / 2, .85, L / 2, 0, .14, 1); e = by + 1.2 - L; pt('spawn%d' % k, 0, e + 1.0, .14, pi); pt('moor%d' % k, 1.95, e + 1.0, WL); pt('plane%d' % k, -5.4, e - .4, WL); taken.append((0, by + 3, 2.5))
            for a, n, s in ((40, 'isle1', 34), (150, 'isle2', 40), (250, 'isle1', 30)): X.INST.append((n, 170 * math.cos(math.radians(a)), oy + 170 * math.sin(math.radians(a)), -.6, a, s, 0, K['still']))
        if k in (DESERT, CITY): pt('spawn%d' % k, .3, -27.5, None, pi); pt('truck%d' % k, 3.2 if k == DESERT else 2.0, -29.0, None, pi); taken += [(3, -29, 3.4), (0, -27, 2)]
        if k in PONDS: q = PONDS[k]; taken.append((q[0], q[1], max(q[2:]) * 1.05)); pt('pond%d' % k, q[0], q[1], 0, max(q[2:]))
        if k == DESERT:
            for x, y, a in ((-13, 20, 0), (-18.6, 15, 90), (-9.5, 11, 180)): put('arch', x, y, a, 1, 0, r=2.0); q = math.radians(a); [rect(x + s * 1.35 * math.cos(q), y + s * 1.35 * math.sin(q), .30, .30, a) for s in (-1, 1)]
            put('ribs', 17, -11, 35, 1.15, 0, r=3.); [rect(17 + (-math.sin(math.radians(35))) * t, -11 + math.cos(math.radians(35)) * t, .55, .7, 35) for t in (-2.4, -1., .4, 1.6)]; put('tent', -5.8, -15, 28, 1.05, 0, r=2.6); rect(-5.8, -15, 1.35, 1.35, 28)
            for x, y in ((18.8, 12.6), (8.0, 13.8), (19.4, 6.0), (9.4, 4.2)): put('palm', x, y, g.uniform(0, 360), g.uniform(1.05, 1.3), .3, 'palm')
            for i in range(9): a = i * .7 + .25; r = 30.5 + 2 * math.sin(i * 2.3); (abs(math.degrees(a) % 360 - 270) > 16) and put(g.choice(('mesa1', 'mesa2')), r * math.cos(a), r * math.sin(a), g.uniform(0, 360), g.uniform(2.0, 3.1), 2.3)
            scatter(('mesa1', 'mesa2'), 5, .7, 1.2, 1.0); scatter(('cactus1', 'cactus2'), 17, .8, 1.25, .34); scatter(('tumble',), 9, .8, 1.3, 0); scatter(('rock1', 'rock2'), 9, .7, 1.2, .6)
            for i in range(26): a = g.uniform(0, 6.28); q = PONDS[k]; r = g.uniform(1.12, 1.8); x, y = q[0] + q[2] * r * math.cos(a), q[1] + q[3] * r * math.sin(a); put(g.choice(('reeds1', 'reeds2')) if r < 1.25 else g.choice(('tuft1', 'tuft2', 'flowerp')), x, y, g.uniform(0, 360), g.uniform(.9, 1.3), 0, 'deco', r=0)
        if k == JUNGLE:
            put('pyramid', 9, 17, 0, 1.0, 0, r=5.6); rect(9, 17, 3.6, 3.6); put('ruin', 3.2, 11.5, 30, 1.1, .55); put('ruin', 15.2, 10.8, 100, 1.2, .55); scatter(('jtree1', 'jtree2'), 26, .85, 1.25, .75, gap=1.0); scatter(('palm',), 8, 1., 1.3, .3, 'palm', sand=True); scatter(('bigbloom',), 5, .9, 1.4, .5); scatter(('broad1', 'broad2'), 34, .9, 1.5, 0); scatter(('fern1', 'fern2'), 60, .8, 1.4, 0); scatter(('rock1', 'rock2'), 7, .7, 1.2, .6); scatter(('tuft1', 'tuft2', 'flowerp', 'flowery'), 40, .9, 1.5, 0, 'deco')
            for i in range(9): a = g.uniform(0, 6.28); q = PONDS[k]; put(g.choice(('reeds1', 'reeds2')), q[0] + q[2] * 1.05 * math.cos(a), q[1] + q[3] * 1.05 * math.sin(a), g.uniform(0, 360), 1.1, 0, 'deco', r=0); i < 5 and put('lily', q[0] + q[2] * .6 * math.cos(a), q[1] + q[3] * .6 * math.sin(a), 0, 1.2, 0, 'water', z=WL + .02, r=0)
        if k == SNOW:
            put('cabin', -11, 4.2, 12, 1.1, 0, r=3.2); rect(-11, 4.2, 2.15, 1.85, 12); put('igloo', 3, 19, 0, 1.15, 0, r=2.6); rect(3, 19.1, 1.75, 1.75); rect(2.2, 17.2, .22, .55); rect(3.8, 17.2, .22, .55); put('snowman', -6.2, .8, 24, 1.0, .5); put('lamp', -7.2, -2.0, 0, 1, .15); put('lamp', 1.6, BEACH[k] + 3.2, 0, 1, .15); scatter(('pine',), 34, .9, 1.45, .4, 'pine', gap=.9); scatter(('iceberg',), 7, .5, .9, .8); scatter(('rock1', 'rock2'), 9, .8, 1.5, .6)
            for i in range(14): a = g.uniform(0, 6.28); r = g.uniform(39, 58); (abs(math.degrees(a) - 270) > 22) and X.INST.append(('iceberg', r * math.cos(a), oy + r * math.sin(a), -.7, math.degrees(a), g.uniform(1.2, 3.4), 0, K['still']))
        if k == VOLCANO:
            for a in range(0, 90, 15): rect(CONE[0], CONE[1], 8.3, 8.3 * math.tan(math.radians(7.5)) + .9, a); rect(CONE[0], CONE[1], 8.3 * math.tan(math.radians(7.5)) + .9, 8.3, a)
            taken.append((CONE[0], CONE[1], 9.6))
            for x, y, r in LAVA: put('rim', x, y, 0, r + .25, 0, r=r + 1.2); [rect(x, y, r + .35, (r + .35) * .42, a) for a in (0, 45, 90, 135)]
            put('hut', -17, -10.6, -20, .95, 0, r=3.); rect(-17, -10.6, 1.86, 1.6, -20)
            for i in range(9): scatter(('ore',), 1, .95, 1.2, 1.0, 'ore', ok=lambda x, y: math.hypot(x - CONE[0], y - CONE[1]) < 17)
            scatter(('darkore',), 4, 1.05, 1.25, .95, 'dark'); scatter(('basalt1', 'basalt2'), 15, .8, 1.5, .9); scatter(('treebare',), 9, .8, 1.15, .4); scatter(('rock1', 'rock2'), 14, .7, 1.5, .6); scatter(('tuft1', 'tuft2'), 26, .8, 1.2, 0, 'deco'); scatter(('palm',), 4, 1., 1.2, .3, 'palm', sand=True)
        if k == CITY:
            seq = ['house1', 'house2', 'house3', 'house4', 'house2', 'house1', 'house4', 'house3']; wd = dict(house1=6.2, house2=5.0, house3=6.6, house4=4.8); D = 5.
            def row(cx, cy, yaw, names):  # a line of houses whose fronts stand on a line through (cx, cy)
                a = math.radians(yaw); u = (math.cos(a), math.sin(a)); v = (-math.sin(a), math.cos(a)); L = sum(wd[n] for n in names); t = -L / 2
                for n in names: t += wd[n] / 2; X.INST.append((n, cx + u[0] * t, cy + u[1] * t + oy, .5, yaw, 1., 0, K['still'])); t += wd[n] / 2
                rect(cx + v[0] * D / 2, cy + v[1] * D / 2, L / 2, D / 2, yaw)
            row(0, 22, 0, ['house2', 'house3', 'house1', 'house4', 'house3', 'house2', 'house1']); row(-22, 2, 90, ['house1', 'house4', 'house2', 'house3', 'house4', 'house1']); row(22, 2, -90, ['house3', 'house1', 'house4', 'house2', 'house1', 'house4']); row(-14.2, -18, 180, ['house4', 'house3', 'house2', 'house4']); row(14.2, -18, 180, ['house2', 'house1', 'house4', 'house2']); [rect(s * 4.2, -30, .4, 12) for s in (-1, 1)]; rect(0, -33.5, 5, .4)
            put('fountain', 0, 6, 0, 1.0, 2.15, r=3.4); taken.append((0, -22, 4))
            for i, (x, y, a) in enumerate(((7.5, 1.5, -62), (9.5, 6.5, -90), (7.5, 11.5, -118))): put('flea%d' % (i + 1), x, y, a, 1.0, 0, r=1.8); q = math.radians(a); rect(x, y, 1.2, .55, a); b = (-math.sin(q), math.cos(q)); pt('flea', x, y, .5, q); pt('fleaman', x + b[0] * 1.05, y + b[1] * 1.05, .5, q)
            pt('collector', -5.2, 12.5, None, .5); taken.append((-5.2, 12.5, 1.2))
            for x, y in ((-5, -4), (5, -4), (-5, 15), (5, 15), (-18.5, -10), (18.5, -10), (-4.6, -15), (4.6, -15)): put('lamp', x, y, 0, 1, .15)
            for x, y, s in ((-14, 3, 1.35), (-17.5, 6, 1.15), (-10.6, 6.0, 1.1), (-17, -.6, 1.1)): put('tree3', x, y, g.uniform(0, 360), s, .4, 'plain')
            for x, y, a in ((18, 14, 10), (-19, 16, 70), (15.5, -14, -30), (12.6, 14.2, 30)): put('crates', x, y, a, 1.0, .8)
            for x, y in ((-7, -15.4), (19.2, 4)): put('hydrant', x, y, 0, 1, .2)
            for x, y in ((-12, 0), (-18.6, 3), (-14.5, 6.2)): put(g.choice(('bush1', 'bush2')), x, y, 0, .9, .5)
            for i in range(30): a = g.uniform(0, 6.28); r = math.sqrt(g.random()); put(g.choice(('tuft1', 'flowerp', 'flowerw', 'flowery', 'flowerb')), -14 + 6.2 * r * math.cos(a), 3 + 5.2 * r * math.sin(a), 0, g.uniform(.9, 1.4), 0, 'deco', r=0)
            X.benches(((-7.4, 2.4), (-9.0, 7.2), (-10.5, -2.0), (-15.5, 8.6)), lambda x, y: fields(k, x, y), H, oy)      # on the edge of the little park, looking at the square
        if k == REEF:
            pt('spawn%d' % k, 0, -24, None, pi); pt('moor%d' % k, 1.2, -25.4, 10.6); put('ropeline', 1.2, -26.5, 0, 1., .3, r=2.); put('wreck', 5, 8, 40, 1.25, 0, r=5.5); q = math.radians(40); [rect(5 - math.sin(q) * t, 8 + math.cos(q) * t, 1.7, 1.2, 40) for t in (-3.6, -1.6, .4, 2.0)]
            scatter(('coral1', 'coral2'), 34, .8, 1.7, .5, gap=.35, near=31); scatter(('coralfan',), 20, .8, 1.5, .25, near=31); scatter(('brain',), 14, .8, 1.7, .62, near=31); scatter(('kelp1', 'kelp2'), 30, .9, 1.4, .25, near=31, gap=.3); scatter(('anemone',), 24, .8, 1.5, 0, near=30); scatter(('rock1', 'rock2'), 20, .8, 2.2, .6, near=32)
        if k == SWAMP:
            pt('punt%d' % k, -1.62, e + 1.0, WL)      # the swamp boat, on the other side of the pier
            put('stilthut', 9.6, 17.9, 0, 1.0, 0, r=3.2); rect(9.6, 17.6, 1.95, 1.85); rect(9.6, 15.6, .40, .30); put('lamp', 7.9, 13.0, 0, 1, .15); put('lamp', 1.7, BEACH[k] + 3.2, 0, 1, .15); put('lamp', -8.6, -8.4, 0, 1, .15); put('lamp', 4.2, 3.0, 0, 1, .15); taken.append((9.5, 13.4, 1.6))
            walk = [(float(p[0]), float(p[1])) for q in TRAILS[k] for p in curve([(a, b, 0) for a, b in q], 14)]; wade = lambda x, y, r: all(math.hypot(x - a, y - b) > r + c for a, b, c in taken) and min(math.hypot(x - a, y - b) for a, b in walk) > 1.3 + r * .6 and float(coast(k, x, y)) > 7
            def inwater(names, n, smin, smax, rad, lo, hi, gap=.5, kind='still'):  # lo, hi: from the middle of a puddle to its shore
                m = 0
                for _ in range(n * 80):
                    if m >= n: break
                    q = g.choice(PUDS); a = g.uniform(0, 6.283); r = g.uniform(lo, hi); x, y = q[0] + q[2] * r * math.cos(a), q[1] + q[3] * r * math.sin(a); e = float(pudr(np.float64(x), np.float64(y))); s = g.uniform(smin, smax)
                    if not lo <= e <= hi or not wade(x, y, rad * s + gap): continue
                    put(g.choice(names), x, y, g.uniform(0, 360), s, rad * s, kind, r=rad * s + (.25 if rad else 0)); m += 1
            inwater(('swtree1', 'swtree2'), 13, .85, 1.2, .62, .55, 1.0, 1.3); inwater(('bogstump',), 7, .7, 1.15, .5, .5, 1.0, .8); inwater(('knees',), 16, .7, 1.2, .30, .6, 1.02, .3); scatter(('swtree1', 'swtree2'), 24, .85, 1.25, .62, gap=1.0); scatter(('treebare',), 7, .8, 1.1, .4); scatter(('bogstump',), 5, .8, 1.2, .5); scatter(('rock1', 'rock2'), 8, .7, 1.2, .6)
            inwater(('reeds1', 'reeds2'), 74, .9, 1.45, 0, .86, 1.10, .15, 'deco'); scatter(('fern1', 'fern2'), 46, .7, 1.2, 0); scatter(('broad1', 'broad2'), 10, .8, 1.2, 0); scatter(('tuft1', 'tuft2'), 90, .9, 1.6, 0, 'deco')
    # the town and the island get a truck, a plane and a bigger boat
    P = {p[0]: p for p in X.PTS}; X.PTS += [('truck0', 25.4, float(X.height(25.4, -2.6)), 2.6, 0.), ('moor0', P['boat1'][1], P['boat1'][2], P['boat1'][3] + .28, 0.), ('moor1', P['boat2'][1], P['boat2'][2], P['boat2'][3] + .28, 0.), ('plane0', P['dock1'][1] + 4.4, WL, P['dock1'][3] - 5.6, 0.), ('plane1', P['dock2'][1] - 2.2, WL, P['dock2'][3] - 5.6, 0.), ('spawn0', P['dock1'][1] - 1.4, .14, P['dock1'][3], -pi / 2), ('spawn1', P['dock2'][1] + 1.4, .14, P['dock2'][3], pi / 2), ('road0', 26.6, float(X.height(27.4, -1.8)), .6, 0.)]
