# The ones that aren't people: "torso" (a flying upper body), "centipede" (it wears a human skeleton) and "spider" (an infant's head on eight legs), after the
# pictures goochie drew them from (uploads/). tools/sprites.py runs this when it is told one of those words. Three variants of each, all on one sheet:
# the poses of the first, then the same ones of the second and the third. y up, the ground at 0 (the torso: the end of its hoses), facing -z.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
_w = open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(); exec(_w[_w.index('def rotx'):_w.index('# ---- the trunk, upright')])      # and what the iron warden is
WHO = next(w for w in ('torso', 'centipede', 'spider', 'rat', 'bigrat', 'dog', 'bones') if w in ARGS)      # the last four are in tools/rats.py, tools/dogs.py and tools/bones.py
IRON, STEEL, RIVET, BLACK, RUST, BRASS, RUBBER = v3_(.225, .222, .218), v3_(.430, .430, .420), v3_(.520, .505, .470), v3_(.018, .016, .017), v3_(.330, .190, .115), v3_(.420, .300, .150), v3_(.085, .082, .080)
G1 = lambda x, s: np.exp(-(x / s) ** 2)
def ramp(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def turn_tube(L, c, d, prof, col, shine=.5, seg=22): d = unit(np.array(d, float)); c = np.array(c, float); L.tube([c + d * a for a, _ in prof], [r for _, r in prof], col, shine, seg)
def stud(L, p, r=.008, col=RIVET): L.ball(p, (r, r, r), col, .8, 6)
def crv(P, n):                                                  # a smooth line through points
    P = np.array(P, float); P = np.vstack([P[0] * 2 - P[1], P, P[-1] * 2 - P[-2]]); t = np.linspace(0, len(P) - 3 - 1e-6, n); i = t.astype(int); f = (t - i)[:, None]; a, b, c, d = P[i], P[i + 1], P[i + 2], P[i + 3]
    return .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f ** 2 + (3 * b - a - 3 * c + d) * f ** 3)
def star(L, blobs, feat, shine=.2, m=170, n=240, k=.02):         # a lump around the origin, as far out as the furthest of a few ellipsoids. feat: what is on it: (how far out, color)
    u = np.linspace(-math.pi, math.pi, n, endpoint=False); a = (u - .5 * np.sin(u))[None]; t = np.linspace(0, math.pi, m)[:, None]; D = np.stack([np.sin(t) * np.sin(a), np.cos(t) * np.ones_like(a), -np.sin(t) * np.cos(a)], -1); S = []
    for c, R in blobs: d, q = D / np.array(R, float), np.array(c, float) / np.array(R, float); A = (d * d).sum(-1); B = d @ q; e = B * B - A * (q @ q - 1); S.append(np.where(e > 0, np.maximum((B + np.sqrt(np.maximum(e, 0))) / A, 0), 0))
    S = np.array(S); M = S.max(0); r = M + k * np.log(np.exp((S - M) / k).sum(0)); P = D * r[..., None]; d, col = feat(P, D); L.grid(P + D * d[..., None], col, shine, True)
def veins(P, s, seed=0, w=.09): q = np.sin(P[..., 0] * 11 * s + 2.1 * np.sin(P[..., 1] * 7 * s + seed)) + np.sin(P[..., 1] * 13 * s + 2.3 * np.sin(P[..., 2] * 9 * s + seed * 2) + P[..., 0] * 5 * s); return np.exp(-(q / w) ** 2)
def eyeball(L, c, r, look, iris, blood=.35):
    look = unit(np.array(look, float)); x = unit(np.cross(v3_(0, 1, 0), look)); y = np.cross(look, x); t, a = np.meshgrid(np.linspace(0, math.pi * .75, 40), np.arange(48) * 2 * math.pi / 48, indexing='ij'); Q = np.array(c, float) + r * (np.cos(t)[..., None] * look + np.sin(t)[..., None] * (np.cos(a)[..., None] * x + np.sin(a)[..., None] * y))
    w = v3_(.86, .83, .76) * (1 - blood * np.clip(np.sin(a * 9 + 3 * np.sin(t * 9)) * .5 + .1 + t * .35, 0, 1)[..., None] * v3_(.15, .8, .85)); i = np.array(iris) * (.75 + .5 * np.abs(np.sin(a * 11)))[..., None]; C = np.where((t < .62)[..., None], np.where((t > .55)[..., None], i * .35, i), w); C = np.where((t < .30)[..., None], BLACK * .4, C); L.grid(Q, C, .95, True); g = Q[0, 0] + r * (.34 * y + .24 * x) - look * r * .02; L.ball(g, (r * .13,) * 3, v3_(1, 1, 1), 1, 6)
def teeth(L, pts, up, size, col, long_=1.0, seed=0):             # a row of them along pts, growing toward up
    r = np.random.default_rng(seed); pts = np.array(pts, float); D = np.gradient(pts, axis=0); up = np.array(up, float)
    for p, d in zip(pts, D): d = unit(d); f = unit(np.cross(d, up)); h = size * long_ * r.uniform(.85, 1.15); block(L, p + up * h * .5, (size * .42, h * .62, size * .34), np.array(col) * r.uniform(.82, 1.05), np.stack([d, up, f], 1), .6, .55, 7)
def close(L):                                                    # everything as the arrays sprites.py wants
    V = np.vstack(L.V); T = np.vstack(L.T); C = np.clip(np.vstack(L.C), 0, 1); H = np.minimum(np.concatenate(L.H), 1); return V, T, C, H
def normals(V, T): fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
def make(v, anim, idx, **o): return dict(gun=WHO + str(v), v=v, anim=anim, idx=idx, eyes=False, muzzle=[0, 1, -.3], eye=[0, 1, -.2], fwd=[0, 0, -1], **o)

# ------------------------------------------------------------------ a dead head: the torso's, and as bare bone the centipede's
def skull(L, jaw, bone, seed=0, skin=0., cap=False):             # around the middle of it, .26 high. jaw: how far it hangs open. skin: some of it is still there
    nz = lambda P: rough3(P * 2.2, seed) * .5 + rough3(P * 5, seed + 3) * .35
    def feat(P, D):
        x, y, z = P[..., 0], P[..., 1], P[..., 2]; ax = np.abs(x); f = ramp(.02, .06, -z); q = np.hypot((ax - .036) / (.0225 + .003 * skin), (y + .004 + .18 * (ax - .036)) / .0195); d = f * (.0065 * G1(q - 1.35, .35) - .040 * ramp(1.12, .72, q)); n = np.hypot(ax / (.0125 - .22 * (y + .048)).clip(.003), (y + .046) / .019); d -= f * .028 * ramp(1.1, .75, n); d += f * (1 - np.clip(n, 0, 1)) * 0
        d += f * (.006 * G1(ax - .052, .016) * G1(y + .034, .010) - .010 * G1(ax - .046, .014) * G1(y + .066, .018)); d -= .008 * G1(ax - .078, .02) * G1(y - .012, .035) * ramp(.03, -.06, z); d += .0022 * veins(P, 6, seed, .10) * skin * ramp(-.02, .03, y); d += .0010 * nz(P)
        c = np.array(bone) * (1 + .16 * nz(P))[..., None]; hole = np.maximum(ramp(1.05, .86, q), ramp(1.04, .85, n)) * f; dirt = np.clip(.75 * G1(q - 1, .55) + .7 * G1(n - 1, .5), 0, 1) * f; c = c * (1 - .45 * dirt)[..., None]; c = c * (1 - .55 * G1(ax - .046, .017) * G1(y + .070, .020) * f)[..., None]; suture = veins(P * v3_(1, 1, 1), 3.2, seed + 5, .035) * ramp(.02, .06, y); c = c * (1 - .5 * suture * (1 - skin * .5))[..., None]
        if skin: rot = ramp(.15, .75, nz(P) + .5 * ramp(.0, -.07, y)); c = c * (1 - rot * .55)[..., None] + v3_(.16, .055, .045) * (rot * .5)[..., None]
        return d, c * (1 - hole)[..., None] + BLACK * .4 * hole[..., None]
    star(L, [((0, .036, .020), (.079, .088, .100)), ((0, .030, -.030), (.067, .062, .066)), ((0, -.030, -.040), (.054, .062, .058)), ((0, -.074, -.062), (.034, .024, .040)), ((.050, -.026, -.050), (.022, .014, .030)), ((-.050, -.026, -.050), (.022, .014, .030))], feat, .35 if skin else .30, k=.006)
    hinge = v3_(0, -.040, .004); R = rotx(-jaw); J = Lumps(); U = [(-.062, -.040, .006), (-.060, -.088, -.004), (-.046, -.116, -.042), (-.024, -.128, -.080), (0, -.130, -.092), (.024, -.128, -.080), (.046, -.116, -.042), (.060, -.088, -.004), (.062, -.040, .006)]; p = crv(U, 50); w = np.interp(np.linspace(0, 1, 50), [0, .15, .30, .5, .70, .85, 1], [.009, .015, .0125, .0120, .0125, .015, .009]); J.tube(p, w, np.array(bone) * .74, .30, 14, 1.25)
    row = crv([(-.036, -.106, -.034), (-.024, -.112, -.076), (0, -.113, -.090), (.024, -.112, -.076), (.036, -.106, -.034)], 13); teeth(J, row, (0, 1, -.05), .0088, v3_(.82, .76, .58), 1.35, seed); turned(L, J, R, hinge - R @ hinge)
    row = crv([(-.032, -.088, -.040), (-.022, -.092, -.086), (0, -.093, -.100), (.022, -.092, -.086), (.032, -.088, -.040)], 13); teeth(L, row, (0, -1, -.05), .0090, v3_(.84, .78, .60), 1.4, seed + 1); L.ball((0, -.084, -.030), (.040, .030, .036), BLACK, .1, 12)
    if skin:                                                     # sinews from the cheek to the jaw
        for s in (-1, 1):
            for k in range(4): a = v3_(s * (.052 - .003 * k), -.036, -.018 - .016 * k); b = v3_(s * (.056 - .006 * k), -.108, -.010 - .018 * k); b = R @ (b - hinge) + hinge; L.tube(crv([a, a * .5 + b * .5 + v3_(s * -.006, 0, 0), b], 8), [.0052, .0036, .0030, .0028, .0030, .0034, .0042, .0050], np.array(bone) * .62 + v3_(.09, .0, .0), .5, 7)

# ------------------------------------------------------------------ the flying torso
if WHO == 'torso':
    SKIN = [v3_(.560, .515, .455), v3_(.375, .360, .335), v3_(.300, .290, .275)]
    BY, BX, BZ, BC = [.36, .43, .52, .64, .78, .90, .97, 1.02, 1.07], [.046, .092, .130, .174, .212, .210, .162, .080, .060], [.046, .080, .112, .146, .162, .140, .104, .066, .056], [.020, .012, .000, -.012, -.012, .000, .010, .014, .010]
    def on(a, y, out=0.):
        rx, rz, c = soft(BY, BX, y, .03), soft(BY, BZ, y, .03), soft(BY, BC, y, .03); n = unit(v3_(math.sin(a) / rx, 0, -math.cos(a) / rz)); return v3_(math.sin(a) * rx, y, c - math.cos(a) * rz) + n * out, n
    def band(L, path, w, col, th=.010, out=.006, shine=.5, n=22): path = np.array(path, float); k = np.linspace(0, 1, len(path)); t = np.linspace(0, 1, n); q = [on(float(np.interp(u, k, path[:, 0])), float(np.interp(u, k, path[:, 1])), out) for u in t]; strip(L, [p for p, _ in q], [m for _, m in q], w, th, col, shine)
    def trunk(v):
        L = Lumps(); m, n = 150, 170; y = np.linspace(.352, 1.10, m)[:, None]; a = (np.arange(n) * 2 * math.pi / n)[None]; rx, rz, c = [soft(BY, q, y, .03) for q in (BX, BZ, BC)]; fr = np.cos(a); side = np.abs(np.sin(a))
        q_ = np.stack([np.sin(a) * rx, y * np.ones_like(a), -fr * rz], -1); ph = (y + .105 * fr - .03 * side + .010 * rough3(q_ * 1.1, 21) + .004 * np.sin(a)) / .064; rib = np.cos(ph * 2 * math.pi); band_ = ramp(.87, .74, y + .05 * fr) * ramp(.36, .44, y) * (.75 + .35 * rough3(q_ * .8, 9).clip(-1, 1)); mid_ = 1 - .85 * G1(np.arctan2(np.sin(a), fr), .20) - .5 * G1(np.arctan2(np.sin(a), -fr), .22); f = .0135 * np.abs(rib) ** .6 * np.sign(rib) * band_ * mid_; f -= .016 * G1(np.arctan2(np.sin(a), fr), .10) * ramp(.44, .60, y) * ramp(1.0, .9, y); f += .014 * G1(y - .885, .045) * G1(side * np.sign(fr + .001) - .55, .45) * (fr > 0); f -= .018 * G1(y - 1.0, .02) * (fr > 0) * side
        Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - fr * (rz + f)], -1); nz = rough3(Q * 1.4, 2) * .6 + rough3(Q * 4, 6) * .4; col = SKIN[v] * (1 + .22 * nz)[..., None] * (.62 + .42 * ramp(-1, .6, rib) * band_ + .42 * (1 - band_))[..., None]; rot = ramp(.25, .8, nz + .5 * ramp(.62, .40, y)); col = col * (1 - .5 * rot)[..., None] + v3_(.17, .05, .04) * (rot * .5)[..., None]; vn = veins(Q, 3, 1, .07) * ramp(.70, .90, y); col = col * (1 - .28 * vn)[..., None]; L.grid(Q, col, .35, True); L.ball((0, .372, .012), (.052, .02, .05), v3_(.14, .03, .025), .7, 12)
        for s in (-1, 1): L.tube(crv([(s * .016, .985, -.105), (s * .08, 1.000, -.112), (s * .165, .985, -.045)], 12), .0135, SKIN[v] * .98, .35, 10); L.tube(crv([(s * .012, .99, -.082), (s * .030, 1.05, -.045), (s * .040, 1.13, .020)], 10), .0125, SKIN[v] * .82, .4, 9)      # collarbones, the cords of the neck
        [L.tube([on(q, 1.02, -.012)[0], v3_(math.sin(q) * .042, 1.12, .012 - math.cos(q) * .042)], .010, SKIN[v] * (.60 + .1 * (i % 3)), .4, 8) for i, q in enumerate(np.linspace(0, 2 * math.pi, 10)[:-1])]; L.tube([(0, .95, .03), (0, 1.10, .02), (0, 1.19, .016)], [.052, .046, .046], SKIN[v] * .5, .35, 16)
        for s in (-1, 1):                                        # where the arms were: a steel cap, bolted on
            c0, d0 = v3_(s * .188, .905, .004), unit(v3_(s, .18, 0)); turn_tube(L, c0, d0, ((-.03, .078), (.012, .082), (.018, .074), (.030, .072), (.040, .052), (.052, .050), (.056, .020)), worn(IRON * .95, c0[None], 3)[0], .6, 26); x = unit(np.cross(d0, v3_(0, 0, 1))); [stud(L, c0 + d0 * .026 + (x * math.cos(q) + v3_(0, 0, 1) * math.sin(q)) * .063, .0075) for q in np.arange(8) * math.pi / 4]; turn_tube(L, c0 + d0 * .05, d0, ((0, .030), (.02, .030), (.022, .018)), RUST, .5, 16)
            L.tube(crv([c0 + d0 * .066, c0 + d0 * .115 + v3_(0, -.05, .02), c0 + v3_(s * .055, -.17, .045), on(s * 1.7, .66, .012)[0]], 18), .0125, RUBBER * 1.6, .6, 9)
        # the pack: a frame with two engines, their fins, and a white tank on each side
        B = v3_(0, .850, .235); block(L, B, (.105, .150, .072), IRON * .72, None, .5, .2, 14); block(L, B + v3_(0, .10, .055), (.070, .040, .034), IRON * .95, None, .5, .25); block(L, B + v3_(0, -.075, .066), (.048, .050, .022), RUST * .8, None, .5, .25); [block(L, B + v3_(0, .018 - .020 * k, .076), (.056, .005, .008), BLACK * 3, None, .3) for k in range(3)]; [L.tube([B + v3_(q, .16, .0), B + v3_(q, .195, -.02), v3_(q * .8, 1.03, .07)], .015, RUBBER * 1.5, .6, 8) for q in (-.045, .0, .045)]
        for s in (-1, 1):
            e, d = B + v3_(s * .150, .045, .000), unit(v3_(s * .10, -.62, .78)); turn_tube(L, e - d * .115, d, ((0, .020), (.012, .052), (.050, .072), (.150, .076), (.215, .066), (.225, .050), (.250, .048), (.300, .070), (.306, .062), (.262, .036)), worn(STEEL * .66, e[None], 5)[0], .6, 26); turn_tube(L, e + d * .150, d, ((0, .040), (.004, .040)), v3_(.95, .55, .22) * .55, .2, 18); [turn_tube(L, e + d * h, d, ((0, .072), (.002, .081), (.014, .081), (.016, .072)), IRON * .75, .5, 26) for h in (-.050, .030)]
            for (p0, p1, p2, p3), th in (((( .02, .09, .02), (.03, .10, .17), (.075, .315, .245), (.055, .250, .125)), .008), (((.075, .0, .04), (.080, -.03, .16), (.235, .045, .260), (.205, .075, .150)), .007)):      # fins, up and out
                q = [e + v3_(s * p[0], p[1], p[2]) for p in (p0, p1, p2, p3)]; u, w = np.meshgrid(np.linspace(0, 1, 8), np.linspace(0, 1, 8)); F = ((1 - u) * (1 - w))[..., None] * q[0] + (u * (1 - w))[..., None] * q[1] + (u * w)[..., None] * q[2] + ((1 - u) * w)[..., None] * q[3]; nn = unit(np.cross(q[1] - q[0], q[3] - q[0])); [L.grid(F + nn * o, worn(IRON * 1.05, F, 7, .3), .5) for o in (th, -th)]; L.tube([q[0], q[1], q[2], q[3], q[0]], th * 1.25, STEEL * .7, .6, 7)
            T0 = v3_(s * .262, .770, .120); turn_tube(L, T0 - v3_(0, 0, .125), (0, 0, 1), ((0, .010), (.006, .034), (.026, .053), (.055, .058), (.195, .058), (.224, .053), (.244, .034), (.250, .010)), v3_(.70, .69, .65), .75, 26); [turn_tube(L, T0 - v3_(0, 0, .125 - h), (0, 0, 1), ((0, .058), (.002, .064), (.020, .064), (.022, .058)), IRON * .7, .5, 24) for h in (.050, .178)]; block(L, T0 + v3_(-s * .045, .02, .02), (.040, .014, .050), IRON * .6, None, .5, .3)
            L.tube(crv([T0 + v3_(0, -.02, -.12), T0 + v3_(0, -.11, -.13), T0 + v3_(-s * .02, -.20, -.05), T0 + v3_(-s * .03, -.16, .06), T0 + v3_(-s * .02, -.05, .10)], 26), .0165, RUBBER * 1.9, .7, 10); L.tube(crv([T0 + v3_(s * .01, .0, .13), T0 + v3_(s * .02, -.13, .15), T0 + v3_(-s * .06, -.22, .10), on(s * 2.2, .55, .01)[0]], 24), .014, v3_(.33, .31, .28), .6, 10)
        # on the chest
        if v == 0:
            p, nn = on(.50, .800, .012); A = roty(-.62); block(L, p, (.056, .060, .010), STEEL * .85, A, .7, .2, 12); [stud(L, p + A @ v3_(x, h, 0) + nn * .010, .0085) for x in (-.042, .042) for h in (-.046, .046)]; block(L, p + nn * .010, (.024, .032, .006), BLACK * 4, A @ rotz(.5), .4, .4); L.tube(crv([p + nn * .012, p + nn * .05 + v3_(.03, .02, 0), v3_(.215, .86, -.03)], 12), .010, IRON, .6, 8)
        else:                                                    # chevrons of black iron down the ribs
            for k in range(6): h = .925 - .078 * k; w = 1.35 - .11 * k; band(L, [(-w, h + .055), (-w * .5, h + .018), (0, h - .030), (w * .5, h + .018), (w, h + .055)], .062, (IRON * .42 if v == 1 else worn(STEEL * .62, v3_(0, h, 0)[None], k)[0]), .017, .010 + .0025 * (5 - k), .75, 34); [stud(L, on(s * w * .86, h + .044, .034)[0], .0065) for s in (-1, 1)]
            L.tube([on(0, h, .036)[0] for h in np.linspace(.96, .50, 12)], .013 if v == 1 else .018, IRON * (.8 if v == 1 else 1.1), .7, 9, .6)
            if v == 2:
                for s in (-1, 1): p, nn = on(s * .62, .925, .040); A = roty(-s * .72) @ rotz(-s * .25); block(L, p, (.074, .042, .014), STEEL * .80, A, .7, .25, 12); [stud(L, p + A @ v3_(x, h, 0) + nn * .014, .007) for x in (-.056, .056) for h in (-.026, .026)]; block(L, p + nn * .012, (.030, .010, .006), v3_(.55, .10, .05), A, .4, .4)
        # what hangs out of it: hoses and what is left of its insides, in loops
        return L
    LOOPS = [(-.085, -.04, .060, .02, .330, .030, 0), (.075, -.05, -.030, .04, .395, .034, 1), (-.04, .05, .095, .03, .260, .028, 0), (-.105, .03, .00, -.06, .215, .024, 1), (.105, .02, .02, .07, .190, .021, 0), (-.02, -.07, .055, -.05, .150, .019, 1)]
    def hang(L, v, P):
        sw, bk = P.get('swing', 0), P.get('trail', 0)
        for k, (x0, z0, x1, z1, deep, r, wet) in enumerate(LOOPS):
            t = np.linspace(0, 1, 40); u = np.sin(t * math.pi) ** .62; x = x0 + (x1 - x0) * t + sw * u * deep * (1 + .2 * k); z = z0 + (z1 - z0) * t + bk * u * deep; y = .425 - deep * u; q = np.stack([x, y, z], 1); w = r * (1 + .07 * np.sin(t * 40 + k)); col = (v3_(.42, .235, .195) if wet else v3_(.33, .315, .285)) * (1 if v == 0 else .8 if v == 1 else .62); L.tube(q, w, col, .80 if wet else .6, 14)
            if not wet: [turn_tube(L, q[i], q[i + 1] - q[i], ((0, r), (.001, r * 1.18), (.010, r * 1.18), (.011, r)), IRON * .8, .6, 16) for i in (4, 34)]
        for k in range(6): c = v3_(sw * .02 * k, .37 - .032 * k, .055 + bk * .02 * k); block(L, c, (.021 - .002 * k, .012, .019 - .002 * k), v3_(.62, .57, .45), None, .3, .6, 8); L.ball(c + v3_(0, 0, .020), (.005, .008, .016), v3_(.58, .53, .42), .3, 7)      # the end of a spine
    def head(v, jaw, glow):
        L = Lumps(); skull(L, jaw if v < 2 else min(jaw, .05), SKIN[v] * 1.08, 4 + v, .9)
        for s in (-1, 1):                                        # small and sunk deep under a heavy brow, not staring
            E_ = Lumps(); eyeball(E_, (s * .0355, -.007, -.068), .0135, (s * .04, -.12, -1), (v3_(.55, .60, .62), v3_(.62, .50, .20), v3_(.75, .16, .08))[v], .75); E_.C = [q if np.min(q) > .95 else q * (.34 if v < 2 else .9) for q in E_.C]; turned(L, E_, np.eye(3), v3_(0, 0, 0))
            if v < 2: L.tube(crv([v3_(s * .010, .014, -.086), v3_(s * .030, .0215, -.092), v3_(s * .052, .017, -.080), v3_(s * .066, .000, -.058)], 14), np.interp(np.linspace(0, 1, 14), [0, .4, 1], [.0065, .0095, .0050]), SKIN[v] * .92, .3, 10)
        if glow: L.ball((0, -.092, -.052), (.030, .026 + .02 * jaw, .034), v3_(.62, 1.0, .30), .0, 12)
        for s in (-1, 1):                                        # the cans on its ears, and what runs into them
            c, d = v3_(s * .074, -.006, .018), unit(v3_(s, .02, -.10)); turn_tube(L, c, d, ((-.012, .046), (.010, .050), (.022, .058), (.040, .058), (.047, .050), (.040, .040), (.034, .040)), worn(STEEL * (.78 if v != 1 else .5), c[None], 6)[0], .7, 30); turn_tube(L, c + d * .030, d, ((0, .040), (.006, .038), (.007, .006)), BLACK * 3, .5, 26); turn_tube(L, c + d * .036, d, ((0, .024), (.004, .022), (.010, .010)), IRON * 1.1, .7, 18); x = unit(np.cross(d, v3_(0, 1, 0))); L.tube([c + d * .040 - x * .020 + v3_(0, .014, 0), c + d * .040 + x * .020 - v3_(0, .014, 0)], .0035, STEEL, .7, 6)
            [stud(L, c + d * .044 + (x * math.cos(q) + v3_(0, 1, 0) * math.sin(q)) * .053, .0042) for q in np.arange(8) * math.pi / 4]
            for k in range(3): q = crv([v3_(s * (.070 - .006 * k), -.050 - .004 * k, .000 - .016 * k), v3_(s * (.090 - .006 * k), -.098, -.006 - .020 * k), v3_(s * (.062 - .008 * k), -.150, -.010 - .014 * k), v3_(s * .035, -.176, .010)], 24); L.tube(q, .0062 + .0014 * np.sin(np.arange(24) * 2.4), (RUBBER * 2.2, v3_(.42, .40, .35), RUBBER * 1.5)[k], .6, 9)      # ribbed cables at the jaw
        L.tube([v3_(0, .036 + math.cos(q) * .094, .020 + math.sin(q) * .106) for q in np.linspace(-.15, 2.5, 26)], .0085 + .002 * np.sin(np.arange(26) * 2.6), RUBBER * 1.7, .5, 8)      # one over the crown
        L.tube([v3_(math.sin(q) * .088, .030, .020 + math.cos(q) * .112) for q in np.linspace(-1.35, 1.35, 22)], .0075, IRON * .9, .6, 8, .6)
        dome = lambda t, a, k: np.stack([np.sin(t) * np.sin(a) * .079 * k, .036 + np.cos(t) * .088 * k * np.ones_like(a), .012 - np.sin(t) * np.cos(a) * .104 * k], -1)
        if v == 1:                                               # a skullcap, screwed down
            t, a = np.meshgrid(np.linspace(0, .98, 24), np.arange(60) * 2 * math.pi / 60, indexing='ij'); Q = dome(t, a, 1.055); L.grid(Q, worn(STEEL * .72, Q * 2, 2, .3), .65, True); L.tube(np.vstack([Q[-1], Q[-1][:1]]), .0052, IRON * .8, .6, 7); [L.tube(dome(np.linspace(0, .98, 12), np.full(12, q), 1.065), .0042, IRON * .75, .6, 6) for q in (.55, -.55, 2.4, -2.4)]; [stud(L, dome(np.array(.88), np.array(q), 1.07), .0058) for q in np.arange(10) * math.pi / 5 + .3]; [block(L, dome(np.array(.93), np.array(q), 1.09), (.006, .016, .006), IRON, None, .6) for q in (.20, -.20)]
        if v == 2:                                               # a helmet with a face of steel over all of it
            def feat(P, D):
                x, y, z = P[..., 0], P[..., 1], P[..., 2]; ax = np.abs(x); f = ramp(.0, .05, -z); slit = G1(y - .000 + .10 * (ax - .03), .0085) * ramp(.072, .058, ax) * f; seam = np.maximum(np.maximum(G1(ax - .024, .0022) * ramp(.020, .035, y), G1(y - .030, .0022)), np.maximum(G1(ax - .030, .0022) * ramp(-.016, -.03, y) * f, G1(z - .012 - .25 * y, .0022))); d = -.020 * slit - .0035 * seam + .0008 * rough3(P * 2, 5) - .003 * ramp(.7, 1, np.sin(y * 260)) * ramp(-.040, -.050, y) * ramp(.026, .020, ax) * f
                return d, worn(STEEL * .80, P * 1.6, 8, .30) * (1 - .8 * seam)[..., None] * (1 - np.clip(slit * 1.6, 0, 1))[..., None] + v3_(.95, .20, .06) * (ramp(.55, .95, slit) * (ax < .050) * (ax > .018))[..., None]
            star(L, [((0, .034, .016), (.090, .098, .114)), ((0, -.030, -.044), (.068, .076, .074)), ((0, -.098, -.058), (.044, .048, .056))], feat, .7, k=.007)
            for s in (-1, 1): block(L, (s * .034, -.106, -.100), (.018, .024, .018), IRON * 1.05, roty(-s * .4), .7, .35, 10); turn_tube(L, (s * .040, -.108, -.114), (s * .35, -.12, -1), ((0, .013), (.016, .013), (.018, .009)), BLACK * 3, .4, 14); [stud(L, (s * .066, -.040 - .026 * k, -.066 + .010 * k), .0048) for k in range(3)]
            if glow: L.ball((0, -.106, -.112), (.016, .014, .012), v3_(.62, 1.0, .30), 0, 10)
            block(L, (0, .118, -.006), (.012, .012, .070), IRON * .9, rotx(.05), .6, .35, 10)
        return L
    POSE = []
    for v in range(3): POSE += [make(v, 'hover', 0, swing=.10, jaw=.16), make(v, 'hover', 1, swing=-.12, jaw=.10, nod=.06, tilt=.05), make(v, 'fly', 0, lean=.42, nod=-.30, trail=.55, swing=.04, jaw=.20), make(v, 'spit', 0, lean=-.10, nod=-.16, jaw=.30, swing=.05, glow=True), make(v, 'spit', 1, lean=.16, nod=.02, jaw=.62, swing=-.04, trail=.15, glow=True), make(v, 'die', 0, lean=-.45, nod=-.40, jaw=.50, swing=.45, trail=-.3, tilt=.25), make(v, 'die', 1, lean=-1.05, nod=-.20, jaw=.55, flat=.5, tilt=.45), make(v, 'die', 2, lean=-1.46, nod=-.10, jaw=.50, flat=1, tilt=.55)]
    MADE = {}
    def body(P):
        if 'made' in P: return P['made']
        v = P['v']; MADE.setdefault(v, trunk(v)); L = Lumps(); K = (1.0, 1.0, 1.08)[v]; piv = v3_(0, .72, 0); R = rotx(-P.get('lean', 0)) @ rotz(P.get('tilt', 0) * .5); turned(L, MADE[v], R, piv - R @ piv); H = Lumps(); hang(H, v, P); turned(L, H, R, piv - R @ piv)
        hr = R @ rotx(-P.get('nod', 0)) @ rotz(P.get('tilt', 0) * .6); hc = R @ (v3_(0, 1.255, -.010) - piv) + piv; S = 1.68; h0 = hc + hr @ v3_(0, .098, -.050); turned(L, head(v, P['jaw'], P.get('glow')), hr * S, h0)
        for s in (-1, 1):                                        # a thick hose from each can down into the chest
            a_, b_ = h0 + hr @ (v3_(s * .098, -.045, .030) * S), R @ (on(s * .80, .935, .004)[0] - piv) + piv; L.tube(crv([a_, a_ + v3_(s * .035, -.10, .02), a_ * .35 + b_ * .65 + R @ v3_(s * .055, .06, -.03), b_ + R @ v3_(s * .005, .03, -.03), b_], 26), .0205, v3_(.40, .385, .35) * (1, .75, .6)[v], .65, 13); turn_tube(L, b_, R @ v3_(s * .3, .5, -.8), ((-.01, .030), (.014, .030), (.018, .022)), IRON * 1.1, .6, 16)
        V, T, C, H_ = close(L); fl = P.get('flat', 0)
        if P['anim'] == 'die': V[:, 1] -= np.percentile(V[:, 1], 3) if fl else 0; g = .012 + .012 * (rough3(V * .4) + 1); V[:, 1] = np.where((V[:, 1] < g) & (fl > 0), g + (V[:, 1] - g) * .06, V[:, 1])
        V = V * K; e = h0 + hr @ v3_(0, .0, -.16); mz = h0 + hr @ v3_(0, -.17, -.20); drop = 0
        P['eye'] = [float(q) * K for q in (e if not fl else v3_(e[0], .15, e[2]))]; P['muzzle'] = [float(q) * K for q in mz]; P['fwd'] = [float(q) for q in hr @ v3_(0, 0, -1)]; P['made'] = [V, normals(V, T), C, H_, V.copy(), T, np.zeros(len(T), int)]; print('BUILT', P['gun'], P['anim'], P['idx'], 'corners', len(V), 'from', round(float(V[:, 1].min()), 2), 'to', round(float(V[:, 1].max()), 2), flush=True); return P['made']

# ------------------------------------------------------------------ the centipede
if WHO == 'centipede':
    SHELL, LEG, TIP, BONE = [v3_(.350, .048, .036), v3_(.115, .066, .052), v3_(.255, .205, .060)], [v3_(.430, .100, .062), v3_(.500, .200, .042), v3_(.360, .300, .115)], [v3_(.24, .03, .03), v3_(.30, .07, .03), v3_(.10, .07, .03)], [v3_(.800, .765, .670), v3_(.600, .500, .330), v3_(.235, .205, .175)]
    NSEG = 27
    def line(P):                                                 # where it runs: up over the skull, down behind it and through the ribs, then along the ground. And which way its back is, at each point
        k, up, ln = P.get('k', 0), P.get('up', 0), P.get('ln', 0); wv = lambda z: .30 * math.sin(z * 2.9 - k * math.pi / 2 + .6) * min(1, max(0, (z - .30) / .5))
        p = [(0, 1.672 + up, -.222 - ln), (0, 1.742 + up, -.120 - ln), (0, 1.718 + up, .040 - ln), (0, 1.560 + up, .112 - ln * .9), (0, 1.390 + up, .055 - ln * .7), (0, 1.225 + up, .010 - ln * .5), (.0, 1.020 + up * .8, .020 - ln * .3), (.02, .780 + up * .5, .110), (.03, .500 + up * .2, .235), (.5 * wv(.45), .235, .440), (wv(.72), .105, .720)]
        b = [(0, 1, -.1), (0, 1, .25), (0, .55, 1), (0, .0, 1), (0, .05, 1), (0, .1, 1), (0, .1, 1), (0, .35, 1), (0, .6, .8), (0, 1, .6), (0, 1, .1)]
        for z in (1.02, 1.32, 1.62, 1.92, 2.20, 2.44): p.append((wv(z), .095 - .02 * (z - 1), z)); b.append((0, 1, 0))
        n = 400; C, B = crv(p, n), crv(b, n); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]); return C, B, s
    def bones(v, P):                                             # its armor: skull, rib cage, shoulders and arms. Nobody is left in it
        L = Lumps(); b, up, ln = BONE[v], P.get('up', 0), P.get('ln', 0); w = lambda q, s=0: worn(b, np.array(q, float) * 1.7, s, .20); o = lambda y: v3_(0, up, -ln * float(np.interp(y, [1.0, 1.4, 1.6], [.30, .72, 1])))
        X, Z = [.078, .118, .146, .163, .172, .174, .170, .160, .146, .128], [.062, .092, .112, .124, .130, .132, .130, .124, .114, .100]
        for i in range(10):
            y = 1.375 - .040 * i; off = o(y)
            for s in (-1, 1):
                if (v == 1 and s > 0 and i == 6) or (v == 2 and ((s < 0 and i in (3, 8)) or (s > 0 and i == 5))): end = .52      # a broken one
                else: end = 1.0 if i < 7 else .90 - .17 * (i - 7)
                t = np.linspace(.03, end, 26); a = t * math.pi * .94; q = np.stack([s * np.sin(a) * X[i] + s * .014 * t, y + .022 - .085 * t - .012 * np.sin(a) + (0 if i < 7 else .02 * t), .022 + np.cos(a) * Z[i]], 1) + off; r = .0088 - .0022 * np.abs(t - .5); L.tube(q, r, w(q[12], i), .45, 9, .75)
                if 6 <= i < 9 and end > .5: e = q[-1]; L.tube(crv([e, e * .5 + (v3_(s * .020, 1.115, -.124) + off) * .5 + v3_(s * .02, -.012, 0), v3_(s * .012, 1.125, -.122) + off], 8), .0066, w(e, i) * .82, .4, 8)
        off = o(1.25); block(L, v3_(0, 1.325, -.098) + off, (.026, .034, .009), w((0, 1.3, 0)), rotx(-.22), .4, .5, 10); block(L, v3_(0, 1.215, -.118) + off, (.018, .090, .008), w((0, 1.2, 0)), rotx(-.10), .4, .5, 10); L.ball(v3_(0, 1.112, -.122) + off, (.010, .022, .006), w((0, 1.1, 0)) * .85, .4, 8)
        for i in range(12): y = 1.40 - .038 * i; c = v3_(0, y, .082 + .016 * math.sin(i * .28)) + o(y); block(L, c, (.017, .014, .015), w(c, i), None, .35, .6, 7); L.ball(c + v3_(0, -.006, .021), (.005, .008, .015), w(c, i + 3), .35, 6)
        off = o(1.4)
        for s in (-1, 1):
            sh = v3_(s * .196, 1.372, .012) + off; L.tube(crv([v3_(s * .022, 1.352, -.092) + off, v3_(s * .085, 1.375, -.082) + off, v3_(s * .145, 1.385, -.030) + off, sh + v3_(0, .022, .0)], 16), .0098 + .002 * np.abs(np.linspace(-1, 1, 16)), w(sh), .45, 10)
            u, k = np.meshgrid(np.linspace(0, 1, 10), np.linspace(0, 1, 12)); sc = np.stack([s * (.165 - .115 * u - .030 * k * (1 - u)), 1.392 - .175 * k * (1 - .25 * u) - .02 * u, .105 + .022 * u - .012 * np.sin(u * 3) + .012 * np.sin(k * 3)], -1) + off; sc[..., 0] = np.where(k > .02, s * (np.abs(sc[..., 0]) * (1 - .35 * k) + .030 * k), sc[..., 0]); L.grid(sc, worn(b, sc, 3, .2), .35); L.grid(sc + v3_(0, 0, -.006), b * .7, .3); L.tube(np.vstack([sc[0], sc[:, -1], sc[::-1, 0]])[::2], .0058, w(sh), .4, 7)
            L.ball(sh, (.025, .024, .024), w(sh), .45, 12); arm(L, b, w, s, sh, P.get('arms', ARMS[v])[0 if s > 0 else 1], P)
        H = Lumps(); skull(H, P.get('jaw', .12), b, 11 + v * 3)
        if v == 2: H.ball((.040, .078, -.020), (.022, .012, .026), BLACK, .1, 9)      # a hole knocked into it
        R = rotx(-P.get('nod', .10)) @ roty(P.get('look', .12)); c = v3_(0, 1.545, -.050) + o(1.6); turned(L, H, R * 1.22, c); P['skull'] = c; return L
    ARMS = [((.20, -.90, -.27, -.84, .27, -.47), (.10, -1, .06, .04, -.92, -.22)), ((.18, -.95, .10, -.10, -.55, -.85), None), ((.25, -.8, -.35, -.1, .15, -1), (.20, -.85, -.30, .1, .05, -1))]      # which way the upper and the lower arm go: right, left (mirrored). One across the ribs, the other hanging
    def arm(L, b, w, s, sh, how, P):
        if how is None: L.tube([sh, sh + v3_(s * .02, -.07, .0), sh + v3_(s * .024, -.085, .004)], [.013, .010, .004], w(sh), .4, 8); return
        sw = P.get('sw', 0) * s; u, f = unit(v3_(s * how[0], how[1], how[2] + sw * .25)), unit(v3_(s * how[3], how[4], how[5] + sw * .35)); el = sh + u * .285; wr = el + f * .235; L.tube(crv([sh, sh * .5 + el * .5 + v3_(s * .006, 0, 0), el], 14), np.interp(np.linspace(0, 1, 14), [0, .12, .5, .88, 1], [.018, .0125, .0105, .013, .016]), w(el), .45, 11); L.ball(el, (.021, .018, .018), w(el, 2), .45, 10); x = unit(np.cross(f, v3_(0, .3, 1) if abs(f[2]) < .8 else v3_(0, 1, 0)))
        for q, r in ((.0095, .0082), (-.0095, .0072)): L.tube(crv([el + x * q, (el + wr) * .5 + x * q * 1.5, wr + x * q * .9], 12), np.interp(np.linspace(0, 1, 12), [0, .15, .5, .85, 1], [r * 1.5, r, r * .85, r, r * 1.4]), w(wr), .45, 9)
        n = np.cross(f, x)                                       # five fingers of bone, a little bent
        for k in range(5):
            th = k == 0; sp = (.62 if th else (.20, .06, -.08, -.22)[k - 1]); base = wr + f * .012 + x * (.017 if th else (.012, .004, -.005, -.013)[k - 1]); d = unit(f + x * sp); lens = (.030, .026, .020) if th else ((.052, .030, .020), (.054, .034, .022), (.052, .031, .020), (.048, .024, .016))[k - 1]; p = base
            for j, l in enumerate(lens): e = p + d * l; L.tube([p, p * .85 + e * .15, p * .15 + e * .85, e], [.0052, .0036, .0034, .0048], w(e, k), .45, 7); p = e; d = unit(d + n * s * -.30 + f * .05)
    def worm(v, P):
        L = Lumps(); C, B, s = line(P); N = NSEG; at = np.linspace(.100 / s[-1], 1, N + 1) * s[-1]; fr = []; wd = lambda k: float(np.interp(k, [0, .08, .20, .32, .45, .62, .85, 1], [.080, .082, .080, .098, .138, .148, .104, .046])) * (1, 1.08, .94)[v]; cl = SHELL[v]; ph = P.get('k', 0) * math.pi / 2
        def frame(q): i = int(np.clip(np.searchsorted(s, q), 1, len(s) - 2)); t = unit(C[i + 1] - C[i - 1]); d = unit(B[i] - t * (B[i] @ t)); return C[i], t, d, np.cross(d, t)
        pts = np.array([frame(q)[0] for q in np.linspace(at[0], s[-1], 90)]); L.tube(pts, [wd(k) * .42 for k in np.linspace(0, 1, 90)], cl * .42, .5, 14)
        for i in range(N):
            k = i / (N - 1); c, t, d, x = frame((at[i] + at[i + 1]) * .5); w = wd(k); ln = (at[i + 1] - at[i]) * .5; A = np.stack([x, d, t], 1); T = rotx(.10)
            n = 13; u, a = np.meshgrid(np.linspace(0, math.pi, n), np.arange(n * 2) * math.pi / n, indexing='ij'); pw = lambda q, e: np.sign(q) * np.abs(q) ** e; Q0 = np.stack([pw(np.sin(u), .55) * pw(np.cos(a), .8) * w, pw(np.sin(u), .55) * pw(np.sin(a), .75) * w * .50, pw(np.cos(u), .55) * ln * 1.28], -1); edge = np.abs(Q0[..., 2]) / (ln * 1.28); up_ = Q0[..., 1] / (w * .5); Q0[..., 1] += .10 * w * (Q0[..., 2] / ln) * -.5
            col = cl * (1.08 - .62 * edge ** 5 + .22 * up_ - .32 * (up_ < -.25))[..., None]; col = col + v3_(.20, .12, .08) * (G1(Q0[..., 0] / w, .30) * np.clip(up_, 0, 1) * (1 - edge) * .55)[..., None]; col = col * (1 + .14 * rough3((Q0 + c) * 1.3, i))[..., None]
            bel = ramp(-.12, -.42, up_); col = col * (1 - bel)[..., None] + (LEG[v] * .75 + cl * .55 + .03) * ((1.12 - .92 * edge ** 3) * (.62 + .62 * G1(Q0[..., 0] / w, .38)) * (1 + .10 * rough3((Q0 + c) * 1.3, i)) * bel)[..., None]      # the plates of its belly are paler: that's the side you see when it comes for you
            if v == 1: col = col + v3_(.42, .16, .02) * (ramp(.80, .97, edge) * (up_ > -.2) * .55)[..., None]
            if v == 2: col = col * (1 - .70 * G1(Q0[..., 0] / w, .16) * (up_ > 0))[..., None]
            L.grid(Q0 @ A.T + c + d * w * .06, col, .82, True)
            hi = c[1] > .42                                      # its legs: feet on the ground back there, hooks around the bones up here
            for sd in (-1, 1):
                wv = math.sin(i * 1.05 - ph * 1.0 + (0 if sd > 0 else 2.2)); sz = (.55 + .45 * math.sin(math.pi * min(1, k * 1.15 + .12))) * (1.22 if v != 1 else 1.36); b0 = c + x * sd * w * .80 - d * w * .12
                if not hi: k1 = b0 + x * sd * .085 * sz + d * .050 * sz + t * wv * .025; k2 = b0 + x * sd * .155 * sz + t * (wv * .055 - .010) - d * .012; f = v3_(*(b0 + x * sd * .185 * sz + t * wv * .085)); f[1] = .006 + max(0, math.cos(i * 1.05 - ph + (0 if sd > 0 else 2.2))) * .030
                else: fw = -d; k1 = b0 + x * sd * .070 * sz + fw * .010 + t * wv * .012; k2 = b0 + x * sd * .100 * sz + fw * .085 * sz + t * (.018 + wv * .014); f = b0 + x * sd * .055 * sz + fw * .165 * sz + t * (.034 + wv * .02)
                q = crv([b0, k1, k2, f], 16); r = np.interp(np.linspace(0, 1, 16), [0, .28, .36, .62, .70, 1], [.0150, .0115, .0135, .0085, .0100, .0016]) * (.75 + .4 * sz); cc = np.repeat((LEG[v] * (1 + .1 * wv))[None], 16, 0); cc[12:] = TIP[v]; g = np.linspace(0, 1, 16); cc = cc * (1 - .35 * (G1(g - .33, .05) + G1(g - .67, .05)))[:, None]; tube2(L, q, r, cc, .75)
        # its head on top of the skull: flat and round, with fangs under it and two long feelers
        c, t, d, x = frame(.072); fw = -t; A = np.stack([x, d, t], 1); hc = c + fw * .020 + d * .012; block(L, hc, (.092, .046, .090), worn(np.array(cl) * 1.18, hc[None], 1)[0], A, .9, .8, 18); block(L, hc + fw * .030 + d * .012, (.050, .026, .044), cl * 1.38, A, .9, .85, 14); [L.ball(hc + x * sd * .058 + fw * .042 + d * .018, (.011, .011, .011), BLACK * 2, 1, 8) for sd in (-1, 1)]; an = P.get('an', 0)
        for sd in (-1, 1):
            j = P.get('bite', 0); L_ = crv([hc + x * sd * .060 - d * .020, hc + x * sd * (.098 + .03 * j) + fw * .050 - d * .034, hc + x * sd * (.070 + .05 * j) + fw * .108 - d * .044, hc + x * sd * (.012 + .05 * j) + fw * .132 - d * .050], 16); tube2(L, L_, np.linspace(.0200, .0020, 16), np.vstack([np.repeat((cl * 1.1)[None], 11, 0), np.repeat(TIP[v][None], 5, 0)]), .9)
            a_ = crv([hc + x * sd * .034 + fw * .072 + d * .010, hc + x * sd * (.090 + .02 * an) + fw * .165 + d * .060, hc + x * sd * (.170 + .05 * an) + fw * (.265 + .02 * sd * an) + d * -.020, hc + x * sd * (.205 + .08 * an) + fw * .330 - d * .180], 34); tube2(L, a_, np.linspace(.0085, .0020, 34) * (1 + .22 * np.sin(np.arange(34) * 2.1)), np.repeat((LEG[v])[None], 34, 0), .7)
            e, t2, d2, x2 = frame(s[-1] * .995); a_ = crv([e + x2 * sd * .015, e + t2 * .10 + x2 * sd * .06 + d2 * .02, e + t2 * .24 + x2 * sd * .12 - d2 * .015, e + t2 * .36 + x2 * sd * .11 - d2 * .030], 20); tube2(L, a_, np.linspace(.0115, .0015, 20), np.repeat((LEG[v])[None], 20, 0), .7)
        P['mz'] = hc + fw * .13; P['hc'] = hc; return L
    def tube2(L, pts, r, cols, shine, seg=8):                    # like Lumps.tube, with a color for every point along it
        p = np.array(pts, float); d = np.gradient(p, axis=0); R = []; x = None
        for q, k, e in zip(p, r, d): e = unit(e); x = unit(np.cross(v3_(.1, 1, .2), e)) if x is None else unit(x - e * (x @ e)); y = np.cross(e, x); a = np.arange(seg) * 2 * math.pi / seg; R.append(q + k * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y))
        R = np.array([np.repeat(p[:1], seg, 0)] + R + [np.repeat(p[-1:], seg, 0)]); cc = np.vstack([cols[:1], cols, cols[-1:]]); L.grid(R, np.repeat(cc[:, None], seg, 1), shine, True)
    POSE = []
    for v in range(3):
        POSE += [make(v, 'slither', k, k=k, sw=(0, 1, 0, -1)[k], look=(.12, .02, -.06, .02)[k], nod=.10 + .03 * (k % 2), an=(0, .6, 1, .4)[k], jaw=.10) for k in range(4)]
        POSE += [make(v, 'spit', 0, k=1, up=.10, ln=-.16, nod=-.16, jaw=.30, bite=.5, sw=1.6), make(v, 'spit', 1, k=2, up=-.06, ln=.20, nod=.22, jaw=.55, bite=1, sw=-2.2)]
        POSE += [make(v, 'die', 0, k=2, up=-.06, ln=-.10, nod=-.30, jaw=.45, fall=.42, bite=1, sw=2), make(v, 'die', 1, k=2.5, up=-.10, ln=0, nod=.10, jaw=.45, fall=1.05, bite=1, sw=1), make(v, 'die', 2, k=3, up=-.12, ln=0, nod=.25, jaw=.45, fall=1.56, bite=1, sw=0)]
    def body(P):
        if 'made' in P: return P['made']
        v = P['v']; K = (1.0, 1.10, .96)[v]; L = Lumps(); A, B = bones(v, P), worm(v, P); turned(L, A, np.eye(3), v3_(0, 0, 0)); turned(L, B, np.eye(3), v3_(0, 0, 0)); V, T, C, H = close(L); e = P['skull'] + v3_(0, .0, -.12); mz = P['mz']; hd = P['hc']
        if 'fall' in P:                                          # the upright part goes over sideways and comes to lie next to the rest
            sg = 1 if v != 1 else -1
            def fell(q):
                q = np.array(q, float).reshape(-1, 3); y = q[:, 1]; k = ramp(.12, .62, y) * ramp(1.35, .55, q[:, 2]); a = P['fall'] * k; py, px = .16, 0; r0 = y - py; out = q.copy(); mx = r0 * np.sin(a) * sg + (q[:, 0] - px) * np.cos(a); my = r0 * np.cos(a) - (q[:, 0] - px) * np.sin(a) * sg; out[:, 0] = np.where(k > 0, mx + px, q[:, 0]); out[:, 1] = np.where(k > 0, my + py, y); g = .010 + .02 * np.abs(q[:, 2] % .1); out[:, 1] = np.where(out[:, 1] < g, g + (out[:, 1] - g) * .10, out[:, 1]); return out
            V = fell(V); e, mz, hd = fell(e)[0], fell(mz)[0], fell(hd)[0]
        V = V * K; P['eye'] = [float(q) * K for q in e]; P['muzzle'] = [float(q) * K for q in mz]; P['made'] = [V, normals(V, T), C, H, V.copy(), T, np.zeros(len(T), int)]; print('BUILT', P['gun'], P['anim'], P['idx'], 'corners', len(V), 'high', round(float(V[:, 1].max()), 2), 'long', round(float(np.ptp(V[:, 2])), 2), flush=True); return P['made']

# ------------------------------------------------------------------ the spider
if WHO == 'spider':
    SKIN = [v3_(.830, .755, .690), v3_(.555, .570, .580), v3_(.600, .400, .340)]; BRUISE = [v3_(.34, .20, .22), v3_(.17, .16, .24), v3_(.30, .06, .05)]; LEGC = [v3_(.052, .044, .042), v3_(.040, .044, .054), v3_(.120, .045, .032)]; IRIS = [v3_(.32, .44, .52), v3_(.62, .60, .30), v3_(.60, .16, .08)]
    def head(v, o):                                              # an infant's, 1 high: two empty sockets and one eye in the forehead. o: how far its mouth is open
        L = Lumps(); EY = .150
        def lids(x): e = np.clip(1 - (x / .118) ** 2, 0, 1); return .070 * e ** .62, .052 * e ** .75      # how far the third eye is open, up and down
        def feat(P, D):
            x, y, z = P[..., 0], P[..., 1], P[..., 2]; ax = np.abs(x); f = ramp(.06, .20, -z); d = np.zeros(x.shape); nz = rough3(P * .55, v) * .6 + rough3(P * 1.6, v + 4) * .4; c = SKIN[v] * (1 + .055 * nz)[..., None]; br = np.zeros(x.shape); dark_ = np.zeros(x.shape)
            q = np.hypot((ax - .168) / .078, (y + .045 + .10 * (ax - .168)) / .062); d += f * (.020 * G1(q - 1.28, .26) + .010 * G1(q - 1.85, .22) * (y < -.05) - .17 * ramp(1.05, .62, q)); br += .95 * G1(q - 1.0, .55) + .35 * G1(q - 1.7, .5); dark_ = np.maximum(dark_, ramp(1.02, .84, q) * f)
            u, w = lids(x); h = y - EY; q = np.where(h > 0, h / np.maximum(u, .006), -h / np.maximum(w, .006)); q = np.where(ax > .110, np.maximum(1 + np.hypot((ax - .110).clip(0), h) / .03, 0), q); d += f * (.028 * G1(q - 1.18, .22) * (q > .8) - .075 * ramp(1.02, .80, q)); br += .75 * G1(q - 1.05, .45) * ramp(.19, .10, ax) + .42 * G1(h + .095, .022) * ramp(.13, .06, ax); d -= f * .010 * (G1(h + .083, .009) * ramp(.13, .07, ax) + G1(h - .098 + .9 * x * x, .010) * ramp(.14, .08, ax)); dark_ = np.maximum(dark_, ramp(1.0, .86, q) * f * (ax < .118) * .92)
            d += f * (.072 * G1(x, .046) * G1(y + .200, .044) + .026 * G1(ax - .048, .022) * G1(y + .212, .024) + .016 * G1(x, .036) * G1(y + .10, .07)); no = np.hypot((ax - .024) / .015, (y + .236) / .011); dark_ = np.maximum(dark_, ramp(1.15, .6, no) * f * .9); br += .35 * G1(ax - .058, .02) * G1(y + .225, .03)
            if o < .3:
                ym = -.318 - 1.15 * x ** 2 + .010 * G1(x, .020); g = y - ym; wide_ = ramp(.120, .085, ax); d += f * wide_ * (.024 * G1(g - .024, .016) + .030 * G1(g + .026, .020) * ramp(.09, .05, ax) - .026 * G1(g, .0085)) - f * .012 * G1(ax - .112, .018) * G1(y + .335, .02) - f * .016 * G1(y + .385, .018) * G1(x, .07); dark_ = np.maximum(dark_, G1(g, .0075) * wide_ * f); lip = (G1(g - .020, .017) + G1(g + .022, .022)) * wide_ * f; c = c * (1 - .30 * np.clip(lip, 0, 1)[..., None] * v3_(.25, 1, .9)); br += .55 * G1(ax - .115, .02) * G1(y + .335, .025)
            else:
                cy, rx, ry = -.335 - .02 * o, .098 + .012 * o, .035 + .105 * o; q = np.hypot(x / rx, (y - cy) / ry); d += f * (.024 * G1(q - 1.16, .20) - .20 * ramp(1.03, .66, q)); hole = ramp(1.02, .88, q) * f; dark_ = np.maximum(dark_, hole); c = c * (1 - .42 * G1(q - 1.12, .16)[..., None] * f[..., None] * v3_(.25, 1, .9)); br += .4 * G1(q - 1.4, .3); d += -f * .012 * G1(ax - .150, .018) * G1(y + .25, .06)
            br = br * f; c = c * (.74 - .10 * ramp(.1, .5, z) + .16 * nz)[..., None]
            br += .30 * G1(y + .30, .12) * ramp(.18, .34, ax) + .35 * ramp(-.36, -.50, y) + .28 * ramp(.30, .44, ax) * ramp(.12, -.10, y)      # it gets darker toward the ears and under the chin
            if v == 1: vn = veins(P, .75, 2, .075) * ramp(-.05, .20, y); d += .006 * vn; c = c * (1 - .42 * vn[..., None] * v3_(1, .75, .35))
            if v == 2: vn = veins(P, .60, 5, .055); raw = ramp(.10, .55, nz + .35 * np.sin(x * 5 + y * 7)); d -= .010 * vn + .007 * raw; c = c * (1 - .50 * raw[..., None] * v3_(.25, 1, 1)); c = c * (1 - .78 * vn[..., None] * v3_(.45, 1, 1))
            br = np.clip(br, 0, 1)[..., None] * .80; c = c * (1 - br) + BRUISE[v] * br; return d, c * (1 - dark_)[..., None] + BLACK * .35 * dark_[..., None]
        star(L, [((0, .105, .055), (.455, .435, .520)), ((0, -.120, -.110), (.360, .360, .350)), ((.175, -.215, -.230), (.165, .150, .170)), ((-.175, -.215, -.230), (.165, .150, .170)), ((0, -.405 - .03 * o, -.300), (.125, .085, .125))], feat, .30, 230, 330, .022)
        eyeball(L, (0, EY + .004, -.375), .112, (.0, -.10, -1), IRIS[v], .5 if v else .3)
        if o >= .3:
            for row, up in ((-.335 + .015 * o + .085 * o, -1), (-.365 - .115 * o, 1)): t = np.linspace(-.062, .062, 7); teeth(L, np.stack([t, row - up * 6 * -t ** 2 * .9, -.392 + 4.5 * t ** 2 + (.03 if up > 0 else 0)], 1), (0, up, 0), .020, v3_(.86, .80, .66), 1.25 + .5 * (v == 2), v)
            L.ball((0, -.375 - .03 * o, -.300), (.055, .030, .080), v3_(.42, .12, .11), .8, 12)
        for s in (-1, 1):                                        # ears
            e = v3_(s * .438, -.045, .035); ring = [e + v3_(s * (.020 + .042 * math.sin(max(0, t) * 1.0)), .098 * math.cos(q) * (1 if q < 1.6 else 1.15), .062 * math.sin(q) + .012) for t, q in ((k / 21 * 3.1, k / 21 * 4.1 - .5) for k in range(22))]; L.tube(crv(ring, 40), np.interp(np.linspace(0, 1, 40), [0, .1, .6, 1], [.010, .022, .020, .026]), SKIN[v] * .90, .3, 12); L.ball(e + v3_(s * .010, -.008, .018), (.030, .080, .050), SKIN[v] * .55, .3, 14); L.tube(crv([e + v3_(s * .034, .055, .010), e + v3_(s * .050, .010, .035), e + v3_(s * .040, -.050, .012)], 10), .012, SKIN[v] * .78, .3, 9)
        if v == 2:                                               # somebody sewed it up once, over the top
            p = [v3_(.10 + .10 * math.sin(q * 2), .105 + math.cos(q) * .440, .055 - math.sin(q) * .525) for q in np.linspace(-.9, .62, 15)]; L.tube(crv(p, 40), .0075, v3_(.16, .03, .03), .5, 7)
            for a, b in zip(p[1:-1], p[2:]): d = unit(b - a); n = unit(a - v3_(0, .105, .055)); x = np.cross(d, n); L.tube(crv([a - x * .040 - n * .012, a + n * .016, a + x * .040 - n * .012], 8), .0058, BLACK * 3, .5, 6)
        if v == 1:                                               # a few long hairs
            r = np.random.default_rng(5)
            for k in range(34): q, a = r.uniform(.0, .85), r.uniform(0, 6.28); n = unit(v3_(math.sin(q) * math.cos(a), math.cos(q), math.sin(q) * math.sin(a) + .2)); b = v3_(0, .105, .055) + n * v3_(.45, .43, .515); L.tube(crv([b, b + n * .05 + v3_(0, 0, .04), b + n * .06 + v3_(r.uniform(-.03, .03), -.06, .13), b + n * .05 + v3_(r.uniform(-.05, .05), -.20, .19)], 9), np.linspace(.0042, .0018, 9), v3_(.10, .09, .09), .3, 5)
        return L
    AZ = (24, 62, 104, 146); Y1, Y2, YB = (.005, .055, .085, .085), (-.055, .030, .070, .060), (-.150, -.090, -.055, -.045)
    def leg(L, v, i, s, foot, hr, hc, curl=0.):                  # thick, knotty joints next to the head and then one long thin claw
        az = math.radians(AZ[i]); o = v3_(math.sin(az) * s, 0, -math.cos(az)); th = (1, .86, 1.25)[v]; k_ = (1, 1.12, .95)[v]; b = hr @ (v3_(o[0] * .165, YB[i], o[2] * .175)) + hc; oo = hr @ o; up = hr @ v3_(0, 1, 0); j1 = b + oo * .135 * k_ + up * (Y1[i] - .10 * curl); j2 = b + oo * (.265 - .10 * curl) * k_ + up * (Y2[i] * 1.0 - .02 * curl); f = np.array(foot, float)
        flat = f - j2; h = v3_(flat[0], 0, flat[2]); c1 = j2 + h * .52 + oo * .075 + v3_(0, flat[1] * .22, 0); c2 = j2 + h * .90 + oo * .055 + v3_(0, flat[1] * .62, 0); t = np.linspace(0, 1, 26)[:, None]; tip = (1 - t) ** 3 * j2 + 3 * (1 - t) ** 2 * t * c1 + 3 * (1 - t) * t ** 2 * c2 + t ** 3 * f
        p = np.vstack([np.linspace(b - oo * .05, j1, 12)[:-1], np.linspace(j1, j2, 12)[:-1], tip]); m1, m2 = 11, 22; k = np.arange(len(p)); r = np.interp(k, [0, 5, 11, 17, 22, 26, 34, len(p) - 1], [.0230, .0150, .0230, .0140, .0215, .0120, .0072, .0018]); r = r + .0065 * G1(k - m1, 1.3) + .0065 * G1(k - m2, 1.3) + .003 * G1(k - m1 - 3.5, 1.2) + .003 * G1(k - m2 - 4, 1.2); d = np.gradient(p, axis=0); R = []; x = None
        for q, w, e in zip(p, r * th, d): e = unit(e); x = unit(np.cross(v3_(.1, 1, .13), e)) if x is None else unit(x - e * (x @ e)); y = np.cross(e, x); a = np.arange(10) * 2 * math.pi / 10; R.append(q + w * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y))
        R = np.array(R); col = LEGC[v] * (1 + .5 * (G1(k - m1, 1.6) + G1(k - m2, 1.6)))[:, None, None] * np.ones((1, 10, 1)); L.grid(np.concatenate([np.repeat(p[:1], 10, 0)[None], R, np.repeat(p[-1:], 10, 0)[None]]), np.concatenate([col[:1], col, col[-1:]]), .88, True)
    HEADS = {}
    POSE = []
    for v in range(3): POSE += [make(v, 'idle', 0)] + [make(v, 'walk', k, k=k, bob=(0, .025, 0, .025)[k], roll=(.05, 0, -.05, 0)[k], nod=.04) for k in range(4)] + [make(v, 'crouch', 0, h=-.20, nod=-.16, wide=1.14, open=.35), make(v, 'leap', 0, nod=-.10, open=1, air=1), make(v, 'die', 0, h=-.18, roll=.55, nod=-.3, open=.6, wide=.95), make(v, 'die', 1, h=-.26, roll=1.7, nod=.1, open=.7, curl=.6), make(v, 'die', 2, h=-.30, roll=2.55, nod=.35, open=.6, curl=1)]
    def body(P):
        if 'made' in P: return P['made']
        v = P['v']; o = P.get('open', 0); HEADS.setdefault((v, o), head(v, o)); L = Lumps(); K = (1.0, 1.14, .98)[v]; S = .545; H = .620 + P.get('h', 0) + P.get('bob', 0) + (.05 if v == 1 else 0); hc = v3_(0, H, 0); hr = rotz(P.get('roll', 0)) @ rotx(-P.get('nod', 0)) @ roty(.04); turned(L, HEADS[(v, o)], hr * S, hc); cl = P.get('curl', 0)
        for s in (-1, 1):
            for i in range(4):
                az = math.radians(AZ[i]); od = v3_(math.sin(az) * s, 0, -math.cos(az)); rad = (.62, .70, .72, .66)[i] * P.get('wide', 1) * (1.06 if v == 1 else 1); f = od * rad
                if 'k' in P:
                    p = ((P['k'] / 4) + .5 * ((i + (s > 0)) % 2) + .06 * i) % 1
                    if p < .5: f[2] += -.15 + .60 * p
                    else: q = (p - .5) * 2; f[2] += .15 - .30 * q; f[1] += .15 * math.sin(q * math.pi)
                elif P['anim'] == 'idle': f[2] += (.05, -.04, .03, -.03)[i] * s
                if P.get('air'): f = hc + (v3_(s * .30, .10, -.66), v3_(s * .60, .16, -.44), v3_(s * .68, -.16, .30), v3_(s * .46, -.30, .62))[i]
                if cl: f = hc + hr @ (v3_(s * (.10 + .08 * i), -.20 - .16 * cl, -.40 + .20 * i) * (1.15 - .25 * cl) + v3_(0, -.10, 0))
                leg(L, v, i, s, f, hr, hc, cl)
        V, T, C, H_ = close(L)
        if P['anim'] == 'die': n = len(np.vstack(HEADS[(v, o)].V)); V[:, 1] -= max(V[:n, 1].min(), -.5) - .004; V[:, 1] = np.maximum(V[:, 1], .004)
        else: V[:, 1] = np.maximum(V[:, 1], .003) if not P.get('air') else V[:, 1]
        V = V * K; c = V[:len(np.vstack(HEADS[(v, o)].V))]; mid = (c.min(0) + c.max(0)) / 2; e = mid + hr @ v3_(0, .08, -.24) * K; P['eye'] = [float(q) for q in e]; P['muzzle'] = [float(q) for q in mid + hr @ v3_(0, -.18, -.24) * K]; P['fwd'] = [float(q) for q in hr @ v3_(0, 0, -1)]; P['made'] = [V, normals(V, T), C, H_, V.copy(), T, np.zeros(len(T), int)]; print('BUILT', P['gun'], P['anim'], P['idx'], 'corners', len(V), 'high', round(float(V[:, 1].max()), 2), 'wide', round(float(np.ptp(V[:, 0])), 2), flush=True); return P['made']

def creature_tests():                                            # every pose of the first, the other two standing there, close-ups, and as big as they are in the game
    cam, mats = studio(); t0 = time.time(); per = len(POSE) // 3; rows = []; w = max(p['r'] for p in POSE) * 2.05; VS = ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20)); shot = lambda P, e, z, k=3, s=None, m=None: over(shoot(cam, P, e, z, s or w, P['mid'] if m is None else m)[::k, ::k])
    for P in POSE[:per]: dress(P, mats); rows.append([shot(P, e, z) for e, z in VS])
    print('SECONDS EACH', (time.time() - t0) / per / 7, flush=True); save(f'test_{WHO}0', grid(rows[:(per + 1) // 2])); save(f'test_{WHO}1', grid(rows[(per + 1) // 2:])); rows = []
    for v in range(3):
        a, b = POSE[v * per], POSE[v * per + {'torso': 4, 'centipede': 5, 'spider': 6, 'rat': 5, 'bigrat': 6, 'dog': 6}[WHO]]; big = {'torso': 1.7, 'centipede': 2.0, 'spider': 1.5, 'rat': .46, 'bigrat': 2.5, 'dog': 1.65}[WHO] * (1.1 if v == 1 and WHO != 'dog' else 1); m = {'dog': (0, .52, -.12),'torso': (0, .85, 0), 'centipede': (0, 1.05, .1), 'spider': (0, .55, 0), 'rat': (0, .09, -.02), 'bigrat': (0, .9, -.1)}[WHO]; dress(a, mats); rows.append([shot(a, e, z, 2, big, m) for e, z in ((0, 0), (5, 40), (5, 90), (10, 180))]); dress(b, mats); rows[-1] += [shot(b, e, z, 2, big, m) for e, z in ((0, 0), (5, 300))]
    save(f'test_{WHO}_three', grid(rows)); rows = []
    for v in range(3):
        a, b = POSE[v * per], POSE[v * per + {'torso': 4, 'centipede': 5, 'spider': 6, 'rat': 5, 'bigrat': 6, 'dog': 6}[WHO]]; big = {'torso': .62, 'centipede': .95, 'spider': .72, 'rat': .20, 'bigrat': 1.0, 'dog': .58}[WHO]; r = []
        for P in (a, b): dress(P, mats); m = np.array(P['eye']) + ((0, 0, .02) if WHO == 'rat' else (0, -.12 if WHO == 'centipede' else -.04, .10)); r += [shot(P, e, z, 2, big, m) for e, z in ((0, 0), (5, 45), (5, 90))]
        rows.append(r)
    save(f'test_{WHO}_close', grid(rows)); rows = []
    for v in range(3):
        r = []
        for k in (0, per // 2, per - 1):
            P = POSE[v * per + k]; dress(P, mats)
            for e, z in ((0, 0), (0, 60)): a = over(shoot(cam, P, e, z)).reshape(NS, SS, NS, SS, 3).mean((1, 3)); r.append(np.repeat(np.repeat(a, 2, 0), 2, 1))
        rows.append(r)
    save(f'test_{WHO}_size', grid(rows))
