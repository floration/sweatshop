# Renders the inventory's pictures the way ../chest-nut makes its own (its tools/render.py: real 3D models, one light, dithered onto a small palette),
# but in this game's colors: ash, rust, olive, bone. 32 px is one cell. Writes assets/icons.bin (8-bit) and src/icons.inc (palette, where each one is).
#   blender -b -P tools/icons.py       build.bat does it when obj\icons.req exists. obj/icons/look.png is the sheet to look at, twice the size
import os, sys, re
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); CN = os.path.join(os.path.dirname(HERE), 'chest-nut'); OUT = os.path.join(HERE, 'obj', 'icons')
os.makedirs(OUT, exist_ok=True); sys.argv = [sys.argv[0], '--', 'none']; sys.dont_write_bytecode = True
__file__ = os.path.join(CN, 'tools', 'render.py')
_src = open(__file__, encoding='utf-8').read().split('\nLAVA = dict(globals())')[0].replace("'OPTIX'", "'CUDA'")
exec(compile(_src, __file__, 'exec'))
ART = OBJ = OUT                      # nothing of this goes into chest-nut's folders
EQUIPMENT.append('gear')             # clothes get chest-nut's kneading: soft, lumpy, dirty in the dents

HEX = '''#362a30 #2b2223 #0b0b0c #161617 #222324 #2f3132 #3d4041 #4d5152 #5f6465 #747979 #8b9090 #a3a7a5 #bcbfba #d4d5cc #e9e8dc
#1c1511 #2c2018 #3e2e21 #523d2b #684f38 #7f6347 #977b5b #b09672 #c7b18c #ddcca9 #6f6649 #8f8463 #b3a67f #d0c49c #e6dcb9
#2e150d #4a2314 #6a331c #8a4626 #a85d34 #c27a4c #2c0b0b #4c1211 #701a17 #94261f #b33c2e #cc6450
#1a1d12 #2a2e1c #3c4229 #515838 #69714a #848c61 #a3a87f #0f2417 #183c25 #235636 #33744a #57966a
#14212a #203442 #2f4b5c #446779 #648a99 #93b2b8 #3a2a0e #5c4416 #826222 #a88434 #c8a651 #e2cb84 #7d452c #b26a45 #d6936a
#8a6a14 #b8932a #dcbc4c #a04e1a #cf7426 #2a2430 #443b4c #655b6c #8a5a50 #b98576 #dab3a0'''.split()
PAL = np.array([[int(h[i:i + 2], 16) for i in (1, 3, 5)] for h in HEX], float) / 255; PLAB = lab(PAL)
_quantize = quantize
def quantize(rgb, strength): g = rgb @ np.array([.3, .59, .11]); return _quantize(g[..., None] + (rgb - g[..., None]) * .80 * np.array([1.0, 1.0, .96]), strength)      # the ash gets into everything

SPEC.update({
    'olive': ('#6a7048', '#30341e', 0, .7, 4, .35, 0), 'olive cloth': ('#6c7050', '#2e3220', 0, .95, 5, .4, 0), 'khaki': ('#a09068', '#5a4c32', 0, .95, 5, .4, 0), 'denim': ('#566a7c', '#26323e', 0, .95, 7, .35, 0), 'dirty white': ('#c8c2b0', '#7c7464', 0, .95, 4, .35, 0),
    'rubber': ('#3e4042', '#1a1b1c', 0, .7, 4, .25, 0), 'tin paint': ('#d8d8ce', '#a09c8c', .1, .5, 3, .15, 0), 'cross': ('#2c6844', '#1a4028', 0, .5, 3, .1, 0), 'pcb': ('#2c7a4a', '#174428', 0, .4, 3, .1, 0), 'chip': ('#2c2e30', '#161718', 0, .4, 3, .1, 0), 'solder': ('#d0d4d4', '#808686', .8, .35, 4, .1, 0),
    'pill bottle': ('#d07020', '#8a4210', 0, .2, 2, 0, .06), 'label': ('#dcd8c8', '#a8a290', 0, .8, 4, .1, 0), 'brown glass': ('#8a5420', '#3c200a', 0, .1, 2, 0, .06), 'beer glass': ('#4c7840', '#1c3416', 0, .1, 2, 0, .06), 'card': ('#a88c60', '#64502f', 0, .9, 4, .2, 0), 'tape gray': ('#90969a', '#565c60', .2, .5, 4, .15, 0), 'gunmetal2': ('#70767a', '#2c3032', .5, .45, 4, .3, 0),
    'cap blue': ('#40688a', '#1c3446', 0, .35, 3, .1, .02), 'plastic': ('#565a54', '#282b27', 0, .45, 3, .1, 0), 'battery': ('#3c4044', '#1e2022', .2, .4, 3, .1, 0), 'yellow paint': ('#c8a030', '#7c5c14', 0, .6, 4, .3, 0), 'lead tip': ('#b0745a', '#6a3a28', .7, .4, 4, .1, 0), 'army': ('#5a6040', '#2a2e1c', .1, .7, 4, .4, 0), 'dirty steel': ('#a0a4a4', '#4c4e4e', .6, .5, 4, .3, 0),
})
RU = 'bad rust'
def have(k): return ({**LOOT, **WEAR})[k][2]             # something chest-nut already has
def small(f, s=.94): return lambda: do(f, 0, 0, s)

# ------------------------------------------------------------------ the guns: the sculpted ones themselves, seen from their right side
GUNMAT = None
def inc(file, pre):
    t = open(os.path.join(HERE, 'src', file + '.inc')).read(); a, b, c = [t.split(f'{pre}_{k}[]')[1].split('};')[0] for k in 'VT'] + [t.split(f'{pre}_PART[]')[1]]
    V = np.array(re.findall(r'-?\d+', a.split('{', 1)[1]), float).reshape(-1, 7); T = np.array(re.findall(r'\d+', b.split('{', 1)[1]), float).reshape(-1, 8)
    return {m: (V, T, int(v), int(q), int(n)) for m, v, q, n in re.findall(r'\{ M_(\w+), (\d+), (\d+), (\d+) \}', c)}
MESH = {**inc('clay_weapons', 'CLAYW'), **inc('rifles', 'CLAYR')}
def model(parts, w, h, tip_=10, turn=0):               # parts: (name, (x, y, z)); scaled to fill w x h units, nose to the right
    P, F, C = [], [], []; n = 0
    for name, off in parts:
        V, T, v0, t0, nt = MESH[name]; t = T[t0:t0 + nt]; nv = int(t[:, :3].max()) + 1; v = V[v0:v0 + nv]; p = v[:, :3] / 10000 + np.array(off); P.append(p); F.append(t[:, :3].astype(int) + n); n += nv
        sh = v[:, 6][t[:, :3].astype(int)] / 128; C.append((t[:, 3:6] / 255)[:, None, :] * np.clip(sh, .25, 1.7)[..., None])
    solid(np.vstack(P), np.vstack(F), np.vstack(C), w, h, tip_, turn)
def solid(p, F, C, w, h, tip_=10, turn=0, bright=1.55):      # points in the gun's own space, triangles, a color for each of their corners
    q = np.stack([-p[:, 2], p[:, 1], p[:, 0]], 1)
    r = np.array(Rot(turn, 'Z') @ Rot(tip_, 'X'))[:3, :3]; q = q @ r.T; lo, hi = q.min(0), q.max(0); s = min((w - .14) / (hi[0] - lo[0]), (h - .14) / (hi[1] - lo[1])); q = (q - (lo + hi) / 2) * s
    me = bpy.data.meshes.new('gun'); me.from_pydata(q.tolist(), [], F.tolist()); me.update(); at = me.color_attributes.new('col', 'FLOAT_COLOR', 'CORNER')
    c = np.clip(C * bright + .035, 0, 1); c = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4); at.data.foreach_set('color', np.concatenate([c, np.ones((*c.shape[:2], 1))], -1).ravel())
    key = 'gunclay'; m = bpy.data.materials.get(key)
    if not m:
        m = bpy.data.materials.new(key); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = next(x for x in N if x.type == 'BSDF_PRINCIPLED'); a = N.new('ShaderNodeVertexColor'); a.layer_name = 'col'; L.new(a.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = .48; b.inputs['Metallic'].default_value = .15
    o = bpy.data.objects.new('gun', me); bpy.context.scene.collection.objects.link(o); o.parent = G; me.materials.append(m); me.polygons.foreach_set('use_smooth', [True] * len(F))
O = (0, 0, 0); BOLT = ('BOLT', (0, .036, .058))
def held(gun, w, h, tip_=10, turn=0, only=None, keep=None, bright=2.3):      # one of tools/weapons.py's, out of the file it made for gg3d22d, without the hands and the loose cartridges
    import json, struct
    b = open(os.path.join(HERE, 'obj', 'bk', 'experiments', 'uploads', gun + '.glb'), 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; js = json.loads(b[20:20 + n]); bin_ = b[28 + n:]
    def arr(i): a = js['accessors'][i]; v = js['bufferViews'][a['bufferView']]; return np.frombuffer(bin_, '<f4' if a['componentType'] == 5126 else '<u4', a['count'] * {'VEC3': 3, 'SCALAR': 1}[a['type']], v['byteOffset']).reshape(a['count'], -1)
    P, F, C = [], [], []; k = 0
    for nd in js['nodes']:
        if 'mesh' not in nd or nd['name'][0] in 'RL' or nd['name'] in ('case', 'shell', 'round') or (only and nd['name'] not in only): continue
        for pr in js['meshes'][nd['mesh']]['primitives']:
            p = arr(pr['attributes']['POSITION']).astype(float); c = arr(pr['attributes']['COLOR_0']).astype(float); t = arr(pr['indices']).reshape(-1, 3).astype(int); c = np.where(c <= .0031308, c * 12.92, 1.055 * np.clip(c, 1e-6, 1) ** (1 / 2.4) - .055)
            if keep: t = t[keep(p[t].reshape(-1, 3)).reshape(-1, 3).all(1)]
            P.append(p); F.append(t + k); C.append(c[t]); k += len(p)
    solid(np.vstack(P), np.vstack(F), np.vstack(C), w, h, tip_, turn, bright)
ITEMS2 = []
def item(key, w, h, f, u=None, soft=False): ITEMS2.append((('l_gear_' if soft else 'l_x_') + key, w, h, f, u or (.5 if w == 1 else 1)))
item('knife', 2, 1, lambda: held('knife', 2, 1, 8, 16)); item('glock', 2, 1, lambda: held('glock', 2, 1)); item('mossberg', 5, 2, lambda: held('mossberg', 5, 2)); item('mp5', 3, 2, lambda: held('mp', 3, 2)); item('m24', 5, 2, lambda: held('sniper', 5, 2)); item('colt', 4, 2, lambda: held('colt', 4, 2))
item('launcher', 4, 2, lambda: model([('LAUNCHER', O)], 4, 2)); item('rocketgun', 5, 2, lambda: model([('RPG', O)], 5, 2)); item('rail', 5, 2, lambda: model([('RAIL', O)], 5, 2))

# ------------------------------------------------------------------ ammunition
def cart(r, case, tip_, bullet='red copper', shell='brass', neck=None, blunt=False):      # one cartridge standing up, its middle at 0
    y0 = -(case + tip_) / 2; n = neck or r; lathe([(r * .98, y0), (r * 1.08, y0 + .03), (r * 1.08, y0 + .09), (r * .82, y0 + .13), (r * .98, y0 + .18), (r, y0 + case * (.72 if neck else .98)), (n, y0 + case * (.84 if neck else .99)), (n, y0 + case)], shell, 22)
    b = y0 + case - .02; lathe([(n * .94, b), (n * .92, b + tip_ * .35), (n * (.78 if blunt else .62), b + tip_ * .75), (n * (.45 if blunt else .16), b + tip_)], bullet, 22)
item('ammo_9mm', 1, 1, lambda: [do(lambda: cart(.2, .72, .4), x, y, 1, a, z) for x, y, a, z in ((-.55, .12, 10, 0), (.0, .22, -4, .0), (.55, .1, -14, 0), (-.28, -.32, 4, .4), (.3, -.36, -8, .4))])
def shotshell(): lathe([(.27, -.72), (.29, -.69), (.29, -.62), (.265, -.58), (.265, -.30)], 'brass', 24); lathe([(.255, -.30), (.255, .62), (.20, .70), (.06, .66)], 'cinnabar', 24)
item('ammo_12', 1, 1, lambda: [do(shotshell, x, y, 1, a, z) for x, y, a, z in ((-.5, .06, 12, 0), (.1, .14, -3, .1), (.58, -.1, -20, .3))])
item('ammo_rifle', 1, 1, lambda: do(lambda: ([do(lambda: cart(.2, 1.15, .6, neck=.12), -.5 + i * .5, 0, 1, 0, 0) for i in range(3)], box(0, -.72, 1.5, .16, 'gunmetal2', .5, 0, .03)), 0, 0, 1, -24))
item('ammo_gren', 1, 1, lambda: do(lambda: (lathe([(.5, -.86), (.52, -.8), (.5, -.72), (.5, .02)], 'brass', 30), lathe([(.47, .02), (.49, .1), (.49, .26), (.4, .56), (.22, .8), (.06, .86)], 'olive', 30), ring(0, .14, .485, .035, 'yellow paint', tilt=88)), 0, 0, 1, -18))
item('ammo_rocket', 3, 1, lambda: model([('ROCKET', O)], 3, 1, 20))
item('ammo_slug', 1, 1, lambda: [do(lambda: (lathe([(.17, -.8), (.17, .3), (.03, .9)], 'dirty steel', 18), [lathe([(.25, y), (.25, y + .22)], 'red copper', 18) for y in (-.55, -.1)]), x, y, 1, a, z) for x, y, a, z in ((-.42, .05, 14, 0), (.16, .0, -4, .2), (.62, -.08, -18, 0))])

# ------------------------------------------------------------------ medicine
def cross(x, y, s, z, m='cross'): box(x, y, s, s * .34, m, .05, z, .01); box(x, y, s * .34, s, m, .05, z, .01)
item('medkit', 2, 2, lambda: sub(At(0, -.04, 0) @ Rot(20, 'X') @ Rot(-14, 'Y'), lambda: (box(0, -.12, 1.62, 1.16, 'tin paint', .62, 0, .07), box(0, .22, 1.66, .035, 'gunmetal2', .64, 0, .01), [box(x, .22, .16, .2, 'dirty steel', .06, .33, .02) for x in (-.5, .5)], path([(-.3, .48, 0), (-.28, .68, 0), (.28, .68, 0), (.3, .48, 0)], .055, 'rubber'), cross(0, -.24, .56, .33), [ball(x, y, .09, RU, .3, (1.4, .8, .2)) for x, y in ((-.72, -.6), (.66, .38), (.7, -.52))])))
item('bandage', 1, 1, lambda: (sub(LEAN(24, -20), lambda: (lathe([(.62, -.42), (.62, .3)], 'dirty white', 28), [ring(0, .32, r, .03, 'linen', tilt=90) for r in (.14, .28, .42, .55)])), slab([(.3, -.52), (.88, -.72), (.95, -.36), (.45, -.15)], 'dirty white', .05, .4)))
item('painkillers', 1, 1, lambda: (do(lambda: (lathe([(.44, -.72), (.46, -.66), (.46, .34)], 'pill bottle', 28), lathe([(.5, .36), (.5, .76)], 'tin paint', 22, smooth=False), lathe([(.475, -.48), (.475, .12)], 'label', 28), box(0, -.12, .5, .07, 'cross', .03, .47, 0), box(0, -.28, .36, .05, 'chip', .03, .47, 0)), -.16, .04, 1, 8), [ball(x, y, .17, 'tin paint', .55, (1.25, .85, .6)) for x, y in ((.55, -.62), (.74, -.28))]))
item('antiseptic', 1, 2, lambda: (lathe([(.6, -1.75), (.68, -1.66), (.68, .25), (.5, .6), (.27, .8), (.27, 1.15)], 'brown glass', 30), lathe([(.35, 1.12), (.35, 1.6)], 'tin paint', 20, smooth=False), lathe([(.7, -1.3), (.7, .0)], 'label', 30), cross(0, -.42, .56, .7), box(0, -.98, .8, .09, 'chip', .03, .7, 0), box(0, -1.14, .6, .06, 'chip', .03, .7, 0), ball(-.42, .3, .1, 'white', .5, (.6, 2, .3))))
item('syringe', 1, 1, lambda: do(lambda: (lathe([(.2, -.42), (.2, .42)], 'glass', 20), lathe([(.17, -.4), (.17, .12)], 'red', 20), rod((0, .1), (0, .95), .06, 'tin paint'), box(0, 1.0, .5, .1, 'tin paint', .3, 0, .03), box(0, .44, .62, .1, 'tin paint', .3, 0, .03), lathe([(.2, -.42), (.09, -.58), (.07, -.66)], 'tin paint', 16), rod((0, -.64), (0, -1.15), .035, 'steel'), [box(.08, y, .14, .025, 'chip', .03, .19, 0) for y in (-.25, -.08, .1, .27)]), 0, 0, 1, -42))
item('antibiotics', 1, 1, lambda: sub(LEAN(28, -22), lambda: (box(0, 0, 1.5, 1.6, 'tape gray', .05, 0, .02), [(ball(x, y + .1, .16, 'cinnabar', .1, (1, 1.15, .8)), ball(x, y - .08, .16, 'cream', .1, (1, 1.15, .8))) for x in (-.45, 0, .45) for y in (-.5, .5) if (x, y) != (.45, -.5)], ball(.45, -.5, .17, 'black', .02, (1, 1.5, .1)))))

# ------------------------------------------------------------------ scrap
def bent(): relief(lambda X, Y: np.where((np.abs(X + .05 * np.sin(Y * 9)) < .86) & (np.abs(Y + .04 * np.sin(X * 11)) < .84) & (X + Y < 1.42) & (np.hypot(X + .62, Y - .6) > .09) & (np.hypot(X - .6, Y + .62) > .09), .2 + .22 * np.sin(X * 2.4 + .5) + .035 * np.sin(X * 26), -9), 'dirty steel', rough=.05); relief(lambda X, Y: np.where((np.hypot((X - .3) / .52, (Y + .3) / .34) + .25 * np.sin(X * 14) * np.sin(Y * 11) < 1) & (np.abs(X) < .82) & (np.abs(Y) < .8), .225 + .22 * np.sin(X * 2.4 + .5) + .035 * np.sin(X * 26), -9), RU, rough=.05); relief(lambda X, Y: np.where((np.hypot((X + .5) / .3, (Y - .1) / .2) + .3 * np.sin(X * 17) * np.sin(Y * 13) < 1), .225 + .22 * np.sin(X * 2.4 + .5) + .035 * np.sin(X * 26), -9), RU, rough=.05)
item('scrap', 1, 1, small(have('l_scrap_scrap_heap'))); item('sheet', 2, 2, lambda: do(bent, 0, 0, 1, -7))
item('bar', 1, 3, lambda: (do(lambda: (rod((0, -2.7), (0, 2.7), .24, 'dirty steel', seg=16), [ring(0, -2.45 + i * .33, .235, .055, 'dirty steel', tilt=72) for i in range(16)], [lathe([(.265, y), (.27, y + h)], RU, 16) for y, h in ((-1.9, .5), (.6, .9), (2.1, .3))]), -.34, 0, 1, 5), do(lambda: (rod((0, -2.5), (0, 2.5), .24, 'dirty steel', seg=16), [ring(0, -2.3 + i * .33, .235, .055, 'dirty steel', tilt=72) for i in range(15)], [lathe([(.265, y), (.27, y + h)], RU, 16) for y, h in ((-.7, .7), (1.5, .5))]), .36, -.1, 1, -4, .3)))
item('pipe', 1, 3, lambda: do(lambda: (lathe([(.36, -2.75), (.36, 2.5)], 'dirty steel', 26), lathe([(.5, -2.8), (.5, -2.25)], RU, 26), lathe([(.5, 2.0), (.5, 2.7)], RU, 26), ball(0, 2.7, .4, 'black', 0, (1, .18, 1)), [ball(x, y, .3, RU, .16, (.7, s, .8), .3) for x, y, s in ((-.12, 1.0, 1.6), (.14, -.7, 1.2), (-.05, -1.5, .8))]), 0, 0, 1, 5))
item('string', 1, 1, lambda: (ball(0, .05, .6, 'burlap', 0), [ring(0, .05, .61, .055, 'straw' if i % 3 else 'burlap', 0, a, 'X' if i % 2 else 'Y') for i, a in enumerate(range(0, 180, 15))], [do(lambda: ring(0, 0, .625, .05, 'straw', 0, a, 'X'), 0, .05, 1, 40) for a in (50, 66, 82, 98, 114)], path(bend([(.3, -.5, .3), (.72, -.72, .3), (.35, -.92, .3), (-.3, -.82, .3), (-.75, -.92, .3)]), .055, 'straw')))
item('tape', 1, 1, lambda: sub(LEAN(38, -24), lambda: (lathe([(.44, -.28), (.84, -.28), (.86, -.2), (.86, .2), (.84, .28), (.44, .28)], 'tape gray', 36), lathe([(.46, .27), (.46, .3)], 'card', 30), lathe([(.4, .285), (.4, .31)], 'black', 30), [ring(0, .29, r, .012, 'gunmetal2', tilt=90) for r in (.58, .7, .79)], slab([(.55, -.24), (.98, -.3), (.98, .2), (.55, .24)], 'tape gray', .04, .62))))
item('rag', 1, 1, small(have('l_scrap_ripped_rag'))); item('nails', 1, 1, small(have('l_scrap_bent_nails'))); item('gear', 1, 1, small(have('l_mech_rusty_cog'))); item('spring', 1, 1, small(have('l_mech_spring'))); item('can', 1, 1, small(have('l_scrap_tin_can')))
item('bottle', 1, 2, lambda: (lathe([(.52, -1.75), (.6, -1.66), (.6, .05), (.5, .4), (.25, .85), (.22, 1.5)], 'beer glass', 30), ring(0, 1.5, .23, .06, 'beer glass', tilt=84), lathe([(.615, -1.2), (.615, -.2)], 'card', 30), ball(0, -.68, .26, 'cinnamon', .59, (1, 1, .15)), ball(-.34, .3, .09, 'white', .4, (.6, 2.4, .3)), ball(0, 1.52, .15, 'black', 0, (1, .3, 1))))
item('leather', 1, 1, small(have('l_craft_leather_strips'))); item('powder', 1, 1, lambda: (sub(At(-.1, .08, 0), lambda: (lathe([(.56, -.86), (.6, -.8), (.6, .3)], 'card', 28), lathe([(.62, -.6), (.62, -.12)], 'cinnabar', 28), tip(lambda: ball(0, 0, .56, 'soot', 0, (1, .3, 1), .15), 26, .32), [ball(.5 * math.cos(a), .34 + .13 * math.sin(a), .08, 'soot', .3) for a in np.linspace(3.3, 6.2, 9)])), [ball(.35 + .5 * math.cos(i * 2.4) * (i / 16) ** .5, -.76 + .12 * math.sin(i * 2.4), .09, 'soot', .62) for i in range(16)]))

# ------------------------------------------------------------------ electronics
def circuit():
    box(0, 0, 1.7, 1.4, 'pcb', .08, 0, .02); [box(-.62 + i * .16, -.76, .09, .2, 'brass', .09, 0, 0) for i in range(8)]
    box(-.22, .14, .62, .46, 'chip', .12, .1, .02); [box(-.44 + i * .15, y, .05, .12, 'solder', .06, .07, 0) for i in range(4) for y in (.42, -.14)]; ball(-.42, .28, .04, 'solder', .16, (1, 1, .3))
    box(.52, .36, .34, .24, 'chip', .1, .1, .02); [lathe([(.1, 0), (.1, .2)], m, 14).__setattr__('matrix_basis', At(x, y, .04) @ Rot(90, 'X')) for x, y, m in ((.42, -.12, 'cap blue'), (.68, -.12, 'cap blue'))]; box(.5, -.42, .4, .1, 'red copper', .1, .08, .02)
    [path([(*p, .055) for p in q], .02, 'solder') for q in ([(-.75, .55), (-.5, .55), (-.44, .45)], [(-.1, -.2), (-.1, -.45), (-.3, -.62)], [(.1, .2), (.3, .2), (.36, .3)], [(.05, -.15), (.2, -.4), (.2, -.62)], [(-.7, -.1), (-.55, .1)])]
item('circuit', 1, 1, lambda: sub(LEAN(26, -20), circuit))
item('wire', 1, 1, small(have('l_ingot_red_copper_wire')))
item('battery', 1, 1, lambda: [do(lambda: (lathe([(.32, -.8), (.33, -.76), (.33, .32)], 'battery', 26), lathe([(.332, .3), (.33, .62), (.3, .68)], 'red copper', 26), lathe([(.13, .66), (.13, .82)], 'solder', 16), box(0, -.2, .1, .1, 'label', .03, .33, 0)), x, y, 1, a, z) for x, y, a, z in ((-.36, .04, 10, 0), (.38, -.04, -12, .2))])
item('motor', 1, 1, lambda: do(lambda: (rod((-.62, 0, 0), (.42, 0, 0), .5, 'dirty steel', seg=30), rod((-.74, 0, 0), (-.58, 0, 0), .42, 'plastic', seg=30), rod((.4, 0, 0), (.52, 0, 0), .24, 'brass', seg=20), rod((.5, 0, 0), (1.0, 0, 0), .085, 'steel'), [box(-.1, y, .5, .12, 'red copper', .1, .46, .02) for y in (-.12, .1)], [path(bend([(-.7, y, .2), (-.95, y * 1.5, .3), (-.8, y * 3.6, .3)]), .05, m) for y, m in ((.12, 'cinnabar'), (-.16, 'chip'))]), 0, 0, .95, 26))
item('lens', 1, 1, small(have('l_mech_lens')))
item('radio', 2, 2, lambda: sub(At(0, -.12, 0) @ Rot(14, 'X') @ Rot(-14, 'Y'), lambda: (box(0, -.12, 1.66, 1.12, 'army', .5, 0, .06), box(-.38, -.18, .74, .74, 'plastic', .05, .25, .02), [box(-.38, -.46 + i * .14, .6, .05, 'black', .04, .28, 0) for i in range(5)], box(.42, .14, .56, .26, 'chalk', .05, .25, .01), box(.36, .14, .03, .24, 'cinnabar', .05, .27, 0), [box(.2 + i * .11, .2, .02, .08, 'chip', .05, .26, 0) for i in range(5)], [(disc(.15, 'plastic', .16, x, -.34, .3), box(x, -.28, .03, .12, 'label', .03, .39, 0)) for x in (.24, .6)], rod((.66, .4, -.1), (.86, 1.06, -.1), .035, 'steel'), ball(.86, 1.08, .06, 'steel', -.1), path([(-.6, .44, 0), (-.56, .62, 0), (.3, .62, 0), (.34, .44, 0)], .05, 'rubber'))))
item('capacitor', 1, 1, lambda: [do(lambda: (lathe([(.27, -.42), (.28, -.38), (.28, .5), (.26, .55)], m, 24), box(.13, .05, .1, .86, 'label', .04, .25, 0), disc(.23, 'solder', .02).__setattr__('matrix_basis', At(0, .56, 0)), [rod((x, -.4), (x * 1.2, -.92), .032, 'solder') for x in (-.12, .12)]), x, y, s, a, z) for x, y, s, a, z, m in ((-.42, .12, 1.05, 14, 0, 'cap blue'), (.2, .1, .95, -4, .25, 'chip'), (.66, -.12, .7, -20, .4, 'cinnamon'))])

# ------------------------------------------------------------------ clothes
wrinkle = lambda a, b=0: lambda X, Y: a * (np.sin(X * 5 + Y * 9 + b) * .5 + np.sin(X * 11 - Y * 6 + b) * .3 + np.sin(Y * 17 + X * 3) * .2)
def tshirt(): z = torso(.62, -1.0, .03, .3, 0, wrinkle(.05)); skin(z, 'olive cloth', rough=.05); skin(z, 'army', lambda X, Y: np.hypot(X, (Y - 1.22) * .9) < .4, .03); skin(z, 'grime', lambda X, Y: np.hypot((X - .2) / .3, (Y + .5) / .22) + .3 * np.sin(X * 13) * np.sin(Y * 9) < 1, .012)
def shirt():
    z = torso(1.62, -1.25, .04, .3, 0, wrinkle(.05, 2)); skin(z, 'khaki', rough=.05); [skin(z, 'cinnamon', lambda X, Y, k=k: np.abs(np.abs(X) - k) < .035, .008) for k in (.18, .42)]; [skin(z, 'cinnamon', lambda X, Y, k=k: (np.abs(Y - k) < .035) & (np.abs(X) < .66), .008) for k in (.55, .1, -.35, -.8)]
    skin(z, 'khaki', lambda X, Y: np.abs(X) < .07, .04); studs(z, [(0, y) for y in (.6, .25, -.1, -.45, -.8, -1.1)], .04, 'bone', .05); [slab([(s * .04, .82), (s * .34, 1.02), (s * .42, .74), (s * .2, .56)], 'khaki', .05, .5, .02) for s in (-1, 1)]
def jacket():
    z = torso(1.66, -1.2, .06, .3, .04, wrinkle(.06, 4)); skin(z, 'darkleather', rough=.05); skin(z, 'black', lambda X, Y: np.abs(X) < .022, .01); [slab([(s * .05, .5), (s * .16, .92), (s * .38, 1.04), (s * .46, .7), (s * .3, .42)], 'leather', .07, .52, .02) for s in (-1, 1)]
    [box(s * .34, -.52, .3, .04, 'dirty steel', .05, zat(z, s * .34, -.52) + .02, .01, s * 24) for s in (-1, 1)]; [ball(.07, y, .035, 'dirty steel', .52) for y in np.linspace(.35, -1.05, 11)]; skin(z, 'leather', hemmed(-1.2, .12), .025)
def kevlar():
    z = torso(0, -1.02, .02, .34); skin(z, 'rubber', rough=.03); skin(z, 'olive', lambda X, Y: (np.abs(X) < .5) & (Y < .6) & (Y > -.92), .05); [skin(z, 'olive cloth', lambda X, Y, k=k: (np.abs(Y - k) < .045) & (np.abs(X) < .52), .09) for k in (.4, .18, -.04)]
    [box(x, -.52, .29, .5, 'army', .2, .52 - abs(x) * .15, .04) for x in (-.36, 0, .36)]; [box(x, -.34, .29, .13, 'olive', .06, .64 - abs(x) * .15, .02) for x in (-.36, 0, .36)]; [box(s * .42, .86, .2, .46, 'olive cloth', .08, .32, .03, s * 6) for s in (-1, 1)]
def scraparmor():
    z = torso(0, -1.1, .02, .36); skin(z, 'burlap', rough=.06); [do(lambda m=m, w=w, h=h: (box(0, 0, w, h, m, .07, 0, .02), [ball(sx * (w / 2 - .07), sy * (h / 2 - .07), .04, 'dirty steel', .05) for sx in (-1, 1) for sy in (-1, 1)]), x, y, 1, a, q) for x, y, w, h, a, q, m in ((-.24, .42, .62, .52, 6, .5, 'dirty steel'), (.32, .34, .54, .62, -8, .54, RU), (.04, -.2, .98, .44, 3, .6, 'tin'), (-.3, -.66, .56, .52, -5, .56, RU), (.3, -.72, .58, .5, 6, .6, 'dirty steel'))]
    pads('dirty steel', .27, .66, .86, 1); path(bend([(-.5, .98, .3), (-.2, .74, .5), (.1, .7, .5)]), .035, 'straw')
def pants():
    def z(X, Y): A = np.abs(X); leg = cap(A, Y, .3, .6, .36, -1.3, .36, .24, .42); top = ell(X, Y, 0, 1.0, .62, .75, .42); return smax(leg, top, k=.05) - 9 * np.maximum(-1.36 - Y, 0) - 9 * np.maximum(Y - 1.3, 0) + wrinkle(.05, 1)(X, Y)
    skin(z, 'olive cloth', rough=.05); skin(z, 'darkleather', lambda X, Y: np.abs(Y - 1.18) < .085, .04); box(0, 1.18, .22, .2, 'dirty steel', .06, zat(z, 0, 1.18) + .05, .03); [box(s * .5, -.05, .3, .42, 'army', .1, .3, .03, s * -3) for s in (-1, 1)]; [box(s * .5, .1, .31, .1, 'olive cloth', .04, .37, .01, s * -3) for s in (-1, 1)]; skin(z, 'grime', lambda X, Y: (np.hypot((X + .34) / .17, (Y + .55) / .2) < 1), .02); skin(z, 'black', lambda X, Y: (np.abs(X) < .012) & (Y < .95) & (Y > .5), .01)
def sock(m, band_): z = lambda X, Y: smax(cap(X, Y, -.2, .7, -.18, -.35, .27, .25, .3), cap(X, Y, -.14, -.48, .42, -.62, .26, .2, .32), k=.06) - 9 * np.maximum(Y - .8, 0) + wrinkle(.04)(X, Y); relief(z, m, -.8, .9, -1, 1, 80, rough=.04); relief(lambda X, Y: np.where((Y > .52) & (Y < .8), z(X, Y) + .03 + .02 * np.sin(X * 40), -9), band_, -.8, .9, -1, 1, 80); relief(lambda X, Y: np.where((X > .36) | (np.hypot(X + .22, Y + .56) < .2), z(X, Y) + .02, -9), band_, -.8, .9, -1, 1, 80); ball(-.2, .8, .24, 'black', 0, (1, .2, 1))
def sneaker():
    z = lambda X, Y: smax(cap(X, Y, -.42, .1, -.4, -.36, .3, .28, .36), cap(X, Y, -.3, -.42, .52, -.5, .3, .2, .38), k=.07) - 9 * np.maximum(-.62 - Y, 0) - 9 * np.maximum(Y - .3 - .18 * np.abs(X + .4), 0); relief(z, 'denim', -.9, .9, -.8, .6, 80, rough=.03); relief(lambda X, Y: np.where(X > .46 - .3 * (Y + .5), z(X, Y) + .03, -9), 'dirty white', -.9, .9, -.8, .6, 80)
    box(.02, -.66, 1.5, .16, 'dirty white', .56, .06, .06); box(.02, -.62, 1.5, .03, 'cinnabar', .57, .07, 0); ball(-.42, .3, .27, 'black', 0, (1, .22, 1)); [lace(z, [(-.12 + i * .13, .1 - i * .11), (-.3 + i * .13, -.04 - i * .11)], .03, 'dirty white', .03) for i in range(4)]
def combat(): z = boot('rubber', .62, 'chip'); shaft(z, .5, .66, 'darkleather', .04); [lace(z, [(.02, y), (-.14, y - .1)], .026, 'khaki', .03) for y in (.44, .28, .12, -.04, -.2, -.34)]; relief(lambda X, Y: np.where(X > .34, z(X, Y) + .03, -9), 'plastic', -.7, .8, -.9, 0, 75)
def glove():
    z = lambda X, Y: smax(ell(X, Y, 0, -.18, .42, .46, .34), cap(X, Y, 0, -.5, 0, -.86, .3, .34, .3), *[cap(X, Y, x, .1, x * 1.35, h, .125, .1, .26) for x, h in ((-.3, .62), (-.1, .84), (.11, .86), (.31, .66))], cap(X, Y, .32, -.3, .72, .1, .15, .12, .28), k=.03) - 9 * np.maximum(-.92 - Y, 0)
    relief(z, 'leather', -.8, .95, -1, 1, 85, rough=.03); relief(lambda X, Y: np.where((Y < -.62), z(X, Y) + .04, -9), 'darkleather', -.8, .95, -1, 1, 85); relief(lambda X, Y: np.where((np.abs(Y - .06) < .1) & (np.abs(X) < .42), z(X, Y) + .05, -9), 'darkleather', -.8, .95, -1, 1, 85)
def beanie(): z = lambda X, Y: np.where(Y > -.42, ell(X, Y, 0, -.42, .72, 1.12, .7) + .035 * np.sin(X * 24), -9); relief(z, 'gray cloth', res=100, rough=.04); [box(-.7 + i * .1077, -.46, .085, .36, 'blackiron' if 0 else 'cinnamon', .2, .5 * math.sqrt(max(0, 1 - ((-.7 + i * .1077) / .8) ** 2)) + .12, .04) for i in range(14)]
def gasmask():
    z = lambda X, Y: smax(ell(X, Y, 0, .18, .64, .7, .6), ell(X, Y, 0, -.42, .42, .42, .6), k=.08); relief(z, 'rubber', rough=.03); [(ring(s * .3, .24, .22, .06, 'dirty steel', .56), ball(s * .3, .24, .2, 'aqua#0', .52, (1, 1, .3)), ball(s * .3 - .06, .32, .045, 'white', .6, (1.5, .8, .3))) for s in (-1, 1)]
    sub(At(0, -.44, .5) @ Rot(18, 'X'), lambda: (disc(.33, 'olive', .34, 0, 0, .1), ring(0, 0, .31, .05, 'gunmetal2', .27), disc(.24, 'black', .02, 0, 0, .28), [box(-.16 + i * .08, 0, .035, .42 - abs(i - 2) * .06, 'gunmetal2', .04, .3, 0) for i in range(5)])); [path([(s * .5, .5, .2), (s * .7, .72, -.1)], .07, 'darkleather') for s in (-1, 1)]; [path([(s * .56, -.02, .2), (s * .82, -.06, -.1)], .07, 'darkleather') for s in (-1, 1)]
def steelhelmet():
    z = lambda X, Y: np.where(Y > -.3 - .08 * np.abs(X), ell(X, Y, 0, -.3, .86, 1.02, .8) - .1 * np.exp(-((X - .34) ** 2 + (Y - .2) ** 2) / .02), -9); relief(z, 'army', rough=.04); ring(0, -.34, .84, .06, 'army', .0, 78, sy=.9); relief(lambda X, Y: np.where((np.hypot((X + .3) / .24, (Y - .25) / .16) + .3 * np.sin(X * 15) * np.sin(Y * 14) < 1), z(X, Y) + .01, -9), RU); [path(bend([(s * .7, -.36, .3), (s * .5, -.72, .35), (s * .1, -.88, .4)]), .05, 'darkleather') for s in (-1, 1)]; box(0, -.88, .16, .14, 'dirty steel', .08, .42, .02); ball(.34, .22, .07, 'black', .72, (1, 1, .3))
item('tshirt', 2, 2, lambda: do(tshirt, 0, .0, .84), soft=True); item('shirt', 2, 3, shirt, soft=True); item('jacket', 2, 3, jacket, soft=True); item('kevlar', 2, 3, kevlar, soft=True); item('scraparmor', 2, 3, scraparmor, soft=True); item('pants', 2, 3, pants, soft=True)
item('socks', 1, 1, lambda: (do(lambda: sock('dirty white', 'gray cloth'), -.2, .12, .86, 8, -.5), do(lambda: sock('dirty white', 'gray cloth'), .2, -.08, .86, -4, .3)), soft=True)
item('boots', 2, 2, lambda: pair(combat), soft=True); item('sneakers', 2, 2, lambda: (do(sneaker, -.1, .42, .92, 4, -.6), do(sneaker, .08, -.24, .95, -3, .3)), soft=True)
item('gloves', 2, 2, lambda: (sub(At(-.34, .06, -.3) @ Rot(10, 'Z') @ Matrix.Diagonal((-.84, .84, .84, 1)), glove), do(glove, .3, -.06, .86, -10, .3)), soft=True)
item('beanie', 2, 2, lambda: do(beanie, 0, -.1, 1), soft=True); item('gasmask', 2, 2, gasmask, soft=True); item('helmet', 2, 2, lambda: do(steelhelmet, 0, .12, 1), soft=True)

# ------------------------------------------------------------------ skulls and jewelry
item('skull', 2, 2, have('l_skull_old')); item('skull_cracked', 2, 2, have('l_skull_cracked')); item('skull_dog', 2, 2, have('l_skull_wolf'))
item('ring_gold', 1, 1, small(have('l_ring_signet'))); item('ring_silver', 1, 1, small(have('l_ring_pearl'))); item('ring_skull', 1, 1, small(have('l_ring_skull')))
item('chain', 1, 1, lambda: [ball(x, y, .1, 'gold', z, (1.2, .8, .7)) for q in [bend([(-.7, .8, 0), (-.72, .1, .1), (-.3, -.5, .2), (.2, -.62, .2), (.66, -.1, .1), (.55, .62, 0), (.05, .7, .1), (-.2, .2, .2), (.15, -.1, .3), (.3, -.85, .3)])] for x, y, z in q])
item('dogtags', 1, 1, lambda: (chainlet('steel', .3, True), [do(lambda: (slab([(-.3, -.42), (-.2, -.56), (.2, -.56), (.3, -.42), (.3, .42), (.2, .56), (-.2, .56), (-.3, .42)], m, .07, 0, .02), ball(0, .42, .07, 'black', .04, (1, 1, .2)), [box(-.02, .16 - i * .16, .36 - .1 * (i % 2), .05, 'chip', .03, .035, 0) for i in range(4)]), x, y, .92, a, z) for x, y, a, z, m in ((-.2, -.3, 16, 0, 'dirty steel'), (.2, -.36, -12, .2, 'steel'))]))
item('watch', 1, 1, lambda: do(lambda: ([box(0, s * .74, .42, .56, 'leather', .1, -.05, .03) for s in (-1, 1)], disc(.5, 'dirty steel', .24), disc(.42, 'chalk', .03, 0, 0, .13), [do(lambda: box(0, .33, .05, .1, 'chip', .03, .15, 0), 0, 0, 1, a) for a in range(0, 360, 60)], box(0, .12, .05, .26, 'chip', .03, .16, 0), do(lambda: box(0, .1, .06, .2, 'chip', .03, .16, 0), 0, 0, 1, -110), path([(-.3, .1, .17), (-.05, .02, .17), (.05, -.2, .17), (.3, -.24, .17)], .016, 'gunmetal2'), rod((.48, 0), (.62, 0), .07, 'dirty steel')), 0, 0, .95, -20))
item('neck_teeth', 1, 1, small(have('l_amulet_teeth'))); item('neck_skull', 1, 1, small(have('l_amulet_skull'))); item('tooth_gold', 1, 1, small(have('l_body_gold_tooth'), .8))
def hailsuit():      # a thick quilted coverall top with a plate over every shoulder and a high padded collar: rocks bounce off it
    z = torso(1.62, -1.25, .10, .34, 0, wrinkle(.035, 3)); skin(z, 'yellow paint', rough=.05); [skin(z, 'soot', lambda X, Y, k=k: np.abs(Y - k) < .022, .012) for k in (.55, .22, -.11, -.44, -.77, -1.08)]; [skin(z, 'soot', lambda X, Y, s=s: np.abs(X - s * .36) < .020, .012) for s in (-1, 1)]
    skin(z, 'rubber', lambda X, Y: np.abs(X) < .075, .05); studs(z, [(0, y) for y in (.6, .25, -.1, -.45, -.8, -1.1)], .045, 'dirty steel', .07); [box(s * .74, .74, .56, .40, 'dirty steel', .12, .46, .06, s * -26) for s in (-1, 1)]; [box(s * .80, .42, .46, .26, RU if s > 0 else 'dirty steel', .10, .42, .05, s * -30) for s in (-1, 1)]
    [ball(s * (.60 + .26 * k), .84 - .12 * k, .045, 'soot', .56) for s in (-1, 1) for k in (0, 1)]; ring(0, 1.10, .36, .13, 'rubber', .10, 74); [skin(z, 'cinnabar', lambda X, Y: (np.abs(X - .52) < .14) & (np.abs(Y + .60) < .10), .03)]
def railshield():      # a dark plate carrier wound with copper, a round coil glowing in the middle of the chest
    z = torso(0, -1.06, .02, .36); skin(z, 'rubber', rough=.03); skin(z, 'gunmetal2', lambda X, Y: (np.abs(X) < .56) & (Y < .66) & (Y > -.98), .07); [box(s * .42, .88, .22, .46, 'soot', .09, .34, .03, s * 6) for s in (-1, 1)]
    [box(0, k, 1.06, .055, 'copper', .08, .50, .02) for k in (.46, -.42, -.58, -.74)]; [box(s * .47, -.02, .10, .62, 'dirty steel', .08, .48, .02) for s in (-1, 1)]; [ball(s * .47, k, .035, 'soot', .60) for s in (-1, 1) for k in (.22, -.26)]
    disc(.36, 'soot', .12, 0, .04, .52); ring(0, .04, .32, .065, 'copper', .66); ring(0, .04, .21, .035, 'dirty steel', .68); ball(0, .04, .15, 'aqua#0', .66, (1, 1, .45)); ball(-.05, .10, .035, 'white', .76, (1.4, .8, .3))
item('hailsuit', 2, 3, hailsuit, soft=True); item('railshield', 2, 3, railshield, soft=True)     # new things go at the end: the order is the one in src/items.h
def acidsuit():      # a sealed rubber suit in a sick green with a hood, glued seams, a hose and a glass front
    z = torso(1.62, -1.25, .08, .34, 0, wrinkle(.05, 5)); skin(z, 'beer glass', rough=.03); [skin(z, 'chip', lambda X, Y, k=k: np.abs(Y - k) < .03, .02) for k in (.46, -.62)]; skin(z, 'chip', lambda X, Y: np.abs(X) < .055, .04); studs(z, [(0, y) for y in (.3, 0, -.3)], .045, 'dirty steel', .07)
    ball(0, .98, .50, 'beer glass', .18, (1, .98, .8)); ring(0, .98, .33, .07, 'rubber', .52); ball(0, .98, .30, 'glass', .42, (1, 1, .5)); ball(-.10, 1.08, .05, 'white', .66, (1.6, .8, .3)); path(bend([(.30, .78, .5), (.58, .40, .62), (.42, -.10, .62), (.30, -.30, .55)]), .07, 'rubber'); disc(.17, 'gunmetal2', .16, .28, -.36, .50); [skin(z, 'yellow paint', lambda X, Y: (np.abs(X + .34) < .17) & (np.abs(Y - .10) < .13), .03)]; box(-.34, .10, .06, .16, 'chip', .04, .60, 0)
item('ammo_556', 1, 1, lambda: do(lambda: [do(lambda: cart(.15, .82, .42, neck=.10), -.62 + i * .31, .02 + .06 * (i % 2), 1, 0, .1 * (i % 2)) for i in range(5)], 0, 0, 1, -14)); item('supp_pistol', 1, 1, lambda: held('glocks', 1, 1, 30, 0, ('can',), bright=2.8)); item('supp_smg', 2, 1, lambda: held('mps', 2, 1, 12, 0, ('can',), bright=2.8)); item('thermo_scope', 2, 1, lambda: held('thermal', 2, 1, 12, 0, ('frame',), lambda p: (p[:, 1] > .0225) & (p[:, 2] > -.245) & (p[:, 2] < .125), 2.4)); item('acidsuit', 2, 3, acidsuit, soft=True)
def nvg():      # two fat tubes on a headband, the green glass in front
    path(bend([(-.90, .34, -.25), (-.62, .62, .0), (0, .74, .15), (.62, .62, .0), (.90, .34, -.25)]), .11, 'darkleather'); box(0, .46, .34, .44, 'gunmetal2', .16, .16, .04); box(0, .20, 1.52, .40, 'army', .34, .06, .10); disc(.10, 'dirty steel', .14, 0, .52, .30)
    for s in (-1, 1): disc(.43, 'rubber', .50, s * .43, -.14, .10); ring(s * .43, -.14, .36, .08, 'dirty steel', .62); disc(.33, 'black', .04, s * .43, -.14, .58); ball(s * .43, -.14, .28, 'beer glass', .56, (1, 1, .4)); ball(s * .43 - .10, -.03, .055, 'white', .70, (1.5, .8, .3)); box(s * .80, .16, .10, .26, 'soot', .16, .20, .03)
    disc(.09, 'cinnabar', .06, .16, .22, .40)
item('nvg', 2, 2, nvg, soft=True)
def idcard(m):      # a laminated card: a stripe in its color, a photo, a few lines, a magnetic edge and a worn corner
    box(0, 0, 1.72, 1.20, 'dirty white', .07, 0, .03); box(0, .40, 1.72, .40, m, .03, .05, .01); box(-.50, -.16, .50, .62, 'chalk', .03, .05, .01); ball(-.50, -.06, .13, 'chip', .07, (1, 1.15, .3)); ball(-.50, -.36, .19, 'chip', .07, (1.1, .55, .3))
    [box(.26 - .5 * (.72 - w), -.02 - i * .15, w, .06, 'chip', .03, .05, 0) for i, w in enumerate((.72, .56, .66))]; box(.52, .40, .34, .09, 'dirty white', .03, .075, 0); disc(.07, 'black', .03, 0, .50, .07); box(.60, -.48, .30, .12, m, .03, .05, 0); ball(.74, -.52, .10, 'grime', .03, (1.3, .8, .2))
for k_, m_ in (('red', 'cinnabar'), ('yellow', 'yellow paint'), ('green', 'pcb'), ('blue', 'cap blue')): item('id_' + k_, 1, 1, lambda m_=m_: do(lambda: idcard(m_), 0, 0, 1, -14))
# after the last item: how three of the guns look with something on them (PIC_ in src/items.h). As big as the gun without it
item('pic_glock_s', 2, 1, lambda: held('glocks', 2, 1)); item('pic_mp5_s', 3, 2, lambda: held('mps', 3, 2)); item('pic_m24_t', 5, 2, lambda: held('thermal', 5, 2))

THINGS = {k: (w * 32, h * 32, f) for k, w, h, f, u in ITEMS2}; UNIT = {k: u for k, w, h, f, u in ITEMS2}
_save = save; GOT = {}
def save(name, idx, alpha=None): GOT[name] = (idx.copy(), None if alpha is None else alpha.copy())
sheet(THINGS, 'icons', .045, lambda k: UNIT[k], 640)

# ------------------------------------------------------------------ packed into one picture 512 wide. 255 is a hole
W = 512; x = y = row = 0; at = {}
for k, w, h, f, u in sorted(ITEMS2, key=lambda t: -t[2]):
    w, h = w * 32, h * 32
    if x + w > W: x, y, row = 0, y + row, 0
    at[k] = (x, y); x += w; row = max(row, h)
H = y + row; A = np.full((H, W), 255, np.uint8)
for k, w, h, f, u in ITEMS2:
    idx, m = GOT[k]; X, Y = at[k]; e = m.copy(); q = np.where(m, idx, 255).astype(np.uint8)      # a one pixel dark line around everything, so it stands off any background
    for d in ((0, 1), (0, -1), (1, 0), (-1, 0)):
        s = np.zeros_like(m); a, b = d; s[max(0, a):m.shape[0] + min(0, a), max(0, b):m.shape[1] + min(0, b)] = m[max(0, -a):m.shape[0] - max(0, a), max(0, -b):m.shape[1] - max(0, b)]; e |= s
    q[e & ~m] = HEX.index('#0b0b0c'); A[Y:Y + h * 32, X:X + w * 32] = q
os.makedirs(os.path.join(HERE, 'assets'), exist_ok=True); open(os.path.join(HERE, 'assets', 'icons.bin'), 'wb').write(A.tobytes())
with open(os.path.join(HERE, 'src', 'icons.inc'), 'w', newline='\n') as f:
    f.write('// made by tools/icons.py, do not edit. Palette 0xBBGGRR, then where each item is in assets/icons.bin: key, x, y, width, height in cells of 32\n')
    f.write(f'enum {{ ICON_W = {W}, ICON_H = {H} }};\nstatic const unsigned ICON_PAL[{len(HEX)}] = {{ ' + ', '.join(f'0x{h[5:7]}{h[3:5]}{h[1:3]}' for h in HEX) + ' };\n')
    f.write('static const struct { const char* key; short x, y, w, h; } ICONS[] = {\n' + '\n'.join(f'    {{ "{k.split("_", 2)[2]}", {at[k][0]}, {at[k][1]}, {w}, {h} }},' for k, w, h, *_ in ITEMS2) + '\n};\n')
L = np.where(A == 255, HEX.index('#222324'), A).astype(np.uint8); cut_ = L[:, :]; ART = OUT; _save('look', cut_.repeat(2, 0).repeat(2, 1)); print('ICONS', len(ITEMS2), W, H)
