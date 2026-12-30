# The arms of the first-person view: bare, muscular, veiny and hairy forearms in black fingerless leather gloves, after Counter-Strike beta 1.0's.
# Used by tools/weapons.py, which asks for one hand after the other, each in its own pose. Every hand closes by itself around whatever it holds:
# a finger bends at all its joints until something is in the way (like a robot's gripper), so grips fit and nothing goes through anything.
# A hand's own space, meters: the wrist at the origin, x toward the thumb, y along the fingers, z out of the palm. Left hands are mirrored ones.
import os, sys, math, hashlib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, '..', 'multiplayer64', 'tools'))
import numpy as np
import clay_soldier as cs
from clay_soldier import Lump, curve, noise, sample, polydist, ell, rgb
from mathutils import Vector

SKIN = ('#a26d47', .3, 0, 0); RED = ('#9a5638', .3, 0, 0); NAIL = ('#c79a7a', .3, 0, 0); LEA = ('#1d1e20', .8, 0, 0); LEA2 = ('#101112', .8, 0, 0); HAIR = '#24160d'
LOOK = 'look' in sys.argv; STEP = .0024 if LOOK else .0017
KNUCKLE = np.array([(.0300, .096, .000), (.0085, .1005, -.002), (-.0135, .096, -.001), (-.0335, .086, .003)])       # index, middle, ring, little finger
BONE = np.array([(.046, .028, .023), (.051, .032, .024), (.047, .030, .024), (.037, .023, .021)])
THICK = np.array([(.0114, .0104, .0094), (.0116, .0106, .0095), (.0110, .0100, .0090), (.0098, .0088, .0080)])
CMC = np.array((.020, .020, .008))
def unit(v): v = np.array(v, float); return v / max(np.linalg.norm(v), 1e-9)

class Frame:                                   # where a hand is on the gun: gun = O + x X + y Y + z Z
    def __init__(s, side, fingers, thumb, gun, hand):      # the way the fingers point, the way the thumb's side looks, and a place on the gun that a place on the hand touches
        s.side = side; s.Y = unit(fingers); s.X = unit(np.array(thumb, float) - s.Y * (np.array(thumb, float) @ s.Y)); s.Z = np.cross(s.X, s.Y) * side; s.A = np.stack([s.X, s.Y, s.Z], 1); s.O = np.array(gun, float) - s.A @ np.array(hand, float)
    def to(s, p): return np.asarray(p, float) @ s.A.T + s.O
    def back(s, v): return s.A.T @ np.array(v, float)       # a direction

def rot(v, axis, a): axis = unit(axis); return v * math.cos(a) + np.cross(axis, v) * math.sin(a) + axis * (axis @ v) * (1 - math.cos(a))
def chain(i, lean, c, twist=0):                # a finger's four points for three bends in degrees
    a = math.radians(-lean); y = np.array((math.sin(-a), math.cos(a), 0)); ax = np.array((math.cos(a), math.sin(a), 0)); ax = unit(ax + np.array((0, 0, math.tan(math.radians(twist))))); q = KNUCKLE[i].copy(); P = [q]; g = 0
    for l, k in zip(BONE[i], c): g += math.radians(k); q = q + rot(y, ax, g) * l; P.append(q)
    return np.array(P)
SPEED = np.array((1.0, 1.15, .75)); LIMIT = np.array((92., 108., 72.))
def grasp(F, tree, i, lean=0, start=(0, 5, 3), limit=None, gap=.0002, twist=0):      # closes finger i around what is in the tree
    c = np.array(start, float); L = LIMIT if limit is None else np.array(limit, float); free = [True] * 3
    def hits(P):
        for k in range(3):
            for t in (.35, .65, 1.):
                if t == 1. and k < 2: continue
                p = P[k] + (P[k + 1] - P[k]) * t; r = THICK[i][k] * (.97 if t < 1 else .9); q = tree.find_nearest(Vector(F.to(p)), r)
                if q[0] is not None and q[3] < r + gap: return k
        return -1
    for _ in range(140):
        if not any(free): break
        n = c + SPEED * 1.6 * np.array(free); n = np.minimum(n, L); k = hits(chain(i, lean, n, twist))
        if k >= 0:
            for j in range(k + 1): free[j] = False
            # the joints past the one that touched go on alone, if they can
            continue
        if np.allclose(n, c): break
        c = n
    return c

THUMB3 = np.array((.047, .034, .026)); REST = unit((.55, .68, .48)); TR = (.0145, .0122, .0112)
def grip(rake, yaw, roll=0):                   # a right hand around something upright: rake: how far the fingers point down, yaw: how far they point to the right, so that the web between thumb and finger sits behind it and not beside it
    r, y, o = [math.radians(a) for a in (rake, yaw, roll)]; Y = np.array((0, -math.sin(r), -math.cos(r))); X = np.array((0, math.cos(r), -math.sin(r))); Y = Y * math.cos(y) + np.array((1., 0, 0)) * math.sin(y); return Y, rot(X, Y, o)
def press(name, F, tree, at, out, along, slack=.004, seed=5):      # a thumb whose pad lies on the gun at a place (out: away from the gun there) and points along something. Its bones keep their length, its joints bend only the way thumbs do
    rng = np.random.default_rng(seed); at, n, along = np.array(at, float), unit(out), unit(along); along = unit(along - n * (along @ n)); s = np.cross(n, along); c0 = F.to(CMC); rest = F.A @ REST; best = (1e9, None, None)
    def cost(q):
        d3 = rot(along, n, q[2]); d3 = unit(d3 - n * math.tan(q[3])); p3 = at + along * q[0] + s * q[1] + n * (TR[2] * .93); p2 = p3 - d3 * THUMB3[2]; w = p2 - c0; D = np.linalg.norm(w); u = w / max(D, 1e-9); a, b = THUMB3[0], THUMB3[1]; far = max(0, D - (a + b) * .997) + max(0, abs(a - b) * 1.02 - D); D_ = min(max(D, abs(a - b) * 1.02), (a + b) * .997)
        x = (D_ * D_ + a * a - b * b) / (2 * D_); h = math.sqrt(max(a * a - x * x, 0)); e = unit(np.cross(u, (.31, .77, .55))); f = np.cross(u, e); p1 = c0 + u * x + (e * math.cos(q[4]) + f * math.sin(q[4])) * h
        d1, d2 = unit(p1 - c0), unit(p2 - p1); A = lambda v, w_: math.degrees(math.acos(max(-1, min(1, v @ w_)))); m, i, r = A(d1, d2), A(d2, d3), A(d1, rest); c = far * 4000
        c += max(0, m - 38) * .5 + max(0, i - 38) * .5 + m * .02 + abs(i - 14) * .03 + max(0, r - 26) * .35 + r * .02
        c += max(0, (d3 - d2) @ n) * 30 + max(0, (d2 - d1) @ n - .25) * 14          # joints don't bend backwards
        for P, Q, r0, r1, ts in ((c0, p1, .0150, TR[0], (.6, .8, 1.)), (p1, p2, TR[0], TR[1], (.25, .5, .75, 1.)), (p2, p3, TR[1], TR[2], (.35, .7))):
            for t in ts:
                z = P + (Q - P) * t; rr = r0 + (r1 - r0) * t; h_ = tree.find_nearest(Vector(z), .05)
                if h_[0] is None: continue
                g = h_[3] if (z - np.array(h_[0])) @ np.array(h_[1]) > 0 else -h_[3]; c += max(0, rr * .94 - g) * 900
        return c + (abs(q[0]) + abs(q[1])) * 60 + abs(q[2]) * 1.2 + abs(q[3]) * 2, (p1, p2, p3), (m, i, r, far)
    S = np.array((slack, slack, .35, .22, math.pi))
    for k in range(6):
        q = None; c = 1e9
        for j in range(500):
            sp = S * (1 if j < 220 else .30 if j < 360 else .06); z = (rng.uniform(-1, 1, 5) * S) if j < 220 else np.clip(q + rng.normal(0, 1, 5) * sp * .6, [-3 * v for v in S], [3 * v for v in S]); v = cost(z)
            if v[0] < c: c, q, got = v[0], z, v
        if c < best[0]: best = (c, got[1], got[2])
    print('THUMB', name, 'cost %.2f, bends %.0f and %.0f, %.0f from rest, %.4f too far' % (best[0], *best[2]), flush=True); return [tuple((p - F.O) @ F.A) for p in best[1]]

def wrap(F, tree, i, lean=0, limit=None):      # like grasp, but looks for the bends that lay the whole finger on what is held, also when it starts out touching it
    L = LIMIT if limit is None else np.array(limit, float); best = (1e9, None)
    def cost(c):
        P = F.to(chain(i, lean, c)); t_ = 0
        for k in range(3):
            for t in (.25, .5, .75, 1.):
                if k == 0 and t < .5: continue
                z = P[k] + (P[k + 1] - P[k]) * t; r = THICK[i][k] * .95; h = tree.find_nearest(Vector(z), .12)
                g = .12 if h[0] is None else (h[3] if (z - np.array(h[0])) @ np.array(h[1]) > 0 else -h[3]) - r; t_ += g * (.6, 1., 1.3)[k] if g > 0 else -g * 14
        return t_ + abs(c[2] - c[1] * .6) * .0001 + max(0, 25 - c[1]) * .0006
    G = [(a, b, c) for a in range(0, int(L[0]) + 1, 7) for b in range(4, int(L[1]) + 1, 8) for c in range(4, int(L[2]) + 1, 14)]
    for c in G:
        v = cost(c)
        if v < best[0]: best = (v, np.array(c, float))
    for s in (3., 1.):
        for _ in range(12):
            was = best[0]
            for d in np.vstack([np.eye(3), -np.eye(3), (1, -1, 0), (-1, 1, 0), (0, 1, -1), (0, -1, 1)]) * s:
                c = np.clip(best[1] + d, 0, L); v = cost(c)
                if v < best[0]: best = (v, c)
            if best[0] == was: break
    print('FINGER', i, 'bends', np.round(best[1]), 'off %.3f' % best[0], flush=True); return best[1]

def build(name, F, fingers, thumb, elbow, tree=None, length=.33, fat=1., seed=1, hair=1700):
    """fingers: four of (lean, (bends)) or (lean, 'grasp'[, limits]). thumb: its knuckle, joint and tip in the hand's space. elbow: a direction in the gun's space.
    Gives back vertices, normals, colors (0..1, as the screen shows them), triangles and a material for each triangle (0 skin, 1 leather, 2 hair)."""
    rng = np.random.default_rng(seed); C = []
    for i, f in enumerate(fingers):
        if f[1] == 'grasp': c = grasp(F, tree, i, f[0], *( [f[2]] if len(f) > 2 else [] ), **({'limit': f[3]} if len(f) > 3 else {}))
        elif f[1] == 'wrap': c = wrap(F, tree, i, f[0], *f[2:])
        else: c = np.array(f[1], float)
        C.append(chain(i, f[0], c))
    if thumb[0] == 'press': thumb = press(name, F, tree, *thumb[1:])
    h_, y_ = unit(np.array((0, 1., 0))), unit(-F.back(elbow)); print('WRIST', name, 'bent %.0f degrees' % math.degrees(math.acos(max(-1, min(1, h_ @ y_)))), flush=True)
    kept = os.path.join(ROOT, 'obj', 'arms'); os.makedirs(kept, exist_ok=True); sign = hashlib.md5(repr((F.side, np.round(np.concatenate(C), 5).tolist(), np.round(np.array(thumb, float), 5).tolist(), np.round(F.back(elbow), 5).tolist(), length, fat, seed, hair, STEP, open(__file__, encoding='utf8').read())).encode()).hexdigest(); kept = os.path.join(kept, sign + '.npz')
    if os.path.exists(kept): z = np.load(kept); print('ARM', name, 'as before', flush=True); return dict(v=F.to(z['v']), n=z['n'] @ F.A.T, c=z['c'], t=z['t'], m=z['m'])
    T = np.vstack([CMC, np.array(thumb, float)]); e = unit(F.back(elbow)); wrist = np.array((0, -.004, 0)); far = wrist + e * length
    U = unit(np.array((1., 0, 0)) - e * e[0]); V = np.cross(e, U) * -1       # U: the thumb's side of the arm, V: the palm's
    if V[2] < 0: V = -V
    pts = np.vstack(C + [T, [wrist + e * t_ + W_ for t_, r_ in ((0, .036), (.15, .062)) for W_ in (U * r_, -U * r_, V * r_, -V * r_)], [far + U * .06, far - U * .06, far + V * .055, far - V * .055, (.05, 0, .03), (-.05, 0, -.03), (-.05, .1, -.03), (.05, .1, .03)]]); lo, hi = pts.min(0) - .02, pts.max(0) + .02
    b = Lump(lo, hi, STEP, .35); at = lambda t, u, v: wrist + e * t + U * u * fat + V * v * fat
    # the forearm: two bones at the wrist, then the muscles
    b.tube([at(-.005, .0125, 0), at(.05, .0125, 0), at(.14, .010, 0), at(length, .010, 0)], [.0185, .0195, .029, .036], SKIN, .010); b.tube([at(-.005, -.0125, .001), at(.05, -.013, 0), at(.14, -.012, 0), at(length, -.010, 0)], [.0178, .0190, .029, .036], SKIN, .012)
    b.tube([at(.055, .020, .004), at(.12, .029, .006), at(.19, .034, .008), at(.26, .030, .008), at(length, .018, .006)], [.011, .0195, .0275, .0285, .022], SKIN, .014)       # the big one on the thumb's side
    b.tube([at(.050, -.010, .012), at(.12, -.014, .020), at(.20, -.018, .025), at(length, -.014, .022)], [.011, .0205, .0285, .026], SKIN, .013)                                      # the inside
    b.tube([at(.040, -.004, -.011), at(.11, .000, -.017), at(.18, .003, -.023), at(.25, .004, -.024), at(length, 0, -.015)], [.010, .0185, .0255, .0270, .022], SKIN, .011)                    # the outside
    b.tube([at(.060, -.022, -.004), at(.14, -.029, -.008), at(.21, -.032, -.008), at(length, -.024, -.006)], [.010, .0165, .0225, .022], SKIN, .011); b.ball(at(.012, -.020, -.012), .0095, SKIN, .010)          # along the ulna, and its knob at the wrist
    for v0, v1, u in ((.0145, .019, -.002), (.0140, .018, .007)): b.tube([at(-.005, u, v0 + .0015), at(.035, u, v0 + .0025), at(.085, u * 1.4, v1 + .002)], [.0032, .0034, .0030], SKIN, .006)     # sinews inside the wrist
    # the hand
    for i in range(4): k = KNUCKLE[i]; b.tube([(k[0] * .50, .004, -.001), (k[0] * .78, .05, -.004), tuple(k)], [.0135, .0135, .0128], SKIN, .010)
    b.box((-.001, .053, .001), (.036, .044, .0112), SKIN, .014, rnd=.010); b.ball((.026, .042, .013), (.017, .033, .0165), SKIN, .012, (0, 0, -20)); b.ball((-.028, .036, .011), (.0135, .034, .0135), SKIN, .012); b.ball((.002, .083, .009), (.034, .012, .009), SKIN, .010)
    R0 = [.0165, .0132, .0118, .0100]; b.tube(T[:2], R0[:2], SKIN, .014, 2); b.tube([(.022, .052, .004), tuple(T[1] * .5 + np.array((.028, .070, .003)) * .5), (.028, .078, .002)], .0085, SKIN, .016)      # the web between thumb and finger
    for k in range(1, 3): b.tube(T[k:k + 2], R0[k:k + 2], SKIN, .0035, 2)
    b.ball(T[2], .0123, SKIN, .003)
    for i in range(4):
        P, r = C[i], THICK[i]
        for k in range(3): b.tube(P[k:k + 2], [r[k] * (1.04 if k else 1.06), r[k] * (.98 if k < 2 else .90)], SKIN, .0030, 2)
        b.ball(P[1], r[1] * 1.10, SKIN, .003); b.ball(P[2], r[2] * 1.07, SKIN, .003); m = (P[2] + P[3]) / 2; b.ball(m, r[2] * 1.02, SKIN, .004)
    def out(P, k):                              # the back of a finger at its joint k
        d = unit(P[k] - P[k - 1]) - unit(P[min(k + 1, 3)] - P[k]) if k < 3 else np.zeros(3)
        if np.linalg.norm(d) < .05: d = np.array((0, 0, -1.)) - unit(P[k] - P[k - 1]) * (np.array((0, 0, -1.)) @ unit(P[k] - P[k - 1]))
        return unit(d)
    # creases and red over the knuckles, nails
    for P, r in [(C[i], THICK[i]) for i in range(4)] + [(np.vstack([T[0], T[1], T[2], T[3]]), np.array(R0[1:]))]:
        for k in (1, 2):
            o = out(P, k); s = unit(np.cross(o, P[k] - P[k - 1])); q = P[k] + o * r[k] * 1.02; b.ball(q, .0065, RED, .001, op='paint'); a = unit(P[k + 1] - P[k - 1])
            for w in (-.0026, .0004, .0032): b.tube([q + s * -.006 + a * w - o * .0016, q + a * w + o * .0004, q + s * .006 + a * w - o * .0016], .00075, None, .0012, 3, op='cut')
        t = unit(P[3] - P[2]); o = out(P, 2); o = unit(o - t * (o @ t)); q = P[3] - t * r[2] * .10 + o * r[2] * .62; s = np.cross(t, o); M = cs.Matrix(((s[0], t[0], o[0], q[0]), (s[1], t[1], o[1], q[1]), (s[2], t[2], o[2], q[2]), (0, 0, 0, 1)))
        h = np.array((r[2] * .62, r[2] * .78, r[2] * .34)); b.ap(lambda x, y, z: ell(x, y, z, h), -h, h, NAIL, .0010, M=M)
    # veins: found on the skin by looking outward from the middle of the arm
    def skin(t, a):
        t, a = np.atleast_1d(t).astype(float), np.atleast_1d(a).astype(float); d = np.cos(a)[:, None] * U + np.sin(a)[:, None] * V; c = wrist + e * t[:, None]; rr = np.arange(.006, .085, .0008)
        q = (c[:, None] + d[:, None] * rr[None, :, None] - b.lo) / STEP; D = sample(b.D, q.reshape(-1, 3)).reshape(len(t), -1); j = np.argmax(D > 0, 1); j = np.maximum(j, 1); n = np.arange(len(t)); d0, d1 = D[n, j - 1], D[n, j]; r = rr[j - 1] + .0008 * np.clip(d0 / np.minimum(d0 - d1, -1e-6), 0, 1)
        return c + d * r[:, None], d
    deg = math.radians; V_ = []
    for a0, sway, t0, t1 in ((-15, 18, -.01, .29), (28, 16, .01, .27), (-58, 20, -.01, .28), (-100, 16, .00, .26), (70, 14, .02, .25), (118, 16, .03, .26), (165, 14, .04, .27), (-140, 14, .02, .24)):
        n = 9; t = np.linspace(t0, t1, n); a = np.radians(a0 + sway * np.sin(np.linspace(0, 5.5, n) + rng.uniform(0, 6)) + rng.uniform(-7, 7, n)); V_.append((t, a, rng.uniform(.0021, .0029)))
        for _ in range(2): j = rng.integers(1, n - 3); s = rng.choice((-1, 1)); m = 4; V_.append((np.linspace(t[j], t[j] + rng.uniform(.04, .08), m), a[j] + s * np.radians(np.linspace(0, rng.uniform(22, 42), m)) ** 1. , rng.uniform(.0014, .0019)))
    lines = []
    for t, a, r in V_: p, d = skin(t, a); lines.append((p - d * r * .25, r))
    for p, r in lines: b.tube(p, [r * .8] + [r] * (len(p) - 2) + [r * .5], SKIN, .0042, 4)
    vein = np.vstack([curve(p, 6) for p, r in lines])
    # the glove: the hand again, a little fatter, cut off across the first joint of every finger and past the wrist
    g = Lump(lo, hi, STEP, .35); w = .0019
    for i in range(4): k = KNUCKLE[i]; g.tube([(k[0] * .50, -.004, -.001), (k[0] * .78, .05, -.004), tuple(k)], [.0135 + w, .0135 + w, .0130 + w], LEA, .010)
    g.box((-.001, .050, .001), (.036 + w, .046, .0112 + w), LEA, .014, rnd=.010); g.ball((.026, .042, .013), (.017 + w, .033, .0165 + w), LEA, .012, (0, 0, -20)); g.ball((-.028, .036, .011), (.0135 + w, .034, .0135 + w), LEA, .012); g.ball((.002, .083, .009), (.034, .012, .009 + w), LEA, .010)
    g.tube(T[:2], [R0[0] + w, R0[1] + w], LEA, .014, 2); g.tube([(.022, .052, .004), tuple(T[1] * .5 + np.array((.028, .070, .003)) * .5), (.028, .078, .002)], .0085 + w, LEA, .016)
    def sleeve(a, c, ra, rc): g.ap(lambda x, y, z: stub(x, y, z, a, c, ra, rc), np.minimum(a, c) - .02, np.maximum(a, c) + .02, LEA, .0045)
    ends = []
    for i in range(4): a, c = C[i][0], C[i][0] + (C[i][1] - C[i][0]) * .66; sleeve(a, c, THICK[i][0] * 1.06 + w, THICK[i][0] + w); ends.append((c, unit(c - a), THICK[i][0] + w))
    c = T[1] + (T[2] - T[1]) * .42; sleeve(T[1], c, R0[1] + w, R0[1] * .97 + w); ends.append((c, unit(T[2] - T[1]), R0[1] * .97 + w))
    g.tube([at(-.012, .0125, 0), at(.022, .0125, 0)], .0190 + w * 1.3, LEA, .010); g.tube([at(-.012, -.0125, .001), at(.022, -.013, 0)], .0184 + w * 1.3, LEA, .010)
    g.ap(lambda x, y, z: ((x - at(.017, 0, 0)[0]) * e[0] + (y - at(.017, 0, 0)[1]) * e[1] + (z - at(.017, 0, 0)[2]) * e[2]) * -1, lo, hi, None, .0016, op='cut')      # its end past the wrist
    B = g.D.copy()
    def strap(x, y, z):                         # a strap around the wrist
        i = [np.clip(np.rint((v - g.lo[j]) / STEP).astype(int), 0, B.shape[j] - 1) for j, v in enumerate((x, y, z))]; h = (x - wrist[0]) * e[0] + (y - wrist[1]) * e[1] + (z - wrist[2]) * e[2]; return np.maximum(B[i[0], i[1], i[2]] - .0016, np.abs(h - .003) - .0085)
    g.ap(strap, lo, hi, LEA2, .0010)
    for c, d, r in ends: s = unit(np.cross(d, (.3, .5, .81))); q = np.cross(d, s); g.tube([c - d * .0012 + (s * math.cos(a) + q * math.sin(a)) * (r - .0002) for a in np.linspace(0, 2 * math.pi, 15)], .00105, LEA2, .0010, 2)      # hems
    for i in range(3): m = (KNUCKLE[i] + KNUCKLE[i + 1]) / 2; g.tube([m + (0, -.006, -.016), m * (.9, .72, 1) + (0, 0, -.0165), m * (.8, .42, 1) + (0, 0, -.0155)], .0011, LEA2, .0015, 5, op='cut')      # seams on its back
    near = np.argwhere(np.abs(g.D) < 4 * STEP); t = tuple(near.T); p = near * STEP + g.lo; f = 1 - np.minimum(np.abs(noise(p + .003 * np.stack([noise(p, 30, i) for i in range(3)], 1), 26, 0)), 1.2) / .6; g.D[t] -= (f * .00045 + noise(p, 16, 1) * .00035).astype(np.float32)      # creased leather
    b.ap(lambda x, y, z: g.D[tuple(np.clip(np.rint((v - g.lo[j]) / STEP).astype(int), 0, g.D.shape[j] - 1) for j, v in enumerate((x, y, z)))], lo, hi, LEA, .0004)
    m = (g.D < STEP * 1.2); keep = np.linalg.norm(g.C[..., :3] - np.array(rgb(LEA2[0])), axis=3) < .02; b.C[m & keep, :3] = rgb(LEA2[0])

    # meshed; every vertex gets its color
    q, F4 = b.nets(); v = q * STEP + b.lo; gr = (v - b.lo) / STEP; N = b.grad(gr, 1.3); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-6); K = sample(b.C, gr - N * .35); col = K[:, :3] / np.maximum(1e-6, 1); lea = K[:, 3] > .55
    occ = lambda r: 1 - np.clip(sample(b.D, gr + N * r / STEP) / r, 0, 1); close, wide, rim = occ(.004), occ(.014), 1 - np.clip(-sample(b.D, gr - N * .006 / STEP) / .006, 0, 1); shade = (1 - .55 * close) * (1 - .50 * wide)
    tv = np.min(np.linalg.norm(v[:, None, :] - vein[None, ::3], axis=2), 1) if len(v) < 60000 else np.concatenate([np.min(np.linalg.norm(c[:, None, :] - vein[None, ::3], axis=2), 1) for c in np.array_split(v, 40)]); onv = np.clip(1 - tv / .0032, 0, 1); besides = np.clip(1 - np.abs(tv - .0042) / .0022, 0, 1)
    n1, n2, n3 = noise(v, 22, 0), noise(v, 60, 1), noise(v, 7, 2); s = col.copy(); s *= (1 + .07 * n1 + .055 * n2 + .05 * n3)[:, None]; s = s * (1 - onv[:, None] * .34) + np.array(rgb('#74705f')) * onv[:, None] * .34; s *= (1 - .24 * besides)[:, None]; s = s * (1 - .10 * np.clip(n3, 0, 1))[:, None] + np.array((.55, .20, .12)) * (.06 * np.clip(n3, 0, 1))[:, None]
    l = col * (1 + .10 * n1 + .10 * n2)[:, None] + (np.clip(rim - .35, 0, 1) * .22 * (1 + .5 * n1))[:, None] * np.array((1, .97, .92)); c = np.where(lea[:, None], l, s) * shade[:, None]; c = np.clip(c, .004, 1)
    A = np.linalg.norm(v[F4[:, 1]] - v[F4[:, 0]], axis=1); tri = np.vstack([F4[:, [0, 1, 2]], F4[:, [0, 2, 3]]]); mat = (lea[tri].mean(1) > .5).astype(int)
    # the hair, one by one: they grow toward the hand and lean to the outside
    H = hair; t = rng.uniform(.028, .30, H * 3); a = rng.uniform(-math.pi, math.pi, H * 3); want = .12 + .88 * np.clip(np.cos(a - math.radians(-52)) * .75 + .35, 0, 1); ok = rng.random(H * 3) < want; t, a = t[ok][:H], a[ok][:H]; p, d = skin(t, a)
    hv, hn, ht = [], [], []; side = np.cross(d, e); L = rng.uniform(.009, .019, len(t)); lean = rng.uniform(.25, .95, len(t)); W = rng.uniform(.00036, .00056, len(t))
    for i in range(len(t)):
        along = unit(-e + side[i] * lean[i] * (1 if math.sin(a[i] - math.radians(-52)) > 0 else -1) * -1); x = unit(np.cross(d[i], along)); base = len(hv)
        for j, (k, up, w_) in enumerate(((0, -.0004, 1.), (.5, .0014, .9), (1., .0020, .25))):
            o = p[i] + along * L[i] * k + d[i] * up
            for m in (x * w_, d[i] * .9 * w_, -x * w_): hv.append(o + m * W[i]); hn.append(d[i])
        for j in range(2):
            for m in range(3): z0, z1 = base + j * 3 + m, base + j * 3 + (m + 1) % 3; ht += [(z0, z1, z1 + 3), (z0, z1 + 3, z0 + 3)]
    if hv:
        # a hair in the air is put back on the skin
        hv = np.array(hv); gh = (hv - b.lo) / STEP; dh = sample(b.D, gh); Nh = b.grad(gh, 1.); Nh /= np.maximum(np.linalg.norm(Nh, axis=1, keepdims=True), 1e-6); high = np.tile(np.repeat((.0001, .0011, .0019), 3), len(hv) // 9); hv = hv - Nh * (dh - high)[:, None]; hn = Nh
        hc = np.array(rgb(HAIR)) * rng.uniform(.7, 1.5, (len(t), 1)); hc = np.repeat(hc, 9, 0); tri = np.vstack([tri, np.array(ht) + len(v)]); mat = np.concatenate([mat, np.full(len(ht), 2)]); v = np.vstack([v, hv]); N = np.vstack([N, hn]); c = np.vstack([c, hc])
    g_ = F.to(v); Ng = N @ F.A.T; nf = np.cross(g_[tri[:, 1]] - g_[tri[:, 0]], g_[tri[:, 2]] - g_[tri[:, 0]]); flip = (nf * Ng[tri].mean(1)).sum(1) < 0; tri[flip] = tri[flip][:, ::-1]
    np.savez(kept, v=v, n=N, c=c, t=tri, m=mat)
    print('ARM', name, b.D.shape, len(v), 'points', len(tri), 'triangles', flush=True)
    return dict(v=g_, n=Ng, c=c, t=tri, m=mat)

def stub(x, y, z, a, c, ra, rc):               # a cone with a flat end at c
    u = c - a; l = float(np.linalg.norm(u)); u = u / l; h = (x - a[0]) * u[0] + (y - a[1]) * u[1] + (z - a[2]) * u[2]; t = np.clip(h / l, 0, 1); q = np.sqrt(np.maximum((x - a[0]) ** 2 + (y - a[1]) ** 2 + (z - a[2]) ** 2 - h * h, 0)); s = np.sqrt((x - a[0]) ** 2 + (y - a[1]) ** 2 + (z - a[2]) ** 2) - ra
    d = np.maximum(q - (ra + (rc - ra) * t), h - l); return np.where(h < 0, s, d)
