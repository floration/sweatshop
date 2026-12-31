# make.py - makes the models named after "--", or puts everything made so far into assets/models.pak ("pack").
#   blender -b -P tools/make.py -- rifles        (build.bat does this for every line of models.req)
import bpy, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
bpy.ops.wm.read_factory_settings(use_empty=True)
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
WHERE = dict(wheels='vehicles', tank='vehicles',buggy='vehicles', ship='vehicles', apc='vehicles', packs='gear', camp='gear',rifles='guns', arms='guns', bigs='guns', extras='guns', soldier_h='soldiers', soldier_v='soldiers', soldier_a='soldiers')
for a in ARGS:
    if a in ('fast', 'look', 'whole'): continue        # look: preview pictures too, as fast always does; "pack whole" waits until nothing rough is left
    m = __import__('pack' if a == 'pack' else WHERE.get(a) or a); m.make(a)
