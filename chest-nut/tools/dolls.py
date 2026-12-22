# 30 dolls, 1 x 2 cells: porcelain, voodoo, straw, rag, wood, wax and worse. Run by render.py last ("-- wear_doll").
# Everything fits in x -.5 to .5, y -1 to 1. Helpers start with Z: every tools/*.py shares one set of names.
CELLS['doll'] = (1, 2)
for _n, _s in {
    'porcelain': ('#f4e8dc', '#ccb4a4', 0, .12, 2, .04, .03), 'old porcelain': ('#d8ccb8', '#8c8070', 0, .2, 4, .15, 0), 'blush': ('#e49488', '#cc7068', 0, .4, 2, 0, .03), 'burlap': ('#b8925c', '#644824', 0, .95, 9, .8, 0), 'dark burlap': ('#6c5844', '#30241c', 0, .95, 9, .8, 0),
    'husk': ('#dcc488', '#8c7038', 0, .85, 5, .4, 0), 'twig': ('#6c5038', '#2c1e16', 0, .9, 5, .7, 0), 'terracotta': ('#b46440', '#643020', 0, .85, 4, .5, 0), 'bandage': ('#d0c09c', '#847050', 0, .95, 6, .5, 0), 'yarn': ('#b03028', '#5c1414', 0, .95, 7, .5, 0),
    'hair black': ('#2c262c', '#100c10', 0, .4, 6, .4, 0), 'hair brown': ('#6c4028', '#2c1810', 0, .45, 6, .4, 0), 'hair blond': ('#dcb060', '#8c6028', 0, .45, 6, .4, 0), 'pink cloth': ('#d090a0', '#7c4454', 0, .9, 4, .3, 0), 'old wax': ('#e0c890', '#a47c44', 0, .3, 3, .2, .04), 'root': ('#a07c54', '#4c3420', 0, .85, 5, .6, 0),
}.items(): SPEC.setdefault(_n, _s)                                          # other files' colors stay as they are
def Zdoll(name):
    def add(f): WEAR['l_doll_' + name] = (32, 64, lambda: sub(Rot(10, 'X') @ Rot(-14, 'Y'), f)); return f
    return add
def Zcross(x, y, s, mat, z, a=0): do(lambda: [rod((-s, -s * e, 0), (s, s * e, 0), s * .34, mat) for e in (-1, 1)], x, y, 1, a, z)
def Zstitch(p, q, n, mat='ink', w=.045, z=0):                              # a seam with little threads over it
    dx, dy = q[0] - p[0], q[1] - p[1]; l = math.hypot(dx, dy); nx, ny = -dy / l * w, dx / l * w; path([(*p, z), (*q, z)], .012, mat)
    for i in range(n): t = (i + .5) / n; x, y = p[0] + dx * t, p[1] + dy * t; rod((x - nx, y - ny, z + .01), (x + nx, y + ny, z + .01), .016, mat)
def Zpin(x, y, z, a, mat, l=.3, up=35): sub(At(x, y, z) @ Rot(a, 'Z') @ Rot(up, 'X'), lambda: (rod((0, 0, 0), (0, l, 0), .02, 'steel'), ball(0, l, .058, mat)))
def Zlegs(m, y=-.35, foot='black', r=.075, x=.13, y1=-.86, sock=None): both(lambda s: (rod((s * x, y, 0), (s * x, y1, .02), r, m), sock and rod((s * x, y1 + .2, .02), (s * x, y1, .02), r * 1.12, sock), foot and ball(s * x, y1 - .03, r * 1.15, foot, .06, (1, .75, 1.5))))
def Zarms(m, hand=None, r=.065, y=.24, to=(.4, -.14), z=.08, w=.2): both(lambda s: (path(bend([(s * w, y, 0), (s * (w + to[0]) * .56, (y + to[1]) * .52 + .03, z * .5), (s * to[0], to[1], z)]), r, m, r * .9), hand and ball(s * to[0], to[1] - .03, r * 1.05, hand, z)))
def Zdress(mat, y0=.32, y1=-.6, r0=.16, r1=.42, trim=None, waist=-.02, squash=.75, folds=9):
    n, seg = 12, 72; v, f = [], []                                        # shoulders, waist, then a skirt that falls in folds
    for i in range(n + 1):
        t = i / n; y = y0 + (y1 - y0) * t; w = (y0 - waist) / (y0 - y1); r = r0 + .03 - .05 * (t / w) if t < w else r0 - .02 + (r1 - r0 + .02) * ((t - w) / (1 - w)) ** .7; k = max(0, (t - w) / (1 - w))
        for j in range(seg): a = 2 * math.pi * j / seg; q = r * (1 + .1 * k * math.sin(a * folds + 1)); v.append((q * math.cos(a), y, q * math.sin(a) * squash))
    f = [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for i in range(n) for j in range(seg)] + [tuple(range(seg))[::-1], tuple(range(n * seg, (n + 1) * seg))]
    mesh(v, f, mat)
    if trim:
        ring_ = lambda y, r, k, rr: path([(r * (1 + .1 * k * math.sin(a * folds + 1)) * math.cos(a), y, r * (1 + .1 * k * math.sin(a * folds + 1)) * math.sin(a) * squash) for a in np.linspace(0, math.pi, 40)], rr, trim)
        ring_(y1 + .02, r1 + .005, 1, .04); ring_(waist, r0 - .005, 0, .035)
def Zhead(m, y=.6, r=.235, eyes='black', cheeks='blush', lips='seal wax', brow=None, e=.05, z=.04):
    ball(0, y, r, m, z, (.94, 1.05, .95)); f = lambda x, v: z + r * .95 * math.sqrt(max(0, 1 - (x / r / .94) ** 2 - (v / r / 1.05) ** 2))
    if eyes: [ball(s * .09, y - .005, e, eyes, f(.09, 0) - .005, (1, 1.15, .5)) for s in (-1, 1)]
    if eyes and eyes not in ('black', 'rune'): [ball(s * .09, y - .005, e * .5, 'black', f(.09, 0) + .015, (1, 1.2, .5)) for s in (-1, 1)]
    if cheeks: [ball(s * .135, y - .085, .042, cheeks, f(.135, -.085) - .012, (1, .8, .4)) for s in (-1, 1)]
    if lips: ball(0, y - .135, .038, lips, f(0, -.135) - .005, (1.2, .7, .5))
    if brow: [rod((s * .045, y + .075, f(.05, .08)), (s * .14, y + .095, f(.14, .09)), .014, brow) for s in (-1, 1)]
def Zhair(m, y=.6, r=.235, curls=5, long=.0, part=True):
    ball(0, y + .03, r * 1.1, m, -.05, (1.05, 1.08, .9)); both(lambda s: ball(s * .1, y + .165, .125, m, .1, (1.15, .62, 1))) if part else ball(0, y + .15, r * .86, m, .08, (1.1, .6, 1))
    for s in (-1, 1):
        for i in range(curls): ball(s * (.225 + .018 * math.sin(i * 2)), y + .06 - i * .082, .062, m, .05, (1, .85, 1))
        if long: path(bend([(s * .2, y + .08, .03), (s * .25, y - .12, .06), (s * .21, y - long, .1)]), .07, m, .03)
def Zbutton(x, y, r, mat, z): disc(r, mat, .04, x, y, z, 20); ring(x, y, r * .85, r * .18, mat, z + .02); [ball(x + a * r * .3, y, r * .17, 'black', z + .03) for a in (-1, 1)]
def Zsack(m, r=.24, y=.58, body=True):                                      # a stuffed cloth body, arms out, sewn from two halves
    ball(0, y, r, m, .02, (1, 1.05, .75), .3)
    if body:
        lathe([(.12, .4), (.2, .3), (.21, .05), (.23, -.2), (.2, -.36), (.08, -.42)], m, 28, squash=.72); both(lambda s: (path([(s * .14, .25, 0), (s * .3, .19, .02), (s * .43, .16, .03)], .092, m, .085), path([(s * .12, -.32, 0), (s * .15, -.6, .02), (s * .17, -.86, .04)], .11, m, .1)))
        rod((-.13, .375, .02), (.13, .375, .02), .035, 'straw')
def Ztuft(x, y, z, n, l, a, mat='straw', spread=50, seed=1): q = random.Random(seed); [sub(At(x, y, z) @ Rot(a + q.uniform(-spread / 2, spread / 2), 'Z') @ Rot(q.uniform(-20, 20), 'X'), lambda: rod((0, 0, 0), (0, l * q.uniform(.7, 1.1), 0), .02, mat, .008)) for _ in range(n)]
def Zbundle(p, q_, n, r, mat='straw', seed=1, ends=.05):                    # stalks lying side by side
    q = random.Random(seed); p, q_ = Vector(p), Vector(q_); d = (q_ - p).normalized(); u = d.cross(Vector((0, 0, 1))).normalized(); w = u.cross(d)
    for i in range(n): a, k = i * 2.4, r * math.sqrt((i + .5) / n); o = u * k * math.cos(a) + w * k * math.sin(a); rod(p + o - d * q.uniform(0, ends), q_ + o * 1.15 + d * q.uniform(0, ends), .026, mat, .02, 8)
def Ztie(x, y, r, mat='yarn', n=3, z=0, a=0): do(lambda: [ring(0, (i - (n - 1) / 2) * .045, r, .026, mat, 0, 84) for i in range(n)], x, y, 1, a, z)

# ------------------------------------------------------------------ porcelain
@Zdoll('porcelain_lady')
def _(): Zlegs('white cloth', foot='black'); Zdress('blue cloth', trim='card white'); Zarms('blue cloth', 'porcelain'); Zhead('porcelain', eyes='sapphire#2', brow='hair brown'); Zhair('hair brown'); ring(0, .37, .13, .035, 'card white', .02, 80); both(lambda s: slab([(0, .85), (s * .15, .93), (s * .15, .77)], 'blue cloth', .06, .15, .02)); ball(0, .85, .045, 'gold', .2); [ball(0, y, .025, 'gold', .13) for y in (.24, .14)]
@Zdoll('cracked_porcelain')
def _():
    Zlegs('old porcelain', foot='blackiron'); Zdress('black cloth', trim='card gray', y1=-.62); Zarms('black cloth', 'old porcelain'); Zhead('old porcelain', eyes='black', cheeks=None, lips='blood ink', e=.058); Zhair('hair black', curls=4, long=.4)
    path([(-.02, .8, .22), (.03, .73, .255), (.0, .67, .275), (.07, .6, .275), (.06, .52, .26), (.12, .46, .21)], .016, 'black'); path([(.07, .6, .275), (.15, .58, .22)], .013, 'black'); path([(-.09, .56, .26), (-.1, .46, .235), (-.085, .42, .2)], .016, 'blood ink'); cutgem('ruby', 0, .3, .055, .12)
@Zdoll('porcelain_bride')
def _():
    ball(0, .55, .36, 'web', -.12, (1.05, 1.1, .5)); lathe([(.3, .5), (.36, .1), (.45, -.5)], 'web', 32, z=-.14, squash=.4); Zdress('white cloth', y1=-.9, r1=.44, trim='card white'); Zarms('white cloth', 'porcelain', to=(.12, -.08), z=.22); Zhead('porcelain', eyes='black', brow='hair blond'); Zhair('hair blond', curls=3)
    [ball(x, .82 - 2.2 * x * x, .042, 'pearl', .17) for x in (-.16, -.08, 0, .08, .16)]; [ball(.07 * math.cos(a), -.05 + .06 * math.sin(a), .055, 'red', .3) for a in (0, 1.6, 3.1, 4.7)]; ball(0, -.05, .05, 'seal wax', .33); [leaf(0, -.08, .03, .2, a, 'herb', .26) for a in (150, 180, 210)]
@Zdoll('harlequin')
def _():
    both(lambda s: rod((s * .12, -.3, 0), (s * .13, -.86, .02), .085, 'seal wax' if s < 0 else 'card black')); both(lambda s: (path([(s * .13, -.9, .02), (s * .15, -.92, .16), (s * .17, -.84, .24)], .06, 'card black' if s < 0 else 'seal wax', .025), ball(s * .17, -.8, .04, 'gold', .26)))
    [relief(lambda X, Y, s=s: np.where(X * s > -.01, .19 * np.sqrt(np.clip(1 - (X / (.2 - .05 * (np.abs(Y) < .06))) ** 2, 0, 1)) - 9 * (np.abs(X) > .19), -9), m, -.25, .25, -.36, .36, 90) for s, m in ((-1, 'card black'), (1, 'seal wax'))]; [Lmotif('diamond', 'gold', x, y, .07, 0, .17) for x, y in ((-.08, .16), (.08, .16), (-.08, -.2), (.08, -.2))]
    both(lambda s: (path(bend([(s * .2, .25, 0), (s * .33, .05, .08), (s * .38, -.12, .1)]), .068, 'seal wax' if s < 0 else 'card black'), ball(s * .39, -.16, .06, 'porcelain', .1))); [slab([(.0, .4), (.13 * math.cos(a) - .05, .28), (.13 * math.cos(a) + .05, .28)], 'gold cloth', .04, .1 + .1 * math.sin(a), .01) for a in np.linspace(0, 3.14, 6)]
    Zhead('porcelain', eyes='black', cheeks=None, e=.045); [slab([(s * .09 - .03, .6), (s * .09, .7), (s * .09 + .03, .6), (s * .09, .47)], 'blood ink', .02, .24, 0) for s in (-1, 1)]; [ball(s * .09, .6, .04, 'black', .27, (1, 1.1, .5)) for s in (-1, 1)]; ball(0, .74, .2, 'card black', .0, (1.12, .6, 1.0)); both(lambda s: (path(bend([(s * .08, .8, .04), (s * .28, .94, .05), (s * .4, .74, .08)]), .1, 'seal wax' if s > 0 else 'card black', .035), ball(s * .41, .69, .052, 'gold', .08)))
@Zdoll('headless_porcelain')
def _():      # it carries its own
    Zlegs('old porcelain', foot='redleather'); Zdress('wine cloth', y0=.52, waist=.12, y1=-.55, trim='gold cloth', r0=.18); ring(0, .54, .085, .035, 'old porcelain', 0, 80); lathe([(.085, .5), (.09, .6)], 'old porcelain', 20); ball(0, .605, .075, 'black', 0, (1, .3, 1)); [rod((.085 * math.cos(a), .59, .085 * math.sin(a)), (.09 * math.cos(a), .59 + h, .09 * math.sin(a)), .03, 'old porcelain', .004) for a, h in ((.4, .12), (1.3, .07), (2.2, .15), (3, .09))]
    both(lambda s: (path(bend([(s * .22, .42, 0), (s * .36, .12, .14), (s * .2, -.12, .26)]), .068, 'wine cloth'), ball(s * .17, -.13, .06, 'old porcelain', .29))); sub(At(0, -.52, .2) @ Rot(12, 'Z'), lambda: (Zhead('old porcelain', eyes='black', lips='blood ink', r=.21), Zhair('hair black', r=.21, curls=3)))
@Zdoll('clockwork_ballerina')
def _():
    rod((-.05, -.35, 0), (0, -.88, 0), .06, 'porcelain'); ball(0, -.9, .065, 'pink cloth', .02, (1, 1.4, 1)); path([(.08, -.35, 0), (.24, -.55, .1), (.05, -.62, .08)], .058, 'porcelain'); lathe([(.13, -.96), (.16, -.99)], 'bronze', 24); lathe([(.1, -.1), (.42, -.24), (.45, -.29), (.08, -.32)], 'pink cloth', 40); [path([((.44 + .03 * (i % 2)) * math.cos(i * .314), -.27 + .03 * (i % 2), (.44 + .03 * (i % 2)) * math.sin(i * .314)) for i in range(21)], .025, 'card pink')]
    lathe([(.1, .36), (.17, .24), (.12, -.04), (.13, -.12)], 'bronze', 24); do(lambda: gear(.1, 8, 'gold', .06), 0, .13, 1, 5, .17); ball(0, .13, .035, 'ruby', .21); both(lambda s: path(bend([(s * .16, .27, 0), (s * .42, .45, .04), (s * .22, .86, .03), (s * .06, .94, .04)]), .042, 'porcelain')); Zhead('porcelain', y=.58, r=.2, eyes='teal#2'); ball(0, .68, .19, 'hair brown', -.02, (1.05, .75, 1)); ball(0, .85, .085, 'hair brown', .0); both(lambda s: rod((s * .2, .1, -.15), (s * .32, .12, -.15), .03, 'gold')); ring(.38, .12, .08, .03, 'gold', -.15)
# ------------------------------------------------------------------ voodoo
@Zdoll('voodoo_doll')
def _(): Zsack('burlap'); Zbutton(-.1, .62, .062, 'card black', .18); Zcross(.1, .62, .055, 'ink', .19); Zstitch((-.11, .47), (.11, .47), 4, z=.175, w=.035); Zstitch((0, .3), (0, -.36), 7, z=.16); do(lambda: slab(heart2(20, .95), 'seal wax', .3), -.1, .16, .1, 8, .15); Zpin(-.1, .17, .16, 25, 'ruby'); Zpin(.12, -.12, .14, -60, 'gold'); Zpin(.12, .78, .06, -28, 'sapphire#2', .22)
@Zdoll('black_voodoo_doll')
def _(): Zsack('black cloth'); [Zcross(s * .1, .61, .058, 'rune', .19) for s in (-1, 1)]; Zstitch((-.12, .47), (.12, .47), 5, 'white ink', .035, .175); Lmotif('pentagram', 'seal wax', 0, .06, .16, 0, .16); [Zpin(x, y, z, a, 'bone', l) for x, y, z, a, l in ((-.14, -.18, .13, 60, .26), (.14, -.24, .13, -50, .28), (0, .8, .04, 5, .16), (.38, .18, .08, -20, .2))]; both(lambda s: Ztuft(s * .45, .16, .03, 7, .13, -90 * s, 'black fur')); Ztuft(0, .78, 0, 12, .16, 0, 'black fur', 130)
@Zdoll('bound_voodoo_doll')
def _():
    Zsack('dark burlap'); q = random.Random(2); [ring(0, y, .235 + .01 * (i % 2), .022, 'yarn', 0, 80 + q.uniform(-9, 9)) for i, y in enumerate(np.linspace(-.28, .28, 9))]; [ring(0, y, .24, .022, 'yarn', .0, 82 + a) for y, a in ((.63, 9), (.6, -10))]; Zstitch((-.1, .46), (.1, .46), 4, z=.175, w=.035); path(bend([(.2, -.2, .16), (.3, -.45, .16), (.24, -.7, .18)]), .022, 'yarn'); ball(0, .1, .08, 'rust', .27); Ztuft(0, .8, 0, 9, .16, 0, 'hair black', 90)
@Zdoll('swamp_witch_doll')
def _():
    Zsack('greenleather'); Zdress('dark burlap', y1=-.55, r1=.36, r0=.2, trim='straw'); both(lambda s: ball(s * .1, .6, .06, 'black', .17)); both(lambda s: ball(s * .1, .6, .034, 'acid', .2)); Zstitch((-.11, .47), (.11, .5), 4, z=.175, w=.035); [path(bend([(s * .16, .72, .05), (s * .25, .5, .08), (s * .2, .25, .12)]), .04, 'moss', .02) for s in (-1, 1)]; [path(bend([(s * .2, .7, .0), (s * .32, .5, .02), (s * .3, .3, .06)]), .035, 'moss', .015) for s in (-1, 1)]
    lathe([(.36, .73), (.35, .76), (.17, .78), (.11, .9), (.02, 1.02)], 'cloth', 28); ring(0, .78, .165, .03, 'purple cloth', 0, 84); skull('bone', 0, .1, .17, .19); Zpin(.3, .19, .08, -30, 'ruby', .2)
# ------------------------------------------------------------------ straw, husk and sticks
@Zdoll('straw_doll')
def _():
    both(lambda s: Zbundle((s * .06, -.15, 0), (s * .19, -.9, .02), 12, .09, seed=3 + s)); Zbundle((-.42, .2, 0), (.42, .2, 0), 11, .075, seed=2); Zbundle((0, -.2, 0), (0, .3, 0), 26, .17, seed=5); Zbundle((0, .28, 0), (0, .46, 0), 14, .1, seed=6); ball(0, .62, .2, 'straw', -.02, (1, 1.05, .8)); [path(bend([(x * .4, .42, .06), (x, .62, .2 * math.sqrt(1 - (x / .25) ** 2)), (x * .4, .83, .04)]), .026, 'straw') for x in np.linspace(-.22, .22, 11)]; Ztuft(0, .82, 0, 14, .17, 0, spread=110)
    Ztie(0, .4, .11); Ztie(0, -.14, .17); both(lambda s: (Ztie(s * .34, .2, .085, n=2, a=90), Ztie(s * .18, -.76, .1, n=2, a=8 * s)))
@Zdoll('scarecrow_doll')
def _():
    rod((0, -.98, -.08), (0, .5, -.08), .045, 'darkwood'); rod((-.47, .22, -.08), (.47, .22, -.08), .045, 'darkwood'); Zdress('brown cloth', y1=-.4, r0=.19, r1=.26, waist=-.05, folds=5); both(lambda s: (rod((s * .12, .24, 0), (s * .38, .21, .02), .09, 'brown cloth', .1), Ztuft(s * .37, .21, .02, 9, .14, -90 * s))); both(lambda s: (rod((s * .1, -.35, 0), (s * .12, -.68, 0), .095, 'gray cloth', .1), Ztuft(s * .12, -.66, 0, 9, .18, 180))); box(.08, -.12, .14, .14, 'redcloth', .04, .19, .0, 8); rod((-.2, -.04, .1), (.2, -.06, .1), .035, 'straw'); ball(0, .56, .22, 'burlap', .02, (1, 1.05, .85), .3); Ztuft(0, .39, .06, 13, .15, 180, spread=170)
    [slab([(s * .04, .58), (s * .16, .66), (s * .14, .55)], 'black', .03, .2, 0) for s in (-1, 1)]; path([(-.12, .47, .17), (-.05, .43, .2), (.05, .43, .2), (.12, .48, .17)], .018, 'black'); [rod((x, .41, .2), (x, .48, .2), .013, 'black') for x in (-.08, 0, .08)]; lathe([(.36, .7), (.34, .73), (.18, .75), (.16, .9), (.05, .97)], 'straw', 28); ring(0, .77, .175, .03, 'redcloth', 0, 84)
@Zdoll('corn_husk_doll')
def _():
    q = random.Random(4); [leaf(0, 0, .1, .92, 180 + a, 'husk', z) for a, z in ((-26, .0), (26, .0), (-15, .06), (15, .06), (0, .1), (-7, .12), (8, .13))]; [leaf(0, .36, .085, .5, 180 + a, 'husk', .12) for a in (-20, 20, 0)]; both(lambda s: (path([(s * .1, .25, .04), (s * .43, .08, .08)], .06, 'husk', .05), Ztie(s * .38, .11, .06, 'herb', 1, .07, 60 * s))); ball(0, .55, .2, 'husk', .02, (.9, 1.1, .85), .2)
    Ztie(0, .36, .12, 'herb', 2); Ztie(0, .02, .16, 'herb', 3); [path(bend([(x, .74, .06), (x * 2.2, .7, .1), (x * 2.6, .42, .06)]), .025, 'hair brown', .01) for x in (-.13, -.11, -.09, .09, .11, .13)]; ball(0, .73, .15, 'hair brown', .02, (1.2, .5, 1), .3)
@Zdoll('twig_doll')
def _():
    f = lambda *p, r=.05: path([(x, y, z) for x, y, z in p], r, 'twig', r * .5)
    f((0, .5, 0), (.02, .1, .02), (-.04, -.2, 0), r=.075); f((0, .5, .03), (-.04, .1, .05), (.06, -.22, .03), r=.06); f((-.04, -.18, 0), (-.2, -.5, .04), (-.16, -.95, 0)); f((.05, -.18, 0), (.17, -.55, .04), (.22, -.96, 0)); f((-.02, .25, .02), (-.28, .3, .05), (-.44, .52, .02)); f((.02, .25, .02), (.26, .16, .05), (.42, -.08, .02)); f((-.28, .3, .05), (-.42, .24, .05), r=.03); f((.42, -.08, .02), (.47, -.2, .02), r=.025); f((.3, .1, .05), (.44, .14, .05), r=.028)
    ring(0, .66, .17, .035, 'twig', .02); ring(.01, .67, .15, .028, 'twig', .06, 12); f((-.12, .8, .02), (-.22, .97, 0), r=.035); f((.1, .82, .02), (.2, .99, 0), r=.035); f((.17, .92, 0), (.29, .93, 0), r=.022); Ztie(0, .44, .09, 'yarn', 3, .02); Ztie(0, -.14, .1, 'yarn', 3, .02); Zcross(0, .22, .1, 'yarn', .11); rod((0, .66, .06), (0, .5, .06), .012, 'yarn'); skull('oldbone', 0, .65, .2, .05)
@Zdoll('wicker_man')
def _():
    ball(0, .1, .16, 'lava', 0, (1, 1.6, .8)); ball(0, .62, .12, 'flame2'); W = lambda y0, y1, r0, r1, x=0, n=5, a=0: do(lambda: (lathe([(r1 * .72, y1 - .02), (r0 * .72, y0 + .02)], 'ember', 14), [ring(0, y0 + (y1 - y0) * i / n, r0 + (r1 - r0) * i / n, .02, 'twig', 0, 82) for i in range(n + 1)], [rod((r0 * math.cos(k), y0, r0 * math.sin(k)), (r1 * math.cos(k), y1, r1 * math.sin(k)), .022, 'twig') for k in np.linspace(0, 6.283, 9)[:-1]]), x, 0, 1, a)
    W(-.3, .38, .17, .23, n=6); W(.46, .8, .17, .13, n=3); both(lambda s: W(-.95, -.32, .1, .1, s * .12, 4)); both(lambda s: do(lambda: W(-.5, 0, .07, .08, 0, 4), s * .27, .34, 1, s * 14)); [ball(s * .065, .64, .042, 'black', .16) for s in (-1, 1)]; [do(lambda: Lflame('flame'), x, y, s, 0, .05) for x, y, s in ((0, .92, .1), (-.24, .42, .08), (.24, .43, .07))]
# ------------------------------------------------------------------ cloth, fur, roots
@Zdoll('rag_doll')
def _():
    Zlegs('white cloth', foot='card black'); both(lambda s: [ring(s * .13, y, .078, .02, 'redcloth', .01, 84) for y in (-.62, -.72, -.82)]); Zdress('green cloth', trim='tan', y1=-.52, r1=.38); box(-.13, -.3, .17, .17, 'gold cloth', .05, .24, .0, 10); Zarms('tan', 'tan', .07); ball(0, .6, .24, 'tan', .02, (1, 1.03, .85), .15); Zbutton(-.1, .62, .058, 'card blue', .21); Zcross(.1, .62, .05, 'ink', .21); Zstitch((-.1, .48), (.1, .48), 4, z=.19, w=.03); slab([(0, .59), (.03, .54), (-.03, .54)], 'seal wax', .03, .22, 0)
    q = random.Random(3); [path(bend([(.17 * math.cos(a), .66 + .17 * math.sin(a), .04), (.27 * math.cos(a), .68 + .24 * math.sin(a), .06), ((.31 + q.uniform(0, .06)) * math.cos(a), .56 + .24 * math.sin(a), .05)]), .034, 'yarn', .028) for a in np.linspace(-.35, 3.5, 17)]; both(lambda s: rod((s * .11, .3, .13), (s * .09, .0, .14), .022, 'tan'))
@Zdoll('one_eyed_bear')
def _():
    both(lambda s: (ball(s * .16, -.62, .16, 'fur', .06, (.85, 1.35, 1), .2), ball(s * .17, -.76, .1, 'tan', .17, (1, 1, .6)), ball(s * .17, .87, .1, 'fur', -.02, (1, 1, .6)), ball(s * .17, .87, .06, 'tan', .04, (1, 1, .5)))); ball(0, -.12, .29, 'fur', 0, (1, 1.25, .8), .2); path([(-.2, .16, 0), (-.36, -.05, .1), (-.34, -.25, .16)], .1, 'fur', .09); ball(.24, .16, .09, 'white cloth', .06, (1, 1, .8), .7); Ztuft(.25, .14, .1, 8, .12, -110, 'white cloth', 90)
    ball(0, .6, .27, 'fur', .02, (1.02, .98, .85), .2); ball(0, .51, .12, 'tan', .2, (1.1, .85, .8)); ball(0, .56, .045, 'black', .3, (1.3, .8, .6)); Zbutton(.12, .66, .055, 'card black', .23); Zcross(-.12, .66, .05, 'ink', .24); path([(0, .52, .305), (0, .47, .3), (-.05, .44, .28)], .012, 'ink'); Zstitch((-.1, .1), (.08, -.38), 6, z=.23); box(.13, -.22, .14, .14, 'redcloth', .05, .2, 0, -12)
@Zdoll('mummy_doll')
def _():
    Zsack('bandage'); q = random.Random(5)
    for y, w in [(y, .24 if y > .4 else .235) for y in np.linspace(-.36, .8, 15)]: a = q.uniform(-10, 10); path([(x, y + x * math.tan(math.radians(a)), .02 + .19 * math.sqrt(max(0, 1 - (x / w / 1.04) ** 2)) - (.03 if y > .7 else 0)) for x in np.linspace(-w * (.62 if y > .72 else .95), w * (.62 if y > .72 else .95), 9)], .021, 'white cloth' if q.random() < .5 else 'bandage')
    [ring(s * .165, y, .11, .022, 'white cloth', .03, 80 + 8 * s) for s in (-1, 1) for y in (-.45, -.55, -.66, -.77)]; [do(lambda: ring(0, 0, .092, .02, 'white cloth', 0, 80), s * x, .18, 1, 90, .02) for s in (-1, 1) for x in (.28, .36)]
    slab([(-.17, .58), (.17, .6), (.17, .67), (-.17, .66)], 'black', .05, .19, .0); [ball(s * .08, .625, .034, 'soul glow', .225) for s in (-1, 1)]; path(bend([(.2, -.1, .1), (.32, -.25, .12), (.28, -.45, .12)]), .03, 'bandage', .02); Lmotif('ankh', 'gold', 0, .12, .16, 0, .24)
@Zdoll('mandrake_doll')
def _():
    r = lambda *p, a=.07, b=.02: path(bend(p), a, 'root', b)
    lathe([(.08, .82), (.19, .7), (.22, .55), (.15, .4), (.21, .2), (.23, -.05), (.14, -.3)], 'root', 28, squash=.8); r((-.1, -.18, 0), (-.2, -.5, .06), (-.12, -.74, 0), (-.26, -.97, .04), a=.12); r((.1, -.18, 0), (.17, -.5, .06), (.26, -.72, 0), (.16, -.97, .04), a=.12); r((-.17, .22, 0), (-.36, .1, .08), (-.4, -.14, .06), (-.46, -.26, .06)); r((.17, .22, 0), (.36, .3, .06), (.44, .48, .04)); [r((x, y, .1), (x * 1.5, y - .1, .12), (x * 1.8, y - .2, .1), a=.022, b=.006) for x, y in ((-.18, 0), (.2, -.08), (-.16, -.42), (.2, -.5))]
    [ball(s * .085, .62, .05, 'black', .16, (1, 1.4, .5)) for s in (-1, 1)]; ball(0, .46, .055, 'black', .13, (1, 1.5, .5)); [path([(-.17 + .02 * i, y, .15 - .02 * i), (0, y - .02, .19), (.17, y, .13)], .012, 'twig') for i, y in enumerate((.28, .08, -.08))]; [leaf(0, .76, .085, .3 + .04 * (i % 2), a, 'herb', .02 + .02 * i) for i, a in enumerate((70, -70, 42, -42, 15, -15))]; [ball(x, .86, .045, 'purple', .16) for x in (-.05, .06)]
@Zdoll('demon_doll')
def _(): Zsack('redcloth'); [slab([(s * .04, .58), (s * .17, .68), (s * .15, .56)], 'black', .03, .18, 0) for s in (-1, 1)]; [ball(s * .11, .605, .03, 'flame2', .2) for s in (-1, 1)]; both(lambda s: path(bend([(s * .13, .74, .02), (s * .27, .84, .04), (s * .22, .99, .06)]), .062, 'bone', .008)); path([(-.13, .5, .16), (0, .455, .19), (.13, .5, .16)], .024, 'black'); [rod((x, .49 - .03 * (abs(x) < .06), .19), (x, .41, .2), .026, 'bone', .004) for x in (-.09, -.03, .03, .09)]; Zstitch((0, .3), (0, -.36), 7, 'gold', z=.16); both(lambda s: [rod((s * .43, .16 + d, .03), (s * .52, .16 + d * 1.6, .05), .028, 'bone', .004) for d in (-.05, 0, .05)]); path(bend([(.12, -.36, -.05), (.4, -.5, 0), (.4, -.25, .02), (.46, -.12, .02)]), .035, 'redcloth', .025); slab([(.46, 0), (.4, -.14), (.5, -.13)], 'seal wax', .05, .02, .01); Zbutton(-.12, .1, .05, 'card black', .15)
@Zdoll('plague_doctor_doll')
def _():
    both(lambda s: ball(s * .12, -.92, .09, 'darkleather', .1, (1, .6, 1.4))); Zdress('black cloth', y0=.42, waist=.1, y1=-.9, r0=.2, r1=.38, folds=6); rod((0, .3, .17), (0, -.86, .33), .018, 'darkleather'); [ball(0, y, .028, 'bronze', z) for y, z in ((.22, .17), (.06, .16), (-.12, .2))]; Zarms('black cloth', 'darkleather', .078, .32, (.36, -.12), .12, .2); lathe([(.24, .32), (.17, .45)], 'darkleather', 26)
    ball(0, .6, .21, 'tan', 0, (.95, 1.05, .9)); path(bend([(0, .56, .15), (-.03, .5, .36), (-.06, .36, .52)]), .1, 'tan', .02); [(ball(s * .1, .64, .062, 'black', .16, (1, 1, .5)), ring(s * .1, .64, .062, .02, 'bronze', .18)) for s in (-1, 1)]; lathe([(.36, .74), (.36, .77), (.19, .78), (.17, .98)], 'black cloth', 28); ring(0, .8, .19, .028, 'darkleather', 0, 84); rod((.4, -.9, .16), (.36, .1, .16), .028, 'darkwood'); ball(.36, .12, .05, 'bone', .16)
# ------------------------------------------------------------------ wood, clay, wax, bone
@Zdoll('marionette')
def _():
    [box(0, .93, .8, .055, 'darkwood', .08, 0, .01), box(0, .93, .08, .06, 'darkwood', .5, 0, .01)]; [rod((x, .92, .04), (a, b, .1), .009, 'paper') for x, a, b in ((-.38, -.38, .16), (.38, .4, .3), (-.2, -.17, -.52), (.2, .19, -.44), (0, 0, .68))]; ball(0, .52, .19, 'tan', .03, (.92, 1.08, .95)); [ball(s * .075, .54, .042, 'black', .185, (1, 1, .5)) for s in (-1, 1)]; rod((0, .51, .2), (0, .5, .31), .035, 'tan', .025); [rod((s * .055, .47, .19), (s * .06, .35, .15), .01, 'black') for s in (-1, 1)]; ball(0, .4, .03, 'seal wax', .17, (1.7, .5, .5)); ball(0, .63, .165, 'hair black', .0, (1.05, .6, 1))
    lathe([(.1, .32), (.17, .24), (.13, .02), (.16, -.1), (.1, -.16)], 'redcloth', 24, squash=.8); [ball(0, y, .025, 'gold', .13) for y in (.2, .1)]; j = lambda *p: [(rod(a, b, .048, 'tan'), ball(*b[:2], .058, 'wood', b[2])) for a, b in zip(p, p[1:])]; both(lambda s: ball(s * .19, .24, .06, 'wood')); j((-.19, .24, 0), (-.33, .02, .04), (-.38, .16, .1)); j((.19, .24, 0), (.34, .08, .04), (.4, .28, .1)); j((-.09, -.16, 0), (-.17, -.5, .1), (-.12, -.84, 0)); j((.09, -.16, 0), (.19, -.45, .12), (.22, -.78, -.02)); [ball(x, y, .075, 'darkleather', .07, (1, .7, 1.5)) for x, y in ((-.12, -.9), (.23, -.84))]
@Zdoll('wooden_soldier')
def _():
    both(lambda s: (rod((s * .1, -.3, 0), (s * .1, -.86, 0), .085, 'white cloth'), rod((s * .1, -.62, 0), (s * .1, -.9, 0), .1, 'card black'), ball(s * .1, -.91, .1, 'card black', .06, (1, .5, 1.3)))); box(0, -.97, .5, .07, 'darkwood', .4, 0, .02); lathe([(.19, .32), (.21, .26), (.17, -.02), (.21, -.34)], 'redcloth', 28, squash=.8); [(rod((-.14, y, .13), (.14, y, .13), .018, 'gold'), ball(0, y, .028, 'gold', .17)) for y in (.22, .12, .02)]; ring(0, -.1, .18, .035, 'leather', 0, 84); both(lambda s: (rod((s * .25, .24, 0), (s * .28, -.2, .04), .072, 'redcloth'), ball(s * .28, -.25, .065, 'tan', .05), ball(s * .25, .3, .085, 'gold', 0, (1.1, .5, 1)))); ball(0, -.09, .05, 'gold', .17)
    lathe([(.17, .4), (.185, .55), (.17, .72)], 'tan', 26); [ball(s * .075, .6, .036, 'black', .165) for s in (-1, 1)]; rod((0, .58, .17), (0, .52, .22), .03, 'tan', .035); box(0, .45, .19, .085, 'black', .06, .16, .01); [box(x, .45, .036, .06, 'bone', .05, .175, .005) for x in (-.066, -.022, .022, .066)]; both(lambda s: path([(s * .02, .515, .19), (s * .09, .505, .18), (s * .14, .54, .14)], .024, 'hair black', .01)); lathe([(.19, .68), (.2, .72), (.18, .98)], 'card black', 28); ring(0, .7, .19, .025, 'gold', 0, 84); cutgem('ruby', 0, .84, .065, .17)
@Zdoll('nesting_doll')
def _():
    p = [(.3, -.94), (.37, -.8), (.41, -.45), (.37, -.1), (.27, .18), (.25, .3), (.3, .5), (.27, .72), (.15, .86), (.02, .9)]; lathe(p, 'seal wax', 40, squash=.9); ring(0, -.16, .385, .02, 'black', 0, 87); ring(0, -.9, .325, .03, 'gold', 0, 87); relief(lambda X, Y: ell(X, Y, 0, 0, .19, .21, .1), 'porcelain', -.25, .25, -.25, .25, 90, z=.2, at=(0, .52)); ring(0, .52, .2, .022, 'gold', .235, sy=1.1); [ball(s * .07, .53, .034, 'black', .295, (1, 1.1, .5)) for s in (-1, 1)]; [ball(s * .11, .45, .034, 'blush', .27, (1, .8, .4)) for s in (-1, 1)]; ball(0, .42, .03, 'seal wax', .29, (1.2, .7, .5)); both(lambda s: ball(s * .07, .67, .08, 'hair black', .235, (1.2, .6, .5)))
    relief(lambda X, Y: ell(X, Y, 0, 0, .25, .23, .05), 'card white', -.3, .3, -.3, .3, 90, z=.33, at=(0, -.5)); do(lambda: Lmotif('rose', 'seal wax', 0, 0, .19), 0, -.46, 1, 0, .39); both(lambda s: leaf(s * .28, -.72, .06, .3, -s * 12, 'gold', .27)); both(lambda s: ball(s * .2, .08, .035, 'gold', .2)); ball(0, .12, .045, 'emerald#2', .26)
@Zdoll('kokeshi')
def _():
    lathe([(.24, -.94), (.27, -.86), (.25, -.3), (.2, .12), (.17, .2)], 'goldwood', 36); [ring(0, y, r, .028, m, 0, 87) for y, r, m in ((-.82, .265, 'seal wax'), (-.72, .263, 'card black'), (.06, .21, 'seal wax'), (.14, .192, 'card black'))]; do(lambda: around(8, lambda: ball(0, .09, .055, 'seal wax', 0, (.7, 1.4, .3))), 0, -.22, 1, 0, .25); ball(0, -.22, .04, 'gold', .27); [leaf(0, -.62, .05, .3, a, 'herb', .245) for a in (28, -28, 0)]; ball(0, .48, .33, 'tan', 0, (1, .98, 1)); ball(0, .56, .325, 'hair black', -.05, (1.03, .92, 1)); both(lambda s: ball(s * .25, .5, .1, 'hair black', .12, (.7, 1.6, .8)))
    ball(0, .69, .15, 'hair black', .24, (1.1, .5, .5)); both(lambda s: path([(s * .19, .49, .275), (s * .12, .52, .31), (s * .06, .49, .325)], .017, 'black')); ball(0, .35, .03, 'seal wax', .305, (1.2, .7, .5)); ball(0, .9, .09, 'hair black', 0, (1, .7, 1)); ring(0, .86, .09, .025, 'seal wax', 0, 84)
@Zdoll('clay_idol')
def _():
    both(lambda s: (lathe([(.13, 0), (.19, -.2), (.14, -.42), (.17, -.56)], 'terracotta', 22, x=s * .17, y=-.38), path([(s * .2, .26, 0), (s * .38, .16, .03), (s * .42, -.02, .05)], .11, 'terracotta', .08))); lathe([(.12, .4), (.27, .28), (.22, .02), (.32, -.22), (.28, -.42)], 'terracotta', 30, squash=.7); ball(0, .62, .28, 'terracotta', 0, (1.1, .85, .7)); both(lambda s: (ball(s * .13, .62, .11, 'terracotta', .15, (1.1, .85, .5)), ball(s * .13, .62, .07, 'black', .185, (1.4, .22, .5)))); ball(0, .47, .04, 'black', .16, (1.3, .8, .5)); [ball(x, .86, .075, 'terracotta', .02) for x in (-.18, 0, .18)]
    do(lambda: swirl(.12, 1.6, 0, 0, .022, 'turq', .018), 0, -.14, 1, 0, .22); [path([(s * .24, .24, .12), (s * .1, .16, .19), (0, .2, .2)], .02, 'turq') for s in (-1, 1)]; [ring(s * .17, y, .175, .02, 'turq', 0, 84) for s in (-1, 1) for y in (-.56, -.64)]; [ball(x, -.33, .025, 'turq', .21) for x in (-.18, -.09, 0, .09, .18)]; path([(.12, .82, .15), (.2, .74, .17), (.18, .66, .19)], .012, 'black')
@Zdoll('wax_doll')
def _():
    lathe([(.36, -.97), (.34, -.88), (.27, -.82), (.25, -.5), (.18, -.05), (.21, .25), (.1, .38)], 'old wax', 32, squash=.85); [path([(r * math.cos(a), y, r * math.sin(a) * .85), (r * 1.12 * math.cos(a), y - l, r * 1.12 * math.sin(a) * .85)], .038, 'old wax', .055) for r, a, y, l in ((.22, .5, -.2, .3), (.24, 1.1, -.42, .28), (.2, 1.9, -.1, .4), (.24, 2.5, -.4, .34), (.2, 1.45, .1, .2))]; both(lambda s: (path(bend([(s * .18, .22, .0), (s * .32, .04, .1), (s * .34, -.16, .12)]), .068, 'old wax', .05), rod((s * .34, -.18, .12), (s * .34, -.32 - .06 * s, .12), .03, 'old wax', .012)))
    ball(0, .56, .22, 'old wax', .02, (.95, 1.05, .9)); [ball(s * .085, .57 - .02 * (s > 0), .05, 'black', .195, (1, 1.3 + .5 * (s > 0), .5)) for s in (-1, 1)]; rod((.085, .5, .2), (.09, .4, .18), .024, 'black', .01); ball(0, .43, .034, 'black', .185, (1.5, .8, .5)); lathe([(.2, .66), (.17, .74), (.09, .79)], 'old wax', 24); [rod((x, .7, z), (x * 1.2, .7 - l, z + .02), .034, 'old wax', .04) for x, z, l in ((-.17, .1, .14), (.18, .08, .2), (-.02, .2, .06))]; rod((0, .78, 0), (.01, .86, 0), .016, 'black'); do(lambda: Lflame('flame'), .01, .9, .1, 0, .02); cutgem('garnet', 0, .1, .07, .18)
@Zdoll('bone_doll')
def _():
    b = lambda p, q, r=.032: (rod(p, q, r, 'bone'), ball(*p[:2], r * 1.5, 'bone', p[2]), ball(*q[:2], r * 1.5, 'bone', q[2])); both(lambda s: (b((s * .1, -.3, 0), (s * .14, -.6, .05)), b((s * .14, -.62, .05), (s * .13, -.9, 0)), ball(s * .14, -.94, .055, 'bone', .06, (1, .6, 1.8)), b((s * .22, .26, 0), (s * .34, .02, .04)), b((s * .34, 0, .04), (s * .3, -.24, .12)), [rod((s * .3, -.25, .12), (s * .3 + d, -.35, .13), .018, 'bone') for d in (-.04, 0, .04)]))
    rod((0, .4, -.02), (0, -.28, -.02), .045, 'oldbone'); [path(bend([(0, y, -.03), (s * w, y - .02, .03), (s * w * .7, y - .07, .13), (s * .03, y - .06, .15)]), .026, 'bone') for s in (-1, 1) for y, w in ((.3, .2), (.2, .21), (.1, .19), (.0, .15))]; ball(0, .14, .07, 'red', .02); relief(lambda X, Y: ell(X, Y, 0, 0, .19, .11, .09), 'bone', -.25, .25, -.2, .2, 80, at=(0, -.27)); path([(-.24, .33, .08), (0, .37, .12), (.24, .33, .08)], .05, 'redcloth'); slab([(.06, .34), (.2, .34), (.24, .04), (.17, .09), (.1, .0)], 'redcloth', .04, .17, .01); skull('bone', 0, .64, .37, .05)
@Zdoll('worry_dolls')
def _():      # three of them, to keep under a pillow
    def one(c1, c2, h, x, y, s, a): do(lambda: ([rod((e * .08, -.35, 0), (e * .08, -.75, 0), .05, 'twig') for e in (-1, 1)], rod((-.27, .2, 0), (.27, .2, 0), .045, 'twig'), [ring(0, yy, .13 + .05 * (yy < -.1) * (-yy), .032, c1 if i % 4 < 2 else c2, 0, 84) for i, yy in enumerate(np.linspace(.28, -.36, 12))], lathe([(.12, .3), (.15, -.38)], c1, 18), ball(0, .5, .18, 'tan'), [ball(e * .065, .5, .03, 'black', .165) for e in (-1, 1)], ball(0, .6, .175, h, -.02, (1.05, .65, 1))), x, y, s, a)
    one('yarn', 'gold cloth', 'hair black', -.2, .36, .72, 9); one('card blue', 'orange cloth', 'hair brown', .2, .2, .72, -8); do(lambda: one('green cloth', 'card pink', 'hair black', 0, 0, .78, 3), -.02, -.4, 1, 0, .2)
@Zdoll('burnt_doll')
def _():
    Zlegs('soot', foot=None); rod((-.13, -.6, .02), (-.13, -.5, .02), .085, 'ember'); Zdress('soot', y1=-.5, r1=.38, folds=7); [ball(.38 * math.cos(a), -.5 + .03 * math.sin(a * 5), .045, 'ember', .28 * math.sin(a)) for a in np.linspace(.1, 3, 12)]; path([(-.34, -.42, .12), (-.2, -.3, .25), (-.22, -.12, .16)], .02, 'lava'); path([(.12, -.45, .29), (.06, -.25, .23), (.12, -.05, .13)], .02, 'lava'); path(bend([(-.2, .24, 0), (-.33, .05, .05), (-.4, -.14, .08)]), .065, 'soot'); path([(.2, .24, 0), (.31, .12, .04)], .065, 'soot'); ball(.32, .11, .055, 'ember', .05)
    Zhead('old porcelain', eyes='black', cheeks=None, lips=None, e=.058); ball(.09, .595, .026, 'rune', .27); relief(lambda X, Y: np.where((X + .35 * Y + .05 * np.sin(Y * 22) > .06) & ((X / .23) ** 2 + (Y / .252) ** 2 < 1),.235 * np.sqrt(np.clip(1 - (X / .23) ** 2 - (Y / .252) ** 2, 0, 1)) + .012, -9), 'soot', -.25, .25, -.27, .27, 110, z=.04, at=(0, .6)); ball(.09, .595, .034, 'rune', .27); path([(.0, .84, .1), (-.02, .74, .22), (.03, .64, .275), (-.01, .52, .27), (.06, .42, .2)], .013, 'lava'); path([(-.1, .47, .2), (.02, .45, .235), (.08, .48, .23)], .015, 'black'); Ztuft(-.05, .78, 0, 12, .15, 20, 'hair black', 120)
