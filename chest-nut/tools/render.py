# Renders all of Chest Nut's art the way 1997 did it: 3D models, one light, crushed onto a small palette.
#   blender -b -P tools/render.py -- [items] [loot] [chests] [ui] [frame] [hero] [props] [tiles] [floor]      (no words = everything)
# Writes art/<name>.png (8-bit, palette from tools/palette.txt) and review sheets in obj/.
# Everything is modelled in the picture plane: x right, y up, z toward the viewer.
import bpy, sys, os, re, math, random, zlib, struct
import numpy as np
from mathutils import Vector, Matrix, Quaternion

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART, OBJ = os.path.join(ROOT, 'art'), os.path.join(ROOT, 'obj')
sys.path.insert(0, os.path.join(ROOT, 'tools')); sys.dont_write_bytecode = True; import skull as skulls
IN_CELL = False                      # true while drawing something at half size
os.makedirs(ART, exist_ok=True); os.makedirs(OBJ, exist_ok=True)
def go_easy():                       # somebody is using this computer: half of the processor, 10 threads at most, and at the lowest priority
    n = os.cpu_count() or 4; few = min(10, max(1, n // 2))
    if os.name == 'nt':
        import ctypes; from ctypes import wintypes; k = ctypes.WinDLL('kernel32', use_last_error=True); k.GetCurrentProcess.restype = wintypes.HANDLE
        k.SetPriorityClass.argtypes = (wintypes.HANDLE, wintypes.DWORD); k.SetProcessAffinityMask.argtypes = (wintypes.HANDLE, ctypes.c_size_t)
        ok = k.SetPriorityClass(k.GetCurrentProcess(), 0x40), n < 64 and k.SetProcessAffinityMask(k.GetCurrentProcess(), ((1 << few) - 1) << (n - few)); print('EASY', few, 'of', n, 'threads', ok)
    return few
THREADS = go_easy()
WANT = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
PX, SS = 32, 3                       # pixels per unit in the finished art, supersampling
rng = random.Random(7)

# ------------------------------------------------------------------ palette and png
HEX = re.findall(r'#[0-9a-f]{6}', open(os.path.join(ROOT, 'tools', 'palette.txt')).read())
PAL = np.array([[int(h[i:i + 2], 16) for i in (1, 3, 5)] for h in HEX], float) / 255

def lab(c):
    c = np.clip(c, 0, 1)
    l = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    m = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]]) / np.array([[0.9505], [1], [1.089]])
    x = l @ m.T
    f = np.where(x > 0.008856, np.cbrt(np.maximum(x, 1e-9)), 7.787 * x + 16 / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)
PLAB = lab(PAL)
B2 = np.array([[0, 2], [3, 1]])
BAYER = B2
for _ in range(2): BAYER = np.block([[4 * BAYER + B2[i, j] for j in (0, 1)] for i in (0, 1)])
BAYER = (BAYER + 0.5) / 64 - 0.5

def quantize(rgb, strength):
    h, w = rgb.shape[:2]
    d = np.tile(BAYER, (h // 8 + 1, w // 8 + 1))[:h, :w, None] * strength
    L = lab(rgb + d).reshape(-1, 3)
    out = np.empty(len(L), np.uint8)
    for i in range(0, len(L), 20000):
        out[i:i + 20000] = (((L[i:i + 20000, None] - PLAB[None]) ** 2) * [1.0, 0.8, 0.8]).sum(-1).argmin(1)
    return out.reshape(h, w)

def save(name, idx, alpha=None):
    idx = idx.copy(); n = len(PAL)
    if alpha is not None: idx[~alpha] = n
    h, w = idx.shape
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    plte = b''.join(bytes(int(round(v * 255)) for v in c) for c in PAL) + (b'\0\0\0' if alpha is not None else b'')
    raw = b''.join(b'\0' + r.tobytes() for r in idx)
    data = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0)) + chunk(b'PLTE', plte)
    if alpha is not None: data += chunk(b'tRNS', b'\xff' * n + b'\0')
    open(os.path.join(ART, name + '.png'), 'wb').write(data + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

# ------------------------------------------------------------------ noise
def fbm(n, beta=2.0, seed=0, low=1):        # tiling noise, 0 to 1
    r = np.random.default_rng(seed)
    f = np.hypot(np.fft.fftfreq(n)[:, None] * n, np.fft.fftfreq(n)[None] * n)
    s = np.fft.fft2(r.standard_normal((n, n))) * np.where(f < low, 0, 1 / np.maximum(f, 1) ** (beta / 2))
    v = np.real(np.fft.ifft2(s)); v = (v - v.mean()) / v.std()
    return np.clip(v * 0.18 + 0.5, 0, 1)
NOISE = [fbm(512, 2.4, i, 2) - 0.5 for i in range(4)]
def noise(x, y, scale=1.0, k=0):            # sampled at any points
    u, v = (x * scale * 64) % 512, (y * scale * 64) % 512
    a, b = np.floor(u).astype(int) % 512, np.floor(v).astype(int) % 512
    fu, fv = u - np.floor(u), v - np.floor(v)
    N = NOISE[k]
    return (N[b, a] * (1 - fu) + N[b, (a + 1) % 512] * fu) * (1 - fv) + (N[(b + 1) % 512, a] * (1 - fu) + N[(b + 1) % 512, (a + 1) % 512] * fu) * fv

# ------------------------------------------------------------------ materials
def lin(h): return [(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4) for c in (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))] + [1]
# color, darker color, metal, rough, texture scale, bump, glow
SPEC = {
    'stone': ('#99908a', '#4a4442', 0, .85, 3, .5, 0), 'darkstone': ('#6a6466', '#2a2628', 0, .8, 3, .5, 0), 'mossy': ('#8a8c78', '#3e4a38', 0, .9, 3, .5, 0),
    'iron': ('#8d9098', '#3a3838', .8, .42, 4, .35, 0), 'steel': ('#d5dae2', '#7d838f', .9, .26, 3, .1, 0), 'gold': ('#ffd070', '#a06a20', .9, .3, 3, .15, 0),
    'bronze': ('#d09050', '#5a3418', .85, .38, 4, .35, 0), 'copper': ('#6fae98', '#7a4a2a', .6, .5, 3, .3, 0), 'rust': ('#a86038', '#4a2818', .4, .75, 4, .5, 0),
    'wood': ('#9a6638', '#4a2c16', 0, .7, 2, .35, 0), 'darkwood': ('#6a4830', '#2c1a10', 0, .7, 2, .4, 0), 'ashwood': ('#8a7a74', '#3a3030', 0, .75, 2, .4, 0),
    'greenwood': ('#6a8048', '#26341c', 0, .75, 2, .4, 0), 'bluewood': ('#4a7890', '#16303c', 0, .7, 2, .4, 0), 'goldwood': ('#e8c050', '#8a5a18', .6, .35, 2, .2, 0),
    'bone': ('#e8dcb8', '#8a7450', 0, .5, 4, .3, 0), 'oldbone': ('#c2b594', '#66543e', 0, .6, 4, .35, 0), 'bloodbone': ('#b01c24', '#40060c', 0, .22, 4, .3, .04),
    'leather': ('#8a5a38', '#38200f', 0, .6, 5, .4, 0), 'cloth': ('#4a5048', '#181a1a', 0, .95, 4, .3, 0), 'redcloth': ('#8a2028', '#300c10', 0, .9, 4, .3, 0),
    'flesh': ('#c83038', '#6a1018', 0, .3, 4, .3, 0), 'fat': ('#ecd0b8', '#c08070', 0, .4, 4, .2, 0), 'bread': ('#d89850', '#7a4018', 0, .75, 4, .4, 0),
    'paper': ('#dcc094', '#8a6640', 0, .9, 3, .2, 0), 'ink': ('#1a1418', '#0c0a0c', 0, .4, 3, 0, 0), 'black': ('#0c0a0c', '#050405', 0, .9, 3, 0, 0),
    'straw': ('#e8c468', '#8a6424', 0, .8, 5, .2, 0), 'mushroom': ('#d02830', '#6a1018', 0, .35, 4, .1, 0), 'white': ('#f0ece0', '#a8a090', 0, .5, 4, .1, 0),
    'fish': ('#a8c0cc', '#40586a', .4, .25, 6, .3, 0), 'foam': ('#f8f0dc', '#c8b890', 0, .7, 5, .2, 0), 'feather': ('#e0e0e4', '#80848e', 0, .7, 8, .3, 0),
    'glass': ('#7a9098', '#2c3a42', .1, .08, 2, 0, 0), 'red': ('#b81828', '#480410', 0, .08, 3, 0, .09), 'green': ('#40a020', '#0c3a08', 0, .08, 3, 0, .09),
    'blue': ('#3070c8', '#0c1848', 0, .08, 3, 0, .09), 'yellow': ('#d09828', '#6a3808', 0, .08, 3, 0, .09), 'purple': ('#8840a0', '#280c40', 0, .08, 3, 0, .09),
    'ice': ('#b8e0f0', '#3a70a0', 0, .12, 2, .1, .1), 'emerald': ('#38b048', '#083a14', .2, .12, 2, 0, .05), 'ruby': ('#d02038', '#480410', .2, .12, 2, 0, .05),
    'eye': ('#ff3018', '#ff3018', 0, .5, 1, 0, 6), 'flame': ('#ff7a18', '#d03008', 0, .6, 2, 0, 1.4), 'flame2': ('#ffd050', '#ff9a20', 0, .6, 2, 0, 2), 'bolt': ('#b8f0f0', '#60b0d8', 0, .3, 2, 0, 1),
    'dragon': ('#b83428', '#481010', 0, .4, 8, .7, 0), 'staryellow': ('#ffd860', '#d09020', .3, .3, 2, .1, .3), 'chain': ('#9aa0a8', '#2a2a2e', .8, .35, 4, .2, 0),
    'jewel0': ('#30060e', '#30060e', 0, .25, 1, 0, .02), 'jewel1': ('#780c1e', '#780c1e', 0, .25, 1, 0, .05), 'jewel2': ('#c01430', '#c01430', 0, .25, 1, 0, .1), 'jewel3': ('#ff5068', '#ff5068', 0, .25, 1, 0, .2),
    'pearl0': ('#5b6073', '#5b6073', 0, .25, 1, 0, .04), 'pearl1': ('#98a0b0', '#98a0b0', 0, .25, 1, 0, .08), 'pearl2': ('#ced4da', '#ced4da', 0, .25, 1, 0, .14), 'pearl3': ('#ffffff', '#ffffff', 0, .25, 1, 0, .25),
    'beam': ('#857a74', '#5a504e', 0, .75, 1.6, .15, 0), 'dirt': ('#54402f', '#261a12', 0, 1, 4, .45, 0), 'rock': ('#8c8480', '#46403e', 0, .9, 3, .9, 0), 'crate': ('#94683c', '#50341c', 0, .75, 2.5, .5, 0),
    'blackiron': ('#55555c', '#1c1a1c', .75, .45, 4, .4, 0),
    'relic': ('#f4c060', '#80501c', .85, .36, 4, .3, 0),      # the worn gold of the chest tower
    'gilt': ('#dca548', '#80501c', .5, .4, 5, .3, 0),         # the same for flat pieces: real metal only mirrors the dark there
}
CLAY = False                                  # equipment is made of painted clay: matte, lumpy, thumbed, dirt in the dents. See knead()
def M(name):
    c, c2, metal, rough, scale, bump, glow = SPEC[name]
    clay = CLAY and name != 'black' and glow < .1 and (rough >= .2 or metal > .2); key = name + ' clay' * clay
    if key in bpy.data.materials: return bpy.data.materials[key]
    if clay:
        k = 1 - .3 * metal; c, c2 = ['#' + ''.join(f'{int(int(h[i:i + 2], 16) * q):02x}' for i in (1, 3, 5)) for h, q in ((c, k), (c2, k * .8))]
        metal, rough, scale, bump = metal * .3, max(rough, .46), scale * .7, max(.45, bump * 1.3)
    m = bpy.data.materials.new(key); m.use_nodes = True
    N, L = m.node_tree.nodes, m.node_tree.links
    p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    geo = N.new('ShaderNodeNewGeometry')
    mp = N.new('ShaderNodeMapping'); L.new(geo.outputs['Position'], mp.inputs['Vector'])
    if 'wood' in name: mp.inputs['Scale'].default_value = (0.35, 2.2, 1)
    t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = scale; t.inputs['Detail'].default_value = 8; t.inputs['Roughness'].default_value = .65
    L.new(mp.outputs[0], t.inputs['Vector'])
    r = N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = .32; r.color_ramp.elements[1].position = .66
    r.color_ramp.elements[0].color = lin(c2); r.color_ramp.elements[1].color = lin(c)
    L.new(t.outputs[0], r.inputs[0])
    ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .35; ao.samples = 8
    g = N.new('ShaderNodeValToRGB'); g.color_ramp.elements[0].position = .25; g.color_ramp.elements[1].position = .85
    g.color_ramp.elements[0].color = (.12, .09, .08, 1) if glow < .1 else (.6, .6, .6, 1)
    L.new(ao.outputs['AO'], g.inputs[0])
    x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1
    L.new(r.outputs[0], x.inputs[6]); L.new(g.outputs[0], x.inputs[7]); L.new(x.outputs[2], p.inputs['Base Color'])
    p.inputs['Metallic'].default_value = metal; p.inputs['Roughness'].default_value = rough
    if name == 'black': p.inputs['Specular IOR Level'].default_value = 0; p.inputs['Base Color'].default_value = (0, 0, 0, 1); L.remove(p.inputs['Base Color'].links[0])      # a hole: any sheen on it turns gray
    if clay: p.inputs['Specular IOR Level'].default_value = .4
    if bump:
        b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = bump; b.inputs['Distance'].default_value = .06
        L.new(t.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    if glow: L.new(x.outputs[2], p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = glow
    return m

# ------------------------------------------------------------------ shapes
G = None                                     # the empty everything new hangs on
def put(ob, mat, smooth=True):
    bpy.context.scene.collection.objects.link(ob)
    ob.parent = G; ob.data.materials.append(M(mat))
    ob.data.polygons.foreach_set('use_smooth', [smooth] * len(ob.data.polygons))
    if CLAY and ob.data.materials[0].name.endswith(' clay'): ob['clay'] = 1
    return ob
def knead():                                  # once an item is built: rounder edges, and nothing stays quite straight
    t = bpy.data.textures.get('lumps')
    if not t: t = bpy.data.textures.new('lumps', 'CLOUDS'); t.noise_scale = .34; t.noise_depth = 1
    for ob in bpy.context.scene.objects:
        if not ob.get('clay'): continue
        sheet_ = ob['clay'] == 2; ob['clay'] = 0; n = len(ob.data.polygons); w = next((m for m in ob.modifiers if m.type == 'BEVEL'), None)
        if w: w.width = max(w.width * 1.5, .02); w.segments = 3; ob.data.polygons.foreach_set('use_smooth', [True] * n)
        if n < 60: s = ob.modifiers.new('s', 'SUBSURF'); s.subdivision_type = 'SIMPLE'; s.levels = s.render_levels = 3
        d = ob.modifiers.new('d', 'DISPLACE'); d.texture = t; d.texture_coords = 'GLOBAL'; d.mid_level = .5
        if sheet_: d.direction = 'Z'; d.strength = .11      # all sheets move alike, so what lies on one stays on it
        else: v = np.empty(len(ob.data.vertices) * 3, np.float32); ob.data.vertices.foreach_get('co', v); d.strength = min(.11, float(np.ptp(v.reshape(-1, 3), 0).min()) * .4)      # thin tips would tear
def mesh(v, f, mat, smooth=True):
    me = bpy.data.meshes.new('m'); me.from_pydata([tuple(map(float, p)) for p in v], [], f); me.update()
    me.validate()
    return put(bpy.data.objects.new('m', me), mat, smooth)
def bevel(ob, w, seg=2):
    if w: b = ob.modifiers.new('b', 'BEVEL'); b.width = w; b.segments = seg; b.limit_method = 'ANGLE'
    return ob
def spin(ob, deg, axis='Z'): ob.matrix_basis = Matrix.Rotation(math.radians(deg), 4, axis) @ ob.matrix_basis; return ob
def lathe(prof, mat, seg=32, x=0, y=0, z=0, smooth=True, squash=1):
    v, f, n = [], [], len(prof)
    for r, yy in prof:
        for k in range(seg): a = 2 * math.pi * (k + .5) / seg; v.append((x + r * math.cos(a), y + yy, z + r * math.sin(a) * squash))
    for i in range(n - 1):
        for k in range(seg): j = (k + 1) % seg; f.append((i * seg + k, (i + 1) * seg + k, (i + 1) * seg + j, i * seg + j))
    f.append(tuple(range(seg))); f.append(tuple(range((n - 1) * seg, n * seg))[::-1])
    ob = mesh(v, f, mat, smooth)
    if smooth: ob.data.polygons[-1].use_smooth = ob.data.polygons[-2].use_smooth = False
    return ob
def ball(x, y, r, mat, z=0, s=(1, 1, 1), bump=0):
    v, f, U, V = [], [], 32, 20
    for i in range(V + 1):
        b = math.pi * i / V
        for k in range(U): a = 2 * math.pi * k / U; v.append((math.sin(b) * math.cos(a), math.cos(b), math.sin(b) * math.sin(a)))
    v = np.array(v)
    if bump: v *= (1 + bump * noise(v[:, 0] + x * 3, v[:, 1] + v[:, 2] * .7 + y * 5, 1.2))[:, None]
    v = v * np.array(s) * r + [x, y, z]
    for i in range(V):
        for k in range(U): j = (k + 1) % U; f.append((i * U + k, i * U + j, (i + 1) * U + j, (i + 1) * U + k))
    return mesh(v, f, mat)
def rod(p, q, r0, mat, r1=None, seg=14, smooth=True):
    p, q = Vector(p if len(p) == 3 else (*p, 0)), Vector(q if len(q) == 3 else (*q, 0)); d = q - p
    ob = lathe([(r0, 0), (r0 if r1 is None else max(r1, .001), d.length)], mat, seg, smooth=smooth)
    ob.matrix_basis = Matrix.Translation(p) @ Vector((0, 1, 0)).rotation_difference(d).to_matrix().to_4x4()
    return ob
def path(pts, r, mat, r1=None):              # a bent, tapering tube
    n = len(pts) - 1; r1 = r if r1 is None else r1
    for i in range(n):
        a, b = r + (r1 - r) * i / n, r + (r1 - r) * (i + 1) / n
        rod(pts[i], pts[i + 1], a, mat, b)
        ball(*pts[i][:2], a, mat, pts[i][2] if len(pts[i]) > 2 else 0)
def arc(cx, cy, r, a0, a1, n=14, z=0, ry=None): return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + (ry or r) * math.sin(math.radians(a0 + (a1 - a0) * i / n)), z) for i in range(n + 1)]
def ring(x, y, R, r, mat, z=0, tilt=0, axis='X', sy=1):
    v, f, U, V = [], [], 40, 12
    for i in range(U):
        a = 2 * math.pi * i / U
        for k in range(V): b = 2 * math.pi * k / V; w = R + r * math.cos(b); v.append((w * math.cos(a), w * math.sin(a) * sy, r * math.sin(b)))
    for i in range(U):
        for k in range(V): f.append((i * V + k, ((i + 1) % U) * V + k, ((i + 1) % U) * V + (k + 1) % V, i * V + (k + 1) % V))
    ob = mesh(v, f, mat)
    ob.matrix_basis = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(tilt), 4, axis)
    return ob
def box(x, y, w, h, mat, d=.3, z=0, bev=.03, rot=0):
    v = [(sx * w / 2, sy * h / 2, sz * d / 2) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
    ob = mesh(v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], mat, False)
    ob.matrix_basis = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rot), 4, 'Z')
    return bevel(ob, bev)
def slab(pts, mat, d=.15, z=0, bev=.03):
    n = len(pts)
    a = sum(pts[i][0] * pts[(i + 1) % n][1] - pts[(i + 1) % n][0] * pts[i][1] for i in range(n))
    if a < 0: pts = pts[::-1]
    v = [(x, y, z + d / 2) for x, y in pts] + [(x, y, z - d / 2) for x, y in pts]
    f = [tuple(range(n)), tuple(range(n, 2 * n))[::-1]] + [(i, n + i, n + (i + 1) % n, (i + 1) % n) for i in range(n)]
    return bevel(mesh(v, f, mat, False), bev)
def ridge(rows, mat, z=0, x=0):              # a blade: rows of (y, half width, ridge height)
    v, f = [], []
    for y, w, h in rows: v += [(x - w, y, z), (x, y, z + h), (x + w, y, z)]
    for i in range(len(rows) - 1):
        a, b = i * 3, i * 3 + 3
        f += [(a, a + 1, b + 1, b), (a + 1, a + 2, b + 2, b + 1)]
    return mesh(v, f, mat, False)
def gem(mat, x=0, y=0, r=.5, h=.8, seg=6, z=0): return lathe([(.02, -h), (r, -h * .45), (r, h * .45), (r * .55, h), (.02, h)], mat, seg, x, y, z, smooth=False)
def relief(fn, mat, x0=-1, x1=1, y0=-1, y1=1, res=80, z=0, at=(0, 0), s=1, rough=.0, cut=0.0):
    nx, ny = int((x1 - x0) * res), int((y1 - y0) * res)
    X, Y = np.meshgrid(np.linspace(x0, x1, nx), np.linspace(y0, y1, ny))
    Z = fn(X, Y)
    if rough: Z = Z + rough * noise(X * s + at[0] * 3.7, Y * s + at[1] * 3.1, 1.3) * 2
    keep = Z > cut
    ids = np.arange(nx * ny).reshape(ny, nx)
    q = keep[:-1, :-1] | keep[1:, :-1] | keep[:-1, 1:] | keep[1:, 1:]
    f = np.stack([ids[:-1, :-1], ids[:-1, 1:], ids[1:, 1:], ids[1:, :-1]], -1)[q]
    v = np.stack([X * s + at[0], Y * s + at[1], np.maximum(Z, cut) * s + z], -1).reshape(-1, 3)
    used = np.unique(f); re_ = np.zeros(nx * ny, int); re_[used] = np.arange(len(used))
    ob = mesh(v[used], re_[f].tolist(), mat)
    if CLAY: ob['clay'] = 2                  # holes too
    return ob

def smax(*a, k=.06):
    m = np.max(a, 0); return m + k * np.log(sum(np.exp((x - m) / k) for x in a))
def ell(X, Y, cx, cy, rx, ry, h, z=0):
    d = ((X - cx) / rx) ** 2 + ((Y - cy) / ry) ** 2
    return z + h * np.sqrt(np.maximum(1 - d, 0)) - 1.5 * np.maximum(d - 1, 0)
def cap(X, Y, x0, y0, x1, y1, r0, r1, h, z=0):      # tapered limb
    dx, dy = x1 - x0, y1 - y0
    t = np.clip(((X - x0) * dx + (Y - y0) * dy) / (dx * dx + dy * dy), 0, 1)
    d = np.hypot(X - x0 - dx * t, Y - y0 - dy * t) / (r0 + (r1 - r0) * t)
    return z + h * np.sqrt(np.maximum(1 - d * d, 0)) - 1.5 * np.maximum(d * d - 1, 0)
def dent(X, Y, cx, cy, rx, ry, p=4): return np.exp(-np.abs((X - cx) / rx) ** p - np.abs((Y - cy) / ry) ** p)

def shared(name, vf, mat):                   # a sculpted bone; every copy uses the same mesh
    name += ' ' + mat; me = bpy.data.meshes.get(name)
    if not me: me = bpy.data.meshes.new(name); me.from_pydata(vf[0].tolist(), [], vf[1].tolist()); me.update(); me.materials.append(M(mat)); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); ob.parent = G
    return ob
def vertebra(x, y, u, rot=0, z=0, disc=True, mat='oldbone'):    # u = from one to the next
    at = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rot), 4, 'Z') @ Matrix.Scale(u, 4)
    shared('vertebra', skulls.bone('vertebra', OBJ), mat).matrix_basis = at @ Matrix.Rotation(math.radians(8), 4, 'X') @ Matrix.Rotation(math.radians(rng.uniform(-7, 7)), 4, 'Y')
    if disc: ball(0, 0, 1, 'darkwood').matrix_basis = at @ Matrix.Translation((0, .5, -.05)) @ Matrix.Diagonal((.34, .15, .28, 1))
def column(pts, u0, u1, z=0, mat='oldbone'):                   # vertebrae along a bent line, their size going from u0 to u1
    p = np.array(pts, float); run = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; L = run[-1]
    n = max(1, round(L / ((u0 + u1) / 2))); us = np.linspace(u0, u1, n); us *= L / us.sum(); s = 0
    for u in us:
        a, b, c = [np.array([np.interp(t, run, p[:, i]) for i in (0, 1)]) for t in (s, s + u / 2, s + u)]; d = c - a
        vertebra(*b, u, math.degrees(math.atan2(-d[0], d[1])), z, mat=mat); s += u
# Sculpted in tools/skull.py. nod looks down, turn looks aside, gape opens the mouth (degrees).
# The eyes are empty dark holes, always: no glow, no dots, nothing in them.
def skull(mat, x=0, y=0, s=1, z=0, nod=6, turn=0, gape=3, bold=None, jaw=True):
    global G
    if bold is None: bold = s * PX * (.5 if IN_CELL else 1) < 22
    old = G; G = bpy.data.objects.new('skull', None); bpy.context.scene.collection.objects.link(G); G.parent = old
    R = lambda a, ax: Matrix.Rotation(math.radians(a), 4, ax); T = Matrix.Translation
    G.matrix_basis = T((x, y, z)) @ Matrix.Scale(s, 4) @ R(turn, 'Y') @ R(nod, 'X')
    for k, vf in skulls.parts(bold, OBJ).items():
        if not jaw and k in ('jaw', 'lower'): continue
        ob = shared(f'skull {k} {bold}', vf, 'bone' if mat == 'oldbone' and k in ('upper', 'lower') else mat)
        if k in ('jaw', 'lower'): ob.matrix_basis = T(skulls.JOINT) @ R(gape, 'X') @ T([-c for c in skulls.JOINT])
    if jaw: ball(0, 0, 1, 'black', 0).matrix_basis = T((0, -.5, .05)) @ Matrix.Diagonal((.4, .3, .28, 1))      # no looking through the mouth
    for sx in (-1, 1): ball(sx * .28, -.01, .23, 'black', .2, (1, .9, .95))      # fills the hole to the walls; any smaller and it looks like a pupil
    G = old
def horn(x, y, mat, s=1, side=1, r=.13, z=.2, curl=1):
    pts = [(x + side * s * (.0 + .42 * math.sin(t * 1.5)), y + s * (.75 * t - .18 * curl * math.sin(t * 3.1)), z + .1 * s * math.sin(t * 3)) for t in np.linspace(0, 1, 9)]
    path(pts, r * s, mat, .015 * s)

def heartz(X, Y):
    A = np.abs(X) * 1.02
    return smax(ell(A, Y, .4, .28, .46, .46, .5), cap(A, Y, .3, .2, .0, -.72, .5, .1, .48), k=.05)

def chest(wood, metal, open_=False, s=1, x=0, y=0, lock=None, inside=None):
    global G
    old = G
    G = bpy.data.objects.new('chest', None); bpy.context.scene.collection.objects.link(G); G.parent = old
    G.matrix_basis = Matrix.Translation((x, y, 0)) @ Matrix.Scale(s, 4) @ Matrix.Rotation(math.radians(20), 4, 'X')
    for i in range(3): box(0, -.68 + i * .24, 2.04, .225, wood, 1.2, 0, .03)
    for sx in (-1, 1):
        box(sx * .98, -.45, .16, .82, metal, 1.3, 0, .04); box(sx * .5, -.45, .13, .8, metal, 1.27, 0, .03)
        for yy in (-.72, -.2): ball(sx * .98, yy, .045, metal, .66); ball(sx * .5, yy, .04, metal, .65)
    box(0, -.82, 2.16, .1, metal, 1.32, 0, .03); box(0, -.07, 2.16, .1, metal, 1.32, 0, .03)
    lid = bpy.data.objects.new('lid', None); bpy.context.scene.collection.objects.link(lid); lid.parent = G; body = G; G = lid
    lid.matrix_basis = Matrix.Translation((0, 0, -.6)) @ Matrix.Rotation(math.radians(-68 if open_ else 0), 4, 'X') @ Matrix.Translation((0, 0, .6))
    def half(x0, x1, r, mat, n=10, gap=0):
        v, f = [], []
        for i in range(n + 1):
            a = math.pi * i / n
            for xx in (x0, x1): v.append((xx, r * .78 * math.sin(a) + .02, r * math.cos(a)))
        for i in range(n): f.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
        f.append(tuple(range(0, 2 * n + 2, 2))[::-1]); f.append(tuple(range(1, 2 * n + 2, 2)))
        f.append((0, 2 * n, 2 * n + 1, 1))
        mesh(v, f, mat, False)
    half(-1, 1, .6, wood, 7)
    for sx in (-1, 1): half(sx * .98 - .09, sx * .98 + .09, .66, metal, 14); half(sx * .5 - .07, sx * .5 + .07, .635, metal, 14)
    G = body
    if open_:
        box(0, -.03, 1.8, .06, 'black', 1.1, 0, 0)
        if inside:
            for i in range(40): ball(rng.uniform(-.8, .8), rng.uniform(-.02, .12), .1, inside, rng.uniform(-.3, .55), (1, .5, 1))
    else:
        box(0, -.12, .42, .46, metal, .14, .66, .05)
        skull(lock or metal, 0, -.12, .25, .74)
    G = old

# ------------------------------------------------------------------ the things you find. 1 x 1 cells run -1 to 1
def bottle(mat, neck=.16, r=.55, x=0, cork=True, fill=.55, scale=1):
    prof = lambda k: [(.03, -.85), (r * .8 * k, -.85), (r * k, -.6), (r * k, -.25), (r * .75 * k, .08), (neck * k, .3), (neck * k, .62)]
    s = scale
    lathe([(a * s, b * s) for a, b in prof(1)], 'glass', 28, x)
    if mat: lathe([(a * 1.03 * s, b * s) for a, b in prof(1) if b < fill - .3] , mat, 28, x)
    ring(x, .62 * s, neck * 1.15 * s, .05 * s, 'glass', tilt=80)
    if cork: lathe([(neck * .85 * s, .6 * s), (neck * 1.05 * s, .9 * s)], 'wood', 14, x)
    ball(x - r * .5 * s, -.3 * s, .09 * s, 'white', r * .82 * s, (.6, 1.6, .3))
def i_fork():
    for i in range(46):
        a = rng.uniform(-1, 1); z = rng.uniform(-.2, .25)
        rod((a * .32, -.95, z), (a * .1, -.15, z), .035, 'straw'); rod((a * .1, -.15, z), (a * .75, .62 + rng.uniform(-.1, .1), z), .035, 'straw')
        ball(a * .78, .72 + rng.uniform(-.1, .12), .075, 'straw', z, (.8, 1.9, .8))
    ring(0, -.15, .2, .07, 'leather', tilt=80)
def bookend(mat, side, base='darkwood'):
    box(side * .6, 0, .22, 1.7, base, .9, 0, .04); box(-side * .1, -.85, 1.5, .2, base, .9, 0, .04)
    skull(mat, -side * .15, -.02, .8, 0, turn=-side * 28)
def i_sock(): bookend('oldbone', -1)
def i_sok2(): bookend('gold', 1, 'blackiron')
def i_batt(): bottle(None)
def i_butt():
    n = 9; pts = []
    for i in range(n):
        for da, r in ((-14, .66), (-9, .93), (9, .93), (14, .66)): a = math.radians(i * 360 / n + da); pts.append((r * math.cos(a), r * math.sin(a)))
    slab(pts, 'rust', .3, 0, .04); ring(0, 0, .42, .08, 'iron', .15); ball(0, 0, .3, 'black', .1, (1, 1, .3))
def i_rcpt():
    box(0, 0, 1.05, 1.5, 'paper', .1)
    for y in (-.78, .78): rod((-.72, y, .1), (.72, y, .1), .16, 'paper'); [ball(x, y, .11, 'darkwood', .1) for x in (-.78, .78)]
    for i in range(5): box(-.05 + .06 * (i % 2), .5 - i * .17, .7 - .1 * (i % 3), .045, 'ink', .02, .07, 0)
    lathe([(.2, 0), (.2, .1)], 'red', 20).matrix_basis = Matrix.Translation((.25, -.45, .02)) @ Matrix.Rotation(math.pi / 2, 4, 'X')
def i_pebb():
    for x, y, s in ((0, -.1, 1), (-.62, -.5, .5), (.6, -.45, .6)):
        lathe([(.22 * s, -.85 * s if s == 1 else -.45), (.15 * s, 0), (.2 * s, .2 * s)], 'white', 20, x, y)
        lathe([(.1 * s, .16 * s), (.62 * s, .1 * s), (.6 * s, .28 * s), (.42 * s, .58 * s), (.02, .75 * s)], 'mushroom', 28, x, y)
        for a, b in ((-.3, .32), (.22, .42), (.05, .22), (.42, .2)): ball(x + a * s, y + b * s, .075 * s, 'white', .5 * s)
def i_bcap():
    crack = lambda X, Y: .5 * np.exp(-((X - .1 * np.sign(np.sin(Y * 13)) * (1 - np.abs(((Y * 13 / math.pi) % 1) * 2 - 1))) / .05) ** 2)
    relief(lambda X, Y: heartz(X, Y) - crack(X, Y), 'flesh', rough=.03)
def i_mold():
    rod((0, -1), (0, .8), .1, 'darkwood')
    for i, y in enumerate((.42, .1, -.2)): box(rng.uniform(-.05, .05), y, 1.7, .29, 'wood', .16, .1, .04, rng.uniform(-3, 3))
    for x in (-.65, .65): ball(x, .42, .05, 'iron', .2); ball(x, -.2, .05, 'iron', .2)
def i_duck():
    ring(.58, -.15, .33, .1, 'darkwood', sy=1.2)
    lathe([(.52, -.9), (.5, .5)], 'wood', 12, -.1, smooth=False)
    for y in (-.75, .3): lathe([(.56, y - .07), (.56, y + .07)], 'iron', 32, -.1)
    for i in range(18): ball(-.1 + rng.uniform(-.42, .42), .58 + rng.uniform(-.06, .16), rng.uniform(.14, .2), 'foam', rng.uniform(-.2, .4))
    ball(-.5, .35, .12, 'foam', .4, (.8, 1.7, .7))
def i_key():
    ring(0, .55, .3, .09, 'bronze'); rod((0, .25), (0, -.9), .085, 'bronze')
    for y, w in ((-.8, .42), (-.55, .3)): box(w / 2, y, w, .13, 'bronze', .12)
    ring(0, .2, .1, .05, 'bronze', tilt=80); skull('bronze', 0, .55, .22, 0)
def i_marb():
    ball(0, .15, .68, 'purple'); ball(-.25, .42, .1, 'white', .6, (1.4, .8, .3)); ball(.15, 0, .16, 'ice', .62, (1, 1, .3))
    lathe([(.6, -.95), (.62, -.8), (.35, -.65), (.45, -.45)], 'bronze', 28)
def i_sprg():
    path([(-.32, 0, 0), (-.32, .4, 0)] + arc(0, .45, .32, 180, 20, 10), .09, 'steel')
    box(0, -.4, 1.15, .9, 'rust', .5, 0, .08); ball(0, -.33, .13, 'black', .25, (1, 1, .3)); box(0, -.52, .1, .28, 'black', .05, .26, 0)
    for x in (-.45, .45):
        for y in (-.72, -.08): ball(x, y, .06, 'iron', .25)
def i_tape():
    lathe([(.36, -.92), (.42, -.7), (.36, -.45), (.15, -.35), (.17, -.2)], 'glass', 24, .4); lathe([(.4, -.9), (.43, -.68), (.38, -.5)], 'ink', 24, .4)
    g = ridge([(-.95, .015, .02), (-.5, .03, .03), (-.4, .16, .06), (.1, .28, .1), (.6, .24, .08), (.95, .02, .02)], 'feather', .3); g.matrix_basis = Matrix.Translation((-.2, 0, 0)) @ Matrix.Rotation(math.radians(-28), 4, 'Z')
    s = rod((0, -.95, .36), (0, .9, .42), .022, 'white'); s.matrix_basis = g.matrix_basis @ s.matrix_basis
def i_dice():
    relief(lambda X, Y: smax(ell(X, Y, -.1, .1, .75, .58, .38), ell(X, Y, .3, -.25, .5, .45, .36), k=.06), 'fat', rough=.02)
    relief(lambda X, Y: smax(ell(X, Y, -.1, .1, .64, .47, .42), ell(X, Y, .3, -.25, .39, .34, .4), k=.06) - .05 * np.exp(-(np.sin(X * 9 + Y * 14) / .2) ** 2), 'flesh', rough=.05, z=.03)
    ring(-.35, .2, .14, .07, 'bone', .42)
def i_soup(): bottle('green'); skull('bone', 0, -.45, .24, .5)
def i_toot(): spin(gem('ruby', r=.68, h=.88, seg=7), 12)
def i_disc():
    for y in (-.85, .85): lathe([(.62, y - .09), (.62, y + .09)], 'darkwood', 28)
    lathe([(.42, -.75), (.46, -.45), (.08, 0), (.46, .45), (.42, .75)], 'glass', 28); lathe([(.44, -.76), (.47, -.48), (.05, -.2)], 'straw', 28)
    for x in (-.55, .55): rod((x, -.8, .1), (x, .8, .1), .05, 'bronze')
def i_eye():
    slab([(-.9, .6), (-.4, .68), (.1, .58), (.85, .7), (.92, .1), (.82, -.62), (.2, -.55), (-.3, -.68), (-.85, -.58), (-.8, 0)], 'paper', .08)
    for y in (-.62, .64): rod((-.85, y), (.88, y), .08, 'paper')
    path([(-.6, -.3, .06), (-.35, .1, .06), (0, -.05, .06), (.2, .3, .06)], .03, 'ink')
    for r in (45, -45): box(.45, .28, .36, .08, 'red', .03, .07, 0, r)
    for x, y in ((-.5, .35), (-.35, .38), (.45, -.3), (.6, -.25), (.3, -.32)): slab([(x - .09, y - .07), (x + .09, y - .07), (x, y + .11)], 'ink', .02, .06, 0)
def i_hat():
    slab([(-.95, .5), (.95, .5), (.95, .2), (.4, .05), (.28, -.35), (.6, -.6), (.6, -.8), (-.6, -.8), (-.6, -.6), (-.28, -.35), (-.35, 0), (-.95, .38)], 'blackiron', .7, 0, .05)
    box(.1, .52, 1.6, .08, 'iron', .75, 0, .03)
def i_trop():
    for s in (-1, 1): ring(s * .52, .42, .24, .06, 'gold')
    lathe([(.1, -.45), (.1, -.2), (.35, 0), (.52, .35), (.56, .85), (.48, .85), (.4, .4)], 'gold', 28); box(0, -.72, .95, .46, 'darkstone', .7, 0, .06); box(0, -.7, .5, .2, 'gold', .05, .38, .01)
def i_magn():
    relief(heartz, 'flesh', rough=.03)
    rod((-.95, -.45, .42), (.75, .5, .55), .05, 'wood'); a = ridge([(0, .16, .02), (.12, .15, .08), (.4, .01, .01)], 'steel'); a.matrix_basis = Matrix.Translation((.7, .47, .55)) @ Matrix.Rotation(math.radians(-61), 4, 'Z')
    for k in (0, .12): slab([(-.95 + k, -.45), (-.85 + k, -.2), (-.72 + k, -.32)], 'feather', .04, .45, 0); slab([(-.95 + k, -.45), (-.7 + k, -.5), (-.72 + k, -.32)], 'feather', .04, .45, 0)
def i_skul(): skull('bone', .05, .06, .96, turn=-32, gape=12)
def flamez(k):
    return lambda X, Y: k * .5 * np.sqrt(np.maximum(1 - (np.abs(X - .16 * np.sin(Y * 4 + 1) * (Y + .9)) / (k * .62 * np.clip((1 - Y / (k * 1.0)) / 1.6, 0, 1) ** .7 * np.clip((Y + 1) / .35, 0.02, 1) ** .5 + 1e-4)) ** 2, 0)) - .01
def i_lava():
    relief(flamez(1), 'flame', rough=.02); relief(flamez(.68), 'flame2', z=.3, at=(0, -.25))
    for s in (-1, 1): relief(flamez(.6), 'flame', at=(s * .45, -.4), s=.75, z=.1)
def i_lasr(): slab([(.25, .95), (-.6, .0), (-.1, .05), (-.4, -.95), (.65, .22), (.12, .2), (.55, .9)], 'bolt', .2, 0, .06); slab([(-.65, .8), (-.85, .35), (-.62, .42), (-.7, .1), (-.4, .55), (-.58, .52)], 'bolt', .1, 0, .03)
def i_vhs():
    for x, y, r, h, a in ((0, 0, .32, .95, -20), (-.45, -.25, .2, .6, 18), (.45, -.35, .2, .55, -42)): o = lathe([(.02, -h), (r, h * .35), (r * .7, h * .75), (.02, h * .9)], 'ice', 5, smooth=False); o.matrix_basis = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(math.radians(a), 4, 'Z')
def dragonz(X, Y):
    A = np.abs(X)
    z = smax(ell(X, Y, 0, .2, .55, .5, .6), ell(X, Y, 0, -.35, .36, .5, .85), ell(A, Y, .42, .12, .2, .16, .6), ell(A, Y, .16, -.72, .15, .12, .85), k=.05)
    z += .12 * dent(A, Y - .35 * (A - .3), .3, .25, .24, .05, 2) - .22 * dent(A, Y - .35 * (A - .3), .28, .1, .13, .07) - .15 * dent(A, Y, .14, -.72, .05, .05)
    return z + .025 * np.sin(X * 34) * np.sin(Y * 34)
def i_scis():
    for s in (-1, 1): horn(s * .3, .45, 'bone', .75, s, .16, .2); slab([(s * .5, .2), (s * .98, .5), (s * .75, .1), (s * .9, -.15), (s * .5, -.05)], 'dragon', .1, .1, .02); ball(s * .28, .1, .085, 'yellow', .5); rod((s * .22, -.82, .7), (s * .24, -1, .7), .05, 'bone', .005)
    relief(dragonz, 'dragon', rough=.02)
def i_moon():
    v, f = [(0, 0, .38)], []
    for i in range(10): a = math.radians(90 + i * 36); r = .95 if i % 2 == 0 else .42; v.append((r * math.cos(a), r * math.sin(a), 0))
    for i in range(10): f.append((0, 1 + i, 1 + (i + 1) % 10))
    mesh(v, f, 'staryellow', False)
def i_crwn():
    lathe([(.82, -.75), (.84, -.2)], 'gold', 40, squash=.7)
    for x, h, w in ((-.8, .5, .2), (-.45, .45, .27), (0, .75, .3), (.45, .45, .27), (.8, .5, .2)): slab([(x - w, -.3), (x + w, -.3), (x * 1.1, h)], 'gold', .12, .6 - abs(x) * .55, .03); ball(x * 1.1, h, .09, 'gold', .6 - abs(x) * .55)
    slab([(-.2, .3), (-.2, -.2), (.2, -.2), (.2, .3)], 'gold', .1, .55, .03)
    for x, m in ((-.5, 'emerald'), (0, 'ruby'), (.5, 'blue')): ball(x, -.5, .13, m, .5 if x else .58)
def i_gnut(): chest('goldwood', 'gold', True, .86, 0, -.12, inside='gold')

# gear: 2 x 3 cells run -1..1 by -1.5..1.5, 2 x 2 are square, 2 x 1 are half as tall
def grip(y0, y1, r=.075, mat='leather'):
    rod((0, y0), (0, y1), r, mat)
    for i in range(int((y1 - y0) / .13)): ring(0, y0 + .06 + i * .13, r, .02, 'darkwood', tilt=78)
def g_plng():
    rod((0, -1.4), (0, .5), .085, 'darkwood'); grip(-1.35, -.75, .1); ball(0, -1.4, .13, 'iron'); lathe([(.15, .25), (.2, .45), (.12, .6)], 'iron')
    ball(0, .85, .42, 'iron', bump=.1)
    for i in range(16):
        t = math.acos(1 - 2 * (i + .5) / 16); p = i * 2.4; d = Vector((math.sin(t) * math.cos(p), math.sin(t) * math.sin(p), math.cos(t))); c = Vector((0, .85, 0)); rod(c + d * .36, c + d * .66, .1, 'steel', .005, 8, False)
def g_self():
    rod((0, -1.45), (0, .6), .06, 'wood'); grip(-.5, .1, .075); lathe([(.07, .45), (.12, .6), (.08, .75)], 'bronze'); ridge([(.7, .06, .05), (.85, .24, .12), (1.45, .005, .005)], 'steel')
    for s in (-1, 1): slab([(0, .58), (s * .3, .48), (s * .4, .3), (s * .1, .42)], 'redcloth', .06, 0, .01)
def g_foam():
    ridge([(-.6, .2, .09), (.9, .17, .08), (1.45, .005, .005)], 'steel'); box(0, .1, .06, 1.3, 'iron', .02, .1, 0)
    path([(-.62, -.55, 0), (-.35, -.68, .02), (0, -.68, .05), (.35, -.68, .02), (.62, -.55, 0)], .08, 'bronze'); grip(-1.2, -.7, .08); skull('bronze', 0, -.68, .2, .08); ball(0, -1.3, .13, 'ruby')
def g_bagu():
    ball(0, 0, .95, 'bread', 0, (1, .55, .5), .08)
    for i in range(4): o = ball(0, 0, .3, 'paper', 0, (.35, 1.1, .3)); o.matrix_basis = Matrix.Translation((-.52 + i * .35, .08, .37)) @ Matrix.Rotation(math.radians(-24), 4, 'Z')
def diag(fn, a=-45):
    global G
    old = G; G = bpy.data.objects.new('d', None); bpy.context.scene.collection.objects.link(G); G.parent = old; G.matrix_basis = Matrix.Rotation(math.radians(a), 4, 'Z'); fn(); G = old
def g_shiv():
    def f(): ridge([(-.4, .15, .07), (.8, .12, .06), (1.2, .005, .005)], 'steel'); box(0, -.45, .7, .13, 'iron', .16, 0, .04); grip(-.98, -.5, .07); ball(0, -1.08, .12, 'iron')
    diag(f)
def g_bow():
    path([(-.25 - .72 * math.cos(math.radians(t)) + .55, 1.35 * math.sin(math.radians(t)), 0) for t in np.linspace(-90, 90, 19)], .07, 'darkwood'); rod((.3, -1.35), (.3, 1.35), .015, 'white')
    grp = grip; rod((-.42, -.25), (-.42, .25), .1, 'leather'); rod((-.75, 0, .1), (.6, 0, .1), .03, 'wood'); slab([(-.72, .13), (-1, 0), (-.72, -.13)], 'steel', .06, .1, .01); slab([(.4, .02), (.62, .14), (.7, .14), (.55, 0), (.7, -.14), (.62, -.14)], 'feather', .03, .12, 0)
def g_axe():
    def f(): rod((0, -1.2), (0, .95), .075, 'wood'); grip(-1.1, -.55, .085); slab([(-.08, .85), (.3, .95), (.62, 1.1), (.72, .65), (.6, .2), (.3, .42), (-.08, .5), (-.25, .6), (-.25, .78)], 'iron', .2, 0, .06); slab([(.55, 1.1), (.72, 1.08), (.8, .65), (.68, .2), (.55, .22), (.62, .65)], 'steel', .1, 0, .04)
    diag(f)
def g_axe2():
    rod((0, -1.45), (0, 1.2), .08, 'darkwood'); grip(-1.3, -.6, .09)
    for s in (-1, 1): slab([(0, .95), (s * .35, 1), (s * .75, 1.3), (s * .9, .75), (s * .75, .15), (s * .35, .5), (0, .55)], 'iron', .2, 0, .06); slab([(s * .7, 1.32), (s * .82, 1.22), (s * .97, .75), (s * .82, .2), (s * .7, .14), (s * .82, .75)], 'steel', .1, 0, .04)
    skull('bone', 0, .76, .28, .08); ridge([(1.15, .08, .06), (1.45, .005, .005)], 'steel')
def g_shov():
    rod((0, -1.2), (0, .5), .07, 'wood'); path([(-.2, -1.25, 0), (-.2, -1.42, 0), (.2, -1.42, 0), (.2, -1.25, 0), (-.2, -1.25, 0)], .05, 'darkwood')
    relief(lambda X, Y: .16 - .1 * (X / .4) ** 2 - .6 * np.maximum(np.abs(X) - .4 * np.clip((1.42 - Y) / .5, 0, 1) ** .5, 0) * 9 - 9 * np.maximum(.42 - Y, 0) + .1 * np.exp(-(X / .07) ** 2) * (Y < .9), 'iron', -.6, .6, .3, 1.5, rough=.03)
def g_rod():
    path([(.35, -1.4, 0), (.15, -.4, 0), (-.1, .6, 0), (-.35, 1.4, 0)], .07, 'wood', .02); rod((.36, -1.42), (.24, -.85), .1, 'leather'); ring(.33, -.55, .16, .07, 'bronze', .1); ball(.33, -.55, .08, 'iron', .1)
    rod((-.35, 1.4), (.6, -.1), .012, 'white'); path(arc(.68, -.25, .1, 160, 370, 8), .025, 'steel'); ball(.55, .0, .09, 'red')
def g_lid():
    lathe([(.9, 0), (.92, .1), (.02, .22)], 'wood', 40).matrix_basis = Matrix.Rotation(math.pi / 2, 4, 'X')
    for x in (-.5, -.17, .17, .5): box(x, 0, .025, 1.7 * math.sqrt(1 - x * x), 'black', .03, .17, 0)
    ring(0, 0, .9, .085, 'iron', .08); ball(0, 0, .28, 'iron', .15, (1, 1, .8))
    for i in range(10): a = i * .628; ball(.9 * math.cos(a), .9 * math.sin(a), .055, 'steel', .17)
def shieldz(X, Y, k=1): w = .8 * np.where(Y > .1, 1, np.sqrt(np.clip(1 - ((.1 - Y) / 1.05) ** 2, 0, 1))) * k; return .28 - .12 * X ** 2 - 12 * np.maximum(np.abs(X) - w, 0) - 12 * np.maximum(Y - .88 * k, 0)
def g_pizz():
    relief(shieldz, 'iron', rough=.02); relief(lambda X, Y: shieldz(X, Y, .87) + .03, 'redcloth', rough=.03); box(0, .05, .13, 1.5, 'steel', .1, .3, .02); box(0, .3, 1.35, .13, 'steel', .1, .27, .02); skull('bone', 0, .3, .3, .3)
def g_lapt():
    box(.05, 0, 1.35, 1.7, 'paper', .36, -.05, .02); box(0, 0, 1.45, 1.8, 'leather', .1, .2, .04); box(-.7, 0, .16, 1.8, 'leather', .5, 0, .06)
    for x in (-.55, .55):
        for y in (-.72, .72): slab([(x + .17 * np.sign(x), y + .17 * np.sign(y)), (x - .2 * np.sign(x), y + .17 * np.sign(y)), (x + .17 * np.sign(x), y - .2 * np.sign(y))], 'bronze', .06, .26, .02)
    skull('bone', .02, .08, .42, .22)
    for y in (-.4, .45): box(.68, y, .28, .14, 'bronze', .12, .2, .03)
def g_door():
    box(0, 0, 1.8, 2.9, 'stone', .3, -.12, .08)
    for x in (-.52, -.17, .17, .52): box(x, -.05, .33, 2.55, 'darkwood', .2, .1, .03)
    for y in (-.85, .75): box(0, y, 1.38, .17, 'iron', .1, .22, .03); [ball(x, y, .05, 'steel', .28) for x in (-.52, -.17, .17, .52)]
    skull('iron', 0, 0, .34, .2); ring(0, -.32, .15, .045, 'iron', .3)
def helm(mat, rim='bronze'): relief(lambda X, Y: np.where(Y > -.05, ell(X, Y, 0, -.05, .62, .8, .7), .7 * np.sqrt(np.maximum(1 - (X / .62) ** 2, 0)) - 9 * np.maximum(-.72 - Y, 0) - 1.5 * np.maximum((X / .62) ** 2 - 1, 0)), mat, rough=.03)
def bigh(x0, y0, s, k=1): path([(s * (x0 + k * .35 * math.sin(t * 1.7)), y0 + k * (.62 * t * t + .02), .2 - .1 * t) for t in np.linspace(0, 1, 9)], .15 * k, 'bone', .02)
def g_cone():
    helm('blackiron'); box(0, .02, 1.24, .15, 'bronze', .1, .68, .03); box(0, .3, .1, 1.0, 'bronze', .1, .66, .03); box(0, -.32, .16, .6, 'bronze', .1, .72, .03)
    for s in (-1, 1): bigh(.56, .15, s, 1.1); ball(s * .3, -.22, .16, 'black', .6, (1, .55, .5)); ball(s * .5, .02, .05, 'gold', .62)
def g_buck():
    helm('steel'); box(0, -.02, 1.1, .1, 'black', .1, .68, 0); box(0, .1, .1, 1.5, 'iron', .1, .68, .03)
    for s in (-1, 1):
        for i in range(3):
            for k in range(3): ball(s * (.16 + k * .13), -.25 - i * .13, .035, 'black', .68 - k * .06)
    ring(0, -.72, .6, .06, 'iron', tilt=85)
def g_prop():
    lathe([(.6, -.8), (.64, .0), (.6, .62), (.02, .7)], 'iron', 36); box(0, .08, 1.16, .1, 'black', .1, .56, 0); box(0, -.1, .15, 1.4, 'gold', .12, .6, .03); box(0, .2, 1.1, .12, 'gold', .12, .56, .03)
    for s in (-1, 1):
        for i in range(4): ball(s * .25, -.2 - i * .13, .035, 'black', .58)
def g_gogg():
    helm('iron'); relief(lambda X, Y: .1 - 9 * np.maximum(np.abs(np.hypot((np.abs(X) - .29) / 1, Y + .15) - .24) - .08, 0), 'bronze', -.7, .7, -.6, .3, z=.6)
    for s in (-1, 1): ball(s * .29, -.15, .19, 'black', .58, (1, 1, .4)); bigh(.56, .2, s, .85)
    box(0, .4, .12, .9, 'bronze', .1, .62, .03)
def shirtz(X, Y):
    A = np.abs(X)
    z = smax(ell(X, Y, 0, .1, .68, 1.6, .5) - 9 * np.maximum(-1.2 - Y, 0) - 9 * np.maximum(Y - 1.05, 0), cap(A, Y, .5, .85, .82, .15, .3, .2, .36), k=.04)
    return z - 3 * np.maximum(.38 - np.hypot(X, (Y - 1.22) * .9), 0)
def g_robe():
    relief(lambda X, Y: shirtz(X, Y) + .035 * np.sin(X * 26 + math.pi * np.floor(Y * 8)) * np.abs(np.sin(Y * 8 * math.pi)), 'chain', -1.1, 1.1, -1.4, 1.4, 90); box(0, -.35, 1.3, .16, 'leather', .2, .42, .04); box(0, -.35, .24, .26, 'bronze', .1, .54, .04)
def g_vest():
    relief(shirtz, 'leather', -1.1, 1.1, -1.4, 1.4, rough=.05)
    for y in (.5, .15, -.2, -.55, -.9): rod((-.13, y, .52), (.13, y - .12, .52), .025, 'paper'); rod((.13, y, .52), (-.13, y - .12, .52), .025, 'paper')
    for s in (-1, 1): [ball(s * .4, y, .05, 'iron', .42) for y in (.6, .2, -.2, -.6, -1)]; ball(s * .66, .85, .24, 'iron', .25, (1.2, .8, .7))
def g_cbox():
    n = 14
    lathe([(.68, -1.2), (.85, -.5), (.88, 0), (.85, .5), (.68, 1.2)], 'wood', n, smooth=False)
    for y, r in ((-1.08, .74), (-.5, .88), (.5, .88), (1.08, .74)): lathe([(r, y - .08), (r + .01, y + .08)], 'iron', 36)
    skull('oldbone', 0, 0, .36, .78)
    for s in (-1, 1): path([(s * .5, 1.1, .3), (s * .45, 1.4, .2)], .07, 'leather')
def g_mitt():
    lathe([(.52, -.95), (.4, -.45), (.34, -.2)], 'steel', 24, squash=.7); ring(0, -.93, .5, .05, 'bronze', tilt=82); box(0, .1, .72, .6, 'steel', .4, 0, .1)
    for i in range(4):
        x = -.27 + i * .18
        for k in range(3): box(x, .45 + k * .17 - (.07 if i in (0, 3) else 0), .16, .16, 'steel' if k % 2 else 'iron', .34 - k * .05, .02, .04)
    for k in range(2): box(.45 + k * .1, .12 + k * .16, .18, .2, 'iron', .3, .05, .05, -30)
def g_fing():
    lathe([(.52, -.9), (.36, .9)], 'iron', 28)
    for i in range(5): y = -.75 + i * .38; r = .53 - i * .038; lathe([(r + .04, y - .13), (r - .01, y + .15)], 'steel' if i % 2 else 'iron', 28)
    for y in (-.4, .4): box(0, y, .95, .09, 'leather', .2, .42, .02); box(.05, y, .16, .16, 'bronze', .08, .53, .03)
def g_fann():
    box(0, 0, 1.95, .2, 'leather', .15, -.1, .03); box(0, -.05, .95, .62, 'leather', .4, .05, .14); box(0, .1, .97, .3, 'darkwood', .44, .06, .1); box(0, -.05, .16, .2, 'bronze', .1, .3, .03); box(.8, 0, .2, .3, 'bronze', .12, 0, .04)
def g_cord():
    box(0, .12, 1.95, .13, 'leather', .12, -.15, .03); ball(0, -.1, .36, 'leather', 0, (1.1, .95, .8), .1); lathe([(.12, .18), (.24, .42)], 'leather', 16); ring(0, .2, .13, .04, 'bronze', tilt=80)
    for x, y in ((-.55, -.36), (-.42, -.4), (.52, -.38)): ball(x, y, .1, 'gold', .1, (1, .45, 1))
def g_clog():
    for x, y, m in ((-.05, .4, 1), (.05, -.45, 1)):
        relief(lambda X, Y: smax(ell(X, Y, -.12, 0, .7, .3, .3), k=.05) + .02 * np.sin(X * 30) * np.sin(Y * 30), 'fish', -1, 1, -.5, .5, at=(x, y)); slab([(x + .5, y), (x + .92, y + .3), (x + .78, y), (x + .92, y - .3)], 'fish', .08, .05, .02); ball(x - .6, y + .07, .07, 'white', .22); ball(x - .6, y + .07, .035, 'black', .29)
        slab([(x - .15, y + .25), (x + .2, y + .42), (x + .25, y + .2)], 'fish', .06, .05, .01)
        ball(x + .05, y, .22, 'black', .22, (1.2, .7, .4))
def g_sand():
    for i in range(4): box(0, -.6 + i * .4, 1.7, .37, 'wood', .5, 0, .03)
    for s in (-1, 1): box(s * .78, 0, .2, 1.75, 'darkwood', .6, 0, .03); [ball(s * .78, y, .045, 'iron', .32) for y in (-.7, 0, .7)]
    box(0, 0, 1.9, .2, 'darkwood', .58, 0, .03, 45)
def g_cand(): ring(0, -.2, .58, .11, 'gold'); lathe([(.12, .3), (.26, .5)], 'gold', 12); o = lathe([(.03, .35), (.3, .62), (.2, .85), (.02, .87)], 'ice', 7, smooth=False)
def g_zipt():
    for a in range(4): spin(box(0, .62, 1.55, .3, 'blackiron', .3, 0, .05), a * 90)
    for a in range(4): spin(ball(.62, .62, .12, 'bronze', .15), a * 90)
def g_lany():
    ring(0, .78, .15, .05, 'bronze'); lathe([(.68, 0), (.7, .12), (.6, .2)], 'bronze', 32).matrix_basis = Matrix.Translation((0, -.1, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'X'); ball(0, -.1, .56, 'paper', .16, (1, 1, .1))
    for r, m in ((-35, 'red'), (145, 'ink')): o = ridge([(0, .1, .05), (.48, .004, .01)], m, .24); o.matrix_basis = Matrix.Translation((0, -.1, 0)) @ Matrix.Rotation(math.radians(r), 4, 'Z')
def g_cloc():
    for s in (-1, 1): [ring(s * (.12 + .16 * i), .55 + .13 * i, .08, .03, 'gold', tilt=50 * (i % 2)) for i in range(4)]
    lathe([(.7, 0), (.72, .14), (.6, .22)], 'gold', 32).matrix_basis = Matrix.Translation((0, -.2, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'X'); ball(0, -.2, .57, 'white', .18, (1, 1, .1))
    box(0, 0, .07, .4, 'ink', .04, .27, 0); box(.13, -.2, .3, .07, 'ink', .04, .27, 0); [ball(.45 * math.cos(i * math.pi / 2), -.2 + .45 * math.sin(i * math.pi / 2), .05, 'ink', .23) for i in range(4)]
def o_redo(): ball(0, 0, .62, 'blue'); ring(0, 0, .74, .13, 'darkstone'); path([(.42 * t * math.cos(t * 7), .42 * t * math.sin(t * 7), .62) for t in np.linspace(.1, 1, 16)], .045, 'ice'); [ball(.75 * math.cos(a), .75 * math.sin(a), .09, 'bronze', .12) for a in np.linspace(0, 6.28, 7)]
def o_more(): spin(gem('emerald', r=.55, h=.95, seg=6), -14); spin(gem('emerald', .5, -.55, .2, .35, 5), 20)
def o_yolo(): ball(0, .1, .7, 'red'); skull('bone', 0, .1, .42, .38); lathe([(.6, -.95), (.55, -.75), (.35, -.62), (.45, -.45)], 'blackiron', 28)
def o_coin():
    for x, z, n in ((-.45, .1, 4), (.05, -.2, 7), (.5, .15, 3), (0, .5, 2)): [lathe([(.32, 0), (.32, .13)], 'gold', 20, x + rng.uniform(-.04, .04), -.9 + i * .16 + (0 if z < .4 else -.05), z) for i in range(n)]
def attr(mat): return lambda: bottle(mat, .17, .6, fill=.75)
def brag(mat): return lambda: skull(mat, 0, 0, .95)
def rune(): ring(0, 0, .8, .1, 'bronze')

ITEMS = {}
for k, v in list(globals().items()):
    if k[:2] in ('i_', 'o_') and callable(v): ITEMS[k] = (32, 32, v)
SIZE = {'2x3': 'plng self foam bow axe2 shov rod door robe vest cbox', '2x2': 'bagu shiv axe lid pizz lapt cone buck prop gogg mitt fing clog sand', '2x1': 'fann cord', '1x1': 'cand zipt lany cloc'}
for k, names in SIZE.items():
    w, h = int(k[0]) * 32, int(k[2]) * 32
    for n in names.split(): ITEMS['g_' + n] = (w, h, globals()['g_' + n])
for n, m in (('girth', 'red'), ('luck', 'green'), ('grip', 'blue'), ('greed', 'yellow')): ITEMS['v_' + n] = (32, 32, attr(m))
ITEMS['brag_on'] = (32, 32, brag('gold')); ITEMS['brag_off'] = (32, 32, brag('blackiron'))

# ------------------------------------------------------------------ the furniture. Here 1 unit is 32 px straight
UI = {}
def ui(w, h):
    def wrap(f): UI[f.__name__[2:]] = (w, h, f); return f
    return wrap
# (the frames around panels, slots and buttons are trims() further down)
@ui(84, 100)
def u_skull(): skull('oldbone', 0, .04, 1.5)
@ui(84, 100)
def u_skullfull(): skull('bloodbone', 0, .04, 1.5)      # exactly over the other one
# The chest shaft: 90 px of chests between two spines of 30 px, whose middles are 60 px (1.875) from the center.
# maw is the top (the spines bend in under the skull), vert0 to 5 go down the sides, pelvis closes the bottom.
# The top 40 px are room for the horns and the crown, which rise over the top bar of the page.
@ui(150, 190)
def u_maw(): sub(At(0, -.625, 0), mawbones)
def mawbones():       # no lower jaw, the chests fall out where it was
    skull('relic', 0, .84, 2.15, .3, nod=10, bold=False, jaw=False)
    for s in (-1, 1):
        column([(s * x, y) for x, y in ((1.875, -2.344), (1.86, -1.75), (1.74, -1.1), (1.5, -.5), (1.15, 0), (.8, .4))], .47, .36, -.6, 'relic')
        path([(s * (1.05 + 1.05 * math.sin(t * 1.5)), 1.5 - .25 * math.sin(t * 3.1) + .85 * t * t, .75) for t in np.linspace(0, 1, 10)], .3, 'relic', .03)
for i in range(6): UI[f'vert{i}'] = (36, 30, (lambda i=i: vertebra(0, 0, (15 + i) / 32, mat='relic')))
@ui(150, 124)
def u_pelvis():       # a jewel in a setting with a fan of blades, like u_crest; the spines bend in over the blades and meet behind it, like at the skull
    for s in (-1, 1): column([(s * x, y) for x, y in ((1.875, 1.9375), (1.86, 1.3), (1.75, .65), (1.5, .08), (1.12, -.38), (.6, -.8))], .55, .4, .85, 'relic')
    sub(At(0, -1.0625, 0), pelvisjewel)
    # what the chests stand on (y = 1, where the spines start to bend): an iron plate filling the whole bend down to the jewel, with bronze scrollwork and small stones
    edge = [(1.72, 1), (1.7, .65), (1.46, .08), (1.08, -.4), (.6, -.95)]; slab(edge + [(-x, y) for x, y in edge[::-1]], 'blackiron', .1, .45, .02)
    rod((-1.7, .94, .64), (1.7, .94, .64), .075, 'relic'); rod((-1.6, .8, .56), (1.6, .8, .56), .035, 'relic'); [ball(x, .94, .05, 'gold', .7) for x in np.linspace(-1.35, 1.35, 10)]
    def scarab():      # 2 tall, head up
        ball(0, -.25, .62, 'relic', .1, (.86, 1.1, .6)); ball(0, .42, .42, 'relic', .12, (1.12, .62, .7)); ball(0, .78, .22, 'relic', .1, (1.2, .8, .8))
        rod((0, .16, .5), (0, -.85, .42), .05, 'black'); rod((-.46, .18, .38), (.46, .18, .38), .05, 'black')
        for s in (-1, 1):
            for pts in (((.4, .45), (.78, .62), (.72, 1.0)), ((.5, -.05), (.95, .02), (1.08, -.28)), ((.42, -.5), (.82, -.62), (.86, -1.02))): path([(s * x, y, .05) for x, y in pts], .085, 'relic', .06)
    def moth():        # wings 2 wide
        for s in (-1, 1):
            slab([(s * x, y) for x, y in ((.08, .3), (.45, .62), (.98, .7), (.9, .34), (.62, .02), (.1, .0))], 'gilt', .1, .12, .03); slab([(s * x, y) for x, y in ((.08, .08), (.6, .04), (.72, -.24), (.5, -.52), (.24, -.42), (.08, -.15))], 'gilt', .1, .02, .03)
            ball(s * .6, .4, .11, 'black', .17, (1, 1, .3)); ball(s * .46, -.2, .09, 'black', .07, (1, 1, .3)); path([(s * .05, .5, .2), (s * .16, .72, .2), (s * .3, .84, .2)], .035, 'gilt', .02)
        ball(0, -.2, .3, 'relic', .15, (.45, 1.35, .6)); [box(0, y, .24, .05, 'black', .1, .3, 0) for y in (-.12, -.28, -.44)]; ball(0, .28, .2, 'blackiron', .2, (.95, 1.1, .7)); skull('gilt', 0, .3, .16, .34)
    def bug(f, x, y, size, turn=0): sub(At(x, y, .66) @ Rot(turn, 'Z') @ Matrix.Scale(size, 4), f)
    bug(moth, 0, .34, .52)
    def curl(s, x, y, R, a, turns=1.35, way=1, r=.055): path([(s * (x + R * (1 - .8 * t) * math.cos(a + way * t * turns * 6.283)), y + R * (1 - .8 * t) * math.sin(a + way * t * turns * 6.283), .6) for t in np.linspace(0, 1, 22)], r, 'relic', r * .7)
    for s in (-1, 1):
        bug(scarab, s * 1.06, .42, .3, s * 12); bug(scarab, s * .52, -.24, .22, s * 38)
        curl(s, .67, .56, .15, 2.6, way=-1); curl(s, .7, .16, .15, -2.4); curl(s, .2, -.12, .13, 1.2, way=-1, r=.045); curl(s, .92, -.12, .13, 2.0, r=.045)
        for x, y in ((.24, .72), (1.36, .68), (.44, .1)): ball(s * x, y, .05, 'gold', .62)
def pelvisjewel():
    for s in (-1, 1):
        for i, (a, L) in enumerate(((3, 2.02), (15, 2.12), (27, 2.0), (39, 1.7), (52, 1.35))):
            o = ridge([(0, .06, .03), (.45, .16, .08), (L * .78, .14, .06), (L, .01, .01)], 'blackiron' if i % 2 else 'iron', .05 * (5 - i)); o.matrix_basis = Matrix.Translation((s * .2, -.5, .75)) @ Matrix.Rotation(-s * math.radians(90 - a), 4, 'Z')
    y0, wide = -.08, .86; setting = At(0, y0, 1.1) @ Matrix.Diagonal((wide, 1, 1, 1))
    sub(setting, jewel)
def jewel(kind='jewel'):       # a cut stone in a gold bezel with four claws; kind '' leaves the socket empty
        ball(0, 0, .74, 'blackiron' if kind else 'black', -.1 if kind else -.2, (1, 1, .35)); ring(0, 0, .62, .11, 'relic', .12); ring(0, 0, .76, .05, 'iron', .04)
        if not kind: ring(0, 0, .5, .035, 'bronze', .06)
        n = 8; rings = [(.58, .1, 0), (.55, .22, .5), (.4, .4, 0), (.27, .46, .5)]; v = [(r * math.cos((k + o + .5) * 2 * math.pi / n), r * math.sin((k + o + .5) * 2 * math.pi / n), z) for r, z, o in rings for k in range(n)]; f = [tuple(range(3 * n, 4 * n))]
        for i in range(3):
            for k in range(n):       # every second ring is turned by half a facet
                a, b, c, d = i * n + k, i * n + (k + 1) % n, (i + 1) * n + k, (i + 1) * n + (k + 1) % n
                f += [(a, b, c), (b, d, c)] if not i % 2 else [(a, d, c), (a, b, d)]
        for i, q in enumerate(f if kind else []):    # a cut stone flashes: neighbors differ, lighter toward the lower right where the light comes out again
            x, y = np.mean([v[p][:2] for p in q], 0) if i else (0, 0); t = .42 if not i else .5 + .75 * (x - y) + (.22 if i % 2 else -.22)
            mesh([v[p] for p in q], [tuple(range(len(q)))], kind + str(int(np.clip(t * 4, 0, 3))), False)
        if kind: slab([(-.24, .06), (-.1, .24), (.04, .24), (-.2, -.08)], 'white', .02, .47, 0)
        for k in range(4): a = math.radians(45 + 90 * k); path([(.68 * math.cos(a), .68 * math.sin(a), .16), (.55 * math.cos(a), .55 * math.sin(a), .32), (.46 * math.cos(a), .46 * math.sin(a), .36)], .075, 'bronze', .04)
# The places on the world map: a stone plate with gold corners like the buttons, and in it the setting of the tower's jewel.
# Empty where you haven't been, a white stone where you have, the red one with iron blades behind it where you are.
# nodehome is the gold skull that sits on top of the plate at home.
def setplate(kind, k=1):
    def plate():
        c = .5; e = .74; slab([(-e, -c), (-c, -e), (c, -e), (e, -c), (e, c), (c, e), (-c, e), (-e, c)], 'darkstone', .3, -.35, .07); f, g = .64, .44
        rim = [(-f, -g), (-g, -f), (g, -f), (f, -g), (f, g), (g, f), (-g, f), (-f, g)]
        for i in range(8): rod((*rim[i], -.18), (*rim[(i + 1) % 8], -.18), .045, 'relic')
        for x in (-1, 1):
            for y in (-1, 1): slab([(x * .8, y * .36), (x * .8, y * .62), (x * .62, y * .8), (x * .36, y * .8), (x * .44, y * .56), (x * .56, y * .44)], 'gilt', .14, -.14, .03); ball(x * .63, y * .63, .075, 'relic', -.04, (1, 1, .8))
        sub(Matrix.Scale(.86, 4), lambda: jewel(kind))
    sub(Matrix.Scale(k, 4), plate)
@ui(56, 56)
def u_nodeoff(): setplate('')
@ui(56, 56)
def u_node(): setplate('pearl')
@ui(108, 72)
def u_nodehere():
    for s in (-1, 1):
        for i, a in enumerate((0, 15, -15, 30, -30)):
            L = (1.64, 1.58, 1.58, 1.36, 1.36)[i]; o = ridge([(0, .06, .03), (.45, .15, .08), (L * .78, .13, .06), (L, .01, .01)], 'blackiron' if i in (1, 2) else 'iron', .05 * (5 - i)); o.matrix_basis = Matrix.Translation((0, 0, -.75)) @ Matrix.Rotation(-s * math.radians(90 - a), 4, 'Z')
    setplate('jewel', 1.14)
@ui(36, 40)
def u_nodehome():
    skull('gilt', 0, -.06, .62, .2, nod=8, jaw=False)
    for s in (-1, 1): path([(s * .16, -.3, .1), (s * .34, -.3, .1), (s * .46, -.18, .1), (s * .44, -.02, .1)], .06, 'relic', .03)
# The roads between them: a chain, 88 px that run on into the next 88. Gold where you have been, bronze to the next place, iron further on.
def links(mat):
    p = 11 / 32
    for i in range(-5, 6):
        x = i * p
        if i % 2: rod((x - .2, 0, .06), (x + .2, 0, .06), .068, mat); [ball(x + s * .2, 0, .068, mat, .06) for s in (-1, 1)]
        else: ps = [(x + .28 * math.copysign(abs(math.cos(a)) ** .75, math.cos(a)), .165 * math.sin(a), 0) for a in np.linspace(0, 2 * math.pi, 25)]; path(ps, .062, mat)
@ui(88, 16)
def u_nodeway(): links('gold')
@ui(88, 16)
def u_nodewaynext(): links('bronze')
@ui(88, 16)
def u_nodewayoff(): links('blackiron')
# The four tabs of the bag, drawn like the 1 x 1 items: half a unit to each side.
def tabicon(f): sub(Matrix.Scale(.5, 4), f)
@ui(32, 32)
def u_tabgear():      # a sword behind a shield
    def f():
        def sword():
            ridge([(-.3, .13, .06), (1.0, .12, .06), (1.24, .01, .01)], 'steel', 0); rod((-.42, -.36, .05), (.42, -.36, .05), .1, 'gold'); rod((0, -.4, .05), (0, -.85, .05), .09, 'leather'); ball(0, -.93, .14, 'gold', .05)
        sub(At(-.12, -.12, -.1) @ Rot(-45, 'Z'), sword)
        out = lambda k: [(x * k, y * k) for x, y in ((-.62, .62), (0, .74), (.62, .62), (.6, -.05), (.34, -.55), (0, -.82), (-.34, -.55), (-.6, -.05))]
        sub(At(-.08, .02, .3) @ Matrix.Scale(.86, 4), lambda: (slab(out(1), 'gold', .16, 0, .04), slab(out(.8), 'red', .2, .04, .03), rod((0, .5, .16), (0, -.56, .16), .07, 'gold'), rod((-.42, .14, .16), (.42, .14, .16), .07, 'gold'), ball(0, .14, .17, 'gold', .18)))
    tabicon(f)
@ui(32, 32)
def u_tabmats():      # a cog and a cut stone
    def f():
        n = 9; pts = []
        for i in range(n):
            for da, r in ((-14, .52), (-9, .74), (9, .74), (14, .52)): a = math.radians(i * 360 / n + da); pts.append((r * math.cos(a), r * math.sin(a)))
        sub(At(-.2, .2, 0), lambda: (slab(pts, 'bronze', .3, 0, .04), ring(0, 0, .3, .08, 'gold', .15), ball(0, 0, .22, 'black', .12, (1, 1, .3))))
        sub(At(.4, -.38, .5) @ Rot(-14, 'Z'), lambda: gem('emerald', r=.44, h=.58, seg=6))
    tabicon(f)
@ui(32, 32)
def u_tabfood(): tabicon(lambda: bottle('red'))
@ui(32, 32)
def u_tabodd():       # a playing card and a straw doll with a pin in it
    def f():
        def card(): slab([(-.42, -.66), (.42, -.66), (.42, .66), (-.42, .66)], 'white', .06, 0, .02); slab([(-.33, -.56), (.33, -.56), (.33, .56), (-.33, .56)], 'red', .06, .02, .01); slab([(0, .3), (.2, 0), (0, -.3), (-.2, 0)], 'gold', .06, .04, .01)
        sub(At(-.36, .2, -.2) @ Rot(20, 'Z'), card)
        def doll():
            ball(0, .5, .33, 'straw', .1, (1, 1.05, .8)); ball(0, -.2, .34, 'straw', 0, (1, 1.35, .8)); rod((-.62, .1, .05), (.62, .02, .05), .13, 'straw')
            for s in (-1, 1): rod((s * .14, -.45, 0), (s * .24, -.95, 0), .14, 'straw'); ball(s * .13, .54, .075, 'black', .34, (1, 1, .4))
            ring(0, .2, .22, .06, 'red', .05, tilt=70); rod((.1, -.1, .3), (.6, .42, .6), .035, 'steel'); ball(.6, .42, .1, 'red', .6)
        sub(At(.28, -.05, .2) @ Rot(-8, 'Z'), doll)
    tabicon(f)
@ui(264, 78)
def u_crest():      # 39 px from its middle to its top: 11 to the frame's edge and the 28 of the top bar. The skull in the top of the inventory's frame: a round setting of the frame's own stone and lip, as if the molding ran around it. The blades lie along the molding, 22 px = .69 high, and never leave it
    for s in (-1, 1):
        for y, a, L, m, z in ((.17, 1.5, 3.3, 'iron', .1), (-.17, -1.5, 3.3, 'iron', .1), (0, 0, 3.95, 'steel', .22)):
            o = ridge([(0, .1, .05), (1.2, .15, .1), (L * .8, .11, .07), (L, .01, .01)], m, 0); o.matrix_basis = Matrix.Translation((0, y, z)) @ Matrix.Rotation(-s * math.radians(90 - a), 4, 'Z')
        box(s * 1.54, 0, .2, .74, 'bronze', .3, .3, .05); [ball(s * 1.54, y, .06, 'gold', .46) for y in (-.22, .22)]
    ball(0, 0, 1.03, 'black', -.1, (1, 1, .3)); ring(0, 0, 1.05, .16, 'stone', .35); ring(0, 0, .85, .06, 'bronze', .44)
    skull('bone', 0, .02, 1.06, .5, nod=8, gape=4)
def gargz(X, Y):
    A = np.abs(X); z = smax(ell(X, Y, 0, .2, .7, .95, .7), ell(X, Y, 0, -.62, .5, .36, .6), k=.05)
    z += .08 * dent(A, Y, .25, .45, .28, .2, 2) - .06 * np.exp(-(X / .04) ** 2) * (np.abs(Y - .1) < .6) - .04 * np.exp(-(np.sin(Y * 13) / .3) ** 2) * dent(X, Y, 0, -.1, .4, .35)
    return z
# Arms and legs are pieces of their own, each in front of the last, so they shade each other: the legs squat wide, the arms come straight down between them.
def glegz(X, Y):
    A = np.abs(X); thigh = cap(A, Y, .55, -.72, 1.36, -.1, .36, .24, .6)
    shin = smax(cap(A, Y, 1.42, -.08, 1.4, -.5, .2, .2, .72), ell(A, Y, 1.44, -.62, .23, .36, .74), cap(A, Y, 1.4, -.7, 1.34, -1.36, .16, .11, .7), ell(A, Y, 1.4, -1.44, .3, .13, .85), k=.06)
    return smax(thigh, shin, k=.03) - .16 * np.exp(-((A - 1.14 - .1 * Y) / .035) ** 2) * dent(X, Y, 0, -.45, 9, .22)      # a crease where the thigh meets the calf
def garmz(X, Y):
    A = np.abs(X); z = smax(cap(A, Y, .3, .92, .72, .74, .13, .24, .42), ell(A, Y, .8, .58, .3, .42, .58), cap(A, Y, .84, .45, .8, -.1, .22, .16, .52), ell(A, Y, .8, -.22, .15, .15, .56), ell(A, Y, .74, -.46, .2, .34, .54), cap(A, Y, .72, -.5, .53, -1.25, .15, .1, .5), ell(A, Y, .5, -1.4, .21, .13, .6), k=.05)
    return z - .1 * np.exp(-((Y - .2 - .5 * np.abs(A - .84)) / .045) ** 2) * (np.abs(A - .84) < .3) - .08 * np.exp(-((Y + .16 + .4 * (A - .8)) / .04) ** 2) * (np.abs(A - .8) < .25)      # under the shoulder, inside the elbow
def gheadz(X, Y):
    A = np.abs(X)
    z = smax(ell(X, Y, 0, .15, .5, .5, .6), ell(X, Y, 0, -.25, .32, .3, .9), ell(A, Y, .36, -.02, .2, .16, .65), ell(X, Y, 0, -.55, .27, .17, .7), k=.04)
    return z + .2 * dent(A, Y - .5 * (A - .25), .25, .2, .24, .06, 2) - .35 * dent(A, Y - .4 * (A - .25), .24, .06, .13, .07) - .2 * dent(A, Y, .1, -.2, .05, .05) - .28 * dent(X, Y - .5 * X * X, 0, -.45, .24, .045)
@ui(224, 176)
def u_gargoyle():
    for s in (-1, 1):
        tip, root = (s * 2.2, 2.35), (s * .5, .95)
        pts = [root, tip, (s * 3.35, .9), (s * 2.75, .55), (s * 2.7, -.35), (s * 2.1, -.1), (s * 1.75, -.95), (s * 1.3, -.4), (s * .7, -.3)]
        slab(pts, 'darkstone', .12, -.25, .03)
        path([(*root, -.05), (s * 1.3, 1.75, -.05), (*tip, -.05)], .15, 'stone', .07)
        for q in (pts[2], pts[4], pts[6]): path([(*tip, -.1), ((tip[0] * .55 + q[0] * .45) + s * .16, tip[1] * .55 + q[1] * .45, -.1), (*q, -.1)], .09, 'stone', .025)
        rod((*tip, 0), (s * 2.3, 2.7, 0), .08, 'bone', .01)
        for x, y in ((1.42, -1.42), (.5, -1.4)): [rod((s * x + k * .11, y - .05, 1.0), (s * x + k * .15, y - .24, 1.05), .055, 'bone', .008) for k in (-1, 0, 1)]
        horn(s * .3, 1.75, 'oldbone', .95, s, .17, .9); slab([(s * .42, 1.5), (s * .95, 1.85), (s * .8, 1.45), (s * .45, 1.25)], 'stone', .12, .75, .03)
        ball(s * .24, 1.44, .085, 'eye', 1.42); rod((s * .13, .98, 1.45), (s * .14, .75, 1.45), .05, 'bone', .006)
    relief(gargz, 'darkstone', -1.5, 1.5, -1.7, 1.35, 60, rough=.07); relief(glegz, 'stone', -1.8, 1.8, -1.7, .3, 110, z=.2, rough=.05); relief(garmz, 'stone', -1.2, 1.2, -1.7, 1.2, 110, z=.6, rough=.04); relief(gheadz, 'stone', -.8, .8, -.8, .8, 75, rough=.05, at=(0, 1.38), z=.75)
    box(0, -2.05, 3.7, 1.0, 'darkstone', 1.6, 0, .1); box(0, -1.68, 3.95, .22, 'stone', 1.9, 0, .06); [skull('oldbone', x, -2.15, .3, .8) for x in (-1.2, 0, 1.2)]
@ui(108, 14)
def u_shelf(): box(0, 0, 3.34, .4, 'stone', .8, 0, .05); [ball(x, 0, .07, 'bronze', .4) for x in (-1.45, 1.45)]
@ui(132, 40)
def u_graves():
    relief(lambda X, Y: .3 - .5 * np.maximum(Y + .35 - .12 * np.sin(X * 3), 0) * 4, 'mossy', -2.2, 2.2, -.7, .3, 60, rough=.15)
    for x, h, r in ((-1.75, .5, 8), (1.7, .6, -6)): o = slab([(-.24, -.5), (.24, -.5), (.24, h - .2), (.12, h - .02), (-.12, h - .02), (-.24, h - .2)], 'stone', .16, .1, .04); o.matrix_basis = Matrix.Translation((x, 0, 0)) @ Matrix.Rotation(math.radians(r), 4, 'Z')
@ui(136, 168)
def u_reaper(bare=False):      # bare: the hood is down around the neck, for wearing a helmet; the head to go in it is u_reaperhead
    folds = lambda X, Y: (.09 * np.sin(X * 9 + np.sin(Y * 2) * 1.5) + .05 * np.sin(X * 19 + Y * 3)) * np.clip(.2 - Y * .4, .15, 1)
    # the opening: an arch over the brow, falling together to a V at the throat; w = half its width at a height
    mid, low, top, wide = .42, .92, .68, .5
    w = lambda Y: wide * np.where(Y < mid, np.clip(1 - np.abs((Y - mid) / low) ** 1.7, 0, 1), np.sqrt(np.clip(1 - np.abs((Y - mid) / top) ** 1.9, 0, 1)))
    def hood(X, Y):
        z = smax(ell(X, Y, 0, .55, .9, 1.12, 1.0), ell(X, Y, 0, -2.2, 2.0, 2.0, .9), cap(X, Y, 0, 1.1, .1, 1.62, .62, .26, .6), cap(X, Y, 0, .2, 0, -.7, .8, 1.2, .75), k=.12)
        d = np.hypot(X / wide, (Y - mid) / np.where(Y < mid, low, top)); near = np.exp(-((d - 1.5) / .45) ** 2)
        z += folds(X, Y) * np.clip(1 - near - np.clip(Y, 0, 1), 0, 1) + .05 * np.sin(d * 13 + X * 1.5) * near      # the cloth lies in folds around the opening
        return np.where(np.abs(X) < w(Y), -9, z)
    if bare:
        relief(lambda X, Y: ell(X, Y, 0, -2.2, 2.0, 2.0, .9) + folds(X, Y), 'cloth', -2.1, 2.1, -2.6, .2, 50, rough=.05)
        column([(0, .2), (0, -.1), (0, -.45)], .36, .36, .3)      # low enough that nobody takes it for a tiny head
        for R, y, r in ((.92, -.42, .2), (.74, -.26, .17)): path([(R * math.sin(a), y + .1 * math.cos(a) * -1 + .03 * math.sin(a * 5), .75 + .35 * math.cos(a)) for a in np.linspace(-math.pi, math.pi, 41)], r, 'cloth', r * .9)
    else:
        relief(hood, 'cloth', -2.1, 2.1, -2.6, 2.4, 60, rough=.03); box(0, .5, 1.3, 1.8, 'black', .02, -.5, 0)
        ys = mid + np.array([-low * math.cos(t) if t < math.pi / 2 else -top * math.cos(t) for t in np.linspace(0, math.pi, 26)]); side = [(float(w(y)), float(y)) for y in ys]
        hem = [(x, y, .86 + .34 * max(0, (y - mid) / top) ** 2) for x, y in side + [(-x, y) for x, y in side[::-1]]]; path(hem, .085, 'cloth')      # a rolled edge, hanging forward over the brow
        skull('bone', 0, .4, .66, .22, nod=10, gape=0)                # deep inside, so the hood shades the forehead and hides the sides
    path([(-.75, -.75, 1.0), (0, -1.05, 1.15), (.75, -.75, 1.0)], .06, 'bronze'); skull('gold', 0, -1.1, .26, 1.1)
UI['reaperbare'] = (136, 168, lambda: u_reaper(True))
@ui(48, 64)
def u_reaperhead(): skull('bone', 0, -.06, .88, 0, nod=6, gape=0, bold=False)      # src/heads.js puts it under, in or in front of each helmet
for n, (w, m, e) in enumerate((('wood', 'iron', None), ('ashwood', 'blackiron', None), ('greenwood', 'copper', None), ('bluewood', 'steel', None), ('goldwood', 'gold', 'bone'))):
    UI[f'chest{n}'] = (96, 88, (lambda w=w, m=m, e=e: chest(w, m, False, 1.3, 0, .12, e)))
    UI[f'small{n}'] = (64, 58, (lambda w=w, m=m, e=e: chest(w, m, False, .86, 0, .08, e)))      # 30 more in chests_more.py

# ------------------------------------------------------------------ things standing around on the ground
# Built upright (y is up, the ground is y = 0), then turned to the floor's view: 45 degrees around, seen from 30 degrees up.
PROPS = {}
def sub(m, f):                                # build f in a turned or moved corner of the current thing
    global G
    old = G; G = bpy.data.objects.new('sub', None); bpy.context.scene.collection.objects.link(G); G.parent = old; G.matrix_basis = m
    f(); G = old
Rot = lambda a, ax: Matrix.Rotation(math.radians(a), 4, ax)
At = lambda x, y, z: Matrix.Translation((x, y, z))
def prop(w, h, turn=45):
    def deco(f): PROPS[f.__name__] = (w, h, lambda: sub(At(0, -h / 64 + w / 130, 0) @ Rot(30, 'X') @ Rot(turn, 'Y'), f)); return f
    return deco
def panel(a, wood='crate'):                   # one side of a crate, facing z
    n = 4
    for i in range(n): box(0, (i + .5) * a / n - a / 2, a - .04, a / n - .035, wood, .06, -.04 + rng.uniform(-.012, .012), .012)
    slab([(-a / 2 + .1, -a / 2 + .02), (-a / 2 + .3, -a / 2 + .02), (a / 2 - .1, a / 2 - .02), (a / 2 - .3, a / 2 - .02)], wood, .06, .02, .012)
    for s in (-1, 1): box(s * (a / 2 - .09), 0, .18, a, wood, .08, .04, .015); box(0, s * (a / 2 - .09), a - .36, .18, wood, .08, .04, .015)
    for s in (-1, 1):
        for t in (-1, 1): ball(s * (a / 2 - .09), t * (a / 2 - .09), .035, 'iron', .08)
def crate(a, x=0, z=0, y=0, turn=0, top=True, wood='crate'):
    def build():
        box(0, a / 2, a - .16, a - .16, 'black', a - .16, 0, 0)
        for k in range(4): sub(Rot(90 * k, 'Y') @ At(0, a / 2, a / 2 - .04), lambda: panel(a, wood))
        if top: sub(At(0, a - .04, 0) @ Rot(-90, 'X'), lambda: panel(a, wood))
    sub(At(x, y, z) @ Rot(turn, 'Y'), build)
def plank(x, z, L, ang, y=.05, tilt=0, w=.24, wood='crate'):
    sub(At(x, y, z) @ Rot(ang, 'Y') @ Rot(tilt, 'Z') @ Rot(-90, 'X'), lambda: slab([(-L / 2, -w / 2), (L / 2 - .12, -w / 2), (L / 2 - .02, -.02), (L / 2 - .1, .03), (L / 2, w / 2), (-L / 2 + .06, w / 2)], wood, .07, 0, .012))
def rock(x, z, r, tall=.8, mat='rock', y=0):  # the hull around random points: flat faces, sharp edges
    import bmesh
    bm = bmesh.new()
    for i in range(22):
        a, b = rng.uniform(0, 2 * math.pi), rng.uniform(-.25, 1); c = math.sqrt(max(0, 1 - b * b)); k = rng.uniform(.86, 1.08)
        bm.verts.new((r * c * math.cos(a) * k, max(-.05, r * b * tall * k), r * c * math.sin(a) * k))
    bmesh.ops.convex_hull(bm, input=bm.verts); me = bpy.data.meshes.new('rock'); bm.to_mesh(me); bm.free()
    ob = put(bpy.data.objects.new('rock', me), mat, False); ob.matrix_basis = At(x, y, z); return bevel(ob, .05 * r, 2)
def heap(rx, rz, h, seed, mat='dirt'):        # a low pile with a ragged edge
    def z(X, Y):
        e = np.hypot(X / rx, Y / rz) + .9 * blurp(noise(X + seed, Y, .5), 1.5)
        return h * np.clip(1.05 - e, 0, 1) ** .7 + .22 * blurp(noise(X, Y + seed, .9), 1.2) * np.clip(1.1 - e, 0, 1)
    sub(Rot(-90, 'X'), lambda: relief(z, mat, -rx * 1.4, rx * 1.4, -rz * 1.4, rz * 1.4, 36, cut=.012))
    for i in range(int(14 * rx * rz)):
        a, d = rng.uniform(0, 6.3), rng.uniform(.5, 1.15); rock(rx * d * math.cos(a), rz * d * math.sin(a), rng.uniform(.04, .1), .8, mat if i % 3 else 'rock')
@prop(96, 104)
def p_crate(): crate(1.55, turn=4)
@prop(176, 168)
def p_crates(): crate(1.5, -.85, -.2, turn=-3); crate(1.35, .95, -.3, turn=9, wood='wood'); crate(1.05, -.8, -.15, 1.5, 21); crate(.8, .2, 1.25, turn=-14); plank(1.35, 1.2, 1.4, 60)
@prop(136, 104)
def p_smash():
    heap(1.2, 1.0, .1, 5)
    for k in (0, 1, 2, 3):
        def side(k=k):
            for i in range(5): h = rng.uniform(.25, 1.15) if k in (0, 3) else rng.uniform(.8, 1.4); slab([(-.68 + i * .27, 0), (-.45 + i * .27, 0), (-.46 + i * .27, h), (-.55 + i * .27, h - .14), (-.67 + i * .27, h + .06)], 'crate', .07, 0, .012)
            box(0, .13, 1.4, .17, 'crate', .08, .06, .012)
        sub(Rot(90 * k, 'Y') @ At(0, 0, .68), side)
    for x, z, L, a in ((1.3, .6, 1.3, 25), (.4, 1.45, 1.1, -50), (-1.0, 1.0, 1.2, 80), (1.2, -.6, .9, 100)): plank(x, z, L, a, .07)
    box(0, .1, 1.3, .1, 'darkwood', 1.3, 0, 0)
@prop(80, 104, 20)
def p_barrel(): keg(0, 0)
def keg(x, z, lying=None):
    def build():
        lathe([(.46, 0), (.56, .3), (.62, .75), (.56, 1.2), (.46, 1.5), (.4, 1.5), (.39, 1.42)], 'crate', 18, smooth=False); lathe([(.4, 1.38), (.4, 1.42)], 'darkwood', 18)
        for y, r in ((.12, .515), (.48, .605), (1.02, .605), (1.38, .515)): lathe([(r - .02, y - .06), (r + .02, y - .05), (r + .02, y + .05), (r - .02, y + .06)], 'rust', 30)
    sub(At(x, 0, z) if lying is None else At(x, .6, z) @ Rot(lying, 'Y') @ Rot(-90, 'X') @ At(0, -.75, 0), build)
@prop(136, 112)
def p_barrels(): keg(-.75, -.35); keg(.75, .3, 65); plank(-.2, 1.1, 1.2, 15)
@prop(128, 104)
def p_rocks(): rock(-.35, -.3, .95, 1.0); rock(.8, .1, .6, .8); rock(.05, .8, .42); rock(-1.1, .6, .3); rock(1.0, .95, .2); rock(1.45, -.3, .16)
@prop(88, 72)
def p_rock(): rock(0, -.05, .78, .85); rock(.75, .5, .24); rock(-.55, .75, .16)
@prop(72, 48)
def p_stones(): [rock(x, z, r) for x, z, r in ((-.5, -.1, .3), (.15, .3, .22), (.55, -.3, .26), (-.1, -.55, .15), (.7, .4, .12), (-.65, .55, .13))]
@prop(136, 80)
def p_dirt(): heap(1.4, 1.2, .62, 1); rock(.5, .6, .24); rock(-.7, .3, .17)
@prop(104, 60)
def p_dirt2(): heap(1.05, .95, .32, 9)
@prop(104, 64)
def p_bones():
    heap(1.0, .8, .12, 13)
    sub(At(-.35, .36, .1) @ Rot(-25, 'Y') @ Rot(-22, 'X'), lambda: skull('oldbone', 0, 0, .42))
    for x, z, a, L in ((.45, .35, 30, .9), (.35, -.3, -20, .8), (-.2, .75, 75, .6)):
        dx, dz = L / 2 * math.cos(math.radians(a)), L / 2 * math.sin(math.radians(a)); rod((x - dx, .13, z - dz), (x + dx, .13, z + dz), .055, 'oldbone')
        for s in (-1, 1):
            for t in (-1, 1): ball(x + s * dx - t * .05 * dz / L * 2, .14, .085, 'oldbone', z + s * dz + t * .05 * dx / L * 2)
@prop(136, 144, 30)
def p_pillar():
    box(0, .14, 1.5, .28, 'stone', 1.5, 0, .04); box(0, .36, 1.25, .16, 'stone', 1.25, 0, .04)
    v = 20; ob = lathe([(.5, .44), (.47, 1.0), (.45, 1.6), (.44, 2.1)], 'rock', v)
    for i, p in enumerate(ob.data.vertices):
        if i >= 3 * v: p.co.y += .32 * math.sin(i * .9 + 1) + rng.uniform(-.1, .1)
        if i % 2: p.co.x *= .93; p.co.z *= .93
    rock(1.15, .5, .4); rock(.35, 1.25, .28); rock(1.35, -.3, .2); rock(-.9, .95, .16)

SMALL = {'gargsmall': .7}
for k in ['maw', 'pelvis'] + [f'vert{i}' for i in range(6)]: w, h, f = UI[k]; UI[k + 'small'] = (2 * round(w * .33), 2 * round(h * .33), f); SMALL[k + 'small'] = .66
UI['gargsmall'] = (158, 124, u_gargoyle)

# ------------------------------------------------------------------ one big render per sheet, then cut up
def scene_setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; s.render.threads_mode = 'FIXED'; s.render.threads = THREADS
    try:
        p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices()
        for d in p.devices: d.use = d.type == 'OPTIX'
        c.device = 'GPU'
    except Exception as e: print('cpu', e)
    c.samples = 24 if 'skulls' in WANT or 'draft' in WANT else 96; c.use_denoising = False; c.max_bounces = 4; s.render.film_transparent = True; s.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.5, .55, .7, 1); bg.inputs[1].default_value = .35
    for col, e, ang, d in (((1, .93, .82), 4.2, 12, (.55, -.8, -.75)), ((1, .4, .15), 1.1, 30, (-.9, .55, -.35)), ((.5, .6, 1), .5, 30, (-.6, -.3, -1))):
        l = bpy.data.lights.new('sun', 'SUN'); l.color = col; l.energy = e; l.angle = math.radians(ang); o = bpy.data.objects.new('sun', l); o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector(d).to_track_quat('-Z', 'Y'); s.collection.objects.link(o)

EQUIPMENT = 'dagger sword bigsword leather metal robe helmet ring amulet belt shoes smallshield largeshield'.split()
def fit_cells(things, roots, scale):          # items that stick out of their cells are made smaller and moved back in, so nothing gets cut off
    bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); done = set()
    for k, (w, h, f) in things.items():
        if not k.startswith('l_'): continue
        root, u = roots[k], scale(k); inv = root.matrix_world.inverted(); lo, hi = np.full(2, 9.), np.full(2, -9.); half = np.array((w, h)) / 2 / PX / u
        for o in root.children_recursive:
            if o.type != 'MESH' or not len(o.data.vertices): continue
            me = o.evaluated_get(dg).data; v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', v); m = np.array(inv @ o.matrix_world); p = v.reshape(-1, 3) @ m[:2, :3].T + m[:2, 3]; lo = np.minimum(lo, p.min(0)); hi = np.maximum(hi, p.max(0))
        if (np.maximum(-lo, hi) <= half + .02 / u).all(): continue
        room = half - .035 / u; ks = np.minimum(1, 2 * room / (hi - lo)); ks = np.minimum(ks, ks.min() * 1.1)      # squeezed by a tenth at most, or it would shrink too much
        lo, hi = lo * ks, hi * ks; d = np.maximum(-room - lo, 0) - np.maximum(hi - room, 0); root.location += Vector((d[0] * u, d[1] * u, 0)); root.scale = (u * ks[0], u * ks[1], u * ks.min()); done.add(k); print('FIT', k, ks.round(2), d.round(2))
    return done
def sheet(things, name, dither, scale, WID=1280, gap=0):      # gap: more room between the rows, for things that go on below their picture
    global G, IN_CELL, CLAY
    scene_setup(); random.seed(7)
    pad = 24
    x = y = pad; row = 0; at = {}; roots = {}
    for k, (w, h, f) in sorted(things.items(), key=lambda t: -t[1][1]):
        if x + w + pad > WID: x = pad; y += row + pad + gap; row = 0
        at[k] = (x, y); x += w + pad; row = max(row, h)
    HEI = y + row + pad
    s = bpy.context.scene
    for k, (w, h, f) in things.items():
        G = bpy.data.objects.new(k, None); s.collection.objects.link(G)
        px, py = at[k]
        # item sheets: a 1 x 1 cell (32 px) runs -1..1, bigger gear is 32 px a unit
        u = scale(k); IN_CELL = u < .6; G.location = ((px + w / 2) / PX, -(py + h / 2) / PX, 0); G.scale = (u, u, u)
        CLAY = k.startswith('g_') or k.startswith('l_') and k.split('_')[1] in EQUIPMENT; f(); CLAY and knead(); CLAY = False; roots[k] = G
    done = fit_cells(things, roots, scale); skip = {k for k in things if k not in done} if 'refit' in WANT else set()      # "-- refit wear_metal": only what had to be fitted, the rest keeps its picture
    if len(skip) == len(things): print('SHEET', name, 'everything fits'); return
    for k in skip:
        for ob in roots[k].children_recursive: ob.hide_render = True
    cam =bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(WID, HEI) / PX; cam.clip_end = 100
    o = bpy.data.objects.new('c', cam); o.location = (WID / 2 / PX, -HEI / 2 / PX, 30); s.collection.objects.link(o); s.camera = o
    r = s.render; r.resolution_x, r.resolution_y, r.resolution_percentage = WID * SS, HEI * SS, 100
    if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
    r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.image_settings.color_depth = '16'; r.filepath = os.path.join(OBJ, 'raw_' + name + '.png')
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; im.alpha_mode = 'STRAIGHT'
    a = np.empty(WID * SS * HEI * SS * 4, np.float32); im.pixels.foreach_get(a); a = a.reshape(HEI * SS, WID * SS, 4)[::-1].astype(float)
    pre = np.concatenate([a[..., :3] * a[..., 3:], a[..., 3:]], -1).reshape(HEI, SS, WID, SS, 4).mean((1, 3))
    rgb = pre[..., :3] / np.maximum(pre[..., 3:], 1e-4)
    # a touch of sharpening, small icons go soft otherwise
    blur = sum(np.roll(rgb, d, (0, 1)) for d in ((0, 1), (0, -1), (1, 0), (-1, 0))) / 4; solid = pre[..., 3] > .95
    inner = solid & np.roll(solid, 1, 0) & np.roll(solid, -1, 0) & np.roll(solid, 1, 1) & np.roll(solid, -1, 1)
    rgb = np.where(inner[..., None], rgb + (rgb - blur) * .45, rgb)
    look = np.full((HEI, WID), HEX.index('#362a30'), np.uint8)
    for k, (w, h, f) in things.items():
        if k in skip: continue
        px, py = at[k]; cut = pre[py:py + h, px:px + w]; q = quantize(rgb[py:py + h, px:px + w], dither); m = cut[..., 3] > .5
        if k.startswith('p_') and (m[0].any() or m[-1].any() or m[:, 0].any() or m[:, -1].any()): print('CUT OFF', k, [int(e.sum()) for e in (m[0], m[-1], m[:, 0], m[:, -1])])      # top, bottom, left, right: give it a bigger cell
        if k.startswith(('chest', 'small', 'p_', 'mob', 'wee')): ys, xs = np.nonzero(m); b = slice(ys.min(), ys.max() + 1), slice(xs.min(), xs.max() + 1); save(k, q[b], m[b])   # no margin, they stack
        else: save(k, q, m)
        look[py:py + h, px:px + w] = np.where(m, q, look[py:py + h, px:px + w])
    old, globals()['ART'] = ART, OBJ; save('sheet_' + name, look)
    if name.startswith('mobs'):                       # triple size, five in a row, to look at
        ks = [k for k in things if k.startswith('mob')]; hh = max(things[k][1] for k in ks); t = np.full((-(-len(ks) // 5) * (hh + 4), 5 * 100), HEX.index('#2b2223'), np.uint8)
        for i, k in enumerate(ks): px, py = at[k]; h = things[k][1]; y, x = i // 5 * (hh + 4) + 2 + hh - h, i % 5 * 100 + 2; c = look[py:py + h, px:px + 96]; t[y:y + h, x:x + 96] = np.where(c == HEX.index('#362a30'), t[y:y + h, x:x + 96], c)
        save('big_' + name, t.repeat(3, 0).repeat(3, 1))
    if name.startswith('map_'): save('big_' + name, look.repeat(2, 0).repeat(2, 1))
    if name in ('wear_lava', 'chests_some', 'nodes', 'tabs', 'crest'): save('big_' + name, look.repeat(3, 0).repeat(3, 1))
    globals()['ART'] = old
    print('SHEET', name, len(things), WID, HEI)

# ------------------------------------------------------------------ tiling surfaces, lit from the same side
def blurp(h, s):
    n = h.shape[0]; f = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.fftfreq(h.shape[1])[None]); return np.real(np.fft.ifft2(np.fft.fft2(h) * np.exp(-2 * (math.pi * f * s) ** 2)))
def lit(h, col, bump=1.0, ao=1.0, amb=.35):
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * bump, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * bump
    n = 1 / np.sqrt(gx ** 2 + gy ** 2 + 1); l = np.clip((-.0 + gx * .5 + gy * .62 + .62) * n, 0, 2)
    o = np.clip(1 - ao * np.maximum(blurp(h, 5) - h, 0) - ao * .5 * np.maximum(blurp(h, 14) - h, 0), .1, 1.1)
    return np.clip(col * (amb + l * (1 - amb) * 1.35)[..., None] * o[..., None], 0, 1)
def hexc(h): return np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)]) / 255
def mix(a, b, t): return hexc(a) * (1 - t[..., None]) + hexc(b) * t[..., None]
def cracks(n, seed, w=.012, f=2):
    a = fbm(n, 2.6, seed, f); return np.exp(-((a - .5) / w) ** 2) * (fbm(n, 2.5, seed + 9, 2) > .52)
def trims():
    # Frames, drawn as height maps so they run on smoothly: d = pixels from the outer edge, a = how far along the side, everything repeats after P.
    # bands(d) gives the color; the light is the one of the tiles, so a lip is bright at the top and left and its far side dark.
    def trim(name, N, T, height, bands, dither=.02, worn=.2, solid=None):      # solid(X, Y): what is there at all, if not everything up to T
        K = 3; g = (np.arange(N * K) + .5) / K; X, Y = np.meshgrid(g, g); D = np.stack([X, Y, N - X, N - Y]); d = D.min(0); side = D.argmin(0); a = np.where(side % 2 == 0, Y, X) - T
        P = N - 2 * T; F = fbm(P, 2.7, 71, 3) - .5; f = F[(d.astype(int) + side * 31) % P, np.floor(a).astype(int) % P]       # the same wear on every lap
        L = lit(height(d, a, X, Y) * K + f * worn * K, bands(d, a, X, Y) * (1 + f[..., None] * .5), .5, 0)
        L = L.reshape(N, K, N, K, 3).mean((1, 3)); e = np.minimum(np.arange(N), np.arange(N)[::-1]); keep = ART; globals()['ART'] = OBJ; save('big_' + name, quantize(L, dither)[:40, :40].repeat(10, 0).repeat(10, 1)); globals()['ART'] = keep      # a corner at ten times the size, to look at
        save(name, quantize(L, dither), (np.minimum(e[None], e[:, None]) < T) & (solid is None or solid(X, Y).reshape(N, K, N, K).mean((1, 3)) > .5))
    def paint(*stops):                                                     # (up to this d, color) ...
        def f(d, a, X, Y):
            c = np.empty(d.shape + (3,)); c[:] = hexc(stops[-1][1])
            for to, col in stops[::-1]: c[d < to] = hexc(col)
            return c
        return f
    lip = lambda d, m, w, h: h * np.sqrt(np.clip(1 - ((d - m) / w) ** 2, 0, 1))
    def panel(d, a, X, Y):                                                 # slice 22: a worn stone molding, two strands crossing in its hollow, a thin metal lip inside
        w = 2.6 * np.sin(a * math.pi / 16); v = d - 9.5; strands = np.maximum(np.exp(-((v - w) / .8) ** 2), np.exp(-((v + w) / .8) ** 2)) + .8 * np.clip(1 - (np.abs((a + 8) % 16 - 8) + np.abs(v)) / 1.7, 0, 1)
        return lip(d, 2.6, 2.6, 2.6) + 1.1 * strands * ((d > 5) & (d < 14)) + lip(d, 17, 2, 2.2) - 1.2 * (d > 19.4)
    trim('frame', 556, 22, panel, paint((.8, '#161314'), (5.2, '#746a66'), (14.6, '#5a5250'), (15.2, '#1c181a'), (19, '#8c7a62'), (22, '#0c0a0b')), worn=.35)
    # slice 8. Slots, bag and portrait: a stone edge and a dark step down to what lies in it.
    trim('rope', 80, 8, lambda d, a, X, Y: lip(d, 2.8, 2.6, 2.2) - 1.5 * (d > 5.6), paint((.6, '#100d0e'), (5.4, '#6e6260'), (8, '#0c0a0b')))
    trim('slot', 74, 5, lambda d, a, X, Y: .62 * lip(d / .62, 2.8, 2.6, 2.4) - 1.2 * (d > 3.6), paint((.5, '#100d0e'), (3.4, '#766a68'), (5, '#0c0a0b')))      # slice 5, the same but slimmer: worn gear, every slot with air around it
    # Buttons (rim, slice 14) and boards (board, slice 20: item info, messages) are cut from the same cloth as the window frame: its stone molding
    # and its thin lip, in the old gold of the spines, with a riveted gold plate on every corner, curved on the inside, its two arms ending in a point. s is the size, the edge itself is 8 * s wide.
    def cornered(name, T, s, stone, gold, long=13.5, bare=False):      # long: how far the plates reach, bare: none, for the tiny buttons
        N = 64 + 2 * T
        def leaf(X, Y, grow=0):                        # height of the corner plate, 0 where there is none
            if bare: return np.zeros(X.shape)
            u, v = np.minimum(X, N - X) / s, np.minimum(Y, N - Y) / s; m, c = np.minimum(u, v), 7.1 + 3.4
            inner = np.where((u < c) & (v < c), np.hypot(c - u, c - v) - 3.4, 7.1 - m); e = np.minimum(np.minimum(m - .7, inner), long - np.maximum(u, v) - np.abs(m - 3.9) * .75) + grow      # how far from the plate's edge
            return np.where(e > 0, .05 + 1.3 * np.clip(e / 1.3, 0, 1) + 1.9 * np.sqrt(np.clip(1 - ((u - 4.3) ** 2 + (v - 4.3) ** 2) / 1.9 ** 2, 0, 1)), 0)
        groove = lambda X, Y: np.abs(np.hypot(np.minimum(X, N - X) / s - 4.3, np.minimum(Y, N - Y) / s - 4.3) - 2.3) < .4
        flat = lambda d, a, X, Y: lip(d / s, 2.5, 1.9, 1.7) + lip(d / s, 5.9, 1.2, 1.5) - 1.2 * (d / s > 7.1)
        def height(d, a, X, Y): h = leaf(X, Y); return s * np.where(h > 0, .9 + h, np.where(leaf(X, Y, .8) > 0, -.6, flat(d, a, X, Y)))
        def bands(d, a, X, Y): c = paint((.7, '#0c0a0b'), (4.3, stone), (4.8, '#141012'), (7.1, gold), (99, '#0c0a0b'))(d / s, a, X, Y); c[leaf(X, Y, .8) > 0] = hexc('#0c0a0b'); on = leaf(X, Y) > 0; c[on] = hexc(gold); c[on & groove(X, Y)] *= .4; return c
        trim(name, N, T, height, bands, solid=lambda X, Y: (np.minimum(np.minimum(X, N - X), np.minimum(Y, N - Y)) < 8 * s) | (leaf(X, Y, .8) > 0))
    for name, stone, gold in () if 'fit' in WANT else (('rim', '#6e6460', '#ae8246'), ('rimhot', '#8a7e76', '#f0c478'), ('rimoff', '#484042', '#4e4644')):
        cornered(name, 14, 1, stone, gold); cornered(name.replace('rim', 'wee'), 8, 1, stone, gold, bare=True)
        if name != 'rimoff': cornered(name.replace('rim', 'slim'), 10, .7, stone, gold)      # the low buttons of the top bar
    cornered('board', 20, 1.4, '#746a66', '#ae8246')
    # Where a carried item would go, slice 12: a metal bar with a strip of glass let into it and a cut stone in a claw setting on every corner.
    # fitok: old gold and emerald, a small gold stud in the middle of the sides. fitno: black iron and ruby, thorns pointing at the item.
    def setting(name, metal, glass, stone, thorns, T=12):
        N, P = 64 + 2 * T, 32; at = 5.2
        def where(X, Y): dx, dy = X - np.where(X < N / 2, at, N - at), Y - np.where(Y < N / 2, at, N - at); return dx, dy, np.hypot(dx, dy)
        mid = lambda a: np.abs((a + P / 2) % P - P / 2)            # how far from the next stud or thorn
        def spike(d, a): return np.where((a < 0) | (a > 64), -1, np.where(d > 4.6, (11.8 - d) * .55 - mid(a), -1) if thorns else 3.2 - np.abs(d - 3.6) - mid(a) * .7)      # none in the corner pieces, they would be cut in half
        def height(d, a, X, Y):
            dx, dy, r = where(X, Y); h = lip(d, 1.9, 1.2, 1.5) + lip(d, 5.6, 1.1, 1.3) + .7 * lip(d, 3.7, .9, .9); e = spike(d, a); h = np.where(e > 0, 1.2 + 1.2 * np.minimum(e, 1.2), h)
            t = np.arctan2(np.abs(dy), np.abs(dx)); claw = np.abs(np.sin(2 * t)) < .32
            return np.where(r < 5.2, np.where(r < 3.1, 2 + 2.2 * np.sqrt(np.clip(1 - (r / 3.3) ** 2, 0, 1)), 1.4 + 1.7 * np.sqrt(np.clip(1 - ((r - 4.1) / 1.1) ** 2, 0, 1)) + claw * .5), h)
        def bands(d, a, X, Y):
            dx, dy, r = where(X, Y); c = paint((.7, '#0c0a0b'), (2.9, metal), (4.6, glass), (6.7, metal), (99, '#0c0a0b'))(d, a, X, Y)
            e = spike(d, a); c[(e > -.7) & (d > .7)] = hexc('#0c0a0b'); c[e > 0] = hexc(metal)
            c[r < 5.2] = hexc('#0c0a0b'); c[r < 4.9] = hexc(metal); c[r < 3.2] = hexc('#0c0a0b'); g = r < 2.9; k = np.clip(.75 + (dx + dy) * .16, .35, 1.4); c[g] = np.clip(hexc(stone) * k[g][..., None], 0, 1)      # glass is lit from behind: brighter away from the light
            c[np.hypot(dx + 1.1, dy + 1.1) < .75] = hexc('#ffffff'); return c
        trim(name, N, T, height, bands, dither=.01, worn=.15, solid=lambda X, Y: (np.minimum(np.minimum(X, N - X), np.minimum(Y, N - Y)) < 7.2) | (where(X, Y)[2] < 5.2) | (spike(np.minimum(np.minimum(X, N - X), np.minimum(Y, N - Y)), np.where(np.minimum(X, N - X) < np.minimum(Y, N - Y), Y, X) - T) > -.7))
    setting('fitok', '#c89a56', '#23683a', '#46b45e', False); setting('fitno', '#84767a', '#a83034', '#f04444', True)
def tiles():
    # Walls and plates stay calm: wide soft patches, fine grit, a rare crack. Post processing adds a fifth more contrast on top.
    n = 512; grit = fbm(n, 1.0, 3, 12) - .5; big = fbm(n, 2.8, 4, 2); h = big * 16 + grit * .8 - cracks(n, 5, .006) * 1.6
    save('t_slab', quantize(lit(h, mix('#2c292a', '#443f40', big * .5 + fbm(n, 2.4, 6, 2) * .5), .23, .02), .035))                     # dark wall stone
    n = 256; grit = fbm(n, 1.0, 3, 8) - .5; h = fbm(n, 2.8, 4, 2) * 8 + grit * 1.1
    save('t_plate', quantize(lit(h, mix('#443b3c', '#5e5250', fbm(n, 2.4, 16, 2)), .3, .03), .03))            # buttons
    save('t_board', quantize(lit(h, mix('#2c2627', '#3e3535', fbm(n, 2.6, 17, 2)), .22, .02), .03))           # item info and messages
    save('t_plateoff', quantize(lit(h, mix('#1c191a', '#2a2526', fbm(n, 2.4, 16, 2)), .3, .03), .03))
    save('t_ember', quantize(lit(h, mix('#5a2622', '#86382c', fbm(n, 2.6, 21, 2)), .2, .03), .05))
    # recessed cells, all shown at double size, in the bag and in the dev panel.
    # The bag lies under the post processing, whose contrast eats dark stone, so its cells start out that much lighter.
    for name, c in (('t_bag12', 12), ('t_bag16', 16), ('t_bag20', 20)):      # t_bag12: low windows
        m = c * 8; Y, X = np.mgrid[:m, :m]; u, v = X % c, Y % c; e = np.minimum(np.minimum(u, c - 1 - u), np.minimum(v, c - 1 - v)); s = round(c * .14)
        g = fbm(m, 1.2, 50, 6) - .5; h = np.where(e < 1, 5, 0) + g * 3 + (fbm(m, 2.4, 51, 3) - .5) * 6
        L = lit(h, mix('#1c181a', '#332c2e', fbm(m, 2, 52, 2)), .4, .12); L *= np.where((u < s) | (v < s), .62, 1)[..., None]; L = np.where((e < 1)[..., None], L * 1.5 + .03, L)
        save(name, quantize((L + .1) / 1.2, .045))
    # an old page: slice 32, burnt and torn around the edge
    n = 320; wrap = lambda a: np.pad(a, 32, 'wrap')       # the middle 256 repeat
    fib = wrap(fbm(256, 1.7, 60, 5)) - .5; wr = wrap(fbm(256, 2.9, 61, 2)); cr = wrap(cracks(256, 62, .008, 3))
    Y, X = np.mgrid[:n, :n]; e = np.minimum(np.minimum(X, n - 1 - X), np.minimum(Y, n - 1 - Y)) + (wrap(fbm(256, 3.2, 63, 4)) - .5) * 20
    col = mix('#a88c68', '#ba9c76', np.clip(wr * 1.1, 0, 1)); col *= (1 - .06 * np.clip((wrap(fbm(256, 2.6, 64, 2)) - .55) * 5, 0, 1))[..., None]
    col *= np.clip(.25 + e / 26, .12, 1)[..., None] ** np.array([.8, 1.1, 1.4]); h = wr * 9 + fib * 2 - cr * 1.5 - 5 * np.exp(-((e - 6) / 2.5) ** 2)
    save('t_page', quantize(lit(h, col, .06, .01, .6), .05), e > 6)
    print('TILES done')
# The ground: old paving half lost in dirt, made flat as a height map and then looked at from 30 degrees up and 45 around,
# so every slab shows its front edges. One lap of the map (n) is one tile, n wide and n / 2 high.
def floor():
    n, cells = 768, 7; r = np.random.default_rng(3); Y, X = np.mgrid[:n, :n]; best = np.full((n, n), 1e9); sec = best.copy(); own = np.zeros((n, n), int); C = n / cells
    soft = lambda beta, seed, low, s: blurp(fbm(n, beta, seed, low), s) - .5
    warp = soft(2.6, 31, 2, 3) * 26 + soft(2, 30, 14, 2) * 14; warp2 = soft(2.6, 32, 2, 3) * 26 + soft(2, 29, 14, 2) * 14; k = 0
    around = lambda a: (a + n / 2) % n - n / 2; at = []
    for i in range(cells):
        for j in range(cells):
            cx, cy = (j + .5 * (i % 2) + r.uniform(-.1, .1)) * C, (i + r.uniform(-.1, .1)) * C; at.append((cx, cy))
            d = np.maximum(np.abs(around(X + warp - cx)), np.abs(around(Y + warp2 - cy)) * 1.02)
            closer = d < best; sec = np.where(closer, best, np.minimum(sec, d)); own = np.where(closer, k, own); best = np.minimum(best, d); k += 1
    at = np.array(at)[own]; gap = np.clip((sec - best - 5) / 9, 0, 1); tone = r.uniform(0, 1, k)[own]; tilt = r.uniform(-.045, .045, (k, 2))[own]
    grit = soft(1.4, 33, 10, 1); rough = soft(2.4, 34, 5, 2)
    stone = 5 + r.uniform(-2.5, 2.5, k)[own] + np.sqrt(gap) * 9 + around(X - at[..., 0]) * tilt[..., 0] + around(Y - at[..., 1]) * tilt[..., 1] + rough * 9 + grit * 2.5 - blurp(cracks(n, 35, .008), .8) * 5
    stone = np.where(gap > .02, stone, 0); lost = np.clip((blurp(fbm(n, 3.2, 44, 1), 4) - .54) * 5, -.5, 1)              # where the dirt has won
    clod = np.maximum(soft(1.8, 45, 20, 1.6), 0) * 14
    dirt = 4 + lost * 13 + soft(2.6, 46, 3, 4) * 14 + grit * 3 + clod; h = np.maximum(stone, dirt); on = np.clip((stone - dirt) / 2 + .3, 0, 1)
    peb = np.zeros((n, n));
    for _ in range(420):
        x, y, q = r.integers(0, n), r.integers(0, n), r.uniform(2, 4.5) if r.random() < .85 else r.uniform(5, 9)
        if on[y, x] > .3 and r.random() < .75: continue
        m = int(q) + 1; gy, gx = np.mgrid[-m:m + 1, -m:m + 1]; b = q * .9 * np.sqrt(np.maximum(1 - (gx ** 2 + gy ** 2 * 1.3) / q ** 2, 0)); ix = np.ix_((y + np.arange(-m, m + 1)) % n, (x + np.arange(-m, m + 1)) % n)
        up = b > 0; h[ix] = np.where(up, h[y, x] + b, h[ix]); peb[ix] = np.where(up, r.uniform(.4, 1), peb[ix])
    col = mix('#4e4644', '#8c7e74', np.clip(tone * .6 + fbm(n, 2, 36, 2) * .45, 0, 1)); moss = np.clip((fbm(n, 2.3, 37, 3) - .58) * 6, 0, 1)[..., None] * .5; col = col * (1 - moss) + hexc('#4a5a34') * moss
    soil = mix('#33241a', '#6a4e36', np.clip(fbm(n, 1.8, 47, 3) * 1.1 + clod * .05, 0, 1)); col = soil * (1 - on[..., None]) + col * on[..., None]
    col = np.where(peb[..., None] > 0, hexc('#8a8078') * peb[..., None], col)
    blood = np.clip((fbm(n, 3.2, 41, 2) - .77) * 9, 0, 1)[..., None]; col = col * (1 - blood * .75) + hexc('#5a1014') * blood * .75
    # light from behind on the left
    gu, gv = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2
    l = np.clip((gu * .72 - gv * .2 + .66) / np.sqrt(gu ** 2 + gv ** 2 + 1), 0, 2); o = np.clip(1 - .075 * np.maximum(blurp(h, 5) - h, 0) - .03 * np.maximum(blurp(h, 14) - h, 0), .12, 1.1)
    c = np.clip(col * (.3 + l * 1.0)[..., None] * o[..., None], 0, 1)
    # the view: from the highest level down, the first thing a pixel's line of sight runs into
    q = 3; W, H = n * q, n // 2 * q; sy, sx = np.mgrid[:H, :W]; sx, sy = (sx + .5) / q, (sy + .5) / q; out = np.zeros((H, W, 3)); todo = np.ones((H, W), bool)
    for t in np.arange(math.ceil(h.max()), math.floor(h.min()) - 1, -.5):
        y = sy + t * .61; u, v = np.floor(sx + 2 * y).astype(int) % n, np.floor(2 * y - sx).astype(int) % n; hit = todo & (h[v, u] >= t); out[hit] = c[v[hit], u[hit]]; todo &= ~hit
    save('t_floor', quantize(out.reshape(n // 2, q, n, q, 3).mean((1, 3)), .06)); print('FLOOR done', round(float(h.min()), 1), round(float(h.max()), 1))

_f = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'loot.py'); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))
for _n in ('wear.py', 'arms.py', 'blades.py', 'more.py', 'pantry.py', 'junk.py', 'guts.py', 'armory.py', 'library.py', 'shields.py', 'cubes.py', 'cubes2.py', 'dolls.py', 'skulls_more.py', 'redo.py'): _f = os.path.join(ROOT, 'tools', _n); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))
for _g in ('gem', 'coin', 'vial', 'mat'):     # one group at a time, "loot" for all; they can be rendered side by side
    if not WANT or 'loot' in WANT or 'loot_' + _g in WANT: sheet({k: v for k, v in LOOT.items() if k.startswith(f'l_{_g}_')}, 'loot_' + _g, .035, lambda k: .5)
LAVA = dict(globals()); LAVA['HOME'] = globals()      # molten.py sculpts with the first part of mobs.py. Names there clash with dolls.py, so both run in a set of names of their own
_f = os.path.join(ROOT, 'tools', 'mobs.py'); exec(compile(open(_f, encoding='utf-8').read().split('# ---------------------------------------------------------------- the monsters')[0], _f, 'exec'), LAVA)
_f = os.path.join(ROOT, 'tools', 'molten.py'); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'), LAVA); globals().update({k: v for k, v in LAVA.items() if k[0] == 'V' and k != 'Vector'})
if 'lava' in WANT: sheet({k: WEAR[k] for k in VHOT if len(WANT) < 3 or not any(w in VHOT for w in WANT) or k in WANT}, 'wear_lava', .045, lambda k: .5 if WEAR[k][0] == WEAR[k][1] == 32 else 1, 400)      # "-- lava", or "-- lava l_metal_hellforged" for some of them
_all = {**LOOT, **WEAR}; _some = {k: v for k, v in _all.items() if 'lava' not in WANT and (k in WANT or 'redo' in WANT and k in REDO)}      # "-- l_cube_heart_casket": just those, or "-- redo" for all in redo.py. obj/raw_wear_some.png is three times the size
def keep_old(names):      # the first picture of something that is drawn again goes to obj/before, for the before and after page of the self test (test.html#changes)
    os.makedirs(os.path.join(OBJ, 'before'), exist_ok=True)
    for k in names:
        a, b = os.path.join(ART, k + '.png'), os.path.join(OBJ, 'before', k + '.png')
        if os.path.exists(a) and not os.path.exists(b): open(b, 'wb').write(open(a, 'rb').read())
if _some: keep_old(_some); sheet(_some, 'wear_some', .045, lambda k: .5 if _all[k][0] == _all[k][1] == 32 else 1, 640 if len(_some) > 12 else 400)
for _g in CELLS:                  # one group at a time, "wear" for all
    if not WANT or 'wear' in WANT or 'wear_' + _g in WANT:
        for _p in os.listdir(ART):                                        # pictures of things that are no longer made
            if _p.startswith(f'l_{_g}_') and _p[:-4] not in WEAR and _p[:-4] not in LOOT: os.remove(os.path.join(ART, _p))
        sheet({k: v for k, v in WEAR.items() if k.startswith(f'l_{_g}_')}, 'wear_' + _g, .045, lambda k: .5 if WEAR[k][0] == WEAR[k][1] == 32 else 1, 640)
if 'skulls' in WANT:              # just to look at while sculpting, big and at the sizes the game uses. Goes to obj/
    keep, ART = ART, OBJ
    look = {'look_a': (300, 330, lambda: skull('oldbone', s=4.6, bold=False)), 'look_b': (300, 330, lambda: skull('bone', s=4.6, turn=-35, gape=14, bold=False)), 'look_c': (300, 330, lambda: skull('steel', s=4.6, bold=False)), 'look_d': (200, 220, lambda: skull('bone', s=3, bold=True))}
    for i, (m, s) in enumerate((('oldbone', 1.3), ('bone', .98), ('bone', .62), ('gold', .5), ('blackiron', .5), ('bone', .5), ('bone', .32), ('iron', .32), ('oldbone', .3), ('gold', .26))): look[f'look{i}'] = (int(s * 64) + 8, int(s * 68) + 8, lambda m=m, s=s: skull(m, s=s))
    sheet(look, 'skulls', .05, lambda k: 1); ART = keep
if not WANT or 'items' in WANT: sheet(ITEMS, 'items', .035, lambda k: .5 if ITEMS[k][0] == 32 else 1)
isbox = lambda k: k.startswith(('chest', 'small'))
_f = os.path.join(ROOT, 'tools', 'chests_more.py'); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))
for _n in ('mobs.py', 'mobs2.py', 'boss.py', 'skeletons.py', 'insects.py', 'plants.py', 'mimic.py'): _f = os.path.join(ROOT, 'tools', _n); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))
if not WANT or 'chests' in WANT: sheet({k: v for k, v in UI.items() if isbox(k)}, 'chests', .06, lambda k: 1)      # after the monsters, one of them is a chest
_some = {k: v for k, v in UI.items() if isbox(k) and 'chest_' + k.split('_')[-1] in WANT}      # "-- chest_coffin chest_mimic": just those, much quicker
if _some and 'close' in WANT: keep, ART, SS = (ART, SS), OBJ, 8; sheet({k: v for k, v in _some.items() if k.startswith('chest')}, 'chests_close', .06, lambda k: 1, 384); ART, SS = keep; _some = {}      # "-- close chest_mimic": big, only to look at
if _some: sheet(_some, 'chests_some', .06, lambda k: 1)
_f = os.path.join(ROOT, 'tools', 'avatar.py'); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))      # you and what you wear
if not WANT or 'mobs' in WANT: sheet(MOBS, 'mobs', .05, lambda k: 1, 1000)
_some = {k: v for k, v in MOBS.items() if 'mob_' + k.split('_')[1] in WANT or 'skeletons' in WANT and k.split('_')[1] in SKELETONS or 'insects' in WANT and k.split('_')[1] in INSECTS or 'plants' in WANT and k.split('_')[1] in PLANTS}      # "-- mob_ghoul mob_troll": just those, "-- skeletons", "-- insects", "-- plants": that category
if 'close' in WANT:               # "-- close mob_lich mob_king": only to check hands and grips, very big, three in a row. Goes to obj/raw_mobs_close.png, the game's art stays as it is
    keep, ART, SS = (ART, SS), OBJ, 5; sheet({k: v for k, v in _some.items() if k.startswith('mob')}, 'mobs_close', .05, lambda k: 1, 384); ART, SS = keep; _some = {}
if _some: keep_old(k for k in _some if k.startswith('mob')); sheet(_some, 'mobs_some', .05, lambda k: 1, 640)
if not WANT or 'frame' in WANT or 'tiles' in WANT or 'fit' in WANT: trims()
if 'tower' in WANT: sheet({k: v for k, v in UI.items() if k.startswith(('maw', 'pelvis', 'vert'))}, 'tower', .06, lambda k: SMALL.get(k, 1))      # just the chest tower's bones
if 'pelvis' in WANT: sheet({k: UI[k] for k in ('pelvis', 'pelvissmall')}, 'pelvis', .06, lambda k: SMALL.get(k, 1))      # just its bottom end
if 'nodes' in WANT: sheet({k: v for k, v in UI.items() if k.startswith('node')}, 'nodes', .05, lambda k: 1, 400)      # just the places on the world map
if 'crest' in WANT: sheet({'crest': UI['crest']}, 'crest', .06, lambda k: 1)      # just the inventory's skull
if 'tabs' in WANT: sheet({k: v for k, v in UI.items() if k.startswith('tab')}, 'tabs', .05, lambda k: 1, 400)      # just the bag's tabs
if 'garg' in WANT:sheet({k: v for k, v in UI.items() if k.startswith('garg')}, 'garg', .06, lambda k: SMALL.get(k, 1))      # just the gargoyle
if not WANT or 'ui' in WANT: sheet({k: v for k, v in UI.items() if not isbox(k) and k not in ('reaper', 'reaperbare', 'reaperhead')}, 'ui', .06, lambda k: SMALL.get(k, 1))
if not WANT or 'props' in WANT: sheet(PROPS, 'props', .06, lambda k: 1)
for _n in ('maps.py', 'scenery.py', 'scenery2.py'): _f = os.path.join(ROOT, 'tools', _n); exec(compile(open(_f, encoding='utf-8').read(), _f, 'exec'))      # the other maps
if not WANT or 'tiles' in WANT: tiles()
if not WANT or 'tiles' in WANT or 'floor' in WANT: floor()
