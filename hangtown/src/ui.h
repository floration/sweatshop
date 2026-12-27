// ui.h - 2D drawing: a 5x7 bitmap font and rectangles, straight onto the low-resolution picture.
#pragma once
#include "render.h"

static const u8 FONT[95][5] = { { 0, 0, 0, 0, 0 },
                                { 0, 0, 0x5F, 0, 0 },
                                { 0, 7, 0, 7, 0 },
                                { 0x14, 0x7F, 0x14, 0x7F, 0x14 },
                                { 0x24, 0x2A, 0x7F, 0x2A, 0x12 },
                                { 0x23, 0x13, 0x08, 0x64, 0x62 },
                                { 0x36, 0x49, 0x56, 0x20, 0x50 },
                                { 0, 0x08, 0x07, 0x03, 0 },
                                { 0, 0x1C, 0x22, 0x41, 0 },
                                { 0, 0x41, 0x22, 0x1C, 0 },
                                { 0x2A, 0x1C, 0x7F, 0x1C, 0x2A },
                                { 8, 8, 0x3E, 8, 8 },
                                { 0, 0x80, 0x70, 0x30, 0 },
                                { 8, 8, 8, 8, 8 },
                                { 0, 0, 0x60, 0x60, 0 },
                                { 0x20, 0x10, 8, 4, 2 },
                                { 0x3E, 0x51, 0x49, 0x45, 0x3E },
                                { 0, 0x42, 0x7F, 0x40, 0 },
                                { 0x72, 0x49, 0x49, 0x49, 0x46 },
                                { 0x21, 0x41, 0x49, 0x4D, 0x33 },
                                { 0x18, 0x14, 0x12, 0x7F, 0x10 },
                                { 0x27, 0x45, 0x45, 0x45, 0x39 },
                                { 0x3C, 0x4A, 0x49, 0x49, 0x31 },
                                { 0x41, 0x21, 0x11, 9, 7 },
                                { 0x36, 0x49, 0x49, 0x49, 0x36 },
                                { 0x46, 0x49, 0x49, 0x29, 0x1E },
                                { 0, 0, 0x14, 0, 0 },
                                { 0, 0x40, 0x34, 0, 0 },
                                { 0, 8, 0x14, 0x22, 0x41 },
                                { 0x14, 0x14, 0x14, 0x14, 0x14 },
                                { 0, 0x41, 0x22, 0x14, 8 },
                                { 2, 1, 0x59, 9, 6 },
                                { 0x3E, 0x41, 0x5D, 0x59, 0x4E },
                                { 0x7C, 0x12, 0x11, 0x12, 0x7C },
                                { 0x7F, 0x49, 0x49, 0x49, 0x36 },
                                { 0x3E, 0x41, 0x41, 0x41, 0x22 },
                                { 0x7F, 0x41, 0x41, 0x41, 0x3E },
                                { 0x7F, 0x49, 0x49, 0x49, 0x41 },
                                { 0x7F, 9, 9, 9, 1 },
                                { 0x3E, 0x41, 0x41, 0x51, 0x73 },
                                { 0x7F, 8, 8, 8, 0x7F },
                                { 0, 0x41, 0x7F, 0x41, 0 },
                                { 0x20, 0x40, 0x41, 0x3F, 1 },
                                { 0x7F, 8, 0x14, 0x22, 0x41 },
                                { 0x7F, 0x40, 0x40, 0x40, 0x40 },
                                { 0x7F, 2, 0x1C, 2, 0x7F },
                                { 0x7F, 4, 8, 0x10, 0x7F },
                                { 0x3E, 0x41, 0x41, 0x41, 0x3E },
                                { 0x7F, 9, 9, 9, 6 },
                                { 0x3E, 0x41, 0x51, 0x21, 0x5E },
                                { 0x7F, 9, 0x19, 0x29, 0x46 },
                                { 0x26, 0x49, 0x49, 0x49, 0x32 },
                                { 3, 1, 0x7F, 1, 3 },
                                { 0x3F, 0x40, 0x40, 0x40, 0x3F },
                                { 0x1F, 0x20, 0x40, 0x20, 0x1F },
                                { 0x3F, 0x40, 0x38, 0x40, 0x3F },
                                { 0x63, 0x14, 8, 0x14, 0x63 },
                                { 3, 4, 0x78, 4, 3 },
                                { 0x61, 0x59, 0x49, 0x4D, 0x43 },
                                { 0, 0x7F, 0x41, 0x41, 0x41 },
                                { 2, 4, 8, 0x10, 0x20 },
                                { 0, 0x41, 0x41, 0x41, 0x7F },
                                { 4, 2, 1, 2, 4 },
                                { 0x40, 0x40, 0x40, 0x40, 0x40 },
                                { 0, 3, 7, 8, 0 },
                                { 0x20, 0x54, 0x54, 0x78, 0x40 },
                                { 0x7F, 0x28, 0x44, 0x44, 0x38 },
                                { 0x38, 0x44, 0x44, 0x44, 0x28 },
                                { 0x38, 0x44, 0x44, 0x28, 0x7F },
                                { 0x38, 0x54, 0x54, 0x54, 0x18 },
                                { 0, 8, 0x7E, 9, 2 },
                                { 0x18, 0xA4, 0xA4, 0x9C, 0x78 },
                                { 0x7F, 8, 4, 4, 0x78 },
                                { 0, 0x44, 0x7D, 0x40, 0 },
                                { 0x20, 0x40, 0x40, 0x3D, 0 },
                                { 0x7F, 0x10, 0x28, 0x44, 0 },
                                { 0, 0x41, 0x7F, 0x40, 0 },
                                { 0x7C, 4, 0x78, 4, 0x78 },
                                { 0x7C, 8, 4, 4, 0x78 },
                                { 0x38, 0x44, 0x44, 0x44, 0x38 },
                                { 0xFC, 0x18, 0x24, 0x24, 0x18 },
                                { 0x18, 0x24, 0x24, 0x18, 0xFC },
                                { 0x7C, 8, 4, 4, 8 },
                                { 0x48, 0x54, 0x54, 0x54, 0x24 },
                                { 4, 4, 0x3F, 0x44, 0x24 },
                                { 0x3C, 0x40, 0x40, 0x20, 0x7C },
                                { 0x1C, 0x20, 0x40, 0x20, 0x1C },
                                { 0x3C, 0x40, 0x30, 0x40, 0x3C },
                                { 0x44, 0x28, 0x10, 0x28, 0x44 },
                                { 0x4C, 0x90, 0x90, 0x90, 0x7C },
                                { 0x44, 0x64, 0x54, 0x4C, 0x44 },
                                { 0, 8, 0x36, 0x41, 0 },
                                { 0, 0, 0x77, 0, 0 },
                                { 0, 0x41, 0x36, 8, 0 },
                                { 2, 1, 2, 4, 2 } };

struct Col {
    float r, g, b, a;
};
static inline Col C(float r, float g, float b, float a = 1) {
    Col c = { r, g, b, a };
    return c;
}
static inline Col fade(Col c, float a) {
    c.a *= a;
    return c;
}
static const Col PAPER = { .99f, .95f, .86f, 1 }, DUSK = { .72f, .74f, .76f, 1 }, LIP = { 1.0f, .68f, .26f, 1 },
                 LIME = { .74f, 1.0f, .22f, 1 }, HURT = { 1.0f, .26f, .24f, 1 }, INK = { .05f, .07f, .10f, 1 };

static bool g_uiCheck;
static int g_uiOut;
static float g_box[4]; // layout test: counts anything drawn outside the current box
struct Ui {
    std::vector<UiV>* v;
    int W, H;
    void within(float x, float y, float w, float h) {
        g_box[0] = x;
        g_box[1] = y;
        g_box[2] = x + w;
        g_box[3] = y + h;
    }
    void whole() { within(0, 0, (float)W, (float)H); }
    // Breaks text at spaces to fit `chars` per line; returns the number of lines.
    int wrap(float x, float y, const char* s, int chars, float lh, Col c, int k) {
        int n = 0;
        while (*s) {
            int l = (int)strlen(s), e = l;
            if (l > chars) {
                e = chars;
                while (e > 0 && s[e] != ' ') e--;
                if (!e) e = chars;
            }
            char b[96];
            snprintf(b, sizeof b, "%.*s", tmin(e, 95), s);
            text(x, y + n * lh, b, c, k);
            n++;
            s += e;
            while (*s == ' ') s++;
        }
        return n;
    }
    void rect(float x, float y, float w, float h, Col c) {
        if (g_uiCheck && c.a > .01f &&
            (x < g_box[0] - .6f || y < g_box[1] - .6f || x + w > g_box[2] + .6f || y + h > g_box[3] + .6f))
            g_uiOut++;
        UiV a = { x, y, c.r, c.g, c.b, c.a }, b = a, d = a, e = a;
        b.x += w;
        d.x += w;
        d.y += h;
        e.y += h;
        v->push_back(a);
        v->push_back(b);
        v->push_back(d);
        v->push_back(a);
        v->push_back(d);
        v->push_back(e);
    }
    void quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, Col c) { // corners in order round it
        float X[6] = { ax, bx, cx, ax, cx, dx }, Y[6] = { ay, by, cy, ay, cy, dy };
        for (int i = 0; i < 6; i++) {
            if (g_uiCheck && (X[i] < g_box[0] - .6f || Y[i] < g_box[1] - .6f || X[i] > g_box[2] + .6f || Y[i] > g_box[3] + .6f)) g_uiOut++;
            UiV q = { X[i], Y[i], c.r, c.g, c.b, c.a };
            v->push_back(q);
        }
    }
    void line(float x0, float y0, float x1, float y1, float w, Col c) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
        if (l < .01f) return;
        dx *= w * .5f / l;
        dy *= w * .5f / l;
        quad(x0 - dy, y0 + dx, x0 + dy, y0 - dx, x1 + dy, y1 - dx, x1 - dy, y1 + dx, c);
    }
    static int width(const char* s, int k = 1) { return (int)strlen(s) * 6 * k - k; }
    void flipped(float x, float y, const char* s, Col c, int k) {
        for (const char* p = s; *p; p++, x += 6 * k) {
            int ch = (u8)*p - 32;
            if (ch < 0 || ch > 94) continue;
            for (int i = 0; i < 5; i++)
                for (int j = 0; j < 7; j++)
                    if (FONT[ch][i] >> j & 1) rect(x + i * k, y + (6 - j) * k, (float)k, (float)k, c);
        }
    }
    void text(float x, float y, const char* s, Col c, int k = 1, bool shadow = true) {
        x = floorf(x);
        y = floorf(y);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            Col cc = pass ? c : C(0, 0, 0, c.a * .75f);
            float ox = x + (pass ? 0 : k), oy = y + (pass ? 0 : k);
            for (const char* p = s; *p; p++, ox += 6 * k) {
                int ch = (u8)*p - 32;
                if (ch < 0 || ch > 94) continue;
                for (int i = 0; i < 5; i++) {
                    int b = FONT[ch][i];
                    for (int j = 0; j < 8;) {
                        if (!(b >> j & 1)) {
                            j++;
                            continue;
                        }
                        int e = j;
                        while (e < 8 && (b >> e & 1)) e++;
                        rect(ox + i * k, oy + j * k, (float)k, (float)(e - j) * k, cc);
                        j = e;
                    }
                }
            }
        }
    }
    void textf(float x, float y, Col c, int k, int align, const char* f, ...) {
        char b[200];
        va_list a;
        va_start(a, f);
        vsnprintf(b, sizeof b, f, a);
        va_end(a);
        text(x - (align == 1 ? width(b, k) / 2 : align == 2 ? width(b, k) : 0), y, b, c, k);
    }
};
