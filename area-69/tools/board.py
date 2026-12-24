# The table a date is played on: a rack of worn steel that cards plug into, and the cards, which are cartridges.
#   blender -b -P tools/board.py [-- show]     -> obj/date_*.png, assets/dates.bin, src/dates/board.h   (about a minute)
# Every place on the board is listed here once and handed to the game as src/dates/board.h.
import os, sys, struct, zlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from metal import *

WW, HH, S = 960, 540, 3
CW, CH, HANDH, STEPX, GX, ROWY, HANDY, FW, FH, BW, BH = 116, 78, 96, 122, 66, (28, 114, 214, 300), 404, 142, 200, 74, 104
INFO, PILE, HINT = (694, 32, 256, 352), (694, 398), (694, 512, 256, 18)
B_END, B_UNDO, B_AGAIN, B_STUCK, TAB = (784, 396, 166, 40), (784, 444, 80, 24), (870, 444, 80, 24), (784, 476, 166, 24), (150, 3, 26, 17, 30)
END = (62, 396, 616, 112)               # the banner over the hand when a date is over
STEEL, PALE, GUN, BRASS, RUBBER = [np.array(c, np.float32) for c in ((.30, .335, .32), (.52, .56, .54), (.15, .165, .17), (.50, .33, .13), (.028, .030, .032))]
GLOW = dict(talk=(.06, .62, .74), arg=(1., .17, .07), joke=(1., .52, .05), them=(.38, .86, .08)); GLOW = {k: np.array(v, np.float32) for k, v in GLOW.items()}
BODY = dict(talk=(.23, .33, .37), arg=(.40, .10, .065), joke=(.46, .31, .10), them=(.24, .28, .17)); PARTS = {}

def glass(m, b, col, k=.05, r=2, cut=0, lip=1.6, z=-2, lipcol=PALE):      # a screen that is on but empty
    m.well(b, z, np.array(col) * .05 + .004, r, cut, lip, 1.6, lipcol, .12, 0, np.array(col) * k); q, x, y = m.win(*b[:2], b[0] + b[2], b[1] + b[3], 0); d = m.sdf(b, x, y, r, cut); k_ = np.clip(-d, 0, 1)[..., None]
    v = 1 + .22 * np.cos(y * math.pi * 2 / 2)[..., None] - .35 * np.clip(1 + d / 9, 0, 1)[..., None]; sheen = np.clip(1 - np.abs((x - b[0]) * .5 + (y - b[1]) - 5) / 7, 0, 1)[..., None] * .022; m.E[q] = m.E[q] * (1 - k_) + (m.E[q] * v + sheen) * k_
def heart(x, y, k): px, py = np.abs(x) / k, .57 - y / k; q = np.maximum(px + py, 0) * .5; a = np.hypot(px - .25, py - .75) - math.sqrt(2) / 4; b = np.sqrt(np.minimum(px ** 2 + (py - 1) ** 2, (px - q) ** 2 + (py - q) ** 2)) * np.sign(px - py); return np.where(px + py > 1, a, b) * k
def saucer(x, y, k): x, y = x / k, y / k; e = lambda cx, cy, a, b: (np.hypot((x - cx) / a, (y - cy) / b) - 1) * min(a, b); d = np.minimum(e(0, 0, 1, .28), np.maximum(e(0, -.16, .48, .5), y + .1)); return d * k
def mark(m, cx, cy, k, f, col, e, w=.9):      # an outline printed on the floor of a socket
    q, x, y = m.win(cx - k * 1.2, cy - k * 1.2, cx + k * 1.2, cy + k * 1.2); g = np.exp(-(f(x - cx, y - cy, k) / w) ** 2)[..., None]; m.C[q] = m.C[q] * (1 - g) + np.array(col) * .35 * g; m.E[q] += np.array(col) * e * g
def pins(m, b, n, z=1.2, dark=False):
    for i in range(n): w = b[2] / n; m.plate((b[0] + i * w + w * .18, b[1], w * .64, b[3]), z, .6, .6, BRASS * (.55 if dark else 1.35), .5, rough=.3)
def bulb(m, x, y0, y1, r, c, e=1.):      # a vacuum tube standing in its socket
    m.tube([(x, y0), (x, y1)], r + .4, (.05, .06, .06), 12, metal=.2, rough=.12); m.tube([(x, y0 + 2), (x, y1 - 2)], r * .55, np.array(c) * .3, 15, e=np.array(c) * e, metal=0)
    for y in (y0 - r * .5, y1 + r * .5): m.plate((x - r - 1.6, y - 2.4, 2 * r + 3.2, 4.8), 14, 5, 1.6, BRASS * .9, .8, rough=.3)
    for t in (.3, .5, .7): y = y0 + (y1 - y0) * t; m.tube([(x - r, y), (x + r, y)], .5, PALE, 13 + r)

def make_board():
    m = Metal(WW, HH + 0, S, 7); m.greeble((0, 0, WW, HH), 330)
    for i in range(16): y = 186 + (i * 7) % 34; m.tube([(-5, y), (150 + i * 9, y + 5 * math.sin(i)), (420, y - 5 * math.cos(i * 2)), (690, y + 3)], 2.2, [(.16, .05, .03), (.10, .12, .13), (.05, .10, .12), (.2, .15, .06)][i % 4], 1, metal=.2, rough=.4)
    for i in range(14): y = 380 + (i * 5) % 26; m.tube([(-5, y), (200, y + 6 * math.sin(i * 1.7)), (460, y - 5 * math.cos(i * 2)), (690, y)], 2.4, [(.10, .12, .13), (.18, .06, .03), (.12, .13, .12)][i % 3], 1, metal=.3, rough=.4)
    # head: a long plate with sawn corners, the lamps for the dates sit in it
    m.plate((-8, -10, 976, 34), 4, 4, 3, STEEL * .9, cut=8, seam=3.2)
    for x in (9, 139, 412, 676, 950): m.screw(x, 11, 2.3, x)
    glass(m, (16, 4, 116, 15), GLOW['talk'], .07); m.well((144, 1, 8 * TAB[4] + 8, 21), 1, RUBBER, 3, lip=1.2)
    m.vents((424, 5, 240, 13), 44, 3); m.paint((690, 1, 254, 20), (.62, .40, .05), .85, 13, cut=4)
    # two shelves, theirs and yours
    for k, (y, h) in enumerate(((23, 173), (209, 173))):
        c = 'talk' if k else 'them'; m.plate((-10, y, 695, h), 5, 6, 4, STEEL * (1 if k else .86) * np.array((1, 1, 1.03) if k else (1.02, 1.03, .92)), cut=9, seam=1.4)
        for r in range(2):
            ry = ROWY[k * 2 + r]; m.plate((3, ry - 1, 57, CH + 2), 9, 3, 2.4, GUN * 1.5, cut=6, seam=2.6); glass(m, (9, ry + 16, 45, 46), GLOW[c], .13, cut=4); m.vents((10, ry + 5, 30, 6), 9, 1); m.led(50, ry + 8, 2.1, GLOW[c], 1.)
            for sx in (8, 55): m.screw(sx, ry + CH - 7, 1.9, sx + r)
            for i in range(5): m.plate((15 + i * 7, ry + CH - 10, 5, 4), 11, 1.3, .8, PALE * .8, .8)
            for i in range(5):
                x = GX + i * STEPX; m.well((x - 1.5, ry - 1.5, CW + 3, CH + 3), 1, RUBBER * 1.3, cut=6, lip=1.4, lipz=1.6, lipcol=PALE * .85, rough=.7, dirt=.6)
                m.plate((x + 5, ry + 6, CW - 10, CH - 24), 1, 1.0, 1.2, GUN * .5, cut=5, rough=.6, metal=.5); mark(m, x + CW / 2, ry + 33, 24 if k else 21, heart if k else saucer, GLOW[c], .05)
                m.plate((x + 18, ry + CH - 13, CW - 36, 10), 1, 2.4, 1.2, (.03, .035, .035), 1.5, metal=.1); m.well((x + 21, ry + CH - 11, CW - 42, 5.5), 1.4, (.01, .01, .01), 1); pins(m, (x + 23, ry + CH - 10.5, CW - 46, 4.5), 16, 1.2, True)
                for sx in (x + 10, x + CW - 10): m.screw(sx, ry + CH - 8, 1.7, sx, STEEL)
    # between them runs one long tube of light, their color on one end and yours on the other
    y = 203; m.tube([(18, y), (668, y)], 5.2, (.05, .06, .06), 5, metal=.1, rough=.1); q, x, yy = m.win(18, y - 5, 668, y + 5, 0); g = np.exp(-((yy - y) / 1.7) ** 2)[..., None]; t = step(230, 460, x)[..., None]; wob = 1 + .16 * np.sin(x * .21)[..., None] * np.sin(x * .047 + 1)[..., None]; m.E[q] += (GLOW['them'] * (1 - t) + GLOW['talk'] * t) * g * 1.25 * wob
    for i in range(7):
        x = 10 + i * 111; m.plate((x - 8, y - 9, 22 if 0 < i < 6 else 26, 18), 7, 6, 4, (BRASS if i % 3 == 0 else STEEL) * .95, cut=4, seam=2.2); m.line((x + 3, y - 7), (x + 3, y + 7), .7, 1.6); m.screw(x - 2, y, 1.7, i); m.screw(x + 8, y, 1.7, i + 1)
        if i < 6: m.tube([(x + 34, y - 7), (x + 34, y + 7)], 1.2, PALE, 9); m.tube([(x + 92, y - 7), (x + 92, y + 7)], 1.2, PALE, 9)
    # the hand lies in a tray, below it the front of the machine
    m.plate((-10, 385, 695, 170), 5, 7, 5, STEEL * .95, cut=12, seam=1.6); m.well((GX - 6, HANDY - 8, STEPX * 5 + 6, HANDH + 12), 0, RUBBER, cut=7, lip=3, lipz=3, lipcol=PALE * .8, rough=.75, dirt=.6)
    for i in range(48): x = GX - 1 + i * 12.7; m.tube([(x, HANDY - 5), (x, HANDY + HANDH + 1)], 2.2, RUBBER * 1.7, -1, metal=0, rough=.8)
    glass(m, (GX + 2, 382.5, 78, 12), GLOW['talk'], .10, 1.5, lip=1.2); m.paint((160, 387, 300, 6), (.62, .40, .05), .9, 9); m.vents((480, 387, 150, 6), 30, 2)
    for r_, yy in ((3.6, 516), (4.4, 527)): m.tube([(-6, yy), (680, yy)], r_, (BRASS if yy > 520 else PALE) * .8, 8, 0)
    for i in range(6): x = 24 + i * 128; m.plate((x - 9, 508, 18, 28), 9, 6, 3.4, STEEL * .9, cut=4, seam=2.4); m.screw(x, 514, 1.8, i); m.screw(x, 529, 1.8, i + 2)
    m.plate((3, 390, 53, 112), 11, 2.5, 2, GUN * 1.4, cut=6, seam=2.4)
    for i in range(3): bulb(m, 14 + i * 16, 418, 480, 5, [GLOW['them'], GLOW['joke'], GLOW['talk']][i], .75)
    for i, x in enumerate((14, 30, 46)): m.tube([(x, 408), (x + 2, 398), (x + 12, 392), (70, 391 + i)], 1.5, (.2, .06, .03), 14, metal=.2)
    # the right side: a heavy hood around one tall screen, the pile and the keys under it
    m.plate((683, 22, 290, 372), 5, 9, 9, STEEL * 1.05, cut=16, seam=4); m.plate((683, 388, 290, 168), 5, 7, 6, GUN * 1.7, cut=12, seam=3); b = INFO; glass(m, (b[0] - 4, b[1] - 3, b[2] + 6, b[3] + 5), GLOW['talk'], .030, 9, lip=4, z=-3); q, x, y = m.win(b[0], b[1], b[0] + b[2], b[1] + b[3], 0); cx, cy = b[0] + b[2] / 2, b[1] + b[3] / 2; gr = (np.exp(-(((x - b[0]) % 16 - 8) / .4) ** 2) + np.exp(-(((y - b[1]) % 16 - 8) / .4) ** 2)) * .012; v = np.exp(-np.hypot((x - cx) / 130, (y - cy) / 180) ** 4); m.E[q] = m.E[q] * (.45 + .75 * v)[..., None] + (gr * v)[..., None] * GLOW['talk']
    for y_ in (70, 150, 230, 310): m.tube([(686, y_), (686, y_ + 46)], 3.2, BRASS, 9, 4.2, .16); m.tube([(957, y_), (957, y_ + 46)], 3.2, BRASS, 9, 4.2, .16)
    for x, y_ in ((688, 40), (956, 40), (688, 376), (956, 376)): m.screw(x, y_, 2.4, x + y_)
    x, y_ = PILE; m.well((x - 3, y_ - 3, BW + 12, BH + 10), 0, RUBBER, cut=6, lip=2.4, lipz=2.4, lipcol=PALE * .9, rough=.7, dirt=.6); mark(m, x + BW / 2, y_ + BH / 2, 34, heart, GLOW['talk'], .05); pins(m, (x + 14, y_ + BH - 5, BW - 28, 5), 10, 1, True)
    for b in (B_END, B_UNDO, B_AGAIN, B_STUCK): m.well((b[0] - 1.5, b[1] - 1.5, b[2] + 3, b[3] + 3), 0, RUBBER * .6, 5, lip=1.3, lipz=1.2)
    glass(m, (HINT[0] - 2, HINT[1] - 1, HINT[2] + 4, HINT[3] + 2), GLOW['talk'], .08, 2, lip=1.4); return m

def shape(b, cut): return lambda m: np.clip(.5 - m.sdf(b, m.X, m.Y, 1.5, cut) * S, 0, 1)
def cartridge(w, h, kind, full, plug):      # a blank card. Everything that says something is left dark for the game to fill in
    m = Metal(w, h, S, 11 + len(kind) + full, floor=(0, 0, 0)); g, body = GLOW[kind], np.array(BODY[kind], np.float32); m.H[:] = -3; cut = 9 if full else 6; bh = h - (8 if full else 7) if plug else h
    if plug: pins(m, (14 if full else 18, h - 11, w - (28 if full else 36), 10.4), 14 if full else 16, -1)
    m.plate((.4, .4, w - .8, bh - .8), 0, 5, 3.0 if full else 2.2, body * 1.2, 1, cut, .42, .75); m.paint((2.4, 2.4, w - 4.8, bh - 4.8), body * .95, .55, 0, 1, cut - 1)
    if not full:
        for x in (1.6, w - 1.6): [m.line((x - 1.2, y), (x + 1.2, y), .5, 1.6) for y in range(32, 72, 4)]
        m.well((34, 3, w - 37.5, 22.5), 2.6, body * .04, 1, 3, 1., .9, PALE * .8, .15, 0, g * .055); m.well((4, 28, w - 8, CH - 32), 2.4, np.array((.008, .010, .011)), 1.5, 3, 1., .9, PALE * .7, .15, 0, g * .022); num = (3.2, 3, 27, 22.5)
        if plug: m.well((8, CH - .5, w - 16, 11), 2.8, g * .03, 2, 0, .9, .8, PALE * .7, .15, 0, g * .10)
    else:
        for sx in (3.4, w - 3.4): m.tube([(sx, 40), (sx, 108)], 2.2, BRASS * .9, 4, 3.4, .18); m.tube([(sx, 126), (sx, 180)], 1.7, PALE * .7, 4)
        m.well((40, 6, w - 47, 27), 2.4, g * .02, 1, 4, 1.3, 1.2, PALE, .14, 0, g * .06); A = (9, 40, w - 18, 72); m.well(A, -1, np.array((.010, .012, .013)), 3, 6, 2.6, 2.4, PALE, .10, 0, g * .035)
        q, x, y = m.win(A[0], A[1], A[0] + A[2], A[1] + A[3], 0); cx, cy = A[0] + A[2] / 2, A[1] + A[3] / 2; ins = np.clip(-m.sdf(A, x, y, 3, 6) / 3, 0, 1); r = np.hypot(x - cx, y - cy); ln = np.exp(-((np.abs(r - 24)) / .45) ** 2) + np.exp(-((np.abs(r - 13)) / .4) ** 2) * .6 + np.exp(-((y - cy) / .4) ** 2) * (r > 13) * .6 + np.exp(-((x - cx) / .4) ** 2) * (r > 13) * .6      # nobody in front of the camera yet
        sheen = np.clip(1 - np.abs((x - A[0]) * .62 + (y - A[1]) - 26) / 13, 0, 1) * .05; m.E[q] += ((ln * .13 + .05 * np.exp(-(r / 34) ** 2)) * ins * (1 + .3 * np.cos(y * math.pi)))[..., None] * g + (sheen * ins)[..., None]
        for x, y in ((A[0] + 1, A[1] + 1), (A[0] + A[2] - 1, A[1] + 1), (A[0] + 1, A[1] + A[3] - 1), (A[0] + A[2] - 1, A[1] + A[3] - 1)): m.plate((x - 5, y - 5, 10, 10), 4, 3, 2, body * 1.5, cut=3); m.screw(x, y, 2, x + y)
        m.plate((18, 114.5, w - 36, 14), 5, 2, 1.6, PALE * .7, cut=4); m.well((20.5, 116, w - 41, 11), 3, g * .03, 1, 3, 0, e=g * .10, rough=.15); m.vents((7, 118, 9, 7), 3, 1); m.vents((w - 16, 118, 9, 7), 3, 1)
        m.well((8, 132, w - 16, 54), 2, np.array((.008, .010, .011)), 2, 4, 1.4, 1.2, PALE * .85, .14, 0, g * .022); num = (5, 5, 32, 29)
    # the number burns behind a thick little lens
    m.plate((num[0] - 1.6, num[1] - 1.6, num[2] + 3.2, num[3] + 3.2), 4, 3.2, 2, PALE * 1.05, 2, 5, .25); m.well(num, 3, g * .05, 2, 4, 0, e=g * .13, rough=.08); q, x, y = m.win(num[0], num[1], num[0] + num[2], num[1] + num[3], 0); k = np.clip(-m.sdf(num, x, y, 2, 4) / 2, 0, 1)
    m.E[q] += (k * (np.exp(-np.hypot((x - num[0] - num[2] / 2) / num[2], (y - num[1] - num[3] / 2) / num[3]) ** 2 * 7) * .20))[..., None] * g + (k * np.clip(1 - np.abs(y - num[1] - 3.4) / 1.6, 0, 1) * .10)[..., None]
    a = shape((.4, .4, w - .8, bh - .8), cut)(m)
    if plug: a = np.maximum(a, ((m.H > -2.2) & (m.Y > bh - 1)) * 1.)
    return m, a

def back(w, h):      # the back: a reactor in the shape of a heart, the same whichever way up the clamps are
    m = Metal(w, h, S, 29, floor=(0, 0, 0)); m.H[:] = -3; c = GLOW['talk']; cx, cy = w / 2, (h - 8) / 2; bh = h - 8; pins(m, (14, h - 11, w - 28, 10.4), 14, -1)
    m.plate((.4, .4, w - .8, bh - .8), 0, 5, 3, GUN * 2.1, 1, 9, .4); m.plate((7, 7, w - 14, bh - 14), 4, 1.6, 1.6, STEEL * .95, 1, 14, seam=2.6)
    m.greeble((14, 20, w - 28, 26), 24, 4.6, GUN * 1.2); m.greeble((14, bh - 46, w - 28, 26), 24, 4.6, GUN * 1.2)
    for sy in (-1, 1):
        for i, x in enumerate((-46, -36, 36, 46)): m.tube([(cx + x, cy + sy * 92), (cx + x, cy + sy * 66), (cx + x * .86, cy + sy * 48), (cx + x * .62, cy + sy * 34)], 3 - .4 * (i in (0, 3)), (BRASS if i in (0, 3) else PALE * .8), 6, 4 if i in (0, 3) else 0, .16)
        m.vents((cx - 19, cy + sy * 78 - 4.5, 38, 9), 11, 1.4); m.tube([(cx - 27, cy + sy * 63), (cx + 27, cy + sy * 63)], 3.6, (.05, .06, .06), 6, metal=.1, rough=.1); m.tube([(cx - 24, cy + sy * 63), (cx + 24, cy + sy * 63)], 1.6, c * .3, 8.5, metal=0, e=GLOW['them' if sy < 0 else 'talk'] * 1.0)
        for x in (-28, 28): m.plate((cx + x - 5, cy + sy * 63 - 6, 10, 12), 6, 5, 2.4, BRASS, cut=3)
    q, x, y = m.win(cx - 60, cy - 60, cx + 60, cy + 60); X, Y = x - cx, y - cy; r = np.hypot(X, Y); an = np.arctan2(Y, X)
    m.lay(q, np.where(r < 52, 6 + 5 * dome(r - 52, 5), -99), STEEL * 1.1, .34); teeth = (np.abs((an * 18 / math.pi) % 1 - .5) < .22) & (r > 44) & (r < 50); m.H[q] -= teeth * 2.2; m.C[q] = np.where(teeth[..., None], m.C[q] * .35, m.C[q])
    k = np.clip((42.5 - r) * 2, 0, 1); m.H[q] = m.H[q] * (1 - k); m.C[q] = m.C[q] * (1 - k[..., None]) + .02 * k[..., None]; m.M[q] *= 1 - k; blade = np.cos(an * 16 + r * .16); m.lay(q, np.where((r < 41), 1.5 + 2.6 * np.clip(blade, 0, 1), -99) * 1., GUN * 1.1, .4)
    d = heart(X, Y + 2.5, 47); m.lay(q, np.where(np.abs(d) < 5.0, 6 + 5.0 * np.sqrt(np.clip(1 - (d / 5) ** 2, 0, 1)), -99), PALE, .22); m.lay(q, np.where(d < -4.6, 3 + 6 * dome(d + 4.6, 13), -99), c * .06 + .004, .08, 0)
    ins = np.clip(-(d + 4.8), 0, 1); v = np.exp(-(np.hypot(X / 1.0, (Y + 1) / 1.0) / 11) ** 2) * 1.1 + .16; bolt = np.exp(-(np.abs(X + 5 * np.sin(Y * .42) * np.exp(-(Y / 22) ** 2)) / .8) ** 2) * 1.0; m.E[q] += (ins * (v + bolt))[..., None] * c + (ins * bolt * .5)[..., None]; sh = np.clip(1 - np.hypot((X + 10) / 5.5, (Y + 13) / 3), 0, 1) * ins; m.E[q] += (sh * .5)[..., None]
    for a0 in range(6): t = math.radians(30 + a0 * 60); m.ball(cx + 47 * math.cos(t), cy + 47 * math.sin(t), 3.4, BRASS, 9, ring=1)
    for x, y in ((13, 13), (w - 13, 13), (13, bh - 13), (w - 13, bh - 13)): m.screw(x, y, 3, x + y)
    a = np.maximum(shape((.4, .4, w - .8, bh - .8), 9)(m), ((m.H > -2.2) & (m.Y > bh - 1)) * 1.); return m, a

def key(w, h, light, c):      # a key cap with a lit window
    m = Metal(w, h, S, 5, floor=(0, 0, 0)); m.H[:] = -2; z = 0 if light == 'down' else 2; e = dict(off=.0, on=.14, hot=.42, down=.62)[light]; m.plate((.3, .3, w - .6, h - .6), z, 5, min(3.4, h * .16), STEEL * (1.15 if light != 'off' else .7), 3, 3, .32); i = 3.4 if h > 20 else 2.4
    m.well((i, i, w - 2 * i, h - 2 * i), z + 2.5, np.array(c) * .05, 2, 2, .8, .7, PALE * .8, .12, 0, np.array(c) * e + .004); q, x, y = m.win(i, i, w - i, h - i, 0); m.E[q] *= (1 - .5 * np.abs((y - h / 2) / (h / 2)) ** 2)[..., None]; m.E[q] += (np.clip(1 - np.abs(y - i - 2.4) / 1.6, 0, 1) * (.03 + .06 * (e > 0)))[..., None]; return m, shape((.3, .3, w - .6, h - .6), 3)(m)
def banner(w, h):
    m = Metal(w, h, S, 17, floor=(0, 0, 0)); m.plate((.4, .4, w - .8, h - .8), 0, 7, 5, STEEL, 2, 12, seam=1.8); glass(m, (12, 9, w - 24, h - 18), GLOW['talk'], .05, 4, 8, 3)
    for x in (6, w - 6): m.tube([(x, 26), (x, h - 26)], 2.6, BRASS, 6, 4, .16)
    for x in (22, w - 22):
        for y in (5, h - 5): m.screw(x, y, 1.9, x + y)
    return m, shape((.4, .4, w - .8, h - .8), 12)(m)

def finish(name, m, a=None):
    m.light(); rgb = m.small(m.out if a is None else m.out * a[..., None]); al = np.ones((*rgb.shape[:2], 1)) if a is None else m.small(a); rgb = rgb / np.maximum(al, .02); bl = sum(np.roll(rgb, d, (0, 1)) for d in ((0, 1), (0, -1), (1, 0), (-1, 0))) / 4; rgb = np.clip(rgb + (rgb - bl) * .3 * (al > .98), 0, 1); gl = np.clip(m.small(m.E.max(-1) * (1 if a is None else a))[..., 0] * .55 - .02, 0, 1); PARTS[name] = (rgb, al[..., 0], gl); store(os.path.join(OBJ, 'date_' + name + '.png'), np.dstack([rgb, al])); print('MADE', name, rgb.shape, flush=True)

finish('board', make_board())
for k in GLOW:
    finish('mini_' + k, *cartridge(CW, CH, k, False, False)); finish('full_' + k, *cartridge(FW, FH, k, True, True))
    if k != 'them': finish('hand_' + k, *cartridge(CW, HANDH, k, False, True))
finish('back', *back(FW, FH)); f = PARTS['back']; Wx, Wy = np.linspace(0, FW, BW + 1), np.linspace(0, FH, BH + 1)
def fit(a): rows = lambda v, W_: np.stack([np.average(v[int(p):int(math.ceil(q))], axis=0, weights=np.minimum(np.arange(int(p), int(math.ceil(q))) + 1, q) - np.maximum(np.arange(int(p), int(math.ceil(q))), p)) for p, q in zip(W_[:-1], W_[1:])]); return np.swapaxes(rows(np.swapaxes(rows(a, Wy), 0, 1), Wx), 0, 1)
PARTS['pile'] = (fit(f[0]), fit(f[1]), fit(f[2]) * .7); store(os.path.join(OBJ, 'date_pile.png'), np.dstack(PARTS['pile'][:2]))
for n, b, c in (('end', B_END, 'joke'), ('undo', B_UNDO, 'talk'), ('stuck', B_STUCK, 'them'), ('tab', (0, 0, TAB[2], TAB[3]), 'talk'), ('done', (0, 0, TAB[2], TAB[3]), 'them')):
    for l in ('off', 'on', 'hot', 'down'): finish(f'{n}_{l}', *key(b[2], b[3], l, GLOW[c]))
finish('banner', *banner(END[2], END[3]))

# ---------------------------------------------------------------- the pack: like assets/art.bin, and for each picture its glow as _g
OUT = []
def add(name, a): a = (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8); d = a.copy(); d[:, 1:] = a[:, 1:] - a[:, :-1]; raw = d.transpose(2, 0, 1).tobytes(); OUT.append((name.encode().ljust(24, b'\0'), a.shape[1], a.shape[0], zlib.compress(raw, 9), len(raw)))
for n, (rgb, al, gl) in PARTS.items():
    al = np.where(al < .02, 0, al); add(n, np.dstack([rgb * (al > 0)[..., None], al])); add(n + '_g', np.dstack([np.zeros((*gl.shape, 3)), gl]))
head = b'A69A' + struct.pack('<I', len(OUT)); at = len(head) + 40 * len(OUT); body = b''
for n, w, h, z, raw in OUT: head += n + struct.pack('<HHIII', w, h, 0, at + len(body), raw); body += z
open(os.path.join(ROOT, 'assets', 'dates.bin'), 'wb').write(head + body)
bx = lambda n, b: f'static const Box {n} = {{{", ".join(map(str, b))}}};\n'
t = '// Written by tools/board.py: where everything is on the board, in pixels of the 960 x 540 picture.\n#pragma once\n' + f'static const int CW = {CW}, CH = {CH}, HANDH = {HANDH}, STEPX = {STEPX}, GX = {GX}, HANDY = {HANDY}, FW = {FW}, FH = {FH}, BW = {BW}, BH = {BH}, PILEX = {PILE[0]}, PILEY = {PILE[1]}, TABX = {TAB[0]}, TABY = {TAB[1]}, TABW = {TAB[2]}, TABH = {TAB[3]}, TABSTEP = {TAB[4]};\nstatic const int ROWY[4] = {{{", ".join(map(str, ROWY))}}};\n' + bx('INFO', INFO) + bx('HINT', HINT) + bx('B_ENDR', B_END) + bx('B_UNDO', B_UNDO) + bx('B_AGAIN', B_AGAIN) + bx('B_STUCK', B_STUCK) + bx('ENDBOX', END)
open(os.path.join(ROOT, 'src', 'dates', 'board.h'), 'w', newline='\n').write(t)
# one sheet with the blank cards, four screen pixels per pixel, for looking at
bg = np.array((.055, .06, .062)); sh = np.zeros((FH + 24, 12 + (FW + 12) * 5, 3)) + bg
for i, n in enumerate(('full_talk', 'full_arg', 'full_joke', 'full_them', 'back')): rgb, al, _ = PARTS[n]; x = 12 + i * (FW + 12); sh[12:12 + FH, x:x + FW] = sh[12:12 + FH, x:x + FW] * (1 - al[..., None]) + rgb * al[..., None]
store(os.path.join(OBJ, 'date_cards.png'), np.repeat(np.repeat(sh, 3, 0), 3, 1)); print('BOARD OK', len(head + body))
