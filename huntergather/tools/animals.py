# The animals of step 5: one four-legged builder with different numbers. In the wild they are a body and four legs that swing round their hips
# (a_<name>_b, _f, _h); in the museum they stand still on a wooden stand, made by the taxidermist from the measurements.
# They face -y, are about 1.2 long and get scaled in the game (sizes: src\places.h). Bodies are put together from balls and tubes, melted into
# one smooth skin (melt), and then the markings are cut into that skin with clean edges (paint).
import math, random
import numpy as np
import bpy
import styles as st, wii as W, items as I
from styles import C, hexc, T, R, S, curve
from mathutils import Vector
from items import ball, box, tube, lathe, prism, at, leafy, kind
pi = math.pi
C.update({k: hexc(v) for k, v in dict(fur_fox='c9622a', fur_foxw='f3e7d6', fur_dark='3a2620', fur_fen='e2be88', fur_fenw='f8ecd6', fur_jag='d99a3e', fur_jagw='f4e2bf', fur_jagd='b9762a', fur_bear='efe9da', fur_bear2='ddd3bd', fur_goat='8f8578', fur_goat2='c9bfae', nosek='201a1c', hornk='5a4a3a', earp='c98a80').items()})
kind('fur_fox fur_foxw fur_dark fur_fen fur_fenw fur_jag fur_jagw fur_jagd fur_bear fur_bear2 fur_goat fur_goat2', 'cloth', .45, 'box', 0); kind('nosek', 'soft', .3, 'box', .6); kind('hornk', 'bark', .3, 'uv', .2); kind('earp', 'soft', .4, 'box', 0)
NAMES = ['fox', 'fennec', 'jaguar', 'polarbear', 'goat']
# hip: how high the legs are fixed. chest, belly, rump: half width and half height. neck: where the head sits, seen from the shoulder. head: size. snout: length, thickness. paw: size
D = dict(
    fox=dict(hip=.44, chest=(.115, .145), belly=(.090, .108), rump=(.100, .122), neck=(-.17, .17), nr=.082, head=.105, snout=(.17, .046), leg=.040, paw=.046, tail='brush', ear=(.075, .17, 24), c=('fur_fox', 'fur_foxw'), sock='fur_dark', eye='coin'),
    fennec=dict(hip=.36, chest=(.110, .130), belly=(.090, .104), rump=(.102, .118), neck=(-.13, .17), nr=.076, head=.118, snout=(.125, .036), leg=.034, paw=.040, tail='brush', ear=(.115, .33, 30), c=('fur_fen', 'fur_fenw'), sock='fur_fenw', eye='seed'),
    jaguar=dict(hip=.42, chest=(.150, .180), belly=(.130, .145), rump=(.140, .165), neck=(-.17, .10), nr=.120, head=.140, snout=(.085, .070), leg=.060, paw=.070, tail='long', ear=(.055, .070, 38), c=('fur_jag', 'fur_jagw'), sock=None, eye='coin', pat=True),
    polarbear=dict(hip=.42, chest=(.180, .200), belly=(.195, .205), rump=(.205, .215), neck=(-.25, .06), nr=.130, head=.128, snout=(.150, .062), leg=.082, paw=.092, tail='stub', ear=(.042, .046, 44), c=('fur_bear', 'fur_bear2'), sock=None, eye='black'),
    goat=dict(hip=.50, chest=(.135, .180), belly=(.142, .158), rump=(.125, .155), neck=(-.15, .25), nr=.090, head=.100, snout=(.170, .058), leg=.040, paw=.044, tail='stub', ear=(.045, .120, 78), c=('fur_goat', 'fur_goat2'), sock='fur_goat2', eye='coin2', horns=True))
FY, HY = -.30, .36      # where the front and the hind legs are fixed
def eyeat(d, s): r = d['head']; return Vector((s * r * .84, -r * .74, r * .30) if d.get('horns') else (s * r * .56, -r * .86, r * .22))
def side(d, k): return d['chest' if k else 'rump'][0] * .62

# ------------------------------------------------------------------ one skin
def melt(build, vox=.0125, soft=7, keep=.34):
    old = st.B; st.B = type(old)(); seg = st.seg; st.seg = lambda q: q; build(); b = st.B; st.B = old; st.seg = seg
    me = bpy.data.meshes.new('melt'); me.from_pydata(np.concatenate(b.v).tolist(), [], b.f); ob = bpy.data.objects.new('melt', me); bpy.context.scene.collection.objects.link(ob)
    m = ob.modifiers.new('a', 'REMESH'); m.mode = 'VOXEL'; m.voxel_size = vox; m.adaptivity = 0; m = ob.modifiers.new('b', 'SMOOTH'); m.factor = .5; m.iterations = soft; m = ob.modifiers.new('c', 'DECIMATE'); m.ratio = keep; ob.modifiers.new('d', 'TRIANGULATE')
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); q = ev.to_mesh(); V = np.array([v.co[:] for v in q.vertices], float); F = [tuple(p.vertices) for p in q.polygons]; ev.to_mesh_clear(); bpy.data.objects.remove(ob); bpy.data.meshes.remove(me); return V, F
def paint(V, F, base, rules):
    """rules: (function that is above 0 where the color goes, color), the later ones on top. Triangles on an edge are cut in two."""
    V = [tuple(v) for v in V]; tris = [(f, base) for f in F]
    for g, col in rules:
        d = [g(v) for v in V]; d = [1e-5 if abs(x) < 1e-3 else x for x in d]; new = {}; out = []
        def mid(i, j):
            k = (min(i, j), max(i, j))
            if k not in new: t = d[k[0]] / (d[k[0]] - d[k[1]]); a, b = V[k[0]], V[k[1]]; V.append(tuple(a[c] + (b[c] - a[c]) * t for c in range(3))); new[k] = len(V) - 1
            return new[k]
        for f, c in tris:
            s = [d[i] > 0 for i in f]
            if all(s): out.append((f, col)); continue
            if not any(s) or c == col: out.append((f, c)); continue
            k = s.index(sum(s) == 1); a, b, e = f[k], f[(k + 1) % 3], f[(k + 2) % 3]; p, q = mid(a, b), mid(a, e); one, two = (col, c) if s[k] else (c, col); out += [((a, p, q), one), ((p, b, e), two), ((p, e, q), two)]
        tris = out
    st.B.add(V, [f for f, c in tris], np.array([C[c] for f, c in tris]))
def dots(V, gap, r, sd, ok):  # spots a little apart from each other, somewhere on the skin
    g = random.Random(sd); P = []
    for i in g.sample(range(len(V)), len(V)):
        v = V[i]
        if ok(v) and all((v[0] - p[0]) ** 2 + (v[1] - p[1]) ** 2 + (v[2] - p[2]) ** 2 > (gap * p[4]) ** 2 for p in P): s = ok(v); P.append((v[0], v[1], v[2], r * s * g.uniform(.75, 1.15), s, g.uniform(0, 6)))
    return lambda k: lambda v: max(p[3] * k * (1 + .16 * math.sin(p[5] + 60 * v[1] + 45 * v[2])) - math.dist(v, p[:3]) for p in P if k == 1 or p[4] == 1)

# ------------------------------------------------------------------ the parts. z = 0 is the ground, the feet stand on it
def headat(d): return Vector((0, -.40 + d['neck'][0], d['hip'] + .08 + d['neck'][1]))
def body(n):
    d = D[n]; h = d['hip']; P = []; Rr = []; big = n in ('jaguar', 'polarbear')
    for y in np.linspace(.47, -.40, 30):
        t = (.47 - y) / .87; w = [np.interp(t, [0, .10, .25, .5, .80, .93, 1], [d['rump'][k] * .5, d['rump'][k] * .86, d['rump'][k], d['belly'][k], d['chest'][k], d['chest'][k] * .86, d['chest'][k] * .55]) for k in (0, 1)]; P.append((0, y, h + .035 + .02 * math.sin(t * 5) + (.03 if n == 'polarbear' else 0) * math.sin(t * pi))); Rr.append(tuple(w))
    tube(P, Rr, C['fur_fox'], 34); r = d['leg']; hc = headat(d); ny, nz = d['neck']
    for s in (-1, 1): ball((s * side(d, 1) * 1.02, FY + .015, h - .005), (r * 1.62, r * 2.0, r * 2.5), C['fur_fox'], 20); ball((s * side(d, 0) * 1.02, HY - .02, h - .01), (r * 1.80, r * 2.55, r * 2.7), C['fur_fox'], 20)
    Q = curve([(0, -.20, h + .045), (0, -.35 + ny * .30, h + .06 + nz * .42), tuple(hc + Vector((0, .015, -.01)))], 7); m = len(Q); cap = lambda i, k: d['chest'][k] * (.62 + .9 * i / m); tube(Q, [(min(d['nr'] * (1.42 - .50 * i / m), cap(i, 0)), min(d['nr'] * (1.60 - .62 * i / m), cap(i, 1))) for i in range(m)], C['fur_fox'], 26)
    r = d['head']; sl, sr = d['snout']; a = r * .80; wide = 1.22 if big else 1.0
    with at(T(*hc)):
        ball((0, 0, 0), (r, r * 1.12, r * .96), C['fur_fox'], 32); Q = curve([(0, -a * .4, -r * .16), (0, -a - sl * .35, -r * .30), (0, -a - sl, -r * .36)], 6); m = len(Q); tube(Q, [(sr * wide * (1.85 - .92 * min(1, i / m * 1.15)), sr * (1.62 - .72 * min(1, i / m * 1.15))) for i in range(m)], C['fur_fox'], 24); ball(tuple(Q[-1]), (sr * wide * .98, sr * .80, sr * .94), C['fur_fox'], 18)
        for s in (-1, 1): ball((s * r * .48, -r * .55, -r * .28), (r * .42, r * .42, r * .38), C['fur_fox'], 16)
    z = h + .06
    if d['tail'] == 'brush': Q = curve([(0, .40, z), (0, .60, z - .03), (0, .84, z - .13), (0, 1.06, z - .16), (0, 1.18, z - .12)], 6); m = len(Q); tube(Q, [np.interp(i / m, [0, .12, .3, .65, .85, 1], [.050, .046, .062, .104, .080, .022]) for i in range(m)], C['fur_fox'], 20)
    elif d['tail'] == 'long': Q = curve([(0, .40, z), (0, .64, z - .10), (.03, .86, z - .26), (.06, 1.06, z - .24), (.05, 1.17, z - .13)], 7); m = len(Q); tube(Q, [.052 - .0004 * i for i in range(m)], C['fur_fox'], 14); ball(tuple(Q[-1]), .044, C['fur_fox'], 14)
    else: ball((0, .49, z + .01), (.055, .095, .050), C['fur_fox'], 16)
def limb(n, front):  # the hip is at (0, 0, hip)
    d = D[n]; h = d['hip']; r = d['leg']; g = h - d['paw'] * .55; up = r * (1.9 if front else 2.35); p = d['paw']
    with at(T(0, 0, h)):
        if front: P = [(0, .01, .05), (0, .015, -h * .22), (0, .03, -h * .50), (0, .005, -h * .74), (0, 0, -g)]; Q = [up * .80, up * .86, r * 1.38, r * 1.06, r * 1.04]
        else: P = [(0, .0, .05), (0, -.045, -h * .20), (0, -.015, -h * .44), (0, .070, -h * .64), (0, .02, -h * .84), (0, 0, -g)]; Q = [up * .86, up, r * 1.62, r * 1.12, r * 1.0, r * 1.04]
        P2 = curve(P, 5); m = len(P2); rr = [float(np.interp(i / 5, range(len(Q)), Q)) for i in range(m)]; tube(P2, [(a * .82, a) for a in rr], C['fur_fox'], 18, up=(0, 1, 0)); ball(tuple(P2[0]), (rr[0] * .82, rr[0], rr[0] * .8), C['fur_fox'], 16)
        if n != 'goat': ball((0, -p * .35, -h + p * .55), (p * .98, p * 1.30, p * .62), C['fur_fox'], 20)
def toes(n):
    d = D[n]; p = d['paw']; seg = st.seg; st.seg = lambda q: q; c = C[d['sock'] or d['c'][0]]
    if n == 'goat': [ball((s * p * .42, -p * .30, p * .52), (p * .46, p * .92, p * .53), C['nosek'], 14) for s in (-1, 1)]
    else:
        for k in (-1, 0, 1): ball((k * p * .54, -p * 1.24, p * .40), (p * .33, p * .46, p * .39), c, 12); (n in ('polarbear', 'jaguar')) and ball((k * p * .54, -p * 1.66, p * .34), (p * .10, p * .20, p * .10), C['nosek'], 8)
    st.seg = seg
def coat(n, V, legs):
    d = D[n]; h = d['hip']; low = d['c'][1]; hc = headat(d); r = d['head']; line = h - d['belly'][1] * .50; wave = lambda v: .010 * math.sin(v[1] * 31) + .006 * math.sin(v[1] * 57 + v[0] * 20); rules = []; nape = hc.y + r * .9
    if legs != 'only':
        w = d['chest'][0] * (.60 if legs else 1.4); rules.append((lambda v: min(line + wave(v) - v[2], w - abs(v[0]), (v[1] + .19) * .4, (.25 - v[1]) * .4, (v[2] - (h - d['chest'][1] - .10)) if legs else 1), low))
        if n != 'polarbear': rules.append((lambda v: min(hc.y + r * .75 - v[1] + (hc.z - v[2]) * .25, hc.z - r * (.42 if n != 'goat' else .75) + wave(v) - v[2], v[2] - (h + .02), v[1] + 3 if n != 'goat' else -.02 - (v[1] - hc.y - r)), low))      # the throat
        if n != 'polarbear': rules.append((lambda v: min(hc.y - r * .15 - v[1], hc.z - r * .26 + .25 * abs(v[0]) + (.0 if n != 'jaguar' else r * .10) - v[2]), low))      # around the mouth
        if d['tail'] == 'brush': rules.append((lambda v: v[1] - 1.02 - .012 * math.sin(v[0] * 60) - .012 * math.sin(v[2] * 70), low))
        if d['tail'] == 'long': rules += [((lambda v, y=y: .017 - abs(v[1] - y)), 'fur_dark') for y in (.72, .80, .88, .96, 1.04)] + [(lambda v: v[1] - 1.12, 'fur_dark')]
        if n == 'goat': rules.append((lambda v: min(.022 + .006 * math.sin(v[1] * 40) - abs(v[0]), v[2] - h - .10, v[1] + .36), 'fur_dark'))      # the line along its back
    if d['sock']: k = .50 if n == 'goat' else .46; rules.append((lambda v: h * k + .012 * math.sin(math.atan2(v[1], v[0] or 1e-6) * 3) - v[2] - (max(0, -v[1] - .55) + max(0, v[1] - .55)) * 9, d['sock']))
    if d.get('pat'):
        def ok(v):
            if v[2] < h * .10 or v[1] > .60: return 0
            if legs == 'only': return .55
            if v[1] < hc.y - r * .55 or (v[2] < line + .01 and abs(v[0]) < .10 and -.30 < v[1] < .42): return 0
            return .50 if v[1] < nape - .02 else .62 if v[2] < h * .55 else 1
        f = dots(V, .066, .027, 5, ok); rules.append((f(1), 'fur_dark')); legs != 'only' and rules.append((f(.50), 'fur_jagd'))
    return rules
def face(n):  # eyes, nose, mouth, ears, horns: everything that stays as it is
    d = D[n]; r = d['head']; sl, sr = d['snout']; a = r * .80; fur = C[d['c'][0]]; wide = 1.22 if n in ('jaguar', 'polarbear') else 1.0; seg = st.seg; st.seg = lambda q: q
    with at(T(*headat(d))):
        tip = Vector((0, -a - sl, -r * .36)); ball((0, tip[1] - sr * .56, tip[2] + sr * .40), (sr * .60, sr * .42, sr * .42), C['nosek'], 16)
        for s in (-1, 1):
            tube(curve([(0, tip[1] - sr * .72, tip[2] - sr * .02), (s * sr * .55, tip[1] - sr * .46, tip[2] - sr * .40), (s * sr * wide * .98, tip[1] + sl * .30, tip[2] - sr * .28)], 4), .0062, C['nosek'], 6)
            e = eyeat(d, s); ball(tuple(e), (r * .155, r * .10, r * .165), C[d['eye']], 16); ball(tuple(e + Vector((s * r * .015, -r * .062, 0))), (r * .100, r * .06, r * .125), C['black'], 12); ball(tuple(e + Vector((s * r * .0, -r * .115, r * .055))), r * .028, C['white'], 6)
            with at(T(s * r * .56, r * .10, r * .56), R(s * d['ear'][2], 'Y'), R(-6, 'X')):
                w, l, _ = d['ear']
                if n in ('jaguar', 'polarbear'): ball((0, 0, l * .45), (w, w * .46, l), fur, 18); ball((0, -w * .28, l * .50), (w * .62, w * .24, l * .66), C['earp'], 14)
                else: ear(w, l, fur, C['earp'] if n != 'fox' else C['fur_foxw'])
        if d.get('horns'):
            for s in (-1, 1): Q = curve([(s * .035, -.01, r * .70), (s * .055, .05, r * 1.9), (s * .10, .20, r * 2.75), (s * .16, .37, r * 2.55)], 7); m = len(Q); tube(Q, [(.040 + (.0035 if i % 2 else 0)) * (1 - i / (m - .9)) ** .7 + .001 for i in range(m)], C['hornk'], 14)
            tube(curve([(0, tip[1] + sl * .45, tip[2] - sr * .4), (0, tip[1] + sl * .40, tip[2] - sr * 1.7), (0, tip[1] + sl * .55, tip[2] - sr * 2.9)], 5), [.034 - .003 * i for i in range(11)], C['fur_goat2'], 10)
    st.seg = seg
def lids(n):  # over the eyes while it sleeps
    d = D[n]; r = d['head']; seg = st.seg; st.seg = lambda q: q
    with at(T(*headat(d))):
        for s in (-1, 1):
            e = eyeat(d, s); ball(tuple(e), (r * .185, r * .185, r * .20), C[d['c'][0]], 18)
            tube(curve([tuple(e + Vector((s * r * a, -math.sqrt(max(0, 1 - (a / .185) ** 2 - (b / .20) ** 2)) * r * .19, r * b))) for a, b in ((-.13, -.02), (-.05, -.07), (.05, -.07), (.13, -.02))], 4), r * .016, C['nosek'], 6)
    st.seg = seg
def ear(w, l, out, in_):  # a cupped leaf with a rounded back
    N, M = 8, 7; wide = lambda t: math.sin(pi * min(1, (.16 + .84 * t) ** .80)) ** .75 * (1 - .12 * t) + .02
    def shell(k, y0, deep, col, back):
        V = [(w * k * wide(j / M) * x, y0 + deep * (x * x * -1 + 1) * (1 - (j / M) ** 2), l * (.02 + (1.0 if back else .92) * j / M)) for j in range(M + 1) for x in np.linspace(-1, 1, N + 1)]; F = [(j * (N + 1) + i, j * (N + 1) + i + 1, (j + 1) * (N + 1) + i + 1, (j + 1) * (N + 1) + i) for j in range(M) for i in range(N)]; st.B.add(V, [f[::-1] for f in F] if back else F, col)
    shell(1, 0, .040 + w * .15, out, True); shell(1, 0, .016 + w * .10, in_, False)

# ------------------------------------------------------------------ the models
def fine(n): return dict(vox=.0125, soft=6, keep=1) if D[n].get('pat') else {}      # clean spots need small triangles
def trunk(n): V, F = melt(lambda: body(n), **fine(n)); paint(V, F, D[n]['c'][0], coat(n, V, False)); face(n)
def leg(n, front):
    """the hip is at the origin, the foot stands at z = -hip"""
    with at(T(0, 0, -D[n]['hip'])): V, F = melt(lambda: limb(n, front), .0105, 5, 1 if D[n].get('pat') else .42); paint(V, F, D[n]['c'][0], coat(n, V, 'only')); toes(n)
def stuffed(n):
    def f():
        d = D[n]; h = d['hip']; g = random.Random(len(n)); ball((0, .02, .10), (.36, .62, .045), C['rock' if n in ('goat', 'polarbear') else 'dirt2' if 'dirt2' in C else 'leaf'], 26, .10, 3, 4); lathe_oval(.42, .70, .10)
        for i in range(9): a = g.uniform(0, 6.28); x, y = .27 * math.cos(a), .02 + .50 * math.sin(a); n != 'polarbear' and leafy([(x, y, .10), (x * 1.05, y, .19), (x * 1.25, y * 1.05, .25)], .022, C['leaf2' if n != 'fennec' else 'bone2'])
        stance = [(T(s * side(d, front), FY if front else HY, h * math.cos(math.radians(a))), R(a, 'X'), T(0, 0, -h), front) for s, front, a in ((-1, 1, 11), (1, 1, -9), (-1, 0, -8), (1, 0, 10))]
        def all_():
            body(n)
            for a, b, c, front in stance:
                with at(a, b, c): limb(n, front)
        with at(T(0, 0, .128)):
            V, F = melt(all_, **(dict(fine(n), vox=.0150, soft=4) if fine(n) else {})); paint(V, F, d['c'][0], coat(n, V, True)); face(n)
            for a, b, c, front in stance:
                with at(a, b, c): toes(n)
    return f
def lathe_oval(a, b, h):
    n = 56; prof = [(.0, 0), (1, 0), (1.0, h * .30), (.95, h * .42), (.95, h * .80), (.90, h), (.0, h)]; V = [(r * a * math.cos(t), .02 + r * b * math.sin(t), z) for r, z in prof for t in np.linspace(0, 2 * pi, n, False)]; st.B.add(V, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(prof) - 1) for i in range(n)], C['walnut'])
