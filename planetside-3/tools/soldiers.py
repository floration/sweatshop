# soldiers.py - the three crews' fighters. The body is sculpted first; the uniform is then laid over it as real cloth, a little too big, and falls into its own
# folds; armor, pouches, boots and helmets are pressed onto the same body. Origin at the hip, the soles at y = -.94, the arms hang out at 45 degrees.
# The game bends it with thirteen bones: 0 hip, 1 chest, 2 head, 3 4 left arm, 5 6 right arm, 7 8 9 left leg and foot, 10 11 12 right leg and foot.
from kit import *

SH = np.array((.190, .535, -.005)); AD = np.array((math.sqrt(.5), -math.sqrt(.5), 0)); EL = SH + AD * .30; WR = SH + AD * .58; HIP = np.array((.105, 0, 0)); KN = np.array((.105, -.44, 0)); AN = np.array((.105, -.86, 0))
def m2(p, s): return (p[0] * s, p[1], p[2])
def bones(p):                                  # which two bones move a point, and how much the first one does
    p = np.asarray(p, float); L = p[:, 0] > 0; q = p * (1, 1, 1); q[:, 0] = np.abs(q[:, 0]); r = q - SH; t = r @ AD; off = np.linalg.norm(r - t[:, None] * AD, axis=1); arm = (t > -.05) & (off < np.where(t < .15, .125, .16)) & (q[:, 0] > .125) & (q[:, 1] > .02) & ((t > .06) | (q[:, 1] > .40))
    b0 = np.zeros(len(p), int); b1 = np.ones(len(p), int); w = 1 - step(.00, .20, q[:, 1])
    leg = q[:, 1] < .03; h = step(.05, -.09, q[:, 1]) * step(-.035, .035, q[:, 0] + np.clip(-q[:, 1] - .10, 0, 1)); T = np.where(L, 7, 10); b1 = np.where(leg, T, b1); w = np.where(leg, 1 - h, w)
    kn = q[:, 1] < -.25; b0 = np.where(kn, T, b0); b1 = np.where(kn, T + 1, b1); w = np.where(kn, 1 - step(-.385, -.495, q[:, 1]), w)
    an = q[:, 1] < -.70; b0 = np.where(an, T + 1, b0); b1 = np.where(an, T + 2, b1); w = np.where(an, 1 - step(-.80, -.89, q[:, 1]), w)
    U = np.where(L, 3, 5); up = arm & (t < .15); b0 = np.where(up, 1, b0); b1 = np.where(up, U, b1); w = np.where(up, 1 - step(-.045, .060, t) * (1 - step(.080, .125, off)), w); lo = arm & (t >= .15); b0 = np.where(lo, U, b0); b1 = np.where(lo, U + 1, b1); w = np.where(lo, 1 - step(.255, .345, t), w); return b0, b1, w
def rigid(l, r=None):                          # a piece that hangs on one bone, on its own side
    return lambda p: (np.where(np.mean(np.asarray(p)[:, 0]) > 0, l, r if r is not None else l) * np.ones(len(p), int),) * 2 + (np.ones(len(p)),)

def body(k=1.):                                # what is under the uniform. k: how broad
    b = Lump((-.72, -.98, -.24), (.72, .66, .24), .006); S = 'nylon'
    [b.tube([(s * .035, .640, -.018), (s * .085, .592, -.020), (s * .160, .560, -.012)], [.040, .046, .050], S, .04) for s in (-1, 1)]; b.ball((0, .02, .0), (.150, .115, .112), S); b.ball((0, .17, .004), (.142 * k, .14, .104), S, .05); b.ball((0, .36, .004), (.170 * k, .19, .120), S, .05); b.tube([(-.150, .505, -.010), (0, .530, -.012), (.150, .505, -.010)], [.062, .080, .062], S, .05); b.tube([(0, .52, -.010), (0, .64, .008)], .062, S, .03)
    for s in (-1, 1):
        b.ball(m2(SH, s), (.068, .068, .066), S, .04); b.tube([m2(SH, s), m2(SH + AD * .14, s), m2(EL, s)], [.062 * k, .054 * k, .044], S, .03); b.tube([m2(EL, s), m2(EL + AD * .09, s), m2(WR, s)], [.045, .046 * k, .030], S, .02)
        b.ball((s * .085, -.03, -.030), (.090, .100, .095), S, .04); b.tube([m2(HIP, s), (s * .108, -.20, .004), (s * .106, -.42, .004)], [.090 * k, .080 * k, .056], S, .03); b.tube([(s * .105, -.43, .004), (s * .106, -.58, -.012), (s * .105, -.84, -.004)], [.056, .057, .040], S, .02)
    return b

def dressed(b, big=.10, seed=1):               # the uniform: a skin just outside the body, let go for a second or two
    f = b.field(); c = Lump(b.lo, b.hi, .0085); X, Y, Z = np.meshgrid(*[c.lo[i] + c.step * np.arange(c.D.shape[i], dtype=F4) for i in range(3)], indexing='ij'); c.D = f(X, Y, Z) - .009; g, F = c.nets(); v = g * c.step + c.lo; q = np.abs(v[:, 0]); t = (np.stack([q, v[:, 1], v[:, 2]], 1) - SH) @ AD; arm = (q > .21) & (v[:, 1] > .02)
    bad = ((v[:, 1] > .632) & (q < .11)) | (v[:, 1] < -.735) | (arm & (t > .560)); F = F[~bad[F].any(1)]; u, i = np.unique(F, return_inverse=True); v = v[u]; F = i.reshape(-1, 4); q, t, arm = q[u], t[u], arm[u]; y = v[:, 1]
    o = obj(v, F); k = obj(*[(lambda g, F: (g * b.step + b.lo, F))(*b.nets())][0]); k.modifiers.new('k', 'COLLISION'); k.collision.thickness_outer = .004; k.collision.cloth_friction = 12
    pin = ((y > .590) & (q < .11)) | (y < -.715) | (np.abs(y - .055) < .020) & ~arm | (arm & (t > .540)) | ((q < .135) & (y > .15) & (y < .54)) | (np.abs(y + .385) < .008) & (y < 0) | (np.abs(y + .505) < .008)
    vg = o.vertex_groups.new(name='pin'); vg.add(np.flatnonzero(pin).tolist(), 1., 'REPLACE'); m = o.modifiers.new('c', 'CLOTH'); s = m.settings; s.quality = 7; s.mass = .22; s.tension_stiffness = 14; s.compression_stiffness = 14; s.shear_stiffness = 5; s.bending_stiffness = .35; s.vertex_group_mass = 'pin'; s.shrink_min = -big; s.air_damping = 2; m.collision_settings.collision_quality = 3; m.collision_settings.distance_min = .003; m.collision_settings.use_self_collision = True; m.collision_settings.self_distance_min = .004
    sc = bpy.context.scene; sc.gravity = (0, -7, 0); n = 26 if FAST else 46; m.point_cache.frame_start, m.point_cache.frame_end = 1, n; t0 = time.time()
    for fr in range(1, n + 1): sc.frame_set(fr)
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); w = np.empty(len(e.vertices) * 3, F4); e.vertices.foreach_get('co', w); w = w.reshape(-1, 3); say('cloth', len(v), 'points moved', f'{np.linalg.norm(w - v, axis=1).mean() * 1000:.1f} mm, {np.linalg.norm(w - v, axis=1).max() * 1000:.0f} at most', f'{time.time() - t0:.0f} s'); drop(o); drop(k); return w, F
def under(v, b, gear):                         # cloth is pressed flat under whatever lies on it
    f = b.field(); at = f(*v.T); G = unit(np.stack([f(*(v + np.eye(3)[i] * .004).T) - f(*(v - np.eye(3)[i] * .004).T) for i in range(3)], 1)); d = np.full(len(v), 9.)
    for g in gear: inn = ((v > g.lo) & (v < g.hi)).all(1); d[inn] = np.minimum(d[inn], g.field()(*v[inn].T))
    k = step(.014, .001, d); return v - G * (np.maximum(at - .008, 0) * k)[:, None]
def finer(v, F): o = obj(v, F); s = o.modifiers.new('s', 'SUBSURF'); s.levels = 1 if not FAST else 0; e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); v = np.empty(len(e.vertices) * 3, F4); e.vertices.foreach_get('co', v); n = np.empty(len(e.vertices) * 3, F4); e.vertices.foreach_get('normal', n); F = np.array([p.vertices[:] for p in e.polygons]); drop(o); return v.reshape(-1, 3), F, n.reshape(-1, 3)

# ---------------------------------------------------------------- what they wear
FRONT = frame((0, 0, 0), (1, 0, 0), (0, 1, 0)); BACK = frame((0, 0, 0), (-1, 0, 0), (0, 1, 0))
def sym(P): return P + [(-x, y) for x, y in P[::-1]]
def shell(l, f, fn, g0, g1, mat, rnd=.003, k=.002, **o): return l.all(lambda x, y, z: both(np.abs(f(x, y, z) - (g0 + g1) / 2) - (g1 - g0) / 2, fn(x, y, z), rnd), mat, k, **o)      # a layer from g0 to g1 above a body, wherever fn is below zero
def pouch(l, M, w, h, d, mat, flap=None, strap=True, mag=None, r=.009):      # M: the middle of its back, w looks out
    if mag: [l.box((x, h + .012, d * .5), (w * .36, .022, d * .30), mag, .002, M=M, rnd=.004) for x in ((-w * .48, w * .48) if w > .045 else (0,))]
    l.box((0, 0, d * .5), (w, h, d * .5), mat, .004, M=M, rnd=min(r, d * .45))
    for s in (-1, 1): l.box((s * w, 0, d * .22), (.0012, h * .95, .0012), mat, .001, M=M, rnd=.0008, op='cut', fine=True)
    if flap: l.box((0, h * .52, d * .54), (w + .0025, h * .50, d * .52), flap, .0012, M=M, rnd=min(r, d * .4)); l.box((0, h * .02, d * 1.04), (.0110, .0100, .0030), 'polymer', .001, M=M, rnd=.002)
    if strap: l.box((0, 0, d * 1.03), (.0085, h * 1.01, .0016), mat, .0008, M=M, rnd=.001, fine=True)
def on(f, x, y, front=1, yaw=0, sink=.004, grow=.0):       # a place on the front (or back) of the body, found from outside
    z = np.linspace(.26, 0, 260) * front; d = f(np.full(260, x), np.full(260, y), z) - grow; i = int(np.argmax(d < 0)); return frame((x, y, z[i] - sink * front), (math.cos(math.radians(yaw)) * front, 0, -math.sin(math.radians(yaw)) * front), (0, 1, 0))
def soft(l, amp=.0012, s=9): g = np.argwhere(np.abs(l.D) < 5 * l.step); t = tuple(g.T); l.D[t] -= (noise(g * l.step + l.lo, s, 1) * amp).astype(F4)       # nothing sewn is quite straight

def boots(b, trim):
    l = Lump((.02, -.95, -.13), (.19, -.68, .20), .0024); x = .105
    l.tube([(x, -.690, -.006), (x, -.76, -.008), (x, -.85, -.010)], [.0560, .0510, .0500], 'boot', .02); l.tube([(x, -.885, -.030), (x + .004, -.888, .040), (x + .006, -.898, .110)], [.042, .040, .036], 'boot', .03); l.ball((x + .005, -.902, .105), (.048, .034, .052), 'boot', .02); l.ball((x, -.892, -.036), (.041, .044, .044), 'boot', .02); l.tube([(x, -.80, .030), (x + .003, -.862, .058)], [.030, .032], 'boot', .03)
    foot = curve([(x, 0, -.040), (x + .002, 0, .020), (x + .010, 0, .060), (x + .008, 0, .118)], 8); R = np.interp(np.linspace(0, 3, len(foot)), range(4), [.038, .034, .043, .045])
    def sole(lo, hi, g):
        def fn(X, Y, Z): Y = Y - 1.4 * np.maximum(Z - .085, 0) ** 2 * 2.6; return both(polydist(X, Y * 0, Z, foot, R) - g, np.abs(Y - (lo + hi) / 2) - (hi - lo) / 2, .0035)
        return fn
    l.all(lambda X, Y, Z: Y + .920, None, .003, 'cut'); l.all(sole(-.926, -.906, .0045), 'rubber', .002); l.all(sole(-.941, -.921, .0060), 'rubber', .001); l.box((x, -.938, .004), (.08, .0085, .012), None, .002, rnd=.002, op='cut')
    for i in range(12): l.box((x, -.942, -.070 + i * .0195), (.08, .0045, .0035), None, .001, rnd=.001, op='cut', fine=True); [l.box((x + s * .052, -.9335, -.070 + i * .0195), (.0075, .0100, .0035), None, .001, rnd=.001, op='cut', fine=True) for s in (-1, 1)]
    F = l.field(); S = lambda fn, a, c, m, **o: shell(l, F0, fn, a, c, m, .0012, .0008, **o); D0 = l.D.copy(); st, lo0 = l.step, l.lo.copy(); F0 = lambda X, Y, Z: sample(D0, np.stack([(np.asarray(v) - lo0[i]) / st for i, v in enumerate(np.broadcast_arrays(X, Y, Z))], -1))
    S(lambda X, Y, Z: np.maximum(np.maximum(.098 - Z - .25 * (Y + .90), -Y - .908), Y + .860), -.001, .0024, 'rubber'); S(lambda X, Y, Z: np.maximum(np.maximum(Z + .046, -Y - .908), Y + .842), -.001, .0022, 'boot2'); S(lambda X, Y, Z: np.maximum(np.maximum(np.abs(X - x) - .0165 , .016 - Z), np.maximum(-.868 - Y, Y + .700)), -.003, -.0012, 'boot2', op='cut', fine=True); S(lambda X, Y, Z: np.abs(Y + .700) - .010, -.001, .0045, 'boot2')
    for s in (-1, 1): S(lambda X, Y, Z: np.maximum(np.maximum(np.abs(np.abs(X - x) - .0215) - .0062, .005 - Z), np.maximum(-.872 - Y, Y + .705)), -.001, .0018, 'boot2', fine=True) if s > 0 else None
    for i in range(8):                         # laces
        y = -.716 - i * .0205; z = [.046, .044, .043, .043, .045, .052, .066, .080][i]; q = lambda X: (X, y, float(np.linspace(.0, .13, 200)[np.argmax(F0(np.full(200, X), np.full(200, y), np.linspace(.13, .0, 200)) < 0)])) if 0 else (X, y, .13 - .13 * np.argmax(F0(np.full(200, X), np.full(200, y), np.linspace(.13, .0, 200)) < 0) / 199 + .0022)
        l.tube([q(x - .021), q(x), q(x + .021)], .0021, 'nylon', .001, 3, fine=True); [l.ball(q(x + s * .0215), .0034, 'steel', .001, fine=True) for s in (-1, 1)]
    if trim: S(lambda X, Y, Z: np.maximum(np.maximum(-.836 - Y, Y + .745), .5 - np.abs(np.arctan2(Z + .008, X - x) - 0) * -1 - 1.15), .001, .0085, trim)
    return l
def knee(b, crew):                             # knee and shin
    l = Lump((.02, -.76, -.02), (.19, -.32, .15), .0022); f = b.field(); F = frame((.105, -.44, 0), (1, 0, 0), (0, 1, 0)); a = crew + '_armor'
    l.plate(f, F, sym([(0, .070), (.040, .062), (.058, .030), (.060, -.020), (.044, -.060), (0, -.070)]), .010, .012, 'rubber', .005); l.plate(f, F, sym([(0, .056), (.030, .050), (.044, .024), (.046, -.014), (.032, -.046), (0, -.054)]), .020, .010, a, .004); l.plate(f, F, sym([(0, .030), (.020, .026), (.026, 0), (.018, -.026), (0, -.032)]), .029, .005, crew + '_accent', .003)
    if crew != 'v': l.plate(f, F, sym([(0, -.082), (.036, -.078), (.046, -.110), (.040, -.215), (.024, -.252), (0, -.258)]), .012, .010, a, .003); l.plate(f, F, sym([(0, -.100), (.016, -.104), (.018, -.200), (0, -.216)]), .021, .005, a, .0025); [l.groove(f, F, [(s * .026, -.095), (s * .030, -.215)], .003, .0195) for s in (-1, 1)]
    return l
def straps(b):                                 # what holds the knee pads and boxes on the legs, elbows' pads
    l = Lump((.01, -.56, -.13), (.24, -.14, .13), .0030); f = b.field(); s = lambda y, h, t=0: shell(l, f, lambda X, Y, Z: np.maximum(np.abs(Y - y - t * (X - .1)) - h, .012 - X), .006, .0135, 'nylon', .0015); s(-.385, .010); s(-.505, .010); return l
def thighbox(b, mat, own):                     # a holster on the right, a bag on the left
    f = b.field(); r = Lump((-.27, -.34, -.12), (-.06, .02, .13), .0024); M = frame((-.186, -.150, .010), (0, 0, 1), (0, 1, 0)); M = At(-.172, -.150, .006) @ Matrix(((0, 0, -1, 0), (0, 1, 0, 0), (1, 0, 0, 0), (0, 0, 0, 1)))
    shell(r, f, lambda X, Y, Z: np.maximum(np.abs(Y + .150) - .090, both(np.abs(Z - .006) - .052, X + .10, .01)), .010, .0165, 'polymer', .004); [shell(r, f, lambda X, Y, Z, y=y: np.maximum(np.abs(Y - y) - .0125, X + .014), .007, .0135, 'nylon', .0015) for y in (-.112, -.205)]
    r.box((0, -.012, .024), (.030, .082, .019), 'polymer', .003, M=M, rnd=.008); r.box((0, .062, .024), (.036, .012, .022), 'polymer', .002, M=M, rnd=.005); r.box((-.012, .098, .024), (.0165, .040, .0125), 'grip', .002, M=M, rot=(0, 0, 14), rnd=.005); r.box((.006, .076, .024), (.030, .010, .0125), 'gunmetal', .002, M=M, rnd=.004); r.box((0, -.03, .044), (.020, .04, .0012), 'polymer', .0006, M=M, rnd=.0008, op='cut')
    l = Lump((.05, -.36, -.12), (.27, -.02, .13), .0024); M = At(.176, -.215, -.004) @ Matrix(((0, 0, 1, 0), (0, 1, 0, 0), (-1, 0, 0, 0), (0, 0, 0, 1))); pouch(l, M, .058, .080, .036, mat, mat, True); shell(l, f, lambda X, Y, Z: np.maximum(np.abs(Y + .250) - .0125, .014 - X), .007, .0135, 'nylon', .0015); soft(l); return r, l
def belt(b, mat):
    l = Lump((-.24, -.07, -.22), (.24, .13, .22), .0026); f = b.field(); shell(l, f, lambda X, Y, Z: np.abs(Y - .055) - .021, .009, .020, 'nylon', .003); shell(l, f, lambda X, Y, Z: np.abs(Y - .055) - .013, .018, .024, mat, .002)
    M = on(f, 0, .055, 1, grow=.022); l.box((0, 0, .004), (.026, .019, .0055), 'polymer', .001, M=M, rnd=.004); l.box((0, 0, .0095), (.012, .024, .003), 'polymer', .001, M=M, rnd=.002)
    for x, w, h, d, y in ((.098, .026, .046, .034, 24), (-.094, .024, .044, .032, -24)): pouch(l, on(f, x, .040, 1, y, grow=.018), w, h, d, mat, mat)
    pouch(l, on(f, .062, .030, -1, -14, grow=.018), .054, .060, .052, mat, mat); pouch(l, on(f, -.074, .034, -1, 16, grow=.018), .040, .054, .044, mat, mat)
    M = At(.166, .020, -.010) @ Matrix(((0, 0, 1, 0), (0, 1, 0, 0), (-1, 0, 0, 0), (0, 0, 0, 1))); l.disc(np.array(M @ Vector((0, -.052, .030))), np.array(M @ Vector((0, .040, .030))), .030, mat, .003, .010); l.disc(np.array(M @ Vector((0, .040, .030))), np.array(M @ Vector((0, .058, .030))), .015, 'polymer', .001, .003); soft(l, .0009); return l
def vest(b, crew, k):
    l = Lump((-.27, .085, -.215), (.27, .63, .24), .0027); f = b.field(); n = crew + '_nylon'; a = crew + '_armor'; mo = crew + '_molle'
    shell(l, f, lambda X, Y, Z: np.maximum(np.abs(Y - .225) - .075, -9), .009, .022, mo, .004)                      # around the ribs
    P = sym([(0, .455), (.050, .462), (.070, .520), (.122, .520), (.130, .430), (.158, .330), (.158, .140), (.120, .118), (0, .112)]); l.plate(f, FRONT, P, .009, .015, mo, .005); l.plate(f, BACK, P, .009, .015, mo, .005)
    shell(l, f, lambda X, Y, Z: both(np.abs(np.abs(X) - .093) - .029, .43 - Y, .01), .008, .023, n, .005); shell(l, f, lambda X, Y, Z: both(np.abs(np.abs(X) - .093) - .017, .50 - Y, .01), .021, .027, n, .003)      # over the shoulders
    Q = sym([(0, .452), (.075, .452), (.118, .400), (.122, .180), (.108, .165), (0, .165)]); g = .023
    if crew == 'v':                            # light: cloth plate bags with a lot sewn on
        l.plate(f, FRONT, Q, g, .014, mo, .007); l.plate(f, BACK, Q, g, .016, mo, .007); soft(l, .0010, 7)
        for i, x in enumerate((-.078, 0, .078)): pouch(l, on(f, x, .208, 1, x * 130, grow=.034), .034, .058, .030, n, None, False, 'polymer', .007); M = on(f, x, .208, 1, x * 130, grow=.034); l.tube([np.array(M @ Vector((-.022, .040, .031))), np.array(M @ Vector((0, .086, .026))), np.array(M @ Vector((.022, .040, .031)))], .0022, 'rubber', .001, 4)
        pouch(l, on(f, .044, .352, 1, 4, grow=.034), .050, .036, .022, n, n, False); l.plate(f, FRONT, [(-.098, .335), (-.028, .335), (-.028, .372), (-.098, .372)], .0355, .0035, n, .001)
        l.plate(f, FRONT, [(-.094, .390), (-.036, .390), (-.036, .418), (-.094, .418)], .0355, .003, a, .001)
    else:                                      # heavy: hard plates outside
        l.plate(f, FRONT, Q, g, .010, n, .004); H = sym([(0, .446), (.070, .446), (.112, .398), (.114, .305), (.098, .286), (0, .280)]); l.plate(f, FRONT, H, g + .006, .015, a, .004); l.plate(f, FRONT, sym([(0, .270), (.096, .276), (.112, .262), (.112, .196), (.090, .172), (0, .166)]), g + .003, .013, a, .004); l.plate(f, BACK, Q, g, .020, a, .005)
        if crew == 'h': l.plate(f, FRONT, sym([(0, .430), (.052, .430), (.080, .392), (.080, .330), (0, .318)]), g + .020, .006, a, .003); l.plate(f, FRONT, [(.030, .345), (.066, .345), (.066, .408), (.030, .408)], g + .0240, .0052, 'h_accent', .0010); [l.groove(f, FRONT, [(s * .094, .400), (s * .094, .300)], .004, g + .017) for s in (-1, 1)]; l.groove(f, FRONT, [(-.10, .232), (.10, .232)], .0035, g + .012)
        else: l.plate(f, FRONT, [(.040, .388), (.092, .388), (.082, .418), (.040, .418)], g + .0190, .0056, 'a_accent', .0010); l.groove(f, FRONT, [(-.112, .366), (-.040, .350), (.040, .350), (.112, .366)], .0035, g + .016); l.groove(f, FRONT, [(-.036, .350), (-.028, .285)], .003, g + .017); l.groove(f, FRONT, [(.036, .350), (.028, .285)], .003, g + .017); l.groove(f, FRONT, [(0, .27), (0, .17)], .003, g + .011)
        for x in ((-.098, .098) if crew == 'h' else (-.104,)): pouch(l, on(f, x, .150, 1, x * 210, grow=.026), .030, .052, .034, n, n)
        for x in (-.034, .034): pouch(l, on(f, x, .148, 1, x * 80, grow=.020), .030, .050, .030, n, None, False, 'polymer', .007)
        for q, y in ((.088, .432), (.100, .300), (.092, .180)):
            for s in (-1, 1): M = on(f, s * q, y, 1, s * q * 200, grow=g + .017); c = np.array(M @ Vector((0, 0, .002))); w = np.array(M.to_3x3() @ Vector((0, 0, 1))); l.disc(c - w * .004, c + w * .003, .0052, 'darksteel', .0008, .0010)
    M = on(f, .126, .372, 1, 34, grow=.024)     # radio on the left
    l.box((0, 0, .016), (.022, .046, .015), 'polymer', .001, M=M, rnd=.005); l.box((-.008, .052, .016), (.006, .010, .006), 'polymer', .001, M=M, rnd=.002); l.tube([np.array(M @ Vector((.010, .046, .016))), np.array(M @ Vector((.010, .110, .013)))], [.0045, .0036], 'rubber', .001); l.box((0, .012, .0315), (.014, .012, .001), 'glass', .0004, M=M, rnd=.0008); l.tube([np.array(M @ Vector((-.004, .050, .016))), (.118, .480, .118), (.098, .545, .075), (.085, .600, .030)], .0036, 'rubber', .001)
    for s in (-1, 1): M = on(f, s * .094, .474, 1, 0, grow=.026); l.box((0, 0, .001), (.021, .012, .0045), 'polymer', .001, M=M, rnd=.003); l.box((0, 0, .004), (.013, .0045, .006), 'polymer', .001, M=M, rnd=.002, op='cut')
    l.tube([(-.098, .500, .120), (-.090, .440, .150), (-.050, .400, .158)], .0050, 'rubber', .001) if crew != 'a' else None; return l
def shoulder(b, crew):                         # on the upper arm; the elbow
    l = Lump((.12, .24, -.12), (.44, .64, .12), .0024); f = b.field(); a = crew + '_armor'; O = np.array((.708, .706, 0)); F = frame(SH + AD * .045, (0, 0, 1), -AD)      # u: forward, v: up the arm, w: out
    F = frame(SH + AD * .045, (0, 0, -1), -AD); big = dict(h=1.14, v=.84, a=1.)[crew]; P = [(x * big, y * big) for x, y in sym([(0, .066), (.034, .062), (.060, .036), (.066, -.030), (.052, -.074), (0, -.084)])]
    if crew == 'v': l.plate(f, F, P, .012, .009, crew + '_nylon', .004); l.plate(f, F, [(x * .74, y * .74) for x, y in P], .019, .006, 'v_accent', .003)
    else: l.plate(f, F, P, .015, .012, crew + '_accent', .004); l.plate(f, F, [(x * .70, y * .66 + .006) for x, y in P], .026, .006, a, .003); l.groove(f, F, [(-.07 * big, -.052 * big), (.07 * big, -.052 * big)], .0035, .0225); l.plate(f, F, sym([(0, -.098), (.044, -.094), (.050, -.116), (.042, -.142), (0, -.148)]), .012, .010, a, .003) if crew == 'h' else None
    shell(l, f, lambda X, Y, Z: np.abs((X - SH[0]) * AD[0] + (Y - SH[1]) * AD[1] - .150) - .0105, .006, .0130, 'nylon', .0015) if crew != 'h' else None; return l
def forearm(b, crew):
    l = Lump((.30, .06, -.10), (.64, .42, .10), .0024); f = b.field(); a = crew + '_armor'; F = frame(EL, (0, 0, -1), -AD); G = frame(EL + AD * .15, (1 * AD[0], AD[1], 0), (0, 0, 1)) if 0 else None; B = frame(EL, (AD[1], -AD[0], 0), -AD)       # out of the elbow: backwards
    E = frame(EL, (-AD[1], AD[0], 0), -AD); l.plate(f, E, sym([(0, .048), (.028, .042), (.040, .012), (.040, -.018), (.026, -.046), (0, -.052)]), .009, .010, 'rubber', .004) ; l.plate(f, E, sym([(0, .034), (.020, .028), (.027, .006), (.026, -.014), (.016, -.032), (0, -.036)]), .017, .007, a, .003)
    l.plate(f, F, sym([(0, -.072), (.024, -.074), (.034, -.092), (.030, -.200), (.018, -.222), (0, -.224)]), .009, .009, a if crew != 'v' else 'v_nylon', .003); l.plate(f, F, sym([(0, -.092), (.014, -.094), (.018, -.108), (.015, -.186), (0, -.196)]), .017, .0045, a, .002)
    for t in (.098, .190): shell(l, f, lambda X, Y, Z, t=t: np.abs((X - EL[0]) * AD[0] + (Y - EL[1]) * AD[1] - t) - .0075, .006, .0115, 'nylon', .0012)
    return l

# ---------------------------------------------------------------- heads. Eyes at y = .772
def frozen(l): D, lo, st = l.D.copy(), l.lo.copy(), l.step; return lambda x, y, z: sample(D, np.stack([(np.asarray(v) - lo[i]) / st for i, v in enumerate(np.broadcast_arrays(x, y, z))], -1))
def neck(l, mat, thick=.010):
    l.tube([(0, .545, -.012), (0, .62, -.004), (0, .70, .006)], [.080, .074, .070], mat, .02)
    for y, z, r, t in ((.612, -.004, .090, 5), (.634, .000, .085, -7), (.656, .003, .080, 6), (.677, .006, .075, -5)): l.ring((0, y, z), r, thick, mat, .008, (90 + t, 0, t * .6), sx=1.06)
def head_v():
    l = Lump((-.150, .53, -.180), (.150, .945, .175), .0021); F = 'v_mask'
    neck(l, 'v_scarf', .012); l.ball((0, .775, -.004), (.080, .108, .100), F, .02); l.ball((0, .708, .036), (.058, .048, .062), F, .025); l.tube([(0, .780, .092), (0, .742, .108)], [.012, .016], F, .012); l.ball((0, .712, .078), (.032, .020, .024), F, .014); [l.tube([(-.07, .690 + i * .012, .05), (0, .676 + i * .014, .100), (.07, .690 + i * .012, .05)], .0022, None, .004, op='cut', fine=True) for i in range(3)]
    f = frozen(l); q = lambda s: (s * .078, .790, .040)
    # goggles
    G = sym([(0, .757), (.018, .752), (.052, .743), (.080, .757), (.084, .782), (.076, .806), (0, .811)]); W = sym([(0, .764), (.020, .759), (.050, .751), (.071, .762), (.074, .781), (.067, .798), (0, .803)]); l.plate(f, FRONT, G, .002, .024, 'rubber', .005, near=.02); l.plate(f, FRONT, W, .022, .010, None, .002, op='cut', near=.02); l.plate(f, FRONT, W, .016, .009, 'glass', .003, near=.02); shell(l, f, lambda X, Y, Z: np.maximum(np.abs(Y - .782) - .011, Z - .070), .002, .0055, 'nylon', .001)
    # the helmet
    H = Lump(l.lo, l.hi, .0021); H.ball((0, .792, -.012), (.1160, .1180, .1370), 'v_armor', .01); edge = lambda Z: np.interp(Z, [-.16, -.075, -.040, .030, .058, .20], [.722, .730, .800, .806, .817, .822]); h0 = frozen(H)
    H.all(lambda X, Y, Z: Y - edge(Z), None, .003, 'cut') if 0 else H.all(lambda X, Y, Z: Y - edge(Z) if 0 else (Y - edge(Z)), None, .003, 'cut') ; H.all(lambda X, Y, Z: np.maximum(h0(X, Y, Z) + .012, Y - .90), 'blackhole', .003, 'cut')
    S = lambda fn, a, c, m, r=.002, **o: shell(H, h0, fn, a, c, m, r, .001, **o); S(lambda X, Y, Z: np.abs(Y - edge(Z) - .0025) - .0045, -.010, .0028, 'rubber')
    S(lambda X, Y, Z: np.maximum(np.abs(X) - .031, np.maximum(.846 - Y, .02 - Z)), 0, .0025, 'v_nylon', .001); S(lambda X, Y, Z: np.maximum(np.abs(np.abs(X) - .066) - .019, np.maximum(.868 - Y, np.abs(Z + .02) - .055)), 0, .0025, 'v_nylon', .001); S(lambda X, Y, Z: np.maximum(np.abs(X) - .034, np.maximum(np.abs(Y - .815) - .035, Z + .05)), 0, .0025, 'v_nylon', .001)
    H.box((0, .858, .128), (.019, .023, .0085), 'polymer', .001, (-14, 0, 0), .004); H.box((0, .858, .137), (.010, .013, .006), None, .001, (-14, 0, 0), .002, op='cut')
    for s in (-1, 1): H.box((s * .1145, .826, -.012), (.0065, .0105, .064), 'polymer', .001, (0, 0, s * 9), .003); [H.box((s * .1215, .827, -.058 + i * .0165), (.0030, .0045, .0050), None, .0006, (0, 0, s * 9), .001, op='cut') for i in range(6)]
    H.box((0, .770, -.148), (.036, .020, .0100), 'polymer', .001, (8, 0, 0), .004); H.box((0, .770, -.158), (.020, .010, .002), 'v_nylon', .001, (8, 0, 0), .001)
    # ears, a microphone, the strap under the chin
    e = Lump(l.lo, l.hi, .0021)
    for s in (-1, 1): e.disc((s * .070, .762, -.006), (s * .098, .762, -.006), .037, 'rubber', .002, .008); e.disc((s * .092, .762, -.006), (s * .110, .760, -.006), .031, 'v_armor' if 0 else 'polymer', .001, .006, r2=.027); e.disc((s * .106, .760, -.006), (s * .1125, .760, -.006), .013, 'polymer2', .001, .002); e.box((s * .102, .806, -.006), (.004, .018, .008), 'polymer', .001, rnd=.002); e.tube([(s * .088, .800, .030), (s * .078, .730, .040), (s * .040, .672, .070), (0, .664, .078)], .0052, 'nylon', .001); e.tube([(s * .092, .800, -.045), (s * .080, .735, -.010), (s * .070, .715, .046)], .0046, 'nylon', .001)
    e.tube([(.104, .750, .010), (.092, .716, .062), (.052, .706, .098), (.030, .708, .106)], .0030, 'rubber', .001); e.ball((.024, .709, .108), (.011, .0065, .0065), 'rubber', .001); return [(l, 1100), (H, 900), (e, 620)]
def head_h():                                  # a closed steel face
    l = Lump((-.160, .53, -.190), (.160, .960, .190), .0022); neck(l, 'h_scarf'); l.ball((0, .77, -.004), (.084, .105, .102), 'rubber', .02); l.ball((0, .700, .030), (.066, .046, .066), 'rubber', .02); H = Lump(l.lo, l.hi, .0022); A = 'h_armor'
    H.ball((0, .800, -.010), (.128, .126, .146), A, .01); H.box((0, .795, -.012), (.112, .100, .128), A, .030, rnd=.055); h0 = frozen(H); edge = lambda Z: np.interp(Z, [-.17, -.09, -.055, .045, .070, .2], [.700, .704, .735, .742, .806, .812])
    H.all(lambda X, Y, Z: Y - edge(Z), None, .004, 'cut'); H.all(lambda X, Y, Z: np.maximum(h0(X, Y, Z) + .013, Y - .90), 'blackhole', .003, 'cut'); S = lambda fn, a, c, m, r=.0025, **o: shell(H, h0, fn, a, c, m, r, .001, **o)
    S(lambda X, Y, Z: np.maximum(np.abs(Y - .826) - .017, .055 - Z), -.002, .0110, A, .004); S(lambda X, Y, Z: np.maximum(np.abs(X) - .026, .845 - Y), 0, .0080, 'h_accent', .003); S(lambda X, Y, Z: np.maximum(np.abs(np.abs(X) - .034) - .0016, .845 - Y), -.0025, .02, None, .0005, op='cut'); S(lambda X, Y, Z: np.maximum(np.abs(Y - .735) - .022, Z + .062), 0, .0070, A, .003)
    [H.box((s * .098, .868, -.02 - i * .022), (.02, .0030, .0065), 'blackhole', .001, (0, 0, s * -40), .001, op='cut') for s in (-1, 1) for i in range(3)]
    g = Lump(l.lo, l.hi, .0022)                # the face plate: two halves meeting in a keel, narrow glass, breathing cans
    keel = lambda X, Y: .148 - .52 * np.abs(X) - 1.35 * np.maximum(np.abs(X) - .055, 0) - .55 * np.maximum(.742 - Y, 0) + .10 * (Y - .80)
    g.all(lambda X, Y, Z: both(np.abs(Z - keel(X, Y) + .008) - .0085, np.maximum(outline(X, Y, sym([(0, .812), (.080, .812), (.100, .790), (.098, .735), (.070, .690), (.040, .668), (0, .664)])), -Z), .003), A, .002); g.box((0, .700, .070), (.052, .034, .040), 'rubber', .006, rnd=.02)
    W = sym([(0, .781), (.014, .778), (.074, .783), (.076, .798), (0, .796)]); g.all(lambda X, Y, Z: np.maximum(outline(X, Y, W), .0 - Z), 'blackhole', .001, 'cut'); g.all(lambda X, Y, Z: both(np.abs(Z - keel(X, Y) + .013) - .003, np.maximum(outline(X, Y, W) - .003, -Z), .001), 'amber', .001)
    for i in range(4): g.box((0, .690 + i * .0115, .142 - i * -.001), (.013, .0022, .030), 'blackhole', .0008, rnd=.001, op='cut')
    for s in (-1, 1):
        w = unit(np.array((s * .62, -.30, .72))); c = np.array((s * .058, .708, .088)); g.disc(c - w * .012, c + w * .016, .027, 'polymer', .002, .003); g.disc(c + w * .014, c + w * .042, .0300, 'polymer2', .001, .004); g.disc(c + w * .038, c + w * .048, .0225, 'blackhole', .0006, .002, op='cut'); g.disc(c + w * .030, c + w * .0405, .0090, 'steel', .0006, .002); g.disc((s * .108, .772, -.010), (s * .128, .772, -.010), .034, 'polymer', .002, .005); g.disc((s * .124, .772, -.010), (s * .134, .772, -.010), .020, 'h_armor', .001, .003); g.tube([(s * .100, .790, .045), (s * .112, .775, .010)], .0075, 'polymer', .002)
    c = Lump((-.19, .50, -.17), (.19, .70, .17), .0026)      # a high collar around it
    c.all(lambda X, Y, Z: both(np.abs(np.hypot(X / 1.22, Z + .012) - .110 - .16 * (Y - .60) - .010 * np.cos(np.arctan2(Z, X) * 2)) - .0065, np.abs(Y - .600 + .10 * Z) - .040, .003), A, .002); c.box((0, .62, .14), (.034, .09, .06), None, .008, rnd=.01, op='cut'); return [(l, 420), (H, 900), (g, 1000), (c, 420)]
def head_a():                                  # sealed, one big visor
    l = Lump((-.150, .53, -.185), (.150, .960, .175), .0021); neck(l, 'a_scarf', .011); H = Lump(l.lo, l.hi, .0021); A = 'a_armor'
    H.ball((0, .795, -.014), (.1170, .1230, .1420), A, .01); H.ball((0, .735, .010), (.098, .078, .112), A, .035); H.box((0, .700, .075), (.036, .024, .040), A, .025, rnd=.018); H.all(lambda X, Y, Z: Y - .668 - .15 * np.maximum(-Z, 0), None, .006, 'cut'); h0 = frozen(H); S = lambda fn, a, c, m, r=.002, **o: shell(H, h0, fn, a, c, m, r, .001, **o)
    V = sym([(0, .842), (.062, .840), (.110, .822), (.122, .795), (.104, .752), (.060, .726), (.024, .716), (0, .715)]); vis = lambda X, Y, Z, g=0: np.maximum(outline(X, Y, V) + g, .012 - Z); S(lambda X, Y, Z: vis(X, Y, Z, -.006), 0, .0050, 'polymer', .002); S(lambda X, Y, Z: vis(X, Y, Z), .0015, .02, None, .001, op='cut'); S(lambda X, Y, Z: vis(X, Y, Z, .0012), -.01, .0036, 'glass', .002)
    S(lambda X, Y, Z: np.maximum(np.abs(X) - .022, np.maximum(.855 - Y, -.13 - Z)), 0, .0060, 'a_accent', .003); S(lambda X, Y, Z: np.maximum(np.abs(np.abs(X) - .058 - .1 * Z) - .0014, np.maximum(.845 - Y, Z - .055)), -.0025, .02, None, .0005, op='cut'); S(lambda X, Y, Z: np.maximum(np.abs(Y - .760) - .0014, Z + .02), -.0025, .02, None, .0005, op='cut'); S(lambda X, Y, Z: np.maximum(np.abs(X) - .040, np.maximum(np.abs(Y - .725) - .030, Z + .05)), 0, .0090, 'polymer2', .003); [H.box((0, .705 + i * .012, -.150), (.028, .0022, .02), 'blackhole', .0008, rnd=.001, op='cut') for i in range(4)]
    [H.box((s * .020, .700, .112), (.010, .0100, .012), 'blackhole', .001, (0, 0, s * 12), .003, op='cut') for s in (-1, 1)]; [H.box((s * .020, .696 + i * .008, .106), (.010, .0014, .004), 'polymer2', .0006, (0, 0, s * 12), .0008) for s in (-1, 1) for i in range(3)]
    for s in (-1, 1): H.disc((s * .098, .778, -.022), (s * .124, .776, -.022), .036, 'polymer', .002, .005, r2=.032); H.disc((s * .120, .776, -.022), (s * .1275, .776, -.022), .024, A, .001, .003); H.box((s * .110, .800, -.075), (.010, .012, .030), 'polymer', .002, (0, s * -14, 0), .004)
    H.tube([(.116, .806, -.070), (.120, .880, -.090), (.120, .935, -.100)], [.0050, .0036, .0028], 'rubber', .001); return [(l, 460), (H, 1900)]

def camo(cols, s=3.4, one=(1, 1.8, 1)):
    C = [lin(hexc(c)) for c in cols]
    def fn(p):
        q = p + .035 * np.stack([noise(p, 5, i) for i in range(3)], 1); a, b, c = noise(q, s, 0, one), noise(q + 3, s * 1.5, 1, one), noise(q + 7, s * 2.6, 2, one); r = np.tile(C[0], (len(p), 1)); e = lambda x, t: step(t - .07, t + .07, x)[:, None]; r = mix(r, C[1], e(a, .25)); r = mix(r, C[2], e(b, .75)); r = mix(r, C[3], e(-a + .4 * c, 1.15)); r = mix(r, C[4], e(c, 1.45)); return r
    return fn
CAMO.update(v=camo(['#565b3c', '#3f4a2c', '#4a3d2a', '#7a7655', '#23261b']), h=camo(['#8f7b57', '#7a6543', '#5d4a31', '#a5946d', '#43372a'], 2.8), a=camo(['#4b545e', '#3a434e', '#2b323b', '#6b747c', '#20252c'], 3.0))
for c, ny, ar, ac, sc, ma in (('v', '#474a35', '#525a3d', '#446a30', '#5a5a3e', '#3a3c30'), ('h', '#5e4c32', '#45413b', '#a5701f', '#6b5a3c', '#3a332a'), ('a', '#33383f', '#4a525c', '#3f69a8', '#30353c', '#2a2e34')):      # the threads of the cloth are too fine for this, the game adds them
    mat(c + '_cloth', '#808080', .93, 0, camo=c, vary=.05); mat(c + '_nylon', ny, .90, 0, bump=.0002, bscale=90); mat(c + '_molle', ny, .90, 0, height=molle); mat(c + '_armor', ar, .54, 0, wear=.62, bump=.00010, bscale=60); mat(c + '_accent', ac, .52, 0, wear=.62, bump=.00010, bscale=60); mat(c + '_scarf', sc, .97, 0, bump=.0006, bscale=70); mat(c + '_mask', ma, .95, 0, bump=.0003, bscale=80)
mat('boot', '#2c2620', .66, 0, bump=.0003, bscale=80); mat('boot2', '#221e1a', .72, 0, bump=.0003, bscale=80)

def make(name):
    crew = name[-1]; k = dict(h=1.07, v=1., a=.98)[crew]; b = body(k); say('body'); a = Asset('soldier_' + crew, 2, ao=.10, dust=(-.96, -.62)); M = 'M_SOLDIER' + str('hva'.index(crew)); side = [I4, MIRROR]; bo = boots(b, None); kn = knee(b, crew); st = straps(b); hr, bl = thighbox(b, crew + '_nylon', crew + '_armor'); be = belt(b, crew + '_nylon'); ve = vest(b, crew, k); sh = shoulder(b, crew); fo = forearm(b, crew); say('gear')
    def flipped(l): q = Lump.__new__(Lump); q.step = l.step; q.D = l.D[::-1]; q.lo = np.array((-(l.lo[0] + l.step * (l.D.shape[0] - 1)), l.lo[1], l.lo[2])); q.hi = q.lo + l.step * (np.array(l.D.shape) - 1); return q
    v, F = dressed(b, dict(h=.10, v=.12, a=.075)[crew]); one = [kn, st, sh, fo]; v = under(v, b, [hr, bl, be, ve] + one + [flipped(l) for l in one]); v, F, N = finer(v, F); T = len(F); a.part('cloth', M, layer=0, bone=bones, ext=.012, ang=180).skin(v, F, N, np.full(T, MID[crew + '_cloth']), np.zeros(len(v)), 3000)
    a.part('boots', M, layer=0, bone=bones, place=side, ext=.005, ang=60).sculpt(bo, 900); a.part('knees', M, layer=0, bone=rigid(8, 11), place=side, ext=.005, ang=60).sculpt(kn, 340 if crew == 'v' else 500); a.part('straps', M, layer=0, bone=bones, place=side, ext=.004, ang=60).sculpt(st, 220)
    a.part('holster', M, layer=0, bone=rigid(10), ext=.005, ang=60).sculpt(hr, 420); a.part('bag', M, layer=0, bone=rigid(7), ext=.005, ang=60).sculpt(bl, 260); a.part('belt', M, layer=1, bone=rigid(0), ext=.005, ang=60).sculpt(be, 900); a.part('vest', M, layer=1, bone=rigid(1), ext=.006, ang=60).sculpt(ve, 2300)
    a.part('shoulders', M, layer=1, bone=rigid(3, 5), place=side, ext=.005, ang=60).sculpt(sh, 480); a.part('forearms', M, layer=1, bone=rigid(4, 6), place=side, ext=.005, ang=60).sculpt(fo, 480)
    for i, (l, n) in enumerate(dict(h=head_h, v=head_v, a=head_a)[crew]()): a.part(f'head{i}', M, layer=1, bone=rigid(2) if not (crew == 'h' and i == 3) else rigid(1), ext=.005, dens=1.35, ang=60).sculpt(l, n)
    a.finish(); preview(a, [((.45, .12, 1), (0, 0, 0), 1.98), ((-.9, .1, -.75), (0, 0, 0), 1.98), ((.5, .1, 1), (0, .62, 0), .72), ((-.7, .1, .8), (0, .28, 0), .75), ((1, .0, .35), (.1, -.55, 0), .85), ((-.3, .2, -1), (0, .35, 0), .9)], tint=(1, 1, 1), name=name)
