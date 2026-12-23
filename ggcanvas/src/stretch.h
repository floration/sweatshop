// stretch.h - what the canvas is stretched on: four wooden bars, staples, and a sheet of cloth pulled over them.
// The cloth is worked out as threads that pull and push on each other: tight, it lies flat and is drawn out at every staple; loose, there
// is more cloth than room for it and it buckles, in many small wrinkles when it is soft and a few broad ones when it is stiff.
// What comes out is how far every spot of the canvas lies from where it would be on a perfect rectangle. The shaders read the same
// numbers (shaders\frame.glsl), and the finest things, the folds in the corners and the round edge of the bars, are drawn there.
#pragma once
#include "paint.h"

enum { ON_BARS, ON_BOARD, ON_SHEET, ON_NOTHING }; // what holds the surface up
static int backing(int support) { if (support == BATH) return ON_NOTHING; if (support == 3 || support == 11 || (support >= 37 && support <= 42)) return ON_BOARD; const float k = SUPPORT[support].kind; return k < 1 ? ON_BARS : k >= 5 && k < 6 ? ON_BOARD : ON_SHEET; }

// The settings: plain numbers of 4 bytes, so they go into the painting's file as they are. depth, round, staple in mm, the others from 0 to 1.
struct Stretcher {
    int on = 1; float depth = 19, round = 1.6f, rigid = .55f, warp = .30f, tension = .72f, cloth = .40f, staple = 38, folds = .55f; int painted = 0, staples = 1, seed = 1;
    void tidy() { const Stretcher d; auto fit = [](float& v, float a, float b, float def) { v = v >= a && v <= b ? v : v < a ? a : v > b ? b : def; }; on = on != 0; painted = painted != 0; staples = staples != 0; seed = clampv(seed, 1, 9999); fit(depth, 8, 50, d.depth); fit(round, .3f, 6, d.round); fit(rigid, 0, 1, d.rigid); fit(warp, 0, 1, d.warp); fit(tension, 0, 1, d.tension); fit(cloth, 0, 1, d.cloth); fit(staple, 12, 100, d.staple); fit(folds, 0, 1, d.folds); }
    bool same(const Stretcher& o) const { return !memcmp(this, &o, sizeof o); }
};
static const int NSTRETCH = 5; static const char* STRETCHNAME[NSTRETCH] = { "Shop bought", "Gallery wrap", "By hand", "Old, loose", "Perfect" };
static Stretcher stretcherOf(int k, int seed) {
    Stretcher s; s.seed = seed; if (k == 1) { s.depth = 38; s.rigid = .9f; s.warp = .1f; s.tension = .85f; s.staple = 25; s.folds = .4f; s.round = 2.2f; s.staples = 0; } if (k == 2) { s.rigid = .35f; s.warp = .65f; s.tension = .62f; s.staple = 58; s.folds = .9f; } if (k == 3) { s.rigid = .3f; s.warp = .8f; s.tension = .10f; s.cloth = .35f; s.staple = 65; s.folds = 1; }
    if (k == 4) { s.rigid = 1; s.warp = 0; s.tension = 1; s.cloth = 1; s.staple = 12; s.folds = 0; s.round = .3f; s.staples = 0; } return s;
}

struct Cloth {
    static const int MOST = 96, ROOM = (MOST + 3) * (MOST + 3); // knots along the longer side
    struct Key { Stretcher s; float W = 0, H = 0; int back = ON_NOTHING; bool same(const Key& o) const { return s.same(o.s) && W == o.W && H == o.H && back == o.back; } } key;
    int nx = 0, ny = 0; std::vector<float> v; float bow[4] = {}; double ms = 0; // v: four numbers a knot: how far it moved (x, y), its height, nothing. In units, with one more row all around.
    bool flat() const { return !key.s.on || key.back == ON_NOTHING || v.empty(); }
    static float rnd(int i, int s) { u32 x = (u32)i * 747796405u + (u32)s * 2891336453u + 77u; x = ((x >> ((x >> 28) + 4)) ^ x) * 277803737u; x = (x >> 22) ^ x; return x / 4294967296.0f; }
    static float smoothRnd(float x, int s) { const int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return lerpf(rnd(i, s), rnd(i + 1, s), f) * 2 - 1; }
    // 1 at a staple, -1 between two of them. No hand sets them quite evenly. The same is in frame.glsl. side: 0 top, 1 bottom, 2 left, 3 right
    static float atStaple(float u, float gap, int side, int seed) { const float q = u / gap; return cosf(6.2831853f * (q + .5f + .13f * sinf(q * 1.7f + side * 2.1f + (seed % 97)))); }
    // How far a thin bar gives way in the middle, in mm. Twice as long gives a good deal more; twice as deep a good deal less.
    static float bowOf(const Key& k, int side) { const float L = (side < 2 ? k.W : k.H) / 5, slim = 1.12f - k.s.rigid; return tmin(.022f * L, 2.6f * tmax(0.0f, k.s.tension - .2f) * slim * slim * powf(L / 300, 1.6f) * powf(19 / k.s.depth, .7f)) * (.8f + .4f * rnd(side, k.s.seed)); }
    // How far the edge lies inside a perfect rectangle, u mm along a side
    static float inset(const Key& k, int side, float u) {
        const float L = (side < 2 ? k.W : k.H) / 5, x = u / L; const int S = k.s.seed;
        if (k.back != ON_BARS) return (k.back == ON_BOARD ? .16f : .22f) * (.25f + k.s.warp) * (smoothRnd(u / 23, S * 7 + side) + .5f * smoothRnd(u / 8, S * 7 + side + 40));
        const float crook = k.s.warp * tmin(1.6f, L / 300) * (1.5f * (rnd(side + 10, S) - .5f) * sinf(3.14159f * x) + 1.3f * (rnd(side + 20, S) - .5f) * sinf(6.28318f * x) + .22f * smoothRnd(u / 31, S * 5 + side));
        return 4 * x * (1 - x) * bowOf(k, side) + crook + (.05f + .42f * k.s.tension) * tmin(1.5f, k.s.staple / 38) * (.5f - .5f * atStaple(u, k.s.staple, side, S)) * tmin(1.0f, 12 * x * (1 - x));
    }
    void solve(const Key& k) {
        const double t0 = nowSec(); key = k; key.s.tidy(); const Stretcher& s = key.s; for (int i = 0; i < 4; i++) bow[i] = k.back == ON_BARS ? bowOf(key, i) : 0; const float W = k.W / 5, H = k.H / 5; const float side = tmax(W, H); int m = k.back == ON_BARS ? 24 : 96;
        std::vector<float> x, y, z; int ax = 0, ay = 0; auto fitN = [&](float L) { return clampv((int)(m * L / side + .5f), 8, m); };
        for (;; m *= 2) {
            const int bx = fitN(W), by = fitN(H), w = bx + 1, n = w * (by + 1); const float hx = W / bx, hy = H / by; std::vector<float> X(n), Y(n), Q(n), low(n);
            for (int j = 0; j <= by; j++) for (int i = 0; i <= bx; i++) {
                const int c = j * w + i; const float u = (float)i / bx, v_ = (float)j / by, px = u * W, py = v_ * H; if (ax) { const float fx = u * ax, fy = v_ * ay; const int a = tmin((int)fx, ax - 1), b = tmin((int)fy, ay - 1); const float p = fx - a, q = fy - b; auto mix = [&](const std::vector<float>& o) { const int g = b * (ax + 1) + a; return lerpf(lerpf(o[g], o[g + 1], p), lerpf(o[g + ax + 1], o[g + ax + 2], p), q); }; X[c] = mix(x); Y[c] = mix(y); Q[c] = mix(z); }
                else { const float t = inset(key, 0, px), b = inset(key, 1, px), l = inset(key, 2, py), r = inset(key, 3, py); X[c] = px + l * (1 - u) - r * u; Y[c] = py + t * (1 - v_) - b * v_; Q[c] = .7f * (smoothRnd(px / 37 + 9.3f * j * .37f, s.seed * 3) + smoothRnd(py / 31 + 5.1f * i * .29f, s.seed * 3 + 1)) * sinf(3.14159f * u) * sinf(3.14159f * v_); }
                // the wood holds the rim, and the cloth cannot sink into it further in: it is only cut away a little there
                if (i == 0 || j == 0 || i == bx || j == by) { X[c] = px + (i == 0 ? inset(key, 2, py) : i == bx ? -inset(key, 3, py) : 0); Y[c] = py + (j == 0 ? inset(key, 0, px) : j == by ? -inset(key, 1, px) : 0); if (k.back == ON_BARS) Q[c] = s.warp * 2.2f * (rnd(50, s.seed) > .5f ? 1 : -1) * (2 * u - 1) * (2 * v_ - 1); }
                const float in = tmin(tmin(px, W - px), tmin(py, H - py)); low[c] = in < 38 ? -.05f * in - 2.5f * s.warp : -1e9f;
                if (k.back != ON_BARS) { // no cloth: a stiff board or a sheet of paper that has moved a little
                    const float e = 9, t = inset(key, 0, px) * expf(-py / e), b = inset(key, 1, px) * expf(-(H - py) / e), l = inset(key, 2, py) * expf(-px / e), r = inset(key, 3, py) * expf(-(W - px) / e); X[c] = px + l - r; Y[c] = py + t - b; const float a = rnd(60, s.seed) * 3.14159f, d = ((u - .5f) * cosf(a) + (v_ - .5f) * sinf(a)) * 2; Q[c] = s.warp * (k.back == ON_BOARD ? 1.6f : 5.0f) * (d * d + .25f * sinf(d * 3 + s.seed)) + (k.back == ON_SHEET ? s.warp * .8f * smoothRnd(px / 60, s.seed + 5) * smoothRnd(py / 50, s.seed + 6) : 0); }
            }
            if (k.back == ON_BARS) {
                // Threads both ways, and weaker ones on the bias, where cloth gives. Pulled, every rest length is shorter than the room for it.
                const float strain = lerpf(-.0160f, .0125f, s.tension), rx = (W - inset(key, 2, H / 2) - inset(key, 3, H / 2)) / bx * (1 - strain), ry = (H - inset(key, 0, W / 2) - inset(key, 1, W / 2)) / by * (1 - strain), rd = sqrtf(rx * rx + ry * ry), h2 = hx * hy, B = .10f * powf(45.0f, s.cloth) / h2; // resistance to bending, next to that of a thread to being pulled
                std::vector<float> fx(n), fy(n), fz(n), sum(n), lx(n, 0.0f), ly(n, 0.0f), lz(n, 0.0f), curl(n, 0.0f); const int times = m >= 96 ? 170 : 240;
                for (int it = 0; it < times; it++) {
                    std::fill(fx.begin(), fx.end(), 0.0f); std::fill(fy.begin(), fy.end(), 0.0f); std::fill(fz.begin(), fz.end(), 0.0f); std::fill(sum.begin(), sum.end(), 0.0f);
                    auto pull = [&](int a, int b, float rest, float k_) { const float dx = X[b] - X[a], dy = Y[b] - Y[a], dz = Q[b] - Q[a], l = sqrtf(dx * dx + dy * dy + dz * dz), g = k_ * (1 - rest / tmax(l, 1e-4f)); fx[a] += g * dx; fy[a] += g * dy; fz[a] += g * dz; fx[b] -= g * dx; fy[b] -= g * dy; fz[b] -= g * dz; sum[a] += k_; sum[b] += k_; };
                    for (int j = 0; j <= by; j++) for (int i = 0; i <= bx; i++) { const int c = j * w + i; if (i < bx) pull(c, c + 1, rx, 1); if (j < by) pull(c, c + w, ry, 1); if (i < bx && j < by) { pull(c, c + w + 1, rd, .2f); pull(c + 1, c + w, rd, .2f); } }
                    for (int j = 1; j < by; j++) for (int i = 1; i < bx; i++) { const int c = j * w + i; curl[c] = Q[c - 1] + Q[c + 1] + Q[c - w] + Q[c + w] - 4 * Q[c]; }
                    for (int j = 1; j < by; j++) for (int i = 1; i < bx; i++) {
                        const int c = j * w + i; fz[c] -= B * (curl[c - 1] + curl[c + 1] + curl[c - w] + curl[c + w] - 4 * curl[c]); const float g = .6f / sum[c], gz = .6f / (sum[c] + 20 * B), keep = .93f;
                        lx[c] = keep * lx[c] + g * fx[c]; ly[c] = keep * ly[c] + g * fy[c]; lz[c] = keep * lz[c] + gz * fz[c]; X[c] += lx[c]; Y[c] += ly[c]; Q[c] += lz[c]; if (Q[c] < low[c]) { Q[c] = low[c]; lz[c] = 0; }
                    }
                }
            }
            x = std::move(X); y = std::move(Y); z = std::move(Q); ax = bx; ay = by; if (m >= MOST) break;
        }
        // one more row all around, straight on from the last two, so that a smooth curve through the knots reaches the edge
        nx = ax; ny = ay; const int R = nx + 3; v.assign((size_t)R * (ny + 3) * 4, 0.0f); auto put = [&](int i, int j) { return &v[((size_t)j * R + i) * 4]; };
        for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { const int c = j * (nx + 1) + i; float* p = put(i + 1, j + 1); p[0] = (x[c] - i * W / nx) * 5; p[1] = (y[c] - j * H / ny) * 5; p[2] = z[c] * 5; }
        for (int j = 1; j <= ny + 1; j++) for (int q = 0; q < 3; q++) { put(0, j)[q] = 2 * put(1, j)[q] - put(2, j)[q]; put(nx + 2, j)[q] = 2 * put(nx + 1, j)[q] - put(nx, j)[q]; }
        for (int i = 0; i < R; i++) for (int q = 0; q < 3; q++) { put(i, 0)[q] = 2 * put(i, 1)[q] - put(i, 2)[q]; put(i, ny + 2)[q] = 2 * put(i, ny + 1)[q] - put(i, ny)[q]; } ms = (nowSec() - t0) * 1000;
    }
    // Where a spot of the canvas has moved to, and its height. q in units from the corner. The same as cloth() in frame.glsl.
    v2 moved(v2 q, float* h = nullptr) const {
        if (flat()) { if (h) *h = 0; return { 0, 0 }; } const float u = clampv(q.x * nx / key.W, 0.0f, (float)nx), w = clampv(q.y * ny / key.H, 0.0f, (float)ny); const int i = tmin((int)u, nx - 1), j = tmin((int)w, ny - 1); float a[4], b[4], o[3] = {}; auto spline = [](float f, float* k) { const float g = 1 - f; k[0] = g * g * g / 6; k[1] = (3 * f * f * f - 6 * f * f + 4) / 6; k[2] = (3 * g * g * g - 6 * g * g + 4) / 6; k[3] = f * f * f / 6; }; spline(u - i, a); spline(w - j, b);
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { const float* p = &v[((size_t)(j + y) * (nx + 3) + i + x) * 4]; for (int c = 0; c < 3; c++) o[c] += a[x] * b[y] * p[c]; } if (h) *h = o[2]; return { o[0], o[1] };
    }
    v2 shown(v2 q) const { return q + moved(q); }                                                                          // paint to picture
    v2 under(v2 p) const { if (flat()) return p; v2 q = p; for (int i = 0; i < 4; i++) q = p - moved(q); return q; } // and back
};
