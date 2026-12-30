// ui.h - HUD drawing. The font is "Spoil": fat round strokes, as if pressed into clay with a thumb, never quite the same width twice.
#pragma once
#include "render.h"

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col hexC(u32 h, float a = 1) { return C((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, a); }

// each glyph: strokes separated by spaces, each stroke a run of x y digit pairs on a grid 5 wide and 7 high, y down
static const char* spoil(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    switch (c) {
    case 'A': return "060110304146 0343"; case 'B': return "0333424130000636454433"; case 'C': return "4130100105163645"; case 'D': return "00304145360600"; case 'E': return "40000646 0333"; case 'F': return "400006 0333";
    case 'G': return "41301001051636454323"; case 'H': return "0006 4046 0343"; case 'I': return "0006"; case 'J': return "4045361605"; case 'K': return "0006 400346"; case 'L': return "000646"; case 'M': return "0600234046"; case 'N': return "06004640";
    case 'O': return "100105163645413010"; case 'P': return "06003041423303"; case 'Q': return "100105163645413010 2447"; case 'R': return "06003041423303 2346"; case 'S': return "413010010213334445361605"; case 'T': return "0040 2026"; case 'U': return "000516364540";
    case 'V': return "002640"; case 'W': return "0016233640"; case 'X': return "0046 4006"; case 'Y': return "002340 2326"; case 'Z': return "00400646";
    case '0': return "100105163645413010"; case '1': return "011016"; case '2': return "01103041420646"; case '3': return "01103041423313 334445361605"; case '4': return "36300444"; case '5': return "400003334445361605"; case '6': return "4130100105163645443303";
    case '7': return "004016"; case '8': return "13020110304142331304051636454433"; case '9': return "4313020110304145361605"; case '.': return "0606"; case ',': return "0607"; case ':': return "0202 0505"; case '-': return "0333"; case '+': return "0343 2125"; case '/': return "0640"; case '$': return "413010010213334445361605 2027"; case '%': return "4006 0101 4545"; case '!': return "0004 0606"; case '?': return "0110304142332324 2626"; case '\'': return "0001"; case '(': return "10010516"; case ')': return "00111506"; }
    return "";
}
struct Ui {
    std::vector<UiV>* v = 0; float W = 1920, H = 1080, k = 1;      // laid out in 1080 lines, whatever the window is
    void begin(std::vector<UiV>& o, int w, int h) { v = &o; o.clear(); k = h / 1080.0f; H = 1080; W = w / k; }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Col c) { UiV a = { ax * k, ay * k, c.r, c.g, c.b, c.a }, b = a, d = a; b.x = bx * k; b.y = by * k; d.x = cx * k; d.y = cy * k; v->push_back(a); v->push_back(b); v->push_back(d); }
    void quad(const float* p, Col c) { tri(p[0], p[1], p[2], p[3], p[4], p[5], c); tri(p[0], p[1], p[4], p[5], p[6], p[7], c); }
    void rect(float x, float y, float w, float h, Col c) { float p[8] = { x, y, x + w, y, x + w, y + h, x, y + h }; quad(p, c); }
    void line(float ax, float ay, float bx, float by, float w, Col c) { float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; dx *= w / 2 / l; dy *= w / 2 / l; float p[8] = { ax - dy, ay + dx, bx - dy, by + dx, bx + dy, by - dx, ax + dy, ay - dx }; quad(p, c); }
    void ring(float x, float y, float r, float w, float a0, float a1, Col c) { int n = 40; for (int i = 0; i < n; i++) { float a = lerpf(a0, a1, i / (float)n), b = lerpf(a0, a1, (i + 1) / (float)n), q = r + w; float p[8] = { x + sinf(a) * r, y - cosf(a) * r, x + sinf(b) * r, y - cosf(b) * r, x + sinf(b) * q, y - cosf(b) * q, x + sinf(a) * q, y - cosf(a) * q }; quad(p, c); } }
    void disc(float x, float y, float r, Col c) { ring(x, y, 0, r, 0, 2 * PI, c); }

    static const int SPACE = 3; static constexpr float GAP = 1.75f, SLANT = 0;
    static float glyphW(char c) { if (c == ' ') return (float)SPACE; const char* s = spoil(c); int m = 0, i = 0; for (; *s; s++) { if (*s == ' ') { i = 0; continue; } if (!(i & 1)) m = tmax(m, *s - '0'); i++; } return m + GAP; }
    static float width(const char* s, float h) { float w = 0; for (; *s; s++) w += glyphW(*s); return tmax(0.0f, w - GAP + 1) * h / 7; }      // h: height of the capitals
    void stroke(float ax, float ay, float bx, float by, float hw, float, float, Col c) {      // a thumb pulled from a to b
        float r0 = hw * (1.02f + .12f * sinf(ax * 1.7f + ay)), r1 = hw * (.98f + .12f * sinf(bx * 2.3f + by)), dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy), a0 = l > 1e-3f ? atan2f(dy, dx) + PI / 2 : 0;
        const int M = hw > 3 ? 7 : hw > 1.6f ? 4 : 2; float px[16], py[16]; int n = 0; for (int i = 0; i <= M; i++, n++) { float a = a0 + PI * i / M; px[n] = ax + cosf(a) * r0; py[n] = ay + sinf(a) * r0; } for (int i = 0; i <= M; i++, n++) { float a = a0 + PI + PI * i / M; px[n] = bx + cosf(a) * r1; py[n] = by + sinf(a) * r1; }
        for (int i = 1; i + 1 < n; i++) tri(px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], c);
    }    void text(float x, float y, const char* s, float h, Col c, int align = 0) {      // y: top of the capitals
        float e = h / 7; if (align) x -= width(s, h) * (align == 1 ? 0.5f : 1.0f); float hw = e * 0.60f, hh = e * 0.60f, base = y + h; x += hw;
        for (; *s; s++) { const char* g = spoil(*s); float px = 0, py = 0; bool have = false; int runs = 0; for (; *g; g++) { if (*g == ' ') { have = false; continue; } if (!g[1]) break; float nx = x + (g[0] - '0') * e, ny = y + hh + (g[1] - '0') * (h - 2 * hh) / 6; g++; bool alone = !have && (!g[1] || g[1] == ' '); if (have || alone) stroke(have ? px : nx, have ? py : ny, nx, ny, hw, hh, base, c); px = nx; py = ny; have = true; runs++; } x += glyphW(*s) * e; }
    }
    void textf(float x, float y, float h, Col c, int align, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); text(x, y, b, h, c, align); }
};
