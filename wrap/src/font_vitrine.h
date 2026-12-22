// font_vitrine.h - "Vitrine", an original typeface for this game, after the engraved lettering on old museum labels.
// Every glyph is a skeleton drawn with an oval pen that is wide and flat, so upright strokes come out thick and level ones thin.
// Points are two characters, x then y, base 36. Capitals run from y 0 to y c, small letters start at y 4, tails end at y g.
// The first and last point of a stroke and any point marked '!' lie on the line; the others only pull it into a curve.
// A trailing '*' closes the stroke. A leading '~' uses a thin round pen instead.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef VITRINE[] = {
    {'A',"501c 509c 2888 0c2c 8cac"},{'B',"202c 10!60a0a666 2666 66b6bc!6c1c"},{'C',"a3a0!50000c!5caca9"},{'D',"202c 10!50b0bc!5c1c"},{'E',"202c 1090 9093 2676 1c9c 9c99"},{'F',"202c 1090 9093 2676 1c3c"},
    {'G',"a3a0!50000c!5cacaa a7aa 87b7"},{'H',"202c 909c 1030 1c3c 80a0 8cac 2696"},{'I',"202c 1030 1c3c"},{'J',"50!585c1c19 4060"},{'K',"202c 1030 1c3c 9027 459c 80a0 8cac"},{'L',"202c 1030 1c9c 9c99"},
    {'M',"202c c0cc 207b 7bc0 1020 c0d0 1c3c bcdc"},{'N',"202c a0ac 20ac 1020 90b0 1c3c"},{'O',"00a0ac0c*"},{'P',"202c 10!60a0a7!6727 1c3c"},{'Q',"00a0ac0c* 69ad"},{'R',"202c 10!60a0a6!6626 1c3c 56ac 9cbc"},
    {'S',"83800006969c0c09"},{'T',"505c 00a0 0003 a0a3 4c6c"},{'U',"20!282c9c!9890 1030 80a0"},{'V',"105c 5c90 0020 80a0"},{'W',"104c 4c70 70ac acd0 0020 c0e0 6080"},{'X',"109c 901c 0020 80a0 0c2c 8cac"},{'Y',"1056 9056 565c 0020 80a0 4c6c"},{'Z',"1080 801c 1c8c 1013 8c89"},
    {'a',"151464!67!6c 6c8c 67070c6c69"},{'b',"202c 1020 2624848c2c2a"},{'c',"7674!44040c!4c7c7a"},{'d',"707c 6070 7c8c 7674040c7c7a"},{'e',"0878 7874040c7c7a"},{'f',"7270!5030!343c 1464 1c5c"},{'g',"7674040c7c7a 74!7d7g0g0e 7484"},{'h',"202c 1020 1c3c 262484!888c 7c9c"},
    {'i',"242c 1424 1c3c 2021"},{'j',"34!3d3g0g0e 2434 3031"},{'k',"202c 1020 1c3c 7429 488c 6484 7c9c"},{'l',"202c 1020 1c3c"},{'m',"242c 1424 1c3c 262484!888c 8684e4!e8ec 7c9c dcfc"},{'n',"242c 1424 1c3c 262484!888c 7c9c"},{'o',"04747c0c*"},{'p',"242g 1424 1g3g 2624848c2c2a"},{'q',"747g 6g8g 7674040c7c7a"},
    {'r',"242c 1424 1c3c 26246466"},{'s',"66640408787c0c0a"},{'t',"21!282c6c6a 0454"},{'u',"24!282c7c7a 747c 1424 6474 7c8c"},{'v',"144c 4c74 0424 6484"},{'w',"144c 4c64 648c 8cb4 0424 a4c4"},{'x',"147c 741c 0424 6484 0c2c 6c8c"},{'y',"144c 742g 0424 6484 2g1g"},{'z',"1474 741c 1c7c 1416 7c7a"},
    {'0',"00808c0c*"},{'1',"404c 4013 2c6c"},{'2',"03008086!0c 0c8c 8c8a"},{'3',"1210808646 46969c0c0a"},{'4',"60!08!98 606c 4c8c"},{'5',"8010 1016 1614949c0c0a"},{'6',"701008 05858c0c*"},{'7',"1090 904c 1013"},{'8',"10707616* 06868c0c*"},{'9',"00808707* 847c1c"},
    {'.',"1b1c"},{',',"1b1c 1c0e"},{':',"1516 1b1c"},{';',"1516 1b1c 1c0e"},{'!',"1017 1b1c"},{'?',"0200707636 3638 3b3c"},{'-',"0747"},{'+',"0787 ~434b"},{'/',"700e"},{'%',"00404505* 57979c5c* ~801c"},{'(',"30000e3e"},{')',"00303e0e"},{'\'',"1013"},{'"',"1013 4043"},{'=',"0585 0989"},
    {'&',"9c!22206064060c7c87"},{'$',"84820207979c0c0a ~505e"},{'>',"03!770b"},{'<',"73!077b"},{'#',"~304c ~708c ~0494 ~1898"},{127,"~139b ~1b93"},
};

struct Font {
    static const int CW = 88, CH = 92, COLS = 16, ROWS = 6, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 4.5f, OX = 2.0f, OY = 2.4f, RNG = 1.6f;
    float adv[128], lsb[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; float rx, ry; };
    static int v36(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (int i = 0; i < 128; i++) adv[i] = lsb[i] = 0; adv[' '] = 5.4f;
        for (const GlyphDef& g : VITRINE) {
            std::vector<Seg> segs; float mn = 99, mx = -99; const char* s = g.s;
            while (*s) {
                std::vector<P2> p; std::vector<bool> on; bool closed = false; float rx = 1.0f, ry = 0.42f; if (*s == '~') { rx = ry = 0.46f; s++; }
                while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool o = *s == '!'; if (o) s++; P2 q = { (float)v36(s[0]), (float)v36(s[1]) }; s += 2; p.push_back(q); on.push_back(o); }
                while (*s == ' ') s++;
                int n = (int)p.size(); if (!closed) on[0] = on[n - 1] = true; std::vector<P2> o; auto mid = [](P2 a, P2 b) { P2 m = { (a.x + b.x) / 2, (a.y + b.y) / 2 }; return m; };
                for (int i = 0; i < n; i++) {
                    if (on[i]) { o.push_back(p[i]); continue; }
                    int a = (i + n - 1) % n, c = (i + 1) % n; P2 s0 = on[a] ? p[a] : mid(p[a], p[i]), s1 = on[c] ? p[c] : mid(p[i], p[c]); const float h = 0.56f;
                    P2 h0 = { lerpf(s0.x, p[i].x, h), lerpf(s0.y, p[i].y, h) }, h1 = { lerpf(s1.x, p[i].x, h), lerpf(s1.y, p[i].y, h) };
                    for (int k = 0; k <= 10; k++) { float t = k / 10.0f, u = 1 - t; P2 q = { u * u * u * s0.x + 3 * u * u * t * h0.x + 3 * u * t * t * h1.x + t * t * t * s1.x, u * u * u * s0.y + 3 * u * u * t * h0.y + 3 * u * t * t * h1.y + t * t * t * s1.y }; o.push_back(q); }
                }
                if (closed) o.push_back(o[0]);
                for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1], rx, ry }; segs.push_back(q); }
                for (P2 q : o) { mn = tmin(mn, q.x - rx); mx = tmax(mx, q.x + rx); }
            }
            lsb[g.ch] = mn; adv[g.ch] = mx - mn + 1.05f; int cx = (g.ch - 32) % COLS * CW, cy = (g.ch - 32) / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
                float X = (x + 0.5f) / U - OX + mn, Y = (y + 0.5f) / U - OY, best = -9;
                for (const Seg& q : segs) {
                    float ax = q.a.x / q.rx, ay = q.a.y / q.ry, dx = q.b.x / q.rx - ax, dy = q.b.y / q.ry - ay, l = dx * dx + dy * dy, px_ = X / q.rx - ax, py = Y / q.ry - ay, t = l > 1e-9f ? clampf((px_ * dx + py * dy) / l, 0, 1) : 0;
                    float ex = px_ - dx * t, ey = py - dy * t, d = sqrtf(ex * ex + ey * ey), v; if (d < 1e-3f) v = tmin(q.rx, q.ry); else { float gr = sqrtf(ex * ex / (q.rx * q.rx) + ey * ey / (q.ry * q.ry)) / d; v = (1 - d) / gr; } best = tmax(best, v);
                }
                px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + best / (2 * RNG), 0, 1) * 255 + 0.5f);
            }
        }
    }
    static float unit(float size) { return size * 0.7f / 12; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[(u8)*s & 127]; return tmax(0.0f, w - 1.05f) * unit(size); }
};
