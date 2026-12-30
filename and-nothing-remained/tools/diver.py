# The mine diver: a man in a baggy canvas diving suit, a copper helmet with portholes, two air tanks, lead on his belt, and a naval mine on a pole.
# tools/sprites.py runs this when it is told "diver". Same axes as the soldier: y up, his feet at 0, facing -z, his right hand on +x. The hands and the boots are multiplayer64's own.
# Buried he is the pose "up", held under the ground by the game. "muzzle" is where the mine is: that's how the game knows what you hit.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
_w = open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(); exec(_w[_w.index('def rotx'):_w.index('# ---- the trunk, upright')])      # and what the iron warden is
FIST, PALM, BOOT, LAMP_H, K_, S_ = 59, 60, 61, 9.0, 1.06, 1.14
CANVAS, COPPER, GREEN, LEATHER, LEAD, IRON, RUST, BLACK = v3_(.365, .300, .200), v3_(.400, .245, .125), v3_(.165, .290, .240), v3_(.215, .120, .070), v3_(.250, .252, .262), v3_(.105, .105, .108), v3_(.260, .130, .070), v3_(.016, .015, .015)
RIVET = COPPER * 1.35
TY = [.78, .90, 1.02, 1.16, 1.30, 1.42, 1.50, 1.58]; TX = [.200, .215, .205, .222, .246, .232, .175, .100]; TZ = [.165, .175, .168, .180, .186, .165, .135, .100]; TC = [0, 0, 0, -.004, -.004, 0, .004, .004]
exec(_w[_w.index('def on('):_w.index('def trunk')])             # places on the trunk, straps, buckles, studs
exec(_w[_w.index('def limb_'):_w.index('def gun_at')]); exec(_w[_w.index('def hand_at'):_w.index('SHX, SHY')]); exec(_w[_w.index('def stride'):_w.index('HOLD = dict')])
def metal(Q, col, seed, green=.72): k = np.clip((rough3(np.asarray(Q) * .55, seed) + .5 * rough3(np.asarray(Q) * 1.7, seed + 3) - .06) * 2.2, 0, green)[..., None]; return worn(col, Q, seed, .20) * (1 - k) + GREEN * k      # copper that has been in the sea
def ring(L, c, d, R, r, col, shine=.7, n=28):
    d = unit(np.array(d, float)); x = unit(np.cross(d, (0, 1, .13))); y = np.cross(d, x); a = np.linspace(0, 2 * math.pi, n + 1); L.tube([np.array(c, float) + (x * math.cos(q) + y * math.sin(q)) * R for q in a], r, col, shine, 8)

def trunk():
    L = Lumps(); m, n = 90, 110; y = np.linspace(.78, 1.58, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; rx, rz, c = [soft(TY, q, y) for q in (TX, TZ, TC)]; f = .010 * np.sin(y * 42 + 3 * np.sin(a * 2 + 1)) + .008 * np.sin(a * 7 + 5 * np.sin(y * 7)); Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - np.cos(a) * (rz + f)], -1); L.grid(Q, worn(CANVAS, Q, 1) * (1 + 13 * f)[..., None], .12, True)
    # the copper collar plate on his shoulders, its rim bolted down
    m, n = 40, 120; t = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; h = 1.590 - .040 * t - .215 * t ** 2.2 + .070 * t ** 2 * np.abs(np.sin(a)) ** 2; X = np.sin(a) * (.112 + .172 * t ** .75); Z = .004 - np.cos(a) * (.112 + .098 * t ** .8); Q = np.stack([X, h * np.ones_like(a), Z], -1); L.grid(Q, metal(Q, COPPER, 3), .7, True); L.tube([Q[-1, i % n] for i in range(0, n + 1, 3)], .0125, RIVET * .85, .7, 8)
    [stud(L, Q[-5, i] * v3_(1.03, 1, 1.03) + v3_(0, .010, 0), .0125, RIVET) for i in range(5, n, 10)]
    p = v3_(0, 1.375, -.222); L.tube([p, p + v3_(0, -.006, -.030)], .054, RIVET * .8, .8, 22); L.tube([p + v3_(0, -.006, -.026), p + v3_(0, -.007, -.036)], .044, v3_(.62, .58, .46), .5, 22); strip(L, [p + v3_(-.004, -.012, -.040), p + v3_(.022, .022, -.040)], [v3_(0, 0, -1)] * 2, .007, .003, BLACK, .1)      # a gauge
    # straps, and the belt with the lead on it
    for s in (-1, 1): band(L, [(s * .46, 1.36), (s * .50, 1.20), (s * .55, .96)], .042, LEATHER, .014, .018); buckle(L, s * .51, 1.15, .028, .020, .036); band(L, [(s * 2.55, 1.40), (s * 2.6, 1.2), (s * 2.7, .96)], .042, LEATHER, .014, .012)
    band(L, [(q, .945) for q in np.linspace(-math.pi, math.pi, 17)], .072, LEATHER * .85, .018, .020, n=60); buckle(L, 0, .945, .040, .032, .044)
    for q in (.46, .92, 1.38, 1.95, -.46, -.92, -1.38, -1.95): p, nn = on(q, .940, .046); A = roty(-q); block(L, p, (.040, .050, .024), LEAD, A, .4, .22); [stud(L, p + nn * .026 + v3_(0, s * .030, 0), .007, LEAD * 1.5) for s in (-1, 1)]
    for s in (-1, 1): band(L, [(s * .10, .90), (s * .55, .83), (s * 1.3, .80)], .034, LEATHER * .9, .012, .024)
    # two tanks on his back, a manifold, a hose round to each side of the helmet
    for s in (-1, 1):
        c = v3_(s * .098, 0, .268); L.tube([c + v3_(0, h, 0) for h in (.985, .990, 1.010, 1.050, 1.430, 1.470, 1.492, 1.500)], [.030, .055, .076, .086, .086, .074, .048, .020], metal(np.zeros((1, 3)), COPPER * .62, 2)[0], .6, 22); [ring(L, c + v3_(0, h, 0), (0, 1, 0), .088, .011, IRON * 1.6, .6) for h in (1.10, 1.38)]; L.tube([c + v3_(0, 1.495, 0), c + v3_(0, 1.545, 0)], .020, RIVET, .8, 10)
        q = np.linspace(0, 1, 16)[:, None]; A, B, C_, D = [np.array(k, float) for k in ((s * .098, 1.535, .268), (s * .230, 1.640, .260), (s * .270, 1.690, .070), (s * .150, 1.700, .010))]; H = (1 - q) ** 3 * A + 3 * q * (1 - q) ** 2 * B + 3 * q * q * (1 - q) * C_ + q ** 3 * D; L.tube(H, [.020 + .003 * (i % 2) for i in range(16)], BLACK * 4, .3, 10)
    L.tube([v3_(-.13, 1.545, .268), v3_(.13, 1.545, .268)], .016, RIVET * .9, .8, 10); block(L, v3_(0, 1.22, .215), (.150, .190, .022), LEATHER * .8, None, .3); L.tube([v3_(0, 1.545, .268), v3_(0, 1.545, .320)], .009, RIVET, .8, 8); ring(L, v3_(0, 1.545, .322), (0, 0, 1), .026, .006, RUST * 1.6, .6, 14)
    return L

def helmet():                                                   # around the middle of his head
    L = Lumps(); m, n = 60, 90; s = np.linspace(0, 1, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; e = np.minimum(s / .62, 1); u = np.clip((s - .62) / .38, 0, 1); r = np.where(s < .62, .172 * np.sin(e * math.pi / 2), .172 - .030 * u ** 1.5); y = np.where(s < .62, .015 + .178 * np.cos(e * math.pi / 2), .015 - .165 * u); dent = 1 - .012 * np.maximum(0, rough3(np.stack([np.sin(a) * .1 * np.ones_like(s), y * np.ones_like(a), np.cos(a) * .1 * np.ones_like(s)], -1), 4)); r = np.maximum(r, 1e-4)
    Q = np.stack([np.sin(a) * r * dent, y * np.ones_like(a), -np.cos(a) * r * dent * 1.03], -1); L.grid(Q, metal(Q, COPPER * 1.05, 7), .75, True); ring(L, (0, -.146, 0), (0, 1, 0), .150, .017, RIVET * .85, .75, 40); [L.ball(v3_(math.sin(q) * .166, -.140, -math.cos(q) * .166), (.012, .014, .012), RIVET, .8, 6) for q in np.arange(12) * math.pi / 6 + .2]
    a_ = np.linspace(-1.55, 1.55, 24); L.tube([v3_(0, .015 + .182 * math.cos(q), .182 * math.sin(q)) for q in a_], .0075, RIVET * .8, .7, 8)      # the seam over the top
    for az, el, R in ((0, .02, .070), (1.02, .02, .050), (-1.02, .02, .050), (0, .92, .034)):
        d = v3_(math.sin(az) * math.cos(el), math.sin(el), -math.cos(az) * math.cos(el)); c = v3_(0, .015, 0) + d * .160; L.tube([c - d * .01, c + d * .024], R * 1.02, COPPER * .8, .7, 26); ring(L, c + d * .024, d, R, .0125, RIVET, .85); L.tube([c + d * .018, c + d * .026], R * .90, BLACK, .9, 24)
        x = unit(np.cross(d, (0, 1, .13))); y_ = np.cross(d, x)
        if az == 0 and el < .5: L.tube([c + d * .024, c + d * .0295], R * .56, v3_(1, .7, .2), LAMP_H, 20)      # a lamp burns in there
        [stud(L, c + d * .030 + (x * math.cos(q) + y_ * math.sin(q)) * R, .0065, RIVET * 1.1) for q in np.arange(6) * math.pi / 3 + .3]
        if el < .5: [L.tube([c + d * .034 + (x * k - y_ * R) * 1.0, c + d * .042 + x * k, c + d * .034 + x * k + y_ * R], .0055, RIVET * .8, .7, 6) for k in ((-R * .42, R * .42) if az else (-R * .70, R * .70))]      # bars over the glass
    L.tube([v3_(0, .185, .02), v3_(0, .225, .02)], .040, RIVET * .8, .8, 18); L.tube([v3_(0, .222, .02), v3_(0, .232, .02), v3_(0, .246, .02)], [.056, .056, .030], COPPER * .9, .7, 18); L.ball((0, .250, .02), (.014, .010, .014), RIVET, .8, 8)
    for s_ in (-1, 1): L.tube([v3_(s_ * .150, -.030, .020), v3_(s_ * .196, -.036, .024)], .030, RIVET * .75, .8, 14); L.tube([v3_(s_ * .190, -.035, .024), v3_(s_ * .204, -.037, .025)], .021, IRON * 2, .6, 12)
    return L

def mine():                                                     # around its middle, the pole comes in from below
    L = Lumps(); R = .225; t, a = np.meshgrid(np.linspace(0, math.pi, 50), np.arange(80) * 2 * math.pi / 80, indexing='ij'); D = np.stack([np.sin(t) * np.cos(a), np.cos(t), np.sin(t) * np.sin(a)], -1); k = np.clip((rough3(D * .16, 2) + .4 * rough3(D * .5, 5) - .10) * 1.8, 0, .85)[..., None]; L.grid(D * R, worn(IRON * 1.25, D * .3, 2, .25) * (1 - k) + RUST * k, .45, True)
    ring(L, (0, 0, 0), (0, 1, 0), R + .002, .0135, IRON * 1.7, .5, 48); [L.ball(v3_(math.cos(q) * (R + .008), .026, math.sin(q) * (R + .008)), (.009, .009, .009), IRON * 2.4, .6, 6) for q in np.arange(16) * math.pi / 8]
    for el, n, o in ((.62, 5, .3), (-.42, 6, 0), (1.571, 1, 0)):      # the horns
        for q in np.arange(n) * 2 * math.pi / n + o: d = v3_(math.cos(q) * math.cos(el), math.sin(el), math.sin(q) * math.cos(el)); L.tube([d * (R - .01), d * (R + .014)], .038, IRON * 1.9, .5, 12); L.tube([d * (R + .008), d * (R + .070)], [.021, .017], LEAD * 1.25, .6, 10); L.ball(d * (R + .070), (.0185, .0185, .0185), RIVET * .95, .85, 8)
    L.tube([v3_(0, -R - .075, 0), v3_(0, -R - .010, 0), v3_(0, -R + .03, 0)], [.030, .050, .085], IRON * 1.8, .5, 16); return L

SCENE = {}
SHX, SHY, UA, FA, THI, SHN, HIP, LONG = .222, 1.440, .315, .300, .420, .420, .900, 1.72      # LONG: from the end of the pole to the middle of the mine
def make(anim, idx, **o): return dict(gun='diver', anim=anim, idx=idx, eyes=False, muzzle=[0, 0, 0], eye=[0, 1.8, -.2], fwd=[0, 0, -1], **o)
POSE = [make('up', 0, pole=((.0, .80, -.36), 0, 1.50), grips=(.26, .60))]
for k in range(8):                                              # two strides while the mine goes from side to side once
    q = math.sin(k * math.pi / 4); r, l = stride(k % 4, .36, .24); POSE.append(make('run', k, legs=(r, l), drop=(.07, .015, .07, .015)[k % 4], lean=.30, tw=.30 * q, sway=.02 * q, nod=-.04, tilt=.10 * q, pole=((.075, .99, -.13), .62 * q, .52), grips=(.14, .50)))
POSE += [make('die', 0, lean=-.20, nod=-.25, tilt=.18, tw=-.25, drop=.10, legs=((.10, 0, 0), (-.20, .02, -.3)), pole=((.10, 1.00, -.20), -.45, .95), grips=(.14, .46)),
         make('die', 1, lean=.10, nod=.20, tilt=.22, tw=-.10, hip=.52, kneel=True, pole=((.09, .70, -.25), -.30, .62), grips=(.14, .50)),
         make('die', 2, lean=.55, nod=.35, tilt=.15, tw=-.05, hip=.50, kneel=True, pole=((.08, .56, -.42), -.20, .24), grips=(.14, .48)),
         make('die', 3, lean=.95, nod=.30, tilt=.10, tw=0., hip=.46, kneel=True, pole=((.07, .36, -.52), -.12, -.035), grips=(.14, .46))]

soldier_body = body
def body(P):
    if 'made' in P: return P['made']
    if not SCENE: SCENE['trunk'], SCENE['helmet'], SCENE['mine'] = trunk(), helmet(), mine()
    L = Lumps(); kn = P.get('kneel', False); lean, tw, sway = P.get('lean', 0), P.get('tw', 0), P.get('sway', 0); hip = v3_(sway, P.get('hip', HIP - P.get('drop', 0)), .06 if kn else 0); R = rotx(-lean) @ roty(-tw); tr = lambda p: R @ (np.array(p, float) - v3_(0, HIP, 0)) + hip
    turned(L, SCENE['trunk'], R, hip - R @ v3_(0, HIP, 0)); hr = rotx(-lean * .45 - P.get('nod', 0)) @ roty(-tw * .4) @ rotz(-P.get('tilt', 0)); hc = tr((0, 1.565, 0)) + hr @ v3_(0, .150, -.004); turned(L, SCENE['helmet'], hr, hc); parts = []
    for sd, i in ((1, 0), (-1, 1)):                              # the legs: wide canvas, gathered into the boots
        h = hip + rotx(-lean * .3) @ v3_(sd * .105, -.03, .0)
        if kn: foot = v3_(sd * .17, .100, .47); knee = v3_(sd * .19, .110, .02); A = (roty(-sd * .15) @ rotx(-1.35)).T * 1.26
        else: f = P['legs'][i] if 'legs' in P else (.03 * sd, 0, 0); foot = v3_(sd * .125 + sway * .3, .094 + f[1], -f[0]); knee, foot = limb_(h, foot, THI, SHN, v3_(sd * .22, 0, -1)); A = (roty(-sd * .14) @ rotx(f[2])).T * 1.26
        A[0] *= sd; parts.append((BOOT, np.vstack([A, foot]))); toe = lambda p: np.array(p, float) @ A * v3_(1, 1, 1) + foot
        L.ball(toe((0, -.030, -.125)), (.052, .040, .062), metal(np.zeros((1, 3)), COPPER * .75, 5)[0], .7, 12)
        pipe(L, [h + v3_(0, .05, 0), h * .5 + knee * .5, knee], [.130, .140, .112], CANVAS * .96, 1 + i, .034); d = unit(foot - knee); pipe(L, [knee - d * .04, knee * .5 + foot * .5, foot - d * .06], [.112, .122, .080], CANVAS * .92, 3 + i, .036); up = -d
        for o, w in ((.075, .040), (.135, .030)): c = foot + up * o; x = unit(np.cross(d, v3_(0, .1, 1))); y = np.cross(d, x); a = np.linspace(0, 2 * math.pi, 19); e = [x * math.cos(q) + y * math.sin(q) for q in a]; strip(L, [c + q * .088 for q in e], e, w, .012, LEATHER * .9, .4)
        f_ = unit(np.cross(d, v3_(1, 0, 0))); f_ = f_ if f_[2] < 0 else -f_; f_ = v3_(0, -1, 0) if kn else f_; block(L, knee + f_ * .085, (.060, .070, .030), LEATHER * 1.1, np.stack([np.cross(d, f_), -d, f_], 1), .25, .5)      # a patch on the knee
    # the pole, both hands round it, and the mine at its end
    B, yaw, el = P['pole']; B = np.array(B, float) + v3_(sway, 0, 0); d = roty(-yaw) @ v3_(0, math.sin(el), -math.cos(el)); M = B + d * LONG
    if kn: M[1] = max(M[1], .262); d = unit(M - B); M = B + d * LONG
    x = unit(np.cross(d, v3_(0, 0, 1) if abs(d[1]) > .9 else v3_(0, 1, 0))); turned(L, SCENE['mine'], np.stack([x, d, np.cross(x, d)], 1), M); L.tube([B - d * .16, B - d * .10, B - d * .05], [.002, .016, .020], IRON * 2, .6, 12)
    L.tube([B - d * .06, B + d * .72], .0215, COPPER * .70, .7, 14); L.tube([B + d * .70, B + d * 1.12], .0185, COPPER * .85, .75, 14); L.tube([B + d * 1.10, M - d * .24], .0155, RIVET * .8, .8, 14)
    for q in (.72, 1.12): L.tube([B + d * (q - .025), B + d * (q + .020)], .030, IRON * 1.8, .6, 14); L.ball(B + d * q + x * .038, (.014, .014, .014), RIVET, .8, 8)
    for sd, g, b in ((1, P['grips'][0], (.62, -.35, .75)), (-1, P['grips'][1], (-.70, -.45, .55))):
        sh = tr((sd * SHX, SHY, .005)); G = B + d * g; b = R @ np.array(b, float); b = unit(b - d * (b @ d)); part, wr = hand_at(FIST, G, b, -d, sd); parts.append(part); e, w2 = limb_(sh, wr, UA, FA, R @ v3_(sd * .9, -.9, .25)); P.setdefault('miss', []).append(round(float(np.linalg.norm(w2 - wr)), 3)); u = unit(wr - e)
        pipe(L, [sh - v3_(sd * .03, -.01, 0), sh * .5 + e * .5, e], [.112, .108, .092], CANVAS, 5 + sd, .036); pipe(L, [e - u * .03, e * .5 + wr * .5, wr - u * .035], [.092, .100, .064], CANVAS * .97, 8 + sd, .036); L.tube([wr - u * .075, wr - u * .070, wr - u * .015, wr + u * .006], [.050, .066, .056, .046], LEATHER * .8, .4, 18); ring(L, wr - u * .045, u, .063, .007, RIVET * .8, .7, 18)
    V, N, C, H, Q, T, E = soldier_body(dict(parts=parts, eyes=False)); g = C.mean(1, keepdims=True); hands = np.concatenate([np.full(len(PART[m_][3]) * 3, m_ == FIST) for m_, _ in parts]); C = np.where(hands[:, None], (g * .55 + .05) * v3_(1.15, .80, .58), (g * .50 + .045) * v3_(1.10, .85, .68)); at = len(V)
    V = np.vstack([V] + L.V); T = np.vstack([T] + [t_ + at for t_ in L.T]); C = np.clip(np.vstack([C] + L.C), 0, 1); H = np.concatenate([H] + L.H); Q = V.copy(); E = (H > 5).astype(int); H = np.minimum(H, 1); lo = V[:, 1] < .008; V[lo, 1] = .008 + (V[lo, 1] - .008) * .05
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12); V = V * K_
    P['eye'] = [float(q) * K_ for q in hc + hr @ v3_(0, .015, -.17)]; P['fwd'] = [float(q) for q in hr @ v3_(0, 0, -1)]; P['muzzle'] = [float(q) * K_ for q in M]; P['hands'] = [m_[1][3] * K_ for m_ in parts if m_[0] == FIST]
    P['made'] = [V, N, C, H, Q, T, E]; print('BUILT', P['anim'], P['idx'], 'corners', len(V), 'high', round(float(V[:, 1].max()), 2), 'mine', [round(q, 2) for q in P['muzzle']], 'arms miss by', P.get('miss'), flush=True); return P['made']

def diver_tests():                                              # every pose, then his helmet, his chest, his hands and the mine, and as big as he is in the game
    cam, mats = studio(); t0 = time.time(); rows = []; VS = ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20))
    for P in POSE: dress(P, mats); rows.append([over(shoot(cam, P, e, z, 3.3, P['mid'])[::3, ::3]) for e, z in VS])
    print('SECONDS EACH', (time.time() - t0) / len(POSE) / 7, flush=True); save('test_diver0', grid(rows[:5])); save('test_diver1', grid(rows[5:9])); save('test_diver2', grid(rows[9:])); r = []; by = {p['anim'] + str(p['idx']): p for p in POSE}
    hd = lambda q, i: tuple(by[q]['hands'][i])
    for q, m, w, vs in (('run0', None, .70, ((0, 0), (0, 40), (5, 90), (25, 325))), ('up0', (0, 1.35, 0), 1.3, ((0, 0), (5, 45), (5, 180), (5, 300))), ('run2', hd('run2', 0), .50, ((0, 0), (0, 90), (0, 270), (50, 30))), ('run2', hd('run2', 1), .50, ((0, 0), (0, 90), (0, 270), (50, 330))), ('up0', hd('up0', 0), .50, ((0, 0), (0, 90), (0, 270), (50, 30))), ('die3', hd('die3', 1), .60, ((0, 0), (0, 90), (0, 270), (50, 30)))): dress(by[q], mats); r.append([over(shoot(cam, by[q], e, z, w, m or by[q]['eye'])[::2, ::2]) for e, z in vs])
    save('test_diver_close', grid(r)); r = []
    for q in ('up0', 'run2', 'die3'):
        dress(by[q], mats); o = []
        for e, z in ((0, 0), (0, 45), (0, 180), (0, 270)): a = over(shoot(cam, by[q], e, z)).reshape(NS, SS, NS, SS, 3).mean((1, 3)); o.append(np.repeat(np.repeat(a, 2, 0), 2, 1))
        r.append(o)
    save('test_diver_size', grid(r))
