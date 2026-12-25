#pragma once
// File formats, all hand-written: zlib inflate/deflate, PNG read/write, BMP read/write and .ggp
// (ggpaint's own format: every layer with its shader paint data, so animated paint survives a save).
#include "doc.h"

// ---------------------------------------------------------------- inflate ----------------------------------------------------------------
struct Inflater {
    const u8* p; size_t n, pos = 0; u32 bitbuf = 0; int bitcnt = 0; bool err = false;
    int bits(int k) {
        while (bitcnt < k) { if (pos >= n) { err = true; return 0; } bitbuf |= (u32)p[pos++] << bitcnt; bitcnt += 8; }
        int v = (int)(bitbuf & ((1u << k) - 1)); bitbuf >>= k; bitcnt -= k; return v;
    }
    struct Huff { u16 count[16]; u16 sym[288]; };
    static void build(Huff& h, const u8* len, int n) {
        memset(h.count, 0, sizeof h.count); for (int i = 0; i < n; i++) h.count[len[i]]++;
        h.count[0] = 0; u16 offs[16]; offs[1] = 0; for (int i = 1; i < 15; i++) offs[i + 1] = offs[i] + h.count[i];
        for (int i = 0; i < n; i++) if (len[i]) h.sym[offs[len[i]]++] = (u16)i;
    }
    int decode(const Huff& h) {
        int code = 0, first = 0, index = 0;
        for (int l = 1; l < 16; l++) {
            code |= bits(1); int c = h.count[l];
            if (code - c < first) return h.sym[index + (code - first)];
            index += c; first += c; first <<= 1; code <<= 1;
            if (err) return -1;
        }
        err = true; return -1;
    }
};
static bool zinflate(const u8* src, size_t n, std::vector<u8>& out, bool zlib = true) {
    static const u16 LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const u8 LE[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const u8 DE[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    Inflater z; z.p = src; z.n = n;
    if (zlib) { if (n < 2) return false; z.pos = 2; }
    int final_ = 0;
    do {
        final_ = z.bits(1); int type = z.bits(2);
        if (z.err) return false;
        if (type == 0) {
            z.bitbuf = 0; z.bitcnt = 0; if (z.pos + 4 > n) return false;
            u32 len = z.p[z.pos] | z.p[z.pos + 1] << 8; z.pos += 4; if (z.pos + len > n) return false;
            out.insert(out.end(), z.p + z.pos, z.p + z.pos + len); z.pos += len;
            continue;
        }
        Inflater::Huff lit, dist;
        if (type == 1) {
            u8 l[288]; for (int i = 0; i < 144; i++) l[i] = 8; for (int i = 144; i < 256; i++) l[i] = 9; for (int i = 256; i < 280; i++) l[i] = 7; for (int i = 280; i < 288; i++) l[i] = 8;
            Inflater::build(lit, l, 288); u8 d[30]; for (int i = 0; i < 30; i++) d[i] = 5; Inflater::build(dist, d, 30);
        } else if (type == 2) {
            int hl = z.bits(5) + 257, hd = z.bits(5) + 1, hc = z.bits(4) + 4;
            static const u8 ord[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            u8 cl[19] = { 0 }; for (int i = 0; i < hc; i++) cl[ord[i]] = (u8)z.bits(3);
            Inflater::Huff ch; Inflater::build(ch, cl, 19);
            u8 lens[320] = { 0 }; int i = 0;
            while (i < hl + hd) {
                int s = z.decode(ch); if (s < 0 || z.err) return false;
                if (s < 16) lens[i++] = (u8)s;
                else { int rep, v = 0; if (s == 16) { if (!i) return false; v = lens[i - 1]; rep = 3 + z.bits(2); } else if (s == 17) rep = 3 + z.bits(3); else rep = 11 + z.bits(7);
                       if (i + rep > hl + hd) return false; while (rep--) lens[i++] = (u8)v; }
            }
            Inflater::build(lit, lens, hl); Inflater::build(dist, lens + hl, hd);
        } else return false;
        for (;;) {
            int s = z.decode(lit); if (s < 0 || z.err) return false;
            if (s < 256) { out.push_back((u8)s); continue; }
            if (s == 256) break;
            s -= 257; if (s >= 29) return false;
            int len = LB[s] + z.bits(LE[s]); int ds = z.decode(dist); if (ds < 0 || ds >= 30) return false;
            size_t d = DB[ds] + z.bits(DE[ds]); if (d > out.size()) return false;
            size_t st = out.size() - d; for (int k = 0; k < len; k++) out.push_back(out[st + k]);
        }
    } while (!final_);
    return true;
}

// ---------------------------------------------------------------- deflate (fixed Huffman + hash-chain LZ77) ----------------------------------------------------------------
struct BitW {
    std::vector<u8>& o; u32 buf = 0; int cnt = 0;
    explicit BitW(std::vector<u8>& out) : o(out) {}
    void put(u32 v, int k) { buf |= v << cnt; cnt += k; while (cnt >= 8) { o.push_back((u8)buf); buf >>= 8; cnt -= 8; } }
    void putRev(u32 code, int len) { u32 r = 0; for (int i = 0; i < len; i++) r |= ((code >> i) & 1) << (len - 1 - i); put(r, len); }
    void flush() { if (cnt) { o.push_back((u8)buf); buf = 0; cnt = 0; } }
};
static void fixedLit(BitW& b, int s) {
    if (s < 144) b.putRev(0x30 + s, 8); else if (s < 256) b.putRev(0x190 + s - 144, 9); else if (s < 280) b.putRev(s - 256, 7); else b.putRev(0xC0 + s - 280, 8);
}
static u32 adler32(const u8* d, size_t n) { u32 a = 1, b = 0; for (size_t i = 0; i < n; i++) { a = (a + d[i]) % 65521; b = (b + a) % 65521; } return b << 16 | a; }
static void zdeflate(const u8* d, size_t n, std::vector<u8>& out) {
    static const u16 LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const u8 LE[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const u8 DE[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    out.push_back(0x78); out.push_back(0x01);
    BitW b(out); b.put(1, 1); b.put(1, 2);
    const int HB = 15, HS = 1 << HB, WIN = 32768, CHAIN = 24;
    std::vector<int> head(HS, -1), prev(WIN, -1);
    auto hash = [&](size_t i) { return (int)(((u32)d[i] << 10 ^ (u32)d[i + 1] << 5 ^ d[i + 2]) & (HS - 1)); };
    size_t i = 0;
    while (i < n) {
        int bestLen = 0, bestD = 0;
        if (i + 3 <= n) {
            int h = hash(i); int c = head[h]; int chain = CHAIN;
            while (c >= 0 && chain-- > 0 && i - c <= (size_t)WIN - 1) {
                if (d[c + bestLen] == d[i + bestLen]) {
                    int l = 0, mx = (int)tmin((size_t)258, n - i); while (l < mx && d[c + l] == d[i + l]) l++;
                    if (l > bestLen) { bestLen = l; bestD = (int)(i - c); if (l == mx) break; }
                }
                c = prev[c & (WIN - 1)];
            }
        }
        auto ins = [&](size_t k) { if (k + 3 <= n) { int h = hash(k); prev[k & (WIN - 1)] = head[h]; head[h] = (int)k; } };
        if (bestLen >= 3) {
            int s = 0; while (s < 28 && LB[s + 1] <= bestLen) s++;
            fixedLit(b, 257 + s); if (LE[s]) b.put(bestLen - LB[s], LE[s]);
            int ds = 0; while (ds < 29 && DB[ds + 1] <= bestD) ds++;
            b.putRev(ds, 5); if (DE[ds]) b.put(bestD - DB[ds], DE[ds]);
            for (int k = 0; k < bestLen; k++) ins(i + k);
            i += bestLen;
        } else { fixedLit(b, d[i]); ins(i); i++; }
    }
    fixedLit(b, 256); b.flush();
    u32 a = adler32(d, n); out.push_back((u8)(a >> 24)); out.push_back((u8)(a >> 16)); out.push_back((u8)(a >> 8)); out.push_back((u8)a);
}

// ---------------------------------------------------------------- PNG ----------------------------------------------------------------
static u32 crcTab[256]; static bool crcInit = false;
static u32 crc32(const u8* d, size_t n, u32 c = 0) {
    if (!crcInit) { for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcTab[i] = k; } crcInit = true; }
    c = ~c; for (size_t i = 0; i < n; i++) c = crcTab[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static inline u32 be32(const u8* p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static bool readFile(const std::string& path, std::vector<u8>& out) {
    FILE* f = platFopen(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n); size_t r = n ? fread(out.data(), 1, (size_t)n, f) : 0; fclose(f); return r == (size_t)n;
}
static bool writeFileSafe(const std::string& path, const std::vector<u8>& data) {
    std::string tmp = path + ".tmp";
    FILE* f = platFopen(tmp, "wb"); if (!f) return false;
    bool ok = fwrite(data.data(), 1, data.size(), f) == data.size(); ok = fclose(f) == 0 && ok;
    if (!ok) { remove(tmp.c_str()); return false; }
#ifdef _WIN32
    if (!MoveFileExW(widen(tmp).c_str(), widen(path).c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(widen(tmp).c_str()); return false; }
#else
    if (rename(tmp.c_str(), path.c_str()) != 0) { remove(tmp.c_str()); return false; }
#endif
    return true;
}
static bool pngDecode(const std::vector<u8>& f, std::vector<u32>& px, int& w, int& h, std::string& err) {
    static const u8 SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    if (f.size() < 33 || memcmp(f.data(), SIG, 8)) { err = "not a PNG"; return false; }
    size_t p = 8; int bd = 0, ct = 0, il = 0; std::vector<u8> idat; u32 pal[256]; int npal = 0;
    for (int i = 0; i < 256; i++) pal[i] = 0xff000000u;
    bool trnsKey = false; int tk[3] = { 0, 0, 0 };
    while (p + 8 <= f.size()) {
        u32 len = be32(&f[p]); const u8* t = &f[p + 4]; const u8* d = &f[p + 8];
        if (p + 12 + len > f.size()) break;
        if (!memcmp(t, "IHDR", 4)) { w = (int)be32(d); h = (int)be32(d + 4); bd = d[8]; ct = d[9]; il = d[12]; }
        else if (!memcmp(t, "PLTE", 4)) { npal = (int)tmin(len / 3, 256u); for (int i = 0; i < npal; i++) pal[i] = RGBA(d[i * 3], d[i * 3 + 1], d[i * 3 + 2]); }
        else if (!memcmp(t, "tRNS", 4)) {
            if (ct == 3) for (u32 i = 0; i < len && i < 256; i++) pal[i] = withA(pal[i], d[i]);
            else if (ct == 0 && len >= 2) { trnsKey = true; tk[0] = tk[1] = tk[2] = d[0] << 8 | d[1]; }
            else if (ct == 2 && len >= 6) { trnsKey = true; tk[0] = d[0] << 8 | d[1]; tk[1] = d[2] << 8 | d[3]; tk[2] = d[4] << 8 | d[5]; }
        }
        else if (!memcmp(t, "IDAT", 4)) idat.insert(idat.end(), d, d + len);
        else if (!memcmp(t, "IEND", 4)) break;
        p += 12 + len;
    }
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384) { err = "bad PNG size"; return false; }
    int ch = ct == 0 ? 1 : ct == 2 ? 3 : ct == 3 ? 1 : ct == 4 ? 2 : ct == 6 ? 4 : 0;
    if (!ch || !(bd == 1 || bd == 2 || bd == 4 || bd == 8 || bd == 16)) { err = "unsupported PNG type"; return false; }
    std::vector<u8> raw; raw.reserve((size_t)w * h * ch * (bd / 8 + 1) + h);
    if (!zinflate(idat.data(), idat.size(), raw)) { err = "corrupt PNG data"; return false; }
    int bpp = tmax(1, ch * bd / 8);
    px.assign((size_t)w * h, 0);
    auto unpack = [&](int pw, int ph, size_t& off, const std::function<void(int, int, u32)>& put) -> bool {
        size_t stride = ((size_t)pw * ch * bd + 7) / 8;
        if (pw == 0 || ph == 0) return true;
        if (off + (stride + 1) * ph > raw.size()) return false;
        std::vector<u8> prevRow(stride, 0), cur(stride);
        for (int y = 0; y < ph; y++) {
            int ft = raw[off++]; memcpy(cur.data(), &raw[off], stride); off += stride;
            for (size_t i = 0; i < stride; i++) {
                int a = i >= (size_t)bpp ? cur[i - bpp] : 0, b = prevRow[i], c = i >= (size_t)bpp ? prevRow[i - bpp] : 0, v = cur[i];
                switch (ft) { case 1: v += a; break; case 2: v += b; break; case 3: v += (a + b) / 2; break;
                    case 4: { int pp = a + b - c, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - c); v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : c; break; } }
                cur[i] = (u8)v;
            }
            for (int x = 0; x < pw; x++) {
                auto sample = [&](int k) -> int {
                    if (bd == 8) return cur[(size_t)x * ch + k];
                    if (bd == 16) return cur[((size_t)x * ch + k) * 2];
                    size_t bit = ((size_t)x * ch + k) * bd; int v = cur[bit / 8] >> (8 - bd - (int)(bit % 8)) & ((1 << bd) - 1); return v;
                };
                auto sample16 = [&](int k) -> int { if (bd == 16) return cur[((size_t)x * ch + k) * 2] << 8 | cur[((size_t)x * ch + k) * 2 + 1]; return sample(k); };
                u32 c;
                if (ct == 3) c = pal[sample(0) & 255];
                else {
                    int sc = bd < 8 ? 255 / ((1 << bd) - 1) : 1;
                    if (ct == 0) { int g = sample(0) * sc; c = RGBA(g, g, g); if (trnsKey && sample16(0) == tk[0]) c = 0; }
                    else if (ct == 4) { int g = sample(0); c = RGBA(g, g, g, sample(1)); }
                    else if (ct == 2) { c = RGBA(sample(0), sample(1), sample(2)); if (trnsKey && sample16(0) == tk[0] && sample16(1) == tk[1] && sample16(2) == tk[2]) c = 0; }
                    else c = RGBA(sample(0), sample(1), sample(2), sample(3));
                }
                put(x, y, c);
            }
            prevRow.swap(cur);
        }
        return true;
    };
    size_t off = 0;
    if (!il) { if (!unpack(w, h, off, [&](int x, int y, u32 c) { px[(size_t)y * w + x] = c; })) { err = "truncated PNG"; return false; } }
    else {
        static const int X0[7] = { 0, 4, 0, 2, 0, 1, 0 }, Y0[7] = { 0, 0, 4, 0, 2, 0, 1 }, DX[7] = { 8, 8, 4, 4, 2, 2, 1 }, DY[7] = { 8, 8, 8, 4, 4, 2, 2 };
        for (int pass = 0; pass < 7; pass++) {
            int pw = (w - X0[pass] + DX[pass] - 1) / DX[pass], ph = (h - Y0[pass] + DY[pass] - 1) / DY[pass];
            if (w <= X0[pass]) pw = 0; if (h <= Y0[pass]) ph = 0;
            if (!unpack(pw, ph, off, [&](int x, int y, u32 c) { px[(size_t)(Y0[pass] + y * DY[pass]) * w + X0[pass] + x * DX[pass]] = c; })) { err = "truncated PNG"; return false; }
        }
    }
    return true;
}
static void pngChunk(std::vector<u8>& o, const char* type, const u8* d, size_t n) {
    o.push_back((u8)(n >> 24)); o.push_back((u8)(n >> 16)); o.push_back((u8)(n >> 8)); o.push_back((u8)n);
    size_t st = o.size(); o.insert(o.end(), type, type + 4); if (n) o.insert(o.end(), d, d + n);
    u32 c = crc32(&o[st], n + 4); o.push_back((u8)(c >> 24)); o.push_back((u8)(c >> 16)); o.push_back((u8)(c >> 8)); o.push_back((u8)c);
}
static void pngEncode(const u32* px, int w, int h, std::vector<u8>& o) {
    static const u8 SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    o.assign(SIG, SIG + 8);
    u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 6, 0, 0, 0 };
    pngChunk(o, "IHDR", ih, 13);
    size_t stride = (size_t)w * 4; std::vector<u8> raw((stride + 1) * h), cand(stride);
    const u8* src = (const u8*)px;
    for (int y = 0; y < h; y++) {
        const u8* cur = src + stride * y; const u8* up = y ? cur - stride : 0;
        int bestF = 0; long bestS = -1; std::vector<u8> best(stride);
        for (int ft = 0; ft < 5; ft++) {
            long sum = 0;
            for (size_t i = 0; i < stride; i++) {
                int a = i >= 4 ? cur[i - 4] : 0, b = up ? up[i] : 0, c = (up && i >= 4) ? up[i - 4] : 0, pr = 0;
                switch (ft) { case 1: pr = a; break; case 2: pr = b; break; case 3: pr = (a + b) / 2; break;
                    case 4: { int pp = a + b - c, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - c); pr = (pa <= pb && pa <= pc) ? a : pb <= pc ? b : c; break; } }
                u8 v = (u8)(cur[i] - pr); cand[i] = v; sum += v < 128 ? v : 256 - v;
            }
            if (bestS < 0 || sum < bestS) { bestS = sum; bestF = ft; best = cand; }
        }
        raw[(stride + 1) * y] = (u8)bestF; memcpy(&raw[(stride + 1) * y + 1], best.data(), stride);
    }
    std::vector<u8> z; zdeflate(raw.data(), raw.size(), z);
    pngChunk(o, "IDAT", z.data(), z.size());
    pngChunk(o, "IEND", 0, 0);
}

// ---------------------------------------------------------------- BMP ----------------------------------------------------------------
static bool bmpDecode(const std::vector<u8>& f, std::vector<u32>& px, int& w, int& h, std::string& err) {
    if (f.size() < 54 || f[0] != 'B' || f[1] != 'M') { err = "not a BMP"; return false; }
    auto le32 = [&](size_t o) { return (u32)f[o] | (u32)f[o + 1] << 8 | (u32)f[o + 2] << 16 | (u32)f[o + 3] << 24; };
    auto le16 = [&](size_t o) { return (u32)f[o] | (u32)f[o + 1] << 8; };
    u32 off = le32(10), hs = le32(14); int bw = (int)le32(18), bh = (int)le32(22); int bpp = (int)le16(28); u32 comp = le32(30);
    bool top = bh < 0; if (bh < 0) bh = -bh;
    if (bw <= 0 || bh <= 0 || bw > 16384 || bh > 16384 || (comp != 0 && comp != 3)) { err = "unsupported BMP"; return false; }
    u32 pal[256] = { 0 }; if (bpp <= 8) { u32 n = le32(46); if (!n) n = 1u << bpp; for (u32 i = 0; i < n && i < 256 && 14 + hs + i * 4 + 3 < f.size(); i++) { size_t o = 14 + hs + i * 4; pal[i] = RGBA(f[o + 2], f[o + 1], f[o]); } }
    size_t stride = (((size_t)bw * bpp + 31) / 32) * 4;
    if (off + stride * bh > f.size()) { err = "truncated BMP"; return false; }
    w = bw; h = bh; px.assign((size_t)w * h, 0); bool anyA = false;
    for (int y = 0; y < h; y++) {
        const u8* row = &f[off + stride * (top ? y : h - 1 - y)];
        for (int x = 0; x < w; x++) {
            u32 c;
            if (bpp == 32) { c = RGBA(row[x * 4 + 2], row[x * 4 + 1], row[x * 4], row[x * 4 + 3]); if (row[x * 4 + 3]) anyA = true; }
            else if (bpp == 24) c = RGBA(row[x * 3 + 2], row[x * 3 + 1], row[x * 3]);
            else if (bpp == 8) c = pal[row[x]];
            else if (bpp == 4) c = pal[(row[x / 2] >> (x & 1 ? 0 : 4)) & 15];
            else if (bpp == 1) c = pal[(row[x / 8] >> (7 - (x & 7))) & 1];
            else { err = "unsupported BMP depth"; return false; }
            px[(size_t)y * w + x] = c;
        }
    }
    if (bpp == 32 && !anyA) for (auto& c : px) c |= 0xff000000u;
    return true;
}
static void bmpEncode(const u32* px, int w, int h, std::vector<u8>& o) {
    size_t stride = ((size_t)w * 3 + 3) & ~(size_t)3, sz = 54 + stride * h;
    o.assign(sz, 0);
    auto p32 = [&](size_t at, u32 v) { o[at] = (u8)v; o[at + 1] = (u8)(v >> 8); o[at + 2] = (u8)(v >> 16); o[at + 3] = (u8)(v >> 24); };
    o[0] = 'B'; o[1] = 'M'; p32(2, (u32)sz); p32(10, 54); p32(14, 40); p32(18, (u32)w); p32(22, (u32)h); o[26] = 1; o[28] = 24; p32(34, (u32)(stride * h)); p32(38, 2835); p32(42, 2835);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        u32 c = px[(size_t)(h - 1 - y) * w + x]; int a = CA(c);   // no alpha in 24-bit BMP: blend onto white
        u8* d = &o[54 + stride * y + x * 3];
        d[0] = (u8)((CB(c) * a + 255 * (255 - a)) / 255); d[1] = (u8)((CG(c) * a + 255 * (255 - a)) / 255); d[2] = (u8)((CR(c) * a + 255 * (255 - a)) / 255);
    }
}

// ---------------------------------------------------------------- .ggp ----------------------------------------------------------------
// "GGPAINT1", u32 w, h, layer count, active; per layer: u32 name length, name, u8 visible, u8 opacity;
// then one zlib stream: per layer w*h colours then w*h fx words (little endian).
// "GGPAINT2" is the same with the bouncy balls after the layers: u32 count, then count x 20 floats.
// "GGPAINT3" is GGPAINT2 (balls always there, maybe 0) followed by the balloons: u32 count, then count x 32 bytes.
// "GGPAINT4" is GGPAINT3 (balloons always there, maybe 0) followed by the paints of its neon signs: u32 count, then
// count x (u32 the number its pixels use, 8 floats). They get their numbers in this session's table when loaded.
// "GGPAINT5" is GGPAINT4 (neon paints always there, maybe 0) followed by the paint splattered on balloons: u32 count,
// then count x (u32 balloon number, float size, u32 half width, half height); their pixels (colours, then fx words)
// come after the layers' in the zlib stream.
// "GGPAINT6" is GGPAINT5 (balloon paint always there, maybe 0) followed by what's painted in front of the balloons:
// u32 the doc's gen, u32 born for each balloon, 2 x u32 which layers have any (a bit each); their Layer::ov come last in
// the zlib stream.
static void put32(std::vector<u8>& o, u32 v) { o.push_back((u8)v); o.push_back((u8)(v >> 8)); o.push_back((u8)(v >> 16)); o.push_back((u8)(v >> 24)); }
static void ggpEncode(const Doc& d, std::vector<u8>& o) {
    std::vector<u8> used(MAX_NEON, 0); u32 nn = 0;
    for (auto& l : d.layers) for (u32 f : l->fx) if ((f & 255) == FX_NEON2 && neonIdx(f) < (int)g_neonRecs.size() && !used[neonIdx(f)]) { used[neonIdx(f)] = 1; nn++; }
    u32 ns = 0; for (auto& b : d.balloons) if (b.skin) ns++;
    u32 om[2] = { 0, 0 }; if (!d.balloons.empty()) for (size_t i = 0; i < d.layers.size() && i < 64; i++) for (u32 v : d.layers[i]->ov) if (v) { om[i >> 5] |= 1u << (i & 31); break; }
    const bool v6 = (om[0] | om[1]) != 0, v5 = v6 || ns > 0, v4 = v5 || nn > 0, v3 = v4 || !d.balloons.empty();
    o.clear(); const char* m = v6 ? "GGPAINT6" : v5 ? "GGPAINT5" : v4 ? "GGPAINT4" : v3 ? "GGPAINT3" : d.balls.empty() ? "GGPAINT1" : "GGPAINT2"; o.insert(o.end(), m, m + 8);
    put32(o, (u32)d.w); put32(o, (u32)d.h); put32(o, (u32)d.layers.size()); put32(o, (u32)d.active);
    std::vector<u8> raw;
    for (auto& l : d.layers) {
        put32(o, (u32)l->name.size()); o.insert(o.end(), l->name.begin(), l->name.end());
        o.push_back(l->visible ? 1 : 0); o.push_back((u8)lroundf(l->opacity * 255));
        raw.insert(raw.end(), (const u8*)l->col.data(), (const u8*)l->col.data() + l->col.size() * 4);
        raw.insert(raw.end(), (const u8*)l->fx.data(), (const u8*)l->fx.data() + l->fx.size() * 4);
    }
    if (v3 || !d.balls.empty()) { put32(o, (u32)d.balls.size()); const u8* b = (const u8*)d.balls.data(); o.insert(o.end(), b, b + d.balls.size() * sizeof(BallRow)); }
    if (v3) { put32(o, (u32)d.balloons.size()); for (auto& k : d.balloons) { const u8* b = (const u8*)static_cast<const BalloonBase*>(&k); o.insert(o.end(), b, b + sizeof(BalloonBase)); } }
    if (v4) { put32(o, nn); for (int i = 0; i < MAX_NEON; i++) if (used[i]) { put32(o, (u32)i); const u8* b = (const u8*)&g_neonRecs[i]; o.insert(o.end(), b, b + sizeof(NeonRec)); } }
    if (v5) {
        put32(o, ns);
        for (size_t i = 0; i < d.balloons.size(); i++) if (d.balloons[i].skin) {
            const BalloonSkin& s = *d.balloons[i].skin; u32 rb; memcpy(&rb, &s.r, 4);
            put32(o, (u32)i); put32(o, rb); put32(o, (u32)s.hw); put32(o, (u32)s.hh);
            raw.insert(raw.end(), (const u8*)s.col.data(), (const u8*)s.col.data() + s.col.size() * 4);
            raw.insert(raw.end(), (const u8*)s.fx.data(), (const u8*)s.fx.data() + s.fx.size() * 4);
        }
    }
    if (v6) {
        put32(o, d.gen); for (auto& b : d.balloons) put32(o, b.born);
        put32(o, om[0]); put32(o, om[1]);
        for (size_t i = 0; i < d.layers.size() && i < 64; i++) if (om[i >> 5] >> (i & 31) & 1) { const auto& v = d.layers[i]->ov; raw.insert(raw.end(), (const u8*)v.data(), (const u8*)v.data() + v.size() * 4); }
    }
    std::vector<u8> z; zdeflate(raw.data(), raw.size(), z);
    o.insert(o.end(), z.begin(), z.end());
}
static bool ggpDecode(const std::vector<u8>& f, Doc& d, std::string& err) {
    bool v6 = f.size() >= 24 && !memcmp(f.data(), "GGPAINT6", 8);
    bool v5 = v6 || (f.size() >= 24 && !memcmp(f.data(), "GGPAINT5", 8));
    bool v4 = v5 || (f.size() >= 24 && !memcmp(f.data(), "GGPAINT4", 8));
    bool v3 = v4 || (f.size() >= 24 && !memcmp(f.data(), "GGPAINT3", 8));
    bool v2 = v3 || (f.size() >= 24 && !memcmp(f.data(), "GGPAINT2", 8));
    if (f.size() < 24 || (memcmp(f.data(), "GGPAINT1", 8) && !v2)) { err = "not a ggpaint file"; return false; }
    size_t p = 8; auto g32 = [&]() -> u32 { if (p + 4 > f.size()) { p = f.size() + 1; return 0; } u32 v = f[p] | f[p + 1] << 8 | f[p + 2] << 16 | (u32)f[p + 3] << 24; p += 4; return v; };
    int w = (int)g32(), h = (int)g32(), n = (int)g32(), act = (int)g32();
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || n <= 0 || n > 64) { err = "bad ggpaint header"; return false; }
    Doc nd; nd.w = w; nd.h = h;
    for (int i = 0; i < n; i++) {
        u32 nl = g32(); if (nl > 1000 || p + nl + 2 > f.size()) { err = "truncated ggpaint file"; return false; }
        LayerP L = std::make_shared<Layer>(); L->name.assign((const char*)&f[p], nl); p += nl; L->visible = f[p++] != 0; L->opacity = f[p++] / 255.f;
        nd.layers.push_back(L);
    }
    if (v2) {
        u32 nb = g32(); if (nb > (u32)MAX_BALLS || p + nb * sizeof(BallRow) > f.size()) { err = "truncated ggpaint file"; return false; }
        nd.balls.resize(nb); if (nb) memcpy(nd.balls.data(), &f[p], nb * sizeof(BallRow)); p += nb * sizeof(BallRow);
    }
    if (v3) {
        u32 nb = g32(); if (nb > (u32)MAX_BALLOONS || p + nb * sizeof(BalloonBase) > f.size()) { err = "truncated ggpaint file"; return false; }
        nd.balloons.resize(nb); for (auto& b : nd.balloons) { memcpy(static_cast<BalloonBase*>(&b), &f[p], sizeof(BalloonBase)); p += sizeof(BalloonBase); }
    }
    std::vector<std::pair<u32, NeonRec>> neon;
    if (v4) {
        u32 nb = g32(); if (nb > (u32)MAX_NEON || p + nb * (4 + sizeof(NeonRec)) > f.size()) { err = "truncated ggpaint file"; return false; }
        for (u32 i = 0; i < nb; i++) {
            u32 k = g32(); NeonRec r; memcpy(&r, &f[p], sizeof r); p += sizeof r;
            static const float hi[2][4] = { { 16777215.f, 16777215.f, 65535.f, 16777215.f }, { 10.f, 1.f, 1.f, 255.f } };
            for (int a = 0; a < 2; a++) for (int b = 0; b < 4; b++) if (!(r.v[a][b] >= 0 && r.v[a][b] <= hi[a][b])) r.v[a][b] = 0;   /* a damaged file can't upset the renderers */
            if (k < (u32)MAX_NEON) neon.push_back({ k, r });
        }
    }
    std::vector<SkinP> skins; size_t skinPx = 0;
    if (v5) {
        u32 nb = g32(); if (nb > (u32)nd.balloons.size() || p + nb * 16 > f.size()) { err = "truncated ggpaint file"; return false; }
        for (u32 i = 0; i < nb; i++) {
            u32 k = g32(), rb = g32(), hw = g32(), hh = g32(); SkinP s = std::make_shared<BalloonSkin>(); memcpy(&s->r, &rb, 4);
            if (k >= nd.balloons.size() || !(s->r > 0 && s->r < 1e5f) || !hw || !hh || hw > 8192 || hh > 8192) { err = "corrupt ggpaint data"; return false; }
            s->hw = (int)hw; s->hh = (int)hh; skinPx += (size_t)4 * hw * hh; nd.balloons[k].skin = s; skins.push_back(s);
        }
    }
    nd.gen = nd.balloons.empty() ? 0 : 1; nd.genUsed = true; u32 om[2] = { 0, 0 }; size_t nov = 0;
    if (v6) {
        auto gen = [&]() { return (u32)tclamp((int)tmin(g32(), (u32)MAX_GEN), 1, (int)MAX_GEN); };
        nd.gen = gen(); for (auto& b : nd.balloons) b.born = tmin(gen(), nd.gen);
        om[0] = g32(); om[1] = g32(); for (int i = 0; i < n; i++) if (om[i >> 5] >> (i & 31) & 1) nov++;
    }
    if (p >= f.size()) { err = "truncated ggpaint file"; return false; }
    std::vector<u8> raw; raw.reserve((size_t)w * h * 8 * n);
    if (!zinflate(&f[p], f.size() - p, raw) || raw.size() < (size_t)w * h * 8 * n + skinPx * 8 + nov * w * h * 4) { err = "corrupt ggpaint data"; return false; }
    size_t o = 0, N = (size_t)w * h;
    for (auto& L : nd.layers) {
        L->col.resize(N); L->fx.resize(N);
        memcpy(L->col.data(), &raw[o], N * 4); o += N * 4; memcpy(L->fx.data(), &raw[o], N * 4); o += N * 4;
        L->gpuDirty = mkRect(0, 0, w, h);
    }
    for (auto& s : skins) {
        size_t m = (size_t)4 * s->hw * s->hh; s->col.resize(m); s->fx.resize(m);
        memcpy(s->col.data(), &raw[o], m * 4); o += m * 4; memcpy(s->fx.data(), &raw[o], m * 4); o += m * 4;
    }
    for (int i = 0; i < n; i++) if (om[i >> 5] >> (i & 31) & 1) { auto& L = *nd.layers[i]; L.ov.resize(N); memcpy(L.ov.data(), &raw[o], N * 4); o += N * 4; }
    if (!neon.empty()) {   // its neon paints join the table; the pixels learn their new numbers
        u32 to[MAX_NEON] = {}; for (auto& k : neon) to[k.first] = (u32)neonRecAdd(k.second);
        for (auto& L : nd.layers) for (u32& v : L->fx) if ((v & 255) == FX_NEON2) v = (v & ~(255u << 14)) | to[neonIdx(v)] << 14;
    }
    nd.active = tclamp(act, 0, n - 1);
    d = nd; return true;
}

// load any supported file into a document (single images become one "Background" layer)
static bool loadImageFile(const std::string& path, Doc& d, std::string& err) {
    std::vector<u8> f; if (!readFile(path, f)) { err = "could not read the file"; return false; }
    if (f.size() >= 8 && !memcmp(f.data(), "GGPAINT", 7)) {   // any version (this missed GGPAINT3, so pictures with balloons wouldn't open)
        if (!ggpDecode(f, d, err)) return false; d.path = path; return true; }
    std::vector<u32> px; int w = 0, h = 0;
    bool ok = (f.size() > 8 && f[0] == 137 && f[1] == 'P') ? pngDecode(f, px, w, h, err) : (f.size() > 2 && f[0] == 'B' && f[1] == 'M') ? bmpDecode(f, px, w, h, err) : (err = "unknown file type (ggpaint reads PNG, BMP and .ggp)", false);
    if (!ok) return false;
    d = Doc(); d.w = w; d.h = h; LayerP L = std::make_shared<Layer>(); L->name = "Background"; L->col = px; L->fx.assign(px.size(), 0); L->gpuDirty = mkRect(0, 0, w, h);
    d.layers.push_back(L); d.active = 0; d.path = path;
    return true;
}
// ---------------------------------------------------------------- GIF (looping animation) ----------------------------------------------------------------
// One full shader loop (FX_LOOP seconds) at g_gifFps. Shared palette (median cut over every frame), a 4x4 ordered
// dither that stays put from frame to frame, and each frame after the first only stores the rectangle that changed.
// frame rate picked in the save dialog: 12, 24 or 60 -> 48, 96 or 240 frames per loop (all multiples of 12)
static int g_gifFps = 12;
static int gifFrames(int fps) { return (int)(FX_LOOP * fps + 0.5); }
// GIF delays are whole hundredths of a second. 12 and 24 fps get exact timing by mixing lengths (8,8,9 / 4,4,4,4,4,5);
// at 60 fps the exact pattern would need 1/100 s frames, which browsers slow down to 1/10 s, so every frame gets
// 2/100 s instead: it plays at 50 fps (one loop takes 4.8 s) and is still seamless.
static int gifDelay(int fps, int i) {
    int d = (int)lround((i + 1) * 100.0 / fps) - (int)lround(i * 100.0 / fps);
    return tmax(2, d);
}
static bool docAnimated(const Doc& d) {
    if (!d.balloons.empty()) return true;   // balloons bob
    for (auto& L : d.layers) if (L->visible && L->opacity > 0) for (u32 f : L->fx) if ((f & 255) && (f & 255) != FX_OVER) return true;
    return false;
}
struct GifLzw {
    std::vector<u8>& out; std::vector<u8> block; u32 acc = 0; int nb = 0;
    explicit GifLzw(std::vector<u8>& o) : out(o) {}
    void bits(int code, int size) { acc |= (u32)code << nb; nb += size; while (nb >= 8) { byte((u8)acc); acc >>= 8; nb -= 8; } }
    void byte(u8 b) { block.push_back(b); if (block.size() == 255) flush(); }
    // write a code, then widen the codes once the table has reached the current width (same order as giflib)
    void out1(int code, int& size, int avail) { bits(code, size); if (avail >= (1 << size) && size < 12) size++; }
    void flush() { if (block.empty()) return; out.push_back((u8)block.size()); out.insert(out.end(), block.begin(), block.end()); block.clear(); }
    void encode(const std::vector<u8>& px) {
        const int MIN = 8, CLEAR = 256, EOI = 257;
        out.push_back(MIN);
        std::vector<int16_t> next((size_t)4096 * 256, -1);
        int size = MIN + 1, avail = EOI + 1;
        bits(CLEAR, size);
        if (px.empty()) { bits(EOI, size); }
        else {
            int cur = px[0];
            for (size_t i = 1; i < px.size(); i++) {
                int c = px[i], nx = next[(size_t)cur * 256 + c];
                if (nx >= 0) { cur = nx; continue; }
                out1(cur, size, avail);
                if (avail < 4095) next[(size_t)cur * 256 + c] = (int16_t)avail++;
                else { bits(CLEAR, size); std::fill(next.begin(), next.end(), (int16_t)-1); size = MIN + 1; avail = EOI + 1; }
                cur = c;
            }
            out1(cur, size, avail); bits(EOI, size);
        }
        if (nb > 0) { byte((u8)acc); acc = 0; nb = 0; }
        flush(); out.push_back(0);
    }
};
// ---------------------------------------------------------------- dithering (style for PNG / BMP / GIF saves) ----------------------------------------------------------------
// Picked in the Save As dialog: a pattern (error diffusion, ordered, halftone, lines, noise), a palette (adaptive or
// a fixed look), a pixel size (dither in chunky blocks) and a strength. "Off" saves exactly as before.
struct DitherSet { int mode = 0, pal = 0, pix = 1, str = 100; u32 c1 = 0xFF000000, c2 = 0xFFFFFFFF; };
static DitherSet g_dith;
static const char* const DITHER_NAMES[] = { "Off", "None (posterize)", "Floyd-Steinberg", "Atkinson", "Jarvis-Judice-Ninke", "Stucki", "Burkes",
    "Sierra", "Sierra Lite", "Bayer 2x2", "Bayer 4x4", "Bayer 8x8", "Halftone dots", "Diagonal lines", "Scanlines", "Crosshatch", "Blue noise", "White noise" };
static const int DITHER_N = (int)(sizeof(DITHER_NAMES) / sizeof(DITHER_NAMES[0]));
struct DitherPal { const char* name; int adaptive; std::vector<u32> cols; };
static const std::vector<DitherPal>& ditherPals() {
    static std::vector<DitherPal> P;
    if (!P.empty()) return P;
    P = { { "Adaptive 256", 255, {} }, { "Adaptive 64", 64, {} }, { "Adaptive 16", 16, {} }, { "Adaptive 8", 8, {} }, { "Adaptive 4", 4, {} }, { "Adaptive 2", 2, {} },
        { "Black and white", 0, { 0x000000, 0xFFFFFF } }, { "Your two colors", 0, {} },
        { "Grays 4", 0, { 0x000000, 0x555555, 0xAAAAAA, 0xFFFFFF } }, { "Grays 16", 0, {} },
        { "Handheld green", 0, { 0x0F380F, 0x306230, 0x8BAC0F, 0x9BBC0F } },
        { "CGA cyan + magenta", 0, { 0x000000, 0x55FFFF, 0xFF55FF, 0xFFFFFF } }, { "CGA red + green", 0, { 0x000000, 0x55FF55, 0xFF5555, 0xFFFF55 } },
        { "16-color PC", 0, { 0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA, 0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF } },
        { "RGB 8", 0, {} }, { "Web safe 216", 0, {} },
        { "Sepia 8", 0, { 0x1E120A, 0x3C2614, 0x5E3E22, 0x7E5832, 0x9E7448, 0xBE9466, 0xDAB88C, 0xF4E2C2 } },
        { "Newsprint", 0, { 0x161412, 0xF2EAD3 } }, { "Blueprint", 0, { 0x0E2A6B, 0xE8F0FF } },
        { "Neon night", 0, { 0x0B0420, 0x7B2CBF, 0xFF2E97, 0x2DE2E6, 0xF6F740, 0xFFFFFF } },
        { "Sunset", 0, { 0x1A0A2E, 0x5B1A5E, 0xB8336A, 0xF26A4F, 0xFFB35C, 0xFFF1C1 } },
        { "Risograph", 0, { 0x1A1A1A, 0x0078BF, 0xFF48B0, 0xFFE800, 0xF7F3E8 } },
        { "Terminal green", 0, { 0x000000, 0x003B00, 0x008F11, 0x00FF41 } } };
    for (auto& p : P) {
        if (!strcmp(p.name, "Grays 16")) for (int i = 0; i < 16; i++) p.cols.push_back((u32)(i * 17) * 0x010101u);
        if (!strcmp(p.name, "RGB 8")) for (int i = 0; i < 8; i++) p.cols.push_back((i & 4 ? 0xFF0000u : 0) | (i & 2 ? 0xFF00u : 0) | (i & 1 ? 0xFFu : 0));
        if (!strcmp(p.name, "Web safe 216")) for (int r = 0; r < 6; r++) for (int g = 0; g < 6; g++) for (int b = 0; b < 6; b++) p.cols.push_back((u32)(r * 51) << 16 | (u32)(g * 51) << 8 | (u32)(b * 51));
    }
    return P;
}
static const int PIX_OPTS[6] = { 1, 2, 3, 4, 6, 8 }, STR_OPTS[4] = { 25, 50, 75, 100 };
static std::string ditherLabel(const DitherSet& s) { return s.mode == 0 ? std::string("no dither") : fmt("%s, %s, %dpx, %d%%", DITHER_NAMES[s.mode], ditherPals()[s.pal].name, s.pix, s.str); }
struct HistBin { u32 n = 0; u64 r = 0, g = 0, b = 0; };
// median cut over a 15-bit histogram into at most maxCols colours
static int medianCut(const std::vector<HistBin>& hist, int maxCols, u8 pal[256][3]) {
    std::vector<int> used; for (int i = 0; i < 32768; i++) if (hist[i].n) used.push_back(i);
    std::vector<std::vector<int>> boxes; if (!used.empty()) boxes.push_back(used);
    auto chan = [](int bin, int ch) { return ch == 0 ? bin >> 10 : ch == 1 ? (bin >> 5) & 31 : bin & 31; };
    while ((int)boxes.size() < maxCols) {
        int best = -1, bestCh = 0; double bestScore = 0;
        for (int i = 0; i < (int)boxes.size(); i++) {
            if (boxes[i].size() < 2) continue;
            u64 pop = 0; for (int b : boxes[i]) pop += hist[b].n;
            for (int ch = 0; ch < 3; ch++) {
                int lo = 31, hi = 0; for (int b : boxes[i]) { int v = chan(b, ch); lo = tmin(lo, v); hi = tmax(hi, v); }
                double s = (hi - lo) * sqrt((double)pop); if (s > bestScore) { bestScore = s; best = i; bestCh = ch; }
            }
        }
        if (best < 0) break;
        std::vector<int>& bx = boxes[best];
        std::sort(bx.begin(), bx.end(), [&](int a, int b) { return chan(a, bestCh) < chan(b, bestCh); });
        u64 pop = 0; for (int b : bx) pop += hist[b].n;
        u64 acc = 0; size_t cut = 1;
        for (size_t k = 0; k < bx.size() - 1; k++) { acc += hist[bx[k]].n; if (acc * 2 >= pop) { cut = k + 1; break; } cut = k + 1; }
        std::vector<int> hiPart(bx.begin() + cut, bx.end()); bx.resize(cut); boxes.push_back(hiPart);
    }
    for (size_t i = 0; i < boxes.size(); i++) {
        u64 n = 0, r = 0, g = 0, b = 0; for (int k : boxes[i]) { n += hist[k].n; r += hist[k].r; g += hist[k].g; b += hist[k].b; }
        if (n) { pal[i][0] = (u8)(r / n); pal[i][1] = (u8)(g / n); pal[i][2] = (u8)(b / n); }
    }
    return tmax(1, (int)boxes.size());
}
static void histAdd(std::vector<HistBin>& hist, const u32* px, size_t n, bool* anyClear) {
    for (size_t i = 0; i < n; i++) { const u32 c = px[i];
        if (CA(c) < 128) { if (anyClear) *anyClear = true; continue; }
        HistBin& b = hist[(CR(c) >> 3) << 10 | (CG(c) >> 3) << 5 | (CB(c) >> 3)]; b.n++; b.r += CR(c); b.g += CG(c); b.b += CB(c);
    }
}
// the palette a dither setting uses (adaptive ones come from the histogram of what's being saved)
static int ditherPalette(const DitherSet& s, const std::vector<HistBin>& hist, u8 pal[256][3]) {
    const DitherPal& P = ditherPals()[tclamp(s.pal, 0, (int)ditherPals().size() - 1)];
    if (P.adaptive) return medianCut(hist, P.adaptive, pal);
    std::vector<u32> c = P.cols;   // written as 0xRRGGBB
    if (c.empty()) c = { (u32)CR(s.c1) << 16 | (u32)CG(s.c1) << 8 | CB(s.c1), (u32)CR(s.c2) << 16 | (u32)CG(s.c2) << 8 | CB(s.c2) };
    for (size_t i = 0; i < c.size(); i++) { pal[i][0] = (u8)(c[i] >> 16); pal[i][1] = (u8)(c[i] >> 8); pal[i][2] = (u8)c[i]; }
    return (int)c.size();
}
// ordered threshold in [0,1) for the patterned modes
static float ditherThreshold(int mode, int x, int y) {
    auto tri = [](float v) { v -= floorf(v); return fabsf(v * 2.f - 1.f); };
    switch (mode) {
    case 9: { static const int M[4] = { 0, 2, 3, 1 }; return (M[(y & 1) * 2 + (x & 1)] + 0.5f) / 4.f; }
    case 10: { static const int M[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return (M[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.f; }
    case 11: {   // 8x8 from bit-interleaving
        int v = 0, xx = x & 7, yy = y & 7, xy = xx ^ yy;
        for (int b = 2; b >= 0; b--) v = v << 2 | ((xy >> b) & 1) << 1 | ((yy >> b) & 1);
        return (v + 0.5f) / 64.f;
    }
    case 12: {   // halftone: dots on a 45 degree grid, ink grows from the middle of each cell
        float u = (x + y) / 8.f, v = (x - y) / 8.f; u -= floorf(u) + 0.5f; v -= floorf(v) + 0.5f;
        return tclamp(sqrtf(u * u + v * v) * 1.41421f, 0.f, 0.999f);
    }
    case 13: return tclamp(tri((x + y) / 6.f), 0.f, 0.999f);
    case 14: return tclamp(tri(y / 4.f), 0.f, 0.999f);
    case 15: return tclamp(fmaxf(tri((x + y) / 6.f), tri((x - y) / 6.f)), 0.f, 0.999f);
    case 16: { float f = 0.06711056f * x + 0.00583715f * y; f -= floorf(f); f *= 52.9829189f; return f - floorf(f); }
    case 17: { u32 h = (u32)x * 374761393u + (u32)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xFFFF) / 65536.f; }
    }
    return 0.5f;
}
// dither an image to palette indices (255 = see-through)
static void ditherIndices(const std::vector<u32>& src, int W, int H, const DitherSet& s, const u8 pal[256][3], int ncol, std::vector<u8>& idx) {
    int p = tmax(1, s.pix), sw = (W + p - 1) / p, sh = (H + p - 1) / p;
    std::vector<float> img((size_t)sw * sh * 3); std::vector<u8> clear((size_t)sw * sh);
    for (int by = 0; by < sh; by++) for (int bx = 0; bx < sw; bx++) {   // average each block (a pixel size of 1 is just a copy)
        float r = 0, g = 0, b = 0, a = 0; int n = 0;
        for (int y = by * p; y < tmin(H, by * p + p); y++) for (int x = bx * p; x < tmin(W, bx * p + p); x++) {
            u32 c = src[(size_t)y * W + x]; float al = CA(c) / 255.f; r += CR(c) * al; g += CG(c) * al; b += CB(c) * al; a += al; n++;
        }
        size_t k = (size_t)by * sw + bx; clear[k] = a * 2 < n;
        if (a > 0) { img[k * 3] = r / a; img[k * 3 + 1] = g / a; img[k * 3 + 2] = b / a; }
    }
    std::vector<int16_t> lut(262144, -1);
    auto nearest = [&](float rf, float gf, float bf) -> int {
        int r = tclamp((int)lroundf(rf), 0, 255), g = tclamp((int)lroundf(gf), 0, 255), b = tclamp((int)lroundf(bf), 0, 255);
        int16_t& l = lut[(r >> 2) << 12 | (g >> 2) << 6 | (b >> 2)]; if (l >= 0) return l;
        int bi = 0, bd = INT32_MAX;
        for (int i = 0; i < ncol; i++) { int dr = r - pal[i][0], dg = g - pal[i][1], db = b - pal[i][2], dd = dr * dr * 3 + dg * dg * 4 + db * db * 2; if (dd < bd) { bd = dd; bi = i; } }
        return l = (int16_t)bi;
    };
    float str = s.str / 100.f;
    std::vector<u8> small((size_t)sw * sh, 255);
    if (s.mode >= 2 && s.mode <= 8) {   // error diffusion, serpentine
        struct Tap { int dx, dy; float w; };
        static const std::vector<Tap> K[7] = {
            { { 1, 0, 7 }, { -1, 1, 3 }, { 0, 1, 5 }, { 1, 1, 1 } },
            { { 1, 0, 1 }, { 2, 0, 1 }, { -1, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 0, 2, 1 } },
            { { 1, 0, 7 }, { 2, 0, 5 }, { -2, 1, 3 }, { -1, 1, 5 }, { 0, 1, 7 }, { 1, 1, 5 }, { 2, 1, 3 }, { -2, 2, 1 }, { -1, 2, 3 }, { 0, 2, 5 }, { 1, 2, 3 }, { 2, 2, 1 } },
            { { 1, 0, 8 }, { 2, 0, 4 }, { -2, 1, 2 }, { -1, 1, 4 }, { 0, 1, 8 }, { 1, 1, 4 }, { 2, 1, 2 }, { -2, 2, 1 }, { -1, 2, 2 }, { 0, 2, 4 }, { 1, 2, 2 }, { 2, 2, 1 } },
            { { 1, 0, 8 }, { 2, 0, 4 }, { -2, 1, 2 }, { -1, 1, 4 }, { 0, 1, 8 }, { 1, 1, 4 }, { 2, 1, 2 } },
            { { 1, 0, 5 }, { 2, 0, 3 }, { -2, 1, 2 }, { -1, 1, 4 }, { 0, 1, 5 }, { 1, 1, 4 }, { 2, 1, 2 }, { -1, 2, 2 }, { 0, 2, 3 }, { 1, 2, 2 } },
            { { 1, 0, 2 }, { -1, 1, 1 }, { 0, 1, 1 } } };
        static const float DIV[7] = { 16, 8, 48, 42, 32, 32, 4 };   // Atkinson spreads only 6/8 on purpose
        const std::vector<Tap>& T = K[s.mode - 2]; float dv = DIV[s.mode - 2];
        for (int y = 0; y < sh; y++) {
            bool rev = y & 1;
            for (int i = 0; i < sw; i++) {
                int x = rev ? sw - 1 - i : i; size_t k = (size_t)y * sw + x; if (clear[k]) continue;
                float r = img[k * 3], g = img[k * 3 + 1], b = img[k * 3 + 2];
                int c = nearest(r, g, b); small[k] = (u8)c;
                float er = (r - pal[c][0]) * str, eg = (g - pal[c][1]) * str, eb = (b - pal[c][2]) * str;
                for (const Tap& t : T) {
                    int xx = x + (rev ? -t.dx : t.dx), yy = y + t.dy; if (xx < 0 || xx >= sw || yy >= sh) continue;
                    size_t q = (size_t)yy * sw + xx; float w = t.w / dv;
                    img[q * 3] = tclamp(img[q * 3] + er * w, -64.f, 320.f); img[q * 3 + 1] = tclamp(img[q * 3 + 1] + eg * w, -64.f, 320.f); img[q * 3 + 2] = tclamp(img[q * 3 + 2] + eb * w, -64.f, 320.f);
                }
            }
        }
    } else {   // posterize or a threshold pattern, spread to about the gap between palette colours
        double nn = 0; for (int i = 0; i < ncol; i++) { int bd = INT32_MAX; for (int j = 0; j < ncol; j++) if (j != i) { int dr = pal[i][0] - pal[j][0], dg = pal[i][1] - pal[j][1], db = pal[i][2] - pal[j][2]; bd = tmin(bd, dr * dr + dg * dg + db * db); } if (bd != INT32_MAX) nn += sqrt((double)bd); }
        float spread = s.mode == 1 ? 0.f : tmin(255.f, (float)(nn / tmax(1, ncol) / 1.732 * 1.25)) * str;
        for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) {
            size_t k = (size_t)y * sw + x; if (clear[k]) continue;
            float o = (ditherThreshold(s.mode, x, y) - 0.5f) * spread;
            small[k] = (u8)nearest(img[k * 3] + o, img[k * 3 + 1] + o, img[k * 3 + 2] + o);
        }
    }
    idx.resize((size_t)W * H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) idx[(size_t)y * W + x] = small[(size_t)(y / p) * sw + x / p];
}
// dither a flat image in place (PNG / BMP saves, and the save dialog's preview)
static void ditherFlat(std::vector<u32>& px, int W, int H, const DitherSet& s) {
    if (!s.mode) return;
    std::vector<HistBin> hist(32768); histAdd(hist, px.data(), px.size(), nullptr);
    u8 pal[256][3] = {}; int n = ditherPalette(s, hist, pal);
    std::vector<u8> idx; ditherIndices(px, W, H, s, pal, n, idx);
    for (size_t i = 0; i < px.size(); i++) px[i] = idx[i] == 255 ? 0u : RGBA(pal[idx[i]][0], pal[idx[i]][1], pal[idx[i]][2], 255);
}
static void gifEncode(const Doc& d, std::vector<u8>& out, float tStill, int fps) {
    int W = d.w, H = d.h; size_t N = (size_t)W * H;
    int nf = docAnimated(d) ? gifFrames(fps) : 1;
    // frames are kept in memory when they fit (~400 MB); otherwise (60 fps on a big canvas) they are rendered twice
    bool keep = (double)nf * N * 4 <= 400e6;
    std::vector<std::vector<u32>> fr(keep ? nf : 1);
    auto render = [&](int i, std::vector<u32>& dst) { flatten(d, dst, nf > 1 ? (float)i / fps : tStill); };
    // 15-bit histogram with real colour sums, over every frame (each core counts its share, then they're added up)
    const int PARTS = 10; std::vector<std::vector<HistBin>> part(PARTS, std::vector<HistBin>(32768)); std::vector<int> clear(PARTS, 0);
    for (int i = 0; i < nf; i++) {
        std::vector<u32>& F = fr[keep ? i : 0]; render(i, F);
        parJobs(PARTS, [&](int k) { bool c = false; histAdd(part[k], F.data() + N * k / PARTS, N * (k + 1) / PARTS - N * k / PARTS, &c); if (c) clear[k] = 1; });
    }
    std::vector<HistBin> hist(32768); bool anyClear = false;
    for (int k = 0; k < PARTS; k++) { if (clear[k]) anyClear = true; for (int i = 0; i < 32768; i++) { hist[i].n += part[k][i].n; hist[i].r += part[k][i].r; hist[i].g += part[k][i].g; hist[i].b += part[k][i].b; } }
    part.clear();
    const int TRANS = 255;   // index 255 is "transparent / unchanged"
    u8 pal[256][3] = {};
    const bool dith = g_dith.mode != 0;
    int ncol = dith ? ditherPalette(g_dith, hist, pal) : medianCut(hist, 255, pal);
    std::vector<int16_t> lut(32768, -1);
    auto nearest = [&](int bin) -> int {
        int16_t& l = lut[bin]; if (l >= 0) return l;
        int r = (bin >> 10) * 255 / 31, g = ((bin >> 5) & 31) * 255 / 31, b = (bin & 31) * 255 / 31, bi = 0, bd = INT32_MAX;
        for (int i = 0; i < ncol; i++) { int dr = r - pal[i][0], dg = g - pal[i][1], db = b - pal[i][2], dd = dr * dr * 3 + dg * dg * 4 + db * db * 2; if (dd < bd) { bd = dd; bi = i; } }
        return l = (int16_t)bi;
    };
    if (!dith) parJobs(32, [&](int k) { for (int i = k * 1024; i < (k + 1) * 1024; i++) nearest(i); });   // all of it now: the frames below are done side by side
    static const int BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    auto index = [&](u32 c, int x, int y) -> int {
        if (CA(c) < 128) return TRANS;
        int o = BAYER[(y & 3) * 4 + (x & 3)] / 2 - 4;   // -4..+3: one 5-bit step of spread
        int r = tclamp((int)CR(c) + o, 0, 255), g = tclamp((int)CG(c) + o, 0, 255), b = tclamp((int)CB(c) + o, 0, 255);
        return nearest((r >> 3) << 10 | (g >> 3) << 5 | (b >> 3));
    };
    // header, global palette, loop forever
    auto w16to = [](std::vector<u8>& o, int v) { o.push_back((u8)(v & 255)); o.push_back((u8)(v >> 8)); };
    auto w16 = [&](int v) { w16to(out, v); };
    const char* sig = "GIF89a"; out.insert(out.end(), sig, sig + 6);
    w16(W); w16(H); out.push_back(0xF7); out.push_back(0); out.push_back(0);
    for (int i = 0; i < 256; i++) for (int k = 0; k < 3; k++) out.push_back(pal[i][k]);
    if (nf > 1) { const u8 ne[19] = { 0x21, 0xFF, 11, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0 }; out.insert(out.end(), ne, ne + 19); }
    // see-through pixels in an animation (grass gaps, holes) can't be cleared by drawing over the last frame, so
    // then every frame is whole and is wiped away before the next one (disposal 2) instead of being kept
    const bool whole = anyClear && nf > 1;
    // ten frames at a time, one per core: first all their colours, then what changed since the frame before and the packing
    const int BATCH = tmin(nf, 10); if (!keep) fr.resize(BATCH);
    std::vector<std::vector<u8>> idx(BATCH + 1), packed(BATCH);   // idx[0] = the last frame of the batch before
    for (int f0 = 0; f0 < nf; f0 += BATCH) {
      const int nb = tmin(BATCH, nf - f0);
      if (!keep) for (int i = 0; i < nb; i++) if (nf > 1) render(f0 + i, fr[i]);   // a lone frame is still there from the counting
      parJobs(nb, [&](int i) {
        std::vector<u32>& F = fr[keep ? f0 + i : i]; std::vector<u8>& cur = idx[i + 1]; cur.resize(N);
        if (dith) ditherIndices(F, W, H, g_dith, pal, ncol, cur);
        else for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) cur[(size_t)y * W + x] = (u8)index(F[(size_t)y * W + x], x, y);
        if (keep) std::vector<u32>().swap(F);   // done with it
      });
      parJobs(nb, [&](int i) {
        const int f = f0 + i; const std::vector<u8>&prev = idx[i], &cur = idx[i + 1]; std::vector<u8>& out = packed[i]; out.clear();
        auto w16 = [&](int v) { w16to(out, v); };
        int x0 = 0, y0 = 0, x1 = W, y1 = H;
        if (f > 0 && !whole) {   // only the rectangle that changed since the last frame
            x0 = W; y0 = H; x1 = 0; y1 = 0;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (cur[(size_t)y * W + x] != prev[(size_t)y * W + x]) { x0 = tmin(x0, x); y0 = tmin(y0, y); x1 = tmax(x1, x + 1); y1 = tmax(y1, y + 1); }
            if (x1 <= x0) { x0 = y0 = 0; x1 = y1 = 1; }
        }
        int delay = nf > 1 ? gifDelay(fps, f) : 0;
        const u8 gce[8] = { 0x21, 0xF9, 4, (u8)((whole ? 2 : 1) << 2 | 1), (u8)(delay & 255), (u8)(delay >> 8), (u8)TRANS, 0 };   // keep (or wipe) the frame, 255 = see-through
        out.insert(out.end(), gce, gce + 8);
        out.push_back(0x2C); w16(x0); w16(y0); w16(x1 - x0); w16(y1 - y0); out.push_back(0);
        std::vector<u8> px; px.reserve((size_t)(x1 - x0) * (y1 - y0));
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
            size_t k = (size_t)y * W + x; px.push_back(f > 0 && !whole && cur[k] == prev[k] ? (u8)TRANS : cur[k]);
        }
        GifLzw(out).encode(px);
      });
      for (int i = 0; i < nb; i++) out.insert(out.end(), packed[i].begin(), packed[i].end());
      idx[0].swap(idx[nb]);
    }
    out.push_back(0x3B);
}

// save by extension; png / bmp bake the shader paints as they look at time t; gif saves one whole shader loop
static bool saveImageFile(const std::string& path, const Doc& d, float t, std::string& err) {
    std::string e = fileExt(path); std::vector<u8> out;
    if (e == "ggp") ggpEncode(d, out);
    else if (e == "gif") gifEncode(d, out, t, g_gifFps);
    else {
        std::vector<u32> flat; flatten(d, flat, t);
        ditherFlat(flat, d.w, d.h, g_dith);
        if (e == "bmp") bmpEncode(flat.data(), d.w, d.h, out); else pngEncode(flat.data(), d.w, d.h, out);
    }
    if (!writeFileSafe(path, out)) { err = "could not write the file"; return false; }
    return true;
}
