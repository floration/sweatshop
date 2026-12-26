# Hands: palm, knuckles, tapered fingers and thumb, melted into one smooth skin. Everybody has the same pair, only the color differs.
# The forearm hangs down along -z from the elbow at 0, the wrist is at -.19, the thumb is in front (-y). A right fist has its palm toward the body (+x), the pole runs
# through it along y at (.028, y, -.29), FIST in src\people.h. The open hand is a left one, its palm toward -x. The game mirrors both for the other side.
import math
import numpy as np
import animals as An
from styles import C, curve
from items import ball, tube
pi = math.pi; DONE = {}

def limb(P, r, n=5):  # through the joints, thick as given at each of them, round at both ends
    Q = curve(P, n); w = np.interp(np.linspace(0, len(P) - 1, len(Q)), range(len(P)), r); tube(Q, [float(q) for q in w], C['skin'], 14)
    for p, q in ((P[0], r[0]), (P[-1], r[-1])): ball(p, q, C['skin'], 14)
def wrist(): tube([(-.004, 0, -.13), (-.004, 0, -.17), (-.006, -.001, -.205), (-.010, -.001, -.235)], [(.034, .040), (.034, .041), (.032, .044), (.030, .052)], C['skin'], 18, up=(0, 1, 0))

def back(P, r):  # the solid middle of the hand, one flat rounded block from the wrist to the knuckles. The fingers only start at its end: with a tube for each of them from the wrist on they look like sausages
    tube(P, r, C['skin'], 28, up=(0, 1, 0)); ball(P[-1], (r[-1][0], r[-1][1], .020), C['skin'], 28)

def fist():
    wrist(); back([(-.006, 0, -.165), (-.012, 0, -.205), (-.019, .001, -.235), (-.025, .001, -.262), (-.029, 0, -.282)], [(.034, .041), (.031, .050), (.029, .060), (.027, .066), (.024, .065)]);cx, cz = .028, -.290; at = lambda a, r, y: (cx + r * math.cos(math.radians(a)), y, cz + r * math.sin(math.radians(a)))
    ball((-.022, .002, -.252), (.025, .056, .046), C['skin'], 20)
    for y, r, up, turn in ((-.0500, .0190, .000, 0), (-.0165, .0196, -.003, 4), (.0165, .0188, .000, 2), (.0480, .0168, .006, -6)):      # index to little finger
        k = (-.033, y, -.283 + up)      # the knuckle
        limb([k, at(222, .0520, y), at(270 + turn, .0530, y), at(312 + turn, .0475, y * .99), at(350 + turn, .0480, y * .98), at(388 + turn, .0425, y * .97)], [r * 1.12, r * 1.02, r * 1.04, r * .97, r * .96, r * .84])
    # the thumb: from the ball at the wrist over the pole, then across the tips of the index and middle finger. A hair of air to both, or they melt together
    ball((-.008, -.038, -.230), (.026, .027, .034), C['skin'], 18); limb([(-.010, -.038, -.216), (.012, -.060, -.226), (.046, -.066, -.230), (.081, -.055, -.236), (.102, -.030, -.268)], [.0225, .0225, .0210, .0200, .0165])

def relaxed():
    wrist(); back([(-.004, 0, -.165), (-.003, 0, -.205), (.000, .001, -.238), (.003, .001, -.270), (.005, .001, -.294)], [(.034, .041), (.031, .051), (.029, .062), (.027, .068), (.023, .067)])
    for y, y1, l, r, b in ((-.0500, -.060, .073, .0182, 0), (-.0168, -.023, .083, .0188, 5), (.0168, .020, .077, .0180, 10), (.0490, .063, .060, .0162, 16)):      # they spread a little, so there is air between them
        up = .012 if l < .065 else .003 if l < .075 else 0; k = np.array([.006, y, -.300 + up]); P = [k]
        for part, bend in ((.44, 10 + b), (.31, 30 + b), (.25, 46 + b)): a = math.radians(bend); P.append(P[-1] + np.array([-math.sin(a) * l * part, (y1 - y) * part, -math.cos(a) * l * part]))      # every joint bends a little more
        limb([tuple(p) for p in P], [r * 1.10, r * 1.03, r * .97, r * .82])
    ball((-.004, -.040, -.236), (.024, .026, .036), C['skin'], 18); limb([(-.002, -.038, -.220), (-.012, -.066, -.242), (-.026, -.090, -.268), (-.036, -.104, -.300)], [.0225, .0220, .0195, .0160])

def put(which, skin):
    import styles as st
    if which not in DONE: DONE[which] = An.melt(dict(fist=fist, relaxed=relaxed, icon=raised)[which], .014 if which == 'icon' else .0038, 6, .26)
    V, F = DONE[which]; st.B.add([tuple(v) for v in V], F, np.array([C[skin]] * len(F)))

def raised():  # for the tool bar: a right hand held up, seen from the front, about 1.3 high
    ball((0, 0, .30), (.27, .115, .27), C['skin'], 26); tube([(0, 0, -.16), (0, 0, .0), (0, 0, .16)], [(.165, .13), (.165, .13), (.23, .12)], C['skin'], 20, up=(0, 1, 0))
    for x, x1, z, l, r in ((.205, .275, .47, .44, .082), (.070, .090, .50, .52, .085), (-.070, -.095, .49, .47, .082), (-.200, -.275, .43, .36, .073)): limb([(x * .55, 0, .16), (x, 0, z), (x + (x1 - x) * .5, -.015, z + l * .5), (x1, -.05, z + l)], [.095, r * 1.10, r * 1.0, r * .82])
    ball((.17, -.045, .20), (.13, .10, .16), C['skin'], 20); limb([(.14, -.03, .10), (.30, -.05, .25), (.42, -.07, .41), (.48, -.085, .57)], [.105, .100, .090, .072])
