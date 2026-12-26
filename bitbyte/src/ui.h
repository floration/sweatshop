// ui.h - HUD drawing. The font is "Overbite", drawn for this game: heavy on the left, thin on the right, corners bitten off.
#pragma once
#include "render.h"

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col hexC(u32 h, float a = 1) { return C((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, a); }

// 7 rows of 5, top to bottom
static const char* overbite(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    switch (c) {
    case 'A': return ".###." "##..#" "##..#" "#####" "##..#" "##..#" "##..#"; case 'B': return "####." "##..#" "##..#" "####." "##..#" "##..#" "####."; case 'C': return ".####" "##..." "##..." "##..." "##..." "##..." ".####"; case 'D': return "####." "##..#" "##..#" "##..#" "##..#" "##..#" "####.";
    case 'E': return "#####" "##..." "##..." "####." "##..." "##..." "#####"; case 'F': return "#####" "##..." "##..." "####." "##..." "##..." "##..."; case 'G': return ".####" "##..." "##..." "##.##" "##..#" "##..#" ".####"; case 'H': return "##..#" "##..#" "##..#" "#####" "##..#" "##..#" "##..#";
    case 'I': return "##..." "##..." "##..." "##..." "##..." "##..." "##..."; case 'J': return "...##" "...##" "...##" "...##" "...##" "#..##" ".###."; case 'K': return "##..#" "##..#" "##.#." "###.." "##.#." "##..#" "##..#"; case 'L': return "##..." "##..." "##..." "##..." "##..." "##..." "#####";
    case 'M': return "#...#" "##.##" "#####" "#.#.#" "#...#" "#...#" "#...#"; case 'N': return "##..#" "##..#" "###.#" "#####" "##.##" "##..#" "##..#"; case 'O': return ".###." "##..#" "##..#" "##..#" "##..#" "##..#" ".###."; case 'P': return "####." "##..#" "##..#" "####." "##..." "##..." "##...";
    case 'Q': return ".###." "##..#" "##..#" "##..#" "##.##" "##..#" ".####"; case 'R': return "####." "##..#" "##..#" "####." "##.#." "##..#" "##..#"; case 'S': return ".####" "##..." "##..." ".###." "...##" "...##" "####."; case 'T': return "#####" "..##." "..##." "..##." "..##." "..##." "..##.";
    case 'U': return "##..#" "##..#" "##..#" "##..#" "##..#" "##..#" ".###."; case 'V': return "##..#" "##..#" "##..#" "##..#" "##..#" ".###." "..#.."; case 'W': return "#...#" "#...#" "#...#" "#.#.#" "#####" "##.##" "#...#"; case 'X': return "##..#" "##..#" ".###." "..#.." ".###." "##..#" "##..#";
    case 'Y': return "##..#" "##..#" "##..#" ".###." "..##." "..##." "..##."; case 'Z': return "#####" "...##" "..##." ".##.." "##..." "##..." "#####";
    case '0': return ".###." "##..#" "##..#" "##..#" "##..#" "##..#" ".###."; case '1': return ".##.." "###.." ".##.." ".##.." ".##.." ".##.." "####."; case '2': return "####." "...##" "...##" ".###." "##..." "##..." "#####"; case '3': return "####." "...##" "...##" ".###." "...##" "...##" "####.";
    case '4': return "##.#." "##.#." "##.#." "#####" "...#." "...#." "...#."; case '5': return "#####" "##..." "##..." "####." "...##" "...##" "####."; case '6': return ".###." "##..." "##..." "####." "##..#" "##..#" ".###."; case '7': return "#####" "...##" "...##" "..##." "..##." ".##.." ".##..";
    case '8': return ".###." "##..#" "##..#" ".###." "##..#" "##..#" ".###."; case '9': return ".###." "##..#" "##..#" ".####" "...##" "...##" ".###."; case '.': return "....." "....." "....." "....." "....." "##..." "##..."; case ',': return "....." "....." "....." "....." "##..." "##..." "#....";
    case ':': return "....." "##..." "##..." "....." "##..." "##..." "....."; case '-': return "....." "....." "....." "####." "....." "....." "....."; case '+': return "....." ".##.." ".##.." "####." ".##.." ".##.." "....."; case '!': return "##..." "##..." "##..." "##..." "##..." "....." "##...";
    case '?': return "####." "...##" "...##" "..##." ".##.." "....." ".##.."; case '\'': return "##..." "##..." "#...." "....." "....." "....." "....."; case '/': return "....#" "....#" "...#." "..#.." ".#..." "#...." "#...."; case '=': return "....." "....." "####." "....." "####." "....." "....."; case '%': return "##..#" "##.#." "...#." "..#.." ".#..." ".#.##" "#..##"; case '_': return "....." "....." "....." "....." "....." "....." "#####";
    }
    return 0;
}
static int glyphW(char c) { const char* g = overbite(c); if (!g) return 3; int w = 0; for (int i = 0; i < 35; i++) if (g[i] == '#') w = tmax(w, i % 5 + 1); return w; }
static int textW(const char* s) { int w = 0; for (; *s; s++) w += glyphW(*s) + 1; return tmax(0, w - 1); }

struct Ui {
    float holeX = 0, holeY = 0, holeR = 0; std::vector<UiV>* v = 0; float W = 1920, H = 1080, k = 1;      // laid out in 1080 lines, whatever the window is
    void begin(std::vector<UiV>& o, int w, int h) { v = &o; o.clear(); k = h / 1080.0f; H = 1080; W = w / k; }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Col c) { UiV a = { ax * k, ay * k, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = bx * k; b.y = by * k; d.x = cx * k; d.y = cy * k; v->push_back(a); v->push_back(b); v->push_back(d); }
    void rect(float x, float y, float w, float h, Col c) { tri(x, y, x + w, y, x + w, y + h, c); tri(x, y, x + w, y + h, x, y + h, c); }
    float px(float s) const { return tmax(1.0f, floorf(s * k + 0.5f)) / k; }      // letters are made of whole pixels
    float width(const char* s, float size) const { return textW(s) * px(size); }
    void letters(float x, float y, const char* s, float p, Col c) {
        x = floorf(x * k + 0.5f) / k; y = floorf(y * k + 0.5f) / k; const float q = p * 0.42f;
        for (; *s; s++) {
            const char* g = overbite(*s); if (g) for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++) {
                auto on = [&](int a, int b) { return a >= 0 && b >= 0 && a < 5 && b < 7 && g[b * 5 + a] == '#'; }; if (!on(i, j)) continue; float X = x + i * p, Y = y + j * p; bool l = on(i - 1, j), r = on(i + 1, j), u = on(i, j - 1), d = on(i, j + 1); float P[16]; int n = 0; auto pt = [&](float a, float b) { P[n * 2] = a; P[n * 2 + 1] = b; n++; };
                if (holeR > 0) { const int Q = 8; float e = p / Q; for (int b = 0; b < Q; b++) for (int a = 0; a < Q; a++) { float gx = (a + .5f) * e, gy = (b + .5f) * e; if ((!l && !u && gx + gy < q) || (!r && !u && !on(i + 1, j - 1) && p - gx + gy < q) || (!r && !d && !on(i + 1, j + 1) && 2 * p - gx - gy < q) || (!l && !d && gx + p - gy < q)) continue; float dx = X + gx - holeX, dy = Y + gy - holeY, an = atan2f(dy, dx); if (sqrtf(dx * dx + dy * dy) < holeR * (0.88f + 0.14f * fabsf(sinf(an * 7)))) continue; rect(X + a * e, Y + b * e, e, e, c); } continue; }      // a letter with a bite out of it
                if (!l && !u && !on(i - 1, j - 1)) { pt(X, Y + q); pt(X + q, Y); } else pt(X, Y); if (!r && !u && !on(i + 1, j - 1)) { pt(X + p - q, Y); pt(X + p, Y + q); } else pt(X + p, Y); if (!r && !d && !on(i + 1, j + 1)) { pt(X + p, Y + p - q); pt(X + p - q, Y + p); } else pt(X + p, Y + p); if (!l && !d && !on(i - 1, j + 1)) { pt(X + q, Y + p); pt(X, Y + p - q); } else pt(X, Y + p);
                // two pixels that only meet at a corner get a small bridge
                for (int sd = -1; sd <= 1; sd += 2) if (on(i + sd, j + 1) && !on(i + sd, j) && !d) { float jx = sd > 0 ? X + p : X, jy = Y + p, w = p * 0.36f; tri(jx, jy, jx + sd * w, jy, jx, jy - w, c); tri(jx, jy, jx - sd * w, jy, jx, jy + w, c); }
                for (int t = 1; t + 1 < n; t++) tri(P[0], P[1], P[t * 2], P[t * 2 + 1], P[t * 2 + 2], P[t * 2 + 3], c);
            }
            x += (glyphW(*s) + 1) * p;
        }
    }
    void text(float x, float y, const char* s, float size, Col c, int align = 0) { float p = px(size); if (align) x -= textW(s) * p * (align == 1 ? 0.5f : 1.0f); letters(x + p * 0.6f, y + p * 0.6f, s, p, C(0, 0, 0, c.a * 0.75f)); letters(x, y, s, p, c); }      // y: top of the capitals, size: one of its 7 rows
    void textf(float x, float y, float size, Col c, int align, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x, y, b, size, c, align); }
    void biteHole(float x, float y, float r, u32 seed, Col c) { float px_ = 0, py = 0; int n = 72; for (int i = 0; i <= n; i++) { float a = i * 2 * PI / n, q = r * (0.90f + 0.13f * fabsf(sinf(a * 5.5f + seed))), X = x + cosf(a) * q * 1.18f, Y = y + sinf(a) * q * 0.92f; if (i) tri(x, y, px_, py, X, Y, c); px_ = X; py = Y; } }
};
