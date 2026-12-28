# Eight ideas for the host, Chip Sterling: goochie picks one. 1 is chip.py, the others are here.
#   blender -b -P tools/chips.py -- [draft] [fox zoltar tin half nut toupee signal dummy] [broken]   -> obj/raw/chips_<name>[_broken].png, then tools/chips_sheet.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from clay_new import pressed, newmat
from hands import reach
import chip as C1
BRASS, BRASS1, NOIR, STEEL = '#b8862c', '#6a4a24', '#140a0c', '#b4bac2'
metal = dict(skin=0, wet=.75)

# ---- parts everybody shares
def torso(suit, w=.76, y=.60, r=.29, belly=(.86, .82, .47)): Zt([(-w, y, -.04), (0, y + .20, -.08), (w, y, -.04)], [r, r - .02, r], suit, .08, skin=.6); Zb((0, .05, 0), belly, suit, .1, skin=.6)
def shirt(col, buttons=None, w=.27):
    Zb((0, .42, .34), (w, .52, .17), col, .02, skin=.3)
    if buttons: [Zb((0, y, .515 - abs(y - .42) * .12), .026, buttons, .008, skin=0, wet=.8) for y in (.50, .28, .06)]
PEAK = [(.10, .92), (.36, 1.0), (.62, .66), (.44, .56), (.50, .40), (.08, -.25)]; NOTCH = [(.09, .92), (.32, 1.02), (.50, .84), (.40, .74), (.58, .70), (.42, .30), (.07, -.25)]; SHAWL = [(.12, .92), (.30, 1.0), (.42, .72), (.40, .36), (.22, .02), (.06, -.25)]
def lapels(col, shape=PEAK, lift=.28, t=.04): [Zp([(s * x, y) for x, y in shape], t, col, (0, 0, .25), k=.018, skin=.5, bow=lambda x, y: lift - .34 * x * x - .10 * np.abs(y - .3)) for s in (-1, 1)]
def bow(col, col1, y=.84, z=.54, big=1.):
    for s in (-1, 1): Zp([(0, .035 * big), (s * .10 * big, .06 * big), (s * .30 * big, .15 * big), (s * .34 * big, .02 * big), (s * .30 * big, -.13 * big), (s * .10 * big, -.05 * big), (0, -.03 * big)], .05, col, (0, y, z), k=.012, skin=.4, wet=.2)
    Zb((0, y, z + .05), (.065, .075, .05), col1, .01, skin=.3, wet=.2)
def bellows(h=6, a=BRASS, b=BRASS1, r=.15):
    for i in range(h): Zr((0, .90 + i * .062, -.02), r, .037, a if i % 2 == 0 else b, .008, (90, 0, 0), **metal)
    for s, h_ in ((-1, '#a82a2a'), (1, '#2a4a8a')): Zt([(s * (r + .02), .90, .10), (s * (r + .08), 1.04, .12), (s * (r + .01), 1.22, .10)], .016, h_, .006, skin=0, wet=.5)
def mic(top=(.36, 1.20, .80), head='#2a2a30'):
    a, b = np.array((.71, .30, .87)), np.array((.52, .80, .86)); c = np.array(top); e = (c - b) / np.linalg.norm(c - b)
    Zt([a, b, c], [.019, .018, .018], '#c8ccd2', .008, 2, skin=0, wet=.95); Zt([c, c + e * .075], [.040, .036], head, .008, 1, skin=0, wet=.5); Zr(c, .038, .010, BRASS, .004, (70, 0, 20), **metal)
def right(suit, hc, cuff, **o): reach(1, [(.80, .56, .0), (1.06, .14, .24), (.84, .36, .52)], [.2, .18, .13], suit, (-.1, .08, 1), (-.9, .44, 0), hc, 'grip', 1.08, cuff=cuff, grab=((.62, .56, .86), (0, .2, .11)), **{**dict(skin=.4), **o})
def left(suit, hc, cuff, pose, d=(.16, .95, .12), face=(-.25, .10, 1), at=(.93, .64, .50), elbow=(1.02, .18, .24), r=(.2, .18, .13), size=1.08, **o): reach(-1, [(.80, .56, .0), elbow, at], list(r), suit, d, face, hc, pose, size, cuff=cuff, **{**dict(skin=.4), **o})
def band(T, r, n, col='#fbf6e6', line='#8a7a66', w=.92, thin=1.):          # one straight row of perfect teeth
    x = [p[0] for p in T]; Zt(T, r, col, .004, 6, flat=.55, skin=0, wet=.85); m = max(r)
    [Zt([(v, np.interp(v, x, [p[1] for p in T]) + d, np.interp(v, x, [p[2] for p in T]) + m * .40) for d in (m, -m)], .0065 * thin, line, .004, 1, op='paint', skin=0) for v in np.linspace(x[0] * w, x[-1] * w, n)]
def mouth(P, g, lip, n=9, lower=True, r=.034, teeth='#fbf6e6'):            # P: five points of the smile's upper edge, g: how far open
    Zt([(x, y - g * .4, z - .01) for x, y, z in P], [.030, .036 + g, .040 + g, .036 + g, .030], lip, .02, 5, skin=.2, wet=.3)
    [Zt([(x * .96, y - g * .4, z + dz) for x, y, z in P], [.012, .018 + g, .020 + g, .018 + g, .012], NOIR, .008, 5, op='cut', skin=0) for dz in (.045, 0, -.05)]
    band([(x * .93, y + .012, z - .012) for x, y, z in P], [r * .6, r * .92, r, r * .92, r * .6], n, teeth, w=.80)
    if lower: band([(x * .85, y - g * 1.75 + .010, z - .02) for x, y, z in P], [r * .36, r * .66, r * .70, r * .66, r * .36], n - 1, teeth, w=.72)
def slots(pts, jaw, r=.015): [Zt([land((s * x, y + jaw * w, 0), (0, 0, 1)) for x, y, w in pts], r, NOIR, .006, 2, op='cut', skin=0) for s in (-1, 1)]
SLOT = ((.225, -.16, 0), (.232, -.20, .3), (.235, -.24, .5), (.234, -.28, .7), (.230, -.32, .9), (.222, -.36, 1), (.210, -.40, 1))
def eye(m, s, B, p, r, iris, lid, **o):
    q = Mood(m.name); q.lx, q.ly, q.up, q.low, q.slant = m.lx, m.ly, m.up, m.low, m.slant
    if B: q.up = (.72, .06)[s > 0]; q.lx, q.ly = ((-.36, .30), (.38, -.24))[s > 0]; q.low = -.82
    Zeye((s * p[0], p[1], p[2]), r, iris, lid, q, s, **{**dict(white='#f4efe0', pupil=(.30, .30), ir=.60, fat=1.17, skin=.2), **o})
def line(P, r=.006, col=NOIR, d=(0, 0, 1), op='cut'): Zt([land((x, y, 0), d) for x, y in P], r, col, .004, 4, op=op, skin=0)
def sparks(p, seed, n=8, size=.30):                                        # short arcs that jump out of a loose contact
    q = random.Random(seed)
    for i in range(n):
        a = i / n * 6.28 + q.uniform(-.3, .3); l = size * q.uniform(.35, 1.1); P = [np.array(p, float)]; e = np.array((math.cos(a), math.sin(a), q.uniform(.1, .5)))
        for j in range(4): P.append(P[-1] + e * l / 4 + np.array([q.uniform(-1, 1) for _ in range(3)]) * l * .15)
        for w, u, v in zip((.0145, .0125, .0105, .0095), P[:-1], P[1:]): Zt([u, v], w, ('#ffd27a', '#fff0c8')[i % 2], .003, 1, skin=0, wet=2.6)
        if i % 2: Zb(P[-1] + e * .06, .013, '#ffb040', .003, skin=0, wet=2.8)
def only(col, f):                                                          # paint, but only on clay of this color: no stripes over hands or lapels
    old = W.C.copy(); f(); miss = np.abs(old[..., :3] - np.array(lin(col), np.float32)).sum(-1) > .04; W.C[miss] = old[miss]
def heart(x, y, z, s, col, wet, t=.12): Zp([(math.sin(a) ** 3 * s, (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) / 16 * s) for a in np.linspace(0, 6.283, 40, endpoint=False)], t, col, (x, y, z), k=.006, rnd=.004, op='paint', skin=0, wet=wet)
def tuft(P, r, col, k=.014, **o): Zt(P, r, col, k, 5, **{**dict(skin=.35, wet=.3), **o})

# ---- 2 the silver fox: the elegant one. Long tanned face, silver hair, brown suit with a wide patterned tie, and a crack in the paint
def fox(m, B):
    sk, sk1, sk2, suit, lap, hair, hair1 = '#c08256', '#cf9468', '#95593a', '#5d3d2a', '#7a5238', '#c9ccd0', '#8f959e'
    left(suit, sk, '#e8dcc0', 'point', d=(.10, .97, .10)); right(suit, sk, '#e8dcc0'); torso(suit, .72, .60, .27, (.80, .82, .45)); shirt('#e8dcc0'); lapels(lap, NOTCH)
    for s in (-1, 1): Zp([(s * .01, .02), (s * .20, .12), (s * .30, -.14), (s * .10, -.13)], .03, '#f0e6cc', (0, .90, .47), (-8, 0, 0), k=.01, skin=.3)
    Zp([(-.05, 0), (.05, 0), (.13, -.55), (.12, -1), (-.12, -1), (-.13, -.55)], .035, '#b5682a', (0, .80, .545), (3, 0, 0), k=.01, skin=.3); Zp([(-.085, .06), (.085, .06), (.055, -.09), (-.055, -.09)], .05, '#c47a34', (0, .84, .55), k=.01, skin=.3)
    def stripes(): [Zt([(-.16, .66 - i * .13 - .06, z), (.16, .66 - i * .13 + .06, z)], .024, ('#efd9a0', '#5a2a1c')[i % 2], .004, 1, op='paint', skin=0) for i in range(6) for z in (.54, .575, .61)]
    only('#b5682a', stripes)
    Zp([(-.11, 0), (.11, 0), (.10, .09), (.04, .06), (0, .12), (-.05, .06)], .025, '#d88a3a', (.50, .47, .42), (0, 22, 4), k=.01, skin=.3); bellows(6, r=.14); jaw = -.02 - .08 * m.open - .06 * B
    def head():
        Zb((0, .17, -.05), (.37, .49, .43), sk, .08, skin=.35); Zb((0, -.12, .06), (.315, .36, .34), sk, .09, skin=.35); Zb((0, -.33 + jaw, .16), (.225, .20, .23), sk, .06, skin=.3); Zb((0, -.47 + jaw, .27), (.125, .10, .11), sk1, .05, skin=.3); Zb((0, -.47 + jaw, .385), (.012, .04, .03), None, .02, op='cut')
        slots([(x * .95, y - .04, w) for x, y, w in SLOT], jaw)
        for s in (-1, 1):
            Zb((s * .385, .06, -.02), (.055, .135, .09), sk1, .03, (0, 0, -s * 8), skin=.3); Zb((s * .42, .06, .03), (.03, .075, .05), sk2, .02, op='cut', skin=0)
            Zb((s * .215, .0, .29), (.11, .065, .09), sk1, .06, skin=.3); Zt([land((s * x, y, 0), (0, 0, 1)) for x, y in ((.085, .0), (.16, -.07), (.205, -.15), (.215, -.22))], .009, sk2, .022, 4, op='cut', skin=.2)
            [Zt([land((s * .285, .14 + dy * .3, 0), (s * .5, 0, 1)), land((s * .335, .14 + dy, 0), (s * .7, 0, 1))], .007, sk2, .008, 2, op='cut', skin=0) for dy in (-.05, 0, .05)]
        [Zt([land((x, y + .008 * math.sin(x * 20), 0), (0, 0, 1)) for x in np.linspace(-w, w, 7)], .009, sk2, .014, 3, op='cut', skin=0) for y, w in ((.40, .17), (.445, .13))]
        c = .055; g = .030 + .055 * m.open; mouth([(-.165, -.20 + c, .33), (-.09, -.235, .395), (0, -.245, .415), (.09, -.235, .395), (.165, -.20 + c, .33)], g, '#94503c', 9, B or m.open > .5, .030)
        Zt([(0, .23, .34), (0, .10, .45), (0, .0, .515)], [.040, .048, .054], sk1, .035, skin=.3); [Zb((s * .048, -.012, .465), (.036, .032, .04), sk1, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            m.up, m.slant = .20, -9; eye(m, s, B, (.165, .145, .315), .098, '#5b8fa8', sk2)
            h = .285 + .06 * (B and s < 0); Zt([(s * .065, h, .405), (s * .17, h + .045, .395), (s * .285, h - .02, .29)], [.026, .034, .014], hair1, .012, 4, skin=.4)
        for i in range(17):                             # combed back from a parting, every strand where it belongs
            a = (i - 8) / 8; x = a * .335; b = 1 if x > .13 else -1; up = .05 * math.exp(-((x + .02) / .16) ** 2); tuft([(x * .95, .415 - .06 * a * a, .315 - .15 * a * a), (x * 1.0 + b * .035, .555 + up - .09 * a * a, .30 - .17 * a * a), (x + b * .05, .60 + up - .12 * a * a, .02), (x * .9, .42, -.34)], [.036, .058, .070, .07], hair if i % 4 != 1 else hair1, .010)
        for s in (-1, 1): tuft([(s * .355, .36, .13), (s * .385, .22, .10), (s * .365, .08, .13)], [.065, .05, .022], hair1, .02)
        line([(.27, .33), (.235, .26), (.262, .20)] if not B else [(.10, .47), (.15, .38), (.12, .31)], .006); line([(-.235, -.03), (-.21, -.09), (-.245, -.13), (-.225, -.19)], .0055)
        if B: Zp([(-.09, -.07), (.06, -.10), (.10, .05), (-.02, .09)], .012, sk1, (-.33, .02, .40), (0, -58, 20), k=.004, rnd=.006, skin=.2); Zb((-.235, -.05, .30), (.085, .09, .08), BRASS1, .006, **metal); Zr((-.235, -.05, .375), .045, .014, BRASS, .004, (0, -25, 0), **metal)
    Zin((0, 1.70, .06), head, turn=-9 if B else 7, nod=2, tilt=11 if B else -5, s=1.12)
    if B: sparks((-.33, 1.60, .52), 3)

# ---- 3 the fortune teller: turban, curled mustache, wide sleeves and a crystal ball
def zoltar(m, B):
    sk, sk1, sk2, robe, vest, sash, hair = '#cf9468', '#dfa87c', '#96583a', '#4a2560', '#a8352f', '#d9a53a', '#241a1c'
    left(robe, sk, sash, 'claw', d=(-.80, -.04, .42), face=(.02, -1, .22), at=(.93, .97, .52), elbow=(1.08, .42, .20), r=(.21, .22, .15), size=1.10); right(robe, sk, sash)
    torso(robe, .74, .60, .28); shirt('#e6d6b8', sash)
    for s in (-1, 1):
        Zp([(s * .13, .90), (s * .46, .86), (s * .60, .55), (s * .56, -.25), (s * .22, -.25), (s * .16, .3)], .05, vest, (0, 0, .24), k=.018, skin=.5, bow=lambda x, y: .28 - .34 * x * x - .10 * np.abs(y - .3))
        Zt([land((s * x, y, 0), (0, 0, 1)) for x, y in ((.15, .84), (.17, .55), (.18, .3), (.22, .02))], .020, sash, .006, 4, **metal); Zr((s * .37, .42, land((s * .37, .42, 0), (0, 0, 1))[2]), .06, .012, sash, .004, (0, s * 14, 0), **metal)
    for i in range(9): a = (i - 4) / 4; Zb((a * .30, .80 - .22 * (1 - a * a), .50 + .05 * (1 - a * a)), .034, sash, .004, **metal)
    Zb((0, .53, .575), (.055, .07, .035), '#2f9a7a', .006, skin=0, wet=1); bellows(6); jaw = -.03 - .09 * m.open - .05 * B
    b = (-.50, .37, .74); Zr((b[0], b[1] - .20, b[2]), .17, .05, BRASS, .008, (90, 0, 0), **metal); Zb(b, .235, '#7fc3cf', .006, skin=0, wet=.98); heart(b[0], b[1] - .01, b[2] + .2, .125, '#d0457a', .98)
    def head():
        Zb((0, .13, -.04), (.40, .48, .43), sk, .08, skin=.35); Zb((0, -.12, .08), (.33, .32, .33), sk, .09, skin=.35); Zb((0, -.29 + jaw, .15), (.26, .19, .24), sk, .05, skin=.3); slots(SLOT, jaw)
        for s in (-1, 1):
            Zb((s * .40, .06, -.02), (.06, .13, .09), sk1, .03, (0, 0, -s * 8), skin=.3); Zr((s * .435, -.13, .02), .062, .014, sash, .004, (0, s * 40, 0), **metal); Zb((s * .23, -.01, .30), (.11, .075, .09), sk1, .05, skin=.3)
        g = .035 + .055 * m.open; mouth([(-.17, -.17, .345), (-.09, -.205, .405), (0, -.215, .425), (.09, -.205, .405), (.17, -.17, .345)], g, '#8c3a34', 9, True, .031)
        Zt([(0, .20, .36), (0, .10, .47), (0, .0, .53)], [.045, .058, .058], sk1, .035, skin=.3); [Zb((s * .052, -.005, .47), (.038, .034, .04), sk1, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            Zb((s * .175, .135, .325), (.145, .118, .10), '#3a2230', .03, skin=.1); m.up, m.slant = .34, 9; eye(m, s, B, (.175, .145, .335), .108, '#4fae6a', '#7a4a6a')
            h = .32 + .06 * (B and s < 0); Zt([(s * .055, h - .03, .425), (s * .17, h + .075, .40), (s * .27, h + .065, .32), (s * .34, h - .01, .24)], [.030, .036, .026, .010], hair, .012, 4, skin=.4, wet=.3)
            Zt([(s * .02, -.105, .475), (s * .12, -.125, .455), (s * .24, -.125, .40), (s * .345, -.05, .36), (s * .365, .03, .36), (s * .315, .045, .375), (s * .305, .0, .385)], [.034, .040, .032, .022, .017, .014, .012], hair, .010, 5, skin=.3, wet=.5)
        tuft([(0, -.37 + jaw, .36), (0, -.47 + jaw, .41), (.015, -.60 + jaw, .42)], [.075, .060, .010], hair, .02, wet=.5)
        # the turban: one long cloth, wound five times
        Zb((0, .52, -.05), (.37, .28, .40), '#e6d6b8', .05, skin=.3)
        for i, (y, R, t) in enumerate(((.37, .375, 9), (.45, .385, -10), (.54, .355, 8), (.63, .285, -9), (.70, .185, 7))): Zr((0, y, -.03), R, .088, ('#e6d6b8', '#d8c29a')[i % 2], .012, (90 + (5 if i % 2 else -4), 0, 0) if False else (90, 0, 0), sy=1.06, skin=.4)
        for s, y in ((-1, .30), (1, .30)): tuft([(s * .06, .60, .44), (s * .24, .50, .40), (s * .40, .36, .16)], [.05, .075, .06], '#efe2c6', .012, wet=0)
        Zb((0, .53, .47), (.075, .10, .05), BRASS, .008, **metal); Zb((0, .53, .505), (.050, .072, .045), '#c42a4a', .006, skin=0, wet=1)
        for i, (x, l) in enumerate(((-.05, .20), (.05, .20), (0, .29))): Zt([(0, .62, .44), (x * .7, .62 + l * .6, .42), (x * 1.6, .62 + l, .36)], [.018, .034, .010], ('#2f9a7a', '#2f9a7a', '#d9a53a')[i], .008, 4, flat=.5, skin=.2, wet=.4)
    Zin((0, 1.62, .06), head, turn=-13 if B else 7, nod=5, tilt=12 if B else 4, s=1.10)
    if B: sparks((.34, 1.08, .40), 5)

# ---- 4 the tin toy: printed enamel, lamps for eyes, teeth like piano keys, a key to wind him up
def tin(m, B):
    cream, red, red1, blue, hair, steel = '#e2cfa4', '#b4312c', '#7c1f22', '#2d6a86', '#2a2224', STEEL; e = dict(skin=.12, wet=.42)
    left(steel, steel, red, 'flat', d=(.12, .97, .08), r=(.15, .13, .115), **e); right(steel, steel, red, **e)
    for s in (-1, 1):
        for P in ([(.86, .40, .06), (1.0, .22, .20)],): [Zr((s * (P[0][0] + (P[1][0] - P[0][0]) * t), P[0][1] + (P[1][1] - P[0][1]) * t, P[0][2] + (P[1][2] - P[0][2]) * t), .155, .03, BRASS, .006, (52, s * 30, 0), **metal) for t in (0, .5, 1)]
        Zb((s * .78, .60, 0), (.25, .24, .25), red, .01, **e); Zb((s * .80, .62, .22), .04, BRASS, .006, **metal)
    Zx((0, .28, 0), (.72, .56, .42), red, .02, rnd=.20, **e); Zx((0, .30, .40), (.27, .60, .06), cream, .008, rnd=.03, **e)
    for s in (-1, 1): Zp([(s * .06, .84), (s * .30, .84), (s * .52, .56), (s * .36, .50), (s * .40, .38), (s * .06, -.2)], .022, blue, (0, 0, .455), k=.006, rnd=.012, **e); [Zb((s * .60, y, .40), .024, BRASS, .004, **metal) for y in (.70, .40, .10)]
    [Zb((0, y, .485), (.045, .045, .03), h, .004, skin=0, wet=1.35) for y, h in ((.46, '#e8a030'), (.26, '#d8443a'), (.06, '#4aa86a'))]; bow('#e0a02c', '#c07a1c', .74, .50, .92); bellows(6, steel, '#6a7078'); jaw = -.01 - .08 * m.open - .06 * B
    def head():
        Zx((0, .16, 0), (.405, .37, .35), cream, .02, rnd=.13, **e); Zx((0, -.33 + jaw, .02), (.33, .15, .32), cream, .012, rnd=.07, **e); Zx((0, -.20, .0), (.27, .16, .27), NOIR, .01, rnd=.03, skin=0)
        g = max(.0, -jaw - .02); T = lambda y: [(-.27, y, .27), (-.15, y, .325), (0, y, .34), (.15, y, .325), (.27, y, .27)]
        for i in range(8): x = (i - 3.5) * .068; z = .335 - x * x * .9; Zx((x, -.200 + x * x * .7, z), (.030, .058, .022), '#fff6dc', .004, (0, x * 70, 0), rnd=.012, skin=0, wet=.9); Zx((x, -.205 + jaw + x * x * .5, z - .015), (.028, .045, .02), '#f0e2bc', .004, (0, x * 70, 0), rnd=.010, skin=0, wet=.9)
        Zt([(-.345, -.02, .27), (-.31, -.075, .30), (-.17, -.125, .35), (0, -.14, .365), (.17, -.125, .35), (.31, -.075, .30), (.345, -.02, .27)], .020, red, .006, 4, **e)
        for s in (-1, 1):
            Zb((s * .225, -.02, .33), (.075, .075, .06), '#d9705c', .03, op='paint', skin=0, wet=.42); Zt([(s * .37, -.10, .02), (s * .455, -.10, .02)], .085, BRASS, .008, 1, **metal); Zt([(s * .42, -.10, .10), (s * .325, -.33 + jaw, .16)], .022, steel, .006, 1, **metal)
            [Zb((s * x, y, .345 - .0), .018, BRASS, .004, **metal) for x, y in ((.335, .41), (.335, -.055))]
            Zr((s * .175, .17, .345), .128, .030, BRASS, .006, **metal); m.up, m.slant = .36, 2; eye(m, s, B, (.175, .17, .315), .125, '#e59a2a', red1, fat=1.10, ir=.62, white='#fff0c8', skin=0, wet=.42)
            h = .345 + .05 * (B and s < 0); Zt([land((s * .07, h, 0), (0, 0, 1)), land((s * .18, h + .045, 0), (0, 0, 1)), land((s * .30, h + .005, 0), (0, 0, 1))], [.020, .026, .012], hair, .006, 4, skin=0, wet=.42)
        Zt([(0, .16, .34), (0, .02, .44)], [.028, .052], red, .010, 1, **e)
        # the hair is only pressed tin, with one wave
        Zx((0, .45, -.03), (.415, .13, .345), hair, .010, rnd=.11, **e); tuft([(-.34, .47, .25), (-.12, .60, .30), (.12, .58, .32), (.31, .44, .29)], [.05, .105, .10, .035], hair, .02, skin=.1, wet=.45); [Zt([(x - .06, .50, .40 - abs(x) * .1), (x, .62, .36), (x + .03, .66, .20)], .010, '#5a4a48', .006, 3, op='paint', skin=0, wet=.45) for x in (-.14, 0, .14)]
        Zt([(.0, .60, -.02), (0, .80, -.02)], .016, steel, .006, 1, **metal); [Zr((0, .66 + i * .04, -.02), .04, .012, BRASS, .004, (90, 0, 0), **metal) for i in range(3)]; Zb((0, .83, -.02), .045, '#e0453a', .006, skin=0, wet=1.5 if not B else 2.6)
        # the key sits where an ear would be
        Zt([(-.44, .12, -.02), (-.56, .12, -.02)], .026, BRASS, .006, 1, **metal); [Zr((-.60, .12 + d, -.02), .068, .022, BRASS, .008, (0, 25, 0), **metal) for d in (.075, -.075)]
        Zt([(.40, .12, -.02), (.455, .12, -.02)], .07, red, .008, 1, **e)
    Zin((0, 1.64, .02), head, turn=-13 if B else -7, nod=2, tilt=13 if B else -4, s=1.12)
    if B: sparks((-.26, 1.20, .42), 8); sparks((.46, 1.62, .34), 2, 5, .2)

# ---- 5 half a face: on one side still the star, on the other the machine
def half(m, B):
    BRASS, BRASS1 = '#cf9a3a', '#94652c'; sk, sk1, sk2, suit, lap, hair, hair1 = '#c98a62', '#d99e76', '#9a5a3e', '#6a1c34', '#1e1518', '#3a2620', '#5e3e30'
    left(suit, sk, '#e6dcc8', 'ok', d=(.10, .97, .12), at=(.88, .64, .50)); right(suit, BRASS, '#e6dcc8', skin=0, wet=.7); torso(suit); shirt('#e6dcc8', '#1c1418'); lapels(lap, SHAWL); bow('#1e1518', '#3a2a2e'); bellows(6); jaw = -.02 - .09 * m.open - .06 * B
    def head():
        Zb((0, .13, -.04), (.41, .50, .44), sk, .08, skin=.35); Zb((0, -.12, .08), (.35, .32, .33), sk, .09, skin=.35); Zb((0, -.31 + jaw, .16), (.27, .20, .25), sk, .05, skin=.3); Zb((0, -.42 + jaw, .29), (.13, .10, .11), sk1, .05, skin=.3)
        Zb((-.43, .08, -.02), (.065, .13, .09), sk1, .03, (0, 0, 8), skin=.3); Zb((-.47, .08, .03), (.03, .07, .05), sk2, .02, op='cut', skin=0); Zb((-.23, -.02, .30), (.12, .09, .09), sk1, .05, skin=.3); Zt([(0, .20, .36), (0, .08, .46), (0, -.01, .50)], [.045, .056, .064], sk1, .035, skin=.3); Zb((-.052, -.015, .455), (.04, .035, .04), sk1, .02, skin=.3)
        # everything right of the nose is gone, and what is under it is polished
        Zp([(.05, .40), (.10, .30), (.045, .20), (.075, .08), (.035, -.02), (.09, -.10), (.05, -.20), (.10, -.30), (.05, -.42), (.07, -.56), (.80, -.56), (.80, .46), (.30, .44)], .5, None, (0, 0, .44), k=.012, rnd=.01, op='cut')
        Zb((.02, .14, -.05), (.355, .46, .40), BRASS, .008, **metal); Zb((.02, -.10, .03), (.29, .24, .30), BRASS1, .008, **metal); Zb((.03, -.31 + jaw, .12), (.225, .155, .22), BRASS, .008, **metal); Zb((.05, -.41 + jaw, .25), (.10, .075, .09), BRASS, .02, **metal)
        Zt([(.05, .30, .335), (.17, .325, .31), (.30, .27, .20)], [.03, .036, .025], BRASS, .015, 4, **metal); Zt([(.09, .0, .33), (.22, -.035, .29), (.32, -.01, .17)], [.03, .040, .03], BRASS, .015, 4, **metal); Zb((.045, .03, .355), (.035, .07, .05), NOIR, .008, op='cut', skin=0)
        g = .038 + .055 * m.open; Zt([(x, y - g * .4, .275 - x * x * 1.6) for x, y in ((-.02, -.185), (.10, -.18), (.22, -.15))], [.035 + g, .035 + g, .03 + g * .5], NOIR, .01, 4, skin=0)
        P = [(-.19, -.14, .335), (-.11, -.175, .405), (-.01, -.19, .425)]; Zt([(x, y - g * .4, z - .01) for x, y, z in P], [.030, .034 + g, .036 + g], '#a4483c', .015, 5, skin=.2, wet=.3); [Zt([(x * .96, y - g * .4, z + dz) for x, y, z in P], [.012, .017 + g, .018 + g], NOIR, .008, 5, op='cut', skin=0) for dz in (.045, 0, -.05)]
        band([(-.175, -.13, .32), (-.11, -.163, .39), (0, -.178, .41), (.11, -.165, .375), (.215, -.135, .30)], [.020, .031, .035, .034, .028], 11, w=.88); band([(-.16, -.15 - g * 1.75, .31), (-.10, -.175 - g * 1.75, .375), (0, -.185 - g * 1.75, .395), (.10, -.175 - g * 1.75, .365), (.19, -.15 - g * 1.75, .30)], [.012, .024, .027, .027, .02], 10, '#f2ead4', w=.86)
        m.up, m.slant = .36, 2; eye(m, -1, B, (.175, .145, .325), .115, '#3f86b8', sk2); q = Mood('idle'); q.lx, q.ly = (.38, -.24) if B else (m.lx, m.ly); Zeye((.175, .145, .30), .118, '#c43a2a', sk2, q, 1, white='#f4efe0', lids=False); Zr((.175, .145, .335), .122, .022, STEEL, .006, **metal)
        h = .30 + .06 * B; Zt([(-.07, h + .035, .415), (-.19, h + .075, .40), (-.31, h, .29)], [.034, .042, .018], hair, .012, 4, skin=.4)
        for x, y, z, R, ry in ((.27, -.135, .235, .058, 48), (.335, .10, .13, .075, 66)):      # cogs and the rod that works the jaw
            d = (math.sin(math.radians(ry)), 0, math.cos(math.radians(ry))); p = np.array(land((x, y, z), d, .4)) + np.array(d) * .012; Zr(p, R, .017, '#d8a840', .004, (0, ry, 0), **metal); Zb(p, .024, STEEL, .004, **metal); u = np.array((d[2], 0, -d[0]))
            for j in range(9): a = j / 9 * 6.28; Zb(p + (u * math.cos(a) + np.array((0, 1, 0)) * math.sin(a)) * (R + .020), .015, '#d8a840', .004, **metal)
        Zt([(.33, -.02, .20), (.255, -.30 + jaw, .235)], .016, STEEL, .005, 1, **metal); [Zb((x, y, land((x, y, 0), (0, 0, 1))[2]), .017, STEEL, .004, **metal) for x, y in ((.12, .40), (.24, .36), (.12, -.38 + jaw))]
        for i in range(15): a = (i - 7) / 7; x = a * .36; tuft([(x * .92 - .03, .42 - .05 * a * a, .335 - .16 * a * a), (x * .98 - .07, .62 - .09 * a * a, .30 - .16 * a * a), (x - .05, .68 - .12 * a * a, .02), (x * .9, .48, -.34)], [.045, .078, .085, .08], hair1 if i in (3, 9) else hair)
        tuft([(-.40, .34, .12), (-.43, .18, .06), (-.42, .06, .10)], [.08, .06, .025], hair, .02)
        for i, h_ in enumerate(('#c83232', '#e0b030', '#3a7ac0')): Zt([(.33 + i * .012, .32, .05), (.42 + .02 * i, .10 + .02 * i, .02 - .03 * i), (.34, -.18, -.02)], .013, h_, .004, 5, skin=0, wet=.5)
    Zin((0, 1.64, .06), head, turn=-18 if B else -15, nod=2, tilt=12 if B else -4, s=1.13)
    if B: sparks((.26, 1.84, .46), 4, 8, .28)

# ---- 6 the nutcracker: turned and carved from wood, with a jaw like a drawer
def nut(m, B):
    wood, wood1, wood2, coat, coat1, gold, hair = '#c98f58', '#dba56c', '#7c4a28', '#a32a2c', '#24364e', '#d6a236', '#1f1a20'
    left(coat, wood, gold, 'peace', d=(.12, .97, .08)); right(coat, wood, gold); torso(coat, .74, .60, .27); Zp([(-.30, .84), (.30, .84), (.22, -.3), (-.22, -.3)], .04, coat1, (0, 0, .24), k=.012, skin=.4, bow=lambda x, y: .29 - .34 * x * x - .10 * np.abs(y - .3))
    for i in range(4):
        y = .62 - i * .19; w = .27 - i * .02; Zt([land((x, y + .03 * abs(x) / w, 0), (0, 0, 1)) for x in np.linspace(-w, w, 9)], .022, gold, .005, 3, **metal); [Zb(land((s * w, y + .03, 0), (0, 0, 1)), .040, gold, .006, **metal) for s in (-1, 1)]
    for s in (-1, 1):
        Zb((s * .78, .80, .0), (.25, .075, .23), gold, .01, (0, 0, -s * 14), **metal); [Zt([(s * (.78 + .23 * math.sin(a)), .78 - abs(math.sin(a)) * .06, .23 * math.cos(a)), (s * (.79 + .26 * math.sin(a)), .62 - abs(math.sin(a)) * .06, .255 * math.cos(a) + .015)], [.024, .020], gold, .006, 1, **metal) for a in np.linspace(-.9, 1.5, 9)]
    Zr((0, .885, -.01), .21, .055, gold, .008, (90, 0, 0), **metal); Zt([(0, .88, -.03), (0, 1.3, -.03)], .15, wood2, .01, 1, skin=.4); jaw = -.02 - .16 * m.open - .06 * B
    def head():
        Zx((0, .10, -.02), (.40, .47, .37), wood, .03, rnd=.24, skin=.5); Zx((0, -.36, .06), (.36, .16, .33), wood, .05, rnd=.10, skin=.5)
        Zx((0, -.34, .20), (.205, .235, .30), NOIR, .006, rnd=.02, op='cut', skin=0)                                          # the drawer
        Zx((0, -.40 + jaw, .14), (.185, .13, .275), wood1, .006, rnd=.030, skin=.5); [Zx((x, -.262 + jaw, .385 - .3 * x * x), (.026, .034, .018), '#f4ead0', .003, rnd=.008, skin=0, wet=.7) for x in np.linspace(-.145, .145, 6)]
        [Zx((x, -.135, .345 - .3 * x * x), (.0240, .052, .022), '#fbf4e0', .003, rnd=.008, skin=0, wet=.8) for x in np.linspace(-.165, .165, 6)]; Zt([(-.20, -.085, .335), (0, -.085, .365), (.20, -.085, .335)], .017, '#a8352f', .006, 4, skin=.1, wet=.4)
        for s in (-1, 1):
            Zb((s * .27, -.05, .29), (.085, .085, .10), '#c8463a', .012, op='paint', skin=.2); Zb((s * .385, .06, .0), (.05, .11, .085), wood1, .02, skin=.4); Zt([(s * .34, -.30, .14), (s * .385, -.30, .14)], .055, BRASS, .006, 1, **metal)
            m.up, m.slant = .50, 2; Zb((s * .17, .155, .33), (.135, .14, .05), wood2, .02, skin=.2); eye(m, s, B, (.17, .155, .30), .115, '#3a6fae', wood1); [Zt([(s * (.17 + math.sin(a) * .135), .155 - math.cos(a) * .135, .335 - abs(math.sin(a)) * .05), (s * (.17 + math.sin(a) * .185), .155 - math.cos(a) * .185, .335 - abs(math.sin(a)) * .06)], [.010, .006], NOIR, .004, 1, skin=0) for a in (-.45, 0, .45, .9)]
            h = .335 + .05 * (B and s < 0); Zt([(s * .05, h + .02, .36), (s * .17, h + .08, .35), (s * .31, h + .01, .27)], [.028, .038, .014], hair, .008, 4, skin=.1, wet=.5)
            Zt([(s * .015, -.045, .40), (s * .10, -.055, .385), (s * .19, -.035, .345)], [.013, .017, .006], hair, .006, 4, skin=0, wet=.5)
        Zt([(0, .20, .34), (0, .02, .46)], [.036, .062], wood1, .02, 1, skin=.4)
        Zx((0, .50, .0), (.375, .13, .345), hair, .010, rnd=.08, skin=.1, wet=.6)
        for i in range(11): a = (i - 5) / 5; x = a * .33; tuft([(x * .9, .43 - .03 * a * a, .325 - .10 * a * a), (x * 1.08, .66 - .05 * a * a, .42 - .16 * a * a), (x * 1.02, .87 - .13 * a * a, .26 - .1 * a * a), (x * .95, .78 - .12 * a * a, -.06), (x * .9, .45, -.32)], [.045, .080, .088, .09, .08], hair, .010, skin=.25, wet=.6)
        for s in (-1, 1): tuft([(s * .37, .42, .12), (s * .395, .22, .10), (s * .385, -.02, .13)], [.075, .05, .03], hair, .015, wet=.6)
        if B: line([(.0, .43), (.05, .36), (.02, .29), (.06, .21)], .010); line([(.28, -.12), (.25, -.22), (.29, -.33), (.27, -.45)], .010)
    Zin((0, 1.64, .02), head, turn=-14 if B else 8, nod=2, tilt=13 if B else 4, s=1.10)
    if B: sparks((.10, 1.98, .50), 11, 7, .24)

# ---- 7 the toupee: thirty years in a pizza restaurant. Rubber skin with seams, and the hair is glued on
def toupee(m, B):
    sk, sk1, sk2, suit, lap, hair, hair1 = '#d59a7e', '#e2ac90', '#a5614e', '#c08a30', '#6a4422', '#8a4a22', '#b06a34'
    left(suit, sk, '#dfe4e0', 'thumb', d=(-.45, .05, .88), face=(-.88, 0, -.45), at=(.92, .62, .46)); right(suit, sk, '#dfe4e0'); torso(suit, .76, .58, .30, (.92, .82, .52))
    def plaid():
      for i in range(-6, 7): Zx((i * .19, .4, .2), (.020, 1.2, 1.2), '#7c4a20' if i % 2 else '#e6cf96', .006, rnd=.005, op='paint', skin=.5)
      for i in range(6): Zx((0, -.05 + i * .19, .2), (1.6, .020, 1.2), '#7c4a20' if i % 2 else '#e6cf96', .006, rnd=.005, op='paint', skin=.5)
    only(suit, plaid)
    shirt('#dfe4e0'); lapels(lap, NOTCH, .32); bow('#3a7a58', '#4e9870', .82, .575, 1.12); [Zb((s * x, .82 + y, .63), .024, '#e6dcb0', .008, op='paint', skin=0) for s in (-1, 1) for x, y in ((.13, .02), (.22, .07), (.23, -.06), (.30, .01))]
    bellows(6, STEEL, '#5e646c'); jaw = -.03 - .09 * m.open - .06 * B
    def head():
        Zb((0, .13, -.04), (.42, .46, .43), sk, .08, skin=.35); Zb((0, -.14, .06), (.41, .32, .35), sk, .09, skin=.35); Zb((0, -.32 + jaw, .15), (.31, .19, .26), sk, .06, skin=.3); Zb((0, -.44 + jaw, .13), (.27, .13, .24), sk1, .05, skin=.3); Zb((0, -.36 + jaw, .36), (.11, .075, .08), sk1, .04, skin=.3)
        Zb((0, .36, -.05), (.39, .29, .40), '#7d858f', .008, skin=0, wet=.92); line([(-.09, .62), (-.10, .50), (-.10, .40)], .007); line([(-.33, .47), (-.22, .50), (-.10, .51), (.05, .51)], .007); Zt([land((x, .34 - .05 * abs(x) / .3 + .012 * math.sin(x * 30), 0), (0, 0, 1)) for x in np.linspace(-.34, .34, 12)], .026, sk1, .012, 3, skin=.3)             # the scalp is steel, the rubber ends in a rolled edge
        [Zb(land((x, .42 - .05 * abs(x), 0), (0, 0, 1)), .018, BRASS, .004, **metal) for x in (-.30, -.20, -.10, 0, .10)]
        for s in (-1, 1):
            Zb((s * .44, .04, -.02), (.07, .13, .09), sk1, .03, (0, 0, -s * 10), skin=.3); Zb((s * .48, .04, .03), (.03, .07, .05), sk2, .02, op='cut', skin=0); Zb((s * .255, -.07, .27), (.135, .12, .12), sk1, .06, skin=.3); Zb((s * .27, -.05, .37), (.08, .06, .05), '#cf6a5c', .05, op='paint', skin=.2)
            line([(s * x, y) for x, y in ((.33, .27), (.355, .10), (.36, -.08), (.345, -.24))], .008, sk2); [Zt([land((s * (.33 - .0), y, 0), (s * .25, 0, 1)), land((s * .385, y, 0), (s * .5, 0, 1))], .007, NOIR, .003, 1, skin=0) for y in (.20, .11, .02, -.07, -.16)]
            Zt([land((s * x, y, 0), (0, 0, 1)) for x, y in ((.10, -.03), (.20, -.12), (.245, -.22), (.235, -.33 + jaw * .7))], .013, sk2, .02, 4, op='cut', skin=.2)
        g = .040 + .055 * m.open; mouth([(-.19, -.15, .355), (-.11, -.19, .42), (0, -.205, .44), (.11, -.19, .42), (.19, -.15, .355)], g, '#b5564c', 7, True, .038)
        Zt([(0, .18, .36), (0, .08, .46), (0, .0, .50)], [.05, .066, .092], sk1, .035, skin=.3); [Zb((s * .078, -.012, .455), (.045, .04, .045), sk1, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            m.up, m.slant = (.46 if s < 0 else .10), -8; Zb((s * .175, .06, .345), (.10, .045, .05), sk2, .04, skin=.2); eye(m, s, B, (.18, .145, .335), .118, '#6a8a4a', sk1)
            h = .285 + .05 * (s < 0); Zt([(s * .07, h + .02, .425), (s * .19, h + .055, .41), (s * .31, h - .03, .30)], [.036, .046, .02], hair, .012, 4, skin=.4)
        def wig():
            Zb((0, .05, -.06), (.37, .11, .36), hair, .02, skin=.4)
            for i in range(13): a = (i - 6) / 6; x = a * .34; tuft([(x * .95 + .02, -.02 - .05 * a * a, .33 - .15 * a * a), (x + .06, .10 - .06 * a * a, .30 - .16 * a * a), (x * 1.0 + .04, .15 - .09 * a * a, .0), (x * .95, .03, -.32)], [.030, .062, .072, .06], hair1 if i % 4 == 1 else hair)
        Zin((.13 + .05 * B, .575 - .01 * B, .0), wig, turn=-14, tilt=-19 - 9 * B, s=1.0)
        for s in (-1, 1): tuft([(s * .415, .26, .08), (s * .44, .14, .06), (s * .425, .0, .10)], [.055, .05, .025], hair, .02)
        if B: Zp([(-.10, -.02), (.09, -.03), (.11, .16), (-.08, .18)], .014, sk1, (-.30, .30, .40), (-50, -30, 0), k=.004, rnd=.006, skin=.2)
    Zin((0, 1.64, .06), head, turn=-13 if B else 8, nod=2, tilt=11 if B else -4, s=1.09)
    if B: sparks((-.22, 2.13, .42), 6, 8, .26)

# ---- 8 what aliens think a host looks like: built from nothing but old broadcasts. Nearly right
def signal(m, B):
    sk, sk1, sk2, suit, lap, hair, hair1 = '#d8a0a8', '#e6b4b8', '#9c5e78', '#cf6a28', '#f0e2c4', '#5a3a8c', '#8a68c0'
    left(suit, sk, '#f0e2c4', 'vulcan', d=(.12, .97, .10)); right(suit, sk, '#f0e2c4'); torso(suit, .78, .62, .27, (.80, .82, .45)); lapels(lap, [(.12, .95), (.40, 1.08), (.76, .74), (.50, .62), (.42, .45), (.30, -.25), (.10, -.25)], .27)
    # a television where the shirt would be
    Zx((0, .33, .40), (.30, .27, .16), '#7a5234', .010, rnd=.05, skin=.4); Zx((-.045, .33, .565), (.215, .205, .04), NOIR, .006, rnd=.05, skin=0, wet=.5); Zb((-.045, .33, .55), (.19, .18, .085), '#2f8f92', .006, skin=0, wet=1.25)
    heart(-.045, .325, .61, .105, '#ff6aa0', 1.7)
    if B: [Zx((-.045, .33 + y, .61), (.2, .010, .09), '#e8fff8', .004, rnd=.004, op='paint', skin=0, wet=2.2) for y in (-.09, .005, .07)]
    [Zb((.235, y, .56), .030, BRASS, .006, **metal) for y in (.44, .34)]; [Zt([(.205, y, .565), (.265, y, .565)], .008, NOIR, .004, 1, skin=0) for y in (.24, .21, .18)]
    bow('#2f6a4a', '#d8b04a', .80, .53, 1.0); [Zr((0, .92 + i * .06, -.02), .115, .034, sk if i % 2 else sk1, .015, (90, 0, 0), skin=.2) for i in range(7)]; jaw = -.02 - .06 * m.open - .06 * B
    def head():
        Zb((0, .20, -.04), (.46, .46, .43), sk, .08, skin=.25); Zb((0, -.12, .07), (.36, .32, .33), sk, .10, skin=.25); Zb((0, -.35 + jaw, .18), (.20, .17, .21), sk, .07, skin=.25); Zb((0, -.44 + jaw, .27), (.10, .08, .09), sk1, .04, skin=.2)
        for s in (-1, 1): Zb((s * .47, .22, -.02), (.06, .12, .08), sk1, .03, (0, 0, s * 16), skin=.2); Zb((s * .505, .23, .03), (.028, .065, .045), sk2, .02, op='cut', skin=0)
        # the grin has the right idea and does not know when to stop
        P = [(-.33, .02, .235), (-.27, -.085, .315), (-.14, -.17, .395), (0, -.195, .42), (.14, -.17, .395), (.27, -.085, .315), (.33, .02, .235)]; g = .030 + .035 * m.open + .02 * B; D = (0, .5, .85, 1, .85, .5, 0)
        Zt([(x, y - g * .3, z - .012) for x, y, z in P], [.028 + g * d + .012 * d for d in D], '#b0506a', .015, 5, skin=.1, wet=.35); [Zt([(x * .97, y - g * .3, z + dz) for x, y, z in P], [.012 + (g + .006) * d for d in D], NOIR, .006, 5, op='cut', skin=0) for dz in (.045, 0, -.05)]
        C = curve(P, 6); n = 19
        for t in np.linspace(.05, .95, n):
            i = t * (len(C) - 1); p, q = [np.array([np.interp(i + e, range(len(C)), C[:, j]) for j in range(3)]) for e in (-.3, .3)]; c = (p + q) / 2; u = (q - p) / np.linalg.norm(q - p); a = math.degrees(math.atan2(u[1], u[0])); d = np.interp(t, np.linspace(0, 1, 7), D); Zx(c - (0, 0, .018), (.0205, .026 + .016 * d, .020), '#fdf8ea', .003, (0, -c[0] * 95, a), rnd=.009, skin=0, wet=.9)
            if g > .055: Zx(c - (0, g * 1.4 * d, .035), (.018, .020 * d + .004, .016), '#efe6cc', .003, (0, -c[0] * 95, a), rnd=.004, skin=0, wet=.9)
        Zt([(0, .16, .38), (0, .03, .47)], [.026, .040], sk1, .03, skin=.2)
        for s in (-1, 1):
            m.up, m.slant = .56, 0; eye(m, s, B, (.245, .185, .285), .128, '#38b0b8', sk2, pupil=(.42, .20)); Zb((s * .30, .015, .30), (.055, .055, .06), '#e0607c', .02, op='paint', skin=.1)
            h = .37 + .05 * (B and s < 0); Zt([(s * .13, h, .375), (s * .24, h + .055, .34), (s * .36, h + .01, .235)], [.022, .026, .016], hair, .010, 4, skin=.2)
        # hair as smooth as a helmet, one curl copied from a picture
        Zb((0, .50, -.07), (.47, .27, .44), hair, .02, skin=.15, wet=.6); tuft([(-.36, .44, .22), (-.18, .60, .34), (.08, .66, .36), (.30, .54, .30), (.42, .36, .15)], [.06, .10, .12, .10, .05], hair, .03, skin=.1, wet=.6); Zt([land((x, .60 + .06 * math.sin(x * 5), 0), (0, .3, 1)) for x in np.linspace(-.24, .28, 8)], .020, hair1, .008, 3, op='paint', skin=0, wet=.6)
        for s in (-1, 1): Zt([(s * .43, .42, .05), (s * .46, .27, .10), (s * .41, .08, .15)], [.07, .05, .02], hair, .02, skin=.1, wet=.6); Zt([(s * .09, .70, -.05), (s * (.30 if not (B and s > 0) else .42), 1.0 if not (B and s > 0) else .84, -.05)], .018, STEEL, .005, 1, **metal); Zb((s * (.30 if not (B and s > 0) else .42), 1.0 if not (B and s > 0) else .84, -.05), .028, BRASS, .005, **metal)
        Zb((0, .73, -.05), (.12, .05, .09), NOIR, .008, skin=0, wet=.5)
    Zin((0, 1.62, .04), head, turn=-12 if B else -6, nod=2, tilt=13 if B else 5, s=1.07)
    if B: sparks((.24, 2.62, .0), 9, 7, .28)

def dummy(m, B): C1.chip(m, B)
MIC = dict(tin=((.49, 1.13, .84),), nut=((.49, 1.13, .84),))
def whole(name, m, B):                                                      # the microphone comes last: land() would take it for the face
    ALL[name](m, B)
    if name != 'dummy': mic(*MIC.get(name, ()))
ALL = dict(dummy=dummy, fox=fox, zoltar=zoltar, tin=tin, half=half, nut=nut, toupee=toupee, signal=signal)
LOOKS = dict(tin=dict(p=(.18, 40, 0), rough=.30, sss=0., prints=.35), nut=dict(p=(.35, 55, 0), rough=.42, sss=.02, prints=.45), signal=dict(p=(.32, 55, 0), rough=.34, sss=.10, prints=.6), toupee=dict(p=(.55, 80, 3), rough=.40, sss=.14, prints=.75))
def make(name, B=False):
    L = LOOKS.get(name, dict(p=(.45, 70, 1), rough=.38, sss=.06, prints=.75)); i = list(ALL).index(name); s = pressed(*L['p'], 69 + i); skin = (lambda p, n: s(p, n) + grain(p, n) * .30) if name == 'nut' else s
    m = Mood('talk'); m.open = .75 if B or name == 'dummy' else .42; m.lx, m.ly = (0, .02) if name != 'dummy' else (m.lx, m.ly)
    return sculpt(lambda: whole(name, m, B), skin, knead=0, wash=.20, brush=.08, mottle=.05, dull=0, blot=.02, mat=newmat('chips' + name, rough=L['rough'], sss=L['sss'], prints=L['prints'], seed=69 + i))

if __name__ == '__main__':
    W.seam = .12; W.step = .018 if DRAFT else .0125; b = '_broken' if 'broken' in WANT else ''
    for k in [w for w in WANT if w in ALL] or list(ALL): studio(312, 352, 2, 16 if DRAFT else 48, (1, .6, .4), (.4, .8, 1), amb=.44); make(k, bool(b)); shoot(os.path.join(RAW, f'chips_{k}{b}.png'))
