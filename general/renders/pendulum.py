# Pendulum wave chimes: a perfectly looping 8 s Cycles render with synthesized bell audio.
# Pendulum n swings (K+n) times per loop, so every pendulum realigns exactly at the loop point.
# Each time a ball reaches the bell side it taps a crystal bell: the bell flashes and rings a
# pentatonic note (longer pendulum = lower note). Audio tails wrap around so the sound loops too.
# Run: blender -b -P pendulum.py [-- STILL_FRAME]
import bpy, math, os, sys, wave, struct, colorsys, array

OUT = os.path.dirname(os.path.abspath(__file__))
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
FPS, T = 30, 8.0
FRAMES = int(FPS * T)                 # 240 frames; frame 241 == frame 1
N, K = 14, 6                          # pendulums, base swings per loop
AMP = math.radians(28)
SPACING, BALL_R = 0.16, 0.06
PIVOT_Z = 2.3
SEMIS = [0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28, 31]    # C major pentatonic

def freq(n): return (K + n) / T
def length(n): return 1.7 * (freq(0) / freq(n)) ** 2
def note(n): return 130.81 * 2 ** (SEMIS[n] / 12)              # from C3
def hits(n): return [k / freq(n) for k in range(K + n)]        # theta == +AMP
def hue(n): return n / N * 0.85

# ------------------------------------------------------------------ audio
SR = 44100
LEN = int(SR * T)
L = array.array('f', [0.0]) * LEN
R = array.array('f', [0.0]) * LEN
TAIL = int(SR * 2.2)
for n in range(N):
    f0 = note(n)
    pan = n / (N - 1)                        # left -> right like the row of pendulums
    gl, gr = math.cos(pan * math.pi / 2), math.sin(pan * math.pi / 2)
    parts = [(1.0, 1.0, 1.4), (2.0, 0.45, 0.9), (3.01, 0.22, 0.5), (4.17, 0.12, 0.3), (5.43, 0.06, 0.2)]
    # pre-render one strike
    tone = array.array('f', [0.0]) * TAIL
    for i in range(TAIL):
        t = i / SR
        a = min(1.0, t / 0.002)
        s = 0.0
        for mul, amp, dec in parts:
            s += amp * math.exp(-t / dec) * math.sin(2 * math.pi * f0 * mul * t)
        tone[i] = a * s
    for h in hits(n):
        start = int(h * SR)
        for i in range(TAIL):
            j = (start + i) % LEN               # wrap so the loop is seamless
            v = tone[i]
            L[j] += v * gl
            R[j] += v * gr
peak = max(max(abs(x) for x in L), max(abs(x) for x in R))
g = 0.85 / peak
wav_path = os.path.join(OUT, "pendulum.wav")
with wave.open(wav_path, "wb") as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
    buf = array.array('h', [0]) * (LEN * 2)
    for i in range(LEN):
        buf[2 * i] = int(L[i] * g * 32767)
        buf[2 * i + 1] = int(R[i] * g * 32767)
    w.writeframes(buf.tobytes())
print("audio written")

# ------------------------------------------------------------------ scene
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.fps = FPS
sc.frame_start, sc.frame_end = 1, FRAMES

def new_mat(name):
    m = bpy.data.materials.new(name)
    try: m.use_nodes = True
    except Exception: pass
    return m, m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]

def setin(node, names, val):
    for nm in (names if isinstance(names, (list, tuple)) else [names]):
        if nm in node.inputs:
            node.inputs[nm].default_value = val; return node.inputs[nm]

def active(): return bpy.context.active_object
def smooth(o):
    for p in o.data.polygons: p.use_smooth = True

gold, n_, l_, p = new_mat("gold")
setin(p, "Base Color", (1.0, 0.72, 0.35, 1)); setin(p, "Metallic", 1.0); setin(p, "Roughness", 0.22)
nz = n_.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 300
mp = n_.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (1, 40, 40)
tc = n_.new("ShaderNodeTexCoord"); l_.new(tc.outputs["Object"], mp.inputs["Vector"]); l_.new(mp.outputs["Vector"], nz.inputs["Vector"])
bp = n_.new("ShaderNodeBump"); bp.inputs["Strength"].default_value = 0.05
l_.new(nz.outputs["Fac"], bp.inputs["Height"]); l_.new(bp.outputs["Normal"], p.inputs["Normal"])

string, _, _, p = new_mat("string")
setin(p, "Base Color", (0.9, 0.9, 0.9, 1)); setin(p, "Roughness", 0.4)

floor, n_, l_, p = new_mat("floor")
setin(p, "Base Color", (0.015, 0.015, 0.02, 1)); setin(p, "Roughness", 0.18)
nz = n_.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 4
rp = n_.new("ShaderNodeMapRange"); rp.inputs["To Min"].default_value = 0.08; rp.inputs["To Max"].default_value = 0.3
l_.new(nz.outputs["Fac"], rp.inputs["Value"]); l_.new(rp.outputs["Result"], p.inputs["Roughness"])

bpy.ops.mesh.primitive_plane_add(size=40); active().data.materials.append(floor)

# overhead bar + end posts
span = (N - 1) * SPACING
bpy.ops.mesh.primitive_cylinder_add(radius=0.03, depth=span + 0.5, vertices=48, location=(0, 0, PIVOT_Z), rotation=(0, math.radians(90), 0))
active().data.materials.append(gold); smooth(active())
for sx in (-1, 1):
    bpy.ops.mesh.primitive_cylinder_add(radius=0.035, depth=PIVOT_Z, vertices=48, location=(sx * (span / 2 + 0.25), 0, PIVOT_Z / 2))
    active().data.materials.append(gold); smooth(active())
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.06, location=(sx * (span / 2 + 0.25), 0, PIVOT_Z))
    active().data.materials.append(gold); smooth(active())

bell_inputs = []
for n in range(N):
    x = -span / 2 + n * SPACING
    Ln = length(n)
    r, g_, b = colorsys.hsv_to_rgb(hue(n), 0.85, 1.0)

    piv = bpy.data.objects.new("piv%d" % n, None); sc.collection.objects.link(piv)
    piv.location = (x, 0, PIVOT_Z)

    bpy.ops.mesh.primitive_cylinder_add(radius=0.0035, depth=Ln, vertices=8, location=(0, 0, -Ln / 2))
    s = active(); s.parent = piv; s.location = (0, 0, -Ln / 2); s.data.materials.append(string)

    ball, bn, bl, bp_ = new_mat("ball%d" % n)
    setin(bp_, "Base Color", (r, g_, b, 1)); setin(bp_, "Roughness", 0.08)
    setin(bp_, ["Coat Weight", "Clearcoat"], 1.0); setin(bp_, "Metallic", 0.3)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=BALL_R, segments=48, ring_count=24)
    o = active(); o.parent = piv; o.location = (0, 0, -Ln - BALL_R); o.data.materials.append(ball); smooth(o)

    # bell where the ball peaks on the +Y side
    bell, bn, bl, bp_ = new_mat("bell%d" % n)
    setin(bp_, "Base Color", (r * 0.3, g_ * 0.3, b * 0.3, 1)); setin(bp_, "Roughness", 0.25)
    setin(bp_, ["Coat Weight", "Clearcoat"], 1.0)
    setin(bp_, ["Emission Color", "Emission"], (r, g_, b, 1))
    es = setin(bp_, "Emission Strength", 0.0)
    bell_inputs.append((n, es))
    reach = Ln + BALL_R
    tan = (0, math.cos(AMP), math.sin(AMP))
    off = BALL_R + 0.035
    pos = (x, reach * math.sin(AMP) + tan[1] * off, PIVOT_Z - reach * math.cos(AMP) + tan[2] * off)
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos, rotation=(AMP, 0, 0))
    c = active(); c.scale = (0.12, 0.06, 0.16); c.data.materials.append(bell)
    bv = c.modifiers.new("bev", 'BEVEL'); bv.width = 0.02; bv.segments = 4

    # swing: exact analytic motion, one key per frame
    for fr in range(1, FRAMES + 2):
        t = (fr - 1) / FPS
        piv.rotation_euler = (AMP * math.cos(2 * math.pi * freq(n) * t), 0, 0)
        piv.keyframe_insert("rotation_euler", index=0, frame=fr)

    # flash: decays after each hit, wrapped for looping
    hs = hits(n)
    for fr in range(1, FRAMES + 2):
        t = (fr - 1) / FPS
        e = 0.0
        for h in hs:
            for hh in (h, h - T):
                if t >= hh: e += math.exp(-(t - hh) / 0.18)
        es.default_value = 0.15 + 7.0 * min(e, 1.5)
        es.keyframe_insert("default_value", frame=fr)

# ------------------------------------------------------------------ lights / world / camera
world = bpy.data.worlds.new("w"); sc.world = world
try: world.use_nodes = True
except Exception: pass
world.node_tree.nodes["Background"].inputs[0].default_value = (0.003, 0.003, 0.006, 1)

def light(kind, loc, energy, col, rot=(0, 0, 0), size=1.0):
    d = bpy.data.lights.new(kind, kind); d.energy = energy; d.color = col
    if hasattr(d, "size"): d.size = size
    o = bpy.data.objects.new(kind, d); sc.collection.objects.link(o)
    o.location, o.rotation_euler = loc, rot
light('AREA', (0, -1.5, 4.5), 1000, (1.0, 0.95, 0.9), (math.radians(15), 0, 0), 3)
light('AREA', (-3.5, 2.0, 2.0), 250, (0.4, 0.55, 1.0), (math.radians(70), 0, math.radians(-120)), 2)
light('AREA', (3.5, 2.5, 1.5), 250, (1.0, 0.45, 0.75), (math.radians(70), 0, math.radians(125)), 2)

tgt = bpy.data.objects.new("tgt", None); sc.collection.objects.link(tgt); tgt.location = (0, 0.2, 1.55)
camd = bpy.data.cameras.new("cam"); camd.lens = 36
camd.dof.use_dof = True; camd.dof.focus_object = tgt; camd.dof.aperture_fstop = 3.2
cam = bpy.data.objects.new("cam", camd); sc.collection.objects.link(cam)
tcn = cam.constraints.new('TRACK_TO'); tcn.target = tgt; tcn.track_axis = 'TRACK_NEGATIVE_Z'; tcn.up_axis = 'UP_Y'
sc.camera = cam
for fr in range(1, FRAMES + 2, 4):           # gentle looping sway
    t = (fr - 1) / FPS
    a = math.radians(-24 + 6 * math.sin(2 * math.pi * t / T))
    cam.location = (4.4 * math.sin(a), -4.4 * math.cos(a), 1.95 + 0.1 * math.sin(4 * math.pi * t / T))
    cam.keyframe_insert("location", frame=fr)

# ------------------------------------------------------------------ cycles on the GPU
r = sc.render
r.engine = 'CYCLES'
prefs = bpy.context.preferences.addons["cycles"].preferences
picked = None
for dt in ("OPTIX", "CUDA"):
    try:
        prefs.compute_device_type = dt
        prefs.get_devices()
        devs = [d for d in prefs.devices if d.type == dt]
        if devs:
            for d in prefs.devices: d.use = (d.type == dt)
            picked = dt; break
    except Exception as e:
        print("device", dt, "failed:", e)
sc.cycles.device = 'GPU' if picked else 'CPU'
print("cycles device:", picked or "CPU", [d.name for d in prefs.devices if d.use])
sc.cycles.samples = 96
sc.cycles.use_adaptive_sampling = True
sc.cycles.use_denoising = True
try: sc.cycles.denoiser = 'OPTIX' if picked == "OPTIX" else 'OPENIMAGEDENOISE'
except Exception: pass
sc.cycles.max_bounces = 8
r.use_motion_blur = True
r.motion_blur_shutter = 0.5
try: sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Punchy'
except Exception: pass
r.resolution_x = r.resolution_y = 720

if argv:
    sc.frame_set(int(argv[0]))
    try: r.image_settings.media_type = 'IMAGE'
    except Exception: pass
    r.image_settings.file_format = 'PNG'
    r.filepath = os.path.join(OUT, "pendulum_still.png")
    bpy.ops.render.render(write_still=True)
else:
    se = sc.sequence_editor_create()
    coll = se.strips if hasattr(se, "strips") else se.sequences
    coll.new_sound("chimes", wav_path, 1, 1)
    try: r.image_settings.media_type = 'VIDEO'
    except Exception: pass
    r.image_settings.file_format = 'FFMPEG'
    r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'; r.ffmpeg.constant_rate_factor = 'HIGH'
    r.ffmpeg.audio_codec = 'AAC'; r.ffmpeg.audio_bitrate = 192
    try: r.ffmpeg.audio_channels = 'STEREO'
    except Exception: pass
    r.filepath = os.path.join(OUT, "pendulum.mp4")
    bpy.ops.render.render(animation=True)
print("DONE")
