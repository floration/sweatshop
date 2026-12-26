# The palms: thick smooth leaves cut into a few broad lobes, like molded toys, on a trunk of rounded rings. Three of them, export.py hands them out in turn.
# Every corner has its own color (dark at the crown, light at the rims and tips), see paint()
import math, random
import numpy as np
from mathutils import Vector, Matrix, kdtree
import styles as st
from styles import C, hexc, curve
from items import kind
pi = math.pi
C.update({k: hexc(v) for k, v in dict(palml='57b533', palmt='b5804f').items()})
kind('palml', 'soft', 1.5, 'box', .50); kind('palmt', 'soft', .9, 'box', .22)
DARK, MID, LIGHT, UNDER, RIB = (hexc(q) for q in ('188163', '5ac949', '9fe551', '188163', 'bef790'))      # straight from src\palette.h
WOOD, WOOD2, GROOVE, NUT = (hexc(q) for q in ('dc936f', 'a86058', '7e3749', '8e4650'))
PAINT = []
mix = lambda a, b, t: a + (b - a) * min(1, max(0, t))
def add(V, cols, F, key): st.B.add([tuple(v) for v in V], F, C[key]); PAINT.extend((tuple(v), c) for v, c in zip(V, cols))
def paint(p):
    """the color of every corner: that of the nearest point the palm was built from"""
    t = kdtree.KDTree(len(PAINT)); [t.insert(v, i) for i, (v, _) in enumerate(PAINT)]; t.balance(); return np.array([PAINT[t.find(q)[1]][1] for q in p.tolist()])

def pipe(P, rad, cols, key, n):  # a round one, closed at both ends
    P = [Vector(p) for p in P]; V = []; K = []; F = []; m = len(P); u = Vector((0, 1, 0))
    for i, p in enumerate(P):
        t = (P[min(i + 1, m - 1)] - P[max(i - 1, 0)]).normalized(); u = (u - t * u.dot(t)).normalized(); w = t.cross(u)
        for k in range(n): a = 2 * pi * k / n; V.append(p + (u * math.cos(a) + w * math.sin(a)) * rad[i]); K.append(cols[i])
    F = [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for i in range(m - 1) for k in range(n)]; F += [tuple(range(n))[::-1], tuple(range((m - 1) * n, m * n))]; add(V, K, F, key)
def egg(c, r, col, low):
    V = [Vector(c) + Vector((0, 0, -r[2]))]; K = [low]; F = []; n = 14; m = 9
    for j in range(1, m):
        a = -pi / 2 + pi * j / m
        for i in range(n): b = 2 * pi * i / n; V.append(Vector(c) + Vector((r[0] * math.cos(a) * math.cos(b), r[1] * math.cos(a) * math.sin(b), r[2] * math.sin(a)))); K.append(mix(low, col, j / m * 1.3))
    V.append(Vector(c) + Vector((0, 0, r[2]))); K.append(col); at = lambda j, i: 1 + (j - 1) * n + i % n
    F = [(0, at(1, i + 1), at(1, i)) for i in range(n)] + [(at(j, i), at(j, i + 1), at(j + 1, i + 1), at(j + 1, i)) for j in range(1, m - 1) for i in range(n)] + [(len(V) - 1, at(m - 1, i), at(m - 1, i + 1)) for i in range(n)]; add(V, K, F, 'palmt')

def frond(c, yaw, e0, e1, L, W, roll, cuts):
    """one leaf from the crown c: it leaves at the angle e0 above the ground and bends over to e1 at the tip. cuts: where the lobes begin, 0 to 1"""
    m = 48; d = Vector((math.cos(yaw), math.sin(yaw), 0)); up = Vector((0, 0, 1)); side0 = Vector((-d.y, d.x, 0)); Q = [Vector(c)]; T_ = []
    for i in range(m + 1):
        e = math.radians(e0 + (e1 - e0) * (i / m) ** 1.15); T_.append(d * math.cos(e) + up * math.sin(e))
        if i < m: Q.append(Q[-1] + T_[-1] * (L / m))
    def rib(u):
        x = min(max(u, 0), 1) * m; i = min(int(x), m - 1); f = x - i; t = (T_[i] * (1 - f) + T_[i + 1] * f).normalized(); s = Matrix.Rotation(roll * u, 3, t) @ side0; return Q[i] * (1 - f) + Q[i + 1] * f, s, t.cross(s)
    wide = lambda u: W * 1.62 * (u + .015) ** .52 * max(0, 1 - u) ** .62
    na, nb = 8, 7; A = [.5 - .5 * math.cos(pi * i / na) for i in range(na + 1)]; Bs = [math.sin(pi / 2 * j / nb) for j in range(nb + 1)]
    for sg in (-1, 1):
        for q in range(len(cuts) - 1):
            u0, u1 = cuts[q], cuts[q + 1]; last = q == len(cuts) - 2; u0 += (.018 * sg if q else 0); u1 += 0 if last else .018 * sg; V = []; K = []; ix = {}; F = []
            for lower in (0, 1):
                for i, a in enumerate(A):
                    for j, b in enumerate(Bs):
                        rim = i in (0, na) or j == nb
                        if lower and rim and (0, i, j) in ix: ix[1, i, j] = ix[0, i, j]; continue
                        long_ = 1 - (0 if last else .20) * (1 - a) ** 1.5; v = b * long_; open_ = .30 * max(0, (v - .22) / .78) ** 1.1; x = .5 + (a - .5) * (1.04 - (open_ if not last else open_ * .5 * (a < .5))); u = u0 + (u1 - u0) * x; u = min(1, u + .26 * v * (1 - u))
                        p, s, n = rib(u); w = wide(u); e = 2 * a - 1; body = math.sqrt(max(0, 1 - e ** 4)) * math.sqrt(max(0, 1 - b ** 6)); th = .050 * (.55 + .45 * min(1, w / (W * .7)))
                        o = p + s * (sg * w * v) - n * (w * .50 * v * v) + n * ((th * body) * (1 if not lower else -.55)); ix[lower, i, j] = len(V); V.append(o)
                        g = .08 + .50 * u + .30 * v; k = mix(DARK, MID, g * 2) if g < .5 else mix(MID, LIGHT, (g - .5) * 1.5)
                        if lower: k = mix(UNDER, k, .35)
                        elif rim: k = mix(k, LIGHT, .50)
                        else: k = mix(k, DARK, .22 * abs(e) ** 3)      # a soft shade in the folds between the lobes
                        K.append(k)
            for lower in (0, 1):
                for i in range(na):
                    for j in range(nb): f = (ix[lower, i, j], ix[lower, i + 1, j], ix[lower, i + 1, j + 1], ix[lower, i, j + 1]); F.append(f if (sg > 0) != bool(lower) else f[::-1])
            add(V, K, F, 'palml')
    R = [rib(u) for u in np.linspace(0, .97, 22)]; pipe([p + n * .046 for p, s, n in R], [.044 * (1 - .60 * i / 21) for i in range(22)], [mix(MID, RIB, .25 + i / 12) for i in range(22)], 'palml', 8)

def palm(sd, lean, high, rings, fronds):
    def f():
        PAINT.clear(); g = random.Random(sd); P = curve([(0, 0, -.12), (lean * .10, 0, high * .28), (lean * .42, .02, high * .64), (lean, 0, high)], 24); n = len(P); pts = []; rad = []; cols = []; per = 6
        for i in range(rings * per + 1):   # every ring is a little barrel, widest near its top, with a groove under it
            x = i / (rings * per); q = x * (n - 1); k = min(int(q), n - 2); p = P[k] + (P[k + 1] - P[k]) * (q - k); w = (i % per) / per; groove = i % per == 0 and 0 < i < rings * per
            r = .165 + .070 * (1 - x) + .13 * math.exp(-x * 9); r *= .915 if groove else 1.0 + .055 * math.sin(pi * w ** .8); pts.append(p); rad.append(r); c = mix(WOOD2, WOOD, .25 + x * 1.1); cols.append(GROOVE if groove else mix(c, WOOD, w * .5))
        pipe(pts, rad, cols, 'palmt', 20); top = Vector(P[-1]); egg(top + Vector((0, 0, .02)), (.20, .20, .17), DARK, WOOD2)
        for k in range(4): a = k * 1.65 + sd; egg(top + Vector((math.cos(a) * .215, math.sin(a) * .215, -.135 - .03 * (k % 2))), (.125, .125, .145), mix(NUT, WOOD, .35), NUT)
        low = fronds - 3; crown = top + Vector((0, 0, .06))
        for i in range(low): frond(crown, 2 * pi * i / low + g.uniform(-.14, .14) + sd, g.uniform(26, 40), g.uniform(-82, -66), g.uniform(1.95, 2.2), g.uniform(.50, .56), g.uniform(-.25, .25), [.05, .20, .34, .48, .62, .77, 1.0])
        for i in range(3): frond(crown + Vector((0, 0, .06)), 2 * pi * (i + .5) / 3 + g.uniform(-.2, .2) + sd, g.uniform(60, 72), g.uniform(-42, -26), g.uniform(1.65, 1.9), g.uniform(.44, .50), g.uniform(-.25, .25), [.05, .22, .39, .56, .74, 1.0])
    f.paint = paint; return f
def models(): return dict(palm=palm(1, .72, 3.0, 11, 9), palm2=palm(4, .36, 2.65, 10, 8), palm3=palm(8, 1.05, 3.35, 12, 9))
def share(inst):
    """all palms are placed as 'palm', here they turn into the three kinds"""
    n = 0
    for i, q in enumerate(inst):
        if q[0] == 'palm': inst[i] = (('palm', 'palm2', 'palm3')[n % 3],) + tuple(q[1:]); n += 1
