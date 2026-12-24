# The freefall box position, and the sprites made from it. clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- [sculpt:boxbody,boxshoes,boxhead,boxhand] [draft] [box] [boxclose] [sprites] [pack]
# sprites renders the views, 12 around by 7 high (picking up where it stopped; add fresh to start over), pack turns them into
# src/sprites_box.inc for the game and renders/box_sprites.png to look at.
# He is sculpted upright, gets his arch afterwards (arch) and is then laid on his belly (LAY).
BOX = dict(name='boxbody', box=True, lo=(-.70, .16, -.50), hi=(.70, 1.92, .24), EL=(.462, 1.535, -.062), WR=(.590, 1.790, -.074), leg=[(.092, .94, -.005), (.142, .735, -.030), (.188, .520, -.072), (.200, .395, -.205), (.206, .275, -.345)], pad=(.190, .476, -.034), padrot=28)
BOXHEAD = At(0, 1.690, -.030) @ Ro(-56, 0, 0); BOXNECK = (0, 1.500, -.020); BOXFOOT = (.207, .247, -.373, 98)      # ankle, and how far the toes are pointed
BY0, BY1, BYC, BK = .90, 1.40, 1.10, math.radians(39) / .50     # the spine bends between these heights, straight at BYC
def spine(y):                                      # angle, and the bent spine's y and z at a height
    y = np.asarray(y, float); ph = BK * (np.clip(y, BY0, BY1) - BYC); lo, hi = BK * (BY0 - BYC), BK * (BY1 - BYC)
    over = np.maximum(y - BY1, 0); less = np.minimum(y - BY0, 0); e = over * math.cos(hi) + less * math.cos(lo); g = -(over * math.sin(hi) + less * math.sin(lo))
    return ph, BYC + np.sin(ph) / BK + e, -(1 - np.cos(ph)) / BK + g
def arch(p): ph, cy, cz = spine(p[:, 1]); return np.stack([p[:, 0], cy + p[:, 2] * np.sin(ph), cz + p[:, 2] * np.cos(ph)], 1)
def arched(M):                                     # the same for something stiff that sits beyond the bend
    y = M.translation.y; ph, cy, cz = spine(y); return At(0, float(cy), float(cz)) @ Matrix.Rotation(-float(ph), 4, 'X') @ At(0, -y, 0) @ M
LAY = Ro(90, 0, 0)                                 # on his belly: head toward +z, back up

def boxjoints():
    leg, E, W = BOX['leg'], BOX['EL'], BOX['WR']; J = ((leg[2][0], leg[2][1], leg[2][2] - .05, .10), (*leg[4], .07), (.09, .86, -.06, .09), (*E, .09), (.21, 1.46, .0, .08), (W[0] - .02, W[1] - .04, W[2], .05))
    return [(s * a, y, z, r) for s in (-1, 1) for a, y, z, r in J] + [(0, 1.08, .08, .10)]
def container(b):                                  # packed: reserve on top, main below it, every flap shut
    b.box((0, 1.27, -.112), (.130, .240, .05), RIG, .02, rnd=.035); b.box((0, 1.375, -.168), (.124, .122, .066), RIG, .012, (-6, 0, 0), rnd=.045); b.box((0, 1.130, -.168), (.126, .120, .070), RIG, .012, (4, 0, 0), rnd=.045)
    b.tube([(-.13, 1.252, -.215), (0, 1.250, -.247), (.13, 1.252, -.215)], .0055, BLACK, .006, op='cut')          # between the two trays
    b.freeze()
    for y, h in ((1.385, .082), (1.140, .072)):     # a pin cover on each, tucked into its slot
        b.M = b.on((0, y, -.25), .004); b.box((0, 0, 0), (.056, h, .009), RIG2, .005, rnd=.008); b.box((0, -h + .012, .008), (.028, .018, .006), RIG, .004, rnd=.005); b.M = Matrix.Identity(4)
    for s in (-1, 1):
        for P in (((s * .094, 1.48, -.20), (s * .098, 1.38, -.23), (s * .094, 1.27, -.215)), ((s * .094, 1.235, -.21), (s * .098, 1.13, -.235), (s * .092, 1.03, -.215))): b.strap(P, .007, .006, RIG2)
    b.box((0, 1.022, -.165), (.112, .018, .050), WEB, .008, rnd=.014)                # the pilot chute's pouch along the bottom, its handle at his right
    b.tube([(-.100, 1.022, -.178), (-.128, 1.020, -.180)], [.012, .015], YELLOW, .004)
def stowed(b):                                     # three rings on each shoulder, the risers folded away under their covers
    b.freeze()
    for s in (-1, 1):
        b.strap([(s * .150, 1.435, .09), (s * .148, 1.475, .07), (s * .140, 1.510, .02), (s * .130, 1.52, -.03)], .019, .008, WEB)
        b.ring((s * .150, RINGY, RINGZ + .004), .027, .0066, STEEL, .002, wet=.7)
        for y, z, R, t, u in ((1.462, .085, .0165, .0055, .013), (1.488, .065, .0105, .0046, .012)): b.M = b.on((s * .148, y, z), u); b.ring((0, 0, 0), R, t, STEEL, .002, wet=.7); b.M = Matrix.Identity(4)

def openhand(side):                                # the same hand flat on the air: palm toward z, fingers up along y, loose and a little spread
    h = Lump((-.085, -.155, -.075), (.085, .125, .065), .0014); t = -side; G = dict(wet=.12)
    h.tube([(0, -.088, -.012), (0, -.118, -.012)], [.0265, .028], GLOVE, .01, **G)
    B = [(.031, .008), (.0105, .013), (-.0105, .010), (-.030, .001)]; L = [.070, .078, .073, .057]; A = [7, 1.5, -4, -12]; r = [.0103, .0106, .0102, .0090]
    for x, y in B: h.tube([(t * x * .55, -.080, -.012), (t * x * .92, -.036, -.014), (t * x, y, -.013)], [.0165, .0150, .0118], GLOVE, .010, **G)
    h.ball((t * .023, -.050, -.001), (.017, .028, .014), GLOVE, .012, **G); h.ball((-t * .023, -.052, -.002), (.013, .031, .012), GLOVE, .010, **G)
    for i, (x, y) in enumerate(B):
        a = math.radians(A[i]); u = np.array((t * math.sin(a), math.cos(a))); at = lambda f, z: (t * x + u[0] * L[i] * f, y + u[1] * L[i] * f, z)
        P = [at(0, -.013), at(.30, -.0135), at(.62, -.0105), at(.86, -.0050), at(1, -.0005)]; h.tube(P, [r[i] * k for k in (1.10, 1.02, 1.0, .94, .86)], GLOVE, .0028, 5, **G)
        for f, z in ((.36, -.0025), (.68, .0005)): c = at(f, 0); h.tube([(c[0] - u[1] * .008, c[1] + u[0] * .008, z), (c[0] + u[1] * .008, c[1] - u[0] * .008, z)], .0010, None, .002, op='cut')
        h.ball(at(.02, -.0195), (r[i] * .95, r[i] * 1.0, r[i] * .55), GLOVE, .006, **G)
    h.tube([(t * .024, -.068, -.006), (t * .043, -.043, -.001), (t * .057, -.018, .003), (t * .063, .003, .004)], [.0165, .0142, .0118, .0100], GLOVE, .006, 6, **G)
    h.disc((0, -.083, -.0125), (0, -.101, -.0125), .0315, PALM, .002, **G); h.box((-t * .012, -.092, -.044), (.012, .0075, .0035), RIG, .002, rnd=.003)
    if side > 0:                                   # altimeter
        h.M = At(0, -.046, -.0295) @ Ro(-4, 180, 0); h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0275, np.abs(z - .003) - .018), (-.03, -.03, -.02), (.03, .03, .024), RIG, .003, wet=.3)
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0235, np.abs(z - .023) - .0035), (-.03, -.03, .015), (.03, .03, .03), None, .001, op='cut')
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0228, .014 - z), (-.03, -.03, .012), (.03, .03, .03), CREAM, .001, op='paint', wet=.5)
        for i in range(12): a = i / 12 * math.tau; h.tube([(math.sin(a) * .0175, math.cos(a) * .0175, .0195), (math.sin(a) * .0215, math.cos(a) * .0215, .0195)], .0013 if i % 3 else .002, RED if 5 <= i <= 6 else BLACK, .001, op='paint')
        h.tube([(-.003, -.004, .0205), (.011, .013, .0205)], [.0022, .0011], RED, .001); h.ball((0, 0, .0205), .0032, RIG, .001); h.M = Matrix.Identity(4)
    h.mesh('boxhand_r' if side < 0 else 'boxhand_l', lambda p, n, c: noise(p, 24, 1) * .0005 + noise(p, 70, 2) * .00018)
def boxhand_matrix(s):
    e, w = Vector(sx(BOX['EL'], s)), Vector(sx(BOX['WR'], s)); y = ((w - e).normalized() + Vector((0, .25, -.02))).normalized(); z = Vector((0, .12, 1)); z = (z - y * z.dot(y)).normalized(); x = y.cross(z)
    R = Matrix((x, y, z)).transposed().to_4x4(); return Matrix.Translation(w - (R @ (HW * HS))) @ R @ Matrix.Scale(HS, 4)
BOXPARTS = {'boxbody': lambda: body(BOX), 'boxshoes': lambda: shoes(True), 'boxhead': lambda: head(True), 'boxhand': lambda: (openhand(-1), openhand(1))}

# ---------------------------------------------------------------- sprites
AROUND, ROWS = 12, 7                               # both 30 degrees apart, so front, back, sides, level, straight up and straight down are all exact
def views():                                       # directions to look from (height, around). Straight up and straight down need one view each: the rest would be the same picture turned
    return [(-90 + 180 * i / (ROWS - 1), 360 * j / AROUND) for i in range(ROWS) for j in range(1 if i in (0, ROWS - 1) else AROUND)]
NS, SPR = 128, os.path.join(OBJ, f'box_{AROUND}x{ROWS}')
def sprites(mid, size):                            # the sun stays put, only the camera goes around
    os.makedirs(SPR, exist_ok=True); r = bpy.context.scene.render; r.use_persistent_data = True; bpy.context.scene.cycles.samples = 48; LIGHTS.matrix_world = Matrix.Identity(4)
    bg = next(n for n in bpy.context.scene.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = .75; t0 = time.time()
    with open(os.path.join(SPR, 'size.txt'), 'w') as f: f.write(f'{size}')
    for i, (el, az) in enumerate(views()):
        out = os.path.join(SPR, f'{i:03d}.npy')
        if os.path.exists(out) and 'fresh' not in ARGS: continue
        CAM.matrix_world = At(*mid) @ Ro(-el, az, 0) @ At(0, 0, 30); CAM.data.ortho_scale = size; CAM.data.sensor_fit = 'VERTICAL'; r.resolution_x = r.resolution_y = NS * 4; r.resolution_percentage = 100
        if hasattr(r.image_settings, 'media_type'): r.image_settings.media_type = 'IMAGE'
        r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = os.path.join(OBJ, 'sprite.png'); bpy.ops.render.render(write_still=True)
        im = bpy.data.images.load(r.filepath); im.colorspace_settings.name = 'Non-Color'; a = np.empty(NS * NS * 64, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
        np.save(out, a.reshape(NS * 4, NS * 4, 4)[::-1].astype(np.float16)); print('SPRITE', i, f'{time.time() - t0:.0f} s', flush=True)
def pack():                                        # shrink, one palette of 255 colors for all, runs of pixels
    N = len(views()); rgb, on = np.zeros((N, NS, NS, 3), np.float32), np.zeros((N, NS, NS), bool)
    for i in range(N):
        A = np.load(os.path.join(SPR, f'{i:03d}.npy')).astype(np.float32); a = A[..., 3:]; al = a.reshape(NS, 4, NS, 4).mean((1, 3)); c = (A[..., :3] * a).reshape(NS, 4, NS, 4, 3).mean((1, 3)) / np.maximum(al, 1e-4)[..., None]; o = al > .5; B = np.zeros_like(c); w = np.zeros_like(al)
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
    raw = len(out); out += bytes(-len(out) % 4); W = np.frombuffer(bytes(out), '<u4')
    with open(os.path.join(SPR, 'size.txt')) as f: size = float(f.read())
    with open(os.path.join(ROOT, 'src', 'sprites_box.inc'), 'w') as f:
        f.write(f'// made by tools/clay_diver.py (pack): {len(idx)} views of the box position, {NS}x{NS}, {raw} bytes. Do not edit.\nstatic const int SPR_N = {len(idx)}, SPR_PX = {NS}, SPR_ROWS = {ROWS}, SPR_AROUND = {AROUND}; static const float SPR_SIZE = {size:.4f}f;   // meters a frame covers\n')
        f.write('static const float SPR_VIEW[][2] = {' + ','.join(f'{{{e:.4f}f,{z:.4f}f}}' for e, z in views()) + '};   // elevation, azimuth\n'); f.write('static const unsigned char SPR_PAL[256][3] = {' + ','.join('{%d,%d,%d}' % tuple(c) for c in p8) + '};\nstatic const unsigned int SPR_DATA[] = {\n')
        for i in range(0, len(W), 16): f.write(','.join(f'0x{v:x}' for v in W[i:i + 16]) + ',\n')
        f.write('};\n')
    sheet = np.where(idx[..., None] > 0, p8[idx] / 255., np.array((.27, .33, .42))); V = views(); blank = np.full((NS, NS, 3), (.27, .33, .42)); rows = [[sheet[i] for i, v in enumerate(V) if v[0] == e] for e in sorted({v[0] for v in V}, reverse=True)]
    save('box_sprites', grid([r + [blank] * (AROUND - len(r)) for r in rows])); print('PACKED', raw, 'bytes', flush=True)      # a row for each height, from straight above down, front view first

def boxjobs():
    global LIGHTS, CAM
    if any(k in ARGS for k in ('box', 'boxclose', 'sprites')):
        LIGHTS, CAM = scene(); load('boxbody', LAY); load('boxshoes', LAY); load('boxhead', LAY @ arched(BOXHEAD)); load('boxhand_r', LAY @ arched(boxhand_matrix(-1))); load('boxhand_l', LAY @ arched(boxhand_matrix(1))); bpy.context.view_layer.update()
        pts = np.vstack([np.array([o.data.vertices[i].co for i in range(0, len(o.data.vertices), 41)]) @ np.array(o.matrix_world)[:3, :3].T + np.array(o.matrix_world)[:3, 3] for o in bpy.data.objects if o.type == 'MESH']); lo, hi = pts.min(0), pts.max(0); mid = (lo + hi) / 2
        for i in range(400): q = pts[np.argmax(((pts - mid) ** 2).sum(1))]; mid = mid + (q - mid) / (i + 2)        # the smallest ball around him
        R = float(np.sqrt(((pts - mid) ** 2).sum(1).max())); size = R * 2 * NS / (NS - 4); print('BOUNDS', lo, hi, 'BALL', mid, R, 'FRAME', size, flush=True)
        if 'box' in ARGS: P = [shot('box ' + v, v, mid, 1.9, 900, 900) for v in VIEWS]; save('box_position', grid([P[:2], P[2:]]))
        if 'boxclose' in ARGS:
            P = []
            for s in (-1, 1): m = (LAY @ arched(boxhand_matrix(s))).translation; P.append([shot('hand', v, m, .34, 640, 640) for v in ('top', (89, 180, 0), 'front', (-25, s * 50, 0))])
            save('box_hands', grid(P))
            F = LAY @ Vector(arch(np.array([[0, .20, -.38]]))[0]); H = (LAY @ arched(BOXHEAD)).translation; T = LAY @ Vector(arch(np.array([[0, 1.25, 0]]))[0])
            P = [shot('close', v, c, h, 800, 800) for v, c, h in (((-20, 150, 0), F, .62), ('side', F, .5), ('back', F, .62), ((-5, 25, 0), H, .5), ('side', H, .5), ((-50, 150, 0), T, .8), ((50, 20, 0), T, .9), ('top', T, .9))]; save('box_close', grid([P[:4], P[4:]]))
        if 'sprites' in ARGS: sprites(mid, size)
    if 'pack' in ARGS: pack()
