# people.py - how a person is made (the kit from TALL ORDER). One mesh per person with bones in it and three heads (grin, gasp, straight
# face). The skeleton must match people.h: same joints, same frames.
import sys, os, math, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
UARM, FARM, THIGH, SHIN = .26, .24, .41, .40
B_BODY, B_HEAD, B_UAR, B_FAR, B_HAR, B_UAL, B_FAL, B_HAL, B_THR, B_SHR, B_FTR, B_THL, B_SHL, B_FTL, B_EYR, B_EYL, B_LIR, B_LIL, B_BRR, B_BRL, B_N = range(21)
S_NONE, S_SKIN, S_HAIR, S_TOP, S_LEGS = range(5)   # the instance's colors
SKIN, HAIR, WHITE = 0xffffff, 0xffffff, 0xffffff
P_PLAIN, P_PLAID, P_STRIPE, P_DOTS, P_FLORAL, P_ARGYLE, P_PIN, P_WAVES, P_PAISLEY, P_TWEED = range(10)   # cloth patterns, see scene.frag


def joint(a, b, l1, l2, pole):
    a, b = np.array(a, float), np.array(b, float); d = b - a; l = np.linalg.norm(d); mx = (l1 + l2) * .995
    if l > mx: b = a + d * (mx / l); l = mx; d = b - a
    u = d / l; x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); q = np.array(pole, float) - u * np.dot(pole, u); return a + u * x + nrm(q) * h, b


def seg(P, a, b): d = b - a; t = np.clip(((P - a) @ d) / (d @ d), 0, 1); return np.linalg.norm(P - a - t[:, None] * d, axis=1), t


def poly(pts, rd=0):
    """signed distance to a polygon in x/y"""
    v = [np.array(p, float) for p in pts]; n = len(v)
    def f(x, y, z):
        d = 1e9; s = 1.
        for i in range(n):
            a, b = v[i], v[i - 1]; e = b - a; wx, wy = x - a[0], y - a[1]; t = np.clip((wx * e[0] + wy * e[1]) / (e @ e), 0, 1); d = np.minimum(d, (wx - e[0] * t) ** 2 + (wy - e[1] * t) ** 2); c1, c2, c3 = y >= a[1], y < b[1], e[0] * wy > e[1] * wx; m = (c1 & c2 & c3) | (~c1 & ~c2 & ~c3); s = np.where(m, -s, s)
        return s * np.sqrt(d) - rd
    return f


def turn(a, b):
    """the smallest rotation that takes direction a to direction b; people.h does the same"""
    a, b = nrm(a), nrm(b); c = np.cross(a, b); k = np.array([[0, -c[2], c[1]], [c[2], 0, -c[0]], [-c[1], c[0], 0]]); return np.eye(3) + k + k @ k / (1 + a @ b)


def corners(p, uvc):
    """give every triangle its own texture place at each corner; points are doubled only along the seams"""
    t = p.T.reshape(-1); q = uvc.reshape(-1, 2); key = np.concatenate([t[:, None], np.round(q * 4000).astype(int)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); i = t[first]
    for k in ('P', 'N', 'C', 'M', 'B', 'W', 'S', 'AO'): setattr(p, k, getattr(p, k)[i])
    p.UV = q[first]; p.T = inv.reshape(-1, 3); return p


def both(f): return lambda x, y, z: f(np.abs(x), y, z)
def front(f, z0=0.): return lambda x, y, z: np.maximum(f(x, y, z), z0 - z)


class Person:
    def __init__(s, name, **k):
        d = dict(stand=False, belly=0., fem=False, chest=1., skin=0xe2a67c, hair=0x4a2a18, top=0xc8581e, legs=0x5a3a24, pose=None, hips=1., sho=1.)
        d.update(k); [setattr(s, a, b) for a, b in d.items()]; s.name = name; s.parts = []; s.heads = [[], [], []]; s.H = .845 if s.stand else .555; H = s.H; s.T = {}
        for i, x in ((0, -1), (1, 1)):
            S = V(x * .195, H + .368, 0); W = V(x * .175, H + .165, .285 + .06 * max(0, s.belly)) if not s.stand else V(x * .275, H - .02, .06); F = V(-x * .35, -.05, 1) if not s.stand else V(0, -1, .25); N = V(0, -1, 0) if not s.stand else V(-x, 0, 0)
            if s.pose == 'waiter': W, F, N = (V(-.36, 1.226, .195), V(-.65, 0, .75), V(0, 1, 0)) if i == 0 else (V(.36, H + .23, .08), V(1, 0, .15), V(0, -1, 0))
            if s.pose == 'chef': W, F, N = V(x * .24, .955, .30), V(-x * .3, 0, 1), V(0, -1, 0)
            if s.pose: E, W = joint(S, W, UARM, FARM, V(x * .55, -1, -.45))
            else:   # arms held away from the body while sculpting, so that sleeve and shirt don't grow together
                E = S + UARM * nrm(V(x * .95, -1, .10)); W = E + FARM * nrm(V(x * .30, -1, .30) if s.stand else V(x * .12, -.45, 1)); F, N = (V(0, -1, .25), V(-x, 0, 0)) if s.stand else (V(-x * .1, -.1, 1), V(0, -1, 0))
            RU = frame(E - S, V(0, 0, 1)); s.T[B_UAR + 3 * i] = (RU, S); s.T[B_FAR + 3 * i] = (turn(E - S, W - E) @ RU, E); y = nrm(F); z = nrm(N - y * (N @ y)); s.T[B_HAR + 3 * i] = (np.stack([np.cross(y, z) * -x, y, z], 1), W)
            A = V(x * .078, H - .01, 0); f = V(x * .10, .06, .27 - .05 * i) if not s.stand else V(x * .085, .06, .0); K, f = joint(A, f, THIGH, SHIN, nrm(V(x * .10, .1 if s.stand else .9, 1))); s.T[B_THR + 3 * i] = (frame(K - A, V(0, 0, 1)), A); s.T[B_SHR + 3 * i] = (frame(f - K, V(0, 0, 1)), K); s.T[B_FTR + 3 * i] = (np.eye(3), f)
        s.T[B_BODY] = (np.eye(3), V(0, H, 0)); s.hp = V(0, H + .425, .004); s.T[B_HEAD] = (np.eye(3), s.hp); s.eye = V(.047, .222, .088)
    def J(s, b): return s.T[b][1]
    def arm(s, i): return s.J(B_UAR + 3 * i), s.J(B_FAR + 3 * i), s.J(B_HAR + 3 * i)
    def leg(s, i): return s.J(B_THR + 3 * i), s.J(B_SHR + 3 * i), s.J(B_FTR + 3 * i)

    # ---- skinning
    def rig_arm(s, p, i, torso=None, armf=None):
        """weights along one arm; with torso and armf (sculpts) the shoulder is blended by which of the two a point belongs to"""
        S, E, W = s.arm(i); u, w = nrm(E - S), nrm(W - E); bis = nrm(u + w); e = sstep(-.050, .050, (p.P - E) @ bis); near = ((p.P - S) @ u) > .10; p.B[:, 0] = B_UAR + 3 * i; p.B[:, 1] = B_FAR + 3 * i; p.W = e
        if torso is not None:
            a = sstep(-.030, .030, torso.at(p.P) - armf.at(p.P)); d, t = seg(p.P, S, E); up = (e < .02) | (((p.P - S) @ u) < .10); m = up & (a < .999); p.B[m, 0] = B_BODY; p.B[m, 1] = B_UAR + 3 * i; p.W[m] = a[m]
        return p
    def rig_legs(s, p, pelvis=None):
        x = p.P[:, 0]; i = (x > 0).astype(int)
        for q in (0, 1):
            A, K, f = s.leg(q); m = i == q; u, w = nrm(K - A), nrm(f - K); bis = nrm(u + w); P = p.P[m]; e = sstep(-.06, .06, (P - K) @ bis); h = sstep(-.03, .10, (P - A) @ u) if s.stand else sstep(-.02, .09, (P - A) @ u); lo = ((P - A) @ u) < .20; a = np.where(lo, B_BODY, B_THR + 3 * q); b = np.where(lo, B_THR + 3 * q, B_SHR + 3 * q); p.B[m, 0] = a; p.B[m, 1] = b; p.W[m] = np.where(lo, h, e)
        return p
    def rig_sleeves(s, p, T, A):
        """one shirt: torso and both arms in a single skin"""
        x = p.P[:, 0]; dt = T.at(p.P); s.seam = np.zeros((len(x), 2))
        for i in (0, 1):
            m = (x > 0) == (i == 1); q = Part(p.P[m], p.N[m], np.zeros((0, 3), int), p.C[m]); da = A[i].at(q.P); S, E, W = s.arm(i); u, w = nrm(E - S), nrm(W - E); a = sstep(-.034, .034, dt[m] - da); e = sstep(-.050, .050, (q.P - E) @ nrm(u + w)); al = (q.P - S) @ u; far = (al > .13) & (a > .5) | (e > .5) & (a > .5); B0 = np.where(far, B_UAR + 3 * i, B_BODY); B1 = np.where(far, B_FAR + 3 * i, B_UAR + 3 * i); p.B[m, 0] = B0; p.B[m, 1] = B1; p.W[m] = np.where(far, e, a)
            s.seam[m, 0] = a; s.seam[m, 1] = e
        return p

    # ---- the body under everything
    def torso(s, grow=0.):
        H, b, f = s.H, s.belly, s.fem; T = Sculpt(.006); g = grow
        T.ell((0, H + .00, -.004 + .02 * b), (.148 * s.hips + .035 * b + g, .115, .118 + .035 * b + g)); T.ell((0, H + .15, .006 + .045 * b), ((.126 if f else .143) + .068 * b + g, .17, (.100 if f else .113) + .092 * b + g), k=.06); T.ell((0, H + .305, -.002), ((.148 if f else .168) * s.chest + g, .125, .108 * s.chest + g), k=.05)
        for x in (-1, 1): T.cone((x * .055, H + .392, -.012), (x * .158 * s.sho, H + .350, -.004), .056 + g, .052 + g, k=.05)
        if f: [T.ell((x * .064, H + .278, .078), (.058 + g, .054 + g, .050 + g), k=.035) for x in (-1, 1)]
        else: [T.ell((x * .070, H + .315, .066), (.075, .055, .045 + g), k=.05) for x in (-1, 1)]
        T.cone((0, H + .40, -.008), (0, H + .445, -.002), .066 + g, .056 + g, k=.04); return T
    def sleeves(s, r=(.061, .054, .050, .043), upto=1.):
        A = []
        for i in (0, 1):
            S, E, W = s.arm(i); S = S + (E - S) * .06 + V(.010 if i == 0 else -.010, -.016, 0); q = Sculpt(.006); q.cone(S, E, r[0] - .004, r[1], k=.02)
            if upto > .5: q.cone(E, E + (W - E) * (upto * 2 - 1 if upto < 1 else .93), r[2], r[3], k=.03)
            else: q.ops.clear(); q.cone(S, S + (E - S) * (upto * 2 + .1), r[0], r[1] + .004, k=.02)
            A.append(q)
        return A
    def folds(s, amp=.0035, seed=1):
        """creases where the cloth bunches: elbows, armpits, waist"""
        js = [(s.arm(i)[1], nrm(s.arm(i)[2] - s.arm(i)[0]), .075, 1.) for i in (0, 1)] + [(s.arm(i)[0] + V(0, -.07, .02), nrm(V(.6, 1, .1) * V(1 if i else -1, 1, 1)), .07, .8) for i in (0, 1)] + [(V(0, s.H + .05, .03), V(0, 1, 0), .11, .7)]
        def f(x, y, z, d):
            o = 0; m = noise(x * 16, y * 16, z * 16, seed) * 3.6
            for c, u, r, w in js: px, py, pz = x - c[0], y - c[1], z - c[2]; q = np.exp(-(px * px + py * py + pz * pz) / (r * r)); t = px * u[0] + py * u[1] + pz * u[2]; o = o + q * w * np.sin(t * 150 + m * 2.2)
            return -amp * o - amp * .7 * (noise(x * 22, y * 9, z * 22, seed + 5) - .5)
        return f
    def add(s, *p): s.parts += p; return p[-1]
    def on(s, p, b, slot=0): return s.add(p.bone(b).slot(slot))

    def shirt(s, faces=7000, pat=P_PLAIN, kind=K_CLOTH, col=WHITE, slot=S_TOP, upto=1., cuff=True, grow=0., hem=-.045, neck=.055, amp=.0035, seed=1, r=(.061, .054, .050, .043), ro=.9, cuffcol=None):
        """torso and sleeves in one piece, open at the neck and the wrists"""
        T = s.torso(grow); A = s.sleeves([q + grow for q in r], upto); W = Sculpt(.0062); W.col(col); W.ops = list(T.ops); W.lo, W.hi = T.lo.copy(), T.hi.copy()
        for o in W.ops: o[5][:] = hexc(col)
        for q in A: W.ops += [(f, l, h, .035, op, hexc(col), so) for f, l, h, k, op, c, so in q.ops]; W.lo = np.minimum(W.lo, q.lo); W.hi = np.maximum(W.hi, q.hi)
        for i in (0, 1):   # the sleeve is hollow at its end
            S, E, Wr = s.arm(i); a, b = (E, Wr) if upto > .5 else (S, E); end = a + (b - a) * ((upto * 2 - 1) if upto > .5 and upto < 1 else .93 if upto >= 1 else upto * 2); u = nrm(b - a); rr = r[3] if upto > .5 else r[1]; W.cone(end - u * .012 + u * rr, end + u * .10, rr + grow - .006, rr + .02, k=.004, op='-') if False else None
            def cutend(x, y, z, d, e=end + u * (-.004 if upto >= 1 else .0), u=u, r=rr + grow, full=upto >= 1): t = (x - e[0]) * u[0] + (y - e[1]) * u[1] + (z - e[2]) * u[2]; px, py, pz = x - e[0] - u[0] * t, y - e[1] - u[1] * t, z - e[2] - u[2] * t; q = np.sqrt(px * px + py * py + pz * pz); near = np.where((q < r * 1.5) & (t < .12), t, -1); core = np.where((q < r * 1.3) & (t > -.03) & (t < .07), -(q - r + .0125), -1) if not full else -1; return np.maximum(np.maximum(near, np.where(t > -.02, core, -1)) - d, 0)
            W.fn(cutend, end - .16, end + .16)
        W.fn(s.folds(amp, seed), s.H * V(0, 1, 0) + V(-1, -.12, -1), V(1, s.H + .39, 1)); H = s.H
        W.fn(lambda x, y, z, d: np.maximum((H + hem) - y - np.where(np.abs(x) < .25, 0, 9) - d, 0), V(-1, H - .3, -1), V(1, H + hem + .05, 1)); W.fn(lambda x, y, z, d: np.maximum(np.maximum(y - (H + .372 + neck) + z * .35, np.where(y > H + .36, -(np.sqrt(x * x + (z + .004) ** 2) - .057), -1)) - d, 0), V(-.12, H + .33, -.12), V(.12, H + .6, .12))
        s.base = W; s.tor = T; p = W.mesh(faces, kind, ro); p.M[:, 3] = pat; s.rig_sleeves(p, T, A); p.S[:] = slot
        if upto >= 1:   # the sleeve ends a little way inside the cuff and it is dark in there
            for i in (0, 1): S, E, Wr = s.arm(i); u = nrm(Wr - E); q = p.P - (E + (Wr - E) * .93 - u * .004); t = q @ u; m = (t > -.0025) & (np.linalg.norm(q - t[:, None] * u, axis=1) < .06); p.C[m] *= .30
        s.add(p); s.fixuv(p)
        if upto <= .5:   # a sewn hem round the short sleeve
            for i in (0, 1): S, E, Wr = s.arm(i); u = nrm(E - S); rr = mix(r[0], r[1], upto * 2) + grow + .001; c = lathe([(rr - .010, .0), (rr + .003, -.002), (rr + .0055, .004), (rr + .0050, .016), (rr + .002, .020), (rr - .012, .019), (rr - .012, .0)], cuffcol if cuffcol is not None else col, n=24, kind=kind, ro=ro).moved(frame(u, V(0, 0, 1)), S + (E - S) * upto * 2 - u * .012); s.on(c, B_UAR + 3 * i, slot if cuffcol is None else 0)
        elif upto < 1:   # rolled up
            for i in (0, 1): S, E, Wr = s.arm(i); u = nrm(Wr - E); f = upto * 2 - 1; rr = mix(r[2], r[3], f) + grow; c = lathe([(rr - .010, .0), (rr + .004, -.003), (rr + .0085, .006), (rr + .0080, .026), (rr + .004, .033), (rr - .010, .031), (rr - .010, .0)], cuffcol if cuffcol is not None else col, n=24, kind=kind, ro=ro).moved(frame(u, V(0, 0, 1)), E + (Wr - E) * f - u * .022); c.M[:, 3] = pat; c.UV = c.P[:, :2].copy(); s.on(c, B_FAR + 3 * i, slot if cuffcol is None else 0)
        if cuff and upto >= 1:
            for i in (0, 1):
                S, E, Wr = s.arm(i); u = nrm(Wr - E); R = frame(u, V(0, 0, 1)); rr = r[3] + grow; c = lathe([(rr - .006, .0), (rr + .003, -.002), (rr + .0055, .004), (rr + .0045, .030), (rr + .002, .034), (rr - .008, .033), (rr - .010, .0)], cuffcol if cuffcol is not None else col, n=22, kind=kind, ro=ro).moved(R, E + u * (FARM * .93 - .022)); c.M[:, 3] = 0 if pat != P_PLAID else pat; s.on(c, B_FAR + 3 * i, slot if cuffcol is None else 0); s.on(ball((0, 0, 0), (.0045, .0045, .0025), 0xf0e6d0, 10, ro=.3).moved(R, E + u * (FARM * .93 - .006) + R @ V(0, 0, rr + .005)), B_FAR + 3 * i)
        return p
    def fixuv(s, p):
        """cut the cloth like a tailor: front, back, two halves of each sleeve; the pattern never runs across a seam"""
        H = s.H; t = p.T; P = p.P[t]; c = P.mean(1); a, e = s.seam[t].mean(1).T; arm = a > .5; back = c[:, 2] < 0; sg = np.where(c[:, 0] < 0, -1., 1.)[:, None]; x, y, z = P[:, :, 0], P[:, :, 1], P[:, :, 2]
        g = np.arctan2(x, z); g = np.where(back[:, None] & (g * sg < 0) & (np.abs(g) > 1.6), g + 2 * math.pi * sg, g); k = sstep(H + .24, H + .40, y); flat = np.where(back[:, None], sg * .15 * math.pi - x, x); U = mix(g * .15, flat, k); W = y + np.maximum(.10 - np.abs(z), 0) * .9 * k
        for i in (0, 1): R, o = s.T[B_UAR + 3 * i]; arm &= ~(((c[:, 0] > 0) == (i == 1)) & (((c - o) @ R)[:, 1] < .035))   # the shoulder itself belongs to the front and the back
        for i in (0, 1):
            for far in (0, 1):
                m = arm & ((c[:, 0] > 0) == (i == 1)) & ((e > .5) == bool(far)); R, o = s.T[(B_FAR if far else B_UAR) + 3 * i]; l = (P[m] - o) @ R; g = np.arctan2(l[:, :, 0], l[:, :, 2]); g = g - 2 * math.pi * np.round((g - g[:, :1]) / (2 * math.pi)); U[m] = g * .055; W[m] = l[:, :, 1] + UARM * far
        corners(p, np.stack([U, W], 2))

    def arms(s, frm, col=SKIN):
        """bare arms from `frm` (0 shoulder, .5 elbow) to the wrist"""
        for i in (0, 1):
            S, E, W = s.arm(i); q = Sculpt(.005); a = S + (E - S) * min(1, max(0, frm * 2 - .10)) if frm < .5 else E + (W - E) * (frm * 2 - 1.15); u = nrm(W - E); f = .86 if s.fem else 1.
            if frm < .5: q.cone(a, E, .044 * f, .037 * f, k=.02); q.ell(S + (E - S) * .55 + V(0, .0, .008), (.043 * f, .052, .043 * f), k=.03) if frm < .2 else None; a = E
            q.cone(a, W - u * .005, .037 * f, .0262 * f, k=.02); q.ell(E + (W - E) * .28, .042 * f, k=.03); p = q.mesh(1300, K_SKIN, .55); s.rig_arm(p, i); s.add(p.slot(S_SKIN))
    def trousers(s, faces=6000, kind=K_CLOTH, pat=P_PLAIN, flare=1., belt=0x3a2014, buckle=0xd8b060, grow=0., crease=True, slot=S_LEGS, col=WHITE, amp=.003, ro=.9):
        H, b = s.H, s.belly; q = Sculpt(.0062); q.col(col); g = grow; q.ell((0, H - .012, -.012), (.152 * s.hips + .046 * b + g, .115, .124 + .046 * b + g)); st = s.stand
        for i in (0, 1):
            A, K, f = s.leg(i); x = 1 if i else -1; q.cone(A + V(0, .0, 0), K, .086 * (.5 + .5 * s.hips) + g, .062 + g, k=.045); u = nrm(f - K); m = K + (f - K) * .55; e = f - u * .012; q.cone(K, m, .061 + g, .054 + g, k=.03); q.cone(m, e, .054 + g, .058 + .028 * flare + g, k=.02)
            q.cone(m + (e - m) * .55, e + u * .06, .030, .045 + .028 * flare + g, k=.004, op='-')
            q.fn(lambda x, y, z, d, e=e, u=u: np.maximum(np.where((x - e[0]) ** 2 + (z - e[2]) ** 2 < .014, (x - e[0]) * u[0] + (y - e[1]) * u[1] + (z - e[2]) * u[2] - .012, -1) - d, 0), e - .16, e + .16)
        ks = [(s.leg(i)[1], nrm(s.leg(i)[2] - s.leg(i)[0])) for i in (0, 1)] + [(s.leg(i)[0] + V(0, .03, .06), V(.5 if i else -.5, 1, .8)) for i in (0, 1)]
        def fo(x, y, z, d):
            o = 0; m = noise(x * 13, y * 13, z * 13, 9) * 7
            for c, u in ks: r2 = (x - c[0]) ** 2 + (y - c[1]) ** 2 + (z - c[2]) ** 2; o = o + np.exp(-r2 / .0075) * np.sin(((x - c[0]) * u[0] + (y - c[1]) * u[1] + (z - c[2]) * u[2]) * 120 + m)
            return -amp * o - amp * (noise(x * 14, y * 7, z * 14, 3) - .5)
        q.fn(fo); q.fn(lambda x, y, z, d: np.maximum(y - (H + .052) - d, 0), V(-1, H, -1), V(1, H + .3, 1)); s.legsc = q; p = q.mesh(faces, kind, ro); p.M[:, 3] = pat; s.rig_legs(p); p.S[:] = slot; p.UV[:, 0] = p.P[:, 0] + p.P[:, 2] * .35; p.UV[:, 1] = p.P[:, 1] - p.P[:, 2] * .9; s.add(p)
        if belt is not None: s.belt(belt, buckle)
    def belt(s, col, buckle, y=.040, h=.017):
        q = Sculpt(.004); q.col(col); b = s.tor if hasattr(s, 'tor') else s.torso(); H = s.H; q.layer(b, .008, .008, lambda x, yy, z: np.abs(yy - H - y) - h, (-.26, H + y - h, -.2), (.26, H + y + h, .27)); s.on(q.mesh(1300, K_LEATHER, .45), B_BODY)
        if buckle is not None: c = b.surf((0, H + y, .5), (0, 0, -1)); s.on(tube(rounded([(-.024, -.019, 0), (.024, -.019, 0), (.024, .019, 0), (-.024, .019, 0), (-.024, -.019, 0)][:4], .008, 3, True), .0038, buckle, 8, True, kind=K_METAL, ro=.25, me=1).at(0, H + y, c[2] + .016), B_BODY); s.on(box((0, H + y, c[2] + .015), (.003, .003, .004), buckle, .001, kind=K_METAL, ro=.25, me=1).moved(np.diag([5., 1, 1]), (0, 0, 0)), B_BODY)
    def shoes(s, kind='loafer', col=0x4a2814, sole=0x2a1a10):
        for i in (0, 1):
            f = s.J(B_FTR + 3 * i); q = Sculpt(.0045); q.col(col); plat = .016 if kind == 'platform' else 0; x = 1 if i else -1
            q.ell((0, .002, -.022), (.036, .046, .045), k=.02); q.ell((0, -.022, .030), (.038, .030, .070), k=.035); q.ell((x * -.003, -.026, .082), (.042, .026 if kind != 'boot' else .032, .046), k=.03); q.cone((0, .00, -.012), (0, .06, -.016), .036, .034, k=.02)
            q.fn(lambda x, y, z, d: np.maximum(-.046 + plat - y - d, 0)); q.fn(lambda x, y, z, d: np.maximum(y - .045 - d, 0)); s.on(q.mesh(900, K_LEATHER if kind != 'sneaker' else K_CLOTH, .30 if kind != 'sneaker' else .8).moved(np.eye(3), f), B_FTR + 3 * i)
            out = [(x * -.003 + math.sin(a) * (.046 if math.cos(a) > 0 else .038) * (1 - .10 * (math.cos(a) < -.3)), math.cos(a) * (.128 - .028 if math.cos(a) > 0 else .072) + .030) for a in [k * 2 * math.pi / 28 for k in range(28)]]; h = .011 + plat; s.on(slab(out, h, sole, .003).moved(np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0.]]), f + V(0, -.057 + .011 / 2 + (h - .011) / 2 + .003 + .002, 0)), B_FTR + 3 * i)
            if kind == 'loafer': s.on(tube(curve([(-.036, -.018, .045), (-.022, .006, .042), (0, .012, .040), (.022, .006, .042), (.036, -.018, .045)], 4), .006, sole, 6, flat=.5, side=(0, .3, 1), kind=K_LEATHER, ro=.35).moved(np.eye(3), f), B_FTR + 3 * i)
            if kind == 'sneaker': [s.on(tube([(-.016, .012 - .012 * k, .024 + .016 * k), (.016, .012 - .012 * k, .024 + .016 * k)], .0030, 0xf4efe2, 6).moved(np.eye(3), f), B_FTR + 3 * i) for k in range(3)]

    # ---- clothes on top
    def patch(s, base, mask, lo, hi, off=.004, t=.006, col=WHITE, slot=S_TOP, faces=900, kind=K_CLOTH, pat=0, res=.003, ro=.9, rd=.004, bone=B_BODY, soft=False, uv=True, em=None):
        q = Sculpt(res); q.col(col); q.layer(base, off, t, mask, lo, hi, rd=rd); p = q.mesh(faces, kind, ro); p.M[:, 3] = pat if em is None else em; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .15 if uv else p.P[:, 0]; p.UV[:, 1] = p.P[:, 1]; return s.on(p, bone, slot)
    def collar(s, wide=.085, long=.085, col=WHITE, slot=S_TOP, pat=0, stand=.034, off=.005, open=.022, kind=K_CLOTH, ro=.85):
        """a big pointed seventies collar: a band standing round the neck and two leaves folded over it"""
        H = s.H; b = s.base; y = H + .420; prof = lathe([(.059, 0), (.0655, .002), (.063, stand * .7), (.060, stand), (.056, stand * .9), (.054, .002)], col, n=30, kind=kind, ro=ro, arc=(.42, 2 * math.pi - .42)).moved(rotx(.16), (0, y - .012, -.003)); prof.M[:, 3] = pat; s.on(prof, B_BODY, slot)
        for x in (-1, 1):   # each leaf is a strip that follows the neck and drops to a point in front
            n = 14; bm = bmesh.new(); top, bot = [], []
            for k in range(n + 1):
                t = k / n; a = x * mix(.36, math.pi, t); r0 = .0640; d = mix(long, .040, sstep(0, .55, t)); lean = mix(1.05, .55, sstep(0, .6, t)); p0 = V(math.sin(a) * r0, 0, math.cos(a) * r0 * .98 - .003); p0[1] = y + stand * .82 - (p0[2]) * .16; dr = nrm(V(math.sin(a) * lean + x * .75 * (1 - sstep(0, .35, t)), -1.05, math.cos(a) * lean * .55)); mid = p0 + dr * d * .45 + V(math.sin(a), .3, math.cos(a)) * .008; e = p0 + dr * d
                for q in (mid, e):
                    for _ in range(4): dd = float(b.at(np.array([q]))[0]); g = b.grad(np.array([q]))[0]; q += g * max(0, off + .002 - dd) if q is mid else g * (off - dd)
                top.append([p0, mid, e])
            vs = [[bm.verts.new(p) for p in r] for r in top]
            for r, q in zip(vs, vs[1:]):
                for j in (0, 1): bm.faces.new((r[j], q[j], q[j + 1], r[j + 1]) if x < 0 else (r[j], r[j + 1], q[j + 1], q[j]))
            bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=1, use_grid_fill=True, smooth=1.0); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); f0 = bm.faces[:]; q = bmesh.ops.solidify(bm, geom=f0, thickness=.0042); p = frombm(bm, col, kind, ro, sharp=50, bevel=.0012, seg=1); p.M[:, 3] = pat; p.UV[:, 0] = p.P[:, 0]; p.UV[:, 1] = p.P[:, 1]; s.on(p, B_BODY, slot)
    def buttons(s, ys, col=0xf0e6d0, x=0., r=.0055, base=None, off=.004, bone=B_BODY):
        b = base or s.base
        for y in ys: c = b.surf((x, s.H + y, .5), (0, 0, -1)); g = b.grad(np.array([c]))[0]; R = frame(V(0, 1, 0), g); R = np.stack([R[:, 0], np.cross(g, R[:, 0]), g], 1); s.on(lathe([(0, .0028), (r * .55, .0024), (r * .75, .0034), (r, .0022), (r, 0), (0, 0)], col, 12, ro=.3).moved(R @ rotx(math.pi / 2), c + g * off), bone)
    def placket(s, y0, y1, w=.013, col=WHITE, slot=S_TOP, pat=0): s.patch(s.base, front(lambda x, y, z: np.maximum(np.abs(x) - w, np.maximum(s.H + y0 - y, y - s.H - y1))), (-.03, s.H + y0, .02), (.03, s.H + y1, .46), off=.0022, t=.0036, col=col, slot=slot, faces=500, pat=pat, rd=.002, res=.0028)
    def pocket(s, x=.075, y=.27, w=.030, h=.032, flap=True, col=WHITE, slot=S_TOP, pat=0, kind=K_CLOTH):
        H = s.H; sh = poly([(x - w, H + y + h), (x + w, H + y + h), (x + w, H + y - h * .7), (x, H + y - h), (x - w, H + y - h * .7)]); s.patch(s.base, front(sh), (x - w, H + y - h, 0), (x + w, H + y + h, .3), off=.0028, t=.0045, col=col, slot=slot, faces=420, pat=pat, rd=.0025, res=.0028, kind=kind)
        if flap: s.patch(s.base, front(poly([(x - w - .002, H + y + h + .004), (x + w + .002, H + y + h + .004), (x + w + .002, H + y + h * .45), (x, H + y + h * .2), (x - w - .002, H + y + h * .45)])), (x - w, H + y, 0), (x + w, H + y + h, .3), off=.0068, t=.0045, col=col, slot=slot, faces=360, pat=pat, rd=.0025, res=.0028, kind=kind); s.buttons([y + h * .42], x=x, off=.0085, r=.0045)
    def tie(s, col=0x8a2a1a, pat=P_STRIPE, w=.036):
        H = s.H; sh = poly([(-.011, H + .385), (.011, H + .385), (w, H + .10), (0, H + .055), (-w, H + .10)]); s.patch(s.base, front(sh), (-w, H + .05, 0), (w, H + .39, .46), off=.0075, t=.007, col=col, slot=0, faces=700, pat=pat, rd=.004, uv=False); c = s.base.surf((0, H + .395, .4), (0, 0, -1)); q = Sculpt(.003); q.col(col); q.cone((-.011, H + .408, c[2] + .010), (.011, H + .408, c[2] + .010), .013, .013, k=.004); q.cone((0, H + .408, c[2] + .010), (0, H + .386, c[2] + .012), .017, .009, k=.006); p = q.mesh(260, K_CLOTH, .8); p.M[:, 3] = 0; s.on(p, B_BODY)
    def vest(s, col=0x6a2a1a, off=.007, bottom=-.045, v=.17, arm=.150, pat=0, kind=K_CLOTH, buttons=4, bcol=0xd8b060, t=.009, faces=3600, back=None, open=0.):
        """a waistcoat, or with open > 0 one that hangs open"""
        H = s.H; T = s.tor
        def m(x, y, z):
            ax = np.abs(x); f = y - (H + .405) - ax * .10; f = np.maximum(f, (H + bottom) - y - np.where(z > 0, np.maximum(0, .035 - np.abs(ax - .035)) * .9, 0)); hole = np.sqrt(((ax - (arm + .064)) / .064) ** 2 + ((y - (H + .325)) / .112) ** 2) * .064 - .064; f = np.maximum(f, -hole); vv = (ax - open - np.maximum(0, (y - (H + .405 - v)) * (.066 / v))) * .9; f = np.where(z > .0, np.maximum(f, np.where(z > .0, -vv - (.0 if open else -.0012), -1)), np.maximum(f, y - (H + .425) + ax * .1)); return f
        s.patch(s.tor, lambda x, y, z: np.maximum(m(x, y, z), np.abs(x) - .196), (-.21, H + bottom - .04, -.22), (.21, H + .43, .30), off=off + .001, t=t, col=col, slot=0, faces=faces, pat=pat, kind=kind, res=.0042, rd=.006)
        if buttons: s.buttons([mix(bottom + .035, .405 - v - .012, k / (buttons - 1)) for k in range(buttons)], bcol, x=.010, off=off + .004, r=.0062)
    def jacket(s, col=0x5a4632, kind=K_CLOTH, pat=0, off=.012, lapel=.060, faces=5200, slot=0, patches=None, lcol=None, buttons=2, r=(.070, .062, .058, .050), v=.24):
        """a suit jacket over the shirt: body, sleeves, lapels, pockets"""
        s2 = s.base; H = s.H; T = s.torso(off); A = s.sleeves(r, .97); q = Sculpt(.0062); q.col(col); W = Sculpt(.0062); W.ops = list(T.ops); W.lo, W.hi = T.lo.copy(), T.hi.copy()
        for a in A: W.ops += [(f, l, h, .035, op, c, so) for f, l, h, k, op, c, so in a.ops]; W.lo = np.minimum(W.lo, a.lo); W.hi = np.maximum(W.hi, a.hi)
        W.fn(s.folds(.0045, 4)); ends = [(s.arm(i)[1] + (s.arm(i)[2] - s.arm(i)[1]) * .90, nrm(s.arm(i)[2] - s.arm(i)[1])) for i in (0, 1)]
        def m(x, y, z):
            ax = np.abs(x); f = np.maximum(y - (H + .425) + z * .2, (H - .055) - y - np.where(ax < .24, 0, 9)); vv = ax - np.maximum(.0, (y - (H + .405 - v)) * (.070 / v)) + np.where(y < H + .405 - v, -.0012 + np.maximum(0, H + .02 - y) * -.35, 0); f = np.maximum(f, np.where((z > 0) & (ax < .13), -vv * .9, -1))
            for e, u in ends: f = np.maximum(f, np.where((x - e[0]) ** 2 + (y - e[1]) ** 2 + (z - e[2]) ** 2 < .02, (x - e[0]) * u[0] + (y - e[1]) * u[1] + (z - e[2]) * u[2], -1))
            return f
        def solid(x, y, z): a = W._run(x, y, z); b2 = np.broadcast_to(m(x, y, z), a.shape); h = np.maximum(.007 - np.abs(a - b2), 0) / .007; return np.maximum(a, b2) + h * h * .00175
        q._add(solid, W.lo - .01, W.hi + .01, 0, '+'); p = q.mesh(faces, kind, .9); p.M[:, 3] = pat; s.rig_sleeves(p, T, A); p.S[:] = slot; s.fixuv(p); s.add(p); s.shirtbase = s2; s.base = W; lc = lcol or col; ls = slot if lcol is None else 0
        for x in (-1, 1) if lapel else ():
            a = [(.052, .412), (.072, .418), (.052 + lapel, .335), (.030 + lapel, .318), (.030 + lapel * .92, .298), (.004, .405 - v - .004), (-.002, .405 - v + .01)]; s.patch(W, front(poly([(x * c, H + d) for c, d in a], .001)), (-.14, H + .1, 0), (.14, H + .43, .3), off=.0065, t=.0058, col=lc, slot=ls, faces=750, pat=pat, kind=kind, rd=.003, uv=False)
            s.patch(W, front(poly([(x * .070, H + .075), (x * .135, H + .070), (x * .135, H + .048), (x * .070, H + .052)], .002)), (-.2, H + .03, 0), (.2, H + .09, .3), off=.0055, t=.005, col=col, slot=slot, faces=260, pat=pat, kind=kind, rd=.003)
        if lapel: s.patch(W, lambda x, y, z: np.maximum(np.maximum(np.maximum(H + .372 - y, y - H - .425), z - .03), np.sqrt(x * x + (z + .012) ** 2) - .100), (-.12, H + .36, -.14), (.12, H + .44, .04), off=.0065, t=.007, col=lc, slot=ls, faces=600, pat=pat, kind=kind, rd=.004)
        if buttons: s.buttons([.405 - v - .02 - k * .065 for k in range(buttons)], 0x2a1c12, x=.012, off=.004, r=.0075, base=W)
        if patches:
            for i in (0, 1): S, E, Wr = s.arm(i); bk = nrm(E - (S + Wr) / 2); s.patch(W, lambda x, y, z, c=E + bk * .055: np.sqrt((x - c[0]) ** 2 + (y - c[1]) ** 2 + (z - c[2]) ** 2) - .042, E + bk * .055 - .06, E + bk * .055 + .06, off=.0055, t=.007, col=patches, slot=0, faces=700, kind=K_LEATHER, ro=.85, bone=B_UAR + 3 * i); s.rig_arm(s.parts[-1], i)
    def ribs(s, y=.44, col=WHITE, slot=S_TOP, h=.045, kind=K_KNIT, r=.063):
        """a turtleneck"""
        w = lambda a, rr, yy: 1 + .012 * math.cos(a * 34); p = lathe([(r - .010, -.012), (r + .004, -.010), (r + .006, .004), (r + .004, h * .5), (r + .006, h * .8), (r + .001, h), (r - .006, h + .001), (r - .010, h - .008)], col, 68, wob=w, kind=kind, ro=.95, sharp=60); s.on(p.moved(rotx(.10), (0, s.H + y - .012, -.002)), B_BODY, slot)

    # ---- the head
    def headshape(s, mood, k):
        """k: jaw width, chin, cheeks, nose (length, width, tip, hook), brow, ears, age; mood 0 grin, 1 gasp, 2 straight"""
        j, ch, ck, no, br, old, long = k.get('jaw', 1.), k.get('chin', 1.), k.get('cheek', 1.), k.get('nose', (1., 1., 1., 0.)), k.get('brow', 0.), k.get('old', 0.), k.get('long', 0.); q = Sculpt(.0032); q.col(SKIN); drop = -.024 if mood == 1 else -.004 if mood == 0 else 0.; L = -.012 * long
        q.cone((0, -.05, -.014), (0, .08, -.010), .056 if not s.fem else .050, .054 if not s.fem else .047, k=.03); q.ell((0, .238, -.014), (.111, .118, .124), k=.03); q.ell((0, .190, .026), (.098, .070, .080), k=.04)
        q.ell((0, .118 + L + drop * .7, .024), (.080 * j, .062, .070), k=.045); q.ell((0, .078 + L + drop, .066), (.034 * j * ch, .025 * ch, .028), k=.035)
        for x in (-1, 1): q.ell((x * .058, .158, .064), (.040 * ck, .036 * ck, .034), k=.035); q.ell((x * .044, .262, .092), (.036, .015 + .006 * br, .022 + .010 * br), k=.03); q.ell((x * .047, .220, .124), (.026, .020, .022), k=.030, op='-')
        # nose
        ln, wd, tp, hk = no; ny = .172 - .012 * (ln - 1); nz = .128 + .016 * (ln - 1); q.cone((0, .232, .100), (0, ny + .012 + .012 * hk, nz - .004 + .006 * hk), .0125 * wd, .0150 * wd, k=.016, flat=.95, side=(1, 0, 0)); red = (1, .86, .80); q.c = np.array(red); q.ell((0, ny, nz), (.0185 * tp, .0165 * tp, .0175 * tp), k=.014, soft=.03)
        for x in (-1, 1): q.ell((x * .0170 * wd * tp ** .5, ny - .003, nz - .012), (.0110 * wd, .0105, .0125), k=.009, soft=.02)
        q.c = np.array((.45, .25, .2)); [q.cut('ell', (x * .0095 * wd, ny - .0135, nz - .006), (.0045, .0050, .0062), k=.004, soft=.004) for x in (-1, 1)]; q.c = hexc(SKIN)
        # ears
        for x in (-1, 1):
            R = roty(x * .35) @ rotz(-x * .12); c = V(x * .112, .196, -.012); e = k.get('ear', 1.); q.ell(c, (.0105, .032 * e, .021 * e), k=.010, R=R); q.c = np.array((1, .82, .75)); q.cut('ell', c + V(x * .010, .003, .003), (.0080, .021 * e, .0120 * e), k=.008, R=R, soft=.01); q.c = hexc(SKIN); q.ell(c + V(x * .006, -.002, .009), (.005, .007, .005), k=.006); q.ell(c + V(x * .001, -.026 * e, .004), (.007, .010, .009), k=.008)
        # eyes: lids swell over the eyeball, then an almond is cut out; the ball sits behind it
        ex, ey, ez = s.eye; op = k.get('eye', 1.) * (1.16 if mood == 1 else .90 if mood == 0 else 1.); tilt = k.get('tilt', .0)
        for x in (-1, 1):
            q.ell((x * ex, ey, ez), .0325, k=.012); a, u, d = .0262, .0165 * op, .0125 * op * (.75 if mood == 0 else 1)
            def al(X, Y, Z, x=x): px = (X - x * ex) * x; py = Y - ey - px * tilt; b = np.where(py > 0, u, d); k0 = np.sqrt((px / a) ** 2 + (py / b) ** 2); return k0 * (k0 - 1) / np.maximum(np.sqrt((px / a ** 2) ** 2 + (py / b ** 2) ** 2), 1e-3)
            q.c = np.array((1, .72, .66)); q._add(lambda X, Y, Z, al=al: np.maximum(al(X, Y, Z), .092 - Z), (x * ex - .03, ey - .022, .07), (x * ex + .03, ey + .022, .14), .0035, '-', .003); q.c = hexc(SKIN)   # the ball fills the hole; the lid slides inside the solid head
        # mouth
        lip = np.array(k.get('lips', (.90, .60, .55))); fz = lambda x, y: float(q.surf((x, y, .3), (0, 0, -1))[2]); my = .118 + L; full = k.get('full', 1.); mw = k.get('mouth', 1.)
        if mood == 2:
            up = [(x * mw, my + dy) for x, dy in ((-.030, -.002), (-.016, .004), (-.005, .0065), (0, .005), (.005, .0065), (.016, .004), (.030, -.002))]; z = [fz(*p) for p in up]; q.c = lip; q.chain([(p[0], p[1], a - .0045) for p, a in zip(up, z)], [.0030, .0062 * full, .0072 * full, .0068 * full, .0072 * full, .0062 * full, .0030], k=.006, soft=.004)
            lo = [(x * mw, my + dy) for x, dy in ((-.026, -.004), (-.013, -.0085), (0, -.0100), (.013, -.0085), (.026, -.004))]; z = [fz(*p) for p in lo]; q.chain([(p[0], p[1], a - .0050) for p, a in zip(lo, z)], [.0030, .0075 * full, .0088 * full, .0075 * full, .0030], k=.006, soft=.004)
            q.c = np.array((.42, .16, .14)); g = [(x * mw, my + dy) for x, dy in ((-.032, -.0032), (-.016, -.0012), (0, -.0022), (.016, -.0012), (.032, -.0032))]; q.chain([(p[0], p[1], fz(*p) + .0012) for p in g], [.0014, .0024, .0026, .0024, .0014], k=.0025, op='-', soft=.0022)
        elif mood == 0:   # a grin: the opening is a slice of melon, teeth behind it
            wm = .036 * mw; q.c = lip
            up = [(wm * t, my + .012 * t * t + .0045) for t in np.linspace(-1, 1, 9)]; lo = [(wm * t, my + .014 * t * t - .0165) for t in np.linspace(-1, 1, 9)]
            q.chain([(p[0], p[1] - .001, fz(*p) - .0045) for p in up], [.0030] + [.0058 * full] * 7 + [.0030], k=.006, soft=.004); q.chain([(p[0], p[1], fz(*p) - .0042) for p in lo], [.0030] + [.0068 * full] * 7 + [.0030], k=.006, soft=.004); q.c = np.array((.33, .08, .08))
            def gr(X, Y, Z): t = np.clip(X / wm, -1.3, 1.3); return np.maximum(np.maximum(Y - (my + .012 * t * t + .0015), (my + .0135 * t * t - .0120) - Y) * .85, np.maximum(np.abs(X) - wm * .98, .062 - Z))
            q._add(gr, (-wm, my - .02, .05), (wm, my + .02, .15), .003, '-', .003)
            for x in (-1, 1): q.c = np.array((1, .85, .80)); q.ell((x * .060, .150, .070), (.026, .022, .024), k=.02, soft=.03)
        else:
            c = V(0, my - .016, 0); cz = fz(0, my + .004); q.c = lip; pts = [(math.sin(a) * .0190 * mw, c[1] + math.cos(a) * .0240) for a in np.linspace(0, 2 * math.pi, 17)]; q.chain([(p[0], p[1], fz(*p) - .0035) for p in pts], .0062 * full, k=.006, soft=.004); q.c = np.array((.30, .06, .07)); q._add(lambda X, Y, Z: np.maximum((np.sqrt((X / (.0172 * mw)) ** 2 + ((Y - c[1]) / .0215) ** 2) - 1) * .017, .058 - Z), (-.03, c[1] - .03, .04), (.03, c[1] + .03, .15), .004, '-', .003)
        if old:
            q.fn(lambda x, y, z, d: old * .0016 * np.maximum(0, np.sin((y - .29 + .06 * (np.abs(x) - .02) ** 2 / .01) * 330)) * np.exp(-((y - .300) / .022) ** 2) * (z > .05) * (np.abs(x) < .075)); [q.chain([(x * .026, .165, .110), (x * .042, .135, .098), (x * .046, .108, .088)], [.0020, .0040, .0020], k=.008, op='-') for x in (-1, 1)]
        return q
    def head(s, lash=0, iris=0x5a3a1c, browt=1., browc=None, **k):
        s.hk = k; ex, ey, ez = s.eye; s.T[B_EYR] = (np.eye(3), s.hp + V(-ex, ey, ez)); s.T[B_EYL] = (np.eye(3), s.hp + V(ex, ey, ez)); s.T[B_LIR], s.T[B_LIL] = s.T[B_EYR], s.T[B_EYL]; my = .118 - .012 * k.get('long', 0)
        for m in range(3):
            q = s.headshape(m, k); p = q.mesh(8000, K_SKIN, .50, keep=lambda P: np.maximum(np.exp(-((P[:, 0] / .042) ** 2 + ((P[:, 1] - my) / .032) ** 2) ** 2), np.exp(-(((np.abs(P[:, 0]) - ex) / .034) ** 2 + ((P[:, 1] - ey) / .024) ** 2) ** 2)) * (P[:, 2] > .04)); x, y, z = p.P.T; skin = p.C.min(1) > .8  # rosy where the blood is
            b = np.exp(-(((np.abs(x) - .064) / .026) ** 2 + ((y - .158) / .024) ** 2)) * (z > .02) * k.get('blush', .5); p.C[:, 1] *= 1 - .20 * b; p.C[:, 2] *= 1 - .26 * b
            if k.get('beard'): bm = sstep(.165, .135, y + np.abs(x) * .10) * sstep(-.03, .02, z) * sstep(.02, .06, y) * k['beard'] * skin; p.C *= 1 - bm[:, None] * np.array([.42, .36, .30])
            if k.get('shadow'): f = np.exp(-(((np.abs(x) - ex) / .026) ** 2 + ((y - ey - .018) / .012) ** 2)) * (z > .06); f = f[:, None] * k.get('sha', .8); p.C = p.C * (1 - f) + np.array(hexc(k['shadow'])) * f
            H = [p.moved(np.eye(3), s.hp).slot(S_SKIN)]; s.hsc = q; s.hscs = (s.hscs if m else []) + [q]
            if k.get('freckles'):
                rn = np.random.RandomState(3)
                for _ in range(26): X = rn.randn() * .040; Y = .178 + rn.randn() * .009 - abs(X) * .05; c = q.surf((X, Y, .3), (0, 0, -1)); g = q.grad(np.array([c]))[0]; g[1] *= .5; g = nrm(g); r = .0013 + .0010 * rn.rand(); H.append(lathe([(0, .0005), (r * .7, .0004), (r, 0)], (.80, .60, .48), 7, kind=K_SKIN, ro=.5).moved(frame(g, V(0, 0, 1) if abs(g[2]) < .9 else V(0, 1, 0)), s.hp + c).slot(S_SKIN))
            if m == 0:
                n = 9; wm = .034 * k.get('mouth', 1.); bm = bmesh.new(); r = []
                for i in range(n): t = -1 + 2 * i / (n - 1); X = wm * t; Z = float(q.surf((X, my + .02, .3), (0, 0, -1))[2]) - .0075 - .004 * t * t; r.append([bm.verts.new((X, my + .012 * t * t + .005, Z)), bm.verts.new((X, my + .0132 * t * t - .0062, Z - .0005))])
                for a, b2 in zip(r, r[1:]): bm.faces.new((a[1], b2[1], b2[0], a[0]))
                H.append(frombm(bm, 0xfff8ec, ro=.2).moved(np.eye(3), s.hp)); H.append(ball((0, my - .016, .078), (.020, .008, .022), 0xc85a55, 14, ro=.35).moved(np.eye(3), s.hp))
            if m == 1: H.append(ball((0, my - .032, .070), (.013, .008, .022), 0xc85a55, 14, ro=.35).moved(np.eye(3), s.hp)); cz = float(q.surf((0, my + .012, .3), (0, 0, -1))[2]); H.append(ball((0, my + .003, cz - .016), (.013, .0055, .009), 0xfff8ec, 14, ro=.2).moved(np.eye(3), s.hp))
            op = k.get('eye', 1.) * (1.16 if m == 1 else .90 if m == 0 else 1.)
            for x in (-1, 1):   # a soft rim all round the opening
                pts = []
                for t in np.linspace(0, 2 * math.pi, 30, False):
                    px, py = .0262 * math.cos(t), (.0165 if math.sin(t) > 0 else .0125 * (.75 if m == 0 else 1)) * op * math.sin(t); at = lambda f: (x * (ex + px * f), ey + py * f + px * f * k.get('tilt', 0)); X, Y = at(1.04); pts.append((X, Y, float(q.surf(at(1.14) + (.3,), (0, 0, -1))[2]) - .0006))
                H.append(tube(pts, .0021, (1, .82, .75), 7, True, kind=K_SKIN, ro=.5).moved(np.eye(3), s.hp).slot(S_SKIN))
            if lash:   # a dark line along the upper lid, with a flick
                op = k.get('eye', 1.) * (1.16 if m == 1 else .90 if m == 0 else 1.)
                for x in (-1, 1):
                    pts = []
                    for t in np.linspace(-1, 1.10, 11): px = .0262 * t; py = .0165 * op * max(0, 1 - min(1, abs(t)) ** 2) ** .5 + px * k.get('tilt', 0) + (.004 * lash if t > 1 else 0); X, Y = x * (ex + px), ey + py + .0006; Z = float(q.surf((X, Y + .0012, .3), (0, 0, -1))[2]); pts.append((X, Y, Z + .0010))
                    H.append(tube(pts, [.0010, .0017, .0021, .0023, .0024, .0025, .0026, .0028, .0028, .0024, .0008], 0x1a0f0c, 6, ro=.5).moved(np.eye(3), s.hp))
            [h.bone(B_HEAD) for h in H]; s.heads[m] += H
        for i, x in ((0, -1), (1, 1)):   # eyeball, iris, pupil, a spark of light; and the lid that drops behind the almond
            c = s.hp + V(x * ex, ey, ez); R = .0290; p = ball((0, 0, 0), R, 0xfbf7ef, 26, kind=K_EYE, ro=.10).moved(rotx(math.pi / 2), (0, 0, 0)); z = p.P[:, 2] / R; s.on(p.moved(np.eye(3), c), B_EYR + i)
            def disc(r, col, h, n=24, **kw): zz = lambda q: math.sqrt(max(0, R * R - q * q)) + h; return lathe([(0, zz(0)), (r * .35, zz(r * .35)), (r * .7, zz(r * .7)), (r * .95, zz(r * .95)), (r, zz(r) - .0006)], col, n, **kw).moved(rotx(math.pi / 2), c)
            s.on(disc(.0142, cmul(iris, .45), .0004, kind=K_EYE, ro=.1), B_EYR + i); s.on(disc(.0128, iris, .0008, kind=K_EYE, ro=.1), B_EYR + i); s.on(disc(.0072, 0x0c0806, .0012, kind=K_EYE, ro=.1), B_EYR + i); s.on(ball(V(-.0048, .0055, math.sqrt(R * R - .0073 ** 2) + .0008), (.0030, .0030, .0007), 0xffffff, 10, kind=K_GLOW).moved(np.eye(3), c), B_EYR + i)
            l = lathe([(math.sin(a) * .0310, math.cos(a) * .0310) for a in np.linspace(0.001, math.pi / 2, 11)], 0xe8bcae if not k.get('shadow') else k['shadow'], 24, kind=K_SKIN, ro=.5, sharp=180); s.on(l.moved(np.eye(3), c), B_LIR + i, S_SKIN); s.on(tube([(math.sin(a) * .0311, 0, math.cos(a) * .0311) for a in np.linspace(-1.35, 1.35, 15)], .0014 if lash else .0010, 0x1a0f0c, 6).moved(np.eye(3), c), B_LIR + i)
            by, bz = ey + .046, 0.; pts = []; bw = k.get('bw', 1.)
            for t, dy in ((-1, -.004), (-.5, .002), (0, .0050), (.5, .0045), (1, -.003)): X = x * (ex + .002 + .027 * bw * t); Y = by + dy; pts.append(V(X, Y, float(s.hsc.surf((X, Y, .3), (0, 0, -1))[2]) + .001))
            s.T[B_BRR + i] = (np.eye(3), s.hp + pts[2]); q = Sculpt(.0026); q.col(browc if browc is not None else HAIR); rr = [.0044, .0060, .0060, .0050, .0024]; q.res = .0019; q.chain([p + V(0, 0, .0005) for p in curve(pts, 3)], list(np.interp(np.linspace(0, 1, 13), np.linspace(0, 1, 5), [a * browt for a in rr])), k=.004, flat=.75, side=(0, 0, 1)); q.fn(lambda X, Y, Z, d: .0003 * np.sin(X * x * 1000 + Y * 900)); s.on(q.mesh(700, K_HAIR, .8).moved(np.eye(3), s.hp), B_BRR + i, S_HAIR if browc is None else 0)

    # ---- hair. Everything is in head space.
    def scalp(s, off=.010, line=None, k=.0):
        """the skull grown by off, open at the face"""
        return Sculpt(.0045).ell((0, .238, -.014), (.111 + off, .118 + off, .124 + off), k=.02)
    def hairmesh(s, q, faces, streak=.25, ro=.6, seed=0, slot=S_HAIR, kind=K_HAIR): p = q.mesh(faces, kind, ro); n = noise(p.P[:, 0] * 90, p.P[:, 1] * 22, p.P[:, 2] * 90, seed); p.C *= (1 - streak + 2 * streak * n)[:, None]; p.UV[:, 0] = np.arctan2(p.P[:, 0], p.P[:, 2]) * .12; p.UV[:, 1] = p.P[:, 1]; return s.on(p.moved(np.eye(3), s.hp), B_HEAD, slot)
    def skullpt(s, a, e, off=0.): return V(0, .238, -.014) + V(math.sin(a) * math.cos(e) * (.111 + off), math.sin(e) * (.118 + off), math.cos(a) * math.cos(e) * (.124 + off))
    def lock(s, q, pts, r, flat=.55, k=.005, sub=5):
        c = curve(pts, sub); n = len(c); t = np.linspace(0, 1, n); rr = r * np.clip(np.minimum(.45 + t * 4, 1) * (1 - t ** 3.2 * .86), .1, 1); o = V(0, .22, -.014)
        for i in range(n - 1): m = (c[i] + c[i + 1]) / 2; q.cone(c[i], c[i + 1], rr[i], rr[i + 1], k=k, flat=flat, side=m - o)
    def grooves(s, amp=.0022, n=46, sway=1.): return lambda x, y, z, d: amp * np.sin(np.arctan2(x, z + .014) * n + sway * 6 * noise(x * 14, y * 9, z * 14, 2)) * np.where(np.abs(d) < .02, 1, 0)


def cmul(c, f): return int((c >> 16 & 255) * f) << 16 | int((c >> 8 & 255) * f) << 8 | int((c & 255) * f)


# ------------------------------------------------------------------ hands, shared by everybody: fingers +y, palm +z, thumb +x
def hand(kind, faces=2200):
    q = Sculpt(.0026); q.col(SKIN); q.cone((0, -.030, 0), (0, .010, 0), .0262, .0265, k=.02, flat=.86, side=(0, 0, 1)); q.ell((0, .046, -.001), (.0385, .044, .0175), k=.02); q.ell((.022, .030, .009), (.017, .027, .013), k=.015); q.ell((-.024, .040, .007), (.013, .030, .011), k=.015)
    L = [.050, .060, .065, .058]; tips = []
    for i in range(4):
        x = -.0295 + i * .0197; L0 = L[i]; b = V(x, .080 + (.004 if i in (1, 2) else 0), -.001); sp = (i - 1.7) * .055; r0, r1 = .0108, .0088
        if kind == 'fork': a0, a1, a2 = 1.25, 1.35, .75
        elif kind == 'flat': a0, a1, a2 = .10, .10, .08
        elif kind == 'rod': a0, a1, a2 = .95, 1.15, .80
        elif kind == 'cup': a0, a1, a2 = .42, .55, .45; sp *= 1.7; d = V(math.sin(sp), 1, 0)
        else: a0, a1, a2 = .42 + .06 * (3 - i), .52 + .05 * (3 - i), .32
        d = V(math.sin(sp), 1, 0); p = [b]; a = 0
        for l, da in ((L0 * .46, a0), (L0 * .32, a1), (L0 * .26, a2)): a += da; p.append(p[-1] + l * V(d[0] * math.cos(a), math.cos(a), math.sin(a)))
        q.cone(b - V(0, .018, 0), b, .0100, r0, k=.010); q.cone(p[0], p[1], r0 + .0006, r0 - .0004, k=.0035); q.cone(p[1], p[2], r0 - .0002, r1 + .0004, k=.0035); q.cone(p[2], p[3], r1 + .0003, r1 - .0008, k=.0035); q.ell(b + V(0, 0, -.0065), (.0085, .009, .006), k=.008); n = nrm(p[3] - p[2]); up = nrm(np.cross(V(1, 0, 0), n)); tips.append((p[3], n, -nrm(V(0, -n[2], n[1])) if False else nrm(V(0, n[2], -n[1])), r1))
    t = {'fork': [(.026, .022, .006), (.044, .046, .018), (.046, .066, .032), (.034, .078, .040)], 'flat': [(.024, .018, .004), (.046, .036, .008), (.060, .056, .010), (.068, .076, .010)], 'rod': [(.026, .022, .006), (.046, .042, .022), (.044, .058, .044), (.028, .070, .058)], 'cup': [(.026, .018, .006), (.052, .030, .022), (.062, .046, .044), (.056, .058, .066)]}.get(kind, [(.024, .018, .006), (.044, .038, .018), (.052, .060, .028), (.053, .080, .034)]); t = [np.array(p) for p in t]; q.cone(t[0], t[1], .0155, .0128, k=.012); q.cone(t[1], t[2], .0125, .0112, k=.004); q.cone(t[2], t[3], .0112, .0092, k=.004); n = nrm(t[3] - t[2]); out = nrm(np.cross(n, V(0, 0, 1)) + V(.3, 0, -.45)); tips.append((t[3], n, nrm(out - n * (out @ n)), .0098))
    p = q.mesh(faces, K_SKIN, .52); P = [p]
    for c, n, o, r in tips: R = np.stack([np.cross(n, o), n, o], 1); P.append(ball((0, 0, 0), (.0062, .0078, .0030), (1, .94, .91), 10, ro=.28).moved(R, c + o * (r - .0022) + n * .0010))
    kn = p.P; f = np.exp(-((kn[:, 1] - .084) / .012) ** 2) * (kn[:, 2] < -.004); p.C[:, 1] *= 1 - .10 * f; p.C[:, 2] *= 1 - .13 * f; o = join(P); o.S[:] = S_SKIN; return o


def fork():
    a = tube(rounded([(-.060, .066, .030), (-.01, .066, .026), (.06, .066, .024), (.10, .066, .028), (.122, .066, .026)], .02, 4), [.0050, .0046, .0032, .0028, .0030, .0052], 0xe6e2da, 8, flat=.55, side=(0, 0, 1), kind=K_METAL, ro=.18, me=1); b = box((.130, .066, .026), (.011, .0018, .0115), 0xe6e2da, .0012, kind=K_METAL, ro=.18, me=1); return join([a, b] + [tube([(.138, .066, .0165 + k * .0063), (.156, .0645, .0165 + k * .0063), (.174, .0615, .0165 + k * .0063)], [.0019, .0018, .0009], 0xe6e2da, 6, kind=K_METAL, ro=.18, me=1) for k in range(4)])
