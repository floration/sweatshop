// Pixels: resizing, turning and color conversion, with SSE2 (every 64 bit PC has it). A frame is worked on row by row, so
// everything stays in the cache.
#pragma once
#include "base.h"
#include <emmintrin.h>

struct Picture {            // for the screen
    int frame = -1, w = 0, h = 0;
    std::vector<uint32_t> px;
};

struct Yuv {                // what decoders give: brightness, and color in pairs at half size
    const uint8_t* y = 0, * uv = 0;
    int pitch = 0, w = 0, h = 0;
};

// ---------------------------------------------------------------- resize

// one direction of a resize: for every output pixel a few input pixels and weights that sum to 256
struct Axis {
    int src = 0, dst = 0, taps = 0;
    std::vector<int> at;
    std::vector<int16_t> weights;

    // group: taps are padded to a multiple of this
    void setup(int s, int d, int group) {
        if (s == src && d == dst) return;
        src = s;
        dst = d;
        double ratio = (double)src / dst, reach = std::max(1.0, ratio);
        int real = (int)ceil(reach * 2) + 1;
        taps = (real + group - 1) / group * group;
        at.resize(dst);
        weights.assign((size_t)dst * taps, 0);
        std::vector<double> k(real);
        for (int i = 0; i < dst; i++) {
            double center = (i + .5) * ratio - .5, sum = 0;
            at[i] = clamp((int)ceil(center - reach), 0, std::max(0, src - real));
            for (int j = 0; j < real; j++) {
                k[j] = at[i] + j < src ? std::max(0.0, 1 - fabs(at[i] + j - center) / reach) : 0;
                sum += k[j];
            }
            if (sum <= 0) k[0] = sum = 1;
            int16_t* w = &weights[(size_t)i * taps];
            int left = 256, big = 0;
            for (int j = 0; j < real; j++) {
                w[j] = (int16_t)(k[j] / sum * 256 + .5);
                left -= w[j];
                if (w[j] > w[big]) big = j;
            }
            w[big] += left;
        }
    }
};

struct Scaler {
    int channels = 1;       // 1 = brightness, 2 = color pairs
    Axis across, down;
    std::vector<uint8_t> line;

    void setup(int sw, int sh, int dw, int dh, int ch) {
        channels = ch;
        across.setup(sw, dw, 8 / ch);
        down.setup(sh, dh, 1);
        line.resize((size_t)sw * ch + 64);      // the padded taps read a little past the end
    }

    void row(const uint8_t* src, int pitch, int y, uint8_t* out) {
        bool resize = across.src != across.dst;
        blend(src + (size_t)down.at[y] * pitch, pitch, &down.weights[(size_t)y * down.taps], resize ? line.data() : out);
        if (!resize) return;
        if (channels == 1) narrow1(out); else narrow2(out);
    }

private:
    // several source rows into one. 255 * 256 + 128 just fits into 16 bits
    void blend(const uint8_t* src, int pitch, const int16_t* weights, uint8_t* out) const {
        int n = across.src * channels, x = 0;
        for (int j = 0; j < down.taps; j++) if (weights[j] == 256) { memcpy(out, src + (size_t)j * pitch, n); return; }
        const __m128i zero = _mm_setzero_si128(), half = _mm_set1_epi16(128);
        for (; x + 16 <= n; x += 16) {
            __m128i lo = half, hi = half;
            const uint8_t* p = src + x;
            for (int j = 0; j < down.taps; j++, p += pitch) {
                if (!weights[j]) continue;
                __m128i v = _mm_loadu_si128((const __m128i*)p), w = _mm_set1_epi16(weights[j]);
                lo = _mm_add_epi16(lo, _mm_mullo_epi16(_mm_unpacklo_epi8(v, zero), w));
                hi = _mm_add_epi16(hi, _mm_mullo_epi16(_mm_unpackhi_epi8(v, zero), w));
            }
            _mm_storeu_si128((__m128i*)(out + x), _mm_packus_epi16(_mm_srli_epi16(lo, 8), _mm_srli_epi16(hi, 8)));
        }
        for (; x < n; x++) {
            int v = 128;
            for (int j = 0; j < down.taps; j++) if (weights[j]) v += weights[j] * src[x + (size_t)j * pitch];
            out[x] = (uint8_t)(v >> 8);
        }
    }
    void narrow1(uint8_t* out) const {
        const __m128i zero = _mm_setzero_si128();
        const int16_t* w = across.weights.data();
        for (int i = 0; i < across.dst; i++, w += across.taps) {
            const uint8_t* p = &line[across.at[i]];
            __m128i sum = _mm_cvtsi32_si128(128);
            for (int j = 0; j < across.taps; j += 8) {
                __m128i v = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(p + j)), zero);
                sum = _mm_add_epi32(sum, _mm_madd_epi16(v, _mm_loadu_si128((const __m128i*)(w + j))));
            }
            sum = _mm_add_epi32(sum, _mm_shuffle_epi32(sum, _MM_SHUFFLE(1, 0, 3, 2)));
            sum = _mm_add_epi32(sum, _mm_shuffle_epi32(sum, _MM_SHUFFLE(2, 3, 0, 1)));
            out[i] = (uint8_t)(_mm_cvtsi128_si32(sum) >> 8);
        }
    }
    void narrow2(uint8_t* out) const {
        const __m128i zero = _mm_setzero_si128();
        const int16_t* w = across.weights.data();
        for (int i = 0; i < across.dst; i++, w += across.taps) {
            const uint8_t* p = &line[(size_t)across.at[i] * 2];
            __m128i sum = _mm_set_epi32(0, 0, 128, 128);
            for (int j = 0; j < across.taps; j += 4) {
                __m128i v = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(p + j * 2)), zero);      // u v u v ...
                v = _mm_shufflehi_epi16(_mm_shufflelo_epi16(v, _MM_SHUFFLE(3, 1, 2, 0)), _MM_SHUFFLE(3, 1, 2, 0));      // u u v v ...
                __m128i k = _mm_loadl_epi64((const __m128i*)(w + j));
                sum = _mm_add_epi32(sum, _mm_madd_epi16(v, _mm_unpacklo_epi32(k, k)));
            }
            sum = _mm_srli_epi32(_mm_add_epi32(sum, _mm_shuffle_epi32(sum, _MM_SHUFFLE(1, 0, 3, 2))), 8);
            out[i * 2] = (uint8_t)_mm_cvtsi128_si32(sum);
            out[i * 2 + 1] = (uint8_t)_mm_cvtsi128_si32(_mm_srli_si128(sum, 4));
        }
    }
};

// ---------------------------------------------------------------- turn

// w and h are the sizes before turning. Small tiles, because a turned row touches a new cache line for every pixel
template <class T> void turnPixels(const T* src, int w, int h, int turns, T* dst) {
    ptrdiff_t origin = 0, right = 1, down = w;
    if (turns == 1) { origin = h - 1; right = h; down = -1; }
    if (turns == 2) { origin = (ptrdiff_t)w * h - 1; right = -1; down = -w; }
    if (turns == 3) { origin = (ptrdiff_t)(w - 1) * h; right = -h; down = 1; }
    const int tile = 32;
    for (int ty = 0; ty < h; ty += tile) for (int tx = 0; tx < w; tx += tile)
        for (int y = ty; y < std::min(h, ty + tile); y++) {
            const T* s = src + (ptrdiff_t)y * w;
            T* d = dst + origin + y * down + tx * right;
            for (int x = tx; x < std::min(w, tx + tile); x++, d += right) *d = s[x];
        }
}

// ---------------------------------------------------------------- YUV to RGB

struct ToRgb {
    // factors in 1/8192, in the pairs pmaddwd wants: red from (y, v), blue from (y, u), green from (y, 0) and (v, u)
    __m128i yv, yu, justY, vg, offsetY;
    // kr, kb: how much red and blue count for brightness. full: 0-255 instead of 16-235
    ToRgb(double kr, double kb, bool full) {
        double ys = full ? 1 : 255 / 219., cs = full ? 1 : 255 / 224., kg = 1 - kr - kb;
        auto fixed = [](double v) { return (short)lround(v * 8192); };
        auto pair = [](short a, short b) { return _mm_set1_epi32((int)((uint32_t)(uint16_t)b << 16 | (uint16_t)a)); };
        yv = pair(fixed(ys), fixed(2 * (1 - kr) * cs));
        yu = pair(fixed(ys), fixed(2 * (1 - kb) * cs));
        vg = pair(fixed(-2 * (1 - kr) * kr / kg * cs), fixed(-2 * (1 - kb) * kb / kg * cs));
        justY = pair(fixed(ys), 0);
        offsetY = _mm_set1_epi16(full ? 0 : 16);
    }

    void eight(const uint8_t* y, const uint8_t* uv, uint32_t* out) const {
        const __m128i zero = _mm_setzero_si128(), mid = _mm_set1_epi16(128), half = _mm_set1_epi32(4096);
        __m128i l = _mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)y), zero), offsetY);
        __m128i c = _mm_loadu_si128((const __m128i*)uv);
        __m128i u = _mm_sub_epi16(_mm_and_si128(c, _mm_set1_epi16(255)), mid), v = _mm_sub_epi16(_mm_srli_epi16(c, 8), mid);
        auto add = [&](__m128i a, __m128i b, __m128i k) {       // a * k0 + b * k1
            __m128i lo = _mm_madd_epi16(_mm_unpacklo_epi16(a, b), k), hi = _mm_madd_epi16(_mm_unpackhi_epi16(a, b), k);
            return _mm_packs_epi32(_mm_srai_epi32(_mm_add_epi32(lo, half), 13), _mm_srai_epi32(_mm_add_epi32(hi, half), 13));
        };
        __m128i r = add(l, v, yv), b = add(l, u, yu);
        __m128i lo = _mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(l, zero), justY), _mm_madd_epi16(_mm_unpacklo_epi16(v, u), vg));
        __m128i hi = _mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(l, zero), justY), _mm_madd_epi16(_mm_unpackhi_epi16(v, u), vg));
        __m128i g = _mm_packs_epi32(_mm_srai_epi32(_mm_add_epi32(lo, half), 13), _mm_srai_epi32(_mm_add_epi32(hi, half), 13));
        __m128i bg = _mm_unpacklo_epi8(_mm_packus_epi16(b, b), _mm_packus_epi16(g, g)), r0 = _mm_unpacklo_epi8(_mm_packus_epi16(r, r), zero);
        _mm_storeu_si128((__m128i*)out, _mm_unpacklo_epi16(bg, r0));
        _mm_storeu_si128((__m128i*)(out + 4), _mm_unpackhi_epi16(bg, r0));
    }
    void row(const uint8_t* y, const uint8_t* uv, int n, uint32_t* out) const {
        int x = 0;
        for (; x + 8 <= n; x += 8) eight(y + x, uv + x * 2, out + x);
        if (x == n) return;
        uint8_t ly[8] = {}, luv[16] = {};
        uint32_t o[8];
        memcpy(ly, y + x, n - x);
        memcpy(luv, uv + x * 2, (n - x) * 2);
        eight(ly, luv, o);
        memcpy(out + x, o, (n - x) * 4);
    }
};

// ---------------------------------------------------------------- whole frames

struct FrameScaler {
    Scaler luma, chroma;
    std::vector<uint8_t> yRow, uvRow, flat;
    std::vector<uint32_t> flatRgb;

    // w, h: the size after turning
    void toRgb(const Yuv& f, const ToRgb& color, int w, int h, int turns, uint32_t* out) {
        int bw = turns & 1 ? h : w, bh = turns & 1 ? w : h;
        luma.setup(f.w, f.h, bw, bh, 1);
        chroma.setup((f.w + 1) / 2, (f.h + 1) / 2, bw, bh, 2);
        yRow.resize(bw);
        uvRow.resize((size_t)bw * 2);
        if (turns) flatRgb.resize((size_t)bw * bh);
        uint32_t* to = turns ? flatRgb.data() : out;
        for (int y = 0; y < bh; y++) {
            luma.row(f.y, f.pitch, y, yRow.data());
            chroma.row(f.uv, f.pitch, y, uvRow.data());
            color.row(yRow.data(), uvRow.data(), bw, to + (size_t)y * bw);
        }
        if (turns) turnPixels(to, bw, bh, turns, out);
    }
    // for the encoder: resized and upright, still in the source's own colors. w and h are even
    void toNv12(const Yuv& f, int w, int h, int turns, uint8_t* out) {
        int bw = turns & 1 ? h : w, bh = turns & 1 ? w : h;
        luma.setup(f.w, f.h, bw, bh, 1);
        chroma.setup((f.w + 1) / 2, (f.h + 1) / 2, bw / 2, bh / 2, 2);
        size_t pixels = (size_t)w * h;
        if (turns) flat.resize(pixels * 3 / 2);
        uint8_t* to = turns ? flat.data() : out;
        for (int y = 0; y < bh; y++) luma.row(f.y, f.pitch, y, to + (size_t)y * bw);
        for (int y = 0; y < bh / 2; y++) chroma.row(f.uv, f.pitch, y, to + pixels + (size_t)y * bw);
        if (!turns) return;
        turnPixels(to, bw, bh, turns, out);
        turnPixels((const uint16_t*)(to + pixels), bw / 2, bh / 2, turns, (uint16_t*)(out + pixels));
    }
};

// area average, for thumbnails
inline void shrink(const Picture& p, int h, Picture& out) {
    out.frame = p.frame;
    out.h = std::min(h, p.h);
    out.w = std::max(1, (int)((double)p.w * out.h / p.h + .5));
    out.px.resize((size_t)out.w * out.h);
    auto edge = [](int i, int from, int to) { return (int)((int64_t)i * from / to); };
    for (int y = 0; y < out.h; y++) for (int x = 0; x < out.w; x++) {
        int x0 = edge(x, p.w, out.w), x1 = std::max(x0 + 1, edge(x + 1, p.w, out.w));
        int y0 = edge(y, p.h, out.h), y1 = std::max(y0 + 1, edge(y + 1, p.h, out.h));
        uint32_t r = 0, g = 0, b = 0, n = 0;
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++, n++) {
            uint32_t c = p.px[(size_t)j * p.w + i];
            r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255;
        }
        out.px[(size_t)y * out.w + x] = r / n << 16 | g / n << 8 | b / n;
    }
}
