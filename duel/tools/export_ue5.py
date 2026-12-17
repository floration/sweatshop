# Converts a character on the UE5 skeleton (goochie's uploads/duel_skel.fbx) into duel's model format, with the
# game's Mixamo clips retargeted onto it by bone name:
#   <out>.mdl  v3: header, vertices (game units, x forward, z up), triangle indices, per-frame skin matrices,
#              right-hand poses, then "BODY" + one byte per skin bone: the skin bone that leads its ragdoll body,
#              and one more per skin bone: the lead of its body's parent body (255 at the pelvis)
#   <out>.jpg  the first material's diffuse map (grey if the FBX doesn't carry it)
#   <out>.log  what was found and mapped
# Run: blender -b -P tools/export_ue5.py -- in.fbx out_basename mixamo_rest.fbx name=clip.fbx [!name=clip.fbx ...]
#   mixamo_rest.fbx: a Mixamo FBX of the same rig as the clips (its bind pose is the T-pose the clips are relative
#   to, and its own animation becomes "idle"). A clip name starting with ! plays once instead of looping.
#
# Retargeting: both rigs are put in a T-pose (the UE5 file's "T-Pose" action; the Mixamo bind). Each frame, every
# mapped UE5 bone gets the same world-space turn its Mixamo bone has made from the T-pose; unmapped bones (twist,
# metacarpal, face, ...) keep their T-pose offset from their parent. The pelvis also moves like the hips, scaled by
# the two hip heights.
import bpy, sys, struct, math
from mathutils import Matrix, Vector
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, out, mixrest = argv[0], argv[1], argv[2]
specs = [a for a in argv[3:] if "=" in a]
CELL = 1024
SCALE = 32.0  # game units per metre
LOG = []
def log(*a):
    s = " ".join(str(x) for x in a)
    print(s); LOG.append(s)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
mesh_obj = next(o for o in bpy.data.objects if o.type == 'MESH')
me = mesh_obj.data
scene = bpy.context.scene
C = Matrix.Rotation(math.pi / 2, 4, 'Z') @ Matrix.Scale(SCALE, 4)  # blender (-y forward) -> game (+x forward)
Ci = C.inverted()
Crot = Matrix.Rotation(math.pi / 2, 3, 'Z')
At = arm.matrix_world.copy()
Ati = At.inverted()
Ar = At.to_3x3().normalized()
Ari = Ar.inverted()

vg_names = [g.name for g in mesh_obj.vertex_groups]
used = set()
for v in me.vertices:
    for g in v.groups:
        if g.weight > 0.0005: used.add(g.group)
bones = [n for i, n in enumerate(vg_names) if n in arm.data.bones and i in used]
bidx = {n: i for i, n in enumerate(bones)}
gmap = {g.index: bidx.get(g.name, -1) for g in mesh_obj.vertex_groups}
log("skin bones", len(bones))

# ---- mesh ----
uvl = me.uv_layers[0]
Mw = mesh_obj.matrix_world.copy()
M3 = Mw.to_3x3()
me.calc_loop_triangles()
cn = me.corner_normals if hasattr(me, "corner_normals") else None
verts, index, vkey = [], [], {}
for tri in me.loop_triangles:
    for li in tri.loops:
        vi = me.loops[li].vertex_index
        uv = uvl.data[li].uv
        n = cn[li].vector if cn is not None else me.loops[li].normal
        key = (vi, round(uv.x, 5), round(uv.y, 5), round(n.x, 3), round(n.y, 3), round(n.z, 3))
        k = vkey.get(key)
        if k is None:
            k = len(verts)
            vkey[key] = k
            p = C @ (Mw @ me.vertices[vi].co)
            nn = (Crot @ (M3 @ Vector(n))).normalized()
            u = uv.x - math.floor(uv.x) if (uv.x < 0 or uv.x > 1) else uv.x
            v = uv.y - math.floor(uv.y) if (uv.y < 0 or uv.y > 1) else uv.y
            ws = sorted([(g.weight, gmap[g.group]) for g in me.vertices[vi].groups if gmap.get(g.group, -1) >= 0], reverse=True)[:4]
            tot = sum(w for w, _ in ws) or 1.0
            ws = [(w / tot, b) for w, b in ws] + [(0.0, 0)] * (4 - len(ws))
            verts.append((p, nn, (u, 1.0 - v), ws))
        index.append(k)
log("verts", len(verts), "tris", len(index) // 3)
zs = [p.z for p, _, _, _ in verts]
log("height (game units)", round(max(zs) - min(zs), 2))

# ---- target T-pose ----
def depth(b):
    d = 0
    while b.parent: b = b.parent; d += 1
    return d
tbones = sorted(arm.data.bones, key=depth)
tpose = next((a for a in bpy.data.actions if "T-Pose" in a.name and a.name.startswith("Armature")), None)
if arm.animation_data is None: arm.animation_data_create()
arm.animation_data.action = tpose
if tpose is not None and hasattr(arm.animation_data, "action_slot") and arm.animation_data.action_slot is None:
    slots = getattr(tpose, "slots", [])
    if len(slots): arm.animation_data.action_slot = slots[0]
scene.frame_set(1)
bpy.context.view_layer.update()
Tt = {b.name: arm.pose.bones[b.name].matrix.copy() for b in tbones}
log("target T-pose action", tpose.name if tpose else None)
ua = Tt["upperarm_l"].translation; la = Tt["lowerarm_l"].translation
log("T-pose left arm direction (arm space)", tuple(round(x, 2) for x in (la - ua).normalized()))
bind_inv = [arm.data.bones[n].matrix_local.inverted() for n in bones]
arm.animation_data.action = None

# ---- the mapping ----
MAP = {"pelvis": "Hips", "spine_01": "Spine", "spine_03": "Spine1", "spine_05": "Spine2", "neck_01": "Neck", "head": "Head"}
for s, S in (("l", "Left"), ("r", "Right")):
    MAP.update({"clavicle_" + s: S + "Shoulder", "upperarm_" + s: S + "Arm", "lowerarm_" + s: S + "ForeArm", "hand_" + s: S + "Hand",
                "thigh_" + s: S + "UpLeg", "calf_" + s: S + "Leg", "foot_" + s: S + "Foot", "ball_" + s: S + "ToeBase"})
    for f, F in (("thumb", "Thumb"), ("index", "Index"), ("middle", "Middle"), ("ring", "Ring"), ("pinky", "Pinky")):
        for k in (1, 2, 3):
            MAP["%s_0%d_%s" % (f, k, s)] = "%sHand%s%d" % (S, F, k)

def short(n): return n.split(":")[-1]

# ---- source rest (Mixamo T-pose bind) ----
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=mixrest)
new = [o for o in bpy.data.objects if o not in before]
sarm = next(o for o in new if o.type == 'ARMATURE')
Rs = {short(b.name): (sarm.matrix_world @ b.matrix_local) for b in sarm.data.bones}
for o in new:
    if o is not sarm: bpy.data.objects.remove(o, do_unlink=True)
missing = [t for t, s in MAP.items() if s not in Rs]
log("mapped bones", len(MAP) - len(missing), "of", len(MAP), "missing in mixamo:", missing)
srcHipH = Rs["Hips"].translation.z
tgtHipH = (At @ Tt["pelvis"]).translation.z
ratio = tgtHipH / srcHipH
log("hip heights: mixamo", round(srcHipH, 3), "ue5", round(tgtHipH, 3))
fps_main = scene.render.fps / scene.render.fps_base

def sample(ao):
    ad = ao.animation_data
    act = ad.action if ad else None
    f0, f1 = (int(act.frame_range[0]), int(act.frame_range[1])) if act else (1, 1)
    frames, hands = [], []
    pbs = {short(pb.name): pb for pb in ao.pose.bones}
    for f in range(f0, f1 + 1):
        scene.frame_set(f)
        W = {}
        for b in tbones:
            n = b.name
            sn = MAP.get(n)
            par = b.parent
            if par is None:
                W[n] = Tt[n].copy()
                continue
            offs = Tt[par.name].inverted() @ Tt[n]
            if sn and sn in pbs and sn in Rs:
                ws = ao.matrix_world @ pbs[sn].matrix
                Dw = ws.to_3x3().normalized() @ Rs[sn].to_3x3().normalized().inverted()
                R = (Ari @ Dw @ Ar) @ Tt[n].to_3x3().normalized()
                if n == "pelvis":
                    d = (ws.translation - Rs[sn].translation) * ratio
                    pos = Tt[n].translation + At.to_3x3().inverted() @ d
                else:
                    pos = (W[par.name] @ offs).translation
                W[n] = Matrix.Translation(pos) @ R.to_4x4()
            else:
                W[n] = W[par.name] @ offs
        frames.append([C @ At @ W[n] @ bind_inv[i] @ Ati @ Ci for i, n in enumerate(bones)])
        # the right hand for the gun: where the UE5 hand is, turned like the Mixamo hand (the gun was set up on it)
        hp = (At @ W["hand_r"]).translation
        sh = pbs.get("RightHand")
        hr = (ao.matrix_world @ sh.matrix).to_3x3() if sh else Matrix.Identity(3)
        hands.append(C @ Matrix.Translation(hp) @ hr.to_4x4())
    return frames, hands

clips = []
def addClip(name, loop, path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    ao = next(o for o in new if o.type == 'ARMATURE')
    fr, hd = sample(ao)
    clips.append((name, loop, fr, hd))
    log("clip", name, "loop", loop, "frames", len(fr))
    for o in new:
        bpy.data.objects.remove(o, do_unlink=True)
addClip("idle", True, mixrest)
for spec in specs:
    name, path = spec.split("=", 1)
    addClip(name.lstrip("!"), not name.startswith("!"), path)

# ---- ragdoll bodies: each skin bone belongs to the body of the nearest key bone above it ----
KEY = {"pelvis": "pelvis", "spine_01": "pelvis", "spine_02": "belly", "spine_03": "belly", "spine_04": "chest",
       "spine_05": "chest", "clavicle_l": "chest", "clavicle_r": "chest", "neck_01": "head"}
for s in ("l", "r"):
    KEY.update({"upperarm_" + s: "upperarm_" + s, "lowerarm_" + s: "lowerarm_" + s, "hand_" + s: "lowerarm_" + s,
                "thigh_" + s: "thigh_" + s, "calf_" + s: "calf_" + s, "foot_" + s: "calf_" + s})
cnt = [0] * len(bones)
for v in me.vertices:
    for g in v.groups:
        b = gmap.get(g.group, -1)
        if b >= 0 and g.weight > 0.05: cnt[b] += 1
grp = []
for n in bones:
    b = arm.data.bones[n]
    while b and b.name not in KEY: b = b.parent
    grp.append(KEY[b.name] if b else "pelvis")
lead = {}
for i, gname in enumerate(grp):
    if gname not in lead or cnt[i] > cnt[lead[gname]]: lead[gname] = i
body = [lead[g] for g in grp]
PARENT = {"belly": "pelvis", "chest": "belly", "head": "chest"}
for s in ("l", "r"):
    PARENT.update({"upperarm_" + s: "chest", "lowerarm_" + s: "upperarm_" + s, "thigh_" + s: "pelvis", "calf_" + s: "thigh_" + s})
bodyPar = [lead[PARENT[g]] if g in PARENT and PARENT[g] in lead else 255 for g in grp]
for gname, i in sorted(lead.items()):
    log("body", gname, "lead", bones[i], "members", [bones[j] for j in range(len(bones)) if grp[j] == gname])

def m34(m): return [m[r][c] for r in range(3) for c in range(4)]
with open(out + ".mdl", "wb") as fo:
    fo.write(b"DMDL")
    fo.write(struct.pack("<IIIIIf", 3, len(verts), len(index), len(bones), len(clips), fps_main))
    for p, n, uv, ws in verts:
        fo.write(struct.pack("<8f", p.x, p.y, p.z, n.x, n.y, n.z, uv[0], uv[1]))
        fo.write(struct.pack("<4B", *[b for _, b in ws]))
        fo.write(struct.pack("<4f", *[w for w, _ in ws]))
    fo.write(struct.pack("<%dI" % len(index), *index))
    for name, loop, frames, hands in clips:
        fo.write(name.encode()[:15].ljust(16, b"\0"))
        fo.write(struct.pack("<IfI", len(frames), fps_main, 1 if loop else 0))
        for fm in frames:
            for S in fm: fo.write(struct.pack("<12f", *m34(S)))
        for H in hands: fo.write(struct.pack("<12f", *m34(H)))
    fo.write(b"BODY")
    fo.write(bytes(body))
    fo.write(bytes(bodyPar))  # per skin bone: its body's parent body (lead bone), 255 for the pelvis

# ---- texture: the first material's diffuse ----
img = None
for m in me.materials:
    if m and m.node_tree:
        for nd in m.node_tree.nodes:
            if nd.type == 'TEX_IMAGE' and nd.image and 'diffuse' in nd.image.name.lower() + nd.image.filepath.lower():
                img = nd.image; break
    if img: break
if img is not None and (img.size[0] == 0 or img.size[1] == 0):
    log("diffuse", img.filepath, "has no pixels (not in the FBX); using grey")
    img = None
if img is not None:
    c = img.copy(); c.scale(CELL, CELL)
    atlas = np.array(c.pixels[:], np.float32).reshape(CELL, CELL, 4)
else:
    atlas = np.full((64, 64, 4), 0.62, np.float32); atlas[..., 3] = 1
ai = bpy.data.images.new("atlas", atlas.shape[1], atlas.shape[0], alpha=False)
ai.pixels = atlas.ravel()
ai.filepath_raw = out + ".jpg"
ai.file_format = 'JPEG'
try:
    ai.save(filepath=out + ".jpg", quality=88)
except TypeError:
    ai.save()
log("texture", atlas.shape)
log("exporter v2")  # build.bat redoes the conversion when the log doesn't carry the current version
open(out + ".log", "w").write("\n".join(LOG))
