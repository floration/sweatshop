# Headless Blender: silk cloth sim dropping onto a gold monkey + glass orb on a marble stage.
# Procedural shaders, Eevee raytracing. Run: blender -b -P silk.py [-- STILL_FRAME]
import bpy, math, os, sys

OUT = os.path.dirname(os.path.abspath(__file__))
FPS, END = 30, 150
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.fps = FPS
sc.frame_start, sc.frame_end = 1, END

# ------------------------------------------------------------ node helpers
def new_mat(name):
    m = bpy.data.materials.new(name)
    try: m.use_nodes = True
    except Exception: pass
    return m, m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]

def setin(node, names, val):
    for n in (names if isinstance(names, (list, tuple)) else [names]):
        if n in node.inputs:
            node.inputs[n].default_value = val
            return True
    return False

def ramp(nodes, stops):
    r = nodes.new("ShaderNodeValToRGB")
    els = r.color_ramp.elements
    els[0].position, els[0].color = stops[0][0], (*stops[0][1], 1)
    els[1].position, els[1].color = stops[-1][0], (*stops[-1][1], 1)
    for pos, col in stops[1:-1]:
        e = els.new(pos); e.color = (*col, 1)
    return r

def bump(nodes, links, height_out, strength, bsdf):
    b = nodes.new("ShaderNodeBump")
    b.inputs["Strength"].default_value = strength
    links.new(height_out, b.inputs["Height"])
    links.new(b.outputs["Normal"], bsdf.inputs["Normal"])

# gold: brushed, hammered noise driving roughness + bump, thin-film sheen
gold, n, l, p = new_mat("gold")
setin(p, "Base Color", (1.0, 0.71, 0.29, 1)); setin(p, "Metallic", 1.0)
nz = n.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 18; nz.inputs["Detail"].default_value = 8
rr = ramp(n, [(0.35, (0.12, 0.12, 0.12)), (0.7, (0.4, 0.4, 0.4))])
l.new(nz.outputs["Fac"], rr.inputs["Fac"]); l.new(rr.outputs["Color"], p.inputs["Roughness"])
bump(n, l, nz.outputs["Fac"], 0.15, p)
setin(p, "Thin Film Thickness", 300.0)

# iridescent glass orb
glass, n, l, p = new_mat("glass")
setin(p, "Base Color", (0.95, 0.95, 1.0, 1)); setin(p, "Roughness", 0.03)
setin(p, "Metallic", 1.0)
setin(p, "Thin Film Thickness", 520.0); setin(p, "Thin Film IOR", 1.6)
try: glass.surface_render_method = 'DITHERED'
except Exception: pass

# silk: deep red with woven gold stripes and sheen
silk, n, l, p = new_mat("silk")
wv = n.new("ShaderNodeTexWave"); wv.inputs["Scale"].default_value = 14
setin(wv, "Distortion", 2.0)
coord = n.new("ShaderNodeTexCoord"); l.new(coord.outputs["UV"], wv.inputs["Vector"])
cr = ramp(n, [(0.0, (0.35, 0.01, 0.04)), (0.9, (0.45, 0.02, 0.06)), (0.94, (0.9, 0.6, 0.15)), (1.0, (0.9, 0.6, 0.15))])
l.new(wv.outputs["Fac"], cr.inputs["Fac"]); l.new(cr.outputs["Color"], p.inputs["Base Color"])
setin(p, "Roughness", 0.35); setin(p, ["Sheen Weight", "Sheen"], 1.0); setin(p, "Sheen Tint", (1, 0.7, 0.7, 1))
setin(p, ["Coat Weight", "Clearcoat"], 0.2)

# marble floor: distorted noise -> veins
marble, n, l, p = new_mat("marble")
nz = n.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 1.5; nz.inputs["Detail"].default_value = 12
setin(nz, "Distortion", 3.0)
wv = n.new("ShaderNodeTexWave"); wv.inputs["Scale"].default_value = 1.2; setin(wv, "Distortion", 14.0); setin(wv, "Detail", 6.0)
l.new(nz.outputs["Color"], wv.inputs["Vector"])
mr = ramp(n, [(0.0, (0.02, 0.02, 0.025)), (0.55, (0.04, 0.04, 0.05)), (0.62, (0.7, 0.65, 0.55)), (0.66, (0.04, 0.04, 0.05)), (1.0, (0.03, 0.03, 0.035))])
l.new(wv.outputs["Fac"], mr.inputs["Fac"]); l.new(mr.outputs["Color"], p.inputs["Base Color"])
setin(p, "Roughness", 0.12)

stone, n, l, p = new_mat("stone")
setin(p, "Base Color", (0.06, 0.06, 0.07, 1)); setin(p, "Roughness", 0.5)
nz = n.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 40
bump(n, l, nz.outputs["Fac"], 0.2, p)

def neon(name, rgb, strength=25):
    m, n, l, p = new_mat(name)
    setin(p, "Base Color", (0, 0, 0, 1))
    setin(p, ["Emission Color", "Emission"], (*rgb, 1)); setin(p, "Emission Strength", strength)
    return m
cyan, pink = neon("cyan", (0.1, 0.8, 1.0)), neon("pink", (1.0, 0.15, 0.6))

# ------------------------------------------------------------ geometry
def active(): return bpy.context.active_object
def give(o, m): o.data.materials.append(m); return o
def smooth(o):
    for poly in o.data.polygons: poly.use_smooth = True

bpy.ops.mesh.primitive_plane_add(size=30); floor = give(active(), marble)

bpy.ops.mesh.primitive_cylinder_add(radius=0.9, depth=0.5, vertices=96, location=(0, 0, 0.25))
ped = give(active(), stone)
bv = ped.modifiers.new("bevel", 'BEVEL'); bv.width = 0.04; bv.segments = 4

bpy.ops.mesh.primitive_monkey_add(size=0.9, location=(-0.18, 0, 0.92), rotation=(math.radians(-10), 0, math.radians(-15)))
monkey = give(active(), gold); smooth(monkey)
ss = monkey.modifiers.new("sub", 'SUBSURF'); ss.levels = 2; ss.render_levels = 2

bpy.ops.mesh.primitive_uv_sphere_add(radius=0.22, segments=64, ring_count=32, location=(0.55, -0.45, 0.72))
orb = give(active(), glass); smooth(orb)

for i, (r, z, m) in enumerate(((1.5, 1.3, cyan), (1.8, 1.5, pink))):
    bpy.ops.mesh.primitive_torus_add(major_radius=r, minor_radius=0.025, location=(0, 4.0, z), rotation=(math.radians(90), 0, 0),
                                     major_segments=128, minor_segments=12)
    give(active(), m)

for o in (floor, ped, monkey, orb):
    c = o.modifiers.new("col", 'COLLISION')
    o.collision.thickness_outer = 0.015
    o.collision.cloth_friction = 8

# cloth
bpy.ops.mesh.primitive_grid_add(x_subdivisions=80, y_subdivisions=80, size=1.9, location=(-0.25, 0.05, 1.9), rotation=(0, 0, math.radians(20)))
cloth = give(active(), silk); smooth(cloth)
cm = cloth.modifiers.new("cloth", 'CLOTH')
cs = cm.settings
cs.quality = 8
cs.mass = 0.15
cs.tension_stiffness = cs.compression_stiffness = 8
cs.shear_stiffness = 5
cs.bending_stiffness = 0.05
cs.air_damping = 1.5
cm.collision_settings.distance_min = 0.012
cm.collision_settings.collision_quality = 4
cm.point_cache.frame_start, cm.point_cache.frame_end = 1, END
sol = cloth.modifiers.new("thick", 'SOLIDIFY'); sol.thickness = 0.008
sub = cloth.modifiers.new("sub", 'SUBSURF'); sub.levels = 1; sub.render_levels = 2

# ------------------------------------------------------------ light, world, camera
world = bpy.data.worlds.new("w"); sc.world = world
try: world.use_nodes = True
except Exception: pass
bg = world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.004, 0.005, 0.01, 1)

def light(kind, loc, energy, col, rot=(0, 0, 0), size=1.0):
    d = bpy.data.lights.new(kind, kind); d.energy = energy; d.color = col
    if hasattr(d, "size"): d.size = size
    o = bpy.data.objects.new(kind, d); sc.collection.objects.link(o)
    o.location, o.rotation_euler = loc, rot
    return o
light('AREA', (-2.5, -2.5, 3.5), 500, (1.0, 0.9, 0.8), (math.radians(50), 0, math.radians(-45)), 2.5)
light('AREA', (2.8, 1.5, 2.0), 300, (0.3, 0.6, 1.0), (math.radians(70), 0, math.radians(120)), 1.5)
light('SPOT', (0, 0, 5), 800, (1.0, 0.95, 0.9))

target = bpy.data.objects.new("tgt", None); sc.collection.objects.link(target); target.location = (0, 0, 0.75)
rig = bpy.data.objects.new("rig", None); sc.collection.objects.link(rig)
camd = bpy.data.cameras.new("cam"); camd.lens = 45
camd.dof.use_dof = True; camd.dof.focus_object = target; camd.dof.aperture_fstop = 2.8
cam = bpy.data.objects.new("cam", camd); sc.collection.objects.link(cam)
cam.parent = rig; cam.location = (0, -4.2, 1.6)
tc = cam.constraints.new('TRACK_TO'); tc.target = target; tc.track_axis = 'TRACK_NEGATIVE_Z'; tc.up_axis = 'UP_Y'
sc.camera = cam
rig.rotation_euler = (0, 0, math.radians(-30)); rig.keyframe_insert("rotation_euler", frame=1)
rig.rotation_euler = (0, 0, math.radians(30)); rig.keyframe_insert("rotation_euler", frame=END)

# ------------------------------------------------------------ render settings
r = sc.render
for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
    try: r.engine = eng; break
    except Exception: pass
ee = sc.eevee
for attr, val in (("taa_render_samples", 48), ("use_raytracing", True), ("use_shadows", True),
                  ("ray_tracing_method", 'SCREEN'), ("use_fast_gi", True)):
    try: setattr(ee, attr, val)
    except Exception: pass
try:
    ee.ray_tracing_options.resolution_scale = '1'
except Exception: pass
try: sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Punchy'
except Exception: pass
r.resolution_x = r.resolution_y = 720

if argv:
    for f in range(1, int(argv[0]) + 1):
        sc.frame_set(f)
    try: r.image_settings.media_type = 'IMAGE'
    except Exception: pass
    r.image_settings.file_format = 'PNG'
    r.filepath = os.path.join(OUT, "silk_still.png")
    bpy.ops.render.render(write_still=True)
else:
    try: r.image_settings.media_type = 'VIDEO'
    except Exception: pass
    r.image_settings.file_format = 'FFMPEG'
    r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'; r.ffmpeg.constant_rate_factor = 'HIGH'
    r.filepath = os.path.join(OUT, "silk.mp4")
    bpy.ops.render.render(animation=True)
print("DONE")
