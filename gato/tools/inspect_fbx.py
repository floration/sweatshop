# Developer helper: prints what is inside a rigged FBX and renders a contact sheet of it.
# blender -b -P tools/inspect_fbx.py -- uploads/Cat.fbx obj/look_cat
import bpy, sys, os, math
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]
src, out = os.path.abspath(a[0]), os.path.abspath(a[1])
os.makedirs(os.path.dirname(out), exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
sc = bpy.context.scene
print('INFO fps', sc.render.fps)
arms = [o for o in sc.objects if o.type == 'ARMATURE']; ms = [o for o in sc.objects if o.type == 'MESH']
for o in sc.objects: print('INFO obj', o.type, o.name, 'parent', o.parent.name if o.parent else None, 'scale', tuple(round(x, 4) for x in o.matrix_world.to_scale()))
for m in ms:
    bb = [m.matrix_world @ Vector(c) for c in m.bound_box]
    print('INFO mesh', m.name, len(m.data.vertices), 'v', len(m.data.polygons), 'f', 'min', [round(min(b[i] for b in bb), 3) for i in range(3)], 'max', [round(max(b[i] for b in bb), 3) for i in range(3)], 'mats', [x.name if x else None for x in m.data.materials], 'groups', len(m.vertex_groups), 'mods', [x.type for x in m.modifiers], 'keys', len(m.data.shape_keys.key_blocks) if m.data.shape_keys else 0)
for r in arms:
    print('INFO arm', r.name, len(r.data.bones), 'bones')
    for b in r.data.bones:
        h = r.matrix_world @ b.head_local; t = r.matrix_world @ b.tail_local
        print('INFO bone', b.name, '<', b.parent.name if b.parent else '-', [round(x, 3) for x in h], [round(x, 3) for x in t])
for ac in bpy.data.actions: print('INFO action', ac.name, [round(x, 1) for x in ac.frame_range])
for im in bpy.data.images: print('INFO image', im.name, im.filepath, im.size[:])
# contact sheet
bpy.context.view_layer.update()
pts = [m.matrix_world @ Vector(c) for m in ms for c in m.bound_box]
lo = Vector([min(p[i] for p in pts) for i in range(3)]); hi = Vector([max(p[i] for p in pts) for i in range(3)]); c = (lo + hi) / 2; s = (hi - lo).length
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = s; cam.data.clip_end = s * 20; cam.data.clip_start = s * .001
sc.render.engine = 'BLENDER_WORKBENCH'; sc.render.resolution_x = 900; sc.render.resolution_y = 700; sc.display.shading.light = 'STUDIO'; sc.display.shading.show_cavity = True
if len(a) > 2:
    r = arms[0]
    if not r.animation_data: r.animation_data_create()
for k, d in {'side': (1, 0, 0), 'front': (0, -1, 0), 'three': (.7, -.7, .4), 'top': (0, 0.001, 1)}.items():
    d = Vector(d).normalized(); cam.location = c + d * s * 3; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = out + '_' + k + '.png'; bpy.ops.render.render(write_still=True)
