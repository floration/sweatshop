# Concepts for the dating show UI (memo #2). Four ways the main screen could look, each a real prerendered set with the real cast in it.
#   blender -b -P tools/show.py -- [preview] [stage] [console] [machine] [control]      -> obj/show_<name>.png
# Needs obj/raw/new_*.png, obj/raw/chip_*.png. Sculptures are kept in obj/show/*.blend, delete one to have it sculpted again.
import os, sys, zipfile; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
from clay_new import restyle, newmat, pressed, folded
from hands import paw
import chip, fingerprints as F
def tone(x): x = np.maximum(x, 0); x = np.where(x < .55, x, .55 + .45 * (1 - np.exp(-(x - .55) / .45))); return np.clip(np.where(x < .0031308, x * 12.92, 1.055 * np.maximum(x, 1e-9) ** (1 / 2.4) - .055), 0, 1)
def soft(a, n):                                        # box blur, a few times
    for _ in range(3):
        for ax in (0, 1): p = np.concatenate([np.repeat(np.take(a, [0], ax), n, ax), a, np.repeat(np.take(a, [-1], ax), n, ax)], ax); c = np.cumsum(p, ax); c = np.concatenate([np.zeros_like(np.take(c, [0], ax)), c], ax); m = 2 * n + 1; a = (np.take(c, range(m, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - m), ax)) / m
    return a
PRE = 'preview' in WANT; LIB = os.path.join(OBJ, 'show'); os.makedirs(LIB, exist_ok=True); UP = os.path.join(ROOT, 'uploads')
TV, BY = os.path.join(UP, 'Samsung_CRT_TV_extremely_close_to_3x.ttf'), os.path.join(UP, '256_Bytes.otf'); CH = os.path.join(LIB, 'chekharda.ttf')
if not os.path.exists(CH): open(CH, 'wb').write(zipfile.ZipFile(os.path.join(UP, 'chekharda.zip')).read('Chekharda-BoldItalic.ttf'))
GREEN, PINK, AMBER, PALE = '#7dff5a', '#ff6aa8', '#ffc24a', '#e8ffd8'

# ---------------------------------------------------------------- little helpers. y up, z toward the camera, like in the clay workshop
def nodes(name):
    m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; return m, T.nodes, T.links, next(n for n in T.nodes if n.type == 'BSDF_PRINCIPLED')
MATS = {}
def clayish(col, rough=.5, metal=0., prints=.9, bump=1., coat=0., sss=.05, dirt=.35):      # clay (or painted, or cast metal) for the set: prints, lumps, dark corners
    key = ('c', col, rough, metal, prints, bump, coat)
    if key in MATS: return MATS[key]
    m, N, L, p = nodes('set'); pos = N.new('ShaderNodeNewGeometry').outputs['Position']; c = lin(col)
    a = N.new('ShaderNodeAmbientOcclusion'); a.inputs['Distance'].default_value = .35; a.samples = 6; g = N.new('ShaderNodeMapRange'); g.inputs['From Min'].default_value = .2; g.inputs['From Max'].default_value = .85; g.inputs['To Min'].default_value = dirt; L.new(a.outputs['AO'], g.inputs['Value'])
    n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 1.7; n.inputs['Detail'].default_value = 5; L.new(pos, n.inputs['Vector']); r = N.new('ShaderNodeMapRange'); r.inputs['From Min'].default_value = .3; r.inputs['From Max'].default_value = .7; r.inputs['To Min'].default_value = .78; r.inputs['To Max'].default_value = 1.14; L.new(n.outputs[0], r.inputs['Value'])
    k = N.new('ShaderNodeMath'); k.operation = 'MULTIPLY'; L.new(g.outputs[0], k.inputs[0]); L.new(r.outputs[0], k.inputs[1]); v = N.new('ShaderNodeVectorMath'); v.operation = 'SCALE'; v.inputs[0].default_value = c; L.new(k.outputs[0], v.inputs['Scale']); L.new(v.outputs[0], p.inputs['Base Color'])
    p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal; p.inputs['Coat Weight'].default_value = coat; p.inputs['Coat Roughness'].default_value = .2; p.inputs['Subsurface Weight'].default_value = 0 if metal else sss; p.inputs['Subsurface Radius'].default_value = (.1, .06, .05); p.inputs['Subsurface Scale'].default_value = 1
    q = N.new('ShaderNodeTexNoise'); q.inputs['Scale'].default_value = 3.2; q.inputs['Detail'].default_value = 6; L.new(pos, q.inputs['Vector']); b = N.new('ShaderNodeBump'); b.inputs['Distance'].default_value = .09 * bump; b.inputs['Strength'].default_value = .55; L.new(q.outputs[0], b.inputs['Height'])
    if prints: t = F.node(m.node_tree, pos, os.path.join(OBJ, 'prints'), (1, 2, 3), 1.9); f = N.new('ShaderNodeBump'); f.inputs['Distance'].default_value = 16 * .0042 * prints; L.new(t.outputs['Color'], f.inputs['Height']); L.new(b.outputs[0], f.inputs['Normal']); b = f
    L.new(b.outputs[0], p.inputs['Normal']); MATS[key] = m; return m
def metal(col='#b87a4a', rough=.3): return clayish(col, rough, 1., .35, .5, dirt=.25)
def glow(col, e=6):
    key = ('g', col, e)
    if key not in MATS: m, N, L, p = nodes('glow'); p.inputs['Base Color'].default_value = (0, 0, 0, 1); p.inputs['Emission Color'].default_value = (*lin(col), 1); p.inputs['Emission Strength'].default_value = e; MATS[key] = m
    return MATS[key]
def glass(rough=.02):
    key = ('gl', rough)
    if key not in MATS:                                 # thin glass: only the reflection, everything else goes straight through
        m, N, L, p = nodes('glass'); t = N.new('ShaderNodeBsdfTransparent'); g = N.new('ShaderNodeBsdfGlossy'); g.inputs['Roughness'].default_value = rough; g.inputs['Roughness'].default_value = .2; x = N.new('ShaderNodeMixShader'); x.inputs[0].default_value = .02; L.new(t.outputs[0], x.inputs[1]); L.new(g.outputs[0], x.inputs[2]); o = next(n for n in N if n.type == 'OUTPUT_MATERIAL'); L.new(x.outputs[0], o.inputs['Surface']); MATS[key] = m
    return MATS[key]
def picture(path, e=1.6, gloss=.12):                    # a lit screen behind shiny glass
    m, N, L, p = nodes('pic'); t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(path); t.extension = 'CLIP'; L.new(t.outputs['Color'], p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = e; p.inputs['Base Color'].default_value = (.004, .005, .004, 1); p.inputs['Roughness'].default_value = .3; p.inputs['Specular IOR Level'].default_value = .12; return m
def printed(path, rough=.7):
    m, N, L, p = nodes('print'); t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(path); L.new(t.outputs['Color'], p.inputs['Base Color']); p.inputs['Roughness'].default_value = rough; return m
def put(o, m, M=None):
    if m: o.data.materials.clear(); o.data.materials.append(m)
    if M is not None: o.matrix_world = M
    return o
def smoothed(o): o.data.polygons.foreach_set('use_smooth', [True] * len(o.data.polygons)); return o
def box(p, s, m, rnd=.08, rot=(0, 0, 0)):               # s = full size
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object; o.scale = s; bpy.ops.object.transform_apply(scale=True); b = o.modifiers.new('b', 'BEVEL'); b.width = min(rnd, min(s) * .48); b.segments = 5; bpy.ops.object.modifier_apply(modifier='b'); return smoothed(put(o, m, At(*p) @ ZE(*rot)))
def cyl(p, r, h, m, rot=(0, 0, 0), rnd=.04, r2=None):   # along y
    bpy.ops.mesh.primitive_cone_add(vertices=64, radius1=r, radius2=r if r2 is None else r2, depth=h); o = bpy.context.object; b = o.modifiers.new('b', 'BEVEL'); b.width = min(rnd, h * .45, r * .45); b.segments = 4; bpy.ops.object.modifier_apply(modifier='b'); return smoothed(put(o, m, At(*p) @ ZE(*rot) @ Rot(-90, 'X')))
def ball(p, r, m): bpy.ops.mesh.primitive_uv_sphere_add(segments=40, ring_count=24, radius=1); return smoothed(put(bpy.context.object, m, At(*p) @ Matrix.Diagonal((*(r if np.ndim(r) else (r, r, r)), 1))))
def tube(P, r, m, closed=False):
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 6; s = c.splines.new('POLY'); s.points.add(len(P) - 1); s.use_cyclic_u = closed; s.use_smooth = True
    for a, p in zip(s.points, P): a.co = (*p, 1)
    o = bpy.data.objects.new('t', c); bpy.context.scene.collection.objects.link(o); o.data.materials.append(m); return o
def rope(P, r, m, n=6): return tube(curve(P, n), r, m)
def frame(x, y, z, w, h, r, m, rnd=.25):                # a rounded rectangle of tube
    P = []; a, b = w / 2 - rnd, h / 2 - rnd
    for cx, cy, a0 in ((a, b, 0), (-a, b, 90), (-a, -b, 180), (a, -b, 270)): P += [(x + cx + rnd * math.cos(math.radians(a0 + t)), y + cy + rnd * math.sin(math.radians(a0 + t)), z) for t in range(0, 91, 10)]
    return tube(P, r, m, True)
def text(s, font, p, size, m, deep=.02, align='CENTER', rot=(0, 0, 0), space=1., lead=1.):
    c = bpy.data.curves.new('x', 'FONT'); c.body = s; c.font = bpy.data.fonts.load(font, check_existing=True); c.size = size; c.extrude = deep; c.bevel_depth = min(.012, deep * .4) * (size > .5); c.align_x = align; c.align_y = 'CENTER'; c.space_character = space; c.space_line = lead
    o = bpy.data.objects.new('x', c); bpy.context.scene.collection.objects.link(o); o.data.materials.append(m); o.matrix_world = At(*p) @ ZE(*rot); return o
def tube_screen(x, y, z, w, h, path, e=1.7, bulge=.12, rnd=.10):       # a picture tube, with the glass blown forward and round corners
    n = 48; u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(-1, 1, n)); q = 1 / np.maximum(1, (np.abs(u) ** 14 + np.abs(v) ** 14) ** (1 / 14)); X, Y = u * q, v * q; Z = bulge * (1 - X * X) * (1 - Y * Y) ** .7
    V = np.stack([X * w / 2 + x, Y * h / 2 + y, Z + z], -1).reshape(-1, 3); i = np.arange(n * n).reshape(n, n); f = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4); me = bpy.data.meshes.new('s'); me.from_pydata(V.tolist(), [], f.tolist()); uv = me.uv_layers.new().data; co = np.stack([X * .5 + .5, Y * .5 + .5], -1).reshape(-1, 2)
    for l in me.loops: uv[l.index].uv = co[l.vertex_index]
    o = bpy.data.objects.new('s', me); bpy.context.scene.collection.objects.link(o); return smoothed(put(o, picture(path, e)))
def card(x, y, z, w, h, path, rot=(0, 0, 0), bend=.05):  # printed cardboard, a little bent
    n = 14; u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(-1, 1, n)); V = np.stack([u * w / 2, v * h / 2, bend * u * u + bend * .4 * v], -1).reshape(-1, 3); i = np.arange(n * n).reshape(n, n); f = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4); me = bpy.data.meshes.new('k'); me.from_pydata(V.tolist(), [], f.tolist()); uv = me.uv_layers.new().data; co = np.stack([u * .5 + .5, v * .5 + .5], -1).reshape(-1, 2)
    for l in me.loops: uv[l.index].uv = co[l.vertex_index]
    o = bpy.data.objects.new('k', me); bpy.context.scene.collection.objects.link(o); s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = .025; s.offset = -1; return smoothed(put(o, printed(path), At(x, y, z) @ ZE(*rot)))
def lamp(p, col, e, size, to=None, kind='AREA', spread=60):
    l = bpy.data.lights.new('l', kind); l.color = lin(col); l.energy = e
    if kind == 'AREA': l.size = size
    else: l.shadow_soft_size = size
    if kind == 'SPOT': l.spot_size = math.radians(spread); l.spot_blend = .6
    o = bpy.data.objects.new('l', l); o.location = p; bpy.context.scene.collection.objects.link(o); o.rotation_mode = 'QUATERNION'
    if to is not None: o.rotation_quaternion = (Vector(to) - Vector(p)).to_track_quat('-Z', 'Y')
    o.visible_camera = False; return o
def curtain(x0, x1, y0, y1, z, col, folds=16, deep=.22, seed=0):
    nx = int(folds * 26); x, y = np.meshgrid(np.linspace(x0, x1, nx), np.linspace(y0, y1, 60)); t = (x - x0) / (x1 - x0) * folds * 6.283; low = 1 - (y - y0) / (y1 - y0); Z = z + deep * (np.sin(t + .8 * np.sin(t * .31 + seed) + low * .5 * np.sin(t * .17)) + .3 * np.sin(t * 2.3 + seed))
    V = np.stack([x, y, Z], -1).reshape(-1, 3); i = np.arange(x.size).reshape(x.shape); f = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4); me = bpy.data.meshes.new('c'); me.from_pydata(V.tolist(), [], f.tolist()); o = bpy.data.objects.new('c', me); bpy.context.scene.collection.objects.link(o)
    m, N, L, p = nodes('velvet'); p.inputs['Base Color'].default_value = (*lin(col), 1); p.inputs['Roughness'].default_value = .85; p.inputs['Sheen Weight'].default_value = .8; p.inputs['Sheen Roughness'].default_value = .35; p.inputs['Sheen Tint'].default_value = (*[min(1, c * 2.5 + .05) for c in lin(col)], 1); return smoothed(put(o, m))
def heart(cx, cy, z, s, n=60): return [(cx + s * 16 * math.sin(t) ** 3 / 16, cy + s * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 16, z) for t in np.arange(n) * 2 * math.pi / n]
def bulbs(P, r=.07, col='#ffd890', e=7, off=()):
    for i, p in enumerate(P): cyl((p[0], p[1], p[2] - r * .5), r * .8, r * .8, metal('#a87430'), (90, 0, 0), .01); ball(p, r, glow(col, e) if i not in off else glow('#5a3a1c', .3))
def along(P, n, closed=True):                            # n points evenly on a line
    Q = np.array(P + P[:1] if closed else P, float); l = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(Q, axis=0), axis=1))]); t = np.linspace(0, l[-1], n + 1 if closed else n)[:n]; return [tuple(np.interp(a, l, Q[:, j]) for j in range(3)) for a in t]

def kept(name, make):                                    # a finished sculpture, from the shelf if it is there
    f = os.path.join(LIB, name + '.blend')
    if not os.path.exists(f): bpy.ops.wm.read_factory_settings(use_empty=True); W.seam = .12; W.step = .0135; o = make(); o.name = 'kept'; bpy.data.libraries.write(f, {o}, fake_user=True); print('SCULPTED', name, flush=True)
    return f
def person(name, mood='idle'):
    def make(): f, skin, rim, rim2, kw = restyle(name); m = Mood(mood); return sculpt(lambda: f(m), skin, boil=m.boil, **kw)
    return kept(f'{name}_{mood}', make)
def host(mood='talk', broken=False): return kept(f"chip_{'broken' if broken else mood}", lambda: chip.make(mood, broken))
def bring(f, p, s=1., turn=0):
    with bpy.data.libraries.load(f) as (a, b): b.objects = ['kept']
    o = b.objects[0]; bpy.context.scene.collection.objects.link(o); o.matrix_world = At(*p) @ Rot(turn, 'Y') @ Matrix.Scale(s, 4); return o
def hand(name, pose, col, cuff, size=1.): return kept(name, lambda: sculpt(lambda: (Zt([(0, .25, 0), (0, 1.0, 0)], [.16, .12], cuff, .04), Zt([(0, .95, 0), (0, 1.14, 0)], [.135, .125], '#ece2c8', .015), paw((0, 1.24, 0), (0, 1, 0), (0, 0, 1), col, 1, 1.25, pose, skin=.4)), pressed(.5, 40, 1, 5), knead=0, wash=.2, brush=.08, mottle=.06, dull=0, blot=.03, mat=newmat('hand', rough=.46, prints=1., seed=5)))

# ---------------------------------------------------------------- flat pictures for the screens and cards, drawn in pixels, y down
def flat(name, w, h, items, bg='#000000', crt=True, tint=None):
    bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = 8; s.cycles.use_denoising = False; s.render.threads_mode = 'FIXED'; s.render.threads = THREADS; s.view_settings.view_transform = 'Standard'; s.cycles.max_bounces = 0; s.cycles.transparent_max_bounces = 16
    wd = bpy.data.worlds.new('w'); s.world = wd; wd.use_nodes = True; next(n for n in wd.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (*lin(bg), 1)
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = max(w, h); c.clip_end = 1000; o = bpy.data.objects.new('c', c); o.location = (w / 2, -h / 2, 500); s.collection.objects.link(o); s.camera = o; r = s.render; r.resolution_x, r.resolution_y = w, h
    for i, it in enumerate(items):
        k, x, y, *a = it; z = i * .5
        if k == 'text': t, size, col, font, al = (a + [TV, 'LEFT'][len(a) - 3:])[:5]; o = text(t, font, (x, -y, z), size, glow(col, 1), 0, al)
        elif k == 'rect': bpy.ops.mesh.primitive_plane_add(size=1); o = put(bpy.context.object, glow(a[2], 1), At(x + a[0] / 2, -y - a[1] / 2, z) @ Matrix.Diagonal((a[0], a[1], 1, 1)))
        elif k == 'pic':
            path, wide = a[0], a[1]; im = bpy.data.images.load(path); W_, H_ = im.size; bpy.ops.mesh.primitive_plane_add(size=1); m, N, L, p = nodes('p'); t = N.new('ShaderNodeTexImage'); t.image = im; e = N.new('ShaderNodeEmission'); L.new(t.outputs['Color'], e.inputs[0]); e.inputs[1].default_value = a[2] if len(a) > 2 else 1; q = N.new('ShaderNodeBsdfTransparent'); mx = N.new('ShaderNodeMixShader'); L.new(t.outputs['Alpha'], mx.inputs[0]); L.new(q.outputs[0], mx.inputs[1]); L.new(e.outputs[0], mx.inputs[2]); L.new(mx.outputs[0], next(n for n in N if n.type == 'OUTPUT_MATERIAL').inputs['Surface']); put(bpy.context.object, m, At(x + wide / 2, -y - wide * H_ / W_ / 2, z) @ Matrix.Diagonal((wide, wide * H_ / W_, 1, 1)))
    f = os.path.join(LIB, 'pic_' + name + '.png'); r.image_settings.file_format = 'PNG'; r.filepath = f; bpy.ops.render.render(write_still=True); a = load(f)[..., :3]
    if tint: g = a @ np.array([.35, .5, .15]); a = g[..., None] * np.array(tint)
    if crt:                                               # phosphor glow, scanlines, darker corners
        a = a + soft(a, max(1, h // 160)) * .30 + soft(a, h // 28) * .18; y, x = np.mgrid[0:h, 0:w]; p = max(3, h // 150); a = a * (.80 + .28 * np.cos(y * 2 * math.pi / p))[..., None]; a = a * (1 - .45 * np.clip(np.hypot((x / w - .5) * 1.5, (y / h - .5) * 1.5) - .45, 0, 1))[..., None] + np.array((.006, .016, .008))
    store(f, np.clip(a, 0, 1)); return f
face = lambda n, k='idle': os.path.join(RAW, f'new_{n}_{k}.png')

def wall_with_arch(P, x0, x1, y0, y1, z, m, deep=.12):      # a plate with an arched hole
    c = bpy.data.curves.new('a', 'CURVE'); c.dimensions = '2D'; c.fill_mode = 'BOTH'; c.extrude = deep; c.bevel_depth = .03
    for Q in ([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], P):
        s = c.splines.new('POLY'); s.points.add(len(Q) - 1); s.use_cyclic_u = True
        for a, q in zip(s.points, Q): a.co = (q[0], q[1], 0, 1)
    o = bpy.data.objects.new('a', c); bpy.context.scene.collection.objects.link(o); o.data.materials.append(m); o.location = (0, 0, z)
def start(view, cy, dist, amb=.05, sky=(.3, .35, .6)):
    MATS.clear(); studio(1920, 1080, 1, 40 if PRE else 64, transparent=False, view=view, cy=cy, amb=amb); s = bpy.context.scene
    for o in [o for o in bpy.data.objects if o.type == 'LIGHT']: bpy.data.objects.remove(o)
    s.camera.location = (0, cy, dist); s.camera.data.angle = 2 * math.atan(view / 2 / dist); s.cycles.max_bounces = 6; s.cycles.transparent_max_bounces = 12; s.cycles.use_denoising = True; s.cycles.sample_clamp_indirect = 4; s.render.resolution_percentage = 50 if PRE else 100
    next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (*sky, 1); s.render.image_settings.file_format = 'OPEN_EXR'; s.render.image_settings.color_mode = 'RGB'
def finish(name, bloom=.5, vig=.5):
    f = os.path.join(LIB, name + '.exr'); shoot(f); a = np.maximum(load(f)[..., :3], 0); h, w = a.shape[:2]; k = h / 1080; hot = np.minimum(np.maximum(a - .85, 0), 4); a = a + (soft(hot, max(1, int(5 * k))) * .35 + soft(hot, int(26 * k)) * .30 + soft(hot, int(90 * k)) * .22) * bloom
    y, x = np.mgrid[0:h, 0:w]; a = a * (1 - vig * np.clip(np.hypot((x / w - .5) * 1.7, (y / h - .5) * 1.5) - .6, 0, 1))[..., None]; store(os.path.join(OBJ, f'show_{name}.png'), tone(a)); print('SHOW', name, flush=True)

def booth(x, y, z, w, h, d, who, s, red='#8c2430', gold='#c8923c', title='CHIP STERLING'):       # a coin operated host in his glass box; y = where the glass begins
    M, G = clayish(red, .38, coat=.4), metal(gold, .28); box((x, y / 2, z), (w + .3, y, d + .3), M, .10); box((x, y - .02, z), (w + .5, .16, d + .5), G, .06); box((x, y + h + .04, z), (w + .5, .18, d + .5), G, .06); box((x, y + h + .42, z), (w + .3, .66, d + .2), M, .12); box((x, y + h / 2, z - d / 2), (w, h, .06), clayish('#23384c', .7), .02)
    for sx in (-1, 1): [tube([(x + sx * w / 2, y, z + sz * d / 2), (x + sx * w / 2, y + h, z + sz * d / 2)], .055, G) for sz in (-1, 1)]
    curtain(x - w / 2, x + w / 2, y, y + h, z - d / 2 + .14, '#6a1838', 9, .05); bring(who, (x, y - .28 * s, z - .05), s);
    text(title, BY, (x, y + h + .42, z + d / 2 + .14), w * .150, glow('#f2e2b4', .85), .02); bulbs(along([(x - w / 2 - .02, y + h + .68, z + d / 2 + .12), (x + w / 2 + .02, y + h + .68, z + d / 2 + .12)], 11, False), .045); bulbs(along([(x - w / 2 - .02, y + h + .16, z + d / 2 + .12), (x + w / 2 + .02, y + h + .16, z + d / 2 + .12)], 11, False), .045)
    lamp((x, y + h - .05, z + d * .42), '#ffd8a0', 26 * w, .5, (x, y + h * .45, z)); lamp((x - w * .4, y + .3, z + d * .4), '#ff70a0', 2.2 * w, .5, (x, y + h * .5, z))

# ---------------------------------------------------------------- 1: the studio itself is the screen
def stage():
    beings = (('kevin', 'KEVIN', 3, 'NORMAL MAN'), ('moloo', 'MOLOO', 6, 'NO BONES'), ('nefer', 'NEFER', 2, 'EX: 4000 BC')); who = [person(n, k) for (n, *_), k in zip(beings, ('idle', 'love', 'idle'))]; ch = host('talk'); hd = hand('hand_cue', 'sheet', '#7a9a5a', '#26222c')
    tick = flat('tick', 2200, 150, [('text', 40, 76, 'CHIP:', 96, AMBER), ('text', 330, 76, 'MOLOO! NO BONES, NO BRAIN, NO PLANS. YOUR QUESTION?', 96, GREEN)])
    tags = [flat('tag' + n, 600, 330, [('text', 300, 74, t, 120, GREEN, TV, 'CENTER')] + [('rect', 62 + 49 * i, 150, 38, 60, PINK if i < v * 1 + 3 else '#1c3a1c') for i in range(10)] + [('text', 300, 268, u, 64, AMBER, TV, 'CENTER')]) for n, t, v, u in beings]
    cues = [flat(f'cue{i}', 900, 290, [('text', 450, 128, t, 96, '#1c1420', CH, 'CENTER')], '#f2ead2', False) for i, t in enumerate(('WHO DID YOU\nDRIFT INTO TODAY?', 'WHAT DO YOU REGRET\nA LITTLE BIT?', 'NEFER, ARE YOU\nEVEN LISTENING?'))]
    start(13.0, 3.35, 15, .03); U = .98
    box((0, U / 2, -.6), (20, U, 3.6), clayish('#4a1c34', .35, prints=.5, coat=.4), .08); bulbs([(x, U - .12, 1.26) for x in np.arange(-7, 7.1, .5)], .05)
    M = clayish('#3a2030', .22, prints=.4, bump=.3, coat=.6); box((0, -.1, -1), (24, .2, 12), M, .02)
    for i in range(-6, 7): box((i * 1.9, .012, -1), (.05, .02, 12), metal('#a87a3c'), .005)
    curtain(-9, 9, 0, 9, -4.2, '#8c1428', 26, .2); [curtain(sx * 7.6 - 1.3, sx * 7.6 + 1.3, 0, 9, -2.2, '#5c0c24', 5, .2, 3) for sx in (-1, 1)]
    H = heart(1.75, 3.85, -3.1, 2.60); tube(H, .22, clayish('#d83c64', .36, coat=.5), True); bulbs(along([(a, b, c + .25) for a, b, c in H], 44), .085); H2 = heart(1.75, 3.85, -3.0, 2.08); tube(H2, .045, glow('#ff4a8a', 5), True)
    booth(-4.35, 1.45 + U, .0, 2.45, 2.42, 1.7, ch, .93); face_ = .0 + .85 + .16
    box((-4.7, .82 + U, face_), (.5, .62, .06), metal('#c8923c'), .04); box((-4.7, .88 + U, face_ + .03), (.06, .26, .04), clayish('#0a0608', .6), .01); text('25', BY, (-4.7, .62 + U, face_ + .05), .16, clayish('#3a1a10', .5), .01); box((-3.85, .92 + U, face_), (.95, .12, .08), metal('#c8923c'), .03); box((-3.85, .92 + U, face_ + .035), (.8, .035, .04), clayish('#0a0608', .6), .005)
    for i, ((n, t, v, u), f) in enumerate(zip(beings, who)):
        x = -.72 + i * 2.48; c = ('#2a6a74', '#c8743a', '#5a3a7a')[i]; box((x, .72 + U, .1), (2.0, 1.44, .9), clayish(c, .4, coat=.3), .18); box((x, 1.46 + U, .1), (2.2, .16, 1.08), clayish('#e8d8b0', .4, coat=.3), .07); box((x, .76 + U, .54), (1.62, .98, .10), metal('#b87a4a'), .06); tube_screen(x, .76 + U, .60, 1.42, .78, tags[i], 1.9, .06); bring(f, (x, 1.42 + U, -.45), .80, (6, 0, -8)[i]); [ball((x + s * .9, 1.60 + U, .5), .06, glow('#ffd890', 7 if i == 1 else .4)) for s in (-1, 1)]
    box((0, 6.36, .4), (12.0, .72, .3), clayish('#2c2a34', .35, .9), .12); frame(0, 6.36, .58, 11.8, .62, .05, metal('#b87a4a'), .2); tube_screen(0, 6.36, .56, 11.5, .52, tick, 2.0, .03)
    for x in (-5.2, 5.2): tube([(x, 6.8, .4), (x, 8, .4)], .04, metal('#6a6a70'))
    for i, c in enumerate(cues):
        x = -3.05 + i * 3.05; r = (3, -2, 2.5)[i]; z = 4.2; card(x, 1.40 + .05 * (i == 1), z, 2.62, .844, c, (-4, 0, r), .03); bring(hd, (x + (.95, -.95, .95)[i], -.56, z - .125), 1.05)
    lamp((-1, 9, 7), '#ffe2b8', 1500, 2, (0, 1.5, 0)); lamp((-7, 6, 5), '#ff7ab0', 380, 1.5, (0, 2, 0)); lamp((8, 6, 3), '#5ab0ff', 420, 1.5, (2, 2, -.5)); [lamp((x, 7.5, 2.4), '#fff0d0', 520, .3, (x, 3.1, -.4), 'SPOT', 26) for x in (-.72, 1.76, 4.24)]; lamp((1.76, 1, -2.4), '#ff4a80', 160, 1.5, (1.76, 4, -4)); lamp((0, 1.5, 8), '#ffe8c8', 90, 1, (0, .5, 4))
    finish('stage')

# ---------------------------------------------------------------- 2: the old player, grown into a television with the host built in
def console():
    ch = host('talk'); pl = [f for f in sorted(os.listdir(RAW)) if f.startswith('place_') and f.endswith('.png')]; bg = next((f for f in pl if 'roof' in f), pl[0]); print(pl)
    main = flat('main', 1400, 900, [('pic', 0, -200, os.path.join(RAW, bg), 1400, .75), ('pic', 330, 40, face('praxa', 'talk'), 760), ('rect', 0, 726, 1400, 174, '#041004'), ('text', 40, 772, 'PRAXA', 58, AMBER), ('text', 40, 846, 'My planet has no word for love. We have nine for the invoice.', 50, GREEN), ('text', 1360, 50, 'ROUND 2', 58, AMBER, TV, 'RIGHT'), ('text', 40, 50, 'LIVE', 58, '#ff5a4a')])
    ans = [flat(f'ans{i}', 700, 200, [('text', 350, 100, t, 84, c, TV, 'CENTER')]) for i, (t, c) in enumerate((('Itemize it\nfor me', GREEN), ('I pay in\ncompliments', GREEN), ('Threaten to\ninvade first', GREEN)))]
    low = flat('low', 1500, 90, [('text', 30, 46, 'CHIP: She negotiated the end of two wars, folks! And started three!', 56, AMBER)])
    fort = flat('fort', 640, 420, [('rect', 16, 16, 608, 6, '#8c2436'), ('rect', 16, 398, 608, 6, '#8c2436'), ('text', 320, 90, 'YOUR FORTUNE', 58, '#8c2436', CH, 'CENTER'), ('text', 320, 205, 'SHE HAS SEEN YOUR', 44, '#2a1c20', CH, 'CENTER'), ('text', 320, 265, 'FILE. BE HONEST.', 44, '#2a1c20', CH, 'CENTER'), ('text', 320, 350, 'LOG 0419', 60, '#7a6a4c', TV, 'CENTER')], '#efe2bd', False)
    start(12.9, 3.36, 17, .10, (.35, .4, .6)); iron, cop, bone = clayish('#4a4c5e', .36, .85, .5, .45), metal('#b8703c', .28), clayish('#d8c8a0', .45, prints=.6)
    box((0, 3.4, -.9), (14, 8, 1.2), iron, .1)
    # the tube
    box((-1.95, 4.32, -.22), (7.95, 4.7, .5), iron, .3); frame(-1.95, 4.32, .08, 7.6, 4.36, .13, cop, .5); frame(-1.95, 4.32, .10, 7.15, 3.92, .07, metal('#8a5a34'), .4); box((-1.95, 4.32, -.02), (7.1, 3.9, .12), clayish('#08080a', .5, prints=0), .3); tube_screen(-1.95, 4.32, .05, 6.85, 3.72, main, 1.55, .16)
    # ribs and vertebrae between the two halves, from the old skin
    for i in range(16): y = 1.9 + i * .315; ball((2.18, y, .12), (.19, .13, .19), metal('#c8a07a' if i % 4 else '#b8602c', .3)); [rope([(2.18 + s * .1, y, .12), (2.18 + s * .30, y + .05, .10), (2.18 + s * .42, y - .05, -.02)], .035, bone, 4) for s in (-1, 1)]
    # the niche he lives in
    x, y0, w, h = 4.22, 1.95, 3.0, 3.6; arch = lambda k: [(x - w / 2 - k, y0, 0), (x - w / 2 - k, y0 + h * .62, 0)] + [(x - math.cos(t) * (w / 2 + k), y0 + h * .62 + math.sin(t) * (w / 2 + k), 0) for t in np.linspace(.05, math.pi - .05, 24)] + [(x + w / 2 + k, y0 + h * .62, 0), (x + w / 2 + k, y0, 0)]
    box((x, y0 + 1.8, -.36), (w + .3, h + 1.2, .3), clayish('#2a1430', .7), .05); curtain(x - w / 2, x + w / 2, y0, y0 + 4.0, -.14, '#7a1838', 11, .06); tube([(a, b, .42) for a, b, c in arch(.10)], .17, clayish('#a02c44', .35, coat=.5)); tube([(a, b, .55) for a, b, c in arch(-.06)], .05, cop); bulbs(along([(a, b, .60) for a, b, c in arch(.12)], 25, False), .062)
    wall_with_arch([(a, b) for a, b, c in arch(.12)], x - 2.02, x + 2.6, y0 - .2, y0 + 4.95, .22, iron); bring(ch, (x, y0 - .22, .32), 1.16); box((x, y0 - .08, .85), (w + .7, .24, .9), cop, .08); tube(heart(x, y0 + 4.12, .72, .34), .07, clayish('#d83c64', .3, coat=.6), True); ball((x, y0 + 4.13, .66), (.2, .2, .08), glow('#ff4a80', 5)); text('CHIP STERLING', BY, (x, y0 - .08, 1.32), .27, clayish('#1a0804', .7, prints=0), .02); box((x, y0 - .08, 1.29), (2.5, .19, .03), clayish('#f2e2b4', .4, coat=.3, prints=0, dirt=.8), .01)
    lamp((x - .3, y0 + 3.0, 1.6), '#ffdca8', 60, .5, (x, y0 + 1.6, .5)); lamp((x + 1.2, y0 + .4, 1.3), '#ff6aa0', 5, .6, (x, y0 + 1.8, .4))
    # his line, under the tube
    box((-1.95, 1.72, .0), (7.6, .50, .4), iron, .1); frame(-1.95, 1.72, .22, 7.4, .46, .04, cop, .15); tube_screen(-1.95, 1.72, .20, 7.2, .38, low, 1.9, .02)
    # the tone of voice
    for i, (t, v) in enumerate((('WARM', .5), ('WEIRD', .75), ('FLIRT', .85), ('MENACE', .2), ('JOKES', .55))):
        a = -5.50 + i * .66; box((a, .86, .02), (.17, 1.02, .12), clayish('#060606', .5, prints=0), .06); frame(a, .86, .09, .22, 1.08, .028, cop, .10); box((a, .40 + v * .92, .16), (.42, .17, .22), bone, .06); box((a, .40 + v * .92, .28), (.30, .035, .02), glow(GREEN, 3), .008); text(t, BY, (a, .15, .06), .175, glow('#f2e2b4', .85), .01); [box((a + s * .20, .46 + .2 * j, -.02), (.09, .025, .06), bone, .01) for s in (-1, 1) for j in range(5)]
    # three answers
    for i, (c, lit) in enumerate((('#d02c48', 0), ('#e8a024', 1), ('#48b830', 0))):
        a = -1.62 + i * 1.72; box((a, 1.10, .0), (1.60, .58, .3), iron, .08); frame(a, 1.10, .16, 1.52, .50, .035, cop, .12); tube_screen(a, 1.10, .15, 1.42, .41, ans[i], 1.9, .02); cyl((a, .42, .10), .40, .30, cop, (90, 0, 0), .08); [ball((a + .345 * math.cos(q), .42 + .345 * math.sin(q), .25), .03, metal('#7a4a24')) for q in np.arange(12) * .5236]; cyl((a, .42, .24), .285, .22, glow(c, 2.4 if lit else .28), (90, 0, 0), .10); ball((a, .42, .30), (.27, .27, .10), clayish(c, .12, prints=0, bump=0, coat=1)); text('ABC'[i], BY, (a, .42, .41), .30, glow('#fff4d8', 2.2 if lit else .9), .008)
        if lit: lamp((a, .42, .75), c, 5, .2, (a, .42, 0))
    # the card slot
    box((4.22, 1.56, .50), (3.2, .62, 1.16), clayish('#7a2034', .4, coat=.4), .12); box((4.22, .78, .0), (2.9, 1.5, .4), clayish('#7a2034', .4, coat=.4), .16); box((4.22, 1.16, .24), (2.3, .22, .14), cop, .06); box((4.22, 1.13, .31), (2.05, .06, .04), clayish('#050405', .6, prints=0), .01); card(4.22, .55, .44, 1.80, 1.18, fort, (-9, 0, -1.5), .03)
    lamp((-3, 9, 9), '#fff0dc', 620, 3, (0, 3, 0)); lamp((9, 5, 7), '#7ab8ff', 260, 2, (2, 2, 0)); lamp((-9, 1, 6), '#ff9a5a', 200, 2, (-2, 2, 0)); lamp((0, -1.4, 6), '#ffe0c0', 60, 2, (0, .6, 0))
    finish('console', .4)

# ---------------------------------------------------------------- 3: you stand in front of his machine
def machine():
    ch = host('talk'); ballp = flat('ball', 900, 900, [('rect', 0, 0, 900, 900, '#0c1c3c'), ('pic', 130, 130, face('soll', 'love'), 640, 1.1)], crt=False)
    say = flat('say', 1500, 420, [('rect', 24, 24, 1452, 7, '#8c2436'), ('rect', 24, 389, 1452, 7, '#8c2436'), ('text', 750, 100, 'SOLL HAS WATCHED YOU FROM ORBIT', 66, '#2a1c20', CH, 'CENTER'), ('text', 750, 195, 'FOR ELEVEN YEARS AND WANTS TO KNOW:', 66, '#2a1c20', CH, 'CENTER'), ('text', 750, 310, 'WHY DO YOU SING TO THE FRIDGE?', 76, '#8c2436', CH, 'CENTER')], '#f0e4c0', False)
    pls = [flat(f'pl{i}', 760, 220, [('text', 380, 110, t, 90, '#f6e2ac', CH, 'CENTER')], c, False) for i, (t, c) in enumerate((('IT SINGS\nBACK', '#7a1c30'), ('YOU LIKED THE\nSECOND VERSE', '#1c5058'), ('THAT WAS NOT\nTHE FRIDGE', '#5a4414')))]
    met = [('zib', 'YES', '#3a7a3c'), ('dale', 'EX', '#a02c2c'), ('fen', 'YES', '#3a7a3c'), ('orlo', 'NO', '#a02c2c'), ('bubo', '?', '#6a5a4a'), (None, '', '')]
    pics = [flat('met_' + (n or 'none'), 300, 380, ([('pic', 12, 12, face(n), 276), ('rect', 0, 318, 300, 62, '#efe2bd'), ('text', 150, 350, n.upper(), 44, '#2a1c20', CH, 'CENTER'), ('text', 226, 60, s, 84, c, CH, 'CENTER')] if n else [('text', 150, 180, '?', 220, '#8a7a5c', CH, 'CENTER')]), '#cdb98c' if n else '#4a3a2c', False) for n, s, c in met]
    start(13.7, 3.32, 16, .05); red, gold, cream, teal = clayish('#8a1c2a', .32, coat=.5), metal('#cf9a40', .25), clayish('#ecd9a8', .42, coat=.3), clayish('#1f5a60', .36, coat=.4)
    box((0, 3.4, -2.2), (16, 9, .4), clayish('#1c1624', .8), .05)
    # the cabinet: three bays
    for x, w in ((-4.55, 2.9), (4.55, 2.9)): box((x, 3.0, -.5), (w, 7.4, 1.6), red, .16); box((x, 3.15, .32), (w - .45, 4.35, .10), teal, .10); frame(x, 3.15, .40, w - .40, 4.45, .055, gold, .2)
    box((0, .55, -.2), (6.4, 2.4, 2.2), red, .16); box((0, 1.78, .1), (6.5, .20, 2.7), gold, .07); box((0, 6.36, .1), (13, 1.0, 1.9), red, .2); box((0, 5.86, .2), (6.6, .16, 1.9), gold, .06)
    for sx in (-1, 1): [ball((sx * 3.1, 1.95 + i * .245, .75), (.13, .125, .13), gold if i % 2 else cream) for i in range(16)]
    curtain(-3.1, 3.1, 1.8, 5.9, -1.35, '#3c1460', 18, .10); [curtain(sx * 2.62 - .42, sx * 2.62 + .42, 1.8, 5.9, .10, '#a01c34', 4, .07, 2) for sx in (-1, 1)]; [ball((x, y, -1.15), .022, glow('#ffe8b0', 9)) for x, y in ((-2.0, 5.3), (-1.5, 4.5), (1.7, 5.4), (2.05, 4.6), (1.3, 4.9), (-1.9, 3.7), (2.0, 3.5), (-1.1, 5.5))]
    bring(ch, (0, 2.0, -.42), 1.36)
    # AREA 69 above, in bulbs
    text('AREA 69', BY, (0, 6.42, 1.12), .92, glow('#ffb84a', 1.7), .06); bulbs(along([(-6.05, 6.76, 1.1), (-2.3, 6.76, 1.1)], 13, False) + along([(2.3, 6.76, 1.1), (6.05, 6.76, 1.1)], 13, False) + along([(-6.05, 6.02, 1.1), (6.05, 6.02, 1.1)], 37, False), .055, off=(4, 21)); text('YOUR HOST', BY, (-4.3, 6.4, 1.1), .40, glow('#f2e2b4', .85), .03); text('KNOWS ALL', BY, (4.3, 6.4, 1.1), .40, glow('#f2e2b4', .85), .03)
    # the crystal ball with whoever is on
    cyl((0, 1.92, 1.45), .54, .20, gold, (0, 0, 0), .06, .40); o = ball((0, 2.54, 1.45), .66, None); m = picture(ballp, 1.5, .03); T = m.node_tree; t = next(n for n in T.nodes if n.type == 'TEX_IMAGE'); c = T.nodes.new('ShaderNodeTexCoord'); mp = T.nodes.new('ShaderNodeMapping'); mp.inputs['Location'].default_value = (.5, .5, 0); mp.inputs['Scale'].default_value = (.5, .5, 1); T.links.new(c.outputs['Object'], mp.inputs[0]); T.links.new(mp.outputs[0], t.inputs[0]); put(o, m); lamp((0, 2.6, 2.7), '#7ab0ff', 6, .5, (0, 2.5, 0))
    # the question on a printed card, half out of the slot
    box((0, 1.33, .98), (5.4, .22, .16), gold, .07); box((0, 1.31, 1.07), (5.0, .07, .04), clayish('#050405', .6, prints=0), .01); card(0, .62, 1.30, 4.55, 1.30, say, (-10, 0, .6), .04)
    # left: everyone you met. right: what you say
    text('GUESTS', BY, (-4.55, 5.62, .36), .42, glow('#f2e2b4', .85), .03)
    for i, p in enumerate(pics): a, b = -5.10 + (i % 2) * 1.10, 4.62 - (i // 2) * 1.36; card(a, b, .44, .98, 1.24, p, (0, 0, (-3, 2, 1.5, -2, -1, 3)[i]), .02); ball((a, b + .55, .50), .045, clayish(('#d83c50', '#e8b030', '#3a8ac0')[i % 3], .3, coat=.5))
    text('SAY IT', BY, (4.55, 5.62, .36), .42, glow('#f2e2b4', .85), .03)
    for i, p in enumerate(pls):
        b = 4.55 - i * 1.36; card(4.32, b, .46, 1.72, .92 * .62, p, (0, 0, 0), .0); frame(4.32, b, .48, 1.80, .66, .035, gold, .08); cyl((5.52, b, .42), .27, .16, gold, (90, 0, 0), .05); on = i == 1; ball((5.52, b, .52), (.20, .20, .13), glow('#ff5a4a' if on else '#6a1410', 3 if on else .5));
        if on: lamp((5.4, b, 1.1), '#ff7a5a', 5, .2, (5, b, 0))
    # the coin
    box((-4.55, .05, .42), (1.3, .9, .14), gold, .08); box((-4.55, .17, .52), (.07, .34, .04), clayish('#050405', .6, prints=0), .01); text('INSERT', BY, (-4.55, -.16, .52), .22, glow('#f2e2b4', .85), .01); text('1 COIN\n1 DATE', BY, (4.55, .12, .38), .34, glow('#f2e2b4', .85), .03)
    lamp((0, 5.7, .9), '#ffd8a0', 150, 1.4, (0, 3.2, -.4)); lamp((-2.4, 2.1, .9), '#ff5aa0', 34, .5, (0, 3.6, -.4)); lamp((2.4, 2.1, .9), '#5ac8ff', 34, .5, (0, 3.6, -.4)); lamp((-4, 8, 8), '#ffe4c0', 620, 2.5, (0, 2.5, 0)); lamp((7, 4, 8), '#a8c8ff', 230, 2, (2, 2, 0)); lamp((0, .2, 7), '#ffe0b8', 130, 2, (0, .4, 0)); lamp((-4.2, 1.2, 2.6), '#ffd8a0', 14, .4, (-4.55, .1, .4))
    finish('machine', .45)

# ---------------------------------------------------------------- 4: you run the show from the control room
def control():
    big = flat('big', 1200, 900, [('rect', 0, 0, 1200, 900, '#101830'), ('pic', 180, -30, os.path.join(RAW, 'chip_broken.png'), 830), ('rect', 0, 0, 1200, 74, '#a01818'), ('text', 30, 40, 'CHIP_STERLING.EXE STOPPED RESPONDING', 58, '#fff0e0'), ('rect', 0, 700, 1200, 200, '#040c04'), ('text', 36, 748, '409 CONFLICT: guest already married', 54, GREEN), ('text', 36, 806, 'retrying smile (3 of 5)', 54, GREEN), ('text', 36, 864, 'applause.wav not found', 54, GREEN)])
    a = load(big); q = random.Random(4); h, w = a.shape[:2]; y, x = np.mgrid[0:h, 0:w]; S = np.zeros((h, w))      # sparks out of his forehead, and the picture torn sideways
    for i in range(46): t = q.uniform(-.6, 2.6); r = q.uniform(60, 330); c, s = math.cos(t), -math.sin(t); r0 = r * q.uniform(.55, .85); u = (x - 742) * c + (y - 236) * s; v = -(x - 742) * s + (y - 236) * c - (u / 260) ** 2 * 26 * (1 if c > 0 else -1); S += np.exp(-(v / 2.6) ** 2) * ((u > r0) & (u < r)) * q.uniform(.6, 1.4)
    S += 1.5 * np.exp(-((x - 742) ** 2 + (y - 236) ** 2) / 26 ** 2); S *= y > 78; a[..., :3] += (S + soft(S[..., None], 7)[..., 0] * 1.6)[..., None] * np.array((1, .78, .35)); [a.__setitem__((slice(y0, y0 + n), slice(None)), np.roll(a[y0:y0 + n], d, 1)) for y0, n, d in ((236, 20, 46), (452, 10, -70), (590, 18, 34), (150, 8, 60))]; store(big, a)
    cams = [('velm', 'love', 'VELM', '88%'), ('tubb', 'idle', 'TUBB', '41%'), ('ixi', 'mad', 'IXI', '12%'), ('spindle', 'talk', 'SPINDLE', '63%'), ('umbo', 'idle', 'UMBO', '55%'), ('dibdab', 'mad', 'DIB & DAB', '50%'), ('skrit', 'idle', 'SKRIT', '35%')]
    shots = [flat('cam_' + n, 560, 440, [('rect', 0, 0, 560, 440, c), ('pic', 90, 26, face(n, k), 390), ('rect', 0, 380, 560, 60, '#040a04'), ('text', 16, 412, t, 50, GREEN), ('text', 544, 412, v, 50, PINK, TV, 'RIGHT'), ('text', 16, 34, f'CAM {i + 1}', 46, AMBER)]) for i, ((n, k, t, v), c) in enumerate(zip(cams, ('#3c1440', '#143040', '#401818', '#40300c', '#0c3020', '#381430', '#1c2444')))]
    booth_ = flat('cam_booth', 560, 440, [('rect', 0, 0, 560, 440, '#0a0a0a'), ('text', 280, 180, 'CONFESSION', 74, PINK, TV, 'CENTER'), ('text', 280, 260, '1 NEW TAPE', 60, GREEN, TV, 'CENTER')]); dead = flat('cam_dead', 560, 440, [('pic', 90, 26, face('dale'), 390, .5), ('text', 280, 190, 'ELIMINATED', 86, '#ffffff', TV, 'CENTER')], '#181818', tint=(.8, .85, .9))
    lab = [flat(f'lab{i}', 700, 170, [('text', 350, 54, a, 58, c, TV, 'CENTER'), ('text', 350, 122, b, 50, PALE, TV, 'CENTER')]) for i, (a, b, c) in enumerate((('CUT TO VELM', 'ask about the note', GREEN), ('ROLL THE AD', 'buys one retry', AMBER), ('PLAY THE TAPE', 'Ixi will hear it', PINK)))]
    start(13.9, 3.30, 15, .02, (.3, .35, .6)); shell = [clayish(c, .42, prints=.8, coat=.15) for c in ('#5a5248', '#3c4a4c', '#6a4a34', '#4a4050')]; cop = metal('#b8703c', .3); iron = clayish('#34343e', .38, .8, .5, 1.2)
    box((0, 3.4, -1.6), (16, 10, .4), clayish('#2c2c3a', .7), .05)
    def tvset(x, y, w, h, pic, m, rot=0, z=0, e=1.5): box((x, y, z - .5), (w, h, 1.2), m, .14); frame(x, y, z + .12, w - .20, h - .20, .05, cop, .14); tube_screen(x, y, z + .10, w - .30, h - .30, pic, e, .10)
    tvset(0, 4.35, 4.7, 3.62, big, iron, z=.35, e=1.7); G = [(-3.72, 5.82), (-5.62, 5.42), (3.72, 5.82), (5.62, 5.42), (-3.72, 4.20), (-5.62, 3.80), (3.72, 4.20), (5.62, 3.80), (-3.72, 2.62)]
    for i, ((x, y), p) in enumerate(zip(G, shots[:4] + [shots[4], shots[5], booth_, shots[6], dead])): tvset(x, y, 1.98 if abs(x) < 5 else 1.80, 1.56, p, shell[i % 4], z=(.05, .22, 0, .18, .12, .05, .2, .1, .05)[i], e=1.5)
    tvset(3.72, 2.62, 1.98, 1.50, flat_later['low4'], shell[1], z=.05); q = random.Random(2); [rope([(x, 7.2, -.4), (x + q.uniform(-.5, .5), 5.5, .1), (x + q.uniform(-.6, .6), 3.6, -.2), (x + q.uniform(-.3, .3), 2.0, .2)], q.uniform(.03, .055), clayish(q.choice(('#1c1a20', '#5a1c24', '#24343c')), .4, prints=0), 8) for x in (-4.66, -2.66, 2.66, 4.66, -4.6, 4.7)]
    # the desk
    o = box((0, .70, 2.3), (13.6, .5, 3.6), clayish('#5a3424', .4, coat=.4), .14, (24, 0, 0)); D = At(0, .70, 2.3) @ ZE(24); on = lambda u, v, up=.25: tuple(D @ Vector((u, up, v)))
    for i, (t, v) in enumerate((('WARM', .3), ('WEIRD', .8), ('FLIRT', .55), ('MENACE', .7), ('JOKES', .9))):
        u = -5.0 + i * .64; box(on(u, .1), (.20, .06, 1.9), clayish('#070707', .5, prints=0), .03, (24, 0, 0)); box(on(u, .9 - v * 1.6, .36), (.44, .24, .26), clayish('#d8c8a0', .4), .07, (24, 0, 0)); box(on(u, .9 - v * 1.6, .495), (.34, .02, .05), glow(GREEN, 4), .008, (24, 0, 0)); text(t, BY, on(u, 1.30, .36), .18, glow('#f2e2b4', .85), .01, rot=(-20, 0, 0))
    for i, (c, lit) in enumerate((('#48b830', 1), ('#e8a024', 0), ('#e03c78', 0))):
        u = -.80 + i * 2.0; p = on(u, -.95, .52); box(p, (1.86, .62, .34), iron, .08, (-14, 0, 0)); P = At(*p) @ ZE(-14); tube_screen(0, 0, 0, 1.66, .44, lab[i], 1.8, .02).matrix_world = P @ At(0, 0, .18); cyl(on(u, .30, .30), .56, .22, cop, (24, 0, 0), .08); cyl(on(u, .30, .42), .44, .26, glow(c, 2.2 if lit else .22), (24, 0, 0), .12); o = ball(on(u, .30, .52), (.41, .16, .41), clayish(c, .14, prints=0, bump=0, coat=1)); o.matrix_world = At(*on(u, .30, .52)) @ ZE(24) @ Matrix.Diagonal((.41, .13, .41, 1))
        if lit: lamp(on(u, .3, 1.3), c, 12, .3, on(u, .3))
    cyl(on(4.95, .1, .62), .34, .78, clayish('#e0d0a8', .35, coat=.5), (0, 0, 0), .06); cyl(on(4.95, .1, .99), .28, .06, clayish('#2a140c', .1, prints=0), (0, 0, 0), .02); m_ = clayish('#e0d0a8', .35, coat=.5); p = on(4.95, .1, .62); rope([(p[0] + .30, p[1] + .2, p[2]), (p[0] + .58, p[1] + .16, p[2]), (p[0] + .56, p[1] - .16, p[2]), (p[0] + .30, p[1] - .2, p[2])], .06, m_)
    lamp((0, 4.3, 2.2), '#ffb070', 90, 2.5, (0, 1.0, 3)); lamp((-7, 7, 6), '#5a80ff', 420, 2, (0, 3, 0)); lamp((7, 6, 6), '#ff6a90', 150, 2, (0, 3, 0)); lamp((-1, 6.5, 7), '#ffd8a8', 230, .8, (0, .8, 2.6), 'SPOT', 60)
    finish('control', .5)
flat_later = {}

if __name__ == '__main__':
    todo = [n for n in ('stage', 'console', 'machine', 'control') if n in WANT] or ['stage', 'console', 'machine', 'control']
    if 'control' in todo: flat_later['low4'] = flat('low4', 560, 420, [('text', 280, 60, 'NEXT UP', 60, AMBER, TV, 'CENTER')] + [('text', 40, 140 + 62 * i, t, 50, c) for i, (t, c) in enumerate((('KERRAX', GREEN), ('MOLOO', GREEN), ('??????', '#4a7a4a'), ('??????', '#4a7a4a')))])
    for n in todo: t0 = time.time(); globals()[n](); print(n, f'{time.time() - t0:.0f} s', flush=True)
