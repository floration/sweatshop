#pragma once
// Shared basics: the 640x360 CPU framebuffer, colors, math and the software drawing primitives.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>

static const int W = 640, H = 360;
static uint32_t FB[W * H];
static const float PI = 3.14159265f, TAU = 6.28318531f;

template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline T tclamp(T v, T a, T b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float sat(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline float wrapAngle(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }

static char g_logPath[MAX_PATH] = "nooper.log";
static FILE* g_log = 0;
static void LOG(const char* fmt, ...) {
    if (!g_log) g_log = fopen(g_logPath, "w");
    if (!g_log) return;
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
}
static std::string fmt(const char* f, ...) {
    char b[512]; va_list ap; va_start(ap, f); vsnprintf(b, sizeof b, f, ap); va_end(ap); return b;
}

// ---- random ----
static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t xrand(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline float frand(uint32_t& s) { return (xrand(s) & 0xFFFFFF) / 16777216.0f; }
static inline float frange(uint32_t& s, float a, float b) { return a + (b - a) * frand(s); }
static inline float rnd() { return frand(g_rng); }
static inline float rnd(float a, float b) { return frange(g_rng, a, b); }
static inline uint32_t hash2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}

// ---- colors (R8G8B8A8 in memory: R is the low byte) ----
static inline uint32_t C(int r, int g, int b) {
    return (uint32_t)tclamp(r, 0, 255) | ((uint32_t)tclamp(g, 0, 255) << 8) | ((uint32_t)tclamp(b, 0, 255) << 16) | 0xFF000000u;
}
static inline int CR(uint32_t c) { return c & 255; }
static inline int CG(uint32_t c) { return (c >> 8) & 255; }
static inline int CB(uint32_t c) { return (c >> 16) & 255; }
static inline uint32_t mixc(uint32_t a, uint32_t b, float t) {
    return C((int)lerpf((float)CR(a), (float)CR(b), t), (int)lerpf((float)CG(a), (float)CG(b), t), (int)lerpf((float)CB(a), (float)CB(b), t));
}
static inline uint32_t shade(uint32_t c, float k) { return C((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k)); }

static inline void pset(int x, int y, uint32_t c) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) FB[y * W + x] = c; }
static inline void pblend(int x, int y, uint32_t c, float a) {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H || a <= 0) return;
    uint32_t& d = FB[y * W + x]; d = a >= 1 ? c : mixc(d, c, a);
}
static inline void padd(int x, int y, uint32_t c, float k) {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H || k <= 0) return;
    uint32_t& d = FB[y * W + x];
    d = C(CR(d) + (int)(CR(c) * k), CG(d) + (int)(CG(c) * k), CB(d) + (int)(CB(c) * k));
}

static void rectFill(int x, int y, int w, int h, uint32_t c) {
    int x0 = tmax(x, 0), y0 = tmax(y, 0), x1 = tmin(x + w, W), y1 = tmin(y + h, H);
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) FB[j * W + i] = c;
}
static void rectBlend(int x, int y, int w, int h, uint32_t c, float a) {
    int x0 = tmax(x, 0), y0 = tmax(y, 0), x1 = tmin(x + w, W), y1 = tmin(y + h, H);
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) pblend(i, j, c, a);
}
static void rectLine(int x, int y, int w, int h, uint32_t c) {
    rectFill(x, y, w, 1, c); rectFill(x, y + h - 1, w, 1, c); rectFill(x, y, 1, h, c); rectFill(x + w - 1, y, 1, h, c);
}

// Calls f(x, y) for every pixel whose center is inside the triangle.
template <class F> static void rasterTri(float x0, float y0, float x1, float y1, float x2, float y2, F f) {
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (fabsf(area) < 1e-4f) return;
    if (area < 0) { std::swap(x1, x2); std::swap(y1, y2); }
    int minx = tmax(0, (int)floorf(tmin(x0, tmin(x1, x2)))), maxx = tmin(W - 1, (int)ceilf(tmax(x0, tmax(x1, x2))));
    int miny = tmax(0, (int)floorf(tmin(y0, tmin(y1, y2)))), maxy = tmin(H - 1, (int)ceilf(tmax(y0, tmax(y1, y2))));
    for (int y = miny; y <= maxy; y++) {
        float py = y + 0.5f;
        for (int x = minx; x <= maxx; x++) {
            float px = x + 0.5f;
            float w0 = (x2 - x1) * (py - y1) - (y2 - y1) * (px - x1);
            float w1 = (x0 - x2) * (py - y2) - (y0 - y2) * (px - x2);
            float w2 = (x1 - x0) * (py - y0) - (y1 - y0) * (px - x0);
            if (w0 >= 0 && w1 >= 0 && w2 >= 0) f(x, y);
        }
    }
}
template <class F> static void rasterQuad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, F f) {
    rasterTri(ax, ay, bx, by, cx, cy, f); rasterTri(ax, ay, cx, cy, dx, dy, f);
}
static void triFill(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
    rasterTri(x0, y0, x1, y1, x2, y2, [&](int x, int y) { FB[y * W + x] = c; });
}
static void triBlend(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c, float a) {
    rasterTri(x0, y0, x1, y1, x2, y2, [&](int x, int y) { pblend(x, y, c, a); });
}
// a quad given by center, half-length along angle a and half-width across it
static void boxRot(float cx, float cy, float hl, float hw, float a, uint32_t c, float alpha = 1) {
    float ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
    float ax = cx + ux * hl + vx * hw, ay = cy + uy * hl + vy * hw;
    float bx = cx - ux * hl + vx * hw, by = cy - uy * hl + vy * hw;
    float qx = cx - ux * hl - vx * hw, qy = cy - uy * hl - vy * hw;
    float dx = cx + ux * hl - vx * hw, dy = cy + uy * hl - vy * hw;
    if (alpha >= 1) { triFill(ax, ay, bx, by, qx, qy, c); triFill(ax, ay, qx, qy, dx, dy, c); }
    else { triBlend(ax, ay, bx, by, qx, qy, c, alpha); triBlend(ax, ay, qx, qy, dx, dy, c, alpha); }
}
static void lineThick(float x0, float y0, float x1, float y1, float t, uint32_t c, float alpha = 1) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.01f) return;
    boxRot((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, l * 0.5f, t * 0.5f, atan2f(dy, dx), c, alpha);
}
static void circleFill(float cx, float cy, float r, uint32_t c) {
    int x0 = (int)floorf(cx - r), x1 = (int)ceilf(cx + r), y0 = (int)floorf(cy - r), y1 = (int)ceilf(cy + r);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        if (dx * dx + dy * dy <= r * r) pset(x, y, c);
    }
}
static void circleBlend(float cx, float cy, float r, uint32_t c, float a) {
    int x0 = (int)floorf(cx - r), x1 = (int)ceilf(cx + r), y0 = (int)floorf(cy - r), y1 = (int)ceilf(cy + r);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        if (dx * dx + dy * dy <= r * r) pblend(x, y, c, a);
    }
}
static void ring(float cx, float cy, float r, float t, uint32_t c, float a = 1) {
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    float ri = tmax(0.0f, r - t);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d2 = dx * dx + dy * dy;
        if (d2 <= r * r && d2 >= ri * ri) pblend(x, y, c, a);
    }
}
// additive soft dot: falls off to nothing at r
static void glow(float cx, float cy, float r, uint32_t c, float k) {
    if (r < 0.5f) return;
    int x0 = (int)floorf(cx - r), x1 = (int)ceilf(cx + r), y0 = (int)floorf(cy - r), y1 = (int)ceilf(cy + r);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = sqrtf(dx * dx + dy * dy) / r;
        if (d < 1) { float f = (1 - d) * (1 - d); padd(x, y, c, f * k); }
    }
}

// ---- PNG writer (stored deflate, no compression library needed) ----
static uint32_t crcTab[256];
static uint32_t crc32buf(const uint8_t* p, size_t n, uint32_t c = 0xFFFFFFFFu) {
    if (!crcTab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcTab[i] = k; }
    for (size_t i = 0; i < n; i++) c = crcTab[(c ^ p[i]) & 255] ^ (c >> 8);
    return c;
}
static void writePNG(const char* path, int sx, int sy, int sw, int sh, int scale) {
    int ow = sw * scale, oh = sh * scale;
    std::vector<uint8_t> raw; raw.reserve((size_t)(ow * 3 + 1) * oh);
    for (int y = 0; y < oh; y++) {
        raw.push_back(0);
        for (int x = 0; x < ow; x++) { uint32_t c = FB[(sy + y / scale) * W + sx + x / scale]; raw.push_back((uint8_t)CR(c)); raw.push_back((uint8_t)CG(c)); raw.push_back((uint8_t)CB(c)); }
    }
    std::vector<uint8_t> z; z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0; uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size() || raw.empty()) {
        size_t n = tmin((size_t)65535, raw.size() - pos);
        z.push_back(pos + n >= raw.size() ? 1 : 0);
        z.push_back((uint8_t)(n & 255)); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)(~n & 255)); z.push_back((uint8_t)((~n >> 8) & 255));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n;
        if (raw.empty()) break;
    }
    uint32_t ad = (b << 16) | a; z.push_back((uint8_t)(ad >> 24)); z.push_back((uint8_t)(ad >> 16)); z.push_back((uint8_t)(ad >> 8)); z.push_back((uint8_t)ad);
    FILE* f = fopen(path, "wb"); if (!f) return;
    auto be32 = [&](uint32_t v) { uint8_t q[4] = { (uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* type, const std::vector<uint8_t>& d) {
        be32((uint32_t)d.size()); std::vector<uint8_t> t(type, type + 4); t.insert(t.end(), d.begin(), d.end());
        fwrite(t.data(), 1, t.size(), f); be32(crc32buf(t.data(), t.size()) ^ 0xFFFFFFFFu);
    };
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<uint8_t> ih = { (uint8_t)(ow >> 24), (uint8_t)(ow >> 16), (uint8_t)(ow >> 8), (uint8_t)ow, (uint8_t)(oh >> 24), (uint8_t)(oh >> 16), (uint8_t)(oh >> 8), (uint8_t)oh, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {});
    fclose(f);
}
