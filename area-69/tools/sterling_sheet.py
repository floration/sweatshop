# Chip Sterling on one page: a large portrait, his moods and his glitches -> obj/sterling.png
#   blender -b -P tools/sterling_sheet.py      (after tools/sterling.py, and tools/sterling.py -- idle big)
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True
from clay import *
import ctypes
from ctypes import wintypes as wt
CH = os.path.join(OBJ, 'show', 'chekharda.ttf')
g = ctypes.WinDLL('gdi32'); u = ctypes.WinDLL('user32')
for fn in ('CreateCompatibleDC', 'CreateFontW', 'CreateDIBSection', 'SelectObject'): getattr(g, fn).restype = ctypes.c_void_p
g.CreateDIBSection.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
g.SelectObject.argtypes = [ctypes.c_void_p] * 2; g.CreateCompatibleDC.argtypes = [ctypes.c_void_p]; g.GetTextFaceW.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_wchar_p]
g.SetTextColor.argtypes = [ctypes.c_void_p, ctypes.c_uint]; g.SetBkMode.argtypes = [ctypes.c_void_p, ctypes.c_int]
u.DrawTextW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_uint]
print('FONT', g.AddFontResourceExW(CH, 0x10, None))
import struct
def family(f):                                          # what the font calls itself: GDI wants exactly that
    d = open(f, 'rb').read(); n = struct.unpack('>H', d[4:6])[0]
    for i in range(n):
        if d[12 + i * 16:16 + i * 16] == b'name': o = struct.unpack('>I', d[20 + i * 16:24 + i * 16])[0]
    c, st = struct.unpack('>HH', d[o + 2:o + 6])
    for i in range(c):
        p, _, _, k, l, q = struct.unpack('>6H', d[o + 6 + i * 12:o + 18 + i * 12])
        if p == 3 and k == 1: return d[o + st + q:o + st + q + l].decode('utf-16-be')
FACE = family(CH); print('FACE', FACE)
def text(s, w, h, px, face=FACE, flags=1 | 4 | 32 | 0x800):
    dc = g.CreateCompatibleDC(None); bi = (ctypes.c_int32 * 10)(40, w, -h, 1 | (32 << 16)); bits = ctypes.c_void_p()
    bm = g.CreateDIBSection(dc, bi, 0, ctypes.byref(bits), None, 0); g.SelectObject(dc, bm)
    fo = g.CreateFontW(-px, 0, 0, 0, 700, 1, 0, 0, 1, 0, 0, 4, 0, face); g.SelectObject(dc, fo); g.SetTextColor(dc, 0xffffff); g.SetBkMode(dc, 1); n = ctypes.create_unicode_buffer(64); g.GetTextFaceW(dc, 64, n)
    if n.value != face: print('WRONG FONT', n.value)
    r = wt.RECT(0, 0, w, h); u.DrawTextW(dc, s, -1, ctypes.byref(r), flags); g.GdiFlush()
    return np.frombuffer(ctypes.string_at(bits, w * h * 4), np.uint8).reshape(h, w, 4)[..., 1].astype(np.float32) / 255
def put(out, y, x, cov, col):
    h, w = cov.shape; c = cov[..., None]; out[y:y + h, x:x + w] = out[y:y + h, x:x + w] * (1 - c) + np.array(col) * c

G, T, TOP, w1, h1 = 16, 60, 140, 468, 528
def spot(h, w, c): yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); d = np.hypot((xx - w / 2) / w, (yy - h * .42) / h); return np.array(c) * np.clip(1.25 - d * 1.75, .25, 1)[..., None]
def fit(a, w, h):                                       # smaller, smooth: averages in premultiplied color
    def side(n, m): e = np.linspace(0, n, m + 1); return np.clip(np.minimum(np.arange(n) + 1, e[1:, None]) - np.maximum(np.arange(n), e[:-1, None]), 0, None) * m / n
    p = np.concatenate([a[..., :3] * a[..., 3:], a[..., 3:]], 2); return np.einsum('yi,xj,ijc->yxc', side(a.shape[0], h), side(a.shape[1], w), p, optimize=True)
def cell(out, y, x, w, h, name, cap, c, px, t):
    a = fit(load(os.path.join(RAW, f'sterling_{name}.png')), w, h); out[y:y + h, x:x + w] = a[..., :3] + spot(h, w, c) * (1 - a[..., 3:]); out[y + h:y + h + t, x:x + w] = (.12, .09, .11); put(out, y + h, x, text(cap, w, t, px), (.97, .93, .84))
H = 2 * (h1 + T) + G; big = int((H - 90) * 312 / 352); w = big + 4 * (w1 + G) + 2 * G; out = np.zeros((TOP + H + G, w, 3)) + (.055, .045, .06); put(out, 14, 0, text('CHIP STERLING, YOUR HOST', w, 112, 84), (.96, .78, .42))
cell(out, TOP, G, big, H - 90, 'idle_big', 'LIVE FROM THE BOOTH', (.36, .20, .30), 56, 90)
for k, (n, cap) in enumerate((('talk', 'PITCH'), ('love', 'CHARM'), ('mad', 'BITTER'), ('blink', 'BLINK'), ('sparks', 'SHORT CIRCUIT'), ('cheek', 'LOOSE PANEL'), ('reset', 'RESTARTING'), ('error', 'READS AN ERROR'))):
    cell(out, TOP + k // 4 * (h1 + T + G), big + 2 * G + k % 4 * (w1 + G), w1, h1, n, cap, (.16, .30, .36) if k < 4 else (.38, .20, .12), 38, T)
store(os.path.join(OBJ, 'sterling.png'), out); print('SHEET', out.shape)
