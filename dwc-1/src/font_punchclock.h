// font_punchclock.h - "Punch Clock", an original typeface for this game, after stencilled crates and the stamp of a time clock.
// Capitals only: small letters print as capitals. Straight strokes and cut corners, drawn with a square pen.
// Points are two characters, x then y, base 36. Capitals run from y 0 (top) to y c (the line). '*' closes a stroke.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef PUNCHCLOCK[] = {
    {'A',"0c033070737c 0878"},{'B',"000c5c7a785606 5674725000"},{'C',"725020020a2c5c7a"},{'D',"000c4c79734000"},{'E',"70000c7c 0656"},{'F',"70000c 0656"},
    {'G',"725020020a2c5c7a7646"},{'H',"000c 707c 0676"},{'I',"0040 202c 0c4c"},{'J',"70 2070 606a4c1c0a09"},{'K',"000c 700636 367c"},{'L',"000c6c"},
    {'M',"0c0046808c"},{'N',"0c007c70"},{'O',"2050727a5c2c0a02*"},{'P',"0c005072755707"},{'Q',"2050727a5c2c0a02* 487d"},{'R',"0c005072745606 367c"},
    {'S',"7250200204265678" "7a5c2c0a"},{'T',"0080 404c"},{'U',"000a2c5c7a70"},{'V',"00074c8780"},{'W',"002c456c80"},{'X',"007c 700c"},{'Y',"004680 464c"},{'Z',"00700c7c"},
    {'0',"2050727a5c2c0a02* 6218"},{'1',"02202c 0c4c"},{'2',"0220507274" "0c7c"},{'3',"02205072745636 56787a5c2c0a"},{'4',"5c500878"},{'5',"70000555777a5c2c0a"},{'6',"725020020a2c5c7a775505"},{'7',"00702c"},{'8',"20507274562604" "02* 26080a2c5c7a7856"},{'9',"0a2c5c7a72502002052777"},
    {'.',"0b0c1c1b*"},{',',"1b0e"},{':',"0405 0b0c"},{'!',"0007 0b0c"},{'?',"022050727446 48 4b4c"},{'-',"0646"},{'+',"0666 3339"},{'/',"600d"},{'%',"00303303* 59898c5c* 800c"},{'_',"0c6c"},{'(',"2002" "0b2d"},{')',"00222b0d"},{'\'',"0003"},{'"',"0003 3033"},{'=',"0454 0858"},
    {'&',"7c1412305254080a2c4c78"},{'$',"72502002042656787a5c2c0a 404c"},{'>',"0246 460a"},{'<',"4206 064a"},{'*',"3137 0266 0662"},{'#',"202c 505c 0474 0878"},
};

struct Font {
    static const int CW = 80, CH = 92, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.5f, OX = 2.4f, OY = 2.6f, RNG = 1.6f, GAP = 1.7f, PEN = .92f;
    struct P2 { float x, y; }; struct Seg { P2 a, b; bool ja, jb; }; struct Glyph { std::vector<Seg> seg; float x0 = 0, adv = 0; } gl[128]; float adv[128]; std::vector<u8> px;
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static int up(char c) { int g = (u8)c & 127; return g >= 'a' && g <= 'z' ? g - 32 : g; }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = gl[' '].adv = 4.6f;
        for (const GlyphDef& g : PUNCHCLOCK) {
            Glyph& G = gl[g.ch]; G.seg.clear(); float mn = 99, mx = -99; const char* s = g.s;
            while (*s) { std::vector<P2> p; bool closed = false; while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); } while (*s == ' ') s++; if (closed) p.push_back(p[0]); if (p.size() == 1) p.push_back(p[0]); for (size_t i = 0; i + 1 < p.size(); i++) { Seg q = { p[i], p[i + 1], closed || i > 0, closed || i + 2 < p.size() }; G.seg.push_back(q); } for (P2 q : p) { mn = tmin(mn, q.x - PEN); mx = tmax(mx, q.x + PEN); } }
            G.x0 = mn; adv[g.ch] = G.adv = mx - mn + GAP; int cx = (g.ch - 32) % COLS * CW, cy = (g.ch - 32) / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {   // distance to the nearest stroke, measured with a square pen along it
                float X = (x + 0.5f) / U - OX + mn, Y = (y + 0.5f) / U - OY, best = 99; for (const Seg& q : G.seg) { float dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l = sqrtf(dx * dx + dy * dy), ux = l > 1e-6f ? dx / l : 1, uy = l > 1e-6f ? dy / l : 0, a = (X - q.a.x) * ux + (Y - q.a.y) * uy, c = fabsf(-(X - q.a.x) * uy + (Y - q.a.y) * ux), over = tmax(-a, a - l); bool joint = -a > a - l ? q.ja : q.jb; best = tmin(best, joint && over > 0 ? sqrtf(c * c + over * over) : tmax(c, over)); } px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + (PEN - best) / (2 * RNG), 0, 1) * 255 + 0.5f); }
        }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[up(*s)]; return tmax(0.0f, w - GAP) * unit(size); }
};
