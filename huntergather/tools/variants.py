# Five versions of style 2, the diorama. Same scene, made of different stuff:
#   2A CLAY   2B WOOL   2C TOY BOX   2D OLD EXHIBIT   2E AFTER HOURS
# styles.req: "final 2A 2B 2C 2D 2E" (or "draft 2C")
import bpy, sys, os, math, random
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as st
from styles import T, R, S, C, hexc, hx, mix, sst, noise, fbm, enc, blur, lum, W, H, SH, DRAFT, POND
from mathutils import Vector

WHICH = [a.upper() for a in st.args if a.upper() in ('2A', '2B', '2C', '2D', '2E')]
st.NAMES.update({'2A': 'CLAY', '2B': 'WOOL', '2C': 'TOY BOX', '2D': 'OLD EXHIBIT', '2E': 'AFTER HOURS'})
BASE = {k: v.copy() for k, v in C.items()}
ORIG = {k: getattr(st, k) for k in ('box', 'ball', 'tree', 'bush', 'flock', 'mesh', 'material', 'town')}
VAR = None

# ------------------------------------------------------------------ shapes
def soft_box(rad):
    def box(c, s, col, mid=None):
        h = np.array(s, float) / 2; r = min(rad, .45 * 2 * h.min()); V = []; F = []
        ax = [np.array([-a, -a + .3 * r, -a + .65 * r, -a + r, a - r, a - .65 * r, a - .3 * r, a]) for a in h]
        for d in range(3):
            u, v = (d + 1) % 3, (d + 2) % 3
            for sg in (-1, 1):
                b = len(V)
                for i in range(8):
                    for j in range(8):
                        p = np.zeros(3); p[d] = sg * h[d]; p[u] = ax[u][i]; p[v] = ax[v][j]
                        q = np.clip(p, -(h - r), h - r); w = p - q; V.append(q + w / np.linalg.norm(w) * r)
                for i in range(7):
                    for j in range(7):
                        f = (b + i * 8 + j, b + (i + 1) * 8 + j, b + (i + 1) * 8 + j + 1, b + i * 8 + j + 1); F.append(f if sg > 0 else f[::-1])
        V = np.round(np.array(V), 5); U, inv = np.unique(V, axis=0, return_inverse=True); inv = inv.ravel()
        st.B.add(U + np.array(c), [tuple(int(inv[k]) for k in f) for f in F], col, mid, True)
    return box

def toy_ball(c, r, col, n=28, amp=0, fr=1, sd=0, mid=None, colf=None, smooth=True):
    ORIG['ball'](c, r, col, n, amp * .5 if col is C['rock'] else (amp * .55 if n == 48 else 0), fr, sd, mid, colf, smooth)

def toy_tree(x, y, s=1, fruit=True, sd=0):
    B = st.B; z = float(st.height(x, y)); B.push(T(x, y, z - .05) @ S(s) @ R(sd * 47))
    st.lathe([(.2, 0), (.2, 1.6)], C['bark'], 24); st.lathe([(.44, 0), (.44, .1), (.4, .14)], C['wood'], 30)
    st.lathe([(.05, 1.25), (.75, 1.3), (1.12, 1.55), (1.3, 1.95), (1.33, 2.35), (1.2, 2.85), (.95, 3.25), (.6, 3.52), (.25, 3.64), (.02, 3.66)], C['leaf'] if sd % 2 else C['leaf2'], 48)
    for i in range(12):
        q = i * 2.4; zz = 1.75 + (i * .37 % 1) * 1.35; rr = np.interp(zz, [1.55, 1.95, 2.35, 2.85, 3.25], [1.12, 1.3, 1.33, 1.2, .95]); ORIG['ball']((rr * math.cos(q), rr * math.sin(q), zz), .14, C['apple'], 20)
    B.pop()

def lumpy(name):  # nothing made by hand is straight
    k = .026 if VAR == '2A' else .02
    for V in st.B.v:
        x, y, z = V.T.copy(); on = np.where(np.abs(y) < 40, k, 0) * (.35 if name == 'all' and STRIP else 1)
        V += np.stack([np.sin(z * 3.1 + y * 1.7) + np.sin(y * 4.3 + x), np.sin(x * 2.9 + z * 2.2) + np.sin(z * 4.7 + y), np.sin(x * 3.3 + y * 2.6)], 1) * (on * .5)[:, None]
    return ORIG['mesh'](name)

def wool_town():
    ORIG['town'](); B = st.B; B.group(7000)  # running stitch along the paths
    for q in st.PATHS:
        p = np.array(st.curve([(a, b, 0) for a, b in q], 60))[:, :2]; d = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))])
        for sd in (-1, 1):
            for a in np.arange(.1, d[-1] - .3, .34):
                g = []
                for t in (a, a + .1, a + .2):
                    c = np.array([np.interp(t, d, p[:, k]) for k in (0, 1)]); e = np.array([np.interp(t + .05, d, p[:, k]) for k in (0, 1)]) - c; e /= np.linalg.norm(e); c = c + sd * .5 * np.array([-e[1], e[0]])
                    g.append((c[0], c[1], float(st.height(c[0], c[1])) + (.03 if t == a + .1 else .0)))
                x, y = g[1][:2]; near = min(np.hypot(x - r[0], y - r[1]) for o in st.PATHS if o is not q for r in st.curve([(a_, b_, 0) for a_, b_ in o], 8))
                if near > .85 and y < 4 and np.hypot((x - POND[0]) / POND[2], (y - POND[1]) / POND[3]) > 1.36: st.tube(g, .026, C['white'], 6)
    B.group()

def night_town():
    ORIG['town'](); rnd = random.Random(8)
    for i in range(26):
        x, y = rnd.uniform(-9, 10), rnd.uniform(-6.5, 2); st.ball((x, y, float(st.height(x, y)) + rnd.uniform(.5, 2.2)), .032, C['lamp'], 10)

# ------------------------------------------------------------------ loose stuff scattered over the surfaces
STRIP = False
def scatter(ob, strip):
    rng = np.random.default_rng(4); keep = st.B; me = ob.data; me.calc_loop_triangles(); nt = len(me.loop_triangles)
    tri = np.empty(nt * 3, int); me.loop_triangles.foreach_get('vertices', tri); tri = tri.reshape(-1, 3); pi = np.empty(nt, int); me.loop_triangles.foreach_get('polygon_index', pi)
    co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); vn = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('normal', vn); vn = vn.reshape(-1, 3)
    c = np.array(keep.c)[pi]; P = co[tri]; fn = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(fn, axis=1) / 2; fn /= np.maximum(ar * 2, 1e-9)[:, None]
    ctr = P.mean(1); eye = np.array((0, -12, 8.2)) if strip else np.array(st.CAM); dist = np.full(nt, 14.) if strip else np.linalg.norm(ctr - eye, axis=1)
    face = (fn * (eye - ctr)).sum(1) / np.maximum(np.linalg.norm(eye - ctr, axis=1), 1e-6) > -.25
    like = lambda *n: np.any([np.abs(c[:, :3] - C[k]).sum(1) < 1e-4 for k in n], 0); gr = c[:, 3] == 1; leaf = like('leaf', 'leaf2', 'pine') & (c[:, 3] < 5000)
    q = .4 if DRAFT else 1
    if VAR == '2B':  # wool fibers on everything except beads, metal and glass
        dens = np.where(face & ~like('black', 'glass', 'gold', 'net'), 2600 if strip else np.minimum(1500 * (15 / dist) ** 2, 2600), 0) * q
    elif VAR == '2A': dens = np.where(gr & (ctr[:, 1] < 11), 13, 0) + np.where(leaf & face, 26, 0)
    else: dens = np.where(gr, np.clip(1500 / np.maximum(1, (ctr[:, 1] + 13) / 3.2) ** 1.4, 60, 1500), 0) * q + np.where(leaf & face, 600, 0) * q
    if VAR == '2A' and strip: return None
    k = np.repeat(np.arange(nt), rng.poisson(ar * dens)); n = len(k); a = np.sqrt(rng.random(n)); b = rng.random(n); w = np.stack([1 - a, a * (1 - b), a * b], 1)
    p = (P[k] * w[..., None]).sum(1); N = (vn[tri[k]] * w[..., None]).sum(1); N = np.where(((N * fn[k]).sum(1) < .5)[:, None], fn[k], N); N /= np.linalg.norm(N, axis=1)[:, None]
    g = gr[k]; t = rng.normal(0, 1, (n, 3)); t -= N * (t * N).sum(1)[:, None]; t /= np.linalg.norm(t, axis=1)[:, None]; u = np.cross(N, t)
    if VAR == '2A':  # pressed on leaves and little pulled up grass cones
        m = 7; an = np.arange(m) * 2 * math.pi / m; cone = np.array([(math.cos(x) * r, math.sin(x) * r, z) for r, z in ((1, -.1), (.72, .5), (.3, .92)) for x in an] + [(0, 0, 1)])
        leafy = np.array([(math.cos(x) * r, math.sin(x) * r, z) for r, z in ((1, 0), (.8, .5), (.4, .8)) for x in an] + [(0, 0, .88)])
        rad = np.where(g, .035, .12) * rng.uniform(.8, 1.25, n); hh = np.where(g, .15, .06) * rng.uniform(.7, 1.3, n)
        ax = np.where(g[:, None], N + t * .35, N); ax /= np.linalg.norm(ax, axis=1)[:, None]
        tm = np.where(g[:, None, None], cone[None], leafy[None]); el = np.where(g, 1, 1.35)
        V = p[:, None] + t[:, None] * (tm[..., 0] * (rad * el)[:, None])[..., None] + u[:, None] * (tm[..., 1] * rad[:, None])[..., None] + ax[:, None] * (tm[..., 2] * hh[:, None])[..., None]
        f0 = [(j * m + i, j * m + (i + 1) % m, (j + 1) * m + (i + 1) % m, (j + 1) * m + i) for j in range(2) for i in range(m)]; f1 = [(2 * m + i, 2 * m + (i + 1) % m, 3 * m) for i in range(m)]
        F = []
        for i in range(n): o = i * (3 * m + 1); F += [tuple(x + o for x in f) for f in f0] + [tuple(x + o for x in f) for f in f1]
        per = 3 * m; sm = True; tint = rng.uniform(.86, 1.16, n)[:, None]; V = V.reshape(-1, 3); SN = None
    else:
        far = dist[k] / 15
        if VAR == '2B':
            small = (c[k, 3] >= 5000) | ~(g | leaf[k]); ln = rng.uniform(.05, .11, n) * np.where(c[k, 3] == 5, .5, np.where(small, .72, 1.1)) * far; wd = .0062 * far; d = N * rng.uniform(.25, 1, n)[:, None] + t * .9
            tint = rng.uniform(.84, 1.18, n)[:, None]
        else:  # dry static grass, taller, with straw in it
            ln = np.where(g, rng.uniform(.08, .24, n), rng.uniform(.04, .09, n)) * np.clip(far, .8, 1.8); wd = np.where(g, .009, .028) * np.clip(far, .8, 1.8); d = N + t * np.where(g, .38, 1.1)[:, None] + np.where(g[:, None], np.array([.16, 0, 0]), 0)
            straw = (rng.random(n) < .22 + .3 * sst(-.2, .8, np.sin(p[:, 0] * 1.3 + 2 * np.sin(p[:, 1])))) & g; tint = rng.uniform(.7, 1.25, n)[:, None] * np.where(straw[:, None], hexc('b89a5a') / np.maximum(C['grass'], .02), 1)
        if VAR == '2B': d = N * rng.uniform(.12, .6, n)[:, None] + t
        d /= np.linalg.norm(d, axis=1)[:, None]; s = np.cross(d, N if VAR == '2B' else eye - p); s /= np.maximum(np.linalg.norm(s, axis=1), 1e-6)[:, None]
        s *= np.where((np.cross(s, d) * N).sum(1) < 0, -1, 1)[:, None]  # lit side out, or fibers turn black
        V = np.stack([p - s * wd[:, None], p + s * wd[:, None], p + d * ln[:, None]], 1).reshape(-1, 3); F = np.arange(n * 3).reshape(-1, 3).tolist(); per = 1; sm = False; SN = np.repeat(N, 3, 0)
    B = st.Bag(); B.v = [V]; B.f = F; B.sm = [sm] * len(F); B.c = np.repeat(np.concatenate([(c[k, :3] * tint).clip(0, 1), np.full((n, 1), 9.)], 1), per, 0).tolist()
    st.B = B; o = ORIG['mesh']('flock'); st.B = keep
    if SN is not None: at = o.data.attributes.new('sn', 'FLOAT_VECTOR', 'POINT'); at.data.foreach_set('vector', SN.astype(np.float32).ravel())
    if VAR == '2B': o.visible_shadow = False  # soft wool instead of dark specks
    print('flock', VAR, n); return o

# ------------------------------------------------------------------ materials
def material(mode):
    if mode not in ('mini', 'fib') or VAR == '2E' and False: return ORIG['material'](mode)
    m = bpy.data.materials.new(mode); m.use_nodes = True; nt = m.node_tree; N = nt.nodes; N.clear(); L = nt.links.new
    out = N.new('ShaderNodeOutputMaterial'); a = N.new('ShaderNodeAttribute'); a.attribute_name = 'col'; g = N.new('ShaderNodeNewGeometry'); p = N.new('ShaderNodeBsdfPrincipled'); L(p.outputs[0], out.inputs['Surface'])
    col, idn, pos = a.outputs['Color'], a.outputs['Alpha'], g.outputs['Position']; I = p.inputs
    def M(op, x, y=0., z=None):
        n = N.new('ShaderNodeMath'); n.operation = op
        for i, q in enumerate((x, y, z)):
            if q is None: continue
            if isinstance(q, (int, float)): n.inputs[i].default_value = q
            else: L(q, n.inputs[i])
        return n.outputs[0]
    def scl(v, k):
        n = N.new('ShaderNodeVectorMath'); n.operation = 'MULTIPLY' if isinstance(k, tuple) else 'SCALE'; L(v, n.inputs[0])
        if isinstance(k, tuple): n.inputs[1].default_value = k
        elif isinstance(k, (int, float)): n.inputs['Scale'].default_value = k
        else: L(k, n.inputs['Scale'])
        return n.outputs[0]
    def nz(scale, det=4, vec=None, dis=0): n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = det; n.inputs['Distortion'].default_value = dis; L(vec or pos, n.inputs['Vector']); return n.outputs[0]
    def blend(f, x, y):
        n = N.new('ShaderNodeMix'); n.data_type = 'RGBA'; q = [s for s in n.inputs if s.type == 'RGBA']; L(f, n.inputs[0]) if not isinstance(f, float) else setattr(n.inputs[0], 'default_value', f)
        for s, v in zip(q, (x, y)):
            if isinstance(v, np.ndarray): s.default_value = (*v, 1)
            else: L(v, s)
        return [s for s in n.outputs if s.type == 'RGBA'][0]
    def bump(h, s, d, nrm=None):
        n = N.new('ShaderNodeBump'); n.inputs['Strength'].default_value = s; n.inputs['Distance'].default_value = d; L(h, n.inputs['Height'])
        if nrm: L(nrm, n.inputs['Normal'])
        return n.outputs[0]
    def bevel(r): n = N.new('ShaderNodeBevel'); n.samples = 6; n.inputs['Radius'].default_value = r; return n.outputs[0]
    def between(lo, hi): return M('MULTIPLY', M('GREATER_THAN', idn, lo), M('LESS_THAN', idn, hi))
    pond, sea, ground = between(3.5, 4.5), between(4.5, 5.5), M('LESS_THAN', idn, 6.5)
    sep = N.new('ShaderNodeSeparateXYZ'); L(pos, sep.inputs[0]); nsep = N.new('ShaderNodeSeparateXYZ'); L(g.outputs['Normal'], nsep.inputs[0])
    I['Specular IOR Level'].default_value = .3
    if VAR == '2A':
        big, mid_ = nz(2.6, 2), nz(9, 3); fp = N.new('ShaderNodeTexWave'); fp.wave_type = 'RINGS'; fp.inputs['Scale'].default_value = 5.5; fp.inputs['Distortion'].default_value = 3.5; fp.inputs['Detail'].default_value = 0; L(pos, fp.inputs['Vector'])
        vo = N.new('ShaderNodeTexVoronoi'); vo.feature = 'SMOOTH_F1'; vo.inputs['Scale'].default_value = 2.3; L(pos, vo.inputs['Vector'])  # thumb dents
        mask = M('MULTIPLY', M('GREATER_THAN', nz(1.7, 1), .56), 1.); L(scl(col, M('ADD', M('MULTIPLY', big, .35), .86)), I['Base Color'])
        nrm = bump(M('ADD', M('MULTIPLY', vo.outputs['Distance'], M('ADD', M('MULTIPLY', ground, .7), .35)), M('MULTIPLY', mid_, .5)), .55, .11, bevel(.06)); nrm = bump(M('MULTIPLY', fp.outputs['Fac'], mask), .22, .012, nrm); L(nrm, I['Normal'])
        L(M('SUBTRACT', .52, M('MULTIPLY', pond, .34)), I['Roughness']); I['Specular IOR Level'].default_value = .42
        I['Subsurface Weight'].default_value = .12; I['Subsurface Radius'].default_value = (.12, .06, .04); I['Subsurface Scale'].default_value = .5
    elif VAR == '2B':
        f = nz(26, 5, dis=1.2); L(scl(col, M('ADD', M('MULTIPLY', f, .5), .66)), I['Base Color']); dark = M('LESS_THAN', M('ADD', M('ADD', sep.outputs[0], 0), 0), -999)
        I['Roughness'].default_value = 1; I['Specular IOR Level'].default_value = .05; I['Sheen Weight'].default_value = .35; I['Sheen Roughness'].default_value = .5
        if mode == 'fib': s = N.new('ShaderNodeAttribute'); s.attribute_name = 'sn'; L(s.outputs['Vector'], I['Normal']); L(scl(col, 1.08), I['Base Color'])
        else:
            L(bump(f, .8, .05, bevel(.05)), I['Normal']); d = N.new('ShaderNodeVectorMath'); d.operation = 'DISTANCE'; L(col, d.inputs[0]); d.inputs[1].default_value = tuple(C['black']); bead = M('LESS_THAN', d.outputs['Value'], .01)
            L(M('SUBTRACT', 1., M('MULTIPLY', bead, .8)), I['Roughness']); L(M('ADD', .05, M('MULTIPLY', bead, .5)), I['Specular IOR Level'])
    elif VAR == '2C':
        up = nz(1., 6, scl(pos, (13, 13, 1.1)), .6); flat = nz(1., 6, scl(pos, (.9, 11, 11)), .6); gr = blend(ground, scl(col, 1.), scl(col, 1.)); grain = M('ADD', M('MULTIPLY', up, M('SUBTRACT', 1., ground)), M('MULTIPLY', flat, ground))
        seam = M('MULTIPLY', M('LESS_THAN', M('FRACT', M('DIVIDE', M('ADD', sep.outputs[1], 40.), 1.35)), .022), M('LESS_THAN', idn, 1.5)); ring = M('ADD', M('MULTIPLY', M('PINGPONG', M('MULTIPLY', grain, 9.), 1.), .36), .78)
        bv = bevel(.035); d = N.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; L(bv, d.inputs[0]); L(g.outputs['Normal'], d.inputs[1]); wear = M('MULTIPLY', M('LESS_THAN', d.outputs['Value'], .93), M('GREATER_THAN', nz(7, 4), .5))
        chips = M('MAXIMUM', M('MULTIPLY', wear, M('SUBTRACT', 1., ground)), M('MULTIPLY', M('GREATER_THAN', nz(5.5, 6), .70), M('GREATER_THAN', idn, 9.5)))
        c2 = blend(M('MULTIPLY', chips, .8), scl(col, ring), scl(gr, 0.)); wood = N.new('ShaderNodeRGB'); wood.outputs[0].default_value = (*hexc('d9ae74'), 1); c2 = blend(M('MULTIPLY', chips, .8), scl(col, ring), scl(wood.outputs[0], ring)); L(blend(M('MULTIPLY', seam, .75), c2, hexc('24381c')), I['Base Color'])
        L(M('ADD', .34, M('MULTIPLY', chips, .3)), I['Roughness']); L(M('SUBTRACT', M('SUBTRACT', .55, M('MULTIPLY', chips, .5)), M('MULTIPLY', sea, .5)), I['Coat Weight']); I['Coat Roughness'].default_value = .16; L(bump(M('SUBTRACT', M('MULTIPLY', grain, .4), M('ADD', seam, M('MULTIPLY', chips, .25))), .3, .02, bv), I['Normal'])
    else:
        n1, n2 = nz(3.2, 6), nz(34, 4); base = scl(col, M('ADD', M('MULTIPLY', n1, .75), M('ADD', M('MULTIPLY', n2, .45), .4)))
        if VAR == '2D':  # ninety years of dust on everything that faces up, brown in the pores
            du = M('MULTIPLY', M('POWER', M('MAXIMUM', nsep.outputs[2], 0.), 2.), M('ADD', M('MULTIPLY', n1, .5), .05)); base = blend(M('MULTIPLY', du, M('SUBTRACT', 1., pond)), base, hexc('b7a88a')); base = scl(base, M('SUBTRACT', 1.12, M('MULTIPLY', M('GREATER_THAN', nz(4.5, 8), .6), .18)))
        L(base, I['Base Color']); L(M('SUBTRACT', .8, M('ADD', M('MULTIPLY', pond, .72), M('MULTIPLY', sea, .3 if VAR == '2D' else .62))), I['Roughness']); L(pond, I['Coat Weight'])
        if VAR == '2D': L(M('ADD', .05, M('MULTIPLY', pond, .02)), I['Coat Roughness'])
        ws = M('MULTIPLY', nz(1., 2, scl(pos, (.7, 3.2, 1.))), M('MULTIPLY', M('ADD', pond, sea), 2.)); L(bump(M('ADD', M('MULTIPLY', n2, M('SUBTRACT', 1., M('ADD', pond, sea))), ws), .35, .03, bevel(.03)), I['Normal'])
        if VAR == '2E':
            em = None
            for nme, k in (('glass', 5.), ('lamp', 14.)):
                d = N.new('ShaderNodeVectorMath'); d.operation = 'DISTANCE'; L(col, d.inputs[0]); d.inputs[1].default_value = tuple(C[nme]); v = M('MULTIPLY', M('LESS_THAN', d.outputs['Value'], .004), k); em = v if em is None else M('ADD', em, v)
            L(col, I['Emission Color']); L(em, I['Emission Strength'])
        if mode == 'fib' and VAR == '2D': s = N.new('ShaderNodeAttribute'); s.attribute_name = 'sn'; L(s.outputs['Vector'], I['Normal'])
    return m

# ------------------------------------------------------------------ light
def glow(sc, p, e, col, r=.12):
    l = bpy.data.lights.new('g', 'POINT'); l.energy = e; l.color = col; l.shadow_soft_size = r; o = bpy.data.objects.new('g', l); o.location = p; sc.collection.objects.link(o)
def spot(sc, p, t, e, col, ang, bl=.8, r=.4):
    l = bpy.data.lights.new('s', 'SPOT'); l.energy = e; l.color = col; l.spot_size = math.radians(ang); l.spot_blend = bl; l.shadow_soft_size = r; o = bpy.data.objects.new('s', l); o.location = p; o.rotation_euler = (Vector(t) - Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
def extra(sc, strip):
    warm = (1, .62, .28)
    if VAR == '2E':
        if strip: spot(sc, (-3, -6, 9), (1.5, 0, 0), 1500, (1, .72, .42), 62); return
        h = float(st.height(1.0, -.9)); glow(sc, (1.0, -1.25, h + 2.1), 210, warm); glow(sc, (-.6, 4.75, 2.75), 170, warm, .2)
        for x in (-2.35, 1.15): glow(sc, (x, 4.85, 1.9), 28, warm)
        glow(sc, (9.0, 5.1, 1.5), 60, warm); glow(sc, (-9.0, 4.2, 1.5), 60, warm); spot(sc, (-4.5, -14, 7), (-1.6, -6, .8), 520, (1, .78, .5), 34)
    if VAR == '2D':
        if strip: spot(sc, (-2, -5, 9), (1.5, 0, 0), 1300, (1, .82, .56), 70); return
        spot(sc, (-3, -13, 13), (0, 0, .5), 9500, (1, .8, .52), 62, 1, .5); spot(sc, (6, -10, 12), (6, 0, 0), 2600, (1, .84, .6), 50, 1, .5)

# ------------------------------------------------------------------ backdrops, h and w of the picture
def puffs(h, w, clouds, rag=0):
    y, x = np.mgrid[0:h, 0:w].astype(float); x /= w; y /= w; m = np.zeros((h, w));
    if rag: x = x + (noise(h, w, 5, 5, 3) - .5) * rag; y = y + (noise(h, w, 5, 5, 4) - .5) * rag
    for cx, cy, s in clouds:
        for dx, dy, r in ((-1.5, .25, .55), (-.75, -.15, .8), (.15, -.35, 1), (1.0, -.05, .78), (1.7, .28, .5), (0, .3, .7), (.8, .35, .6), (-.8, .35, .6)): m = np.maximum(m, sst(1.02, .98, np.hypot(x - cx - dx * s, y - cy - dy * s) / (r * s)) * (y < cy + .6 * s))
    return m
CL = [(.425, .034, .021), (.60, .052, .017), (.05, .036, .02), (.70, .024, .013)]
def back(h, w):
    y = np.linspace(0, 1, h)[:, None] * np.ones((h, w)); k = w / 1600
    if VAR in ('2A', '2B'):
        m = puffs(h, w, CL, .0 if VAR == '2A' else .004); hm = blur(m.astype(np.float32), int(5 * k) + 1) * 9 + fbm(h, w, 90 * k, 7) * (7 if VAR == '2A' else 2); d = (hm - st.sh(hm, int(2 * k) + 1, int(2 * k) + 1)); d[:4] = 0; d[:, :4] = 0; bg = mix(mix(hx('5aa3cf'), hx('a9d3df'), sst(0, .2, y)), hx('f6efe0'), m)
        if VAR == '2B': bg = bg * (.93 + .14 * (noise(h, w, 2.2 * k, 2.2 * k, 5) * .5 + noise(h, w, 5 * k, 3 * k, 6) * .5))[..., None]
        return bg * np.clip(1 + d * .16, .75, 1.2)[..., None] * (.96 if VAR == '2A' else 1)
    if VAR == '2C':
        gr = noise(h, w, 420 * k, 5 * k, 8) * .6 + noise(h, w, 200 * k, 2.4 * k, 9) * .4; bg = mix(mix(hx('4f9ccb'), hx('9fd0df'), sst(0, .2, y)), hx('f7f0df'), puffs(h, w, CL)); s = blur(puffs(h, w, [(a + .002, b + .003, c) for a, b, c in CL]).astype(np.float32), int(3 * k) + 1); bg = bg * (1 - .25 * s * (1 - puffs(h, w, CL)))[..., None]; return bg * (.94 + .1 * gr)[..., None]
    if VAR == '2D':
        cl = sst(.45, .7, fbm(h, w, 260 * k, 5) * .7 + noise(h, w, 210 * k, 30 * k, 9) * .4); bg = mix(mix(hx('7f9a94'), hx('dcc79a'), sst(0, .2, y)), hx('e9dcba'), cl * .7) * .86; c = np.abs(fbm(h, w, 60 * k, 33) - .5); return bg * (1 - .22 * sst(.012, .0, c))[..., None] * (.95 + .1 * noise(h, w, 9 * k, 2.5 * k, 3))[..., None]
    bg = mix(mix(hx('0d1536'), hx('2c4170'), sst(0, .2, y)), hx('4a5a86'), sst(.5, .75, fbm(h, w, 240 * k, 5)) * .35); rng = np.random.default_rng(3); yy, xx = np.mgrid[0:h, 0:w]
    for i in range(110): cx, cy = rng.random() * w, rng.random() ** 1.3 * h * .19; r = rng.uniform(.6, 1.7) * k; bg = mix(bg, hx('fff0c8'), np.exp(-((xx - cx) ** 2 + (yy - cy) ** 2) / r ** 2) * rng.uniform(.4, 1))
    d = np.hypot(xx - .555 * w, yy - .043 * w) / (.021 * w); d2 = np.hypot(xx - .5645 * w, yy - .0385 * w) / (.0185 * w); bg = bg + hx('f5dc9c') * (np.exp(-d * 1.1) * .4)[..., None]; return mix(bg, hx('fbe9b8'), sst(1.03, .97, d) * sst(.97, 1.03, d2))

LIGHT = {'2A': dict(sun=3.7, amb=.75, col=(1, .9, .76), sky=(.72, .8, 1), rot=(50, 0, -48), ang=9), '2B': dict(sun=3.5, amb=.95, col=(1, .9, .76), sky=(.8, .84, 1), rot=(50, 0, -48), ang=12), '2C': dict(sun=3.6, amb=.85, col=(1, .93, .82), sky=(.8, .87, 1), rot=(46, 0, -44), ang=7),
         '2D': dict(sun=1.3, amb=.55, col=(1, .82, .58), sky=(.95, .9, .8), rot=(52, 0, -30), ang=10), '2E': dict(sun=.55, amb=.17, col=(.5, .66, 1), sky=(.35, .5, 1), rot=(52, 0, 38), ang=2)}
SHELF = {'2A': 'c98d6a', '2B': '6e7f86', '2C': 'e3c594', '2D': '26352c', '2E': '11162a'}
INK = {'2A': 'fff3dd', '2B': 'f6efe0', '2C': '8e2f2a', '2D': 'd9b872', '2E': 'ffc873'}

def frame(im):  # the mahogany case around the old exhibit, and its front glass
    h, w = im.shape[:2]; k = w / 1600; y, x = np.mgrid[0:h, 0:w].astype(float); b = np.minimum(np.minimum(x, w - 1 - x), np.minimum(y, h - 1 - y)) / k; hor = np.minimum(y, h - 1 - y) < np.minimum(x, w - 1 - x)
    im = im * (1 - .5 * np.exp(-np.maximum(b - 40, 0) / 26))[..., None]; g = np.exp(-(((x + y * .7) / k - 1180) / 95) ** 2) + .6 * np.exp(-(((x + y * .7) / k - 1390) / 28) ** 2); im = im + (g * .055 * sst(1, .2, y / h))[..., None] * hx('fff2d8')
    gr = np.where(hor, noise(h, w, 260 * k, 3 * k, 5) * .6 + noise(h, w, 90 * k, 7 * k, 6) * .4, noise(h, w, 3 * k, 260 * k, 7) * .6 + noise(h, w, 7 * k, 90 * k, 8) * .4); wood = mix(hx('2e130c'), hx('7a3c20'), gr)
    pr = np.interp(b, [0, 5, 9, 26, 30, 34], [.75, 1.35, 1., .95, 1.4, .6]); im = np.where((b < 34)[..., None], wood * pr[..., None], im); br = (b >= 34) & (b < 40); return np.where(br[..., None], mix(hx('6b4a1c'), hx('e6c67a'), np.interp(b, [34, 36, 40], [.2, 1, .1]) * (.75 + .25 * np.sin(x / 90 / k))), im)

def picture(strip):
    global STRIP
    STRIP = strip; p = st.scene_passes(strip, ['mini'], 40 if DRAFT else 192, dof={'2A': .5, '2B': .5, '2C': .8, '2D': .7, '2E': .45}[VAR], light=LIGHT[VAR] if not (strip and VAR in ('2D', '2E')) else dict(LIGHT[VAR], sun=.5, amb=.3, sky=(.75, .8, 1)))
    a = np.clip(p['a_mini'][..., None], 0, 1); c = p['mini'] / np.maximum(p['a_mini'][..., None], .004); h, w = a.shape[:2]
    if VAR == '2E' and not strip:  # the lamps bloom a little
        b = np.maximum(p['mini'] - 1, 0).clip(0, 4).astype(np.float32); r = w / 1600; gl = blur(b, int(5 * r)) * .5 + blur(b, int(18 * r)) * .7 + blur(b, int(50 * r)) * .6
    c = c * 1.05; c = c * (1 + c * .18) / (1 + c * .62) * 1.22; y = np.linspace(0, 1, h)[:, None]; v = np.linspace(-1, 1, w)[None]
    if strip:
        bg = hx(SHELF[VAR]) * ((1.12 - .3 * v ** 2) * (1.1 - .28 * y))[..., None]; k = w / 1600
        if VAR == '2A': f = fbm(h, w, 80 * k, 4) * 8; d = f - st.sh(f, 2, 2); d[:3] = 0; d[:, :3] = 0; bg = bg * np.clip(1 + d * .2, .8, 1.2)[..., None]
        if VAR == '2B': bg = bg * (.84 + .32 * (noise(h, w, 2.2 * k, 2.2 * k, 5) * .5 + noise(h, w, 8 * k, 2 * k, 6) * .5))[..., None]
        if VAR == '2C': bg = bg * (.82 + .3 * (noise(h, w, 420 * k, 6 * k, 8) * .6 + noise(h, w, 160 * k, 2.4 * k, 9) * .4))[..., None]
    else: bg = back(h, w)
    im = enc(c) * a + bg * (1 - a)
    if VAR == '2D': g = lum(im)[..., None]; im = (g + (im - g) * .88) * np.array([1.02, .985, .9])
    if not strip:
        if VAR == '2E': im = 1 - (1 - np.clip(im, 0, 1)) * (1 - np.clip(gl * .42, 0, .9))
        q = np.clip(v ** 2 * .7 + (y * 2 - 1) ** 2 * .6 - .25, 0, 1); im = im * (1 - (.3 if VAR in ('2D', '2E') else .16) * q)[..., None]
        if VAR == '2D': im = frame(im)
    return im

PAL = {'2A': dict(grass='6fae3c', leaf='4f9a38', leaf2='69b13e', path='dba765', sand='f0d68e', water='3fa6c0', sea='3a8fb8', isle='7dba7a', isle2='93a9c4', roof='d2492f', roof2='3f6fb0', wall='f6e3b8', wall2='eebd72'),
       '2B': dict(grass='84a04e', leaf='5c8a45', leaf2='7a9f4e', pine='3a6a58', path='d1ad7c', sand='ecd9ac', water='6fb0bd', sea='5d97ae', isle='8fab7d', isle2='92a3b3', stone='e4dac6', skin='ecbd98', roof='b9553f', roof2='54789a'),
       '2C': dict(grass='6da04a', leaf='3f8f4a', leaf2='7fb04a', pine='1f6b52', path='e0bd84', sand='f0dca4', water='2f8fb8', sea='2f78ab', isle='7fb084', isle2='7ba0c0', bark='a8713f', stone='f1e6cf', stone2='d8c39c', rock='a9b0b4', wall='f6ead0', wall2='f0c874', roof='cf3f2c', roof2='2f62a0', door='b52f2a', coat='d99f4a', pants='3d5a80', black='2a2628'),
       '2D': dict(grass='7c8546', leaf='66743c', leaf2='7f8646', pine='3f5a42', path='b99a68', sand='d3be8c', water='4f7f7c', sea='5a8088', isle='84906a', isle2='8d9a94', apple='a83c2a', mush='a23a28', roof='94503a', roof2='4d6470', band='8a3a30', scarf='a8402e', gem='7a4f9a', wing='3a62a0', wing2='87b0bc', fish='c07838', pink='cf9a98', door='6e2c26', beetle='2a6a4c', beetle2='4a9068'),
       '2E': dict(glass='ffc566', lamp='ffd08a', sea='2f6f96', water='2c7a94')}

def setup(v):
    global VAR
    VAR = v; st.STYLE = 2; C.update({k: x.copy() for k, x in BASE.items()}); C.update({k: hexc(x) for k, x in PAL[v].items()})
    for k, f in ORIG.items(): setattr(st, k, f)
    st.material = material; st.extra = extra; st.FLOCK_MAT = 'fib' if v in ('2B', '2D') else 'mini'
    if v in ('2A', '2B'): st.box = soft_box(.075); st.mesh = lumpy
    if v in ('2A', '2B', '2D'): st.flock = scatter
    if v == '2D': st.flock = lambda ob, strip: None if strip else scatter(ob, strip)
    if v == '2B': st.town = wool_town
    if v == '2C': st.box = soft_box(.035); st.ball = toy_ball; st.tree = toy_tree; st.flock = lambda ob, strip: None
    if v == '2E': st.town = night_town

for v in WHICH: setup(v); a = picture(False); b = picture(True); st.save(v, a, b, hx(INK[v]))
print('STYLES DONE')
