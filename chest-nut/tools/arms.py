# Daggers, swords and big swords for the Items tab. Run by render.py after wear.py (-- wear_dagger wear_sword wear_bigsword).
# A blade is only ten pixels wide, so smooth metal turns to mud: like the cut gems, every strip of it gets its own flat tone.
# The first blades in wear.py were rejected ("suck ass"): too thin, too smooth. They are thrown out here.
for _k in [k for k in WEAR if k.startswith(('l_dagger_', 'l_sword_', 'l_bigsword_'))]: del WEAR[_k]
RAMPS = {                        # shadow to glint
    'steel': '#22262e #4c525e #808894 #b8c0ca #f4f8fc', 'plain': '#22262e #4c525e #808894 #b8c0ca #f4f8fc', 'black': '#08080c #1a1c24 #343844 #545a6c #8c94ac', 'brass': '#1e0c08 #4a2412 #84491f #b87838 #f0c07c', 'golden': '#4a2808 #8c5614 #cc902c #f4c654 #fff4b4',
    'ivory': '#4a3826 #846c4a #b8a078 #e0d0a4 #fff8e0', 'frost': '#10405c #2c7498 #5cb0d0 #a4e2f2 #f4ffff', 'gore': '#28040a #4c0a12 #7c121a #b4242a #e85c50', 'venom': '#0c2808 #245c14 #489c2c #90d44c #e8ffa0',
    'rusted': '#241008 #4c2210 #7c3e1e #a86034 #dca068', 'fire': '#7c1404 #c03c08 #f47c18 #ffbc34 #fff49c', 'violet': '#1c0a30 #482070 #8044ac #b880dc #f0d0ff', 'stone~': '#2c2828 #504a4a #7a7270 #a29a94 #d0c8c0',
}
STEPS = 4                                                                 # tones between two colors of a ramp
for _n, _r in RAMPS.items():
    _c = np.array([[int(h[j:j + 2], 16) for j in (1, 3, 5)] for h in _r.split()], float); _d = 1 if _n == 'fire' else .88       # the light is strong, this keeps it from burning out
    for _i in range(4 * STEPS + 1):
        _a = [np.interp(_i / STEPS, range(5), _c[:, k]) * _d for k in range(3)]; _x = lambda f: '#' + ''.join(f'{int(v * f):02x}' for v in _a)
        SPEC[f'{_n}~{_i}'] = (_x(1), _x(.74), 0, .5, 6, .15, .7 if _n == 'fire' else 0)

prof = lambda *p: lambda t: float(np.interp(t, p[::2], p[1::2]))          # prof(t, value, t, value ...)
def bend(p, n=5):                                                         # a smooth line through some points
    p = [np.array([*q, 0][:3], float) for q in p]; p = [2 * p[0] - p[1], *p, 2 * p[-1] - p[-2]]; out = []
    for a, b, c, d in zip(p, p[1:], p[2:], p[3:]): out += [tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)) for t in np.linspace(0, 1, n, endpoint=False)]
    return out + [tuple(p[-2])]
LONG = False                                                              # while a big sword is built: its blade gets nearly twice as long, see big()
def far(y): return y if y < -.5 else -.5 + (y + .5) * 2.15                # where a spot on the blade ends up then
def blade(y0, y1, w, ramp='steel', mid=None, groove=(0, .68), gw=.3, bev=.64, h=.05, n=72, z=0, one=0, glints=((.28, .4), (.62, .78))):
    # w(t) = half the width, or one for the left and one for the right; mid(t) = how far the middle wanders; one = the side with the only edge
    c = mid or (lambda t: 0); w2 = w if isinstance(w, tuple) else (w, w)
    if LONG: y0, y1 = far(y0), far(y1); slim = w2; w2 = tuple(lambda t, f=f: f(t) * .88 for f in slim)
    L = y1 - y0; at = lambda t: np.array([c(t), y0 + L * t]); V, F = [], {}
    U = (-1, -.62, -.1, .5, 1) if one > 0 else (-1, -.5, .1, .62, 1) if one < 0 else (-1, -bev, -gw, 0, gw, bev, 1); m = len(U); seed = random.uniform(0, 9)
    for i in range(n + 1):
        t = i / n; d = at(min(1, t + .01)) - at(max(0, t - .01)); d /= np.hypot(*d); nor = np.array([d[1], -d[0]]); p = at(t)
        for u in U: q = p + nor * ((1 + u) / 2 * w2[1](t) - (1 - u) / 2 * w2[0](t)); V.append((*q, z + h * (1 - abs(u) ** 2)))
    for i in range(n):
        t = (i + .5) / n; cut_ = groove and groove[0] <= t < groove[1]
        tones = (1, 2.8, 2, 3.8) if one > 0 else (4, 2.2, 2.8, 1) if one < 0 else (3.7, 2.7, .7, 2.6, 1.7, 1) if cut_ else (3.7, 2.8, 2.5, 1.1, 1, 2)
        for k, s in enumerate(tones):                                     # a soft sheen here and there, grime everywhere, darkest at the hilt
            u = (U[k] + U[k + 1]) / 2; r = ramp(t, u) if callable(ramp) else ramp
            s += sum(1.1 * math.exp(-((t - .05 * u - (a + b) / 2) / (b - a) * 1.7) ** 2) for a, b in glints) - .55 * math.exp(-t / .1) - .25 + 2.4 * float(noise(np.array(u * .12 + seed), np.array(t * L * .45 + k * .21 + seed), 1.6))
            a = i * m + k; F.setdefault(f'{r}~{int(np.clip(round(s * STEPS), 0, 4 * STEPS))}', []).append((a, a + 1, a + m + 1, a + m))
    for r, f in F.items(): mesh(V, f, r, False)
def bloody(base, at, seed=1): q = [random.Random(seed + i).uniform(-.16, .2) for i in range(9)]; return lambda t, u: 'gore' if t > at + q[int((u + 1) * 4.4)] else base
def handle(y0, y1, r=.095, mat='leather', wire='darkwood', n=5):          # swells in the middle, wire wound around it
    lathe([(r * .82, y0), (r * 1.12, y0 + (y1 - y0) * .45), (r * .9, y1)], mat, 18)
    for i in range(n if wire else 0): y = y0 + (y1 - y0) * (i + .3) / n; path([(-r * 1.0, y, 0), (-r * .5, y + .02, r * .95), (r * .5, y + .06, r * .95), (r * 1.0, y + .08, 0)], .02, wire)
def quill(y, pts, r, mat, r1=None, end=None): both(lambda s: (path(bend([(s * x, y + dy, .03) for x, dy in pts]), r, mat, r1 or r), end and ball(s * pts[-1][0], y + pts[-1][1], end, mat, .04)))
def wheel(y, r, mat, col=None, z=0): disc(r, mat, .14, 0, y, z); ring(0, y, r * .82, r * .2, mat, z + .06); cutgem(col, 0, y, r * .66, z + .1) if col else ball(0, y, r * .4, mat, z + .08)
def collar(y, w, h, mat): box(0, y, w * 2, h, mat, .2, .02, .03)
def wings(y, w, h, mat, n=3, z=.02):                                      # a bat's: fingers with skin hung between them
    def side(s):
        tips = [(w, y + h), (w * .94, y + h * .15), (w * .68, y - h * .25), (w * .36, y - h * .35)]; pts = [(0, y + h * .35), (w * .5, y + h * .62)]
        for a, b in zip(tips, tips[1:]): pts += [a, ((a[0] + b[0]) / 2 * .84, (a[1] + b[1]) / 2 + h * .12)]
        slab([(s * a, b) for a, b in pts + [tips[-1], (0, y - h * .3)]], mat, .06, z, .01); [rod((0, y + h * .1, z + .04), (s * a, b, z + .04), .035, mat, .012) for a, b in tips]
    both(side)

# ------------------------------------------------------------------ daggers: 1 x 2, x to .5, y to 1
@wear('dagger', 'soldier')
def _(): blade(-.3, .97, prof(0, .17, .72, .14, 1, 0)); quill(-.34, [(0, 0), (.24, .0), (.42, .07)], .07, 'bronze', .06, .085); handle(-.78, -.38); wheel(-.84, .14, 'bronze')
@wear('dagger', 'rondel')
def _(): blade(-.32, .98, prof(0, .12, .5, .1, 1, 0), groove=None); [lathe([(r, y - .035), (r, y + .035)], 'steel', 30) for y, r in ((-.36, .3), (-.88, .25))]; handle(-.86, -.4, .11, 'redleather', 'gold'); ball(0, -.32, .1, 'gold', 0, (1.2, .6, 1))
@wear('dagger', 'bowie_knife')
def _(): blade(-.32, .95, (prof(0, .16, .62, .17, .8, .06, 1, -.13), prof(0, .14, .6, .19, .85, .16, 1, .14)), one=1, glints=((.2, .3), (.66, .72))); box(0, -.36, .56, .11, 'bronze', .2, 0, .03); lathe([(.1, -.92), (.15, -.82), (.1, -.62), (.12, -.4)], 'oldbone', 16); [ball(0, y, .035, 'bronze', .13) for y in (-.76, -.5)]
@wear('dagger', 'kris')
def _(): blade(-.26, .98, prof(0, .17, .1, .13, .8, .11, 1, 0), mid=lambda t: .1 * math.sin(t * 15.5) * (1 - .45 * t), groove=None, n=90, glints=((.12, .2), (.42, .5), (.75, .82))); quill(-.32, [(0, .02), (.2, -.04), (.36, .06), (.3, .18)], .06, 'gold', .025); handle(-.76, -.34, .1, 'bone', 'gold', 3); ball(0, -.3, .13, 'gold', 0, (1.2, .8, 1)); cutgem('emerald', 0, -.3, .1, .12); ball(0, -.84, .13, 'gold')
@wear('dagger', 'jambiya')
def _(): blade(-.3, .9, prof(0, .24, .35, .19, .7, .12, 1, 0), mid=lambda t: -.1 + .42 * t ** 2.2 - .12 * math.sin(t * 3), gw=.16, groove=(0, .85)); lathe([(.3, -.4), (.3, -.32), (.2, -.26)], 'gold', 24, squash=.5); handle(-.78, -.38, .1, 'darkwood', 'gold', 4); lathe([(.12, -.78), (.26, -.88), (.24, -.96)], 'gold', 24, squash=.5); cutgem('ruby', 0, -.36, .09, .14)
@wear('dagger', 'claw_knife')
def _(): blade(-.25, .82, prof(0, .17, .4, .17, .8, .1, 1, 0), mid=lambda t: -.14 + .06 * t + .46 * t ** 2.6, one=-1, glints=((.3, .42),)); lathe([(.1, -.62), (.14, -.45), (.1, -.24)], 'dark plate', 16); [box(0, -.55 + i * .1, .26, .035, 'redleather', .22, 0, .01) for i in range(4)]; ring(0, -.78, .15, .055, 'steel', .02)
@wear('dagger', 'cult_ritual')
def _(): blade(-.2, .98, prof(0, .1, .12, .18, .5, .13, 1, 0), 'black', groove=None); [box(0, .02 + i * .15, .04, .1, 'rune', .02, .06, 0, (18, -18)[i % 2]) for i in range(5)]; wings(-.28, .47, .26, 'blackiron'); handle(-.7, -.3, .09, 'redleather', 'blackiron'); skull('bone', 0, -.78, .29, .06)
@wear('dagger', 'ruby_stiletto')
def _(): blade(-.36, .98, prof(0, .085, .5, .06, 1, 0), groove=None, h=.1); quill(-.4, [(0, 0), (.2, .02), (.34, -.08), (.42, .02)], .05, 'gold', .03, .05); cutgem('ruby', 0, -.4, .15, .08); handle(-.78, -.46, .065, 'blackiron', 'gold', 4); ball(0, -.86, .12, 'gold'); cutgem('ruby', 0, -.86, .1, .1)
@wear('dagger', 'obsidian_shard')
def _():
    q = random.Random(5); e = [q.uniform(.7, 1.15) for _ in range(12)]; f = [q.uniform(.7, 1.15) for _ in range(12)]; ww = prof(0, .16, .3, .22, .65, .16, 1, 0)
    blade(-.3, .95, (lambda t: ww(t) * e[int(t * 11)], lambda t: ww(t) * f[int(t * 11)]), 'black', groove=None, n=22, glints=((.1, .16), (.35, .4), (.58, .66), (.85, .9))); handle(-.9, -.26, .12, 'hide', 'straw', 7); path([(.1, -.34, .1), (.24, -.5, .12), (.26, -.62, .12)], .02, 'straw'); slab([(.2, -.62), (.32, -.62), (.38, -.84), (.27, -.98), (.18, -.8)], 'feather', .03, .13, 0); ball(.26, -.62, .05, 'turq', .15)
@wear('dagger', 'forked_tongue')
def _():
    blade(-.3, .5, prof(0, .15, .6, .13, 1, .15), 'gore', lambda t: .05 * math.sin(t * 7)); both(lambda s: blade(.4, .98, prof(0, .1, .5, .07, 1, 0), 'gore', lambda t: .06 + s * (.07 + .2 * t ** 1.3), groove=None)); relief(lambda X, Y: ell(X, Y, 0, 0, .3, .2, .2), 'dragon', -.4, .4, -.3, .3, at=(0, -.36), rough=.08); both(lambda s: path(bend([(s * .2, -.36, .1), (s * .38, -.3, .1), (s * .42, -.1, .08)]), .06, 'bone', .01)); handle(-.82, -.46, .09, 'darkleather', 'gold'); ball(0, -.88, .11, 'gold')
@wear('dagger', 'twin_fangs')
def _():
    both(lambda s: blade(-.24, .92, prof(0, .13, .5, .09, 1, 0), lambda t, u: 'venom' if t > .6 + .12 * math.sin(u * 5) else 'ivory', lambda t: s * (.16 + .17 * math.sin(t * 2.9) - .06 * t), groove=None)); path(bend([(-.4, -.18), (-.2, -.32), (0, -.34), (.2, -.32), (.4, -.18)]), .085, 'snake'); handle(-.84, -.36, .09, 'snake', 'gold'); ball(0, -.88, .12, 'emerald'); [ball(x, y, r, 'acid', .1, (.8, 1.4, .8)) for x, y, r in ((-.12, .5, .04), (.3, .3, .05), (.31, .16, .03))]
@wear('dagger', 'sword_catcher')
def _(): blade(-.3, .98, prof(0, .1, .6, .08, 1, 0)); both(lambda s: blade(-.2, .52, prof(0, .07, .6, .05, 1, 0), 'steel', lambda t: s * (.12 + .28 * min(1, t * 2.6) ** .6), groove=None)); quill(-.34, [(0, 0), (.22, -.06), (.4, -.02)], .06, 'iron', .05, .07); handle(-.8, -.38, .085, 'darkleather', 'steel'); wheel(-.86, .12, 'steel')
@wear('dagger', 'punch_blade')
def _(): blade(-.18, .97, prof(0, .3, .2, .25, .75, .11, 1, 0), gw=.18, groove=(0, .8)); box(0, -.24, .66, .14, 'gold', .2, 0, .04); both(lambda s: box(s * .33, -.62, .09, .72, 'steel', .16, 0, .03)); [rod((-.32, y), (.32, y), .06, 'redleather') for y in (-.5, -.68)]; both(lambda s: cutgem('ruby', s * .2, -.24, .07, .1)); cutgem('ruby', 0, -.24, .1, .1)
@wear('dagger', 'meat_cleaver')
def _(): blade(-.2, .93, (prof(0, .16, .06, .3, .9, .3, .95, .27, 1, .25), prof(0, .1, .1, .12, .94, .15, 1, .1)), lambda t, u: 'gore' if u < -.2 + .5 * math.sin(t * 9) and .25 < t < .92 and u < .3 * math.sin(t * 23) + .1 else 'plain', one=-1, h=.02, glints=((.15, .22), (.8, .86))); ball(.0, .76, .055, 'black', .05, (1, 1, .3)); box(0, -.26, .2, .14, 'iron', .16, 0, .03); lathe([(.09, -.94), (.13, -.86), (.1, -.6), (.11, -.3)], 'wood', 16); [ball(0, y, .035, 'bronze', .12) for y in (-.8, -.6, -.42)]
@wear('dagger', 'icicle')
def _(): blade(-.28, .98, prof(0, .16, .2, .19, .45, .12, .5, .15, .75, .07, 1, 0), 'frost', groove=None, n=30, glints=((.14, .24), (.5, .56), (.7, .78))); [crystal('aqua', s * x, -.3 + y, .07, h, -s * a, .06) for s in (-1, 1) for x, y, h, a in ((.16, .04, .22, 38), (.27, -.04, .18, 68))]; handle(-.82, -.38, .085, 'blue cloth', 'steel'); cutgem('sapphire', 0, -.86, .14, 0)
@wear('dagger', 'thigh_bone')
def _(): blade(-.4, .97, prof(0, .1, .25, .13, .6, .15, .85, .1, 1, 0), 'ivory', lambda t: .04 * math.sin(t * 5), groove=(.3, .8), gw=.2); rod((0, -.75, 0), (0, -.3, 0), .1, 'bone'); both(lambda s: ball(s * .09, -.82, .12, 'bone')); ball(0, -.74, .13, 'bone'); [ring(0, -.62 + i * .08, .11, .03, 'redleather', tilt=80) for i in range(4)]
@wear('dagger', 'broken_rusty')
def _():
    blade(-.3, .38, (prof(0, .17, .8, .16, 1, .02), prof(0, .17, .6, .16, .68, .06, .8, .12, 1, -.02)), 'rusted', groove=(0, .7)); quill(-.34, [(0, 0), (.36, .05)], .07, 'rust', .06); handle(-.8, -.38, .09, 'darkwood', 'straw', 4); ball(0, -.86, .12, 'rust'); blade(.5, .92, (prof(0, .02, .3, .14, .6, .1, 1, 0), prof(0, .1, .2, .13, .6, .1, 1, 0)), 'rusted', lambda t: .14 + .08 * t, groove=None)

# ------------------------------------------------------------------ swords: 1 x 3, x to .5, y to 1.5
@wear('sword', 'soldier')
def _(): blade(-.72, 1.47, prof(0, .19, .8, .15, 1, 0)); quill(-.76, [(0, 0), (.26, 0), (.43, .06)], .075, 'iron', .06, .085); collar(-.76, .15, .17, 'iron'); handle(-1.24, -.82); wheel(-1.32, .15, 'iron')
@wear('sword', 'viking')
def _(): blade(-.72, 1.44, prof(0, .22, .86, .19, .94, .12, 1, 0), gw=.42, groove=(0, .84)); box(0, -.77, .84, .15, 'bronze', .22, 0, .06); [box(x, -.77, .05, .16, 'gold', .23, 0, .01) for x in (-.28, -.14, 0, .14, .28)]; handle(-1.16, -.84, .1, 'leather', 'gold', 4); box(0, -1.2, .56, .1, 'bronze', .2, 0, .04); [ball(x, -1.3, r, 'bronze', 0, (1, 1, .8)) for x, r in ((-.18, .12), (0, .16), (.18, .12))]
@wear('sword', 'gladius')
def _(): blade(-.6, 1.3, prof(0, .21, .3, .16, .68, .23, .72, .22, 1, 0), gw=.2, groove=(0, .7)); lathe([(.14, -.72), (.36, -.7), (.34, -.6), (.16, -.56)], 'wood', 24, squash=.6); lathe([(.36, -.63), (.35, -.58)], 'gold', 24, squash=.6); lathe([(.09, -1.12), (.12, -1.05), (.09, -.98), (.12, -.92), (.09, -.85), (.12, -.78), (.1, -.7)], 'bone', 18); ball(0, -1.26, .2, 'wood'); ball(0, -1.45, .05, 'gold')
@wear('sword', 'scimitar')
def _(): blade(-.75, 1.42, (prof(0, .13, .5, .14, .72, .2, 1, -.02), prof(0, .13, .5, .15, .75, .15, 1, .02)), mid=lambda t: .2 - .98 * t + 1.12 * t * t, one=1, glints=((.3, .4), (.66, .76))); quill(-.8, [(0, 0), (.2, -.02), (.34, .1)], .07, 'gold', .04, .07); handle(-1.2, -.84, .09, 'redleather', 'gold', 5); path(bend([(0, -1.2, 0), (.03, -1.34, 0), (.2, -1.38, 0)]), .11, 'gold', .07); cutgem('ruby', 0, -.8, .12, .08)
@wear('sword', 'katana')
def _(): blade(-.62, 1.47, prof(0, .125, .9, .1, .95, .09, 1, 0), mid=lambda t: -.12 + .32 * t * t, one=1, n=70, glints=((.2, .26), (.5, .62), (.84, .88))); disc(.22, 'blackiron', .1, -.02, -.66, .1).matrix_basis = At(-.06, -.66, 0) @ Matrix.Diagonal((1.35, .42, 1, 1)); ring(-.06, -.66, .28, .035, 'gold', .02, sy=.3); lathe([(.1, -1.42), (.105, -.7)], 'white cloth', 18, x=-.04); [box(-.04 + s * .02, -1.32 + i * .105, .24, .055, 'black cloth', .1, .09, .01, s * 38) for i in range(6) for s in (-1, 1)]; ball(-.04, -1.43, .11, 'gold', 0, (1, .5, 1))
@wear('sword', 'rapier')
def _():
    blade(-.7, 1.49, prof(0, .075, .5, .055, 1, 0), groove=None, h=.1); z = .16
    [path(bend(p), .034, 'gold') for i, p in enumerate(([(-.44, -.66, .05), (-.2, -.86, z), (.1, -.92, z), (.36, -.8, .05)], [(-.36, -.82, .05), (-.1, -1.02, z), (.2, -.98, z), (.42, -.7, .05)], [(.38, -.76, 0), (.42, -1.02, .02), (.26, -1.24, .02), (.04, -1.32, 0)], [(-.44, -.6, 0), (0, -.72, .04), (.46, -.62, 0)]))]
    both(lambda s: ball(s * .45, -.62, .06, 'gold')); handle(-1.28, -.74, .075, 'blackiron', 'gold', 7); ball(0, -1.37, .12, 'gold'); cutgem('sapphire', 0, -1.37, .08, .11)
@wear('sword', 'falchion')
def _(): blade(-.72, 1.38, (prof(0, .12, .7, .15, .82, .04, 1, -.24), prof(0, .13, .5, .18, .78, .32, .9, .3, 1, .26)), mid=lambda t: -.02 - .03 * t, one=1, glints=((.24, .32), (.7, .8))); quill(-.76, [(0, 0), (.22, 0), (.36, -.1)], .075, 'iron', .05, .06); handle(-1.24, -.8, .1, 'wood', 'iron', 4); path([(0, -1.26, 0), (.08, -1.38, 0)], .12, 'iron', .09)
@wear('sword', 'sickle_sword')
def _(): blade(-.4, 1.38, prof(0, .12, .3, .14, .7, .19, .9, .13, 1, .05), 'brass', lambda t: -.1 + .02 * t + .3 * math.sin(max(0, t - .22) * 4.6) - .1 * t, one=1, glints=((.4, .5), (.74, .8))); lathe([(.09, -.95), (.08, -.35)], 'bronze', 16, x=-.05); [ring(-.05, y, .1, .035, 'gold', tilt=80) for y in (-.9, -.72, -.54, -.38)]; lathe([(.1, -1.4), (.13, -1.2), (.1, -.96)], 'blue plate', 18, x=-.05); ball(-.05, -1.42, .12, 'gold', 0, (1.2, .5, 1))
@wear('sword', 'bone_saw')
def _():
    blade(-.62, 1.44, prof(0, .13, .8, .12, 1, 0), 'ivory', groove=(0, .85), gw=.22); q = random.Random(2)
    for i in range(8): both(lambda s: path(bend([(s * .1, -.42 + i * .2, .02), (s * (.28 - i * .012), -.38 + i * .2 + q.uniform(-.02, .02), .03), (s * (.33 - i * .014), -.24 + i * .2, .02)]), .06, 'bone', .008))
    skull('oldbone', 0, -.72, .46, .08); handle(-1.36, -.94, .09, 'hide', 'straw'); both(lambda s: ball(s * .08, -1.4, .1, 'bone'))
@wear('sword', 'living_flame')
def _():
    w = prof(0, .16, .15, .25, .5, .2, .85, .12, 1, 0); m = lambda t: .1 * math.sin(t * 13 + .6) * (.35 + t * .7); blade(-.7, 1.48, w, 'fire', m, groove=None, n=80, bev=.7, glints=((.05, .5),)); both(lambda s: blade(-.6, .1, prof(0, .09, .4, .08, 1, 0), 'fire', lambda t: s * (.16 + .2 * math.sin(t * 2.4)), groove=None)); quill(-.76, [(0, 0), (.24, -.04), (.42, .12)], .08, 'blackiron', .03); handle(-1.22, -.8, .09, 'darkleather', 'blackiron'); ball(0, -1.32, .15, 'blackiron'); cutgem('topaz', 0, -1.32, .11, .13); cutgem('topaz', 0, -.76, .12, .08)
@wear('sword', 'glacier')
def _(): blade(-.66, 1.48, (prof(0, .2, .2, .26, .24, .18, .5, .22, .54, .14, .8, .14, 1, 0), prof(0, .2, .33, .24, .37, .16, .65, .19, .69, .11, .88, .1, 1, 0)), 'frost', groove=None, n=50, glints=((.1, .2), (.42, .5), (.7, .82))); [crystal('aqua', s * x, -.72 + y, .08, h, -s * a, .08) for s in (-1, 1) for x, y, h, a in ((.17, .06, .26, 32), (.28, -.02, .22, 62))]; handle(-1.22, -.8, .09, 'blue cloth', 'steel'); cutgem('sapphire', 0, -1.32, .17, 0); cutgem('sapphire', 0, -.76, .13, .14)
@wear('sword', 'black_rune')
def _():
    blade(-.68, 1.47, prof(0, .2, .82, .18, 1, 0), 'black', groove=None, bev=.72); [(box(0, -.42 + i * .3, .035, .19, 'rune', .02, .06, 0), [box(.045 * s * (-1) ** i, -.42 + i * .3 + d, .1, .03, 'rune', .02, .06, 0, 38 * (-1) ** i * s) for s, d in (((1, .05),), ((1, .06), (-1, -.04)), ((1, -.05), (1, .05)))[i % 3]]) for i in range(5)]
    quill(-.74, [(0, 0), (.2, .02), (.38, -.08), (.45, -.22)], .08, 'blackiron', .015); both(lambda s: slab([(s * .1, -.7), (s * .3, -.66), (s * .22, -.46)], 'blackiron', .08, .02, .01)); handle(-1.22, -.8, .09, 'black cloth', 'red plate'); [slab([(x - .06, -1.24), (x + .06, -1.24), (x * 2, -1.46)], 'blackiron', .1, 0, .01) for x in (-.09, 0, .09)]; cutgem('ruby', 0, -.74, .13, .08)
@wear('sword', 'kings_gold')
def _():
    blade(-.64, 1.47, prof(0, .18, .8, .15, 1, 0), lambda t, u: 'golden' if abs(u) < .34 and t < .56 else 'steel', gw=.34, groove=(0, .56)); quill(-.72, [(0, 0), (.18, -.03), (.34, .04), (.42, .18), (.34, .24)], .075, 'gold', .035, .055); handle(-1.18, -.76, .1, 'purple cloth', 'gold', 5)
    cutgem('sapphire', 0, -.72, .17, .08); ball(0, -1.28, .15, 'gold'); cutgem('ruby', 0, -1.28, .12, .12); [slab([(x - .05, -1.4), (x + .05, -1.4), (x * 1.5, -1.49)], 'gold', .08, 0, .01) for x in (-.09, 0, .09)]
@wear('sword', 'vampire')
def _(): blade(-.62, 1.48, prof(0, .12, .14, .19, .3, .13, .8, .12, 1, 0), lambda t, u: 'gore' if abs(u) < .3 else 'plain', groove=(.1, .86)); wings(-.7, .49, .34, 'dark plate'); cutgem('ruby', 0, -.7, .14, .1); handle(-1.2, -.76, .085, 'redleather', 'blackiron', 6); lathe([(.02, -1.48), (.12, -1.32), (.07, -1.2)], 'blackiron', 8, smooth=False)
@wear('sword', 'thorn_vine')
def _():
    blade(-.66, 1.46, prof(0, .13, .35, .19, .7, .14, 1, 0), 'venom', lambda t: .05 * math.sin(t * 6)); path(bend([(.3 * math.sin(i * 1.5) * (1 - i * .05), -.7 + i * .17, .1 + .06 * math.cos(i * 1.5)) for i in range(9)], 4), .045, 'darkwood', .02)
    [slab([(x, y), (x + s * .15, y + .11), (x + s * .24, y + .02), (x + s * .13, y - .05)], 'herb', .04, .1, .01) for x, y, s in ((.24, -.45, 1), (-.24, -.1, -1), (.18, .2, 1), (-.16, .5, -1))]; quill(-.74, [(0, 0), (.22, .06), (.4, -.04), (.42, -.18)], .07, 'darkwood', .02); handle(-1.24, -.78, .095, 'darkwood', 'herb', 5); ball(0, -1.32, .15, 'flesh'); ball(0, -1.32, .08, 'red', .1)
@wear('sword', 'rusty_notched')
def _():
    q = random.Random(4); e, f = ([1 - (q.random() < .22) * q.uniform(.3, .6) for _ in range(29)] for _ in (0, 1)); w = prof(0, .18, .88, .15, .93, .1, 1, .04)
    blade(-.72, 1.3, (lambda t: w(t) * e[int(t * 28)], lambda t: w(t) * f[int(t * 28)]), 'rusted', groove=(0, .7)); quill(-.76, [(0, 0), (.38, -.04)], .075, 'rust', .07); handle(-1.24, -.8, .09, 'hide', 'straw', 6); ball(0, -1.32, .13, 'rust')
@wear('sword', 'dragon_wing')
def _():
    blade(-.6, 1.46, (prof(0, .16, .28, .16, .3, .3, .42, .15, .56, .14, .58, .26, .7, .12, 1, 0), prof(0, .16, .8, .13, 1, 0)), 'gore', lambda t: .1 * t, groove=(0, .85), gw=.2); relief(lambda X, Y: ell(X, Y, 0, 0, .28, .2, .2), 'dragon', -.4, .4, -.3, .3, at=(0, -.7), rough=.08); both(lambda s: path(bend([(s * .2, -.7, .05), (s * .4, -.74, .05), (s * .46, -.52, .05)]), .07, 'bone', .01)); handle(-1.2, -.84, .09, 'black cloth', 'gold'); path(bend([(0, -1.18, 0), (-.05, -1.34, 0), (.1, -1.46, 0)]), .11, 'dragon', .02); cutgem('topaz', 0, -.7, .13, .17)

# ------------------------------------------------------------------ big swords: 2 x 3, laid across the corner. Built upright, y from -1.68 to 1.68,
# then the blade is drawn out to far(1.68) = 4.19 and the whole sword made smaller until it fits again: proper longswords.
def big(name):
    def deco(f):
        def build():
            global LONG
            LONG = True; sub(Rot(-32, 'Z') @ Matrix.Scale(3.84 / 5.89, 4) @ At(0, -1.235, 0), f); LONG = False
        WEAR['l_bigsword_' + name] = (72, 108, build); return f      # an eighth more than its cells: bag cells are 40 px on a big screen, and only the corners are used
    return deco
def twohand(y0, y1, mat='leather', wire='darkwood', r=.1): handle(y0, y1, r, mat, wire, 8)
@big('greatsword')
def _(): blade(-.62, 1.68, prof(0, .25, .86, .2, 1, 0)); quill(-.68, [(0, 0), (.36, 0), (.62, .1)], .095, 'iron', .075, .11); collar(-.68, .2, .22, 'iron'); twohand(-1.4, -.74); wheel(-1.52, .18, 'iron', 'ruby')
@big('zweihander')
def _(): blade(-.47, 1.68, prof(0, .2, .86, .16, 1, 0)); both(lambda s: slab([(s * .05, -.42), (s * .1, -.3), (s * .42, -.1), (s * .24, -.38)], 'steel', .1, .02, .02)); box(0, -.5, .2, .42, 'redleather', .16, 0, .03); [box(0, -.62 + i * .12, .22, .03, 'bronze', .18, 0, .01) for i in range(3)]; quill(-.76, [(0, 0), (.3, .03), (.6, -.05), (.72, .1), (.6, .16)], .08, 'gold', .04); twohand(-1.48, -.8, 'black cloth', 'gold'); lathe([(.03, -1.7), (.15, -1.58), (.08, -1.46)], 'gold', 8, smooth=False)
@big('claymore')
def _(): blade(-.6, 1.68, prof(0, .22, .86, .18, 1, 0)); both(lambda s: (rod((0, -.68, .03), (s * .62, -.4, .03), .085, 'steel', .06), [ring(s * .7 + dx, -.36 + dy, .065, .035, 'steel', .03) for dx, dy in ((-.02 * s, .1), (.09 * s, .0), (0, -.1))])); collar(-.66, .18, .24, 'steel'); twohand(-1.44, -.76, 'darkleather', 'steel'); disc(.17, 'steel', .14, 0, -1.54); ring(0, -1.54, .11, .03, 'iron', .08)
@big('executioner')
def _(): blade(-.6, 1.5, prof(0, .28, .9, .33, .96, .32, 1, .24), bloody('plain', .72, 3), groove=(0, .55), gw=.2, bev=.8); [ball(x, far(1.5) + y, .07, 'black', .06, (1, 1, .3)) for x, y in ((-.13, -.28), (.13, -.28), (0, -.46))]; box(0, -.67, .92, .17, 'blackiron', .22, 0, .05); both(lambda s: ball(s * .46, -.67, .12, 'blackiron')); twohand(-1.42, -.76, 'redleather', 'blackiron'); skull('oldbone', 0, -1.45, .32, .06)
@big('flamberge')
def _(): blade(-.47, 1.68, prof(0, .2, .85, .17, 1, 0), mid=lambda t: .085 * math.sin(t * 46) * (1 - .3 * t), n=180, groove=None, bev=.55, glints=((.08, .13), (.27, .32), (.46, .51), (.65, .7), (.84, .88))); box(0, -.52, .24, .34, 'steel', .16, 0, .03); both(lambda s: slab([(s * .08, -.44), (s * .42, -.22), (s * .1, -.26)], 'steel', .1, .02, .02)); quill(-.72, [(0, 0), (.3, .06), (.56, -.06), (.7, .06)], .085, 'gold', .04, .08); twohand(-1.46, -.78, 'redleather', 'gold'); ball(0, -1.55, .15, 'gold')
@big('skull_cleaver')
def _():
    w = (prof(0, .2, .1, .3, .6, .36, .85, .34, 1, 0), prof(0, .2, .12, .24, .7, .2, .85, .14, 1, 0)); blade(-.46, 1.66, w, 'black', groove=None, one=-1); [path(bend([(.14, y, .02), (.38, y + .08, .02), (.46, y + .32, .02)]), .09, 'dark plate', .01) for y in (.3, .95, 1.6, 2.25)]
    both(lambda s: path(bend([(s * .2, -.52, .05), (s * .6, -.5, .08), (s * .8, -.14, .05)]), .13, 'oldbone', .015)); twohand(-1.56, -.84, 'darkleather', 'blackiron'); skull('bone', 0, -.52, .54, .16); lathe([(.03, -1.72), (.14, -1.6), (.08, -1.5)], 'blackiron', 8, smooth=False)
@big('dragon_tooth')
def _(): blade(-.55, 1.66, prof(0, .32, .3, .27, .7, .15, 1, 0), 'ivory', lambda t: .5 * t * t - .22 * t, groove=None); relief(lambda X, Y: ell(X, Y, 0, 0, .46, .28, .3), 'dragon', -.6, .6, -.4, .4, at=(0, -.62), rough=.1); [path(bend([(x, -.52, .24), (x * 1.3, -.34, .3), (x * 1.15, -.12, .16)]), .075, 'bone', .01) for x in (-.26, 0, .26)]; both(lambda s: path(bend([(s * .36, -.64, .05), (s * .66, -.66, .05), (s * .74, -.36, .05)]), .1, 'dragon', .02)); twohand(-1.5, -.84, 'redleather', 'gold'); ball(0, -1.57, .15, 'gold')
@big('amethyst')
def _(): blade(-.5, 1.68, (prof(0, .22, .25, .3, .28, .2, .6, .25, .63, .16, .85, .15, 1, 0), prof(0, .22, .4, .29, .43, .18, .75, .2, .78, .12, 1, 0)), 'violet', groove=None, n=44, glints=((.12, .2), (.42, .5), (.76, .86))); [crystal('amethyst', s * x, -.54 + y, .11, h, -s * a, .08) for s in (-1, 1) for x, y, h, a in ((.24, .08, .38, 30), (.42, -.02, .32, 58), (.5, -.14, .24, 86))]; twohand(-1.46, -.68, 'purple cloth', 'steel'); cutgem('amethyst', 0, -1.55, .19, 0); cutgem('amethyst', 0, -.62, .19, .16)
@big('holy_sun')
def _():
    blade(-.5, 1.68, prof(0, .22, .84, .18, 1, 0), lambda t, u: 'golden' if abs(u) < .34 and t < .5 else 'plain', groove=(0, .5), gw=.34); [sub(At(0, -.62, 0) @ Rot(a, 'Z'), lambda a=a: ridge([(.2, .09, .05), (.62 if a % 60 == 30 else .44, .005, .01)], 'golden~11' if a % 60 else 'gold')) for a in range(0, 360, 30)]
    ball(0, -.62, .28, 'gold', .04, (1, 1, .5)); cutgem('topaz', 0, -.62, .2, .16); twohand(-1.46, -.9, 'white cloth', 'gold'); ball(0, -1.55, .16, 'gold'); cutgem('topaz', 0, -1.55, .1, .14)
@big('iron_slab')
def _():
    blade(-.6, 1.62, (prof(0, .34, .88, .36, 1, .36), prof(0, .3, .8, .32, 1, -.26)), 'stone~', groove=None, one=1, h=.02, glints=((.35, .4),)); q = random.Random(7); [box(q.uniform(-.2, .1), -.2 + i * .42, q.uniform(.1, .3), .035, 'black', .02, .04, 0, q.uniform(-30, 50)) for i in range(8)]
    box(0, -.66, .84, .15, 'iron', .24, 0, .03); [ball(x, -.66, .045, 'steel', .13) for x in (-.32, 0, .32)]; twohand(-1.5, -.74, 'white cloth', 'hide', .11); ball(0, -1.56, .15, 'iron')
@big('butcher_saw')
def _():
    tooth = lambda t: .27 + .13 * ((t * 17) % 1); blade(-.5, 1.6, (lambda t: tooth(t) if t < .93 else tooth(.93) * (1 - t) / .07 * .9 + .03, prof(0, .18, .9, .18, 1, .1)), bloody('rusted', .62, 8), one=-1, n=136, h=.03, glints=((.2, .26),)); [ball(.06, .2 + i * .75, .075, 'black', .05, (1, 1, .3)) for i in range(4)]
    box(0, -.58, .62, .2, 'rust', .24, 0, .03); [ball(x, -.58, .05, 'steel', .13) for x in (-.2, .2)]; twohand(-1.48, -.68, 'hide', 'chain', .11); ring(0, -1.58, .12, .045, 'rust')
@big('lava_cracked')
def _():
    def crack(t, u): return 'fire' if abs(u - .5 * math.sin(t * 17) - .2 * math.sin(t * 41)) < .16 else 'black'
    blade(-.55, 1.68, prof(0, .24, .1, .31, .82, .24, 1, 0), crack, groove=None, n=90, gw=.2, bev=.45, glints=()); quill(-.62, [(0, 0), (.3, -.04), (.6, .06), (.66, .32)], .12, 'blackiron', .015); twohand(-1.48, -.68, 'darkleather', 'blackiron'); ball(0, -1.56, .16, 'blackiron'); cutgem('topaz', 0, -1.56, .11, .13); cutgem('ruby', 0, -.62, .18, .12)
@big('great_katana')
def _(): blade(-.5, 1.68, prof(0, .15, .9, .12, .95, .11, 1, 0), mid=lambda t: -.14 + .34 * t * t, one=1, n=80, glints=((.2, .25), (.48, .6), (.82, .86))); disc(.2, 'gold', .1).matrix_basis = At(-.09, -.55, 0) @ Matrix.Diagonal((1.5, .4, 1, 1)); lathe([(.11, -1.6), (.115, -.6)], 'white cloth', 18, x=-.06); [box(-.06, -1.5 + i * .105, .27, .055, 'redcloth', .1, .1, .01, s * 38) for i in range(9) for s in (-1, 1)]; ball(-.06, -1.61, .12, 'gold', 0, (1, .5, 1)); path(bend([(.02, -.7, .15), (.24, -.86, .15), (.2, -1.1, .15), (.32, -1.3, .15)]), .035, 'redcloth')
@big('twin_moon')
def _():
    blade(-.5, .9, prof(0, .2, .8, .17, 1, .2), 'steel', groove=(0, .9)); both(lambda s: blade(.7, 1.62, prof(0, .17, .5, .12, 1, 0), 'steel', lambda t: s * (.07 + .34 * math.sin(t * 2.7)), groove=None)); quill(-.58, [(0, 0), (.34, .02), (.58, .2), (.5, .42)], .1, 'steel', .015); cutgem('sapphire', 0, -.58, .18, .08); cutgem('sapphire', 0, far(.74), .15, .08); twohand(-1.46, -.66, 'blue cloth', 'steel'); [ring(0, -1.56, .13, .045, 'steel')]
