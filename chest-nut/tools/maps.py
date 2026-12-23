# The grounds of the other maps, run by render.py ("-- floors" draws all, "-- floor_snow floor_swamp" just those).
# Like floor(): a height map with colors, one lap of it is one tile, then looked at from 30 degrees up and 45 around.
# What stands on them is in scenery.py. The game's list of maps is MAPS in src/art.js.
FN = 768
FY, FX_ = np.mgrid[:FN, :FN]
def F(beta, seed, low=1, s=0): a = fbm(FN, beta, seed, low); return (blurp(a, s) if s else a) - .5
def Fstep(a, lo, hi): return np.clip((a - lo) / (hi - lo), 0, 1)
def Fmix(col, h, t): t = np.clip(t, 0, 1)[..., None]; return col * (1 - t) + hexc(h) * t
def Fwave(a, b, warp): return np.sin(2 * math.pi * (a * FX_ + b * FY) / FN + warp)          # a and b whole numbers, so it tiles
def Fpave(cx, cy, seed, jit=.1, stagger=.5, wob=26, width=9, dome=9, tilt=.045):            # paving: height, which stone, a tone for each, how far inside
    r = np.random.default_rng(seed); best = np.full((FN, FN), 1e9); sec = best.copy(); own = np.zeros((FN, FN), int); A, B = FN / cx, FN / cy; k = 0; at = []
    around = lambda a: (a + FN / 2) % FN - FN / 2
    w1, w2 = F(2.6, seed + 1, 2, 3) * wob + F(2, seed + 2, 14, 2) * wob * .5, F(2.6, seed + 3, 2, 3) * wob + F(2, seed + 4, 14, 2) * wob * .5
    for i in range(cy):
        for j in range(cx):
            x, y = (j + stagger * (i % 2) + r.uniform(-jit, jit)) * A, (i + r.uniform(-jit, jit)) * B; at.append((x, y))
            d = np.maximum(np.abs(around(FX_ + w1 - x)) * B / A, np.abs(around(FY + w2 - y))); closer = d < best
            sec = np.where(closer, best, np.minimum(sec, d)); own = np.where(closer, k, own); best = np.minimum(best, d); k += 1
    at = np.array(at)[own]; gap = np.clip((sec - best - 5) / width, 0, 1); tl = r.uniform(-tilt, tilt, (k, 2))[own]; dx, dy = around(FX_ - at[..., 0]), around(FY - at[..., 1])
    return 5 + r.uniform(-2.5, 2.5, k)[own] + np.sqrt(gap) * dome + dx * tl[..., 0] + dy * tl[..., 1], own, r.uniform(0, 1, k)[own], gap, dx, dy
def Fcells(num, seed, warp=0):                 # dried mud: distance to the next crack, and which piece
    r = np.random.default_rng(seed); best = np.full((FN, FN), 1e9); sec = best.copy(); own = np.zeros((FN, FN), int); w1, w2 = F(2.4, seed + 1, 3, 2) * warp, F(2.4, seed + 2, 3, 2) * warp
    for k in range(num):
        x, y = r.uniform(0, FN, 2); d = np.hypot((FX_ + w1 - x + FN / 2) % FN - FN / 2, (FY + w2 - y + FN / 2) % FN - FN / 2); closer = d < best
        sec = np.where(closer, best, np.minimum(sec, d)); own = np.where(closer, k, own); best = np.minimum(best, d)
    return sec - best, own
def Fput(h, col, num, seed, make, where=None):  # little things strewn over it. make(r) -> height over the ground (0 = nothing there), color
    r = np.random.default_rng(seed)
    for _ in range(num):
        x, y = r.integers(0, FN, 2)
        if where is not None and r.random() > where[y, x]: continue
        b, c = make(r); m = b.shape[0] // 2; ix = np.ix_((y + np.arange(-m, m + 1)) % FN, (x + np.arange(-m, m + 1)) % FN); up = b > 0
        h[ix] = np.where(up, h[y, x] + b, h[ix]); col[ix] = np.where(up[..., None], c, col[ix])
def Fgrid(m): return np.mgrid[-m:m + 1, -m:m + 1].astype(float)[::-1]
def Fleaf(colors, lo=4, hi=7, fat=.45, high=2.2):
    def make(r):
        L = r.uniform(lo, hi); x, y = Fgrid(int(L) + 1); a = r.uniform(0, 6.3); u, v = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a); w = L * fat * np.clip(1 - (u / L) ** 2, 0, 1)
        on = np.abs(v) < w; c = hexc(colors[r.integers(len(colors))]) * r.uniform(.75, 1.15); return np.where(on, .6 + high * (1 - np.abs(v) / np.maximum(w, .1)) * r.uniform(.4, 1), 0), c * np.where(np.abs(v) < .7, .7, 1.0)[..., None]
    return make
def Fpeb(color, lo=2, hi=5, tall=.9):
    def make(r): q = r.uniform(lo, hi); x, y = Fgrid(int(q) + 1); return q * tall * np.sqrt(np.maximum(1 - (x ** 2 + y ** 2 * r.uniform(1, 1.6)) / q ** 2, 0)), hexc(color) * r.uniform(.6, 1.1)
    return make
def Fstick(colors, lo=8, hi=18, w=1.2):
    def make(r):
        L = r.uniform(lo, hi); x, y = Fgrid(int(L) + 1); a = r.uniform(0, 6.3); u, v = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a) + .02 * r.uniform(-1, 1) * (x * math.cos(a) + y * math.sin(a)) ** 2
        return np.where((np.abs(v) < w) & (np.abs(u) < L), 1 + 1.6 * np.sqrt(np.clip(1 - (v / w) ** 2, 0, 1)), 0), hexc(colors[r.integers(len(colors))]) * r.uniform(.8, 1.1)
    return make
def Fshow(name, h, col, wet=None, glow=None, amb=.3):       # wet: 0 to 1, how much of the sky it mirrors. glow: color it gives off by itself
    gu, gv = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2; ln = np.sqrt(gu ** 2 + gv ** 2 + 1)
    l = np.clip((gu * .72 - gv * .2 + .66) / ln, 0, 2); o = np.clip(1 - .075 * np.maximum(blurp(h, 5) - h, 0) - .03 * np.maximum(blurp(h, 14) - h, 0), .12, 1.1)
    c = col * (amb + l)[..., None] * o[..., None]
    if wet is not None: s = np.clip((gu * .8 - gv * .3 + .62) / ln, 0, 1) ** 14; c = c + (wet * s * .55)[..., None] * hexc('#c8d4d8')
    if glow is not None: c = c + glow
    c = np.clip(c, 0, 1); q = 3; W, H = FN * q, FN // 2 * q; sy, sx = np.mgrid[:H, :W]; sx, sy = (sx + .5) / q, (sy + .5) / q; out = np.zeros((H, W, 3)); todo = np.ones((H, W), bool)
    for t in np.arange(math.ceil(h.max()), math.floor(h.min()) - 1, -.5):
        y = sy + t * .61; u, v = np.floor(sx + 2 * y).astype(int) % FN, np.floor(2 * y - sx).astype(int) % FN; hit = todo & (h[v, u] >= t); out[hit] = c[v[hit], u[hit]]; todo &= ~hit
    save('t_floor_' + name, quantize(out.reshape(FN // 2, q, FN, q, 3).mean((1, 3)), .06)); print('FLOOR', name, round(float(h.min()), 1), round(float(h.max()), 1))

FLOORS = {}
def ground(f): FLOORS[f.__name__[2:]] = f; return f
@ground
def f_snow():                                  # wind-blown snow, frozen puddles in the hollows, dead grass where it was blown away
    big = F(3.2, 101, 1, 5); wind = F(2.8, 102, 2, 4); rip = Fwave(7, 17, wind * 34 + F(2, 103, 8, 2) * 3); rip = np.where(rip > 0, rip, rip * .5)
    h = big * 62 + rip * 2.6 * Fstep(wind, -.16, .1) + F(1.6, 104, 16, 2) * 3 + np.maximum(F(2.6, 105, 4, 6), 0) * 16
    col = mix('#76849c', '#bcc7d6', np.clip(.55 + big * 1.4 + F(2.4, 106, 3) * .7, 0, 1))
    bare = Fstep(F(2.8, 107, 2, 2) + F(1.6, 108, 12) * .35, .17, .25); h -= bare * 5; col = col * (1 - bare[..., None]) + mix('#3e322a', '#66564a', F(1.6, 109, 8) + .5) * bare[..., None]
    ice = Fstep(-big + F(2.4, 110, 5, 2) * .22, .17, .19); h = h * (1 - ice) + (-15 + F(2.6, 111, 2, 4) * 3) * ice; col = col * (1 - ice[..., None]) + mix('#2c4860', '#5c8098', F(2.6, 112, 2) * 1.3 + .5) * ice[..., None]
    crack = blurp(cracks(FN, 113, .006, 4), .7) * ice; col = Fmix(col, '#c8dae6', crack * 1.3)
    Fput(h, col, 1500, 114, Fstick(['#8a7650', '#6a5638', '#a08a60'], 3, 8, .8), bare * .8 * (1 - ice)); Fput(h, col, 190, 115, Fpeb('#8c8a90', 2, 6), (.1 + bare * .7) * (ice < .05))
    Fshow('snow', h, col, ice * .9, amb=.36)
@ground
def f_forest():                                # leaf litter over black soil, moss cushions, roots
    big = F(3, 121, 1, 4); root = blurp(np.exp(-((F(2.7, 122, 2, 2)) / .012) ** 2) * (F(2.6, 123, 1, 3) > .03), 1.6)
    h = big * 34 + F(2, 124, 6, 2) * 10 + F(1.4, 125, 14, 1) * 4 + root * 9
    col = mix('#2a1e16', '#54402c', F(1.8, 126, 4) + .5); moss = Fstep(F(2.6, 127, 2, 2) + F(1.5, 128, 14) * .3, .07, .16); h += moss * 5 + moss * F(1.2, 129, 30, 1) * 9
    Fput(h, col, 6500, 130, Fleaf(['#8a5228', '#946834', '#6a4026', '#a07c3c', '#5c4028', '#84381f'], 7, 12, .5, 3), np.clip(.95 - moss * .93, 0, 1))
    col = col * (1 - moss[..., None] * .85) + mix('#38441c', '#7c8a3c', F(1.5, 131, 10) + .5) * moss[..., None] * .85; r = np.clip(root * 1.4, 0, 1); col = col * (1 - r[..., None] * .85) + mix('#4a3626', '#7a604a', F(1.4, 132, 16) + .5) * r[..., None] * .85
    Fput(h, col, 160, 133, Fstick(['#5a4636', '#76604a'], 9, 22, 1.4)); Fput(h, col, 45, 134, Fpeb('#7a726a', 4, 9, .6), None)
    Fput(h, col, 420, 135, Fleaf(['#c08434', '#c8a044', '#a04c28'], 7, 11, .5, 3)); Fshow('forest', h, col)
@ground
def f_jungle():                                # a temple floor the jungle has swallowed: fallen green leaves, moss, creepers over everything
    st, own, tone, gap, dx, dy = Fpave(6, 6, 141, .08, .5, 20, 9, 8, .06); grit = F(1.4, 143, 10, 1)
    st = np.where(gap > .02, st + 5 + grit * 3 + F(2.4, 144, 5, 2) * 9 - blurp(cracks(FN, 145, .008), .8) * 6, 0); lost = Fstep(F(3.1, 146, 1, 4), -.05, .16)
    soil = 5 + lost * 15 + F(2.4, 147, 4, 3) * 14 + grit * 4; h = np.maximum(st, soil); on = np.clip((st - soil) / 2 + .3, 0, 1)
    col = mix('#231a12', '#48381f', F(1.7, 148, 5) + .5) * (1 - on[..., None]) + mix('#56584a', '#8a8a72', tone * .7 + F(2, 149, 3) * .5 + .15) * on[..., None]
    moss = Fstep(F(2.6, 150, 2, 2) + F(1.4, 151, 16) * .25, .06, .15); h += moss * 3 + moss * F(1.6, 152, 20, 2) * 9; col = col * (1 - moss[..., None] * .85) + mix('#2c5024', '#7a9440', F(1.4, 153, 10) + .5) * moss[..., None] * .85
    Fput(h, col, 1900, 154, Fleaf(['#3e7034', '#5a8c3a', '#84a444', '#2e5a36', '#8c7c34', '#4c8050'], 10, 19, .36, 4), np.clip(1.0 - on, .08, 1))
    for s, w in ((155, .014), (156, .012)):
        vine = blurp(np.exp(-(F(3, s, 1, 3) / w) ** 2), 1.3); h += np.clip(vine * 11, 0, 8); v = np.clip(vine * 1.6, 0, 1)[..., None]; col = col * (1 - v * .9) + mix('#4a3c20', '#7c6838', F(1.4, s + 9, 16) + .5) * v * .9
        Fput(h, col, 2600, s + 20, Fleaf(['#5c9438', '#84b048', '#447834'], 5, 9, .55, 3), np.clip(blurp(vine, 5) * 1.5 - .2, 0, 1))
    Fput(h, col, 60, 170, Fleaf(['#a03848', '#b85a70', '#c89038'], 3, 5, .6, 3)); Fshow('jungle', h, col, .12 + np.zeros((FN, FN)))
@ground
def f_swamp():                                 # black water between mud banks, duckweed drifting on it
    big = F(2.9, 181, 1, 4); h = big * 58 + F(2, 182, 6, 2) * 9 + F(1.4, 183, 14, 1) * 4; level = .5; water = Fstep(level - h, 0, 1.2); deep = Fstep(level - h, 0, 14)
    col = mix('#2e261a', '#5c4e34', F(1.8, 184, 4) * .9 + .5 + big * .6); grass = Fstep(F(2.4, 185, 3, 1) + big * .8, .1, .2)
    col = col * (1 - grass[..., None] * .8) + mix('#343c1c', '#6a7034', F(1.4, 186, 10) + .5) * grass[..., None] * .8; h += grass * (2 + F(1.1, 187, 40, 1) * 8)
    Fput(h, col, 5200, 188, Fstick(['#6a6a34', '#4c5028', '#8a7e48', '#3a4420'], 4, 9, .8), grass * .8); Fput(h, col, 260, 189, Fpeb('#77705e', 2, 6), .5 * (1 - water))
    wl = level + F(2.4, 190, 5, 2) * 3 + Fwave(5, 3, F(2.6, 191, 2, 3) * 26) * .35; h = np.where(water > .5, wl, h); w = water[..., None]
    shine = Fstep(Fwave(3, 3, F(2.8, 192, 1, 4) * 16 + F(2.2, 198, 8, 2) * 3), .55, 1) * deep      # the pale sky, broken up by slow ripples
    col = col * (1 - w) + (mix('#4c5638', '#22342e', deep) + shine[..., None] * np.array([.12, .17, .15])) * w
    weed = Fstep(F(2.8, 193, 2, 1) + F(1.3, 194, 20) * .4, .13, .2) * water; h += weed * .8; col = col * (1 - weed[..., None] * .9) + mix('#4a5e22', '#8c9c40', F(.8, 195, 60) + .5) * weed[..., None] * .9
    Fput(h, col, 900, 196, Fpeb('#8aa04a', 1.2, 2.4, .3), water * .5); Fput(h, col, 70, 197, Fleaf(['#6a4a24', '#54381e'], 4, 7), water)
    wet = np.where(water > .5, 1 - weed, .25 * (1 - grass)); Fshow('swamp', h, col, wet)
@ground
def f_lava():                                  # a black floor broken up by thick lava that wells out of the joints
    st, own, tone, gap, dx, dy = Fpave(6, 6, 201, .1, .5, 24, 10, 9, .07); grit = F(1.4, 203, 10, 1); lost = F(3, 204, 1, 4)
    st = np.where(gap > .02, st + 8 + grit * 3 + F(2.4, 205, 5, 2) * 10 - blurp(cracks(FN, 206, .010, 3), .8) * 9, -2) - Fstep(lost, .05, .2) * 34
    level = 5.5 + F(2.6, 207, 2, 5) * 9; m = (st < level).astype(float); body = blurp(m, 4); shore = blurp(m, 9)
    crust = Fstep(F(2.3, 208, 4, 1.5) + (shore - .5) * -.1, .07, .1) * m; lv = level + Fstep(body, .4, .95) * 4.5 + F(2.4, 209, 5, 3) * 5 + crust * 2.6 + crust * F(1.4, 210, 14, 1) * 5
    h = np.where(m > 0, lv, st); heat = np.clip(.18 + shore * .62 + F(2.4, 211, 4, 2) * 1.1 - blurp(crust, 2.5) * .55 + F(1.8, 212, 12, 1) * .5, 0, 1)
    stops = (0, .2, .4, .58, .76, .91, 1); cs = np.array([hexc(x) for x in ('#1c0e0e', '#4a1610', '#8c2414', '#bc3c18', '#d86c20', '#eca238', '#f4d878')]); fire = np.stack([np.interp(heat, stops, cs[:, i]) for i in range(3)], -1)
    col = mix('#2e2a2e', '#5a5254', np.clip(tone * .6 + F(2, 213, 3) * .5 + .2, 0, 1)); rock_ = mix('#1c1718', '#3a3030', F(1.6, 214, 8) + .5); c = crust[..., None]; hot = m[..., None] * (1 - c)
    col = (col * (1 - m[..., None]) + rock_ * m[..., None]); near = (blurp(m * (1 - crust), 11) * (1 - m * (1 - crust)))[..., None]; glow = fire * hot * .92 + near * (col + .07) * np.array([1.9, .62, .2]); col = col * (1 - hot) + fire * hot * .22
    Fshow('lava', h, col, hot[..., 0] * .35, glow, .26)
@ground
def f_desert():                                # rippled sand, a cracked pan where the wind has dug deep, old slabs
    big = F(3.3, 221, 1, 6); warp = F(2.9, 222, 1, 5); rip = Fwave(11, 24, warp * 46 + F(2.2, 223, 6, 2) * 3.4); rip = np.sign(rip) * np.abs(rip) ** .8
    pan = Fstep(-big + F(2.6, 224, 3, 2) * .25, .1, .16); h = big * 58 + rip * 2.2 * (1 - pan) * Fstep(big, -.2, .1) + F(1.2, 225, 24, .8) * 3; col = mix('#8c6438', '#c89c5e', np.clip(.5 + big * 1.1 + rip * .1 + F(1.8, 226, 5) * .6, 0, 1))
    gap, own = Fcells(260, 227, 14); r = np.random.default_rng(5); edge = Fstep(gap, 1.5, 6); hp = -11 + np.sqrt(edge) * 5 + r.uniform(-1, 1, 260)[own] - Fstep(14 - gap, 0, 14) * -1.2 + F(1.4, 228, 12, 1) * 3; h = h * (1 - pan) + hp * pan
    cp = mix('#74543a', '#b08a62', r.uniform(0, 1, 260)[own] * .7 + F(1.6, 229, 8) * .6 + .2) * (.35 + .65 * edge)[..., None]; col = col * (1 - pan[..., None]) + cp * pan[..., None]
    Fput(h, col, 620, 230, Fpeb('#a07a56', 1.5, 5), .1 + pan * .6); Fput(h, col, 34, 231, Fpeb('#94704e', 6, 12, .6), None); Fput(h, col, 70, 232, Fstick(['#d8c8a0', '#c4b08a'], 5, 11, 1.6)); Fshow('desert', h, col, amb=.32)
@ground
def f_prison():                                # square cold flags, drains, straw, tally marks and what never washed off
    st, own, tone, gap, dx, dy = Fpave(8, 8, 241, .0, 0, 7, 7, 5, .025); grit = F(1.4, 243, 10, 1); r = np.random.default_rng(12); k = own
    h = np.where(gap > .02, st + grit * 2.4 + F(2.4, 244, 4, 2) * 7 - blurp(cracks(FN, 245, .007), .8) * 6, 1 + grit * 2); col = mix('#3e4048', '#767680', np.clip(tone * .55 + F(2, 246, 3) * .6 + .2, 0, 1)) * (.45 + .55 * np.clip(gap * 2, 0, 1))[..., None]
    damp = Fstep(F(2.8, 247, 2, 2), .1, .16); blood = Fstep(F(3, 249, 2, 2) + F(1.8, 250, 8) * .2, .29, .36); col = col * (1 - damp[..., None] * .5); col = Fmix(col, '#4c1216', blood * .85)
    straw = Fstep(F(2.9, 248, 1, 3), .08, .2); Fput(h, col, 3000, 251, Fstick(['#a88c48', '#8a7038', '#c4a860', '#6e582c'], 6, 14, .9), straw * .75 + .012)
    for q in (10, 29, 51):                     # drains
        a, b = np.abs(dx), np.abs(dy); on = (own == q) & (a < 34) & (b < 34); frame = (a > 27) | (b > 27); bar = ((dx + 27) % 11 < 5) | (b < 3); iron_ = frame | bar
        h = np.where(on, np.where(iron_, 9 + frame * 2 + grit * 2, -22), h); col = np.where(on[..., None], np.where(iron_[..., None], mix('#4a3a34', '#7a6860', F(1.4, 252, 10) + .5), hexc('#060506')), col)
    for q, m in ((4, 5), (21, 9), (38, 5), (47, 13), (60, 7)):      # somebody counted the days
        for i in range(m):
            x = -26 + (i % 5) * 7 if i % 5 < 4 else None; row = -20 + i // 5 * 19
            line = (np.abs(dx - x - (dy - row) * .12) < 1.3) & (np.abs(dy - row) < 7) if x is not None else (np.abs(dy - row + (dx + 15) * .4) < 1.3) & (np.abs(dx + 15) < 15)
            line &= own == q; h = np.where(line, h - 2.5, h); col = np.where(line[..., None], hexc('#a8a4a0'), col)
    Fshow('prison', h, col, damp * .8 + blood * .25)
for _k, _f2 in FLOORS.items():
    if 'floors' in WANT or 'floor_' + _k in WANT: _f2()
