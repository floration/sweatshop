# The two leather mats on the table (tools/table.py puts them there). Each is a thick hide of its own that lies on the planks: two
# panels, the far one lapped over the near one, saddle stitched with waxed thread. Every stitch is a real twisted cord that comes
# up out of one punched hole and goes down the next.
from clay import *
from props import sheet

INSET, PITCH, LONG, THICK = .078, .158, .118, .0165       # stitch line from the edge, hole to hole, how much of that is thread, radius
smooth = lambda a, b, v: (lambda t: t * t * (3 - 2 * t))(np.clip((v - a) / (b - a), 0, 1))
def inside(X, Y, box, r=.17):                          # distance to the edge of a rounded rectangle, positive inside
    x0, x1, y0, y1 = box; a = np.abs(X - (x0 + x1) / 2) - (x1 - x0) / 2 + r; b = np.abs(Y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
    return r - np.hypot(np.maximum(a, 0), np.maximum(b, 0)) - np.minimum(np.maximum(a, b), 0)
def warp(P, seed):                                     # nobody cuts a hide dead straight
    q = np.stack([P[:, 0], P[:, 1], np.full(len(P), seed * 3.1)], 1); return P + np.stack([noise(q, .11, 0), noise(q, .11, 1)], 1) * .011

def hide():
    m = bpy.data.materials.new('hide'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    def node(t, **k):
        n = N.new('ShaderNode' + t)
        for a, v in k.items():
            if hasattr(n, a): setattr(n, a, v)
            else: n.inputs[a.replace('_', ' ')].default_value = v
        return n
    c = node('Attribute', attribute_name='Col'); co = node('TexCoord'); O = co.outputs['Object']
    # pebbles: cells of uneven size, pushed around a little so that they are not a net
    nz = node('TexNoise', Scale=9.); L.new(O, nz.inputs['Vector']); mv = node('VectorMath', operation='MULTIPLY_ADD'); L.new(nz.outputs['Color'], mv.inputs[0]); mv.inputs[1].default_value = (.05, .05, .05); L.new(O, mv.inputs[2])
    big = node('TexVoronoi', feature='DISTANCE_TO_EDGE', Scale=21.); L.new(mv.outputs[0], big.inputs['Vector']); sm = node('TexVoronoi', feature='DISTANCE_TO_EDGE', Scale=47.); L.new(mv.outputs[0], sm.inputs['Vector'])
    r1 = node('MapRange', interpolation_type='SMOOTHSTEP'); r1.inputs['From Max'].default_value = .22; L.new(big.outputs['Distance'], r1.inputs['Value']); r2 = node('MapRange', interpolation_type='SMOOTHSTEP'); r2.inputs['From Max'].default_value = .25; L.new(sm.outputs['Distance'], r2.inputs['Value'])
    h = node('Math', operation='MULTIPLY_ADD'); L.new(r2.outputs[0], h.inputs[0]); h.inputs[1].default_value = .35; L.new(r1.outputs[0], h.inputs[2])
    gn = node('TexNoise', Scale=.9, Detail=3.); L.new(O, gn.inputs['Vector']); gm = node('MapRange'); gm.inputs['From Min'].default_value = .36; gm.inputs['From Max'].default_value = .64; gm.inputs['To Min'].default_value = .5; gm.inputs['To Max'].default_value = .85; L.new(gn.outputs[0], gm.inputs['Value'])
    b = node('Bump', Strength=.55, Distance=.009); L.new(gm.outputs[0], b.inputs['Strength']); L.new(h.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    pore = node('MapRange'); pore.inputs['From Max'].default_value = 1.2; pore.inputs['To Min'].default_value = .74; pore.inputs['To Max'].default_value = 1.05; L.new(h.outputs[0], pore.inputs['Value'])
    v = node('VectorMath', operation='SCALE'); L.new(c.outputs['Color'], v.inputs[0]); L.new(pore.outputs[0], v.inputs['Scale']); L.new(v.outputs[0], p.inputs['Base Color'])
    pol = node('TexNoise', Scale=1.3, Detail=5.); L.new(O, pol.inputs['Vector']); ro = node('MapRange'); ro.inputs['From Min'].default_value = .3; ro.inputs['From Max'].default_value = .7; ro.inputs['To Min'].default_value = .45; ro.inputs['To Max'].default_value = .56; L.new(pol.outputs[0], ro.inputs['Value'])
    rr = node('Math', operation='ADD'); L.new(ro.outputs[0], rr.inputs[0]); L.new(c.outputs['Alpha'], rr.inputs[1]); L.new(rr.outputs[0], p.inputs['Roughness']); p.inputs['Specular IOR Level'].default_value = .5; return m
def cord():
    m = bpy.data.materials.new('cord'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); c = N.new('ShaderNodeAttribute'); c.attribute_name = 'Col'; L.new(c.outputs['Color'], p.inputs['Base Color']); p.inputs['Roughness'].default_value = .55; return m

def path(box, r):                                      # around a rounded rectangle: s -> point and direction
    x0, x1, y0, y1 = box; P = []
    for cx, cy, a0 in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270)): P += [(cx + r * math.cos(math.radians(a0 + a)), cy + r * math.sin(math.radians(a0 + a))) for a in range(0, 91, 6)]
    return np.array(P + P[:1])
def stitches(P, seed):                                 # along a line of points: a list of (centerline points), all the same spacing
    l = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(P, axis=0).T))]); n = round(l[-1] / PITCH); pitch = l[-1] / n; q = random.Random(seed); out = []; t = np.linspace(0, 1, 21)
    for i in range(n):
        s = (i + .5) * pitch + (t - .5) * LONG * pitch / PITCH + q.uniform(-.004, .004); A = np.stack([np.interp(s, l, P[:, 0]), np.interp(s, l, P[:, 1])], 1); d = A[-1] - A[0]; d /= np.hypot(*d); out.append(A + np.outer((t - .5) * .026 + q.uniform(-.002, .002), (-d[1], d[0])))
    return out

def mat(box, lap, col, thread, seed):                  # lap: y where the far panel ends on top of the near one
    x0, x1, y0, y1 = box; st = .016 if DRAFT else .0072; m = .05; xs = np.arange(x0 - m, x1 + m, st); ys = np.arange(y1 + m, y0 - m, -st); x, y = np.meshgrid(xs, ys); X, Y = x.ravel(), y.ravel(); p = np.stack([X, Y, np.full(X.size, seed * 5.3)], 1); d = inside(X, Y, box); far = smooth(lap - .007, lap + .007, Y)
    n1, n2, n3 = noise(p, .16), noise(p, .45, 1), noise(p, .3, 2)
    z = .072 + .006 * n1 + .0025 * n2 + .017 * far - .03 * np.exp(-np.maximum(d, 0) / .016)       # thick, with the cut edge rounded off
    w = noise(p + .1 * n3[:, None] * (1, 1, 0), .33, 1, (.6, 1.3, 1)); fold = np.exp(-(w / .05) ** 2) * np.clip(n3 * .9, 0, 1) * smooth(.12, .3, d); z -= .011 * fold - .005 * np.exp(-((w - .16) / .09) ** 2) * np.clip(n3 * .9, 0, 1)                          # a few soft folds from being rolled up
    seam = Y - lap - .05; dl = np.abs(d - INSET); ds = np.where(d > INSET + .02, np.abs(seam), 9); run = np.minimum(dl, ds); z -= .010 * np.exp(-(run / .026) ** 2)               # the thread lies in a groove
    z -= .006 * np.exp(-((d - INSET - .05) / .008) ** 2)       # and one line pressed next to it with a bone
    c = np.array(lin(col)) * (1 + .13 * n1 + .10 * n2 + .10 * n3)[:, None]; rub = np.clip(noise(p, .1, 2) * .5 + .1, 0, 1) * smooth(.1, .8, d); c = c * (1 + .4 * rub)[:, None] * (.62 + .38 * smooth(0, .55, d))[:, None] + rub[:, None] * np.array((.008, .006, .004)); q = random.Random(seed * 7); sc = 0 * X
    for _ in range(26):                                # scratches, from years of forks and claws
        a, l = q.gauss(0, .5) + (math.pi if q.random() < .5 else 0), q.uniform(.15, .9); u, v = X - q.uniform(x0, x1), Y - q.uniform(y0, y1); s = (u * math.cos(a) + v * math.sin(a)) / l; e = v * math.cos(a) - u * math.sin(a) - q.uniform(-.06, .06) * s * s; sc = np.maximum(sc, np.exp(-(e / .0065) ** 2) * np.clip(1 - s * s, 0, 1) * q.uniform(.25, .9))
    sc = sc * (d > .14); z -= .004 * sc; c = c * (1 + .7 * sc)[:, None] + sc[:, None] * np.array((.014, .010, .007))
    dark = 1 - .55 * np.exp(-np.maximum(d, 0) / .02) - .22 * np.exp(-(run / .035) ** 2) - .38 * fold - .3 * np.exp(-((d - INSET - .05) / .009) ** 2) - .5 * np.exp(-((Y - lap + .004) / .012) ** 2) * (d > 0); c = c * np.clip(dark, .15, 2)[:, None]
    Z = z.reshape(x.shape); C = c.reshape(*x.shape, 3); lines = stitches(path((x0 + INSET, x1 - INSET, y0 + INSET, y1 - INSET), .17 - INSET), seed) + stitches(np.array([(x0 + INSET + .07, lap + .05), (x1 - INSET - .07, lap + .05)]), seed + 1)
    at = lambda q: Z[int(round((ys[0] - q[1]) / st)), int(round((q[0] - xs[0]) / st))]; high = [np.linspace(at(A[0]), at(A[-1]), len(A)) for A in lines]
    for A in lines:                                    # holes, with the leather pulled down around them
        for q in (A[0], A[-1]):
            i, j = int(round((ys[0] - q[1]) / st)), int(round((q[0] - xs[0]) / st)); k = int(.08 / st); S = slice(i - k, i + k + 1), slice(j - k, j + k + 1); r = np.hypot(x[S] - q[0], y[S] - q[1]); Z[S] -= .007 * np.exp(-(r / .035) ** 2) + .02 * np.exp(-(r / .015) ** 2); C[S] *= (1 - .75 * np.exp(-(r / .019) ** 2))[..., None]
    out = np.maximum(-d, 0).reshape(x.shape); Z = np.maximum(Z - out * 9, -.16); W2 = warp(np.stack([X, Y], 1), seed); o = sheet(W2[:, 0].reshape(x.shape), W2[:, 1].reshape(x.shape), Z, np.clip(C, 0, 1), .12 * np.exp(-np.maximum(d, 0) / .03), name='mat'); o.data.materials.clear(); o.data.materials.append(bpy.data.materials.get('hide') or hide())
    # the thread: three strands twisted together
    na, q = 18, random.Random(seed + 5); V, F, K = [], [], []; th = np.arange(na) * 2 * math.pi / na; base = np.array(lin(thread))
    for A, h in zip(lines, high):
        t = np.linspace(0, 1, len(A)); up = h + .004 + .017 * (1 - np.abs(2 * t - 1) ** 5) - .03 * np.abs(2 * t - 1) ** 9; A = warp(A, seed); P = np.column_stack([A, up]); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; S = np.cross(T, (0, 0, 1)); S /= np.linalg.norm(S, axis=1)[:, None]; U = np.cross(S, T)
        ph = q.uniform(0, 6); lob = np.abs(np.cos(1.5 * (th[None] - t[:, None] * 5.2 + ph))); R = THICK * q.uniform(.94, 1.06) * (.78 + .24 * lob); n0 = sum(map(len, V)); G = P[:, None] + R[..., None] * (np.cos(th)[None, :, None] * S[:, None] + np.sin(th)[None, :, None] * U[:, None] * .9)
        V.append(G.reshape(-1, 3)); K.append((base * q.uniform(.86, 1.08) * (.4 + .65 * lob[..., None]) * (1 - .45 * np.abs(2 * t - 1) ** 8)[:, None, None]).reshape(-1, 3)); i = np.arange(len(A) - 1)[:, None] * na + n0; j = np.arange(na)[None]; j2 = (j + 1) % na; F.append(np.stack([i + j, i + j2, i + na + j2, i + na + j], -1).reshape(-1, 4))
    V, F, K = np.vstack(V), np.vstack(F), np.vstack(K); me = bpy.data.meshes.new('thread'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype(np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True)
    me.attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.hstack([np.clip(K, 0, 1), np.ones((len(K), 1))]).astype(np.float32).ravel()); me.materials.append(bpy.data.materials.get('cord') or cord()); bpy.context.scene.collection.objects.link(bpy.data.objects.new('thread', me)); print('MAT', len(X), 'STITCHES', len(lines), flush=True)
