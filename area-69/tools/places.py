# The eight places a date can go, as clay dioramas. They are also what stands behind everybody's profile picture.
#   blender -b -P tools/places.py -- [draft] [names]     -> obj/raw/place_<name>.png and obj/places.png
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *

PLACE = {}; W.lo = np.array([-1.62, -.4, -1.05]); W.hi = np.array([1.62, 3.3, 1.25])      # a bit bigger than the busts: the back wall is farther away
def place(name, skin=lumpy, **k):
    def add(f): PLACE[name] = (f, skin, k); return f
    return add
def back(col, z=-.85): Zx((0, 1.4, z - .12), (1.7, 1.9, .12), col, .01, skin=.5)
def glowball(x, y, z, r, c, g=2.4): Zb((x, y, z), r, c, .01, skin=0, wet=g)

@place('crater', rocky, rim=(.5, .7, 1), rim2=(1, .6, .4))
def _():
    q = random.Random(1); back('#141428')
    for i in range(60): glowball(q.uniform(-1.35, 1.35), q.uniform(1.1, 2.95), -.72, q.uniform(.007, .02), '#d8e0ff', 1.5 + q.random())
    Zb((-.62, 2.12, -.7), (.5, .5, .2), '#b0603c', .01); [Zb((-.62, 2.12 + y, -.55), (.52, h, .2), c, .05, (0, 0, 14), op='paint') for y, h, c in ((.2, .06, '#d8a070'), (-.02, .08, '#7c3c2c'), (-.24, .05, '#d8a070'))]; Zr((-.62, 2.12, -.62), .74, .035, '#c8b088', .01, (72, 0, 16), flat=1, sy=1); Zb((.85, 2.55, -.7), (.14, .14, .1), '#8c96a8', .01)
    Zb((0, .2, -.6), (2.2, .75, .5), '#6c6878', .1); Zb((.5, -.1, .1), (2.4, .62, .9), '#5c586a', .1)
    for x, y, z, r in ((-.7, .5, .5, .3), (.55, .55, .3, .22), (.1, .28, .82, .26), (1.05, .35, .7, .24), (-1.15, .72, -.1, .2), (.9, .86, -.25, .14), (-.2, .84, -.2, .13)): Zr((x, y, z), r, .06, '#7c7888', .06, (75, 0, 0)); Zb((x, y + .05, z), (r * .9, r * .5, r * .8), '#3c384a', .06, op='cut')

@place('crypt', rocky, rim=(1, .55, .2), rim2=(.4, .4, 1))
def _():
    q = random.Random(2); back('#2c2830', -.8)
    for r in range(12):
        for i in range(8): x = (i - 3.5 + .5 * (r % 2)) * .42; Zx((x, r * .27, -.72), (.2, .125, .1 + q.uniform(-.02, .03)), ('#5c5660', '#504a54', '#666068')[q.randrange(3)], .01, rnd=.035)
    Zx((0, .9, -.6), (.62, 1.0, .4), '#0c0a10', .02, op='cut', skin=0); Zb((0, 1.9, -.6), (.62, .5, .4), '#0c0a10', .02, op='cut', skin=0)
    for i in range(11): a = math.pi * i / 10; Zx((math.cos(a) * .72, 1.88 + math.sin(a) * .62, -.55), (.12, .1, .16), '#7c747c', .01, (0, 0, math.degrees(a)), rnd=.03)
    Zp([(-.24, .1), (-.36, 1.25), (-.2, 1.6), (.2, 1.6), (.36, 1.25), (.24, .1)], .08, '#5c3c2c', (.0, .15, -.72), k=.01); Zt([(0, .6, -.6), (0, 1.55, -.6)], .03, '#b08c3c', .01, skin=0); Zt([(-.14, 1.3, -.6), (.14, 1.3, -.6)], .03, '#b08c3c', .01, skin=0)
    for x, y, h in ((-1.05, 1.5, .22), (-.92, 1.5, .14), (1.0, 1.35, .26), (1.14, 1.35, .13), (.88, 1.35, .1)): Zt([(x, y, -.4), (x, y + h, -.4)], .05, '#d8ccb0', .01, skin=.3); [Zt([(x + s * .04, y + h - .03, -.37), (x + s * .05, y + h * .4, -.36)], .02, '#d8ccb0', .02, skin=0) for s in (-1, 1)]; Zb((x, y + h + .08, -.4), (.03, .07, .03), '#ffb040', .01, skin=0, wet=3.4)
    for x, y in ((-1.0, 1.45), (1.0, 1.3)): Zx((x, y, -.42), (.32, .05, .2), '#4c4650', .02, rnd=.03)
    Zx((0, -.05, 0), (1.7, .16, 1.0), '#443e48', .01); [Zb((x, .12, .3 + z), (.11, .1, .11), '#c8b88c', .02) for x, z in ((-1.1, 0), (-.9, .15), (1.15, .1))]
    for i in range(5): a = .3 + i * .28; Zt([(1.3, 2.9, -.5), (1.3 - math.cos(a) * .7, 2.9 - math.sin(a) * .7, -.52)], .008, '#a8a8b0', .005, skin=0)

@place('trench', warts, rim=(.2, .9, 1), rim2=(.2, .5, 1), amb=.5)
def _():
    q = random.Random(3); back('#0c2c44')
    for y, c in ((2.8, '#1c6484'), (2.3, '#17536f'), (1.8, '#124560')): Zb((.2, y, -.85), (2.2, .45, .2), c, .5, op='paint', skin=.5)
    for x in (-1.15, -.8, -.55, .6, .92, 1.22):
        h = q.uniform(1.6, 2.7); P = [(x + math.sin(i * 1.1 + x * 5) * .11, i * h / 7 - .1, -.5 + q.uniform(-.1, .1)) for i in range(8)]; Zt(P, [.05] * 7 + [.015], '#3c5c34', .02, skin=.2)
        for i in range(1, 8): s = -1 if i % 2 else 1; p = np.array(P[i]); Zt([p, p + (s * .13, .1, .03), p + (s * .24, .04, .05)], [.02, .06, .01], '#5c7c3c', .02, flat=.35, skin=.2)
    Zb((0, -.15, .0), (2.0, .5, 1.0), '#5c5a58', .1)
    for x, z, h in ((-.35, -.4, .8), (-.12, -.5, 1.15), (.22, -.45, .65)): Zt([(x, .1, z), (x * 1.1, h * .6, z), (x * .9, h, z)], [.22, .14, .1], '#4c4040', .06); Zb((x * .9, h + .02, z), (.07, .06, .07), '#ff6a20', .02, skin=0, wet=2.2); [Zb((x * .9 + math.sin(i * 1.7) * .08, h + .16 + i * .15, z), .05 + i * .02, '#2c3a44', .06, skin=.5) for i in range(5)]
    for i in range(26): Zb((q.uniform(-1.3, 1.3), q.uniform(.5, 2.8), -.35), q.uniform(.012, .045), '#8cc8d8', .01, skin=0, wet=1)
    for x, c in ((-1.0, '#b0485c'), (.95, '#c88c3c'), (.55, '#8c4c8c')):
        for i in range(7): a = math.radians(20 + i * 23); b = np.array((x, .22, .25)); Zt([b, b + (math.cos(a) * .15, math.sin(a) * .16, .05), b + (math.cos(a + .3) * .26, math.sin(a + .2) * .32, .08)], [.05, .04, .03], c, .03, skin=.3)

@place('diner', lumpy, rim=(1, .2, .6), rim2=(.2, .8, 1), amb=.3)
def _():
    back('#4c2c40', -.8)
    for r in range(4):
        for i in range(12): Zx(((i - 5.5) * .25, .72 + r * .21, -.74), (.118, .098, .05), '#c8bca8' if (i + r) % 2 else '#2c2430', .006, rnd=.02, skin=.2)
    Zt([(-1.6, 1.52, -.68), (1.6, 1.52, -.68)], .05, '#a8a8b0', .01, skin=0, wet=.7)
    # a neon rocket and a neon heart
    R_ = [(-1.02, 1.85), (-1.02, 2.3), (-.8, 2.68), (-.58, 2.3), (-.58, 1.85), (-1.02, 1.85)]; Zt([(*p, -.6) for p in R_], .024, '#ff4a90', .005, 1, skin=0, wet=2.6); [Zt([(-.8 + s * .22, 2.05, -.6), (-.8 + s * .4, 1.8, -.6), (-.8 + s * .22, 1.86, -.6)], .02, '#40d8ff', .005, 1, skin=0, wet=2.6) for s in (-1, 1)]; Zr((-.8, 2.26, -.6), .1, .018, '#40d8ff', .005, skin=0, wet=2.6); [Zt([(-.8 + x, 1.78, -.6), (-.8 + x * 1.2, 1.62 - (x == 0) * .06, -.6)], .02, '#ffb030', .005, 1, skin=0, wet=2.6) for x in (-.12, 0, .12)]
    Hh = [(.82 + .36 * math.sin(t) ** 3 , 2.25 + .024 * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) , -.6) for t in np.linspace(0, 2 * math.pi, 28)]; Zt(Hh, .026, '#ff3060', .005, 1, skin=0, wet=2.6)
    for s in (-1, 1):
        for i in range(4): Zt([(s * (.75 + i * .2), .1, -.35), (s * (.75 + i * .2), 1.2, -.42), (s * (.75 + i * .2), 1.36, -.5)], [.13, .12, .08], '#9c2c3c', .03, skin=.4, wet=.4)
        Zt([(s * .62, .1, -.3), (s * .62, 1.3, -.4)], .04, '#a8a8b0', .01, skin=0, wet=.7)
    Zx((0, .3, .35), (1.6, .05, .42), '#c8c4b8', .01, skin=.2, rnd=.03); Zt([(-1.6, .3, .78), (1.6, .3, .78)], .045, '#a8a8b0', .01, skin=0, wet=.7)
    Zt([(-1.05, .34, .45), (-1.05, .56, .45)], .075, '#b82c2c', .01, skin=.1, wet=.4); Zt([(-1.05, .6, .45), (-1.05, .68, .45)], [.05, .015], '#d8d0c0', .01, skin=0); Zt([(1.0, .34, .5), (1.0, .5, .5), (1.02, .75, .5)], [.05, .06, .11], '#e0a8b8', .01, skin=0, wet=.8); Zb((1.02, .8, .5), (.12, .09, .11), '#e8e0d4', .03, skin=.2); Zb((1.03, .9, .5), .045, '#c02030', .01, skin=0, wet=1)

@place('bog', bark := (lambda p, n: -np.exp(-(noise(p, 1.0, 0, (1, .18, 1)) / .3) ** 2) * .03 + noise(p, 1.6, 1, (1, .4, 1)) * .01), rim=(.6, 1, .5), rim2=(1, .8, .4))
def _():
    q = random.Random(5); back('#20302c'); Zb((.55, 2.2, -.8), (.42, .42, .15), '#e0d8a0', .01, skin=.3, wet=1.35); Zb((.55, 2.2, -.8), (1.0, .9, .2), '#38503c', .5, op='paint', skin=.4); Zb((.55, 2.2, -.66), (.42, .42, .12), '#e0d8a0', .02, op='paint', skin=.3, wet=1.4)
    for x, l, s in ((-1.05, 2.7, 1), (1.12, 2.5, -1), (-.45, 1.9, -1)):
        z = -.4 if abs(x) > .6 else -.65; r = .17 if abs(x) > .6 else .08; Zt([(x, -.1, z), (x + s * .06, l * .35, z), (x - s * .05, l * .7, z), (x + s * .1, l, z)], [r * 1.5, r, r * .7, r * .3], '#4c4034', .05)
        for i in range(5): y = l * (.42 + i * .12); d = 1 if i % 2 else -1; Zt([(x, y, z), (x + d * .26, y + .16, z + .06), (x + d * .4, y + .4, z + .04), (x + d * .55, y + .46, z + .06)], [r * .5, r * .32, r * .2, .006], '#4c4034', .04)
        for i in range(4): xx = x + q.uniform(-.4, .4); y = l * q.uniform(.6, .85); Zt([(xx, y, z + .06), (xx + .02, y - .3, z + .08)], [.03, .006], '#6c7c4c', .02, skin=.4)
    Zb((0, -.2, .1), (2.0, .48, 1.0), '#3c4430', .1); Zb((.1, .2, .5), (.8, .06, .4), '#5c7c3c', .04, skin=0, wet=.97); [Zb((x, .27, z), r, '#8cb050', .02, skin=0, wet=.97) for x, z, r in ((-.2, .5, .06), (.3, .6, .08), (.5, .4, .04))]
    for x, z, h, r in ((-1.05, .4, .5, .2), (-.8, .5, .3, .13), (1.1, .45, .42, .17), (.9, .6, .24, .1), (-1.25, .55, .26, .1)): Zt([(x, .1, z), (x + .02, h, z)], [.05, .035], '#c8c0a0', .02, skin=.2); Zb((x + .02, h + .02, z), (r, r * .55, r), '#7c4c8c', .02, skin=.2, wet=.4); Zb((x + .02, h - .1, z), (r * 1.1, r * .5, r * 1.1), '#7c4c8c', .02, op='cut'); [Zb((x + .02 + math.cos(a) * r * .6, h + .06, z + math.sin(a) * r * .6 + .03), .025, '#c8f0a0', .008, skin=0, wet=1.9) for a in (.6, 1.6, 2.7)]
    for i in range(12): glowball(q.uniform(-1.2, 1.2), q.uniform(.6, 2.3), q.uniform(-.3, .2), .014, '#d8ff80', 3)

@place('roof', lumpy, rim=(1, .5, .3), rim2=(.4, .5, 1))
def _():
    q = random.Random(6); back('#1c1c38'); Zb((0, .9, -.85), (2.2, .9, .2), '#5c3448', .6, op='paint', skin=.4); [glowball(q.uniform(-1.35, 1.35), q.uniform(2.0, 2.95), -.72, .01, '#fff0d0', 2) for i in range(30)]; Zb((-.75, 2.45, -.74), (.2, .2, .08), '#e8e0c8', .01, skin=.4, wet=1.3)
    x = -1.5
    while x < 1.5:
        w = q.uniform(.13, .24); h = q.uniform(.9, 2.0); z = -.62 + q.uniform(-.06, .06); c = q.choice(('#34344c', '#2c2c44', '#3c3448')); Zx((x + w, h / 2, z), (w - .01, h / 2, .1), c, .008, rnd=.02)
        for r in range(int((h - .5) / .13)):
            for k in range(int(w * 2 / .1)):
                if q.random() < .5: Zx((x + .07 + k * .1, h - .1 - r * .13, z + .1), (.024, .034, .012), q.choice(('#ffd070', '#ffb850', '#a8d8ff')), .004, rnd=.008, skin=0, wet=2.2)
        if q.random() < .4: Zt([(x + w, h, z), (x + w, h + .25, z)], .012, c, .01, skin=0); glowball(x + w, h + .27, z, .02, '#ff3030', 3)
        x += w * 2
    Zx((0, .32, .1), (1.7, .3, .12), '#6c4438', .01); [Zt([((i - 6) * .25 + (.12 if r % 2 else 0), .08 + r * .13, .23), ((i - 6) * .25 + (.12 if r % 2 else 0), .2 + r * .13, .23)], .008, '#2c1c1c', .008, op='cut', skin=0) for r in range(4) for i in range(13)]; Zx((0, .64, .1), (1.7, .05, .17), '#8c847c', .01, rnd=.03)
    P = curve([(-1.5, 2.5, .2), (-.8, 2.12, .3), (0, 2.42, .3), (.75, 2.05, .3), (1.5, 2.4, .2)], 4); Zt(P, .01, '#1c1818', .005, 1, skin=0); [glowball(p[0], p[1] - .06, p[2], .042, ('#ffc860', '#ff8060', '#80d8a0', '#80b8ff')[i % 4], 2.3) for i, p in enumerate(P)]
    Zt([(1.05, .1, .5), (1.05, .42, .5)], [.17, .22], '#a8603c', .02); [Zt([(1.05, .42, .5), (1.05 + math.cos(a) * .16, .72, .5 + math.sin(a) * .1), (1.05 + math.cos(a) * .36, .78, .5 + math.sin(a) * .2)], [.03, .05, .01], '#4c6c38', .02, flat=.5) for a in np.arange(7) * .9]

@place('volcano', rocky, rim=(1, .4, .1), rim2=(1, .2, .1), amb=.22)
def _():
    q = random.Random(7); back('#3c1814'); Zb((0, .8, -.85), (1.6, 1.3, .2), '#8c3018', .8, op='paint', skin=.4)
    for x, h, w in ((-1.1, 2.3, .5), (.95, 2.65, .55), (.2, 1.5, .5), (-.45, 1.75, .4)): Zt([(x, -.2, -.6), (x + .05, h * .5, -.62), (x - .03, h, -.64)], [w, w * .7, w * .22], '#4c3c3c', .06)
    for x, y0, y1 in ((-.98, 1.9, .3), (.82, 2.2, .3), (1.1, 1.4, .3)): P = [(x + math.sin(i * 1.4) * .06, y0 + (y1 - y0) * i / 6, -.32 + .06 * i) for i in range(7)]; Zt(P, [.05, .07, .08, .08, .09, .11, .16], '#ff6a14', .02, skin=.2, wet=2.3); [Zt([(p[0] + .02, p[1], p[2] + .07) for p in P], .02, '#ffd040', .02, op='paint', skin=0, wet=2.6)]
    Zb((0, .0, .3), (2.0, .22, 1.0), '#ff5a10', .03, skin=.4, wet=2.0)
    for i in range(16): x, z = q.uniform(-1.3, 1.3), q.uniform(-.2, 1.0); r = q.uniform(.1, .26); Zb((x, .15, z), (r, .09, r * .7), '#3c2c2c', .02)
    for x, z in ((-1.1, .55), (1.12, .5)): [Zb((x + q.uniform(-.1, .1), .22 + i * .11, z), (.24 - i * .04, .09, .2 - i * .03), '#5c4c4a', .012) for i in range(4)]
    for i in range(24): glowball(q.uniform(-1.3, 1.3), q.uniform(.5, 2.8), q.uniform(-.3, .3), q.uniform(.007, .018), '#ffa030', 3)
    [Zb((-.2 + math.sin(i) * .15 + i * .05, 1.9 + i * .22, -.7), (.26 + i * .05, .18, .1), '#4c2c2c', .1) for i in range(5)]

@place('void', lumpy, rim=(.8, .3, 1), rim2=(.2, 1, .9), amb=.4)
def _():
    q = random.Random(8); back('#120a24')
    for i in range(170): a = i * .21; r = .05 + i * .0085; x, y = .0 + math.cos(a) * r, 1.75 + math.sin(a) * r * .8; glowball(x + q.uniform(-.04, .04), y + q.uniform(-.04, .04), -.72, q.uniform(.007, .022), q.choice(('#c080ff', '#80e8ff', '#ffb0e0', '#ffffff')), q.uniform(1.4, 3)) if abs(x) < 1.35 else None
    Zb((0, 1.75, -.8), (.9, .75, .15), '#4c2470', .5, op='paint', skin=.5); Zb((0, 1.75, -.74), (.12, .1, .06), '#fff0ff', .03, skin=0, wet=3)
    for x, y, z, s, r in ((-1.0, 2.35, -.2, .24, 20), (.98, 2.5, -.3, .2, -35), (1.12, 1.35, .0, .22, 15), (-1.15, 1.2, .1, .2, -20), (-.5, 2.75, -.4, .12, 40)): Zx((x, y, z), (s, s * .5, s * .6), '#5c5470', .01, (20, r, r), rnd=.05); Zx((x + .03, y + s * .45, z), (s * .8, s * .1, s * .5), '#6c9458', .02, (20, r, r), rnd=.02)
    for i in range(7): Zx((-.9 + i * .3, .1 + i * .02 + (i % 2) * .03, .2 - i * .08), (.17, .05, .3), '#8c84a0', .006, (0, 8, 3 * (i % 3 - 1)), rnd=.03)
    Zp([(-.22, 0), (-.22, .75), (.22, .75), (.22, 0)], .04, '#a83c4c', (1.0, .32, -.3), (0, -18, -6), k=.01); Zb((1.12, .66, -.22), .03, '#d8a840', .008, skin=0, wet=.9)
    Zt([(-1.05, .2, .3), (-1.05, .5, .3)], .03, '#a8a0b8', .01, skin=0); Zb((-1.05, .68, .3), (.16, .2, .05), '#c8c0d8', .02, skin=0, wet=.9); Zr((-1.05, .68, .33), .14, .025, '#c8983c', .008, sy=1.3, skin=0, wet=.8)

if __name__ == '__main__':
    names = [w for w in WANT if w in PLACE] or list(PLACE); ss = 1 if DRAFT else 2
    for n in names: f, skin, k = PLACE[n]; studio(312, 352, ss, 24 if DRAFT else 64, k.get('rim', (1, .4, .15)), k.get('rim2', (.35, .5, 1)), k.get('amb', .3), transparent=False); sculpt(f, skin, wash=.55, brush=.5); shoot(os.path.join(RAW, f'place_{n}.png'))
    out = np.zeros((-(-len(names) // 4) * 352, 4 * 312, 3))
    for i, n in enumerate(names): out[i // 4 * 352:i // 4 * 352 + 352, i % 4 * 312:i % 4 * 312 + 312] = shrink(load(os.path.join(RAW, f'place_{n}.png')), ss)[..., :3]
    store(os.path.join(OBJ, 'places.png'), out); print('PLACES OK')
