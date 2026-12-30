# props.py - the diner itself. Same names, origins and outer sizes as the enum in models.h, because the game stacks, bumps and sits on them.
from kit import *
CH = dict(kind=K_METAL, ro=.16, me=1); CHROME, STEEL, BRASS = 0xe4e2dc, 0xb6b8b6, 0xd8a850
WOOD = dict(kind=K_WOOD, ro=.42); GL = dict(kind=K_GLAZE, ro=.14); CL = dict(kind=K_CLOTH, ro=.92); GO = dict(kind=K_GLOW, ro=.5); VI = dict(kind=K_VINYL, ro=.40)
RX, RZ, KX, KZ, CEIL, DOORW = 7.6, 5.6, 3.2, 9.7, 4.0, .92
RUST, MUST, OLIV, CREA, BRWN = 0xb4521e, 0xe0a030, 0x7a8232, 0xf4e9d0, 0x4c2a16
E3 = np.eye(3); FLAT = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0.]]).T   # x/y outline laid on the floor, thickness along y
def xy(p, x=0, y=0, z=0, r=0): return p.moved(roty(r), (x, y, z))
def bx(c, h, col, bv=.006, **k): return box(c, h, col, bv, **k)
def cyl(c, r0, r1, h, col, n=24, bv=.003, **k): return lathe([(0, 0), (r0 - bv, 0), (r0, bv), (r1, h - bv), (r1 - bv, h), (0, h)], col, n, c, **k)
def tb(p, r, col=CHROME, rad=0, n=10, **k): return tube(rounded(p, rad, 6) if rad else p, r, col, n, **(dict(CH) | k))
def blob(c, r, col, k=None, faces=300, res=.004, amp=0., fr=60, seed=0, **kw):
    q = Sculpt(res); q.col(col); q.ell(c, r)
    if amp: q.fn(lambda x, y, z, d: -amp * (noise(x * fr, y * fr, z * fr, seed) - .5) * 2)
    return q.mesh(faces, **kw)


# ------------------------------------------------------------------ china and glass
def ring(R, y0, f0, f1, col, prof, n=56):   # a painted band that lies on a profile between two radii
    r = np.array([p[0] for p in prof]); y = np.array([p[1] for p in prof]); q = np.linspace(f0, f1, 5) * R; return lathe([(a, float(np.interp(a, r, y)) + .0005) for a in q], col, n, sharp=180, **GL)
def plate(R, ft, h, bands):
    up = [(0, .0100), (ft - .016, .0100), (ft, .0125), (R * .80, h * .58), (R * .90, h * .80), (R - .006, h - .0006)]; p = [lathe([(0, .0035), (ft - .010, .0035), (ft - .007, .0006), (ft - .002, 0), (ft + .003, .0045), (R * .82, h * .46), (R - .002, h - .0085), (R + .0012, h - .0045), (R - .001, h - .0008), (R - .006, h - .0006), (R * .90, h * .80), (R * .80, h * .58), (ft, .0125), (ft - .016, .0100), (0, .0100)], 0xffffff, 56, sharp=70, **GL)]
    return join(p + [ring(R, 0, a, b, c, up) for a, b, c in bands])
def dishes(M):
    g, d = 0x3f7a5c, 0xb4482a; M['PLATTER'] = plate(.175, .12, .040, [(.90, .945, d), (.865, .878, d)]); M['PLATE'] = plate(.135, .09, .034, [(.895, .945, g), (.855, .87, g)]); M['SIDE'] = plate(.098, .062, .026, [(.89, .945, d)])
    b = [(.046, .0035), (.049, 0), (.054, 0), (.057, .008), (.072, .024), (.082, .042), (.0850, .0545), (.0860, .0575), (.0835, .058), (.0815, .054), (.0780, .042), (.0670, .026), (.048, .013), (0, .0095)]; M['BOWL'] = join([lathe([(0, .0035)] + b, 0xffffff, 48, sharp=70, **GL), lathe([(.0826, .0425), (.0840, .0475), (.0850, .0520)], d, 48, sharp=180, **GL), lathe([(0, .0375), (.060, .0375), (.0752, .0380)], 0xd8702a, 40, ro=.12, kind=K_FOOD)] + [ball((math.sin(a) * r, .0378, math.cos(a) * r), (.0045, .002, .0045), 0x5a8a34, 7, ro=.4) for a, r in ((.4, .02), (1.9, .035), (3.2, .015), (4.1, .042), (5.3, .03), (2.6, .05))])
    cup = lathe([(0, .0035), (.036, .0035), (.039, 0), (.0435, .001), (.0480, .010), (.0508, .026), (.0518, .050), (.0520, .064), (.0512, .0695), (.0490, .0700), (.0470, .066), (.0465, .030), (.042, .012), (0, .010)], 0xffffff, 44, sharp=70, **GL); M['CUP'] = join([cup, lathe([(.0523, .049), (.0525, .0545)], g, 44, sharp=180, **GL), lathe([(.0525, .057), (.0525, .059)], g, 44, sharp=180, **GL), tube(curve([(.049, .056, 0), (.064, .0585, 0), (.0745, .049, 0), (.073, .033, 0), (.060, .021, 0), (.047, .018, 0)], 6), [.0058, .0050, .0048, .0048, .0052, .0062], 0xffffff, 10, flat=1.35, side=lambda i: (0, 0, 1), sharp=180, **GL), lathe([(0, .0585), (.036, .0585), (.0468, .0590)], 0x4a2412, 36, ro=.08), lathe([(.0405, .0591), (.0462, .0597)], 0x8a5a34, 36, ro=.2)])
    fl = lambda a, r, y: 1 + (.022 * math.cos(a * 12) if .012 < y < .070 and r > .0395 else 0); t = lathe([(0, .003), (.036, .0015), (.040, .001), (.0425, .006), (.0438, .020), (.0455, .060), (.0468, .078), (.0470, .093), (.0460, .096), (.0445, .094), (.0435, .070), (.0395, .012), (0, .010)], 0xffffff, 72, wob=fl, kind=K_GLASS, ro=.05, sharp=60); t.AO[:] = .46; col = lathe([(0, .0105), (.0385, .0120), (.0425, .062), (0, .062)], 0x3a1408, 28, kind=K_GLASS, ro=.05); col.AO[:] = .80
    ice = [bx((x, y, z), (.0085, .0085, .0085), 0xffffff, .002, kind=K_GLASS, ro=.05, R=rotx(a) @ rotz(a * 1.7)) for x, y, z, a in ((-.013, .058, .010, .5), (.014, .060, -.006, 1.2), (-.004, .056, -.018, 2.0))]; [setattr(i, 'AO', i.AO * .30) for i in ice]; M['TUMBLER'] = join([col, t] + ice)
    s = lathe([(0, 0), (.046, 0), (.0495, .002), (.0470, .006), (.020, .013), (.0115, .020), (.0100, .032), (.0145, .040), (.030, .050), (.041, .068), (.0480, .094), (.0565, .1200), (.0580, .1235), (.0560, .1250), (.0530, .1210), (.0440, .094), (.0370, .069), (.020, .055), (0, .051)], 0xffffff, 60, wob=lambda a, r, y: 1 + (.03 * math.cos(a * 10) if .055 < y < .115 else 0), kind=K_GLASS, ro=.05, sharp=60); s.AO[:] = .46
    ic = Sculpt(.0032); ic.col(0xf2a0a8); ic.cone((0, .060, 0), (0, .092, 0), .022, .038, k=.01); ic.col(0xf8ecd0); ic.ell((-.016, .108, .006), .023, k=.004, soft=.003); ic.col(0x7a4426); ic.ell((.018, .108, -.006), .022, k=.004, soft=.003); ic.col(0xfffaf0); ic.ell((0, .122, .002), (.016, .012, .016), k=.006, soft=.004); ic.fn(lambda x, y, z, d: -.0022 * (noise(x * 160, y * 160, z * 160, 1) - .5)); M['SUNDAE'] = join([ic.mesh(1800, K_FOOD, .35), ball((.002, .137, .003), .0062, 0xc01a1a, 12, ro=.1), tube(curve([(.002, .142, .003), (.006, .152, .001), (.014, .158, -.002)], 4), .0009, 0x4a6a24, 5), s])


def food(M):
    b = Sculpt(.0032); c = V(-.018, 0, .012); b.col(0xc88238); b.ell(c + V(0, .040, 0), (.0385, .0185, .0375), k=.002); b.fn(lambda x, y, z, d: np.maximum(.0370 - y - d, 0)); bun = b.mesh(900, K_FOOD, .38); q = Sculpt(.0032); q.col(0xdcab64); q.ell(c + V(0, .0150, 0), (.0365, .0060, .0360)); low = q.mesh(400, K_FOOD, .6)
    pat = Sculpt(.0032); pat.col(0x4a2414); pat.ell(c + V(0, .0235, 0), (.0390, .0070, .0385)); pat.fn(lambda x, y, z, d: -.0030 * (noise(x * 190, y * 190, z * 190, 1) - .5)); pat = pat.mesh(900, K_FOOD, .55)
    def leaf(a, r, y): return 1 + .05 * math.sin(a * 11) + .03 * math.sin(a * 17 + 1)
    let = lathe([(0, .0325), (.030, .0325), (.0375, .0345), (.0430, .0320), (.0420, .0308), (.037, .0325), (.029, .0310), (0, .0310)], 0x6a9a34, 66, c=tuple(c), wob=leaf, kind=K_FOOD, ro=.4); tom = lathe([(0, .0345), (.033, .0345), (.0355, .0330), (.033, .0312), (0, .0312)], 0xc83a22, 30, c=tuple(c + V(.002, .0030, .001)), kind=K_FOOD, ro=.15); ch = slab(rrect(.0345, .0345, .003), .0026, 0xf2b02a, .0008, R=FLAT @ rotz(.5), c=tuple(c + V(0, .0305, 0)), kind=K_FOOD, ro=.3); dr = [bx(tuple(c + V(math.cos(a) * .0405, .0265, math.sin(a) * .0405)), (.0011, .0052, .009), 0xf2b02a, .0008, R=roty(-a), ro=.3) for a in (-.3, 1.3, 2.8, 4.4)]
    ses = [ball(tuple(b.surf(c + V(math.sin(i * 2.4) * .0065 * math.sqrt(i), .10, math.cos(i * 2.4) * .0065 * math.sqrt(i)), (0, -1, 0))), (.0016, .0009, .0024), 0xf8ecc8, 6, R=roty(i)) for i in range(1, 19)]; rn = np.random.RandomState(2); fr = []
    for i in range(20): a = rn.rand() * 3.14; x, z = .048 + rn.randn() * .011, -.018 + rn.randn() * .018; fr.append(bx((x, .0150 + .0052 * (i // 5) + rn.rand() * .002, z), (.026 + .008 * rn.rand(), .0037, .0037), [0xe8b44a, 0xf0c664, 0xdc9c38][i % 3], .0008, R=roty(a) @ rotz(rn.randn() * .13), kind=K_FOOD, ro=.5))
    pick = [lathe([(0, .0125), (.0100, .0125), (.0112, .0140), (.0100, .0155), (0, .0155)], 0x7a9a3a, 16, c=(-.034 + i * .013, i * .0016, -.044 + i * .004), kind=K_FOOD, ro=.2) for i in range(3)]; M['FOOD1'] = join([bun, low, pat, let, tom, ch] + dr + ses + fr + pick)
    sl = []
    for i in range(3): m = Sculpt(.0032); m.col(0x7a4024); m.box((-.034 + i * .017, .0265, -.022 + i * .003), (.0062, .0165, .026), .006, R=rotz(.42)); m.fn(lambda x, y, z, d: -.0026 * (noise(x * 170, y * 170, z * 170, 1) - .5)); sl.append(m.mesh(500, K_FOOD, .5)); g = Sculpt(.0032); g.col(0xa82a14); g.ell((-.041 + i * .017, .0415, -.022 + i * .003), (.0075, .0030, .024), R=rotz(.42)); sl.append(g.mesh(220, K_FOOD, .15))
    ms = Sculpt(.0034); ms.col(0xf4e4b4); ms.ell((-.030, .018, .036), (.030, .016, .024)); ms.ell((-.030, .029, .036), (.017, .010, .014), k=.012); ms.cut('ell', (-.030, .041, .036), (.013, .008, .010), k=.006); ms.fn(lambda x, y, z, d: -.0035 * (noise(x * 95, y * 95, z * 95, 1) - .5)); gr = blob((-.030, .0345, .036), (.0125, .0030, .0095), 0x6a3412, faces=300, res=.0026, kind=K_FOOD, ro=.1); pe = [ball((.040 + math.sin(i * 2.4) * .0056 * math.sqrt(i), .0165 + (.0085 if i < 9 else .0045 if i < 16 else 0), .014 + math.cos(i * 2.4) * .0056 * math.sqrt(i)), .0054, [0x5f9a34, 0x6fae3c, 0x528a2c][i % 3], 9, ro=.3) for i in range(30)]; ca = [bx((.030 + i * .010, .0145, -.044 + (i % 2) * .008), (.0045, .0045, .0110), 0xe8782a, .0018, R=roty(i * .9), ro=.3) for i in range(4)]; M['FOOD2'] = join(sl + [ms.mesh(900, K_FOOD, .55), gr] + pe + ca)
    eg = []
    for x, z, s in ((.024, .022, 1.), (.012, -.030, .92)):
        e = Sculpt(.0030); e.col(0xfdf8ec); e.ell((x, .0125, z), (.029 * s, .0046, .027 * s)); [e.ell((x + math.sin(a + x * 60) * .015 * s, .0122, z + math.cos(a + x * 60) * .015 * s), (r * s, .0040, r * s), k=.012) for a, r in ((.3, .020), (1.9, .023), (3.3, .019), (4.8, .022))]; e.fn(lambda X, Y, Z, d: -.0010 * noise(X * 90, Y * 90, Z * 90, 3)); eg += [e.mesh(700, K_FOOD, .3), lathe([(0, .0100), (.0060, .0092), (.0102, .0058), (.0120, 0)], 0xf2a21a, 22, c=(x + .002, .0150, z), ro=.10, kind=K_FOOD)]
    ba = []
    for j in range(2):
        n = 26; bm = bmesh.new(); r = []
        for i in range(n): t = i / (n - 1); x = -.036 - j * .017 + .003 * math.sin(t * 9 + j); y = .0160 + .0042 * math.sin(t * 21 + j * 2) + .003 * j; z = -.046 + t * .092; r.append([bm.verts.new((x - .0082 + k * .0055, y + .0008 * math.sin(k * 2 + t * 30), z)) for k in range(4)])
        f = [bm.faces.new((a[k], a[k + 1], b2[k + 1], b2[k])) for a, b2 in zip(r, r[1:]) for k in range(3)]; bmesh.ops.solidify(bm, geom=f, thickness=.0022); p = frombm(bm, 0x8a2f1c, K_FOOD, .28, sharp=60); fat = (np.abs((p.P[:, 0] + .036 + j * .017)) < .0035); p.C[fat] = hexc(0xe8b08a); ba.append(p)
    to = Sculpt(.0034); to.col(0xd89a4c); to.box((.052, .0190, -.030), (.026, .0060, .024), .005, R=roty(.5) @ rotz(.16)); to.col(0xf4d89a); to.box((.0515, .0232, -.030), (.0215, .0032, .0195), .003, R=roty(.5) @ rotz(.16), soft=.002); to.fn(lambda x, y, z, d: -.0012 * (noise(x * 260, y * 260, z * 260, 1) - .5)); M['FOOD3'] = join(eg + ba + [to.mesh(1000, K_FOOD, .7), bx((.050, .0288, -.030), (.0062, .0024, .0055), 0xfce48a, .0016, R=roty(.3) @ rotz(.16), ro=.2)])


def tray(M):
    M['TRAY'] = join([lathe([(0, -.0125), (.186, -.0125), (.192, -.0120), (.211, .001), (.2195, .0135), (.2200, .0165), (.2170, .0185), (.2130, .0170), (.2050, .0045), (.1950, .0006), (.188, 0), (0, 0)], 0x6a3a1e, 72, kind=K_NONE, ro=.25), lathe([(0, .0004), (.184, .0004), (.1855, .0001)], 0x8a5230, 64, kind=K_WOOD, ro=.55), lathe([(.2135, .0172), (.2170, .0196), (.2212, .0170), (.2205, .0130)], CHROME, 72, **CH)])


# ------------------------------------------------------------------ furniture
def cushion(w, d, h, crown, rd, faces=1600, ch=0, bend=0., res=.0062):
    """a stuffed square pad, x and z half sizes; ch: sewn channels; bend: curved like a backrest"""
    q = Sculpt(res); q.col(0xffffff); q.box((0, 0, 0), (w, h, d), rd, k=0); q.fn(lambda x, y, z, dd: -crown * np.maximum(0, 1 - (x / w) ** 2) ** .7 * np.maximum(0, 1 - (z / d) ** 2) ** .7 * np.sign(h) * (y > 0))
    if ch: q.fn(lambda x, y, z, dd: .0050 * np.exp(-(((np.mod(x / (2 * w) * ch + ch / 2 + .0, 1) - .5) * 2) ** 2 - 1) ** 2 * 60) * (np.abs(z) < d * .86))
    p = q.mesh(faces, **VI)
    if bend: p.P[:, 1] -= bend * (p.P[:, 0] / w) ** 2 * w; g = 2 * bend * p.P[:, 0] / w; p.N[:, 0] += g * p.N[:, 1]; p.N /= np.linalg.norm(p.N, axis=1, keepdims=True)
    return p


def chairs(M):
    P = []
    for x in (-1, 1):
        P.append(tube(rounded([(x * .172, .010, .205), (x * .172, .432, .185), (x * .172, .432, -.175), (x * .160, .900, -.262)], .06, 7), .0118, CHROME, 12, **CH)); P.append(tube(rounded([(x * .172, .425, .02), (x * .172, .425, -.110), (x * .178, .010, -.225)], .05, 6), .0112, CHROME, 12, **CH)); P += [lathe([(0, 0), (.0145, 0), (.0160, .003), (.0150, .020), (.0120, .024)], 0x1c1814, 14, c=(x * a, 0, z), ro=.6) for a, z in ((.172, .205), (.178, -.225))]
    P.append(tube([(-.172, .418, .13), (.172, .418, .13)], .0100, CHROME, 10, **CH)); P.append(tube([(-.172, .418, -.12), (.172, .418, -.12)], .0100, CHROME, 10, **CH)); P.append(tube(curve([(-.164, .865, -.255), (-.10, .885, -.283), (0, .892, -.292), (.10, .885, -.283), (.164, .865, -.255)], 5), .0095, CHROME, 10, **CH)) if False else None
    s = cushion(.198, .196, .026, .014, .024, 1900).at(0, .462, .004); P.append(s); pp = [(math.copysign(1, a) * abs(a) * 1., b) for a, b in rrect(.199, .197, .026, 5)]
    for y, c in ((.4865, 0xffffff), (.4400, 0xffffff)): P.append(tube([(a, y, b + .004) for a, b in pp], .0048, c, 7, True, **VI))
    P.append(tube([(a * 1.004, .4625, b * 1.004 + .004) for a, b in pp], .0072, CHROME, 8, True, flat=1.6, side=(0, 1, 0), **CH)) if False else None
    b = cushion(.186, .128, .019, .010, .017, 1900, ch=5, bend=.13).moved(rotx(math.pi / 2 - .18) @ np.diag([1, 1, 1.]), (0, .748, -.212)); P.append(b); R = rotx(math.pi / 2 - .18); P.append(tube([tuple(R @ V(a, .0165 - .13 * (a / .186) ** 2 * .186, c) + V(0, .748, -.212)) for a, c in rrect(.187, .129, .022, 6)], .0045, 0xffffff, 7, True, **VI)); P += [ball((x * .168, .748 + y, -.232 - y * .18), (.009, .009, .005), CHROME, 10, **CH) for x in (-1, 1) for y in (-.05, .05)]; M['CHAIR'] = join([p for p in P if p is not None])


def table(M):
    top = lathe([(0, .7425), (.492, .7425), (.498, .7415), (.498, .708), (0, .706)], 0xf0e6d0, 96, kind=K_FORM, ro=.20); edge = lathe([(.496, .7030), (.505, .7035)] + sum([[(.5125, y), (.5155, y + .0025), (.5125, y + .0050)] for y in (.7070, .7145, .7220, .7295)], []) + [(.507, .7420), (.4975, .7430)], CHROME, 96, sharp=20, **CH); P = [top, edge, cyl((0, .055, 0), .038, .036, .652, CHROME, 24, **CH), lathe([(.036, .690), (.17, .700), (.17, .706)], 0x2a2420, 30, ro=.5), lathe([(.036, .072), (.050, .070), (.060, .058), (.085, .050)], CHROME, 30, **CH)]
    for k in range(4): a = k * math.pi / 2 + .785; q = Sculpt(.0065); q.col(0x231f1c); q.cone((0, .050, 0), (0, .024, .27), .034, .019, flat=.75, side=(0, 1, 0)); q.ell((0, .018, .275), (.027, .018, .027), k=.012); P.append(q.mesh(420, ro=.35).moved(roty(a), (0, 0, 0)))
    # what stands in the middle
    P += [bx((.0, .792, -.030), (.046, .046, .028), CHROME, .009, **CH), bx((.0, .794, -.0015), (.034, .034, .0016), 0x2a2622, .001, ro=.5), bx((0, .794, .0015), (.027, .030, .0050), 0xfffaf0, .003, **CL), bx((0, .840, -.030), (.030, .003, .016), 0xc23a28, .002, ro=.3)]
    for x, z, c in ((-.050, .034, 0xc02414), (-.012, .050, 0xe8b01c)): P.append(lathe([(0, 0), (.0215, 0), (.0235, .003), (.0230, .030), (.0215, .036), (.0215, .044), (.0230, .050), (.0230, .082), (.0190, .090), (.0145, .094), (.0145, .100), (.0110, .102), (.0050, .132), (.0032, .135), (0, .135)], c, 24, c=(x, .7428, z), ro=.32))
    for x, z, c in ((.030, .046, 0xf8f4ea), (.055, .026, 0x3a2c24)): g = lathe([(0, 0), (.0135, 0), (.0150, .003), (.0135, .040), (.0125, .046)], 0xffffff, 16, c=(x, .7428, z), kind=K_GLASS, ro=.05); g.AO[:] = .45; P += [lathe([(0, .002), (.0118, .002), (.0108, .034), (0, .036)], c, 12, c=(x, .7428, z), ro=.8), lathe([(.0132, .045), (.0145, .047), (.0140, .056), (.0090, .064), (0, .066)], CHROME, 16, c=(x, .7428, z), **CH), g]
    g = lathe([(0, 0), (.024, 0), (.0265, .004), (.0265, .070), (.022, .080)], 0xffffff, 20, c=(-.066, .7428, -.018), kind=K_GLASS, ro=.05); g.AO[:] = .42; P += [lathe([(0, .003), (.0240, .003), (.0245, .050), (0, .053)], 0xfffaf0, 18, c=(-.066, .7428, -.018), ro=.9), lathe([(.0232, .078), (.0255, .081), (.0240, .092), (.010, .104), (0, .105)], CHROME, 20, c=(-.066, .7428, -.018), **CH), tb([(-.066, .846, -.018), (-.072, .862, -.018)], .0065), g]
    P += [bx((.070, .812, -.012), (.0014, .068, .046), 0xb0402a, .0010, R=rotz(-.10), ro=.35), bx((.0716, .8125, -.012), (.0010, .056, .036), 0xf6ead0, .0006, R=rotz(-.10), ro=.5)] + [bx((.0730, .846 - k * .014, -.012 - .004 * (k & 1)), (.0008, .0022, .026 - .006 * (k & 1)), 0x6a3018, .0004, R=rotz(-.10), ro=.5) for k in range(6)]
    M['TABLE'] = join(P)


def stool(M):
    M['STOOL'] = join([lathe([(0, .040), (.045, .040), (.060, .034), (.165, .016), (.185, .010), (.188, 0)], CHROME, 48, **CH), cyl((0, .03, 0), .032, .030, .60, CHROME, 24, **CH), lathe([(.030, .600), (.070, .625), (.150, .640), (.150, .650)], 0x2a2420, 32, ro=.5), tube([(math.sin(a) * .130, .240, math.cos(a) * .130) for a in np.linspace(0, 2 * math.pi, 36, False)], .0095, CHROME, 10, True, **CH)] + [tb([(0, .240, 0), (math.sin(a) * .130, .240, math.cos(a) * .130)], .0070) for a in (0, 2.094, 4.189)] + [lathe([(.160, .640)] + sum([[(.1735, y), (.1765, y + .0028), (.1735, y + .0056)] for y in (.643, .651, .659, .667)], []) + [(.168, .678)], CHROME, 56, sharp=20, **CH), lathe([(0, .7340), (.060, .7325), (.120, .7230), (.160, .7050), (.1705, .690), (.1690, .676)], 0xc04a22, 48, sharp=180, **VI), tube([(math.sin(a) * .1660, .6985, math.cos(a) * .1660) for a in np.linspace(0, 2 * math.pi, 48, False)], .0045, 0xf4e6cc, 7, True, **VI), ball((0, .7335, 0), (.012, .004, .012), 0xc04a22, 12, **VI)])


def counter(M):
    P = [bx((0, .53, -.02), (2.5, .43, .235), 0x7a2f16, .008, **VI), bx((0, .055, -.02), (2.46, .055, .20), 0x1c1410, .004, ro=.5), slab(rrect(2.585, .345, .05, 6), .046, 0xf0e6d0, .003, R=FLAT, c=(0, .966, 0), kind=K_FORM, ro=.18)]
    pp = rrect(2.588, .348, .052, 6); P += [tube([(a, y, b) for a, b in pp], .0055, CHROME, 8, True, **CH) for y in (.950, .966, .982)]; n = 46
    for i in range(n): x = -2.44 + 4.88 * i / (n - 1); q = lathe([(0, 0), (.030, .004), (.049, .030), (.052, .06), (.052, .74), (.049, .77), (.030, .796), (0, .80)], RUST if (i // 2) % 2 else 0xe6ac3c, 10, arc=(-math.pi / 2, math.pi / 2), sharp=180, **VI); P.append(q.moved(np.diag([1, 1, .75]), (x, .125, .216)))
    P += [bx((0, .125, .240), (2.50, .013, .022), CHROME, .004, **CH), bx((0, .920, .240), (2.50, .013, .022), CHROME, .004, **CH), tb([(-2.45, .19, .40), (2.45, .19, .40)], .020, n=14)] + [tb([(x, .19, .40), (x, .19, .22)], .013) for x in (-2.2, -1.1, 0, 1.1, 2.2)]
    # coffee machine: two warmers, two pots
    c = V(1.70, .989, -.06); P += [bx(c + V(0, .025, 0), (.23, .025, .19), CHROME, .010, **CH), bx(c + V(0, .24, -.115), (.225, .20, .070), CHROME, .014, **CH), bx(c + V(0, .400, .010), (.23, .058, .185), CHROME, .016, **CH), bx(c + V(0, .405, .197), (.16, .032, .003), 0x3a1a10, .001, ro=.3), bx(c + V(0, .24, -.042), (.18, .13, .003), 0x9a9c9a, .001, **CH)]
    for x in (-.105, .105):
        o = c + V(x, .050, .055); g = lathe([(0, .002), (.060, .002), (.072, .012), (.076, .045), (.066, .085), (.044, .108), (.042, .120), (.047, .128)], 0xffffff, 30, c=tuple(o), kind=K_GLASS, ro=.04); g.AO[:] = .40; P += [lathe([(0, 0), (.070, 0), (.072, .004), (0, .005)], 0x2a2420, 28, c=tuple(o + V(0, -.004, 0)), ro=.4), lathe([(0, .004), (.068, .006), (.0730, .042), (.069, .066), (0, .067)], 0x2a1008, 28, c=tuple(o), ro=.08), lathe([(.0455, .110), (.0475, .118), (.0475, .127), (.0445, .130)], CHROME, 28, c=tuple(o), **CH), tube(rounded([tuple(o + V(0, .118, .045)), tuple(o + V(0, .122, .105)), tuple(o + V(0, .040, .112))], .025, 5), .0085, 0x1c1410 if x < 0 else 0xd8702a, 8, flat=1.3, side=(1, 0, 0), ro=.35), g]; P += [cyl(o + V(0, .165, -.005), .062, .052, -.030 + .07, CHROME, 26, **CH), ball(tuple(c + V(x, .405, .202)), (.012, .012, .006), 0xe8441c if x > 0 else 0x5a1a10, 12, **GO if x > 0 else {})]
    # cake under a dome
    c = V(-.95, .989, -.02); cw = lambda a, r, y: 1 + (.03 * math.cos(a * 16) if y > .115 else 0); P += [lathe([(0, 0), (.060, 0), (.066, .006), (.022, .022), (.018, .045), (.060, .062), (.165, .070), (.176, .076), (.174, .081), (.165, .078), (0, .076)], 0xffffff, 48, c=tuple(c), **GL)]
    ck = Sculpt(.0062); ck.col(0xf6d8c8); ck._add(lambda x, y, z: np.maximum(np.sqrt(x * x + z * z) - .130, np.abs(y - .133) - .055), (-.13, .078, -.13), (.13, .188, .13), 0, '+'); ck.fn(lambda x, y, z, d: .0022 * np.sin(np.arctan2(x, z) * 30) - .0015 * noise(x * 40, y * 80, z * 40, 1)); ck.col(0x5a2c18); ck._add(lambda x, y, z: np.maximum(np.maximum(np.where((x > 0) & (z > 0), -np.minimum(x, z), .02) , 0) * 0 + np.maximum(-x + .0, -z + .0), np.maximum(np.sqrt(x * x + z * z) - .15, np.abs(y - .14) - .08)), (0, .06, 0), (.15, .20, .15), .002, '-', .004); cm = ck.mesh(2600, K_FOOD, .5); inn = (np.abs(cm.N[:, 1]) < .4) & (np.minimum(np.abs(cm.P[:, 0]), np.abs(cm.P[:, 2])) < .004) & (cm.P[:, 0] > -.004) & (cm.P[:, 2] > -.004); lay = np.mod((cm.P[:, 1] - .078) / .0367, 1); cm.C[inn] = np.where((lay[inn] > .82)[:, None], hexc(0xfff4e0), hexc(0x6a3418)); P.append(cm.at(*c)); P += [ball(tuple(c + V(math.sin(a) * .102, .195, math.cos(a) * .102)), (.011, .009, .011), 0xfff6e8, 10, kind=K_FOOD, ro=.4) for a in np.linspace(1.75, 6.1, 9)] + [ball(tuple(c + V(math.sin(a) * .102, .207, math.cos(a) * .102)), .0075, 0xc01a1a, 10, ro=.1) for a in np.linspace(1.75, 6.1, 9)]
    g = lathe([(.160, .080), (.160, .190), (.150, .225), (.120, .252), (.070, .268), (.015, .272)], 0xffffff, 48, c=tuple(c), kind=K_GLASS, ro=.04, sharp=180); g.AO[:] = .20; P += [g, ball(tuple(c + V(0, .285, 0)), .015, 0xffffff, 14, **GL)]
    # pie case
    c = V(.25, .989, -.08); P += [bx(c + V(0, .012, 0), (.36, .012, .17), CHROME, .004, **CH), bx(c + V(0, .488, 0), (.36, .012, .17), CHROME, .004, **CH)] + [bx(c + V(x * .352, .25, z * .162), (.007, .235, .007), CHROME, .002, **CH) for x in (-1, 1) for z in (-1, 1)] + [bx(c + V(0, .02 + .155 * k, 0), (.343, .0035, .158), 0xd8e4e0, .001, ro=.1) for k in (1, 2)]
    for k in range(3):
        for j in (-1, 1): o = c + V(j * .172, .026 + .155 * k, .01); P += pie(o, [(0xc23a20, 'lattice'), (0xf6e2a8, 'cream'), (0x8a2a4a, 'crust'), (0xf0a838, 'lattice'), (0x5a2a16, 'cream'), (0xc8843a, 'crust')][k * 2 + (j > 0)])
    for z in (-1, 1): g = bx(c + V(0, .25, z * .168), (.345, .225, .001), 0xffffff, .0004, kind=K_GLASS, ro=.03); g.AO[:] = .10; P.append(g)
    # milkshake mixer, register, napkins, mugs
    c = V(-1.72, .989, -.04); mint = 0x7fb8a0; q = Sculpt(.0062); q.col(mint); q.box((0, .02, .01), (.115, .020, .115), .018); q.cone((0, .02, -.070), (0, .36, -.070), .044, .036, k=.03); q.box((0, .385, -.005), (.105, .045, .095), .04, k=.03); P.append(q.mesh(2200, ro=.22).at(*c)); P += [bx(c + V(0, .385, .092), (.062, .012, .003), CHROME, .002, **CH)]
    for x in (-.055, .055): P += [cyl(c + V(x, .225, .045), .0045, .0045, .12, CHROME, 8, **CH), lathe([(0, 0), (.032, 0), (.034, .004), (.044, .150), (.046, .153), (.043, .152), (.032, .006), (0, .006)], CHROME, 28, c=tuple(c + V(x, .085, .045)), **CH), tb([tuple(c + V(x, .12, -.04)), tuple(c + V(x, .12, .01))], .006)]
    c = V(-2.22, .989, -.06); q = Sculpt(.0072); q.col(0x8a3a20); q.box((0, .055, 0), (.17, .055, .16), .02); q.box((0, .185, -.040), (.16, .10, .10), .03, k=.03); P.append(q.mesh(1500, ro=.25).at(*c)); P += [bx(c + V(0, .125, .098), (.135, .004, .070), 0x2a1a12, .002, R=rotx(.42), ro=.4), bx(c + V(0, .33, -.045), (.115, .045, .040), CHROME, .012, **CH), bx(c + V(0, .333, .0), (.095, .028, .003), 0x10201a, .001, ro=.1), bx(c + V(0, .052, .162), (.145, .034, .004), CHROME, .003, **CH), ball(tuple(c + V(0, .052, .170)), .010, 0x2a1a12, 10)] + [ball(tuple(c + V(-.10 + .040 * i, .120 + .021 * j, .150 - .046 * j)), (.0135, .008, .0135), [0xf4ead4, 0xf4ead4, 0xf4ead4, 0xf4ead4, 0xe0a030, 0xc23a28][i], 10, ro=.3) for i in range(6) for j in range(3)] + [bx(c + V(-.045 + i * .030, .334, .004), (.009, .017, .001), 0x6af0a0 if i else 0x2a4a3a, .0004, **GO) for i in range(4)]
    for x in (-.42, 1.18): o = V(x, .989, .12); P += [bx(o + V(0, .055, 0), (.055, .055, .040), CHROME, .010, **CH), bx(o + V(0, .055, .041), (.040, .040, .002), 0x2a2622, .001), bx(o + V(0, .055, .045), (.032, .034, .006), 0xfffaf0, .003, **CL)]
    for i, (x, z) in enumerate(((2.18, -.12), (2.29, -.05), (2.17, .02))):
        for k in range(3 if i else 2): P.append(M['CUP'].moved(np.diag([1, -1, 1]) @ roty(i * 2 + k), (x, .989 + .071 + .056 * k, z))) if False else P.append(lathe([(0, .070), (.036, .070), (.0435, .067), (.0508, .044), (.0520, .004), (.0510, 0), (.047, .002)], CREA, 26, c=(x, .989 + .058 * k, z), **GL))
    M['COUNTER'] = join(P)


def pie(o, what):
    col, kind = what; o = np.array(o); w = lambda a, r, y: 1 + (.022 * math.cos(a * 26) if r > .10 and y > .028 else 0); P = [lathe([(0, .002), (.082, .002), (.104, .032), (.116, .036), (.116, .040), (.103, .042), (.094, .036)], 0xd89a4c, 104, c=tuple(o), wob=w, kind=K_FOOD, ro=.65), lathe([(0, .0005), (.086, .0005), (.110, .031), (.108, .030), (.084, 0)], STEEL, 30, c=tuple(o), **CH)]
    if kind == 'cream': q = Sculpt(.0050); q.col(0xfff6e6); q.ell((0, .034, 0), (.100, .022, .100)); q.fn(lambda x, y, z, d: -.0095 * np.abs(np.sin(np.arctan2(x, z) * 4 + np.sqrt(x * x + z * z) * 45)) + .003); P.append(q.mesh(900, K_FOOD, .5).at(*o)); P += [ball(tuple(o + V(math.sin(a) * .05, .062, math.cos(a) * .05)), .007, col, 8, ro=.3) for a in range(5)]
    else:
        P.append(lathe([(0, .044 if kind == 'crust' else .034), (.060, .043 if kind == 'crust' else .034), (.100, .036)], 0xdca458 if kind == 'crust' else col, 36, c=tuple(o), kind=K_FOOD, ro=.55 if kind == 'crust' else .12))
        if kind == 'lattice':
            for k in range(-2, 3): l = math.sqrt(.098 ** 2 - (k * .036) ** 2); P += [bx(o + V(k * .036, .0385, 0), (.0075, .0026, l), 0xe0a654, .0015, kind=K_FOOD, ro=.6), bx(o + V(0, .0410, k * .036), (l, .0026, .0075), 0xe0a654, .0015, kind=K_FOOD, ro=.6)]
        else: P += [bx(o + V(math.sin(a) * .035, .0440, math.cos(a) * .035), (.0022, .0010, .017), 0x6a2a18, .0006, R=roty(a)) for a in np.linspace(0, 2 * math.pi, 6, False)]
    return P


def juke(M):
    P = []; out = [(-.42, 0), (.42, 0), (.42, 1.10)] + [(math.cos(a) * .42, 1.10 + math.sin(a) * .42) for a in np.linspace(.12, math.pi - .12, 20)] + [(-.42, 1.10)]; P.append(slab(out, .52, 0x6a3016, .018, seg=3, **WOOD).at(0, .03, 0)); P.append(bx((0, .035, 0), (.43, .035, .28), 0x2a160c, .010, **WOOD))
    def arch(r, y0=.12, n=22): return [(-r, y0), (-r, .6)] + [(math.cos(a) * r, 1.13 + math.sin(a) * r) for a in np.linspace(math.pi, 0, n)] + [(r, .6), (r, y0)]
    for r, c, w, k in ((.385, 0xff7a1c, .021, GO), (.338, CHROME, .008, CH), (.312, 0xffc840, .015, GO), (.288, CHROME, .006, CH)): P.append(tube([(a, b, .262) for a, b in arch(r)], w, c, 10, **k))
    P += [slab([(-.27, 0), (.27, 0), (.27, .28)] + [(math.cos(a) * .27, .28 + math.sin(a) * .27) for a in np.linspace(.15, math.pi - .15, 16)] + [(-.27, .28)], .012, 0x3a1a10, .003, ro=.3).at(0, .86, .262)]
    # records behind the glass, title cards, buttons, grille
    P += [lathe([(0, .001), (.030, .001), (.030, .0022), (.115, .0022), (.118, 0)], 0x15100e, 36, ro=.15).moved(rotx(math.pi / 2 - .45), (0, 1.235, .285)), lathe([(0, .0026), (.032, .0026)], 0xe8582a, 24, ro=.4).moved(rotx(math.pi / 2 - .45), (0, 1.235, .285)), tb([(.13, 1.29, .285), (.10, 1.27, .315), (.045, 1.225, .315)], .005)]
    for i in range(5):
        for k in (-1, 1): y = .905 + i * .040; P += [bx((k * .118, y, .271), (.098, .0155, .002), 0xfff0cc, .001, kind=K_GLOW, ro=.5), bx((k * .118, y + .004, .2735), (.070 - .012 * (i % 3), .0018, .0008), 0x9a2a1a, .0003), bx((k * .118, y - .005, .2735), (.055 + .010 * (i % 2), .0014, .0008), 0x3a2a1a, .0003)]
    P += [bx((-.225 + i * .050, .815, .285), (.017, .010, .012), 0xfff4dc if i % 2 else 0xe8442a, .004, ro=.2) for i in range(10)] + [bx((0, .800, .268), (.28, .030, .010), CHROME, .004, **CH)]
    P += [slab([(-.25, 0), (.25, 0), (.25, .44), (-.25, .44)], .010, 0x8a2a14, .003, ro=.8).at(0, .27, .262)]; [P.append(tb([(math.sin(a) * .02, .49, .272), (math.sin(a) * .245, .49 + math.cos(a) * .205, .272)], .0055, n=6)) for a in np.linspace(0, 2 * math.pi, 20, False)]; P += [tube([(math.sin(a) * r, .49 + math.cos(a) * r * .84, .275) for a in np.linspace(0, 2 * math.pi, 36, False)], .0065, CHROME, 8, True, **CH) for r in (.245, .16, .08)] + [ball((0, .49, .274), (.034, .030, .014), BRASS, 18, **CH)]; M['JUKE'] = join(P)


def lamp(M):
    M['LAMP'] = join([cyl((0, .29, 0), .0045, .0045, CEIL - 3.2 - .29, 0x2a1a12, 7), cyl((0, CEIL - 3.2 - .03, 0), .055, .055, .03, BRASS, 24, **CH), lathe([(0, .315), (.022, .312), (.030, .296), (.060, .276), (.064, .258), (.058, .250)], BRASS, 30, **CH), lathe([(.050, .252), (.090, .244), (.150, .210), (.195, .150), (.222, .075), (.232, .012), (.236, .004), (.232, 0), (.227, .004)], 0xe2641c, 64, kind=K_NONE, ro=.16, em=.10, sharp=180), lathe([(.227, .004), (.217, .074), (.190, .146), (.146, .204), (.050, .244)], 0xfff0d0, 56, ro=.5, em=.35, sharp=180), lathe([(.2345, .010), (.2385, .006), (.2360, -.002), (.2280, 0)], BRASS, 64, **CH), ball((0, .100, 0), (.062, .062, .062), 0xffe8bc, 20, **GO), cyl((0, .15, 0), .022, .026, .10, BRASS, 16, **CH)])


def plant(M):
    P = [lathe([(0, 0), (.145, 0), (.155, .008), (.150, .030), (.172, .080), (.205, .250), (.214, .330), (.222, .345), (.220, .362), (.205, .364), (.196, .340), (.19, .315), (0, .315)], 0xc4602c, 48, **GL), lathe([(.2075, .200), (.2125, .230)], 0xf0d8a0, 48, sharp=180, **GL), lathe([(.2160, .262), (.2185, .272)], 0xf0d8a0, 48, sharp=180, **GL), blob((0, .312, 0), (.188, .018, .188), 0x3a2416, faces=500, res=.008, amp=.006, ro=.95)]; rn = np.random.RandomState(5)
    for i in range(15):   # big split leaves on bent stems
        a = i * 2.399; h = .30 + .060 * i + .05 * rn.rand(); o = .16 + .20 * rn.rand() + .10 * (1 - i / 15); d = V(math.sin(a), 0, math.cos(a)); top = d * o + V(0, .33 + h, 0); P.append(tube(curve([(d[0] * .03, .31, d[2] * .03), tuple(d * o * .35 + V(0, .33 + h * .62, 0)), tuple(top)], 7), [.0085, .0065, .0045], 0x4f7436, 7, ro=.5)); L = .17 + .08 * rn.rand(); n = 15; bm = bmesh.new(); rows = []; e = np.cross(V(0, 1, 0), d)
        for k in range(n + 1):
            t = k / n; w = L * .62 * math.sin(math.pi * min(1, t * .92 + .10)) ** .75 * (1 - t ** 5); cut = .52 if k % 3 == 1 and 2 < k < n - 1 else 1.; c = top + d * (L * 1.9 * t * .72) + V(0, .10 * L + L * (.55 * t - 1.35 * t * t), 0); rows.append([bm.verts.new(c + e * w * cut * s * f + V(0, -abs(s) * w * .28 * f + w * .06, 0)) for s, f in ((-1, 1), (-1, .5), (0, 0), (1, .5), (1, 1))])
        f = [bm.faces.new((r[j], r[j + 1], q[j + 1], q[j])) for r, q in zip(rows, rows[1:]) for j in range(4)]; bmesh.ops.solidify(bm, geom=f, thickness=.0016); p = frombm(bm, [0x3f7a36, 0x4f8e3e, 0x356a34][i % 3], ro=.32, sharp=75); P.append(p)
    M['PLANT'] = join(P)


def clock(M):
    P = [cyl((0, 0, 0), .215, .215, .040, 0x7a4220, 60, .008, **WOOD).moved(rotx(math.pi / 2), (0, 0, 0)), lathe([(.205, .036), (.212, .050), (.222, .054), (.230, .044), (.226, .030)], BRASS, 64, **CH).moved(rotx(math.pi / 2), (0, 0, 0)), lathe([(0, .0400), (.206, .0400)], 0xfbf2dc, 48, ro=.5).moved(rotx(math.pi / 2), (0, 0, 0))]
    for i in range(12): a = i * math.pi / 6; R = rotz(-a); P += [bx(tuple(R @ V(0, .176, .0415)), (.0045 if i % 3 else .008, .018 if i % 3 else .024, .0012), 0x4a2414, .0006, R=R), slab([(-.010, .235), (.010, .235), (.0, .46 if i % 2 == 0 else .36)], .012, BRASS if i % 2 == 0 else 0x7a4220, .003, R=R, c=tuple(R @ V(0, 0, .018)), **(CH if i % 2 == 0 else WOOD))] + ([ball(tuple(R @ V(0, .465, .018)), .016, BRASS, 14, **CH)] if i % 2 == 0 else [])
    M['CLOCK'] = join(P); M['HANDLE'] = join([slab([(-.040, -.10), (.040, -.10), (.055, .70), (0, .92), (-.055, .70)], .030, 0x3a1c10, .008, ro=.4), lathe([(0, .02), (.09, .018), (.10, -.01)], 0x3a1c10, 20).moved(rotx(math.pi / 2), (0, 0, 0))])


def door(M):   # one leaf, hinge at the origin, reaching to +x
    w = DOORW - .02; P = [bx((w / 2, 1.34, 0), (w / 2, 1.30, .020), 0xa8481c, .008, **VI)]
    for s in (-1, 1):
        z = s * .0215; P += [bx((w / 2, .32, z), (w / 2 - .035, .25, .0025), STEEL, .002, **CH), bx((w - .105, 1.14, z), (.055, .17, .0030), STEEL, .002, **CH)] + [ball((x, y, z + s * .0025), (.006, .006, .003), CHROME, 8, **CH) for x in (.055, w / 2, w - .055) for y in (.095, .545)] + [ball((w - .105 + x, 1.14 + y, z + s * .003), (.005, .005, .003), CHROME, 8, **CH) for x in (-.042, .042) for y in (-.155, .155)]
        P.append(lathe([(.168, 0), (.175, .010), (.200, .012), (.212, .004), (.214, 0)], CHROME, 48, **CH).moved(rotx(s * math.pi / 2), (w / 2, 1.80, s * .019))); P += [ball((w / 2 + math.sin(a) * .191, 1.80 + math.cos(a) * .191, s * .031), (.007, .007, .004), STEEL, 8, **CH) for a in np.linspace(0, 2 * math.pi, 8, False)]
        P += [tube([(x, y0, s * .0215), (x, y1, s * .0215)], .0055, 0xe0a030, 6, **VI) for x, y0, y1 in ((.05, .64, 2.55), (w - .05, 1.38, 2.55), (w - .05, .64, .90))] + [tube([(.05, y, s * .0215), (w - .05, y, s * .0215)], .0055, 0xe0a030, 6, **VI) for y in (.64, 2.55)]
    P.append(lathe([(0, 0), (.172, 0)], 0xf4e8c8, 36, ro=.05, em=.16).moved(rotx(math.pi / 2), (w / 2, 1.80, .0245))); P.append(lathe([(0, 0), (.172, 0)], 0xf4e8c8, 36, ro=.05, em=.16).moved(rotx(-math.pi / 2), (w / 2, 1.80, -.0245))); P += [tb([(-.004, y - .07, 0), (-.004, y + .07, 0)], .013) for y in (.35, 1.34, 2.4)]; M['DOOR'] = join(P)


# ------------------------------------------------------------------ walls
def molding(p0, p1, y, prof, col=BRWN, out=(0, 0, 1)):
    """a strip along a wall; prof: (height, depth) points"""
    p0, p1 = V(p0[0], y, p0[1]), V(p1[0], y, p1[1]); o = np.array(out, float); bm = bmesh.new(); a = [bm.verts.new(p0 + o * d + V(0, h, 0)) for h, d in prof]; b = [bm.verts.new(p1 + o * d + V(0, h, 0)) for h, d in prof]
    for k in range(len(prof) - 1): bm.faces.new((a[k], a[k + 1], b[k + 1], b[k]))
    bm.faces.new(a[::-1]); bm.faces.new(b); p = frombm(bm, col, sharp=30, **WOOD); f = (np.cross(p.P[p.T[:, 1]] - p.P[p.T[:, 0]], p.P[p.T[:, 2]] - p.P[p.T[:, 0]]) * p.N[p.T[:, 0]]).sum(1); return p
RAIL = [(-.045, 0), (-.045, .012), (-.030, .020), (-.018, .022), (-.008, .040), (.010, .046), (.024, .046), (.030, .040), (.036, 0)]; BASE = [(0, 0), (0, .026), (.085, .026), (.100, .018), (.112, .012), (.120, 0)]; CROWN = [(-.16, 0), (-.16, .012), (-.13, .018), (-.07, .050), (-.03, .085), (0, .095), (0, 0)]
def wall(x0, x1, z, y0=0, out=1):
    c, h = (x0 + x1) / 2, (x1 - x0) / 2; P = []; o = (0, 0, out)
    if y0 < 1: P += [bx((c, .55, z - out * .05), (h, .55, .05), 0x7a4824, .0005, kind=21, ro=.45), molding((x0, z), (x1, z), 1.12, RAIL, out=o), molding((x0, z), (x1, z), 0, BASE, out=o)]; y0 = 1.1
    return P + [bx((c, (y0 + CEIL) / 2, z - out * .05), (h, (CEIL - y0) / 2, .05), 0xffffff, .0005, kind=22, ro=.9), molding((x0, z), (x1, z), CEIL, CROWN, out=o)]


def poster(k, w=.36, h=.46):   # x right, y up, z out of the wall
    bg = [0xe8d8a8, 0xc8582a, 0x3f7f78, 0xe6a838][k]; P = [bx((0, 0, .004), (w - .02, h - .02, .004), bg, .001, ro=.8)]; f = rrect(w, h, .012, 3); P.append(tube([(a, b, .014) for a, b in f], .017, 0x5a2c14, 8, True, flat=.8, side=(0, 0, 1), sharp=60, **WOOD)); S = lambda pts, col, z, t=.006: P.append(slab(pts, t, col, .0015, c=(0, 0, z), ro=.7)); C = lambda x, y, rx, ry, a0=0, a1=6.2832, n=26: [(x + math.cos(a) * rx, y + math.sin(a) * ry) for a in np.linspace(a0, a1, n, a1 < 6)]
    if k == 0: S(C(0, .02, .27, .27), 0xe8762a, .009); S(C(0, .06, .19, .13, 0, math.pi), 0xc07a30, .015); S(rrect(.20, .018, .016), 0x6a9a34, .017); P[-1] = P[-1].at(0, .045, 0); S(rrect(.185, .022, .018), 0x4a2414, .016); S(rrect(.19, .032, .03), 0xc07a30, .015); P[-2] = P[-2].at(0, .005, 0); P[-1] = P[-1].at(0, -.050, 0); [P.append(ball((x, y, .021), (.010, .006, .003), 0xf8ecc8, 8)) for x, y in ((-.09, .12), (-.03, .155), (.04, .15), (.10, .115), (0, .10))]
    if k == 1: S(C(0, .02, .25, .25), 0xf2dca8, .009); S([(-.11, .13), (.11, .13), (.09, -.12), (.06, -.14), (-.06, -.14), (-.09, -.12)], 0xfbf4e2, .015); S(C(.125, .02, .055, .065), 0xfbf4e2, .013); S(C(.125, .02, .032, .042), 0xf2dca8, .015); S(C(0, .13, .11, .020), 0x4a2414, .017); [P.append(tube(curve([(x, .17, .014), (x + .025, .20, .014), (x - .015, .235, .014), (x + .01, .265, .014)], 5), .006, 0xc8582a, 6, flat=.5)) for x in (-.05, 0, .05)]
    if k == 2: S(C(.05, .06, .20, .20), 0xf0b848, .009); S([(-.20, -.14), (.17, -.14), (.17, -.02), (-.20, .10)], 0xdca458, .015); S([(-.185, -.12), (.15, -.12), (.15, -.045), (-.185, .065)], 0xb02a20, .017); S([(-.21, .10), (.18, -.025), (.185, .01), (-.20, .14)], 0xe8bc74, .018); S(C(.06, .08, .07, .045), 0xfff8ea, .020)
    if k == 3: S(C(0, 0, .22, .28), 0xb03a24, .009); S([(-.075, .10), (.075, .10), (.045, -.20), (-.045, -.20)], 0xf4c8c0, .015); S(C(0, .10, .095, .070, 0, math.pi), 0xfff8ea, .015); S(C(0, .185, .022, .022), 0xc01a1a, .019); S([(-.065, -.20), (.065, -.20), (.08, -.225), (-.08, -.225)], 0xf2e6cc, .016); P.append(tube([(.03, .14, .017), (.085, .29, .017)], .008, 0xe0a030, 8))
    P.append(slab(rrect(w * .62, .022, .02), .004, 0x4a2414 if k != 1 else 0xf2dca8, .001, c=(0, -h + .085, .010), ro=.7)); return join(P)


def walls(M):
    n = RZ + .2; P = [bx((-RX - .05, .55, 0), (.05, .55, n), 0x7a4824, .0005, kind=21, ro=.45), bx((-RX - .05, (1.1 + CEIL) / 2, 0), (.05, (CEIL - 1.1) / 2, n), 0xffffff, .0005, kind=22, ro=.9), molding((-RX, n), (-RX, -n), 1.12, RAIL, out=(1, 0, 0)), molding((-RX, n), (-RX, -n), 0, BASE, out=(1, 0, 0)), molding((-RX, n), (-RX, -n), CEIL, CROWN, out=(1, 0, 0))]
    for i in range(4): P.append(poster(i).moved(roty(math.pi / 2), (-RX, 2.12, -3.6 + i * 2.4)))
    for z in (-2.4, 0, 2.4):   # brass wall lights between the posters
        P += [lathe([(0, 0), (.060, 0), (.060, .010), (.045, .018), (0, .020)], BRASS, 28, **CH).moved(rotz(-math.pi / 2), (-RX, 2.16, z)), tb([(-RX + .01, 2.16, z), (-RX + .09, 2.12, z), (-RX + .11, 2.20, z)], .008, BRASS, .03), lathe([(.022, 0), (.050, .012), (.072, .060), (.078, .115), (.074, .118), (.045, .020)], 0xffd894, 32, c=(-RX + .11, 2.205, z), ro=.4, em=.55), ball((-RX + .11, 2.255, z), .026, 0xfff0d0, 12, **GO)]
    M['SIDE_WALL'] = join(P)
    P = wall(-RX, -DOORW, -RZ) + wall(DOORW, RX, -RZ) + wall(-DOORW, DOORW, -RZ, 2.72)
    for s in (-1, 1): P += [bx((s * (DOORW + .055), 1.37, -RZ - .06), (.075, 1.37, .115), BRWN, .010, **WOOD), bx((s * (DOORW + .055), 1.37, -RZ + .058), (.045, 1.30, .006), 0x6a3c1e, .004, **WOOD)]
    P += [bx((0, 2.775, -RZ - .06), (DOORW + .15, .065, .125), BRWN, .010, **WOOD), bx((0, 2.875, -RZ + .02), (DOORW + .19, .018, .075), 0x6a3c1e, .006, **WOOD)]
    # shelves behind the counter
    for y in (1.75, 2.22): P += [bx((4.4, y, -RZ + .145), (2.3, .020, .145), 0x6a3a1c, .006, **WOOD), bx((4.4, y - .004, -RZ + .292), (2.3, .008, .004), BRASS, .002, **CH)] + [slab([(0, 0), (.22, 0), (.21, -.03), (.05, -.12), (.03, -.18), (0, -.18)], .025, BRASS, .004, R=roty(-math.pi / 2), c=(x, y - .02, -RZ), **CH) for x in (2.4, 3.7, 5.1, 6.4)]
    rn = np.random.RandomState(7); z = -RZ + .145; x = 2.22
    def bottle(x, y, c, h, r, lab): return [lathe([(0, 0), (r * .9, 0), (r, .006), (r, h * .55), (r * .85, h * .66), (r * .36, h * .80), (r * .34, h * .95), (r * .42, h * .96), (r * .42, h), (0, h)], c, 22, c=(x, y, z), ro=.10), lathe([(r + .0008, h * .16), (r + .0008, h * .44)], lab, 22, c=(x, y, z), sharp=180, ro=.7), cyl((x, y + h, z), r * .40, r * .40, .012, 0xe0a030, 12)]
    for y in (1.77, 2.24):
        x = 2.22
        while x < 6.55:
            k = rn.randint(5)
            if k == 0: P += sum([bottle(x + j * .085, y, [0x7a2a14, 0x3a5a2a, 0xc87a1c, 0x5a1a1c][rn.randint(4)], .25 + .05 * rn.rand(), .034, [0xf4e6c4, 0xe8b040, 0xf4e6c4][rn.randint(3)]) for j in range(3)], []); x += .31
            elif k == 1: P += [lathe([(0, .070), (.036, .070), (.0435, .067), (.0508, .044), (.0520, .004), (.0510, 0), (.047, .002)], [CREA, 0xe8b050, 0x7fa890][(j + a) % 3], 22, c=(x + .03 + .118 * a, y + .058 * j, z), **GL) for a in range(2) for j in range(1 + rn.randint(3))]; x += .28
            elif k == 2: P += [lathe([(0, 0), (.060, 0), (.075, .012), (.082, .10), (.075, .165), (.062, .172), (.062, .180), (.078, .184), (.076, .200), (.020, .214), (.020, .226), (0, .230)], [0xe0702a, 0x3f7f78, 0xe6b03c][rn.randint(3)], 32, c=(x + .06, y, z), **GL), lathe([(.0836, .070), (.0836, .110)], CREA, 32, c=(x + .06, y, z), sharp=180, ro=.6)]; x += .22
            elif k == 3: P += [lathe([(0, 0), (.055, 0), (.098, .013), (.101, .016), (.098, .017), (.05, .005), (0, .005)], CREA, 30, c=(x + .09, y + .0095 * j, z), **GL) for j in range(6 + rn.randint(8))]; x += .27
            else:
                for j in range(3): g = lathe([(0, .002), (.034, .002), (.036, .008), (.043, .110), (.0415, .110), (.034, .012), (0, .010)], 0xffffff, 18, c=(x + .03 + .094 * j, y, z), kind=K_GLASS, ro=.05); g.AO[:] = .42; P.append(g)
                x += .32
    # neon: PIE in a loop
    zz = -RZ + .055; q = lambda p, c, r=.0125: P.append(tube([(4.4 + a, 2.98 + b, zz) for a, b in p], r, c, 8, **GO)); q([(-.33, -.16), (-.33, .16), (-.22, .165), (-.165, .12), (-.165, .06), (-.22, .01), (-.31, .01)], 0xff5a3a); q([(-.03, -.16), (-.03, .16)], 0xff5a3a); q([(.30, .16), (.11, .16), (.11, .01), (.25, .01)], 0xff5a3a); q([(.11, .01), (.11, -.16), (.30, -.16)], 0xff5a3a); q(rounded([(-.48, -.27), (.45, -.27), (.45, .27), (-.48, .27), (-.48, -.20)], .10, 7), 0xffc24a, .0100)
    P += [slab(rrect(.56, .345, .10, 7), .016, 0x2a1810, .004, c=(4.385, 2.98, -RZ + .010), ro=.4)] + [tb([(4.4 + a, 2.98 + b, -RZ + .01), (4.4 + a, 2.98 + b, zz)], .005) for a, b in ((-.33, .1), (-.03, 0), (.11, .1), (.45, 0), (-.48, 0))]
    # a chalkboard with today's special, on the other side of the door
    c = V(-4.3, 2.25, -RZ); P += [bx(c + V(0, 0, .010), (.92, .52, .010), 0x26302a, .001, ro=.9), tube([(c[0] + a, c[1] + b, c[2] + .020) for a, b in rrect(.93, .53, .012, 2)], .028, 0x7a4420, 8, True, sharp=50, **WOOD)] + chalk(c)
    M['BACK'] = join(P)
    P = [bx((s * (KX + DOORW) / 2, CEIL / 2, -RZ - .16), ((KX - DOORW) / 2, CEIL / 2, .03), 0xe6e2cc, .0005, kind=23, ro=.3) for s in (-1, 1)] + [bx((0, (2.72 + CEIL) / 2, -RZ - .16), (DOORW, (CEIL - 2.72) / 2, .03), 0xe6e2cc, .0005, kind=23, ro=.3)]; M['KWALL'] = join(P)


STROKE = {'T': [[(0, 1), (1, 1)], [(.5, 1), (.5, 0)]], 'O': [[(.5, 1), (.1, .8), (0, .5), (.1, .2), (.5, 0), (.9, .2), (1, .5), (.9, .8), (.5, 1)]], 'D': [[(0, 0), (0, 1), (.6, .95), (1, .6), (1, .4), (.6, .05), (0, 0)]], 'A': [[(0, 0), (.5, 1), (1, 0)], [(.2, .4), (.8, .4)]], 'Y': [[(0, 1), (.5, .5), (1, 1)], [(.5, .5), (.5, 0)]], 'M': [[(0, 0), (0, 1), (.5, .4), (1, 1), (1, 0)]], 'E': [[(1, 1), (0, 1), (0, 0), (1, 0)], [(0, .5), (.8, .5)]], 'L': [[(0, 1), (0, 0), (1, 0)]], 'F': [[(1, 1), (0, 1), (0, 0)], [(0, .5), (.8, .5)]], 'P': [[(0, 0), (0, 1), (.8, 1), (1, .8), (.8, .5), (0, .5)]], 'I': [[(.5, 0), (.5, 1)]], 'C': [[(1, .85), (.5, 1), (.1, .8), (0, .5), (.1, .2), (.5, 0), (1, .15)]], 'K': [[(0, 0), (0, 1)], [(1, 1), (0, .45), (1, 0)]], 'S': [[(1, .85), (.5, 1), (.05, .8), (.3, .55), (.75, .45), (.95, .2), (.5, 0), (0, .15)]], 'U': [[(0, 1), (0, .2), (.4, 0), (1, .2), (1, 1)]], 'H': [[(0, 0), (0, 1)], [(1, 0), (1, 1)], [(0, .5), (1, .5)]], 'N': [[(0, 0), (0, 1), (1, 0), (1, 1)]], 'R': [[(0, 0), (0, 1), (.8, 1), (1, .8), (.8, .5), (0, .5)], [(.5, .5), (1, 0)]], '1': [[(.2, .8), (.5, 1), (.5, 0)]], '5': [[(1, 1), (.1, 1), (0, .55), (.6, .6), (1, .35), (.7, .02), (0, .1)]], '9': [[(1, .6), (.5, .45), (0, .7), (.4, 1), (1, .8), (.9, .2), (.4, 0)]], '.': [[(.45, 0), (.55, .06)]], '$': [[(1, .85), (.5, .95), (.05, .75), (.3, .55), (.75, .45), (.95, .25), (.5, .05), (0, .15)], [(.5, 1.1), (.5, -.1)]]}
def chalk(c):
    P = []; rn = np.random.RandomState(1)
    def line(t, x, y, h, col, r=.0042):
        for ch in t:
            for s in STROKE.get(ch, []): P.append(tube([tuple(c + V(x + a * h * .62 + rn.randn() * .0012, y + b * h + rn.randn() * .0012, .0215)) for a, b in s], r, col, 5, flat=.3, side=(0, 0, 1), ro=.95))
            x += h * (.92 if ch != ' ' else .6)
    line('TODAY', -.36, .26, .17, 0xf6e2a0, .0062); line('MEATLOAF', -.72, .06, .115, 0xf4f0e4); line('$1.95', .28, .06, .115, 0xf0a070); line('CHICKEN', -.72, -.13, .115, 0xf4f0e4); line('$1.55', .28, -.13, .115, 0xf0a070); line('PIE', -.72, -.32, .115, 0xf4f0e4); line('$.95', .37, -.32, .115, 0xf0a070); P.append(tube([tuple(c + V(-.60 + 1.2 * t, .215 + .006 * math.sin(t * 20), .0215)) for t in np.linspace(0, 1, 24)], .0045, 0xe89080, 5, flat=.3, side=(0, 0, 1), ro=.95)); return P


def front(M):   # windows to the street and the way in
    P = []; z = RZ
    for s in (-1, 1):
        x0, x1 = sorted((s * 1.0, s * RX)); c, h = s * 4.3, 3.3; P += [bx((c, .42, z + .05), (h, .42, .05), 0x7a4824, .0005, kind=21, ro=.45), molding((x0, z), (x1, z), 0, BASE, out=(0, 0, -1)), slab(rrect(h, .13, .03, 4), .040, 0x6a3a1c, .008, R=FLAT, c=(c, .872, z - .02), **WOOD)]
        for i in range(4): x = s * (1.05 + i * 2.18); P += [bx((x, 1.87, z + .03), (.055, .98, .055), BRWN, .012, **WOOD), bx((x, 1.87, z - .028), (.026, .96, .006), 0x6a3c1e, .004, **WOOD)]
        # a rod with rings and a short curtain in real folds
        P.append(tb([(x0 + .02, 2.80, z - .085), (x1 - .02, 2.80, z - .085)], .012, BRASS)); P += [ball((x, 2.80, z - .085), .022, BRASS, 14, **CH) for x in (x0 + .03, x1 - .03)]
        for w in range(3):
            a = s * (1.10 + w * 2.18); b = s * (3.18 + w * 2.18 - (.05 if w == 2 else 0)); a, b = min(a, b), max(a, b); n = 150; bm = bmesh.new(); rows = []; ph = w * 1.3 + s
            for j, y in enumerate((2.835, 2.80, 2.76, 2.66, 2.54, 2.44)): rows.append([bm.verts.new((a + (b - a) * i / n + .010 * math.sin(i * .84 + ph) * (j > 1), y - (.012 * (1 + math.sin(i * .84 + ph)) if j == 5 else 0), z - .085 + (.020 if j != 1 else .016) * (.6 + .12 * j) * math.sin(i * .84 + ph + .10 * j) + .006 * math.sin(i * .31))) for i in range(n + 1)])
            f = [bm.faces.new((r[i], r[i + 1], q[i + 1], q[i])) for r, q in zip(rows, rows[1:]) for i in range(n)]; bmesh.ops.solidify(bm, geom=f, thickness=.003); p = frombm(bm, 0xe08a2c, sharp=80, **CL); low = p.P[:, 1] < 2.47; p.C[low] = hexc(0xf4e4c0); P.append(p)
    P += [bx((0, (2.86 + CEIL) / 2, z + .05), (RX, (CEIL - 2.86) / 2, .05), 0xffffff, .0005, kind=22, ro=.9), bx((0, 2.875, z), (RX, .045, .062), BRWN, .010, **WOOD), molding((-RX, z), (RX, z), CEIL, CROWN, out=(0, 0, -1))]
    for s in (-1, 1):
        c = s * .475; P += [bx((s * .945, 1.42, z + .02), (.062, 1.42, .070), BRWN, .010, **WOOD)] + [bx((c + a * .395, 1.40, z + .04), (.050, 1.40, .030), 0x6a3216, .008, **WOOD) for a in (-1, 1)] + [bx((c, y, z + .04), (.36, h2, .030), 0x6a3216, .008, **WOOD) for y, h2 in ((.16, .16), (2.74, .06), (1.02, .055))] + [bx((c, .56, z + .045), (.35, .41, .012), 0x7a3c1a, .004, **WOOD), tb([(c - .30, 1.02, z - .045), (c + .30, 1.02, z - .045)], .016, BRASS)] + [tb([(c + a * .26, 1.02, z - .045), (c + a * .26, 1.02, z + .02)], .011, BRASS) for a in (-1, 1)]
    q = bmesh.new(); q.faces.new([q.verts.new(p) for p in ((-RX, .85, z + .06), (RX, .85, z + .06), (RX, 2.86, z + .06), (-RX, 2.86, z + .06))]); g = frombm(q, 0xffd9a0, K_GLASS, .05); g.AO[:] = .10; P.append(g); M['FRONT'] = join(P)


def kitchen(M):
    zc, zh = -(RZ + .2 + KZ) / 2, (KZ - RZ - .2) / 2; T = dict(kind=23, ro=.3); q = bmesh.new(); q.faces.new([q.verts.new(p) for p in ((-KX, .003, -RZ - .12), (KX, .003, -RZ - .12), (KX, .003, -KZ), (-KX, .003, -KZ))]); fl = frombm(q, 0xb06a48, **T); fl.N[:] = (0, 1, 0); P = [fl]
    for s in (-1, 1): P += [bx((s * (KX + .05), .75, zc), (.05, .75, zh), 0x8fa07a, .0005, **T), bx((s * (KX + .05), (1.5 + CEIL) / 2, zc), (.05, (CEIL - 1.5) / 2, zh), 0xece8d4, .0005, **T), bx((s * KX, 1.5, zc), (.010, .020, zh), 0x5a6a4a, .004, **T)]
    P += [bx((0, .75, -KZ - .05), (KX, .75, .05), 0x8fa07a, .0005, **T), bx((0, (1.5 + CEIL) / 2, -KZ - .05), (KX, (CEIL - 1.5) / 2, .05), 0xece8d4, .0005, **T), bx((0, 1.5, -KZ), (KX, .020, .010), 0x5a6a4a, .004, **T)]
    # where the dishes go: a steel table with a shelf, crates of clean china under it, a ticket rail over it
    P += [slab(rrect(1.75, .40, .02), .040, STEEL, .008, R=FLAT, c=(0, .885, -8.35), **CH), bx((0, .845, -7.965), (1.72, .025, .012), STEEL, .004, **CH), bx((0, .27, -8.35), (1.66, .012, .34), STEEL, .004, **CH)] + [cyl((x, .02, z), .022, .022, .84, STEEL, 16, **CH) for x in (-1.64, 0, 1.64) for z in (-8.02, -8.68)] + [lathe([(0, 0), (.024, 0), (.030, .008), (.024, .022)], 0x2a2622, 14, c=(x, 0, z)) for x in (-1.64, 0, 1.64) for z in (-8.02, -8.68)]
    for i, (x, c) in enumerate(((-1.22, 0xd8702a), (-.42, 0x3f7f78), (.45, 0xe0a838), (1.22, 0xd8702a))):
        P += [bx((x, .36, -8.30 + a * .20), (.27, .075, .007), c, .004, ro=.45) for a in (-1, 1)] + [bx((x + a * .265, .36, -8.30), (.007, .075, .20), c, .004, ro=.45) for a in (-1, 1)] + [bx((x, .292, -8.30), (.26, .006, .19), c, .002, ro=.45)]
        P += [lathe([(0, 0), (.06, 0), (.105, .014), (.108, .017), (.105, .018), (.055, .006), (0, .006)], CREA, 28, **GL).moved(rotz(math.pi / 2 - .10) , (x - .19 + j * .030, .405, -8.30)) for j in range(13)] if i % 2 == 0 else [lathe([(0, .070), (.036, .070), (.0435, .067), (.0508, .044), (.0520, .004), (.0510, 0), (.047, .002)], CREA, 20, c=(x - .17 + .113 * j, .30 + .07 * 0, -8.42 + .118 * k), **GL) for j in range(4) for k in range(3)]
    P += [bx((0, 1.62, -8.62), (1.5, .012, .020), STEEL, .004, **CH)] + [cyl((x, .90, -8.66), .012, .012, .72, STEEL, 12, **CH) for x in (-1.46, 1.46)] + [bx((-1.2 + i * .27, 1.545 - .012 * (i % 3), -8.598), (.045, .070, .0012), 0xfffbea, .0005, R=rotz(.05 * ((i * 7) % 3 - 1)), ro=.9) for i in (0, 1, 2, 3, 9)] + [bx((-1.2 + i * .27, 1.565 - .02 * k, -8.5962), (.030 - .008 * (k % 2), .0022, .0006), 0x4a5a8a, .0002, ro=.9) for i in (0, 1, 2, 3, 9) for k in range(4)] + [lathe([(0, .055), (.010, .054), (.020, .046), (.040, .018), (.044, 0)], CHROME, 26, c=(1.55, .905, -8.15), **CH), cyl((1.55, .957, -8.15), .006, .006, .012, CHROME, 10, **CH)]
    # range with a hood
    c = V(-2.60, 0, -8.90); P += [bx(c + V(0, .47, 0), (.52, .40, .72), STEEL, .012, **CH), bx(c + V(.526, .40, .10), (.008, .22, .52), 0x8a8c8a, .006, **CH), tb([c + V(.575, .60, -.36), c + V(.575, .60, .56)], .013), bx(c + V(.528, .80, .0), (.006, .050, .70), 0x3a3836, .003, ro=.4), bx(c + V(0, .892, 0), (.52, .018, .72), 0x2a2826, .006, ro=.5), bx(c + V(-.49, 1.05, 0), (.03, .17, .72), STEEL, .006, **CH)] + [tb([c + V(.575, .60, z), c + V(.53, .60, z)], .009) for z in (-.30, .50)] + [lathe([(0, .030), (.018, .028), (.024, .010), (.026, 0)], 0x1c1814, 18, ro=.3).moved(rotz(-math.pi / 2), c + V(.534, .80, -.58 + i * .23)) for i in range(6)] + [cyl(c + V(x, .0, z), .025, .025, .075, STEEL, 12, **CH) for x in (-.44, .44) for z in (-.62, .62)]
    for x in (-.22, .24):
        for z in (-.46, 0, .46): o = c + V(x, .912, z); P += [tube([tuple(o + V(math.sin(a) * r, .008, math.cos(a) * r)) for a in np.linspace(0, 2 * math.pi, 24, False)], .007, 0x1c1a18, 7, True, ro=.6) for r in (.06, .115)] + [bx(o + V(math.sin(a) * .09, .010, math.cos(a) * .09), (.006, .006, .055), 0x1c1a18, .002, R=roty(a), ro=.6) for a in np.linspace(0, 2 * math.pi, 6, False)] + [ball(tuple(o + V(math.sin(a) * .045, .006, math.cos(a) * .045)), (.006, .010, .006), 0x4a8aff, 7, **GO) for a in np.linspace(0, 2 * math.pi, 9, False) if x > 0]
    P += pot(c + V(-.22, .930, -.46), .135, .20, 0xb87040) + pot(c + V(.24, .930, -.02), .150, .06, 0x2a2826, True) + pot(c + V(-.22, .930, .44), .115, .13, STEEL)
    q = bmesh.new(); lo = [q.verts.new(c + V(x, 2.05, z)) for x, z in ((-.60, -.80), (.62, -.80), (.62, .80), (-.60, .80))]; m2 = [q.verts.new(c + V(x, 2.17, z)) for x, z in ((-.60, -.80), (.62, -.80), (.62, .80), (-.60, .80))]; hi = [q.verts.new(c + V(x, 2.70, z)) for x, z in ((-.60, -.36), (-.05, -.36), (-.05, .36), (-.60, .36))]; up = [q.verts.new(c + V(x, 4.0, z)) for x, z in ((-.60, -.36), (-.05, -.36), (-.05, .36), (-.60, .36))]; [q.faces.new((a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k])) for a, b in ((lo, m2), (m2, hi), (hi, up)) for k in range(4)]; bmesh.ops.recalc_face_normals(q, faces=q.faces); P.append(frombm(q, STEEL, bevel=.006, **CH)); P.append(tb([c + V(.60, 2.06, -.80), c + V(.60, 2.06, .80)], .012)); P += [bx(c + V(.0, 2.10, z), (.45, .010, .16), 0x6a6c6a, .003, R=rotz(.12), **CH) for z in (-.5, -.17, .17, .5)]
    # hanging pans, a shelf of pots, sink, fridge
    P += [tb([(-1.45, 2.28, -KZ + .30), (1.35, 2.28, -KZ + .30)], .014)] + [tb([(x, 2.28, -KZ + .30), (x, 2.28, -KZ)], .011) for x in (-1.40, 1.30)]
    for i in range(8): x = -1.25 + i * .34; r = .10 + .022 * ((i * 5) % 3); P += [tb([(x, 2.295, -KZ + .30), (x, 2.24, -KZ + .312), (x, 2.215, -KZ + .30)], .004), bx((x, 2.12, -KZ + .30), (.012, .10, .005), 0x2a2622, .003, ro=.4)] + [p.moved(rotx(math.pi / 2), (x, 2.02 - r, -KZ + .27)) for p in [lathe([(0, 0), (r * .82, 0), (r, .045), (r + .004, .046), (r - .001, .042), (r * .80, .004), (0, .004)], [0xb87040, STEEL, 0x2a2826][i % 3], 32, **(CH if i % 3 < 2 else dict(ro=.4)))]]
    P += [bx((-.2, 1.42, -KZ + .16), (1.35, .014, .16), STEEL, .005, **CH)] + [slab([(0, 0), (.28, 0), (.27, -.02), (.02, -.15), (0, -.15)], .010, STEEL, .002, R=roty(-math.pi / 2), c=(x, 1.408, -KZ), **CH) for x in (-1.4, -.2, 1.0)]
    for i, (x, r, h, cc) in enumerate(((-1.35, .11, .17, STEEL), (-1.05, .13, .22, 0xb87040), (-.70, .10, .13, STEEL), (-.40, .13, .16, STEEL), (.62, .12, .20, 0xb87040), (.92, .10, .15, STEEL))): P += pot(V(x, 1.434, -KZ + .17), r, h, cc)
    P += [lathe([(0, 0), (.055, 0), (.055, .15), (.058, .152), (.058, .166), (0, .168)], [0xc23a28, 0xe6b03c, 0xf4e6c8][i], 24, c=(-.10 + i * .17, 1.434, -KZ + .17), ro=.35) for i in range(3)]
    P += [bx((.1, .895, -KZ + .20), (1.55, .022, .20), STEEL, .008, **CH), bx((.1, .46, -KZ + .18), (1.50, .41, .17), 0x9aa09c, .010, **CH)] + [bx((-1.05 + i * .77, .47, -KZ + .356), (.365, .37, .008), STEEL, .008, **CH) for i in range(4)] + [tb([(-1.05 + i * .77 + .28, .58, -KZ + .380), (-1.05 + i * .77 + .28, .72, -KZ + .380)], .007) for i in range(4)] + [bx((.95, .918, -KZ + .21), (.30, .002, .13), 0x5a5e5c, .001, **CH), tb([(.95, .91, -KZ + .05), (.95, 1.22, -KZ + .05), (.95, 1.22, -KZ + .21), (.95, 1.14, -KZ + .21)], .013, CHROME, .06)] + [tb([(.95 + s * .10, .94, -KZ + .05), (.95 + s * .10, .98, -KZ + .10)], .010) for s in (-1, 1)] + [slab(rrect(.20, .14, .01), .024, 0xc89858, .004, R=FLAT, c=(-.95, .930, -KZ + .20), **WOOD), bx((-.98, .947, -KZ + .17), (.105, .0014, .020), CHROME, .0006, R=roty(.5), **CH), bx((-.845, .950, -KZ + .105), (.055, .009, .012), 0x2a1a12, .004, R=roty(.5))] + [blob((-.83 + i * .045, .962, -KZ + .27 + .02 * (i % 2)), (.026, .024, .026), 0xd03a22, faces=160, res=.006, ro=.2) for i in range(3)]
    c = V(2.62, 0, -KZ + .42); P += [bx(c + V(0, 1.03, 0), (.52, .98, .40), 0xc6c8c4, .016, **CH), bx(c + V(0, .035, 0), (.50, .035, .37), 0x2a2826, .004)] + [bx(c + V(x * .258, 1.06, .405), (.248, .92, .012), 0xd2d4d0, .008, **CH) for x in (-1, 1)] + [tb([c + V(x * .045, .92, .45), c + V(x * .045, 1.36, .45)], .012) for x in (-1, 1)] + [tb([c + V(x * .045, y, .45), c + V(x * .045, y, .41)], .009) for x in (-1, 1) for y in (.95, 1.33)] + [bx(c + V(0, 2.06, .35), (.50, .035, .010), 0x3a3836, .003), bx(c + V(-.27, 1.62, .4185), (.055, .040, .0012), 0xfff4c8, .0004, R=rotz(.08), ro=.9), bx(c + V(.20, 1.55, .4185), (.045, .060, .0012), 0xf4b8a8, .0004, R=rotz(-.06), ro=.9)] + [ball(tuple(c + V(x, y, .420)), (.010, .010, .005), cc, 10, ro=.3) for x, y, cc in ((-.27, 1.655, 0xc23a28), (.20, 1.605, 0x3f7f78))]
    P += [bx((x, 3.92, -7.6), (.12, .035, .62), 0xf4f4ea, .010, ro=.5) for x in (-1.4, 1.4)] + [tube([(x + a * .05, 3.875, -8.16), (x + a * .05, 3.875, -7.04)], .016, 0xf2fff0, 10, **GO) for x in (-1.4, 1.4) for a in (-1, 1)]; M['KITCHEN'] = join(P)


def pot(o, r, h, col, pan=False):
    o = np.array(o, float); P = [lathe([(0, 0), (r - .010, 0), (r - .002, .006), (r, .016), (r, h - .004), (r + .005, h), (r + .001, h + .001), (r - .005, h - .004), (r - .005, .008), (0, .006)], col, 40, c=tuple(o), **(CH if col != 0x2a2826 else dict(ro=.4)))]
    if pan: return P + [tb([o + V(0, h * .8, r), o + V(0, h * 1.2, r + .20)], .009, 0x2a2622, ro=.4, me=0, kind=0)] + [lathe([(0, 0), (.036, 0), (.040, .005), (.034, .011), (0, .013)], 0x5a2c18, 20, c=tuple(o + V(a, .006, b)), kind=K_FOOD, ro=.5) for a, b in ((.055, .03), (-.05, .045), (0, -.06))]
    return P + [tb([o + V(s * r, h * .78, -.030), o + V(s * (r + .032), h * .78, -.026), o + V(s * (r + .032), h * .78, .026), o + V(s * r, h * .78, .030)], .0055, CHROME, .012) for s in (-1, 1)] + ([lathe([(r + .004, h), (r + .004, h + .006), (r * .7, h + .020), (0, h + .028)], col, 40, c=tuple(o), **CH), lathe([(.008, 0), (.007, .012), (.016, .020), (.014, .030), (0, .032)], 0x2a2622, 16, c=tuple(o + V(0, h + .026, 0)))] if h > .15 else [])


def shard(M): p = slab([(-.030, -.016), (.004, -.024), (.030, -.010), (.022, .020), (-.010, .024), (-.026, .010)], .0055, 0xffffff, .0014, R=FLAT, c=(0, .003, 0), **GL); M['SHARD'] = p


def build():
    M = {}
    for f in (dishes, food, tray, shard, chairs, table, stool, counter, juke, lamp, plant, clock, door, walls, front, kitchen): f(M)
    return M
