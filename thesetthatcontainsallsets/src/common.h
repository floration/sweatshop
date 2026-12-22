// Shared helpers: maths, noise, images, PNG through WIC, files, threads, "k=v" parsing.
#pragma once
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#undef near
#undef far
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
using std::string;
using std::vector;
typedef uint32_t u32;
typedef uint8_t u8;
typedef uint16_t u16;

enum Con { ARCADE, NES, SNES, N64, WII, PS1, PS2, PS3, PSX, GB, DS, DC, A26, SMS, GEN, GBA, VB, SAT, GCN, XBX, PS4, XB1, NSW, PS5, XSX, SW2, PCC, PCE, PCV, PCD, PCW, PCU, NCON };      // the last six are PCs: CGA, EGA, VGA, DOS shooter, Windows 98, gaming PC
static const char* CON_DIR[NCON] = { "arcade", "nes", "snes", "n64", "wii", "ps1", "ps2", "ps3", "psx", "gameboy", "ds", "dreamcast", "atari2600", "mastersystem", "genesis", "gba", "virtualboy", "saturn", "gamecube", "xbox", "ps4", "xboxone", "switch", "ps5", "xboxseries", "switch2", "pc_cga", "pc_ega", "pc_vga", "pc_dos3d", "pc_win98", "pc_gaming" };
static const char* CON_NAME[NCON] = { "Arcade cabinet", "NES", "SNES", "N64", "Wii", "PS1", "PS2", "PS3", "PSX", "Game Boy", "DS", "Dreamcast", "Atari 2600", "Master System", "Genesis", "GBA", "Virtual Boy", "Saturn", "GameCube", "Xbox", "PS4", "Xbox One", "Switch", "PS5", "Xbox Series X", "Switch 2", "PC CGA", "PC EGA", "PC VGA", "PC DOS 3D", "PC Windows 98", "Gaming PC" };
static bool is2D(int c) { return c == ARCADE || c == NES || c == SNES || c == GB || c == DS || (c >= A26 && c <= VB) || (c >= PCC && c <= PCV); }
static bool mono4(int c) { return c == GB || c == VB; }                       // four shades of one color
static bool modern(int c) { return (c >= PS4 && c <= SW2) || c == PCU; }
static bool wide(int c) { return c == PS3 || modern(c); }                     // 1280 x 720 rooms
static bool pbr(int c) { return modern(c) && c != NSW; }                      // normal map, plus occlusion, roughness and metal packed in one
static bool raytraced(int c) { return c == PS5 || c == XSX || c == SW2 || c == PCU; }    // soft shadows and real reflections
static bool hasMaps(int c) { return c == PS3 || c == XBX || pbr(c); }         // sheets come with a normal map and a second one
static const char* map2(int c) { return pbr(c) ? "_orm" : "_gloss"; }
static bool clut16(int c) { return c == PS1 || c == PSX || c == SAT; }        // 16 colors a texture, unfiltered
static bool crisp(int c) { return clut16(c) || c == PCD; }                    // hard square texels and letters

static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float sat(float x) { return clampf(x, 0, 1); }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static float sstep(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static float fract(float x) { return x - floorf(x); }
static int imod(int a, int n) { a %= n; return a < 0 ? a + n : a; }

static u32 hash3(u32 a, u32 b, u32 c) {
    u32 h = a * 374761393u + b * 668265263u + c * 2147483647u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return h ^ (h >> 15);
}
static float rnd(int a, int b, int c) { return (hash3((u32)a, (u32)b, (u32)c) & 0xFFFFFF) / 16777216.0f; }

// value noise that repeats every n cells over u,v in 0..1
static float pnoise(float u, float v, int n, int seed) {
    float x = u * n, y = v * n; int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto g = [&](int a, int b) { return rnd(imod(a, n), imod(b, n), seed); };
    return mixf(mixf(g(xi, yi), g(xi + 1, yi), fx), mixf(g(xi, yi + 1), g(xi + 1, yi + 1), fx), fy);
}
static float pfbm(float u, float v, int n, int oct, int seed) {
    float s = 0, a = .5f, t = 0;
    for (int i = 0; i < oct; i++) { s += a * pnoise(u, v, n, seed + i * 17); t += a; a *= .5f; n *= 2; }
    return s / t;
}
// repeating voronoi: nearest distance, second distance, id of the nearest cell, vector to it
struct Vor { float d1, d2, id, dx, dy; };
static Vor pvor(float u, float v, int n, int seed, float jit = .8f) {
    float x = u * n, y = v * n; int xi = (int)floorf(x), yi = (int)floorf(y);
    Vor r{ 9, 9, 0, 0, 0 };
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int cx = xi + i, cy = yi + j, wx = imod(cx, n), wy = imod(cy, n);
        float px = cx + .5f + jit * (rnd(wx, wy, seed) - .5f), py = cy + .5f + jit * (rnd(wx, wy, seed + 1) - .5f);
        float dx = px - x, dy = py - y, d = sqrtf(dx * dx + dy * dy);
        if (d < r.d1) { r.d2 = r.d1; r.d1 = d; r.id = rnd(wx, wy, seed + 2); r.dx = dx; r.dy = dy; }
        else if (d < r.d2) r.d2 = d;
    }
    return r;
}
static const int BAYER4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static float bayer(int x, int y) { return (BAYER4[(y & 3) * 4 + (x & 3)] + .5f) / 16 - .5f; }

struct C3 {
    float r, g, b;
    C3 operator+(C3 o) const { return { r + o.r, g + o.g, b + o.b }; }
    C3 operator*(float k) const { return { r * k, g * k, b * k }; }
    C3 operator*(C3 o) const { return { r * o.r, g * o.g, b * o.b }; }
};
static C3 hexc(u32 h) { return { ((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f }; }
static C3 mix3(C3 a, C3 b, float t) { return { mixf(a.r, b.r, t), mixf(a.g, b.g, t), mixf(a.b, b.b, t) }; }
static float luma(C3 c) { return c.r * .3f + c.g * .59f + c.b * .11f; }
static C3 satur(C3 c, float k) { float l = luma(c); return { l + (c.r - l) * k, l + (c.g - l) * k, l + (c.b - l) * k }; }
static u32 pack(C3 c, float a = 1) {
    auto q = [](float x) { return (u32)(sat(x) * 255 + .5f); };
    return q(a) << 24 | q(c.r) << 16 | q(c.g) << 8 | q(c.b);
}
static C3 unpack(u32 p) { return hexc(p); }

struct Img {
    int w = 0, h = 0; vector<u32> p;
    Img() {}
    Img(int W, int H, u32 c = 0) : w(W), h(H), p((size_t)W * H, c) {}
    u32& at(int x, int y) { return p[(size_t)y * w + x]; }
    u32 get(int x, int y) const { return p[(size_t)y * w + x]; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
};
static void blit(Img& d, const Img& s, int dx, int dy, int k = 1) {
    for (int y = 0; y < s.h * k; y++) for (int x = 0; x < s.w * k; x++) {
        u32 c = s.get(x / k, y / k); if (!(c >> 24) || !d.in(dx + x, dy + y)) continue;
        d.at(dx + x, dy + y) = c;
    }
}

static std::atomic<int> g_errors{ 0 };
static std::mutex g_logm;
static void fail(const string& s) { std::lock_guard<std::mutex> l(g_logm); printf("ERROR: %s\n", s.c_str()); g_errors++; }

static void mkdirs(const string& p) {
    for (size_t i = 1; i <= p.size(); i++) if (i == p.size() || p[i] == '/') CreateDirectoryA(p.substr(0, i).c_str(), 0);
}
static void writeFile(const string& p, const void* d, size_t n) {
    FILE* f = fopen(p.c_str(), "wb"); if (!f) { fail("cannot write " + p); return; }
    if (fwrite(d, 1, n, f) != n) fail("short write " + p);
    fclose(f);
}
static vector<u8> readFile(const string& p) {
    vector<u8> r; FILE* f = fopen(p.c_str(), "rb"); if (!f) return r;
    fseek(f, 0, SEEK_END); r.resize(ftell(f)); fseek(f, 0, SEEK_SET);
    if (r.size() && fread(r.data(), 1, r.size(), f) != r.size()) r.clear();
    fclose(f); return r;
}

static void savePNG(const string& path, const Img& im) {
    bool alpha = false, gray = true; std::set<u32> cols;
    for (u32 c : im.p) {
        if ((c >> 24) != 255) alpha = true;
        if (((c >> 16) & 255) != (c & 255) || ((c >> 8) & 255) != (c & 255)) gray = false;
        if (cols.size() <= 256) cols.insert(c);
    }
    static thread_local bool co = false; if (!co) { CoInitializeEx(0, COINIT_MULTITHREADED); co = true; }
    IWICImagingFactory* f = 0; IWICStream* st = 0; IWICBitmapEncoder* e = 0; IWICBitmapFrameEncode* fr = 0; IWICPalette* pal = 0;
    HRESULT h = CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&f);
    std::wstring wp(path.size() + 1, 0); wp.resize(MultiByteToWideChar(CP_ACP, 0, path.c_str(), (int)path.size(), &wp[0], (int)wp.size()));
    if (SUCCEEDED(h)) h = f->CreateStream(&st);
    if (SUCCEEDED(h)) h = st->InitializeFromFilename(wp.c_str(), GENERIC_WRITE);
    if (SUCCEEDED(h)) h = f->CreateEncoder(GUID_ContainerFormatPng, 0, &e);
    if (SUCCEEDED(h)) h = e->Initialize(st, WICBitmapEncoderNoCache);
    if (SUCCEEDED(h)) h = e->CreateNewFrame(&fr, 0);
    if (SUCCEEDED(h)) h = fr->Initialize(0);
    if (SUCCEEDED(h)) h = fr->SetSize(im.w, im.h);
    if (SUCCEEDED(h)) {
        int mode = alpha ? 0 : gray ? 1 : cols.size() <= 256 ? 2 : 3;
        WICPixelFormatGUID want = mode == 0 ? GUID_WICPixelFormat32bppBGRA : mode == 1 ? GUID_WICPixelFormat8bppGray : mode == 2 ? GUID_WICPixelFormat8bppIndexed : GUID_WICPixelFormat24bppBGR, pf = want;
        h = fr->SetPixelFormat(&pf);
        if (SUCCEEDED(h) && !IsEqualGUID(pf, want)) h = E_FAIL;
        vector<u32> pl(cols.begin(), cols.end());
        if (SUCCEEDED(h) && mode == 2) {
            h = f->CreatePalette(&pal);
            if (SUCCEEDED(h)) h = pal->InitializeCustom((WICColor*)pl.data(), (UINT)pl.size());
            if (SUCCEEDED(h)) h = fr->SetPalette(pal);
        }
        int bpp = mode == 0 ? 4 : mode == 3 ? 3 : 1; vector<u8> d(im.p.size() * bpp);
        for (size_t i = 0; i < im.p.size(); i++) {
            u32 c = im.p[i];
            if (mode == 0) memcpy(&d[i * 4], &c, 4);
            else if (mode == 1) d[i] = (u8)c;
            else if (mode == 2) d[i] = (u8)(std::lower_bound(pl.begin(), pl.end(), c) - pl.begin());
            else { d[i * 3] = (u8)c; d[i * 3 + 1] = (u8)(c >> 8); d[i * 3 + 2] = (u8)(c >> 16); }
        }
        if (SUCCEEDED(h)) h = fr->WritePixels(im.h, im.w * bpp, (UINT)d.size(), d.data());
    }
    if (SUCCEEDED(h)) h = fr->Commit();
    if (SUCCEEDED(h)) h = e->Commit();
    if (pal) pal->Release();
    if (fr) fr->Release();
    if (e) e->Release();
    if (st) st->Release();
    if (f) f->Release();
    if (FAILED(h)) fail("png " + path);
}

static bool loadPNG(const string& path, Img& im) {
    HRESULT ci = CoInitializeEx(0, COINIT_MULTITHREADED); (void)ci; IWICImagingFactory* f = 0; IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0;
    HRESULT h = CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&f); std::wstring wp(path.size() + 1, 0); wp.resize(MultiByteToWideChar(CP_ACP, 0, path.c_str(), (int)path.size(), &wp[0], (int)wp.size()));
    if (SUCCEEDED(h)) h = f->CreateDecoderFromFilename(wp.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d);
    if (SUCCEEDED(h)) h = d->GetFrame(0, &fr);
    if (SUCCEEDED(h)) h = f->CreateFormatConverter(&c);
    if (SUCCEEDED(h)) h = c->Initialize(fr, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom);
    UINT w = 0, q = 0; if (SUCCEEDED(h)) h = c->GetSize(&w, &q); if (SUCCEEDED(h) && (!w || !q || w > 8192 || q > 8192)) h = E_FAIL;
    if (SUCCEEDED(h)) { im = Img((int)w, (int)q); h = c->CopyPixels(0, w * 4, w * q * 4, (BYTE*)im.p.data()); }
    if (c) c->Release(); if (fr) fr->Release(); if (d) d->Release(); if (f) f->Release(); return SUCCEEDED(h);
}

// Runs fn(0..n-1) on every core. Called from inside another pfor it just loops, so the machine is never flooded with threads.
static void pfor(int n, const std::function<void(int)>& fn) {
    static thread_local bool inside = false; if (inside || n < 2) { for (int j = 0; j < n; j++) fn(j); return; }
    std::atomic<int> next{ 0 }; vector<std::thread> t; int k = std::max(1u, std::thread::hardware_concurrency());
    for (int i = 0; i < std::min(k, n); i++) t.emplace_back([&] { inside = true; for (int j; (j = next++) < n;) fn(j); });
    for (auto& x : t) x.join();
}

static vector<string> split(const string& s, char c) {
    vector<string> r; string cur;
    for (char ch : s) if (ch == c) { r.push_back(cur); cur.clear(); } else cur += ch;
    r.push_back(cur); return r;
}
static vector<string> words(const string& s) {
    vector<string> r; for (auto& w : split(s, ' ')) if (w.size()) r.push_back(w); return r;
}
// "k=v k=v" lookups
struct KV {
    std::map<string, string> m;
    KV() {}
    KV(const string& s) { for (auto& w : words(s)) { size_t e = w.find('='); if (e != string::npos) m[w.substr(0, e)] = w.substr(e + 1); else m[w] = "1"; } }
    float f(const char* k, float d) const { auto i = m.find(k); return i == m.end() ? d : (float)atof(i->second.c_str()); }
    int i(const char* k, int d) const { return (int)lroundf(f(k, (float)d)); }
    string s(const char* k, const char* d = "") const { auto i = m.find(k); return i == m.end() ? d : i->second; }
    u32 hex(const char* k, u32 d) const { auto i = m.find(k); return i == m.end() ? d : (u32)strtoul(i->second.c_str(), 0, 16); }
};
static string slug(const string& s) {
    string r; for (char c : s) if (isalnum((u8)c)) r += (char)tolower(c); else if (r.size() && r.back() != '-') r += '-';
    while (r.size() && r.back() == '-') r.pop_back();
    return r;
}
static string num2(int i) { char b[8]; snprintf(b, 8, "%02d", i); return b; }
