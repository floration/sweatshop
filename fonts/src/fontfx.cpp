// fontfx: draws the text effects in fx.glsl on the CPU and writes the previews, the standalone shaders and effects.html.
// The effects are compiled straight from the GLSL source through the small vector shim below.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifdef _MSC_VER
#pragma warning(disable : 4305 4244)
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <atomic>
#include <algorithm>
#include <filesystem>
#include <chrono>

// ------------------------------------------------------------------ text as a signed distance field
struct Field {
    int nx = 0, ny = 0; float x0 = 0, y0 = 0, cell = 1, width = 1; std::vector<float> f;
    struct Letter { float l, r, shift; }; std::vector<Letter> let;       // letter effects: where each letter sits, and how far it is moved in the field
    float at(float x, float y) const {
        float u = (x - x0) / cell, v = (y - y0) / cell;
        u = u < 0 ? 0 : (u > nx - 1.001f ? nx - 1.001f : u); v = v < 0 ? 0 : (v > ny - 1.001f ? ny - 1.001f : v);
        int i = (int)u, j = (int)v; float a = u - i, b = v - j; const float* p = &f[(size_t)j * nx + i];
        return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[nx] * (1 - a) + p[nx + 1] * a) * b;
    }
};
static thread_local const Field* g_field;

namespace fx {
struct vec2 { float x, y; vec2() : x(0), y(0) {} vec2(float a, float b) : x(a), y(b) {} };
struct vec3 { float x, y, z; explicit vec3(float a) : x(a), y(a), z(a) {} vec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct vec4 { float x, y, z, w; explicit vec4(float a) : x(a), y(a), z(a), w(a) {} vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} vec4(vec3 v, float d) : x(v.x), y(v.y), z(v.z), w(d) {} };
#define OP(o) \
    static inline vec2 operator o(vec2 a, vec2 b) { return vec2(a.x o b.x, a.y o b.y); } \
    static inline vec3 operator o(vec3 a, vec3 b) { return vec3(a.x o b.x, a.y o b.y, a.z o b.z); } \
    static inline vec4 operator o(vec4 a, vec4 b) { return vec4(a.x o b.x, a.y o b.y, a.z o b.z, a.w o b.w); }
OP(+) OP(-) OP(*)
#undef OP
static inline vec2 operator*(vec2 a, float s) { return vec2(a.x * s, a.y * s); }
static inline vec2 operator/(vec2 a, float s) { return vec2(a.x / s, a.y / s); }
static inline vec3 operator*(vec3 a, float s) { return vec3(a.x * s, a.y * s, a.z * s); }
static inline vec3 operator*(float s, vec3 a) { return a * s; }
static inline vec4 operator*(vec4 a, float s) { return vec4(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
static inline vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
static inline float floor(float a) { return std::floor(a); }
static inline vec2 floor(vec2 a) { return vec2(std::floor(a.x), std::floor(a.y)); }
static inline float fract(float a) { return a - std::floor(a); }
static inline float abs(float a) { return std::fabs(a); }
static inline vec2 abs(vec2 a) { return vec2(std::fabs(a.x), std::fabs(a.y)); }
static inline float sin(float a) { return std::sin(a); }
static inline float cos(float a) { return std::cos(a); }
static inline float atan(float a, float b) { return std::atan2(a, b); }
static inline float exp(float a) { return std::exp(a); }
static inline float pow(float a, float b) { return std::pow(a, b); }
static inline float sign(float a) { return a > 0 ? 1.f : (a < 0 ? -1.f : 0.f); }
static inline float min(float a, float b) { return a < b ? a : b; }
static inline float max(float a, float b) { return a > b ? a : b; }
static inline float clamp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline vec3 clamp(vec3 v, float a, float b) { return vec3(clamp(v.x, a, b), clamp(v.y, a, b), clamp(v.z, a, b)); }
static inline float mix(float a, float b, float k) { return a + (b - a) * k; }
static inline vec2 mix(vec2 a, vec2 b, float k) { return a + (b - a) * k; }
static inline vec3 mix(vec3 a, vec3 b, float k) { return a + (b - a) * k; }
static inline float step(float e, float x) { return x < e ? 0.f : 1.f; }
static inline float smoothstep(float a, float b, float x) { float k = clamp((x - a) / (b - a), 0, 1); return k * k * (3 - 2 * k); }
static inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float length(vec2 a) { return std::sqrt(dot(a, a)); }
static inline vec3 normalize(vec3 a) { return a * (1 / std::sqrt(dot(a, a))); }
static thread_local float uPx = 0.02f, uW = 4;
static inline vec2 operator/(vec2 a, double s) { return a / (float)s; }
static inline float sqrt(float a) { return std::sqrt(a); }
static thread_local int uN = 0;
static inline float sd(vec2 p) { return g_field->at(p.x, p.y); }
static inline vec4 letter(int i) { const Field::Letter& l = g_field->let[i]; return vec4(l.l, l.r, l.shift, 0); }
static inline float ltr(int i, vec2 p) { vec4 l = letter(i); return p.x < l.x - 0.28f || p.x > l.y + 0.28f ? -0.28f : sd(p + vec2(l.z, 0)); }
#include "fx.glsl"
#include "fx2.glsl"
static inline float log(float a) { return std::log(a); }
#include "fx3.glsl"
#include "fx4.glsl"
typedef vec4 (*Fn)(vec2, float);
}
#define E(n) { #n, fx::fx_##n }
static const struct { const char* id; fx::Fn fn; } FNS[] = {
    E(fire), E(ice), E(magma), E(water), E(storm), E(smoke), E(slime), E(sand), E(moss), E(snow), E(aurora), E(bubbles),
    E(gold), E(chrome), E(rust), E(diamond), E(stone), E(wood), E(glass), E(holofoil), E(steel), E(marble), E(leather), E(candy),
    E(neon), E(laser), E(hologram), E(arcane), E(galaxy), E(godrays), E(glitch), E(arcade), E(pixels), E(datarain), E(vhs), E(blueprint),
    E(blood), E(ghost), E(slashed), E(shadows), E(comic), E(jelly), E(longshadow), E(extrude), E(sticker), E(rainbow), E(chalk), E(speed),
    E(wave), E(bounce), E(shake), E(typewriter), E(flip), E(popin), E(swing), E(drop), E(slam), E(ticker), E(heartbeat), E(scramble),
    E(blast), E(shatter), E(letterbombs), E(fireworks), E(confetti), E(vaporize), E(blackhole), E(shockwave), E(splat), E(supernova), E(crumble), E(balloon),
    E(sunset), E(colorcycle), E(tiedye), E(camo), E(heatmap), E(oilslick), E(disco), E(rgbedge), E(police), E(cottoncandy), E(watercolor), E(paintbox),
    E(bluefire), E(witchfire), E(shadowflame), E(dragonfire), E(inferno), E(burnaway), E(embers), E(fireballs), E(candles), E(sparkler), E(hotiron), E(ringfire),
    E(rain), E(fog), E(autumn), E(blossom), E(grass), E(vines), E(daybreak), E(ripples), E(tornado), E(deepsea),
    E(chocolate), E(donut), E(pizza), E(watermelon), E(icecream), E(cheese), E(honey), E(gummy), E(soda), E(gingerbread),
    E(polkadots), E(plaid), E(zebra), E(leopard), E(checkers), E(parquet), E(opart), E(argyle), E(maze), E(circuit),
    E(knitted), E(crossstitch), E(papercut), E(crayon), E(graffiti), E(inkstamp), E(sketch), E(quilt), E(mosaic), E(felt),
    E(ruby), E(emerald), E(amethyst), E(opal), E(pearl), E(obsidian), E(copper), E(carbon), E(mercury), E(rosegold),
    E(handheld), E(dither), E(terminal), E(scope), E(radar), E(deadchannel), E(wireframe), E(loading), E(nightvision), E(cmyk),
    E(portal), E(magiccircle), E(warpspeed), E(fairydust), E(forcefield), E(plasma), E(eclipse), E(constellation), E(comet), E(poison),
    E(spinner), E(domino), E(stretch), E(zoomwave), E(peek), E(shuffle), E(dance), E(magnet), E(slots), E(leapfrog),
    E(curtain), E(iris), E(blinds), E(inkdrop), E(outline), E(focus), E(doors), E(spraypaint), E(filling), E(zipper),
    E(hearts), E(spotlight), E(lavalamp), E(mirror), E(bats), E(cobweb), E(rave), E(jackpot), E(equalizer), E(fairylights),
};
#undef E

static std::string slurp(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) { fprintf(stderr, "cannot read %s\n", path.c_str()); exit(1); }
    std::string s; char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    fclose(f); return s;
}
static void spill(const std::string& path, const std::string& s) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f || fwrite(s.data(), 1, s.size(), f) != s.size()) { fprintf(stderr, "cannot write %s\n", path.c_str()); exit(1); }
    fclose(f);
}

// ------------------------------------------------------------------ reads the TTFs fontsmith wrote (simple glyphs, cmap 4, kern 0)
struct Pt { float x, y; };
struct TTF {
    std::string d; std::map<std::string, size_t> t; int ng = 0, nh = 0; std::map<uint32_t, int> kern;
    int u8(size_t o) const { return (uint8_t)d.at(o); }
    int u16(size_t o) const { return u8(o) << 8 | u8(o + 1); }
    int s16(size_t o) const { return (int16_t)u16(o); }
    uint32_t u32(size_t o) const { return (uint32_t)u16(o) << 16 | (uint32_t)u16(o + 2); }
    explicit TTF(const std::string& path) {
        d = slurp(path); int n = u16(4);
        for (int i = 0; i < n; i++) t[d.substr(12 + 16 * i, 4)] = u32(12 + 16 * i + 8);
        ng = u16(t.at("maxp") + 4); nh = u16(t.at("hhea") + 34);
        if (t.count("kern")) { size_t k = t["kern"] + 4; int np = u16(k + 6); for (int i = 0; i < np; i++) kern[(uint32_t)u16(k + 14 + 6 * i) << 16 | (uint32_t)u16(k + 16 + 6 * i)] = s16(k + 18 + 6 * i); }
    }
    int glyph(int c) const {
        size_t m = t.at("cmap"); m += u32(m + 8); int sc = u16(m + 6) / 2;
        for (int i = 0; i < sc; i++) { int e = u16(m + 14 + 2 * i), s = u16(m + 16 + 2 * sc + 2 * i); if (c <= e) return c >= s ? (c + u16(m + 16 + 4 * sc + 2 * i)) & 0xFFFF : 0; }
        return 0;
    }
    int adv(int g) const { return u16(t.at("hmtx") + 4 * std::min(g, nh - 1)); }
    void outline(int g, float ox, std::vector<std::vector<Pt>>& out) const {
        size_t a = u32(t.at("loca") + 4 * g), b = u32(t.at("loca") + 4 * g + 4); if (a == b) return;
        size_t o = t.at("glyf") + a; int nc = u16(o); std::vector<int> ends; for (int i = 0; i < nc; i++) ends.push_back(u16(o + 10 + 2 * i));
        size_t q = o + 10 + 2 * nc; q += 2 + u16(q); int np = ends.back() + 1; std::vector<int> fl;
        while ((int)fl.size() < np) { int f = u8(q++); fl.push_back(f); if (f & 8) { int r = u8(q++); while (r--) fl.push_back(f); } }
        std::vector<int> xs, ys;
        for (int ax = 0; ax < 2; ax++) { int v = 0, sh = ax ? 4 : 2, sm = ax ? 32 : 16; for (int i = 0; i < np; i++) { if (fl[i] & sh) { int k = u8(q++); v += (fl[i] & sm) ? k : -k; } else if (!(fl[i] & sm)) { v += s16(q); q += 2; } (ax ? ys : xs).push_back(v); } }
        int s = 0;
        for (int e : ends) {
            int n = e - s + 1; auto P = [&](int i) -> Pt { i = s + (i % n + n) % n; return { ox + xs[i], (float)ys[i] }; }; auto on = [&](int i) { return (fl[s + (i % n + n) % n] & 1) != 0; };
            std::vector<Pt> c;
            for (int i = 0; i < n; i++) {
                if (on(i)) { c.push_back(P(i)); continue; }
                Pt m = P(i), A = on(i - 1) ? P(i - 1) : Pt{ (P(i - 1).x + m.x) / 2, (P(i - 1).y + m.y) / 2 }, B = on(i + 1) ? P(i + 1) : Pt{ (P(i + 1).x + m.x) / 2, (P(i + 1).y + m.y) / 2 };
                for (int k = 1; k <= 6; k++) { float w = k / 6.f, u = 1 - w; c.push_back({ A.x * u * u + 2 * m.x * u * w + B.x * w * w, A.y * u * u + 2 * m.y * u * w + B.y * w * w }); }
            }
            out.push_back(c); s = e + 1;
        }
    }
};

static Field makeField(const std::string& path, const std::string& text, bool letters) {
    TTF f(path); std::vector<std::vector<Pt>> cs; std::vector<int> own; float x = 0; int prev = 0, nl = 0;
    for (char ch : text) { int g = f.glyph((uint8_t)ch); auto it = f.kern.find((uint32_t)prev << 16 | (uint32_t)g); if (prev && it != f.kern.end()) x += it->second; f.outline(g, x, cs); if (cs.size() > own.size()) own.resize(cs.size(), nl++); x += f.adv(g); prev = g; }
    struct Seg { Pt a, b; }; std::vector<Seg> S; float mn = 1e9f, mx = -1e9f; Field F; F.let.assign(nl, { 1e9f, -1e9f, 0 });
    for (size_t k = 0; k < cs.size(); k++) for (Pt q : cs[k]) { Field::Letter& L = F.let[own[k]]; L.l = std::min(L.l, q.x / 700); L.r = std::max(L.r, q.x / 700); mn = std::min(mn, q.x / 700); mx = std::max(mx, q.x / 700); }
    // letter effects move letters on their own, so their field keeps the letters 0.6 further apart
    for (int i = 0; i < nl; i++) { F.let[i].l -= mn; F.let[i].r -= mn; F.let[i].shift = letters ? 0.6f * i : 0; }
    for (size_t k = 0; k < cs.size(); k++) { auto& c = cs[k]; float o = F.let[own[k]].shift - mn; for (size_t i = 0; i < c.size(); i++) { Pt a = c[i], b = c[(i + 1) % c.size()]; S.push_back({ { a.x / 700 + o, a.y / 700 }, { b.x / 700 + o, b.y / 700 } }); } }
    F.cell = 1 / 80.f; F.width = mx - mn; F.x0 = -1.3f; F.y0 = -1.1f; F.nx = (int)((F.width + (nl ? F.let.back().shift : 0) + 2.6f) / F.cell) + 1; F.ny = (int)(3.4f / F.cell) + 1; F.f.resize((size_t)F.nx * F.ny);
    std::vector<float> cr;
    for (int j = 0; j < F.ny; j++) {
        float y = F.y0 + (j + 0.013f) * F.cell; cr.clear();
        for (const Seg& s : S) if ((s.a.y <= y) != (s.b.y <= y)) cr.push_back(s.a.x + (s.b.x - s.a.x) * (y - s.a.y) / (s.b.y - s.a.y));
        std::sort(cr.begin(), cr.end()); size_t k = 0; y = F.y0 + j * F.cell;
        for (int i = 0; i < F.nx; i++) {
            float X = F.x0 + i * F.cell, m = 9; while (k < cr.size() && cr[k] < X) k++;
            for (const Seg& s : S) { float dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, px = X - s.a.x, py = y - s.a.y, L = dx * dx + dy * dy, w = L > 0 ? (px * dx + py * dy) / L : 0; w = w < 0 ? 0 : (w > 1 ? 1 : w); px -= dx * w; py -= dy * w; m = std::min(m, px * px + py * py); }
            F.f[(size_t)j * F.nx + i] = (k & 1) ? std::sqrt(m) : -std::sqrt(m);
        }
    }
    return F;
}

// ------------------------------------------------------------------ images
struct Img { int w, h; std::vector<uint8_t> p; Img(int W, int H) : w(W), h(H), p((size_t)W * H * 3) {} };
static void writeBMP(const std::string& path, const Img& m) {
    int st = (m.w * 3 + 3) & ~3, sz = 54 + st * m.h; std::string o(sz, '\0'); auto w32 = [&](int at, int v) { memcpy(&o[at], &v, 4); };
    o[0] = 'B'; o[1] = 'M'; w32(2, sz); w32(10, 54); w32(14, 40); w32(18, m.w); w32(22, m.h); o[26] = 1; o[28] = 24; w32(34, st * m.h);
    for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) for (int c = 0; c < 3; c++) o[54 + (size_t)(m.h - 1 - y) * st + x * 3 + 2 - c] = (char)m.p[((size_t)y * m.w + x) * 3 + c];
    spill(path, o);
}
// Animated GIF: one median-cut palette for all frames, pixels that did not change are left transparent.
static void writeGIF(const std::string& path, std::vector<Img> fr, int delay) {
    // ordered dither, fixed to the screen so still areas stay still between frames
    static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    for (auto& m : fr) for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) { int o = (B[(y & 3) * 4 + (x & 3)] * 2 - 15) * 2 / 5; for (int c = 0; c < 3; c++) { uint8_t& v = m.p[((size_t)y * m.w + x) * 3 + c]; v = (uint8_t)std::min(255, std::max(0, v + o)); } }
    struct Bin { int c[3], n; }; std::vector<int> hist(1 << 18, 0);
    auto key = [](const uint8_t* q) { return (q[0] >> 2) << 12 | (q[1] >> 2) << 6 | (q[2] >> 2); };
    for (auto& m : fr) for (size_t i = 0; i < m.p.size(); i += 3) hist[key(&m.p[i])]++;
    std::vector<Bin> bins; for (int i = 0; i < 1 << 18; i++) if (hist[i]) bins.push_back({ { i >> 12, i >> 6 & 63, i & 63 }, (int)std::ceil(std::pow((double)hist[i], 0.6)) });
    struct Box { int a, b; double score; int ax; }; std::vector<Box> bx;
    auto mk = [&](int a, int b) { Box q{ a, b, 0, 0 }; double tot = 0; for (int c = 0; c < 3; c++) { double s = 0, s2 = 0, n = 0; for (int i = a; i < b; i++) { double v = bins[i].c[c], w = bins[i].n; s += v * w; s2 += v * v * w; n += w; } double var = s2 - s * s / n; if (var > q.score) { q.score = var; q.ax = c; } tot += var; } q.score = tot; return q; };
    bx.push_back(mk(0, (int)bins.size()));
    while (bx.size() < 255) {
        size_t bi = 0; for (size_t i = 1; i < bx.size(); i++) if (bx[i].score > bx[bi].score) bi = i;
        Box q = bx[bi]; if (q.b - q.a < 2 || q.score <= 0) break;
        std::sort(bins.begin() + q.a, bins.begin() + q.b, [&](const Bin& l, const Bin& r) { return l.c[q.ax] < r.c[q.ax]; });
        double s = 0, n = 0; for (int i = q.a; i < q.b; i++) { s += (double)bins[i].c[q.ax] * bins[i].n; n += bins[i].n; }
        int m = q.a + 1; while (m < q.b - 1 && bins[m].c[q.ax] < s / n) m++;
        bx[bi] = mk(q.a, m); bx.push_back(mk(m, q.b));
    }
    std::vector<uint8_t> lut(1 << 18, 0); std::string o = "GIF89a"; auto u16 = [&](int v) { o += (char)(v & 255); o += (char)(v >> 8); };
    u16(fr[0].w); u16(fr[0].h); o += (char)0xF7; o += '\0'; o += '\0'; std::vector<Bin> pal;
    for (auto& q : bx) { double s[3] = {}, n = 0; for (int i = q.a; i < q.b; i++) { n += bins[i].n; for (int c = 0; c < 3; c++) s[c] += (double)bins[i].c[c] * bins[i].n; } Bin b{}; for (int c = 0; c < 3; c++) b.c[c] = (int)std::lround(s[c] / n * 255 / 63); pal.push_back(b); }
    while (pal.size() < 256) pal.push_back(Bin{});
    for (auto& b : pal) for (int c = 0; c < 3; c++) o += (char)b.c[c];
    for (auto& b : bins) { int best = 1 << 30, bi = 0; for (size_t i = 0; i < bx.size(); i++) { int e = 0; for (int c = 0; c < 3; c++) { int v = b.c[c] * 255 / 63 - pal[i].c[c]; e += v * v; } if (e < best) { best = e; bi = (int)i; } } lut[b.c[0] << 12 | b.c[1] << 6 | b.c[2]] = (uint8_t)bi; }
    o += "\x21\xFF\x0BNETSCAPE2.0"; o += '\3'; o += '\1'; u16(0); o += '\0';
    std::vector<uint8_t> shown;
    for (auto& m : fr) {
        size_t n = (size_t)m.w * m.h; std::vector<uint8_t> ix(n); for (size_t i = 0; i < n; i++) ix[i] = lut[key(&m.p[i * 3])];
        std::vector<uint8_t> send = ix; if (!shown.empty()) for (size_t i = 0; i < n; i++) if (ix[i] == shown[i]) send[i] = 255;
        shown = ix;
        o += "\x21\xF9\x04"; o += (char)5; u16(delay); o += (char)255; o += '\0'; o += ','; u16(0); u16(0); u16(m.w); u16(m.h); o += '\0'; o += (char)8;
        std::string z; uint32_t acc = 0; int nb = 0; auto put = [&](int code, int bits) { acc |= (uint32_t)code << nb; nb += bits; while (nb >= 8) { z += (char)(acc & 255); acc >>= 8; nb -= 8; } };
        std::vector<int16_t> nx(4096 * 256, -1); int next = 258, bits = 9, cur = send[0]; put(256, 9);
        for (size_t i = 1; i < n; i++) {
            int c = send[i], k = nx[cur * 256 + c]; if (k >= 0) { cur = k; continue; }
            put(cur, bits);
            if (next < 4096) { nx[cur * 256 + c] = (int16_t)next++; if (next > (1 << bits) && bits < 12) bits++; }
            else { put(256, bits); std::fill(nx.begin(), nx.end(), (int16_t)-1); next = 258; bits = 9; }
            cur = c;
        }
        put(cur, bits); put(257, bits); if (nb) z += (char)(acc & 255);
        for (size_t i = 0; i < z.size(); i += 255) { size_t k = std::min<size_t>(255, z.size() - i); o += (char)k; o.append(z, i, k); }
        o += '\0';
    }
    o += ';'; spill(path, o);
}

// ------------------------------------------------------------------ driver
struct Fx { std::string id, name, group, font, text, src; fx::Fn fn; Field field; bool letters = false; };
static std::vector<std::string> split(const std::string& s, char c) { std::vector<std::string> o(1); for (char k : s) if (k == c) o.push_back(""); else if (k != '\r') o.back() += k; return o; }
static void rep(std::string& s, const std::string& a, const std::string& b) { size_t p = s.find(a); if (p == std::string::npos) { fprintf(stderr, "template is missing %s\n", a.c_str()); exit(1); } s.replace(p, a.size(), b); }

static const int TW = 300, TH = 132, COLS = 3, FRAMES = 24; static const float LOOP = 2.4f;
static void tile(Img& m, int ox, int oy, const Fx& e, int frame) {
    float cap = std::min(58.f, (TW - 56) / (e.field.width + 0.1f)), T = frame * LOOP / FRAMES;
    g_field = &e.field; fx::uPx = 1 / cap; fx::uW = e.field.width; fx::uN = (int)e.field.let.size();
    float x0 = (TW - e.field.width * cap) / 2, k = std::max(0.f, (T - LOOP * 0.75f) / (LOOP * 0.25f));       // last quarter fades into the start, so the loop is seamless
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        fx::vec2 p((x + 0.5f - x0) / cap, (TH / 2.f - y - 0.5f) / cap + 0.5f);
        fx::vec4 c = e.fn(p, LOOP * 2 + T); if (k > 0) c = c * (1 - k) + e.fn(p, LOOP + T) * k;
        float edge = std::min({ x + 0.5f, TW - x - 0.5f, y + 0.5f, TH - y - 0.5f }), card = edge < 3 ? 0.f : 1.f, v[3] = { c.x, c.y, c.z }, bg[3] = { 0.098f, 0.098f, 0.128f }, out[3] = { 0.055f, 0.055f, 0.072f };
        float f = fx::smoothstep(3, 9, edge);
        for (int q = 0; q < 3; q++) { float r = card > 0 ? v[q] * f + bg[q] * (1 - fx::clamp(c.w * f, 0, 1)) : out[q]; m.p[((size_t)(oy + y) * m.w + ox + x) * 3 + q] = (uint8_t)std::lround(fx::clamp(r, 0, 1) * 255); }
    }
}
template <class F> static void parallel(int n, F f) {
    std::atomic<int> next{ 0 }; std::vector<std::thread> th;
    for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); i++) th.emplace_back([&] { for (int j; (j = next++) < n;) f(j); });
    for (auto& t : th) t.join();
}

int main() {
    auto t0 = std::chrono::steady_clock::now(); namespace fs = std::filesystem;
    std::string src = slurp("src/fx.glsl") + slurp("src/fx2.glsl") + slurp("src/fx3.glsl") + slurp("src/fx4.glsl"), common = src.substr(0, src.find("//@ ")); std::vector<Fx> E;
    for (size_t p = src.find("//@ "); p != std::string::npos;) {
        size_t nl = src.find('\n', p), q = src.find("//@ ", nl); auto h = split(src.substr(p + 4, nl - p - 4), '|');
        Fx e; if (h.size() == 6 && h[5] == "L") { e.letters = true; h.pop_back(); }
        if (h.size() != 5) { fprintf(stderr, "bad header at effect %d\n", (int)E.size()); return 1; }
        e.id = h[0]; e.name = h[1]; e.group = h[2]; e.font = h[3]; e.text = h[4]; e.src = src.substr(nl + 1, q == std::string::npos ? q : q - nl - 1); e.fn = nullptr;
        for (auto& f : FNS) if (e.id == f.id) e.fn = f.fn;
        if (!e.fn) { fprintf(stderr, "effect %s is not in FNS\n", e.id.c_str()); return 1; }
        E.push_back(e); p = q;
    }
    if (E.size() != sizeof FNS / sizeof FNS[0]) { fprintf(stderr, "fx.glsl has %d effects, FNS has %d\n", (int)E.size(), (int)(sizeof FNS / sizeof FNS[0])); return 1; }
    std::map<std::string, std::string> file; std::string fonts = "["; auto man = split(slurp("manifest.tsv"), '\n');
    for (size_t i = 1; i < man.size(); i++) { auto c = split(man[i], '\t'); if (c.size() < 9) continue; if (c[4] == "Regular") { file[c[3]] = c[5]; fonts += (fonts.size() > 1 ? ",[\"" : "[\"") + c[3] + "\",\"" + c[1] + "\",\"" + c[5].substr(0, c[5].size() - 11) + "\"]"; } }
    fonts += "]";
    for (auto& e : E) if (!file.count(e.font)) { fprintf(stderr, "%s wants unknown font %s\n", e.id.c_str(), e.font.c_str()); return 1; }
    parallel((int)E.size(), [&](int i) { E[i].field = makeField(file.at(E[i].font), E[i].text, E[i].letters); });

    std::error_code ec; fs::create_directories("effects/shaders"); fs::create_directories("obj");
    std::vector<fs::path> old; for (auto& f : fs::directory_iterator("effects")) if (f.path().extension() == ".gif") old.push_back(f.path());      // previews from an earlier run
    for (auto& f : old) fs::remove(f, ec);
    std::vector<std::string> groups; for (auto& e : E) if (std::find(groups.begin(), groups.end(), e.group) == groups.end()) groups.push_back(e.group);
    for (size_t g = 0; g < groups.size(); g++) {
        std::vector<int> ids; for (size_t i = 0; i < E.size(); i++) if (E[i].group == groups[g]) ids.push_back((int)i);
        const int cols = ids.size() % COLS ? 2 : COLS, rows = ((int)ids.size() + cols - 1) / cols; std::vector<Img> fr(FRAMES, Img(cols * TW, rows * TH));
        parallel(FRAMES * (int)ids.size(), [&](int j) { int f = j / (int)ids.size(), k = j % (int)ids.size(); tile(fr[f], k % cols * TW, k / cols * TH, E[ids[k]], f); });
        std::string nm; for (char c : groups[g]) nm += c == ' ' ? '-' : (char)tolower((unsigned char)c);
        std::string base = (g < 9 ? "0" : "") + std::to_string(g + 1) + "-" + nm; writeGIF("effects/" + base + ".gif", fr, 10); writeBMP("obj/fx-" + base + ".bmp", fr[13]);
    }

    const std::string head = "#version 300 es\nprecision highp float;\nprecision highp int;\n"
        "uniform sampler2D uSdf;   // signed distance to the letter edge in cap heights, positive inside (float texture, linear filter)\n"
        "uniform vec4 uBox;        // area the texture covers, in cap heights: left, bottom, width, height\n"
        "uniform float uPx, uW, uTime;\nin vec2 vP;               // position in cap heights\nout vec4 oCol;\nfloat sd(vec2 p) { return texture(uSdf, (p - uBox.xy) / uBox.zw).r; }\n"
        "// Letter effects only: number of letters (no spaces) and for each one its left edge, right edge and how far right\n"
        "// it is moved in uSdf. Their uSdf has the letters 0.6 cap heights further apart than the text, so shift = 0.6 * index.\n"
        "uniform int uN;\nuniform vec4 uL[24];\nvec4 letter(int i) { return uL[i]; }\n"
        "float ltr(int i, vec2 p) { vec4 l = uL[i]; return p.x < l.x - 0.28 || p.x > l.y + 0.28 ? -0.28 : sd(p + vec2(l.z, 0.0)); }\n";
    std::string js = "[";
    auto esc = [](const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '\r') continue; if (c == '\n') o += "\\n"; else { if (c == '"' || c == '\\') o += '\\'; o += c; } } return o + "\""; };
    for (auto& e : E) {
        spill("effects/shaders/" + e.id + ".frag", head + common + e.src + "void main() { oCol = fx_" + e.id + "(vP, uTime); }\n");
        js += (js.size() > 1 ? ",\n{" : "{") + std::string("id:") + esc(e.id) + ",name:" + esc(e.name) + ",group:" + esc(e.group) + ",font:" + esc(e.font) + ",text:" + esc(e.text) + ",letters:" + (e.letters ? "true" : "false") + ",src:" + esc(e.src) + "}";
    }
    js += "]";
    std::string html = slurp("src/effects_template.html");
    rep(html, "/*HEAD*/\"\"", esc(head)); rep(html, "/*COMMON*/\"\"", esc(common)); rep(html, "/*EFFECTS*/[]", js); rep(html, "/*FONTS*/[]", fonts);
    spill("effects.html", html);
    printf("fontfx: %d effects, %d preview sheets, %.1fs\n", (int)E.size(), (int)groups.size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return 0;
}
