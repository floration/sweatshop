# The two sniper rifles, sculpted with multiplayer64's own clay tools (its tools/clay_weapons.py), written to src/rifles.inc:
#   M_THERMO  multiplayer64's wooden rifle, with a proper thermal sight on it in place of the tube with a box strapped to its side
#   M_SNIPER  the plain one: another rifle altogether, a metal chassis with a skeleton stock and an ordinary scope
# Both take multiplayer64's bolt (M_BOLT at 0, .036, .058), its right hand on the grip and its left hand under the fore-end at z = -.40.
#   blender -b -P tools/rifles.py       build.bat does it when obj\rifles.req exists
import os, sys
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(os.path.dirname(HERE), 'multiplayer64', 'tools', 'clay_weapons.py')
text = open(SRC, encoding='utf-8').read().split('\nfor f in (rifle, smg')[0]
__file__ = SRC; sys.dont_write_bytecode = True
exec(compile(text, SRC, 'exec'))
cs.ROOT = HERE

LENS = ('#8a4a1c', 1, 0, 0); CLEAR = ('#22343a', 1, 0, 0); CHASSIS = ('#4a4f38', .30, .22, 0); GREEN = ('#474c36', .30, .30, 0); RUB = RUBBER[:3] + (0,)

def thermo():
    b = Lump((-.075, -.16, -1.10), (.075, .19, .47), .0026, .6)
    loft(b, [(-.58, .006, .018, .017), (-.52, .004, .022, .024), (-.30, .003, .023, .0255), (-.18, .000, .026, .026), (-.05, .010, .020, .022), (.06, .018, .020, .019), (.13, .010, .026, .018), (.20, -.012, .040, .0205), (.32, -.034, .058, .0225), (.425, -.046, .070, .0235)], WOOD, .006, .013)
    handle(b, WOOD, k=.014, screws=IRON); trigger(b)
    loft(b, [(.418, -.046, .073, .0245), (.446, -.047, .073, .0235)], RUB, .003, .009); loft(b, [(.24, .032, .014, .017), (.39, .028, .017, .018)], WRAP, .006, .010)
    groove(b, [(-.030, -.005, .20), (-.030, -.03, .30), (-.030, -.02, .37)], .0065); groove(b, [(.030, .012, -.50), (.029, .006, -.44), (.031, .010, -.36)], .0055)
    cyl(b, -.29, .115, .0225, .036, GUN, .004); b.box((0, .050, -.09), (.0135, .010, .19), GUN, .003, rnd=.004); b.box((.020, .040, -.045), (.010, .011, .042), DARK, .002, rnd=.003, op='cut')
    cyl(b, -.98, -.28, .0122, .036, BARREL, .003); cyl(b, -.36, -.28, .0165, .036, GUN, .004); cyl(b, -1.075, -.955, .0205, .036, BARREL, .004, rnd=.006)
    for i in range(3): z = -1.045 + i * .027; b.box((0, .036, z), (.03, .0075, .0062), DARK, .002, rnd=.002, op='cut')
    cyl(b, -1.10, -1.045, .0095, .036, DARK, .001, op='cut')
    rags(b, -.80, -.67, 5); b.tube([(.012, .026, -.715), (.022, .004, -.708), (.018, -.028, -.712)], [.006, .0055, .003], WRAP, .004); wound(b, -.535, -.505, .0025, YELLOW, .001); wound(b, -.225, -.20, .0025, YELLOW, .001)
    b.box((0, -.034, -.150), (.0165, .026, .045), GUN2, .004, (-4, 0, 0), rnd=.006); b.box((0, -.061, -.148), (.018, .005, .048), GUN2, .002, (-4, 0, 0), rnd=.004)
    # the thermal sight: one housing, everything it needs built into it, sitting square over the bore
    y = .122
    for z in (-.165, -.035): b.box((0, .072, z), (.0150, .018, .0150), GUN, .003, rnd=.004); b.tube([(-.024, .066, z), (.024, .066, z)], .0058, IRON, .002)      # two clamps on the receiver
    b.box((0, .088, -.10), (.0170, .006, .095), GUN2, .003, rnd=.003)
    loft(b, [(-.205, y + .002, .0340, .0310), (-.185, y + .002, .0365, .0335), (-.030, y, .0350, .0325), (.004, y - .002, .0270, .0255), (.018, y - .002, .0235, .0235)], GREEN, .003, .011)      # the housing, tapering to the eyepiece
    cyl(b, -.300, -.190, .0365, y + .004, GUN2, .004, rnd=.007); cyl(b, -.318, -.286, .0410, y + .004, GUN, .003, rnd=.005); cyl(b, -.33, -.268, .0325, y + .004, DARK, .001, op='cut'); b.ball((0, y + .004, -.272), (.0325, .0325, .012), LENS, .001)      # the big germanium eye in front
    for i in range(4): cyl(b, -.258 + i * .0145, -.2525 + i * .0145, .0392, y + .004, GUN, .001, rnd=.002)      # its focus ring
    for i in range(7): z = -.165 + i * .0185; b.box((0, y + .0345, z), (.0250, .0080, .0042), GUN2, .001, rnd=.002)      # cooling fins across the top
    b.disc((.026, y + .016, -.150), (.026, y + .016, -.060), .0125, GUN2, .003, .004); b.disc((.026, y + .016, -.062), (.026, y + .016, -.048), .0142, GUN, .002, .003)      # the battery tube along the right shoulder, and its cap
    b.box((-.0335, y - .002, -.095), (.0025, .017, .036), GUN2, .001, rnd=.002)      # the left side, the one you look at: a plate with three buttons and a lamp
    for i in range(3): b.disc((-.030, y - .004, -.118 + i * .021), (-.0405, y - .004, -.118 + i * .021), .0062, RUB, .001, .002)
    b.disc((-.030, y + .0085, -.072), (-.0385, y + .0085, -.072), .0030, RED, .001, .001)
    for z in (-.172, -.014): rivet(b, -.0335, y + .020, z, .0044); rivet(b, -.0335, y - .022, z, .0044)
    cyl(b, .010, .046, .0215, y - .002, GUN2, .003, rnd=.004)
    for i in range(3): cyl(b, .040 + i * .011, .0480 + i * .011, .0262 + i * .0012, y - .002, RUB, .003, rnd=.003)      # a rubber eyecup in folds
    cyl(b, .052, .09, .0195, y - .002, DARK, .001, op='cut'); b.ball((0, y - .002, .050), (.0195, .0195, .004), LENS, .001)
    b.bake('THERMO', 9500, .7)

def sniper():
    b = Lump((-.075, -.17, -1.10), (.075, .19, .47), .0026, .6)
    # chassis: straight, flat sided, drilled
    loft(b, [(-.52, .008, .0190, .0205), (-.505, .007, .0225, .0240), (-.225, .005, .0245, .0250), (-.205, .004, .0250, .0225), (.085, .004, .0220, .0195), (.105, .004, .0180, .0170)], CHASSIS, .003, .005)
    for s in (-1, 1):
        for i in range(4): b.box((s * .0255, .010, -.475 + i * .050), (.0070, .0062, .0165), DARK, .001, rnd=.005, op='cut')      # slots along the fore-end, above the fingers
        for z in (-.185, .065): rivet(b, s * .0215, .006, z, .0048)
    handle(b, GUN2, k=.010, ribs=DARK); trigger(b)
    # receiver and barrel
    b.box((0, .036, -.085), (.0205, .0205, .175), GUN, .003, rnd=.007); cyl(b, .06, .118, .0215, .036, GUN, .003); b.box((.021, .043, -.040), (.009, .0115, .046), DARK, .002, rnd=.003, op='cut'); b.box((0, .0600, -.075), (.0125, .0055, .150), GUN2, .002, rnd=.002)
    for i in range(9): b.box((0, .0665, -.205 + i * .032), (.0140, .0026, .0055), DARK, .0005, rnd=.001, op='cut')      # the rail's teeth
    cyl(b, -.99, -.24, .0118, .036, BARREL, .003); cyl(b, -.34, -.24, .0170, .036, GUN, .006, rnd=.006)
    for a in range(6):
        c, s = math.cos(a * math.pi / 3), math.sin(a * math.pi / 3); b.tube([(c * .0142, .036 + s * .0142, -.86), (c * .0142, .036 + s * .0142, -.40)], .0040, None, .001, op='cut')      # fluted
    b.box((0, .036, -1.030), (.0215, .0165, .052), GUN2, .003, rnd=.006)      # a square muzzle brake with ports through its sides
    for i in range(3): b.box((0, .036, -1.060 + i * .028), (.04, .0090, .0070), DARK, .001, rnd=.002, op='cut')
    cyl(b, -1.10, -1.045, .0085, .036, DARK, .001, op='cut')
    # its magazine, long enough to see
    b.box((0, -.050, -.150), (.0135, .042, .0390), GUN2, .003, (-5, 0, 0), rnd=.004); b.box((0, -.090, -.146), (.0155, .0055, .0425), GUN, .002, (-5, 0, 0), rnd=.003)
    for s in (-1, 1): groove(b, [(s * .0142, -.030, -.150), (s * .0142, -.078, -.147)], .0030, None)
    # the skeleton stock: a beam behind the receiver, a strut from under the grip, a plate for the shoulder
    b.tube([(0, .000, .085), (0, -.002, .400)], .0150, CHASSIS, .005); b.tube([(0, -.026, .098), (0, -.098, .400)], .0105, CHASSIS, .005); b.tube([(0, -.002, .245), (0, -.060, .250)], .0080, GUN, .003)
    b.box((0, -.044, .408), (.0165, .066, .0125), GUN, .003, rnd=.006); loft(b, [(.418, -.044, .070, .0200), (.442, -.045, .070, .0190)], RUB, .002, .008)
    b.box((0, .036, .262), (.0175, .0120, .072), GUN2, .003, rnd=.008); [b.tube([(0, .000, z), (0, .034, z)], .0065, IRON, .002) for z in (.222, .302)]      # cheek piece on two posts
    # legs folded forward under the barrel
    b.box((0, -.004, -.520), (.0170, .0110, .0170), GUN, .003, rnd=.004)
    for s in (-1, 1): b.tube([(s * .0155, -.006, -.525), (s * .0200, -.002, -.745)], [.0068, .0058], GUN2, .002); b.ball((s * .0205, -.002, -.752), .0090, RUB, .002); b.tube([(s * .0180, -.004, -.590), (s * .0188, -.003, -.625)], .0088, IRON, .001)
    # an ordinary scope: slim, long, two rings, two turrets
    y = .108
    cyl(b, -.205, .060, .0142, y, GUN2, .003)
    loft_ = [(-.300, .0262), (-.250, .0262), (-.215, .0180), (-.195, .0142)]
    for (z0, r0), (z1, r1) in zip(loft_, loft_[1:]):
        for k in range(6): t = k / 6; cyl(b, z0 + (z1 - z0) * t, z0 + (z1 - z0) * (t + 1.25 / 6), r0 + (r1 - r0) * t, y, GUN2, .003, rnd=.002)
    cyl(b, .045, .112, .0205, y, GUN2, .006, rnd=.005); cyl(b, .062, .074, .0222, y, GUN, .001, rnd=.002)
    cyl(b, -.33, -.284, .0225, y, DARK, .001, op='cut'); b.ball((0, y, -.284), (.0225, .0225, .007), CLEAR, .001); cyl(b, .100, .14, .0160, y, DARK, .001, op='cut'); b.ball((0, y, .099), (.0160, .0160, .004), CLEAR, .001)
    for z in (-.150, -.005): b.box((0, .078, z), (.0110, .018, .0120), GUN, .003, rnd=.003); b.ring((0, y, z), .0160, .0052, GUN, .002)
    b.disc((0, y + .008, -.078), (0, y + .034, -.078), .0112, GUN, .002, .002); b.disc((.008, y, -.078), (.032, y, -.078), .0105, GUN, .002, .002); b.box((0, y, -.078), (.0165, .0165, .0190), GUN2, .004, rnd=.006)
    wound(b, -.300, -.278, .0016, YELLOW, .001)
    b.bake('SNIPER', 9500, .55)

for f in (thermo, sniper): f()
cs.write('rifles', 'CLAYR')
