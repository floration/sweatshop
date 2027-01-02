// font.h - "Tare", an original typeface for this game, after the letters routed into scales and machine plates: one round-ended
// cutter, open curves, capitals only (small letters print as capitals). A point is two characters, x then y, base 36; capitals
// run from y 0 (top) to y c (the line). A stroke starting with ~ is a curve through its points, one ending in * is closed.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef TARE[] = {
    {'A',"0c508c? 2777"},{'B',"40000c4c 0646 ~4061736546 ~467789 7b4c"},{'C',"~83714012061a4c7b89"},{'D',"30000c3c ~306184888 63c"},{'E',"70000c7c 0656"},{'F',"70000c 0656"},
    {'G',"~83714012061a4c7b8987 8757"},{'H',"000c 808c 0686"},{'I',"000c"},{'J',"~6063666 95b3c1b09"},{'K',"000c 7007 357c"},{'L',"000c6c"},
    {'M',"0c005890ac?"},{'N',"0c008c80"},{'O',"~4072867a4c1a0612*"},{'P',"0c0040 ~406173664 7 4707"},{'Q',"~4072867a4c1a0612* 598d"},{'R',"0c0040 ~4061736647 4707 377c"},
    {'S',"~8271401103154677899b4c1b0a"},{'T',"0080 404c"},{'U',"~0004081b4c7b888480"},{'V',"004c80"},{'W',"003c528cb0?"},{'X',"007c 700c"},{'Y',"004680 464c"},{'Z',"00800c8c"},
    {'.',"0c0c"},{',',"1c0e"},{':',"0505 0c0c"},{'!',"0008 0c0c"},{'?',"~0311407183664648 4c4c"},{'-',"0656"},{'+',"0686 428a"},{'/',"700d"},{'%',"~20314223120 1* ~7a8b9c7c6b* 901c"},{'(',"~201306193c"},{')',"~002326190c"},{'\'',"0003"},{'"',"0003 3033"},{'=',"0464 0868"},
    {'&',"8c2312204153 0a"},{'$',"~8371411204466779 4b"},{'#',"302c 705c 0484 0888"},
};
// letters whose shape is easier to say in numbers than in the code above
struct GlyphNum { int ch; const char* s; };   // strokes split by ; points x,y split by space; a leading ~ means curve, a trailing * closed
static const GlyphNum TARE2[] = {
    {'A',"0,12 4.5,0 9,12;1.6,8 7.4,8"},{'B',"4,0 0,0 0,12 4.4,12;0,5.8 4,5.8;~4,0 6.4,.8 7.2,2.9 6.4,5 4,5.8;~4,5.8 7,6.6 8,8.9 7,11.2 4.4,12"},{'D',"3.2,0 0,0 0,12 3.2,12;~3.2,0 6.4,1.2 8.2,4 8.2,8 6.4,10.8 3.2,12"},{'J',"~6,0 6,4 6,8 5.4,10.8 3,12 .8,10.9 0,8.8"},
    {'M',"0,12 0,0 5,8 10,0 10,12"},{'P',"0,12 0,0 4.4,0;~4.4,0 7,1 8,3.4 7,5.8 4.4,6.8;4.4,6.8 0,6.8"},{'R',"0,12 0,0 4.4,0;~4.4,0 7,1 8,3.3 7,5.6 4.4,6.6;4.4,6.6 0,6.6;4,6.6 8,12"},{'S',"~7.6,2.2 6.4,.6 4,0 1.4,.8 .5,3 1.5,5 4,5.9 6.8,7 7.9,9 6.8,11.2 4,12 1.3,11.3 0,9.6"},{'W',"0,0 3,12 6,2.5 9,12 12,0"},
    {'N',"0,12 0,0 8,12 8,0"},{'V',"0,0 4.5,12 9,0"},{'K',"0,0 0,12;7.4,0 0,7.2;3,4.6 7.8,12"},{'X',"0,0 7.6,12;7.6,0 0,12"},{'Y',"0,0 4.2,6.2 8.4,0;4.2,6.2 4.2,12"},
    {'0',"~4,0 6.9,1.6 8,6 6.9,10.4 4,12 1.1,10.4 0,6 1.1,1.6*"},{'1',"1,2.6 4,0 4,12"},{'2',"~.3,3 1.5,.8 4,0 6.7,.9 7.6,3.2 6.6,5.6 3.6,8.6 0,12;0,12 8,12"},{'3',"~.6,1.8 2,.4 4,0 6.5,.8 7.3,2.9 6.4,5 4,5.7;4,5.7 2.6,5.7;~4,5.7 6.9,6.6 7.9,8.9 6.8,11.2 4,12 1.5,11.4 0,9.8"},{'4',"6,12 6,0 0,8.6 8.4,8.6"},
    {'5',"7.2,0 1.2,0 .6,5.6;~.6,5.6 2.2,4.7 4,4.5 6.8,5.4 8,8.1 6.8,11 4,12 1.5,11.4 0,9.9"},{'6',"~7,1.2 4.8,0 2.2,1.4 .4,4.6 0,8 1,11 4,12 7,11 8,8.3 7,5.7 4.2,4.7 1.4,5.7 0,8"},{'7',"0,0 8,0 3,12"},{'8',"~4,0 6.5,.8 7.3,2.9 6.5,5 4,5.7 1.5,5 .7,2.9 1.5,.8*;~4,5.7 7,6.6 8,8.9 7,11.2 4,12 1,11.2 0,8.9 1,6.6*"},{'9',"~1,10.8 3.2,12 5.8,10.6 7.6,7.4 8,4 7,1 4,0 1,1 0,3.7 1,6.3 3.8,7.3 6.6,6.3 8,4"},
    {'&',"~8,12 2,4.5 1.2,2.4 2.2,.5 4,0 5.6,.7 6,2.5 4.6,4.6 1.4,6.8 .2,9 1.2,11.2 3.6,12 6.4,10.6 8,7.4"},{'$',"~7.4,2.8 6.2,1.6 4,1.1 1.5,1.8 .6,3.5 1.5,5.1 4,5.9 6.6,6.8 7.6,8.5 6.6,10.3 4,10.9 1.4,10.3 .2,8.9;4,-.8 4,12.8"},{'%',"~2,0 3.6,1 4,2.8 3.2,4.5 2,5 .6,4.3 0,2.5 .6,.7*;~8,7 9.5,7.8 10,9.5 9.4,11.3 8,12 6.6,11.3 6,9.5 6.6,7.8*;9,0 1,12"},
    {'+',"0,6.4 7,6.4;3.5,2.9 3.5,9.9"},{'.',"0,11.6 .4,11.6"},{':',"0,4.6 .4,4.6;0,11.6 .4,11.6"},
    {'(',"~2.6,-1 .8,2 0,6 .8,10 2.6,13"},{')',"~0,-1 1.8,2 2.6,6 1.8,10 0,13"},{'#',"3,1 2,11;7,1 6,11;.4,4 8.8,4;0,8 8.4,8"},{'>',"0,2 6,6 0,10"},{'<',"6,2 0,6 6,10"},{'*',"3,2 3,8;.4,3.5 5.6,6.5;5.6,3.5 .4,6.5"},
};

struct Font {
    static const int CW = 88, CH = 96, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.7f, OX = 2.4f, OY = 2.8f, RNG = 1.6f, GAP = 2.0f, PEN = .80f;
    struct P2 { float x, y; }; struct Seg { P2 a, b; }; struct Glyph { std::vector<Seg> seg; float x0 = 0, adv = 0; } gl[128]; float adv[128]; std::vector<u8> px;
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static int up(char c) { int g = (u8)c & 127; return g >= 'a' && g <= 'z' ? g - 32 : g; }
    static void stroke(std::vector<Seg>& o, std::vector<P2> p, bool curve, bool closed) {
        if (p.size() == 1) { Seg s = { p[0], p[0] }; o.push_back(s); return; } if (closed) p.push_back(p[0]); int n = (int)p.size(); if (!curve) { for (int i = 0; i + 1 < n; i++) { Seg s = { p[i], p[i + 1] }; o.push_back(s); } return; }
        for (int i = 0; i + 1 < n; i++) { P2 a = i ? p[i - 1] : closed ? p[n - 2] : p[0], b = p[i], c = p[i + 1], d = i + 2 < n ? p[i + 2] : closed ? p[1] : p[n - 1], l = b; for (int k = 1; k <= 7; k++) { float t = k / 7.f, t2 = t * t, t3 = t2 * t; auto f = [&](float A, float B, float C, float D) { return .5f * (2 * B + (C - A) * t + (2 * A - 5 * B + 4 * C - D) * t2 + (3 * B - A - 3 * C + D) * t3); }; P2 q = { f(a.x, b.x, c.x, d.x), f(a.y, b.y, c.y, d.y) }; Seg s = { l, q }; o.push_back(s); l = q; } }
    }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = gl[' '].adv = 5.0f; bool num[128] = {}; for (const GlyphNum& g : TARE2) num[g.ch] = true;
        for (const GlyphDef& g : TARE) { if (num[g.ch]) continue; Glyph& G = gl[g.ch]; G.seg.clear(); const char* s = g.s; while (*s) { bool cu = *s == '~', cl = false; if (cu) s++; std::vector<P2> p; while (*s && *s != ' ') { if (*s == '*') { cl = true; s++; continue; } if (!s[1]) break; P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); } while (*s == ' ') s++; if (!p.empty()) stroke(G.seg, p, cu, cl); } }
        for (const GlyphNum& g : TARE2) { Glyph& G = gl[g.ch]; G.seg.clear(); const char* s = g.s; while (*s) { bool cu = *s == '~', cl = false; if (cu) s++; std::vector<P2> p; while (*s && *s != ';') { if (*s == '*') { cl = true; s++; continue; } if (*s == ' ') { s++; continue; } char* e; P2 q; q.x = strtof(s, &e); s = *e == ',' ? e + 1 : e; q.y = strtof(s, &e); s = e; p.push_back(q); } if (*s == ';') s++; stroke(G.seg, p, cu, cl); } }
        for (int c = 33; c < 127; c++) { Glyph& G = gl[c]; if (G.seg.empty()) continue; float mn = 99, mx = -99; for (Seg& q : G.seg) { mn = tmin(mn, tmin(q.a.x, q.b.x) - PEN); mx = tmax(mx, tmax(q.a.x, q.b.x) + PEN); } G.x0 = mn; adv[c] = G.adv = mx - mn + GAP; int cx = (c - 32) % COLS * CW, cy = (c - 32) / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float X = (x + .5f) / U - OX + mn, Y = (y + .5f) / U - OY, best = 1e9f; for (const Seg& q : G.seg) { float dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - q.a.x) * dx + (Y - q.a.y) * dy) / l, 0, 1) : 0, ex = X - q.a.x - dx * t, ey = Y - q.a.y - dy * t; best = tmin(best, ex * ex + ey * ey); } px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(.5f + (PEN - sqrtf(best)) / (2 * RNG), 0, 1) * 255 + .5f); } }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[up(*s)]; return tmax(0.0f, w - GAP) * unit(size); }
};
