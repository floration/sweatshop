#pragma once
#include "base.h"
// "Rootcarve": this game's own font. Roman capitals cut with a chisel: upright strokes are heavy, flat ones thin, ends flare
// into serifs. Small letters are the same capitals, lower. A stroke is a run of points (x then y, one hex digit each);
// '~' draws a smooth curve through them. Cap height 0..8. Weight and serifs are worked out from the direction of each
// stroke, then everything is baked into a distance atlas at startup, so one drawing serves body text and fat titles.
struct GlyphDef { char c; const char* s; };
static const GlyphDef GLYPHS[] = {
    {'A', "08 30 68,15 55"}, {'B', "08 00,~00 20 42 24 04,~04 24 46 28 08"}, {'C', "~61 40 11 04 17 48 67"},
    {'D', "08 00,~00 20 52 64 56 28 08"}, {'E', "40 00 08 48,04 34"}, {'F', "40 00 08,04 34"},
    {'G', "~61 40 11 04 17 48 67,65 68"}, {'H', "00 08,60 68,04 64"}, {'I', "10 18"}, {'J', "20 26,~26 28 09"},
    {'K', "00 08,50 04 58"}, {'L', "00 08 48"}, {'M', "08 10 45 70 88"}, {'N', "08 00 68 60"},
    {'O', "~40 11 04 17 48 77 84 71 40"}, {'P', "08 00,~00 20 42 25 05"}, {'Q', "~40 11 04 17 48 77 84 71 40,56 89"},
    {'R', "08 00,~00 20 42 24 04,24 58"}, {'S', "~41 20 01 02 24 46 47 28 07"}, {'T', "00 60,30 38"},
    {'U', "00 05,~05 17 38 57 65,65 60"}, {'V', "00 38 60"}, {'W', "00 28 41 68 80"}, {'X', "00 58,50 08"},
    {'Y', "00 34 60,34 38"}, {'Z', "00 50 08 58"},
    {'0', "~20 02 06 28 46 42 20"}, {'1', "02 20 28"}, {'2', "~02 20 42 35 08,08 48"}, {'3', "~01 20 41 43 24,~24 45 47 28 07"},
    {'4', "38 30 06 56"}, {'5', "40 00 04,~04 23 45 47 28 07"}, {'6', "~40 22 05 07 28 47 45 24 05"}, {'7', "00 40 18"},
    {'8', "~20 01 03 24 45 47 28 07 05 24 43 41 20"}, {'9', "~42 24 03 01 20 41 43 36 18"},
    {'.', "08 08"}, {',', "18 0a"}, {'!', "00 05,08 08"}, {'?', "~01 20 41 33 25,28 28"}, {':', "04 04,08 08"},
    {'\'', "00 02"}, {'"', "00 02,20 22"}, {'-', "05 35"}, {'+', "05 45,23 27"}, {'/', "08 40"}, {'(', "~20 02 06 28"},
    {')', "~00 22 26 08"}, {'%', "18 60,~10 01 12 21 10,~66 57 68 77 66"}, {'$', "~51 30 11 12 34 56 57 38 07,30 38"}, {'*', "23 27,04 46,44 06"},
    {'=', "04 44,06 46"}, {'<', "33 05 37"}, {'>', "03 35 07"},
};
static int g_theme = 11;  // 11, "Shareware", is the look in use (shaders/themes3.glsl). 10 is the paper lightbox, 0 the first one, 1 to 9 the others
static bool shareware() { return g_theme == 11; }
// "Toner": the font of the Shareware look, also drawn for this game. A round marker held by somebody friendly: one even line,
// round ends, real small letters. Points are half units here, two base 36 digits each (x then y): capitals are 0..g high.
static const GlyphDef MARKER[] = {
    {'A', "0g 60 cg,2a aa"}, {'B', "10 1g,~10 71 84 57 18,~18 89 ac 8f 1g"}, {'C', "~b3 71 25 0a 3f 8g bd"}, {'D', "10 1g,~10 82 c7 ac 6f 1g"}, {'E', "a0 10 1g bg,18 98"}, {'F', "a0 10 1g,18 88"},
    {'G', "~b3 80 33 0a 4g 9f ca,ca 7a"}, {'H', "10 1g,b0 bg,18 b8"}, {'I', "00 80,40 4g,0g 8g"}, {'J', "40 c0,~90 9b 6g 2f 0c"}, {'K', "10 1g,a0 18 bg"}, {'L', "10 1g 9g"}, {'M', "0g 20 7c c0 eg"}, {'N', "1g 10 bg b0"},
    {'O', "~70 24 09 2e 7g cd e8 c3 70"}, {'P', "10 1g,~10 81 a4 78 19"}, {'Q', "~70 24 09 2e 7g cd e8 c3 70,9b ei"}, {'R', "10 1g,~10 81 a4 78 19,59 bg"}, {'S', "~a2 50 13 37 88 ac 7g 0f"}, {'T', "00 c0,60 6g"},
    {'U', "10 1a,~1a 2f 6g ae ba,ba b0"}, {'V', "00 6g c0"}, {'W', "00 3g 74 bg f0"}, {'X', "00 bg,b0 0g"}, {'Y', "00 68,c0 4g"}, {'Z', "00 b0 0g bg"},
    {'a', "~87 46 1a 1e 4g 7e 89,87 9g"}, {'b', "10 1g,~18 56 9a 7f 3g 1d"}, {'c', "~87 56 1a 2f 6g 9e"}, {'d', "90 9g,~99 66 1a 2f 6g 9d"}, {'e', "1b 8b,~8b 76 46 1a 2f 6g 9e"}, {'f', "~80 51 44 48,48 4g,16 86"},
    {'g', "~98 56 1a 3e 7d 97,96 9h,~9h 6k 1j"}, {'h', "10 1g,~19 56 88 9c 9g"}, {'i', "16 1g,11 11"}, {'j', "56 5h,~5h 3k 0j,51 51"}, {'k', "10 1g,86 1b 9g"}, {'l', "10 1g"}, {'m', "16 1g,~19 46 69 6g,~69 96 c9 cg"}, {'n', "16 1g,~19 56 89 8g"},
    {'o', "~56 1a 2f 6g 9c 87 56"}, {'p', "16 1k,~18 56 9a 7f 3g 1d"}, {'q', "96 9k,~98 56 1a 2f 6g 9d"}, {'r', "16 1g,~1a 47 87"}, {'s', "~87 46 18 4a 8d 6g 0f"}, {'t', "41 4d,~4d 5g 8g,06 86"}, {'u', "16 1b,~1b 2f 5g 8d,86 8g"},
    {'v', "06 4g 86"}, {'w', "06 3g 69 9g c6"}, {'x', "06 8g,86 0g"}, {'y', "06 4f,86 1k"}, {'z', "06 86 0g 8g"},
    {'0', "~50 14 19 3f 6g 9b 94 50"}, {'1', "13 50 5g,1g 9g"}, {'2', "~13 50 93 78 0g,0g 9g"}, {'3', "~11 60 93 47,~47 9a 8f 4g 0e"}, {'4', "7g 70 0a aa"}, {'5', "90 20 17,~17 66 9a 7f 3g 0e"}, {'6', "~80 35 0b 2g 7g 9b 58 1b"}, {'7', "00 90 3g"},
    {'8', "~50 13 37 8b 6g 2f 1b 67 84 50"}, {'9', "~95 50 14 38 78 95,~95 9b 5g"}, {'.', "1g 1g"}, {',', "2f 0j"}, {'!', "10 1a,1g 1g"}, {'?', "~03 40 83 67 3b,3g 3g"}, {':', "17 17,1f 1f"}, {'\'', "00 03"}, {'"', "00 03,40 43"},
    {'-', "1a 7a"}, {'+', "1a 9a,56 5e"}, {'/', "0h 90"}, {'(', "~40 15 1b 4h"}, {')', "~00 35 3b 0h"}, {'%', "1g c0,~30 03 36 63 30,~aa 7d ag dd aa"}, {'$', "~a3 52 14 37 88 ac 7e 0d,5a 5a,50 5g"}, {'*', "35 3b,06 6a,66 0a"}, {'=', "17 97,1c 9c"}, {'<', "75 1a 7f"}, {'>', "15 7a 1f"},
};
static const int FONT_W = 1024, FONT_H = 432, CELL_W = 64, CELL_H = 72;
static const float FU = 4.5f, FPAD = 12;  // atlas pixels per grid unit, margin
static std::vector<uint8_t> g_fontPix;
struct GlyphInfo { int cell = -1; float w = 0; };
static GlyphInfo g_gl[128];

static void fontInit() {
    g_fontPix.assign(FONT_W * FONT_H, 0);
    int n = 0; std::vector<GlyphDef> all(std::begin(GLYPHS), std::end(GLYPHS)); for (auto& g : GLYPHS) if (g.c >= 'A' && g.c <= 'Z') all.push_back({(char)(g.c + 32), g.s});
    const bool mk = shareware(); if (mk) all.assign(std::begin(MARKER), std::end(MARKER));
    for (auto& g : all) {
        struct Seg { float ax, ay, bx, by, thin; }; std::vector<Seg> segs; bool cap = g.c >= 'A' && g.c <= 'Z', low = g.c >= 'a' && g.c <= 'z', letter = cap || low, digit = g.c >= '0' && g.c <= '9'; float sx = cap ? 0.93f : low ? 0.70f : 1, sy = low ? 0.76f : 1; if (mk) { letter = digit = false; sx = 0.92f; sy = 1; }
        // heavy when it runs down or down to the right, thin when it runs flat or up to the right, like a broad chisel
        auto add = [&](float ax, float ay, float bx, float by) { float dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy) + 1e-6f, k = letter || digit ? tclamp(fabsf(dy) / L + (dx * dy < 0 ? -0.45f : 0.1f) * fabsf(dx) / L, 0.f, 1.f) : 1; segs.push_back({ax * sx, 8 - (8 - ay) * sy, bx * sx, 8 - (8 - by) * sy, 1.25f * (1 - k)}); };
        auto serif = [&](float x, float y, bool flat, float in) { if (!letter) return; if (flat) { float e = 0.72f / sx; add(x - e, y, x + e, y); } else add(x, y, x - in * 0.25f, y < 4 ? y + 1.5f : y > 4.5f ? y - 1.5f : y + 0.6f); };
        float wmax = 0;
        const char* s = g.s;
        auto hx = [&](char c) { return (float)(c >= 'a' ? c - 'a' + 10 : c - '0') * (mk ? 0.5f : 1.f); };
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
            if (!curve && k > 1) for (int e = 0; e < 2; e++) {  // a serif on each loose end that stands on a line, a little beak on each flat one
                int a = e ? k - 1 : 0, b = e ? k - 2 : 1; float x = P[a * 2], y = P[a * 2 + 1], dx = P[b * 2] - x, dy = P[b * 2 + 1] - y;
                if (fabsf(dy) > 0.1f) { if (y == 0 || y == 8) serif(x, y, true, 0); } else if (y == 0 || y == 8) serif(x, y, false, dx > 0 ? 1.f : -1.f);
            }
            for (int i = 0; i + 1 < k; i++) {
                if (!curve) { add(P[i * 2], P[i * 2 + 1], P[i * 2 + 2], P[i * 2 + 3]); continue; }
                float px = at(i, 0), py = at(i, 1);
                for (int j = 1; j <= 8; j++) {
                    float t = j / 8.0f, q[2];
                    for (int c = 0; c < 2; c++) {
                        float a = at(i - 1, c), b = at(i, c), d = at(i + 1, c), e = at(i + 2, c);
                        q[c] = 0.5f * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t * t * t);
                    }
                    add(px, py, q[0], q[1]); px = q[0]; py = q[1];
                }
            }
        }
        int cx = n % 16 * CELL_W, cy = n / 16 * CELL_H;
        for (int y = 0; y < CELL_H; y++) for (int x = 0; x < CELL_W; x++) {
            float ux = (x + 0.5f - FPAD) / FU, uy = (y + 0.5f - FPAD) / FU, best = 1e9f;
            for (auto& e : segs) {
                float dx = e.bx - e.ax, dy = e.by - e.ay, L = dx * dx + dy * dy;
                float t = L > 0 ? tclamp(((ux - e.ax) * dx + (uy - e.ay) * dy) / L, 0.f, 1.f) : 0;
                best = tmin(best, sqrtf(len2(ux - e.ax - dx * t, uy - e.ay - dy * t)) * FU + e.thin);
            }
            g_fontPix[(cy + y) * FONT_W + cx + x] = (uint8_t)(tclamp(1 - best / 12, 0.f, 1.f) * 255);
        }
        g_gl[(int)g.c].cell = n; g_gl[(int)g.c].w = wmax * sx + (!mk && (g.c == 'I' || g.c == 'i') ? 0.7f : 0); n++;
    }
}
