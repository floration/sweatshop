# The game's sprites of the freefall poses in clay_box.py. clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- [frames:0,3,7] [draft] [strip] [box] [boxclose] [sprites [fresh]] [pack]
# sprites renders every pose from every side (picking up where it stopped; add fresh to start over), pack turns them into
# src/sprites_box.inc and obj/pack.raw, from which the next build.bat makes src/sprites.bin, and the sheets in renders/ to look at.
AROUND, ROWS = 12, 7                               # both 30 degrees apart, so front, back, sides, level, straight up and straight down are all exact
def views():                                       # directions to look from (height, around). Straight up and straight down need one view each: the rest would be the same picture turned
    return [(-90 + 180 * i / (ROWS - 1), 360 * j / AROUND) for i in range(ROWS) for j in range(1 if i in (0, ROWS - 1) else AROUND)]
NS, SPR = 128, os.path.join(OBJ, 'move')
# the standing twist turns around his own length a full time a second, too fast for a picture every 30 degrees. It has a set of its own: around his length in small steps, from five heights along it
SPIN_STEPS, SPIN_AT = 48, (30, 60, 90, 120, 150)   # the angle between where he is seen from and where his head points
def spinviews():                                   # where from, and what is up in the picture: always his head
    V = []
    for t in SPIN_AT:
        for k in range(SPIN_STEPS): t1, p = math.radians(t), k / SPIN_STEPS * math.tau; V.append((np.array((math.sin(t1) * math.sin(p), math.sin(t1) * math.cos(p), math.cos(t1))), np.array((-math.cos(t1) * math.sin(p), -math.cos(t1) * math.cos(p), math.sin(t1)))))
    return V
def flipviews():                                   # the same around the line through his hips, for the gainer and the curled flips. What is up in the picture goes around with it, so his shoulders stay level
    V = []
    for t in SPIN_AT:
        for k in range(SPIN_STEPS): t1, p = math.radians(t), k / SPIN_STEPS * math.tau; V.append((np.array((math.cos(t1), math.sin(t1) * math.cos(p), math.sin(t1) * math.sin(p))), np.array((0, -math.sin(p), math.cos(p)))))
    return V
TURNS = [('twist', 'spin', spinviews), ('lay', 'layspin', flipviews), ('tuck', 'tuckspin', flipviews)]      # pose, what its files are called, from where. The game knows them in this order
def framing():                                     # box to track at one scale, an exit pose at the same unless he reaches out of it. Each centered on itself. The belly (0, 1.1, 0 when sculpted) is what the game moves around
    C = []
    for i in range(ALL): setpose(i); C.append(ball())
    print("BALLS", " ".join("%.3f" % r for _, r in C), flush=True); k = 2 * NS / (NS - 4); top = max(r for _, r in C[:FRAMES]); return [max(top, r) * k for _, r in C], [m for m, _ in C]
def dress():                                       # an empty scene with him in the current pose
    global LIGHTS, CAM
    LIGHTS, CAM = scene()
    for n, M in pieces(): load(n, M)
    bpy.context.view_layer.update()
def sprites():                                     # the sun stays put, only the camera goes around
    os.makedirs(SPR, exist_ok=True); size, C = framing(); t0 = time.time(); np.savez(os.path.join(SPR, 'frame.npz'), size=size, mid=np.array(C)); print('FRAME', size, flush=True)
    for f in DO:
        todo = [(i, v, os.path.join(SPR, f'{framename(f)}_{i:03d}.npy')) for i, v in enumerate(views())]; todo = [q for q in todo if 'fresh' in ARGS or not os.path.exists(q[2])]
        if not todo: continue
        setpose(f); dress(); r = bpy.context.scene.render; r.use_persistent_data = True; bpy.context.scene.cycles.samples = 16; bpy.context.scene.cycles.use_denoising = f < FIRST;      # 16 pixels become one afterwards, that is all the smoothing it needs, and it is three times as fast
        r.image_settings.compression = 0; LIGHTS.matrix_world = Matrix.Identity(4)
        bg = next(n for n in bpy.context.scene.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = .75
        for i, (el, az), out in todo:
            if f >= SPL0 and el < 0: np.save(out, np.zeros((NS * 4, NS * 4, 4), np.float16)); continue      # nobody looks at a splat from under the ground
            CAM.matrix_world = At(*C[f]) @ Ro(-el, az, 0) @ At(0, 0, 30); CAM.data.ortho_scale = size[f]; CAM.data.sensor_fit = 'VERTICAL'; r.resolution_x = r.resolution_y = NS * 4; r.resolution_percentage = 100
            if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
            r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = os.path.join(OBJ, 'sprite.png'); bpy.ops.render.render(write_still=True)
            im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; a = np.empty(NS * NS * 64, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
            np.save(out, a.reshape(NS * 4, NS * 4, 4)[::-1].astype(np.float16)); print('SPRITE', f, i, f'{time.time() - t0:.0f} s', flush=True)
def spin():
    for t in TURNS: spinone(*t)
def spinone(pose, name, views1):
    size, C = framing(); f = FIRST + AERO.index(pose); V = views1(); todo = [i for i in range(len(V)) if not os.path.exists(os.path.join(SPR, f'{name}_{i:03d}.npy'))]; t0 = time.time()
    if not todo: return
    setpose(f); dress(); r = bpy.context.scene.render; r.use_persistent_data = True; bpy.context.scene.cycles.samples = 16; bpy.context.scene.cycles.use_denoising = False; r.image_settings.compression = 0; LIGHTS.matrix_world = Matrix.Identity(4)
    bg = next(n for n in bpy.context.scene.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = .75
    for i in todo:
        d, u = V[i]; x = np.cross(u, d); R = Matrix([list(v) for v in np.stack([x, u, d], 1)]).to_4x4(); CAM.matrix_world = At(*C[f]) @ R @ At(0, 0, 30); CAM.data.ortho_scale = size[f]; CAM.data.sensor_fit = 'VERTICAL'; r.resolution_x = r.resolution_y = NS * 4; r.resolution_percentage = 100
        if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
        r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = os.path.join(OBJ, 'sprite.png'); bpy.ops.render.render(write_still=True)
        im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; a = np.empty(NS * NS * 64, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
        np.save(os.path.join(SPR, f'{name}_{i:03d}.npy'), a.reshape(NS * 4, NS * 4, 4)[::-1].astype(np.float16)); print('SPIN', name, i, f'{time.time() - t0:.0f} s', flush=True)
def pack():                                        # shrink, one palette of 255 colors for all, sorted so that a color's first bits already say roughly what it is
    V = views(); nv = len(V); ALL = FIRST + len(AERO); there = lambda n: os.path.exists(os.path.join(SPR, f'{n}_{nv - 1:03d}.npy')); USE = [framename(i) for i in range(ALL)]; LIKE = {}
    # a pose that isn't rendered yet: a change shows the end it is closer to, a splat its older pictures (their size and middle are in obj/sprites_box_old.inc)
    ends = {f'{a}-{b}_{k}': (a if k <= n // 2 else b) for a, b, n in LINKED for k in range(1, n + 1)}; old = {}; OLDINC = os.path.join(OBJ, '..', 'sprites_box_old.inc')
    if os.path.exists(OLDINC):
        t = open(OLDINC).read(); num1 = lambda s: [float(v.strip(' f')) for v in s.replace('{', '').replace('}', '').split(',')]; cov = num1(t.split('SPR_COVER[] = {')[1].split('};')[0]); oo = np.array(num1(t.split('SPR_OFF[][3] = {')[1].split('};')[0])).reshape(-1, 3); old = {i: (cov[len(cov) - 22 + i], oo[len(cov) - 22 + i]) for i in range(22)}
    for i in range(FIRST, ALL):
        n = USE[i]
        if n.startswith('mass'):                   # a splat is only used once all of it is there. Until then he makes the one on his belly
            kind = n.split('_')[0]; whole = lambda q: all(there(m) for m in AERO if m.startswith(q + '_'))
            if whole(kind): continue
            if whole('massa'): e = f"massa_{min(int(n.split('_')[1]), len(SPLATS[0][1]) - 1)}"; LIKE[i] = FIRST + AERO.index(e); USE[i] = e; continue
            USE[i] = 'splat' + n[4:]; continue
        if there(n): continue
        if n in ends: e = ends[n]; LIKE[i] = {'box': 0, 'track': FRAMES - 1, 'push': FRAMES + 4}[e] if e in ('box', 'track', 'push') else FIRST + AERO.index(e); USE[i] = framename(LIKE[i])
        else: raise SystemExit('NOT RENDERED ' + n)
        if not there(USE[i]): raise SystemExit('NOT RENDERED ' + USE[i])
    print('BORROWED', len([i for i in range(ALL) if USE[i] != framename(i)]), [framename(i) for i in range(ALL) if USE[i] != framename(i)], flush=True)
    EDGE = [e for e in EDGES if FIRST + AERO.index(f'{e[0]}-{e[1]}_{e[2]}') < ALL]; print('POSES', ALL, 'of', FIRST + len(AERO), flush=True); SP = len(spinviews()); SHEETS = ALL + math.ceil(SP * len(TURNS) / nv); FILES = [f'{USE[i // nv]}_{i % nv:03d}' for i in range(nv * ALL)] + [f'{t[1]}_{i:03d}' for t in TURNS for i in range(SP)]; N = len(FILES);      # the sets for the fast turns come last, as if they were a few poses more
    img = np.zeros((nv * SHEETS, NS, NS, 4), np.uint8); rnd = np.random.default_rng(3); S = []
    for i in range(N):
        A = np.load(os.path.join(SPR, FILES[i] + '.npy')).astype(np.float32); a = A[..., 3:]; al = a.reshape(NS, 4, NS, 4).mean((1, 3)); c = (A[..., :3] * a).reshape(NS, 4, NS, 4, 3).mean((1, 3)) / np.maximum(al, 1e-4)[..., None]; o = al > .5; B = np.zeros_like(c); w = np.zeros_like(al)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1): B += np.roll(c * o[..., None], (dy, dx), (0, 1)); w += np.roll(o, (dy, dx), (0, 1))
        c = np.clip(c + .35 * (c - B / np.maximum(w, 1)[..., None]), 0, 1); img[i, ..., :3] = np.round(c * 255) * o[..., None]; img[i, ..., 3] = o * 255; q = c[o]; S.append(q[rnd.integers(0, len(q), 14)] if len(q) else q)
        if i % 600 == 0: print('READ', i, N, flush=True)
    S = np.concatenate(S); boxes = [S]             # median cut, then a few rounds of k-means
    while len(boxes) < 255: k = int(np.argmax([np.ptp(b, 0).max() * len(b) ** .35 if len(b) > 1 else 0 for b in boxes])); b = boxes.pop(k); b = b[np.argsort(b[:, int(np.argmax(np.ptp(b, 0)))])]; boxes += [b[:len(b) // 2], b[len(b) // 2:]]
    pal = np.array([b.mean(0) for b in boxes])
    def near(v): return np.concatenate([np.argmin((pal ** 2).sum(1)[None] - 2 * q @ pal.T, 1) for q in np.array_split(v, max(1, len(v) // 20000))])
    for _ in range(12): n = near(S); pal = np.array([S[n == i].mean(0) if (n == i).any() else pal[i] for i in range(255)])
    def order(I, k):                               # halves along the way they differ most. The lower half of the first split is one short: 0 is see through
        if len(I) <= 1: return list(I)
        P = pal[I]; u = np.linalg.svd(P - P.mean(0), full_matrices=False)[2][0]; u = u * (1 if u.sum() >= 0 else -1); I = np.array(I)[np.argsort(P @ u)]; m = len(I) - k // 2; return order(I[:m], k // 2) + order(I[m:], k // 2)
    pal = pal[order(range(255), 256)]; p8 = np.round(np.vstack([[0, 0, 0], pal]) * 255).astype(np.uint8)
    Z = np.load(os.path.join(SPR, 'frame.npz')); size = [float(v) for v in Z['size']]; off = Z['mid'] - np.array((0, 0, 1.10))
    AERO.append('box'); setpose(FIRST + len(AERO) - 1); ref = np.array(LAY @ Vector(J['com'])); AERO.pop()       # in the aerials he turns about his weight, and that is somewhere else in every pose. At the box, the track and the edge it fades to where it always was
    for i in range(FIRST, ALL): setpose(i); off[i] -= (np.array(LAY @ Vector(J['com'])) - ref) * J['free']
    # in the twist he turns around his own length, so the middle of his body has to be on that line and not his weight, which the folded arms pull forward. On the way in and out it shifts over
    k = FIRST + AERO.index('twist'); setpose(k); line = np.mean([np.array(LAY @ Vector(p)) for p in (np.array(arched(BOXHEAD).translation), np.array((0, 1.1, 0)), (np.array(J[1]['a']) + np.array(J[-1]['a'])) / 2)], 0); fix = Z['mid'][k][:2] - line[:2]; print('TWIST was off its line by', off[k][:2] - fix, flush=True); move = fix - off[k][:2]
    for a, b, n in [('twist', 'twist', 0)] + [e for e in LINKED if 'twist' in e[:2]]:
        if n == 0: off[k][:2] += move
        for q in range(1, n + 1): off[FIRST + AERO.index(f'{a}-{b}_{q}')][:2] += move * (q / (n + 1) if b == 'twist' else 1 - q / (n + 1))
    for i in range(FIRST, ALL):
        if i in LIKE: size[i] = size[LIKE[i]]; off[i] = off[LIKE[i]]
        elif USE[i] != framename(i): size[i], off[i] = old[i - SPL0]
    EN = dict(box=0, track=1, tuck=2, back=3, start=4, catch=5, dodge=6, dodger=7, pull=8, push=9, lay=10, twist=11); at = {'box': 0, 'track': FRAMES - 1, 'push': FRAMES + 4}; num = lambda n: at[n] if n in at else FIRST + AERO.index(n)
    with open(os.path.join(ROOT, 'src', 'sprites_box.inc'), 'w') as f:
        f.write(f'// made by tools/clay_diver.py (pack): {FRAMES} poses from the box position to the track, {EXITS} from standing on the edge to the box, then {min(ALL, SPL0) - FIRST} for the aerials and {max(ALL - SPL0, 0)} for hitting the ground, {nv} views each, {NS}x{NS}. The pictures are in sprites.bin. Do not edit.\nstatic const int SPR_MOVE = {FRAMES}, SPR_EXIT = {EXITS}, SPR_FRAMES = {ALL}, SPR_N = {nv}, SPR_PX = {NS}, SPR_ROWS = {ROWS}, SPR_AROUND = {AROUND}, SPR_SHEETS = {SHEETS}, SPR_SPIN = {ALL}, SPR_SPIN_STEPS = {SPIN_STEPS}, SPR_SPIN_ROWS = {len(SPIN_AT)}; static const float SPR_SIZE = {size[0]:.4f}f;   // meters a frame covers\n')
        f.write('#define SPR_SPUN\n#define SPR_FLIPS\n#define SPR_AERIALS\nstatic const int SPR_KEYS[] = {' + ','.join(str(num(n)) for n in sorted(EN, key=EN.get)) + '};   // the picture of every position, in the order of enum Key\n')
        f.write('static const int SPR_LINKS[][4] = {' + ','.join('{%d,%d,%d,%d}' % (EN[a], EN[b], num(f'{a}-{b}_1'), n) for a, b, n in EDGE) + '};   // from, to, the first picture in between, how many\n')
        f.write('#define SPR_HURL\nstatic const int SPR_HIT[] = {' + ','.join(str(num(n)) for n in HITS) + '}, SPR_FLY[] = {' + ','.join(str(num(n)) for n in FLYS) + '}, SPR_HEAP = %d;   // thrown down the mountain: hit on his chest, back, left, right, head, then flung through the air three ways, then lying there\n' % num('heap')) if SPL0 <= ALL else None
        f.write('static const int SPR_HIT_FLY[][3] = {' + ','.join('{%d,%d,%d}' % (FLYS.index(LANDS[h]), num(f'{h}-{LANDS[h]}_1'), 2) for h in HITS) + '}, SPR_FLY_FLY[][2] = {' + ','.join('{%d,2}' % num(f'{a}-{b}_1') for a, b, _ in HURLE[len(HITS):]) + '};   // which way he flies after each hit, the first picture on the way there and how many. The same from each way of flying to the next\n') if SPL0 <= ALL else None
        f.write('#define SPR_SPLATS\nstatic const int SPR_SPLAT[][2] = {' + ','.join('{%d,%d}' % (num(n + '_0'), len(L)) for n, L, _, _ in SPLATS) + '};   // hitting the ground: on his belly, head first, on his back. The first picture and how many. Their middle is where he hit, not his belly\n') if ALL == FIRST + len(AERO) else None
        f.write('static const float SPR_COVER[] = {' + ','.join('%.4ff' % v for v in size[:ALL]) + '};   // meters, per pose\n')
        f.write('static const float SPR_OFF[][3] = {' + ','.join('{%.4ff,%.4ff,%.4ff}' % tuple(o) for o in off[:ALL]) + '};   // from his belly to the middle of the picture, per pose\n')
        X = [(setpose(FRAMES + i), (LEAN, *TOE))[1] for i in range(EXITS)]; f.write('static const float SPR_STEP[][3] = {' + ','.join('{%.1ff,%.4ff,%.4ff}' % x for x in X) + '};   // the exit poses: how far he leans forward in degrees, and what he stands on, from his belly: along his back, toward his head\n')
        f.write('static const float SPR_VIEW[][2] = {' + ','.join(f'{{{e:.4f}f,{z:.4f}f}}' for e, z in V) + '};   // elevation, azimuth\n'); f.write('static const unsigned char SPR_PAL[256][3] = {' + ','.join('{%d,%d,%d}' % tuple(c) for c in p8) + '};\n')
    with open(os.path.join(OBJ, '..', 'pack.raw'), 'wb') as f: f.write(np.array([SHEETS, nv, NS], '<i4').tobytes()); f.write(p8.tobytes()); img.tofile(f)      # last: a build that finds it must also find the .inc that goes with it
    bg = np.array((.27, .33, .42)); PI = nv * ALL; sheet = np.where(img[:PI, ..., 3:] > 0, img[:PI, ..., :3] / 255., bg).reshape(ALL, nv, NS, NS, 3).astype(np.float32); blank = np.full((NS, NS, 3), bg); E = sorted({v[0] for v in V}, reverse=True); print('PACKED', N, 'pictures', flush=True)
    for j, name in enumerate(('twist_spin', 'gainer_spin', 'tuck_spin')): Q = PI + j * SP; save(name, grid([[np.where(img[Q + r * SPIN_STEPS + k][..., 3:] > 0, img[Q + r * SPIN_STEPS + k][..., :3] / 255., bg).astype(np.float32) for k in range(0, SPIN_STEPS, 3)] for r in range(len(SPIN_AT))]))
    for name, k in [('box_sprites', 0), ('track_sprites', FRAMES - 1), ('stand_sprites', FRAMES), ('push_sprites', FRAMES + 4)] + [(n + '_sprites', num(n)) for n in KEYNAMES]: rows = [[sheet[k, i] for i, v in enumerate(V) if v[0] == e] for e in E]; save(name, grid([r + [blank] * (AROUND - len(r)) for r in rows]))      # a row for each height, from straight above down, front view first
    PICK = [V.index(v) for v in ((0, 90), (30, 150), (90, 0), (0, 0), (-30, 30))]; save('move_sprites', grid([[sheet[k, i] for k in range(FRAMES)] for i in PICK]))      # the change, left to right
    side = V.index((0, 90)); save('exit_sprites', grid([[np.rot90(sheet[k, i], j) for k in (*range(FRAMES, FIRST), 0)] for i, j in ((side, 3), (V.index((90, 0)), 2), (V.index((-90, 0)), 0))]))      # the exit, left to right: his side, back and front, all with the head up
    rows = []                                      # every change of the aerials, one a row: from the side, then the same from behind and above
    for a, b, n in EDGE: F = [num(a)] + [num(f'{a}-{b}_{k}') for k in range(1, n + 1)] + [num(b)]; rows.append(sum([[sheet[k, i] for k in F] + [blank] * (5 - len(F)) for i in PICK[:2]], []))
    h = (len(rows) + 1) // 2; rows += [[blank] * 10] * (2 * h - len(rows)); save('aero_changes', grid([rows[i] + [blank * .6] + rows[i + h] for i in range(h)])); save('aero_poses', grid([[sheet[num(k), i] for i in PICK] for k in KEYNAMES]))
def gif(name, frames, pal, bg, cs):                # frames of palette numbers. Codes are never compressed, only written the way the format wants them
    H, W = frames[0].shape; P = pal.copy(); P[0] = np.round(np.array(bg) * 255); out = bytearray(b'GIF89a' + int(W).to_bytes(2, 'little') + int(H).to_bytes(2, 'little') + b'\xf7\0\0' + P.tobytes() + b'\x21\xff\x0bNETSCAPE2.0\x03\x01\0\0\0')
    for fr in frames:
        v = fr.ravel().astype(np.uint16); m = len(v); v = np.concatenate([v, np.zeros(-m % 250, np.uint16)]).reshape(-1, 250); v = np.hstack([np.full((len(v), 1), 256, np.uint16), v]); v = np.append(v.ravel()[:m + len(v)], 257)
        b = np.packbits(((v[:, None] >> np.arange(9)) & 1).astype(np.uint8).ravel(), bitorder='little').tobytes(); out += b'\x21\xf9\x04\x04' + int(cs).to_bytes(2, 'little') + b'\0\0\x2c\0\0\0\0' + int(W).to_bytes(2, 'little') + int(H).to_bytes(2, 'little') + b'\0\x08'
        for i in range(0, len(b), 255): out += bytes((len(b[i:i + 255]),)) + b[i:i + 255]
        out += b'\0'
    with open(os.path.join(OUT, name + '.gif'), 'wb') as f: f.write(bytes(out) + b'\x3b')
    print('GIF', name, W, H, len(out), flush=True)

def boxjobs():
    if 'strip' in ARGS:                            # every pose from the side, from above and from behind
        R = [[], [], []]; ex = DO[0] >= FRAMES
        for i in DO:
            setpose(i); dress(); m, _ = ball()
            if ex:                                 # tipped the way the game tips him
                T = Ro(LEAN - 90, 0, 0); m = T @ Vector(m)
                for o in bpy.data.objects:
                    if o.type == 'MESH': o.matrix_world = T @ o.matrix_world
                bpy.context.view_layer.update()
            for k, v in enumerate(('side', 'front', (-15, 150, 0)) if ex else ('side', 'top', (-25, 215, 0))): R[k].append(shot(f'pose {i}', v, m, 2.1, 640, 640))
        save('exit_strip' if ex else 'move_strip', grid(R))
    if 'box' in ARGS:
        for i in DO: setpose(i); dress(); m, _ = ball(); P = [shot('pose ' + v, v, m, 2.1, 900, 900) for v in VIEWS]; save('box_position' + TAG, grid([P[:2], P[2:]]))
    if 'boxclose' in ARGS:
        for i in DO:
            setpose(i); dress(); P = []
            for s in (-1, 1): m = (LAY @ arched(boxhand_matrix(s))).translation; P.append([shot('hand', v, m, .40, 640, 640) for v in ('top', (89, 180, 0), 'front', (-25, s * 50, 0), (0, s * 90, 0))])
            save('box_hands' + TAG, grid(P))
            F = LAY @ Vector(arch(np.array([[0, BOXFOOT[1] - .06, BOXFOOT[2]]]))[0]); H = (LAY @ arched(BOXHEAD)).translation; T = LAY @ Vector(arch(np.array([[0, 1.25, 0]]))[0])
            P = [shot('close', v, c, h, 800, 800) for v, c, h in (((-20, 150, 0), F, .62), ('side', F, .5), ('back', F, .62), ((-5, 25, 0), H, .5), ('side', H, .5), ((-50, 150, 0), T, .8), ((50, 20, 0), T, .9), ('top', T, .9))]; save('box_close' + TAG, grid([P[:4], P[4:]]))
    if 'sprites' in ARGS: sprites()
    if 'spin' in ARGS: spin()
    if 'pack' in ARGS: pack()
