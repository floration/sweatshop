# The enemies: multiplayer64's clay soldier, posed by its own code (tools/posedump.cpp wrote obj/parts.txt and obj/poses.txt), rendered
# from all around with Cycles, the way ../divers/tools/clay_sprites.py does the diver.
#   blender -b -P tools/sprites.py -- [test] [render [fresh]] [pack]
# test: a few pictures to look at (obj/test.png). render: every pose from every side into obj/spr (picks up where it stopped).
# pack: one palette for all, src/soldier.inc and obj/pack.raw, from which build.bat makes assets/soldier.bin, and obj/sheet_*.png.
import bpy, sys, os, math, time
import numpy as np
from mathutils import Matrix, Vector
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OBJ = os.path.join(ROOT, 'obj'); SPR = os.path.join(OBJ, 'spr'); os.makedirs(SPR, exist_ok=True)
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
NS, SS, AROUND, ELEV = 128, 4, 16, (0, 25, 50)
def go_easy():                      # somebody is using this computer: 10 threads at most, idle priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
go_easy()

# ---------------------------------------------------------------- what posedump wrote
PART = {}; L = open(os.path.join(OBJ, 'parts.txt')).read().split('\n'); i = 0
while i < len(L) and L[i]:
    _, m, nv, nt = L[i].split(); nv, nt = int(nv), int(nt); a = np.array(' '.join(L[i + 1:i + 1 + nv]).split(), float).reshape(nv, 7); b = np.array(' '.join(L[i + 1 + nv:i + 1 + nv + nt]).split(), float).reshape(nt, 7); i += 1 + nv + nt
    PART[int(m)] = (a[:, :3] * 1e-4, a[:, 3:6] / np.maximum(np.linalg.norm(a[:, 3:6], axis=1, keepdims=True), 1e-6), a[:, 6] / 128, b[:, :3].astype(int), b[:, 3:6] / 255, b[:, 6] / 100)
POSE = []; L = open(os.path.join(OBJ, 'poses.txt')).read().split('\n'); i = 0
while i < len(L) and L[i]:
    h = L[i].split(); n = int(h[4]); POSE.append(dict(gun=h[1], anim=h[2], idx=int(h[3]), eyes=h[5] == '1', muzzle=[float(x) for x in h[6:9]], eye=[float(x) for x in h[9:12]], fwd=[float(x) for x in h[12:15]], parts=[(int(r.split()[0]), np.array(r.split()[1:], float).reshape(4, 3)) for r in L[i + 1:i + 1 + n]])); i += 1 + n
HEAD, LENS_K = 2, 1.0                             # M_HEAD
VAR = next((v for v in ('orange', 'white') if v in ARGS), '')      # the same man in one of the two hazmat suits (tools/hazmat.py)
def lens(s):                                      # the lamps in the gas mask, built by the game in multiplayer64
    a, b = np.array((s * .0415, .118, -.155)), np.array((s * .042, .118, -.178)); t = np.arange(16) * 2 * math.pi / 16; c = np.stack([np.cos(t), np.sin(t), t * 0], 1); return np.vstack([a + c * .030 * LENS_K, b + c * .0262 * LENS_K, b[None]])
def body(P):                                      # one mesh out of all the parts. verts, normals, corner colors, shine per face, place on the part (so the dents stay put), triangles, which are lamps
    V, N, C, H, Q, T, E, at = [], [], [], [], [], [], [], 0
    for m, M in P['parts']:
        v, n, sh, t, c, g = PART[m]; R = M[:3]; flip = np.linalg.det(R) < 0; w = v @ R + M[3]; q = n @ R; q /= np.linalg.norm(q, axis=1, keepdims=True)
        out = (np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]]) * n[t].mean(1)).sum(1) < 0; t = np.where((out ^ flip)[:, None], t[:, ::-1], t)
        V.append(w); N.append(q); C.append(np.clip(c[:, None] * sh[t][..., None], 0, 1).reshape(-1, 3)); H.append(g); Q.append(v + m); T.append(t + at); E.append(np.zeros(len(t), int)); at += len(v)
        if m == HEAD:
            for s in (-1, 1):
                l = lens(s); t = np.array([x for k in range(16) for x in ((k, (k + 1) % 16, 16 + (k + 1) % 16), (k, 16 + (k + 1) % 16, 16 + k), (16 + k, 16 + (k + 1) % 16, 32))]); V.append(l @ R + M[3]); n = np.zeros_like(l); n[:, 2] = -1; N.append(n @ R); C.append(np.full((len(t) * 3, 3), .12)); H.append(np.full(len(t), .9)); Q.append(l); T.append(t + at); E.append(np.full(len(t), 1 if P['eyes'] else 0)); at += len(l)
    return [np.concatenate(x) for x in (V, N, C, H, Q, T, E)]
MASKED = 'masked' in ARGS                       # the other enemy instead: his own body, poses and picture size (tools/masked.py)
if MASKED: exec(compile(open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(), 'masked.py', 'exec')); NS = 192; SPR = os.path.join(OBJ, 'spr_masked'); os.makedirs(SPR, exist_ok=True)
WARDEN = 'warden' in ARGS                       # the fat one with the caged head (tools/warden.py)
if WARDEN: exec(compile(open(os.path.join(ROOT, 'tools', 'warden.py'), encoding='utf-8').read(), 'warden.py', 'exec')); NS = 160; SPR = os.path.join(OBJ, 'spr_warden'); os.makedirs(SPR, exist_ok=True)
ENFORCER = 'enforcer' in ARGS                   # the big one with the jetpack (tools/enforcer.py)
if ENFORCER: exec(compile(open(os.path.join(ROOT, 'tools', 'enforcer.py'), encoding='utf-8').read(), 'enforcer.py', 'exec')); NS = 192; SPR = os.path.join(OBJ, 'spr_enforcer'); os.makedirs(SPR, exist_ok=True)
DOGS = 'dog' in ARGS                            # three breeds on one sheet, in a file of their own (tools/dogs.py)
RATS = 'rat' in ARGS or 'bigrat' in ARGS        # two of the creatures, in a file of their own (tools/rats.py)
CREATURE = next((w for w in ('torso', 'centipede', 'spider', 'rat', 'bigrat', 'dog', 'bones') if w in ARGS), ''); BONES = CREATURE == 'bones'      # the ones that aren't people, three variants each (tools/creatures.py), and the old bones lying around (tools/bones.py)
if CREATURE: exec(compile(open(os.path.join(ROOT, 'tools', 'creatures.py'), encoding='utf-8').read(), 'creatures.py', 'exec'))
if RATS: exec(compile(open(os.path.join(ROOT, 'tools', 'rats.py'), encoding='utf-8').read(), 'rats.py', 'exec'))
if DOGS: exec(compile(open(os.path.join(ROOT, 'tools', 'dogs.py'), encoding='utf-8').read(), 'dogs.py', 'exec'))
if BONES: exec(compile(open(os.path.join(ROOT, 'tools', 'bones.py'), encoding='utf-8').read(), 'bones.py', 'exec'))
if CREATURE: NS = {'torso': 160, 'centipede': 192, 'spider': 144, 'rat': 96, 'bigrat': 192, 'dog': 192, 'bones': 96}[CREATURE]; SPR = os.path.join(OBJ, 'spr_' + CREATURE); os.makedirs(SPR, exist_ok=True)
BURNER = 'burner' in ARGS                       # the one who floats and burns (tools/burner.py)
if BURNER: exec(compile(open(os.path.join(ROOT, 'tools', 'burner.py'), encoding='utf-8').read(), 'burner.py', 'exec')); NS = 192; SPR = os.path.join(OBJ, 'spr_burner'); os.makedirs(SPR, exist_ok=True)
DIVER = 'diver' in ARGS                         # the one with the naval mine (tools/diver.py)
if DIVER: exec(compile(open(os.path.join(ROOT, 'tools', 'diver.py'), encoding='utf-8').read(), 'diver.py', 'exec')); NS = 192; SPR = os.path.join(OBJ, 'spr_diver'); os.makedirs(SPR, exist_ok=True)
OWN = 'masked' if MASKED else 'warden' if WARDEN else 'enforcer' if ENFORCER else 'burner' if BURNER else 'diver' if DIVER else CREATURE    # who has a body and poses of his own
for p in POSE: w = body(p)[0]; lo, hi = w.min(0), w.max(0); c = (lo + hi) / 2; p['mid'] = c; p['r'] = np.linalg.norm(w - c, axis=1).max()
GROUP = {}
for p in POSE: g = 'low' if p['anim'] in ('drop', 'shoot_prone', 'stun') or p['anim'].startswith('die') else 'up'; p['group'] = g; GROUP[g] = max(GROUP.get(g, 0), p['r'])
for p in POSE: p['cover'] = 2 * (p['r'] if BONES else GROUP[p['group']]) * NS / (NS - 3)
if VAR:                                           # after the sizes are settled, so the suits can share the soldier's src/soldier.inc
    t = open(os.path.join(ROOT, 'tools', 'masked.py'), encoding='utf-8').read(); exec(t[t.index('v3_ = lambda'):t.index('CLOAK, MANTLE')])      # the shapes the masked man is made of
    exec(compile(open(os.path.join(ROOT, 'tools', 'hazmat.py'), encoding='utf-8').read(), 'hazmat.py', 'exec')); SPR = os.path.join(OBJ, 'spr_' + VAR); os.makedirs(SPR, exist_ok=True)

# ---------------------------------------------------------------- the studio
def lin(c): return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def material():
    m = bpy.data.materials.new('clay'); m.use_nodes = True; t = m.node_tree; t.nodes.clear(); N = lambda k, **o: [setattr(x := t.nodes.new(k), a, b) for a, b in o.items()] and x or t.nodes.new(k)
    out = t.nodes.new('ShaderNodeOutputMaterial'); b = t.nodes.new('ShaderNodeBsdfPrincipled'); c = t.nodes.new('ShaderNodeAttribute'); c.attribute_name = 'col'; g = t.nodes.new('ShaderNodeAttribute'); g.attribute_name = 'rough'; q = t.nodes.new('ShaderNodeAttribute'); q.attribute_name = 'lp'
    t.links.new(c.outputs['Color'], b.inputs['Base Color']); t.links.new(g.outputs['Fac'], b.inputs['Roughness'])
    n = t.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 38; n.inputs['Detail'].default_value = 3; t.links.new(q.outputs['Vector'], n.inputs['Vector']); u = t.nodes.new('ShaderNodeBump'); u.inputs['Strength'].default_value = .55; u.inputs['Distance'].default_value = .0015 if BONES else .012; t.links.new(n.outputs[0], u.inputs['Height']); t.links.new(u.outputs[0], b.inputs['Normal'])
    t.links.new(b.outputs[0], out.inputs[0]); e = bpy.data.materials.new('lamp'); e.use_nodes = True; t = e.node_tree; t.nodes.clear(); out = t.nodes.new('ShaderNodeOutputMaterial'); s = t.nodes.new('ShaderNodeEmission'); s.inputs[0].default_value = (0, 1, 0, 1) if VAR else (1, 0, 0, 1); s.inputs[1].default_value = 1; t.links.new(s.outputs[0], out.inputs[0]); return m, e
def studio():
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; p = bpy.context.preferences.addons['cycles'].preferences
    for k in ('OPTIX', 'CUDA'):
        try: p.compute_device_type = k; p.get_devices(); break
        except Exception: pass
    for d in p.devices: d.use = d.type != 'CPU'
    s.cycles.device = 'GPU' if any(d.use for d in p.devices) else 'CPU'; s.cycles.samples = 16; s.cycles.use_denoising = False; s.cycles.max_bounces = 3; r = s.render; r.use_persistent_data = True; r.film_transparent = True; r.resolution_x = r.resolution_y = NS * SS; r.resolution_percentage = 100
    s.view_settings.view_transform = 'Standard'; s.view_settings.look = 'None'; r.image_settings.media_type = 'IMAGE'; r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.image_settings.compression = 0; r.filepath = os.path.join(OBJ, 'sprite.png')
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.92, .97, 1, 1); bg.inputs[1].default_value = 1.15
    for el, az, e in ((62, 215, 4.4), (35, 60, 1.3), (30, 330, .9)):      # an overcast sky, brightest overhead: they turn around in it, so no light may come from one side only
        l = bpy.data.lights.new('l', 'SUN'); l.energy = e; l.angle = .9; o = bpy.data.objects.new('l', l); s.collection.objects.link(o); a, b = math.radians(az), math.radians(el); d = Vector((math.sin(a) * math.cos(b), math.sin(b), -math.cos(a) * math.cos(b))); o.matrix_world = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.clip_start = .1; c.clip_end = 60; o = bpy.data.objects.new('c', c); s.collection.objects.link(o); s.camera = o; return o, material()
def dress(P, mats):
    for o in [o for o in bpy.data.objects if o.type == 'MESH']: me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    V, N, C, H, Q, T, E = body(P); me = bpy.data.meshes.new('man'); me.from_pydata(V.tolist(), [], T.tolist()); me.update(); me.normals_split_custom_set_from_vertices(N.tolist())
    a = me.attributes.new('col', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.hstack([lin(C), np.ones((len(C), 1))]).astype(np.float32).ravel()); a = me.attributes.new('rough', 'FLOAT', 'FACE'); a.data.foreach_set('value', (.95 - .6 * H).astype(np.float32)); a = me.attributes.new('lp', 'FLOAT_VECTOR', 'POINT'); a.data.foreach_set('vector', Q.astype(np.float32).ravel())
    for m in mats: me.materials.append(m)
    me.polygons.foreach_set('material_index', E.astype(np.int32)); me.update(); o = bpy.data.objects.new('man', me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update()
def shoot(cam, P, el, az, cover=None, mid=None):  # az 0: from the front (he faces -z), 90: from his right (+x)
    a, b = math.radians(az), math.radians(el); d = Vector((math.sin(a) * math.cos(b), math.sin(b), -math.cos(a) * math.cos(b))); z = d; x = Vector((0, 1, 0)).cross(z).normalized(); y = z.cross(x); m = Vector(P['mid'] if mid is None else mid) + d * 20
    cam.matrix_world = Matrix(((x[0], y[0], z[0], m[0]), (x[1], y[1], z[1], m[1]), (x[2], y[2], z[2], m[2]), (0, 0, 0, 1))); cam.data.ortho_scale = P['cover'] if cover is None else cover
    bpy.ops.render.render(write_still=True); im = bpy.data.images.load(bpy.context.scene.render.filepath); im.colorspace_settings.name = 'Non-Color'; n = NS * SS; q = np.empty(n * n * 4, np.float32); im.pixels.foreach_get(q); bpy.data.images.remove(im); return q.reshape(n, n, 4)[::-1]
def views(): return [(e, 360 * j / AROUND) for e in ELEV for j in range(AROUND)]
def save(name, A):
    h, w = A.shape[:2]; im = bpy.data.images.new(name, w, h); im.colorspace_settings.name = 'Non-Color'; q = np.ones((h, w, 4), np.float32); q[..., :3] = A[::-1]; im.pixels.foreach_set(q.ravel()); im.filepath_raw = os.path.join(OBJ, name + '.png'); im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)
def grid(rows): return np.vstack([np.hstack(r) for r in rows])
BG = np.array((.40, .41, .39))
def over(q): return q[..., :3] * q[..., 3:] + BG * (1 - q[..., 3:])
fname = lambda i, v: os.path.join(SPR, f"{POSE[i]['gun']}_{POSE[i]['anim']}{POSE[i]['idx']}_{v:02d}.npy")
print('POSES', len(POSE), 'VIEWS', len(views()), 'COVER', GROUP, flush=True)

if 'test' in ARGS and MASKED:                     # every pose from a few sides, then his face and his hands close up
    cam, mats = studio(); t0 = time.time(); rows = []; mid = [0, .85, 0]
    for P in POSE: dress(P, mats); rows.append([over(shoot(cam, P, e, z, 2.7, mid)[::3, ::3]) for e, z in ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20))])
    print('SECONDS EACH', (time.time() - t0) / len(POSE) / 7, flush=True); half = (len(rows) + 1) // 2; save('test_masked0', grid(rows[:half])); save('test_masked1', grid(rows[half:])); r = []
    for k, m, w in ((0, (0, 1.60, -.1), .62), (4, (.36, 1.62, .15), .7), (5, (.05, 1.36, -.5), .7), (6, (.33, 1.62, 0), .8), (7, (.05, 1.28, -.56), .7)): dress(POSE[k], mats); r.append([over(shoot(cam, POSE[k], e, z, w, m)[::2, ::2]) for e, z in ((0, 0), (5, 30), (5, 90), (10, 300), (45, 20))])
    save('test_masked_close', grid(r))
elif 'test' in ARGS and CREATURE: creature_tests()
elif 'test' in ARGS and BURNER: burner_tests()
elif 'test' in ARGS and DIVER: diver_tests()
elif 'test' in ARGS and WARDEN:                 # the same for him: all poses, then his head, his back and his hands
    cam, mats = studio(); t0 = time.time(); rows = []; mid = [0, 1.0, -.1]
    for P in POSE: dress(P, mats); rows.append([over(shoot(cam, P, e, z, 3.0, mid)[::3, ::3]) for e, z in ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20))])
    print('SECONDS EACH', (time.time() - t0) / len(POSE) / 7, flush=True); third = (len(rows) + 2) // 3; [save(f'test_warden{k}', grid(rows[k * third:(k + 1) * third])) for k in range(3)]; r = []; by = {(p['anim'], p['idx']): p for p in POSE}
    for q, m, w, vs in ((('idle', 0), (0, 1.85, -.1), .8, ((0, 0), (0, 40), (5, 90), (20, 330))), (('idle', 0), (.1, 1.3, 0), 1.7, ((0, 0), (5, 180), (15, 150), (5, 290))), (('idle', 0), (.2, 1.60, -.5), .9, ((0, 20), (5, 90), (5, 290), (35, 20))), (('rush', 0), (0, 1.1, -.3), 1.5, ((0, 0), (5, 60), (5, 300), (0, 180))), (('stun', 0), (0, .9, -.1), 1.8, ((0, 0), (5, 60), (15, 160), (0, 270)))): dress(by[q], mats); r.append([over(shoot(cam, by[q], e, z, w, m)[::2, ::2]) for e, z in vs])
    save('test_warden_close', grid(r)); P = by[('idle', 0)]; r = []
    for q in (('idle', 0), ('walk', 0), ('rush', 1), ('stun', 0)):      # as big as he is in the game
        dress(by[q], mats); o = []
        for e, z in ((0, 0), (0, 45), (0, 180), (0, 270)): a = shoot(cam, by[q], e, z); a = over(a).reshape(NS, SS, NS, SS, 3).mean((1, 3)); o.append(np.repeat(np.repeat(a, 2, 0), 2, 1))
        r.append(o)
    save('test_warden_size', grid(r))
elif 'test' in ARGS and ENFORCER:                # and him: all poses, then his face, his back and his hands
    cam, mats = studio(); t0 = time.time(); rows = []; mid = [0, 1.9, 0]
    for P in POSE: dress(P, mats); rows.append([over(shoot(cam, P, e, z, 5.0, mid)[::3, ::3]) for e, z in ((0, 0), (0, 45), (0, 90), (0, 180), (0, 270), (25, 330), (50, 20))])
    print('SECONDS EACH', (time.time() - t0) / len(POSE) / 7, flush=True); [save(f'test_enforcer{k}', grid(rows[k * 6:(k + 1) * 6])) for k in range(2)]; r = []; by = {p['anim'] + str(p['idx']): p for p in POSE}
    for q, m, w, vs in (('idle0', (0, 3.38, -.2), .95, ((0, 0), (0, 40), (5, 90), (25, 325))), ('idle0', (0, 2.5, 0), 2.6, ((0, 0), (5, 180), (15, 150), (5, 290))), ('idle0', (.1, 2.2, -.7), 1.5, ((0, 0), (5, 50), (5, 300), (40, 20))), ('aim0', (.1, 2.75, -.7), 1.7, ((0, 20), (5, 90), (5, 290), (35, 20))), ('land0', (0, 1.2, -.4), 3.0, ((0, 0), (5, 60), (5, 300), (30, 330)))): dress(by[q], mats); r.append([over(shoot(cam, by[q], e, z, w, m)[::2, ::2]) for e, z in vs])
    save('test_enforcer_close', grid(r)); r = []
    for q in ('idle0', 'aim0', 'fly0'):           # as big as he is in the game
        dress(by[q], mats); o = []
        for e, z in ((0, 0), (0, 45), (0, 180), (0, 270)): a = shoot(cam, by[q], e, z); a = over(a).reshape(NS, SS, NS, SS, 3).mean((1, 3)); o.append(np.repeat(np.repeat(a, 2, 0), 2, 1))
        r.append(o)
    save('test_enforcer_size', grid(r))
elif 'test' in ARGS:
    cam, mats = studio(); rows = []; pick = [('idle', 1), ('run', 2), ('duck', 1), ('drop', 1), ('shoot_stand', 0), ('shoot_crouch', 0), ('shoot_prone', 0), ('die_stand', 2), ('die_stand', 5), ('die_prone', 2)]; t0 = time.time(); k = 0
    for g in ('mp5', 'rifle'):
        for part in (pick[:5], pick[5:]):
            r = []
            for a, i in part:
                P = next(p for p in POSE if p['gun'] == g and p['anim'] == a and p['idx'] == i); dress(P, mats); r.append(over(shoot(cam, P, 0, 30 if g == 'mp5' else 285)[::2, ::2])); r.append(over(shoot(cam, P, 25, 135 if g == 'mp5' else 45)[::2, ::2])); k += 2
            rows.append(r)
    print('SECONDS EACH', (time.time() - t0) / k, flush=True); save('test' + VAR, grid(rows)); r = []; rr = []
    for g in ('mp5', 'rifle'):                    # his hands, close up
        P = next(p for p in POSE if p['gun'] == g and p['anim'] == 'shoot_stand'); dress(P, mats); m = np.array(P['muzzle']) * .4 + np.array(P['eye']) * .6 - np.array((0, .1, 0)); r.append([over(shoot(cam, P, e, z, .9, m)) for e, z in ((5, 20), (5, 90), (10, 270), (40, 330))])
    save('test_hands' + VAR, grid(r)); P = next(p for p in POSE if p['gun'] == 'mp5' and p['anim'] == 'die_stand' and p['idx'] == 0); dress(P, mats)      # his face, and all of him
    for w, m, az in ((.60, np.array(P['eye']) + (0, -.03, .1), ((0, 0), (0, 40), (5, 90), (25, 325))), (2.05, (0, .92, 0), ((0, 0), (0, 45), (5, 180), (25, 225)))): rr.append([over(shoot(cam, P, e, z, w, m)) for e, z in az])
    save('test_face' + VAR, grid(rr))
if 'render' in ARGS:
    cam, mats = studio(); t0 = time.time(); done = 0
    for i, P in enumerate(POSE):
        todo = [(v, a) for v, a in enumerate(views()) if ('fresh' in ARGS and ('rifle' not in ARGS or P['gun'] == 'rifle')) or not os.path.exists(fname(i, v))]
        if not todo: continue
        dress(P, mats)
        for v, (el, az) in todo:
            q = shoot(cam, P, el, az); n = NS; a = q[..., 3:]; al = a.reshape(n, SS, n, SS).mean((1, 3)); c = (q[..., :3] * a).reshape(n, SS, n, SS, 3).mean((1, 3)) / np.maximum(al, 1e-4)[..., None]; o = np.zeros((n, n, 4), np.float32); o[..., :3] = c; o[..., 3] = al; np.save(fname(i, v), o); done += 1
        print('SPRITE', i, 'of', len(POSE), P['gun'], P['anim'], P['idx'], f'{time.time() - t0:.0f} s, {(time.time() - t0) / done:.2f} each', flush=True)
if 'pack' in ARGS:                                # one palette of 255 colors for all, sorted so that a color's first bits already say roughly what it is (see ../divers/tools/clay_sprites.py)
    VW = views(); nv = len(VW); N = len(POSE) * nv; img = np.zeros((N, NS, NS, 4), np.uint8); rnd = np.random.default_rng(3); S = []; RED = np.array({'orange': (1, .80, .08), 'white': (.72, .18, 1), 'warden': (1, .62, .10), 'burner': (1, .50, .10), 'diver': (1, .80, .36), 'dog': (1, .93, .72)}.get(VAR or OWN, (1, .10, .06)))      # RED: what his goggles shine in
    for k in range(N):
        A = np.load(fname(k // nv, k % nv)); al = A[..., 3]; c = A[..., :3]; o = al > .5; red = o & ((c[..., 1] > .55) & (c[..., 0] < c[..., 1] * .42) if VAR else (c[..., 0] > .70) & (c[..., 1] < c[..., 0] * .045) if BURNER or RATS or DOGS else (c[..., 0] > .55) & (c[..., 1] < c[..., 0] * .42) & (not ENFORCER and not CREATURE)); B = np.zeros_like(c); w = np.zeros_like(al)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1): B += np.roll(c * o[..., None], (dy, dx), (0, 1)); w += np.roll(o, (dy, dx), (0, 1))
        c = np.clip(c + .35 * (c - B / np.maximum(w, 1)[..., None]), 0, 1); c[(c[..., 1] > c[..., 0] * 1.4 + .05) if VAR else (c[..., 0] > c[..., 1] * 2.6 + .05) & (not ENFORCER and not CREATURE and not BURNER)] *= (1, .6, 1) if VAR else (.6, 1, 1); c[red] = RED; img[k, ..., :3] = np.round(c * 255) * o[..., None]; img[k, ..., 3] = o * 255; q = c[o & ~red]; S.append(q[rnd.integers(0, len(q), 24)] if len(q) else q)
    S = np.concatenate(S); boxes = [S]
    while len(boxes) < 254: k = int(np.argmax([np.ptp(b, 0).max() * len(b) ** .35 if len(b) > 1 else 0 for b in boxes])); b = boxes.pop(k); b = b[np.argsort(b[:, int(np.argmax(np.ptp(b, 0)))])]; boxes += [b[:len(b) // 2], b[len(b) // 2:]]
    pal = np.array([b.mean(0) for b in boxes])
    def near(v): return np.concatenate([np.argmin((pal ** 2).sum(1)[None] - 2 * q @ pal.T, 1) for q in np.array_split(v, max(1, len(v) // 20000))])
    for _ in range(12): n = near(S); pal = np.array([S[n == i].mean(0) if (n == i).any() else pal[i] for i in range(254)])
    pal = np.vstack([pal, RED])
    def order(I, k):
        if len(I) <= 1: return list(I)
        P = pal[I]; u = np.linalg.svd(P - P.mean(0), full_matrices=False)[2][0]; u = u * (1 if u.sum() >= 0 else -1); I = np.array(I)[np.argsort(P @ u)]; m = len(I) - k // 2; return order(I[:m], k // 2) + order(I[m:], k // 2)
    pal = pal[order(range(255), 256)]; p8 = np.round(np.vstack([[0, 0, 0], pal]) * 255).astype(np.uint8)
    with open(os.path.join(OBJ, 'pack_' + OWN + '.raw' if OWN else 'pack_' + VAR + '.raw' if VAR else 'pack.raw'), 'wb') as f: f.write(np.array([len(POSE), nv, NS], '<i4').tobytes()); f.write(p8.tobytes()); img.tofile(f)
    if VAR:                                       # everything else about him is the soldier's
        with open(os.path.join(ROOT, 'src', VAR + '.inc'), 'w', newline='\n') as f: f.write(f'// made by tools/sprites.py (pack), do not edit. The colors of assets/{VAR}.bin, whose pictures are laid out exactly like assets/soldier.bin (soldier.inc)\nstatic const unsigned char {VAR.upper()}_PAL[256][3] = {{' + ','.join('{%d,%d,%d}' % tuple(c) for c in p8) + '};\n')
        sheet = np.where(img[..., 3:] > 0, img[..., :3] / 255., BG).reshape(len(POSE), nv, NS, NS, 3).astype(np.float32); save('sheet_' + VAR, grid([[sheet[k, v] for v in (0, 1, 2, 4, 6, 8, 11, 14, 17, 21, 34, 40)] for k in (0, 5, 8, 13, 15, 17, 24, 40, 50, 52)]))
        print('PACKED', N, 'pixels on an edge:', int(sum((q > 0).sum() for q in (img[:, 0, :, 3], img[:, -1, :, 3], img[:, :, 0, 3], img[:, :, -1, 3]))), flush=True); sys.exit(0)
    anims = []
    for i, p in enumerate(POSE):
        if p['idx'] == 0 and p['gun'] == POSE[0]['gun']: anims.append([p['anim'], i, 0])
        if p['gun'] == POSE[0]['gun']: anims[-1][2] += 1
    v3 = lambda a: '{%.4ff,%.4ff,%.4ff}' % tuple(a)
    INC = os.path.join(ROOT, 'src', OWN + '.inc' if OWN else 'soldier.inc')
    with open(INC, 'w', newline='\n') as f:
        f.write(f'// made by tools/sprites.py (pack), do not edit. The pictures are in assets/soldier.bin: pose by pose, {nv} views each ({AROUND} around at each of {len(ELEV)} heights), {NS}x{NS}\n')
        f.write('enum { ' + ', '.join(f'AN_{a.upper()}' for a, _, _ in anims) + ', AN_COUNT };\nstatic const int SOL_ANIM[AN_COUNT][2] = { ' + ', '.join('{%d,%d}' % (b, c) for _, b, c in anims) + ' };   // first pose, how many\n')
        f.write(f'static const int SOL_KIND = {len(POSE) // (3 if CREATURE else 2)}, SOL_POSES = {len(POSE)}, SOL_VIEWS = {nv}, SOL_AROUND = {AROUND}, SOL_PX = {NS};   // SOL_KIND: add this for the one with the rifle\nstatic const float SOL_ELEV[] = {{ ' + ','.join(f'{e}.0f' for e in ELEV) + ' };\n')
        f.write('struct SolPose { float cover; vec3 mid, muzzle, eye, look; bool lit; };   // meters the picture covers, its middle, the gun\'s muzzle, his eyes: all from his feet, facing -z\nstatic const SolPose SOL_POSE[SOL_POSES] = {\n' + ',\n'.join('{%.4ff,%s,%s,%s,%s,%d}' % (p['cover'], v3(p['mid']), v3(p['muzzle']), v3(p['eye']), v3(p['fwd']), p['eyes']) for p in POSE) + ' };\n')
        f.write('static const unsigned char SOL_PAL[256][3] = {' + ','.join('{%d,%d,%d}' % tuple(c) for c in p8) + '};\n')
    sheet = np.where(img[..., 3:] > 0, img[..., :3] / 255., BG).reshape(len(POSE), nv, NS, NS, 3).astype(np.float32); half = len(POSE) // 2
    if OWN:                                       # the same table under his own names
        a_, b_ = {'torso': ('TOR_', 'TA_'), 'centipede': ('CEN_', 'CA_'), 'spider': ('SPI_', 'SA_'), 'rat': ('RAT_', 'RA_'), 'bigrat': ('BRT_', 'GA_'), 'dog': ('DOG_', 'DG_'), 'bones': ('BON_', 'BN_')}[CREATURE] if CREATURE else ('MSK_', 'MA_') if MASKED else ('ENF_', 'EA_') if ENFORCER else ('BUR_', 'BA_') if BURNER else ('DIV_', 'DA_') if DIVER else ('WAR_', 'WA_'); t = open(INC).read().replace('SOL_', a_).replace('AN_', b_).replace('soldier.bin', OWN + '.bin').replace('struct SolPose { float cover; vec3 mid, muzzle, eye, look; bool lit; };', ''); open(INC, 'w', newline='\n').write(t)
        save('sheet_' + OWN, grid([[sheet[k, v] for v in (0, 2, 4, 8, 12, 17, 34)] for k in range(len(POSE))])); print('PACKED', N, flush=True); sys.exit(0)
    save('sheet_around', grid([[sheet[k, e * AROUND + j] for j in range(0, AROUND, 2)] for k in (0, anims[1][1] + 1, half + anims[2][1] + 1, half + anims[4][1] + 0) for e in (0, 1)]))
    for g in (0, 1): save(f'sheet_poses{g}', grid([[sheet[k, v] if k < (g + 1) * half else sheet[0, 0] * 0 for k in range(r, r + 12)] for r in range(g * half, (g + 1) * half, 12) for v in (2, 20)]))
    print('PACKED', N, flush=True)
