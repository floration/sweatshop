# The mimic chest, run by render.py after mobs.py: a monster that looks like a chest, so it is sculpted like the monsters, in one lump.
# The floor is y 0, the front at z .6. The lid hangs in a corner of its own that is tipped open. "-- chest_mimic" draws it.
Mwood, Mdark, Miron, Mgum, Mtooth, Mskin = '#6e4a2c', '#4a2f1c', '#4e4c54', '#541a20', '#cdb67e', '#4a2c24'
def Mlid(x0, x1, col, more=0, **o):                      # a slice of the round lid, y 0 is its rim, z 0 its hinge
    c, h = (x0 + x1) / 2, (x1 - x0) / 2
    def fn(x, y, z):
        q = [(np.hypot(y / (.5 + more), (z - .58) / (.6 + more)) - 1) * .5 + .04, np.abs(x - c) - h + .04, -y + .04 - more]
        return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - .04
    Zap(fn, (x0, -.1, -.1), (x1, .6, 1.3), col, .02, **o)
Mface = lambda y, more=0: .58 + (.6 + more) * math.sqrt(max(0, 1 - (y / (.5 + more)) ** 2))      # how far out the lid's front is at a height
def Mfang(p, l, way, r=.075, lean=0, out=.05):           # a crooked tooth, thick in the gum
    x, y, z = p; Zt([(x, y - way * .05, z), (x + lean * .4, y + way * l * .5, z + out), (x + lean, y + way * l, z + out * .5)], [r * .9, r * .6, .006], Mtooth, .015, skin=0, wet=.45)
    Zb((x, y - way * .01, z + .01), (r * 1.25, r * .8, r * 1.2), Mgum, .04, skin=0, wet=.6); Zb((x, y + way * r * .7, z), (r * 1.3, r * .8, r * 1.6), '#7c5a34', .07, op='paint', skin=0, wet=.4)      # rotten at the root
def Meye(x, y, r, side, slit):                           # it burst through the wood
    z = Mface(y) - r * .75
    Zb((x, y, z + r * .9), (r * 1.75, r * 1.35, r * 1.2), '#1a080a', .03, op='cut', skin=0); Zb((x, y, z), r, '#a85c18', .015, skin=0, wet=1); Zb((x, y, z + r), (r * .6, r * .62, r * .5), '#f0b434', .06, op='paint', skin=0, wet=1)
    Zb((x + slit, y, z + r), (r * .16, r * .85, r * .6), '#080406', .012, op='paint', skin=0, wet=1)
    Zt([(x - side * r * 1.3, y - r * .2, z + r * .7), (x - side * r * .5, y - r * .85, z + r * .85), (x + side * r * .6, y - r * .8, z + r * .85), (x + side * r * 1.35, y + r * .15, z + r * .6)], r * .24, Mgum, .03, skin=0, wet=.6)
    q = [(-2.0, .15), (-1.5, -.42), (-.9, -.2), (-.5, -.45), (.2, -.22), (.6, -.42), (1.3, -.25), (1.75, .1), (1.4, .7), (.4, .95), (-1.2, .8)]
    Zp([(side * a * r, b * r) for a, b in q], .04, '#3c2616', (x, y + r * .8, z + r * 1.0), (-34, 0, side * 17), .04)      # a plank split open over it, its splinters hang down
def Mcracks(*lines): [Zt(l, [.024] + [.016] * (len(l) - 2) + [.004], '#140a0a', .015, op='cut', skin=0, n=1) for l in lines]

def Mimic():
    Zx((0, .36, 0), (.99, .28, .58), Mwood, rnd=.06); Zb((0, .34, .5), (.8, .22, .17), Mwood, .1)      # the belly bulges
    for y, d in ((.25, .02), (.44, -.02)): Zt([(-1.0, y, .6), (-.5, y + d, .66), (0, y - d, .69), (.5, y + d, .66), (1.0, y, .6)], .017, '#160c0a', .015, op='cut', skin=0)
    Zx((0, .11, 0), (1.05, .06, .66), Miron, .02, rnd=.03, skin=.3, wet=.5)
    for s in (-1, 1): Zx((s * .87, .36, 0), (.1, .29, .65), Miron, .02, rnd=.03, skin=.3, wet=.5); [Zb((s * .87, y, .66), .042, '#8c8a94', .01, skin=0, wet=.7) for y in (.24, .42)]
    Mcracks([(-.6, .62, .68), (-.52, .5, .7), (-.58, .38, .7), (-.5, .3, .7)], [(.68, .62, .66), (.62, .52, .68), (.68, .44, .68)])
    # the mouth: dug out down to the bottom, a black throat behind
    Zx((0, .82, -.46), (.9, .3, .08), '#1c080c', .03, skin=0); Zx((0, .72, .02), (.86, .34, .5), '#1c080c', .04, op='cut', rnd=.1, skin=0, wet=.3)
    Zt([(-.93, .64, -.4), (-.93, .64, .3), (-.8, .61, .58), (-.4, .6, .66), (0, .62, .68), (.45, .59, .66), (.8, .63, .58), (.93, .64, .3), (.93, .64, -.4)], [.07, .08, .085, .075, .09, .08, .085, .08, .07], Mgum, .03, skin=0, wet=.7)
    for x, l, r, lean in ((-.84, .2, .06, -.03), (-.68, .33, .085, .03), (-.5, .19, .06, -.04), (-.33, .26, .07, .02), (-.16, .16, .055, .03), (.55, .2, .06, -.03), (.7, .36, .09, .02), (.86, .19, .055, .04)): Mfang((x, .67, .64 - .16 * x * x), l, 1, r, lean)
    # the lid
    def lid():
        Mlid(-.99, .99, Mwood)
        for y, d in ((.2, .012), (.36, -.012)): Zt([(x, y + d * math.sin(x * 5), Mface(y) + .0) for x in np.linspace(-.98, .98, 9)], .017, '#160c0a', .015, op='cut', skin=0)
        for s in (-1, 1): Mlid(s * .87 - .1, s * .87 + .1, Miron, .055, skin=.3, wet=.5); [Zb((s * .87, y, Mface(y, .055)), .042, '#8c8a94', .01, skin=0, wet=.7) for y in (.14, .36)]
        Zx((0, .02, .6), (.9, .1, .52), '#1c080c', .04, op='cut', rnd=.08, skin=0)
        Zt([(-.92, .0, .3), (-.88, .0, 1.02), (-.45, .03, 1.14), (0, .0, 1.18), (.45, .03, 1.14), (.88, .0, 1.02), (.92, .0, .3)], [.07, .085, .08, .1, .08, .085, .07], Mgum, .03, skin=0, wet=.7)
        for x, l, r, lean in ((-.86, .22, .06, .03), (-.7, .2, .06, -.02), (-.52, .38, .1, .06), (-.33, .2, .06, .03), (-.17, .27, .07, -.03), (0, .18, .055, .02), (.16, .22, .06, .03), (.34, .24, .065, -.02), (.52, .33, .09, -.05), (.7, .22, .065, .03), (.86, .25, .06, -.02)): Mfang((x, -.03, 1.13 - .13 * x * x), l, -1, r, lean, .04)
        Meye(-.4, .24, .16, -1, .015); Meye(.41, .27, .125, 1, -.01)
        Mcracks([(-.12, .1, 1.18), (-.05, .22, 1.12), (-.12, .32, 1.05), (-.02, .44, .9)], [(.66, .1, 1.18), (.62, .2, 1.13), (.68, .3, 1.06)], [(-.7, .42, .92), (-.62, .48, .75), (-.66, .5, .6)])
    Zin((.0, .74, -.55), lid, nod=-19, tilt=-2.2)
    # the lock was only ever there to be reached for
    Zp([(-.15, .17), (-.05, .14), (0, .2), (.05, .14), (.15, .17), (.12, 0), (.14, -.12), (0, -.21), (-.14, -.12), (-.12, 0)], .035, '#6e5426', (-.24, .34, .69), (0, 0, 8), .015, skin=.3, wet=.5); [Zb((-.24 + a, .34 + b, .73), .022, '#b08a40', .008, skin=0, wet=.7) for a, b in ((-.12, .11), (.09, .13), (-.08, -.12), (.11, -.09))]
    Zb((-.24, .37, .73), (.036, .036, .05), '#080406', .01, op='cut', skin=0); Zx((-.236, .3, .73), (.016, .06, .05), '#080406', .01, op='cut', rnd=.005, skin=0)
    # the tongue
    P = [(.0, .5, -.2), (.08, .74, .2), (.17, .77, .6), (.25, .6, .84), (.24, .36, .9), (.33, .16, .9), (.5, .09, .96)]
    Zt(P, [.2, .22, .21, .19, .17, .13, .05], '#7a2a2c', .03, flat=.7, skin=0, wet=.8); Zt([(.2, .8, .82), (.26, .6, .99), (.24, .36, 1.02), (.32, .19, .99), (.42, .11, 1.0)], [.05, .05, .045, .035, .01], '#3a1016', .05, op='paint', skin=0, wet=.8)
    q = random.Random(3); [Zb((.25 + s * q.uniform(.07, .14) + max(0, .3 - y) * .5, y, .99 - .02 * abs(s)), q.uniform(.014, .028), '#94504a', .02, skin=0, wet=.8) for s in (-1, 1) for y in (.22, .3, .37, .45, .52, .6)]      # warts
    # what is left of the last one, and spit
    for p, rot in (((-.12, .74, .5), (62, 10, 0)), ((-.36, .7, .42), (70, -20, 0)), ((.5, .72, .45), (66, 25, 0))): Zb(p, (.13, .13, .03), '#e0b040', .01, rot, skin=0, wet=.9)
    for x, y0, y1, z in ((-.62, .62, .42, .73), (.62, .62, .36, .74)): Zt([(x, y0, z), (x + .01, (y0 + y1) / 2, z + .01), (x, y1, z)], [.02, .009, .02], '#8c8468', .02, skin=0, wet=1)
    # feet
    for s in (-1, 1):
        for i in (-1, 0, 1): x = s * .86 + i * .11; Zt([(x, .16, .6), (x + i * .02, .15, .74), (x + i * .03, .08, .8)], [.06, .062, .05], Mskin, .02, skin=.5); Zt([(x + i * .03, .1, .8), (x + i * .04, .075, .89), (x + i * .04, .045, .93)], [.036, .026, .006], Mtooth, .015, skin=0, wet=.4)
@Hchest('mimic')
def _():
    global Zbase
    if 'mimic' not in ZCACHE or ZCACHE['mimic'][0] not in bpy.data.meshes: keep, Zbase = Zbase, (lambda *a: None); Zsculpt('mimic', Mimic, lambda p, n: .012 - np.abs(Znoise(p, 1, 0, (.18, 2.6, .8))) * .026 + Znoise(p, 1.6, 1) * .006, 'stone', .9, .7, .5, 2.2); Zbase = keep
    o = bpy.data.objects.new('mimic', bpy.data.meshes[ZCACHE['mimic'][0]]); bpy.context.scene.collection.objects.link(o); o.parent = G
