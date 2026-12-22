#pragma once
// Build-time helpers: PNG in (WIC, part of Windows), PNG out (stored deflate).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;

// pixels are 0xRRGGBB, or 0xFF000000 for see-through
static const u32 CLEAR = 0xFF000000u;
struct Img {
    int w = 0, h = 0; std::vector<u32> px;
    void make(int W, int H, u32 c = CLEAR) { w = W; h = H; px.assign((size_t)W * H, c); }
    u32 at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? CLEAR : px[(size_t)y * w + x]; }
    void set(int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < w && y < h) px[(size_t)y * w + x] = c; }
    void blit(const Img& s, int sx, int sy, int sw, int sh, int dx, int dy) { for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) { u32 c = s.at(sx + x, sy + y); if (c != CLEAR) set(dx + x, dy + y, c); } }
};

static bool loadPNG(const std::string& path, Img& im) {
    static IWICImagingFactory* f = 0;
    if (!f && FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    std::wstring wp(path.begin(), path.end());
    IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0; bool ok = false;
    if (SUCCEEDED(f->CreateDecoderFromFilename(wp.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&c)) &&
        SUCCEEDED(c->Initialize(fr, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
        UINT w, h; c->GetSize(&w, &h); im.w = w; im.h = h; im.px.resize((size_t)w * h);
        ok = SUCCEEDED(c->CopyPixels(0, w * 4, w * h * 4, (BYTE*)im.px.data()));
        for (u32& p : im.px) p = (p >> 24) < 128 ? CLEAR : p & 0xFFFFFF;
    }
    if (c) c->Release(); if (fr) fr->Release(); if (d) d->Release();
    return ok;
}

static u32 g_crcT[256];
static u32 crc(const u8* p, size_t n) {
    if (!g_crcT[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; g_crcT[i] = k; }
    u32 c = ~0u; for (size_t i = 0; i < n; i++) c = g_crcT[(c ^ p[i]) & 255] ^ (c >> 8); return ~c;
}
static void be(std::vector<u8>& v, u32 x) { v.push_back(x >> 24); v.push_back(x >> 16); v.push_back(x >> 8); v.push_back(x); }
static void chunk(FILE* f, const char* t, const std::vector<u8>& d) { std::vector<u8> b; be(b, (u32)d.size()); b.insert(b.end(), t, t + 4); b.insert(b.end(), d.begin(), d.end()); be(b, crc(b.data() + 4, b.size() - 4)); fwrite(b.data(), 1, b.size(), f); }
// a region of im, scaled by k, over a dark checker; a thin line every `grid` source pixels and a brighter one every 5 * grid
static void savePNG(const std::string& path, const Img& im, int rx, int ry, int rw, int rh, int k, int grid = 0) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    int ow = rw * k, oh = rh * k;
    std::vector<u8> hdr; be(hdr, ow); be(hdr, oh); hdr.push_back(8); hdr.push_back(2); hdr.push_back(0); hdr.push_back(0); hdr.push_back(0); chunk(f, "IHDR", hdr);
    std::vector<u8> raw;
    for (int y = 0; y < oh; y++) {
        raw.push_back(0);
        for (int x = 0; x < ow; x++) {
            int sx = rx + x / k, sy = ry + y / k; u32 c = im.at(sx, sy);
            if (c == CLEAR) c = ((sx / 4 + sy / 4) & 1) ? 0x464650 : 0x32323A;
            if (grid && k >= 2) {
                bool gx = sx % grid == 0 && x % k == 0, gy = sy % grid == 0 && y % k == 0;
                bool bx = sx % (grid * 5) == 0 && x % k == 0, by = sy % (grid * 5) == 0 && y % k == 0;
                if (bx || by) c = 0xFFFF00; else if (gx || gy) c = 0xFF0000;
            }
            raw.push_back(c >> 16); raw.push_back(c >> 8); raw.push_back(c);
        }
    }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size()) { size_t n = std::min<size_t>(65535, raw.size() - pos); bool last = pos + n == raw.size(); z.push_back(last); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; }
    be(z, b << 16 | a); chunk(f, "IDAT", z); chunk(f, "IEND", {}); fclose(f);
}

static std::vector<std::string> listFiles(const std::string& dir, const char* ext) {
    std::vector<std::string> v; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "\\*" + ext).c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) v.push_back(fd.cFileName); } while (FindNextFileA(h, &fd)); FindClose(h); }
    std::sort(v.begin(), v.end()); return v;
}
static std::vector<u8> readAll(const std::string& p) {
    std::vector<u8> v; FILE* f = fopen(p.c_str(), "rb"); if (!f) return v;
    fseek(f, 0, SEEK_END); v.resize(ftell(f)); fseek(f, 0, SEEK_SET); if (!v.empty()) fread(v.data(), 1, v.size(), f); fclose(f); return v;
}

// ---- Windows .fon: an NE file whose resource table holds FNT bitmap fonts ----
struct Glyph { int w = 0; u8 rows[16] = {}; };   // up to 8 pixels wide, bit 7 is the left one
struct FonFont { int h = 0, ascent = 0; Glyph g[256]; };
static bool loadFon(const std::string& path, FonFont& F, bool verbose) {
    std::vector<u8> d = readAll(path); if (d.size() < 64) return false;
    auto r16 = [&](size_t o) { return o + 1 < d.size() ? d[o] | d[o + 1] << 8 : 0; };
    auto r32 = [&](size_t o) { return (u32)r16(o) | (u32)r16(o + 2) << 16; };
    size_t ne = r32(0x3C); if (r16(ne) != 0x454E) return false;
    size_t rt = ne + r16(ne + 0x24); int shift = r16(rt); size_t p = rt + 2;
    while (r16(p)) {
        int type = r16(p), cnt = r16(p + 2); p += 8;
        for (int i = 0; i < cnt; i++, p += 12) {
            if (type != 0x8008) continue;
            size_t o = (size_t)r16(p) << shift;
            int ver = r16(o), pts = r16(o + 68), asc = r16(o + 74), w = r16(o + 86), h = r16(o + 88), first = d[o + 95], last = d[o + 96];
            if (verbose) printf("fnt: version %x, %d pt, ascent %d, width %d, height %d, chars %d-%d\n", ver, pts, asc, w, h, first, last);
            if (h > 16) continue;
            F.h = h; F.ascent = asc;
            size_t ct = o + (ver >= 0x300 ? 148 : 118);
            for (int c = first; c <= last; c++) {
                size_t e = ct + (size_t)(c - first) * (ver >= 0x300 ? 6 : 4);
                int cw = r16(e); size_t bo = o + (ver >= 0x300 ? r32(e + 2) : (u32)r16(e + 2));
                Glyph& g = F.g[c]; g.w = cw;
                for (int y = 0; y < h; y++) g.rows[y] = bo + y < d.size() ? d[bo + y] : 0;
            }
            return true;
        }
    }
    return false;
}
