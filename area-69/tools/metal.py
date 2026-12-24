# Skin metal without a renderer: a height map is built up from plates, wells, pipes and lamps, then lit in numpy with a mirrored
# sky, one key light with real shadows, dirt in the hollows and worn edges. A whole board takes seconds, so it is easy to redo.
import math, numpy as np

RAMP = np.array([(-1, .07, .06, .06), (-.6, .17, .13, .11), (-.3, .13, .12, .12), (-.08, .27, .29, .30), (.08, .36, .39, .40), (.3, .50, .55, .58), (.52, .95, .98, 1.0), (.68, 1.25, 1.27, 1.25), (.8, .55, .62, .70), (1, .30, .36, .44)], np.float32)
def env(t): return np.stack([np.interp(t, RAMP[:, 0], RAMP[:, i]) for i in (1, 2, 3)], -1).astype(np.float32)
def dome(d, b): t = np.clip(-d / b, 0, 1); return np.sqrt(1 - (1 - t) ** 2)
def step(a, b, v): t = np.clip((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

class Metal:
    def __init__(s, w, h, S=3, seed=1, floor=(.03, .033, .036)):
        s.w, s.h, s.S = w, h, S; y, x = np.mgrid[0:h * S, 0:w * S].astype(np.float32); s.X, s.Y = (x + .5) / S, (y + .5) / S; sh = s.X.shape; s.r = np.random.default_rng(seed)
        s.H = np.zeros(sh, np.float32); s.C = np.zeros((*sh, 3), np.float32) + np.array(floor, np.float32); s.R = np.full(sh, .6, np.float32); s.M = np.full(sh, .4, np.float32); s.E = np.zeros((*sh, 3), np.float32); s.D = np.ones(sh, np.float32); s.noise()
    def blur(s, a, k):
        p = int(k * 3 * s.S) + 2; b = np.pad(a, p, mode='edge'); f = np.exp(-2 * (math.pi * k * s.S) ** 2 * (np.fft.fftfreq(b.shape[0])[:, None] ** 2 + np.fft.rfftfreq(b.shape[1])[None] ** 2)); return np.fft.irfft2(np.fft.rfft2(b) * f, b.shape)[p:-p, p:-p].astype(np.float32)
    def cloud(s, k): a = s.blur(s.r.standard_normal(s.H.shape).astype(np.float32), k); return a / a.std()
    def win(s, x0, y0, x1, y1, m=2): S = s.S; q = (slice(max(int((y0 - m) * S), 0), max(int((y1 + m) * S), 0)), slice(max(int((x0 - m) * S), 0), max(int((x1 + m) * S), 0))); return q, s.X[q], s.Y[q]
    @staticmethod
    def sdf(b, x, y, r=0, cut=0):      # r = round corners, cut = corners sawn off
        cx, cy, hw, hh = b[0] + b[2] / 2, b[1] + b[3] / 2, b[2] / 2, b[3] / 2; r = min(r, hw, hh); ax, ay = np.abs(x - cx), np.abs(y - cy); qx, qy = ax - hw + r, ay - hh + r; d = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r
        return np.maximum(d, (ax + ay - hw - hh + cut) * .7071) if cut else d
    def lay(s, q, h, col, rough=.4, metal=.9, e=None, soft=.5):
        w = np.clip((h - s.H[q]) / soft + .5, 0, 1); s.H[q] = np.maximum(s.H[q], np.where(w > 0, h, -99)); k = w[..., None]; s.C[q] = s.C[q] * (1 - k) + np.asarray(col, np.float32) * k; s.R[q] = s.R[q] * (1 - w) + rough * w; s.M[q] = s.M[q] * (1 - w) + metal * w; s.E[q] = s.E[q] * (1 - k) + (0 if e is None else np.asarray(e, np.float32) * k)
    def plate(s, b, z, up, bev, col, r=0, cut=0, rough=.4, metal=.9, seam=0):
        q, x, y = s.win(b[0], b[1], b[0] + b[2], b[1] + b[3]); d = s.sdf(b, x, y, r, cut); s.lay(q, np.where(d < 0, z + up * dome(d, bev), -99), col, rough, metal)
        if seam: g = np.exp(-((d + seam) / .55) ** 2); s.H[q] -= g * 1.1; s.C[q] *= (1 - .45 * g[..., None])
    def well(s, b, z, col, r=0, cut=0, lip=0, lipz=2, lipcol=(.5, .53, .53), rough=.25, metal=0., e=None, dirt=0.):      # a hole down to z, with a rim around it
        q, x, y = s.win(b[0] - lip, b[1] - lip, b[0] + b[2] + lip, b[1] + b[3] + lip); d = s.sdf(b, x, y, r, cut)
        if lip: top = np.max(s.H[q]); t = (d - lip / 2) / (lip / 2); s.lay(q, np.where(np.abs(t) < 1, top - .6 + lipz * np.sqrt(np.clip(1 - t * t, 0, 1)), -99), lipcol, .3, .95)
        k = np.clip(.5 - d * 2, 0, 1); s.H[q] = s.H[q] * (1 - k) + z * k; kk = k[..., None]; s.C[q] = s.C[q] * (1 - kk) + np.asarray(col, np.float32) * kk; s.R[q] = s.R[q] * (1 - k) + rough * k; s.M[q] = s.M[q] * (1 - k) + metal * k; s.D[q] = s.D[q] * (1 - k) + dirt * k; s.E[q] = s.E[q] * (1 - kk) + (0 if e is None else np.asarray(e, np.float32) * kk)
    def line(s, a, b, w=.6, deep=1.2, dark=.5):      # an engraved line
        q, x, y = s.win(min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1]), 3); l = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2 + 1e-9; t = np.clip(((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / l, 0, 1); g = np.exp(-(np.hypot(x - a[0] - t * (b[0] - a[0]), y - a[1] - t * (b[1] - a[1])) / w) ** 2); s.H[q] -= g * deep; s.C[q] *= 1 - dark * g[..., None]
    def path(s, pts, *a, **k): [s.line(p, q, *a, **k) for p, q in zip(pts[:-1], pts[1:])]
    def tube(s, pts, r, col, z=0, ribs=0, amp=.12, rough=.32, metal=.95, e=None, n=10, flat=1.):
        P = [np.array(p, float) for p in pts]; Q = []
        if len(P) == 2: Q = P
        else:
            P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]
            for a, b, c, d in zip(P[:-3], P[1:-2], P[2:-1], P[3:]):
                for t in np.arange(n) / n: Q.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
            Q.append(P[-2])
        Q = np.array(Q); q, x, y = s.win(Q[:, 0].min() - r, Q[:, 1].min() - r, Q[:, 0].max() + r, Q[:, 1].max() + r)
        if not x.size: return
        best = np.full(x.shape, 9e9, np.float32); at = np.zeros_like(best); L = 0
        for a, b in zip(Q[:-1], Q[1:]):
            u = b - a; l = float(np.hypot(*u)) + 1e-9; t = np.clip(((x - a[0]) * u[0] + (y - a[1]) * u[1]) / l ** 2, 0, 1); d = np.hypot(x - a[0] - t * u[0], y - a[1] - t * u[1]); k = d < best; best = np.where(k, d, best); at = np.where(k, L + t * l, at); L += l
        d = best / r
        if ribs: w = np.abs((at / ribs) % 1 - .5) * 2; d = d / (1 + amp * (1 - w ** 4) - amp * .5)
        ee = None if e is None else np.asarray(e, np.float32) * (np.clip(1 - d * d, 0, 1) ** .8)[..., None]; s.lay(q, np.where(d < 1, z + r * flat * np.sqrt(np.clip(1 - d * d, 0, 1)), -99), col, rough, metal, ee)
    def ball(s, x0, y0, r, col, z=0, rough=.3, metal=.95, e=None, flat=.8, ring=0):
        q, x, y = s.win(x0 - r - 2, y0 - r - 2, x0 + r + 2, y0 + r + 2); d = np.hypot(x - x0, y - y0)
        if ring: s.lay(q, np.where(d < r + ring, z - .3 + .8 * np.sqrt(np.clip(1 - ((d - r) / ring) ** 2, 0, 1)), -99), (.3, .32, .32), .4)
        s.lay(q, np.where(d < r, z + np.sqrt(np.maximum(r * r - d * d, 0)) * flat, -99), col, rough, metal, None if e is None else np.asarray(e, np.float32) * (1 - .45 * (d / r) ** 2)[..., None])
    def top(s, x, y): return float(s.H[min(int(y * s.S), s.H.shape[0] - 1), min(int(x * s.S), s.H.shape[1] - 1)])
    def screw(s, x, y, r=2.2, a=.6, col=(.45, .47, .46)):
        z = s.top(x, y); s.ball(x, y, r + .7, (.05, .05, .05), z - .8, .7, .2, flat=.1); s.ball(x, y, r, col, z - .2, .35, flat=.45); s.line((x - math.cos(a) * r * .7, y - math.sin(a) * r * .7), (x + math.cos(a) * r * .7, y + math.sin(a) * r * .7), .42, 1.2, .8)
    def led(s, x, y, r, c, on=1.): z = s.top(x, y); s.ball(x, y, r + .9, (.1, .1, .1), z - .4, .5, .8, flat=.3); s.ball(x, y, r, np.array(c) * .5 + .05, z, .15, 0, np.array(c) * on, .7)
    def vents(s, b, n, slant=0, up=False):
        for i in range(n):
            t = (i + .5) / n
            if up: y = b[1] + b[3] * t; s.tubecut((b[0], y), (b[0] + b[2], y), min(b[3] / n * .27, 1.5))
            else: x = b[0] + b[2] * t; s.tubecut((x + slant, b[1]), (x - slant, b[1] + b[3]), min(b[2] / n * .27, 1.5))
    def tubecut(s, a, b, w):
        q, x, y = s.win(min(a[0], b[0]) - w, min(a[1], b[1]) - w, max(a[0], b[0]) + w, max(a[1], b[1]) + w); l = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2 + 1e-9; t = np.clip(((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / l, 0, 1); d = np.hypot(x - a[0] - t * (b[0] - a[0]), y - a[1] - t * (b[1] - a[1])) - w; k = np.clip(.5 - d * 2, 0, 1); s.H[q] -= 5 * k; s.C[q] = s.C[q] * (1 - k[..., None]) + .012 * k[..., None]; s.M[q] *= 1 - k
    def paint(s, b, col, k=1., stripes=0, r=0, cut=0, alt=(.03, .03, .03), rough=.5):      # old paint, chipped; stripes = hazard tape
        q, x, y = s.win(b[0], b[1], b[0] + b[2], b[1] + b[3], 0); d = s.sdf(b, x, y, r, cut); m = np.clip(.5 - d * 2, 0, 1) * k; c = np.asarray(col, np.float32) * np.ones((*x.shape, 3), np.float32)
        if stripes: c = np.where((((x + y) / stripes) % 1 < .5)[..., None], c, np.asarray(alt, np.float32))
        m = (m * (s.N2[q] * .6 + s.N3[q] * .5 < 1.05))[..., None]; s.C[q] = s.C[q] * (1 - m) + c * m; s.M[q] *= 1 - .8 * m[..., 0]; s.R[q] = s.R[q] * (1 - m[..., 0]) + rough * m[..., 0]
    def greeble(s, b, n, z=1, col=(.16, .18, .18)):      # small machinery nobody can name
        for i in range(n):
            w, h = s.r.choice([3, 5, 8, 14, 20]), s.r.choice([2, 3, 4, 6]); x, y = b[0] + s.r.random() * max(b[2] - w, 1), b[1] + s.r.random() * max(b[3] - h, 1); k = .7 + .7 * s.r.random(); s.plate((x, y, w, h), z + s.r.random() * 2, 1.2, .8, np.array(col) * k, .5, rough=.45)
            if w > 7 and h > 3: s.vents((x + 1.5, y + 1.2, w - 3, h - 2.4), int(w / 2.4))
    def noise(s): s.N1, s.N2, s.N3 = s.cloud(22), s.cloud(4), s.cloud(.8)
    def light(s, rust=1., grime=1.):
        S = s.S; bump = s.D * (s.N2 * .05 + s.N3 * .035); H = s.H + bump; gy, gx = np.gradient(H, 1 / S); nz = 1 / np.sqrt(1 + gx * gx + gy * gy); nx, ny = -gx * nz, -gy * nz
        hollow = np.clip((s.blur(s.H, 1.2) - s.H) * .30, 0, .6) + np.clip((s.blur(s.H, 4) - s.H) * .13, 0, .6); edge = np.clip((s.H - s.blur(s.H, .9)) * 1.1, 0, 1) * s.D
        C = s.C * (1 + s.D * (.10 * s.N1 + .10 * s.N2 + .06 * s.N3))[..., None]; m = s.M[..., None]; ru = (np.clip(s.N1 * .55 + s.N2 * .4 + s.N3 * .15 - .75, 0, 1) * s.D * s.M * rust)[..., None]; C = C * (1 - .75 * ru) + np.array((.20, .085, .035)) * .75 * ru; C = C * (1 - .55 * grime * np.clip(hollow * 1.6, 0, 1))[..., None]; C = C + edge[..., None] * m * .22; R = np.clip(s.R + .25 * ru[..., 0] + .06 * s.N2 * s.D, .08, 1)
        L = np.array((-.46, -.66, .60)); L /= np.linalg.norm(L); sh = np.zeros_like(H)
        for k in range(1, 15): dx, dy = L[0] * k * .8, L[1] * k * .8; ix, iy = int(round(dx * S)), int(round(dy * S)); o = np.roll(H, (-iy, -ix), (0, 1)); sh = np.maximum(sh, np.clip((o - H - k * .8 * L[2]) * .9, 0, 1) * (1 - k / 20))
        sh = 1 - .72 * s.blur(sh.astype(np.float32), .35); dif = np.clip(nx * L[0] + ny * L[1] + nz * L[2], 0, 1) * sh; ry = -(2 * nz * ny); rx = 2 * nz * nx; t = np.clip(ry * .92 - rx * .30, -1, 1); a = env(t); b = env(t * .45); ro = np.clip(R * 1.5 - .15, 0, 1)[..., None]; ref = a * (1 - ro) + b * ro
        hv = L + np.array((0, 0, 1)); hv /= np.linalg.norm(hv); ndh = np.clip(nx * hv[0] + ny * hv[1] + nz * hv[2], 0, 1); ex = 2 / np.clip(R, .1, 1) ** 3.2; sp = (ndh ** ex * (1.1 - R) * sh)[..., None]; ao = np.clip(1 - hollow * 1.25, .12, 1)[..., None]
        out = (C * (1 - m) * (dif * 1.5 + .28)[..., None] + C * m * (ref * 1.75 * (.55 + .45 * sh[..., None]) + dif[..., None] * .75)) * ao + sp * (.10 + .55 * m * np.clip(C * 2, 0, 1))
        gl = np.stack([s.blur(s.E[..., i], 2.2) + .8 * s.blur(s.E[..., i], 7) for i in range(3)], -1); out = out + gl * (.10 + C * 1.5) * np.clip(1 - s.E.max(-1), 0, 1)[..., None] + s.E
        out = np.clip(out, 0, None); out = np.where(out > .8, .8 + .2 * np.tanh((out - .8) / .35), out); s.out = np.clip(out, 0, 1) ** (1 / 1.9); return s.out
    def small(s, a, b=None):      # box filtered to game pixels
        S = s.S; a = a if a.ndim == 3 else a[..., None]; o = a.reshape(s.h, S, s.w, S, -1).mean((1, 3)); return o if b is None else o[b[1]:b[1] + b[3], b[0]:b[0] + b[2]]
