# A selection of 1 x 1 cell (32 px) things to choose from: gems, skulls, coins, vials, materials.
# Run by render.py inside its own names (blender -b -P tools/render.py -- loot, or just loot_gem, loot_mat ...). A cell runs -1 to 1.
# art/l_<group>_<name>.png; the Items tab of the dev panel (src/picks.js) lists them by that file name.
import bmesh
LOOT = {}
def loot(name):
    def add(f): LOOT['l_' + name] = (32, 32, f); return f
    return add
SPEC.update({
    'turq': ('#48b0a8', '#1c5a58', 0, .25, 3, .1, .03), 'jade': ('#62a878', '#2a5c3c', 0, .2, 2, 0, .03), 'pearl': ('#f4ece8', '#bcaab4', .1, .12, 1.5, 0, .05),
    'amber': ('#f0a030', '#a04c08', 0, .08, 2, 0, .15), 'obsidian': ('#3a3a48', '#0a0a10', .3, .12, 2, 0, 0), 'crystal': ('#d0e8f0', '#6a98b0', 0, .08, 1.5, 0, .12),
    'oil': ('#2a2432', '#0a080e', 0, .06, 3, 0, 0), 'milk': ('#f0ece0', '#c8c0b0', 0, .15, 3, 0, .06), 'acid': ('#b0f048', '#48b010', 0, .1, 2, 0, .7), 'pink': ('#e070a0', '#80204c', 0, .08, 3, 0, .09),
    'sulfur': ('#dcc840', '#96801c', 0, .9, 6, .4, 0), 'coal': ('#3a3840', '#0c0c10', .2, .35, 4, .6, 0), 'salt': ('#e8e4e0', '#a8a4a8', 0, .7, 7, .4, 0), 'clay': ('#b0623e', '#6a3420', 0, .85, 4, .4, 0),
    'herb': ('#6a9c44', '#24481c', 0, .7, 4, .3, 0), 'wax': ('#ecdcac', '#b89858', 0, .35, 3, .1, .04), 'fur': ('#c09868', '#6a4630', 0, 1, 7, .5, 0), 'lapis': ('#3c5cb0', '#141e50', 0, .4, 5, .2, 0),
})
# darkest to lightest: every facet of a cut stone is one of these
STONES = {
    'ruby': ('#30060e', '#780c1e', '#c01430', '#ff5068'), 'sapphire': ('#0a1238', '#1c3484', '#3a68c8', '#90c0f0'), 'emerald': ('#04200c', '#0e5420', '#2c9440', '#90e090'),
    'topaz': ('#4c2404', '#96540c', '#d89028', '#ffe488'), 'amethyst': ('#1c0a30', '#4a2070', '#8a48b0', '#dca0e8'), 'diamond': ('#4c5c6c', '#8ca4b4', '#ccdfe6', '#ffffff'),
    'onyx': ('#121218', '#2a2a34', '#4c4e5c', '#a0a8c0'), 'aqua': ('#083038', '#1c6c78', '#48a8b0', '#b0ecec'), 'rose': ('#401028', '#943060', '#d86898', '#ffc0d8'), 'peridot': ('#1c2c08', '#4c7018', '#8cb83c', '#dcf090'),
}
for _n, _c in STONES.items():
    for _i, _h in enumerate(_c): SPEC[f'{_n}#{_i}'] = (_h, _h, 0, .25, 1, 0, (.02, .05, .1, .2)[_i])

# ------------------------------------------------------------------ helpers
def ngon(n, rx, ry=None, off=.5): return [(rx * math.cos((k + off) * 2 * math.pi / n), (ry or rx) * math.sin((k + off) * 2 * math.pi / n)) for k in range(n)]
def cut(out, col, table=.52, mid=.8, step=False, hi=True):     # a faceted stone seen from the front, out = its outline
    P = np.array(out, float)
    if np.sum(P[:, 0] * np.roll(P[:, 1], -1) - np.roll(P[:, 0], -1) * P[:, 1]) < 0: P = P[::-1]
    n = len(P); c = P.mean(0); nx = np.roll(np.arange(n), -1); at = lambda Q, k: c + (Q - c) * k; z3 = lambda Q, z: [(x, y, z) for x, y in Q]; faces = []
    T = z3(at(P, table), .4)
    if step:
        A, B = z3(P, 0), z3(at(P, mid), .24)
        for k in range(n): j = nx[k]; faces += [([A[k], A[j], B[j], B[k]], -.12), ([B[k], B[j], T[j], T[k]], .14)]
        faces += [([T[k], T[nx[k]], (*c, .4)], 'flat') for k in range(n)]
    else:
        A, m = z3(P, 0), z3(at((P + P[nx]) / 2, mid), .24)
        for k in range(n):
            j = nx[k]; faces += [([A[k], A[j], m[k]], -.26), ([m[k], A[j], m[j], T[j]], .16 if k % 2 else -.04), ([m[k], T[j], T[k]], .3)]
            faces.append(([T[k], T[j], (*c, .42)], 'even' if k % 2 else 'odd'))
    size = np.abs(P - c).max(); groups = {}
    for pts, add in faces:                                      # light goes in at the upper left and comes out again at the lower right
        x, y = (np.mean([p[:2] for p in pts], 0) - c) / size
        if add == 'flat': t = .5 + .55 * (x - y)
        elif isinstance(add, str): t = .5 + .5 * (x - y) + (.17 if add == 'even' else -.17)
        else: t = max(.3, .46 + .38 * (x - y) + add + (.5 if x - y < -1.05 else 0))      # never the darkest at the edge, that looks like a missing piece
        groups.setdefault(int(np.clip(t * 4, 0, 3)), []).append(pts)
    for s, fs in groups.items():
        v, f = [], []
        for pts in fs: f.append(tuple(range(len(v), len(v) + len(pts)))); v += pts
        mesh(v, f, f'{col}#{s}', False)
    if not hi: return
    # The shine sits on the edges of the cuts and nowhere else: bright where an edge faces the light (upper left), fainter where the light leaves again (lower right).
    L = np.array((-.64, .77)); glint(col); strips = {}
    def edge(p, q, w, lit, inward=0):
        p, q = np.array(p, float), np.array(q, float); d = q[:2] - p[:2]; l = math.hypot(*d)
        if l < 1e-3 or lit < .3: return
        w *= size * (.45 + .55 * min(lit, 1)); m = np.array((-d[1], d[0])) / l * w / 2; o = np.array((-d[1], d[0])) / l * w / 2 * inward; z = lambda t: p[2] + (q[2] - p[2]) * t + .03
        r = [(0, 0), (.14, -1), (.86, -1), (1, 0), (.86, 1), (.14, 1)]; strips.setdefault('4' if lit > .62 else '3', []).append([(*(p[:2] + d * t + m * s + o), z(t)) for t, s in r])
    out_ = lambda p, q: (lambda n_: float(n_ @ L) / (math.hypot(*n_) + 1e-9))(np.array((q[1] - p[1], p[0] - q[0])))      # which way an edge of the outline looks
    away = lambda p: float((np.array(p[:2]) - c) @ L) / size
    for k in range(n):
        j = nx[k]; f = out_(T[k], T[j]); edge(T[k], T[j], .075, f if f > 0 else -.6 * f)
        f = out_(A[k], A[j]); edge(A[k], A[j], .06, f * .9, 1)
        if step: f = out_(B[k], B[j]); edge(B[k], B[j], .045, .6 * abs(f)); edge(A[k], T[k], .05, away(A[k]) * .85 if away(A[k]) > 0 else -.45 * away(A[k]))
        else: edge(m[k], T[k], .03, .46 * away(m[k])); edge(m[k], T[j], .03, .46 * away(m[k]))
    for s, fs in strips.items():
        v, f = [], []
        for pts in fs: f.append(tuple(range(len(v), len(v) + len(pts)))); v += pts
        mesh(v, f, f'{col}#{s}', False)
def glint(col):                                                    # the brightest shade, nearly white
    if f'{col}#4' not in SPEC: h = '#' + ''.join(f'{int(int(STONES[col][3][i:i + 2], 16) * .35 + 255 * .65):02x}' for i in (1, 3, 5)); SPEC[f'{col}#4'] = (h, h, 0, .2, 1, 0, .4)
def crystal(col, x, y, r, h, tilt=0, z=0, sides=6):              # a pointed column of the same flat shades
    v, f = [], [[], [], [], []]; a = [2 * math.pi * (k + .2) / sides for k in range(sides)]
    for yy, k in ((-h, .8), (h * .45, 1)): v += [(r * k * math.cos(b), yy, r * k * math.sin(b)) for b in a]
    v.append((r * .1, h, 0))
    for k in range(sides):
        j = (k + 1) % sides; s = int(np.clip(1.6 - 1.5 * math.cos(a[k] + math.pi / sides) + (k % 2) * .7, 0, 3)); f[s].append((k, sides + k, sides + j, j)); f[min(3, s + 1)].append((sides + k, 2 * sides, sides + j))
    for s in range(4):
        if f[s]: mesh(v, f[s], f'{col}#{s}', False).matrix_basis = At(x, y, z) @ Rot(tilt, 'Z')
    glint(col); k = min((k for k in range(sides) if math.sin(a[k]) > .2), key=lambda k: math.cos(a[k])); w = min(.024, r * .1)      # its ridge on the lit side, up to the point
    sub(At(x, y, z) @ Rot(tilt, 'Z'), lambda: (rod(v[k], v[sides + k], w * .6, f'{col}#4', w), rod(v[sides + k], v[2 * sides], w, f'{col}#4', w * .4)))
def shine(x, y, z, s=1): ball(x, y, .1 * s, 'white', z, (1.5, .9, .3))
def chunk(x, y, r, mat, seed=1, z=0, s=(1, 1, 1), n=16):          # the hull around random points
    q = random.Random(seed); b = bmesh.new()
    for _ in range(n):
        d = Vector((q.gauss(0, 1), q.gauss(0, 1), q.gauss(0, 1))).normalized() * r * q.uniform(.82, 1.05); b.verts.new((d.x * s[0], d.y * s[1], d.z * s[2]))
    bmesh.ops.convex_hull(b, input=b.verts); b.verts.ensure_lookup_table(); b.verts.index_update()
    v = [tuple(p.co) for p in b.verts]; f = [tuple(p.index for p in g.verts) for g in b.faces]; b.free()
    o = mesh(v, f, mat, False); o.matrix_basis = At(x, y, z); return bevel(o, .02 * r)
def disc(r, mat, d=.16, x=0, y=0, z=0, seg=36): o = lathe([(r, -d / 2), (r, d / 2)], mat, seg); o.matrix_basis = At(x, y, z) @ Rot(90, 'X'); return o
def heart2(n=16, s=.82): return [(s * 1.08 * math.sin(t) ** 3, s * (.13 + (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 15.5)) for t in (2 * math.pi * k / n for k in range(n))]
def pile(mat, seed=1, n=70, w=.8, h=.75, r=.12):                 # powder: a cone with crumbs
    lathe([(w, -.75), (w * .8, -.62), (w * .45, -.75 + h * .6), (w * .12, -.75 + h), (.01, -.74 + h)], mat, 28, squash=.8); q = random.Random(seed)
    for _ in range(n): a, k = q.uniform(0, math.pi), q.random() ** .6; ball(w * k * math.cos(a), -.75 + h * (1 - k) + q.uniform(-.02, .03), r * q.uniform(.4, 1), mat, w * .8 * k * math.sin(a))
LEAN = lambda a=28, b=-32: Rot(a, 'X') @ Rot(b, 'Y')

# ------------------------------------------------------------------ gems
@loot('gem_ruby_round')
def _(): cut(ngon(8, .86), 'ruby')
@loot('gem_ruby_heart')
def _(): cut(heart2(), 'ruby', .5)
@loot('gem_sapphire_oval')
def _(): cut(ngon(10, .74, .9), 'sapphire')
@loot('gem_sapphire_star')
def _():
    ball(0, 0, .78, 'lapis', 0, (1, 1, .7)); [spin(ridge([(-.6, .005, 0), (0, .05, .03), (.6, .005, 0)], 'white', .56), a) for a in (0, 60, 120)]
@loot('gem_emerald_step')
def _(): cut([(-.42, -.9), (.42, -.9), (.66, -.66), (.66, .66), (.42, .9), (-.42, .9), (-.66, .66), (-.66, -.66)], 'emerald', .5, .76, True)
@loot('gem_emerald_hexagon')
def _(): cut(ngon(6, .9, off=0), 'emerald', .5, .76, True)
@loot('gem_topaz_square')
def _(): cut([(-.72, -.8), (.72, -.8), (.8, -.72), (.8, .72), (.72, .8), (-.72, .8), (-.8, .72), (-.8, -.72)], 'topaz', .5)
@loot('gem_topaz_kite')
def _(): cut([(0, -.95), (.4, -.25), (.68, .35), (.3, .78), (-.3, .78), (-.68, .35), (-.4, -.25)], 'topaz', .48)
@loot('gem_amethyst_pear')
def _(): cut([(.66 * math.sin(t) * (1 - .32 * max(0, math.cos(t))), -.3 - .62 * -math.cos(t) * (1.95 if math.cos(t) > 0 else 1)) for t in (2 * math.pi * k / 12 for k in range(12))], 'amethyst', .5)
@loot('gem_amethyst_cluster')
def _():
    for x, y, r, h, a, z in ((0, .1, .27, .82, 0, .3), (-.42, -.2, .2, .6, 24, .2), (.42, -.18, .22, .62, -22, .25), (-.2, -.45, .16, .42, 12, .5), (.24, -.5, .15, .38, -14, .55)): crystal('amethyst', x, y, r, h, a, z)
    chunk(0, -.75, .62, 'rock', 4, 0, (1.15, .4, .8))
@loot('gem_diamond_round')
def _(): cut(ngon(10, .86), 'diamond', .55)
@loot('gem_diamond_side')
def _():                                                        # the way playing cards and thieves draw it
    top, gir = [(-.5, .55), (-.17, .55), (.17, .55), (.5, .55)], [(-.92, .15), (-.4, .15), (0, .15), (.4, .15), (.92, .15)]; tip = (0, -.85)
    F = [([gir[0], top[0], gir[1]], 1), ([top[0], top[1], gir[1]], 3), ([gir[1], top[1], gir[2]], 2), ([top[1], top[2], gir[2]], 3), ([gir[2], top[2], gir[3]], 1), ([top[2], top[3], gir[3]], 2), ([gir[3], top[3], gir[4]], 1), ([gir[0], gir[1], tip], 2), ([gir[1], gir[2], tip], 3), ([gir[2], gir[3], tip], 1), ([gir[3], gir[4], tip], 0)]
    for i, (p, s) in enumerate(F): mesh([(x, y, .1 + .02 * (i % 2)) for x, y in p], [(0, 1, 2)], f'diamond#{s}', False)
@loot('gem_onyx_octagon')
def _(): cut(ngon(8, .86), 'onyx', .6, .82, True)
@loot('gem_onyx_marquise')
def _(): cut([(.6 * math.sin(t) * abs(math.sin(t)), .95 * math.cos(t)) for t in (2 * math.pi * k / 12 for k in range(12))], 'onyx', .5)
@loot('gem_aquamarine_triangle')
def _(): cut([(-.12, .84), (.12, .84), (.9, -.5), (.78, -.72), (-.78, -.72), (-.9, -.5)], 'aqua', .5)
@loot('gem_aquamarine_shard')
def _(): crystal('aqua', 0, 0, .4, .95, -28, .2)
@loot('gem_rose_quartz_heart')
def _(): cut(heart2(12), 'rose', .56)
@loot('gem_peridot_drop')
def _(): cut([(0, .92), (.34, .3), (.6, -.25), (.42, -.72), (0, -.9), (-.42, -.72), (-.6, -.25), (-.34, .3)], 'peridot', .46)
@loot('gem_amber_with_bug')
def _():
    ball(0, 0, .82, 'amber', 0, (.95, .85, .5)); ball(.06, -.08, .15, 'ink', .4, (1, 1.5, .4)); ball(.06, .2, .1, 'ink', .4, (1, 1, .4))
    for s in (-1, 1):
        for y in (-.2, -.05, .1): rod((.06, y, .42), (.06 + s * .32, y + (y + .05) * .8, .42), .035, 'ink')
    shine(-.36, .4, .33, 1.2)
@loot('gem_turquoise')
def _():
    ball(0, 0, .8, 'turq', 0, (1, .82, .5)); path([(-.5, .3, .3), (-.2, .12, .39), (-.05, -.2, .39), (.3, -.35, .33)], .025, 'darkwood'); path([(-.2, .12, .4), (.2, .3, .36), (.55, .2, .27)], .02, 'darkwood'); shine(-.35, .36, .33)
@loot('gem_opal')
def _():
    ball(0, 0, .8, 'pearl', 0, (.85, 1, .5)); q = random.Random(5)
    for i in range(11): a, k = i * 2.4, .72 * math.sqrt((i + .5) / 11); x, y = .8 * k * math.cos(a), .95 * k * math.sin(a); ball(x, y, q.uniform(.15, .24), ('turq', 'rose#2', 'aqua#3', 'jade', 'rose#3')[i % 5], .4 * math.sqrt(max(0, 1 - k * k)), (1.1, .8, .2))
    shine(-.26, .45, .36)
@loot('gem_pearl')
def _(): ball(0, 0, .68, 'pearl'); shine(-.24, .28, .6, 1.3)
@loot('gem_jade_disc')
def _(): ring(0, 0, .56, .27, 'jade'); [ball(.56 * math.cos(a), .56 * math.sin(a), .07, 'gold', .26) for a in (k * math.pi / 2 + .78 for k in range(4))]
@loot('gem_ruby_in_rock')
def _():
    chunk(0, -.12, .85, 'rock', 11, 0, (1.05, .85, .7))
    for x, y, r, h, a in ((-.05, .22, .24, .5, 8), (-.42, .0, .16, .36, 34), (.38, .05, .18, .38, -30), (.05, -.3, .15, .3, -8)): crystal('ruby', x, y, r, h, a, .55)
@loot('gem_geode')
def _():
    ball(0, 0, .9, 'rock', 0, (1, .92, .5), .2); ball(0, 0, .72, 'pearl', .2, (1, .9, .45)); ball(0, 0, .6, 'amethyst#0', .3, (1, .9, .4)); q = random.Random(3)
    for i in range(22): a = i * 2.4; k = .5 * math.sqrt(i / 22); crystal('amethyst', k * math.cos(a) * 1.05, k * math.sin(a), .12, .2, q.uniform(-60, 60), .55)

# ------------------------------------------------------------------ skulls (eyes stay empty)
for _n, _m in (('bone', 'bone'), ('old', 'oldbone'), ('blood', 'bloodbone'), ('gold', 'gold'), ('silver', 'steel'), ('bronze', 'bronze'), ('black_iron', 'blackiron'), ('obsidian', 'obsidian'), ('crystal', 'crystal'), ('jade', 'jade'), ('mossy_stone', 'mossy')):
    LOOT['l_skull_' + _n] = (32, 32, lambda m=_m: skull(m, 0, .04, .95))
@loot('skull_no_jaw')
def _(): skull('oldbone', 0, -.2, 1.05, jaw=False)
@loot('skull_side')
def _(): skull('bone', -.08, .05, .95, turn=48, gape=9)
@loot('skull_screaming')
def _(): skull('bone', 0, .16, .84, nod=-6, gape=26)
@loot('skull_horned')
def _(): skull('oldbone', 0, -.16, .76); [bigh(.4, .2, s, .95) for s in (-1, 1)]
@loot('skull_ram')
def _():
    skull('oldbone', 0, -.02, .74)
    for s in (-1, 1): path([(s * (.38 + .3 * math.sin(t) + .06 * t), .28 + .32 * math.cos(t) - .05 * t, .25 + .05 * t) for t in np.linspace(-.6, 4.4, 15)], .17, 'leather', .05)
@loot('skull_king')
def _():
    skull('bone', 0, -.2, .78); lathe([(.5, .3), (.54, .55)], 'gold', 32, squash=.9)
    for x in (-.48, -.25, 0, .25, .48): slab([(x - .13, .48), (x + .13, .48), (x * 1.1, .95 - abs(x) * .2)], 'gold', .08, .5 - abs(x) * .6, .02)
    ball(0, .43, .09, 'ruby', .5)
@loot('skull_candle')
def _():
    skull('oldbone', 0, -.25, .76); lathe([(.2, .3), (.17, .42), (.16, .68)], 'wax', 16, z=.1)
    for x, y in ((-.15, .2), (.05, .1), (.2, .22)): rod((x, .42, .28), (x * 1.5, y, .46), .06, 'wax')
    ball(0, .83, .12, 'flame', .15, (.8, 1.5, .8)); ball(0, .8, .07, 'flame2', .25, (.8, 1.5, .8))
@loot('skull_dagger')
def _():
    skull('bone', 0, -.24, .78); box(0, .42, .1, .4, 'steel', .06, .2, .01); box(0, .6, .5, .1, 'bronze', .14, .2, .03); rod((0, .62, .2), (0, .92, .2), .07, 'leather'); ball(0, .93, .09, 'bronze', .2)
    path([(.05, .22, .5), (.1, .02, .56), (.08, -.1, .55)], .05, 'red', .03)
@loot('skull_arrow')
def _():
    skull('oldbone', 0, -.02, .8); rod((-.95, .42, -.05), (.9, .12, -.05), .05, 'wood'); rod((-.95, .42, .1), (-.42, .335, .1), .05, 'wood'); rod((.42, .2, .1), (.75, .145, .1), .05, 'wood')
    slab([(.7, .3), (.98, .1), (.68, 0)], 'steel', .06, .1, .01); slab([(-.98, .62), (-.72, .4), (-.98, .24)], 'redcloth', .05, .12, .01)
@loot('skull_crossbones')
def _():
    for s in (-1, 1):
        rod((-s * .78, -.8, -.1), (s * .78, .1, -.1), .09, 'bone')
        for e in (-1, 1): [ball(s * e * .8 + dx, -.35 + e * .47 + dy, .13, 'bone', -.1) for dx, dy in ((.05 * s * e, -.07), (-.05 * s * e, .08))]
    skull('bone', 0, .2, .74, .3)
@loot('skull_three')
def _(): skull('oldbone', -.45, -.42, .5, -.1, turn=-20); skull('oldbone', .45, -.42, .5, -.1, turn=20); skull('bone', 0, .32, .56, .2)

# ------------------------------------------------------------------ coins
FIELD = {'gold': 'gold dirt', 'steel': 'steel dirt', 'bronze': 'bronze dirt', 'copper': 'copper dirt', 'blackiron': 'black', 'bone': 'leather'}
SPEC.update({'gold dirt': ('#8a5c1c', '#4a2c0c', .3, .6, 3, .2, 0), 'steel dirt': ('#525a68', '#2c303a', .3, .6, 3, .2, 0), 'bronze dirt': ('#6a3c1c', '#341a0c', .3, .6, 3, .2, 0), 'copper dirt': ('#2c5c54', '#1c2c28', .2, .7, 3, .2, 0)})
def coin(mat, mark=None, r=.84, dots=True, x=0, y=0, z=0):
    disc(r, mat, .16, x, y, z); ring(x, y, r - .06, .06, mat, z + .07)
    if mat in FIELD: disc(r - .1, FIELD[mat], .02, x, y, z + .085)          # the sunk part is grimy, so the picture stands out
    if dots: [ball(x + (r - .2) * math.cos(a), y + (r - .2) * math.sin(a), .035, mat, z + .09) for a in (k * math.pi / 9 for k in range(18))]
    if mark: mark()
def stack(mat, x, n, z=0, y=-.82, r=.34, seed=1):
    q = random.Random(seed)
    for i in range(n): lathe([(r, 0), (r + .015, .06), (r, .12)], mat, 24, x + q.uniform(-.04, .04), y + i * .15, z, squash=.75)
@loot('coin_gold_skull')
def _(): coin('gold', lambda: skull('gold', 0, 0, .52, .08))
@loot('coin_silver_skull')
def _(): coin('steel', lambda: skull('steel', 0, 0, .52, .08))
@loot('coin_bronze_skull')
def _(): coin('bronze', lambda: skull('bronze', 0, 0, .52, .08))
@loot('coin_gold_crown')
def _(): coin('gold', lambda: slab([(-.42, -.3), (.42, -.3), (.5, .3), (.22, .02), (0, .42), (-.22, .02), (-.5, .3)], 'gold', .14, .12, .03))
@loot('coin_silver_sword')
def _(): coin('steel', lambda: (box(0, .1, .13, .8, 'steel', .1, .13, .03), box(0, -.25, .5, .11, 'steel', .1, .14, .03), rod((0, -.3, .13), (0, -.52, .13), .06, 'steel')))
@loot('coin_gold_sun')
def _(): coin('gold', lambda: (ball(0, 0, .24, 'gold', .08, (1, 1, .6)), [spin(slab([(-.08, .3), (.08, .3), (0, .56)], 'gold', .1, .1, .01), a) for a in range(0, 360, 45)]), dots=False)
@loot('coin_ruby_set')
def _(): coin('gold'); ring(0, 0, .36, .06, 'bronze', .1); sub(At(0, 0, .1) @ Matrix.Scale(.38, 4), lambda: cut(ngon(8, .9), 'ruby'))
@loot('coin_square_hole')
def _():
    disc(.84, 'bronze', .16); ring(0, 0, .78, .06, 'bronze', .07); box(0, 0, .44, .44, 'bronze', .1, .08, .02); box(0, 0, .32, .32, 'black', .05, .13, 0)
    for a in range(0, 360, 90): spin(box(0, .5, .24, .07, 'bronze', .1, .1, .01), a); spin(box(0, .4, .07, .2, 'bronze', .1, .1, .01), a)
@loot('coin_green_copper')
def _(): coin('copper', lambda: relief(lambda X, Y: ell(X, Y, -.03, .12, .24, .3, .16) + 0 * X, 'copper', -.6, .6, -.6, .6, 60, z=.08)); slab([(-.35, -.45), (.32, -.45), (.12, -.18), (-.16, -.18)], 'copper', .1, .12, .03)
@loot('coin_black_iron')
def _(): coin('blackiron', lambda: [box(0, 0, .13, .9, 'iron', .1, .12, .02, a) for a in (45, -45)])
@loot('coin_bone')
def _(): coin('bone', lambda: skull('oldbone', 0, 0, .48, .08), dots=False)
@loot('coin_half')
def _():
    n = 20; slab([(.84 * math.cos(a), .84 * math.sin(a)) for a in np.linspace(math.radians(140), math.radians(330), n)] + [(.3, -.12), (.1, -.05), (-.05, .14), (-.35, .22)], 'gold', .16, 0, .02)
    slab([(.66 * math.cos(a), .66 * math.sin(a)) for a in np.linspace(math.radians(152), math.radians(318), n)], 'gold', .05, .1, .02); skull('gold', -.2, -.27, .34, .1)
@loot('coin_two')
def _(): sub(At(.25, .22, -.3), lambda: coin('steel', None, .62)); sub(At(-.22, -.2, .1), lambda: coin('gold', lambda: skull('gold', 0, 0, .4, .08), .64, False))
@loot('coin_stacks')
def _(): stack('gold', -.45, 8, 0, seed=1); stack('gold', .38, 5, .2, seed=2); stack('steel', .02, 3, .55, seed=3)
@loot('coin_heap')
def _():
    q = random.Random(9)
    for i in range(70):
        a, k = q.uniform(0, 6.28), q.random() ** .6; o = lathe([(.2, -.03), (.2, .03)], ('gold', 'gold', 'gold', 'steel', 'bronze')[i % 5], 18)
        o.matrix_basis = At(.75 * k * math.cos(a), -.72 + 1.05 * (1 - k) + q.uniform(-.05, .1), .5 * k * math.sin(a)) @ Rot(q.uniform(-10, 75), 'X') @ Rot(q.uniform(-35, 35), 'Z')
@loot('coin_purse')
def _():
    relief(lambda X, Y: smax(ell(X, Y, 0, -.25, .72, .62, .6), cap(X, Y, 0, .1, 0, .62, .34, .3, .4), k=.08) + .05 * np.sin(X * 16) * np.clip(Y + .3, 0, .6), 'leather', rough=.04)
    path([(-.33, .32, .3), (0, .27, .46), (.33, .32, .3)], .06, 'gold')
    for x, y, a in ((-.55, -.75, 65), (.2, -.8, 70), (.62, -.68, 55)): o = lathe([(.24, -.04), (.24, .04)], 'gold', 20); o.matrix_basis = At(x, y, .75) @ Rot(a, 'X')

# ------------------------------------------------------------------ vials
def flask(prof, mat, fill, x=0, top='wood', shiny=True, seg=28, squash=1, tilt=0):      # prof from the bottom up, filled up to fill
    def f():
        lathe(prof, 'glass', seg, squash=squash); r1, y1 = prof[-1]
        ys, rs = [p[1] for p in prof], [p[0] for p in prof]
        if mat: lathe([(r * 1.04 + .005, y) for r, y in prof if y < fill] + [(float(np.interp(fill, ys, rs)) * 1.04, fill)], mat, seg, squash=squash)
        ring(0, y1, r1 * 1.15, .05, 'glass', tilt=80)
        if top: lathe([(r1 * .85, y1 - .02), (r1 * 1.05, y1 + .24)], top, 14)
        big_ = max(rs); yy = ys[rs.index(big_)]
        if shiny: ball(-big_ * .5, yy + .12, .085, 'white', big_ * .84 * squash, (.6, 1.7, .3))
    sub(At(x, 0, 0) @ Rot(tilt, 'Z'), f)
ROUND = [(.2, -.88), (.42, -.82), (.62, -.6), (.68, -.32), (.6, -.05), (.4, .15), (.18, .28), (.17, .6)]
TALL = [(.25, -.9), (.33, -.84), (.33, .2), (.28, .36), (.15, .45), (.15, .64)]
CONE = [(.66, -.88), (.7, -.8), (.62, -.6), (.2, .22), (.17, .6)]
SQUARE = [(.7, -.88), (.74, -.8), (.74, -.02), (.6, .14), (.2, .22), (.19, .58)]
TUBE = [(.04, -.92), (.16, -.86), (.2, -.72), (.2, .6)]
for _n, _p, _m, _f in (('healing_round', ROUND, 'red', -.1), ('mana_round', ROUND, 'blue', -.1), ('venom_round', ROUND, 'green', -.2), ('stamina_tall', TALL, 'yellow', .15), ('shadow_tall', TALL, 'purple', .1), ('tar_tall', TALL, 'oil', .2),
                       ('love_cone', CONE, 'pink', -.15), ('acid_cone', CONE, 'acid', -.25), ('milk_cone', CONE, 'milk', -.2), ('empty_round', ROUND, None, 0)):
    LOOT['l_vial_' + _n] = (32, 32, lambda p=_p, m=_m, f=_f: flask(p, m, f))
@loot('vial_rum_square')
def _(): flask(SQUARE, 'amber', -.1, seg=4); box(0, -.45, .7, .42, 'paper', .02, .56, 0); skull('blackiron', 0, -.44, .2, .6)
@loot('vial_poison')
def _(): flask(ROUND, 'acid', -.12); skull('bone', 0, -.36, .34, .55)
@loot('vial_blood_drop')
def _():
    flask([(.04, -.9), (.34, -.68), (.46, -.4), (.36, -.05), (.14, .3), (.12, .5)], 'red', .05, top='gold'); ring(0, .28, .17, .05, 'gold', tilt=80)
    for s in (-1, 1): path([(s * .2, .25, .12), (s * .46, -.1, .1), (s * .52, -.45, .1), (s * .2, -.8, .1)], .045, 'gold')
@loot('vial_heart')
def _(): relief(lambda X, Y: heartz(X * 1.05, Y + .12) * 1.0, 'red', rough=0); lathe([(.2, .3), (.17, .62)], 'glass', 20); ring(0, .62, .19, .05, 'glass', tilt=80); lathe([(.15, .6), (.19, .9)], 'wood', 14); shine(-.4, .2, .5, 1.1)
@loot('vial_skull')
def _(): skull('crystal', 0, -.18, .82); lathe([(.2, .4), (.17, .66)], 'glass', 20); ring(0, .66, .19, .05, 'glass', tilt=80); lathe([(.15, .64), (.19, .92)], 'wood', 14)
@loot('vial_three_tubes')
def _():
    for x, m, f in ((-.5, 'red', .1), (0, 'blue', .3), (.5, 'green', -.1)): flask(TUBE, m, f, x)
    box(0, .2, 1.8, .12, 'darkwood', .5, 0, .03); box(0, -.55, 1.8, .12, 'darkwood', .5, 0, .03)
@loot('vial_tilted_tube')
def _(): flask([(.04, -1.0), (.24, -.9), (.29, -.7), (.29, .62)], 'blue', .2, tilt=-35)
@loot('vial_star_water')
def _():
    flask(ROUND, 'lapis', -.02); q = random.Random(4)
    for i in range(9): ball(q.uniform(-.42, .42), q.uniform(-.7, -.12), q.uniform(.03, .06), 'white', .7)
@loot('vial_bottled_fire')
def _(): flask([(.5, -.88), (.6, -.8), (.6, .1), (.42, .3), (.42, .5)], None, 0, top='blackiron'); relief(flamez(.6), 'flame', z=.55, at=(0, -.3)); relief(flamez(.38), 'flame2', z=.75, at=(0, -.46))
@loot('vial_eyeball_jar')
def _():
    flask([(.56, -.88), (.64, -.8), (.64, .2), (.5, .38), (.5, .5)], 'jade', .1, top='bronze', shiny=False)
    for x, y, m in ((-.2, -.5, 'lapis'), (.24, -.22, 'emerald')): ball(x, y, .26, 'white', .55); ball(x + .02, y, .13, m, .78, (1, 1, .4)); ball(x + .02, y, .065, 'black', .84, (1, 1, .4))
@loot('vial_clay_jug')
def _(): lathe([(.4, -.88), (.62, -.55), (.62, -.15), (.4, .2), (.2, .36), (.2, .6), (.26, .68)], 'clay', 28); lathe([(.17, .66), (.2, .9)], 'wood', 14); path(arc(.42, .28, .28, 120, -75, 10), .07, 'clay'); box(-.05, -.32, .5, .1, 'bone', .05, .62, .02)
@loot('vial_broken')
def _():
    n = 14; v = []; q = random.Random(2)
    lathe([(.2, -.88), (.42, -.82), (.6, -.6), (.64, -.42)], 'glass', 28); lathe([(.21, -.88), (.44, -.83), (.62, -.6)], 'purple', 28)
    for a in range(0, 180, 22): x = .62 * math.cos(math.radians(a)); z = .62 * math.sin(math.radians(a)); h = q.uniform(.1, .55); slab([(x - .14, -.46), (x + .14, -.46), (x + q.uniform(-.1, .1), -.42 + h)], 'crystal', .04, z, 0)
    slab([(.5, -.95), (.95, -.9), (.8, -.65)], 'crystal', .05, .5, 0); ball(-.55, -.88, .28, 'purple', .3, (1.4, .3, .8))

# ------------------------------------------------------------------ materials
def bar(mat, x=0, y=0, z=0, turn=0):                              # an ingot: narrower at the top
    v = [(sx * (.8 if yy < 0 else .64), yy, sz * (.36 if yy < 0 else .24)) for yy in (-.2, .2) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    o = mesh(v, [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], mat, False); o.matrix_basis = At(x, y, z) @ Rot(turn, 'Y'); bevel(o, .035)
for _n, _m in (('gold_bar', 'gold'), ('silver_bar', 'steel'), ('iron_bar', 'iron'), ('copper_bar', 'bronze')): LOOT['l_mat_' + _n] = (32, 32, lambda m=_m: sub(LEAN(36, -34), lambda: bar(m)))
@loot('mat_steel_bars')
def _(): sub(At(0, -.08, 0) @ LEAN(30, -30) @ Matrix.Scale(.78, 4), lambda: (bar('blackiron', 0, -.3, -.4), bar('blackiron', 0, -.3, .4), bar('blackiron', 0, .12, 0)))
def ore(mat, seed):
    chunk(0, -.08, .84, 'rock', seed, 0, (1.05, .86, .8), 18); q = random.Random(seed)
    for i in range(9): a, k = i * 2.4, .62 * math.sqrt((i + .5) / 9); chunk(k * math.cos(a) * 1.1, -.05 + k * math.sin(a), q.uniform(.13, .22), mat, i, .62 - .5 * k * k)
for _i, (_n, _m) in enumerate((('gold_ore', 'gold'), ('iron_ore', 'rust'), ('copper_ore', 'copper'), ('silver_ore', 'steel'))): LOOT['l_mat_' + _n] = (32, 32, lambda m=_m, i=_i: ore(m, 21 + i))
@loot('mat_coal')
def _(): chunk(-.35, -.35, .52, 'coal', 1); chunk(.42, -.38, .46, 'coal', 2, .1); chunk(.02, .25, .5, 'coal', 3, .05)
@loot('mat_logs')
def _():
    for x, y in ((-.42, -.42), (.42, -.42), (0, .28)):
        def log(): rod((0, 0, -.9), (0, 0, .5), .4, 'darkwood'); disc(.35, 'wood', .05, 0, 0, .5); ring(0, 0, .2, .02, 'darkwood', .53); ring(0, 0, .09, .02, 'darkwood', .53)
        sub(At(x, y, 0) @ LEAN(12, -22), log)
@loot('mat_planks')
def _(): sub(LEAN(32, -28), lambda: [box(0, -.42 + i * .26, 1.5, .22, 'wood' if i % 2 else 'crate', .8, 0, .03).__setattr__('rotation_mode', 'XYZ') for i in range(4)])
@loot('mat_stone_block')
def _(): sub(LEAN(30, -36), lambda: box(0, 0, 1.15, .9, 'stone', 1.0, 0, .08))
@loot('mat_clay_bricks')
def _(): sub(LEAN(28, -32), lambda: [box(x, y, .92 if y else .92, .34, 'clay', .55, z, .04) for x, y, z in ((-.3, -.4, .2), (.5, -.4, -.3), (.1, 0, 0), (-.15, .4, .05))])
@loot('mat_leather_roll')
def _():
    def roll(): rod((-.8, 0, 0), (.8, 0, 0), .42, 'leather'); [path([(.81, .33 * t * math.cos(9 * t), .33 * t * math.sin(9 * t)) for t in np.linspace(.1, 1, 16)], .035, 'darkwood')]; [ring(x, 0, .43, .05, 'straw', tilt=90, axis='Y') for x in (-.4, .4)]
    sub(LEAN(20, -38) @ Rot(8, 'Z'), roll)
@loot('mat_fur_pelt')
def _(): relief(lambda X, Y: smax(ell(X, Y, 0, 0, .55, .75, .25), *[cap(X, Y, sx * .3, sy * .45, sx * .76, sy * .78, .3, .16, .24) for sx in (-1, 1) for sy in (-1, 1)], cap(X, Y, 0, -.6, 0, -.98, .1, .05, .15), cap(X, Y, 0, .6, 0, .92, .2, .12, .25), k=.05), 'fur', rough=.09)
@loot('mat_red_cloth')
def _(): sub(LEAN(28, -30), lambda: ([box(0, -.4 + i * .2, 1.35, .19, 'redcloth', .95, .02 * (i % 2), .08) for i in range(4)], box(0, -.1, .2, .85, 'straw', .99, 0, .03)))
@loot('mat_rope')
def _():
    for i in range(4): ring(0, -.45 + i * .2, .6, .125, 'straw', tilt=72)
    path([(.55, .15, .3), (.72, -.2, .5), (.62, -.7, .6), (.85, -.85, .6)], .11, 'straw')
@loot('mat_thread')
def _(): lathe([(.55, -.82), (.55, -.66)], 'wood', 28); lathe([(.55, .66), (.55, .82)], 'wood', 28); lathe([(.4, -.66), (.44, 0), (.4, .66)], 'pink', 28); [ring(0, -.55 + i * .16, .42, .035, 'redcloth', tilt=84) for i in range(8)]; path([(.4, -.3, .2), (.7, -.4, .3), (.8, -.85, .3)], .03, 'pink')
@loot('mat_bones')
def _():
    for x, a, z in ((-.16, 38, 0), (.16, -42, .22)):
        def bone(): rod((0, -.7), (0, .7), .1, 'bone'); [ball(sx * .11, sy * .78, .15, 'bone') for sx in (-1, 1) for sy in (-1, 1)]
        sub(At(x, 0, z) @ Rot(a, 'Z'), bone)
    ring(0, -.02, .22, .07, 'leather', .3, 60)
@loot('mat_feather')
def _(): sub(Rot(-35, 'Z'), lambda: (ridge([(-.6, .02, .02), (-.45, .2, .06), (.1, .3, .1), (.6, .22, .08), (.92, .02, .02)], 'feather'), rod((0, -.98, .08), (0, .8, .12), .03, 'white')))
@loot('mat_sulfur')
def _(): pile('sulfur', 1)
@loot('mat_salt')
def _(): pile('salt', 2)
@loot('mat_black_powder')
def _(): lathe([(.5, -.85), (.72, -.4), (.76, -.25)], 'wood', 28); sub(At(0, .42, 0) @ Matrix.Scale(.82, 4), lambda: pile('coal', 3, h=.6))
@loot('mat_herbs')
def _():
    q = random.Random(6)
    for i in range(9):
        a = (i - 4) * .17; tip = (math.sin(a) * 1.0, .75 - abs(a) * .35, q.uniform(-.1, .2)); rod((-a * .35, -.85, 0), tip, .035, 'herb')
        for t in (.5, .68, .86, 1): x, y = -a * .35 + (tip[0] + a * .35) * t, -.85 + (tip[1] + .85) * t; [ball(x + s * .1, y + .03, .11, 'herb', tip[2] + .05, (1.2, .65, .4)) for s in (-1, 1)]
    ring(0, -.4, .2, .07, 'straw', .05, 80)
@loot('mat_wax_candles')
def _():
    for x, h, z in ((-.52, -.02, 0), (.52, -.25, 0), (0, .32, .2)):
        lathe([(.3, -.88), (.21, -.74), (.2, h - .04), (.16, h)], 'wax', 20, x, 0, z); [rod((x + dx, h - .03, z + .16), (x + dx, h - d, z + .19), .05, 'wax') for dx, d in ((-.1, .3), (.08, .18))]
        rod((x, h, z), (x, h + .12, z), .03, 'ink'); ball(x, h + .24, .12, 'flame', z, (.8, 1.6, .8)); ball(x, h + .2, .07, 'flame2', z + .1, (.8, 1.5, .8))
@loot('mat_nails')
def _():
    for x, y, a, z in ((-.35, 0, 28, 0), (.3, .05, -32, .1), (0, -.05, 4, .25), (.45, -.2, -70, .3)): sub(At(x * .7, y, z) @ Rot(a, 'Z'), lambda: (lathe([(.01, -.85), (.075, -.6), (.085, .7)], 'iron', 4, smooth=False), lathe([(.2, .7), (.17, .82)], 'iron', 8, smooth=False)))
@loot('mat_chain')
def _():
    for i, (x, y) in enumerate(((-.62, .6), (-.31, .3), (0, 0), (.31, -.3), (.62, -.6))):
        o = ring(0, 0, .24, .08, 'chain', sy=.62 if i % 2 else 1); o.matrix_basis = At(x, y, .05 * (i % 2)) @ Rot(-45, 'Z') @ Rot(68 if i % 2 else 0, 'X') @ Matrix.Diagonal((1.25, 1, 1, 1))
@loot('mat_dragon_scales')
def _():
    for x, y, z in ((-.42, .32, 0), (.42, .32, 0), (0, .0, .15), (-.42, -.3, .25), (.42, -.3, .25)): relief(lambda X, Y: .22 - .35 * np.abs(X) - 9 * np.maximum(np.abs(X) - .42 * np.sqrt(np.clip(1 - ((.2 - Y) / .62) ** 2 * (Y < .2) - ((Y - .2) / .3) ** 2 * (Y >= .2), 0, 1)), 0), 'dragon', -.5, .5, -.5, .55, 60, z=z, at=(x, y))
@loot('mat_claw')
def _(): path([(-.45 + 1.05 * math.sin(t * 1.35), .62 - 1.35 * t * t, .1) for t in np.linspace(0, 1, 12)], .3, 'oldbone', .015); ball(-.48, .62, .34, 'dragon', .1, bump=.1)
@loot('mat_spider_silk')
def _(): ball(0, 0, .72, 'salt', 0, (.95, .85, .7)); [ring(0, 0, .7, .03, 'white', 0, a, b, .9) for a, b in ((20, 'X'), (55, 'X'), (-35, 'X'), (40, 'Y'), (-50, 'Y'), (75, 'Y'))]; path([(.5, -.4, .3), (.8, -.6, .3), (.7, -.9, .3)], .03, 'white')
