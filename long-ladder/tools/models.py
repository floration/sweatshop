# models.py - every model of LONG LADDER, made in Blender with kit.py. One tile is 1 unit, y is up, people look toward +z.
#   blender -b -P tools/models.py -- look    pictures into obj/look_*.png
#   blender -b -P tools/models.py -- pack    everything into data/pack.bin
import sys, os, math, struct, zlib, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from kit import *
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else ['look']
K_PLASTER, K_TILE, K_LEAF, K_ROOF, K_STRIPE = 40, 41, 42, 44, 45
WHITE = 0xffffff; WOOD = 0xd9a05c; SKIN = 0xf0b78e; BLUE = 0x2c6a86; SHIRT = 0xf4e3c4; CAP = 0xe0a526; RED = 0xdc3d2a; NAVY = 0x2b63b8; BOOT = 0x6b3f28


# ------------------------------------------------------------------ the ladder: five tiles, two rungs a tile, so a head fits between them
def ladder():
    ps = []; HX = 2.46; mid = 2.0
    for z in (-.24, .24):
        ps.append(box((mid, 0, z), (HX - .34, .034, .021), WOOD, .008, kind=K_WOOD, ro=.55))
        ps.append(box((mid + HX - .17, 0, z), (.17, .0345, .0215), RED, .008, ro=.35)); ps.append(box((mid - HX + .17, 0, z), (.17, .0345, .0215), NAVY, .008, ro=.35))
        for x, c in ((mid + HX, 0x3a3230), (mid - HX, 0x3a3230)): ps.append(box((x, 0, z), (.018, .040, .027), c, .008, ro=.7))
        for k in range(10): ps.append(ball((k * .5 - .25, 0, z * 1.095), (.013, .013, .006), 0xb8b2a6, 10, kind=K_METAL, ro=.35, me=.8))
    for k in range(10): x = k * .5 - .25; c = RED if k == 9 else NAVY if k == 0 else 0xe6b878; ps.append(tube([(x, 0, -.235), (x, 0, .235)], .0175, c, 12, kind=K_WOOD if 0 < k < 9 else 0, ro=.5))
    # the red rag that anybody carrying something this long ties to the end
    q = Sculpt(.006); q.col(RED); n = 9
    for i in range(n): t = i / (n - 1); q.box((4.36 + .012 * math.sin(i * 1.9), -.12 - .018 * math.cos(i * 1.3), -.12 + t * .24), (.0075, .105 + .012 * math.sin(i * 2.3), .020), .006, .012)
    q.ell((4.32, -.005, 0), (.05, .034, .055), k=.02); q.cone((4.30, -.02, .02), (4.33, -.13, .05), .020, .012, k=.01); ps.append(q.mesh(1500, K_CLOTH, .9))
    return join(ps)


# ------------------------------------------------------------------ the man
def body():   # hips at the origin, neck at .50
    T = Sculpt(.008); T.col(SHIRT); T.ell((0, .10, 0), (.200, .150, .165)); T.ell((0, .27, -.004), (.185, .20, .145), k=.09); T.ell((0, .40, -.008), (.175, .085, .118), k=.07); T.cone((0, .46, -.01), (0, .54, -.005), .080, .070, k=.05); skin = T.mesh(3600, K_CLOTH, .9)
    skin.M[:, 2] = K_STRIPE; ps0 = [tube([(math.sin(a) * .088, .462 + .012 * math.cos(a), math.cos(a) * .086 - .008) for a in np.linspace(0, 2 * math.pi, 32, False)], .019, 0xd9553c, 8, True, kind=K_CLOTH), cone1(.10, .072, .066, SKIN, K_SKIN).at(0, .45, -.005)]
    o = Sculpt(.006); o.col(BLUE); mk = lambda x, y, z: np.minimum(y - .175, np.maximum(np.maximum(y - .355, np.abs(x) - .118), -z)) * .9; o.layer(T, .008, .024, mk, (-.24, -.1, -.22), (.24, .40, .22), rd=.010); o.ell((0, .02, 0), (.185, .085, .150), k=.04); ps = [skin, o.mesh(4200, K_DENIM, .85)]
    for x in (-1, 1):
        pts = []
        for a in np.linspace(.12, math.pi + .75, 14): d = V(0, math.sin(a), math.cos(a)); pts.append(T.surf(V(x * .100, .30, -.005) + d * .5, -d) + d * (.010 if a > .5 else .020))
        ps.append(tube(curve(pts, 5), .019, BLUE, 8, flat=.45, side=lambda i: (1, 0, 0), kind=K_DENIM, ro=.85)); c = T.surf((x * .092, .325, .4), (0, 0, -1)); ps.append(lathe([(0, .010), (.015, .010), (.019, .005), (.019, 0), (0, 0)], 0xe8c35a, 16, kind=K_METAL, ro=.25, me=.9).moved(rotx(math.pi / 2), c + V(0, 0, .024)))
    c = T.surf((0, .255, .4), (0, 0, -1)); ps.append(box(c + V(0, 0, .024), (.060, .045, .010), 0x25596f, .008, kind=K_DENIM, ro=.9)); ps.append(box(c + V(.02, .055, .024), (.008, .03, .006), 0xe8d06a, .003)); return join(ps + ps0)


def head():   # the neck at the origin
    H = Sculpt(.0062); H.col(SKIN); H.cone((0, -.03, 0), (0, .10, 0), .066, .07); H.ell((0, .205, 0), (.170, .175, .165), k=.05); H.ell((0, .135, .03), (.125, .085, .115), k=.05)
    for x in (-1, 1): H.c = hexc(0xf09a80); H.ell((x * .098, .150, .102), (.042, .036, .036), k=.03, soft=.05); H.c = hexc(SKIN); H.ell((x * .172, .185, -.005), (.022, .042, .032), k=.018); H.c = hexc(0xd98a6c); H.cut('ell', (x * .192, .185, .004), (.012, .024, .016), k=.01, soft=.01); H.c = hexc(SKIN)
    H.c = hexc(0xee9076); H.ell((0, .172, .172), (.040, .036, .042), k=.02, soft=.02); H.c = hexc(0x8a3a30); f = lambda x, y: float(H.surf((x, y, .5), (0, 0, -1))[2])
    g = [(x * .058, .098 + .022 * x * x) for x in np.linspace(-1, 1, 9)]; z = [f(*p) for p in g]; ps = [H.mesh(7000, K_SKIN, .55), tube(curve([(p[0], p[1], a + .0015) for p, a in zip(g, z)], 3), [.0035, .0065, .0080, .0065, .0035], 0x7a2f28, 8, ro=.6)]
    for x in (-1, 1):
        z = f(x * .062, .222); ps.append(ball((x * .062, .222, z - .004), (.0185, .027, .014), 0x1c1614, 18, ro=.08)); ps.append(ball((x * .062 + .006, .231, z + .0085), (.0055, .0065, .003), 0xffffff, 10, em=.4)); zz = f(x * .066, .272); ps.append(tube(curve([(x * .036, .266, zz + .007), (x * .066, .280, zz + .004), (x * .096, .268, zz - .010)], 5), [.007, .011, .006], 0x7a4322, 8, kind=K_HAIR, ro=.9))
    h = Sculpt(.007); h.col(0x7a4322); h.ell((0, .225, -.035), (.176, .165, .158)); h.fn(lambda x, y, z, d: np.maximum(np.maximum(.13 - y, z - .055 + (y > .3) * 0), -9) - d + 0 * x if False else np.maximum(np.maximum(.125 - y, z - .052) - d, 0)); h.fn(lambda x, y, z, d: -.0025 * np.sin(np.arctan2(x, -z) * 26)); ps.append(h.mesh(2000, K_HAIR, .9))
    c = Sculpt(.007); c.col(CAP); c.ell((0, .322, -.012), (.192, .098, .190)); c.fn(lambda x, y, z, d: np.maximum(.288 - y - d, 0)); c.box((0, .296, .165), (.115, .011, .085), .010, .02, R=rotx(.12)); c.fn(lambda x, y, z, d: np.where(y > .30, .0035 * np.exp(-(np.sin(np.arctan2(x, z + .012) * 3) / .10) ** 2), 0)); ps.append(c.mesh(3000, K_CLOTH, .85)); ps.append(ball((0, .420, -.012), (.018, .011, .018), CAP, 12)); ps.append(tube([(math.sin(a) * .190, .298, math.cos(a) * .188 - .012) for a in np.linspace(0, 2 * math.pi, 40, False)], .012, 0xb87c14, 8, True, flat=.8, kind=K_CLOTH)); return join(ps)


def cone1(l, r0, r1, col, kind): q = Sculpt(.006); q.col(col); q.cone((0, 0, 0), (0, l, 0), r0, r1); return q.mesh(700, kind, .85)
def arm_u(): return cone1(.17, .060, .052, SHIRT, K_STRIPE)
def arm_f(): s = cone1(.07, .053, .054, SHIRT, K_STRIPE); a = Sculpt(.005); a.col(SKIN); a.cone((0, .06, 0), (0, .16, 0), .036, .031); return join([s, tube([(math.sin(a) * .046, .075, math.cos(a) * .046) for a in np.linspace(0, 2 * math.pi, 24, False)], .014, 0xd9553c, 8, True, kind=K_CLOTH), a.mesh(500, K_SKIN, .55)])


def hand():
    """the right hand round a ladder rail: wrist at the origin, the rail runs along z through (0, .065, 0), palm outside, four fingers over the top, thumb behind and underneath"""
    q = Sculpt(.0036); q.col(SKIN); q.cone((0, -.012, 0), (.022, .026, 0), .030, .030); q.box((.041, .058, 0), (.0165, .040, .045), .014, .016)
    for i, z in enumerate((-.036, -.012, .012, .036)): r = (.0128, .0138, .0134, .0118)[i]; q.chain([(.040, .085, z), (.034, .112, z), (.004, .118, z), (-.032, .110, z), (-.040, .080, z)], [r * 1.08, r * 1.05, r, r * .98, r * .9], k=.0045)
    q.chain([(.030, .030, -.040), (.012, .008, -.060), (-.022, .012, -.062), (-.043, .034, -.056)], [.0175, .0160, .0150, .0130], k=.008); return q.mesh(3200, K_SKIN, .55)


def leg():   # hip joint at the origin, sole at -.34
    q = Sculpt(.007); q.col(BLUE); q.cone((0, 0, 0), (0, -.21, .0), .092, .080); q.fn(lambda x, y, z, d: np.maximum(-.235 - y - d, 0)); ps = [q.mesh(1200, K_DENIM, .85), tube([(math.sin(a) * .078, -.225, math.cos(a) * .078) for a in np.linspace(0, 2 * math.pi, 28, False)], .016, 0x4d8ba6, 8, True, kind=K_DENIM)]
    b = Sculpt(.006); b.col(BOOT); b.cone((0, -.20, 0), (0, -.28, 0), .062, .066); b.ell((0, -.285, .055), (.074, .052, .100), k=.04); b.fn(lambda x, y, z, d: np.maximum(-.318 - y - d, 0)); ps.append(b.mesh(1400, K_LEATHER, .45)); out = [(math.sin(a) * .080, math.cos(a) * (.118 if math.cos(a) > 0 else .074) + .040) for a in np.linspace(0, 2 * math.pi, 30, False)]; ps.append(slab(out, .024, 0x33241c, .005).moved(np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0.]]), (0, -.328, 0))); return join(ps)


# ------------------------------------------------------------------ the town
def tile(): return box((0, -.20, 0), (.488, .20, .488), WHITE, .022, kind=K_TILE, ro=.85)
def wall():
    ps = [box((0, .56, 0), (.497, .56, .497), WHITE, .020, kind=K_PLASTER, ro=.95), box((0, .07, 0), (.512, .07, .512), 0xb9ab98, .020, kind=K_PLASTER, ro=.95)]; top = box((0, 1.150, 0), (.515, .045, .515), 0xc9694a, .018, kind=K_ROOF, ro=.8); ps.append(top); return join(ps)
def house():
    ps = [box((0, 1.0, 0), (.499, 1.0, .499), WHITE, .012, kind=K_PLASTER, ro=.95), box((0, .07, 0), (.512, .07, .512), 0xb9ab98, .020, kind=K_PLASTER, ro=.95), box((0, 1.985, .505), (.499, .030, .030), 0xf6efe0, .008)]; return join(ps)
def roof():
    ps = []; a = math.atan2(.62, .60)
    for s in (-1, 1):
        for r in range(6):
            for k in range(4): t = (r + .5) / 6; c = V(-.375 + k * .25 + (.0 if r % 2 else 0), 2.02 + .62 * (1 - t) + .02 + .008 * r % .01, s * .60 * t); ps.append(box(c, (.121, .017, .082), [0xc9694a, 0xbd5d40, 0xd27756, 0xc4643f][(k * 7 + r * 3 + (s > 0)) % 4], .010, 1, R=rotx(s * a - s * .09), kind=K_ROOF, ro=.8))
    ps.append(tube([(-.5, 2.665, 0), (.5, 2.665, 0)], .045, 0xb5573a, 12, ro=.8)); m = slab([(-.60, 2.0), (.60, 2.0), (0, 2.62)], .94, 0xe9dfce, .002).moved(np.array([[0, 0, 1], [0, 1, 0], [1, 0, 0.]]), (0, 0, 0)); ps.append(m); return join(ps)
def window():   # on the face at z = 0, looking at +z
    ps = [box((0, 0, .015), (.155, .19, .016), 0xfaf4e6, .006), box((0, 0, .030), (.128, .163, .006), 0x4d7f95, .003, ro=.08), box((0, 0, .036), (.010, .163, .007), 0xfaf4e6, .003), box((0, .02, .036), (.128, .010, .007), 0xfaf4e6, .003), box((0, -.205, .040), (.185, .018, .045), 0xfaf4e6, .008)]
    for x in (-1, 1): ps += [box((x * .235, 0, .018), (.070, .185, .012), WHITE, .006)] + [box((x * .235, -.14 + k * .056, .032), (.054, .016, .006), WHITE, .004, R=rotx(.5)) for k in range(6)]
    return join(ps)
def door():
    ps = [box((0, .36, .012), (.215, .37, .014), 0xfaf4e6, .008), box((0, .345, .024), (.175, .345, .014), WHITE, .006, kind=K_WOOD), ball((.125, .34, .055), .022, 0xe8c35a, 14, kind=K_METAL, ro=.2, me=.9), box((0, .025, .08), (.24, .025, .08), 0xb9ab98, .012)] + [box((x * .078, y, .038), (.055, h, .007), WHITE, .006, kind=K_WOOD) for x in (-1, 1) for y, h in ((.50, .13), (.19, .12))]; return join(ps)
def hedge():
    q = Sculpt(.024); q.col(0x5f9a42); q.box((0, .52, 0), (.47, .52, .47), .10, .02); rn = np.random.RandomState(4)
    for i in range(70): f = rn.randint(5); u, v = rn.rand(2) * .9 - .45; c = [(u, 1.02, v), (.45, v + .5, u), (-.45, v + .5, u), (u, v + .5, .45), (u, v + .5, -.45)][f]; q.c = hexc([0x5f9a42, 0x6fac4c, 0x548c3a, 0x7ab856][i % 4]); q.ell(c, .07 + .05 * rn.rand(), k=.04, soft=.05)
    q.fn(lambda x, y, z, d: -.012 * (noise(x * 22, y * 22, z * 22, 3) - .5)); return q.mesh(4200, K_LEAF, .95)
def fence_post(): return join([box((0, .23, 0), (.045, .25, .045), 0xf7f1e4, .010, kind=K_WOOD), lathe([(0, .10), (.03, .075), (.056, .03), (.062, .010), (.055, 0), (0, 0)], 0xf7f1e4, 4 * 5, c=(0, .475, 0))])
def fence_arm():   # from the middle of the tile to its +x edge
    ps = [box((.26, y, 0), (.245, .024, .014), 0xefe7d6, .006, kind=K_WOOD) for y in (.15, .35)]
    for x in (.16, .335, .5 - .01): ps.append(slab([(-.045, 0), (.045, 0), (.045, .40), (0, .46), (-.045, .40)], .022, 0xf7f1e4, .005, c=(x, .02, .024), kind=K_WOOD))
    return join(ps)
def crate(s=.40, h=.27, col=0xc98b4a, seed=0):
    ps = [box((0, h, 0), (s - .03, h - .02, s - .03), 0x8a5a2c, .004, kind=K_WOOD)]; t = .024; n = 3
    for a in range(4):
        R = roty(a * math.pi / 2)
        for k in range(n): w = (2 * h - .012 * (n + 1)) / n / 2; ps.append(box((0, .012 + w + k * (2 * w + .012), s - .022), (s - .045, w, t * .6), [col, 0xd39a5a, 0xbf8040][(k + a + seed) % 3], .006, 1, kind=K_WOOD, ro=.8).moved(R, (0, 0, 0)))
        ps.append(box((s - .038, h, s - .010), (.042, h, .016), 0xdba868, .006, 1, kind=K_WOOD, ro=.8).moved(R, (0, 0, 0))); ps.append(box((-s + .038, h, s - .010), (.042, h, .016), 0xdba868, .006, 1, kind=K_WOOD, ro=.8).moved(R, (0, 0, 0)))
        for x in (-1, 1): ps += [ball((x * (s - .038), y, s + .006), (.010, .010, .005), 0x6b6258, 8) for y in (.05, 2 * h - .05)]
    for k in range(4): w = (2 * s - .05) / 8; ps.append(box((-s + .025 + w + k * 2 * w, 2 * h - .006, 0), (w - .006, .016, s - .02), [0xd39a5a, col, 0xdba868, 0xbf8040][(k + seed) % 4], .006, 1, kind=K_WOOD, ro=.8))
    return join(ps)
def crates(): return join([crate(.450, .29), crate(.375, .25, 0xd6a05a, 1).moved(roty(.22), (.015, .582, -.01))])
def goal():   # the ladder's own outline, painted on the ground
    ps = []; y = .006; c = 0xffd23c
    for z in (-.24, .24): ps.append(box((2, y, z), (2.42, .005, .024), c, .002, 1, ro=.8))
    for k in range(10): ps.append(box((k * .5 - .25, y, 0), (.018, .005, .22), c, .002, 1, ro=.8))
    ring = rounded([(-.47, y, -.41), (4.47, y, -.41), (4.47, y, .41), (-.47, y, .41)], .12, 6, True); ps.append(tube(ring, .034, c, 8, True, sect=[(-1, 0), (-1, .15), (1, .15), (1, 0)], side=(0, 0, 1), ro=.8) if False else join([box((2, y, z), (2.36, .005, .026), c, .002, 1, ro=.8) for z in (-.41, .41)] + [box((x, y, 0), (.026, .005, .30), c, .002, 1, ro=.8) for x in (-.47, 4.47)])); return join(ps)
def lamp():
    ps = [lathe([(0, .10), (.045, .10), (.05, .07), (.085, .05), (.10, .02), (.10, 0), (0, 0)], 0x2f4a44, 24, ro=.45), tube([(0, .05, 0), (0, .72, 0)], [.034, .026], 0x2f4a44, 14, ro=.45), lathe([(0, .02), (.06, .02), (.07, 0), (.04, -.03), (0, -.03)], 0x2f4a44, 20, c=(0, .74, 0), ro=.45), lathe([(0, .16), (.03, .13), (.05, .085), (.125, .02), (.13, 0), (0, 0)], 0x2f4a44, 24, c=(0, .975, 0), ro=.45), ball((0, 1.14, 0), .022, 0xe8c35a, 12, ro=.3)]
    for k in range(4): a = k * math.pi / 2 + .785; ps.append(tube([(math.sin(a) * .065, .755, math.cos(a) * .065), (math.sin(a) * .115, .980, math.cos(a) * .115)], .008, 0x2f4a44, 6, ro=.45))
    return join(ps)
def cat():   # sitting, looking toward +z
    c0, c1 = 0xe8903a, 0xfbeedd; q = Sculpt(.0055); q.col(c0); q.ell((0, .105, -.03), (.092, .110, .105)); q.ell((0, .20, .012), (.070, .090, .068), k=.05); q.c = hexc(c1); q.ell((0, .175, .058), (.042, .070, .030), k=.02, soft=.02); q.c = hexc(c0)
    for x in (-1, 1): q.ell((x * .068, .062, -.005), (.046, .062, .078), k=.03); q.cone((x * .034, .17, .050), (x * .034, .02, .072), .026, .020, k=.02); q.c = hexc(c1); q.ell((x * .036, .016, .088), (.024, .016, .032), k=.01, soft=.01); q.c = hexc(c0)
    q.chain([(.05, .03, -.12), (.13, .022, -.10), (.165, .022, -.02), (.14, .022, .06), (.10, .022, .09)], [.026, .025, .024, .022, .017], k=.02); q.ell((0, .315, .025), (.084, .074, .074), k=.03)
    for x in (-1, 1): q.cone((x * .052, .360, .015), (x * .068, .415, .012), .030, .008, k=.015); q.c = hexc(0xf2a9a0); q.cut('ell', (x * .062, .388, .034), (.012, .020, .012), k=.006, soft=.006); q.c = hexc(c0)
    q.c = hexc(c1); [q.ell((x * .020, .288, .090), (.026, .020, .022), k=.012, soft=.01) for x in (-1, 1)]; p = q.mesh(5200, K_CLOTH, .9); st = (np.sin(p.P[:, 2] * 95 + p.P[:, 1] * 30) > .55) & (p.C[:, 2] < .4) & (p.P[:, 2] < .02); p.C[st] *= np.array([.80, .66, .55]); ps = [p, ball((0, .303, .112), (.009, .007, .006), 0xd8706a, 10)]
    for x in (-1, 1): z = float(q.surf((x * .036, .330, .3), (0, 0, -1))[2]); ps.append(ball((x * .036, .330, z - .003), (.0135, .0165, .009), 0x2a3a1c, 14, ro=.06)); ps.append(ball((x * .036 + .004, .336, z + .005), (.004, .0045, .002), 0xffffff, 8, em=.4)); ps += [tube([(x * .030, .290 - .004 * k, .105), (x * .125, .296 - .018 * k, .085)], [.0022, .0010], 0xffffff, 4) for k in range(3)]
    return join(ps)
def banner():   # hangs from y = 0 down, on the face at z = 0
    bm = bmesh.new(); nx, ny = 24, 12; W, H = .86, .52; g = [[bm.verts.new(((i / nx - .5) * W, -j / ny * H - (.05 * math.cos((i / nx - .5) * math.pi * 1) if 0 else 0) - (.035 * abs(math.sin(i / nx * math.pi * 4)) if j == ny else 0), .05 + .014 * math.sin(i * .9) * j / ny)) for j in range(ny + 1)] for i in range(nx + 1)]
    for i in range(nx): [bm.faces.new((g[i][j], g[i][j + 1], g[i + 1][j + 1], g[i + 1][j])) for j in range(ny)]
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.010); p = frombm(bm, 0xd23c30, K_CLOTH, .9, sharp=60); m = np.abs(p.P[:, 0]) > .33; p.C[m] = hexc(0xf6e7c4)
    star = [(math.sin(k * math.pi / 5) * (.13 if k % 2 == 0 else .055), math.cos(k * math.pi / 5) * (.13 if k % 2 == 0 else .055)) for k in range(10)]; return join([p, slab(star, .016, 0xffd23c, .004, c=(0, -.26, .075)), tube([(-.48, 0, .05), (.48, 0, .05)], .017, 0x8a5a2c, 10, kind=K_WOOD), ball((-.49, 0, .05), .028, 0xe8c35a, 12), ball((.49, 0, .05), .028, 0xe8c35a, 12)])
def tree():
    q = Sculpt(.030); q.col(0x6aa548); rn = np.random.RandomState(9)
    for i in range(26): y = 1 - 2 * (i + .5) / 26; a = i * 2.4; c = math.sqrt(1 - y * y); q.c = hexc([0x6aa548, 0x7cb955, 0x5c953e][i % 3]); q.ell((math.sin(a) * c * .40, 1.45 + y * .46, math.cos(a) * c * .40), .25 + .08 * rn.rand(), k=.09, soft=.12)
    q.ell((0, 1.45, 0), .45, k=.1); q.fn(lambda x, y, z, d: -.03 * (noise(x * 9, y * 9, z * 9, 3) - .5)); return join([q.mesh(3800, K_LEAF, .95), tube(curve([(0, 0, 0), (.02, .4, .01), (0, 1.1, 0)], 5), [.13, .095, .085], 0x8a5e3c, 12, kind=K_WOOD)])
def bush():
    q = Sculpt(.022); rn = np.random.RandomState(2)
    for i in range(11): q.c = hexc([0x7cb955, 0x6aa548, 0x8cc862][i % 3]); q.ell((rn.rand() * .5 - .25, .14 + .14 * rn.rand(), rn.rand() * .36 - .18), .15 + .06 * rn.rand(), k=.06, soft=.08)
    p = q.mesh(2000, K_LEAF, .95); fl = [ball(q.surf(d * .75 + V(0, .2, 0), -d), .028, [0xf4d04a, 0xf08aa0, 0xffffff][i % 3], 10, ro=.8) for i, d in enumerate([nrm(V(math.sin(i * 2.4), .5 + .5 * (i % 3) / 2, math.cos(i * 2.4))) for i in range(12)])]; return join([p] + fl)


MODELS = dict(LADDER=ladder, BODY=body, HEAD=head, ARM_U=arm_u, ARM_F=arm_f, HAND=hand, LEG=leg, TILE=tile, WALL=wall, HOUSE=house, ROOF=roof, WINDOW=window, DOOR=door, HEDGE=hedge, FPOST=fence_post, FARM=fence_arm, CRATES=crates, GOAL=goal, LAMP=lamp, CAT=cat, BANNER=banner, TREE=tree, BUSH=bush)


# ------------------------------------------------------------------ pictures, with Blender's own light
def lin(c): c = np.clip(c, 0, 1); return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def toblender(p, name):
    P = p.P[:, [0, 2, 1]] * [1, -1, 1]; N = p.N[:, [0, 2, 1]] * [1, -1, 1]; m = bpy.data.meshes.new(name); m.from_pydata(P.tolist(), [], p.T.tolist()); m.shade_smooth(); m.normals_split_custom_set_from_vertices(N.tolist()); a = m.color_attributes.new('c', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.concatenate([lin(p.C), p.M[:, :1]], 1).reshape(-1).astype(np.float32)); mt = bpy.data.materials.get('m')
    if not mt: mt = bpy.data.materials.new('m'); mt.use_nodes = True; t = mt.node_tree; b = next(x for x in t.nodes if x.type == 'BSDF_PRINCIPLED'); n = t.nodes.new('ShaderNodeAttribute'); n.attribute_name = 'c'; t.links.new(n.outputs['Color'], b.inputs['Base Color']); t.links.new(n.outputs['Alpha'], b.inputs['Roughness'])
    m.materials.append(mt); ob = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(ob); return ob
def camera(eye, at, fov, w, h, path):
    sc = bpy.context.scene; e, a = Vector((eye[0], -eye[2], eye[1])), Vector((at[0], -at[2], at[1])); c = bpy.data.objects.get('cam')
    if not c:
        c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(c); sc.camera = c; l = bpy.data.lights.new('l', 'SUN'); l.energy = 3.2; l.angle = .1; l.color = (1, .94, .84); o = bpy.data.objects.new('l', l); o.rotation_euler = (.7, .35, .4); sc.collection.objects.link(o); wd = sc.world or bpy.data.worlds.new('w'); sc.world = wd; wd.use_nodes = True; bg = wd.node_tree.nodes.get('Background') or wd.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.60, .72, .9, 1); bg.inputs[1].default_value = .7
    c.location = e; c.rotation_euler = (a - e).to_track_quat('-Z', 'Y').to_euler(); c.data.angle = fov; c.data.clip_start = .01; sc.render.engine = 'CYCLES'; gpu(); sc.cycles.samples = 32; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = w, h; sc.view_settings.view_transform = 'Standard'; im = sc.render.image_settings
    if hasattr(im, 'media_type'): im.media_type = 'IMAGE'
    im.file_format = 'PNG'; sc.render.filepath = path; bpy.ops.render.render(write_still=True)
def chainto(a, b, l1, l2, pole): d = b - a; l = min(np.linalg.norm(d), (l1 + l2) * .995); u = nrm(d); x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); return a + u * x + nrm(pole - u * (pole @ u)) * h
def man():   # put together the way man.h does it
    B = V(0, .34, 0); ps = [body().at(*B), head().at(0, .84, 0)] + [leg().at(x * .085, .34, 0) for x in (-1, 1)]; hd = hand()
    for x in (-1, 1):
        S = B + V(x * .185, .43, 0); W = V(x * .24, .92 - .065, .20); E = chainto(S, W, .17, .16, V(x * .8, -.6, -.3)); ps += [arm_u().moved(frame(E - S, V(0, 0, 1)), S), arm_f().moved(frame(W - E, V(0, 0, 1)), E)]; h = hd if x > 0 else hd.flip(); ps.append(h.at(*W))
    return join(ps + [ladder().at(-2, .92, 0).moved(roty(-math.pi / 2), (0, 0, 0))])
def look():
    clean(); shots = [('man_front', man, (.9, 1.35, 2.3), (0, .78, 0), .62), ('man_side', man, (2.4, 1.2, .5), (0, .72, .1), .62), ('man_hand', man, (.75, 1.25, .75), (.2, .90, .15), .45), ('man_back', man, (-.9, 1.9, -1.9), (0, .75, 0), .62)]
    town = lambda: join([f().at(x, 0, z) for f, x, z in ((tile, 0, 0), (wall, 1.2, 0), (hedge, 2.5, 0), (crates, 0, 1.2), (fence_post, 1.3, 1.2), (fence_arm, 1.3, 1.2), (cat, 2.4, 1.3), (lamp, 3.4, .8), (house, -1.4, 0), (roof, -1.4, 0), (tree, -2.6, .8), (bush, -1.6, 1.4))] + [tile().at(x, 0, 1.2) for x in (0, 1.3)] + [window().at(-1.4, 1.3, .5), door().at(-1.4, 0, .5), window().at(1.2, .62, .5), banner().at(1.2, 1.05, .52)])
    shots += [('town', town, (.8, 3.4, 5.6), (.3, .8, .4), .85), ('cat', cat, (.35, .55, .8), (0, .2, 0), .5), ('ladder', ladder, (2.0, 2.6, 2.6), (2, 0, 0), 1.25)]
    for n, f, e, a, fov in shots:
        if len(ARGS) > 1 and n.split('_')[0] not in ARGS[1:]: continue
        o = toblender(f(), n); camera(e, a, fov, 900, 800, os.path.join(ROOT, 'obj', 'look_%s.png' % n)); bpy.data.objects.remove(o); print('PACK looked at', n)


# ------------------------------------------------------------------ data/pack.bin, read by src/pack.h
def shade(p, dist, low=0.): q = p.copy(); bake_ao([q], dist, 64, (), low); p.AO = q.AO; return p
def by16(d): d = d & 0xffff; return (d & 255).astype(np.uint8).tobytes() + (d >> 8).astype(np.uint8).tobytes()
def planes(a): a = np.asarray(a); return np.diff(a.astype(np.int64), axis=0, prepend=np.zeros((1,) + a.shape[1:], np.int64)).T.reshape(-1)
def mesh(name, p):
    T = p.T; used, first = np.unique(T.reshape(-1), return_index=True); order = used[np.argsort(first)]; num = np.zeros(len(p.P), int); num[order] = np.arange(len(order)); T = num[T]; P, N, C, M, UV, AO = (getattr(p, q)[order] for q in ('P', 'N', 'C', 'M', 'UV', 'AO')); n = len(P); lo, hi = P.min(0), P.max(0); sc = np.maximum((hi - lo) / 65535, 1e-9); q = np.round((P - lo) / sc).astype(int); N = N / np.maximum(np.abs(N).sum(1, keepdims=True), 1e-9); o = N[:, :2].copy(); neg = N[:, 2] < 0; o[neg] = (1 - np.abs(N[neg][:, [1, 0]])) * np.where(N[neg][:, :2] >= 0, 1, -1); o = np.round(o * 511).astype(int) * 64
    by = lambda a: np.clip(np.round(a * 255), 0, 255).astype(int); z = np.zeros(n, int); rows = np.stack([by(C[:, 0]), by(C[:, 1]), by(C[:, 2]), by(AO), by(M[:, 0]), by(M[:, 1]), np.round(M[:, 2]).astype(int), by(M[:, 3]), z, z, z, z], 1); i = T.reshape(-1); top = np.maximum.accumulate(np.concatenate([[-1], i[:-1]])); d = top + 1 - i
    return struct.pack('<16sIII6f', name.encode(), n, len(i), len(i), *lo, *sc) + by16(planes(q)) + by16(planes(o)) + by16(planes(UV.astype(int))) + (planes(rows) & 255).astype(np.uint8).tobytes() + b''.join((d >> k & 255).astype(np.uint8).tobytes() for k in (0, 8, 16))
def pack():
    clean(); M = []
    for n, f in MODELS.items(): p = f(); shade(p, .10 if n in ('HAND', 'HEAD', 'ARM_U', 'ARM_F', 'CAT', 'LADDER') else .22) if n not in ('GOAL', 'TILE') else p; M.append(mesh(n, p)); print('PACK %s: %d points, %d triangles' % (n, len(p.P), len(p.T)))
    raw = struct.pack('<4sII', b'TOPK', len(M), 0) + b''.join(M); os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True); c = zlib.compressobj(9, zlib.DEFLATED, -15); out = c.compress(raw) + c.flush(); open(os.path.join(ROOT, 'data', 'pack.bin'), 'wb').write(struct.pack('<I', len(raw)) + out); print('PACK %d models, %.1f MB, packed %.1f MB' % (len(M), len(raw) / 1e6, len(out) / 1e6))


if ARGS[0] == 'look': look()
if ARGS[0] == 'pack': pack()
