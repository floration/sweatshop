# The chassis: a biomechanical player skin, carved as one big height map (2 samples per pixel) and rendered in metal by Cycles.
#   blender -b -P tools/skin.py -- deck         -> only the three big buttons in their four lights, obj/deck_*.png
#   blender -b -P tools/skin.py -- [draft]      -> obj/skin.png, obj/skin_down.png (buttons pressed), src/layout.h
# This file owns the layout: every screen, button and slider slot is listed here once and handed to the game as src/layout.h.
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *

WW, HH, EXTRA = 960, 540, 40           # the strip below the window holds loose parts (slider thumbs)
SCREENS = dict(MAIN=(24, 40, 276, 64), CURVE=(24, 190, 276, 40), BANDS=(24, 310, 276, 15), LIST=(24, 352, 276, 138), FOOT=(24, 502, 172, 17), VIEW=(326, 40, 312, 352), NAME=(326, 404, 312, 36), TEXT=(662, 40, 280, 446))
BUTTONS = dict(SCAN=(24, 112, 52, 21), CHAT=(80, 112, 52, 21), DATE=(136, 112, 52, 21), ME=(192, 112, 52, 21), SLEEP=(248, 112, 52, 21), HELP=(202, 500, 46, 21), ALBUM=(254, 500, 46, 21), ACT1=(662, 498, 136, 23), ACT2=(806, 498, 136, 23),
               MINI=(906, 7, 13, 11), FULL=(923, 7, 13, 11), CLOSE=(940, 7, 13, 11))
ROUND = dict(PASS=(398, 487, 29), BEAM=(482, 489, 22), LIKE=(566, 487, 29))
DECK = (358, 447, 248, 82)              # the part of the chassis around the three big buttons
SLOTS = [(28 + 55 * i + 22, 240, 10, 62) for i in range(5)]        # x center, top, width, height
HSLOTS = dict(VOL=(74, 150, 76, 6), MUS=(212, 150, 76, 6))
THUMBS = dict(TV=(20, 550, 26, 13), TH=(60, 548, 13, 17))

S = 1 if DRAFT else 2
y_, x_ = np.mgrid[0:(HH + EXTRA) * S, 0:WW * S].astype(np.float32); X, Y = (x_ + .5) / S, (y_ + .5) / S
def blur(a, s):
    p = int(s * 3 * S) + 2; b = np.pad(a, p, mode='edge'); f = np.exp(-2 * (math.pi * s * S) ** 2 * (np.fft.fftfreq(b.shape[0])[:, None] ** 2 + np.fft.rfftfreq(b.shape[1])[None] ** 2)); return np.fft.irfft2(np.fft.rfft2(b) * f, b.shape)[p:-p, p:-p].astype(np.float32)
_r = np.random.default_rng(3)
def cloud(s, seed): r = np.random.default_rng(seed); a = blur(r.standard_normal(X.shape).astype(np.float32), s); return a / a.std()
N1, N2, N3 = cloud(26, 1), cloud(5, 2), cloud(1.2, 3)
def rr(b, r): x, y, w, h = b; r = min(r, w / 2, h / 2); qx, qy = np.abs(X - x - w / 2) - w / 2 + r, np.abs(Y - y - h / 2) - h / 2 + r; return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r
def dome(d, b): t = np.clip(-d / b, 0, 1); return np.sqrt(1 - (1 - t) ** 2)
def step(a, b, v): t = np.clip((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

GUN, COP, BONE, RUB, GRN, RED, CYA = [np.array(c, np.float32) for c in ((.20, .21, .27), (.62, .27, .13), (.55, .42, .30), (.035, .035, .045), (.12, .34, .05), (.42, .03, .07), (.05, .22, .36))]
H = np.zeros(X.shape, np.float32); C = np.zeros((*X.shape, 3), np.float32) + RUB; P = np.zeros((*X.shape, 3), np.float32) + (.5, .3, 0)     # P = rough, metal, glow
def lay(h, col, rough=.34, metal=1., on=None, soft=.7, glow=0):      # put something on top of what is there
    global H
    w = np.clip((h - H) / soft + .5, 0, 1) * (1 if on is None else on); H = np.where(w > 0, np.maximum(H, np.where(on > 0 if on is not None else True, h, -99)), H); w = w[..., None]; C[:] = C * (1 - w) + col * w; P[:] = P * (1 - w) + np.array((rough, metal, glow), np.float32) * w
def tube(P_, r, col, z=0, ribs=0, amp=.0, rough=.32, metal=1., n=8, sharp=1):     # a bent tube; ribs = distance between its rings
    Q = curve([(*p, 0) for p in P_], n)[:, :2]; R = np.interp(np.linspace(0, 1, len(Q)), np.linspace(0, 1, len(r)), r) if np.ndim(r) else np.full(len(Q), float(r)); m = R.max() + 3
    x0, y0 = np.maximum((Q.min(0) - m) * S, 0).astype(int); x1, y1 = ((Q.max(0) + m) * S).astype(int) + 1; W_ = (slice(y0, y1), slice(x0, x1)); x, y = X[W_], Y[W_]
    if not x.size: return
    best = np.full(x.shape, 1e9, np.float32); rad = np.ones_like(best); at = np.zeros_like(best); L = 0
    for a, b, ra, rb in zip(Q[:-1], Q[1:], R[:-1], R[1:]):
        u = b - a; l = float(np.hypot(*u));
        if l < 1e-6: continue
        t = np.clip(((x - a[0]) * u[0] + (y - a[1]) * u[1]) / l ** 2, 0, 1); d = np.hypot(x - a[0] - t * u[0], y - a[1] - t * u[1]); q = ra + (rb - ra) * t; k = d / q < best; best = np.where(k, d / q, best); rad = np.where(k, q, rad); at = np.where(k, L + t * l, at); L += l
    if ribs: ph = at / ribs + best * best * .35; w = np.abs((ph % 1) - .5) * 2; rad2 = 1 + amp * (1 - w ** 4) - amp * .5; best = best / rad2
    h = z + rad * np.sqrt(np.clip(1 - best ** 2, 0, 1)) * sharp; full = np.full(X.shape, -99, np.float32); full[W_] = np.where(best < 1, h, -99); lay(full, col, rough, metal)
def rivet(x, y, r=3.2, z=0, col=BONE): d = np.hypot(X - x, Y - y); lay(np.where(d < r + 1.4, z - 1.2, -99), RUB, .6, .2); lay(np.where(d < r, z + np.sqrt(np.maximum(r * r - d * d, 0)) * .8, -99), col, .3)
def groove(d, at, w=1.1, deep=2.2):
    global H
    g = np.exp(-((d - at) / w) ** 2); H = H - g * deep; C[:] = C * (1 - .6 * g[..., None])
def base(x, y): return float(H[min(int(y * S), H.shape[0] - 1), min(int(x * S), H.shape[1] - 1)])

def carve():
    global H
    H[:] = 0; C[:] = RUB; P[:] = (.5, .3, 0); inside = Y < HH
    # underneath: cables and sinew
    for i in range(12): x = 312 + (i % 3) * 5; tube([(x, -10), (x + 3 * math.sin(i), 180), (x - 3 * math.cos(i * 2), 380), (x, 550)], 3.2, COP * (.5 + .1 * (i % 3)), 0, 7, .12); x = 645 + (i % 3) * 5; tube([(x, -10), (x + 3 * math.sin(i), 180), (x - 3 * math.cos(i * 2), 380), (x, 550)], 3.2, COP * (.5 + .1 * (i % 3)), 0, 7, .12)
    # three shells. Their edges are not straight: it grew
    wob = N1 * 1.1
    shells = [((6, 27, 304, 153), 16), ((6, 184, 304, 149), 14), ((6, 337, 304, 195), 16), ((318, 27, 328, 423), 18), ((654, 27, 298, 505), 18)]
    for b, r in shells:
        d = rr(b, r) + wob; lay(np.where(d < 0, 3 + 9 * dome(d, 11) + N2 * .16, -99), GUN * 1.05, .36); groove(d, -5.5, 1.0, 1.6)
        for cx, cy in ((b[0] + 10, b[1] + 10), (b[0] + b[2] - 10, b[1] + 10), (b[0] + 10, b[1] + b[3] - 10), (b[0] + b[2] - 10, b[1] + b[3] - 10)): rivet(cx, cy, 2.6, 12)
    # ribs grip the shells from the seams between them
    for y in (182, 335): tube([(-6, y), (80, y + 1), (158, y - 1), (240, y + 1), (320, y)], 7.5, COP, 7, 9, .16)
    # the two spines
    for cx in (314, 650):
        for i, y in enumerate(range(20, 548, 17)):
            k = 1 + .12 * math.sin(i * .7); d = np.hypot((X - cx) / (12 * k), (Y - y) / 7.2) - 1; lay(np.where(d < 0, 9 + 9 * np.sqrt(np.clip(1 - (d + 1) ** 2, 0, 1)), -99), BONE if i % 5 else COP, .38, .85)
            for s in (-1, 1): tube([(cx + s * 7, y), (cx + s * 15, y + 2), (cx + s * 21 * k, y + 9)], [3.6, 3, .8], BONE, 9, rough=.38, metal=.85)
    # the head plate with the name
    d = rr((-10, -14, 980, 37), 6) + wob * .5; lay(np.where(d < 0, 4 + 9 * dome(d, 10), -99), GUN * .85, .36); groove(d, -7, .9, 1.4)
    for s in (-1, 1):
        for k in range(5): tube([(482 + s * (112 + k * 7), 30 - k * 1.5), (482 + s * (170 + k * 10), 21 - k * 3.4), (482 + s * (250 + k * 16), 14 - k * 3), (482 + s * (345 + k * 12 * (s < 0)), 5 - k * 2)], [4.6 - k * .4, 4.2 - k * .3, 3, 1], COP * (1 - .08 * k), 9, 6, .1)
    pl = np.maximum(rr((364, -8, 236, 40), 13), -(np.abs(X - 482) * .16 + 40 - Y - 8)) + wob * .3; lay(np.where(pl < 0, 10 + 8 * dome(pl, 8), -99), COP * .95, .3); groove(pl, -5, .9, 1.6)
    G = dict(A=[[(0, 1), (0, .35), (.35, 0), (1, 0), (1, 1)], [(0, .6), (1, .6)]], R=[[(0, 1), (0, 0), (.75, 0), (1, .25), (.75, .55), (0, .55)], [(.5, .55), (1, 1)]], E=[[(1, 0), (.3, 0), (0, .3), (0, .7), (.3, 1), (1, 1)], [(0, .5), (.8, .5)]]); G['6'] = [[(.95, 0), (.35, 0), (0, .35), (0, 1), (1, 1), (1, .48), (0, .48)]]; G['9'] = [[(.05, 1), (.65, 1), (1, .65), (1, 0), (0, 0), (0, .52), (1, .52)]]
    d = np.full(X.shape, 99., np.float32); x = 398
    for ch in 'AREA 69':
        if ch == ' ': x += 16; continue
        for ln in G[ch]:
            for a, b in zip(ln[:-1], ln[1:]): ax, ay, bx, by = x + a[0] * 18, 6.5 + a[1] * 14, x + b[0] * 18, 6.5 + b[1] * 14; l = (bx - ax) ** 2 + (by - ay) ** 2; t = np.clip(((X - ax) * (bx - ax) + (Y - ay) * (by - ay)) / l, 0, 1); d = np.minimum(d, np.hypot(X - ax - t * (bx - ax), Y - ay - t * (by - ay)))
        x += 27
    w = np.clip(2.6 - d, 0, 1); H = H - w * 3.5; C[:] = C * (1 - w[..., None]) + np.array((.2, .55, .06)) * w[..., None]; P[..., 2] = np.maximum(P[..., 2], w * 1.3); P[..., 1] *= 1 - w
    # below the big picture: a rib cage around three eyes
    d = rr((330, 446, 304, 90), 40) + wob; lay(np.where(d < 0, 4 + 9 * dome(d, 16), -99), GUN * .9, .36); groove(d, -7, 1, 1.6)
    for s in (-1, 1):
        for k in range(6): x0 = 482 + s * (112 + k * 7.5); tube([(x0 - s * 14, 452 + k * 1.5), (x0 + s * 5, 464 + k * 2), (x0 + s * 8, 488), (x0 + s * 1, 512 - k * 2), (x0 - s * 20, 528 - k * 1.5)], [1.5, 4.2, 4.6, 3.8, 1], COP * (1.05 - .07 * k), 8, 5.5, .1)
    # screens: a fat lip, then down
    for n, b in SCREENS.items():
        d = rr(b, 7 if b[3] > 20 else 5); big = b[3] > 40; w = 6.5 if big else 4; lay(np.where((d > -1) & (d < w), base(b[0] + 4, b[1] - 9) * 0 + 10 + 5.5 * np.sqrt(np.clip(1 - ((d - w / 2) / (w / 2)) ** 2, 0, 1)), -99), COP if big else GUN * .8, .3); groove(d, w + .6, .9, 2)
        k = d < 0; H = np.where(k, 5, H); C[k] = RUB
        if big:
            for t in np.linspace(.12, .88, max(2, int(b[2] / 70))): rivet(b[0] + b[2] * t, b[1] - 3.3, 1.7, 14); rivet(b[0] + b[2] * t, b[1] + b[3] + 3.3, 1.7, 14)
    # claws hold the glass down
    def claw(x, y, dx, dy, k=1, col=BONE):
        n = np.array((-dy, dx)); p = np.array((x, y), float); d_ = np.array((dx, dy), float)
        for j in (-1, 0, 1): a = p + n * j * 7 * k - d_ * 9 * k; tube([a - d_ * 3 * k + n * j * 1.5, a + d_ * 4 * k + n * j * 1.2, a + d_ * (12 - abs(j) * 2) * k - n * j * 1.0], [3.4 * k, 3.1 * k, .7], col, 13, 5 * k, .1, rough=.36, metal=.85)
        q = np.hypot((X - x + dx * 13 * k) / (11 * k if dx == 0 else 6 * k), (Y - y + dy * 13 * k) / (6 * k if dx == 0 else 11 * k)); lay(np.where(q < 1, 12 + 6 * np.sqrt(np.clip(1 - q * q, 0, 1)), -99), COP, .3)
    for b, sides in ((SCREENS['VIEW'], 'b'), (SCREENS['TEXT'], 'rt'), (SCREENS['MAIN'], 'l'), (SCREENS['LIST'], 'l')):
        if 'b' in sides: [claw(b[0] + b[2] * t, b[1] + b[3] + 1, 0, -1, .62) for t in (.14, .86)]
        if 't' in sides: [claw(b[0] + b[2] * t, b[1] - 1, 0, 1, .62) for t in (.2, .8)]
        if 'r' in sides: [claw(b[0] + b[2] + 1, b[1] + b[3] * t, -1, 0, .72) for t in (.12, .5, .88)]
        if 'l' in sides: [claw(b[0] - 1, b[1] + b[3] * t, 1, 0, .72) for t in ((.5,) if b[3] < 80 else (.25, .75))]
    # sinew under the deck and around the volume sliders
    for k in range(3): tube([(24, 143 + k * 11), (44 + k * 3, 141 + k * 11), (60, 152 + k * 3), (68, 153 + k)], [1.6, 3.2, 2.8, 1.2], COP * (1 - .1 * k), 11, 5, .12); tube([(156, 152 + k), (170, 146 + k * 7), (186, 150 + k * 4), (204, 153 + k)], [1.2, 3.4, 3.4, 1.2], COP * (1 - .1 * k), 11, 5, .12)
    for i in range(4): x = 78 + i * 55; tube([(x, 236), (x + 3, 256), (x - 3, 280), (x, 306)], [1, 3.4, 3.4, 1], COP * .8, 9, 5, .16)
    # sliders: slots with little ribs beside them
    for cx, y, w, h in SLOTS:
        b = (cx - w / 2, y, w, h); d = rr(b, 5); lay(np.where((d > -1) & (d < 3), 11 + 3.2 * np.sqrt(np.clip(1 - ((d - 1.5) / 1.5) ** 2, 0, 1)), -99), COP * .9, .3); k = d < 0; H = np.where(k, 3, H); C[k] = RUB; P[k] = (.5, 0, 0)
        for j in range(7):
            for s in (-1, 1): yy = y + 3 + j * (h - 6) / 6; tube([(cx + s * 11, yy), (cx + s * (20 if j % 3 == 0 else 16), yy)], [1.7, 1.1], BONE, 11, rough=.4)
    for x, y, w, h in HSLOTS.values(): d = rr((x, y, w, h), 3); lay(np.where((d > -1) & (d < 2.5), 11 + 2.6 * np.sqrt(np.clip(1 - ((d - 1.2) / 1.3) ** 2, 0, 1)), -99), COP * .9, .3); k = d < 0; H = np.where(k, 4, H); C[k] = RUB; P[k] = (.5, 0, 0)
def segment(ax, ay, bx, by, x, y): t = np.clip(((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2), 0, 1); return np.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)), t
def symbol(n, x, y):                                   # distance to the print, in pixels, from the middle of the button
    if n == 'PASS':
        d = np.full(x.shape, 99., np.float32)
        for sx in (-1, 1):
            for sy in (-1, 1): e, t = segment(0, 0, sx * 10.5, sy * 10.5, x, y); d = np.minimum(d, e - 2.5 - 1.1 * t)      # arms a little thicker at the ends
        return d
    if n == 'LIKE':
        k = 25.; px, py = np.abs(x) / k, .57 - y / k; m = np.maximum(px + py, 0) * .5; a = np.hypot(px - .25, py - .75) - math.sqrt(2) / 4; b = np.sqrt(np.minimum(px ** 2 + (py - 1) ** 2, (px - m) ** 2 + (py - m) ** 2)) * np.sign(px - py); return np.where(px + py > 1, a, b) * k - .5
    el = lambda cx, cy, a, b: (np.hypot((x - cx) / a, (y - cy) / b) - 1) * min(a, b)
    hull = el(0, -3.2, 13.2, 3.7); cap = np.maximum(el(0, -5.6, 6.3, 6.2), y + 7.1); d = np.minimum(hull, cap)
    for lx in (-7.6, 0, 7.6): d = np.maximum(d, 1.15 - np.hypot(x - lx, y + 3.1 - abs(lx) * .05))      # portholes
    w = np.abs(x) - 3.2 - (y - 2.2) * .52; beam = np.maximum(np.maximum(w * .88, 2.6 - y), y - 12.8); beam = np.maximum(beam, .75 - np.abs((y - 2.6) % 3.6 - 3.0))      # the ray, in bars
    return np.minimum(d, beam)
def buttons(down, light='on'):
    global H
    for n, b in BUTTONS.items():
        tiny = n in ('MINI', 'FULL', 'CLOSE'); d = rr(b, 3 if tiny else 7); hole = d < 1.6; H = np.where(hole, 6, H); C[hole] = RUB; P[hole] = (.5, 0, 0)
        z = 10 if down else 14; q = d + .8; h = z + (2.5 if tiny else 4) * dome(q, 3 if tiny else 6) - (0 if tiny else 1.6 * dome(q + 6, 6)); lay(np.where(q < 0, h, -99), (COP if tiny else GUN * 1.35) * (.75 if down else 1), .3)
    for n, (cx, cy, r) in ROUND.items():
        d = np.hypot(X - cx, Y - cy) - r; lay(np.where((d > 0) & (d < 8), 12 + 7 * np.sqrt(np.clip(1 - ((d - 4) / 4) ** 2, 0, 1)), -99), COP, .28); a = np.arctan2(Y - cy, X - cx); C[:] = np.where(((d > 0) & (d < 8) & (np.abs((a * 12 / math.pi) % 1 - .5) > .44))[..., None], C * .25, C)
        hole = d < .4; H = np.where(hole, 6, H); C[hole] = RUB; q = d + 1.2; z = 6 if down else 11; col = dict(PASS=RED, BEAM=CYA, LIKE=GRN)[n] * (.35 + .75 * np.clip((Y - cy) / r * .5 + .5, 0, 1))[..., None]; lay(np.where(q < 0, z + 15 * dome(q, r * .95), -99), col, .1, .0)
        # the symbol sits in the glass: milky plastic let in flush, a hairline around it, and a lamp underneath
        power, bleed, body = dict(off=(0, 0, .42), on=(.75, .5, .95), hot=(1.7, 1.5, 1.25), down=(2.3, 2.2, 1.15))[light]; milk = np.array(dict(PASS=(1, .42, .33), BEAM=(.42, .80, 1), LIKE=(.55, 1, .30))[n], np.float32)
        s_ = symbol(n, X - cx, Y - cy) if n != 'BEAM' else symbol(n, (X - cx) * 1.04, (Y - cy - .5) * 1.04); ins = q < 0; ink = np.clip(.5 - s_ / .8, 0, 1) * ins; seam = np.exp(-((s_ - .7) / .6) ** 2) * ins; halo = np.exp(-np.maximum(s_, 0) / 5.5) * ins; rim = np.clip(1 + q / r, 0, 1)
        C[:] = np.where(ins[..., None], C * body, C); C[:] = C * (1 - .5 * seam[..., None]); pr = milk * (1 if light != 'off' else .5) + (.12 if light != 'off' else .1); C[:] = C * (1 - ink[..., None]) + np.clip(pr, 0, 1) * ink[..., None]
        H = H - seam * .35; P[..., 2] = np.where(ins, bleed * (halo * 1.5 + .35 * (1 - rim)) * (1 - ink) + power * ink, P[..., 2]); P[..., 0] = np.where(ins, .1 + .12 * ink, P[..., 0])
def loose():
    for n, (x, y, w, h) in THUMBS.items():
        d = rr((x, y, w, h), 4); t = (Y - y - h / 2) / (h / 2) if n == 'TV' else (X - x - w / 2) / (w / 2); lay(np.where(d < 0, 8 + 6 * dome(d, 4) - 3.0 * np.exp(-(t / .28) ** 2), -99), COP * 1.1, .28); k = (np.abs(t) < .16) & (d < -3); C[k] = (.25, .7, .08); P[k] = (.4, 0, 1.0)

def build(down, light=None):
    carve(); buttons(down, light or ('down' if down else 'on')); loose()
    hollow = np.clip((blur(H, 5) - H) / 6, 0, 1); edge = np.clip((H - blur(H, 1.6)) / 1.4, 0, 1); C2 = C * (1 - .65 * hollow[..., None]) * (1 + .5 * edge[..., None]) * (1 + .1 * N1 + .07 * N2 + .05 * N3)[..., None]
    rust = np.clip(N1 * .5 + N2 * .35 - .55, 0, 1)[..., None] * (P[..., 1:2] > .5); C2 = C2 * (1 - .55 * rust) + np.array((.16, .07, .03)) * .55 * rust; R = np.clip(P[..., 0] + .1 * N2 * .5 + .3 * rust[..., 0] + .15 * hollow, .08, 1); h, w = X.shape
    scr = (N3 > 2.4) * .25; Z = H + N2 * .08 - scr
    for o in list(bpy.data.objects):
        if o.type == 'MESH': bpy.data.objects.remove(o)
    me = bpy.data.meshes.new('skin'); co = np.stack([X, -Y, Z], -1).reshape(-1, 3); me.vertices.add(len(co)); me.vertices.foreach_set('co', co.astype(np.float32).ravel())
    i = np.arange(h * w, dtype=np.int32).reshape(h, w); F = np.stack([i[1:, :-1], i[1:, 1:], i[:-1, 1:], i[:-1, :-1]], -1).reshape(-1, 4); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True)
    me.attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.dstack([np.clip(C2, 0, 1), np.ones((h, w))]).astype(np.float32).ravel()); me.attributes.new('Pro', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.dstack([R, P[..., 1], P[..., 2], np.ones((h, w))]).astype(np.float32).ravel())
    m = bpy.data.materials.new('metal'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); a, b = N.new('ShaderNodeAttribute'), N.new('ShaderNodeAttribute'); a.attribute_name, b.attribute_name = 'Col', 'Pro'; s = N.new('ShaderNodeSeparateColor'); L.new(b.outputs['Color'], s.inputs[0]); L.new(a.outputs['Color'], p.inputs['Base Color']); L.new(s.outputs[0], p.inputs['Roughness']); L.new(s.outputs[1], p.inputs['Metallic']); L.new(a.outputs['Color'], p.inputs['Emission Color']); L.new(s.outputs[2], p.inputs['Emission Strength']); me.materials.append(m)
    o = bpy.data.objects.new('skin', me); bpy.context.scene.collection.objects.link(o)

studio(WW, HH + EXTRA, S, 32 if DRAFT else 96, transparent=False); sc = bpy.context.scene
for o in list(sc.objects):
    if o.type == 'LIGHT': bpy.data.objects.remove(o)
cam = sc.camera; cam.data.type = 'ORTHO'; cam.data.ortho_scale = WW; cam.location = (WW / 2, -(HH + EXTRA) / 2, 400); cam.data.clip_end = 1000
for col, e, ang, d in (((1, .95, .88), 2.6, 14, (.45, -.75, -.62)), ((.5, .7, 1), .8, 30, (-.8, .3, -.5))):
    l = bpy.data.lights.new('sun', 'SUN'); l.color = col; l.energy = e; l.angle = math.radians(ang); o = bpy.data.objects.new('sun', l); o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector(d).to_track_quat('-Z', 'Y'); sc.collection.objects.link(o)
# something for the metal to mirror: a bright window above, a dark horizon, a warm floor
nt = sc.world.node_tree; bg = next(n for n in nt.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = 1.0; tc = nt.nodes.new('ShaderNodeTexCoord'); sp = nt.nodes.new('ShaderNodeSeparateXYZ'); mr = nt.nodes.new('ShaderNodeMapRange'); mr.inputs['From Min'].default_value = -1; ra = nt.nodes.new('ShaderNodeValToRGB'); el = ra.color_ramp.elements
el[0].position = 0; el[0].color = (.20, .10, .07, 1); el[1].position = 1; el[1].color = (.75, .82, 1, 1)
for ps, c in ((.34, (.10, .05, .06, 1)), (.47, (.05, .05, .08, 1)), (.60, (.16, .18, .26, 1)), (.74, (1.0, .98, .95, 1)), (.84, (.9, .92, 1, 1)), (.90, (.25, .3, .45, 1))): q = el.new(ps); q.color = c
nt.links.new(tc.outputs['Generated'], sp.inputs[0]); nt.links.new(sp.outputs[1], mr.inputs['Value']); nt.links.new(mr.outputs[0], ra.inputs[0]); nt.links.new(ra.outputs[0], bg.inputs[0])

if 'deck' in WANT:                                     # the glow goes along as alpha
    bx, by, bw, bh = DECK; ss = 4; cam.data.ortho_scale = bw; cam.location = (bx + bw / 2, -(by + bh / 2), 400); sc.render.resolution_x, sc.render.resolution_y = bw * ss, bh * ss; sheet = []
    for light in ('off', 'on', 'hot', 'down'):
        build(light == 'down', light); f = os.path.join(RAW, f'deck_{light}.png'); shoot(f); a = shrink(load(f), ss)[..., :3]; g = P[by * S:(by + bh) * S, bx * S:(bx + bw) * S, 2].reshape(bh, S, bw, S).mean((1, 3)); store(os.path.join(OBJ, f'deck_{light}.png'), np.dstack([a, np.clip(g * .42, 0, 1)])); sheet.append(a)
    store(os.path.join(OBJ, 'deck.png'), np.repeat(np.repeat(np.vstack(sheet), 4, 0), 4, 1)); print('DECK OK')
for down, out in ((False, 'skin'), (True, 'skin_down')):
    if 'deck' in WANT or DRAFT and down: break
    build(down); shoot(os.path.join(RAW, out + '.png')); a = shrink(load(os.path.join(RAW, out + '.png')), S)
    # cut the screens out; the lip leaves a shadow on the glass
    al = np.ones(a.shape[:2]); yy, xx = np.mgrid[0:HH + EXTRA, 0:WW] + .5; rgb = a[..., :3].copy()
    for b in SCREENS.values():
        f = lambda dx, dy: (lambda qx, qy, r: np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r)(np.abs(xx - dx - b[0] - b[2] / 2) - b[2] / 2 + 6, np.abs(yy - dy - b[1] - b[3] / 2) - b[3] / 2 + 6, 6)
        d, d2 = f(0, 0), f(3, 5); k = np.clip(-d, 0, 1); sh = np.clip(.75 * np.exp(-np.maximum(-d2, 0) / 3.2), 0, .75); al = al * (1 - k) + k * sh; rgb *= (1 - k)[..., None]
    store(os.path.join(OBJ, out + '.png'), np.dstack([rgb, al]))
t = '// Written by tools/skin.py. Where everything is on the chassis, in pixels of the 960 x 540 window.\n#pragma once\nstruct Box { int x, y, w, h; };\n'
t += ''.join(f'static const Box S_{n} = {{{b[0]}, {b[1]}, {b[2]}, {b[3]}}};\n' for n, b in {**SCREENS, 'DECK': DECK}.items())
allb = {**BUTTONS, **{n: (c[0] - c[2], c[1] - c[2], 2 * c[2], 2 * c[2]) for n, c in ROUND.items()}}
t += 'enum { ' + ', '.join('B_' + n for n in allb) + ', B_COUNT };\nstatic const Box BTN[B_COUNT] = {' + ', '.join('{%d, %d, %d, %d}' % b for b in allb.values()) + '};\n'
t += 'static const Box EQ_SLOT[5] = {' + ', '.join('{%d, %d, %d, %d}' % (c - w // 2, y, w, h) for c, y, w, h in SLOTS) + '};\n' + ''.join(f'static const Box H_{n} = {{{b[0]}, {b[1]}, {b[2]}, {b[3]}}};\n' for n, b in HSLOTS.items()) + ''.join(f'static const Box PART_{n} = {{{b[0]}, {b[1]}, {b[2]}, {b[3]}}};\n' for n, b in THUMBS.items())
os.makedirs(os.path.join(ROOT, 'src'), exist_ok=True); open(os.path.join(ROOT, 'src', 'layout.h'), 'w', newline='\n').write(t); print('SKIN OK')
