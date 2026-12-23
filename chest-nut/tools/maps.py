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
    r = np.random.default_rng(seed); where = None if where is None else np.broadcast_to(where, (FN, FN))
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
def Fline(h, col, pts, w, up, c):              # a bent line through pts, laid over the ground
    pts = np.array(pts, float); lo = np.floor(pts.min(0) - w - 2).astype(int); hi = np.ceil(pts.max(0) + w + 2).astype(int); x, y = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1)); d = np.full(x.shape, 99.)
    for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]): ux, uy = bx - ax, by - ay; t = np.clip(((x - ax) * ux + (y - ay) * uy) / max(ux * ux + uy * uy, 1e-6), 0, 1); d = np.minimum(d, np.hypot(x - ax - t * ux, y - ay - t * uy))
    on = np.clip(w - d + .5, 0, 1); X, Y = x % FN, y % FN; h[Y, X] = np.maximum(h[Y, X], np.where(on > 0, blurp(h, 3)[Y, X] + up, -99)); col[Y, X] = col[Y, X] * (1 - on[..., None] * .8) + hexc(c) * on[..., None] * .8
@ground
def f_spider():                                # a cave floor under old webs
    big = F(3, 301, 1, 4); st, own, tone, gap, dx, dy = Fpave(5, 5, 302, .34, .5, 70, 16, 16, .1); grit = F(1.4, 303, 10, 1)
    h = np.where(gap > .02, st + F(2.4, 304, 5, 2) * 20 - blurp(cracks(FN, 305, .009), .8) * 6, 0) + grit * 1.8 + big * 26; col = mix('#2c2830', '#6a6470', np.clip(tone * .5 + F(2, 306, 4) * .7 + .25, 0, 1)) * (.4 + .6 * np.clip(gap * 2, 0, 1))[..., None]
    silk = Fstep(F(2.6, 307, 2, 2) + F(1.4, 308, 14) * .3, .14, .24); col = col * (1 - silk[..., None] * .5) + mix('#77727c', '#b4aeb0', F(1.2, 309, 20) + .5) * silk[..., None] * .5; h = h + silk * (blurp(h, 6) - h) * .6
    Fput(h, col, 130, 310, Fpeb('#7a7280', 2, 7)); Fput(h, col, 60, 311, Fstick(['#c4b490', '#a4947a'], 5, 11, 1.7)); r = np.random.default_rng(312)
    for cx, cy, R, n in ((150, 170, 120, 13), (520, 90, 88, 11), (610, 430, 135, 14), (270, 560, 105, 12), (30, 420, 70, 10)):
        A = np.sort(np.linspace(0, 6.283, n, endpoint=False) + r.uniform(-.16, .16, n)); L = R * r.uniform(.8, 1.25, n)
        for a, l in zip(A, L): Fline(h, col, [(cx, cy), (cx + l * math.cos(a), cy + l * math.sin(a))], 1.0, 3, '#cfc9c6')
        for q in np.arange(.13, .95, .12):
            for i in range(n):
                if r.random() < .13: continue
                j = (i + 1) % n; a, b = np.array([math.cos(A[i]), math.sin(A[i])]) * L[i] * q, np.array([math.cos(A[j]), math.sin(A[j])]) * L[j] * q; m = (a + b) / 2 * .86; Fline(h, col, [a + (cx, cy), m + (cx, cy), b + (cx, cy)], .7, 2.6, '#b8b2b4')
    Fshow('spider', h, col, silk * .15 + .1)
@ground
def f_blood():                                 # a slow thick river between banks of black mud and bone
    big = F(2.9, 321, 1, 4); mid = F(2.9, 322, 1, 6) * 330; d = np.abs((FY - FN / 2 + mid + FN / 2) % FN - FN / 2) - 118 - F(2.6, 323, 2, 3) * 130; h = np.clip(d * .34, -26, 13) + big * 26 + F(2, 324, 6, 2) * 9 + F(1.4, 325, 14, 1) * 5 + 3
    level = 0; b = Fstep(level - h, 0, 1.2); deep = Fstep(level - h, 0, 12); near = Fstep(9 - h, 0, 9)
    col = mix('#241a18', '#5a4840', F(1.8, 326, 4) * .9 + .45 + big * .5); col = Fmix(col, '#46191a', near * .75); clot = Fstep(F(2.6, 327, 3, 2) + F(1.4, 328, 14) * .3, .16, .24) * (1 - b); h += clot * 3; col = Fmix(col, '#5c1c1c', clot * .7)
    Fput(h, col, 330, 329, Fpeb('#6c605c', 2, 7), .8 * (1 - b)); Fput(h, col, 230, 330, Fstick(['#c8b894', '#a8967a', '#8c7c66'], 5, 13, 1.9), .8 * (1 - b)); Fput(h, col, 60, 331, Fpeb('#c0b08c', 5, 8, .9), 1 - b)
    flow = Fwave(0, 9, F(2.8, 332, 1, 4) * 26 + F(2.2, 333, 6, 2) * 4); lv = level + flow * 1.5 + F(2.4, 334, 5, 3) * 9; h = np.where(b > .5, lv, h); w = b[..., None]; foam = blurp(np.exp(-((flow - .3 + F(2.2, 335, 5, 1.5) * 2.4) / .16) ** 2), .8) * b * (.35 + .65 * (F(2.8, 337, 2, 3) > 0))
    col = col * (1 - w) + (mix('#7c1e20', '#480c12', np.clip(deep * .8 + F(2.6, 338, 3) * 1.1, 0, 1)) + foam[..., None] * np.array([.22, .06, .06])) * w; Fput(h, col, 70, 336, Fpeb('#9c3030', 2, 4.5, .55), b)
    Fshow('blood', h, col, np.where(b > .5, 1, .3 * near + clot * .5))
def Fsigns(h, col, own, dx, dy, which, seed, size=14.5, cut=2.5, ink='#2e1c12', gold=None):      # rows of made-up picture writing cut into some of the stones
    r = np.random.default_rng(seed)
    for q in which:
        s = own == q; m = np.zeros((FN, FN), bool)
        for i in range(-1, 2):
            for j in range(-1, 2):
                x, y = (dx - i * size * 2) / 2.2, (dy - j * size * 2) / 2.2; k = r.integers(8); e = size * .34; a, b = np.abs(x), np.abs(y); c = np.hypot(x, y)
                m |= [(np.abs(c - e * .7) < 1.5) | (c < 1.8), ((a < 1.5) & (b < e)) | ((np.abs(y + e * .3) < 1.5) & (a < e * .7)), (np.abs(y - np.sin(x * .55) * 3.2) < 1.6) & (a < e), (np.abs(a - (y + e) * .5) < 1.5) & (b < e) | (np.abs(y - e) < 1.5) & (a < e),
                      (np.abs(x) < e) & (np.abs(np.abs(y) - e * .55) < 1.5) | (np.abs(x - e) < 1.5) & (b < e * .6), (np.abs(np.hypot(x, y * 1.9) - e * .8) < 1.6) | (c < 2.2), (a + b < e) & (a + b > e - 3.4), (np.abs(x + e * .5) < 1.5) & (b < e) | (np.hypot(x, y + e * .5) < 3)][k]
        m &= s & (np.abs(dx) < 43) & (np.abs(dy) < 43); h[m] -= cut; col[m] = hexc(gold if gold and r.random() < .5 else ink)
@ground
def f_pyramid():                               # the burial chamber: fitted sandstone, rows of signs, sand that trickled in
    st, own, tone, gap, dx, dy = Fpave(6, 6, 341, .0, .5, 6, 7, 5, .025); grit = F(1.4, 343, 10, 1); h = np.where(gap > .02, st + grit * .9 + F(2.4, 344, 4, 2) * 6 - blurp(cracks(FN, 345, .008), .8) * 7, 0)
    col = mix('#6a4c30', '#a8804e', np.clip(tone * .7 + F(2, 346, 3) * .6 + .12, 0, 1)) * (.4 + .6 * np.clip(gap * 2, 0, 1))[..., None]; Fsigns(h, col, own, dx, dy, (1, 4, 8, 15, 19, 22, 27, 30, 33), 347, gold='#d8a040')
    edge = (np.maximum(np.abs(dx), np.abs(dy)) > 46) & (np.maximum(np.abs(dx), np.abs(dy)) < 50) & np.isin(own, (1, 4, 8, 15, 19, 22, 27, 30, 33)); h[edge] -= 3; col[edge] = hexc('#3a5a78')
    sand = blurp(F(3, 348, 1, 4), 2) * 62 + 1 + Fwave(9, 13, F(2.8, 349, 1, 4) * 30) * 1.2; on = np.clip((sand - h) / 2 + .3, 0, 1)[..., None]; h = np.maximum(h, sand); col = col * (1 - on) + mix('#94683a', '#c89c5e', F(1.8, 350, 6) + .5) * on
    Fput(h, col, 260, 351, Fpeb('#a88458', 1.5, 6), .15 + .85 * on[..., 0]); Fput(h, col, 60, 352, Fpeb('#e8b84c', 2.4, 3.4, .35)); Fshow('pyramid', h, col, amb=.28)
@ground
def f_temple():                                # black and pale marble, a bronze ring let into some, wax and age on all of it
    st, own, tone, gap, dx, dy = Fpave(6, 6, 361, .0, 0, 3, 5, 3, .018); k = np.arange(36).reshape(6, 6); pale = np.isin(own, k[(k // 6 + k % 6) % 2 == 0]); grit = F(1.4, 363, 10, 1)
    vein = blurp(np.exp(-(F(2.3, 364, 2, 1) / .016) ** 2), .8); broke = Fstep(F(3, 365, 1, 3), .13, .17); crack = blurp(cracks(FN, 366, .007), .8); h = np.where(gap > .02, st + grit * .35 - crack * 7 - broke * (4 + (F(1.8, 367, 9, 1) > 0) * 5), 0)
    a, b = mix('#8c8880', '#c0bab0', tone * .5 + F(2.2, 368, 3) * .9 + .3), mix('#262830', '#484c58', tone * .5 + F(2.2, 369, 3) * .9 + .3); col = np.where(pale[..., None], a, b); v = vein[..., None] * .6; col = col * (1 - v) + np.where(pale[..., None], hexc('#6a6468'), hexc('#8a8c98')) * v; col = col * (.35 + .65 * np.clip(gap * 2, 0, 1))[..., None]
    for q in (1, 10, 14, 23, 30, 33):          # inlaid: eight points around a moon
        c = np.hypot(dx, dy); t = np.arctan2(dy, dx); e = np.minimum(np.maximum(np.abs(dx), np.abs(dy)), (np.abs(dx) + np.abs(dy)) * .7071); sq1, sq2 = np.maximum(np.abs(dx), np.abs(dy)), (np.abs(dx) + np.abs(dy)) * .7071; on = (own == q) & ((np.abs(e - 33) < 2.4) | (np.abs(np.maximum(sq1, sq2) - 24) < 1.6) | (c < 15) & (np.hypot(dx - 5, dy + 5) > 12)); h[on] += .8; col[on] = (mix('#8a5c28', '#d8a24c', F(1.6, 370, 8) + .5))[on]
    dirt = np.clip(broke + Fstep(F(2.6, 371, 2, 2), .16, .3) * .5, 0, 1)[..., None] * .75; col = col * (1 - dirt) + mix('#352c28', '#6c6058', F(1.6, 372, 8) + .5) * dirt
    Fput(h, col, 520, 373, Fpeb('#a8a298', 1.5, 6), .04 + broke); Fput(h, col, 90, 374, Fpeb('#e0d2a8', 3, 6, .25)); Fput(h, col, 260, 375, Fleaf(['#8c2838', '#a84050', '#6c1c2c'], 4, 6, .6, 2.5), Fstep(F(2.8, 376, 2, 3), .02, .2)); Fshow('temple', h, col, .55 * (1 - dirt[..., 0]))
@ground
def f_oasis():                                 # sand, then a ring of grass, then clear water
    big = F(3.2, 381, 1, 5); h = big * 74 + F(2, 382, 6, 2) * 6 + 5; level = -9; warp = F(2.9, 383, 1, 5); rip = Fwave(11, 22, warp * 44 + F(2.2, 384, 6, 2) * 3.4); dry = Fstep(h, 7, 13); green = Fstep(h, level + 1, level + 5) * (1 - Fstep(h + F(1.8, 385, 7, 1) * 16, 4, 9))
    h += rip * 1.9 * dry + F(1.2, 386, 24, .8) * 3; col = mix('#8c6438', '#cca264', np.clip(.5 + big + rip * .08 + F(1.8, 387, 5) * .6, 0, 1)); wetsand = 1 - Fstep(h, level, level + 9); col = Fmix(col, '#5c4228', wetsand * .7)
    col = Fmix(col, '#4a5c26', green * .75); Fput(h, col, 9500, 388, Fstick(['#6c8c34', '#88a844', '#4c7030', '#a0b454'], 5, 11, .9), green * .95); Fput(h, col, 130, 389, Fpeb('#d06880', 2, 3.4, .7), green); Fput(h, col, 120, 390, Fpeb('#e0d8a0', 2, 3, .7), green)
    Fput(h, col, 240, 391, Fpeb('#ac8a62', 2, 6), .5); water = Fstep(level - h, 0, 1.2); deep = Fstep(level - h, 0, 17); h = np.where(water > .5, level + Fwave(4, 5, F(2.6, 392, 2, 3) * 26) * .6 + F(2.4, 393, 5, 2) * 3, h); w = water[..., None]
    net = blurp(np.exp(-(F(2.2, 394, 5, 1.5) / .03) ** 2), 1) * (1 - deep * .6); col = col * (1 - w) + (mix('#6cae9c', '#1f5c6c', deep) + net[..., None] * np.array([.16, .2, .17])) * w
    Fput(h, col, 44, 395, Fpeb('#7c9c44', 5, 10, .12), water * (1 - deep)); Fshow('oasis', h, col, np.where(water > .5, .8, wetsand * .3), amb=.34)
@ground
def f_mist():                                  # a graveyard on a moor: dead grass, black puddles, a path nobody uses
    big = F(3, 401, 1, 4); path_ = np.abs((FX_ - FN / 2 + F(2.9, 402, 1, 6) * 300 + FN / 2) % FN - FN / 2); way = 1 - Fstep(path_ + F(2, 403, 6, 2) * 40, 44, 62); h = big * 40 + F(2, 404, 6, 2) * 10 + F(1.4, 405, 14, 1) * 4 - way * 5
    col = mix('#2a2a24', '#585648', F(1.8, 406, 4) + .5); grass = (1 - way) * Fstep(F(2.4, 407, 3, 2), -.16, .02); col = col * (1 - grass[..., None] * .7) + mix('#3a3c36', '#6e6e66', F(1.4, 408, 10) + .5) * grass[..., None] * .7; h += grass * 3
    Fput(h, col, 6800, 409, Fstick(['#68685e', '#50524c', '#86847a', '#989488', '#5c6a54'], 5, 11, .9), grass * .95); cob, own = Fcells(520, 410, 8); on = way * (F(2.4, 411, 3, 2) > -.05) * Fstep(cob, 2, 6); h += np.sqrt(on) * 6; r = np.random.default_rng(9); col = col * (1 - on[..., None]) + mix('#50545a', '#8a8e92', r.uniform(0, 1, 520)[own] * .7 + F(1.6, 412, 8) * .5 + .1) * on[..., None]
    level = -9; water = Fstep(level - h, 0, 1.2); deep = Fstep(level - h, 0, 10); h = np.where(water > .5, level + F(2.4, 413, 4, 3) * 2, h); w = water[..., None]; col = col * (1 - w) + mix('#5c6a70', '#26323a', deep) * w
    Fput(h, col, 480, 414, Fleaf(['#6c5038', '#4c3a2c', '#86684a'], 5, 8, .5, 2.5), .25 + way * .4); Fput(h, col, 190, 415, Fpeb('#84868a', 2, 6), .7); Fshow('mist', h, col, np.where(water > .5, 1, .2 * way), amb=.36)
for _k, _f2 in FLOORS.items():
    if 'floors' in WANT or 'floor_' + _k in WANT: _f2()
