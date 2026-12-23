// font_datum.h - Datum, drawn for ggscapes. One round pen, like the lettering a surveyor traces onto a map with a stencil and a
// stylus. Every letter is a pen path on a grid: baseline 0, small letters 7 high, capitals 10, tails down to -3.
//   M x y  lift and move   L x y  line   Q cx cy x y  curve   O cx cy rx ry  oval
//   A cx cy rx ry from to  arc, joined on   a ...  arc, on its own (degrees)
#pragma once
#include "base.h"

struct DatumGlyph {
    char c;
    float w;
    const char* path;
};
static const DatumGlyph DATUM[] = {
    { ' ', 2, "" },
    { 'A', 7, "M0 0L3.5 10L7 0M1.2 3.4L5.8 3.4" },
    { 'B', 6, "M0 0L0 10L3.2 10A3.2 7.6 2.4 2.4 90 -90L0 5.2M3.2 5.2A3.4 2.6 2.6 2.6 90 -90L0 0" },
    { 'C', 7.2f, "a4 5 4 5 48 312" },
    { 'D', 7, "M0 0L0 10L2.5 10A2.5 5 4.5 5 90 -90L0 0" },
    { 'E', 5.4f, "M5.4 10L0 10L0 0L5.4 0M0 5.2L4.5 5.2" },
    { 'F', 5.2f, "M5.4 10L0 10L0 0M0 5.2L4.5 5.2" },
    { 'G', 7.6f, "a4 5 4 5 48 335L7.6 4.8L4.8 4.8" },
    { 'H', 7, "M0 0L0 10M7 0L7 10M0 5.2L7 5.2" },
    { 'I', 3, "M1.5 0L1.5 10M0 10L3 10M0 0L3 0" },
    { 'J', 4.6f, "M4.5 10L4.5 2.5A2.25 2.5 2.25 2.5 0 -170" },
    { 'K', 6.4f, "M0 0L0 10M6.2 10L0 3.8M2.2 6L6.5 0" },
    { 'L', 5, "M0 10L0 0L5.2 0" },
    { 'M', 8, "M0 0L0 10L4 3L8 10L8 0" },
    { 'N', 7, "M0 0L0 10L7 0L7 10" },
    { 'O', 8, "O4 5 4 5" },
    { 'P', 6, "M0 0L0 10L3.2 10A3.2 7.3 2.8 2.7 90 -90L0 4.6" },
    { 'Q', 8, "O4 5 4 5M5 2.6L8 -0.8" },
    { 'R', 6.2f, "M0 0L0 10L3.2 10A3.2 7.3 2.8 2.7 90 -90L0 4.6M3 4.6L6.2 0" },
    { 'S', 6, "M5.8 8.3Q5 10 3 10Q0.3 10 0.3 7.6Q0.3 5.7 3 5.1Q6 4.5 6 2.5Q6 0 3 0Q0.7 0 0 1.9" },
    { 'T', 7, "M0 10L7 10M3.5 10L3.5 0" },
    { 'U', 7, "M0 10L0 3.5A3.5 3.5 3.5 3.5 180 360L7 10" },
    { 'V', 7, "M0 10L3.5 0L7 10" },
    { 'W', 10, "M0 10L2.5 0L5 8L7.5 0L10 10" },
    { 'X', 6.6f, "M0 0L6.6 10M0 10L6.6 0" },
    { 'Y', 6.8f, "M0 10L3.4 4.8L6.8 10M3.4 4.8L3.4 0" },
    { 'Z', 6.4f, "M0 10L6.4 10L0 0L6.4 0" },
    { 'a', 5.2f, "O2.6 3.5 2.6 3.5M5.2 7L5.2 0" },
    { 'b', 5.2f, "M0 10L0 0O2.6 3.5 2.6 3.5" },
    { 'c', 4.7f, "a2.8 3.5 2.8 3.5 50 310" },
    { 'd', 5.2f, "M5.2 10L5.2 0O2.6 3.5 2.6 3.5" },
    { 'e', 5.4f, "M0.1 3.7L5.4 3.7A2.7 3.5 2.7 3.5 3 318" },
    { 'f', 3.2f, "M1.2 0L1.2 7.6A3.2 7.6 2 2.4 180 80M0 7L3.2 7" },
    { 'g', 5.2f, "O2.6 3.5 2.6 3.5M5.2 7L5.2 -0.6A2.7 -0.6 2.5 2.4 0 -150" },
    { 'h', 5, "M0 0L0 10M0 4.4A2.5 4.4 2.5 2.6 180 0L5 0" },
    { 'i', 0, "M0 0L0 7M0 9.7L0 9.8" },
    { 'j', 1.6f, "M1.6 7L1.6 -1A0 -1 1.6 2 0 -90M1.6 9.7L1.6 9.8" },
    { 'k', 4.6f, "M0 0L0 10M4.5 7L0 2.7M1.7 4.3L4.8 0" },
    { 'l', 1.2f, "M0 10L0 1.4A1.4 1.4 1.4 1.4 180 270" },
    { 'm', 8.4f, "M0 0L0 7M0 4.8A2.1 4.8 2.1 2.2 180 0L4.2 0M4.2 4.8A6.3 4.8 2.1 2.2 180 0L8.4 0" },
    { 'n', 5, "M0 0L0 7M0 4.4A2.5 4.4 2.5 2.6 180 0L5 0" },
    { 'o', 5.4f, "O2.7 3.5 2.7 3.5" },
    { 'p', 5.2f, "M0 7L0 -3O2.6 3.5 2.6 3.5" },
    { 'q', 5.2f, "M5.2 7L5.2 -3O2.6 3.5 2.6 3.5" },
    { 'r', 2.9f, "M0 0L0 7M0 4.4A2.5 4.4 2.5 2.6 180 75" },
    { 's', 4.4f, "M4.2 5.8Q3.6 7 2.2 7Q0.3 7 0.3 5.4Q0.3 4 2.2 3.6Q4.4 3.1 4.4 1.7Q4.4 0 2.2 0Q0.6 0 0 1.3" },
    { 't', 3.3f, "M1.3 9.4L1.3 1.6A3 1.6 1.7 1.6 180 285M0 7L3.3 7" },
    { 'u', 5, "M0 7L0 2.6A2.5 2.6 2.5 2.6 180 360M5 7L5 0" },
    { 'v', 5, "M0 7L2.5 0L5 7" },
    { 'w', 7.6f, "M0 7L1.9 0L3.8 6L5.7 0L7.6 7" },
    { 'x', 4.8f, "M0 0L4.8 7M0 7L4.8 0" },
    { 'y', 5.2f, "M0 7L2.6 0M5.2 7L2.4 -1.5Q1.8 -3 0.2 -3" },
    { 'z', 4.6f, "M0 7L4.6 7L0 0L4.6 0" },
    { '0', 6, "O3 5 3 5" },
    { '1', 3.4f, "M0.4 7.8L2.8 10L2.8 0" },
    { '2', 6, "M0.3 7.6Q0.6 10 3.1 10Q5.8 10 5.8 7.4Q5.8 5.6 3.6 3.6L0 0L6 0" },
    { '3', 6, "M0.5 10L5.6 10L2.6 6.2Q6 6.2 6 3.2Q6 0 2.8 0Q0.6 0 0 1.9" },
    { '4', 6.2f, "M4.6 0L4.6 10L0 3L6.2 3" },
    { '5', 6, "M5.4 10L0.9 10L0.5 5.6Q1.5 6.4 3 6.4Q6 6.4 6 3.2Q6 0 2.8 0Q0.6 0 0 1.7" },
    { '6', 6, "O3 3.1 3 3.1M0.05 3.4Q0.1 8 4.6 10" },
    { '7', 6, "M0 10L6 10L2.2 0" },
    { '8', 6, "O3 7.6 2.5 2.4O3 2.6 3 2.6" },
    { '9', 6, "O3 6.9 3 3.1M5.95 6.6Q5.9 2 1.4 0" },
    { '.', 0, "M0 0L0 0.1" },
    { ',', 0.6f, "M0.6 0.2L0 -1.8" },
    { ':', 0, "M0 0.2L0 0.3M0 5.8L0 5.9" },
    { ';', 0.6f, "M0.6 0.2L0 -1.8M0.6 5.8L0.6 5.9" },
    { '!', 0, "M0 10L0 3.2M0 0L0 0.1" },
    { '?', 5, "M0 7.8Q0.4 10 2.6 10Q5 10 5 7.8Q5 6.2 3.6 5.2Q2.5 4.4 2.5 3M2.5 0L2.5 0.1" },
    { '\'', 0, "M0 10L0 7.6" },
    { '"', 2, "M0 10L0 7.6M2 10L2 7.6" },
    { '-', 3.4f, "M0 3.7L3.4 3.7" },
    { '+', 5.4f, "M0 4L5.4 4M2.7 6.7L2.7 1.3" },
    { '=', 5, "M0 5.2L5 5.2M0 2.6L5 2.6" },
    { '/', 4.4f, "M0 -1L4.4 10.6" },
    { '\\', 4.4f, "M4.4 -1L0 10.6" },
    { '(', 2, "M2 11Q-0.9 4.5 2 -2" },
    { ')', 2, "M0 11Q2.9 4.5 0 -2" },
    { '[', 2, "M2 11L0 11L0 -2L2 -2" },
    { ']', 2, "M0 11L2 11L2 -2L0 -2" },
    { '%', 8, "O1.7 8.2 1.7 1.8O6.3 1.8 1.7 1.8M7 10L1 0" },
    { '#', 6.6f, "M1.6 0L2.6 10M4.4 0L5.4 10M0.2 3.2L6.4 3.2M0.6 6.8L6.8 6.8" },
    { '&', 7, "M7 0L2 6.6Q1 8 1.6 9.2Q2.2 10 3.2 10Q4.8 10 4.8 8.4Q4.8 7 2.6 5.6Q0 4 0 2.4Q0 0 2.8 0Q5.8 0 6.6 4" },
    { '<', 4, "M4 7L0 3.7L4 0.4" },
    { '>', 4, "M0 7L4 3.7L0 0.4" },
    { '_', 6, "M0 -1.6L6 -1.6" },
    { '*', 4, "M2 10L2 6M0.2 9L3.8 7M3.8 9L0.2 7" },
    { '@', 9, "O4.4 4 1.9 2.3M6.3 6.3L6.3 3Q6.3 1.6 7.6 1.8Q9 2.4 9 5Q9 10 4.6 10Q0 10 0 4.4Q0 -1.4 4.8 -1.4Q6.4 -1.4 7.6 -0.6" },
    { '|', 0, "M0 11L0 -2" },
    { '^', 4.4f, "M0 6.6L2.2 10L4.4 6.6" },
    { '~', 5, "M0 3.4Q1.2 5.2 2.5 4Q3.8 2.8 5 4.6" },
};

struct Datum { // drawn at the exact sizes the interface uses, with its lines on whole pixels
    struct G {
        float u0, v0, u1, v1;
        int w, h, ox, oy;
        float adv;
    };
    struct Size {
        int cap, x, tail;
        float wide, pen, gap;
        G g[128];
    };
    static const int N = 4;
    Size s[N];
    int W, H;
    std::vector<u8> px;
    struct Seg {
        float ax, ay, bx, by;
    };
    static void path(const char* p, std::vector<Seg>& out) {
        float x = 0, y = 0;
        auto num = [&]() {
            char* e;
            float v = strtof(p, &e);
            p = e;
            return v;
        };
        auto to = [&](float a, float b) {
            Seg q = { x, y, a, b };
            out.push_back(q);
            x = a;
            y = b;
        };
        while (*p) {
            char c = *p++;
            if (c == ' ') continue;
            if (c == 'M') {
                x = num();
                y = num();
            } else if (c == 'L') {
                float a = num(), b = num();
                to(a, b);
            } else if (c == 'Q') {
                float cx = num(), cy = num(), a = num(), b = num(), x0 = x, y0 = y;
                for (int i = 1; i <= 10; i++) {
                    float t = i / 10.0f, u = 1 - t;
                    to(u * u * x0 + 2 * u * t * cx + t * t * a, u * u * y0 + 2 * u * t * cy + t * t * b);
                }
            } else {
                float cx = num(), cy = num(), rx = num(), ry = num(), f = 0, g = 360;
                if (c != 'O') {
                    f = num();
                    g = num();
                }
                f *= PI / 180;
                g *= PI / 180;
                if (c == 'A')
                    to(cx + cosf(f) * rx, cy + sinf(f) * ry);
                else {
                    x = cx + cosf(f) * rx;
                    y = cy + sinf(f) * ry;
                }
                int n = 4 + (int)(fabsf(g - f) * 5);
                for (int i = 1; i <= n; i++) {
                    float a = f + (g - f) * i / n;
                    to(cx + cosf(a) * rx, cy + sinf(a) * ry);
                }
            }
        }
    }
    void build(float ui) {
        static const float CAP[N] = { 8, 10, 13, 24 }, WIDE[N] = { .80f, .96f, 1.26f, 2.3f }, PEN[N] = { 1.18f, 1.34f, 1.75f, 2.7f };
        W = 1024;
        H = 1024;
        px.assign(W * H, 0);
        int ax = 1, ay = 1, row = 0;
        for (int k = 0; k < N; k++) {
            Size& z = s[k];
            z.cap = (int)(CAP[k] * ui + .5f);
            z.x = (int)(z.cap * .7f + .5f);
            z.tail = (int)(z.cap * .3f + .5f);
            z.wide = WIDE[k] * ui;
            z.pen = PEN[k] * ui;
            z.gap = 2.35f * z.wide + z.pen * .25f;
            memset((void*)z.g, 0, sizeof z.g);
            for (const DatumGlyph& d : DATUM) {
                std::vector<Seg> sg;
                path(d.path, sg);
                auto up = [&](float y) { // stretch each band so baseline, small letters and capitals all land on a pixel row
                    if (y < 0) return y * z.tail / 3.0f;
                    if (y <= 7) return y * z.x / 7.0f;
                    return z.x + (y - 7) * (z.cap - z.x) / 3.0f;
                };
                float lo = 0, hi = d.w * z.wide;
                for (Seg& q : sg) {
                    q.ax *= z.wide;
                    q.bx *= z.wide;
                    q.ay = up(q.ay);
                    q.by = up(q.by);
                    lo = tmin(lo, tmin(q.ax, q.bx));
                    hi = tmax(hi, tmax(q.ax, q.bx));
                }
                int pad = (int)ceilf(z.pen) + 1, w = (int)ceilf(hi - lo) + pad * 2, h = z.cap + z.tail * 2 + pad * 2 + 2, ox = -pad + (int)floorf(lo);
                if (ax + w + 1 > W) {
                    ax = 1;
                    ay += row + 1;
                    row = 0;
                }
                if (ay + h + 1 > H) return;
                int baseRow = h - pad - z.tail - 1; // the pixel row the baseline runs along
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++) {
                        float fx = x + ox + .5f - .5f, fy = (float)(baseRow - y), best = 1e9f;
                        for (const Seg& q : sg) {
                            float dx = q.bx - q.ax, dy = q.by - q.ay, l2 = dx * dx + dy * dy, t = l2 > 1e-8f ? clampf(((fx - q.ax) * dx + (fy - q.ay) * dy) / l2, 0, 1) : 0,
                                  ex = fx - q.ax - dx * t, ey = fy - q.ay - dy * t;
                            best = tmin(best, ex * ex + ey * ey);
                        }
                        px[(ay + y) * W + ax + x] = (u8)(clampf(z.pen * .5f + .5f - sqrtf(best), 0, 1) * 255);
                    }
                G& g = z.g[(int)d.c];
                g.u0 = ax / (float)W;
                g.v0 = ay / (float)H;
                g.u1 = (ax + w) / (float)W;
                g.v1 = (ay + h) / (float)H;
                g.w = w;
                g.h = h;
                g.ox = ox;
                g.oy = -baseRow;
                g.adv = d.w * z.wide + z.gap;
                ax += w + 1;
                row = tmax(row, h);
            }
        }
    }
    float width(const char* t, int k) const {
        float w = 0;
        for (; *t; t++) w += s[k].g[(u8)*t & 127].adv;
        return w;
    }
};
