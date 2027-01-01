// base.h - numbers, colors, noise, vector paths, masks with distance fields, PNG writing
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <ole2.h>
#include <wincodec.h>
#include <numeric>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#undef small
#undef far
#undef near

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const float TAU = 6.28318531f;
template <class T> static T clampv(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
static float sat(float v) { return clampv(v, 0.f, 1.f); }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static float fractf(float v) { return v - floorf(v); }
static float smooth(float a, float b, float v) { v = sat((v - a) / (b - a)); return v * v * (3 - 2 * v); }

struct Rng {
    u64 s; explicit Rng(u64 x) : s((x ^ 0x5DEECE66Dull) * 0xD6E8FEB86659FD93ull) { s ^= s >> 32; s *= 0xD6E8FEB86659FD93ull; s ^= s >> 29; }   // neighboring seeds must not give related streams
    u32 next() { s += 0x9E3779B97F4A7C15ull; u64 z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (u32)((z ^ (z >> 31)) >> 16); }
    float f() { return (next() & 0xFFFFFF) / 16777216.f; }
    int i(int n) { return n <= 1 ? 0 : (int)(next() % (u32)n); }
    float r(float a, float b) { return a + (b - a) * f(); }
    bool ch(float p) { return f() < p; }
};
static u32 hash2(int x, int y, int s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return h ^ (h >> 15); }
static float hashf(int x, int y, int s) { return (hash2(x, y, s) & 0xFFFFFF) / 16777216.f; }
static int imod(int a, int n) { a %= n; return a < 0 ? a + n : a; }
// value noise that repeats every px, py lattice cells, so tiles tile and loops loop
static float pnoise(float x, float y, int px, int py, int s) {
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    int x0 = imod(ix, px), x1 = imod(ix + 1, px), y0 = imod(iy, py), y1 = imod(iy + 1, py);
    return mixf(mixf(hashf(x0, y0, s), hashf(x1, y0, s), fx), mixf(hashf(x0, y1, s), hashf(x1, y1, s), fx), fy);
}
static float pfbm(float x, float y, int px, int py, int s, int oct = 4) { float a = .5f, v = 0, n = 0; for (int i = 0; i < oct; i++) { v += a * pnoise(x, y, px, py, s + i); n += a; a *= .5f; x *= 2; y *= 2; px *= 2; py *= 2; } return v / n; }

struct V2 { float x, y; };
struct V3 { float x, y, z; };
static V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len(V3 a) { return sqrtf(dot(a, a)); }
static V3 norm(V3 a) { float l = len(a); return l > 0 ? a * (1 / l) : a; }

struct C4 { float r, g, b, a; };
static C4 hex(u32 h, float a = 1) { return { (h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, a }; }
static C4 mixc(C4 a, C4 b, float t) { return { mixf(a.r, b.r, t), mixf(a.g, b.g, t), mixf(a.b, b.b, t), mixf(a.a, b.a, t) }; }
static C4 mulc(C4 a, float k) { return { a.r * k, a.g * k, a.b * k, a.a }; }
static C4 addc(C4 a, float k) { return { a.r + k, a.g + k, a.b + k, a.a }; }
static C4 satc(C4 a) { return { sat(a.r), sat(a.g), sat(a.b), sat(a.a) }; }
static float lum(C4 c) { return c.r * .3f + c.g * .59f + c.b * .11f; }
static C4 hsv(float h, float s, float v) { h = fractf(h) * 6; int i = (int)h; float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)); switch (i) { case 0: return { v, t, p, 1 }; case 1: return { q, v, p, 1 }; case 2: return { p, v, t, 1 }; case 3: return { p, q, v, 1 }; case 4: return { t, p, v, 1 }; default: return { v, p, q, 1 }; } }
static C4 huerot(C4 c, float t) { float k = TAU * t, cs = cosf(k), sn = sinf(k), y = lum(c), u = c.b - y, v = c.r - y, u2 = u * cs - v * sn, v2 = u * sn + v * cs; C4 o; o.r = sat(y + v2); o.b = sat(y + u2); o.g = sat((y - .3f * (y + v2) - .11f * (y + u2)) / .59f); o.a = c.a; return o; }
static C4 ramp(const C4* c, int n, float t) { t = sat(t) * (n - 1); int i = std::min((int)t, n - 2); return mixc(c[i], c[i + 1], t - i); }

// ------------------------------------------------------------------ canvas, premultiplied
struct Cv {
    int w = 0, h = 0; std::vector<C4> p;
    Cv() {} Cv(int W, int H) : w(W), h(H), p((size_t)W * H, C4{ 0, 0, 0, 0 }) {}
    void put(int x, int y, C4 c) { if (x < 0 || y < 0 || x >= w || y >= h) return; C4& d = p[(size_t)y * w + x]; float k = 1 - c.a; d = { c.r * c.a + d.r * k, c.g * c.a + d.g * k, c.b * c.a + d.b * k, c.a + d.a * k }; }
};

// ------------------------------------------------------------------ paths
struct M23 { float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0; V2 at(V2 p) const { return { a * p.x + c * p.y + e, b * p.x + d * p.y + f }; } };
static M23 mulm(const M23& m, const M23& n) { return { m.a * n.a + m.c * n.b, m.b * n.a + m.d * n.b, m.a * n.c + m.c * n.d, m.b * n.c + m.d * n.d, m.a * n.e + m.c * n.f + m.e, m.b * n.e + m.d * n.f + m.f }; }
typedef std::vector<V2> Ring;
struct Path {
    std::vector<Ring> c;
    void add(const Path& o) { c.insert(c.end(), o.c.begin(), o.c.end()); }
    Path& xf(const M23& m) { for (auto& r : c) for (auto& p : r) p = m.at(p); return *this; }
    bool bounds(V2& lo, V2& hi) const { lo = { 1e9f, 1e9f }; hi = { -1e9f, -1e9f }; for (auto& r : c) for (auto& p : r) { lo.x = std::min(lo.x, p.x); lo.y = std::min(lo.y, p.y); hi.x = std::max(hi.x, p.x); hi.y = std::max(hi.y, p.y); } return hi.x > lo.x; }
};
static void bez3(Ring& r, V2 a, V2 b, V2 c, V2 d, int n = 12) { for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t; r.push_back({ u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * c.x + t * t * t * d.x, u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * c.y + t * t * t * d.y }); } }
static void bez2(Ring& r, V2 a, V2 b, V2 c, int n = 8) { for (int i = 1; i <= n; i++) { float t = (float)i / n, u = 1 - t; r.push_back({ u * u * a.x + 2 * u * t * b.x + t * t * c.x, u * u * a.y + 2 * u * t * b.y + t * t * c.y }); } }
// the absolute M L H V C Q Z subset of SVG path data
static Path svg(const char* s) {
    Path p; char cmd = 0; V2 at = { 0, 0 };
    auto num = [&]() { while (*s == ' ' || *s == ',') s++; char* e; float v = strtof(s, &e); if (e == s) s++; else s = e; return v; };
    while (*s) {
        while (*s == ' ' || *s == ',') s++; if (!*s) break;
        if (isalpha((u8)*s)) { cmd = *s++; if (cmd == 'Z') continue; }
        if (cmd == 'M') { at.x = num(); at.y = num(); p.c.push_back({ at }); cmd = 'L'; continue; }
        if (p.c.empty()) break; Ring& r = p.c.back();
        if (cmd == 'L') { at.x = num(); at.y = num(); r.push_back(at); }
        else if (cmd == 'H') { at.x = num(); r.push_back(at); }
        else if (cmd == 'V') { at.y = num(); r.push_back(at); }
        else if (cmd == 'C') { V2 b, c, d; b.x = num(); b.y = num(); c.x = num(); c.y = num(); d.x = num(); d.y = num(); bez3(r, at, b, c, d); at = d; }
        else if (cmd == 'Q') { V2 b, c; b.x = num(); b.y = num(); c.x = num(); c.y = num(); bez2(r, at, b, c); at = c; }
        else s++;
    }
    return p;
}
static Path pEll(float x, float y, float rx, float ry, int n = 40) { Path p; Ring r; for (int i = 0; i < n; i++) r.push_back({ x + rx * cosf(TAU * i / n), y + ry * sinf(TAU * i / n) }); p.c.push_back(r); return p; }
static Path pRect(float x, float y, float w, float h, float r = 0) {
    Path p; Ring q; r = std::min(r, std::min(w, h) / 2); if (r <= 0) { p.c.push_back({ { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } }); return p; }
    const float cx[4] = { x + w - r, x + w - r, x + r, x + r }, cy[4] = { y + r, y + h - r, y + h - r, y + r };
    for (int k = 0; k < 4; k++) for (int i = 0; i <= 6; i++) { float a = -TAU / 4 + TAU / 4 * k + TAU / 4 * i / 6; q.push_back({ cx[k] + r * cosf(a), cy[k] + r * sinf(a) }); } p.c.push_back(q); return p;
}
static Path pStar(float x, float y, int n, float r1, float r2, float rot = 0) { Path p; Ring r; for (int i = 0; i < n * 2; i++) { float a = rot - TAU / 4 + TAU * i / (n * 2), k = i & 1 ? r2 : r1; r.push_back({ x + k * cosf(a), y + k * sinf(a) }); } p.c.push_back(r); return p; }
static Path pPoly(float x, float y, int n, float rad, float rot = 0) { return pEll(0, 0, rad, rad, n).xf({ cosf(rot - TAU / 4), sinf(rot - TAU / 4), -sinf(rot - TAU / 4), cosf(rot - TAU / 4), x, y }); }
// a line with round joins, as pieces that all wind the same way
static Path stroke(const Path& in, float w, bool closed = false) {
    Path p; float h = w / 2;
    for (auto& r : in.c) {
        size_t n = r.size(); for (size_t i = 0; i < n; i++) p.add(pEll(r[i].x, r[i].y, h, h, w > 6 ? 16 : 10));
        for (size_t i = 0; i + 1 < n + (closed ? 1 : 0); i++) { V2 a = r[i], b = r[(i + 1) % n]; float dx = b.x - a.x, dy = b.y - a.y, l = sqrtf(dx * dx + dy * dy); if (l < 1e-5f) continue; float nx = -dy / l * h, ny = dx / l * h; p.c.push_back({ { a.x - nx, a.y - ny }, { b.x - nx, b.y - ny }, { b.x + nx, b.y + ny }, { a.x + nx, a.y + ny } }); }
    }
    return p;
}

// ------------------------------------------------------------------ a filled piece of canvas with its distance field
struct Reg { int x0 = 0, y0 = 0, w = 0, h = 0; std::vector<u8> m; std::vector<float> d; float dmax = 1; bool ok() const { return w > 0 && h > 0; } float D(int x, int y) const { if (d.empty()) return 0; return d[(size_t)clampv(y, 0, h - 1) * w + clampv(x, 0, w - 1)]; } };
static void edt(const std::vector<u8>& m, int w, int h, u8 want, std::vector<float>& out) {   // distance to the nearest pixel whose value is `want`
    const float INF = 1e9f; std::vector<float> g((size_t)w * h); out.resize((size_t)w * h);
    for (int x = 0; x < w; x++) { float k = INF; for (int y = 0; y < h; y++) { k = m[(size_t)y * w + x] == want ? 0 : k + 1; g[(size_t)y * w + x] = k; } k = INF; for (int y = h - 1; y >= 0; y--) { k = m[(size_t)y * w + x] == want ? 0 : k + 1; float& q = g[(size_t)y * w + x]; q = std::min(q, k); } }
    std::vector<int> v(w); std::vector<float> z(w + 1), f(w);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) { float q = g[(size_t)y * w + x]; f[x] = q > 1e6f ? 1e12f : q * q; }
        int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
        for (int q = 1; q < w; q++) { float s; for (;;) { int u = v[k]; s = (float)(((double)f[q] + (double)q * q - (double)f[u] - (double)u * u) / (2.0 * (q - u))); if (s <= z[k] && k > 0) k--; else break; } if (s <= z[k]) { v[0] = q; k = 0; z[0] = -1e20f; z[1] = 1e20f; } else { k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; } }
        k = 0; for (int x = 0; x < w; x++) { while (z[k + 1] < x) k++; float dx = (float)(x - v[k]); out[(size_t)y * w + x] = sqrtf(std::min(1e9f, dx * dx + f[v[k]])); }
    }
}
static void regDist(Reg& r) {
    std::vector<float> in, out; edt(r.m, r.w, r.h, 0, in); edt(r.m, r.w, r.h, 1, out); r.d.resize(r.m.size()); r.dmax = 1;
    for (size_t i = 0; i < r.m.size(); i++) { r.d[i] = r.m[i] ? std::min(in[i], 1e4f) - .5f : -(std::min(out[i], 1e4f) - .5f); if (r.m[i] && r.d[i] < 5e3f) r.dmax = std::max(r.dmax, r.d[i]); }
}
static Reg fillPath(const Path& p, const M23& m, int W, int H, int pad, bool dist) {
    Reg r; struct Ed { float x0, y0, x1, y1; int s; }; std::vector<Ed> ed; float lx = 1e9f, ly = 1e9f, hx = -1e9f, hy = -1e9f;
    for (auto& c : p.c) { size_t n = c.size(); if (n < 3) continue; V2 a = m.at(c[n - 1]); for (size_t i = 0; i < n; i++) { V2 b = m.at(c[i]); lx = std::min(lx, b.x); hx = std::max(hx, b.x); ly = std::min(ly, b.y); hy = std::max(hy, b.y); if (a.y != b.y) { if (a.y < b.y) ed.push_back({ a.x, a.y, b.x, b.y, 1 }); else ed.push_back({ b.x, b.y, a.x, a.y, -1 }); } a = b; } }
    if (ed.empty() || !(hx > lx)) return r;
    int x0 = std::max(0, (int)floorf(std::max(lx, -9999.f)) - pad), y0 = std::max(0, (int)floorf(std::max(ly, -9999.f)) - pad), x1 = std::min(W, (int)ceilf(std::min(hx, 99999.f)) + pad + 1), y1 = std::min(H, (int)ceilf(std::min(hy, 99999.f)) + pad + 1);
    if (x1 <= x0 || y1 <= y0) return r; r.x0 = x0; r.y0 = y0; r.w = x1 - x0; r.h = y1 - y0; r.m.assign((size_t)r.w * r.h, 0);
    std::sort(ed.begin(), ed.end(), [](const Ed& a, const Ed& b) { return a.y0 < b.y0; });
    std::vector<int> act; size_t nx = 0; std::vector<std::pair<float, int>> xs;
    for (int y = 0; y < r.h; y++) {
        float yc = y + y0 + .5f; while (nx < ed.size() && ed[nx].y0 <= yc) act.push_back((int)nx++); xs.clear();
        for (size_t i = 0; i < act.size();) { const Ed& e = ed[act[i]]; if (e.y1 <= yc) { act[i] = act.back(); act.pop_back(); continue; } xs.push_back({ e.x0 + (yc - e.y0) * (e.x1 - e.x0) / (e.y1 - e.y0), e.s }); i++; }
        std::sort(xs.begin(), xs.end()); int wn = 0;
        for (size_t i = 0; i + 1 < xs.size(); i++) { wn += xs[i].second; if (!wn) continue; int a = std::max(0, (int)ceilf(xs[i].first - x0 - .5f)), b = std::min(r.w - 1, (int)ceilf(xs[i + 1].first - x0 - .5f) - 1); if (b >= a) memset(&r.m[(size_t)y * r.w + a], 1, (size_t)(b - a + 1)); }
    }
    if (dist) regDist(r); return r;
}

// ------------------------------------------------------------------ PNG (fixed Huffman, run and hash matching)
static u32 crc32(const u8* p, size_t n, u32 c = 0) { static u32 T[256]; static std::once_flag once; std::call_once(once, [] { for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; T[i] = k; } }); c = ~c; while (n--) c = T[(c ^ *p++) & 255] ^ (c >> 8); return ~c; }
struct Bits { std::vector<u8> o; u32 acc = 0; int n = 0; void put(u32 v, int k) { acc |= v << n; n += k; while (n >= 8) { o.push_back((u8)acc); acc >>= 8; n -= 8; } } void rev(u32 v, int k) { u32 r = 0; for (int i = 0; i < k; i++) r |= (v >> i & 1) << (k - 1 - i); put(r, k); } void end() { if (n) o.push_back((u8)acc); acc = 0; n = 0; } };
static void deflSym(Bits& b, int s) { if (s < 144) b.rev(48 + s, 8); else if (s < 256) b.rev(400 + s - 144, 9); else if (s < 280) b.rev(s - 256, 7); else b.rev(192 + s - 280, 8); }
static bool writeFile(const std::wstring& f, const std::vector<u8>& d) { FILE* h = _wfopen(f.c_str(), L"wb"); if (!h) return false; bool ok = fwrite(d.data(), 1, d.size(), h) == d.size(); return fclose(h) == 0 && ok; }
static bool writePng(const std::wstring& file, const u32* px, int w, int h) {   // px is 0xRRGGBB
    std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { u32 c = px[(size_t)y * w + x]; raw.push_back((u8)(c >> 16)); raw.push_back((u8)(c >> 8)); raw.push_back((u8)c); } }
    static const u16 LB[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }; static const u8 LE[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 DB[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 }; static const u8 DE[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    Bits b; b.o = { 0x78, 0x01 }; b.put(1, 1); b.put(1, 2); std::vector<int> head(65536, -1); size_t n = raw.size();
    for (size_t i = 0; i < n;) {
        int best = 0, dist = 0; if (i + 4 < n) { u32 k; memcpy(&k, &raw[i], 4); u32 hh = (k * 2654435761u) >> 16; int cand[2] = { head[hh], i >= (size_t)(w * 3 + 1) ? (int)(i - (w * 3 + 1)) : -1 }; head[hh] = (int)i; for (int c : cand) if (c >= 0 && i - c <= 32768) { int l = 0; while (l < 258 && i + l < n && raw[c + l] == raw[i + l]) l++; if (l > best) { best = l; dist = (int)(i - c); } } }
        if (best >= 4) { int s = 28; while (LB[s] > best) s--; deflSym(b, 257 + s); b.put(best - LB[s], LE[s]); int d = 29; while (DB[d] > dist) d--; b.rev(d, 5); b.put(dist - DB[d], DE[d]); i += best; } else deflSym(b, raw[i++]);
    }
    deflSym(b, 256); b.end(); u32 s1 = 1, s2 = 0; for (u8 c : raw) { s1 = (s1 + c) % 65521; s2 = (s2 + s1) % 65521; } u32 ad = s2 << 16 | s1; for (int k = 24; k >= 0; k -= 8) b.o.push_back((u8)(ad >> k));
    std::vector<u8> f = { 137, 80, 78, 71, 13, 10, 26, 10 }; auto be = [&](u32 v) { for (int k = 24; k >= 0; k -= 8) f.push_back((u8)(v >> k)); };
    auto chunk = [&](const char* id, const std::vector<u8>& d) { be((u32)d.size()); size_t at = f.size(); f.insert(f.end(), id, id + 4); f.insert(f.end(), d.begin(), d.end()); be(crc32(&f[at], d.size() + 4)); };
    std::vector<u8> ih; for (int v : { w, h }) for (int k = 24; k >= 0; k -= 8) ih.push_back((u8)(v >> k)); for (u8 v : { 8, 2, 0, 0, 0 }) ih.push_back(v); chunk("IHDR", ih); chunk("IDAT", b.o); chunk("IEND", {}); return writeFile(file, f);
}
static std::wstring widen(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, 0, 0); std::wstring w(n > 0 ? n - 1 : 0, 0); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); return w; }
static std::string narrow(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, 0, 0, 0, 0); std::string w(n > 0 ? n - 1 : 0, 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &w[0], n, 0, 0); return w; }
