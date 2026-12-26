# The colors of the world. The models are still built with the names and colors of old (C in styles.py and the others), because the tools find the
# texture of a surface by its color. Only the finished color of every corner goes through of(), which puts one of the 72 colors of src\palette.h in
# its place. PICK says which one by hand, everything else takes the nearest. "pal" in export.req only paints the table (test_results\palette.png).
import os, re
import numpy as np
import styles as st
from styles import C, hexc
SRC = open(os.path.join(st.ROOT, 'src', 'palette.h')).read(); HEX = [h.lower() for h in re.findall(r'0x([0-9a-f]{6})', SRC[SRC.index('WORLD72[72]'):SRC.index('};')])]; assert len(HEX) == 72
STEP = [float(q) for q in re.findall(r'([0-9.]+)f', re.search(r'BROWN\[3\] = \{(.*?)\}', SRC).group(1))]
P = {h: hexc(h) for h in HEX}
for i, t in enumerate(STEP): P['brown%d' % (i + 1)] = P['7e3749'] * (1 - t) + P['ffab7c'] * t
def col(w):
    """a color by its name, or a mix of two: "1cad6c+5ac949*.5" """
    if '+' not in w: return P[w]
    a, b = w.split('+'); b, t = b.split('*'); return P[a] * (1 - float(t)) + P[b] * float(t)
def hexof(c): c = np.clip(c, 0, 1); e = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055); return ''.join('%02x' % int(round(float(v) * 255)) for v in e)
def lab(c):
    c = np.asarray(c, float); M = np.cbrt(np.maximum(c, 0) @ np.array([[.4122215, .5363325, .0514460], [.2119035, .6806995, .1073970], [.0883025, .2817188, .6299787]]).T); return M @ np.array([[.2104543, .7936178, -.0040720], [1.9779985, -2.4285922, .4505937], [.0259040, .7827718, -.8086758]]).T
def apart(x, y): dL = x[..., 0] - y[..., 0]; dC = np.hypot(x[..., 1], x[..., 2]) - np.hypot(y[..., 1], y[..., 2]); h = (x[..., 1] - y[..., 1]) ** 2 + (x[..., 2] - y[..., 2]) ** 2 - dC ** 2; return dL ** 2 + .20 * dC ** 2 + 2.6 * np.maximum(h, 0)
NAMES = list(P); LIB = np.array([P[n] for n in NAMES]); LL = lab(LIB)
def near(c): return NAMES[int(np.argmin(apart(lab(c), LL)))]

# ------------------------------------------------------------------ picked by hand: name=color
PICK = dict(q.split('=') for q in '''
grass=5ac949 leaf=1cad6c+5ac949*.45 leaf2=5ac949 pine=188163 lily=3ed180 palm=5ac949 stem=5ac949 stem2=9fe551 typha=brown1
bark=brown1 trunk=brown2 wood=brown3 wood2=brown1 board=ffab7c floor=ffab7c door=a42f38 dirt=brown1 dirt2=7e3749 path=ffab7c sand=ffd4a7 ropec=ffd4a7
stone=e1e0ff stone2=b6bbf5 rock=b6bbf5+6f7ab8*.35 isle=188163+96d8fa*.4 isle2=6f7ab8+96d8fa*.5 wall=ffe3e2 wall2=ffd4a7 roof=db5343 roof2=3671d9 glass=96d8fa water=13c5b5 sea=0ba0a7
skin=ffcab8 tan=ffab7c dskin=brown2 hair=7e3749 blond=ffcf70 gray=b6bbf5 seed=3c2339 black=151b33
coat=ffad5b pants=303c6c boot=3c2339 hat=ffcf70 band=de3d4d scarf=de3d4d bag=brown1 shirt=4884fc shirt2=ff87ba skirt=4b5499 apron=ffe3e2 linen=ffe3e2 khaki=ffd4a7 plum=58335e wine=932c5b tweed=7e3749 capg=1cad6c petalb=9593ff
awn=de3d4d awnw=ffffff carpet=a42f38 brass=ffcf70 gold=ffcf70 silver=e1e0ff steel=b6bbf5 steel2=6f7ab8 iron=4b5499 net=ffffff white=ffffff lamp=fff184
inwall=ffe3e2 inwall2=13c5b5+b6bbf5*.35 hwall=ffe3e2 hpanel=13c5b5+b6bbf5*.35 whitew=efe0ff marble=ffffff marble2=e1e0ff chk1=ffffff chk2=ffcab8
swbark=58335e swbark2=3c2339 moss1=9fe551+188163*.5 moss2=188163 rotw=7e3749 rotw2=brown1 thatch=brown3 thatch2=brown1
mesa=ff8d57 mesa2=ffab7c sandst=ffd4a7 sandst2=ffab7c temple=b6bbf5+3ed180*.25 temple2=6f7ab8+1cad6c*.35 basalt=303c6c basalt2=4b5499 slate=4b5499 lavac=ff725e snowc=ffffff ice=c5e8fe ice2=efe0ff
lhw=ffffff lhr=de3d4d lhs=b6bbf5 lhd=00748d chestw=brown2 chestd=7e3749 birch=ffe3e2 soil=7e3749 logc=brown2 jtrunk=brown1 bigleaf=1cad6c bigleaf2=9fe551 cact=1cad6c cact2=5ac949 vine=1cad6c+5ac949*.4 drybush=ffad5b
fur_fox=ff8d57 fur_foxw=ffe3e2 fur_dark=3c2339 fur_fen=ffd4a7 fur_fenw=ffffff fur_jag=ffad5b fur_jagw=ffd4a7 fur_jagd=db5343 fur_bear=ffffff fur_bear2=e1e0ff fur_goat=b6bbf5 fur_goat2=e1e0ff nosek=151b33 hornk=7e3749 earp=ff90a3
bone=ffe3e2 bone2=ffcab8 ivory=ffe3e2 clay=db5343 clay2=3c2339 clay3=ffcab8 coin=ffcf70 coin2=ffad5b maskg=ffcf70 apple=de3d4d
tile=e1e0ff foss=ffd4a7 pale=ffcab8 artw=ffd4a7 arcb3=ffd4a7 canvasg=ffd4a7 w4=ffd4a7 gearg=6f7ab8 contx=b6bbf5 chrome=b6bbf5 skatel=b6bbf5 salm=b6bbf5 gullg=b6bbf5 skips=6f7ab8 brick3=6f7ab8 edel=ffffff edel2=eafcc2 scopew=ffffff chalk=ffffff
labw=c5e8fe labp=96d8fa iron2=4b5499 dark=303c6c rifl=303c6c camb=303c6c w5=9593ff w7=a42f38 w9=3358c2 tulip=fe446b cactf=f450b3 dartp=f450b3 orch=f450b3 slate2=7e3749 leatherc=brown1 gem=9d80ff gem2=e2c5ff keycap=ffffff lace=ffe3e2 trk2=ffe3e2
charr3=ffe3e2 paper=ffe3e2 coral=ff725e coral3=f450b3 coro=ff8d57 star=ff8d57 star2=ffcab8 koi2=ff8d57 curtain=932c5b plush=a42f38 domew=4647b3 domew2=4b5499 domep=321e7f tankw=00748d tankp=264c73 oddw=7043a0 oddp=321e7f lunae=932c5b dmoth=58335e wing=3358c2 wing2=6cc0ff fglow=9fe551 pump=ff8d57 pump2=db5343 pstem=1cad6c fish=ff8d57 fin=db5343 shroom=db5343 copper=ff8d57 bellb=ffad5b lampc=ffad5b copperp=ff8d57 brick=db5343 deckw=ffab7c deckt=ffab7c
'''.split())
MAP = {}
def ready():
    """after every tool has put its colors into C"""
    for k in C:
        q = np.asarray(C[k][:3], float)
        if q.min() < 5e-4 and q.max() > .5 and k[:2] in ('kA', 'kB', 'kC'): continue      # the areas of the families, the game paints them
        MAP[k] = PICK.get(k) or near(q)
    lost = [k for k in PICK if k not in C]; print('PACK palette: %d colors, %d by hand%s' % (len(MAP), len(PICK), ', unknown: ' + ' '.join(lost) if lost else ''))
CLASH = {}
def of(c, name='', paint=None):
    """c: colors of a model, one per corner. Surfaces with a color out of C get its palette color; shades and mixes of those become the same shades and mixes of the palette's"""
    if not MAP: return c
    c = np.asarray(c, float); u, inv = np.unique(np.round(c, 5), axis=0, return_inverse=True); inv = inv.ravel(); keys = list(MAP); lib = np.array([C[k][:3] for k in keys]); out = u.copy(); d = np.abs(u[:, None] - lib[None]).max(2) if len(u) < 6000 else np.stack([np.abs(lib - q).max(1) for q in u]); at = d.argmin(1); exact = d.min(1) < 2e-4
    used = sorted({keys[i] for i in at[exact]}); new = {k: col(MAP[k]) for k in used}; by = {}
    for k in used: by.setdefault(MAP[k], []).append(k)
    lum = lambda q: float(np.dot(q, (.21, .72, .07))) + .004
    for w, ks in by.items():      # two surfaces of one thing that would end up the same: the farther one keeps how much brighter or darker it was
        if len(ks) < 2: continue
        ks.sort(key=lambda k: apart(lab(C[k][:3]), lab(col(w)))); l0 = lum(C[ks[0]][:3])
        for k in ks[1:]:
            s = float(np.clip((lum(C[k][:3]) / l0) ** .8, .50, 1.5))
            if .8 < s < 1.25 and float(apart(lab(C[k][:3]), lab(C[ks[0]][:3]))) > .0015: s = .74 if s <= 1 else 1.3
            new[k] = np.minimum(new[k] * s, 1); CLASH.setdefault((ks[0], k, w), []).append(name)
    if used: out[exact] = np.array([new[keys[i]] for i in at[exact]])
    rest = np.where(~exact)[0]
    if len(rest):
        mine = used or [keys[i] for i in sorted(set(at[rest]))][:24]; A = np.array([C[k][:3] for k in mine]); N = np.array([new[k] if k in new else col(MAP[k]) for k in mine]); I, J = np.triu_indices(len(mine), 1)
        for r in rest:
            q = u[r]; s = np.clip((A @ q) / np.maximum((A * A).sum(1), 1e-9), .2, 2.2); e = np.abs(s[:, None] * A - q).sum(1) + .03 * np.abs(np.log(s)) * q.max(); i = int(e.argmin()); best = e[i]; v = N[i] * s[i]
            if best > .004 and len(I):
                D = A[J] - A[I]; t = np.clip(((q - A[I]) * D).sum(1) / np.maximum((D * D).sum(1), 1e-9), 0, 1); f = np.abs(A[I] + D * t[:, None] - q).sum(1) + .002; j = int(f.argmin())
                if f[j] < best: best = f[j]; v = N[I[j]] * (1 - t[j]) + N[J[j]] * t[j]
            if best > .12 * q.max() + .02: i = int(at[r]); v = col(MAP[keys[i]]) * np.clip(lum(q) / lum(lib[i]), .4, 1.4)
            out[r] = np.minimum(v, 1)
    return out[inv]

# ------------------------------------------------------------------ textures
def neutral(a):
    """the textures that are multiplied with a color: their own brown and beige goes, only a little plum in the dark and peach in the light stays"""
    l = (a[..., :3] * np.array([.3, .59, .11])).sum(-1, keepdims=True); m = float(l.mean()); t = np.clip((l - m) / .5 + .5, 0, 1); tint = np.array([1.015, .955, 1.045]) * (1 - t) + np.array([1.02, 1.0, .975]) * t; b = a.copy(); b[..., :3] = l * tint; return b

def table(path):
    """what became of every color: the old one left, the new one right"""
    import bpy
    keys = sorted(MAP, key=lambda k: (HEX + ['brown1', 'brown2', 'brown3']).index(MAP[k].split('+')[0])); nx = 14; ny = -(-len(keys) // nx); im = np.ones((ny * 30, nx * 90, 4), np.float32) * .16; im[..., 3] = 1
    for i, k in enumerate(keys):
        x = i % nx * 90; y = i // nx * 30
        for j, c in enumerate((np.asarray(C[k][:3]), col(MAP[k]))): h = hexof(c); im[y + 2:y + 28, x + 3 + j * 42:x + 45 + j * 42, :3] = [int(h[a:a + 2], 16) / 255 for a in (0, 2, 4)]
        print('PACK pal %-10s %s -> %s %s' % (k, hexof(np.asarray(C[k][:3])), hexof(col(MAP[k])), MAP[k] + (' *' if k in PICK else '')))
    b = bpy.data.images.new('pal', im.shape[1], im.shape[0]); b.pixels.foreach_set(im[::-1].ravel()); b.file_format = 'PNG'; b.filepath_raw = path; b.save()
