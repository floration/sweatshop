# A proper skull, sculpted as a distance field (bone added and carved away as soft solids) and then
# turned into a mesh. x right, y up, z toward the viewer; the head runs from -1 (chin) to 1 (crown).
# parts(bold) gives {'head', 'jaw', 'upper', 'lower'}: (points, quads). The jaw parts hang on their own
# so the mouth can open. bold = bigger holes and fewer teeth, for skulls only a few pixels high.
import os, hashlib
import numpy as np

JOINT = (0, -.14, -.08)          # what the jaw turns around

class Clay:
    def __init__(s, h, room=((-.86, .86), (-1.12, 1.1), (-1.3, 1.02))):
        ax = [np.arange(a, b, h, np.float32) for a, b in room]
        s.h, s.o = h, np.array([a[0] for a in ax]); s.X, s.Y, s.Z = np.meshgrid(*ax, indexing='ij', sparse=True); s.A = np.abs(s.X)
    def ell(s, c, r, both=True, roll=0):
        x, y, z = (s.A if both else s.X) - c[0], s.Y - c[1], s.Z - c[2]
        if roll: x, y = x * np.cos(roll) + y * np.sin(roll), y * np.cos(roll) - x * np.sin(roll)
        a = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2); b = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2)
        return a * (a - 1) / np.maximum(b, 1e-5)
    def limb(s, p, q, r0, r1=None):
        p, q = np.array(p, np.float32), np.array(q, np.float32); d = q - p; x, y, z = s.A - p[0], s.Y - p[1], s.Z - p[2]
        t = np.clip((x * d[0] + y * d[1] + z * d[2]) / (d @ d), 0, 1)
        return np.sqrt((x - t * d[0]) ** 2 + (y - t * d[1]) ** 2 + (z - t * d[2]) ** 2) - (r0 + ((r0 if r1 is None else r1) - r0) * t)

def add(a, b, k=.06): h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k / 4
def cut(a, b, k=.03): return -add(-a, b, k)

def nets(d, o, h):               # surface nets: one point per cell the surface runs through
    d = d.astype(np.float32); s = d < 0; n = np.array(d.shape) - 1
    tot = np.zeros((*n, 3), np.float32); cnt = np.zeros(n, np.float32)
    corner = lambda a, i, j, k: a[i:n[0] + i, j:n[1] + j, k:n[2] + k]
    for ax in range(3):
        for u in (0, 1):
            for v in (0, 1):
                p = [u, v]; p.insert(ax, 0); q = [u, v]; q.insert(ax, 1)
                a, b = corner(d, *p), corner(d, *q); hit = corner(s, *p) != corner(s, *q)
                t = np.where(hit, a / np.where(hit, a - b, 1), 0); cnt += hit
                for c in range(3): tot[..., c] += hit * (t if c == ax else p[c])
    on = cnt > 0; ids = np.full(n, -1); ids[on] = np.arange(on.sum())
    pts = (np.argwhere(on) + tot[on] / cnt[on][:, None]) * h + o
    quads = []
    for ax in range(3):
        a, b = [slice(1, -1)] * 3, [slice(1, -1)] * 3; a[ax], b[ax] = slice(0, -1), slice(1, None)
        w = np.argwhere(s[tuple(a)] != s[tuple(b)]) + [0 if i == ax else 1 for i in range(3)]
        u, v = [np.eye(3, dtype=int)[(ax + i) % 3] for i in (1, 2)]
        q = np.stack([ids[tuple((w - e).T)] for e in (u + v, v, 0 * u, u)], 1)
        inside = s[tuple(w.T)]; quads.append(np.where(inside[:, None], q, q[:, ::-1]))
    return pts, np.concatenate(quads)

def arch(widths, rx, rz, cz):     # teeth side by side along a horseshoe: (x, z, facing, width)
    t = np.linspace(0, np.pi / 2, 400); x, z = rx * np.sin(t), cz + rz * np.cos(t); run = np.r_[0, np.cumsum(np.hypot(np.diff(x), np.diff(z)))]
    out, at = [], 0
    for w in widths:
        i = np.searchsorted(run, at + w / 2); at += w
        if i < 399: out.append((x[i], z[i], np.arctan2(x[i] / rx ** 2, (z[i] - cz) / rz ** 2), w))
    return out
def teeth(row, y, tall, up, seed):
    P, F, r = [], [], np.random.default_rng(seed); U, V = 16, 12; n = 0
    for k, (x, z, face, w) in enumerate(row):
        for sx in (-1, 1):
            a, b = np.meshgrid(np.linspace(0, 2 * np.pi, U, False), np.linspace(-np.pi / 2, np.pi / 2, V)); sg = lambda v, e: np.sign(v) * np.abs(v) ** e
            if len(row) > 4 and (up, k, sx) in ((1, 4, 1), (-1, 3, -1)): continue           # long gone
            lift = .11 * (1 - np.cos(face)); h = tall * (1.12 if k == 2 else 1 - .05 * max(k - 2, 0)) * r.uniform(.93, 1.05)
            px, pz, py = sg(np.cos(b), .45) * sg(np.cos(a), .6), sg(np.cos(b), .45) * sg(np.sin(a), .8), sg(np.sin(b), .7)
            px = px * w * .49 * (1 - .2 * py * up) * (1 if k != 2 else 1 + .3 * py * up); pz = pz * .055; c, s = np.cos(sx * face), np.sin(sx * face)      # narrow at the root, the canine at its tip
            P.append(np.stack([sx * x + px * c + pz * s, y + lift + up * (h - tall) * -.5 + py * h / 2 + r.uniform(-.006, .006), z - px * s + pz * c], -1).reshape(-1, 3))
            for i in range(V - 1):
                for j in range(U): q = (n + i * U + j, n + i * U + (j + 1) % U, n + (i + 1) * U + (j + 1) % U, n + (i + 1) * U + j); F.append(q[::-1])
            n += U * V
    return np.concatenate(P), np.array(F)

def sculpt(bold):
    c = Clay(.024 if bold else .011); g = 1.18 if bold else 1
    top = arch((.15, .14, .13, .12) if bold else (.1, .085, .09, .08, .08, .1, .1), .3, .37, .28)
    low = arch((.13, .13, .13, .12) if bold else (.075, .08, .085, .08, .08, .1, .1), .29, .34, .28)
    # ---- the head
    d = c.ell((0, .3, -.27), (.69, .67, .96), False)
    d = add(d, c.ell((0, .34, .12), (.56, .5, .55), False), .2)                                                     # forehead
    d = cut(d, c.ell((.9, -.02, .34), (.26, .42, .42)), .14)                                                        # temples
    d = add(d, c.limb((.09, .1, .67), (.4, .215, .6), .09, .08), .1); d = add(d, c.limb((.4, .215, .6), (.575, .04, .42), .08, .06), .07)   # brow, down the outside
    d = add(d, c.ell((0, -.2, .3), (.3, .36, .42), False), .1)                                                      # upper jaw
    d = add(d, c.ell((0, -.45, .29), (.33, .15, .37), False), .06)
    d = add(d, c.limb((.565, 0, .42), (.53, -.21, .44), .06, .09), .06); d = add(d, c.limb((.53, -.21, .44), (.25, -.29, .56), .09, .08), .1)   # cheekbone
    d = add(d, c.limb((.55, -.2, .38), (.605, -.16, .02), .065, .05), .07); d = add(d, c.limb((.605, -.16, .02), (.54, -.12, -.4), .05, .09), .1)   # and back to the ear
    d = add(d, c.limb((0, .1, .66), (0, -.07, .78), .075, .05), .07)                                                # nose bridge
    d = add(d, c.ell((.49, -.3, -.42), (.12, .2, .17)), .12)                                                        # behind the ear
    for x, z, a, w in top: d = add(d, c.limb((x, -.5, z - .03), (x * .95, -.36, z - .06), .036, .02), .035)         # roots
    d = cut(d, c.ell((.44, -.4, .5), (.1, .1, .2)), .08)                                                            # hollow under the cheek
    eye = c.ell((.285, -.01, .62), (.205 * g, .17 * g, .34), roll=.16); eye = add(eye, c.ell((.35, -.05, .62), (.12 * g, .12 * g, .3)), .05)     # tipped inward: angry
    eye = add(eye, c.ell((.25, -.01, .3), (.15 * g, .14 * g, .4)), .1)                                              # and deep
    d = cut(d, eye, .035)
    n = add(c.ell((.055 * g, -.3, .74), (.06 * g, .085 * g, .3)), c.ell((0, -.2, .74), (.055 * g, .13 * g, .28), False), .04)
    d = cut(d, n, .02)
    if not bold:
        X, Y, Z = c.X, c.Y, c.Z; wob = lambda t, s: .6 * np.sin(t * 19 + s) + .4 * np.sin(t * 41 + 2 * s)
        line = lambda e, w, k: k * np.exp(-(e / w) ** 2)
        front = Z > .0
        d = d + line(X - .34 - .1 * wob(Y, 1) * (Y - .15) - .22 * (Y - .2), .02, .05) * front * np.clip((Y - .19) * 12, 0, 1) * np.clip((.78 - Y) * 6, 0, 1)      # broken from the socket up
        d = d + line(X - .43 + .55 * (Y - .47) - .03 * wob(Y, 3), .018, .038) * front * (Y > .47) * np.clip((.7 - Y) * 9, 0, 1)
        d = d + line(Z - .12 + .25 * c.A - .022 * wob(c.A + Y, 2), .016, .03) * (Y > .1)                             # the seam over the crown
        d = d + line(X + .5 - .05 * wob(Y, 5) - .3 * (Y + .1), .017, .026) * front * (Y > .25) * (Y < .55)
        d = d + .010 * np.sin(X * 9 + 1) * np.sin(Y * 8 + 2) * np.sin(Z * 7)                                          # nobody is this even
    # ---- the jaw
    j = c.limb((0, -.82, .54), (.12, -.82, .52), .1, .1); j = add(j, c.limb((.12, -.82, .52), (.4, -.69, .16), .1, .095), .1); j = add(j, c.limb((.1, -.72, .5), (.4, -.6, .14), .06, .06), .1)
    j = add(j, c.limb((.4, -.68, .16), (.47, -.55, -.04), .095, .08), .1); j = add(j, c.limb((.47, -.55, -.03), (.54, -.18, -.1), .08, .055), .1); j = add(j, c.limb((.45, -.52, .08), (.51, -.24, .1), .06, .03), .1)
    j = add(j, c.ell((0, -.74, .27), (.3, .12, .355), False), .06); j = add(j, c.ell((0, -.88, .58), (.17, .08, .08), False), .08)
    for x, z, a, w in low: j = add(j, c.limb((x, -.7, z - .02), (x * .97, -.8, z - .02), .032, .02), .035)
    j = cut(j, c.ell((0, -.74, .1), (.21, .5, .3), False), .05)                                                     # hollow inside
    out = {'head': nets(np.broadcast_to(d, (c.X.size, c.Y.size, c.Z.size)), c.o, c.h), 'jaw': nets(j, c.o, c.h)}
    out['upper'] = teeth(top, -.545, .16 if not bold else .18, 1, 3); out['lower'] = teeth(low, -.685, .13 if not bold else .14, -1, 4)
    return out

def vertebra():                   # seen from the front, one unit from this one to the next
    c = Clay(.025, ((-.95, .95), (-.75, .75), (-.55, .6))); y = np.abs(c.Y)
    d = -add(-(np.sqrt(c.X ** 2 + c.Z ** 2) - (.32 + .13 * (y / .38) ** 3)), -(y - .385), .05)                      # the drum, thin in the waist
    d = add(d, c.limb((.25, .16, -.14), (.6, -.06, -.1), .13, .085), .1); d = add(d, c.ell((.63, -.1, -.1), (.1, .15, .1), roll=.5), .06)     # the wings, hanging a little
    d = add(d, c.limb((.2, .05, -.25), (.26, .46, -.22), .08, .06), .05); d = add(d, c.limb((.2, 0, -.25), (.25, -.48, -.2), .08, .06), .05)      # what they hinge on
    return nets(cut(d, c.ell((.14, .02, .4), (.05, .07, .13)), .03), c.o, c.h)
def sacrum():                     # the fused end of a spine, wide at y = .5, its tip at y = -1
    c = Clay(.02, ((-.9, .9), (-1.2, .75), (-.5, .5))); w = .15 + .47 * np.clip((c.Y + 1) / 1.5, 0, 1)
    d = -add(-(c.A - w), -(np.abs(c.Y + .25) - .75), .12); d = -add(-d, -(np.abs(c.Z) - .22), .2)
    d = add(d, c.ell((0, .5, .02), (.3, .12, .26), False), .08)
    for y in (.22, -.08, -.36, -.6):
        x = .55 * (.15 + .47 * (y + 1) / 1.5); d = cut(d, c.ell((x, y, .24), (.07, .06, .2)), .04)                    # nerve holes in pairs
        d = d + .03 * np.exp(-((c.Y - y - .14) / .025) ** 2) * (c.A < x * 1.1) * (c.Z > 0)                             # and a seam above each
    return nets(d, c.o, c.h)

def kept(name, folder, make):     # sculpting takes a few seconds, so it is kept until this file changes
    me = os.path.join(folder, '%s_%s.npz' % (name, hashlib.md5(open(__file__, 'rb').read()).hexdigest()[:8]))
    if not os.path.exists(me):
        p = make(); np.savez(me, **{k + str(i): v[i] for k, v in p.items() for i in (0, 1)})
    f = np.load(me); return {k[:-1]: (f[k], f[k[:-1] + '1']) for k in f.files if k[-1] == '0'}
def parts(bold, folder): return kept('skull_%d' % bold, folder, lambda: sculpt(bold))
def bone(name, folder): return kept(name, folder, lambda: {'all': globals()[name]()})['all']
