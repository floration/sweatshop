# The quality check every being has to pass before it is packed. goochie: "check hands and if every finger is actually there and if the thumb is
# on the correct side, if they're holding something check if they're actually holding it because often it's just floating, check if there is any
# visible clipping of geometry through other geometry"
#   blender -b -P tools/check.py [-- names moods]      measures the sculptures themselves (no rendering), all moods. Prints FAULT lines, ends in CHECK OK or CHECK FAILED
#   blender -b -P tools/check.py -- look [names]       -> obj/check_hands_N.png, every hand cut out of the finished pictures, large. LOOK AT ALL OF THEM: it is part of the check
#   blender -b -P tools/check.py -- broken           tests the check with hands that are wrong on purpose
# pack.py refuses to pack while a sculpture has changed since its last clean check.
import os, sys, hashlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
import clay
from clay import *

STAMP = os.path.join(OBJ, 'check.txt'); SOURCES = ('clay.py', 'hands.py', 'cast.py', 'guests.py', 'crowd.py', 'crowd2.py', 'aliens.py', 'check.py')
def stamp(): return hashlib.sha1(b''.join(open(os.path.join(ROOT, 'tools', f), 'rb').read() for f in SOURCES)).hexdigest()
def passed(): return os.path.exists(STAMP) and open(STAMP).read().split() == ['OK', stamp()]

# what is meant to be like that: (being, start of the message) -> why
FINE = {('morty', 'something floats'): 'the lights in the eye sockets', ('ophan', 'something floats'): 'sparks around an angel', ('nimba', 'something floats'): 'rain', ('lobe', 'something floats'): 'bubbles in the glass'}

PRIMS, TUBES = [], []; zap, zt = clay.Zap, clay.Zt
def Zap(fn, lo, hi, col, k=.06, op='add', wet=0, skin=1, M=None):      # the same clay, but it remembers what was pressed on, and keeps a second body without hands and props
    if op == 'paint': return
    old = W.D.copy(); zap(fn, lo, hi, None, k, op, wet, skin, M); new = old - W.D > .008; W.L[new] = W.tag[2] if W.tag else 0
    if W.tag: PRIMS.append((W.tag, fn, np.array(W.M @ M if M is not None else W.M), lo, hi)) if W.tag[1] == 'held' else None
    else: D = W.D; W.D = W.B; zap(fn, lo, hi, None, k, op, wet, skin, M); W.D = D; PRIMS.append((None, fn, np.array(W.M @ M if M is not None else W.M), lo, hi)) if op == 'add' else None
def Zt(P, r, *a, **o):
    if W.tag is None or W.tag[1] == 'arm': m = np.array(W.M); Q = np.array([tuple(p) for p in P], float) @ m[:3, :3].T + m[:3, 3]; TUBES.append(Q)
    zt(P, r, *a, **o)
clay.Zap, clay.Zt = Zap, Zt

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

def examine(f, m):
    out = []; W.step = .03; n = np.ceil((W.hi - W.lo) / W.step).astype(int) + 1; W.D = np.full(n, 1, np.float32); W.B = W.D.copy(); W.C = np.zeros((1, 1, 1, 5), np.float32); W.L = np.zeros(n, np.int16); W.M = Matrix.Identity(4); W.boil = 0; W.tag = None; W.hands = []; W.teeth = []; PRIMS.clear(); TUBES.clear(); f(m)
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
                    ('nothing between', lambda: arm(pose='grip')), ('swallowed', lambda: (arm(pose='open'), Zb((.9, 1.2, .4), .3, '#888888'))), ('stuck', lambda: (arm(pose='open'), Zb((.9, 1.0, .42), .16, '#888888'))), ('edge of the picture', lambda: reach(1, [(.5, .9, 0), (.9, .5, .2), (1.25, .8, .4)], .09, '#888888', U, V, '#888888', 'open')), ('floats in the air', lambda: (arm(pose='open'), Zb((-.9, 2.2, 0), .15, '#888888')))):
        got = examine(lambda m: (torso(), f()), Mood('idle')); ok = (not got) if want is None else any(want in g for g in got); print('SEEN  ' if ok else 'MISSED', want or 'nothing wrong', '|', '; '.join(got) or '-', flush=True)

if __name__ == '__main__' and 'broken' in WANT: broken(); sys.exit(0)
if __name__ == '__main__':
    from cast import WHO
    names = [w for w in WANT if w in WHO] or list(WHO); moods = [w for w in WANT if w in MOODS] or MOODS; bad = 0; look = 'look' in WANT; cells = []
    for n in names:
        found = {}
        for k in (['idle'] if look else moods):
            if n == 'you' and k not in ('idle', 'blink'): continue
            for t in examine(WHO[n][0], Mood(k)): found.setdefault(t.split(' (closest')[0].split('%)')[0].rstrip('0123456789').rstrip('( '), []).append((k, t))
        if look: cells += [(n, H['wrist'] * .45 + H['fingers'][0][0][-1] * .3 + H['fingers'][-1][0][-1] * .25) for H in W.hands]; continue
        for key, l in found.items():
            why = next((w for (a, b), w in FINE.items() if a == n and key.startswith(b)), None); bad += why is None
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
