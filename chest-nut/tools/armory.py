# More body armor, robes and helmets, run by render.py last ("-- wear_leather", wear_metal, wear_robe, wear_helmet).
# Gear is grim, never goofy: these older jokes are not made any more.
for _k in ('helmet_pumpkin helmet_jester_cap helmet_cooking_pot robe_jester shoes_jester shoes_chicken_feet shoes_hobo shoes_yeti_fluff shoes_wizard_slippers shoes_wooden_clogs '
           'smallshield_pot_lid smallshield_dinner_plate smallshield_clock smallshield_tree_slice smallshield_gold_star ring_iron_nut').split(): WEAR.pop('l_' + _k)
SPEC.update({'black fur': ('#4a4248', '#16121a', 0, 1, 7, .5, 0), 'black plate': ('#44444e', '#121218', .5, .4, 3, .25, 0), 'bone plate': ('#cdbf9c', '#6a563c', 0, .55, 4, .4, 0), 'wine cloth': ('#5e1c34', '#200814', 0, .9, 4, .3, 0), 'old plate': ('#8e8a86', '#403834', .45, .5, 4, .4, 0)})

# ------------------------------------------------------------------ helpers
def mail(X, Y): return .035 * np.sin(X * 26 + math.pi * np.floor(Y * 8)) * np.abs(np.sin(Y * 8 * math.pi))
def lames(sx=.17, sy=.2, h=.06): return lambda X, Y: h * (np.abs(((X / sx + .5) % 1) - .5) < .4) * (np.abs(((Y / sy) % 1) - .5) < .4)       # laced rows of little plates
def quilt(n=13): return lambda X, Y: .06 * np.abs(np.sin(X * n)) ** .6
def hung(mat, w=.88, y0=1.0, y1=-1.42, rag=.03):                           # a cape behind it all, clear of the cell's edges, its corners rounded
    relief(lambda X, Y: np.where((np.abs(X) < .45 + (w - .45) * np.clip((y0 - Y) / 1.6, 0, 1) ** .7 + .025 * np.sin(Y * 7)) & (Y < y0) & (Y > y1 + .3 * (np.abs(X) / w) ** 5 + rag * (np.abs(np.sin(X * 9 + 1)) + .5 * np.sin(X * 23))), .16 + .07 * np.sin(X * 13), -9), mat, *ALL, 70, z=-.35, rough=.03)
def furs(mat, seed=2, r=(.64, .54, .44), n=46):                             # a fur around the shoulders
    q = random.Random(seed)
    for j, k in enumerate(r):
        for i in range(n): a = math.pi * (1 + i / (n - 1)); x, y = k * 1.12 * math.cos(a) + q.uniform(-.03, .03), 1.16 + k * math.sin(a); dx = q.uniform(-.07, .07); rod((x, y, .5 + .07 * j - .2 * abs(math.cos(a))), (x + dx, y - q.uniform(.14, .24), .56 + .07 * j - .2 * abs(math.cos(a))), .08, mat, .008, 7)
def spike(x, y, dx, dy, z=.4, r=.075, mat='steel'): rod((x, y, z), (x + dx, y + dy, z + .06), r, mat, .008)
def gorget(mat, rim=None):                                                 # a stiff collar, only its front shows
    f = lambda y, k: bend([(-.42 * k, y + .2, .26), (-.27 * k, y + .02, .46), (0, y - .06, .56), (.27 * k, y + .02, .46), (.42 * k, y + .2, .26)])
    ball(0, .98, .36, 'black', .1, (1, .5, .6)); path(f(.76, 1.06), .1, mat); path(f(.89, .94), .085, mat); rim and path(f(.97, .9), .035, rim)
def tassets(mat, rim=None, y=-.5):                                          # a plate over each thigh
    for s in (-1, 1):
        p = [(s * .08, y), (s * .56, y + .04), (s * .64, y - .5), (s * .36, y - .84), (s * .1, y - .56)]; rim and slab([(x * 1.06, yy - .035) for x, yy in p], rim, .08, .42, .03); slab(p, mat, .1, .47, .04)
def strips(mat, y=-.5, n=7, tip=None):                                     # hanging straps
    for x in np.linspace(-.56, .56, n): slab([(x - .075, y), (x + .075, y), (x * 1.1 + .08, -1.28 + .2 * x * x), (x * 1.1, -1.38 + .2 * x * x), (x * 1.1 - .08, -1.28 + .2 * x * x)], mat, .09, .42 - .35 * x * x, .02); tip and ball(x * 1.09, -1.2 + .2 * x * x, .05, tip, .47 - .35 * x * x)
def tab(z, mat, w=.4, y=-1.3, lift=.06): skin(z, mat, lambda X, Y: (np.abs(X) < w) & (Y > y + .05 * np.sin(X * 14)), lift)
def stitch(z, x0, y0, x1, y1, n=5, mat='paper'):                            # a scar with threads across
    lace(z, [(x0, y0), (x1, y1)], .018, 'black', .05); d = np.array([x1 - x0, y1 - y0]); m = np.array([-d[1], d[0]]) / np.hypot(*d) * .07
    for t in np.linspace(.1, .9, n): p = np.array([x0, y0]) + d * t; lace(z, [tuple(p - m), tuple(p + m)], .02, mat, .06)
def satchel(x, y, s=.24, z=.5): box(x, y, s, s * 1.1, 'tan', .18, z, .05); box(x, y + s * .3, s * 1.08, s * .5, 'leather', .2, z, .04); ball(x, y + s * .1, .035, 'bronze', z + .11)
def lava(z, pts, w=.03): lace(z, [tuple(np.array(a) + (np.array(b) - a) * t) for a, b in zip(pts, pts[1:]) for t in (0, .25, .5, .75)] + pts[-1:], w, 'lava', .13)

# ------------------------------------------------------------------ leather
@wear('leather', 'scout')
def _(): z = torso(.5); skin(z, 'tan', rough=.05); skin(z, 'darkleather', lambda X, Y: Y > .52 - .25 * np.abs(X), .05); [(lace(z, [(-.1, y), (.1, y - .11)], .024, 'straw', .08), lace(z, [(.1, y), (-.1, y - .11)], .024, 'straw', .08)) for y in (.75, .6, .45)]; sash(z, -.4, .09, 'darkleather', 'iron'); satchel(.38, -.52); sub(At(-.42, -.45, .55) @ Rot(-12, 'Z'), lambda: (box(0, -.28, .13, .5, 'leather', .1, 0, .03), rod((0, 0, 0), (0, .24, 0), .05, 'darkwood')))
@wear('leather', 'black_gambeson')
def _(): z = torso(1.3, extra=quilt()); skin(z, 'black cloth', rough=.02, res=90); [(lace(torso(1.3), [(-.16, y), (.16, y)], .035, 'leather', .1), ball(.15, y, .05, 'bronze', .62)) for y in (.65, .38, .11, -.16)]; sash(torso(1.3), -.45, .08, 'leather', 'bronze', .1); gorget('black cloth')
@wear('leather', 'wolf_mantle')
def _(): z = torso(.6); skin(z, 'darkleather', rough=.05); sash(z, -.42, .1, 'leather', 'iron'); strap(z, -.45, .8, .4, -.4, .06, 'leather'); furs('gray fur', 5); both(lambda s: path(bend([(s * .1, .55, .62), (s * .14, .38, .66), (s * .08, .2, .62)]), .045, 'bone', .008)); strips('hide', -.75, 6)
@wear('leather', 'snakeskin')
def _(): z = torso(.9, extra=lambda X, Y: .05 * np.abs(np.sin((X + Y) * 16) * np.sin((X - Y) * 16))); skin(z, 'snake', rough=.02, res=95); z = torso(.9); skin(z, 'darkleather', NECK, .06); [skin(z, 'darkleather', lambda X, Y, s=s: np.abs(X - s * (.2 + .14 * Y)) < .035, .07) for s in (-1, 1)]; sash(z, -.42, .07, 'black cloth', 'gold', .08)
@wear('leather', 'cutthroat')
def _():
    z = torso(1.0, waist=.15); skin(z, 'darkleather', rough=.05); strap(z, .5, .85, -.45, -.4, .07, 'leather'); strap(z, -.5, .85, .45, -.4, .07, 'leather', .06)
    for s in (-1, 1): sub(At(s * .2, .02, .66) @ Rot(s * 38, 'Z'), lambda: (box(0, -.2, .11, .4, 'leather', .08, 0, .03), rod((0, .02, .03), (0, .24, .03), .045, 'blackiron'), ball(0, .26, .06, 'iron', .03)))
    sash(z, -.5, .1, 'wine cloth'); path(bend([(-.46, .86, .26), (-.2, .62, .52), (0, .54, .6), (.2, .62, .52), (.46, .86, .26)]), .17, 'wine cloth'); slab([(-.5, -.5), (-.28, -.5), (-.3, -1.2), (-.42, -1.05), (-.54, -1.25)], 'wine cloth', .06, .42, .02)
@wear('leather', 'bear_hide')
def _():
    z = torso(.6, waist=.0); skin(z, 'hide', rough=.1); q = random.Random(9)
    for i in range(150):
        x, y = q.uniform(-.6, .6), q.uniform(-1.15, .75); h = zat(z, x, y)
        if h > .1: tuft(x, y, h - .02, q, 1.1)
    furs('fur', 3, (.66, .54)); [path(bend([(x, .45 - .5 * (.3 - abs(x)), .62), (x + .02, .3 - .5 * (.3 - abs(x)), .68), (x, .12 - .5 * (.3 - abs(x)), .64)]), .05, 'bone', .008) for x in (-.27, -.13, 0, .13, .27)]; sash(z, -.5, .08, 'leather', 'bone', .1)
@wear('leather', 'lamellar')
def _(): z = torso(0); skin(z, 'black cloth'); skin(torso(0, extra=lames()), 'redleather', lambda X, Y: Y < .72, .05, .01, res=95); pads('redleather', .3, .67, .8, 2, 'darkleather'); sash(z, -.42, .06, 'darkleather', 'bronze', .14); gorget('darkleather')
@wear('leather', 'spiked_harness')
def _():
    z = torso(0, waist=.14); skin(z, 'black cloth', rough=.04); [skin(z, 'darkleather', lambda X, Y, y=y: np.abs(Y - y) < .085, .06) for y in (.2, -.2, -.6)]; skin(z, 'darkleather', lambda X, Y: np.abs(np.abs(X) - .4) < .08, .07); skin(z, 'darkleather', hemmed(-1.2, .3), .06)
    [ball(s * .4, y, .06, 'steel', .56) for s in (-1, 1) for y in (.2, -.2, -.6)]; ring(0, .2, .14, .045, 'iron', .64); pads('darkleather', .3, .67, .8); [spike(s * x, y, s * dx, dy, .52) for s in (-1, 1) for x, y, dx, dy in ((.56, .98, -.04, .3), (.7, .96, .06, .3), (.84, .88, .12, .22))]
@wear('leather', 'hunter_coat')
def _():
    z = torso(1.7, -1.44, .1, flare=.22); skin(z, 'leather', rough=.06); skin(z, 'white cloth', lambda X, Y: (np.abs(X) < .15 + .03 * Y) & (Y > -.35), .03); skin(z, 'black', lambda X, Y: (np.abs(X) < .02 + .09 * np.clip(-.4 - Y, 0, 1)) & (Y < -.4), .1, 0)
    both(lambda s: (path(bend([(s * .3, 1.0, .36), (s * .28, .6, .56), (s * .17, .2, .62), (s * .1, -.4, .6)]), .06, 'darkleather'), [ball(s * .28, y, .045, 'bronze', .6) for y in (.25, 0, -.25)], box(s * .4, -.75, .28, .1, 'darkleather', .08, .46, .03))); sash(z, -.42, .07, 'darkleather', 'bronze', .07)
@wear('leather', 'plague_coat')
def _():
    z = torso(1.6, -1.44, .06, flare=.26); skin(z, 'black cloth', rough=.05); skin(z, 'darkleather', lambda X, Y: np.abs(X) < .2, .05); [ball(s * .14, y, .045, 'steel', .64) for s in (-1, 1) for y in (.55, .25, -.05)]; strap(z, -.45, .85, .48, -.55, .055, 'leather', .09); gorget('darkleather', 'black cloth'); sash(z, -.45, .06, 'leather', 'iron', .08)
    for x, m in ((-.42, 'green'), (-.22, 'red')): lathe([(.09, -.24), (.09, .02), (.04, .08), (.04, .15)], m, 14, x, -.62, .56); ball(x, -.45, .05, 'wood', .56)
@wear('leather', 'gladiator')
def _():
    z = torso(0, -.6, .1, extra=pec); strips('redleather', -.55, 7, 'bronze'); skin(z, 'tan', rough=.04); strap(z, -.5, .85, .5, -.3, .07, 'darkleather', .05); skin(torso(0), 'darkleather', lambda X, Y: np.abs(Y + .5) < .16, .09); studs(torso(0), [(x, -.5) for x in (-.5, -.33, .33, .5)], .055, 'bronze', .11); disc(.2, 'bronze', .1, 0, -.5, .62); skull('bone', 0, -.5, .24, .66)
    pads('bronze plate', .36, .66, .82, 3, 'bronze', sides=(1,))
@wear('leather', 'stitched_hides')
def _():
    z = torso(.9); skin(z, 'hide', rough=.05); [skin(z, m, f, .03, .05) for m, f in (('darkleather', lambda X, Y: (X > .06) & (Y > .1)), ('tan', lambda X, Y: (X < .06) & (Y < -.2)), ('redleather', lambda X, Y: (X > .06) & (Y < .1) & (Y > -.6)), ('leather', lambda X, Y: (X > -.2) & (Y < -.6)))]
    stitch(z, .06, .85, .06, -.6, 9); stitch(z, -.6, -.2, .06, -.2, 5); stitch(z, .06, .1, .62, .1, 4); stitch(z, -.2, -.6, .6, -.6, 5)
@wear('leather', 'raven_feathers')
def _():
    z = torso(.4); skin(z, 'black cloth', rough=.04); q = random.Random(6)
    for r in range(4):
        for i in range(13): a = math.pi * (1 + i / 12); k = .82 - r * .13; x, y = k * math.cos(a), 1.12 + k * .85 * math.sin(a); leaf(x, y, .1, .5, 180 + x * 38 + q.uniform(-8, 8), 'black fur' if (i + r) % 2 else 'black plate', .34 + .09 * r - .2 * abs(math.cos(a)))
    sash(z, -.55, .09, 'leather', None); [leaf(x, -.6, .11, .75, 180 + x * 14 + q.uniform(-5, 5), 'black fur' if i % 2 else 'black plate', .44) for i, x in enumerate(np.linspace(-.55, .55, 9))]; skull('oldbone', 0, .42, .3, .72)
@wear('leather', 'bandolier')
def _(): z = torso(.8); skin(z, 'tan', rough=.06); skin(z, 'darkleather', lambda X, Y: np.abs(X) < .05, .03); strap(z, -.5, .9, .52, -.45, .1, 'darkleather', .06); [satchel(-.34 + i * .22, .67 - i * .29, .21, .6) for i in range(4)]; sash(z, -.6, .08, 'darkleather', 'iron'); path(bend([(-.44, .92, .24), (-.18, .7, .5), (0, .64, .58), (.18, .7, .5), (.44, .92, .24)]), .15, 'green cloth')
@wear('leather', 'swamp_scales')
def _():
    b = torso(.8, extra=lambda X, Y: .09 * np.clip(np.cos(X * 21) * np.cos(Y * 17) + .3, 0, 1)); skin(b, 'greenleather', rough=.03, res=95); z = torso(.8); skin(z, 'tan', lambda X, Y: np.abs(X) < .2 - .05 * np.abs(np.sin(Y * 9)), .04); [lace(z, [(-.17, y), (.17, y)], .02, 'darkwood', .06) for y in np.arange(-1.0, .8, .2)]; sash(z, -.45, .08, 'darkleather', 'bone', .09); [spike(s * x, y, s * .1, .2, .38, .07, 'bone') for s in (-1, 1) for x, y in ((.55, .92), (.7, .82), (.82, .66))]
@wear('leather', 'bark_and_moss')
def _():
    z = torso(0); skin(z, 'greenleather', rough=.05); q = random.Random(12)
    for y in (-1.0, -.55, -.1, .35): [slab([(x - .16, y - .3), (x - .13, y + .26), (x + .02, y + .33), (x + .14, y + .24), (x + .16, y - .26), (x + .02, y - .34)], 'darkwood', .12, zat(z, x, max(y, -1.05)) + .05 - (y + 1) * .02, .03) for x in (-.42 + q.uniform(-.04, .04), -.02, .4 + q.uniform(-.04, .04))]
    pads('darkwood', .32, .67, .8, 2); [ball(x, y, .12, 'moss', .5, (1.4, .8, .6), .3) for x, y in ((-.62, .95), (.7, .92), (-.3, -.35), (.36, .12), (.1, -.8), (-.45, .5))]; path(bend([(-.5, .5, .55), (-.1, .1, .72), (.2, -.3, .7), (.5, -.5, .5)]), .035, 'herb')
@wear('leather', 'headhunter')
def _(): z = torso(.0); skin(z, 'darkleather', rough=.06); strap(z, -.48, .88, .5, -.4, .08, 'hide', .05); sash(z, -.42, .1, 'hide', None); [skull('oldbone', x, y, .32, .6) for x, y in ((-.38, -.56), (0, -.62), (.38, -.56))]; [rod((x, -.8, .6), (x + .02, -1.15, .6), .035, 'black fur', .01) for x in (-.38, 0, .38)]; furs('black fur', 8, (.6, .48), 34); [ball(x, .5 - abs(x) * -.5, .05, 'red', .6) for x in (-.24, -.08, .08, .24)]

# ------------------------------------------------------------------ metal
@wear('metal', 'gothic_fluted')
def _():
    flute = lambda X, Y: .05 * np.abs(np.sin(np.arctan2(X, Y + 1.1) * 13)) + .5 * keel(X, Y); skin(torso(1.4), 'chain'); skin(torso(0, -.55, .16, extra=flute), 'plate', None, .06, .01, res=95); fauld(torso(0, -1.0, .08, flare=.14), 'plate', n=3, edge='bronze'); tassets('plate', 'bronze', -.72); pads('plate', .32, .67, .8, 3, 'bronze'); gorget('plate', 'bronze')
@wear('metal', 'black_knight')
def _():
    hung('wine cloth', rag=.12); skin(torso(1.3), 'blackiron'); skin(torso(0, -.5, .14, extra=keel), 'black plate', None, .06, .02); fauld(torso(0, -1.2, .08, flare=.12), 'black plate', edge='iron'); pads('black plate', .35, .67, .8, 2, 'iron'); gorget('black plate', 'iron'); [spike(s * x, y, s * dx, dy, .48, .085, 'iron') for s in (-1, 1) for x, y, dx, dy in ((.5, 1.02, -.02, .36), (.7, 1.04, .06, .36), (.88, .92, .1, .28))]
@wear('metal', 'bone_plate')
def _():
    skin(torso(1.2), 'darkleather', rough=.05); skin(torso(0, -.5, .16, extra=lambda X, Y: .09 * np.abs(np.sin(Y * 11 + 2.2 * np.abs(X))) * (Y < .55)), 'bone plate', None, .06, .04); pads('bone plate', .33, .67, .8, 2); sash(torso(), -.55, .09, 'darkleather', None, .06); skull('bone', 0, -.56, .32, .56); [rod((x, -.72, .46), (x * 1.15, -1.25 + .2 * abs(x), .42), .075, 'bone', .03) for x in (-.5, -.3, .3, .5)]
    both(lambda s: path(bend([(s * .72, .98, .4), (s * .92, 1.1, .42), (s * .9, 1.42, .36)]), .1, 'bone', .012)); column([(0, .85), (0, .2), (0, -.35)], .2, .17, .58)
@wear('metal', 'bronze_lamellar')
def _(): z = torso(1); skin(z, 'redcloth'); skin(torso(0, extra=lames(.15, .18, .07)), 'bronze plate', lambda X, Y: Y < .7, .05, .01, res=95); pads('bronze plate', .3, .67, .8, 3); sash(z, -.42, .08, 'leather', 'gold', .16); gorget('leather', 'bronze')
@wear('metal', 'paladin')
def _():
    hung('white cloth'); skin(torso(1.4), 'chain'); skin(torso(0, -.5, .14, extra=keel), 'plate', None, .06, .02); fauld(torso(0, -1.2, .08, flare=.12), 'plate', edge='gold plate'); skin(torso(0, -1.3, .08, flare=.1), 'blue cloth', lambda X, Y: (np.abs(X) < .22) & (Y < -.42), .16); pads('plate', .34, .67, .8, 2, 'gold'); gorget('gold plate'); box(0, .12, .12, .8, 'gold', .14, .72, .03); box(0, .28, .5, .12, 'gold', .14, .7, .03); cutgem('ruby', 0, .28, .12, .82)
@wear('metal', 'red_lacquer')
def _():
    skin(torso(1.2), 'black cloth'); skin(torso(0, -.5, .06, extra=lambda X, Y: .06 * ((Y / .15) % 1)), 'red plate', None, .07, .01, res=95)
    for x in (-.48, -.16, .16, .48): [box(x * (1 + .03 * i), -.62 - i * .17, .29, .15, 'red plate', .1, .48 - .5 * x * x, .03) for i in range(4)]; box(x * 1.1, -1.24, .3, .05, 'gold plate', .1, .49 - .5 * x * x, .02)
    both(lambda s: [box(s * .76, .82 - i * .16, .42, .145, 'red plate', .12, .42 - .03 * i, .03, -s * 6) for i in range(5)]); both(lambda s: box(s * .72, .94, .44, .06, 'gold plate', .14, .44, .02, -s * 6)); sash(torso(), -.46, .055, 'gold cloth', None, .1); [ball(x, y, .032, 'gold cloth', zat(torso(), x, y) + .12) for x in (-.36, -.12, .12, .36) for y in np.arange(-.3, .65, .15)]
@wear('metal', 'northern_mail')
def _(): skin(torso(.9, waist=.04, extra=mail), 'chain', res=95); z = torso(.9, waist=.04); skin(z, 'leather', hemmed(-1.2, .1), .05); sash(z, -.42, .1, 'darkleather', 'bronze', .06); furs('fur', 4); both(lambda s: disc(.12, 'gold', .08, s * .24, .52, .62)); path([(-.24, .52, .67), (0, .44, .7), (.24, .52, .67)], .03, 'gold')
@wear('metal', 'blood_knight')
def _():
    skin(torso(1.3), 'blackiron'); skin(torso(0, -.5, .16, extra=keel), 'red plate', None, .06, .02); z = torso(0, -.5, .16, extra=keel)
    for s in (-1, 1): [slab([(s * .06, y), (s * .5, y + .22), (s * .46, y + .04), (s * .06, y - .16)], 'black plate', .06, .62, .02) for y in (.42, .1, -.22)]
    tassets('red plate', 'blackiron'); pads('red plate', .35, .67, .8, 3, 'blackiron'); [spike(s * x, y, s * dx, dy, .46, .08, 'blackiron') for s in (-1, 1) for x, y, dx, dy in ((.62, 1.04, .1, .34), (.94, .78, .1, .22))]; gorget('red plate', 'blackiron'); cutgem('ruby', 0, .56, .16, .68)
@wear('metal', 'frost_plate')
def _():
    skin(torso(1.3), 'chain'); skin(torso(0, -.5, .14, extra=keel), 'blue plate', None, .06, .02); fauld(torso(0, -1.2, .08, flare=.12), 'blue plate', edge='steel'); pads('blue plate', .33, .67, .8, 2, 'steel'); furs('white fur', 7, (.52, .42), 36); [crystal('aqua', s * x, y, .08, h, -s * a, .5) for s in (-1, 1) for x, y, h, a in ((.6, .9, .4, 12), (.78, .86, .3, 34), (.9, .74, .22, 56))]; cutgem('sapphire', 0, .3, .17, .68)
@wear('metal', 'hellforged')
def _():
    z = torso(0, -.5, .14, extra=keel); skin(torso(1.3), 'blackiron'); skin(z, 'black plate', None, .06, .05); fauld(torso(0, -1.2, .08, flare=.12), 'black plate'); pads('black plate', .35, .67, .8, 2); [lava(z, p) for p in ([(-.5, .5), (-.3, .3), (-.34, .1), (-.1, -.1)], [(.5, .6), (.25, .45), (.3, .2), (.05, .05)], [(-.1, -.1), (.05, .05), (.1, -.3), (.3, -.42)])]
    both(lambda s: (path(bend([(s * .7, 1.0, .45), (s * .95, 1.1, .45), (s * .88, 1.44, .4)]), .11, 'blackiron', .012), path([(s * .52, .88, .55), (s * .68, .8, .58), (s * .84, .86, .52)], .025, 'lava'))); [ball(x, y, .06, 'lava', .52, (1.8, .6, .5)) for x, y in ((-.3, -.7), (.2, -.9), (-.1, -1.1), (.4, -.68))]
@wear('metal', 'juggernaut')
def _():
    skin(torso(1.5, waist=0), 'iron'); skin(torso(0, -.6, 0, extra=lambda X, Y: .08 * np.exp(-(X / .5) ** 4)), 'old plate', None, .1, .03); [skin(torso(0, -.6, 0), 'iron', lambda X, Y, y=y: np.abs(Y - y) < .07, .2, .02) for y in (.55, -.35)]; studs(torso(0, -.6, 0), [(x, y) for x in (-.5, -.25, 0, .25, .5) for y in (.55, -.35)], .055, 'steel', .2); fauld(torso(0, -1.25, 0, flare=.16), 'old plate', y=-.55, n=3, step=.23, edge='iron'); pads('old plate', .4, .64, .8, 3, 'iron', .2); gorget('old plate', 'iron')
@wear('metal', 'cuirassier')
def _():
    z = torso(1.7, -1.4, .08, flare=.2); skin(z, 'tan', rough=.05); skin(torso(0, -.45, .16, extra=keel), 'black plate', None, .1, .02); sash(torso(0), -.42, .1, 'redcloth', None, .15); ball(.42, -.46, .16, 'redcloth', .46, (.9, 1, .7), .1); [slab([(.32, -.5), (.5, -.5), (.5 + d, -1.1), (.36 + d, -1.0)], 'redcloth', .05, .5 + d * .2, .02) for d in (0, .14)]; both(lambda s: skin(torso(0), 'leather', lambda X, Y: (np.abs(X - s * .38) < .07) & (Y > .5), .16)); both(lambda s: ball(s * .38, .52, .06, 'bronze', .56)); path(bend([(-.36, .98, .3), (0, .84, .5), (.36, .98, .3)]), .13, 'white cloth')
@wear('metal', 'iron_maiden')
def _():
    skin(torso(0), 'blackiron'); skin(torso(0, -1.1, .08), 'iron', None, .07, .03); skin(torso(0), 'black', lambda X, Y: (np.abs(X) < .022) & (Y > -1.1) & (Y < .82), .1, 0); [skin(torso(0), 'blackiron', lambda X, Y, y=y: np.abs(Y - y) < .06, .11) for y in (.5, -.15, -.8)]
    [spike(x, y, x * .25, .06, .56, .085) for y in (.18, -.48) for x in (-.42, -.18, .18, .42)]; box(0, -.15, .2, .26, 'bronze', .12, .68, .04); ball(0, -.13, .045, 'black', .75); pads('iron', .32, .67, .8, 1, 'blackiron'); [spike(s * .72, 1.0, s * .08, .34, .46, .09) for s in (-1, 1)]
@wear('metal', 'verdigris')
def _(): dentz = lambda X, Y: keel(X, Y) - .14 * np.exp(-((X + .28) / .16) ** 2 - ((Y - .2) / .18) ** 2); skin(torso(1.2), 'darkleather'); skin(torso(0, -.5, .12, extra=dentz), 'green plate', None, .06, .05); fauld(torso(0, -1.2, .08, flare=.12), 'green plate', edge='bronze'); pads('green plate', .32, .67, .8, 3, 'bronze'); gorget('bronze plate'); skin(torso(0, -.5, .12, extra=dentz), 'bronze plate', lambda X, Y: noise(X, Y, .9, 2) > .13, .075, .02)
@wear('metal', 'four_mirrors')
def _():
    skin(torso(1.5, waist=.04, extra=mail), 'chain', res=95); [slab([(s * .1, .5), (s * .3, .5), (s * .3, 1.0), (s * .18, 1.0)], 'leather', .06, .52, .02) for s in (-1, 1)]; disc(.42, 'gold plate', .12, 0, .16, .6); disc(.36, 'plate', .12, 0, .16, .65); ring(0, .16, .2, .035, 'gold', .72); ball(0, .16, .1, 'gold', .72); both(lambda s: (disc(.2, 'gold plate', .12, s * .54, -.2, .42), disc(.15, 'plate', .12, s * .54, -.2, .47))); sash(torso(1.5, waist=.04), -.52, .1, 'wine cloth', 'gold', .07)
@wear('metal', 'legion_bands')
def _(): strips('redleather', -.6, 7, 'bronze'); skin(torso(.7, -1.2), 'wine cloth'); [skin(torso(0, -.75, .06), 'plate', lambda X, Y, i=i: np.abs(Y - .5 + i * .21 + .05 * X * X) < .1, .06 + .022 * (i % 2), .02) for i in range(6)]; [ball(s * .07, .5 - i * .21, .04, 'bronze', .68) for i in range(6) for s in (-1, 1)]; pads('plate', .32, .66, .82, 3, 'bronze', .14); gorget('redcloth')
@wear('metal', 'grave_knight')
def _():
    hung('gray cloth', rag=.2); skin(torso(1.2), 'black cloth'); z = torso(0, -.55, .16, extra=lambda X, Y: keel(X, Y) - 9 * np.maximum(.13 - np.hypot(X - .28, (Y + .15) * .8), 0)); [path(bend([(.1, y, .5), (.3, y + .02, .52), (.45, y - .06, .42)]), .04, 'bone') for y in (-.05, -.17, -.29)]; skin(z, 'old plate', None, .06, .06); pads('old plate', .34, .67, .8, 2, 'rust'); gorget('rust'); sash(torso(0), -.6, .08, 'darkleather', None, .06); skull('oldbone', 0, -.62, .34, .55); strips('gray cloth', -.7, 5); lace(torso(0), [(-.3, .7), (-.2, .45), (-.3, .25), (-.18, 0)], .02, 'black', .15)
@wear('metal', 'royal_guard')
def _(): skin(torso(1.6, waist=.04, extra=mail), 'chain', res=95); z = torso(0, -1.3, .04); tab(z, 'blue cloth', .46, -1.3); [skin(z, 'gold cloth', lambda X, Y, s=s: (np.abs(X - s * .42) < .04) & (Y > -1.3), .09) for s in (-1, 1)]; pads('gold plate', .33, .67, .8, 2, 'plate'); gorget('gold plate'); sash(z, -.45, .08, 'darkleather', 'gold', .1); sub(At(0, .25, .66) @ Matrix.Scale(.3, 4), lambda: (slab([(-.8, -.6), (.8, -.6), (1, .6), (.45, 0), (0, .85), (-.45, 0), (-1, .6)], 'gold', .2, 0, .04)))
@wear('metal', 'half_plate')
def _(): skin(torso(1.6, waist=.06, extra=mail), 'chain', res=95); z = torso(0, -.5, .14); skin(z, 'old plate', lambda X, Y: X > -.12 + .25 * Y, .08, .03); strap(z, -.52, .75, .3, .1, .06, 'leather', .06); strap(z, -.55, -.3, .4, -.3, .06, 'leather', .1); pads('old plate', .38, .66, .84, 3, 'iron', sides=(1,)); sash(torso(0), -.5, .07, 'darkleather', 'iron', .1); [spike(.66, 1.06, .02, .3, .5, .09), spike(.9, .94, .1, .24, .46, .08)]
@wear('metal', 'obsidian_shards')
def _():
    skin(torso(.9), 'black cloth'); q = random.Random(21)
    for y in (-1.0, -.68, -.36, -.04, .28, .56): [slab([(x - .15, y + .2), (x + .13, y + .24), (x + .16, y - .02), (x + q.uniform(-.06, .06), y - .26), (x - .14, y - .05)], 'obsidian', .12, zat(torso(0), x * .9, y) + .06, .015) for x in np.linspace(-.5, .5, 5) + (.05 if round(y * 100) % 64 else 0)]
    both(lambda s: [slab([(s * .5, .8), (s * .75, .95), (s * (.96 - i * .06), 1.2 - i * .22), (s * .9, .62 - i * .16), (s * .62, .56 - i * .1)], 'obsidian', .12, .5 - i * .06, .015) for i in range(3)]); sash(torso(0), -.5, .06, 'purple cloth', None, .2)
@wear('metal', 'demon_maw')
def _():
    skin(torso(1.3), 'blackiron'); skin(torso(0, -.55, .1), 'dark plate', None, .08, .04); relief(lambda X, Y: ell(X, Y, 0, 0, .46, .27, .08), 'black', -.6, .6, -.5, .5, 90, z=.62, at=(0, -.02)); path([(.47 * math.cos(a), -.02 + .29 * math.sin(a), .64) for a in np.linspace(0, 6.3, 26)], .055, 'red plate')
    [(rod((x, .24 - .5 * x * x, .7), (x * .96, .0 - .3 * abs(x), .74), .065, 'bone', .008), rod((x, -.27 + .5 * x * x, .7), (x * .96, -.06, .74), .06, 'bone', .008)) for x in (-.33, -.17, 0, .17, .33)]; both(lambda s: slab([(s * .12, .42), (s * .46, .66), (s * .42, .44), (s * .18, .34)], 'black', .05, .66, .01))
    pads('dark plate', .35, .67, .8, 2, 'red plate'); both(lambda s: path(bend([(s * .62, 1.0, .45), (s * .72, 1.25, .45), (s * .5, 1.44, .42)]), .1, 'bone', .012)); tassets('dark plate', 'red plate', -.6)
@wear('metal', 'spider_queen')
def _():
    skin(torso(1.2), 'purple cloth'); skin(torso(0, -.5, .2, extra=keel), 'black plate', None, .06, .02); ball(0, -.02, .19, 'obsidian', .68, (.85, 1.2, .7)); ball(0, .27, .12, 'obsidian', .7); cutgem('ruby', 0, -.04, .1, .83); both(lambda s: [path(bend([(s * .08, .2 - i * .07, .72), (s * .4, .52 - i * .24, .74), (s * .56, .2 - i * .27, .5)]), .035, 'steel', .012) for i in range(4)])
    pads('black plate', .33, .67, .8, 2, 'steel'); both(lambda s: [path(bend([(s * .7, .9, .42), (s * (.88 + .04 * i), 1.15 - i * .16, .45), (s * .99, .82 - i * .2, .4)]), .05, 'blackiron', .01) for i in range(3)]); fauld(torso(0, -1.2, .08, flare=.12), 'black plate', edge='steel')
@wear('metal', 'sun_tyrant')
def _():
    hung('redcloth'); skin(torso(1.4), 'chain'); skin(torso(0, -.5, .14, extra=keel), 'plate', None, .06, .02); fauld(torso(0, -1.25, .08, flare=.14), 'plate', edge='gold plate'); tassets('redleather', 'gold plate', -.56); sash(torso(0), -.47, .09, 'gold plate', None, .14)
    sub(At(0, .14, .64), lambda: (around(12, lambda: slab([(-.065, .2), (.065, .2), (0, .5)], 'gold', .08, .02, .015)), disc(.27, 'blackiron', .1, 0, 0, .06), skull('gold', 0, 0, .4, .14))); pads('gold plate', .34, .67, .8, 3, 'plate'); gorget('gold plate')

# ------------------------------------------------------------------ robes
@wear('robe', 'necromancer')
def _():
    z = robe('black cloth', 'purple cloth', 'darkleather', None, ragged=.16, hem=-1.36); both(lambda s: [path(bend([(s * .06, .66 - i * .2, .54), (s * .28, .7 - i * .2, .5), (s * .4, .52 - i * .2, .4)]), .045, 'bone', .02) for i in range(3)]); skull('bone', 0, -.14, .32, .56); pads('bone plate', .27, .6, .86); both(lambda s: skull('oldbone', s * .62, .86, .34, .5))
@wear('robe', 'blood_priest')
def _(): z = robe('wine cloth', 'redcloth', 'black cloth', 'gold'); skin(z, 'black cloth', lambda X, Y: (np.abs(X) < .2) & (Y < .6) & (Y > -1.25), .05); [skin(z, 'red', lambda X, Y, x=x, y=y: (np.abs(X - x) < .025) & (Y < y) & (Y > -1.25), .065, 0) for x, y in ((-.12, .2), (0, .45), (.1, -.1))]; cutgem('ruby', 0, .52, .18, .56); gorget('gold plate')
@wear('robe', 'hermit')
def _(): z = robe('brown cloth', None, None, None, ragged=.14, hem=-1.38); skin(z, 'gray cloth', lambda X, Y: Y > .35 - .5 * np.abs(X) + .06 * np.sin(X * 19), .07, .04); sub(At(0, .92, .3) @ Matrix.Scale(.55, 4), lambda: hoodie('gray cloth')); lace(z, [(-.6, -.2), (0, -.27), (.6, -.2)], .05, 'straw', .05); [lace(z, [(x, -.26), (x + .04, -.62)], .035, 'straw', .08) for x in (-.18, -.1)]; ring(.28, -.44, .12, .03, 'iron', .56)
@wear('robe', 'inquisitor')
def _(): z = robe('white cloth', 'redcloth', 'darkleather', 'iron'); skin(z, 'redcloth', lambda X, Y: ((np.abs(X) < .06) & (np.abs(Y - .32) < .34)) | ((np.abs(X) < .22) & (np.abs(Y - .42) < .06)), .07); pads('old plate', .28, .6, .86, 2, 'iron'); [path([(s * .3, -.12, .5), (s * .34, -.5, .52), (s * .1, -.62, .56)], .03, 'chain') for s in (-1, 1)]; box(0, -.66, .2, .26, 'leather', .1, .58, .03)
@wear('robe', 'raven_witch')
def _():
    z = robe('black cloth', None, 'wine cloth', 'steel', ragged=.18, hem=-1.36); q = random.Random(5)
    for r in range(3): [leaf(k * math.cos(a), 1.12 + k * .75 * math.sin(a), .095, .44, 180 + 34 * math.cos(a) + q.uniform(-9, 9), 'black plate' if (i + r) % 2 else 'black fur', .3 + .1 * r) for i in range(11) for a, k in ((math.pi * (1 + i / 10), .72 - r * .13),)]
    cutgem('amethyst', 0, .4, .15, .66)
@wear('robe', 'bone_shaman')
def _(): z = robe('hide', None, 'leather', None, ragged=.16, hem=-1.3); furs('fur', 11, (.56, .46), 34); skull('oldbone', 0, .38, .4, .56); both(lambda s: path(bend([(s * .14, .55, .6), (s * .4, .62, .58), (s * .44, .92, .5)]), .055, 'oldbone', .01)); [rod((x, -.16, .5), (x * 1.1, -.62 - .1 * (i % 2), .54), .045, 'bone', .012) for i, x in enumerate((-.4, -.24, -.08, .08, .24, .4))]; [skin(z, 'redcloth', lambda X, Y, y=y: np.abs(Y - y - .06 * np.sign(np.sin(X * 22))) < .035, .04) for y in (-.95, -1.12)]
@wear('robe', 'storm_caller')
def _(): z = robe('night', 'gray cloth', 'darkleather', 'steel'); [lace(z, p, .03, 'bolt', .05) for p in ([(-.35, .6), (-.2, .3), (-.36, .22), (-.2, -.05)], [(.3, -.35), (.45, -.7), (.28, -.76), (.42, -1.2)], [(-.4, -.4), (-.28, -.75), (-.44, -.82), (-.32, -1.15)])]; pads('plate', .27, .6, .86, 2, 'steel'); cutgem('sapphire', 0, .5, .16, .56)
@wear('robe', 'desert_nomad')
def _(): z = robe('tan', 'white cloth', 'redcloth', None); path(bend([(-.45, .98, .3), (-.2, .74, .5), (0, .66, .58), (.2, .74, .5), (.45, .98, .3)]), .18, 'white cloth'); strap(z, -.42, .7, .45, -.15, .05, 'leather', .07); satchel(.44, -.3, .24, .5); sub(At(-.2, -.2, .6) @ Rot(28, 'Z'), lambda: (path(bend([(0, 0, 0), (.0, -.3, 0), (.14, -.5, 0)]), .06, 'leather', .03), rod((0, 0, 0), (0, .2, 0), .045, 'bone')))
@wear('robe', 'executioner_apron')
def _(): z = gown(hem=-1.3); skin(z, 'black cloth'); cuffs('darkleather', .3); skin(z, 'leather', lambda X, Y: (np.abs(X) < .4 - .12 * np.clip(Y, 0, 1)) & (Y < .62) & (Y > -1.2), .06, .05); skin(z, 'red', lambda X, Y: noise(X, Y, .8, 1) * (np.abs(X) < .38) * (Y < .2) * (Y > -1.15) > .17, .1, .0); both(lambda s: strap(z, s * .24, .62, s * .2, 1.0, .05, 'darkleather', .06)); sash(z, -.15, .06, 'darkleather', 'iron', .1)

# ------------------------------------------------------------------ helmets
def shell(rx=.6, ry=.8, cy=0, h=.65): return lambda X, Y: ell(X, Y, 0, cy, rx, ry, h)
def hole(z, mask, lift=.09): relief(lambda X, Y: np.where(mask(X, Y), z(X, Y) + lift, -9), 'black', -1, 1, -1, 1, 110)
def eyes(z, x=.26, y=.0, w=.17, h=.075, tilt=0): hole(z, lambda X, Y: ((np.abs(X) - x) / w) ** 2 + ((Y - y - tilt * (np.abs(X) - x)) / h) ** 2 < 1)
def shellof(z, mat, mask=None, lift=0, rough=.03): relief(lambda X, Y: z(X, Y) + lift if mask is None else np.where(mask(X, Y), z(X, Y) + lift, -9), mat, -1, 1, -1, 1, 90, rough=rough)
@wear('helmet', 'pig_snout')
def _():
    z = lambda X, Y: smax(ell(X, Y, 0, .05, .6, .85, .55), ell(X, Y, 0, -.2, .36, .34, .95), k=.06); shellof(z, 'plate'); eyes(z, .27, .12, .17, .055); hole(z, lambda X, Y: (np.hypot((np.abs(X) - .14) % .12 - .06, (Y + .36) % .12 - .06) < .03) & (np.abs(X) < .3) & (np.abs(Y + .3) < .14)); both(lambda s: ball(s * .55, .1, .1, 'bronze', .3))
@wear('helmet', 'black_sallet')
def _(): z = shell(.62, .8, .05); shellof(z, 'black plate', lambda X, Y: Y > -.35 - .3 * np.abs(X)); hole(z, lambda X, Y: (np.abs(X) < .5) & (np.abs(Y + .02 + .08 * np.abs(X)) < .055)); path(bend([(0, .82, .15), (0, .5, .5), (0, .1, .7)]), .05, 'iron'); relief(lambda X, Y: np.where((Y < -.38) & (Y > -.85 + .5 * X * X) & (np.abs(X) < .52), .55 - .5 * X * X, -9), 'dark plate', res=90, rough=.03); [ball(x, -.27 - .1 * abs(x), .04, 'iron', .68 - .4 * x * x) for x in (-.4, -.2, 0, .2, .4)]
@wear('helmet', 'burgonet')
def _(): z = shell(.56, .72, .05); hole(shell(.5, .7, -.2, .4), lambda X, Y: Y < 0, 0); shellof(z, 'old plate', lambda X, Y: Y > -.05); slab([(-.6, .0), (.6, .0), (.42, -.2), (-.42, -.2)], 'old plate', .1, .68, .04); both(lambda s: slab([(s * .36, -.08), (s * .62, -.04), (s * .6, -.6), (s * .4, -.82), (s * .3, -.5)], 'old plate', .12, .42, .05)); path(bend([(0, .05, .72), (0, .6, .6), (0, .88, .2)]), .08, 'bronze'); [ball(s * .48, y, .045, 'bronze', .52) for s in (-1, 1) for y in (-.2, -.42)]
@wear('helmet', 'kettle_hat')
def _(): ball(0, -.5, .5, 'black', .0, (.95, .8, .6)); ball(0, -.08, .95, 'old plate', 0, (1, .24, .75), .04); shellof(shell(.58, .75, -.02), 'old plate', lambda X, Y: Y > -.02, .1); ring(0, -.02, .6, .05, 'iron', .1, 78); [ball(x, .0 - .1 * (1 - x * x), .045, 'bronze', .72 - .5 * x * x) for x in (-.45, -.22, 0, .22, .45)]; path(bend([(-.45, -.25, .3), (-.3, -.8, .35), (.0, -.92, .4), (.3, -.8, .35), (.45, -.25, .3)]), .04, 'leather')
@wear('helmet', 'raider_goggles')
def _():
    z = shell(.6, .8, .02); shellof(z, 'dark plate', lambda X, Y: Y > -.12); shellof(z, 'chain', lambda X, Y: (Y <= -.1) & (Y > -.85), -.03 , .08); both(lambda s: (ball(s * .26, -.12, .19, 'black', .5, (1.15, .85, .5)), ring(s * .26, -.12, .2, .06, 'bronze plate', .6, sy=.8))); box(0, -.26, .15, .4, 'bronze plate', .14, .68, .05); path(bend([(0, .0, .7), (0, .5, .58), (0, .82, .15)]), .07, 'bronze plate'); box(0, .1, 1.1, .11, 'bronze plate', .18, .56, .04)
@wear('helmet', 'raven_beak')
def _():
    z = lambda X, Y: smax(ell(X, Y, 0, .1, .58, .78, .6), cap(X, Y, 0, -.05, 0, -.8, .3, .03, .95), k=.06); shellof(z, 'black plate'); eyes(z, .28, .14, .17, .09, .5); path(bend([(0, .05, .75), (0, -.4, 1.0), (0, -.86, .9)]), .035, 'iron', .015); both(lambda s: [leaf(s * .42, .3 + i * .1, .1, .6 - i * .06, -s * (62 - i * 18), 'black fur' if i % 2 else 'black plate', .3) for i in range(4)])
@wear('helmet', 'horned_great_helm')
def _(): z = lambda X, Y: np.where((np.abs(Y + .08) < .82), .62 * np.sqrt(np.clip(1 - (X / .6) ** 2, 0, 1)), -9); shellof(z, 'dark plate', lambda X, Y: np.abs(X) < .6); hole(z, lambda X, Y: (np.abs(np.abs(X) - .27) < .19) & (np.abs(Y - .06) < .05)); hole(z, lambda X, Y: (np.abs(np.abs(X) - .24) < .13) & (np.abs(Y + .4) < .2) & (np.abs(X * 9 % 1 - .5) < .22)); box(0, -.08, .12, 1.55, 'iron', .1, .66, .03); box(0, .19, 1.12, .1, 'iron', .14, .58, .03); both(lambda s: (ball(s * .55, .42, .15, 'iron', .2), path(bend([(s * .55, .42, .2), (s * .88, .42, .2), (s * .9, .96, .15)]), .14, 'oldbone', .015)))
@wear('helmet', 'demon_mask')
def _():
    z = lambda X, Y: smax(ell(X, Y, 0, 0, .64, .84, .5), ell(X, Y, 0, -.08, .15, .24, .75), cap(X, Y, .1, .16, .48, .36, .12, .08, .66), cap(X, Y, -.1, .16, -.48, .36, .12, .08, .66), k=.05); shellof(z, 'red plate'); eyes(z, .28, .1, .17, .085, .5); hole(z, lambda X, Y: ((X / .42) ** 2 + ((Y + .46) / .17) ** 2) < 1); [rod((x, -.34, .55), (x, -.56, .62), .055, 'bone', .008) for x in (-.27, -.13, .13, .27)]; both(lambda s: (path(bend([(s * .2, -.56, .5), (s * .3, -.4, .66), (s * .34, -.16, .6)]), .06, 'bone', .01), path(bend([(s * .3, .55, .3), (s * .56, .66, .3), (s * .5, .98, .25)]), .11, 'blackiron', .012)))
@wear('helmet', 'steel_skull')
def _(): z = lambda X, Y: smax(ell(X, Y, 0, .16, .64, .74, .6), ell(X, Y, 0, -.42, .4, .48, .55), k=.06); shellof(z, 'plate'); hole(z, lambda X, Y: ((np.abs(X) - .26) / .18) ** 2 + ((Y - .02) / .17) ** 2 < 1); hole(z, lambda X, Y: (np.abs(X) < .1 * (-.14 - Y) / .2) & (Y > -.34)); hole(z, lambda X, Y: (np.abs(X) < .34) & (np.abs(Y + .56) < .13) & ((np.abs((X / .1 % 1) - .5) > .36) | (np.abs(Y + .56) < .022))); path(bend([(0, .2, .7), (0, .6, .5), (0, .88, .1)]), .045, 'bronze'); [ball(s * .52, y, .045, 'bronze', .38) for s in (-1, 1) for y in (.4, .22)]
@wear('helmet', 'mail_veil')
def _(): z = shell(.58, .78, .06); relief(lambda X, Y: np.where((Y < .06) & (Y > -.95 + .12 * np.abs(np.sin(X * 9))), smax(ell(X, Y, 0, -.1, .62, .9, .55), ell(X, Y, 0, -.65, .72, .42, .4), k=.06) + mail(X, Y), -9), 'chain', res=100); shellof(z, 'bronze plate', lambda X, Y: Y > .08, .04); eyes(shell(.64, .9, -.1, .7), .25, -.1, .17, .09); box(0, .08, 1.12, .12, 'gold plate', .16, .56, .04); box(0, -.12, .12, .4, 'gold plate', .12, .66, .04); lathe([(.12, .76), (.06, .86), (.01, .98)], 'gold plate', 16)
@wear('helmet', 'bandit_hood')
def _(): sub(At(0, -.08, 0), lambda: hoodie('black cloth')); relief(lambda X, Y: np.where(Y < -.1 - .12 * np.abs(X), ell(X, Y, 0, -.3, .44, .5, .42) + .03 * np.sin((Y + .3 * np.abs(X)) * 30), -9), 'gray cloth', res=90, z=.14, rough=.04)
@wear('helmet', 'dragon_bone')
def _():
    z = lambda X, Y: smax(ell(X, Y, 0, .2, .56, .55, .5), cap(X, Y, 0, .1, 0, -.6, .4, .24, .75), k=.06); shellof(z, 'bone plate', rough=.05); eyes(z, .3, .1, .16, .1, .5); hole(z, lambda X, Y: ((np.abs(X) - .1) / .05) ** 2 + ((Y + .6) / .1) ** 2 < 1); both(lambda s: (path(bend([(s * .3, .5, .3), (s * .62, .66, .3), (s * .88, .96, .2)]), .13, 'oldbone', .012), path(bend([(s * .48, .25, .3), (s * .8, .28, .3), (s * .97, .5, .2)]), .09, 'oldbone', .01), [rod((s * x, y, .4), (s * (x + .02), y - .24, .44), .055, 'bone', .008) for x, y in ((.12, -.74), (.26, -.6), (.34, -.4))]))
@wear('helmet', 'thorn_crown')
def _():
    for p, r in ((0, .055), (2.1, .05), (4.2, .045)): path([((.74 + .05 * math.cos(7 * a + p)) * math.cos(a), -.1 + (.42 + .05 * math.cos(7 * a + p)) * math.sin(a) + .07 * math.sin(5 * a + p), .3 - .45 * math.sin(a)) for a in np.linspace(0, 6.29, 50)], r, 'darkwood')
    q = random.Random(3); [rod((.74 * math.cos(a), -.1 + .42 * math.sin(a), .32 - .45 * math.sin(a)), ((.74 + .2) * math.cos(a), -.1 + .42 * math.sin(a) + q.uniform(.12, .34) * (1 if i % 3 else -1), .4 - .45 * math.sin(a)), .05, 'darkwood', .006) for i, a in enumerate(np.linspace(0, 6.283, 22)[:-1])]; [ball(x, y, .055, 'red', z, (.8, 1.4, .8)) for x, y, z in ((-.4, -.58, .74), (.1, -.66, .8), (.48, -.52, .7))]
@wear('helmet', 'iron_warlord')
def _(): z = shell(.62, .8, -.02); shellof(z, 'black plate', lambda X, Y: Y > -.8); hole(z, lambda X, Y: (np.abs(np.abs(X) - .28) < .2) & (np.abs(Y + .02 - .35 * (np.abs(X) - .28)) < .065)); hole(z, lambda X, Y: (np.abs(X) < .05) & (Y < -.2) & (Y > -.78)); [slab([(x - .1, .22 - .1 * x * x), (x + .1, .22 - .1 * x * x), (x * 1.28, .98 - .5 * abs(x))], 'iron', .12, .58 - .5 * x * x, .02) for x in (-.5, -.26, 0, .26, .5)]; box(0, .2, 1.18, .13, 'iron', .18, .5, .04); both(lambda s: [spike(s * (.5 - .08 * i), -.3 - i * .18, s * .3, -.06, .2, .075, 'iron') for i in range(3)])
