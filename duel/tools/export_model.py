# Converts a Mixamo FBX (skinned mesh + one animation) into duel's model format:
#   <out>.mdl  header, vertices (game units, x forward, z up), triangle indices, per-frame skin matrices, right-hand poses
#   <out>.jpg  texture atlas: each material's diffuse map side by side
# Run: blender -b -P tools/export_model.py -- in.fbx out_basename [atlas_cell_px]
import bpy, sys, struct, math
from mathutils import Matrix, Vector
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
CELL = int(argv[2]) if len(argv) > 2 else 1024
SCALE = 32.0  # Quake units per metre: a 1.87 m model stands 60 units tall

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
mesh_obj = next(o for o in bpy.data.objects if o.type == 'MESH')
me = mesh_obj.data
scene = bpy.context.scene
C = Matrix.Rotation(math.pi / 2, 4, 'Z') @ Matrix.Scale(SCALE, 4)  # blender (-y forward) -> game (+x forward)
Ci = C.inverted()
Crot = Matrix.Rotation(math.pi / 2, 3, 'Z')

# bones that actually skin something
vg_names = [g.name for g in mesh_obj.vertex_groups]
bones = [n for n in vg_names if n in arm.data.bones]
bidx = {n: i for i, n in enumerate(bones)}
gmap = {g.index: bidx.get(g.name, -1) for g in mesh_obj.vertex_groups}
print("skin bones", len(bones))

# the uv layer the materials sample
uvl = me.uv_layers[0]
for l in me.uv_layers:
    us = [d.uv for d in l.data]
    if us:
        print("uv", l.name, "u", min(u.x for u in us), max(u.x for u in us), "v", min(u.y for u in us), max(u.y for u in us))
nmat = max(1, len(me.materials))
SINGLE = "single" in argv  # every material shares the first material's texture (they're variants of one map)
if SINGLE:
    nmat = 1

Mw = mesh_obj.matrix_world.copy()
M3 = Mw.to_3x3()
me.calc_loop_triangles()
cn = me.corner_normals if hasattr(me, "corner_normals") else None
verts, index, vkey = [], [], {}
for tri in me.loop_triangles:
    mat = tri.material_index
    for li in tri.loops:
        vi = me.loops[li].vertex_index
        uv = uvl.data[li].uv
        n = cn[li].vector if cn is not None else me.loops[li].normal
        key = (vi, round(uv.x, 5), round(uv.y, 5), mat, round(n.x, 3), round(n.y, 3), round(n.z, 3))
        k = vkey.get(key)
        if k is None:
            k = len(verts)
            vkey[key] = k
            p = C @ (Mw @ me.vertices[vi].co)
            nn = (Crot @ (M3 @ Vector(n))).normalized()
            u = min(max(uv.x, 0.0), 1.0)
            v = min(max(uv.y, 0.0), 1.0)
            gu = (u + (0 if SINGLE else mat)) / nmat
            gv = 1.0 - v
            ws = sorted([(g.weight, gmap[g.group]) for g in me.vertices[vi].groups if gmap.get(g.group, -1) >= 0], reverse=True)[:4]
            tot = sum(w for w, _ in ws) or 1.0
            ws = [(w / tot, b) for w, b in ws] + [(0.0, 0)] * (4 - len(ws))
            verts.append((p, nn, (gu, gv), ws))
        index.append(k)
print("verts", len(verts), "tris", len(index) // 3)

# animation
act = arm.animation_data.action if arm.animation_data else None
f0, f1 = (int(act.frame_range[0]), int(act.frame_range[1])) if act else (1, 1)
A = arm.matrix_world.copy()
Ai = A.inverted()
bind_inv = [arm.data.bones[n].matrix_local.inverted() for n in bones]
hand = arm.pose.bones.get("mixamorig:RightHand")
frames, hands = [], []
for f in range(f0, f1 + 1):
    scene.frame_set(f)
    fm = []
    for i, n in enumerate(bones):
        S = C @ A @ arm.pose.bones[n].matrix @ bind_inv[i] @ Ai @ Ci
        fm.append(S)
    frames.append(fm)
    hands.append(C @ A @ hand.matrix if hand else Matrix.Identity(4))
fps = scene.render.fps / scene.render.fps_base
print("frames", len(frames), "fps", fps)

def m34(m):
    return [m[r][c] for r in range(3) for c in range(4)]

with open(out + ".mdl", "wb") as fo:
    fo.write(b"DMDL")
    fo.write(struct.pack("<IIIIIf", 1, len(verts), len(index), len(bones), len(frames), fps))
    for p, n, uv, ws in verts:
        fo.write(struct.pack("<8f", p.x, p.y, p.z, n.x, n.y, n.z, uv[0], uv[1]))
        fo.write(struct.pack("<4B", *[b for _, b in ws]))
        fo.write(struct.pack("<4f", *[w for w, _ in ws]))
    fo.write(struct.pack("<%dI" % len(index), *index))
    for fm in frames:
        for S in fm:
            fo.write(struct.pack("<12f", *m34(S)))
    for H in hands:
        fo.write(struct.pack("<12f", *m34(H)))

# texture atlas from each material's base colour image
cells = []
for m in me.materials:
    img = None
    if m and m.node_tree:
        bsdf = next((n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        if bsdf and bsdf.inputs['Base Color'].is_linked:
            nd = bsdf.inputs['Base Color'].links[0].from_node
            if nd.type == 'TEX_IMAGE':
                img = nd.image
        if img is None:
            img = next((n.image for n in m.node_tree.nodes if n.type == 'TEX_IMAGE' and n.image and 'diffuse' in n.image.filepath.lower()), None)
    print("material", m.name if m else None, "->", img.filepath if img else None)
    if img is None:
        cells.append(np.ones((CELL, CELL, 4), np.float32))
        continue
    c = img.copy()
    c.scale(CELL, CELL)
    cells.append(np.array(c.pixels[:], np.float32).reshape(CELL, CELL, 4))
    if SINGLE:
        break
atlas = np.concatenate(cells, axis=1)
ai = bpy.data.images.new("atlas", atlas.shape[1], atlas.shape[0], alpha=False)
ai.pixels = atlas.ravel()
ai.filepath_raw = out + ".jpg"
ai.file_format = 'JPEG'
scene.render.image_settings.quality = 88
try:
    ai.save(filepath=out + ".jpg", quality=88)
except TypeError:
    ai.save()
print("atlas", atlas.shape)
