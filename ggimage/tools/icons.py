# Draws the icon candidates pixel by pixel, 16x16 and 32x32 separately, and two sheets to choose from.
# build.bat runs it when obj\autotest contains the word icons.
import os
import struct
import zlib

P = {
    ".": None, "k": 0x15151F, "w": 0xFFFFFF, "l": 0xD4D8E0, "g": 0x9298A8, "d": 0x525868,
    "y": 0xFFD23C, "Y": 0xFFF2A8, "o": 0xE8862A, "b": 0x96561F, "n": 0x5C3214,
    "s": 0x6CC4F4, "S": 0xBCE8FC, "u": 0x2E6CD8, "U": 0x1A3478, "e": 0x58C04C, "E": 0x267A3C,
    "r": 0xE03C34, "R": 0x8C1C28, "p": 0xF6A0A0, "c": 0xFFF8E4, "v": 0x7A48B8, "t": 0x2AA6A0,
}


class Icon:
    def __init__(self, size):
        self.s = size
        self.px = [[None] * size for _ in range(size)]

    def dot(self, x, y, c):
        if 0 <= x < self.s and 0 <= y < self.s:
            self.px[y][x] = P[c]

    def rect(self, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.dot(x, y, c)

    def frame(self, x0, y0, x1, y1, c):
        self.rect(x0, y0, x1, y0, c)
        self.rect(x0, y1, x1, y1, c)
        self.rect(x0, y0, x0, y1, c)
        self.rect(x1, y0, x1, y1, c)

    def rows(self, x, y, text):
        for j, line in enumerate(text.split()):
            for i, c in enumerate(line):
                if c != ".":
                    self.dot(x + i, y + j, c)

    # cx, cy in pixels, .5 = the middle of one. only: a test for each pixel
    def disc(self, cx, cy, r, c, only=None):
        for y in range(self.s):
            for x in range(self.s):
                if (x + .5 - cx) ** 2 + (y + .5 - cy) ** 2 <= r * r and (not only or only(x, y)):
                    self.dot(x, y, c)

    def poly(self, points, c):
        for y in range(self.s):
            for x in range(self.s):
                px, py, inside = x + .5, y + .5, False
                for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
                    if (ay > py) != (by > py) and px < (bx - ax) * (py - ay) / (by - ay) + ax:
                        inside = not inside
                if inside:
                    self.dot(x, y, c)

    # a line around everything drawn so far
    def outline(self, c="k"):
        old = [r[:] for r in self.px]
        for y in range(self.s):
            for x in range(self.s):
                near = any(0 <= x + a < self.s and 0 <= y + b < self.s and old[y + b][x + a] is not None for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                if old[y][x] is None and near:
                    self.dot(x, y, c)


SCENE_12x8 = """
ssssssssssss
ssssssssyyss
sssswsssyyss
ssswwgssssss
ssgwggdssges
sggggdddgdee
eeeeeeeeeEEE
eeeeeeEEEEEE"""

SCENE_22x16 = """
SSSSSSSSSSSSSSSSSSSSSS
SSSSSSSSSSSSSSSSSSSSSS
SSSwwwSSSSSSSSSyyySSSS
ssswwwwwssssssyyYYysss
sssssssssssssyyYYYyyss
sssssssswssssyyYYYyyss
ssssssswwgsssyyyYYyyss
sssssswwwggsssyyyyysss
sssssgwwgwggsssyyyssss
ssssggwggggddssssswsss
sssggggggggdddssswggss
ssggggggggdddddswgggds
eegggggggdddddeegggddd
eeeeeeeeeeeeeeeeeeeEEE
eeeeeeeeeeeeeEEEEEEEEE
eeeeeEEEEEEEEEEEEEEEEE"""


def painting(s):
    i = Icon(s)
    if s == 16:
        i.rect(0, 1, 15, 14, "k")
        i.rect(1, 2, 14, 13, "y")
        i.rect(2, 13, 14, 13, "o")
        i.rect(14, 3, 14, 13, "o")
        i.rect(1, 2, 13, 2, "Y")
        i.rect(2, 3, 13, 12, "k")
        i.rows(2, 4, SCENE_12x8)
    else:
        i.rect(0, 3, 31, 28, "k")
        i.rect(1, 4, 30, 27, "y")
        i.rect(1, 4, 30, 4, "Y")
        i.rect(1, 4, 1, 27, "Y")
        i.rect(2, 27, 30, 27, "b")
        i.rect(30, 5, 30, 27, "b")
        i.rect(3, 6, 28, 25, "o")
        i.rect(3, 6, 28, 6, "b")
        i.rect(3, 6, 3, 25, "b")
        for x, y in ((2, 5), (28, 5), (2, 25), (28, 25)):   # ornaments in the corners
            i.rect(x, y, x + 1, y + 1, "o")
            i.dot(x, y, "Y")
        i.rect(4, 7, 27, 24, "k")
        i.rows(5, 8, SCENE_22x16)
    return i


def polaroid(s):
    i = Icon(s)
    if s == 16:
        i.rect(1, 0, 13, 15, "k")
        i.rect(2, 1, 12, 14, "w")
        i.rect(12, 2, 12, 14, "l")
        i.rect(3, 14, 12, 14, "l")
        i.rows(3, 2, """
sssssssss
sksssssks
skkssskks
skkkkkkks
skykkkyks
skkkpkkks
sskkkkkss
skkkkkkks
skkkkkkks""")
    else:
        i.rect(3, 0, 28, 31, "k")
        i.rect(4, 1, 27, 30, "w")
        i.rect(27, 2, 27, 30, "l")
        i.rect(5, 30, 27, 30, "l")
        i.rect(6, 3, 25, 22, "s")
        i.rect(6, 3, 25, 9, "S")
        i.rect(6, 3, 25, 3, "g")
        i.rect(6, 3, 6, 22, "g")
        # the cat
        i.poly([(9, 5), (15, 10), (9, 13)], "k")
        i.poly([(23, 5), (17, 10), (23, 13)], "k")
        i.rect(10, 9, 21, 17, "k")
        i.rect(9, 10, 22, 16, "k")
        i.rect(12, 18, 19, 18, "k")
        i.rect(10, 19, 21, 22, "k")
        i.rect(9, 20, 22, 22, "k")
        i.dot(10, 8, "p")
        i.dot(21, 8, "p")
        for x in (11, 18):
            i.rect(x, 11, x + 2, 13, "y")
            i.rect(x + 1, 11, x + 1, 13, "k")
        i.rect(15, 14, 16, 14, "p")
        i.rows(14, 15, "d..d\n.dd.")
        i.rect(7, 14, 8, 14, "d")
        i.rect(23, 14, 24, 14, "d")
        i.rect(14, 19, 17, 19, "r")
        i.rect(15, 20, 16, 20, "y")
    return i


def stack(s):
    i = Icon(s)
    if s == 16:
        for x, y, a in ((5, 0, "r"), (3, 2, "y")):
            i.rect(x, y, x + 10, y + 9, "k")
            i.rect(x + 1, y + 1, x + 9, y + 8, a)
        i.rect(0, 5, 11, 15, "k")
        i.rect(1, 6, 10, 14, "w")
        i.rows(2, 7, """
ssssyyss
sswsyyss
swwgssss
gwgggsgs
ggggdgdd
eeeeeeEE
eeeEEEEE""")
    else:
        for x, y, a, b in ((10, 1, "r", "R"), (6, 5, "y", "o")):
            i.rect(x, y, x + 21, y + 17, "k")
            i.rect(x + 1, y + 1, x + 20, y + 16, "w")
            i.rect(x + 3, y + 3, x + 18, y + 14, a)
            i.rect(x + 16, y + 3, x + 18, y + 14, b)
        i.rect(1, 10, 24, 30, "k")
        i.rect(2, 11, 23, 29, "w")
        i.rect(23, 12, 23, 29, "l")
        i.rect(3, 29, 23, 29, "l")
        i.rows(4, 13, "\n".join(line[1:19] for line in SCENE_22x16.split()[1:]))
    return i


def eye(s):
    i = Icon(s)
    if s == 16:
        i.rows(0, 1, """
..k..k....k..k..
...k..k..k..k...
....kkkkkkkk....
..kkwwwwwwwwkk..
.kwwwwuuuuwwwwk.
kwwwwuskksuwwwwk
kwwwuskwkksuwwwk
kwwwuskkkksuwwwk
klwwwuskksuwwwlk
.klwwwuuuuwwwlk.
..kkllllllllkk..
....kkkkkkkk....""")
    else:
        def lens(x, y):
            return (x + .5 - 16) ** 2 + (y + .5 - 25.5) ** 2 <= 17.5 ** 2 and (x + .5 - 16) ** 2 + (y + .5 - 7.5) ** 2 <= 17.5 ** 2
        for x0, y0, x1, y1 in ((16, 7, 16, 3), (10, 9, 8, 5), (21, 9, 23, 5), (5, 12, 2, 8), (26, 12, 29, 8)):
            for n in range(9):
                x, y = round(x0 + (x1 - x0) * n / 8), round(y0 + (y1 - y0) * n / 8)
                i.dot(x, y, "k")
                i.dot(x - (x0 == 16), y, "k")
        i.disc(16, 16.5, 30, "w", lens)
        i.disc(16, 7.5, 30, "l", lambda x, y: lens(x, y) and (x + .5 - 16) ** 2 + (y + .5 - 7.5) ** 2 > 15.6 ** 2)
        i.disc(16, 16.5, 7.1, "U")
        i.disc(16, 16.5, 6.1, "u")
        i.disc(16, 17.5, 4.6, "s")
        i.disc(16, 16.5, 3.2, "k")
        i.rect(17, 12, 19, 14, "w")
        i.dot(13, 19, "S")
        i.outline()
    return i


BLOCKS = ["ryeu", "yesv", "esur", "uvry"]


def magnifier(s):
    i = Icon(s)
    if s == 16:
        for n in range(5):
            i.rect(10 + n, 10 + n, 11 + n, 11 + n, "k")
        for n in range(4):
            i.dot(11 + n, 11 + n, "o")
        i.disc(6, 6, 6.2, "k")
        i.disc(6, 6, 5.1, "l")
        for y in range(12):
            for x in range(12):
                if (x - 5.5) ** 2 + (y - 5.5) ** 2 <= 4.3 ** 2:
                    i.dot(x, y, BLOCKS[min(3, max(0, (y - 2) // 2))][min(3, max(0, (x - 2) // 2))])
        i.rows(3, 2, "ww\nw.")
    else:
        for n in range(11):
            i.disc(20 + n, 20 + n, 2.9, "k")
        for n in range(10):
            i.disc(20.5 + n, 20.5 + n, 1.6, "b")
        for n in range(9):
            i.dot(21 + n, 20 + n, "o")
        i.disc(12.5, 12.5, 12.3, "k")
        i.disc(12.5, 12.5, 11.2, "g")
        i.disc(12.5, 12.5, 11.2, "w", lambda x, y: x + y < 22)
        i.disc(12.5, 12.5, 9.3, "k")
        for y in range(25):
            for x in range(25):
                if (x - 12) ** 2 + (y - 12) ** 2 <= 8.3 ** 2:
                    i.dot(x, y, BLOCKS[min(3, max(0, (y - 4) // 4))][min(3, max(0, (x - 4) // 4))])
        i.rows(6, 6, "..www\n.ww..\nww...\nw....\nw....")
    return i


def mouse(s):
    i = Icon(s)
    if s == 16:
        i.rows(3, 0, """
.....dd...
....d.....
.....d....
.kkkkkkkk.
kssukkYYok
ksuuggYook
kuuuggoook
kuuukkoook
kUUUkkbbbk
kkkkkkkkkk
kwwwllllgk
kwllllllgk
kwllllllgk
kwlllllggk
.kgggggggk
..kkkkkk..""".replace(".kgggggggk", ".kggggggk."))
    else:
        i.rows(14, 0, "...dd\n.dd..\nd....\nd....\n.d...\n..d..\n..d..")
        body = [(7, 13), (9, 9), (13, 7), (19, 7), (23, 9), (25, 13), (25, 26), (24, 29), (21, 31), (11, 31), (8, 29), (7, 26)]
        i.poly(body, "l")
        i.rect(7, 13, 8, 24, "w")
        i.rect(23, 14, 24, 25, "g")
        i.poly([(9, 29), (24, 26), (24, 29), (21, 31), (11, 31)], "g")
        i.poly([(7, 13), (9, 9), (13, 7), (15, 7), (15, 17), (7, 17)], "u")
        i.poly([(17, 7), (19, 7), (23, 9), (25, 13), (25, 17), (17, 17)], "o")
        i.rect(7, 16, 14, 16, "U")
        i.rect(17, 16, 24, 16, "b")
        i.rect(7, 17, 24, 17, "k")
        i.rect(15, 7, 16, 17, "k")
        i.rect(15, 10, 16, 14, "w")
        i.rect(16, 11, 16, 14, "g")
        i.rows(10, 11, "w..\nww.\nwww\nww.\nw..")     # to the next one, to the last one
        i.rows(20, 11, "..w\n.ww\nwww\n.ww\n..w")
        i.outline()
    return i


def folder(s):
    i = Icon(s)
    if s == 16:
        i.rect(0, 3, 4, 4, "o")
        i.rect(0, 4, 13, 13, "o")
        i.rect(2, 1, 12, 9, "w")
        i.rows(3, 2, """
sssssyyss
ssswsyyss
sswwgssss
sggggdsge
ggggddgde""")
        i.rect(0, 7, 13, 13, "y")
        i.rect(0, 7, 13, 7, "Y")
        i.rect(0, 13, 13, 13, "o")
        i.px = [[None] + r[:15] for r in i.px]
        i.outline()
    else:
        i.rect(2, 7, 11, 9, "o")
        i.rect(1, 9, 28, 27, "o")
        i.rect(6, 2, 27, 17, "w")
        i.rows(7, 3, "\n".join(line[1:21] for line in SCENE_22x16.split()[1:14]))
        i.rect(6, 2, 6, 12, "l")
        i.rect(1, 14, 30, 28, "y")
        i.rect(1, 14, 30, 14, "Y")
        i.rect(1, 14, 1, 28, "Y")
        i.rect(2, 28, 30, 28, "o")
        i.rect(30, 15, 30, 28, "o")
        i.rect(2, 26, 29, 27, "y")
        i.outline()
    return i


# left half smooth, right half in big pixels: what the middle button switches
def half(s):
    i = Icon(s)
    c, r, b = s / 2, s / 2 - 1, 2 if s == 16 else 3

    def shade(x, y):
        d = ((x - c * .7) ** 2 + (y - c * .65) ** 2) ** .5 / s
        return "Y" if d < .13 else "y" if d < .3 else "o" if d < .5 else "r"
    for y in range(s):
        for x in range(s):
            if x < s // 2:
                qx, qy, limit = x + .5, y + .5, r
            else:
                qx, qy, limit = c + ((x - s // 2) // b + .5) * b, c + ((y - s // 2) // b + .5) * b, r
            if (qx - c) ** 2 + (qy - c) ** 2 <= limit * limit and max(x, y) < s - 1 and min(x, y) > 0:
                i.dot(x, y, shade(qx, qy))
    i.outline()
    return i


def slide(s):
    i = Icon(s)
    if s == 16:
        i.rect(1, 0, 14, 15, "k")
        i.rect(0, 1, 15, 14, "k")
        i.rect(1, 1, 14, 14, "c")
        i.rect(1, 14, 14, 14, "l")
        i.rect(14, 2, 14, 14, "l")
        i.rect(2, 4, 13, 11, "k")
        i.rows(3, 5, """
UUUUUUUUUU
vvvvvvvvvv
pppppyyppp
ooooyYYyoo
uuuuuyyuuu
UUUUUUUUUU""")
        i.rect(2, 2, 7, 2, "g")
        i.dot(12, 2, "r")
        i.rect(8, 13, 12, 13, "g")
    else:
        i.rect(1, 0, 30, 31, "k")
        i.rect(0, 1, 31, 30, "k")
        i.rect(1, 1, 30, 30, "c")
        i.rect(1, 30, 30, 30, "l")
        i.rect(30, 2, 30, 30, "l")
        i.rect(2, 7, 29, 24, "g")
        i.rect(3, 8, 28, 23, "k")
        for y, c in zip(range(9, 23), "UUvvvppooouUUU"):
            i.rect(4, y, 27, y, c)
        i.disc(19, 18.5, 4.6, "y", lambda x, y: y < 19)
        i.disc(19, 18.5, 3, "Y", lambda x, y: y < 19)
        for y, w in ((19, 4), (20, 2), (21, 3), (22, 1)):
            i.rect(19 - w, y, 18 + w, y, "o" if y % 2 else "y")
        i.rows(7, 12, "k...k\n.k.k.\n..k..")        # birds
        i.rows(12, 10, "k.k\n.k.")
        i.rect(4, 3, 15, 3, "g")
        i.rect(4, 5, 11, 5, "g")
        i.disc(26, 4, 1.6, "r")
        i.rect(17, 27, 27, 27, "g")
    return i


def letters(s):
    i = Icon(s)
    if s == 16:
        i.rect(1, 0, 14, 15, "U")
        i.rect(0, 1, 15, 14, "U")
        i.rect(1, 1, 14, 14, "u")
        i.rect(1, 1, 14, 1, "s")
        i.rect(1, 13, 14, 14, "E")
        i.rect(1, 12, 14, 13, "e")
        g = ".www.\nw...w\nw....\nw.www\nw...w\nw...w\n.wwww"
        for dx, dy, c in ((1, 1, "U"), (0, 0, "w")):
            i.rows(2 + dx, 3 + dy, g.replace("w", c))
            i.rows(8 + dx, 3 + dy, g.replace("w", c))
        i.rect(1, 12, 14, 12, "e")
    else:
        i.rect(2, 0, 29, 31, "U")
        i.rect(0, 2, 31, 29, "U")
        i.rect(1, 1, 30, 30, "U")
        i.rect(2, 2, 29, 29, "u")
        i.rect(2, 2, 29, 2, "s")
        i.disc(26, 6, 2.6, "y")
        i.poly([(2, 27), (9, 22), (16, 26), (24, 21), (30, 25), (30, 30), (2, 30)], "e")
        i.poly([(2, 30), (2, 29), (14, 27), (30, 28), (30, 30)], "E")
        g = """
..wwwwwww..
.wwwwwwwww.
www.....www
www........
www........
www..wwwwww
www..wwwwww
www.....www
www.....www
.wwwwwwwwww
..wwwwwwwww"""
        for dx, dy, c in ((1, 1, "U"), (0, 0, "w")):
            i.rows(4 + dx, 11 + dy, g.replace("w", c))
            i.rows(17 + dx, 11 + dy, g.replace("w", c))
    return i


ALL = [painting, polaroid, stack, eye, magnifier, mouse, folder, half, slide, letters]

GLYPH = {
    "0": "xxx x.x x.x x.x xxx", "1": ".x. xx. .x. .x. xxx", "2": "xxx ..x xxx x.. xxx", "3": "xxx ..x .xx ..x xxx", "4": "x.x x.x xxx ..x ..x",
    "5": "xxx x.. xxx ..x xxx", "6": "xxx x.. xxx x.x xxx", "7": "xxx ..x ..x .x. .x.", "8": "xxx x.x xxx x.x xxx", "9": "xxx x.x xxx ..x xxx",
}


def save(path, rows):
    h, w = len(rows), len(rows[0])
    raw = b"".join(b"\0" + b"".join(b"\0\0\0\0" if p is None else struct.pack(">I", p << 8 | 255) for p in r) for r in rows)

    def chunk(kind, d):
        return struct.pack(">I", len(d)) + kind + d + struct.pack(">I", zlib.crc32(kind + d))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def sheet(icons, s, big):
    cell_w, cell_h = s * big + 24, s * big + s + 56
    W, H = cell_w * 5 + 24, cell_h * 2 + 24
    page = [[0xECEEF2] * W for _ in range(H)]

    def fill(x0, y0, w, h, c):
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                page[y][x] = c

    def blit(icon, x0, y0, z):
        for y in range(s * z):
            for x in range(s * z):
                p = icon.px[y // z][x // z]
                if p is not None:
                    page[y0 + y][x0 + x] = p
    for n, icon in enumerate(icons):
        x, y = 24 + n % 5 * cell_w, 24 + n // 5 * cell_h
        k = x
        for d in str(n + 1):
            for j, line in enumerate(GLYPH[d].split()):
                for q, c in enumerate(line):
                    if c == "x":
                        fill(k + q * 3, y + j * 3, 3, 3, 0x15151F)
            k += 12
        blit(icon, x, y + 24, big)
        # true size: on a white, a gray and a dark title bar
        for m, back in enumerate((0xFFFFFF, 0xB9C4D6, 0x202020)):
            fill(x + m * (s + 8), y + 24 + s * big + 4, s + 8, s + 8, back)
            blit(icon, x + m * (s + 8) + 4, y + 24 + s * big + 8, 1)
    return page


os.makedirs("icons", exist_ok=True)
for size, big in ((16, 10), (32, 6)):
    icons = [make(size) for make in ALL]
    for n, icon in enumerate(icons):
        save(f"icons/{size}_{n + 1:02}.png", icon.px)
    save(f"icons/sheet_{size}.png", sheet(icons, size, big))


# goochie picked number 2, the cat, for both. The other sizes only ever use whole multiples or an empty border
def stretched(px, z, size):
    n, o = len(px), (size - len(px) * z) // 2
    return [[px[(y - o) // z][(x - o) // z] if o <= x < o + n * z and o <= y < o + n * z else None for x in range(size)] for y in range(size)]


def entry(rows):
    n = len(rows)
    d = struct.pack("<IiiHHIIiiII", 40, n, n * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    d += b"".join(b"\0\0\0\0" if p is None else struct.pack("<I", 0xFF000000 | p) for r in reversed(rows) for p in r)
    for r in reversed(rows):
        bits = 0
        for p in r:
            bits = bits << 1 | (p is None)
        wide = (n + 31) // 32 * 32
        d += (bits << (wide - n)).to_bytes(wide // 8, "big")
    return d


small, large = polaroid(16).px, polaroid(32).px
parts = [(n, entry(stretched(px, z, n))) for px, z, n in ((small, 1, 16), (small, 1, 20), (small, 1, 24), (large, 1, 32), (large, 1, 40), (small, 3, 48), (large, 2, 64), (large, 4, 128), (large, 8, 256))]
with open("src/ggimage.ico", "wb") as f:
    f.write(struct.pack("<HHH", 0, 1, len(parts)))
    at = 6 + 16 * len(parts)
    for n, d in parts:
        f.write(struct.pack("<BBBBHHII", n & 255, n & 255, 0, 0, 1, 32, len(d), at))
        at += len(d)
    for n, d in parts:
        f.write(d)
with open("src/linux/icon.inc", "w", newline="\n") as f:
    f.write("// The icon for the window on Linux, 16x16 and 32x32, 0xAARRGGBB. Written by tools/icons.py\n")
    for name, px in (("kIcon16", small), ("kIcon32", large)):
        f.write(f"static const uint32_t {name}[] = {{\n" + "".join(",".join("0" if p is None else hex(0xFF000000 | p) for p in r) + ",\n" for r in px) + "};\n")
print("icons drawn")
