// JPEG: baseline and progressive, 8 bits, gray, color and CMYK. Rounds exactly like libjpeg, which everybody uses.
#pragma once
#include "base.h"

struct Jpeg {
    struct Huffman {
        uint16_t fast[512];             // length << 8 | symbol, for codes of up to 9 bits. 0 = longer
        uint32_t limit[18];
        int delta[17];
        uint8_t symbols[256];
        bool ok = false;

        void build(const uint8_t* counts, const uint8_t* syms, int n) {
            memset(fast, 0, sizeof fast);
            memset(symbols, 0, sizeof symbols);
            memcpy(symbols, syms, n);
            ok = false;
            int code = 0, k = 0;
            for (int l = 1; l <= 16; l++) {
                delta[l] = k - code;
                for (int i = 0; i < counts[l - 1]; i++, k++, code++) {
                    if (code >= 1 << l) return;
                    if (l <= 9) for (int f = code << (9 - l), e = (code + 1) << (9 - l); f < e; f++) fast[f] = (uint16_t)(l << 8 | symbols[k]);
                }
                limit[l] = (uint32_t)code << (16 - l);
                code <<= 1;
            }
            limit[17] = ~0u;
            ok = true;
        }
    };
    struct Part {                       // Y, Cb, Cr or K
        int id = 0, h = 1, v = 1, quant = 0, dc = 0, ac = 0, pred = 0;
        int w = 0, rows = 0;            // real size in pixels
        int bw = 0, bh = 0;             // blocks stored, up to full MCUs
        std::unique_ptr<int16_t[]> coef;
        std::unique_ptr<uint8_t[]> plane;
        int stride() const { return bw * 8; }
    };

    Bytes f;
    uint16_t quant[4][64];
    Huffman dcTab[4], acTab[4];
    Part part[4];
    int parts = 0, w = 0, h = 0, hMax = 1, vMax = 1, mcusX = 0, mcusY = 0, restart = 0;
    bool progressive = false, jfif = false;
    int adobe = -1, orientation = 1;

    // ---------------------------------------------------------------- bits

    size_t at = 0;
    uint64_t bits = 0;                  // the next bit is the highest one
    int have = 0, borrowed = 0;
    bool stopped = false;               // a marker came: only zeros from here

    void resetBits() { bits = 0; have = 0; borrowed = 0; stopped = false; }
    void refill() {
        if (!stopped && have <= 32 && at + 4 <= f.n) {
            uint32_t v = f.be32(at);
            if (!((v & ~(v + 0x01010101)) & 0x80808080)) {       // no 0xff among the four bytes
                bits |= (uint64_t)v << (32 - have);
                have += 32;
                at += 4;
                return;
            }
        }
        while (have <= 56) {
            uint32_t b = 0;
            if (!stopped) {
                if (at >= f.n) stopped = true;
                else {
                    b = f.p[at];
                    if (b == 0xff) {
                        size_t k = at + 1;
                        while (k < f.n && f.p[k] == 0xff) k++;
                        if (f.u8(k) == 0 && k < f.n) at = k + 1;
                        else { stopped = true; b = 0; }
                    } else at++;
                }
            }
            if (stopped) borrowed++;
            bits |= (uint64_t)b << (56 - have);
            have += 8;
        }
    }
    void need(int n) { if (have < n) refill(); }
    void drop(int n) { bits <<= n; have -= n; }
    int take(int n) { if (!n) return 0; int v = (int)(bits >> (64 - n)); drop(n); return v; }
    static int extend(int v, int n) { return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
    // needs 16 bits
    int symbol(const Huffman& t) {
        uint32_t e = t.fast[bits >> 55];
        if (e) { drop(e >> 8); return e & 255; }
        uint32_t c = (uint32_t)(bits >> 48);
        int l = 10;
        while (l <= 16 && c >= t.limit[l]) l++;
        if (l > 16) { drop(16); return 0; }
        drop(l);
        return t.symbols[((int)(c >> (16 - l)) + t.delta[l]) & 255];
    }

    // ---------------------------------------------------------------- blocks

    static const uint8_t* zigzag() {
        static const uint8_t z[80] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56,
            57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63};
        return z;
    }

    void readBlock(Part& c, int16_t* b) {
        const uint8_t* z = zigzag();
        need(32);
        int n = symbol(dcTab[c.dc]) & 15;
        c.pred += extend(take(n), n);
        b[0] = (int16_t)c.pred;
        const Huffman& t = acTab[c.ac];
        for (int k = 1; k < 64;) {
            need(32);
            int s = symbol(t), r = s >> 4;
            n = s & 15;
            if (!n) { if (r < 15) return; k += 16; continue; }
            k += r;
            b[z[k]] = (int16_t)extend(take(n), n);
            k++;
        }
    }

    int from = 0, to = 63, high = 0, low = 0, bandsLeft = 0;    // of a progressive scan

    void refine(int16_t& v) {
        need(16);
        if (take(1) && !(v & (1 << low))) v = (int16_t)(v + (v > 0 ? 1 << low : -(1 << low)));
    }
    void readProgressive(Part& c, int16_t* b) {
        const uint8_t* z = zigzag();
        if (from == 0) {
            need(32);
            if (high == 0) {
                int n = symbol(dcTab[c.dc]) & 15;
                c.pred += extend(take(n), n);
                b[0] = (int16_t)(c.pred * (1 << low));
            } else if (take(1)) b[0] |= (int16_t)(1 << low);
            return;
        }
        const Huffman& t = acTab[c.ac];
        if (high == 0) {
            if (bandsLeft) { bandsLeft--; return; }
            for (int k = from; k <= to;) {
                need(32);
                int s = symbol(t), r = s >> 4, n = s & 15;
                if (!n) {
                    if (r < 15) { bandsLeft = (1 << r) - 1 + take(r); return; }
                    k += 16;
                    continue;
                }
                k += r;
                b[z[k]] = (int16_t)(extend(take(n), n) * (1 << low));
                k++;
            }
            return;
        }
        int k = from;
        if (!bandsLeft) for (; k <= to; k++) {
            need(32);
            int s = symbol(t), r = s >> 4, v = 0;
            if (s & 15) v = take(1) ? 1 << low : -(1 << low);
            else if (r < 15) { bandsLeft = (1 << r) + take(r); break; }
            for (; k <= to; k++) {
                int16_t& e = b[z[k]];
                if (e) refine(e);
                else if (r-- == 0) { if (v) e = (int16_t)v; break; }
            }
        }
        if (bandsLeft) {
            for (; k <= to; k++) if (b[z[k]]) refine(b[z[k]]);
            bandsLeft--;
        }
    }

    // The 8x8 inverse DCT of libjpeg ("islow"), eight columns at a time
    static void inverse(const int16_t* c, const uint16_t* q, uint8_t* out, int stride) {
        __m128i r[8];
        for (int i = 0; i < 8; i++) r[i] = _mm_mullo_epi16(_mm_loadu_si128((const __m128i*)(c + i * 8)), _mm_loadu_si128((const __m128i*)(q + i * 8)));
        pass(r, 11);
        transpose(r);
        pass(r, 18);
        transpose(r);
        const __m128i mid = _mm_set1_epi8((char)0x80);
        for (int i = 0; i < 8; i++) _mm_storel_epi64((__m128i*)(out + i * stride), _mm_add_epi8(_mm_packs_epi16(r[i], r[i]), mid));
    }
    static void transpose(__m128i* r) {
        __m128i a[8], b[8];
        for (int i = 0; i < 4; i++) { a[i * 2] = _mm_unpacklo_epi16(r[i], r[i + 4]); a[i * 2 + 1] = _mm_unpackhi_epi16(r[i], r[i + 4]); }
        for (int i = 0; i < 4; i++) { b[i * 2] = _mm_unpacklo_epi16(a[i], a[i + 4]); b[i * 2 + 1] = _mm_unpackhi_epi16(a[i], a[i + 4]); }
        for (int i = 0; i < 4; i++) { r[i * 2] = _mm_unpacklo_epi16(b[i], b[i + 4]); r[i * 2 + 1] = _mm_unpackhi_epi16(b[i], b[i + 4]); }
    }
    static void pass(__m128i* r, int shift) {
        // a * x + b * y in 32 bits, for the lower and the upper four columns
        struct Wide { __m128i lo, hi; };
        auto mul = [](__m128i x, __m128i y, int a, int b) {
            __m128i k = _mm_set1_epi32((int)((uint32_t)(uint16_t)a | (uint32_t)(uint16_t)b << 16));
            return Wide{_mm_madd_epi16(_mm_unpacklo_epi16(x, y), k), _mm_madd_epi16(_mm_unpackhi_epi16(x, y), k)};
        };
        auto add = [](Wide a, Wide b) { return Wide{_mm_add_epi32(a.lo, b.lo), _mm_add_epi32(a.hi, b.hi)}; };
        auto sub = [](Wide a, Wide b) { return Wide{_mm_sub_epi32(a.lo, b.lo), _mm_sub_epi32(a.hi, b.hi)}; };
        const __m128i round = _mm_set1_epi32(1 << (shift - 1)), count = _mm_cvtsi32_si128(shift);
        auto down = [&](Wide a) { return _mm_packs_epi32(_mm_sra_epi32(_mm_add_epi32(a.lo, round), count), _mm_sra_epi32(_mm_add_epi32(a.hi, round), count)); };

        // even part. 4433 = 0.541196100, 10703 = 0.541196100 + 0.765366865, -10704 = 0.541196100 - 1.847759065 (all * 8192)
        Wide t2 = mul(r[2], r[6], 4433, 4433 - 15137), t3 = mul(r[2], r[6], 4433 + 6270, 4433);
        Wide t0 = mul(r[0], r[4], 8192, 8192), t1 = mul(r[0], r[4], 8192, -8192);
        Wide e0 = add(t0, t3), e3 = sub(t0, t3), e1 = add(t1, t2), e2 = sub(t1, t2);

        // odd part, with the multiplications of the original combined in pairs
        // z3 = (r7 + r3) , z4 = (r5 + r1), z5 = (z3 + z4) * 1.175875602
        // z3' = z5 - 1.961570560 * z3, z4' = z5 - 0.390180644 * z4
        __m128i z3 = _mm_add_epi16(r[7], r[3]), z4 = _mm_add_epi16(r[5], r[1]);
        Wide y3 = mul(z3, z4, 9633 - 16069, 9633), y4 = mul(z3, z4, 9633, 9633 - 3196);
        // out of row 7: 0.298631336 - 0.899976223, together with row 1: -0.899976223
        Wide o0 = add(mul(r[7], r[1], 2446 - 7373, -7373), y3);
        Wide o1 = add(mul(r[5], r[3], 16819 - 20995, -20995), y4);
        Wide o2 = add(mul(r[3], r[5], 25172 - 20995, -20995), y3);
        Wide o3 = add(mul(r[1], r[7], 12299 - 7373, -7373), y4);

        r[0] = down(add(e0, o3));
        r[7] = down(sub(e0, o3));
        r[1] = down(add(e1, o2));
        r[6] = down(sub(e1, o2));
        r[2] = down(add(e2, o1));
        r[5] = down(sub(e2, o1));
        r[3] = down(add(e3, o0));
        r[4] = down(sub(e3, o0));
    }

    // ---------------------------------------------------------------- scans

    // Rows of blocks from coefficients to pixels. first: which row the coefficients start with
    void blocksToPixels(Part& c, int row0, int row1, int first) {
        for (int y = row0; y < row1; y++) for (int x = 0; x < c.bw; x++)
            inverse(c.coef.get() + ((size_t)(y - first) * c.bw + x) * 64, quant[c.quant], c.plane.get() + (size_t)y * 8 * c.stride() + x * 8, c.stride());
    }

    bool nextRestart() {
        // the marker may be right here, or damage put it further away
        while (at + 1 < f.n && !(f.p[at] == 0xff && f.p[at + 1] != 0 && f.p[at + 1] != 0xff)) at++;
        uint32_t m = f.u8(at + 1);
        if (at + 1 >= f.n || m < 0xd0 || m > 0xd7) return false;
        at += 2;
        resetBits();
        for (int i = 0; i < parts; i++) part[i].pred = 0;
        bandsLeft = 0;
        return true;
    }

    bool scan(Bytes head) {
        int n = (int)head.u8(0);
        Part* in[4];
        if (n < 1 || n > 4 || n > parts || streamed) return false;     // streamed: everything was there already
        for (int i = 0; i < n; i++) {
            in[i] = nullptr;
            for (int k = 0; k < parts; k++) if (part[k].id == (int)head.u8(1 + i * 2)) in[i] = &part[k];
            if (!in[i]) return false;
            for (int k = 0; k < i; k++) if (in[k] == in[i]) return false;
            in[i]->dc = head.u8(2 + i * 2) >> 4 & 3;
            in[i]->ac = head.u8(2 + i * 2) & 3;
            in[i]->pred = 0;
        }
        from = head.u8(1 + n * 2);
        to = head.u8(2 + n * 2);
        high = head.u8(3 + n * 2) >> 4;
        low = head.u8(3 + n * 2) & 15;
        if (progressive) { if (from > to || to > 63 || low > 13 || (from && n > 1) || (!from && to)) return false; }
        else { from = 0; to = 63; }
        for (int i = 0; i < n; i++) {
            if ((!progressive || (!from && !high)) && !dcTab[in[i]->dc].ok) return false;
            if ((!progressive || from) && !acTab[in[i]->ac].ok) return false;
        }
        bandsLeft = 0;
        resetBits();

        // baseline with everything in one scan never keeps more than a few rows of coefficients
        bool streaming = !progressive && n == parts;
        const int chunk = 8;
        for (int i = 0; i < parts; i++) {
            Part& c = part[i];
            if (c.coef) continue;
            size_t size = (size_t)c.bw * (streaming ? std::min(chunk, mcusY) * c.v : c.bh) * 64;
            c.coef.reset(new (std::nothrow) int16_t[size]);
            if (!c.coef) return false;
            memset(c.coef.get(), 0, size * 2);
        }
        streamed = streamed || streaming;

        bool single = n == 1;
        int cols = single ? (in[0]->w + 7) / 8 : mcusX, rows = single ? (in[0]->rows + 7) / 8 : mcusY;
        int perChunk = single && streaming ? chunk * in[0]->v : streaming ? chunk : rows;
        int left = restart;
        bool alive = true;
        for (int y0 = 0; y0 < rows; y0 += perChunk) {
            int y1 = std::min(rows, y0 + perChunk);
            for (int y = y0; y < y1 && alive; y++) for (int x = 0; x < cols; x++) {
                if (restart && !left) {
                    if (!nextRestart()) { alive = false; break; }
                    left = restart;
                }
                left--;
                if (single) {
                    int16_t* b = in[0]->coef.get() + ((size_t)(streaming ? y - y0 : y) * in[0]->bw + x) * 64;
                    if (progressive) readProgressive(*in[0], b); else readBlock(*in[0], b);
                } else for (int i = 0; i < n; i++) {
                    Part& c = *in[i];
                    for (int v = 0; v < c.v; v++) for (int u = 0; u < c.h; u++) {
                        int16_t* b = c.coef.get() + ((size_t)((streaming ? y - y0 : y) * c.v + v) * c.bw + x * c.h + u) * 64;
                        if (progressive) readProgressive(c, b); else readBlock(c, b);
                    }
                }
                if (borrowed * 8 > have + 64) {     // the data ended early
                    if (!restart || at + 1 >= f.n) { alive = false; break; }
                    // skip to the next restart marker, only this stretch is lost
                    int skip = std::min(left, cols - 1 - x);
                    x += skip;
                    left -= skip;
                }
            }
            if (!streaming) break;
            parallelRows(0, y1 - y0, 1, [&](int a, int b) {
                for (int i = 0; i < parts; i++) {
                    Part& c = part[i];
                    int v = single ? 1 : c.v, base = y0 * v;
                    blocksToPixels(c, base + a * v, base + b * v, base);
                    memset(c.coef.get() + (size_t)a * v * c.bw * 64, 0, (size_t)(b - a) * v * c.bw * 128);
                }
            });
            if (!alive) break;
        }
        return true;
    }
    bool streamed = false;

    // ---------------------------------------------------------------- the file

    bool frame(Bytes d) {
        if (parts || d.u8(0) != 8) return false;
        h = d.be16(1);
        w = d.be16(3);
        int n = d.u8(5);
        if (!w || !h || (n != 1 && n != 3 && n != 4)) return false;
        for (int i = 0; i < n; i++) {
            Part& c = part[i];
            c.id = d.u8(6 + i * 3);
            c.h = d.u8(7 + i * 3) >> 4;
            c.v = d.u8(7 + i * 3) & 15;
            c.quant = d.u8(8 + i * 3) & 3;
            if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4) return false;
            if (n == 1) c.h = c.v = 1;
            hMax = std::max(hMax, c.h);
            vMax = std::max(vMax, c.v);
        }
        // a block of 64 pixels takes more than a bit, so a tiny file that claims to be gigantic is broken
        int64_t size = (int64_t)w * h;
        if (size > MAX_PIXELS || (size > 1 << 26 && (int64_t)f.n < size / 2048)) return false;
        mcusX = (w + hMax * 8 - 1) / (hMax * 8);
        mcusY = (h + vMax * 8 - 1) / (vMax * 8);
        for (int i = 0; i < n; i++) {
            Part& c = part[i];
            c.w = (w * c.h + hMax - 1) / hMax;
            c.rows = (h * c.v + vMax - 1) / vMax;
            c.bw = mcusX * c.h;
            c.bh = mcusY * c.v;
            size_t size = (size_t)c.bw * c.bh * 64;
            c.plane.reset(new (std::nothrow) uint8_t[size]);
            if (!c.plane) return false;
            memset(c.plane.get(), 128, size);
        }
        parts = n;
        return true;
    }

    ImagePtr decode(Bytes file) {
        f = file;
        for (auto& q : quant) for (auto& v : q) v = 1;
        at = 2;
        bool any = false;
        while (at + 4 <= f.n) {
            if (f.p[at] != 0xff || f.p[at + 1] == 0 || f.p[at + 1] == 0xff) { at++; continue; }
            uint32_t m = f.p[at + 1];
            at += 2;
            if (m == 0xd9) break;
            if (m == 0x01 || (m >= 0xd0 && m <= 0xd8)) continue;
            uint32_t len = f.be16(at);
            if (len < 2) continue;
            Bytes d = f.part(at + 2, len - 2);
            size_t next = at + len;
            if (m == 0xdb) tables(d);
            else if (m == 0xc4) huffmanTables(d);
            else if (m == 0xdd) restart = d.be16(0);
            else if (m == 0xc0 || m == 0xc1 || m == 0xc2) {
                if (parts) break;       // a second picture, not ours
                progressive = m == 0xc2;
                if (!frame(d)) return nullptr;
            }
            else if (m >= 0xc3 && m <= 0xcf && m != 0xc8 && m != 0xcc) return nullptr;     // lossless, arithmetic coding
            else if (m == 0xe0 && d.is(0, "JFIF")) jfif = true;
            else if (m == 0xe1 && d.is(0, "Exif") && orientation == 1) orientation = exifOrientation(d.from(6));
            else if (m == 0xee && d.is(0, "Adobe")) adobe = d.u8(11);
            else if (m == 0xda) {
                at = next;
                if (!parts || !scan(d)) break;
                any = true;
                continue;               // `at` is somewhere before the next marker
            }
            at = next;
        }
        if (!any) return nullptr;
        if (!streamed) for (int i = 0; i < parts; i++) {
            Part& c = part[i];
            if (c.coef) parallelRows(0, c.bh, 8, [&](int a, int b) { blocksToPixels(c, a, b, 0); });
            c.coef.reset();
        }
        ImagePtr im = toImage();
        if (im) orient(*im, orientation);
        return im;
    }
    void tables(Bytes d) {
        while (d.n >= 65) {
            int wide = d.p[0] >> 4, id = d.p[0] & 3;
            size_t size = wide ? 129 : 65;
            for (int i = 0; i < 64; i++) quant[id][zigzag()[i]] = (uint16_t)(wide ? d.be16(1 + i * 2) : d.u8(1 + i));
            d = d.from(size);
        }
    }
    void huffmanTables(Bytes d) {
        while (d.n >= 17) {
            int n = 0;
            for (int i = 1; i <= 16; i++) n += d.p[i];
            if (n > 256 || 17 + (size_t)n > d.n) return;
            (d.p[0] >> 4 ? acTab : dcTab)[d.p[0] & 3].build(d.p + 1, d.p + 17, n);
            d = d.from(17 + n);
        }
    }

    // ---------------------------------------------------------------- colors

    // One row of a part at full width. The smaller color planes are blended smoothly, not doubled.
    // temp: two rows of 16 bit sums
    const uint8_t* fullRow(const Part& c, int y, uint8_t* out, int* temp) const {
        const uint8_t* p = c.plane.get();
        int s = c.stride(), n = c.w;
        if (c.h == hMax && c.v == vMax) return p + (size_t)y * s;
        bool twiceX = c.h * 2 == hMax, twiceY = c.v * 2 == vMax;
        if (c.v == vMax && twiceX) {
            const uint8_t* r = p + (size_t)y * s;
            if (n < 3) { for (int x = 0; x < w; x++) out[x] = r[std::min(n - 1, x / 2)]; return out; }
            out[0] = r[0];
            out[1] = (uint8_t)((r[0] * 3 + r[1] + 2) >> 2);
            for (int x = 1; x < n - 1; x++) {
                out[x * 2] = (uint8_t)((r[x] * 3 + r[x - 1] + 1) >> 2);
                out[x * 2 + 1] = (uint8_t)((r[x] * 3 + r[x + 1] + 2) >> 2);
            }
            out[n * 2 - 2] = (uint8_t)((r[n - 1] * 3 + r[n - 2] + 1) >> 2);
            out[n * 2 - 1] = r[n - 1];
            return out;
        }
        if (twiceY && (twiceX || c.h == hMax)) {
            int near = y / 2, far = std::max(0, std::min(c.rows - 1, y & 1 ? near + 1 : near - 1));
            const uint8_t* a = p + (size_t)near * s, * b = p + (size_t)far * s;
            if (!twiceX) { for (int x = 0; x < w; x++) out[x] = (uint8_t)((a[x] * 3 + b[x] + (y & 1 ? 2 : 1)) >> 2); return out; }
            if (n >= 3) {
                for (int x = 0; x < n; x++) temp[x] = a[x] * 3 + b[x];
                out[0] = (uint8_t)((temp[0] * 4 + 8) >> 4);
                out[1] = (uint8_t)((temp[0] * 3 + temp[1] + 7) >> 4);
                for (int x = 1; x < n - 1; x++) {
                    out[x * 2] = (uint8_t)((temp[x] * 3 + temp[x - 1] + 8) >> 4);
                    out[x * 2 + 1] = (uint8_t)((temp[x] * 3 + temp[x + 1] + 7) >> 4);
                }
                out[n * 2 - 2] = (uint8_t)((temp[n - 1] * 3 + temp[n - 2] + 8) >> 4);
                out[n * 2 - 1] = (uint8_t)((temp[n - 1] * 4 + 7) >> 4);
                return out;
            }
        }
        const uint8_t* r = p + (size_t)(y * c.v / vMax) * s;
        for (int x = 0; x < w; x++) out[x] = r[x * c.h / hMax];
        return out;
    }

    static void toRgb(const uint8_t* y, const uint8_t* cb, const uint8_t* cr, uint32_t* d, int n) {
        int x = 0;
        const __m128i zero = _mm_setzero_si128(), mid = _mm_set1_epi16(128), one = _mm_set1_epi16(2), full = _mm_set1_epi8(-1);
        const __m128i kr = _mm_set1_epi32(26345 | 16384 << 16), kb = _mm_set1_epi32((int)((uint32_t)(uint16_t)-14942 | 16384u << 16));
        const __m128i kg = _mm_set1_epi32((int)((uint32_t)(uint16_t)-22554 | 18734u << 16)), half = _mm_set1_epi32(32768);
        for (; x + 8 <= n; x += 8) {
            __m128i Y = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(y + x)), zero);
            __m128i B = _mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(cb + x)), zero), mid);
            __m128i R = _mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i*)(cr + x)), zero), mid);
            auto pair = [&](__m128i a, __m128i b, __m128i k, __m128i plus) {
                return _mm_packs_epi32(_mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(a, b), k), plus), 16), _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(a, b), k), plus), 16));
            };
            __m128i r = _mm_add_epi16(_mm_add_epi16(Y, R), pair(R, one, kr, zero));
            __m128i b = _mm_add_epi16(_mm_add_epi16(Y, _mm_add_epi16(B, B)), pair(B, one, kb, zero));
            __m128i g = _mm_add_epi16(_mm_sub_epi16(Y, R), pair(B, R, kg, half));
            __m128i bg = _mm_unpacklo_epi8(_mm_packus_epi16(b, b), _mm_packus_epi16(g, g)), ra = _mm_unpacklo_epi8(_mm_packus_epi16(r, r), full);
            _mm_storeu_si128((__m128i*)(d + x), _mm_unpacklo_epi16(bg, ra));
            _mm_storeu_si128((__m128i*)(d + x + 4), _mm_unpackhi_epi16(bg, ra));
        }
        for (; x < n; x++) {
            int u = cb[x] - 128, v = cr[x] - 128;
            d[x] = rgba(clamp255(y[x] + v + ((v * 26345 + 32768) >> 16)), clamp255(y[x] - v + ((-22554 * u + 18734 * v + 32768) >> 16)), clamp255(y[x] + 2 * u + ((-14942 * u + 32768) >> 16)));
        }
    }

    ImagePtr toImage() {
        ImagePtr im = newImage(w, h);
        if (!im) return nullptr;
        bool rgb = parts == 3 && !jfif && (adobe == 0 || (adobe < 0 && part[0].id == 'R' && part[1].id == 'G' && part[2].id == 'B'));
        parallelRows(0, h, 32, [&](int y0, int y1) {
            std::vector<uint8_t> line[4];
            for (auto& l : line) l.resize(w + 32);
            std::vector<int> temp(w + 32);
            for (int y = y0; y < y1; y++) {
                const uint8_t* r[4] = {};
                for (int i = 0; i < parts; i++) r[i] = fullRow(part[i], y, line[i].data(), temp.data());
                uint32_t* d = im->row(y);
                if (parts == 1) for (int x = 0; x < w; x++) d[x] = 0xff000000 | r[0][x] * 0x10101u;
                else if (rgb) for (int x = 0; x < w; x++) d[x] = rgba(r[0][x], r[1][x], r[2][x]);
                else if (parts == 3) toRgb(r[0], r[1], r[2], d, w);
                else {
                    // CMYK. Adobe stores it inverted, and there is nothing else that writes it
                    if (adobe == 2) toRgb(r[0], r[1], r[2], d, w);
                    else for (int x = 0; x < w; x++) d[x] = rgba(r[0][x], r[1][x], r[2][x]);
                    for (int x = 0; x < w; x++) {
                        uint32_t p = d[x], k = r[3][x];
                        if (adobe == 2) p = ~p | 0xff000000;       // YCCK gives CMY, the others are inverted already
                        d[x] = rgba(((p >> 16 & 255) * k + 127) / 255, ((p >> 8 & 255) * k + 127) / 255, ((p & 255) * k + 127) / 255);
                    }
                }
            }
        });
        return im;
    }
};

inline ImagePtr decodeJpeg(Bytes f) {
    std::unique_ptr<Jpeg> j(new Jpeg);
    return j->decode(f);
}
