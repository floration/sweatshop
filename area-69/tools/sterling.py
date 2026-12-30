# Chip Sterling, the host. goochie picked "a mix between 1 and 2" of the eight ideas in chips.py: the painted showman dummy
# (teal tux, rosy cheeks, blue eyes, loud smile, jaw slots) and the silver fox (long tanned face, lines, silver temples, wide collar and tie).
#   blender -b -P tools/sterling.py -- [draft] [idle idle2 blink talk love mad] [sparks cheek reset error] [big] [check]      -> obj/raw/sterling_<name>.png, then tools/sterling_sheet.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
if 'check' in sys.argv: import check                     # has to come first, it listens in on the clay
from chips import *
GLITCH = ('sparks', 'cheek', 'reset', 'error')
POSES = dict(talk=('point', (.10, .97, .10)), love=('ok', (.10, .97, .12)), mad=('claw', (.16, .95, .16)), sparks=('claw', (.10, .97, .10)), cheek=('point', (.10, .97, .10)), error=('flat', (.12, .97, .08)))

def sterling(m, B=''):
    sk, sk1, sk2, suit, lap, cream, hair, hair1, silver, silver1 = '#c48454', '#d59565', '#9a5c3a', '#2f7f86', '#5e2038', '#ece0c6', '#54321f', '#7e5232', '#c9ccd0', '#9097a0'
    pose, d = POSES.get(B or m.name, ('open', (.16, .95, .12))); left(suit, sk, cream, pose, d=d, at=(.88, .64 + .05 * m.love, .50)); right(suit, sk, cream)
    torso(suit, .74, .60, .28, (.83, .82, .46)); shirt(cream); lapels(lap, PEAK)
    for s in (-1, 1): Zp([(s * .01, .02), (s * .20, .12), (s * .31, -.14), (s * .10, -.13)], .03, '#f2e8d0', (0, .90, .47), (-8, 0, 0), k=.01, skin=.3)
    Zp([(-.05, 0), (.05, 0), (.13, -.55), (.12, -1), (-.12, -1), (-.13, -.55)], .035, '#c2702c', (0, .80, .545), (3, 0, 0), k=.01, skin=.3); Zp([(-.085, .06), (.085, .06), (.055, -.09), (-.055, -.09)], .05, '#cf7e36', (0, .84, .55), k=.01, skin=.3)
    def stripes(): [Zt([(-.16, .66 - i * .13 - .06, z), (.16, .66 - i * .13 + .06, z)], .024, ('#efd9a0', '#6e2238')[i % 2], .004, 1, op='paint', skin=0) for i in range(6) for z in (.54, .575, .61)]
    only('#c2702c', stripes); bellows(6, r=.145)
    jaw = -.025 - .085 * m.open - dict(sparks=.035, cheek=.035, reset=.08).get(B, 0)
    def head():
        Zb((0, .15, -.045), (.395, .495, .435), sk, .08, skin=.35); Zb((0, -.12, .07), (.335, .33, .335), sk, .09, skin=.35)
        Zb((0, -.315 + jaw * .8, .145), (.275, .215, .25), sk, .06, skin=.3); Zb((0, -.44 + jaw, .27), (.165, .105, .115), sk, .08, skin=.3); Zb((0, -.45 + jaw, .395), (.012, .04, .03), None, .02, op='cut')
        slots([(x * .97, y - .03, w) for x, y, w in (SLOT[:3] if B == 'reset' else SLOT)], jaw)
        for s in (-1, 1):
            Zb((s * .41, .07, -.02), (.06, .135, .09), sk1, .03, (0, 0, -s * 8), skin=.3); Zb((s * .447, .07, .03), (.03, .072, .05), sk2, .02, op='cut', skin=0)
            Zb((s * .225, -.015, .295), (.115, .080, .09), sk1, .06, skin=.3); Zb((s * .245, -.015, .37), (.075, .058, .06), '#c9603f', .05, op='paint', skin=.2)
            Zt([land((s * x, y, 0), (0, 0, 1)) for x, y in ((.088, -.01), (.165, -.075), (.212, -.14))], .008, sk2, .022, 4, op='cut', skin=.2)
            [Zt([land((s * .300, .14 + dy * .3, 0), (s * .5, 0, 1)), land((s * .350, .14 + dy, 0), (s * .7, 0, 1))], .007, sk2, .008, 2, op='cut', skin=0) for dy in (-.05, 0, .05)]
        Zt([land((x, .395 + .008 * math.sin(x * 20), 0), (0, 0, 1)) for x in np.linspace(-.15, .15, 7)], .008, sk2, .014, 3, op='cut', skin=0)
        # the smile that never quite switches off
        c = .062 + .012 * m.love - .085 * m.mad; g = .034 + .058 * m.open + dict(sparks=.012, cheek=.012, reset=.02, error=.012).get(B, 0)
        mouth([(-.185, -.180 + c, .33), (-.10, -.215, .405), (0, -.228, .428), (.10, -.215, .405), (.185, -.180 + c, .33)], g, '#a04a3c', 9, m.open > .2 or bool(B), .033)
        Zt([(0, .21, .35), (0, .09, .455), (0, -.005, .51)], [.042, .052, .060], sk1, .035, skin=.3); [Zb((s * .052, -.013, .46), (.038, .034, .04), sk1, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            q = Mood(m.name); q.lx, q.ly = m.lx, m.ly; q.up = max(m.up, .30) if m.up > -.9 else m.up; o = {}
            if B in ('sparks', 'cheek'): q.up, q.low, q.lx, q.ly = (.72, .06)[(s > 0) == (B == 'sparks')], -.82, (-.36, .38)[s > 0], (.30, -.24)[s > 0]
            if B == 'reset': q.up, q.low, q.lx, q.ly = (-.10, .30)[s > 0], -.55, 0, -.42
            if B == 'error': q.up, q.low, q.lx, q.ly, q.slant = .66, -.72, 0, 0, 0
            Zeye((s * .172, .145, .322), .110, '#4a8cb8', sk2, q, s, white='#f4efe0', pupil=(.30, .30), ir=.60, fat=1.17, skin=.2)
            if B == 'error': W.eye = True; Zb((s * .172, .145, .432), (.066, .066, .07), '#ff3a22', .012, op='paint', skin=0, wet=2.0); Zb((s * .172, .145, .432), (.026, .026, .08), '#fff0c0', .012, op='paint', skin=0, wet=2.6); W.eye = False
            h = .292 + .07 * (B in ('sparks', 'cheek') and s < 0) + .03 * m.love + .05 * (B == 'error'); e = .06 * m.mad; Zt([(s * .068, h + .025 - e, .412), (s * .185, h + .063, .40), (s * .30, h - .005 + e, .29)], [.030, .038, .016], hair, .012, 4, skin=.4)
        # brown wave on top, silver at the temples, and one silver lock he calls distinguished
        for i in range(15):
            a = (i - 7) / 7; x = a * .345; h = silver if i in (0, 14, 9) else silver1 if i in (1, 13) else hair1 if i in (4, 11) else hair
            tuft([(x * .92 + .03, .405 - .05 * a * a, .335 - .16 * a * a), (x * .98 + .065, .60 - .09 * a * a, .30 - .16 * a * a), (x + .045, .68 - .12 * a * a, .02), (x * .9, .47, -.34)], [.043, .074, .082, .08], h, .012)
        for s in (-1, 1): tuft([(s * .385, .37, .13), (s * .415, .21, .08), (s * .395, .06, .12)], [.075, .056, .024], silver, .02); tuft([(s * .40, .33, .02), (s * .43, .22, .0)], [.07, .05], silver1, .02)
        if B == 'sparks':                               # a panel of the forehead has come open
            Zx((.25, .33, .33), (.085, .06, .10), NOIR, .008, (0, 34, 0), rnd=.01, op='cut', skin=0); Zp([(-.085, -.06), (.085, -.06), (.085, .06), (-.085, .06)], .013, sk1, (.40, .42, .38), (0, 78, 6), k=.004, rnd=.006, skin=.2)
            for i, h in enumerate(('#c83232', '#e0b030', '#3a7ac0', '#4aa050')): Zt([(.20 + i * .028, .33, .26), (.235 + i * .036, .37 + .03 * (i % 2), .44), (.28 + i * .04, .25 + .04 * i, .47 + .02 * i)], .013, h, .003, 5, skin=0, wet=.5)
        if B == 'cheek':                                # the cheek hangs open like a little door
            Zb((-.25, -.05, .33), (.115, .105, .12), NOIR, .008, op='cut', skin=0); Zb((-.235, -.05, .27), (.105, .10, .08), BRASS1, .006, **metal)
            for x, y, R in ((-.265, -.02, .045), (-.20, -.085, .034)): p = np.array(land((x, y, 0), (0, 0, 1))) + (0, 0, .008); Zr(p, R, .014, '#d8a840', .003, **metal); Zb(p, .018, STEEL, .003, **metal); [Zb(p + (math.cos(j * .785) * (R + .016), math.sin(j * .785) * (R + .016), 0), .012, '#d8a840', .003, **metal) for j in range(8)]
            Zp([(-.10, -.09), (.0, -.105), (.0, .095), (-.09, .08)], .016, sk1, (-.345, -.05, .33), (0, 42, 4), k=.004, rnd=.008, skin=.2)
    T = dict(sparks=(-13, 2, 12), cheek=(12, 2, -11), reset=(-9, 25, -15), error=(0, 0, 0)).get(B, (-2 + m.turn, 2, -4 + m.tilt))
    Zin((0, 1.67 + .06 * (B in ('sparks', 'cheek')) + .02 * (B == 'reset'), .06 + .05 * (B == 'reset')), head, turn=T[0], nod=T[1], tilt=T[2], s=1.13)
    if B == 'sparks': sparks((.30, 2.19, .60), 4)
    if B == 'cheek': sparks((-.44, 1.40, .50), 3, 8, .26)
    if B == 'reset': sparks((.50, 1.62, .40), 5, 8, .30)
    W.tag = (2, 'held', 29); mic(); W.tag = None        # (for check.py: it belongs to the right hand)

def make(name='idle'):
    B = name if name in GLITCH else ''; m = Mood(dict(sparks='talk', cheek='talk').get(B, 'idle') if B else name)
    if B == 'reset': m.open = .55
    return sculpt(lambda: sterling(m, B), pressed(.45, 70, 1, 69), boil=m.boil, knead=0, wash=.20, brush=.08, mottle=.05, dull=0, blot=.02, mat=newmat('sterling', rough=.37, sss=.06, prints=.75, seed=69))

if __name__ == '__main__' and 'check' in WANT:
    bad = 0
    for k in [*MOODS, *GLITCH]:
        B = k if k in GLITCH else ''; found = check.examine(lambda m: sterling(m, B), Mood('idle' if B else k)); bad += len(found); print('CHIP', k, '; '.join(found) or 'ok', flush=True)
    print('CHIP CHECK', 'FAILED' if bad else 'OK'); sys.exit(0)
if __name__ == '__main__':
    W.seam = .12; W.step = .018 if DRAFT else .0125
    for k in [w for w in WANT if w in MOODS or w in GLITCH] or [*MOODS, *GLITCH]: studio(312, 352, 4 if 'big' in WANT else 2, 16 if DRAFT else 48, (1, .6, .4), (.4, .8, 1), amb=.44); make(k); shoot(os.path.join(RAW, f"sterling_{k}{'_big' if 'big' in WANT else ''}.png"))
