// font_backline.h - "Backline", an original typeface for this program, after the lettering that engraving machines cut into
// console panels: one round-ended stroke of even width. Every glyph is a few pen strokes given as grid points (two hex digits
// each: x, then y). A '~' before a point rounds that corner; a trailing '*' closes the stroke. Capitals run from y 0 to y a,
// small letters from y 4, tails to y d. The strokes are baked into a distance-field atlas at startup.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef BACKLINE[] = {
    {'A',"0a306a 1757"},{'B',"000a 00~50~5505 05~65~6a0a"},{'C',"62~60~00~0a~6a68"},{'D',"000a 00~60~6a0a"},{'E',"60000a6a 0555"},{'F',"60000a 0555"},{'G',"62~60~00~0a~6a6535"},{'H',"000a 606a 0565"},
    {'I',"000a"},{'J',"40~4a~0a07"},{'K',"000a 6005 246a"},{'L',"000a5a"},{'M',"0a0047808a"},{'N',"0a006a60"},{'O',"~00~60~6a~0a*"},{'P',"0a00~60~6505"},{'Q',"~00~60~6a~0a* 477c"},{'R',"0a00~60~6505 356a"},
    {'S',"61~60~00~05~65~6a~0a09"},{'T',"0060 303a"},{'U',"00~0a~6a60"},{'V',"003a60"},{'W',"002a426a80"},{'X',"006a 600a"},{'Y',"003560 353a"},{'Z',"00600a6a"},
    {'a',"~04~54~5a~0a* 545a"},{'b',"000a ~04~54~5a~0a*"},{'c',"55~54~04~0a~5a59"},{'d',"505a ~04~54~5a~0a*"},{'e',"0757~54~04~0a~5a59"},{'f',"40~202a 0444"},{'g',"~04~54~5a~0a* 54~5d~0d0c"},{'h',"000a 07~04~545a"},{'i',"040a 0101"},{'j',"24~2d0d 2121"},
    {'k',"000a 4407 165a"},{'l',"000a"},{'m',"040a 07~04~444a 47~44~848a"},{'n',"040a 07~04~545a"},{'o',"~04~54~5a~0a*"},{'p',"040d ~04~54~5a~0a*"},{'q',"545d ~04~54~5a~0a*"},{'r',"040a 08~0434"},{'s',"55~54~04~07~57~5a~0a09"},{'t',"11~1a4a 0444"},
    {'u',"04~0a~5a54 545a"},{'v',"042a44"},{'w',"042a456a84"},{'x',"045a 540a"},{'y',"04~0a~5a54 54~5d~0d0c"},{'z',"04540a5a"},
    {'0',"~00~50~5a~0a*"},{'1',"02202a"},{'2',"02~00~50~540a5a"},{'3',"01~00~50~5525 25~55~5a~0a09"},{'4',"4a400757"},{'5',"500004~54~5a~0a09"},{'6',"51~50~00~0a~5a~5505"},{'7',"00502a"},{'8',"~00~50~55~05* ~05~55~5a~0a*"},{'9',"55~05~00~50~5a~0a09"},
    {'.',"0a0a"},{',',"1a0c"},{':',"0505 0a0a"},{'!',"0007 0a0a"},{'?',"01~00~50~55~2527 2a2a"},{'-',"0646"},{'+',"0646 2428"},{'\\',"005b"},{';',"1515 1a0c"},{'/',"0b50"},{'%',"0a70 ~00~20~23~03* ~57~77~7a~5a*"},{'(',"20~03~072a"},{')',"00~23~270a"},{'\'',"0002"},{'"',"0002 2022"},{'=',"0444 0848"},{'_',"0b5b"},
    {'#',"202a 505a 0373 0777"},{'&',"6a~11~40~4504~0a~5a67"},{'<',"42064a"},{'>',"02460a"},{'*',"2329 0448 4408"},{'[',"20000a2a"},{']',"00202a0a"},
};

struct Font {
    static const int CW = 72, CH = 96, COLS = 16, ROWS = 8, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 5, OX = 2.6f, OY = 2.8f, RNG = 2.4f, CAP = 10;
    float adv[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; };
    static int hexv(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    void bake() {
        px.assign(AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 4.0f;
        for (const GlyphDef& g : BACKLINE) {
            std::vector<Seg> segs; float mx = 0; const char* s = g.s;
            while (*s) {
                std::vector<P2> p; std::vector<bool> rnd; bool closed = false; while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool r = *s == '~'; if (r) s++; P2 q = { (float)hexv(s[0]), (float)hexv(s[1]) }; s += 2; p.push_back(q); rnd.push_back(r); mx = tmax(mx, q.x); } while (*s == ' ') s++;
                int n = (int)p.size(); std::vector<P2> o; for (int i = 0; i < n; i++) {
                    if ((!closed && (i == 0 || i == n - 1)) || !rnd[i]) { o.push_back(p[i]); continue; } P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n]; float la = hypotf(a.x - b.x, a.y - b.y), lc = hypotf(c.x - b.x, c.y - b.y), r = tmin(3.0f, tmin(la, lc) * 0.5f); P2 s0 = { b.x + (a.x - b.x) / la * r, b.y + (a.y - b.y) / la * r }, s1 = { b.x + (c.x - b.x) / lc * r, b.y + (c.y - b.y) / lc * r };
                    for (int k = 0; k <= 8; k++) { float t = k / 8.0f, u = 1 - t; const float h = 0.552f; P2 h0 = { lerpf(s0.x, b.x, h), lerpf(s0.y, b.y, h) }, h1 = { lerpf(s1.x, b.x, h), lerpf(s1.y, b.y, h) }; P2 q = { u * u * u * s0.x + 3 * u * u * t * h0.x + 3 * u * t * t * h1.x + t * t * t * s1.x, u * u * u * s0.y + 3 * u * u * t * h0.y + 3 * u * t * t * h1.y + t * t * t * s1.y }; o.push_back(q); } }
                if (closed) { P2 f = o[0]; o.push_back(f); } if (o.size() == 1) { P2 f = o[0]; o.push_back(f); } for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1] }; segs.push_back(q); }
            }
            adv[g.ch] = mx + 2.6f; int cx = g.ch % COLS * CW, cy = g.ch / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float X = (x + 0.5f) / U - OX, Y = (y + 0.5f) / U - OY, d = 1e9f; for (const Seg& q : segs) { float dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - q.a.x) * dx + (Y - q.a.y) * dy) / l, 0, 1) : 0, ex = X - q.a.x - dx * t, ey = Y - q.a.y - dy * t; d = tmin(d, ex * ex + ey * ey); } px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(1 - sqrtf(d) / RNG, 0, 1) * 255 + 0.5f); }
        }
    }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[(u8)*s & 127]; return tmax(0.0f, w - 2.6f) * size / CAP; }
};
