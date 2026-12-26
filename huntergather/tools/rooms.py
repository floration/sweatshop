# The six rooms with something to do in them: lab, restoration office, greenhouse, aquarium, archive, observatory. Used by export.py.
# Same size and same open south side as the wings in museum.py. src\rooms.inc knows where the things stand that one can use; change both together.
import math, random
import numpy as np
import styles as st, wii as W, items as I, museum as Mu
from styles import C, hexc, T, R, S, curve
from items import at, leafy
from museum import c, quadring, table, fine, fronds, rock, book, disc, lathe2, lathe_at, prism_at0, _urn, shell, ring_at, coral, WW, DD, HR
from mathutils import Vector
pi = math.pi
ball, box, tube, lathe, prism = st.ball, st.box, W.tube, W.lathe, st.prism

NAMES = 'lab office green tank archive obs'.split()  # the order of the enum in items.h
C.update({k: hexc(v) for k, v in dict(labw='dce8e3', labp='8db1ad', labt='f7f8f4', offw='a98a66', offp='6f4c33', tankw='23506c', tankp='173a52', arcw='7a5a41', arcp='4d3324', arcb='c9a878', arcb2='b58f5e', arcb3='d9c096', domew='41607a', domew2='4a6b86', domep='2c4256', nightp='0d1734', dayp='7fbfe6', uvp='8a4fe0', okg='58c07a', plast='f3eee2', tankback='175a86', tankback2='2b86b4', glassy='cdeef2', scopew='f3f1ea', wool='a83f3a', wool2='e8dcc0', brick='a45a40', tinr='c8452f').items()})
I.kind('labw offw', 'plaster', 3.2, 'box', 0); I.kind('labp offp arcp', 'wood', 1.5, 'box', .15); I.kind('labt', 'soft', 1.2, 'box', .5); I.kind('tankw tankp', 'wood', 1.6, 'box', .1); I.kind('arcw', 'planks', 1.7, 'box', .1); I.kind('arcb arcb2 arcb3', 'leather', .8, 'box', .05); I.kind('domew domew2 domep', 'soft', 1.4, 'box', .35); I.kind('nightp dayp tankback tankback2', 'soft', 4., 'box', 0)
I.kind('uvp okg glassy tinr', 'soft', .5, 'box', .7); I.kind('plast', 'plaster', 1.2, 'box', 0); I.kind('scopew', 'soft', .8, 'box', .6); I.kind('wool wool2', 'cloth', .8, 'box', 0); I.kind('brick', 'blocks', 1., 'box', 0)

def stool(x, y, h=.62):
    for a in (0, 2.09, 4.19): tube([(x + .06 * math.cos(a), y + .06 * math.sin(a), h - .05), (x + .20 * math.cos(a), y + .20 * math.sin(a), 0)], .022, c('wood2'), 8)
    lathe2(x, y, h - .06, [(.01, 0), (.19, 0), (.20, .03), (.18, .07), (.01, .075)], 'cloth1', 24)
def jar(x, y, z, r, h, col, lid='brass'): lathe2(x, y, z, [(.01, 0), (r, 0), (r, h * .8), (r * .72, h), (r * .72, h + .02)], col, 18); lathe2(x, y, z + h, [(r * .78, 0), (r * .78, .04), (.01, .05)], lid, 16)
def lampshade(x, y, z, top, col='w3', r=.26):  # hangs from the ceiling
    tube([(x, y, z + .2), (x, y, top)], .012, c('iron2'), 6)
    with at(T(x, y, z)): lathe([(r, 0), (r * .92, .04), (r * .35, .2), (.03, .24)], c(col), 26); lathe([(r * .96, .003), (r * .3, .17)], c('white'), 26); ball((0, 0, .03), .075, c('lampy'), 16)
def balance(x, y, z, s=1.):
    with at(T(x, y, z), S(s)):
        lathe([(.2, 0), (.2, .05), (.03, .06), (.022, .5), (.004, .54)], c('brass'), 20); tube([(-.3, 0, .46), (0, 0, .50), (.3, 0, .46)], [.012, .022, .012], c('brass'), 8)
        for k in (-1, 1):
            with at(T(k * .3, 0, .16)): lathe([(.02, 0), (.12, .02), (.14, .05), (.125, .05), (.01, .02)], c('brass'), 20)
            for a in (0, 2.1, 4.2): tube([(k * .3, 0, .46), (k * .3 + .13 * math.cos(a), .13 * math.sin(a), .21)], .005, c('brass'), 4)

# ------------------------------------------------------------------ the science lab: examining, dating, cutting
def s_lab(): shell('labw', 'labp', 'tile', 'w9', 'steel2')
def d_lab():
    r = random.Random(3)
    box((0, 3.36, .44), (8.9, .92, .88), c('labp')); box((0, 3.34, .92), (9.1, 1.02, .08), c('labt'))
    for i in range(10): x = -4.0 + i * .89; box((x, 2.885, .46), (.80, .03, .70), c('steel2')); box((x, 2.865, .46), (.74, .02, .64), c('labp')); box((x + .28 * (-1) ** i, 2.845, .52), (.03, .03, .16), c('brass'))
    # left: the place to look at strange things
    with at(T(-3.05, 3.2, .96), R(12), S(.62)): I.microscope()
    with at(T(-2.3, 3.1, .96), R(-8)):
        box((0, 0, .02), (.52, .36, .04), c('steel')); [ball((-.15 + .15 * k, .02 * (-1) ** k, .10), (.075, .07, .07), c(('dirt2', 'rust', 'dark')[k]), 12, .22, 4, k, smooth=False) for k in range(3)]
    for k, q in enumerate(('slime', 'coral', 'w1', 'honey2')): jar(-4.1 + k * .22, 3.62, .96, .07, .22, q)
    with at(T(-1.62, 3.42, .96)): lathe([(.13, 0), (.13, .02), (.03, .04), (.02, .05)], c('camb'), 20); tube(curve([(0, 0, .03), (.03, .06, .38), (-.16, -.08, .50)], 5), .015, c('camb'), 8); tube([(-.32, -.14, .47), (-.04, -.06, .49)], .055, c('camb'), 12); tube([(-.31, -.15, .43), (-.05, -.07, .45)], .035, c('uvp'), 10)
    # middle: the dating machine
    with at(T(0, 3.44, .96)):
        box((0, 0, .62), (1.9, .60, 1.24), c('deep2')); box((0, -.02, 1.27), (2.0, .68, .08), c('brass')); box((0, -.02, .04), (2.0, .68, .08), c('brass')); box((-.42, -.31, .74), (.92, .03, .72), c('brass')); box((-.42, -.33, .74), (.84, .02, .64), c('paper'))
        tube([(-.80, -.345, .47), (-.80, -.345, 1.02)], .008, c('ink'), 5); tube([(-.80, -.345, .47), (-.06, -.345, .47)], .008, c('ink'), 5); tube([(-.76, -.35, .52), (-.10, -.35, .96)], .010, c('w7'), 5)
        for x, z in ((-.70, .57), (-.58, .63), (-.46, .74), (-.34, .79), (-.22, .90), (-.4, .55)): ball((x, -.352, z), (.022, .01, .022), c('ink'), 8)
        with at(T(.42, -.30, .86)): disc(0, 0, 0, .24, .05, 'brass', 32); disc(0, -.05, 0, .205, .01, 'white', 32); tube([(0, -.07, -.02), (.11, -.07, .13)], .011, c('redb'), 6); [tube([(.15 * math.cos(a), -.066, .15 * math.sin(a)), (.19 * math.cos(a), -.066, .19 * math.sin(a))], .006, c('ink'), 4) for a in np.linspace(-.5, pi + .5, 9)]
        for k, q in enumerate(('redb', 'honey2', 'okg')): ball((.24 + .18 * k, -.31, .46), (.045, .03, .045), c(q), 14)
        for k in range(4): lathe2(-.6 + .4 * k, .02, 1.31, [(.05, 0), (.05, .04), (.085, .08), (.09, .22), (.05, .30), (.004, .32)], 'lampy' if k % 2 else 'amber', 16)
        tube(curve([(.95, 0, .3), (1.18, 0, .32), (1.22, -.02, .12), (1.24, -.05, .02)], 5), .03, c('copperp'), 10); box((-.42, -.36, .30), (.7, .10, .05), c('steel')); box((-.42, -.40, .22), (.5, .02, .20), c('paper'))
    # right: the wheel for cutting stones
    with at(T(3.0, 3.22, .96)):
        box((0, .02, .13), (1.15, .62, .26), c('w3')); box((0, .02, .27), (1.2, .66, .03), c('steel2'))
        with fine(): lathe([(.012, .29), (.24, .29), (.245, .30), (.245, .335), (.012, .34)], c('steel'), 40); lathe([(.03, .335), (.03, .37), (.004, .375)], c('brass'), 16)
        tube([(.44, .12, .28), (.44, .12, .78)], .026, c('steel2'), 10); tube([(.46, .12, .58), (.13, -.03, .40)], .020, c('brass'), 8); ball((.115, -.035, .375), (.045, .045, .04), c('gem2'), 6, smooth=False); ball((.44, .12, .80), .04, c('redb'), 12)
        tube(curve([(-.46, .18, .28), (-.46, .16, .66), (-.30, .10, .70), (-.18, .05, .52)], 5), .016, c('copperp'), 8); ball((-.17, .045, .47), (.018, .018, .03), c('glass'), 8); balance(-.95, .14, 0, .8)
        for k, q in enumerate(('gem2', 'emerald2', 'amber', 'teal')): lathe2(.78 + .15 * (k % 2), -.18 + .17 * (k // 2), 0, [(.006, 0), (.045, .045), (.045, .055), (.026, .075), (.004, .075)], q, 8)
    # on the wall: every element there is, and two shelves
    n = 0
    for j in range(5):
        for i in range(14):
            if (j == 0 and 0 < i < 13) or (j == 1 and 1 < i < 9): continue
            x = -1.46 + i * .225; z = 3.32 - j * .205; box((x, 3.87, z), (.20, .03, .18), c(('w1', 'w3', 'w8', 'w6', 'w5', 'steel')[(i // 3 + j) % 6])); n += 1
    for s in (-1, 1):
        for z in (1.95, 2.55): box((s * 3.2, 3.72, z), (2.2, .32, .05), c('wood2')); [tube([(s * 3.2 + a, 3.86, z - .22), (s * 3.2 + a, 3.62, z - .02)], .014, c('brass'), 6) for a in (-.9, .9)]
        for z in (1.975, 2.575):
            x = s * 3.2 - .95
            while x < s * 3.2 + .9:
                q = r.uniform(.07, .11); k = r.choice(('slime', 'coral', 'w1', 'honey2', 'teal', 'w10', 'glassy')); h = r.uniform(.2, .34)
                if r.random() < .3: rock(x + q, 3.70, z + .06, .10, r.choice(('st1', 'gem', 'dark', 'st4', 'copper')), int(x * 9) + 40)
                else: jar(x + q, 3.70, z, q, h, k)
                x += q * 2 + r.uniform(.05, .16)
        with at(T(s * 4.57, 1.1, 2.15), R(-90 * s)):  # how hard is it?
            box((0, 0, 0), (1.5, .05, 1.0), c('wood2')); box((0, -.03, 0), (1.4, .02, .9), c('paper')); [box((-.55 + k * .122, -.045, -.32 + .035 * (k + 1)), (.09, .02, .07 * (k + 1)), c(('w3', 'w8', 'w6', 'w7')[k // 3])) for k in range(10)]
    for x in (-3.0, 0, 3.0): lampshade(x, 2.7, 2.95, 4.2, 'steel2', .24)
    for x in (-2.0, 1.3): stool(x, 2.42)
    with at(T(-4.0, .4, 0)):  # a gas bottle, a coat on a hook
        lathe([(.17, 0), (.18, .03), (.18, .95), (.12, 1.10), (.05, 1.14), (.05, 1.22), (.004, 1.23)], c('okg'), 24); tube([(-.08, 0, 1.24), (.08, 0, 1.24)], .02, c('steel2'), 8)
    box((4.1, .2, .32), (.7, 1.3, .64), c('labp')); box((4.1, .2, .66), (.76, 1.36, .05), c('labt')); [book(4.0 + .02 * k, -.1 + .0 * k, .69 + k * .07, .34, .06, 'book%d' % (k + 1)) for k in range(3)]; ball((4.12, .55, .80), (.12, .12, .12), c('bone'), 18, .06, 5, 3)

# ------------------------------------------------------------------ the restoration office
def s_office(): shell('offw', 'offp', 'floor', 'w11')
def chisel_(l=.34, q='steel'): tube([(0, 0, 0), (0, 0, l * .45)], [.016, .020], c('polew'), 10); tube([(0, 0, 0), (0, 0, -l * .4)], [.010, .008], c(q), 8); box((0, 0, -l * .47), (.034, .008, l * .16), c(q))
def d_office():
    r = random.Random(11)
    table(0, .9, 2.3, 1.15, .95); box((0, .33, .82), (1.9, .06, .16), c('wood2')); [ball((x, .29, .82), .025, c('brass'), 10) for x in (-.55, .55)]; box((0, .88, .958), (.98, .74, .016), c('camb')); box((0, .88, .960), (.92, .68, .016), c('w3'))
    with at(T(.92, 1.25, .95)): lathe([(.12, 0), (.12, .02), (.03, .035), (.004, .036)], c('iron2'), 24); tube(curve([(0, 0, .03), (.10, 0, .40), (-.16, -.05, .72)], 6), .014, c('iron2'), 8); st.B.push(T(-.24, -.08, .69) @ R(24, 'Y')); lathe([(.03, .10), (.05, .08), (.15, -.06), (.14, -.06), (.03, .08)], c('w11'), 24); ball((0, 0, -.02), .05, c('lampy'), 12); st.B.pop()
    with at(T(-.88, 1.2, .95)): lathe([(.005, 0), (.08, 0), (.10, .10), (.085, .19), (.09, .20), (.075, .19), (.005, .15)], c('tinr'), 24); tube([(.02, 0, .12), (.09, 0, .34)], .010, c('polew'), 8); ball((.09, .0, .35), (.02, .02, .04), c('bone2'), 8)  # the glue pot
    with at(T(-.92, .62, .97), R(35), R(90, 'X')): chisel_()
    with at(T(.86, .62, .95)): lathe([(.09, 0), (.09, .05), (.004, .055)], c('brass'), 24); box((.0, -.02, .075), (.16, .13, .04), c('wool2'))
    # the cabinet with better tools
    with at(T(-2.75, 3.5, 0)):
        box((0, 0, .85), (1.9, .62, 1.7), c('offp')); box((0, -.01, 1.72), (2.0, .70, .06), c('wood')); [(box((x, -.325, z), (.56, .03, .24), c('wood')), ball((x, -.35, z), .025, c('brass'), 10)) for x in (-.61, 0, .61) for z in (.24, .52, .80, 1.08, 1.36)]
        for k, q in enumerate(('tinr', 'steel', 'w8')): jar(-.6 + .34 * k, 0, 1.75, .10, .22, q)
        with at(T(.62, 0, 1.75)): box((0, 0, .05), (.5, .36, .1), c('w7')); [st.B.push(T(-.16 + .08 * k, -.02, .12) @ R(90, 'X')) or (chisel_(.28), st.B.pop()) for k in range(5)]
    # tools on hooks
    box((.55, 3.86, 2.35), (4.0, .05, 1.35), c('wood')); [box((.55, 3.84, z), (4.0, .05, .05), c('wood2')) for z in (1.70, 3.0)]
    for k in range(9):
        x = -1.15 + k * .42
        with at(T(x, 3.79, 2.62 if k % 2 else 2.42)):
            if k % 3 == 0: tube([(0, 0, -.32), (0, 0, .16)], .020, c('polew'), 8); box((0, 0, .20), (.24, .07, .09), c('steel2'))
            elif k % 3 == 1: chisel_(.62)
            else: tube([(0, 0, -.05), (0, 0, .28)], .016, c('redb'), 8); lathe([(.035, -.05), (.045, -.10), (.03, -.24), (.005, -.27)], c('bone2'), 14)
        ball((x, 3.80, 2.86), .02, c('brass'), 8)
    # a shelf of things that wait
    with at(T(2.95, 3.58, 0)):
        for z in (.12, .72, 1.32): box((0, 0, z), (2.5, .55, .06), c('wood2'))
        for s in (-1, 1): box((s * 1.25, 0, .75), (.07, .55, 1.5), c('wood2'))
        lathe2(-.8, 0, .15, [(.14, 0), (.24, .18), (.25, .30), (.14, .44), (.16, .50), (.13, .49)], 'clay', 24); lathe2(-.25, 0, .15, [(.10, 0), (.18, .14), (.19, .22), (.17, .20)], 'clay3', 24)
        with at(T(.35, -.05, .22), R(80, 'Y')): lathe([(.10, -.2), (.17, -.06), (.17, .06), (.10, .22), (.09, .2)], c('clay3'), 24)
        box((.9, 0, .30), (.36, .36, .3), c('trunk')); lathe2(-.85, 0, .75, [(.12, 0), (.12, .06), (.06, .1), (.05, .16)], 'marble', 20); ball((-.85, 0, 1.02), (.12, .13, .16), c('marble'), 20); ball((-.85, -.13, 1.0), (.022, .03, .04), c('marble'), 8)
        with at(T(-.2, .02, 1.0), R(8, 'Y')): box((0, 0, 0), (.62, .05, .46), c('brass')); box((0, -.03, 0), (.50, .02, .34), c('sky2')); box((0, -.035, -.10), (.50, .02, .14), c('hill2'))
        with at(T(.62, 0, .75), S(.36)): I.ammonite()
        for k in range(5): tube([(-1.0 + k * .16, -.2, 1.42), (-1.0 + k * .16, .2, 1.42)], .06, c(('linen', 'paper')[k % 2]), 12)
        lathe2(.55, 0, 1.35, [(.16, 0), (.28, .16), (.30, .34), (.18, .5), (.17, .56), (.23, .64), (.21, .64)], 'hisw', 28); prism_at0(.48, -.29, 1.58, [(-.10, -.05), (.03, -.13), (.13, .02), (.0, .12)], .03, 'plast')
    for s in (-1, 1):
        with at(T(s * 4.56, .9, 2.05), R(-90 * s)):  # before and after
            for x, q in ((-.46, 'st4'), (.46, 'clay')): quadring(x, 0, .7, .8, 0, .07, 'wood2', .08); box((x, .0, 0), (.7, .04, .8), c('paper')); prism_at0(x, -.03, -.28, [(-.12, 0), (.12, 0), (.22, .2), (.2, .38), (.1, .48), (.12, .56), (-.12, .56), (-.1, .48), (-.2, .38), (-.22, .2)], .02, q)
            for a, b in (((-.60, .0), (-.38, .16)), ((-.38, .16), (-.28, -.02)), ((-.55, -.16), (-.40, -.05))): tube([(a[0], -.045, a[1] - .02), (b[0], -.045, b[1] - .02)], .009, c('ink'), 5)
    for x, y, a in ((-4.05, .6, 10), (-4.0, 1.35, -8)): st.B.push(T(x, y, 0) @ R(a)); box((0, 0, .24), (.62, .5, .48), c('plast')); box((0, -.255, .26), (.34, .01, .2), c('w1')); st.B.pop()
    with at(T(4.05, 1.0, 0)): lathe([(.24, 0), (.28, .5), (.26, .5), (.22, .1)], c('trunk'), 24); [tube([(.10 * math.cos(k * 1.3), .10 * math.sin(k * 1.3), .1), (.20 * math.cos(k * 1.3), .20 * math.sin(k * 1.3), 1.0 + .1 * (k % 3))], .045, c(('paper', 'linen', 'arcb')[k % 3]), 12) for k in range(5)]
    for x in (-1.5, 1.5): lampshade(x, 1.6, 2.85, 4.3, 'w11', .25)

# ------------------------------------------------------------------ the greenhouse. The beds are empty, the game puts the plants in
BEDS = [(-3.3, 3.2), (-1.1, 3.2), (1.1, 3.2), (3.3, 3.2), (-4.0, .7), (4.0, .7)]
def s_green():
    Mu.s_plants(); box((0, -2.55, .022), (1.9, 1.9, .020), c('w12'))
def d_green():
    r = random.Random(8)
    for i, (x, y) in enumerate(BEDS):
        w, d = (1.9, .95) if i < 4 else (.95, 1.9); box((x, y, .25), (w, d, .5), c('brick')); box((x, y, .51), (w + .08, d + .08, .06), c('stone2')); box((x, y, .535), (w - .16, d - .16, .04), c('soil'))
        for k in range(5): ball((x + r.uniform(-.35, .35) * w, y + r.uniform(-.35, .35) * d, .55), r.uniform(.03, .06), c('dirt2'), 8, .2, 4, k + i * 5)
        with at(T(x + (0 if i < 4 else -.52 * (1 if x > 0 else -1)), y - (.52 if i < 4 else 0), .28), R(0 if i < 4 else (-90 if x < 0 else 90) * -1)): box((0, 0, 0), (.34, .03, .2), c('board1')); [tube([(-.11, -.018, z), (.11, -.018, z)], .006, c('chalk'), 4) for z in (.04, -.03)]
    with at(T(0, .9, 0)):  # a basin to fill the can at
        with fine(): lathe([(.62, 0), (.62, .34), (.68, .38), (.68, .46), (.56, .46), (.54, .30), (.01, .30)], c('stone'), 40); lathe([(.555, .38), (.004, .381)], c('deep2'), 40)
        tube([(0, .52, .3), (0, .52, 1.05)], .045, c('copperp'), 10); tube(curve([(0, .52, 1.0), (0, .40, 1.16), (0, .20, 1.12), (0, .16, .98)], 5), .035, c('copperp'), 10); tube([(-.12, .52, 1.08), (.12, .52, 1.08)], .02, c('brass'), 8); ball((.12, .52, 1.08), .035, c('redb'), 10)
        with at(T(.30, -.30, .46), R(200)): lathe([(.13, 0), (.13, .02), (.125, .24), (.11, .25), (.10, .24)], c('w9'), 22); tube([(.11, 0, .06), (.27, 0, .24), (.31, 0, .29)], [.03, .02, .018], c('w9'), 10); ball((.33, 0, .31), (.035, .045, .035), c('w9'), 12); tube(curve([(-.12, 0, .05), (-.24, 0, .15), (-.2, 0, .29), (-.08, 0, .28)], 5), .014, c('w9'), 8)
    for s in (-1, 1):  # corners full of green
        _urn(s * 2.25, 3.55, .2, .42, 'clay'); fronds(s * 2.25, 3.55, .4, 9, .7, .10, 'leaf2', 1.5, 5 + s); _urn(s * 4.1, 2.3, .3, .5, 'clay'); fronds(s * 4.1, 2.3, .46, 10, 1.0, .15, 'leaf', 1.4, 9 + s); _urn(s * 4.15, -.95, .22, .36, 'clay'); fronds(s * 4.15, -.95, .34, 8, .55, .10, 'leaf2', 1.3, 19 + s)
        for k in range(3): x = s * (4.52); y = .1 + k * 1.2; ball((x, y, 2.75), (.16, .4, .22), c('leaf'), 14, .12, 4, k + 7)
    for i in range(34):  # vines along the glass
        x = -4.4 + i * .267; z = 3.5 + .06 * math.sin(i); l = r.uniform(.25, .75); tube([(x, 3.72, z), (x + .04, 3.68, z - l)], .010, c('stem'), 5); [leafy([(x + .04 * t, 3.68, z - l * t), (x + .07 * (-1) ** j, 3.64, z - l * t - .05), (x + .13 * (-1) ** j, 3.62, z - l * t - .13)], .05, c('frond2' if (i + j) % 3 else 'frond'), up=(0, -1, 0)) for j, t in enumerate((.35, .7, 1.))]
    tube([(-4.5, 3.70, 3.52), (4.5, 3.70, 3.52)], .025, c('stem'), 7)
    for x in (-2.2, 2.2): lampshade(x, 2.7, 2.95, 4.3, 'w12', .24)
def sprout():  # comes up a few hours after planting
    for x, y, h, a in ((0, 0, .26, 0), (.20, .06, .18, 1.4), (-.19, -.03, .20, 3.6)):
        tube([(x, y, -.02), (x + .01, y, h)], [.014, .010], c('stem'), 6)
        for s in (-1, 1): d = (math.cos(a) * s, math.sin(a) * s); leafy([(x, y, h - .02), (x + d[0] * .07, y + d[1] * .07, h + .06), (x + d[0] * .15, y + d[1] * .15, h + .05)], .045, c('frond2'))
def shrub(): fronds(0, 0, 0, 13, .62, .11, 'leaf2', 1.6, 3); fronds(0, 0, .05, 8, .42, .09, 'leaf', 2.2, 8)

# ------------------------------------------------------------------ the aquarium: one tank across the whole back wall. The game puts the fish in
def s_tank(): shell('tankw', 'tankp', 'tile', 'w13', 'steel2')
def d_tank():
    g = random.Random(5); z0, z1, y0, y1 = .60, 3.05, 2.72, 3.86; wd = 8.5
    box((0, (y0 + y1) / 2, z0 / 2), (wd + .5, y1 - y0 + .1, z0), c('tankp')); box((0, y0 - .06, z0 + .02), (wd + .5, .14, .14), c('brass')); box((0, y0 - .06, z1 + .04), (wd + .5, .14, .16), c('brass')); box((0, (y0 + y1) / 2, z1 + .22), (wd + .5, y1 - y0 + .1, .26), c('tankp'))
    for s in (-1, 1): box((s * (wd / 2 + .13), (y0 + y1) / 2, (z0 + z1) / 2), (.24, y1 - y0 + .1, z1 - z0 + .3), c('tankp')); box((s * (wd / 2 + .02), y0 - .06, (z0 + z1) / 2), (.12, .14, z1 - z0), c('brass'))
    box((0, 3.80, z0 + .55), (wd, .10, 1.1), c('tankback')); box((0, 3.80, z0 + 1.8), (wd, .10, 1.4), c('tankback2')); [st.B.add([(x, 3.745, z1), (x + .22, 3.745, z1), (x + .95, 3.745, z0 + .1), (x + .34, 3.745, z0 + .1)], [(0, 1, 2, 3)], c('deep2'), None, False) for x in (-3.6, -2.1, -.9, .8, 2.2, 3.1)]
    P = [(x, z0 + .11 + .05 * math.sin(x * 1.3) + .02 * math.sin(x * 3.1)) for x in np.linspace(-wd / 2, wd / 2, 34)]; n = len(P); st.B.add([(x, y, z + (.06 if y > 3.3 else 0)) for y in (y0, 3.3, y1) for x, z in P], [(j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i) for j in range(2) for i in range(n - 1)], c('sandy')); st.B.add([(x, y0, z0) for x, z in P] + [(x, y0, z) for x, z in P], [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], c('sandy'))
    for k, (x, q, l) in enumerate(((-3.7, 'coral', .30), (-3.1, 'coral3', .24), (-1.5, 'coral2', .22), (1.9, 'coral', .26), (2.6, 'coral2', .32), (3.7, 'coral3', .28))): coral(x, 3.55, z0 + .10, l, .06, q, 11 + k * 5)
    for x, y, q, k in ((-2.4, 3.5, .34, 'rock'), (-1.95, 3.3, .22, 'roc'), (.35, 3.6, .42, 'roc'), (.95, 3.4, .26, 'rock'), (3.15, 3.35, .24, 'rock')): rock(x, y, z0 + .16, q, k, int(x * 10))
    for k in range(15): x = g.choice((-3.4, -2.7, -.9, -.3, 1.4, 3.3)) + g.uniform(-.25, .25); h = g.uniform(.7, 1.9); Q = [(x + .08 * math.sin(t * 5 + k), 3.66, z0 + .1 + h * t) for t in np.linspace(0, 1, 9)]; tube(Q, [(.06 * (1 - t) + .012, .012) for t in np.linspace(0, 1, 9)], c('kelp'), 6, up=(0, 1, 0))
    with at(T(-.15, 3.45, z0 + .12), R(-14)):  # a castle, of course
        box((0, 0, .18), (.42, .26, .36), c('stone')); [(lathe2(s * .24, 0, 0, [(.11, 0), (.10, .52), (.13, .54), (.13, .62)], 'stone', 16), lathe2(s * .24, 0, .62, [(.15, 0), (.004, .24)], 'w7', 16)) for s in (-1, 1)]; box((0, -.13, .11), (.14, .03, .22), c('slot'))
    for k in range(4): tube([(-3.2 + k * 2.1, 3.2, z1 + .06), (-2.4 + k * 2.1, 3.2, z1 + .06)], .04, c('lampy'), 10)
    box((0, 2.0, .010), (7.4, .9, .014), c('w13'))
    for s in (-1, 1):
        with at(T(s * 2.3, -.2, 0)): box((0, 0, .40), (1.7, .46, .10), c('wood')); [box((a, 0, .18), (.10, .38, .36), c('steel2')) for a in (-.62, .62)]
        with at(T(s * 4.57, .9, 2.0), R(-90 * s)):
            with at(R(90, 'X')), fine(): lathe([(.44, 0), (.56, 0), (.58, .05), (.54, .1), (.44, .08)], c('brass'), 34); lathe([(.004, .06), (.44, .06)], c('tankback2'), 34)
            for a in range(10): ball((.51 * math.cos(a * pi / 5), -.10, .51 * math.sin(a * pi / 5)), .025, c('brass'), 8)
            with at(T(0, -.09, .02), S(.26)): Mu.fish_()
        lathe2(s * 4.0, 1.95, 0, [(.24, 0), (.26, .5), (.22, .5), (.20, .08)], 'steel2', 24)
    [tube([(4.0 + .05 * k, 1.95, .1), (4.04 + .14 * k, 1.9, 1.35)], .014, c('polew'), 7) for k in (0, 1)]; ball((4.18, 1.9, 1.42), (.13, .03, .13), c('net'), 14)

# ------------------------------------------------------------------ the archive
def s_archive(): shell('arcw', 'arcp', 'floor', 'w14')
def d_archive():
    r = random.Random(4)
    for bx in (-3.05, 0, 3.05):
        w = 2.8
        with at(T(bx, 3.58, 0)):
            box((0, .26, 1.65), (w, .05, 3.3), c('arcp')); [box((s * w / 2, 0, 1.65), (.09, .58, 3.3), c('wood2')) for s in (-1, 1)]; box((0, -.02, 3.32), (w + .2, .68, .12), c('wood2')); box((0, -.02, .08), (w, .6, .16), c('wood2'))
            for j in range(5):
                z = .16 + j * .63; j and box((0, 0, z - .03), (w, .56, .06), c('wood2')); x = -w / 2 + .10
                while x < w / 2 - .22:
                    k = r.random()
                    if k < .56:  # a box with a label
                        q = min(r.uniform(.24, .42), w / 2 - .08 - x); h = r.uniform(.30, .44); box((x + q / 2, -.04, z + h / 2), (q - .02, .42, h), c(r.choice(('arcb', 'arcb2', 'arcb3', 'w14')))); box((x + q / 2, -.255, z + h * .55), (q * .5, .012, h * .3), c('paper')); ball((x + q / 2, -.262, z + h * .2), .018, c('brass'), 8); x += q
                    elif k < .82:
                        for _ in range(4):
                            q = r.uniform(.06, .11)
                            if x + q < w / 2 - .08: book(x + q / 2, -.06, z, q - .006, r.uniform(.34, .48), 'book%d' % r.randrange(1, 6)); x += q
                    else:
                        for a, b in ((0, 0), (.13, 0), (.065, .11)): tube([(x + .08 + a, -.22, z + .065 + b), (x + .08 + a, .2, z + .065 + b)], .06, c('paper'), 12); ball((x + .08 + a, -.225, z + .065 + b), (.03, .006, .03), c('arcb2'), 8)
                        x += .32
    with at(T(1.52, 2.95, 0)):  # a ladder
        P = lambda s, t: (s * .24, .42 * t, 2.95 * t)
        for s in (-1, 1): tube([P(s, 0), P(s, 1)], .032, c('polew'), 8)
        for k in range(8): t = .1 + k * .115; tube([P(-1, t), P(1, t)], .020, c('polew'), 8)
    table(0, .9, 2.3, 1.15, .86, 'arcp'); box((0, .9, .868), (1.7, .84, .012), c('w3'))
    with at(T(0, .78, .875)):  # a letter, a map and what one needs to read them
        with at(R(-6)): box((-.12, 0, .004), (.44, .56, .006), c('paper')); [tube([(-.29, .20 - k * .06, .010), (.03 - (.10 if k == 6 else 0), .20 - k * .06, .010)], .005, c('ink'), 4) for k in range(7)]
        with at(T(.44, .06, 0), R(12)): box((0, 0, .004), (.52, .42, .006), c('arcb3')); prism_flat_blob(0, 0, .010, .18, .13, 3, 'hill1'); [tube([(-.05 + a, -.05 - a, .016), (.03 + a * .0 + b, .03, .016)], .008, c('redb'), 5) for a, b in ((0, 0),)]; tube([(.03, -.05, .016), (-.05, .03, .016)], .008, c('redb'), 5)
        with at(T(-.62, -.10, .02)): tube([(.10 * math.cos(a), .10 * math.sin(a), .01) for a in np.linspace(0, 2 * pi, 23)], .014, c('brass'), 8); tube([(-.08, -.08, .01), (-.22, -.22, .01)], .018, c('polew'), 8); st.B.add([(.09 * math.cos(a), .09 * math.sin(a), .008) for a in np.linspace(0, 2 * pi, 22, False)], [tuple(range(22))], c('glassy'), None, False)
    with at(T(-.82, 1.28, .87)): lathe([(.13, 0), (.13, .03), (.03, .05), (.02, .30)], c('brass'), 22); tube([(-.14, 0, .36), (.14, 0, .36)], .085, c('w3'), 18); tube([(-.12, 0, .32), (.12, 0, .32)], .05, c('lampy'), 12)
    [book(.80, 1.28, .87 + k * .075, .34, .068, 'book%d' % (k + 1)) for k in range(3)]
    with at(T(1.55, .35, 0), R(-60)): Mu.chair()
    for s in (-1, 1):  # chests with flat drawers for maps
        with at(T(s * 4.08, 1.15, 0), R(-90 * s)):
            box((0, 0, .45), (1.7, .85, .9), c('arcp')); box((0, -.01, .93), (1.8, .95, .06), c('wood2')); [(box((0, -.435, .16 + k * .165), (1.56, .03, .135), c('arcw')), [ball((q, -.46, .16 + k * .165), .022, c('brass'), 8) for q in (-.45, .45)]) for k in range(5)]
            if s > 0: box((-.3, -.02, 1.05), (.5, .4, .18), c('arcb')); tube([(.3, -.25, 1.01), (.5, .22, 1.01)], .05, c('paper'), 12)
            else:
                with at(T(0, 0, .96)): lathe([(.2, 0), (.2, .04), (.03, .07), (.03, .16)], c('wood2'), 20); ball((0, 0, .42), .27, c('deep2'), 30, colf=lambda v: C['paper'] if math.sin(v[0] * 7 + 1) + math.sin(v[1] * 8) + math.sin(v[2] * 7 + 2) > .75 else C['deep2']); tube([(.31 * math.cos(a), 0, .42 + .31 * math.sin(a)) for a in np.linspace(-1.9, 1.3, 15)], .018, c('brass'), 8)
        with at(T(s * 4.57, 1.15, 2.35), R(-90 * s)): quadring(0, 0, 1.3, .9, 0, .08, 'brass', .08); box((0, .01, 0), (1.3, .03, .9), c('paper')); prism_blob2(-.2, -.02, .05, .34, .24, 4 + s, 'hill1'); prism_blob2(.36, -.02, -.12, .16, .14, 9 + s, 'hill1')
    for x in (-2.4, 2.4): lampshade(x, 1.9, 2.75, 4.3, 'w14', .25)
def prism_flat_blob(x, y, z, a, b, sd, col): st.B.add([(x + a * math.cos(t) * (1 + .22 * math.sin(3 * t + sd)), y + b * math.sin(t) * (1 + .2 * math.sin(2 * t + sd)), z) for t in np.linspace(0, 2 * pi, 24, False)], [tuple(range(24))], c(col), None, False)
def prism_blob2(x, y, z, a, b, sd, col): Mu.prism_blob(x, y, z, a, b, sd, col)

# ------------------------------------------------------------------ the observatory: a round room under a dome with a slit in it
DR, DY, DW = 4.55, -.45, 2.05  # radius, its middle, height of the straight wall
def on_dome(az, el, k=1.):  # az from the north to the east in degrees, el: 0 at the top of the wall to 90
    a, e = math.radians(az), math.radians(el); q = DR * k * math.cos(e); return (q * math.sin(a), DY + q * math.cos(a), DW + 3.4 * k * math.sin(e))
SLIT = 15
def s_obs():
    box((0, .275, -.1), (9.8, 7.75, .2), c('floor')); box((0, -3.72, -.2), (9.8, .24, .42), c('stone2'))
    I.grid(lambda u, v: (DR * math.sin(math.radians(-104 + 208 * u)), DY + DR * math.cos(math.radians(-104 + 208 * u)), DW * v), 66, 2, c('sciw'))
    for z, h, q, k in ((.08, .16, .05, 'wood2'), (.86, .08, .06, 'brass'), (DW, .14, .10, 'brass')): tube([((DR - q * .4) * math.sin(a), DY + (DR - q * .4) * math.cos(a), z) for a in np.linspace(math.radians(-104), math.radians(104), 70)], [(q, h / 2)] * 70, c(k), 8, up=(0, 0, 1))
    I.grid(lambda u, v: ((DR - .02) * math.sin(math.radians(-104 + 208 * u)), DY + (DR - .02) * math.cos(math.radians(-104 + 208 * u)), .04 + .8 * v), 66, 2, c('offp'))
    for s in (-1, 1):  # the two halves of the dome, plate by plate
        I.grid(lambda u, v: on_dome(s * (SLIT + (104 - SLIT) * u), 78 * v), 13, 8, c('domew'), colf=lambda u, v: C['domew'] if (int(u * 12) + int(v * 7)) % 2 else C['domew2'])
        for k in range(7): az = s * (SLIT + (104 - SLIT) * k / 6); tube([on_dome(az, e, .992) for e in np.linspace(0, 78, 14)], .055 if k in (0, 6) else .035, c('brass' if k in (0, 6) else 'domep'), 8)
        for e in (26, 52, 78): tube([on_dome(s * (SLIT + (104 - SLIT) * t), e, .992) for t in np.linspace(0, 1, 18)], .035, c('domep'), 8)
        tube([(s * DR * math.sin(math.radians(104)), DY + DR * math.cos(math.radians(104)), z) for z in (0, DW)], .10, c('marble'), 14)
    box((0, -2.55, .010), (2.1, 2.1, .016), c('brass')); box((0, -2.55, .014), (1.9, 1.9, .024), c('w9')); ring_at(0, .9, 1.22, 1.32, .012, 'brass'); ring_at(0, .9, 0, 1.22, .010, 'w9')
    for k in range(8): a = k * pi / 4; st.B.add([(1.36 * math.cos(a - .09), .9 + 1.36 * math.sin(a - .09), .012), (1.36 * math.cos(a + .09), .9 + 1.36 * math.sin(a + .09), .012), (1.72 * math.cos(a), .9 + 1.72 * math.sin(a), .012)], [(0, 1, 2)], c('honey2' if k % 2 else 'w8'), None, False)
def slit(night):
    def f():
        I.grid(lambda u, v: on_dome(-SLIT - 3 + (2 * SLIT + 6) * u, 80 * v, 1.03), 9, 12, c('nightp' if night else 'dayp')); I.grid(lambda u, v: (1.35 * (2 * u - 1), 4.62, DW - .6 + 1.2 * v), 2, 2, c('nightp' if night else 'dayp'))
        if night:
            r = random.Random(3); [ball(on_dome(r.uniform(-SLIT, SLIT), r.uniform(4, 74), 1.022), r.uniform(.010, .032), c('lampy'), 6) for _ in range(46)]
    return f
def d_obs():
    r = random.Random(6)
    with at(T(0, .9, 0)):  # what the telescope stands on
        with fine(): lathe([(.52, 0), (.52, .10), (.40, .16), (.30, .22), (.26, .80), (.34, .86), (.34, .92), (.01, .92)], c('stone'), 40)
        for a in range(6): ball((.44 * math.cos(a * pi / 3), .44 * math.sin(a * pi / 3), .14), .03, c('brass'), 10)
    # the desk with the star log
    with at(T(-3.0, 1.95, 0), R(52)):
        table(0, 0, 1.7, .8, .86, 'offp'); box((0, -.02, .885), (.62, .42, .05), c('w9'))
        for s in (-1, 1): box((s * .15, -.02, .915), (.28, .38, .02), c('paper')); [tube([(s * .15 - .1, .10 - k * .06, .928), (s * .15 + .1, .10 - k * .06, .928)], .004, c('ink'), 4) for k in range(5)]
        with at(T(.62, .16, .86)): lathe([(.10, 0), (.10, .02), (.02, .04), (.015, .24)], c('brass'), 20); lathe([(.13, .20), (.05, .34), (.02, .35)], c('w7'), 22); ball((0, 0, .22), .05, c('lampy'), 12)
        with at(T(-.62, .12, .86)): lathe([(.13, 0), (.13, .03), (.02, .05), (.02, .14)], c('wood2'), 20); ball((0, 0, .32), .17, c('nightp'), 24); tube([(.20 * math.cos(a), 0, .32 + .20 * math.sin(a)) for a in np.linspace(-1.9, 1.3, 15)], .013, c('brass'), 8); [ball((.17 * math.cos(a) * math.cos(b), .17 * math.sin(a) * math.cos(b), .32 + .17 * math.sin(b)), .012, c('lampy'), 6) for a, b in ((r.uniform(0, 6.28), r.uniform(-1, 1)) for _ in range(20))]
    stool(-2.35, 1.35, .55)
    # a cot for long nights
    with at(T(2.95, 1.75, 0), R(-48)):
        for a in (-.85, .85): [tube([(a, b, 0), (a, b, .52 if a < 0 else .36)], .03, c('wood2'), 8) for b in (-.36, .36)]; box((a, 0, .34 if a > 0 else .44), (.06, .76, .12 if a > 0 else .22), c('wood2'))
        box((0, 0, .30), (1.75, .74, .10), c('wood')); box((0, 0, .39), (1.70, .72, .12), c('white')); box((.22, 0, .43), (1.30, .78, .10), c('wool')); [box((x, 0, .435), (.07, .785, .102), c('wool2')) for x in (-.2, .18, .56)]; ball((-.62, 0, .49), (.20, .30, .09), c('white'), 20)
    box((1.55, 3.45, .26), (.6, .45, .52), c('offp')); lathe2(1.55, 3.45, .52, [(.09, 0), (.10, .14), (.085, .14)], 'w7', 18)
    tube([(-1.62, 3.25, 0), (-1.62, 3.25, .02)], .16, c('steel2'), 20); lathe2(-1.62, 3.25, 0, [(.18, 0), (.18, .62), (.14, .68), (.06, .70)], 'camb', 24); tube(curve([(-1.62, 3.25, .68), (-1.62, 3.25, 1.2), (-1.62, 3.25, 1.55), (-1.62, 3.38, 1.68), (-1.62, 3.86, 1.68)], 5), .05, c('camb'), 12); st.B.push(T(-1.62, 3.77, 1.68) @ R(90, 'X')); lathe([(.05, -.02), (.10, -.02), (.10, .02), (.05, .03)], c('brass'), 20); st.B.pop(); box((-1.62, 3.06, .30), (.18, .03, .16), c('amber'))  # a small stove
    for s in (-1, 1): lampshade(s * 2.5, .6, 2.75, 4.3, 'w9', .22)
def mount(s):  # the head on top of the pillar, and how the tube lies on it: pointing north and up
    lathe([(.16 * s, 0), (.16 * s, .05 * s), (.09 * s, .08 * s), (.09 * s, .20 * s)], c('iron2'), 24); return T(0, 0, .34 * s) @ R(46, 'X')
def scope1():  # a brass one, y is along the tube
    M = mount(1.)
    for s in (-1, 1): box((s * .13, 0, .27), (.035, .10, .26), c('wood2'))
    with at(M, R(-90, 'X')):
        lathe([(.004, -.62), (.032, -.62), (.032, -.50), (.055, -.48), (.055, -.30), (.085, -.28), (.090, .60), (.112, .62), (.112, .80), (.100, .80), (.098, .70), (.004, .69)], c('brass'), 30)
        for z in (-.26, .10, .52): lathe([(.092, z), (.102, z + .01), (.102, z + .04), (.092, z + .05)], c('copperp'), 30)
        tube([(.13, 0, -.42), (.13, 0, -.05)], .022, c('camb'), 12); ball((.075, 0, -.40), .028, c('copperp'), 10)
def scope2():  # a big white one
    M = mount(1.5)
    for s in (-1, 1): box((s * .27, 0, .44), (.07, .22, .50), c('iron2')); disc_x(s * .30, 0, .52, .13, 'brass')
    with at(M, T(0, 0, .04), R(-90, 'X')):
        lathe([(.004, -1.02), (.050, -1.02), (.050, -.86), (.10, -.84), (.10, -.72), (.225, -.68), (.235, -.60), (.235, 1.30), (.262, 1.32), (.262, 1.62), (.240, 1.62), (.236, 1.40), (.004, 1.38)], c('scopew'), 40)
        for z in (-.62, -.12, .34, 1.26): lathe([(.236, z), (.254, z + .01), (.254, z + .07), (.236, z + .08)], c('brass'), 40)
        tube([(.0, .33, -.72), (.0, .33, .02)], .042, c('camb'), 14); [box((0, .27, z), (.03, .10, .03), c('brass')) for z in (-.55, -.15)]; tube([(.0, .33, .02), (.0, .33, .06)], .052, c('brass'), 14); ball((.12, 0, -.80), .040, c('brass'), 12); ball((-.12, 0, -.80), .040, c('brass'), 12)
        tube([(0, -.30, -.50), (0, -.30, -.20)], .09, c('iron2'), 18)
def disc_x(x, y, z, r, col):
    with at(T(x, y, z), R(90, 'Y')): lathe([(.004, -.03), (r, -.03), (r, .03), (.004, .03)], c(col), 26)
def skyframe():  # around a picture of the sky, same size as "sheet"
    for s in (-1, 1): box((s * .43, 0, 0), (.07, .06, .74), c('brass')); box((0, 0, s * .335), (.80, .06, .07), c('brass'))
    box((0, .02, 0), (.82, .02, .62), c('camb'))

ROOMS = [(globals()['s_' + n], globals()['d_' + n]) for n in NAMES]
