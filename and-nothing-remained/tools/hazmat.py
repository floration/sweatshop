# The two in hazmat suits: the soldier's poses, hands, boots, mask and guns, and a baggy rubber suit in place of everything else he wears.
# tools/sprites.py runs this when it is told "orange" (yellow goggles, the soldier's own mask) or "white" (purple goggles, a pale mask with two respirators).
# Every part is made in the part's own space: limbs hang down from their joint at 0, the head's face and the chest look toward -z, his right is +x.
WHITE = VAR == 'white'
SUIT = v3_(.68, .67, .625) if WHITE else v3_(.545, .300, .150)
SEAM = v3_(.74, .73, .68) if WHITE else v3_(.590, .345, .185)
TAPE = v3_(.36, .37, .36) if WHITE else v3_(.44, .385, .17)
RUBBER, STRAP, STEEL, DIRT = v3_(.085, .088, .092), v3_(.13, .125, .115), v3_(.40, .41, .40), v3_(.20, .165, .115)

def islands(V, T):                                             # which triangles hang together (corners at the same place count as one)
    _, ix = np.unique(np.round(V, 4), axis=0, return_inverse=True); ix = ix.reshape(-1); p = np.arange(ix.max() + 1)
    def root(a):
        while p[a] != a: p[a] = p[p[a]]; a = p[a]
        return a
    for t in ix[T]:
        a, b, c = root(t[0]), root(t[1]), root(t[2]); p[b] = a; p[root(c)] = a
    return np.array([root(k) for k in ix[T[:, 0]]])
def solid(L):                                                  # what Lumps collected, as one of the soldier's parts
    V, T, at = [], [], 0
    for v, t in zip(L.V, L.T):
        t = t - at; f = np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]])
        if (f * (v[t].mean(1) - v.mean(0))).sum() < 0: t = t[:, ::-1]
        V.append(v); T.append(t + at); at += len(v)
    V, T = np.vstack(V), np.vstack(T); C = np.vstack(L.C).reshape(-1, 3, 3).mean(1); N = np.zeros_like(V); f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); [np.add.at(N, T[:, i], f) for i in range(3)]
    return (V, N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12), np.ones(len(V)), T, C, np.concatenate(L.H))
def join(*ps):                                                 # several parts into one
    at, V, N, S, T, C, H = 0, [], [], [], [], [], []
    for v, n, s, t, c, h in ps: V.append(v); N.append(n); S.append(s); T.append(t + at); C.append(c); H.append(h); at += len(v)
    return tuple(np.concatenate(x) for x in (V, N, S, T, C, H))
def grimy(col, Q, seed, dirt):                                 # worn: blotches, and dirt where `dirt` (0..1 per point) says so
    r = np.random.default_rng(abs(int(seed * 10)) + 3); b = sum(np.sin(Q @ (r.normal(size=3) * f) + r.uniform(0, 6.28)) * w for f, w in ((14, .5), (22, .45), (37, .35), (61, .3), (95, .25), (150, .2))); s = np.clip(b * .9 - .25, 0, 1); k = np.clip(dirt * (.5 + 1.1 * s) + .34 * s, 0, .85)[..., None]; return (col * (.93 + .07 * np.clip(b, -1, 1))[..., None]) * (1 - k) + DIRT * k
def creases(a, y, seed):                                       # bunched rubber: round bulges with thin, wandering creases between them. -1 in a crease, up to +1
    r = np.random.default_rng(abs(int(seed * 100))); w = 0
    for i in range(7): w = w + r.uniform(.5, 1) * np.sin(y * r.uniform(22, 74) * (1 if i & 1 else -1) + int(r.integers(0, 4)) * a + r.uniform(0, 6.28) + .8 * np.sin(2 * a + r.uniform(0, 6.28)))
    return np.clip(np.abs(w) * .62, 0, 1) ** .55 * 2 - 1
def bag(L, ys, rx, rz, fold, seed, col=SUIT, cz=0, n=44, m=64, wave=46, dirt=None, shine=.42):      # a loose sleeve of rubber around the y axis, creased across
    t = np.linspace(0, 1, m)[:, None]; k = np.linspace(0, 1, len(ys)); y = np.interp(t, k, ys); X, Z, F = [np.interp(t, k, q) for q in (rx, rz, np.broadcast_to(fold, len(ys)))]; a = np.arange(n)[None] * 2 * math.pi / n
    X[0] = X[-1] = Z[0] = Z[-1] = 0; w = creases(a, y * wave / 46, seed); c = np.interp(t, k, np.broadcast_to(cz, len(ys)))
    Q = np.stack([np.sin(a) * X * (1 + F * 1.5 * w), y * np.ones_like(a), c + np.cos(a) * Z * (1 + F * 1.5 * w)], -1); sh = 1 - .30 * np.clip(-w, 0, 1) ** 2 * np.clip(F / .05, 0, 1); d = .10 * np.ones_like(w) if dirt is None else np.interp(y, *dirt) * np.ones_like(w) + .08
    L.grid(Q, grimy(col, Q, seed, d) * sh[..., None], shine, True)
def rbox(L, c, half, col, shine=.2, e=.28, n=14):              # a box with soft edges
    t, a = np.meshgrid(np.linspace(0, math.pi, n), np.arange(n * 2) * math.pi / n, indexing='ij'); p = lambda q: np.sign(q) * np.abs(q) ** e
    Q = np.stack([p(np.sin(t)) * p(np.cos(a)), p(np.cos(t)), p(np.sin(t)) * p(np.sin(a))], -1) * np.asarray(half) + np.asarray(c); L.grid(Q, col * (.92 + .16 * rough3(Q, 4))[..., None], shine, True)
def ring(L, y, rx, rz, w, col, cz=0, shine=.3): a = np.arange(33) * 2 * math.pi / 32; bag(L, [y + w * 1.2, y + w, y - w, y - w * 1.2], [rx * .9, rx, rx, rx * .9], [rz * .9, rz, rz, rz * .9], .012, y, col, cz, 32, 10, 90, None, shine)

if 'probe' in ARGS: print('POSES', {m: len(q[0]) for m, q in PART.items()}); sys.exit(0)

# ---- the limbs
L = Lumps(); bag(L, [.085, .075, .03, -.06, -.17, -.25, -.33, -.345], [.02, .060, .084, .082, .077, .080, .074, .02], [.02, .060, .082, .080, .076, .080, .074, .02], [0, .02, .04, .05, .075, .09, .04, 0], 1.3); PART[3] = solid(L)
L = Lumps(); bag(L, [.05, .04, .0, -.10, -.19, -.235, -.255, -.258], [.02, .058, .076, .073, .066, .070, .050, .02], [.02, .058, .074, .072, .066, .070, .050, .02], [0, .03, .08, .055, .06, .08, .02, 0], 4.1, dirt=([-.26, -.12], [.35, .0])); ring(L, -.252, .052, .052, .017, TAPE); PART[4] = solid(L)
L = Lumps(); bag(L, [.11, .10, .04, -.12, -.30, -.42, -.485, -.50], [.02, .075, .112, .112, .098, .096, .078, .02], [.02, .075, .112, .110, .098, .096, .080, .02], [0, .02, .035, .04, .055, .085, .05, 0], 2.2, n=52, m=80, dirt=([-.5, -.2], [.30, .0])); PART[5] = solid(L)
L = Lumps(); bag(L, [.075, .06, .0, -.16, -.31, -.375, -.405, -.42], [.02, .070, .093, .088, .084, .092, .066, .02], [.02, .070, .092, .090, .086, .094, .070, .02], [0, .03, .085, .045, .06, .09, .02, 0], 5.7, n=52, m=80, dirt=([-.42, -.05], [.70, .12])); ring(L, -.405, .067, .071, .018, TAPE)
bag(L, [-.40, -.41, -.44, -.50, -.515], [.03, .062, .060, .056, .02], [.03, .066, .064, .060, .02], .01, 1, RUBBER, n=32, m=24, shine=.6); PART[6] = solid(L)
for m, dark in ((59, .72), (60, .72), (73, .72), (74, .72), (75, .72), (61, .85)): v, n, s, t, c, h = PART[m]; g = c.mean(1, keepdims=True); PART[m] = (v, n, s, t, (g * .5 + .5 * g.mean()) * dark * v3_(.97, 1, 1.05), np.full(len(t), .62))      # rubber gloves and boots

# ---- the body
L = Lumps(); bag(L, [.17, .15, .08, -.02, -.10, -.155, -.17], [.03, .165, .180, .186, .165, .09, .02], [.03, .118, .130, .138, .128, .085, .02], [0, .02, .04, .035, .03, .02, 0], 3.3, n=60, m=60, dirt=([-.17, .1], [.22, .0]))
ring(L, .070, .190, .141, .023, STRAP); rbox(L, (0, .070, -.146), (.028, .024, .010), STEEL * .9, .7)
for x, w in ((-.105, .036), (-.020 if WHITE else .075, .036), (.128, .030)): a = math.asin(max(-1, min(1, x / .192))); rbox(L, (x, .030, -math.cos(a) * .141 - .020), (w, .044, .026), STRAP * 1.25 if WHITE else v3_(.20, .15, .10), .15); rbox(L, (x, .058, -math.cos(a) * .141 - .024), (w * 1.05, .017, .027), STRAP * 1.6 if WHITE else v3_(.25, .19, .13), .15)
rbox(L, (.196, -.02, .01), (.020, .070, .045), STRAP * 1.1, .2); PART[0] = solid(L)      # a holster
L = Lumps(); bag(L, [-.13, -.115, -.04, .08, .22, .36, .43, .485, .525, .54], [.03, .160, .186, .196, .204, .206, .186, .128, .080, .03], [.03, .115, .140, .150, .150, .142, .126, .098, .075, .03], [0, .03, .065, .045, .028, .022, .02, .02, .02, 0], .7, n=72, m=90, wave=40, dirt=([-.12, .15], [.16, .0]))
def on(x, y, out=.006): X, Z = np.interp(y, [-.04, .08, .22, .36, .43, .485, .525], [.186, .196, .204, .206, .186, .128, .080]), np.interp(y, [-.04, .08, .22, .36, .43, .485, .525], [.140, .150, .150, .142, .126, .098, .075]); return v3_(x, y, -math.sqrt(max(.02, 1 - (x / X) ** 2)) * Z - out)
L.tube([on(.012 + .004 * math.sin(y * 9), y, .003) for y in np.linspace(-.05, .47, 16)], .024, SEAM, .4, 10, .42); L.tube([on(.034 + .004 * math.sin(y * 9), y, .002) for y in np.linspace(-.05, .47, 16)], .006, SUIT * .45, .3, 6, .8)      # the flap over the zip
for s in (-1, 1): L.tube([on(s * (.125 - .02 * math.sin(max(0, y - .1) * 6)), y, .009) for y in np.linspace(.02, .43, 12)] + [v3_(s * .112, .487, -.03), v3_(s * .112, .490, .05), v3_(s * .115, .43, .135), v3_(s * .12, .30, .165), v3_(s * .12, .06, .150)], .021, STRAP, .25, 8, .5); rbox(L, on(s * .112, .22, .020), (.026, .013, .009), STEEL * .85, .7)      # the straps of what he has on his back
L.tube([on(x, .235, .012) for x in np.linspace(-.115, .115, 9)], .014, STRAP, .25, 8, .5)
if WHITE:                                                      # a square filter unit with a lamp and a hose up to the hood
    rbox(L, (0, .235, .225), (.130, .175, .062), v3_(.46, .48, .49), .35, .22); rbox(L, (0, .33, .286), (.098, .046, .012), v3_(.16, .165, .17), .3); [rbox(L, (0, .30 + .020 * k, .297), (.088, .005, .006), v3_(.34, .35, .36), .4) for k in range(4)]; rbox(L, (-.055, .15, .288), (.040, .040, .010), v3_(.60, .58, .20), .3); rbox(L, (.060, .15, .288), (.026, .026, .012), v3_(.30, .23, .40), .5)
    L.tube([v3_(.085, .405, .225), v3_(.090, .455, .215), v3_(.078, .505, .180), v3_(.055, .535, .130), v3_(.045, .55, .09)], [.024 + .004 * (k & 1) for k in range(5)], RUBBER * 1.4, .4, 12)
else:                                                          # two bottles, one of them rusty, not quite the same height
    for x, y0, y1, c in ((-.066, .045, .400, v3_(.38, .39, .37)), (.066, .030, .375, v3_(.44, .21, .13))): h = y1 - y0; L.tube([v3_(x, y0 + h * k, .222) for k in (0, .03, .10, .5, .88, .96, 1)], [.030, .052, .060, .060, .060, .046, .022], c, .5, 18); L.tube([v3_(x, y1 - .005, .222), v3_(x, y1 + .035, .222)], .015, STEEL * .8, .7, 10); [L.tube([v3_(x + .0625 * math.sin(q), y0 + h * f, .222 + .0625 * math.cos(q)) for q in np.linspace(0, 2 * math.pi, 21)], .009, STRAP, .3, 6) for f in (.25, .72)]
    L.tube([v3_(-.066, .435, .222), v3_(-.02, .465, .222), v3_(.03, .455, .222), v3_(.066, .410, .222)], .011, RUBBER, .5, 8)
a = v3_(-.061, .340, 0); rbox(L, on(a[0], a[1], .004), (.021, .034, .006), v3_(.12, .12, .11) if WHITE else v3_(.75, .66, .25), .3); rbox(L, on(a[0], a[1], .010), (.013, .013, .004), v3_(.70, .62, .20) if WHITE else v3_(.12, .11, .10), .3)      # a label
PART[1] = solid(L)
for P in POSE: P['parts'] = [q for q in P['parts'] if q[0] != 7]      # no coat tails

# ---- the head: his mask, in a round hood
v, n, s, t, c, h = PART[HEAD]; I = islands(v, t); cen = lambda k: v[t[I == k]].reshape(-1, 3); big = max(set(I), key=lambda k: (I == k).sum()); keep, twin = (I != big) | ((c[:, 2] > c[:, 0] * .93) & (v[t].mean(1)[:, 2] < -.045) & ((np.abs(v[t][:, :, 0]).max(1) < .082) | ((v[t][:, :, 1].max(1) < .10) & (not WHITE))) & (v[t][:, :, 1].max(1) < .172)), np.zeros(len(t), bool)
if WHITE:
    for k in set(I) - {big}:
        w = cen(k); m = w.mean(0)
        if m[0] > .06 and m[1] < .05: twin |= I == k            # the canister, with its band
        elif m[0] < -.045 and m[1] < .06: keep &= I != k        # the little valve on the other side makes room for a second one
face = lambda q, col, V=v: (V, n, s, t[q], col, h[q]); base = c * (1.9 if WHITE else 1.0) if WHITE else c.copy()
if WHITE:
    keep &= ~twin; band = c[:, 0] > c[:, 2] * 2; tc = np.where(band[:, None], v3_(.34, .25, .47), np.clip(c * 1.25, 0, 1)); o = v3_(.085, .025, -.150); big_ = (v - o) * 1.16 + o + v3_(.004, -.004, 0); mir = big_ * v3_(-1, 1, 1); N2 = n * v3_(-1, 1, 1)
    ps = [face(keep, base[keep]), face(twin, tc[twin], big_), (mir, N2, s, t[twin][:, ::-1], tc[twin], h[twin])]
else: ps = [face(keep, base[keep])]
L = Lumps(); L.ball((0, .085, -.012), (.094, .128, .100), RUBBER * .55, .2, 16); L.ball((0, .005, -.030), (.080, .060, .088), RUBBER * .8, .4, 14); m_, n_ = 60, 84; u = np.linspace(0, 1, m_)[:, None]; th = np.arange(n_)[None] * 2 * math.pi / n_; K = [0, .05, .14, .35, .60, .82, .94, 1]      # rings from the hole for the face to the back of his head
q_ = np.clip((u - .14) / .86, 0, 1) * math.pi / 2; w, hh, z, yc = [np.interp(u, K, q) for q in ([.088, .097, .106, 0, 0, 0, 0, 0], [.116, .125, .132, 0, 0, 0, 0, 0], [-.122, -.133, -.120, 0, 0, 0, 0, 0], [.092] * 8)]; up = np.cos(th); inn = u < .14      # round like the skull under it, a little fuller at the back
w, hh, z, yc = np.where(inn, w, (.106 + .034 * np.sin(np.minimum(q_ * 1.5, math.pi / 2))) * np.cos(q_) ** .60), np.where(inn, hh, (.132 + .034 * np.sin(np.minimum(q_ * 1.5, math.pi / 2))) * np.cos(q_) ** .66), np.where(inn, z, -.120 + .275 * np.sin(q_)), np.where(inn, yc, .092 - .010 * np.sin(q_))
fo = .022 * creases(th, u * .24, 8.1) * np.clip(u * 5 - .4, 0, 1) * np.clip((1 - u) * 5, 0, 1); lo = np.clip(-up, 0, 1); hi = np.clip(up, 0, 1); Q = np.stack([np.sin(th) * w * (1 + fo) * (1 + .06 * lo), yc + up * hh * (1 + fo) - .02 * lo, z + (.022 * hi - .020 * lo) * np.clip(1 - u * 2.5, 0, 1)], -1); L.grid(Q, grimy(SUIT, Q, 9, .15 * lo * np.ones_like(u) + .06) * (1 - .28 * np.clip(-fo / .022, 0, 1) ** 2)[..., None], .42, True)
L.tube([Q[1, k % n_] for k in range(0, n_ + 1, 3)], .0095, RUBBER * 1.2 if WHITE else SEAM * .8, .35, 8)      # the elastic round the face
L.tube([Q[k, 0] * v3_(1, 1, 1) for k in [*range(8, m_ - 4, 4), m_ - 1]] + [Q[k, n_ // 2] * v3_(0, 1, 1) for k in (m_ - 5, m_ - 12, m_ - 18)], .0065, SEAM, .4, 8)      # the seam over the top
L.tube([v3_(.088 * math.sin(q), .172 - .010 * math.cos(q * 1.4), .010 - .150 * math.cos(q)) for q in np.linspace(-1.05, 1.05, 15)], .017, RUBBER * 1.5, .35, 10, .8)      # the strap over the brow
if WHITE: [L.ball((s * .100, .019, -.156), (.037, .038, .037), RUBBER * 1.1, .3, 12) for s in (-1, 1)]      # what's inside the two canisters
bag(L, [.03, .02, -.02, -.06, -.10, -.115], [.06, .108, .112, .118, .140, .06], [.06, .104, .104, .104, .116, .06], [0, .05, .09, .09, .05, 0], 6.2, SUIT * .97, .012, 56, 50, 70)      # and down over the collar
PART[HEAD] = join(solid(L), *ps); LENS_K = 1.10 if WHITE else 1.0
