// png.h - files packed into the exe, a PNG reader for them, and a PNG writer for screenshots.
#pragma once
#include "base.h"
#include <windows.h>

struct Blob { const u8* p; size_t n; };
static Blob resBlob(const char* name) { HRSRC r = FindResourceA(0, name, MAKEINTRESOURCEA(10)); if (!r) fatal("Missing resource %s", name); Blob b = { (const u8*)LockResource(LoadResource(0, r)), SizeofResource(0, r) }; return b; }

struct Inflate {
    const u8* p; size_t n, pos = 0; u64 bit = 0; int nb = 0; std::vector<u8> out; struct Huff { u16 cnt[16], sym[320]; u16 fast[1024]; };
    void fill() { while (nb <= 48) { bit |= (u64)(pos < n ? p[pos] : 0) << nb; pos++; nb += 8; } }
    int bits(int k) { if (!k) return 0; fill(); int v = (int)(bit & ((1u << k) - 1)); bit >>= k; nb -= k; return v; }
    static void build(Huff& h, const u8* l, int m) {
        memset(&h, 0, sizeof h); for (int i = 0; i < m; i++) h.cnt[l[i]]++; h.cnt[0] = 0; u16 o[17] = {}, code[17] = {}; int c = 0; for (int i = 1; i < 16; i++) { o[i + 1] = o[i] + h.cnt[i]; code[i] = (u16)c; c = (c + h.cnt[i]) << 1; }
        for (int i = 0; i < m; i++) if (l[i]) { h.sym[o[l[i]]++] = (u16)i; int cd = code[l[i]]++; if (l[i] <= 10) { int rv = 0; for (int k = 0; k < l[i]; k++) rv |= (cd >> k & 1) << (l[i] - 1 - k); for (; rv < 1024; rv += 1 << l[i]) h.fast[rv] = (u16)(i | l[i] << 10); } }
    }
    int sym(const Huff& h) { fill(); const u16 q = h.fast[bit & 1023]; if (q) { const int l = q >> 10; bit >>= l; nb -= l; return q & 1023; } int code = 0, first = 0, idx = 0; for (int i = 1; i < 16; i++) { code |= (int)(bit & 1); bit >>= 1; nb--; int c = h.cnt[i]; if (code - c < first) return h.sym[idx + code - first]; idx += c; first = (first + c) << 1; code <<= 1; } return -1; }
    bool run() {
        static const u16 LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
        static const u8 LE[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DE_[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 }, OR[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
        for (;;) {
            if (pos > n + 16) return false; int last = bits(1), ty = bits(2);
            if (ty == 0) { bits(nb & 7); int l = bits(16); bits(16); while (l-- > 0) out.push_back((u8)bits(8)); }
            else if (ty < 3) {
                Huff a, b; u8 l[320] = {}; if (ty == 1) { for (int i = 0; i < 288; i++) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; build(a, l, 288); for (int i = 0; i < 30; i++) l[i] = 5; build(b, l, 30); }
                else { int hl = bits(5) + 257, hd = bits(5) + 1, hc = bits(4) + 4; u8 c[19] = {}; for (int i = 0; i < hc; i++) c[OR[i]] = (u8)bits(3); build(a, c, 19); int i = 0; while (i < hl + hd) { int s = sym(a); if (s < 0) return false; if (s < 16) l[i++] = (u8)s; else { int v = 0, r; if (s == 16) { v = i ? l[i - 1] : 0; r = 3 + bits(2); } else if (s == 17) r = 3 + bits(3); else r = 11 + bits(7); while (r-- && i < 320) l[i++] = (u8)v; } } build(a, l, hl); build(b, l + hl, hd); }
                for (;;) { int s = sym(a); if (s < 0 || pos > n + 16) return false; if (s < 256) out.push_back((u8)s); else if (s == 256) break; else { s -= 257; if (s > 28) return false; int le = LB[s] + bits(LE[s]); int d = sym(b); if (d < 0 || d > 29) return false; size_t ds = DB[d] + bits(DE_[d]); if (ds > out.size()) return false; size_t f = out.size() - ds; for (int k = 0; k < le; k++) out.push_back(out[f + k]); } }
            } else return false;
            if (last) return true;
        }
    }
};
static std::vector<u8> readPng(Blob b, int& w, int& h) {      // 8 bits, RGB or RGBA. Comes out as RGBA
    std::vector<u8> z, px; size_t i = 8; int ch = 4; auto be = [&](size_t a) { return (u32)b.p[a] << 24 | b.p[a + 1] << 16 | b.p[a + 2] << 8 | b.p[a + 3]; };
    while (i + 12 <= b.n) { u32 l = be(i); const char* t = (const char*)b.p + i + 4; if (!memcmp(t, "IHDR", 4)) { w = be(i + 8); h = be(i + 12); ch = b.p[i + 17] == 6 ? 4 : 3; } if (!memcmp(t, "IDAT", 4)) z.insert(z.end(), b.p + i + 8, b.p + i + 8 + l); i += l + 12; }
    if (z.size() < 6) fatal("Bad picture in the exe"); Inflate f; f.p = z.data() + 2; f.n = z.size() - 2; f.out.reserve((size_t)w * h * ch + h + 300); size_t st = (size_t)w * ch; if (!f.run() || f.out.size() < (st + 1) * h) fatal("Bad picture in the exe"); std::vector<u8> cur(st * h);
    for (int y = 0; y < h; y++) { const u8* s = &f.out[(st + 1) * y]; int ft = *s++; u8* d = &cur[st * y]; const u8* u = y ? d - st : 0; for (size_t x = 0; x < st; x++) { int a = x >= (size_t)ch ? d[x - ch] : 0, B = u ? u[x] : 0, c = u && x >= (size_t)ch ? u[x - ch] : 0, p = 0; if (ft == 1) p = a; if (ft == 2) p = B; if (ft == 3) p = (a + B) / 2; if (ft == 4) { int q = a + B - c, pa = abs(q - a), pb = abs(q - B), pc = abs(q - c); p = pa <= pb && pa <= pc ? a : pb <= pc ? B : c; } d[x] = (u8)(s[x] + p); } }
    px.resize((size_t)w * h * 4); for (size_t k = 0; k < (size_t)w * h; k++) { px[k * 4] = cur[k * ch]; px[k * 4 + 1] = cur[k * ch + 1]; px[k * 4 + 2] = cur[k * ch + 2]; px[k * 4 + 3] = ch == 4 ? cur[k * ch + 3] : 255; } return px;
}
static u32 crc32b(const u8* d, size_t n, u32 c = 0) { static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; } c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; }
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc32b((const u8*)ty, 4); c = crc32b(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}
static std::vector<u8> halve(const std::vector<u8>& s, int w, int h) { const int W = tmax(1, w / 2), H = tmax(1, h / 2); std::vector<u8> d((size_t)W * H * 4); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 4; c++) { const size_t a = ((size_t)y * 2 * w + x * 2) * 4 + c; d[((size_t)y * W + x) * 4 + c] = (u8)((s[a] + s[a + 4] + s[a + (size_t)w * 4] + s[a + (size_t)w * 4 + 4] + 2) / 4); } return d; }
