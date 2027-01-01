# The studio of MORTAL KOMBOVER (a concept picture, there is no game): people with photographed skin and clothes are posed, lit flat like in front
# of a video camera in 1992, cut out, and crushed to sprites of 400 x 300. The people are Microsoft's Rocketbox avatars (MIT license).
# blender -b -P kombover_shoot.py -- <folder of the models> <folder for the results>      meters, z up, the camera looks along +y
import bpy, sys, os, math, random
import numpy as np
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree
SRC, OUT = [os.path.abspath(p) for p in sys.argv[sys.argv.index('--') + 1:][:2]]
os.makedirs(OUT, exist_ok=True)
W, H, Z = 400, 300, 4
V = Vector
rnd = random.Random(7)
D2R = math.pi / 180
Rz = lambda a: Quaternion((0, 0, 1), a * D2R)
Rot = lambda ax, a: Quaternion(ax, a * D2R)

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
update = lambda: bpy.context.view_layer.update()


# ---------------------------------------------------------------- materials
def material(name, color=(1, 1, 1), rough=.6, metal=0., image=None, normal=None, alpha=False, sss=0., emit=0.):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*color, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if sss: b.inputs['Subsurface Weight'].default_value = sss; b.inputs['Subsurface Scale'].default_value = .01
    if emit: b.inputs['Emission Color'].default_value = (*color, 1); b.inputs['Emission Strength'].default_value = emit
    if image:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = image; nt.links.new(t.outputs['Color'], b.inputs['Base Color'])
        if alpha: nt.links.new(t.outputs['Alpha'], b.inputs['Alpha'])
    if normal:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = normal; normal.colorspace_settings.name = 'Non-Color'
        n = nt.nodes.new('ShaderNodeNormalMap'); n.inputs['Strength'].default_value = 1.4
        nt.links.new(t.outputs['Color'], n.inputs['Color']); nt.links.new(n.outputs['Normal'], b.inputs['Normal'])
    return m


def rough_stuff(name, a, b_, scale, rough=.8, bump=.3, brick=None):    # stone, concrete, plaster: two colors and a lot of noise
    m = material(name, a, rough); nt = m.node_tree; N, L = nt.nodes, nt.links
    b = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    co = N.new('ShaderNodeTexCoord'); no = N.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = scale; no.inputs['Detail'].default_value = 12; no.inputs['Roughness'].default_value = .68
    L.new(co.outputs['Object'], no.inputs['Vector'])
    r = N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = .32; r.color_ramp.elements[1].position = .70; r.color_ramp.elements[0].color = (*a, 1); r.color_ramp.elements[1].color = (*b_, 1)
    L.new(no.outputs['Fac'], r.inputs['Fac']); out = r.outputs['Color']; h = no.outputs['Fac']
    if brick:                                                         # (width, height, joint, vertical)
        k = N.new('ShaderNodeTexBrick'); k.inputs['Scale'].default_value = 1; k.inputs['Brick Width'].default_value = brick[0]; k.inputs['Row Height'].default_value = brick[1]; k.inputs['Mortar Size'].default_value = brick[2]
        k.inputs['Color1'].default_value = (1, 1, 1, 1); k.inputs['Color2'].default_value = (.55, .55, .55, 1); k.inputs['Mortar'].default_value = (.12, .12, .12, 1)
        mp = N.new('ShaderNodeMapping'); L.new(co.outputs['Object'], mp.inputs['Vector'])
        if brick[3]: mp.inputs['Rotation'].default_value = (-math.pi / 2, 0, 0)
        L.new(mp.outputs['Vector'], k.inputs['Vector'])
        x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs['Factor'].default_value = 1
        L.new(out, x.inputs['A']) if False else L.new(out, [i for i in x.inputs if i.type == 'RGBA'][0]); L.new(k.outputs['Color'], [i for i in x.inputs if i.type == 'RGBA'][1]); out = [o for o in x.outputs if o.type == 'RGBA'][0]
    L.new(out, b.inputs['Base Color'])
    u = N.new('ShaderNodeBump'); u.inputs['Strength'].default_value = bump; u.inputs['Distance'].default_value = .02; L.new(h, u.inputs['Height']); L.new(u.outputs['Normal'], b.inputs['Normal'])
    return m


def pixels(im):
    a = np.empty(im.size[0] * im.size[1] * 4, np.float32); im.pixels.foreach_get(a)
    return a.reshape(im.size[1], im.size[0], 4)[::-1].copy()          # the first row is the top one


def image(name, a):
    im = bpy.data.images.new(name, a.shape[1], a.shape[0]); im.pixels.foreach_set(a[::-1].astype(np.float32).ravel()); im.pack(); return im


def load(n):
    return bpy.data.images.load(os.path.join(SRC, n + '.tga'))


def box_blur(a, r):
    for ax in (0, 1):
        c = np.cumsum(np.insert(np.pad(a, [(r, r) if i == ax else (0, 0) for i in range(a.ndim)], 'edge'), 0, 0, ax), ax); n = 2 * r + 1
        a = (np.take(c, range(n, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - n), ax)) / n
    return a


def dyed(vest):                                                       # the same clothes in another color, as they did with the ninjas
    a = pixels(load('m015_body_color')); n = a.shape[0]; k = 1024 / n
    y, x = np.mgrid[0:n, 0:n] * k; x = np.where(x > 512, 1024 - x, x)
    l = a[..., :3].mean(2); s = box_blur(l, 10)
    front = (x > 310) & (y > 480) & (y < 872) & (s < .285) & (l > .03); back = (x > 296) & (y > 75) & (y <= 480) & ~((x < 354) & (y < 290))
    cuff = (x < 262) & (y > 742) & (y < 866); sleeve = (y > 440) & (y < 868) & (x < 300) & ~cuff | (x > 296) & (x < 354) & (y < 290); sleeve |= (x > 296) & (y > 440) & (y < 740) & ~front & ~back
    out = a.copy(); v = np.array(vest)
    for mask, col, mean, c in ((front | back, v, .20, 1.25), (cuff, v, .33, 1.0), (sleeve, np.array((.085, .085, .10)), .36, 1.5)):
        t = np.clip((l / np.maximum(s, .05)) ** c * .75 + .25 * l / mean, .25, 1.9)[..., None]
        out[..., :3] = np.where(mask[..., None], np.clip(col * t, 0, 1), out[..., :3])
    return image('body', out)


# ---------------------------------------------------------------- people
class Man:
    def __init__(s, fbx, tex, body=None):
        was = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(SRC, fbx + '.fbx')); new = [o for o in bpy.data.objects if o not in was]
        s.arm = next(o for o in new if o.type == 'ARMATURE'); s.mesh = next(o for o in new if o.type == 'MESH' and len(o.data.polygons) > 3000) if sum(o.type == 'MESH' for o in new) == 1 else max((o for o in new if o.type == 'MESH'), key=lambda o: len(o.data.polygons))
        for o in new:
            if o.type == 'MESH' and o is not s.mesh: o.hide_render = True
            if o.animation_data: o.animation_data_clear()
        for p in s.arm.pose.bones: p.matrix_basis = Matrix()
        update(); s.objs = [s.mesh]; s.mw = s.arm.matrix_world.copy(); s.scale = s.mw.to_scale()
        s.rest = {b.name[6:]: (s.mw @ b.matrix_local).to_quaternion() for b in s.arm.data.bones}; s.p0 = {b.name[6:]: s.mw @ b.head_local for b in s.arm.data.bones}
        for i, sl in enumerate(s.mesh.material_slots):
            n = sl.material.name.lower()
            if 'opacity' in n: sl.material = material(n, rough=.45, image=load(tex + '_opacity_color'), alpha=True)
            elif 'head' in n: sl.material = material(n, rough=.42, image=load(tex + '_head_color'), normal=load(tex + '_head_normal') if tex == 'm015' else None, sss=.08)
            else: sl.material = material(n, rough=.72, image=body or load(tex + '_body_color'), normal=load(tex + '_body_normal') if tex == 'm015' else None)
        for f in s.mesh.data.polygons: f.use_smooth = True
        s.sign = {}
        for c in 'LR':
            d, v = s.hand_axes(c, s.p0); n = v.cross(d); s.sign[c] = 1 if n.x * (-1 if c == 'L' else 1) > 0 else -1

    def b(s, n): return s.arm.pose.bones['Bip01 ' + n]
    def at(s, n): return s.mw @ s.b(n).head
    def put(s, n, q, pos=None):                                        # q: how it is turned compared to standing there with the arms out
        M = Matrix.Translation(pos or s.at(n)) @ (q @ s.rest[n]).to_matrix().to_4x4() @ Matrix.Diagonal((*s.scale, 1)); s.b(n).matrix = s.mw.inverted() @ M; update()
    def spin(s, n, q): p = s.at(n); M = Matrix.Translation(p) @ q.to_matrix().to_4x4() @ Matrix.Translation(-p) @ s.mw @ s.b(n).matrix; s.b(n).matrix = s.mw.inverted() @ M; update()
    def aim(s, n, child, d): s.spin(n, (s.at(child) - s.at(n)).normalized().rotation_difference(d.normalized()))
    def reach(s, up, low, end, goal, pole):                            # two bones, one goal, and where the joint between them points
        a = s.at(up); l1 = (s.p0[low] - s.p0[up]).length; l2 = (s.p0[end] - s.p0[low]).length; d = goal - a; l = min(d.length, (l1 + l2) * .995); d.normalize()
        x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); h = math.sqrt(max(0, l1 * l1 - x * x)); k = (pole - d * pole.dot(d)).normalized(); mid = a + d * x + k * h
        s.aim(up, low, mid - a); s.aim(low, end, a + d * l - s.at(low))
    def hand_axes(s, c, p=None):
        g = (lambda n: p[n]) if p else s.at; return (g(c + ' Finger2') - g(c + ' Hand')).normalized(), (g(c + ' Finger1') - g(c + ' Finger4')).normalized()
    def palm(s, c, d, n, curl, spread=0., grip=False):                 # d: where the fingers go, n: where the palm looks
        d = d.normalized(); n = (n - d * n.dot(d)).normalized(); s.aim(c + ' Hand', c + ' Finger2', d)
        e, v = s.hand_axes(c); m = v.cross(e) * s.sign[c]; m = (m - d * m.dot(d)).normalized(); a = math.atan2(d.dot(m.cross(n)), m.dot(n)); s.spin(c + ' Hand', Quaternion(d, a))
        # half of the twist belongs to the forearm, but it has no second bone for it, so the cuff takes it
        e, v = s.hand_axes(c); ax = d.cross(n).normalized()
        for f in range(1, 5):
            s.spin(f'{c} Finger{f}', Quaternion(n, spread * (f - 2.5) * D2R * (1 if n.cross(v).dot(d) > 0 else -1)))
            for j, k in enumerate((1, 1.15, .8)): s.spin(f'{c} Finger{f}' + ('', '1', '2')[j], Quaternion(ax, curl * k * D2R))
        if grip: s.aim(c + ' Finger0', c + ' Finger01', d * .55 + n * .75 + v * .25); s.aim(c + ' Finger01', c + ' Finger02', d * .55 + n * .45 - v * .55); s.spin(c + ' Finger02', Quaternion(v.cross(d).normalized(), 0))
    def face(s, **k):
        for n, v in k.items(): s.mesh.data.shape_keys.key_blocks[n].value = v
    def stand(s, x, y, yaw, drop, lean, feet, toes, knees=(0, 0)):     # feet: (left, right) as x, y from the middle
        q = Rz(yaw); s.yaw = yaw; s.F = q @ V((0, -1, 0)); side = q @ V((1, 0, 0)); s.put('Pelvis', q, V((x + lean[2], y, s.p0['Pelvis'].z - drop)))
        tilt = Quaternion(side, lean[0] * D2R); s.put('Spine', q); s.put('Spine1', Quaternion(side, lean[0] * .5 * D2R) @ Rz(yaw + lean[1] * .4)); s.put('Spine2', tilt @ Rz(yaw + lean[1]))
        for i, c in enumerate('LR'):
            t = Rz(toes[i]); s.reach(c + ' Thigh', c + ' Calf', c + ' Foot', V((x + feet[i][0], y + feet[i][1], s.p0['L Foot'].z + (feet[i][2] if len(feet[i]) > 2 else 0))), t @ V((knees[i], -1, 0))); s.put(c + ' Foot', t); s.put(c + ' Toe0', t)
    def look(s, yaw, pitch): q = Rz(yaw) @ Rot((1, 0, 0), pitch); s.put('Neck', Rz((yaw + s.yaw) / 2) @ Rot((1, 0, 0), pitch * .5)); s.put('Head', q); s.headq = q
    def to_head(s, p): return s.at('Head') + s.headq @ (V(p) - s.p0['Head'])   # a point of the head as it was before he moved
    def turn(s, objs):                                                 # things that were made on the head of somebody who stands still go along with it
        M = Matrix.Translation(s.at('Head')) @ s.headq.to_matrix().to_4x4() @ Matrix.Translation(-s.p0['Head'])
        for o in objs: o.matrix_world = M @ o.matrix_world


def strands(name, lines, radius, mat):                                 # lines: a list of lists of points
    c = bpy.data.curves.new(name, 'CURVE'); c.dimensions = '3D'; c.bevel_depth = radius; c.bevel_resolution = 1; c.use_fill_caps = True
    for l in lines:
        s = c.splines.new('POLY'); s.points.add(len(l) - 1); n = len(l)
        for i, p in enumerate(l): s.points[i].co = (*p, 1); s.points[i].radius = 1 if i < n * .8 else 1 - .6 * (i - n * .8) / (n * .2)
    o = bpy.data.objects.new(name, c); sc.collection.objects.link(o); c.materials.append(mat); return o


def scalp(man):                                                        # he has to stand still for this one
    dg = bpy.context.evaluated_depsgraph_get(); e = man.mesh.evaluated_get(dg); me = e.to_mesh(); M = man.mesh.matrix_world
    t = BVHTree.FromPolygons([M @ v.co for v in me.vertices], [tuple(p.vertices) for p in me.polygons]); e.to_mesh_clear(); return t


MID = V((0, -.025, 1.70))
def on(tree, d, out):                                                  # the point of the scalp in this direction
    d = d.normalized(); r = tree.ray_cast(MID + d * .5, -d); p = r[0] if r[0] else MID + d * .1; return p + d * out


def wreath(tree, mat, n=5200):                                         # what every one of them still has: from ear to ear, around the back
    L = []
    for _ in range(n):
        a = rnd.uniform(-112, 112) * D2R; front = max(0, abs(a) - 1.45) / .5; hi = .30 + .14 * math.cos(a * 2.2) + .05 * math.sin(a * 9) - .22 * front - abs(rnd.gauss(0, .07)); e = rnd.uniform(-.62 if abs(a) < 1.35 else -.05, hi)   # a = 0 is the back of the head
        if rnd.random() < front * .8: continue
        d = V((math.sin(a), math.cos(a), e)); p = on(tree, d, .0005); fall = V((math.sin(a) * .1, .25 * math.cos(a) + .35 * abs(math.sin(a)), -.75)); q = []
        for k in range(5): u = k / 4; d2 = (p + fall * .026 * u - MID); q.append(on(tree, d2, .001 + .006 * math.sin(u * 2.4) + rnd.uniform(0, .0015)))
        L.append(q)
    return strands('wreath', L, .00055, mat)


def combover(tree, mat, locks=8):                                      # from the left ear over the top, glued down above the right one
    L = []
    for k in range(locks):
        f = k / (locks - 1); y0 = -.46 + .95 * f; bow = rnd.uniform(-.05, .05); stop = rnd.uniform(-66, -50)
        for _ in range(120):
            w = rnd.gauss(0, .024); q = []; z = .0025 + .0045 * rnd.random(); end = stop + rnd.uniform(-7, 7)
            for j in range(15): u = j / 14; a = (66 + (end - 66) * u) * D2R; q.append(on(tree, V((math.sin(a), y0 * (.75 + .25 * math.sin(u * math.pi)) + w * (1 - .3 * u) + bow * u, math.cos(a) + .05)), z))
            L.append(q)
    return strands('combover', L, .0007, mat)


def half_mask(man, mat):                                               # a necktie is enough to be a ninja
    o = man.mesh.copy(); o.data = man.mesh.data.copy(); sc.collection.objects.link(o)
    if o.data.shape_keys: o.shape_key_clear()
    import bmesh
    b = bmesh.new(); b.from_mesh(o.data); uv = b.loops.layers.uv.active; kill = []
    head = next(i for i, m in enumerate(o.data.materials) if 'head' in m.name.lower())
    for f in b.faces:
        u = sum((l[uv].uv for l in f.loops), V((0, 0))) / len(f.loops); x, y = u.x * 1024, 1024 - u.y * 1024; t = min(1, abs(x - 512) / 225)
        if f.material_index != head or not (292 < x < 732 and 318 + 62 * t < y < 535 - 60 * t): kill.append(f)
        f.material_index = 0
    bmesh.ops.delete(b, geom=kill, context='FACES'); bmesh.ops.remove_doubles(b, verts=b.verts, dist=.01)
    for _ in range(9): bmesh.ops.smooth_vert(b, verts=[v for v in b.verts if not v.is_boundary], factor=.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
    b.to_mesh(o.data); b.free(); o.data.materials.clear(); o.data.materials.append(mat)
    m = o.modifiers.new('out', 'DISPLACE'); m.strength = .009 / man.scale.x if abs(o.matrix_world.to_scale().x - 1) > .5 else .009; m.mid_level = 0
    m = o.modifiers.new('thick', 'SOLIDIFY'); m.thickness = .004; m.offset = 1; m = o.modifiers.new('round', 'SUBSURF'); m.levels = m.render_levels = 2; return o


# ---------------------------------------------------------------- things
def box(name, c, s, mat, bevel=.01, rot=None):
    bpy.ops.mesh.primitive_cube_add(size=1, location=c); o = bpy.context.object; o.name = name; o.scale = s; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if rot: o.rotation_euler = [a * D2R for a in rot]
    if bevel: m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = 3
    o.data.materials.append(mat); return o


def tube(name, a, b, r, mat, r2=None):
    a, b = V(a), V(b); bpy.ops.mesh.primitive_cone_add(vertices=32, radius1=r, radius2=r if r2 is None else r2, depth=(b - a).length, location=(a + b) / 2); o = bpy.context.object; o.name = name
    o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = V((0, 0, 1)).rotation_difference((b - a).normalized()); o.data.materials.append(mat)
    for f in o.data.polygons: f.use_smooth = len(f.vertices) == 4
    return o


def comb(at, q, mat):                                                  # teeth along -z, 30 cm: he is a professional
    o = [box('comb', (0, 0, .030), (.30, .016, .045), mat, .006)] + [box('tooth', (-.138 + i * .0172, 0, -.035), (.0085, .010, .10), mat, .003) for i in range(17)]
    M = Matrix.Translation(at) @ q.to_matrix().to_4x4()
    for k in o: update(); k.matrix_world = M @ k.matrix_world
    return o


def light(kind, at, to, power, color, size=1.):
    l = bpy.data.lights.new('l', kind); l.energy = power; l.color = color
    if kind == 'AREA': l.size = size
    if kind == 'POINT': l.shadow_soft_size = .35
    if kind == 'SUN': l.angle = size * D2R
    o = bpy.data.objects.new('l', l); o.visible_camera = False; sc.collection.objects.link(o); o.location = at; o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = (V(to) - V(at)).to_track_quat('-Z', 'Y'); return o


# ---------------------------------------------------------------- the two
def hair_mat(name, c): return material(name, c, .38)
YELLOW, BLUE = (.80, .55, .09), (.10, .25, .56)                       # like cloth on a tape, not like paint


def fighters():
    o = []; brown, dark = hair_mat('brown', (.075, .032, .012)), hair_mat('dark', (.018, .014, .014))
    # SCALPION throws it: the comb, on a rope of his own hair
    a = Man('bm4_facial', 'm015', dyed(YELLOW)); t = scalp(a); hair = [wreath(t, brown), combover(t, brown)]; mask = half_mask(a, rough_stuff('tie', (.42, .22, .012), (.62, .36, .03), 30, .75, .25))
    a.face(AK_01_BrowDownLeft=1, AK_02_BrowDownRight=1, AK_19_EyeSquintLeft=.3, AK_20_EyeSquintRight=.3)
    a.stand(-1.32, 0, 58, .13, (10, -18, .06), ((.43, .12), (-.47, -.10)), (68, 22), (.15, .1)); a.look(66, 4)
    sh = a.at('L UpperArm'); grip = sh + V((.52, -.10, .05)); a.reach('L UpperArm', 'L Forearm', 'L Hand', grip, V((.1, .2, -1))); a.palm('L', V((1, -.1, .05)), V((.05, -.25, -1)), 78, 0, True)
    sh = a.at('R UpperArm'); a.reach('R UpperArm', 'R Forearm', 'R Hand', sh + V((.13, -.16, -.33)), V((-1, -.5, -.1))); a.palm('R', V((.95, -.2, .25)), V((.1, .5, 1)), 78, 0, True)
    a.turn(hair); o += [a.mesh, mask] + hair
    # SUB-HAIRO is the same man in blue, and it has just reached him
    b = Man('bm4_facial', 'm015', dyed(BLUE)); t = scalp(b); hair = [wreath(t, dark)]
    b.face(AK_25_JawOpen=.9, AK_21_EyeWideLeft=1, AK_22_EyeWideRight=1, AK_03_BrowInnerUp=.9, AU_27_MouthStretch=.7,AK_46_MouthStretchLeft=.6, AK_47_MouthStretchRight=.6)
    b.stand(1.34, 0, -56, .10, (16, 8, -.10), ((.42, -.12), (-.30, .12)), (-25, -66), (-.1, 0)); b.look(-50, -4)
    sh = b.at('L UpperArm'); b.reach('L UpperArm', 'L Forearm', 'L Hand', sh + V((.36, -.12, .30)), V((.4, -.2, -1))); b.palm('L', V((.35, -.1, 1)), V((-.35, -1, .1)), 10, 9)
    sh = b.at('R UpperArm'); b.reach('R UpperArm', 'R Forearm', 'R Hand', sh + V((-.40, -.12, -.10)), V((.1, .2, -1))); b.palm('R', V((-.75, -.1, .7)), V((-.6, -.7, -.4)), 12, 9)
    b.turn(hair); o += [b.mesh] + hair
    # his hair leaves with the comb
    top = b.to_head((0, -.05, 1.80)); at = top + V((-.36, -.03, .10)); ivory = material('ivory', (.58, .48, .30), .35); o += comb(at, Rot((0, 1, 0), -14) @ Rot((1, 0, 0), 12), ivory); L = []
    t = BVHTree.FromPolygons(*(lambda e, M: ([M @ v.co for v in e.data.vertices], [tuple(p.vertices) for p in e.data.polygons]))(b.mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()), b.mesh.matrix_world)); mid = b.to_head(MID)
    for i in range(900):
        d = b.headq @ V((rnd.uniform(-.8, .8), rnd.uniform(-.75, .6), 1)).normalized(); r = t.ray_cast(mid + d * .5, -d); p = r[0] or mid + d * .1; e = at + V((rnd.uniform(-.12, .13), rnd.gauss(0, .006), rnd.uniform(-.075, .0))); m = p + d * rnd.uniform(.02, .05) + (e - p) * .25
        L.append([p * (1 - u) ** 2 + m * (2 * u * (1 - u)) + e * u * u for u in [j / 9 for j in range(10)]])
    o.append(strands('pulled', L, .0011, dark))
    # the rope: out of his comb-over, through his fist, all the way over. Three strands, twisted
    fist = (a.at('L Finger2') + a.at('L Finger21') + a.at('L Finger0')) / 3 + V((0, 0, -.018)); root = a.to_head((-.02, -.06, 1.795)); back = at + V((-.155, 0, .0)); path = []
    for i in range(30): u = i / 30; m = root + V((.20, -.05, .30)); path.append(root * (1 - u) ** 2 + m * (2 * u * (1 - u)) + fist * u * u)
    for i in range(91): u = i / 90; p = fist.lerp(back, u); p.z += .075 * math.sin(u * 15) * (1 - u) ** .7 * min(1, u * 8) + .02 * math.sin(u * math.pi); path.append(p)
    L = []
    for s in range(3):
        for _ in range(26):
            r0, a0 = .007 * math.sqrt(rnd.random()), rnd.uniform(0, 6.28); q = []; l = 0
            for i, p in enumerate(path):
                f = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized(); n = f.cross(V((0, 1, 0))).normalized(); m = f.cross(n); l += (p - path[max(i - 1, 0)]).length; w = l * 48 + s * 2.094; q.append(p + n * (.0095 * math.cos(w) + r0 * math.cos(a0)) + m * (.0095 * math.sin(w) + r0 * math.sin(a0)))
            L.append(q)
    o.append(strands('rope', L, .0018, hair_mat('rope', (.16, .070, .025)))); return o, a, b


# ---------------------------------------------------------------- the place: the inner courtyard of RECEDE & SONS
def stage():
    o = []; was = set(bpy.data.objects)
    stone = rough_stuff('stone', (.10, .095, .10), (.33, .30, .28), 2.6, .85, .5, (1.15, 1.15, .012, False)); wall = rough_stuff('wall', (.13, .10, .085), (.40, .33, .27), 1.7, .9, .6, (.95, .42, .012, True)); pale = rough_stuff('pale', (.22, .19, .16), (.52, .46, .39), 3.2, .85, .6); dark = rough_stuff('dark', (.05, .045, .05), (.17, .15, .15), 3, .8, .5)
    red = material('carpet', (.34, .012, .018), .95); gold = material('gold', (.80, .50, .14), .32, 1); black = material('leather', (.018, .016, .016), .38); chrome = material('chrome', (.7, .7, .72), .2, 1); plastic = material('plastic', (.62, .60, .53), .5); gray = material('gray', (.12, .12, .13), .5); ink = material('ink', (.02, .015, .015), .9); glow = material('glow', (.10, .45, .18), .5, emit=.6)
    box('ground', (0, 14, -.1), (40, 50, .2), stone, 0)
    for i in range(6): box('step', (0, 7.6 + i * .17, .09 + i * .18), (6.6 - i * .35, 3.6, .18), pale, .015)
    for i in range(6): box('runner', (0, 7.6 + i * .17 - .012, .095 + i * .18), (1.5, 3.6, .184), red, .01)
    box('runner', (0, 3.9, .004), (1.5, 4.0, .012), red, .004)
    for s in (-1, 1): box('edge', (s * .70, 3.9, .008), (.06, 4.0, .012), gold, .002)
    box('wall', (0, 11.6, 2.0), (16, .6, 4.0), wall, .02); box('cap', (0, 11.5, 4.06), (16.2, .95, .20), pale, .03); box('foot', (0, 11.25, .22), (16, .25, .44), pale, .03)
    for x in (-5.4, -3.3, 3.3, 5.4):                                   # columns
        tube('column', (x, 10.85, .35), (x, 10.85, 3.7), .27, pale, .23); box('base', (x, 10.85, .18), (.80, .80, .36), pale, .03); box('head', (x, 10.85, 3.82), (.78, .78, .26), pale, .04)
    for x in (-2.15, 2.15):                                            # the house colors: a comb
        box('banner', (x, 11.22, 2.45), (1.05, .03, 2.5), red, .004); box('rod', (x, 11.18, 3.72), (1.25, .05, .05), gold, .02)
        box('sign', (x, 11.19, 2.85), (.70, .02, .15), ink, .004)
        for i in range(8): box('sign', (x - .315 + i * .09, 11.19, 2.55), (.045, .02, .52), ink, .004)
    # his chair
    z = 1.08; y = 7.7
    box('seat', (0, y, z + .48), (.62, .60, .15), black, .06); box('back', (0, y + .30, z + 1.05), (.66, .15, 1.06), black, .07, (-6, 0, 0)); box('headrest', (0, y + .31, z + 1.52), (.50, .16, .26), black, .07, (-6, 0, 0))
    for s in (-1, 1): box('arm', (s * .36, y - .02, z + .74), (.09, .46, .06), black, .025); tube('post', (s * .36, y + .05, z + .46), (s * .36, y + .05, z + .72), .022, chrome)
    tube('stem', (0, y, z + .10), (0, y, z + .42), .035, chrome)
    for i in range(5): a = (i * 72 + 18) * D2R; tube('leg', (0, y, z + .10), (.33 * math.cos(a), y - .33 * math.sin(a), z + .06), .025, chrome)
    # what an office needs: a water cooler and a copier
    x, y = -4.0, 8.7; box('cooler', (x, y, .52), (.36, .36, 1.04), plastic, .03); tube('bottle', (x, y, 1.10), (x, y, 1.42), .135, material('water', (.16, .42, .80), .1)); tube('bottle', (x, y, 1.03), (x, y, 1.10), .05, material('w2', (.16, .42, .80), .1), .135); box('tap', (x, y - .19, .80), (.20, .05, .14), gray, .01)
    x = 4.05; box('copier', (x, y, .45), (.95, .62, .90), plastic, .03); box('lid', (x, y, .955), (.90, .60, .08), gray, .02); box('tray', (x - .56, y, .62), (.28, .40, .025), plastic, .008, (0, 14, 0)); box('panel', (x + .25, y - .315, .83), (.30, .02, .09), glow, .004)
    for k in (.20, .42): box('drawer', (x, y - .315, k), (.84, .02, .17), plastic, .008); box('handle', (x, y - .33, k + .04), (.20, .02, .02), gray, .005)
    o = [k for k in bpy.data.objects if k not in was]
    # the boss still has all of his
    m = Man('bm1', 'm005'); m.stand(0, 7.62, 0, -.705, (-4, 0, 0), ((.16, -.50, 1.08), (-.17, -.47, 1.08)), (12, -12)); m.look(-8, 6); o.append(m.mesh)
    for c, s in (('L', 1), ('R', -1)): m.reach(c + ' UpperArm', c + ' Forearm', c + ' Hand', V((s * .355, 7.42, 1.915)), V((s * .8, .5, -.6))); m.palm(c, V((0, -1, -.12)), V((0, .1, -1)), 14)
    for f, t, x, yaw in (('bm3', 'm020', -1.28, 20), ('bm6', 'm025', 1.28, -20)):
        m = Man(f, t); m.stand(x, 5.3, yaw, .005, (0, 0, 0), ((.13, 0), (-.13, .02)), (yaw + 14, yaw - 14)); m.look(yaw * .6, 2); q = Rz(yaw); mid = V((x, 5.3, .98)) + q @ V((0, -.20, 0))
        m.reach('R UpperArm', 'R Forearm', 'R Hand', mid + q @ V((-.07, .0, .03)), q @ V((-1, .5, -.3))); m.palm('R', q @ V((.9, -.15, -.45)), q @ V((.1, 1, -.1)), 16)
        m.reach('L UpperArm', 'L Forearm', 'L Hand', mid + q @ V((.09, -.045, .04)), q @ V((1, .5, -.3))); m.palm('L', q @ V((-.9, -.10, -.45)), q @ V((-.1, 1, -.1)), 22); o.append(m.mesh)
    return o


# ---------------------------------------------------------------- pictures
def camera():
    c = bpy.data.cameras.new('c'); c.sensor_width = 36; c.lens = 665 / 400 * 36; o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); o.location = (0, -7, 1.27); o.rotation_euler = (math.pi / 2, 0, 0); sc.camera = o; return o


def render(name, w=W * Z, h=H * Z, samples=96, clear=False):
    sc.render.engine = 'CYCLES'; p = bpy.context.preferences.addons['cycles'].preferences if 'cycles' in bpy.context.preferences.addons else None
    if p:
        p.compute_device_type = 'OPTIX'; p.get_devices()
        for d in p.devices: d.use = d.type == 'OPTIX'
        sc.cycles.device = 'GPU'
    sc.cycles.samples = samples; sc.cycles.use_denoising = True; sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.resolution_percentage = 100; sc.render.film_transparent = clear; sc.view_settings.view_transform = 'Standard'
    if hasattr(sc.render.image_settings, 'media_type'): sc.render.image_settings.media_type = 'IMAGE'
    sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'; sc.render.filepath = os.path.join(OUT, name + '.png'); bpy.ops.render.render(write_still=True)
    return pixels(bpy.data.images.load(sc.render.filepath, check_existing=False))


def world(c, s):
    w = bpy.data.worlds.new('w'); w.use_nodes = True; b = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); b.inputs[0].default_value = (*c, 1); b.inputs[1].default_value = s; sc.world = w


def only(objs, lights, all_lights):
    for o in bpy.data.objects:
        if o.type in ('MESH', 'CURVE'): o.hide_render = o not in objs
    for l in all_lights: l.hide_render = l not in lights


camera()
men, A, B = fighters()
place = stage()
studio = [light('AREA', (-2.6, -5.5, 4.2), (0, 0, 1), 470, (1, .96, .90), 1.1), light('AREA', (3.4, -4.5, 2.2), (0, 0, 1), 130, (.85, .92, 1), 2.5), light('AREA', (3.2, 2.6, 3.4), (.3, 0, 1.2), 170, (1, .9, .8), 1.0), light('AREA', (-3.4, 2.6, 3.4), (-.3, 0, 1.2), 170, (.85, .9, 1), 1.0)]
dusk = [light('SUN', (-6, -6, 9), (0, 6, 0), 2.3, (1, .78, .56), 3), light('AREA', (0, 3.5, 6), (0, 8, 1), 260, (.80, .85, 1), 4)] + [light('POINT', (x, 9.9, 4.5), (0, 0, 0), 60, (1, .66, .32)) for x in (-5.4, -3.3, 3.3, 5.4)]
every = studio + dusk
world((.55, .58, .65), .28); only(men, studio, every); front = render('men', clear=True)
world((.24, .22, .34), .55); only(place, dusk, every); back = render('place', clear=True)


# ---------------------------------------------------------------- 1992
def shrink(a): return a.reshape(H, Z, W, Z, -1).mean((1, 3))


def palette(px, n):                                                    # median cut, and then a few rounds of moving the colors to where they are needed
    cuts = [px]
    while len(cuts) < n:
        cuts.sort(key=lambda c: -(c.max(0) - c.min(0)).max() * len(c) ** .5); c = cuts.pop(0); k = (c.max(0) - c.min(0)).argmax(); c = c[c[:, k].argsort()]; cuts += [c[:len(c) // 2], c[len(c) // 2:]]
    p = np.array([c.mean(0) for c in cuts])
    for _ in range(6):
        w = nearest(px, p)
        for i in range(n):
            if (w == i).any(): p[i] = px[w == i].mean(0)
    return np.round(p * 31) / 31                                       # the board had 5 bits per channel


def nearest(px, p): return np.concatenate([((c[:, None] - p[None]) ** 2).sum(2).argmin(1) for c in np.array_split(px, max(1, len(px) // 20000))])


def tape(c, mask=None):                                                # a camcorder: sharp in brightness, too sharp even, and soft in color
    l = c @ np.array((.3, .59, .11)); ch = c - l[..., None]; w = np.ones_like(l) if mask is None else mask.astype(float)
    s = lambda a: sum(np.roll(a, i, 1) * k for i, k in ((-2, .1), (-1, .2), (0, .4), (1, .2), (2, .1))); ws = np.maximum(s(w), .01); ch = np.stack([s(ch[..., i] * w) / ws for i in range(3)], 2)
    m = lambda a: sum(np.roll(a, (j, i), (0, 1)) for i in (-1, 0, 1) for j in (-1, 0, 1)) / 9; soft = m(l * w) / np.maximum(m(w), .01); l = l + .75 * (l - soft); return np.clip(l[..., None] + ch, 0, 1)


def curve(c, k): return c + k * (c * c * (3 - 2 * c) - c)


rng = np.random.default_rng(3); f = shrink(np.dstack([front[..., :3] * front[..., 3:], front[..., 3:]])); al = f[..., 3]; mask = al > .42; col = np.clip(f[..., :3] / np.maximum(al, .01)[..., None], 0, 1)
col = tape(curve(col, .55), mask); col = np.clip(col + rng.normal(0, .016, col.shape[:2])[..., None], 0, 1)
for side in (slice(0, W // 2), slice(W // 2, W)):
    m = mask[:, side]; px = col[:, side][m]; p = palette(px, 56); q = col[:, side].copy(); q[m] = p[nearest(px, p)]; col[:, side] = q
b = shrink(np.dstack([back[..., :3] * back[..., 3:], back[..., 3:]])); y, x = np.mgrid[0:H, 0:W] / 1.
n = sum(np.interp(x * s + 60 * np.sin(y * .05 * s + i), np.arange(0, 1600), np.convolve(rng.random(1600), np.ones(23) / 23, 'same')) for i, s in enumerate((.35, .8, 1.7))) / 3
t = np.clip(y / 50, 0, 1)[..., None] ** 1.5; sky = np.array((.10, .045, .17)) * (1 - t) + np.array((.86, .36, .16)) * t; cl = np.clip((n - .47 + .05 * np.sin(y * .22 + n * 9)) * 9, 0, 1)[..., None]; sky = sky * (1 - .6 * cl) + np.array((.20, .07, .16)) * .6 * cl
hill = 50 - 17 * np.interp(x, np.arange(0, 400, 9), np.convolve(np.random.default_rng(8).random(49), (.25, .5, .25), 'same')[2:47]) * 1.6; sky = np.where((y > hill)[..., None], np.array((.13, .07, .15)) * (1 + .5 * n[..., None]), sky)
bg = sky * (1 - b[..., 3:]) + b[..., :3]; bg = curve(np.clip(bg, 0, 1), .35); edge = bg.copy()
for who in (A, B):                                                     # the shadow is one dark oval, as it should be
    cx = W / 2 + (who.at('Pelvis').x) * 95; d = ((x - cx) / 56) ** 2 + ((y - 270) / 6.5) ** 2; bg = np.where((d < 1)[..., None], bg * .42, bg)
bay = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .47; bg = tape(bg); bg[[0, -1]] = edge[[0, -1]]; bg[:, [0, 1, -2, -1]] = edge[:, [0, 1, -2, -1]]; px = np.clip(bg + np.tile(bay, (H // 4, W // 4))[..., None] * .045, 0, 1).reshape(-1, 3); p = palette(px, 120); bg = p[nearest(px, p)].reshape(H, W, 3)
out = np.where(mask[..., None], col, bg); (np.clip(out, 0, 1) * 255 + .5).astype(np.uint8).tofile(os.path.join(OUT, 'fight.rgb'))
big = np.ones((H * 4, W * 4, 4), np.float32); big[..., :3] = out.repeat(4, 0).repeat(4, 1); im = image('fight', big); im.filepath_raw = os.path.join(OUT, 'fight.png'); im.file_format = 'PNG'; im.save()
print('ALL FILMED')
