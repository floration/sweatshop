# Developer helper: film strips of the walk and run in another_cat_rigged_animated.fbx, plus joint paths, as motion reference.
import bpy, sys, os, math, numpy as np
from mathutils import Vector, Matrix
os.makedirs('obj', exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.abspath('uploads/another_cat_rigged_animated.fbx'))
sc = bpy.context.scene
for o in list(sc.objects):
    if o.name in ('Plane', 'eye'): bpy.data.objects.remove(o)
arm = bpy.data.objects['Armature']; cat = bpy.data.objects['Cat']
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.clip_end = 500
sc.render.engine = 'BLENDER_WORKBENCH'; W, H = 480, 330; sc.render.resolution_x = W; sc.render.resolution_y = H; sc.display.shading.light = 'STUDIO'; sc.display.shading.show_cavity = True; sc.render.film_transparent = False
def act(n):
    a = bpy.data.actions['Armature|Armature|' + n]; arm.animation_data_create(); arm.animation_data.action = a
    if a.slots: arm.animation_data.action_slot = a.slots[0]
def pts(): dg = bpy.context.evaluated_depsgraph_get(); e = cat.evaluated_get(dg); m = e.to_mesh(); v = np.empty(len(m.vertices) * 3); m.vertices.foreach_get('co', v); M = np.array(e.matrix_world); v = v.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]; e.to_mesh_clear(); return v
act('Walk'); sc.frame_set(1); v = pts(); lo, hi = v.min(0), v.max(0); print('INFO box', lo.round(2), hi.round(2)); C = Vector((lo + hi) / 2); cam.data.ortho_scale = float((hi - lo).max()) * 1.35
def look(d):
    d = d.normalized(); cam.location = C + d * 100; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
def shot():
    sc.render.filepath = os.path.abspath('obj/tmp.png'); bpy.ops.render.render(write_still=True); im = bpy.data.images.load(sc.render.filepath, check_existing=False); a = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); return a.reshape(H, W, 4)
def save(tiles, cols, path):
    while len(tiles) % cols: tiles.append(np.ones((H, W, 4), np.float32))
    a = np.concatenate([np.concatenate(tiles[i:i + cols], 1) for i in range(0, len(tiles), cols)][::-1], 0).astype(np.float32); im = bpy.data.images.new('s', a.shape[1], a.shape[0]); im.pixels.foreach_set(a.ravel().copy()); im.update(); im.filepath_raw = os.path.abspath(path); im.file_format = 'PNG'; im.save()
for n, fr in (('Walk', range(1, 28, 3)), ('run', range(1, 16, 2))):
    act(n); t = []
    for f in fr: sc.frame_set(f); look(Vector((1, 0, 0))); t.append(shot())
    save(t, 3, 'obj/strip_%s.png' % n)
    for f in range(1, 29 if n == 'Walk' else 16, 2 if n == 'Walk' else 1):
        sc.frame_set(f); o = []
        for b in ('Hip', 'Neck', 'Head', 'Toe_Pointer_L_front', 'Toe_Pointer_L_front.002', 'Toe_back_L_Pointer', 'Toe_back_L_Pointer.002', 'Tail.007'): p = arm.matrix_world @ arm.pose.bones[b].head; o.append('%s y%.2f z%.2f' % (b[-9:], p.y, p.z))
        print('INFO', n, f, ' | '.join(o))
act('Walk'); sc.frame_set(1); t = []
for d in ((1, 0, 0), (0, -1, 0), (.7, -.7, .45), (-.7, .7, .7)): look(Vector(d)); t.append(shot())
save(t, 2, 'obj/cat2_views.png')
