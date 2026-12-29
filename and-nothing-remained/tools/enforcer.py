# The enforcer: twice as big as anybody else, a bald gray gas mask with a red sign on its forehead, a heavy padded coat with a high collar, a jetpack and a
# rail gun. tools/sprites.py runs this when it is told "enforcer". He is sculpted as big as a man and made K times as big at the very end.
# Same axes as the soldier: y up, his feet at 0, facing -z, his right hand on +x. The rail gun, the hands and the boots are multiplayer64's own.
_t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(_t[_t.index('v3_ = lambda'):_t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
_w = open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(); exec(_w[_w.index('def rotx'):_w.index('# ---- the trunk, upright')])      # and what the iron warden is
FIST, PALM, BOOT, RAIL, HANDR, HANDL = 59, 60, 61, 68, 73, 74
K_, S_ = 1.95, 1.18                                             # how much bigger than a man, and on top of that his gun, hands and boots
COAT, PAD, STRAP, HIDE, IRON, STEEL, RIVET, BLACK, PANTS, GUM, RED_, RUST, BRASS = v3_(.175, .160, .148), v3_(.215, .198, .182), v3_(.105, .092, .082), v3_(.235, .165, .115), v3_(.225, .222, .218), v3_(.330, .330, .325), v3_(.440, .430, .400), v3_(.018, .018, .020), v3_(.130, .122, .114), v3_(.345, .345, .335), v3_(.520, .085, .055), v3_(.330, .190, .115), v3_(.420, .300, .150)
TY = [.62, .78, .92, 1.06, 1.20, 1.34, 1.45, 1.53, 1.60]; TX = [.235, .262, .262, .275, .315, .340, .310, .210, .110]; TZ = [.190, .210, .205, .212, .232, .238, .205, .160, .100]; TC = [.01, .0, -.005, -.010, -.010, .0, .012, .02, .02]
exec(_w[_w.index('def on('):_w.index('def trunk')])             # places on the trunk, straps, buckles, studs

def turn_tube(L, c, d, prof, col, shine=.5, seg=22):             # something round along d from c: prof is (how far along, how thick)
    d = unit(np.array(d, float)); c = np.array(c, float); L.tube([c + d * a for a, _ in prof], [r for _, r in prof], col, shine, seg)
def trunk():
    L = Lumps(); m, n = 110, 120; y = np.linspace(.60, 1.60, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; rx, rz, c = [soft(TY, q, y) for q in (TX, TZ, TC)]
    q = (y - .60) / .098; pad = (np.abs(np.sin(q * math.pi)) ** .55) * .022 - .010; f = pad + .005 * np.sin(a * 9 + y * 11) * np.sin(y * 31 + a * 2) + .004 * np.sin(a * 21 + 3 * np.sin(y * 17))      # padded in rolls
    Q = np.stack([np.sin(a) * (rx + f), y * np.ones_like(a), c - np.cos(a) * (rz + f)], -1); L.grid(Q, worn(COAT, Q, 1) * (.80 + 14 * np.maximum(pad + .010, 0))[..., None], .2, True)
    # the flap down the front with its clasps, and a plate over the chest
    band(L, [(.10, 1.50), (.09, 1.2), (.08, .92), (.08, .70)], .125, PAD * .9, .020, .014, .22, 40); [block(L, on(.10, h, .040)[0], (.040, .013, .010), RIVET * .8, None, .8) for h in (1.44, 1.30, .84)]
    u, v = np.meshgrid(np.linspace(-.80, .80, 40), np.linspace(1.10, 1.40, 26)); X = np.array([[on(float(p) * (1 - .30 * max(0, (1.26 - h) / .16)), float(h), .034)[0] for p, h in zip(r, s)] for r, s in zip(u, v)]); L.grid(X, worn(IRON * .72, X, 6, .30), .5)
    for E_ in ([(-.80, 1.25), (-.80, 1.40)], [(.80, 1.25), (.80, 1.40)], [(-.80, 1.40), (0, 1.41), (.80, 1.40)], [(-.56, 1.10), (0, 1.095), (.56, 1.10)], [(-.80, 1.25), (-.56, 1.10)], [(.80, 1.25), (.56, 1.10)]): band(L, E_, .022, IRON * .95, .012, .036, .6, 14)
    [stud(L, on(p, h, .050)[0], .011) for p, h in ((-.72, 1.37), (.72, 1.37), (-.72, 1.27), (.72, 1.27), (-.48, 1.12), (.48, 1.12), (0, 1.385), (0, 1.12))]
    band(L, [(-.22, 1.36), (-.30, 1.24), (-.40, 1.14)], .030, RED_ * .62, .004, .046, .2, 12)      # a stripe that was red once
    # belt, harness, pouches
    band(L, [(t, .955 - .012 * math.cos(t)) for t in np.linspace(-math.pi, math.pi, 17)], .070, STRAP, .022, .020, n=70); block(L, on(0, .945, .050)[0], (.046, .034, .012), RIVET * .75, None, .75, .3); block(L, on(0, .945, .062)[0], (.028, .018, .006), BLACK * 2, None, .3, .3)
    for s in (-1, 1):
        band(L, [(s * 1.05, 1.49), (s * .86, 1.42), (s * .92, 1.20), (s * 1.10, .97)], .052, HIDE * .8, .018, .046); buckle(L, s * .86, 1.27, .034, .024, .070); band(L, [(s * 2.1, 1.49), (s * 2.2, 1.30), (s * 2.3, .97)], .052, HIDE * .8, .018, .016)
        for t in (.52, .92, 1.32): p, nn = on(s * t, .885, .045); A = roty(-s * t); block(L, p, (.044, .058, .034), PAD * .72, A, .2, .3); block(L, p + v3_(0, .036, 0) + nn * .006, (.047, .024, .035), PAD * .95, A, .2, .3); stud(L, p + nn * .044 + v3_(0, .018, 0), .009)
    # the collar: stiff and padded, up to the filters in front and over the back of his head behind
    m, n = 34, 90; t = np.linspace(0, 1, m)[:, None]; A = np.linspace(-math.pi + .16, math.pi - .16, n)[None]      # 0 is his back
    for inn in (0, 1):
        r = .150 + .050 * t ** .8 + .016 * np.sin(t * math.pi * 3) ** 2 * (1 - inn) - .034 * inn; h = 1.475 + (.215 + .075 * np.cos(A * .9)) * t - .012 * inn; fr = np.clip((np.abs(A) - 2.2) / .9, 0, 1); Q = np.stack([np.sin(A) * r * 1.22, h * np.ones_like(A), .022 + np.cos(A) * r * (1.05 + .10 * fr)], -1); L.grid(Q, (PAD * .55 if inn else worn(PAD, Q, 5, .2) * (.72 + .45 * np.abs(np.sin(t * math.pi * 3)) ** .6)[..., None]), .2)
        if not inn: outer = Q
    L.tube(outer[-1, ::2] - v3_(0, .006, 0) + 0, .021, PAD * 1.12, .2, 10); [L.tube(outer[::2, k], .017, PAD * 1.05, .2, 8) for k in (0, -1)]; [stud(L, outer[k, j] * v3_(1.03, 1, 1) - v3_(0, 0, .014), .012) for k in (9, 20) for j in (3, -4)]
    # the shoulders: padding, and a heavy plate over it
    for s in (-1, 1):
        c0 = v3_(s * .315, 1.435, .005); u, v = np.meshgrid(np.linspace(-math.pi, math.pi, 40), np.linspace(-.35, 1.62, 20)); D = np.stack([s * np.sin(v), np.cos(v) * np.cos(u), np.cos(v) * np.sin(u)], -1); P = c0 + D * v3_(.150, .165, .170); L.grid(P, worn(PAD, P, 8, .2) * (.75 + .35 * np.abs(np.sin(v * 6)))[..., None], .2)
        for k, (v0, v1, r) in enumerate(((.10, 1.10, .170), (-.45, .34, .181))):
            u, v = np.meshgrid(np.linspace(-1.15, 1.15, 26), np.linspace(v0, v1, 14)); D = np.stack([s * np.sin(math.pi / 2 - v), np.cos(math.pi / 2 - v) * np.cos(u * .8), np.sin(u) * (.60 + .40 * np.cos(u * .5))], -1); P = c0 + D * (r * v3_(1.02, .95, .98)); L.grid(P, worn(IRON * (.95 if k == 0 else .72), P, 3 + k, .28), .5)
            [strip(L, P[i], D[i], .024, .012, STEEL * .75, .6) for i in (0, -1)]; [strip(L, P[:, i], D[:, i], .022, .011, STEEL * .7, .6) for i in (0, -1)]; [stud(L, P[1, i] + D[1, i] * .012, .011) for i in (3, 9, 16, 22)]
    # the jetpack: two tanks with a nozzle each, the turbine between them
    B = v3_(0, 1.26, .305); block(L, B, (.105, .235, .085), IRON * .66, None, .45, .2, 16); block(L, B + v3_(0, .255, .01), (.150, .035, .075), IRON * .9, None, .5, .3); block(L, B + v3_(0, -.215, .01), (.150, .030, .070), IRON * .9, None, .5, .3)
    turn_tube(L, B + v3_(0, .085, .060), (0, 0, 1), ((0, .088), (.045, .090), (.052, .080), (.040, .072)), STEEL * .8, .6, 26); turn_tube(L, B + v3_(0, .085, .085), (0, 0, 1), ((0, .070), (.006, .070)), BLACK, .2, 26); turn_tube(L, B + v3_(0, .085, .075), (0, 0, 1), ((0, .024), (.040, .022), (.048, .010)), STEEL, .7, 14)
    for k in range(7): q = k * 2 * math.pi / 7; L.tube([B + v3_(.020 * math.cos(q), .085 + .020 * math.sin(q), .098), B + v3_(.074 * math.cos(q + .35), .085 + .074 * math.sin(q + .35), .104)], .009, STEEL * .65, .6, 6)
    [block(L, B + v3_(0, -.055 - .030 * k, .088), (.074, .008, .010), BLACK * 2.5, None, .3) for k in range(4)]; block(L, B + v3_(.0, -.055 - .165, .090), (.050, .014, .008), RED_ * .8, None, .3)
    for s in (-1, 1):
        T0 = B + v3_(s * .182, 0, .015); turn_tube(L, T0 + v3_(0, -.265, 0), (0, 1, 0), ((0, .060), (.025, .092), (.060, .104), (.300, .104), (.470, .104), (.520, .090), (.550, .058), (.562, .020)), worn(STEEL * .74, np.zeros((1, 3)), 1)[0], .5, 26)
        for h, w in ((-.150, .017), (.020, .012), (.170, .017)): turn_tube(L, T0 + v3_(0, h - w, 0), (0, 1, 0), ((0, .104), (.002, .112), (w * 2, .112), (w * 2 + .002, .104)), IRON * .8 if w > .015 else RED_ * .75, .5, 26)
        turn_tube(L, T0 + v3_(0, -.245, 0), (s * .10, -1, .16), ((0, .040), (.030, .058), (.050, .050), (.085, .062), (.150, .094), (.155, .086), (.110, .062)), RUST * .85, .5, 24); turn_tube(L, T0 + v3_(0, -.325, .012), (s * .10, -1, .16), ((0, .056), (.004, .056)), BLACK, .1, 20)
        L.tube([T0 + v3_(0, .295, 0), T0 + v3_(-s * .020, .345, .0), T0 + v3_(-s * .080, .345, .0), B + v3_(s * .060, .285, .0)], .017, BRASS * .8, .6, 10); L.tube([B + v3_(s * .080, -.235, .03), B + v3_(s * .130, -.300, .03), T0 + v3_(-s * .010, -.300, .012)], .014, BLACK * 4, .5, 8)
        u, v = np.meshgrid(np.linspace(0, 1, 8), np.linspace(0, 1, 8)); fin = lambda o: np.stack([T0[0] + s * (.095 + .110 * u), T0[1] - .02 - .150 * v * (1 - .25 * u) - .075 * u + .11, T0[2] + .015 + o * (1 - .5 * u)], -1); [L.grid(fin(o), IRON * .82, .5) for o in (.012, -.012)]; L.tube([fin(0)[0, 0], fin(0)[0, -1], fin(0)[-1, -1], fin(0)[-1, 0]], .012, STEEL * .7, .6, 8)      # a stubby fin
        L.tube([B + v3_(s * .105, .16, -.03), v3_(s * .20, 1.50, .14), on(s * 2.2, 1.45, .03)[0]], .018, BLACK * 4, .4, 8)
    return L

SIGN = [((0, -.036), (.017, .004), (.008, .052), (0, .064), (-.008, .052), (-.017, .004)), ((.024, .006), (.058, .034), (.050, .046), (.018, .028)), ((-.024, .006), (-.058, .034), (-.050, .046), (-.018, .028)), ((.018, .038), (.040, .060), (.030, .070), (.014, .056)), ((-.018, .038), (-.040, .060), (-.030, .070), (-.014, .056))]      # what is painted on his forehead
def inside(poly, x, y):
    r = np.zeros(x.shape, bool); n = len(poly)
    for i in range(n): (x0, y0), (x1, y1) = poly[i], poly[(i + 1) % n]; r ^= ((y0 > y) != (y1 > y)) & (x < (x1 - x0) * (y - y0) / ((y1 - y0) if y1 != y0 else 1e-9) + x0)
    return r
def helmet():                                                   # around the middle of his head
    L = Lumps(); R3 = v3_(.120, .150, .142); m, n = 70, 90; t = np.linspace(0, math.pi, m)[:, None]; a = np.arange(n)[None] * 2 * math.pi / n; y = np.cos(t); jaw = np.clip(-y, 0, 1); front = np.clip(np.cos(a), 0, 1)
    Q = np.stack([np.sin(t) * np.sin(a) * R3[0] * (1 - .10 * jaw), y * np.ones_like(a) * R3[1], -np.sin(t) * np.cos(a) * R3[2] * (1 + .10 * jaw * front)], -1); L.grid(Q, worn(GUM, Q, 3, .22) * (.92 + .10 * y)[..., None], .5, True)
    d = lambda x, y_, o=0.: v3_(x, y_, -R3[2] * math.sqrt(max(.02, 1 - (x / R3[0]) ** 2 - (y_ / R3[1]) ** 2)) - o)
    L.tube([v3_(0, math.cos(q) * (R3[1] + .003), math.sin(q) * (R3[2] + .003)) for q in np.linspace(-.42, 1.9, 24)], .009, GUM * .72, .45, 8)      # the seam over the top
    L.tube([v3_(math.sin(q) * R3[0] * .895, .070 - .02 * math.cos(q), -math.cos(q) * R3[2] * .90) for q in np.linspace(.95, 2 * math.pi - .95, 40)], .012, STRAP, .25, 8, .6)      # its straps
    [L.tube([v3_(s * .098, -.030, -.085), v3_(s * .124, -.020, .0), v3_(s * .085, -.02, .112)], .012, STRAP, .25, 8, .6) for s in (-1, 1)]
    u, v = np.meshgrid(np.linspace(-.064, .064, 150), np.linspace(-.044, .074, 140)); yy = .078 + v * .86; Z = -R3[2] * np.sqrt(np.maximum(.02, 1 - (u / R3[0]) ** 2 - (yy / R3[1]) ** 2)) - .0032; P = np.stack([u, yy, Z], -1); wear = rough3(P * 2.2, 11) + .5 * rough3(P * 5, 2); k = np.zeros(u.shape, bool)
    for poly in SIGN: k |= inside(poly, u, v)
    L.grid(P, RED_ * (.95 + .25 * rough3(P, 4))[..., None], .3, keep=k & (wear > -.42)); L.V[-1] = L.V[-1]
    L.ball((0, -.082, -.108), (.074, .062, .062), GUM * .80, .45, 18)      # what the filters sit on
    for s in (-1, 1):
        c, dr = d(s * .053, .012, -.012), unit(v3_(s * .30, -.02, -1)); turn_tube(L, c, dr, ((0, .046), (.018, .054), (.036, .054), (.042, .047), (.034, .041)), IRON * .62, .65, 28); turn_tube(L, c + dr * .030, dr, ((0, .043), (.004, .041), (.010, .030), (.013, .012)), v3_(.035, .038, .042), 1.0, 28); L.ball(c + dr * .042 + v3_(-.014, .016, -.002), (.0085, .0065, .004), v3_(.55, .58, .60), 1, 8)
        [stud(L, c + dr * .040 + (np.cross(dr, v3_(0, 1, 0)) * math.cos(q) + v3_(0, 1, 0) * math.sin(q)) * .050, .0055) for q in np.arange(6) * math.pi / 3 + .3]
        c, dr = v3_(s * .062, -.092, -.128), unit(v3_(s * .74, -.34, -.80)); turn_tube(L, c, dr, ((0, .032), (.014, .040), (.020, .049), (.066, .049), (.072, .044)), IRON * .85, .5, 26); turn_tube(L, c + dr * .070, dr, ((0, .040), (.004, .040)), BLACK * 1.5, .3, 24)
        for r in (.034, .022, .010): x = unit(np.cross(dr, v3_(0, 1, 0))); w = np.cross(x, dr); L.tube([c + dr * .077 + (x * math.cos(q) + w * math.sin(q)) * r for q in np.linspace(0, 2 * math.pi, 21)], .0040, STEEL * .9, .6, 6)
        turn_tube(L, c + dr * .034, dr, ((0, .049), (.002, .0525), (.012, .0525), (.014, .049)), STEEL * .55, .6, 26)
    turn_tube(L, v3_(0, -.090, -.155), (0, -.20, -1), ((0, .034), (.016, .034), (.020, .028), (.026, .028), (.028, .020)), IRON * .55, .55, 20); [block(L, v3_(0, -.082 - .013 * k, -.183 + .0025 * k), (.017, .0032, .004), STEEL * .8, None, .5) for k in range(3)]
    for s in (-1, 1): turn_tube(L, v3_(s * .108, .0, .012), (s, 0, 0), ((0, .038), (.016, .036), (.022, .026)), IRON * .75, .5, 18); stud(L, v3_(s * .132, 0, .012), .012)
    L.ball((0, -.16, .015), (.082, .075, .085), BLACK * 3, .1, 12); return L

exec(_w[_w.index('SCENE = {}'):_w.index('SHX, SHY')].replace('* 1.55', '* 1.42'))      # joints, the gun's place, boots and hands
SHX, SHY, UA, FA, THI, SHN = .300, 1.440, .325, .315, .440, .450
def make(anim, idx, **o): return dict(gun='enforcer', anim=anim, idx=idx, eyes=False, muzzle=[0, 1.4, -1], eye=[0, 1.7, -.2], fwd=[0, 0, -1], **o)
def stride(k, S, up): return {0: ((S, 0, .28), (-S, .05, -.55)), 1: ((0, 0, 0), (S * .1, up, -.45)), 2: ((-S, .05, -.55), (S, 0, .28)), 3: ((S * .1, up, -.45), (0, 0, 0))}[k]
HOLD = dict(gun_=((.140, 1.140, -.235), .50, -.14, .10), tw=.34)      # across his belly, both hands on it
POSE = [make('idle', 0, **HOLD)]
for k in range(4): r, l = stride(k, .27, .13); POSE.append(make('walk', k, legs=(r, l), drop=(.045, 0, .045, 0)[k], lean=.07, sway=(0, .030, 0, -.030)[k], **HOLD))
AIM = dict(gun_=((.130, 1.375, -.235), 0, .0, 0), tw=.58, legs=((-.16, 0, 0), (.16, 0, 0)), nod=.03)
POSE += [make('aim', 0, **AIM), make('fire', 0, lean=-.13, **dict(AIM, gun_=((.130, 1.420, -.160), 0, .13, 0)))]
POSE += [make('brace', 0, lean=.20, drop=.13, wide=.07, nod=-.16, gun_=((.165, 1.075, -.245), 0, .01, 0), tw=.60, legs=((-.26, 0, 0), (.24, 0, 0)))]
POSE += [make('fly', 0, lean=.82, nod=-.62, legs=((-.62, .46, -.95), (-.78, .56, -1.05)), blow=.55, stick=True, **dict(HOLD, gun_=((.140, 1.170, -.235), .55, .34, .10))), make('hover', 0, lean=.16, nod=.12, legs=((.10, .20, -.55), (-.20, .28, -.80)), blow=.12, stick=True, **dict(HOLD, gun_=((.130, 1.150, -.205), .50, -.10, .10)))]
POSE += [make('dive', 0, lean=-.16, nod=.30, legs=((.24, .12, .05), (.10, .30, -.10)), blow=-.10, stick=True, gun_=((.185, 1.300, -.230), .62, .42, .10), tw=.16)]
POSE += [make('land', 0, lean=.88, drop=.45, nod=-.46, wide=.15, legs=((.24, 0, 0), (-.22, .04, -.50)), gun_=((.480, .78, -.25), -.35, -.12, 0), tw=-.10, left=((-.260, .150, -.660), (.05, 1, .30), (1, 0, .2)))]

soldier_body = body
def body(P):
    if 'made' in P: return P['made']
    if not SCENE: SCENE['trunk'], SCENE['helmet'] = trunk(), helmet()
    L = Lumps(); sway = P.get('sway', 0); hip = v3_(sway, .92 - P.get('drop', 0), 0); lean, tw = P.get('lean', 0), P.get('tw', 0); R = rotx(-lean) @ roty(-tw) @ rotz(-sway * 1.2)
    tr = lambda p, r=None: (R if r is None else r) @ (np.array(p, float) - v3_(0, .92, 0)) + hip      # from upright to where the trunk is now
    turned(L, SCENE['trunk'], R, hip - R @ v3_(0, .92, 0)); hr = rotx(-lean * .35 - P.get('nod', 0)); hc = tr((0, 1.585, -.005)) + hr @ v3_(0, .176, -.022); turned(L, SCENE['helmet'], hr * 1.24, hc); parts = []; air = P.get('stick', False)
    for sd, i in ((1, 0), (-1, 1)):                              # legs
        h = hip + rotx(-min(lean, .9 if air else .3)) @ v3_(sd * .125, -.05, .01); f = P['legs'][i] if 'legs' in P else (.03 * sd, 0, 0); foot = v3_(sd * (.170 + P.get('wide', 0)) + sway * .3, .125 + f[1], -f[0]); knee, foot = limb_(h, foot, THI, SHN, v3_(sd * .25, .5 if air and lean > .5 else 0, -1)); b = boot_at(foot, -sd * .16, f[2], sd); parts.append(b)
        pipe(L, [h + v3_(0, .05, 0), h * .5 + knee * .5, knee], [.140, .132, .098], PANTS, 1 + i, .050); d = unit(foot - knee); pipe(L, [knee - d * .03, knee * .5 + foot * .5, foot], [.096, .108, .082], PANTS * .95, 3 + i, .06)
        f_ = np.cross(d, v3_(1, 0, 0)); f_ = f_ if f_[2] < 0 or (air and f_[1] < 0) else -f_; f_ = unit(f_ - d * (f_ @ d)); s_ = np.cross(d, f_); U = np.linspace(-1.2, 1.2, 13); G_ = np.array([[knee * (1 - t) + foot * t + (f_ * math.cos(u) + s_ * math.sin(u)) * r for u in U] for t, r in ((.08, .112), (.20, .128), (.50, .126), (.82, .106), (.92, .092))]); L.grid(G_, worn(IRON * .75, G_, 7, .28), .5); strip(L, G_[0], [f_ * math.cos(u) + s_ * math.sin(u) for u in U], .022, .012, STEEL * .7, .6)
        for t, r in ((.30, .124), (.72, .112)): a = np.linspace(0, 2 * math.pi, 19); e = [f_ * math.cos(q) + s_ * math.sin(q) for q in a]; strip(L, [knee * (1 - t) + foot * t + q * r for q in e], e, .032, .012, STRAP, .3)
        block(L, knee + f_ * .090, (.062, .070, .034), IRON * .95, np.stack([s_, -d, f_], 1), .5, .45); stud(L, knee + f_ * .126, .014)
    # the coat's skirt, down to his knees and open in front
    m, n = 30, 110; t = np.linspace(0, 1, m)[:, None]; a = np.linspace(.13, 2 * math.pi - .13, n)[None]; len_ = .43 + .018 * np.sin(a * 6 + 1) + .016 * np.sin(a * 13); w = .070 * t; fo = .026 * t * np.sin(a * 9 + np.sin(a * 3) * 1.5); roll = .008 * np.abs(np.sin(t * math.pi * 4)); Q = np.stack([np.sin(a) * (.268 + w + fo + roll), .955 - len_ * t, -.004 - np.cos(a) * (.212 + w + fo + roll)], -1)
    ql = lean * (.75 if air else .5); Q = (Q - v3_(0, .92, 0)) @ (rotx(-ql) @ roty(-tw * .5)).T + hip; Q[..., 2] += P.get('blow', 0) * t ** 1.4; Q[..., 1] += abs(P.get('blow', 0)) * .30 * t ** 2
    if not air:
        for sd, i in ((1, 0), (-1, 1)): f = P['legs'][i] if 'legs' in P else (0, 0, 0); near_ = np.clip(1 - np.abs(Q[..., 0] - sd * .15) / .20, 0, 1) * t; Q[..., 2] -= f[0] * .50 * near_ * (np.sign(-np.cos(a)) == np.sign(-f[0]))
        Q[..., 1] = np.maximum(Q[..., 1], .06)
    L.grid(Q, worn(COAT * 1.02, Q, 2) * (.86 + 5 * fo + 12 * roll)[..., None], .2); L.tube(Q[-1, ::2], .011, PAD * .8, .2, 6); [L.tube(Q[::2, k], .011, PAD * .9, .2, 6) for k in (0, -1)]
    G = gun_at(*P['gun_'])                                       # the gun, and an arm to each end of it
    if air: G = (G[0] @ R.T, tr(P['gun_'][0]))
    parts += [(RAIL, np.vstack(G)), (HANDR, np.vstack(G))]
    if 'left' not in P: H = (G[0], mulg(G, (0, .002, -.32))); parts.append((HANDL, np.vstack(H)))
    for sd in (1, -1):
        sh = tr((sd * SHX, SHY, .010)); pole = v3_(sd * .9, -1, .30)
        if sd > 0: wr = mulg(G, (.016, -.050, .112))
        elif 'left' in P: part, wr = hand_at(FIST, *P['left'], sd); parts.append(part); pole = v3_(-1, .2, .3)
        else: wr = mulg(H, (-.022, -.072, .085)); pole = v3_(-.8, -1, -.15)
        e, w2 = limb_(sh, wr, UA, FA, pole); P.setdefault('miss', []).append(round(float(np.linalg.norm(w2 - wr)), 3)); d = unit(wr - e)
        pipe(L, [sh, sh * .5 + e * .5, e], [.115, .112, .096], COAT * 1.08, 5 + sd, .060, .2); pipe(L, [e - d * .03, e * .5 + wr * .5, wr - d * .01], [.096, .096, .066], COAT, 8 + sd, .055, .2)
        x = unit(np.cross(d, v3_(0, 1, .1))); y = np.cross(d, x); a = np.arange(22) * 2 * math.pi / 22; B_ = np.array([[e * (1 - t) + wr * t + (x * math.cos(q) + y * math.sin(q)) * r for q in a] for t, r in ((.44, .080), (.45, .106), (.72, .098), (.985, .080), (.99, .060))]); L.grid(B_, worn(IRON * .72, B_, 5, .25), .5, True)      # iron round his forearms
        for t, r in ((.52, .106), (.88, .090)): a = np.linspace(0, 2 * math.pi, 17); q = [x * math.cos(u) + y * math.sin(u) for u in a]; strip(L, [e * (1 - t) + wr * t + v * r for v in q], q, .026, .011, STRAP, .3)
    V, N, C, H_, Q_, T, E = soldier_body(dict(parts=parts, eyes=False)); g = C.mean(1, keepdims=True); hands = np.concatenate([np.full(len(PART[m_][3]) * 3, m_ in (FIST, PALM, HANDR, HANDL, BOOT)) for m_, _ in parts]); C = np.where(hands[:, None], (g * .45 + .040) * v3_(1.04, .98, .92), C * 1.05); at = len(V)
    V = np.vstack([V] + L.V); T = np.vstack([T] + [t_ + at for t_ in L.T]); C = np.clip(np.vstack([C] + L.C), 0, 1); H_ = np.minimum(np.concatenate([H_] + L.H), 1); Q_ = V.copy(); E = np.zeros(len(T), int)
    if not air: lo = V[:, 1] < .012; V[lo, 1] = .012 + (V[lo, 1] - .012) * .05
    fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V); [np.add.at(N, T[:, i], fn) for i in range(3)]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    P['eye'] = [float(q) * K_ for q in hc + hr @ v3_(0, .012, -.16)]; P['fwd'] = [float(q) for q in hr @ v3_(0, 0, -1)]; P['muzzle'] = [float(q) * K_ for q in mulg(G, (0, .02, float(PART[RAIL][0][:, 2].min())))]; P['jets'] = [[round(float(q) * K_, 2) for q in tr((s * .20, .86, .36))] for s in (-1, 1)]
    V = V * K_; P['made'] = [V, N, C, H_, Q_, T, E]; print('BUILT', P['anim'], P['idx'], 'corners', len(V), 'high', round(float(V[:, 1].max()), 2), 'arms miss by', P.get('miss'), 'jets', P['jets'], flush=True); return P['made']
