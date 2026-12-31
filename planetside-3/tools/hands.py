# hands.py - gloves that really hold the weapons. Each finger closes around the gun until something is in the way, then the glove is sculpted over those bones.
# A hand's own space: the wrist at the origin, x toward the thumb, y along the fingers, z out of the palm. Left hands are mirrored ones. (How the fingers close
# comes from the arms of ../and-nothing-remained, whose guns look along -z; poses are written that way here and turned around at the end.)
from kit import *
import guns

KNUCKLE = np.array([(.0300, .096, .000), (.0085, .1005, -.002), (-.0135, .096, -.001), (-.0335, .086, .003)])       # index, middle, ring, little finger
BONE = np.array([(.046, .028, .023), (.051, .032, .024), (.047, .030, .024), (.037, .023, .021)])
THICK = np.array([(.0122, .0114, .0104), (.0124, .0116, .0106), (.0118, .0110, .0100), (.0106, .0098, .0090)])
CMC = np.array((.020, .020, .008)); THUMB3 = np.array((.047, .034, .026)); REST = unit((.55, .68, .48)); TR = (.0152, .0132, .0120); LIMIT = np.array((92., 108., 72.))
def rot(v, axis, a): axis = unit(axis); return v * math.cos(a) + np.cross(axis, v) * math.sin(a) + axis * (axis @ v) * (1 - math.cos(a))
class Frame:                                   # where a hand is: side, the way the fingers point, the way the thumb's side looks, and a place on the gun that a place on the hand touches
    def __init__(s, side, fingers, thumb, gun, hand):
        s.side = side; s.Y = unit(fingers); t = np.array(thumb, float); s.X = unit(t - s.Y * (t @ s.Y)); s.Z = np.cross(s.X, s.Y) * side; s.A = np.stack([s.X, s.Y, s.Z], 1); s.O = np.array(gun, float) - s.A @ np.array(hand, float)
    def to(s, p): return np.asarray(p, float) @ s.A.T + s.O
    def back(s, v): return s.A.T @ np.array(v, float)
def chain(i, lean, c):                         # a finger's four points for three bends in degrees
    a = math.radians(-lean); y = np.array((math.sin(-a), math.cos(a), 0)); ax = np.array((math.cos(a), math.sin(a), 0)); q = KNUCKLE[i].copy(); P = [q]; g = 0
    for l, k in zip(BONE[i], c): g += math.radians(k); q = q + rot(y, ax, g) * l; P.append(q)
    return np.array(P)
def away(tr, z, far=.12): h = tr.find_nearest(Vector(z), far); return far if h[0] is None else h[3] if (z - np.array(h[0])) @ np.array(h[1]) > 0 else -h[3]
def wrap(F, tr, i, lean=0):                    # the bends that lay the whole finger on what is held
    best = (1e9, None)
    def cost(c):
        P = F.to(chain(i, lean, c)); s = 0
        for k in range(3):
            for t in (.25, .5, .75, 1.):
                if k == 0 and t < .5: continue
                g = away(tr, P[k] + (P[k + 1] - P[k]) * t) - THICK[i][k] * .97; s += g * (.6, 1., 1.3)[k] if g > 0 else -g * 14
        return s + abs(c[2] - c[1] * .6) * .0001 + max(0, 25 - c[1]) * .0006
    for a in range(0, 93, 7):
        for b in range(4, 109, 8):
            for c in range(4, 73, 14):
                v = cost((a, b, c)); best = min(best, (v, (a, b, c)))
    for s in (3., 1.):
        for _ in range(12):
            was = best[0]
            for d in np.vstack([np.eye(3), -np.eye(3), (1, -1, 0), (-1, 1, 0), (0, 1, -1), (0, -1, 1)]) * s: c = tuple(np.clip(np.array(best[1]) + d, 0, LIMIT)); best = min(best, (cost(c), c))
            if best[0] == was: break
    say('finger', i, 'bends', np.round(best[1]), 'off %.3f' % best[0]); return chain(i, lean, best[1])
def trigger(F, tr, at):                        # the first finger's tip on the trigger, not through the gun
    best = (9, 4, (10, 50, 30))
    for lean in range(-24, 25, 6):
        for a in range(-10, 81, 6):
            for b in range(5, 106, 7):
                P = F.to(chain(0, lean, (a, b, b * .5))); d = np.linalg.norm(P[3] - at) + (.004 if b < 20 else 0) + abs(lean) * .00008
                if d > .03 or d > best[0]: continue
                for k, f in ((0, .5), (0, .9), (1, .3), (1, .7)): d += max(0, .0125 - away(tr, P[k] + (P[k + 1] - P[k]) * f)) * 1.6
                if d < best[0]: best = (d, lean, (a, b, b * .5))
    say('trigger', best); return chain(0, best[1], best[2])
def grip(rake, yaw): r, y = math.radians(rake), math.radians(yaw); Y = np.array((0, -math.sin(r), -math.cos(r))); X = np.array((0, math.cos(r), -math.sin(r))); return Y * math.cos(y) + np.array((1., 0, 0)) * math.sin(y), X
def press(F, tr, at, out, along, slack=.004, seed=5):      # a thumb whose pad lies on the gun at a place and points along something; its bones keep their length, its joints bend only the way thumbs do
    rng = np.random.default_rng(seed); at, n, along = np.array(at, float), unit(out), unit(along); along = unit(along - n * (along @ n)); s = np.cross(n, along); c0 = F.to(CMC); rest = F.A @ REST; best = (1e9, None, None)
    def cost(q):
        d3 = rot(along, n, q[2]); d3 = unit(d3 - n * math.tan(q[3])); p3 = at + along * q[0] + s * q[1] + n * (TR[2] * .95); p2 = p3 - d3 * THUMB3[2]; w = p2 - c0; D = np.linalg.norm(w); u = w / max(D, 1e-9); a, b = THUMB3[0], THUMB3[1]; far = max(0, D - (a + b) * .997) + max(0, abs(a - b) * 1.02 - D); D_ = min(max(D, abs(a - b) * 1.02), (a + b) * .997)
        x = (D_ * D_ + a * a - b * b) / (2 * D_); h = math.sqrt(max(a * a - x * x, 0)); e = unit(np.cross(u, (.31, .77, .55))); f = np.cross(u, e); p1 = c0 + u * x + (e * math.cos(q[4]) + f * math.sin(q[4])) * h
        d1, d2 = unit(p1 - c0), unit(p2 - p1); A = lambda v, w_: math.degrees(math.acos(max(-1, min(1, v @ w_)))); m, i, r = A(d1, d2), A(d2, d3), A(d1, rest); c = far * 4000 + max(0, m - 38) * .5 + max(0, i - 38) * .5 + m * .02 + abs(i - 14) * .03 + max(0, r - 26) * .35 + r * .02 + max(0, (d3 - d2) @ n) * 30 + max(0, (d2 - d1) @ n - .25) * 14
        for P, Q, r0, r1, ts in ((c0, p1, .0150, TR[0], (.6, .8, 1.)), (p1, p2, TR[0], TR[1], (.25, .5, .75, 1.)), (p2, p3, TR[1], TR[2], (.35, .7))):
            for t in ts: c += max(0, (r0 + (r1 - r0) * t) * .96 - away(tr, P + (Q - P) * t, .05)) * 900
        return c + (abs(q[0]) + abs(q[1])) * 60 + abs(q[2]) * 1.2 + abs(q[3]) * 2, (p1, p2, p3), far
    S = np.array((slack, slack, .35, .22, math.pi))
    for k in range(5):
        q = None; c = 1e9
        for j in range(500):
            sp = S * (1 if j < 220 else .30 if j < 360 else .06); z = (rng.uniform(-1, 1, 5) * S) if j < 220 else np.clip(q + rng.normal(0, 1, 5) * sp * .6, -3 * S, 3 * S); v = cost(z)
            if v[0] < c: c, q, got = v[0], z, v
        if c < best[0]: best = (c, got[1], got[2])
    say('thumb', 'cost %.2f, %.4f too far' % (best[0], best[2])); return np.vstack([CMC, [(p - F.O) @ F.A for p in best[1]]])

for n, c, r in (('glove', '#33332f', .93), ('glove2', '#4b3f2e', .80), ('glove3', '#24262a', .52)): mat(n, c, r, 0, wear=.35 if n == 'glove3' else 0, bump=.00012, bscale=160, vary=.08)
def _s(p): a = noise(p, 3.6, 0, (1, 1, 1.6)); b = noise(p + 5, 6, 1); return np.where((a > .55)[:, None], .30, np.where((b > .9)[:, None], .95, .62)) * np.ones((len(p), 3))
CAMO['s'] = _s; mat('sleeve', '#c0c0c0', .95, 0, own=1, camo='s', vary=.05, bump=.0002, bscale=90)

def glove(C, T, e, sleeve):                    # C: four fingers of four points, T: the thumb's four, e: where the arm goes
    e = unit(e); wrist = np.array((0, -.004, 0)); far = wrist + e * (.36 if sleeve else .075); U = unit(np.array((1., 0, 0)) - e * e[0]); V = np.cross(e, U) * -1; V = V if V[2] > 0 else -V; W = .085 if sleeve else .062
    pts = np.vstack(list(C) + [T, [far + U * W, far - U * W, far + V * W, far - V * W, wrist + U * .05, wrist - U * .05, wrist + V * .05, wrist - V * .05, (.05, 0, .04), (-.05, 0, -.035), (-.05, .1, -.035), (.05, .1, .03)]]); b = Lump(pts.min(0) - .022, pts.max(0) + .022, .0019 if sleeve else .0016); G, P, H = 'glove', 'glove2', 'glove3'; at = lambda t, u, v: wrist + e * t + U * u + V * v
    b.tube([at(-.012, .0125, 0), at(.030, .0130, 0)], [.0225, .0240], G, .010); b.tube([at(-.012, -.0125, .001), at(.030, -.0130, 0)], [.0220, .0240], G, .010)
    for i in range(4): k = KNUCKLE[i]; b.tube([(k[0] * .55, .004, -.001), (k[0] * .80, .05, -.004), tuple(k)], [.0155, .0152, .0146], G, .010)
    b.box((-.001, .053, .001), (.0385, .045, .0130), G, .014, rnd=.011); b.ball((.026, .042, .013), (.0190, .034, .0180), P, .012, (0, 0, -20)); b.ball((-.028, .036, .012), (.0150, .036, .0150), P, .012); b.ball((.002, .083, .010), (.036, .013, .0100), P, .010); b.ball((0, .050, .0130), (.024, .030, .0045), P, .006)
    b.tube(T[:2], [.0180, .0158], G, .014, 2); b.tube([(.022, .052, .004), tuple(T[1] * .5 + np.array((.014, .035, .0015))), (.028, .078, .002)], .0100, P, .016); R = (.0158, .0140, .0128)
    for k in range(1, 3): b.tube(T[k:k + 2], [R[k - 1], R[k]], G if k == 1 else P, .0035, 2)
    b.ball(T[2], .0144, G, .003)
    def out(Q, k):                              # the back of a finger at its joint k
        d = unit(Q[k] - Q[k - 1]) - unit(Q[k + 1] - Q[k])
        if np.linalg.norm(d) < .05: w = unit(Q[k] - Q[k - 1]); d = np.array((0, 0, -1.)) + w * w[2]
        return unit(d)
    for i in range(4):
        Q, r = C[i], THICK[i]
        for k in range(3): b.tube(Q[k:k + 2], [r[k] * (1.04 if k else 1.08), r[k] * (1. if k < 2 else .93)], G if k < 2 else P, .0030, 2)
        b.ball(Q[1], r[1] * 1.10, G, .003); b.ball(Q[2], r[2] * 1.08, G, .003)
        for k in (1, 2):                        # stitched folds over the joints
            o = out(Q, k); a = unit(Q[k + 1] - Q[k - 1]); s = unit(np.cross(o, a)); q = Q[k] + o * r[k] * 1.06
            for w in (-.0050, -.0015, .0020, .0055): b.tube([q + s * -.0075 + a * w - o * .0032, q + a * w + o * .0002, q + s * .0075 + a * w - o * .0032], .00085, None, .0014, 3, op='cut', fine=True)
        d = unit(Q[1] - Q[0]); o = out(Q, 1); o = unit(o - d * (o @ d)); s = np.cross(o, d); m = Q[0] * .42 + Q[1] * .58 + o * r[0] * 1.02; b.box((0, 0, 0), (r[0] * .60, BONE[i][0] * .24, .0026), H, .0012, M=frame(m, s, d) if np.cross(s, d) @ o > 0 else frame(m, -s, d), rnd=.0022)       # a pad on each finger
        b.ap(lambda x, y, z: np.abs((x - Q[2][0]) * unit(Q[3] - Q[2])[0] + (y - Q[2][1]) * unit(Q[3] - Q[2])[1] + (z - Q[2][2]) * unit(Q[3] - Q[2])[2] - .0035) - .0005 + np.where((x - Q[2][0]) ** 2 + (y - Q[2][1]) ** 2 + (z - Q[2][2]) ** 2 < (r[2] * 1.35) ** 2, 0, 1), Q[2] - .02, Q[2] + .02, None, .0006, 'cut', fine=True)      # the seam of the finger tip
    # a hard guard over the knuckles
    K = KNUCKLE + (0, .001, -.0125); b.tube([K[0] + (.004, -.002, .002), K[1], K[2], K[3] + (-.003, -.002, .002)], [.0072, .0080, .0078, .0066], H, .0016, 5); [b.ball(K[i] + (0, 0, -.0025), (.0092, .0115, .0070), H, .0030) for i in range(4)]; b.box((-.001, .070, -.0165), (.0290, .0130, .0030), H, .003, (4, 0, 0), .003); [b.box((x, .070, -.0200), (.0016, .010, .0018), None, .0008, rnd=.0008, op='cut', fine=True) for x in (-.018, -.006, .006, .018)]
    b.box((-.001, .034, -.0165), (.0200, .0110, .0020), P, .002, rnd=.0018, fine=False)
    for i in range(3): m = (KNUCKLE[i] + KNUCKLE[i + 1]) / 2; b.tube([m * (.9, .62, 1) + (0, 0, -.0185), m * (.8, .42, 1) + (0, 0, -.0180), m * (.75, .25, 1) + (0, 0, -.0180)], .0009, None, .0014, 5, op='cut', fine=True)
    # the cuff, long enough to go over the sleeve
    def ringy(t0, t1, r0, r1, sq=1.10):
        def fn(x, y, z): h = (x - wrist[0]) * e[0] + (y - wrist[1]) * e[1] + (z - wrist[2]) * e[2]; u = (x - wrist[0]) * U[0] + (y - wrist[1]) * U[1] + (z - wrist[2]) * U[2]; v = (x - wrist[0]) * V[0] + (y - wrist[1]) * V[1] + (z - wrist[2]) * V[2]; r = r0 + (r1 - r0) * np.clip((h - t0) / (t1 - t0), 0, 1); return both(np.hypot(u / sq, v) - r, np.abs(h - (t0 + t1) / 2) - (t1 - t0) / 2, .003)
        return fn
    if sleeve:                                  # an arm in wrinkled cloth
        def arm(x, y, z):
            h = (x - wrist[0]) * e[0] + (y - wrist[1]) * e[1] + (z - wrist[2]) * e[2]; u = (x - wrist[0]) * U[0] + (y - wrist[1]) * U[1] + (z - wrist[2]) * U[2]; v = (x - wrist[0]) * V[0] + (y - wrist[1]) * V[1] + (z - wrist[2]) * V[2]; r = np.interp(h, [.03, .055, .10, .18, .27, .36], [.0360, .0385, .0440, .0515, .0560, .0580]); d = np.hypot(u / 1.06, v) - r; near = np.abs(d) < .016; w = np.zeros(d.shape, F4)
            if near.any(): q = np.stack([h[near] * 1.0, u[near] * .34, v[near] * .34], 1); q = q + .010 * np.stack([noise(q, 7, i) for i in range(3)], 1); f = np.abs(noise(q, 5.2, 0)); g = np.abs(noise(q + .4, 8.5, 1)); w[near] = .0052 * (1 - np.minimum(f, 1.5) / .75) + .0022 * (1 - np.minimum(g, 1.5) / .75)
            return np.maximum((d - w * step(.035, .075, h)) * .8, np.maximum(.030 - h, h - .355))
        b.all(arm, 'sleeve', .001); M = frame(at(.185, 0, -.0470), U, -e); M = M if np.array(M)[:3, 2] @ V < 0 else frame(at(.185, 0, -.0470), -U, -e); base = b.field() if 0 else None
        F0 = Lump(b.lo, b.hi, .004); F0.all(ringy(.02, .36, .036, .062, 1.06), G, .001); f0 = F0.field(); O = [(-.026, .070), (.026, .070), (.033, .050), (.030, -.066), (.018, -.082), (-.018, -.082), (-.030, -.066), (-.033, .050)]; b.plate(f0, M, O, -.016, .0255, 'polymer2', .003); b.plate(f0, M, [(x * .66, y * .74) for x, y in O], .0085, .0045, 'polymer', .002); [b.groove(f0, M, [(-.016, y), (.016, y)], .0026, .0105) for y in (-.030, -.018, -.006)]
        for t in (.125, .235): b.all(lambda x, y, z, t=t: np.maximum(np.abs(f0(x, y, z) + .0035) - .0095, np.abs((x - wrist[0]) * e[0] + (y - wrist[1]) * e[1] + (z - wrist[2]) * e[2] - t) - .0085), 'nylon', .001)
    b.all(ringy(.004, .062, .0320, .0425), G, .008); b.all(ringy(.052, .064, .0435, .0440), P, .0012); b.all(ringy(.012, .034, .0350, .0375), H, .0010); b.box((0, 0, 0), (.0135, .0105, .0030), 'polymer', .001, M=frame(at(.023, 0, -.0378), U, -e), rnd=.002); b.box((0, 0, 0), (.0020, .0130, .0012), None, .0008, M=frame(at(.023, .008, -.0405), U, -e), rnd=.0008, op='cut', fine=True)
    if not sleeve: b.all(ringy(.060, .10, .0375, .0385), None, .002, 'cut')
    n = np.argwhere(np.abs(b.D) < 4 * b.step); t = tuple(n.T); p = n * b.step + b.lo; h = (p - wrist) @ e; g = 1 - np.minimum(np.abs(noise(p + .003 * np.stack([noise(p, 30, i) for i in range(3)], 1), 13, 0)), 1.2) / .6; b.D[t] -= (np.where(h < .06, 1, 0) * (g * .00055 + noise(p, 12, 1) * .00040)).astype(F4); return b

RY = np.diag((-1., 1., -1.))
def make(name):
    def held(f, more=()): p = Part('gun', 'x'); f(p); P = np.concatenate([p.H[i][0] for i in range(len(p.H))]).astype(float) @ RY; return tree(np.concatenate([P.astype(F4)] + list(more)))
    ri, pi = held(guns.rifle0), held(guns.pistol); a = Asset('hands', 2, ao=.05); org = np.array((0, .045, .27))
    R = Frame(1, *grip(18, 20), (.0035, .007, .0190), (.030, .060, .0115)); CR = [trigger(R, ri, (0, .0100, -.0440))] + [wrap(R, ri, i, l) for i, l in ((1, 1), (2, 0), (3, -2))]; TR_ = press(R, ri, (-.0190, .0240, -.0150), (-1, .10, 0), (0, -.10, -1))
    Q = Frame(1, *grip(18, 20), (.0035, .007, .0190), (.030, .060, .0115)); CQ = [trigger(Q, pi, (0, .0100, -.0480))] + [wrap(Q, pi, i, l) for i, l in ((1, 1), (2, 0), (3, -2))]; TQ = press(Q, pi, (-.0135, .0360, -.0200), (-1, .10, 0), (0, .0, -1))
    L = Frame(-1, (.80, .05, -.55), (-.5, .15, -.8), (0, .0110, -.270), (.004, .070, .0140)); CL = [wrap(L, ri, i, l) for i, l in ((0, 5), (1, 1), (2, -2), (3, -5))]; TL = press(L, ri, (-.0240, .0480, -.300), (-1, 0, 0), (0, .10, -1))
    def lumpy(F, C, T, e, sleeve): l = glove(C, T, F.back(e), sleeve); return l
    def turn(F, o=(0, 0, 0)): m = np.eye(4); m[:3, :3] = RY @ F.A; m[:3, 3] = RY @ F.O - o; return Matrix(m.tolist())
    rh = lumpy(Q, CQ, TQ, (.12, -.177, .182), False); v, Fq, *_ = rh.solid(); v = Q.to(v); H_ = np.vstack([Fq[:, [0, 1, 2]], Fq[:, [0, 2, 3]]]); both_ = held(guns.pistol, [v[H_].astype(F4)])
    S = Frame(-1, (.30, -.38, -.87), (0, .88, -.4), (-.0320, -.0380, -.0010), (.004, .070, .0160)); CS = [wrap(S, both_, i, l) for i, l in ((0, 3), (1, 1), (2, -1), (3, -3))]; TS = press(S, both_, (-.0140, .0330, -.0560), (-1, 0, 0), (0, .06, -1))
    FI = Frame(-1, (0, -1, 0), (0, 0, 1), (0, 0, 0), (0, 0, 0)); CF = [chain(i, l, c) for i, l, c in ((0, 3, (28, 42, 24)), (1, 1, (34, 48, 28)), (2, -1, (40, 52, 30)), (3, -4, (46, 56, 32)))]; TF = np.array([CMC, (.047, .054, .020), (.052, .085, .031), (.046, .108, .040)])
    for q, F, C, T, e, sl, o, tri in (('M_HANDR', R, CR, TR_, (.07, -.18, .40), True, None, 3000), ('M_HANDL', L, CL, TL, (-.26, -.33, .50), True, org, 3000), ('M_HANDP', S, CS, TS, (-.36, -.26, .46), True, None, 3000), ('M_GRIPR', R, CR, TR_, (.12, -.177, .182), False, None, 900), ('M_GRIPL', L, CL, TL, (-.142, -.109, .215), False, org, 900), ('M_GRIPP', S, CS, TS, (-.20, -.13, .19), False, None, 800), ('M_FIST', FI, CF, TF, None, False, None, 800)):
        l = glove(C, T, F.back(e) if e else np.array((0, -1., 0)), sl)
        M = turn(F, o if o is not None else (0, 0, 0))
        if q == 'M_FIST': m = np.eye(4); m[:3, :3] = F.A; M = Matrix(m.tolist())
        else: say('WRIST', q, np.round(np.array(M)[:3, 3], 4))
        a.part(q, q, layer=0 if sl else 1, place=[M], ext=.0035, ang=75).sculpt(l, tri)
    a.finish()
    # looked at on the guns
    for n, f, hs in (('hand_rifle', guns.rifle0, (('M_HANDR', None), ('M_HANDL', org))), ('hand_pistol', guns.pistol, (('M_HANDR', None), ('M_HANDP', None))), ('grip_rifle', guns.rifle0, (('M_GRIPR', None), ('M_GRIPL', org)))):
        p = Part('gun', 'x'); f(p); P = np.concatenate([h[0] for h in p.H]).astype(float); g = corners(P.reshape(-1, 3), np.concatenate([h[1] for h in p.H]).reshape(-1, 3), 127, np.tile([20, 20, 22, 0], (len(P) * 3, 1)), np.zeros((len(P) * 3, 2))); keep = dict(a.meshes); a.meshes = {k: [v[0].copy()] for k, v in keep.items() if k in dict(hs)}; a.meshes['gun'] = [g]; at = (0, .03, .12) if 'rifle' in n else (0, .0, .04); z = .50 if 'rifle' in n else .30
        preview(a, [((1, .25, .35), at, z), ((-1, .2, .3), at, z), ((.12, .35, -1), at, z), ((.2, -.9, .5), at, z), ((-.8, .5, -.5), at, z), ((.7, .1, 1), at, z)], tint=(.33, .25, .15), name=n, offs={k: o for k, o in hs if o is not None}); a.meshes = keep
    preview(a, [((1, .1, .2), (0, -.09, 0), .32), ((-1, .1, .2), (0, -.09, 0), .32), ((.1, .1, 1), (0, -.09, 0), .32)], only=['M_FIST'], name='fist')
