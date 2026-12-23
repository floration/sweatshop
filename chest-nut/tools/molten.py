# Lava as a real liquid, for everything molten: a thick body with its own shape (the distance field of mobs.py), glowing by how
# hot each spot is. Hot where it is deep and faces you, dark red where it curves away, black where a skin has cooled on it.
# Never draw molten things with orange lines. Runs in a set of names of its own (render.py: LAVA), only what starts with V gets out.
# "-- lava" draws all items that use it.
VSIZE, VPAINT = 1, {}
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
def Vview():                                           # where the viewer is, seen from the corner that is being built
    m = Matrix.Identity(4); o = HOME['G']
    while o: m = o.matrix_basis @ m; o = o.parent
    return np.array((m.inverted().to_3x3() @ Vector((0, 0, 1))).normalized())
def Vroom(f):                                          # a dry run, to see how much room it takes
    global Zap
    keep = Zap; C = []
    def note(fn, lo, hi, col, k=.06, op='add', wet=0, skin=1, M=None):
        m = np.array(ZM @ M if M is not None else ZM); C.extend(np.array([[(lo, hi)[(q >> a) & 1][a] for a in range(3)] for q in range(8)], float) @ m[:3, :3].T + m[:3, 3])
    Zap = note
    try: f()
    finally: Zap = keep
    return np.min(C, 0) - .12, np.max(C, 0) + .12
def Vsculpt(name, f, kind='lava', skin=None, size=1):  # skin(p, n) -> (pushed out, cooled 0 to 1). size: how fine it is, 1 for something 2 to 3 units wide
    global ZD, ZC, ZM, Zlo, Zstep, VSIZE
    if name in bpy.data.meshes: me = bpy.data.meshes[name]
    else:
        keep = Zlo, Zstep; VSIZE = size; ZM = Matrix.Identity(4); ZD = None; Zlo, hi = Vroom(f); Zstep = .018 * max(size, .5)
        n = np.ceil((hi - Zlo) / Zstep).astype(int) + 1; ZD = np.full(n, 1, np.float32); ZC = np.zeros((*n, 5), np.float32); f()
        g, F = Zmesh(); p = g * Zstep + Zlo; grad = np.stack([Zsample(ZD, g + np.eye(3)[i] * 1.2) - Zsample(ZD, g - np.eye(3)[i] * 1.2) for i in range(3)], 1); nrm = grad / np.maximum(np.linalg.norm(grad, axis=1, keepdims=True), 1e-6)
        q = p / size; c = Zsample(ZC, g); r1, r2 = .09 * size, .07 * size; dig = 1 - np.clip(Zsample(ZD, g + nrm * r1 / Zstep) / r1, 0, 1); out = np.clip(-Zsample(ZD, g - nrm * r2 / Zstep) / r2, 0, 1)
        if kind == 'lava':
            s, cold = skin(q, nrm) if skin else (0, 0); face = np.clip(nrm @ Vview(), 0, 1); deep = np.clip(-Zsample(ZD, g - nrm * 2 * r2 / Zstep) / r2 / 2, 0, 1)
            heat = c[:, 3] * (.3 + .7 * face ** 1.3) * (.66 + .34 * deep) + .085 * np.clip(Znoise(q, .75, 1, (1.5, .45, 1)), -2, 1.2) - .02 + .06 * dig * c[:, 3]
            col = np.repeat(np.clip(heat * (1 - .9 * cold), .02, 1)[:, None], 3, 1); wet = np.ones(len(p))
        else:
            a = Znoise(q, .42); s = .012 - np.exp(-(a / .16) ** 2) * .045 + np.round(Znoise(q, .6, 2) * 1.6) * .012 + Znoise(q, 1.9, 1) * .013
            k = (1 + .3 * np.clip(Znoise(q, .55, 2), -2, 2)) * (1 - .6 * np.clip(dig * 1.4, 0, 1)) * (1 + .8 * (1 - out)) * (1 + 9 * np.clip(s, -.05, .05)); col = np.clip(c[:, :3] * k[:, None], 0, 1); wet = c[:, 3]
        p = p + nrm * (np.broadcast_to(s, len(p)) * size)[:, None]
        me = bpy.data.meshes.new(name); me.vertices.add(len(p)); me.vertices.foreach_set('co', p.astype(np.float32).ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool)); me.update(calc_edges=True); me.validate()
        a = me.attributes.new('Col', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.hstack([col, wet[:, None]]).astype(np.float32).ravel()); me.materials.append(Vlava() if kind == 'lava' else Zclay()); ZD = ZC = None; Zlo, Zstep = keep; VSIZE = 1
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); o.parent = HOME['G']

# ------------------------------------------------------------------ shapes
HOT, VROCK, VROCK2 = '#808080', '#544a4c', '#473e41'
def Vb(p, r, heat=1, k=.12, **o): Zb(p, r, HOT, k * VSIZE, wet=heat, **o)
def Vt(P, r, heat=1, k=.12, **o): Zt(P, r, HOT, k * VSIZE, wet=heat, **o)
def Vx(p, h, heat=1, k=.1, rnd=.08, **o): Zx(p, h, HOT, k * VSIZE, rnd=rnd, wet=heat, **o)
def Vflow(z, pts, r, heat=1, lift=.35, drop=1.3, k=.1, step=.14):     # runs along pts over the surface z(x, y), or hangs at one depth; a narrow neck and a heavy drop at the end
    P = Zcurve([(x, y, 0) for x, y in pts], 5); t = np.linspace(0, 1, len(P)); R = r * np.interp(t, [0, .55, .88, 1], [1.15, .8, 1.0, drop]); Z = []
    for x, y, _ in P: v = float(np.max(z(np.array([[x]]), np.array([[y]])))) if callable(z) else z; Z.append(v if not Z else max(v, Z[-1] - step * r / .1 * .35))      # past an edge it hangs free
    Vt([(x, y, v + q * lift) for (x, y, _), v, q in zip(P, Z, R)], R, heat, k, n=1)
def Vrun(x, y0, y1, r, z=.63, lean=0, heat=1, top=1.25, end=1.25):    # straight down the front of a chest
    m = y0 + (y1 - y0) * .55; Vt([(x, y0, z), (x + lean * .4, m, z + .01), (x + lean, y1, z + .03)], [r * top, r * .82, r * end], heat, .13)
def Vropes(p, n):                                      # skin that wrinkles as it slides
    w = p[:, 1] * 17 + 1.1 * np.cos(p[:, 0] * 7) + Znoise(p, .5) * 1.1; return np.sin(w) * .011, np.zeros(len(p))
def Vscabs(at, most=.8, size=.75):                     # islands of cooled skin floating on it
    def skin(p, n): k = np.clip((Znoise(p, size, 2, (1, 1.5, 1)) - at) * 2.6, 0, 1); r = Vropes(p, n)[0]; return r * (1 - k) + k * .03, k * most
    return skin
def Vshell(name, shape, cell=.5, gap=.05, grow=.07, missing=.25, seed=1, extra=None, size=1, col=VROCK2):      # liquid inside, slabs of crust floating on it, some of them gone. shape(col, grow, **o)
    def rock():
        shape(col, grow)
        if ZD is None: return
        q = np.random.default_rng(seed); n = np.array(ZD.shape); hi = Zlo + Zstep * n; at = np.array([(x, y, z) for x in np.arange(Zlo[0], hi[0] + cell, cell) for y in np.arange(Zlo[1], hi[1] + cell, cell) for z in np.arange(Zlo[2], hi[2] + cell, cell)]); at = at + q.uniform(-.36, .36, at.shape) * cell; off = q.random(len(at)) < missing
        x, y, z = [(Zlo[i] + Zstep * np.arange(n[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]; a = np.full(n, 99., np.float32); b = a.copy(); gone = np.zeros(n, bool)
        for (u, v, w), o in zip(at.astype(np.float32), off): d = np.sqrt((x - u) ** 2 + (y - v) ** 2 + (z - w) ** 2); near = d < a; b = np.where(near, a, np.minimum(b, d)); a = np.where(near, d, a); gone = np.where(near, o, gone)
        ZD[:] = np.where(gone, 1, np.maximum(ZD, gap - (b - a) * .5))
    Vsculpt(name + ' rock', rock, 'rock', size=size)
    Vsculpt(name + ' lava', lambda: (shape(HOT, 0, wet=.9), extra and extra()), 'lava', lambda p, n: (Znoise(p, .7) * .02, .08), size=size)

# ------------------------------------------------------------------ five chests (chests_more.py)
def Vlid(col, grow=0, y=-.05, w=1.02, k=.03, tip=0, low=0, **o):      # the round lid as a solid
    def fn(x, y_, z): return np.maximum(np.maximum((np.hypot(y_ / (.47 + grow), z / (.6 + grow)) - 1) * (.5 + grow), low - y_), np.abs(x) - w)
    Zap(fn, (-w, -.1, -.8), (w, .7, .8), col, k, M=At(0, y, -.6) @ Rot(-tip, 'X') @ At(0, 0, .6), **o)
def Von(x, a, o=0, y=-.05): a = math.radians(a); return (x, y + (.47 + o) * math.sin(a), (.6 + o) * math.cos(a))      # a spot on the lid, a degrees up from its front edge
def Vbody(rows=2, w=1.0):                              # courses of rough blocks
    q = random.Random(12)
    for j in range(rows):
        cuts = [-w, *[(-.42, .3), (-.2, .52)][j % 2], w]; h = .8 / rows
        for a, b in zip(cuts, cuts[1:]): Zx(((a + b) / 2, -.85 + h * (j + .5), q.uniform(-.02, .02)), ((b - a) / 2 - .012, h / 2 - .01, .6), q.choice((VROCK, VROCK2)), .012, rnd=.06)
def Vbands(xs, mat='iron', y=-.05):
    for x in xs: box(x, -.45, .15, .82, mat, 1.3, 0, .03); [ball(x, b, .042, 'steel', .66) for b in (-.7, -.24)]; Qhalf(.655, .52, .15, mat, x, y, 14)
def Vboiling():      # the lid is pushed up, a thick lip wells out of the gap and hangs down in heavy drops
    Vsculpt('m1 rock', lambda: (Vbody(), Vlid(VROCK, 0, .1, tip=5)), 'rock')
    def f():
        Zx((0, .02, 0), (.98, .1, .58), HOT, .05, wet=.9); Vt([(-1.0, .0, .3), (-.96, .0, .6), (-.6, .03, .67), (-.2, -.01, .69), (.25, .03, .68), (.65, -.01, .68), (.97, .02, .6), (1.0, .0, .3)], [.1, .12, .13, .15, .12, .15, .12, .1])
        for x, y, r, l in ((-.86, -.5, .1, .02), (-.52, -.24, .1, 0), (-.2, -.7, .135, -.03), (.1, -.3, .085, .02), (.42, -.52, .11, .0), (.7, -.66, .12, .03), (.93, -.28, .085, 0)): Vrun(x, -.02, y, r, .64, l)
    Vsculpt('m1 lava', f, 'lava', Vscabs(1.25, .5, .8)); sub(At(0, .1, -.6) @ Rot(-5, 'X') @ At(0, 0, .6), lambda: [Qhalf(.655, .52, .15, 'iron', x, 0, 14) for x in (-.72, .72)])
def Vdrowned():      # poured over from above, a thick coat that slides down the front in sheets
    Vsculpt('m2 rock', lambda: (Vbody(), Vlid(VROCK)), 'rock')
    def f():
        Vlid(HOT, .075, w=1.03, k=.1, wet=.95); Vb((-.15, .47, .1), (.6, .12, .4), 1, .16); Vt([(-1.0, .0, .62), (-.4, -.04, .67), (.3, -.02, .67), (1.0, .0, .62)], .11)
        for x, y, r, l in ((-.88, -.62, .15, 0), (-.6, -.42, .14, .02), (-.3, -.2, .12, 0), (.08, -.68, .17, .03), (.34, -.5, .14, .0), (.64, -.22, .11, 0), (.9, -.46, .13, -.02)): Vrun(x, .0, y, r, .62, l, top=1.4, end=1.1)
    Vsculpt('m2 lava', f, 'lava', Vscabs(.75))
def Vcrusted():      # liquid all through, slabs of thick crust float on it, and where one broke away it wells out and runs
    def chest(col, grow=0, **o): Zx((0, -.45, 0), (1.0 + grow, .41 + grow, .6 + grow), col, .02, rnd=.1, **o); Vlid(col, grow, w=1.0 + grow, k=.05, **o)
    q = np.random.default_rng(8); at = np.array([(x + q.uniform(-.13, .13), y + q.uniform(-.09, .09)) for j, y in enumerate((-.75, -.4, -.05, .32, .68, 1.05)) for x in np.arange(-1.2 + .23 * (j % 2), 1.3, .47)])
    spots = ((-.55, -.12, .24), (.5, -.3, .27), (.02, .2, .2), (-.1, -.72, .16), (.86, .3, .18)); gone = [int(np.argmin(np.hypot(at[:, 0] - x, at[:, 1] - y))) for x, y, r in spots]
    def rock():
        chest(VROCK2, .085)
        if ZD is None: return
        x, y, z = [(Zlo[i] + Zstep * np.arange(ZD.shape[i], dtype=np.float32)).reshape([-1 if j == i else 1 for j in range(3)]) for i in range(3)]
        v = np.where(y < -.05, y, -.05 + .6 * np.arctan2(np.maximum(y + .05, 0), np.maximum(z, -.5))); u = x + .05 * np.sin(v * 9); D = np.stack([np.hypot(u - a, (v - b) * 1.1) + 0 * z for a, b in at]); near = np.argmin(D, 0); d = np.sort(D, 0)[:2]
        ZD[:] = np.where(np.isin(near, gone), 1, np.maximum(ZD, .04 + .016 * np.sin(u * 11 + v * 7) - (d[1] - d[0]) * .5))
    Vsculpt('m3 rock', rock, 'rock')
    def f():
        chest(HOT, .03, wet=.86)
        for i, (x, y, r) in zip(gone, spots):
            x, y = at[i]; a = math.degrees(max(y + .05, 0) / .6); Vb((x, y, .55) if y < -.05 else Von(x, a, -.07), (r * 1.15, r * .9, .2), 1, .1)
            if y < .1: Vt([(x, y, .68), (x + .02, y - r * .9, .73), (x + .04, max(y - r * 1.9, -.84), .73)], [r * .5, r * .36, r * .48], 1, .08)
    Vsculpt('m3 lava', f, 'lava', lambda p, n: (Znoise(p, .7) * .02, .12))
def Vmelting():      # under the stone lid the body has gone soft, slumped and run out into a puddle
    Vsculpt('m4 rock', lambda: (Vlid(VROCK, 0, .02), Zx((0, .0, 0), (1.05, .075, .65), VROCK2, .03, rnd=.04)), 'rock')
    def f():
        Zx((0, -.46, 0), (.9, .5, .52), HOT, .1, rnd=.12, wet=.8)
        for x, r, y, h in ((-.78, .2, -.62, .88), (-.3, .29, -.5, 1), (.2, .16, -.7, .82), (.56, .27, -.42, .98), (.88, .15, -.66, .85)): Vt([(x * .94, -.1, .42), (x, y * .75, .5), (x * 1.03, y, .56), (x * 1.08, -.86, .68)], [r * .8, r, r * 1.12, r * 1.2], h, .09)      # it sags in fat folds, no two alike
        for x, r, y in ((-.52, .085, -.4), (.36, .1, -.5), (.76, .07, -.3)): Vrun(x, .0, y, r, .72)
        for x, z, r in ((-.95, .55, .26), (-.5, .72, .28), (0, .74, .3), (.5, .74, .27), (.95, .55, .26)): Vb((x, -.87, z), (r * 1.25, .1, r), 1, .1)
        for x, y, z, r in ((-.28, -.76, .84, .075), (.68, -.77, .82, .06), (.33, -.36, .7, .055)): Vb((x, y, z), r, 1, .025)
    Vsculpt('m4 lava', f, 'lava', Vscabs(1.0, .75, .7))
    for x in (-.62, .62): Qhalf(.655, .52, .15, 'iron', x, .02, 14); box(x, -.03, .17, .22, 'iron', 1.36, 0, .03); ball(x, -.03, .042, 'steel', .69)
def Vcaged():        # iron bands hold a chest-shaped lump of lava that swells out between them
    def f():
        Zx((0, -.45, 0), (.98, .38, .54), HOT, .05, rnd=.1, wet=.9); Vlid(HOT, -.04, w=.98, k=.06, wet=.9)
        for x, w in ((-.68, .24), (0, .33), (.68, .24)): Vb((x, -.45, .5), (w * 1.12, .34, .27), 1, .08); Vb(Von(x, 48, -.1), (w * 1.12, .24, .24), 1, .1)
        for x, y, r in ((-.7, -.8, .09), (.12, -.86, .12), (.62, -.76, .08)): Vt([(x, -.62, .72), (x, -.74, .78), (x, y, .78)], [r * 1.3, r, r * 1.2], 1, .1)
    Vsculpt('m5 lava', f, 'lava', Vscabs(.95, .85, .9))
    Vbands((-.98, -.37, .37, .98)); box(0, -.83, 2.14, .11, 'iron', 1.32, 0, .03); box(0, -.05, 2.14, .11, 'iron', 1.34, 0, .03); HOME['Hpad']('iron', 0, -.07, .8)

def Vrunes(g):       # the runestone: its signs are cut full of lava, some run over, and it presses out under the lid
    def f():
        for i, x in enumerate((-.78, -.39, 0, .39, .78)): [Vt([(x + a * 1.08, -.45 + b * 1.1, .655) for a, b in l], .05, 1, .03, n=1) for l in g[i]]
        for x, y, e, r in ((-.78, -.7, -.84, .042), (.0, -.7, -.88, .05), (.27, -.7, -.82, .036), (.9, -.7, -.85, .04)): Vrun(x, y, e, r, .67)
        Vt([(-.98, -.05, .6), (-.5, -.03, .64), (0, -.05, .65), (.5, -.03, .64), (.98, -.05, .6)], [.06, .075, .06, .08, .06])
        for x, y, r in ((-.59, -.24, .05), (.2, -.17, .042), (.6, -.32, .052)): Vrun(x, -.05, y, r, .69)
        for i, x in enumerate((-.78, 0, .78)): [Vt([(x + a * .85, .29, -b * .85) for a, b in l], .046, 1, .03, n=1) for l in g[i % 5]]
        Vt([(.42 * math.cos(a), .29, .42 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 24)], .042, .95)
    Vsculpt('runes lava', f, 'lava', Vscabs(1.5, .6, .8), .6)

# ------------------------------------------------------------------ on gear and loot. The things themselves are in their own files, here is only what runs over them
def Varmor(z, skirt):     # wells up out of the collar and from under the breastplate
    pad = lambda X, Y: .24 + .32 * np.sqrt(np.clip(1 - ((np.abs(X) - .67) ** 2 + (Y - .74) ** 2) / .125, 0, 1))
    def f():
        Vflow(z, [(-.42, 1.0), (-.3, .85), (-.12, .77), (.12, .77), (.3, .85), (.42, 1.0)], .075, drop=1.1)
        for P, r in (([(-.3, .84), (-.33, .5), (-.3, .22)], .062), ([(-.08, .76), (-.12, .3), (-.06, -.14)], .085), ([(.12, .76), (.14, .5)], .06), ([(.3, .84), (.34, .45), (.3, .0)], .07)): Vflow(z, P, r)
        Vflow(skirt, [(-.52, -.46), (-.2, -.52), (.15, -.5), (.52, -.46)], .065, .95, lift=.8, drop=1)
        for P, r in (([(-.36, -.5), (-.37, -.86)], .062), ([(.05, -.52), (.06, -1.06)], .08), ([(.4, -.48), (.4, -.72)], .058)): Vflow(skirt, P, r, lift=.7)
        for s in (-1, 1): Vb((s * .66, .93, .42), (.19, .08, .16), 1); Vflow(pad, [(s * .72, .95), (s * .75, .74 - .06 * s)], .06); Vflow(pad, [(s * .56, .94), (s * .55, .82 + .06 * s)], .05)
    Vsculpt('armor lava', f, 'lava', Vscabs(1.5, .7, .8), .6)
def Vsword():        # runs down the blade, over both edges, and collects on the guard
    def f():
        Vt([(0, 1.24, .05), (.02, .95, .05), (-.02, .6, .05), (.02, .25, .05), (-.01, -.2, .05), (0, -.6, .06)], [.02, .05, .075, .07, .095, .11], 1, flat=.8)
        for P, r in (([(.0, .98), (.1, .84), (.13, .62)], .042), ([(-.02, .66), (-.12, .52), (-.16, .24)], .05), ([(.02, .2), (.14, .06), (.18, -.2)], .05), ([(-.04, -.12), (-.14, -.26), (-.17, -.46)], .045)): Vflow(.05, P, r)
        Vb((0, -.68, .08), (.25, .1, .13)); [Vflow(.1, P, r) for P, r in (([(-.2, -.7), (-.21, -.98)], .05), ([(.13, -.72), (.14, -.9)], .045))]
    Vsculpt('sword lava', f, 'lava', Vscabs(1.0, .75, .5), .5)
def Vgreatsword():   # a blade of liquid that slabs of crust hold in shape
    def shape(col, grow=0, **o): Zt([(0, -.5, 0), (0, .1, 0), (0, 1.4, 0), (0, 2.8, 0), (0, 3.7, 0), (0, 4.12, 0)], np.array([.22, .27, .25, .23, .17, .02]) + grow, col, .03, flat=.45, **o)
    def f():
        for P, r in (([(.05, 2.9), (.2, 2.6), (.24, 2.1)], .075), ([(-.05, 1.8), (-.22, 1.5), (-.27, .95)], .085), ([(.05, .8), (.24, .5), (.28, .05)], .085)): Vflow(.1, P, r)
        Vb((0, -.56, .1), (.36, .15, .17)); [Vflow(.14, P, r) for P, r in (([(-.3, -.58), (-.31, -1.0)], .08), ([(.24, -.6), (.25, -.86)], .07))]
    Vshell('greatsword', shape, .42, .03, .05, .3, 4, f, .8)
def Vcube():
    def f():
        Vb((.0, .6, .08), (.36, .1, .32)); Vt([(-.1, .64, .3), (-.13, .62, .6), (-.13, .34, .69), (-.1, -.1, .7)], [.14, .13, .1, .14]); Vt([(.2, .64, .45), (.24, .6, .62), (.25, .4, .69)], [.1, .1, .1]); Vt([(.3, .64, -.05), (.61, .61, -.05), (.69, .3, -.05), (.7, .05, -.05)], [.12, .12, .09, .13])
    Vshell('cube', lambda col, grow=0, **o: Zx((0, 0, 0), (.57 + grow,) * 3, col, .02, rnd=.1, **o), .5, .035, .06, .2, 6, f)
def Vmeteor(): Vshell('meteor', lambda col, grow=0, **o: Zb((0, -.02, 0), (.74 + grow, .68 + grow, .62 + grow), col, .02, **o), .56, .06, .1, .22, 5, lambda: [Vflow(lambda X, Y: .62 * np.sqrt(np.clip(1 - (X / .74) ** 2 - ((Y + .02) / .68) ** 2, 0, 1)), P, r) for P, r in (([(-.2, .3), (-.24, -.12)], .13), ([(.3, .05), (.32, -.4)], .12))])
def Vlog():
    def f(): Vb((.78, 0, .05), (.12, .22, .22)); Vt([(.8, -.1, .2), (.82, -.3, .24), (.82, -.52, .22)], [.1, .08, .11]); Vflow(.34, [(-.2, .12), (-.2, -.3)], .1); Vflow(.32, [(.3, .05), (.31, -.24)], .09)
    Vshell('log', lambda col, grow=0, **o: Zt([(-.8, 0, 0), (.74, 0, 0)], .3 + grow, col, .02, **o), .4, .035, .07, .2, 9, f)
def Vslag():         # poured over the lump
    s = lambda X, Y: .64 * np.sqrt(np.clip(1 - (X / .9) ** 2 - ((Y + .1) / .7) ** 2, 0, 1))
    def f():
        Vb((-.05, .46, .12), (.55, .16, .4)); Vflow(s, [(-.55, .3), (-.2, .28), (.2, .3), (.5, .25)], .15)
        for P, r in (([(-.52, .28), (-.56, -.12)], .12), ([(-.12, .25), (-.14, -.42)], .15), ([(.22, .28), (.24, .0)], .1), ([(.5, .22), (.54, -.28)], .12)): Vflow(s, P, r)
    Vsculpt('slag lava', f, 'lava', Vscabs(.9))
def Vdemonheart(z):  # boils over between the horns
    def f():
        Vb((0, .5, .3), (.42, .16, .28)); Vflow(z, [(-.42, .42), (0, .4), (.42, .42)], .13)
        for P, r in (([(-.4, .4), (-.46, -.02)], .1), ([(-.1, .38), (-.14, -.32)], .14), ([(.14, .4), (.16, .08)], .09), ([(.4, .4), (.36, -.16)], .11)): Vflow(z, P, r)
    Vsculpt('demon heart lava', f, 'lava', Vscabs(1.0))
def Vdragonheart(z): # pumped out of the torn arteries
    def f():
        for x, P, r in ((-.28, [(-.36, .84), (-.33, .5), (-.4, .1), (-.36, -.12)], .11), (.1, [(.14, .86), (.1, .5), (.04, .0), (.08, -.4)], .13), (.42, [(.56, .84), (.46, .5), (.46, .2)], .1)): Vb((x * 1.4, .93, .14), (.14, .1, .13)); Vflow(lambda X, Y: np.maximum(z(X, Y), .22), P, r)
    Vsculpt('dragon heart lava', f, 'lava', Vscabs(1.1))
def Vring():
    def f():
        a = np.linspace(0, 2 * math.pi, 25); Vt([(.54 * math.cos(t), -.12 + .54 * math.sin(t), .1) for t in a], .115 + .035 * np.sin(a * 3 + 1), .95)
        for x, y, e, r in ((-.2, -.62, -.88, .1), (.24, -.6, -.8, .085), (-.52, -.2, -.42, .09)): Vflow(.2, [(x, y), (x, e)], r)
    Vsculpt('ring lava', f, 'lava', Vscabs(.8, .85, .8))
def Vboot(z):        # full to the brim, runs down the leg, stands in it
    def f():
        Vb((-.22, .5, .06), (.27, .08, .24)); Vflow(z, [(-.44, .46), (-.22, .43), (.0, .46)], .07, drop=1.1)
        for P, r in (([(-.38, .44), (-.38, .08)], .065), ([(-.18, .42), (-.17, .0), (-.12, -.3)], .08), ([(-.01, .43), (.0, .2)], .055)): Vflow(z, P, r)
        Vb((.0, -.74, .16), (.48, .12, .34)); Vb((.42, -.76, .18), (.38, .1, .28)); Vflow(z, [(.34, -.36), (.46, -.7)], .08)
    Vsculpt('boot lava', f, 'lava', Vscabs(1.0, .8, .6), .75)
def Vshield(z):      # the whole face is liquid under floating crust
    s = lambda X, Y: z(X, Y, .1)
    def shape(col, grow=0, **o): Zap(lambda x, y, d: np.maximum(np.maximum(np.abs(x) - .68, np.abs(y) - 1.24), np.maximum(d - s(x, y) - .12 - grow, .05 - d)), (-.7, -1.26, 0), (.7, 1.26, .85), col, .02, **o)
    def f():
        top = lambda X, Y: np.maximum(s(X, Y), .2) + .12
        for x, y, rx, ry in ((.3, .62, .24, .17), (.05, -.42, .34, .16), (-.45, -.2, .17, .2), (-.1, -1.18, .5, .1)): Vb((x, y, float(top(np.array([x]), np.array([y]))[0])), (rx, ry, .1), 1, .16)      # it wells up where the crust is gone, and runs from there
        for P, r in (([(.36, .6), (.38, .16)], .08), ([(.2, -.4), (.22, -.98)], .095), ([(-.08, -.42), (-.08, -.76)], .075), ([(-.47, -.24), (-.48, -.66)], .075), ([(-.36, -1.18), (-.36, -1.36)], .07), ([(.1, -1.18), (.1, -1.4)], .08)): Vflow(top, P, r, k=.16)
    Vshell('shield', shape, .46, .035, .06, .3, 7, f, .9)
def Vbar():          # poured over an ingot
    def f():
        Vx((0, .22, 0), (.66, .08, .26), .95, rnd=.07); Vb((-.1, .27, 0), (.42, .08, .18))
        for x, y, r in ((-.46, -.06, .11), (-.12, .04, .09), (.2, -.18, .12), (.52, .0, .09)): Vt([(x, .22, .2), (x, .14, .31), (x + .01, y, .4)], [r * 1.2, r * .95, r * 1.2])
        Vt([(.6, .22, -.02), (.72, .12, -.02), (.8, -.06, -.02)], [.11, .09, .11])
    Vsculpt('bar lava', f, 'lava', Vscabs(1.0))
def Vmold():
    def f(): Vx((0, .1, 0), (.62, .09, .36), .92, rnd=.08); Vb((.15, .16, .05), (.36, .07, .24)); Vt([(.3, .12, .2), (.34, .12, .6), (.35, -.08, .7), (.35, -.36, .69)], [.16, .12, .09, .13]); Vt([(-.3, .12, .3), (-.32, .1, .62), (-.32, -.06, .68)], [.1, .09, .1])
    Vsculpt('mold lava', f, 'lava', Vscabs(1.3, .7, .8))
def Vladle():
    def f(): Vb((0, .11, 0), (.62, .1, .62)); Vb((.1, .16, .15), (.35, .08, .32)); Vt([(.2, .17, .35), (.27, .17, .7), (.3, -.1, .78), (.3, -.5, .72)], [.17, .13, .1, .15]); Vt([(-.3, .14, .5), (-.34, .12, .68), (-.34, -.08, .72)], [.1, .09, .1])
    Vsculpt('ladle lava', f, 'lava', Vropes)
def Vbook():         # eats through the cover
    def f():
        Vb((.38, .56, .25), (.3, .22, .1)); Vb((-.2, -.15, .25), (.2, .14, .08), .95)
        for P, r in (([(.52, .5), (.54, -.08)], .09), ([(.26, .5), (.25, .14)], .075), ([(-.24, -.18), (-.25, -.6)], .075), ([(-.08, -.16), (-.07, -.36)], .06)): Vflow(.25, P, r)
        Vt([(.5, .6, .22), (.68, .5, .16), (.7, .2, .1)], [.1, .08, .09])
    Vsculpt('book lava', f, 'lava', Vscabs(1.0))
def Vdoll():         # comes out of the broken head and out from under the dress
    z = lambda X, Y: np.where(Y > .36, .04 + .23 * np.sqrt(np.clip(1 - (X / .23) ** 2 - ((Y - .6) / .25) ** 2, 0, 1)), np.interp(Y, [-.5, -.02, .3], [.29, .12, .13]))
    def f():
        Vb((.03, .8, .1), (.12, .06, .1)); Vflow(z, [(.03, .8), (.02, .66), (.05, .5), (.05, .3), (.06, .1)], .04)
        for P, r in (([(-.2, -.2), (-.22, -.58)], .045), ([(.1, -.28), (.11, -.66)], .05), ([(.28, -.36), (.29, -.56)], .036)): Vflow(z, P, r)
    Vsculpt('doll lava', f, 'lava', Vscabs(1.2, .8, .6), .5)
def Vvolcano():
    s = lambda X, Y: .76 * np.sqrt(np.clip(((.4 - Y) / 1.15) ** 2 - (X / .95) ** 2, 0, 9))
    def f(): Vb((0, .38, .06), (.27, .1, .2)); [Vflow(s, P, r) for P, r in (([(-.08, .36), (-.2, -.1), (-.42, -.56)], .12), ([(.03, .34), (.02, -.2), (.1, -.68)], .14), ([(.12, .36), (.28, .0), (.44, -.34)], .1))]
    Vsculpt('volcano lava', f, 'lava', Vscabs(1.0))
def Vegg():          # breaks open from inside
    s = lambda X, Y: .62 * np.sqrt(np.clip(1 - (X / .62) ** 2 - ((Y + .02) / .8) ** 2, 0, 1))
    def f():
        for P, r in (([(-.26, .3), (-.28, -.12)], .11), ([(.16, .1), (.18, -.44)], .12)): Vflow(s, P, r)
    Vshell('egg', lambda col, grow=0, **o: Zb((0, -.02, 0), (.56 + grow, .73 + grow, .56 + grow), col, .02, **o), .5, .03, .08, .18, 3, f, col='#6c2420')
VHOT = 'l_metal_hellforged l_sword_ember l_bigsword_lava_cracked l_cube_lava_cube l_mat_meteorite l_scrap_burnt_log l_scrap_slag_lump l_monster_demon_heart l_monster_dragon_heart l_monster_phoenix_egg l_ring_burning l_shoes_burning l_largeshield_lava l_ingot_hell_steel l_ingot_casting_mold l_ingot_molten_gold l_book_burnt_book l_doll_burnt_doll l_dust_volcanic_ash'.split()
