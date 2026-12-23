# The skeleton troop of the monster column, sculpted like everything in mobs.py ("-- skeletons" draws all, "-- mob_samurai" one).
# They share bones, never a pose: each has its own stance, outline, weapon and skull. Helpers start with Y.
# Weapons are built standing on their handle, which runs along y through 0, and Yhold closes a hand around it.
# Left and right mean the picture: s is -1 or 1. Shoulders are at y 1.84, hips at 1.0, the head at 2.28.
SKELETONS = set()
YTONE = {'ivory': ('#d0c49c', '#b8a880', 'bone'), 'old': ('#b8a272', '#947e54', 'yellow bone'), 'gray': ('#b4b0a8', '#8e8a84', 'gray bone'), 'moss': ('#a8a880', '#7c8058', 'moss bone'), 'red': ('#c49a80', '#9a6c5a', 'red bone'), 'char': ('#94796a', '#6a5650', 'burnt bone'), 'ice': ('#b8ccd4', '#8aa2ae', 'ice bone'), 'pale': ('#d8d0c0', '#a89e90', 'pale')}
for _k, _v in {'moss bone': ('#b8b88c', '#5c6c3c', 0, .6, 4, .4, 0), 'red bone': ('#d0a488', '#7c3c34', 0, .5, 4, .4, 0), 'burnt bone': ('#a88870', '#4a3430', 0, .6, 4, .5, 0), 'ice bone': ('#cce0e8', '#7898a8', 0, .4, 4, .3, 0)}.items(): SPEC.setdefault(_k, _v)
Y0, Y1, YM = YTONE['ivory']
YWOOD, YGRIP, YSTEEL, YIRON, YGOLD, YBRASS, YHIDE = '#7a5638', '#4a3226', '#a0a2aa', '#7c787e', '#c09a48', '#a07a3c', '#6a4a34'
YS = dict(skin=.2)
def Yskel(name, tone='ivory', **o):
    SKELETONS.add(name); o = {'base': 'dirt', 'wash': .75, 'brush': .6, 'mottle': .3, **o}
    def add(f):
        def g(): global Y0, Y1, YM; Y0, Y1, YM = YTONE[tone]; f()
        return Zmob(name, **o)(g)
    return add

# ---------------------------------------------------------------- bones
def Ybone(P, r=.062, k=.03): Zt(P, r, Y0, k, **YS); [Zb(p, r * 1.7, Y0, .04, **YS) for p in (P[0], P[-1])]
def Yleg(s, knee=(.36, .54, .2), ankle=(.34, .1, .0), toe=(.08, .34), hip=(.2, 1.0, .02), boot=None, greave=None, peg=False):
    h, k, a = [np.array((s * x, y, z)) for x, y, z in (hip, knee, ankle)]; Ybone([h, k], .075)
    if peg: Zt([k, a - (0, .1, 0)], [.085, .042], YWOOD, .02, skin=.4); Zr(k - (0, .06, 0), .1, .03, YIRON, .01, (90, 0, 0), skin=0, wet=.5); return
    Ybone([k - (0, .03, 0), a + (0, .02, 0)], .062); t = a + (s * toe[0], -.03, toe[1])
    if boot: Zt([a + (k - a) * .75, a + (k - a) * .3, a], [.15, .125, .125], boot, .04, skin=.3); Zt([a, (a + t) / 2 + (0, .0, 0), t], [.12, .115, .1], boot, .05, skin=.3); Zr(a + (k - a) * .75, .135, .035, boot, .02, (90, 0, 0), skin=.2); return
    Zt([a - (0, .02, .02), t - (0, 0, .06)], [.08, .06], Y1, .03); [Zt([t + (i * .055, .0, -.08), t + (i * .1, -.03, .13)], [.042, .03], Y0, .015, **YS) for i in (-1, 0, 1)]
    if greave: Zt([k + (0, .06, .05), (k + a) / 2 + (0, 0, .07), a + (0, .1, .06)], [.13, .125, .095], greave, .015, skin=.3, wet=.5); Zb(k + (0, .05, .08), (.13, .11, .1), greave, .015, skin=.2, wet=.6)
def Yhips(): Zb((0, 1.02, 0), (.29, .15, .17), Y1, .06); Zb((0, .97, .15), (.1, .1, .1), Zdark, .03, op='cut', skin=0); [Zb((s * .2, 1.07, .08), (.12, .1, .08), Y0, .04, **YS) for s in (-1, 1)]
def Yspine(): [Zb((0, 1.14 + i * .105, -.02), (.09, .055, .1), Y1, .02) for i in range(8)]
def Yribs(lost=()):      # lost: (side, which) are broken off short
    for i in range(5):
        y, w = 1.86 - i * .125, (.3, .4, .43, .4, .3)[i]
        for s in (-1, 1):
            P = [(s * .04, y + .02, -.16), (s * w, y, -.06), (s * w * .95, y - .07, .18), (s * .07, y - .02 - .02 * i, .3)]; Zt(P[:3] if (s, i) in lost else P, [.038, .038, .022] if (s, i) in lost else .038, Y0, .012, **YS)
    Zt([(0, 1.88, .3), (0, 1.42, .31)], [.06, .04], Y1, .02); Ycollar()
def Ycollar(): [Zt([(0, 1.92, .22), (s * .3, 1.98, .14), (s * .52, 1.92, .0)], .045, Y0, .02, **YS) for s in (-1, 1)]; Zb((0, 2.0, .06), (.1, .12, .1), Y1, .03)
def Yarm(s, elbow, wrist, sh=(.56, 1.82, .02), sleeve=None, cuff=None):      # sleeve: (color, how wide) down to the elbow and beyond
    a, b, c = np.array((s * sh[0], sh[1], sh[2])), np.array(elbow, float), np.array(wrist, float); Ybone([a, b], .062); Ybone([b, c], .056)
    if sleeve: col, w = sleeve; Zt([a, b, b + (c - b) * .72], [w * .85, w, w * 1.15], col, .06, skin=.5); Zb(b + (c - b) * .84, w * .85, Zdark, .03, op='cut', skin=0); Ybone([b + (c - b) * .55, c], .056)
    if cuff: Zt([b + (c - b) * .25, b + (c - b) * .85], [.115, .09], cuff, .015, skin=.3, wet=.4)
def Yhold(p, f, s=1, tilt=0, nod=0, turn=0): Zin(p, lambda: (f and f(), Zbonefist(Y0, -s)), turn, nod, tilt)
YLOW = (.84, .95, .98, 1.03, 0)      # shape of a skull under a helmet: a little flatter, or it comes out at the top
def Yhead(p=(0, 2.28, .18), s=.55, nod=6, turn=0, tilt=0, gape=8, hat=None, jaw=True, mat=None, **flaw):      # flaw: see KFLAW in skulls_more.py
    global Yn
    Yn = globals().get('Yn', 0) + 1; m = mat or YM; F = dict(flaw, name=f'troop {Yn}')
    def put():
        global Know, Kcount
        Know, Kcount = F, 0; Kblank(m, 0, 0, 1, nod=0, gape=gape, bold=True, jaw=jaw)
    Zin(p, lambda: (Zin((0, 0, 0), lambda: Zput(put), s=s), hat and hat()), turn, nod, tilt)

# ---------------------------------------------------------------- clothes and armor
def Yband(y, h, w, d, col, t=.035, at=(0, 0), k=.015, flare=0, **o):      # a hoop around the body, h = half its height
    def fn(x, yy, z): e = 1 - flare * yy; return np.maximum(np.abs(np.hypot(x / w, z / d) - e) * min(w, d) - t, np.abs(yy) - h)
    m = 1.35; Zap(fn, (-w * m, -h, -d * m), (w * m, h, d * m), col, k, M=At(at[0], y, at[1]), **{'skin': .3, **o})
def Yplate(col=YIRON, w=1, wet=.5): Zb((0, 1.62, .03), (.5 * w, .4, .36), col, .03, skin=.4, wet=wet); Zb((0, 1.34, .02), (.37 * w, .28, .29), col, .08, skin=.4, wet=wet); Zt([(0, 1.92, .3), (0, 1.62, .42), (0, 1.2, .33)], .03, col, .06, skin=.2, wet=wet); Yband(1.96, .05, .25, .22, col, .04, (0, .04), wet=wet)
def Ylames(y0, y1, n, w0, w1, d, col, lace=None, wet=.4):      # rows of overlapping bands from the top down
    for i in range(n):
        t = i / max(1, n - 1); y = y0 + (y1 - y0) * t; w = w0 + (w1 - w0) * t; h = abs(y1 - y0) / max(1, n - 1) * .56; Yband(y, h, w, d * w / w0, col, .045, k=.006, flare=.35, wet=wet)
        if lace: [Zt([(w * math.sin(a), y + h * .7, d * w / w0 * math.cos(a) + .05), (w * math.sin(a), y - h * .4, d * w / w0 * math.cos(a) + .06)], .02, lace, .008, 3, skin=0) for a in np.linspace(-1.1, 1.1, 6)]
def Ypad(s, col=YIRON, r=1, y=1.92, spike=0, trim=None):
    Zb((s * .56, y, .0), (.25 * r, .2 * r, .25 * r), col, .02, skin=.4, wet=.4); trim and Zt([(s * (.56 - .22 * r), y - .12, .14), (s * .58, y - .18 * r, .24 * r), (s * (.56 + .22 * r), y - .1, .06)], .032, trim, .01, skin=0, wet=.5)
    [Zt([(s * (.56 + .1 * (i - 1) * r), y + .1, .06), (s * (.62 + .2 * (i - 1) * r), y + .2 * r + .16, .08)], [.05, .006], '#a8a0a0', .015, skin=0, wet=.6) for i in range(spike)]
def Yskirt(col, y=1.1, end=.62, w=.32, folds=7, jag=.25, seed=3, wide=1.15): Zcloth([(y, w, .24), (end, w * wide, .3)], col, jag=jag, folds=folds, seed=seed, skin=.4)
def Ybelt(col=YHIDE, y=1.1, buckle=YBRASS, w=.33, d=.24): Yband(y, .055, w, d, col, .03, wet=.2); buckle and Zr((0, y, d + .05), .07, .025, buckle, .01, skin=0, wet=.6)
def Ycape(col, w=.8, top=1.96, end=.1, z=-.36, seed=2, folds=8, jag=.25): Zcloth([(top, .42, .14), (1.3, w * .8, .18), (end, w, .2)], col, at=(0, 0, z), folds=folds, amp=.16, jag=jag, seed=seed, skin=.5)
def Yhood(col, trim, peak=.5, back=-.3, deep=1.0, lean=0):      # stands around the skull, dark inside
    Zb((0, .03, -.08), (.5, .56, .46), col, .08, skin=.5); Zt([(0, .4, -.1), (lean * .4, .4 + peak * .5, -.2), (lean, .42 + peak, back - .1)], [.28, .15, .03], col, .1, skin=.5)
    Zb((0, -.06, .26), (.385, .47, .5 * deep), '#120c10', .03, op='cut', skin=0); Zt([(-.26, -.5, .2), (-.42, -.06, .22), (-.3, .36, .2), (0, .49, .2), (.3, .36, .2), (.42, -.06, .22), (.26, -.5, .2)], .06, trim, .03, skin=.3)
def Ydome(col, r=1, y=.04, cut=.02, wet=.5, skin=1): Zap(lambda x, yy, z: np.maximum(np.sqrt((x / .45) ** 2 + (yy / .47) ** 2 + (z / .48) ** 2) * .42 - .42 * r, cut - yy), (-.48 * r, cut, -.5 * r), (.48 * r, .5 * r, .5 * r), col, .01, wet=wet, skin=skin, M=At(0, y, -.04))
def Yrim(col, y=.07, r=.45, t=.045): Zr((0, y, -.04), r, t, col, .015, (90, 0, 0), sy=1.04, skin=0, wet=.5)

# ---------------------------------------------------------------- weapons
def Yhaft(a, b, r=.05, col=YWOOD): Zt([(0, a, 0), (0, b, 0)], r, col, .008, skin=.3)
def Yblade(w, y0, y1, tip, col=YSTEEL, groove=True): Zp([(-w, y0), (w, y0), (w * .9, tip), (0, y1), (-w * .9, tip)], lambda x, y: .012 + .045 * np.clip(1 - np.abs(x) / w, 0, 1), col, k=.01, skin=.3, wet=.6); groove and Zt([(0, y0 + .06, .055), (0, tip - .1, .055)], .02, '#50525c', .012, op='paint', skin=0)
def Yguard(w=.25, col=YBRASS, y=.33, up=.04): Zt([(-w, y + up, .02), (0, y, .02), (w, y + up, .02)], [.06, .05, .06], col, .01, skin=0, wet=.6)
def Ygrip(col=YGRIP, lo=-.34, pommel=YBRASS): Zt([(0, lo, 0), (0, .32, 0)], .055, col, .008, skin=0); pommel and Zb((0, lo - .04, 0), .085, pommel, .01, skin=0, wet=.6)
def Yblood(*s, z=.05, col='#64141a'):      # smeared and splashed, never round dots
    for x, y, r in s:
        q = random.Random(int(x * 977 + y * 1303)); lean = q.uniform(-40, 40)
        for i in range(9): a, d = q.uniform(0, 6.28), r * q.uniform(0, 1.5); Zb((x + math.cos(a) * d * .5, y + math.sin(a) * d * 1.4, z), (r * q.uniform(.12, .3), r * q.uniform(.35, .9), .1), col, .035, (0, 0, lean + q.uniform(-25, 25)), op='paint', wet=.6, skin=.3)
def Yaxehead(y, s=1, d=1, col=YSTEEL, back=True):      # d: which way it cuts
    P = [(.03, .16), (.2, .12), (.42, .36), (.56, .14), (.58, -.12), (.46, -.42), (.24, -.16), (.03, -.14)]
    Zp([(d * x * s, y + v * s) for x, v in P], lambda x, yy: np.clip(.065 - .085 * np.abs(x) / (.58 * s), .014, .065), col, k=.01, skin=.35, wet=.6); Zb((0, y, 0), (.085, .17 * s, .085), YIRON, .01, skin=.2, wet=.5)
    back and Zt([(-d * .05, y, 0), (-d * .3 * s, y + .03, 0)], [.06, .008], YIRON, .015, skin=0, wet=.5)
def Yspearhead(y, l=.5, w=.13, col=YSTEEL): Yblade(w, y + .12, y + l, y + .24, col, False); Zt([(0, y - .08, 0), (0, y + .14, 0)], [.065, .045], YIRON, .01, skin=0, wet=.5)

# ================================================================ foot soldiers
@Yskel('bruiser', 'old')
def _():
    Yleg(-1, (.46, .56, .14), (.5, .1, .0), boot='#5e4638'); Yleg(1, (.46, .56, .2), (.52, .1, .06), boot='#5e4638'); Yhips(); Yspine(); Yplate('#807a78', 1.08); Ylames(1.16, .8, 3, .42, .5, .32, '#6c6666'); Ybelt(YHIDE, 1.2, YBRASS, .41, .32)
    Zb((-.22, 1.62, .4), (.13, .1, .08), '#4c4648', .04, op='cut', skin=0)      # somebody hit back
    Ypad(-1, '#807a78', 1.2, 1.94, 3); Ypad(1, '#807a78', 1.05, 1.94, 0, YBRASS)
    def mace():
        Yhaft(-.42, 1.0, .055); Zb((0, -.44, 0), .085, YIRON, .01, skin=0, wet=.6); [Zr((0, y, 0), .06, .025, YBRASS, .01, (90, 0, 0), skin=0, wet=.5) for y in (.3, .74)]; Zb((0, 1.02, 0), (.15, .24, .15), YIRON, .02, skin=.2, wet=.6)
        [Zp([(.08, .78), (.24, .86), (.33, 1.02), (.24, 1.18), (.08, 1.26)], .032, YSTEEL, rot=(0, a, 0), k=.01, skin=.2, wet=.6) for a in range(15, 375, 60)]; Zt([(0, 1.2, 0), (0, 1.42, 0)], [.07, .008], YSTEEL, .015, skin=0, wet=.6); Yblood((.18, 1.0, .14), (-.1, 1.12, .1), z=.2)
    Yarm(1, (.98, 1.42, .1), (.98, 1.44, .52), cuff='#807a78'); Yhold((.98, 1.52, .66), mace, 1, tilt=-6)
    def buckler(): Zb((0, 0, 0), (.42, .42, .1), '#6c6666', .02, skin=.8, wet=.4); Zr((0, 0, .02), .4, .05, YBRASS, .02, skin=.2, wet=.5); Zt([(0, 0, .06), (0, 0, .36)], [.15, .012], YSTEEL, .02, skin=.1, wet=.6); [Zb((.27 * math.cos(a), .27 * math.sin(a), .08), .045, YBRASS, .01, skin=0, wet=.5) for a in np.arange(0, 6.2, 1.047)]
    Yarm(-1, (-.94, 1.36, .1), (-.84, 1.12, .5)); Zin((-.86, 1.08, .68), buckler, turn=-16, nod=-6)
    def hat(): Ydome('#8a8482', 1, .09); Zb((0, .15, -.04), (.64, .06, .58), '#8a8482', .03, skin=.6, wet=.5); Zt([(0, .5, -.3), (0, .54, 0), (0, .44, .28)], .04, '#a09a98', .03, skin=0, wet=.6); Zb((.2, .38, .24), (.1, .07, .08), '#4c4648', .04, op='cut', skin=0)
    Yhead((-.02, 2.26, .2), .56, -3, -12, 4, 12, hat, out='u2 u3', cracks='k', shape=YLOW)

@Yskel('pikeman', 'gray', base='mud')
def _():
    Yleg(-1, (.4, .55, .24), (.46, .1, .14), boot='#54443a'); Yleg(1, (.4, .56, .06), (.52, .1, -.16), boot='#54443a'); Yhips(); Yspine(); c = '#7c7048'
    Zcloth([(1.94, .4, .28), (1.6, .5, .36), (1.2, .4, .32), (.68, .52, .4)], c, folds=13, amp=.06, jag=.12, seed=4, skin=.4); [Yband(y, .02, w, d, '#5c5234', .035, k=.02) for y, w, d in ((1.75, .47, .33), (1.55, .5, .36), (1.35, .45, .34))]; Ybelt(YHIDE, 1.18, YBRASS, .41, .33); Zt([(-.2, 1.9, .3), (0, 1.84, .34), (.2, 1.9, .3)], .06, '#8c3638', .03, skin=.3)
    for s in (-1, 1): Zb((s * .55, 1.86, .02), (.22, .2, .22), c, .06, skin=.5)
    def pike(): Yhaft(-1.05, 1.62, .045); Yspearhead(1.62, .62, .15); [Zt([(s * .04, 1.68, 0), (s * .22, 1.76, 0), (s * .24, 1.92, 0)], [.04, .035, .008], YIRON, .01, skin=0, wet=.5) for s in (-1, 1)]; [Zt([(x, 1.5, .02), (x * 2.4, 1.26 + abs(x), .05), (x * 2, 1.06 + abs(x), .05)], [.04, .05, .01], '#9c3436', .02, skin=.2) for x in (-.05, 0, .05)]
    Yarm(-1, (-.66, 1.3, .36), (-.06, 1.0, .6), sleeve=(c, .13)); Yarm(1, (.98, 1.42, .3), (.62, 1.72, .56), sleeve=(c, .13)); Zin((.12, 1.02, .72), pike, tilt=-25); Yhold((.12, 1.02, .72), None, -1, tilt=-25); Yhold((.46, 1.74, .72), None, 1, tilt=-25)
    def hat(): Ydome(YIRON, .98, .1); Zb((0, .15, -.04), (.6, .06, .54), YIRON, .03, skin=.6, wet=.5); Zr((0, .15, -.04), .58, .03, '#9a969c', .015, (90, 0, 0), sy=.92, skin=0, wet=.6); [Zt([(s * .38, .02, .1), (s * .3, -.4, .2), (0, -.52, .26)], .03, YHIDE, .01, skin=0) for s in (-1, 1)]
    Yhead((-.14, 2.28, .2), .55, -4, -16, 7, 14, hat, mat='pale', out='u4 l2 l3', cracks='k', shape=YLOW)

@Yskel('legionary', 'ivory', base='stone')
def _():
    r, g = '#8c3034', YGOLD
    Yleg(-1, (.34, .56, .26), (.32, .1, .16), greave=YBRASS); Yleg(1, (.38, .56, .06), (.46, .1, -.1), greave=YBRASS); Yhips(); Yspine(); Ylames(1.82, 1.2, 5, .5, .4, .36, '#8a868c'); Yskirt(r, 1.14, .56, .4, 9, .06, 3, 1.2); [Zt([(x, 1.1, .36), (x * 1.12, .68, .44)], .055, YHIDE, .01, flat=.5, skin=.1) for x in np.linspace(-.3, .3, 5)]; [Zb((x * 1.12, .68, .46), .045, YBRASS, .01, skin=0, wet=.6) for x in np.linspace(-.3, .3, 5)]
    for s in (-1, 1): [Zb((s * (.5 + .06 * i), 1.95 - .09 * i, .0), (.24, .13, .26), '#8a868c', .008, skin=.3, wet=.5) for i in range(3)]
    Yarm(-1, (-.86, 1.36, .1), (-.76, 1.08, .4)); Yarm(1, (.92, 1.3, .06), (1.0, 1.18, .52), cuff=YHIDE)
    def shield():
        Zp([(-.5, -.78), (.5, -.78), (.5, .78), (-.5, .78)], .045, r, bow=lambda x, y: -.55 * x * x, k=.02, rnd=.05, skin=.7); E = lambda x: -.55 * x * x + .03
        [Zt([(x, y0, E(x)), (x, y1, E(x))], .035, g, .01, skin=.1, wet=.5) for x, y0, y1 in ((-.48, -.76, .76), (.48, -.76, .76))]; [Zt([(-.48, y, E(.48)), (-.25, y, E(.25)), (0, y, E(0)), (.25, y, E(.25)), (.48, y, E(.48))], .035, g, .01, skin=.1, wet=.5) for y in (-.76, .76)]
        Zb((0, 0, .06), (.17, .19, .13), g, .02, skin=.2, wet=.6); [Zt([(0, s * .2, .07), (-.05, s * .4, .06), (.05, s * .44, .06), (0, s * .64, .06)], [.04, .03, .03, .008], g, .01, skin=0, wet=.5) for s in (-1, 1)]; [Zt([(s * .16, 0, .04), (s * .28, .05, .01), (s * .3, -.05, 0), (s * .42, 0, -.06)], [.04, .03, .03, .008], g, .01, skin=0, wet=.5) for s in (-1, 1)]
        [Zt([(x, y, E(x) + .04), (x + .16, y - .22, E(x + .16) + .04)], .022, '#3c1c1c', .01, op='cut', skin=0) for x, y in ((-.36, .55), (.2, -.24))]
    Zin((-.8, 1.0, .68), shield, turn=-14)
    def gladius(): Ygrip('#c0b088', -.26, '#b8a880'); Zb((0, -.3, 0), .11, '#c0b088', .01, skin=.1); Zb((0, .31, 0), (.17, .06, .1), '#c0b088', .01, skin=.1); Yblade(.13, .34, 1.18, .92)
    Yhold((1.04, 1.24, .68), gladius, 1, tilt=-8)
    def hat():
        Ydome(YBRASS, .98); Yrim(YGOLD, .08); Zb((0, .1, .44), (.34, .04, .14), YGOLD, .02, skin=0, wet=.5)
        [Zp([(s * .24, .02), (s * .44, .02), (s * .42, -.3), (s * .28, -.46), (s * .22, -.3)], .035, YBRASS, (0, 0, .22), k=.015, skin=.2, wet=.5) for s in (-1, 1)]; a = np.linspace(-1.5, 1.5, 13)
        Zp([(.44 * math.sin(t), .46 * math.cos(t)) for t in a] + [(.72 * math.sin(t), .02 + .74 * math.cos(t)) for t in a[::-1]], .07, '#a83438', (0, .02, -.06), k=.015, skin=.2); [Zt([(.5 * math.sin(t), .5 * math.cos(t), .02), (.72 * math.sin(t), .73 * math.cos(t), .02)], .018, '#5c1a20', .015, op='paint', skin=0) for t in np.linspace(-1.4, 1.4, 14)]
    Yhead((.04, 2.26, .18), .54, 0, 10, -3, 7, hat, out='u5', cracks='k', shape=YLOW)

@Yskel('halberdier', 'pale', base='stone')
def _():
    r, g = '#8c3436', '#c09848'
    Yleg(-1, (.36, .56, .16), (.44, .1, .06), boot='#6a4a3a'); Yleg(1, (.34, .56, .18), (.36, .1, .1), boot='#6a4a3a'); Yhips(); Yspine()
    for s in (-1, 1): Zb((s * .28, .84, .06), (.25, .26, .26), r, .04, skin=.4); [Zt([(s * (.28 + .2 * math.sin(a)), 1.04, .06 + .2 * math.cos(a)), (s * (.28 + .27 * math.sin(a)), .84, .06 + .28 * math.cos(a)), (s * (.28 + .16 * math.sin(a)), .64, .06 + .16 * math.cos(a))], .035, g, .01, skin=.2) for a in (-.7, .1, .9)]      # slashed breeches
    Yplate('#8c888e'); Yband(1.14, .06, .38, .3, YGOLD, .035, wet=.5); Zt([(-.4, 1.86, .22), (0, 1.5, .42), (.36, 1.18, .28)], .06, r, .015, flat=.6, skin=.3)
    for s in (-1, 1): Zb((s * .62, 1.78, .0), (.26, .27, .26), r, .04, skin=.4); [Zt([(s * (.5 + .05 * i), 2.02 - .03 * i, .1), (s * (.52 + .14 * i), 1.8, .27 - .04 * i), (s * (.56 + .08 * i), 1.55, .16)], .035, g, .01, skin=.2) for i in (0, 1, 2)]
    Zb((0, 2.0, .1), (.38, .07, .32), '#d0ccc0', .02, skin=.5); [Zb((.35 * math.sin(a), 1.99, .1 + .3 * math.cos(a)), (.06, .07, .06), '#d0ccc0', .02, skin=.2) for a in np.arange(0, 6.2, .42)]      # a ruff
    Yarm(-1, (-1.06, 1.36, .02), (-.56, 1.18, .3)); Zin((-.5, 1.14, .38), lambda: Zbonefist(Y0, 1), tilt=60)
    def halberd(): Yhaft(-1.36, 1.02, .05); Yaxehead(.98, .82, 1, back=False); Zt([(-.04, 1.0, 0), (-.24, 1.02, 0), (-.38, .9, 0)], [.06, .05, .008], YSTEEL, .015, skin=0, wet=.5); Yblade(.075, 1.08, 1.66, 1.34, groove=False)
    Yarm(1, (.98, 1.28, .1), (.86, 1.34, .52)); Yhold((.86, 1.38, .66), halberd, 1)
    def hat(): Ydome('#9a969c', .96); Zb((0, .06, -.04), (.52, .06, .7), '#9a969c', .03, skin=.4, wet=.5); Zt([(0, .02, .5), (0, .1, .62), (0, .24, .76)], [.17, .12, .02], '#9a969c', .03, flat=.6, skin=.2, wet=.5); Zap(lambda x, y, z: np.maximum(np.hypot(y, z) - .62, np.abs(x) - .04), (-.05, 0, -.62), (.05, .62, .62), '#9a969c', .02, wet=.5, skin=.2, M=At(0, .04, -.06)); Zt([(.3, .3, -.2), (.5, .5, -.34), (.68, .4, -.44)], [.05, .1, .02], '#a83c3e', .02, skin=.2)
    Yhead((0, 2.32, .2), .52, -2, -30, 0, 8, hat, out='l3', cracks='m', shape=YLOW)

@Yskel('crossbowman', 'moss', base='moss')
def _():
    Zx((.02, 1.5, -.42), (.74, .98, .06), '#7a5a3c', .015, rnd=.05, skin=.8); [Zt([(x, .56, -.35), (x, 2.44, -.35)], .016, '#3c2a1e', .01, op='cut', skin=0) for x in (-.36, .02, .4)]; [Zx((.02, y, -.36), (.76, .07, .05), YIRON, .01, rnd=.02, skin=.3, wet=.4) for y in (.68, 2.28)]; [Zb((x, y, -.3), .045, '#9a969c', .01, skin=0, wet=.6) for x in (-.56, .6) for y in (.68, 2.28)]      # his cover is on his back
    Yleg(-1, (.36, .56, .2), (.4, .1, .1), boot='#5c4a34'); Yleg(1, (.36, .56, .2), (.38, .1, .02), boot='#5c4a34'); Yhips(); Yspine(); m = '#7c7a80'
    Zcloth([(1.96, .4, .28), (1.55, .48, .34), (1.15, .38, .3), (.64, .48, .36)], '#66703c', folds=9, amp=.07, jag=.12, seed=7, skin=.5); Ybelt(YHIDE, 1.16, YBRASS, .39, .31)
    Zt([(.5, 1.16, .2), (.62, .72, .24)], [.13, .11], YHIDE, .02, skin=.3); [Zt([(.44 + i * .07, 1.2, .2 + .06 * (i % 2)), (.42 + i * .07, 1.42, .2 + .06 * (i % 2))], [.02, .035], '#c8bc9c', .01, 3, skin=0) for i in range(4)]
    for s in (-1, 1): Zb((s * .54, 1.86, .02), (.24, .2, .24), m, .04, skin=.6, wet=.3)
    def bow():
        Zx((0, -.05, 0), (.075, .74, .07), YWOOD, .015, rnd=.03, skin=.5); Zb((0, -.76, -.0), (.12, .16, .08), YWOOD, .04, skin=.4); Zt([(-.62, .36, .02), (-.4, .54, .04), (0, .62, .04), (.4, .54, .04), (.62, .36, .02)], [.04, .06, .075, .06, .04], YSTEEL, .01, skin=.2, wet=.5); [Zt([(s * .62, .36, .03), (0, -.1, .1)], .018, '#d0c8b0', .006, skin=0) for s in (-1, 1)]
        Zt([(0, -.1, .11), (0, .72, .11)], .028, '#c8b890', .008, skin=0); Zt([(0, .68, .11), (0, .92, .11)], [.06, .008], YSTEEL, .01, skin=0, wet=.6); Zr((0, .78, 0), .12, .03, YIRON, .01, skin=0, wet=.5); [Zt([(s * .1, .6, .08), (-s * .1, .72, .08)], .02, YHIDE, .008, skin=0) for s in (-1, 1)]
    Yarm(1, (1.02, 1.3, .1), (.88, 1.18, .54), sleeve=('#66703c', .12)); Zin((.77, 1.66, .72), bow, tilt=-3, s=.95); Yhold((.8, 1.2, .74), None, 1, tilt=-7)
    Yarm(-1, (-.94, 1.36, .14), (-.84, 1.1, .54), sleeve=('#66703c', .12)); Yhold((-.84, 1.08, .7), lambda: (Zt([(0, -.42, 0), (0, .42, 0)], .035, '#c8b890', .008, skin=0), Zt([(0, .4, 0), (0, .66, 0)], [.075, .008], YSTEEL, .01, skin=0, wet=.6), [Zp([(0, -.42), (s * .09, -.46), (s * .09, -.26), (0, -.2)], .016, '#b8483c', k=.006, skin=0) for s in (-1, 1)]), -1, tilt=22)
    def hat():      # a mail coif under a small steel cap
        Zb((0, -.04, -.08), (.47, .54, .45), m, .04, skin=.4, wet=.3); Zb((0, -.08, .26), (.33, .4, .44), Zdark, .02, op='cut', skin=0); [Zr((0, y, -.08), .47 * math.sqrt(max(.05, 1 - ((y + .04) / .54) ** 2)), .02, '#55535a', .012, (90, 0, 0), op='paint', skin=0) for y in np.arange(-.44, .2, .08)]
        Ydome('#98949a', 1.08, .06, .1); Yrim(YIRON, .15, .47, .035)
    Yhead((-.1, 2.24, .18), .53, 1, -8, 5, 9, hat, mat='bone', out='u3', cracks='k', shape=YLOW)

@Yskel('archer', 'old', base='moss')
def _():
    c = '#5c6a40'; Yleg(-1, (.3, .57, .24), (.24, .1, .18), boot='#6a4c34'); Yleg(1, (.4, .56, .04), (.52, .1, -.12), boot='#6a4c34'); Yhips(); Yspine(); Yribs([(1, 3), (-1, 4)]); Yskirt(c, 1.16, .58, .33, 7, .3, 5)
    Zcloth([(1.98, .42, .3), (1.8, .62, .38), (1.6, .56, .36)], c, folds=8, amp=.1, jag=.16, seed=3, skin=.5); Zb((0, 2.02, -.24), (.4, .2, .2), c, .08, skin=.5); Ybelt(YHIDE, 1.14); Zt([(-.44, 1.74, .3), (0, 1.44, .4), (.34, 1.14, .26)], .045, YHIDE, .01, flat=.6, skin=.2)
    Zt([(.62, 1.2, -.4), (.5, 2.1, -.36)], [.15, .17], '#7a5438', .02, skin=.4); Zr((.5, 2.12, -.36), .16, .035, YBRASS, .01, (90, 0, 0), skin=0, wet=.5)
    for i, (x, z) in enumerate(((.38, -.3), (.5, -.42), (.62, -.32), (.5, -.24))): Zt([(x, 2.1, z), (x + .0, 2.5, z)], .02, '#a89068', .008, skin=0); [Zp([(0, 0), (s * .075, .05), (s * .075, .22), (0, .2)], .014, ('#b8483c', '#d0c8b8')[i % 2], (x, 2.36, z), k=.006, skin=0) for s in (-1, 1)]
    def bow():
        L = [(.34, -1.18, 0), (.2, -1.1, 0), (.12, -.8, 0), (-.06, -.4, 0), (-.0, 0, 0), (-.06, .4, 0), (.12, .8, 0), (.2, 1.1, 0), (.34, 1.18, 0)]; Zt(L, [.02, .035, .045, .055, .05, .055, .045, .035, .02], '#8c6038', .01, 5, skin=.3); Zt([(0, -.24, 0), (0, .24, 0)], .062, YHIDE, .008, skin=0); Zt([(.31, -1.15, 0), (.31, 1.15, 0)], .027, '#d8d0b8', .006, skin=0); [Zr((x, y, 0), .05, .02, YGOLD, .008, (90, 0, 0), skin=0, wet=.5) for x, y in ((-.03, .55), (-.03, -.55))]
    Yarm(-1, (-.86, 1.46, .2), (-.94, 1.4, .56), cuff=YHIDE); Yhold((-.98, 1.42, .72), bow, -1, tilt=4)
    Yarm(1, (1.16, 1.5, .0), (.98, 2.1, .16)); Yhold((.92, 2.24, .3), lambda: (Zt([(0, -.3, 0), (0, .5, 0)], .026, '#a89068', .008, skin=0), Zt([(0, -.28, 0), (0, -.5, 0)], [.06, .008], YSTEEL, .01, skin=0, wet=.6), [Zp([(0, .34), (s * .08, .4), (s * .08, .58), (0, .54)], .014, '#d0c8b8', k=.006, skin=0) for s in (-1, 1)]), 1, tilt=-24)
    def arrow(): Zt([(-.62, .34, .1), (-.2, .26, .1)], .024, '#a89068', .008, skin=0); [Zp([(0, 0), (.02, s * .1), (-.17, s * .13), (-.19, 0)], .014, '#b8483c', (-.5, .32, .1), k=.006, skin=0) for s in (-1, 1)]      # an older arrow is still in there
    Yhead((-.04, 2.34, .16), .55, 6, -14, 8, 9, arrow, out='u1 u5 l4', cracks='lc')

@Yskel('bannerman', 'gray', base='stone')
def _():
    c, d, g = '#84343a', '#5c2428', YGOLD
    def man():
        Yleg(-1, (.34, .56, .2), (.4, .1, .12), greave=YIRON); Yleg(1, (.34, .56, .16), (.36, .1, -.02), greave=YIRON); Yhips(); Yspine(); Yribs([(-1, 2)]); Yskirt(d, 1.16, .5, .33, 8, .35, 9); Ybelt(); Ypad(-1, YIRON, 1, 1.92, 0, YBRASS); Ypad(1, YIRON, 1, 1.92, 0, YBRASS); Zt([(-.4, 1.8, .24), (0, 1.52, .4), (.3, 1.16, .26)], .06, c, .012, flat=.6, skin=.3)
        Yarm(-1, (-.84, 1.42, .04), (-.62, 1.24, .46)); P = [(-.06, .0, 0), (.16, -.02, 0), (.34, .06, 0), (.46, .24, .02)]
        Yhold((-.62, 1.24, .62), lambda: (Zt([(0, -.3, 0), (0, .1, 0), (-.04, .34, 0), (-.16, .56, 0), (-.34, .7, 0)], [.03, .06, .09, .13, .17], '#a89068', .02, skin=.3, wet=.2), Zb((-.4, .74, .02), (.12, .13, .14), Zdark, .02, (0, 0, 40), op='cut', skin=0), Zt([(-.06, .4, 0), (-.08, .44, 0)], .14, g, .01, skin=0, wet=.5)), -1)      # his horn
        Yarm(1, (.86, 1.34, .1), (.9, 1.3, .5))
        def hat(): Ydome(YIRON, .97); Yrim(YBRASS); Zt([(0, .05, .46), (0, -.2, .46)], [.05, .035], YBRASS, .015, skin=0, wet=.5); Zt([(0, .44, -.02), (0, .55, -.04), (-.12, .62, -.1), (-.3, .55, -.16), (-.44, .36, -.2)], [.04, .08, .1, .08, .015], c, .02, skin=.3)
        Yhead((0, 2.26, .16), .54, 1, -18, 5, 14, hat, mat='pale', out='u3 l5', cracks='m', shape=YLOW)
    Zin((-.42, 0, 0), man); x0 = .5
    Zt([(x0, .02, .66), (x0, 2.9, .5)], .048, YWOOD, .008, skin=.3); Zt([(.18, 2.68, .52), (1.34, 2.68, .52)], .04, YWOOD, .008, skin=.3); [Zb((x, 2.68, .52), .065, g, .01, skin=0, wet=.6) for x in (.16, 1.36)]; Zin((x0, 2.86, .5), lambda: (Zb((0, 0, 0), .075, g, .01, skin=0, wet=.6), Zp([(0, -.02), (.07, .06), (0, .2), (-.07, .06)], .03, g, k=.01, skin=0, wet=.6)))
    wave = lambda x, y: .05 * np.sin(x * 9 + y * 3) + .03 * np.sin(y * 7)
    Zp([(.58, 2.62), (1.32, 2.62), (1.33, 1.3), (1.24, 1.44), (1.18, 1.08), (1.08, 1.3), (.98, .92), (.9, 1.26), (.8, 1.06), (.72, 1.36), (.62, 1.2)], .03, c, (0, 0, .56), bow=wave, k=.01, rnd=.02, skin=.5)
    [Zt([(x, 2.6, .6 + wave(x, 2.6)), (x, 2.1, .6 + wave(x, 2.1)), (x, 1.5, .6 + wave(x, 1.5))], .028, g, .01, skin=.1) for x in (.65, 1.26)]; [Zb((x, y, .6), (r, r, .16), Zdark, .02, op='cut', skin=0) for x, y, r in ((.8, 1.42, .05), (1.14, 1.58, .06))]
    Zin((.955, 2.06, .62), lambda: (Zb((0, .06, 0), (.21, .2, .06), '#d0c49c', .02, skin=.1), Zb((0, -.14, 0), (.13, .11, .055), '#d0c49c', .03, skin=.1), [Zb((s * .085, .03, .05), (.06, .065, .06), Zdark, .01, op='cut', skin=0) for s in (-1, 1)], [Zt([(s * .2, -.26, 0), (-s * .2, -.42, 0)], .03, '#d0c49c', .01, skin=0) for s in (-1, 1)], [Zt([(x, -.16, .06), (x, -.26, .06)], .012, Zdark, .008, op='paint', skin=0) for x in (-.05, 0, .05)]))
    Yhold((x0, 1.34, .6), None, 1)

# ================================================================ killers
@Yskel('assassin', 'gray', base='ash')
def _():
    c, d, e = '#4e4a68', '#6c6488', '#8c3438'
    def low():      # crouched, everything above the knees comes down
        Zcloth([(1.94, .44, .2), (1.4, .76, .26), (.62, .92, .3)], c, at=(0, 0, -.3), folds=8, amp=.15, jag=.35, seed=8, skin=.5); Yhips(); Yspine(); Yribs(); Zcloth([(1.98, .46, .34), (1.78, .62, .4), (1.56, .58, .4)], c, folds=9, amp=.1, jag=.18, seed=2, skin=.5); Yskirt(c, 1.16, .72, .34, 7, .3, 4); Ybelt(e, 1.14, None); Zt([(.12, 1.12, .28), (.2, .86, .36), (.16, .62, .38)], [.05, .06, .015], e, .02, flat=.5, skin=.2)
        Zt([(-.42, 1.7, .3), (0, 1.4, .38), (.32, 1.16, .26)], .045, YHIDE, .01, skin=.2); [Zp([(-.02, .1), (.02, .1), (.035, -.05), (0, -.16), (-.035, -.05)], .016, YSTEEL, (x, y, .42), (0, 0, -38), k=.008, skin=0, wet=.6) for x, y in ((-.24, 1.56), (-.1, 1.47), (.04, 1.38))]      # throwing knives
        Yhead((0, 2.18, .26), .53, 12, 10, -5, 0, lambda: (Yhood(c, d, .3, -.3), Zcloth([(-.13, .37, .4), (-.34, .36, .4), (-.62, .24, .3)], '#5c5670', at=(0, 0, .04), folds=5, amp=.08, jag=.1, seed=3, skin=.5), Zt([(-.38, -.14, .1), (-.2, -.17, .4), (.02, -.13, .47), (.22, -.18, .39), (.38, -.14, .1)], .03, '#77708c', .02, skin=.3)), out='', cracks='l')
    Zin((0, -.3, .06), low)
    Yleg(-1, (.66, .56, .42), (.62, .1, .1), hip=(.2, .72, .06), boot='#4c4450'); Yleg(1, (.7, .6, .36), (.74, .1, .04), hip=(.2, .72, .06), boot='#4c4450')
    def knife(): Zb((0, -.3, 0), .07, YBRASS, .01, skin=0, wet=.6); Zt([(0, -.28, 0), (0, .3, 0)], .05, YGRIP, .008, skin=0); Yguard(.17, YBRASS, .3, -.05); Zp([(-.08, .33), (.09, .33), (.13, .62), (.06, .92), (-.06, 1.12), (-.03, .8), (-.1, .56)], lambda x, y: .035 - .02 * np.clip(np.abs(x) / .12, 0, 1), '#b0b4bc', k=.008, skin=.2, wet=.7); Yblood((-.0, .96, .1), (.06, .7, .06))
    Yarm(-1, (-1.02, 1.2, .14), (-.96, 1.52, .5), sh=(.54, 1.52, .06), cuff=YHIDE); Yhold((-.96, 1.62, .64), knife, -1, tilt=10); Yarm(1, (1.02, 1.28, .2), (.86, .98, .6), sh=(.54, 1.52, .06), cuff=YHIDE)
    Yhold((.86, .92, .74), lambda: Zin((0, 0, 0), knife, tilt=180), 1, tilt=40)      # the other one is held the wrong way round

@Yskel('samurai', 'ivory', base='stone')
def _():
    k, r, g = '#6a4448', '#b84440', YGOLD
    Yleg(-1, (.46, .56, .2), (.52, .1, .06), greave=k); Yleg(1, (.44, .56, .2), (.5, .1, .04), greave=k); Yhips(); Yspine(); Zcloth([(1.2, .36, .28), (.42, .58, .4)], '#50506c', folds=9, amp=.1, jag=.06, seed=2, skin=.5); Ylames(1.8, 1.22, 5, .47, .4, .35, k, r)
    for x in (-.42, 0, .42): [Zx((x * (1 + .1 * i), 1.02 - .13 * i, .36 + .035 * i - .3 * abs(x)), (.18, .075, .04), k, .008, (-8, x * 60, x * 16), rnd=.02, skin=.3, wet=.4) for i in range(3)]; [Zt([(x + dx, 1.08, .43 - .3 * abs(x)), (x * 1.2 + dx, .72, .51 - .3 * abs(x))], .018, r, .008, skin=0) for dx in (-.09, .09)]
    Zt([(-.36, 1.16, .2), (0, 1.12, .38), (.36, 1.16, .2)], .065, '#c8b888', .015, skin=.2); Zb((0, 1.12, .42), .09, '#c8b888', .02, skin=.2)
    for s in (-1, 1): [Zx((s * (.68 + .03 * i), 1.94 - .125 * i, .08 + .02 * i), (.2, .078, .17), k, .008, (0, s * 20, -s * 14), rnd=.02, skin=.3, wet=.4) for i in range(5)]; [Zt([(s * (.62 + dx), 1.98, .28), (s * (.76 + dx), 1.42, .36)], .02, r, .008, skin=0) for dx in (-.08, .06)]
    Yarm(-1, (-.8, 1.2, .3), (.5, 1.14, .66), sleeve=('#50506c', .115)); Yarm(1, (1.1, 1.36, .22), (.8, 1.5, .54), sleeve=('#50506c', .115))
    def katana():
        Zt([(0, -.46, 0), (0, .34, 0)], .052, '#50506c', .008, skin=0); [Zt([(s * .05, y, .04), (-s * .05, y + .09, .04)], .014, '#d0c8b0', .006, skin=0) for s in (-1, 1) for y in (-.4, .24)]; Zb((0, -.47, 0), (.06, .04, .06), g, .01, skin=0, wet=.6); Zb((0, .34, 0), (.15, .035, .15), g, .01, skin=0, wet=.6)
        C = lambda t: (-.16 * (t * t - t * .1), .36 + 1.22 * t); T = np.linspace(0, 1, 9); Zp([(C(t)[0] + .055, C(t)[1]) for t in T[:-1]] + [(C(1)[0] - .03, C(1)[1] + .05)] + [(C(t)[0] - .055, C(t)[1]) for t in T[::-1]], .024, '#c0c4cc', k=.006, rnd=.01, skin=.1, wet=.8); Zt([(C(t)[0] - .045, C(t)[1], .03) for t in T[::2]], .02, '#767c88', .01, op='paint', skin=0)
    Zin((.72, 1.36, .74), katana, tilt=-9); Yhold((.69, 1.16, .74), None, -1, tilt=-9); Yhold((.755, 1.58, .74), None, 1, tilt=-9)
    def hat():
        Ydome(k, 1.0); [Zt([(0, .5, -.04), (.3 * math.sin(a), .4, -.04 + .32 * math.cos(a)), (.45 * math.sin(a), .1, -.04 + .47 * math.cos(a))], .02, g, .01, skin=0, wet=.5) for a in np.arange(-1.6, 1.7, .53)]; Zb((0, .53, -.04), .07, g, .01, skin=0, wet=.6)
        Zb((0, .09, .42), (.36, .045, .16), k, .02, (14, 0, 0), skin=.2, wet=.5); [Zt([(s * .42, .04 - .13 * i, .16), (s * (.52 + .07 * i), .0 - .13 * i, -.06), (s * (.42 + .07 * i), .02 - .13 * i, -.32)], .06, k, .008, flat=1, skin=.2, wet=.4) for s in (-1, 1) for i in range(3)]; [Zt([(s * .4, .1, .26), (s * .56, .14, .3), (s * .62, .3, .26)], [.05, .055, .03], r, .02, skin=0) for s in (-1, 1)]
        [Zp([(s * .0, .16), (s * .16, .2), (s * .36, .4), (s * .42, .74), (s * .26, .5), (s * .08, .34), (0, .32)], .028, g, (0, 0, .46), (-8, 0, 0), k=.01, skin=0, wet=.7) for s in (-1, 1)]
    Yhead((-.06, 2.26, .2), .53, 1, 12, -4, 9, hat, mat='pale', out='u4', cracks='k', shape=YLOW)

@Yskel('berserker', 'red', base='gore', skin=Zfur)
def _():
    f0, f1 = '#7c6450', '#94785c'
    Yleg(-1, (.54, .58, .34), (.62, .1, .2), greave=None, boot='#6a5040'); Yleg(1, (.5, .56, .02), (.7, .1, -.2), boot='#6a5040'); Yhips(); Yspine(); Yribs([(1, 2), (1, 3)]); Zcloth([(1.16, .35, .28), (.62, .46, .36)], f0, folds=6, amp=.12, jag=.25, seed=5, skin=1); Ybelt(YHIDE, 1.14, YBRASS, .36, .29); Zin((0, 1.12, .36), lambda: Zput(lambda: skull('gray bone', 0, 0, .14)))
    for s in (-1, 1): Zb((s * .52, 1.96, -.02), (.32, .22, .32), f0, .08, skin=1); Zb((s * .3, 1.96, .18), (.2, .13, .14), f1, .07, skin=1)
    Zb((0, 1.9, -.28), (.6, .3, .2), f0, .1, skin=1); Zt([(-.36, 1.86, .28), (0, 1.62, .4), (.34, 1.3, .3)], .04, YHIDE, .01, skin=0)
    def axe(): Yhaft(-.42, .96, .052); Zb((0, -.44, 0), .075, YIRON, .01, skin=0, wet=.5); Yaxehead(.86, .74, 1, '#aaaab0', False); [Zr((0, y, 0), .058, .02, YHIDE, .008, (90, 0, 0), skin=0) for y in (.28, .34, .6)]; Yblood((.34, .94, .12), (.38, .74, .1), (.2, .84, .06))
    Yarm(1, (1.06, 1.7, .04), (.98, 1.9, .42), cuff=YHIDE); Yhold((.94, 1.98, .56), axe, 1, tilt=-4, turn=0); Yarm(-1, (-1.0, 1.4, .1), (-.86, 1.1, .56), cuff=YHIDE); Yhold((-.86, 1.04, .7), lambda: Zin((0, 0, 0), axe, turn=180), -1, tilt=12)
    def hat():
        Ydome('#827c7c', .98, skin=.1); Yrim(YBRASS, .08); [Zr((s * .165, -.01, .4), .14, .035, YBRASS, .012, (0, s * 16, 0), skin=0, wet=.5) for s in (-1, 1)]; Zt([(0, .1, .46), (0, -.16, .48)], [.05, .04], YBRASS, .015, skin=0, wet=.5); Zt([(0, .08, .43), (0, .5, .04), (0, .34, -.36)], .035, YBRASS, .01, skin=0, wet=.5)
        [Zhorn([(s * .38, .22, -.04), (s * .6, .28, .0), (s * .7, .46, .04), (s * .6, .68, .06)], .11, '#b8a47c') for s in (-1, 1)]; [Zr((s * .41, .23, -.04), .1, .03, YBRASS, .01, (0, 90, 0), skin=0, wet=.5) for s in (-1, 1)]
    Yhead((-.1, 2.24, .22), .54, 0, -10, 9, 24, hat, out='u2 u5 l1', cracks='m', shape=YLOW)

@Yskel('executioner', 'pale', base='gore')
def _():
    c, h = '#5c4a4c', '#6c5254'; ap = '#7c5a42'
    Yleg(-1, (.36, .56, .16), (.42, .1, .06), boot='#54423c'); Yleg(1, (.36, .56, .16), (.42, .1, .06), boot='#54423c'); Yhips(); Yspine(); Yribs()
    Zp([(-.27, 1.84), (.27, 1.84), (.36, 1.3), (.42, .5), (.2, .38), (-.1, .46), (-.4, .36), (-.36, 1.3)], .03, ap, (0, 0, .36), bow=lambda x, y: -.7 * x * x + .06 * np.sin(x * 11) * np.clip(1.3 - y, 0, 1), k=.015, skin=.5); [Zt([(s * .24, 1.84, .32), (s * .3, 1.98, .16), (s * .2, 2.04, -.1)], .035, YHIDE, .01, skin=0) for s in (-1, 1)]; Ybelt(YHIDE, 1.2, YIRON, .4, .37)
    Yblood((-.08, 1.52, .2), (.1, .92, .24), (-.18, .66, .14), (.18, 1.26, .12), z=.42)
    [Zt([(x, y, .45), (x, y - l, .47)], [.03, .02], '#70141a', .04, op='paint', wet=.7) for x, y, l in ((-.14, 1.4, .3), (.08, .8, .26), (.2, .84, .34))]
    def axe():      # a heavy one, with a beard down to the hand
        Yhaft(-.5, 2.02, .058); [Zr((0, y, 0), .064, .025, YIRON, .01, (90, 0, 0), skin=0, wet=.5) for y in (-.48, .3, 1.24)]
        Zp([(.02, 1.94), (.2, 1.96), (.52, 2.12), (.66, 1.8), (.66, 1.42), (.5, 1.06), (.24, 1.36), (.02, 1.4)], lambda x, y: np.clip(.07 - .09 * np.abs(x) / .66, .014, .07), '#9a9aa2', k=.01, skin=.5, wet=.6); Zb((0, 1.66, 0), (.1, .32, .1), YIRON, .01, skin=.2, wet=.5); Yblood((.56, 1.9, .12), (.6, 1.6, .13), (.52, 1.3, .1), (.36, 1.74, .07))
    Zin((.52, .98, .7), axe, tilt=0, nod=-6); Yarm(1, (1.0, 1.42, .16), (.6, 1.62, .52)); Yhold((.53, 1.62, .77), None, 1, nod=-6)
    # what is left of the last one
    Yarm(-1, (-.98, 1.36, .02), (-.93, 1.46, .5)); Zchain([(-.94, 1.72, .7), (-.94, .98, .68)], 11, .055); Yhold((-.94, 1.5, .66), None, -1); Zin((-.94, .62, .66), lambda: Zput(lambda: skull('red bone', 0, 0, .34, turn=-20, gape=16, bold=True)), tilt=9); Zr((-.94, .92, .66), .07, .025, YIRON, .008, skin=0, wet=.5)
    def hat():
        Zap(lambda x, y, z: np.maximum(np.abs(np.sqrt((x / .47) ** 2 + (y / .53) ** 2 + (z / .5) ** 2) - 1) * .45 - .04, -.13 - y + .05 * np.sin(x * 13)), (-.5, -.2, -.54), (.5, .57, .56), c, .02, skin=.6, M=At(0, .02, -.02)); Zt([(0, .5, -.04), (.02, .66, -.1), (.12, .74, -.2)], [.22, .1, .02], c, .08, skin=.5)
        [Zb((s * .16, -.01, .46), (.115, .085, .16), Zdark, .015, (0, 0, s * 14), op='cut', skin=0) for s in (-1, 1)]; Zt([(0, .5, .16), (0, .3, .42), (0, .08, .49)], .018, h, .01, skin=0); [Zt([(-.045, y, .47 - .4 * (y - .1) ** 2), (.045, y + .02, .47 - .4 * (y - .1) ** 2)], .014, '#a89c88', .006, skin=0) for y in (.14, .22, .3)]
    Yhead((-.08, 2.24, .18), .56, 6, -8, 5, 12, hat, out='u2 l3', cracks='')

@Yskel('corsair', 'old', base='mud')
def _():
    c, d, g = '#3f5a78', '#547292', YGOLD
    Yleg(-1, (.38, .56, .2), (.36, .1, .12), peg=True); Yleg(1, (.4, .56, .14), (.5, .1, .02), boot='#6a4a3a'); Yhips(); Yspine(); Yribs([(-1, 3)]); Ybelt('#a83c3c', 1.12, None, .34, .25); Zt([(-.2, 1.1, .26), (-.32, .84, .34), (-.28, .6, .34)], [.06, .07, .015], '#a83c3c', .02, flat=.5, skin=.2)
    for s in (-1, 1):      # an open coat, its front edges hang clear of the ribs
        Zt([(s * .34, 2.0, .1), (s * .5, 1.7, .2), (s * .46, 1.2, .22), (s * .6, .74, .24), (s * .66, .42, .2)], [.13, .13, .11, .13, .06], c, .06, skin=.5); Zt([(s * .26, 2.02, .22), (s * .4, 1.66, .34), (s * .36, 1.2, .34), (s * .48, .72, .38), (s * .56, .44, .32)], .032, g, .015, skin=.1, wet=.4); [Zb((s * (.45 + .02 * i), 1.62 - .2 * i, .36 + .01 * i), .035, g, .008, skin=0, wet=.6) for i in range(5)]; Zb((s * .56, 1.88, .0), (.23, .2, .24), c, .05, skin=.5); Zt([(s * .12, 2.04, .2), (s * .3, 2.12, .1), (s * .4, 2.06, -.1)], [.07, .09, .08], d, .03, flat=.6, skin=.3)
    Zcloth([(1.9, .46, .16), (1.1, .52, .18), (.34, .72, .22)], c, at=(0, 0, -.22), folds=8, amp=.12, jag=.25, seed=3, skin=.5)
    Yarm(1, (1.0, 1.36, .1), (.98, 1.36, .52), sleeve=(c, .14))
    def cutlass(): Ygrip(YGRIP, -.28, g); Zt([(.0, .32, .02), (-.2, .26, .04), (-.24, 0, .06), (-.1, -.26, .04), (0, -.3, 0)], [.05, .05, .055, .05, .04], g, .01, skin=0, wet=.6); C = [(-.05, .32), (-.06, .7), (.0, 1.08), (.2, 1.44), (.24, 1.1), (.18, .7), (.1, .32)]; Zp(C, lambda x, y: .036 - .012 * np.sin(x * 12), YSTEEL, k=.01, skin=.4, wet=.6); Zt([(-.01, .42, .035), (-.01, .74, .035), (.05, 1.06, .035)], .02, '#50525c', .012, op='paint', skin=0); Yblood((.16, 1.1, .08))
    Yhold((1.0, 1.42, .68), cutlass, 1, tilt=4)
    Yarm(-1, (-.98, 1.42, .1), (-.94, 1.3, .46), sleeve=(c, .14)); Zt([(-.94, 1.32, .5), (-.94, 1.24, .68)], [.13, .11], YHIDE, .015, skin=.2); Zt([(-.94, 1.22, .72), (-.94, 1.0, .8), (-.84, .84, .82), (-.72, .9, .82), (-.72, 1.02, .82)], [.055, .05, .05, .045, .008], YSTEEL, .01, skin=0, wet=.7)
    def hat():
        Zb((0, .3, -.06), (.46, .3, .44), '#54484c', .04, skin=.4); N = [(-.78, .3), (-.5, .14), (-.2, .08), (.2, .08), (.5, .14), (.78, .3), (.46, .52), (.18, .7), (-.18, .7), (-.46, .52)]; Zp(N, .04, '#5c5054', (0, .06, .42), (-10, 0, 0), bow=lambda x, y: -.55 * x * x, k=.03, skin=.4)
        Zt([(-.76, .37, .1), (-.46, .6, .24), (-.18, .77, .27), (.18, .77, .27), (.46, .6, .24), (.76, .37, .1)], .032, g, .015, skin=0, wet=.5); Zin((0, .44, .44), lambda: Zput(lambda: skull('bone', 0, 0, .15))); Zb((-.155, 0, .42), (.13, .11, .07), '#2c2024', .01, skin=0); [Zt([(-.24, .06, .4), (-.44, .16, .2)], .024, '#2c2024', .008, skin=0), Zt([(-.06, .06, .44), (.2, .24, .4)], .024, '#2c2024', .008, skin=0)]
    Yhead((0, 2.22, .2), .55, -1, 8, -5, 14, hat, mat='bone', out='u4 u5 l2', cracks='m', shape=YLOW)

@Yskel('gladiator', 'red', base='dirt')
def _():
    r = '#8c3a34'; Yleg(-1, (.5, .56, .26), (.54, .1, .16), greave=YBRASS); Yleg(1, (.44, .56, .1), (.62, .1, -.06), greave=YBRASS); Yhips(); Yspine(); Yribs([(1, 4)]); Yskirt(r, 1.12, .54, .34, 6, .25, 7, 1.3); Yband(1.16, .11, .34, .26, YHIDE, .045, wet=.3); [Zb((.36 * math.sin(a), 1.16, .29 * math.cos(a)), .055, YBRASS, .01, skin=0, wet=.6) for a in np.linspace(-1.1, 1.1, 5)]
    # the net thrower's shoulder guard stands up beside his head
    Zp([(-.2, -.24), (.2, -.24), (.26, .2), (.2, .42), (-.2, .42), (-.26, .2)], .04, YBRASS, (-.62, 1.94, .12), (0, -36, 14), bow=lambda x, y: -.9 * x * x, k=.02, skin=.3, wet=.5); Zin((-.64, 2.0, .16), lambda: (Zr((0, 0, .04), .11, .03, YGOLD, .01, skin=0, wet=.6), Zb((0, 0, .04), .06, YGOLD, .01, skin=0, wet=.6)), turn=-36, tilt=14); [Yband(y, .03, .1, .1, YHIDE, .02, at=(-.7 - .1 * i, .06)) for i, y in enumerate((1.66,))]; Zt([(-.5, 1.72, .2), (0, 1.56, .36), (.46, 1.84, .16)], .04, YHIDE, .01, skin=.1)
    def trident():
        Yhaft(-1.12, .92, .045); Zb((0, .92, 0), .075, YBRASS, .01, skin=0, wet=.6); Zt([(-.3, 1.3, 0), (-.27, 1.06, 0), (0, .98, 0), (.27, 1.06, 0), (.3, 1.3, 0)], .045, YSTEEL, .015, skin=.1, wet=.6)
        for x, y in ((-.3, 1.28), (0, 1.0), (.3, 1.28)): Zt([(x, y, 0), (x, 1.52 + (.12 if x == 0 else 0), 0)], .038, YSTEEL, .01, skin=0, wet=.6); Zp([(-.03, 0), (-.1, -.04), (0, .24), (.1, -.04), (.03, 0)], .026, YSTEEL, (x, 1.5 + (.12 if x == 0 else 0), 0), k=.01, skin=0, wet=.6)
    Yarm(1, (1.0, 1.44, .1), (.82, 1.24, .52), cuff=YHIDE); Yhold((.82, 1.28, .68), trident, 1, tilt=-6)
    Yarm(-1, (-.98, 1.4, .14), (-.86, 1.16, .54), cuff=YHIDE); w = '#b0a078'      # and his net, gathered in the other hand
    N = lambda u, v: (-.9 + u * (.09 + .37 * math.sin(math.pi * .72 * v ** .75)), 1.04 - v * .84 + .16 * u * u * v, .7 + .14 * (1 - u * u) * v)      # it bags out
    fold = lambda u: 1 - abs((u + 1) % 4 - 2)      # the strands turn around at the edge, that makes a mesh of diamonds
    for i in range(8): Zt([N(fold(-1 + i / 2 + 1.75 * t), t) for t in np.linspace(0, 1, 15)], .021, w, .008, 1, skin=0)
    Zt([N(u, 1) for u in np.linspace(-1, 1, 9)], .028, w, .008, 2, skin=0)
    [Zb(N(-1 + i / 3, 1.0), .055, YIRON, .01, skin=0, wet=.5) for i in range(7)]; Zt([(-.96, 1.26, .7), (-.86, 1.34, .72), (-.76, 1.24, .7)], [.05, .07, .05], w, .02, skin=.2); Yhold((-.86, 1.12, .7), lambda: Zt([(0, -.2, 0), (0, .16, 0)], .07, w, .02, skin=.2), -1)
    Yhead((.04, 2.3, .16), .57, 5, 14, -7, 11, lambda: (Zt([(-.4, .16, .0), (-.24, .22, .34), (.0, .23, .43), (.24, .22, .34), (.4, .16, .0)], .05, r, .015, flat=.8, skin=.2), Zt([(-.4, .16, -.02), (-.6, .02, -.06), (-.66, -.2, -.04)], [.05, .05, .012], r, .02, flat=.5, skin=.2)), out='u0 u3 l4', cracks='cr', bite=(.38, .68, .2))

@Yskel('crusader', 'ivory', base='stone')
def _():
    w, r, m = '#c4bca8', '#a03036', '#7c7a80'
    Yleg(-1, (.36, .56, .2), (.4, .1, .12), greave=m); Yleg(1, (.38, .56, .1), (.46, .1, -.02), greave=m); Yhips(); Yspine(); Zcloth([(1.96, .42, .3), (1.6, .5, .36), (1.16, .38, .32), (.42, .54, .4)], w, folds=7, amp=.08, jag=.2, seed=6, skin=.5)
    for z, P, q in ((.46, [(-.075, 1.3), (.075, 1.3), (.075, 1.86), (-.075, 1.86)], 0), (.46, [(-.24, 1.56), (.24, 1.56), (.24, 1.7), (-.24, 1.7)], 0)): Zap(lambda x, y, zz, P=P: np.maximum(np.maximum(P[0][0] - x, x - P[1][0]), np.maximum(P[0][1] - y, y - P[2][1])), (P[0][0], P[0][1], .1), (P[2][0], P[2][1], .6), r, .02, op='paint', skin=.4)
    Ybelt(YHIDE, 1.16, YBRASS, .39, .33); Ypad(1, m, 1.05, 1.9); Ypad(-1, m, 1.05, 1.9)
    Yarm(1, (1.02, 1.6, .06), (.98, 1.82, .46), cuff=m); Yhold((.98, 1.9, .6), lambda: (Yhaft(-.42, .42, .052), Zb((0, .44, 0), .075, YIRON, .01, skin=0, wet=.5), Zb((0, -.42, 0), .07, YIRON, .01, skin=0, wet=.5)), 1, tilt=8); q = (1.12, 1.24, .74)
    Zchain([(.92, 2.36, .6), (1.08, 2.42, .66), (1.22, 2.24, .7), (1.22, 1.9, .74), (1.16, 1.5, .74)], 11, .05); Zb(q, .17, YIRON, .02, skin=.4, wet=.5)
    for a, b in [(a, b) for b in (-45, 0, 45) for a in range(0, 360, 60)]: u = np.array((math.cos(math.radians(a + b)) * math.cos(math.radians(b)), math.sin(math.radians(b)), math.sin(math.radians(a + b)) * math.cos(math.radians(b)))); Zt([np.array(q) + u * .13, np.array(q) + u * .27], [.045, .005], '#b8b4b8', .01, skin=0, wet=.6)
    Yarm(-1, (-.86, 1.4, .1), (-.74, 1.2, .42))
    def shield():
        K = [(-.42, .62), (-.2, .74), (.2, .74), (.42, .62), (.44, .2), (.3, -.36), (0, -.86), (-.3, -.36), (-.44, .2)]; Zp(K, .05, w, bow=lambda x, y: -.6 * x * x, k=.02, skin=.7); E = lambda x: -.6 * x * x + .03
        Zp([(-.085, -.62), (.085, -.62), (.085, .66), (-.085, .66)], .07, r, k=.015, skin=.4); Zp([(-.37, .14), (.37, .14), (.37, .3), (-.37, .3)], .07, r, bow=lambda x, y: -.6 * x * x, k=.015, skin=.4); [Zt([(*a, E(a[0])), (*b, E(b[0]))], .035, YIRON, .01, skin=.1, wet=.5) for a, b in zip(K, K[1:] + K[:1])]
        [Zt([(x, y, E(x) + .05), (x + .14, y - .2, E(x + .14) + .05)], .024, '#4c3c38', .012, op='cut', skin=0) for x, y in ((-.34, .56), (.14, -.04))]
    Zin((-.82, 1.06, .7), shield, turn=-12)
    def hat():      # half of his great helm is gone
        Zap(lambda x, y, z: np.maximum(np.maximum(np.hypot(x / .48, z / .52) * .48 - .48, np.abs(y) - .52), (np.abs(x) * .35 + y - .52)), (-.48, -.52, -.52), (.48, .52, .52), '#94909a', .01, wet=.5, skin=.5, M=At(0, -.03, 0)); Zb((0, -.1, 0), (.41, .5, .43), None, .02, op='cut')
        Zx((-.2, .02, .5), (.2, .04, .2), Zdark, .01, op='cut', skin=0); Zt([(-.46, .1, .1), (-.24, .12, .43), (0, .12, .52)], .03, YBRASS, .01, skin=0, wet=.5); Zt([(-.0, .44, .47), (0, -.5, .52)], .035, YBRASS, .01, skin=0, wet=.5); [Zb((x, y, .47), .025, Zdark, .008, op='cut', skin=0) for x in (-.13, -.22, -.31) for y in (-.18, -.28)]
        Zp([(.04, .16), (.12, .26), (.2, .2), (.3, .34), (.6, .3), (.6, -.7), (-.02, -.7), (.05, -.34), (-.02, -.22), (.06, -.06)], .5, None, (0, 0, .5), k=.008, op='cut')
    Yhead((-.04, 2.3, .16), .54, 3, -4, 4, 9, hat, out='u5 l6', cracks='r', shape=YLOW)

@Yskel('headless', 'gray', base='ash')
def _():
    p, e = '#74727e', '#908c98'
    Zcloth([(1.96, .46, .16), (1.2, .74, .2), (.08, .9, .24)], '#5c3a54', at=(0, 0, -.36), folds=9, amp=.16, jag=.3, seed=4, skin=.5)
    for s in (-1, 1): Yleg(s, (.38, .56, .18), (.42, .1, .08), greave=p); Zt([(s * .22, 1.0, .04), (s * .36, .64, .2)], [.17, .15], p, .02, skin=.4, wet=.5); Zt([(s * .42, .12, .1), (s * .48, .08, .42)], [.13, .09], p, .03, skin=.3, wet=.5)
    Yhips(); Yspine(); Yplate(p, 1.12, .6); Ylames(1.16, .78, 3, .4, .5, .32, p, wet=.6); [Ypad(s, p, 1.3, 1.92, 0, YBRASS) for s in (-1, 1)]; [Zt([(s * .64, 2.08, .0), (s * .74, 2.4, -.02), (s * .66, 2.6, -.04)], [.1, .06, .008], e, .03, skin=.1, wet=.6) for s in (-1, 1)]
    Yband(2.1, .16, .29, .26, p, .045, (0, .02), flare=-.7, wet=.6); Yband(2.24, .03, .32, .29, YBRASS, .035, (0, .02), wet=.6); Zb((0, 2.22, .02), (.27, .24, .24), Zdark, .02, op='cut', skin=0); [Zb((0, 2.08 + .11 * i, .02), (.1 - .01 * i, .06, .1), '#c0b8a8', .02, skin=.2) for i in range(4)]; Zb((.03, 2.44, .02), (.13, .075, .12), '#c0b8a8', .03, (0, 0, -14), skin=.2); Zb((.03, 2.51, .05), (.05, .05, .05), '#5c1c20', .02, op='cut', skin=0)      # only the spine still sticks out
    Yarm(-1, (-1.02, 1.3, .1), (-.76, .92, .46), cuff=p); Zt([(-.76, .92, .46), (-.56, .87, .6)], [.075, .1], Y0, .03, skin=.1); Zb((-.42, .87, .66), (.27, .07, .2), Y1, .03, skin=.1)      # the palm under the jaw, the fingers come up in front of the chin
    for i in range(4):
        x, h = -.54 + i * .125, (1.1, 1.16, 1.14, 1.06)[i]; P = [(x, .87, .72), (x, .88, .95), (x, h - .1, 1.03), (x, h, .98)]; Zt(P, [.05, .052, .046, .034], Y0, .008, 3, skin=.1); [Zb(P[j], .06, Y0, .012, skin=.1) for j in (1, 2)]
    P = [(-.66, .9, .62), (-.82, 1.02, .76), (-.84, 1.18, .82), (-.75, 1.3, .86)]; Zt(P, [.058, .056, .05, .036], Y0, .01, 3, skin=.1); [Zb(P[j], .064, Y0, .012, skin=.1) for j in (1, 2)]
    Yhead((-.42, 1.56, .64), .55, -2, -12, 10, 6, None, out='u2 u3 l5', cracks='cr', bite=(-.42, .7, .18))
    def sword(): Ygrip(YGRIP, -.4, YBRASS); Yguard(.3, YBRASS, .33, .1); Yblade(.135, .34, 1.52, 1.24); Yblood((0, 1.3, .1), (.06, 1.06, .07))
    Yarm(1, (.98, 1.42, .1), (1.02, 1.42, .52), cuff=p); Yhold((1.04, 1.48, .66), sword, 1, tilt=0)

# ================================================================ casters and their king
def Yrobe(c, seed=5, w=.78, folds=10, jag=.1, open_=None):
    Zcloth([(1.95, .4, .3), (1.5, .47, .35), (1.0, .5, .4), (.0, w, .55)], c, folds=folds, amp=.13, jag=jag, seed=seed, skin=.5)
    open_ and Zcloth([(1.8, .26, .37), (1.2, .2, .43), (.1, .28, .64)], open_, folds=4, amp=.05, jag=.14, seed=1, skin=.4)
def Ysleeve(s, elbow, wrist, c, w=.19, hang=.4):      # wide, with a torn end hanging off it
    a, b, d = np.array((s * .5, 1.76, .0)), np.array(elbow, float), np.array(wrist, float); e = b + (d - b) * .7; Zt([a, b, e], [w, w * .95, w * 1.2], c, .08, skin=.5); Zb(b + (d - b) * .98, w * .82, Zdark, .03, op='cut', skin=0); Ybone([b + (d - b) * .6, d], .055)
    for i in range(3): x = e[0] + (i - 1) * w * .6; Zt([(x, e[1] - w * .5, e[2]), (x, e[1] - w - hang * .4, e[2] + .02), (x + .03 * (i - 1), e[1] - w - hang * (.7 + .3 * (i % 2)), e[2])], [.1, .075, .01], c, .05, flat=.6, skin=.4)

@Yskel('wizard', 'pale', base='stone', brush=.8)
def _():
    c, d, g = '#4c4c84', '#6464a0', YGOLD
    Yrobe(c, 3, .8, 11, .06, '#7c7090'); [Zt([(s * .28, 1.84, .34), (s * .22, 1.2, .5), (s * .34, .08, .66)], .045, g, .02, skin=0, wet=.5) for s in (-1, 1)]; Ybelt(YHIDE, 1.24, g, .46, .4); Zt([(-.12, 1.2, .46), (-.16, .86, .54), (-.12, .56, .58)], .035, YHIDE, .015, skin=0)
    for x, y, z, k in ((-.44, .92, .42, '#8c3a4c'), (.42, .94, .42, '#3f8060')): Zb((x, y, z + .06), (.09, .11, .09), k, .01, skin=0, wet=1); Zt([(x, y + .08, z + .06), (x, y + .2, z + .05)], .04, '#b09870', .01, skin=0)      # potions on the belt
    Zcloth([(2.0, .34, .28), (1.84, .62, .38), (1.62, .7, .42)], d, folds=9, amp=.09, jag=.1, seed=8, skin=.5)
    Ysleeve(-1, (-.94, 1.4, .1), (-.96, 1.32, .52), c)
    def staff():
        Zt([(.03, -1.32, 0), (-.03, -.6, 0), (.02, .1, 0), (-.02, .8, 0), (.03, 1.02, 0)], [.045, .055, .055, .06, .065], '#6c4c36', .01, skin=.6)
        for a in (0, 2.1, 4.2): Zt([(0, .98, 0), (.2 * math.cos(a), 1.14, .2 * math.sin(a)), (.19 * math.cos(a), 1.36, .19 * math.sin(a)), (.04 * math.cos(a), 1.52, .04 * math.sin(a))], [.06, .05, .04, .012], '#6c4c36', .015, skin=.5)
        Zin((0, 1.28, .02), lambda: Zput(lambda: crystal('amethyst', 0, 0, .13, .24, 0, 0)))
    Yhold((-.98, 1.34, .7), staff, -1)
    Ysleeve(1, (1.02, 1.36, .1), (.9, .98, .56), c, hang=.2)
    def book():      # it stands on his palm, the fingers come up over the cover, the thumb closes around the open edge: a left hand, palm up, has its thumb on the outside
        r = '#8c3a3c'; Zx((0, 0, -.09), (.29, .36, .025), r, .006, rnd=.015, skin=.4); Zx((.01, 0, 0), (.26, .325, .08), '#d0c4a0', .004, rnd=.01, skin=.1); Zx((0, 0, .09), (.29, .36, .025), r, .006, rnd=.015, skin=.4); Zt([(-.28, -.34, 0), (-.28, .34, 0)], .1, r, .01, skin=.4)
        [Zb((x, y, .115), (.06, .06, .025), g, .008, skin=0, wet=.6) for x, y in ((-.22, .3), (.23, .3), (.23, -.3))]; Zr((.01, .13, .115), .115, .026, g, .008, skin=0, wet=.6); Zb((.01, .13, .12), .06, '#8a5cc0', .008, skin=0, wet=1); [Zt([(-.36, y, .04), (-.2, y, .12)], .02, g, .008, skin=0, wet=.5) for y in (.2, .02)]
        Zt([(.1, -.42, -.24), (.04, -.44, -.04)], [.07, .09], Y0, .03, skin=.1); Zb((-.02, -.42, .02), (.25, .06, .15), Y1, .02, skin=.1)      # the palm under it
        for i in range(4):
            x, h = -.24 + i * .125, (-.16, -.08, -.07, -.12)[i]; P = [(x, -.43, .04), (x, -.41, .17), (x, h - .14, .185), (x, h, .15)]; Zt(P, [.05, .052, .046, .034], Y0, .008, 3, skin=.1); [Zb(P[j], .06, Y0, .012, skin=.1) for j in (1, 2)]
        P = [(.22, -.42, .0), (.38, -.36, .05), (.41, -.2, .1), (.29, -.08, .16)]; Zt(P, [.058, .056, .05, .036], Y0, .01, 3, skin=.1); [Zb(P[j], .064, Y0, .012, skin=.1) for j in (1, 2)]
    Zin((.86, 1.28, .8), book, tilt=-7)
    def hat():
        Zb((0, .2, -.06), (.76, .055, .6), c, .03, (-4, 0, -3), skin=.5); Zb((0, .34, -.01), (.43, .18, .43), c, .05, skin=.5); Zt([(0, .34, -.08), (.02, .46, -.08), (.0, .62, -.1), (.14, .76, -.1), (.38, .78, -.06), (.54, .62, -.02)], [.36, .32, .22, .14, .085, .02], c, .05, skin=.5); Zr((0, .27, -.01), .425, .05, g, .02, (90, 0, 0), skin=.1, wet=.4)
        Zp([(.09 * (1 if i % 2 == 0 else .42) * math.sin(i * math.pi / 5), .09 * (1 if i % 2 == 0 else .42) * math.cos(i * math.pi / 5)) for i in range(10)], .03, g, (-.08, .5, .24), (-14, 0, 0), k=.008, rnd=.006, skin=0, wet=.6)
    Yhead((.0, 2.12, .26), .56, 0, 8, 3, 9, hat, out='u3', cracks='k', shape=YLOW)

@Yskel('pyromancer', 'char', base='ash', brush=.8)
def _():
    c, d = '#74342c', '#96503a'
    Yrobe(c, 7, .74, 9, .3, '#54342e'); Ybelt(YHIDE, 1.24, YBRASS, .46, .4); [Zt([(x, .5, .6), (x + .02, .3, .64), (x + .05, .1, .66)], [.06, .04, .01], '#3c2422', .03, op='paint', skin=.3) for x in (-.4, -.1, .24, .46)]
    Zcloth([(2.0, .36, .3), (1.8, .64, .4), (1.54, .7, .42)], d, folds=8, amp=.12, jag=.24, seed=1, skin=.5); [Zt([(s * .3, 1.96, -.12), (s * .52, 2.24, -.22), (s * .5, 2.5, -.26)], [.16, .13, .02], d, .06, flat=.6, skin=.4) for s in (-1, 1)]
    Ysleeve(1, (.96, 1.42, .1), (.96, 1.34, .52), c)
    def staff():      # an iron basket full of lava
        Yhaft(-1.34, .92, .05, '#5c4438'); Zb((0, .92, 0), (.09, .07, .09), YIRON, .01, skin=0, wet=.5); a = np.arange(0, 6.2, 1.047) + .2
        [Zt([(0, .94, 0), (.24 * math.cos(t), 1.04, .24 * math.sin(t)), (.29 * math.cos(t), 1.26, .29 * math.sin(t)), (.32 * math.cos(t), 1.5, .32 * math.sin(t))], [.045, .04, .038, .008], YIRON, .01, skin=.1, wet=.5) for t in a]; Zr((0, 1.24, 0), .29, .03, YIRON, .01, (90, 0, 0), skin=.1, wet=.5)
        Zput(lambda: Vsculpt('pyro lava', lambda: (Vb((0, 1.2, 0), (.235, .2, .235)), Vb((.03, 1.36, .02), (.15, .12, .15)), Vt([(.1, 1.2, .22), (.12, 1.04, .29), (.12, .82, .29)], [.06, .045, .065]), Vt([(-.13, 1.16, .2), (-.14, 1.02, .27), (-.14, .92, .27)], [.05, .035, .05])), 'lava', Vscabs(1.5, .6, .7), .5))
    Yhold((.98, 1.36, .68), staff, 1)
    Ysleeve(-1, (-.94, 1.42, .1), (-.9, 1.3, .52), c); Yhold((-.92, 1.3, .68), None, -1); Zchain([(-.92, 1.1, .7), (-.93, .84, .7)], 5, .05)      # a censer swings from the other hand
    Zin((-.94, .62, .7), lambda: (Zb((0, 0, 0), (.2, .19, .2), YBRASS, .01, skin=.3, wet=.5), Zr((0, .02, 0), .2, .03, YGOLD, .01, (90, 0, 0), skin=0, wet=.6), Zt([(0, .14, 0), (0, .24, 0)], [.1, .03], YBRASS, .01, skin=0, wet=.5), Zb((0, -.2, 0), .05, YGOLD, .01, skin=0, wet=.6), [Zb((x, .075, .18), (.035, .05, .08), '#3c1408', .008, op='cut', skin=0) for x in (-.09, 0, .09)], [Zglow((x, .075, .12), .035, 'eye amber') for x in (-.09, 0, .09)]))
    def fire():      # the top of his head burns
        for i, (x, z, h, l) in enumerate(((-.3, .0, .32, -.08), (-.17, .16, .42, .05), (0, .1, .56, -.06), (.17, .16, .4, .08), (.3, .0, .35, .02), (-.08, .26, .28, .04), (.1, .28, .24, -.05), (.0, -.12, .48, .1))):
            P = [(x, .28 - .6 * x * x, z), (x * 1.15 + l, .36 + h * .45, z), (x * .8 - l * .4, .34 + h, z - .04)]; Zput(lambda P=P, i=i: path(bend(P), .1 if i in (1, 2, 3) else .08, 'flame2' if i in (5, 6, 7) else 'flame', .01))
    Yhead((0, 2.2, .2), .54, 6, -6, -4, 16, fire, out='u2 l4', cracks='lk')

@Yskel('cryomancer', 'ice', base='ash', brush=.8, skin=Zfur)
def _():
    c, d, f = '#56809a', '#7ca4b8', '#b8b8bc'
    Yrobe(c, 9, .76, 12, .04, '#a0b4c0'); [Zt([(s * .28, 1.84, .34), (s * .22, 1.2, .5), (s * .36, .08, .66)], .05, d, .02, skin=0) for s in (-1, 1)]; Ybelt('#8a96a4', 1.24, '#c8d0d8', .46, .4)
    [Zt([(x, 1.18, z), (x * 1.05, 1.0 - h, z + .06)], [.05, .008], '#c0dce8', .02, skin=0, wet=.9) for x, z, h in ((-.36, .3, .12), (-.2, .42, .24), (.0, .46, .1), (.16, .44, .3), (.34, .32, .16))]      # icicles hang from the belt
    for a in np.arange(0, 6.2, .52): Zb((.5 * math.sin(a), 1.92 - .04 * math.cos(a), .02 + .34 * math.cos(a)), (.19, .15, .16), f, .06, skin=1)      # fur
    ice = lambda P: [Zin((x, y, z), lambda r=r, h=h: Zput(lambda: crystal('icy', 0, h * .5, r, h * .62)), tilt=t, nod=n) for x, y, z, r, h, t, n in P]
    ice([(s * x, y, z, r, h, -s * t, n) for s in (-1, 1) for x, y, z, r, h, t, n in ((.62, 1.94, .06, .12, .5, 28, 0), (.8, 1.86, .1, .1, .36, 56, 0), (.48, 2.0, -.1, .1, .52, 10, 0))])
    Ysleeve(1, (.96, 1.38, .1), (.96, 1.24, .52), c)
    def staff(): Zt([(0, -1.24, 0), (.02, -.4, 0), (-.02, .4, 0), (0, 1.0, 0)], [.03, .055, .055, .07], '#90b8cc', .01, skin=.1, wet=.9); ice([(0, .96, .02, .13, .62, 0, 0), (.08, .94, .04, .09, .42, -34, 0), (-.08, .94, .04, .09, .4, 36, 0), (.0, .92, .1, .08, .3, 6, 34)])
    Yhold((.98, 1.26, .7), staff, 1); Ysleeve(-1, (-.94, 1.4, .1), (-.92, 1.12, .54), c)
    Yhold((-.94, 1.06, .7), lambda: (Zin((0, 0, 0), lambda: Zput(lambda: crystal('icy', 0, -.42, .09, .5, 180))), Zt([(0, -.2, 0), (0, .3, 0)], [.08, .07], '#90b8cc', .01, skin=.1, wet=.9)), -1, tilt=-6)
    def crown(): Zr((0, .2, -.03), .4, .045, '#90b8cc', .02, (84, 0, 0), skin=0, wet=.8); ice([(.4 * math.sin(a), .2, -.03 + .4 * math.cos(a), .075, .3 + .2 * (abs(a) < .1) + .1 * (i % 2), -math.degrees(a) * .22, 8 * math.cos(a)) for i, a in enumerate(np.linspace(-1.75, 1.75, 7))]); [Zt([(x, -.44, .3), (x, -.6 - l, .32)], [.04, .006], '#c0dce8', .015, skin=0, wet=.9) for x, l in ((-.14, .1), (-.02, .24), (.12, .14))]
    Yhead((0, 2.28, .22), .54, 5, 10, 3, 0, crown, out='u5', cracks='r')

@Yskel('necromancer', 'moss', base='moss', brush=.85)
def _():
    c, d, w = '#465440', '#647454', '#c8bc94'
    Yrobe(c, 2, .82, 9, .3, '#3c3834'); Zcloth([(2.02, .36, .3), (1.8, .66, .42), (1.5, .74, .46)], d, folds=10, amp=.12, jag=.3, seed=6, skin=.5)
    for s in (-1, 1): [Zt([(s * .06, 1.72 - i * .15, .46), (s * .26, 1.76 - i * .15, .44), (s * .36, 1.64 - i * .15, .36)], [.036, .036, .012], w, .012, skin=.1) for i in range(4)]      # somebody else's ribs over the robe
    Zt([(0, 1.78, .46), (0, 1.16, .5)], .045, w, .015, skin=.1); Ybelt(YHIDE, 1.1, None, .5, .42); [Zin((x, .92, z), lambda t=t: Zput(lambda: skull('oldbone', 0, 0, .15, turn=t))) for x, z, t in ((-.34, .5, -16), (.02, .58, 4), (.36, .5, 20))]
    Ysleeve(-1, (-.94, 1.4, .1), (-.94, 1.32, .52), c)
    def staff():      # a spine, its ribs hold a lantern
        [Zb((.03 * math.sin(i * .7), -1.3 + i * .125, 0), (.075, .05, .075), w, .02, skin=.2) for i in range(20)]; Zt([(0, -1.34, 0), (0, 1.16, 0)], .04, '#94886a', .01, skin=.1); Zt([(0, 1.1, 0), (.02, 1.36, 0), (.2, 1.54, .02), (.44, 1.46, .04), (.5, 1.28, .04)], [.06, .055, .05, .045, .015], w, .02, skin=.2); [Zt([(.04 + .1 * i, 1.4 + .06 * i, .0), (-.06 + .1 * i, 1.6 + .04 * i, .0)], [.035, .006], w, .012, skin=0) for i in range(3)]
        Zchain([(.46, 1.36, .05), (.46, 1.24, .05)], 2, .04); Zin((.46, 1.0, .05), lambda: ([Zr((0, y, 0), .13, .028, YBRASS, .01, (90, 0, 0), skin=0, wet=.5) for y in (-.16, .16)], [Zt([(.13 * math.cos(a), -.16, .13 * math.sin(a)), (.13 * math.cos(a), .16, .13 * math.sin(a))], .022, YBRASS, .008, skin=0, wet=.5) for a in np.arange(.8, 7, 1.57)], Zb((0, .2, 0), (.12, .07, .12), YBRASS, .01, skin=0, wet=.5), Zglow((0, 0, 0), .1, 'eye green')))
    Yhold((-.98, 1.32, .7), staff, -1)
    Ysleeve(1, (.96, 1.36, .12), (.84, 1.14, .56), c); Yhold((.86, 1.12, .72), lambda: (Yhaft(-.2, .24, .05, YGRIP), Zp([(-.045, .24), (.06, .24), (.16, .5), (.06, .7), (.12, .96), (-.04, .74), (.04, .5), (-.05, .36)], .026, '#a0a8a0', k=.008, rnd=.01, skin=.2, wet=.6), Yguard(.13, w, .25), Yblood((.04, .84, .08), (.1, .5, .06))), 1, tilt=-14)      # for the sacrifice
    for x, z, s, t in ((-.62, .62, .17, 20), (1.12, .5, .19, -24)): Zin((x, .1, z), lambda s=s, t=t: Zput(lambda: skull('moss bone', 0, 0, s, turn=t, gape=16)), tilt=t * .7)      # and they get up again
    Yhead((0, 2.16, .24), .53, 10, 6, -4, 10, lambda: Yhood(c, d, .34, -.24, lean=-.1), out='u1 u4', cracks='kr')

@Yskel('king', 'ivory', base='gore', skin=Zfur)
def _():
    t0, t1, r, g = '#6c625e', '#857a72', '#84303a', YGOLD
    # a throne of stone, higher than his head
    Zx((0, 1.42, -.52), (.72, 1.26, .13), t0, .02, rnd=.05, skin=.15); [Zx((s * .74, 1.35, -.46), (.13, 1.35, .16), t1, .015, rnd=.04, skin=.15) for s in (-1, 1)]; [Zt([(s * .74, 2.66, -.46), (s * .74, 2.86, -.46)], [.13, .02], t1, .02, skin=.1) for s in (-1, 1)]; [Zin((s * .74, 2.44, -.24), lambda s=s: Zput(lambda: skull('oldbone', 0, 0, .19, turn=s * 14))) for s in (-1, 1)]
    Zp([(-.6, 2.58), (.6, 2.58), (.3, 2.73), (0, 2.88), (-.3, 2.73)], .11, t1, (0, 0, -.5), k=.02, skin=.15); Zx((0, .42, -.1), (.84, .42, .44), t0, .02, rnd=.05, skin=.15); [(Zx((s * .84, 1.06, -.02), (.14, .1, .46), t1, .015, rnd=.05, skin=.15), Zx((s * .84, .55, .1), (.12, .5, .3), t0, .015, rnd=.04, skin=.15), Zb((s * .84, 1.08, .44), (.16, .14, .1), t1, .02, skin=.1)) for s in (-1, 1)]
    def up():      # he sits, so all of him is lower
        Yhips(); Yspine(); Yribs([(1, 4)]); Zcloth([(1.98, .42, .24), (1.5, .62, .28), (.9, .72, .3)], r, at=(0, 0, -.24), folds=9, amp=.1, jag=.1, seed=3, skin=.1)
        for a in np.linspace(-2.2, 2.2, 13): Zb((.48 * math.sin(a), 1.93 - .08 * math.cos(a), .02 + .3 * math.cos(a)), (.19, .16, .15), '#c8c0b0', .05, skin=1); Zb((.54 * math.sin(a), 1.88 - .06 * math.cos(a), .1 + .36 * math.cos(a)), (.03, .06, .06), '#4c4044', .015, op='paint', skin=0)
        Zb((0, 1.78, .42), (.1, .1, .05), g, .01, skin=0, wet=.6); Zb((0, 1.78, .46), .055, '#b02030', .008, skin=0, wet=1)
        def crown(): Zr((0, .2, -.03), .41, .055, g, .02, (86, 0, 0), skin=0, wet=.6); [(Zp([(-.1, 0), (.1, 0), (.03, .2), (0, .34), (-.03, .2)], .03, g, (.41 * math.sin(a), .22, -.03 + .41 * math.cos(a)), (0, math.degrees(a), 0), k=.015, skin=0, wet=.6), Zb((.42 * math.sin(a), .58, -.03 + .42 * math.cos(a)), .05, g, .01, skin=0, wet=.6)) for a in np.arange(0, 6.2, .785)]; [Zb((.43 * math.sin(a), .2, -.02 + .45 * math.cos(a)), .05, k, .008, skin=0, wet=1) for a, k in ((-.8, '#3c8a5c'), (0, '#b02030'), (.8, '#3c8a5c'))]
        Yhead((0, 2.24, .18), .55, 9, 4, 6, 7, crown, out='u2 u5', cracks='k')
    Zin((0, -.12, .04), up)
    for s in (-1, 1): Zt([(s * .2, .92, .1), (s * .42, .94, .58)], .13, r, .04, skin=.1); Yleg(s, (.44, .9, .62), (.4, .1, .6), (.06, .2), hip=(.2, .92, .1)); Yband(.5, .06, .1, .1, g, .03, at=(s * .42, .61), wet=.5); Zt([(s * .5, 1.7, -.02), (s * .84, 1.36, .02), (s * .96, 1.12, .1), (s * .98, .7, .12)], [.2, .18, .16, .06], r, .06, skin=.1)
    def sword(): Ygrip(YGRIP, -.4, g); Yguard(.34, g, -.36, -.06); Zp([(-.12, -.4), (.12, -.4), (.1, -.96), (0, -1.16), (-.1, -.96)], lambda x, y: .012 + .045 * np.clip(1 - np.abs(x) / .12, 0, 1), YSTEEL, k=.01, skin=.1, wet=.6); Zt([(0, -.46, .055), (0, -.86, .055)], .02, '#50525c', .012, op='paint', skin=0); Zb((0, .34, 0), .1, g, .01, skin=0, wet=.6); Zb((0, .34, .09), .05, '#b02030', .008, skin=0, wet=1)
    Zin((0, 1.08, .88), sword); Yarm(-1, (-.84, 1.2, .2), (-.14, .94, .74), sh=(.52, 1.7, .06)); Yarm(1, (.84, 1.2, .2), (.16, 1.2, .74), sh=(.52, 1.7, .06)); Yhold((0, .9, .9), None, -1); Yhold((0, 1.22, .9), None, 1)
