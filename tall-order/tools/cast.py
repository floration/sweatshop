# cast.py - who eats here. Each function designs one person: build, clothes, head, hair, and what they wear on top of it.
from people import *
PIPE = 0xf4ecd8; GOLD = 0xe0b048; CHROME = 0xe6e2da


def disco():   # open satin shirt, medallion, sideburns
    s = Person('disco', skin=0xc98a5e, hair=0x20140e, top=0x7a3a8a, legs=0xf0e6d2, chest=1.04, sho=1.05); s.shirt(pat=P_PAISLEY, ro=.45, neck=.03, amp=.0045)
    H = s.H; s.patch(s.base, front(poly([(0, H + .195), (.040, H + .40), (.052, H + .425), (-.052, H + .425), (-.040, H + .40)])), (-.07, H + .18, 0), (.07, H + .44, .25), off=.0002, t=.0075, col=SKIN, slot=S_SKIN, kind=K_SKIN, ro=.5, rd=.002, faces=700); s.collar(long=.125, pat=0, ro=.4); s.placket(-.03, .19); s.buttons([.15, .09, .03]); s.trousers(flare=1.35, belt=0xf6f0e2, buckle=GOLD); s.shoes('platform', 0xf2ead8, 0x7a3a1c)
    ch = [s.base.surf((x, H + y, .5), (0, 0, -1)) + V(0, 0, .0055) for x, y in ((-.056, .37), (-.036, .30), (-.012, .245), (.012, .245), (.036, .30), (.056, .37))]; s.on(tube(curve(ch, 5), .0022, GOLD, 6, kind=K_METAL, ro=.2, me=1), B_BODY); c = s.base.surf((0, H + .225, .5), (0, 0, -1)); s.on(lathe([(0, .004), (.012, .0045), (.016, .003), (.0175, .0045), (.0185, .003), (.0185, 0), (0, 0)], GOLD, 24, kind=K_METAL, ro=.2, me=1).moved(rotx(math.pi / 2 - .25), c + V(0, .006, .006)), B_BODY)
    s.head(jaw=1.12, chin=1.25, nose=(1.15, 1.1, 1.05, .4), brow=.6, browt=1.35, eye=.86, beard=.35, bw=1.05); q = s.scalp(); q.ops.clear(); q.res = .0042
    curls(s, q, .020, .0225, 135, top=.314, low=.13, jit=.2)
    for x in (-1, 1): q.cone((x * .109, .235, .020), (x * .103, .148, .038), .015, .014, k=.012, flat=.6, side=(1, 0, 0))
    s.hairmesh(q, 12000, .30, .42); return s


def curls(s, q, off, r, n, top=.31, low=.12, jit=.35, seed=1, lift=0., k=.004):
    """a head of round curls, none of them in the face"""
    cutface(s, q.ell((0, .240, -.018), (.119, .124, .130), k=.02), .118, top - .004); rn = np.random.RandomState(seed)
    for i in range(n):
        y = 1 - 2 * (i + .5) / n; a = i * 2.399963; c = math.sqrt(1 - y * y); d = V(math.sin(a) * c, y, math.cos(a) * c); p = V(0, .240, -.018) + d * (V(.111, .118, .124) + off * (1 + lift * max(0, y)) * (1 + jit * (rn.rand() - .5))); hl = top - (abs(p[0]) / .125) ** 3 * .075
        if p[2] > .030 and p[1] < hl + .004 or p[1] < low + (.05 if p[2] > -.03 else 0): continue
        q.ell(p, r * (1 + .5 * (rn.rand() - .5)), k=k)
    q.res = .0036


def cutface(s, q, w=.112, top=.300, low=.05, k=.010):   # keep the face free: everything in front of the ears and below the hairline goes
    q._add(lambda x, y, z: np.maximum(np.maximum(y - (top - (np.abs(x) / w) ** 3 * .055), np.abs(x) - w * .93), .034 + (y < low) * 0 - z), (-w, -.1, .03), (w, top, .25), k, '-')


def beehive():
    s = Person('beehive', fem=True, skin=0xf0c4a2, hair=0x7a2c16, top=0x2f8f8a, legs=0xe9c7a4, belly=.15, hips=1.05); s.shirt(pat=P_DOTS, upto=.36, cuff=False, neck=.02, amp=.0025); s.arms(.36); skirt(s, S_TOP, P_DOTS); s.collar(long=.062, col=0xfaf4e6, slot=0); s.belt(0xfaf4e6, GOLD, y=.074, h=.014); s.buttons([.33, .28, .23, .18, .13], 0xfaf4e6); s.shoes('loafer', 0xfaf4e6, 0xc8b89a); legs(s)
    pearls(s); s.head(jaw=.86, chin=.85, nose=(.86, .85, .85, 0), eye=1.12, tilt=.12, lash=1.3, lips=(.86, .16, .16), full=1.15, shadow=0x3aa0a0, browt=.62, blush=1.1, cheek=1.05); q = Sculpt(.0044); q.ell((0, .244, -.018), (.124, .126, .132), k=.02)
    for a, b, r, y in ((.128, .134, .06, .330), (.122, .126, .05, .385), (.106, .110, .05, .440), (.080, .084, .045, .487)): q.ell((0, y, -.030), (a, r, b), k=.035)
    q.fn(lambda x, y, z, d: .0045 * np.sin(np.arctan2(x, z + .03) * 5 + y * 95 + 1.2 * noise(x * 10, y * 6, z * 10, 3)) * sstep(.30, .36, y) + .0013 * np.sin(np.arctan2(x, z + .02) * 34 + y * 60 + 3 * noise(x * 10, y * 7, z * 10, 4)))
    for x in (-1, 1): s.lock(q, [(x * .100, .30, .060), (x * .122, .245, .050), (x * .126, .190, .034), (x * .117, .150, .040)], .020, flat=.6)
    for k in range(8): a = -.85 + k * .245; s.lock(q, [s.skullpt(a * .6 + .25, .75, .012), s.skullpt(a, .62, .026), s.skullpt(a * 1.25 - .1, .70, .016)], .024, flat=.7)
    cutface(s, q, .116, top=.298); s.hairmesh(q, 10000, .16, .45); band = tube([(math.sin(a) * .130, .348 + .02 * math.cos(a), -.028 + math.cos(a) * .136) for a in np.linspace(0, 2 * math.pi, 40, False)], .0085, 0xf6c24a, 8, True, flat=.45, side=(0, 1, 0), kind=K_CLOTH, ro=.5); s.on(band.moved(np.eye(3), s.hp), B_HEAD)
    glasses(s, 'cat', 0x1c1410); earrings(s, 'ball', 0xf6c24a); return s


def skirt(s, slot, pat, col=WHITE, length=.36):
    """a dress over the lap: one cloth over both thighs down past the knee"""
    H = s.H; q = Sculpt(.0066); q.col(col); q.ell((0, H + .0, -.008), (.160 * s.hips + .03 * s.belly, .125, .134 + .03 * s.belly), k=.05); lg = [s.leg(i) for i in (0, 1)]
    for i in (0, 1): A, K, f = lg[i]; q.cone(A, K + nrm(K - A) * .025, .094, .076, k=.09); q.cone(K + nrm(K - A) * .02, K + (f - K) * .32, .076, .080, k=.03)
    A = (lg[0][0] + lg[1][0]) / 2; K = (lg[0][1] + lg[1][1]) / 2; f = (lg[0][2] + lg[1][2]) / 2; q.cone(A, K, .075, .062, k=.07); q.cone(K + V(0, -.02, .02), K + (f - K) * .30, .062, .070, k=.05); u = nrm(f - K); e = K + (f - K) * .30
    q._add(lambda x, y, z: np.maximum(np.abs(x) - .150, np.maximum(e[1] - .015 - y, np.abs(z - e[2]) - .085)) * .7 if False else np.sqrt((np.maximum(np.abs(x) - .105, 0)) ** 2 + ((z - e[2]) * .9) ** 2 + np.maximum(np.maximum(y - e[1] - .05, e[1] - .2 - y), 0) ** 2) - .062, (-.18, e[1] - .2, e[2] - .1), (.18, e[1] + .05, e[2] + .1), .01, '-') if False else None
    q.fn(lambda x, y, z, d: np.maximum(np.where((z > .15), (y - e[1]) * u[1] + (z - e[2]) * u[2], -1) - d, 0)); q.fn(lambda x, y, z, d: np.maximum(np.where((z > e[2] - .11) & (y < e[1] + .035), -d - .008, -1) - d, 0) if False else 0 * d); q.fn(lambda x, y, z, d: -.004 * np.sin(x * 95 + noise(x * 9, y * 9, z * 9, 2) * 5) * sstep(.05, .3, z) - .003 * (noise(x * 16, y * 10, z * 16, 3) - .5)); q.fn(lambda x, y, z, d: np.maximum(y - (H + .06) - d, 0))
    p = q.mesh(4200, K_CLOTH, .9); p.M[:, 3] = pat; s.rig_legs(p); x = p.P[:, 0]; mid = np.clip(np.abs(x) / .06, 0, 1); p.S[:] = slot; q = p.P[p.T]; side = (np.abs(p.N[p.T].mean(1)[:, 0]) > .74)[:, None, None]; corners(p, np.where(side, q[:, :, [2, 1]], np.stack([q[:, :, 0], q[:, :, 1] - q[:, :, 2]], 2))); s.add(p)


def legs(s, col=None):   # stockings below a skirt
    for i in (0, 1): A, K, f = s.leg(i); q = Sculpt(.005); q.col(col or WHITE); q.cone(K, K + (f - K) * .35, .050, .052, k=.02); q.cone(K + (f - K) * .35, f, .050, .030, k=.02); q.ell(K + (f - K) * .32 + V(0, 0, -.012), (.047, .09, .046), k=.02); p = q.mesh(700, K_SKIN, .45); s.on(p, B_SHR + 3 * i, S_LEGS)


def pearls(s, r=.0062, col=0xfbf3e4, n=30, R=.070):
    b = s.tor; H = s.H
    for k in range(n): a = 2 * math.pi * k / n; p = V(math.sin(a) * R, H + .418 - math.cos(a) * .022 - (.010 if math.cos(a) > 0 else 0), math.cos(a) * R * 1.02 - .004); d = float(b.at(np.array([p]))[0]); p = p + b.grad(np.array([p]))[0] * (r * .9 - d) if d < r * .9 else p; s.on(ball(p, r, col, 10, ro=.18), B_BODY)


def glasses(s, kind, col, lens=None):
    ex, ey, ez = s.eye; y = ey - .004; hp = s.hp; fz = max(float(s.hsc.surf((x * ex + dx, y + dy, .3), (0, 0, -1))[2]) for x in (-1, 1) for dx in (-.03, 0, .03) for dy in (-.02, .02)); z = max(fz + .004, .122); bz = float(s.hsc.surf((0, ey + .002, .3), (0, 0, -1))[2]) + .004
    for x in (-1, 1):
        n = 28; pts = []
        for k in range(n):
            a = 2 * math.pi * k / n; c, si = math.cos(a), math.sin(a)
            if kind == 'round': px, py = c * .031, si * .031
            elif kind == 'cat': px, py = c * .034 + max(0, c) * max(0, si) * .014, si * .0235 + max(0, c) * max(0, si) * .020
            elif kind == 'big': px, py = np.sign(c) * abs(c) ** .65 * .038, np.sign(si) * abs(si) ** .65 * .033 - .002
            else: px, py = np.sign(c) * abs(c) ** .55 * .033, np.sign(si) * abs(si) ** .55 * .024
            pts.append((x * (ex + .002 + px), y + py, z - (px + .03) ** 2 * 1.6))
        s.on(tube(pts, .0026 if kind == 'round' else .0040, col, 8, True, kind=K_METAL if kind == 'round' else K_NONE, ro=.22, me=1 if kind == 'round' else 0).moved(np.eye(3), hp), B_HEAD)
        if lens is not None:
            bm = bmesh.new(); bm.faces.new([bm.verts.new(p) for p in pts]); p = frombm(bm, lens, K_GLASS, .05); p.AO[:] = .45; s.on(p.moved(np.eye(3), hp), B_HEAD)
        ox = ex + (.036 if kind == 'cat' else .040 if kind == 'big' else .034); oy = y + (.019 if kind == 'cat' else .006); s.on(tube(curve([(x * ox, oy, z - .0075), (x * .112, oy, z - .030), (x * .1185, oy - .004, .030), (x * .1200, oy - .008, -.018), (x * .116, oy - .030, -.036)], 4), .0026, col, 6, flat=1.5, side=(1, 0, 0), kind=K_METAL if kind == 'round' else K_NONE, ro=.22, me=1 if kind == 'round' else 0).moved(np.eye(3), hp), B_HEAD)
    s.on(tube(curve([(-ex + .030, y + .004, z), (0, y + .010, max(z + .004, bz + .002)), (ex - .030, y + .004, z)], 5), .0030, col, 7, kind=K_METAL if kind == 'round' else K_NONE, ro=.22, me=1 if kind == 'round' else 0).moved(np.eye(3), hp), B_HEAD)


def earrings(s, kind, col):
    for x in (-1, 1):
        c = s.hp + V(x * .1165, .166, -.008)
        if kind == 'ball': s.on(ball(c, .0085, col, 14, ro=.2), B_HEAD)
        else: s.on(tube([(0, math.cos(a) * .024 - .022, math.sin(a) * .024) for a in np.linspace(0, 2 * math.pi, 28, False)], .0026, col, 7, True, kind=K_METAL, ro=.2, me=1).moved(roty(x * .3), c), B_HEAD)


def stache(s, kind='walrus', col=HAIR):
    q = Sculpt(.0019); q.col(col); f = lambda x, y: float(s.hsc.surf((x, y, .3), (0, 0, -1))[2]); y0 = .146
    P = {'walrus': [(.002, .150), (.018, .143), (.034, .130), (.042, .112)], 'fu': [(.002, .149), (.020, .145), (.036, .130), (.041, .106), (.040, .078)], 'neat': [(.002, .147), (.016, .143), (.030, .137), (.038, .133)], 'handle': [(.002, .148), (.018, .142), (.034, .136), (.048, .143), (.054, .156)]}[kind]; R = {'walrus': [.012, .0145, .0125, .004], 'fu': [.0085, .0095, .0090, .0085, .003], 'neat': [.0075, .0085, .0065, .002], 'handle': [.0105, .0120, .0085, .0052, .0026]}[kind]
    for x in (-1, 1): c = curve([(x * a, b, f(x * a, b) + .0015) for a, b in P], 4); q.chain(c, list(np.interp(np.linspace(0, 1, len(c)), np.linspace(0, 1, len(R)), R)), k=.004, flat=.8, side=(0, 0, 1))
    q.fn(lambda x, y, z, d: .0006 * np.sin((np.abs(x) * 1.0 + y * .55) * 800 + 2 * noise(x * 50, y * 50, z * 50, 1))); p = q.mesh(2000, K_HAIR, .75); n = noise(p.P[:, 0] * 200, p.P[:, 1] * 60, p.P[:, 2] * 60, 3); p.C *= (.84 + .32 * n)[:, None]; s.on(p.moved(np.eye(3), s.hp), B_HEAD, S_HAIR if col == HAIR else 0)


def waiter():
    s = Person('waiter', stand=True, pose='waiter', skin=0xe2a67c, hair=0x3c1d10, top=0xfaf5e8, legs=0x241c1a, chest=1.02); s.shirt(neck=.03); s.collar(long=.080); s.placket(.15, .39); s.trousers(flare=1.1, belt=None); s.shoes('loafer', 0x1c1410, 0x100c0a); s.vest(0x8a2418, bottom=.018, v=.17, bcol=GOLD); apron(s)
    H = s.H; bow = Sculpt(.003); bow.col(0x1c1410); c = s.base.surf((0, H + .398, .4), (0, 0, -1)) + V(0, .012, .014)
    for x in (-1, 1): bow.cone(c + V(x * .004, 0, 0), c + V(x * .030, 0, -.004), .006, .0175, k=.004, flat=.55, side=(0, 0, 1))
    bow.ell(c + V(0, 0, .002), (.0085, .0095, .0085), k=.003); s.on(bow.mesh(700, K_CLOTH, .5), B_BODY)
    s.head(jaw=1.02, chin=1.05, nose=(1.1, .95, 1.0, .2), browt=1.2, eye=1.05, ear=1.12, blush=.6); stache(s, 'handle'); q = Sculpt(.0040); parted(s, q); s.hairmesh(q, 7000, .2, .40); return s


def onskull(p, off): c = V(0, .238, -.014); r = V(.111, .118, .124); d = (np.array(p, float) - c) / r; return c + nrm(d) * r + nrm(d * r) * off


def parted(s, q, x0=.050, off=.012, r=.021, top=.306, side=.205, vol=1., back=-.62, burns=.172, wave=0., n=15):
    """combed hair with a parting at x0; every lock starts on the hairline or the parting and lies on the skull"""
    cutface(s, q.ell((0, .238, -.014), (.118, .125, .131), k=.02), .118, top)
    for k in range(n):
        t = k / (n - 1); z = .092 - .185 * t; f = vol * (.55 if k == 0 else 1.05 if k == 1 else 1.4 if t < .35 else 1.); z = .104 if k == 0 else z
        for sg, xs in ((-1, (x0, x0 - .055, x0 - .115, -.125, -.128)), (1, (x0 + .006, x0 + .035, .105, .122, .124))):
            ys = (.36, .37, .33, .265, side); zs = (z, z * 1.03, z * 1.0, z * .92 - .004, z * .75 - .012); p = [onskull((a, b, c), off * g * f) for a, b, c, g in zip(xs, ys, zs, (.35, 1.25, 1.2, .95, .55))]
            if wave: p = [a + V(0, wave * math.sin(j * 2.1 + k), 0) for j, a in enumerate(p)]
            s.lock(q, p, r, flat=.55, k=.004)
    for k in range(11): a = math.pi + (k - 5) * .27; s.lock(q, [s.skullpt(a, .85, off * .9), s.skullpt(a, .25, off), s.skullpt(a, -.30, off * .6), s.skullpt(a, back, -.004)], r, flat=.55, k=.004)
    for x in (-1, 1): q.cone((x * .111, .240, .016), (x * .107, burns, .026), .013, .010, k=.010, flat=.6, side=(1, 0, 0))
    q.fn(lambda x, y, z, d: .0007 * np.sin((x * .3 + z + y * .2) * 900 + 4 * noise(x * 30, y * 30, z * 30, 7)))


def apron(s, col=0xfaf5e8, bib=False, long=.40):
    H = s.H; q = Sculpt(.0048); q.col(col); W = s.torso(.004); W.cone((0, H - .02, .0), (0, H - .62, .022), .152 + .05 * s.belly, .205 + .05 * s.belly, k=.06); W.fn(lambda x, y, z, d: .0075 * np.sin(np.arctan2(x, z) * 12 + 2 * noise(x * 6, y * 3, z * 6, 3)) * np.clip((H - .02 - y) * 5, 0, 1)); top = H + (.33 if bib else .040)
    def m(x, y, z): return np.maximum(np.maximum(y - top, H + .040 - long - y), np.maximum(-.010 - z, np.where(y > H + .06, np.abs(x) - .105 - np.maximum(0, H + .13 - y) * 1.2, -1)))
    q.layer(W, .010, .0085, m, (-.34, H + .04 - long, -.05), (.34, top, .36), rd=.004); p = q.mesh(3800, K_CLOTH, .92); P = p.P; lo = sstep(H - .05, H - .30, P[:, 1]) * .55; p.B[:, 0] = B_BODY; p.B[:, 1] = np.where(P[:, 0] < 0, B_THR, B_THL); p.W[:] = lo * np.clip(np.abs(P[:, 0]) / .05, 0, 1); s.add(p)
    s.patch(W, lambda x, y, z: np.abs(y - H - .040) - .013, (-.32, H + .02, -.3), (.32, H + .06, .34), off=.0155, t=.008, col=col, slot=0, faces=900, rd=.004); z = -W.surf((0, H + .04, -.5), (0, 0, 1))[2] + .018
    for x in (-1, 1): s.on(tube(curve([(0, H + .042, -z), (x * .034, H + .064, -z - .012), (x * .054, H + .044, -z - .014), (x * .030, H + .024, -z - .010), (0, H + .042, -z - .002)], 5), .0100, col, 6, flat=.35, side=(0, 0, 1), kind=K_CLOTH, ro=.9), B_BODY); s.on(tube(curve([(0, H + .042, -z - .002), (x * .020, H - .02, -z - .010), (x * .042, H - .10, -z - .012)], 5), .0110, col, 6, flat=.25, side=(1, 0, 0), kind=K_CLOTH, ro=.9), B_BODY)
    s.on(ball((0, H + .042, -z - .004), (.011, .012, .009), col, 12, kind=K_CLOTH, ro=.9), B_BODY)
    if bib: s.on(tube([(math.sin(a) * .066, H + .405 - math.cos(a) * .030, math.cos(a) * .074 - .004) for a in np.linspace(.5, 2 * math.pi - .5, 26)], .0085, col, 6, flat=.35, side=(0, 1, 0), kind=K_CLOTH, ro=.9), B_BODY)


def beard(s, full=1., low=0., faces=3000):
    """follows the jaw; stays clear of the mouth in every mood"""
    for m, h in enumerate(s.hscs): beard1(s, h, -.030 if m == 1 else 0., full, low, faces); s.heads[m].append(s.parts.pop())


def beard1(s, h, dy, full, low, faces):
    q = Sculpt(.0034); q.col(HAIR)
    def f(x, y, z): y = y - dy * np.exp(-(x / .045) ** 2) * sstep(.03, .07, y); a = h._run(x, y, z); th = mix(.0065, .012 + .016 * full, sstep(.150, .060, y)) * (.45 + .55 * sstep(-.035, .045, z)); m = np.maximum(np.maximum(y - (.086 + np.minimum((np.abs(x) / .058) ** 2.4, 2.0) * .046), .034 - low - y), -.012 - z); a, m = a - th, np.broadcast_to(m, a.shape); g = np.maximum(.012 - np.abs(a - m), 0) / .012; return np.maximum(a, m) + g * g * .003
    q._add(f, (-.13, .01 - low, -.02), (.13, .20, .16), 0, '+')
    q.fn(lambda x, y, z, d: .0022 * sstep(.120, .075, y) * np.sin(np.arctan2(x, z) * 46 + y * 60 + 4 * noise(x * 26, y * 18, z * 26, 1))); s.hairmesh(q, faces, .22, .75)


def cap(s, line, off, t, col, kind=K_CLOTH, ro=.85, faces=2600, rd=.004, top=9., fnc=None, em=0):
    """a hat that sits on the skull: line(x, z) is the height of its rim"""
    q = Sculpt(.0044); q.col(col); q.layer(s.scalp(0.), off, t, lambda x, y, z: np.maximum(line(x, z) - y, y - top), (-.16, .15, -.18), (.16, .42, .16), rd=rd)
    if fnc: q.fn(fnc)
    p = q.mesh(faces, kind, ro); p.M[:, 3] = em; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .12; p.UV[:, 1] = p.P[:, 1]; return s.on(p.moved(np.eye(3), s.hp), B_HEAD)


def sidehair(s, low=.13, off=.010, r=.020, a0=1.15, faces=3400, up=.30, streak=.2):
    """what shows under a hat: sides and back"""
    q = Sculpt(.0042); n = 17
    for k in range(n): a = a0 + (2 * math.pi - 2 * a0) * k / (n - 1); e = -.42 if abs(a - math.pi) > 1.2 else -.72; s.lock(q, [s.skullpt(a, .55, off * .6), s.skullpt(a, .10, off), s.skullpt(a + .03, e, off * .4)], r, flat=.55, k=.005)
    for x in (-1, 1): q.cone((x * .111, .250, .014), (x * .107, .165, .026), .013, .010, k=.010, flat=.6, side=(1, 0, 0))
    q.fn(lambda x, y, z, d: .0008 * np.sin(np.arctan2(x, z) * 60 + 4 * noise(x * 30, y * 20, z * 30, 3))); s.hairmesh(q, faces, streak, .5)


def trucker():
    s = Person('trucker', belly=.95, skin=0xe8a888, hair=0x6a4424, top=0xb8402a, legs=0x3e5470, hips=1.12, sho=1.04); s.shirt(pat=P_PLAID, upto=.74, amp=.004); s.arms(.74); s.collar(long=.078, pat=P_PLAID); s.placket(-.02, .39, pat=P_PLAID); s.buttons([.33, .25, .17, .09, .02]); s.pocket(.082, .26, pat=P_PLAID); s.pocket(-.082, .26, pat=P_PLAID); s.trousers(kind=K_DENIM, flare=.35, belt=0x4a2814, buckle=GOLD); s.shoes('boot', 0x8a5a2c, 0x2a1a10)
    s.head(jaw=1.22, chin=1.1, cheek=1.22, nose=(1., 1.25, 1.30, .1), eye=.86, browt=1.35, blush=1., ear=1.15, beard=.45, old=.4); stache(s, 'walrus'); sidehair(s); cap(s, lambda x, z: .288 - .10 * np.abs(x) - .05 * np.minimum(z, 0) * 0, .013, .008, 0xf2ead6, faces=2200)
    f = Sculpt(.0042); f.col(0xd8862a); f.layer(s.scalp(0.), .0215, .010, lambda x, y, z: np.maximum(np.maximum(.286 - y, .035 - z), y - .372), (-.15, .27, .0), (.15, .40, .16), rd=.006); s.on(f.mesh(1500, K_CLOTH, .8).moved(np.eye(3), s.hp), B_HEAD)
    def brim(x, y, z): a, m = np.broadcast_arrays(np.abs(y - (.302 - x * x * 3.0 - (z - .1) * .22)) * .85 - .0055, (np.sqrt((x / .108) ** 2 + ((z - .085) / .128) ** 2) - 1) * .10); h = np.maximum(.006 - np.abs(a - m), 0) / .006; return np.maximum(a, m) + h * h * .0015
    b = Sculpt(.0027); b.col(0xd8862a); b._add(brim, (-.115, .22, .05), (.115, .32, .22), 0, '+'); s.on(b.mesh(1200, K_CLOTH, .8).moved(np.eye(3), s.hp), B_HEAD)
    s.on(ball((0, .392, -.014), (.009, .005, .009), 0xd8862a, 12), B_HEAD) if False else None; c = s.scalp(.0275).surf((0, .335, .4), (0, 0, -1)); R = rotx(-.42); s.on(slab([(math.cos(a) * .040, math.sin(a) * .025) for a in np.linspace(0, 2 * math.pi, 28, False)], .006, 0xfaf4e6, .002, R=R, c=tuple(s.hp + c), kind=K_CLOTH, ro=.8), B_HEAD); s.on(slab([(-.024, -.006), (.024, -.006), (.030, .002), (.012, .003), (.008, .011), (-.024, .011)], .003, 0xb03020, .001, R=R, c=tuple(s.hp + c + R @ V(0, 0, .0036)), kind=K_CLOTH, ro=.8), B_HEAD); return s


def afro():
    s = Person('afro', fem=True, skin=0x7a4a2c, hair=0x1c120c, top=0xe08a24, legs=0x5a3520, hips=1.04); s.shirt(kind=K_KNIT, amp=.003); s.ribs(.425); s.trousers(flare=1.4, belt=0xe8dcc0, buckle=GOLD); s.shoes('platform', 0x8a4a22, 0xd8b888); s.vest(0x6a3a20, off=.008, bottom=-.05, v=.36, arm=.142, buttons=0, open=.036, kind=K_CORD)
    s.head(jaw=.90, chin=.9, nose=(.84, 1.25, 1.05, 0), eye=1.10, tilt=.10, lash=1.2, iris=0x3a2210, lips=(.88, .42, .38), full=1.35, browt=.75, blush=.35, shadow=0xc8862a, sha=.45, cheek=1.1); q = Sculpt(.0056); q.ell((0, .285, -.030), (.188, .180, .172), k=.02); q.ell((0, .20, -.05), (.165, .13, .14), k=.05); q._add(lambda x, y, z: np.maximum(np.maximum(y - (.312 - (np.abs(x) / .13) ** 4 * .05), np.abs(x) - .118), .012 - z), (-.13, .02, .01), (.13, .312, .25), .016, '-')
    q.fn(lambda x, y, z, d: -.0125 * (np.abs(noise(x * 46, y * 46, z * 46, 1) - .5) * 2) ** .8 + .006); s.hairmesh(q, 11000, .34, .9); earrings(s, 'hoop', GOLD); b = s.base; s.on(tube([(math.sin(a) * .125, s.H + .355 - .11 * max(0, math.cos(a)) ** 1.5, 0) for a in ()] or [(0, 0, 0), (0, .001, 0)], .001, GOLD, 4), B_BODY) if False else None; return s


def business():
    s = Person('business', belly=.55, skin=0xf0bc98, hair=0x5a4030, top=0xf4efe2, legs=0x5a4a3a, chest=1.03); s.shirt(cuffcol=None); s.collar(long=.072); s.placket(.05, .39); s.tie(0xc05a1e, P_STRIPE, .040); s.trousers(flare=.8, belt=0x2a1a10); s.shoes('loafer', 0x3a2014, 0x1a100a); s.jacket(0xffffff, slot=S_LEGS, pat=P_PIN); s.head(jaw=1.08, chin=1., nose=(1.15, 1.05, 1.15, .5), eye=.92, browt=1.5, blush=.8, ear=1.2, old=.8, long=.4)
    q = Sculpt(.0040); n = 15
    for k in range(n): a = 1.30 + (2 * math.pi - 2.6) * k / (n - 1); e = -.36 if abs(a - math.pi) > 1.2 else -.66; s.lock(q, [s.skullpt(a, .22 + .12 * abs(math.sin(a)), .001), s.skullpt(a, .0, .011), s.skullpt(a, e, .004)], .020, flat=.6, k=.005)
    for k in range(5): z = .035 - k * .020; s.lock(q, [onskull((-.112, .262, z * .7), .003), onskull((-.075, .33, z), .002), onskull((0, .37, z * 1.05), .001), onskull((.075, .335, z * 1.1), .002)], .0070, flat=.45, k=.002)
    s.hairmesh(q, 4200, .2, .5); glasses(s, 'square', 0x2a1a10); return s


def longhair(s, col_streak=.18, down=-.045, faces=9000, band=None):
    q = Sculpt(.0042); cutface(s, q.ell((0, .238, -.014), (.118, .125, .131), k=.02), .114, .315); n = 12
    for sg in (-1, 1):
        for k in range(n):
            t = k / (n - 1); z = .078 - .150 * t; w = 1 + .10 * math.sin(k * 2.3); zz = z * .85 - .012; s.lock(q, [onskull((sg * .003, .37, z), .004), onskull((sg * .060, .352, z * 1.05), .011), onskull((sg * .112, .290, z), .013), (sg * .128 * w, .205, zz), (sg * .124 * w, .10, zz - .004 + .020 * (1 - t)), (sg * (.112 + .010 * math.sin(k)), down + .012 * math.sin(k * 1.7), zz + .024 * (1 - t))], .024, flat=.5, k=.004)
    for k in range(9): a = math.pi + (k - 4) * .30; p = s.skullpt(a, .1, .012); s.lock(q, [s.skullpt(a, 1.2, .004), s.skullpt(a, .6, .012), p, p + V(0, -.10, -.002), p + V(p[0] * -.06, -.20 + .012 * math.sin(k * 2), .020)], .026, flat=.5, k=.004)
    q.fn(lambda x, y, z, d: .0008 * np.sin(np.arctan2(x, z) * 75 + 3 * noise(x * 22, y * 9, z * 22, 3))); s.hairmesh(q, faces, col_streak, .42)


def headband(s, col, y=.295, off=.017, h=.009, pat=0):
    q = Sculpt(.0036); q.col(col); q._add(lambda x, yy, z, b=s.scalp(0.): np.maximum(b._run(x, yy, z) - off, np.abs(yy - y - z * .10) - h), (-.16, y - .04, -.18), (.16, y + .04, .16), 0, '+'); p = q.mesh(1200, K_CLOTH, .85); p.M[:, 3] = pat; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .13; p.UV[:, 1] = p.P[:, 1]; s.on(p.moved(np.eye(3), s.hp), B_HEAD)


def hippie():
    s = Person('hippie', fem=True, skin=0xf2c8a6, hair=0xb87c3c, top=0xf2e2c0, legs=0x4a6484, hips=1.02); s.shirt(pat=P_FLORAL, neck=.015, r=(.064, .060, .062, .052), amp=.005); s.trousers(kind=K_DENIM, flare=1.7, belt=0x9a5a2a, buckle=CHROME); s.shoes('loafer', 0x9a6234, 0x5a3418)
    H = s.H; beads(s, [0xc84a2a, 0xe8b83a, 0x3a8a80, 0xf2e6cc], .115); s.head(jaw=.88, chin=.88, nose=(.82, .85, .92, -.3), eye=1.14, iris=0x3a7a5a, lash=.7, lips=(.95, .60, .58), browt=.8, blush=.9, freckles=1); longhair(s, .16); headband(s, 0xb0402a, .312, .0300, .0085); glasses(s, 'round', GOLD, 0xe0803a); return s


def beads(s, cols, drop=.10, r=.0068, n=34):
    b = s.tor; H = s.H
    for k in range(n):
        a = 2 * math.pi * k / n; f = max(0, math.cos(a)); p = V(math.sin(a) * (.072 + .006 * f), H + .412 - drop * f ** 1.6 + (.012 if f == 0 else 0), math.cos(a) * .072 - .004)
        for _ in range(3): d = float(b.at(np.array([p]))[0]); g = b.grad(np.array([p]))[0]; p = p + g * (r * .8 - d) if f > .05 or d < r * .8 else p
        s.on(ball(p, r, cols[k % len(cols)], 9, ro=.35), B_BODY)


def granny():
    s = Person('granny', fem=True, belly=.5, skin=0xf2cbb0, hair=0xd8d4cc, top=0xf6eede, legs=0x8a5a7a, hips=1.12, chest=1.04); s.shirt(neck=.03, amp=.003); s.collar(long=.052, stand=.030); s.buttons([.33, .27, .21]); skirt(s, S_LEGS, P_TWEED); legs(s, 0xd8b090); [p.slot(0) for p in s.parts[-2:]]; s.shoes('loafer', 0x5a3040, 0x2a1a1c); s.jacket(0xb8708a, kind=K_KNIT, lapel=0, buttons=0, v=.33, off=.013, r=(.070, .062, .058, .052)); s.buttons([.04, -.01], 0xf4e6d0, x=.012, base=s.base, off=.006, r=.008); pearls(s, .0056, n=26, R=.074)
    s.head(jaw=.98, chin=.92, cheek=1.2, nose=(1.0, 1.0, 1.15, .2), eye=.92, lash=.4, lips=(.92, .42, .44), browt=.7, blush=1.25, old=1., iris=0x4a7a9a); q = Sculpt(.0042); cutface(s, q.ell((0, .238, -.014), (.117, .124, .130), k=.02), .118, .318); n = 21
    for k in range(n): a = -1.55 + 3.1 * k / (n - 1); t = abs(a) / 1.55; h0 = .318 - .060 * t ** 2; p0 = V(math.sin(a) * .113, h0, math.cos(a) * .110 - .010); s.lock(q, [onskull(p0, .003), onskull(p0 * V(.98, 1.08, .75), .014), onskull((p0[0] * .72, .352, -.045), .016), (p0[0] * .25, .372, -.085)], .021, flat=.55, k=.004)
    for k in range(13): a = math.pi + (k - 6) * .26; s.lock(q, [s.skullpt(a, -.68, .0), s.skullpt(a, -.1, .012), s.skullpt(a, .45, .013), V(math.sin(a) * .03, .372, -.095)], .021, flat=.55, k=.004)
    q.ell((0, .388, -.088), (.056, .042, .052), k=.006); q.fn(lambda x, y, z, d: .0024 * np.sin(np.arctan2(x, z + .088) * 9 + np.sqrt(x * x + (z + .088) ** 2) * 160) * (y > .372) + .0006 * np.sin((x + z) * 800 + 3 * noise(x * 30, y * 30, z * 30, 2))); s.hairmesh(q, 9000, .10, .5); glasses(s, 'cat', 0x8a5aa0); earrings(s, 'ball', 0xfbf3e4); return s


def teen():
    s = Person('teen', skin=0xf0bd94, hair=0xc89038, top=0xf4ecd8, legs=0x4a6484, chest=.94, sho=.96, belly=-.15); s.shirt(pat=P_STRIPE, upto=.34, cuffcol=0x2f6a5a, amp=.004, neck=.018); s.arms(.34); H = s.H; s.patch(s.base, lambda x, y, z: np.maximum(np.maximum(np.sqrt(x * x + (z + .004) ** 2) - .082, y - H - .43), H + .37 - y), (-.1, H + .36, -.1), (.1, H + .44, .1), off=.002, t=.008, col=0x2f6a5a, slot=0, faces=700, rd=.004); s.trousers(kind=K_DENIM, flare=1.1, belt=0xe8dcc0, buckle=CHROME); s.shoes('sneaker', 0xc23a28, 0xf4efe2)
    s.head(jaw=.94, chin=.92, nose=(.80, .90, 1.0, -.4), eye=1.10, iris=0x3a6a9a, browt=1.1, blush=.9, freckles=1.6, ear=1.2, mouth=1.12); mop(s); return s


def mop(s, faces=11000, fringe=.274, side=.150, back=.055, r=.024):
    q = Sculpt(.0042); cutface(s, q.ell((0, .240, -.016), (.120, .126, .132), k=.02), .116, .312); n = 34; rn = np.random.RandomState(4); C = V(.015, .388, -.035); q.ell((0, .262, -.018), (.126, .126, .134), k=.02); cutface(s, q, .118, .306)
    for k in range(n):
        a = 2 * math.pi * k / n + .04 * rn.randn(); f = math.cos(a); end = mix(side, fringe, sstep(.35, .75, f)) if f > 0 else mix(side, back, sstep(0, .7, -f)); end += .012 * rn.randn() * .8; sw = .10 * (1 if f > 0 else .4); e0 = math.asin(np.clip((end - .238) / .124, -.95, .95)); s.lock(q, [C + V(math.sin(a), 0, f) * .012, s.skullpt(a + sw * .3, 1.0, .018), s.skullpt(a + sw, mix(e0, 1., .45), .022), s.skullpt(a + sw * 2.2, e0, .012 + .008 * rn.rand())], r, flat=.52, k=.004)
    q.fn(lambda x, y, z, d: .0008 * np.sin(np.arctan2(x, z + .03) * 62 + 4 * noise(x * 22, y * 12, z * 22, 3))); s.hairmesh(q, faces, .18, .5)


def lumber():
    s = Person('lumber', belly=.3, skin=0xd89a78, hair=0x9a4a1e, top=0x2f6a4a, legs=0x5a4630, chest=1.08, sho=1.06); s.shirt(pat=P_PLAID, amp=.004); s.trousers(kind=K_CORD, flare=.5, belt=0x3a2010, buckle=CHROME); s.shoes('boot', 0x7a4a20, 0x1a100a); s.vest(0xc8642a, off=.016, bottom=-.03, v=.20, arm=.150, buttons=4, bcol=CHROME, t=.022, kind=K_CLOTH, open=0.); H = s.H; s.ribs(.418, 0xf0e2c4, 0, .040, r=.066)
    for y in (.02, .10, .18, .26): s.fnq = None
    s.head(jaw=1.15, chin=1.1, nose=(1.0, 1.15, 1.15, 0), eye=.90, browt=1.6, blush=1.1, iris=0x4a7a6a, ear=1.05); beard(s, 1.3, .02, 4600); stache(s, 'walrus'); sidehair(s, streak=.25)
    cap(s, lambda x, z: .272 + 0 * x, .016, .014, 0xc23a28, K_KNIT, .95, 3000, .008, fnc=lambda x, y, z, d: .0014 * np.sin(np.arctan2(x, z + .014) * 44)); cap(s, lambda x, z: .272 + 0 * x, .027, .013, 0xc23a28, K_KNIT, .95, 2000, .008, top=.315, fnc=lambda x, y, z, d: .0016 * np.sin(np.arctan2(x, z + .014) * 44)); pom = Sculpt(.0048); pom.col(0xf0e2c4); pom.ell((0, .398, -.016), .032); pom.fn(lambda x, y, z, d: -.007 * noise(x * 110, y * 110, z * 110, 1)); s.on(pom.mesh(1300, K_KNIT, .95).moved(np.eye(3), s.hp), B_HEAD); return s


def glam():
    s = Person('glam', fem=True, skin=0xe8b088, hair=0xe0b45a, top=0xb83a50, legs=0xe0b490, chest=1.04, hips=1.04); s.shirt(pat=P_PAISLEY, neck=.0, amp=.004, r=(.060, .054, .056, .048)); H = s.H; s.patch(s.base, front(poly([(0, H + .215), (.046, H + .395), (.056, H + .425), (-.056, H + .425), (-.046, H + .395)])), (-.07, H + .18, 0), (.07, H + .44, .25), off=.0002, t=.0075, col=SKIN, slot=S_SKIN, kind=K_SKIN, ro=.5, rd=.002, faces=700); skirt(s, S_TOP, P_PAISLEY); legs(s); s.belt(0xf0d8a0, GOLD, y=.075, h=.018); s.shoes('platform', 0xb83a50, 0xd8a868)
    for x in (-1, 1): s.patch(s.base, front(poly([(x * .052, H + .425), (x * .072, H + .415), (x * .074, H + .36), (x * .006, H + .195), (x * -.006, H + .205)])), (-.09, H + .18, 0), (.09, H + .43, .25), off=.0050, t=.007, col=0xf6e6cc, slot=0, faces=500, rd=.003)
    s.head(jaw=.86, chin=.88, nose=(.86, .82, .85, -.1), eye=1.12, tilt=.14, lash=1.6, iris=0x3a7ab0, lips=(.90, .22, .28), full=1.2, shadow=0x5a80c8, sha=.55, browt=.62, blush=1.1, cheek=1.06); q = Sculpt(.0042); cutface(s, q.ell((0, .242, -.016), (.122, .128, .134), k=.02), .116, .316)
    for sg in (-1, 1):   # feathered: every wing goes up from the parting, back, and flicks out
        for k in range(6):
            for j in range(3): z = .088 - k * .032; d = j * .062 + .006 * k; o = .128 + .006 * j; s.lock(q, [onskull((sg * .004, .37, z * .95), .006), onskull((sg * .050, .365, z * 1.05), .022 - .004 * j), onskull((sg * .098, .315, z * 1.0), .024 - .003 * j), (sg * o, .245 - d * .8, z * .85 - .010), (sg * (o - .002), .195 - d, z * .78 - .020), (sg * (o + .034), .160 - d, z * .72 - .034)], .026, flat=.5, k=.004)
    for k in range(9): a = math.pi + (k - 4) * .27; p = s.skullpt(a, .0, .026); s.lock(q, [s.skullpt(a, 1.2, .010), s.skullpt(a, .6, .026), p, p + V(0, -.09, .004), p + V(math.sin(a) * .022, -.155, math.cos(a) * .022)], .028, flat=.5, k=.004)
    q.fn(lambda x, y, z, d: .0007 * np.sin((np.abs(x) + y * .8 - z * .4) * 700 + 3 * noise(x * 22, y * 22, z * 22, 3))); s.hairmesh(q, 11000, .16, .36); earrings(s, 'hoop', GOLD); return s


def professor():
    s = Person('professor', skin=0xc89068, hair=0x4a3a30, top=0x7a3a24, legs=0x6a6048, belly=.1); s.shirt(kind=K_KNIT); s.ribs(.425); s.trousers(flare=.7, belt=0x3a2010); s.shoes('loafer', 0x5a3018, 0x1a100a); s.jacket(0xa07840, kind=K_CORD, lapel=.056, patches=0x5a3018, v=.27); s.head(jaw=.98, chin=1.15, nose=(1.2, .95, 1.0, .7), eye=.95, browt=1.4, old=.5, long=.5, blush=.6); parted(s, *(lambda q: (setattr(s, 'q', q), (q,))[1])(Sculpt(.0042)), x0=-.045, off=.015, vol=1.25, wave=.004, burns=.150); s.hairmesh(s.q, 8000, .22, .5); beard(s, .5, 0., 3000); stache(s, 'neat'); glasses(s, 'big', 0x5a3018); return s


def jogger():
    s = Person('jogger', stand=True, fem=True, skin=0xb87850, hair=0x2a1810, top=0xf0a024, legs=0xf0a024, hips=1.04); s.shirt(amp=.0045, neck=.02, kind=K_KNIT, cuffcol=0xfaf4e6, hem=.015); s.ribs(.402, 0xfaf4e6, 0, .044, r=.066); s.trousers(flare=.6, belt=None, kind=K_KNIT); s.belt(0xfaf4e6, None, y=.040, h=.020); s.parts[-1].M[:, 2] = K_KNIT; s.shoes('sneaker', 0xfaf4e6, 0xc23a28); s.placket(-.03, .40, .006, 0xfaf4e6, 0)
    for i in (0, 1):   # white stripes down the sleeves and the legs
        S, E, W = s.arm(i); x = 1 if i else -1; A, K, f = s.leg(i); H = s.H
        for d in (-.012, .012):
            for b, a, c, bone, m, z in ((s.base, S, E, B_UAR, .11, .10), (s.base, E, E + (W - E) * .86, B_FAR, .0, 1.), (s.legsc, A, K, B_THR, .12, 1.), (s.legsc, K, f + V(0, .02, 0), B_SHR, 0., 1.)):
                pt = [b.surf(a + (c - a) * t + V(x * .16, 0, d), (-x, 0, 0)) + V(x * .0008, 0, 0) for t in np.linspace(m, 1, 12)]; s.on(tube(pt, .0050, 0xfaf4e6, 6, flat=.4, side=(0, 0, 1), kind=K_CLOTH), bone + 3 * i)
    s.head(jaw=.90, chin=.92, nose=(.86, 1.0, .95, 0), eye=1.08, tilt=.08, lash=.8, lips=(.92, .48, .46), full=1.15, browt=.85, blush=.7, iris=0x4a2c14); q = Sculpt(.0042); cutface(s, q.ell((0, .238, -.014), (.118, .125, .131), k=.02), .118, .318); n = 19
    for k in range(n): a = -1.5 + 3.0 * k / (n - 1); t = abs(a) / 1.5; p0 = V(math.sin(a) * .113, .318 - .062 * t ** 2, math.cos(a) * .110 - .010); s.lock(q, [onskull(p0, .003), onskull(p0 * V(1., 1.07, .7), .011), onskull((p0[0] * .7, .34, -.07), .012), (p0[0] * .15, .322, -.135)], .020, flat=.5, k=.004)
    for k in range(11): a = math.pi + (k - 5) * .27; s.lock(q, [s.skullpt(a, -.68, 0), s.skullpt(a, -.1, .010), V(math.sin(a) * .02, .315, -.138)], .020, flat=.5, k=.004)
    for k in range(7): a = k * .9; o = V(math.sin(a), 0, math.cos(a)) * .016; s.lock(q, [V(0, .322, -.140) + o * .5, V(0, .335, -.190) + o, V(0, .270, -.222) + o * 1.4, V(0, .165, -.205) + o * 1.2, V(0, .085, -.180) + o * .4], .024, flat=.6, k=.004)
    q.fn(lambda x, y, z, d: .0007 * np.sin((np.abs(x) + z) * 800 + 3 * noise(x * 22, y * 22, z * 22, 3))); s.hairmesh(q, 9000, .2, .4); headband(s, 0xfaf4e6, .292, .0270, .014); headband(s, 0xc23a28, .292, .0290, .0045); return s


def scarf():
    s = Person('scarf', stand=True, fem=True, belly=.35, skin=0xf0c0a0, hair=0x3a2016, top=0x3f7f86, legs=0x8a5a36, hips=1.12); s.shirt(neck=.03); s.collar(long=.07, col=0xf4e8d0, slot=0); s.trousers(flare=1.0, belt=None); s.shoes('loafer', 0x6a2a1a, 0x2a1a10); s.jacket(0xffffff, slot=S_TOP, lapel=.050, off=.013, pat=P_TWEED, buttons=3, v=.22); s.head(jaw=.98, chin=.95, cheek=1.15, nose=(1.05, .95, 1.0, .5), eye=.98, tilt=.05, lash=1., lips=(.85, .24, .20), browt=.8, blush=1., iris=0x4a6a3a, old=.4)
    q = Sculpt(.0040); cutface(s, q.ell((0, .238, -.014), (.117, .124, .130), k=.02), .112, .308)
    for k in range(8): a = -.75 + k * .215; s.lock(q, [s.skullpt(a * .5, 1.0, -.004), s.skullpt(a, .70, .009), s.skullpt(a * 1.35, .42, .009)], .019, flat=.55)
    s.hairmesh(q, 3000, .2, .45); w = Sculpt(.0044); w.col(0xd8542e); B = s.scalp(0.); B.cone((0, .20, -.03), (0, .06, -.02), .108, .074, k=.05); w.layer(B, .017, .0115, lambda x, y, z: np.maximum(np.minimum(((.346 - (np.abs(x) / .118) ** 3 * .16 - (z - .02) * .15) - y) / np.sqrt(1 + (4.07 * (x / .118) ** 2) ** 2), z + .012) * .9, np.maximum(.028 - y, -.06 - y)), (-.17, .0, -.19), (.17, .40, .15), rd=.005); w.fn(lambda x, y, z, d: -.0022 * np.sin((y * .8 - np.abs(x) * .5 + z * .7) * 150) * sstep(.30, .15, y)); p = w.mesh(4200, K_CLOTH, .7); p.M[:, 3] = P_DOTS; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .13; p.UV[:, 1] = p.P[:, 1]; s.on(p.moved(np.eye(3), s.hp), B_HEAD)
    kn = Sculpt(.0032); kn.col(0xd8542e); kn.ell((0, .030, .066), (.015, .013, .012)); [kn.chain([(x * .085, .100, .030), (x * .050, .055, .056), (x * .004, .032, .068)], [.014, .012, .010], k=.006, flat=.6, side=(0, 1, .4)) for x in (-1, 1)]; [kn.chain([(0, .030, .070), (x * .026, .008, .078), (x * .038, -.022, .080)], [.008, .013, .017], k=.004, flat=.4, side=(0, .2, 1)) for x in (-1, 1)]; p = kn.mesh(1500, K_CLOTH, .7); p.M[:, 3] = P_DOTS; p.UV[:, 0] = p.P[:, 0]; p.UV[:, 1] = p.P[:, 1]; s.on(p.moved(np.eye(3), s.hp), B_HEAD); glasses(s, 'big', 0xf4ead4, 0x6a4a2a); return s


def leisure():
    s = Person('leisure', stand=True, belly=.45, skin=0xeab08a, hair=0x3a2a20, top=0xe8a030, legs=0x7fa8a0, chest=1.03); s.shirt(pat=P_WAVES, neck=.03, ro=.6); s.trousers(flare=1.35, belt=0xf4ecd8, buckle=GOLD); s.shoes('loafer', 0xf4ecd8, 0xb89868); s.jacket(0xffffff, slot=S_LEGS, lapel=.066, v=.27, buttons=2); s.collar(long=.115, pat=0, ro=.6); s.head(jaw=1.14, chin=1.15, nose=(1.1, 1.1, 1.15, .1), eye=.90, browt=1.35, blush=.9, beard=.35, mouth=1.08); q = Sculpt(.0042); parted(s, q, x0=.03, off=.016, vol=1.35, burns=.128, top=.312)
    for x in (-1, 1): q.chain([(x * .110, .200, .022), (x * .104, .150, .040), (x * .092, .118, .058)], [.013, .017, .016], k=.008, flat=.55, side=(1, 0, 0))
    s.hairmesh(q, 8500, .2, .4); return s


def chef():
    s = Person('chef', stand=True, pose='chef', belly=1., skin=0xd89a72, hair=0x2a1a12, top=0xfaf6ec, legs=0x4a5a68, hips=1.15, chest=1.05); s.shirt(upto=.72, amp=.0045); s.arms(.72); s.trousers(flare=.3, belt=None, pat=P_PIN); s.shoes('loafer', 0x1c1410, 0x100c0a); H = s.H
    for x in (-1, 1): s.buttons([.36, .31, .26, .21], 0x1c1814, x=x * .042, r=.0075)
    s.patch(s.base, lambda x, y, z: np.maximum(np.maximum(np.sqrt(x * x + (z + .004) ** 2) - .092, y - H - .435), H + .375 - y), (-.1, H + .37, -.1), (.1, H + .44, .1), off=.006, t=.013, col=0xc23a28, slot=0, faces=800, rd=.006); kn = Sculpt(.0034); kn.col(0xc23a28); c = s.base.surf((0, H + .37, .5), (0, 0, -1)) + V(0, .010, .014); kn.ell(c, (.013, .012, .011)); [kn.chain([c, c + V(x * .020, -.018, .006), c + V(x * .030, -.044, .010)], [.007, .011, .014], k=.004, flat=.45, side=(0, 0, 1)) for x in (-1, 1)]; s.on(kn.mesh(900, K_CLOTH, .8), B_BODY); apron(s, 0xf2ecdc)
    s.head(jaw=1.18, chin=1.15, cheek=1.2, nose=(1.1, 1.2, 1.35, .1), eye=.92, browt=1.7, blush=1., ear=1.1, beard=.5, old=.3); stache(s, 'walrus'); sidehair(s); q = Sculpt(.005); q.col(0xfaf7ee); q.cone((0, .300, -.014), (0, .400, -.018), .1235, .121, k=.01); q._add(lambda x, y, z: .286 - y, (-.2, .1, -.2), (.2, .286, .2), .004, '+') if False else None
    for k in range(9): a = k * 2 * math.pi / 9; q.ell((math.sin(a) * .098, .452 + .010 * (k & 1), math.cos(a) * .098 - .020), (.062, .060, .062), k=.022)
    q.ell((0, .472, -.02), (.115, .055, .115), k=.03); q.fn(lambda x, y, z, d: .0024 * np.sin(np.arctan2(x, z + .016) * 26) * sstep(.40, .47, y)); q.fn(lambda x, y, z, d: np.maximum(.288 - y - d, 0)); s.on(q.mesh(4600, K_CLOTH, .92).moved(np.eye(3), s.hp), B_HEAD); s.on(lathe([(.124, .286), (.128, .287), (.1285, .345), (.1245, .348)], 0xfaf7ee, 40, kind=K_CLOTH, ro=.92).moved(np.eye(3), s.hp + V(0, 0, -.0145)), B_HEAD); return s


SEATED = [disco, beehive, trucker, afro, business, hippie, granny, teen, lumber, glam, professor]; WALK = [jogger, scarf, leisure]; STAFF = [waiter, chef]
CAST = SEATED + WALK + STAFF
