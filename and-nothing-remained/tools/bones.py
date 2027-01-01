# Old bones lying around: skulls, jaws, limbs, ribs, ribcages, spines, pelvises, hands, feet, small heaps. tools/sprites.py runs this after tools/creatures.py
# when it is told "bones". Everything is sculpted as a distance field and meshed (the skull is ../chest-nut/tools/skull.py's), stained and cracked by noise, and rendered
# from all around like the enemies, so a skull in the grass has a face from one side and a back from the other. A kind a pose, in meters, lying on the ground at 0.
import importlib.util
_sp = importlib.util.spec_from_file_location('skulls', os.path.join(os.path.dirname(ROOT), 'chest-nut', 'tools', 'skull.py')); sys.dont_write_bytecode = True; skulls = importlib.util.module_from_spec(_sp); _sp.loader.exec_module(skulls); nets, add_, cut_ = skulls.nets, skulls.add, skulls.cut

class Field:                                                     # like skull.py's Clay, but the two sides needn't be the same
    def __init__(s, h, *room): ax = [np.arange(a, b, h, np.float32) for a, b in room]; s.h, s.o = h, np.array([a[0] for a in ax]); s.X, s.Y, s.Z = np.meshgrid(*ax, indexing='ij', sparse=True); s.size = tuple(len(a) for a in ax)
    def ell(s, c, r): x, y, z = s.X - c[0], s.Y - c[1], s.Z - c[2]; a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2); return a * (a - 1) / np.maximum(b, 1e-5)
    def limb(s, p, q, r0, r1=None):
        p, q = np.array(p, np.float32), np.array(q, np.float32); d = q - p; x, y, z = s.X - p[0], s.Y - p[1], s.Z - p[2]; t = np.clip((x * d[0] + y * d[1] + z * d[2]) / (d @ d), 0, 1); return np.sqrt((x - t * d[0]) ** 2 + (y - t * d[1]) ** 2 + (z - t * d[2]) ** 2) - (r0 + ((r0 if r1 is None else r1) - r0) * t)
    def chain(s, P, R, k=.03):
        d = None
        for i in range(len(P) - 1): e = s.limb(P[i], P[i + 1], R[i], R[i + 1]); d = e if d is None else add_(d, e, k)
        return d
    def mesh(s, d): return nets(np.broadcast_to(d, s.size), s.o, s.h)
KEPT = {}
def keep(f):
    def g(*a):
        k = (f.__name__, a)
        if k not in KEPT: KEPT[k] = f(*a)
        return KEPT[k]
    return g

# ------------------------------------------------------------------ the single bones: points and quads, in units of their own
@keep
def head_field():                                                # the skull before it was meshed, so that pieces can be broken out of it
    got = []; real = skulls.nets; skulls.nets = lambda d, o, h: (got.append((np.array(d, np.float32), o, h)), real(d, o, h))[1]; p = skulls.sculpt(False); skulls.nets = real; return p, got[0]
@keep
def cranium(broken):
    p, (d, o, h) = head_field()
    if not broken: return p
    X, Y, Z = np.meshgrid(*[o[i] + np.arange(d.shape[i]) * h for i in range(3)], indexing='ij', sparse=True); e = lambda c, r: np.sqrt(((X - c[0]) / r[0]) ** 2 + ((Y - c[1]) / r[1]) ** 2 + ((Z - c[2]) / r[2]) ** 2)
    inner = (e((0, .30, -.27), (.69, .67, .96)) - .89) * .6; d = np.maximum(d, -inner)                                    # hollow
    c, r = {1: ((.42, .78, -.05), .50), 2: ((-.38, .60, -.75), .62)}[broken]; a = np.arctan2(Z - c[2], X - c[0]); w = .09 * np.sin(a * 5 + 1) + .05 * np.sin(a * 11 + 2) + .03 * np.sin(a * 23); d = np.maximum(d, -(np.sqrt((X - c[0]) ** 2 + .55 * (Y - c[1]) ** 2 + (Z - c[2]) ** 2) - r - w))
    return dict(p, head=nets(d, o, h))
@keep
def femur():
    f = Field(.0052, (-.56, .55), (-.10, .10), (-.11, .15)); d = f.chain([(-.40, 0, 0), (-.15, .016, 0), (.15, .018, 0), (.40, 0, 0)], [.040, .029, .028, .042]); d = add_(d, f.limb((-.41, .004, .0), (-.455, .004, .068), .034, .030), .03); d = add_(d, f.ell((-.462, .004, .085), (.052, .052, .050)), .014)
    d = add_(d, f.ell((-.455, .0, -.028), (.055, .044, .038)), .03); d = add_(d, f.ell((-.365, -.022, .026), (.028, .018, .018)), .03); [d := add_(d, f.ell((.455, -.016, z), (.056, .060, .036)), .025) for z in (-.040, .040)]; d = cut_(d, f.ell((.50, -.035, 0), (.05, .055, .017)), .02); return f.mesh(cut_(d, f.ell((.43, -.085, 0), (.06, .045, .030)), .03))
@keep
def femur2(a):                                                   # snapped, and hollow where the marrow was
    f = Field(.0052, (-.56, .55), (-.10, .10), (-.11, .15)); d = f.chain([(-.40, 0, 0), (-.15, .016, 0), (.15, .018, 0), (.40, 0, 0)], [.040, .029, .028, .042]); w = np.arctan2(f.Y, f.Z); jag = .035 * np.sin(w * 2 + 1) + .016 * np.sin(w * 5) + .008 * np.sin(w * 11)
    if a: d = add_(d, f.limb((-.41, .004, .0), (-.455, .004, .068), .034, .030), .03); d = add_(d, f.ell((-.462, .004, .085), (.052, .052, .050)), .014); d = add_(d, f.ell((-.455, .0, -.028), (.055, .044, .038)), .03); d = np.maximum(d, f.X - .06 - jag)
    else: [d := add_(d, f.ell((.455, -.016, z), (.056, .060, .036)), .025) for z in (-.040, .040)]; d = cut_(d, f.ell((.50, -.035, 0), (.05, .055, .017)), .02); d = np.maximum(d, -.10 - jag - f.X)
    return f.mesh(np.maximum(d, -f.limb((-.3, .014, 0), (.32, .014, 0), .016)))
@keep
def tibia():
    f = Field(.0052, (-.56, .58), (-.10, .10), (-.11, .12)); d = f.chain([(-.43, 0, 0), (-.28, .006, 0), (.1, 0, 0), (.43, 0, 0)], [.050, .034, .026, .031]); d = add_(d, f.limb((-.40, .035, 0), (.15, .022, 0), .016, .012), .02); [d := add_(d, f.ell((-.462, 0, z), (.040, .050, .046)), .03) for z in (-.036, .036)]
    d = add_(d, f.ell((.455, 0, 0), (.040, .036, .044)), .03); d = add_(d, f.limb((.45, 0, -.030), (.512, .004, -.038), .020, .014), .02); return f.mesh(cut_(d, f.ell((.515, 0, .012), (.030, .05, .032)), .015))
@keep
def thin(k):                                                     # the other bone of a shin or a forearm
    f = Field(.0052, (-.56, .56), (-.06, .07), (-.06, .06)); d = f.chain([(-.48, 0, 0), (-.2, .010, .004), (.2, .012, -.006), (.47, 0, 0)], [.024, .015, .015, .021] if k == 0 else [.019, .019, .021, .033], .03); return f.mesh(add_(add_(d, f.ell((-.50, 0, 0), (.032, .027, .030)), .02), f.ell((.49, 0, 0), (.038, .022, .027) if k == 0 else (.032, .030, .040)), .02))
@keep
def humerus():
    f = Field(.0052, (-.56, .55), (-.10, .11), (-.11, .12)); d = f.chain([(-.42, 0, 0), (-.2, .006, 0), (.2, 0, 0), (.42, 0, 0)], [.048, .035, .030, .034]); d = add_(d, f.ell((-.455, .022, .020), (.066, .062, .062)), .02); d = add_(d, f.ell((-.45, -.010, -.046), (.050, .036, .028)), .02)
    d = add_(d, f.ell((.43, 0, 0), (.066, .026, .080)), .03); d = add_(d, f.limb((.478, 0, -.062), (.478, 0, .052), .030, .034), .02); d = cut_(d, f.ell((.482, 0, .004), (.06, .06, .010)), .02); return f.mesh(cut_(d, f.ell((.425, .034, .006), (.030, .024, .026)), .02))
@keep
def vertebra():                                                  # 1 from this to the next, its back toward -z
    f = Field(.045, (-1.5, 1.5), (-1.0, .75), (-2.2, .75)); r = np.sqrt((f.X / 1.28) ** 2 + f.Z ** 2); d = -add_(-(r - (.50 + .12 * np.abs(f.Y / .38) ** 3)), -(np.abs(f.Y) - .385), .08)
    for s in (-1, 1): d = add_(d, f.limb((s * .40, .12, -.40), (s * .36, .06, -.95), .17, .15), .08); d = add_(d, f.limb((s * .36, .06, -.95), (0, -.06, -1.15), .15, .15), .08); d = add_(d, f.limb((s * .42, .06, -.85), (s * 1.22, .14, -1.15), .15, .10), .08); d = add_(d, f.limb((s * .40, .0, -.9), (s * .40, .52, -.9), .13, .11), .06); d = add_(d, f.limb((s * .36, .0, -.95), (s * .34, -.5, -1.0), .13, .10), .06)
    return f.mesh(add_(d, f.chain([(0, -.06, -1.1), (0, -.22, -1.55), (0, -.48, -1.95)], [.17, .12, .15], .05), .08))
@keep
def pelvis():                                                    # seen from the front (+z), 1 = half as wide as it is
    f = Field(.019, (-1.16, 1.16), (-1.0, 1.05), (-.78, .62)); d = f.ell((0, .22, -.45), (.34, .42, .15)); d = add_(d, f.limb((0, -.1, -.52), (0, -.42, -.38), .13, .05), .1); [d := cut_(d, f.ell((s * .13, y, -.28), (.045, .04, .10)), .03) for s in (-1, 1) for y in (.36, .18, .02)]
    for s in (-1, 1):
        x = f.X * s; L = lambda p, q, a, b: f.limb((s * p[0], p[1], p[2]), (s * q[0], q[1], q[2]), a, b); sh = np.abs(f.ell((s * .33, .35, .15), (.64, .64, .66))) - .032; w = np.maximum.reduce(np.broadcast_arrays(sh, .32 - x, -.06 - f.Y, f.Y - .30 - .62 * np.sqrt(np.clip(1 - ((x - .6) / .45) ** 2, 0, 1)), f.Z - .46)); d = add_(d, w, .05)
        for p, q, a, b in (((.28, .52, -.50), (.60, .86, -.24), .07, .065), ((.60, .86, -.24), (.90, .78, .10), .065, .06), ((.90, .78, .10), (.96, .52, .42), .06, .065), ((.96, .52, .42), (.78, .05, .34), .060, .08), ((.24, .30, -.43), (.48, .30, -.42), .16, .13), ((.48, .25, -.42), (.68, -.08, .02), .12, .13)): d = add_(d, L(p, q, a, b), .07)
        d = add_(d, f.ell((s * .72, -.15, .12), (.23, .24, .23)), .08); d = cut_(d, f.ell((s * .92, -.17, .16), (.20, .18, .18)), .03)
        for p, q, a, b in (((.60, -.22, .26), (.05, -.42, .42), .085, .08), ((.68, -.30, .02), (.52, -.76, -.04), .12, .12), ((.52, -.78, -.02), (.07, -.50, .38), .075, .06)): d = add_(d, L(p, q, a, b), .06)
    return f.mesh(d)
@keep
def scapula():
    f = Field(.0095, (-.45, .58), (-.68, .68), (-.24, .30)); pts = np.array([(-.24, .50), (-.12, -.56), (.30, .26)]); n = len(pts); d2 = -1e9
    for i in range(n): a, b = pts[i], pts[(i + 1) % n]; e = (b - a) / np.linalg.norm(b - a); d2 = np.maximum(d2, (f.X - a[0]) * e[1] - (f.Y - a[1]) * e[0])
    d = np.maximum(d2 - .045, np.abs(f.Z + .10 * (f.X + .1) ** 2 - .05 * f.Y * f.Y) - .016); d = add_(d, f.chain([(-.26, .48, .01), (-.27, .1, 0), (-.13, -.58, .02)], [.026, .022, .034]), .03); d = add_(d, f.limb((-.11, -.56, .02), (.28, .17, 0), .030, .034), .04)
    for k in range(5): d = add_(d, f.limb((-.25, .22, .012 * k), (.22 + .016 * k, .33, .030 * k), .014, .016), .03)
    d = add_(d, f.chain([(.20, .33, .12), (.33, .42, .19), (.46, .43, .16)], [.026, .036, .032]), .03); d = add_(d, f.ell((.34, .25, 0), (.055, .115, .068)), .05); d = cut_(d, f.ell((.41, .25, 0), (.05, .085, .045)), .02); return f.mesh(add_(d, f.chain([(.24, .41, 0), (.30, .47, -.08), (.40, .43, -.13)], [.032, .030, .026]), .04))
def digit(f, d, P, r):                                           # a row of little bones with thick ends, a bit of room between them
    for a, b in zip(P[:-1], P[1:]):
        a, b = np.array(a, float), np.array(b, float); l = np.linalg.norm(b - a); u = (b - a) / l; a, b = a + u * r * .95, b - u * r * .95; e = add_(add_(f.limb(a, b, r * .68, r * .60), f.ell(a, (r * 1.08,) * 3), r * .9), f.ell(b, (r, r, r)), r * .9); d = e if d is None else np.minimum(d, e); r *= .86
    return d
@keep
def hand(k):                                                     # flat on the ground, the wrist at z = .08, the fingers toward -z. 1 = a meter
    f = Field(.00125, (-.075, .075), (-.006, .034), (-.125, .088)); d = None; rng = np.random.default_rng(4 + k); cu = (.45, 1.0)[k]
    for i in range(4): x = (-.027, -.009, .009, .026)[i]; l = (.94, 1.06, 1.0, .82)[i]; s = (-.25, -.06, .10, .30)[i] * (1 + .3 * k); z = .025; P = [(x, .008, z)]; [P.append((P[-1][0] + s * q * l, .007 + cu * y, P[-1][2] - q * l)) for q, y in ((.058, .010), (.038, .016), (.024, .008), (.019, -.001))]; d = digit(f, d, P, .0060)
    d = digit(f, d, [(-.030, .008, .042), (-.050, .010, .008), (-.060, .012, -.020), (-.062, .006, -.042)], .0066)
    for x, z in ((-.024, .036), (-.010, .034), (.005, .034), (.019, .038), (-.018, .050), (-.002, .050), (.013, .051)): d = np.minimum(d, f.ell((x, .008 + rng.uniform(-.001, .002), z), (.0074 * rng.uniform(.85, 1.1), .0070, .0076 * rng.uniform(.85, 1.1))))
    for x in (-.013, .010): d = np.minimum(d, np.maximum(f.limb((x, .008, .066), (x * 1.2, .009, .12), .0085, .006), f.Z - .080 - .006 * np.sin(f.X * 900)))
    return f.mesh(d)
@keep
def foot():
    f = Field(.0016, (-.065, .065), (-.008, .085), (-.150, .125)); d = None
    for i in range(5): x = (-.030, -.013, .003, .018, .032)[i]; l = (.92, 1.05, 1.0, .92, .84)[i]; P = [(x * .85, .034 - .004 * i, -.010 + .006 * i)]; [P.append((P[-1][0] + q * (x * 2.6), y, P[-1][2] - q * l)) for q, y in ((.066, .012), (.026, .012), (.016, .008), (.011, .006))[:3 if i == 0 else 4]]; d = digit(f, d, P, .0098 if i == 0 else .0066)
    for c, r in (((-.022, .040, .006), (.012, .012, .011)), ((-.005, .042, .008), (.009, .011, .010)), ((.008, .038, .010), (.008, .010, .010)), ((.023, .026, .018), (.012, .012, .015)), ((-.013, .046, .026), (.018, .014, .010))): d = np.minimum(d, f.ell(c, r))
    d = np.minimum(d, add_(f.ell((-.006, .060, .050), (.017, .016, .024)), f.ell((-.006, .046, .046), (.014, .014, .016)), .01)); d = np.minimum(d, add_(f.limb((.006, .026, .040), (.006, .022, .092), .015, .018), f.ell((.006, .020, .100), (.016, .020, .014)), .012)); return f.mesh(d)

def rib_at(W, D, drop, a1, y0=0., s=1, n=44):                    # from the spine round to the front, and which way its broad side is up
    a = np.linspace(.10, a1, n); x = W * np.sin(a) ** .85 + .018 * np.cos(a / 2); z = D * np.cos(a) + .25 * D * np.exp(-(a / .30) ** 2) * -1; y = y0 - drop * (a / math.pi) ** 1.1 + .018 * np.maximum(0, a - 2.3); return np.stack([s * x, y, z], 1)
def flat_tube(P, wide, thick, up, n=14, m=None):                 # an oval section: wide along up, thick across it
    d = np.gradient(P, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); up = np.broadcast_to(np.array(up, float), P.shape); u = up - d * (up * d).sum(1, keepdims=True); u /= np.maximum(np.linalg.norm(u, axis=1, keepdims=True), 1e-6); x = np.cross(d, u); a = np.arange(n) * 2 * math.pi / n; wide, thick = np.broadcast_to(wide, len(P)), np.broadcast_to(thick, len(P))
    V = P[:, None] + u[:, None] * (np.cos(a)[None] * wide[:, None])[..., None] + x[:, None] * (np.sin(a)[None] * thick[:, None])[..., None]; k = len(P); V = np.concatenate([V.reshape(-1, 3), P[:1], P[-1:]]); i, j = np.meshgrid(np.arange(k - 1), np.arange(n), indexing='ij'); q = np.stack([i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j], -1).reshape(-1, 4); c = np.arange(n)
    return V, np.concatenate([q, np.stack([c * 0 + k * n, (c + 1) % n, c, c], 1), np.stack([c * 0 + k * n + 1, (k - 1) * n + c, (k - 1) * n + (c + 1) % n, (k - 1) * n + (c + 1) % n], 1)])
def rib(W=.13, D=.105, drop=.07, a1=2.45, y0=0., s=1, w=.0072, t=.0036): P = rib_at(W, D, drop, a1, y0, s); k = np.linspace(0, 1, len(P)); return flat_tube(P, w * np.interp(k, [0, .05, .12, .5, .93, 1], [1.05, .75, .95, 1, 1.15, .9]), t * np.interp(k, [0, .06, .2, 1], [2.0, 1.5, 1.1, 1]), (0, 1, 0))
RW = [.055, .083, .103, .117, .126, .132, .135, .135, .131, .123, .108, .085]; RD = [.055, .072, .086, .096, .102, .106, .108, .107, .103, .096, .086, .072]

# ------------------------------------------------------------------ paint
def vn(P, seed=0):                                               # smooth noise in space, 0..1
    i = np.floor(P).astype(np.int64); f = P - i; f = f * f * (3 - 2 * f)
    def h(a, b, c): n = (i[:, 0] + a) * 374761393 + (i[:, 1] + b) * 668265263 + (i[:, 2] + c) * 1274126177 + seed * 974711; n = (n ^ (n >> 13)) * 1103515245 & 0x7fffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535.
    r = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): r = r + h(a, b, c) * np.where(a, f[:, 0], 1 - f[:, 0]) * np.where(b, f[:, 1], 1 - f[:, 1]) * np.where(c, f[:, 2], 1 - f[:, 2])
    return r
def dents(V, T, N, go=5):                                        # how hollow it is at every corner, over a few triangles
    e = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]); n = len(V); c = np.maximum(np.bincount(e[:, 0], minlength=n), 1); A = V
    for _ in range(go): A = np.stack([np.bincount(e[:, 0], A[e[:, 1], i], n) / c for i in range(3)], 1)
    return ((A - V) * N).sum(1)
PALE, GRAY, BROWN, EARTH = v3_(.60, .55, .44), v3_(.37, .36, .33), v3_(.33, .21, .115), v3_(.13, .105, .078)
def paint(Q, V, N, hollow, seed, age, dark=None):                # Q: the place on the bone in meters, V: in the world
    a, b, c, d = vn(Q * 14, seed), vn(Q * 42, seed + 1), vn(Q * 130, seed + 2), vn(Q * 330, seed + 3); mix = lambda x, y, t: x * (1 - t[:, None]) + y * t[:, None]; big = a * .6 + b * .4
    col = mix(np.tile(PALE, (len(Q), 1)), GRAY, ramp(.42, .72, big) * .85); col = mix(col, BROWN, np.clip(ramp(.62 - .35 * age, 1.0 - .35 * age, vn(Q * 19 + 7, seed + 5) * .6 + b * .25 + .25 * np.clip(hollow / .0012, 0, 1.5)), 0, 1) * (.45 + .5 * age)); col = col * (.56 + .48 * c + .36 * d)[:, None]
    pit = ramp(.80, .90, vn(Q * 210, seed + 9)) * ramp(.45, .7, b); col = col * (1 - .45 * pit)[:, None]; w = Q + .010 * np.stack([vn(Q * 55, seed + k) for k in (11, 12, 13)], 1)
    line = np.exp(-((vn(w * 26, seed + 20) - .5) / .011) ** 2) * ramp(.56, .70, vn(Q * 15, seed + 21)); col = col * (1 - .62 * line)[:, None]; col = col * (1 - .60 * np.clip(hollow / .0016, 0, 1))[:, None] * (1 + .16 * np.clip(-hollow / .0012, 0, 1))[:, None]
    col = mix(col, EARTH * (.7 + .6 * b)[:, None], ramp(.022, -.002, V[:, 1] + .02 * (a - .5)) * .7 + .25 * ramp(.3, -.9, N[:, 1]))
    return np.clip(col if dark is None else col * (1 - dark)[:, None], .012, 1)

# ------------------------------------------------------------------ putting one together
class Pile:
    def __init__(s, seed, age): s.p = []; s.seed, s.age = seed, age
    def add(s, vf, A=np.eye(3), t=(0, 0, 0), k=1., dark=None, age=0.): V, F = vf; T = F if F.shape[1] == 3 else np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]); Q = V * k; s.p.append((Q, Q @ A.T + np.array(t, float), T, dark, age)); return s
    def turn(s, A, t=(0, 0, 0)): s.p = [(Q, V @ A.T + np.array(t, float), T, d, a) for Q, V, T, d, a in s.p]; return s
    def drop(s, into=.004): y = min(V[:, 1].min() for _, V, *_ in s.p) + into; return s.turn(np.eye(3), (0, -y, 0))
    def made(s):                                                 # what sprites.py wants. What is under the ground goes
        out = [[] for _ in range(6)]; n = 0
        for j, (Q, V, T, dark, age) in enumerate(s.p):
            T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]; T = T[V[T][..., 1].max(1) > -.004]
            if not len(T): continue
            N = normals(V, T); mid = V.mean(0)
            if ((V - mid) * N).sum(1).mean() < 0: N = -N; T = T[:, ::-1]
            c = paint(Q, V, N, dents(V, T, N), s.seed * 31 + j * 7, np.clip(s.age + age, 0, 1), None if dark is None else dark(Q)); out[0].append(V); out[1].append(N); out[2].append(c[T].reshape(-1, 3)); out[3].append(np.full(len(T), .34)); out[4].append(Q * 1.6 + j); out[5].append(T + n); n += len(V)
        o = [np.concatenate(x) for x in out]; return o + [np.zeros(len(o[5]), int)]
SK = .118                                                        # half as high as a skull with its jaw
def holes(Q):                                                    # the sockets and the nose get black toward their ground
    p = Q / SK; ax = np.abs(p[:, 0]); e = np.hypot((ax - .29) / .235, (p[:, 1] + .015) / .20); n = np.hypot(ax / .15, (p[:, 1] + .25) / .19); z = p[:, 2]; return np.maximum(ramp(1.10, .85, e) * ramp(.60, .34, z) * (z > -.1), ramp(1.1, .8, n) * ramp(.66, .44, z) * (z > .1)) * .93
def skull_(P, A, t=(0, 0, 0), jaw=None, broken=0, age=0.):       # jaw: how far open, None without one. Its face toward -z before it is turned by A
    p = cranium(broken); A = A @ roty(math.pi); P.add(p['head'], A, t, SK, holes, age); P.add(p['upper'], A, t, SK, None, age)
    if jaw is not None:
        R = rotx(jaw); c = np.array(skulls.JOINT) * SK
        for k in ('jaw', 'lower'): P.add(p[k], A @ R, np.array(t) + A @ (c - R @ c), SK, None, age)
    return P
def cage(P, missing=(), short={}, side=(-1, 1), bones=True):     # upright, the spine at the back (+z), its middle at 0
    V0 = [.165 - .027 * i for i in range(12)]; r = np.random.default_rng(P.seed)
    for i in range(12):
        zb = .085 + .022 * math.sin(i / 11 * math.pi); P.add(vertebra(), roty(math.pi) @ rotx(.0), (0, V0[i], zb), .0262) if bones else None
        for s in side:
            if (i, s) in missing: continue
            a1 = {0: 2.50, 7: 2.35, 8: 2.15, 9: 1.95, 10: 1.55, 11: 1.15}.get(i, 2.72); a1 = min(a1, short.get((i, s), 9)); P.add(rib(RW[i], RD[i], .055 + .007 * i, a1, 0, s), np.eye(3), (0, V0[i] + .004 + r.uniform(-.002, .002), zb - RD[i] * .75 - .010))
            if i < 7 and a1 > 2.4 and bones: e = rib_at(RW[i], RD[i], .055 + .007 * i, a1, 0, s)[-1] + (0, V0[i] + .004, zb - RD[i] * .75 - .010); q = v3_(s * .012, .118 - .020 * i, -.075 - .004 * i); P.add(flat_tube(crv([e, (e + q) / 2 + (0, -.004, -.006), q], 12), .0060, .0042, (0, 1, 0)), age=.55)
    if bones: P.add(flat_tube(crv([(0, .145, -.066), (0, .112, -.077), (0, .05, -.090), (0, -.010, -.100), (0, -.038, -.100)], 24), np.interp(np.linspace(0, 1, 24), [0, .1, .25, .8, .9, 1], [.022, .027, .017, .020, .010, .004]), .0055, (1, 0, 0)))
    return P
def spine(P, pts, n, seed=0, gap=()):                            # lying along a line on the ground
    r = np.random.default_rng(seed); c = crv(pts, 100); run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(c, axis=0), axis=1))]
    for i in range(n):
        if i in gap: continue
        q = (i + .5) / n * run[-1]; p = np.array([np.interp(q, run, c[:, k]) for k in range(3)]); d = unit(np.array([np.interp(min(q + .01, run[-1]), run, c[:, k]) for k in range(3)]) - p + 1e-9); k = run[-1] / n * .97; roll = math.pi * .5 * r.uniform(.5, .9) + .0; x = unit(np.cross(d, (0, 1, 0))); u = np.cross(x, d); A = np.stack([x, d, np.cross(x, d)], 1); P.add(vertebra(), A @ roty(roll + r.uniform(-.25, .25)), p + (0, .018, 0), k * (.84 + .16 * i / n))
    return P
def long_(P, f, l, x, z, yaw, y=.02, roll=0., tip=0.): return P.add(f, roty(yaw) @ rotz(tip) @ rotx(roll), (x, y, z), l)

KINDS = []                                                       # (which group, how it is made)
def kind(g, seed, age=.2): return lambda f: KINDS.append((g, seed, age, f))
@kind('skull', 1, .05)
def _(P): skull_(P, rotx(.10)).drop()
@kind('skull', 2, .30)
def _(P): skull_(P, rotx(-.16), jaw=.20).drop()
@kind('skull', 3, .15)                                           # on its cheek
def _(P): skull_(P, rotz(1.25) @ rotx(.12)).drop()
@kind('skull', 4, .35)                                           # looking at the sky
def _(P): skull_(P, rotx(1.15) @ rotz(.25)).drop()
@kind('skull', 5, .55)                                           # on its forehead, the back of it up
def _(P): skull_(P, rotx(-1.0) @ rotz(-.2)).drop()
@kind('skull', 6, .10)
def _(P): skull_(P, rotx(.18) @ rotz(.15), broken=1).drop()
@kind('skull', 7, .85)
def _(P): skull_(P, rotz(-.42) @ rotx(.10)).drop()
@kind('skull', 8, .40)                                           # upside down
def _(P): skull_(P, rotz(2.75) @ rotx(.35)).drop()
@kind('skull', 9, .65)                                           # the back of it gone
def _(P): skull_(P, rotz(-1.1) @ rotx(.3), broken=2).drop()
@kind('skull', 10, .45)                                          # half in the ground
def _(P): skull_(P, rotz(.22) @ rotx(.42)).drop(.085)
@kind('jaw', 11, .30)
def _(P): [P.add(cranium(0)[k], rotx(.10) @ roty(math.pi), (0, 0, 0), SK) for k in ('jaw', 'lower')]; P.drop()
@kind('jaw', 12, .60)
def _(P): [P.add(cranium(0)[k], rotz(2.9) @ rotx(.5) @ roty(math.pi), (0, 0, 0), SK) for k in ('jaw', 'lower')]; P.drop()
@kind('limb', 13, .20)
def _(P): long_(P, femur(), .46, 0, 0, .15, roll=.6).drop()
@kind('limb', 14, .45)
def _(P): long_(P, tibia(), .39, 0, 0, -.1, roll=1.2); long_(P, thin(0), .37, .02, .055, .12); P.drop()
@kind('limb', 15, .30)
def _(P): long_(P, humerus(), .33, 0, 0, .1, roll=1.0).drop()
@kind('limb', 16, .55)
def _(P): long_(P, femur2(1), .46, .08, 0, .3, roll=.5).drop()
@kind('limb', 17, .25)
def _(P): long_(P, femur2(0), .46, -.10, 0, .2, roll=-.4).drop()
@kind('limb', 18, .35)                                           # a forearm
def _(P): long_(P, thin(1), .26, 0, -.014, .06, roll=.4); long_(P, thin(0), .27, .012, .022, -.10, roll=2.0); P.drop()
@kind('rib', 19, .25)
def _(P): P.add(rib(.13, .105, .02, 2.5)).drop()
@kind('rib', 20, .40)
def _(P):
    r = np.random.default_rng(5); [P.add(rib(r.uniform(.10, .135), r.uniform(.08, .108), .025, r.uniform(1.5, 2.6), 0, 1 if i % 2 else -1), roty(r.uniform(0, 6.28)) @ rotz(r.uniform(-.12, .12)), (r.uniform(-.13, .13), .006 * i, r.uniform(-.13, .13))) for i in range(6)]; P.drop()
@kind('cage', 21, .15)                                           # on its back
def _(P): cage(P, missing={(8, 1)}, short={(3, -1): 1.9, (5, 1): 1.6}).turn(rotx(math.pi / 2 - .05)).drop(.010)
@kind('cage', 22, .40)                                           # sitting in the ground, leaning
def _(P): cage(P, missing={(1, -1), (6, 1)}, short={(4, -1): 1.5, (2, 1): 2.0}).turn(rotz(.22) @ rotx(.38)).drop(.085)
@kind('cage', 23, .60)                                           # on its side, the upper ribs broken off
def _(P): cage(P, missing={(2, 1), (9, 1)}, short={(4, 1): 1.2, (5, 1): 1.0, (6, 1): 1.3, (7, 1): .9}).turn(rotx(.15) @ rotz(1.35) @ roty(.5)).drop(.012)
@kind('cage', 24, .30)                                           # only the spine and what stands up from it
def _(P):
    r = np.random.default_rng(9); q = {(i, s): r.uniform(.9, 1.9) for i in range(12) for s in (-1, 1)}; cage(P, missing={(0, 1), (4, 1), (7, -1), (11, -1)}, short=q); P.p = [p for p in P.p if p[1][:, 2].mean() > -.055 or len(p[1]) > 700]; P.turn(rotx(math.pi / 2 + .04)).drop(.014)
@kind('spine', 25, .35)
def _(P): spine(P, [(-.24, 0, .04), (-.08, 0, -.03), (.10, 0, .01), (.25, 0, .09)], 15, 1, (6,)).drop()
@kind('spine', 26, .55)
def _(P): spine(P, [(-.11, 0, 0), (0, 0, .025), (.10, 0, -.01)], 6, 2).drop()
@kind('hip', 27, .25)
def _(P): P.add(pelvis(), rotx(-.55) @ roty(math.pi), (0, 0, 0), .138).drop()
@kind('hip', 28, .50)                                            # on its face
def _(P): P.add(pelvis(), rotx(1.35) @ rotz(.1), (0, 0, 0), .138).drop()
@kind('blade', 29, .30)
def _(P): P.add(scapula(), rotx(-math.pi / 2 + .12) @ rotz(.4), (0, 0, 0), .155).drop()
@kind('hand', 30, .20)
def _(P): P.add(hand(0)).drop(.001)
@kind('hand', 31, .50)
def _(P): P.add(hand(1), roty(.6)).drop(.001); long_(P, thin(1), .25, .153, .197, -.97); long_(P, thin(0), .26, .128, .217, -1.03)
@kind('hand', 32, .35)
def _(P): P.add(foot()).drop(.001)
def litter(P, seed, n, R, h, ribs, vert):                        # limbs and ribs lying across each other, then small bits
    r = np.random.default_rng(seed); B = [(femur(), .44), (tibia(), .38), (humerus(), .32), (thin(0), .36), (femur2(1), .44), (femur2(0), .44), (thin(1), .25), (humerus(), .31)]
    for i in range(n): a, q = r.uniform(0, 6.28), R * .45 * math.sqrt(r.uniform()); f, l = B[i % len(B)]; long_(P, f, l, q * math.cos(a), q * math.sin(a), r.uniform(0, 6.28), .022 + h * i / n, r.uniform(0, 6), r.uniform(-.12, .12))
    for i in range(ribs): a, q = r.uniform(0, 6.28), R * .7 * math.sqrt(r.uniform()); P.add(rib(.12, .095, .02, r.uniform(1.3, 2.5), 0, 1 if i % 2 else -1), roty(r.uniform(0, 6.28)) @ rotz(r.uniform(-.3, .3)), (q * math.cos(a), .02 + h * i / ribs, q * math.sin(a)), age=r.uniform(-.3, .3))
    for i in range(vert): a, q = r.uniform(0, 6.28), R * r.uniform(.5, 1); P.add(vertebra(), rotx(r.uniform(0, 3)) @ rotz(r.uniform(0, 3)), (q * math.cos(a), .022, q * math.sin(a)), .030, age=r.uniform(-.2, .3))
@kind('heap', 33, .30)
def _(P): litter(P, 3, 8, .30, .10, 9, 7); P.add(pelvis(), roty(.8) @ rotx(1.2), (-.13, .13, .07), .130, age=.2); skull_(P, roty(-.5) @ rotz(.3) @ rotx(.1), (.12, .165, -.07), broken=1)
@kind('heap', 34, .50)                                           # three skulls on a bed of bones
def _(P): litter(P, 8, 6, .28, .05, 7, 5); skull_(P, roty(.3) @ rotx(.10), (-.12, .130, -.02), age=.1); skull_(P, roty(-.7) @ rotz(1.2), (.10, .120, -.08), age=-.3); skull_(P, roty(2.6) @ rotz(-.3) @ rotx(.2), (.03, .135, .13), age=.3)
POSE = []; _n = {}
for g, seed, age, f in KINDS: POSE.append(dict(gun='bones', v=0, anim=g, idx=_n.get(g, 0), eyes=False, muzzle=[0, 0, 0], eye=[0, .1, 0], fwd=[0, 0, -1], build=(seed, age, f))); _n[g] = _n.get(g, 0) + 1
def body(P):
    if 'made' not in P: p = Pile(P['build'][0], P['build'][1]); P['build'][2](p); P['made'] = p.made(); V = P['made'][0]; print('BUILT', P['anim'], P['idx'], 'corners', len(V), 'size', np.round(np.ptp(V, 0), 3).tolist(), flush=True)
    return P['made']
def creature_tests():
    cam, mats = studio(); rows = [[]]; only = [a for a in ARGS if a.isdigit()]
    for i, P in enumerate(POSE):
        if only and str(i) not in only: continue
        dress(P, mats); rows[-1] += [over(shoot(cam, P, e, z))[::(1 if only else 2), ::(1 if only else 2)] for e, z in (((0, 0), (25, 45), (25, 180), (50, 300)) if only else ((15, 20), (30, 200)))]
        if len(rows[-1]) >= 8: rows.append([])
    rows = [r for r in rows if r]; b = rows[0][0] * 0; [r.extend([b] * (len(rows[0]) - len(r))) for r in rows]; h = 4; [save(f'test_bones{k // h}', grid(rows[k:k + h])) for k in range(0, len(rows), h)]
