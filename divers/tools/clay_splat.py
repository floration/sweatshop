# Hitting the ground without a canopy, as stop motion: his own clay from the other poses, pressed flat, and what gets squeezed out of him.
# clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- splat [draft] [poses:massa]        pictures of every frame, left to right: from the side, from above, three quarters
#   blender -b -P tools/clay_diver.py -- sprites poses:massa,massb,massc  then pack, like the rest
# No sculpting here: every frame takes the finished meshes and moves their points, and then he and what is squeezed out of him are
# made into one single skin (fuse), so it is one lump of clay that burst and not a man lying on a puddle. The ground is y = 0 and he hits it at z = 0, the
# game puts that on the spot where he hit, with y along the slope's normal and z the way he was going.
# massa: flat on his belly. massb: head first, he folds up from the head on and falls over. massc: on his back.
FLAT = [  # H how thick he is left, rel how much of his shape still shows, S wider, W how far his sides bulge out, lift: arms and legs still up, ooze, crown: how high it is thrown, down: how much what hung in the air has come down
    dict(H=.200, rel=.62, S=1.02, W=.010, lift=.16, ooze=.00, crown=0),
    dict(H=.110, rel=.26, S=1.10, W=.024, lift=.36, ooze=.42, crown=.16, down=.4),
    dict(H=.066, rel=.09, S=1.20, W=.040, lift=.13, ooze=.80, crown=.42, down=.9),
    dict(H=.050, rel=.07, S=1.25, W=.046, lift=.00, ooze=1.0, crown=.13, down=1),
    dict(H=.100, rel=.15, S=1.18, W=.038, lift=.05, ooze=1.0, crown=0, down=.97),
    dict(H=.066, rel=.10, S=1.20, W=.040, lift=.00, ooze=1.0, crown=0, down=1),
    dict(H=.080, rel=.13, S=1.19, W=.038, lift=.00, ooze=1.0, crown=0, down=1)]
HEAD = [  # d: how much of him is folded up, K how high that part stays, G how much wider it gets, fall: degrees, H and rel once he lies
    dict(d=.26, K=.17, G=.45, fall=0, ooze=.10, crown=.04),
    dict(d=.80, K=.20, G=.95, fall=0, ooze=.50, crown=.20),
    dict(d=1.25, K=.17, G=1.35, fall=0, ooze=.85, crown=.34),
    dict(d=1.40, K=.13, G=1.60, fall=4, ooze=1.0, crown=.12),
    dict(d=.98, K=.26, G=1.10, fall=16, ooze=1.0, crown=0),
    dict(d=.90, K=.22, G=1.15, fall=52, ooze=1.0, crown=0),
    dict(d=.86, K=.18, G=1.20, fall=90, ooze=1.0, crown=0, H=.085, rel=.16, S=1.05, W=.026, down=1),
    dict(d=.86, K=.18, G=1.18, fall=90, ooze=1.0, crown=0, H=.115, rel=.24, S=1.03, W=.018, down=1)]
SPLATS = [('massa', FLAT, 'box', 5), ('massb', HEAD, 'track', 11), ('massc', FLAT, 'back', 23)]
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
    return [fuse((P, F, C), ooze(*(_ref[name] if i >= 2 else (P, C)), q, seed, P, C, name != 'massb'), q, seed)]
def links(F, n): e = np.vstack([F[:, [k, (k + 1) % 4]] for k in range(4)]); e = np.vstack([e, e[:, ::-1]]); return e, np.maximum(np.bincount(e[:, 0], minlength=n), 1)
def around(v, e, m): return np.stack([np.bincount(e[:, 0], v[e[:, 1], a], len(v)) for a in range(v.shape[1])], 1) / m[:, None]
def fuse(A, B, q, seed, size=.008):                # one skin around both of them, the seams run together, and the colors smeared into each other
    from mathutils.kdtree import KDTree
    P = np.vstack([A[0], B[0]]); F = np.vstack([A[1], B[1] + len(A[0])]); me = bpy.data.meshes.new('fuse'); me.vertices.add(len(P)); me.vertices.foreach_set('co', P.astype(np.float32).ravel()); me.loops.add(len(F) * 4); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, len(F) * 4, 4, dtype=np.int32)); me.update(calc_edges=True)
    ob = bpy.data.objects.new('fuse', me); bpy.context.scene.collection.objects.link(ob); m = ob.modifiers.new('r', 'REMESH'); m.mode = 'VOXEL'; m.voxel_size = size; bpy.context.view_layer.update(); ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); e = ev.to_mesh()
    p = np.empty(len(e.vertices) * 3, np.float32); e.vertices.foreach_get('co', p); p = p.reshape(-1, 3).astype(float); n = np.empty(len(e.polygons), np.int32); e.polygons.foreach_get('loop_total', n); assert (n == 4).all(); f = np.empty(len(e.loops), np.int32); e.loops.foreach_get('vertex_index', f); f = f.reshape(-1, 4); ev.to_mesh_clear(); bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    k = min(1, q['ooze'] * 1.3); E, w = links(f, len(p))
    for i in range(int(6 + 26 * k)): p = p + .60 * (around(p, E, w) - p); p = p - .625 * (around(p, E, w) - p)
    warp = np.stack([noise(p + seed + 3 * j, 3.6, j) for j in range(3)], 1) * (.030, .004, .030) * k; got = []      # the color of him is dragged about as well
    for M in (A, B):
        step = max(1, len(M[0]) // 90000); S, T = M[0][::step], M[2][::step]; t = KDTree(len(S)); [t.insert(v, j) for j, v in enumerate(S)]; t.balance(); r = [t.find(v)[1:] for v in p + (warp if M is A else 0)]; d = np.array([v[1] for v in r]); got.append((T[[v[0] for v in r]], d))
    dA = np.maximum(got[0][1] - .035 * k, 0); wA = np.exp(-(dA / .016) ** 2) * np.clip(.55 + 6 * (p[:, 1] - .02), .25, 1) + 1e-6; wB = np.exp(-(got[1][1] / .016) ** 2) * k + 1e-6; c = (got[0][0] * wA[:, None] + got[1][0] * wB[:, None]) / (wA + wB)[:, None]
    for _ in range(int(2 + 2 * k)): c = c * .5 + around(c, E, w) * .5
    for _ in range(int(14 * k)): c[:, 3] = c[:, 3] * .5 + around(c[:, 3:], E, w)[:, 0] * .5
    p[:, 1] = np.maximum(p[:, 1], .001); print('FUSED', len(p), 'points', flush=True); return p, f, np.clip(c, 0, 1)
def bodypoints(name, i):
    _, L, pose, seed = next(s for s in SPLATS if s[0] == name); q = L[i]; P, F, C, V = whole(pose)
    if name == 'massb':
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
        if name == 'massc': P, V = P * (-1, -1, 1), V * (-1, -1, 1)
        P = P - (0, np.percentile(P[:, 1], .3), 0); P = press(P, V, q)
    w = min(1, q['ooze'] * 1.2); lump = np.stack([noise(P * (1, 0, 1) + seed, 4.5, j) for j in range(3)], 1); P = P + lump * np.array((.020, .006, .020)) * w; P[:, 1] = np.maximum(P[:, 1], .002)
    C = C.copy(); C[:, 3] = np.clip(C[:, 3] + .12 * w, 0, 1); return P, F, C, q, seed
def ooze(P, C, q, seed, P2=None, C2=None, flat=False):         # the clay that is pushed out: a thick sheet that fills the gaps between his arms and legs, and fingers of it beyond, in the colors he has there
    st = .011; low = P[:, 1] < .16; X, K = P[low][:, [0, 2]], C[low]; X0 = X
    if P2 is not None: low = P2[:, 1] < .16; X, K = np.vstack([X, P2[low][:, [0, 2]]]), np.vstack([K, C2[low]])      # and wherever the rest of him has come down since
    lo = X.min(0) - .95; n = np.ceil((X.max(0) + .95 - lo) / st).astype(int); ij = np.round((X - lo) / st).astype(int); lin_ = ij[:, 0] * n[1] + ij[:, 1]; cnt = np.bincount(lin_, minlength=n[0] * n[1]); col = np.stack([np.bincount(lin_, K[:, a], n[0] * n[1]) for a in range(4)], 1) / np.maximum(cnt, 1)[:, None]
    I, J = np.mgrid[:n[0], :n[1]]; 
    def closest(on):                               # the closest point that is on, for every spot around
        near = np.where(on, I * n[1] + J, -1); D = np.where(near >= 0, 0., 1e9); s = 128
        while s:
            for di in (-1, 0, 1):
                for dj in (-1, 0, 1):
                    a, b = np.clip(I + di * s, 0, n[0] - 1), np.clip(J + dj * s, 0, n[1] - 1); c = near[a, b]; d = np.where(c >= 0, np.hypot(c // n[1] - I, c % n[1] - J), 1e9); m = d < D; D[m] = d[m]; near[m] = c[m]
            s //= 2
        return near, D * st
    near, D = closest(cnt.reshape(n) > 0); x, z = lo[0] + I * st, lo[1] + J * st; g = np.stack([x, 0 * x, z], -1).reshape(-1, 3); k = q['ooze']; rnd = np.random.default_rng(seed); X = X0; mid = X.mean(0)
    gap = (.36 if flat else .22) * k + .01; E = closest(D >= gap)[1]; sd = np.where(D < gap, gap * .74 - E, D - gap * .26); sd = sd - k * (.024 + .030 * np.clip(noise(g + seed, 2.6, 1), -1.2, 1.6).reshape(n)); T = np.zeros(n); far = 23 if flat else 17      # grown and shrunk again: that closes the gaps
    for f in range(far):                           # each finger: thick where it leaves him, thin in the middle, a drop at its end
        a = (f + rnd.uniform(-.35, .35)) / far * math.tau; u = np.array((math.sin(a), math.cos(a))); long = rnd.choice([.12, .22, .34, .50], p=[.25, .35, .27, .13]) * rnd.uniform(.85, 1.15); fat = rnd.uniform(.8, 1.25); bend = rnd.uniform(-.12, .12)
        t = (X - mid) @ u; side = np.abs((X - mid) @ np.array((u[1], -u[0]))); w = side < .05
        if not w.any(): continue
        reach = t[w].max(); long *= 1 - (.40 if flat else .72) * np.clip((reach - .42) / .30, 0, 1); fat *= 1.15 if flat else 1; long = min(long * 1.5, max(1.36 - reach, .10)) if flat else long; A = mid + u * (reach - .03); L = (long + .05) * k      # his helmet, hands and shoes already stick out: nothing long on the end of those
        r = (x - A[0]) * u[0] + (z - A[1]) * u[1]; e = (x - A[0]) * u[1] - (z - A[1]) * u[0] - bend * np.clip(r, 0, L) ** 2 / max(L, .01); v = np.clip(r / L, 0, 1); rad = fat * (.080 * (1 - v) ** 1.6 + .020 + .020 * np.exp(-((v - 1) / .16) ** 2)) * (.55 + .45 * k)
        c = np.hypot(e, r - v * L) - rad; h = np.clip(.5 + (sd - c) / .16, 0, 1); T = np.where(c < .06, np.maximum(T, v * np.clip(1 - c / .06, 0, 1)), T); sd = sd * (1 - h) + c * h - .08 * h * (1 - h)
    drops = []
    if k > .7:                                     # and a few drops that came off
        for _ in range(9): a = rnd.uniform(0, math.tau); u = np.array((math.sin(a), math.cos(a))); t = ((X - mid) @ u).max() + rnd.uniform(.22, .62) * k; r = rnd.uniform(.016, .036); p = mid + u * min(t, 1.42); sd = np.minimum(sd, np.hypot(x - p[0], z - p[1]) - r)
    inside = sd < 0; use = inside.copy(); use[1:] |= inside[:-1]; use[:-1] |= inside[1:]; use[:, 1:] |= inside[:, :-1]; use[:, :-1] |= inside[:, 1:]; use[0] = use[-1] = False; use[:, 0] = use[:, -1] = False
    gx, gz = np.gradient(sd, st); m = np.maximum(np.hypot(gx, gz), .5); edge = use & (sd > -st * .9); x, z = np.where(edge, x - gx / m * sd / m, x), np.where(edge, z - gz / m * sd / m, z); s2 = np.where(edge, 0, sd)
    e = .080; h = .056 * np.sqrt(np.clip(1 - (1 + np.maximum(s2, -e) / e) ** 2, 0, 1)) * (1 + .20 * noise(g + 7, 4, 2).reshape(n)); up = q['crown'] * (np.clip(D / .12, 0, 1) * .22 + T ** 1.3 * (.55 + .45 * np.sin(np.arctan2(x - mid[0], z - mid[1]) * 7 + seed)))
    num = np.full(n, -1); num[use] = np.arange(use.sum()); m = int(use.sum()); q4 = use[:-1, :-1] & use[1:, :-1] & use[1:, 1:] & use[:-1, 1:] & (inside[:-1, :-1] | inside[1:, :-1] | inside[1:, 1:] | inside[:-1, 1:]); a, b, c, d = (num[:-1, :-1][q4], num[:-1, 1:][q4], num[1:, 1:][q4], num[1:, :-1][q4]); top = np.stack([a, b, c, d], 1)
    base = np.stack([x[use], up[use] + .001, z[use]], 1); hi = base.copy(); hi[:, 1] += h[use]; i0, j0 = near // n[1], near % n[1]; dx, dz = (i0 - I) * st, (j0 - J) * st; l = np.maximum(np.hypot(dx, dz), 1e-6); g2 = g + 11
    away = np.clip(D / .05, 0, 1) * (.075 + .045 * noise(g2, 3.5, 1).reshape(n)); wx, wz = .035 * noise(g2, 5, 0).reshape(n), .035 * noise(g2 + 5, 5, 2).reshape(n)      # it came out from under him, so it has the color he has a hand's width farther in, and not that of his seams
    a = np.clip(np.round((x + dx + dx / l * away + wx * np.clip(D / .05, 0, 1) - lo[0]) / st).astype(int), 0, n[0] - 1); b = np.clip(np.round((z + dz + dz / l * away + wz * np.clip(D / .05, 0, 1) - lo[1]) / st).astype(int), 0, n[1] - 1); co = col[near[a, b]].reshape(*n, 4)
    for _ in range(3): co = sum(np.roll(co, (a, b), (0, 1)) for a in (-1, 0, 1) for b in (-1, 0, 1)) / 9
    co = co[use].copy(); suit = np.array(lin(SUIT)); t = np.clip((D[use] / .11 + .55 * noise(hi + 2, 3, 2) - .75) / .16 + .5, 0, 1)[:, None];      # streaks with an edge: mixed evenly it turns pink
    co[:, :3] = co[:, :3] * (1 - t) + suit * t; co[:, 3] = np.clip(co[:, 3] + .15, 0, .5); co[:, :3] *= (1 + .06 * noise(hi, 9, 0))[:, None]; return np.vstack([hi, base]), np.vstack([top, top[:, ::-1] + m]), np.clip(np.vstack([co, co]), 0, 1)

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
    if 'massclose' in ARGS:
        for n, L, _, _ in SPLATS:
            if _p and n not in _p: continue
            R = [[], []]
            for i in (1, 2, len(L) - 1): setpose(FIRST + AERO.index(f'{n}_{i}')); dress(); [R[k].append(shot(f'{n} {i}', v, (0, .15, 1.15), 2.5, 700, 560)) for k, v in enumerate(((-38, 200, 0), (-55, 30, 0)))]
            save('close_' + n, grid(R))
    if 'splat' in ARGS:
        for n, L, _, _ in SPLATS:
            if _p and n not in _p: continue
            R = [[], [], []]
            for i in range(len(L)): setpose(FIRST + AERO.index(f'{n}_{i}')); dress(); m, r = ball(); print('BALL', n, i, '%.2f' % r, flush=True); [R[k].append(shot(f'{n} {i}', v, (0, .3, 1.3 if n == 'massb' else 1.1), 3.4, 520, 520)) for k, v in enumerate(('side', 'top', (-32, 215, 0)))]
            save('strip_' + n, grid(R))
