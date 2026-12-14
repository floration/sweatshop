# Headless Blender script: builds a stylized b-boy and animates
# toprock -> drop -> windmill -> freeze, renders breakdance.mp4 next to this file.
# Run: blender -b -P breakdance.py
import bpy, math, os

OUT_DIR = os.path.dirname(os.path.abspath(__file__))
FPS = 30
END = 225

# ---------------------------------------------------------------- scene reset
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = FPS
scene.frame_start = 1
scene.frame_end = END

def mat(name, rgb, rough=0.5, emit=None):
    m = bpy.data.materials.new(name)
    try: m.use_nodes = True
    except Exception: pass
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgb, 1)
        bsdf.inputs["Roughness"].default_value = rough
        if emit:
            for key in ("Emission Color", "Emission"):
                if key in bsdf.inputs:
                    bsdf.inputs[key].default_value = (*emit, 1)
            if "Emission Strength" in bsdf.inputs:
                bsdf.inputs["Emission Strength"].default_value = 3.0
    m.diffuse_color = (*rgb, 1)
    return m

SKIN   = mat("skin",   (0.55, 0.36, 0.24), 0.6)
HOODIE = mat("hoodie", (0.85, 0.12, 0.10), 0.8)
PANTS  = mat("pants",  (0.05, 0.05, 0.07), 0.7)
SHOE   = mat("shoe",   (0.95, 0.95, 0.95), 0.4)
CAP    = mat("cap",    (0.08, 0.25, 0.85), 0.5)
FLOOR  = mat("floor",  (0.08, 0.08, 0.10), 0.35)
MATC   = mat("mat",    (0.35, 0.22, 0.05), 0.5, emit=(0.5, 0.25, 0.02))

def empty(name, parent, loc):
    e = bpy.data.objects.new(name, None)
    scene.collection.objects.link(e)
    e.empty_display_size = 0.05
    e.parent = parent
    e.location = loc
    e.rotation_mode = 'XYZ'
    return e

def blob(name, parent, loc, scale, material):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=1.0)
    o = bpy.context.active_object
    o.name = name
    o.parent = parent
    o.location = loc
    o.scale = scale
    o.data.materials.append(material)
    bpy.ops.object.shade_smooth()
    return o

def limb(name, parent, loc, length, radius, material):
    j = empty(name, parent, loc)
    blob(name + "_mesh", j, (0, 0, -length / 2), (radius, radius, length / 2 + radius * 0.4), material)
    return j

# ---------------------------------------------------------------- character
# faces -Y; character's left side is +X
spin  = empty("spin", None, (0, 0, 0))          # world spin about Z
root  = empty("root", spin, (0, 0, 0.97))       # hips
blob("pelvis", root, (0, 0, 0.02), (0.17, 0.12, 0.10), PANTS)
spine = empty("spine", root, (0, 0, 0.05))
blob("torso", spine, (0, 0, 0.28), (0.21, 0.14, 0.30), HOODIE)
blob("hood", spine, (0, 0.07, 0.52), (0.16, 0.09, 0.08), HOODIE)
neck  = empty("neck", spine, (0, 0, 0.58))
blob("neckm", neck, (0, 0, 0.04), (0.05, 0.05, 0.06), SKIN)
head  = empty("head", neck, (0, 0, 0.08))
blob("skull", head, (0, 0, 0.12), (0.12, 0.13, 0.14), SKIN)
blob("cap", head, (0, 0, 0.19), (0.13, 0.135, 0.08), CAP)
blob("brim", head, (0, -0.13, 0.17), (0.10, 0.08, 0.015), CAP)
blob("eyeL", head, (0.045, -0.115, 0.13), (0.018, 0.01, 0.022), PANTS)
blob("eyeR", head, (-0.045, -0.115, 0.13), (0.018, 0.01, 0.022), PANTS)

J = {}
for side, sx in (("L", 1), ("R", -1)):
    sh = limb("shoulder" + side, spine, (0.25 * sx, 0, 0.48), 0.30, 0.065, HOODIE)
    el = limb("elbow" + side, sh, (0, 0, -0.30), 0.27, 0.055, HOODIE)
    blob("hand" + side, el, (0, 0, -0.31), (0.05, 0.04, 0.06), SKIN)
    hp = limb("hip" + side, root, (0.1 * sx, 0, -0.02), 0.44, 0.085, PANTS)
    kn = limb("knee" + side, hp, (0, 0, -0.44), 0.42, 0.07, PANTS)
    blob("shoe" + side, kn, (0, -0.06, -0.46), (0.07, 0.13, 0.05), SHOE)
    J["sh" + side], J["el" + side], J["hp" + side], J["kn" + side] = sh, el, hp, kn
J["spine"], J["neck"], J["root"], J["spin"] = spine, neck, root, spin

# ---------------------------------------------------------------- stage
bpy.ops.mesh.primitive_plane_add(size=40)
bpy.context.active_object.data.materials.append(FLOOR)
bpy.ops.mesh.primitive_cylinder_add(radius=1.6, depth=0.02, vertices=64, location=(0, 0, 0.01))
bpy.context.active_object.data.materials.append(MATC)

world = bpy.data.worlds.new("w")
scene.world = world
try: world.use_nodes = True
except Exception: pass
bg = world.node_tree.nodes.get("Background")
if bg:
    bg.inputs[0].default_value = (0.02, 0.025, 0.05, 1)
    bg.inputs[1].default_value = 1.0

def light(kind, loc, energy, color=(1, 1, 1), rot=(0, 0, 0), size=None):
    d = bpy.data.lights.new(kind, kind)
    d.energy = energy
    d.color = color
    if size and hasattr(d, "size"): d.size = size
    o = bpy.data.objects.new(kind, d)
    scene.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    return o

light('AREA', (0, -3, 4), 350, (1.0, 0.92, 0.85), (math.radians(40), 0, 0), size=3)
light('POINT', (3, 2, 2.5), 150, (0.3, 0.5, 1.0))
light('POINT', (-3, 1.5, 2), 150, (1.0, 0.3, 0.6))

target = empty("camtarget", None, (0, 0, 0.6))
cam_rig = empty("camrig", None, (0, 0, 0))
camd = bpy.data.cameras.new("cam")
camd.lens = 50
cam = bpy.data.objects.new("cam", camd)
scene.collection.objects.link(cam)
cam.parent = cam_rig
cam.location = (0, -5.2, 1.7)
tc = cam.constraints.new('TRACK_TO')
tc.target = target
tc.track_axis = 'TRACK_NEGATIVE_Z'
tc.up_axis = 'UP_Y'
scene.camera = cam
cam_rig.rotation_euler = (0, 0, math.radians(-25))
cam_rig.keyframe_insert("rotation_euler", frame=1)
cam_rig.rotation_euler = (0, 0, math.radians(35))
cam_rig.keyframe_insert("rotation_euler", frame=END)

# ---------------------------------------------------------------- poses
S = math.sin
TAU = 2 * math.pi

def toprock(f):
    t = f / FPS
    b = TAU * t * 1.0          # one step cycle per second (~120bpm feel, 2 beats/step)
    up = abs(S(b))
    return {
        "spin":  (0, 0, 0),
        "rootz": 0.97 - 0.06 * up,
        "root":  (0, 0, 0.35 * S(b / 2)),
        "spine": (-0.18, 0, 0.35 * S(b)),
        "neck":  (0.1 * S(2 * b), 0, -0.2 * S(b)),
        "shL": (-0.9 * max(0, S(b)) + 0.2, -0.35, 0),
        "elL": (-1.5, 0, 0),
        "shR": (-0.9 * max(0, -S(b)) + 0.2, 0.35, 0),
        "elR": (-1.5, 0, 0),
        "hpL": (-0.8 * max(0, S(b)), 0.15 * S(b), 0),
        "knL": (1.2 * max(0, S(b)), 0, 0),
        "hpR": (-0.8 * max(0, -S(b)), 0.15 * S(b), 0),
        "knR": (1.2 * max(0, -S(b)), 0, 0),
    }

WM_START = 95
WM_SPEED = TAU * 1.25 / FPS     # 1.25 rev/s

def windmill(f):
    a = (f - WM_START) * WM_SPEED
    return {
        "spin":  (0, 0, a),
        "rootz": 0.45,
        "root":  (1.35 + 0.15 * S(a), 0.6 * S(a), 0),
        "spine": (0.2, 0, 0),
        "neck":  (0.5, 0, 0),
        "shL": (-0.4, -0.3, 0),
        "elL": (-1.9, 0, 0),
        "shR": (-0.4 + 0.3 * S(a), 0.6, 0),
        "elR": (-1.0, 0, 0),
        "hpL": (-0.6 + 0.4 * S(a), -0.9, 0),
        "knL": (0.1, 0, 0),
        "hpR": (-0.6 - 0.4 * S(a), 0.9, 0),
        "knR": (0.1, 0, 0),
    }

FR_START = 170
def freeze(f):
    base = windmill(FR_START)["spin"][2]
    face = base + ((-base) % TAU)   # land facing the camera
    wob = 0.03 * S(f * 0.4) if f > 190 else 0
    return {
        "spin":  (0, 0, face),
        "rootz": 0.78,
        "root":  (math.pi - 0.25 + wob, 0, 0),
        "spine": (-0.15, 0, 0),
        "neck":  (0.6, 0, 0),
        "shL": (0.9, -0.25, 0),   # hands planted
        "elL": (-0.5, 0, 0),
        "shR": (0.9, 0.25, 0),
        "elR": (-0.5, 0, 0),
        "hpL": (-0.2, -0.5, 0),   # one leg pointed up
        "knL": (0.0, 0, 0),
        "hpR": (-1.2, 0.3, 0),    # other leg tucked
        "knR": (1.9, 0, 0),
    }

def smooth(x):
    x = min(1, max(0, x))
    return x * x * (3 - 2 * x)

def lerp_pose(p, q, k):
    out = {}
    for key in p:
        if key == "rootz":
            out[key] = p[key] + (q[key] - p[key]) * k
        else:
            out[key] = tuple(a + (b - a) * k for a, b in zip(p[key], q[key]))
    return out

def pose(f):
    if f < 75:
        return toprock(f)
    if f < WM_START:
        return lerp_pose(toprock(f), windmill(f), smooth((f - 75) / (WM_START - 75)))
    if f < FR_START:
        return windmill(f)
    if f < FR_START + 18:
        return lerp_pose(windmill(f), freeze(f), smooth((f - FR_START) / 18))
    return freeze(f)

for f in range(1, END + 1):
    p = pose(f)
    root.location = (0, 0, p["rootz"])
    root.keyframe_insert("location", frame=f)
    for key, rot in p.items():
        if key == "rootz":
            continue
        o = J[key]
        o.rotation_euler = rot
        o.keyframe_insert("rotation_euler", frame=f)

# ---------------------------------------------------------------- render
r = scene.render
for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
    try:
        r.engine = eng
        break
    except Exception:
        pass
try: scene.eevee.taa_render_samples = 16
except Exception: pass
r.resolution_x = 540
r.resolution_y = 540
r.resolution_percentage = 100

video_ok = False
try:
    try: r.image_settings.media_type = 'VIDEO'
    except Exception: pass
    r.image_settings.file_format = 'FFMPEG'
    r.ffmpeg.format = 'MPEG4'
    r.ffmpeg.codec = 'H264'
    r.ffmpeg.constant_rate_factor = 'MEDIUM'
    r.filepath = os.path.join(OUT_DIR, "breakdance.mp4")
    video_ok = True
except Exception as e:
    print("video output unavailable, falling back to PNG:", e)
    r.image_settings.file_format = 'PNG'
    r.filepath = os.path.join(OUT_DIR, "frames", "f_")

import sys
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if argv:
    scene.frame_set(int(argv[0]))
    try: r.image_settings.media_type = 'IMAGE'
    except Exception: pass
    r.image_settings.file_format = 'PNG'
    r.filepath = os.path.join(OUT_DIR, "still.png")
    bpy.ops.render.render(write_still=True)
else:
    bpy.ops.render.render(animation=True)
print("DONE video_ok=", video_ok)
