// font.h - "Sag", an original font. Every letter is a few strokes of thick goo that have started to slide down:
// thin at the top, fat at the bottom. Lowercase only. Baked into a distance field at startup.
#pragma once
#include "base.h"
struct Glyph { char c; float w; const char* s; };   // L x0 y0 x1 y1 | A cx cy rx ry from to (degrees) | D x y (dot)
static const Glyph GLYPHS[] = {
 {'a',4.0f,"A 1.9 2.1 1.7 2 0 360 L 3.6 4.1 3.6 .2"},{'b',4.0f,"L .3 7 .3 .2 A 2 2.1 1.7 2 0 360"},{'c',3.7f,"A 2 2.1 1.8 2 48 312"},{'d',4.0f,"A 1.9 2.1 1.7 2 0 360 L 3.6 7 3.6 .2"},{'e',4.0f,"A 2 2.1 1.8 2 0 315 L .3 2.1 3.7 2.1"},
 {'f',2.7f,"A 2 5.6 1.2 1.3 65 180 L .8 5.6 .8 .1 L 0 4 2.2 4"},{'g',4.0f,"A 1.9 2.1 1.7 2 0 360 L 3.6 4.1 3.6 -.8 A 1.9 -.8 1.7 1.4 205 360"},{'h',3.8f,"L .3 7 .3 .1 A 1.9 2.5 1.6 1.6 0 180 L 3.5 2.5 3.5 .1"},{'i',1.0f,"L .5 4 .5 .1 D .5 6.1"},{'j',1.8f,"L 1.3 4 1.3 -.8 A .2 -.8 1.1 1.3 270 360 D 1.3 6.1"},
 {'k',3.4f,"L .3 7 .3 .1 L 3 4.1 .4 1.8 L 1.4 2.6 3.2 .1"},{'l',1.6f,"L .4 7 .4 1.2 A 1.4 1.2 1 1.1 180 275"},{'m',6.3f,"L .3 4.1 .3 .1 A 1.7 2.7 1.4 1.4 0 180 L 3.1 2.7 3.1 .1 A 4.5 2.7 1.4 1.4 0 180 L 5.9 2.7 5.9 .1"},{'n',3.8f,"L .3 4.1 .3 .1 A 1.9 2.5 1.6 1.6 0 180 L 3.5 2.5 3.5 .1"},{'o',4.0f,"A 2 2.1 1.8 2 0 360"},
 {'p',4.0f,"L .3 4.1 .3 -2.2 A 2 2.1 1.7 2 0 360"},{'q',4.0f,"A 1.9 2.1 1.7 2 0 360 L 3.6 4.1 3.6 -2.2"},{'r',2.7f,"L .3 4.1 .3 .1 A 1.9 2.4 1.6 1.7 65 180"},{'s',3.2f,"A 1.6 3.1 1.25 1 40 270 A 1.6 1.1 1.35 1 -145 90"},{'t',2.4f,"L 1 6 1 1.2 A 2 1.2 1 1.1 180 285 L 0 4 2.2 4"},
 {'u',3.8f,"L .3 4.1 .3 1.7 A 1.9 1.7 1.6 1.6 180 360 L 3.5 4.1 3.5 .1"},{'v',3.7f,"L .2 4.1 1.85 .1 L 1.85 .1 3.5 4.1"},{'w',5.8f,"L .2 4.1 1.5 .1 L 1.5 .1 2.9 3.6 L 2.9 3.6 4.3 .1 L 4.3 .1 5.6 4.1"},{'x',3.6f,"L .2 4.1 3.4 .1 L 3.4 4.1 .2 .1"},{'y',3.7f,"L .2 4.1 1.9 .4 L 3.5 4.1 1 -2.1"},{'z',3.6f,"L .3 4 3.2 4 L 3.2 4 .3 .2 L .3 .2 3.3 .2"},
 {'0',4.0f,"A 2 3.4 1.8 3.3 0 360"},{'1',2.4f,"L .3 5.5 1.6 6.7 L 1.6 6.7 1.6 .1"},{'2',4.0f,"A 1.9 5 1.7 1.7 -22 165 L 3.5 4.4 .3 .2 L .3 .2 3.7 .2"},{'3',3.8f,"A 1.7 5.1 1.5 1.5 -90 150 A 1.7 1.8 1.75 1.7 -150 90"},{'4',4.0f,"L 2.8 .1 2.8 6.7 L 2.8 6.7 .2 2.2 L .2 2.2 3.8 2.2"},
 {'5',3.9f,"L 3.3 6.6 .7 6.6 L .7 6.6 .5 3.7 A 1.8 2.1 1.8 2 -150 128"},{'6',3.9f,"A 1.9 2 1.65 1.9 0 360 A 3.6 2.4 3.35 4.2 115 180"},{'7',3.8f,"L .3 6.6 3.6 6.6 L 3.6 6.6 1.4 .1"},{'8',3.8f,"A 1.9 5.1 1.4 1.5 0 360 A 1.9 1.8 1.7 1.7 0 360"},{'9',3.9f,"A 1.9 4.7 1.7 1.9 0 360 A .3 4.4 3.3 4.3 -65 0"},
 {'.',.9f,"D .45 .3"},{',',1.0f,"L .6 .4 .2 -.9"},{'\'',.9f,"L .45 7 .45 5.6"},{'-',2.8f,"L .4 2.3 2.3 2.3"},{'/',3.0f,"L .2 -.6 2.7 7"},{'!',1.0f,"L .5 7 .5 2.4 D .5 .3"},{'?',3.6f,"A 1.7 5.2 1.5 1.6 -60 165 L 2.3 3.7 1.7 2.4 D 1.7 .3"},{':',.9f,"D .45 .5 D .45 3.4"},{'+',3.4f,"L .3 2.4 3.1 2.4 L 1.7 3.8 1.7 1"},{'(',1.8f,"A 2.4 3 1.9 4.2 125 235"},{')',1.8f,"A -.6 3 1.9 4.2 -55 55"},{' ',2.0f,""} };
struct Font {
    static const int CW = 72, CH = 88, W = CW * 16, H = CH * 4; std::vector<u8> px; int map[256];
    static constexpr float U = 7.4f, OX = 11, BY = 63;   // pixels per unit, origin in a cell
    void bake() {
        px.assign(W * H, 0); for (int& m : map) m = -1; int n = 0;
        for (const Glyph& g : GLYPHS) { int id = n++; map[(u8)g.c] = id; struct S { float x0, y0, x1, y1; }; std::vector<S> sg; const char* p = g.s; auto num = [&]() { char* e; float v = strtof(p, &e); p = e; return v; };
            while (*p) { if (*p == ' ') { p++; continue; } char k = *p++; if (k == 'L') { S s; s.x0 = num(); s.y0 = num(); s.x1 = num(); s.y1 = num(); sg.push_back(s); } else if (k == 'D') { float x = num(), y = num(); S s = { x, y, x + 0.001f, y }; sg.push_back(s); sg.push_back(s); }
                else if (k == 'A') { float cx = num(), cy = num(), rx = num(), ry = num(), a = num() * PI / 180, b = num() * PI / 180; for (int i = 0; i < 28; i++) { float t = a + (b - a) * i / 28, u = a + (b - a) * (i + 1) / 28; S s = { cx + rx * cosf(t), cy + ry * sinf(t), cx + rx * cosf(u), cy + ry * sinf(u) }; sg.push_back(s); } } }
            for (int y = 0; y < CH && !sg.empty(); y++) for (int x = 0; x < CW; x++) { vec2 q = V2((x + 0.5f - OX) / U, (BY - y - 0.5f) / U); float d = 9; for (S& s : sg) { vec2 a = V2(s.x0, s.y0), e = V2(s.x1, s.y1) - a, r = q - a; float t = clampf(dot(r, e) / tmax(dot(e, e), 1e-9f), 0, 1); float cy = a.y + e.y * t, fat = 0.40f + 0.24f * (1 - clampf(cy / 4.5f, 0, 1)); d = tmin(d, len(r - e * t) - fat); }
                px[((id / 16) * CH + y) * W + (id % 16) * CW + x] = (u8)clampf(127.5f - d * 110, 0, 255); } }
    }
    float width(const char* s, float h) const { float w = 0; for (; *s; s++) { int g = map[(u8)*s]; if (g >= 0) w += GLYPHS[g].w + 1.15f; } return w * h / 7; }
};
