# The visitor from the sky: his saucer, his holiday camp, his body (the parts that differ from person() in export.py) and the tools he makes.
# Everything in "alglow" shines by itself in the game (world.frag, kind 21). Held tools run along -y through the fist at the origin, like in items.py.
import math
import numpy as np
import styles as st, wii as W, items as I
from styles import C, hexc, T, R, S, curve
from mathutils import Vector
pi = math.pi; ball, box, tube, lathe, prism, at, grid, kind = st.ball, st.box, W.tube, W.lathe, st.prism, I.at, I.grid, I.kind
NEW = dict(alskin='41cf83', alskin2='1fae72', aleye='17192f', alhull='e3e1fb', alhull2='9b7ffa', algrip='71459e', alglow='8bfdb3', altrim='f152b1', alshirt='fd745f', alglass='98d6f7', alsock='fdfefb', alstrap='7f3a4b', alcloth='fef081')
C.update({k: hexc(v) for k, v in NEW.items()})
kind('alskin alskin2', 'soft', .8, 'box', .22); kind('aleye alglass', 'soft', .5, 'box', .9); kind('alhull alhull2', 'soft', .5, 'box', .85); kind('algrip alstrap', 'leather', .4, 'box', .2); kind('alglow altrim', 'soft', .5, 'box', .5); kind('alshirt alsock alcloth', 'cloth', 1.1, 'box', 0)
PICK = dict(alskin='3ed180', alskin2='1cad6c', aleye='151b33', alhull='e1e0ff', alhull2='9d80ff', algrip='7043a0', alglow='8affb1', altrim='f450b3', alshirt='ff725e', alglass='96d8fa', alsock='ffffff', alstrap='7e3749', alcloth='fff184')
def ring(c, r, w, k, n=33, s=8, ax=(1, 1)): tube([(c[0] + r * ax[0] * math.cos(a), c[1] + r * ax[1] * math.sin(a), c[2]) for a in np.linspace(0, 2 * pi, n)], w, C[k], s)

# ------------------------------------------------------------------ the saucer. Its middle at the origin, the ramp to -y
def ufo():
    lathe([(.02, .62), (.95, .64), (1.52, .80), (2.24, 1.10)], C['alhull2'], 64); lathe([(2.20, 1.08), (2.34, 1.14), (2.38, 1.20), (2.34, 1.26), (2.20, 1.31)], C['algrip'], 64); lathe([(2.24, 1.29), (1.86, 1.42), (1.50, 1.53), (1.14, 1.62), (1.10, 1.70), (1.02, 1.70)], C['alhull'], 64)
    lathe([(1.04 * math.cos(a), 1.68 + .92 * math.sin(a)) for a in np.linspace(0, pi / 2 - .004, 16)], C['alglass'], 48); ring((0, 0, 1.70), 1.06, .055, 'altrim', 49); lathe([(.10, 2.585), (.12, 2.62), (.05, 2.66), (.03, 2.68)], C['algrip'], 20); tube([(0, 0, 2.64), (0, 0, 3.0)], .022, C['alhull'], 8); ball((0, 0, 3.05), .085, C['alglow'], 18)
    for i in range(12): a = (i + .5) * pi / 6; ball((1.84 * math.cos(a), 1.84 * math.sin(a), 1.425), (.135, .135, .075), C['alglow'], 16)
    lathe([(.01, .575), (.62, .585), (.66, .64)], C['alglow'], 40); ring((0, 0, .635), .74, .05, 'alhull', 41)
    for i in range(8): a = i * pi / 4 + .2; ball((1.30 * math.cos(a), 1.30 * math.sin(a), .735), (.09, .09, .04), C['altrim'], 14)
def ufolegs():  # out once it has landed
    for d in (42, 138, 222, 318):
        a = math.radians(d); c, s = math.cos(a), math.sin(a); tube([(1.25 * c, 1.25 * s, .80), (1.72 * c, 1.72 * s, .10)], .060, C['alhull'], 12); tube([(1.30 * c, 1.30 * s, .72), (1.50 * c, 1.50 * s, .42)], .085, C['algrip'], 14); lathe_at((1.74 * c, 1.74 * s, 0), [(.02, -.35), (.20, -.35), (.26, .02), (.22, .08), (.08, .13), (.01, .14)], 'algrip', 24)
    A = Vector((0, -1.42, .80)); B = Vector((0, -2.95, -.02)); d = (B - A).normalized(); up = Vector((0, -d.z, d.y)); up = up if up.z > 0 else -up; w = .46; V = [tuple(p + up * k + Vector((x, 0, 0))) for p in (A, B) for k in (0, -.07) for x in (-w, w)]
    st.B.add(V, [(0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3), (4, 6, 7, 5), (0, 1, 3, 2)], C['alhull'], None, False)
    for i in range(6): p = A + (B - A) * ((i + .7) / 6.4) + up * .012; tube([tuple(p + Vector((-.36, 0, 0))), tuple(p + Vector((.36, 0, 0)))], .020, C['algrip'], 6)
    for s in (-1, 1): tube([tuple(A + up * .02 + Vector((s * w, 0, 0))), tuple(B + up * .02 + Vector((s * w, 0, 0)))], .034, C['altrim'], 8)
def lathe_at(p, prof, k, n):
    with at(T(*p)): lathe(prof, C[k], n)
def ufocamp():  # he is on holiday: a parasol, a deck chair and a suitcase that has been around
    tube([(0, 0, -.2), (0, 0, 2.18)], .032, C['wood2'], 12); n = 10
    for i in range(n):
        a, b = 2 * pi * i / n, 2 * pi * (i + 1) / n; k = 'altrim' if i % 2 else 'alsock'
        for off in (0, -.022): grid(lambda u, v: ((.02 + 1.18 * v) * math.cos(a + (b - a) * u), (.02 + 1.18 * v) * math.sin(a + (b - a) * u), 2.16 - .42 * v ** 1.6 - .05 * v * math.sin(pi * u) + off), 5, 8, C[k]) if not off else grid(lambda u, v: ((.02 + 1.18 * v) * math.cos(b + (a - b) * u), (.02 + 1.18 * v) * math.sin(b + (a - b) * u), 2.16 - .42 * v ** 1.6 - .05 * v * math.sin(pi * u) + off), 5, 8, C[k])
    ball((0, 0, 2.19), .05, C['gold'], 14)
    with at(T(.95, -.25, 0), R(16)):  # the chair looks to -y
        for s in (-1, 1): x = s * .31; tube([(x, -.62, .03), (x, .42, .92)], .024, C['wood'], 10); tube([(x * .92, .48, .03), (x * .92, -.42, .52)], .024, C['wood'], 10); tube([(x * .92, .44, .06), (x * .92, .32, .80)], .016, C['wood2'], 8)
        for y, z, w in ((-.42, .52, .30), (.42, .92, .33), (-.62, .03, .33), (.48, .03, .30)): tube([(-w, y, z), (w, y, z)], .024, C['wood'], 10)
        P = curve([(0, -.42, .54), (0, -.22, .37), (0, .02, .36), (0, .24, .58), (0, .42, .93)], 5); m = len(P)
        for j, (a, b, k) in enumerate(((-.27, -.09, 'alcloth'), (-.09, .09, 'altrim'), (.09, .27, 'alcloth'))): grid(lambda u, v: (a + (b - a) * u, *[float(np.interp(v * (m - 1), range(m), [p[q] for p in P])) for q in (1, 2)]), 4, 18, C[k], thick=(0, 0, -.014))
    with at(T(-.62, .52, 0), R(-24)):  # the suitcase
        box((0, 0, .27), (.74, .24, .50), C['algrip']); [box((s * .22, 0, .27), (.06, .255, .515), C['alhull']) for s in (-1, 1)]; tube(curve([(-.11, 0, .52), (-.09, 0, .61), (.09, 0, .61), (.11, 0, .52)], 4), .020, C['alstrap'], 8); [ball((x, -.125, z), (.075, .012, .075), C[k], 18) for x, z, k in ((-.06, .36, 'alglow'), (.08, .20, 'altrim'), (-.10, .14, 'alcloth'))]
        tube([(-.115, -.137, .345), (-.005, -.137, .375)], .010, C['alhull2'], 6)
def ufopad(): lathe([(.40, -.12), (.44, .0), (.42, .035), (.34, .045), (.01, .045)], C['alhull'], 30); lathe([(.20, .044), (.19, .056), (.01, .058)], C['alhull2'], 24)      # a step on the way to the ramp

# ------------------------------------------------------------------ the visitor: what person() does not have
PROF = curve([(.075, 0, -.030), (.135, 0, .030), (.185, 0, .110), (.240, 0, .205), (.298, 0, .320), (.318, 0, .430), (.285, 0, .535), (.200, 0, .612), (.100, 0, .645), (.004, 0, .652)], 4); FLAT = .90
def out(x, z, k=0.):
    """the point of his face at x, z, k in front of it"""
    r = float(np.interp(z, [p[2] for p in PROF], [p[0] for p in PROF])); return (x, -math.sqrt(max(1e-6, r * r - x * x)) * FLAT - k, z)
def head():
    with at(S(1, FLAT, 1)): lathe([(p[0], p[2]) for p in PROF], C['alskin'], 40)
    tube([(0, 0, -.10), (0, 0, .02)], .070, C['alskin'], 16)
    for s in (-1, 1):
        x, y, z = out(s * .132, .285); a = math.degrees(math.atan2(s * .132, .27))
        with at(T(x, y + .012, z), R(a), R(s * -20, 'Y')): ball((0, 0, 0), (.080, .036, .112), C['aleye'], 32); ball((-.026, -.030, .046), (.020, .010, .024), C['alsock'], 14); ball((.026, -.031, -.044), (.010, .007, .012), C['alsock'], 10)
        P = curve([out(s * .052, .462, .002), out(s * .110, .482, .002), out(s * .170, .468, .002)], 4); tube(P, .012, C['alskin2'], 8)      # brows
        ball(out(s * .012, .165, -.002), (.007, .006, .009), C['alskin2'], 8)
        P = curve([(s * .10, 0, .600), (s * .145, .01, .72), (s * .215, .00, .800), (s * .262, -.02, .795)], 5); tube(P, [.026 - .010 * i / (len(P) - 1) for i in range(len(P))], C['alskin'], 10); ball((s * .275, -.022, .795), (.050, .050, .050), C['alglow'], 18)
    tube(curve([out(-.074, .108, .001), out(-.036, .084, .002), out(.012, .080, .002), out(.052, .096, .002), out(.076, .122, .001)], 5), .0085, C['alstrap'], 8)      # a smile that is a little higher on one side
    for x, z, r in ((-.09, .575, .024), (.02, .600, .018), (-.02, .548, .014)): ball(out(x, z, -.006), (r, .012, r * .8), C['alskin2'], 12)
def rr(z): return float(np.interp(z, [.5, .56, .8, .98, 1.12, 1.2], [.27, .30, .25, .23, .21, .10]))
def flower(a, z, r, k, up=.006):  # flat on the shirt at that angle and height
    a = math.radians(a); d = rr(z) + up
    with at(T(d * math.cos(a), d * math.sin(a), z), R(math.degrees(a) + 90), R(8, 'X')):
        for i in range(5): q = i * 2 * pi / 5 + a * 3; ball((r * .62 * math.cos(q), 0, r * .62 * math.sin(q)), (r * .46, .007, r * .46), C[k], 9)
        ball((0, -.004, 0), (r * .28, .008, r * .28), C['alcloth' if k != 'alcloth' else 'altrim'], 8)
def torso():  # the shirt, a chain of flowers and the belt bag
    for i in range(7):
        for j, z in enumerate((.70, .845, .985)):
            a = i * 360 / 7 + j * 26 + 8 * math.sin(i * 5 + j); k = ('alsock', 'alcloth', 'alsock')[(i + j) % 3]; flower(a, z + .012 * math.sin(i * 3 + j * 2), .060, k)
    tube([(0, -rr(z) - .004, z) for z in np.linspace(.60, 1.09, 9)], .010, C['alsock'], 6); [ball((0, -rr(z) - .012, z), (.016, .010, .016), C['alcloth'], 10) for z in (.69, .80, .91, 1.02)]
    for s in (-1, 1): prism_on([(s * .005, 1.125), (s * .105, 1.170), (s * .120, 1.095), (s * .062, 1.040)][::s], 'alshirt')
    for i in range(20): a = i * 2 * pi / 20; lift = .035 * math.sin(a); ball((.186 * math.cos(a), .172 * math.sin(a) - .012, 1.150 + lift), (.040, .040, .034), C[('altrim', 'alsock', 'alcloth')[i % 3] if i < 18 else ('altrim', 'alsock')[i - 18]], 12)
    lathe([(.292, .575), (.312, .585), (.312, .635), (.292, .645)], C['algrip'], 34); ball((.05, -.335, .600), (.125, .062, .075), C['alhull2'], 24); tube(curve([(-.045, -.378, .620), (.05, -.402, .625), (.145, -.378, .620)], 4), .007, C['alhull'], 6); ball((.150, -.378, .617), .014, C['alglow'], 10)
def prism_on(P, k):
    V = [(x, -math.sqrt(max(1e-4, (rr(z) + .02) ** 2 - x * x)) - .004, z) for x, z in P]; st.B.add(V + [(a, b + .016, c) for a, b, c in V], [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], C[k], None, False)
def cap(z0, r0, z1, r1, k, n=36): a = np.linspace(-pi / 2, 0, 9); b = np.linspace(0, pi / 2, 9); lathe([(max(.003, r0 * math.cos(q)), z0 + r0 * math.sin(q)) for q in a] + [(max(.003, r1 * math.cos(q)), z1 + r1 * math.sin(q)) for q in b], C[k], n)
def shin(): cap(-.20, .066, 0, .086, 'alskin'); lathe([(.02, -.285), (.074, -.280), (.082, -.240), (.080, -.165), (.090, -.158), (.090, -.130), (.082, -.122), (.03, -.122)], C['alsock'], 26)      # bare under the shorts, then a sock
def foot():  # socks in sandals
    ball((0, -.045, -.012), (.096, .164, .066), C['alsock'], 26); ball((0, 0, 0), (.090, .090, .078), C['alsock'], 22); ball((0, -.043, -.064), (.108, .176, .028), C['alstrap'], 28)
    for y, z, w in ((-.125, .036, .092), (-.020, .064, .098)): tube(curve([(-w - .004, y, -.058), (-w * .86, y, z * .35), (0, y, z + .008), (w * .86, y, z * .35), (w + .004, y, -.058)], 5), [(.022, .010)] * 21, C['alstrap'], 10, up=(0, 0, 1))
def fore(): cap(-.150, .040, 0, .064, 'alskin')

# ------------------------------------------------------------------ what he makes
def pole(a, b, r=.021): tube([(0, a, 0), (0, b, 0)], r, C['alhull'], 14)
def net(end=.42, hang=False):  # the bag is only light: rings that get smaller, held by six threads
    r = .37; e = -1.0; pole(end, e); tube([(0, end - .13, 0), (0, end, 0)], .030, C['algrip'], 12); ball((0, end + .012, 0), .034, C['altrim'], 14); tube([(0, .075, 0), (0, -.075, 0)], .025, C['algrip'], 12); ball((0, e + .02, 0), (.062, .075, .055), C['alhull2'], 20); ball((0, e + .02, .050), (.026, .034, .018), C['alglow'], 12); cen = Vector((0, e - r - .04, 0))
    at_ = lambda t, a, rr_: tuple(cen + Vector((math.sin(a) * rr_, math.cos(a) * rr_ + (.10 * t + .46 * t * t if hang else .10 * t * t), -(.40 * t - .12 * t * t if hang else .50 * t)))); wide = lambda t: r * (1 - t ** 2.4) * .97 + .012
    tube([at_(0, a, r) for a in np.linspace(0, 2 * pi, 41)], .024, C['alhull2'], 10); tube([at_(0, a, r - .030) for a in np.linspace(0, 2 * pi, 41)], .010, C['alglow'], 8)
    for t in (.24, .48, .70, .88): tube([at_(t, a, wide(t)) for a in np.linspace(0, 2 * pi, 31)], .012, C['alglow'], 6)
    for k in range(6): a = k * pi / 3 + .3; tube([at_(t, a, wide(t)) for t in np.linspace(0, .985, 10)], .006, C['alglow'], 5)
    ball(at_(1, 0, 0), .026, C['altrim'], 12)
def rod():
    P = [(0, .34, 0), (0, -.3, 0), (0, -.9, 0), (0, -1.5, 0), (0, -2.0, -.03)]; tube(P, [.024, .022, .017, .012, .008], C['alhull'], 10); tube([(0, .36, 0), (0, .08, 0)], .033, C['algrip'], 12); tube([(0, -.06, 0), (0, -.22, 0)], .032, C['algrip'], 12); ball((0, .375, 0), .036, C['altrim'], 14)
    tube([(0, 0, -.02), (0, 0, -.14)], .014, C['alhull'], 8); ball((0, 0, -.190), .062, C['alhull2'], 24)      # the reel is a small planet, far enough out that its ring clears the fingers
    with at(T(0, 0, -.190), R(62, 'Y')): lathe([(.080, -.006), (.112, -.004), (.112, .004), (.080, .006), (.080, -.006)], C['alglow'], 34)
    tube([(.05, 0, -.190), (.098, 0, -.190), (.098, -.05, -.190)], .009, C['alhull'], 8); ball((.104, -.056, -.190), .020, C['altrim'], 12)
    for y, r in ((-.5, .024), (-.95, .019), (-1.4, .015), (-1.75, .012)):
        with at(T(0, y, 0), R(90, 'X')): lathe([(r, -.016), (r + .006, 0), (r, .016)], C['alglow'], 16)
    ball((0, -2.0, -.03), .022, C['alglow'], 12)
def shovel():
    pole(.40, -.74, .023); tube([(-.10, .43, 0), (.10, .43, 0)], .024, C['algrip'], 10); [ball((s * .10, .43, 0), .030, C['altrim'], 12) for s in (-1, 1)]; tube([(0, .075, 0), (0, -.075, 0)], .026, C['algrip'], 12); tube([(0, -.62, 0), (0, -.82, 0)], .036, C['alhull2'], 14); ball((0, -.70, .034), (.018, .030, .014), C['alglow'], 10)
    def f(u, v): w = .175 * (1 - max(0, (v - .5) / .5) ** 2 * .96) * (1 if v > .06 else .8); x = (u * 2 - 1) * w; return (x, -.78 - .40 * v, .045 * (x / .175) ** 2 + .02 * math.sin(v * pi) - .012)
    grid(f, 13, 12, C['alhull2'], thick=(0, 0, -.014)); E = [f(0, v) for v in np.linspace(.04, .985, 12)] + [f(1, v) for v in np.linspace(.985, .04, 12)]; tube([(x, y - .004, z) for x, y, z in E], .013, C['alglow'], 8)
def pick():
    pole(.34, -.70, .026); tube([(0, .35, 0), (0, .20, 0)], .033, C['algrip'], 12); tube([(0, .075, 0), (0, -.075, 0)], .029, C['algrip'], 12); ball((0, -.665, 0), (.066, .085, .066), C['alhull2'], 22)
    with at(T(0, -.665, 0)):
        for s in (-1, 1): P = curve([(0, 0, s * .03), (0, -.012, s * .16), (0, .03, s * .32), (0, .13, s * .46)], 5); m = len(P); tube(P, [(.040 * (1 - .82 * (i / (m - 1)) ** 1.3), .046 * (1 - .80 * (i / (m - 1)) ** 1.3)) for i in range(m)], C['alhull'], 12); Q = P[int(m * .62):]; q = len(Q); tube(Q, [(.040 * (1 - .82 * ((i + int(m * .62)) / (m - 1)) ** 1.3) + .004, .046 * (1 - .80 * ((i + int(m * .62)) / (m - 1)) ** 1.3) + .004) for i in range(q)], C['alglow'], 12)
        [ball((s * .062, 0, 0), (.016, .036, .036), C['alglow'], 16) for s in (-1, 1)]
def camera():  # a round one, .28 wide around the origin, the lens looks to -y
    ball((0, .005, 0), (.150, .098, .125), C['alhull'], 34)
    with at(R(90, 'X')): lathe([(.010, .070), (.092, .070), (.098, .092), (.092, .118), (.078, .122), (.072, .106), (.010, .104)], C['algrip'], 34); lathe([(.071, .107), (.045, .119), (.004, .126)], C['alglass'], 28); ring((0, 0, .121), .085, .007, 'alglow', 33)
    tube([(.075, 0, .10), (.105, 0, .175)], .007, C['alhull'], 8); ball((.108, 0, .185), .017, C['alglow'], 12); ball((-.070, -.012, .108), (.026, .026, .016), C['altrim'], 14)
def cam():
    with at(T(0, 0, -.225), R(-90)): camera()
    tube(curve([(0, .140, -.200), (0, .118, -.080), (0, .048, .0), (0, -.048, .0), (0, -.118, -.080), (0, -.140, -.200)], 4), .011, C['algrip'], 8)
def det():
    tube([(0, .34, .02), (0, .05, 0), (0, -.80, -.02), (0, -.87, -.026)], .016, C['alhull'], 12); tube([(0, .060, 0), (0, -.060, 0)], .024, C['algrip'], 12); ball((0, .14, .062), (.066, .096, .046), C['alhull2'], 22); ball((0, .125, .100), (.036, .050, .014), C['alglow'], 16); tube([(.035, .19, .09), (.075, .22, .22)], .006, C['alhull'], 8); ball((.077, .222, .232), .018, C['altrim'], 12)
    grid(lambda u, v: (.075 * math.cos(-.35 - (pi - .7) * u), .27 + .10 * v, .055 + .075 * math.sin(-.35 - (pi - .7) * u)), 13, 3, C['algrip'], thick=(0, 0, -.012))
    with at(T(0, -.87, -.03), R(-43, 'X')):  # his own saucer, only smaller
        lathe([(.01, -.034), (.075, -.030), (.170, -.004), (.176, .004), (.168, .012), (.082, .036), (.076, .040)], C['alhull'], 36); lathe([(.076 * math.cos(a), .038 + .058 * math.sin(a)) for a in np.linspace(0, pi / 2 - .01, 9)], C['alglass'], 24); [ball((.128 * math.cos(a), .128 * math.sin(a), .026), (.015, .015, .010), C['alglow'], 10) for a in np.arange(8) * pi / 4]; ring((0, 0, -.030), .100, .010, 'alglow', 31, 8)
def hover():  # to ride on: the soles stand at z = .10
    lathe([(.01, -.085), (.22, -.080), (.46, -.010), (.53, .025)], C['alhull2'], 44); lathe([(.52, .015), (.555, .040), (.52, .066)], C['algrip'], 44); lathe([(.53, .060), (.44, .088), (.02, .098)], C['alhull'], 44); ring((0, 0, -.062), .33, .026, 'alglow', 41, 10)
    for s in (-1, 1): ball((s * .15, 0, .090), (.085, .185, .014), C['algrip'], 22)
    for i in range(10): a = i * pi / 5 + pi / 10; ball((.485 * math.cos(a), .485 * math.sin(a), .074), (.030, .030, .016), C['alglow'], 12)
TOOLS = dict(anet=net, arod=rod, ashovel=shovel, apick=pick, acam=cam, adet=det)      # the order of their pictures too, IC_ALIEN in src\items.h
def icon(n):
    """stubbier, like tool_icon() in export.py"""
    def g():
        if n == 'anet': net(-.42); return
        k, turn = dict(arod=((3.4, 1, 3.4), 90), ashovel=((1.6, 1, 1.6), 0), apick=((2.0, 1, 1.2), 90), adet=((1.6, 1, 1.6), 0))[n]
        with at(R(108 if n == 'ashovel' else 0), R(turn, 'Y'), S(*k)): TOOLS[n]()
    return (camera, (-24, 6)) if n == 'acam' else (g, 'tool')
def icons(): return [icon(n) for n in TOOLS] + [(fine(hover), (0, 34)), (fine(ufo), (0, 0)), (head, (-20, 0))]
def fine(f, k=1.):
    """with all the segments that are asked for (times k). Otherwise everything gets eight at most, and a disc of a meter becomes a stop sign"""
    def g():
        old = st.seg; st.seg = lambda n: max(5, int(n * k)) if n > 12 else old(n)
        try: f()
        finally: st.seg = old
    return g
FINE = ('acam', 'adet', 'arod')
def models(): return dict(ufo=(fine(ufo, .75), .9), ufolegs=(ufolegs, .5), ufocamp=(ufocamp, .8), ufopad=(fine(ufopad), 0), hover=(fine(hover), 0), **{'h_' + n: (fine(f, .7) if n in FINE else f, .25) for n, f in TOOLS.items()}, h_anethang=(lambda: net(hang=True), .25))
