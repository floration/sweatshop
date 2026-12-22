#pragma once
#include "base.h"
// "Vine": this game's own font. Every letter is a few round strokes, like something painted on a jungle sign.
// A stroke is a run of points (x then y, one hex digit each); '~' draws a smooth curve through them.
// Cap height 0..8, small letters start at 3, tails reach b. The strokes are baked into a distance atlas at startup,
// so one drawing gives both thin body text and fat titles with an even outline.
struct GlyphDef { char c; const char* s; };
static const GlyphDef GLYPHS[] = {
    {'A', "08 30 68,15 55"}, {'B', "00 08,~00 30 52 34 04,~04 34 56 38 08"}, {'C', "~51 30 11 04 17 38 57"},
    {'D', "00 08,~00 20 52 56 28 08"}, {'E', "50 00 08 58,04 44"}, {'F', "50 00 08,04 44"},
    {'G', "~51 30 11 04 17 38 57,57 55 35"}, {'H', "00 08,50 58,04 54"}, {'I', "00 08"}, {'J', "~40 43 46 28 06"},
    {'K', "00 08,50 04 58"}, {'L', "00 08 48"}, {'M', "08 00 35 60 68"}, {'N', "08 00 58 50"},
    {'O', "~30 11 04 17 38 57 64 51 30"}, {'P', "08 00,~00 30 52 35 05"}, {'Q', "~30 11 04 17 38 57 64 51 30,46 69"},
    {'R', "08 00,~00 30 52 34 04,24 58"}, {'S', "~51 30 11 12 34 56 57 38 07"}, {'T', "00 60,30 38"},
    {'U', "~00 04 17 38 57 64 60"}, {'V', "00 38 60"}, {'W', "00 28 43 68 80"}, {'X', "00 58,50 08"},
    {'Y', "00 34 60,34 38"}, {'Z', "00 50 08 58"},
    {'a', "~54 33 14 06 18 38 56,53 58"}, {'b', "00 08,~04 23 44 56 48 28 07"}, {'c', "~44 23 04 07 28 47"},
    {'d', "50 58,~54 33 14 06 18 38 57"}, {'e', "05 45,~45 43 23 04 07 28 48"}, {'f', "~30 11 13 18,03 33"},
    {'g', "~53 56 59 3b 0a,~54 33 14 06 18 38 56"}, {'h', "00 08,~04 23 44 46 48"}, {'i', "03 08,00 00"},
    {'j', "~23 26 29 0b,20 20"}, {'k', "00 08,43 06 48"}, {'l', "00 08"}, {'m', "03 08,~04 23 34 38,~34 53 64 68"},
    {'n', "03 08,~04 23 44 46 48"}, {'o', "~23 04 07 28 47 44 23"}, {'p', "03 0b,~04 23 44 56 48 28 07"},
    {'q', "53 5b,~54 33 14 06 18 38 57"}, {'r', "03 08,~05 13 33"}, {'s', "~44 23 04 25 46 47 28 07"},
    {'t', "~11 14 17 38,03 33"}, {'u', "~03 06 18 37 44,43 48"}, {'v', "03 28 43"}, {'w', "03 18 34 58 63"},
    {'x', "03 48,43 08"}, {'y', "03 27,43 0b"}, {'z', "03 43 08 48"},
    {'0', "~20 02 06 28 46 42 20"}, {'1', "02 20 28"}, {'2', "~02 20 42 35 08,08 48"}, {'3', "~01 20 41 43 24,~24 45 47 28 07"},
    {'4', "38 30 06 56"}, {'5', "40 00 04,~04 23 45 47 28 07"}, {'6', "~40 22 05 07 28 47 45 24 05"}, {'7', "00 40 18"},
    {'8', "~20 01 03 24 45 47 28 07 05 24 43 41 20"}, {'9', "~42 24 03 01 20 41 43 36 18"},
    {'.', "08 08"}, {',', "18 0a"}, {'!', "00 05,08 08"}, {'?', "~01 20 41 33 25,28 28"}, {':', "04 04,08 08"},
    {'\'', "00 02"}, {'"', "00 02,20 22"}, {'-', "05 35"}, {'+', "05 45,23 27"}, {'/', "08 40"}, {'(', "~20 02 06 28"},
    {')', "~00 22 26 08"}, {'%', "18 60,~10 01 12 21 10,~66 57 68 77 66"}, {'$', "~51 30 11 12 34 56 57 38 07,30 38"}, {'*', "23 27,04 46,44 06"},
    {'=', "04 44,06 46"}, {'<', "33 05 37"}, {'>', "03 35 07"},
};
static const int FONT_W = 1024, FONT_H = 432, CELL_W = 64, CELL_H = 72;
static const float FU = 4.5f, FPAD = 12;  // atlas pixels per grid unit, margin
static std::vector<uint8_t> g_fontPix;
struct GlyphInfo { int cell = -1; float w = 0; };
static GlyphInfo g_gl[128];

static void fontInit() {
    g_fontPix.assign(FONT_W * FONT_H, 0);
    int n = 0;
    for (auto& g : GLYPHS) {
        struct Seg { float ax, ay, bx, by; }; std::vector<Seg> segs;
        float wmax = 0;
        const char* s = g.s;
        auto hx = [](char c) { return (float)(c >= 'a' ? c - 'a' + 10 : c - '0'); };
        while (*s) {
            bool curve = *s == '~'; if (curve) s++;
            std::vector<float> P;
            while (*s && *s != ',') { if (*s == ' ') { s++; continue; } P.push_back(hx(s[0])); P.push_back(hx(s[1])); s += 2; }
            if (*s == ',') s++;
            int k = (int)P.size() / 2;
            for (int i = 0; i < k; i++) wmax = tmax(wmax, P[i * 2]);
            bool closed = curve && k > 3 && P[0] == P[k * 2 - 2] && P[1] == P[k * 2 - 1];
            auto at = [&](int i, int c) {
                if (closed) { int m = k - 1; i = ((i % m) + m) % m; } else i = tclamp(i, 0, k - 1);
                return P[i * 2 + c];
            };
            for (int i = 0; i + 1 < k; i++) {
                if (!curve) { segs.push_back({P[i * 2], P[i * 2 + 1], P[i * 2 + 2], P[i * 2 + 3]}); continue; }
                float px = at(i, 0), py = at(i, 1);
                for (int j = 1; j <= 8; j++) {
                    float t = j / 8.0f, q[2];
                    for (int c = 0; c < 2; c++) {
                        float a = at(i - 1, c), b = at(i, c), d = at(i + 1, c), e = at(i + 2, c);
                        q[c] = 0.5f * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t * t * t);
                    }
                    segs.push_back({px, py, q[0], q[1]}); px = q[0]; py = q[1];
                }
            }
        }
        int cx = n % 16 * CELL_W, cy = n / 16 * CELL_H;
        for (int y = 0; y < CELL_H; y++) for (int x = 0; x < CELL_W; x++) {
            float ux = (x + 0.5f - FPAD) / FU, uy = (y + 0.5f - FPAD) / FU, best = 1e9f;
            for (auto& e : segs) {
                float dx = e.bx - e.ax, dy = e.by - e.ay, L = dx * dx + dy * dy;
                float t = L > 0 ? tclamp(((ux - e.ax) * dx + (uy - e.ay) * dy) / L, 0.f, 1.f) : 0;
                best = tmin(best, len2(ux - e.ax - dx * t, uy - e.ay - dy * t));
            }
            g_fontPix[(cy + y) * FONT_W + cx + x] = (uint8_t)(tclamp(1 - sqrtf(best) * FU / 12, 0.f, 1.f) * 255);
        }
        g_gl[(int)g.c].cell = n; g_gl[(int)g.c].w = wmax; n++;
    }
}
