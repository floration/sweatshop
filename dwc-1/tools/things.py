# things.py - everything that comes out of the parts machine. Each function returns one thing, y up; build() puts its middle at the origin.
from kit import *
import people
K_PAINT, K_HAZARD, K_CARTON = 40, 41, 44
CH = dict(kind=K_METAL, ro=.16, me=1); ST = dict(kind=K_METAL, ro=.38, me=1); GL = dict(kind=K_GLAZE, ro=.14); CL = dict(kind=K_CLOTH, ro=.92); WO = dict(kind=K_WOOD, ro=.5); PA = dict(kind=K_PAINT, ro=.42); RU = dict(ro=.62); GO = dict(kind=K_GLOW, ro=.5)
CHROME, STEEL, BRASS, IRON = 0xe4e2dc, 0xaab0b2, 0xd8a850, 0x5a5f62
E3 = np.eye(3); FLAT = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0.]]).T
def bx(c, h, col, bv=.006, **k): return box(c, h, col, bv, **k)
def cyl(c, r0, r1, h, col, n=24, bv=.003, **k): return lathe([(0, 0), (r0 - bv, 0), (r0, bv), (r1, h - bv), (r1 - bv, h), (0, h)], col, n, c, **k)
def tb(p, r, col=CHROME, rad=0, n=10, **k): return tube(rounded(p, rad, 6) if rad else p, r, col, n, **(dict(CH) | k))
def bolt(c, r=.006, R=None, col=STEEL): return lathe([(0, r * .9), (r * .8, r * .8), (r, r * .5), (r, 0)], col, 6, c, R=R, **ST)
ZUP = rotx(math.pi / 2); XUP = rotz(-math.pi / 2)   # y axis turned to +z, to +x


def toaster():
    b = Sculpt(.005); b.col(0xe8e4da); b.box((0, .095, 0), (.135, .080, .075), .045); b.fn(lambda x, y, z, d: np.maximum(.020 - y - d, 0)); P = [b.mesh(2600, K_METAL, .14, 1)]
    for z in (-.026, .026): P += [bx((0, .1735, z), (.095, .0035, .013), 0x15110f, .002, ro=.9), bx((0, .176, z + .015), (.098, .003, .0022), CHROME, .001, **CH), bx((0, .176, z - .015), (.098, .003, .0022), CHROME, .001, **CH)]
    P += [bx((.004, .180, .026), (.052, .030, .0060), 0xc8883c, .006, kind=K_FOOD, ro=.8), bx((.004, .181, .0325), (.043, .022, .0010), 0xe8bc78, .001, kind=K_FOOD, ro=.8)]
    P += [bx((0, .012, 0), (.128, .012, .068), 0x2a2622, .006, ro=.5), bx((.139, .110, 0), (.004, .045, .006), 0x15110f, .001), bx((.152, .135, 0), (.016, .008, .020), 0x2a2622, .006, ro=.4), lathe([(0, .016), (.013, .015), (.015, .010), (.015, 0)], 0x2a2622, 20, (.136, .055, .035), R=XUP, ro=.4)]
    return P


def duck():
    q = Sculpt(.0042); q.col(0xf7c41a); q.ell((0, .062, -.010), (.066, .058, .088)); q.ell((0, .150, .036), (.052, .050, .052), k=.022); q.cone((0, .085, -.080), (0, .118, -.112), .030, .010, k=.03); [q.ell((x * .060, .070, -.018), (.018, .034, .054), k=.010, R=rotx(-.25)) for x in (-1, 1)]; q.fn(lambda x, y, z, d: np.maximum(.012 - y - d, 0))
    b = Sculpt(.003); b.col(0xf07818); b.ell((0, .146, .092), (.026, .010, .026)); b.ell((0, .138, .086), (.021, .007, .020), k=.004); P = [q.mesh(4200, ro=.28), b.mesh(700, ro=.3)]
    for x in (-1, 1): P += [ball((x * .024, .166, .078), (.0105, .0130, .0085), 0xffffff, 14, ro=.2), ball((x * .024, .165, .0855), (.0055, .0070, .0030), 0x100c0a, 12, ro=.1)]
    return P


def phone():
    q = Sculpt(.0040); q.col(0xb8241c); q.chain(curve([(-.092, .046, 0), (-.060, .066, 0), (0, .074, 0), (.060, .066, 0), (.092, .046, 0)], 5), .0165, k=.004, flat=1.3, side=(0, 0, 1)); P = []
    for x in (-1, 1): q.cone((x * .092, .046, 0), (x * .098, .026, 0), .022, .029, k=.012); P += [lathe([(0, 0), (.024, 0), (.0275, .004), (.0275, .012)], 0x8a1812, 28, (x * .0985, .000, 0), R=rotz(x * .12), ro=.3)] + [ball((x * .0985 + math.sin(a) * r, .0005, math.cos(a) * r), (.0022, .0014, .0022), 0x15110f, 6) for r, n in ((.007, 5), (.015, 9)) for a in np.linspace(0, 6.28, n, False)]
    c = [(-.100 - .0 * t + .011 * math.sin(t * 60), .010 - .055 * math.sin(t * 2.6), .018 + .10 * t + .011 * math.cos(t * 60)) for t in np.linspace(0, 1, 110)]; return [q.mesh(2200, ro=.18), tube(c, .0036, 0x8a1812, 6, ro=.35)] + P


def teapot():
    b = lathe([(0, .004), (.050, .004), (.054, 0), (.058, .004), (.082, .030), (.092, .065), (.084, .100), (.060, .122), (.046, .126), (.046, .130)], 0x3f8a86, 48, sharp=70, **GL); l = lathe([(.050, .128), (.052, .133), (.040, .142), (.016, .150), (.010, .156), (.016, .164), (.012, .173), (0, .175)], 0x3f8a86, 40, sharp=70, **GL)
    sp = tube(curve([(.074, .045, 0), (.112, .062, 0), (.128, .096, 0), (.150, .122, 0)], 6), [.024, .019, .013, .010], 0x3f8a86, 14, sharp=60, **GL); hd = tube(curve([(-.072, .104, 0), (-.112, .112, 0), (-.134, .082, 0), (-.116, .046, 0), (-.080, .036, 0)], 6), [.009, .0085, .008, .0085, .010], 0x3f8a86, 10, flat=1.4, side=lambda i: (0, 0, 1), sharp=180, **GL)
    P = [b, l, sp, hd, ball((.1515, .1240, 0), (.0072, .0030, .0068), 0x100c0a, 10, R=rotz(-.8))]
    for k in range(9):
        a = k * 2 * math.pi / 9; c = V(math.sin(a) * .0905, .070, math.cos(a) * .0905)
        if abs(c[2]) < .02: continue
        P += [ball(c, (.0085, .0085, .0040), 0xf6ecd2, 10, R=roty(a), **GL), ball(c * V(1.03, 1, 1.03), (.0035, .0035, .0030), 0xe0a030, 8, R=roty(a), **GL)]
    return P


def wheel():
    P = [lathe([(.058, -.018), (.078, -.020), (.086, -.012), (.088, 0), (.086, .012), (.078, .020), (.058, .018), (.056, 0), (.058, -.018)], 0x1e1c1b, 48, R=ZUP, ro=.75), lathe([(.050, -.015), (.060, -.016), (.060, .016), (.050, .015), (.046, .006), (.046, -.006), (.050, -.015)], 0xc83a24, 40, R=ZUP, **PA), lathe([(0, -.026), (.010, -.026), (.018, -.020), (.018, .020), (.010, .026), (0, .026)], STEEL, 22, R=ZUP, **ST)]
    P += [bx((math.sin(a) * .032, math.cos(a) * .032, 0), (.0075, .020, .006), 0xc83a24, .003, R=rotz(-a), **PA) for a in np.linspace(0, 2 * math.pi, 5, False)] + [bx((math.sin(a) * .087, math.cos(a) * .087, x * .010), (.006, .0030, .007), 0x1e1c1b, .001, R=rotz(-a), ro=.8) for a in np.linspace(0, 2 * math.pi, 24, False) for x in (-1, 1)]; return P


def propeller():
    P = [lathe([(0, .034), (.010, .030), (.019, .016), (.022, 0), (.022, -.016), (0, -.018)], BRASS, 28, R=ZUP, **CH)]
    for k in range(3):
        n = 14; bm = bmesh.new(); r = []
        for i in range(n + 1): t = i / n; w = .012 + .026 * math.sin(math.pi * min(1, t * .85 + .12)) ** .8 * (1 - max(0, t - .85) * 4); tw = .95 - .60 * t; y = .014 + .125 * t; r.append([bm.verts.new((s * w * math.cos(tw), y, s * w * math.sin(tw))) for s in (-1, -.35, .35, 1)])
        f = [bm.faces.new((a[j], a[j + 1], b[j + 1], b[j])) for a, b in zip(r, r[1:]) for j in range(3)]; bmesh.ops.solidify(bm, geom=f, thickness=.0042); P.append(frombm(bm, 0xd8a850, bevel=.0012, seg=1, sharp=60, **CH).moved(rotz(k * 2.0944), (0, 0, 0)))
    return P


def bulb():
    g = lathe([(.017, .046), (.020, .058), (.034, .082), (.045, .108), (.046, .126), (.038, .148), (.020, .163), (0, .168)], 0xffe9a8, 40, ro=.1, em=.45, sharp=180); P = [g, lathe([(0, 0), (.006, 0), (.010, .006), (.015, .010)] + sum([[(.0165, .012 + k * .008), (.0142, .016 + k * .008)] for k in range(4)], []) + [(.017, .046)], BRASS, 28, sharp=60, **CH), ball((0, .001, 0), (.006, .003, .006), 0x2a2622, 10)]; return P


def spring():
    n = 7; p = [(math.sin(t * n * 2 * math.pi) * .036, .008 + t * .170, math.cos(t * n * 2 * math.pi) * .036) for t in np.linspace(0, 1, n * 22)]; e = [(math.sin(a) * .036, .006, math.cos(a) * .036) for a in np.linspace(0, 6.1, 26)]; return [tube(p, .0055, 0xc8ccd0, 9, sharp=180, **CH), tube(e, .0055, 0xc8ccd0, 9, sharp=180, **CH), tube([(a, .180, c) for a, b, c in e], .0055, 0xc8ccd0, 9, sharp=180, **CH)]


def boot():
    q = Sculpt(.0046); q.col(0x8a5226); q.cone((0, .050, -.040), (0, .180, -.050), .046, .050, k=.02); q.ell((0, .040, .020), (.043, .036, .085), k=.03); q.ell((0, .036, .072), (.047, .034, .048), k=.02); q.ell((0, .040, -.052), (.043, .040, .044), k=.02); q.fn(lambda x, y, z, d: np.maximum(np.maximum(.016 - y - d, y - .196 - d), 0)); q.cut('cone', (0, .110, -.048), (0, .26, -.055), .034, .043, k=.004); q.fn(lambda x, y, z, d: -.0022 * np.sin(y * 110 + z * 60 + 3 * noise(x * 20, y * 20, z * 20, 2)) * np.exp(-((y - .085) / .03) ** 2 - ((z - .02) / .05) ** 2))
    out = [(math.sin(a) * (.050 if math.cos(a) > .1 else .044) * (1 - .10 * math.exp(-((math.cos(a) + .1) / .3) ** 2)), math.cos(a) * (.114 if math.cos(a) > 0 else .092) + .010) for a in np.linspace(0, 2 * math.pi, 36, False)]; P = [q.mesh(3400, K_LEATHER, .42), slab(out, .018, 0x221a14, .003, R=FLAT, c=(0, .009, 0), ro=.8), tube([(math.sin(a) * .0475, .192, -.051 + math.cos(a) * .0475) for a in np.linspace(0, 6.2832, 28, False)], .0075, 0x6a3c1a, 8, True, kind=K_LEATHER, ro=.6)]
    for k in range(5): y, z = .078 + k * .024, .036 - k * .0105 - (.012 if k == 0 else 0) + .012; z = float(q.surf((0, y, .3), (0, 0, -1))[2]) + .002; P.append(tube(curve([(-.022, y - .004, z - .007), (0, y + .002, z + .001), (.022, y + .006, z - .007)], 4), .0032, 0xe8c050, 6, **CL)); P += [ball((x * .024, y, z - .008), (.0040, .0040, .0030), BRASS, 8, **CH) for x in (-1, 1)]
    return P


def clock():
    P = [lathe([(0, -.030), (.066, -.030), (.074, -.024), (.075, .022), (.070, .030), (.062, .026), (.061, .020)], 0x2f7a5a, 48, (0, .092, 0), R=ZUP, **PA), lathe([(0, .0205), (.062, .0205)], 0xfaf4e2, 40, (0, .092, 0), R=ZUP, ro=.4), lathe([(.063, .028), (.068, .034), (.0745, .026)], CHROME, 48, (0, .092, 0), R=ZUP, **CH)]
    for k in range(12): a = k * math.pi / 6; P.append(bx((math.sin(a) * .051, .092 + math.cos(a) * .051, .0215), (.0022, .0070 if k % 3 == 0 else .0040, .0008), 0x1a1614, .0004, R=rotz(-a)))
    for a, l, w in ((.9, .030, .0040), (-.5, .044, .0028)): P.append(bx((math.sin(a) * l / 2, .092 + math.cos(a) * l / 2, .0235), (w, l / 2 + .004, .0010), 0xb8241c, .0008, R=rotz(-a)))
    P.append(ball((0, .092, .0245), (.0055, .0055, .0030), BRASS, 10, **CH))
    for x in (-1, 1): P += [lathe([(.034, 0), (.033, .012), (.022, .024), (0, .029)], BRASS, 32, (x * .044, .160, 0), R=rotz(-x * .55), sharp=180, **CH), tb([(x * .030, .150, 0), (x * .046, .168, 0)], .0045), tb([(x * .044, .040, 0), (x * .060, .004, 0)], .0065)]
    return P + [tb([(-.040, .186, 0), (-.034, .212, 0), (.034, .212, 0), (.040, .186, 0)], .0045, rad=.016), bx((0, .186, 0), (.0035, .014, .0035), CHROME, .001, **CH), ball((0, .198, 0), (.010, .007, .010), CHROME, 12, **CH)]


def faucet():
    P = [cyl((0, 0, 0), .036, .034, .012, CHROME, 32, **CH), cyl((0, .010, 0), .020, .018, .090, CHROME, 28, **CH), tb([(0, .090, 0), (0, .165, 0), (.105, .165, 0), (.105, .118, 0)], .0130, rad=.042, n=16), cyl((.105, .108, 0), .0165, .0155, .018, CHROME, 24, **CH), cyl((0, .098, 0), .012, .010, .022, CHROME, 20, R=XUP @ rotz(math.pi), **CH), lathe([(0, 0), (.008, 0), (.010, .006), (.007, .018), (0, .020)], CHROME, 16, (0, .060, .018), R=ZUP, **CH)]
    for k in range(4): a = k * math.pi / 2 + .5; P.append(tb([(0, .060, .034), (math.sin(a) * .026, .060 + math.cos(a) * .026, .034)], .0062, n=8)); P.append(ball((math.sin(a) * .028, .060 + math.cos(a) * .028, .034), .0085, 0xb8241c if k % 2 else 0x2a62a8, 10, ro=.2))
    dr = Sculpt(.0016); dr.ell((.105, .092, 0), (.0062, .0068, .0062)); dr.cone((.105, .094, 0), (.105, .106, 0), .0052, .0010, k=.003); dr.col(0x6ab4e0); P.append(lathe([(0, .084), (.0050, .086), (.0064, .092), (.0040, .100), (0, .107)], 0x7ac0ea, 14, (.105, 0, 0), ro=.05, sharp=180)); return P


def plunger(): return [lathe([(.052, 0), (.060, .004), (.062, .014), (.057, .034), (.042, .054), (.024, .064), (.016, .070), (.016, .084), (0, .086)], 0xc4382a, 40, sharp=60, ro=.45), lathe([(.054, .002), (.046, .030), (0, .052)], 0x6a1a12, 30, ro=.8, sharp=180), cyl((0, .070, 0), .0105, .0095, .200, 0xd8a45c, 18, **WO), ball((0, .270, 0), (.0110, .0080, .0110), 0xd8a45c, 14, **WO)]


def horn():
    P = [lathe([(.0060, 0), (.0068, .060), (.012, .110), (.028, .145), (.050, .162), (.053, .1625), (.050, .158), (.026, .140), (.010, .108), (0, .10)], BRASS, 40, R=XUP, sharp=70, **CH), ball((-.040, 0, 0), (.046, .034, .034), 0x1e1c1b, 20, ro=.5), lathe([(.010, 0), (.013, .004), (.013, .018), (.008, .022)], CHROME, 20, (-.008, 0, 0), R=XUP, **CH), tb([(.050, -.006, 0), (.050, -.040, 0)], .0055), bx((.050, -.046, 0), (.020, .008, .012), CHROME, .003, **CH)]; return P


def cone(): return [bx((0, .008, 0), (.090, .008, .090), 0xe8541c, .006, ro=.55), lathe([(.066, .014), (.060, .022), (.0455, .090)], 0xf0601e, 40, ro=.5, sharp=180), lathe([(.0455, .090), (.0350, .138)], 0xf4f0e6, 40, ro=.35, sharp=180), lathe([(.0350, .138), (.0150, .230), (.0120, .236), (.010, .230), (.030, .10)], 0xf0601e, 40, ro=.5, sharp=60)]


def mug():
    P = [lathe([(0, .004), (.036, .004), (.040, 0), (.044, .004), (.045, .050), (.045, .096), (.0425, .099), (.0400, .096), (.0400, .080), (0, .080)], 0xf6f0e2, 44, sharp=70, **GL), lathe([(0, .0822), (.0398, .0822)], 0x3a1c0c, 32, ro=.06), tube(curve([(.042, .080, 0), (.066, .082, 0), (.076, .058, 0), (.066, .030, 0), (.042, .024, 0)], 6), .0062, 0xf6f0e2, 10, flat=1.4, side=lambda i: (0, 0, 1), sharp=180, **GL)]
    h = [(0, -.017), (.018, .002), (.018, .013), (.010, .018), (0, .011), (-.010, .018), (-.018, .013), (-.018, .002)]; P.append(slab([(a, b) for a, b in h], .004, 0xd02a1e, .001, c=(0, .050, .0440), ro=.2)); return P


def gear():
    n = 14; o = []
    for k in range(n):
        a = 2 * math.pi * k / n; w = 2 * math.pi / n
        for f, r in ((-.30, .068), (-.17, .088), (.17, .088), (.30, .068)): o.append((math.sin(a + f * w) * r, math.cos(a + f * w) * r))
    P = [slab(o, .030, 0x7c848a, .003, **ST), lathe([(.030, -.019), (.052, -.019), (.052, .019), (.030, .019), (.030, -.019)], 0x7c848a, 36, R=ZUP, **ST), lathe([(0, -.030), (.014, -.030), (.026, -.026), (.026, .026), (.014, .030), (0, .030)], 0xc8923a, 28, R=ZUP, **CH), lathe([(0, .0305), (.012, .0305)], 0x15110f, 20, R=ZUP), lathe([(0, .0305), (.012, .0305)], 0x15110f, 20, R=-ZUP @ np.diag([1, 1, -1]))]
    return P + [bolt((math.sin(a) * .041, math.cos(a) * .041, .019), .0065, ZUP) for a in np.linspace(0, 6.2832, 6, False)]


def plank(): return [slab(rrect(.150, .095, .018, 5), .028, 0xc8904c, .005, R=FLAT, c=(0, .014, 0), **WO)] + [lathe([(0, .0012), (.006, .0010), (.0075, 0)], STEEL, 14, (x * .128, .028, z * .073), **ST) for x in (-1, 1) for z in (-1, 1)]


def bucket():
    P = [lathe([(0, .004), (.058, .004), (.060, 0), (.064, .004), (.072, .060), (.0745, .062), (.0735, .066), (.084, .150), (.089, .152), (.089, .158), (.083, .158), (.080, .150), (.062, .010), (0, .010)], 0xa8b0b4, 48, sharp=50, **ST)]
    for x in (-1, 1): P += [bx((x * .084, .138, 0), (.0035, .014, .012), 0x8a9296, .002, **ST), ball((x * .089, .138, 0), .006, 0x8a9296, 10, **ST)]
    return P + [tube([(math.cos(a) * .090, .138 + math.sin(a) * .085, .028 * math.sin(a)) for a in np.linspace(0, math.pi, 26)], .0034, STEEL, 8, **CH), tube([(math.cos(a) * .090, .138 + math.sin(a) * .085, .028 * math.sin(a)) for a in np.linspace(1.25, 1.89, 9)], .0095, 0xc89050, 10, **WO)]


def iron():
    out = [(-.048, -.090), (.048, -.090), (.052, -.030), (.044, .040), (.024, .090), (0, .112), (-.024, .090), (-.044, .040), (-.052, -.030)]; R = FLAT @ np.diag([1, -1, 1.]); R = np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0.]]); P = [slab(out, .012, 0xd8dade, .003, R=R, c=(0, .006, 0), **CH)]
    q = Sculpt(.0042); q.col(0x2a62a8); q.ell((0, .020, -.012), (.045, .034, .092)); q.ell((0, .030, -.050), (.034, .040, .036), k=.03); q.fn(lambda x, y, z, d: np.maximum(.013 - y - d, 0)); h = Sculpt(.004); h.col(0x1e1c1b); h.chain(curve([(0, .045, -.066), (0, .098, -.066), (0, .110, -.020), (0, .094, .036), (0, .050, .044)], 5), .0125, k=.004); P += [q.mesh(1800, **PA), h.mesh(1300, ro=.4), lathe([(0, .012), (.013, .011), (.016, .004), (.016, 0)], 0xe8e0cc, 24, (0, .054, .008), ro=.3)]
    return P + [tube(curve([(0, .062, -.080), (.004, .070, -.105), (.030, .040, -.125), (.060, .012, -.115), (.085, .008, -.085)], 6), .0042, 0xd8a030, 7, **CL)]


def bar(): return [lathe([(0, -.150), (.027, -.150), (.030, -.147), (.030, .147), (.027, .150), (0, .150)], 0x9aa2a6, 36, R=XUP, **ST)] + [lathe([(0, .1503), (.004, .1503)], 0x2a2622, 10, R=XUP)]


def spindle():   # what the lathe makes of the bar: a fancy leg
    p = [(0, -.150), (.026, -.150), (.029, -.147), (.029, -.120), (.024, -.117), (.018, -.113), (.024, -.104), (.024, -.098), (.013, -.092), (.012, -.084), (.020, -.066), (.0275, -.044), (.0285, -.026), (.022, -.004), (.013, .014), (.012, .022), (.022, .028), (.024, .035), (.022, .042), (.012, .048), (.0115, .060), (.015, .084), (.021, .104), (.023, .112), (.017, .118), (.024, .123), (.029, .126), (.029, .147), (.026, .150), (0, .150)]; return [lathe(p, 0xc8d0d4, 40, R=XUP, sharp=50, **CH)]


def fish():
    q = Sculpt(.0040); q.col(0x7aa0b4); q.ell((0, 0, .010), (.026, .044, .100)); q.cone((0, .002, -.070), (0, .004, -.125), .020, .010, k=.03); q.col(0xe8e4d8); q.ell((0, -.014, .020), (.0245, .032, .088), k=.004, soft=.02); q.cut('box', (0, -.004, .122), (.03, .0035, .018), .002, k=.004, R=rotx(-.2)); q.fn(lambda x, y, z, d: -.0009 * np.abs(np.sin(z * 260 + np.floor(y * 90) * 1.57)) * (z < .055)); P = [q.mesh(3000, ro=.18)]
    for o, t in (([(.120, .004), (.170, .058), (.156, .010), (.172, -.050)], .005), ([(-.030, .040), (.010, .074), (.056, .062), (.052, .030)], .004), ([(.010, -.036), (.040, -.066), (.056, -.026)], .004)): P.append(slab(o, t, 0x4a7084, .0015, R=roty(math.pi / 2), ro=.3))
    for x in (-1, 1): P += [ball((x * .0215, .012, .074), (.0050, .0120, .0120), 0xf8f4e4, 14, ro=.1), ball((x * .0258, .012, .075), (.0025, .0060, .0060), 0x100c0a, 10, ro=.05), slab([(0, 0), (.040, .014), (.044, -.016)], .003, 0x4a7084, .001, R=roty(math.pi / 2 + x * .5), c=(x * .025, -.012, .036), ro=.3)]
    return P


def banana():
    q = Sculpt(.0036); q.col(0xf4ce30); c = curve([(-.092, .052, 0), (-.060, .014, 0), (0, -.004, 0), (.060, .014, 0), (.086, .044, 0)], 5); r = np.interp(np.linspace(0, 1, len(c)), [0, .12, .4, .7, .92, 1], [.008, .017, .0215, .020, .012, .006]); q.chain(c, list(r), k=.004); q.fn(lambda x, y, z, d: .0012 * np.cos(np.arctan2(z, y - .02 - x * x * 5) * 5)); q.col(0x4a3418); q.cone((-.092, .052, 0), (-.104, .074, 0), .0068, .0055, k=.003, soft=.008); q.cone((.086, .044, 0), (.089, .049, 0), .0060, .0045, k=.002, soft=.005); p = q.mesh(1600, ro=.42); n = noise(p.P[:, 0] * 70, p.P[:, 1] * 160, p.P[:, 2] * 160, 4); p.C[n > .80] *= .45; return [p]


def brick(): p = bx((0, .032, 0), (.100, .032, .048), 0xa8482c, .004, ro=.95, kind=K_FOOD); return [p] + [lathe([(0, .0645), (.014, .0645)], 0x4a1c10, 18, (x, 0, 0), ro=1) for x in (-.055, 0, .055)]


def wrench():
    a = [(math.sin(t) * .030, math.cos(t) * .030 + .105) for t in np.linspace(.55, 2 * math.pi - .55, 24)]; o = a + [(-.0125, .125), (-.0125, .096), (.0125, .096), (.0125, .125)]; b = [(math.sin(t) * .027, math.cos(t) * .027 - .112) for t in np.linspace(math.pi + .55, 3 * math.pi - .55, 24)]; o2 = b + [(.0100, -.132), (.0100, -.104), (-.0100, -.104), (-.0100, -.132)]
    return [slab(o[::-1], .014, 0xb8bec2, .002, **CH), slab(o2, .013, 0xb8bec2, .002, **CH), bx((0, -.003, 0), (.0115, .088, .0055), 0xb8bec2, .003, **CH), bx((0, -.003, 0), (.0070, .066, .0064), 0x90989c, .002, **ST)]


def chicken():   # rubber, plucked, surprised
    q = Sculpt(.0040); q.col(0xf0c060); q.ell((0, .045, 0), (.044, .064, .040)); q.cone((0, .085, .002), (0, .165, .010), .024, .016, k=.02); q.ell((0, .182, .014), (.023, .025, .026), k=.01); [q.cone((x * .024, .005, .004), (x * .030, -.075, .008), .017, .0085, k=.012) for x in (-1, 1)]; [q.chain([(x * .040, .070, 0), (x * .066, .040, .006), (x * .056, .008, .014)], [.013, .012, .007], k=.012) for x in (-1, 1)]
    for x in (-1, 1): [q.cone((x * .030, -.078, .008), (x * .030 + d, -.092, .032 - abs(d) * .4), .0065, .0045, k=.004) for d in (-.016, 0, .016)]
    q.fn(lambda x, y, z, d: -.0016 * noise(x * 190, y * 190, z * 190, 3) * (y < .15)); c = Sculpt(.0026); c.col(0xd02a1e); [c.ell((0, .210 + dy, z), (.0055, .013, .011), k=.005) for z, dy in ((-.004, -.002), (.010, .004), (.024, 0))]; c.ell((0, .158, .036), (.006, .013, .007)); b = Sculpt(.0024); b.col(0xf08a1c); b.cone((0, .186, .036), (0, .188, .062), .0095, .003, k=.002); b.cone((0, .174, .034), (0, .166, .054), .0080, .003, k=.002)
    return [q.mesh(3600, ro=.3), c.mesh(700, ro=.35), b.mesh(500, ro=.3)] + [ball((x * .0185, .190, .026), (.0065, .0085, .0085), 0xffffff, 12, ro=.1) for x in (-1, 1)] + [ball((x * .0235, .191, .030), (.0028, .0038, .0038), 0x100c0a, 8, ro=.05) for x in (-1, 1)]


def gnome():
    q = Sculpt(.0040); q.col(0x2a62a8); q.ell((0, .060, 0), (.050, .056, .044)); q.fn(lambda x, y, z, d: np.maximum(.012 - y - d, 0)); s = Sculpt(.0032); s.col(0xf0b890); s.ell((0, .124, .006), (.034, .032, .032)); s.col(0xe89070); s.ell((0, .122, .042), .0115, k=.004, soft=.006); h = Sculpt(.0036); h.col(0xd02a1e); h.cone((0, .142, .0), (0, .190, -.004), .038, .022, k=.01); h.cone((0, .190, -.004), (.008, .245, -.016), .022, .005, k=.012); h.ring((0, .142, .002), (0, 1, .05), .036, .0075, k=.006)
    b = Sculpt(.0032); b.col(0xf6f2e8); b.ell((0, .098, .034), (.032, .030, .014)); b.cone((0, .090, .040), (0, .054, .044), .022, .004, k=.014); [b.ell((x * .013, .114, .041), (.014, .007, .008), k=.004) for x in (-1, 1)]; b.fn(lambda x, y, z, d: -.0018 * np.sin(x * 420 + 3 * noise(x * 60, y * 60, z * 60, 1))); a = Sculpt(.0034); a.col(0x2a62a8); [a.chain([(x * .044, .088, .004), (x * .062, .062, .018), (x * .034, .046, .042)], [.014, .013, .011], k=.006) for x in (-1, 1)]; a.col(0xf0b890); [a.ell((x * .028, .045, .046), .0105, k=.004, soft=.003) for x in (-1, 1)]
    P = [q.mesh(1500, **GL), s.mesh(900, **GL), h.mesh(1200, **GL), b.mesh(1400, **GL), a.mesh(1100, **GL), lathe([(.0475, .040), (.0510, .044), (.0510, .054), (.0480, .058)], 0x1e1c1b, 32, R=np.diag([1, 1, .88]), ro=.4), bx((0, .050, .0465), (.010, .009, .004), BRASS, .002, **CH)]
    return P + [ball((x * .013, .131, .034), (.0048, .0062, .0040), 0x100c0a, 10, ro=.05) for x in (-1, 1)] + [ball((x * .024, .012, .022), (.022, .012, .034), 0x3a2414, 14, **GL) for x in (-1, 1)]


def dynamite():
    P = []
    for x, y in ((-.024, 0), (.024, 0), (0, .040)): P += [lathe([(0, -.095), (.020, -.095), (.022, -.092), (.022, .092), (.020, .095), (0, .095)], 0xd02a1e, 24, (x, y, 0), R=ZUP, ro=.7), lathe([(0, .0955), (.0175, .0955)], 0xe8c890, 20, (x, y, 0), R=ZUP, ro=.9)]
    for z in (-.050, .050): P.append(tube(rounded([(-.050, -.026, z), (.050, -.026, z), (.050, .012, z), (.016, .066, z), (-.016, .066, z), (-.050, .012, z)], .020, 4, True), .006, 0x2a2622, 6, True, flat=1.8, side=(0, 0, 1), ro=.4))
    return P + [bx((0, .070, 0), (.034, .010, .030), 0x2a2622, .004, ro=.4), bx((0, .0805, 0), (.024, .002, .014), 0x401010, .001, ro=.2)] + [tube(curve(p, 5), .0026, c, 6, ro=.4) for p, c in (([(-.02, .076, .028), (-.030, .070, .070), (-.024, .010, .100), (-.024, 0, .096)], 0xf0c020), ([(.02, .076, .028), (.034, .072, .070), (.024, .012, .102), (.024, 0, .096)], 0x2a62a8))]


def sandwich():
    tri = lambda s: [(-.075 * s, -.040 * s), (.075 * s, -.040 * s), (0, .050 * s)]; P = []; y = 0
    for h, c, s, k in ((.016, 0xe8c890, 1, .9), (.005, 0x5f9a34, 1.08, .4), (.006, 0xe8a0a0, 1.02, .4), (.004, 0xf2b02a, 1.05, .3), (.005, 0xc83a22, .98, .15), (.016, 0xe8c890, 1, .9)): P.append(slab(tri(s), h, c, .003 if h > .01 else .001, R=FLAT, c=(0, y + h / 2, 0), kind=K_FOOD, ro=k)); y += h
    return P + [tb([(0, y + .040, -.004), (0, .002, -.004)], .0016, 0xd8a45c, kind=K_WOOD, me=0), ball((0, y + .010, -.004), (.010, .008, .010), 0x7a8a2a, 12, ro=.2), ball((0, y + .0175, -.004), (.003, .002, .003), 0xb8241c, 8)]


def teeth():
    P = []
    for s, tilt in ((1, .22), (-1, 0)):
        q = Sculpt(.0030); q.col(0xe86a72); q.chain([(math.sin(a) * .036, 0, math.cos(a) * .044 - .010) for a in np.linspace(-1.75, 1.75, 17)], .0105, k=.003); R = rotx(-tilt); T = (0, .030 if s > 0 else 0, -.008 if s > 0 else 0); P.append(q.mesh(1100, ro=.15).moved(R, T))
        for a in np.linspace(-1.55, 1.55, 12): w = .0058 if abs(a) < .5 else .0048; P.append(bx(tuple(R @ V(math.sin(a) * .038, -s * .0100, math.cos(a) * .046 - .010) + V(*T)), (w, .0078, .0040), 0xfffaf0, .0025, R=R @ roty(a), ro=.12))
    return P + [bx((0, -.020, -.012), (.018, .008, .016), 0xb8241c, .004, ro=.3), lathe([(0, 0), (.004, 0), (.004, .016), (.011, .017), (.011, .021), (0, .021)], BRASS, 14, (.018, -.020, -.012), R=XUP, **CH), tb([(-.028, .008, -.040), (-.034, .018, -.052), (-.028, .028, -.040)], .003), tb([(.028, .008, -.040), (.034, .018, -.052), (.028, .028, -.040)], .003)]


# ------------------------------------------------------------------ what should not be there. Clean toy-like ends: a pink disc with a white bone
SK = 0xeab08c
def boneend(c, R, r): return [lathe([(0, .0030), (r * .38, .0030), (r * .42, 0)], 0xfaf4e4, 18, c, R=R, ro=.3), lathe([(r * .36, .0016), (r * .93, .0010), (r, -.0020), (r * 1.01, -.008)], 0xd8485a, 26, c, R=R, ro=.35, sharp=50)]
def tint(p, c): m = p.S == people.S_SKIN; p.C[m] *= hexc(c); p.S[:] = 0; return p
DOWN = rotx(math.pi)
def lhand(): h = people.hand('relax'); f = Sculpt(.004); f.col(SK); f.cone((0, -.060, 0), (0, -.010, 0), .0290, .0255, k=.01, flat=.9, side=(0, 0, 1)); f.fn(lambda x, y, z, d: np.maximum(-.066 - y - d, 0)); return [tint(h, SK), f.mesh(500, K_SKIN, .52)] + boneend((0, -.066, 0), DOWN, .0285)
def foot():
    q = Sculpt(.0036); q.col(SK); q.ell((0, .030, -.050), (.030, .032, .036)); q.ell((0, .024, .010), (.034, .024, .070), k=.03); q.ell((0, .020, .055), (.042, .019, .034), k=.02); q.cone((0, .040, -.040), (0, .120, -.044), .031, .034, k=.03); q.ell((.030, .056, -.040), .010, k=.012); q.ell((-.030, .052, -.040), .010, k=.012); P = []
    for i, (x, z, r) in enumerate(((.029, .098, .0155), (.007, .102, .0108), (-.010, .098, .0098), (-.024, .090, .0090), (-.037, .080, .0084))): q.cone((x * .9, .018, z - .030), (x, .014, z), r * .95, r, k=.005); P.append(ball((x, .014 + r * .80, z + r * .30), (r * .62, r * .26, r * .60), (1, .90, .86), 10, ro=.25))
    q.fn(lambda x, y, z, d: np.maximum(np.maximum(y - .124, .0010 - y) - d, 0)); return [q.mesh(3000, K_SKIN, .52)] + P + boneend((0, .124, -.044), E3, .0345)
def leg():
    q = Sculpt(.0050); q.col(0x34507a); q.cone((0, .30, 0), (0, .16, .012), .066, .054, k=.02); q.cone((0, .16, .012), (0, -.02, 0), .054, .052, k=.02); q.fn(lambda x, y, z, d: -.004 * np.sin(y * 95 + 4 * noise(x * 14, y * 14, z * 14, 2)) * np.exp(-((y - .15) / .06) ** 2) + np.maximum(np.maximum(y - .325, -.030 - y) - d, 0)); return [q.mesh(2200, **CL)] + [p.at(0, -.175, .040) for p in boot()] + boneend((0, .325, 0), E3, .058)
def arm():
    q = Sculpt(.0046); q.col(0x34507a); q.cone((0, -.235, 0), (0, -.10, -.030), .050, .046, k=.02); q.cone((0, -.10, -.030), (0, .045, 0), .046, .040, k=.03); q.fn(lambda x, y, z, d: -.0035 * np.sin(y * 110 + 4 * noise(x * 16, y * 16, z * 16, 2)) * np.exp(-((y + .10) / .06) ** 2) + np.maximum(np.maximum(y - .050, -.245 - y) - d, 0)); cu = lathe([(.030, .0), (.043, -.002), (.0455, .004), (.0445, .030), (.040, .034), (.028, .033)], 0x4a6a9a, 24, (0, .030, 0), **CL); return [q.mesh(1900, **CL), cu, tint(people.hand('relax'), SK).at(0, .088, 0)] + boneend((0, -.245, 0), DOWN, .046)
def head():
    import cast; s = cast.kev(); ps = [p for p in s.parts if p.B[0, 0] in (people.B_HEAD, people.B_EYR, people.B_EYL, people.B_BRR, people.B_BRL)] + [p.at(*-s.T[p.B[0, 0]][1]).moved(rotx(-.55), s.T[p.B[0, 0]][1]) for p in s.parts if p.B[0, 0] in (people.B_LIR, people.B_LIL)] + s.heads[0]; o = []
    for p in ps:
        for k, c in ((people.S_SKIN, s.skin), (people.S_HAIR, s.hair)): p.C[p.S == k] *= hexc(c)
        p.S[:] = 0; p.B[:] = 0; p.W[:] = 0; o.append(p.at(*-s.hp))
    return o + boneend((0, -.082, -.014), DOWN, .046)


ITEMS = dict(TOASTER=toaster, DUCK=duck, PHONE=phone, TEAPOT=teapot, WHEEL=wheel, PROP=propeller, BULB=bulb, SPRING=spring, BOOT=boot, CLOCK=clock, FAUCET=faucet, PLUNGER=plunger, HORN=horn, CONE=cone, MUG=mug, GEAR=gear, PLANK=plank, BUCKET=bucket, IRON=iron, BAR=bar, SPINDLE=spindle,
             FISH=fish, BANANA=banana, BRICK=brick, WRENCH=wrench, CHICKEN=chicken, GNOME=gnome, SANDWICH=sandwich, TEETH=teeth, DYNAMITE=dynamite, HAND=lhand, FOOT=foot, LEG=leg, ARM=arm, HEAD=head)
def build(only=None):
    for n, f in ITEMS.items():
        if only and n not in only: continue
        p = join(f()); p.S[:] = 0; lo, hi = p.P.min(0), p.P.max(0); yield n, p.at(*(-(lo + hi) / 2))
