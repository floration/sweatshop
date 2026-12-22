# The daggers (1 x 2) and swords (1 x 3) of the Items tab. Run by render.py after arms.py, whose own first ones are thrown out here
# (too fat, too blotchy, some plain silly); its big swords stay (-- wear_dagger wear_sword).
# A blade is about eight pixels wide, so it is drawn in clean strips: a bright rim, a lit face, a dark groove, a face in shadow, a duller rim.
for _k in [k for k in WEAR if k.startswith(('l_dagger_', 'l_sword_'))]: del WEAR[_k]
def Bramp(n, ramp):
    c = np.array([[int(h[j:j + 2], 16) for j in (1, 3, 5)] for h in ramp.split()], float) * .88
    for i in range(4 * STEPS + 1):
        a = [np.interp(i / STEPS, range(5), c[:, k]) for k in range(3)]; x = lambda f: '#' + ''.join(f'{int(v * f):02x}' for v in a); SPEC[f'{n}~{i}'] = (x(1), x(.8), 0, .5, 6, .12, 0)
Bramp('patina', '#0c2420 #20483e #40786a #74ac94 #c4e4c8'); Bramp('oldsteel', '#16161c #34363e #5c606a #8c929c #ccd2da'); Bramp('blood', '#30040a #6c0c14 #a81820 #d83c38 #ff8c70')

# Black iron and black leather vanish on the dark cells and leave the rest of a hilt floating, so these are a good deal lighter.
SPEC.update({'gunmetal': ('#a2a4b2', '#4c4c58', .3, .45, 4, .3, 0), 'gray leather': ('#84706a', '#403430', 0, .6, 5, .35, 0)})

def edge(y0, y1, w, ramp='steel', mid=None, groove=(0, .66), gw=.22, one=0, n=80, h=.05, wear_=1., glints=((.2, .3), (.6, .72))):
    # w(t): half the width, or (left, right); mid(t): where the middle runs; one: the side with the only edge
    c = mid or (lambda t: 0); w2 = w if isinstance(w, tuple) else (w, w); L = y1 - y0; at = lambda t: np.array([c(t), y0 + L * t]); V, F = [], {}
    U = (-1, -.68, .2, 1) if one > 0 else (-1, -.2, .68, 1) if one < 0 else (-1, -.7, -gw, 0, gw, .7, 1); m = len(U); seed = random.uniform(0, 9)
    for i in range(n + 1):
        t = i / n; d = at(min(1, t + .01)) - at(max(0, t - .01)); d /= np.hypot(*d); nor = np.array([d[1], -d[0]]); p = at(t)
        for u in U: q = p + nor * ((1 + u) / 2 * w2[1](t) - (1 - u) / 2 * w2[0](t)); V.append((*q, h * (1 - u * u)))
    for i in range(n):
        t = (i + .5) / n; cut_ = groove and groove[0] <= t < groove[1]
        tones = (2.9, 1.5, 3.7) if one > 0 else (3.9, 2.1, .9) if one < 0 else (3.8, 2.8, .5, .8, 1.5, 2.6) if cut_ else (3.8, 2.8, 2.7, 1.4, 1.4, 2.5)
        for k, s in enumerate(tones):
            u = (U[k] + U[k + 1]) / 2; r = ramp(t, u) if callable(ramp) else ramp
            s += sum(.7 * math.exp(-((t - .04 * u - (a + b) / 2) / (b - a) * 1.7) ** 2) for a, b in glints) - .7 * math.exp(-t / .07) + 1.1 * wear_ * float(noise(np.array(k * .31 + seed), np.array(t * L * .3 + k * .21 + seed), 1.4))
            a = i * m + k; F.setdefault(f'{r}~{int(np.clip(round(s * STEPS), 0, 4 * STEPS))}', []).append((a, a + 1, a + m + 1, a + m))
    for r, f in F.items(): mesh(V, f, r, False)
def Bgrip(y0, y1, mat='leather', wire='darkwood', r=.088, x=0, step=.1):     # bound in slanting turns wide enough to see
    lathe([(r * .9, y0), (r * 1.1, (y0 + y1) / 2), (r * .95, y1)], mat, 18, x=x)
    for i in range(int((y1 - y0) / step) if wire else 0): y = y0 + (i + .35) * step; path([(x - r * 1.05, y - .02, 0), (x - r * .5, y, r), (x + r * .5, y + .035, r), (x + r * 1.05, y + .05, 0)], .022, wire)
def Bbar(y, w, h, mat, tip=0): box(0, y, w * 2, h, mat, .2, .02, .03); tip and both(lambda s: ball(s * w, y, tip, mat, .03))
def Bcap(y, w, h, mat): slab([(-w, y), (w, y), (w * .62, y - h * .7), (0, y - h), (-w * .62, y - h * .7)], mat, .2, 0, .03)

# ------------------------------------------------------------------ daggers: x to .5, y to 1
@wear('dagger', 'soldier')
def _(): edge(-.3, .97, prof(0, .145, .7, .105, 1, 0)); quill(-.35, [(0, 0), (.22, -.01), (.38, -.09)], .075, 'iron', .055, .08); Bgrip(-.78, -.4); wheel(-.86, .135, 'iron')
@wear('dagger', 'rondel')
def _(): edge(-.3, .98, prof(0, .105, .6, .08, 1, 0), 'oldsteel', groove=None); [(lathe([(r * .9, y - .06), (r, y), (r * .9, y + .06)], 'gunmetal', 30), ring(0, y, r * .98, .022, 'gold', tilt=88)) for y, r in ((-.36, .3), (-.88, .25))]; Bgrip(-.82, -.42, 'redleather', 'gold', .1, step=.13)
@wear('dagger', 'bowie_knife')
def _(): edge(-.3, .97, (prof(0, .13, .6, .13, .7, .08, .85, -.02, 1, -.1), prof(0, .13, .7, .15, .88, .15, 1, .1)), one=1, glints=((.15, .25), (.55, .65))); Bbar(-.35, .27, .11, 'bronze', .06); lathe([(.12, -.95), (.135, -.88), (.09, -.68), (.1, -.42)], 'oldbone', 16); [ring(0, y, .1, .025, 'bronze', tilt=84) for y in (-.44, -.82)]
@wear('dagger', 'kris')
def _(): edge(-.28, .98, prof(0, .22, .1, .14, .75, .105, 1, 0), 'steel', lambda t: .05 * math.sin(t * 17) * (1 - .5 * t), groove=None, n=110, wear_=.3, glints=()); Bbar(-.33, .2, .1, 'gold', .06); cutgem('emerald', 0, -.33, .1, .13); lathe([(.07, -.8), (.115, -.68), (.075, -.52), (.09, -.4)], 'bone', 18); [ring(0, y, .08, .026, 'gold', tilt=84) for y in (-.52, -.41)]; ball(0, -.86, .12, 'gold', 0, (1, .9, 1))
@wear('dagger', 'jambiya')
def _(): edge(-.28, .92, prof(0, .19, .4, .155, .75, .1, 1, 0), 'steel', lambda t: -.08 * math.sin(t * 2.8) + .36 * t ** 2.6, groove=(0, .82), gw=.18); lathe([(.24, -.42), (.27, -.35), (.2, -.27)], 'steel', 24, squash=.6); Bgrip(-.8, -.42, 'wood', None, .095); [ball(0, y, .035, 'steel', .09) for y in (-.52, -.62, -.72)]; lathe([(.11, -.78), (.21, -.87), (.18, -.95)], 'steel', 24, squash=.6); cutgem('ruby', 0, -.35, .085, .17)
@wear('dagger', 'claw_knife')
def _(): edge(-.3, .92, prof(0, .125, .45, .13, .8, .08, 1, 0), 'oldsteel', lambda t: -.12 - .1 * math.sin(t * 2.4) + .5 * t ** 2.4, one=1, glints=((.3, .4), (.7, .76))); path(bend([(-.13, -.3), (-.09, -.48), (.0, -.66)]), .1, 'gunmetal', .085); [path([(x - .1, y - .02, .02), (x, y, .12), (x + .1, y + .04, .02)], .028, 'redleather') for x, y in ((-.13, -.36), (-.11, -.46), (-.065, -.56))]; ring(.06, -.81, .125, .045, 'iron', .02); box(-.13, -.28, .3, .08, 'iron', .2, .02, .03)
@wear('dagger', 'cult_ritual')
def _():
    edge(-.26, .98, prof(0, .09, .15, .105, .5, .15, 1, 0), lambda t, u: 'blood' if abs(u) < .22 and .1 < t < .66 else 'black', groove=None); quill(-.34, [(0, 0), (.2, -.03), (.37, .06), (.4, .28)], .085, 'oldbone', .012); ball(0, -.33, .12, 'gunmetal', .04); cutgem('ruby', 0, -.33, .09, .15)
    Bgrip(-.78, -.42, 'redleather', 'gunmetal'); lathe([(.02, -.99), (.12, -.86), (.08, -.78)], 'gunmetal', 8, smooth=False)
@wear('dagger', 'ruby_stiletto')
def _(): edge(-.36, .98, prof(0, .078, .6, .055, 1, 0), groove=None); Bbar(-.42, .28, .085, 'gold', .065); ball(0, -.42, .13, 'gold', .03); cutgem('ruby', 0, -.42, .11, .14); Bgrip(-.8, -.5, 'gunmetal', 'gold', .068, step=.09); ball(0, -.88, .115, 'gold'); cutgem('ruby', 0, -.88, .075, .11)
@wear('dagger', 'obsidian_shard')
def _():
    ww = prof(0, .11, .35, .175, .65, .14, 1, 0); e = lambda k: lambda t: ww(t) * (.86 + .2 * abs(math.sin(t * 13 + k))); edge(-.28, .97, (e(0), e(1.1)), 'black', groove=None, n=60, wear_=2.6, glints=((.1, .14), (.33, .37), (.56, .6), (.8, .84)))
    lathe([(.13, -.93), (.14, -.86), (.09, -.7), (.105, -.24)], 'oldbone', 16); [path([(-.13, y, 0), (-.06, y + .02, .12), (.06, y + .04, .12), (.13, y + .05, 0)], .034, 'hide') for y in (-.6, -.52, -.44, -.36, -.28, -.2)]
@wear('dagger', 'serpent')
def _():
    edge(-.24, .98, prof(0, .12, .5, .115, 1, 0)); Bgrip(-.94, -.3, 'redleather', None, .085); q = [(.1 * math.cos(a), -.9 + .5 * a / 14, .1 * math.sin(a)) for a in np.linspace(0, 14, 36)]
    path(q, .05, 'gold plate', .055); path(bend([q[-1], (-.26, -.4, .08), (-.36, -.27, .06), (-.2, -.2, .13), (.06, -.27, .16), (.28, -.3, .1), (.38, -.17, .06)], 4), .058, 'gold plate', .062); ball(.38, -.08, .085, 'gold plate', .08, (.85, 1.45, .8)); ball(.35, -.06, .025, 'ruby', .16)
@wear('dagger', 'venom')
def _(): edge(-.3, .97, prof(0, .15, .2, .11, .55, .13, 1, 0), lambda t, u: 'venom' if abs(u) < .3 and t < .7 else 'oldsteel', gw=.3, groove=None); quill(-.36, [(0, 0), (.2, .02), (.36, -.06), (.41, -.22)], .08, 'gunmetal', .015); cutgem('emerald', 0, -.35, .11, .1); Bgrip(-.8, -.42, 'snake', 'gunmetal'); ball(0, -.88, .115, 'gunmetal'); cutgem('emerald', 0, -.88, .07, .11)
@wear('dagger', 'sword_catcher')
def _(): edge(-.3, .98, prof(0, .088, .65, .07, 1, 0), groove=None); both(lambda s: path(bend([(0, -.36, .04), (s * .24, -.33, .04), (s * .34, -.16, .03), (s * .29, .28, .02)]), .08, 'plate', .025)); ball(0, -.35, .12, 'plate', .04); Bgrip(-.8, -.42, 'gray leather', 'steel', .08); lathe([(.05, -.97), (.12, -.88), (.07, -.78)], 'iron', 8, smooth=False)
@wear('dagger', 'grave_robber')
def _(): edge(-.2, .97, prof(0, .125, .7, .095, 1, 0), 'oldsteel'); both(lambda s: path(bend([(s * .08, -.4, 0), (s * .28, -.36, 0), (s * .42, -.44, 0)]), .06, 'oldbone', .045)); skull('oldbone', 0, -.36, .25, .14); Bgrip(-.86, -.5, 'gray leather', 'oldbone', .08); Bcap(-.86, .13, .12, 'gunmetal')
@wear('dagger', 'meat_cleaver')
def _(): edge(-.22, .93, (prof(0, .06, .07, .07, .1, .27, .9, .31, .97, .3, 1, .27), prof(0, .1, .1, .13, .97, .15, 1, .13)), 'oldsteel', one=-1, h=.02, glints=((.2, .3), (.7, .8))); ball(.03, .78, .05, 'black', .06, (1, 1, .3)); box(.02, -.26, .22, .12, 'iron', .16, 0, .03); lathe([(.1, -.95), (.125, -.87), (.085, -.62), (.1, -.32)], 'wood', 16, x=.02); [ball(.02, y, .035, 'iron', .1) for y in (-.8, -.6, -.42)]
@wear('dagger', 'frostbite')
def _(): edge(-.26, .98, (prof(0, .13, .3, .15, .33, .11, .62, .12, .65, .08, 1, 0), prof(0, .13, .42, .14, .45, .1, .76, .1, .79, .065, 1, 0)), 'frost', groove=None, n=60, glints=((.1, .2), (.5, .58))); quill(-.33, [(0, 0), (.2, .03), (.38, -.05)], .075, 'steel', .03); cutgem('sapphire', 0, -.33, .12, .1); Bgrip(-.8, -.4, 'blue cloth', 'steel', .08); lathe([(.03, -.98), (.12, -.88), (.07, -.78)], 'steel', 8, smooth=False)
@wear('dagger', 'bone_shiv')
def _(): edge(-.34, .97, (prof(0, .1, .5, .11, 1, 0), prof(0, .11, .3, .14, .7, .12, 1, 0)), 'ivory', lambda t: -.03 + .1 * t * t, groove=(.12, .5), gw=.14, wear_=1.8); lathe([(.05, -.96), (.095, -.88), (.09, -.6), (.12, -.3)], 'oldbone', 16); [path([(-.12, y, 0), (-.05, y + .015, .12), (.05, y + .03, .12), (.12, y + .04, 0)], .034, 'gray leather') for y in (-.74, -.66, -.58, -.5, -.42, -.34)]; path(bend([(.1, -.5, .1), (.2, -.62, .1), (.18, -.82, .1)]), .022, 'gray leather')
@wear('dagger', 'rusty')
def _(): edge(-.3, .93, (prof(0, .14, .4, .125, .43, .06, .5, .12, 1, .01), prof(0, .14, .66, .11, .7, .05, .75, .1, 1, .0)), 'rusted', groove=(0, .55), wear_=2.2); quill(-.35, [(0, 0), (.2, 0), (.36, .05)], .07, 'rust', .06); Bgrip(-.8, -.4, 'hide', 'darkwood'); ball(0, -.87, .115, 'rust', 0, (1, .85, 1))

# ------------------------------------------------------------------ swords: x to .5, y to 1.5
@wear('sword', 'soldier')
def _(): edge(-.74, 1.47, prof(0, .145, .85, .11, 1, 0)); Bbar(-.79, .38, .105, 'iron', .075); Bgrip(-1.25, -.85); wheel(-1.34, .145, 'iron')
@wear('sword', 'viking')
def _(): edge(-.72, 1.45, prof(0, .175, .84, .14, 1, 0), gw=.32, groove=(0, .78)); Bbar(-.78, .33, .15, 'bronze'); [box(x, -.78, .035, .16, 'gold', .22, .02, .01) for x in (-.24, -.12, 0, .12, .24)]; Bgrip(-1.16, -.86, 'gray leather', 'gold'); Bbar(-1.21, .22, .09, 'bronze'); Bcap(-1.26, .2, .18, 'bronze'); ball(0, -1.32, .035, 'gold', .12)
@wear('sword', 'gladius')
def _(): edge(-.62, 1.4, prof(0, .17, .35, .135, .68, .17, .76, .15, 1, 0), groove=(0, .7), gw=.16, wear_=.3, glints=()); lathe([(.16, -.8), (.29, -.75), (.29, -.64), (.24, -.6)], 'wood', 24, squash=.6); lathe([(.3, -.65), (.3, -.61)], 'gold', 24, squash=.6); lathe([(.08, -1.18), (.11, -1.12), (.085, -1.06), (.11, -.99), (.085, -.93), (.11, -.87), (.09, -.8)], 'bone', 18); lathe([(.06, -1.45), (.14, -1.4), (.17, -1.3), (.13, -1.2)], 'wood', 24); ring(0, -1.2, .11, .025, 'gold', tilt=86)
@wear('sword', 'scimitar')
def _(): edge(-.76, 1.42, (prof(0, .1, .55, .1, .74, .12, 1, 0), prof(0, .1, .55, .13, .76, .16, 1, 0)), mid=lambda t: .16 - .82 * t + .98 * t * t, one=1, glints=((.3, .4), (.66, .76))); quill(-.82, [(0, 0), (.2, -.01), (.34, .06)], .075, 'gold', .045, .07); cutgem('ruby', 0, -.82, .1, .1); Bgrip(-1.24, -.88, 'redleather', 'gold'); path(bend([(0, -1.24, 0), (.03, -1.36, 0), (.16, -1.38, 0)]), .1, 'gold', .07)
@wear('sword', 'katana')
def _(): edge(-.62, 1.47, prof(0, .105, .9, .085, .96, .06, 1, 0), mid=lambda t: -.12 + .3 * t * t, one=1, n=90, glints=((.2, .26), (.5, .62), (.84, .88))); lathe([(.24, -.7), (.26, -.66), (.24, -.62)], 'gunmetal', 28, x=-.05, squash=.7); ring(-.05, -.66, .25, .022, 'gold', tilt=88); lathe([(.092, -1.42), (.098, -.72)], 'white cloth', 18, x=-.04); [box(-.04 + s * .015, -1.33 + i * .115, .21, .055, 'gray leather', .1, .09, .01, s * 36) for i in range(6) for s in (-1, 1)]; ball(-.04, -1.43, .105, 'gold', 0, (1, .5, 1))
@wear('sword', 'rapier')
def _():
    edge(-.7, 1.49, prof(0, .066, .5, .055, 1, 0), groove=None); rod((-.44, -.7, .02), (.44, -.7, .02), .042, 'steel'); both(lambda s: ball(s * .44, -.7, .065, 'steel', .02)); lathe([(.09, -1.0), (.25, -.93), (.31, -.82), (.31, -.77)], 'gold', 32); ring(0, -.77, .31, .03, 'steel', tilt=86)
    path(bend([(.27, -.86, .05), (.35, -1.06, .05), (.26, -1.28, .04), (.04, -1.36, .02)]), .038, 'steel'); Bgrip(-1.32, -.98, 'gunmetal', 'gold', .07, step=.08); ball(0, -1.39, .1, 'steel')
@wear('sword', 'falchion')
def _(): edge(-.74, 1.42, (prof(0, .11, .68, .12, .8, .08, 1, -.17), prof(0, .11, .5, .15, .8, .22, .92, .21, 1, .17)), 'oldsteel', lambda t: -.02 - .02 * t, one=1, glints=((.24, .32), (.7, .8))); path(bend([(-.32, -.7, 0), (-.18, -.8, .02), (.18, -.8, .02), (.32, -.9, 0)]), .075, 'iron', .07); Bgrip(-1.26, -.86, 'wood', 'iron', step=.13); Bcap(-1.26, .14, .17, 'iron')
@wear('sword', 'saber')
def _():
    edge(-.72, 1.46, prof(0, .1, .6, .095, .9, .075, 1, 0), mid=lambda t: .02 - .4 * t + .56 * t * t, one=1, glints=((.2, .3), (.6, .7))); path(bend([(-.32, -.72, 0), (-.18, -.79, .03), (.14, -.79, .05), (.33, -.9, .05), (.35, -1.12, .04), (.22, -1.32, .03), (.02, -1.38, .02)]), .052, 'gold plate', .045); ball(-.32, -.72, .07, 'gold plate'); box(0, -.79, .28, .13, 'gold plate', .2, .03, .04)
    Bgrip(-1.3, -.86, 'blue cloth', 'gold'); ball(0, -1.37, .11, 'gold plate')
@wear('sword', 'dead_king')
def _():
    edge(-.6, 1.47, prof(0, .15, .82, .115, 1, 0), 'oldsteel'); both(lambda s: path(bend([(s * .1, -.78, 0), (s * .32, -.76, 0), (s * .43, -.56, 0), (s * .36, -.36, 0)]), .085, 'oldbone', .012)); skull('oldbone', 0, -.77, .3, .16)
    rod((0, -1.36), (0, -.94), .055, 'gunmetal'); [ball(0, y, .1, 'oldbone', 0, (1, .42, 1)) for y in (-1.0, -1.09, -1.18, -1.27)]; lathe([(.02, -1.49), (.13, -1.38), (.08, -1.31)], 'gunmetal', 8, smooth=False)
@wear('sword', 'ember')
def _():
    c = lambda t: .34 * math.sin(t * 15) + .2 * math.sin(t * 37); edge(-.7, 1.47, prof(0, .15, .1, .17, .8, .125, 1, 0), lambda t, u: 'fire' if abs(u - c(t)) < .27 - .12 * t and t < .9 else 'black', groove=None, n=110, glints=())
    quill(-.77, [(0, 0), (.22, -.03), (.38, .05), (.42, .24)], .09, 'gunmetal', .012); cutgem('topaz', 0, -.77, .12, .11); Bgrip(-1.25, -.84, 'gray leather', 'gunmetal'); lathe([(.03, -1.49), (.14, -1.36), (.08, -1.24)], 'gunmetal', 8, smooth=False)
@wear('sword', 'glacier')
def _(): edge(-.68, 1.48, (prof(0, .15, .25, .18, .28, .13, .58, .15, .61, .1, .85, .085, 1, 0), prof(0, .15, .38, .165, .41, .12, .72, .125, .75, .08, 1, 0)), 'frost', groove=None, n=80, glints=((.1, .2), (.42, .5), (.7, .78))); quill(-.76, [(0, 0), (.22, .02), (.36, .1), (.42, .26)], .08, 'steel', .015); cutgem('sapphire', 0, -.76, .13, .1); Bgrip(-1.25, -.84, 'blue cloth', 'steel'); ball(0, -1.35, .14, 'steel'); cutgem('sapphire', 0, -1.35, .1, .13)
@wear('sword', 'black_rune')
def _():
    edge(-.7, 1.47, prof(0, .165, .84, .135, 1, 0), 'black', groove=None)
    for i in range(7): box(0, -.48 + i * .235, .05, (.17, .08)[i % 2], 'rune', .02, .07, 0)
    quill(-.77, [(0, 0), (.22, .03), (.4, -.06), (.44, -.24)], .085, 'gunmetal', .015); cutgem('ruby', 0, -.77, .12, .1); Bgrip(-1.24, -.84, 'gray leather', 'red plate'); lathe([(.03, -1.49), (.14, -1.35), (.08, -1.24)], 'gunmetal', 8, smooth=False)
@wear('sword', 'kings_gold')
def _():
    edge(-.68, 1.47, prof(0, .15, .84, .12, 1, 0), lambda t, u: 'golden' if abs(u) < .3 and t < .6 else 'steel', gw=.3, groove=None); quill(-.75, [(0, 0), (.2, -.02), (.36, .03), (.42, .16)], .085, 'gold plate', .045, .07); cutgem('sapphire', 0, -.75, .13, .11); Bgrip(-1.2, -.82, 'purple cloth', 'gold')
    ball(0, -1.32, .145, 'gold plate'); cutgem('ruby', 0, -1.32, .1, .14)
@wear('sword', 'vampire')
def _(): edge(-.66, 1.48, prof(0, .13, .8, .1, 1, 0), lambda t, u: 'blood' if abs(u) < .26 and t < .8 else 'steel', groove=None, gw=.26); both(lambda s: slab([(0, -.62), (s * .16, -.64), (s * .46, -.46), (s * .42, -.66), (s * .45, -.86), (s * .3, -.77), (s * .2, -.92), (s * .1, -.84), (0, -.88)], 'dark plate', .14, .02, .02)); cutgem('ruby', 0, -.75, .13, .12); Bgrip(-1.24, -.86, 'redleather', 'gunmetal'); lathe([(.02, -1.49), (.12, -1.34), (.07, -1.23)], 'gunmetal', 8, smooth=False)
@wear('sword', 'drowned_bronze')
def _(): edge(-.66, 1.46, prof(0, .12, .25, .1, .66, .175, .8, .14, 1, 0), 'patina', groove=(0, .8), gw=.16, wear_=1.8); lathe([(.12, -.86), (.26, -.8), (.24, -.68), (.13, -.6)], 'bronze', 24, squash=.6); both(lambda s: ball(s * .15, -.75, .035, 'copper', .13)); Bgrip(-1.24, -.86, 'oldbone', 'bronze', step=.12); lathe([(.14, -1.42), (.2, -1.37), (.16, -1.3), (.08, -1.22)], 'bronze', 24, squash=.7)
@wear('sword', 'rusty_notched')
def _(): edge(-.74, 1.42, (prof(0, .15, .3, .14, .325, .07, .36, .135, .62, .125, .64, .08, .67, .12, .9, .09, 1, .02), prof(0, .15, .46, .13, .48, .08, .52, .13, .8, .115, .82, .06, .85, .1, 1, .01)), 'rusted', groove=(0, .6), n=120, wear_=2.2); path([(-.38, -.76, 0), (0, -.8, .02), (.36, -.84, 0)], .072, 'rust'); Bgrip(-1.25, -.86, 'hide', 'darkwood'); ball(0, -1.34, .135, 'rust', 0, (1, .85, 1))
@wear('sword', 'dragon')
def _():
    edge(-.66, 1.47, prof(0, .14, .8, .115, 1, 0), 'steel'); both(lambda s: path(bend([(s * .13, -.74, .05), (s * .24, -.62, .08), (s * .25, -.48, .08), (s * .19, -.34, .08)]), .07, 'bone', .015)); quill(-.8, [(0, 0), (.2, -.02), (.36, .0), (.43, -.14)], .1, 'dragon', .02); ball(0, -.78, .16, 'dragon', .05); cutgem('topaz', 0, -.78, .11, .2)
    Bgrip(-1.24, -.88, 'dragon', 'gold'); path(bend([(0, -1.24, 0), (0, -1.36, 0), (.1, -1.46, 0)]), .1, 'dragon', .015)
