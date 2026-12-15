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
static void put32(std::vector<u8>& o, u32 v) { o.push_back((u8)v); o.push_back((u8)(v >> 8)); o.push_back((u8)(v >> 16)); o.push_back((u8)(v >> 24)); }
static void ggpEncode(const Doc& d, std::vector<u8>& o) {
    o.clear(); const char* m = "GGPAINT1"; o.insert(o.end(), m, m + 8);
    put32(o, (u32)d.w); put32(o, (u32)d.h); put32(o, (u32)d.layers.size()); put32(o, (u32)d.active);
    std::vector<u8> raw;
    for (auto& l : d.layers) {
        put32(o, (u32)l->name.size()); o.insert(o.end(), l->name.begin(), l->name.end());
        o.push_back(l->visible ? 1 : 0); o.push_back((u8)lroundf(l->opacity * 255));
        raw.insert(raw.end(), (const u8*)l->col.data(), (const u8*)l->col.data() + l->col.size() * 4);
        raw.insert(raw.end(), (const u8*)l->fx.data(), (const u8*)l->fx.data() + l->fx.size() * 4);
    }
    std::vector<u8> z; zdeflate(raw.data(), raw.size(), z);
    o.insert(o.end(), z.begin(), z.end());
}
static bool ggpDecode(const std::vector<u8>& f, Doc& d, std::string& err) {
    if (f.size() < 24 || memcmp(f.data(), "GGPAINT1", 8)) { err = "not a ggpaint file"; return false; }
    size_t p = 8; auto g32 = [&]() -> u32 { if (p + 4 > f.size()) { p = f.size() + 1; return 0; } u32 v = f[p] | f[p + 1] << 8 | f[p + 2] << 16 | (u32)f[p + 3] << 24; p += 4; return v; };
    int w = (int)g32(), h = (int)g32(), n = (int)g32(), act = (int)g32();
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || n <= 0 || n > 64) { err = "bad ggpaint header"; return false; }
    Doc nd; nd.w = w; nd.h = h;
    for (int i = 0; i < n; i++) {
        u32 nl = g32(); if (nl > 1000 || p + nl + 2 > f.size()) { err = "truncated ggpaint file"; return false; }
        LayerP L = std::make_shared<Layer>(); L->name.assign((const char*)&f[p], nl); p += nl; L->visible = f[p++] != 0; L->opacity = f[p++] / 255.f;
        nd.layers.push_back(L);
    }
    std::vector<u8> raw; raw.reserve((size_t)w * h * 8 * n);
    if (!zinflate(&f[p], f.size() - p, raw) || raw.size() < (size_t)w * h * 8 * n) { err = "corrupt ggpaint data"; return false; }
    size_t o = 0, N = (size_t)w * h;
    for (auto& L : nd.layers) {
        L->col.resize(N); L->fx.resize(N);
        memcpy(L->col.data(), &raw[o], N * 4); o += N * 4; memcpy(L->fx.data(), &raw[o], N * 4); o += N * 4;
        L->gpuDirty = mkRect(0, 0, w, h);
    }
    nd.active = tclamp(act, 0, n - 1);
    d = nd; return true;
}

// load any supported file into a document (single images become one "Background" layer)
static bool loadImageFile(const std::string& path, Doc& d, std::string& err) {
    std::vector<u8> f; if (!readFile(path, f)) { err = "could not read the file"; return false; }
    if (f.size() >= 8 && !memcmp(f.data(), "GGPAINT1", 8)) { if (!ggpDecode(f, d, err)) return false; d.path = path; return true; }
    std::vector<u32> px; int w = 0, h = 0;
    bool ok = (f.size() > 8 && f[0] == 137 && f[1] == 'P') ? pngDecode(f, px, w, h, err) : (f.size() > 2 && f[0] == 'B' && f[1] == 'M') ? bmpDecode(f, px, w, h, err) : (err = "unknown file type (ggpaint reads PNG, BMP and .ggp)", false);
    if (!ok) return false;
    d = Doc(); d.w = w; d.h = h; LayerP L = std::make_shared<Layer>(); L->name = "Background"; L->col = px; L->fx.assign(px.size(), 0); L->gpuDirty = mkRect(0, 0, w, h);
    d.layers.push_back(L); d.active = 0; d.path = path;
    return true;
}
// save by extension; png / bmp bake the shader paints as they look at time t
static bool saveImageFile(const std::string& path, const Doc& d, float t, std::string& err) {
    std::string e = fileExt(path); std::vector<u8> out;
    if (e == "ggp") ggpEncode(d, out);
    else {
        std::vector<u32> flat; flatten(d, flat, t);
        if (e == "bmp") bmpEncode(flat.data(), d.w, d.h, out); else pngEncode(flat.data(), d.w, d.h, out);
    }
    if (!writeFileSafe(path, out)) { err = "could not write the file"; return false; }
    return true;
}
