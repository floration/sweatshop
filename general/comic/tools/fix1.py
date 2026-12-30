# one-off edits
import os
d = os.path.dirname(os.path.abspath(__file__))
def sub(f, *r):
    p = os.path.join(d, f); s = open(p, encoding='utf-8').read()
    for a, b in r:
        assert s.count(a) == 1, (f, s.count(a), a[:70]); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='\n').write(s)
sub('stage.py',
 ("np.maximum.reduce([idx *", "(np.minimum(Z, np.roll(Z, 1, ax)) < 110) * np.maximum.reduce([idx *"),
 ("f('Combined.B', 'Image.B')], 2) * gain", "f('Combined.B', 'Image.B')], 2) * gain * V(.95, 1.0, 1.14)"),
)
sub('sets.py',
 ("(16.6 * math.cos(a), 17.05 * math.sin(a))", "(17.12 * math.cos(a), 17.12 * math.sin(a))"),
 (", at(1.55, 0, -.5, -.3))", ", at(1.45, 0, -.5, .95))"),
 ("world((.035, .045, .16), (.22, .26, .52), .75); stars()", "world((.045, .055, .20), (.30, .34, .62), 1.0); stars()"),
 ("lamp((-30, 40, 40), 1.1,", "lamp((-30, 40, 40), 2.6,"),
)
sub('panels.py',
 ("CHIN = ((-.10, 1.34, .34), (.35, 1, -.1), (.2, .1, -1), 'relax')", "CHIN = ((-.12, 1.22, .33), (.30, 1, .05), (.2, .1, -1), 'relax')"),
 ("person('linda', 1.05, -1.0, -.4, mood=0)\n    w = waiter(2.5, -1.7, -.5, 2.7)", "person('linda', -2.05, -1.5, .4, mood=0)\n    w = waiter(1.85, -2.1, -.3, 2.7)"),
 ("pie(at(2.72, 1.0, -4.38, .4), 0, 1.7); key((.6, 2.4, -1.4), 60, (2, .8, -4.2)); view((1.75, 1.12, -1.75), (2.0, .82, -4.2), .72)", "pie(at(2.66, 1.0, -4.30, .4), 0, 1.6); key((.6, 2.4, -1.4), 60, (2, .8, -4.2)); view((1.95, 1.42, -1.75), (2.10, .84, -4.2), .80)"),
 ("w = waiter(4.55, -2.35, math.pi + .1, 2.2, mood=1); person('linda', 5.35, -2.95, math.pi + .3, mood=1, brow=(.02, 0), R=((-.12, 1.40, .24), (.3, 1, 0), (.2, 0, -1), 'flat')); gubby(1.55, -3.35, math.pi - .5, y=.45, mouth=1); s = spaceman(4.05, -3.72,", "w = waiter(5.05, -2.75, math.pi + .15, 2.2, mood=1); gubby(1.75, -3.45, math.pi - .3, y=.50, mouth=1); s = spaceman(4.12, -3.72,"),
 ("brow=(.008, 0), L=UPL(-.12)); key((0, 2.5, 1.6)", "brow=(.008, 0)); key((0, 2.5, 1.6)"),
 ("b = binny(-.9, 1.55, -2.3,", "b = binny(-.75, 1.75, -1.0,"),
 ("view((.1, 1.15, 2.9), (HOLE[0], .72, HOLE[1]), .70)", "view((.1, 1.25, 3.3), (HOLE[0], 1.00, HOLE[1]), .74)"),
 ("gubby(-1.75, .55, 1.0, mouth=2", "gubby(-1.60, .45, 1.0, mouth=2"),
 ("view((-.5, -.2, 4.4), (.1, .15, 0), .62)", "view((-.5, -.2, 4.6), (.1, .30, 0), .66)"),
 ("view((9.5, 11.0, 24), (.2, 4.6, 0), .56)", "view((8.5, 7.5, 25), (.2, 5.2, 0), .56)"),
 ("c = V(.02, 1.905, .085)", "c = V(.02, 1.872, .055)"),
 ("view((-.12, .85, 2.35), (-.20, .62, 0), .68)", "view((-.22, .85, 2.5), (-.36, .62, 0), .72)"),
 ("view((.2, 1.25, 4.0), (.05, .95, 0), .60)", "view((.25, 1.15, 3.3), (.10, .85, 0), .60)"),
)
