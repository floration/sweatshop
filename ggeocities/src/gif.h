// gif.h - GIF89a as it was in 1997: one global palette of 2 to 256 colors, 1-bit transparency, LZW, delays in hundredths of a second
#pragma once
#include "base.h"

struct Gif { int w = 0, h = 0, delay = 10, ncol = 0, trans = -1; std::vector<u32> pal; std::vector<std::vector<u8>> fr; std::vector<u8> file; };
enum { PM_ADAPT, PM_WEB, PM_VGA, PM_GRAY, PM_1BIT, PM_COUNT };
static const char* const PM_NAMES[] = { "adaptive", "web-safe 216", "Windows 16", "grayscale", "1-bit" };
enum { DI_NONE, DI_PATTERN, DI_DIFFUSE, DI_NOISE, DI_COUNT };
static const char* const DI_NAMES[] = { "none", "pattern", "diffusion", "noise" };
static const u8 BAYER[8][8] = { { 0, 32, 8, 40, 2, 34, 10, 42 }, { 48, 16, 56, 24, 50, 18, 58, 26 }, { 12, 44, 4, 36, 14, 46, 6, 38 }, { 60, 28, 52, 20, 62, 30, 54, 22 }, { 3, 35, 11, 43, 1, 33, 9, 41 }, { 51, 19, 59, 27, 49, 17, 57, 25 }, { 15, 47, 7, 39, 13, 45, 5, 37 }, { 63, 31, 55, 23, 61, 29, 53, 21 } };

// frames of 0xAARRGGBB where alpha is only ever 0 or 255
typedef std::vector<std::vector<u32>> Frames;
static std::vector<u32> makePalette(const Frames& fr, int n, int mode) {
    std::vector<u32> pal;
    if (mode == PM_WEB) { for (int r = 0; r < 6; r++) for (int g = 0; g < 6; g++) for (int b = 0; b < 6; b++) pal.push_back(r * 51 << 16 | g * 51 << 8 | b * 51); return pal; }
    if (mode == PM_VGA) return { 0, 0x800000, 0x008000, 0x808000, 0x000080, 0x800080, 0x008080, 0xC0C0C0, 0x808080, 0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF };
    if (mode == PM_1BIT) return { 0, 0xFFFFFF };
    if (mode == PM_GRAY) { int k = std::min(n, 32); for (int i = 0; i < k; i++) { int v = i * 255 / std::max(1, k - 1); pal.push_back(v << 16 | v << 8 | v); } return pal; }
    struct Bin { float r, g, b, n; }; std::vector<Bin> acc(32768, Bin{ 0, 0, 0, 0 });
    for (auto& f : fr) for (u32 c : f) if (c >> 24) { Bin& q = acc[(c >> 19 & 31) << 10 | (c >> 11 & 31) << 5 | (c >> 3 & 31)]; q.r += c >> 16 & 255; q.g += c >> 8 & 255; q.b += c & 255; q.n++; }
    std::vector<Bin> bins; for (auto& q : acc) if (q.n) bins.push_back({ q.r / q.n, q.g / q.n, q.b / q.n, sqrtf(q.n) }); if (bins.empty()) return { 0 };
    struct Box { int a, b; float score; int ax; }; auto mk = [&](int a, int b) { float lo[3] = { 999, 999, 999 }, hi[3] = { -1, -1, -1 }, n = 0; for (int i = a; i < b; i++) { float v[3] = { bins[i].r, bins[i].g, bins[i].b }; for (int k = 0; k < 3; k++) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); } n += bins[i].n; } int ax = 0; float wd[3] = { (hi[0] - lo[0]) * 1.1f, (hi[1] - lo[1]) * 1.3f, hi[2] - lo[2] }; for (int k = 1; k < 3; k++) if (wd[k] > wd[ax]) ax = k; return Box{ a, b, b - a < 2 ? -1 : wd[ax] * powf(n, .35f), ax }; };
    std::vector<Box> bx = { mk(0, (int)bins.size()) };
    while ((int)bx.size() < n) { int k = 0; for (size_t i = 1; i < bx.size(); i++) if (bx[i].score > bx[k].score) k = (int)i; if (bx[k].score <= 0) break; Box b = bx[k]; auto key = [&](const Bin& q) { return b.ax == 0 ? q.r : b.ax == 1 ? q.g : q.b; }; std::sort(bins.begin() + b.a, bins.begin() + b.b, [&](const Bin& p, const Bin& q) { return key(p) < key(q); }); float tot = 0, s = 0; for (int i = b.a; i < b.b; i++) tot += bins[i].n; int m = b.a; while (m < b.b - 1 && s < tot / 2) s += bins[m++].n; m = clampv(m, b.a + 1, b.b - 1); bx[k] = mk(b.a, m); bx.push_back(mk(m, b.b)); }
    std::vector<Bin> ce; for (auto& b : bx) { Bin q{ 0, 0, 0, 0 }; for (int i = b.a; i < b.b; i++) { q.r += bins[i].r * bins[i].n; q.g += bins[i].g * bins[i].n; q.b += bins[i].b * bins[i].n; q.n += bins[i].n; } ce.push_back({ q.r / q.n, q.g / q.n, q.b / q.n, 0 }); }
    for (int it = 0; it < 3; it++) { std::vector<Bin> s(ce.size(), Bin{ 0, 0, 0, 0 }); for (auto& q : bins) { int bi = 0; float bd = 1e9f; for (size_t k = 0; k < ce.size(); k++) { float a = q.r - ce[k].r, b = q.g - ce[k].g, c = q.b - ce[k].b, d = a * a + 2 * b * b + c * c; if (d < bd) { bd = d; bi = (int)k; } } s[bi].r += q.r * q.n; s[bi].g += q.g * q.n; s[bi].b += q.b * q.n; s[bi].n += q.n; } for (size_t k = 0; k < ce.size(); k++) if (s[k].n) ce[k] = { s[k].r / s[k].n, s[k].g / s[k].n, s[k].b / s[k].n, 0 }; }
    for (auto& c : ce) pal.push_back((u32)(c.r + .5f) << 16 | (u32)(c.g + .5f) << 8 | (u32)(c.b + .5f)); std::sort(pal.begin(), pal.end()); pal.erase(std::unique(pal.begin(), pal.end()), pal.end()); return pal;
}
struct Lzw { std::vector<u8> out; u32 acc = 0; int nb = 0; void put(u32 v, int k) { acc |= v << nb; nb += k; while (nb >= 8) { out.push_back((u8)acc); acc >>= 8; nb -= 8; } } };
static void lzw(std::vector<u8>& f, const std::vector<u8>& px, int mcs) {
    Lzw z; const int clear = 1 << mcs, eoi = clear + 1; int next = eoi + 1, bits = mcs + 1; std::vector<short> tr(4096 * 256, -1); z.put(clear, bits); int cur = px[0];
    for (size_t i = 1; i < px.size(); i++) { int c = px[i]; short& s = tr[cur * 256 + c]; if (s >= 0) { cur = s; continue; } z.put(cur, bits); if (next < 4096) { s = (short)next; if (next == 1 << bits) bits++; next++; } else { z.put(clear, bits); std::fill(tr.begin(), tr.end(), (short)-1); next = eoi + 1; bits = mcs + 1; } cur = c; }
    z.put(cur, bits); if (next == 1 << bits && bits < 12) bits++; z.put(eoi, bits); if (z.nb) z.out.push_back((u8)z.acc);
    f.push_back((u8)mcs); for (size_t i = 0; i < z.out.size(); i += 255) { size_t n = std::min<size_t>(255, z.out.size() - i); f.push_back((u8)n); f.insert(f.end(), z.out.begin() + i, z.out.begin() + i + n); } f.push_back(0);
}
static Gif encodeGif(const Frames& fr, int w, int h, int delay, int colors, int mode, int dither) {
    Gif g; g.w = w; g.h = h; g.delay = delay; bool tr = false; for (auto& f : fr) for (u32 c : f) if (!(c >> 24)) { tr = true; break; }
    g.pal = makePalette(fr, std::max(1, colors - (tr ? 1 : 0)), mode);
    int np = (int)g.pal.size(); std::vector<short> near_(262144, -1); auto pick = [&](int r, int gg, int b) { r = clampv(r, 0, 255); gg = clampv(gg, 0, 255); b = clampv(b, 0, 255); short& q = near_[(r >> 2) << 12 | (gg >> 2) << 6 | (b >> 2)]; if (q < 0) { int bd = 1 << 30; for (int k = 0; k < np; k++) { int x = r - (int)(g.pal[k] >> 16 & 255), y = gg - (int)(g.pal[k] >> 8 & 255), z = b - (int)(g.pal[k] & 255), d = 3 * x * x + 5 * y * y + 2 * z * z; if (d < bd) { bd = d; q = (short)k; } } } return (int)q; };
    float amp = mode == PM_1BIT ? 255.f : mode == PM_WEB ? 51.f : mode == PM_VGA ? 110.f : clampv(300.f / cbrtf((float)np) - 34, 6.f, 110.f);
    for (auto& f : fr) {
        std::vector<u8> o((size_t)w * h); std::vector<float> e0((w + 2) * 3, 0.f), e1((w + 2) * 3, 0.f);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                u32 c = f[(size_t)y * w + x]; if (!(c >> 24)) { o[(size_t)y * w + x] = 255; continue; } float v[3] = { (float)(c >> 16 & 255), (float)(c >> 8 & 255), (float)(c & 255) };
                if (dither == DI_PATTERN || dither == DI_NOISE) { float k = ((dither == DI_PATTERN ? BAYER[y & 7][x & 7] / 64.f : hashf(x, y, 5)) - .5f) * amp; for (float& q : v) q += k; } if (dither == DI_DIFFUSE) for (int k = 0; k < 3; k++) v[k] += clampv(e0[(x + 1) * 3 + k], -90.f, 90.f);
                int k = pick((int)(v[0] + .5f), (int)(v[1] + .5f), (int)(v[2] + .5f)); o[(size_t)y * w + x] = (u8)k;
                if (dither == DI_DIFFUSE) { float p[3] = { (float)(g.pal[k] >> 16 & 255), (float)(g.pal[k] >> 8 & 255), (float)(g.pal[k] & 255) }; for (int q = 0; q < 3; q++) { float e = v[q] - p[q]; e0[(x + 2) * 3 + q] += e * 7 / 16; e1[x * 3 + q] += e * 3 / 16; e1[(x + 1) * 3 + q] += e * 5 / 16; e1[(x + 2) * 3 + q] += e / 16; } }
            }
            e0.swap(e1); std::fill(e1.begin(), e1.end(), 0.f);
        }
        g.fr.push_back(o);
    }
    // drop palette entries nobody used, then give transparency the last slot
    bool used[256] = {}; for (size_t i = 0; i < g.fr.size(); i++) for (size_t k = 0; k < g.fr[i].size(); k++) if (fr[i][k] >> 24) used[g.fr[i][k]] = true; u8 mapv[256] = {}; std::vector<u32> np2; for (int k = 0; k < np; k++) if (used[k]) { mapv[k] = (u8)np2.size(); np2.push_back(g.pal[k]); }
    int spare = -1; if (tr || (np2.size() & (np2.size() - 1))) spare = (int)np2.size();   // no extra slot when it would cost a whole bit per pixel
 if (tr) g.trans = spare; for (size_t i = 0; i < g.fr.size(); i++) for (size_t k = 0; k < g.fr[i].size(); k++) g.fr[i][k] = fr[i][k] >> 24 ? mapv[g.fr[i][k]] : (u8)spare;
    g.pal = np2; g.ncol = (int)np2.size(); int need = g.ncol + (spare >= 0 && (tr || fr.size() > 1) ? 1 : 0), bits = 1; while ((1 << bits) < need) bits++;
    std::vector<u8>& o = g.file; auto le = [&](int v) { o.push_back((u8)v); o.push_back((u8)(v >> 8)); }; for (char c : std::string("GIF89a")) o.push_back((u8)c); le(w); le(h); o.push_back((u8)(0xF0 | (bits - 1))); o.push_back(tr ? (u8)spare : 0); o.push_back(0);
    for (int i = 0; i < 1 << bits; i++) { u32 c = i < g.ncol ? g.pal[i] : i == spare && tr ? 0xC0C0C0 : 0; o.push_back((u8)(c >> 16)); o.push_back((u8)(c >> 8)); o.push_back((u8)c); }
    if (fr.size() > 1) { static const u8 ns[] = { 0x21, 0xFF, 11, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0 }; o.insert(o.end(), ns, ns + sizeof ns); }
    std::string cm = "rolled with ggeocities"; o.push_back(0x21); o.push_back(0xFE); o.push_back((u8)cm.size()); o.insert(o.end(), cm.begin(), cm.end()); o.push_back(0);
    for (size_t i = 0; i < g.fr.size(); i++) {
        const auto& f = g.fr[i]; int x0 = w, y0 = h, x1 = -1, y1 = -1; bool diff = !tr && i > 0;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t k = (size_t)y * w + x; bool on = tr ? f[k] != spare : diff ? f[k] != g.fr[i - 1][k] : true; if (on) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } }
        if (x1 < 0) x0 = y0 = x1 = y1 = 0; std::vector<u8> sub; bool punch = diff && spare >= 0; for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { size_t k = (size_t)y * w + x; sub.push_back(punch && f[k] == g.fr[i - 1][k] ? (u8)spare : f[k]); }
        bool tf = tr || punch; o.push_back(0x21); o.push_back(0xF9); o.push_back(4); o.push_back((u8)((tr ? 2 : 1) << 2 | (tf ? 1 : 0))); le(delay); o.push_back(tf ? (u8)spare : 0); o.push_back(0);
        o.push_back(0x2C); le(x0); le(y0); le(x1 - x0 + 1); le(y1 - y0 + 1); o.push_back(0); lzw(o, sub, std::max(2, bits));
    }
    o.push_back(0x3B); return g;
}
// reads a file back the way a browser would; only used by the self test
static bool decodeGif(const std::vector<u8>& f, int& w, int& h, Frames& out) {
    size_t p = 13; if (f.size() < 14 || memcmp(f.data(), "GIF89a", 6)) return false; w = f[6] | f[7] << 8; h = f[8] | f[9] << 8; int n = 2 << (f[10] & 7); std::vector<u32> pal(n); for (int i = 0; i < n; i++) { pal[i] = 0xFF000000u | f[p] << 16 | f[p + 1] << 8 | f[p + 2]; p += 3; } std::vector<u32> cv((size_t)w * h, 0); int tr = -1, disp = 0;
    while (p < f.size()) {
        int b = f[p++]; if (b == 0x3B) return true; if (b == 0x21) { int k = f[p++]; if (k == 0xF9) { disp = f[p + 1] >> 2 & 7; tr = f[p + 1] & 1 ? f[p + 4] : -1; } while (f[p]) p += f[p] + 1; p++; continue; } if (b != 0x2C) return false;
        int x0 = f[p] | f[p + 1] << 8, y0 = f[p + 2] | f[p + 3] << 8, sw = f[p + 4] | f[p + 5] << 8, sh = f[p + 6] | f[p + 7] << 8; p += 9; int mcs = f[p++]; std::vector<u8> d; while (f[p]) { d.insert(d.end(), f.begin() + p + 1, f.begin() + p + 1 + f[p]); p += f[p] + 1; } p++;
        std::vector<std::vector<u8>> tb; std::vector<u8> px, prev; int clear = 1 << mcs, bits = mcs + 1; auto reset = [&] { tb.clear(); for (int i = 0; i < clear + 2; i++) tb.push_back({ (u8)i }); bits = mcs + 1; prev.clear(); }; reset(); u32 acc = 0; int nb = 0; size_t q = 0; bool done = false;
        while (!done) { while (nb < bits) { if (q >= d.size()) return false; acc |= (u32)d[q++] << nb; nb += 8; } int c = acc & ((1 << bits) - 1); acc >>= bits; nb -= bits; if (c == clear) { reset(); continue; } if (c == clear + 1) { done = true; break; } std::vector<u8> e; if (c < (int)tb.size()) e = tb[c]; else if (c == (int)tb.size() && !prev.empty()) { e = prev; e.push_back(prev[0]); } else return false; px.insert(px.end(), e.begin(), e.end()); if (!prev.empty() && tb.size() < 4096) { prev.push_back(e[0]); tb.push_back(prev); if ((int)tb.size() == 1 << bits && bits < 12) bits++; } prev = e; }
        if (px.size() != (size_t)sw * sh || x0 + sw > w || y0 + sh > h) return false; for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) { int c = px[(size_t)y * sw + x]; if (c != tr) cv[(size_t)(y + y0) * w + x + x0] = pal[c]; } out.push_back(cv); if (disp == 2) for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) cv[(size_t)(y + y0) * w + x + x0] = 0;
    }
    return false;
}
