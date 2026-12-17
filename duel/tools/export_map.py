# Quake 3 map (.pk3 holding an IBSP v46 .bsp) -> duel's map format. Run in Blender (it reads TGA/JPG for us):
#   blender -b -P tools/export_map.py -- uploads/hub3aeroq3.pk3 assets/aerowalk
# Writes <out>.bsm (geometry, collision brushes, entities) and <out>_tex.jpg (every texture layer, 256x256 each,
# stacked top to bottom: surface textures, then the lightmaps).
#
# Textures the pk3 ships are used as-is. Stock Quake 3 textures the map points at (not in the pk3, and not ours to
# ship) are replaced by procedural stand-ins in a similar style.
import bpy, sys, os, struct, zipfile, re, math, tempfile, zlib
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
pk3, out = argv[0], argv[1]
z = zipfile.ZipFile(pk3)
names = {n.lower(): n for n in z.namelist()}
bspname = next(n for n in z.namelist() if n.lower().endswith(".bsp"))
D = z.read(bspname)
assert D[:4] == b"IBSP"

def lump(k):
    off, ln = struct.unpack_from("<ii", D, 8 + k * 8)
    return off, ln

# ---- lumps
off, ln = lump(0); ents_txt = D[off:off + ln].decode(errors="replace")
off, ln = lump(1)
shaders = []
for s in range(ln // 72):
    nm = D[off + s * 72: off + s * 72 + 64].split(b"\0")[0].decode()
    fl, ct = struct.unpack_from("<ii", D, off + s * 72 + 64)
    shaders.append((nm, fl, ct))
off, ln = lump(2); planes = np.frombuffer(D, np.float32, ln // 4, off).reshape(-1, 4)
off, ln = lump(7); models = [struct.unpack_from("<6f4i", D, off + i * 40) for i in range(ln // 40)]
off, ln = lump(8); brushes = [struct.unpack_from("<3i", D, off + i * 12) for i in range(ln // 12)]
off, ln = lump(9); bsides = [struct.unpack_from("<2i", D, off + i * 8) for i in range(ln // 8)]
off, ln = lump(10)
nvert = ln // 44
vraw = np.frombuffer(D, np.uint8, ln, off).reshape(nvert, 44)
vf = vraw[:, :40].copy().view(np.float32).reshape(nvert, 10)  # pos3 st2 lm2 n3
vcol = vraw[:, 40:44].astype(np.float32) / 255.0
off, ln = lump(11); meshverts = np.frombuffer(D, np.int32, ln // 4, off)
off, ln = lump(13); faces = [struct.unpack_from("<12i12f2i", D, off + i * 104) for i in range(ln // 104)]
off, ln = lump(14); nlm = ln // (128 * 128 * 3)
lightmaps = np.frombuffer(D, np.uint8, ln, off).reshape(nlm, 128, 128, 3).astype(np.float32)
print("shaders", len(shaders), "planes", len(planes), "brushes", len(brushes), "verts", nvert, "faces", len(faces), "lightmaps", nlm)

def overbright(c):
    # Quake 3's R_ColorShiftLightingBytes: double, then scale back so no channel clips (keeps the hue)
    c = c * 2.0
    m = c.max(axis=-1, keepdims=True)
    return np.where(m > 255, c * (255.0 / np.maximum(m, 1)), c)

# ---- textures
S = 256
tmpdir = tempfile.mkdtemp()

def load_pk3_image(path):
    base = os.path.splitext(path)[0].lower()
    for ext in (".tga", ".jpg", ".png"):
        if base + ext in names:
            fn = os.path.join(tmpdir, os.path.basename(base) + ext)
            open(fn, "wb").write(z.read(names[base + ext]))
            img = bpy.data.images.load(fn)
            img.scale(S, S)
            a = np.array(img.pixels[:], np.float32).reshape(S, S, 4)[::-1]  # top row first
            return a
    return None

rng0 = np.random.default_rng(7)
fy, fx = np.meshgrid(np.fft.fftfreq(S) * S, np.fft.fftfreq(S) * S, indexing="ij")
frad = np.sqrt(fx * fx + fy * fy)

def noise(seed, cycles):
    # tileable band-limited noise in 0..1
    r = np.random.default_rng(seed).standard_normal((S, S))
    f = np.fft.fft2(r) * np.exp(-(frad / cycles) ** 2)
    n = np.real(np.fft.ifft2(f))
    n -= n.min(); n /= max(n.max(), 1e-6)
    return n

YY, XX = np.mgrid[0:S, 0:S].astype(np.float32)

def blocks(bw, bh, mortar, seed, stagger=True):
    row = (YY // bh).astype(int)
    x = XX + (np.where(row % 2 == 1, bw / 2, 0) if stagger else 0)
    col = (x // bw).astype(int)
    lx, ly = x % bw, YY % bh
    edge = np.minimum(np.minimum(lx, bw - 1 - lx), np.minimum(ly, bh - 1 - ly))
    ids = (row * 7919 + col * 104729 + seed) % 1000
    val = np.random.default_rng(seed).random(1000)[ids]
    return edge, val

def tint(gray, rgb):
    return gray[..., None] * np.array(rgb, np.float32)[None, None, :]

def proc(name):
    h = zlib.crc32(name.encode()) % 1000
    n1, n2, n3 = noise(h, 40), noise(h + 1, 10), noise(h + 2, 90)
    if "pitted_rust" in name or "gratelamp" in name:
        g = 0.55 + 0.35 * n1 - 0.35 * (n3 > 0.72) * (n3 - 0.72) * 3
        c = tint(g, (0.48, 0.30, 0.18)) * (0.8 + 0.3 * n2[..., None])
        if "gratelamp" in name:
            grate = ((XX % 16 < 3) | (YY % 16 < 3)).astype(np.float32)
            c = c * (0.45 + 0.55 * grate[..., None])
        return c
    if "largerblock" in name:
        e, v = blocks(64, 32, 2, 11)  # 128x64 read far too big on Aerowalk's floors (256 units per repeat)
        g = (0.62 + 0.18 * v + 0.25 * (n1 - 0.5) + 0.12 * (n2 - 0.5)) * np.where(e < 2.5, 0.45, 1.0)
        return tint(g, (0.47, 0.43, 0.38)) * (0.55 if "dim" in name else 1.0) * 1.3
    if "xstepborder" in name:
        e, v = blocks(64, 32, 2, 13)
        g = (0.6 + 0.15 * v + 0.2 * (n1 - 0.5)) * np.where(e < 2, 0.5, 1.0)
        band = (YY < 40) | (YY > S - 24)
        g = np.where(band, 0.35 + 0.15 * n2, g)
        return tint(g, (0.50, 0.45, 0.39))
    if "xstairtop" in name:
        g = 0.62 + 0.2 * (n1 - 0.5) + 0.1 * (n2 - 0.5)
        lip = YY < 28
        c = tint(g, (0.50, 0.46, 0.40))
        c[lip] = tint(0.45 + 0.3 * n2, (0.55, 0.40, 0.25))[lip]
        return c
    if "geomtrn" in name:
        cx, cy = np.abs(XX - S / 2 + 0.5), np.abs(YY - S / 2 + 0.5)
        d = np.maximum(cx, cy)
        ring = (d // 16).astype(int) % 2
        diag = (np.abs(cx - cy) < 4)
        g = 0.45 + 0.2 * ring + 0.15 * (n1 - 0.5)
        c = tint(g, (0.52, 0.42, 0.30))
        c[diag] *= 0.55
        return c
    if "ironcrossltbkgrd" in name:
        g = 0.32 + 0.15 * n1 + 0.08 * n2
        riv = (((XX % 64) - 8) ** 2 + ((YY % 64) - 8) ** 2) < 12
        g = np.where(riv, 0.7, g)
        return tint(g, (0.42, 0.40, 0.38))
    if "ironcross" in name:
        cx, cy = np.abs(XX - S / 2), np.abs(YY - S / 2)
        cross = ((cx < 22) | (cy < 22)) & (np.maximum(cx, cy) < 110)
        base = tint(0.28 + 0.12 * n1, (0.40, 0.38, 0.36))
        glow = tint(0.85 + 0.15 * n2, (1.0, 0.82, 0.52))
        return np.where(cross[..., None], glow, base)
    if "gothic_light" in name:
        cx, cy = np.abs(XX - S / 2), np.abs(YY - S / 2)
        inner = np.maximum(cx, cy) < 96
        rim = np.maximum(cx, cy) > 118
        base = tint(0.3 + 0.1 * n1, (0.40, 0.36, 0.32))
        glow = tint(0.8 + 0.2 * n2, (1.0, 0.78, 0.45))
        c = np.where(inner[..., None], glow, base)
        c[rim] *= 0.5
        return c
    if "base_light" in name:
        cx, cy = np.abs(XX - S / 2), np.abs(YY - S / 2)
        inner = (cx < 100) & (cy < 100)
        base = tint(0.45 + 0.1 * n1, (0.45, 0.46, 0.50))
        glow = tint(0.92 + 0.08 * n2, (0.88, 0.94, 1.0))
        return np.where(inner[..., None], glow, base)
    if "blueflag" in name:
        g = 0.55 + 0.25 * n2 + 0.1 * np.sin(XX / S * 2 * math.pi * 4)
        c = tint(g, (0.15, 0.25, 0.75))
        cx, cy = np.abs(XX - S / 2), np.abs(YY - S / 2)
        em = (cx + cy) < 70
        c[em] = tint(0.85 + 0.1 * n1, (0.8, 0.85, 1.0))[em]
        return c
    if "blocks18c" in name:
        e, v = blocks(64, 32, 2, 17)
        g = (0.6 + 0.2 * v + 0.2 * (n1 - 0.5)) * np.where(e < 2, 0.5, 1.0)
        return tint(g, (0.50, 0.45, 0.40))
    g = 0.5 + 0.3 * (n1 - 0.5)
    return tint(g, (0.45, 0.43, 0.40))

layers = []          # (S,S,3) arrays
shader_info = {}     # shader name -> (layer, mode, additive)
MODE_LM, MODE_VC, MODE_FULL, MODE_SKY, MODE_EMIT = 0, 1, 2, 3, 4
STAND_IN = {"textures/gothic_block/blocks18c_3": "textures/ctf/blocks18c_3_b"}
made = []

def add_layer(a):
    layers.append(np.clip(a[..., :3], 0, 1))
    return len(layers) - 1

def info_for(si):
    nm, fl, ct = shaders[si]
    if nm in shader_info:
        return shader_info[nm]
    res = None
    low = nm.lower()
    if fl & 0x80 or low.startswith("textures/common/") or low == "noshader" or "flare" in low:
        res = None
    elif fl & 0x4:  # sky: two cloud layers, consecutive
        b = load_pk3_image("textures/ik_sky/ik_sky_night_back")
        f = load_pk3_image("textures/ik_sky/ik_sky_night_front")
        if b is None: b = np.zeros((S, S, 4), np.float32) + 0.1
        if f is None: f = b * 0.5
        res = (add_layer(b), MODE_SKY, False)
        add_layer(f)
    elif low.endswith("hub3_dimfloor_wep"):
        base = load_pk3_image("textures/hub3aeroq3/hub3_fireswirl2blue")
        top = load_pk3_image("textures/hub3aeroq3/hub3_dimfloor_wep")
        a = top[..., 3:4]
        res = (add_layer(base[..., :3] * (1 - a) + top[..., :3] * a), MODE_LM, False)
    else:
        img = load_pk3_image(STAND_IN.get(low, low))
        if img is None:
            img = proc(low)
            made.append(low)
        mode = MODE_LM
        if "q1_tele" in low: mode = MODE_FULL
        if "light" in low and ("gothic_light" in low or "base_light" in low or "ironcrosslt2" in low): mode = MODE_EMIT
        add = "beam" in low
        if add: mode = MODE_FULL
        res = (add_layer(img), mode, add)
    shader_info[nm] = res
    return res

# ---- geometry
m0 = models[0]
f_first, f_n, b_first, b_n = m0[6], m0[7], m0[8], m0[9]
opaque, additive = [], []
V = []  # vertex rows: pos3 n3 c4 uv2

def attrs(i):
    # pos3 st2 lm2 n3 col4
    return np.concatenate([vf[i, 0:3], vf[i, 3:5], vf[i, 5:7], vf[i, 7:10], vcol[i]])

def bez3(c, t):
    return (1 - t) ** 2 * c[0] + 2 * (1 - t) * t * c[1] + t * t * c[2]

def tess(ctrl, L):
    # ctrl[row][col]: 3x3 grid of attribute vectors -> (L+1)^2 points, u along a row, v down the columns
    P =np.zeros(((L + 1) * (L + 1), ctrl.shape[2]), np.float32)
    k = 0
    for j in range(L + 1):
        v = j / L
        col_pts = [bez3([ctrl[0][c], ctrl[1][c], ctrl[2][c]], v) for c in range(3)]
        for i in range(L + 1):
            u = i / L
            P[k] = bez3(col_pts, u)
            k += 1
    return P

def emit_vertex(a, info, lmi, vcolor):
    layer, mode, add = info
    pos, st, lm, n, col = a[0:3], a[3:5], a[5:7], a[7:10], a[10:14]
    if mode in (MODE_LM, MODE_EMIT) and lmi < 0:
        mode = MODE_VC
    nn = n / max(np.linalg.norm(n), 1e-6)
    if mode == MODE_VC:
        c = overbright(col[:3] * 255.0) / 255.0
        nslot = c
    else:
        nslot = nn
    lml = lmbase + lmi if mode in (MODE_LM, MODE_EMIT) else 0
    V.append([pos[0], pos[1], pos[2], nslot[0], nslot[1], nslot[2], lm[0], lm[1], float(layer), float(mode * 256 + lml), st[0], st[1]])
    return len(V) - 1

face_jobs = []
for fi in range(f_first, f_first + f_n):
    f = faces[fi]
    tex, eff, typ, vert, nv, mv, nmv, lmi = f[0:8]
    if typ not in (1, 2, 3):
        continue
    info = info_for(tex)
    if info is None:
        continue
    face_jobs.append((f, info))
# lightmaps go after every surface texture
lmbase = len(layers)
for i in range(nlm):
    lm = overbright(lightmaps[i]) / 255.0
    lm = np.repeat(np.repeat(lm, 2, axis=0), 2, axis=1)
    add_layer(lm)

ntri = 0
for f, info in face_jobs:
    tex, eff, typ, vert, nv, mv, nmv, lmi = f[0:8]
    dst = additive if info[2] else opaque
    if typ in (1, 2) or (typ == 3 and (f[-2] < 3 or f[-1] < 3) and nmv > 0):  # misc_model meshes can come as type 3
        base = [emit_vertex(attrs(vert + k), info, lmi, None) for k in range(nv)]
        for k in range(0, nmv, 3):
            a, b, c = (base[meshverts[mv + k + q]] for q in range(3))
            dst += [a, b, c]; ntri += 1
    else:
        w, h = f[-2], f[-1]
        if w < 3 or h < 3: continue
        grid = np.array([attrs(vert + k) for k in range(w * h)]).reshape(h, w, -1)
        L = 8
        for py in range((h - 1) // 2):
            for px in range((w - 1) // 2):
                ctrl = grid[2 * py:2 * py + 3, 2 * px:2 * px + 3]
                P = tess(ctrl, L)
                ids = [emit_vertex(P[k], info, lmi, None) for k in range(len(P))]
                for j in range(L):
                    for i in range(L):
                        a = ids[j * (L + 1) + i]; b = ids[j * (L + 1) + i + 1]
                        c = ids[(j + 1) * (L + 1) + i]; d = ids[(j + 1) * (L + 1) + i + 1]
                        dst += [a, b, d, a, d, c]; ntri += 2
print("render verts", len(V), "tris", ntri, "opaque idx", len(opaque), "additive idx", len(additive), "layers", len(layers))
print("procedural stand-ins:", made)

# ---- collision: world brushes, plus thin prisms over solid curved patches
CB = []  # (mask, planes[], mn, mx)

def brush_bounds(pl):
    mn = [None] * 3; mx = [None] * 3
    for n, d in pl:
        for ax in range(3):
            if abs(n[ax] - 1) < 1e-5 and abs(n[(ax + 1) % 3]) < 1e-5 and abs(n[(ax + 2) % 3]) < 1e-5: mx[ax] = d
            if abs(n[ax] + 1) < 1e-5 and abs(n[(ax + 1) % 3]) < 1e-5 and abs(n[(ax + 2) % 3]) < 1e-5: mn[ax] = -d
    if None not in mn and None not in mx:
        return mn, mx
    pts = []
    N = len(pl)
    for i in range(N):
        for j in range(i + 1, N):
            for k in range(j + 1, N):
                A = np.array([pl[i][0], pl[j][0], pl[k][0]], np.float64)
                if abs(np.linalg.det(A)) < 1e-6: continue
                p = np.linalg.solve(A, np.array([pl[i][1], pl[j][1], pl[k][1]]))
                if all(np.dot(n, p) - d <= 0.1 for n, d in pl): pts.append(p)
    if not pts: return None, None
    pts = np.array(pts)
    return list(pts.min(0)), list(pts.max(0))

for bi in range(b_first, b_first + b_n):
    side, ns, tex = brushes[bi]
    ct = shaders[tex][2]
    mask = (1 if ct & (1 | 0x10000) else 0) | (2 if ct & 1 else 0)
    if not mask: continue
    pl = []
    for s in range(side, side + ns):
        p = planes[bsides[s][0]]
        pl.append((np.array(p[:3], np.float64), float(p[3])))
    mn, mx = brush_bounds(pl)
    if mn is None: continue
    CB.append((mask, pl, mn, mx))
nb_brush = len(CB)
for f, info in face_jobs:
    tex, eff, typ = f[0:3]
    nm, fl, ct = shaders[tex]
    if typ != 3 or not (ct & 1) or (fl & 0x4000): continue
    w, h = f[-2], f[-1]
    if w < 3 or h < 3: continue
    vert = f[3]
    grid = np.array([vf[vert + k, 0:3] for k in range(w * h)], np.float32).reshape(h, w, 3)
    L = 4
    for py in range((h - 1) // 2):
        for px in range((w - 1) // 2):
            P = tess(grid[2 * py:2 * py + 3, 2 * px:2 * px + 3], L).astype(np.float64)
            for j in range(L):
                for i in range(L):
                    a = P[j * (L + 1) + i]; b = P[j * (L + 1) + i + 1]; c = P[(j + 1) * (L + 1) + i]; d = P[(j + 1) * (L + 1) + i + 1]
                    for tri in ((a, b, d), (a, d, c)):
                        p0, p1, p2 = tri
                        n = np.cross(p1 - p0, p2 - p0)
                        ln_ = np.linalg.norm(n)
                        if ln_ < 1e-3: continue
                        n /= ln_
                        dd = float(np.dot(n, p0))
                        pl = [(n, dd + 1.0), (-n, -dd + 1.0)]
                        ctr = (p0 + p1 + p2) / 3
                        for e0, e1 in ((p0, p1), (p1, p2), (p2, p0)):
                            en = np.cross(e1 - e0, n)
                            el = np.linalg.norm(en)
                            if el < 1e-6: continue
                            en /= el
                            if np.dot(en, ctr - e0) > 0: en = -en
                            pl.append((en, float(np.dot(en, e0))))
                        T = np.array([p0, p1, p2])
                        mn = T.min(0) - 1; mx = T.max(0) + 1
                        for ax in range(3):
                            e = np.zeros(3); e[ax] = 1
                            pl.append((e, float(mx[ax]))); pl.append((-e, float(-mn[ax])))
                        CB.append((3, pl, list(mn), list(mx)))
print("collision brushes", nb_brush, "+ patch prisms", len(CB) - nb_brush)

# ---- entities
ents = []
for blk in re.findall(r"\{([^{}]*)\}", ents_txt):
    ents.append(dict(re.findall(r'"([^"]*)"\s+"([^"]*)"', blk)))
def vec(s): return [float(x) for x in s.split()]
byname = {e["targetname"]: e for e in ents if "targetname" in e}
def mbounds(e):
    m = models[int(e["model"][1:])]
    return list(m[0:3]), list(m[3:6])
ITEM = {"item_health": 0, "item_health_large": 0, "item_health_mega": 1, "item_armor_body": 2, "item_armor_combat": 3,
        "weapon_railgun": 4, "weapon_lightning": 4, "ammo_slugs": 4, "ammo_lightning": 4,
        "weapon_rocketlauncher": 5, "weapon_grenadelauncher": 5, "ammo_rockets": 5, "ammo_grenades": 5,
        "weapon_shotgun": 6, "weapon_plasmagun": 6, "ammo_shells": 6, "ammo_cells": 6,
        "item_health_small": 7, "item_armor_jacket": 8, "item_armor_shard": 9}
spawns, items, pads, teles = [], [], [], []
for e in ents:
    cl = e.get("classname", "")
    if cl == "info_player_deathmatch":
        o = vec(e["origin"]); o[2] += 9
        spawns.append(o + [math.radians(float(e.get("angle", "0")))])
    elif cl in ITEM:
        items.append([ITEM[cl]] + vec(e["origin"]))
    elif cl == "trigger_push" and e.get("target") in byname:
        mn, mx = mbounds(e)
        org = [(mn[i] + mx[i]) / 2 for i in range(3)]
        t = vec(byname[e["target"]]["origin"])
        hgt = t[2] - org[2]
        if hgt <= 0: continue
        g = 800.0
        time = math.sqrt(hgt / (0.5 * g))
        dx, dy = t[0] - org[0], t[1] - org[1]
        dist = math.hypot(dx, dy)
        vx, vy = (dx / dist * dist / time, dy / dist * dist / time) if dist > 0 else (0, 0)
        pads.append(mn + mx + [vx, vy, time * g])
    elif cl == "trigger_teleport" and e.get("target") in byname:
        mn, mx = mbounds(e)
        d = byname[e["target"]]
        teles.append(mn + mx + vec(d["origin"]) + [math.radians(float(d.get("angle", "0")))])
print("spawns", len(spawns), "items", len(items), "pads", pads, "teleporters", len(teles))

# ---- write
with open(out + ".bsm", "wb") as fo:
    fo.write(b"DBSP")
    fo.write(struct.pack("<I", 1))
    fo.write(struct.pack("<6f", *m0[0:6]))
    fo.write(struct.pack("<4I", len(V), len(opaque), len(additive), len(layers)))
    fo.write(np.array(V, np.float32).tobytes())
    fo.write(np.array(opaque + additive, np.uint32).tobytes())
    fo.write(struct.pack("<I", len(CB)))
    for mask, pl, mn, mx in CB:
        fo.write(struct.pack("<II6f", mask, len(pl), *mn, *mx))
        for n, d in pl:
            fo.write(struct.pack("<4f", float(n[0]), float(n[1]), float(n[2]), float(d)))
    fo.write(struct.pack("<I", len(spawns)))
    for s in spawns: fo.write(struct.pack("<4f", *s))
    fo.write(struct.pack("<I", len(items)))
    for it in items: fo.write(struct.pack("<i3f", int(it[0]), *it[1:]))
    fo.write(struct.pack("<I", len(pads)))
    for p in pads: fo.write(struct.pack("<9f", *p))
    fo.write(struct.pack("<I", len(teles)))
    for t in teles: fo.write(struct.pack("<10f", *t))

strip = np.concatenate(layers, axis=0)
img = bpy.data.images.new("strip", S, strip.shape[0], alpha=False)
img.pixels = np.concatenate([strip[::-1], np.ones((strip.shape[0], S, 1), np.float32)], 2).ravel()
img.filepath_raw = out + "_tex.jpg"
img.file_format = 'JPEG'
bpy.context.scene.render.image_settings.quality = 90
try:
    img.save(filepath=out + "_tex.jpg", quality=90)
except TypeError:
    img.save()
print("wrote", out + ".bsm", os.path.getsize(out + ".bsm"), out + "_tex.jpg", os.path.getsize(out + "_tex.jpg"))
