# The freefall poses: the box position (BOX), the track (TRACK) and the ones in between (setpose). clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- sculpt:boxbody,boxshoes,boxhead,boxhand [frames:0,3,7]
# Pictures and sprites of them are made by clay_sprites.py.
# He is sculpted upright, gets his arch afterwards (arch) and is then laid on his belly (LAY).
BOX = dict(name='boxbody', box=True, lo=(-.70, .16, -.50), hi=(.70, 1.92, .24), EL=(.462, 1.535, -.062), WR=(.590, 1.790, -.074), leg=[(.092, .94, -.005), (.142, .735, -.030), (.188, .520, -.072), (.200, .395, -.205), (.206, .275, -.345)], pad=(.190, .476, -.034), padrot=28)
BOXHEAD = At(0, 1.690, -.030) @ Ro(-56, 0, 0); BOXNECK = (0, 1.500, -.020); BOXFOOT = (.207, .247, -.373, 98)      # ankle, and how far the toes are pointed
BY0, BY1, BYC, BK = .90, 1.40, 1.10, math.radians(39) / .50     # the spine bends between these heights, straight at BYC

# ---- from the box into a track: legs straight and together, arms swept back along the sides, the arch flattened. FRAMES poses, 0 is the box
FRAMES, TAG, POSE = 8, '', 0
BOX['trim'] = [(.235, 1.40, -.02), (.34, 1.435, -.04), (.497, 1.495, -.062)]
FROM = dict(BOX, foot=(.001, -.028, -.028), toes=98, arch=39, head=(1.690, -.030, -56), palm=(0, .12, 1), wrist=(0, .25, -.02))
TRACK = dict(EL=(.275, 1.172, -.055), WR=(.350, .898, -.060), leg=[(.092, .94, -.005), (.100, .72, .006), (.103, .504, -.014), (.100, .32, -.046), (.095, .138, -.040)], pad=(.105, .506, .041), padrot=2, foot=(0, -.040, -.002), toes=68, arch=5, head=(1.693, -.022, -52), palm=(-.28, 0, 1), wrist=(0, 0, 0))
def lerp(a, b, t): return np.array(a, float) * (1 - t) + np.array(b, float) * t
def swing(a, b, t):                                # from one bone's direction to the other's along the arc, so it never gets shorter
    a, b = np.array(a, float), np.array(b, float); la, lb = np.linalg.norm(a), np.linalg.norm(b); a, b = a / la, b / lb; w = math.acos(np.clip(a @ b, -1, 1)); s = math.sin(w)
    return (a if s < 1e-5 else (a * math.sin((1 - t) * w) + b * math.sin(t * w)) / s) * (la * (1 - t) + lb * t)
def setpose(i):
    global BOX, BOXHEAD, BOXFOOT, BK, TAG, POSE
    if i >= FRAMES: return setexit(i - FRAMES)
    A, B, t = FROM, TRACK, i / (FRAMES - 1); d = lambda k, a, b: swing(np.subtract(A[k][b], A[k][a]), np.subtract(B[k][b], B[k][a]), t); S = np.array(SH)
    U = swing(np.subtract(A['EL'], S), np.subtract(B['EL'], S), t); E = S + U; W = E + swing(np.subtract(A['WR'], A['EL']), np.subtract(B['WR'], B['EL']), t)
    h = lerp(A['leg'][0], B['leg'][0], t); k = h + d('leg', 0, 2); a = k + d('leg', 2, 4); mid = lambda n, p, q: (p + q) / 2 + lerp(np.subtract(A['leg'][n], np.add(A['leg'][n - 1], A['leg'][n + 1]) / 2), np.subtract(B['leg'][n], np.add(B['leg'][n - 1], B['leg'][n + 1]) / 2), t)
    u = U / np.linalg.norm(U); q = np.array((-u[1], u[0], 0)) * -1; q /= np.linalg.norm(q); q = q * math.cos(t * math.pi / 2) + np.array((0, 0, -1)) * math.sin(t * math.pi / 2)      # the arm turns in the shoulder: the elbow's point goes from down to back
    foot = a + swing(A['foot'], B['foot'], t); BK = math.radians(A['arch'] * (1 - t) + B['arch'] * t) / .50; y, z, r = lerp(A['head'], B['head'], t); TAG, POSE = (f'_{i}' if i else ''), i
    BOX = dict(name='boxbody' + TAG, box=True, EL=tuple(E), WR=tuple(W), leg=[tuple(p) for p in (h, mid(1, h, k), k, mid(3, k, a), a)], pad=tuple(k + swing(np.subtract(A['pad'], A['leg'][2]), np.subtract(B['pad'], B['leg'][2]), t)), padrot=A['padrot'] * (1 - t) + B['padrot'] * t,
               trim=A['trim'] if i == 0 else [tuple(lerp(A['trim'][0], (.205, 1.42, -.055), t)), tuple(S + u * .15 + q * .0625), tuple(E + u * .022 + q * .0485)], palm=lerp(A['palm'], B['palm'], t), wrist=lerp(A['wrist'], B['wrist'], t))
    BOX['lo'] = (-max(E[0], W[0]) - .11, a[1] - .115, min(-.34, a[2] - .155)); BOX['hi'] = (max(E[0], W[0]) + .11, max(1.64, W[1] + .13), .24)
    BOXHEAD = At(0, y, z) @ Ro(r, 0, 0); BOXFOOT = (*foot, A['toes'] * (1 - t) + B['toes'] * t)

# ---- the exit: EXITS poses after those, from standing on the edge (the first) through a crouch and the push to just before the box. The numbers
# are in his own upright frame: U upper arm, W forearm, el where the elbow points, thigh and shank (degrees forward of straight down, how far out),
# toes (how far they point down), head (y, z, turn). lean: how far the whole man tips forward in the game, 0 upright, 90 on his belly
EXITS = 7; ALL = FRAMES + EXITS
STANDING = dict(U=(.21, -.975, .01), W=(.05, -.965, .25), el=(.1, 0, -1), palm=(-1, 0, .25), wrist=(0, 0, .04), thigh=(4, .030), shank=(-3, .020), toes=-2, arch=4, head=(1.672, .004, 6), lean=0)
CROUCH = dict(U=(.30, -.78, -.55), W=(.12, -.92, -.38), el=(.2, .5, -.8), palm=(-1, 0, .35), wrist=(0, 0, 0), thigh=(58, .120), shank=(-3, -.010), toes=-24, arch=-20, head=(1.684, -.004, -34), lean=32)
PUSH = dict(U=(.66, .60, .46), W=(.34, .82, .46), el=(.3, -1, 0), palm=(0, -.74, .67), wrist=(0, .1, 0), thigh=(15, .050), shank=(1, .020), toes=26, arch=12, head=(1.688, -.012, -30), lean=42)
def ang(d, out, l): a = math.radians(d); v = np.array((out, -math.cos(a), math.sin(a))); return v / np.linalg.norm(v) * l
def exitkey(P):
    if P is None:                                  # the box, put the same way
        A = FROM; L = [np.array(p) for p in A['leg']]; return dict(U=np.subtract(A['EL'], SH), W=np.subtract(A['WR'], A['EL']), el=np.array((.29, -.94, 0)), palm=np.array(A['palm'], float), wrist=np.array(A['wrist'], float), thigh=L[2] - L[0], shank=L[4] - L[2], toes=A['toes'], arch=A['arch'], head=np.array(A['head'], float), foot=np.array((-.0238, .0316)), lean=90)
    u = lambda v, l: np.array(v, float) / np.linalg.norm(v) * l
    return dict(P, U=u(P['U'], .295), W=u(P['W'], .285), el=np.array(P['el'], float), palm=np.array(P['palm'], float), wrist=np.array(P['wrist'], float), thigh=ang(*P['thigh'], .432), shank=ang(*P['shank'], .368), head=np.array(P['head'], float), foot=np.array((-.025, .008)))
def setexit(n):
    global BOX, BOXHEAD, BOXFOOT, BK, TAG, POSE, LEAN, TOE
    A, B, t = next((exitkey(a), exitkey(b), (n - i) / (j - i)) for i, j, a, b in ((0, 2, STANDING, CROUCH), (2, 4, CROUCH, PUSH), (4, EXITS, PUSH, None)) if i <= n < j)
    m = lambda k: A[k] * (1 - t) + B[k] * t; S = np.array(SH, float); U = swing(A['U'], B['U'], t); E = S + U; W = E + swing(A['W'], B['W'], t); u = U / np.linalg.norm(U); q = m('el'); q = q - u * (q @ u); q /= np.linalg.norm(q)
    h = np.array(FROM['leg'][0]); th, sk = swing(A['thigh'], B['thigh'], t), swing(A['shank'], B['shank'], t); k = h + th; a = k + sk; toes = m('toes'); f = math.radians(toes); fy, fz = m('foot'); BK = math.radians(m('arch') or .01) / .50; y, z, r = m('head')
    c = th / np.linalg.norm(th) + sk / np.linalg.norm(sk); c = math.atan2(c[2], -c[1]); front = np.array((0, math.sin(c), math.cos(c))); tf, sf = [np.cross(v / np.linalg.norm(v), (1, 0, 0)) for v in (th, sk)]      # which way the knee, the thigh and the shin face
    TAG, POSE, LEAN = f'_{FRAMES + n}', FRAMES + n, m('lean'); L = [h, h + th * .5 + tf * .010, k, k + sk * .45 - sf * .010, a]
    BOX = dict(name='boxbody' + TAG, box=True, EL=tuple(E), WR=tuple(W), leg=[tuple(p) for p in L], pad=tuple(k + front * .052), padrot=-math.degrees(c), trim=[(.218, 1.41, -.04), tuple(S + u * .15 + q * .0625), tuple(E + u * .022 + q * .0485)], palm=m('palm'), wrist=m('wrist'))
    pts = np.array([E, W, *L]); BOX['lo'] = (-max(E[0], W[0], .20) - .11, pts[:, 1].min() - .115, min(-.34, pts[:, 2].min() - .155)); BOX['hi'] = (max(E[0], W[0], .20) + .11, max(1.64, W[1] + .13), max(.24, pts[:, 2].max() + .13))
    BOXHEAD = At(0, y, z) @ Ro(r, 0, 0); BOXFOOT = (a[0], a[1] + fy * math.cos(f) - fz * math.sin(f), a[2] + fy * math.sin(f) + fz * math.cos(f), toes)
    p = arch(np.array([At(*BOXFOOT[:3]) @ Ro(toes, 0, 0) @ Vector((0, -.104, .088))]))[0]; TOE = (-p[2], p[1] - 1.10); print('EXIT', n, 'lean %.0f, sole tips down %.1f, toes at %.3f %.3f' % (LEAN, toes + LEAN + .4 * m('arch'), *TOE), flush=True)      # what he stands on, from his belly: along his back, toward his head

def spine(y):                                    # angle, and the bent spine's y and z at a height
    y = np.asarray(y, float); ph = BK * (np.clip(y, BY0, BY1) - BYC); lo, hi = BK * (BY0 - BYC), BK * (BY1 - BYC)
    over = np.maximum(y - BY1, 0); less = np.minimum(y - BY0, 0); e = over * math.cos(hi) + less * math.cos(lo); g = -(over * math.sin(hi) + less * math.sin(lo))
    return ph, BYC + np.sin(ph) / BK + e, -(1 - np.cos(ph)) / BK + g
def arch(p): ph, cy, cz = spine(p[:, 1]); return np.stack([p[:, 0], cy + p[:, 2] * np.sin(ph), cz + p[:, 2] * np.cos(ph)], 1)
def arched(M):                                     # the same for something stiff that sits beyond the bend
    y = M.translation.y; ph, cy, cz = spine(y); return At(0, float(cy), float(cz)) @ Matrix.Rotation(-float(ph), 4, 'X') @ At(0, -y, 0) @ M
LAY = Ro(90, 0, 0)                                 # on his belly: head toward +z, back up

def boxjoints():
    leg, E, W = BOX['leg'], BOX['EL'], BOX['WR']; J = ((leg[2][0], leg[2][1], leg[2][2] - .05, .10), (*leg[4], .07), (.09, .86, -.06, .09), (*E, .09), (.21, 1.46, .0, .08), (*(np.array(W) * .85 + np.array(E) * .15), .05))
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
    e, w = Vector(sx(BOX['EL'], s)), Vector(sx(BOX['WR'], s)); y = ((w - e).normalized() + Vector(BOX['wrist'])).normalized(); z = Vector(sx(BOX['palm'], s)); z = (z - y * z.dot(y)).normalized(); x = y.cross(z)
    R = Matrix((x, y, z)).transposed().to_4x4(); return Matrix.Translation(w - (R @ (HW * HS))) @ R @ Matrix.Scale(HS, 4)
DO = [int(k) for a in ARGS if a.startswith('frames:') for k in a[7:].split(',')] or list(range(ALL))         # which poses to work on
def each(f):
    for i in DO: setpose(i); f()
BOXPARTS = {'boxbody': lambda: each(lambda: body(BOX)), 'boxshoes': lambda: each(lambda: shoes(True)), 'boxhead': lambda: each(lambda: head(True)), 'boxhand': lambda: (openhand(-1), openhand(1))}
def pieces(): return [('boxbody' + TAG, LAY), ('boxshoes' + TAG, LAY), ('boxhead' + TAG, LAY @ arched(BOXHEAD)), ('boxhand_r', LAY @ arched(boxhand_matrix(-1))), ('boxhand_l', LAY @ arched(boxhand_matrix(1)))]
def ball():                                        # the smallest ball around him in this pose: center, radius
    pts = np.vstack([np.load(os.path.join(OBJ, n + '.npz'))['p'][::41] @ np.array(M)[:3, :3].T + np.array(M)[:3, 3] for n, M in pieces()]); mid = (pts.min(0) + pts.max(0)) / 2
    for i in range(400): q = pts[np.argmax(((pts - mid) ** 2).sum(1))]; mid = mid + (q - mid) / (i + 2)
    return mid, float(np.sqrt(((pts - mid) ** 2).sum(1).max()))

