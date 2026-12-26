// Drawing an image at any size: Lanczos3, or whole pixels only. On the CPU, only the visible part.
#pragma once
#include "image.h"
#include <atomic>
#include <cmath>
#include <emmintrin.h>
#include <functional>

const uint32_t BACKGROUND = 0xff1b1b1b;

struct Target {
    uint32_t* px;
    int w, h;
};

// The whole image is dw x dh on screen and its top left corner sits at ox, oy (often negative)
struct View {
    int ox = 0, oy = 0, dw = 1, dh = 1;
};

inline void parallelRows(int y0, int y1, const std::function<void(int, int)>& fn) {
    struct Job {
        std::atomic<int> next;
        int y1, step;
        const std::function<void(int, int)>* fn;
        void run() {
            for (;;) {
                int a = next.fetch_add(step);
                if (a >= y1) return;
                (*fn)(a, std::min(y1, a + step));
            }
        }
    } job;
    int threads = std::max(1, std::min(10, (int)std::thread::hardware_concurrency() / 2));
    job.next = y0;
    job.y1 = y1;
    job.step = std::max(8, (y1 - y0 + threads * 2 - 1) / (threads * 2));
    job.fn = &fn;
    PTP_WORK work = CreateThreadpoolWork([](PTP_CALLBACK_INSTANCE, void* p, PTP_WORK) { ((Job*)p)->run(); }, &job, nullptr);
    if (work) for (int i = 1; i < threads; i++) SubmitThreadpoolWork(work);
    job.run();
    if (work) {
        WaitForThreadpoolWorkCallbacks(work, FALSE);
        CloseThreadpoolWork(work);
    }
}

// Transparent images lie on a gray checkerboard
inline uint32_t checker(int x, int y) { return ((x >> 3) ^ (y >> 3)) & 1 ? 0x91 : 0x7b; }

inline uint32_t overChecker(uint32_t p, int x, int y) {
    uint32_t a = p >> 24;
    if (a == 255) return p;
    uint32_t bg = (checker(x, y) * (255 - a) + 127) / 255, out = 0xff000000;
    for (int s = 0; s < 24; s += 8) out |= std::min(255u, ((p >> s) & 255) + bg) << s;
    return out;
}

struct Weights {
    int taps = 0;
    std::vector<int> start;
    std::vector<float> w;
};

inline double lanczos3(double x) {
    const double pi = 3.14159265358979323846;
    x = std::fabs(x);
    if (x < 1e-9) return 1;
    if (x >= 3) return 0;
    return 3 * std::sin(pi * x) * std::sin(pi * x / 3) / (pi * pi * x * x);
}

// For the output pixels d0..d1 of an axis that shows src pixels on dst pixels. Making an image smaller
// widens the filter, so every source pixel counts and nothing shimmers.
inline Weights lanczosWeights(int src, int dst, int d0, int d1) {
    Weights r;
    double ratio = (double)src / dst, wide = std::max(1.0, ratio), support = 3 * wide;
    int span = (int)std::ceil(support * 2) + 1;
    r.taps = std::min(span, src);
    r.start.resize(d1 - d0);
    r.w.assign((size_t)(d1 - d0) * r.taps, 0.f);
    std::vector<double> sum(r.taps);
    for (int d = d0; d < d1; d++) {
        double center = (d + 0.5) * ratio - 0.5;
        int lo = (int)std::ceil(center - support), start = std::max(0, std::min(lo, src - r.taps));
        std::fill(sum.begin(), sum.end(), 0.0);
        double total = 0;
        for (int k = lo; k < lo + span; k++) {
            double v = lanczos3((k - center) / wide);
            if (v == 0) continue;
            int at = std::max(0, std::min(src - 1, k)) - start;  // past the edge: repeat the edge pixel
            sum[std::max(0, std::min(r.taps - 1, at))] += v;
            total += v;
        }
        r.start[d - d0] = start;
        float* w = &r.w[(size_t)(d - d0) * r.taps];
        for (int k = 0; k < r.taps; k++) w[k] = (float)(sum[k] / total);
    }
    return r;
}

inline void fillAround(const Target& t, int x0, int y0, int x1, int y1) {
    for (int y = 0; y < t.h; y++) {
        uint32_t* d = t.px + (size_t)y * t.w;
        if (y < y0 || y >= y1) std::fill(d, d + t.w, BACKGROUND);
        else {
            std::fill(d, d + x0, BACKGROUND);
            std::fill(d + x1, d + t.w, BACKGROUND);
        }
    }
}

inline bool visiblePart(const Target& t, const View& v, int& x0, int& y0, int& x1, int& y1) {
    x0 = std::max(0, v.ox);
    y0 = std::max(0, v.oy);
    x1 = std::min(t.w, v.ox + v.dw);
    y1 = std::min(t.h, v.oy + v.dh);
    if (x1 <= x0 || y1 <= y0) {
        std::fill(t.px, t.px + (size_t)t.w * t.h, BACKGROUND);
        return false;
    }
    fillAround(t, x0, y0, x1, y1);
    return true;
}

inline void drawLanczos(const Image& im, const View& v, const Target& t) {
    int x0, y0, x1, y1;
    if (!visiblePart(t, v, x0, y0, x1, y1)) return;
    Weights wx = lanczosWeights(im.w, v.dw, x0 - v.ox, x1 - v.ox);
    Weights wy = lanczosWeights(im.h, v.dh, y0 - v.oy, y1 - v.oy);
    const int n = x1 - x0;
    parallelRows(y0, y1, [&](int a, int b) {
        // the last few source rows, already resized sideways
        std::vector<float> ring((size_t)wy.taps * n * 4), acc((size_t)n * 4);
        std::vector<int> held(wy.taps, -1);
        const __m128i zero = _mm_setzero_si128();
        for (int y = a; y < b; y++) {
            std::fill(acc.begin(), acc.end(), 0.f);
            const float* w = &wy.w[(size_t)(y - y0) * wy.taps];
            for (int k = 0; k < wy.taps; k++) {
                if (w[k] == 0) continue;
                int sy = wy.start[y - y0] + k, slot = sy % wy.taps;
                float* line = &ring[(size_t)slot * n * 4];
                if (held[slot] != sy) {
                    held[slot] = sy;
                    const uint32_t* s = im.row(sy);
                    for (int x = 0; x < n; x++) {
                        const uint32_t* p = s + wx.start[x];
                        const float* c = &wx.w[(size_t)x * wx.taps];
                        __m128 sum = _mm_setzero_ps();
                        for (int i = 0; i < wx.taps; i++) {
                            __m128i q = _mm_cvtsi32_si128((int)p[i]);
                            q = _mm_unpacklo_epi16(_mm_unpacklo_epi8(q, zero), zero);
                            sum = _mm_add_ps(sum, _mm_mul_ps(_mm_cvtepi32_ps(q), _mm_set1_ps(c[i])));
                        }
                        _mm_storeu_ps(line + (size_t)x * 4, sum);
                    }
                }
                const __m128 f = _mm_set1_ps(w[k]);
                for (int x = 0; x < n * 4; x += 4)
                    _mm_storeu_ps(&acc[x], _mm_add_ps(_mm_loadu_ps(&acc[x]), _mm_mul_ps(_mm_loadu_ps(line + x), f)));
            }
            uint32_t* d = t.px + (size_t)y * t.w + x0;
            for (int x = 0; x < n; x++) {
                __m128i q = _mm_cvtps_epi32(_mm_loadu_ps(&acc[(size_t)x * 4]));
                q = _mm_packs_epi32(q, q);
                uint32_t p = (uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(q, q));
                d[x] = im.opaque ? p | 0xff000000 : overChecker(p, x0 + x, y);
            }
        }
    });
}

// step 3 = every pixel is a 3x3 square, step -3 = every third pixel
inline void drawPixels(const Image& im, const View& v, int step, const Target& t) {
    int x0, y0, x1, y1;
    if (!visiblePart(t, v, x0, y0, x1, y1)) return;
    auto source = [step](int d, int size) { return step > 0 ? d / step : std::min(size - 1, d * -step + (-step) / 2); };
    std::vector<int> col(x1 - x0);
    for (int x = x0; x < x1; x++) col[x - x0] = source(x - v.ox, im.w);
    parallelRows(y0, y1, [&](int a, int b) {
        for (int y = a; y < b; y++) {
            const uint32_t* s = im.row(source(y - v.oy, im.h));
            uint32_t* d = t.px + (size_t)y * t.w;
            if (im.opaque) for (int x = x0; x < x1; x++) d[x] = s[col[x - x0]];
            else for (int x = x0; x < x1; x++) d[x] = overChecker(s[col[x - x0]], x, y);
        }
    });
}
