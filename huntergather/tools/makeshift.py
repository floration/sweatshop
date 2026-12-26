# 2H: the marionette theater, but the props are household things at their real size.
# A puppet is about 19 cm tall, so 1 unit is 10 cm: popsicle stick 1.14, matchbox .53 x .36 x .15, toothpick .65, bottle cap .3
# Used by fishing.py (styles.req: "final fish 2H"). PROPS replaces the props of fishing.py, patch() those of styles.py and marionette.py
import math, random
import numpy as np
import styles as st
import marionette as M
from styles import T, R, S, C, hexc, sst, curve
from mathutils import Vector

pi = math.pi
P = {k: hexc(v) for k, v in dict(birch='e3c594', kraft='bd8f58', kraft2='a87a46', corr='cfa26a', tape='e9dcb4', ink='3a2c22', mred='c22a22', strike='5a3026', drawer='ece6d8', yellow='efbb2c', cream='f3e8cc', navy='24406e', teal='2c8580', tin='c6cacf', eraser='e58c8c', pencil='eeb02a', capg='2f8f4a', white='f4efe4', pink='e8709a', gold='f0b92e',
    scour='3c8b3c', sponge='f0cf4e', cork='c4935c', sugar='f7f4ee', pasta='edc562', swab='6e3f22', green='4d9c3e', dkgreen='2e6f34', wire='30302e', lamp='fbf3da', film='a8d4e6').items()}
FUZZ = []  # points, directions, length, color of every hair on pipe cleaners and swabs
rnd = random.Random(11)
def kd(k=None): st.B.kindnow = k
def box(c, s, col, k): kd(k); st.box(c, s, P[col] if isinstance(col, str) else col); kd()
def tube(q, r, col, k, n=10, **a): kd(k); st.tube(q, r, P[col], n, **a); kd()
def lathe(q, col, k, n=32, **a): kd(k); st.lathe(q, P[col], n, **a); kd()
def ball(c, r, col, k, n=20, *a, **b): kd(k); M.ORIG['ball'](c, r, P[col], n, *a, **b); kd()
def flat(poly, y, col, d=.006): kd('paper'); st.prism(poly, d, P[col], smooth=False) if y is None else (st.B.push(T(0, y, 0)), st.prism(poly, d, P[col]), st.B.pop()); kd()

# ------------------------------------------------------------------ the household things
def stick(L=1.14, w=.105, t=.022, stain=0.):
    """popsicle stick along x, lying on z = 0. stain is how much juice is left at one end"""
    r = w / 2; e = [r * (1 - math.cos(a)) for a in np.linspace(0, pi / 2, 9)]; xs = [-L / 2 + d for d in e] + list(np.linspace(-L / 2 + r, L / 2 - r, 14)[1:-1]) + [L / 2 - d for d in e[::-1]]; V = []; off = rnd.random() * 40
    for x in xs: d = min(r, L / 2 - abs(x)); h = max(.004, math.sqrt(max(0, r * r - (r - d) ** 2))); V += [(x, -h, 0), (x, h, 0), (x, h, t), (x, -h, t)]
    n = len(xs); F = [(i * 4 + k, i * 4 + (k + 1) % 4, i * 4 + 4 + (k + 1) % 4, i * 4 + 4 + k) for i in range(n - 1) for k in range(4)] + [(3, 2, 1, 0), tuple((n - 1) * 4 + k for k in range(4))]
    st.B.paint = lambda V: np.stack([1 - stain * sst(-.05, L * .32, V[:, 0]), V[:, 0] + off, V[:, 1]], 1); kd('birch'); st.B.add(V, F, P['birch'] * rnd.uniform(.66, 1.0), None, False); kd()
def match(L=.47, r=.019):
    box((0, 0, L / 2 - .02), (r * 2, r * 2, L - .04), 'birch', 'birch'); ball((0, 0, L - .025), (r * 1.55, r * 1.55, .052), 'mred', 'matt', 18, .05, 4)
def fishmark(): return [(.12 * math.cos(a) - .03, .062 * math.sin(a)) for a in np.linspace(.35, 2 * pi - .35, 18)] + [(.15, -.06), (.15, .06)]
def starmark(): return [((.095 if i % 2 == 0 else .042) * math.cos(a), (.095 if i % 2 == 0 else .042) * math.sin(a)) for i, a in enumerate(np.linspace(pi / 2, 2.5 * pi, 10, False))]
LABELS = [('yellow', 'mred', 'navy', fishmark), ('mred', 'cream', 'mred', starmark), ('teal', 'cream', 'navy', fishmark), ('navy', 'yellow', 'mred', starmark)]
def matchbox(i=0, out=0.):
    """length .53 along x, .15 thick along y, .36 high, standing on its striking strip"""
    a, b, c, mark = LABELS[i % 4]; B = st.B; box((0, 0, .18), (.53, .15, .36), 'cream', 'paper')
    for z in (.002, .358): box((0, 0, z), (.52, .125, .008), 'strike', 'matt')
    for s in (-1, 1):
        B.push(T(0, 0, .18) @ R(0 if s < 0 else 180)); box((0, -.0755, 0), (.522, .006, .35), a, 'paper'); box((0, -.079, 0), (.43, .006, .26), b, 'paper'); flat(mark(), -.084, c); box((0, -.0795, .148), (.44, .005, .018), b, 'paper'); box((0, -.0795, -.148), (.44, .005, .018), b, 'paper'); B.pop()
    if out:  # the drawer pulled out, its open side is the front
        x0 = .265; x1 = .265 + out; xc = (x0 + x1) / 2; box((xc, .058, .18), (out, .012, .33), 'drawer', 'paper'); box((x1, 0, .18), (.012, .128, .33), 'drawer', 'paper')
        for z in (.022, .338): box((xc, 0, z), (out, .128, .012), 'drawer', 'paper')
        for j in range(7): B.push(T(x1 - .02, .03 - .03 * (j % 2), .06 + j * .04) @ R(90, 'Y') @ T(0, 0, -.40)); match(.40, .015); B.pop()
    else: box((.262, 0, .18), (.014, .125, .325), 'drawer', 'paper'); box((-.262, 0, .18), (.014, .125, .325), 'drawer', 'paper')
def pencil(z0, z1, col='pencil', r=.052):
    """eraser on top"""
    lathe([(r, z0), (r, z1 - .19)], col, 'enamel', 6, smooth=False); q = []
    for i in range(7): z = z1 - .20 + .015 * i; q += [(r * (1.10 if i % 2 else 1.0), z)]
    lathe(q, 'tin', 'tin', 24); lathe([(r * .94, z1 - .11), (r * .94, z1 - .02), (r * .80, z1)], 'eraser', 'matt', 24)
def cap(col):
    n = 126; V = []; pr = [(.166, 0, .009), (.152, .028, .006), (.142, .052, 0), (.126, .061, 0), (.10, .058, 0)]
    for r, z, k in pr: V += [((r + k * math.cos(21 * a)) * math.cos(a), (r + k * math.cos(21 * a)) * math.sin(a), z) for a in np.linspace(0, 2 * pi, n, False)]
    F = [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(len(pr) - 1) for i in range(n)] + [tuple(range((len(pr) - 1) * n, len(pr) * n))]; kd('enamel'); st.B.add(V, F, P[col]); kd()
def button(r, col, holes=4):
    lathe([(r * .86, 0), (r, .010), (r, .026), (r * .92, .034), (r * .76, .032), (r * .68, .022)], col, 'enamel', 36); q = r * .26; H = [(q * math.cos(a), q * math.sin(a)) for a in np.linspace(pi / 4, 2.25 * pi, holes, False)]
    for x, y in H: lathe_at(x, y, .0215, r * .12)
    for i in range(holes // 2): a, b = H[i], H[i + holes // 2]; tube([(a[0], a[1], .02), (a[0] * .7, a[1] * .7, .032), (b[0] * .7, b[1] * .7, .032), (b[0], b[1], .02)], r * .055, 'cream', 'cloth', 6)
def lathe_at(x, y, z, r): st.B.push(T(x, y, z)); lathe([(r, 0), (r, .0015)], 'ink', 'matt', 14); st.B.pop()
def spool(h, r, col):
    lathe([(r, 0), (r, h * .10), (r * .72, h * .17)], 'birch', 'birch', 34); lathe([(r * .72, h * .83), (r, h * .90), (r, h)], 'birch', 'birch', 34); lathe([(r * .6, h * .15), (r * .86, h * .17), (r * .90, h * .3), (r * .90, h * .7), (r * .86, h * .83), (r * .6, h * .85)], col, 'thread', 34)
def cork(h=.45, r=.13): lathe([(r * .92, 0), (r, .02), (r * .98, h * .5), (r, h - .02), (r * .92, h)], 'cork', 'cork', 26)
def fuzz(p, d, ln, col):
    m = np.array(st.B.m[-1]); p = np.asarray(p) @ m[:3, :3].T + m[:3, 3]; d = np.asarray(d) @ m[:3, :3].T; d /= np.maximum(np.linalg.norm(d, axis=1), 1e-6)[:, None]; k = abs(np.linalg.det(m[:3, :3])) ** (1 / 3); FUZZ.append((p, d, np.full(len(p), ln * k), np.tile(col, (len(p), 1))))
def cleaner(q, col, r=.034, per=520):
    """pipe cleaner: a wire with fuzz twisted around it"""
    tube(q, .006, 'dkgreen', 'matt', 6); q = np.array([tuple(a) for a in q]); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]); n = int(per * s[-1] / .3); g = np.random.default_rng(len(FUZZ)); t = g.random(n) * s[-1]; p = np.stack([np.interp(t, s, q[:, i]) for i in range(3)], 1); fuzz(p, g.normal(0, 1, (n, 3)) + [0, 0, .25], r, P[col])

def cut(poly, col, y=0, th=.07, mid0=None, k=.6, light=(-.25, .35), edge='corr'):
    """a shape cut from corrugated cardboard, the flutes show on the edge. or from a kitchen sponge"""
    if np.allclose(col, C['bark']): return corks(max(p[1] for p in poly))
    B = st.B; Q = np.array(poly, float); c = Q.mean(0) if mid0 is None else np.array(mid0, float); n = len(Q); rho = (.001, .3, .55, .75, .9, 1.); V = []; A = []; ext = np.ptp(Q, axis=0) / 2
    for q in rho:
        for p in Q: v = c + (p - c) * q; V.append((v[0], y - th / 2, v[1])); A.append((1 - k * q ** 2.6 + .30 * float(np.dot((v - c) / ext, light)), 0, 0))
    F = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(rho) - 1) for i in range(n)]; f = F[-1]; flip = np.cross(np.subtract(V[f[1]], V[f[0]]), np.subtract(V[f[2]], V[f[0]]))[1] > 0; F = [f[::-1] for f in F] if flip else F
    B.paint = lambda _: np.array(A); edge == 'sponge' and kd('scour'); B.add(V, F, col, None, False); kd(); u = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.concatenate([Q, Q[:1]]), axis=0), axis=1))]); Z = np.concatenate([Q, Q[:1]]); m = n + 1; ys = (y - th / 2, y + th / 2)
    if edge == 'sponge': ys = (y - th / 2 + .07, y + th / 2); W = [(p[0], a, p[1]) for a in (y - th / 2, ys[0]) for p in Z]; G = [(i, i + m, i + 1 + m, i + 1) for i in range(n)]; kd('scour'); B.add(W, G if flip else [f[::-1] for f in G], col, None, False)
    E = [(p[0], a, p[1]) for a in ys for p in Z]; G = [(i, i + m, i + 1 + m, i + 1) for i in range(n)]; G = G if flip else [f[::-1] for f in G]; B.paint = lambda _: np.array([(1, a, b) for b in (0, 1) for a in u]); kd(edge); B.add(E, G, P[edge], None, False)
    kd('sponge' if edge == 'sponge' else 'kraft'); K = [(p[0], ys[1], p[1]) for p in Q]; B.add(K, [tuple(range(n))[::-1] if not flip else tuple(range(n))], P['sponge' if edge == 'sponge' else 'kraft'], None, False); kd()
def corks(top):
    z = 0.; i = 0
    while z < top - .2: st.B.push(T(.02 * math.sin(i * 2.4), .02 * math.cos(i * 1.7), z) @ R(i * 50)); cork(.42, .165); st.B.pop(); z += .415; i += 1
def slab(x, y, z, w, d, t, col='kraft'):
    """a sheet of cardboard lying flat, flutes on the front edge"""
    box((x, y, z), (w, d, t), col, 'kraft'); a = y - d / 2 - .002; st.B.paint = lambda V: np.array([(1, 0, 0), (1, w, 0), (1, w, 1), (1, 0, 1)]); kd('corr'); st.B.add([(x - w / 2, a, z - t / 2), (x + w / 2, a, z - t / 2), (x + w / 2, a, z + t / 2), (x - w / 2, a, z + t / 2)], [(0, 1, 2, 3)], P['corr'], None, False); kd()
def arrows(x, y, z, s=1.):  # this side up
    st.B.push(T(x, y, z) @ S(s))
    for dx in (-.17, .17): st.B.push(T(dx, 0, 0)); flat([(-.045, 0), (.045, 0), (.045, .22), (.12, .22), (0, .40), (-.12, .22), (-.045, .22)], 0., 'ink'); st.B.pop()
    box((0, 0, -.06), (.56, .006, .035), 'ink', 'paper'); st.B.pop()

# ------------------------------------------------------------------ the props of the town
def bench():
    B = st.B
    for i, x in enumerate((-.40, .40)): B.push(T(x, 0, 0) @ R(90)); matchbox(i * 2 + (i == 0) * 0); B.pop()
    for i in range(4): B.push(T(rnd.uniform(-.012, .012), -.20 + .115 * i, .36) @ R(rnd.uniform(-.8, .8))); stick(stain=(0, .9, 0, 0)[i]); B.pop()
    for x in (-.45, -.36, .36, .45): B.push(T(x, .245, .355) @ R(x * 30)); match(.50); B.pop()
    for z, q in ((.52, .8), (.66, 0)): B.push(T(0, .226, z) @ R(rnd.uniform(-1, 1), 'Y') @ R(90, 'X')); stick(stain=q); B.pop()
def dock():
    B = st.B
    for s in (-.40, .40):
        for i in range(4): B.push(T(.55 + i * .92, s + .024 * (i % 2), .045) @ R(90, 'X')); stick(); B.pop()
    for i in range(31): B.push(T(.10 + i * .118, rnd.uniform(-.02, .02), .10) @ R(90 + rnd.uniform(-1.3, 1.3))); stick(stain=.85 if i in (5, 17, 24) else 0); B.pop()
    for i, px in enumerate((.25, 1.85, 3.5)):
        tube([(px, -.72, .035), (px, .72, .035)], .028, 'birch', 'birch', 10)
        for j, s in enumerate((-1, 1)):
            B.push(T(px, s * .635, 0)); pencil(-1.4, .52, ('pencil', 'mred', 'pencil', 'teal', 'pencil', 'pencil')[i * 2 + j])
            for k in range(3): z = .0 + .022 * k; tube([(.062 * math.cos(a), .062 * math.sin(a), z) for a in np.linspace(0, 2 * pi, 17)], .011, 'cream', 'cloth', 6)
            B.pop()
def clothespin():
    for s in (-1, 1): st.B.push(T(0, s * .034, 0) @ R(-s * 2.2, 'X')); box((0, 0, .36), (.10, .055, .74), 'birch', 'birch'); st.B.pop()
    for z in (.43, .455, .48): tube([(.056, .06 * math.cos(a), z - .02 + .05 * math.sin(a)) for a in np.linspace(0, 2 * pi, 13)], .008, 'tin', 'tin', 6)
    tube([(-.055, -.08, .44), (.055, -.08, .44)], .010, 'tin', 'tin', 6); tube([(-.055, .08, .44), (.055, .08, .44)], .010, 'tin', 'tin', 6)
def fence():
    for i in range(7): st.B.push(T(i, 0, 0)); clothespin(); st.B.pop()
    for i in range(6):
        for z in (.20, .56): st.B.push(T(i + .5, -.085 - .024 * (i % 2), z) @ R(90, 'X')); stick(stain=.8 if (i + int(z * 9)) % 4 == 0 else 0); st.B.pop()
def lamp():
    cap('mred'); V = [(0, 0, z) for z in np.linspace(.03, 2.12, 120)]; kd('enamel'); st.tube(V, .045, P['white'], 24, colf=lambda v: P['mred'] if (math.atan2(v[1], v[0]) / (2 * pi) + v[2] * 2.2) % 1 < .5 else P['white']); kd(); st.B.push(T(0, 0, 2.10)); cap('yellow'); st.B.pop(); ball((0, 0, 2.34), .20, 'lamp', 'enamel', 36)
def reeds(sd):
    def f():
        r = random.Random(sd); g = np.random.default_rng(sd)
        for i in range(6):  # long cotton swabs dipped in brown paint
            x, y, h = r.uniform(-.35, .35), r.uniform(-.3, .3), r.uniform(.8, 1.3); a, b = r.uniform(-.08, .08), r.uniform(-.05, .05); dip = r.uniform(-.115, -.03); tube([(x, y, -.5), (x + a, y + b, h)], .0155, 'birch', 'birch', 10); st.B.push(T(x + a * .92, y + b * .92, h * .955)); kd('swab'); M.ORIG['ball']((0, 0, 0), (.050, .050, .135), P['swab'], 22, .06, 4, i, None, lambda v: P['swab'] if v[2] * .135 > dip else P['white'])
            n = 420; v = g.normal(0, 1, (n, 3)); v /= np.linalg.norm(v, axis=1)[:, None]; z = v[:, 2] * .135 > dip; p = v * [.048, .048, .13]; kd(); z.any() and fuzz(p[z], v[z] + g.normal(0, .7, (z.sum(), 3)), .008, P['swab']); (~z).any() and fuzz(p[~z], v[~z] + g.normal(0, .7, ((~z).sum(), 3)), .008, P['white']); st.B.pop()
        for i in range(8): a = r.uniform(0, 6.28); x, y = .22 * math.cos(a), .2 * math.sin(a); l = r.uniform(.8, 1.); e = np.array((x * 1.9, y * 1.9, .24 + .36 * l)); b = np.array((x, y, -.02)); d = e - b; tube([b + d * t for t in (0, .1, .85, 1)], [.006, .017, .017, .003], 'green' if i % 2 else 'dkgreen', 'enamel', 8)  # toothpicks
    return f
def tuft():
    r = random.Random(3)
    for k in range(8): a = k * .785 + r.uniform(-.3, .3); l = r.uniform(.24, .40); q = r.uniform(.05, .15); cleaner(curve([(.03 * math.cos(a), .03 * math.sin(a), -.03), (q * .5 * math.cos(a), q * .5 * math.sin(a), l * .6), (q * 1.6 * math.cos(a), q * 1.6 * math.sin(a), l)], 5), 'green' if k % 3 else 'dkgreen', .026)
def flower(col):
    col = {'pink': 'pink', 'white': 'white', 'gold': 'gold'}[col]
    def f():
        for j, (x, y, h) in enumerate(((0, 0, .36), (.245, .07, .27), (-.235, .10, .21))):
            tube([(x, y, -.04), (x + .012, y, h + .01)], .0135, 'green', 'enamel', 8); st.B.push(T(x + .012, y, h) @ R(32, 'X') @ R(j * 25)); button((.112, .096, .092)[j], col)
            if j == 0: st.B.push(T(0, 0, .031)); button(.052, 'gold' if col != 'gold' else 'mred', 2); st.B.pop()
            st.B.pop()
    return f
def lily():
    B = st.B
    for i, (x, y, r) in enumerate(((0, 0, 0), (.33, .06, 10), (.14, -.29, 30))): B.push(T(x, y, -.012 * i) @ R(4 * (i - 1), 'X') @ R(r)); cap('capg'); B.pop()
    B.push(T(0, 0, .062)); button(.10, 'pink'); B.push(T(0, 0, .032)); button(.055, 'gold', 2); B.pop(); B.pop()
def rock(): kd('tin'); M.ORIG['ball']((0, 0, .17), (.40, .34, .28), P['tin'], 44, .13, 5.5, 4, smooth=False); kd()  # a ball of kitchen foil
def bush(x, y, s=1, sd=0):
    st.B.push(T(x, y, float(st.height(x, y)) - .05) @ S(s))
    for i, (a, w, h) in enumerate(((.38, .50, .60), (-.42, .50, .64), (0, .54, .80))): q = [(a - w, 0)] + [(a - w * math.cos(t) * (.88 + .13 * abs(math.sin(t * 3))), h * math.sin(t) * (.88 + .13 * abs(math.sin(t * 3)))) for t in np.linspace(0, pi, 44)] + [(a + w, 0)]; cut(q, P['scour'] * (.9 + .1 * i), .3 - .29 * i, .28, (a, h * .35), .25, edge='sponge')
    st.B.pop()
def butterfly(fold=0):
    """a piece of farfalle"""
    n, m = 61, 49; u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(-1, 1, m)); a = np.abs(u); h = .20 + .40 * a ** .8; zig = 1 + .05 * (np.abs((v * 5) % 1 - .5) * 4 - 1) * a ** 8; X = u * .84 * zig; Y = v * h; Z = .13 * np.cos(v * pi * 2) * np.exp(-(u / .30) ** 2) + .22 * a ** 1.6 - .05 * v * v; V, F = M.grid(X, Y, Z); kd('pasta'); st.B.add(V, F, P['pasta']); st.B.add(V - [0, 0, .045], [f[::-1] for f in F], P['pasta']); kd()
    for s in (-1, 1): tube(curve([(s * .03, .18, .08), (s * .09, .36, .15), (s * .20, .52, .17)]), .014, 'wire', 'tin', 6); ball((s * .20, .52, .17), .032, 'mred', 'enamel', 12)
def stall():
    k = 1 / 1.15; B = st.B; box((0, -.24, .47), (2.70, .62, .93), 'kraft', 'kraft')
    for j in range(3):
        for i in range(6): B.push(T((-1.325 + .53 * i) * k, -.62, .362 * j * k) @ S(k) @ R(rnd.uniform(-1.6, 1.6))); matchbox(i * 3 + j * 2 + (i * j) % 3); B.pop()
    slab(0, -.36, .98, 3.15, .96, .075)
    for x in (-1.45, 1.45): B.push(T(x, -.74, 0)); pencil(0, 2.30, 'pencil', .055); B.pop(); B.push(T(x, 1.2, 0)); pencil(0, 2.76, 'pencil', .055); B.pop()
    n = 8; w = 3.5 / n; kd('paper')  # folded from striped paper
    for i in range(n):
        x = -1.75 + i * w; c = P['mred'] if i % 2 == 0 else P['cream']; V = [(x, -1.15, 2.25), (x + w, -1.15, 2.25), (x + w, 1.3, 2.80), (x, 1.3, 2.80)]; B.add(V, [(0, 1, 2, 3)], c, None, False); B.add([(a, b, z - .02) for a, b, z in V], [(3, 2, 1, 0)], c, None, False)
        q = [(x + w / 2 - w / 2 * math.cos(a), -1.15, 2.25 - .24 * math.sin(a)) for a in np.linspace(0, pi, 9)]; B.add(q, [tuple(range(9))[::-1]], c, None, False); B.add([(a, b + .015, z) for a, b, z in q], [tuple(range(9))], c, None, False)
    kd()
    for i in range(9): ball((-1.1 + .15 * (i % 3), -.60 + .15 * (i // 3), 1.09), .078, 'mred', 'enamel', 20)
    for i, c in enumerate(('teal', 'yellow', 'mred')): B.push(T(.35 + .36 * i, -.45, 1.02) @ S(k)); spool(.34, .15, c); B.pop()
def house(x, y, rot, wall, roof, s=1):
    B = st.B; w, d, h = 3.4, 2.8, 1.9; y0 = -d / 2; B.push(T(x, y, float(st.height(x, y))) @ R(rot)); box((0, 0, h / 2), (w, d, h), 'kraft', 'kraft'); cutout = [(-w / 2, h), (w / 2, h), (0, h + 1.3)]; cut(cutout, P['kraft'], y0 + .04, .08, (0, h + .4), .1); cut(cutout, P['kraft'], -y0 - .04, .08, (0, h + .4), .1); B.push(T(0, 0, h)); kd('kraft'); st.gable(w, d, 1.3, .32, P['kraft2'], .08); kd(); B.pop()
    for sx in (-1, 1): box((sx * (w / 2 - .13), y0 - .004, h / 2), (.27, .012, h * .98), 'tape', 'paper')
    for i in range(6): B.push(T(-1.04 + .112 * i, y0 - .004, .60) @ R(90, 'Y') @ R(90, 'X')); stick(stain=.9 * (i in (1, 4))); B.pop()
    ball((-.50, y0 - .05, .62), .05, 'gold', 'enamel', 14); box((.75, y0 - .01, 1.15), (.92, .03, .80), 'white', 'paper'); box((.75, y0 - .02, 1.15), (.76, .03, .64), 'film', 'enamel'); box((.75, y0 - .04, 1.15), (.04, .02, .64), 'white', 'paper'); arrows(.75, y0 - .01, .24, .9); B.pop()
def museum(x, y):
    B = st.B; k = 1 / 1.3; w, d = 6.0, 3.6; B.push(T(x, y, float(st.height(x, y)))); q = .163
    for i in range(3):  # sugar cubes
        W, D = w + .9 - i * .3, d + 1.7 - i * .3; yc = -.5 + i * .14; n = int(W / q); box((0, yc + .04, (i + .5) * .16), (W - .2, D - .12, .158), 'sugar', 'sugar')
        for j in range(n): box((-W / 2 + (j + .5) * W / n, yc - D / 2 + q / 2, (i + .5) * .16), (W / n * .97, q, .16), P['sugar'] * rnd.uniform(.88, 1.), 'sugar')
        for s in (-1, 1):
            for j in range(1, int(D / q)): box((s * (W / 2 - q / 2), yc - D / 2 + (j + .5) * q, (i + .5) * .16), (q, q * .97, .16), P['sugar'] * rnd.uniform(.88, 1.), 'sugar')
    yy = .45 - (d - .9) / 2; y0 = -d / 2 + .1; box((0, .45, 1.75), (w - .5, d - .9, 2.6), 'kraft', 'kraft')
    for j, cx in enumerate((-2.45, -1.05, 1.05, 2.45)):
        for i in range(7): B.push(T(cx + .012 * math.sin(i * 2 + j), y0, .48 + i * .359)); spool(.359, .235, ('cream', 'teal', 'cream', 'mred', 'cream', 'yellow', 'navy')[(i + j * 2) % 7]); B.pop()
    slab(0, 0, 3.17, w, d, .34); B.push(T(0, 0, 3.35)); cut([(-w / 2, 0), (w / 2, 0), (0, 1.15)], P['kraft'], -d / 2 + .1, .08, (0, .35), .1); cut([(-w / 2, 0), (w / 2, 0), (0, 1.15)], P['kraft'], d / 2 - .1, .08, (0, .35), .1); kd('kraft'); st.gable(w, d, 1.15, .22, P['kraft2'], .08); kd(); B.pop()
    box((0, yy - .02, 1.45), (1.25, .06, 2.0), 'cream', 'paper')
    for s in (-1, 1): box((s * .27, yy - .06, 1.38), (.52, .05, 1.78), 'mred', 'paper'); ball((s * .08, yy - .11, 1.35), .05, 'gold', 'enamel', 14); box((s * 1.75, yy - .02, 1.75), (.8, .05, 1.25), 'white', 'paper'); box((s * 1.75, yy - .05, 1.75), (.64, .03, 1.08), 'film', 'enamel'); arrows(s * 1.75, yy - .008, .72, .8); box((s * 2.62, yy - .006, 1.75), (.22, .014, 2.55), 'tape', 'paper')
    B.pop()
def bobber(p):  # a push pin
    st.B.push(T(*p)); lathe([(.075, 0), (.075, .018), (.036, .030), (.030, .11), (.048, .130), (.056, .150), (.050, .162)], 'mred', 'enamel', 28); lathe([(.06, -.05), (.076, -.012), (.075, 0)], 'white', 'enamel', 28); st.B.pop()
def reel(): st.B.push(T(0, 0, -.045)); spool(.09, .062, 'mred'); st.B.pop()
def bag(): st.B.push(T(.07, .10, -.02) @ R(148) @ S(.72) @ T(0, 0, -.18)); matchbox(0); st.B.pop()
def tackle(): matchbox(1, .24)

PROPS = dict(bench=bench, dock=dock, fence=fence, lamp=lamp, reeds=reeds, tuft=tuft, flower=flower, lily=lily, rock=rock, stall=stall)
def patch(): M.cut = cut; st.bush = bush; st.butterfly = butterfly; st.house = house; st.museum = museum; M.BAG = bag
def hairs(loose, mat):
    p, d, l, c = (np.concatenate([f[i] for f in FUZZ]) for i in range(4)); g = np.random.default_rng(6); n = len(p); s = np.cross(d, g.normal(0, 1, (n, 3))); s /= np.maximum(np.linalg.norm(s, axis=1), 1e-6)[:, None]; w = .0028; e = p + d * (l * g.uniform(.7, 1.15, n))[:, None]; V = np.stack([p - s * w, p + s * w, e], 1).reshape(-1, 3); loose('fuzz', V, 3, np.concatenate([(c * g.uniform(.7, 1.35, (n, 1))).clip(0, 1), np.ones((n, 1))], 1), mat)
