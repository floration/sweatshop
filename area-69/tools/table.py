# The table the dates are played on: a clay table in a gloomy room, seen from the chair. Also the frames, the hearts with the
# numbers and the dark slab behind every text. tools/props.py makes the pictures on the cards and has to run first.
#   blender -b -P tools/table.py [-- draft] [-- ui scene pack]     (ui badges: only the clock and the tally)
# ui    -> obj/raw/ui_*.png          scene -> obj/raw/t_*.exr, one picture per set of lights
# pack  -> assets/dates.bin (JPEGs, the game opens them with Windows' own decoder) and src/dates/board.h (camera and places)
import os, sys, struct; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from props import Zc, sheet, NAMES as THINGS, FW, FH, GOLD, INK, BONE
PARTS = [p for p in ('ui', 'scene', 'pack') if p in WANT] or ['ui', 'scene', 'pack']
SW, SH = 1920, 1080

# ---------------------------------------------------------------- the camera. One unit = the width of a card. x right, y away, z up
ELEV, DIST, FOC, AIM = math.radians(56), 17.0, 2261.0, np.array((0, -.5, 0.))
RR = np.array((1., 0, 0)); UU = np.array((0, math.sin(ELEV), math.cos(ELEV))); NN = np.array((0, -math.cos(ELEV), math.sin(ELEV))); EYE = AIM + NN * DIST
def proj(p): q = np.array(p, float) - EYE; d = -(q @ NN); return SW / 2 + FOC * (q @ RR) / d, SH / 2 - FOC * (q @ UU) / d, d
def ray(x, y, z=0.): v = RR * (x - SW / 2) / FOC + UU * (SH / 2 - y) / FOC - NN; t = (z - EYE[2]) / v[2]; return EYE + v * t, t      # where a pixel looks at height z, and how deep
ROWS = (2.4, .87, -.87, -2.4); CARDH = FH / FW; STEP = 1.07; LANE = 4.95
# places on the screen: x, y, w, h
BOARD = (24, 150, 316, 372); PHOTO = (46, 172, 118, 118); BELL = (1668, 458, 190, 150); SIGN = (1656, 622, 214, 50)
UNDO = (1656, 262, 214, 50); AGAIN = (1656, 320, 214, 50); STUCK = (1656, 378, 214, 50); BEADS = [(1632 + 45 * (i % 6), 122 + 45 * (i // 6), 42, 42) for i in range(18)]; PILE = (6.0, -2.6)

def upright(o, x, y, z=0, s=1, turn=0): o.matrix_world = At(x, y, z) @ Rot(turn, 'Z') @ Rot(90, 'X') @ Matrix.Scale(s, 4); return o
def facing(o, box, wide, cy, z=.15, tilt=0):          # turned to the camera, so that `wide` clay units fill the box. cy = middle of the thing in the clay
    x, y, w, h = box; d = ray(x + w / 2, y + h, z)[1]; s = w * d / FOC / wide; c = EYE + (RR * (x + w / 2 - SW / 2) / FOC + UU * (SH / 2 - y - h / 2) / FOC - NN) * d
    M = Matrix([[*(RR[i], UU[i], NN[i]), c[i]] for i in range(3)] + [[0, 0, 0, 1]]); o.matrix_world = M @ Rot(tilt, 'Z') @ Matrix.Scale(s, 4) @ At(0, -cy, 0); return o
def plate(w, h, col, rim=None, t=.12, seed=0, nicks=8):               # a flat lump, w x h, middle at y = 1.4
    q = random.Random(seed); Zx((0, 1.4, 0), (w / 2, h / 2, t), col, .03, rnd=min(.1, t * .8))
    if rim: r = .045; a, b = w / 2 - r * 1.3, h / 2 - r * 1.3; Zt([(-a, 1.4 - b, t * .8), (a, 1.4 - b, t * .8), (a, 1.4 + b, t * .8), (-a, 1.4 + b, t * .8), (-a, 1.4 - b, t * .8)], r, rim, .025, 1)
    for _ in range(nicks):
        s, e = q.choice((-1, 1)), q.random() < .5; Zb((s * w / 2 if e else q.uniform(-w, w) / 2, 1.4 + (q.uniform(-h, h) / 2 if e else s * h / 2), q.uniform(0, t)), q.uniform(.03, .06), None, .05, op='cut')

# ---------------------------------------------------------------- frames, hearts, slabs, a ball
FRAMES = dict(talk=('#3c8088', '#c89a44'), arg=('#a83c28', '#e0b070'), joke=('#c88a28', '#7a2c40'), them=('#4a2c4c', '#8a9a5a'), back=('#2c2034', '#b8862c'))
def ui():
    ss, sm = (1, 24) if DRAFT else (2, 160); q = random.Random(3)
    for n, (c, c2) in FRAMES.items():
        if 'badges' in WANT: continue
        def f():
            Zx((0, 1.4, 0), (.985, 1.385, .1), c, .03, rnd=.085)
            for _ in range(26): e = q.random() < .4; s = q.choice((-1, 1)); Zb((q.uniform(-.9, .9) if e else s * .93, 1.4 + (s * 1.33 if e else q.uniform(-1.3, 1.3)), .12), (q.uniform(.05, .13), q.uniform(.05, .13), .03), None, .04, op='cut')
            Zx((0, 1.4, 0), (.87, 1.27, .4), None, .03, rnd=.05, op='cut'); a, b = .875, 1.275; Zt([(-a, 1.4 - b, .07), (a, 1.4 - b, .07), (a, 1.4 + b, .07), (-a, 1.4 + b, .07), (-a, 1.4 - b, .07)], .026, c2, .015, 1, wet=.35, skin=.4)
        studio(FW, FH, ss, sm, amb=.4, view=2.0, cy=1.4); sculpt(f, lumpy, knead=.7, flecks=(c2, INK)); shoot(os.path.join(RAW, f'ui_frame_{n}.png'))
    def clock():                                       # how long until it goes off
        for s in (-1, 1): Zb((s * .46, 2.1, -.05), (.26, .2, .2), '#c08a34', .03, (0, 0, -s * 38), wet=.6); Zt([(s * .5, .82, 0), (s * .66, .62, .04)], [.1, .08], '#7a5420', .03, wet=.4)
        Zb((0, 2.24, -.05), (.09, .1, .09), '#8a5a24', .03, wet=.5); Zc((0, 1.38, 0), .78, .16, '#a83434', .03, (90, 0, 0), rnd=.08, wet=.35); Zr((0, 1.38, .14), .7, .085, '#d0a044', .02, wet=.6); Zc((0, 1.38, .14), .63, .05, '#241820', .01, (90, 0, 0), skin=.4)
        [Zb((math.cos(a) * .55, 1.38 + math.sin(a) * .55, .2), .035, '#c8b080', .01, skin=0) for a in [i * math.pi / 6 for i in range(12)]]
    def tally():                                       # what it has added up so far
        Zb((0, 1.4, 0), (.76, .74, .2), '#2c6a62', .03, wet=.4); Zr((0, 1.4, .1), .64, .07, '#8ac0a0', .03, sy=.97, wet=.4)
    for n, f, w, c in (('clock', clock, 100, '#6a2020'), ('tally', tally, 84, '#1c4a48')): studio(w, w, ss, sm, amb=.4, view=1.95 if n == 'clock' else 1.75, cy=1.42 if n == 'clock' else 1.4); sculpt(f, lumpy, knead=.35, flecks=(c, INK), crack=.15); shoot(os.path.join(RAW, f'ui_{n}.png'))
    if 'badges' in WANT: return
    def heart(x, y, z):
        X, Y = np.abs(x) / .92, (y + .7) / .92; k = np.maximum(X + Y, 0) * .5; a = np.hypot(X - .25, Y - .75) - .3536; b = np.sqrt(np.minimum(X ** 2 + (Y - 1) ** 2, (X - k) ** 2 + (Y - k) ** 2)) * np.sign(X - Y); d = np.where(X + Y > 1, a, b) * .92; e = np.abs(z) - .05; return np.sqrt(np.maximum(d + .1, 0) ** 2 + np.maximum(e, 0) ** 2) + np.minimum(np.maximum(d + .1, e), 0) - .13
    for n, c in (('you', '#a81c2c'), ('them', '#3a2a5a')):
        studio(116, 116, ss, sm, amb=.4, view=1.75, cy=1.4); sculpt(lambda: Zap(heart, (-1.1, -1, -.3), (1.1, .8, .3), c, .03, M=At(0, 1.42, 0) @ ZE(0, 0, 4), wet=.35), lumpy, knead=.35, flecks=(c, '#5a1020')); shoot(os.path.join(RAW, f'ui_heart_{n}.png'))
    studio(640, 480, ss, sm, amb=.4, view=2.9, cy=1.4); sculpt(lambda: plate(2.82, 2.1, '#2a2026', '#8a6a34', .09, 4, 22), lumpy, knead=.35, flecks=('#3a2a34', '#1c2a2c'), brush=.4); shoot(os.path.join(RAW, 'ui_slab.png'))
    studio(640, 480, ss, sm, amb=.4, view=2.9, cy=1.4); sculpt(lambda: plate(2.82, 2.1, '#1d161c', None, .07, 9, 26), lumpy, knead=.3, flecks=('#2a1e26', '#141c1e'), brush=.12, mottle=.2); shoot(os.path.join(RAW, 'ui_plain.png'))
    studio(48, 48, ss, sm, amb=.4, view=1.1, cy=1.4); sculpt(lambda: Zb((0, 1.4, 0), .5, '#e0a030', .03, wet=.4), lumpy, knead=.3); shoot(os.path.join(RAW, 'ui_ball.png'))

# ---------------------------------------------------------------- the room
def tabletop():
    W.boil = 0; nx, ny = (900, 560) if DRAFT else (2200, 1300); y, x = np.meshgrid(np.linspace(4.1, -7.2, ny), np.linspace(-9.6, 9.6, nx), indexing='ij'); X, Y = x.ravel(), y.ravel(); p = np.stack([X, Y, 0 * X], 1)
    n1, n2, n3 = noise(p, .35), noise(p, 1.3, 1), noise(p, .8, 2); z = .025 * n1 + .012 * n2; wob = .05 * noise(p, .5, 1); smooth = lambda a, b, v: (lambda t: t * t * (3 - 2 * t))(np.clip((v - a) / (b - a), 0, 1))
    # planks, running left to right, with grain and thumbprints
    r = (Y + wob) / 1.13; i = np.floor(r); e = np.minimum(r - i, 1 - (r - i)) * 1.13; k = np.mod(np.sin(i * 91.7) * 4375.5, 1); g = noise(np.stack([X * .18 + i * 9, Y * 2.2, 0 * X], 1), 1.0); gr = np.exp(-(g / .22) ** 2)
    c = np.array(lin('#6a4128')) * (1 + .5 * (k - .5) + .18 * n2 + .12 * n1)[:, None] * (1 - .4 * gr)[:, None]; groove = np.exp(-(e / .035) ** 2); z = z - .09 * groove - .018 * gr + .02 * (k - .5); c = c * (1 - .8 * groove)[:, None]
    gap, num = cells(p, .9); z -= .02 * np.exp(-(gap / .05) ** 2) * (n3 > .2)
    on_any = 0 * X
    # two runners of rolled out clay, theirs and yours, each with two lanes pressed into it
    for lo, hi, col, col2 in ((.1, 3.22, '#482038', '#6e3850'), (-3.22, -.1, '#1c4042', '#3a6866')):
        d = np.minimum(np.minimum(X + LANE + .22, LANE + .22 - X), np.minimum(Y - lo, hi - Y)) + wob * .8 + .02 * n2; on = smooth(0, .06, d); body = np.array(lin(col)) * (1 + .22 * n2 + .16 * n3)[:, None]; gap, num = cells(p * (1, 1.2, 1), 1.7, 1); body = body * (1 + .3 * (num - .5))[:, None]; h = .06 + .007 * n2 - .008 * np.exp(-(gap / .06) ** 2)
        st = np.exp(-((d - .1) / .02) ** 2) * (np.sin((X + Y) * 26) > -.2); body = body * (1 - st)[:, None] + np.array(lin('#c89a50')) * st[:, None]; h = h + .02 * st
        for yy in ROWS:
            if not lo < yy < hi: continue
            q = np.maximum(np.abs(X) - LANE + .12, np.abs(Y - yy) - CARDH / 2 - .015) + wob * .3; bed = smooth(.03, -.03, q); rim = np.exp(-(q / .035) ** 2); h = h - .045 * bed + .035 * rim; body = body * (1 - .3 * bed)[:, None]; body = body * (1 - .8 * rim)[:, None] + np.array(lin(col2)) * (.8 * rim)[:, None]
        on_any = np.maximum(on_any, on); edge = np.exp(-(np.maximum(-d, 0) / .1) ** 2) * (1 - on); c = c * (1 - .55 * edge)[:, None]; c = c * (1 - on)[:, None] + body * on[:, None]; z = z * (1 - on * .85) + h * on
    far = smooth(3.72, 3.95, Y + wob); z = z - .5 * far ** 2                  # the far edge, rolled over
    wet = np.where(on_any > .5, .05, np.clip(.2 + .1 * n3, 0, .5)); return sheet(x, y, z.reshape(x.shape), np.clip(c, 0, 1), wet)

FLAMES, LAMPS, TOUCH = [], [], []
def lamp(p, col, e, size, group, kind='POINT', to=None, **k):
    l = bpy.data.lights.new('l', kind); l.color = col; l.energy = e
    if kind == 'AREA': l.size = size
    else: l.shadow_soft_size = size
    for a, v in k.items(): setattr(l, a, v)
    o = bpy.data.objects.new('l', l); o.location = p; bpy.context.scene.collection.objects.link(o); group.append(o)
    if to is not None: o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = (Vector(to) - Vector(p)).to_track_quat('-Z', 'Y')
    return o
def candle(x, y, h, r, s, col, seed):
    q = random.Random(seed)
    def f():
        Zc((0, h / 2, 0), r, h / 2, col, .04, rnd=.05, r2=r * .93, wet=.35); Zr((0, h - .02, 0), r * .72, .075, col, .04, (90, 0, 0), wet=.4); Zb((0, h + .03, 0), (r * .62, .06, r * .62), '#6a3a14', .03, op='cut', wet=.8)
        for i in range(9): a = i * .7 + q.uniform(-.2, .2); l = q.uniform(.2, .75) * h; Zt([(math.cos(a) * r * .9, h, math.sin(a) * r * .9), (math.cos(a) * r * 1.02, h - l * .6, math.sin(a) * r * 1.02), (math.cos(a) * r * 1.04, h - l, math.sin(a) * r * 1.04)], [.05, .05, .085], col, .04, wet=.4)
        Zb((0, .04, 0), (r * 1.5, .09, r * 1.4), col, .08, wet=.4); Zt([(0, h, 0), (.02, h + .16, 0)], .028, '#1a100c', .01, skin=0)
    upright(sculpt(f, lumpy, knead=.25, flecks=('#e8d8a8', '#b89a60')), x, y, .05, s, seed * 40)
    def fl(): Zt([(0, 0, 0), (0, .18, 0), (.03, .42, 0), (-.02, .72, 0)], [.06, .125, .09, .008], '#ff9a2c', .02, skin=.2, wet=2.6); Zt([(0, .08, .03), (.01, .3, .05)], [.07, .04], '#ffe8a0', .05, skin=0, wet=3.6)
    o = upright(sculpt(fl, lumpy, knead=0), x, y, .05 + (h + .1) * s, s * .9); FLAMES.append(o); lamp((x, y - .05, .05 + (h + .5) * s), (1, .5, .16), 95 * s, .12, FLAMES)

def scene():
    ss, sm = (1, 40) if DRAFT else (1, 420); sm = 40 if DRAFT else 120; studio(SW, SH, 1, sm, transparent=False, amb=.02); s = bpy.context.scene
    for o in [o for o in bpy.data.objects if o.type == 'LIGHT']: bpy.data.objects.remove(o)
    cam = s.camera; cam.data.angle = 2 * math.atan(SW / 2 / FOC); cam.matrix_world = Matrix([[RR[i], UU[i], NN[i], EYE[i]] for i in range(3)] + [[0, 0, 0, 1]]); s.cycles.max_bounces = 5; s.cycles.use_denoising = True      # there is an ambient occlusion lookup in every clay hit, so samples are dear
    top = tabletop()
    # the room: a floor far below, a wall, the chair on the other side, and something that lives in the dark
    y, x = np.meshgrid(np.linspace(11, 3, 160), np.linspace(-16, 16, 700), indexing='ij'); p = np.stack([x.ravel(), y.ravel(), 0 * x.ravel()], 1); r = p[:, 0] / 1.5; i = np.floor(r); e = np.minimum(r - i, 1 - r + i); c = np.array(lin('#4a3a34')) * (1 + .5 * (np.mod(np.sin(i * 57.3) * 999, 1) - .5) + .2 * noise(p, .8))[:, None] * (1 - .8 * np.exp(-(e / .04) ** 2))[:, None]; sheet(x, y, (-6 + .05 * noise(p, .5) - .1 * np.exp(-(e / .04) ** 2)).reshape(x.shape), c)
    z, x = np.meshgrid(np.linspace(2, -6.1, 200), np.linspace(-16, 16, 700), indexing='ij'); p = np.stack([x.ravel(), z.ravel(), 0 * x.ravel()], 1); gap, num = cells(p, .55); c = np.array(lin('#4a5650')) * (1 + .4 * (num - .5) + .25 * noise(p, .6))[:, None] * (1 - .5 * np.exp(-(gap / .05) ** 2))[:, None]; sheet(x, 10.5 - (.12 * num + .08 * noise(p, .5)).reshape(x.shape) - .35 * (z < -5.3), z, c)
    def chair():
        c = '#5a3220'
        for sx in (-1, 1): Zt([(sx * .62, 0, 0), (sx * .66, 1.2, -.05), (sx * .74, 2.5, -.2)], [.12, .12, .1], c, .04); Zb((sx * .75, 2.62, -.2), .16, '#7a4a28', .04)
        for yy, b in ((2.32, .16), (1.72, .1), (1.2, .1)): Zt([(-.7, yy, -.12), (0, yy + b, -.24), (.7, yy, -.12)], [.12, .15, .12], c, .04, flat=.6)
        for sx in (-.32, 0, .32): Zt([(sx, 1.2, -.14), (sx * 1.1, 2.3, -.24)], .06, '#6a3c24', .03)
        Zx((0, .55, .3), (.74, .1, .5), '#6a2438', .05, rnd=.08)
    upright(sculpt(chair, grain, knead=.2, flecks=('#7a4a28', '#3a2014')), .5, 6.1, -4.2, 2.5, 7)
    def lurker():
        for sx in (-1, 1): Zb((sx * .42, 1.2, 0), .12, '#b08a28', .02, skin=0, wet=1.02); Zb((sx * .42 + .03, 1.2, .1), (.03, .12, .1), '#080404', .01, op='paint', skin=0)
    upright(sculpt(lurker, lumpy, knead=0), -4.7, 9.6, -5.4, 1.0)
    # things on the table
    for a in ((-6.45, -1.42, 1.75, .36, .86, '#d8c8a0', 1), (-5.86, -1.95, 1.1, .4, .8, '#c8b48c', 2), (-6.6, -2.32, .75, .34, .86, '#d0bc94', 3)): candle(*a)
    def glass():
        Zc((0, .06, 0), .5, .05, '#8a9aa0', .03, wet=.9, skin=.2); Zt([(0, .1, 0), (0, .5, 0), (0, 1.0, 0)], [.13, .07, .1], '#8a9aa0', .05, wet=.9, skin=.2); Zb((0, 1.5, 0), (.52, .6, .52), '#94a4aa', .05, wet=.9, skin=.2); Zx((0, 2.2, 0), (.7, .4, .7), None, .02, op='cut'); Zb((0, 1.62, 0), (.44, .56, .44), '#4a0814', .02, op='cut', wet=1, skin=0); Zc((0, 1.52, 0), .43, .05, '#6a0c1c', .01, wet=1, skin=0); Zeye((.1, 1.6, .06), .2, '#4a8a4a', '#6a0c1c', Mood('idle'), lids=False, look=(-.1, .72))
    upright(sculpt(glass, lumpy, knead=.15), -6.0, -3.35, 0, .74, 20)
    def dinner():
        Zc((0, .07, 0), .95, .05, '#b8ab8c', .03, r2=1.08, rnd=.03, wet=.4); Zc((0, .14, 0), .72, .03, '#a89a7a', .02, rnd=.02, op='cut', wet=.4); Zt([(-.3, .2, .2), (.2, .26, .3), (.42, .3, -.1), (.05, .36, -.34), (-.34, .5, -.12), (-.2, .74, .12)], [.2, .19, .16, .13, .1, .03], '#7a4a6a', .03, wet=.7); [Zb((math.cos(a) * .3 + .05, .36, .1 + math.sin(a) * .34), (.05, .035, .05), '#c89aa0', .01, skin=.1, wet=.5) for a in (.2, .9, 1.6, 2.3)]; Zb((-.42, .2, -.36), (.2, .08, .16), '#5a7a2c', .03, wet=.5); Zb((.5, .19, .42), (.14, .07, .12), '#a83020', .03, wet=.7)
    upright(sculpt(dinner, lumpy, knead=.35, flecks=('#d8ccaa', '#7a3a2c')), -5.0, -4.75, 0, 1.0, 0)
    def fork():
        Zt([(0, .1, 0), (0, .12, 1.0), (0, .16, 1.3)], [.09, .06, .08], '#8a9298', .03, wet=.8, skin=.3); [Zt([(sx, .16, 1.35), (sx, .2, 1.6), (sx, .12, 1.9)], [.045, .04, .015], '#8a9298', .03, wet=.8, skin=.2) for sx in (-.12, 0, .12)]
    W.lo[2], W.hi[2] = -.6, 2.2; upright(sculpt(fork, lumpy, knead=.2), -3.75, -5.15, 0, .8, 176); W.lo[2], W.hi[2] = -1.05, 1.25
    def shaker(): Zc((0, .5, 0), .34, .46, '#c8bca0', .03, r2=.26, rnd=.08, wet=.3); Zb((0, 1.0, 0), (.27, .2, .27), '#8a9298', .03, wet=.8); [Zb((math.cos(a) * .12, 1.17, math.sin(a) * .12), .025, INK, .01, op='cut') for a in (0, 1.3, 2.5, 3.8, 5)]; [Zeye((sx * .12, .6, .3), .085, '#7a5a2a', '#b0a488', Mood('idle'), sx, fat=1.2) for sx in (-1, 1)]
    upright(sculpt(shaker, lumpy, knead=.3), 7.05, -4.7, 0, .9, -14)
    q = random.Random(9)
    def crumbs():
        for _ in range(26): Zb((q.uniform(-1.3, 1.3), .05, q.uniform(-.9, .9)), (q.uniform(.02, .06), .03, q.uniform(.02, .06)), q.choice(('#c89a60', '#a87840', '#d8b880')), .01)
    upright(sculpt(crumbs, lumpy, knead=.2), -4.5, -3.85, .02, .7); upright(sculpt(crumbs, lumpy, knead=.2), 5.9, -1.4, .02, .7)
    # what you can read and press, all turned to you
    k = 2.8 / BOARD[2]
    def board():
        w, h = 2.8, BOARD[3] * k; plate(w, h, '#241c22', '#8a5a2c', .11, 6, 14); x, y, a, b = [v * k for v in (PHOTO[0] - BOARD[0], PHOTO[1] - BOARD[1], PHOTO[2], PHOTO[3])]; cx, cy = -w / 2 + x + a / 2, 1.4 + h / 2 - y - b / 2; a, b = a / 2 + .03, b / 2 + .03; Zt([(cx - a, cy - b, .12), (cx + a, cy - b, .12), (cx + a, cy + b, .12), (cx - a, cy + b, .12), (cx - a, cy - b, .12)], .055, '#c08a34', .02, 1, wet=.4); Zx((cx, cy, .16), (a - .03, b - .03, .1), '#0c0a0c', .02, rnd=.02, op='cut', skin=0)
        [Zb((sx * (w / 2 - .14), 1.4 + sy * (h / 2 - .14), .12), .07, GOLD, .015, wet=.5) for sx in (-1, 1) for sy in (-1, 1)]
    W.lo[1] = -.45; W.hi[1] = 3.2; facing(sculpt(board, lumpy, knead=.35, flecks=('#3a2a34', '#5a4030'), brush=.4), BOARD, 2.8, 1.4, .5); W.lo[1] = -.2; W.hi[1] = 3.02
    for b, c, sd in ((UNDO, '#2f6a70', 1), (AGAIN, '#7a3a2c', 2), (STUCK, '#7a6428', 3), (SIGN, '#7a2034', 4)): facing(sculpt(lambda: plate(2.8, 2.8 * b[3] / b[2], c, None, .14, sd, 9), lumpy, knead=.5, flecks=(BONE, INK)), b, 2.8, 1.4, .12, (sd % 3 - 1) * .7)
    for i, b in enumerate(BEADS): facing(sculpt(lambda: (Zb((0, 1.4, 0), (1.28, 1.24, .6), ('#5a4a6a', '#4a5a5c')[i % 2], .05, wet=.4), Zb((0, 1.42, .55), (.8, .78, .2), None, .12, op='cut')), lumpy, knead=.5, flecks=('#7a6a8a', '#2a2430')), b, 2.8, 1.4, .12, i * 37)
    def bell():
        Zc((0, .1, 0), 1.16, .1, '#4a2a1a', .03, r2=1.08, rnd=.05); Zb((0, .22, 0), (1.0, .86, 1.0), '#b06a14', .02, wet=.9, skin=.5); Zr((0, .3, 0), .98, .07, '#8a5010', .03, (90, 0, 0), wet=.8); Zc((0, 1.14, 0), .1, .12, '#8a9298', .02, wet=.8); Zb((0, 1.28, 0), (.24, .11, .24), '#b02034', .02, wet=.6); [Zb((math.cos(a) * .7, .5, math.sin(a) * .7), (.1, .07, .06), None, .1, op='cut') for a in (.5, 1.4, 2.2)]
    g, _ = ray(BELL[0] + BELL[2] / 2, BELL[1] + BELL[3] - 26); upright(sculpt(bell, lumpy, knead=.3, flecks=('#e0b050', '#7a4a14')), g[0], g[1], .02, .64, -8)
    # light: one lamp over the middle, candles on the left, a cold window somewhere behind you, and fingers pointing at the controls
    lamp((.3, .9, 8.6), (1, .8, .56), 2900, .5, LAMPS, 'SPOT', (0, -.35, 0), spot_size=math.radians(82), spot_blend=1.0); lamp((9, -9, 7), (.4, .58, 1), 480, 3, LAMPS, 'AREA', (2, 0, 0)); lamp((-6, 9.5, 1), (.35, .6, .55), 260, 1, LAMPS); lamp((5, 9, 2), (.8, .35, .2), 200, 1, LAMPS); lamp((0, 4.6, 3.2), (1, .7, .5), 90, .6, LAMPS)
    for b in (UNDO, AGAIN, STUCK, SIGN, BELL, *BEADS): c = ray(b[0] + b[2] / 2, b[1] + b[3] / 2, .2)[0]; t = c + NN * 1.1; lamp(t, (1, .74, .4), 5 if b[2] < 60 else 16, .1, TOUCH, 'SPOT', c, spot_size=math.radians(44 if b[2] < 60 else 84), spot_blend=.8)
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); s.render.image_settings.file_format = 'OPEN_EXR'; s.render.image_settings.color_depth = '16'; s.render.image_settings.color_mode = 'RGB'
    box = (1618, 104, 1912, 262) if 'beads' in WANT else None      # -- scene beads: only the corner with the date buttons, put into the pictures that are there
    if box: s.render.use_border = True; s.render.use_crop_to_border = False; s.render.border_min_x, s.render.border_max_x, s.render.border_min_y, s.render.border_max_y = box[0] / SW, box[2] / SW, 1 - box[3] / SH, 1 - box[1] / SH
    def go(n, *on):                                    # with names after the --, only those passes: -- scene fire touch white
        if box and n == 'white': return
        if set(WANT) & {'lamp', 'fire', 'touch', 'white'} and n not in WANT: return
        for g in (LAMPS, FLAMES, TOUCH):
            for o in g: o.hide_render = not any(g is a for a in on)
        bg.inputs[1].default_value = .02 if any(a is LAMPS for a in on) else 0; f = os.path.join(RAW, f't_{n}.exr'); old = load(f) if box and n != 'white' else None; shoot(f)
        if old is not None:
            x0, y0, x1, y1 = box; old[y0:y1, x0:x1] = load(f)[y0:y1, x0:x1]; im = bpy.data.images.new('m', SW, SH, float_buffer=True); im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(old[::-1].astype(np.float32).ravel()); im.filepath_raw = f; im.file_format = 'OPEN_EXR'; im.save(); bpy.data.images.remove(im)
    go('lamp', LAMPS); s.cycles.samples = min(sm, 64); go('fire', FLAMES); s.cycles.samples = 40; go('touch', TOUCH)
    m = bpy.data.materials.new('white'); m.use_nodes = True; next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.7, .7, .7, 1); bpy.ops.mesh.primitive_plane_add(size=1, location=(0, -1.5, .12)); o = bpy.context.object; o.scale = (22, 11.2, 1); o.data.materials.append(m); s.render.resolution_percentage = 25; s.cycles.use_denoising = True; go('white', LAMPS, FLAMES)

# ---------------------------------------------------------------- putting it together
def tone(x): x = np.maximum(x, 0); x = np.where(x < .55, x, .55 + .45 * (1 - np.exp(-(x - .55) / .45))); return np.clip(np.where(x < .0031308, x * 12.92, 1.055 * np.maximum(x, 1e-9) ** (1 / 2.4) - .055), 0, 1)
def soft(a, n):                                        # box blur, a few times
    for _ in range(3):
        for ax in (0, 1): p = np.concatenate([np.repeat(np.take(a, [0], ax), n, ax), a, np.repeat(np.take(a, [-1], ax), n, ax)], ax); c = np.cumsum(p, ax); c = np.concatenate([np.zeros_like(np.take(c, [0], ax)), c], ax); m = 2 * n + 1; a = (np.take(c, range(m, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - m), ax)) / m
    return a
def pack():
    items = []
    def jpg(name, a, q=93):
        h, w = a.shape[:2]; a = np.dstack([a[..., :3], np.ones((h, w))]) if a.ndim == 3 else np.dstack([a, a, a, np.ones((h, w))]); im = bpy.data.images.new('j', w, h); im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(np.clip(a, 0, 1)[::-1].astype(np.float32).ravel()); f = os.path.join(OBJ, 'pack.jpg'); im.filepath_raw = f; im.file_format = 'JPEG'; im.save(filepath=f, quality=q); bpy.data.images.remove(im); d = open(f, 'rb').read(); items.append((name, d)); print('PIC', name, w, h, len(d))
    ex = lambda n: load(os.path.join(RAW, f't_{n}.exr'))[..., :3]; lampA, fire, touch, white = ex('lamp'), ex('fire'), ex('touch'), ex('white')
    glow = soft(np.maximum(fire - .8, 0), 14) * .5 + soft(np.maximum(fire - .8, 0), 60) * .5; A = lampA; B = fire + glow; yy, xx = np.mgrid[0:SH, 0:SW]; v = 1 - .5 * np.clip(np.hypot((xx - 960) / 1250, (yy - 520) / 760) - .55, 0, 1)[..., None]
    base = tone((A + B * .84) * v); store(os.path.join(OBJ, 'table.png'), base); jpg('table', base, 94); jpg('fire', np.clip((tone((A + B * 1.2) * v) - base) * 3, 0, 1), 85); jpg('touch', np.clip(tone((A + B * .84 + touch) * v) - base, 0, 1), 88)
    w = soft(white, 4); mid = np.median(w[45:215, 110:370].mean(-1)); print('WHITE', mid); jpg('light', np.clip((np.maximum(w, 0) / mid) ** (1 / 2.2) * .5, 0, 1), 95)
    pic = lambda n: (lambda a, t: shrink(a, a.shape[0] // t) if a.shape[0] > t else a)
    def get(n, h): a = load(os.path.join(RAW, n + '.png')); return shrink(a, a.shape[0] // h) if a.shape[0] > h else a
    for i, n in enumerate(THINGS): jpg('back' if n == 'back' else f'c{i:02d}', get('card_' + n, FH)[..., :3], 92)
    for n, h in [(f'frame_{f}', FH) for f in FRAMES] + [('heart_you', 116), ('heart_them', 116), ('slab', 480), ('plain', 480), ('ball', 48), ('clock', 100), ('tally', 84)]:
        a = get('ui_' + n, h); rgb = a[..., :3] * a[..., 3:]; f = a[..., 3:].copy()            # color bled past the edge, so the JPEG has no dark rim
        for r in (1, 2, 4, 8): s_, f_ = soft(rgb, r), soft(f, r); rgb = np.where(a[..., 3:] > .98, a[..., :3], s_ / np.maximum(f_, 1e-3) * np.minimum(f_ * 50, 1)) if r == 8 else rgb
        jpg(n, rgb, 93); jpg(n + '_a', a[..., 3], 92)
    for n in ('glorb', 'vesper', 'morty', 'stheno', 'yth', 'dionaea', 'dale', 'zib', 'moloo', 'bubo', 'ossira', 'spindle', 'chester', 'orgo', 'ophan', 'tktk', 'obb', 'dibdab', *[l[1:].split('|')[0] for f in 'abcd' for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), f'crowd_{f}.txt'), encoding='utf-8') if l[0] == '@']):
        a = load(os.path.join(RAW, n + '_idle.png')); ys, xs = np.where(a[..., 3] > .5); w = int((xs.max() - xs.min()) * .86); cx = (xs.min() + xs.max()) // 2; y0 = max(0, ys.min() - w // 14); x0 = max(0, min(a.shape[1] - w, cx - w // 2)); a = a[y0:y0 + w, x0:x0 + w]; h, w = a.shape[:2]; N = PHOTO[2]; iy, ix = (np.arange(N * 4) * h // (N * 4)), (np.arange(N * 4) * w // (N * 4)); a = a[iy][:, ix].reshape(N, 4, N, 4, 4).mean((1, 3)); y, x = np.mgrid[-1:1:N * 1j, -1:1:N * 1j]; bg = np.array((.20, .13, .16)) * np.clip(1.3 - np.hypot(x, y), .25, 1)[..., None]; jpg('who_' + n, bg * (1 - a[..., 3:]) + a[..., :3] * a[..., 3:], 93)
    at = 8 + 32 * len(items); head = b'A69J' + struct.pack('<I', len(items)); body = b''
    for n, d in items: head += struct.pack('<24sII', n.encode(), at + len(body), len(d)); body += d
    open(os.path.join(ROOT, 'assets', 'dates.bin'), 'wb').write(head + body); print('PACK', len(head + body))
    bx = lambda b: '{%d, %d, %d, %d}' % tuple(b); fl = lambda v: ', '.join('%.6ff' % x for x in v)
    open(os.path.join(ROOT, 'src', 'dates', 'board.h'), 'w', newline='\n').write(f'''// Made by tools/table.py, change it there: the camera the table was rendered with, and where things are.
#pragma once
static const float EYE[3] = {{{fl(EYE)}}}, CAMU[3] = {{{fl(UU)}}}, CAMN[3] = {{{fl(NN)}}}, FOC = {FOC:.1f}f;
static const float ROWY[4] = {{{fl(ROWS)}}}, CARDH = {CARDH:.6f}f, STEP = {STEP:.3f}f, LANE = {LANE:.3f}f, PILEX = {PILE[0]:.3f}f, PILEY = {PILE[1]:.3f}f;      // on the table; a card is 1 wide
static const Box B_BOARD = {bx(BOARD)}, B_PHOTO = {bx(PHOTO)}, B_BELL = {bx(BELL)}, B_SIGN = {bx(SIGN)}, B_UNDO = {bx(UNDO)}, B_AGAIN = {bx(AGAIN)}, B_STUCK = {bx(STUCK)};
static const int NBEAD = {len(BEADS)}; static const Box B_BEAD[NBEAD] = {{{', '.join(bx(b) for b in BEADS)}}};
static const int FACEW = {FW}, FACEH = {FH};
''')
if 'ui' in PARTS: ui()
if 'scene' in PARTS: scene()
if 'pack' in PARTS: pack()
print('TABLE OK')
