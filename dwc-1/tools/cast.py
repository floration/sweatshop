# cast.py - who works here. Each function designs one person: build, clothes, head, hair, and what they wear on top of it. Everybody stands.
from people import *
GOLD = 0xe0b048; CHROME = 0xe6e2da; K_PAINT = 40


# ------------------------------------------------------------------ hair and things for the head (the way TALL ORDER does them)
def cutface(s, q, w=.112, top=.300, k=.010):   # keep the face free: everything in front of the ears and below the hairline goes
    q._add(lambda x, y, z: np.maximum(np.maximum(y - (top - (np.abs(x) / w) ** 3 * .055), np.abs(x) - w * .93), .034 - z), (-w, -.1, .03), (w, top, .25), k, '-')


def curls(s, q, off, r, n, top=.31, low=.12, jit=.35, seed=1, lift=0., k=.004):
    cutface(s, q.ell((0, .240, -.018), (.119, .124, .130), k=.02), .118, top - .004); rn = np.random.RandomState(seed)
    for i in range(n):
        y = 1 - 2 * (i + .5) / n; a = i * 2.399963; c = math.sqrt(1 - y * y); d = V(math.sin(a) * c, y, math.cos(a) * c); p = V(0, .240, -.018) + d * (V(.111, .118, .124) + off * (1 + lift * max(0, y)) * (1 + jit * (rn.rand() - .5))); hl = top - (abs(p[0]) / .125) ** 3 * .075
        if p[2] > .030 and p[1] < hl + .004 or p[1] < low + (.05 if p[2] > -.03 else 0): continue
        q.ell(p, r * (1 + .5 * (rn.rand() - .5)), k=k)
    q.res = .0036


def onskull(p, off): c = V(0, .238, -.014); r = V(.111, .118, .124); d = (np.array(p, float) - c) / r; return c + nrm(d) * r + nrm(d * r) * off


def glasses(s, kind, col, lens=None):
    ex, ey, ez = s.eye; y = ey - .004; hp = s.hp; fz = max(float(s.hsc.surf((x * ex + dx, y + dy, .3), (0, 0, -1))[2]) for x in (-1, 1) for dx in (-.03, 0, .03) for dy in (-.02, .02)); z = max(fz + .004, .122); bz = float(s.hsc.surf((0, ey + .002, .3), (0, 0, -1))[2]) + .004
    for x in (-1, 1):
        pts = []
        for k in range(28):
            a = 2 * math.pi * k / 28; c, si = math.cos(a), math.sin(a)
            if kind == 'cat': px, py = c * .034 + max(0, c) * max(0, si) * .014, si * .0235 + max(0, c) * max(0, si) * .020
            elif kind == 'big': px, py = np.sign(c) * abs(c) ** .65 * .038, np.sign(si) * abs(si) ** .65 * .033 - .002
            else: px, py = np.sign(c) * abs(c) ** .55 * .033, np.sign(si) * abs(si) ** .55 * .024
            pts.append((x * (ex + .002 + px), y + py, z - (px + .03) ** 2 * 1.6))
        s.on(tube(pts, .0040, col, 8, True, ro=.22).moved(np.eye(3), hp), B_HEAD)
        if lens is not None: bm = bmesh.new(); bm.faces.new([bm.verts.new(p) for p in pts]); p = frombm(bm, lens, K_GLASS, .05); p.AO[:] = .45; s.on(p.moved(np.eye(3), hp), B_HEAD)
        ox = ex + (.036 if kind == 'cat' else .040 if kind == 'big' else .034); oy = y + (.019 if kind == 'cat' else .006); s.on(tube(curve([(x * ox, oy, z - .0075), (x * .112, oy, z - .030), (x * .1185, oy - .004, .030), (x * .1200, oy - .008, -.018), (x * .116, oy - .030, -.036)], 4), .0026, col, 6, flat=1.5, side=(1, 0, 0), ro=.22).moved(np.eye(3), hp), B_HEAD)
    s.on(tube(curve([(-ex + .030, y + .004, z), (0, y + .010, max(z + .004, bz + .002)), (ex - .030, y + .004, z)], 5), .0030, col, 7, ro=.22).moved(np.eye(3), hp), B_HEAD)


def stache(s, kind='walrus'):
    q = Sculpt(.0019); q.col(HAIR); f = lambda x, y: float(s.hsc.surf((x, y, .3), (0, 0, -1))[2])
    P = {'walrus': [(.002, .150), (.018, .143), (.034, .130), (.042, .112)], 'neat': [(.002, .147), (.016, .143), (.030, .137), (.038, .133)], 'handle': [(.002, .148), (.018, .142), (.034, .136), (.048, .143), (.054, .156)]}[kind]; R = {'walrus': [.012, .0145, .0125, .004], 'neat': [.0075, .0085, .0065, .002], 'handle': [.0105, .0120, .0085, .0052, .0026]}[kind]
    for x in (-1, 1): c = curve([(x * a, b, f(x * a, b) + .0015) for a, b in P], 4); q.chain(c, list(np.interp(np.linspace(0, 1, len(c)), np.linspace(0, 1, len(R)), R)), k=.004, flat=.8, side=(0, 0, 1))
    q.fn(lambda x, y, z, d: .0006 * np.sin((np.abs(x) + y * .55) * 800 + 2 * noise(x * 50, y * 50, z * 50, 1))); p = q.mesh(2000, K_HAIR, .75); n = noise(p.P[:, 0] * 200, p.P[:, 1] * 60, p.P[:, 2] * 60, 3); p.C *= (.84 + .32 * n)[:, None]; s.on(p.moved(np.eye(3), s.hp), B_HEAD, S_HAIR)


def beard(s, full=1., low=0., faces=3000):
    """follows the jaw; stays clear of the mouth in every mood"""
    for m, h in enumerate(s.hscs):
        q = Sculpt(.0034); q.col(HAIR); dy = -.030 if m == 1 else 0.
        def f(x, y, z, h=h, dy=dy): y = y - dy * np.exp(-(x / .045) ** 2) * sstep(.03, .07, y); a = h._run(x, y, z); th = mix(.0065, .012 + .016 * full, sstep(.150, .060, y)) * (.45 + .55 * sstep(-.035, .045, z)); m = np.maximum(np.maximum(y - (.086 + np.minimum((np.abs(x) / .058) ** 2.4, 2.0) * .046), .034 - low - y), -.012 - z); a, m = a - th, np.broadcast_to(m, a.shape); g = np.maximum(.012 - np.abs(a - m), 0) / .012; return np.maximum(a, m) + g * g * .003
        q._add(f, (-.13, .01 - low, -.02), (.13, .20, .16), 0, '+'); q.fn(lambda x, y, z, d: .0022 * sstep(.120, .075, y) * np.sin(np.arctan2(x, z) * 46 + y * 60 + 4 * noise(x * 26, y * 18, z * 26, 1))); s.hairmesh(q, faces, .22, .75); s.heads[m].append(s.parts.pop())


def sidehair(s, low=.13, off=.010, r=.020, a0=1.15, faces=3400, streak=.2, down=0.):
    """what shows under a hat: sides and back"""
    q = Sculpt(.0042); n = 17
    for k in range(n): a = a0 + (2 * math.pi - 2 * a0) * k / (n - 1); e = -.42 if abs(a - math.pi) > 1.2 else -.72; p = s.skullpt(a + .03, e, off * .4); s.lock(q, [s.skullpt(a, .55, off * .6), s.skullpt(a, .10, off), p] + ([p + V(0, -down, 0)] if down else []), r, flat=.55, k=.005)
    for x in (-1, 1): q.cone((x * .111, .250, .014), (x * .107, .165, .026), .013, .010, k=.010, flat=.6, side=(1, 0, 0))
    q.fn(lambda x, y, z, d: .0008 * np.sin(np.arctan2(x, z) * 60 + 4 * noise(x * 30, y * 20, z * 30, 3))); s.hairmesh(q, faces, streak, .5)


# ------------------------------------------------------------------ working clothes
def hardhat(s, col, dent=False):
    q = Sculpt(.0046); q.col(col); Y = .292; q.ell((0, Y, -.014), (.140, .118, .156)); q.fn(lambda x, y, z, d: np.maximum(Y - .004 - y - d, 0)); q.cut('ell', (0, Y - .012, -.014), (.128, .108, .144), k=.003)
    for x in (-.034, 0, .034): q.chain([(x, Y + math.cos(a) * .118 * math.sqrt(1 - (x / .14) ** 2) + .001, -.014 + math.sin(a) * .156 * math.sqrt(1 - (x / .14) ** 2)) for a in np.linspace(-1.1, 1.1, 14)], .0085 if x == 0 else .0060, k=.008)
    def brim(x, y, z): e = np.sqrt((x / .152) ** 2 + ((z + .008) / np.where(z > 0, .200, .172)) ** 2); return np.maximum(np.maximum((e - 1) * .15, np.abs(y - (Y + .001 - np.maximum(z - .10, 0) * .30)) - .0050), .120 - np.sqrt(x * x + (z + .014) ** 2 * .82))
    q._add(brim, (-.155, Y - .04, -.185), (.155, Y + .01, .195), .006, '+')
    if dent: q.cut('ell', (.085, Y + .125, .03), (.055, .045, .055), k=.02)
    s.on(q.mesh(3800, K_PAINT, .30).moved(np.eye(3), s.hp), B_HEAD); s.on(slab([(-.020, -.013), (.020, -.013), (.020, .008), (0, .017), (-.020, .008)], .004, 0xf4f0e4, .001, R=rotx(-.42)).moved(np.eye(3), s.hp + V(0, Y + .058, .128)), B_HEAD)


def hivis(s, col=0xf08018):
    s.vest(col, off=.011, bottom=-.02, v=.30, arm=.146, buttons=0, open=.010, t=.008); H = s.H; sl = 0xe8ecd8
    for y in (.06, .15): s.patch(s.tor, lambda x, yy, z, y=y: np.maximum(np.abs(yy - H - y) - .014, np.where(z > 0, .016 - np.abs(x), -1)), (-.21, H + y - .02, -.2), (.21, H + y + .02, .28), off=.021, t=.004, col=sl, slot=0, faces=900, ro=.25, rd=.002)


def coverall(s, zipc=0xd8d0b8, **k):
    s.shirt(slot=S_TOP, **k); s.collar(long=.060, slot=S_TOP); s.placket(-.03, .38, .012); H = s.H
    s.on(tube([tuple(s.base.surf((0, H + y, .5), (0, 0, -1)) + V(0, 0, .0052)) for y in np.linspace(-.02, .36, 14)], .0030, zipc, 6, kind=K_METAL, ro=.3, me=1), B_BODY); s.pocket(.080, .25); s.pocket(-.080, .25); s.patch(s.base, front(poly([(.052, H + .325), (.108, H + .325), (.108, H + .300), (.052, H + .300)])), (.04, H + .29, 0), (.12, H + .34, .3), off=.0032, t=.004, col=0xf4f0e0, slot=0, faces=200, rd=.002, res=.0028)


def boss():
    s = Person('boss', stand=True, belly=1.05, skin=0xf0b090, hair=0x6a5a4a, top=0xf4efe2, legs=0x6a4a34, chest=1.04, hips=1.12); s.shirt(cuffcol=None, amp=.004); s.collar(long=.070); s.placket(.05, .39); s.tie(0xb82a1e, P_STRIPE, .042); s.trousers(flare=.6, belt=0x2a1a10); s.shoes('loafer', 0x3a2014, 0x1a100a); s.head(jaw=1.20, chin=1.05, cheek=1.25, nose=(1.1, 1.2, 1.3, .2), eye=.92, browt=1.5, blush=1.2, ear=1.15, old=.5, mouth=1.12); stache(s, 'walrus')
    q = Sculpt(.0040)
    for k in range(15): a = 1.30 + (2 * math.pi - 2.6) * k / 14; e = -.36 if abs(a - math.pi) > 1.2 else -.66; s.lock(q, [s.skullpt(a, .22 + .12 * abs(math.sin(a)), .001), s.skullpt(a, .0, .011), s.skullpt(a, e, .004)], .020, flat=.6, k=.005)
    for k in range(5): z = .035 - k * .020; s.lock(q, [onskull((-.112, .262, z * .7), .003), onskull((-.075, .33, z), .002), onskull((0, .37, z * 1.05), .001), onskull((.075, .335, z * 1.1), .002)], .0070, flat=.45, k=.002)
    s.hairmesh(q, 4200, .2, .5); glasses(s, 'square', 0x2a1a10); return s


def gus():
    s = Person('gus', stand=True, belly=.45, skin=0xd89a78, hair=0x9a4a1e, top=0x3f5f8a, legs=0x3f5f8a, chest=1.08, sho=1.05); coverall(s, amp=.004); s.trousers(flare=.4, belt=0x3a2414); s.shoes('boot', 0x6a4424, 0x1a100a); s.head(jaw=1.15, chin=1.1, nose=(1.0, 1.15, 1.2, 0), eye=.92, browt=1.6, blush=1.1, iris=0x4a7a6a); beard(s, 1.2, .02, 4600); stache(s, 'walrus'); sidehair(s, streak=.25); hardhat(s, 0xf0b820, True); return s


def dale():
    s = Person('dale', stand=True, belly=-.10, skin=0xf0c09c, hair=0x4a3020, top=0x3f5f8a, legs=0x3f5f8a, chest=.94, sho=.95); coverall(s, amp=.0035); s.trousers(flare=.5, belt=0x3a2414); s.shoes('boot', 0x4a3424, 0x1a100a); hivis(s); s.head(jaw=.92, chin=.85, nose=(1.3, .95, 1.1, .5), eye=1.10, browt=.9, ear=1.3, long=.4, blush=.6); stache(s, 'neat'); sidehair(s); glasses(s, 'big', 0x5a3018); hardhat(s, 0xf4f0e6); return s


def linda():
    s = Person('linda', stand=True, fem=True, belly=.05, skin=0x8a5434, hair=0x1c120c, top=0x3f5f8a, legs=0x3f5f8a, hips=1.05); coverall(s, upto=.74, amp=.0035, cuff=False); s.arms(.74); s.trousers(flare=.5, belt=0x3a2414); s.shoes('boot', 0x6a4424, 0x1a100a); s.head(jaw=.92, chin=.9, nose=(.84, 1.2, 1.05, 0), eye=1.12, tilt=.08, lash=1.1, iris=0x3a2210, lips=(.84, .36, .34), full=1.3, browt=.8, blush=.4, cheek=1.1)
    q = Sculpt(.0052); q.ell((0, .272, -.036), (.160, .150, .150), k=.02); q.ell((0, .19, -.055), (.150, .115, .125), k=.05); q._add(lambda x, y, z: np.maximum(np.maximum(y - (.306 - (np.abs(x) / .13) ** 4 * .05), np.abs(x) - .116), .012 - z), (-.13, .02, .01), (.13, .306, .25), .014, '-'); q.fn(lambda x, y, z, d: -.0115 * (np.abs(noise(x * 48, y * 48, z * 48, 1) - .5) * 2) ** .8 + .006); s.hairmesh(q, 9500, .34, .9)
    b = Sculpt(.0036); b.col(0xd02a1e); H = Sculpt(.005); H.ell((0, .272, -.036), (.160, .150, .150), k=.02); b._add(lambda x, y, z: np.maximum(H._run(x, y, z) - .006, np.abs(y - .312 - z * .30) - .019), (-.18, .24, -.20), (.18, .37, .15), 0, '+'); p = b.mesh(1700, K_CLOTH, .85); p.M[:, 3] = P_DOTS; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .15; p.UV[:, 1] = p.P[:, 1]; s.on(p.moved(np.eye(3), s.hp), B_HEAD); return s


def marge():
    s = Person('marge', stand=True, fem=True, belly=.55, skin=0xf2cbb0, hair=0xd0ccc6, top=0x6a8a6a, legs=0x5a5a6a, hips=1.15, chest=1.04); coverall(s, amp=.0035); s.trousers(flare=.6, belt=None); s.shoes('sneaker', 0xf0ece0, 0xd8d0c0); hivis(s, 0xd8e020); s.head(jaw=.98, chin=.92, cheek=1.2, nose=(1.0, 1.0, 1.15, .2), eye=.94, lash=.4, lips=(.92, .34, .38), browt=.7, blush=1.25, old=1., iris=0x4a7a9a)
    q = Sculpt(.0040); curls(s, q, .012, .022, 130, top=.318, low=.11, jit=.2); s.hairmesh(q, 9000, .12, .5); glasses(s, 'cat', 0xb82a5a); return s


def kev():
    s = Person('kev', stand=True, belly=-.05, skin=0xf4c4a0, hair=0xd08a30, top=0x3f5f8a, legs=0x3f5f8a, chest=.95, sho=.96); coverall(s, upto=.74, cuff=False, amp=.004); s.arms(.74); s.trousers(flare=.5, belt=0x3a2414); s.shoes('sneaker', 0xc23a28, 0xf4efe2); s.head(jaw=.94, chin=.92, nose=(.85, .95, 1.15, -.3), eye=1.14, iris=0x3a6a9a, browt=1.1, blush=.9, freckles=1, ear=1.35, mouth=1.15)
    q = Sculpt(.0042); q.ell((0, .246, -.018), (.120, .124, .130), k=.02); cutface(s, q, .116, .306); n = 34; rn = np.random.RandomState(4); C = V(.015, .375, -.035)
    for k in range(n): a = 2 * math.pi * k / n + .04 * rn.randn(); f = math.cos(a); end = mix(.165, .285, sstep(.35, .75, f)) if f > 0 else mix(.165, .085, sstep(0, .7, -f)); e0 = math.asin(np.clip((end - .238) / .124, -.95, .95)); s.lock(q, [C + V(math.sin(a), 0, f) * .012, s.skullpt(a + .03, 1.0, .015), s.skullpt(a + .1, mix(e0, 1., .45), .018), s.skullpt(a + .2, e0, .010 + .010 * rn.rand())], .023, flat=.52, k=.004)
    [s.lock(q, [V(x, .355, -.03), V(x * 1.4 + .01, .400, -.035), V(x * 2.0 + .03, .425, -.05)], .016, flat=.6, k=.005) for x in (-.02, .01, .035)]; q.fn(lambda x, y, z, d: .0008 * np.sin(np.arctan2(x, z + .03) * 62 + 4 * noise(x * 22, y * 12, z * 22, 3))); s.hairmesh(q, 9000, .18, .5); return s


def big():
    s = Person('big', stand=True, belly=.75, skin=0xb87850, hair=0x20140e, top=0x3f5f8a, legs=0x3f5f8a, chest=1.14, sho=1.12, hips=1.14); coverall(s, upto=.40, cuff=False, amp=.0045); s.arms(.40); s.trousers(flare=.4, belt=0x3a2414); s.shoes('boot', 0x3a2a1c, 0x1a100a); s.head(jaw=1.28, chin=1.25, cheek=1.1, nose=(.95, 1.35, 1.15, .1), eye=.84, browt=1.7, blush=.5, beard=.55, ear=1.1, brow=.6)
    for x in (-1, 1): R = rotx(math.pi / 2); s.on(lathe([(.030, 0), (.034, .004), (.034, .020), (.029, .024)], 0x2a2c2e, 28, ro=.5).moved(R, s.hp + V(x * .038, .312, .092)), B_HEAD); g = lathe([(0, .020), (.030, .020)], 0xa8e0d0, 24, ro=.05); s.on(g.moved(R, s.hp + V(x * .038, .312, .092)), B_HEAD)   # goggles, pushed up where they are no use
    q = Sculpt(.0036); q.col(0x2a2c2e); q._add(lambda x, y, z, b=s.scalp(0.): np.maximum(b._run(x, y, z) - .009, np.abs(y - .312) - .010), (-.16, .29, -.18), (.16, .34, .16), 0, '+'); s.on(q.mesh(1200, K_CLOTH, .85).moved(np.eye(3), s.hp), B_HEAD); return s


CAST = [boss, gus, dale, linda, marge, kev, big]
