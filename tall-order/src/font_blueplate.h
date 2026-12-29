// font_blueplate.h - "Blue Plate", an original typeface for this game, after the fat round letters on 1970s diner menus.
// Capitals only: small letters print as capitals. Every glyph is a skeleton drawn with a fat, nearly round felt pen.
// Points are two characters, x then y, base 36. Capitals run from y 0 (top) to y c (the line).
// The first and last point of a stroke and any point marked '!' lie on the line; the others only pull it into a curve. '*' closes a stroke.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef BLUEPLATE[] = {
    {'A',"0c!0500a0!a5ac 08a8"},{'B',"000c 00!408086!4606 46a6ac!5c0c"},{'C',"9390000c9c99"},{'D',"000c 00!30a0ac!3c0c"},{'E',"9290000656 56060c9c9a"},{'F',"90!4000!050c 0676"},
    {'G',"9390000c9c!9757"},{'H',"000c 909c 0696"},{'I',"000c"},{'J',"70!777c0c08"},{'K',"000c 9007 359c"},{'L',"00!070c!5c8c"},
    {'M',"000c 052060!666c 667080!c0c6!cc"},{'N',"000c 052090!969c"},{'O',"00a0ac0c*"},{'P',"000c 00!409097!4707"},{'Q',"00a0ac0c* 68be"},{'R',"000c 00!409096!4606 46868c!9c"},
    {'S',"92900006969c0c0a"},{'T',"00a0 505c"},{'U',"00!060c9c!9690"},{'V',"00!014c5c!9190"},{'W',"00!060c6c!6662 66!6ccc!c6c0"},{'X',"009c 900c"},{'Y',"000696!90 555c"},{'Z',"00!90!0c9c"},
    {'0',"00909c0c*"},{'1',"02!303c"},{'2',"03009086!0c9c"},{'3',"0200908636 36a6ac0c0a"},{'4',"60!0898 707c"},{'5',"80!10!0504a4ac0c0a"},{'6',"8000!08 05959c0c*"},{'7',"00!90363c"},{'8',"10808616* 06969c0c*"},{'9',"00909707* 949c1c"},
    {'.',"0b0c"},{',',"1b0e"},{':',"0405 0b0c"},{'!',"0007 0b0c"},{'?',"0200808636 3638 3b3c"},{'-',"0757"},{'+',"0666 3339"},{'/',"600d"},{'%',"00404505* 57979c5c* 801c"},{'(',"30000e3e"},{')',"00303e0e"},{'\'',"0003"},{'"',"0003 3033"},{'=',"0565 0969"},
    {'&',"9c!21206064060c7c87"},{'$',"84820207979c0c0a 505e"},{'>',"03!680d"},{'<',"63!086d"},{'*',"3137 0264 0466"},{'#',"304c 708c 0494 1898"},
};

struct Font {
    static const int CW = 88, CH = 92, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.5f, OX = 2.4f, OY = 2.6f, RNG = 1.6f, GAP = 1.05f, PX = 1.5f, PY = 1.25f;
    float adv[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; };
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static int up(char c) { int g = (u8)c & 127; return g >= 'a' && g <= 'z' ? g - 32 : g; }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 4.6f;
        for (const GlyphDef& g : BLUEPLATE) {
            std::vector<Seg> segs; float mn = 99, mx = -99; const char* s = g.s;
            while (*s) {
                std::vector<P2> p, o; std::vector<bool> on; bool closed = false; while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool l = *s == '!'; if (l) s++; P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); on.push_back(l); } while (*s == ' ') s++;
                int n = (int)p.size(); if (!closed) on[0] = on[n - 1] = true; auto lp = [](P2 a, P2 b, float t) { P2 m = { lerpf(a.x, b.x, t), lerpf(a.y, b.y, t) }; return m; };
                for (int i = 0; i < n; i++) { if (on[i]) { o.push_back(p[i]); continue; } int a = (i + n - 1) % n, c = (i + 1) % n; P2 s0 = on[a] ? p[a] : lp(p[a], p[i], 0.5f), s1 = on[c] ? p[c] : lp(p[i], p[c], 0.5f), h0 = lp(s0, p[i], 0.68f), h1 = lp(s1, p[i], 0.68f); for (int k = 0; k <= 12; k++) { float t = k / 12.0f; P2 x = lp(s0, h0, t), y = lp(h0, h1, t), z = lp(h1, s1, t); o.push_back(lp(lp(x, y, t), lp(y, z, t), t)); } }
                if (closed) o.push_back(o[0]); for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1] }; segs.push_back(q); } for (P2 q : o) { mn = tmin(mn, q.x - PX); mx = tmax(mx, q.x + PX); }
            }
            adv[g.ch] = mx - mn + GAP; int cx = (g.ch - 32) % COLS * CW, cy = (g.ch - 32) / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { float X = ((x + 0.5f) / U - OX + mn) / PX, Y = ((y + 0.5f) / U - OY) / PY, best = 99; for (const Seg& q : segs) { float ax = q.a.x / PX, ay = q.a.y / PY, dx = q.b.x / PX - ax, dy = q.b.y / PY - ay, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - ax) * dx + (Y - ay) * dy) / l, 0, 1) : 0, ex = X - ax - dx * t, ey = Y - ay - dy * t; best = tmin(best, sqrtf(ex * ex + ey * ey)); } px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + (1 - best) * 1.35f / (2 * RNG), 0, 1) * 255 + 0.5f); }
        }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[up(*s)]; return tmax(0.0f, w - GAP) * unit(size); }
};
