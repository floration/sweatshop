# Headless Blender: liquid pours into a silk hammock strung between gold posts.
# Cloth is baked first (sagging under a hidden weight timed to the pour), then the
# Mantaflow liquid is baked using the deforming cloth as an effector, so the water
# pools in the sheet and spills over the edges.
# Run: blender -b -P splash.py [-- STILL_FRAME]
import bpy, bmesh, math, os, sys

OUT = os.path.dirname(os.path.abspath(__file__))
CACHE = os.path.join(OUT, "fluidcache")
FPS, END = 30, 150
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.fps = FPS
sc.frame_start, sc.frame_end = 1, END

def new_mat(name):
    m = bpy.data.materials.new(name)
    try: m.use_nodes = True
    except Exception: pass
    return m, m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]

def setin(node, names, val):
    for nm in (names if isinstance(names, (list, tuple)) else [names]):
        if nm in node.inputs:
            node.inputs[nm].default_value = val; return

def ramp(nodes, stops):
    r = nodes.new("ShaderNodeValToRGB"); els = r.color_ramp.elements
    els[0].position, els[0].color = stops[0][0], (*stops[0][1], 1)
    els[1].position, els[1].color = stops[-1][0], (*stops[-1][1], 1)
    for pos, col in stops[1:-1]:
        e = els.new(pos); e.color = (*col, 1)
    return r

# ---------------------------------------------------------------- materials
gold, n, l, p = new_mat("gold")
setin(p, "Base Color", (1.0, 0.71, 0.29, 1)); setin(p, "Metallic", 1.0); setin(p, "Roughness", 0.2)

silk, n, l, p = new_mat("silk")
wv = n.new("ShaderNodeTexWave"); wv.inputs["Scale"].default_value = 12; setin(wv, "Distortion", 1.5)
uv = n.new("ShaderNodeTexCoord"); l.new(uv.outputs["UV"], wv.inputs["Vector"])
cr = ramp(n, [(0.0, (0.02, 0.05, 0.3)), (0.88, (0.03, 0.08, 0.4)), (0.93, (0.95, 0.75, 0.3)), (1.0, (0.95, 0.75, 0.3))])
l.new(wv.outputs["Fac"], cr.inputs["Fac"]); l.new(cr.outputs["Color"], p.inputs["Base Color"])
setin(p, "Roughness", 0.3); setin(p, ["Sheen Weight", "Sheen"], 1.0); setin(p, ["Coat Weight", "Clearcoat"], 0.3)

water, n, l, p = new_mat("water")
setin(p, "Base Color", (0.75, 0.9, 1.0, 1)); setin(p, "Roughness", 0.02)
setin(p, ["Transmission Weight", "Transmission"], 1.0); setin(p, "IOR", 1.33)
for attr, val in (("surface_render_method", 'DITHERED'), ("use_raytrace_refraction", True), ("use_screen_refraction", True)):
    try: setattr(water, attr, val)
    except Exception: pass

marble, n, l, p = new_mat("marble")
nz = n.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 1.5; nz.inputs["Detail"].default_value = 12; setin(nz, "Distortion", 3.0)
wv = n.new("ShaderNodeTexWave"); wv.inputs["Scale"].default_value = 1.2; setin(wv, "Distortion", 14.0); setin(wv, "Detail", 6.0)
l.new(nz.outputs["Color"], wv.inputs["Vector"])
mr = ramp(n, [(0.0, (0.75, 0.74, 0.72)), (0.55, (0.8, 0.79, 0.77)), (0.62, (0.15, 0.15, 0.17)), (0.66, (0.8, 0.79, 0.77)), (1.0, (0.78, 0.77, 0.75))])
l.new(wv.outputs["Fac"], mr.inputs["Fac"]); l.new(mr.outputs["Color"], p.inputs["Base Color"])
setin(p, "Roughness", 0.15)

def active(): return bpy.context.active_object
def give(o, m): o.data.materials.append(m); return o
def smooth(o):
    for poly in o.data.polygons: poly.use_smooth = True

# ---------------------------------------------------------------- set
bpy.ops.mesh.primitive_plane_add(size=30); floor = give(active(), marble)

H, HALF = 1.15, 0.8          # hammock height, half-size
for sx in (-1, 1):
    for sy in (-1, 1):
        bpy.ops.mesh.primitive_cylinder_add(radius=0.035, depth=H + 0.15, vertices=32, location=(sx * HALF, sy * HALF, (H + 0.15) / 2))
        o = give(active(), gold); smooth(o)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.06, location=(sx * HALF, sy * HALF, H + 0.15))
        o = give(active(), gold); smooth(o)

# cloth hammock, corners pinned
bpy.ops.mesh.primitive_grid_add(x_subdivisions=56, y_subdivisions=56, size=HALF * 2, location=(0, 0, H))
cloth = give(active(), silk); smooth(cloth)
vg = cloth.vertex_groups.new(name="pin")
corner = [v.index for v in cloth.data.vertices
          if abs(abs(v.co.x) - HALF) < 1e-4 and abs(abs(v.co.y) - HALF) < 1e-4]
edge = [v.index for v in cloth.data.vertices
        if (abs(abs(v.co.x) - HALF) < 1e-4 or abs(abs(v.co.y) - HALF) < 1e-4)
        and (abs(abs(v.co.x) - HALF) < 0.06 and abs(abs(v.co.y) - HALF) < 0.06)]
vg.add(list(set(corner + edge)), 1.0, 'REPLACE')
cm = cloth.modifiers.new("cloth", 'CLOTH'); cs = cm.settings
cs.quality = 8; cs.mass = 0.3
cs.tension_stiffness = cs.compression_stiffness = 12; cs.shear_stiffness = 6; cs.bending_stiffness = 0.1
cs.vertex_group_mass = "pin"
cs.air_damping = 2.0
cm.collision_settings.distance_min = 0.01
cm.point_cache.frame_start, cm.point_cache.frame_end = 1, END
sol = cloth.modifiers.new("thick", 'SOLIDIFY'); sol.thickness = 0.02; sol.offset = 0

# hidden "weight of the water": a sphere that presses the sheet down as the pour lands
bpy.ops.mesh.primitive_uv_sphere_add(radius=0.42, location=(0, 0, H + 0.45))
weight = active(); weight.hide_render = True; weight.display_type = 'WIRE'
weight.modifiers.new("col", 'COLLISION'); weight.collision.thickness_outer = 0.01
for f, z in ((1, H + 0.45), (22, H + 0.44), (70, H - 0.12), (110, H - 0.18)):
    weight.location.z = z; weight.keyframe_insert("location", index=2, frame=f)

# ---------------------------------------------------------------- liquid
bpy.ops.mesh.primitive_cube_add(size=2, location=(0, 0, 1.3))
domain = active(); domain.scale = (1.5, 1.5, 1.3)
dm = domain.modifiers.new("fluid", 'FLUID'); dm.fluid_type = 'DOMAIN'
ds = dm.domain_settings
ds.domain_type = 'LIQUID'
ds.resolution_max = 110
ds.use_mesh = True
ds.cache_type = 'ALL'
ds.cache_directory = CACHE
ds.cache_frame_start, ds.cache_frame_end = 1, END
for side in ("front", "back", "left", "right", "top"):   # open sides: spilled water drains away
    try: setattr(ds, "use_collision_border_" + side, False)
    except Exception: pass
try: ds.use_collision_border_bottom = True
except Exception: pass
try: ds.use_flip_particles = True
except Exception: pass
try: ds.particle_radius = 1.2
except Exception: pass
give(domain, water)
smooth(domain)

bpy.ops.mesh.primitive_uv_sphere_add(radius=0.065, location=(0.05, 0.0, 2.3))
spout = active(); spout.hide_render = True; spout.display_type = 'WIRE'
fm = spout.modifiers.new("fluid", 'FLUID'); fm.fluid_type = 'FLOW'
fs = fm.flow_settings
fs.flow_type = 'LIQUID'; fs.flow_behavior = 'INFLOW'
fs.use_initial_velocity = True; fs.velocity_coord = (0, 0, -2.0)
# shut the pour off by yanking the spout out of the domain
for f, z in ((1, 2.3), (38, 2.3), (39, 8.0)):
    spout.location.z = z; spout.keyframe_insert("location", index=2, frame=f)
try:
    for fc in spout.animation_data.action.fcurves:
        for k in fc.keyframe_points: k.interpolation = 'CONSTANT'
except Exception:
    pass

em = cloth.modifiers.new("fluid", 'FLUID'); em.fluid_type = 'EFFECTOR'
es = em.effector_settings
es.effector_type = 'COLLISION'
try: es.use_plane_init = True
except Exception: pass
try: es.subframes = 1
except Exception: pass
for o in [ob for ob in sc.objects if ob.type == 'MESH' and ob.data.materials and ob.data.materials[0] == gold]:
    e = o.modifiers.new("fluid", 'FLUID'); e.fluid_type = 'EFFECTOR'

# ---------------------------------------------------------------- lights / world / camera
world = bpy.data.worlds.new("w"); sc.world = world
try: world.use_nodes = True
except Exception: pass
nt = world.node_tree
bg = nt.nodes["Background"]
sky = nt.nodes.new("ShaderNodeTexGradient")
mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Rotation"].default_value = (0, math.radians(90), 0)
tc_ = nt.nodes.new("ShaderNodeTexCoord")
wr = ramp(nt.nodes, [(0.0, (0.01, 0.012, 0.02)), (0.5, (0.05, 0.07, 0.12)), (1.0, (0.25, 0.3, 0.4))])
nt.links.new(tc_.outputs["Generated"], mp.inputs["Vector"]); nt.links.new(mp.outputs["Vector"], sky.inputs["Vector"])
nt.links.new(sky.outputs["Fac"], wr.inputs["Fac"]); nt.links.new(wr.outputs["Color"], bg.inputs["Color"])

def light(kind, loc, energy, col, rot=(0, 0, 0), size=1.0):
    d = bpy.data.lights.new(kind, kind); d.energy = energy; d.color = col
    if hasattr(d, "size"): d.size = size
    o = bpy.data.objects.new(kind, d); sc.collection.objects.link(o)
    o.location, o.rotation_euler = loc, rot
light('AREA', (-3, -3, 4), 900, (1.0, 0.93, 0.85), (math.radians(45), 0, math.radians(-45)), 3)
light('AREA', (3, 2.5, 2.5), 500, (0.4, 0.65, 1.0), (math.radians(65), 0, math.radians(130)), 2)
light('AREA', (0, 4, 1.5), 400, (1.0, 0.5, 0.8), (math.radians(-80), 0, 0), 4)

target = bpy.data.objects.new("tgt", None); sc.collection.objects.link(target); target.location = (0, 0, 0.9)
rig = bpy.data.objects.new("rig", None); sc.collection.objects.link(rig)
camd = bpy.data.cameras.new("cam"); camd.lens = 40
camd.dof.use_dof = True; camd.dof.focus_object = target; camd.dof.aperture_fstop = 4
cam = bpy.data.objects.new("cam", camd); sc.collection.objects.link(cam)
cam.parent = rig; cam.location = (0, -4.6, 2.3)
tc = cam.constraints.new('TRACK_TO'); tc.target = target; tc.track_axis = 'TRACK_NEGATIVE_Z'; tc.up_axis = 'UP_Y'
sc.camera = cam
rig.rotation_euler = (0, 0, math.radians(-35)); rig.keyframe_insert("rotation_euler", frame=1)
rig.rotation_euler = (0, 0, math.radians(25)); rig.keyframe_insert("rotation_euler", frame=END)

# ---------------------------------------------------------------- bake: cloth, then liquid
import time
t0 = time.time()
sc.frame_set(1)
with bpy.context.temp_override(scene=sc, point_cache=cm.point_cache):
    bpy.ops.ptcache.bake(bake=True)
print("cloth baked in %.1fs" % (time.time() - t0)); t0 = time.time()

if "nobake" not in argv:
    for o in sc.objects: o.select_set(False)
    bpy.context.view_layer.objects.active = domain; domain.select_set(True)
    with bpy.context.temp_override(scene=sc, object=domain, active_object=domain, selected_objects=[domain]):
        bpy.ops.fluid.bake_all()
    print("fluid baked in %.1fs" % (time.time() - t0))

# ---------------------------------------------------------------- render
r = sc.render
for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
    try: r.engine = eng; break
    except Exception: pass
for attr, val in (("taa_render_samples", 48), ("use_raytracing", True), ("ray_tracing_method", 'SCREEN'), ("use_fast_gi", True)):
    try: setattr(sc.eevee, attr, val)
    except Exception: pass
try: sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Punchy'
except Exception: pass
r.resolution_x = r.resolution_y = 720

if argv:
    sc.frame_set(int(argv[0]))
    try: r.image_settings.media_type = 'IMAGE'
    except Exception: pass
    r.image_settings.file_format = 'PNG'
    r.filepath = os.path.join(OUT, "splash_still.png")
    bpy.ops.render.render(write_still=True)
else:
    try: r.image_settings.media_type = 'VIDEO'
    except Exception: pass
    r.image_settings.file_format = 'FFMPEG'
    r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'; r.ffmpeg.constant_rate_factor = 'HIGH'
    r.filepath = os.path.join(OUT, "splash.mp4")
    bpy.ops.render.render(animation=True)
print("DONE")
