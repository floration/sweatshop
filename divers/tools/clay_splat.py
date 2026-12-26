# Hitting the ground without a canopy, as stop motion: his own clay from the other poses, pressed flat, and what gets squeezed out of him.
# clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- splat [draft] [poses:splata]        pictures of every frame, left to right: from the side, from above, three quarters
#   blender -b -P tools/clay_diver.py -- sprites poses:splata,splatb,splatc  then pack, like the rest
# No sculpting here: every frame takes the finished meshes and moves their points. The ground is y = 0 and he hits it at z = 0, the
# game puts that on the spot where he hit, with y along the slope's normal and z the way he was going.
# splata: flat on his belly. splatb: head first, he folds up from the head on and falls over. splatc: on his back.
FLAT = [  # H how thick he is left, rel how much of his shape still shows, S wider, W how far his sides bulge out, lift: arms and legs still up, ooze, crown: how high it is thrown, down: how much what hung in the air has come down
    dict(H=.200, rel=.62, S=1.02, W=.010, lift=.16, ooze=.00, crown=0),
    dict(H=.110, rel=.26, S=1.10, W=.024, lift=.36, ooze=.42, crown=.16, down=.4),
    dict(H=.062, rel=.10, S=1.20, W=.040, lift=.13, ooze=.80, crown=.34, down=.9),
    dict(H=.050, rel=.07, S=1.25, W=.046, lift=.00, ooze=1.0, crown=.13, down=1),
    dict(H=.125, rel=.24, S=1.15, W=.034, lift=.09, ooze=1.0, crown=0, down=.95),
    dict(H=.072, rel=.13, S=1.20, W=.040, lift=.00, ooze=1.0, crown=0, down=1),
    dict(H=.092, rel=.19, S=1.18, W=.036, lift=.00, ooze=1.0, crown=0, down=1)]
HEAD = [  # d: how much of him is folded up, K how high that part stays, G how much wider it gets, fall: degrees, H and rel once he lies
    dict(d=.26, K=.17, G=.45, fall=0, ooze=.10, crown=.04),
    dict(d=.80, K=.20, G=.95, fall=0, ooze=.50, crown=.20),
    dict(d=1.25, K=.17, G=1.35, fall=0, ooze=.85, crown=.34),
    dict(d=1.40, K=.13, G=1.60, fall=4, ooze=1.0, crown=.12),
    dict(d=.98, K=.26, G=1.10, fall=16, ooze=1.0, crown=0),
    dict(d=.90, K=.22, G=1.15, fall=52, ooze=1.0, crown=0),
    dict(d=.86, K=.18, G=1.20, fall=90, ooze=1.0, crown=0, H=.085, rel=.16, S=1.05, W=.026, down=1),
    dict(d=.86, K=.18, G=1.18, fall=90, ooze=1.0, crown=0, H=.115, rel=.24, S=1.03, W=.018, down=1)]
SPLATS = [('splata', FLAT, 'box', 5), ('splatb', HEAD, 'track', 11), ('splatc', FLAT, 'back', 23)]
SPL0 = FIRST + len(AERO); SPLNAMES = [(n, i) for n, L, _, _ in SPLATS for i in range(len(L))]; AERO = AERO + [f'{n}_{i}' for n, i in SPLNAMES]; ALL = FIRST + len(AERO)
DO = [int(k) for a in ARGS if a.startswith('frames:') for k in a[7:].split(',')] or ([FIRST + i for i, n in enumerate(AERO) if n in _p or n.split('_')[0] in _p] if _p else list(range(ALL)))

_was = {}
def whole(pose):                                   # everything he is made of in that pose, as one mesh lying on his belly, and which way each point faces, smoothed over
    if pose in _was: return _was[pose]
    _was.clear(); at = {'box': 0, 'track': FRAMES - 1}; _aero_setpose(at[pose] if pose in at else FIRST + AERO.index(pose)); P, F, C = [], [], []; n = 0
    for name, M in _aero_pieces():
        z = np.load(os.path.join(OBJ, name + '.npz')); M = np.array(M); P.append(z['p'] @ M[:3, :3].T + M[:3, 3]); F.append(z['f'] + n); C.append(z['c']); n += len(z['p'])
    P, F, C = np.vstack(P).astype(np.float64), np.vstack(F), np.vstack(C); N = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); V = np.zeros_like(P)
    def gather(v): return np.stack([sum(np.bincount(F[:, k], v[:, a], len(P)) for k in range(4)) for a in range(3)], 1)
    V = gather(N); V /= np.maximum(np.linalg.norm(V, axis=1, keepdims=True), 1e-9)
    for _ in range(14): V = gather(V[F].mean(1)); V /= np.maximum(np.linalg.norm(V, axis=1, keepdims=True), 1e-9)
    P[:, 2] -= 1.1; _was[pose] = (P, F, C, V); return _was[pose]
def soft(x, k): return k * np.logaddexp(0, x / k)
def turned(v, a, x=0.):                            # around the x axis
    c, s = np.cos(np.radians(a)), np.sin(np.radians(a)); return np.stack([v[:, 0], v[:, 1] * c - v[:, 2] * s, v[:, 1] * s + v[:, 2] * c], 1)
def beneath(P):                                     # how far above the ground the underside of him is, over every point's spot
    st = .03; lo = P[:, [0, 2]].min(0) - .15; ij = np.floor((P[:, [0, 2]] - lo) / st).astype(int); n = ij.max(0) + 6; g = np.full(n, 9.); np.minimum.at(g, (ij[:, 0], ij[:, 1]), P[:, 1])
    for _ in range(2): g = np.minimum.reduce([np.roll(g, (a, b), (0, 1)) for a in (-1, 0, 1) for b in (-1, 0, 1)])
    w = (g < 9).astype(float); g = np.where(g < 9, g, 0)
    for _ in range(3): g = sum(np.roll(g, (a, b), (0, 1)) for a in (-1, 0, 1) for b in (-1, 0, 1)); w = sum(np.roll(w, (a, b), (0, 1)) for a in (-1, 0, 1) for b in (-1, 0, 1))
    g = g / np.maximum(w, 1e-9); f = (P[:, [0, 2]] - lo) / st - .5; i = np.floor(f).astype(int); f = f - i; return sum(g[i[:, 0] + a, i[:, 1] + b] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) for a in (0, 1) for b in (0, 1))
def press(P, V, q):                                # flat onto the ground
    r = np.hypot(P[:, 0], P[:, 2]); H = q['H']; out = P.copy(); y = P[:, 1]
    if q.get('down'): y = np.maximum(y - q['down'] * beneath(P), 0)
    out[:, 1] = H * (1 - np.exp(-np.maximum(y, 0) / H)) + q['rel'] * y + q.get('lift', 0) * np.clip((r - .30) / .75, 0, 1.2) ** 1.6 * (1 + .25 * np.sin(np.arctan2(P[:, 0], P[:, 2]) * 3 + 1))
    out[:, [0, 2]] *= q['S']; out[:, [0, 2]] += V[:, [0, 2]] * q['W'] * (.45 + .55 * np.exp(-out[:, 1:2] / .06)); return out
_ref = {}
def splatpoints(k):
    name, i = SPLNAMES[k - SPL0]; P, F, C, q, seed = bodypoints(name, i); M = [(P, F, C)]
    if q['ooze'] <= 0: return M
    if i >= 2 and name not in _ref: p, _, c, _, _ = bodypoints(name, 3); _ref[name] = p, c          # what is squeezed out sticks where it landed: from the crown on it starts from his flattest moment
    return M + [ooze(*(_ref[name] if i >= 2 else (P, C)), q, seed)]
def bodypoints(name, i):
    _, L, pose, seed = next(s for s in SPLATS if s[0] == name); q = L[i]; P, F, C, V = whole(pose)
    if name == 'splatb':
        P, V = turned(P, 78), turned(V, 78); P[:, 1] -= P[:, 1].min(); y, d, K = P[:, 1], q['d'], q['K']; mid = np.array((0., P[y < .5, 2].mean())); fold = 1 / (1 + np.exp((y - d) / .07)); ax = np.array([[0., P[(y > a - .1) & (y < a + .1), 2].mean()] for a in np.linspace(.1, 1.7, 9)]); cz = np.interp(y, np.linspace(.1, 1.7, 9), ax[:, 1])
        s = 1 + q['G'] * fold * (.55 + .45 * np.exp(-y / .5)) + .10 * fold * np.sin(y * 26 + P[:, 0] * 4) * min(1, d); lean = (P[:, 2] - cz); out = np.stack([P[:, 0] * s, K * (1 - np.exp(-y / (K * 1.6))) + soft(y - d, .06) + .03 * fold * np.sin(P[:, 0] * 9 + seed) * q['G'], mid[1] * .5 + cz * .5 * (1 - fold) + mid[1] * .5 * fold + lean * s], 1)
        if q['d'] > .5: wide = fold > .5; b = np.zeros(len(out)); b[wide] = beneath(out[wide]); out[:, 1] = np.where(wide, np.maximum(out[:, 1] - b * np.clip((fold - .5) * 4, 0, 1) * .85, 0), out[:, 1])      # what is folded up sits on the ground with all of it
        a = q['fall']                              # the part that still stands bends over the way he was going. The feet arrive last
        if a:
            h = K * 1.1; up = np.maximum(out[:, 1] - h, 0); R = .16; th = np.radians(a); arc = np.minimum(up, R * th) / R; rest = np.maximum(up - R * th, 0); z = out[:, 2] - mid[1]; bz = R * (1 - np.cos(arc)) + rest * np.sin(arc); by = R * np.sin(arc) + rest * np.cos(arc); on = up > 0
            out[:, 2] = np.where(on, mid[1] + bz + z * np.cos(arc), out[:, 2]); out[:, 1] = np.where(on, h + by - z * np.sin(arc), out[:, 1])
            if a >= 90: t = np.clip(out[:, 2] - mid[1], 0, 1.2); out[:, 1] -= t * .22; out[:, 0] += np.tanh(out[:, 0] / .04) * .42 * np.clip(t - .10, 0, 1)      # his legs come down on the ground and apart
            out[:, 1] = soft(out[:, 1], .012)
        if 'H' in q: out = press(out - (0, 0, mid[1]), V, q) + (0, 0, mid[1])
        P = out
    else:
        if name == 'splatc': P, V = P * (-1, -1, 1), V * (-1, -1, 1)
        P = P - (0, np.percentile(P[:, 1], .3), 0); P = press(P, V, q)
    w = min(1, q['ooze'] * 1.2); lump = np.stack([noise(P * (1, 0, 1) + seed, 4.5, j) for j in range(3)], 1); P = P + lump * np.array((.020, .006, .020)) * w; P[:, 1] = np.maximum(P[:, 1], .002)
    C = C.copy(); C[:, 3] = np.clip(C[:, 3] + .12 * w, 0, 1); return P, F, C, q, seed
def ooze(P, C, q, seed):                           # the clay that is pushed out: a rim close around him and fingers of it beyond, in the colors of what is next to it
    st = .011; low = P[:, 1] < .16; X, K = P[low][:, [0, 2]], C[low]; lo = X.min(0) - .95; n = np.ceil((X.max(0) + .95 - lo) / st).astype(int); ij = np.round((X - lo) / st).astype(int); lin_ = ij[:, 0] * n[1] + ij[:, 1]; cnt = np.bincount(lin_, minlength=n[0] * n[1]); col = np.stack([np.bincount(lin_, K[:, a], n[0] * n[1]) for a in range(4)], 1) / np.maximum(cnt, 1)[:, None]
    I, J = np.mgrid[:n[0], :n[1]]; near = np.where(cnt.reshape(n) > 0, I * n[1] + J, -1); D = np.where(near >= 0, 0., 1e9); s = 128
    while s:                                       # the closest point of him, for every spot around
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                a, b = np.clip(I + di * s, 0, n[0] - 1), np.clip(J + dj * s, 0, n[1] - 1); c = near[a, b]; d = np.where(c >= 0, np.hypot(c // n[1] - I, c % n[1] - J), 1e9); m = d < D; D[m] = d[m]; near[m] = c[m]
        s //= 2
    D *= st; x, z = lo[0] + I * st, lo[1] + J * st; g = np.stack([x, 0 * x, z], -1).reshape(-1, 3); k = q['ooze']; rnd = np.random.default_rng(seed); mid = X.mean(0)
    sd = D - k * (.045 + .030 * np.clip(noise(g + seed, 5, 1), -1.4, 1.6).reshape(n)); T = np.zeros(n); far = 24
    for f in range(far):                           # each finger: thick where it leaves him, thin in the middle, a drop at its end
        a = (f + rnd.uniform(-.35, .35)) / far * math.tau; u = np.array((math.sin(a), math.cos(a))); long = rnd.choice([.12, .22, .34, .50], p=[.25, .35, .27, .13]) * rnd.uniform(.85, 1.15); fat = rnd.uniform(.8, 1.25); bend = rnd.uniform(-.12, .12)
        t = (X - mid) @ u; side = np.abs((X - mid) @ np.array((u[1], -u[0]))); w = side < .05
        if not w.any(): continue
        reach = t[w].max(); long *= 1 - .72 * np.clip((reach - .42) / .30, 0, 1); A = mid + u * (reach - .03); L = (long + .05) * k      # his helmet, hands and shoes already stick out: nothing long on the end of those
        r = (x - A[0]) * u[0] + (z - A[1]) * u[1]; e = (x - A[0]) * u[1] - (z - A[1]) * u[0] - bend * np.clip(r, 0, L) ** 2 / max(L, .01); v = np.clip(r / L, 0, 1); rad = fat * (.052 * (1 - v) ** 1.5 + .017 + .019 * np.exp(-((v - 1) / .16) ** 2)) * (.55 + .45 * k)
        c = np.hypot(e, r - v * L) - rad; h = np.clip(.5 + (sd - c) / .10, 0, 1); T = np.where(c < .06, np.maximum(T, v * np.clip(1 - c / .06, 0, 1)), T); sd = sd * (1 - h) + c * h - .05 * h * (1 - h)
    drops = []
    if k > .7:                                     # and a few drops that came off
        for _ in range(9): a = rnd.uniform(0, math.tau); u = np.array((math.sin(a), math.cos(a))); t = ((X - mid) @ u).max() + rnd.uniform(.22, .62) * k; r = rnd.uniform(.016, .036); p = mid + u * min(t, 1.38); sd = np.minimum(sd, np.hypot(x - p[0], z - p[1]) - r)
    inside = sd < 0; use = inside.copy(); use[1:] |= inside[:-1]; use[:-1] |= inside[1:]; use[:, 1:] |= inside[:, :-1]; use[:, :-1] |= inside[:, 1:]; use[0] = use[-1] = False; use[:, 0] = use[:, -1] = False
    gx, gz = np.gradient(sd, st); m = np.maximum(np.hypot(gx, gz), .5); edge = use & (sd > -st * .9); x, z = np.where(edge, x - gx / m * sd / m, x), np.where(edge, z - gz / m * sd / m, z); s2 = np.where(edge, 0, sd)
    e = .040; h = .034 * np.sqrt(np.clip(1 - (1 + np.maximum(s2, -e) / e) ** 2, 0, 1)) * (1 + .22 * noise(g + 7, 9, 2).reshape(n)); up = q['crown'] * (np.clip(D / .12, 0, 1) * .22 + T ** 1.3 * (.55 + .45 * np.sin(np.arctan2(x - mid[0], z - mid[1]) * 7 + seed)))
    num = np.full(n, -1); num[use] = np.arange(use.sum()); m = int(use.sum()); q4 = use[:-1, :-1] & use[1:, :-1] & use[1:, 1:] & use[:-1, 1:] & (inside[:-1, :-1] | inside[1:, :-1] | inside[1:, 1:] | inside[:-1, 1:]); a, b, c, d = (num[:-1, :-1][q4], num[:-1, 1:][q4], num[1:, 1:][q4], num[1:, :-1][q4]); top = np.stack([a, b, c, d], 1)
    base = np.stack([x[use], up[use] + .001, z[use]], 1); hi = base.copy(); hi[:, 1] += h[use]; co = col[near[use]].copy(); co[:, 3] = np.clip(co[:, 3] + .30, 0, .75); co[:, :3] *= (1 + .06 * noise(hi, 9, 0))[:, None]; return np.vstack([hi, base]), np.vstack([top, top[:, ::-1] + m]), np.clip(np.vstack([co, co]), 0, 1)

_aero_setpose, _aero_pieces, _box_ball, _box_dress = setpose, pieces, ball, dress;  _mesh = [None, None]
def meshof(i):
    if _mesh[0] != i: _mesh[1] = splatpoints(i); _mesh[0] = i
    return _mesh[1]
def setpose(i):
    global POSE, TAG, J
    if i < SPL0 or i >= SPL0 + len(SPLNAMES): return _aero_setpose(i)
    meshof(i); POSE, TAG, J = i, '_' + AERO[i - FIRST], {'free': 0., 'com': np.array((0, 1.1, 0))}
def splatting(): return SPL0 <= POSE < SPL0 + len(SPLNAMES)
def ball():
    if not splatting(): return _box_ball()
    P = np.vstack([m[0] for m in meshof(POSE)]) + (0, 0, 1.1); m = (P.min(0) + P.max(0)) / 2; m[1] = 0 if P[:, 1].max() < .5 else P[:, 1].max() / 2; return Vector(m), float(np.linalg.norm(P - m, axis=1).max())
def dress():
    global LIGHTS, CAM
    if not splatting(): return _box_dress()
    M = meshof(POSE); LIGHTS, CAM = scene()
    for i, (p, f, c) in enumerate(M): build(f'splat{i}', p + (0, 0, 1.1), f, c)
    bpy.context.view_layer.update()
def splatjobs():
    if 'splatclose' in ARGS:
        for n, L, _, _ in SPLATS:
            if _p and n not in _p: continue
            R = [[], []]
            for i in (1, 2, len(L) - 1): setpose(FIRST + AERO.index(f'{n}_{i}')); dress(); [R[k].append(shot(f'{n} {i}', v, (0, .15, 1.15), 2.5, 700, 560)) for k, v in enumerate(((-38, 200, 0), (-55, 30, 0)))]
            save('close_' + n, grid(R))
    if 'splat' in ARGS:
        for n, L, _, _ in SPLATS:
            if _p and n not in _p: continue
            R = [[], [], []]
            for i in range(len(L)): setpose(FIRST + AERO.index(f'{n}_{i}')); dress(); m, r = ball(); print('BALL', n, i, '%.2f' % r, flush=True); [R[k].append(shot(f'{n} {i}', v, (0, .3, 1.3 if n == 'splatb' else 1.1), 3.4, 520, 520)) for k, v in enumerate(('side', 'top', (-32, 215, 0)))]
            save('strip_' + n, grid(R))
