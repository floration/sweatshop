# Lava as a real liquid: a thick body with its own shape (the distance field of mobs.py), glowing by how hot each spot is.
# Hot where it is deep and faces you, dark red where it curves away, black where a skin has cooled on it.
# "-- molten" draws the styles to pick from into obj/, art/ stays as it is. Helpers start with V.
Vlo, Vhi = np.array([-1.4, -1.12, -1.0]), np.array([1.4, .85, 1.12])
VIEW = np.array([0, .34, .94])                         # chests are tipped 20 degrees
def Vlava():
    if 'vlava' in bpy.data.materials: return bpy.data.materials['vlava']
    m = bpy.data.materials.new('vlava'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; p = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    c = N.new('ShaderNodeAttribute'); c.attribute_name = 'Col'; r = N.new('ShaderNodeValToRGB'); e = r.color_ramp.elements
    stops = ((0, '#120d10'), (.2, '#32100f'), (.4, '#741a14'), (.58, '#ac3218'), (.76, '#d0601e'), (.91, '#e89a34'), (1, '#f4d070'))
    while len(e) < len(stops): e.new(.5)
    for q, (at, h) in zip(e, stops): q.position = at
    for q, (at, h) in zip(e, stops): q.color = lin(h)
    L.new(c.outputs['Fac'], r.inputs[0]); L.new(r.outputs[0], p.inputs['Emission Color'])
    d = N.new('ShaderNodeMix'); d.data_type = 'RGBA'; d.blend_type = 'MULTIPLY'; d.inputs[0].default_value = 1; d.inputs[7].default_value = (.3, .3, .3, 1); L.new(r.outputs[0], d.inputs[6]); L.new(d.outputs[2], p.inputs['Base Color'])
    way = N.new('ShaderNodeLightPath'); g = N.new('ShaderNodeMapRange'); g.inputs['To Min'].default_value = 5; g.inputs['To Max'].default_value = .9      # it lights the rock around it more than it blinds the viewer
    L.new(way.outputs['Is Camera Ray'], g.inputs['Value']); L.new(g.outputs[0], p.inputs['Emission Strength']); p.inputs['Roughness'].default_value = .24; p.inputs['Specular IOR Level'].default_value = .5
    return m
def Vsculpt(name, f, kind, skin=None):                 # kind: lava or rock. skin(p, n) -> (pushed out, cooled 0 to 1) for lava
    global ZD, ZC, ZM, Zlo, G
    if name in bpy.data.meshes: me = bpy.data.meshes[name]
    else:
        keep = Zlo; Zlo = Vlo; n = np.ceil((Vhi - Vlo) / Zstep).astype(int) + 1; ZD = np.full(n, 1, np.float32); ZC = np.zeros((*n, 5), np.float32); ZM = Matrix.Identity(4); f()
        g, F = Zmesh(); p = g * Zstep + Zlo; grad = np.stack([Zsample(ZD, g + np.eye(3)[i] * 1.2) - Zsample(ZD, g - np.eye(3)[i] * 1.2) for i in range(3)], 1); nrm = grad / np.maximum(np.linalg.norm(grad, axis=1, keepdims=True), 1e-6)
        c = Zsample(ZC, g); r1 = .09; dig = 1 - np.clip(Zsample(ZD, g + nrm * r1 / Zstep) / r1, 0, 1); out = np.clip(-Zsample(ZD, g - nrm * .07 / Zstep) / .07, 0, 1)
        if kind == 'lava':
            s, cold = skin(p, nrm) if skin else (0, 0); face = np.clip(nrm @ VIEW, 0, 1); deep = np.clip(-Zsample(ZD, g - nrm * .14 / Zstep) / .14, 0, 1)
            heat = c[:, 3] * (.3 + .7 * face ** 1.3) * (.66 + .34 * deep) + .085 * np.clip(Znoise(p, .75, 1, (1.5, .45, 1)), -2, 1.2) - .02 + .06 * dig * c[:, 3]
            col = np.repeat(np.clip(heat * (1 - .9 * cold), .02, 1)[:, None], 3, 1); wet = np.ones(len(p))
        else:
            a = Znoise(p, .42); s = .012 - np.exp(-(a / .16) ** 2) * .045 + np.round(Znoise(p, .6, 2) * 1.6) * .012 + Znoise(p, 1.9, 1) * .013; k = (1 + .3 * np.clip(Znoise(p, .55, 2), -2, 2)) * (1 - .6 * np.clip(dig * 1.4, 0, 1)) * (1 + .8 * (1 - out)) * (1 + 9 * np.clip(s, -.05, .05)); col = np.clip(c[:, :3] * k[:, None], 0, 1); wet = c[:, 3]
        p = p + nrm * np.broadcast_to(s, len(p))[:, None]
        me = bpy.data.meshes.new(name); me.vertices.add(len(p)); me.vertices.foreach_set('co', p.astype(np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True); me.validate()
        a = me.attributes.new('Col', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.hstack([col, wet[:, None]]).astype(np.float32).ravel()); me.materials.append(Vlava() if kind == 'lava' else Zclay()); ZD = ZC = None; Zlo = keep
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); o.parent = G

HOT = '#808080'
def Vb(p, r, heat=1, k=.12, **o): Zb(p, r, HOT, k, wet=heat, **o)
def Vt(P, r, heat=1, k=.12, **o): Zt(P, r, HOT, k, wet=heat, **o)
def Vlid(col, grow=0, y=-.05, w=1.02, k=.03, tip=0, low=0, **o):      # the round lid as a solid
    def fn(x, y_, z): return np.maximum(np.maximum((np.hypot(y_ / (.47 + grow), z / (.6 + grow)) - 1) * (.5 + grow), low - y_), np.abs(x) - w)
    Zap(fn, (-w, -.1, -.8), (w, .7, .8), col, k, M=At(0, y, -.6) @ Rot(-tip, 'X') @ At(0, 0, .6), **o)
def Von(x, a, o=0, y=-.05): a = math.radians(a); return (x, y + (.47 + o) * math.sin(a), (.6 + o) * math.cos(a))      # a spot on the lid, a degrees up from its front edge
def Vrun(x, y0, y1, r, z=.63, lean=0, heat=1, top=1.25, end=1.25):    # a fat run down the front: narrow neck, heavy drop at the end
    m = y0 + (y1 - y0) * .55; Vt([(x, y0, z), (x + lean * .4, m, z + .01), (x + lean, y1, z + .03)], [r * top, r * .82, r * end], heat, .13)
def Vropes(p, n):                                      # skin that wrinkles as it slides
    w = p[:, 1] * 17 + 1.1 * np.cos(p[:, 0] * 7) + Znoise(p, .5) * 1.1; return np.sin(w) * .011, np.zeros(len(p))
def Vscabs(at, most=.8, size=.75):                    # islands of cooled skin floating on it
    def skin(p, n): k = np.clip((Znoise(p, size, 2, (1, 1.5, 1)) - at) * 2.6, 0, 1); r = Vropes(p, n)[0]; return r * (1 - k) + k * .03, k * most
    return skin
ROCK, ROCK2 = '#544a4c', '#473e41'
def Vbody(rows=2, w=1.0):                              # courses of rough blocks
    q = random.Random(12)
    for j in range(rows):
        cuts = [-w, *[(-.42, .3), (-.2, .52)][j % 2], w]; h = .8 / rows
        for a, b in zip(cuts, cuts[1:]): Zx(((a + b) / 2, -.85 + h * (j + .5), q.uniform(-.02, .02)), ((b - a) / 2 - .012, h / 2 - .01, .6), q.choice((ROCK, ROCK2)), .012, rnd=.06)
def Vbands(xs, lid=True, mat='iron', y=-.05):
    for x in xs:
        box(x, -.45, .15, .82, mat, 1.3, 0, .03); [ball(x, b, .042, 'steel', .66) for b in (-.7, -.24)]
        if lid: Qhalf(.655, .52, .15, mat, x, y, 14)

def molten1():      # boils over: the lid is pushed up, a thick lip wells out of the gap and hangs down in heavy drops
    Vsculpt('m1 rock', lambda: (Vbody(), Vlid(ROCK, 0, .1, tip=5)), 'rock')
    def f():
        Zx((0, .02, 0), (.98, .1, .58), HOT, .05, wet=.9); Vt([(-1.0, .0, .3), (-.96, .0, .6), (-.6, .03, .67), (-.2, -.01, .69), (.25, .03, .68), (.65, -.01, .68), (.97, .02, .6), (1.0, .0, .3)], [.1, .12, .13, .15, .12, .15, .12, .1])
        for x, y, r, l in ((-.86, -.5, .1, .02), (-.52, -.24, .1, 0), (-.2, -.7, .135, -.03), (.1, -.3, .085, .02), (.42, -.52, .11, .0), (.7, -.66, .12, .03), (.93, -.28, .085, 0)): Vrun(x, -.02, y, r, .64, l)
    Vsculpt('m1 lava', f, 'lava', Vscabs(1.25, .5, .8)); sub(At(0, .1, -.6) @ Rot(-5, 'X') @ At(0, 0, .6), lambda: [Qhalf(.655, .52, .15, 'iron', x, 0, 14) for x in (-.72, .72)])
def molten2():      # drowned: poured over from above, a thick coat that slides down the front in sheets
    Vsculpt('m2 rock', lambda: (Vbody(), Vlid(ROCK)), 'rock')
    def f():
        Vlid(HOT, .075, w=1.03, k=.1, wet=.95); Vb((-.15, .47, .1), (.6, .12, .4), 1, .16); Vt([(-1.0, .0, .62), (-.4, -.04, .67), (.3, -.02, .67), (1.0, .0, .62)], .11)
        for x, y, r, l in ((-.88, -.62, .15, 0), (-.6, -.42, .14, .02), (-.3, -.2, .12, 0), (.08, -.68, .17, .03), (.34, -.5, .14, .0), (.64, -.22, .11, 0), (.9, -.46, .13, -.02)): Vrun(x, .0, y, r, .62, l, top=1.4, end=1.1)
    Vsculpt('m2 lava', f, 'lava', Vscabs(.75))
def molten3():      # cooling: liquid all through, slabs of thick black crust float on it and it wells up between them
    def chest(col, grow=0, **o): Zx((0, -.45, 0), (1.0 + grow, .41 + grow, .6 + grow), col, .02, rnd=.1, **o); Vlid(col, grow, w=1.0 + grow, k=.05, **o)
    q = np.random.default_rng(8); at = np.array([(x + q.uniform(-.13, .13), y + q.uniform(-.09, .09)) for j, y in enumerate((-.75, -.4, -.05, .32, .68, 1.05)) for x in np.arange(-1.2 + .23 * (j % 2), 1.3, .47)])
    spots = ((-.55, -.12, .24), (.5, -.3, .27), (.02, .2, .2), (-.1, -.72, .16), (.86, .3, .18)); gone = [int(np.argmin(np.hypot(at[:, 0] - x, at[:, 1] - y))) for x, y, r in spots]      # crust that broke away: here it wells out
    def rock():
        chest(ROCK2, .085)
        x, y, z = [(Zlo[i] + Zstep * np.arange(ZD.shape[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
        v = np.where(y < -.05, y, -.05 + .6 * np.arctan2(np.maximum(y + .05, 0), np.maximum(z, -.5))); u = x + .05 * np.sin(v * 9); d = np.sort(np.stack([np.hypot(u - a, (v - b) * 1.1) + 0 * z for a, b in at]), 0)[:2]
        near = np.argmin(np.stack([np.hypot(u - a, (v - b) * 1.1) + 0 * z for a, b in at]), 0); ZD[:] = np.where(np.isin(near, gone), 1, ZD)
        ZD[:] = np.maximum(ZD, .04+ .016 * np.sin(u * 11 + v * 7) - (d[1] - d[0]) * .5)
    Vsculpt('m3 rock', rock, 'rock')
    def f():
        chest(HOT, .03, wet=.86)
        for i, (x, y, r) in zip(gone, spots):
            x, y = at[i]; a = math.degrees(max(y + .05, 0) / .6); Vb((x, y, .55) if y < -.05 else Von(x, a, -.07), (r * 1.15, r * .9, .2), 1, .1)
            if y < .1: Vt([(x, y, .68), (x + .02, y - r * .9, .73), (x + .04, max(y - r * 1.9, -.84), .73)], [r * .5, r * .36, r * .48], 1, .08)
    Vsculpt('m3 lava', f, 'lava', lambda p, n: (Znoise(p, .7) * .02, .12))
def molten4():      # melting away: under the stone lid the body has gone soft, slumped and run out into a puddle
    Vsculpt('m4 rock', lambda: (Vlid(ROCK, 0, .02), Zx((0, .0, 0), (1.05, .075, .65), ROCK2, .03, rnd=.04)), 'rock')
    def f():
        Zx((0, -.46, 0), (.9, .5, .52), HOT, .1, rnd=.12, wet=.8)
        for x, r, y, h in ((-.78, .2, -.62, .88), (-.3, .29, -.5, 1), (.2, .16, -.7, .82), (.56, .27, -.42, .98), (.88, .15, -.66, .85)): Vt([(x * .94, -.1, .42), (x, y * .75, .5), (x * 1.03, y, .56), (x * 1.08, -.86, .68)], [r * .8, r, r * 1.12, r * 1.2], h, .09)      # it sags in fat folds, no two alike
        for x, r, y in ((-.52, .085, -.4), (.36, .1, -.5), (.76, .07, -.3)): Vrun(x, .0, y, r, .72)
        for x, z, r in ((-.95, .55, .26), (-.5, .72, .28), (0, .74, .3), (.5, .74, .27), (.95, .55, .26)): Vb((x, -.87, z), (r * 1.25, .1, r), 1, .1)
        for x, y, z, r in ((-.28, -.76, .84, .075), (.68, -.77, .82, .06), (.33, -.36, .7, .055)): Vb((x, y, z), r, 1, .025)
    Vsculpt('m4 lava', f, 'lava', Vscabs(1.0, .75, .7)); [chunk(x, y, r, 'lava rock', i + 2, z, (1.3, .7, 1)) for i, (x, y, z, r) in enumerate(((-.72, -.78, .8, .11), (.42, -.8, .9, .13), (-.12, -.82, .95, .08)))]      # lumps of the body still floating in it
    for x in (-.62, .62): Qhalf(.655, .52, .15, 'iron', x, .02, 14); box(x, -.03, .17, .22, 'iron', 1.36, 0, .03); ball(x, -.03, .042, 'steel', .69)
def molten5():      # caged: iron bands hold a chest-shaped lump of lava that swells out between them
    def f():
        Zx((0, -.45, 0), (.98, .38, .54), HOT, .05, rnd=.1, wet=.9); Vlid(HOT, -.04, w=.98, k=.06, wet=.9)
        for x, w in ((-.68, .24), (0, .33), (.68, .24)): Vb((x, -.45, .5), (w * 1.12, .34, .27), 1, .08); Vb(Von(x, 48, -.1), (w * 1.12, .24, .24), 1, .1)
        for x, y, r in ((-.7, -.8, .09), (.12, -.86, .12), (.62, -.76, .08)): Vt([(x, -.62, .72), (x, -.74, .78), (x, y, .78)], [r * 1.3, r, r * 1.2], 1, .1)
    Vsculpt('m5 lava', f, 'lava', Vscabs(.95, .85, .9))
    Vbands((-.98, -.37, .37, .98)); box(0, -.83, 2.14, .11, 'iron', 1.32, 0, .03); box(0, -.05, 2.14, .11, 'iron', 1.34, 0, .03); Hpad('iron', 0, -.07, .8)

def Vnumber(n):
    c = bpy.data.curves.new('n', 'FONT'); c.body = str(n); c.size = .62; c.extrude = .03; c.align_x = 'CENTER'; o = bpy.data.objects.new('n', c); bpy.context.scene.collection.objects.link(o); o.parent = G; o.matrix_basis = At(0, 1.22, 0); c.materials.append(M('bone'))
if 'molten' in WANT:
    keep, ART = ART, OBJ
    sheet({f'mob_molten{i + 1}': (96, 112, lambda i=i, f=f: (Vnumber(i + 1), sub(At(0, -.55, 0), lambda: Hfit(f, 89.6, 65.6)))) for i, f in enumerate((molten1, molten2, molten3, molten4, molten5))}, 'mobs_molten', .05, lambda k: 1, 640); ART = keep
