# GUBBY'S LAYERS art style pictures: one scene of the game, built and rendered in five kinds of clay.
#   blender -b -P tools/styles.py -- [A B C D E] [draft]        pictures go to renders/
# z is up, everybody looks toward -y. Gubby is about 1.5 high.
import bpy, bmesh, sys, os, math, random, time
import numpy as np
from mathutils import Vector, Matrix, noise as mnoise

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, 'renders'); os.makedirs(OUT, exist_ok=True)
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []; DRAFT = 'draft' in ARGS

def go_easy():                      # somebody is using this computer: 10 threads at most, idle priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32'); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        k.SetPriorityClass(k.GetCurrentProcess(), 0x40)
        if n < 64: k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few))
    return few
THREADS = go_easy()
def lin(h): return tuple((c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4) for c in (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))) + (1,)

# layers: top to bottom. dent: thumb dents, bump: fine surface, rough, coat: glaze on top, sss
S = {
 'A': dict(file='A_kids_tv_plasticine', layers=['#6cc04a', '#f4b63a', '#e8604c', '#7a5bc4'], gub='#3fa7e0', belly='#bfe6f7', tiers=['#f27ba5', '#f7d046', '#58c58a'], giant='#ef8b3a', acc='#e23d4b', pale='#fff3dc', dark='#2a1420', stone='#d98a5c', back='#a9dcea', board='#fff0cf', tiles=['#6cc04a', '#e8604c', '#7a5bc4'], ink='#fff8ea', planets=['#f27ba5', '#f7d046', '#58c58a'],
           dirt=.14, num='#e23d4b', dent=.05, bump=.55, rough=.48, coat=0, sss=.12, prints=1, world=((.80, .92, 1), .75), key=((1, .95, .86), 1100, 4), fill=500, view='Standard'),
 'B': dict(file='B_gritty_claymation', layers=['#5d6136', '#6e4a30', '#5a3230', '#3b3440'], gub='#a89268', belly='#c9b78e', tiers=['#8a5a48', '#77784e', '#6b6670'], giant='#7d5650', acc='#7e2a20', pale='#cfc09c', dark='#070405', stone='#6b5a4c', back='#25221f', board='#40362e', tiles=['#5d6136', '#6b3329', '#4b4454'], ink='#cfc09c', planets=['#7e3a2c', '#8a7a50', '#5b6468'],
           dent=.085, bump=1.0, rough=.42, coat=0, sss=.04, prints=.5, cracks=1, world=((.34, .42, .54), .34), key=((1, .82, .60), 2300, 1.3), fill=190, view='AgX'),
 'C': dict(file='C_glazed_ceramic', layers=['#7fb5a0', '#1f4a8c', '#7a2f1a', '#e6dcc4'], gub='#e9e0cb', belly='#f6f0e0', tiers=['#7fb5a0', '#c9762f', '#2b5fa8'], giant='#2f7f7c', acc='#a32c20', pale='#f4ecd8', dark='#140a08', stone='#b0673f', back='#c9c5bd', board='#d9cfb8', tiles=['#7fb5a0', '#8f3219', '#1f4a8c'], ink='#f8f2e2', planets=['#1f4a8c', '#c9762f', '#7fb5a0'],
           num='#1f4a8c', dent=.018, bump=.06, rough=.13, coat=1, sss=.03, prints=0, glaze=1, world=((.95, .97, 1), .55), key=((1, .97, .92), 900, 3.5), fill=420, view='Standard'),
 'D': dict(file='D_sculptors_desk', layers=['#b9a68c', '#a8674a', '#8d8a86', '#6d4436'], gub='#c4714c', belly='#cf825c', tiers=['#b9a68c', '#9a9793', '#8a4e38'], giant='#b9a68c', acc='#8a4e38', pale='#ddd0b8', dark='#1d100b', stone='#a8674a', back='#54412f', board='#b9a68c', tiles=['#c4714c', '#c4714c', '#c4714c'], ink='#5a2c1c', planets=['#c4714c', '#8d8a86', '#ddd0b8'],
           dent=.05, bump=.8, rough=.66, coat=0, sss=.03, prints=1, desk=1, pressed=1, world=((.55, .68, .90), .16), key=((1, .76, .48), 1500, 1.0), fill=90, view='AgX'),
 'E': dict(file='E_cutaway_marbled', layers=['#1fae9c', '#f08a24', '#e0356f', '#4b2fa0'], gub='#ffd23e', belly='#fff2c0', tiers=['#e0356f', '#1fae9c', '#f08a24'], giant='#37b6e8', acc='#e0356f', pale='#fff4e0', dark='#160a24', stone='#f3e2c8', back='#1d1838', board='#2b2454', tiles=['#1fae9c', '#e0356f', '#4b2fa0'], ink='#fff4e0', planets=['#e0356f', '#1fae9c', '#f08a24'],
           dent=.02, bump=.12, rough=.27, coat=.35, sss=.08, prints=.15, marble=1, world=((.70, .75, 1), .35), key=((1, .95, .88), 1100, 3), fill=300, view='Standard'),
}
# the colors that swirl into each layer in E
SWIRL = [['#0d5f66', '#1fae9c', '#d9f5e4', '#8fd14f', '#12867f'], ['#a83a12', '#f08a24', '#ffe3a0', '#f5b82e', '#7a1f1f'], ['#7a1048', '#e0356f', '#ffd0d6', '#ff7a59', '#4a0f3f'], ['#1c1250', '#4b2fa0', '#c6b4ff', '#2f7fd6', '#140a36']]

# ------------------------------------------------------------ geometry: rough shapes, melted together, dented
_ico = {}
def ico(n):
    if n not in _ico: q = bmesh.new(); bmesh.ops.create_icosphere(q, subdivisions=n, radius=1); q.verts.index_update(); _ico[n] = (np.array([v.co[:] for v in q.verts]), np.array([[v.index for v in f.verts] for f in q.faces])); q.free()
    return _ico[n]
class Lump:
    def __init__(s): s.B = {0: [], 1: []}; s.b = bmesh.new(); s.cut = bmesh.new(); s.cutobs = []; s.paint = []; s.M = Matrix.Identity(4)
    def ball(s, p, r, cut=False, rot=(0, 0, 0), sub=3):
        r = (r, r, r) if not hasattr(r, '__len__') else r
        s.B[int(cut)].append((sub, np.array(s.M @ Matrix.Translation(p) @ Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X') @ Matrix.Diagonal((*r, 1))))); return s     # kept in a list: thousands of bmesh.ops calls take forever
    def tube(s, P, R):
        P = [Vector(p) for p in P]; R = [R] * len(P) if not hasattr(R, '__len__') else R
        for a, b, ra, rb in zip(P, P[1:], R, R[1:]):
            n = max(1, int((b - a).length / (min(ra, rb) * .4)))
            for i in range(n + 1): t = i / n; s.ball(a.lerp(b, t), ra + (rb - ra) * t, sub=2)
        return s
    def box(s, p, h, rot=(0, 0, 0), cut=False, bev=0):
        t = bmesh.new(); bmesh.ops.create_cube(t, size=2, matrix=Matrix.Diagonal((*h, 1)))
        if bev: bmesh.ops.bevel(t, geom=t.edges[:], offset=bev, segments=5, profile=.5, affect='EDGES')
        t.transform(s.M @ Matrix.Translation(p) @ Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X')); m = bpy.data.meshes.new('t'); t.to_mesh(m); t.free(); (s.cut if cut else s.b).from_mesh(m); bpy.data.meshes.remove(m); return s
    def cyl(s, p, r1, r2, h, cut=False):
        bmesh.ops.create_cone(s.cut if cut else s.b, cap_ends=True, segments=40, radius1=r1, radius2=r2, depth=h, matrix=s.M @ Matrix.Translation(p)); return s
    def done(s, name, col, voxel=.03, mat=None, dent=None, smooth=6, cen=None, swirl=None, grain=1.0, size=1):
        t0 = time.time()
        for k, b in ((0, s.b), (1, s.cut)):
            if s.B[k]:
                V, F, n = [], [], 0
                for sub, m in s.B[k]: v, f = ico(sub); V.append(v @ m[:3, :3].T + m[:3, 3]); F.append(f + n); n += len(v)
                m = bpy.data.meshes.new('t'); m.from_pydata(np.vstack(V).tolist(), [], np.vstack(F).tolist()); b.from_mesh(m); bpy.data.meshes.remove(m)
        def ob(b, n): m = bpy.data.meshes.new(n); b.to_mesh(m); b.free(); o = bpy.data.objects.new(n, m); bpy.context.scene.collection.objects.link(o); return o
        o = ob(s.b, name); cuts = list(s.cutobs)
        if len(s.cut.verts): cuts.append(ob(s.cut, name + '_cut')); q = cuts[-1].modifiers.new('r', 'REMESH'); q.mode = 'VOXEL'; q.voxel_size = voxel      # one closed shape, or overlapping cutters cut everything
        def rem(v): r = o.modifiers.new('r', 'REMESH'); r.mode = 'VOXEL'; r.voxel_size = v; r.use_smooth_shade = True
        rem(voxel)
        for c in cuts: q = o.modifiers.new('b', 'BOOLEAN'); q.operation = 'DIFFERENCE'; q.solver = 'EXACT'; q.object = c
        if cuts: rem(voxel)
        q = o.modifiers.new('s', 'SMOOTH'); q.factor = .5; q.iterations = smooth
        d = ST['dent'] if dent is None else dent
        for sc, k in ((.55, 1), (.17, .42)):
            t = bpy.data.textures.new('t', 'CLOUDS'); t.noise_scale = sc * size; t.noise_depth = 1; q = o.modifiers.new('d', 'DISPLACE'); q.texture = t; q.strength = d * k * size * 2; q.mid_level = .5; q.texture_coords = 'GLOBAL'
        me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); o.modifiers.clear(); o.data = me
        for c in cuts: bpy.data.objects.remove(c)
        a = me.attributes.new('Col', 'FLOAT_COLOR', 'POINT'); base = lin(col); inv = s.M.inverted(); P = [(Vector(p), r, lin(c)) for p, r, c in s.paint]; buf = []
        for v in me.vertices:
            c = base
            if P:
                w = inv @ v.co; w = w + mnoise.noise_vector(w * 5) * getattr(s, 'wob', .02)
                for p, r, k in P:
                    q = sum(((w[i] - p[i]) / r[i]) ** 2 for i in range(3)); so = getattr(s, 'soft', 0)
                    if so: t = max(0, min(1, (1 - math.sqrt(q)) * min(r) / so + .5)); c = tuple(x + (y - x) * t for x, y in zip(c, k))
                    elif q < 1: c = k
            buf.extend(c)
        a.data.foreach_set('color', buf); me.shade_smooth(); me.materials.clear(); me.materials.append(mat or clay(cen, swirl, grain)); 0 if len(me.vertices) else print('EMPTY', name, flush=True); return o

def text(body, p, size, col, cutter=False):         # stands up, faces -y
    c = bpy.data.curves.new('x', 'FONT'); c.body = body; c.size = size; c.extrude = .045 if not cutter else .07; c.offset = .012; c.align_x = 'CENTER'; c.align_y = 'CENTER'; o = bpy.data.objects.new('x', c); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update()
    m = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); m.transform(Matrix.Translation(p) @ Matrix.Rotation(math.pi / 2, 4, 'X')); l = Lump(); l.b.from_mesh(m)
    o = l.done('text', col, .013, dent=0 if cutter else min(.012, ST['dent']), smooth=3)
    return o

# ------------------------------------------------------------ the clay itself
def clay(cen=None, swirl=None, grain=1.0):
    m = bpy.data.materials.new('clay'); m.use_nodes = True; T = m.node_tree; N, L = T.nodes, T.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    co = N.new('ShaderNodeNewGeometry').outputs['Position']
    def val(v, s):
        if hasattr(v, 'links'): L.new(v, s)
        else: s.default_value = v
    def mth(op, a, b=0., c=0.): q = N.new('ShaderNodeMath'); q.operation = op; [val(v, q.inputs[i]) for i, v in enumerate((a, b, c))]; return q.outputs[0]
    def nz(sc, det=3, src=co): q = N.new('ShaderNodeTexNoise'); q.inputs['Scale'].default_value = sc; q.inputs['Detail'].default_value = det; L.new(src, q.inputs['Vector']); return q
    def ramp(f, stops, ease='LINEAR'):
        q = N.new('ShaderNodeValToRGB'); e = q.color_ramp.elements; q.color_ramp.interpolation = ease
        while len(e) < len(stops): e.new(.5)
        for i, (x, c) in enumerate(stops): e[i].position = x; e[i].color = c
        L.new(f, q.inputs[0]); return q.outputs[0]
    def mix(f, a, b, kind='MIX'): q = N.new('ShaderNodeMix'); q.data_type = 'RGBA'; q.blend_type = kind; val(f, q.inputs[0]); val(a, q.inputs[6]); val(b, q.inputs[7]); return q.outputs[2]
    at = N.new('ShaderNodeAttribute'); at.attribute_name = 'Col'; col = at.outputs['Color']; rough = ST['rough']
    g = lambda v: (v, v, v, 1)
    if swirl:                                       # folded, rolled and sliced: warped bands, or rings around a middle
        w = N.new('ShaderNodeVectorMath'); w.operation = 'MULTIPLY_ADD'; L.new(nz(.75, 2).outputs['Color'], w.inputs[0]); w.inputs[1].default_value = (1.5, 1.5, 1.5) if not cen else (.35,) * 3; L.new(co, w.inputs[2]); w = w.outputs[0]
        if cen: q = N.new('ShaderNodeVectorMath'); q.operation = 'DISTANCE'; L.new(w, q.inputs[0]); q.inputs[1].default_value = [c + .175 for c in cen]; f = mth('MULTIPLY', q.outputs['Value'], 3.2 / grain)
        else: x = N.new('ShaderNodeSeparateXYZ'); L.new(w, x.inputs[0]); f = mth('ADD', mth('MULTIPLY', x.outputs['Z'], 1.5), mth('MULTIPLY', x.outputs['X'], .22))
        k = len(swirl); f = mth('FRACT', f); sw = ramp(f, [(i / (2 * k), lin(swirl[i % k])) for i in range(2 * k)], 'CONSTANT')
        col = mix(mth('LESS_THAN', at.outputs['Fac'], .02), sw, col)       # the mouth stays dark
    col = mix(1., col, ramp(nz(1.6).outputs[0], [(.3, g(.80)), (.7, g(1.08))]), 'MULTIPLY')
    if not ST.get('glaze') and not swirl: col = mix(ST.get('dirt', .5), col, ramp(nz(9, 6).outputs[0], [(.35, g(.62)), (.6, g(1.1))]), 'MULTIPLY')
    ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .16; ao.samples = 8; col = mix(1., col, ramp(ao.outputs['AO'], [(.1, (.30, .22, .22, 1)), (.8, g(1))]), 'MULTIPLY')
    b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = ST['bump']; b.inputs['Distance'].default_value = .03; L.new(nz(8, 6).outputs[0], b.inputs['Height']); nrm = b.outputs[0]
    if ST['prints']:                                # fingerprints here and there
        vo = N.new('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = 2.4; L.new(co, vo.inputs['Vector']); se = N.new('ShaderNodeSeparateColor'); L.new(vo.outputs['Color'], se.inputs[0])
        wh = mth('SINE', mth('ADD', mth('MULTIPLY', vo.outputs['Distance'], 120.), mth('MULTIPLY', nz(2.6, 0).outputs[0], 95.))); some = mth('MULTIPLY', mth('GREATER_THAN', se.outputs[0], .5), mth('MAXIMUM', mth('SUBTRACT', .52, vo.outputs['Distance']), 0.))
        q = N.new('ShaderNodeBump'); q.inputs['Distance'].default_value = .010; L.new(mth('MULTIPLY', some, 1.7 * ST['prints']), q.inputs['Strength']); L.new(wh, q.inputs['Height']); L.new(nrm, q.inputs['Normal']); nrm = q.outputs[0]
    if ST.get('cracks'):                            # dried out in some places, still wet in others
        w = N.new('ShaderNodeVectorMath'); w.operation = 'MULTIPLY_ADD'; L.new(nz(3, 4).outputs['Color'], w.inputs[0]); w.inputs[1].default_value = (.35,) * 3; L.new(co, w.inputs[2])
        vo = N.new('ShaderNodeTexVoronoi'); vo.feature = 'DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value = 2.3; L.new(w.outputs[0], vo.inputs['Vector']); dry = ramp(nz(.9, 2).outputs[0], [(.42, g(0)), (.56, g(1))])
        cr = ramp(vo.outputs['Distance'], [(.0, g(1)), (.030, g(0))]); cr = mth('MULTIPLY', cr, dry); col = mix(cr, col, (.012, .008, .007, 1))
        q = N.new('ShaderNodeBump'); q.inputs['Strength'].default_value = 1; q.inputs['Distance'].default_value = .05; q.invert = True; L.new(cr, q.inputs['Height']); L.new(nrm, q.inputs['Normal']); nrm = q.outputs[0]
        rough = mth('ADD', mth('MULTIPLY', dry, .50), mth('MULTIPLY', nz(6).outputs[0], .42))
    if ST.get('glaze'):                             # thin on the edges, so the clay shows through, and a fine crackle
        ge = N.new('ShaderNodeNewGeometry'); col = mix(ramp(ge.outputs['Pointiness'], [(.515, g(0)), (.56, g(.75))]), col, lin('#a4603a'))
        vo = N.new('ShaderNodeTexVoronoi'); vo.feature = 'DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value = 5.5; L.new(co, vo.inputs['Vector']); cr = ramp(vo.outputs['Distance'], [(0, g(.45)), (.014, g(0))]); col = mix(cr, col, (.10, .05, .03, 1))
        col = mix(.45, col, ramp(nz(2.2, 5).outputs[0], [(.35, g(.55)), (.65, g(1.25))]), 'MULTIPLY')
    L.new(col, p.inputs['Base Color']); val(rough, p.inputs['Roughness']); L.new(nrm, p.inputs['Normal'])
    p.inputs['Coat Weight'].default_value = ST['coat']; p.inputs['Coat Roughness'].default_value = .05; p.inputs['Subsurface Weight'].default_value = ST['sss']; p.inputs['Subsurface Radius'].default_value = (1, .5, .3); p.inputs['Subsurface Scale'].default_value = .12
    return m
def plain(col, rough=.5, metal=0, emit=0, wood=False):
    m = bpy.data.materials.new('p'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); p.inputs['Base Color'].default_value = lin(col); p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal
    if emit: p.inputs['Emission Color'].default_value = lin(col); p.inputs['Emission Strength'].default_value = emit
    if wood:
        g = N.new('ShaderNodeNewGeometry'); q = N.new('ShaderNodeVectorMath'); q.operation = 'MULTIPLY'; q.inputs[1].default_value = (.35, 5, 5); L.new(g.outputs['Position'], q.inputs[0]); z = N.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value = .9; z.inputs['Detail'].default_value = 8; z.inputs['Distortion'].default_value = .6; L.new(q.outputs[0], z.inputs['Vector'])
        r = N.new('ShaderNodeValToRGB'); e = r.color_ramp.elements; e[0].position = .3; e[0].color = lin('#3a2114'); e[1].position = .68; e[1].color = lin(col); L.new(z.outputs[0], r.inputs[0]); L.new(r.outputs[0], p.inputs['Base Color']); b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = .3; b.inputs['Distance'].default_value = .03; L.new(z.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    return m

# ------------------------------------------------------------ Gubby
def gubby(p, s, col, yaw=0, hands=None, nub=True, mouth=1, look=(0, 0), belly=None, up=0, teeth=True, name='gubby'):
    l = Lump(); M = l.M = Matrix.Translation(p) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Scale(s, 4)
    l.ball((0, 0, .66), (.47, .42, .56)); l.ball((0, 0, .42), (.58, .50, .40))
    for q in (-1, 1): l.ball((q * .25, -.16, .09), (.19, .27, .11))
    if nub: l.tube([(0, 0, 1.15), (.02, .01, 1.30), (.09, 0, 1.42)], [.09, .055, .05]); l.ball((.11, 0, 1.46), .095)
    H = hands or [(-.70, -.22, .36), (.70, -.22, .36)]
    for q, h in zip((-1, 1), H):
        h = Vector(h); a = Vector((q * .40, -.05, .74)); e = (a + h) / 2 + Vector((q * .09, .03, .02)); l.tube([a, e, h], [.12, .10, .10]); l.ball(h, (.135, .135, .125)); t = Vector((-q * .10, -.09, .06)); l.tube([h, h + t], [.06, .05])
    mz = .60; mw, mh = .30 * (1 if mouth <= 1 else 1.22), (.075 if mouth <= 1 else .20); l.ball((0, -.50, mz), (mw, .26, mh), cut=True)
    B = belly or col
    l.paint = [((0, -.45, .30), (.33, .30, .22), B), ((0, -.50, mz), (mw + .010, .30, mh + .010), ST['dark'])]
    o = l.done(name, col, .019 * s, size=max(.35, min(s, 1)), smooth=4, cen=(p[0], p[1], p[2] + .5 * s) if ST.get('marble') and name == 'giant' else None, swirl=['#0f4f8a', '#37b6e8', '#d8f4ff', '#1fae9c', '#1a2f78'] if ST.get('marble') and name == 'giant' else None, grain=s)
    t = Lump(); t.M = M; t.ball((0, -.36, mz - mh * .75), (mw * .62, .13, mh * .42)); t.done('tongue', ST['acc'], .014 * s, dent=.004, size=.3)
    if teeth:
        t = Lump(); t.M = M; X = (-.13, .10) if mouth <= 1 else (-.26, -.13, .02, .15, .27)
        for i, x in enumerate(X): y = -math.sqrt(max(.02, 1 - (x / .56) ** 2)) * .45; t.box((x, y + .02, mz - mh * (.75 - abs(x) * .9)), (.036, .025, .04 if mouth <= 1 else .055 + .015 * (i % 2)), (0, .1 * (i % 3 - 1), 0), bev=.012)
        t.done('teeth', ST['pale'], .010 * s, dent=.003, size=.3, smooth=3)
    for q in (-1, 1):
        r = .115 if q < 0 else .102; c = Vector((q * .175, -.345, .90)); e = Lump(); e.M = M; e.ball(c, r); e.done('eye', ST['pale'], .012 * s, dent=.003, size=.3)
        d = Vector((look[0], -1, look[1])).normalized(); u = Lump(); u.M = M; u.ball(c + d * r * .80, (r * .50,) * 3); u.done('pupil', '#0c090c', .008 * s, mat=plain('#0c090c', .12), dent=0, size=.3)
        if ST.get('cracks') or up: b = Lump(); b.M = M; b.tube([c + Vector((-r * 1.1, -.03, r * .62)), c + Vector((0, -.06, r * 1.02)), c + Vector((r * 1.1, -.03, r * .62))], .034); b.done('lid', col, .012 * s, dent=.004, size=.3)
    return M

def pot(p, s, col):
    l = Lump(); l.M = Matrix.Translation(p) @ Matrix.Scale(s, 4); l.ball((0, 0, .34), (.32, .32, .30)); l.cyl((0, 0, .06), .19, .24, .12); l.cyl((0, 0, .68), .15, .22, .2); l.cyl((0, 0, .75), .13, .16, .5, cut=True); l.paint = [((0, 0, .72), (.17, .17, .30), ST['dark'])] if 0 else []; l.done('pot', col, .02 * s, size=.4, smooth=4)
def planet(p, r, col, sw, ring=False):
    E = ST.get('marble'); l = Lump(); l.ball(p, r, sub=4)
    if E: l.box((p[0] - r * .2, p[1] - r * 1.05, p[2] + r * .1), (r * 2, r, r * 2), cut=True, rot=(0, 0, .25))       # sliced open
    else:
        for i in range(6): d = Vector((random.uniform(-1, 1), -random.uniform(.5, 1), random.uniform(-1, 1))).normalized(); l.ball(Vector(p) + d * r * 1.06, r * random.uniform(.13, .26), cut=True)
    l.done('planet', col, r * .035, size=.6, cen=p if E else None, swirl=sw if E else None, grain=r * 1.7)
    if ring:
        q = Lump(); q.M = Matrix.Translation(p) @ Matrix.Rotation(.42, 4, 'X') @ Matrix.Rotation(.3, 4, 'Y'); q.tube([(math.cos(a / 28 * math.tau) * r * 1.6, math.sin(a / 28 * math.tau) * r * 1.6, 0) for a in range(29)], r * .13); q.done('ring', ST['pale'], r * .05, size=.4)
    string((p[0], p[1], p[2] + r * .9), (p[0], p[1], 8))
def string(a, b, r=.014):
    a, b = Vector(a), Vector(b); m = bpy.data.meshes.new('s'); q = bmesh.new(); d = b - a; bmesh.ops.create_cone(q, cap_ends=True, segments=10, radius1=r, radius2=r, depth=d.length, matrix=Matrix.Translation((a + b) / 2) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4()); q.to_mesh(m); q.free(); o = bpy.data.objects.new('s', m); m.materials.append(plain('#b8b0a0' if ST['view'] == 'Standard' else '#6a6052', .6)); bpy.context.scene.collection.objects.link(o)
def tile(p, h, col, word, size, off=0, ink=None):
    l = Lump(); l.box(p, h, bev=.09); front = p[1] - h[1]
    if ST.get('pressed'): l.cutobs.append(text(word, (p[0] + off, front - .0, p[2]), size, ST['ink'], True)); l.done('tile', col, .017, dent=.018, smooth=2)
    else: l.done('tile', col, .024, dent=min(.03, ST['dent']), smooth=5); text(word, (p[0] + off, front - .025, p[2]), size, ink or ST['ink'])

# ------------------------------------------------------------ the scene
Z = [0, -.85, -1.72, -3.05, -4.7]; X0, X1, Y = -4.1, 1.6, 1.5
def build():
    random.seed(4); E = ST.get('marble'); L = ST['layers']
    for i in range(4):
        l = Lump(); g = (.0, .05, -.03, .07)[i]; l.box(((X0 + X1) / 2, 0, (Z[i] + Z[i + 1]) / 2), ((X1 - X0) / 2 + g, Y + (0 if E else g), (Z[i] - Z[i + 1]) / 2 + .02), bev=.10 if not E else .04)
        if i == 1: l.ball((.55, -1.5, -1.27), (.50, .75, .40), cut=True)
        if i == 2: l.box((-1.95, -1.35, -2.38), (1.55, 1.35, .50), cut=True, bev=.28)
        if i == 3: l.box((.05, -1.35, -3.88), (1.18, 1.35, .72), cut=True, bev=.34)
        if ST.get('glaze') and i < 3:                               # the glaze ran down over the layer below
            x = X0 + .15
            while x < X1 - .1:
                q = random.uniform(.10, .55); hole = (i == 0 and abs(x - .55) < .62) or (i == 1 and x < -.3) or (i == 2 and abs(x - .05) < 1.3)
                if not hole or q < .2: r = random.uniform(.07, .12); l.tube([(x, -Y - .02, Z[i + 1] + .12), (x, -Y - .05, Z[i + 1] - q)], [r, r * 1.15])
                x += random.uniform(.2, .42)
        l.done('layer', L[i], .034, swirl=SWIRL[i] if E else None, smooth=5)
    # nuggets pressed into the cut face
    for i, (x, z, r) in enumerate(((-3.3, -1.25, .15), (-2.1, -1.35, .11), (-1.0, -1.2, .16), (1.25, -2.3, .17), (.45, -2.55, .12), (-3.6, -3.7, .19), (-2.6, -4.2, .14), (-1.75, -3.5, .16), (-3.0, -.45, .10), (-.6, -.42, .12))):
        c = [ST['pale'], *ST['tiers']][i % 4]; l = Lump(); l.ball((x, -Y - .02, z), (r * 1.15, .09 if E else r * .7, r), rot=(0, i, 0)); l.done('nugget', c, .014, size=.4, cen=(x, -Y, z) if E else None, swirl=['#fff4e0', SWIRL[i % 4][1], SWIRL[(i + 1) % 4][0]] if E else None, grain=.5)
    # the uncut stubble and the crumbs
    def stub(n, x0, x1, name):
        l = Lump()
        for _ in range(n):
            x, y = random.uniform(x0, x1), random.uniform(-1.38, 1.38); h = random.uniform(.14, .27)
            if x < .45 and y < .05: continue
            for k in range(3): a = random.uniform(0, 6.28); l.tube([(x, y, -.02), (x + math.cos(a) * .05, y + math.sin(a) * .05, h * .6), (x + math.cos(a) * .12, y + math.sin(a) * .12, h)], [.050, .040, .022])
        l.done(name, L[0], .022, dent=.01, smooth=2, size=.4)
    stub(130 if not DRAFT else 70, .30, 1.48, 'stubble');
    l = Lump()
    for _ in range(46): l.ball((random.uniform(-3.8, .2), random.uniform(-1.35, 1.3), .02), random.uniform(.02, .055), sub=2)
    l.done('crumbs', L[0], .014, dent=.008, smooth=2, size=.3)
    # the player, scraping, with a bucket
    g, k = Vector((-1.0, -.62, -.01)), 1.12; hand = Vector((.80, -.40, .74)); M = gubby(g, k, ST['gub'], 6, [(-.76, -.20, .62), hand], belly=ST['belly'], look=(.35, -.22), name='player')
    a, b = Vector((.60, -.24, 1.22)), Vector((1.20, -.72, .08)); hd = hand - a; t = hd.dot(b - a) / (b - a).length_squared; sh = hand - (a + (b - a) * t); a += sh; b += sh; b.z = .06; W = plain('#9a6236', .5, wood=True) if ST.get('desk') else None
    l = Lump(); l.M = M; l.tube([a, b], .042); l.done('pole', '#a8703e' if not ST.get('glaze') else ST['stone'], .014, mat=W, dent=.006, size=.4)
    l = Lump(); l.M = M; l.box((b.x + .02, b.y, .10), (.035, .26, .12), (0, -.35, .1), bev=.02); l.done('blade', '#8f9499', .014, mat=plain('#9ba0a5', .32, 1), dent=.006, size=.4)
    c = M @ Vector((b.x + .13, b.y, .03)); l = Lump()                 # the curl of clay it pushes
    for i in range(30): f = i / 29; an = f * 7.5; rr = .15 * (1 - f * .72); l.ball((c.x + .06 + math.cos(an + 2.4) * rr, c.y - .02, .15 + math.sin(an + 2.4) * rr), (.032, .26, .032), sub=2)
    l.done('curl', L[0], .018, dent=.012, size=.4, smooth=2)
    q = Vector((-.76, -.20, 0)); l = Lump(); l.M = M; l.cyl(q + Vector((0, 0, .17)), .17, .23, .32); l.cyl(q + Vector((0, 0, .25)), .15, .20, .32, cut=True); l.done('bucket', ST['acc'], .014, size=.4, smooth=3)
    l = Lump(); l.M = M; l.tube([q + Vector((math.cos(i / 12 * math.pi) * .215, 0, .30 + math.sin(i / 12 * math.pi) * .32)) for i in range(13)], .020); l.done('handle', '#8f9499', .010, mat=plain('#9ba0a5', .32, 1), dent=0, size=.3)
    l = Lump(); l.M = M
    for _ in range(40): an, rr = random.uniform(0, 6.28), random.uniform(0, .15); l.ball(q + Vector((math.cos(an) * rr, math.sin(an) * rr, .27 + random.uniform(0, .10) - rr * .3)), random.uniform(.04, .07), sub=2)
    l.done('haul', L[0], .015, dent=.01, smooth=2, size=.3)
    # the tiers: each one makes the next smaller one
    for (x, y, s, yaw), c in zip(((-3.45, .15, .80, 14), (-2.80, -.55, .52, 10), (-3.42, -.98, .34, 18)), ST['tiers']): gubby((x, y, -.01), s, c, yaw, look=(.4, .1))
    # layer 2: a small one tunnels
    gubby((.55, -1.33, -1.63), .47, ST['tiers'][1], -8, look=(-.3, -.2), nub=False)
    # layer 3: the kiln and the pots
    kx, ky, kz = -2.55, -.95, -2.84; l = Lump(); l.ball((kx, ky, kz + .30), (.60, .50, .50)); l.cyl((kx, ky, kz + .14), .62, .62, .28); l.cyl((kx + .1, ky, kz + .80), .13, .11, .22); l.box((kx, ky - .5, kz + .20), (.23, .5, .17), cut=True); l.ball((kx, ky - .3, kz + .36), (.23, .55, .16), cut=True); l.done('kiln', ST['stone'], .022, size=.5, smooth=3)
    l = Lump()                                                       # arch bricks
    for i in range(9): an = math.pi * i / 8; l.box((kx + math.cos(an) * .31, ky - .47, kz + .25 + math.sin(an) * .27), (.065, .07, .045), (0, -an, 0), bev=.012)
    l.done('bricks', ST['pale'] if not ST.get('cracks') else '#7b6a58', .014, dent=.012, size=.4, smooth=3)
    l = Lump()
    for i in range(12): l.ball((kx + random.uniform(-.17, .17), ky - random.uniform(.05, .3), kz + .10 + random.uniform(0, .09)), random.uniform(.05, .09), sub=2)
    l.done('fire', '#ff7a1e', .016, mat=plain('#ff5a10', .6, 0, 9) if ST['view'] == 'Standard' else plain('#ff6a00', .8, 0, 2.2), dent=0)
    q = bpy.data.lights.new('fire', 'POINT'); q.color = (1, .42, .12); q.energy = 34 if ST['view'] == 'AgX' else 26; q.shadow_soft_size = .12; o = bpy.data.objects.new('fire', q); o.location = (kx, ky - .60, kz + .30); bpy.context.scene.collection.objects.link(o)
    for x, y, s, c in ((-1.62, -.95, .85, ST['tiers'][0]), (-1.12, -1.10, .62, ST['gub']), (-.76, -.85, .78, ST['acc'])): pot((x, y, kz - .02), s, c)
    # layer 4: the one that eats everything
    gubby((.05, -.92, -4.60), 1.14, ST['giant'], 0, mouth=2, nub=False, look=(-.15, .5), up=1, name='giant')
    # sky
    planet((2.55, .1, 2.15), .66, ST['planets'][0], SWIRL[2]); planet((3.95, .3, 2.55), .36, ST['planets'][1], SWIRL[1], True); planet((4.75, 0, 1.55), .27, ST['planets'][2], SWIRL[0])
    # what the numbers and buttons look like
    tile((-3.15, .5, 2.75), (1.55, .12, .46), ST['board'], '4.20e69', .62, ink=ST.get('num'))
    for x in (-4.3, -2.0): string((x, .5, 3.1), (x, .5, 8))
    l = Lump(); l.box((3.75, -.35, -2.05), (1.45, .13, 2.68), bev=.08); l.done('board', ST['board'] if not E else '#2b2454', .034, dent=min(.04, ST['dent']))
    for i, w in enumerate(('DIG', 'FIRE', 'EAT')):
        z = -.42 - 1.62 * i; tile((3.75, -.57, z), (1.24, .13, .66), ST['tiles'][i], w, .60, .42)
        if i == 0: gubby((2.98, -.86, z - .45), .56, ST['gub'], 12, belly=ST['belly'], look=(.3, 0))
        if i == 1: pot((2.98, -.92, z - .40), .95, ST['tiers'][1])
        if i == 2: gubby((2.98, -.86, z - .42), .60, ST['giant'], 12, mouth=2, nub=False, look=(.3, .2))
    tile((-5.15, -1.7, -4.27), (.42, .12, .46), ST['acc'], KEY, .72)     # which style this is
    # floor and backdrop
    q = bmesh.new(); P = [(-9, -4.72)] + [(6 + math.sin(a / 10 * math.pi / 2) * 4, -.72 - math.cos(a / 10 * math.pi / 2) * 4) for a in range(11)] + [(10, 14)]
    if ST.get('desk'): P = [(-9, -4.72), (4.5, -4.72)]
    R = [[q.verts.new((x, y, z)) for x in (-24, 24)] for y, z in P]
    for u, v in zip(R, R[1:]): q.faces.new((u[0], u[1], v[1], v[0]))
    m = bpy.data.meshes.new('floor'); q.to_mesh(m); q.free(); m.shade_smooth(); m.materials.append(plain('#8a5a34', .42, wood=True) if ST.get('desk') else plain(ST['back'], .9)); bpy.context.scene.collection.objects.link(bpy.data.objects.new('floor', m))
    if ST.get('desk'):
        m = bpy.data.meshes.new('wall'); m.from_pydata([(-30, 9, -20), (30, 9, -20), (30, 9, 20), (-30, 9, 20)], [], [(0, 1, 2, 3)]); m.materials.append(plain(ST['back'], .9)); bpy.context.scene.collection.objects.link(bpy.data.objects.new('wall', m))
        wood, steel = plain('#b57a45', .4, wood=True), plain('#b4b6b8', .25, 1); f = -4.72
        l = Lump(); l.tube([(-3.9, -2.75, f + .10), (-2.9, -2.65, f + .11), (-2.1, -2.57, f + .10)], [.075, .10, .07]); l.done('tool', '#b57a45', .02, mat=wood, dent=.004)
        l = Lump(); l.tube([(-2.15, -2.57, f + .10), (-1.85, -2.54, f + .10)], .05); l.tube([(-1.5 + math.cos(a / 24 * math.tau) * .36, -2.5 + math.sin(a / 24 * math.tau) * .22, f + .09) for a in range(25)], .024); l.done('loop', '#b4b6b8', .011, mat=steel, dent=0, smooth=3)
        l = Lump(); l.tube([(-.5, -2.45, f + .07), (.6, -2.75, f + .08), (1.3, -2.95, f + .06)], [.085, .075, .05]); l.box((1.6, -3.03, f + .05), (.34, .09, .022), (0, 0, -.26), bev=.01); l.done('knife', '#b57a45', .018, mat=wood, dent=.004)
        l = Lump(); l.ball((2.35, -2.3, f + .30), (.36, .34, .31)); l.ball((1.85, -2.1, f + .13), .14); l.done('spare', ST['gub'], .02)

def studio():
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; s.render.threads_mode = 'FIXED'; s.render.threads = THREADS
    p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'CUDA'; p.get_devices()     # not OPTIX: Blender says this driver is too old for it
    for d in p.devices: d.use = d.type == p.compute_device_type
    if any(d.use for d in p.devices): c.device = 'GPU'
    print('RENDERS ON', p.compute_device_type, c.device, flush=True)
    c.samples = 48 if DRAFT else 96; c.use_denoising = True; c.max_bounces = 6; s.view_settings.view_transform = ST['view']
    if ST['view'] == 'AgX': s.view_settings.look = 'AgX - Medium High Contrast'
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; b = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); b.inputs[0].default_value = (*ST['world'][0], 1); b.inputs[1].default_value = ST['world'][1]
    def area(p, at, col, e, size): l = bpy.data.lights.new('a', 'AREA'); l.color = col; l.energy = e; l.size = size; o = bpy.data.objects.new('a', l); o.location = p; o.rotation_euler = (Vector(at) - Vector(p)).to_track_quat('-Z', 'Y').to_euler(); s.collection.objects.link(o)
    area((-6.5, -7.5, 6.5), (-.5, 0, -1.5), *ST['key']); area((8, -8, 1), (0, 0, -2), (.75, .86, 1), ST['fill'], 6); area((3, 5, 6.5), (-.5, 0, 0), (1, .9, .8), ST['key'][1] * .45, 2)
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); at = Vector((-.12, 0, -1.10)); yaw, pit = math.radians(9), math.radians(13); d = Vector((math.sin(yaw) * math.cos(pit), -math.cos(yaw) * math.cos(pit), math.sin(pit))); cam.location = at + d * 26; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = 36 / 13.3 * 26; cam.data.clip_end = 200; s.collection.objects.link(cam); s.camera = cam
    cam.data.dof.use_dof = True; cam.data.dof.focus_distance = 24.9; cam.data.dof.aperture_fstop = .11 if not ST.get('desk') else .07
    r = s.render; r.resolution_x, r.resolution_y, r.resolution_percentage = 1800, 1240, 50 if DRAFT else 100
    if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
    r.image_settings.file_format = 'PNG'

for KEY in ([k for k in S if k in ARGS] or list(S)) if __name__ == '__main__' else ():      # assets.py borrows the clay from here
    ST = S[KEY]; studio(); build(); bpy.context.scene.render.filepath = os.path.join(OUT, ('draft_' if DRAFT else '') + ST['file'] + '.png'); bpy.ops.render.render(write_still=True); print('SAVED', ST['file'], flush=True)
