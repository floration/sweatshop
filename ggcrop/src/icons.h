// icons.h - the icon candidates, drawn in whole pixels with the sixteen Windows colors, every size on its own grid.
// Only the self test uses this ("icons" in obj\autotest makes test_results\icons.png).
// Parts are split by '|' and get their own outline: black at the bottom right, dark gray at the top left. "!n" in front: no outline, "!k": all black.
//   R c x0 y0 x1 y1 box    E c x0 y0 x1 y1 disc    Z x0 y0 x1 y1 punches a round hole    L c x y x y.. line    P c x y x y.. filled polygon    X c x y.. pixels
//   M x y  the tiny 11 x 12 scissors (Y: with yellow handles), C x y  the 10 x 15 ones, S x y  the 16 x 16 ones
// Colors: k w s d r m y o g e c t b n p v = black white silver gray red maroon yellow olive lime green cyan teal blue navy pink violet; two letters are a checkerboard.
#pragma once
#include "media.h"

struct IconArt { const char* name; const char* big; const char* tiny; };

static const IconArt kIcons[] = {
    { "scissors",
      "E r 4 19 13 29;Z 7 22 10 26;L w 6 21 8 20|P s 12 20 23 2 25 1 25 5 16 21;L w 13 19 23 3;L d 16 20 25 5"
      "|E r 18 19 27 29;Z 21 22 24 26;L w 20 21 22 20|P s 19 20 8 2 6 1 6 5 15 21;L w 7 3 16 19;L d 6 5 15 20|!n R k 15 16 16 17;X w 15 16",
      "S 0 0" },
    { "cutting film",
      "!k P k 0 3 13 3 11 16 0 16|!k P k 18 3 31 3 31 16 20 16"
      "|!n R c 0 7 3 12;R c 6 7 10 12;R c 21 7 25 12;R c 28 7 31 12;R g 0 11 3 12;R g 6 11 10 12;R g 21 11 25 12;R g 28 11 31 12;X y 8 8 9 8 23 8 24 8;"
      "R w 1 4 2 5;R w 5 4 6 5;R w 9 4 10 5;R w 21 4 22 5;R w 25 4 26 5;R w 29 4 30 5;R w 1 14 2 15;R w 5 14 6 15;R w 9 14 10 15;R w 21 14 22 15;R w 25 14 26 15;R w 29 14 30 15"
      "|E r 6 21 14 30;Z 9 24 11 27|P s 13 22 20 5 21 4 21 9 16 22;L w 14 21 20 6|E r 17 21 25 30;Z 20 24 22 27|P s 18 22 11 5 10 4 10 9 15 22;L w 11 6 17 20;L d 10 9 15 21|!n X k 15 18 16 18 15 19 16 19",
      "!n R k 0 0 5 6;R k 10 0 15 6;R c 0 2 3 4;R c 12 2 15 4;X w 1 1 3 1 12 1 14 1 1 5 3 5 12 5 14 5|C 3 1" },
    { "clapperboard",
      "R w 1 11 25 27;L s 25 12 25 27 2 27;R r 4 18 8 24;R b 10 18 14 24;R e 16 18 20 24;L k 1 15 25 15|!k P k 1 9 0 5 23 0 25 4|!n P w 4 7 7 7 9 4 6 5;P w 11 6 14 5 16 2 13 3;P w 18 4 21 3 22 1 20 1"
      "|E r 11 22 19 30;Z 14 25 16 27|P s 18 23 27 10 28 9 28 13 21 24;L w 19 22 27 11|E r 22 22 30 30;Z 25 25 27 27|P s 23 23 14 10 13 9 13 13 20 24;L w 14 11 22 22;L d 13 13 20 23|!n X k 20 20 21 20 20 21 21 21",
      "R w 0 5 12 13;L k 0 7 12 7;R r 1 9 3 12;R b 5 9 7 12|!n P k 0 4 0 2 12 0 12 3;X w 2 2 3 2 2 3 6 2 7 2 7 1 10 1 11 1 11 0|M 5 4" },
    { "video window",
      "R s 0 1 27 25;L w 0 24 0 1 27 1;R n 2 3 25 6;R s 23 4 24 5;R s 20 4 21 5;R c 2 8 25 23;E y 4 10 8 14;P g 2 23 2 20 9 15 16 19 25 16 25 23;L e 2 21 9 16 16 20 25 17"
      "|E r 11 22 19 30;Z 14 25 16 27|P s 18 23 27 10 28 9 28 13 21 24;L w 19 22 27 11|E r 22 22 30 30;Z 25 25 27 27|P s 23 23 14 10 13 9 13 13 20 24;L w 14 11 22 22;L d 13 13 20 23|!n X k 20 20 21 20 20 21 21 21",
      "!k R s 1 1 13 12;R n 1 1 13 2;R c 2 4 12 11;R g 2 9 12 11;X y 4 5 5 5 4 6 5 6|M 5 4" },
    { "video tape",
      "!k R d 1 5 30 24;L s 1 24 1 5 30 5;R w 4 7 27 11;L r 4 7 27 7;L b 6 9 20 9;R k 4 14 27 21;E w 5 14 12 21;E w 19 14 26 21;E d 7 16 10 19;E d 21 16 24 19;R m 13 14 18 21"
      "|E y 11 22 19 30;Z 14 25 16 27|P s 18 23 27 10 28 9 28 13 21 24;L w 19 22 27 11|E y 22 22 30 30;Z 25 25 27 27|P s 23 23 14 10 13 9 13 13 20 24;L w 14 11 22 22;L d 13 13 20 23|!n X k 20 20 21 20 20 21 21 21",
      "!k R d 1 2 14 12;L s 1 12 1 2 14 2;R w 3 4 12 5;L r 3 4 12 4;R k 2 7 13 11;R w 3 8 5 10;X d 4 9|Y 5 4" },
    { "trimmed frame",
      "!n R k 0 5 31 26;R d 0 9 4 22;R d 27 9 31 22;R d 1 6 2 7;R d 29 6 30 7;R d 1 24 2 25;R d 29 24 30 25;R c 9 9 22 22;E y 11 10 15 14;P g 9 22 9 19 13 15 17 19 19 17 22 20 22 22;L e 9 20 13 16 17 20 19 18 22 21;"
      "R w 9 6 10 7;R w 13 6 14 7;R w 17 6 18 7;R w 21 6 22 7;R w 9 24 10 25;R w 13 24 14 25;R w 17 24 18 25;R w 21 24 22 25"
      "|P r 3 2 9 2 9 4 6 4 6 27 9 27 9 29 3 29;L w 3 28 3 2 8 2|P r 22 2 28 2 28 29 22 29 22 27 25 27 25 4 22 4;L w 22 2 27 2;L w 25 5 25 26",
      "!n R k 0 2 15 13;R d 0 4 0 11;R d 15 4 15 11;R c 4 4 11 11;R g 4 9 11 11;X g 6 8 7 8;X y 9 5 10 5 9 6 10 6;X w 5 3 7 3 9 3 5 12 7 12 9 12 11 3 11 12"
      "|!k R r 2 1 2 14;X r 3 1 4 1 3 14 4 14|!k R r 13 1 13 14;X r 12 1 11 1 12 14 11 14" },
};
static const int kIconCount = sizeof kIcons / sizeof *kIcons;

static const char* const kScissors16[16] = {
    "..kk........kk..", "..kwk......kwk..", "..kwsk....kswk..", "...kwsk..kswk...", "....kwskkswk....", ".....kwsswk.....", "......kssk......", "......kddk......",
    "...kkkksskkkk...", "..krrrrkkrrrrk..", ".krrkkrkkrkkrrk.", ".krk..krrk..krk.", ".krk..krrk..krk.", ".krrkkrkkrkkrrk.", "..krrrk..krrrk..", "...kkk....kkk..." };
static const char* const kScissorsCut[15] = {       // narrow, for the film
    ".kk....kk.", ".kwk..kwk.", ".kwk..kwk.", ".kwsk.kwk.", "..kwkkwk..", "...kwwk...", "...kssk...", "...kddk...", ".kkkkkkkk.", "krrrkkrrrk", "krkrkkrkrk", "krkrkkrkrk", "krrrkkrrrk", ".kkk..kkk.", ".........." };
static const char* const kScissors11[12] = { ".kk.....kk.", "kwsk...kswk", ".kwsk.kswk.", "..kwskswk..", "...kwswk...", "....ksk....", ".kkkkkkkkk.", "krrrrkrrrrk", "krkkrkrkkrk", "krkkrkrkkrk", "krrrrkrrrrk", ".kkkk.kkkk." };

struct IconPaint {
    int n; std::vector<uint32_t> cv, ly;                                  // 0 = nothing there
    static uint32_t col(char c) {
        static const char K[] = "kwsdrmyogectbnpv"; static const uint32_t V[16] = { 0x000000, 0xFFFFFF, 0xC0C0C0, 0x808080, 0xFF0000, 0x800000, 0xFFFF00, 0x808000, 0x00FF00, 0x008000, 0x00FFFF, 0x008080, 0x0000FF, 0x000080, 0xFF00FF, 0x800080 };
        const char* p = strchr(K, c); return 0xFF000000u | V[p && *p ? p - K : 0];
    }
    void set(int x, int y, const std::string& c) { if (x >= 0 && y >= 0 && x < n && y < n) ly[(size_t)y * n + x] = c.empty() ? 0 : col(c[c.size() > 1 ? (x + y) & 1 : 0]); }
    void line(int x0, int y0, int x1, int y1, const std::string& c) {
        int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
        for (;;) { set(x0, y0, c); if (x0 == x1 && y0 == y1) return; int q = 2 * e; if (q >= dy) { e += dy; x0 += sx; } if (q <= dx) { e += dx; y0 += sy; } }
    }
    void disc(int a, int e, int b, int f, const std::string& c) {
        float cx = (a + b) / 2.f, cy = (e + f) / 2.f, rx = (b - a + 1) / 2.f, ry = (f - e + 1) / 2.f;
        for (int y = e; y <= f; y++) for (int x = a; x <= b; x++) { float u = (x - cx) / rx, v = (y - cy) / ry; if (u * u + v * v <= 1.f) set(x, y, c); }
    }
    void poly(const std::vector<int>& v, const std::string& c) {
        int m = (int)v.size() / 2;
        for (int y = 0; y < n; y++) {
            std::vector<float> h; for (int i = 0; i < m; i++) { int j = (i + 1) % m, ya = v[i * 2 + 1], yb = v[j * 2 + 1]; if ((ya <= y) != (yb <= y)) h.push_back(v[i * 2] + (float)(y - ya) * (v[j * 2] - v[i * 2]) / (yb - ya)); }
            std::sort(h.begin(), h.end()); for (size_t i = 0; i + 1 < h.size(); i += 2) for (int x = (int)ceilf(h[i]); x <= (int)floorf(h[i + 1]); x++) set(x, y, c);
        }
        for (int i = 0; i < m; i++) { int j = (i + 1) % m; line(v[i * 2], v[i * 2 + 1], v[j * 2], v[j * 2 + 1], c); }
    }
    void stamp(const char* const* a, int rows, int x0, int y0) { for (int y = 0; y < rows; y++) for (int x = 0; a[y][x]; x++) if (a[y][x] != '.') set(x0 + x, y0 + y, std::string(1, a[y][x])); }
    static std::vector<std::string> split(const std::string& s, char by) { std::vector<std::string> o; std::string c; for (char k : s) if (k == by) { if (!c.empty()) o.push_back(c); c.clear(); } else c += k; if (!c.empty()) o.push_back(c); return o; }
    std::vector<uint32_t> draw(const char* art, int size) {
        n = size; cv.assign((size_t)n * n, 0);
        for (std::string part : split(art, '|')) {
            char edge = 0; if (part[0] == '!') { edge = part[1]; part = part.substr(3); }
            ly.assign((size_t)n * n, 0);
            for (auto& o : split(part, ';')) {
                auto a = split(o, ' '); char op = a[0][0]; bool plain = op == 'Z' || op == 'M' || op == 'Y' || op == 'S' || op == 'C'; std::string c = plain ? "" : a[1];
                std::vector<int> v; for (size_t i = plain ? 1 : 2; i < a.size(); i++) v.push_back(atoi(a[i].c_str()));
                if (op == 'R') { for (int y = v[1]; y <= v[3]; y++) for (int x = v[0]; x <= v[2]; x++) set(x, y, c); }
                if (op == 'E' || op == 'Z') disc(v[0], v[1], v[2], v[3], c);
                if (op == 'L') for (size_t i = 0; i + 3 < v.size(); i += 2) line(v[i], v[i + 1], v[i + 2], v[i + 3], c);
                if (op == 'P') poly(v, c);
                if (op == 'X') for (size_t i = 0; i + 1 < v.size(); i += 2) set(v[i], v[i + 1], c);
                if (op == 'M') { stamp(kScissors11, 12, v[0], v[1]); edge = 'n'; }
                if (op == 'Y') { stamp(kScissors11, 12, v[0], v[1]); for (auto& q : ly) if (q == col('r')) q = col('y'); edge = 'n'; }
                if (op == 'S') { stamp(kScissors16, 16, v[0], v[1]); edge = 'n'; }
                if (op == 'C') { stamp(kScissorsCut, 15, v[0], v[1]); edge = 'n'; }
            }
            auto on = [&](int x, int y) { return x >= 0 && y >= 0 && x < n && y < n && ly[(size_t)y * n + x]; };
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
                if (on(x, y)) cv[(size_t)y * n + x] = ly[(size_t)y * n + x];
                else if (edge != 'n') { bool lu = on(x - 1, y) || on(x, y - 1), rd = on(x + 1, y) || on(x, y + 1); if (lu || rd) cv[(size_t)y * n + x] = col(lu || edge == 'k' ? 'k' : 'd'); }
            }
        }
        return cv;
    }
};
