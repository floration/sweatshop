# Clay that was really handled: a seamless height map of many faint, overlapping finger presses with skin grain between them.
# Not a stamp: loops, arches, side-of-the-finger arcs and only now and then a whorl, all sizes and directions, pressed unevenly, newer ones wiping out older ones.
#   import fingerprints as F; F.exr(path)              float height map for Blender, made once
#   F.node(node_tree, position_socket, path, offset)   box-projected texture node, plug its Color into a Bump
#   F.gray(n)                                          n x n array, 0..1, for shaders
# Everything is in clay units: a figure is about 1.5 tall, the map covers SIZE units and one ridge is about RIDGE wide.
import os
import numpy as np
SIZE, RIDGE, N, VERSION = 3.0, .027, 3072, 2
_cache = {}

def height(seed=7, count=115):
    if seed in _cache: return _cache[seed]
    rng = np.random.default_rng(seed); px = N / SIZE; fy = np.fft.fftfreq(N, 1 / px)[:, None]; fx = np.fft.rfftfreq(N, 1 / px)[None]; fr = np.sqrt(fx * fx + fy * fy).astype(np.float32)
    def noise(wave, wide=.5): r = np.fft.irfft2(np.fft.rfft2(rng.standard_normal((N, N)).astype(np.float32)) * np.exp(-((fr * wave - 1) / wide) ** 2), s=(N, N)); return (r / r.std()).astype(np.float32)
    warp, slow, pore = noise(.22, .7), noise(.10), noise(.016); skin = noise(.034) * .55 + noise(.019) * .35
    H = skin * (.17 + .08 * np.clip(slow, -1, 1)); D = np.zeros((N, N), np.float32)
    for i in range(count):
        a = rng.uniform(.085, .19); b = a * rng.uniform(1.15, 1.6); sp = RIDGE * rng.uniform(.82, 1.22); R = int(b * 1.15 * px); cx, cy = rng.integers(0, N, 2); ix, iy = (np.arange(-R, R) + cx) % N, (np.arange(-R, R) + cy) % N; W = np.ix_(iy, ix)
        X, Y = np.meshgrid(np.arange(-R, R) / px, np.arange(-R, R) / px); t = rng.uniform(0, 2 * np.pi); u, v = X * np.cos(t) + Y * np.sin(t), -X * np.sin(t) + Y * np.cos(t); w = warp[W]
        kind = rng.choice(4, p=(.38, .27, .26, .09)); ku, kv = u - rng.uniform(-.3, .3) * a, v - rng.uniform(-.35, .25) * b; el = rng.uniform(.6, .85)
        if kind == 0: lean = ku + kv * rng.uniform(-.35, .35); ph = np.where(kv > 0, np.abs(lean), np.hypot(lean, kv * el))                    # loop: ridges run in, turn around and run out
        elif kind == 1: ph = kv + rng.uniform(.25, .65) * a * np.exp(-(ku / (a * rng.uniform(.4, .75))) ** 2)                                  # arch
        elif kind == 2: q = rng.uniform(1.3, 3.0) * a; g = rng.uniform(0, 2 * np.pi); ph = np.hypot(u - np.cos(g) * q, (v - np.sin(g) * q) * el)      # only the side of the finger touched
        else: ph = np.hypot(ku, kv * el) + np.arctan2(kv, ku) / (2 * np.pi) * sp * rng.choice((-1, 1, 2))                                      # whorl
        ridge = np.tanh(1.5 * np.sin(2 * np.pi * (ph + w * .30 * sp + slow[W] * .10 * sp) / sp)) * np.clip(.72 + .30 * slow[W] + .22 * pore[W], 0, 1.15)
        e = np.sqrt((u / a) ** 2 + (v / b) ** 2) + w * .055; soft = rng.uniform(.06, .45); m = np.clip((1 - e) / soft, 0, 1); m = m * m * (3 - 2 * m)
        g = rng.uniform(0, 2 * np.pi); lean = np.clip(rng.uniform(.45, 1.0) + rng.uniform(.3, .9) * (u / a * np.cos(g) + v / b * np.sin(g)), 0, 1); s = rng.uniform(.25, 1.0) ** 1.3      # pressed harder on one side
        H[W] = H[W] * (1 - .88 * m * lean) + ridge * m * lean * s; D[W] = D[W] * (1 - .6 * m) - m * lean * rng.uniform(.5, 3.2)
    _cache[seed] = (H + D).astype(np.float32); return _cache[seed]

def exr(path):
    import bpy
    p = f'{path}_{VERSION}.exr'
    if not os.path.exists(p):
        h = height(); os.makedirs(os.path.dirname(p), exist_ok=True); im = bpy.data.images.new('prints', N, N, float_buffer=True); im.colorspace_settings.name = 'Non-Color'; q = np.ones((N, N, 4), np.float32); q[..., :3] = (h[..., None] + 8) / 16; im.pixels.foreach_set(q.ravel()); im.filepath_raw = p; im.file_format = 'OPEN_EXR'; im.save(); bpy.data.images.remove(im); print('WROTE', p, flush=True)
    return p

def node(tree, position, path, offset=(0, 0, 0), scale=1.0):       # height 1 in the map = 16 ridges, so a Bump Distance of 16 * ridge height. Never rotate it: box projection picks its side from the surface, and turned coordinates smear
    import bpy
    N_, L = tree.nodes, tree.links; m = N_.new('ShaderNodeMapping'); m.inputs['Location'].default_value = offset; m.inputs['Scale'].default_value = (1 / (SIZE * scale),) * 3; L.new(position, m.inputs['Vector'])
    t = N_.new('ShaderNodeTexImage'); im = bpy.data.images.load(exr(path), check_existing=True); im.colorspace_settings.name = 'Non-Color'; t.image = im; t.projection = 'BOX'; t.projection_blend = .3; t.interpolation = 'Cubic'; L.new(m.outputs[0], t.inputs['Vector']); return t

def gray(n=1024):
    h = height(); k = N // n; h = h.reshape(n, k, n, k).mean((1, 3)); return np.clip(h / 9 + .68, 0, 1)
