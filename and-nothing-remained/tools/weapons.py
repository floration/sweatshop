# The first-person weapons, in real measures, with the arms that hold them and all their movements, as animated GLB files for ../gg3d22d to bake flat:
#   blender -b -P tools/weapons.py -- [gun ...]        writes obj/bk/experiments/uploads/<gun>.glb      (build.bat does this when obj\guns.req exists)
# Every gun: the bore is the z axis (forward is -z), the trigger's face is at z = 0. In a clip a frame is a tenth of a second; the game plays them at its own pace.
import bpy, sys, os, math, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
import numpy as np
from arms import *
from gunkit import *
OUT = os.path.join(ROOT, 'obj', 'bk', 'experiments', 'uploads'); os.makedirs(OUT, exist_ok=True)
POLYM = '#26272a'; BLACK = '#292a2d'; GRAY = '#3a3b3d'; PARK = '#303133'; SILVER = '#8d8f90'; DARK = '#0a0a0b'; BRASS = '#b08a45'; COPPER = '#a5673d'; RUBBER = '#1b1b1c'; WHITE = '#d8d8d0'; REDSHELL = '#8e1f19'; OLIVE = '#3d4230'
def ncol(c, k): return [min(1, q * k) for q in rgb(c)]

class Gun:
    def __init__(s, name): s.name, s.parts, s.hands, s.clips, s.muzzle, s.t0 = name, [], {}, {}, (0, 0, -.1), time.time()
    def part(s, name, alone=False): p = Part(name, alone); s.parts.append(p); return p
    def tree(s, names=None, hands=()):
        v, t = [], []
        for p in s.parts:
            if names is None or p.name in names: q = p.P.reshape(-1, 3); t.append(np.arange(len(q)).reshape(-1, 3) + sum(map(len, v))); v.append(q)
        for h in hands: h = s.hands[h]; t.append(h['t'][h['m'] < 2] + sum(map(len, v))); v.append(h['v'])
        return BVHTree.FromPolygons(np.concatenate(v).tolist(), np.concatenate(t).tolist())
    def close(s):
        for p in s.parts: p.done()
    def hand(s, name, F, fingers, thumb, elbow, on=None, over=(), **o):
        tr = s.tree(on, over); h = build(s.name + ' ' + name, F, fingers, thumb, elbow, tr, **o); touch(h, tr); s.hands[name] = h
    def trigger(s, F, at=(0, -.043, -.0105)):    # the bends that bring the first finger's tip onto the trigger without going through the gun
        tr = s.tree(); best = (9, None)
        for lean in range(-24, 25, 6):
            for a in range(-10, 81, 6):
                for b in range(5, 106, 7):
                    P = F.to(chain(0, lean, (a, b, b * .5))); d = np.linalg.norm(P[3] - at) + (.004 if b < 20 else 0) + abs(lean) * .00008
                    if d > .03 or d > best[0]: continue
                    for k, f in ((0, .5), (0, .9), (1, .3), (1, .7)):
                        q = tr.find_nearest(Vector(P[k] + (P[k + 1] - P[k]) * f), .0125)
                        if q[0] is not None: d += (.0125 - q[3]) * 1.6
                    if d < best[0]: best = (d, (lean, (a, b, b * .5)))
        print('TRIGGER', s.name, best, flush=True); return best[1] or (4, (10, 50, 30))
    def write(s, held):                         # held: the hands that throw shade on the gun
        if LOOK: return look(s)
        paint(s.parts, [s.hands[h] for h in held]); m ={p.name: p.mesh for p in s.parts}; m.update(s.hands); m['muzzle'] = None
        for c in s.clips.values():
            for f in c: f['muzzle'] = f['gun'] @ At(*s.muzzle)
        n = {k for c in s.clips.values() for f in c for k in f}; m = {k: v for k, v in m.items() if k in n}
        for c in s.clips.values():
            for f in c: f.pop('gun', None)
        glb(os.path.join(OUT, s.name + '.glb'), m, s.clips); print('GUN', s.name, sum(len(v['t']) for v in m.values() if v), 'triangles', {k: len(v) for k, v in s.clips.items()}, f'{time.time() - s.t0:.0f} s', flush=True)

def look(g, W=640, H=360):                      # a quick look at the hands: obj\look_<gun>.png, no bake. The game's own view, then from the left, from the front left, from above and from the right. Then frames of the reload
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_WORKBENCH'; sc.render.resolution_x, sc.render.resolution_y = W, H; sc.render.film_transparent = False; sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'VERTEX'; sh.show_cavity = True; sc.view_settings.view_transform = 'Standard'
    obs = {}
    for n, m in [(p.name, dict(v=p.P.reshape(-1, 3), c=np.repeat(p.C, 3, 0) * 1.7 + .06, t=np.arange(len(p.P) * 3).reshape(-1, 3))) for p in g.parts] + list(g.hands.items()):
        me = bpy.data.meshes.new(n); me.from_pydata(np.asarray(m['v']).tolist(), [], np.asarray(m['t']).tolist()); a = me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.concatenate([np.clip(lin(np.clip(m['c'] * 1.25, 0, 1)), 0, 1), np.ones((len(m['v']), 1))], 1).astype(np.float32).ravel()); me.update(); o = bpy.data.objects.new('L_' + n, me); sc.collection.objects.link(o); obs[n] = o
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam; cd.sensor_fit = 'HORIZONTAL'; cd.clip_start = .01; rows = []
    if sc.world is None: sc.world = bpy.data.worlds.new('w')
    sh.background_type = 'VIEWPORT'; sh.background_color = (.16, .17, .18)
    def snap(fr, view):
        W, H = (1280, 720) if view == 'game' else (640, 360); sc.render.resolution_x, sc.render.resolution_y = W, H
        for n, o in obs.items(): o.hide_render = n not in fr; o.matrix_world = fr.get(n, I4)
        if view == 'game': cd.type = 'PERSP'; cd.angle = math.radians(91.49); cam.matrix_world = I4
        else: d, up, at, size = view; cd.type = 'ORTHO'; cd.ortho_scale = size; q = fr['gun'] @ Vector(at); z = (fr['gun'].to_3x3() @ Vector(d)).normalized(); x = Vector(up).cross(z).normalized(); y = z.cross(x); cam.matrix_world = Matrix(((x[0], y[0], z[0], q[0] + z[0] * 2), (x[1], y[1], z[1], q[1] + z[1] * 2), (x[2], y[2], z[2], q[2] + z[2] * 2), (0, 0, 0, 1)))
        p = os.path.join(ROOT, 'obj', 'look_tmp.png'); sc.render.filepath = p; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(p); a = np.array(im.pixels[:], np.float32).reshape(H, W, 4); bpy.data.images.remove(im); return a if view != 'game' else a[:360, 440:1080] if fr is f else a[::2, ::2]      # the still one: the lower part from a little left of the crosshair on
    f = g.clips['idle'][0]; T = (0, -.05, .03); S = .34; pics = [snap(f, 'game')] + [snap(f, v) for v in (((-1, .15, .1), (0, 1, 0), T, S), ((-1, .3, -.9), (0, 1, 0), T, S), ((-.25, 1, .35), (0, 0, -1), T, S), ((1, .2, .2), (0, 1, 0), T, S), ((-.7, .5, .8), (0, 1, 0), T, S))]
    R = g.clips.get('reload_empty') or g.clips['reload']; pics += [snap(R[i], 'game') for i in np.unique(np.linspace(1, len(R) - (1 if len(R) == 12 else 2), 12).astype(int))]; F1 = g.clips['fire']; pics += [snap(F1[i], 'game') for i in (range(len(F1)) if g.name == 'knife' else (0, min(6, len(F1) - 1), len(F1) - 1))]
    while len(pics) % 3: pics.append(np.zeros_like(pics[0]))
    big = np.concatenate([np.concatenate(pics[i:i + 3], 1) for i in range(0, len(pics), 3)][::-1], 0)
    for k, part_ in enumerate((big[-2 * H:], big[:-2 * H])): im = bpy.data.images.new('s', part_.shape[1], part_.shape[0]); im.pixels.foreach_set(part_.ravel()); im.filepath_raw = os.path.join(ROOT, 'obj', f'look_{g.name}{"_moves" if k else ""}.png'); im.file_format = 'PNG'; im.save()
    print('LOOK', g.name, f'{time.time() - g.t0:.0f} s', flush=True); [bpy.data.objects.remove(o) for o in list(obs.values()) + [cam]]

def clip(n, f): return [f(float(i)) for i in range(n)]
def between(t, a, b): return a <= t < b

# ---------------------------------------------------------------- Glock 19
RAKE = 22
def down(g, d): return (0, -math.cos(math.radians(RAKE)) * d, math.sin(math.radians(RAKE)) * d)       # along the grip
def glock(supp):
    g = Gun('glocks' if supp else 'glock'); f = g.part('frame')
    f.add(extr([(-.096, -.0113), (.066, -.0113), (.0775, -.0135), (.0795, -.0180), (.0720, -.0245), (.062, -.031), (-.044, -.0305), (-.096, -.0275)], -.0118, .0118), POLYM, POLY, .0022, seg=3, cuts=[box((0, -.029, -.066), (.02, .0032, .0028)), box((.0125, -.021, -.070), (.002, .0016, .028)), box((-.0125, -.021, -.070), (.002, .0016, .028))])
    f.add(extr(smooth([(.064, -.020), (.0655, -.034), (.0690, -.052), (.0780, -.075), (.0880, -.098), (.0940, -.1135), (.0480, -.1200), (.0400, -.098), (.0330, -.0845), (.0290, -.072), (.0250, -.0590), (.0205, -.0460), (.0185, -.030), (.030, -.018)], 3), -.0150, .0150), POLYM, POLY, .0066, seg=4)
    for q in (-1, 1): f.add(extr(smooth([(.0655, -.044), (.0720, -.060), (.0825, -.086), (.0880, -.102), (.0560, -.107), (.0480, -.086), (.0400, -.066), (.0350, -.050)], 3), q * .0146, q * .0157), ncol(POLYM, .78), MATTE, .0006)       # rough panels
    f.add(extr(rrect(-.0490, -.0610, .0230, -.0270, .0075), -.0056, .0056), POLYM, POLY, .0014, cuts=[extr(rrect(-.0425, -.0555, .0150, -.0312, .006), -.02, .02)])
    f.add(pipe([(0, -.028, .006), (0, -.040, .0005), (0, -.0535, -.0040)], [.0036, .0034, .0030], flat=1.1), BLACK, POLY, 0); f.add(box((-.0128, -.0128, .012), (.0012, .0022, .012)), BLACK, STEEL, .0006); f.add(box((-.0125, -.020, -.012), (.0009, .0018, .006)), BLACK, STEEL, .0004)
    for z in (-.006, .024): f.add(cyl((-.0124, -.0205, z), (.0124, -.0205, z), .0020, seg=14), GRAY, STEEL, .0003)
    b = g.part('barrel', True); b.add(zcyl(-.1015 if not supp else -.117, .0, .0066), GRAY, STEEL, .0008, cuts=[zcyl(-.13, -.06, .0045)]); b.add(box((.0005, .0045, -.019), (.0088, .0073, .0175)), GRAY, STEEL, .0010); b.add(zcyl(-.098, -.03, .0030, y=-.0085, seg=14), DARK, POLY, 0); b.add(zcyl(-.099 if not supp else -.115, -.066, .0042, seg=16), DARK, MATTE, 0)
    s = g.part('slide'); W = .0127; port = [box((.0085, .011, -.0185), (.0130, .0110, .0165)), zcyl(-.12, -.075, .0076), zcyl(-.12, -.09, .0042, y=-.0072, seg=16), box((0, -.004, -.020), (.0098, .0085, .10))]
    ser = [box((q * .0132, .001, .0400 + i * .0044), (.0014, .0135, .0010)) for q in (-1, 1) for i in range(6)]
    s.add(extr([(-.1000, -.0100), (-.1000, .0070), (-.0955, .0125), (.0740, .0125), (.0740, -.0108), (-.094, -.0108)], -W, W), BLACK, STEEL, .0019, seg=2, cuts=port + ser); s.add(box((0, -.001, .0742), (.0100, .0085, .0006)), ncol(BLACK, .7), POLY, .0004)
    s.add(box((.0112, .0055, .006), (.0010, .0022, .0075)), GRAY, STEEL, .0004)       # extractor
    s.add(extr([(-.0935, .0120), (-.0935, .0165), (-.0870, .0165), (-.0855, .0120)], -.0019, .0019), BLACK, STEEL, .0003); s.add(cyl((0, .0150, -.0868), (0, .0150, -.0858), .0013, seg=12), WHITE, MATTE, 0)
    s.add(extr([(.0580, .0120), (.0610, .0178), (.0690, .0178), (.0690, .0120)], -.0105, .0105), BLACK, STEEL, .0005, cuts=[box((0, .0172, .064), (.0019, .0033, .02))])
    for a, h in (((-.0033, .0143), (.0004, .0026)), ((.0033, .0143), (.0004, .0026)), ((0, .0117), (.0036, .0004))): s.add(box((a[0], a[1] + .0010, .0692), (h[0], h[1], .0003)), WHITE, MATTE, 0)
    m = g.part('mag', True); A = At(0, -.0660, .0520) @ Ro(-RAKE); m.add(box((0, .004, 0), (.0110, .056, .0165)), GRAY, STEEL, .0018, M=A); m.add(box((0, -.0585, .0005), (.0148, .0055, .0225)), POLYM, POLY, .0022, M=A); m.add(turned((0, .0600, -.0005), (0, 0, -1), [(-.0100, .0048), (.0085, .0048), (.0130, .0040), (.0165, .0022)], 16), BRASS, BRASSY, .0003, M=A)
    c = g.part('case', True); c.add(zcyl(-.0095, .0095, .0049, seg=14), BRASS, BRASSY, .0006)
    if supp:
        u = g.part('can', True); u.add(zcyl(-.290, -.113, .0172), BLACK, STEEL, .0022, cuts=[zcyl(-.30, -.275, .0060)]); u.add(zcyl(-.128, -.110, .0178), ncol(BLACK, 1.2), STEEL, .0012, cuts=[box((.0178 * math.cos(a), .0178 * math.sin(a), -.119), (.0016, .0016, .02), (0, 0, math.degrees(a))) for a in np.arange(12) * math.pi / 6]); u.add(zcyl(-.262, -.257, .0174), ncol(BLACK, .7), STEEL, .0005); u.add(zcyl(-.289, -.27, .0058, seg=16), DARK, MATTE, 0)
    g.close(); R = Frame(1, *grip(18, 20), (.0040, -.0320, .0670), (.030, .060, .0100)); g.hand('R', R, [g.trigger(R), (1, 'wrap'), (0, 'wrap'), (-2, 'wrap')], ('press', (-.0125, -.0230, .0080), (-1, .15, 0), (0, .10, -1)), (.05, -.17, .40), {'frame', 'mag', 'slide'})
    L = Frame(-1, (.30, -.38, -.87), (0, .88, -.4), (-.0300, -.0680, .0480), (.004, .070, .0135)); g.hand('Ls', L, [(3, 'wrap'), (1, 'wrap'), (-1, 'wrap'), (-3, 'wrap')], ('press', (-.0125, -.0260, -.0270), (-1, 0, 0), (0, .06, -1)), (-.42, -.26, .42), {'frame', 'slide'}, ('R',), seed=2)
    Lm = Frame(-1, (.65, .10, -.75), (0, .75, -.55), (-.0125, -.1230, .0700), (.010, .078, .0135)); g.hand('Lm', Lm, [(4, 'grasp', (30, 5, 3)), (1, 'grasp', (30, 5, 3)), (-2, 'grasp', (30, 5, 3)), (-5, 'grasp', (30, 5, 3))], [(.050, .056, .022), (.050, .084, .036), (.036, .104, .040)], (-.36, -.34, .16), {'mag'}, seed=3)
    Lr = Frame(-1, (.92, -.10, -.36), (.36, .05, .92), (0, .0190, .0500), (.004, .088, .0140)); g.hand('Lr', Lr, [(5, 'grasp', (25, 10, 5)), (1, 'grasp', (25, 10, 5)), (-2, 'grasp', (25, 10, 5)), (-5, 'grasp', (25, 10, 5))], [(.052, .052, .026), (.056, .076, .044), (.052, .096, .056)], (-.40, -.34, .06), {'slide', 'frame'}, seed=4)
    # ---- movement
    BASE = At(.158, -.112, -.37) @ Ro(1.5, 3, 0); g.muzzle = (0, 0, -.292 if supp else -.103)
    def shot(t, G, back=0., hands=('R', 'Ls'), mag=I4, case=None, gun=None):
        G = BASE @ G; q = dict(gun=G, frame=G, barrel=G @ move((0, -.001 if back > .004 else 0, 0), (1.5 if back > .004 else 0, 0, 0)), slide=G @ At(0, 0, back)); q.update({'can': q['barrel']} if supp else {})
        if mag is not None: q['mag'] = G @ mag
        for h in hands: n, M = h if isinstance(h, tuple) else (h, I4); q[n] = G @ M
        if case is not None: q['case'] = BASE @ case
        return q
    KICK = [(.030, 9.5), (.024, 7), (.010, 2.6), (.003, .6)]; HEEL = (0, -.06, .10)
    def fire(t, last=False): k, a = KICK[int(t)]; b = (.0385, .0385 if last else .020, .0385 if last else 0, .0385 if last else 0)[int(t)]; c = [None, At(.045, .045, -.01) @ Ro(40, 30, 20), At(.10, .062, .03) @ Ro(120, 80, 60), None][int(t)]; return shot(t, move((0, .002, k), (a, 0, -a * .15), HEEL), b, case=c)
    LOCK = .0385
    def reload(t, empty):
        n = 27 if empty else 22; G = key(t, [(0, (0,) * 6), (4, (-.045, .070, -.010, 17, 6, -28)), (14, (-.045, .078, -.015, 20, 6, -32)), (17, (-.036, .060, -.005, 15, 5, -18))] + ([(20, (-.040, .040, -.020, 8, 6, -12)), (23, (-.036, .040, -.010, 9, 5, -10)), (26, (0,) * 6)] if empty else [(21, (0,) * 6)])); bump = .010 * math.exp(-(t - 14.) ** 2 / .8); G = move((G[0], G[1] + bump, G[2]), G[3:], HEEL)
        d = key(t, [(3, (0,)), (4, (.015,)), (7, (.24,))])[0] if t < 8 else key(t, [(8, (.20,)), (12.5, (.055,)), (14, (0,))])[0]; side = key(t, [(8, (-.05, 0, .05)), (12, (0, 0, 0))]) if t >= 8 else key(t, [(4, (0, 0, 0)), (7, (.01, -.02, -.01))]); mag = At(*down(g, d)) @ At(*side) @ (Ro(0, 0, 0) if t >= 8 else Ro(-min(t, 7) * 1.5 if t > 4 else 0, 0, 0)); mag = None if between(t, 7, 8) else mag
        away = lambda a, b: move(key(t, [(a, (0, 0, 0)), (b, (-.12, -.27, .07))]), key(t, [(a, (0, 0, 0)), (b, (0, 20, 15))])); hs = ['R']; bk = LOCK if empty else 0
        if t < 5: hs.append(('Ls', away(1, 5)))
        elif 8 <= t < 15: hs.append(('Lm', mag))
        elif t < 17 and t >= 15: hs.append(('Lm', move(key(t, [(14, (0, 0, 0)), (17, (-.07, -.10, .06))]))))
        elif empty and 17 <= t < 23:
            p = key(t, [(16.5, (-.22, -.10, .03)), (19, (0, .004, LOCK - .004)), (20.5, (0, .002, LOCK + .004)), (22.5, (-.035, .035, LOCK + .055))]); hs.append(('Lr', move(p))); bk = LOCK + .003 if between(t, 20, 21) else LOCK if t < 21 else 0
        else: a = 23 if empty else 17; b = 26 if empty else 21; hs.append(('Ls', move(key(t, [(a, (-.09, -.15, .06)), (b, (0, 0, 0))]), key(t, [(a, (0, 18, 12)), (b, (0, 0, 0))]))))
        return shot(t, G, bk, hs, mag)
    g.clips = dict(idle=clip(1, lambda t: shot(t, I4)), fire=clip(4, fire), reload=clip(22, lambda t: reload(t, False)), idle_empty=clip(1, lambda t: shot(t, I4, LOCK)), fire_last=clip(4, lambda t: fire(t, True)), reload_empty=clip(27, lambda t: reload(t, True)))
    g.write(('R', 'Ls'))

# ---------------------------------------------------------------- Mossberg 590
THUMB = [(.046, .058, .031), (.049, .086, .050), (.043, .110, .053)]; UNDER = [(.047, .050, .020), (.055, .066, .046), (.051, .086, .066)]      # a thumb around a grip, and one up the side of a fore-end
def rings(z0, z1, n, r, d, keep=.55):          # a turned grip with grooves
    p = [(0, r - .003), (.002, r)]; w = (z1 - z0 - .004) / n
    for i in range(n): a = .002 + i * w; p += [(a + w * (keep - .08), r), (a + w * keep, r - d), (a + w * .92, r - d), (a + w, r)]
    return p + [(z1 - z0, r - .003)]
def mossberg():
    g = Gun('mossberg'); f = g.part('frame'); g.muzzle = (0, 0, -.660)
    f.add(extr([(-.155, -.026), (-.155, .0150), (-.147, .0205), (.020, .0205), (.046, .0120), (.054, .0020), (.054, -.026), (.040, -.0300), (-.150, -.0300)], -.0168, .0168), BLACK, STEEL, .0042, seg=3, cuts=[box((.017, .0050, -.078), (.0060, .0100, .034)), box((0, -.030, -.072), (.0095, .010, .036))])
    f.add(box((0, .0040, -.078), (.0125, .0085, .032)), SILVER, BRIGHT, .0010); f.add(box((0, -.0215, -.072), (.0090, .0012, .034)), GRAY, STEEL, .0004)       # bolt behind the port, the shell lifter
    f.add(box((0, .0190, .032), (.0042, .0028, .009), (-20, 0, 0)), GRAY, STEEL, .0008)      # safety on the tang
    f.add(zcyl(-.660, -.150, .0112), BLACK, STEEL, .0010, cuts=[zcyl(-.70, -.62, .0092)]); f.add(zcyl(-.659, -.60, .0091, seg=20), DARK, MATTE, 0); f.add(zcyl(-.640, -.150, .0128, y=-.0285), BLACK, STEEL, .0010); f.add(turned((0, -.0285, -.640), (0, 0, -1), [(0, .0138), (.012, .0138), (.016, .0100)]), BLACK, STEEL, .0008); f.add(box((0, -.0140, -.628), (.0070, .0120, .0060)), BLACK, STEEL, .0012)
    f.add(turned((0, .0126, -.652), (0, 1, 0), [(0, .0026), (.002, .0026), (.0040, .0014)], 12), '#c9a44a', BRASSY, 0)
    # the heat shield, with its rows of slots
    slots = [box((x, .0170, -.215 - i * .032), (.0026, .02, .0105)) for i in range(11) for x in (-.0070, .0070)]; f.add(([(x, y, z) for x, y, z in zcyl(-.585, -.190, .0158)[0]], zcyl(-.585, -.190, .0158)[1]), BLACK, STEEL, .0006, cuts=[zcyl(-.60, -.18, .0145), box((0, -.0225, -.39), (.03, .0150, .25))] + slots)
    f.add(extr(rrect(-.0530, -.0680, .0330, -.0260, .012), -.0060, .0060), BLACK, POLY, .0016, cuts=[extr(rrect(-.0460, -.0620, .0190, -.0330, .010), -.02, .02)]); f.add(extr([(-.056, -.0275), (.050, -.0275), (.044, -.0360), (-.050, -.0350)], -.0125, .0125), BLACK, POLY, .0020)
    f.add(pipe([(0, -.030, .004), (0, -.043, .0005), (0, -.055, -.0055)], [.0036, .0032, .0028]), GRAY, STEEL, 0); f.add(cyl((-.0170, -.021, -.038), (.0170, -.021, -.038), .0030, seg=14), GRAY, STEEL, .0003); f.add(cyl((-.0170, -.021, .036), (.0170, -.021, .036), .0024, seg=14), GRAY, STEEL, .0003)
    f.add(extr(smooth([(.048, .0060), (.075, -.0060), (.105, -.0190), (.150, -.0215), (.300, -.0260), (.352, -.0280), (.356, -.1500), (.300, -.1330), (.200, -.1010), (.140, -.0860), (.112, -.0880), (.092, -.0800), (.070, -.0560), (.052, -.0360), (.046, -.0150)], 4), -.0185, .0185), POLYM, POLY, .0100, seg=4); f.add(extr([(.350, -.030), (.374, -.031), (.378, -.150), (.354, -.148)], -.0195, .0195), RUBBER, MATTE, .0040, seg=2)
    p = g.part('pump'); p.add(turned((0, -.0285, -.460), (0, 0, 1), rings(-.460, -.275, 11, .0258, .0022), 40), POLYM, POLY, .0006); p.add(box((0, -.0200, -.367), (.0215, .0130, .090)), POLYM, POLY, .0060, seg=3)
    for q in (-1, 1): p.add(box((q * .0152, -.0225, -.205), (.0014, .0050, .075)), GRAY, STEEL, .0005)
    def shell(name): s = g.part(name, True); s.add(zcyl(-.0310, .0220, .0101), REDSHELL, PLASTIC, .0012); s.add(turned((0, 0, .0220), (0, 0, 1), [(-.0100, .0103), (.0080, .0103), (.0082, .0112), (.0098, .0112)]), BRASS, BRASSY, .0003)
    shell('shell'); shell('case'); g.close(); R = Frame(1, *grip(30, 4), (.0185, -.0360, .0900), (.012, .075, .0118)); g.hand('R', R, [g.trigger(R), (1, 'wrap'), (0, 'wrap'), (0, 'wrap')], ('press', (-.0150, -.0010, .0520), (-.75, .65, .1), (-.35, -.25, -1)), (.12, -.16, .36), {'frame'})
    L = Frame(-1, (.80, .05, -.55), (-.5, .15, -.8), (0, -.0560, -.365), (.004, .070, .0128)); g.hand('Ls', L, [(5, 'grasp'), (1, 'grasp'), (-2, 'grasp'), (-5, 'grasp')], UNDER, (-.26, -.33, .50), {'pump', 'frame'}, seed=2)
    H = Frame(-1, (.45, .30, -.80), (-.75, .1, -.5), (0, -.0400, -.070), (.012, .142, .0300)); g.hand('Lm', H, [(3, (10, 16, 10)), (0, (8, 11, 8)), (-2, (15, 21, 13)), (-5, (22, 28, 17))], [(.050, .056, .022), (.045, .092, .036), (.022, .122, .046)], (-.32, -.32, .26), {'shell'}, seed=3)
    sh = At(0, -.0400, -.070) @ Ro(6, 0, 0); hold = I4
    BASE = At(.180, -.150, -.40) @ Ro(1.5, 3, 0); HEEL = (0, -.08, .30)
    def shot(G, pump=0., left=I4, load=None, case=None):
        G = BASE @ G; P = G @ At(0, 0, pump); q = dict(gun=G, frame=G, pump=P, R=G)
        if left is not None: q['Ls'] = P @ left
        if load is not None: q['Lm'] = G @ load[0]; q.update({'shell': G @ load[0] @ At(0, -.0400, -.070)} if load[1] else {})
        if case is not None: q['case'] = G @ case
        return q
    KICK = [(.045, 7.5), (.036, 6), (.018, 3), (.006, 1)]
    def rack(t, a, spent=True): k = key(t, [(a, (0,)), (a + 2.6, (.088,)), (a + 3.2, (.088,)), (a + 6, (0,))])[0]; u = t - a - 2.5; return k, (At(.030 + .045 * u, .010 + .030 * u - .012 * u * u, -.075) @ Ro(25 * u, 60 * u, 90) if spent and 0 <= u < 4 else None)
    def fire(t, last):
        if t < 4: k, a = KICK[int(t)]; return shot(move((0, .003, k), (a, 0, -a * .12), HEEL))
        k, c = rack(t, 4.); w = key(t, [(4, (0,)), (6, (1,)), (8, (1,)), (11, (0,))])[0]; return shot(move((-.006 * w, .010 * w, .012 * w), (2.5 * w, 1.5 * w, 5 * w), HEEL), k, case=c)
    TILT = (-.030, .058, -.020, 16, 10, -46); away = lambda t, a, b, back=False: move(key(t, [(a, (0, 0, 0)), (b, (-.14, -.24, .10))] if not back else [(a, (-.14, -.24, .10)), (b, (0, 0, 0))]))
    def load(t):                                 # one shell, over six frames
        o = key(t, [(0, (-.13, -.16, .08)), (2, (-.012, -.036, .010)), (3, (0, -.012, 0)), (4, (0, -.004, -.026)), (6, (-.13, -.16, .08))]); return move(o), t < 4
    def reload(t, empty):                        # 4 frames in, 6 a shell, 5 out (11 with the pump worked at the end)
        if t < 4: g_ = key(t, [(0, (0,) * 6), (4, TILT)]); return shot(move(g_[:3], g_[3:], HEEL), left=away(t, .5, 4))
        if t < 10: b = .006 * math.exp(-(t - 8) ** 2); return shot(move((TILT[0], TILT[1] + b, TILT[2]), TILT[3:], HEEL), left=None, load=load(t - 4))
        g_ = key(t, [(10, TILT), (14, (0, .012, 0, 4, 2, 6) if empty else (0,) * 6), (17, (0, .012, .010, 4, 2, 6) if empty else (0,) * 6), (20, (0,) * 6)]); k, c = rack(t, 14) if empty and t > 14 else (0, None); return shot(move(g_[:3], g_[3:], HEEL), k, left=away(t, 10, 13.5, True), case=c)
    g.clips = dict(idle=clip(1, lambda t: shot(I4)), fire=clip(11, lambda t: fire(t, False)), reload=clip(15, lambda t: reload(t, False)), idle_empty=clip(1, lambda t: shot(I4)), fire_last=clip(4, lambda t: fire(t, True)), reload_empty=clip(21, lambda t: reload(t, True)))
    g.write(('R', 'Ls'))

# ---------------------------------------------------------------- Colt 723: the A2 carbine with the A1's carry handle
def colt():
    g = Gun('colt'); f = g.part('frame'); g.muzzle = (0, 0, -.556)
    f.add(extr([(-.170, -.0150), (-.170, .0100), (-.160, .0190), (.030, .0190), (.037, .0120), (.037, -.0150)], -.0128, .0128), BLACK, STEEL, .0024, seg=3, cuts=[box((.0130, .0080, -.093), (.0060, .0078, .029))])      # upper receiver
    f.add(extr([(-.158, -.0140), (-.156, -.0270), (-.1330, -.0320), (-.1300, -.0700), (-.0600, -.0640), (-.0590, -.0350), (-.0480, -.0310), (.030, -.0310), (.0440, -.0180), (.0440, .0080), (.0360, .0120), (.0360, -.0140)], -.0116, .0116), BLACK, STEEL, .0016); f.add(extr([(-.1335, -.0280), (-.1315, -.0715), (-.0585, -.0655), (-.0580, -.0280)], -.0146, .0146), BLACK, STEEL, .0024, seg=3)       # lower, magazine well
    f.add(box((0, .0080, -.093), (.0098, .0070, .0285)), SILVER, BRIGHT, .0020); f.add(box((.0140, -.0030, -.093), (.0008, .0070, .029), (0, 0, 12)), BLACK, STEEL, .0004); f.add(extr([(-.062, .0030), (-.062, .0150), (-.047, .0150), (-.040, .0030)], .0120, .0170), BLACK, STEEL, .0020)     # bolt, dust cover hanging open, brass deflector
    f.add(cyl((.0100, .0040, -.030), (.0225, .0080, -.004), .0062, seg=20), BLACK, STEEL, .0012); f.add(cyl((.0215, .0077, -.006), (.0245, .0087, .001), .0048, seg=16), GRAY, STEEL, .0008)       # forward assist
    # carry handle with the rear sight
    f.add(extr([(-.164, .0170), (-.160, .0320), (-.146, .0480), (-.128, .0600), (-.100, .0625), (-.040, .0625), (-.036, .0665), (-.004, .0665), (.004, .0590), (.008, .0170)], -.0090, .0090), BLACK, STEEL, .0022, seg=3, cuts=[extr([(-.146, .0215), (-.138, .0370), (-.120, .0500), (-.050, .0510), (-.038, .0400), (-.030, .0215)], -.03, .03), box((0, .068, -.070), (.0040, .0080, .10)), box((0, .068, -.018), (.0072, .0070, .0125))])
    for q in (-1, 1): f.add(extr([(-.037, .0520), (-.036, .0680), (-.030, .0720), (-.010, .0720), (-.002, .0660), (.001, .0520)], q * .0076, q * .0118), BLACK, STEEL, .0012)
    f.add(cyl((.0110, .0610, -.018), (.0190, .0610, -.018), .0080, seg=22), GRAY, STEEL, .0010); f.add(cyl((0, .0668, -.020), (0, .0668, -.0170), .0052, seg=18), BLACK, STEEL, .0003, cuts=[cyl((0, .0668, -.03), (0, .0668, 0), .0018, seg=12)])
    # handguards, front sight, barrel
    f.add(turned((0, -.0010, -.346), (0, 0, 1), rings(-.346, -.188, 13, .0236, .0017), 40), POLYM, POLY, .0005); f.add(turned((0, 0, -.190), (0, 0, 1), [(0, .0245), (.004, .0268), (.012, .0268), (.020, .0190)], 36), BLACK, STEEL, .0008); f.add(turned((0, 0, -.350), (0, 0, 1), [(0, .0210), (.006, .0215)], 30), BLACK, STEEL, .0008)
    f.add(zcyl(-.520, -.34, .0080), BLACK, STEEL, .0004); f.add(zcyl(-.530, -.360, .0084, r2=.0088), BLACK, STEEL, .0004)
    f.add(extr([(-.386, -.0130), (-.386, .0130), (-.378, .0520), (-.361, .0520), (-.342, .0130), (-.342, -.0130)], -.0062, .0062), BLACK, STEEL, .0014, cuts=[extr([(-.378, .0140), (-.373, .0360), (-.364, .0360), (-.353, .0140)], -.02, .02)]); f.add(zcyl(-.386, -.342, .0125, seg=24), BLACK, STEEL, .0012)
    for q in (-1, 1): f.add(extr([(-.377, .0480), (-.379, .0660), (-.373, .0680), (-.365, .0660), (-.362, .0480)], q * .0040, q * .0062), BLACK, STEEL, .0006)
    f.add(cyl((0, .050, -.370), (0, .0640, -.370), .0013, seg=10), GRAY, STEEL, 0); f.add(box((0, -.0160, -.364), (.0045, .0060, .012)), BLACK, STEEL, .0010); f.add(zcyl(-.360, -.19, .0030, y=.0165, seg=12), BLACK, STEEL, 0)
    f.add(zcyl(-.556, -.512, .0111, seg=28), BLACK, STEEL, .0014, cuts=[zcyl(-.57, -.53, .0062, seg=20)] + [box((.0111 * math.cos(a), .0111 * math.sin(a), -.536), (.0060, .0014, .0120), (0, 0, math.degrees(a))) for a in (math.pi * k / 5 for k in range(0, 6))])
    # trigger group, grip
    f.add(box((0, -.0680, -.020), (.0050, .0014, .034)), BLACK, STEEL, .0006); f.add(box((0, -.0500, .0140), (.0050, .0200, .0024), (-6, 0, 0)), BLACK, STEEL, .0006); f.add(pipe([(0, -.030, .006), (0, -.043, .0012), (0, -.057, -.0045)], [.0034, .0032, .0026]), GRAY, STEEL, 0)
    f.add(extr(smooth([(.012, -.0290), (.0175, -.0480), (.0270, -.0660), (.0350, -.0860), (.0470, -.1160), (.0520, -.1300), (.0900, -.1230), (.0820, -.1000), (.0690, -.0680), (.0590, -.0470), (.0550, -.0290)], 3), -.0128, .0128), POLYM, POLY, .0060, seg=4); f.add(pipe([(-.0122, -.0245, .012), (-.0142, -.0245, .012)], .0056, seg=18), GRAY, STEEL, .0004); f.add(box((-.0146, -.0245, .003), (.0010, .0024, .0100)), GRAY, STEEL, .0004)
    f.add(cyl((.0110, -.0400, -.050), (.0160, -.0400, -.050), .0050, seg=18), GRAY, STEEL, .0006); f.add(box((-.0132, -.0150, -.046), (.0012, .0140, .0050)), GRAY, STEEL, .0006)       # magazine catch, bolt catch
    for z, y in ((-.146, -.0220), (.026, -.0200), (.004, -.0235), (-.018, -.0225)): f.add(cyl((-.0121, y, z), (.0121, y, z), .0030, seg=14), GRAY, STEEL, .0004)
    # buffer tube and the two-position stock
    f.add(zcyl(.036, .235, .0146), BLACK, STEEL, .0008); f.add(turned((0, 0, .040), (0, 0, 1), [(0, .0178), (.010, .0178)], 12), BLACK, STEEL, .0006); f.add(extr([(.105, .0150), (.100, -.0160), (.120, -.0300), (.200, -.0560), (.232, -.1080), (.258, -.1080), (.262, .0150)], -.0085, .0085), POLYM, POLY, .0040, seg=3, cuts=[extr([(.150, -.0250), (.200, -.0420), (.224, -.0700), (.236, -.0600), (.236, -.0250)], -.03, .03)]); f.add(zcyl(.100, .262, .0190), POLYM, POLY, .0030)
    c = g.part('charge'); c.add(box((0, .0150, .0420), (.0050, .0030, .012)), BLACK, STEEL, .0006); c.add(extr([(.034, .0110), (.034, .0190), (.046, .0190), (.049, .0110)], -.0200, .0200), BLACK, STEEL, .0016); c.add(box((-.0190, .0150, .037), (.0050, .0034, .0070)), GRAY, STEEL, .0008)
    m = g.part('mag', True); Q = curve([(-.0940, -.0450, 0), (-.0955, -.0900, 0), (-.1010, -.1350, 0), (-.1130, -.1800, 0), (-.1240, -.2080, 0)], 5); T = np.gradient(Q, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); N = np.stack([-T[:, 1], T[:, 0]], 1)
    if N[0, 0] < 0: N = -N
    m.add(extr([(q[0] + n[0] * .0300, q[1] + n[1] * .0300) for q, n in zip(Q, N)] + [(q[0] - n[0] * .0300, q[1] - n[1] * .0300) for q, n in list(zip(Q, N))[::-1]], -.0108, .0108), GRAY, STEEL, .0022, seg=3)
    for o in (-.014, .004, .018): m.add(extr([(q[0] + n[0] * (o + .0030), q[1] + n[1] * (o + .0030)) for q, n in list(zip(Q, N))[5:-3]] + [(q[0] + n[0] * (o - .0030), q[1] + n[1] * (o - .0030)) for q, n in list(zip(Q, N))[5:-3][::-1]], -.0119, .0119), GRAY, STEEL, .0011)
    n, q = N[-1], Q[-1]; m.add(box((0, q[1] - .001, q[0]), (.0130, .0032, .0330), (math.degrees(math.atan2(-n[1], -n[0])) + 180, 0, 0)), POLYM, POLY, .0014); m.add(cyl((0, -.0420, -.075), (0, -.0420, -.112), .0046, .0020, 14), BRASS, BRASSY, .0003); m.add(box((0, -.0445, -.094), (.0050, .0020, .026)), POLYM, POLY, .0005)
    c = g.part('case', True); c.add(zcyl(-.018, .022, .0047, seg=14), BRASS, BRASSY, .0005); g.close()
    R = Frame(1, *grip(18, 20), (.0035, -.0450, .0610), (.030, .060, .0100)); g.hand('R', R, [g.trigger(R), (1, 'wrap'), (0, 'wrap'), (-2, 'wrap')], ('press', (-.0128, -.0440, .0200), (-1, .10, 0), (0, -.20, -1)), (.07, -.18, .40), {'frame'})
    L = Frame(-1, (.80, .05, -.55), (-.5, .15, -.8), (0, -.0250, -.275), (.004, .070, .0128)); g.hand('Ls', L, [(5, 'grasp'), (1, 'grasp'), (-2, 'grasp'), (-5, 'grasp')], UNDER, (-.26, -.33, .50), {'frame'}, seed=2)
    Lm = Frame(-1, (.62, .10, -.78), (0, .95, .10), (-.0125, -.1450, -.0900), (.008, .080, .0128)); g.hand('Lm', Lm, [(5, 'grasp', (20, 5, 3)), (1, 'grasp', (20, 5, 3)), (-2, 'grasp', (20, 5, 3)), (-5, 'grasp', (20, 5, 3))], [(.050, .050, .020), (.056, .076, .036), (.048, .100, .046)], (-.34, -.32, .30), {'mag'}, seed=3)
    Lb = Frame(-1, (.10, .42, -.88), (-.1, .9, .4), (-.0150, -.0080, -.0460), (.006, .066, .0150)); g.hand('Lr', Lb, [(5, (10, 16, 10)), (1, (12, 18, 10)), (-2, (14, 22, 12)), (-6, (18, 26, 14))], [(.048, .054, .014), (.058, .080, .018), (.060, .106, .020)], (-.36, -.36, .22), {'frame'}, seed=4)
    rifle(g, At(.165, -.136, -.390) @ Ro(1.5, 3, 0), (0, -.08, .22), dict(tilt=(-.030, .055, -.015, 15, 8, -30), slap=True, port=(.016, .008, -.093)))

def rifle(g, BASE, HEEL, o):                     # the movements of the two that shoot by themselves
    def shot(G, left='Ls', L=I4, mag=I4, cock=0., case=None, shake=None):
        G = BASE @ G; q = dict(gun=G, frame=G, charge=G @ At(0, 0, cock), R=G)
        if any(p.name == 'can' for p in g.parts): q['can'] = G
        if mag is not None: q['mag'] = G @ mag
        if left: q[left] = G @ L
        if case is not None: q['case'] = G @ case
        return q
    KICK = [(.020, 2.4), (.013, 1.5), (.005, .5)]; P = o['port']
    def fire(t, last=False): k, a = KICK[int(t)]; u = t + .3; return shot(move((0, .001, k), (a, 0, -a * .3), HEEL), case=At(P[0] + .055 * u, P[1] + .030 * u - .010 * u * u, P[2] + .02 * u) @ Ro(30 * u, 70 * u, 40 * u))
    TILT = o['tilt']; cocks = 'cock' in o; first = 6 if cocks else 0        # the MP5 starts an empty reload by locking its handle back
    def reload(t, empty):
        n0 = first if empty else 0; end = 20 + n0; last = end + (6 if empty else 4); K = [(0, (0,) * 6), (4, TILT if not (empty and cocks) else o['cocktilt']), (4 + n0, TILT), (14 + n0, TILT), (17 + n0, tuple(np.array(TILT) * .8))]; K += [(end, tuple(np.array(TILT) * .45)), (last, (0,) * 6)] if empty else [(21, (0,) * 6)]; G = key(t, K); s = t - n0
        b = .009 * math.exp(-(s - 13.5) ** 2 / .8) + (-.006 * math.exp(-(t - end) ** 2 / .7) if empty else 0); M = move((G[0] + (b if empty and abs(t - end) < 2 else 0), G[1] + max(b, 0), G[2]), G[3:], HEEL); ck = 0
        if empty and cocks: ck = o['cock'] if between(t, 4.5, end) else key(t, [(2.5, (0,)), (4.5, (o['cock'],))])[0] if t < 4.5 else 0
        far = np.array((-.15, -.26, .12))
        if s < 3: # still on the fore-end, or off to the handle
            if empty and cocks:
                if t < 2: return shot(M, 'Ls', move(key(t, [(0, (0, 0, 0)), (2, (-.03, .02, .02))])), cock=ck)
                if t < 9: return shot(M, 'Lr', move(key(t, [(2, (-.03, -.02, 0)), (2.6, (0, 0, 0)), (4.5, (0, 0, o['cock'])), (5.2, (0, .014, o['cock'])), (8.5, tuple(far))])), cock=ck)
            return shot(M, 'Ls', move(key(s, [(.5, (0, 0, 0)), (3, tuple(far * .55))])), cock=ck)
        if s < 7: L = key(s, [(3, (-.045, -.05, .02)), (4, (0, 0, 0)), (4.6, (0, -.012, 0)), (7, (-.12, -.27, .10))]); d = L if s >= 4 else np.zeros(3); return shot(M, 'Lm', move(L), mag=move(d, (min(0, -(s - 4) * 6), 0, 0) if s > 4 else (0, 0, 0), (0, -.06, -.10)), cock=ck)      # pulls the old one out
        if s < 15.5: L = key(s, [(7, (-.12, -.27, .10)), (8, (-.12, -.27, .10)), (11.6, (-.006, -.075, .008)), (13.5, (0, 0, 0))]); return shot(M, 'Lm', move(L), mag=move(L), cock=ck)
        if empty and s < 24 + 0:
            if 'slap' in o:
                p = key(t, [(15.5 + n0, (-.06, -.09, .04)), (18 + n0, (-.045, .006, .01)), (end, (0, 0, 0)), (end + 1, (-.004, 0, 0)), (end + 4, (-.10, -.14, .05))]); return shot(M, 'Lr' if t < end + 2.2 else 'Ls', move(p) if t < end + 2.2 else move(key(t, [(end + 2, tuple(far * .5)), (last, (0, 0, 0))])))
            if t < end + 2: return shot(M, 'Lr', move(key(t, [(15.5 + n0, (-.10, -.10, .10)), (end - 1.4, (-.012, .060, o['cock'])), (end, (0, -.012, o['cock'] * .7)), (end + 1, (.0, -.035, .02))])), cock=ck)
        a = (end + 1.5) if empty else 15.5; return shot(M, 'Ls', move(key(t, [(a, tuple(far * .6)), (last if empty else 20.5, (0, 0, 0))])), cock=ck)
    n = (27 + first) if True else 0
    g.clips = dict(idle=clip(1, lambda t: shot(I4)), fire=clip(3, fire), reload=clip(22, lambda t: reload(t, False)), idle_empty=clip(1, lambda t: shot(I4)), fire_last=clip(3, lambda t: fire(t, True)), reload_empty=clip(n, lambda t: reload(t, True)))
    g.write(('R', 'Ls'))

# ---------------------------------------------------------------- MP5
def mp(supp):
    g = Gun('mps' if supp else 'mp'); f = g.part('frame'); g.muzzle = (0, 0, -.520 if supp else -.345)
    f.add(extr([(-.158, -.0200), (-.158, .0300), (-.150, .0400), (.060, .0400), (.074, .0300), (.074, -.0200)], -.0155, .0155), BLACK, STEEL, .0062, seg=4, cuts=[box((.0155, .0110, -.082), (.0050, .0095, .026))])
    f.add(box((.0060, .0110, -.082), (.0075, .0085, .0255)), SILVER, BRIGHT, .0015)
    for q in (-1, 1): f.add(pipe([(q * .0150, .0000, -.030), (q * .0150, .0000, .062)], .0030, seg=10), BLACK, STEEL, 0); f.add(box((q * .0150, .0250, -.050), (.0012, .0014, .095)), BLACK, STEEL, .0006)       # pressed ribs
    f.add(zcyl(-.305, -.150, .0108, y=.0310), BLACK, STEEL, .0012); f.add(box((-.0100, .0310, -.215), (.0030, .0022, .062)), DARK, MATTE, .0004)
    f.add(turned((0, -.0060, -.296), (0, 0, 1), [(0, .0190), (.004, .0236), (.030, .0250), (.110, .0250), (.134, .0228), (.138, .0190)], 40), POLYM, POLY, .0010);
    for i in range(6):
        for q in (-1, 1): f.add(box((q * .0247, -.0060, -.272 + i * .0170), (.0012, .0125, .0038), (0, 0, 0)), ncol(POLYM, .72), POLY, .0008)
    f.add(zcyl(-.345, -.290, .0078), BLACK, STEEL, .0008, cuts=[zcyl(-.36, -.33, .0048, seg=16)])
    for a in (0, 120, 240): f.add(box((.0085 * math.sin(math.radians(a)), .0085 * math.cos(math.radians(a)), -.330), (.0022, .0022, .0045), (0, 0, -a)), BLACK, STEEL, .0005)
    f.add(turned((0, .0480, -.304), (0, 0, 1), [(0, .0150), (.010, .0150)], 32), BLACK, STEEL, .0008, cuts=[zcyl(-.31, -.28, .0118, y=.048)]); f.add(box((0, .0350, -.299), (.0085, .0080, .0050)), BLACK, STEEL, .0010); f.add(box((0, .0420, -.299), (.0010, .0075, .0010)), GRAY, STEEL, .0002)      # hooded front sight
    f.add(box((0, .0440, .028), (.0085, .0050, .016)), BLACK, STEEL, .0012); f.add(cyl((-.0110, .0500, .030), (.0110, .0500, .030), .0085, seg=22), BLACK, STEEL, .0010, cuts=[zcyl(0, .06, .0016, y=.0535, seg=10)])     # the drum
    f.add(extr([(-.156, -.0100), (-.153, -.0440), (-.102, -.0440), (-.100, -.0100)], -.0148, .0148), BLACK, STEEL, .0024, seg=3)       # magazine well
    f.add(extr([(-.088, -.0150), (-.088, -.0350), (-.070, -.0400), (.040, -.0420), (.070, -.0300), (.074, -.0150)], -.0160, .0160), POLYM, POLY, .0030, seg=3); f.add(extr(rrect(-.0620, -.0760, .0220, -.0340, .010), -.0060, .0060), POLYM, POLY, .0016, cuts=[extr(rrect(-.0550, -.0700, .0140, -.0400, .008), -.02, .02)])
    f.add(pipe([(0, -.036, .006), (0, -.048, .0010), (0, -.061, -.0050)], [.0036, .0034, .0028]), GRAY, STEEL, 0); f.add(box((-.0166, -.0270, .022), (.0010, .0026, .0100), (20, 0, 0)), GRAY, STEEL, .0004); f.add(cyl((-.0170, -.0270, .026), (.0170, -.0270, .026), .0048, seg=18), GRAY, STEEL, .0005)
    f.add(extr(smooth([(.014, -.0380), (.0190, -.0560), (.0270, -.0760), (.0350, -.0980), (.0430, -.1200), (.0480, -.1340), (.0880, -.1260), (.0800, -.1020), (.0690, -.0760), (.0610, -.0560), (.0570, -.0380)], 3), -.0140, .0140), POLYM, POLY, .0064, seg=4); f.add(box((0, -.0420, -.094), (.0075, .0030, .0055)), GRAY, STEEL, .0010)
    f.add(box((0, .0080, .080), (.0170, .0300, .0080)), BLACK, STEEL, .0040, seg=3)       # the retracting stock, pulled out: a hand has no room in front of a pushed in one
    for q in (-1, 1): f.add(box((q * .0190, .0180, .145), (.0022, .0040, .125)), BLACK, STEEL, .0010)
    f.add(extr([(.264, .0360), (.260, -.0700), (.270, -.0760), (.277, -.0700), (.279, .0360)], -.0170, .0170), RUBBER, POLY, .0034, seg=3)
    c = g.part('charge'); c.add(cyl((-.0080, .0310, -.250), (-.0250, .0350, -.254), .0034, seg=12), GRAY, STEEL, .0003); c.add(cyl((-.0210, .0340, -.252), (-.0360, .0375, -.256), .0056, .0066, 16), BLACK, POLY, .0012)
    m = g.part('mag', True); Q = curve([(-.1280, -.0300, 0), (-.1290, -.0800, 0), (-.1340, -.1300, 0), (-.1440, -.1800, 0), (-.1560, -.2160, 0)], 5); T = np.gradient(Q, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); N = np.stack([-T[:, 1], T[:, 0]], 1)
    if N[0, 0] < 0: N = -N
    m.add(extr([(q[0] + n[0] * .0185, q[1] + n[1] * .0185) for q, n in zip(Q, N)] + [(q[0] - n[0] * .0185, q[1] - n[1] * .0185) for q, n in list(zip(Q, N))[::-1]], -.0102, .0102), BLACK, STEEL, .0024, seg=3); m.add(extr([(q[0] + n[0] * .0030, q[1] + n[1] * .0030) for q, n in list(zip(Q, N))[4:-3]] + [(q[0] - n[0] * .0030, q[1] - n[1] * .0030) for q, n in list(zip(Q, N))[4:-3][::-1]], -.0112, .0112), BLACK, STEEL, .0010)
    n, q = N[-1], Q[-1]; m.add(box((0, q[1] - .001, q[0]), (.0122, .0034, .0215), (math.degrees(math.atan2(-n[1], -n[0])) + 180, 0, 0)), GRAY, STEEL, .0012); m.add(cyl((0, -.0275, -.118), (0, -.0275, -.142), .0048, .0024, 14), BRASS, BRASSY, .0003)
    if supp: u = g.part('can'); u.add(zcyl(-.520, -.318, .0200), BLACK, STEEL, .0026, cuts=[zcyl(-.53, -.500, .0060)]); u.add(zcyl(-.519, -.49, .0058, seg=16), DARK, MATTE, 0); u.add(zcyl(-.345, -.312, .0208), ncol(BLACK, 1.2), STEEL, .0012, cuts=[box((.0208 * math.cos(a), .0208 * math.sin(a), -.329), (.0014, .0018, .03), (0, 0, math.degrees(a))) for a in np.arange(12) * math.pi / 6])
    c = g.part('case', True); c.add(zcyl(-.0095, .0095, .0049, seg=14), BRASS, BRASSY, .0006); g.close()
    R = Frame(1, *grip(18, 20), (.0040, -.0540, .0630), (.030, .060, .0100)); g.hand('R', R, [g.trigger(R, (0, -.048, -.0105)), (1, 'wrap'), (0, 'wrap'), (-2, 'wrap')], ('press', (-.0140, -.0530, .0220), (-1, .10, 0), (0, -.20, -1)), (.07, -.18, .40), {'frame'})
    L = Frame(-1, (.80, .05, -.55), (-.5, .15, -.8), (0, -.0315, -.225), (.004, .070, .0128)); g.hand('Ls', L, [(5, 'grasp'), (1, 'grasp'), (-2, 'grasp'), (-5, 'grasp')], UNDER, (-.26, -.33, .50), {'frame'}, seed=2)
    Lm = Frame(-1, (.62, .10, -.78), (0, .95, .10), (-.0118, -.1400, -.1280), (.008, .080, .0128)); g.hand('Lm', Lm, [(5, 'grasp', (20, 5, 3)), (1, 'grasp', (20, 5, 3)), (-2, 'grasp', (20, 5, 3)), (-5, 'grasp', (20, 5, 3))], [(.050, .050, .018), (.054, .076, .034), (.044, .096, .042)], (-.34, -.32, .30), {'mag'}, seed=3)
    Lr = Frame(-1, (.52, .40, -.76), (-.6, .7, .1), (-.0300, .0370, -.2560), (.004, .112, .0230)); g.hand('Lr', Lr, [(4, (42, 58, 30)), (1, (44, 60, 32)), (-2, (48, 64, 34)), (-5, (54, 68, 36))], [(.050, .054, .022), (.056, .080, .034), (.050, .106, .042)], (-.32, -.40, .30), {'charge'}, seed=4)
    rifle(g, At(.165, -.140, -.395) @ Ro(1.5, 3, 0), (0, -.08, .20), dict(tilt=(-.030, .062, -.015, 15, 8, -30), cocktilt=(-.020, .040, -.010, 8, 4, 14), cock=.090, port=(.018, .011, -.082)))

# ---------------------------------------------------------------- M24, with its day scope or the thermal one
def sniper(thermal):
    g = Gun('thermal' if thermal else 'sniper'); f = g.part('frame'); g.muzzle = (0, 0, -.800); STOCK = '#2f3329'
    f.add(extr(smooth([(-.470, -.0180), (-.300, -.0130), (-.180, -.0100), (.020, -.0100), (.050, -.0140), (.080, -.0290), (.110, -.0300), (.150, -.0220), (.300, -.0200), (.340, -.0220), (.344, -.1420), (.280, -.1300), (.180, -.1080), (.128, -.1020), (.106, -.1120), (.086, -.1080), (.066, -.0800), (.048, -.0520), (.020, -.0440), (-.100, -.0480), (-.200, -.0500), (-.330, -.0480), (-.440, -.0480), (-.474, -.0360)], 4), -.0200, .0200), STOCK, POLY, .0105, seg=4, cuts=[box((.020, .0000, -.085), (.016, .0140, .048))])
    f.add(extr([(-.455, -.0200), (-.455, -.0440), (-.230, -.0450), (-.200, -.0200)], -.0268, .0268), STOCK, POLY, .0100, seg=4); f.add(extr([(.340, -.022), (.362, -.023), (.366, -.142), (.343, -.142)], -.0205, .0205), RUBBER, MATTE, .0040)
    f.add(zcyl(-.205, .050, .0174), BLACK, STEEL, .0012, cuts=[box((.0110, .0080, -.080), (.0140, .0110, .0420))]); f.add(zcyl(-.470, -.200, .0152, r2=.0134), PARK, STEEL, 0); f.add(zcyl(-.800, -.470, .0134, r2=.0112), PARK, STEEL, .0012, cuts=[zcyl(-.82, -.77, .0042, seg=16)]); f.add(zcyl(-.799, -.76, .0041, seg=12), DARK, MATTE, 0)
    f.add(extr(rrect(-.0520, -.0720, .0360, -.0400, .012), -.0062, .0062), BLACK, STEEL, .0012, cuts=[extr(rrect(-.0465, -.0675, .0300, -.0440, .010), -.02, .02)]); f.add(box((0, -.0490, -.090), (.0110, .0040, .040)), BLACK, STEEL, .0012); f.add(pipe([(0, -.038, .005), (0, -.050, .0005), (0, -.0620, -.0055)], [.0034, .0030, .0026]), GRAY, STEEL, 0); f.add(box((.0185, .0010, .038), (.0014, .0060, .0040), (30, 0, 0)), GRAY, STEEL, .0006)
    f.add(box((0, .0190, -.170), (.0085, .0040, .022)), BLACK, STEEL, .0010); f.add(box((0, .0190, .018), (.0085, .0040, .020)), BLACK, STEEL, .0010)
    y = .0560
    if not thermal:
        f.add(turned((0, y, -.268), (0, 0, 1), [(0, .0262), (.006, .0268), (.060, .0262), (.098, .0152), (.210, .0152), (.212, .0195), (.248, .0195), (.250, .0152), (.310, .0152), (.336, .0205), (.392, .0212), (.396, .0195)], 40), BLACK, STEEL, .0008, cuts=[zcyl(-.29, -.245, .0238, y=y), zcyl(.112, .15, .0178, y=y)]); f.add(turned((0, y, -.246), (0, 0, 1), [(0, .0237), (.003, .0237)], 32), '#241b3a', GLASS, 0); f.add(turned((0, y, .1105), (0, 0, 1), [(0, .0177), (.0025, .0177)], 28), '#141a22', GLASS, 0)
        f.add(cyl((0, y + .013, -.038), (0, y + .034, -.038), .0125, seg=28), BLACK, STEEL, .0012); f.add(cyl((.013, y, -.038), (.032, y, -.038), .0120, seg=28), BLACK, STEEL, .0012); f.add(cyl((-.013, y, -.038), (-.030, y, -.038), .0120, seg=28), BLACK, STEEL, .0012); f.add(box((0, y + .0335, -.038), (.0010, .0012, .0110)), WHITE, MATTE, 0)
        for z in (-.150, .022): f.add(turned((0, y, z - .010), (0, 0, 1), [(0, .0186), (.020, .0186)], 28), BLACK, STEEL, .0010); f.add(box((0, .0320, z), (.0110, .0120, .0095)), BLACK, STEEL, .0012); f.add(cyl((.012, y - .012, z), (.0215, y - .012, z), .0048, seg=14), GRAY, STEEL, .0008)
    else:                                        # a boxed thermal sight: a big germanium lens, buttons, a battery tube, a rubber eyepiece
        T = '#3a3c36'; f.add(extr([(-.190, .0290), (-.190, .0900), (-.180, .0960), (.030, .0960), (.050, .0860), (.050, .0290)], -.0290, .0290), T, POLY, .0060, seg=3); f.add(turned((0, .0620, -.238), (0, 0, 1), [(0, .0310), (.005, .0325), (.046, .0325), (.054, .0290)], 40), BLACK, STEEL, .0010, cuts=[zcyl(-.25, -.222, .0280, y=.062)]); f.add(turned((0, .0620, -.224), (0, 0, 1), [(0, .0278), (.003, .0278)], 36), '#5a2a18', GLASS, 0)
        f.add(turned((0, .0620, .050), (0, 0, 1), [(0, .0200), (.010, .0215), (.040, .0205), (.056, .0238), (.060, .0215)], 32), RUBBER, MATTE, .0010, cuts=[zcyl(.095, .13, .0165, y=.062)]); f.add(turned((0, .0620, .0945), (0, 0, 1), [(0, .0164), (.0020, .0164)], 28), '#3b6a4a', GLASS, 0); f.add(zcyl(-.150, -.040, .0125, y=.0800, x=-.0360), BLACK, STEEL, .0020); f.add(zcyl(-.040, -.030, .0136, y=.0800, x=-.0360, seg=18), GRAY, STEEL, .0012)
        for i in range(3): f.add(cyl((0 if i == 1 else (i - 1) * .015, .0955, -.010), (0 if i == 1 else (i - 1) * .015, .0990, -.010), .0050, seg=16), RUBBER, MATTE, .0010)
        f.add(box((.0292, .0640, -.080), (.0006, .0140, .035)), '#6c5a28', MATTE, 0); f.add(box((0, .0262, -.080), (.0140, .0050, .115)), BLACK, STEEL, .0012); f.add(cyl((.014, .0265, -.030), (.0310, .0265, -.030), .0055, seg=14), GRAY, STEEL, .0008)
        for i in range(5): f.add(box((0, .0962, -.165 + i * .016), (.0240, .0012, .0030)), ncol(T, .75), POLY, .0004)
    b = g.part('bolt', True); b.add(zcyl(-.120, .062, .0108), SILVER, BRIGHT, .0008); b.add(zcyl(.045, .078, .0140), BLACK, STEEL, .0020); b.add(pipe([(.008, -.002, .026), (.030, -.010, .029), (.050, -.020, .036), (.060, -.027, .040)], [.0062, .0052, .0050, .0050]), PARK, STEEL, 0); b.add(turned((.056, -.0245, .0385), (.06, -.030, .018), [(0, .0050), (.004, .0085), (.010, .0104), (.016, .0098), (.021, .0058)], 20), PARK, STEEL, .0004)
    def round_(name, tip):
        c = g.part(name, True); c.add(turned((0, 0, .026), (0, 0, -1), [(0, .0060), (.0012, .0060), (.0016, .0050), (.0028, .0058), (.038, .0056), (.0425, .0041), (.050, .0041)], 18), BRASS, BRASSY, .0002)
        if tip: c.add(turned((0, 0, -.022), (0, 0, -1), [(0, .0038), (.008, .0037), (.016, .0024), (.0215, .0006)], 16), COPPER, BRASSY, 0)
    round_('round', True); round_('case', False); g.close()
    R = Frame(1, *grip(30, 4), (.0200, -.0560, .0960), (.012, .075, .0118)); g.hand('R', R, [g.trigger(R, (0, -.050, -.0105)), (1, 'wrap'), (0, 'wrap'), (0, 'wrap')], ('press', (-.0165, -.0240, .0580), (-.75, .65, .1), (-.35, -.25, -1)), (.12, -.16, .36), {'frame'})
    L = Frame(-1, (.80, .05, -.55), (-.5, .15, -.8), (0, -.0500, -.290), (.004, .070, .0128)); g.hand('Ls', L, [(5, 'grasp'), (1, 'grasp'), (-2, 'grasp'), (-5, 'grasp')], [(.047, .046, .020), (.056, .058, .046), (.052, .076, .066)], (-.26, -.33, .50), {'frame'}, seed=2)
    KN = np.array((.066, -.032, .042)); Rb = Frame(1, (-.50, .22, -.84), (.1, .9, .2), KN, (.010, .108, .0260)); g.hand('Rb', Rb, [(4, 'grasp', (38, 30, 15)), (1, 'grasp', (42, 34, 18)), (-1, (58, 66, 36)), (-3, (62, 70, 38))], [(.050, .058, .024), (.050, .086, .034), (.030, .108, .038)], (.26, -.32, .34), {'bolt'}, seed=5)
    Rr = Frame(1, (-.88, .05, -.42), (-.35, .15, .88), (.004, .0170, -.080), (.018, .150, .0260)); g.hand('Rr', Rr, [(2, (30, 30, 16)), (0, (32, 34, 18)), (-2, (44, 50, 28)), (-5, (52, 58, 32))], [(.052, .058, .018), (.046, .096, .026), (.026, .132, .036)], (.34, -.26, .26), {'round'}, seed=6)
    BASE = At(.172, -.150, -.395) @ Ro(1.5, 3, 0); HEEL = (0, -.08, .30); BACK = .078
    def bolt(up, back): return At(0, 0, back) @ Ro(0, 0, 58 * up)
    def grab(up, back): q = bolt(up, back) @ Vector(KN); return At(*(np.array(q[:]) - KN))
    def shot(G, up=0., back=0., right='R', M=I4, load=None, case=None):
        G = BASE @ G; q = dict(gun=G, frame=G, Ls=G, bolt=G @ bolt(up, back)); q[right] = G @ M
        if load is not None: q['round'] = G @ load
        if case is not None: q['case'] = G @ case
        return q
    KICK = [(.045, 8), (.036, 6.4), (.018, 3), (.006, 1)]; WORK = (-.008, .016, -.005, 3, 1.5, 7)
    def fire(t, last):
        if t < 4: k, a = KICK[int(t)]; return shot(move((0, .003, k), (a, 0, -a * .12), HEEL))
        w = key(t, [(4, (0,) * 6), (6, WORK), (11 if last else 12, WORK), (14, (0,) * 6)]); G = move(w[:3], w[3:], HEEL)
        up = key(t, [(5.4, (0,)), (6.8, (1,)), (10.5, (1,)), (12, (0,))])[0] if not last else key(t, [(5.4, (0,)), (6.8, (1,))])[0]; bk = key(t, [(6.8, (0,)), (8.2, (BACK,)), (8.8, (BACK,)), (10.5, (0,))])[0] if not last else key(t, [(6.8, (0,)), (8.2, (BACK,))])[0]
        u = t - 8.; c = At(.028 + .05 * u, .020 + .035 * u - .012 * u * u, -.070) @ Ro(30 * u, 70 * u, 40 * u) if 0 <= u < 4 else None
        if t < 5: return shot(G, 0, 0, 'R', move(key(t, [(4, (0, 0, 0)), (5.4, (.035, .015, 0))])))
        leave = 10. if last else 12.4
        if t < leave: return shot(G, up, bk, 'Rb', At(*key(t, [(5, (.02, -.02, .02)), (5.6, (0, 0, 0))])) @ grab(up, bk), case=c)
        return shot(G, up, bk, 'R', move(key(t, [(leave, (.045, .010, .010)), (14, (0, 0, 0))])), case=c)
    TILT = (-.030, .050, -.020, 9, 6, 16)
    def reload(t, empty):                         # 6 frames in (3 with the bolt open already), 6 a round, 7 out
        n0 = 3 if empty else 6; s = t - n0
        if s < 0:
            w = key(t, [(0, (0,) * 6), (n0, TILT)]); G = move(w[:3], w[3:], HEEL)
            if empty: return shot(G, 1, BACK, 'R', move(key(t, [(0, (0, 0, 0)), (3, (.16, -.20, .06))])))
            up = key(t, [(1.8, (0,)), (3, (1,))])[0]; bk = key(t, [(3, (0,)), (4.4, (BACK,))])[0]
            if t < 1: return shot(G)
            return shot(G, up, bk, 'Rb', move(key(t, [(1, (.02, -.02, .02)), (1.8, (0, 0, 0)), (4.4, (0, 0, 0)), (6, (.14, -.15, .04))])) @ grab(up, bk))
        G = move(TILT[:3], TILT[3:], HEEL)
        if s < 6: o = key(s, [(0, (.17, -.14, .05)), (2, (.012, .022, .004)), (3, (0, .006, 0)), (4, (0, -.010, 0)), (6, (.17, -.14, .05))]); return shot(G, 1, BACK, 'Rr', move(o), load=move(o) @ At(.004, .0170, -.080) if s < 4 else None)
        u = s - 6; w = key(u, [(0, TILT), (3.4, TILT), (6.4, (0,) * 6)]); G = move(w[:3], w[3:], HEEL); bk = key(u, [(1.4, (BACK,)), (2.8, (0,))])[0]; up = key(u, [(2.8, (1,)), (4, (0,))])[0]
        if u < 4.4: return shot(G, up, bk, 'Rb', move(key(u, [(0, (.12, -.12, .04)), (1.4, (0, 0, 0))])) @ grab(up, bk))
        return shot(G, up, bk, 'R', move(key(u, [(4.4, (.045, .010, .010)), (6.4, (0, 0, 0))])))
    g.clips = dict(idle=clip(1, lambda t: shot(I4)), fire=clip(15, lambda t: fire(t, False)), reload=clip(19, lambda t: reload(t, False)), idle_empty=clip(1, lambda t: shot(I4, 1, BACK)), fire_last=clip(15, lambda t: fire(t, True)), reload_empty=clip(16, lambda t: reload(t, True)))
    g.write(('R', 'Ls'))

# ---------------------------------------------------------------- the knife
def knife():
    g = Gun('knife'); f = g.part('frame'); g.muzzle = (0, 0, -.18); bl = g.part('blade')
    B = [(-.182, .0040), (-.150, .0125), (-.120, .0150), (-.006, .0150), (-.006, -.0150), (-.120, -.0150), (-.152, -.0110)]; bl.add(extr(B, -.0024, .0024), '#4a4c4e', STEEL, .0008, cuts=[box((q * .0030, .0060, -.075), (.0014, .0022, .050)) for q in (-1, 1)])
    for q in (-1, 1): v, F = extr([(-.180, .0030), (-.152, -.0112), (-.120, -.0152), (-.010, -.0152), (-.010, -.0060), (-.120, -.0055), (-.150, -.0010)], 0, .0024); bl.add(([(q * (x if y > -.0090 and z > -.165 else x * .10), y, z) for x, y, z in v], F if q > 0 else [p[::-1] for p in F]), SILVER, BRIGHT, 0)      # the ground edge
    f.add(box((0, 0, -.003), (.0050, .0250, .0032)), PARK, STEEL, .0012); f.add(turned((0, 0, 0), (0, 0, 1), rings(0, .118, 9, .0142, .0011, .75), 28), '#33241a', LEATHER, .0004); f.add(turned((0, 0, .118), (0, 0, 1), [(0, .0140), (.010, .0150), (.014, .0135)], 28), PARK, STEEL, .0010); g.close()
    R = Frame(1, *grip(34, -10), (.0142, -.0040, .0640), (.004, .080, .0120)); g.hand('R', R, [(-2, 'wrap'), (0, 'wrap'), (1, 'wrap'), (2, 'wrap')], ('press', (-.0075, .0120, .0340), (-.5, .85, 0), (-.45, 0, -1)), (.12, -.17, .36), {'frame'}, length=.52)
    BASE = At(.170, -.150, -.360)
    # the stab: back to the hip, straight ahead as far as the arm goes, a twist in there, out again
    A = [((.012, .022, .070), (14, 24, -12)), ((-.060, .050, -.150), (11, 24, 0)), ((-.108, .062, -.310), (11, 25, 8)), ((-.110, .058, -.300), (9, 25, 34)), ((-.060, .035, -.110), (13, 24, 14)), ((-.010, .008, .015), (19, 22, 0))]
    # into the iron warden's back ("reload", a knife has no other use for it): back and held there, in with everything there is, shoved and turned to the hilt, and the hand comes back without it. 0: the blade is inside him, None: so is the rest
    K = [((.005, .060, .045), (26, 30, -6), 1), ((-.005, .095, .060), (30, 34, -4), 1), ((.000, .105, .072), (32, 36, 0), 1), ((-.060, .070, -.130), (10, 24, 0), 1), ((-.112, .055, -.300), (6, 22, 4), 0), ((-.112, .040, -.330), (8, 22, 34), 0), ((-.106, .058, -.285), (4, 20, -26), 0), ((-.116, .032, -.345), (9, 22, 18), 0), ((-.116, .028, -.350), (10, 22, 24), 0), ((-.090, .050, -.230), (14, 20, 10), None), ((-.040, .000, -.080), (18, 22, 0), None), ((.010, -.160, .050), (20, 20, 0), None)]
    def at(p, r, knife=1):
        G = BASE @ move(p, r, (0, 0, .05)); q = dict(gun=G, R=G)
        if knife is not None: q['frame'] = G
        if knife: q['blade'] = G
        return q
    g.clips = dict(idle=[at((0, 0, 0), (20, 22, -6))], fire=[at(*a) for a in A], reload=[at(*k) for k in K]); g.write(('R',))

GUNS = dict(knife=knife, glock=lambda: glock(False), glocks=lambda: glock(True), mossberg=mossberg, colt=colt, sniper=lambda: sniper(False), thermal=lambda: sniper(True), mp=lambda: mp(False), mps=lambda: mp(True))
if __name__ == '__main__':
    want = [a for a in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []) if a in GUNS] or list(GUNS)
    for w in want: GUNS[w]()
    print('WEAPONS done', want)
