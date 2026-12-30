# everybody next to each other, to see that they are put together right:  blender -b -P tools/cast_test.py -- draft
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sets import *
setup(); inside(True, False)
z = -.2
person('waiter', -3.0, z, .1, mood=0, R=((-.36, 1.226, .195), (-.65, 0, .75), (0, 1, 0), 'flat'), L=((.30, 1.0, .20), (.2, -.6, .8), (-1, 0, 0), 'relax'))
person('boss', -2.1, z, 0, mood=1, brow=(.010, 0), L=((.42, 1.45, .25), (.1, 1, .1), (-.3, 0, 1), 'flat'))
person('gus', -1.2, z, 0, mood=2, head=(.5, -.1, .1), gaze=(.3, 0), R=((-.12, 1.12, .30), (.7, .7, 0), (0, .2, -1), 'relax'))
binny(-.4, z, 0, mood='think', gaze=(.5, .3)); binny(.45, z, -.4, mood='smug', lid=.6, shut=.35, crumby=True)
spaceman(1.2, z, -.2, L=(.30, .75, .22)); gubby(2.0, z, 0); cat(2.7, z, .5, pose='sit', head=(.2, -.5, 0)); cat(2.7, z + .7, -1.2, pose='stand')
diver(at(3.6, .0, z), 'stand'); pie(at(1.9, 0, 1.0), 0, 1.6); pie(at(2.3, 0, 1.0), 1, 1.6); pie(at(1.5, 0, 1.0), 0, 1.6, True); thing(T, 'TRAY', at(-3.3, 1.25, 0)); stack(at(-3.42, 1.27, .03), 2.0, 5)
card('area-69/obj/raw/new_wick_talk.png', 4.6, -.6, 1.3, .3)
lamp((-1, 2.6, 4), 160, 2.5, (1, .92, .82), (0, 1, 0)); view((0.2, 1.5, 5.2), (.2, 1.15, 0), .72); shoot('test_cast', 1900, 900)
view((1.6, .9, 2.4), (1.9, .55, 0), .7); shoot('test_small', 1300, 900)
view((-2.1, 1.75, 1.6), (-2.1, 1.35, 0), .75); shoot('test_people', 1300, 900)
clear(); inside(True); view((0, 1.6, 5.2), (0, 1.5, -3), 1.0); shoot('test_room', 1500, 900)
