# The game's sprites of the freefall poses in clay_box.py. clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- [frames:0,3,7] [draft] [strip] [box] [boxclose] [sprites [fresh]] [pack]
# sprites renders every pose from every side (picking up where it stopped; add fresh to start over), pack turns them into
# src/sprites_box.inc for the game and the sheets in renders/ to look at.
AROUND, ROWS = 12, 7                               # both 30 degrees apart, so front, back, sides, level, straight up and straight down are all exact
def views():                                       # directions to look from (height, around). Straight up and straight down need one view each: the rest would be the same picture turned
    return [(-90 + 180 * i / (ROWS - 1), 360 * j / AROUND) for i in range(ROWS) for j in range(1 if i in (0, ROWS - 1) else AROUND)]
NS, SPR = 128, os.path.join(OBJ, 'move')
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
        todo = [(i, v, os.path.join(SPR, f'{f}_{i:03d}.npy')) for i, v in enumerate(views())]; todo = [q for q in todo if 'fresh' in ARGS or not os.path.exists(q[2])]
        if not todo: continue
        setpose(f); dress(); r = bpy.context.scene.render; r.use_persistent_data = True; bpy.context.scene.cycles.samples = 14; LIGHTS.matrix_world = Matrix.Identity(4)
        bg = next(n for n in bpy.context.scene.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = .75
        for i, (el, az), out in todo:
            CAM.matrix_world = At(*C[f]) @ Ro(-el, az, 0) @ At(0, 0, 30); CAM.data.ortho_scale = size[f]; CAM.data.sensor_fit = 'VERTICAL'; r.resolution_x = r.resolution_y = NS * 4; r.resolution_percentage = 100
            if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
            r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = os.path.join(OBJ, 'sprite.png'); bpy.ops.render.render(write_still=True)
            im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; a = np.empty(NS * NS * 64, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
            np.save(out, a.reshape(NS * 4, NS * 4, 4)[::-1].astype(np.float16)); print('SPRITE', f, i, f'{time.time() - t0:.0f} s', flush=True)
def pack():                                        # shrink, one palette of 255 colors for all, runs of pixels
    V = views(); N = len(V) * ALL; rgb, on = np.zeros((N, NS, NS, 3), np.float32), np.zeros((N, NS, NS), bool)
    for i in range(N):
        A = np.load(os.path.join(SPR, f'{i // len(V)}_{i % len(V):03d}.npy')).astype(np.float32); a = A[..., 3:]; al = a.reshape(NS, 4, NS, 4).mean((1, 3)); c = (A[..., :3] * a).reshape(NS, 4, NS, 4, 3).mean((1, 3)) / np.maximum(al, 1e-4)[..., None]; o = al > .5; B = np.zeros_like(c); w = np.zeros_like(al)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1): B += np.roll(c * o[..., None], (dy, dx), (0, 1)); w += np.roll(o, (dy, dx), (0, 1))
        rgb[i], on[i] = np.clip(c + .35 * (c - B / np.maximum(w, 1)[..., None]), 0, 1), o
    px = rgb[on]; S = px[np.random.default_rng(3).choice(len(px), 60000, replace=False)]; boxes = [S]                 # median cut, then a few rounds of k-means
    while len(boxes) < 255: k = int(np.argmax([np.ptp(b, 0).max() * len(b) ** .35 if len(b) > 1 else 0 for b in boxes])); b = boxes.pop(k); b = b[np.argsort(b[:, int(np.argmax(np.ptp(b, 0)))])]; boxes += [b[:len(b) // 2], b[len(b) // 2:]]
    pal = np.array([b.mean(0) for b in boxes])
    def near(v): return np.concatenate([np.argmin((pal ** 2).sum(1)[None] - 2 * q @ pal.T, 1) for q in np.array_split(v, max(1, len(v) // 20000))])
    for _ in range(12): n = near(S); pal = np.array([S[n == i].mean(0) if (n == i).any() else pal[i] for i in range(255)])
    idx = np.zeros(on.shape, np.uint8); idx[on] = near(px) + 1; out = bytearray(); p8 = np.round(np.vstack([[0, 0, 0], pal]) * 255).astype(np.uint8)
    for im in idx:
        for row in im:                             # skip, count, that many pixels, until the row is full
            x = 0
            while x < NS:
                k = x
                while k < NS and row[k] == 0: k += 1
                e = k
                while e < NS and row[e]: e += 1
                out += bytes((k - x, e - k)) + row[k:e].tobytes(); x = e
    raw = len(out); out += bytes(-len(out) % 4); W = np.frombuffer(bytes(out), '<u4'); Z = np.load(os.path.join(SPR, 'frame.npz')); size = [float(v) for v in Z['size']]; off = Z['mid'] - np.array((0, 0, 1.10))
    with open(os.path.join(ROOT, 'src', 'sprites_box.inc'), 'w') as f:
        f.write(f'// made by tools/clay_diver.py (pack): {FRAMES} poses from the box position to the track, then {EXITS} from standing on the edge to the box, {len(V)} views each, {NS}x{NS}, {raw} bytes. Do not edit.\nstatic const int SPR_MOVE = {FRAMES}, SPR_EXIT = {EXITS}, SPR_FRAMES = {ALL}, SPR_N = {len(V)}, SPR_PX = {NS}, SPR_ROWS = {ROWS}, SPR_AROUND = {AROUND}; static const float SPR_SIZE = {size[0]:.4f}f;   // meters a frame covers\n')
        f.write('static const float SPR_COVER[] = {' + ','.join('%.4ff' % v for v in size) + '};   // the same for every pose\n')
        f.write('static const float SPR_OFF[][3] = {' + ','.join('{%.4ff,%.4ff,%.4ff}' % tuple(o) for o in off) + '};   // from his belly to the middle of the picture, per pose\n')
        X = [(setpose(FRAMES + i), (LEAN, *TOE))[1] for i in range(EXITS)]; f.write('static const float SPR_STEP[][3] = {' + ','.join('{%.1ff,%.4ff,%.4ff}' % x for x in X) + '};   // the exit poses: how far he leans forward in degrees, and what he stands on, from his belly: along his back, toward his head\n')
        f.write('static const float SPR_VIEW[][2] = {' + ','.join(f'{{{e:.4f}f,{z:.4f}f}}' for e, z in V) + '};   // elevation, azimuth\n'); f.write('static const unsigned char SPR_PAL[256][3] = {' + ','.join('{%d,%d,%d}' % tuple(c) for c in p8) + '};\nstatic const unsigned int SPR_DATA[] = {\n')
        for i in range(0, len(W), 16): f.write(','.join(f'0x{v:x}' for v in W[i:i + 16]) + ',\n')
        f.write('};\n')
    bg = np.array((.27, .33, .42)); sheet = np.where(idx[..., None] > 0, p8[idx] / 255., bg).reshape(ALL, len(V), NS, NS, 3); blank = np.full((NS, NS, 3), bg); E = sorted({v[0] for v in V}, reverse=True); print('PACKED', raw, 'bytes', flush=True)
    for name, k in (('box_sprites', 0), ('track_sprites', FRAMES - 1), ('stand_sprites', FRAMES), ('push_sprites', FRAMES + 4)): rows = [[sheet[k, i] for i, v in enumerate(V) if v[0] == e] for e in E]; save(name, grid([r + [blank] * (AROUND - len(r)) for r in rows]))      # a row for each height, from straight above down, front view first
    PICK = [V.index(v) for v in ((0, 90), (30, 150), (90, 0), (0, 0), (-30, 30))]; save('move_sprites', grid([[sheet[k, i] for k in range(FRAMES)] for i in PICK]))      # the change, left to right
    side = V.index((0, 90)); save('exit_sprites', grid([[np.rot90(sheet[k, i], j) for k in (*range(FRAMES, ALL), 0)] for i, j in ((side, 3), (V.index((90, 0)), 2), (V.index((-90, 0)), 0))]))      # the exit, left to right: his side, back and front, all with the head up
    order = [0] * 5 + list(range(FRAMES)) + [FRAMES - 1] * 6 + list(range(FRAMES - 2, 0, -1)); I = idx.reshape(ALL, len(V), NS, NS); gif('move', [np.hstack([I[k, PICK[i]] for i in (0, 1, 2)]).repeat(2, 0).repeat(2, 1) for k in order], p8, bg, 8)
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
    if 'pack' in ARGS: pack()
