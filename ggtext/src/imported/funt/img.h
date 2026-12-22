#pragma once
#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <string>

#define PI_F 3.14159265358979f

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(seed ? seed : 0x9E3779B97F4A7C15ull) {}
    uint64_t next() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    float f() { return (float)(next() >> 40) * (1.0f / 16777216.0f); }
    float r(float a, float b) { return a + (b - a) * f(); }
    int i(int a, int b) { if (b <= a) return a; return a + (int)(next() % (uint64_t)(b - a + 1)); }
    bool chance(float p) { return f() < p; }
};

inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float sat(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float smoothstep(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

inline int CR(uint32_t c) { return (c >> 16) & 255; }
inline int CG(uint32_t c) { return (c >> 8) & 255; }
inline int CB(uint32_t c) { return c & 255; }
inline uint32_t rgb(int r, int g, int b) { return 0xFF000000u | ((uint32_t)clampi(r, 0, 255) << 16) | ((uint32_t)clampi(g, 0, 255) << 8) | (uint32_t)clampi(b, 0, 255); }
inline uint32_t rgbf(float r, float g, float b) { return rgb((int)(r * 255 + .5f), (int)(g * 255 + .5f), (int)(b * 255 + .5f)); }
inline float lumc(uint32_t c) { return (CR(c) * 0.299f + CG(c) * 0.587f + CB(c) * 0.114f) / 255.f; }
inline uint32_t mixc(uint32_t a, uint32_t b, float t) {
    return rgb((int)(CR(a) + (CR(b) - CR(a)) * t + .5f), (int)(CG(a) + (CG(b) - CG(a)) * t + .5f), (int)(CB(a) + (CB(b) - CB(a)) * t + .5f));
}
inline uint32_t mulc(uint32_t c, float k) { return rgb((int)(CR(c) * k + .5f), (int)(CG(c) * k + .5f), (int)(CB(c) * k + .5f)); }
inline uint32_t gray(float l) { int v = (int)(sat(l) * 255 + .5f); return rgb(v, v, v); }
inline int dist2c(uint32_t a, uint32_t b) { int dr = CR(a) - CR(b), dg = CG(a) - CG(b), db = CB(a) - CB(b); return dr * dr * 3 + dg * dg * 4 + db * db * 2; }

inline void rgb2hsv(uint32_t c, float& h, float& s, float& v) {
    float r = CR(c) / 255.f, g = CG(c) / 255.f, b = CB(c) / 255.f;
    float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
    v = mx; float d = mx - mn; s = mx > 0 ? d / mx : 0;
    if (d < 1e-6f) { h = 0; return; }
    if (mx == r) h = (g - b) / d + (g < b ? 6.f : 0.f);
    else if (mx == g) h = (b - r) / d + 2;
    else h = (r - g) / d + 4;
    h /= 6;
}
inline uint32_t hsv2rgb(float h, float s, float v) {
    h = h - floorf(h); s = sat(s); v = sat(v);
    float hh = h * 6; int i = (int)hh; float f = hh - i;
    float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    switch (i % 6) {
    case 0: return rgbf(v, t, p);
    case 1: return rgbf(q, v, p);
    case 2: return rgbf(p, v, t);
    case 3: return rgbf(p, q, v);
    case 4: return rgbf(t, p, v);
    default: return rgbf(v, p, q);
    }
}

struct Image {
    int w = 0, h = 0;
    std::vector<uint32_t> p;
    Image() {}
    Image(int W, int H, uint32_t c = 0xFF000000u) : w(W), h(H), p((size_t)W * H, c) {}
    bool empty() const { return w <= 0 || h <= 0; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    uint32_t& operator()(int x, int y) { return p[(size_t)y * w + x]; }
    uint32_t get(int x, int y) const { x = clampi(x, 0, w - 1); y = clampi(y, 0, h - 1); return p[(size_t)y * w + x]; }
};

inline uint32_t sampleBil(const Image& im, float x, float y) {
    int x0 = (int)floorf(x), y0 = (int)floorf(y);
    float fx = x - x0, fy = y - y0;
    uint32_t a = im.get(x0, y0), b = im.get(x0 + 1, y0), c = im.get(x0, y0 + 1), d = im.get(x0 + 1, y0 + 1);
    float w00 = (1 - fx) * (1 - fy), w10 = fx * (1 - fy), w01 = (1 - fx) * fy, w11 = fx * fy;
    return rgb((int)(CR(a) * w00 + CR(b) * w10 + CR(c) * w01 + CR(d) * w11 + .5f),
               (int)(CG(a) * w00 + CG(b) * w10 + CG(c) * w01 + CG(d) * w11 + .5f),
               (int)(CB(a) * w00 + CB(b) * w10 + CB(c) * w01 + CB(d) * w11 + .5f));
}

inline Image resizeImg(const Image& s, int W, int H) {
    if (W < 1) W = 1;
    if (H < 1) H = 1;
    Image d(W, H);
    if (W < s.w || H < s.h) {
        for (int y = 0; y < H; y++) {
            int sy0 = (int)((long long)y * s.h / H), sy1 = std::max(sy0 + 1, (int)((long long)(y + 1) * s.h / H));
            for (int x = 0; x < W; x++) {
                int sx0 = (int)((long long)x * s.w / W), sx1 = std::max(sx0 + 1, (int)((long long)(x + 1) * s.w / W));
                int r = 0, g = 0, b = 0, n = 0;
                for (int yy = sy0; yy < sy1 && yy < s.h; yy++)
                    for (int xx = sx0; xx < sx1 && xx < s.w; xx++) { uint32_t c = s.p[(size_t)yy * s.w + xx]; r += CR(c); g += CG(c); b += CB(c); n++; }
                if (n < 1) n = 1;
                d(x, y) = rgb(r / n, g / n, b / n);
            }
        }
    } else {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
                d(x, y) = sampleBil(s, (x + .5f) * s.w / W - .5f, (y + .5f) * s.h / H - .5f);
    }
    return d;
}

inline Image resizeNearest(const Image& s, int W, int H) {
    Image d(W, H);
    for (int y = 0; y < H; y++) {
        int sy = std::min(s.h - 1, (int)((long long)y * s.h / H));
        for (int x = 0; x < W; x++) d(x, y) = s.p[(size_t)sy * s.w + std::min(s.w - 1, (int)((long long)x * s.w / W))];
    }
    return d;
}

inline Image transposeImg(const Image& s) {
    Image d(s.h, s.w);
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) d(y, x) = s.p[(size_t)y * s.w + x];
    return d;
}

inline void blurH(Image& im, int r) {
    if (r < 1) return;
    std::vector<uint32_t> row(im.w);
    int n = 2 * r + 1;
    for (int y = 0; y < im.h; y++) {
        memcpy(row.data(), &im.p[(size_t)y * im.w], im.w * 4);
        int sr = 0, sg = 0, sb = 0;
        for (int i = -r; i <= r; i++) { uint32_t c = row[clampi(i, 0, im.w - 1)]; sr += CR(c); sg += CG(c); sb += CB(c); }
        for (int x = 0; x < im.w; x++) {
            im.p[(size_t)y * im.w + x] = rgb(sr / n, sg / n, sb / n);
            uint32_t a = row[clampi(x + r + 1, 0, im.w - 1)], b = row[clampi(x - r, 0, im.w - 1)];
            sr += CR(a) - CR(b); sg += CG(a) - CG(b); sb += CB(a) - CB(b);
        }
    }
}
inline void blurV(Image& im, int r) {
    if (r < 1) return;
    std::vector<uint32_t> col(im.h);
    int n = 2 * r + 1;
    for (int x = 0; x < im.w; x++) {
        for (int y = 0; y < im.h; y++) col[y] = im.p[(size_t)y * im.w + x];
        int sr = 0, sg = 0, sb = 0;
        for (int i = -r; i <= r; i++) { uint32_t c = col[clampi(i, 0, im.h - 1)]; sr += CR(c); sg += CG(c); sb += CB(c); }
        for (int y = 0; y < im.h; y++) {
            im.p[(size_t)y * im.w + x] = rgb(sr / n, sg / n, sb / n);
            uint32_t a = col[clampi(y + r + 1, 0, im.h - 1)], b = col[clampi(y - r, 0, im.h - 1)];
            sr += CR(a) - CR(b); sg += CG(a) - CG(b); sb += CB(a) - CB(b);
        }
    }
}
inline void blur(Image& im, int r, int passes = 2) { for (int i = 0; i < passes; i++) { blurH(im, r); blurV(im, r); } }

inline std::vector<float> lumMap(const Image& im) {
    std::vector<float> L(im.p.size());
    for (size_t i = 0; i < im.p.size(); i++) L[i] = lumc(im.p[i]);
    return L;
}
inline void blurF(std::vector<float>& m, int w, int h, int r, int passes = 2) {
    if (r < 1) return;
    std::vector<float> line(std::max(w, h));
    float n = 2.f * r + 1;
    for (int p = 0; p < passes; p++) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) line[x] = m[(size_t)y * w + x];
            float s = 0;
            for (int i = -r; i <= r; i++) s += line[clampi(i, 0, w - 1)];
            for (int x = 0; x < w; x++) { m[(size_t)y * w + x] = s / n; s += line[clampi(x + r + 1, 0, w - 1)] - line[clampi(x - r, 0, w - 1)]; }
        }
        for (int x = 0; x < w; x++) {
            for (int y = 0; y < h; y++) line[y] = m[(size_t)y * w + x];
            float s = 0;
            for (int i = -r; i <= r; i++) s += line[clampi(i, 0, h - 1)];
            for (int y = 0; y < h; y++) { m[(size_t)y * w + x] = s / n; s += line[clampi(y + r + 1, 0, h - 1)] - line[clampi(y - r, 0, h - 1)]; }
        }
    }
}

inline void blendPx(Image& im, int x, int y, uint32_t c, float a) {
    if (a <= 0 || !im.in(x, y)) return;
    uint32_t& d = im(x, y);
    d = a >= 1 ? (c | 0xFF000000u) : mixc(d, c, a);
}
inline void fillRect(Image& im, int x, int y, int w, int h, uint32_t c, float a = 1) {
    int x0 = std::max(0, x), y0 = std::max(0, y), x1 = std::min(im.w, x + w), y1 = std::min(im.h, y + h);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++) {
            if (a >= 1) im.p[(size_t)yy * im.w + xx] = c | 0xFF000000u;
            else im.p[(size_t)yy * im.w + xx] = mixc(im.p[(size_t)yy * im.w + xx], c, a);
        }
}
inline void fillCircle(Image& im, float cx, float cy, float r, uint32_t c, float a = 1) {
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(im.w - 1, x1); y1 = std::min(im.h - 1, y1);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
            float cov = sat(r - d + .5f);
            if (cov > 0) blendPx(im, x, y, c, cov * a);
        }
}
inline void fillEllipse(Image& im, float cx, float cy, float rx, float ry, float ang, uint32_t c, float a = 1) {
    float R = std::max(rx, ry) + 1;
    int x0 = std::max(0, (int)floorf(cx - R)), x1 = std::min(im.w - 1, (int)ceilf(cx + R));
    int y0 = std::max(0, (int)floorf(cy - R)), y1 = std::min(im.h - 1, (int)ceilf(cy + R));
    float ca = cosf(ang), sa = sinf(ang), mr = std::max(0.5f, std::min(rx, ry));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x - cx, dy = y - cy;
            float u = (dx * ca + dy * sa) / rx, v = (-dx * sa + dy * ca) / ry;
            float q = sqrtf(u * u + v * v);
            float cov = sat((1 - q) * mr + .5f);
            if (cov > 0) blendPx(im, x, y, c, cov * a);
        }
}
inline void drawLine(Image& im, float x0, float y0, float x1, float y1, float th, uint32_t c, float a = 1) {
    float hr = th * .5f + 1;
    int bx0 = std::max(0, (int)floorf(std::min(x0, x1) - hr)), bx1 = std::min(im.w - 1, (int)ceilf(std::max(x0, x1) + hr));
    int by0 = std::max(0, (int)floorf(std::min(y0, y1) - hr)), by1 = std::min(im.h - 1, (int)ceilf(std::max(y0, y1) + hr));
    float dx = x1 - x0, dy = y1 - y0, ll = dx * dx + dy * dy;
    for (int y = by0; y <= by1; y++)
        for (int x = bx0; x <= bx1; x++) {
            float t = ll > 0 ? sat(((x - x0) * dx + (y - y0) * dy) / ll) : 0;
            float px = x0 + dx * t - x, py = y0 + dy * t - y;
            float d = sqrtf(px * px + py * py);
            float cov = sat(th * .5f - d + .5f);
            if (cov > 0) blendPx(im, x, y, c, cov * a);
        }
}
inline void fillTri(Image& im, float ax, float ay, float bx, float by, float cx, float cy, uint32_t c) {
    int x0 = std::max(0, (int)floorf(std::min(ax, std::min(bx, cx)))), x1 = std::min(im.w - 1, (int)ceilf(std::max(ax, std::max(bx, cx))));
    int y0 = std::max(0, (int)floorf(std::min(ay, std::min(by, cy)))), y1 = std::min(im.h - 1, (int)ceilf(std::max(ay, std::max(by, cy))));
    float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (fabsf(area) < 1e-6f) return;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float px = x + .5f, py = y + .5f;
            float w0 = (bx - px) * (cy - py) - (by - py) * (cx - px);
            float w1 = (cx - px) * (ay - py) - (cy - py) * (ax - px);
            float w2 = (ax - px) * (by - py) - (ay - py) * (bx - px);
            if (area > 0 ? (w0 >= 0 && w1 >= 0 && w2 >= 0) : (w0 <= 0 && w1 <= 0 && w2 <= 0)) im(x, y) = c | 0xFF000000u;
        }
}

inline int nearestIdx(const std::vector<uint32_t>& pal, uint32_t c) {
    int best = 0, bd = 0x7fffffff;
    for (size_t i = 0; i < pal.size(); i++) { int d = dist2c(pal[i], c); if (d < bd) { bd = d; best = (int)i; } }
    return best;
}
inline void ditherFS(Image& im, const std::vector<uint32_t>& pal) {
    int w = im.w, h = im.h;
    std::vector<float> e((size_t)w * h * 3);
    for (size_t i = 0; i < im.p.size(); i++) { e[i * 3] = (float)CR(im.p[i]); e[i * 3 + 1] = (float)CG(im.p[i]); e[i * 3 + 2] = (float)CB(im.p[i]); }
    auto add = [&](int x, int y, float r, float g, float b, float k) {
        if (x < 0 || x >= w || y >= h) return;
        size_t j = ((size_t)y * w + x) * 3; e[j] += r * k; e[j + 1] += g * k; e[j + 2] += b * k;
    };
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t j = ((size_t)y * w + x) * 3;
            uint32_t c = rgb((int)e[j], (int)e[j + 1], (int)e[j + 2]);
            uint32_t q = pal[nearestIdx(pal, c)];
            float er = e[j] - CR(q), eg = e[j + 1] - CG(q), eb = e[j + 2] - CB(q);
            im.p[(size_t)y * w + x] = q;
            add(x + 1, y, er, eg, eb, 7 / 16.f); add(x - 1, y + 1, er, eg, eb, 3 / 16.f);
            add(x, y + 1, er, eg, eb, 5 / 16.f); add(x + 1, y + 1, er, eg, eb, 1 / 16.f);
        }
}
static const int kBayer4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
inline void ditherOrdered(Image& im, const std::vector<uint32_t>& pal, float spread) {
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float t = (kBayer4[(y & 3) * 4 + (x & 3)] + .5f) / 16.f - .5f;
            uint32_t c = im(x, y);
            int o = (int)(t * spread);
            im(x, y) = pal[nearestIdx(pal, rgb(CR(c) + o, CG(c) + o, CB(c) + o))];
        }
}
inline std::vector<uint32_t> kmeans(const Image& im, int k, Rng& R) {
    std::vector<uint32_t> s;
    for (int i = 0; i < 3000; i++) s.push_back(im.p[R.next() % im.p.size()]);
    std::vector<uint32_t> c;
    c.push_back(s[0]);
    while ((int)c.size() < k) {
        int bi = 0, bd = -1;
        for (size_t i = 0; i < s.size(); i += 3) { int d = dist2c(s[i], c[nearestIdx(c, s[i])]); if (d > bd) { bd = d; bi = (int)i; } }
        c.push_back(s[bi]);
    }
    for (int it = 0; it < 8; it++) {
        std::vector<long long> sr(k), sg(k), sb(k), n(k);
        for (auto v : s) { int j = nearestIdx(c, v); sr[j] += CR(v); sg[j] += CG(v); sb[j] += CB(v); n[j]++; }
        for (int j = 0; j < k; j++) if (n[j]) c[j] = rgb((int)(sr[j] / n[j]), (int)(sg[j] / n[j]), (int)(sb[j] / n[j]));
    }
    return c;
}

struct Noise {
    uint32_t seed;
    explicit Noise(uint32_t s = 1) : seed(s) {}
    float hash(int x, int y) const {
        uint32_t h = seed ^ ((uint32_t)x * 374761393u) ^ ((uint32_t)y * 668265263u);
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float)((h ^ (h >> 16)) & 0xFFFFFF) / 16777215.0f;
    }
    float v(float x, float y) const {
        int xi = (int)floorf(x), yi = (int)floorf(y);
        float fx = x - xi, fy = y - yi;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        float a = hash(xi, yi), b = hash(xi + 1, yi), c = hash(xi, yi + 1), d = hash(xi + 1, yi + 1);
        return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
    }
    float fbm(float x, float y, int oct = 4) const {
        float s = 0, a = .5f, n = 0;
        for (int i = 0; i < oct; i++) { s += v(x, y) * a; n += a; x *= 2.03f; y *= 2.03f; a *= .5f; }
        return s / n;
    }
};

template <class F> inline Image warpImg(const Image& s, int W, int H, F f) {
    Image d(W, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) { float sx, sy; f((float)x, (float)y, sx, sy); d(x, y) = sampleBil(s, sx, sy); }
    return d;
}
