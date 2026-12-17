# Dumps what an FBX holds (objects, armature bones with parents, mesh skin groups, actions) to a text file.
# Run: blender -b -P tools/inspect_fbx.py -- in.fbx out.txt
import bpy, sys
argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
L = []
for o in bpy.data.objects:
    L.append("object %s type %s parent %s dims %s" % (o.name, o.type, o.parent.name if o.parent else None, tuple(round(d, 3) for d in o.dimensions)))
    if o.type == 'MESH':
        me = o.data
        L.append("  verts %d polys %d groups %d uv %d mats %s" % (len(me.vertices), len(me.polygons), len(o.vertex_groups), len(me.uv_layers), [m.name if m else None for m in me.materials]))
        cnt = {}
        for v in me.vertices:
            for g in v.groups:
                if g.weight > 0.001: cnt[g.group] = cnt.get(g.group, 0) + 1
        L.append("  skinned groups: " + ", ".join("%s:%d" % (o.vertex_groups[i].name, c) for i, c in sorted(cnt.items())))
        for m in me.materials:
            if m and m.node_tree:
                for n in m.node_tree.nodes:
                    if n.type == 'TEX_IMAGE' and n.image: L.append("  tex %s %s %s" % (m.name, n.image.filepath, tuple(n.image.size)))
    if o.type == 'ARMATURE':
        L.append("  matrix_world %s" % [list(map(lambda x: round(x, 3), r)) for r in o.matrix_world])
        for b in o.data.bones:
            h = o.matrix_world @ b.head_local
            L.append("  bone %s parent %s head (%.3f %.3f %.3f) len %.3f" % (b.name, b.parent.name if b.parent else None, h.x, h.y, h.z, b.length))
        ad = o.animation_data
        L.append("  action %s" % (ad.action.name if ad and ad.action else None))
for a in bpy.data.actions:
    L.append("action %s frames %s" % (a.name, tuple(a.frame_range)))
L.append("fps %s" % (bpy.context.scene.render.fps / bpy.context.scene.render.fps_base))
open(out, "w").write("\n".join(L))
