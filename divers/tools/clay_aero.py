# The aerials: tuck, back flying, dodge, flip start, flip catch and the reach for the handle, and the poses in between every two of them.
# clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- sculpt:aero [poses:tuck,back] [redo]      the clay (only what is missing, unless redo)
#   blender -b -P tools/clay_diver.py -- aerokeys [draft] [poses:..]               pictures of the key poses, aeroclose: the hands, aerostrips: every change
#   blender -b -P tools/clay_diver.py -- aerocheck                                 where arms, legs and body run into each other, no pictures
# Unlike the first poses these are built already bent: the spine carries the torso, the arms hang on a stiff chest and the legs on
# a stiff pelvis, and left and right can differ. Numbers are his own upright frame, x is outward on both sides, y up, z forward.
# U upper arm, W forearm, el where the elbow points, palm where the palm faces, wrist how the hand bends away from the forearm,
# curl how far the fingers close, thigh and shank (degrees forward of straight down, how far out), point: how far the toes point
FIRST = FRAMES + EXITS                             # the poses of clay_box.py come first
def both(**k): return {1: dict(k), -1: dict(k)}
ARM = lambda U, W, el, palm, wrist=(0, 0, 0), curl=0: dict(U=U, W=W, el=el, palm=palm, wrist=wrist, curl=curl)
LEG = lambda thigh, shank, point: dict(thigh=thigh, shank=shank, point=point)
KEYS = {
    'tuck':  dict(arm=both(grip='shin', el=(1, -.25, -.35)), leg=both(**LEG((127, .34), (-14, .04), 34)), arch=-66, head=(1.668, .030, 34, 0)),
    'back':  dict(arm=both(**ARM((.95, .06, .24), (.76, .46, .42), (.1, -.9, .1), (.05, -.38, -.92), (0, .12, -.10), .12)), leg=both(**LEG((34, .30), (-26, .10), 42)), arch=-16, head=(1.674, .010, 12, 0)),
    'start': dict(arm=both(**ARM((.44, .52, .73), (.20, .66, .70), (.7, -.7, 0), (-.35, -.65, .60), (0, .10, .15), .15)), leg={1: LEG((62, .14), (-46, .06), 44), -1: LEG((46, .16), (-52, .08), 48)}, arch=-24, head=(1.678, .004, 4, 0)),
    'catch': dict(arm=both(**ARM((.86, -.16, .42), (.72, .24, .60), (.2, -.9, -.3), (-.10, .10, 1), (0, .15, -.15), 0)), leg=both(**LEG((26, .46), (-34, .30), 40)), arch=6, head=(1.690, -.020, -38, 0)),
    'dodge': dict(arm={1: ARM((.97, .20, .06), (.93, .34, .05), (0, -1, -.2), (.10, -.30, .95), (0, .05, 0), 0), -1: ARM((.42, -.86, .10), (.30, -.92, .22), (.5, 0, -1), (-.55, 0, .85), (0, 0, 0), .10)},
                  leg={1: LEG((44, .52), (-58, -.12), 46), -1: LEG((-4, .40), (-12, .34), 56)}, arch=16, head=(1.690, -.024, -44, 24)),
    'pull':  dict(arm={1: ARM((.52, .78, .30), (-.16, .92, .36), (.9, .1, 0), (0, -.30, .95), (0, .1, 0), 0), -1: dict(grip='handle', el=(.9, .5, -.35))}, leg=both(**LEG((-10, .20), (-46, .08), 46)), arch=30, head=(1.690, -.026, -46, -14)),
    # the two exits that are not curled up. lay: the gainer, chest open to the sky, arms thrown wide, head back, legs trailing together with soft knees. twist: upright and narrow, arms wrapped in front of the chest
    'lay':   dict(arm={1: ARM((.95, .20, -.10), (.93, .30, .06), (0, -1, -.25), (.05, -.20, .97), (0, .06, -.12), .05), -1: ARM((.96, .12, -.12), (.95, .20, .06), (0, -1, -.25), (.05, -.15, .98), (0, .04, -.12), .10)},
                  leg={1: LEG((14, .05), (-34, .04), 44), -1: LEG((8, .07), (-42, .05), 48)}, arch=34, head=(1.690, -.028, -48, 0)),
    'twist': dict(arm={1: ARM((.42, -.80, .42), (-.62, .66, .42), (.7, -.6, -.3), (-.25, -.10, -.96), (0, .08, .0), .55), -1: ARM((.44, -.84, .30), (-.60, .22, .77), (.7, -.6, -.3), (-.55, -.10, -.83), (-.20, .05, -.20), .55)},
                  leg={1: LEG((6, .04), (-6, .02), 52), -1: LEG((-4, .05), (-14, .03), 56)}, arch=6, head=(1.688, -.012, -8, -14)),
}
EDGES = [('box', 'tuck', 3), ('track', 'tuck', 3), ('back', 'tuck', 3), ('dodge', 'tuck', 3), ('box', 'back', 3), ('track', 'back', 3), ('box', 'dodge', 2), ('track', 'dodge', 3), ('back', 'dodge', 3),
         ('box', 'start', 2), ('track', 'start', 2), ('back', 'start', 2), ('start', 'tuck', 2), ('push', 'start', 2), ('tuck', 'catch', 2), ('catch', 'box', 2), ('catch', 'track', 2), ('catch', 'back', 2),
         ('box', 'pull', 2), ('track', 'pull', 3), ('tuck', 'pull', 3), ('back', 'pull', 3), ('dodge', 'pull', 2), ('start', 'pull', 2), ('catch', 'pull', 2)]
EDGES += [('push', 'lay', 2), ('lay', 'box', 3), ('lay', 'track', 3), ('lay', 'back', 2), ('lay', 'tuck', 3), ('lay', 'pull', 3), ('lay', 'dodge', 2), ('lay', 'catch', 2),
          ('push', 'twist', 2), ('twist', 'box', 3), ('twist', 'track', 3), ('twist', 'back', 3), ('twist', 'tuck', 3), ('twist', 'pull', 3), ('twist', 'dodge', 2), ('twist', 'catch', 2)]
LINKED = EDGES
KEYNAMES = ['tuck', 'back', 'start', 'catch', 'dodge', 'pull', 'lay', 'twist']
RIGHT = True                                       # the dodge to his right as poses of their own: mirrored sprites would carry the light on the wrong side
if RIGHT:
    KEYS['dodger'] = dict(KEYS['dodge'], arm={s: KEYS['dodge']['arm'][-s] for s in (1, -1)}, leg={s: KEYS['dodge']['leg'][-s] for s in (1, -1)}, head=(*KEYS['dodge']['head'][:3], -24)); KEYNAMES.append('dodger')
    EDGES += [('dodger' if a == 'dodge' else a, 'dodger' if b == 'dodge' else b, n) for a, b, n in EDGES if 'dodge' in (a, b)]
AERO = KEYNAMES + [f'{a}-{b}_{i}' for a, b, n in EDGES for i in range(1, n + 1)]
ALL = FIRST + len(AERO)
_p = next((a[6:].split(',') for a in ARGS if a.startswith('poses:')), None)
DO = [int(k) for a in ARGS if a.startswith('frames:') for k in a[7:].split(',')] or ([FIRST + i for i, n in enumerate(AERO) if n in _p or n.split('_')[0] in _p] if _p else list(range(ALL)))
def framename(i): return str(i) if i < FIRST else AERO[i - FIRST]

LEN = dict(U=.295, W=.285, thigh=.432, shank=.368)
def unit(v): v = np.array(v, float); return v / np.linalg.norm(v)
def out(v, s): return np.array((v[0] * s, v[1], v[2]), float)
def stiff(y): return np.array(arched(At(0, y, 0)) @ At(0, -y, 0))       # everything above the bend, or below it, as one piece
def setbend(a): global BK; BK = math.radians(a if abs(a) > .01 else .01) / .50; return stiff(BY1 + .05), stiff(BY0 - .05)
def on(M, p): return M[:3, :3] @ np.array(p, float) + M[:3, 3]
def ik(S, T, pole):                                # the elbow, and the wrist (as far as he gets)
    d = T - S; l = np.linalg.norm(d); a, b = LEN['U'], LEN['W']; m = min(l, (a + b) * .995); u = d / l; T = S + u * m; x = (a * a - b * b + m * m) / (2 * m); q = pole - u * (pole @ u); return S + u * x + q / np.linalg.norm(q) * math.sqrt(max(a * a - x * x, 0)), T
def legof(P, s, MP):                               # hip, knee, ankle in the world and the leg's outward axis
    L = P['leg'][s]; h = on(MP, out(FROM['leg'][0], s)); k = h + MP[:3, :3] @ out(L['thigh'], s); a = k + MP[:3, :3] @ out(L['shank'], s); return h, k, a
def keypose(name):
    if name in ('box', 'track', 'push'):
        e = exitkey({'box': None, 'push': PUSH}.get(name)) if name != 'track' else dict(U=np.subtract(TRACK['EL'], SH), W=np.subtract(TRACK['WR'], TRACK['EL']), el=np.array((0, 0, -1.)), palm=np.array(TRACK['palm'], float), wrist=np.array(TRACK['wrist'], float), thigh=np.subtract(TRACK['leg'][2], TRACK['leg'][0]), shank=np.subtract(TRACK['leg'][4], TRACK['leg'][2]), toes=TRACK['toes'], arch=TRACK['arch'], head=np.array(TRACK['head'], float))
        pt = e['toes'] + math.degrees(math.atan2(e['shank'][2], -e['shank'][1])); return dict(arm={s: dict(U=e['U'], W=e['W'], el=e['el'], palm=e['palm'], wrist=e['wrist'], curl=0.) for s in (1, -1)}, leg={s: dict(thigh=e['thigh'], shank=e['shank'], point=pt) for s in (1, -1)}, arch=float(e['arch']), head=np.append(e['head'], 0.), free=1. if name == 'push' else 0.)
    K = KEYS[name]; P = dict(arch=float(K['arch']), head=np.array(K['head'], float), free=1., arm={}, leg={s: dict(thigh=ang(*K['leg'][s]['thigh'], LEN['thigh']), shank=ang(*K['leg'][s]['shank'], LEN['shank']), point=K['leg'][s]['point']) for s in (1, -1)}); MC, MP = setbend(P['arch'])
    for s in (1, -1):
        A = K['arm'][s]
        if 'grip' in A:                            # the palm goes onto something: the wrist and the elbow follow from that
            if A['grip'] == 'shin': h, k, a = legof(P, s, MP); d = unit(a - k); x = MP[:3, :3] @ np.array((s, 0., 0)); x = unit(x - d * (x @ d)); f = np.cross(d, x) * s; n = unit(x * .80 + f * .60); t = unit(f * .80 - x * .60 - d * .10); p = k + (a - k) * .46 + n * .080; z = -n; y = t; c = .62
            else: p = bendpt((-.133, 1.020, -.181)) + (-.004, 0, 0); y = unit(MC[:3, :3] @ np.array((.50, -.80, -.12))); z = unit(np.array((.62, .30, .55))); z = unit(z - y * (z @ y)); p = p - z * .016 + y * .040; c = 1.
            w = p - y * (.043 * HS) - z * (.012 * HS); S = on(MC, out(SH, s)); E, W = ik(S, w, MC[:3, :3] @ out(A['el'], s)); I = MC[:3, :3].T; U, Wv = I @ (E - S), I @ (W - E); P['arm'][s] = dict(U=out(U, s), W=out(Wv, s), el=np.array(A['el'], float), palm=out(I @ z, s), wrist=out(I @ y - unit(Wv), s), curl=c); print('GRIP', name, s, 'reaches %.3f of %.3f' % (np.linalg.norm(w - S), LEN['U'] + LEN['W']), flush=True) if 'aerocheck' in ARGS else None
        else: P['arm'][s] = dict(U=unit(A['U']) * LEN['U'], W=unit(A['W']) * LEN['W'], el=np.array(A['el'], float), palm=np.array(A['palm'], float), wrist=np.array(A['wrist'], float), curl=float(A['curl']))
    return P
def turn(a, b, t):                                 # like swing, but halfway around when they point in opposite directions
    if unit(a) @ unit(b) < -.985: b = np.array(b, float) + np.array((.0, -.25, .1)) * np.linalg.norm(b)
    return swing(a, b, t)
def bowed(v, b): w = np.array(v, float) + np.array((b, 0, 0)) * np.linalg.norm(v); return w * (np.linalg.norm(v) / np.linalg.norm(w))
def between(A, B, t, bow=None):                    # bow: how far each arm swings out on the way, so the hand goes around the knee and not through it
    P = _between(A, B, t)
    for s, b in (bow or {}).items(): a = P['arm'][s]; b *= math.sin(math.pi * t); a['U'], a['W'] = bowed(a['U'], b), bowed(a['W'], b)
    return P
BOW = {('track', 'tuck'): {1: .30, -1: .30}, ('dodge', 'tuck'): {-1: .55}, ('dodger', 'tuck'): {1: .55}, ('twist', 'pull'): {-1: .75}, ('twist', 'tuck'): {1: .25, -1: .25}}
def _between(A, B, t):
    return dict(arch=A['arch'] * (1 - t) + B['arch'] * t, head=lerp(A['head'], B['head'], t), free=A['free'] * (1 - t) + B['free'] * t,
        arm={s: dict(U=swing(A['arm'][s]['U'], B['arm'][s]['U'], t), W=swing(A['arm'][s]['W'], B['arm'][s]['W'], t), el=lerp(A['arm'][s]['el'], B['arm'][s]['el'], t), palm=turn(A['arm'][s]['palm'], B['arm'][s]['palm'], t), wrist=lerp(A['arm'][s]['wrist'], B['arm'][s]['wrist'], t), curl=A['arm'][s]['curl'] * (1 - t) + B['arm'][s]['curl'] * t) for s in (1, -1)},
        leg={s: dict(thigh=swing(A['leg'][s]['thigh'], B['leg'][s]['thigh'], t), shank=swing(A['leg'][s]['shank'], B['leg'][s]['shank'], t), point=A['leg'][s]['point'] * (1 - t) + B['leg'][s]['point'] * t) for s in (1, -1)})
def bendpt(p): return arch(np.array([p], float))[0]
_box_setpose = setpose
def setpose(i):
    global POSE, TAG, BOXHEAD, J
    if i < FIRST: return _box_setpose(i)
    n = AERO[i - FIRST]
    if '-' in n: e, q = n.split('_'); a, b = e.split('-'); m = next(x[2] for x in LINKED if x[:2] == (a, b)); P = between(keypose(a), keypose(b), int(q) / (m + 1), BOW.get((a, b)))
    else: P = keypose(n)
    MC, MP = setbend(P['arch']); POSE, TAG = i, '_' + n; y, z, r, yaw = P['head']; BOXHEAD = At(0, y, z) @ Ro(r, yaw, 0); J = {'free': P['free']}
    for s in (1, -1):
        A, L = P['arm'][s], P['leg'][s]; S = on(MC, out(SH, s)); R = MC[:3, :3]; U, W = R @ out(A['U'], s), R @ out(A['W'], s); E = S + U; w = E + W; u = unit(U); q = R @ out(A['el'], s); q = unit(q - u * (q @ u)); q2 = -(unit(W) - u * (unit(W) @ u)); q = unit(q + q2 * 2)      # the elbow's point is on the outside of the bend
        h, k, a = legof(P, s, MP); th, sk = unit(k - h), unit(a - k); x = MP[:3, :3] @ np.array((1., 0, 0)); xt, xs = unit(x - th * (x @ th)), unit(x - sk * (x @ sk)); tf, sf = np.cross(th, xt) * 1., np.cross(sk, xs) * 1.; c = unit(th + sk) if np.linalg.norm(th + sk) > .2 else tf; xk = unit(x - c * (x @ c)); front = np.cross(c, xk)
        R3 = np.stack([xs, -sk, sf], 1); foot = Matrix.Translation(a + sk * .036) @ Matrix([list(v) for v in R3]).to_4x4() @ Ro(L['point'], 0, 0)
        J[s] = dict(S=S, E=E, W=w, u=u, q=q, h=h, k=k, a=a, x=xs, xt=xt, tf=tf, sf=sf, front=front, knee=np.stack([xk, -c, front], 1), foot=foot, leg=[h, h + (k - h) * .5 + tf * .010, k, k + (a - k) * .45 - sf * .010, a], hand=ahand(w, unit(unit(W) + R @ out(A['wrist'], s)), R @ out(A['palm'], s)), curl=A['curl'])
    pts = [(.50, (bendpt((0, 1.02, 0)) + bendpt((0, 1.35, -.03))) / 2), (.08, np.array(arched(BOXHEAD).translation))]
    for s in (1, -1): j = J[s]; pts += [(.03, (j['S'] + j['E']) / 2), (.03, (j['E'] + j['W']) / 2 + (j['W'] - j['E']) * .3), (.10, j['h'] * .55 + j['k'] * .45), (.05, j['k'] * .5 + j['a'] * .5)]
    J['com'] = sum(m * p for m, p in pts) / sum(m for m, _ in pts)
def ahand(w, y, z): y = Vector(y); z = Vector(z); z = (z - y * z.dot(y)).normalized(); x = y.cross(z); R = Matrix((x, y, z)).transposed().to_4x4(); return Matrix.Translation(Vector(w) - (R @ (HW * HS))) @ R @ Matrix.Scale(HS, 4)

class Bent(Lump):                                  # while .bent, torso shapes given for the straight spine land where the bent one has them
    bent = False
    def flat(s): return s.M == Matrix.Identity(4)
    def ap(s, fn, lo, hi, col, k=.02, op='add', wet=.15, cloth=0, M=None, edge=None):
        if s.bent and s.flat() and M is not None: M = arched(M)
        Lump.ap(s, fn, lo, hi, col, k, op, wet, cloth, M, edge)
    def tube(s, P, r, col, k=.02, n=6, **o): Lump.tube(s, arch(np.array(P, float)) if s.bent and s.flat() else P, r, col, k, n, **o)
    def strap(s, P, w, t, col, k=.004, **o): return Lump.strap(s, arch(np.array(P, float)) if s.bent else P, w, t, col, k, **o)
    def on(s, p, up=0, raw=False): return Lump.on(s, p if raw or not s.bent else tuple(bendpt(p)), up)
def abody():
    global JOINTS
    pts = [arch(np.array([(x, y, z) for x in (-.27, .27) for y in (.80, 1.0, 1.2, 1.4, 1.56) for z in (-.27, .15)], float))]; r = .125
    for s in (1, -1): j = J[s]; pts += [np.array(j['leg']) - r, np.array(j['leg']) + r, np.array([j['S'], j['E'], j['W']]) - .085, np.array([j['S'], j['E'], j['W']]) + .085]
    pts = np.vstack(pts); b = Bent(pts.min(0) - .02, pts.max(0) + .02, .005); C = dict(cloth=1); JOINTS = []
    for s in (1, -1): j = J[s]; JOINTS += [(*(j['k'] - j['front'] * .05), .10), (*j['a'], .07), (*(j['h'] + j['tf'] * .06), .09), (*j['E'], .09), (*j['S'], .08), (*(j['W'] * .85 + j['E'] * .15), .05)]
    JOINTS.append((*bendpt((0, 1.08, .08)), .10))
    for s in (-1, 1):
        b.bent = False; b.tube(J[s]['leg'], [.102, .090, .067, .067, .053], SUIT, .03, **C); b.bent = True; b.ball((s * .075, .93, -.055), (.088, .10, .085), SUIT, .05, **C)
    b.ball((0, .98, 0), (.165, .13, .112), SUIT, .05, **C); b.ball((0, 1.12, .005), (.142, .17, .102), SUIT, .06, **C); b.ball((0, 1.31, 0), (.172, .19, .118), SUIT, .05, **C)
    b.tube([(-.14, 1.45, -.02), (0, 1.475, -.025), (.14, 1.45, -.02)], [.066, .075, .066], SUIT, .05, **C)
    for s in (-1, 1):
        j = J[s]; leg, E, W, S = j['leg'], j['E'], j['W'], j['S']; b.bent = True; b.ball((s * .185, 1.45, -.01), (.072, .072, .070), SUIT, .05, **C); b.bent = False
        b.tube([S, (S + E) / 2 + j['q'] * .008, E, E * .55 + W * .45 + j['q'] * .008, W * .87 + E * .13], [.064, .057, .048, .047, .037], SUIT, .025, **C)
        X = [j['xt'] * s, j['xt'] * s, unit(j['xt'] + j['x']) * s, j['x'] * s, j['x'] * s]; b.tube([bendpt((s * .215, 1.0, -.01)), *[p + x * o for p, x, o in zip(leg[1:], X[1:], (.098, .082, .078, .062))]], [.038, .046, .04, .042, .04], TRIM, .01, op='paint', **C)
        b.tube([bendpt((s * .218, 1.41, -.05)), S + j['u'] * .15 + j['q'] * .0625, E + j['u'] * .022 + j['q'] * .0485], [.03, .036, .042], TRIM, .01, op='paint', **C)
        b.ap(lambda x, y, z: ell(x, y, z, (.046, .066, .026)), (-.046, -.066, -.026), (.046, .066, .026), TRIM, .014, M=Matrix.Translation(j['k'] + j['front'] * .052) @ Matrix([list(v) for v in j['knee']]).to_4x4(), cloth=.4)
        a, c = leg[4], leg[3]; u = unit(a - c); b.disc(a + u * .012, a + u * .036, .0585, TRIM, .008, .009, cloth=.3); d = unit(W - E); b.disc(W - d * .050, W - d * .018, .0415, TRIM, .004, cloth=.2)
    b.bent = True; b.ring((0, 1.518, -.012), .064, .018, TRIM, .012, (78, 0, 0), cloth=.2); container(b)
    b.freeze(); b.strap([(0, 1.49, .075), (0, 1.40, .118), (0, 1.25, .128), (0, 1.08, .115), (0, .92, .118)], .009, .0050, TRIM)
    for s in (-1, 1):
        q = lambda *P: [(s * x, y, z) for x, y, z in P]; j = J[s]; MP = stiff(BY0 - .05); T = np.linalg.inv(MP); L = [T[:3, :3] @ v for v in (unit(j['k'] - j['h']), j['tf'], j['xt'] * s)]; hp = np.array((s * .092, .94, -.005)); ring = lambda f, x, d, r: tuple(hp + L[0] * d + (L[1] * f + L[2] * x) * r)      # around the thigh, wherever it goes
        b.bent = False; R = lambda *P: [tuple(on(MP, p)) for p in P]
        Lump.strap(b, R(ring(1, .1, .085, .10), ring(.55, -.8, .105, .10), ring(-.3, -.95, .09, .10), ring(-.9, -.2, .055, .11), ring(-.6, .8, .0, .11), ring(.1, 1, -.03, .11)) + [tuple(bendpt(p)) for p in q((.175, .985, .06), (.150, 1.0, .09))], .024, .013, WEB); b.bent = True
        Q = b.strap(q((.146, 1.28, .115), (.142, 1.22, .115), (.140, 1.10, .10), (.150, 1.0, .09)), .022, .014, WEB)
        q3 = bendpt((s * abs(.1475), 1.325, .115)); at = [b.on(tuple(p), u, True) for p, u in ((Q[6], .004), (Q[2], .0065), (q3, .008))]; K = MC_(); f = K[:3, :3] @ np.array((0, 0, 1.)); b.ribbon([*[m.translation for m in at], bendpt((s * .147, 1.368, .105)), bendpt((s * .150, RINGY - .017, RINGZ))], [*[m.col[2][:3] for m in at], tuple(np.array(at[2].col[2][:3]) * .4 + f * .6), tuple(f)], .0215, [.0075, .0075, .0080, .0095, .0112], WEB)
        b.strap(q((.150, 1.39, .09), (.150, 1.43, .09), (.145, 1.51, .03), (.120, 1.52, -.05), (.10, 1.47, -.13)), .026, .015, RIG)
        b.strap(q((.148, 1.03, .09), (.172, 1.05, .02), (.155, 1.06, -.07), (.125, 1.07, -.13)), .018, .011, WEB)
        b.M = b.on((s * .150, 1.015, .10), .019); b.ring((0, 0, 0), .021, .0055, STEEL, .003, wet=.7); b.M = Matrix.Identity(4)
    b.strap([(-.142, 1.30, .11), (-.07, 1.295, .125), (0, 1.292, .13), (.07, 1.295, .125), (.142, 1.30, .11)], .017, .012, WEB); b.M = b.on((-.085, 1.297, .11), .013); b.box((0, 0, 0), (.021, .021, .006), STEEL, .003, rnd=.005, wet=.7); b.M = Matrix.Identity(4)
    b.M = b.on((-.140, 1.185, .10), .020); b.box((0, 0, 0), (.021, .043, .014), RED, .004, rnd=.012)
    b.M = b.on((.140, 1.185, .10), .020); b.ring((0, 0, 0), .032, .0078, STEEL, .003, sx=.72, wet=.7); b.box((0, .036, -.002), (.019, .013, .010), RED, .003, rnd=.008); b.M = Matrix.Identity(4)
    stowed(b); b.bent = False; b.mesh('abody' + TAG, body_skin)
def MC_(): return stiff(BY1 + .05)

CURLS = 5
def closehand(side, c):                            # the open hand with its fingers bent: 0 flat, 1 a fist around something thin
    h = Lump((-.09, -.155, -.075), (.09, .125, .085), .0014); t = -side; G = dict(wet=.12)
    h.tube([(0, -.088, -.012), (0, -.118, -.012)], [.0265, .028], GLOVE, .01, **G)
    B = [(.031, .008), (.0105, .013), (-.0105, .010), (-.030, .001)]; Ln = [.070, .078, .073, .057]; A = [7, 1.5, -4, -12]; r = [.0103, .0106, .0102, .0090]
    for x, y in B: h.tube([(t * x * .55, -.080, -.012), (t * x * .92, -.036, -.014), (t * x, y, -.013)], [.0165, .0150, .0118], GLOVE, .010, **G)
    h.ball((t * .023, -.050, -.001), (.017, .028, .014), GLOVE, .012, **G); h.ball((-t * .023, -.052, -.002), (.013, .031, .012), GLOVE, .010, **G)
    for i, (x, y) in enumerate(B):
        a = math.radians(A[i] * (1 - .8 * c)); side_ = np.array((t * math.sin(a), math.cos(a), 0)); P = [np.array((t * x, y, -.013))]; f = math.radians(4 + 66 * c)
        for part, more in ((.42, 82), (.32, 46), (.26, 0)): P.append(P[-1] + (side_ * math.cos(f) + np.array((0, 0, 1)) * math.sin(f)) * Ln[i] * part); f += math.radians(8 + more * c)
        h.tube(P, [r[i] * k for k in (1.10, 1.04, 1.0, .88)], GLOVE, .0024, 5, **G); h.ball((t * x, y + .002, -.0195), (r[i] * .95, r[i], r[i] * .55), GLOVE, .006, **G)
    T0 = [(t * .024, -.068, -.006), (t * .043, -.043, -.001), (t * .057, -.018, .003), (t * .063, .003, .004)]; T1 = [(t * .026, -.066, -.004), (t * .043, -.043, .010), (t * .040, -.022, .030), (t * .016, -.012, .0405)]
    h.tube([tuple(lerp(a, b, c)) for a, b in zip(T0, T1)], [.0165, .0142, .0118, .0100], GLOVE, .005, 6, **G)
    h.disc((0, -.083, -.0125), (0, -.101, -.0125), .0315, PALM, .002, **G); h.box((-t * .012, -.092, -.044), (.012, .0075, .0035), RIG, .002, rnd=.003)
    if side > 0:                                   # altimeter, as on the open hand
        h.M = At(0, -.046, -.0295) @ Ro(-4, 180, 0); h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0275, np.abs(z - .003) - .018), (-.03, -.03, -.02), (.03, .03, .024), RIG, .003, wet=.3)
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0235, np.abs(z - .023) - .0035), (-.03, -.03, .015), (.03, .03, .03), None, .001, op='cut')
        h.ap(lambda x, y, z: np.maximum(np.hypot(x, y) - .0228, .014 - z), (-.03, -.03, .012), (.03, .03, .03), CREAM, .001, op='paint', wet=.5)
        for i in range(12): a = i / 12 * math.tau; h.tube([(math.sin(a) * .0175, math.cos(a) * .0175, .0195), (math.sin(a) * .0215, math.cos(a) * .0215, .0195)], .0013 if i % 3 else .002, RED if 5 <= i <= 6 else BLACK, .001, op='paint')
        h.tube([(-.003, -.004, .0205), (.011, .013, .0205)], [.0022, .0011], RED, .001); h.ball((0, 0, .0205), .0032, RIG, .001); h.M = Matrix.Identity(4)
    h.mesh(handname(side, c), lambda p, n, c: noise(p, 24, 1) * .0005 + noise(p, 70, 2) * .00018)
def handname(s, c): k = int(round(c * (CURLS - 1))); return ('boxhand_r' if s < 0 else 'boxhand_l') if k == 0 else f'ahand_{"r" if s < 0 else "l"}_{k}'
def there(n): return 'redo' not in ARGS and os.path.exists(os.path.join(OBJ, n + '.npz'))
def sculptaero():
    global BOXFOOT
    for s in (-1, 1):
        for k in range(1, CURLS):
            if not there(handname(s, k / (CURLS - 1))): closehand(s, k / (CURLS - 1))
        n = 'ashoe_' + ('r' if s < 0 else 'l')
        if not there(n): shoes(True, s, n)
    for i in DO:
        if i < FIRST: continue
        setpose(i); t0 = time.time()
        if not there('abody' + TAG): abody()
        if not there('boxhead' + TAG): head(True)
        print('AERO', AERO[i - FIRST], f'{time.time() - t0:.0f} s', flush=True)
BOXPARTS['aero'] = sculptaero
_box_pieces = pieces
def pieces():
    if POSE < FIRST: return _box_pieces()
    return [('abody' + TAG, LAY), ('boxhead' + TAG, LAY @ arched(BOXHEAD))] + [(handname(s, J[s]['curl']), LAY @ J[s]['hand']) for s in (-1, 1)] + [('ashoe_' + ('r' if s < 0 else 'l'), LAY @ J[s]['foot']) for s in (-1, 1)]

def gap(a, b, c, d):                               # how close two bones come
    t = np.linspace(0, 1, 25)[:, None]; P, Q = a + (b - a) * t, c + (d - c) * t; return float(np.sqrt(((P[:, None] - Q[None]) ** 2).sum(-1)).min())
def aerocheck():
    for i in range(FIRST, SPL0):
        setpose(i); bad = []; T = [('hips', bendpt((0, .95, 0)), bendpt((0, 1.08, 0)), .115), ('belly', bendpt((0, 1.08, 0)), bendpt((0, 1.22, 0)), .105), ('chest', bendpt((0, 1.22, 0)), bendpt((0, 1.38, 0)), .125), ('rig', bendpt((0, 1.10, -.15)), bendpt((0, 1.40, -.15)), .09), ('head', *[np.array(arched(BOXHEAD).translation)] * 2, .115)]
        for s in (1, -1):
            j = J[s]; tip = np.array(j['hand'] @ Vector((0, .055 - .06 * j['curl'], -.005))); side = 'LR'[s < 0]
            arm = [('forearm ' + side, j['E'], j['W'], .046), ('hand ' + side, j['W'], tip, .022)]
            legs = [(f'thigh {"LR"[q < 0]}', J[q]['h'] * .8 + J[q]['k'] * .2, J[q]['k'], .080) for q in (1, -1)] + [(f'shin {"LR"[q < 0]}', J[q]['k'], J[q]['a'], .060) for q in (1, -1)]
            for n, a, b, r in arm:
                for m, c, d, r2 in T + legs + ([(f'arm {"LR"[s > 0]}', J[-s]['E'], J[-s]['W'], .046)] if s > 0 else []):
                    g = gap(a, b, c, d) - r - r2
                    if g < -.012: bad.append(f'{n} in {m} {-g * 1000:.0f} mm')
            for m, c, d, r2 in T[1:3] + T[4:]:
                g = gap(j['k'], j['a'], c, d) - .062 - r2
                if g < -.03: bad.append(f'shin {side} in {m} {-g * 1000:.0f} mm')
        g = min(gap(J[1]['k'], J[1]['a'], J[-1]['k'], J[-1]['a']) - .12, gap(J[1]['h'] * .5 + J[1]['k'] * .5, J[1]['k'], J[-1]['h'] * .5 + J[-1]['k'] * .5, J[-1]['k']) - .15)
        if g < -.01: bad.append(f'legs {-g * 1000:.0f} mm')
        print('CHECK %-16s com %+.2f %+.2f %+.2f  %s' % (AERO[i - FIRST], *(J['com'] - (0, 1.1, 0)), '; '.join(bad) or 'clear'), flush=True)
def aerojobs():
    if 'aerocheck' in ARGS: aerocheck()
    D = [i for i in DO if i >= FIRST]; keys = [i for i in D if '-' not in AERO[i - FIRST]]
    if 'aerokeys' in ARGS:                         # from the side, from above, from in front and from three quarters behind
        for i in keys: setpose(i); dress(); m, _ = ball(); P = [shot(AERO[i - FIRST] + ' ' + str(v), v, m, 1.9, 800, 800) for v in ('side', 'top', (-15, 25, 0), (-25, 215, 0), (75, 20, 0), (10, 90, 0))]; save('aero_' + AERO[i - FIRST], grid([P[:3], P[3:]]))
    if 'aeroclose' in ARGS:                        # both hands from all around, the feet and the face
        for i in D:
            setpose(i); dress(); P = [[shot('hand', v, (LAY @ J[s]['hand']).translation, .42, 560, 560) for v in ('top', (80, 180, 0), 'front', (-20, s * 60, 0), (0, -s * 110, 0))] for s in (-1, 1)]; save('aero_hands_' + AERO[i - FIRST], grid(P))
    if 'aerostrips' in ARGS:                       # every change, left to right, from the side, above and three quarters
        at = {'box': 0, 'track': FRAMES - 1, 'push': FRAMES + 4}; name = lambda n: at[n] if n in at else FIRST + AERO.index(n)
        for a, b, n in EDGES:
            if _p and a not in _p and b not in _p and f'{a}-{b}' not in _p: continue
            R = [[], [], []]
            for f in [name(a)] + [FIRST + AERO.index(f'{a}-{b}_{k}') for k in range(1, n + 1)] + [name(b)]:
                setpose(f); dress(); m, _ = ball(); [R[k].append(shot(f'{a}-{b} {f}', v, m, 2.0, 420, 420)) for k, v in enumerate(('side', 'top', (-25, 215, 0)))]
            save(f'strip_{a}_{b}', grid(R))
