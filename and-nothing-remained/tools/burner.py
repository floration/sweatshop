# The burning man, after the picture goochie sent (uploads/image.png): a red domed helmet with two tall eye slots, a dark coat quilted over the chest with red
# clasps, a cape, wide sleeves, scaled cuffs and black gloves. He floats, his arms crossed in front of him, and stretches them out to the sides to attack.
# tools/sprites.py runs this when it is told "burner". Same axes as the soldier: y up, facing -z, his right hand on +x, 0 is the tip of his boots.
# Sculpted as big as a man and made K_ times as big at the very end. The fire itself is the game's, here is only what glows at the edges of the cloth.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
_w = open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(); exec(_w[_w.index('def rotx'):_w.index('# ---- the trunk, upright')])      # and what the iron warden is
FIST, PALM, BOOT, K_, LAMP_H = 59, 60, 61, 1.30, 9.0
COAT, QUILT, CAPE, COWL, RED_, BRONZE, SCALE, GLOVE, BLACK, KNOB = v3_(.158, .150, .128), v3_(.188, .180, .152), v3_(.098, .092, .082), v3_(.032, .030, .030), v3_(.470, .040, .018), v3_(.330, .205, .090), v3_(.225, .222, .208), v3_(.050, .045, .042), v3_(.010, .009, .010), v3_(.150, .060, .035)
RIVET = RED_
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

def trunk():
    L = Lumps(); m, n = 90, 120; y = np.linspace(.70, 1.57, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; rx, rz, c = [soft(TY, q, y) for q in (TX, TZ, TC)]
    f = .006 * np.sin(a * 7 + 5 * np.sin(y * 6)) + .005 * np.sin(y * 38 + 3 * np.sin(a * 2 + 1)); Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - np.cos(a) * (rz + f)], -1); L.grid(Q, worn(COAT, Q, 1) * (1 + 14 * f)[..., None], .15, True)
    # the quilting: four padded rows across the chest
    u, v = np.meshgrid(np.linspace(-.92, .92, 80), np.linspace(.80, 1.315, 90)); q = (v - .80) / .515 * 4; pad = np.abs(np.sin(q * math.pi)) ** .45; e = np.clip((.92 - np.abs(u)) / .07, 0, 1) ** .5; X = np.array([[on(float(p), float(h), .010 + .020 * float(k) * float(w))[0] for p, h, k, w in zip(*r)] for r in zip(u, v, pad, e)]); L.grid(X, worn(QUILT, X, 6, .14) * (.50 + .52 * pad * (.6 + .4 * e))[..., None], .2)
    for s in (-1, 1): L.tube([on(s * .335, h, .034)[0] for h in np.linspace(1.335, .80, 16)], .0052, RED_ * .34, .4, 6); [L.ball(on(s * .335, h, .036)[0], (.0085, .0075, .0085), RED_ * .5, .5, 6) for h in np.linspace(1.33, .81, 8)]      # the thin dark cords
    def clasp(t, h, r=.034):
        p, nn = on(t, h, .028); turn_tube(L, p, nn, ((0, r * .92), (.006, r), (.014, r), (.018, r * .84), (.016, r * .74), (.021, r * .60), (.030, r * .22), (.034, r * .10)), RED_, .75, 22); L.tube([p + nn * .034 + v3_(0, r * .30, 0), p + nn * .034 - v3_(0, r * .30, 0)], .0045, RED_ * .6, .6, 6)
    for t, hs in ((0, (1.385, 1.245, 1.115, .985, .855)), (.64, (1.245, 1.115, .985)), (-.64, (1.245, 1.115, .985))):
        L.tube([on(t, h, .034)[0] for h in np.linspace(max(hs) + .07, min(hs) - .06, 14)], .0062, RED_ * .72, .5, 6); [L.ball(on(t, h - .055, .036)[0], (.011, .008, .011), RED_ * .8, .6, 6) for h in hs]; [clasp(t, h) for h in hs]
    # the belt under it, and a sash
    band(L, [(q, .775 - .014 * math.cos(q)) for q in np.linspace(-math.pi, math.pi, 17)], .055, COWL * 1.6, .018, .016, n=60)
    # the cowl: black cloth from under the helmet onto the shoulders
    m, n = 40, 110; t = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; r = .104 + .118 * t ** 1.7 + .010 * np.sin(a * 6 + 7 * t + 1) * t + .006 * np.sin(t * 22 + 2 * np.sin(a * 2)); h = 1.640 - .170 * t ** .85 - .050 * t * np.cos(a) * -1 * (np.cos(a) < 0); Q = np.stack([np.sin(a) * r * 1.18, h * np.ones_like(a), .012 - np.cos(a) * r * .92], -1); L.grid(Q, worn(COWL, Q, 3) * (1 + .5 * np.sin(t * 22 + 2 * np.sin(a * 2)) * .4)[..., None], .12, True)
    return L

def helmet():                                                   # around the middle of his head
    L = Lumps(); R, B, Y0 = .128, -.150, .030; m, n = 170, 300; s = np.linspace(0, 1, m); q = np.where(s < .5, s / .5, 1.0); y = np.where(s < .5, Y0 + R * 1.10 * np.cos(q * math.pi / 2), Y0 + (B - Y0) * (s - .5) / .5); r = np.where(s < .5, R * np.sin(q * math.pi / 2), R * (1 + .02 * (s - .5) / .5)); r = np.maximum(r, 1e-4); y, r = y[:, None], r[:, None]; a = np.arange(n)[None] * 2 * math.pi / n
    X, Z = np.sin(a) * r, -np.cos(a) * r * 1.04; CX, CY, HW, HH = .0600, -.042, .0260, .076; ax = np.abs(X); dy = np.maximum(np.abs(y - CY) - (HH - HW), 0); d = np.hypot(ax - CX, dy) - HW; hole = (d < 0) & (Z < 0); k = np.where(Z < 0, np.clip(-d / .006, 0, 1), 0); g = 1 - .30 * k; seam = np.exp(-((y - .012) / .0022) ** 2) * np.ones_like(a); g = g - .012 * seam
    P = np.stack([X * g, y * np.ones_like(a), Z * g], -1); col = worn(RED_, P * 1.5, 5, .07) * (1 - .45 * seam - .22 * np.clip((-.02 - y) / .13, 0, 1) - .30 * (np.exp(-((d - .012) / .010) ** 2) * (Z < 0)))[..., None]; scratch = (rough3(P * 3.1, 9) > .72) & (y > -.13); col = np.where(scratch[..., None], col * .62, col); col[hole] = BLACK; L.grid(P, col, .62, True)
    sf = lambda x, h, o=0.: v3_(x, h, -math.sqrt(max(1e-4, (R * 1.012) ** 2 - x * x)) * 1.04 - o)
    for s in (-1, 1):                                           # the slots' bronze frames
        t = np.linspace(0, 2 * math.pi, 45); path = lambda w: [(s * CX + w * math.cos(q), CY + math.copysign(HH - HW, math.sin(q)) + w * math.sin(q) if abs(math.sin(q)) > 1e-6 else CY) for q in t]
        L.tube([sf(x, h, .001) for x, h in path(HW + .0045)], .0072, BRONZE, .85, 8); L.tube([sf(x, h, -.005) for x, h in path(HW - .0010)], .0048, BRONZE * .45, .6, 8)
        L.ball((s * .134, -.050, .010), (.017, .021, .021), KNOB, .8, 12); L.tube([v3_(s * .120, -.050, .010), v3_(s * .140, -.050, .010)], .012, BRONZE * .6, .6, 10)
    L.tube([v3_(math.sin(q) * R * 1.035, B + .004, -math.cos(q) * R * 1.035 * 1.04) for q in np.linspace(0, 2 * math.pi, 49)], .0085, RED_ * .82, .6, 8)      # its rim
    [L.ball(sf(x, h, .000) * v3_(1, 1, .93), (z, z, .003), v3_(1, .5, .1), LAMP_H, 8) for x, h, z in ((-.066, -.030, .0060), (-.050, -.030, .0040), (-.064, -.088, .0070), (.058, -.040, .0050))]      # what looks out of there
    L.ball((0, -.12, 0), (.112, .035, .112), BLACK, 0, 12); return L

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
        # the cuff: scales in rows, over each other
        x = unit(np.cross(d, v3_(0, 1, .1))); y = np.cross(d, x); mm, nn = 64, 132; v = np.linspace(0, 1, mm)[:, None]; u = np.arange(nn)[None] / nn; rows = v * 6.5; k = np.floor(rows); lat = np.abs(((u * 13 + .5 * (k % 2)) % 1) - .5) * 2; fr = rows - k; tip = 1 - .55 * lat ** 2; over_ = fr < tip; hh = np.where(over_, fr / tip, .15) * .011; shade = np.where(over_, .62 + .5 * (fr / tip) - .35 * lat ** 5, .35); rr = np.interp(v, [0, .15, .85, 1], [.090, .092, .070, .062]) + hh; c0, c2 = e + d * FA * .42, w - d * .008; an = u * 2 * math.pi
        Q = c0 + (c2 - c0) * v[..., None] + (np.cos(an) * rr)[..., None] * x + (np.sin(an) * rr)[..., None] * y; L.grid(Q, worn(SCALE, Q, 5, .10) * shade[..., None], .35, True); L.tube([w - d * .03, w + d * .004], [.060, .050], GLOVE, .4, 14); turn_tube(L, c0 + d * .002, -d, ((0, .098), (.012, .080)), BLACK * 3, .1, 24)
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
