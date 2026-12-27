// font_showcard.h - "Showcard", an original typeface for this game, after the hand-painted price signs in supermarket windows.
// Every glyph is a skeleton painted with a flat brush held at an angle.
// Points are two characters, x then y, base 36. Capitals run from y 0 to y c, small letters start at y 4, tails end at y g.
// The first and last point of a stroke and any point marked '!' lie on the line; the others only pull it into a curve.
// A trailing '*' closes the stroke.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef SHOWCARD[] = {
    {'A',"0c!50ac 2888"},{'B',"000c 00!408086!4606 46a6ac!4c0c"},{'C',"a3a0!50000c!5caca9"},{'D',"000c 00!30a0ac!3c0c"},{'E',"90!00!0c9c 0676"},{'F',"90!000c 0676"},
    {'G',"a3a0!50000c!5cac!a767"},{'H',"000c 909c 0696"},{'I',"000c"},{'J',"70!797c0c09"},{'K',"000c 8007 348c"},{'L',"00!0c8c"},
    {'M',"0c!00!58!a0ac"},{'N',"0c!00!9c90"},{'O',"00a0ac0c*"},{'P',"000c 00!409097!4707"},{'Q',"00a0ac0c* 68bd"},{'R',"000c 00!409097!4707 479c"},
    {'S',"93900006969c0c09"},{'T',"00a0 505c"},{'U',"00!070c9c!9790"},{'V',"00!5ca0"},{'W',"00!3c!72!bce0"},{'X',"009c 900c"},{'Y',"00!56a0 565c"},{'Z',"00!90!0c9c"},
    {'a',"04747c0c* 747c"},{'b',"000c 04747c0c*"},{'c',"7674!44040c!4c7c7a"},{'d',"04747c0c* 707c"},{'e',"0878 7874040c7c7a"},{'f',"6020!242c 0454"},{'g',"04747c0c* 74!7d7g0g0e"},{'h',"000c 070474!787c"},
    {'i',"040c 0001"},{'j',"24!2d2g0g 2021"},{'k',"000c 6409 276c"},{'l',"000c"},{'m',"040c 070464!686c 6764c4!c8cc"},{'n',"040c 070474!787c"},{'o',"04747c0c*"},{'p',"040g 04747c0c*"},{'q',"04747c0c* 747g"},
    {'r',"040c 07045455"},{'s',"66640408686c0c0a"},{'t',"20!282c6c 0464"},{'u',"04!080c7c!7874 747c"},{'v',"04!3c74"},{'w',"04!2c!56!8ca4"},{'x',"047c 740c"},{'y',"043c 741g"},{'z',"04!74!0c7c"},
    {'0',"00808c0c*"},{'1',"03!404c"},{'2',"03008086!0c8c"},{'3',"0200808636 36969c0c0a"},{'4',"60!0999 606c"},{'5',"80!10!0504949c0c0a"},{'6',"7000!08 05858c0c*"},{'7',"00!803c"},{'8',"10707616* 06868c0c*"},{'9',"00808707* 848c1c"},
    {'.',"0b0c"},{',',"1b0e"},{':',"0506 0b0c"},{';',"1516 1b0e"},{'!',"0007 0b0c"},{'?',"0200707636 3638 3b3c"},{'-',"0858"},{'+',"0666 3339"},{'/',"600d"},{'%',"00404505* 57979c5c* 801c"},{'(',"30000e3e"},{')',"00303e0e"},{'\'',"0003"},{'"',"0003 3033"},{'=',"0565 0969"},
    {'&',"9c!21206064060c7c87"},{'$',"84820207979c0c0a 505e"},{'>',"03!680d"},{'<',"63!086d"},{'#',"304c 708c 0494 1898"},{'*',"3137 0264 0466"},{127,"07!3b91"},{'~',"038b 830b"},
};

struct Font {
    static const int CW = 88, CH = 92, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.5f, OX = 2.0f, OY = 2.4f, RNG = 1.6f, GAP = 1.0f;
    float adv[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; };
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (int i = 0; i < 128; i++) adv[i] = 0; adv[' '] = 4.6f; const float rx = 1.22f, ry = 0.74f, ca = cosf(-0.62f), sa = sinf(-0.62f), ex_ = sqrtf(rx * rx * ca * ca + ry * ry * sa * sa);
        for (const GlyphDef& g : SHOWCARD) {
            std::vector<Seg> segs; float mn = 99, mx = -99; const char* s = g.s;
            while (*s) {
                std::vector<P2> p; std::vector<bool> on; bool closed = false; while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool o = *s == '!'; if (o) s++; P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); on.push_back(o); } while (*s == ' ') s++;
                int n = (int)p.size(); if (!closed) on[0] = on[n - 1] = true; std::vector<P2> o; auto mid = [](P2 a, P2 b) { P2 m = { (a.x + b.x) / 2, (a.y + b.y) / 2 }; return m; };
                for (int i = 0; i < n; i++) { if (on[i]) { o.push_back(p[i]); continue; } int a = (i + n - 1) % n, c = (i + 1) % n; P2 s0 = on[a] ? p[a] : mid(p[a], p[i]), s1 = on[c] ? p[c] : mid(p[i], p[c]); const float h = 0.64f; P2 h0 = { lerpf(s0.x, p[i].x, h), lerpf(s0.y, p[i].y, h) }, h1 = { lerpf(s1.x, p[i].x, h), lerpf(s1.y, p[i].y, h) };
                    for (int k = 0; k <= 10; k++) { float t = k / 10.0f, u = 1 - t; P2 q = { u * u * u * s0.x + 3 * u * u * t * h0.x + 3 * u * t * t * h1.x + t * t * t * s1.x, u * u * u * s0.y + 3 * u * u * t * h0.y + 3 * u * t * t * h1.y + t * t * t * s1.y }; o.push_back(q); } }
                if (closed) o.push_back(o[0]); for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1] }; segs.push_back(q); } for (P2 q : o) { mn = tmin(mn, q.x - ex_); mx = tmax(mx, q.x + ex_); }
            }
            adv[g.ch] = mx - mn + GAP; int cx = (g.ch - 32) % COLS * CW, cy = (g.ch - 32) / COLS * CH; auto rot = [&](P2 q) { P2 z = { (q.x * ca + q.y * sa) / rx, (-q.x * sa + q.y * ca) / ry }; return z; };
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { P2 at = { (x + 0.5f) / U - OX + mn, (y + 0.5f) / U - OY }, P = rot(at); float best = -9;
                for (const Seg& q : segs) { P2 a = rot(q.a), b = rot(q.b); float dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy, qx = P.x - a.x, qy = P.y - a.y, t = l > 1e-9f ? clampf((qx * dx + qy * dy) / l, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t, d = sqrtf(ex * ex + ey * ey), v; if (d < 1e-3f) v = ry; else v = (1 - d) / (sqrtf(ex * ex / (rx * rx) + ey * ey / (ry * ry)) / d); best = tmax(best, v); }
                px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + best / (2 * RNG), 0, 1) * 255 + 0.5f); }
        }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[(u8)*s & 127]; return tmax(0.0f, w - GAP) * unit(size); }
};
