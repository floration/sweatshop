// WebP: lossless (VP8L), lossy (VP8, a single video frame), transparency, and the first picture of an animation.
#pragma once
#include "base.h"
#include "vp8_tables.inc"

// ---------------------------------------------------------------- lossless

struct Vp8l {
    struct Codes {
        uint16_t fast[256];             // symbol << 4 | length. 0xffff = longer than 8 bits
        uint32_t limit[16];
        int first[16], offset[16];
        std::vector<uint16_t> symbols;

        bool build(const uint8_t* lengths, int n) {
            int count[16] = {}, next[16], used = 0, only = 0;
            for (int i = 0; i < n; i++) if (lengths[i]) { count[lengths[i]]++; used++; only = i; }
            if (used < 2) {             // a single symbol takes no bits at all
                for (auto& f : fast) f = (uint16_t)(only << 4);
                return true;
            }
            for (auto& f : fast) f = 0xffff;
            symbols.resize(used);
            int code = 0, k = 0;
            for (int l = 1; l < 16; l++) {
                first[l] = next[l] = code;
                offset[l] = k;
                code += count[l];
                k += count[l];
                if (code > 1 << l) return false;
                limit[l] = (uint32_t)code << (15 - l);
                code <<= 1;
            }
            for (int i = 0; i < n; i++) {
                int l = lengths[i];
                if (!l) continue;
                int c = next[l]++, r = 0;
                symbols[offset[l] + c - first[l]] = (uint16_t)i;
                if (l > 8) continue;
                for (int b = 0; b < l; b++) r |= (c >> b & 1) << (l - 1 - b);
                for (; r < 256; r += 1 << l) fast[r] = (uint16_t)(i << 4 | l);
            }
            return true;
        }
    };
    struct Group { Codes green, red, blue, alpha, dist; };
    struct Transform { int kind, bits, w; std::vector<uint32_t> data; };

    const uint8_t* in, * end;
    uint64_t bits = 0;
    int have = 0, borrowed = 0;

    void refill() {
        if (end - in >= 8) {
            uint64_t v;
            memcpy(&v, in, 8);
            bits |= v << have;
            in += (63 - have) >> 3;
            have |= 56;
            return;
        }
        while (have <= 56) {
            if (in < end) bits |= (uint64_t)*in++ << have; else borrowed++;
            have += 8;
        }
    }
    uint32_t take(int n) { uint32_t v = (uint32_t)(bits & ((1ull << n) - 1)); bits >>= n; have -= n; return v; }
    uint32_t read(int n) { refill(); return take(n); }
    bool dry() const { return borrowed * 8 > have + 64; }
    int symbol(const Codes& c) {
        uint32_t f = c.fast[bits & 255];
        if (f != 0xffff) { bits >>= f & 15; have -= f & 15; return (int)(f >> 4); }
        uint32_t r = 0;
        for (int i = 0; i < 15; i++) r |= (uint32_t)(bits >> i & 1) << (14 - i);
        for (int l = 9; l < 16; l++) if (r < c.limit[l]) {
            bits >>= l;
            have -= l;
            return c.symbols[c.offset[l] + (r >> (15 - l)) - c.first[l]];
        }
        return -1;
    }

    bool readCodes(Codes& c, int alphabet) {
        std::vector<uint8_t> len(std::max(alphabet, 256));
        if (read(1)) {
            int two = (int)take(1), s = (int)take(take(1) ? 8 : 1);
            len[s] = 1;
            if (two) len[take(8)] = 1;
            return c.build(len.data(), (int)len.size());
        }
        static const uint8_t order[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
        uint8_t cl[19] = {};
        int n = 4 + (int)take(4);
        for (int i = 0; i < n; i++) cl[order[i]] = (uint8_t)read(3);
        Codes lengths;
        if (!lengths.build(cl, 19)) return false;
        int left = alphabet;
        if (read(1)) {
            int nbits = 2 + 2 * (int)take(3);
            left = 2 + (int)take(nbits);
            if (left > alphabet) return false;
        }
        int before = 8;
        for (int i = 0; i < alphabet && left > 0; left--) {
            refill();
            int s = symbol(lengths);
            if (s < 0 || dry()) return false;
            if (s < 16) { len[i++] = (uint8_t)s; if (s) before = s; continue; }
            int times = s == 16 ? 3 + (int)take(2) : s == 17 ? 3 + (int)take(3) : 11 + (int)take(7);
            if (i + times > alphabet) return false;
            memset(&len[i], s == 16 ? before : 0, times);
            i += times;
        }
        return c.build(len.data(), alphabet);
    }
    int length(int prefix) {
        if (prefix < 4) return prefix + 1;
        int extra = (prefix - 2) >> 1;
        return ((2 + (prefix & 1)) << extra) + (int)take(extra) + 1;
    }

    // main: the picture itself, which can use different codes in different areas
    bool readImage(int w, int h, uint32_t* out, bool main) {
        int cacheBits = read(1) ? (int)take(4) : 0;
        if (cacheBits > 11) return false;
        std::vector<uint32_t> cache(cacheBits ? (size_t)1 << cacheBits : 0), areas;
        int areaBits = 0, areaW = 0;
        size_t groups = 1;
        if (main && read(1)) {
            areaBits = (int)take(3) + 2;
            areaW = (w + (1 << areaBits) - 1) >> areaBits;
            int areaH = (h + (1 << areaBits) - 1) >> areaBits;
            areas.resize((size_t)areaW * areaH);
            if (!readImage(areaW, areaH, areas.data(), false)) return false;
            for (uint32_t& a : areas) { a = a >> 8 & 0xffff; groups = std::max(groups, (size_t)a + 1); }
        }
        std::vector<std::unique_ptr<Group>> group(groups);
        for (auto& g : group) {
            g.reset(new Group);
            if (!readCodes(g->green, 256 + 24 + (int)cache.size()) || !readCodes(g->red, 256) || !readCodes(g->blue, 256) || !readCodes(g->alpha, 256) || !readCodes(g->dist, 40)) return false;
            if (dry()) return false;
        }
        size_t n = (size_t)w * h, i = 0, cached = 0;
        const Group* g = group[0].get();
        auto remember = [&](size_t upTo) { for (; cached < upTo; cached++) cache[out[cached] * 0x1e35a7bdu >> (32 - cacheBits)] = out[cached]; };
        int x = 0, y = 0, mask = areas.empty() ? -1 : (1 << areaBits) - 1;
        bool pick = !areas.empty();
        while (i < n) {
            if (pick || (x & mask) == 0) {
                if (!areas.empty()) g = group[areas[(size_t)(y >> areaBits) * areaW + (x >> areaBits)]].get();
                pick = false;
            }
            refill();
            if (dry()) break;
            int s = symbol(g->green);
            if (s < 0) return false;
            if (s < 256) {
                int r = symbol(g->red);
                refill();
                int b = symbol(g->blue), a = symbol(g->alpha);
                if ((r | b | a) < 0) return false;
                out[i++] = rgba(r, s, b, a);
                if (++x == w) { x = 0; y++; if (cacheBits) remember(i); }
            } else if (s < 280) {
                size_t len = (size_t)length(s - 256);
                refill();
                int p = symbol(g->dist);
                if (p < 0 || p > 39) return false;
                refill();
                int64_t d = length(p);
                if (d > 120) d -= 120;
                else { d = kNear[d - 1][0] + (int64_t)kNear[d - 1][1] * w; if (d < 1) d = 1; }
                if ((size_t)d > i) return false;
                len = std::min(len, n - i);
                const uint32_t* from = out + i - d;
                for (size_t k = 0; k < len; k++) out[i + k] = from[k];
                i += len;
                x += (int)len;
                while (x >= w) { x -= w; y++; }
                pick = !areas.empty();
                if (cacheBits) remember(i);
            } else {
                size_t at = (size_t)s - 280;
                if (at >= cache.size()) return false;
                remember(i);
                out[i++] = cache[at];
                if (++x == w) { x = 0; y++; }
            }
        }
        if (i < n) {
            if (!main || !i) return false;      // cut off: show what there is
            std::fill(out + i, out + n, 0);
        }
        return true;
    }

    // ---------------------------------------------------------------- transforms

    static uint32_t add(uint32_t a, uint32_t b) { return (((a & 0xff00ff00) + (b & 0xff00ff00)) & 0xff00ff00) | (((a & 0xff00ff) + (b & 0xff00ff)) & 0xff00ff); }
    static uint32_t mean(uint32_t a, uint32_t b) { return (((a ^ b) & 0xfefefefe) >> 1) + (a & b); }
    static __m128i wide(uint32_t a) { return _mm_unpacklo_epi8(_mm_cvtsi32_si128((int)a), _mm_setzero_si128()); }
    static uint32_t narrow(__m128i v) { return (uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(v, v)); }
    static uint32_t distance(uint32_t a, uint32_t b) { return (uint32_t)_mm_cvtsi128_si32(_mm_sad_epu8(_mm_cvtsi32_si128((int)a), _mm_cvtsi32_si128((int)b))); }
    static uint32_t select(uint32_t l, uint32_t t, uint32_t tl) { return distance(t, tl) < distance(l, tl) ? l : t; }
    static uint32_t full(uint32_t l, uint32_t t, uint32_t tl) { return narrow(_mm_sub_epi16(_mm_add_epi16(wide(l), wide(t)), wide(tl))); }
    static uint32_t half(uint32_t a, uint32_t c) {
        __m128i A = wide(a), d = _mm_sub_epi16(A, wide(c));
        d = _mm_srai_epi16(_mm_add_epi16(d, _mm_srli_epi16(d, 15)), 1);     // rounds towards zero
        return narrow(_mm_add_epi16(A, d));
    }
    template <class F> static void predict(uint32_t* p, const uint32_t* up, int x0, int x1, F f) {
        uint32_t l = p[x0 - 1];
        for (int x = x0; x < x1; x++) p[x] = l = add(p[x], f(l, up[x], up[x + 1], up[x - 1]));
    }

    static void undoPrediction(const Transform& t, uint32_t* px, int h) {
        int w = t.w, blocks = (w + (1 << t.bits) - 1) >> t.bits;
        px[0] = add(px[0], 0xff000000);
        for (int x = 1; x < w; x++) px[x] = add(px[x], px[x - 1]);
        for (int y = 1; y < h; y++) {
            uint32_t* p = px + (size_t)y * w;
            const uint32_t* up = p - w, * modes = &t.data[(size_t)(y >> t.bits) * blocks];
            p[0] = add(p[0], up[0]);
            for (int x0 = 1; x0 < w;) {
                int b = x0 >> t.bits, x1 = std::min(w, (b + 1) << t.bits);
                typedef uint32_t u;
                // behind the last pixel of the row above comes the first of this row, just as the format wants it
                switch (modes[b] >> 8 & 15) {
                case 1: predict(p, up, x0, x1, [](u l, u, u, u) { return l; }); break;
                case 2: predict(p, up, x0, x1, [](u, u t, u, u) { return t; }); break;
                case 3: predict(p, up, x0, x1, [](u, u, u tr, u) { return tr; }); break;
                case 4: predict(p, up, x0, x1, [](u, u, u, u tl) { return tl; }); break;
                case 5: predict(p, up, x0, x1, [](u l, u t, u tr, u) { return mean(mean(l, tr), t); }); break;
                case 6: predict(p, up, x0, x1, [](u l, u, u, u tl) { return mean(l, tl); }); break;
                case 7: predict(p, up, x0, x1, [](u l, u t, u, u) { return mean(l, t); }); break;
                case 8: predict(p, up, x0, x1, [](u, u t, u, u tl) { return mean(tl, t); }); break;
                case 9: predict(p, up, x0, x1, [](u, u t, u tr, u) { return mean(t, tr); }); break;
                case 10: predict(p, up, x0, x1, [](u l, u t, u tr, u tl) { return mean(mean(l, tl), mean(t, tr)); }); break;
                case 11: predict(p, up, x0, x1, [](u l, u t, u, u tl) { return select(l, t, tl); }); break;
                case 12: predict(p, up, x0, x1, [](u l, u t, u, u tl) { return full(l, t, tl); }); break;
                case 13: predict(p, up, x0, x1, [](u l, u t, u, u tl) { return half(mean(l, t), tl); }); break;
                default: predict(p, up, x0, x1, [](u, u, u, u) { return 0xff000000u; });
                }
                x0 = x1;
            }
        }
    }
    static void undoColors(const Transform& t, uint32_t* px, int h) {
        int w = t.w, blocks = (w + (1 << t.bits) - 1) >> t.bits;
        parallelRows(0, h, std::max(1, 100000 / w), [&](int a, int b) {
            for (int y = a; y < b; y++) {
                uint32_t* p = px + (size_t)y * w;
                for (int x = 0; x < w; x++) {
                    uint32_t c = t.data[(size_t)(y >> t.bits) * blocks + (x >> t.bits)], v = p[x];
                    int g = (int8_t)(v >> 8), toRed = (int8_t)c, toBlue = (int8_t)(c >> 8), redToBlue = (int8_t)(c >> 16);
                    uint32_t red = ((v >> 16) + (uint32_t)((toRed * g) >> 5)) & 255;
                    uint32_t blue = (v + (uint32_t)((toBlue * g) >> 5) + (uint32_t)((redToBlue * (int8_t)red) >> 5)) & 255;
                    p[x] = (v & 0xff00ff00) | red << 16 | blue;
                }
            }
        });
    }
    static void undoPalette(const Transform& t, uint32_t* px, int h) {
        int w = t.w, packed = (w + (1 << t.bits) - 1) >> t.bits, depth = 8 >> t.bits;
        uint32_t mask = (1u << depth) - 1;
        // from the end to the start, so it can be done in place
        for (int y = h - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) {
            uint32_t v = px[(size_t)y * packed + (x >> t.bits)] >> 8 & 255;
            px[(size_t)y * w + x] = t.data[v >> ((x & ((1 << t.bits) - 1)) * depth) & mask];
        }
    }

    // out: room for w * h
    bool decode(Bytes f, int w, int h, uint32_t* out) {
        in = f.p;
        end = f.p + f.n;
        std::vector<Transform> list;
        int seen = 0, width = w;
        while (read(1)) {
            Transform t;
            t.kind = (int)take(2);
            t.w = width;
            t.bits = 0;
            if (seen >> t.kind & 1) return false;
            seen |= 1 << t.kind;
            if (t.kind < 2) {
                t.bits = (int)take(3) + 2;
                int bw = (width + (1 << t.bits) - 1) >> t.bits, bh = (h + (1 << t.bits) - 1) >> t.bits;
                t.data.resize((size_t)bw * bh);
                if (!readImage(bw, bh, t.data.data(), false)) return false;
            } else if (t.kind == 3) {
                int n = (int)take(8) + 1;
                t.data.resize(256);
                if (!readImage(n, 1, t.data.data(), false)) return false;
                for (int i = 1; i < n; i++) t.data[i] = add(t.data[i], t.data[i - 1]);
                t.bits = n <= 2 ? 3 : n <= 4 ? 2 : n <= 16 ? 1 : 0;
                width = (width + (1 << t.bits) - 1) >> t.bits;
            }
            list.push_back(std::move(t));
        }
        if (!readImage(width, h, out, true)) return false;
        for (size_t i = list.size(); i--;) {
            const Transform& t = list[i];
            if (t.kind == 0) undoPrediction(t, out, h);
            if (t.kind == 1) undoColors(t, out, h);
            if (t.kind == 2) parallelRows(0, h, std::max(1, 200000 / t.w), [&](int a, int b) {
                for (uint32_t* p = out + (size_t)a * t.w, * e = out + (size_t)b * t.w; p < e; p++) {
                    uint32_t g = *p >> 8 & 255;
                    *p = (*p & 0xff00ff00) | (((*p & 0xff00ff) + (g << 16 | g)) & 0xff00ff);
                }
            });
            if (t.kind == 3) undoPalette(t, out, h);
        }
        return true;
    }
};

// ---------------------------------------------------------------- lossy

// how far a byte has to be shifted until its highest bit is set
struct NormTable {
    uint8_t t[256] = {};
    constexpr NormTable() { for (int i = 1; i < 256; i++) { int s = 0; while ((i << s) < 128) s++; t[i] = (uint8_t)s; } }
};
static constexpr NormTable kNorm;

struct Vp8 {
    // the arithmetic decoder everything is read with
    struct Bits {
        const uint8_t* p = nullptr, * e = nullptr;
        uint64_t value = 0;
        uint32_t range = 255;
        int count = -8;
        void open(Bytes b) { p = b.p; e = b.p + b.n; value = 0; range = 255; count = -8; }
        void fill() {
            for (int shift = 48 - count; shift >= 0; shift -= 8) {
                count += 8;
                if (p < e) value |= (uint64_t)*p++ << shift;
            }
        }
        int get(int prob) {
            if (count < 0) fill();
            uint32_t split = 1 + (((range - 1) * prob) >> 8);
            uint64_t big = (uint64_t)split << 56;
            int bit = value >= big;
            if (bit) { range -= split; value -= big; } else range = split;
            int s = kNorm.t[range];
            range <<= s;
            value <<= s;
            count -= s;
            return bit;
        }
        int number(int n) { int v = 0; while (n--) v = v << 1 | get(128); return v; }
        int number(int n, bool withSign) { int v = number(n); return withSign && get(128) ? -v : v; }
        int maybe(int n) { return get(128) ? number(n, true) : 0; }
    };
    struct Block { uint8_t segment, skip, mode, chroma, sub[16]; uint8_t level, inner; };
    struct Quant { int y[2], y2[2], uv[2]; };
    enum { DC, V, H, TM, SUB };                                   // modes of a whole block
    enum { bDC, bTM, bVE, bHE, bLD, bRD, bVR, bVL, bHD, bHU };    // of 4x4 pixels

    int w = 0, h = 0, mw = 0, mh = 0;
    int stride = 0, strideC = 0;
    std::unique_ptr<uint8_t[]> memory;
    uint8_t* Y, * U, * V_;
    uint8_t probs[4][8][3][11];
    Quant quant[4];
    bool simple = false;
    int sharpness = 0;

    bool decode(Bytes f) {
        uint32_t tag = f.le16(0) | f.u8(2) << 16;
        if (tag & 1 || f.u8(3) != 0x9d || f.u8(4) != 1 || f.u8(5) != 0x2a) return false;
        w = f.le16(6) & 0x3fff;
        h = f.le16(8) & 0x3fff;
        if (!w || !h) return false;
        mw = (w + 15) >> 4;
        mh = (h + 15) >> 4;
        size_t first = tag >> 5;
        Bits b;
        b.open(f.part(10, first));

        b.number(2);
        bool segments = b.get(128), segmentMap = false, absolute = false;
        int segQuant[4] = {}, segLevel[4] = {}, segProb[3] = {255, 255, 255};
        if (segments) {
            segmentMap = b.get(128);
            if (b.get(128)) {
                absolute = b.get(128);
                for (int& q : segQuant) q = b.maybe(7);
                for (int& l : segLevel) l = b.maybe(6);
            }
            if (segmentMap) for (int& p : segProb) if (b.get(128)) p = b.number(8);
        }
        simple = b.get(128);
        int level = b.number(6);
        sharpness = b.number(3);
        int refDelta = 0, subDelta = 0;
        bool deltas = b.get(128);
        if (deltas && b.get(128)) {
            for (int i = 0; i < 4; i++) { int d = b.maybe(6); if (!i) refDelta = d; }
            for (int i = 0; i < 4; i++) { int d = b.maybe(6); if (!i) subDelta = d; }
        }
        int streams = 1 << b.number(2);
        int base = b.number(7), dYdc = b.maybe(4), dY2dc = b.maybe(4), dY2ac = b.maybe(4), dUVdc = b.maybe(4), dUVac = b.maybe(4);
        for (int s = 0; s < 4; s++) {
            int q = !segments ? base : absolute ? segQuant[s] : base + segQuant[s];
            auto at = [&](int d) { return std::max(0, std::min(127, q + d)); };
            quant[s] = {{kDcQuant[at(dYdc)], kAcQuant[at(0)]}, {kDcQuant[at(dY2dc)] * 2, std::max(8, kAcQuant[at(dY2ac)] * 155 / 100)}, {std::min(132, (int)kDcQuant[at(dUVdc)]), kAcQuant[at(dUVac)]}};
        }
        b.get(128);
        for (int i = 0; i < 1056; i++) (&probs[0][0][0][0])[i] = b.get(kCoeffUpdate[i]) ? (uint8_t)b.number(8) : kCoeffDefault[i];
        int skipProb = b.get(128) ? b.number(8) : -1;

        size_t at = 10 + first + 3 * (size_t)(streams - 1);
        Bits stream[8];
        for (int i = 0; i < streams; i++) {
            size_t e = 10 + first + 3 * (size_t)i;
            size_t size = i + 1 < streams ? f.le16(e) | f.u8(e + 2) << 16 : f.n;
            stream[i].open(f.part(at, size));
            at += size;
        }

        // a row above and a column to the left hold fixed values that the first blocks are predicted from
        stride = mw * 16 + 32;
        strideC = mw * 8 + 32;
        size_t sizeY = (size_t)stride * (mh * 16 + 1), sizeC = (size_t)strideC * (mh * 8 + 1);
        memory.reset(new (std::nothrow) uint8_t[sizeY + sizeC * 2]);
        if (!memory) return false;
        Y = memory.get() + stride + 16;
        U = memory.get() + sizeY + strideC + 16;
        V_ = U + sizeC;
        memset(Y - stride - 16, 127, stride);
        memset(U - strideC - 16, 127, strideC);
        memset(V_ - strideC - 16, 127, strideC);
        for (int y = 0; y < mh * 16; y++) Y[(ptrdiff_t)y * stride - 1] = 129;
        for (int y = 0; y < mh * 8; y++) U[(ptrdiff_t)y * strideC - 1] = V_[(ptrdiff_t)y * strideC - 1] = 129;

        std::vector<Block> blocks((size_t)mw * mh);
        std::vector<uint8_t> above((size_t)mw * 4, bDC), full((size_t)mw * 9);      // full: which blocks above had something in them
        for (int my = 0; my < mh; my++) {
            uint8_t left[4] = {}, leftFull[9] = {};
            for (int mx = 0; mx < mw; mx++) {
                Block& k = blocks[(size_t)my * mw + mx];
                k.segment = !segmentMap ? 0 : (uint8_t)(b.get(segProb[0]) ? 2 + b.get(segProb[2]) : b.get(segProb[1]));
                k.skip = skipProb >= 0 && b.get(skipProb);
                readModes(b, k, &above[(size_t)mx * 4], left);
                int16_t coef[25 * 16] = {};
                uint8_t shape[24] = {};     // per 4x4 block: 0 nothing, 1 only one value, 2 everything
                uint8_t* up = &full[(size_t)mx * 9];
                bool any = false;
                if (!k.skip) any = readCoefficients(stream[my & (streams - 1)], k, coef, shape, up, leftFull);
                else {
                    memset(up, 0, 8);
                    memset(leftFull, 0, 8);
                    if (k.mode != SUB) up[8] = leftFull[8] = 0;
                }
                int lv = 0;
                if (level) {
                    lv = !segments ? level : absolute ? segLevel[k.segment] : level + segLevel[k.segment];
                    if (deltas) lv += refDelta + (k.mode == SUB ? subDelta : 0);
                    lv = std::max(0, std::min(63, lv));
                }
                k.level = (uint8_t)lv;
                k.inner = any || k.mode == SUB;
                rebuild(k, mx, my, coef, shape);
            }
        }
        if (level) smooth(blocks);
        return true;
    }

    static void readModes(Bits& b, Block& k, uint8_t* above, uint8_t* left) {
        if (b.get(145)) {
            k.mode = (uint8_t)(b.get(156) ? (b.get(128) ? TM : H) : (b.get(163) ? V : DC));
            static const uint8_t same[4] = {bDC, bVE, bHE, bTM};
            memset(above, same[k.mode], 4);
            memset(left, same[k.mode], 4);
        } else {
            k.mode = SUB;
            for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
                const uint8_t* p = kSubModeProbs + (above[x] * 10 + left[y]) * 9;
                int m = !b.get(p[0]) ? bDC : !b.get(p[1]) ? bTM : !b.get(p[2]) ? bVE
                    : !b.get(p[3]) ? (!b.get(p[4]) ? bHE : !b.get(p[5]) ? bRD : bVR)
                    : !b.get(p[6]) ? bLD : !b.get(p[7]) ? bVL : !b.get(p[8]) ? bHD : bHU;
                k.sub[y * 4 + x] = above[x] = left[y] = (uint8_t)m;
            }
        }
        k.chroma = (uint8_t)(!b.get(142) ? DC : !b.get(114) ? V : b.get(183) ? TM : H);
    }

    // Returns the position after the last value
    static int readBlock(Bits& b, const uint8_t (*prob)[3][11], int context, const int* q, int n, int16_t* out) {
        static const uint8_t band[17] = {0, 1, 2, 3, 6, 4, 5, 6, 6, 6, 6, 6, 6, 6, 6, 7, 0};
        static const uint8_t zigzag[16] = {0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15};
        const uint8_t* p = prob[band[n]][context];
        for (; n < 16; n++) {
            if (!b.get(p[0])) return n;
            while (!b.get(p[1])) {
                if (++n == 16) return 16;
                p = prob[band[n]][0];
            }
            int v;
            if (!b.get(p[2])) v = 1;
            else if (!b.get(p[3])) v = !b.get(p[4]) ? 2 : 3 + b.get(p[5]);
            else if (!b.get(p[6])) {
                if (!b.get(p[7])) v = 5 + b.get(159);
                else { v = 7 + 2 * b.get(165); v += b.get(145); }
            } else {
                static const uint8_t extra[4][12] = {{173, 148, 140, 0}, {176, 155, 140, 135, 0}, {180, 157, 141, 134, 130, 0}, {254, 254, 243, 230, 196, 177, 153, 140, 133, 130, 129, 0}};
                int c = b.get(p[8]);
                c = c * 2 + b.get(p[9 + c]);
                v = 0;
                for (const uint8_t* e = extra[c]; *e; e++) v = v * 2 + b.get(*e);
                v += 3 + (8 << c);
            }
            p = prob[band[n + 1]][v == 1 ? 1 : 2];
            out[zigzag[n]] = (int16_t)((b.get(128) ? -v : v) * q[n > 0]);
        }
        return 16;
    }

    // up and left: 4 of Y, 2 of U, 2 of V, 1 of Y2
    bool readCoefficients(Bits& b, const Block& k, int16_t* coef, uint8_t* shape, uint8_t* up, uint8_t* left) {
        const Quant& q = quant[k.segment];
        int type = 3, from = 0;
        bool any = false;
        if (k.mode != SUB) {
            int16_t* dc = coef + 384;
            int n = readBlock(b, probs[1], up[8] + left[8], q.y2, 0, dc);
            up[8] = left[8] = n > 0;
            if (n > 0) {
                int t[16];
                for (int i = 0; i < 4; i++) {
                    int a1 = dc[i] + dc[12 + i], b1 = dc[4 + i] + dc[8 + i], c1 = dc[4 + i] - dc[8 + i], d1 = dc[i] - dc[12 + i];
                    t[i] = a1 + b1; t[4 + i] = c1 + d1; t[8 + i] = a1 - b1; t[12 + i] = d1 - c1;
                }
                for (int i = 0; i < 4; i++) {
                    const int* p = t + i * 4;
                    int a1 = p[0] + p[3], b1 = p[1] + p[2], c1 = p[1] - p[2], d1 = p[0] - p[3];
                    int16_t* o = coef + i * 64;
                    o[0] = (int16_t)((a1 + b1 + 3) >> 3); o[16] = (int16_t)((c1 + d1 + 3) >> 3);
                    o[32] = (int16_t)((a1 - b1 + 3) >> 3); o[48] = (int16_t)((d1 - c1 + 3) >> 3);
                }
            }
            type = 0;
            from = 1;
        }
        auto one = [&](int i, int t, uint8_t& u, uint8_t& l, const int* dq, int start) {
            int16_t* c = coef + i * 16;
            int n = readBlock(b, probs[t], u + l, dq, start, c);
            u = l = n > start;
            shape[i] = n > 1 ? 2 : c[0] ? 1 : 0;
            any |= shape[i] != 0;
        };
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) one(y * 4 + x, type, up[x], left[y], q.y, from);
        for (int c = 0; c < 2; c++) for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) one(16 + c * 4 + y * 2 + x, 2, up[4 + c * 2 + x], left[4 + c * 2 + y], q.uv, 0);
        return any;
    }

    // ---------------------------------------------------------------- prediction

    static void addResidue(const int16_t* c, int shape, uint8_t* p, int stride) {
        if (!shape) return;
        if (shape == 1) {
            int d = (c[0] + 4) >> 3;
            for (int y = 0; y < 4; y++, p += stride) for (int x = 0; x < 4; x++) p[x] = clamp255(p[x] + d);
            return;
        }
        auto large = [](int v) { return v + (v * 20091 >> 16); };
        auto small = [](int v) { return v * 35468 >> 16; };
        int t[16];
        for (int i = 0; i < 4; i++) {
            int a = c[i] + c[8 + i], b = c[i] - c[8 + i], e = small(c[4 + i]) - large(c[12 + i]), d = large(c[4 + i]) + small(c[12 + i]);
            t[i] = a + d; t[12 + i] = a - d; t[4 + i] = b + e; t[8 + i] = b - e;
        }
        for (int i = 0; i < 4; i++, p += stride) {
            const int* r = t + i * 4;
            int a = r[0] + r[2] + 4, b = r[0] - r[2] + 4, e = small(r[1]) - large(r[3]), d = large(r[1]) + small(r[3]);
            p[0] = clamp255(p[0] + ((a + d) >> 3));
            p[3] = clamp255(p[3] + ((a - d) >> 3));
            p[1] = clamp255(p[1] + ((b + e) >> 3));
            p[2] = clamp255(p[2] + ((b - e) >> 3));
        }
    }
    static void predictSquare(uint8_t* p, int stride, int n, int mode, bool hasLeft, bool hasTop) {
        const uint8_t* up = p - stride;
        if (mode == V) { for (int y = 0; y < n; y++) memcpy(p + y * stride, up, n); return; }
        if (mode == H) { for (int y = 0; y < n; y++) memset(p + y * stride, p[y * stride - 1], n); return; }
        if (mode == TM) {
            for (int y = 0; y < n; y++) {
                uint8_t* r = p + y * stride;
                int d = r[-1] - up[-1];
                for (int x = 0; x < n; x++) r[x] = clamp255(up[x] + d);
            }
            return;
        }
        int sum = 0, count = 0;
        if (hasTop) { for (int x = 0; x < n; x++) sum += up[x]; count += n; }
        if (hasLeft) { for (int y = 0; y < n; y++) sum += p[y * stride - 1]; count += n; }
        int v = count ? (sum + count / 2) / count : 128;
        for (int y = 0; y < n; y++) memset(p + y * stride, v, n);
    }
    static void predictSub(uint8_t* p, int stride, int mode, const uint8_t* right) {
        // e[0..3]: the left column from the bottom up, e[4]: the corner, e[5..12]: above and above right
        uint8_t e[13];
        for (int i = 0; i < 4; i++) e[i] = p[(3 - i) * stride - 1];
        memcpy(e + 4, p - stride - 1, 5);
        memcpy(e + 9, right, 4);
        const uint8_t* a = e + 5;
        auto L = [&](int i) { return e[3 - i]; };
        auto avg3 = [](int x, int y, int z) { return (uint8_t)((x + y + y + z + 2) >> 2); };
        auto m3 = [&](const uint8_t* q) { return avg3(q[-1], q[0], q[1]); };
        auto m2 = [](const uint8_t* q) { return (uint8_t)((q[0] + q[1] + 1) >> 1); };
        auto B = [&](int y, int x) -> uint8_t& { return p[y * stride + x]; };
        switch (mode) {
        case bDC: { int v = 4; for (int i = 0; i < 4; i++) v += a[i] + e[i]; for (int y = 0; y < 4; y++) memset(p + y * stride, v >> 3, 4); break; }
        case bTM: for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) B(y, x) = clamp255(L(y) + a[x] - e[4]); break;
        case bVE: for (int x = 0; x < 4; x++) { uint8_t v = m3(a + x); for (int y = 0; y < 4; y++) B(y, x) = v; } break;
        case bHE: {
            uint8_t v[4] = {avg3(e[4], L(0), L(1)), avg3(L(0), L(1), L(2)), avg3(L(1), L(2), L(3)), avg3(L(2), L(3), L(3))};
            for (int y = 0; y < 4; y++) memset(p + y * stride, v[y], 4);
            break;
        }
        case bLD: for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) B(y, x) = x + y == 6 ? avg3(a[6], a[7], a[7]) : m3(a + 1 + x + y); break;
        case bRD: for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) B(y, x) = m3(e + 4 - y + x); break;
        case bVR:
            B(3, 0) = m3(e + 2); B(2, 0) = m3(e + 3);
            B(3, 1) = B(1, 0) = m3(e + 4); B(2, 1) = B(0, 0) = m2(e + 4);
            B(3, 2) = B(1, 1) = m3(e + 5); B(2, 2) = B(0, 1) = m2(e + 5);
            B(3, 3) = B(1, 2) = m3(e + 6); B(2, 3) = B(0, 2) = m2(e + 6);
            B(1, 3) = m3(e + 7); B(0, 3) = m2(e + 7);
            break;
        case bVL:
            B(0, 0) = m2(a); B(1, 0) = m3(a + 1);
            B(2, 0) = B(0, 1) = m2(a + 1); B(1, 1) = B(3, 0) = m3(a + 2);
            B(2, 1) = B(0, 2) = m2(a + 2); B(3, 1) = B(1, 2) = m3(a + 3);
            B(2, 2) = B(0, 3) = m2(a + 3); B(3, 2) = B(1, 3) = m3(a + 4);
            B(2, 3) = m3(a + 5); B(3, 3) = m3(a + 6);
            break;
        case bHD:
            B(3, 0) = m2(e); B(3, 1) = m3(e + 1);
            B(2, 0) = B(3, 2) = m2(e + 1); B(2, 1) = B(3, 3) = m3(e + 2);
            B(2, 2) = B(1, 0) = m2(e + 2); B(2, 3) = B(1, 1) = m3(e + 3);
            B(1, 2) = B(0, 0) = m2(e + 3); B(1, 3) = B(0, 1) = m3(e + 4);
            B(0, 2) = m3(e + 5); B(0, 3) = m3(e + 6);
            break;
        case bHU: {
            int l0 = L(0), l1 = L(1), l2 = L(2), l3 = L(3);
            B(0, 0) = (uint8_t)((l0 + l1 + 1) >> 1); B(0, 1) = avg3(l0, l1, l2);
            B(0, 2) = B(1, 0) = (uint8_t)((l1 + l2 + 1) >> 1); B(0, 3) = B(1, 1) = avg3(l1, l2, l3);
            B(1, 2) = B(2, 0) = (uint8_t)((l2 + l3 + 1) >> 1); B(1, 3) = B(2, 1) = avg3(l2, l3, l3);
            B(2, 2) = B(2, 3) = B(3, 0) = B(3, 1) = B(3, 2) = B(3, 3) = (uint8_t)l3;
            break;
        }
        }
    }
    void rebuild(const Block& k, int mx, int my, const int16_t* coef, const uint8_t* shape) {
        uint8_t* y = Y + (size_t)my * 16 * stride + mx * 16;
        if (k.mode == SUB) {
            // the right column looks at what is above the next block, which every row of it shares
            uint8_t corner[4];
            if (my && mx == mw - 1) memset(corner, y[15 - stride], 4); else memcpy(corner, y - stride + 16, 4);
            for (int i = 0; i < 16; i++) {
                uint8_t* p = y + (i >> 2) * 4 * stride + (i & 3) * 4;
                uint8_t right[4];
                if ((i & 3) == 3) memcpy(right, corner, 4); else memcpy(right, p - stride + 4, 4);
                predictSub(p, stride, k.sub[i], right);
                addResidue(coef + i * 16, shape[i], p, stride);
            }
        } else {
            predictSquare(y, stride, 16, k.mode, mx > 0, my > 0);
            for (int i = 0; i < 16; i++) addResidue(coef + i * 16, shape[i], y + (i >> 2) * 4 * stride + (i & 3) * 4, stride);
        }
        for (int c = 0; c < 2; c++) {
            uint8_t* p = (c ? V_ : U) + (size_t)my * 8 * strideC + mx * 8;
            predictSquare(p, strideC, 8, k.chroma, mx > 0, my > 0);
            for (int i = 0; i < 4; i++) addResidue(coef + (16 + c * 4 + i) * 16, shape[16 + c * 4 + i], p + (i >> 1) * 4 * strideC + (i & 1) * 4, strideC);
        }
    }

    // ---------------------------------------------------------------- the filter that hides the block edges

    static int s8(int v) { return v < -128 ? -128 : v > 127 ? 127 : v; }
    // p[0] is the first pixel after the edge, d the way across it. Returns the correction
    static int adjust(uint8_t* p, ptrdiff_t d, bool outer) {
        int p1 = p[-2 * d] - 128, p0 = p[-d] - 128, q0 = p[0] - 128, q1 = p[d] - 128;
        int a = s8((outer ? s8(p1 - q1) : 0) + 3 * (q0 - p0)), b = s8(a + 3) >> 3;
        a = s8(a + 4) >> 3;
        p[0] = (uint8_t)(s8(q0 - a) + 128);
        p[-d] = (uint8_t)(s8(p0 + b) + 128);
        return a;
    }
    static void edgeSimple(uint8_t* p, ptrdiff_t across, ptrdiff_t along, int limit) {
        for (int i = 0; i < 16; i++, p += along)
            if (4 * abs(p[-across] - p[0]) + abs(p[-2 * across] - p[across]) <= 2 * limit + 1) adjust(p, across, true);
    }
    static void edge(uint8_t* p, ptrdiff_t d, ptrdiff_t along, int n, int limit, int inside, int sharp, bool outerEdge) {
        for (int i = 0; i < n; i++, p += along) {
            int p3 = p[-4 * d], p2 = p[-3 * d], p1 = p[-2 * d], p0 = p[-d], q0 = p[0], q1 = p[d], q2 = p[2 * d], q3 = p[3 * d];
            if (4 * abs(p0 - q0) + abs(p1 - q1) > 2 * limit + 1) continue;
            if (abs(p3 - p2) > inside || abs(p2 - p1) > inside || abs(p1 - p0) > inside || abs(q3 - q2) > inside || abs(q2 - q1) > inside || abs(q1 - q0) > inside) continue;
            bool rough = abs(p1 - p0) > sharp || abs(q1 - q0) > sharp;
            if (rough) { adjust(p, d, true); continue; }
            if (!outerEdge) {
                int a = (adjust(p, d, false) + 1) >> 1;
                p[d] = (uint8_t)(s8(q1 - 128 - a) + 128);
                p[-2 * d] = (uint8_t)(s8(p1 - 128 + a) + 128);
                continue;
            }
            int w = s8(s8(p1 - q1) + 3 * (q0 - p0));
            int a = (27 * w + 63) >> 7, b = (18 * w + 63) >> 7, c = (9 * w + 63) >> 7;
            p[0] = clamp255(q0 - a); p[-d] = clamp255(p0 + a);
            p[d] = clamp255(q1 - b); p[-2 * d] = clamp255(p1 + b);
            p[2 * d] = clamp255(q2 - c); p[-3 * d] = clamp255(p2 + c);
        }
    }
    void smoothBlock(const Block& k, int mx, int my) {
        int level = k.level;
        if (!level) return;
        int inside = level;
        if (sharpness) inside = std::min(inside >> (sharpness > 4 ? 2 : 1), 9 - sharpness);
        inside = std::max(1, inside);
        int sharp = level >= 40 ? 2 : level >= 15 ? 1 : 0, inner = level * 2 + inside, outer = inner + 4;
        uint8_t* y = Y + (size_t)my * 16 * stride + mx * 16;
        if (simple) {
            if (mx) edgeSimple(y, 1, stride, outer);
            if (k.inner) for (int i = 4; i < 16; i += 4) edgeSimple(y + i, 1, stride, inner);
            if (my) edgeSimple(y, stride, 1, outer);
            if (k.inner) for (int i = 4; i < 16; i += 4) edgeSimple(y + (size_t)i * stride, stride, 1, inner);
            return;
        }
        uint8_t* c[2] = {U + (size_t)my * 8 * strideC + mx * 8, V_ + (size_t)my * 8 * strideC + mx * 8};
        if (mx) {
            edge(y, 1, stride, 16, outer, inside, sharp, true);
            for (uint8_t* p : c) edge(p, 1, strideC, 8, outer, inside, sharp, true);
        }
        if (k.inner) {
            for (int i = 4; i < 16; i += 4) edge(y + i, 1, stride, 16, inner, inside, sharp, false);
            for (uint8_t* p : c) edge(p + 4, 1, strideC, 8, inner, inside, sharp, false);
        }
        if (my) {
            edge(y, stride, 1, 16, outer, inside, sharp, true);
            for (uint8_t* p : c) edge(p, strideC, 1, 8, outer, inside, sharp, true);
        }
        if (k.inner) {
            for (int i = 4; i < 16; i += 4) edge(y + (size_t)i * stride, stride, 1, 16, inner, inside, sharp, false);
            for (uint8_t* p : c) edge(p + (size_t)4 * strideC, strideC, 1, 8, inner, inside, sharp, false);
        }
    }
    // Every block needs its left, upper and upper right neighbors done, so each row stays two blocks behind the one above
    void smooth(const std::vector<Block>& blocks) {
        std::vector<std::atomic<int>> done(mh);
        for (auto& d : done) d = 0;
        parallelRows(0, mh, 1, [&](int a, int b) {
            for (int y = a; y < b; y++) for (int x = 0; x < mw; x++) {
                if (y && (x & 7) == 0) {
                    int want = std::min(mw, x + 9);
                    while (done[y - 1].load(std::memory_order_acquire) < want) std::this_thread::yield();
                }
                smoothBlock(blocks[(size_t)y * mw + x], x, y);
                done[y].store(x + 1, std::memory_order_release);
            }
        });
    }

    // ---------------------------------------------------------------- colors

    static uint32_t color(int y, int u, int v) {
        auto clip = [](int c) -> uint32_t { return c < 0 ? 0 : c > 16383 ? 255 : (uint32_t)c >> 6; };
        y = y * 19077 >> 8;
        return 0xff000000 | clip(y + (v * 26149 >> 8) - 14234) << 16 | clip(y - (u * 6419 >> 8) - (v * 13320 >> 8) + 8708) << 8 | clip(y + (u * 33050 >> 8) - 17685);
    }
    // One row, with the colors blended from the closer (3 parts) and the farther (1 part) color row
    void colorRow(int y, uint32_t* d) const {
        int near = y >> 1, far = std::max(0, std::min((h + 1) / 2 - 1, y & 1 ? near + 1 : near - 1));
        const uint8_t* l = Y + (size_t)y * stride, * u = U + (size_t)near * strideC, * v = V_ + (size_t)near * strideC;
        const uint8_t* u2 = U + (size_t)far * strideC, * v2 = V_ + (size_t)far * strideC;
        d[0] = color(l[0], (3 * u[0] + u2[0] + 2) >> 2, (3 * v[0] + v2[0] + 2) >> 2);
        int last = (w - 1) >> 1;
        // the odd way of rounding is that of the reference decoder
        auto mix = [](const uint8_t* n, const uint8_t* f, int x, int& a, int& b) {
            int avg = n[x - 1] + n[x] + f[x - 1] + f[x] + 8;
            int d1 = (avg + 2 * (n[x] + f[x - 1])) >> 3, d2 = (avg + 2 * (n[x - 1] + f[x])) >> 3;
            a = (d1 + n[x - 1]) >> 1;
            b = (d2 + n[x]) >> 1;
        };
        for (int x = 1; x <= last; x++) {
            int ua, ub, va, vb;
            mix(u, u2, x, ua, ub);
            mix(v, v2, x, va, vb);
            d[x * 2 - 1] = color(l[x * 2 - 1], ua, va);
            d[x * 2] = color(l[x * 2], ub, vb);
        }
        if (!(w & 1)) d[w - 1] = color(l[w - 1], (3 * u[last] + u2[last] + 2) >> 2, (3 * v[last] + v2[last] + 2) >> 2);
    }
};

// ---------------------------------------------------------------- the file

// Alpha of a lossy picture is a stream of its own
inline void addWebpAlpha(Bytes a, Image& im) {
    int how = a.u8(0) & 3, filter = a.u8(0) >> 2 & 3, w = im.w, h = im.h;
    size_t n = (size_t)w * h;
    std::vector<uint8_t> alpha(n, 255);
    if (how == 0) memcpy(alpha.data(), a.from(1).p, std::min(n, a.from(1).n));
    else {
        std::unique_ptr<uint32_t[]> argb(new (std::nothrow) uint32_t[n]);
        if (!argb || how != 1 || !Vp8l().decode(a.from(1), w, h, argb.get())) return;
        for (size_t i = 0; i < n; i++) alpha[i] = (uint8_t)(argb[i] >> 8);
    }
    if (filter) for (int y = 0; y < h; y++) {
        uint8_t* p = alpha.data() + (size_t)y * w, * up = p - w;
        for (int x = 0; x < w; x++) {
            int guess;
            if (!y) guess = x ? p[x - 1] : 0;
            else if (!x) guess = up[0];
            else guess = filter == 1 ? p[x - 1] : filter == 2 ? up[x] : clamp255(p[x - 1] + up[x] - up[x - 1]);
            p[x] = (uint8_t)(p[x] + guess);
        }
    }
    for (size_t i = 0; i < n; i++) im.px[i] = (im.px[i] & 0xffffff) | (uint32_t)alpha[i] << 24;
}

inline ImagePtr decodeWebpFrame(Bytes kind, Bytes data, Bytes alpha) {
    if (kind.is(0, "VP8L")) {
        if (data.u8(0) != 0x2f) return nullptr;
        uint32_t v = data.le32(1);
        int w = (int)(v & 0x3fff) + 1, h = (int)(v >> 14 & 0x3fff) + 1;
        if (v >> 29) return nullptr;
        ImagePtr im = newImage(w, h);
        if (!im || !Vp8l().decode(data.from(5), w, h, im->px.get())) return nullptr;
        return im;
    }
    std::unique_ptr<Vp8> d(new Vp8);
    if (!d->decode(data)) return nullptr;
    ImagePtr im = newImage(d->w, d->h);
    if (!im) return nullptr;
    parallelRows(0, im->h, 16, [&](int a, int b) { for (int y = a; y < b; y++) d->colorRow(y, im->row(y)); });
    if (alpha.n) addWebpAlpha(alpha, *im);
    return im;
}

inline ImagePtr decodeWebp(Bytes f) {
    ImagePtr im;
    Bytes alpha;
    int orientation = 1;
    int canvasW = 0, canvasH = 0;
    for (size_t at = 12; at + 8 <= f.n;) {
        size_t len = f.le32(at + 4);
        Bytes d = f.part(at + 8, len);
        if (f.is(at, "VP8X")) { canvasW = (int)(d.le16(4) | d.u8(6) << 16) + 1; canvasH = (int)(d.le16(7) | d.u8(9) << 16) + 1; }
        else if (f.is(at, "ALPH")) alpha = d;
        else if ((f.is(at, "VP8 ") || f.is(at, "VP8L")) && !im) im = decodeWebpFrame(f.from(at), d, alpha);
        else if (f.is(at, "ANMF") && !im) {
            int x0 = (int)(d.le16(0) | d.u8(2) << 16) * 2, y0 = (int)(d.le16(3) | d.u8(5) << 16) * 2;
            Bytes own;
            for (size_t k = 16; k + 8 <= d.n && !im; k += 8 + d.le32(k + 4) + (d.le32(k + 4) & 1)) {
                Bytes e = d.part(k + 8, d.le32(k + 4));
                if (d.is(k, "ALPH")) own = e;
                if (d.is(k, "VP8 ") || d.is(k, "VP8L")) im = decodeWebpFrame(d.from(k), e, own);
            }
            if (im && (im->w != canvasW || im->h != canvasH)) {
                ImagePtr canvas = newImage(canvasW, canvasH);
                if (!canvas) return nullptr;
                std::fill(canvas->px.get(), canvas->px.get() + canvas->pixels(), 0);
                for (int y = 0; y < im->h && y0 + y < canvasH; y++) for (int x = 0; x < im->w && x0 + x < canvasW; x++) canvas->row(y0 + y)[x0 + x] = im->row(y)[x];
                im = canvas;
            }
        }
        else if (f.is(at, "EXIF")) orientation = exifOrientation(d.is(0, "Exif") ? d.from(6) : d);
        at += 8 + len + (len & 1);
    }
    if (!im) return nullptr;
    finishAlpha(*im);
    orient(*im, orientation);
    return im;
}
