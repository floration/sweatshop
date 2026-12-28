# The masked man: a deep pointed hood, a heavy ragged cloak, a cracked white Venetian mask. tools/sprites.py runs this when it is told "masked":
# it replaces the soldier's poses and his body, everything else (the studio, the views, the packing) is shared.
# Same axes as the soldier: y up, his feet at 0, facing -z, his right hand on +x. The hands, the knife, the grenade and the boots are multiplayer64's own.
KNIFE, FIST, PALM, BOOT, GREN, UARM, LARM = 54, 59, 60, 61, 69, 3, 4
v3_ = lambda *a: np.array(a, float)
def unit(a): return a / max(1e-9, np.linalg.norm(a))
def noise1(x, s): r = np.random.default_rng(s); p = r.uniform(0, 6.28, 5); return sum(np.sin(x * k + p[i]) / (i + 1.5) for i, k in enumerate((1, 2, 3, 5, 8))) / 1.5
def rough3(p, s=0): return (np.sin(p[..., 0] * 41 + s) * np.sin(p[..., 1] * 37 + s * 2) * np.sin(p[..., 2] * 43 + s * 3) + .6 * np.sin(p[..., 0] * 97 + p[..., 1] * 71 + s) * np.sin(p[..., 2] * 89 - p[..., 1] * 53)) * .6

class Lumps:                                                   # collects surfaces: points, triangles, a color per corner, shine per face
    def __init__(s): s.V, s.T, s.C, s.H, s.n = [], [], [], [], 0
    def grid(s, P, col, shine=.1, wrap=False, keep=None):      # P: rows x columns x 3. col: a color, or one per point. keep: per point, False leaves a hole
        h, w = P.shape[:2]; i = np.arange(h * w).reshape(h, w); a, b = i[:-1], i[1:]
        if wrap: a0, a1, b0, b1 = a, np.roll(a, -1, 1), b, np.roll(b, -1, 1)
        else: a0, a1, b0, b1 = a[:, :-1], a[:, 1:], b[:, :-1], b[:, 1:]
        t = np.concatenate([np.stack([a0, b0, b1], -1).reshape(-1, 3), np.stack([a0, b1, a1], -1).reshape(-1, 3)])
        if keep is not None: t = t[keep.reshape(-1)[t].all(1)]
        c = np.broadcast_to(np.asarray(col, float), P.shape).reshape(-1, 3); s.V.append(P.reshape(-1, 3)); s.T.append(t + s.n); s.C.append(np.clip(c[t], 0, 1).reshape(-1, 3)); s.H.append(np.full(len(t), shine)); s.n += h * w
    def tube(s, pts, r, col, shine=.1, seg=10, flat=1.0):      # through points, r a number or one per point
        p = np.array(pts, float); r = np.broadcast_to(np.asarray(r, float), len(p)); d = np.gradient(p, axis=0); R = []
        up = v3_(0, 0, 1) if abs(unit(p[-1] - p[0])[2]) < .8 else v3_(0, 1, 0)
        for q, k, e in zip(p, r, d): e = unit(e); x = unit(np.cross(up, e)); y = np.cross(e, x); a = np.arange(seg) * 2 * math.pi / seg; R.append(q + k * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y * flat))
        R = [np.repeat(p[:1], seg, 0)] + R + [np.repeat(p[-1:], seg, 0)]; s.grid(np.array(R), col, shine, True)
    def ball(s, c, r, col, shine=.1, n=12):
        t, a = np.meshgrid(np.linspace(0, math.pi, n), np.arange(n * 2) * math.pi / n, indexing='ij'); s.grid(np.stack([np.sin(t) * np.cos(a), np.cos(t), np.sin(t) * np.sin(a)], -1) * np.asarray(r) + np.asarray(c), col, shine, True)

CLOAK, MANTLE, TUNIC, TRIM, BLACK, METAL, BONE_ = v3_(.135, .112, .096), v3_(.165, .134, .110), v3_(.105, .088, .078), v3_(.30, .195, .118), v3_(.012, .011, .012), v3_(.44, .37, .27),v3_(.90, .865, .775)
def interp(t, xs, ys): return np.interp(t, xs, ys)
def folds(a, sharp=2.2):                                       # deep, uneven folds running down the cloth: -1 in the crease, up to +1
    q = a + .16 * np.sin(a * 2 + 1.1) + .10 * np.sin(a * 5 + .4); return (np.abs(np.cos(q * 5.5 + .3)) ** (1 / sharp) * 2 - 1) * .7 + .3 * np.sin(q * 9 + 2)

def cloak(L, P):
    n, m = 220, 90; a = np.linspace(-math.pi, math.pi, n)      # 0 is his back, +-pi his front
    t = np.linspace(0, 1, m)[:, None]; A = a[None]; hem = .05 + .055 * (noise1(a * 4, 3) + 1) * .5 + .10 * np.maximum(0, np.sin(a * 17 + 2 * np.sin(a * 5))) ** 6
    y = 1.50 * (1 - t) + hem[None] * t; rx = interp(y, [0, .5, .9, 1.2, 1.36, 1.44, 1.50], [.43, .345, .285, .262, .245, .205, .10]); rz = interp(y, [0, .5, .9, 1.2, 1.36, 1.44, 1.50], [.40, .30, .235, .20, .175, .145, .09])
    A = A / math.pi * (math.pi - interp(y, [0, .5, 1.1, 1.4], [.50, .36, .26, .16]) - .05 * noise1(y * 7, 9)); f = folds(A); k = interp(y, [0, .6, 1.2, 1.5], [.135, .09, .035, .0]); g = 1 + k * f; X = np.sin(A) * rx * g; Z = np.cos(A) * rz * g + .02
    open_ = interp(y, [0, .5, 1.1, 1.4], [.50, .36, .26, .16]) + .05 * noise1(y * 7, 9); front = math.pi - np.abs(A); lip = np.exp(-((front - open_) / .10) ** 2); Z -= .035 * lip * (1 - t * .4)      # the edges of the opening roll outward
    tone = (.55 + .70 * (f + 1) / 2 + .10 * rough3(np.stack([X, y * np.ones_like(X), Z], -1)))[..., None]; dust = np.clip((.34 - y) / .34, 0, 1)[..., None] * (.30 + .2 * noise1(A * 6, 4)[..., None])
    L.grid(np.stack([X, y * np.ones_like(X), Z], -1), CLOAK * tone * (1 - dust) + v3_(.20, .175, .145) * dust, .12)
    a = np.arange(120) * 2 * math.pi / 120; t = np.linspace(0, 1, 50)[:, None]; y = 1.50 - 1.36 * t; rx = interp(y, [0, .9, 1.2, 1.4, 1.5], [.255, .20, .205, .19, .08]); rz = interp(y, [0, .9, 1.2, 1.4, 1.5], [.215, .150, .155, .135, .07]); k = interp(y, [0, .85, .98, 1.5], [.09, .05, .0, .0]); f = folds(a * 1.0 + 1)[None]      # what he wears under it
    P_ = np.stack([np.sin(a)[None] * rx * (1 + k * f), y * np.ones((1, 120)), np.cos(a)[None] * rz * (1 + k * f)], -1); L.grid(P_, TUNIC * (.85 + .25 * (f + 1) / 2 + .1 * rough3(P_, 2))[..., None], .2, True)
    on = lambda x, y, out=0: v3_(x, y, -math.sqrt(max(0, 1 - (x / float(interp(y, [.9, 1.2, 1.4], [.20, .205, .19]))) ** 2)) * float(interp(y, [.9, 1.2, 1.4], [.150, .155, .135])) - .012 - out)      # a point on his chest
    for s in (-1, 1):                                          # leather layered over the chest, edged in brown, with small clasps
        for j, (x0, y0, x1, y1) in enumerate(((.045, 1.43, .130, 1.17), (.02, 1.36, .085, 1.06))): L.tube([on(s * (x0 + (x1 - x0) * u), y0 + (y1 - y0) * u, .010 * j) for u in np.linspace(0, 1, 7)], .021 - .003 * j, TRIM * (.72 + .18 * j), .35, 10, .5); [L.ball(on(s * (x0 + (x1 - x0) * u), y0 + (y1 - y0) * u, .020 + .010 * j), .0115, METAL, .8, 8) for u in (.22, .55, .88)]
    L.tube([on(x, .985 + .01 * math.sin(x * 20), .004) for x in np.linspace(-.17, .17, 13)], .024, TRIM * .62, .35, 10, .5); L.ball(on(0, .985, .024), (.030, .024, .010), METAL * .9, .8, 10)
    [L.tube([on(x, 1.30 - k_ * .085, .016) for x in np.linspace(-.055, .055, 6)], .009, TRIM * .5, .3, 8, .6) for k_ in range(3)]
    n = 200; a = np.linspace(-math.pi, math.pi, n); t = np.linspace(0, 1, 34)[:, None]; A = a[None]; hem = 1.235 + .05 * noise1(a * 3, 12) - .06 * np.exp(-(a / .5) ** 2) + .05 * np.maximum(0, np.sin(a * 13)) ** 6      # the hood's own cape on the shoulders
    y = 1.575 * (1 - t) + hem[None] * t; rx = interp(y, [1.2, 1.36, 1.44, 1.50, 1.58], [.300, .285, .245, .165, .105]); rz = interp(y, [1.2, 1.36, 1.44, 1.50, 1.58], [.235, .215, .185, .145, .115]); open_ = interp(y, [1.2, 1.45, 1.58], [.42, .22, .04]); A = A / math.pi * (math.pi - open_); f = folds(A * .8 + 2); g = 1 + interp(y, [1.2, 1.5], [.075, .02]) * f; front = math.pi - np.abs(A)
    X, Z = np.sin(A) * rx * g, np.cos(A) * rz * g + .012; Z -= .02 * np.exp(-((front - open_) / .12) ** 2); Q = np.stack([X, y * np.ones_like(X), Z], -1); L.grid(Q, MANTLE * (.60 + .62 * (f + 1) / 2 + .10 * rough3(Q, 5))[..., None], .12)

def head(L, P):                                                # built at its own place, then turned about the neck
    H = Lumps(); m, n = 60, 90; s = np.linspace(0, 1, m)[:, None]; th = np.linspace(-1, 1, n)[None] * interp(s, [0, .30, .62], [2.62, 2.75, 3.14]); K = [0, .12, .35, .6, .82, .94, 1]
    for skin, shrink in ((MANTLE, 1.0), (BLACK * 2, .945)):    # outside, and the dark of its inside
        w, h, z, yc = [interp(s, K, q) for q in ([.128, .142, .160, .158, .125, .075, .008], [.185, .200, .212, .200, .150, .090, .010], [-.205, -.165, -.06, .055, .135, .165, .176], [1.690, 1.690, 1.690, 1.690, 1.675, 1.655, 1.640])]
        c = np.cos(th); peak = np.exp(-(th / .30) ** 2) * interp(s, K, [.060, .062, .060, .055, .045, .02, 0]); fold = .010 * np.sin(s * 17 + 3 * np.abs(th)) * np.sin(np.abs(th) * 3) * np.sin(math.pi * s); X = (w + fold) * np.sin(th) * shrink * np.where(c < 0, 1 - .25 * c * c, 1); Y = yc + (h + fold) * c * shrink + peak * shrink; Z = z - .045 * c * (1 - s) + .02 * (1 - c) * (1 - s)
        Q = np.stack([X, Y, Z * np.ones_like(X)], -1); H.grid(Q, skin * (.86 + 9 * fold + .12 * rough3(Q, 7))[..., None] if shrink == 1 else skin, .12)
        if shrink == 1: H.tube(Q[0], .0105, MANTLE * 1.12, .15, 8)      # the rolled edge around the face
    H.ball((0, 1.641, .170), (.016, .018, .010), MANTLE * .86, .12, 8); H.ball((0, 1.68, .0), (.105, .150, .115), BLACK, 0, 16); H.ball((0, 1.56, .0), (.075, .11, .07), BLACK, 0, 12)
    u, v = np.meshgrid(np.linspace(-.092, .092, 170), np.linspace(.125, -.132, 230)); G_ = lambda x, s_: np.exp(-(x / s_) ** 2); ax = np.abs(u)      # the mask: a relief, x across, y up from between the eyes
    half = interp(v, [-.132, -.118, -.09, -.05, .0, .05, .095, .125], [.012, .032, .052, .070, .0790, .0800, .066, .030]); q = np.clip(ax / half, 0, 1); d = .066 * np.sqrt(1 - .93 * q ** 2.4) - .010 * (v / .12) ** 2
    d += .0045 * G_(ax - .036, .026) * G_(v - .040, .009) + .006 * G_(ax - .048, .022) * G_(v + .020, .024) - .004 * G_(ax - .038, .016) * G_(v + .058, .020)      # brows, cheekbones, hollow cheeks
    d += np.where(v > -.036, G_(u, .0085) * interp(v, [-.036, -.028, .012, .04], [.018, .025, .010, .003]), G_(u, .0085) * .018 * G_(v + .036, .006)) + .007 * G_(ax - .0105, .0062) * G_(v + .031, .0065)      # the nose and its wings
    d += .0068 * G_(u, .019) * G_(v + .0625, .0050) + .0080 * G_(u, .016) * G_(v + .0755, .0062) - .0045 * G_(u, .024) * G_(v + .0690, .0018) + .0065 * G_(u, .018) * G_(v + .108, .013)      # lips, chin
    ex, ey = (ax - .0365) / .0235, (v - .0135 - .15 * (ax - .0365)) / (.0142 - .003 * np.sign(ax - .0365) * np.clip(np.abs(ax - .0365) / .02, 0, 1)); eye = ex ** 2 + ey ** 2; d += .0035 * G_(np.sqrt(eye) - 1.22, .16); hole = eye < 1; d = np.where(hole, d - .020, d)
    col = np.ones(u.shape + (3,)) * BONE_; col *= (1 - .10 * np.clip(rough3(np.stack([u * 2, v * 2, d], -1), 3), 0, 1) - .13 * G_(v + .069, .0022) * (ax < .025) - .20 * np.clip(q - .82, 0, 1) / .18)[..., None]; col *= (1 - .16 * np.exp(-np.maximum(eye - 1, 0) * 1.6))[..., None] * np.where(G_(u, .019) * G_(v + .069, .010) > .45, .90, 1)[..., None]
    CR = [((-.004, .124), (-.010, .100), (-.004, .084), (-.016, .064), (-.024, .046), (-.030, .028)), ((-.010, .100), (-.032, .092), (-.046, .078), (-.066, .072)), ((-.016, .064), (.004, .056), (.012, .044)), ((.050, .100), (.042, .080), (.052, .062), (.046, .044), (.050, .030)), ((.052, .062), (.074, .054)), ((-.044, .002), (-.040, -.016), (-.050, -.034), (-.042, -.054), (-.050, -.078)), ((-.050, -.034), (-.070, -.042)), ((.056, .004), (.064, -.018), (.056, -.036)), ((.010, -.082), (.016, -.098), (.010, -.122))]
    crack = np.full(u.shape, 9.0)
    for line in CR:
        for (x0, y0), (x1, y1) in zip(line, line[1:]): dx, dy = x1 - x0, y1 - y0; k = np.clip(((u - x0) * dx + (v - y0) * dy) / (dx * dx + dy * dy), 0, 1); crack = np.minimum(crack, np.hypot(u - x0 - dx * k, v - y0 - dy * k) + .0008 * k)
    crack += .0006 * np.sin(u * 900) * np.sin(v * 700); c_ = np.clip((.0026 - crack) / .0012, 0, 1); col = col * (1 - .90 * c_[..., None]); d -= .003 * c_; col[hole] = BLACK * .5
    H.grid(np.stack([-u * 1.16, v * 1.14 + 1.690, -(d * 1.1 + .080)], -1), col, .55, keep=ax <= half * 1.001)      # -u: the cracks of the picture sit on his left as you look at him
    tl, yw, nod = P.get('tilt', 0), P.get('look', 0), P.get('nod', 0); R = (Matrix.Rotation(-yw, 3, 'Y') @ Matrix.Rotation(nod, 3, 'X') @ Matrix.Rotation(tl, 3, 'Z')); R = np.array(R)
    for V, T, C, S in zip(H.V, H.T, H.C, H.H): p0 = v3_(0, 1.54, .01); L.V.append((V - p0) @ R.T + p0); L.T.append(T + L.n); L.C.append(C); L.H.append(S)
    L.n += H.n

# ---- arms, the way multiplayer64's pose.h hangs them
def bend_(a, c, l1, l2, pole):
    d = c - a; l = np.linalg.norm(d); u = unit(d); l = min(l, (l1 + l2) * .999); c = a + u * l; x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); return a + u * x + unit(pole - u * (pole @ u)) * h, c
def arm(sd, grip, back, along, mesh, pole, sh):
    grip, back, along, pole = [np.array(q, float) for q in (grip, back, along, pole)]; y = unit(back); z = unit(along - y * (along @ y)); x = np.cross(y, z); w = grip - (x * -.025 * sd + y * -.088); e, w = bend_(sh, w, .30, .27, pole); return [(mesh, np.array([x * sd, y, z, w]))], e, w
def sleeve(L, sh, e, w, wide=.105):
    up = unit(sh - e); lo = unit(e - w); p = [sh + up * .03, sh * .6 + e * .4, e + up * .05, e, e - lo * .06, e * .5 + w * .5, w - lo * .005, w - lo * .035]; n = 28; R = []; S_ = [.075, .088, .082, .080, .080, .088, wide * .95, wide]; d = np.gradient(np.array(p), axis=0)
    for i, (q, r) in enumerate(zip(p, S_)): t = unit(d[i]); x = unit(np.cross(v3_(0, 1, .2) if abs(t[1]) < .85 else v3_(0, 0, 1), t)); y = np.cross(t, x); a = np.arange(n) * 2 * math.pi / n; k = r * (1 + (.04 + .09 * i / 7) * np.sin(a * 5 + i * .5)); drop = np.maximum(0, -(np.cos(a)[:, None] * x + np.sin(a)[:, None] * y)[:, 1]) * (.09 if i == 7 else .055 if i == 6 else 0); g = q + k[:, None] * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y); g[:, 1] -= drop; R.append(g)
    R = np.array(R); L.grid(R, MANTLE * (.84 + .2 * rough3(R, 8))[..., None], .12, True); L.grid(np.array([R[-1], w + lo * .10 + (R[-1] - w - lo * .015) * .6, np.repeat((w + lo * .13)[None], n, 0)]), BLACK * 2, 0, True)      # and the dark inside the cuff
def held(kind, grip, to):                                      # the knife's blade, or the grenade's nose, points along `to`
    z = -unit(np.array(to, float)); x = unit(np.cross(v3_(0, 1, 0) if abs(z[1]) < .9 else v3_(1, 0, 0), z)); y = np.cross(z, x); s = 1.45 if kind == KNIFE else .66; g = np.array(grip, float) + (0 if kind == KNIFE else v3_(-.012, .034, -.012)); return (kind, np.array([x * s, y * s, z * s, g + z * (.065 * s if kind == KNIFE else 0)]))

SR_, SL_ = v3_(.185, 1.415, .0), v3_(-.185, 1.415, .0)
def make(anim, idx, **o): return dict(gun='masked', anim=anim, idx=idx, eyes=False, muzzle=o.get('muzzle', [0, 1.4, -.3]), eye=[0, 1.70, -.14], fwd=[0, 0, -1], **{k: v for k, v in o.items() if k != 'muzzle'})
POSE = [make('idle', 0, breath=0), make('idle', 1, breath=1, tilt=.20, look=.10),
        make('phase', 0, lean=.34, trail=-.34, tilt=-.12, squat=.07), make('phase', 1, lean=-.34, trail=.34, tilt=.12, squat=.07),                    # 0: to his right, 1: to his left
        make('throw', 0, arms=[(1, (.36, 1.66, .20), (.25, -1, .1), (.8, .25, 0), FIST, (1, -.2, .5), GREN, (-.8, -.25, 0)), (-1, (-.20, 1.40, -.44), (.0, -.25, 1), (-.3, -1, -.1), PALM, (-1, -.6, 0), None, None)], fwdlean=-.10, turn=-.35, muzzle=[.36, 1.70, .15]),
        make('throw', 1, arms=[(1, (.10, 1.36, -.54), (.15, .15, 1), (.2, -1, .2), PALM, (1, -.6, .2), None, None), (-1, (-.34, 1.08, .06), (.35, 1, .0), (.2, 0, 1), FIST, (-.6, 0, 1), None, None)], fwdlean=.16, turn=.30, muzzle=[.10, 1.45, -.55]),
        make('stab', 0, arms=[(1, (.33, 1.66, .02), (.15, -1, .45), (-.12, .40, 1), FIST, (1, -.3, .5), KNIFE, (.12, -.40, -1)), (-1, (-.17, 1.38, -.42), (.0, -.25, 1), (-.3, -1, -.1), PALM, (-1, -.6, 0), None, None)], fwdlean=.03, turn=-.22),
        make('stab', 1, arms=[(1, (.05, 1.28, -.56), (.35, .25, 1), (.0, -.8, .75), FIST, (1, -.4, .1), KNIFE, (-.05, .10, -1)), (-1, (-.32, 1.12, .0), (.3, 1, .2), (.2, 0, 1), FIST, (-.6, 0, 1), None, None)], fwdlean=.20, turn=.34)]
POSE += [make('die', i, fall=f, sink=k, nod=nd, tilt=t) for i, (f, k, nd, t) in enumerate(((.10, .05, -.25, .10), (.24, .22, -.40, .22), (.46, .42, -.30, .30), (.72, .60, -.15, .34), (.93, .62, .0, .38), (1.0, .62, .06, .42)))]

soldier_body = body
def body(P):
    if 'made' in P: return P['made']
    L = Lumps(); cloak(L, P); head(L, P); parts = [(BOOT, np.array([v3_(s, 0, 0), v3_(0, 1, 0), v3_(0, 0, 1), v3_(s * .085, .075, -.075)])) for s in (-1, 1)]
    if P.get('fall', 0) > .3: parts = parts
    arms = []; tn = P.get('turn', 0); up = 0
    for sd, grip, back, along, mesh, pole, thing_, to in P.get('arms', []):
        sh = (SR_ if sd > 0 else SL_).copy(); c, s = math.cos(tn), math.sin(tn); sh = v3_(sh[0] * c + sh[2] * s, sh[1], -sh[0] * s + sh[2] * c); ps, e, w = arm(sd, grip, back, along, mesh, pole, sh); arms += ps; sleeve(L, sh, e, w)
        if thing_: arms.append(held(thing_, grip, to))
    V, N, C, H, Q, T, E = [list(q) if 0 else q for q in soldier_body(dict(parts=parts + arms, eyes=False))]; nb = len(PART[BOOT][0]) * 2; at = len(V); arm_v = np.zeros(at, bool); arm_v[nb:] = True
    V = np.vstack([V] + L.V); T = np.vstack([T] + [t + at for t in L.T]); C = np.vstack([C] + L.C); H = np.concatenate([H] + L.H); Q = V.copy(); E = np.zeros(len(T), int); y = V[:, 1].copy()
    if tn and False: pass
    b = P.get('breath', 0); V[:, 1] += .012 * b * np.clip((y - .9) / .5, 0, 1); f = P.get('fwdlean', 0); k = np.clip(y / 1.5, 0, 1.2) ** 1.6; V[:, 2] -= f * k * .9
    ln, tr = P.get('lean', 0), P.get('trail', 0)               # phasing: the top leads, the cloth is left behind
    if ln: V[:, 0] += ln * k + tr * 1.25 * np.clip(1 - y / 1.1, 0, 1) ** 1.4 * np.clip(np.hypot(V[:, 0], V[:, 2]) / .3, .2, 1.3); V[:, 1] = y * (1 - P['squat']) + .10 * np.clip(1 - y / .9, 0, 1) * (V[:, 0] * -np.sign(ln) > .15) * np.abs(V[:, 0]) * 2
    if 'fall' in P:                                            # his legs give way, he goes over backward and the cloak comes down flat on top of him
        f, s = P['fall'], P['sink']; hd = np.clip((y - 1.30) / .15, 0, 1); low = np.clip(1 - y / 1.35, 0, 1); V[:, 2] = V[:, 2] * (1 - .55 * f * (1 - hd)); V[:, 0] *= 1 + .40 * f * low; a = f * math.pi / 2 * .985; up_ = 1 - .10 * f; Y = y * up_; piv = .10 * f
        bow = .20 * math.sin(math.pi * f) * np.sin(np.clip(y / 1.5, 0, 1) * math.pi); z = V[:, 2] - bow; V[:, 1] = Y * math.cos(a) - z * math.sin(a) + piv; V[:, 2] = Y * math.sin(a) + z * math.cos(a); V[:, 1] -= s * .30 * math.sin(math.pi * f); g = .015 + .03 * (rough3(Q, 1) + 1) * .5; V[:, 1] = np.where(V[:, 1] < g, g + (V[:, 1] - g) * .03, V[:, 1])
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    if P.get('fall'): hm = (y > 1.55) & (np.hypot(Q[:, 0], Q[:, 2]) < .2); e = V[hm].mean(0); P['eye'] = [float(e[0]), float(e[1]) + .04, float(e[2])]; a = P['fall'] * math.pi / 2; P['fwd'] = [0, math.sin(a), -math.cos(a)]
    else: P['eye'] = [P.get('lean', 0) * 1.2, 1.70 * (1 - P.get('squat', 0)), -.14 - P.get('fwdlean', 0) * 1.05]
    P['made'] = [V, N, C, H, Q, T, E]; return P['made']
