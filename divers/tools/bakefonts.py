# bakefonts.py - turns the pixel fonts in src/fonts into src/fonts.inc: every glyph as rows of ' ' (nothing),
# '#' (stroke) and 'o' (the inside of the letter, which these hollow fonts leave open).
#   blender -b -P tools/bakefonts.py
import struct, math, os
from functools import reduce
B = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/') + '/'
FONTS = [('DigitalDrip.ttf', 'DIGITAL DRIP'), ('PixelCards.ttf', 'PIXEL CARDS'), ('SmackyFormulaOut.ttf', 'SMACKY FORMULA'), ('SmackyFormulaSha.ttf', 'SMACKY SHADE'), ('BITWA2___.TTF', 'BITWEEN')]

# Closed areas that are holes in the letter and stay open: (column, row) of one pixel in them, from the top left of the picture
HOLES = {('DigitalDrip', c): (3, 3) for c in '09CGOU'}; HOLES['DigitalDrip', '6'] = (3, 4); HOLES['DigitalDrip', 'D'] = (4, 3); HOLES['DigitalDrip', 'Q'] = (4, 4)

def load(path):
    d = open(path, 'rb').read(); n = struct.unpack('>H', d[4:6])[0]; T = {}
    for i in range(n):
        t, c, o, l = struct.unpack('>4sIII', d[12 + i * 16:28 + i * 16]); T[t.decode()] = o
    u16 = lambda o: struct.unpack('>H', d[o:o + 2])[0]
    s16 = lambda o: struct.unpack('>h', d[o:o + 2])[0]
    upm = u16(T['head'] + 18); longl = s16(T['head'] + 50); ng = u16(T['maxp'] + 4); nh = u16(T['hhea'] + 34)
    loca = [struct.unpack('>I', d[T['loca'] + i * 4:T['loca'] + i * 4 + 4])[0] if longl else u16(T['loca'] + i * 2) * 2 for i in range(ng + 1)]
    adv = lambda g: u16(T['hmtx'] + min(g, nh - 1) * 4)
    cm = {}
    o = T['cmap']
    for i in range(u16(o + 2)):
        p, e, of = struct.unpack('>HHI', d[o + 4 + i * 8:o + 12 + i * 8]); s = o + of
        if (p, e) != (3, 1) or u16(s) != 4: continue
        sc = u16(s + 6) // 2
        for k in range(sc):
            end = u16(s + 14 + k * 2); st = u16(s + 16 + sc * 2 + k * 2); dl = u16(s + 16 + sc * 4 + k * 2); ra = s + 16 + sc * 6 + k * 2; ro = u16(ra)
            for c in range(st, min(end, 0xfffe) + 1):
                g = (c + dl) & 0xffff if ro == 0 else u16(ra + ro + (c - st) * 2)
                if ro and g: g = (g + dl) & 0xffff
                if g: cm[c] = g
    def contours(g, depth=0):
        a, b = loca[g], loca[g + 1]
        if a == b: return []
        p = T['glyf'] + a; nc = s16(p); p += 10
        if nc < 0:
            out = []
            while True:
                fl, gi = u16(p), u16(p + 2); p += 4
                if fl & 1: dx, dy = s16(p), s16(p + 2); p += 4
                else: dx, dy = struct.unpack('>bb', d[p:p + 2]); p += 2
                if fl & 8: p += 2
                elif fl & 0x40: p += 4
                elif fl & 0x80: p += 8
                out += [[(x + dx, y + dy) for x, y in c] for c in contours(gi, depth + 1)]
                if not fl & 0x20: return out
        ends = [u16(p + i * 2) for i in range(nc)]; p += nc * 2; p += 2 + u16(p); n = ends[-1] + 1; fl = []
        while len(fl) < n:
            f = d[p]; p += 1; fl.append(f)
            if f & 8: fl += [f] * d[p]; p += 1
        co = []
        for sh, same in ((2, 16), (4, 32)):
            v = 0; r = []
            for f in fl:
                if f & sh: v += d[p] if f & same else -d[p]; p += 1
                elif not f & same: v += s16(p); p += 2
                r.append(v)
            co.append(r)
        pts = list(zip(*co)); out = []; s = 0
        for e in ends: out.append(pts[s:e + 1]); s = e + 1
        return out
    return upm, cm, adv, contours

def inside(cs, x, y):     # nonzero winding
    w = 0
    for c in cs:
        for i in range(len(c)):
            (x0, y0), (x1, y1) = c[i - 1], c[i]
            if (y0 <= y) != (y1 <= y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0): w += 1 if y1 > y0 else -1
    return w != 0


def raster(path):     # every glyph as a set of pixels, x to the right and y up
    upm, cm, adv, con = load(path); u = 100 if upm == 1000 else 64; out = {}
    for c in range(32, 127):
        if c not in cm: continue
        cs = con(cm[c]); px = set()
        if cs:
            xs = [x for k in cs for x, y in k]; ys = [y for k in cs for x, y in k]
            for y in range(min(ys) // u, max(ys) // u + 1):
                for x in range(min(xs) // u, max(xs) // u + 1):
                    if inside(cs, (x + .5) * u, (y + .5) * u): px.add((x, y))
        out[c] = (px, round(adv(cm[c]) / u))
    return out

# What is open but cannot be reached from the outside is the inside of the letter. Only straight steps count: a slanted
# stroke whose pixels meet at the corners is a wall too. holes: which of those areas are really holes in the letter
def fill(px):
    if not px: return []
    x0, x1 = min(x for x, y in px) - 1, max(x for x, y in px) + 1; y0, y1 = min(y for x, y in px) - 1, max(y for x, y in px) + 1
    left = {(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)} - px; areas = []
    while left:
        st = [min(left)]; left.discard(st[0]); a = set(st)
        while st:
            x, y = st.pop()
            for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if q in left: left.discard(q); a.add(q); st.append(q)
        if (x0, y0) not in a: areas.append(a)
    return areas

if __name__ == '__main__':
    look = open(B + 'obj/fontascii.txt', 'w'); R = {f: raster(B + 'src/fonts/' + f) for f, n in FONTS}; inc = ''; table = ''
    for f, name in FONTS:
        G = R[f]; H = G[72][0]; top = max(y for x, y in H); cap = top - min(y for x, y in H) + 1; cid = f.split('.')[0].strip('_'); inc += 'static const BakedGlyph g_%s[] = {\n' % cid; n = 0
        for c, (px, ad) in sorted(G.items()):
            src = R['SmackyFormulaOut.ttf'][c][0] if 'Sha' in f else px; areas = fill(src); hole = HOLES.get((cid, chr(c))); o = set()
            if hole: hole = (min(x for x, y in px) + hole[0], max(y for x, y in px) - hole[1])
            for a in areas:
                if hole not in a: o |= a
            o -= px; al = px | o
            if not al: inc += '    { %d, 0, 0, 0, 0, %d, "" },\n' % (c, ad); n += 1; continue
            x0, x1 = min(x for x, y in al), max(x for x, y in al); y0, y1 = min(y for x, y in al), max(y for x, y in al)
            rows = [''.join('#' if (x, y) in px else 'o' if (x, y) in o else ' ' for x in range(x0, x1 + 1)) for y in range(y1, y0 - 1, -1)]
            inc += '    { %d, %d, %d, %d, %d, %d, "%s" },\n' % (c, x0, top - y1, x1 - x0 + 1, y1 - y0 + 1, ad, ''.join(rows)); n += 1
            look.write('%s %s adv %d areas %d\n' % (cid, chr(c), ad, len(areas)) + '\n'.join(rows).replace(' ', '.').replace('o', '-') + '\n\n')
        inc += '};\n'; av = sum(G[c][1] for c in range(65, 91)) / 26; table += '    { "%s", g_%s, %d, %d, %.2ff },\n' % (name, cid, n, cap, av)
    open(B + 'src/fonts.inc', 'w', newline='\n').write('// fonts.inc - made by tools/bakefonts.py from the files in src/fonts, do not edit. Rows from the top: # stroke, o inside.\n// char, where the picture starts right of the pen and below the top of the capitals, its size, how far the pen moves\n' + inc + '// name, glyphs, how many, rows of a capital, how wide a capital is on average\nstatic const BakedFont g_baked[] = {\n' + table + '};\n'); look.close(); print(table)
