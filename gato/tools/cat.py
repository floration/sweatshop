# Builds data\cat.bin, the base cat every cat in the game is made of, from uploads\Cat.fbx.
#   blender -b -P tools/cat.py            writes data\cat.bin and pictures of the rest pose in obj\
# Keeps the rig (joints and weights) of the FBX, rounds the shape off into a turned toy (style 2C), adds eyes, nose, collar, whiskers.
# Game space: meters, Y up, +Z is where the cat looks, +X is its left. Joints carry no axes: every joint starts unrotated.
import bpy, sys, os, math, struct
import numpy as np
from mathutils import Vector
os.makedirs('obj', exist_ok=True); os.makedirs('data', exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.abspath('uploads/Cat.fbx'))
sc = bpy.context.scene; arm = bpy.data.objects['DeformationSystem']; arm.data.pose_position = 'REST'; K = 6.0
def game(v): v = np.asarray(v, float).reshape(-1, 3); return np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1) * K

names = [b.name for b in arm.data.bones]; idx = {n: i for i, n in enumerate(names)}
parent = [idx[b.parent.name] if b.parent else -1 for b in arm.data.bones]
J = game([arm.matrix_world @ b.head_local for b in arm.data.bones])
P_COAT, P_EYEL, P_EYER, P_NOSE, P_EARIN, P_COLLAR, P_WHISK, P_BELL, P_MOUTH, P_TONGUE, P_TOOTH, P_BEAN = range(12)

def jaw():
    """The head of the FBX has a real mouth, a pocket behind the lips, but its weights turn nose and muzzle along with the jaw. New ones, on the coarse mesh:
    everything on the lower side of the lips follows the jaw, everything above stays with the head, the corners of the mouth in between. Returns which vertices line the pocket."""
    o = bpy.data.objects['polySurface2']; me = o.data; n = len(me.vertices); V = game([o.matrix_world @ v.co for v in me.vertices]); adj = [[] for _ in range(n)]
    for e in me.edges: a, b = e.vertices; adj[a].append(b); adj[b].append(a)
    mid = [i for i in range(n) if abs(V[i, 0]) < 5e-4]; seen = [max(mid, key=lambda i: V[i, 1])]   # around the head in the middle: over the nose, into the mouth, out over the chin
    while True:
        nx = [i for i in adj[seen[-1]] if i in set(mid) and i not in seen]
        if not nx: break
        seen.append(max(nx, key=lambda i: V[i, 2]) if len(seen) == 1 else nx[0])
    z = V[seen, 2]; k0 = next(i for i in range(20, len(seen)) if z[i] < .2475 and V[seen[i], 1] > .24); back = min(range(k0, k0 + 6), key=lambda i: z[i]); lip = next(i for i in range(back, len(seen)) if V[seen[i], 1] < .2445 and z[i] > .2705)
    print('INFO mouth: way in', k0, 'back', back, V[seen[back]].round(4), 'lower lip', lip, V[seen[lip]].round(4))
    # which side of the lips: whichever is nearer along the skin
    import heapq
    D = np.full((2, n), 9.);
    for s in (0, 1):
        q = [(0., int(i)) for i in range(n) if (V[i, 1] > .2475 if s == 0 else V[i, 1] < .2420) or i in seen[:back] and s == 0 or i in seen[back + 1:] and s == 1]
        for _, i in q: D[s, i] = 0
        heapq.heapify(q)
        while q:
            d, i = heapq.heappop(q)
            if d > D[s, i]: continue
            for j in adj[i]:
                e = d + np.linalg.norm(V[i] - V[j])
                if e < D[s, j]: D[s, j] = e; heapq.heappush(q, (e, j))
    low = (D[1] < D[0]).astype(float); below = np.clip(.2445 - V[:, 1], 0, .02); ax = np.abs(V[:, 0]); w = low * (1 - sst(.0085 + .7 * below, .0215 + .9 * below, ax)) * sst(.196, .226, V[:, 2])
    for _ in range(2): w = np.array([w[i] * .6 + .4 * np.mean([w[j] for j in adj[i]]) if .02 < w[i] < .98 else w[i] for i in range(n)])
    # the pocket: reached from its back without crossing the lips
    rim = {i for i in range(n) if V[i, 2] > .2655 - max(0, abs(V[i, 0]) - .004) * .62}; pocket = {seen[back]}; st = [seen[back]]
    while st:
        i = st.pop()
        for j in adj[i]:
            if j not in pocket and j not in rim and .235 < V[j, 1] < .2550 and ax[j] < .0195: pocket.add(j); st.append(j)
    print('INFO mouth: jaw', int((w > .5).sum()), 'part', int(((w > .02) & (w < .98)).sum()), 'pocket', len(pocket), V[list(pocket)].min(0).round(4), V[list(pocket)].max(0).round(4))
    G = {g.index: g.name for g in o.vertex_groups}; old = [{G[g.group]: g.weight for g in v.groups} for v in me.vertices]; o.vertex_groups.clear(); vg = {}
    for i in range(n):
        r = {}
        for k, x in old[i].items(): k = 'Head_M' if k in ('Jaw_M', 'JawEnd_M', 'HeadEnd_M', 'Eye_L', 'Eye_R') else k; r[k] = r.get(k, 0) + x
        t = sum(r.values()) or 1; r = {k: x / t * (1 - w[i]) for k, x in r.items()}; r['Jaw_M'] = w[i]; r['POCKET'] = float(i in pocket)
        for k, x in r.items():
            if x > 0: vg.setdefault(k, o.vertex_groups.get(k) or o.vertex_groups.new(name=k)).add([i], x, 'REPLACE')
    return o
def pocketOf(o, levels):   # the same after smoothing, one number a vertex
    dg = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dg).data; g = o.vertex_groups['POCKET'].index; r = np.zeros(len(e.vertices))
    for v in e.vertices:
        for q in v.groups:
            if q.group == g: r[v.index] = q.weight
    return r

def sst(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def grab(name, part, levels):
    """one skinned mesh of the FBX, smoothed, as (verts, normals, quads/tris, part, weights as nv x nb)"""
    o = bpy.data.objects[name]; me = o.data
    for m in list(o.modifiers): o.modifiers.remove(m)
    if me.shape_keys: o.shape_key_clear()
    if levels: s = o.modifiers.new('s', 'SUBSURF'); s.levels = levels; s.render_levels = levels
    dg = bpy.context.evaluated_depsgraph_get(); dg.update(); e = o.evaluated_get(dg).data; nv = len(e.vertices); co = np.empty(nv * 3); e.vertices.foreach_get('co', co)
    M = np.array(o.matrix_world); co = co.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]; W = np.zeros((nv, len(names))); g = {i: idx[v.name] for i, v in enumerate(o.vertex_groups) if v.name in idx}
    for v in e.vertices:
        for q in v.groups:
            if q.group in g: W[v.index, g[q.group]] += q.weight
    F = [tuple(p.vertices) for p in e.polygons]; return game(co), F, np.full(nv, part), W

def weld(V, F, W, eps=2e-4):
    key = np.round(V / eps).astype(int); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.ravel(); return V[first], [tuple(int(inv[i]) for i in f) for f in F], W[first]

parts = []
def add(V, F, part, W): parts.append([np.asarray(V, float), F, np.full(len(V), part), W])
hob = jaw(); body = grab('polySurface1', P_COAT, 1); head = grab('polySurface2', P_COAT, 1); inside = pocketOf(hob, 1)
V, F, p, W = body; V, F, W = weld(V, F, W); add(V, F, P_COAT, W)
add(head[0], head[1], P_COAT, head[3])   # not welded: the closed lips touch, and must come apart
MOUTHF = [f for f in head[1] if sum(inside[i] for i in f) / len(f) > .5]; FACEF = [f for f in head[1] if sum(inside[i] for i in f) / len(f) <= .5]; print('INFO mouth faces', len(MOUTHF), 'of', len(head[1]))
for n, p in (('pSphere4', P_EYEL), ('pSphere5', P_EYER), ('pCube10', P_EARIN), ('pCube11', P_EARIN), ('polySurface962', P_COLLAR)):
    V, F, _, W = grab(n, p, 1 if p in (P_EARIN, P_COLLAR) else 0); add(V, F, p, W)
for n in ('group13_group12_pCube7.001', 'group14_group7_pCube7.001', 'group14_group12_pCube7.001', 'group13_group7_pCube6.001'):
    V, F, _, W = grab(n, P_COAT, 0); print('INFO pads', n, V.min(0).round(4), V.max(0).round(4))
for V, F, p, W in parts: print('INFO part', p[0], len(V), len(F), 'box', V.min(0).round(4), V.max(0).round(4), 'unweighted', int((W.sum(1) < .01).sum()))
STAGE = sys.argv[sys.argv.index('--') + 1] if '--' in sys.argv else 'all'

# ------------------------------------------------------------------ the shape: rounder, bigger head, chunkier paws and tail
jn = lambda n: J[idx[n]].copy()
HEADC = jn('Head_M') * .35 + (jn('Eye_L') + jn('Eye_R')) * .5 * .65; NECK = jn('Neck2_M')
def warp(V, tailr=True):
    V = V.copy()
    # head: grows around the neck, and pulls everything on it along
    d = V - NECK; ax = np.array([0, .62, .78]); t = d @ ax; w = sst(-.012, .035, t)[:, None]; V = V + (V - (NECK + ax * .012)) * w * .30
    # paws
    low = sst(.055, .012, V[:, 1]);
    for n, r in (('Fingers1_L', .055), ('Fingers1_R', .055), ('Toes1_L', .06), ('Toes1_R', .06)):
        c = jn(n); q = np.hypot(V[:, 0] - c[0], V[:, 2] - c[2]); k = low * sst(r * 1.6, r, q) * (np.sign(c[0]) * V[:, 0] > 0); V[:, 0] += (V[:, 0] - c[0]) * k * .30; V[:, 2] += (V[:, 2] - c[2]) * k * .16; V[:, 1] += V[:, 1] * k * .18
    # legs a bit thicker
    for a, b in (('Shoulder', 'Wrist'), ('Knee', 'Ankle'), ('Ankle', 'Toes1')):
        for s in '_L', '_R':
            if a == 'Shoulder':   # and a round haunch: fuller to the outside and to the front
                sg = 1 if s == '_L' else -1; c = np.array([.030 * sg, .160, -.082]); q = np.sqrt((((V - c) / np.array([.055, .062, .060])) ** 2).sum(1)); k = sst(1, .1, q) * (V[:, 0] * sg > .012) * sst(.012, .03, V[:, 0] * sg); V[:, 0] += sg * .0085 * k; V[:, 2] += (V[:, 2] - c[2]) * .18 * k
            A, B = jn(a + s), jn(b + s); u = B - A; L = u @ u; h = np.clip((V - A) @ u / L, 0, 1); c = A + h[:, None] * u; r = np.linalg.norm(V - c, axis=1); k = sst(.05, .02, r) * sst(.17, .11, V[:, 1]) * sst(.02, .05, V[:, 1]); V += (V - c) * (k * .16)[:, None]
    return V
TAILN = 10; TZ0, TLEN = -.192, .30
def tail():
    """the FBX has no joints in its tail: give it ten, and make it a real tapered sausage, thick and rounded at the end"""
    global J
    V, F, p, W = parts[0]; z = TZ0 - V[:, 2]; end = V[:, 2].min(); on = z > 0; u = np.clip(z / (TZ0 - end), 0, 1); base = V[(z > .004) & (z < .02) & (V[:, 1] > .17)]; y0 = (base[:, 1].min() + base[:, 1].max()) / 2; tip = V[z > .95 * (TZ0 - end)]; y1 = (tip[:, 1].min() + tip[:, 1].max()) / 2; on = on & (V[:, 1] > .17)
    cy = y0 + (y1 - y0) * u; r = np.hypot(V[:, 0], V[:, 1] - cy); want = (.0165 - .0035 * u) * np.sqrt(np.clip(1 - np.clip((u - .95) / .05, 0, 1) ** 2, 0, 1)); near = np.hypot(V[:, 0], V[:, 1] - y0); k = np.where(z > 0, 1, sst(.03, .0, -z) * sst(.05, .02, near)); on = (k > 0) & (V[:, 1] > .17); s = np.where(on & (r > 1e-6), 1 + (np.where(z > 0, want / np.maximum(r, 1e-6), np.maximum(want / np.maximum(r, 1e-6), 1)) - 1) * k, 1); on = on & (z > 0); V[:, 0] = np.where(on, V[:, 0], V[:, 0] * s); V[:, 1] = np.where(on, V[:, 1], y0 + (V[:, 1] - y0) * s); s = np.where(on, s, 1)
    V[:, 0] *= s; V[:, 1] = np.where(on, y0 + (V[:, 1] - cy) * s, V[:, 1]); V[:, 2] = np.where(on, TZ0 - u * TLEN, V[:, 2]); print('INFO tail', y0, y1, end)
    for i in range(TAILN): idx['Tail%d_M' % i] = len(names); names.append('Tail%d_M' % i); parent.append(idx['Root_M'] if i == 0 else len(names) - 2)
    J = np.concatenate([J, [[0, y0, TZ0 + .012 - i * (TLEN + .012) / TAILN] for i in range(TAILN)]])
    for q in parts: q[3] = np.concatenate([q[3], np.zeros((len(q[3]), TAILN))], 1)
    W = parts[0][3]; q = np.maximum((TZ0 + .012 - V[:, 2]) / ((TLEN + .012) / TAILN), 0)   # how many joints along
    m = sst(TZ0 + .022, TZ0 - .022, V[:, 2]) * (np.hypot(V[:, 0], V[:, 1] - y0) < .06); W /= np.maximum(W.sum(1, keepdims=True), 1e-9); W *= (1 - m)[:, None]; b0 = idx['Tail0_M']
    for i in range(TAILN): W[:, b0 + i] += np.clip(1 - np.abs(np.clip(q - .5, 0, TAILN - 1) - i), 0, 1) * m   # soft hand-over between neighbours

def lump(c, r, bendy, n=12):   # an egg, for tongue and teeth
    V = []; F = []
    for i in range(n + 1):
        a = math.pi * i / n
        for j in range(2 * n): b = math.pi * j / n; V.append((math.sin(a) * math.cos(b), math.cos(a), math.sin(a) * math.sin(b)))
    for i in range(n):
        for j in range(2 * n): k = (j + 1) % (2 * n); F.append((i * 2 * n + j, (i + 1) * 2 * n + j, (i + 1) * 2 * n + k, i * 2 * n + k))
    return np.array([bendy(np.array(v)) for v in V]) * np.array(r) + np.array(c), F
def allOn(n, k): W = np.zeros((k, len(names))); W[:, idx[n]] = 1; return W
if STAGE != 'raw':
    # tongue: lies on the floor of the mouth, a groove along the middle, the tip a little up. Teeth: the four long ones and the small row between them
    V, F = lump((0, .2412, .2525), (.0072, .0024, .0120), lambda v: v + np.array([0, -.45 * math.exp(-(v[0] / .25) ** 2) * (v[1] > 0) + .5 * max(0, v[2]) ** 2, 0])); add(V, F, P_TONGUE, allOn('Jaw_M', len(V)))
    def cone(c, r, h, n, lean=0):
        V = [];
        for i in range(7):
            t = i / 6; q = r * math.sqrt(max(0, 1 - t ** 1.6)) if i < 6 else 1e-5; V += [(c[0] + q * math.cos(b), c[1] + h * t, c[2] + q * math.sin(b) + lean * t * t) for b in np.arange(8) * math.pi / 4]
        F = [(i * 8 + j, (i + 1) * 8 + j, (i + 1) * 8 + (j + 1) % 8, i * 8 + (j + 1) % 8) for i in range(6) for j in range(8)]; F = F if h > 0 else [f[::-1] for f in F]; add(V, F, P_TOOTH, allOn(n, len(V)))
    for s in (1, -1):
        cone((s * .0072, .2475, .2632), .0016, -.0078, 'Head_M', -.0010); cone((s * .0056, .2405, .2612), .0012, .0050, 'Jaw_M')
        for i in range(3): cone((s * (.0010 + .0019 * i), .2468, .2665 - .0006 * i), .0008, -.0022, 'Head_M'); cone((s * (.0008 + .0015 * i), .2428, .2645 - .0005 * i), .0007, .0020, 'Jaw_M')
    tail()
    for q in parts: q[0] = warp(q[0])
    J = warp(J)
    # eyes: bigger, set into the head, slightly apart
    for i, n in ((2, 'Eye_L'), (3, 'Eye_R')): V = parts[i][0]; c = (V.min(0) + V.max(0)) / 2; parts[i][0] = c + (V - c) * np.array([1.22, 1.26, 1.0]) + np.array([0, .000, .0012])
    # the weights of the FBX tear at the hips and leave 300 vertices alone, so the body gets new ones: heat from the bones (Blender), then smoothed over the skin
    V, F, _, W = parts[0]; S = 10.0; keepT = W[:, idx['Tail0_M']:].copy(); L = [('Root_M', J[idx['Root_M']], np.array([0, J[idx['Root_M']][1] - .004, -.135 + J[idx['Root_M']][2] + .084]))]
    ch = ['RootPart1_M', 'RootPart2_M', 'Spine1_M', 'Spine2_M', 'Spine3_M', 'Chest_M', 'Neck_M', 'Neck1_M', 'Neck2_M', 'Head_M']; L += [(a, jn(a), jn(b)) for a, b in zip(ch, ch[1:])]
    for s in '_L', '_R':
        for q in (['Scapula', 'Shoulder', 'Elbow', 'Wrist', 'Fingers1', 'Fingers2'], ['Hip', 'Knee', 'Ankle', 'Toes1', 'Toes2']): L += [(a + s, jn(a + s), jn(b + s)) for a, b in zip(q, q[1:])]
    me = bpy.data.meshes.new('b'); me.from_pydata((V * S).tolist(), [], F); me.validate(); mo = bpy.data.objects.new('b', me); sc.collection.objects.link(mo); ad = bpy.data.armatures.new('a'); ao = bpy.data.objects.new('a', ad); sc.collection.objects.link(ao)
    for x in bpy.context.selected_objects: x.select_set(False)
    bpy.context.view_layer.objects.active = ao; bpy.ops.object.mode_set(mode='EDIT')
    for n, a, b in L: e = ad.edit_bones.new(n); e.head = a * S; e.tail = b * S
    bpy.ops.object.mode_set(mode='OBJECT'); mo.select_set(True); ao.select_set(True); bpy.ops.object.parent_set(type='ARMATURE_AUTO'); NW = np.zeros_like(W); g = {i: idx[v.name] for i, v in enumerate(mo.vertex_groups)}
    for v in me.vertices:
        for q in v.groups: NW[v.index, g[q.group]] = q.weight
    print('INFO heat: without weight', int((NW.sum(1) < .01).sum()), 'of', len(V)); E = np.array(sorted({(min(a, b), max(a, b)) for f in F for a, b in zip(f, f[1:] + f[:1])}))
    def mean(W): A = np.zeros_like(W); n = np.zeros(len(W)); np.add.at(A, E[:, 0], W[E[:, 1]]); np.add.at(A, E[:, 1], W[E[:, 0]]); np.add.at(n, E[:, 0], 1); np.add.at(n, E[:, 1], 1); return A / np.maximum(n, 1)[:, None]
    for i in range(60):   # fill the empty ones from their neighbours
        e = NW.sum(1) < .01
        if not e.any(): break
        NW[e] = mean(NW)[e]
    e = NW.sum(1) < .01
    if e.any(): C = np.array([(a + b) / 2 for _, a, b in L]); k = np.argmin(((V[e][:, None] - C) ** 2).sum(2), 1); NW[np.where(e)[0], [idx[L[i][0]] for i in k]] = 1
    NW /= NW.sum(1, keepdims=True)
    for i in range(10): NW = NW * .5 + mean(NW) * .5
    # the middle of the belly and the rump belong to the body, or a folding thigh drags them along
    sp = [idx[a] for a in ('Root_M', 'RootPart1_M', 'RootPart2_M', 'Spine1_M')]; cz = J[sp][:, 2]
    for s in '_L', '_R':
        h = idx['Hip' + s]; sg = 1 if s == '_L' else -1; k = NW[:, h] * (1 - sst(.004, .034, V[:, 0] * sg)); NW[:, h] -= k; near = np.exp(-((V[:, 2:3] - cz) / .03) ** 2) + 1e-6; near /= near.sum(1, keepdims=True); NW[:, sp] += near * k[:, None]
    m = keepT.sum(1, keepdims=True); NW[:, idx['Tail0_M']:] = 0; NW *= 1 - m; NW[:, idx['Tail0_M']:] = keepT; parts[0][3] = NW
    # head and body are two skins that overlap at the neck: the rim of the head moves like the body under it, or a gap opens; the collar moves with the neck, the bell in one piece
    nb = np.where(V[:, 2] > .06)[0]; Hv = parts[1][0]; o = [((V[nb] - v) ** 2).sum(1) for v in Hv]; near = np.array([nb[np.argmin(q)] for q in o]); dist = np.sqrt([q.min() for q in o]); rim = sst(.232, .188, Hv[:, 2] - (Hv[:, 1] - .24) * .5) * sst(.030, .006, dist); parts[1][3] = parts[1][3] * (1 - rim)[:, None] + NW[near] * rim[:, None]; print('INFO neck rim', int((rim > .5).sum()), 'of', len(Hv))
    cv = parts[6][0]; parts[6][3] = np.array([NW[nb[np.argsort(((V[nb] - v) ** 2).sum(1))[:10]]].mean(0) for v in cv]); low = (np.abs(cv[:, 0]) < .009) & (cv[:, 1] < cv[:, 1].min() + .026); parts[6][3][low] = parts[6][3][low].mean(0); bpy.data.objects.remove(mo); bpy.data.objects.remove(ao)
eyeC = [(parts[i][0].min(0) + parts[i][0].max(0)) / 2 for i in (2, 3)]; eyeR = [(parts[i][0].max(0) - parts[i][0].min(0)) / 2 for i in (2, 3)]
J[idx['Eye_L']], J[idx['Eye_R']] = eyeC
def one(n, k): W = np.zeros((k, len(names))); W[:, idx[n]] = 1; return W
def tube(P, r0, r1, m=6):
    P = np.array(P, float); V = []; F = []; n = len(P)
    for i in range(n):
        t = P[min(i + 1, n - 1)] - P[max(i - 1, 0)]; t /= np.linalg.norm(t); a = np.cross(t, [0, 1, .01]); a /= np.linalg.norm(a); b = np.cross(a, t); r = r0 + (r1 - r0) * i / (n - 1)
        V += [P[i] + (a * math.cos(q) + b * math.sin(q)) * r for q in np.arange(m) * 2 * math.pi / m]
    for i in range(n - 1):
        for j in range(m): F.append((i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j))
    F.append(tuple(range((n - 1) * m, n * m))); return np.array(V), F
def ball(c, r, n=14):
    V = []; F = []
    for i in range(n + 1):
        a = math.pi * i / n
        for j in range(2 * n): b = math.pi * j / n; V.append((math.sin(a) * math.cos(b), math.cos(a), math.sin(a) * math.sin(b)))
    for i in range(n):
        for j in range(2 * n): k = (j + 1) % (2 * n); F.append((i * 2 * n + j, i * 2 * n + k, (i + 1) * 2 * n + k, (i + 1) * 2 * n + j))
    return np.array(V) * r + c, F
if STAGE != 'raw':
    H = parts[1][0]; mid = np.abs(H[:, 0]) < .004; nc = H[mid][np.argmax(H[mid][:, 2])]; print('INFO nose', nc, 'eyes', eyeC, eyeR)
    def skin(x, y):  # front surface of the face at x, y
        k = np.argsort((H[:, 0] - x) ** 2 + (H[:, 1] - y) ** 2 + (H[:, 2] < nc[2] - .06) * 9)[:4]; return H[k][:, 2].max()
    for s in (1, -1):
        for i in range(3):
            y = nc[1] - .010 - i * .0042; x = s * (.0135 + i * .001); z = skin(x, y) - .002; q = (.55 - .25 * i); P = [(x + s * .058 * t * math.cos(.15), y + .058 * t * (math.sin(q * .55) - .10) - .012 * t * t, z - .024 * t * t + .002 * t) for t in np.linspace(0, 1, 9)]
            V, F = tube(P, .00062, .00022); add(V, F, P_WHISK, one('Head_M', len(V)))
    col = parts[6]; c = col[0]; adj = list(range(len(c)))   # the bell is its own loose piece of the collar
    def root(i):
        while adj[i] != i: adj[i] = adj[adj[i]]; i = adj[i]
        return i
    for f in col[1]:
        for i in f[1:]: adj[root(i)] = root(f[0])
    r = np.array([root(i) for i in range(len(c))])
    for g in np.unique(r): q = c[r == g]; print('INFO collar piece', len(q), q.min(0).round(4), q.max(0).round(4)); col[2][r == g] = P_COLLAR if np.ptp(q[:, 0]) > .05 else P_BELL

# ------------------------------------------------------------------ toe beans: every pad is a full pillow of its own, half sunk into the sole. src\flesh.h carries each one along in one piece, so nothing ever flattens it
BEAN = {}
def bean(c, ry, outline, wgt, no, m=28, n=9):
    """outline(u) is how far the pad reaches in the direction u = (x, z); half of it bulges out of the sole"""
    V = [(c[0], c[1] - ry, c[2])]; F = []
    for i in range(1, 2 * n):
        a = math.pi * i / (2 * n); q = math.sin(a) ** .72
        for j in range(m): b = 2 * math.pi * j / m; u = (math.cos(b), math.sin(b)); r = outline(u) * q; V.append((c[0] + u[0] * r, c[1] - ry * math.cos(a), c[2] + u[1] * r))
    V.append((c[0], c[1] + ry, c[2])); last = len(V) - 1; F += [(0, 1 + (j + 1) % m, 1 + j) for j in range(m)]
    for i in range(2 * n - 2): F += [(1 + i * m + j, 1 + i * m + (j + 1) % m, 1 + (i + 1) * m + (j + 1) % m, 1 + (i + 1) * m + j) for j in range(m)]
    k = 1 + (2 * n - 2) * m; F += [(last, k + j, k + (j + 1) % m) for j in range(m)]
    BEAN[len(parts)] = no; add(V, F, P_BEAN, np.tile(wgt, (len(V), 1)))
def lobes(C):   # one soft outline around several circles (x, z, radius), all of them reaching over the middle
    def f(u): e = [u[0] * x + u[1] * z + math.sqrt(max(1e-12, r * r - x * x - z * z + (u[0] * x + u[1] * z) ** 2)) for x, z, r in C]; return math.log(sum(math.exp(q * 1600) for q in e)) / 1600
    return f
if STAGE != 'raw':
    no = 0; SV, SW = parts[0][0], parts[0][3]
    for s, sg in (('_L', 1), ('_R', -1)):
        for base, tips in (('Fingers1', ['IndexFinger3', 'MiddleFinger3', 'RingFinger3', 'PinkyFinger3']), ('Toes1', ['IndexToe2', 'MiddleToe2', 'RingToe2', 'PinkyToe2'])):
            c = jn(base + s); paw = np.where((np.hypot(SV[:, 0] - c[0], SV[:, 2] - c[2]) < .045) & (SV[:, 1] < .016) & (SV[:, 0] * sg > 0))[0]; Q = SV[paw]; print('INFO paw', base + s, c.round(4), Q.min(0).round(4), Q.max(0).round(4)); mx = (Q[:, 0].min() + Q[:, 0].max()) / 2
            def put(x, z, ry, outline):
                global no
                d = np.hypot(Q[:, 0] - x, Q[:, 2] - z); near = Q[d < max(.0035, d.min() + .0015)]; y = near[:, 1].min(); k = paw[np.argsort(d + (Q[:, 1] - y) * 2)[:10]]; no += 1; bean((x, y + .0006, z), ry, outline, SW[k].mean(0), no)
            for t in tips: p = jn(t + s); print('INFO  toe', t + s, p.round(4)); put(p[0], p[2] + (.0015 if base[0] == 'F' else .0060), .0040, lobes([(0, .0010, .0036), (0, -.0010, .0038)]))
            zc = np.mean([jn(t + s)[2] for t in tips]) - .0175; put(mx, zc, .0046, lobes([(0, .0030, .0068), (.0052, -.0022, .0066), (-.0052, -.0022, .0066), (0, -.0030, .0066)]))

# the lining of the mouth becomes a piece of its own, so the edge of the lips stays sharp
V, F, _, W = parts[1]; parts[1][1] = FACEF; u = sorted({i for f in MOUTHF for i in f}); at = {a: i for i, a in enumerate(u)}; add(V[u], [tuple(at[i] for i in f) for f in MOUTHF], P_MOUTH, W[u])

# ------------------------------------------------------------------ join, normals, four joints a vertex
off = 0; VV, FF, PP, WW = [], [], [], []
BN = np.concatenate([np.full(len(q[0]), BEAN.get(i, 0)) for i, q in enumerate(parts)])   # which pad, 1 to 20
for V, F, p, W in parts: VV.append(V); PP.append(p); WW.append(W); FF += [tuple(i + off for i in f) for f in F]; off += len(V)
V = np.concatenate(VV); P = np.concatenate(PP); W = np.concatenate(WW)
if STAGE != 'raw':  # stand on the ground, middle between the paws
    lo = V[:, 1].min(); V[:, 1] -= lo; J[:, 1] -= lo; mz = (J[idx['Fingers1_L']][2] + J[idx['Toes1_L']][2]) / 2; V[:, 2] -= mz; J[:, 2] -= mz; eyeC = [c - np.array([0, lo, mz]) for c in eyeC]
T = np.array([(f[0], f[i], f[i + 1]) for f in FF for i in range(1, len(f) - 1)]); fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); good = np.linalg.norm(fn, axis=1) > 1e-12; T = T[good]; fn = fn[good]
N = np.zeros_like(V)
for k in range(3): np.add.at(N, T[:, k], fn)
N /= np.maximum(np.linalg.norm(N, axis=1), 1e-12)[:, None]
for p in [i for i in range(12) if i != P_MOUTH]:   # every closed part must face outwards; the mouth belongs to the head's skin
    m = (P == p) | ((P == P_MOUTH) & (p == P_COAT))
    if m.any(): t = m[T[:, 0]]; vol = np.einsum('ij,ij->', V[T[t, 0]], np.cross(V[T[t, 1]], V[T[t, 2]])); print('INFO facing', p, 'out' if vol > 0 else 'IN, turned')
    if m.any() and vol < 0: N[m] *= -1; T[t] = T[t][:, ::-1]
o = np.argsort(-W, 1)[:, :4]; w = np.take_along_axis(W, o, 1); w /= np.maximum(w.sum(1, keepdims=True), 1e-9); wi = np.round(w * 255).astype(int); wi[:, 0] += 255 - wi.sum(1)
with open('data/cat.bin', 'wb') as f:
    f.write(b'GATO' + struct.pack('<4I', 1, len(names), len(V), len(T) * 3))
    for i, n in enumerate(names): f.write(n.encode()[:23].ljust(24, b'\0') + struct.pack('<i3f', parent[i], *J[i]))
    f.write(struct.pack('<12f', *eyeC[0], *eyeR[0], *eyeC[1], *eyeR[1])); r = np.zeros(len(V), dtype=[('p', '<f4', 3), ('n', '<f4', 3), ('k', 'u1', 4), ('j', 'u1', 4), ('w', 'u1', 4)]); r['p'] = V; r['n'] = N; r['k'][:, 0] = P; r['k'][:, 1] = BN;r['j'] = o; r['w'] = wi; f.write(r.tobytes()); f.write(T.astype('<u4').tobytes())
print('INFO cat', len(names), 'joints', len(V), 'verts', len(T), 'tris', os.path.getsize('data/cat.bin'), 'bytes; box', V.min(0).round(3), V.max(0).round(3))
for n in names:
    if not any(q in n for q in ('Index', 'Middle', 'Ring', 'Pinky', '_R')): print('INFO J', n, J[idx[n]].round(4))

# ------------------------------------------------------------------ pictures
me = bpy.data.meshes.new('cat'); me.from_pydata([(v[0], -v[2], v[1]) for v in V], [], T.tolist()); ob = bpy.data.objects.new('cat', me);
for x in list(sc.objects): x.hide_render = True
sc.collection.objects.link(ob); COL = ['d98b45', '7fae4a', '7fae4a', 'd07a78', 'e9b7a4', 'c23b30', 'f6f0e2', 'e6b84a', '3a2626', 'd07a78', 'f6f0e2', 'fd84f9']
for h in COL: m = bpy.data.materials.new(h); m.diffuse_color = tuple((int(h[i:i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)) + (1,); me.materials.append(m)
me.polygons.foreach_set('material_index', P[T[:, 0]].astype(np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(T), bool)); me.update()
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.clip_start = .001
sc.render.engine = 'BLENDER_WORKBENCH'; sc.render.resolution_x = 800; sc.render.resolution_y = 600; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'; sc.render.film_transparent = False; sc.world = bpy.data.worlds.new('w'); sc.world.color = (.5, .6, .65); px = []
def shot(d, c, s):
    d = Vector((d[0], -d[2], d[1])).normalized(); c = Vector((c[0], -c[2], c[1])); cam.location = c + d * 3; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.data.ortho_scale = s; sc.render.filepath = os.path.abspath('obj/t.png'); bpy.ops.render.render(write_still=True); im = bpy.data.images.load(sc.render.filepath, check_existing=False); a = np.empty(800 * 600 * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); a = a.reshape(600, 800, 4); a[..., 3] = 1; px.append(a)
hc = (eyeC[0] + eyeC[1]) / 2; mid = (V.min(0) + V.max(0)) / 2; mid2 = np.array([0, .15, .02])
shot((1, 0, 0), mid, .95); shot((.8, .3, .9), mid2, .5); shot((0, 0, 1), hc, .26); shot((.8, .15, .8), hc, .26); shot((1, 0, 0), hc, .26); shot((0, -1, .1), mid2, .5)
a = np.concatenate([np.concatenate(px[3:], 1), np.concatenate(px[:3], 1)], 0); im = bpy.data.images.new('o', a.shape[1], a.shape[0]); im.pixels.foreach_set(a.ravel().copy()); im.update(); im.filepath_raw = os.path.abspath('obj/cat_%s.png' % STAGE); im.file_format = 'PNG'; im.save()
if STAGE != 'raw':   # the soles
    px.clear()
    for n in ('Fingers1_L', 'Toes1_L'): c = jn(n); c[1] = .004; shot((0, -1, .02), c, .075); shot((.5, -.55, .7), c, .075); shot((.6, .12, .8), c + np.array([0, .012, 0]), .10)
    a = np.concatenate([np.concatenate(px[:3], 1), np.concatenate(px[3:], 1)], 0); im = bpy.data.images.new('o2', a.shape[1], a.shape[0]); im.pixels.foreach_set(a.ravel().copy()); im.update(); im.filepath_raw = os.path.abspath('obj/cat_soles.png'); im.file_format = 'PNG'; im.save()
