# Chip Sterling, the host of the dating show (memo #2): a coin operated animatronic from the waist up. First sketch for the UI concepts.
#   blender -b -P tools/chip.py -- [idle talk mad broken]      -> obj/raw/chip_<mood>.png
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from clay_new import pressed, newmat
from hands import reach
BRASS, NOIR = '#b8862c', '#140a0c'

def chip(m, broken=False):
    tan, tan1, tan2, suit, lap, shirt, trim, hair, hair1 = '#c98652', '#d99a66', '#a8643c', '#2f8088', '#5e2038', '#ece2c8', '#d8742c', '#5a3420', '#8a5a34'
    # the suit
    Zt([(-.76, .60, -.04), (0, .80, -.08), (.76, .60, -.04)], [.29, .27, .29], suit, .08, skin=.6); Zb((0, .05, 0), (.86, .82, .47), suit, .1, skin=.6); Zb((0, .42, .34), (.27, .52, .17), shirt, .02, skin=.3)
    for i in range(8): y = .70 - i * .105; Q = [(x, y - .018 * math.cos(x * 26 + i), .50 - x * x * 1.5 + .03 * math.sin(x * 26 + i)) for x in np.linspace(-.27, .27, 11)]; Zt(Q, .062, shirt, .014, 3, flat=.7, skin=.2); Zt([(x, y_ - .05, z + .022) for x, y_, z in Q], .013, trim, .006, 3, skin=0)
    for s in (-1, 1): Zp([(s * .10, .92), (s * .36, 1.0), (s * .62, .66), (s * .44, .56), (s * .50, .40), (s * .08, -.25)], .04, lap, (0, 0, .25), k=.018, skin=.5, bow=lambda x, y: .28 - .34 * x * x - .10 * np.abs(y - .3))
    [Zb((0, y, .60), .032, '#1c1418', .008, skin=0, wet=.8) for y in (.40, .20)]
    for s in (-1, 1): Zp([(0, .035), (s * .10, .06), (s * .30, .15), (s * .34, .02), (s * .30, -.13), (s * .10, -.05), (0, -.03)], .05, '#8c2436', (0, .84, .54), k=.012, skin=.4, wet=.2)
    Zb((0, .84, .59), (.065, .075, .05), '#a83246', .01, skin=.3, wet=.2)
    Zp([(-.10, 0), (.12, 0), (.10, .10), (.03, .05), (-.01, .13), (-.06, .05)], .03, trim, (.52, .50, .44), (0, 22, 4), k=.01, skin=.3)
    # neck: a brass bellows with two wires
    for i in range(6): Zr((0, .90 + i * .062, -.02), .15, .037, BRASS if i % 2 == 0 else '#6a4a24', .008, (90, 0, 0), skin=0, wet=.7)
    Zt([(-.17, .90, .10), (-.24, 1.04, .12), (-.16, 1.22, .10)], .016, '#a82a2a', .006, skin=0, wet=.5); Zt([(.18, .90, .08), (.22, 1.06, .10), (.15, 1.22, .10)], .016, '#2a4a8a', .006, skin=0, wet=.5)
    # one arm shows you the show, the other holds the long thin microphone
    up = .10 * m.love + .06 * m.open
    reach(-1, [(.80, .56, .0), (1.08, .22, .22), (1.06, .70, .50)], [.2, .18, .13], suit, (.22, .95, .12), (-.30, .10, 1), tan, 'open', 1.12, up, skin=.4, cuff=shirt)
    reach(1, [(.80, .56, .0), (1.08, .14, .24), (.84, .36, .52)], [.2, .18, .13], suit, (-.1, .08, 1), (-.9, .44, 0), tan, 'grip', 1.08, skin=.4, cuff=shirt, grab=((.62, .56, .86), (0, .2, .11)))
    Zt([(.71, .30, .87), (.52, .80, .86), (.36, 1.20, .80)], [.019, .017, .014], '#c8ccd2', .008, 2, skin=0, wet=.95); Zt([(.36, 1.20, .80), (.335, 1.27, .79)], [.040, .036], '#2a2a30', .008, 1, skin=0, wet=.5); Zr((.36, 1.20, .80), .038, .010, BRASS, .004, (70, 0, 20), skin=0, wet=.8)

    jaw = -.03 - .09 * m.open - (.05 if broken else 0)
    def head():
        Zb((0, .13, -.04), (.42, .50, .44), tan, .08, skin=.35); Zb((0, -.12, .08), (.36, .30, .33), tan, .09, skin=.35)
        Zb((0, -.27 + jaw * .6, .13), (.30, .23, .27), tan, .05, skin=.3); Zb((0, -.31 + jaw, .18), (.25, .18, .23), tan1, .05, skin=.3); Zb((0, -.41 + jaw, .30), (.13, .09, .10), tan1, .05, skin=.3); Zb((0, -.41 + jaw, .41), (.012, .04, .03), None, .02, op='cut')
        for s in (-1, 1):                               # the jaw is a separate piece, with the slots of every showroom dummy
            Zt([land((s * x, y + jaw * w, 0), (0, 0, 1)) for x, y, w in ((.225, -.16, 0), (.232, -.20, .3), (.235, -.24, .5), (.234, -.28, .7), (.230, -.32, .9), (.222, -.36, 1), (.210, -.40, 1))], .015, NOIR, .006, 2, op='cut', skin=0)
            Zb((s * .37, -.10, .06), (.045, .075, .075), BRASS, .008, skin=0, wet=.8); Zb((s * .41, -.10, .06), (.02, .02, .045), NOIR, .004, op='paint', skin=0)
            Zb((s * .43, .08, -.02), (.065, .13, .09), tan1, .03, (0, 0, -s * 8), skin=.3); Zb((s * .47, .08, .03), (.03, .07, .05), tan2, .02, op='cut', skin=0)
            Zb((s * .23, -.03, .30), (.12, .09, .09), tan1, .05, skin=.3); Zb((s * .25, -.03, .37), (.075, .06, .05), '#c8603c', .05, op='paint', skin=.2)
        # the smile: straight rows of teeth behind a thin lip
        c = .075 - .10 * m.mad; g = .040 + .06 * m.open; P = [(-.20, -.145 + c, .33), (-.11, -.185, .41), (0, -.20, .435), (.11, -.185, .41), (.20, -.145 + c, .33)]
        Zt([(x, y - g * .4, z - .01) for x, y, z in P], [.030, .036 + g, .040 + g, .036 + g, .030], '#a8483c', .02, 5, skin=.2, wet=.3)
        [Zt([(x * .96, y - g * .4, z + dz) for x, y, z in P], [.012, .018 + g, .020 + g, .018 + g, .012], NOIR, .008, 5, op='cut', skin=0) for dz in (.045, 0, -.05)]
        T = [(x * .93, y + .012, z - .012) for x, y, z in P]; Zt(T, [.020, .031, .034, .031, .020], '#fbf6e6', .004, 6, flat=.55, skin=0, wet=.85); [Zt([(x, np.interp(x, [p[0] for p in T], [p[1] for p in T]) + d, np.interp(x, [p[0] for p in T], [p[2] for p in T]) + .012) for d in (.03, -.04)], .0065, '#8a7a66', .004, 1, op='paint', skin=0) for x in np.linspace(-.15, .15, 9)]
        if m.open > .2 or broken: B = [(x * .85, y - g * 1.75 + .010, z - .02) for x, y, z in P]; Zt(B, [.012, .022, .024, .022, .012], '#f2ead4', .004, 6, flat=.55, skin=0, wet=.85); [Zt([(x, np.interp(x, [p[0] for p in B], [p[1] for p in B]) + d, np.interp(x, [p[0] for p in B], [p[2] for p in B]) + .010) for d in (.025, -.025)], .0060, '#8a7a66', .004, 1, op='paint', skin=0) for x in np.linspace(-.12, .12, 8)]
        # nose, eyes, brows
        Zt([(0, .20, .36), (0, .08, .46), (0, -.01, .50)], [.045, .056, .066], tan1, .035, skin=.3); [Zb((s * .055, -.015, .455), (.04, .035, .04), tan1, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            q = Mood(m.name); q.lx, q.ly = m.lx, m.ly; q.up = max(m.up, .42) if m.up > -.9 else m.up
            if broken: q.up = (.70, .08)[s > 0]; q.lx, q.ly = ((-.34, .30), (.36, -.22))[s > 0]; q.low = -.8
            Zeye((s * .175, .145, .325), .115, '#3f86b8', tan2, q, s, white='#f4efe0', pupil=(.30, .30), ir=.60, fat=1.17, skin=.2)
            h = .30 + (.07 if broken and s < 0 else 0) + .03 * m.love; e = .06 * m.mad; Zt([(s * .07, h + .035 - e, .415), (s * .19, h + .075, .40), (s * .31, h + .0 + e, .29)], [.034, .042, .018], hair, .012, 4, skin=.4)
        # hair like a wave that never breaks
        for i in range(15):
            a = (i - 7) / 7; x = a * .36; Zt([(x * .92 + .03, .40 - .05 * a * a, .345 - .16 * a * a), (x * .98 + .07, .60 - .09 * a * a, .30 - .16 * a * a), (x + .05, .68 - .12 * a * a, .02), (x * .9, .48, -.34)], [.045, .078, .085, .08], hair1 if i in (4, 10) else hair, .014, 5, skin=.35, wet=.35)
        for s in (-1, 1): Zt([(s * .40, .34, .12), (s * .43, .18, .06), (s * .42, .06, .10)], [.08, .06, .025], hair, .02, skin=.4, wet=.3)
        if broken:                                      # a panel of the forehead has come open
            Zx((.27, .36, .30), (.085, .06, .10), NOIR, .008, (0, 34, 0), rnd=.01, op='cut', skin=0); Zp([(-.085, -.06), (.085, -.06), (.085, .06), (-.085, .06)], .012, tan1, (.42, .43, .36), (0, 78, 6), k=.004, rnd=.006, skin=.2)
            for i, h in enumerate(('#c83232', '#e0b030', '#3a7ac0', '#4aa050')): Zt([(.23 + i * .025, .36, .24), (.27 + i * .035, .40 + .03 * (i % 2), .42), (.31 + i * .04, .28 + .04 * i, .46 + .02 * i)], .010, h, .003, 5, skin=0, wet=.5)
    Zin((0, 1.64, .06), head, turn=(-13 if broken else -6) + m.turn, nod=2, tilt=(12 if broken else -4) + m.tilt, s=1.14)

LOOK = lambda broken=False: (pressed(.45, 70, 1, 69), dict(knead=0, wash=.20, brush=.08, mottle=.05, dull=0, blot=.02, mat=newmat('chip', rough=.36, sss=.06, prints=.75, seed=69)))
def make(mood='idle', broken=False): skin, kw = LOOK(); m = Mood(mood); return sculpt(lambda: chip(m, broken), skin, boil=m.boil, **kw)
if __name__ == '__main__':
    W.seam = .12; W.step = .0125
    for k in [w for w in WANT if w in MOODS or w == 'broken'] or ['talk']: studio(312, 352, 2, 36, (1, .6, .4), (.4, .8, 1), amb=.44); o = make('talk' if k == 'broken' else k, k == 'broken'); shoot(os.path.join(RAW, f'chip_{k}.png'))
