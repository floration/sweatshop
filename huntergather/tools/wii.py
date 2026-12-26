# 2F: medium poly models with detailed painted textures, late 2000s console look.
# The textures are painted here with numpy, tile without seams, and are saved to styles\textures.
# styles.req: "final 2F" (or "draft 2F")
import bpy, sys, os, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import styles as st
from styles import C, hexc, hx, mix, sst, noise, fbm, enc, blur, lum, W, H, SH, DRAFT, POND
from mathutils import Vector

st.NAMES['2F'] = 'MEDIUM POLY'; st.STYLE = 1
TEX = os.path.join(st.OUT, 'textures'); os.makedirs(TEX, exist_ok=True)
C.update({k: hexc(v) for k, v in dict(grass='74b03a', leaf='4c962c', leaf2='6fb336', pine='2f7a4c', stone='d6cab0', stone2='b3a68e', wall='f3e4c0', wall2='e6c896', roof='c9503a', roof2='4577a8', bark='8a6040', isle='6d9d74', isle2='86a4ba', rock='a5a49c').items()})
N = 1024

# ------------------------------------------------------------------ painting tools, everything wraps around
def tn(cx, cy, sd):
    g = np.random.default_rng(sd).random((cy, cx)); x = np.arange(N) * cx / N; y = np.arange(N) * cy / N; i = x.astype(int); j = y.astype(int); f = x - i; e = (y - j)[:, None]; f = f * f * (3 - 2 * f); e = e * e * (3 - 2 * e)
    i1 = (i + 1) % cx; j1 = (j + 1) % cy; return (g[j][:, i] * (1 - f) + g[j][:, i1] * f) * (1 - e) + (g[j1][:, i] * (1 - f) + g[j1][:, i1] * f) * e
def tf(cx, cy, sd, o=5): return sum(tn(min(cx << k, N), min(cy << k, N), sd + k) * .5 ** (k + 1) for k in range(o)) / (1 - .5 ** o)
def tblur(a, r):
    for ax in (0, 1): a = sum(np.roll(a, k, ax) for k in range(-r, r + 1)) / (2 * r + 1)
    return a
def relief(h, k, r=1): return np.clip(1 + k * ((h - np.roll(h, (r, r), (0, 1))) - (np.roll(h, (-r, -r), (0, 1)) - h) * -1) * .5, .45, 1.6)
def cells(c, sd, jit=.8, wx=0, wy=0):
    rng = np.random.default_rng(sd); P = rng.random((c, c, 2)) * jit + (1 - jit) / 2; R_ = rng.random((c, c)); y, x = np.mgrid[0:N, 0:N] * c / N; x = x + wx; y = y + wy; ix = np.floor(x).astype(int); iy = np.floor(y).astype(int)
    f1 = np.full((N, N), 9.); f2 = f1.copy(); who = np.zeros((N, N))
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            p = P[(iy + a) % c, (ix + b) % c]; d = np.hypot(ix + b + p[..., 0] - x, iy + a + p[..., 1] - y); m = d < f1; f2 = np.where(m, f1, np.minimum(f2, d)); who = np.where(m, R_[(iy + a) % c, (ix + b) % c], who); f1 = np.where(m, d, f1)
    return f1, f2, who
def g3(a): return np.repeat(a[..., None], 3, 2)
def ramp(t, *cs): p = np.linspace(0, 1, len(cs)); q = np.array([hx(c) for c in cs]); return np.stack([np.interp(t, p, q[:, k]) for k in range(3)], -1)

def strokes(im, n, ln, wd, cols, sd, up=1., alpha=None):
    """grass blades: thin tapered strokes, dark at the root and light at the tip"""
    rng = np.random.default_rng(sd); x = rng.random(n) * N; y = rng.random(n) * N; a = rng.normal(0, .5, n); L = ln * rng.uniform(.6, 1.3, n); c = cols[rng.integers(0, len(cols), n)] * rng.uniform(.85, 1.15, (n, 1)); bend = rng.normal(0, .5, n)
    for t in np.linspace(0, 1, int(ln * 1.3)):
        cx = x + np.sin(a + bend * t) * L * t; cy = y - np.cos(a + bend * t) * L * t * up; w = wd * (1 - t) ** .7
        for o in range(-int(wd), int(wd) + 1):
            m = np.abs(o) <= w; im[cy[m].astype(int) % N, (cx[m] + o).astype(int) % N] = c[m] * (.55 + .55 * t) * (1.08 if o < 0 else .96)
    return im

# ------------------------------------------------------------------ full color textures
def t_grass():
    b = tf(5, 5, 1); im = ramp(b, '1cad6c', '34b661', '4bc050'); q = np.array([hx(c) for c in ('5ac949', '66d04b', '78d64d', '9fe551')])
    im = strokes(im, 9000, 34, 2, q[:2], 3); im = strokes(im, 8000, 30, 2, q[1:3], 4); im = strokes(im, 5200, 26, 2, q[2:], 5); im = strokes(im, 700, 24, 2, np.array([hx('9fe551'), hx('bef790')]), 6)
    return im * (.86 + .28 * tblur(tf(4, 4, 9, 3), 6))[..., None]
def t_path():
    b = tf(6, 6, 11); im = ramp(b, 'e8996f', 'ffab7c', 'ffbd93', 'ffcab8'); im = im * relief(tf(40, 40, 12, 4), 2.6)[..., None]
    for c, sd, pr in ((13, 14, .30), (26, 15, .20)):
        f1, f2, w = cells(c, sd, .6, (tf(30, 30, 90) - .5) * .25, (tf(30, 30, 91) - .5) * .25); r = .22 + .2 * (w * 7 % 1); s = (w < pr) * sst(r, r - .08, f1); h = np.clip(1 - (f1 / r) ** 2, 0, 1) * (w < pr); shd = np.roll(s, (5, 5), (0, 1)) * (1 - s)
        im = im * (1 - .35 * tblur(shd, 2))[..., None]; im = mix(im, ramp(w / pr, 'cd8f7c', 'ffcab8', 'b9aac8', 'e6cde0') * (relief(tblur(h, 3), 1.9, 3) * (.94 + .12 * tn(256, 256, 5)))[..., None], s)
    return im
def t_sand(): b = tf(4, 4, 21); r = .5 + .5 * np.sin((np.arange(N)[:, None] / N * 14 + (tf(3, 3, 22) - .5) * 5) * 2 * math.pi); im = ramp(b * .7 + r * .25, 'f6bd7c', 'ffd4a7', 'ffe0c4'); im = im * relief(tblur(r, 3), 1.6, 3)[..., None] * (.93 + .14 * np.random.default_rng(3).random((N, N)))[..., None]; return mix(im, hx('ffffff'), (np.random.default_rng(6).random((N, N)) > .996) * .8)
def t_soil(): h = tf(16, 16, 31, 6); f1, f2, w = cells(20, 32); return ramp(h, '3c2339', '5e2d42', '7e3749', '9c5653') * relief(h + .25 * tblur(np.clip(.5 - f1, 0, 1), 2), 5, 2)[..., None]
def t_water():
    f1, f2, w = cells(6, 41, .85, (tf(6, 6, 42) - .5) * .9, (tf(6, 6, 43) - .5) * .9); e = np.exp(-(f2 - f1) * 13); g1, g2, w = cells(13, 44, .85, (tf(8, 8, 45) - .5) * .9, 0); e2 = np.exp(-(g2 - g1) * 14)
    im = ramp(tf(4, 4, 46), '0785a0', '0ba0a7', '13c5b5'); return mix(im, hx('c9f7dd'), np.clip(e * .62 + e2 * .22, 0, 1))
def t_leafcard():
    rng = np.random.default_rng(51); im = g3(np.full((N, N), .5)) * hx('6a9a50'); al = np.zeros((N, N)); y, x = np.mgrid[0:N, 0:N].astype(float)
    for i in range(46):
        a = rng.random() * 6.283; r = (1 - i / 46) ** .6 * 330; cx = 512 + math.cos(a) * r; cy = 512 + math.sin(a) * r; an = a + rng.normal(0, .5); L = rng.uniform(120, 165); u = ((x - cx) * math.cos(an) + (y - cy) * math.sin(an)) / L; v = (-(x - cx) * math.sin(an) + (y - cy) * math.cos(an)) / L
        half = .36 * np.sqrt(np.clip(1 - u * u, 0, 1)) * (1 - .35 * u); m = (np.abs(v) < half) & (np.abs(u) < 1); vein = np.exp(-(v / .022) ** 2) + .5 * np.exp(-((((u - np.abs(v) * 1.1) * 5) % 1 - .5) / .09) ** 2) * (np.abs(v) > .03)
        sh = im * .55; s2 = (np.abs(v - .05) < half * 1.12) & (np.abs(u) < 1.06) & (al > 0) & ~m; im[s2] = im[s2] * .72
        c = (.42 + .17 * i / 46 + .1 * u + np.where(v > 0, -.045, .04) + .10 * vein) * rng.uniform(.92, 1.1); im[m] = (c[..., None] * np.array([1.0, 1.04, .9]))[m]; al[m] = 1
    return np.concatenate([im, al[..., None]], 2)

# ------------------------------------------------------------------ detail that is multiplied with the color of the thing
def d_soft(): return g3(.95 + .1 * tf(6, 6, 61))
def d_leaf(): f1, f2, w = cells(16, 62, .9, (tf(12, 12, 63) - .5) * .6); return g3((.62 + .42 * w) * (.75 + .35 * sst(.0, .35, f2 - f1)) * relief(tblur(-f1, 2), 2.2, 4))
def d_bark():
    x = np.arange(N)[None] / N; w = tf(5, 3, 71) * .22; r = np.abs(((x + w) * 11) % 1 - .5) * 2; r2 = np.abs(((x + w * 1.6 + tf(7, 5, 72) * .1) * 23) % 1 - .5) * 2; h = r ** .6 * .7 + r2 * .3; h = h * (.75 + .5 * tf(10, 22, 73, 4)); return ramp(np.clip(h, 0, 1), '5a4a40', '9a8674', 'd4c0a8', 'fff0d8') * 1.12 * relief(tblur(h, 1), 1.7, 3)[..., None]
def d_wood():
    y = np.arange(N)[:, None] / N; k = tf(2, 7, 81, 4); g = (y * 9 + k * 5) % 1; g = np.minimum(g / .8, (1 - g) / .2); f = tn(8, 512, 82) * .5 + tn(16, 256, 83) * .5; return mix(ramp(g * .75 + f * .25, '9c7f66', 'd2b496', 'ffe9cc'), g3(np.ones((N, N))), .3) * (1.0 + .16 * (f - .5))[..., None]
def d_planks():
    y = np.arange(N)[:, None] / N * 5; i = (y % 1); w = d_wood() * (.88 + .24 * np.random.default_rng(9).random(5)[y.astype(int) % 5])[..., None]; return w * (1 - .6 * np.exp(-(np.minimum(i, 1 - i) / .03) ** 2))[..., None] * (1 + .16 * np.exp(-((i - .08) / .04) ** 2))[..., None]
def d_shingle():
    R_ = 6; y = np.arange(N)[:, None] / N * R_ * np.ones((1, N)); x = np.arange(N)[None] / N * 6; row = y.astype(int); f = y % 1; u = x + .5 * (row % 2); k = np.floor(u).astype(int) % 6; q = u % 1 - .5; rnd = np.random.default_rng(91).random((R_, 6))
    low = .98 - 1.1 * np.abs(q) ** 3.2 * 1.6; tint = rnd[row, k]; body = (.80 + .32 * tint) * (.70 + .42 * f); body = np.where(np.abs(q) > .475, body * .55, body); under = f > low; r2 = (row + 1) % R_; body = np.where(under, (.80 + .32 * rnd[r2, np.floor(u + .5).astype(int) % 6]) * .5, body); edge = np.exp(-((f - low + .05) / .03) ** 2) * ~under
    hue = np.stack([1 + .06 * (tint - .5), np.ones_like(tint), 1 - .10 * (tint - .5)], -1); return hue * ((body + .22 * edge) * (.9 + .22 * tf(20, 40, 92, 4)))[..., None]
def d_stone(): h = tf(5, 5, 101, 6); c = np.abs(tf(4, 4, 105, 5) - .5); s = sst(.62, .8, tf(9, 9, 108)); return ramp(h, 'b0a596', 'dcd2c2', 'fff8ea') * (relief(tf(30, 30, 102, 4), 2.6, 2) * (1 - .42 * np.exp(-(c / .006) ** 2)))[..., None] * (1 - s[..., None] * np.array([.24, .15, .30]))
def d_blocks():
    R_ = 5; w = (tf(8, 8, 111) - .5) * .08; y = np.arange(N)[:, None] / N * R_ + w; x = np.arange(N)[None] / N * 3 + w; row = np.floor(y).astype(int) % R_; u = x + .5 * (row % 2); k = np.floor(u).astype(int) % 3; a = np.minimum(u % 1, 1 - u % 1) * 1.67; b = np.minimum(y % 1, 1 - y % 1); d = np.minimum(a, b); t = np.random.default_rng(112).random((R_, 3))[row, k]; h = sst(.02, .10, d)
    return mix(g3(np.full((N, N), .66)) * hx('e8dcc8') * 1.1, ramp(t, 'd8cbb8', 'f6ecdc', 'e6d2b6', 'fff6e6') * (.88 + .24 * tf(9, 9, 113))[..., None], h) * relief(tblur(h * 1. + .25 * tf(24, 24, 114, 4), 2), 1.5, 4)[..., None]
def d_plaster(): h = tf(7, 7, 121, 5) * .6 + tf(4, 18, 122, 4) * .4; p = sst(.63, .68, tf(3, 3, 126, 5)); br = d_blocks() * hx('d99a72') * .95; im = ramp(h, 'e2d8c8', 'fdf6ea', 'ffffff') * relief(tblur(h, 1), 2.4, 3)[..., None]; rim = p * (1 - p) * 4; return mix(im, br, p) * (1 - .3 * rim)[..., None]
def d_cloth(): y, x = np.mgrid[0:N, 0:N] / N; a = .5 + .5 * np.sin((x + y) * 48 * 2 * math.pi); b = .5 + .5 * np.sin((x - y) * 48 * 2 * math.pi); return g3((.84 + .16 * a * (.6 + .4 * b)) * (.9 + .2 * tf(5, 5, 131)))
def d_straw(): y, x = np.mgrid[0:N, 0:N] / N; c = 14; i = (np.floor(x * c) + np.floor(y * c)) % 2; u = np.where(i > 0, x * c % 1, y * c % 1); v = np.where(i > 0, y * c % 1, x * c % 1); s = np.sin(u * math.pi) ** .5; f = .5 + .5 * np.sin(v * 4 * 2 * math.pi); return ramp(s * (.72 + .28 * f), '8c7048', 'd8bc88', 'fff4d4') * 1.06
def d_leather(): f1, f2, w = cells(34, 141); return g3((.78 + .3 * sst(0, .3, f2 - f1)) * (.85 + .3 * tf(4, 4, 142)))
def d_rock(): h = tf(4, 4, 151, 6); f1, f2, w = cells(5, 152, .9, (tf(6, 6, 153) - .5) * 1.2, (tf(6, 6, 154) - .5) * 1.2); cr = np.exp(-((f2 - f1) / .03) ** 2); m = sst(.56, .68, tf(5, 5, 156)); im = ramp(h * .7 + w * .3, 'a49c90', 'd6d0c4', 'fffaf0') * (relief(h, 9, 3) * (1 - .4 * cr))[..., None]; return mix(im, im * np.array([.78, .98, .55]), m * .8)
def d_isle(): f1, f2, w = cells(46, 161, .95, (tf(9, 9, 162) - .5) * 2, (tf(9, 9, 163) - .5) * 2); return g3((.74 + .34 * w) * (.72 + .5 * tf(4, 4, 164)) * relief(tblur(-f1, 2), 1.1, 3)) * np.array([1, 1.02, .95])
def d_scales():
    R_ = 16; y = np.arange(N)[:, None] / N * R_ * np.ones((1, N)); x = np.arange(N)[None] / N * R_ / 2 * 1.; b = np.full((N, N), .8); dn = np.zeros((N, N), bool)
    for k in (0, 1): r = np.floor(y).astype(int) - k; u = x + .5 * (r % 2); d = np.hypot((u % 1 - .5) * 2, (y - r) * .62); m = (d < 1.0) & ~dn; b = np.where(m, .72 + .42 * d - .5 * sst(.86, 1., d), b); dn |= m
    return g3(b * 1.05).transpose(1, 0, 2)
def d_wing(): f1, f2, w = cells(7, 171, .9); y, x = np.mgrid[0:N, 0:N] / N; return g3((.80 + .35 * tf(5, 5, 172)) * (1 - .55 * np.exp(-((f2 - f1) / .045) ** 2)))
def d_gem(): x = tn(18, 3, 181) * .6 + tn(60, 6, 182) * .4; return ramp(x, 'a48cc8', 'e8d8ff', 'ffffff') * (.86 + .3 * tf(3, 5, 183))[..., None]
def d_shell(): y = np.arange(N)[None] / N; r = .5 + .5 * np.sin((y * 12 + (tf(4, 4, 191) - .5) * .5) * 2 * math.pi); return ramp(r * .7 + tf(8, 8, 192) * .3, 'b08a70', 'f0d8c0', 'fff4e2') * relief(tblur(r, 2) * np.ones((N, N)), 1.2, 3)[..., None]
def d_glass(): y, x = np.mgrid[0:N, 0:N] / N; s = ((x + y) * 1.0) % 1; return mix(ramp(1 - y, 'a8d4e8', 'e8faff'), hx('ffffff'), sst(.30, .32, s) * sst(.46, .44, s) * .8 + sst(.52, .53, s) * sst(.58, .57, s) * .7)

# what each color is made of: texture, world size of one tile, mapping, gloss
KIND = dict(leaf=('leaf', 1.3, 'box', 0), leaf2=('leaf', 1.3, 'box', 0), pine=('leaf', 1.1, 'box', 0), lily=('leaf', 2.4, 'box', .3), bark=('bark', 1.1, 'uv', 0), wood=('wood', .9, 'uv', .1), wood2=('wood', 1.0, 'uv', .15), stone=('stone', 1.8, 'uv', .1), stone2=('stone', 1.5, 'uv', .08),
    roof=('shingle', 1.75, 'roof', .1), roof2=('shingle', 1.75, 'roof', .15), wall=('plaster', 2.6, 'uv', 0), wall2=('blocks', 2.1, 'uv', .05), door=('planks', 1.05, 'uv', .25), coat=('cloth', 1.3, 'uv', 0), pants=('cloth', 1.2, 'uv', 0), scarf=('cloth', .9, 'uv', 0), band=('cloth', .6, 'uv', 0), boot=('leather', .5, 'box', .3), bag=('leather', .5, 'uv', .25), hat=('straw', .55, 'uv', 0),
    rock=('rock', 1.3, 'box', .05), isle=('isle', 16, 'box', 0), isle2=('rock', 22, 'box', 0), fish=('scales', .8, 'uv', .5), fishb=('scales', .8, 'uv', .5), fin=('wing', .5, 'uv', .3), wing=('wing', .8, 'uv', .2), wing2=('wing', .6, 'uv', .2), gem=('gem', .5, 'uv', .9), gem2=('gem', .5, 'uv', .9), shell=('shell', .8, 'uv', .3), shell2=('shell', .8, 'uv', .3),
    glass=('glass', .8, 'uv', .7), apple=('soft', .5, 'box', .6), mush=('soft', .8, 'box', .5), beetle=('soft', .6, 'box', .9), beetle2=('soft', .6, 'box', .9), black=('soft', .6, 'box', .5), gold=('soft', .6, 'box', .8))
KEYS = list(C); GRAIN = ('wood', 'planks', 'gem')

# ------------------------------------------------------------------ medium poly meshes with texture coordinates
st.seg = lambda n: max(6, min(16, int(n * .56)))
ORIG = {k: getattr(st, k) for k in ('lathe', 'tube', 'mesh', 'ground')}
class Bag(st.Bag):
    def __init__(s): super().__init__(); s.uv = []; s.hint = None
    def add(s, V, F, col, mid=None, smooth=True):
        V = np.asarray(V, float); f0 = len(s.f); super().add(V, F, col, mid, smooth); M = np.array(s.m[-1])[:3, :3]; det = np.linalg.det(M); sc = abs(det) ** (1 / 3); hint, s.hint = s.hint, None
        if mid in (1, 2, 3, 6): s.uv += [((0, 0),) * len(f) for f in F]; return
        L = V * np.linalg.norm(M, axis=0); ext = np.ptp(L, axis=0); c0 = np.asarray(col[0] if isinstance(col, np.ndarray) and col.ndim == 2 else col)[:3]; key = KEYS[int(np.argmin([np.abs(C[k] - c0).sum() for k in KEYS]))]; kd, ts, mp, _ = KIND.get(key, ('soft', 1, 'box', 0)); off = np.random.default_rng(len(s.f)).random(2) if kd in GRAIN else np.zeros(2)
        for fi, f in enumerate(F):
            if hint and fi < len(F) - 2:
                n, ln, rep = hint; ks = [q % n for q in f]; wrap = max(ks) - min(ks) > 1; o = [((k + n if wrap and k < n / 2 else k) / n * max(1, round(rep * sc / ts)), ln[q // n] * sc / ts) for q, k in zip(f, ks)]
                if kd in GRAIN: o = [(b, a) for a, b in o]
            else:
                p = L[list(f)]; nn = np.cross(p[1] - p[0], p[2] - p[0]); d = int(np.argmax(np.abs(nn))); a, b = {0: (1, 2), 1: (0, 2), 2: (0, 1)}[d]
                if mp == 'roof': a, b = (1, 0) if d == 2 else (a, b); q = p[:, [a, b]] * ((1, -1) if d == 2 else (1, 1))
                else:
                    if kd in GRAIN and ext[b] > ext[a]: a, b = b, a
                    q = p[:, [a, b]]
                if kd == 'glass': q = (q - L.min(0)[[a, b]]) / max(ext[a], ext[b], 1e-6) * ts
                o = [tuple(x) for x in q / ts + off]
            s.uv.append(tuple(reversed(o)) if det < 0 else tuple(o))
def lathe(prof, col, n=28, mid=None, smooth=True, colf=None):
    q = np.array(prof, float); st.B.hint = (st.seg(n), np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))]), 2 * math.pi * q[:, 0].max()); ORIG['lathe'](prof, col, n, mid, smooth, colf)
def tube(P, rad, col, n=12, mid=None, colf=None, up=(0, 0, 1)):
    q = np.array([tuple(p) for p in P], float); r = rad if np.isscalar(rad) else max(x if np.isscalar(x) else max(x) for x in rad); m = st.seg(n) if n > 8 else n; st.B.hint = (m, np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]), 2 * math.pi * r); ORIG['tube'](P, rad, col, n, mid, colf, up)
def ground():  # one surface, the shader blends grass, path and sand
    V, F, col, mid = ORIG['ground'](); return V, F, np.tile(C['grass'], (len(F), 1)), np.ones(len(F))
st.Bag, st.lathe, st.tube, st.ground = Bag, lathe, tube, ground

def fields(x, y):
    pts = np.array([p[:2] for q in st.PATHS for p in st.curve([(a, b, 0) for a, b in q], 30)]); dp = np.full(len(x), 99.)
    for p in pts: dp = np.minimum(dp, np.hypot(x - p[0], y - p[1]))
    w = .12 * np.sin(x * 2.1 + y) + .1 * np.sin(y * 2.7 - x * .6); d = np.sqrt(((x - POND[0]) / POND[2]) ** 2 + ((y - POND[1]) / POND[3]) ** 2)
    return np.stack([.74 - dp - w * .5, np.maximum((1.25 - d) * 2.4 - w * .3, (y - 14.2) * .5), .74 - np.hypot(x + st.DIG[0], (y + st.DIG[1]) * 1.3) - w * .3], 1)

def mesh(name):
    ob = ORIG['mesh'](name); me = ob.data; B = st.B; cc = np.array(B.c); lib = np.array([C[k] for k in KEYS]); u, inv = np.unique(np.round(cc[:, :3], 6), axis=0, return_inverse=True); kk = np.array([int(np.argmin(np.abs(lib - q).sum(1))) for q in u])[inv.ravel()]
    slots = {}; idx = np.zeros(len(cc), np.int32)
    for i in np.unique(kk): slots[KEYS[i]] = len(slots); idx[kk == i] = slots[KEYS[i]]
    for nme, m in (('#ground', cc[:, 3] == 1), ('#water', (cc[:, 3] == 4) | (cc[:, 3] == 5))): slots[nme] = len(slots); idx[m] = slots[nme]
    made = {}
    for k in slots: q = k if k[0] == '#' else KIND.get(k, ('soft', 1, 'box', 0)); made[q] = made.get(q) or material(q); me.materials.append(made[q])
    me.polygons.foreach_set('material_index', idx); uv = me.uv_layers.new(name='UVMap'); uv.data.foreach_set('uv', np.array([x for f in B.uv for x in f], np.float32).ravel())
    co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); at = me.attributes.new('fld', 'FLOAT_VECTOR', 'POINT'); at.data.foreach_set('vector', fields(co[:, 0], co[:, 1]).astype(np.float32).ravel()); print('STYLE mesh', name, len(me.polygons), 'faces'); return ob
st.mesh = mesh

def cards(ob):  # leaf cards standing off the crowns so the outline is leaves, lit like the round crown
    rng = np.random.default_rng(2); me = ob.data; B = st.B; me.calc_loop_triangles(); nt = len(me.loop_triangles); tri = np.empty(nt * 3, int); me.loop_triangles.foreach_get('vertices', tri); tri = tri.reshape(-1, 3); pi = np.empty(nt, int); me.loop_triangles.foreach_get('polygon_index', pi)
    co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); vn = np.empty_like(co).ravel(); me.vertices.foreach_get('normal', vn); vn = vn.reshape(-1, 3); c = np.array(B.c)[pi]; P = co[tri]; fn = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(fn, axis=1) / 2
    lk = lambda k: np.abs(c[:, :3] - C[k]).sum(1) < 1e-4; pine = lk('pine'); ok = (lk('leaf') | lk('leaf2') | pine) & (c[:, 3] < 5000) & (P[:, :, 1].mean(1) < 30); k = np.repeat(np.arange(nt), rng.poisson(np.where(ok, ar * np.where(pine, 30, 24), 0))); fr = P[lk('apple')].mean(1); fr = fr[fr[:, 2] > 1.2]; ctr = P[k].mean(1); near = np.zeros(len(k), bool)
    for q in fr[::6]: near |= ((ctr - q) ** 2).sum(1) < .24 ** 2
    k = k[~near]; n = len(k); w = rng.dirichlet((1, 1, 1), n); p = (P[k] * w[..., None]).sum(1); Nn = (vn[tri[k]] * w[..., None]).sum(1); Nn /= np.maximum(np.linalg.norm(Nn, axis=1), 1e-6)[:, None]
    f = Nn + rng.normal(0, .38, (n, 3)); f /= np.linalg.norm(f, axis=1)[:, None]; t = np.cross(f, rng.normal(0, 1, (n, 3))); t /= np.linalg.norm(t, axis=1)[:, None]; b = np.cross(f, t); s = (np.where(pine[k], .20, .25) * rng.uniform(.75, 1.25, n))[:, None]; p = p + Nn * .045
    V = np.stack([p - t * s - b * s, p + t * s - b * s, p + t * s + b * s, p - t * s + b * s], 1).reshape(-1, 3); m = bpy.data.meshes.new('cards'); m.from_pydata(V.tolist(), [], np.arange(n * 4).reshape(-1, 4).tolist()); u = m.uv_layers.new(name='UVMap'); u.data.foreach_set('uv', np.tile([0, 0, 1, 0, 1, 1, 0, 1], n).astype(np.float32))
    a = m.attributes.new('col', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.repeat(np.concatenate([(c[k, :3] * rng.uniform(.85, 1.25, (n, 1))).clip(0, 1), np.ones((n, 1))], 1), 4, 0).astype(np.float32).ravel()); a = m.attributes.new('sn', 'FLOAT_VECTOR', 'POINT'); a.data.foreach_set('vector', np.repeat(Nn, 4, 0).astype(np.float32).ravel())
    o = bpy.data.objects.new('cards', m); bpy.context.collection.objects.link(o); m.materials.append(material('#card')); print('STYLE cards', n); return o

# ------------------------------------------------------------------ materials
MADE = set(); TINT = lambda name, a: a      # export.py takes the brown out of the d_ ones here, see palette.py
def image(name):
    f = os.path.join(TEX, name + '.png')
    if name not in MADE:
        full = 't_' + name in globals(); a = globals()[('t_' if full else 'd_') + name](); a = a if full else TINT(name, a) * np.array(.6)
        px = np.ones((N, N, 4), np.float32); px[..., :a.shape[2]] = np.clip(a, 0, 1); im = bpy.data.images.new(name, N, N, alpha=True); im.alpha_mode = 'CHANNEL_PACKED'; im.pixels.foreach_set(px[::-1].ravel()); im.filepath_raw = f; im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im); MADE.add(name)
    im = bpy.data.images.load(f, check_existing=True); im.alpha_mode = 'CHANNEL_PACKED'; im.colorspace_settings.name = 'sRGB' if 't_' + name in globals() else 'Non-Color'; return im

def material(kind):
    m = bpy.data.materials.new(str(kind)); m.use_nodes = True; nt = m.node_tree; Q = nt.nodes; Q.clear(); L = nt.links.new; out = Q.new('ShaderNodeOutputMaterial'); p = Q.new('ShaderNodeBsdfPrincipled'); L(p.outputs[0], out.inputs['Surface']); I = p.inputs; g = Q.new('ShaderNodeNewGeometry'); pos = g.outputs['Position']; a = Q.new('ShaderNodeAttribute'); a.attribute_name = 'col'
    def M(op, x, y=0.):
        n = Q.new('ShaderNodeMath'); n.operation = op
        for i, q in enumerate((x, y)): n.inputs.__getitem__(i).__setattr__('default_value', q) if isinstance(q, (int, float)) else L(q, n.inputs[i])
        return n.outputs[0]
    def vec(op, x, y):
        n = Q.new('ShaderNodeVectorMath'); n.operation = op; L(x, n.inputs[0]); i = n.inputs['Scale'] if op == 'SCALE' else n.inputs[1]
        if isinstance(y, (int, float, tuple)): i.default_value = y
        else: L(y, i)
        return n.outputs[0]
    def tex(name, size, how):
        n = Q.new('ShaderNodeTexImage'); n.image = image(name); n.interpolation = 'Cubic'
        if how == 'uv': u = Q.new('ShaderNodeUVMap'); u.uv_map = 'UVMap'; L(u.outputs[0], n.inputs[0])
        else:
            L(vec('SCALE', pos, 1 / size), n.inputs[0])
            if how == 'box': n.projection = 'BOX'; n.projection_blend = .35
        return n
    def blend(f, x, y):
        n = Q.new('ShaderNodeMix'); n.data_type = 'RGBA'; q = [s for s in n.inputs if s.type == 'RGBA']; L(f, n.inputs[0])
        for s, v in zip(q, (x, y)):
            if isinstance(v, np.ndarray): s.default_value = (*v, 1)
            else: L(v, s)
        return [s for s in n.outputs if s.type == 'RGBA'][0]
    def step(x, lo, hi):
        n = Q.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'; L(x, n.inputs[0]); n.inputs[1].default_value = lo; n.inputs[2].default_value = hi; return n.outputs[0]
    I['Roughness'].default_value = .85; I['Specular IOR Level'].default_value = .15; gloss = 0; nrm = None
    if kind == '#ground':
        f = Q.new('ShaderNodeAttribute'); f.attribute_name = 'fld'; s = Q.new('ShaderNodeSeparateXYZ'); L(f.outputs['Vector'], s.inputs[0]); z = Q.new('ShaderNodeSeparateXYZ'); L(pos, z.inputs[0]); gt = tex('grass', 3.1, 'flat'); lu = Q.new('ShaderNodeRGBToBW'); L(gt.outputs[0], lu.inputs[0]); wob = M('ADD', M('MULTIPLY', M('SUBTRACT', lu.outputs[0], .22), -1.1), 0.)
        nz = Q.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = .55; nz.inputs['Detail'].default_value = 3; L(pos, nz.inputs['Vector']); gc = vec('SCALE', gt.outputs[0], M('ADD', M('MULTIPLY', nz.outputs[0], .9), .58))
        sc = blend(step(z.outputs[2], -.14, -.27), tex('sand', 2.1, 'flat').outputs[0], hexc('b08a55')); fo = M('MULTIPLY', step(M('ADD', z.outputs[2], M('MULTIPLY', M('SUBTRACT', nz.outputs[0], .5), .12)), -.31, -.285), step(M('ADD', z.outputs[2], M('MULTIPLY', M('SUBTRACT', nz.outputs[0], .5), .12)), -.235, -.265)); sc = blend(fo, sc, hexc('f4fbf4'))
        c = blend(step(M('ADD', s.outputs[0], wob), -.03, .06), gc, tex('path', 2.3, 'flat').outputs[0]); c = blend(step(M('ADD', s.outputs[1], wob), -.03, .06), c, sc); c = blend(step(M('ADD', s.outputs[2], wob), -.03, .06), c, tex('soil', 1.3, 'flat').outputs[0])
        for q, k in ((0, .28), (1, .2)): e = M('MULTIPLY', step(M('ADD', s.outputs[q], wob), -.16, -.02), step(M('ADD', s.outputs[q], wob), .03, -.02)); c = vec('SCALE', c, M('SUBTRACT', 1., M('MULTIPLY', e, k)))
    elif kind == '#water':
        t1 = tex('water', 2.6, 'flat').outputs[0]; far = tex('water', 13., 'flat').outputs[0]; z = Q.new('ShaderNodeSeparateXYZ'); L(pos, z.inputs[0]); c = blend(step(z.outputs[1], 8., 13.), t1, blend(step(z.outputs[1], 25., 120.), far, hexc('5fb4d0'))); gloss = .75; I['Roughness'].default_value = .12
    elif kind == '#card':
        n = tex('leafcard', 1, 'uv'); c = vec('SCALE', vec('MULTIPLY', a.outputs['Color'], n.outputs[0]), 4.3); L(M('GREATER_THAN', n.outputs[1], .5), I['Alpha']); s = Q.new('ShaderNodeAttribute'); s.attribute_name = 'sn'; nrm = s.outputs['Vector']; L(nrm, I['Normal'])
    else:
        nme, size, how, gloss = kind; c = vec('SCALE', vec('MULTIPLY', a.outputs['Color'], tex(nme, size, 'box' if how == 'box' else 'uv').outputs[0]), 1.72)
        if gloss: I['Roughness'].default_value = .55 - .4 * gloss; I['Specular IOR Level'].default_value = .15 + .45 * gloss
    fr = Q.new('ShaderNodeLayerWeight'); fr.inputs[0].default_value = .28
    if nrm: L(nrm, fr.inputs['Normal'])
    L(c, I['Base Color']); L(vec('ADD', vec('SCALE', c, 1.), (.02, .025, .03)), I['Emission Color']); L(M('ADD', .06, M('MULTIPLY', fr.outputs['Facing'], 0. if kind in ('#ground', '#water') else .32)), I['Emission Strength']); return m

# ------------------------------------------------------------------ picture
def sky(h, w):
    y, x = np.mgrid[0:h, 0:w].astype(float); k = w / 1600; x /= k; y /= k; bg = mix(hx('3f93dd'), hx('c4ebf7'), sst(-10, 175, y)); m = np.zeros((h, w)); hgt = np.zeros((h, w)); rng = np.random.default_rng(12); wx = (fbm(h, w, 60 * k, 3) - .5) * 20; wy = (fbm(h, w, 60 * k, 8) - .5) * 16
    for cx, cy, s in ((835, 118, 1.15), (1010, 60, .7), (60, 84, .8), (640, 36, .55), (1150, 118, .6)):
        for i in range(26):
            a = float(np.clip(rng.normal(0, 1), -1.7, 1.7)); r = rng.uniform(16, 40) * s * math.exp(-a * a * .35); px = cx + a * 74 * s; py = cy - rng.random() * 52 * s * math.exp(-a * a * .8); d = 1 - ((x + wx - px) ** 2 + (y + wy - py) ** 2) / r ** 2; hgt = np.maximum(hgt, np.sqrt(np.clip(d, 0, 1)) * r); m = np.maximum(m, sst(0, .35, d) * sst(cy + 9 * s, cy - 4 * s, y + wy * .3))
    s_ = blur(hgt.astype(np.float32), int(3 * k) + 1); l = np.clip(.72 + (s_ - np.roll(s_, (int(5 * k), int(5 * k)), (0, 1))) * .05, 0, 1); return mix(bg, mix(hx('b4cfe6'), hx('ffffff'), l), m * .96)

def picture(strip):
    st.LOW = False; sc = st.reset(); st.B = Bag(); (st.shelf if strip else st.town)(); ob = mesh('strip' if strip else 'town'); h = SH if strip else H
    if not strip: cards(ob)
    st.lights(sc, sun=4.4, amb=.85, col=(1, .93, .78), sky=(.66, .82, 1), rot=(47, 0, -40), ang=1.6); st.camera(sc, strip, W, h); sc.cycles.transparent_max_bounces = 24
    a = st.shoot(sc, 'p2f_' + ('strip' if strip else 'town'), 48 if DRAFT else 192, False); al = np.clip(a[..., 3:], 0, 1); c = a[..., :3] / np.maximum(a[..., 3:], .004); y, x = np.mgrid[0:h, 0:W].astype(float); k = W / 1600
    c = c * .74; c = c * (1 + c * .22) / (1 + c * .60) * 1.2; im = np.clip(enc(c), 0, 1); g = lum(im)[..., None]; im = np.clip(g + (im - g) * 1.13, 0, 1)
    if strip:
        yy = y / k; bg = mix(hx('ffffff'), hx('dfe9ef'), sst(0, 320, yy)); wv = 250 + 16 * np.sin(x / k / 210); bg = mix(bg, hx('bfe3f0'), sst(wv - 1, wv + 1, yy) * .8); bg = mix(bg, hx('4fb8dc'), np.exp(-((yy - wv) / 2.2) ** 2))
    else: bg = sky(h, W)
    im = im * al + bg * (1 - al)
    if not strip: b = np.maximum(im - .72, 0).astype(np.float32); im = im + blur(b, int(7 * k) + 1) * .35 + blur(b, int(22 * k)) * .35
    return im

if __name__ == '__main__': a = picture(False); b = picture(True); st.save('2F', a, b, hx('5a6a74')); print('STYLES DONE')
