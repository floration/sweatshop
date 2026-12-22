// The font maker: one hand-made alphabet of pen paths, two pens (pixels for the 2D machines, outlines for the rest),
// a TrueType writer, and a BMFont style glyph sheet in the console's colours.
#pragma once
#include "common.h"
#include "fonts_data.h"
#include "tiles.h"

// A point is <x><y>: x 0-8 across the letter; y 0-8 baseline to cap height, a-i baseline to x-height, y z below the baseline.
// ~ marks a corner the font may round off. '/' starts a new stroke. The number is the width against a normal letter.
struct Path { char ch; float w; const char* p; };
static const Path PATHS[] = {
{'A',1,"00 08~ 88~ 80 / 04 84"},{'B',1,"00 08 78~ 74~ 04 / 44 84~ 80~ 00"},{'C',1,"86 88~ 08~ 00~ 80~ 82"},{'D',1,"00 08 88~ 80~ 00"},
{'E',.9f,"88 08 00 80 / 04 64"},{'F',.9f,"88 08 00 / 04 64"},{'G',1,"87 88~ 08~ 00~ 80~ 84 54"},{'H',1,"00 08 / 80 88 / 04 84"},
{'I',0,"40 48"},{'J',.85f,"88 80~ 00~ 02"},{'K',1,"00 08 / 88 04 80"},{'L',.85f,"08 00 80"},{'M',1.3f,"00 08 43 88 80"},{'N',1.05f,"00 08 80 88"},
{'O',1.05f,"40 00~ 08~ 88~ 80~ 40"},{'P',1,"00 08 88~ 83~ 03"},{'Q',1.05f,"40 00~ 08~ 88~ 80~ 40 / 53 80"},{'R',1,"00 08 88~ 84~ 04 / 44 80"},
{'S',1,"87 88~ 08~ 04~ 84~ 80~ 00~ 01"},{'T',1,"40 48 / 08 88"},{'U',1,"08 00~ 80~ 88"},{'V',1,"08 40 88"},{'W',1.35f,"08 20 46 60 88"},
{'X',1,"00 88 / 08 80"},{'Y',1,"08 44 88 / 44 40"},{'Z',1,"08 88 00 80"},
{'a',.9f,"0i 8i~ 8a / 8e 0e~ 0a~ 8a"},{'b',.9f,"08 00 / 0i 8i~ 8a~ 0a"},{'c',.85f,"8g 8i~ 0i~ 0a~ 8a~ 8c"},{'d',.9f,"88 80 / 8i 0i~ 0a~ 8a"},
{'e',.9f,"0e 8e 8i~ 0i~ 0a~ 8a"},{'f',.6f,"88 28~ 20 / 0i 6i"},{'g',.9f,"8a 0a~ 0i~ 8i 8z~ 0z"},{'h',.9f,"08 00 / 0i 8i~ 80"},
{'i',0,"4a 4i / 48 48"},{'j',.5f,"8i 8z~ 0z / 88 88"},{'k',.85f,"08 00 / 8i 0d 8a"},{'l',0,"48 40"},{'m',1.4f,"0a 0i 8i~ 8a / 4i 4a"},
{'n',.9f,"0a 0i 8i~ 8a"},{'o',.9f,"4a 0a~ 0i~ 8i~ 8a~ 4a"},{'p',.9f,"0z 0i 8i~ 8a~ 0a"},{'q',.9f,"8z 8i 0i~ 0a~ 8a"},{'r',.7f,"0a 0i 8i~ 8g"},
{'s',.85f,"8i 0i~ 0e~ 8e~ 8a~ 0a"},{'t',.6f,"28 20~ 80 / 0i 7i"},{'u',.9f,"0i 0a~ 8a / 8i 8a"},{'v',.9f,"0i 4a 8i"},{'w',1.3f,"0i 2a 4g 6a 8i"},
{'x',.9f,"0a 8i / 0i 8a"},{'y',.9f,"0i 0a~ 8a / 8i 8z~ 0z"},{'z',.9f,"0i 8i 0a 8a"},
{'0',1,"40 00~ 08~ 88~ 80~ 40"},{'1',.7f,"16 48 40 / 00 80"},{'2',1,"07 08~ 88~ 85~ 00 80"},{'3',1,"07 08~ 88~ 84~ 34 / 44 84~ 80~ 00~ 01"},
{'4',1,"60 68 03 83"},{'5',1,"88 08 05 85~ 80~ 00~ 01"},{'6',1,"87 88~ 08~ 00~ 80~ 85~ 05"},{'7',1,"08 88 30"},
{'8',1,"44 04~ 08~ 88~ 84~ 44 / 44 04~ 00~ 80~ 84~ 44"},{'9',1,"01 00~ 80~ 88~ 08~ 03~ 83"},
{'.',0,"40 40"},{',',0,"41 4y"},{'!',0,"48 43 / 40 40"},{'?',.9f,"07 08~ 88~ 84~ 44 43 / 40 40"},{':',0,"4b 4b / 4h 4h"},{';',0,"4b 4y / 4h 4h"},
{'\'',0,"48 46"},{'"',.45f,"08 06 / 88 86"},{'(',.35f,"88 06 02 80"},{')',.35f,"08 86 82 00"},{'[',.35f,"88 08 00 80"},{']',.35f,"08 88 80 00"},
{'{',.5f,"88 48~ 44~ 04 / 04 44~ 40~ 80"},{'}',.5f,"08 48~ 44~ 84 / 84 44~ 40~ 00"},{'<',.8f,"87 04 81"},{'>',.8f,"07 84 01"},
{'/',.8f,"00 88"},{'\\',.8f,"08 80"},{'|',0,"48 40"},{'-',.6f,"04 84"},{'_',1,"00 80"},{'+',.9f,"04 84 / 41 47"},{'=',.9f,"02 82 / 06 86"},
{'*',.9f,"13 77 / 17 73 / 05 85"},{'#',1.2f,"20 28 / 60 68 / 02 82 / 06 86"},{'%',1.2f,"00 88 / 08 08 / 80 80"},{'&',1.1f,"80 07 08~ 58~ 56 04~ 00~ 60 84"},
{'@',1.3f,"80 00~ 08~ 88~ 82 42~ 46~ 86"},{'$',1,"87 07~ 04~ 84~ 81~ 01 / 48 40"},{'^',.8f,"05 48 85"},{'~',1,"03 05~ 45~ 43~ 83~ 85"},{'`',.35f,"08 86"} };

struct Pt { float x, y; bool soft; };
typedef vector<vector<Pt>> Strokes;
struct FontSpec {
    string name; KV k; string alt, fx; int con, idx; bool pixel; float w, h, x, d, s, t, r, wx, wy, sl, sf, amt; C3 c1, c2, co; u32 raw1, raw2, rawo;
    std::map<int, string> gl;                    // letters redrawn by hand: pixel fonts "w base adv left hex hex..", outline fonts "width|pen path"
    bool has(char c) const { return alt.find(c) != string::npos; }
};
static std::map<int, string> G_GLYPH[NCON][16];
static FontSpec parseFont(const string& rec, int c, int i) {
    FontSpec f; auto p = split(rec, '|'); f.name = p[0]; f.k = KV(p[1]); f.con = c; f.idx = i; f.pixel = is2D(c);
    f.alt = f.k.s("alt"); f.fx = f.k.s("fx"); f.w = f.k.f("w", .8f); f.h = f.k.f("h", 7); f.x = f.k.f("x", .74f); f.d = f.k.f("d", 2); f.s = f.k.f("s", 1); f.t = f.k.f("t", 1);
    f.r = f.k.f("r", 0); f.wx = f.k.f("wx", 50); f.wy = f.k.f("wy", 45); f.sl = f.k.f("sl", 0); f.sf = f.k.f("sf", 0); f.amt = f.k.f("k", 1);
    f.raw1 = f.k.hex("c1", 0xffffff); f.raw2 = f.k.hex("c2", 0xffffff); f.rawo = f.k.hex("co", 0); f.c1 = hexc(f.raw1); f.c2 = hexc(f.raw2); f.co = hexc(f.rawo);
    return f;
}
static FontSpec getFont(int c, int i) { FontSpec f = parseFont(FONTS[c][i], c, i); f.gl = G_GLYPH[c][i]; return f; }
static const char* glyphPath(const FontSpec& f, char& ch, float& w) {
    if (f.has('u') && ch >= 'a' && ch <= 'z') ch -= 32;
    if (!f.pixel) { auto o = f.gl.find(ch); if (o != f.gl.end()) { w = (float)atof(o->second.c_str()); return o->second.c_str() + o->second.find('|') + 1; } }
    const char* p = 0; for (auto& q : PATHS) if (q.ch == ch) { p = q.p; w = q.w; }
    if (!p) return 0;
    if (ch == 'A' && f.has('p')) p = "00 48 80 / 13 73";
    if (ch == 'M' && f.has('f')) { p = "00 08~ 88~ 80 / 48 42"; }
    if (ch == 'W' && f.has('f')) { p = "08 00~ 80~ 88 / 40 46"; }
    if (ch == 'a' && f.has('s')) p = "8i 8a / 8i 0i~ 0a~ 8a";
    if (ch == '0' && f.has('z')) p = "40 00~ 08~ 88~ 80~ 40 / 22 66";
    if (ch == 'I' && f.has('i')) { p = "40 48 / 08 88 / 00 80"; w = .55f; }
    if (ch == '6') p = "87 88~ 08~ 00~ 80~ 84~ 04";
    if (f.pixel) {                                                       // small sizes need wider openings to stay readable
        if (ch == 'C') p = "87 88~ 08~ 00~ 80~ 81"; if (ch == 'G') p = "88 08~ 00~ 80~ 84 54";
        if (ch == 'S') p = "88 08~ 04~ 84~ 80~ 00"; if (ch == 'c') p = "8i 0i~ 0a~ 8a"; if (ch == '3') p = "08 88~ 84~ 34 / 44 84~ 80~ 00"; if (ch == '2') p = "08 88~ 84~ 04~ 00 80";
        if (ch == '!') p = "48 44 / 40 40"; if (ch == '?') p = "08 88~ 84~ 44 / 40 40"; if (ch == ':') p = "4a 4a / 4i 4i"; if (ch == ';') p = "4a 4y / 4i 4i"; if (ch == '=') p = "01 81 / 05 85";
        if (ch == '6') p = "88 08~ 00~ 80~ 84~ 04"; if (ch == '9') p = "00 80~ 88~ 08~ 04~ 84"; if (ch == '5') p = "88 08 04 84~ 80~ 00";
    }
    if (!f.pixel && ch == 'm') p = "0a 0i 4i~ 4a / 4i 8i~ 8a";
    if (f.pixel && w > 1.05f && f.k.i("mono", 0)) w = 1;
    return p;
}
static Strokes parsePath(const char* p, const std::function<Pt(char, char)>& map) {
    Strokes s(1); for (auto& t : words(p)) { if (t == "/") { s.emplace_back(); continue; } Pt q = map(t[0], t[1]); q.soft = t.size() > 2 && t[2] == '~'; s.back().push_back(q); } return s;
}

// ---------------------------------------------------------------- pixel glyphs
struct Bits { int w = 0, h = 0, base = 0, adv = 0, left = 0; vector<u8> b; u8 get(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h ? b[y * w + x] : 0; } };   // y down, base = rows above the baseline
static const int PAD = 3;
static string bitsText(const Bits& g) { char b[64]; snprintf(b, 64, "%d %d %d %d", g.w, g.base, g.adv, g.left); string s = b; for (int y = 0; y < g.h; y++) { u32 r = 0; for (int x = 0; x < g.w; x++) if (g.get(x, y)) r |= 1u << x; snprintf(b, 64, " %x", r); s += b; } return s; }
static bool bitsParse(const string& s, Bits& g) {
    auto w = words(s); if (w.size() < 5 || w.size() > 68) return false; g.w = atoi(w[0].c_str()); g.base = atoi(w[1].c_str()); g.adv = atoi(w[2].c_str()); g.left = atoi(w[3].c_str()); g.h = (int)w.size() - 4;
    if (g.w < 1 || g.w > 32 || g.base < 1 || g.base > 60 || g.adv < 1 || g.adv > 40 || abs(g.left) > 32) return false; g.b.assign(g.w * g.h, 0);
    for (int y = 0; y < g.h; y++) { u32 r = (u32)strtoul(w[4 + y].c_str(), 0, 16); for (int x = 0; x < g.w; x++) g.b[y * g.w + x] = (r >> x) & 1; } return true;
}
static Bits autoGlyph(const FontSpec& f, char ch) {
    int H = (int)f.h, XH = (int)f.x, D = (int)f.d, S = (int)f.s, T = (int)f.t, R = (int)f.r, mono = f.k.i("mono", 0); Bits g; float wf = 1; char c = ch;
    const char* p = glyphPath(f, c, wf); int span = (int)f.w - S; if (p && wf != 1) { span = (int)lroundf(span * wf / 2) * 2; if (((int)f.w - S) & 1 && wf > .8f) span = (int)f.w - S; }
    if (p && wf > 0 && span < 2) span = 2;
    bool thinMid = S >= 2 && (c == 'M' || c == 'W' || c == 'N'); if (thinMid) span = std::max(span, (c == 'N' ? 2 : 3) + S);
    if (S == 1 && (c == 'M' || c == 'W')) span = std::max(span, 4); if (S == 1 && c == 'N') span = std::max(span, 3);
    if (strchr("aeszg", c)) T = std::min(T, std::max(1, (XH - 2) / 3));     // three bars need two gaps
    if (strchr("ABEFGHPRSXK2345689&@$#%?!=", c)) T = std::min(T, std::max(1, (H - 2) / 3));
    if (c == 'B' || c == 'D' || c == 'S') R = std::max(1, R);                         // or a square D is an O and a square B is an 8
    int W = p ? span + S : (int)f.w / 2; g.w = W + PAD * 2; g.h = H + D + PAD * 2; g.base = H + PAD; g.b.assign(g.w * g.h, 0); g.left = PAD;
    int gap = f.s >= 3 ? 2 : 1; g.adv = mono ? mono : W + gap; if (mono) g.left = PAD - (mono - W) / 2;
    if (!p) { if (!mono) g.adv = std::max(3, (int)(f.w * .5f)); return g; }
    auto sym = [](int k, int n) { return k <= 4 ? (int)lroundf(k / 8.f * n) : n - (int)lroundf((8 - k) / 8.f * n); };
    Strokes st = parsePath(p, [&](char x, char y) { Pt q; q.x = (float)sym(x - '0', span); q.y = y >= '0' && y <= '8' ? (float)sym(y - '0', H - T) : y == 'z' ? (float)-D : y == 'y' ? (float)-(D + 1) / 2 : (float)sym(y - 'a', XH - T); return q; });
    auto dot = [&](int x, int y) { for (int j = 0; j < T; j++) for (int i = 0; i < S; i++) { int X = x + i + PAD, Y = g.base - 1 - y - j; if (X >= 0 && Y >= 0 && X < g.w && Y < g.h) g.b[Y * g.w + X] = 1; } };
    auto line = [&](int x0, int y0, int x1, int y1) { int n = std::max(abs(x1 - x0), abs(y1 - y0)); for (int i = 0; i <= n; i++) dot(n ? x0 + (int)lroundf((x1 - x0) * (float)i / n) : x0, n ? y0 + (int)lroundf((y1 - y0) * (float)i / n) : y0); };
    if (thinMid) {                                                        // full stems, thinner middle strokes, always with air between
        st.clear(); int in = W - 2 * S; auto put = [&](int x, int up) { if (x >= S && x < W - S && up >= 0 && up < H) g.b[(g.base - 1 - up) * g.w + x + PAD] = 1; };
        for (int up = 0; up < H; up++) for (int i = 0; i < S; i++) g.b[(g.base - 1 - up) * g.w + i + PAD] = g.b[(g.base - 1 - up) * g.w + W - 1 - i + PAD] = 1;
        if (c == 'N') { for (int i = 0; i < in; i++) for (int k = 0; k < std::max(2, H / in - 1); k++) put(S + i, H - 2 - (int)((float)i * (H - 3) / in) - k); }
        else { int half = (in + 1) / 2, deep = std::max(2, H / 4), th = std::max(1, S - 1); for (int i = 0; i < half; i++) { int d = 1 + i * std::max(1, (H / 2 - 1) / half); int len = i == half - 1 ? deep : std::max(th, (H / 2 - 1) / half); for (int k = 0; k < len; k++) { int up = c == 'M' ? H - 1 - d - k : d + k; put(S + i, up); put(W - 1 - S - i, up); } } }
    }
    for (auto& s : st) {
        int px = (int)s[0].x, py = (int)s[0].y; if (s.size() == 1) dot(px, py);
        for (size_t i = 1; i < s.size(); i++) {
            int x = (int)s[i].x, y = (int)s[i].y;
            if (s[i].soft && i + 1 < s.size() && R > 0) {
                float ax = s[i - 1].x - x, ay = s[i - 1].y - y, bx = s[i + 1].x - x, by = s[i + 1].y - y; float la = std::max(fabsf(ax), fabsf(ay)), lb = std::max(fabsf(bx), fabsf(by));
                int ra = std::min(R, (int)la / 2), rb = std::min(R, (int)lb / 2), q = std::min(ra, rb);
                if (q > 0) { int x1 = x + (int)lroundf(ax / la * q), y1 = y + (int)lroundf(ay / la * q), x2 = x + (int)lroundf(bx / lb * q), y2 = y + (int)lroundf(by / lb * q); line(px, py, x1, y1); if (q >= 3) { int mx = x + (int)lroundf((ax / la + bx / lb) * 1), my = y + (int)lroundf((ay / la + by / lb) * 1); line(x1, y1, mx, my); line(mx, my, x2, y2); } else line(x1, y1, x2, y2); px = x2; py = y2; continue; }
            }
            line(px, py, x, y); px = x; py = y;
        }
        if (f.sf > 0 && isalpha((u8)c)) for (size_t i = 0; i < s.size(); i++) {      // slab ends on upright strokes
            bool end = i == 0 || i + 1 == s.size(); if (s[i].soft) continue; bool up = (i > 0 && s[i - 1].x == s[i].x && s[i - 1].y != s[i].y) || (i + 1 < s.size() && s[i + 1].x == s[i].x && s[i + 1].y != s[i].y); if (!up) continue;
            int y = (int)s[i].y; if (y != 0 && y != H - T && y != XH - T && y != -D) continue; int n = (int)f.sf;
            for (int k = 1; k <= n; k++) for (int j = 0; j < 1; j++) { int yy = y > 0 ? y + T - 1 : y; auto one = [&](int X) { X += PAD; int Y = g.base - 1 - yy; if (X >= 0 && X < g.w) g.b[Y * g.w + X] = 1; }; if (s[i].x <= span / 2 || end) one((int)s[i].x - k); if ((end || s[i].x > span / 2) && !(s[i].x == 0 && span > 2 && (c == 'b' || c == 'p' || c == 'D'))) one((int)s[i].x + S - 1 + k); }
        }
    }
    if (f.sf > 0 && !mono) { g.adv += 1; }
    // effects that change the shape
    const string& fx = f.fx; auto src = g.b; auto G = [&](int x, int y) { return x >= 0 && y >= 0 && x < g.w && y < g.h ? src[y * g.w + x] : 0; };
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        u8& o = g.b[y * g.w + x]; int up = g.base - 1 - y; bool me = G(x, y), l = G(x - 1, y), r = G(x + 1, y), u = G(x, y - 1), d = G(x, y + 1);
        if (fx == "scan" && W > 3 && H < 9) { if (up == H / 2 + 1) o = 0; }
        else if (fx == "scan" && W > 3) { if (up == (int)lroundf(H * .25f) || up == H - 1 - (int)lroundf(H * .25f)) o = 0; }
        else if (fx == "stencil") { int c0 = PAD + W / 2 - 1, n = 0; for (int j = 0; j < g.h; j++) n += G(x, j); if (x == c0 && n < H * .62f && W > 6) o = 0; }
        else if (fx == "chip") { if (me && !r && !d && l && u) o = 0; }
        else if (fx == "notch") { if (!me && r && !u && !G(x + 1, y - 1) && !d && isalpha((u8)c)) o = 1; }
        else if (fx == "spike") { if (!me && l && !u && !G(x - 1, y - 1) && !d) o = 1; if (!me && r && !d && !G(x + 1, y + 1) && !u) o = 1; }
        else if (fx == "double") { o = me || G(x - 2, y); }
        else if (fx == "check") { if (me && up < H / 2 && ((x + y) & 1)) o = 0; }
        else if (fx == "dots") { if (me && ((x - PAD) & 1) && (up & 1)) o = 0; }
        else if (fx == "outline") { bool any = false; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) any |= G(x + i, y + j) != 0; o = !me && any; }
        else if (fx == "inline") { if (me && l && r && u && d && !(G(x - 2, y) && G(x, y - 2))) o = 0; }
    }
    if (fx == "double") g.adv += 2; if (fx == "outline" || fx == "spike") g.adv += 1; if (fx == "outline") g.adv += 1;
    if (f.sl > 0) { auto b = g.b; for (int y = 0; y < g.h; y++) { int up = g.base - 1 - y, sh = (int)floorf(f.sl * up / (H - 1) + .5f); for (int x = 0; x < g.w; x++) { int q = x - sh; g.b[y * g.w + x] = q >= 0 && q < g.w ? b[y * g.w + q] : 0; } } if (!mono) g.adv += f.sl > 2 ? 1 : 0; }
    return g;
}

static Bits pixelGlyph(const FontSpec& f, char ch) {
    char c = ch; if (f.has('u') && c >= 'a' && c <= 'z') c -= 32; auto o = f.gl.find(c); Bits h; if (o == f.gl.end() || !bitsParse(o->second, h)) return autoGlyph(f, ch);
    Bits g; g.w = h.w; g.h = (int)f.h + (int)f.d + PAD * 2; g.base = (int)f.h + PAD; g.adv = h.adv; g.left = h.left; g.b.assign(g.w * g.h, 0);      // keep the baseline if the font has since changed height
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) g.b[y * g.w + x] = h.get(x, y - g.base + h.base); return g;
}

// ---------------------------------------------------------------- outline glyphs: a distance-like field built from pen sweeps
static const float CAPH = 700, DESC = -190;
struct Glyph {
    struct Seg { float x0, y0, x1, y1; vector<float> n; };       // n: nx, ny, offset triples
    vector<Seg> seg; float W = 0, adv = 0, pw = 40; char ch = 0; const FontSpec* f = 0; int seed = 0;
    float base(float x, float y) const {
        float best = 200; for (auto& s : seg) {
            if (x < s.x0 - best || x > s.x1 + best || y < s.y0 - best || y > s.y1 + best) continue;
            float m = -1e9f; for (size_t i = 0; i < s.n.size(); i += 3) { float v = s.n[i] * x + s.n[i + 1] * y - s.n[i + 2]; if (v > m) { m = v; if (m >= best) break; } } if (m < best) best = m;
        } return best;
    }
    float nz(float x, float y, float sc, int s) const { x /= sc; y /= sc; int xi = (int)floorf(x), yi = (int)floorf(y); float a = x - xi, b = y - yi; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return mixf(mixf(rnd(xi, yi, s), rnd(xi + 1, yi, s), a), mixf(rnd(xi, yi + 1, s), rnd(xi + 1, yi + 1, s), a), b) - .5f; }
    float eval(float x, float y) const {
        const string& e = f->fx; float k = f->amt, m = pw;
        if (e.empty()) return base(x, y);
        if (e == "wobble") { return base(x + 26 * k * nz(x, y, 150, seed), y + 26 * k * nz(x, y, 150, seed + 1)); }
        if (e == "rough") return base(x + 8 * k * nz(x, y, 60, seed), y) + k * (14 * nz(x, y, 22, seed + 2) + 12 * nz(x, y, 55, seed + 3));
        if (e == "glitch") { int b = (int)floorf((y + 200) / 47); float q = rnd(b, seed, 7); float sh = q > .62f ? (rnd(b, seed, 8) - .5f) * 120 * k : 0; float v = base(x + sh, y); if (rnd(b, seed, 9) > .85f) v = std::max(v, 7 - fabsf(fract((y + 200) / 47) * 47 - 23)); return v; }
        if (e == "shift") return base(x + (floorf(y / 240) - 1) * 30, y);
        if (e == "outline") { float v = base(x, y); return std::max(v, -(v + std::min(30.f, m * .5f))); }
        if (e == "inline") { float v = base(x, y); return std::max(v, -(v + m - std::min(13.f, m * .4f))); }
        if (e == "double") { float v = base(x, y); return std::max(v, -(v + m * .55f)); }
        if (e == "split") return std::max(base(x, y), 11 * k - fabsf(y - CAPH * .34f));
        if (e == "scan") return std::max(base(x, y), 11 - fabsf(fract((y + 700) / 78) * 78 - 39));
        if (e == "stencil") return std::max(base(x, y), 15 - fabsf((x - W / 2) + (y - CAPH * .47f) * .3f));
        if (e == "cut") return std::max(base(x, y), 11 * k - fabsf((y - CAPH * .57f) - (x - W / 2) * .22f));
        if (e == "extrude") { float v = base(x, y), q = 200; for (int i = 2; i <= 9; i++) q = std::min(q, base(x - i * 8.f, y + i * 8.f)); return std::min(v, std::max(q, 13 - v)); }
        if (e == "bubble") { float v = base(x, y) - 10, c = std::max(v + m * .55f, -(base(x - 24, y + 24) - 10 + m * .55f)); return std::max(v, -c); }
        if (e == "drip") { float n = nz(x, 3, 34, seed) + .5f, L = 170 * k * powf(sat(n * 1.15f - .3f), 2); float v = 200; for (int i = 0; i <= 6; i++) v = std::min(v, base(x, y + L * i / 6) + i * 1.5f); return v + 5 * nz(x, y, 30, seed + 4); }
        if (e == "chisel") { float v = base(x, y); if (base(x + 14, y - 14) > v) v = std::max(v, 6 - fabsf(v + m * .5f)); return v; }
        if (e == "brush") { float v = base(x + 12 * nz(x, y, 90, seed), y + 12 * nz(x, y, 90, seed + 1)) + 9 * nz(x, y, 28, seed + 2); float a = (x * .8f + y * .6f), b = (-x * .6f + y * .8f); float s = nz(a / 9, b, 13, seed + 5); return std::max(v, (s - .27f + .1f * nz(x, y, 200, seed + 6)) * 60); }
        if (e == "taper") return base(x, y) - (y / CAPH - .55f) * f->wy * .8f;
        if (e == "heavy") return base(x, y) + (y / CAPH - .35f) * m * .5f;
        if (e == "stitch") { float v = base(x, y); if (fract((x + y * 1.3f) / 62) < .62f) v = std::max(v, 6 - fabsf(v + 24)); return v; }
        if (e == "dots") { float c = 58, cx = (floorf(x / c) + .5f) * c, cy = (floorf(y / c) + .5f) * c; float q = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - 26; return base(cx, cy) < 4 ? q : std::max(q, 1.f) + 20; }
        return base(x, y);
    }
};
static void penSweep(Glyph& g, const FontSpec& f, float ax, float ay, float bx, float by, float wx, float wy) {
    vector<std::pair<float, float>> v; string p = f.k.s("pen", "round");
    if (p == "square") v = { { -wx,-wy },{ wx,-wy },{ wx,wy },{ -wx,wy } };
    else if (p == "diam") v = { { 0,-wy * 1.25f },{ wx * 1.12f,0 },{ 0,wy * 1.25f },{ -wx * 1.12f,0 } };
    else if (p == "cham") { float a = .5f; v = { { -wx * a,-wy },{ wx * a,-wy },{ wx,-wy * a },{ wx,wy * a },{ wx * a,wy },{ -wx * a,wy },{ -wx,wy * a },{ -wx,-wy * a } }; }
    else if (p == "nib") { float c = cosf(.6f), s = sinf(.6f), t = wy * .55f, l = wx * 1.05f; v = { { -l * c + t * s,-l * s - t * c },{ l * c + t * s,l * s - t * c },{ l * c - t * s,l * s + t * c },{ -l * c - t * s,-l * s + t * c } }; }
    else for (int i = 0; i < 16; i++) v.push_back({ wx * cosf(i * .392699f), wy * sinf(i * .392699f) });
    Glyph::Seg s; auto add = [&](float nx, float ny) { float l = sqrtf(nx * nx + ny * ny); if (l < 1e-5f) return; nx /= l; ny /= l; float h = -1e9f; for (auto& q : v) h = std::max(h, q.first * nx + q.second * ny); s.n.push_back(nx); s.n.push_back(ny); s.n.push_back(std::max(nx * ax + ny * ay, nx * bx + ny * by) + h); };
    float dx = bx - ax, dy = by - ay; add(-dy, dx); add(dy, -dx);
    for (size_t i = 0; i < v.size(); i++) { auto a = v[i], b = v[(i + 1) % v.size()]; add(b.second - a.second, -(b.first - a.first)); }
    float ex = 0, ey = 0; for (auto& q : v) { ex = std::max(ex, fabsf(q.first)); ey = std::max(ey, fabsf(q.second)); }
    s.x0 = std::min(ax, bx) - ex; s.x1 = std::max(ax, bx) + ex; s.y0 = std::min(ay, by) - ey; s.y1 = std::max(ay, by) + ey; g.seg.push_back(s);
}
static Glyph vectorGlyph(const FontSpec& f, char ch) {
    Glyph g; g.f = &f; g.seed = f.con * 1000 + f.idx * 40 + ch; char c = ch; float wf = 1; const char* p = glyphPath(f, c, wf); g.ch = c; float wx = f.wx, wy = f.wy; g.pw = std::min(wx, wy);
    if (f.k.s("pen") == "nib") g.pw = wy * .55f;
    float bw = f.w * 560; float span = std::max(0.f, bw * (wf > 1 ? wf : wf) - (wf > 0 ? 2 * wx * (wf > 1 ? .8f : 1.f) : 0)); if (wf > 0 && span < 90) span = 90; if (!p) { g.adv = bw * .55f; return g; }
    g.W = span + 2 * wx; float bearing = 34 + (1 - sat(wx / 100)) * 26 + f.sf * 420; if (f.fx == "extrude" || f.fx == "bubble") bearing += 14; g.adv = g.W + bearing;
    float cap = CAPH, xh = f.x * CAPH;
    Strokes st = parsePath(p, [&](char x, char y) { Pt q; q.x = wx + (x - '0') / 8.f * span; q.y = y >= '0' && y <= '8' ? wy + (y - '0') / 8.f * (cap - 2 * wy) : y == 'z' ? DESC + wy : y == 'y' ? -70.f : wy + (y - 'a') / 8.f * (xh - 2 * wy); return q; });
    for (auto& s : st) {
        float px = s[0].x, py = s[0].y; if (s.size() == 2 && s[0].x == s[1].x && s[0].y == s[1].y) { float b = std::max(wx, wy) * 1.08f; penSweep(g, f, px, py, px + .1f, py, b, b); continue; }
        for (size_t i = 1; i < s.size(); i++) {
            float x = s[i].x, y = s[i].y;
            if (s[i].soft && i + 1 < s.size() && f.r > 0) {
                float ax = s[i - 1].x - x, ay = s[i - 1].y - y, bx = s[i + 1].x - x, by = s[i + 1].y - y, la = sqrtf(ax * ax + ay * ay), lb = sqrtf(bx * bx + by * by);
                float q = std::min(1.f, f.r * 2), da = la * (s[i - 1].soft && i > 1 ? .5f : .8f) * q, db = lb * (s[i + 1].soft && i + 2 < s.size() ? .5f : .8f) * q; if (f.r < .3f) { float lim = f.r * 700; da = std::min(da, lim); db = std::min(db, lim); }
                float x1 = x + ax / la * da, y1 = y + ay / la * da, x2 = x + bx / lb * db, y2 = y + by / lb * db; penSweep(g, f, px, py, x1, y1, wx, wy);
                bool flat = f.k.s("pen") == "cham" || f.k.s("pen") == "diam"; int n = flat ? 1 : 9; float ox = x1, oy = y1, kk = .5523f, c1x = mixf(x1, x, kk), c1y = mixf(y1, y, kk), c2x = mixf(x2, x, kk), c2y = mixf(y2, y, kk);
                for (int j = 1; j <= n; j++) { float t = (float)j / n, u = 1 - t, X = u * u * u * x1 + 3 * u * u * t * c1x + 3 * u * t * t * c2x + t * t * t * x2, Y = u * u * u * y1 + 3 * u * u * t * c1y + 3 * u * t * t * c2y + t * t * t * y2; penSweep(g, f, ox, oy, X, Y, wx, wy); ox = X; oy = Y; }
                px = x2; py = y2; continue;
            }
            penSweep(g, f, px, py, x, y, wx, wy); px = x; py = y;
        }
        for (size_t i = 0; i < s.size(); i++) {                      // serifs and spurs on hard ends
            if (s[i].soft) continue; bool end = i == 0 || i + 1 == s.size(); const Pt* v = 0; const Pt* h = 0;
            for (int o = -1; o <= 1; o += 2) { int j = (int)i + o; if (j < 0 || j >= (int)s.size()) continue; if (fabsf(s[j].y - s[i].y) > 60) v = &s[j]; else h = &s[j]; }
            if (!v || !isalpha((u8)c)) continue; float y = s[i].y, x = s[i].x; bool bot = v->y > y; float edge = bot ? y - wy : y + wy; bool ok = edge < 1 || edge > cap - 1 || fabsf(edge - xh) < 1; if (!ok) continue;
            if (f.sf > 0) { float n = f.sf * 700, th = std::max(9.f, wy * .55f), yy = bot ? edge + th : edge - th; float l = x - wx - n, r = x + wx + n; if (h && !end) { if (h->x > x) r = x; else l = x; } if (c == 'b' || c == 'p' || c == 'D' || c == 'B' || c == 'P' || c == 'R' || c == 'E' || c == 'F' || c == 'L') if (x < g.W * .5f && (edge > cap - 1 || c != 'P')) if (!(c == 'R' && bot) && !(c == 'F' && bot) && !(c == 'p')) r = std::min(r, x + wx); FontSpec sq = f; sq.k.m["pen"] = "square"; penSweep(g, sq, l + th, yy, r - th, yy, th, th); }
            if (f.fx == "spur") { float o = x < g.W * .5f ? -1.f : 1.f, L = 55 * f.amt; FontSpec dm = f; dm.k.m["pen"] = "diam"; float yy = bot ? edge + 10 : edge - 10; for (int j = 0; j < 4; j++) penSweep(g, dm, x, yy, x + o * (wx + L * (1 - j * .22f)), yy + (bot ? -1 : 1) * 6.f * (3 - j), 4 + j * 5.f, 4 + j * 5.f); }
        }
    }
    return g;
}

// ---------------------------------------------------------------- outlines
typedef vector<std::pair<int, int>> Loop;
static vector<Loop> traceBits(const Bits& g, int unit) {
    std::map<std::pair<int, int>, vector<std::pair<int, int>>> nx; auto add = [&](int a, int b, int c, int d) { nx[{a, b}].push_back({ c,d }); };
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) if (g.get(x, y)) { int X = x - g.left, Y = g.base - y; if (!g.get(x, y - 1)) add(X, Y, X + 1, Y); if (!g.get(x + 1, y)) add(X + 1, Y, X + 1, Y - 1); if (!g.get(x, y + 1)) add(X + 1, Y - 1, X, Y - 1); if (!g.get(x - 1, y)) add(X, Y - 1, X, Y); }
    vector<Loop> out; while (!nx.empty()) {
        auto s = nx.begin()->first; auto p = s; Loop l; int dx = 0, dy = 0; do { auto it = nx.find(p); if (it == nx.end()) break; auto& v = it->second; size_t k = 0; if (v.size() > 1) for (size_t i = 0; i < v.size(); i++) { int ex = v[i].first - p.first, ey = v[i].second - p.second; if (dx * ey - dy * ex < 0) k = i; } auto q = v[k]; v.erase(v.begin() + k); if (v.empty()) nx.erase(it); int ex = q.first - p.first, ey = q.second - p.second; if (ex != dx || ey != dy) l.push_back({ p.first * unit, p.second * unit }); dx = ex; dy = ey; p = q; } while (p != s); if (l.size() > 3) out.push_back(l);
    } return out;
}
static void simplify(const vector<std::pair<float, float>>& p, int a, int b, float tol, vector<char>& keep) {
    float ax = p[a].first, ay = p[a].second, dx = p[b].first - ax, dy = p[b].second - ay, l = sqrtf(dx * dx + dy * dy); int m = -1; float md = tol;
    for (int i = a + 1; i < b; i++) { float d = l < 1e-3f ? hypotf(p[i].first - ax, p[i].second - ay) : fabsf((p[i].first - ax) * dy - (p[i].second - ay) * dx) / l; if (d > md) { md = d; m = i; } }
    if (m >= 0) { keep[m] = 1; simplify(p, a, m, tol, keep); simplify(p, m, b, tol, keep); }
}
static vector<Loop> traceField(const Glyph& g, float slant) {
    const float st = 6; int nx = (int)((g.W + 320) / st), ny = (int)((CAPH + 440) / st); float ox = -150, oy = -300; vector<float> v((nx + 1) * (ny + 1));
    for (int y = 0; y <= ny; y++) for (int x = 0; x <= nx; x++) { float f = x == 0 || y == 0 || x == nx || y == ny ? 50 : g.eval(ox + x * st, oy + y * st); if (f == 0) f = .01f; v[y * (nx + 1) + x] = f; }
    std::map<int, int> link; std::map<int, std::pair<float, float>> pos; auto V = [&](int x, int y) { return v[y * (nx + 1) + x]; };
    auto cross = [&](int x0, int y0, int x1, int y1) { bool sw = y1 < y0 || x1 < x0; if (sw) { std::swap(x0, x1); std::swap(y0, y1); } int id = (y0 * (nx + 1) + x0) * 2 + (y1 != y0); float a = V(x0, y0), b = V(x1, y1), t = a / (a - b); pos[id] = { ox + (x0 + (x1 - x0) * t) * st, oy + (y0 + (y1 - y0) * t) * st }; return id; };
    for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) {
        int cx[4] = { x,x + 1,x + 1,x }, cy[4] = { y,y,y + 1,y + 1 }; bool in[4]; int n = 0; for (int i = 0; i < 4; i++) n += in[i] = V(cx[i], cy[i]) < 0; if (n == 0 || n == 4) continue;
        for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; if (!in[i] && in[j]) { int e = cross(cx[i], cy[i], cx[j], cy[j]); for (int k = 1; k < 4; k++) { int a = (i + k) & 3, b = (a + 1) & 3; if (in[a] && !in[b]) { link[e] = cross(cx[a], cy[a], cx[b], cy[b]); break; } } } }
    }
    vector<Loop> out; while (!link.empty()) {
        vector<std::pair<float, float>> p; int s = link.begin()->first, e = s; do { auto it = link.find(e); if (it == link.end()) break; p.push_back(pos[e]); e = it->second; link.erase(it); } while (e != s);
        if (p.size() < 4) continue; float area = 0; for (size_t i = 0; i < p.size(); i++) { auto a = p[i], b = p[(i + 1) % p.size()]; area += a.first * b.second - b.first * a.second; } if (fabsf(area) < 160) continue;
        p.push_back(p[0]); int n = (int)p.size(), far = 0; float fd = 0; for (int i = 0; i < n; i++) { float d = hypotf(p[i].first - p[0].first, p[i].second - p[0].second); if (d > fd) { fd = d; far = i; } }
        vector<char> keep(n, 0); keep[0] = keep[far] = 1; simplify(p, 0, far, .9f, keep); simplify(p, far, n - 1, .9f, keep);
        Loop l; for (int i = 0; i < n - 1; i++) if (keep[i]) { int X = (int)lroundf(p[i].first + p[i].second * slant), Y = (int)lroundf(p[i].second); if (l.empty() || l.back() != std::make_pair(X, Y)) l.push_back({ X,Y }); } if (l.size() > 2) out.push_back(l);
    } return out;
}

// ---------------------------------------------------------------- TrueType
struct Buf { vector<u8> d; void b1(int v) { d.push_back((u8)v); } void b2(int v) { b1(v >> 8); b1(v); } void b4(u32 v) { b2(v >> 16); b2(v & 65535); } void pad() { while (d.size() & 3) d.push_back(0); } };
static vector<u8> makeTTF(const string& family, const vector<vector<Loop>>& gl, const vector<int>& adv, int upem, int asc, int desc) {
    int n = (int)gl.size(); Buf glyf, loca, hmtx; int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999, maxp = 0, maxc = 0, advmax = 0;
    for (int i = 0; i < n; i++) {
        loca.b4((u32)glyf.d.size()); int gx0 = 32000, gy0 = 32000, gx1 = -32000, gy1 = -32000, np = 0; for (auto& l : gl[i]) for (auto& p : l) { gx0 = std::min(gx0, p.first); gx1 = std::max(gx1, p.first); gy0 = std::min(gy0, p.second); gy1 = std::max(gy1, p.second); np++; }
        hmtx.b2(adv[i]); hmtx.b2(np ? gx0 : 0); advmax = std::max(advmax, adv[i]); if (!np) continue; x0 = std::min(x0, gx0); x1 = std::max(x1, gx1); y0 = std::min(y0, gy0); y1 = std::max(y1, gy1); maxp = std::max(maxp, np); maxc = std::max(maxc, (int)gl[i].size());
        glyf.b2((int)gl[i].size()); glyf.b2(gx0); glyf.b2(gy0); glyf.b2(gx1); glyf.b2(gy1); int e = -1; for (auto& l : gl[i]) { e += (int)l.size(); glyf.b2(e); } glyf.b2(0);
        Buf fl, xs, ys; int px = 0, py = 0; for (auto& l : gl[i]) for (auto& p : l) { int f = 1, dx = p.first - px, dy = p.second - py; px = p.first; py = p.second; if (dx == 0) f |= 16; else if (abs(dx) < 256) { f |= 2; if (dx > 0) f |= 16; xs.b1(abs(dx)); } else xs.b2(dx); if (dy == 0) f |= 32; else if (abs(dy) < 256) { f |= 4; if (dy > 0) f |= 32; ys.b1(abs(dy)); } else ys.b2(dy); fl.b1(f); }
        for (auto* b : { &fl, &xs, &ys }) glyf.d.insert(glyf.d.end(), b->d.begin(), b->d.end()); glyf.pad();
    }
    loca.b4((u32)glyf.d.size()); if (glyf.d.empty()) glyf.b4(0);
    Buf head; head.b4(0x10000); head.b4(0x10000); head.b4(0); head.b4(0x5F0F3CF5); head.b2(3); head.b2(upem); head.b4(0); head.b4(0xC0000000u + 0x20000000u); head.b4(0); head.b4(0xC0000000u + 0x20000000u); head.b2(x0); head.b2(y0); head.b2(x1); head.b2(y1); head.b2(0); head.b2(6); head.b2(2); head.b2(1); head.b2(0);
    Buf hhea; hhea.b4(0x10000); hhea.b2(asc); hhea.b2(-desc); hhea.b2(0); hhea.b2(advmax); hhea.b2(x0); hhea.b2(0); hhea.b2(x1); hhea.b2(1); hhea.b2(0); hhea.b2(0); for (int i = 0; i < 5; i++) hhea.b2(0); hhea.b2(n);
    Buf mx; mx.b4(0x10000); mx.b2(n); mx.b2(maxp); mx.b2(maxc); mx.b2(0); mx.b2(0); mx.b2(1); for (int i = 0; i < 8; i++) mx.b2(0);
    Buf os; os.b2(3); os.b2(upem / 2); os.b2(400); os.b2(5); os.b2(0); for (int v : { upem / 2, upem / 2, 0, upem / 8, upem / 2, upem / 2, 0, upem / 3, upem / 20, upem / 4 }) os.b2(v); os.b2(0); for (int i = 0; i < 10; i++) os.b1(0); os.b4(1); os.b4(0); os.b4(0); os.b4(0); for (char c : string("SETS")) os.b1(c); os.b2(64); os.b2(32); os.b2(126); os.b2(asc); os.b2(-desc); os.b2(0); os.b2(asc); os.b2(desc); os.b4(1); os.b4(0); os.b2(upem / 2); os.b2(upem * 7 / 10); os.b2(0); os.b2(32); os.b2(1);
    Buf cm; cm.b2(0); cm.b2(1); cm.b2(3); cm.b2(1); cm.b4(12); cm.b2(4); cm.b2(32); cm.b2(0); cm.b2(4); cm.b2(4); cm.b2(1); cm.b2(0); cm.b2(126); cm.b2(0xFFFF); cm.b2(0); cm.b2(32); cm.b2(0xFFFF); cm.b2(1 - 32); cm.b2(1); cm.b2(0); cm.b2(0);
    Buf nm; string ps; for (char c : family) if (isalnum((u8)c)) ps += c; string rec[6][2] = { { "0","Made for thesetthatcontainsallsets" },{ "1",family },{ "2","Regular" },{ "3",family + " 1.0" },{ "4",family },{ "6",ps + "-Regular" } }; nm.b2(0); nm.b2(7); nm.b2(6 + 7 * 12); Buf str; auto nr = [&](int id, const string& s) { nm.b2(3); nm.b2(1); nm.b2(0x409); nm.b2(id); nm.b2((int)s.size() * 2); nm.b2((int)str.d.size()); for (char c : s) str.b2((u8)c); }; for (int i = 0; i < 5; i++) nr(atoi(rec[i][0].c_str()), rec[i][1]); nr(5, "Version 1.0"); nr(6, rec[5][1]); nm.d.insert(nm.d.end(), str.d.begin(), str.d.end());
    Buf po; po.b4(0x30000); po.b4(0); po.b2(-upem / 10); po.b2(upem / 20); for (int i = 0; i < 5; i++) po.b4(0);
    struct Tb { const char* t; Buf* b; } tb[] = { {"OS/2",&os},{"cmap",&cm},{"glyf",&glyf},{"head",&head},{"hhea",&hhea},{"hmtx",&hmtx},{"loca",&loca},{"maxp",&mx},{"name",&nm},{"post",&po} };
    Buf o; o.b4(0x10000); o.b2(10); o.b2(128); o.b2(3); o.b2(32); u32 off = 12 + 160; auto sum = [](const vector<u8>& d) { u32 s = 0; for (size_t i = 0; i < d.size(); i += 4) { u32 v = 0; for (int k = 0; k < 4; k++) v = v << 8 | (i + k < d.size() ? d[i + k] : 0); s += v; } return s; };
    size_t hp = 0; for (auto& t : tb) { for (int i = 0; i < 4; i++) o.b1(t.t[i]); o.b4(sum(t.b->d)); o.b4(off); o.b4((u32)t.b->d.size()); if (!strcmp(t.t, "head")) hp = off; off += ((u32)t.b->d.size() + 3) & ~3u; }
    for (auto& t : tb) { o.d.insert(o.d.end(), t.b->d.begin(), t.b->d.end()); o.pad(); } u32 adj = 0xB1B0AFBAu - sum(o.d); for (int i = 0; i < 4; i++) o.d[hp + 8 + i] = (u8)(adj >> (24 - i * 8)); return o.d;
}

struct FontOut { string name; int nativePx = 0; vector<u8> ttf; Img sheet; string fnt; int cw = 0, chh = 0, lineH = 0; vector<int> xoff, padv; };
static int fontPx(const FontSpec& f) { return f.pixel ? (int)(f.h + f.d + 1) : f.con == N64 ? 24 : crisp(f.con) ? 20 : f.con == PCW || f.con == PS2 || f.con == DC || f.con == GCN || f.con == XBX ? 32 : 44; }
static FontOut makeFont(const FontSpec& f, const string& family, bool wantSheet) {
    const int con = f.con, idx = f.idx; vector<vector<Loop>> gl; vector<int> adv; FontOut out; out.name = f.name; vector<u8> ttf; Img sheet; string fnt; char line[256]; float tnsl = f.sl;
    auto colour = [&](float v, bool line2, int x, int y) -> u32 {                 // v 0 top .. 1 bottom
        if (mono4(con)) { u32 a = shades(con)[3 - 0 - (3 - (line2 ? f.rawo & 3 : v < .5f ? f.raw1 & 3 : f.raw2 & 3))]; (void)x; (void)y; return 0xFF000000 | a; }
        C3 c = line2 ? f.co : mix3(f.c1, f.c2, v); if (!line2 && (f.fx == "gloss" || con == DC || con == PS1)) { if (v > .42f && v < .5f) c = mix3(c, { 1,1,1 }, .35f); else if (v >= .5f && v < .6f) c = c * .85f; }
        if (con == NES) return 0xFF000000 | NESPAL[nesNearest(line2 ? f.co : v < .5f ? f.c1 : f.c2)];
        if (con == PCC || con == PCE) return 0xFF000000 | PC16[pcNearest(line2 ? f.co : v < .5f ? f.c1 : f.c2)];
        if (con == A26) return 0xFF000000 | (luma(c) < .06f ? 0 : tiaSnap(c));
        float q = con == ARCADE ? 15.f : con == SMS ? 3.f : con == GEN ? 7.f : con == PCV || con == PCD ? 63.f : con == PCW || con == PS3 || con == WII || con == PS2 || con == DC || con == GCN || con == XBX || modern(con) ? 255.f : 31.f; float d = clut16(con) || con == N64 ? bayer(x, y) / 31 : 0; auto r = [&](float s) { return floorf(sat(s + d) * q + .5f) / q; }; return pack({ r(c.r), r(c.g), r(c.b) }); };
    if (f.pixel) {
        int U = 100, px = (int)(f.h + f.d + 1); int cw = 0, chh = (int)(f.h + f.d) + PAD * 2; vector<Bits> gs; for (int c = 32; c < 127; c++) { gs.push_back(pixelGlyph(f, (char)c)); cw = std::max(cw, gs.back().w); } cw = (cw + 3) & ~3; chh = (chh + 1) & ~1;
        { Loop a = { {0,0},{0,(int)f.h * U},{(int)f.w * U,(int)f.h * U},{(int)f.w * U,0} }, b = { {U,U},{(int)f.w * U - U,U},{(int)f.w * U - U,(int)f.h * U - U},{U,(int)f.h * U - U} }; gl.push_back({ a,b }); adv.push_back(((int)f.w + 1) * U); }
        sheet = Img(cw * 16, chh * 6); bool shadow = f.fx == "shadow" || f.fx == "gloss" || con == ARCADE || con == SNES || con == DS || con == GEN || con == GBA || (con == NES && f.fx == "shadow"); int so = f.fx == "shadow" ? std::max(1, (int)f.amt) : 1;
        for (int i = 0; i < 95; i++) {
            Bits& g = gs[i]; gl.push_back(traceBits(g, U)); adv.push_back(g.adv * U); int X = (i % 16) * cw, Y = (i / 16) * chh; bool ring = (con == SNES || con == ARCADE || con == GEN) && f.fx != "shadow" && f.fx != "outline";
            for (int y = 0; y < g.h; y++) for (int x = 0; x < cw; x++) { bool me = g.get(x, y) != 0, sh = false; if (shadow) { sh = g.get(x - so, y - so) != 0 || (so > 1 && g.get(x - 1, y - 1)); if (ring) for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) sh |= g.get(x + a, y + b) != 0; } if (f.fx == "outline") { Bits s = g; (void)s; } if (me || sh) sheet.at(X + x, Y + y) = colour(sat((g.base - f.h < y ? (y - (g.base - f.h)) / (f.h - 1) : 0)), !me, x, y); }
            snprintf(line, 256, "char id=%d x=%d y=%d width=%d height=%d xoffset=%d yoffset=%d xadvance=%d page=0 chnl=15\n", i + 32, X, Y, cw, chh, -g.left, 0, g.adv); fnt += line; out.xoff.push_back(-g.left); out.padv.push_back(g.adv);
        }
        ttf = makeTTF(family, gl, adv, px * U, ((int)f.h + 1) * U, (int)f.d * U); out.nativePx = px; out.cw = cw; out.chh = chh; out.lineH = px + 1;
        char h[512]; snprintf(h, 512, "info face=\"%s\" size=%d bold=0 italic=0 charset=\"\" unicode=1 stretchH=100 smooth=0 aa=1 padding=0,0,0,0 spacing=0,0\ncommon lineHeight=%d base=%d scaleW=%d scaleH=%d pages=1 packed=0\npage id=0 file=\"%s_%s.png\"\nchars count=95\n", f.name.c_str(), px, px + 1, (int)f.h + PAD, sheet.w, sheet.h, num2(idx + 1).c_str(), slug(f.name).c_str()); fnt = h + fnt;
    } else {
        int size = fontPx(f); float sc = size / 1000.f; vector<Glyph> gs; float maxw = 0; for (int c = 32; c < 127; c++) { gs.push_back(vectorGlyph(f, (char)c)); maxw = std::max(maxw, gs.back().adv); }
        { Loop a = { {60,0},{60,700},{460,700},{460,0} }, b = { {110,50},{410,50},{410,650},{110,650} }; gl.push_back({ a,b }); adv.push_back(520); } int pad = std::max(2, size / 12); int cw = ((int)((maxw + 120 + 200 * tnsl) * sc) + pad * 2 + 3) & ~3, chh = ((int)(1080 * sc) + pad * 2 + 3) & ~3; sheet = Img(cw * 16, chh * 6);
        gl.resize(96); adv.resize(96); vector<string> lines(95); out.xoff.assign(95, -pad); out.padv.resize(95);
        pfor(95, [&](int i) {
            const Glyph& g = gs[i]; if (!g.seg.empty()) gl[i + 1] = traceField(g, tnsl); for (auto& l : gl[i + 1]) for (auto& p : l) p.first += (int)((g.adv - g.W) / 2); adv[i + 1] = (int)g.adv;
            int X = (i % 16) * cw, Y = (i / 16) * chh, by = pad + (int)(790 * sc); bool aa = !crisp(con); float ow = (con == WII ? 0.f : 1.3f) / sc * (size > 30 ? 1.2f : 1.f);
            if (wantSheet && !g.seg.empty()) for (int y = 0; y < chh; y++) for (int x = 0; x < cw; x++) { float a = 0, b = 0; int N = 3; for (int j = 0; j < N; j++) for (int k = 0; k < N; k++) { float gy = (by - y - (j + .5f) / N) / sc, gx = (x - pad - 1 + (k + .5f) / N) / sc - gy * tnsl; float v = g.eval(gx, gy); a += v < 0; if (ow > 0) b += (f.fx.empty() ? v : g.base(gx, gy)) < ow; } a /= N * N; b /= N * N; b = std::max(a, b); if (!aa) { a = a > .45f; b = b > .45f; } if (b <= 0) continue; float v = sat(1 - (by - y) / (700 * sc)); C3 c = unpack(colour(v, false, x, y)), o = unpack(colour(v, true, x, y)); C3 m = ow > 0 ? mix3(o, c, a) : c; if (con == N64) b = floorf(b * 15 + .5f) / 15; sheet.at(X + x, Y + y) = pack(m, ow > 0 ? b : a); }
            char ln[256]; out.padv[i] = (int)lroundf(g.adv * sc); snprintf(ln, 256, "char id=%d x=%d y=%d width=%d height=%d xoffset=%d yoffset=%d xadvance=%d page=0 chnl=15\n", i + 32, X, Y, cw, chh, -pad, 0, out.padv[i]); lines[i] = ln;
        });
        for (auto& l : lines) fnt += l;
        ttf = makeTTF(family, gl, adv, 1000, 800, 220); out.nativePx = size; out.cw = cw; out.chh = chh; out.lineH = (int)(1100 * sc);
        char h[512]; snprintf(h, 512, "info face=\"%s\" size=%d bold=0 italic=0 charset=\"\" unicode=1 stretchH=100 smooth=1 aa=1 padding=0,0,0,0 spacing=0,0\ncommon lineHeight=%d base=%d scaleW=%d scaleH=%d pages=1 packed=0\npage id=0 file=\"%s_%s.png\"\nchars count=95\n", f.name.c_str(), size, (int)(1100 * sc), pad + (int)(790 * sc), sheet.w, sheet.h, num2(idx + 1).c_str(), slug(f.name).c_str()); fnt = h + fnt;
    }
    out.ttf = ttf; out.fnt = fnt; out.sheet = sheet; return out;
}
static FontOut writeFont(const FontSpec& f, const string& base) { FontOut o = makeFont(f, f.name, true); writeFile(base + ".ttf", o.ttf.data(), o.ttf.size()); writeFile(base + ".fnt", o.fnt.data(), o.fnt.size()); savePNG(base + ".png", o.sheet); return o; }
static FontOut buildFont(int con, int idx, const string& base) { return writeFont(getFont(con, idx), base); }
