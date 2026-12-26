# What floats out at sea: five vessels that sail along the horizon and three buoys. All of them look to -y and have the water line at z = 0.
# Where they are and how they move is in src\sea.inc
import math, random
import numpy as np
import styles as st
from styles import C, hexc, T, R, curve
from items import ball, box, tube, lathe, prism, at, grid, kind, lathe_ring2
pi = math.pi
C.update({k: hexc(v) for k, v in dict(hulln='2b3b52', hullg='2e6450', hullr='b43a2c', hullw='f6f1e5', hullb='3f86b4', deckt='c2935a', shipw='f8f6ee', funr='cf3d2b', funk='2a2b31', sailc='fffbee', sailr='c9483a', contr='c8503a', contb='3c78ae', conty='e2a838', contg='4f9a68', mastw='9a6a3c', gearg='8a959c', foamw='e9f6f4', contw='e4edf2', contx='bfcbd2', buoyr='d6382a', buoyg='2b9455', buoyy='f3ad1f', buoyw='f7f3ea', buoyk='34363e').items()})
kind('hulln hullg hullr hullw hullb shipw funr funk buoyr buoyg buoyy buoyw', 'soft', 1.2, 'box', .55); kind('contr contb conty contg contw contx','soft', .9, 'box', .2); kind('deckt mastw', 'wood', 1.4, 'uv', .05); kind('sailc sailr', 'cloth', 1.6, 'box', 0); kind('gearg buoyk', 'soft', .6, 'box', .5); kind('foamw', 'soft', 2.0, 'box', 0)

def hull(L, B, D, low, side, top, sheer=.9, rake=1.6, fine=2.4, stern=.8, deck='deckt'):
    """L long, B half as wide, the deck D above the water. Gives back where the hull is: u from the bow to the stern, v from the keel up"""
    H = 1.1 + D
    def p(u, v):
        w = B * min(1, math.sin(min(1, u * fine + .003) * pi / 2) ** .85) * (1 - (1 - stern) * max(0, (u - .72) / .28) ** 2); up = sheer * (max(0, 1 - u * 1.6) ** 2 + .35 * max(0, (u - .6) / .4) ** 2)
        return (w * (.60 + .40 * min(1, v * 1.5) ** .6), -L / 2 + L * u - rake * max(0, 1 - u * 3.4) * v, -1.1 + (H + up) * v)
    wl = 1.32 / H
    for s in (-1, 1): grid(lambda u, v, s=s: (lambda q: (s * q[0], q[1], q[2]))(p(u if s > 0 else 1 - u, v)), 40, 15, C[side], colf=lambda u, v: C[low] if v < wl else C[top] if v > .90 else C[side])
    grid(lambda u, v: (lambda q: (q[0] * .97 * (2 * v - 1), q[1], q[2]))(p(.012 + .985 * u, .93)), 30, 6, C[deck]); m = [p(1, v) for v in np.linspace(0, 1, 9)]; st.B.add([(q[0], q[1], q[2]) for q in m] + [(-q[0], q[1], q[2]) for q in m[::-1]], [tuple(range(18))], C[side], None, False)
    for s in (-1, 1): tube(curve([(s * p(u, 1)[0], *p(u, 1)[1:]) for u in np.linspace(.0, 1, 12)], 3), .045 + .012 * B, C[top], 7)
    return p
def foam(L, B):  # white water at the bow and along the sides, and two thin streaks behind
    for s in (-1, 1): st.B.add([(s * (B * (.10 + .95 * min(1, u * 2.4) ** .7) + (.05 if k else -.25) + (.10 + .30 * math.sin(pi * min(1, u * 1.1)) if k else 0)), -L * .485 + L * 1.45 * u, .035) for u in np.linspace(0, 1, 26) for k in (0, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(25)], C['foamw'], None, True)
    st.B.add([(x * (1 - .8 * u) * B * .62, L * .49 + L * .42 * u, .03) for u in np.linspace(0, 1, 9) for x in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(8)], C['foamw'], None, True)
def windows(y0, y1, x, z, n, w=.34, h=.32):
    for i in range(n):
        for s in (-1, 1): box((s * x, y0 + (y1 - y0) * (i + .5) / n, z), (.05, w, h), C['winb'])
def funnel(y, z, r, h, k='funr'):
    with at(T(0, y, z), R(-7, 'X')): lathe([(r, 0), (r * .96, h * .72)], C[k], 26); lathe([(r * .97, h * .72), (r * .95, h), (r * .80, h), (r * .78, h * .8)], C['funk'], 26); lathe([(r * 1.03, h * .44), (r * 1.03, h * .60)], C['shipw'], 26)
def lifeboat(x, y, z): ball((x, y, z), (.20, .62, .20), C['hullw'], 16); ball((x, y, z + .06), (.17, .56, .20), C['buoyy'], 14); [tube(curve([(x * .86, y + d, z - .35), (x * .90, y + d, z + .38), (x, y + d, z + .34)], 4), .03, C['gearg'], 6) for d in (-.42, .42)]

def freighter():
    L, B, D = 27, 2.35, 1.35; hull(L, B, D, 'hullr', 'hulln', 'hullw', 1.1, 1.5, deck='gearg'); g = random.Random(5); ks = ('contr', 'contb', 'conty', 'contg', 'contw'); dark = lambda q: C['contx'] if q == 'contw' else C[q] * .83
    for j in range(5):
        y = -7.0 + j * 2.95
        for i in range(3) if j else (1,):  # only one fits between the sides near the bow
            for k in range(g.choice((1, 2, 2, 3)) if j else 1):
                q = g.choice(ks); c = (-1.38 + 1.38 * i, y, D + .55 + k * 1.10); box(c, (1.30, 2.70, 1.04), C[q]); [box((c[0], y + e * 1.352, c[2]), (1.12, .02, .90), dark(q)) for e in (-1, 1)]; [box((c[0] + e * .655, y + t, c[2]), (.02, .10, .92), dark(q)) for e in (-1, 1) for t in (-1.1, -.55, 0, .55, 1.1)]
    box((0, 8.6, D + .9), (3.9, 3.1, 1.9), C['shipw']); box((0, 8.5, D + 2.45), (3.5, 2.6, 1.3), C['shipw']); box((0, 8.2, D + 3.65), (3.9, 1.9, 1.15), C['shipw']); box((0, 8.2, D + 4.28), (4.2, 2.2, .12), C['hullr'])
    [box((-1.55 + .62 * i, 7.23, D + 3.75), (.50, .05, .48), C['winb']) for i in range(6)]; windows(7.4, 9.0, 1.96, D + 3.75, 3, .42, .48); windows(7.4, 9.7, 1.76, D + 2.5, 4); windows(7.2, 10.0, 1.96, D + 1.0, 5); [box((-1.2 + .6 * i, 7.19, D + 2.55), (.34, .05, .34), C['winb']) for i in range(5)]
    funnel(10.6, D + .4, .62, 3.7); tube([(0, 8.4, D + 4.3), (0, 8.4, D + 6.4)], .06, C['gearg'], 8); tube([(-.7, 8.4, D + 5.6), (.7, 8.4, D + 5.6)], .04, C['gearg'], 6); tube([(0, -11.2, D + .3), (0, -11.2, D + 4.6)], [.14, .08], C['conty'], 10); tube([(0, -11.1, D + 1.0), (0, -8.8, D + 4.2)], .06, C['conty'], 8)
def liner():
    L, B, D = 34, 2.3, 1.9; hull(L, B, D, 'hullr', 'hulln', 'hullw', 1.0, 1.4)
    for z, a, b, w in ((0, -9.6, 11.6, 3.9), (1.05, -8.6, 10.2, 3.5), (2.10, -7.6, 7.6, 3.0)):
        box((0, (a + b) / 2, D + .55 + z), (w, b - a, 1.0), C['shipw']); box((0, (a + b) / 2, D + 1.07 + z), (w + .36, b - a + .4, .09), C['deckt']); windows(a + .4, b - .4, w / 2 + .01, D + .62 + z, int((b - a) / .95), .46, .40)
        for s in (-1, 1): tube([(s * (w / 2 + .15), a - .15, D + 1.40 + z), (s * (w / 2 + .15), b + .15, D + 1.40 + z)], .028, C['shipw'], 6)
    box((0, -7.0, D + 3.75), (3.6, 1.7, 1.05), C['shipw']); [box((-1.4 + .56 * i, -7.87, D + 3.85), (.44, .05, .44), C['winb']) for i in range(6)]; box((0, -7.0, D + 4.31), (3.9, 2.0, .10), C['deckt'])
    for y in (-3.4, .6, 4.6): funnel(y, D + 3.0, .74, 3.6)
    for s in (-1, 1): [lifeboat(s * 1.66, y, D + 3.55) for y in (-4.8, -2.6, -.4, 1.8, 4.0, 6.2)]
    for y, h in ((-12.4, 7.6), (12.8, 6.6)): tube([(0, y, D), (0, y + .5, D + h)], [.13, .06], C['mastw'], 10); tube([(0, y + .5, D + h), (0, y + (5.5 if y < 0 else -5.5), D + 3.4)], .022, C['gearg'], 5); tube([(0, y + .5, D + h), (0, -17.6 if y < 0 else 16.6, D + .9)], .022, C['gearg'], 5)
def sail(y, z0, z1, w0, w1, belly, k='sailc'):  # a square one across the ship, full of wind
    grid(lambda u, v: ((2 * u - 1) * (w0 + (w1 - w0) * v) * (1 - .05 * math.sin(pi * v)), y - belly * math.sin(pi * u) ** .8 * math.sin(pi * (.12 + .80 * (1 - v))), z0 + (z1 - z0) * v + .12 * w0 * (1 - v) ** 3 * math.sin(pi * u)), 13, 9, C[k])
def fin(a, b, c, belly, k='sailc'):  # a three cornered one along the ship
    a, b, c = (np.array(q, float) for q in (a, b, c)); grid(lambda u, v: tuple((a + (b - a) * u) * (1 - v) + c * v + np.array((belly * math.sin(pi * u) * (1 - v) * min(1, v * 4 + .25), 0, 0))), 11, 9, C[k])
def tallship():
    L, B, D = 20, 2.05, 1.35; p = hull(L, B, D, 'hullr', 'hullg', 'conty', 1.3, 1.6, 2.6, .72); tube([(0, -10.4, D + .9), (0, -15.4, D + 2.7)], [.17, .07], C['mastw'], 10); box((0, 8.0, D + .75), (2.7, 3.0, 1.0), C['deckt']); windows(6.9, 9.2, 1.37, D + .85, 3, .4, .36); box((0, -1.0, D + .3), (1.4, 2.0, .5), C['deckt'])
    for y, h, w in ((-5.6, 13.2, 2.9), (0.2, 14.6, 3.2), (5.8, 11.4, 2.5)):
        tube([(0, y, 0), (0, y + .25, D + h)], [.21, .07], C['mastw'], 10); t = h - 1.5; z = D + 2.0
        with at(T(0, y, 0), R(48)):  # the yards are braced round, so the sails also show from the side
            for f, k in ((.36, 1.0), (.28, .84), (.21, .66)): tube([(-w * k * 1.05, -.12, z + t * f), (w * k * 1.05, -.12, z + t * f)], .07, C['mastw'], 7); sail(-.16, z + .12, z + t * f - .05, w * k * 1.06, w * k * .90, .85 * k + .15); z += t * f
        for s in (-1, 1): tube([(s * 1.7, y + 2.2, D + .3), (0, y + .25, D + h * .96)], .022, C['buoyk'], 5)  # stays behind the mast, clear of the sails
        prism_flag(y + .25, D + h + .05)
    for a, b in ((-15.2, 9.4), (-13.4, 7.6), (-11.8, 6.0)): fin((0, a, D + 2.6 + (a + 15.2) * -.35), (0, a + 5.2, D + 1.9), (0, -5.75, D + b), .55)
    fin((0, 6.2, D + 2.2), (0, 11.2, D + 2.6), (0, 6.1, D + 8.6), .5); tube([(0, 6.0, D + 2.1), (0, 11.5, D + 2.5)], .08, C['mastw'], 8)
def prism_flag(y, z): st.B.add([(0, y, z), (.10, y + .55, z - .12), (0, y + 1.1, z - .22), (0, y, z - .44)], [(0, 1, 3), (1, 2, 3)], C['sailr'], None, False)
def trawler():
    L, B, D = 9.4, 1.55, .85; hull(L, B, D, 'hullr', 'hullb', 'hullw', .95, .9, 2.0, .86); box((0, -.9, D + .85), (1.8, 2.1, 1.7), C['shipw']); box((0, -.9, D + 1.74), (2.15, 2.5, .10), C['hullr']); [box((-.58 + .58 * i, -1.96, D + 1.25), (.46, .05, .50), C['winb']) for i in range(3)]; windows(-1.8, .1, .91, D + 1.25, 2, .56, .50)
    tube([(0, .5, D), (0, .5, D + 4.6)], [.09, .05], C['conty'], 9); tube([(0, .6, D + .9), (0, 3.9, D + 3.4)], .055, C['conty'], 8); tube([(0, .5, D + 4.5), (0, 3.9, D + 3.4)], .018, C['buoyk'], 5); tube([(0, .5, D + 4.5), (0, -5.1, D + .9)], .018, C['buoyk'], 5); tube([(0, 3.9, D + 3.4), (0, 3.9, D + 1.1)], .018, C['buoyk'], 5)
    ball((0, 3.9, D + .85), (.42, .42, .46), C['contg'], 16, .08, 4, 2); [box((s * .7, 2.0, D + .12), (.6, .8, .42), C['deckt']) for s in (-1, 1)]; funnel(.45, D + 1.7, .17, .9)
    for s in (-1, 1): [(ball((s * (B * .97 + .05), y, D * .55), (.09, .17, .17), C['buoyk'], 12)) for y in (-.8, .8, 2.3)]
def sailboat():
    L, B, D = 6.6, .98, .52; hull(L, B, D, 'hullb', 'hullw', 'hullb', .4, .7, 2.0, .80); ball((0, -.5, D + .05), (.62, 1.35, .42), C['hullw'], 20); windows(-1.0, .3, .56, D + .22, 2, .34, .13); tube([(0, -.75, .3), (0, -.65, D + 8.0)], [.065, .035], C['gearg'], 9); tube([(0, -.70, D + 1.05), (0, 2.95, D + 1.0)], .05, C['gearg'], 8)
    def main(u, v): y = -.66 + (3.5 * (1 - v) ** .85) * u; return (.42 * math.sin(pi * min(1, u * .9 + .05)) * (1 - v * .7), y, D + 1.12 + 6.75 * v)
    grid(main, 11, 21, C['sailc'], colf=lambda u, v: C['sailr'] if .30 < v < .40 or .46 < v < .50 else C['sailc']); fin((0, -3.6, D + .55), (.25, -.55, D + .75), (0, -.72, D + 6.6), .38)
    ball((.30, 1.95, D + .52), (.17, .15, .28), C['sailr'], 14); ball((.30, 1.93, D + .92), .125, C['tan'], 14); ball((.30, 1.93, D + .99), (.14, .14, .075), C['hullw'], 14); tube([(0, 3.1, D - .1), (.02, 2.0, D + .42)], .03, C['mastw'], 7)
    for s in (-1, 1): tube(curve([(.30 + s * .13, 1.92, D + .70), (.30 + s * .17, 1.78, D + .52), (.10 + s * .06, 2.02 + s * .06, D + .43)], 4), .045, C['sailr'], 8); ball((.10 + s * .06, 2.02 + s * .06, D + .43), .05, C['tan'], 8); tube(curve([(.30 + s * .08, 1.93, D + .30), (.30 + s * .09, 1.55, D + .30), (.30 + s * .09, 1.50, D - .04)], 4), .062, C['hulln'], 8)

def tower(k, z0):  # the frame with the lamp
    for i in range(4): a = pi / 4 + i * pi / 2; tube([(.40 * math.cos(a), .40 * math.sin(a), z0), (.15 * math.cos(a), .15 * math.sin(a), 1.62)], .030, C[k], 8)
    lathe_ring2((0, 0, .98), .295, .022, k); lathe([(.20, 1.60), (.22, 1.62), (.22, 1.67), (.01, 1.68)], C[k], 18); lathe([(.105, 1.67), (.115, 1.72), (.115, 1.86), (.09, 1.90)], C['winb'], 16); lathe([(.13, 1.89), (.12, 1.93), (.02, 1.99)], C['buoyk'], 16); [tube([(.14 * math.cos(a), .14 * math.sin(a), 1.66), (.14 * math.cos(a), .14 * math.sin(a), 1.90)], .010, C['buoyk'], 5) for a in np.linspace(0, 2 * pi, 4, False)]
def body(k):
    lathe([(.02, -.75), (.40, -.70), (.58, -.42), (.66, -.10)], C['buoyk'], 48); lathe([(.66, -.10), (.68, .06), (.67, .16)], C[k], 48); lathe([(.67, .16), (.66, .28)], C['buoyw'], 48); lathe([(.66, .28), (.63, .38), (.54, .46), (.02, .48)], C[k], 48); tube([(.69 * math.cos(a), .69 * math.sin(a), .05) for a in np.linspace(0, 2 * pi, 49)], .035, C['buoyk'], 8)
    for s in (-1, 1): tube(curve([(s * .50, -.14, .44), (s * .54, -.10, .62), (s * .54, .10, .62), (s * .50, .14, .44)], 4), .024, C['gearg'], 7)
def redbuoy(): body('buoyr'); tower('buoyr', .45); plate(-1, 'buoyr')
def greenbuoy(): body('buoyg'); tower('buoyg', .45); [plate(s, 'buoyg') for s in (-1, 1)]
def plate(s, k):  # lies on two of the sloping legs
    with at(T(0, s * .212, 1.18), R(s * 8.6, 'X')): box((0, 0, 0), (.44, .03, .28), C['buoyw']); box((0, s * .017, 0), (.18, .012, .16), C[k])
def smallbuoy(): [lathe([(max(.004, .27 * math.cos(math.radians(a))), .06 + .25 * math.sin(math.radians(a))) for a in np.linspace(p, q, n)], C[k], 44) for p, q, n, k in ((-90, -13, 10, 'buoyy'), (-13, 13, 5, 'buoyw'), (13, 90, 12, 'buoyy'))]; tube([(0, 0, .28), (0, 0, .36)], .045, C['buoyk'], 10); tube([(.075 * math.sin(a), 0, .41 - .075 * math.cos(a)) for a in np.linspace(0, 2 * pi, 15)], .018, C['buoyk'], 7)

WAKES = dict(wake0=(27, 2.35), wake1=(34, 2.3), wake2=(20, 2.05), wake3=(9.4, 1.55), wake4=(6.6, .98))  # apart from the ships, so they stay flat on the water when a ship leans over
def models(): return dict(**{n: ((lambda q=q: foam(*q)), 0) for n, q in WAKES.items()},ship0=(freighter, .6), ship1=(liner, .6), ship2=(tallship, 0), ship3=(trawler, .5), ship4=(sailboat, 0), buoyred=(redbuoy, .4), buoygreen=(greenbuoy, .4), buoysmall=(smallbuoy, 0))
