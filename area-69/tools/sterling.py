# Chip Sterling, the host. goochie picked "a mix between 1 and 2" of the eight ideas in chips.py: the painted showman dummy
# (teal tux, rosy cheeks, blue eyes, loud smile, jaw slots) and the silver fox (long tanned face, lines, silver temples, wide collar and tie).
#   blender -b -P tools/sterling.py -- [draft] [idle idle2 blink talk love mad] [sparks cheek reset error] [big] [check]      -> obj/raw/sterling_<name>.png, then tools/sterling_sheet.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
if 'check' in sys.argv: import check                     # has to come first, it listens in on the clay
from chips import *
from hands import paw
GLITCH = ('sparks', 'cheek', 'reset', 'error')
# a showman never stands still. goochie: "his mic hand is in the same exact position in every frame though, a showman would move around more"
# mic: where the fist is, where the microphone points, where the fingers point, the elbow. free: pose, wrist, elbow, where the fingers point, where the palm looks. head: turn, nod, tilt on top of the mood
OUTW = (-.25, .10, 1)
ACT = dict(
    idle=dict(mic=((.54, .74, .92), (-.42, .90, 0), (-.84, -.20, .50), (1.10, .16, .22)), free=('open', (.89, .70, .52), (1.04, .20, .24), (.16, .97, .12), OUTW), head=(0, 0, 0)),
    idle2=dict(mic=((.70, .34, .82), (.12, .95, .28), (-.70, 0, .70), (1.10, .02, .12)), free=('rest', (.92, .46, .56), (1.06, .06, .20), (.36, .90, .22), OUTW), head=(7, 0, 2)),
    blink=dict(mic=((.86, .92, .72), (.20, .96, .14), (-.60, .10, .75), (1.12, .34, .12)), free=('open', (.93, .88, .52), (1.10, .36, .26), (.10, .98, .12), OUTW), head=(0, -5, 0)),
    talk=dict(mic=((.62, .74, .80), (-.12, .87, .46), (-.70, 0, .70), (1.10, .20, .16)), free=('point', (.90, .94, .52), (1.10, .40, .26), (.06, .98, .10), OUTW), head=(-7, 0, -3)),
    love=dict(mic=((.78, .90, .82), (-.82, .57, .08), (-.55, -.10, .80), (1.14, .46, .20)), free=('ok', (.82, .66, .56), (1.02, .18, .24), (.10, .97, .12), OUTW), head=(6, 0, 3)),
    mad=dict(mic=((.68, .32, .84), (.50, .84, .18), (-.70, .1, .70), (1.12, .06, .14)), free=('claw', (.90, .54, .62), (1.06, .10, .24), (.16, .95, .16), OUTW), head=(-6, 5, 0)),
    sparks=dict(mic=((.88, 1.48, .50), (.10, .96, .12), (-.40, .30, .85), (1.10, .84, .12)), free=('claw', (.96, 1.08, .44), (1.12, .52, .24), (.18, .96, .12), OUTW), head=(0, 0, 0)),
    cheek=dict(mic=((.52, .50, 1.04), (-.95, .24, .04), (-.42, .16, .90), (1.14, .10, .36)), free=('limp', (.92, .44, .56), (1.06, .04, .20), (.22, .94, .20), OUTW), head=(0, 0, 0)),
    reset=dict(mic=((.74, .50, .94), (-.90, -.20, .28), (-.42, .10, .90), (1.16, .12, .34)), free=('limp', (1.00, .67, .56), (1.09, .67, .10), (-.04, -.98, .16), (.1, .1, -1)), head=(0, 0, 0)),
    error=dict(mic=((.76, .86, .84), (0, 1, 0), (-.40, 0, .90), (1.02, .24, .16)), free=('flat', (.90, .72, .50), (1.02, .18, .24), (.04, .99, .06), OUTW), head=(0, 0, 0)))

def ortho(v, *n):
    v = np.array(v, float)
    for q in n: v = v - q * (v @ q)
    return v / np.linalg.norm(v)
def grip(a): T = ortho(a[1]); U = ortho(a[2], T); return np.array(a[0], float), T, U, np.cross(U, T), a[3]      # the microphone lies across the palm, its head on the thumb's side
def micro(GRAB, MIC_T):
    at = lambda t: GRAB + MIC_T * t
    Zt([at(-.27), at(.20)], [.036, .042], '#26242c', .004, 1, skin=0, wet=.55); Zr(at(.20), .040, .010, BRASS, .003, aim(MIC_T), **metal); Zr(at(-.27), .034, .010, BRASS, .003, aim(MIC_T), **metal)
    Zt([at(.20), at(.60)], [.020, .018], '#c8ccd2', .004, 1, skin=0, wet=.95); Zr(at(.60), .032, .010, BRASS, .003, aim(MIC_T), **metal); Zt([at(.625), at(.69)], [.044, .040], '#2a2a30', .004, 1, skin=0, wet=.5)
def aim(v):                                             # the turn that makes a ring's axis point along v (ZE: first around x, then around y)
    v = v / np.linalg.norm(v); return (math.degrees(-math.asin(v[1])), math.degrees(math.atan2(v[0], v[2])), 0)

def pipe(p, u, R, t, h, col, k=.004, **o):              # a short open tube around the axis u: the end of a sleeve, a cuff
    w = ortho((0, 0, 1), u); v = np.cross(u, w); M = Matrix.Identity(4)
    for i in range(3): M[i][0], M[i][1], M[i][2] = v[i], u[i], w[i]
    e = min(t, .012)
    def fn(x, y, z): a, b = np.abs(np.hypot(x, z) - R) - t + e, np.abs(y) - h + e; return np.hypot(np.maximum(a, 0), np.maximum(b, 0)) + np.minimum(np.maximum(a, b), 0) - e
    Zap(fn, (-R - t, -h, -R - t), (R + t, h, R + t), col, k, M=At(*p) @ M, **o)
def sleeve(s, P, suit, hc, cuff, d, face, pose, hs=1.08, grab=None):          # jacket sleeve, a shirt cuff that looks out of it, and the wrist that comes out of the cuff, each its own piece
    d = ortho((s * d[0], d[1], d[2]) if grab is None else d); f = ortho((s * face[0], face[1], face[2]) if grab is None else face, d); t = -s * np.cross(d, f)
    P = [None if p is None else np.array((s * p[0], p[1], p[2])) for p in P]
    if grab is not None: P[-1] = np.array(grab) - (t * 0 + d * (.2 + .07) + f * .11) * hs
    w = P[-1]; c = ortho(d + .95 * ortho(w - P[-2])); Q = [*P[:-1], w - c * .34, w - c * .20]; W.tag = (0, 'arm', 0); Zt(Q, [.20, .175, .135, .128], suit, .05, skin=.4); pipe(w - c * .115, c, .122, .024, .055, suit, .012, skin=.3); Zt([w - c * .14, w - c * .02, w + d * .03], [.080, .082, .088], hc, .02, 4, skin=.4); W.tag = None
    paw(w + d * .07 * hs, d, f, hc, s, hs, pose, grab=grab, skin=.4)
    W.hands[-1]['arm'] = (curve([*P[:-1], w - c * .2, w], 6), np.full(len(curve([*P[:-1], w - c * .2, w], 6)), .13))
    W.tag = (0, 'arm', 0); pipe(w - c * .045, c, .112, .016, .060, cuff, .004, skin=.15); W.tag = None

def crisp(p, r, lid, m, side):                          # Zeye with hard edges: a rim, the iris and the pupil are three pieces of clay
    if m.up < -.9: return Zeye(p, r, '#4a8cb8', lid, m, side, fat=1.17, skin=.2)
    p = np.array(p, float); Zb(p, r, '#f4efe0', .006, wet=1, skin=0); c = p + np.array((m.lx, m.ly, math.sqrt(max(.1, 1 - m.lx ** 2 - m.ly ** 2)))) * r; W.eye = True
    for a, h in ((.62, '#1d4666'), (.53, '#4a94c6'), (.28, '#040304')): Zb(c, (r * a, r * a, r * .7), h, .009, op='paint', wet=1, skin=0)
    W.eye = False; lidcap(p, r * 1.17, m.up, -side * m.slant, lid, 1, .006, skin=.2); lidcap(p, r * 1.17, m.low, side * m.slant * .3, lid, -1, .006, skin=.2)

def grin(c, g, lower):                                  # one closed ring of clay rolled round and laid on the face, a clean hole inside it and the teeth behind it
    H = .056 + 1.9 * g; e = -.172 + c * .80; up = [(-.180, e), (-.098, -.186 + c * .20), (0, -.194), (.098, -.186 + c * .20), (.180, e)]; low = [(x, y0 - H * h) for x, y0, h in ((.158, e - .012, .42), (.090, -.188 + c * .12, .88), (0, -.194, 1.), (-.090, -.188 + c * .12, .88), (-.158, e - .012, .42))]
    R = [*up, *low]; ring = curve([*R[-2:], *R, *R[:3]], 8)[16:16 + 8 * len(R)]                  # round and round, no start and no end
    A = np.array([(x, y, land((x, y, 0), (0, 0, 1), .75)[2]) for x, y in ring]); f = lambda x, y: np.stack([np.ones_like(x), x * x, y, y * y, x * x * y], -1); w = np.linalg.lstsq(f(A[:, 0], A[:, 1]), A[:, 2], rcond=None)[0]; z = lambda x, y: float(f(np.array(float(x)), np.array(float(y))) @ w)
    Zp([(x, y) for x, y in ring], .17, NOIR, (0, 0, z(0, -.2) - .02), k=.004, rnd=.004, op='cut', skin=0)
    top = [(x * .93, y - .026, z(x, y) - .026) for x, y in up]; band(top, [.024, .038, .042, .038, .024], 9, w=.86)
    if lower: b = [(x, np.interp(abs(x), (0, .090, .158), (low[2][1], low[1][1], low[0][1])) + .016, z(x, low[2][1] + .02) - .040) for x in np.linspace(-.13, .13, 7)]; band(b, [.012, .022, .025, .026, .025, .022, .012], 8, '#f2ead4', w=.86)
    P = [(x, y, z(x, y) + .004) for x, y in ring]
    return lambda: Zt([*P, P[0]], .0245, '#9e4a3c', .006, 1, skin=.08, wet=.35)

def sterling(m, B=''):
    sk, sk1, sk2, suit, lap, cream, hair, hair1, silver, silver1 = '#c48454', '#d59565', '#9a5c3a', '#2f7f86', '#5e2038', '#ece0c6', '#54321f', '#7e5232', '#c9ccd0', '#9097a0'
    A = ACT[B or m.name]; pose, wrist, elbow, d, face = A['free']; GRAB, MIC_T, GRIP_U, GRIP_F, elbow1 = grip(A['mic'])
    sleeve(-1, [(.80, .56, .0), elbow, wrist], suit, sk, cream, d, face, pose)
    sleeve(1, [(.80, .56, .0), elbow1, None], suit, sk, cream, GRIP_U, GRIP_F, 'grip', grab=GRAB)
    torso(suit, .74, .60, .28, (.83, .82, .46))
    # a smooth dress shirt: one plain front, a button strip down the middle and one pressed fold on each side
    Zb((0, .42, .34), (.27, .56, .17), cream, .008, skin=.15); front = lambda x, y: np.array(land((x, y, 0), (0, 0, 1), .60))
    F = [[front(s * .125, y) for y in np.linspace(.74, -.12, 8)] for s in (-1, 1)]; Zt([front(0, y) - (0, 0, .034) for y in np.linspace(.80, -.14, 9)], .052, cream, .004, 3, skin=.1); [Zt(p, .007, None, .004, 3, op='cut', skin=0) for p in F]
    for y in (.56, .34, .12): p = front(0, y); Zb(p, (.030, .030, .018), '#1c1418', .003, skin=0, wet=.85); Zr(p + (0, 0, .004), .030, .007, BRASS, .003, **metal)
    lapels(lap, PEAK)
    for s in (-1, 1): Zp([(s * .01, .02), (s * .20, .12), (s * .31, -.14), (s * .10, -.13)], .026, '#f2e8d0', (0, .895, .535), (-14, s * 10, 0), k=.004, rnd=.010, skin=.1)
    bow('#7c2a48', '#96385a', .79, .60, .92); bellows(6, r=.145)
    jaw = -.025 - .085 * m.open - dict(sparks=.035, cheek=.035, reset=.08).get(B, 0)
    def head():
        Zb((0, .15, -.045), (.395, .495, .435), sk, .08, skin=.35); Zb((0, -.12, .065), (.322, .35, .338), sk, .09, skin=.35)
        Zb((0, -.33 + jaw, .16), (.232, .20, .235), sk, .06, skin=.3); Zb((0, -.465 + jaw, .275), (.125, .10, .11), sk, .07, skin=.3); Zb((0, -.465 + jaw, .39), (.012, .04, .03), None, .02, op='cut')
        slots([(x * .95, y - .04, w) for x, y, w in (SLOT[:3] if B == 'reset' else SLOT)], jaw)
        for s in (-1, 1):
            Zb((s * .41, .07, -.02), (.06, .135, .09), sk1, .03, (0, 0, -s * 8), skin=.3); Zb((s * .447, .07, .03), (.03, .072, .05), sk2, .02, op='cut', skin=0)
            Zb((s * .225, -.015, .295), (.115, .080, .09), sk, .06, skin=.3); Zb((s * .236, -.010, .366), (.086, .060, .036), '#cf6446', .006, (0, s * 26, 0), skin=.2)
            Zt([land((s * x, y, 0), (0, 0, 1)) for x, y in ((.088, -.01), (.165, -.075), (.212, -.14))], .008, sk2, .022, 4, op='cut', skin=.2)
            [Zt([land((s * .300, .14 + dy * .3, 0), (s * .5, 0, 1)), land((s * .350, .14 + dy, 0), (s * .7, 0, 1))], .007, sk2, .008, 2, op='cut', skin=0) for dy in (-.05, 0, .05)]
        Zt([land((x, .395 + .008 * math.sin(x * 20), 0), (0, 0, 1)) for x in np.linspace(-.15, .15, 7)], .008, sk2, .014, 3, op='cut', skin=0)
        # the smile that never quite switches off
        c = .062 + .012 * m.love - .085 * m.mad; g = .034 + .058 * m.open + dict(sparks=.012, cheek=.012, reset=.02, error=.012).get(B, 0)
        lips = grin(c, g, m.open > .2 or bool(B))
        Zt([(0, .21, .35), (0, .09, .455), (0, -.005, .51)], [.042, .052, .060], sk, .035, skin=.3); [Zb((s * .052, -.013, .46), (.038, .034, .04), sk, .02, skin=.3) for s in (-1, 1)]
        for s in (-1, 1):
            q = Mood(m.name); q.lx, q.ly = m.lx, m.ly; q.up = max(m.up, .30) if m.up > -.9 else m.up; o = {}
            if B in ('sparks', 'cheek'): q.up, q.low, q.lx, q.ly = (.72, .06)[(s > 0) == (B == 'sparks')], -.82, (-.36, .38)[s > 0], (.30, -.24)[s > 0]
            if B == 'reset': q.up, q.low, q.lx, q.ly = (-.10, .30)[s > 0], -.55, 0, -.42
            if B == 'error': q.up, q.low, q.lx, q.ly, q.slant = .66, -.72, 0, 0, 0
            crisp((s * .172, .145, .322), .110, sk2, q, s)
            if B == 'error': W.eye = True; Zb((s * .172, .145, .432), (.066, .066, .07), '#ff3a22', .012, op='paint', skin=0, wet=2.0); Zb((s * .172, .145, .432), (.026, .026, .08), '#fff0c0', .012, op='paint', skin=0, wet=2.6); W.eye = False
            h = .292 + .07 * (B in ('sparks', 'cheek') and s < 0) + .03 * m.love + .05 * (B == 'error'); e = .06 * m.mad; Zt([(s * .068, h + .025 - e, .412), (s * .185, h + .063, .40), (s * .30, h - .005 + e, .29)], [.030, .038, .016], hair, .012, 4, skin=.4)
        # brown wave on top, silver at the temples, and one silver lock he calls distinguished
        for i in range(15):
            a = (i - 7) / 7; x = a * .345; h = silver if i in (0, 14, 9) else silver1 if i in (1, 13) else hair1 if i in (4, 11) else hair
            tuft([(x * .92 + .03, .405 - .05 * a * a, .335 - .16 * a * a), (x * .98 + .065, .60 - .09 * a * a, .30 - .16 * a * a), (x + .045, .68 - .12 * a * a, .02), (x * .9, .47, -.34)], [.043, .074, .082, .08], h, .005)
        for s in (-1, 1): tuft([(s * .385, .37, .13), (s * .415, .21, .08), (s * .395, .06, .12)], [.075, .056, .024], silver, .008); tuft([(s * .40, .33, .02), (s * .43, .22, .0)], [.07, .05], silver1, .008)
        if B == 'sparks':                               # a panel of the forehead has come open
            Zx((.25, .33, .33), (.085, .06, .10), NOIR, .008, (0, 34, 0), rnd=.01, op='cut', skin=0); Zp([(-.085, -.06), (.085, -.06), (.085, .06), (-.085, .06)], .013, sk1, (.40, .42, .38), (0, 78, 6), k=.004, rnd=.006, skin=.2)
            for i, h in enumerate(('#c83232', '#e0b030', '#3a7ac0', '#4aa050')): Zt([(.20 + i * .028, .33, .26), (.235 + i * .036, .37 + .03 * (i % 2), .44), (.28 + i * .04, .25 + .04 * i, .47 + .02 * i)], .013, h, .003, 5, skin=0, wet=.5)
        if B == 'cheek':                                # the cheek hangs open like a little door
            Zb((-.258, -.028, .33), (.100, .088, .12), NOIR, .008, op='cut', skin=0); Zb((-.245, -.028, .27), (.095, .085, .08), BRASS1, .006, **metal)
            for x, y, R in ((-.272, -.005, .040), (-.214, -.062, .029)): p = np.array(land((x, y, 0), (0, 0, 1))) + (0, 0, .008); Zr(p, R, .014, '#d8a840', .003, **metal); Zb(p, .018, STEEL, .003, **metal); [Zb(p + (math.cos(j * .785) * (R + .016), math.sin(j * .785) * (R + .016), 0), .012, '#d8a840', .003, **metal) for j in range(8)]
            Zp([(-.10, -.09), (.0, -.105), (.0, .095), (-.09, .08)], .016, sk1, (-.345, -.05, .33), (0, 42, 4), k=.004, rnd=.008, skin=.2)
        lips()                                          # last, so that nothing cuts into them
    T = dict(sparks=(-13, 2, 12), cheek=(12, 2, -11), reset=(-9, 25, -15), error=(0, 0, 0)).get(B, (-2 + m.turn + A['head'][0], 2 + A['head'][1], -4 + m.tilt + A['head'][2]))
    Zin((0, 1.715 + .05 * (B in ('sparks', 'cheek')) + .02 * (B == 'reset'), .06 + .05 * (B == 'reset')), head, turn=T[0], nod=T[1], tilt=T[2], s=1.13)
    if B == 'sparks': sparks((.30, 2.19, .60), 4)
    if B == 'cheek': sparks((-.44, 1.40, .50), 3, 8, .26)
    if B == 'reset': sparks((.50, 1.62, .40), 5, 8, .30)
    W.tag = (2, 'held', 29); micro(GRAB, MIC_T); W.tag = None        # (for check.py: it belongs to the right hand)

def make(name='idle'):
    B = name if name in GLITCH else ''; m = Mood(dict(sparks='talk', cheek='talk').get(B, 'idle') if B else name)
    if B == 'reset': m.open = .55
    return sculpt(lambda: sterling(m, B), pressed(.45, 70, 1, 69), boil=m.boil, knead=0, wash=.20, brush=.08, mottle=.05, dull=0, blot=.02, mat=newmat('sterling', rough=.37, sss=.06, prints=.75, seed=69))

if __name__ == '__main__' and 'check' in WANT:
    bad = 0
    for k in [*MOODS, *GLITCH]:
        B = k if k in GLITCH else ''; found = check.examine(lambda m: sterling(m, B), Mood('idle' if B else k)); bad += len(found); print('CHIP', k, '; '.join(found) or 'ok', flush=True)
    print('CHIP CHECK', 'FAILED' if bad else 'OK'); sys.exit(0)
if __name__ == '__main__':
    W.seam = .05; W.step = .016 if DRAFT else .0092
    for k in [w for w in WANT if w in MOODS or w in GLITCH] or [*MOODS, *GLITCH]: studio(312, 352, 4 if 'big' in WANT else 2, 16 if DRAFT else 48, (1, .6, .4), (.4, .8, 1), amb=.44); make(k); shoot(os.path.join(RAW, f"sterling_{k}{'_big' if 'big' in WANT else ''}.png"))
