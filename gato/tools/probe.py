# prints what the head of uploads\Cat.fbx is made of around the mouth
import bpy, os, numpy as np
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.abspath('uploads/Cat.fbx'))
arm = bpy.data.objects['DeformationSystem']; arm.data.pose_position = 'REST'; K = 6.0
def game(v): v = np.asarray(v, float).reshape(-1, 3); return np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1) * K
def tree(b, d):
    print('P', '  ' * d + b.name, game([arm.matrix_world @ b.head_local])[0].round(4))
    for c in b.children: tree(c, d + 1)
tree(arm.data.bones['Head_M'], 0)
for n in ('polySurface2',):
    o = bpy.data.objects[n]; me = o.data; print('P', n, len(me.vertices), len(me.polygons), 'keys', bool(me.shape_keys))
    V = game([o.matrix_world @ v.co for v in me.vertices]); g = {i: v.name for i, v in enumerate(o.vertex_groups)}
    from collections import Counter
    c = Counter(tuple(sorted(e)) for p in me.polygons for e in p.edge_keys); b = [e for e, k in c.items() if k == 1]; bv = sorted({i for e in b for i in e}); print('P boundary', len(b), V[bv].min(0).round(4), V[bv].max(0).round(4))
    print('P groups', {g[q.group]: 0 for v in me.vertices for q in v.groups if q.weight > .01}.keys())
    mid = [i for i in range(len(V)) if abs(V[i, 0]) < 5e-4]; adj = {i: [] for i in mid}
    for e in me.edges:
        a, d = e.vertices
        if a in adj and d in adj: adj[a].append(d); adj[d].append(a)
    s = max(mid, key=lambda i: V[i, 1]); seen = [s]
    while True:
        nx = [i for i in adj[seen[-1]] if i not in seen]
        if not nx: break
        seen.append(max(nx, key=lambda i: V[i, 2]) if len(seen) == 1 else nx[0])
    print('P section', len(mid), len(seen))
    for i in seen: print('P  s', i, V[i].round(4), {g[q.group]: round(q.weight, 2) for q in me.vertices[i].groups if q.weight > .01})
    f = [i for i in range(len(V)) if V[i, 2] > .235 and .2 < V[i, 1] < .262 and V[i, 0] >= -1e-4]
    for i in sorted(f, key=lambda i: (round(V[i, 0], 3), -V[i, 1])): print('P  f', i, V[i].round(4), [round(q.weight, 2) for q in me.vertices[i].groups if g[q.group] == 'Jaw_M'])
