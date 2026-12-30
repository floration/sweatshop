// font_trace.h - Trace, drawn for ggshaders. One pen, only straight strokes, and every corner cut at 45 degrees, the way copper runs
// across a circuit board. Grid: baseline 0, small letters 7 high, capitals 10, tails down to -3.
//   M x y  lift and move   L x y  line   (numbers that follow go on with the same letter)
#pragma once
#include "base.h"

struct TraceGlyph {
    char c;
    float w;
    const char* path;
};
static const TraceGlyph TRACE[] = {
    { ' ', 2.2f, "" },
    { 'A', 6.4f, "M0 0L0 7L3 10L3.4 10L6.4 7L6.4 0M0 4L6.4 4" },
    { 'B', 6, "M0 0L0 10L4 10L5.6 8.4L5.6 6.8L4.2 5.4L0 5.4M4.2 5.4L6 3.6L6 1.8L4.2 0L0 0" },
    { 'C', 6, "M6 10L2.4 10L0 7.6L0 2.4L2.4 0L6 0" },
    { 'D', 6.4f, "M0 0L0 10L3.8 10L6.4 7.4L6.4 2.6L3.8 0L0 0" },
    { 'E', 5.4f, "M5.4 10L0 10L0 0L5.4 0M0 5.2L4.6 5.2" },
    { 'F', 5.2f, "M5.2 10L0 10L0 0M0 5.2L4.4 5.2" },
    { 'G', 6.4f, "M6.2 10L2.4 10L0 7.6L0 2.4L2.4 0L6.4 0L6.4 4.8L3.8 4.8" },
    { 'H', 6.4f, "M0 0L0 10M6.4 0L6.4 10M0 5.2L6.4 5.2" },
    { 'I', 2.4f, "M1.2 0L1.2 10M0 10L2.4 10M0 0L2.4 0" },
    { 'J', 4.8f, "M1.4 10L4.8 10L4.8 2L2.8 0L1.6 0L0 1.6" },
    { 'K', 6, "M0 0L0 10M6 10L1.2 5.2L0 5.2M1.2 5.2L6 0" },
    { 'L', 5, "M0 10L0 0L5 0" },
    { 'M', 8, "M0 0L0 10L0.6 10L4 5.6L7.4 10L8 10L8 0" },
    { 'N', 6.4f, "M0 0L0 10L0.4 10L6 0L6.4 0L6.4 10" },
    { 'O', 6.8f, "M2.4 0L0 2.4L0 7.6L2.4 10L4.4 10L6.8 7.6L6.8 2.4L4.4 0L2.4 0" },
    { 'P', 6, "M0 0L0 10L4 10L6 8L6 6.4L4 4.4L0 4.4" },
    { 'Q', 6.8f, "M2.4 0L0 2.4L0 7.6L2.4 10L4.4 10L6.8 7.6L6.8 2.4L4.4 0L2.4 0M4.2 2.6L7.4 -0.6" },
    { 'R', 6, "M0 0L0 10L4 10L6 8L6 6.6L4 4.6L0 4.6M2.6 4.6L6 0.6L6 0" },
    { 'S', 6, "M5.8 10L1.8 10L0 8.2L0 6.8L1.6 5.2L4.4 5.2L6 3.6L6 1.8L4.2 0L0.2 0" },
    { 'T', 6.4f, "M0 10L6.4 10M3.2 10L3.2 0" },
    { 'U', 6.4f, "M0 10L0 2.4L2.4 0L4 0L6.4 2.4L6.4 10" },
    { 'V', 6.4f, "M0 10L0 5.4L3.2 0L6.4 5.4L6.4 10" },
    { 'W', 8.8f, "M0 10L0 1.6L1.6 0L2.8 0L4.4 1.6L4.4 6.6M4.4 1.6L6 0L7.2 0L8.8 1.6L8.8 10" },
    { 'X', 6.4f, "M0 0L0 1.2L6.4 8.8L6.4 10M0 10L0 8.8L6.4 1.2L6.4 0" },
    { 'Y', 6.4f, "M0 10L0 8L3.2 4.8L6.4 8L6.4 10M3.2 4.8L3.2 0" },
    { 'Z', 6, "M0 10L6 10L6 8.8L0 1.2L0 0L6 0" },
    { 'a', 5, "M0.6 7L3.4 7L5 5.4L5 0L1.4 0L0 1.4L0 2.7L1.4 4.1L5 4.1" },
    { 'b', 5.2f, "M0 10L0 0L3.4 0L5.2 1.8L5.2 5.2L3.4 7L0 7" },
    { 'c', 4.6f, "M4.6 7L1.8 7L0 5.2L0 1.8L1.8 0L4.6 0" },
    { 'd', 5.2f, "M5.2 10L5.2 0L1.8 0L0 1.8L0 5.2L1.8 7L5.2 7" },
    { 'e', 5.2f, "M0 3.7L5.2 3.7L5.2 5.2L3.4 7L1.8 7L0 5.2L0 1.8L1.8 0L4.8 0" },
    { 'f', 3.4f, "M1.2 0L1.2 8.4L2.8 10L3.8 10M0 7L3.4 7" },
    { 'g', 5.2f, "M5.2 0L1.8 0L0 1.8L0 5.2L1.8 7L5.2 7L5.2 -1.2L3.4 -3L0.6 -3" },
    { 'h', 5, "M0 0L0 10M0 7L3.2 7L5 5.2L5 0" },
    { 'i', 0, "M0 0L0 7M0 9.7L0 9.8" },
    { 'j', 1.6f, "M1.6 7L1.6 -1.6L0.2 -3M1.6 9.7L1.6 9.8" },
    { 'k', 4.8f, "M0 0L0 10M4.6 7L1.2 3.7L0 3.7M1.2 3.7L4.8 0" },
    { 'l', 1.4f, "M0 10L0 1.4L1.4 0" },
    { 'm', 8, "M0 0L0 7L2.8 7L4 5.8L4 0M4 5.8L5.2 7L6.6 7L8 5.6L8 0" },
    { 'n', 5, "M0 0L0 7L3.2 7L5 5.2L5 0" },
    { 'o', 5.2f, "M1.8 0L0 1.8L0 5.2L1.8 7L3.4 7L5.2 5.2L5.2 1.8L3.4 0L1.8 0" },
    { 'p', 5.2f, "M0 -3L0 7L3.4 7L5.2 5.2L5.2 1.8L3.4 0L0 0" },
    { 'q', 5.2f, "M5.2 -3L5.2 7L1.8 7L0 5.2L0 1.8L1.8 0L5.2 0" },
    { 'r', 3.2f, "M0 0L0 7M0 5.2L1.8 7L3.2 7" },
    { 's', 4.6f, "M4.4 7L1.4 7L0 5.6L0 5L1.3 3.7L3.3 3.7L4.6 2.4L4.6 1.4L3.2 0L0.2 0" },
    { 't', 3.4f, "M1.2 9.4L1.2 1.6L2.8 0L3.6 0M0 7L3.4 7" },
    { 'u', 5, "M0 7L0 1.8L1.8 0L5 0L5 7" },
    { 'v', 5, "M0 7L0 4.2L2.5 0L5 4.2L5 7" },
    { 'w', 7.6f, "M0 7L0 1.4L1.4 0L2.4 0L3.8 1.4L3.8 5M3.8 1.4L5.2 0L6.2 0L7.6 1.4L7.6 7" },
    { 'x', 4.8f, "M0 0L4.8 7M0 7L4.8 0" },
    { 'y', 5, "M0 7L0 1.8L1.8 0L5 0M5 7L5 -1.2L3.2 -3L0.8 -3" },
    { 'z', 4.6f, "M0 7L4.6 7L0 0L4.6 0" },
    { '0', 6, "M2 0L0 2L0 8L2 10L4 10L6 8L6 2L4 0L2 0M2.4 3.6L3.6 6.4" },
    { '1', 3, "M0 8L2 10L2 0" },
    { '2', 5.8f, "M0 10L4 10L5.8 8.2L5.8 6.2L0 0.8L0 0L5.8 0" },
    { '3', 5.8f, "M0.2 10L4 10L5.6 8.4L5.6 6.8L4.2 5.4L2 5.4M4.2 5.4L5.8 3.8L5.8 1.8L4 0L0 0" },
    { '4', 6, "M4.6 0L4.6 10L4 10L0 4.4L0 3L6 3" },
    { '5', 5.8f, "M5.4 10L0.2 10L0.2 6L4 6L5.8 4.2L5.8 1.8L4 0L0 0" },
    { '6', 5.8f, "M5 10L2.6 10L0 7.4L0 1.8L1.8 0L4 0L5.8 1.8L5.8 4.2L4 6L0 6" },
    { '7', 5.6f, "M0 10L5.6 10L5.6 8.6L2 3.4L2 0" },
    { '8', 5.8f, "M1.6 5.4L0.2 6.8L0.2 8.4L1.8 10L4 10L5.6 8.4L5.6 6.8L4.2 5.4L1.6 5.4L0 3.8L0 1.8L1.8 0L4 0L5.8 1.8L5.8 3.8L4.2 5.4" },
    { '9', 5.8f, "M0.8 0L3.2 0L5.8 2.6L5.8 8.2L4 10L1.8 10L0 8.2L0 5.8L1.8 4L5.8 4" },
    { '.', 0, "M0 0L0 0.1" },
    { ',', 0.8f, "M0.8 0.4L0.8 -0.4L0 -1.6" },
    { ':', 0, "M0 0.6L0 0.7M0 5.8L0 5.9" },
    { ';', 0.8f, "M0.8 0.4L0.8 -0.4L0 -1.6M0.8 5.8L0.8 5.9" },
    { '!', 0, "M0 10L0 3.2M0 0L0 0.1" },
    { '?', 4.8f, "M0 10L3.2 10L4.8 8.4L4.8 6.8L2.2 4.4L2.2 3M2.2 0L2.2 0.1" },
    { '\'', 0, "M0 10L0 7.6" },
    { '"', 2, "M0 10L0 7.6M2 10L2 7.6" },
    { '-', 3.4f, "M0 3.7L3.4 3.7" },
    { '+', 5.2f, "M0 4L5.2 4M2.6 6.6L2.6 1.4" },
    { '=', 5, "M0 5.2L5 5.2M0 2.6L5 2.6" },
    { '/', 4.4f, "M0 -1L4.4 10.6" },
    { '\\', 4.4f, "M4.4 -1L0 10.6" },
    { '(', 2, "M2 11L0 9L0 0L2 -2" },
    { ')', 2, "M0 11L2 9L2 0L0 -2" },
    { '[', 2, "M2 11L0 11L0 -2L2 -2" },
    { ']', 2, "M0 11L2 11L2 -2L0 -2" },
    { '{', 2.6f, "M2.6 11L1.4 9.8L1.4 5.8L0 4.5L1.4 3.2L1.4 -0.8L2.6 -2" },
    { '}', 2.6f, "M0 11L1.2 9.8L1.2 5.8L2.6 4.5L1.2 3.2L1.2 -0.8L0 -2" },
    { '%', 7.4f, "M1 6.6L0 7.6L0 9L1 10L2 10L3 9L3 7.6L2 6.6L1 6.6M5.4 0L4.4 1L4.4 2.4L5.4 3.4L6.4 3.4L7.4 2.4L7.4 1L6.4 0L5.4 0M6.6 10L0.8 0" },
    { '#', 6.6f, "M1.6 0L2.6 10M4.4 0L5.4 10M0.2 3.2L6.4 3.2M0.6 6.8L6.8 6.8" },
    { '&', 6.6f, "M6.6 0L1 6.4L1 8.6L2.4 10L3.4 10L4.6 8.8L4.6 7.4L0 3.2L0 1.8L1.8 0L3.6 0L6.4 3.4" },
    { '<', 4, "M4 7L0 3.7L4 0.4" },
    { '>', 4, "M0 7L4 3.7L0 0.4" },
    { '_', 5.6f, "M0 -1.6L5.6 -1.6" },
    { '*', 4, "M2 10L2 6M0.2 9L3.8 7M3.8 9L0.2 7" },
    { '@', 8, "M5.8 2.6L5.8 6.2L3.6 6.2L2.4 5L2.4 3.8L3.6 2.6L8 2.6L8 7.6L5.6 10L2.4 10L0 7.6L0 1L2.4 -1.4L6.8 -1.4" },
    { '|', 0, "M0 11L0 -2" },
    { '^', 4.4f, "M0 7.4L2.2 10L4.4 7.4" },
    { '~', 5, "M0 3.4L1.2 4.6L3.8 3L5 4.2" },
};
struct TraceSeg {
    float ax, ay, bx, by;
};
static void tracePath(const char* p, std::vector<TraceSeg>& out) {
    float x = 0, y = 0;
    while (*p) {
        char c = *p++;
        if (c == ' ') continue;
        char* e;
        float a = strtof(p, &e), b = strtof(e, &e);
        p = e;
        if (c == 'L') out.push_back({ x, y, a, b });
        x = a;
        y = b;
    }
}
// A word as strokes: capitals 1 high, standing in the middle of 0,0
static std::vector<TraceSeg> traceWord(const std::string& t) {
    std::vector<TraceSeg> o;
    float at = 0;
    for (char ch : t)
        for (const TraceGlyph& g : TRACE)
            if (g.c == ch) {
                size_t n = o.size();
                tracePath(g.path, o);
                for (; n < o.size(); n++) {
                    o[n].ax = (o[n].ax + at) * .1f;
                    o[n].bx = (o[n].bx + at) * .1f;
                    o[n].ay = o[n].ay * .1f - .5f;
                    o[n].by = o[n].by * .1f - .5f;
                }
                at += g.w + 2.8f;
            }
    float w = (at - 2.8f) * .05f;
    for (TraceSeg& s : o) {
        s.ax -= w;
        s.bx -= w;
    }
    return o;
}

struct Trace { // drawn at the exact sizes the interface uses, with its lines on whole pixels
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
    struct Pix { // the interface letters of ggeocities, one bit per pixel
        int top, adv[95];
        u32 rows[95][20];
    };
    void build(float ui, const Pix& p) { // whole pixels only: every letter is the original one, once or several times as big
        const int q = tmax(1, (int)(ui + .5f));
        W = H = 1024;
        px.assign(W * H, 0);
        int ax = 1, ay = 1;
        for (int k = 0; k < N; k++) {
            const int m = k == TITLE_ ? q * 2 : q;
            Size& z = s[k];
            z.cap = 9 * m;
            z.x = 6 * m;
            z.tail = 3 * m;
            z.wide = z.pen = z.gap = (float)m;
            memset((void*)z.g, 0, sizeof z.g);
            if (k && k < TITLE_) { // small, normal and heading are the same size
                s[k] = s[0];
                continue;
            }
            for (int c = 0; c < 95; c++) {
                const int w = tmax(1, p.adv[c]) * m, h = 20 * m;
                if (ax + w + 1 > W) ax = 1, ay += h + 1;
                if (ay + h + 1 > H) return;
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++) px[(ay + y) * W + ax + x] = p.rows[c][y / m] >> (x / m) & 1 ? 255 : 0;
                G& g = z.g[c + 32];
                g = { ax / (float)W, ay / (float)H, (ax + w) / (float)W, (ay + h) / (float)H, w, h, 0, 1 - (p.top + 9) * m, (float)p.adv[c] * m };
                ax += w + 1;
            }
            ax = 1;
            ay += 20 * m + 1;
        }
    }
    static const int TITLE_ = 3;
    void build(float ui) {
        static const float CAP[N] = { 8, 10, 13, 26 }, WIDE[N] = { .80f, .95f, 1.26f, 2.4f }, PEN[N] = { 1.15f, 1.3f, 1.75f, 3.2f };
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
            z.gap = 2.4f * z.wide + z.pen * .25f;
            memset((void*)z.g, 0, sizeof z.g);
            for (const TraceGlyph& d : TRACE) {
                std::vector<TraceSeg> sg;
                tracePath(d.path, sg);
                auto up = [&](float y) { // stretch each band so baseline, small letters and capitals all land on a pixel row
                    if (y < 0) return y * z.tail / 3.0f;
                    if (y <= 7) return y * z.x / 7.0f;
                    return z.x + (y - 7) * (z.cap - z.x) / 3.0f;
                };
                float lo = 0, hi = d.w * z.wide;
                for (TraceSeg& q : sg) {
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
                int base = h - pad - z.tail - 1; // the pixel row the baseline runs along
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++) {
                        float fx = (float)(x + ox), fy = (float)(base - y), best = 1e9f;
                        for (const TraceSeg& q : sg) {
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
                g.oy = -base;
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
