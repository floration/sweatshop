# A wing of the museum: a wide gallery straight through to the small room with the best piece (museum.py), and four rooms on each side of it.
# Walls between camera and curator get a hole cut into them while playing (src\peep.inc), so every one of them is a model of its own; so are the cases (halls.py),
# because not every room has three. src\galleries.h knows all these sizes, change both together. x to the east, y to the north, z up.
import math
import halls as Ha, museum as Mu
from styles import T, R, curve
from items import at
box, ball, tube, c = Ha.box, Ha.ball, Ha.tube, Mu.c
HX, HN, HS, HH, OPEN, LINTEL = 18.4, -3.75, -40.75, 5.2, 4.62, 4.05  # half its width, its north and south edge, its height; the way into the small room
D, ROWS, GX, GW, DOOR, DH = 8.6, 4, 11.72, 4.9, 1.8, 3.0  # how deep a room is, how many one behind the other, the middle of a room, the walls of the gallery, half a doorway, its height
BACK = [HN - D * k for k in range(ROWS)]  # the back walls of the rooms, from north to south

def shelf_(x, y, mat, trim):  # for one big piece, so one sees from the door what the room is about
    with at(T(x, y, 0)):
        Mu.disc(0, 0, 3.02, .98, .07, 'brass', 40); Mu.disc(0, -.07, 3.02, .89, .02, mat, 40); box((0, -.46, 2.28), (1.30, .92, .09), c(trim)); box((0, -.46, 2.225), (1.20, .84, .03), c('brass'))
        for s in (-1, 1): box((s * .44, -.10, 2.05), (.09, .20, .36), c(trim)); box((s * .44, -.28, 2.13), (.09, .40, .18), c(trim))
def column_(x, y, col, lamp):  # at the corners of the rooms, a model of its own as well
    box((x, y, .22), (.66, .66, .44), c('stone2')); box((x, y, Ha.HH / 2), (.46, .46, HH), c(col)); box((x, y, HH - .14), (.68, .68, .30), c(col)); box((x, y, 4.2), (.52, .52, .08), c('brass'))
    if lamp: tube(curve([(x, y - .23, 2.52), (x, y - .42, 2.48), (x, y - .46, 2.66)], 5), .022, c('brass'), 8); ball((x, y - .46, 2.80), .14, c('lampy'), 20); box((x, y - .24, 2.62), (.16, .06, .34), c('brass'))
def rug(x, y, w, d, mat): box((x, y, .006), (w, d, .012), c('brass')); box((x, y, .010), (w - .24, d - .24, .020), c(mat))
def hall_(i, name):
    wall, panel, floor, mat, trim, col = Ha.LOOK[name]; mid = (HN + HS) / 2; deep = HN - HS
    def f():
        box((0, mid, -.1), (2 * HX + .6, deep, .2), c(floor)); box((0, HS - .12, -.2), (2 * HX + .6, .24, .42), c('stone2'))
        box((0, mid, .008), (2.5, deep, .016), c('brass')); box((0, mid, .012), (2.26, deep, .024), c(mat))  # the carpet, straight through to the best piece
        side = (HX - OPEN) / 2; m = (HX + OPEN) / 2
        for s in (-1, 1):
            with at(T(s * m, HN, 0)): Ha.wall_(2 * side, wall, panel, trim)
            box((s * (OPEN + .10), HN - .02, LINTEL / 2), (.26, .46, LINTEL), c(col)); box((s * (OPEN + .10), HN - .04, .2), (.36, .56, .4), c('stone2'))
            box((s * (OPEN + .46), HN / 2 + 1.95, LINTEL / 2 + .1), (.3, 7.65 - HN - 3.75, LINTEL + .2), c(wall))  # closes what the low walls of the small room leave open
            with at(T(s * HX, mid, 0), R(-90 * s)): Ha.wall_(deep, wall, panel, trim)
            for y in BACK:
                Ha.flagcloth(s * HX, y - 4.6, -90 * s, mat, i); [Ha.post_(s * HX, y - d, col, -90 * s) for d in (2.7, 6.5)]
                rug(s * GX, y - 6.0, 7.8, 3.1, mat); box((s * (GW + 1.35), y - 4.3, .006), (2.7, 1.9, .012), c('brass')); box((s * (GW + 1.35), y - 4.3, .010), (2.7, 1.7, .020), c(mat))
            for x in (7.1, 16.3): Ha.flagcloth(s * x, HN, 0, mat, i)
            shelf_(s * GX, HN, mat, trim)
        box((0, HN + .15, (LINTEL + HH) / 2), (2 * OPEN + .1, .3, HH - LINTEL), c(wall)); box((0, HN + .08, HH + .06), (2 * OPEN + .1, .5, .12), c(trim)); box((0, HN - .02, LINTEL + .10), (2 * OPEN + .46, .46, .22), c(col))
        with at(T(0, HN, 0)): Mu.disc(0, -.0, 4.70, .50, .07, 'brass', 36); Mu.disc(0, -.07, 4.70, .43, .02, mat, 36)
        with at(T(0, HN - .13, 4.70)): Mu.brassed(*Mu.EMBLEM()[i], .60)
    return f
def between(i, name):  # the wall between two rooms; its middle is at 0, its front looks south
    wall, panel, floor, mat, trim, col = Ha.LOOK[name]
    def f():
        L = HX - GW - .20
        with at(T(0, -.15, 0)): Ha.wall_(L, wall, panel, trim); [Ha.flagcloth(x, 0, 0, mat, i) for x in (-4.6, 4.6)]; shelf_(0, 0, mat, trim)
    return f
def along(i, name):  # the wall along the gallery with the doorway in its middle. The gallery is on the side where x grows
    wall, panel, floor, mat, trim, col = Ha.LOOK[name]
    def f():
        E = D / 2 - .22; w = E - DOOR
        for s in (-1, 1):
            y = s * (DOOR + w / 2); box((0, y, HH / 2), (.3, w, HH), c(wall)); box((0, y, .10), (.40, w, .2), c(trim))
            if panel: box((0, y, .62), (.35, w, 1.24), c(panel)); box((0, y, 1.28), (.42, w, .09), c(trim))
            box((0, s * (DOOR + .09), DH / 2), (.46, .20, DH), c(trim))
        box((0, 0, (DH + HH) / 2), (.3, 2 * DOOR, HH - DH), c(wall)); box((0, 0, DH + .10), (.50, 2 * DOOR + .62, .22), c(trim)); box((0, 0, HH + .06), (.5, 2 * E, .12), c(trim))
        tube([(.10, 0, 4.10), (2.42, 0, 4.10)], .035, c('brass'), 10); ball((2.44, 0, 4.10), .06, c('brass'), 12); tube(curve([(.14, 0, 3.55), (.42, 0, 3.72), (.62, 0, 4.08)], 6), .022, c('brass'), 8)  # the sign hangs out into the gallery; the game writes on it
        for x in (.62, 2.18): tube([(x, 0, 4.10), (x, 0, 3.88)], .014, c('brass'), 6)
        box((1.40, 0, 3.56), (2.06, .07, .66), c(trim)); box((1.40, 0, 3.56), (1.94, .09, .54), c('paper'))
    return f
def bench(i, name):
    def f(): Ha.bench_(0, 0, 0, 'paper')
    return f
def urn(): Mu._urn(0, 0, .34, .62, 'clay'); Mu.fronds(0, 0, .56, 11, .95, .15, 'leaf2', 1.2, 7)
def models():
    o = {'gu': (urn, .3)}
    for i, n in enumerate(Mu.NAMES): o.update({'h_' + n: (hall_(i, n), 0), 'gp_' + n: (between(i, n), 0), 'gs_' + n: (along(i, n), 0), 'gb_' + n: (bench(i, n), .3), 'gc_' + n: (lambda n=n: column_(0, 0, Ha.LOOK[n][5], True), 0)})
    return o
def layout(q, X, name):
    q('h_' + name, X, 0)
    for s in (-1, 1):
        for y in BACK: q('gu', X + s * 17.6, y - 7.75, 40 * s + 10 * y)
        for y in BACK[1:]: q('gu', X + s * 4.05, y, 70 * s + 20 * y)
