# Bouncing down the mountain: how he is folded by a hit (on his chest, back, left or right side, head), how he is flung through the air between
# two hits, and how he ends up lying there. Built like the aerials, clay_diver.py loads this file into itself, so run that:
#   blender -b -P tools/clay_diver.py -- sculpt:aero poses:hurl aerocheck       the clay
#   blender -b -P tools/clay_diver.py -- hurls [draft] [poses:slam,fold]         every key pose from six sides in one picture, hurlstrips: the changes
#   blender -b -P tools/clay_diver.py -- sprites poses:hurl                      then pack, like the rest
# Nobody holds these on purpose: nothing is symmetrical, hands are loose, joints go as far as they do and no farther.
_side = dict(arm={1: ARM((.34, -.84, .42), (-.42, -.42, .80), (.8, -.2, -.6), (-.35, -.2, -.9), (0, -.1, .2), .30), -1: ARM((.52, .85, .06), (-.05, .97, .24), (.9, .2, -.3), (-.4, 0, .9), (0, .1, -.35), .12)},
             leg={1: LEG((46, .10), (-34, .06), 40), -1: LEG((-6, .58), (-52, .34), 50)}, arch=-12, head=(1.682, .004, 4, 26))
HURL = {
    'slam':    dict(arm={1: ARM((.80, .58, -.14), (.46, .84, .28), (.7, -.7, -.2), (-.2, -.25, .95), (0, .1, -.35), .10), -1: ARM((.96, -.14, -.24), (.80, -.50, .32), (.3, .5, -.8), (.1, .1, 1), (0, 0, -.35), .15)},
                    leg={1: LEG((-24, .20), (-122, .06), 52), -1: LEG((-14, .32), (-92, .22), 44)}, arch=36, head=(1.690, -.026, -44, 16)),
    'fold':    dict(arm={1: ARM((.36, .16, .92), (.10, .42, .90), (.8, -.6, 0), (-.3, -.6, .3), (0, -.1, .35), .20), -1: ARM((.62, -.22, .76), (.30, .28, .91), (.7, -.7, 0), (-.2, -.7, .3), (0, 0, .35), .10)},
                    leg={1: LEG((98, .26), (58, .20), 44), -1: LEG((82, .16), (18, .10), 52)}, arch=-56, head=(1.668, .030, 34, -12)),
    'side':    _side,
    'sider':   dict(_side, arm={s: _side['arm'][-s] for s in (1, -1)}, leg={s: _side['leg'][-s] for s in (1, -1)}, head=(1.682, .004, 4, -26)),
    'crumple': dict(arm={1: ARM((.78, .58, .24), (.44, -.10, .89), (.8, .5, -.4), (-.4, -.8, .1), (0, -.3, .1), .25), -1: ARM((.66, .74, -.10), (.84, .36, .40), (.4, .3, -.9), (.0, -.4, .9), (0, .2, -.3), .10)},
                    leg={1: LEG((66, .20), (-24, .14), 46), -1: LEG((28, .40), (-72, .26), 38)}, arch=-34, head=(1.668, .030, 36, 14)),
    'star':    dict(arm={1: ARM((.76, .64, -.08), (.54, .82, .18), (.6, -.8, 0), (-.2, -.2, .95), (0, .1, -.25), .05), -1: ARM((.97, .06, -.24), (.92, .36, -.08), (.1, -.9, -.4), (.0, -.3, .95), (0, -.2, -.2), .12)},
                    leg={1: LEG((-10, .60), (-34, .48), 52), -1: LEG((26, .50), (-12, .42), 40)}, arch=22, head=(1.690, -.024, -34, -16)),
    'limp':    dict(arm={1: ARM((.66, -.22, -.72), (.52, -.58, -.60), (.3, .6, -.7), (-.7, -.2, .6), (0, -.2, .1), .25), -1: ARM((.74, .24, .62), (.42, -.46, .78), (.7, .6, 0), (-.3, -.8, -.1), (0, -.35, .1), .25)},
                    leg={1: LEG((50, .12), (-58, .04), 54), -1: LEG((14, .22), (-76, .14), 48)}, arch=-20, head=(1.676, .008, 24, 16)),
    'wheel':   dict(arm={1: ARM((.34, .93, .10), (.22, .95, -.18), (.9, -.1, -.4), (-.4, .1, .9), (0, .1, -.3), .10), -1: ARM((.74, -.58, -.34), (.88, -.40, .22), (.2, .4, -.9), (.0, .2, .97), (0, -.1, -.2), .15)},
                    leg={1: LEG((78, .16), (6, .10), 50), -1: LEG((-28, .22), (-74, .14), 54)}, arch=10, head=(1.690, -.018, -24, 20)),
    'heap':    dict(arm={1: ARM((.74, .64, .20), (.10, .97, .20), (.9, -.2, -.2), (-.1, .1, .99), (0, .1, -.12), .12), -1: ARM((.88, -.44, .18), (.52, -.82, .22), (.4, .3, -.9), (-.1, .0, .99), (0, 0, -.12), .20)},
                    leg={1: LEG((4, .16), (-8, .24), 66), -1: LEG((26, .74), (-6, -.22), 60)}, arch=2, head=(1.690, -.012, -12, 46)),
}
HITS, FLYS, LANDS = ['slam', 'fold', 'side', 'sider', 'crumple'], ['star', 'limp', 'wheel'], {'slam': 'star', 'fold': 'limp', 'side': 'wheel', 'sider': 'wheel', 'crumple': 'limp'}
HURLE = [(h, LANDS[h], 2) for h in HITS] + [(FLYS[i], FLYS[(i + 1) % 3], 2) for i in range(3)]
KEYS.update(HURL); LINKED = EDGES + HURLE; HURLNAMES = list(HURL) + [f'{a}-{b}_{i}' for a, b, n in HURLE for i in range(1, n + 1)]; AERO = AERO + HURLNAMES; ALL = FIRST + len(AERO)
if _p and 'hurl' in _p: _p = [q for q in _p if q != 'hurl'] + HURLNAMES
DO = [int(k) for a in ARGS if a.startswith('frames:') for k in a[7:].split(',')] or ([FIRST + i for i, n in enumerate(AERO) if n in _p or n.split('_')[0] in _p] if _p else list(range(ALL)))
def hurljobs():
    D = [n for n in HURL if FIRST + AERO.index(n) in DO]
    if 'hurls' in ARGS:                            # from the side, above, in front, below and three quarters
        for part in range(0, len(D), 3):
            R = []
            for n in D[part:part + 3]: setpose(FIRST + AERO.index(n)); dress(); m, r = ball(); print('BALL', n, '%.2f' % r, flush=True); R.append([shot(n, v, m, 2.3, 640, 640) for v in ('side', 'top', (80, 180, 0), (-20, 25, 0), (-25, 215, 0))])
            save(f'hurl_{part // 3}', grid(R))
    if 'hurlhands' in ARGS:                        # both hands of each up close
        for part in range(0, len(D), 3):
            R = []
            for n in D[part:part + 3]: setpose(FIRST + AERO.index(n)); dress(); R.append([shot('hand', v, (LAY @ J[s]['hand']).translation, .46, 420, 420) for s in (-1, 1) for v in ('top', (80, 180, 0), 'front')])
            save(f'hurl_hands_{part // 3}', grid(R))
    if 'hurlstrips' in ARGS:
        R = []
        for a, b, k in HURLE:
            r = []
            for n in [a] + [f'{a}-{b}_{i}' for i in range(1, k + 1)] + [b]: setpose(FIRST + AERO.index(n)); dress(); m, _ = ball(); r += [shot(n, v, m, 2.3, 300, 300) for v in ('side', (-25, 215, 0))]
            R.append(r)
        save('hurl_strips', grid(R))
