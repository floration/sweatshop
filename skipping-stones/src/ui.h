// ui.h - everything written in this game is written in pencil. The hand is called Eddy and was made for it: each letter is a few strokes
// through points on a small grid, drawn as smooth curves.
#pragma once
#include "render.h"

// Points are two digits: across 0-9, down 0-9. 0 is the top of a tall letter, 3 the top of a small one, 7 the line, 9 as low as it goes.
// A stroke is smooth; one starting with ' has corners.
struct Glyph { char c; int w; const char* s; };
static const Glyph EDDY[] = {
    { 'A', 6, "'07 30 57 '15 45" }, { 'B', 5, "'00 07 00 20 41 42 23 03 03 23 54 56 37 07" }, { 'C', 6, "51 30 11 03 05 16 37 56" }, { 'D', 6, "'00 07 00 20 41 53 55 36 17 07" }, { 'E', 5, "'50 00 07 57 '03 43" }, { 'F', 5, "'50 00 07 '03 43" },
    { 'G', 6, "51 30 11 03 05 16 37 56 54 '34 54" }, { 'H', 6, "'00 07 '50 57 '03 53" }, { 'I', 2, "'10 17" }, { 'J', 5, "40 44 45 36 17 05" }, { 'K', 5, "'00 07 '50 04 '13 57" }, { 'L', 5, "'00 07 47" },
    { 'M', 7, "'07 10 34 60 77" }, { 'N', 6, "'07 00 57 50" }, { 'O', 6, "30 11 03 05 16 37 56 65 63 51 30 20" }, { 'P', 5, "'07 00 00 20 41 53 34 04" }, { 'Q', 6, "30 11 03 05 16 37 56 65 63 51 30 20 '45 68" }, { 'R', 5, "'07 00 00 20 41 53 34 04 '24 57" },
    { 'S', 5, "51 30 11 12 23 44 55 46 27 06" }, { 'T', 6, "'00 60 '30 37" }, { 'U', 6, "00 04 16 37 56 64 60" }, { 'V', 6, "'00 37 60" }, { 'W', 8, "'00 27 42 67 80" }, { 'X', 6, "'00 57 '50 07" }, { 'Y', 6, "'00 33 60 '33 37" }, { 'Z', 6, "'00 50 07 57" },
    { 'a', 5, "43 23 14 05 16 27 36 45 '43 45 46 57" }, { 'b', 5, "'00 07 05 14 33 44 46 27 06" }, { 'c', 4, "44 33 23 04 06 17 37 46" }, { 'd', 5, "44 23 04 06 17 36 45 '40 45 46 57" }, { 'e', 4, "05 35 44 33 13 04 06 17 37 46" }, { 'f', 4, "50 30 21 23 27 '03 43" },
    { 'g', 5, "44 23 04 05 16 36 45 '43 48 39 19 08" }, { 'h', 5, "'00 07 05 14 33 44 45 47" }, { 'i', 2, "'13 17 '11 11" }, { 'j', 3, "23 27 28 19 09 '21 21" }, { 'k', 4, "'00 07 '43 05 '14 47" }, { 'l', 2, "10 15 16 27" },
    { 'm', 8, "'03 07 05 14 23 34 37 35 44 53 64 67" }, { 'n', 5, "'03 07 05 14 33 44 45 47" }, { 'o', 5, "23 04 05 17 27 46 45 34 23 13" }, { 'p', 5, "'03 09 05 14 33 44 46 27 06" }, { 'q', 5, "44 23 04 06 17 36 45 '43 49" }, { 'r', 4, "'03 07 05 14 33 43" },
    { 's', 4, "43 23 04 15 35 46 27 07" }, { 't', 4, "20 25 26 37 47 '03 43" }, { 'u', 5, "03 05 17 27 45 '43 46 57" }, { 'v', 5, "'03 27 53" }, { 'w', 7, "'03 17 34 57 73" }, { 'x', 5, "'03 47 '43 07" }, { 'y', 5, "'03 26 '53 19 09" }, { 'z', 5, "'03 43 07 47" },
    { '0', 5, "20 02 05 27 45 52 30 20" }, { '1', 4, "'02 20 27" }, { '2', 5, "02 10 30 41 42 23 07 '07 57" }, { '3', 5, "01 20 41 42 23 23 44 46 27 06" }, { '4', 5, "'30 05 55 '42 47" }, { '5', 5, "'50 10 03 03 23 44 46 27 06" }, { '6', 5, "40 12 05 17 37 45 34 14 05" }, { '7', 5, "'00 50 17" }, { '8', 5, "23 02 10 30 42 23 05 17 37 45 23" }, { '9', 5, "42 23 03 01 20 40 42 37" },
    { '.', 2, "'17 17" }, { ',', 2, "17 08" }, { ':', 2, "'14 14 '17 17" }, { '-', 4, "'14 44" }, { '\'', 2, "'10 12" }, { '!', 2, "'10 15 '17 17" }, { '?', 5, "01 20 41 32 24 25 '27 27" }, { '(', 3, "20 03 05 28" }, { ')', 3, "00 23 25 08" }, { '/', 4, "'08 40" }, { '%', 6, "'07 50 '11 11 '46 46" }, { '+', 5, "'22 26 '04 44" }, { '<', 4, "'32 04 36" }, { '>', 4, "'02 34 06" },
};
struct Ui {
    std::vector<UiV>* o; float W, H, k; void begin(std::vector<UiV>& v, float w, float h) { o = &v; W = w; H = h; k = h / 1080; }
    void quad(float x0, float y0, float x1, float y1, const float* a, const float* b, u32 c) { UiV v; memcpy(v.a, a, 16); memcpy(v.b, b, 16); memcpy(v.c, &c, 4); float X_[6] = { x0, x1, x1, x0, x1, x0 }, Y_[6] = { y0, y0, y1, y0, y1, y1 }; for (int i = 0; i < 6; i++) { v.x = X_[i]; v.y = Y_[i]; o->push_back(v); } }
    void box(float x, float y, float w, float h, float r, u32 c, float line = 0, int kind = 0) { float a[4] = { x + w / 2, y + h / 2, w / 2, h / 2 }, b[4] = { (float)kind, r, line, 0 }; quad(x - 1, y - 1, x + w + 1, y + h + 1, a, b, c); }
    void line(float x0, float y0, float x1, float y1, float half, u32 c, float pencil = 1) { float a[4] = { x0, y0, x1, y1 }, b[4] = { 1, half, pencil, 0 }, m = half + 1; quad(tmin(x0, x1) - m, tmin(y0, y1) - m, tmax(x0, x1) + m, tmax(y0, y1) + m, a, b, c); }
    static const Glyph* find(char c) { static const Glyph* t[128]; static bool done = false; if (!done) { for (const Glyph& g : EDDY) t[(int)g.c] = &g; done = true; } return c > 0 ? t[(int)c] : 0; }
    static float adv(char c) { if (c == ' ') return 4.2f; const Glyph* g = find(c); return g ? g->w + 1.9f : 4; }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv(*s); return w * size / 7; }
    // size: height of a capital. align: 0 left, .5 middle, 1 right. y: the line it stands on
    void text(float x, float y, const char* s, float size, u32 c, float align = 0) {
        float u = size / 7, half = clampf(size * .045f, .8f, 6); x -= width(s, size) * align; int n = 0; for (; *s; s++, n++) {
            const Glyph* g = find(*s); if (g) { float jy = (hash1(n, *s, 3) - .5f) * .5f; const char* p = g->s; while (*p) { while (*p == ' ') p++; if (!*p) break; bool sharp = *p == '\''; if (sharp) p++; vec3 q[16]; int m = 0; while (*p && *p != '\'' && m < 16) { q[m++] = V(p[0] - '0', p[1] - '0', 0); p += 2; while (*p == ' ') p++; }
                auto at = [&](vec3 a) { return V(x + a.x * u + (7 - a.y) * u * .10f, y + (a.y - 7 + jy) * u, 0); }; if (sharp) { for (int i = 0; i + 1 < m; i++) { vec3 a = at(q[i]), b = at(q[i + 1]); line(a.x, a.y, b.x, b.y, half, c, .55f); } continue; }
                vec3 last = at(q[0]); for (int i = 0; i + 1 < m; i++) { vec3 a = q[tmax(0, i - 1)], b = q[i], d = q[i + 1], e = q[tmin(m - 1, i + 2)]; int S = size > 40 ? 8 : 4; for (int j = 1; j <= S; j++) { float t = j / (float)S, t2 = t * t, t3 = t2 * t; vec3 r = (b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f; r = at(r); line(last.x, last.y, r.x, r.y, half, c, .55f); last = r; } } } }
            x += adv(*s) * u; }
    }
};
