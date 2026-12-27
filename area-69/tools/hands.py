# Hands that are hands: a palm with a heel and a thumb mound, fingers of different lengths with two knuckles each, a thumb that sits on the
# right side, and poses with names. goochie: "check hands and fingers ... do a variety of hand and arm poses". Pictures of all poses:
#   blender -b -P tools/hands.py      -> obj/raw/hands.png
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
import math
import numpy as np
from clay import *

# curls of index, middle, ring, little finger (0 straight, 1 in the palm); how far each leans toward the thumb, in degrees; the thumb
OUT, SIDE, OVER, UP_, WRAP, MEET = [(.1, .04, .02), (.21, .14, .05), (.285, .25, .05)], [(.1, .04, .02), (.185, .15, .045), (.195, .265, .04)], [(.1, .05, .03), (.17, .14, .13), (.06, .2, .205)], [(.1, .08, .02), (.21, .16, .05), (.36, .19, .03)], [(.1, .05, .03), (.18, .15, .13), (.1, .22, .215)], [(.1, .05, .03), (.185, .16, .12), (.14, .285, .195)]
POSE = dict(
    open=((.06, .03, .06, .12), (15, 4, -8, -22), OUT), rest=((.24, .3, .36, .42), (7, 2, -3, -9), SIDE), flat=((.04, .02, .04, .07), (1, 0, -1, -3), SIDE),
    fist=((1, 1, 1, 1), (2, 0, -1, -3), OVER), point=((.02, 1, 1, 1), (4, 0, -1, -3), OVER), et=((.1, .5, .6, .68), (6, 2, -2, -8), SIDE), peace=((.03, .03, 1, 1), (13, -10, -1, -3), OVER),
    horns=((.04, 1, 1, .06), (8, 0, 0, -14), OVER), shaka=((1, 1, 1, .05), (2, 0, -1, -22), UP_), thumb=((1, 1, 1, 1), (2, 0, -1, -3), UP_), gun=((.02, 1, 1, 1), (2, 0, -1, -3), UP_),
    ok=((.5, .16, .1, .06), (2, -2, -10, -22), MEET), pinch=((.5, .62, .72, .8), (2, 0, -2, -5), MEET), tea=((.5, .6, .5, .08), (2, 0, -4, -20), MEET), grip=((.74, .75, .76, .78), (3, 1, -1, -3), WRAP),
    sheet=((0, 0, 0, .06), (3, 0, -4, -15), [(.1, .04, .02), (.215, .17, .115), (.17, .335, .128)]), show=((.03, .03, .86, .9), (3, 1, -1, -3), [(.1, .04, .02), (.215, .16, .12), (.165, .33, .152)]),      # something flat shown to you: fingers behind it, the thumb in front
    knit=((.4, .72, .78, .82), (9, 3, -3, -9), WRAP), cup=((.26, .24, .26, .32), (8, 2, -5, -14), OUT), claw=((.42, .4, .42, .46), (16, 5, -8, -22), OUT), limp=((.34, .42, .5, .56), (4, 1, -2, -6), SIDE), vulcan=((.03, .03, .03, .06), (11, 9, -11, -13), OUT), cross=((.05, .1, 1, 1), (-13, 9, 0, -3), OVER))

def paw(p, d, face, col, s, size=1, pose='rest', n=4, fat=1., long=1., tip=None, claw=None, palm=None, hold=None, skin=.4, grab=None, **o):
    """wrist at p, fingers toward d, the palm looks toward face. s: -1 the hand on the left of the picture, 1 on the right.
    hold() draws what it holds, in the hand's own space: x toward the thumb, y along the fingers, z out of the palm; a stick lies along x at (0, .2, .11)"""
    u = np.array(d, float); u /= np.linalg.norm(u); f = np.array(face, float); f -= u * (f @ u); f /= np.linalg.norm(f); t = -s * np.cross(u, f); M = Matrix.Identity(4)
    for i in range(3): M[i][0], M[i][1], M[i][2] = t[i], u[i], f[i]
    curl, lean, th = POSE[pose]; old = W.M; W.M = old @ At(*p) @ M @ Matrix.Scale(size, 4); o = dict(skin=skin, **o); r0 = .0395 * fat * (1.28 if n == 3 else 1)
    big = np.array(W.M); at = lambda P: np.array([tuple(p) for p in P], float) @ big[:3, :3].T + big[:3, 3]; z = abs(np.linalg.det(big[:3, :3])) ** (1 / 3); q_ = curve([(x, y, 0) for y in (.08, .16, .24) for x in (-.09, 0, .09)], 1)
    I = len(W.hands) + 1; H = dict(id=I, s=s, pose=pose, n=n, size=z, wrist=at([(0, 0, 0)])[0], face=big[:3, 2] / z, fingers=[], claws=[], curl=[], palm=at(q_), hold=bool(hold), grab=grab); W.hands.append(H); W.tag = (I, 'held', I * 10 + 9)      # for check.py
    if hold: hold()
    W.tag = (I, 'palm', I * 10)
    W.pick = None; Zt([(0, -.1, 0), (0, .04, 0)], [.085, .098], col, .06, 2, flat=.8, **o); W.pick = False      # the wrist grows out of the arm, no line there
    Zx((0, .155, 0), (.158, .145, .062), col, .045, rnd=.06, **o)
    Zb((.085, .1, .035), (.075, .095, .05), palm or col, .035, (0, 0, -18), **o); Zb((-.09, .1, .03), (.055, .1, .042), palm or col, .035, **o)
    if palm: Zb((0, .16, .05), (.12, .11, .04), palm, .03, op='paint', **o)
    pick = (0, 1, 2, 3) if n == 4 else (0, 1, 3); X = (.126, .042, -.042, -.124) if n == 4 else (.108, 0, -.108); Y = (.262, .282, .272, .238) if n == 4 else (.262, .28, .25); L = (.27, .3, .28, .215) if n == 4 else (.27, .3, .245)
    for j, i in enumerate(pick):
        c = curl[i]; a = math.radians(lean[i]); l = L[j] * long; r = r0 * (.9 if i == 3 else 1); v = np.array((math.sin(a), math.cos(a), 0)); q = np.array((X[j], Y[j] - .03, .0 if not (pose == 'cross' and i == 0) else .035)); P = [q]; g = 0
        for w, k in ((.42, 82), (.32, 100), (.26, 66)): g += math.radians(k * c); q = q + (v * math.cos(g) + np.array((0, 0, math.sin(g)))) * l * w; P.append(q)
        W.tag = (I, 'finger', I * 10 + 1 + j); H['fingers'].append((at(curve(P, 4)), r * z)); H['curl'].append(c); Zt(P, [r * 1.05, r * 1.04, r, r * .86], col, .016, 2, **o); Zb(P[1], r * 1.08, col, .012, **o)
        if tip: Zb(P[3], r * 1.25, tip, .03, op='paint', **o)
        if claw: e = unit_(P[3] - P[2]); H['claws'].append((j, at([P[3] + e * .03, P[3] + e * .06 + (0, 0, .012), P[3] + e * .09 + (0, 0, .02), P[3] + e * .12 + (0, 0, .03)]), r * .3 * z)); Zt([P[3] - e * .01, P[3] + e * .06 + (0, 0, .012), P[3] + e * .12 + (0, 0, .03)], [r * .72, r * .5, .006], claw, .01, 2, skin=.1, wet=.45)
    T = np.array(th, float); W.tag = (I, 'thumb', I * 10 + 6); H['thumb'] = (at(curve(T, 5)), r0 * 1.15 * z); Zt(T, [r0 * 1.35, r0 * 1.2, r0 * .98], col, .018, 3, **o)
    if tip: Zb(T[2], r0 * 1.12, tip, .015, op='paint', **o)
    if claw: e = unit_(T[2] - T[1]); H['claws'].append((n, at([T[2] + e * .03, T[2] + e * .06, T[2] + e * .085 + (0, 0, .01), T[2] + e * .11 + (0, 0, .02)]), r0 * .3 * z)); Zt([T[2], T[2] + e * .06, T[2] + e * .11 + (0, 0, .02)], [r0 * .75, r0 * .5, .006], claw, .01, 2, skin=.1, wet=.45)
    W.M = old; W.tag = None
def unit_(v): v = np.array(v, float); return v / max(np.linalg.norm(v), 1e-6)

def reach(s, P, r, col, d, face, hc, pose='rest', hs=1, up=0, k=.06, skin=1, cuff=None, grab=None, **h):      # an arm through P and a hand at its end, written for the right side of the picture; s = -1 mirrors it
    P = [np.array((s * x, y + up * (i / (len(P) - 1)) ** 2, z)) for i, (x, y, z) in enumerate(P)]; d = unit_((s * d[0], d[1], d[2]))
    if grab:                                           # (a place in the world, the same place in the hand's space): the wrist goes where it has to
        f = np.array((s * face[0], face[1], face[2]), float); f = unit_(f - d * (f @ d)); P[-1] = np.array(grab[0], float) - (-s * np.cross(d, f) * grab[1][0] + d * (grab[1][1] + .07) + f * grab[1][2]) * hs
    W.tag = (0, 'arm', 0); Zt(P, r, col, k, skin=skin)
    if cuff: e = unit_(P[-1] - P[-2]); Zt([P[-1] - e * .05, P[-1] + e * .03], r[-1] * 1.14, cuff, .02, 1, skin=.4)
    W.tag = None
    paw(P[-1] + d * .07 * hs, d, (s * face[0], face[1], face[2]), hc, s, hs, pose, grab=grab and grab[0], **h)
    a = np.array(W.M); Q = curve(P, 6); R = np.interp(np.linspace(0, 1, len(Q)), np.linspace(0, 1, len(P)), r if isinstance(r, (list, tuple)) else [r] * len(P)); W.hands[-1]['arm'] = (np.array([tuple(p) for p in Q], float) @ a[:3, :3].T + a[:3, 3], R * abs(np.linalg.det(a[:3, :3])) ** (1 / 3))      # for check.py

if __name__ == '__main__':
    studio(1300, 760, 1, 24, view=5.2, cy=1.45); N = list(POSE); W.lo[:] = -2.6, -.2, -.5; W.hi[:] = 2.6, 3.1, .6; W.step = .017
    def f(): [paw((-2.2 + i % 7 * .73, 2.2 - i // 7 * 1.0, 0), (0, 1, 0), (.25, 0, 1), '#a8846a', 1, 1.25, n, n=4 if i % 5 else 3) for i, n in enumerate(N)]
    sculpt(f, lumpy, crack=.3); shoot(os.path.join(RAW, 'hands.png')); print(N)
