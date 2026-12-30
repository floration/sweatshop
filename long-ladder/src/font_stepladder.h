// font_stepladder.h - "Stepladder", an original typeface for this game. Capitals only: small letters print as capitals.
// Letters stand like an open stepladder: narrow at the top, feet apart at the bottom, with the crossbar low like a rung.
// Points are two characters, x then y, base 36. Capitals run from y 0 (top) to y c (the line).
// The first and last point of a stroke and any point marked '!' lie on the line; the others only pull it into a curve. '*' closes a stroke.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef STEPLADDER[] = {
    {'A',"0c!408c 1878"},{'B',"100c 10!508086!5616 56969c!5c0c"},{'C',"7270000c8c8a"},{'D',"100c 10!40809c!4c0c"},{'E',"7010 100c 0c8c 1666"},{'F',"7010 100c 1767"},
    {'G',"7270000c8c!8757"},{'H',"100c 708c 0787"},{'I',"000c"},{'J',"60!677c0c09"},{'K',"100c 7017 378c"},{'L',"10!0c7c"},
    {'M',"0c!10!57!90!ac"},{'N',"0c!10!8c!80"},{'O',"10709c0c*"},{'P',"100c 10!608087!5717"},{'Q',"10709c0c* 588e"},{'R',"100c 10!608086!5616 468c"},
    {'S',"72700006868c0c0a"},{'T',"0080 404c"},{'U',"10!070c8c!8770"},{'V',"00!4c!80"},{'W',"00!2c!54!8c!a0"},{'X',"108c 700c"},{'Y',"0046 8046 464c"},{'Z',"10!70!0c!8c"},
    {'0',"10607c0c*"},{'1',"03!303c 0c6c"},{'2',"030070760c!7c"},{'3',"0200707626 26868c0c0a"},{'4',"50!0878 606c"},{'5',"70!10!0504848c0c0a"},{'6',"6000!08 05858c0c*"},{'7',"00!70262c"},{'8',"10707616* 06868c0c*"},{'9',"00707707* 747c0c"},
    {'.',"0b0c"},{',',"1b0e"},{':',"0405 0b0c"},{'!',"0007 0b0c"},{'?',"0200707626 2628 2b2c"},{'-',"0757"},{'+',"0666 3339"},{'/',"600d"},{'(',"30000e3e"},{')',"00303e0e"},{'\'',"0003"},{'"',"0003 3033"},{'=',"0565 0969"},{'>',"03!680d"},{'<',"63!086d"},{'*',"3137 0264 0466"},
};

struct Font {
    static const int CW = 88, CH = 92, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.5f, OX = 2.4f, OY = 2.6f, RNG = 1.6f, GAP = 1.45f, PX = 1.12f, PY = 1.12f;
    float adv[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; };
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static int up(char c) { int g = (u8)c & 127; return g >= 'a' && g <= 'z' ? g - 32 : g; }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 5.0f;
        for (const GlyphDef& g : STEPLADDER) {
            std::vector<Seg> segs; float mn = 99, mx = -99; const char* s = g.s;
            while (*s) {
                std::vector<P2> p, o; std::vector<bool> on; bool closed = false; while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool l = *s == '!'; if (l) s++; P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); on.push_back(l); } while (*s == ' ') s++;
                int n = (int)p.size(); if (!closed) on[0] = on[n - 1] = true; auto lp = [](P2 a, P2 b, float t) { P2 m = { lerpf(a.x, b.x, t), lerpf(a.y, b.y, t) }; return m; };
                for (int i = 0; i < n; i++) { if (on[i]) { o.push_back(p[i]); continue; } int a = (i + n - 1) % n, c = (i + 1) % n; P2 s0 = on[a] ? p[a] : lp(p[a], p[i], 0.5f), s1 = on[c] ? p[c] : lp(p[i], p[c], 0.5f), h0 = lp(s0, p[i], 0.72f), h1 = lp(s1, p[i], 0.72f); for (int k = 0; k <= 12; k++) { float t = k / 12.0f; P2 x = lp(s0, h0, t), y = lp(h0, h1, t), z = lp(h1, s1, t); o.push_back(lp(lp(x, y, t), lp(y, z, t), t)); } }
                if (closed) o.push_back(o[0]); for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1] }; segs.push_back(q); } for (P2 q : o) { mn = tmin(mn, q.x - PX); mx = tmax(mx, q.x + PX); }
            }
            adv[g.ch] = mx - mn + GAP; int cx = (g.ch - 32) % COLS * CW, cy = (g.ch - 32) / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float X = ((x + 0.5f) / U - OX + mn) / PX, Y = ((y + 0.5f) / U - OY) / PY, best = 99; for (const Seg& q : segs) { float ax = q.a.x / PX, ay = q.a.y / PY, dx = q.b.x / PX - ax, dy = q.b.y / PY - ay, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - ax) * dx + (Y - ay) * dy) / l, 0, 1) : 0, ex = X - ax - dx * t, ey = Y - ay - dy * t; best = tmin(best, sqrtf(ex * ex + ey * ey)); } px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + (1 - best) * 1.12f / (2 * RNG), 0, 1) * 255 + 0.5f); }
        }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[up(*s)]; return tmax(0.0f, w - GAP) * unit(size); }
};
