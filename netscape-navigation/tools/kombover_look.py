# What is inside the models of obj\rocketbox: bones, materials, face shapes, and the vest in the texture. Only for the Mortal Kombover picture.
import bpy, sys, os
src, out = [os.path.abspath(p) for p in sys.argv[sys.argv.index('--') + 1:][:2]]
os.makedirs(out, exist_ok=True)
log = open(os.path.join(out, 'look.txt'), 'w')
for name in ('bm4_facial', 'bm1', 'bm6', 'bm3'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(src, name + '.fbx'))
    print('=====', name, file=log)
    for o in bpy.data.objects:
        print(o.type, o.name, [round(v, 3) for v in o.matrix_world.translation], [round(v, 4) for v in o.scale], [round(v, 2) for v in o.dimensions], file=log)
        if o.type == 'ARMATURE':
            for b in o.data.bones:
                h, t = o.matrix_world @ b.head_local, o.matrix_world @ b.tail_local
                print('  ', b.name, '<', b.parent.name if b.parent else '-', [round(v, 3) for v in h], [round(v, 3) for v in t], file=log)
        if o.type == 'MESH':
            print('  polys', len(o.data.polygons), [m.name for m in o.data.materials], file=log)
            if o.data.shape_keys: print('  shapes', [k.name for k in o.data.shape_keys.key_blocks], file=log)
for n in ('m015_body_color', 'm015_head_color', 'm005_opacity_color'):
    im = bpy.data.images.load(os.path.join(src, n + '.tga'))
    im.scale(1024, 1024)
    im.filepath_raw = os.path.join(out, n + '.png'); im.file_format = 'PNG'; im.save()
log.close()
