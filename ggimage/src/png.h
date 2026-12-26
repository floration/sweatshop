// PNG, and the inflate that PNG and TIFF are packed with.
#pragma once
#include "base.h"

// ---------------------------------------------------------------- inflate

struct Inflate {
    struct Codes {
        uint16_t fast[1024];        // symbol << 4 | length, for codes of up to 10 bits
        uint16_t symbols[288];
        int first[17], offset[17];  // for the longer ones: smallest code and its place in symbols
        uint32_t limit[17];

        bool build(const uint8_t* lengths, int n) {
            int count[17] = {}, next[17];
            for (int i = 0; i < n; i++) count[lengths[i]]++;
            count[0] = 0;
            memset(fast, 0, sizeof fast);
            int code = 0, k = 0;
            for (int l = 1; l < 16; l++) {
                first[l] = next[l] = code;
                offset[l] = k;
                code += count[l];
                if (code > 1 << l) return false;
                limit[l] = (uint32_t)code << (16 - l);
                code <<= 1;
                k += count[l];
            }
            limit[16] = 0x10000;
            for (int i = 0; i < n; i++) {
                int l = lengths[i];
                if (!l) continue;
                int c = next[l]++;
                symbols[offset[l] + c - first[l]] = (uint16_t)i;
                if (l > 10) continue;
                int r = 0;
                for (int b = 0; b < l; b++) r |= (c >> b & 1) << (l - 1 - b);
                for (; r < 1024; r += 1 << l) fast[r] = (uint16_t)(i << 4 | l);
            }
            return true;
        }
    };

    const uint8_t* in, * inEnd;
    uint64_t bits = 0;
    int have = 0, borrowed = 0;     // borrowed: zeros taken from behind the end

    void refill() {
        if (inEnd - in >= 8) {
            uint64_t v;
            memcpy(&v, in, 8);
            bits |= v << have;
            in += (63 - have) >> 3;
            have |= 56;
            return;
        }
        while (have <= 56) {
            if (in < inEnd) bits |= (uint64_t)*in++ << have; else borrowed++;
            have += 8;
        }
    }
    uint32_t take(int n) { uint32_t v = (uint32_t)(bits & ((1ull << n) - 1)); bits >>= n; have -= n; return v; }
    // needs 15 bits. -1 = no such code
    int symbol(const Codes& c) {
        uint32_t f = c.fast[bits & 1023];
        if (f) { bits >>= f & 15; have -= f & 15; return (int)(f >> 4); }
        uint32_t r = 0;
        for (int i = 0; i < 16; i++) r |= (uint32_t)(bits >> i & 1) << (15 - i);
        for (int l = 1; l < 16; l++) if (r < c.limit[l]) {
            int at = (int)(r >> (16 - l)) - c.first[l];
            if (at < 0) return -1;
            bits >>= l;
            have -= l;
            return c.symbols[c.offset[l] + at];
        }
        return -1;
    }

    // Returns how many bytes came out. Fewer than expected when the file is damaged or cut off
    static size_t run(Bytes src, uint8_t* out, size_t cap, bool zlib) {
        size_t skip = zlib ? 2 : 0;
        Inflate s;
        s.in = src.from(skip).p;
        s.inEnd = src.p + src.n;
        std::unique_ptr<Codes[]> tables(new Codes[2]);
        uint8_t* o = out, * end = out + cap;
        for (bool last = false; !last && o < end;) {
            s.refill();
            if (s.borrowed > 8) break;
            last = s.take(1);
            int kind = (int)s.take(2);
            if (kind == 0) {
                s.take(s.have & 7);
                s.refill();
                uint32_t len = s.take(16), check = s.take(16);
                if ((len ^ check) != 0xffff) break;
                while (len && s.have >= 8 && o < end) { *o++ = (uint8_t)s.take(8); len--; }
                if (!len) continue;
                s.bits = 0;     // it can hold bits above `have` that were not counted
                s.have = 0;
                size_t k = std::min({(size_t)len, (size_t)(s.inEnd - s.in), (size_t)(end - o)});
                memcpy(o, s.in, k);
                o += k;
                s.in += k;
                if (k < len) break;
                continue;
            }
            if (kind == 3 || !s.readTables(tables.get(), kind == 1)) break;
            if (!s.block(tables[0], tables[1], out, o, end)) break;
        }
        return o - out;
    }

private:
    bool readTables(Codes* t, bool fixed) {
        uint8_t len[320] = {};
        if (fixed) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            t[0].build(len, 288);
            memset(len, 5, 32);
            return t[1].build(len, 30);
        }
        static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        refill();
        int nl = (int)take(5) + 257, nd = (int)take(5) + 1, nc = (int)take(4) + 4;
        if (nl > 286) return false;
        uint8_t cl[19] = {};
        for (int i = 0; i < nc; i++) { refill(); cl[order[i]] = (uint8_t)take(3); }
        if (!t[0].build(cl, 19)) return false;
        for (int i = 0; i < nl + nd;) {
            refill();
            int s = symbol(t[0]);
            if (s < 0 || borrowed > 8) return false;
            if (s < 16) { len[i++] = (uint8_t)s; continue; }
            int n = s == 16 ? 3 + (int)take(2) : s == 17 ? 3 + (int)take(3) : 11 + (int)take(7);
            if (i + n > nl + nd || (s == 16 && !i)) return false;
            memset(len + i, s == 16 ? len[i - 1] : 0, n);
            i += n;
        }
        uint8_t dist[32] = {};
        memcpy(dist, len + nl, nd);
        return t[0].build(len, nl) && t[1].build(dist, nd);
    }

    bool block(const Codes& lit, const Codes& dist, uint8_t* begin, uint8_t*& out, uint8_t* end) {
        static const uint16_t lenBase[31] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0};
        static const uint8_t lenExtra[31] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 0, 0};
        static const uint16_t distBase[32] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577, 0, 0};
        static const uint8_t distExtra[32] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 0, 0};
        uint8_t* o = out;
        bool good = false;
        for (;;) {
            refill();
            if (borrowed > 8) break;
            int s = symbol(lit);
            // up to three literals fit into one refill
            for (int i = 0; i < 2 && s >= 0 && s < 256 && o < end; i++) { *o++ = (uint8_t)s; s = symbol(lit); }
            if (s < 0) break;
            if (s < 256) { if (o >= end) break; *o++ = (uint8_t)s; continue; }
            if (s == 256) { good = true; break; }
            s -= 257;
            if (s > 28) break;
            refill();
            size_t len = lenBase[s] + take(lenExtra[s]);
            int d = symbol(dist);
            if (d < 0 || d > 29) break;
            size_t back = distBase[d] + take(distExtra[d]);
            if (back > (size_t)(o - begin)) break;
            const uint8_t* from = o - back;
            if (back >= 8 && (size_t)(end - o) >= len + 8) {
                uint8_t* stop = o + len;
                do { memcpy(o, from, 8); o += 8; from += 8; } while (o < stop);
                o = stop;
            } else {
                len = std::min(len, (size_t)(end - o));
                if (back == 1) memset(o, *from, len); else for (size_t i = 0; i < len; i++) o[i] = from[i];
                o += len;
                if (o >= end) break;
            }
        }
        out = o;
        return good;
    }
};

// ---------------------------------------------------------------- PNG

inline __m128i loadPixel(const uint8_t* p, int bpp) {
    uint32_t v = 0;
    memcpy(&v, p, bpp);
    return _mm_cvtsi32_si128((int)v);
}
inline void storePixel(uint8_t* p, __m128i v, int bpp) {
    uint32_t x = (uint32_t)_mm_cvtsi128_si32(v);
    memcpy(p, &x, bpp);
}

// bpp is a constant in the calls for 3 and 4 bytes, that makes the copies single instructions
template <int BPP> void unfilterPixels(int kind, uint8_t* d, const uint8_t* s, const uint8_t* up, size_t n) {
    const __m128i zero = _mm_setzero_si128();
    __m128i a = zero, c = zero;
    if (kind == 1) {
        for (size_t i = 0; i < n; i += BPP) { a = _mm_add_epi8(a, loadPixel(s + i, BPP)); storePixel(d + i, a, BPP); }
    } else if (kind == 3) {
        for (size_t i = 0; i < n; i += BPP) {
            __m128i b = loadPixel(up + i, BPP), avg = _mm_sub_epi8(_mm_avg_epu8(a, b), _mm_and_si128(_mm_xor_si128(a, b), _mm_set1_epi8(1)));
            a = _mm_add_epi8(avg, loadPixel(s + i, BPP));
            storePixel(d + i, a, BPP);
        }
    } else {
        for (size_t i = 0; i < n; i += BPP) {
            __m128i b = _mm_unpacklo_epi8(loadPixel(up + i, BPP), zero);
            __m128i pa = _mm_sub_epi16(b, c), pb = _mm_sub_epi16(a, c), pc = _mm_add_epi16(pa, pb);
            pa = _mm_max_epi16(pa, _mm_sub_epi16(zero, pa));
            pb = _mm_max_epi16(pb, _mm_sub_epi16(zero, pb));
            pc = _mm_max_epi16(pc, _mm_sub_epi16(zero, pc));
            __m128i least = _mm_min_epi16(pc, _mm_min_epi16(pa, pb));
            __m128i useA = _mm_cmpeq_epi16(least, pa), useB = _mm_andnot_si128(useA, _mm_cmpeq_epi16(least, pb));
            __m128i best = _mm_or_si128(_mm_or_si128(_mm_and_si128(useA, a), _mm_and_si128(useB, b)), _mm_andnot_si128(_mm_or_si128(useA, useB), c));
            __m128i v = _mm_add_epi8(_mm_packus_epi16(best, best), loadPixel(s + i, BPP));
            storePixel(d + i, v, BPP);
            a = _mm_unpacklo_epi8(v, zero);
            c = b;
        }
    }
}

// Undoes the filter of a row in place. up: the row above, zeros for the first
inline void unfilter(int kind, uint8_t* d, const uint8_t* up, size_t n, int bpp) {
    if (kind == 0 || kind > 4) return;
    if (kind == 2) { for (size_t i = 0; i < n; i++) d[i] = (uint8_t)(d[i] + up[i]); return; }
    if (bpp == 3) return unfilterPixels<3>(kind, d, d, up, n);
    if (bpp == 4) return unfilterPixels<4>(kind, d, d, up, n);
    for (size_t i = 0; i < n; i++) {
        int a = i >= (size_t)bpp ? d[i - bpp] : 0, b = up[i], c = i >= (size_t)bpp ? up[i - bpp] : 0, v;
        if (kind == 1) v = a;
        else if (kind == 3) v = (a + b) >> 1;
        else {
            int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
            v = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
        }
        d[i] = (uint8_t)(d[i] + v);
    }
}

inline ImagePtr decodePng(Bytes f) {
    uint32_t w = f.be32(16), h = f.be32(20), depth = f.u8(24), kind = f.u8(25), interlaced = f.u8(28);
    if (!f.is(12, "IHDR") || kind > 6 || kind == 1 || kind == 5 || interlaced > 1) return nullptr;
    if (depth != 8 && !(depth == 16 && kind != 3) && !((depth == 1 || depth == 2 || depth == 4) && (kind == 0 || kind == 3))) return nullptr;
    static const int channelsOf[7] = {1, 0, 3, 1, 2, 0, 4};
    int channels = channelsOf[kind], pixelBits = channels * (int)depth, bpp = std::max(1, pixelBits / 8);

    uint32_t palette[256];
    for (int i = 0; i < 256; i++) palette[i] = 0xff000000;
    uint32_t keyR = ~0u, keyG = ~0u, keyB = ~0u;
    bool hasKey = false;
    std::vector<Bytes> parts;
    size_t total = 0;
    for (size_t at = 8; at + 8 <= f.n;) {
        uint32_t len = f.be32(at);
        Bytes d = f.part(at + 8, len);
        if (f.is(at + 4, "PLTE")) {
            for (size_t i = 0; i < 256 && i * 3 + 2 < d.n; i++) palette[i] = (palette[i] & 0xff000000) | rgba(d.p[i * 3], d.p[i * 3 + 1], d.p[i * 3 + 2], 0);
        } else if (f.is(at + 4, "tRNS")) {
            if (kind == 3) for (size_t i = 0; i < 256 && i < d.n; i++) palette[i] = (palette[i] & 0xffffff) | (uint32_t)d.p[i] << 24;
            if (kind == 0) { hasKey = true; keyR = keyG = keyB = d.be16(0); }
            if (kind == 2) { hasKey = true; keyR = d.be16(0); keyG = d.be16(2); keyB = d.be16(4); }
        } else if (f.is(at + 4, "IDAT")) {
            parts.push_back(d);
            total += d.n;
        } else if (f.is(at + 4, "IEND")) break;
        at += 12 + (size_t)len;
    }
    ImagePtr im = newImage(w, h);
    if (!im || parts.empty()) return nullptr;

    struct Pass { uint32_t x, y, dx, dy, w, h; size_t rowBytes; };
    std::vector<Pass> passes;
    if (!interlaced) passes.push_back({0, 0, 1, 1, w, h, 0});
    else for (const Pass& p : {Pass{0, 0, 8, 8}, Pass{4, 0, 8, 8}, Pass{0, 4, 4, 8}, Pass{2, 0, 4, 4}, Pass{0, 2, 2, 4}, Pass{1, 0, 2, 2}, Pass{0, 1, 1, 2}}) {
        Pass q = p;
        q.w = (w - std::min(w, p.x) + p.dx - 1) / p.dx;
        q.h = (h - std::min(h, p.y) + p.dy - 1) / p.dy;
        if (q.w && q.h) passes.push_back(q);
    }
    size_t need = 0;
    for (Pass& p : passes) { p.rowBytes = ((size_t)p.w * pixelBits + 7) / 8; need += (p.rowBytes + 1) * p.h; }

    Bytes packed = parts[0];
    std::vector<uint8_t> joined;
    if (parts.size() > 1) {
        joined.reserve(total);
        for (Bytes& b : parts) joined.insert(joined.end(), b.p, b.p + b.n);
        packed = {joined.data(), joined.size()};
    }
    // nothing packs better than 1032:1, so a tiny file that claims to be gigantic is broken
    if (need > 1 << 26 && packed.n * 1032 < need / 8) return nullptr;
    Buffer raw;
    if (!raw.make(need)) return nullptr;
    size_t got = Inflate::run(packed, raw.p.get(), need, true);
    if (!got) return nullptr;
    memset(raw.p.get() + got, 0, need - got);

    std::vector<uint8_t> none(passes.back().rowBytes + 16);
    for (Pass& p : passes) none.resize(std::max(none.size(), p.rowBytes + 16));
    bool alpha = kind >= 4 || kind == 3 || hasKey;
    uint8_t* in = raw.p.get();
    for (const Pass& p : passes) {
        const uint8_t* up = none.data();
        size_t stride = p.rowBytes + 1;
        for (uint32_t y = 0; y < p.h; y++) {
            unfilter(in[y * stride], in + y * stride + 1, up, p.rowBytes, bpp);
            up = in + y * stride + 1;
        }
        parallelRows(0, (int)p.h, std::max(1, 100000 / (int)p.w), [&](int a, int b) {
            for (int y = a; y < b; y++) {
                const uint8_t* s = in + (size_t)y * stride + 1;
                uint32_t* d = im->row((int)(p.y + y * p.dy)) + p.x;
                size_t dx = p.dx;
                uint32_t n = p.w;
                if (depth == 8 && !hasKey) {
                    if (kind == 2) for (uint32_t x = 0; x < n; x++, s += 3, d += dx) *d = rgba(s[0], s[1], s[2]);
                    if (kind == 6) for (uint32_t x = 0; x < n; x++, s += 4, d += dx) *d = rgba(s[0], s[1], s[2], s[3]);
                    if (kind == 0) for (uint32_t x = 0; x < n; x++, d += dx) *d = 0xff000000 | s[x] * 0x10101u;
                    if (kind == 4) for (uint32_t x = 0; x < n; x++, s += 2, d += dx) *d = (uint32_t)s[1] << 24 | s[0] * 0x10101u;
                    if (kind == 3) for (uint32_t x = 0; x < n; x++, d += dx) *d = palette[s[x]];
                } else if (depth == 16 || depth == 8) {
                    int size = (int)depth / 8;
                    auto sample = [&](int c) -> uint32_t { return size == 2 ? (uint32_t)s[c * 2] << 8 | s[c * 2 + 1] : s[c]; };
                    auto to8 = [&](uint32_t v) { return size == 2 ? (v * 255 + 32895) >> 16 : v; };
                    for (uint32_t x = 0; x < n; x++, s += channels * size, d += dx) {
                        uint32_t r = sample(0), g = channels > 2 ? sample(1) : r, b2 = channels > 2 ? sample(2) : r;
                        uint32_t al = channels == 4 ? to8(sample(3)) : channels == 2 ? to8(sample(1)) : 255;
                        if (hasKey && r == keyR && g == keyG && b2 == keyB) al = 0;
                        *d = rgba(to8(r), to8(g), to8(b2), al);
                    }
                } else {
                    uint32_t most = (1u << depth) - 1;
                    for (uint32_t x = 0; x < n; x++, d += dx) {
                        uint32_t v = s[x * depth >> 3] >> (8 - depth - (x * depth & 7)) & most;
                        *d = kind == 3 ? palette[v] : (hasKey && v == keyR ? 0 : 0xff000000) | v * 255 / most * 0x10101u;
                    }
                }
            }
        });
        in += stride * p.h;
    }
    if (alpha) finishAlpha(*im);
    return im;
}
