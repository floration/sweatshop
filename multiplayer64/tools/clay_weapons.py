# MULTIPLAYER64 clay: everything the soldiers hold or throw, and the hands that hold it, sculpted with the tools of clay_soldier.py.
#   blender -b -P tools/clay_weapons.py           writes src/clay_weapons.inc      (build.bat does this when obj\clay.req or obj\guns.req exists)
# Meters. Guns have the top of the grip at the origin and point toward -z. They all share one grip and one trigger, so one right hand,
# sculpted in the same space, fits every gun. Under a barrel there's always the same narrow fore-end, so one left hand fits those.
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import clay_soldier as cs
from clay_soldier import Lump, At, Ro, rbox, polydist, SUIT, SUIT2, RUBBER, PLATE, STRAP, TAPE, STEEL, RUST, GLOVE, RAG, HOLE

# the clays: color, shine, wrinkles, heat (over 1: a barrel, which glows and shows in the thermal scope after shooting)
GUN = ('#3f4346', .60, .22, 0); GUN2 = ('#2a2c2e', .45, .25, 0); BARREL = ('#4b4d4d', .65, .15, 1.02); WOOD = ('#553720', .35, .40, 0); WOOD2 = ('#402a1a', .30, .4, 0); OLIVE = ('#3f4530', .25, .30, 0)
IRON = ('#50514c', .75, .15, 0); BLADE = ('#454a4d', 1, .15, 0); BRASS = ('#8c6a2c', .75, .2, 0); COPPER = ('#8a4a2a', .70, .2, 0); WRAP = ('#4d4636', .05, .8, 0); YELLOW = ('#80621d', .15, .4, 0); DARK = ('#060607', 0, 0, 0); GLASS = ('#6e1a10', 1, 0, 0)
RUSTY = ('#4c2c19', .15, .5, 0); SOOT = ('#1b1a19', .1, .3, 0); PALE = ('#a2a29e', .55, .30, .3); PALE2 = ('#5e5e5b', .25, .3, .3); LACE = ('#c4c4be', .1, .3, .3); STR = (STRAP[0], .1, .4, 0); RED = ('#7a2418', .35, .3, 0)

# ---------------------------------------------------------------- more tools
def loft(b, P, col, k=.004, rnd=.006, **o):    # a slab along z whose height and width change on the way. P: (z, middle y, half height, half width), z going up
    P = np.array(P, float); z0, z1 = P[0, 0], P[-1, 0]
    def fn(x, y, z):
        c, hy, hx = [np.interp(z, P[:, 0], P[:, i]).astype(np.float32) for i in (1, 2, 3)]; r = np.minimum(np.minimum(hx, hy) * .98, rnd); q = [np.abs(x) - hx + r, np.abs(y - c) - hy + r, np.maximum(z0 - z, z - z1) + r]
        return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - r
    b.ap(fn, (-P[:, 3].max(), (P[:, 1] - P[:, 2]).min(), z0), (P[:, 3].max(), (P[:, 1] + P[:, 2]).max(), z1), col, k, **o)
def cyl(b, z0, z1, r, y, col, k=.003, x=0, rnd=.003, **o): b.disc((x, y, z0), (x, y, z1), r, col, k, rnd, **o)
def wound(b, z0, z1, grow, col, k=.002, slant=0, **o):       # tape or rag wound round whatever is there already, between two places along z
    B = b.D.copy(); lo, st, n = b.lo, b.step, b.D.shape
    def fn(x, y, z): i = [np.clip(np.rint((v - lo[j]) / st).astype(int), 0, n[j] - 1) for j, v in enumerate((x, y, z))]; return np.maximum(B[i[0], i[1], i[2]] - grow, np.abs(z + slant * y - (z0 + z1) / 2) - (z1 - z0) / 2)
    b.ap(fn, (lo[0], lo[1], z0 - .03), (lo[0] + st * n[0], lo[1] + st * n[1], z1 + .03), col, k, **o)
def rags(b, z0, z1, n, col=WRAP, grow=.0035):   # turns of rag, each a little over the last
    w = (z1 - z0) / n
    for i in range(n): wound(b, z0 + i * w, z0 + (i + 1.15) * w, grow * (1, .55, .85)[i % 3], col, .0015, .25)
def groove(b, P, r, col=DARK, k=.002): b.tube(P, r, col, k, op='cut')
def rivet(b, x, y, z, r=.0042, col=IRON):       # a round head on the side of something. Turned, so it stays round on a coarse gun
    b.turned.append(((x, y, z), (math.copysign(1, x), 0, 0), [(.0003, r * .80), (r * .45, r * .72), (r * .82, r * .45), (r, 0), (r, -r * .5), (r, -r * 1.2)], col, col, (1.35, 1.3, 1.15, .95, .7, .55), 12))
def bar(b, p0, p1, r, col):                     # a round bar let into a side, for ribs and serrations. Turned as well: cut grooves came out ragged
    p0, p1 = np.array(p0, float), np.array(p1, float); h = np.linalg.norm(p1 - p0) / 2; k = min(h * .4, r * 1.2)
    b.turned.append(((p0 + p1) / 2, p1 - p0, [(.0003, h), (r * .65, h - k * .25), (r, h - k), (r, k - h), (r * .65, k * .25 - h), (.0003, -h)], col, col, (.8, .9, 1.1, 1.1, .9, .8), 8))

# ---------------------------------------------------------------- the shared grip. Local space: y up along the grip, leaning 20 degrees
LEAN = -20; GRIP = At(0, -.055, .034) @ Ro(LEAN)
def g(*p): from_ = GRIP @ cs.Matrix.Translation(p); return tuple(from_.translation)
def mbox(b, M, h, col, k=.004, rnd=.006, **o): h = np.array(h, float); b.ap(lambda x, y, z: rbox(x, y, z, h, rnd), -h, h, col, k, M=M, **o)
# its outline: (y along the grip, middle z, half depth, half width). It flares at the top and carries on up into the receiver, so there's never a gap
OUTLINE = [(-.069, .0030, .0236, .0158), (-.058, .0022, .0230, .0162), (-.036, .0004, .0212, .0158), (-.010, .0008, .0220, .0170), (.016, -.0002, .0206, .0156), (.036, .0008, .0218, .0146), (.052, .0035, .0275, .0144), (.078, .0060, .0400, .0148)]
PLOW = [(-.072, .0120, .0262, .0172), (-.058, .0085, .0244, .0176), (-.036, .0030, .0208, .0160), (-.010, .0005, .0204, .0160), (.016, -.0004, .0202, .0150), (.036, .0010, .0222, .0136), (.056, .0040, .0290, .0128), (.090, .0070, .0390, .0124)]      # an old revolver's, sweeping back at the bottom
def smax(a, b, k): h = np.clip(.5 + .5 * (a - b) / k, 0, 1); return b * (1 - h) + a * h + k * h * (1 - h)
def handle(b, col, top=.012, outline=OUTLINE, k=.008, ribs=None, panel=None, screws=None):      # top: how high it goes inside the gun. ribs: bars to hold on to. panel: a cheek of another clay on both sides
    T = cs.curve(outline, 6); c, s = math.cos(math.radians(LEAN)), math.sin(math.radians(LEAN)); y0 = T[0, 0]
    def solid(x, y, z, grow=0):
        cz, hz, hx = [np.interp(y, T[:, 0], T[:, i]).astype(np.float32) + (grow if i > 1 else 0) for i in (1, 2, 3)]; r = (np.abs(x / hx) ** 2.6 + np.abs((z - cz) / hz) ** 2.6) ** (1 / 2.6)
        return smax(smax((r - 1) * hx, y0 - y, .006), (y * c - z * s - .055) - top, .003)
    lo, hi = (-.02, y0, -.045), (.02, T[-1, 0], .05); b.ap(solid, lo, hi, col, k, M=GRIP)
    if panel: b.ap(lambda x, y, z: smax(smax(solid(x, y, z, .0011), np.abs(y + .017) - .043, .003), np.abs(z - .0008) - .0158, .003), lo, hi, panel, .0008, M=GRIP)
    wide = lambda y: float(np.interp(y, T[:, 0], T[:, 3]))
    if ribs:                              # five round bars let into each side
        for q in (-1, 1):
            for i in range(5): y = -.050 + i * .0125; x_ = q * (wide(y) + (.0008 if panel else -.0003)); bar(b, g(x_, y, -.0110), g(x_, y, .0126), .0025, ribs)
    if screws:
        for q in (-1, 1): s_ = g(q * wide(-.012), -.012, .001); rivet(b, *s_, .0044, screws)
def wound_grip(b, col):       # the wood stands a hair proud of the metal it's screwed to
    B = b.D.copy(); lo, st, n = b.lo, b.step, b.D.shape; I = np.linalg.inv(np.array(GRIP))
    def fn(x, y, z): i = [np.clip(np.rint((v - lo[j]) / st).astype(int), 0, n[j] - 1) for j, v in enumerate((x, y, z))]; u, w = [I[r, 0] * x + I[r, 1] * y + I[r, 2] * z + I[r, 3] for r in (1, 2)]; return np.maximum(B[i[0], i[1], i[2]] - .0012, u - .034 + .30 * w)
    b.ap(fn, (-.025, -.14, -.01), (.025, .02, .09), col, .0008)
def trigger(b, col=GUN2):
    f = max(0, b.step - .0018) * .9       # coarser lumps need a thicker wire, or it breaks up
    b.tube([(0, .006, -.067), (0, -.026, -.071), (0, -.041, -.056), (0, -.0415, -.022), (0, -.034, .008)], .0042 + f, col, .002); b.tube([(0, .006, -.032), (0, -.014, -.038), (0, -.030, -.034)], [.0052 + f, .0046 + f, .0038 + f], IRON, .002)
def rifle():
    b = Lump((-.075, -.16, -1.10), (.075, .19, .47), .0026, .6)
    loft(b, [(-.58, .006, .018, .017), (-.52, .004, .022, .024), (-.30, .003, .023, .0255), (-.18, .000, .026, .026), (-.05, .010, .020, .022), (.06, .018, .020, .019), (.13, .010, .026, .018), (.20, -.012, .040, .0205), (.32, -.034, .058, .0225), (.425, -.046, .070, .0235)], WOOD, .006, .013)
    handle(b, WOOD, k=.014, screws=IRON); trigger(b)
    loft(b, [(.418, -.046, .073, .0245), (.446, -.047, .073, .0235)], RUBBER[:3] + (0,), .003, .009); loft(b, [(.24, .032, .014, .017), (.39, .028, .017, .018)], WRAP, .006, .010)      # butt pad, a cheek rest of rag
    groove(b, [(-.030, -.005, .20), (-.030, -.03, .30), (-.030, -.02, .37)], .0065); groove(b, [(.030, .012, -.50), (.029, .006, -.44), (.031, .010, -.36)], .0055)                                      # cracks in the wood
    cyl(b, -.29, .115, .0225, .036, GUN, .004); b.box((0, .050, -.09), (.0135, .010, .19), GUN, .003, rnd=.004); b.box((.020, .040, -.045), (.010, .011, .042), DARK, .002, rnd=.003, op='cut')                 # receiver, its port
    cyl(b, -.98, -.28, .0122, .036, BARREL, .003); cyl(b, -.36, -.28, .0165, .036, GUN, .004); cyl(b, -1.075, -.955, .0205, .036, BARREL, .004, rnd=.006)
    for i in range(3): z = -1.045 + i * .027; b.box((0, .036, z), (.03, .0075, .0062), DARK, .002, rnd=.002, op='cut')
    cyl(b, -1.10, -1.045, .0095, .036, DARK, .001, op='cut')
    rags(b, -.80, -.67, 5); b.tube([(.012, .026, -.715), (.022, .004, -.708), (.018, -.028, -.712)], [.006, .0055, .003], WRAP, .004); wound(b, -.535, -.505, .0025, YELLOW, .001); wound(b, -.225, -.20, .0025, YELLOW, .001)      # rag round the barrel, one end hanging
    b.box((0, -.034, -.150), (.0165, .026, .045), GUN2, .004, (-4, 0, 0), rnd=.006); b.box((0, -.061, -.148), (.018, .005, .048), GUN2, .002, (-4, 0, 0), rnd=.004)                                          # its little magazine
    # the thermal scope: a fat tube with a box of electronics strapped on
    cyl(b, -.20, .030, .0215, .120, GUN2, .003); cyl(b, -.310, -.195, .0350, .120, GUN2, .010, rnd=.006); cyl(b, .020, .088, .0275, .120, GUN2, .006, rnd=.006); cyl(b, -.33, -.292, .0285, .120, DARK, .001, op='cut'); b.ball((0, .120, -.290), (.028, .028, .008), GLASS, .001); cyl(b, .078, .11, .0205, .120, DARK, .001, op='cut')
    for z in (-.150, -.010): b.box((0, .078, z), (.0125, .024, .012), GUN, .004, rnd=.004); b.ring((0, .120, z), .0225, .0050, GUN, .002)
    b.box((-.037, .122, -.095), (.020, .024, .046), OLIVE, .003, (0, 0, 4), rnd=.006);
    b.disc((0, .135, -.075), (0, .156, -.075), .0125, GUN, .002, .003); b.hose([(-.044, .102, -.055), (-.046, .078, -.03), (-.032, .058, .02), (-.020, .048, .055)], .0050, RUBBER[:3] + (0,), 7, .002)
    for z in (-.135, -.060): rivet(b, -.056, .136, z)
    b.bake('RIFLE', 9000, .8)
    b = Lump((-.03, -.03, -.06), (.10, .06, .16), .0020, .6)       # the bolt, on its own so it can be worked. Origin on the bolt's axis, where the handle comes out
    cyl(b, -.045, .118, .0130, 0, IRON, .002); b.disc((0, 0, .112), (0, 0, .132), .0165, GUN, .002, .004); b.tube([(.010, -.002, 0), (.036, -.010, .004), (.060, -.022, .010)], [.0070, .0060, .0062], IRON, .004); b.ball((.066, -.026, .012), .0135, IRON, .004)
    b.bake('BOLT', 330, .5)

def smg():
    b = Lump((-.065, -.14, -.375), (.065, .10, .185), .0022, .5)
    loft(b, [(-.165, .028, .029, .0185), (-.02, .029, .028, .0190), (.082, .032, .025, .0185)], GUN, .004, .008); b.box((0, -.001, -.010), (.0150, .0060, .062), GUN, .004, rnd=.004); handle(b, GUN2, .010, ribs=DARK); trigger(b); cyl(b, -.20, .085, .0170, .046, GUN, .005)
    loft(b, [(-.288, .025, .022, .0245), (-.272, .025, .0245, .0280), (-.185, .026, .0250, .0280), (-.168, .028, .024, .0225)], GUN2, .004, .012)                # fore-end, wide enough to fill the hand
    for s in (-1, 1):
        for i in range(4): bar(b, (s * .0274, .016, -.256 + i * .0215), (s * .0274, .038, -.260 + i * .0215), .0030, DARK)
    cyl(b, -.345, -.27, .0098, .030, BARREL, .002); cyl(b, -.352, -.322, .0150, .030, BARREL, .003, rnd=.004); cyl(b, -.37, -.335, .0072, .030, DARK, .001, op='cut'); cyl(b, -.292, -.16, .0088, .0545, GUN, .003)      # barrel, cocking tube
    b.tube([(-.004, .056, -.262), (-.028, .062, -.262)], [.0052, .0058], IRON, .002); b.box((0, -.002, -.099), (.0165, .015, .027), GUN, .004, rnd=.006); b.box((0, -.018, -.099), (.0118, .008, .0215), DARK, .001, rnd=.003, op='cut')     # cocking knob, magazine well
    b.ring((0, .0625, -.272), .0092, .0030, GUN, .002); b.tube([(0, .048, -.272), (0, .0625, -.272)], .0022, IRON, .001); b.disc((0, .056, .040), (0, .056, .062), .0085, GUN, .003, .003); b.box((0, .066, .052), (.0022, .008, .02), DARK, .001, rnd=.001, op='cut')      # sights
    b.box((.0165, .038, -.055), (.008, .010, .026), DARK, .002, rnd=.003, op='cut'); b.tube([(.017, .030, -.03), (.019, .030, -.075)], .0025, IRON, .001); rivet(b, -.0195, .006, -.005, .006); rivet(b, .0195, .006, -.005, .006); rivet(b, -.0195, .014, .055); rivet(b, .0195, .014, .055)
    wound(b, -.158, -.138, .0020, YELLOW, .001, .15)
    loft(b, [(.074, .034, .0275, .0205), (.096, .034, .0265, .0195)], GUN2, .002, .007); cyl(b, .092, .108, .0125, .046, IRON, .003); b.ring((0, .016, .104), .0085, .0028, IRON, .001, (0, 90, 0))       # no stock: an end cap, its nut and a ring for a sling
    b.bake('SMG', 6500, .7)
    b = Lump((-.03, -.21, -.17), (.03, .02, -.05), .0020, .5)      # its magazine, curving forward
    Q = [(-.006, -.099, 0), (-.050, -.101, 3), (-.092, -.106, 8), (-.132, -.114, 13), (-.168, -.124, 17)]
    for (y, z, a) in cs.curve(Q, 3): b.box((0, y, z), (.0112, .022, .0195), GUN2, .004, (a, 0, 0), rnd=.005)
    b.box((0, -.193, -.132), (.0135, .0065, .0235), GUN, .002, (17, 0, 0), rnd=.004)
    for s in (-1, 1): groove(b, [(s * .0125, -.03, -.100), (s * .0125, -.10, -.107), (s * .0125, -.165, -.123)], .0026, None)      # a pressed rib, not a slot
    b.box((0, -.118, -.111), (.0120, .011, .0208), YELLOW, .001, (11, 0, 0), rnd=.006); b.tube([(0, .004, -.088), (0, .004, -.106)], [.0055, .003], BRASS, .001)
    b.bake('SMAG', 360, .5)

def pistol():                                  # a chunky service pistol in three pieces: frame, slide, magazine
    b = Lump((-.04, -.145, -.185), (.04, .085, .085), .0017, .42)
    loft(b, [(-.142, .010, .0085, .0125), (-.075, .009, .0110, .0138), (.030, .007, .0130, .0142), (.052, .011, .0080, .0125)], GUN2, .004, .005); b.box((0, .0190, -.046), (.0100, .0070, .094), GUN2, .002, rnd=.002); handle(b, GUN2, .014, ribs=DARK, panel=WOOD2); trigger(b)      # rails that run up inside the slide, so no light gets between them
    b.tube([(0, .004, .040), (0, .000, .060), (0, -.006, .068)], [.0115, .0100, .0065], GUN2, .005)        # the tang over the hand
    cyl(b, -.166, .0, .0082, .0385, BARREL, .001, rnd=.002); cyl(b, -.18, -.120, .0054, .0385, DARK, .001, op='cut'); b.box((0, .0375, -.042), (.0085, .0100, .0205), IRON, .001, rnd=.003)      # barrel and chamber, seen through the slide
    mbox(b, GRIP @ At(0, -.066, 0), (.0118, .010, .0170), DARK, .001, .003, op='cut'); b.box((-.0150, .008, -.020), (.0030, .0040, .0130), IRON, .001, (0, 0, 0), rnd=.002)     # an open well, slide catch
    for z in (-.060, .030): rivet(b, .0142, .008, z, .0034); rivet(b, -.0142, .008, z, .0034)
    for z in (-.128, -.114, -.100): groove(b, [(-.014, .0015, z), (.014, .0015, z)], .0022)
    b.bake('PISTOL', 3400, .5)
    b = Lump((-.03, .005, -.175), (.03, .085, .075), .0016, .42)
    loft(b, [(-.158, .036, .0170, .0140), (-.146, .0375, .0185, .0160), (.030, .0380, .0190, .0165), (.054, .0370, .0175, .0150)], GUN, .003, .0052)
    cyl(b, -.17, -.125, .0100, .0385, DARK, .001, op='cut'); b.box((.0065, .0520, -.042), (.0125, .0125, .0225), DARK, .0015, rnd=.003, op='cut')
    for s in (-1, 1):
        for i in range(5): bar(b, (s * .0160, .026, .011 + i * .0076), (s * .0160, .050, .007 + i * .0076), .0019, DARK)
        for i in range(3): bar(b, (s * .0156, .027, -.137 + i * .0076), (s * .0156, .049, -.141 + i * .0076), .0019, DARK)
    b.box((0, .0590, -.140), (.0024, .0055, .0050), GUN2, .001, rnd=.0015); b.ball((0, .0618, -.1345), .0022, ('#c9a13a', .5, 0, 0), .0006); b.box((0, .0585, .040), (.0098, .0058, .0055), GUN2, .001, rnd=.002); b.box((0, .0640, .040), (.0030, .0048, .010), DARK, .0006, rnd=.001, op='cut')
    wound(b, -.112, -.090, .0014, YELLOW, .0006, .18); b.ball((-.016, .044, -.02), (.004, .010, .018), RUSTY, .001, op='paint'); b.ball((.016, .030, .000), (.004, .007, .014), RUSTY, .001, op='paint'); b.tube([(-.0170, .046, -.075), (-.0172, .040, -.058)], .0010, None, .001, op='cut')
    b.bake('PSLIDE', 3400, .5)
    b = Lump((-.03, -.15, -.02), (.03, .03, .10), .0017, .42)
    mbox(b, GRIP @ At(0, -.005, 0), (.0105, .062, .0155), GUN, .002, .004); mbox(b, GRIP @ At(0, -.0705, -.001), (.0155, .0052, .0225), GUN2, .001, .004); b.tube([g(0, .060, .010), g(0, .060, -.010)], [.0050, .0030], BRASS, .001)
    for i in range(4): b.ball(g(-.0108, -.035 + i * .020, .004), .0022, DARK, .0006, op='cut')
    b.bake('PMAG', 260, .5)

def revolver():
    b = Lump((-.045, -.15, -.27), (.045, .10, .115), .0018, .45)
    loft(b, [(-.092, .030, .0290, .0115), (-.070, .030, .0300, .0125), (.012, .030, .0290, .0125), (.034, .020, .0230, .0110)], GUN, .003, .005); b.box((0, .030, -.036), (.03, .0265, .0325), DARK, .001, rnd=.003, op='cut')      # frame, with a window for the cylinder
    handle(b, GUN, .034, PLOW, .006); b.box((0, .030, -.036), (.03, .0265, .0325), DARK, .001, rnd=.003, op='cut'); b.box((0, -.0030, -.036), (.0112, .0055, .054), GUN, .003, rnd=.004)      # the frame itself runs down into the grip, a strap closes it under the cylinder, the wood sits on it
    b.ap(lambda x, y, z: np.maximum(y - .034 + .30 * z, -.09 - y), (-.03, -.09, -.05), (.03, .06, .06), WOOD, .001, op='paint', M=GRIP); wound_grip(b, WOOD); trigger(b, GUN)
    for q in (-1, 1): s_ = g(q * .0166, -.004, .001); rivet(b, *s_, .0046, BRASS)
    b.box((0, .0605, -.036), (.0085, .0045, .06), GUN, .002, rnd=.002); cyl(b, -.245, -.088, .0118, .044, BARREL, .003); cyl(b, -.236, -.088, .0072, .0225, GUN, .003); b.box((0, .034, -.165), (.0048, .013, .072), GUN, .002, rnd=.002); b.box((0, .0585, -.165), (.0040, .0050, .078), GUN, .002, rnd=.002); cyl(b, -.26, -.205, .0066, .044, DARK, .001, op='cut')
    for i in range(4): b.box((0, .058, -.120 - i * .024), (.02, .0030, .0052), DARK, .001, rnd=.0015, op='cut')
    b.tube([(0, .030, .030), (0, .048, .038), (0, .057, .046), (0, .058, .054)], [.0062, .0056, .0050, .0044], GUN2, .003); b.box((0, .0655, -.236), (.0020, .0050, .0060), ('#b98f2e', .4, 0, 0), .001, rnd=.0015); b.box((0, .0655, .012), (.0070, .0030, .0040), GUN2, .001, rnd=.001); b.box((0, .0675, .012), (.0018, .0030, .008), DARK, .0006, rnd=.0008, op='cut')
    rags(b, -.150, -.118, 2, WRAP, .0022); rivet(b, .0128, .012, -.080); rivet(b, -.0128, .012, -.080); rivet(b, .0125, .020, .018, .005)
    b.bake('REVOLVER', 3000, .5)
    b = Lump((-.035, -.035, -.045), (.035, .035, .045), .0015, .45)      # its cylinder, on its own axis
    cyl(b, -.0315, .0300, .0252, 0, GUN, .002, rnd=.003); cyl(b, -.034, .036, .0060, 0, IRON, .001)
    for i in range(6):
        a = i * math.pi / 3; c, s = math.cos(a), math.sin(a); f = a + math.pi / 6; b.tube([(math.cos(f) * .0275, math.sin(f) * .0275, -.034), (math.cos(f) * .0275, math.sin(f) * .0275, .006)], [.0062, .0050], GUN2, .001, op='cut')
        b.disc((c * .0158, s * .0158, -.04), (c * .0158, s * .0158, -.018), .0050, DARK, .0006, .001, op='cut'); b.disc((c * .0158, s * .0158, .024), (c * .0158, s * .0158, .0325), .0056, BRASS, .0008, .001)
    b.bake('RCYL', 900, .4)

def launcher():                                # a six-shot drum launcher made of plumbing
    b = Lump((-.09, -.15, -.67), (.09, .16, .40), .0030, .7)
    b.box((0, .020, -.015), (.0185, .022, .075), GUN2, .005, rnd=.008); handle(b, WOOD2, screws=IRON); trigger(b); cyl(b, -.215, -.072, .0120, .032, IRON, .002)
    cyl(b, -.198, -.090, .0660, .032, OLIVE, .003, rnd=.010); cyl(b, -.090, -.076, .0560, .032, GUN, .003, rnd=.005); cyl(b, -.215, -.198, .0600, .032, GUN, .003, rnd=.005)
    for i in range(6): a = (i + .5) * math.pi / 3; c, s = math.cos(a), math.sin(a); b.tube([(c * .072, .032 + s * .072, -.205), (c * .072, .032 + s * .072, -.085)], .0100, None, .004, op='cut')
    cyl(b, -.60, -.205, .0385, .045, GUN, .004, rnd=.005); cyl(b, -.635, -.575, .0455, .045, BARREL, .004, rnd=.007); cyl(b, -.66, -.52, .0320, .045, DARK, .001, op='cut'); b.ring((0, .045, -.45), .0385, .0060, GUN2, .003); b.ring((0, .045, -.245), .0390, .0070, GUN2, .003)
    loft(b, [(-.525, -.002, .016, .016), (-.50, -.004, .0190, .0245), (-.275, -.004, .0190, .0255), (-.250, -.002, .016, .018)], WOOD, .005, .012)
    for i in range(3): wound(b, -.565 + i * .022, -.552 + i * .022, .0022, (YELLOW, SOOT, YELLOW)[i], .0008, .35)
    b.box((0, .092, -.52), (.0030, .013, .0060), GUN, .002, rnd=.002); b.box((0, .108, -.225), (.0130, .0150, .0040), GUN, .002, rnd=.003); b.box((0, .110, -.225), (.0060, .0080, .01), DARK, .001, rnd=.002, op='cut'); b.box((0, .092, -.225), (.0100, .010, .0100), GUN, .003, rnd=.003)
    loft(b, [(.050, .020, .020, .0165), (.10, .016, .019, .0165), (.18, -.004, .030, .0190), (.31, -.018, .056, .0210)], WOOD, .006, .012); loft(b, [(.300, -.018, .060, .0225), (.330, -.018, .060, .0215)], RUBBER[:3] + (0,), .003, .009); rags(b, .150, .215, 3)
    for s in (-1, 1): rivet(b, s * .0195, .030, .010, .0055); rivet(b, s * .0195, .012, .035, .0045)
    b.ball((.030, .062, -.36), (.020, .014, .05), RUSTY, .001, op='paint'); b.ball((-.036, .05, -.30), (.010, .02, .03), RUSTY, .001, op='paint')
    b.bake('LAUNCHER', 8000, .8)

def rpg():
    b = Lump((-.115, -.15, -.90), (.115, .20, .57), .0036, .8)
    cyl(b, -.77, .42, .0500, .066, OLIVE, .003, rnd=.006); b.tube([(0, .066, .40), (0, .066, .470), (0, .066, .535)], [.050, .060, .084], OLIVE, .006, 3); cyl(b, .515, .60, .20, .066, None, .002, op='cut'); b.tube([(0, .066, .42), (0, .066, .55)], [.030, .072], DARK, .001, 3, op='cut')
    cyl(b, -.795, -.745, .0575, .066, GUN, .004, rnd=.007); cyl(b, -.82, -.62, .0415, .066, DARK, .001, op='cut'); b.tube([(0, .066, -.66), (0, .066, -.76), (0, .066, -.835), (0, .066, -.865)], [.036, .036, .022, .008], RED, .002, 5); b.ball((0, .066, -.868), .0085, BRASS, .002)      # the rocket's nose looks out
    cyl(b, -.17, .19, .0590, .066, WOOD, .003, rnd=.010)                                                      # a wooden shroud against the heat
    for z in (-.11, .02, .13): groove(b, [(.061, .02, z), (.063, .07, z + .004), (.045, .115, z)], .0035)
    for z in (-.175, .195): b.ring((0, .066, z), .0570, .0070, GUN2, .003)
    b.box((0, .006, -.012), (.0165, .015, .064), GUN2, .004, rnd=.006); handle(b, WOOD2, screws=IRON); trigger(b)
    loft(b, [(-.545, .004, .013, .016), (-.525, -.001, .0185, .0245), (-.275, -.001, .0185, .0255), (-.255, .004, .013, .018)], WOOD2, .006, .012); b.ring((0, .066, -.235), .0520, .0065, GUN2, .003); b.ring((0, .066, -.565), .0520, .0065, GUN2, .003)
    for i in range(3): wound(b, -.700 + i * .024, -.686 + i * .024, .0024, (YELLOW, SOOT, YELLOW)[i], .0008, .3)
    rags(b, .245, .345, 4); b.tube([(.045, .030, .30), (.058, .0, .31), (.050, -.040, .30)], [.008, .007, .004], WRAP, .005)
    b.box((-.058, .118, -.185), (.0200, .030, .050), GUN2, .004, (0, 0, 8), rnd=.007); b.box((-.044, .090, -.185), (.010, .018, .020), GUN, .004, rnd=.004); b.disc((-.060, .122, -.238), (-.060, .122, -.262), .0170, GUN, .003, .004); b.disc((-.060, .122, -.27), (-.060, .122, -.252), .0125, DARK, .001, .002, op='cut'); b.ball((-.060, .122, -.250), (.0122, .0122, .004), GLASS, .001); b.disc((-.060, .122, -.137), (-.060, .122, -.118), .0150, RUBBER[:3] + (0,), .003, .004)     # sight
    b.box((0, .122, -.70), (.0030, .012, .0060), GUN, .002, rnd=.002); b.ball((.044, .09, -.42), (.018, .03, .06), RUSTY, .001, op='paint'); b.ball((-.046, .05, -.50), (.018, .02, .04), RUSTY, .001, op='paint')
    b.bake('RPG', 9000, .9)

def rail():                                    # two rails, a row of coils, a car battery's worth of capacitors
    b = Lump((-.10, -.15, -1.08), (.10, .17, .36), .0031, .7)
    handle(b, GUN2, ribs=DARK); trigger(b); loft(b, [(-.24, .038, .040, .0290), (-.20, .038, .046, .0330), (.04, .036, .044, .0320), (.10, .030, .034, .0260)], GUN2, .004, .010); wound(b, -.232, -.212, .0020, YELLOW, .0008, .25)
    for y in (.012, .064): b.box((0, y, -.62), (.0125, .0085, .42), IRON, .003, rnd=.004); b.box((0, y + (.0065 if y < .03 else -.0065), -.72), (.0055, .0050, .34), COPPER, .001, rnd=.002)
    for i in range(7):
        z = -.305 - i * .095; b.box((0, .038, z), (.0230, .042, .0110), GUN, .003, (0, 0, (-3, 2, 4, -2, 0, 3, -4)[i]), rnd=.007); b.box((0, .038, z), (.0075, .0155, .03), DARK, .001, rnd=.004, op='cut'); wound(b, z - .0070, z + .0070, .0030, COPPER, .0008)
    b.box((0, .038, -1.030), (.0270, .046, .0190), BARREL, .003, rnd=.007); b.box((0, .038, -1.045), (.0085, .0165, .05), DARK, .001, rnd=.004, op='cut')
    loft(b, [(-.545, -.012, .013, .016), (-.525, -.012, .0165, .0245), (-.275, -.012, .0165, .0255), (-.255, -.010, .013, .018)], RUBBER[:3] + (0,), .003, .010)
    for i in range(4): groove(b, [(-.03, -.030, -.50 + i * .065), (.03, -.030, -.50 + i * .065)], .0035)
    for i, (z, c) in enumerate(((-.165, YELLOW), (-.115, RED), (-.065, YELLOW))): b.disc((-.030, .046, z), (-.030, .098 + .006 * (i == 1), z), .0215, c, .003, .006); b.disc((-.030, .092, z), (-.030, .110, z), .0100, IRON, .002, .003)      # capacitors
    b.hose([(-.030, .110, -.165), (-.012, .138, -.215), (.006, .124, -.29), (.004, .088, -.315)], .0068, RUBBER[:3] + (0,), 8, .002); b.hose([(-.030, .108, -.065), (.004, .132, -.03), (.022, .100, .03), (.018, .066, .06)], .0068, RUBBER[:3] + (0,), 8, .002)
    b.box((.024, .096, -.110), (.0150, .020, .040), GUN, .003, (0, 0, -6), rnd=.005); b.disc((.030, .098, -.074), (.030, .098, -.062), .0110, BRASS, .001, .002); b.disc((.030, .098, -.066), (.030, .098, -.058), .0085, GLASS, .001, .002)       # a dial, turned to whoever holds it
    loft(b, [(.09, .028, .026, .0210), (.13, .020, .022, .0175), (.20, .000, .036, .0195), (.29, -.014, .058, .0215)], OLIVE, .005, .010); loft(b, [(.282, -.014, .062, .0230), (.312, -.014, .062, .0220)], RUBBER[:3] + (0,), .003, .009); rags(b, .135, .180, 2)
    for s in (-1, 1): rivet(b, s * .0335, .012, -.17, .0050); rivet(b, s * .0325, .012, .02, .0050)
    b.bake('RAIL', 8500, .7)

def thrown():
    b = Lump((-.17, -.17, -.54), (.17, .17, .50), .0045, 1.)       # the rocket, nose toward -z
    cyl(b, -.21, .42, .0560, 0, OLIVE, .004, rnd=.010); b.tube([(0, 0, -.16), (0, 0, -.27), (0, 0, -.40), (0, 0, -.485)], [.066, .064, .036, .012], RED, .008); b.ball((0, 0, -.492), .015, BRASS, .004); cyl(b, .40, .475, .044, 0, GUN, .006, rnd=.006); cyl(b, .43, .50, .033, 0, DARK, .001, op='cut')
    for z, c in ((-.140, YELLOW), (.12, SOOT)): wound(b, z, z + .045, .0040, c, .0015)
    for i in range(4): b.ap(lambda x, y, z: np.maximum(rbox(x, y, z, np.array((.0085, .055, .085)), .007), (y - .05) * .6 - (z + .0) * .75 - .055), (-.0085, -.055, -.085), (.0085, .055, .085), GUN2, .008, M=Ro(0, 0, 45 + 90 * i) @ At(0, .092, .365))
    b.ball((.05, .02, .22), (.02, .03, .08), RUSTY, .001, op='paint'); b.bake('ROCKET', 800, 1.)
    b = Lump((-.15, -.15, -.15), (.15, .17, .15), .0042, 1.)       # a grenade, blown up a bit so you can see it coming
    b.ball((0, -.005, 0), (.088, .096, .088), OLIVE, .01)
    for y in (-.045, .0, .045): b.ring((0, y, 0), .0935 * math.sqrt(1 - (y / .1) ** 2), .0065, None, .006, (90, 0, 0), op='cut')
    for i in range(6): a = i * math.pi / 3; groove(b, [(math.cos(a) * r, y, math.sin(a) * r) for y, r in ((-.075, .058), (-.04, .083), (0, .092), (.04, .083), (.070, .062))], .0062, None, .006)
    b.disc((0, .080, 0), (0, .118, 0), .034, GUN, .005, .006); b.tube([(.022, .118, 0), (.060, .108, 0), (.094, .058, .005), (.106, .000, .008)], [.0100, .0100, .0095, .0085], IRON, .004); b.ring((-.050, .112, 0), .022, .0052, BRASS, .002, (20, 0, 0)); b.bake('GREN', 620, 1.)
    b = Lump((-.05, -.06, -.33), (.05, .06, .05), .0015, .45)      # the throwing knife: ground from an old file
    B = np.array([(-.312, -.012, .0025), (-.300, -.011, .0060), (-.262, -.004, .0155), (-.20, .000, .0205), (-.128, .000, .0190), (-.105, .000, .0135)])
    def blade(x, y, z): c, h = np.interp(z, B[:, 0], B[:, 1]), np.interp(z, B[:, 0], B[:, 2]); q = np.clip((c + h - y) / (2 * h), 0, 1); hx = .0010 + .0030 * np.clip((1 - q) * 2.2, 0, 1); return np.maximum(np.maximum(np.abs(x) - hx, np.abs(y - c) - h), np.maximum(-.312 - z, z + .10)) * .9
    b.ap(blade, (-.004, -.03, -.313), (.004, .03, -.10), BLADE, .001); loft(b, [(-.114, 0, .0165, .0085), (-.100, 0, .0165, .0085)], GUN, .002, .004); loft(b, [(-.105, 0, .0140, .0115), (-.05, 0, .0168, .0148), (-.005, 0, .0150, .0125)], WOOD2, .003, .011)      # thick enough to fill a fist
    for i in range(9): z = -.098 + i * .0105; wound(b, z, z + .0092, .0018, STR if i % 4 else WRAP, .0008, .25)
    cyl(b, -.006, .012, .0170, 0, GUN, .002, rnd=.005); b.disc((-.03, 0, .003), (.03, 0, .003), .0062, DARK, .001, .001, op='cut'); b.tube([(.003, .012, -.13), (.004, .016, -.20)], .0012, SOOT, .001, op='paint'); b.ball((.004, -.004, -.225), (.004, .010, .02), RUSTY, .001, op='paint'); b.bake('KNIFE', 1500, .35)
    b = Lump((-.17, -.035, -.17), (.17, .035, .17), .0030, .5)     # a frisbee rolled out of one lump: domed, a fat rim, hollow below. Pale, the game tints it
    b.ap(lambda x, y, z: np.maximum(np.abs(y - .013 + .30 * (x * x + z * z)) - .0062, np.hypot(x, z) - .145), (-.146, -.02, -.146), (.146, .02, .146), PALE, .002); b.ring((0, -.002, 0), .1400, .0118, PALE, .004, (90, 0, 0)); b.ring((0, -.008, 0), .1405, .0085, PALE, .003, (90, 0, 0))
    for r in (.052, .086, .108): y = .013 - .30 * r * r + .0070; b.ring((0, y, 0), r, .0022, PALE2, .0015, (90, 0, 0), op='cut')
    b.ap(lambda x, y, z: np.maximum(np.abs(np.arctan2(z, x)) * np.hypot(x, z) - .034, .088 - np.hypot(x, z)), (.08, -.03, -.04), (.16, .03, .04), PALE2, .001, op='paint'); b.ball((0, .020, 0), (.030, .012, .030), PALE2, .001, op='paint')
    for x, z in ((-.055, .062), (-.070, -.045), (.03, -.095)): b.ball((x, .024, z), (.016, .0085, .012), None, .004, (0, x * 900, 0), op='cut')      # thumbprints
    b.bake('DISC', 1700, .5)

def bat():
    b = Lump((-.075, -.075, -.90), (.075, .075, .05), .0026, .6)
    b.tube([(0, 0, 0), (0, 0, -.22), (.001, 0, -.40), (0, .001, -.55), (0, 0, -.70), (0, 0, -.838)], [.0160, .0162, .0205, .0290, .0350, .0355], WOOD, .003, 5); b.ball((0, 0, -.840), (.0345, .0345, .026), WOOD, .006); b.ball((0, 0, .006), (.0275, .0275, .0165), WOOD, .006)
    for i in range(9): wound(b, -.236 + i * .0245, -.236 + (i + 1.1) * .0245, .0024 if i % 2 else .0014, STR, .001, .4)
    wound(b, -.585, -.535, .0026, YELLOW, .001, .15); groove(b, [(.020, .026, -.50), (.022, .025, -.60), (.030, .022, -.72)], .0030, SOOT); groove(b, [(-.030, -.012, -.64), (-.034, -.014, -.74)], .0026, SOOT)
    for i, (z, a) in enumerate(((-.655, .4), (-.690, 2.5), (-.715, 4.3), (-.745, 1.3), (-.775, 5.4), (-.795, 3.3), (-.815, .2))):           # nails, not all of them straight
        c, s = math.cos(a), math.sin(a); t = (-.008, .010, .004, -.012, .006, .012, -.006)[i]; b.tube([(c * .026, s * .026, z), (c * .050, s * .050, z + t * .4), (c * .064, s * .064, z + t)], [.0034, .0032, .0022], RUSTY if i % 3 else IRON, .002, 3); c, s = -c, -s; b.ball((c * .0350, s * .0350, z), .0062, IRON, .0015)
    b.ball((.0, .030, -.79), (.024, .012, .045), ('#3a0f0a', .5, .3, 0), .001, op='paint'); b.ball((-.028, -.01, -.70), (.012, .02, .03), ('#3a0f0a', .5, .3, 0), .001, op='paint'); b.bake('BAT', 2400, .8)

def glove():                                   # a real boxing glove, a right hand: knuckles toward -z, thumb on the left. Pale, the game tints it
    b = Lump((-.27, -.24, -.36), (.24, .24, .33), .0050, 1.3); PALE, PALE2, LACE = [(c, 1.04, .1, .3) for c in ('#a2a29e', '#5e5e5b', '#d4d4ce')]      # shine over 1: the shader's smooth leather
    # the mitt: one long pillow that starts at the wrist, swells over the knuckles and curls back under to the fingertips
    Q = cs.curve([(0, -.006, .115), (0, .008, .030), (0, .026, -.060), (0, .020, -.135), (0, -.040, -.170), (0, -.085, -.125)], 8); R = np.interp(np.linspace(0, 5, len(Q)), range(6), [.108, .134, .152, .150, .124, .088])
    b.ap(lambda x, y, z: polydist(x / 1.14, y, z, Q, R), (-.19, -.19, -.31), (.19, .19, .23), PALE, .03)
    b.tube([(-.13, -.158, -.030), (0, -.172, -.042), (.13, -.150, -.030)], .016, None, .035, op='cut')      # the fold between fingertips and palm
    b.tube([(0, -.004, .09), (0, -.004, .16), (0, -.004, .285)], [.112, .110, .126], PALE, .030, 5)            # the cuff
    B = b.D.copy(); lo, st, n = b.lo, b.step, b.D.shape
    def skin(x, y, z): i = [np.clip(np.rint((v - lo[j]) / st).astype(int), 0, n[j] - 1) for j, v in enumerate((x, y, z))]; return B[i[0], i[1], i[2]]
    whole = ((-.26, -.23, -.35), (.23, .23, .32))
    b.ap(lambda x, y, z: np.maximum(np.hypot(skin(x, y, z), y + .030 + .10 * z) - .0062, z - .125), *whole, PALE2, .004)      # piping all the way round, where the back is sewn to the palm
    b.tube([(-.112, -.052, .085), (-.158, -.058, .020), (-.176, -.052, -.060), (-.158, -.046, -.128)], [.050, .058, .058, .047], PALE, .010, 8)      # the thumb, sewn on along the side
    b.tube([(-.140, -.004, .040), (-.178, .004, -.020), (-.190, .002, -.080), (-.168, -.006, -.145)], .0050, PALE2, .004, 8)                         # its own seam
    b.ap(lambda x, y, z: np.maximum(np.abs(skin(x, y, z) - .004) - .008, np.abs(z - .185) - .036), *whole, PALE2, .005)                               # a wide strap round the wrist
    b.ap(lambda x, y, z: np.maximum.reduce([np.abs(skin(x, y, z) - .014) - .008, np.abs(z - .185) - .031, np.abs(x - .020) - .058, -y]), *whole, LACE, .005)      # its end, stuck down on top
    b.ap(lambda x, y, z: np.hypot(skin(x, y, z), z - .283) - .0125, *whole, PALE2, .006); cyl(b, .296, .36, .3, 0, None, .004, op='cut'); b.tube([(0, -.004, .215), (0, -.004, .34)], [.070, .098], HOLE, .010, op='cut')      # a rolled lip, thick padding inside it
    b.turned.append(((0, -.004, .290), (0, 0, 1), [(.0770, -.030), (.0800, .000), (.0860, .0085), (.0940, .0095), (.1010, .0060), (.1050, -.006)], PALE2, HOLE, (.4, .7, 1.1, 1.25, 1.0, .75), 40))      # a round lip on the opening: it's what you look at all game
    b.mottle = 0; b.bake('GLOVE', 6000, .10)      # leather, stretched tight: hardly a dent in it

# ---------------------------------------------------------------- the hands. sleeve: your own, with a forearm on it; without: other people's, to go on the end of an arm (src/pose.h)
G = GLOVE
def arm(b, w, d, sleeve):
    w, d = np.array(w, float), np.array(d, float); d /= np.linalg.norm(d); p = lambda t: tuple(w + d * t)
    if not sleeve: b.ball(tuple(w), .037, G, .012); return
    b.tube([p(0), p(.045), p(.080)], [.034, .038, .044], G, .010); b.tube([p(.065), p(.145)], [.046, .055], G, .006); b.tube([p(.13), p(.25), p(.46)], [.049, .060, .070], SUIT, .008); b.disc(p(.126), p(.152), .0585, TAPE, .003, .007)
    u = np.array((0, 1., 0)); u -= d * (u @ d); u /= np.linalg.norm(u); b.box(tuple(w + d * .235 + u * .058), (.034, .012, .052), PLATE, .006, (math.degrees(math.asin(-d[1])), math.degrees(math.atan2(d[0], d[2])), 3), rnd=.010)
def hand_right(name, sleeve, tris):            # round the grip, the first finger on the trigger
    b = Lump((-.075, -.36 if sleeve else -.14, -.10), (.24 if sleeve else .08, .05, .52 if sleeve else .17), .0034 if sleeve else .0029)
    mbox(b, GRIP @ At(.0320, -.004, .010), (.0155, .041, .034), G, .010, .013); mbox(b, GRIP @ At(.0480, -.003, .002), (.0065, .029, .023), PLATE, .004, .006)
    b.tube([g(.017, .020, .0385), g(.015, -.008, .0400), g(.018, -.034, .0385)], [.0165, .0180, .0165], G, .010); b.tube([g(.022, .026, .040), g(.000, .0305, .0385), g(-.016, .030, .0330)], [.0160, .0150, .0140], G, .008)      # the heel of the hand and the web of the thumb, tight against the back of the grip
    for i in range(3): y = .0170 - .0212 * i; b.tube([g(.034, y, -.010), g(.024, y, -.030), g(.000, y, -.0352), g(-.022, y, -.0285), g(-.0287, y, -.004), g(-.0280, y, .003)], [.0140, .0138, .0132, .0127, .0116, .0105], G, .0026)
    b.tube([(.036, -.024, .012), (.032, -.019, -.022), (.020, -.017, -.048), (.004, -.018, -.0555)], [.0145, .0130, .0118, .0102], G, .0030)
    b.tube([g(.020, .026, .038), g(-.008, .034, .036), g(-.027, .036, .012), g(-.0285, .033, -.016)], [.0165, .0150, .0132, .0112], G, .005); b.tube([g(.026, -.006, .036), (.016, -.050, .112)], [.032, .034], G, .012); arm(b, (.016, -.050, .112), (.28, -.50, .82), sleeve); b.bake(name, tris, .5)
def hand_left(name, sleeve, tris):             # palm up under a fore-end. The origin is .0305 above the palm, in the middle of what lies in it
    b = Lump((-.33 if sleeve else -.09, -.38 if sleeve else -.12, -.08), (.08, .05, .46 if sleeve else .14), .0036 if sleeve else .0030)
    b.box((-.001, -.0465, .002), (.034, .0155, .042), G, .010, rnd=.013); b.box((-.001, -.0610, .000), (.024, .0060, .028), PLATE, .004, rnd=.005)
    for i in range(4): z = -.0325 + .0215 * i; b.tube([(.018, -.049, z), (.0345, -.042, z), (.0395, -.022, z), (.0352, .000, z)], [.0140, .0138, .0130, .0112], G, .0028)
    b.tube([(-.018, -.047, .032), (-.0365, -.032, .014), (-.0362, -.016, -.010), (-.0335, -.012, -.036)], [.0172, .0152, .0126, .0106], G, .006)      # the thumb lies along the side, pointing down the barrel
    b.tube([(0, -.059, .034), (-.022, -.072, .085)], [.033, .034], G, .012); arm(b, (-.022, -.072, .085), (-.48, -.49, .73), sleeve); b.bake(name, tris, .5)
def hand_support(name, sleeve, tris):          # the left hand folded over the right one on a pistol, thumb forward
    b = Lump((-.37 if sleeve else -.10, -.42 if sleeve else -.16, -.11), (.07, .03, .43 if sleeve else .14), .0036 if sleeve else .0030)
    mbox(b, GRIP @ At(-.0560, -.016, .006), (.0145, .040, .036), G, .010, .013); mbox(b, GRIP @ At(-.0710, -.015, .002), (.0060, .027, .024), PLATE, .004, .005)
    mbox(b, GRIP @ At(-.0320, -.016, .0250), (.0150, .036, .0165), G, .010, .011); b.tube([g(-.036, .010, .034), g(-.034, -.014, .037), g(-.038, -.038, .034)], [.0150, .0165, .0150], G, .008)      # its heel fills what the right hand leaves open
    for i in range(4): y = .0150 - .0208 * i; b.tube([g(-.053, y, -.020), g(-.036, y, -.048), g(-.002, y, -.0605), g(.030, y, -.051), g(.047, y, -.031)], [.0138, .0136, .0130, .0125, .0110], G, .0026)
    b.tube([g(-.048, .008, .032), g(-.047, .017, .002), (-.0290, -.012, -.022), (-.0232, .001, -.054)], [.0170, .0150, .0130, .0112], G, .006); b.tube([g(-.052, -.022, .030), (-.050, -.088, .085)], [.032, .034], G, .012); arm(b, (-.050, -.088, .085), (-.50, -.56, .66), sleeve); b.bake(name, tris, .5)
def hands():
    for own in (1, 0): hand_right('GUNR' if own else 'HANDR', own, 2000 if own else 520); hand_left('GUNL' if own else 'HANDL', own, 2000 if own else 460); hand_support('GUNP' if own else 'HANDP', own, 2000 if own else 460)

for f in (rifle, smg, pistol, revolver, launcher, rpg, rail, thrown, bat, glove, hands): f()
cs.write('clay_weapons', 'CLAYW')
