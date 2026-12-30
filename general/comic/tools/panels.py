# panels.py - every picture of the comic:  blender -b -P tools/panels.py -- [draft] [new] [2a 2b ...]     (no names = all, new = only the missing ones)
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sets import *
from layout import SIZE
P = {}
def panel(f): P[f.__name__[1:]] = f; return f
def key(p, e, to, size=1.6, col=(1, .95, .88)): lamp(p, e, size, col, to)
def look(a, b): return math.atan2(b[0] - a[0], b[1] - a[1])
TRAYAT = (-.412, 1.252, .255)
def waiter(x, z, yaw=0, tall=2.4, seed=5, mood=0, tray=True, sway=.03, head=(0, 0, 0), **k):
    r = person('waiter', x, z, yaw, mood=mood, head=head, R=((-.36, 1.226, .195), (-.65, 0, .75), (0, 1, 0), 'flat'), L=k.pop('L', ((.36, 1.075, .08), (-.8, -.5, .3), (-.6, 0, -1), 'relax')), **k); M = at(x, 0, z, yaw) @ at(*TRAYAT)
    if tray: thing(T, 'TRAY', M); r['pile'] = stack(M @ at(y=.012), tall, seed, sway) if tall else M
    return r
UPR = lambda a=0.: ((-.42, 1.52 + a, .22), (-.15, 1, .1), (.3, 0, 1), 'flat')
UPL = lambda a=0.: ((.42, 1.52 + a, .22), (.15, 1, .1), (-.3, 0, 1), 'flat')
CHIN = ((-.12, 1.22, .33), (.30, 1, .05), (.2, .1, -1), 'relax')
POINTR = ((-.22, 1.30, .46), (.1, .05, 1), (1, 0, 0), 'flat')
def pt(M, *p): return np.array(M @ Vector(p))

@panel
def p1():
    inside(True, 'all', .28); w = waiter(-.95, -.75, .25, 3.2, mood=1); b_ = person('boss', -.22, -1.0, .05, mood=1, L=UPL(), brow=(.01, 0)); g = person('gus', .52, -1.0, -.1, mood=2, R=CHIN, gaze=(-.3, .2)); diver(at(1.25, 0, -.85, -.25), 'stand')
    gubby(-.92, .35, .3, mouth=1); spaceman(.98, .30, -.35, s=1.0, L=(.30, .72, .20)); cat(.58, 1.05, -.5, pose='sit', head=(.3, -.75, 0)); card('area-69/obj/raw/new_wick_talk.png', -1.62, -.2, 1.25, 0)
    binny(-.05, 1.15, .06, mood='think', gaze=(.1, .1), s=.40, lid=.12); pie(at(-.62, 0, 1.75, .4), empty=True, s=1.5); crumbs(trail([(-.6, 1.8), (.7, 1.6)], 26, .16), 3, .016)
    lamp((.2, 3.7, 2.6), 330, .25, (1, .93, .78), (-.05, .3, 1.1)); lamp((-2.6, 2.2, 3.0), 60, 1.5, (.55, .65, 1), (0, 1, 0)); lamp((2.8, 2.6, 2.6), 60, 1.5, (1, .55, .35), (0, 1, 0)); view((0, .95, 5.0), (0, 1.46, 0), .92)
@panel
def p2a():
    inside(False, (4, 5)); a = person('boss', 0, -.6, .05, mood=0, R=UPR(.05), L=UPL(.05), brow=(.008, 0)); person('gus', -1.15, -.95, .4, mood=0, L=((.30, 1.18, .34), (-.6, .7, .3), (-1, 0, 0), 'flat'), R=((-.02, 1.16, .36), (.3, .8, .3), (1, 0, .2), 'flat')); person('linda', -2.05, -1.5, .4, mood=0)
    w = waiter(1.85, -2.1, -.3, 2.7); s = seat(0, 2); person('granny', **s, mood=0); s = seat(0, 0); person('disco', **s, mood=0); s = seat(2, 1); person('trucker', **s, mood=0); s = seat(3, 3); person('afro', **s, mood=0); gubby(-1.9, .55, .5, mouth=1); spaceman(1.75, .35, -.4, L=(.30, .75, .22)); binny(1.42, -4.15, .1, mood='calm', gaze=(-.5, .2)); cat(2.95, -4.35, -.3, y=1.0, pose='sit', head=(.3, .1, 0)); pie(at(3.5, 1.0, -4.4), 0, 1.5)
    key((-1, 3.0, 4.6), 150, (0, 1, -.6)); view((-.3, 1.75, 4.9), (.15, 1.32, -1.5), .62); return dict(boss=a['mouth'], waiter=w['mouth'])
@panel
def p2b():
    inside(False, (1,)); b = binny(1.42, -3.75, .15, mood='calm', gaze=(.1, .0)); c = cat(2.10, -4.35, .25, y=1.0, pose='sit', head=(.45, .25, .1), pupil=.8); pie(at(2.66, 1.0, -4.30, .4), 0, 1.6); key((.6, 2.4, -1.4), 60, (2, .8, -4.2)); view((1.95, 1.42, -1.75), (2.10, .84, -4.2), .80); return dict(binny=b['head'], cat=c['head'])
@panel
def p2c():
    inside(False, (1, 4)); w = waiter(.1, 0, .35, 2.6, mood=0, head=(-.1, 0, 0), lean=.04, feet=None); crumbs(trail([(.3, .6), (-.8, -.6)], 9, .3), 7, .02); key((1.5, 2.6, 3.2), 110, (0, 1.2, 0)); view((.75, 1.25, 2.55), (-.10, 1.42, 0), .74); return dict(waiter=w['mouth'])
@panel
def p3a():
    inside(True, (1,)); a = person('boss', 2.35, -2.95, math.pi, mood=1, R=UPR(), L=UPL(), brow=(.02, 0)); g = person('gus', 3.35, -2.75, math.pi, mood=1, brow=(.02, 0)); w = waiter(5.05, -2.75, math.pi + .15, 2.2, mood=1); gubby(1.75, -3.45, math.pi - .3, y=.50, mouth=1); s = spaceman(4.12, -3.72, math.pi, y=.72, R=(-.10, .74, .17), L=(.10, .74, .17))
    crumbs(trail([(3.35, -4.55), (3.55, -4.5)], 26, .10), 2, .014, 1.0); key((3.4, 2.9, -5.1), 60, (3.4, 1.4, -3), 1.2); view((3.30, 1.92, -5.25), (3.30, 1.34, -3.0), .93); return dict(boss=a['mouth'], gus=g['mouth'], waiter=w['mouth'])
@panel
def p3b():
    inside(True, 'all'); a = person('boss', 0, -.8, .12, mood=2, brow=(-.004, .35), R=((-.20, 1.30, .42), (0, 1, .15), (0, 0, 1), 'flat'), L=((.24, 1.28, .42), (0, 1, .15), (0, 0, 1), 'flat')); person('linda', .95, -1.75, -.3, mood=2, gaze=(-.3, .1)); person('kev', -1.0, -1.9, .3, mood=1); key((-1.2, 2.4, 1.4), 70, (0, 1.4, -.8)); view((.12, 1.55, .95), (.02, 1.46, -.8), .66); return dict(boss=a['mouth'])
@panel
def p3c():
    inside(True, 'all'); g = person('gus', -.42, -.8, .75, mood=2, head=(.25, 0, .06), gaze=(.2, 0), R=CHIN); a = person('boss', .48, -.75, -.7, mood=0, head=(-.2, 0, 0), gaze=(-.25, 0), brow=(.008, 0)); key((0, 2.5, 1.6), 80, (0, 1.4, -.8)); view((.02, 1.62, 1.35), (.03, 1.45, -.8), .62); return dict(gus=g['mouth'], boss=a['mouth'])
@panel
def p3d():
    inside(True, 'all'); a = person('boss', -.40, -.7, .3, mood=1, head=(.65, -.05, 0), gaze=(.35, 0)); g = person('gus', .42, -.75, -.3, mood=2, head=(-.7, -.05, 0), gaze=(-.35, 0)); b = binny(.02, .35, 0, mood='calm', gaze=(0, .15), s=.32); key((.4, 2.6, 2.4), 90, (0, .9, 0)); view((0, 1.0, 3.35), (0, .98, 0), .70); return dict(binny=b['head'], boss=a['mouth'], gus=g['mouth'])
@panel
def p3e():
    inside(True, 'all', .45, dim=.6); b = binny(-.12, 0, .16, mood='smug', gaze=(-.1, .05), lean=.05); a = person('boss', .80, -1.15, -.5, mood=2, head=(-.2, .25, 0), gaze=(0, .3)); lamp((-.9, 2.6, 1.6), 130, .3, (1, .93, .78), (-.1, .4, 0)); lamp((2, 2, 1.5), 40, 1, (1, .7, .5), (.8, 1.2, -1.1)); view((-.15, .42, 1.95), (.16, .82, -.4), .92); return dict(binny=b['head'], boss=a['mouth'])
@panel
def p4a():
    inside(True, (2, 4, 5)); b = binny(-.75, 1.75, -1.0, mood='think', gaze=(0, -.7), lean=-.08, s=.36); crumbs(trail([(.9, 2.6), (-1.2, 1.4), (-2.4, .2), (-.9, -.9), (-1.4, -3.4), (-3.0, -4.0), (-5.8, -4.2)], 210, .07), 5, .030); crumbs(trail([(-1.6, .9), (-2.7, 2.2), (-1.5, 2.7), (-.6, 1.9)], 60, .06), 6, .030); key((0, 2.8, 4.2), 130, (-1, 0, 0)); view((.55, 1.45, 4.1), (-1.45, .28, -.3), .66); return dict(binny=b['head'])
@panel
def p4b():
    inside(True, 'all'); e = (.35, .55, 1.5); d = np.array((HOLE[0] - e[0], 4 - e[1], HOLE[1] - e[2])); moon(tuple(np.array(e) + d * 15 + V(1.5, 0, 0)), 3.4); stars(900, size=.30); r = np.random.RandomState(1); lamp((-.9, 6, 0), 90, .6, (.65, .78, 1), (0, 0, .5)); [thing(T, 'PLATE', at(9, 9, 9)) for _ in ()]; crumbs([(HOLE[0] + r.randn() * .3, HOLE[1] + r.randn() * .3, 2 + r.rand() * 1.6) for _ in range(9)], 4, .03); view(e, tuple(np.array(e) + d), .72)
@panel
def p4c():
    inside(True, 'all'); r = np.random.RandomState(4); [add(box((0, 0, 0), (.035, .012, .10 + .12 * r.rand()), 0xb8854c if i % 2 else 0xe8d4a4, .003), at(HOLE[0] + r.randn() * .5, .02 + .03 * r.rand(), HOLE[1] + r.randn() * .45, r.rand() * 6), 'chip') for i in range(26)]; diver(at(HOLE[0], 0, HOLE[1], .3), 'heap'); key((1, 2.6, 3), 90, (-.6, .6, 0)); view((.1, 1.25, 3.3), (HOLE[0], 1.00, HOLE[1]), .74); return dict(diver=(HOLE[0], .5, HOLE[1] + .2))
@panel
def p4d():
    inside(True, 'all'); diver(at(HOLE[0], 0, HOLE[1], .5), 'stand', head=(.1, .35)); b = binny(.35, .55, -1.2, mood='angry', gaze=(0, .6)); a = person('boss', 1.35, -.6, -.9, mood=1, brow=(.01, 0)); person('gus', -1.75, -.6, .7, mood=2, head=(.1, -.5, 0)); gubby(-1.60, .45, 1.0, mouth=2, look=(.5, .3)); r = np.random.RandomState(4); [add(box((0, 0, 0), (.035, .012, .10 + .12 * r.rand()), 0xb8854c if i % 2 else 0xe8d4a4, .003), at(HOLE[0] + r.randn() * .6, .015, HOLE[1] + .2 + r.randn() * .4, r.rand() * 6), 'chip') for i in range(22)]
    lamp((HOLE[0], 5.5, HOLE[1]), 120, .4, (.65, .78, 1), (HOLE[0], 0, HOLE[1])); key((.4, 2.6, 3.6), 100, (0, .8, 0)); view((-.05, 1.15, 3.5), (-.12, 1.02, 0), .62); return dict(diver=(HOLE[0] + .06, 1.62, HOLE[1] + .15), binny=b['head'], boss=a['mouth'])
@panel
def p5a():
    r = sky(); moon((-22, 16, -60), 7); [cloud((r.randn() * 14, -9 + r.randn() * 1.2, -18 + r.randn() * 7), 3 + r.rand() * 2, i) for i in range(10)]; cloud((-6.5, 1.8, -12), 1.6, 40); cloud((7.5, -1.6, -9), 1.5, 41); diver(at(.55, 0, 0, -.5, pitch=1.15, roll=.12), 'box'); key((2, 1, 5), 160, (0, 0, 0), 2, (.8, .88, 1)); view((-.5, -.2, 4.6), (.1, .30, 0), .66); return dict(diver=(.35, .1, .7))
@panel
def p5b():
    outside(); moon((-46, 34, -80), 7); diver(at(.6, 9.2, 1.4, .4, pitch=.6, roll=.5, s=1.7), 'limp'); view((8.5, 7.5, 25), (.2, 5.2, 0), .56)
@panel
def p5c():
    inside(True, 'all'); diver(at(0, 0, 0, .25), 'stand', head=(0, 0)); c = V(.02, 1.832, .035); add(join([ball(c, .030, 0xb81826, 24, ro=.10), tube(curve([c + V(0, .02, 0), c + V(.012, .06, 0), c + V(.04, .09, 0)], 5), .0035, 0x4a7a2a, 8), ball(c + V(-.015, -.026, .012), (.045, .010, .035), 0xa81824, 16, ro=.15)])); key((.7, 2.4, 1.4), 40, (0, 1.75, 0), .8); view((.30, 1.86, 1.02), (.0, 1.76, 0), .62); return dict(diver=(.02, 1.66, .14), cherry=c)
@panel
def p5d():
    inside(True, 'all', .5, dim=.6); b = binny(-.55, .9, .25, mood='think', gaze=(.45, .15), shut=.12); w = waiter(1.15, -.9, 1.25, 2.4, mood=0); crumbs(trail([(1.7, -.3), (.2, -.9)], 34, .16), 8, .026); r = np.random.RandomState(3); crumbs([(.9 + r.randn() * .25, -.6 + r.randn() * .2, .3 + r.rand() * 1.6) for _ in range(9)], 4, .028); lamp((-1.6, 2.4, 2.8), 85, .5, (1, .93, .8), (-.5, .4, .9)); view((.15, .78, 2.95), (.12, .74, 0), .56); return dict(binny=b['head'])
@panel
def p6a():
    inside(True, 'all'); g = gubby(0, 0, .15, mouth=2, look=(0, .1), s=.75); b = binny(-.92, .35, 1.1, mood='calm', gaze=(.3, .3), s=.32); key((.8, 2.2, 2.4), 80, (0, .5, 0)); view((-.22, .85, 2.5), (-.36, .62, 0), .72); return dict(gubby=g['head'], binny=b['head'])
@panel
def p6b():
    underground(); gubby(-.1, 1.05, .35, y=-.42, s=.72, mouth=1, look=(.2, .1)); gubby(1.05, .85, -.5, y=-.42, s=.42, col='#f7d046', belly='#fff0b0', mouth=2); gubby(-1.15, .8, .7, y=-.42, s=.38, col='#f27ba5', belly='#fbd0e0', mouth=2); view((0, .55, 6.4), (0, .30, 0), .62); return dict(gubby=(-.1, .4, 1.4))
@panel
def p6c():
    space(); s = spaceman(-.35, .15, .35, L=(.28, .80, .24), walk=.4); h = s['hands'][1]; add(join([slab([(-.12, -.08), (.12, -.08), (.12, .08), (-.12, .08)], .008, 0xfaf2dc, .003), tube([(-.12, .08, .010), (0, -.005, .012), (.12, .08, .010)], .004, 0xb8a888, 6), box((.085, -.045, .010), (.02, .022, .002), 0xd8402a, .002)]), at(h[0], h[1] + .07, h[2] + .05, .3)); add(join([box((0, .22, 0), (.26, .22, .26), 0xc89858, .02, kind=K_WOOD), box((0, .42, 0), (.275, .03, .275), 0xa87840, .01, kind=K_WOOD), box((0, .02, 0), (.275, .03, .275), 0xa87840, .01, kind=K_WOOD)]), at(-1.6, 0, -.5, .3)); view((.25, 1.15, 3.3), (.10, .85, 0), .60); return dict(space=s['head'])
@panel
def p6d():
    inside(True, 'all'); s = spaceman(0, 0, M=at(1.05, CEIL, -.6, .1) @ Matrix.Rotation(math.pi, 4, 'Z'), R=(-.32, .66, .20)); b = binny(.50, .55, .10, mood='wow', gaze=(.2, 1)); key((1, 1.6, 3), 90, (1, 2.6, -.5)); view((.75, 1.95, 4.3), (.80, 2.02, 0), .92); return dict(space=s['head'], binny=b['head'])
@panel
def p6e():
    inside(True, 'all', .5); b = binny(0, 0, -.12, mood='sad', gaze=(0, -.2), shut=.35); person('boss', -.85, -1.2, .4, mood=2, gaze=(.2, .3)); person('linda', .85, -1.2, -.4, mood=2, gaze=(-.2, .3)); cat(.75, .35, -.5, pose='sit', head=(.2, -.9, 0)); key((.5, 2.3, 2.3), 70, (0, .5, 0)); view((.12, .62, 2.35), (.12, .72, 0), .72); return dict(binny=b['head'])
@panel
def p7a():
    inside(True, (4, 1)); x, z = TABLES[3]; thing(T, 'PLATE', at(x - .10, .744, z + .28), tint=0xf0b070); thing(T, 'FOOD1', at(x - .10, .762, z + .28)); thing(F_, 'HAND', at(x + .25, .845, z + .22, -.5, 1.15)); b = binny(x - .02, z - .72, 0, y=.40, mood='wow', gaze=(.35, -.35)); key((x - 1, 2.4, z + 1.6), 45, (x, .9, z)); view((x + .12, 1.42, z + 1.28), (x + .06, .84, z - .1), .66); return dict(hand=(x + .25, .84, z + .22), binny=b['head'])
@panel
def p7b():
    inside(True, 'all'); g = person('gus', 0, -.6, .1, mood=0, brow=(.008, 0), hands=(True, False), R=((-.24, 1.28, .34), (-.1, 1, .25), (.3, 0, 1), 'relax'), L=((.34, 1.36, .28), (.1, 1, .1), (-.3, 0, 1), 'flat')); thing(F_, 'HAND', g['frames'][0] @ at(0, .10, .05, 0, 1.)); key((.8, 2.4, 1.6), 70, (0, 1.4, -.6)); view((.05, 1.55, 1.10), (.02, 1.46, -.6), .66); return dict(gus=g['mouth'])
@panel
def p7c():
    inwork(); g = person('gus', -1.25, -.7, .35, mood=0, hands=(True, False), L=UPL(-.05)); a = person('boss', .55, -.8, -.15, mood=0, R=((-.42, 1.55, .10), (-.2, 1, -.1), (.2, 0, 1), 'flat')); person('dale', 1.85, -1.4, -.5, mood=1); thing(F_, 'HAND', at(1.35, 1.0, -2.95, .4, 1.6)); key((-1, 3, 3.4), 160, (0, 1.2, -1), 2); view((-.1, 1.65, 3.6), (0, 2.02, -1.6), .66); return dict(gus=g['mouth'], boss=a['mouth'])
@panel
def p7d():
    inside(True, (4, 5), .10, dim=.15); x, z = TABLES[3]; c = cat(x + .12, z - .22, -.25, y=.744, pose='sit', head=(.1, -.65, 0), pupil=.7); b = binny(x - .74, z + .33, 1.0, y=.24, mood='angry', gaze=(.1, .1)); lamp((x, 2.5, z), 70, .15, (1, .92, .70), (x, .8, z)); view((x - .25, 1.25, z + 2.2), (x - .25, .92, z), .66); return dict(cat=c['head'], binny=b['head'])
@panel
def p7e():
    inside(True, 'all'); c = cat(.22, .3, -.2, pose='sit', s=1.8, head=(.25, -.60, 0), pupil=.8); card('area-69/obj/raw/new_wick_talk.png', -.62, -.25, 1.25); r = np.random.RandomState(6); crumbs([(.2 + r.randn() * .3, .2 + r.randn() * .2, .9 + r.rand()) for _ in range(6)], 4, .024); key((.6, 2.4, 2.4), 70, (0, .6, 0)); view((-.18, .62, 2.35), (-.18, .84, 0), .72); return dict(cat=c['head'], wick=(-.62, .62, -.2))
@panel
def p8a():
    inside(True, 'all', .16, dim=.18); b = binny(0, .2, 0, mood='think', gaze=(.0, .1), shut=.2); lamp((.2, 3.7, 1.2), 190, .2, (1, .93, .78), (0, 0, .2)); view((0, .92, 3.7), (0, .82, 0), .50); return dict(binny=b['head'])
@panel
def p8b():
    inside(True, 'all'); binny(0, 0, .3, mood='wow', gaze=(0, 1), s=.5); crumbs([(.17, .16, 1.13)], 3, .06); key((.8, 2.4, 1.6), 40, (0, 1, 0), .8); view((.25, 1.55, 1.15), (.06, 1.05, 0), .55); return dict(crumb=(.17, 1.16, .16))
@panel
def p8c():
    inside(True, 'all', .5); b = binny(-.45, 0, .2, mood='wow', gaze=(.1, 1), lean=.08); r = np.random.RandomState(9); crumbs([(r.rand() * 2.4 - 1.2, r.rand() * 1.0 - .3, .15 + r.rand() * 1.9) for _ in range(40)], 4, .024); lamp((.8, 3.4, 1.4), 110, .4, (1, .93, .8), (-.4, .5, 0)); view((.05, .30, 2.0), (.10, .74, 0), .80); return dict(binny=b['head'])
@panel
def p8d():
    inside(True, 'all'); w = waiter(.45, -.45, -.15, 2.8, mood=1, brow=(.015, 0), head=(-.05, .2, 0), gaze=(-.1, .3)); b = binny(-.55, 1.15, 2.55, mood='angry', gaze=(0, .4)); a = person('boss', 1.75, -1.0, -.7, mood=1); gubby(-1.75, -.3, .8, mouth=1, look=(.4, .2)); s = spaceman(-1.05, -1.3, .5); crumbs(trail([(.9, .3), (-.6, .3)], 40, .3), 3, .026); key((.8, 2.6, 3.8), 110, (0, 1, 0)); view((-.15, 1.05, 3.55), (.12, 1.12, 0), .66); return dict(waiter=w['mouth'], binny=b['head'])

def rooftop():                   # the stack goes out through the hole, next to the sign on the roof
    add(box((0, 4.08, 5.7), (7.8, .12, .12), 0xe8d9b0, .02)); add(box((1.85, 7.55, -1.2), (1.68, .50, .12), 0x2a1420, .05)); words('TALL ORDER', at(1.85, 7.53, -1.04), .50, 0xffd070, glow=2.0, depth=.05)
    for x in (.6, 3.1): add(box((x, 5.6, -1.25), (.06, 1.5, .06), 0x4a4048, .01))
HI = 7.35                        # how tall his order is
@panel
def p9():
    inside(True, 'all', .8, cut=True); stars(1100, low=-1, size=.30, seed=3); rooftop(); w = waiter(HOLE[0] - TRAYAT[0], HOLE[1] - TRAYAT[2], 0, HI, seed=11, sway=.07, mood=0, head=(0, -.25, 0), gaze=(0, -.3)); t = w['pile']; pie(t @ at(y=.05, pitch=.30), 1, 2.6); top = pt(t, 0, 0, 0); d = top - V(-.1, 3.4, 15.5); moon(tuple(V(-.1, 3.4, 15.5) + d * 5.2 + V(0, .2, 0)), 8.2); cat(.42, -1.2, -1.45, y=8.07, pose='stand', s=1.5, head=(.8, .1, 0))
    b = binny(.75, 1.1, -.35, mood='wow', gaze=(-.2, 1)); a = person('boss', 1.75, .1, -.5, mood=1, head=(-.1, -.55, 0), R=UPR(), L=UPL()); person('gus', -1.75, -.1, .5, mood=1, head=(.1, -.6, 0)); gubby(-1.35, 1.15, .4, mouth=1, look=(.2, .5)); spaceman(2.45, .9, -.5, head=(0, -.5)); diver(at(-2.55, 0, .4, .5), 'stand', head=(.1, -.5)); person('linda', 2.75, -.7, -.6, mood=1, head=(-.1, -.5, 0))
    lamp((-3, 9.5, 6), 420, 1.5, (.75, .85, 1), tuple(top)); key((1, 3.2, 8), 220, (0, 1, 0), 3); view((-.1, 3.4, 15.5), (-.1, 4.85, 0), .665); return dict(waiter=w['mouth'], boss=a['mouth'], pie=top, binny=b['head'], cat=(.3, 8.5, -1.2))
@panel
def p10a():
    kept('roof', lambda: None); world((.035, .045, .16), (.30, .34, .62), .9); stars(900, low=-1, size=.3, seed=3); add(box((0, 4.2, -1), (7.8, .1, 5), 0x4a4048, .02)); rooftop(); t = stack(at(HOLE[0], 5.2, HOLE[1]), 2.95, 11, .05); pie(t, 1, 2.1); top = pt(t, 0, 0, 0); c = cat(.42, .12, -1.45, y=8.02, pose='reach', s=1.9, head=(.55, .12, .1), pupil=.9); add(box((.62, 7.98, .1), (.95, .035, .35), 0x4a4048, .01)); moon((13, 13, -60), 9); key((-1, 10.5, 4), 120, (-.2, 8.6, 0), 1.5, (.85, .9, 1)); view((.0, 9.0, 2.9), (.0, 8.50, 0), .56); return dict(cat=c['head'], pie=top)
@panel
def p10b():
    inside(True, 'all'); r = np.random.RandomState(12)
    for i in range(150): k = ('PLATTER', 'PLATE', 'PLATE', 'BOWL', 'SIDE', 'CUP', 'TUMBLER')[r.randint(7)]; thing(T, k, at(r.randn() * 1.25 - .2, .1 + 3.0 * r.rand() ** .8, r.randn() * .7 - .2, r.rand() * 6, pitch=r.randn() * 1.2, roll=r.randn() * 1.2), tint=TINTS[r.randint(6)] if k != 'TUMBLER' else None)
    w = waiter(0, .2, 0, 0, mood=1, brow=(.02, 0)); person('boss', 1.5, .1, -.4, mood=1, R=UPR(), L=UPL()); person('gus', -1.6, 0, .4, mood=1, R=UPR(), L=UPL()); cat(.55, .75, .5, y=1.35, pose='leap', head=(.4, .1, 0)); key((0, 2.6, 4), 110, (0, 1, 0)); view((0, 1.25, 3.3), (0, 1.35, 0), .60)
@panel
def p10c():
    inside(True, 'all'); g = gubby(-.05, .2, .1, s=.75, mouth=1, look=(0, .7), nub=False); pie(at(-.05, .985, .16, 0, pitch=.20) @ at(yaw=-.45), 1, 2.0); a = person('boss', .52, -.85, -.25, mood=2, head=(-.15, .2, 0), gaze=(-.1, .3)); w = waiter(-.75, -.95, .3, 0, mood=0); r = np.random.RandomState(2); [thing(T, ('PLATE', 'BOWL', 'SIDE', 'PLATTER')[i % 4], at(r.randn() * 1.0, .02 + .02 * (i % 5), r.randn() * .7, r.rand() * 6, pitch=r.randn() * .25), tint=TINTS[i % 6]) for i in range(46)]; key((.6, 2.8, 2.8), 90, (0, .9, 0)); view((0, 1.55, 2.7), (-.04, 1.02, 0), .84); return dict(boss=a['mouth'], waiter=w['mouth'], gubby=g['head'], pie=(-.05, 1.1, .3))
@panel
def p10d():
    inside(True, 'all', .35); b = binny(0, 0, .1, mood='smug', gaze=(-.55, .1), lid=.05, crumby=True); crumbs(trail([(-.35, .35), (.35, .35)], 16, .07), 3, .02); cat(.78, -.25, -.7, pose='sit', head=(.1, .05, 0)); lamp((.5, 3.0, 1.8), 130, .25, (1, .93, .78), (0, .4, 0)); view((.05, .62, 1.95), (.08, .62, 0), .74); return dict(binny=b['head'], cat=(.78, .4, -.2))

if __name__ == '__main__':
    setup(); names = [a for a in MYARGS if a not in ('draft', 'new')] or list(P)
    for n in names:
        if n not in P or ('new' in MYARGS and os.path.exists(os.path.join(HERE, 'img', 'p' + n + '.jpg'))): continue
        clear(); w, h = SIZE[n]; m = P[n](); shoot('p' + n, w, h, m)
