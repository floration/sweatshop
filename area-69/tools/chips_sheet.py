# The eight ideas for Chip Sterling side by side with their numbers -> obj/chips.png, and all of them glitching -> obj/chips_broken.png
#   blender -b -P tools/chips_sheet.py      (after tools/chips.py and tools/chips.py -- broken)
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

WHO_ = (('dummy', 'THE SHOWMAN', (.36, .20, .30)), ('fox', 'THE SILVER FOX', (.20, .32, .36)), ('zoltar', 'THE FORTUNE TELLER', (.40, .27, .12)), ('tin', 'THE TIN TOY', (.16, .34, .30)),
        ('half', 'HALF FACE', (.18, .26, .36)), ('nut', 'THE NUTCRACKER', (.22, .34, .20)), ('toupee', 'THE TOUPEE', (.30, .20, .38)), ('signal', 'THE SIGNAL', (.14, .33, .36)))
W_, H_, G, T, TOP = 624, 704, 20, 96, 130
def sheet(title, end, name):
    w = 4 * (W_ + G) + G; h = TOP + 2 * (H_ + T + G); out = np.zeros((h, w, 3)) + (.055, .045, .06); put(out, 14, 0, text(title, w, 104, 74), (.96, .78, .42))
    yy, xx = np.mgrid[0:H_, 0:W_].astype(np.float32); d = np.hypot((xx - W_ / 2) / W_, (yy - H_ * .42) / H_); spot = np.clip(1.25 - d * 1.75, .25, 1)[..., None]
    for k, (i, n, c) in enumerate(WHO_):
        y = TOP + k // 4 * (H_ + T + G); x = G + k % 4 * (W_ + G); a = load(os.path.join(RAW, f'chips_{i}{end}.png')); out[y:y + H_, x:x + W_] = a[..., :3] * a[..., 3:] + np.array(c) * spot * (1 - a[..., 3:])
        out[y + H_:y + H_ + T, x:x + W_] = (.12, .09, .11); put(out, y + H_ + 6, x, text(f'{k + 1}  {n}', W_, T - 12, 47), (.97, .93, .84))
    store(os.path.join(OBJ, name), out); print('SHEET', name, w, h)
sheet('WHICH ONE IS CHIP STERLING?', '', 'chips.png'); sheet('AND WHEN HE BUGS OUT', '_broken', 'chips_broken.png')
