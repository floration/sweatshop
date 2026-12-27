# The new clay: soft plasticine that was really handled. No cracked lumps; thumb dents, a crease here and there and many faint,
# different fingerprints (fingerprints.py, from ../gubbys-layers). Tried out on Moloo first, in several versions.
#   blender -b -P tools/clay_new.py -- [draft] [A B C D E]      -> obj/raw/new_moloo_<letter>.png, sheets obj/moloo_sheet.png and obj/moloo_close.png
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
import clay, fingerprints as F
from guests import gob

def smooth(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)
def pressed(deep=1., count=110, creases=5, seed=4, lump=1.):       # a skin for sculpt(): thumbs pushed in all over, each one differently
    def skin(p, n):
        rng = np.random.default_rng(seed); s = noise(p, .5) * .009 * lump + noise(p, 1.3, 1) * .003 * lump; front = np.flatnonzero((n[:, 2] > -.2) & (p[:, 1] > -.1))
        for i in rng.choice(front, count):
            c, d = p[i], n[i]; r = rng.uniform(.07, .19); t = np.cross(d, rng.standard_normal(3)); t /= np.linalg.norm(t) + 1e-6; b = np.cross(d, t); near = np.flatnonzero((np.abs(p - c) < r * 2.6).all(1)); q = p[near] - c; same = np.clip(n[near] @ d * 1.6 - .3, 0, 1)
            e = np.sqrt((q @ t / r) ** 2 + (q @ b / (r * rng.uniform(1.1, 1.5))) ** 2); lean = np.clip(.65 + rng.uniform(.2, .6) * (q @ t) / r, .1, 1.3)
            s[near] += same * deep * r * (-.085 * smooth((1.05 - e) / rng.uniform(.35, .8)) * lean + .016 * np.exp(-((e - 1.18) / .17) ** 2) * lean)
        for i in rng.choice(front, creases):            # where the clay folded over and did not quite close
            c, d = p[i], n[i]; t = np.cross(d, rng.standard_normal(3)); t /= np.linalg.norm(t) + 1e-6; b = np.cross(d, t); l = rng.uniform(.07, .14); near = np.flatnonzero((np.abs(p - c) < l * 1.4).all(1)); q = p[near] - c; u, v = q @ t / l, q @ b; v = v + .02 * np.sin(u * 4 + i) + .3 * l * u * u
            s[near] -= np.clip(n[near] @ d, 0, 1) * np.clip(1 - u * u, 0, 1) * (.024 * np.exp(-(v / .011) ** 2) - .007 * np.exp(-((v - .03) / .02) ** 2))
        return s
    return skin

def marbled(cols, much=.8, size=1.):                    # two or three clays rolled together and not kneaded through: long folded streaks
    def tint(p, col, sk):
        q = p * (1.5, .5, 1.5) / size; w = np.stack([noise(q, .28, i) for i in range(3)], 1); f = noise(q + .30 * w, .42, 1) + .35 * noise(q + .22 * w, 1.0, 2)
        for i, h in enumerate(cols):
            g = np.abs(((f * .8 + i * .43 + 8) % 1) - .5) * 2; t = (smooth((g - .79) / .06) * much * sk)[:, None]; col = col * (1 - t) + np.array(lin(h)) * t
        return col
    return tint

def folded(cols, seed=0, much=.65, vivid=1.):           # the quiet version: only here and there a few thin streaks of another clay, plain clay in between
    rng = np.random.default_rng(seed); off = rng.uniform(-40, 40, 3)
    def tint(p, col, sk):
        g = (col @ np.array([.3, .55, .15]))[:, None]; col = np.where(sk[:, None] > .02, np.clip(g + (col - g) * (1 + .16 * vivid), 0, 1) * (1 + .14 * vivid), col)
        q = p + off; w = np.stack([noise(q, .22, i) for i in range(3)], 1); r = q * (1.5, .5, 1.5)
        for i, h in enumerate(cols):
            here = smooth((noise(q + 9 * i, .16, i % 3) - .55) / .5); f = noise(r + .28 * w + 5 * i, .5, (i + 1) % 3) + .25 * noise(r + .2 * w, 1.1, 2); thin = 1 - smooth((np.abs(f - .1) - .10) / .07)
            t = (thin * here * much * sk)[:, None]; c = np.array(lin(h)); col = col * (1 - t) + (c * .72 + col * .28) * t
        return col
    return tint

def newmat(name, rough=.5, coat=0., sss=.12, prints=1., grain=.5, ao=(.42, .32, .34), size=1.2, seed=0):
    def make():
        if name in bpy.data.materials: return bpy.data.materials[name]
        m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; N, L = T.nodes, T.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); pos = N.new('ShaderNodeNewGeometry').outputs['Position']
        c = N.new('ShaderNodeAttribute'); c.attribute_name = 'Col'; gl = N.new('ShaderNodeAttribute'); gl.attribute_name = 'Glow'
        a = N.new('ShaderNodeAmbientOcclusion'); a.inputs['Distance'].default_value = .3; a.samples = 8; g = N.new('ShaderNodeValToRGB'); g.color_ramp.elements[0].position = .1; g.color_ramp.elements[1].position = .8; g.color_ramp.elements[0].color = (*ao, 1); L.new(a.outputs['AO'], g.inputs[0])
        x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(c.outputs['Color'], x.inputs[6]); L.new(g.outputs[0], x.inputs[7]); L.new(x.outputs[2], p.inputs['Base Color'])
        dry = N.new('ShaderNodeMapRange'); dry.inputs['From Max'].default_value = .5; dry.inputs['To Min'].default_value = 1; dry.inputs['To Max'].default_value = 0; L.new(c.outputs['Alpha'], dry.inputs['Value'])      # 1 on clay, 0 on wet eyes
        t = F.node(T, pos, os.path.join(OBJ, 'prints'), np.random.default_rng(seed).random(3) * 3, size)
        r = N.new('ShaderNodeMapRange'); r.inputs['To Min'].default_value = rough; r.inputs['To Max'].default_value = .1; L.new(c.outputs['Alpha'], r.inputs['Value']); L.new(r.outputs[0], p.inputs['Roughness']); p.inputs['Specular IOR Level'].default_value = .5
        p.inputs['Subsurface Weight'].default_value = sss; p.inputs['Subsurface Radius'].default_value = (.10, .06, .05); p.inputs['Subsurface Scale'].default_value = 1
        if coat: p.inputs['Coat Weight'].default_value = coat; p.inputs['Coat Roughness'].default_value = .22
        nz = N.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 9; nz.inputs['Detail'].default_value = 6; L.new(pos, nz.inputs['Vector'])
        b = N.new('ShaderNodeBump'); b.inputs['Distance'].default_value = .03 * grain; L.new(dry.outputs[0], b.inputs['Strength']); L.new(nz.outputs[0], b.inputs['Height'])
        q = N.new('ShaderNodeBump'); q.inputs['Distance'].default_value = 16 * .0030 * prints; L.new(dry.outputs[0], q.inputs['Strength']); L.new(t.outputs['Color'], q.inputs['Height']); L.new(b.outputs[0], q.inputs['Normal']); L.new(q.outputs[0], p.inputs['Normal'])
        if coat: L.new(q.outputs[0], p.inputs['Coat Normal'])
        L.new(gl.outputs['Color'], p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = 1; return m
    return make

def moloo(m, C, fat=1.):                                # the same jelly, rebuilt: fuller arms that end in a proper curl inside the picture, a bell with a pressed rim
    bell, light, dark, body, lap, tip, dot, iris, lid, lip = C; w = {'idle': 0, 'idle2': .04, 'blink': .015, 'talk': .06, 'love': .10, 'mad': -.06}[m.name]
    Zt([(0, 1.9, 0), (.01, 1.2, .06), (0, .62, .04), (0, -.35, .1)], [.38, .36, .40, .60], body, .08)
    for i in range(9):                                  # a skirt of rolled sausages
        a = (i - 4) / 4 * 1.35; x, z = math.sin(a), math.cos(a); Zt([(x * .35, .74, z * .33 + .05), (x * .47 + w * .3, .44, z * .43 + .07), (x * .64 - w * .3, .1, z * .55 + .09), (x * .80, -.35, z * .66 + .1)], [.075, .115, .135, .14], lap[i % len(lap)], .022)
    for s in (-1, 1):
        for j, P in enumerate((((.40, 1.70, .02), (.78, 1.56, .10), (.98, 1.18, .18), (.97, .80, .26), (.90, .52, .32), (.97, .31, .36), (1.12, .31, .38), (1.16, .45, .38), (1.07, .51, .38)), ((.30, 1.62, .22), (.58, 1.42, .40), (.70, 1.02, .54), (.70, .66, .64), (.64, .38, .70), (.50, .22, .74), (.37, .28, .76), (.38, .41, .76), (.47, .43, .76)))):
            k = np.array([0, .2, .5, .9, 1, 1, 1, 1, 1]); y = .22 * m.love * (1 - j) + {(1, 0): .26, (-1, 1): .12}.get((s, j), 0); P = np.array([(s * (q[0] + w * e * (-.5 if j else .6)), q[1] + y * e, q[2]) for q, e in zip(P, k)]); R = np.array([.115, .125, .12, .108, .095, .082, .068, .055, .042]) * fat
            Zt(P, R, light, .022, 6); Zt(P[5:], R[5:] * 1.22 + .012, tip, .012, 6, op='paint')
            for i in (1.6, 2.4, 3.2, 4): a = int(min(i, 7)); f = i - a; q = P[a] * (1 - f) + P[a + 1] * f; r = R[a]; Zb(q + (0, 0, r * .93), (r * .46, r * .46, r * .24), dot, .010)
    q = random.Random(3)
    def head():
        Zap(lambda x, y, z: np.maximum(np.sqrt((x / .98) ** 2 + (y / .74) ** 2 + (z / .84) ** 2) - 1, (-y - .02) / .74) * .74, (-1, -.12, -.88), (1, .76, .88), bell, .05); Zr((0, .02, 0), .92, .095, light, .035, (90, 0, 0), sy=.86, skin=1)
        spots = []                                      # flattened balls, never two on top of each other
        while len(spots) < 15:
            a, e, r = q.uniform(-1.35, 1.35), q.uniform(.24, 1.25), q.uniform(.05, .125); d = np.array((math.sin(a) * math.cos(e) * .97, math.sin(e) * .73, math.cos(a) * math.cos(e) * .83))
            if all(np.linalg.norm(d - o) > r + g + .05 for o, g in spots): spots.append((d, r))
        for i, (d, r) in enumerate(spots): u = d / np.array((.96, .54, .70)); u = u / np.linalg.norm(u); Zb(d + u * .012, (r, r, r * .36), (tip, light, dark)[i % 3], .012, (-math.degrees(math.asin(np.clip(u[1], -1, 1))), math.degrees(math.atan2(u[0], u[2])), 0))
        for i in range(13): a = i / 13 * 6.283 + .2; x, z = math.sin(a) * .9, math.cos(a) * .78; Zt([(x, .0, z), (x * 1.01, -.14 - .05 * (i % 2), z * 1.01)], [.085, .058], light, .03)
    for s in (-1, 1): Zeye((s * .19, 1.17, .35), .195, iris, lid, m, s, white='#e6e0c8', pupil=(.4, .4), ir=.68, fat=1.2, bias=-.10, skin=.6)
    Zin((0, .80, .03), lambda: gob(m, 0, .42, .15, lip, r=.042, gape=.06, back=.05), tilt=m.tilt)
    Zin((0, 1.88, .0), head, turn=5 + m.turn, nod=-3, tilt=-5 + m.tilt * 1.3, s=1.0)

#            bell       light      dark       body       skirt                                        tips       dots       iris       lids       lip
SEA = ('#2f8290', '#6fb9b0', '#24566e', '#cdbb82', ('#a85a78', '#cdbb82', '#8a78a0'), '#d2653f', '#ead9a0', '#8a4a7c', '#b0a468', '#c98a72')
TOY = ('#1f9fb0', '#7fdccb', '#2868a8', '#f2d58a', ('#ee7aa4', '#f2d58a', '#a78ae0'), '#f2703c', '#fff0b8', '#a03c94', '#eabf62', '#ee8a78')
MUD = ('#2c5a5e', '#5f8a7c', '#1f3a48', '#8c8258', ('#6e3a48', '#8c8258', '#54486a'), '#9a4428', '#b8a670', '#7a3c5c', '#6f6a44', '#8c5c48')
MID = ('#2590a0', '#74cbbd', '#2660888'[:7], '#e2c986', ('#cc6a8e', '#e2c986', '#987fc2'), '#e36a3c', '#f6e6ac', '#96407c', '#cfb465', '#dc8a74')      # between SEA and TOY
VAR = {
 'F': dict(title='F', C=MID, fat=1.06, skin=pressed(.95, 100, 3, 21), mat=dict(rough=.45, sss=.14, prints=1.25), tint=folded(('#d8c890', '#b8607e'), 3, vivid=0), kw=dict(wash=.18, brush=.06, mottle=.07, dull=.02, blot=.04), amb=.46),
 'A': dict(title='A  soft, same colors', C=SEA, skin=pressed(1), mat=dict(prints=1.25), kw=dict(wash=.22, brush=.08, mottle=.10, dull=.04, blot=.05)),
 'B': dict(title='B  bright toy plasticine', C=TOY, fat=1.12, skin=pressed(.8, 90, 2), mat=dict(rough=.42, sss=.16, prints=1.2), kw=dict(wash=.15, brush=.04, mottle=.05, dull=0, blot=.03), amb=.55),
 'C': dict(title='C  colors folded in', C=SEA, skin=pressed(1, 110, 6, 8), mat=dict(rough=.48), tint=marbled(('#d8c890', '#a85a78'), .8), kw=dict(wash=.22, brush=.06, mottle=.06, dull=.04, blot=.04)),
 'D': dict(title='D  heavily thumbed', C=SEA, skin=pressed(1.6, 160, 8, 12, 1.6), mat=dict(rough=.55, prints=1.7, grain=.8, size=1.45), kw=dict(wash=.35, brush=.14, mottle=.14, dull=.08, blot=.08)),
 'E': dict(title='E  dark and oily', C=MUD, skin=pressed(1.3, 130, 9, 6), mat=dict(rough=.36, coat=.35, sss=.05, prints=1.2, ao=(.12, .09, .11)), kw=dict(wash=.5, brush=.2, mottle=.22, dull=.08, blot=.14), amb=.2),
}
SSS = dict(kevin=0, wick=.35, umbo=0)
def restyle(name):                                      # anybody of the old cast in clay F: their own shape, fur or scales, but no cracks, cleaner colors, prints and quiet streaks
    import cast, zlib
    if name == 'moloo': V = VAR['F']; return (lambda m: moloo(m, V['C'], V['fat'])), V['skin'], (1, .5, .7), (.4, 1, .9), dict(knead=0, tint=V['tint'], mat=newmat('newF', **V['mat']), **V['kw'])
    f, skin, rim, rim2, kw = cast.WHO[name]; s = zlib.crc32(name.encode()) % 9999; soft = pressed(.9, 100, 3, s); old = None if skin is lumpy else skin
    mix = soft if old is None else lambda p, n: soft(p, n) * (.5 if old in (fur, fluff) else .8) + old(p, n) * (.8 if old in (fur, fluff, scaly) else .6)
    return f, mix, rim, rim2, dict(knead=0, wash=.24, brush=.10, mottle=.09, dull=.02, blot=.04, tint=folded(kw.get('flecks', ('#b08a50', '#5a6a72')), s, vivid=.55), mat=newmat('new_' + name, rough=.47, sss=SSS.get(name, .10), prints=1.05, seed=s))

if __name__ == '__main__' and 'cast' in WANT:           # -- cast zib orgo [idle love ...]      -> obj/raw/new_<name>_<mood>.png
    import cast
    W.seam = .12; W.step = .019 if DRAFT else .0125; import cast; miss = 'missing' in WANT; everybody = 'all' in WANT
    for n in [w for w in (cast.WHO if everybody else WANT) if w in cast.WHO]:
        f, skin, rim, rim2, kw = restyle(n); studio(312, 352, 1 if DRAFT else 2, 20 if DRAFT else 36, rim, rim2, amb=.44)
        for k in [w for w in WANT if w in MOODS] or ['idle']:
            if n == 'you' and k not in ('idle', 'blink') or miss and os.path.exists(os.path.join(RAW, f'new_{n}_{k}.png')): continue
            t0 = time.time(); m = Mood(k); o = sculpt(lambda: f(m), skin, boil=m.boil, **kw); shoot(os.path.join(RAW, f"{'d' if DRAFT else 'new'}_{n}_{k}.png")); drop(o); print('TOOK', n, k, f'{time.time() - t0:.1f} s', flush=True)
elif __name__ == '__main__':
    want = [w for w in WANT if w in VAR] or list(VAR); mood = ([w for w in WANT if w in MOODS] or ['idle'])[0]; ss = 2 if DRAFT else 4
    W.seam = .1
    if not DRAFT: W.step = .0098
    for v in want:
        V = VAR[v]; studio(312, 352, ss, 24 if DRAFT else 48, (1, .5, .7), (.4, 1, .9), amb=V.get('amb', .38)); m = Mood(mood)
        o = sculpt(lambda: moloo(m, V['C'], V.get('fat', 1)), V['skin'], boil=m.boil, knead=0, tint=V.get('tint'), mat=newmat('new' + v, **V['mat']), **V['kw']); shoot(os.path.join(RAW, f'new_moloo_{v}.png')); drop(o)
    print('NEW CLAY OK')
