# The iron warden: a huge fat man, his head in a riveted cage, a cowl, leather straps and layered shoulder plates, a generator with a console on his back
# and a rocket launcher. tools/sprites.py runs this when it is told "warden": it replaces the soldier's poses and his body, the studio, the views and the
# packing are shared. Same axes as the soldier: y up, his feet at 0, facing -z, his right hand on +x. The launcher, the hands and the boots are multiplayer64's own.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
FIST, PALM, BOOT, RPG, HANDR, HANDL = 59, 60, 61, 39, 73, 74
COAT, HIDE, DARKHIDE, CLOTH, IRON, RUST, RIVET, BLACK, PANTS, COPPER = v3_(.150, .118, .096), v3_(.345, .215, .130), v3_(.215, .142, .094), v3_(.190, .152, .122), v3_(.245, .222, .200), v3_(.320, .195, .120), v3_(.400, .355, .290), v3_(.020, .018, .018), v3_(.118, .102, .090), v3_(.500, .285, .150)
LAMP_H = 9.0                                                    # a shine of this much: it glows by itself
S_ = 1.22                                                       # how much bigger his hands, boots and launcher are than a soldier's

def rotx(a): c, s = math.cos(a), math.sin(a); return np.array(((1, 0, 0), (0, c, -s), (0, s, c)), float)
def roty(a): c, s = math.cos(a), math.sin(a); return np.array(((c, 0, s), (0, 1, 0), (-s, 0, c)), float)
def rotz(a): c, s = math.cos(a), math.sin(a); return np.array(((c, -s, 0), (s, c, 0), (0, 0, 1)), float)
def soft(xs, ys, x, w=.05): return sum(np.interp(np.asarray(x) + d * w, xs, ys) * k for d, k in ((-1, .15), (-.5, .22), (0, .26), (.5, .22), (1, .15)))
def worn(col, Q, seed=0, k=.16): return np.asarray(col) * (1 + k * rough3(np.asarray(Q), seed))[..., None]

def strip(L, P, N, w, th, col, shine=.35):                      # a flat band through points, N: which way is out at each
    P, N = np.array(P, float), np.array(N, float); D = np.gradient(P, axis=0); R = []
    for p, n, d in zip(P, N, D): t = unit(d); n = unit(n - t * (n @ t)); s = np.cross(t, n); R.append([p + s * (w * .5 * a) + n * (th * b) for a, b in ((-1, -.4), (-1, .5), (-.8, 1), (.8, 1), (1, .5), (1, -.4))])
    R = np.array(R); R = np.concatenate([np.repeat(R[:1].mean(1, keepdims=True), 6, 1), R, np.repeat(R[-1:].mean(1, keepdims=True), 6, 1)]); L.grid(R, worn(col, R, 4), shine, True)
def block(L, c, half, col, A=None, shine=.3, e=.25, n=12):      # a box with soft edges. A: its axes, as columns
    t, a = np.meshgrid(np.linspace(0, math.pi, n), np.arange(n * 2) * math.pi / n, indexing='ij'); p = lambda q: np.sign(q) * np.abs(q) ** e
    Q = np.stack([p(np.sin(t)) * p(np.cos(a)), p(np.cos(t)), p(np.sin(t)) * p(np.sin(a))], -1) * np.asarray(half, float); Q = (Q @ A.T if A is not None else Q) + np.asarray(c, float); L.grid(Q, worn(col, Q, 2) if shine < 5 else col, shine, True)
def pipe(L, pts, rad, col, seed=0, crease=.05, shine=.15, n=26, m=34):      # a padded limb through a few points: smooth, with creases across it
    pts = np.array(pts, float); k = np.linspace(0, 1, len(pts)); t = np.linspace(0, 1, m); P = np.stack([soft(k, pts[:, i], t, .06) for i in range(3)], 1); r = soft(k, rad, t, .05); P[0], P[-1] = pts[0], pts[-1]; D = np.gradient(P, axis=0); a = np.arange(n) * 2 * math.pi / n; R = []; x = None
    for i in range(m):
        d = unit(D[i]); x = unit(np.cross((0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0), d)) if x is None else unit(x - d * (x @ d)); y = np.cross(d, x); q = r[i] * (1 + crease * (np.sin(t[i] * 46 + 2.2 * np.sin(a + seed)) * .6 + np.sin(t[i] * 27 + 3 * np.sin(a * 2 + seed * 2)) * .6)); R.append(P[i] + np.outer(np.cos(a) * q, x) + np.outer(np.sin(a) * q, y))
    R = np.array(R); f = np.sin(t[:, None] * 46 + 2.2 * np.sin(a[None] + seed)); R = np.concatenate([np.repeat(P[:1], n, 0)[None], R, np.repeat(P[-1:], n, 0)[None]]); f = np.concatenate([f[:1], f, f[-1:]]); L.grid(R, worn(col, R, seed) * (.88 + .16 * f)[..., None], shine, True)
def turned(L, H, A, t):                                          # everything in H, turned by A and moved by t, into L
    for V, T, C, S in zip(H.V, H.T, H.C, H.H): L.V.append(V @ A.T + t); L.T.append(T + L.n); L.C.append(C); L.H.append(S)
    L.n += H.n

# ---- the trunk, upright, around the hips at y .92. a: 0 in front, + toward his right
TY = [.66, .80, .95, 1.10, 1.25, 1.40, 1.54, 1.64, 1.72]; TX = [.36, .47, .535, .550, .520, .470, .420, .320, .170]; TZ = [.33, .44, .530, .565, .520, .420, .325, .250, .160]; TC = [.02, .00, -.035, -.065, -.050, -.010, .020, .030, .030]
def on(a, y, out=0.):
    rx, rz, c = soft(TY, TX, y), soft(TY, TZ, y), soft(TY, TC, y); n = unit(v3_(math.sin(a) / rx, 0, -math.cos(a) / rz)); dy = .02; slope = (soft(TY, TX, y + dy) - soft(TY, TX, y - dy)) / (2 * dy); n = unit(n - v3_(0, slope, 0)); return v3_(math.sin(a) * rx, y, c - math.cos(a) * rz) + n * out, n
def band(L, path, w, col, th=.016, out=.006, shine=.35, n=26):    # a strap over the trunk through (angle, height) points
    path = np.array(path, float); k = np.linspace(0, 1, len(path)); t = np.linspace(0, 1, n); q = [on(float(soft(k, path[:, 0], u, .08)), float(soft(k, path[:, 1], u, .08)), out) for u in t]; strip(L, [p for p, _ in q], [m for _, m in q], w, th, col, shine)
def buckle(L, a, y, w, h, out=.028, turn_=0.):
    p, n = on(a, y, out); up = unit(v3_(0, 1, 0) - n * n[1]); s = np.cross(up, n); A = np.stack([s, up, n], 1) @ rotz(turn_)
    for d, hf in (((0, h, 0), (w, .010, .009)), ((0, -h, 0), (w, .010, .009)), ((w, 0, 0), (.010, h, .009)), ((-w, 0, 0), (.010, h, .009)), ((0, 0, .002), (.007, h, .007))): block(L, p + A @ np.array(d, float), hf, RIVET, A, .85, .4, 8)
def stud(L, p, r=.013, col=RIVET): L.ball(p, (r, r, r), col, .8, 6)

def trunk():
    L = Lumps(); m, n = 90, 110; y = np.linspace(.62, 1.73, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; rx, rz, c = [soft(TY, q, y) for q in (TX, TZ, TC)]
    f = .010 * np.sin(y * 34 + 3 * np.sin(a * 2 + 1)) * np.exp(-((y - 1.42) / .16) ** 2) + .011 * np.sin(y * 40 + 2 * np.cos(a)) * np.exp(-((y - .82) / .10) ** 2) + .004 * np.sin(a * 9 + y * 7); Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - np.cos(a) * (rz + f)], -1); L.grid(Q, worn(COAT, Q, 1) * (1 + 9 * f)[..., None], .22, True)
    # the leather over the belly, laced to the sides with rivets
    u, v = np.meshgrid(np.linspace(-.92, .92, 50), np.linspace(.83, 1.36, 34)); X = np.array([[on(float(p) * (1 - .22 * ((q - 1.1) / .27) ** 2), float(q), .014)[0] for p, q in zip(r, s)] for r, s in zip(u, v)]); L.grid(X, worn(DARKHIDE, X, 6, .22) * (1 + .10 * np.sin(v * 30 + np.sin(u * 4)))[..., None], .42)
    edge = [(-.92, .86), (-.94, 1.1), (-.86, 1.34)]; edge2 = [(-e[0], e[1]) for e in edge]
    for E_ in (edge, edge2, [(-.80, .85), (0, .83), (.80, .85)], [(-.76, 1.345), (0, 1.365), (.76, 1.345)]): band(L, E_, .045, HIDE * .85, .012, .016); [stud(L, on(float(np.interp(k, np.linspace(0, 1, 3), [e[0] for e in E_])), float(np.interp(k, np.linspace(0, 1, 3), [e[1] for e in E_])), .032)[0]) for k in np.linspace(.08, .92, 6)]
    # belt, harness and the strap across, with their buckles
    band(L, [(q, .895 - .02 * math.cos(q)) for q in np.linspace(-math.pi, math.pi, 17)], .080, HIDE * .72, .022, .030, n=70); buckle(L, 0, .875, .060, .042, .062)
    for s in (-1, 1): band(L, [(s * .62, 1.665), (s * .60, 1.50), (s * .50, 1.36), (s * .42, 1.20), (s * .40, .92)], .062, HIDE, .018, .022); buckle(L, s * .52, 1.42, .038, .026, .046); band(L, [(s * 2.50, 1.665), (s * 2.55, 1.45), (s * 2.6, 1.0)], .062, HIDE, .018, .012)
    band(L, [(-1.10, 1.60), (-.55, 1.47), (.10, 1.25), (.75, 1.02), (1.25, .90)], .085, HIDE * 1.12, .020, .036, n=36); buckle(L, .22, 1.205, .050, .034, .066, -.7); [stud(L, on(q, h, .060)[0]) for q, h in ((-.72, 1.515), (-.36, 1.405), (.60, 1.075), (.95, .975))]
    for q in (.78, 1.02, -1.05): p, nn = on(q, .80, .045); A = roty(-q); block(L, p, (.062, .068, .036), DARKHIDE * 1.15, A, .3); block(L, p + v3_(0, .036, 0) + nn * .006, (.066, .026, .038), HIDE * .8, A, .3); stud(L, p + nn * .046 + v3_(0, .018, 0), .011)
    # the generator: an iron case with two coils on top, and in the middle of it the console
    B = v3_(0, 1.27, .600); block(L, B, (.275, .315, .150), IRON * .62, None, .45, .16, 18); [block(L, B + v3_(s * .235, 0, .02), (.034, .325, .152), RUST * .85, None, .4, .2) for s in (-1, 1)]; [block(L, B + v3_(0, s * .285, .02), (.285, .030, .155), RUST * .85, None, .4, .2) for s in (-1, 1)]
    [stud(L, B + v3_(x, h, .178), .015) for x in (-.235, .235) for h in (-.285, -.14, 0, .14, .285)]
    block(L, B + v3_(0, .035, .152), (.165, .150, .022), v3_(.42, .40, .33), None, .5, .18, 14); block(L, B + v3_(0, .035, .170), (.145, .130, .012), v3_(.075, .078, .080), None, .5, .18, 14)
    x = -.066; L.tube([B + v3_(x, .075, .172), B + v3_(x, .075, .196)], .062, RIVET * .8, .8, 18); L.tube([B + v3_(x, .075, .190), B + v3_(x, .075, .202)], .046, v3_(1, .6, .1), LAMP_H, 18); strip(L, [B + v3_(x - .012, .055, .206), B + v3_(x + .028, .108, .206)], [v3_(0, 0, 1)] * 2, .012, .004, BLACK, .2)      # one big dial, to the left
    for i in range(3): q = B + v3_(.030 + .038 * i, .085, .186); L.tube([q - v3_(0, .046, 0), q + v3_(0, .046, 0)], .013, COPPER * 1.2, .8, 10); [L.tube([q + v3_(0, s * .046, 0), q + v3_(0, s * .062, 0)], .017, RIVET, .8, 10) for s in (-1, 1)]      # fuses
    for i, h in enumerate((-.005, -.040, -.075)): L.ball(B + v3_(-.112, h - .010, .184), (.013, .013, .010), v3_(1, .6, .1) if i != 1 else v3_(.20, .06, .04), LAMP_H if i != 1 else .7, 8)
    block(L, B + v3_(.030, -.040, .182), (.070, .030, .008), RIVET * .6, None, .7); L.tube([B + v3_(-.005, -.040, .185), B + v3_(-.030, -.010, .230)], .010, RIVET, .8, 8); L.ball(B + v3_(-.032, -.008, .234), (.019, .019, .019), v3_(.45, .08, .05), .7, 8); L.tube([B + v3_(.070, -.040, .185), B + v3_(.110, -.110, .200), B + v3_(.060, -.200, .185), B + v3_(-.060, -.215, .175)], .013, COPPER * .6, .5, 8)      # a lever, a cable
    [block(L, B + v3_(.02, -.150 - .028 * k, .160), (.13, .008, .012), BLACK * 4, None, .3) for k in range(4)]
    for s in (-1, 1):
        q = B + v3_(s * .150, .305, .0); L.tube([q, q + v3_(0, .31, 0)], .030, v3_(.12, .11, .10), .4, 12); [L.tube([q + v3_(0, .03 + .042 * k, 0), q + v3_(0, .052 + .042 * k, 0)], .062 - .004 * k, COPPER * (.9 + .2 * (k & 1)), .7, 16) for k in range(6)]; L.ball(q + v3_(0, .335, 0), (.052, .046, .052), RIVET, .9, 10)
        L.tube([B + v3_(s * .20, -.20, .15), B + v3_(s * .32, -.24, .12), B + v3_(s * .40, -.16, -.10), on(s * 2.0, 1.02, .03)[0], on(s * 1.55, .95, .03)[0]], .021, BLACK * 4, .5, 8); L.tube([B + v3_(s * .26, .22, .0), B + v3_(s * .34, .33, -.12), v3_(s * .34, 1.665, .30), v3_(s * .27, 1.70, .15)], .019, COPPER * .55, .5, 8)
    # the cowl: thick cloth wound round his neck
    for j, (h, r, k, sd) in enumerate(((1.620, .270, .068, 1), (1.690, .235, .070, 2), (1.755, .200, .056, 3))):
        a = math.pi + np.arange(41) * 2 * math.pi / 40; L.tube([v3_(math.sin(q) * r * 1.12, h + .020 * math.sin(q * 2 + sd * 2) - .030 * math.cos(q) * (j < 2), .010 - math.cos(q) * (r + .015)) for q in a], [k * (1 + .13 * math.sin(q * 7 + sd * 3) + .08 * math.sin(q * 13 + sd)) for q in a], CLOTH * (.80 + .16 * j), .08, 12)
    q = np.linspace(0, 1, 14); strip(L, [on(-.25 + .12 * t, 1.60 - .30 * t, .075 - .03 * t)[0] for t in q], [on(-.25 + .12 * t, 1.60 - .30 * t)[1] for t in q], .15, .020, CLOTH * .9, .08)      # its loose end
    # the shoulders: three plates over each other, rimmed and riveted
    for s in (-1, 1):
        for k, (v0, v1, r) in enumerate(((1.05, 1.62, .205), (.55, 1.16, .222), (-.42, .68, .240))):
            u, v = np.meshgrid(np.linspace(-1.28, 1.28, 26), np.linspace(v0, v1, 14)); c0 = v3_(s * .405, 1.545, .015); D = np.stack([s * np.sin(v), np.cos(v) * np.cos(u * .85), np.sin(u) * (.55 + .45 * np.cos(u * .5))], -1); P = c0 + D * (r * v3_(1.0, .92, 1.05)) ; col = (HIDE * .80, DARKHIDE * 1.15, IRON * .80)[k]; L.grid(P, worn(col, P, 3 + k, .22), (.35, .35, .5)[k])
            strip(L, P[-1] , D[-1], .034, .014, RUST * 1.1 if k < 2 else RIVET * .75, .6); strip(L, P[:, 0], D[:, 0], .030, .012, RUST, .5); strip(L, P[:, -1], D[:, -1], .030, .012, RUST, .5); [stud(L, P[-2, i] + D[-2, i] * .014, .014) for i in (3, 8, 13, 18, 22)]
        p = v3_(s * .405, 1.545, .015); d = unit(v3_(s * .80, .62, 0)); A = np.stack([v3_(0, 0, 1), unit(np.cross(d, v3_(0, 0, 1))), d], 1); block(L, p + d * .232, (.058, .050, .010), RUST * 1.2, A, .5); [stud(L, p + d * .246 + A @ v3_(x, h, 0), .009) for x in (-.044, .044) for h in (-.036, .036)]
    return L

def helmet():                                                   # around the middle of his head
    L = Lumps(); L.ball((0, -.005, .0), (.138, .186, .158), v3_(.050, .042, .038), .06, 20); L.ball((0, -.18, .02), (.11, .10, .12), v3_(.045, .038, .034), .05, 12)
    for h, t_ in ((.085, .16), (.050, -.10), (-.030, .10), (-.070, -.14), (-.110, .08)): a = np.linspace(-1.5, 1.5, 21); w = math.sqrt(1 - (h / .19) ** 2); L.tube([v3_(math.sin(q) * .139 * w, h + t_ * .10 * math.sin(q), -math.cos(q) * .159 * w) for q in a], .017, v3_(.085, .070, .060), .05, 8)      # the cloth wound over his face
    for s in (-1, 1): L.ball((s * .055, .012, -.138), (.036, .023, .016), BLACK, 0, 10); L.ball((s * .055, .012, -.150), (.021, .0115, .010), v3_(1, .6, .1), LAMP_H, 8)
    RX, RY, RZ = .166, .212, .186
    def at(az, el): c = math.cos(el); j = 1 - .10 * max(0, -math.sin(el)); d = v3_(math.sin(az) * c, math.sin(el), -math.cos(az) * c); return d * v3_(RX * j, RY, RZ * j), unit(d / v3_(RX, RY, RZ))
    def bar(path, w=.031, th=.013, col=IRON): q = [at(*p) for p in path]; strip(L, [p for p, _ in q], [n for _, n in q], w, th, col, .6)
    for az in (0, .86, -.86, 1.62, -1.62, 2.4, -2.4, math.pi): bar([(az, e) for e in np.linspace(1.40, -1.02 if abs(az) < 2 else -.80, 20)], .034 if az == 0 else .030)
    for el in (.46, -.23, -.62): bar([(q, el) for q in np.linspace(-math.pi, math.pi, 45)], .030 if el != .46 else .036, .017)
    bar([(q, -.98) for q in np.linspace(-1.9, 1.9, 25)], .034, .017)
    [stud(L, at(az, el)[0] + at(az, el)[1] * .020, .0125) for az in (0, .86, -.86, 1.62, -1.62, 2.4, -2.4, math.pi) for el in (.46, -.23, -.62)]
    L.ball((0, RY * 1.0, 0), (.055, .022, .058), IRON * 1.1, .6, 10); stud(L, v3_(0, RY + .024, 0), .018)
    for s in (-1, 1):                                           # the discs at his ears
        L.tube([v3_(s * .150, -.005, .012), v3_(s * .205, -.005, .012)], .062, IRON * .75, .6, 18); L.tube([v3_(s * .200, -.005, .012), v3_(s * .216, -.005, .012)], .044, RUST, .6, 16); [stud(L, v3_(s * .208, -.005 + .052 * math.sin(q), .012 + .052 * math.cos(q)), .010) for q in np.arange(6) * math.pi / 3]; stud(L, v3_(s * .220, -.005, .012), .018)
    return L

SCENE = {}
def limb_(a, c, l1, l2, pole):                                  # the joint between a and c, and c if it can be reached
    d = c - a; l = np.linalg.norm(d); u = unit(d); l = min(l, (l1 + l2) * .999); c = a + u * l; x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); return a + u * x + unit(pole - u * (pole @ u)) * h, c
def gun_at(t, yaw=0., pitch=0., roll=0.): return (roty(yaw) @ rotx(pitch) @ rotz(roll)).T * S_, np.array(t, float)      # rows: the launcher's own axes, its muzzle toward -z
def mulg(G, p): return np.array(p, float) @ G[0] + G[1]
def boot_at(p, yaw, roll, sd): A = (roty(yaw) @ rotx(roll)).T * 1.55; A[0] *= sd; return (BOOT, np.vstack([A, p]))
def hand_at(mesh, grip, back, along, sd):                       # a hand round `grip`, its wrist toward `back`. Its wrist comes back too
    y = unit(np.array(back, float)); z = unit(np.array(along, float) - y * (np.array(along, float) @ y)); x = np.cross(y, z); w = np.array(grip, float) - (x * -.025 * sd + y * -.088) * S_; return (mesh, np.vstack([x * sd * S_, y * S_, z * S_, w])), w
SHX, SHY, UA, FA, THI, SHN = .405, 1.525, .37, .35, .47, .47

def make(anim, idx, **o): return dict(gun='warden', anim=anim, idx=idx, eyes=True, muzzle=[0, 1.6, -1], eye=[0, 1.9, -.2], fwd=[0, 0, -1], **o)
def stride(k, S, up):                                           # both ankles at quarter k of a stride: forward (-z), up, and how the boot is rolled
    r = {0: ((S, 0, .30), (-S, .05, -.55)), 1: ((0, 0, 0), (S * .1, up, -.45)), 2: ((-S, .05, -.55), (S, 0, .30)), 3: ((S * .1, up, -.45), (0, 0, 0))}[k]; return r
HOLD = dict(gun_=((.315, 1.800, -.240), 0, .02, 0), tw=.62)
POSE = [make('idle', 0, **HOLD)]
for k in range(4): r, l = stride(k, .27, .13); POSE.append(make('walk', k, legs=(r, l), drop=(.045, 0, .045, 0)[k], lean=.05, sway=(0, .055, 0, -.055)[k], **HOLD))
POSE += [make('shoot', 0, lean=-.07, **dict(HOLD, gun_=((.315, 1.830, -.170), 0, .10, 0)))]
POSE += [make('wind', 0, lean=-.16, drop=.10, nod=-.12, tw=.15, gun_=((.66, 1.05, -.10), -.35, -.30, 0), left=((-.72, 1.22, -.22), (.30, .45, .75), (0, 1, .2)), wide=.10), make('wind', 1, lean=.34, drop=.20, nod=.22, tw=.10, gun_=((.62, .98, -.05), -.18, -.15, 0), left=((-.60, 1.12, -.46), (-.1, .30, 1), (.4, 1, 0)), wide=.12)]
for k in range(4): r, l = stride(k, .43, .26); POSE.append(make('rush', k, legs=(r, l), drop=(.10, .03, .10, .03)[k], lean=.46, nod=.30, tw=(.18, 0, -.18, 0)[k], sway=(0, .03, 0, -.03)[k], gun_=((.60, 1.02, -.10 + (.10, 0, -.10, 0)[k]), 0, .10, 0), left=((-.52, 1.16, (-.72, -.60, -.42, -.60)[k]), (-.15, -.10, 1), (.3, 1, 0))))
KN = dict(kneel=True, tw=0.)
POSE += [make('stun', 0, lean=.30, nod=.42, right=((.50, .60, -.42), (.10, 1, .25), (.2, 0, 1)), left=((-.50, .60, -.42), (-.10, 1, .25), (-.2, 0, 1)), floor=True, **KN), make('stun', 1, lean=.40, nod=.15, right=((.54, .50, -.50), (.10, 1, .20), (.2, 0, 1)), left=((-.58, .74, -.40), (-.15, 1, .3), (-.2, 0, 1)), sway=-.03, floor=True, **KN)]
for k, (ln, hip, nd, back) in enumerate(((.62, .52, .5, 0), (1.02, .50, .55, .10), (1.38, .46, .30, .38), (1.52, .42, .12, .62))): POSE.append(make('die', k, lean=ln, hip=hip, nod=nd, stretch=back, flop=True, **KN))

soldier_body = body
def body(P):
    if 'made' in P: return P['made']
    if not SCENE: SCENE['trunk'], SCENE['helmet'] = trunk(), helmet()
    L = Lumps(); kn = P.get('kneel', False); hip_y = P.get('hip', .56) if kn else .92 - P.get('drop', 0); sway = P.get('sway', 0); hip = v3_(sway, hip_y, .10 if kn else 0); lean, tw = P.get('lean', 0), P.get('tw', 0); R = rotx(-lean) @ roty(-tw) @ rotz(-sway * 1.2)
    tr = lambda p: R @ (np.array(p, float) - v3_(0, .92, 0)) + hip      # from upright to where the trunk is now
    turned(L, SCENE['trunk'], R, hip - R @ v3_(0, .92, 0)); hr = rotx(-lean * .35 - P.get('nod', 0)); hc = tr((0, 1.735, 0)) + hr @ v3_(0, .190, -.030); turned(L, SCENE['helmet'], hr * 1.14, hc); parts = []
    # legs
    for sd, i in ((1, 0), (-1, 1)):
        h = hip + rotx(-min(lean, .3) if not P.get('flop') else -lean * .6) @ v3_(sd * .215, -.04, .02); st = P.get('stretch', 0)
        if kn: foot = v3_(sd * (.27 + .05 * st), .13, .60 + st * .80); knee = v3_(sd * (.30 + .04 * st), .155, .02 + st * .42); parts.append(boot_at(foot, -sd * .15, -1.35, sd)); roll = 0
        else:
            f = P['legs'][i] if 'legs' in P else (.05 * sd, 0, 0); foot = v3_(sd * (.235 + P.get('wide', 0)) + sway * .3, .116 + f[1], -f[0]); knee, foot2 = limb_(h, foot, THI, SHN, v3_(sd * .30, 0, -1)); parts.append(boot_at(foot, -sd * .20, f[2], sd))
        pipe(L, [h + v3_(0, .06, 0), h * .5 + knee * .5, knee], [.205, .190, .135], PANTS, 1 + i, .045); d = unit(foot - knee); pipe(L, [knee - d * .03, knee * .5 + foot * .5, foot + d * (.0 if not kn else -.02)], [.130, .150, .100], PANTS * .95, 3 + i, .06)
        f_ = unit(np.cross(d, v3_(1, 0, 0))); f_ = f_ if f_[2] < 0 or kn else -f_; f_ = unit(f_ - d * (f_ @ d))
        if kn: f_ = v3_(0, -1, 0)
        s_ = np.cross(d, f_); U = np.linspace(-1.15, 1.15, 13); G_ = np.array([[knee * (1 - t) + foot * t + (f_ * math.cos(u) + s_ * math.sin(u)) * r for u in U] for t, r in ((.02, .142), (.15, .168), (.45, .172), (.75, .150), (.88, .128))]); L.grid(G_, worn(DARKHIDE * 1.2, G_, 7), .4)      # a shin guard
        for t in (.24, .70): a = np.linspace(0, 2 * math.pi, 19); c = knee * (1 - t) + foot * t; e = [f_ * math.cos(q) + s_ * math.sin(q) for q in a]; strip(L, [c + q * (.170 if t < .5 else .152) for q in e], e, .040, .014, HIDE, .4)
        block(L, knee + f_ * .125, (.075, .080, .040), IRON * .8, np.stack([s_, -d, f_], 1), .5, .45)
    # the coat's skirt, hanging from the belt
    m, n = 26, 100; t = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; top = .93 - .02 * np.cos(a); len_ = .40 + .03 * np.sin(a * 6 + 1) + .03 * np.sin(a * 11); Y = top - len_ * t; w = .505 + .05 * t; fo = .032 * t * (np.sin(a * 11 + np.sin(a * 3) * 1.5)); front = np.clip(1 - np.abs((a + math.pi) % (2 * math.pi) - math.pi) / .30, 0, 1); Q = np.stack([np.sin(a) * (w + .02 + fo), Y, -.025 - np.cos(a) * (w + fo)], -1)
    ql = lean * (.55 if not P.get('flop') else 1.0); fk = P.get('stretch', 0) / .62 * t; Q[..., 0] *= 1 - .25 * fk; Q[..., 2] *= np.where(Q[..., 2] > 0, 1 - .62 * fk, 1 - .15 * fk); Q =(Q - v3_(0, .92, 0)) @ (rotx(-ql) @ roty(-tw * .6)).T + hip
    if kn: low = np.clip((.06 - Q[..., 1]), 0, 1); Q[..., 0] *= 1 + .5 * low; Q[..., 2] = hip[2] + (Q[..., 2] - hip[2]) * (1 + .5 * low); Q[..., 1] = np.maximum(Q[..., 1], .035 + .02 * np.sin(a * 11))
    for sd, i in ((1, 0), (-1, 1)):                              # pushed out by the thighs under it
        if kn: continue
        f = P['legs'][i] if 'legs' in P else (0, 0, 0); near_ = np.clip(1 - np.abs(Q[..., 0] - sd * .24) / .30, 0, 1) * t; Q[..., 2] -= f[0] * .42 * near_ * (np.sign(-np.cos(a)) == np.sign(-f[0]))
    L.grid(Q, worn(COAT * 1.05, Q, 2) * (.92 + 5 * fo)[..., None], .2, True); L.tube([Q[-1, i % n] for i in range(0, n + 1, 2)], .012, HIDE * .7, .3, 6)
    # arms
    G = None
    if 'gun_' in P: G = gun_at(*P['gun_']); parts += [(RPG, np.vstack(G)), (HANDR, np.vstack(G))]
    if 'gun_' in P and 'left' not in P: H = (G[0], mulg(G, (0, .011, -.24))); parts.append((HANDL, np.vstack(H)))
    for sd in (1, -1):
        sh = tr((sd * SHX, SHY, .015)); k = 'right' if sd > 0 else 'left'; pole = v3_(sd * .8, -1, .35)
        if P.get('flop'):
            g = tr((sd * .66, 1.42, -.22)); g[1] = max(.10, g[1] * (1 - min(1, lean / 1.4)) + .10); g[2] -= .10; part, wr = hand_at(PALM, g, v3_(-sd * .25, .5 - .45 * min(1, lean / 1.4), 1), v3_(sd, .1, .2), sd); parts.append(part); pole = v3_(sd, .5, .3)
        elif k in P: grip, back, along = P[k]; part, wr = hand_at(PALM if kn else FIST, grip, back, along, sd); parts.append(part)
        elif sd > 0: wr = mulg(G, (.016, -.050, .112))
        else: wr = mulg(H, (-.022, -.072, .085)); pole = v3_(-.5, -1, -.25)
        e, w2 = limb_(sh, wr, UA, FA, pole); P.setdefault('miss', []).append(round(float(np.linalg.norm(w2 - wr)), 3)); d = unit(wr - e)
        pipe(L, [sh, sh * .5 + e * .5, e], [.150, .140, .118], COAT * 1.08, 5 + sd, .055, .2); pipe(L, [e - d * .03, e * .5 + wr * .5, wr - d * .01], [.118, .115, .078], COAT, 8 + sd, .05, .2)
        x = unit(np.cross(d, v3_(0, 1, .1))); y = np.cross(d, x); a = np.arange(22) * 2 * math.pi / 22; B_ = np.array([[e * (1 - t) + wr * t + (x * math.cos(q) + y * math.sin(q)) * r for q in a] for t, r in ((.40, .100), (.41, .131), (.70, .121), (.985, .096), (.99, .070))]); L.grid(B_, worn(HIDE * .8, B_, 5, .2), .4, True)      # a long leather cuff
        for t, r in ((.50, .131), (.86, .110)): a = np.linspace(0, 2 * math.pi, 17); q = [x * math.cos(u) + y * math.sin(u) for u in a]; strip(L, [e * (1 - t) + wr * t + v * r for v in q], q, .032, .012, RUST * 1.1, .5)
    if P.get('floor'): parts.append((RPG, np.vstack((gun_at((0, 0, 0), 1.15, 0, 1.45)[0], v3_(.10, .10, -.72)))))      # it has slipped out of his hands
    V, N, C, H_, Q_, T, E = soldier_body(dict(parts=parts, eyes=False)); g = C.mean(1, keepdims=True); hands = np.concatenate([np.full(len(PART[m_][3]) * 3, m_ in (FIST, PALM, HANDR, HANDL, BOOT)) for m_, _ in parts]); C = np.where(hands[:, None], (g * .45 + .055) * v3_(1.18, .92, .74), C * .85); at = len(V)
    V = np.vstack([V] + L.V); T = np.vstack([T] + [t_ + at for t_ in L.T]); C = np.vstack([C] + L.C); H_ = np.concatenate([H_] + L.H); Q_ = V.copy(); E = (H_ > 5).astype(int); H_ = np.minimum(H_, 1); lo = V[:, 1] < .012; V[lo, 1] = .012 + (V[lo, 1] - .012) * .05
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    P['eye'] = [float(q) for q in hc + hr @ v3_(0, .012, -.16)]; P['fwd'] = [float(q) for q in hr @ v3_(0, 0, -1)]; P['muzzle'] = [float(q) for q in (mulg(G, (0, .03, -1.08)) if G else tr((0, 1.5, -.6)))]
    P['made'] = [V, N, C, H_, Q_, T, E]; print('BUILT', P['anim'], P['idx'], 'corners', len(V), 'arms miss by', P.get('miss')); return P['made']
