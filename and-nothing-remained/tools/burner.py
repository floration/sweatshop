# The burning man. He started as the picture goochie sent and then had to look less like it, and menacing: a scorched red helmet with slanted burning slits, a
# pointed chin and horns, iron bands and chains over a dark coat, spiked shoulders, a cape, wide sleeves, iron cuffs and black gloves. He floats, his arms crossed in front of him, and stretches them out to the sides to attack.
# tools/sprites.py runs this when it is told "burner". Same axes as the soldier: y up, facing -z, his right hand on +x, 0 is the tip of his boots.
# Sculpted as big as a man and made K_ times as big at the very end. The fire itself is the game's, here is only what glows at the edges of the cloth.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
_w = open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(); exec(_w[_w.index('def rotx'):_w.index('# ---- the trunk, upright')])      # and what the iron warden is
FIST, PALM, BOOT, K_, LAMP_H = 59, 60, 61, 1.30, 9.0
COAT, QUILT, CAPE, COWL, RED_, IRON_, GLOVE, BLACK = v3_(.118, .108, .098), v3_(.105, .092, .084), v3_(.088, .060, .054), v3_(.032, .030, .030), v3_(.470, .040, .018), v3_(.180, .172, .168), v3_(.050, .045, .042), v3_(.010, .009, .010)
RIVET = IRON_ * 1.9
TY = [.70, .85, .98, 1.10, 1.22, 1.34, 1.43, 1.50, 1.57]; TX = [.225, .228, .230, .245, .270, .290, .265, .180, .100]; TZ = [.180, .176, .176, .184, .194, .190, .165, .130, .095]; TC = [0, 0, 0, -.004, -.006, 0, .008, .014, .018]
exec(_w[_w.index('def on('):_w.index('def trunk')])             # places on the trunk, straps, studs
exec(_w[_w.index('def limb_'):_w.index('def gun_at')])
def turn_tube(L, c, d, prof, col, shine=.5, seg=22): d = unit(np.array(d, float)); c = np.array(c, float); L.tube([c + d * a for a, _ in prof], [r for _, r in prof], col, shine, seg)
def ember(L, edge, seed, r=.0065):                               # the edge of a cloth, glowing here and there
    k = noise1(np.linspace(0, 22, len(edge)), seed) + .35 * noise1(np.linspace(0, 90, len(edge)), seed + 1); i = 0
    while i < len(edge):
        j = i
        while j < len(edge) and k[j] > -.15: j += 1
        if j - i > 3: L.tube(edge[i:j], r, v3_(1, .5, .1), LAMP_H, 6)
        i = j + 1

def spike(L, p, d, l, r): d = unit(np.array(d, float)); L.tube([p - d * .02, p, p + d * l * .5, p + d * l], [r * 1.25, r, r * .55, .0015], IRON_ * 1.25, .7, 10)
def chain(L, P, w=.0125, r=.0048):                               # links along a line, every other one on its edge
    P = np.array(P, float); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); n = max(2, int(s[-1] / (w * 2.5)))
    for i in range(n):
        at = lambda q: np.array([np.interp(q, s, P[:, k]) for k in range(3)]); c = at((i + .5) / n * s[-1]); d = unit(at((i + 1) / n * s[-1]) - at(i / n * s[-1])); x = unit(np.cross(d, (0, .3, 1))); x = x if i % 2 else unit(np.cross(d, x) + x * .4); a = np.linspace(0, 2 * math.pi, 13); L.tube([c + d * math.cos(q) * w * 1.75 + x * math.sin(q) * w for q in a], r, IRON_ * 1.7, .8, 6)

def trunk():
    L = Lumps(); m, n = 90, 120; y = np.linspace(.70, 1.57, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; rx, rz, c = [soft(TY, q, y) for q in (TX, TZ, TC)]
    f = .006 * np.sin(a * 7 + 5 * np.sin(y * 6)) + .005 * np.sin(y * 38 + 3 * np.sin(a * 2 + 1)); Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - np.cos(a) * (rz + f)], -1); L.grid(Q, worn(COAT, Q, 1) * (1 + 14 * f)[..., None], .15, True)
    # the quilting: four padded rows across the chest
    u, v = np.meshgrid(np.linspace(-.92, .92, 80), np.linspace(.80, 1.315, 90)); q = (v - .80) / .515 * 4; pad = np.abs(np.sin(q * math.pi)) ** .45; e = np.clip((.92 - np.abs(u)) / .07, 0, 1) ** .5; X = np.array([[on(float(p), float(h), .010 + .020 * float(k) * float(w))[0] for p, h, k, w in zip(*r)] for r in zip(u, v, pad, e)]); L.grid(X, worn(QUILT, X, 6, .14) * (.50 + .52 * pad * (.6 + .4 * e))[..., None], .2)
    # iron bands across it, pointing down like ribs, and what glows between them
    for k, h in enumerate((1.33, 1.225, 1.12, 1.015, .91)):
        w = 1.12 - .06 * k; drop = .075; band(L, [(q * w, h - drop * (1 - abs(q)) + .012 * math.sin(q * 5 + k)) for q in np.linspace(-1, 1, 15)], .060, IRON_ * (1.0 - .05 * k), .020, .026, .6, 44); [stud(L, on(s * w * q, h - drop * (1 - q), .050)[0], .0115, IRON_ * 1.9) for s in (-1, 1) for q in (.28, .62, .94)]
        if k < 4: q = np.linspace(-.62, .62, 70); ember(L, np.array([on(float(a), h - .052 - drop * (1 - abs(float(a))) + .008 * math.sin(a * 23 + k), .020)[0] for a in q]), 40 + k, .0075)
    p, nn = on(0, 1.10, .045); L.tube([on(0, h, .046)[0] for h in np.linspace(1.33, .80, 14)], [.020 + .010 * (i % 2) for i in range(14)], IRON_ * .8, .6, 8)      # the spine they hang on
    # two chains, crossed over it
    for s in (-1, 1): chain(L, [on(float(a), float(h), .066)[0] for a, h in zip(np.interp(np.linspace(0, 1, 40), (0, .5, 1), (-s * .95, 0, s * 1.15)), np.interp(np.linspace(0, 1, 40), (0, .5, 1), (1.43, 1.13, .80)))])
    # the shoulders: iron plates over each other, with spikes
    for s in (-1, 1):
        for k, (v0, v1, r) in enumerate(((.95, 1.45, .172), (.45, 1.05, .186), (-.45, .58, .200))):
            u, v = np.meshgrid(np.linspace(-1.2, 1.2, 26), np.linspace(v0, v1, 14)); c0 = v3_(s * .275, 1.425, .010); D = np.stack([s * np.sin(v), np.cos(v) * np.cos(u * .85), np.sin(u) * (.55 + .45 * np.cos(u * .5))], -1); Q = c0 + D * (r * v3_(1.0, .90, 1.0)); L.grid(Q, worn(IRON_ * (.75 + .12 * k), Q, 3 + k, .24), .55); strip(L, Q[-1], D[-1], .026, .012, IRON_ * 1.5, .7); [stud(L, Q[-2, i] + D[-2, i] * .010, .011, IRON_ * 1.9) for i in (4, 13, 21)]
        for a, b, l in ((.05, 0., .150), (.55, -.45, .115), (.55, .50, .115), (.98, .02, .100)): d = unit(v3_(s * math.sin(a), math.cos(a) * math.cos(b), math.sin(b))); spike(L, v3_(s * .275, 1.425, .010) + d * .185, d + v3_(0, .12, 0), l, .026)
    # the belt under it, and what hangs from it
    band(L, [(q, .775 - .014 * math.cos(q)) for q in np.linspace(-math.pi, math.pi, 17)], .065, IRON_ * .8, .020, .018, .5, 60); [stud(L, on(q, .775 - .014 * math.cos(q), .040)[0], .012, IRON_ * 1.9) for q in np.linspace(-math.pi, math.pi, 19)[:-1]]
    for s in (-1, 1): a = np.linspace(.12, 1.25, 30); chain(L, [on(s * float(q), .755 - .085 * math.sin((q - .12) / 1.13 * math.pi), .055)[0] for q in a])
    # the cowl: black cloth from under the helmet onto the shoulders
    m, n = 40, 110; t = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; r = .104 + .118 * t ** 1.7 + .010 * np.sin(a * 6 + 7 * t + 1) * t + .006 * np.sin(t * 22 + 2 * np.sin(a * 2)); h = 1.640 - .170 * t ** .85 - .050 * t * np.cos(a) * -1 * (np.cos(a) < 0); Q = np.stack([np.sin(a) * r * 1.18, h * np.ones_like(a), .012 - np.cos(a) * r * .92], -1); L.grid(Q, worn(COWL, Q, 3) * (1 + .5 * np.sin(t * 22 + 2 * np.sin(a * 2)) * .4)[..., None], .12, True)
    return L

def helmet():                                                   # around the middle of his head
    # a scorched dome that comes to an edge in front and to a point under the chin. Two slanted slits, burning inside, slots to breathe through, and horns
    L = Lumps(); R, Y0 = .128, .030; m, n = 180, 320; s = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; w = (a + math.pi) % (2 * math.pi) - math.pi; keel = np.exp(-(w / .34) ** 2); low = -.135 - .100 * np.exp(-(w / .55) ** 2); q = np.where(s < .45, s / .45, 1.0); u = np.clip((s - .45) / .55, 0, 1)
    y = np.where(s < .45, Y0 + R * 1.16 * np.cos(q * math.pi / 2), Y0 + (low - Y0) * u); r = np.maximum(np.where(s < .45, R * np.sin(q * math.pi / 2), R * (1 - .20 * u ** 2 * np.exp(-(w / 1.1) ** 2))), 1e-4); k = keel * np.sin(np.clip(s / .45, 0, 1) * math.pi / 2) ** 2; X, Z = np.sin(a) * r * (1 - .10 * k), -np.cos(a) * r * (1.04 + .17 * k)
    ax = np.abs(X); up = (ax - .058) * .50; ex, ey = (ax - .058) / .043, (y + .030 - up) / (.0165 * np.clip(1.15 - .5 * np.abs(ax - .058) / .043, .3, 2)); d = np.hypot(ex, ey) - 1; front = Z < 0; hole = (d < 0) & front
    vent = np.zeros_like(X, bool)
    for i, (h0, h1) in enumerate(((-.090, -.185), (-.092, -.172), (-.096, -.158))): vent |= front & (np.abs(ax - (.020 + .021 * i)) < .0055) & (y < h0) & (y > h1)
    dig = np.where(front, np.clip(-d / .3, 0, 1), 0) * .20 + vent * .06; brow = np.exp(-((y - (.004 + up * 1.15)) / .011) ** 2) * front * (ax > .008) * (ax < .112); g = 1 - dig + .085 * brow
    P = np.stack([X * g, y * np.ones_like(a), Z * g], -1); soot = np.clip(.60 * np.clip((.05 - y) / .20, 0, 1) + .55 * (noise1(w * 3, 3) * .5 + .5) * np.clip((y - .06) / .10, 0, 1) + .5 * np.exp(-(np.maximum(d, 0) / .55) ** 2) * front, 0, .86); col = worn(RED_ * .74, P * 1.5, 5, .16) * (1 - soot)[..., None]; bare = (rough3(P * 2.7, 9) > .62) | (brow > .55); col = np.where(bare[..., None], worn(IRON_ * 1.1, P, 3, .2), col); col[hole | vent] = BLACK; L.grid(P, col, .6, True)
    def sf(x, h, o=0.):                                          # a place on its front
        j = int(np.argmin(np.abs(P[:, :, 0] - x) + np.abs(P[:, :, 1] - h) + 9 * (Z >= 0))); return P.reshape(-1, 3)[j] + v3_(0, 0, -o)
    for s_ in (-1, 1):
        L.tube([sf(s_ * x, -.030 + (x - .058) * .50 - .002) * v3_(1, 1, .99) for x in np.linspace(.027, .090, 9)], [.002, .0055, .0075, .0082, .0080, .0072, .006, .0045, .002], v3_(1, .5, .1), LAMP_H, 8)      # what burns in there
        for i, (h0, h1) in enumerate(((-.098, -.172), (-.100, -.158), (-.104, -.144))): L.tube([sf(s_ * (.020 + .021 * i), h) for h in np.linspace(h0, h1, 6)], .0028, v3_(1, .5, .1), LAMP_H, 6)
        t = np.linspace(0, 1, 16); H = np.stack([s_ * (.100 + .085 * np.sin(t * 1.9)), .070 + .030 * t + .185 * t ** 1.7, -.020 + .095 * np.sin(t * 1.6)], 1); L.tube(H, .0275 * (1 - t) ** .75 * (1 + .07 * np.sin(t * 42)) + .0015, IRON_ * .72, .45, 12); L.ball((s_ * .104, .068, -.020), (.034, .030, .034), IRON_ * 1.1, .6, 10)
        [stud(L, sf(s_ * x, h, .002), .0075, IRON_ * 2) for x, h in ((.108, -.075), (.100, -.120), (.090, .062))]
    L.tube([sf(0, h, .002) for h in np.linspace(.135, -.215, 24)], [.0085] * 24, IRON_ * 1.15, .7, 8)      # the edge down the middle
    L.tube([P[-1, i % n] for i in range(0, n + 1, 5)], .0085, IRON_ * 1.0, .6, 8)      # its rim
    L.ball((0, -.12, .01), (.100, .030, .100), BLACK, 0, 12); return L

def cloth(L, P, y0, hem, rx, rz, a0, a1, wrapped, col, seed, folds_, push):      # hanging down from y0, ragged and charred at the end. rx, rz: (above, below)
    m, n = 70, 220; a = np.linspace(a0, a1, n + 1)[:-1] if wrapped else np.linspace(a0, a1, n); hm = hem + .060 * noise1(a * 3, seed) - .14 * np.maximum(0, np.sin(a * folds_ * 1.9 + 2 * np.sin(a * 3 + seed))) ** 3 + .05 * np.maximum(0, np.sin(a * 29 + seed)) ** 2; t = np.linspace(0, 1, m)[:, None]; A = a[None]; y = y0 + (hm[None] - y0) * t
    f = np.sin(A * folds_ + 1.3 * np.sin(A * 3 + seed) + .8 * t) * .7 + .3 * np.sin(A * folds_ * 2.3 + seed); g = .012 + .055 * t; X = np.sin(A) * (rx[0] + (rx[1] - rx[0]) * t ** .8 + g * f); Z = -np.cos(A) * (rz[0] + (rz[1] - rz[0]) * t ** .8 + g * f); blow = P.get('blow', (0, .16)); X = X + blow[0] * t ** 1.6 + .025 * np.sin(t * 6 + A * 2 + seed) * t; Z = Z + push + blow[1] * t ** 1.6
    Q = np.stack([X, y * np.ones_like(X), Z], -1); burnt = np.clip((t - .72) / .28 + .25 * noise1(A * 5, seed + 4), 0, 1)[..., None]; L.grid(Q, worn(col, Q, seed) * (.62 + .50 * (f + 1) / 2)[..., None] * (1 - .72 * burnt), .12, wrapped); ember(L, Q[-1], seed + 7); return Q

SCENE = {}
SHX, SHY, UA, FA = .262, 1.425, .33, .31
def make(anim, idx, **o): return dict(gun='burner', anim=anim, idx=idx, eyes=False, muzzle=[0, 1.4, -.5], eye=[0, 1.7, -.2], fwd=[0, 0, -1], **o)
# an arm: where the wrist is, where the fingers point, which way the thumb's side of the hand looks, the hand, where the elbow goes
CROSS = [((-.050, 1.000, -.285), (-.95, -.28, -.02), (.25, -.35, -.90), PALM, (1, -.35, .35)), ((.055, 1.165, -.345), (.95, -.30, .06), (-.25, -.35, -.90), PALM, (-1, -.35, .15))]
def out(up, fw, bend=0., up2=None): up2 = up if up2 is None else up2; return [((SHX + .585 - bend, SHY + up, -.06 - fw), (.96, .10 + up * .5, -.20), (0, .25, -1), PALM, (.2, -1, .5)), ((-SHX - .585 + bend, SHY + up2, -.05 - fw), (-.96, .10 + up2 * .5, -.16), (0, .25, -1), PALM, (-.2, -1, .5))]
HALF = [((.46, 1.16, -.40), (.55, -.10, -.80), (.1, .5, -.6), PALM, (1, -.6, .4)), ((-.42, 1.10, -.44), (-.45, -.20, -.86), (-.1, .5, -.6), PALM, (-1, -.6, .4))]
POSE = [make('idle', 0, arms=CROSS, tilt=.05, look=.10), make('idle', 1, arms=[(tuple(np.array(w) + (0, .014, -.004)), f, t, m, p) for w, f, t, m, p in CROSS], tilt=-.03, look=-.07, breath=1, blow=(.05, .19)),
        make('open', 0, arms=HALF, blow=(-.03, .14), nod=.10),
        make('spread', 0, arms=out(.02, .02, 0, -.05), blow=(.04, .20), nod=-.10, tilt=.06, lean=-.05), make('spread', 1, arms=out(.10, .0, .01, .05), blow=(-.05, .24), nod=-.16, tilt=-.05, lean=-.09, breath=1),
        make('dive', 0, arms=[((.20, .98, -.30), (-.2, -.93, -.2), (-.9, .2, .3), PALM, (1, .2, .5)), ((-.24, .95, -.25), (.2, -.93, -.2), (.9, .2, .3), PALM, (-1, .2, .5))], blow=(.03, .10), nod=.10, pitch=2.45),
        make('rise', 0, arms=[((.50, 1.86, -.10), (.45, .86, -.10), (-.5, .3, -.8), PALM, (1, -.2, .5)), ((-.54, 1.78, -.02), (-.52, .82, -.05), (.5, .3, -.8), PALM, (-1, -.2, .5))], blow=(-.03, .06), nod=-.32, lean=-.10),
        make('die', 0, arms=out(-.24, -.10, .10, -.02), blow=(.08, -.12), nod=-.45, tilt=.22, lean=-.32), make('die', 1, arms=[((.30, .98, -.36), (-.1, -.85, -.4), (-.7, .3, -.4), PALM, (1, -.3, .5)), ((-.12, 1.20, -.36), (.6, .55, -.4), (-.2, .6, -.6), FIST, (-1, -.5, .3))], blow=(-.06, .20), nod=.55, tilt=-.20, lean=.42)]

def glove(mesh, w, fing, thumb, sd):                            # mesh's own axes: y toward the wrist, z the way it is turned. Its wrist is at w
    S = 1.16; y = -unit(np.array(fing, float)); z = unit(np.array(thumb, float) - y * (np.array(thumb, float) @ y)); x = np.cross(y, z); return (mesh, np.vstack([x * sd * S, y * S, z * S, np.array(w, float)]))
soldier_body = body
def body(P):
    if 'made' in P: return P['made']
    if not SCENE: SCENE['trunk'], SCENE['helmet'] = trunk(), helmet()
    L = Lumps(); lean = P.get('lean', 0); hip = v3_(0, .85, 0); R = rotx(-lean); b = P.get('breath', 0); tr = lambda p: R @ (np.array(p, float) - hip) + hip; turned(L, SCENE['trunk'], R @ np.diag((1 + .012 * b, 1, 1 + .03 * b)), hip - R @ hip)
    hr = roty(-P.get('look', 0)) @ rotx(-lean * .5 - P.get('nod', 0)) @ rotz(P.get('tilt', 0)); hc = tr((0, 1.600, .010)) + hr @ v3_(0, .148, -.012); turned(L, SCENE['helmet'], hr * 1.06, hc)
    # the coat below the belt, and the cape
    cloth(L, P, .800, .270, (.232, .330), (.182, .270), 0, 2 * math.pi, True, COAT * .92, 2, 9, 0); C_ = Lumps(); cloth(C_, P, 1.475, .235, (.215, .420), (.150, .270), 1.35, 2 * math.pi - 1.22, False, CAPE, 5, 11, .035); q = rotx(-lean); turned(L, C_, q, hip - q @ hip)
    Lc = Lumps(); a = np.linspace(1.15, 2 * math.pi - 1.05, 60); [Lc.tube([v3_(math.sin(q) * (.262 + k * .030), 1.470 - k * .034 - .020 * abs(math.sin(q)), .020 - math.cos(q) * (.170 + k * .018)) for q in a], [.030 * (1 + .22 * math.sin(q * 9 + k * 2)) for q in a], CAPE * (1.15 - .15 * k), .12, 10) for k in (0, 1)]; turned(L, Lc, R, hip - R @ hip)      # it's gathered at the shoulders
    parts = []; bx = P.get('blow', (0, .16))
    for sd in (1, -1):                                          # his feet hang down
        kn = v3_(sd * .095, .50, .02 + bx[1] * .30); ft = v3_(sd * .090 + bx[0] * .5, .225 + .035 * (sd > 0), .060 + bx[1] * .8); pipe(L, [kn, kn * .5 + ft * .5, ft], [.085, .080, .062], COWL * 1.4, 3 + sd, .05); A = (roty(-sd * .12) @ rotx(-.80)).T * 1.30; A[0] *= sd; parts.append((BOOT, np.vstack([A, ft])))
    for sd, (w, fing, thumb, mesh, pole) in zip((1, -1), P['arms']):
        sh = tr((sd * SHX, SHY, .010)); w = tr(w) if lean else np.array(w, float); e, w2 = limb_(sh, w, UA, FA, np.array(pole, float)); P.setdefault('miss', []).append(round(float(np.linalg.norm(w2 - w)), 3)); w = w2; d = unit(w - e); parts.append(glove(mesh, w, fing, thumb, sd))
        L.ball(sh + v3_(0, -.005, 0), (.128, .120, .120), worn(COAT, np.zeros((1, 3)), 1)[0], .15, 18); c1 = e + d * FA * .52
        # the wide sleeve: it sags under the arm and is gathered at the cuff
        pts = crv_([sh, sh * .5 + e * .5, e, e * .72 + c1 * .28, c1], 40); D = np.gradient(pts, axis=0); t = np.linspace(0, 1, 40); rad = np.interp(t, [0, .25, .55, .80, .93, 1], [.118, .124, .130, .138, .112, .076]); a = np.arange(48) * 2 * math.pi / 48; G_, sag, x = [], np.interp(t, [0, .3, .75, .93, 1], [0, .03, .085, .040, 0]), None; F = []
        for i in range(40):
            u = unit(D[i]); x = unit(np.cross((0, 0, 1) if abs(u[2]) < .9 else (1, 0, 0), u)) if x is None else unit(x - u * (x @ u)); y = np.cross(u, x); f = np.sin(a * 5 + t[i] * 9 + sd) * .55 + np.sin(a * 9 - t[i] * 14 + 2) * .45; k = rad[i] * (1 + .085 * f); g = pts[i] + np.outer(np.cos(a) * k, x) + np.outer(np.sin(a) * k, y); g[:, 1] -= sag[i] * np.clip(-(np.outer(np.cos(a), x) + np.outer(np.sin(a), y))[:, 1], 0, 1); G_.append(g); F.append(f)
        G_, F = np.array(G_), np.array(F); L.grid(G_, worn(COAT, G_, 4 + sd) * (.82 + .26 * F)[..., None], .14, True)
        # the cuff: iron rings over each other, with spikes away from him
        x = unit(np.cross(d, v3_(0, 1, .1))); y = np.cross(d, x); mm, nn = 72, 96; v = np.linspace(0, 1, mm)[:, None]; u = np.arange(nn)[None] / nn; rows = v * 4.0; fr = np.minimum(rows - np.floor(rows), 1); hh = fr ** 1.5 * .016 * (rows < 3.99); shade = .55 + .75 * fr; rr = np.interp(v, [0, .15, .85, 1], [.088, .090, .068, .060]) + hh; c0, c2 = e + d * FA * .42, w - d * .008; an = u * 2 * math.pi
        Q = c0 + (c2 - c0) * v[..., None] + (np.cos(an) * rr)[..., None] * x + (np.sin(an) * rr)[..., None] * y; L.grid(Q, worn(IRON_, Q, 5, .22) * (shade * np.ones_like(u))[..., None], .6, True); po = np.array(pole, float); po = unit(po - d * (po @ d)); si = np.cross(d, po)
        for v_, r_ in ((.20, .096), (.46, .090), (.72, .082)):
            for q in (-.7, .7): dd = po * math.cos(q) + si * math.sin(q); spike(L, c0 + (c2 - c0) * v_ + dd * r_, dd - d * .25, .062, .015)
        L.tube([w - d * .03, w + d * .004], [.060, .050], GLOVE, .4, 14); turn_tube(L, c0 + d * .002, -d, ((0, .098), (.012, .080)), BLACK * 3, .1, 24)
    V, N, C, H, Q, T, E = soldier_body(dict(parts=parts, eyes=False)); g = C.mean(1, keepdims=True); C = np.clip(GLOVE * (.55 + 1.5 * g), 0, 1); at = len(V)
    V = np.vstack([V] + L.V); T = np.vstack([T] + [t_ + at for t_ in L.T]); C = np.clip(np.vstack([C] + L.C), 0, 1); H = np.concatenate([np.maximum(H, .45)] + L.H); E = (H > 5).astype(int); H = np.minimum(H, 1); Q = V.copy(); fwd = hr @ v3_(0, 0, -1); eye = hc + hr @ v3_(0, -.04, -.14)
    if P.get('pitch'): A = rotx(-P['pitch']); c = v3_(0, 1.0, 0); V = (V - c) @ A.T + c; eye = A @ (eye - c) + c; fwd = A @ fwd
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    P['eye'] = [float(q) * K_ for q in eye]; P['fwd'] = [float(q) for q in fwd]; P['muzzle'] = [0, 1.25 * K_, -.45 * K_]; V = V * K_; P['made'] = [V, N, C, H, Q, T, E]; print('BUILT', P['anim'], P['idx'], 'corners', len(V), 'high', round(float(V[:, 1].min()), 2), round(float(V[:, 1].max()), 2), 'arms miss by', P.get('miss'), flush=True); return P['made']
def crv_(P, n):                                                 # a smooth line through points
    P = np.array(P, float); P = np.vstack([P[0] * 2 - P[1], P, P[-1] * 2 - P[-2]]); t = np.linspace(0, len(P) - 3 - 1e-6, n); i = t.astype(int); f = (t - i)[:, None]; a, b, c, d = P[i], P[i + 1], P[i + 2], P[i + 3]; return .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f ** 2 + (3 * b - a - 3 * c + d) * f ** 3)

def burner_tests():                                             # every pose, then his head, his chest and his hands, and as big as he is in the game
    cam, mats = studio(); t0 = time.time(); rows = []; VS = ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20))
    for P in POSE: dress(P, mats); rows.append([over(shoot(cam, P, e, z, 3.2, P['mid'])[::3, ::3]) for e, z in VS])
    print('SECONDS EACH', (time.time() - t0) / len(POSE) / 7, flush=True); save('test_burner0', grid(rows[:5])); save('test_burner1', grid(rows[5:])); r = []; by = {p['anim'] + str(p['idx']): p for p in POSE}
    for q, m, w, vs in (('idle0', (0, 2.22, -.1), .75, ((0, 0), (0, 40), (5, 90), (25, 325))), ('idle0', (0, 1.55, 0), 1.5, ((0, 0), (5, 45), (5, 180), (5, 300))), ('idle0', (0, 1.36, -.4), .62, ((0, 0), (0, 40), (0, 320), (40, 0))), ('spread0', (1.12, 1.88, -.1), .62, ((0, 0), (0, 180), (60, 0), (0, 60))), ('spread0', (-1.12, 1.80, -.1), .62, ((0, 0), (0, 180), (60, 0), (0, 300)))): dress(by[q], mats); r.append([over(shoot(cam, by[q], e, z, w, m)[::2, ::2]) for e, z in vs])
    save('test_burner_close', grid(r)); r = []
    for q in ('idle0', 'spread0', 'dive0'):
        dress(by[q], mats); o = []
        for e, z in ((0, 0), (0, 45), (0, 180), (0, 270)): a = over(shoot(cam, by[q], e, z)).reshape(NS, SS, NS, SS, 3).mean((1, 3)); o.append(np.repeat(np.repeat(a, 2, 0), 2, 1))
        r.append(o)
    save('test_burner_size', grid(r))
