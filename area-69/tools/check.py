# The quality check every being has to pass before it is packed. goochie: "check hands and if every finger is actually there and if the thumb is
# on the correct side, if they're holding something check if they're actually holding it because often it's just floating, check if there is any
# visible clipping of geometry through other geometry"
#   blender -b -P tools/check.py [-- names moods]      measures the sculptures themselves (no rendering), all moods. Prints FAULT lines, ends in CHECK OK or CHECK FAILED
#   blender -b -P tools/check.py -- look [names]       -> obj/check_hands_N.png, every hand cut out of the finished pictures, large. LOOK AT ALL OF THEM: it is part of the check
#   blender -b -P tools/check.py -- broken           tests the check with hands that are wrong on purpose
# pack.py refuses to pack while a sculpture has changed since its last clean check.
import os, sys, hashlib, linecache; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
import clay
from clay import *

STAMP = os.path.join(OBJ, 'check.txt'); SOURCES = ('clay.py', 'hands.py', 'cast.py', 'guests.py', 'crowd.py', 'crowd2.py', 'aliens.py', 'redo.py', 'clay_new.py', 'check.py')
def stamp(): return hashlib.sha1(b''.join(open(os.path.join(ROOT, 'tools', f), 'rb').read() for f in SOURCES)).hexdigest()
def passed(): return os.path.exists(STAMP) and open(STAMP).read().split() == ['OK', stamp()]

# what is meant to be like that: (being, start of the message) -> why
FINE = {('morty', 'something floats'): 'the lights in the eye sockets', ('ophan', 'something floats'): 'sparks around an angel', ('nimba', 'something floats'): 'rain', ('lobe', 'something floats'): 'bubbles in the glass'}

# hands that are meant to touch their owner: (being, -1 left or 1 right in the picture) -> (which parts, why). Everybody else keeps at least AIR between a hand and the body, in every mood
ALL = 'finger thumb palm forearm'
TOUCH = {('nimba', 1): (ALL, 'holds the lightning'), ('nimba', -1): (ALL, 'holds the lightning, or the wrist is a puff of cloud'), ('aldous', -1): (ALL, 'holds his head'), ('aldous', 1): (ALL, 'holds his head'), ('orgo', -1): (ALL, 'fist on the hip'), ('ossira', 1): (ALL, 'hand on the belly'), ('orlo', -1): (ALL, 'arms crossed'), ('orlo', 1): (ALL, 'arms crossed'), ('nefer', -1): (ALL, 'arms crossed on the chest'), ('nefer', 1): (ALL, 'arms crossed on the chest'),
         ('amani', 1): ('finger', 'hand on the hip'), ('aster', -1): (ALL, 'holds the thread, in the lap'), ('aster', 1): (ALL, 'holds the ball, in the lap'), ('hulda', -1): ('forearm', 'the arm comes out of thick fur'), ('hulda', 1): (ALL, 'holds the mug'),
         ('wick', 1): ('finger', 'hand on the hip'), ('weft', -1): (ALL, 'knits'), ('weft', 1): (ALL, 'knits'), ('tadeus', -1): ('forearm', 'the sleeve is part of the robe'), ('tadeus', 1): (ALL, 'hand on the belly'),
         ('bel', 1): (ALL, 'holds the pitchfork'), ('quill', -1): (ALL, 'holds the hat'), ('quill', 1): (ALL, 'holds the flowers'), ('lunette', -1): ('forearm', 'the sleeve is part of the robe'), ('lunette', 1): (ALL, 'hand on the belly'), ('xochi', 1): ('finger', 'hand on the heart'),
         ('harlan', 1): (ALL, 'pulls at the tie'), ('lobe', 1): (ALL, 'sets the bow tie straight'), ('smoldra', 1): ('finger thumb', 'holds the cup'), ('oolo', 1): (ALL, 'holds the passport'), ('soll', 1): ('finger', 'hand on the hip'), ('skrit', 1): (ALL, 'holds the reins'), ('nozza', 1): (ALL, 'hand on the belt')}
def meant(n, key, l):
    parts, why = TOUCH.get((n, -1 if key.startswith('left') else 1), ('', None)); return why if all(p.strip().split()[0] in parts.split() for _, t in l for p in t.split(' with ')[1].split(' (closest')[0].split(',')) else None
# and other body parts that may come together when the mood changes: (being, a bit of the source line of the one, and of the other) -> why
SKIN = 'the face is on that skin, these are its lips'
MEET = {('moloo', 'Zt(P, R, light', 'Zr((0, .02, 0), .92'): 'the arms come out from under the bell', ('lunette', 'Zt([(-.1, .7, -.02)', 'w * .77'): 'the neck goes into the moon', ('lunette', 'Zt([(-.1, .7, -.02)', '(x * x + y * y'): 'the neck goes into the moon', ('chester', 'def lid', 'Zeye'): 'the eyes sit in the hollow of the lid', ('chester', 'np.sqrt((y / .52)', 'Zeye'): 'the eyes sit in the hollow of the lid', ('muslin', 'Zcloth', "'#8fd8ff'"): 'the lights in the holes of the sheet', ('muslin', 'Zcloth', 'if m.mad'): 'brows made of the sheet',
        ('helix', '(.34, 1.7, .2)', "u * h"): SKIN, ('helix', '(.34, 1.7, .2)', 'Zt(P, [r * .7'): SKIN, ('hulda', 'for i in range(26)', 'for i in range(60)') : 'fur on fur', ('tadeus', 'pf = .1', 'Zt([(x, y - h'): 'the chin and the sac under it are one skin', ('tadeus', 'pf = .1', "'#b0505c'"): 'the tongue, over the sac',
        ('gulch', 'np.cross(d, (0, 0, 1))', 'd * (R - l)'): 'teeth, in the hollow of the mouth', ('gulch', 'np.cross(d, (0, 0, 1))', 'Zr((0, 0, .22)'): 'the head is the end of the worm'}
def allowed(n, k): t = [linecache.getline(os.path.join(ROOT, 'tools', f + '.py'), l) for f, l in k]; return next((w for (a, p, q), w in MEET.items() if a == n and (p in t[0] and q in t[1] or p in t[1] and q in t[0])), None)
AIR = .05

PRIMS, TUBES, GROUP, PARTS = [], [], [0], []; zap, zt, zin = clay.Zap, clay.Zt, clay.Zin
def Zin(p, f, *a, **o):                                # what is built in a corner of its own moves on its own: a head
    top = GROUP[0] == 0 and not W.tag and 'fitted' not in f.__qualname__ and not (f.__name__ == '<lambda>' and 'gob' in f.__code__.co_names)      # (not the frame around everybody, and lips belong to the skin they are on)
    if top: GROUP[0] = f.__code__.co_firstlineno
    zin(p, f, *a, **o)
    if top: GROUP[0] = 0
def line():                                            # which line of the cast made this piece
    f = sys._getframe(2)
    while f and os.path.basename(f.f_code.co_filename) in ('clay.py', 'check.py', 'hands.py'): f = f.f_back
    return (os.path.basename(f.f_code.co_filename)[:-3], f.f_lineno) if f else ('', 0)
def Zap(fn, lo, hi, col, k=.06, op='add', wet=0, skin=1, M=None):      # the same clay, but it remembers what was pressed on, and keeps a second body without hands and props
    if op == 'paint': return
    old = W.D.copy(); zap(fn, lo, hi, None, k, op, wet, skin, M); new = old - W.D > .008; W.L[new] = W.tag[2] if W.tag else 0
    if W.tag: PRIMS.append((W.tag, fn, np.array(W.M @ M if M is not None else W.M), lo, hi)) if W.tag[1] == 'held' else None
    else: D = W.D; W.D = W.B; zap(fn, lo, hi, None, k, op, wet, skin, M); W.D = D; p = (None, fn, np.array(W.M @ M if M is not None else W.M), lo, hi); op == 'add' and (PRIMS.append(p), PARTS.append((GROUP[0], line(), p)))
def Zt(P, r, *a, **o):
    if W.tag is None or W.tag[1] == 'arm': m = np.array(W.M); Q = np.array([tuple(p) for p in P], float) @ m[:3, :3].T + m[:3, 3]; TUBES.append(Q)
    zt(P, r, *a, **o)
clay.Zap, clay.Zt, clay.Zin = Zap, Zt, Zin

def away(prim, p):                                     # signed distance from the points p to one piece of clay
    _, fn, m, lo, hi = prim; s = abs(np.linalg.det(m[:3, :3])) ** (1 / 3); q = (p - m[:3, 3]) @ np.linalg.inv(m[:3, :3]).T; lo, hi = np.array(lo, float), np.array(hi, float)
    out = np.linalg.norm(np.maximum(np.maximum(lo - q, q - hi), 0), axis=1); d = np.array(fn(*[q[:, i].astype(np.float32) for i in range(3)]), float); return np.where(out > .02, np.maximum(d, out), d) * s
def flood(mask):                                       # what hangs together with the largest lump
    i = np.unravel_index(np.argmin(np.where(mask, W.D, 9)), mask.shape); on = np.zeros_like(mask); on[i] = True; n = 0
    while True:
        for ax in range(3):
            for d in (1, -1):
                for _ in range(3): a = [slice(None)] * 3; b = a.copy(); a[ax], b[ax] = (slice(1, None), slice(None, -1)) if d > 0 else (slice(None, -1), slice(1, None)); on[tuple(a)] |= on[tuple(b)].copy() & mask[tuple(a)]
        m = int(on.sum())
        if m == n: return on
        n = m

def shell(prim):                                       # points on the skin of one piece, and the box around them
    _, fn, m, lo, hi = prim; q = np.stack(np.meshgrid(*[np.linspace(lo[i], hi[i], 15) for i in range(3)], indexing='ij'), -1).reshape(-1, 3) @ m[:3, :3].T + m[:3, 3]; q = q[away(prim, q) < .0]; return (q, q.min(0), q.max(0)) if len(q) else None
def meetings():                                        # every two pieces that move apart from each other and how close they are, by the lines that made them
    S = [(g, l, p, shell(p)) for g, l, p in PARTS]; S = [s for s in S if s[3]]; out = {}
    for i, a in enumerate(S):
        for b in S[i + 1:]:
            if a[0] == b[0]: continue
            gap = np.linalg.norm(np.maximum(np.maximum(a[3][1] - b[3][2], b[3][1] - a[3][2]), 0)); key = tuple(sorted((a[1], b[1])))
            if gap > .15: d, at = gap, None
            else:
                u, v = away(b[2], a[3][0]), away(a[2], b[3][0]); d, at = min((float(u.min()), tuple(a[3][0][u.argmin()])), (float(v.min()), tuple(b[3][0][v.argmin()])))
            if d < out.get(key, (9,))[0]: out[key] = (d, at)
    return out

def examine(f, m):
    out = []; W.step = .03; n = np.ceil((W.hi - W.lo) / W.step).astype(int) + 1; W.D = np.full(n, 1, np.float32); W.B = W.D.copy(); W.C = np.zeros((1, 1, 1, 5), np.float32); W.L = np.zeros(n, np.int16); W.M = Matrix.Identity(4); W.boil = 0; W.tag = None; W.hands = []; W.teeth = []; PRIMS.clear(); TUBES.clear(); PARTS.clear(); GROUP[0] = 0; f(m)
    body = lambda p: sample(W.B, (p - W.lo) / W.step); solid = W.D < 0; top = solid.shape[2] - 1 - np.argmax(solid[:, :, ::-1], 2); seen = np.where(solid.any(2), np.take_along_axis(W.L, top[..., None], 2)[..., 0], 0); seen = np.bincount(seen.ravel(), minlength=9999)
    for H in W.hands:
        who = f"{'left' if H['s'] < 0 else 'right'} hand ({H['pose']})"; F = H['fingers']; z = H['size']; say = lambda t: out.append(f'{who}: {t}')
        if len(F) != H['n'] or 'thumb' not in H: say('a finger was never made')
        parts = [(f'finger {i + 1}', *x) for i, x in enumerate(F)] + [('thumb', *H['thumb'])]
        # every finger there, whole, apart from its neighbors and in the picture
        for i, (name, P, r) in enumerate(parts):
            sunk = body(P) < -r * .8
            if sunk.mean() > .34 or sunk[-3:].all(): say(f'{name} is swallowed by the body ({sunk.mean():.0%})')
            e = P[-1]; x, y = e[0] * 9 / (9 - e[2]), 1.467 + (e[1] - 1.467) * 9 / (9 - e[2])
            if abs(x) + r * .6 > 1.3 or not .0 < y < 2.92: say(f'{name} is cut off by the edge of the picture')
            if i < H['n'] and H['curl'][i] < .35 and H['pose'] not in ('sheet', 'show') and seen[H['id'] * 10 + 1 + i] < 6: say(f'{name} is stretched out but cannot be seen')
            for name2, P2, r2 in parts[i + 1:i + 2]:
                h = len(P) // 2; g = np.linalg.norm(P[h:, None] - P2[None], axis=2).min(1)
                if (g < .55 * (r + r2)).mean() > .5 and H['pose'] != 'cross' and name2 != 'thumb': say(f'{name} and {name2} melt into one')
        q = body(H['palm']) < -.045 * z
        if q.mean() > .3: say(f'the palm is stuck in something ({q.mean():.0%})')
        # nothing of a hand may touch its owner by accident: the clay would melt together
        near = [(float((body(P) - r).min()), name, P[(body(P) - r).argmin()]) for name, P, r in [(a, P[len(P) // 3:], r) for a, P, r in parts] + [(parts[j][0] + ' claw', P, r) for j, P, r in H['claws']] + [('palm', H['palm'][len(H['palm']) // 2:], .06 * z)]]
        if 'arm' in H: P, r = H['arm']; h = int(len(P) * .6); d = body(P[h:]) - r[h:]; near.append((float(d.min()), 'forearm', P[h + d.argmin()]))
        for o in W.hands:
            if o is not H and 'arm' in o: near += [(float((np.linalg.norm(P[:, None] - o['arm'][0][None], axis=2) - o['arm'][1][None]).min()) - r, f'{name} on the other arm', P[-1]) for name, P, r in parts]
        near = [n_ for n_ in near if n_[0] < AIR]
        if near: d, name, e = min(near, key=lambda t: t[0]); say(f"touches the body with {', '.join(n_[1] for n_ in near)} (closest {d:.3f} at x {e[0]:.2f} y {e[1]:.2f} z {e[2]:.2f})")
        # the thumb: which shoulder does the arm come from, and where would that arm have its thumb
        ends = [(np.linalg.norm(q - H['wrist']), Q) for Q in TUBES for q in (Q[-1],)]; near, arm = min(ends, key=lambda e: e[0]) if ends else (9, None)
        if near > .3 * max(1, z): say('there is no arm at the wrist')
        else:
            H['from'] = arm[0][0]; others = [o['from'] for o in W.hands if 'from' in o and o is not H]; side = np.sign(H['from'] - others[0] if others else arm[0][0] if abs(arm[0][0]) > .1 else H['s']); u = H['fingers'][min(1, H['n'] - 1)][0][0] - H['wrist']; u = u / np.linalg.norm(u); f_ = H['face']; t = -side * np.cross(u, f_); base = H['thumb'][0][0] - (F[0][0][0] + F[-1][0][0]) / 2
            if base @ t < .02 * z: say('the thumb is on the wrong side')
            a = arm[-1] - arm[-2]; bend = math.degrees(math.acos(np.clip(a @ u / np.linalg.norm(a), -1, 1)))
            if bend > 115: say(f'the wrist is bent by {bend:.0f} degrees')
        # what it holds
        mine = [p for p in PRIMS if p[0] and p[0][0] == H['id']]; loose = [p for p in PRIMS if p[0] is None]; palm = ('palm', H['palm'], .06 * z)
        if H['grab'] is not None: g = np.array([H['grab']], float); mine = mine + [p for p in loose if away(p, g)[0] < .03 * z and max(np.linalg.norm(p[2][:3, :3] @ (np.array(p[4], float) - np.array(p[3], float))), 0) < 2.2]
        must = H['hold'] or H['grab'] is not None or H['pose'] in ('grip', 'pinch', 'tea', 'knit', 'sheet', 'show')
        if must:
            def gaps(ps): return {name: min(float((away(p, P) - r).min()) for p in ps) for name, P, r in parts + [palm]}
            if not mine: ok = [p for p in loose if len([1 for v in gaps([p]).values() if v < .02]) >= 2 and gaps([p])['thumb'] < .04]; mine = ok
            if not mine: say('looks like it holds something, but there is nothing between the fingers')
            else:
                g = gaps(mine); touch = [k_ for k_, v in g.items() if v < .015 * z]
                if len(touch) < 2: say(f"what it holds is floating, touched by {', '.join(touch) or 'nothing'} (closest {min(g.values()):.3f} away)")
                if H['hold'] or H['grab'] is not None:
                    for name, P, r in parts:
                        deep = np.max([(away(p, P) < -r * .35) for p in mine], 0).mean()
                        if deep > .25: say(f'{name} goes through what it holds ({deep:.0%})')
        # what it holds against the body
        for p in [p for p in PRIMS if p[0] and p[0][0] == H['id']]:
            q = np.stack(np.meshgrid(*[np.linspace(p[3][i], p[4][i], 14) for i in range(3)], indexing='ij'), -1).reshape(-1, 3) @ p[2][:3, :3].T + p[2][:3, 3]; q = q[away(p, q) < 0]
            if len(q) and (body(q) < -.03).mean() > .12: say(f'what it holds sticks into the body ({(body(q) < -.03).mean():.0%})'); break
    # teeth have their roots in the lip
    if W.teeth: c = int((body(np.array(W.teeth)) > .01).sum()); c and out.append(f'{c} teeth poke out through the lip')
    # one hand in the other
    for i, A in enumerate(W.hands):
        for B in W.hands[i + 1:]:
            hit = sum((np.linalg.norm(P[:, None] - Q[None], axis=2).min(1) < .5 * (r + q)).mean() > .2 for P, r in A['fingers'] + [A['thumb']] for Q, q in B['fingers'] + [B['thumb'], (B['palm'], .06 * B['size'])])
            if hit: out.append(f'the hands go through each other ({hit} places)')
    # anything in the air
    if m.name == 'idle':
        lost = (W.D < .02) & ~flood(W.D < .02); c = int((lost & solid).sum())
        if c > 12: q = np.argwhere(lost & solid) * W.step + W.lo; out.append(f'something floats in the air ({c} grains, around x {q[:, 0].mean():.2f} y {q[:, 1].mean():.2f})')
    return out

def broken():                                          # does the check still see what it is there for? hands that are wrong on purpose
    from hands import reach, paw
    A = [(.5, .9, 0), (.9, .5, .2), (.9, .8, .4)]; ball = lambda at, r: (lambda: Zb(at, r, '#aa3030', .01)); U, V = (0, 1, 0), (0, 0, 1); torso = lambda: Zb((0, .6, 0), (.6, .9, .4), '#888888')
    def arm(**o): reach(1, A, [.1, .09, .08], '#888888', U, V, '#888888', **o)
    def lost(): arm(pose='open'); W.hands[-1]['fingers'].pop()
    def flip(): Zt(A, [.1, .09, .08], '#888888'); paw((.9, .85, .4), U, V, '#888888', -1, pose='open')
    for want, f in ((None, lambda: arm(pose='open')), ('never made', lost), ('wrong side', flip), (None, lambda: arm(pose='cup', hold=ball((0, .26, .2), .15))), ('floating', lambda: arm(pose='cup', hold=ball((0, .3, .5), .1))), ('goes through', lambda: arm(pose='open', hold=ball((0, .36, .0), .2))),
                    ('nothing between', lambda: arm(pose='grip')), ('swallowed', lambda: (arm(pose='open'), Zb((.9, 1.2, .4), .3, '#888888'))), ('touches the body', lambda: (reach(1, [(.5, .9, 0), (.95, .5, .2), (.86, .8, .4)], [.1, .09, .08], '#888888', U, V, '#888888', 'shaka', claw='#444444'), Zb((.2, 1.2, .38), (.36, .3, .3), '#888888', .1))), ('stuck', lambda: (arm(pose='open'), Zb((.9, 1.0, .42), .16, '#888888'))), ('edge of the picture', lambda: reach(1, [(.5, .9, 0), (.9, .5, .2), (1.25, .8, .4)], .09, '#888888', U, V, '#888888', 'open')), ('floats in the air', lambda: (arm(pose='open'), Zb((-.9, 2.2, 0), .15, '#888888')))):
        got = examine(lambda m: (torso(), f()), Mood('idle')); ok = (not got) if want is None else any(want in g for g in got); print('SEEN  ' if ok else 'MISSED', want or 'nothing wrong', '|', '; '.join(got) or '-', flush=True)

if __name__ == '__main__' and 'broken' in WANT: broken(); sys.exit(0)
if __name__ == '__main__':
    from cast import WHO
    names = [w for w in WANT if w in WHO] or list(WHO); moods = [w for w in WANT if w in MOODS] or MOODS; bad = 0; look = 'look' in WANT; cells = []
    for n in names:
        found, met, pairs = {}, {}, {}
        for k in (['idle'] if look else moods):
            if n == 'you' and k not in ('idle', 'blink'): continue
            for t in examine(WHO[n][0], Mood(k)): found.setdefault((t.split(' with ')[0] if 'touches the body' in t else t.split(' (closest')[0]).split('%)')[0].rstrip('0123456789').rstrip('( '), []).append((k, t))
            if not look: met[k] = meetings()
        for key in set().union(*met.values()):         # clear of each other in one mood, melted together in another: an accident
            d = {k: met[k].get(key, (9, None)) for k in met}; hit = [k for k in d if d[k][0] < .01]
            if hit and max(v[0] for v in d.values()) > .035: k = min(hit, key=lambda k: d[k][0]); pairs[f'lines {key}'] = allowed(n, key); found[f'lines {key}'] = [(k_, f"{key[0][0]}.py line {key[0][1]} runs into line {key[1][1]} ({d[k][0]:.3f} at x {d[k][1][0]:.2f} y {d[k][1][1]:.2f} z {d[k][1][2]:.2f})") for k_ in hit]
        if look: cells += [(n, H['wrist'] * .45 + H['fingers'][0][0][-1] * .3 + H['fingers'][-1][0][-1] * .25) for H in W.hands]; continue
        for key, l in found.items():
            why = next((w for (a, b), w in FINE.items() if a == n and key.startswith(b)), None) or (meant(n, key, l) if 'touches the body' in key else None) or pairs.get(key); bad += why is None
            print('FINE ' if why else 'FAULT', f'{n:9s}', l[0][1], '' if len(l) == len(moods) else 'in ' + ' '.join(k for k, _ in l), f'-- {why}' if why else '', flush=True)
        if not found: print('ok   ', f'{n:9s}', len(W.hands), 'hands', flush=True)
    if look:
        S, per = 264, 7
        for page in range(0, len(cells), 28):
            part = cells[page:page + 28]; out = np.zeros((-(-len(part) // per) * S, per * S, 3)) + .1; print(f'PAGE {page // 28}:', ' '.join(n for n, _ in part))
            for i, (n, c) in enumerate(part):
                a = load(os.path.join(RAW, f'{n}_idle.png')); a = np.pad(a, ((S, S), (S, S), (0, 0))); e = 9 / (9 - c[2]); x = int((c[0] * e / 2.6 + .5) * 624) + S // 2; y = int(352 - (c[1] - 1.467) * e * 240) + S // 2; a = a[y:y + S, x:x + S]
                r, q = i // per * S, i % per * S; out[r:r + a.shape[0], q:q + a.shape[1]] = (a[..., :3] * a[..., 3:] + np.array((.13, .14, .19)) * (1 - a[..., 3:])); out[r:r + 1] = out[:, q:q + 1] = .4
            store(os.path.join(OBJ, f'check_hands_{page // 28}.png'), out)
    elif bad: print('CHECK FAILED', bad, 'faults')
    else:
        print('CHECK OK')
        if len(names) == len(WHO) and len(moods) == len(MOODS): open(STAMP, 'w').write('OK ' + stamp())
