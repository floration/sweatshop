# GGsoft product pictures. Started by products.mjs. 1 unit = 1 cm.
import bpy, bmesh, sys, os, math, ctypes, random
from math import sin, cos, pi, exp, radians
from mathutils import Vector, Matrix, noise

ctypes.windll.kernel32.SetPriorityClass(ctypes.c_void_p(-1), 0x40)  # idle priority, people use this PC
OBJ, OUT, WHAT, PCT, SPP = sys.argv[sys.argv.index('--') + 1:]
PCT, SPP = int(PCT), int(SPP)
INK, PAPER, RED, BLUE, OCHRE = '#1D1C1A', '#E8E3D3', '#B3321F', '#1E4A78', '#C98A1B'


def lin(h):
    c = [int(h[k:k + 2], 16) / 255 for k in (1, 3, 5)]
    return tuple(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c) + (1,)


# ---------- materials
class Mat:
    def __init__(s, name, col, rough=.5, spec=.5, coat=0):
        s.m = bpy.data.materials.new(name)
        s.m.use_nodes = True
        s.n, s.l = s.m.node_tree.nodes, s.m.node_tree.links
        s.b = next(x for x in s.n if x.type == 'BSDF_PRINCIPLED')
        s.b.inputs['Base Color'].default_value = lin(col)
        s.b.inputs['Roughness'].default_value = rough
        s.b.inputs['Specular IOR Level'].default_value = spec
        s.b.inputs['Coat Weight'].default_value = coat
        s.col, s.normal = None, None

    def add(s, t, **k):
        x = s.n.new(t)
        for a, v in k.items():
            setattr(x, a, v)
        return x

    def image(s, name, uv=None, data=False, clip=False):
        x = s.add('ShaderNodeTexImage', interpolation='Cubic', extension='CLIP' if clip else 'EXTEND')
        x.image = bpy.data.images.load(os.path.join(OBJ, name + '.png'), check_existing=True)
        if data:
            x.image.colorspace_settings.name = 'Non-Color'
        if uv:
            s.l.new(uv, x.inputs['Vector'])
        return x

    def planar(s, cx, cy, w, h):  # object x and y to a picture of w x h around cx, cy
        t, m = s.add('ShaderNodeTexCoord'), s.add('ShaderNodeMapping')
        m.inputs['Location'].default_value = (.5 - cx / w, .5 - cy / h, 0)
        m.inputs['Scale'].default_value = (1 / w, 1 / h, 0)
        s.l.new(t.outputs['Object'], m.inputs['Vector'])
        return m.outputs['Vector']

    def print_logo(s, name, base, gg, sft, cx, cy, w, h):
        im = s.image('mask_' + name, s.planar(cx, cy, w, h), data=True, clip=True)
        sp = s.add('ShaderNodeSeparateColor')
        s.l.new(im.outputs['Color'], sp.inputs[0])
        prev = None
        for k, c in ((0, gg), (1, sft)):
            mx = s.add('ShaderNodeMix', data_type='RGBA')
            s.l.new(sp.outputs[k], mx.inputs['Factor'])
            cols = [q for q in mx.inputs if q.type == 'RGBA']
            cols[1].default_value = lin(c)
            if prev:
                s.l.new(prev, cols[0])
            else:
                cols[0].default_value = lin(base)
            prev = next(q for q in mx.outputs if q.type == 'RGBA')
        s.l.new(prev, s.b.inputs['Base Color'])
        return s

    def grain(s, scale, strength, dist=.01, detail=2, tex='ShaderNodeTexNoise'):
        t, n, b = s.add('ShaderNodeTexCoord'), s.add(tex), s.add('ShaderNodeBump')
        n.inputs['Scale'].default_value = scale
        if 'Detail' in n.inputs:
            n.inputs['Detail'].default_value = detail
        b.inputs['Strength'].default_value = strength
        b.inputs['Distance'].default_value = dist
        s.l.new(t.outputs['Object'], n.inputs['Vector'])
        s.l.new(n.outputs[0], b.inputs['Height'])
        s.l.new(b.outputs[0], s.b.inputs['Normal'])
        if s.normal:
            s.l.new(s.normal, b.inputs['Normal'])
        s.normal = b.outputs[0]
        return s

    def soft_edges(s, r=.035):
        b = s.add('ShaderNodeBevel', samples=6)
        b.inputs['Radius'].default_value = r
        s.normal = b.outputs[0]
        s.l.new(s.normal, s.b.inputs['Normal'])
        return s


def flat(name, col, rough=.5, **k):
    return Mat(name, col, rough, **k).m


def art(name, rough=.42):
    k = Mat(name, PAPER, rough)
    k.l.new(k.image(name).outputs['Color'], k.b.inputs['Base Color'])
    return k.m


# ---------- meshes
def obj(name, me, mats=(), parent=None):
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    for m in mats:
        me.materials.append(m)
    o.parent = parent
    return o


def mesh(name, verts, faces):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.update()
    return me


def smooth(me, deg=35):
    bm = bmesh.new()
    bm.from_mesh(me)
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0) < radians(deg)
    bm.to_mesh(me)
    bm.free()


def rbox(name, x, y, z, r, seg=4, mats=(), parent=None):  # rounded box between pairs
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co = Vector((x[0] + (v.co.x + .5) * (x[1] - x[0]), y[0] + (v.co.y + .5) * (y[1] - y[0]), z[0] + (v.co.z + .5) * (z[1] - z[0])))
    if r:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=r, segments=seg, profile=.5, affect='EDGES')
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    smooth(me)
    return obj(name, me, mats, parent)


def boolean(o, cutters, op='DIFFERENCE'):
    for c in cutters:
        m = o.modifiers.new('b', 'BOOLEAN')
        m.operation, m.object, m.solver = op, c, 'EXACT'
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    o.modifiers.clear()
    o.data = me
    return o


def tube(pts, r, mat, parent=None, name='tube'):
    c = bpy.data.curves.new(name, 'CURVE')
    c.dimensions, c.bevel_depth, c.bevel_resolution, c.resolution_u = '3D', r, 6, 24
    s = c.splines.new('NURBS')
    s.points.add(len(pts) - 1)
    for p, q in zip(s.points, pts):
        p.co = (*q, 1)
    s.use_endpoint_u, s.order_u = True, 4
    c.materials.append(mat)
    o = bpy.data.objects.new(name, c)
    bpy.context.collection.objects.link(o)
    o.parent = parent
    return o


# ---------- the mouse. Front is +y, bottom at z = 0
E = 2.75


def shape(p):
    x, y, z = p
    n = (abs(x) ** E + abs(y) ** E + abs(z) ** E) ** (1 / E)
    x, y, z = x / n, y / n, z / n
    waist = 1 - .10 * exp(-((y - .15) / .34) ** 2) - .05 * max(0, y)
    H = 3.45 - 1.25 * max(0, min(1, (y + .25) / 1.25)) ** 1.15
    return Vector((x * 3.25 * waist, y * 6.2, max(z * 1.3, -.42) + .5 if z < 0 else z * H + .5))


def seam(y):
    return 1.42 - .045 * y


def body(name, off=0, n=88):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=2)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=n, use_grid_fill=True)
    for v in bm.verts:
        v.co = shape([math.tan(c * pi / 4) for c in v.co])
    bm.normal_update()
    if off:
        for v, q in [(v, v.co + v.normal * off) for v in bm.verts]:
            v.co = q
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    return obj(name, me)


def slab(f, th, x, y, name='slab', n=40):  # a thin sheet that follows z = f(y)
    v, q = [], []
    for k in range(n + 1):
        yy = y[0] + (y[1] - y[0]) * k / n
        z = f(yy)
        v += [(x[0], yy, z - th / 2), (x[1], yy, z - th / 2), (x[1], yy, z + th / 2), (x[0], yy, z + th / 2)]
    for k in range(n):
        a, b = 4 * k, 4 * k + 4
        q += [(a + j, a + (j + 1) % 4, b + (j + 1) % 4, b + j) for j in range(4)]
    q += [(3, 2, 1, 0), (4 * n, 4 * n + 1, 4 * n + 2, 4 * n + 3)]
    me = mesh(name, v, q)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    return obj(name, me)


AWAY = ((1.2, 13), (5, 17), (12, 18), (22, 15), (40, 26))


def mouse(shell, sides, wheel, gg, sft, tag, cable=None, way=AWAY):
    root = bpy.data.objects.new('mouse_' + tag, None)
    bpy.context.collection.objects.link(root)
    m_top = Mat('shell' + tag, shell, .36).soft_edges().grain(900, .12, .004).print_logo('stack', shell, gg, sft, 0, -2.55, 3.5, 3.5 * 161.6 / 208).m
    m_low = Mat('sides' + tag, sides, .55).soft_edges().grain(260, .25, .006).m
    m_in = flat('gap' + tag, '#080808', .8)
    slot = rbox('slot', (-.5, .5), (2.45, 5.05), (.9, 9), .45, 8)
    cuts = [slab(seam, .1, (-9, 9), (-9, 9)), rbox('slit', (-.05, .05), (1.1, 9), (1.3, 9), 0), slot]
    # the line between the buttons and the palm, a shallow arch
    pts = [(-9 + k * .45, 1.1 - .035 * (-9 + k * .45) ** 2) for k in range(41)]
    v, q = [], []
    for x, y in pts:
        z = seam(y)
        v += [(x, y - .05, z), (x, y + .05, z), (x, y + .05, 9), (x, y - .05, 9)]
    for k in range(40):
        q += [(4 * k + j, 4 * k + 4 + j, 4 * k + 4 + (j + 1) % 4, 4 * k + (j + 1) % 4) for j in range(4)]
    q += [(0, 1, 2, 3), (163, 162, 161, 160)]
    me = mesh('arch', v, q)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    cuts.append(obj('arch', me))
    for z in (.45, .72, .99):  # three rails along each side, like the GG
        for s in (-1, 1):
            cuts.append(slab(lambda y, z=z: z - .02 * y, .12, (1.7, 9) if s > 0 else (-9, -1.7), (-3.4, 3.4)))
    out = boolean(body('outer' + tag), cuts)
    out.data.materials.clear()
    out.data.materials.append(m_top)
    out.data.materials.append(m_low)
    for f in out.data.polygons:
        f.material_index = 0 if f.center.z > seam(f.center.y) else 1
    smooth(out.data)
    out.parent = root
    inner = body('inner' + tag, -.14)
    bm = bmesh.new()
    bm.from_mesh(inner.data)
    hole = [f for f in bm.faces if abs(f.calc_center_median().x) < .5 and 2.45 < f.calc_center_median().y < 5.05 and f.calc_center_median().z > 1.2]
    bmesh.ops.delete(bm, geom=hole, context='FACES')
    bm.to_mesh(inner.data)
    bm.free()
    inner.data.materials.append(m_in)
    smooth(inner.data)
    inner.parent = root
    # two thumb buttons that follow the shell
    for y in ((-1.55, .3), (.42, 2.2)):
        b = boolean(body('thumb', .11, 60), [rbox('tb', (-9, -1.5), y, (2.0, 2.55), .16, 4)], 'INTERSECT')
        b.data.materials.clear()
        b.data.materials.append(m_low)
        smooth(b.data)
        b.parent = root
    for o in cuts + [o for o in bpy.data.objects if o.name.startswith('tb')]:
        bpy.data.objects.remove(o)
    # wheel: ribbed, sits in the slot
    top = shape((0, 3.75 / 6.2, 1.02)).z
    n, R, v, q = 144, 1.15, [], []
    rows = [(-.33, .93), (-.27, 1), (-.12, 1), (-.09, .95), (.09, .95), (.12, 1), (.27, 1), (.33, .93)]
    for k in range(n):
        a = 2 * pi * k / n
        for j, (x, s) in enumerate(rows):
            r = R * s - (.03 if k % 4 == 0 and j in (1, 2, 5, 6) else 0)
            v.append((x, r * cos(a), r * sin(a)))
    for k in range(n):
        q += [(8 * k + j, 8 * k + j + 1, 8 * ((k + 1) % n) + j + 1, 8 * ((k + 1) % n) + j) for j in range(7)]
    q += [tuple(8 * k for k in range(n)), tuple(8 * k + 7 for k in reversed(range(n)))]
    w = obj('wheel', mesh('wheel', v, q), [Mat('wheel' + tag, wheel, .45).m], root)
    smooth(w.data, 25)
    w.location = (0, 3.75, top - R + .3)
    zt = shape((0, 1.75 / 6.2, 1.0)).z
    d = rbox('dpi', (-.27, .27), (1.45, 2.1), (zt - .4, zt + .1), .1, 4, [m_low], root)
    d.name = 'dpi'
    for y in (-4.3, 4.3):
        rbox('foot', (-1.6, 1.6), (y - .4, y + .4), (0, .12), .03, 2, [flat('foot', '#777777', .4)], root)
    if cable:
        m = Mat('cable' + tag, cable, .7).grain(14, .5, .03, tex='ShaderNodeTexVoronoi').m
        tube([(0, 5.6, .72), (0, 7.2, .7)], .27, m_low, root, 'relief')
        tube([(0, 6.6, .7), (0, 8.4, .68), (way[0][0] * .2, 10, .25)] + [(x, y, .17) for x, y in way], .17, m, root, 'cable')
    return root


def place(o, x, y, rot=0, z=0):
    o.location, o.rotation_euler = (x, y, z), (0, 0, radians(rot))
    return o


# ---------- cardboard. Front looks at -y, stands on z = 0, x centered
def carton(name, w, d, h, front, right, top, rest, bev=.05):
    x, v = w / 2, []
    for z in (0, h):
        v += [(-x, 0, z), (x, 0, z), (x, d, z), (-x, d, z)]
    f = [(0, 1, 5, 4), (1, 2, 6, 5), (4, 5, 6, 7), (2, 3, 7, 6), (3, 0, 4, 7), (3, 2, 1, 0)]
    me = mesh(name, v, f)
    uv = me.uv_layers.new()
    for p in me.polygons:
        for l, c in zip(p.loop_indices, ((0, 0), (1, 0), (1, 1), (0, 1))):
            uv.data[l].uv = c
        p.material_index = min(p.index, 3)
    o = obj(name, me, [front, right, top, rest])
    b = o.modifiers.new('bev', 'BEVEL')
    b.width, b.segments = bev, 3
    return o


def mouse_box(c):
    return carton('mbox' + c, 15, 7, 20, art('box_front_' + c), art('box_side_' + c), art('box_top_' + c), flat('boxrest' + c, {'red': RED, 'blue': BLUE, 'black': INK}[c], .42))


def shirt_box(c):  # closed, standing on its short side
    base = {'red': RED, 'blue': BLUE}[c]
    o = carton('sbox' + c, 24, 3.9, 32, art('lid_' + c), art('lid_side_' + c), flat('sboxrest' + c, base, .42), flat('sboxr' + c, base, .42))
    b = carton('sbase' + c, 23.6, 1.3, 31.6, *[flat('sbasein' + c, PAPER, .6)] * 4)
    b.parent, b.location = o, (0, 3.75, .2)
    return o


# ---------- the folded shirt, lying in an open box. Top of the shirt is +y
def folded_shirt(parent, z0):
    W, L, th, nx, ny = 20.6, 27, 2.6, 330, 430
    cy, rx, ry = L / 2 - .6, 5.0, 4.3
    v, ribs = [], []

    def wr(x, y):
        a = noise.noise(Vector((x * .10 + 3, y * .10, 1)))
        fold = noise.noise(Vector((x * .16 + y * .10, y * .045 - x * .02, 7)))
        fine = noise.noise(Vector((x * .55 + y * .25, y * .16, 4)))
        crease = 1 - min(1, abs(noise.noise(Vector((x * .13 - y * .06, y * .07 + x * .05, 11)))) * 5)  # soft ridges where it was folded
        return .4 * a + .5 * (abs(fold) ** .8) + .11 * fine + .09 * crease ** 2

    for j in range(ny + 1):
        for i in range(nx + 1):
            x, y = (i / nx - .5) * W, (j / ny - .5) * L
            d = min(W / 2 - abs(x), L / 2 - abs(y))
            if y > 0 and abs(x) < 6.5:  # the back of the neck stays up to the edge
                d = min(W / 2 - abs(x), (L / 2 - y) * (4 if abs(x) < 5.5 else 4 - 3 * (abs(x) - 5.5)))
            t = min(1, max(0, d) / .9)
            z = th * math.sqrt(1 - (1 - t) ** 2) + wr(x, y) * min(1, d / 2)
            q = math.hypot(x / rx, (y - cy) / ry)
            rib = 0
            if y < cy + 2 and q < 1.27:
                a = math.atan2((y - cy) / ry, x / rx)
                k = lambda e0, e1, s: max(0, min(1, (s - e0) / (e1 - e0)))
                if q > 1:
                    z += .16 * min(k(1, 1.05, q), 1 - k(1.23, 1.27, q))
                    rib = 1
                    z += .025 * sin(a * 92)
                else:
                    z -= .75 * (1 - k(.97, 1, q))
                    back = y - (cy - 1.35 + .045 * x * x)  # the back of the collar, seen through the neck
                    if back > 0 and q < .97:
                        z += .38 * min(1, back / .12)
                        rib = 1
                        z += .025 * sin(x * 17)
            v.append((x, y, z + z0))
            ribs.append(rib)
    f = [(j * (nx + 1) + i, j * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i) for j in range(ny) for i in range(nx)]
    me = mesh('shirt', v, f)
    m = Mat('cloth', '#1a1a1b', .88, .25).grain(38, .35, .02, 3).print_logo('plain', '#1a1a1b', '#D9543A', PAPER, 0, 3.0, 15.5, 15.5 * 100 / 604)
    m.b.inputs['Sheen Weight'].default_value = .25
    m.b.inputs['Sheen Roughness'].default_value = .4
    o = obj('shirt', me, [m.m], parent)
    for p in me.polygons:
        p.use_smooth = True
    # woven label inside the neck
    lab = Mat('label', RED, .8, .2).print_logo('plain', RED, PAPER, PAPER, 0, 0, 2.7, 2.7 * 100 / 604)
    l = rbox('label', (-1.7, 1.7), (-.55, .55), (0, .06), .02, 2, [lab.m], parent)

    def height(x, y):
        i, j = round((x / W + .5) * nx), round((y / L + .5) * ny)
        return v[j * (nx + 1) + i][2]
    l.location = (0, cy - 2.15, max(height(a, cy - 2.15 + b) for a in (-1.6, 0, 1.6) for b in (-.5, 0, .5)) + .01)
    return height


def open_box(c):
    root = bpy.data.objects.new('open', None)
    bpy.context.collection.objects.link(root)
    out, inn = flat('obo' + c, PAPER, .55), flat('obi' + c, PAPER, .6)
    w, l, h, t = 23.6, 31.6, 4.4, .18
    rbox('floor', (-w / 2, w / 2), (-l / 2, l / 2), (0, t), .02, 2, [inn], root)
    for x in (-w / 2, w / 2 - t):
        rbox('wall', (x, x + t), (-l / 2, l / 2), (0, h), .05, 2, [out], root)
    for y in (-l / 2, l / 2 - t):
        rbox('wall', (-w / 2, w / 2), (y, y + t), (0, h), .05, 2, [out], root)
    # tissue paper around the shirt
    nx, ny, v = 200, 260, []
    W, L = w - 2 * t - .1, l - 2 * t - .1
    for j in range(ny + 1):
        for i in range(nx + 1):
            x, y = (i / nx - .5) * W, (j / ny - .5) * L
            p = Vector((x * .32, y * .32, 0))
            cr = noise.voronoi(p + noise.noise_vector(p) * .5)[0]
            edge = max(abs(x) - 9.2, abs(y) - 12.4, 0)
            v.append((x, y, .35 + min(1.6, edge * .9) + .9 * min(1, (cr[1] - cr[0]) * 1.3) * (.3 + min(1, edge)) + .25 * noise.noise(p * 3)))
    f = [(j * (nx + 1) + i, j * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i) for j in range(ny) for i in range(nx)]
    ti = obj('tissue', mesh('tissue', v, f), [flat('tissue', '#F2EFE6', .75)], root)
    smooth(ti.data, 50)
    height = folded_shirt(root, 1.3)
    # swing tag, lying on the shirt with its string to the collar
    tag = rbox('tag', (-2.1, 2.1), (-3.78, 3.78), (0, .07), .02, 2, [], root)
    k = Mat('tagart', RED, .5)
    k.l.new(k.image('tag', k.planar(0, 0, 4.2, 7.56)).outputs['Color'], k.b.inputs['Base Color'])
    tag.data.materials.append(k.m)
    ang, tx, ty = radians(-14), 5.4, -5.6
    pts = [Matrix.Rotation(ang, 3, 'Z') @ Vector((a, b, 0)) + Vector((tx, ty, 0)) for a in (-2, -1, 0, 1, 2) for b in (-3.7, -1.8, 0, 1.8, 3.7)]
    tag.location, tag.rotation_euler = (tx, ty, max(height(p.x, p.y) for p in pts) + .02), (0, 0, ang)
    hole = tag.location + Matrix.Rotation(ang, 3, 'Z') @ Vector((0, 3.2, .08))
    ey = obj('eyelet', bpy.data.meshes.new('eyelet'), [flat('eyelet', '#C9C4B4', .3)], root)
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, cap_ends=True, radius=.3, segments=40)
    bm.to_mesh(ey.data)
    bm.free()
    ey.location = hole
    path = [Vector((hole.x, hole.y)), Vector((7.2, .3)), Vector((8.4, 5.5)), Vector((7.6, 9.4)), Vector((6.4, 11.4)), Vector((4.7, 12.2))]
    s = []
    for a, b in zip(path, path[1:]):
        for q in range(5):
            p = a.lerp(b, q / 5)
            s.append((p.x, p.y, max(height(p.x + dx, p.y + dy) for dx in (-.2, 0, .2) for dy in (-.2, 0, .2)) + .07))
    s[0] = tuple(hole + Vector((0, 0, .06)))
    s[1] = (s[1][0], s[1][1], max(s[1][2], hole.z + .08))
    tube(s, .05, flat('string', PAPER, .8), root, 'string')
    return root


# ---------- studio
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.cycles.samples, s.cycles.use_denoising = SPP, True
    s.cycles.max_bounces = 8
    pr = bpy.context.preferences.addons['cycles'].preferences
    pr.compute_device_type = 'OPTIX'
    pr.get_devices()
    for d in pr.devices:
        d.use = d.type == 'OPTIX'
    s.cycles.device = 'GPU'
    s.render.resolution_percentage = PCT
    s.view_settings.view_transform = 'Khronos PBR Neutral'
    s.world = bpy.data.worlds.new('w')
    s.world.use_nodes = True
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND')
    bg.inputs[0].default_value, bg.inputs[1].default_value = (1, .98, .95, 1), .25
    return s


def backdrop(col, wall=45, turn=0):
    v, q, n = [], [], 24
    prof = [(-160, 0), (wall - 25, 0)] + [(wall - 25 + 25 * sin(a), 25 - 25 * cos(a)) for a in [pi / 2 * k / n for k in range(1, n + 1)]] + [(wall, 220)]
    for y, z in prof:
        v += [(-300, y, z), (300, y, z)]
    q = [(2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2) for k in range(len(prof) - 1)]
    o = obj('sweep', mesh('sweep', v, q), [flat('sweep', col, .8, spec=.2)])
    for p in o.data.polygons:
        p.use_smooth = True
    o.rotation_euler.z = radians(turn)


def aim(o, to):
    o.rotation_euler = (Vector(to) - o.location).to_track_quat('-Z', 'Y').to_euler()


def light(pos, to, size, power, col=(1, 1, 1)):
    l = bpy.data.lights.new('l', 'AREA')
    l.shape, l.size, l.size_y, l.energy, l.color = 'RECTANGLE', size[0], size[1], power * .56, col
    o = bpy.data.objects.new('l', l)
    bpy.context.collection.objects.link(o)
    o.location = pos
    aim(o, to)


def camera(pos, to, lens, w, h, stop=11):
    s = bpy.context.scene
    c = bpy.data.cameras.new('c')
    o = bpy.data.objects.new('c', c)
    bpy.context.collection.objects.link(o)
    o.location = pos
    aim(o, to)
    c.lens, c.clip_end = lens, 2000
    c.dof.use_dof, c.dof.focus_distance, c.dof.aperture_fstop = True, (Vector(to) - o.location).length, stop * .1  # lens units are for meters
    c.dof.use_dof = False
    s.camera, s.render.resolution_x, s.render.resolution_y = o, w, h


def render(path):
    s = bpy.context.scene
    s.render.image_settings.media_type = 'IMAGE'
    s.render.image_settings.file_format = 'PNG'
    s.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print('RENDERED', path)


BLACK = dict(shell='#1b1b1c', sides='#101011', wheel=RED, gg='#D9543A', sft=PAPER, tag='k')
CREAM = dict(shell='#DDD7C5', sides='#3a3936', wheel=RED, gg=RED, sft=INK, tag='c')

for what in WHAT.split(','):
    s = reset()
    if what == 'cutout':
        mouse(**BLACK)
        s.render.film_transparent = True
        light((-20, -14, 34), (0, 0, 0), (26, 18), 26000)
        light((22, 6, 22), (0, 0, 1), (8, 30), 9000)
        light((-24, 16, 10), (0, 0, 1), (6, 26), 9000)
        camera((-13.5, -21, 25), (.1, .1, 1.5), 85, 1120, 920)
        s.render.resolution_percentage = 100
        render(os.path.join(OBJ, 'cutout.png'))
        continue
    if what == 'mice':
        backdrop(RED, 60)
        place(mouse(**BLACK, cable='#1b1b1c'), -5.2, 0, 14)
        place(mouse(**CREAM, cable=RED), 6.2, 2.6, -16)
        light((-34, 8, 40), (0, 2, 0), (40, 26), 62000)
        light((40, 14, 26), (0, 0, 1), (10, 50), 22000)
        light((0, -50, 40), (0, 0, 1), (50, 14), 12000)
        camera((-15, -45, 33), (.6, 1.4, 1.2), 80, 1800, 1200)
    if what == 'box':
        backdrop(PAPER, 62)
        place(mouse_box('red'), -4.5, 4, -24)
        place(mouse(**BLACK, cable='#1b1b1c'), 13.5, -5.5, 24)
        light((-46, -20, 50), (0, 2, 8), (44, 34), 88000)
        light((46, -6, 34), (0, 0, 6), (12, 50), 26000)
        camera((10, -78, 32), (3.4, 0, 7.6), 82, 1600, 1400)
    if what == 'wear':
        backdrop(OCHRE, 70)
        place(shirt_box('blue'), 13, 14, -14)
        place(open_box('blue'), -9, -6, 12)
        light((-52, 6, 62), (0, 0, 4), (44, 34), 110000)
        light((52, -30, 44), (0, 0, 6), (20, 50), 40000)
        camera((3, -116, 86), (1.5, 2.5, 10), 74, 1800, 1500)
    if what == 'range':
        backdrop(PAPER, 70)
        place(shirt_box('red'), -35, 14, -8)
        place(shirt_box('blue'), -7, 16, -8)
        place(mouse_box('red'), 17, 10, -20)
        place(mouse_box('black'), 37, 4, -24)
        place(mouse(**CREAM, cable=RED, way=((-1.2, 12.5), (-5, 15.5), (-13, 15), (-26, 13), (-45, 20), (-90, 26))), 2, -14, 14)
        light((-60, -30, 66), (0, 4, 8), (50, 40), 130000)
        light((60, -16, 40), (0, 4, 8), (14, 60), 36000)
        camera((8, -190, 62), (0, 4, 14), 76, 1920, 1080)
    s.view_settings.exposure = {'mice': .1, 'box': .3, 'wear': .45, 'range': .25}[what]
    render(os.path.join(OUT, 'ggsoft-' + what + '.png'))
