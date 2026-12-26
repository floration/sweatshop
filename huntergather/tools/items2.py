# The finds of the bigger world (step 5), the metal detector and the dart rifle. Same rules as items.py: they face -y, are 1 to 1.6 wide and get stood on z = 0.
# add() hangs them behind the lists in items.py. The order is the one of enum Item in src\items.h.
import math, random
import numpy as np
import styles as st, wii as W, items as I, animals as An
from styles import C, hexc, T, R, S, curve
from mathutils import Vector
from items import ball, box, tube, lathe, prism, at, crystal, leafy, legs, body, eyes, sidefin, grid, kind, lathe_ring2
pi = math.pi
C.update({k: hexc(v) for k, v in dict(
    drose='d9b48a', drose2='f0d9b6', scorp='c9923e', scorp2='8a5a22', lampc='b8763e', lampc2='7a4a26', claw='3a332e', claw2='6a5a48',
    orch='e86ab0', orch2='fbe3f1', orchc='f2c22e', herc='2b2a26', herc2='9aa83a', jade='3fa676', jade2='7fd0a4', frog='2f7be0', frog2='16161c', frogt='58a6ff',
    edel='f6f3e6', edel2='d8d9c2', edely='e2c04a', edelg='8ea57a', ivory='f2e6c8', ivory2='b58f5e', charr='5f7f86', charr2='e0683a', charr3='f3e3d0', skateb='6a4128', skatel='b9c4cc', lace='efe6d2',
    obsid='15161c', obsid2='4a5064', sulf='f2dc2e', sulf2='fbf08a', sala='1c1a1e', sala2='f4a81e', enamel='2f5a56', keycap='f0e8d4', keyrim='2a2a2e', paperw='faf6ea', horn='d9a441', horn2='a87224', walnut='6e4326', felt='2c5a3e', marble='ece8e0', marble2='c9c4bc',
    pearlc='f6f0ee', oyst='8d877e', oyst2='e8e0dc', shorse='f0a83a', shorse2='fbd98a', corr='ee5a4e', corr2='f9a08e', bellb='c0913e', bellp='5f9a86', ringm='e9c04c', ruby='d8203c', keym='8a6a3e', keym2='b98f52', soldr='c8322e', soldb='2c3e78', soldk='e2b48c', medalr='b8283a', medalw='f0ece0', medalg='e2b23a', detb='e2762a', detb2='2f3440', rifl='4a5560', riflw='9a6236', dartp='ef4a7a').items()})
kind('drose drose2', 'shell', .6, 'uv', .1); kind('scorp scorp2 claw claw2 herc herc2', 'soft', .5, 'box', .7); kind('lampc lampc2', 'clay', .6, 'box', .2); kind('orch orch2 edel edel2', 'wing', .6, 'uv', .1); kind('orchc edely edelg', 'soft', .4, 'box', .05); kind('jade jade2', 'soft', .6, 'box', .8); kind('frog frog2 frogt sala sala2', 'soft', .5, 'box', .85)
kind('ivory ivory2', 'bark', .8, 'uv', .35); kind('charr charr2 charr3 shorse shorse2', 'scales', .6, 'uv', .5); kind('skateb', 'leather', .5, 'box', .3); kind('skatel keym keym2 ringm medalg bellb', 'soft', .5, 'box', .85); kind('lace medalr medalw', 'cloth', .3, 'box', 0); kind('obsid obsid2', 'gem', .7, 'box', .95); kind('sulf sulf2', 'gem', .5, 'box', .4)
kind('enamel soldr soldb rifl detb detb2 dartp', 'soft', .5, 'box', .6); kind('keycap paperw keyrim soldk', 'soft', .5, 'box', .2); kind('horn horn2', 'soft', .6, 'box', .9); kind('walnut riflw', 'wood', .7, 'uv', .35); kind('felt', 'cloth', .5, 'box', 0); kind('marble marble2', 'stone', 1.4, 'box', .25); kind('pearlc ruby', 'soft', .4, 'box', .95); kind('oyst', 'shell', .5, 'uv', .1); kind('oyst2', 'shell', .6, 'uv', .7); kind('corr corr2', 'clay', .4, 'box', .1); kind('bellp', 'rock', .7, 'box', .2)

# ------------------------------------------------------------------ desert
def desertrose():
    rnd = random.Random(5); ball((0, 0, .18), (.42, .36, .2), C['drose'], 18, .15, 3, 3)
    for i in range(26):
        a = i * 2.39996; k = i / 26; r = .44 * math.sqrt(1 - k) + .04; z = .16 + .50 * k
        with at(T(r * math.cos(a), r * math.sin(a), z), R(math.degrees(a) + rnd.uniform(-30, 30)), R(rnd.uniform(35, 85) * (1 - k * .5), 'Y'), R(rnd.uniform(-25, 25), 'X')):
            q = rnd.uniform(.20, .32) * (1.1 - .3 * k); ball((0, 0, 0), (q, q * .92, .032), C['drose2'] if i % 3 == 0 else C['drose'], 18, .05, 5, i)
def scorpion():
    for i in range(6): y = -.20 + .13 * i; w = .24 - .022 * abs(i - 2); ball((0, y, .20), (w, .095, .13), C['scorp'] if i % 2 else C['scorp2'], 18)
    ball((0, -.36, .20), (.21, .15, .12), C['scorp'], 18); P = curve([(0, .52, .2), (0, .78, .26), (0, .98, .50), (0, .96, .82), (0, .74, 1.02)], 5)
    for i in range(0, len(P) - 1, 3): ball(tuple(P[i]), .092 - .0012 * i, C['scorp'], 14)
    ball((0, .62, 1.05), (.075, .10, .08), C['scorp2'], 14); tube(curve([(0, .56, 1.07), (0, .46, 1.06), (0, .40, .96)], 4), [.045 - .0042 * i for i in range(9)], C['black'], 8)
    for s in (-1, 1):
        tube(curve([(s * .16, -.42, .18), (s * .42, -.52, .22), (s * .46, -.80, .22)], 5), .055, C['scorp'], 10); ball((s * .45, -.92, .22), (.12, .17, .10), C['scorp'], 18)
        tube(curve([(s * .52, -1.02, .22), (s * .54, -1.20, .22), (s * .44, -1.32, .22)], 4), [.05 - .0045 * i for i in range(9)], C['scorp2'], 8); tube(curve([(s * .38, -1.02, .22), (s * .33, -1.16, .22), (s * .40, -1.29, .22)], 4), [.04 - .0036 * i for i in range(9)], C['scorp2'], 8); ball((s * .06, -.47, .29), .03, C['black'], 10)
    legs(((-.30, -28), (-.12, -8), (.06, 14), (.24, 34)), .22, .42, 'scorp2', .18)
def oillamp():
    lathe([(.01, .0), (.22, 0), (.23, .04), (.16, .07), (.26, .12), (.44, .22), (.47, .32), (.40, .42), (.24, .47), (.14, .47), (.13, .43), (.01, .42)], C['lampc'], 34, colf=lambda v: C['lampc2'] if .27 < v[2] < .32 or v[2] < .05 else C['lampc'])
    tube(curve([(-.36, 0, .30), (-.60, 0, .32), (-.82, 0, .42)], 6), [(.16 - .005 * i, .12 - .003 * i) for i in range(13)], C['lampc'], 16); ball((-.83, 0, .46), (.10, .08, .035), C['black'], 14); tube(curve([(.38, 0, .38), (.66, 0, .52), (.70, 0, .26), (.42, 0, .20)], 5), .042, C['lampc'], 10); ball((.60, 0, .52), (.09, .06, .03), C['lampc2'], 12)
    for i in range(10): a = i * pi / 5; ball((.31 * math.cos(a), .31 * math.sin(a), .455), .026, C['lampc2'], 8)
def raptorclaw():
    P = curve([(-.42, 0, .20), (-.28, 0, .56), (.04, 0, .78), (.40, 0, .70), (.66, 0, .34)], 8); m = len(P); tube(P, [(.20 * (1 - i / m) ** .75 + .006, .13 * (1 - i / m) ** .75 + .005) for i in range(m)], C['claw'], 20, up=(0, 1, 0)); ball((-.43, 0, .19), (.22, .16, .20), C['claw2'], 20, .12, 4, 2); ball((-.56, 0, .12), (.13, .13, .11), C['claw2'], 16, .14, 4, 5)
    tube([tuple(p + Vector((0, -.115 * (1 - i / m) ** .75, .0))) for i, p in enumerate(P)][2:-3], .012, C['claw2'], 6); ball((.05, .06, .03), (.62, .36, .05), C['rock'], 20, .12, 3, 4); tube([(.30, .02, .02), (.32, .02, .66)], .028, C['ivory2'], 8)

# ------------------------------------------------------------------ jungle
def flower5(c, s, tilt, turn):
    with at(T(*c), R(turn), R(tilt, 'X'), S(s)):
        for a, l, w in ((90, .34, .13), (210, .34, .12), (330, .34, .12)): a = math.radians(a); d = (math.cos(a), math.sin(a)); leafy([(0, 0, 0), (d[0] * l * .5, d[1] * l * .5, .03), (d[0] * l, d[1] * l, -.02)], w, C['orch2'])
        for a in (12, 168): a = math.radians(a); d = (math.cos(a), math.sin(a)); leafy([(0, 0, .02), (d[0] * .19, d[1] * .19, .06), (d[0] * .36, d[1] * .36, .0)], .20, C['orch'])
        ball((0, -.07, .06), (.08, .10, .05), C['orch'], 14); ball((0, .0, .08), (.045, .045, .05), C['orchc'], 12); leafy([(0, -.08, .07), (0, -.17, .08), (0, -.23, .02)], .075, C['orchc'])
def orchid():
    for a, l, t in ((200, .62, .12), (340, .58, .16), (95, .42, .22), (270, .40, .10)): a = math.radians(a); d = (math.cos(a), math.sin(a)); leafy([(0, 0, .02), (d[0] * l * .55, d[1] * l * .55, .20 + t), (d[0] * l, d[1] * l, .06 + t)], .13, C['leaf'])
    P = curve([(0, 0, 0), (-.05, .02, .50), (.05, 0, .98), (.38, -.06, 1.24), (.62, -.10, 1.16)], 6); tube(P, .022, C['leaf2'], 8)
    for i, s in ((10, .92), (14, 1.0), (18, .95), (22, .75)): p = P[i]; q = p + Vector((0, -.12, -.02)); tube([p, q], .014, C['leaf2'], 6); flower5(tuple(q), s, 78, 12)
    ball(tuple(P[-1]), (.05, .05, .065), C['orch'], 12)
def hercules():
    for s in (-1, 1): ball((s * .13, .26, .24), (.30, .52, .27), C['herc2'], 28, colf=lambda v: C['herc'] if (math.sin(v[0] * 17 + v[1] * 11) + math.sin(v[1] * 19 - v[0] * 5)) > 1.35 or abs(v[0]) < .02 and s > 0 else C['herc2'])
    ball((0, -.27, .27), (.34, .24, .25), C['herc'], 24); ball((0, -.50, .20), (.18, .14, .13), C['herc'], 18)
    P = curve([(0, -.32, .46), (0, -.66, .66), (0, -1.02, .64), (0, -1.28, .46)], 6); tube(P, [.095 - .0042 * i for i in range(len(P))], C['herc'], 12); tube([(0, -.86, .62), (0, -.90, .52)], [.03, .012], C['herc'], 8); Q = curve([(0, -.55, .20), (0, -.80, .22), (0, -1.02, .40)], 6); tube(Q, [.07 - .0042 * i for i in range(len(Q))], C['herc'], 12)
    for s in (-1, 1): ball((s * .15, -.53, .23), .035, C['black'], 10)
    legs(((-.24, -34), (.10, 6), (.40, 38)), .36, .44, 'herc', .16)
def jade():  # a small seated figure
    box((0, .02, .07), (.72, .56, .14), C['jade']); ball((0, .04, .40), (.27, .21, .30), C['jade'], 24); ball((0, -.02, .86), (.24, .20, .25), C['jade'], 26); ball((0, -.13, .90), (.17, .10, .09), C['jade2'], 16)
    for s in (-1, 1):
        ball((s * .20, -.18, .24), (.13, .24, .11), C['jade'], 18); ball((s * .16, -.38, .19), (.09, .09, .055), C['jade2'], 14); tube(curve([(s * .25, .02, .56), (s * .36, -.08, .42), (s * .16, -.22, .40)], 5), .068, C['jade'], 12); ball((s * .13, -.245, .41), (.07, .05, .055), C['jade2'], 12)
        ball((s * .085, -.205, .89), (.045, .025, .028), C['black'], 12); ball((s * .25, -.02, .80), (.045, .05, .09), C['jade2'], 14); ball((s * .25, -.02, .70), .04, C['gold'], 12)
    ball((0, -.225, .81), (.04, .04, .05), C['jade'], 12); tube(curve([(-.08, -.19, .735), (0, -.205, .72), (.08, -.19, .735)], 4), .014, C['black'], 6)
    for i, (r, z) in enumerate(((.25, 1.03), (.21, 1.11), (.15, 1.18))): lathe([(.01, z), (r, z), (r + .01, z + .035), (r, z + .07), (.01, z + .07)], C['jade2'] if i % 2 else C['jade'], 24)
    for a in (-34, 0, 34):
        with at(T(0, .0, 1.12), R(a, 'Y')): leafy([(0, .05, .06), (0, .06, .22), (0, .04, .36)], .075, C['jade2'], (0, -1, 0))
def dartfrog():
    ball((0, .10, .28), (.27, .40, .22), C['frog'], 30, colf=lambda v: C['frog2'] if math.sin(v[0] * 15 + 1) + math.sin(v[1] * 13) + math.sin((v[0] + v[1]) * 9) > 1.15 else C['frog']); ball((0, -.28, .36), (.23, .22, .17), C['frog'], 26, colf=lambda v: C['frog2'] if math.sin(v[0] * 14) + math.sin(v[1] * 12 + 2) > 1.15 else C['frog'])
    tube(curve([(-.17, -.42, .30), (0, -.49, .295), (.17, -.42, .30)], 5), .010, C['frog2'], 6)
    for s in (-1, 1):
        ball((s * .15, -.33, .49), .075, C['black'], 16); ball((s * .165, -.375, .515), .018, C['white'], 8)
        tube(curve([(s * .18, -.16, .24), (s * .34, -.24, .20), (s * .30, -.40, .04)], 5), .052, C['frogt'], 10); tube(curve([(s * .18, .34, .22), (s * .46, .22, .24), (s * .44, .46, .10), (s * .42, .30, .04)], 5), [.085 - .003 * i for i in range(16)], C['frogt'], 12)
        for x, y, a0 in ((.30, -.42, -90), (.42, .27, -60)):
            for k in (-34, 0, 34): a = math.radians(a0 + k + (0 if s > 0 else 0)); q = (s * (x + .13 * math.cos(a)), y + .13 * math.sin(a), .022); tube([(s * x, y, .035), q], .018, C['frogt'], 6); ball(q, (.032, .032, .02), C['frog2'], 8)

# ------------------------------------------------------------------ snow
def edelweiss():
    for x, y, h, s in ((0, 0, .72, 1.0), (-.30, .08, .50, .72), (.30, -.05, .44, .66)):
        tube(curve([(x * .3, y * .3, 0), (x * .8, y, h * .5), (x, y, h)], 5), .024, C['edelg'], 8); leafy([(x * .5, y * .5, h * .25), (x * .5 + .13, y - .05, h * .42), (x * .5 + .26, y - .08, h * .40)], .055, C['edelg']); leafy([(x * .5, y * .5, h * .18), (x * .5 - .14, y - .02, h * .33), (x * .5 - .26, y - .04, h * .28)], .055, C['edelg'])
        with at(T(x, y, h), R(48, 'X'), S(s)):
            for ring, (n, l, w, z) in enumerate(((8, .34, .075, 0), (7, .25, .065, .03))):
                for i in range(n): a = 2 * pi * (i + ring * .4) / n; d = (math.cos(a), math.sin(a)); l2 = l * (1 if i % 2 else .82); leafy([(d[0] * .04, d[1] * .04, z), (d[0] * l2 * .6, d[1] * l2 * .6, z + .03), (d[0] * l2, d[1] * l2, z)], w, C['edel'] if ring else C['edel2'])
            for i in range(6): a = i * pi / 3; r = .055 if i else 0; ball((r * math.cos(a), r * math.sin(a), .055), (.036, .036, .034), C['edely'], 10)
def tusk():
    P = curve([(-.62, .05, .16), (-.30, .05, .16), (.16, 0, .30), (.52, -.05, .66), (.56, -.10, 1.10), (.36, -.12, 1.36)], 7); m = len(P); tube(P, [.155 * (1 - (i / m) ** 1.6) + .012 for i in range(m)], C['ivory'], 20, colf=lambda v: C['ivory2'] if v[0] < -.42 else C['ivory']); ball((-.64, .05, .16), (.05, .135, .135), C['ivory2'], 16)
    ball((-.10, .06, .05), (.46, .26, .07), C['rock'], 20, .14, 3, 6)
def char_():
    body(1.2, .27, .62, lambda v: C['charr2'] if v[2] < -.08 else C['charr3'] if math.sin(v[0] * 31) + math.sin(v[2] * 43 + v[0] * 9) > 1.25 and v[2] > -.04 else C['charr'], .66)
    prism([(.70, .02), (1.06, -.34), (.96, 0), (1.06, .34)], .035, C['charr']); prism([(-.14, .24), (-.04, .46), (.22, .30), (.24, .18)], .03, C['charr']); prism([(.44, .16), (.52, .28), (.58, .13)], .025, C['charr2']); prism([(.24, -.20), (.36, -.40), (.50, -.14)], .03, C['charr2']); sidefin(-.30, -.10, 'charr2', .9, .17); eyes(-.63, .05, .115, .062)
def skate():
    with at(T(.0, 0, .30)):
        prism([(-.46, 0), (.38, 0), (.42, .16), (.30, .30), (.24, .72), (-.02, .76), (-.06, .40), (-.40, .26), (-.50, .12)], .24, C['skateb']); ball((-.30, 0, .13), (.24, .135, .14), C['skateb'], 20); ball((.20, 0, .14), (.22, .13, .16), C['skateb'], 20); ball((.11, 0, .74), (.15, .125, .05), C['lace'], 16)
        for i in range(6):
            t = i / 5; x = -.22 + .17 * t; z = .31 + .36 * t; tube([(x - .02, -.13, z), (x + .015, 0, z + .025), (x - .02, .13, z + .03)], .017, C['lace'], 6)
        box((-.02, 0, -.03), (.84, .16, .05), C['walnut'])
    for x in (-.30, .24): tube([(x, 0, .08), (x, 0, .27)], .03, C['skatel'], 8)
    prism([(-.62, .13), (-.70, .20), (-.68, .10), (-.56, .02), (.48, .02), (.50, .09), (-.52, .09)], .03, C['skatel'])

# ------------------------------------------------------------------ volcano
def obsidian():
    ball((0, .06, .22), (.55, .40, .24), C['obsid'], 12, .3, 2.1, 8, smooth=False)
    for i, (x, y, h, r, tx, ty) in enumerate(((0, 0, .92, .24, 6, 6), (-.30, -.06, .66, .20, 8, -20), (.30, .02, .70, .20, -4, 24), (.06, -.28, .44, .16, 28, 4))):
        with at(T(x, y, .10), R(ty, 'Y'), R(tx, 'X'), R(i * 37)): V = [(r * math.cos(k * 2 * pi / 5) * q, r * .7 * math.sin(k * 2 * pi / 5) * q, z) for z, q in ((0, 1), (h * .6, .86)) for k in range(5)] + [(r * .2, 0, h)]; st.B.add(V, [(k, (k + 1) % 5, 5 + (k + 1) % 5, 5 + k) for k in range(5)] + [(5 + k, 5 + (k + 1) % 5, 10) for k in range(5)], np.array([C['obsid'] if k % 2 else C['obsid2'] for k in range(10)]), None, False)
def sulfur():
    ball((0, 0, .18), (.62, .48, .24), C['rock'], 18, .2, 2.4, 12, smooth=False); rnd = random.Random(9)
    for i in range(22): a = i * 2.39996; r = .10 * math.sqrt(i); crystal(r * math.cos(a), r * math.sin(a) * .85, rnd.uniform(.20, .40) * (1.35 - .035 * i), rnd.uniform(.07, .12), -r * 55 * math.sin(a), r * 55 * math.cos(a), C['sulf'], C['sulf2'], .28 - r * .18, i * 31)
def salamander():
    pat = lambda v: C['sala2'] if math.sin(v[0] * 13 + 1) + math.sin(v[1] * 11 + .5) > .95 else C['sala']
    P = curve([(.10, -.62, .20), (-.04, -.30, .22), (.04, .06, .22), (-.02, .40, .18), (.26, .74, .12), (.62, .72, .07)], 7); m = len(P); tube(P, [((.15 if i < m * .55 else .15 * (1 - (i / m - .55) / .47)) + .012, (.125 if i < m * .55 else .125 * (1 - (i / m - .55) / .47)) + .012) for i in range(m)], C['sala'], 20, colf=pat); ball((.13, -.72, .22), (.17, .21, .115), C['sala'], 24, colf=pat)
    for s in (-1, 1): ball((.13 + s * .10, -.80, .30), (.045, .05, .045), C['black'], 12); ball((.13 + s * .115, -.835, .315), .012, C['white'], 6)
    for x, y, s, k in ((.02, -.38, 1, -1), (-.06, -.36, -1, -1), (.02, .30, 1, 1), (-.02, .30, -1, 1)):
        q = (x + s * .36, y + k * .16, .03); tube(curve([(x + s * .08, y, .18), (x + s * .28, y - k * .04, .20), q], 4), .042, C['sala'], 10)
        for a in (-40, -5, 30, 65): b = math.radians(a * k); tube([q, (q[0] + s * .11 * math.cos(b), q[1] + .11 * math.sin(b), .02)], [.022, .012], C['sala2'], 6)

# ------------------------------------------------------------------ the flea market
def typewriter():
    prism_x([(-.42, .0), (.40, .0), (.40, .34), (.10, .44), (-.10, .26), (-.42, .12)], 1.0, 'enamel'); box((0, .0, .02), (1.08, .90, .05), C['black'])
    for r in range(4):
        for k in range(9): x = -.38 + .095 * k + .02 * (r % 2); y = -.36 + .085 * r; z = .185 + .052 * r; tube([(x, y, z - .05), (x, y, z)], .012, C['steel'], 5); lathe_at((x, y, z), .034, .018, 'keycap')
    box((0, -.44, .16), (.52, .05, .03), C['keycap'])
    with at(T(0, .22, .56), R(90, 'Y')): lathe([(.01, -.60), (.085, -.60), (.085, .60), (.01, .60)], C['black'], 24); [lathe([(.01, z), (.07, z), (.075, z + .05), (.01, z + .05)], C['brassy'], 18) for z in (-.68, .63)]
    with at(T(0, .27, .62), R(-10, 'X')): box((0, 0, .26), (.70, .012, .60), C['paperw']); [box((-.04 + (.05 if i == 4 else 0), -.009, .46 - i * .075), (.52 - (.12 if i == 4 else 0), .004, .014), C['keyrim']) for i in range(5)]
    for s in (-1, 1): lathe_at((s * .22, .12, .42), .125, .05, 'black'); lathe_at((s * .22, .12, .47), .04, .012, 'brassy')
    for i in range(11): a = math.radians(-60 + 12 * i); tube([(.09 * math.sin(a), .0, .36), (.20 * math.sin(a), .10, .36 + .10 * math.cos(a))], .008, C['steel'], 5)
def prism_x(P, w, k):  # a profile in y and z, w wide
    with at(R(90)): prism([(y, z) for y, z in P], w, C[k])
def lathe_at(p, r, h, k):
    with at(T(*p)): lathe([(.005, 0), (r, 0), (r, h * .7), (r * .9, h), (.005, h)], C[k], 16)
def gramophone():
    box((0, .05, .16), (.86, .80, .28), C['walnut']); box((0, .05, .03), (.96, .90, .06), C['walnut']); box((0, .05, .31), (.92, .86, .04), C['walnut']); lathe_at((-.02, -.02, .33), .33, .025, 'felt'); lathe_at((-.02, -.02, .355), .31, .012, 'black'); lathe_at((-.02, -.02, .367), .10, .004, 'redb'); lathe_at((-.02, -.02, .37), .015, .04, 'steel')
    for r in (.16, .20, .24, .28): lathe_ring2((-.02, -.02, .368), r, .003, 'keyrim')
    tube(curve([(.30, .36, .34), (.30, .40, .56), (.12, .44, .74), (-.02, .30, .86)], 6), .035, C['horn2'], 10); tube(curve([(.30, .36, .50), (.30, .16, .52), (.16, .02, .47)], 5), .02, C['steel'], 8); lathe_at((.16, .02, .40), .055, .05, 'steel'); tube(curve([(.46, .10, .18), (.60, .10, .18), (.60, .10, .06), (.70, .10, .06)], 4), .018, C['steel'], 8)
    with at(T(-.02, .30, .86), R(28), R(66, 'X')):
        n = 12
        def f(u, v): a = u * 2 * pi; r = .035 + .50 * v ** 2.4 * (1 + .06 * v * math.cos(n * a)); return (r * math.cos(a), r * math.sin(a), .66 * v)
        grid(f, 72, 16, C['horn'], True, lambda u, v: C['horn'] if int(u * n * 2) % 2 else C['horn2']); grid(lambda u, v: (lambda p: (p[0] * .985, p[1] * .985, p[2] + .012))(f(1 - u, v)), 72, 16, C['horn'], True, lambda u, v: C['horn2'] if v < .6 else C['horn'])
def bust():
    box((0, .02, .07), (.46, .40, .14), C['marble2']); lathe([(.01, .14), (.17, .14), (.11, .20), (.10, .28), (.01, .29)], C['marble2'], 26); ball((0, .04, .44), (.44, .23, .20), C['marble'], 30); ball((0, -.02, .40), (.24, .20, .17), C['marble'], 24); tube(curve([(0, .05, .54), (0, .03, .70), (0, .0, .84)], 4), .115, C['marble'], 20)
    ball((0, -.01, 1.02), (.195, .235, .27), C['marble'], 34); ball((0, -.06, .86), (.13, .15, .10), C['marble'], 20); tube(curve([(0, -.225, 1.09), (0, -.29, .98), (0, -.245, .955)], 4), [.028, .030, .032, .036, .040, .042, .040, .036, .03], C['marble'], 10)
    for s in (-1, 1): ball((s * .083, -.205, 1.055), (.046, .03, .024), C['marble2'], 14); tube(curve([(s * .03, -.228, 1.10), (s * .09, -.225, 1.125), (s * .15, -.175, 1.10)], 4), .016, C['marble'], 8); ball((s * .195, .01, 1.02), (.03, .055, .075), C['marble'], 14)
    ball((0, -.215, .895), (.062, .03, .018), C['marble'], 14); ball((0, -.205, .868), (.055, .03, .018), C['marble'], 14); rnd = random.Random(2)
    for i in range(70):
        z = 1 - i / 70 * 1.05; r = math.sqrt(max(0, 1 - z * z)); a = i * 2.39996; d = (r * math.cos(a), r * math.sin(a))
        if d[1] < -.50 and z < .62: continue
        ball((d[0] * .20, d[1] * .235 + .005, 1.05 + z * .255), (.052, .052, .046), C['marble'], 10, .1, 6, i)
    for s in (-1, 1): tube(curve([(s * .40, -.02, .46), (s * .18, -.22, .42), (-s * .02, -.24, .30)], 5), .028, C['marble2'], 8)

# ------------------------------------------------------------------ under water
def pearl():
    for s, tilt in ((1, 0), (-1, 58)):
        with at(T(0, .34, .16), R(-tilt, 'X'), T(0, -.34, 0)):
            grid(lambda u, v: (.62 * v * math.cos(u * 2 * pi) * (1 + .04 * math.sin(u * 40)), .46 * v * math.sin(u * 2 * pi) * (1 + .04 * math.sin(u * 40)), s * -.17 * (1 - v ** 2) + .02 * math.sin(u * 38) * v), 60, 10, C['oyst'], True); grid(lambda u, v: (.60 * v * math.cos(-u * 2 * pi) * (1 + .04 * math.sin(-u * 40)), .445 * v * math.sin(-u * 2 * pi) * (1 + .04 * math.sin(-u * 40)), s * -.14 * (1 - v ** 2) + .02 * math.sin(-u * 38) * v), 60, 10, C['oyst2'], True)
    ball((0, .0, .16), (.40, .28, .07), C['oyst2'], 20, .08, 4, 3); ball((-.02, -.05, .30), .145, C['pearlc'], 26)
def seahorse():
    P = curve([(-.10, 0, 1.18), (.14, 0, 1.12), (.12, 0, .86), (-.10, 0, .66), (-.02, 0, .40), (.16, 0, .24), (.10, 0, .08), (-.04, 0, .10), (-.02, 0, .22)], 6); P = [Vector(p) for p in P]; m = len(P); w = [np.interp(i / m, [0, .14, .30, .42, .55, .75, 1], [.10, .12, .13, .19, .14, .07, .025]) for i in range(m)]; tube(P, [(a, a * .72) for a in w], C['shorse'], 16, colf=None, up=(0, 1, 0))
    for i in range(6, m - 3, 2): p = P[i]; r = w[i]; t = (P[i + 1] - P[i - 1]).normalized(); tube([p - t * .012, p + t * .012], [(r * 1.09, r * .80)] * 2, C['shorse2'], 16, up=(0, 1, 0)); q = t.cross(Vector((0, 1, 0))).normalized(); ball(tuple(p - q * r * 1.08), .026, C['shorse2'], 8)
    ball((-.10, 0, 1.18), (.15, .12, .13), C['shorse'], 22); tube(curve([(-.20, 0, 1.15), (-.36, 0, 1.08), (-.50, 0, 1.05)], 5), [.06, .055, .048, .043, .04, .038, .037, .037, .038, .044, .052], C['shorse'], 12)
    for s in (-1, 1): ball((-.15, s * .105, 1.21), (.042, .025, .042), C['black'], 12)
    for a, l in ((-14, .15), (8, .18), (32, .13)): a = math.radians(a); tube([(-.06 + .11 * math.sin(a), 0, 1.24 + .04 * math.cos(a)), (-.06 + (l + .11) * math.sin(a), 0, 1.24 + (l + .03) * math.cos(a))], [.035, .012], C['shorse2'], 8)
    prism([(.12, .76), (.30, .84), (.34, .72), (.28, .60), (.08, .60)], .025, C['shorse2'])
def coral():
    rnd = random.Random(4); ball((0, 0, .06), (.40, .32, .10), C['rock'], 18, .16, 3, 3)
    def grow(p, d, l, r, n):
        e = p + d * l; tube([p - d * r * .5, p + d * l * .5 + Vector((rnd.uniform(-.02, .02), 0, 0)), e], [r, r * .9, r * .8], C['corr'], 9); ball(tuple(e), r * .86, C['corr2'] if not n else C['corr'], 10)
        if n:
            for k in range(3 if n > 1 else 2): a = rnd.uniform(-.75, .75); b = rnd.uniform(-.45, .45); g = (d + Vector((a, b, .25))).normalized(); grow(e, g, l * rnd.uniform(.70, .86), r * .78, n - 1)
    for x in (-.14, .02, .16): grow(Vector((x, 0, .06)), Vector((x * 2.2, rnd.uniform(-.2, .2), 1)).normalized(), .33, .072, 3)
def shipbell():
    lathe([(.40, .16), (.455, .16), (.47, .20), (.40, .32), (.33, .50), (.29, .72), (.25, .84), (.14, .91), (.05, .93), (.01, .93)], C['bellb'], 40, colf=lambda v: C['bellp'] if math.sin(v[0] * 9 + 2) + math.sin(v[1] * 8) + math.sin(v[2] * 11) > 1.25 else C['bellb']); lathe([(.01, .88), (.22, .82), (.26, .70), (.30, .48), (.37, .30), (.42, .165)], C['bellp'], 34)
    for z, r in ((.36, .385), (.40, .372), (.76, .284)): lathe_ring2((0, 0, z), r, .012, 'bellb')
    with at(T(0, 0, .99), R(90, 'X')): lathe_ring2((0, 0, 0), .075, .028, 'bellb')
    tube([(0, 0, .80), (0, 0, .24)], .016, C['steel2'], 8); ball((0, 0, .20), .062, C['steel2'], 14); lathe([(.01, 0), (.30, 0), (.30, .06), (.10, .10), (.01, .10)], C['walnut'], 28); box((0, .0, 1.10), (.80, .10, .08), C['walnut'])
    for s in (-1, 1): tube([(s * .36, .0, .03), (s * .36, 0, 1.10)], .035, C['walnut'], 10)
    box((0, 0, .03), (.90, .34, .06), C['walnut'])
def sextant():
    with at(T(0, 0, .12), R(-14, 'X')):
        arc = [(.62 * math.sin(a), 0, .70 - .62 * math.cos(a)) for a in np.linspace(-.62, .62, 17)]; tube(arc, [(.045, .02)] * 17, C['brassy'], 10, up=(0, 1, 0)); tube([(-.36, 0, .20), (0, 0, .76)], .026, C['brassy'], 10); tube([(.36, 0, .20), (0, 0, .76)], .026, C['brassy'], 10); tube([(-.22, 0, .42), (.22, 0, .42)], .02, C['brassy'], 8)
        for i in range(25): a = -.60 + .05 * i; r = .60 if i % 5 else .57; tube([(r * math.sin(a), -.025, .70 - r * math.cos(a)), (.64 * math.sin(a), -.025, .70 - .64 * math.cos(a))], .004, C['black'], 4)
        tube([(0, -.05, .78), (.17, -.05, .10)], [(.03, .012)] * 2, C['steel'], 8); ball((.17, -.06, .10), (.06, .03, .05), C['brassy'], 14); ball((0, -.03, .77), (.07, .05, .07), C['brassy'], 16); box((0, -.09, .86), (.14, .02, .16), C['glass']); box((-.24, -.05, .52), (.10, .02, .13), C['glass'])
        with at(T(.30, -.06, .54), R(90, 'Y')): lathe([(.01, -.22), (.05, -.22), (.052, .06), (.038, .07), (.038, .20), (.05, .21), (.05, .26), (.01, .26)], C['brassy'], 20)
        tube([(.12, .03, .30), (.12, .12, .34), (.12, .12, .52), (.12, .03, .56)], .024, C['walnut'], 8)
    box((0, .06, .03), (.90, .42, .06), C['walnut']); [tube([(s * .30, .06, .05), (s * .30, .03, .22)], .02, C['brassy'], 8) for s in (-1, 1)]

# ------------------------------------------------------------------ what lies under the sand
def ring():
    with at(T(0, 0, .42), R(90, 'X')): lathe_ring2((0, 0, 0), .40, .060, 'ringm')
    lathe([(.05, .82), (.16, .90), (.17, .95), (.10, .95)], C['ringm'], 16); V = [(.17 * math.cos(k * pi / 4 + pi / 8), .17 * math.sin(k * pi / 4 + pi / 8), .97) for k in range(8)] + [(.10 * math.cos(k * pi / 4 + pi / 8), .10 * math.sin(k * pi / 4 + pi / 8), 1.07) for k in range(8)] + [(0, 0, .80)]
    st.B.add(V, [(k, (k + 1) % 8, 8 + (k + 1) % 8, 8 + k) for k in range(8)] + [tuple(range(8, 16))] + [((k + 1) % 8, k, 16) for k in range(8)], np.array([C['ruby'] * (1 if k % 2 else 1.5) for k in range(17)]).clip(0, 1), None, False)
    for k in range(4): a = k * pi / 2; tube([(.14 * math.cos(a), .14 * math.sin(a), .88), (.165 * math.cos(a), .165 * math.sin(a), 1.0)], .02, C['ringm'], 6)
def oldkey():
    with at(R(-10, 'Y')):
        tube([(-.16, 0, .30), (.62, 0, .30)], .048, C['keym'], 14); [lathe_x(x, .072, .035, 'keym2') for x in (-.14, -.04, .52)]
        for a in (90, 210, 330): a = math.radians(a); tube([(-.40 + .13 * math.cos(a) + .13 * math.cos(b), 0, .30 + .13 * math.sin(a) + .13 * math.sin(b)) for b in np.linspace(0, 2 * pi, 19)], .034, C['keym'], 8)
        box((.50, 0, .16), (.15, .05, .24), C['keym']); box((.53, 0, .13), (.05, .06, .07), C['keym2']); box((.36, 0, .19), (.08, .05, .18), C['keym'])
def lathe_x(x, r, w, k):
    with at(T(x, 0, .30), R(90, 'Y')): lathe([(.01, 0), (r, 0), (r, w), (.01, w)], C[k], 16)
def toysoldier():
    box((0, 0, .03), (.46, .34, .06), C['leaf']); [tube([(s * .075, 0, .06), (s * .070, 0, .46)], [.062, .070], C['soldb'], 12) for s in (-1, 1)]; [ball((s * .078, -.04, .08), (.065, .10, .05), C['black'], 12) for s in (-1, 1)]
    lathe([(.01, .42), (.15, .43), (.155, .50), (.17, .70), (.13, .80), (.05, .82)], C['soldr'], 20); lathe_ring2((0, 0, .49), .155, .018, 'white'); tube([(-.14, -.09, .78), (.12, -.145, .50)], .018, C['white'], 6); tube([(.14, -.09, .78), (-.12, -.145, .50)], .018, C['white'], 6)
    ball((0, 0, .92), (.105, .105, .12), C['soldk'], 20); lathe([(.112, .96), (.118, 1.0), (.135, 1.22), (.11, 1.28), (.01, 1.29)], C['black'], 20); lathe_ring2((0, 0, .975), .112, .012, 'coin'); ball((0, -.125, 1.12), (.03, .015, .04), C['coin'], 10); tube(curve([(-.045, -.105, .89), (0, -.115, .90), (.045, -.105, .89)], 3), .012, C['seed'], 6); [ball((s * .04, -.10, .94), .012, C['black'], 6) for s in (-1, 1)]
    tube(curve([(-.17, 0, .74), (-.22, -.02, .58), (-.17, -.12, .52)], 4), .046, C['soldr'], 10); ball((-.165, -.14, .52), .042, C['white'], 10); tube(curve([(.17, 0, .74), (.22, -.01, .58), (.21, -.05, .44)], 4), .046, C['soldr'], 10); ball((.21, -.06, .41), .042, C['white'], 10)
    tube([(-.16, -.16, .30), (-.18, -.15, 1.22)], .018, C['walnut'], 8); tube([(-.18, -.15, 1.22), (-.182, -.15, 1.42)], .008, C['steel'], 6); [ball((s * .15, 0, .78), (.06, .06, .03), C['coin'], 12) for s in (-1, 1)]
def medal():
    with at(R(-12, 'X')):
        for s, c in ((-1, 'medalr'), (0, 'medalw'), (1, 'medalr')): prism([(s * .11 - .055, .60), (s * .11 + .055, .60), (s * .11 + .055, 1.12), (s * .11 - .055, 1.12)], .03, C[c])
        prism([(-.165, .60), (.165, .60), (0, .46)], .03, C['medalr']); box((0, 0, 1.14), (.40, .06, .06), C['medalg'])
        with at(T(0, 0, .28), R(90, 'X')):
            for i in range(8): a = i * pi / 4; d = Vector((math.cos(a), math.sin(a), 0)); n = Vector((-d.y, d.x, 0)); l = .33 if i % 2 == 0 else .25; st.B.add([tuple(d * .05 - n * .085), tuple(d * l), tuple(d * .05 + n * .085), (0, 0, .055), (0, 0, -.03)], [(0, 1, 3), (1, 2, 3), (1, 0, 4), (2, 1, 4)], C['medalg'], None, False)
            lathe([(.01, .06), (.115, .055), (.13, .04), (.13, .02), (.01, .02)], C['medalw'], 24); lathe_ring2((0, 0, .055), .122, .012, 'medalg'); V = [((.085 if k % 2 == 0 else .036) * math.sin(k * pi / 5), (.085 if k % 2 == 0 else .036) * math.cos(k * pi / 5), .075) for k in range(10)]; st.B.add(V + [(0, 0, .085)], [((k + 1) % 10, k, 10) for k in range(10)], C['medalr'], None, False)
        with at(T(0, 0, .56), R(90, 'X')): lathe_ring2((0, 0, 0), .05, .014, 'medalg')

# ------------------------------------------------------------------ the two new tools. Held along -y, the fist closes round the origin
def detector():
    tube([(0, .34, .02), (0, .05, 0), (0, -.80, -.02), (0, -.86, -.026)], .014, C['steel'], 10); tube([(0, .055, .0), (0, -.055, .0)], .021, C['grip'], 12); box((0, .13, .055), (.10, .15, .075), C['detb']); box((0, .115, .096), (.07, .07, .008), C['detb2']); ball((.03, .17, .10), (.012, .012, .010), C['redb'], 8)
    grid(lambda u, v: (.075 * math.cos(-.35 - (pi - .7) * u), .27 + .10 * v, .055 + .075 * math.sin(-.35 - (pi - .7) * u)), 13, 3, C['detb2'], thick=(0, 0, -.012)); tube([(.004 + .016 * math.cos(a * .9), .10 - a * .042, .016 * math.sin(a * .9)) for a in range(22)], .005, C['black'], 5)
    with at(T(0, -.86, -.03), R(-43, 'X')): lathe([(.09, -.014), (.15, -.014), (.158, 0), (.15, .014), (.09, .014), (.082, 0), (.09, -.014)], C['detb'], 34); box((0, 0, 0), (.20, .035, .014), C['detb2']); ball((0, 0, .012), (.03, .03, .02), C['detb2'], 12)
def dartgun():
    tube([(0, -.02, .055), (0, -.62, .055)], .016, C['rifl'], 14); tube([(0, -.60, .055), (0, -.66, .055)], .021, C['rifl'], 14); box((0, -.02, .045), (.045, .26, .055), C['rifl']); tube(curve([(0, -.38, .028), (0, -.16, .022), (0, .06, .010)], 5), [(.024, .020)] * 11, C['riflw'], 12)
    prism_x([(.06, .055), (.14, .035), (.42, .035), (.44, .0), (.42, -.10), (.36, -.10), (.16, -.022), (.05, -.012)], .036, 'riflw'); box((0, .43, -.03), (.040, .02, .15), C['black']); tube(curve([(0, .02, .018), (0, .01, -.030), (0, .06, -.034), (0, .08, .010)], 4), .005, C['rifl'], 6); tube([(0, .045, .016), (0, .038, -.020)], .005, C['coin'], 6)
    with at(T(0, -.03, .115), R(90, 'X')): lathe([(.006, -.13), (.021, -.13), (.021, -.08), (.014, -.06), (.014, .08), (.019, .10), (.019, .15), (.006, .15)], C['black'], 18)
    for y in (-.09, .03): box((0, y, .092), (.014, .02, .03), C['rifl'])
    tube([(0, -.66, .055), (0, -.69, .055)], .008, C['dartp'], 8)

# ------------------------------------------------------------------ more pictures for the menus: vehicles are added by export.py out of places.py
def paw():
    ball((0, 0, .30), (.30, .10, .24), C['fur_fox'], 20); [ball((x, 0, z), (.10, .08, .13), C['fur_fox'], 14) for x, z in ((-.33, .62), (-.12, .78), (.12, .78), (.33, .62))]
def wrench():
    with at(R(38, 'Y')): prism([(-.075, 0), (.075, 0), (.06, .9), (-.06, .9)], .08, C['steel']); [prism([(s * .05, .84), (s * .23, 1.0), (s * .24, 1.24), (s * .12, 1.34), (s * .10, 1.12), (s * .0, 1.04)][::s], .09, C['steel']) for s in (-1, 1)]; ball((0, 0, 0), (.13, .045, .13), C['steel'], 18); ball((0, -.03, 0), (.06, .03, .06), C['black'], 14)
def mapicon():
    for i in range(4):
        x = -.60 + .30 * i; y0, y1 = (0, .12) if i % 2 == 0 else (.12, 0); st.B.add([(x, y0, 0), (x + .30, y1, 0), (x + .30, y1, .84), (x, y0, .84)], [(0, 1, 2, 3), (3, 2, 1, 0)], C['scroll'] if i % 2 else C['paperw'], None, False)
    ball((-.22, .02, .50), (.22, .05, .16), C['leaf2'], 16, .15, 5, 2); ball((.30, .02, .30), (.17, .05, .12), C['leaf2'], 16, .15, 5, 6); tube(curve([(-.16, -.03, .46), (.06, -.04, .22), (.28, -.03, .32)], 5), .018, C['redb'], 6); ball((.28, -.05, .60), (.10, .06, .10), C['redb'], 16); tube([(.28, -.05, .54), (.28, -.03, .33)], [.06, .008], C['redb'], 10)

NEW = [('desertrose', desertrose), ('scorpion', scorpion), ('oillamp', oillamp), ('raptorclaw', raptorclaw), ('orchid', orchid), ('hercules', hercules), ('jade', jade), ('dartfrog', dartfrog), ('edelweiss', edelweiss), ('tusk', tusk), ('char', char_), ('skate', skate), ('obsidian', obsidian), ('sulfur', sulfur), ('salamander', salamander),
    ('typewriter', typewriter), ('gramophone', gramophone), ('bust', bust), ('pearl', pearl), ('seahorse', seahorse), ('coral', coral), ('shipbell', shipbell), ('sextant', sextant), ('ring', ring), ('oldkey', oldkey), ('toysoldier', toysoldier), ('medal', medal)] + [(n, An.stuffed(n)) for n in An.NAMES]
FLATS = dict(scorpion=(24, 0), hercules=(24, 0), dartfrog=(24, 0), salamander=(20, 0), oillamp=(0, 0), skate=(0, 0), **{n: (38, 0) for n in An.NAMES})
def add():
    for n, f in NEW: I.NAMES.append(n); I.ITEMS.append(f)
    I.FLAT.update(FLATS); I.TOOLS.update(det=detector, dart=dartgun); W.KEYS = list(C)
