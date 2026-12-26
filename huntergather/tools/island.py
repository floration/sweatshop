# What stands only on the starter island: the lighthouse, the keeper's locked chest and its key, and the gull that took the key.
# Everything looks to -y. Where they are is in layout() in export.py, what they do in src\chest.inc
import math, random
import numpy as np
import styles as st
from styles import C, hexc, T, R, S, curve
from items import ball, box, tube, lathe, prism, at, grid, kind
pi = math.pi
C.update({k: hexc(v) for k, v in dict(lhw='f7f0de', lhr='cf4c34', lhs='b9ae9c', lhd='3f7f8c', ironk='3a3c44', chestw='8a5a34', chestd='6a4226', chestin='3a261a', plush='7a2f3c', nestt='7a5a3a', nestu='9a7850', gullw='fbf8f0', gullg='a3adb8', gullk='33353c', beak='f0a32e').items()})
kind('lhw lhr', 'plaster', 2.4, 'box', .05); kind('lhs', 'blocks', 1.7, 'box', 0); kind('lhd', 'shingle', 1.0, 'box', .15); kind('ironk', 'soft', .6, 'box', .45); kind('chestw chestd', 'planks', .9, 'box', .1); kind('chestin plush', 'cloth', .9, 'box', 0); kind('nestt nestu', 'bark', .5, 'uv', 0); kind('gullw gullg gullk beak', 'soft', .5, 'box', .1)

TOP = 8.6      # the floor of the gallery
def radius(z): return 1.72 - .60 * min(1, max(0, z / TOP)) ** .8
def lighthouse():
    # the foot: a round of stone blocks with two steps to the door
    lathe([(2.35, -.9), (2.30, .30), (2.24, .38), (1.6, .40)], C['lhs'], 40); box((0, -2.42, .10), (1.5, .62, .24), C['stone2']); box((0, -2.18, .22), (1.3, .5, .28), C['stone'])
    # the tower: every row of faces climbs around it once, so the edge of the painted band is a clean line
    P, M, n, z0, z1 = 3.05, 8, 48, .38, TOP - .28; rows = int(M * ((z1 - z0) / P + 1)) + 2; V = []
    for j in range(rows + 1):
        for i in range(n + 1): u = i / n; z = min(z1, max(z0, z0 + (j / M + u - 1) * P)); r = radius(z); V.append((r * math.cos(2 * pi * u), r * math.sin(2 * pi * u), z))
    F = []; col = []
    for j in range(rows):
        for i in range(n):
            q = (j * (n + 1) + i, j * (n + 1) + i + 1, (j + 1) * (n + 1) + i + 1, (j + 1) * (n + 1) + i); zz = [V[k][2] for k in q]
            if max(zz) - min(zz) < 1e-5 or (zz[3] - zz[0] < 1e-5 and zz[2] - zz[1] < 1e-5): continue
            F.append(q); col.append(C['lhr'] if j % M < 3 else C['lhw'])
    st.B.add(V, F, np.array(col))
    # the door in a stone frame, set into the round wall
    r = radius(1.); box((0, -r + .02, 1.36), (1.30, .46, 1.96), C['stone2']); box((0, -r - .20, 1.30), (.92, .10, 1.72), C['door']); box((0, -r - .06, 2.40), (1.56, .56, .16), C['stone']); [box((x, -r - .255, 1.30), (.05, .02, 1.60), C['door'] * .72) for x in (-.23, 0, .23)]; ball((.32, -r - .28, 1.24), .055, C['gold'], 12)
    # a notice next to it
    a = math.radians(38); rr = radius(1.55)
    with at(R(38)): box((0, -rr - .03, 1.55), (.62, .10, .78), C['wood2']); box((0, -rr - .09, 1.55), (.50, .03, .64), C['white']); [box((-.02 * (k == 3), -rr - .108, 1.74 - k * .11), (.36 - .10 * (k == 3), .008, .028), C['gullk']) for k in range(4)]; ball((0, -rr - .11, 1.83), .026, C['redb'], 8)
    # windows that climb with the band
    for z, d in ((3.35, 25), (5.15, -40), (6.75, 30), (4.6, 150), (6.2, 215)):
        with at(R(d)): q = radius(z); box((0, -q + .02, z), (.62, .24, .92), C['stone2']); box((0, -q - .075, z), (.44, .08, .72), C['glass']); box((0, -q - .115, z), (.05, .03, .72), C['white']); box((0, -q - .115, z), (.44, .03, .05), C['white']); box((0, -q - .12, z - .48), (.74, .26, .09), C['stone'])
    # the gallery on its corbels, with a rail
    lathe([(radius(TOP) - .01, TOP - .72), (radius(TOP) + .06, TOP - .56), (1.44, TOP - .14), (1.76, TOP - .10), (1.78, TOP), (.6, TOP + .01)], C['stone'], 40)
    for k in range(16):
        a = 2 * pi * k / 16; tube([(1.66 * math.cos(a), 1.66 * math.sin(a), TOP - .02), (1.66 * math.cos(a), 1.66 * math.sin(a), TOP + .78)], .028, C['ironk'], 8)
    for z, w in ((TOP + .40, .020), (TOP + .78, .038)): tube([(1.66 * math.cos(a), 1.66 * math.sin(a), z) for a in np.linspace(0, 2 * pi, 49)], w, C['ironk'], 8)
    # the lantern: a low wall, eight panes between iron posts, the lamp inside, and a round roof with a fish on top
    lathe([(.98, TOP), (.98, TOP + .42), (1.04, TOP + .44), (1.04, TOP + .50), (.6, TOP + .52)], C['lhr'], 40); lathe([(.90, TOP + .50), (.90, TOP + 1.72)], C['glass'], 8, smooth=False)
    for k in range(8): a = 2 * pi * k / 8; tube([(.915 * math.cos(a), .915 * math.sin(a), TOP + .48), (.915 * math.cos(a), .915 * math.sin(a), TOP + 1.76)], .036, C['ironk'], 8)
    lathe([(.80, TOP + 1.70), (1.16, TOP + 1.70), (1.20, TOP + 1.78), (1.02, TOP + 1.98), (.72, TOP + 2.28), (.34, TOP + 2.50), (.10, TOP + 2.58)], C['lhd'], 40); ball((0, 0, TOP + 2.66), (.13, .13, .12), C['gold'], 16); tube([(0, 0, TOP + 2.70), (0, 0, TOP + 3.42)], .024, C['ironk'], 8)
    with at(T(0, 0, TOP + 3.30), R(25)): prism([(-.46, -.02), (-.30, .10), (-.06, .15), (.16, .09), (.30, .02), (.50, .16), (.46, 0), (.50, -.16), (.30, -.02), (.16, -.09), (-.06, -.14), (-.30, -.10)], .035, C['gold'])
LAMP = TOP + 1.12      # the middle of the light

# ------------------------------------------------------------------ the chest: 1.1 wide, .68 deep. The lid hangs from its hinge at the back
W2, D2, H = .55, .34, .46
def chest():
    for s in (-1, 1): box((0, s * (D2 - .03), H / 2 + .03), (2 * W2, .06, H), C['chestw']); box((s * (W2 - .03), 0, H / 2 + .03), (.06, 2 * D2 - .06, H), C['chestw'])
    box((0, 0, .06), (2 * W2 - .04, 2 * D2 - .04, .06), C['chestd']); box((0, 0, .21), (2 * W2 - .12, 2 * D2 - .12, .02), C['plush'])      # lined with old cloth
    [box((0, s * (D2 - .064), .36), (2 * W2 - .12, .010, .28), C['chestin']) for s in (-1, 1)]; [box((s * (W2 - .064), 0, .36), (.010, 2 * D2 - .12, .28), C['chestin']) for s in (-1, 1)]
    for x in (-.38, .38): box((x, -D2 - .012, H / 2 + .03), (.085, .03, H + .01), C['ironk']); box((x, D2 + .012, H / 2 + .03), (.085, .03, H + .01), C['ironk']); [ball((x, -D2 - .030, z), .018, C['iron2'], 8) for z in (.12, .27, .42)]
    for s in (-1, 1):
        for y in (-1, 1): box((s * (W2 - .035), y * (D2 - .035), .05), (.12, .12, .11), C['ironk'])      # feet
        box((s * (W2 + .012), 0, .30), (.025, .20, .06), C['ironk']); tube(curve([(s * (W2 + .02), -.08, .30), (s * (W2 + .075), -.07, .23), (s * (W2 + .075), .07, .23), (s * (W2 + .02), .08, .30)], 4), .017, C['iron2'], 8)
    box((0, -D2 - .018, .37), (.20, .035, .22), C['brass']); ball((0, -D2 - .038, .39), (.026, .010, .026), C['gullk'], 12); box((0, -D2 - .038, .345), (.018, .012, .06), C['gullk'])      # the keyhole
    [tube([(x - .05, D2 + .02, H + .03), (x + .05, D2 + .02, H + .03)], .024, C['iron2'], 8) for x in (-.38, .38)]
def lid():
    """turns around the x axis at the hinge, which is its origin"""
    k = .80; ang = np.linspace(0, pi, 15); out = lambda e: [(-(D2 + D2 * math.cos(a) * e), k * D2 * math.sin(a) * e + .012) for a in ang]; o, i = out(1.), out(.86)
    n = len(ang)
    for x0, x1, a, b, c in ((-W2, W2, 1., .86, 'chestw'), (-.425, -.335, 1.045, .99, 'ironk'), (.335, .425, 1.045, .99, 'ironk'), (-W2 - .012, -W2 + .05, 1.04, .84, 'ironk'), (W2 - .05, W2 + .012, 1.04, .84, 'ironk')):
        A, Bq = out(a), out(b); V = [(x, y, z) for x in (x0, x1) for y, z in A] + [(x, y, z) for x in (x0, x1) for y, z in Bq]
        st.B.add(V, [(j, j + 1, n + j + 1, n + j) for j in range(n - 1)], C[c]); st.B.add(V, [(2 * n + j + 1, 2 * n + j, 3 * n + j, 3 * n + j + 1) for j in range(n - 1)], C['chestin'] if c == 'chestw' else C[c])
        for s, e in ((0, 1), (n, -1)): st.B.add(V, [(s + j, 2 * n + s + j, 2 * n + s + j + 1, s + j + 1)[::e] for j in range(n - 1)], C[c], None, False)
        st.B.add(V, [(0, n, 3 * n, 2 * n), (n - 1, 3 * n - 1, 4 * n - 1, 2 * n - 1)], C[c], None, False)
    for x in (-W2 + .03, W2 - .03):      # the round ends
        F = [(x + s * .03, y, z) for s in (-1, 1) for y, z in out(.97)]; st.B.add(F, [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(j + 1, j, n + j, n + j + 1) for j in range(n - 1)] + [(0, n - 1, 2 * n - 1, n)], C['chestd'], None, False)
    box((0, -2 * D2 - .020, .02), (.11, .035, .15), C['brass'])      # the hasp
def key():
    """lies flat, the ring to the left"""
    tube([(-.17 + .085 * math.cos(a), .085 * math.sin(a), .024) for a in np.linspace(0, 2 * pi, 25)], .020, C['brass'], 10); [ball((-.17 + .085 * math.cos(a), .085 * math.sin(a), .024), .030, C['brass'], 10) for a in (pi / 2, pi, -pi / 2)]
    tube([(-.085, 0, .024), (.27, 0, .024)], .019, C['brass'], 10); ball((-.06, 0, .024), .032, C['brass'], 12); ball((.27, 0, .024), .023, C['brass'], 10); box((.20, -.050, .024), (.040, .085, .022), C['brass']); box((.255, -.040, .024), (.030, .065, .022), C['brass'])
    tube(curve([(-.25, .0, .03), (-.31, .05, .05), (-.36, .02, .02), (-.41, .06, .015)], 5), .011, C['lhr'], 6); tube(curve([(-.25, .0, .03), (-.30, -.05, .05), (-.34, -.03, .02), (-.39, -.07, .015)], 5), .011, C['lhr'], 6)      # a bit of red string

# ------------------------------------------------------------------ the nest, and who sits in it
def nest():
    g = random.Random(4); lathe([(.01, -.16), (.22, -.15), (.36, -.03), (.42, .09), (.34, .10), (.22, .0), (.01, -.03)], C['nestt'], 22)
    def out(z): return .22 + .14 * (z + .15) / .12 if z < -.03 else .36 + .06 * min(1., (z + .03) / .12)      # how wide the bowl is there, so that every stick lies on it
    for i in range(84):
        a = g.uniform(0, 2 * pi); z = g.uniform(-.12, .09); d = g.uniform(.6, 1.1); q = g.uniform(-.03, .03); P = []
        for k in range(6): u = k / 5; b = a + d * u; h = max(-.13, min(.10, z + q * u)); r = out(h) + .004 + .012 * (i % 3); P.append((r * math.cos(b), r * math.sin(b), h))
        tube(P, [.016, .017, .017, .016, .013, .009], C['nestt' if i % 2 else 'nestu'], 5)
def gull():
    ball((0, .02, .17), (.145, .25, .135), C['gullw'], 26); lathe_n = [(0, -.10, .22, .115), (0, -.135, .255, .102), (0, -.165, .29, .092), (0, -.185, .325, .084), (0, -.20, .355, .080)]; [ball(p[:3], (p[3], p[3] * 1.05, p[3]), C['gullw'], 20) for p in lathe_n]; ball((0, -.21, .385), (.082, .090, .078), C['gullw'], 22); tube([(0, -.28, .378), (0, -.345, .366), (0, -.375, .345)], [.026, .020, .006], C['beak'], 10)
    for s in (-1, 1): ball((s * .068, -.245, .405), .0145, C['gullk'], 10); ball((s * .112, .05, .19), (.050, .215, .095), C['gullg'], 20); tube([(s * .105, .19, .19), (s * .070, .33, .205), (s * .045, .41, .215)], [.036, .024, .005], C['gullk'], 8)
    prism_flat = [(-.06, .22, .17), (.06, .22, .17), (.085, .37, .19), (-.085, .37, .19)]; st.B.add([(x, y, z + e) for e in (.012, -.012) for x, y, z in prism_flat], [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], C['gullw'], None, False)
def models(): return dict(lighthouse=(lighthouse, 1.2), chest=(chest, .5), chestlid=(lid, .3), chestkey=(key, 0), nest=(nest, .5), gull=(gull, .4))
