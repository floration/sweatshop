// vmpack.cpp - packs the first-person guns gg3d22d baked (obj\test_bake\output\<gun>) into assets\guns.bin and src\guns.inc. build.bat runs it after a bake.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <cstdio>
#include <map>
#include <string>
#include "../src/guncodec.h"
typedef unsigned char u8;
struct Writer { std::vector<u8> out; uint32_t x1 = 0, x2 = 0xffffffffu; void bit(int p1, int b) { uint32_t m = x1 + (uint32_t)(((uint64_t)(x2 - x1) * (uint32_t)p1) >> 16); if (b) x2 = m; else x1 = m + 1; while (!((x1 ^ x2) >> 24)) { out.push_back(x2 >> 24); x1 <<= 8; x2 = x2 << 8 | 255; } } void end() { for (int i = 0; i < 4; i++) { out.push_back(x1 >> 24); x1 <<= 8; } } };
static const char* GUNS[] = { "knife", "pistol", "revolver", "smg", "rifle", "launcher", "rocket", "rail", "thermo" }; static const int N = 9;
static const char* CLIPS[3] = { "idle", "fire", "reload" };
int main() {
    Gdiplus::GdiplusStartupInput si; ULONG_PTR tok; Gdiplus::GdiplusStartup(&tok, &si, 0); std::vector<u8> all; std::string tab, pals, frames; int nf = 0, first = 0; char b[512];
    for (int g = 0; g < N; g++) {
        std::string dir = std::string("obj/test_bake/output/") + GUNS[g] + "/"; FILE* f = fopen((dir + "frames.txt").c_str(), "r"); if (!f) { printf("vmpack: no %sframes.txt\n", dir.c_str()); return 1; }
        GunClip cl[3] = {}; int from[3] = {}; std::vector<uint32_t> rgb; char an[64], sh[128]; int n; struct Fr { int x, y, w, h, sx, sy, mx, my; }; std::vector<Fr> fr[3]; std::vector<uint32_t> pic[3];
        while (fscanf(f, " A %63s %127s %d", an, sh, &n) == 3) { int k = 0; while (k < 3 && strcmp(CLIPS[k], an)) k++; if (k == 3) { printf("vmpack: clip %s?\n", an); return 1; }
            std::string file = dir + sh; std::wstring wf(file.begin(), file.end()); Gdiplus::Bitmap bm(wf.c_str()); if (bm.GetLastStatus() != Gdiplus::Ok) { printf("vmpack: no %s\n", file.c_str()); return 1; }
            for (int i = 0; i < n; i++) { Fr q; if (fscanf(f, "%d %d %d %d %d %d %d %d", &q.x, &q.y, &q.w, &q.h, &q.sx, &q.sy, &q.mx, &q.my) != 8) return 1; fr[k].push_back(q); }
            int x0 = 1 << 20, y0 = 1 << 20, x1 = 0, y1 = 0; for (auto& q : fr[k]) { x0 = std::min(x0, q.sx); y0 = std::min(y0, q.sy); x1 = std::max(x1, q.sx + q.w); y1 = std::max(y1, q.sy + q.h); } int w = x1 - x0, h = y1 - y0; cl[k] = { n, w, h }; pic[k].assign((size_t)w * h * n, 0);
            for (int i = 0; i < n; i++) { Fr& q = fr[k][i]; for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { Gdiplus::Color c; bm.GetPixel(q.x + x, q.y + y, &c); if (c.GetA() > 127) pic[k][((size_t)i * h + y + q.sy - y0) * w + x + q.sx - x0] = 0xff000000u | c.GetR() << 16 | c.GetG() << 8 | c.GetB(); } q.sx = x0; q.sy = y0; } }
        fclose(f); std::map<uint32_t, int> cnt; for (auto& p : pic) for (uint32_t c : p) if (c) cnt[c]++; std::vector<std::pair<int, uint32_t>> v; for (auto& c : cnt) v.push_back({ c.second, c.first }); std::sort(v.rbegin(), v.rend()); size_t had = v.size(); if (v.size() > 255) v.resize(255);
        std::sort(v.begin(), v.end(), [](auto& a, auto& c) { auto l = [](uint32_t q) { return (q >> 16 & 255) * 2 + (q >> 8 & 255) * 4 + (q & 255); }; return l(a.second) < l(c.second); }); u8 pal[256][3] = {}; for (size_t i = 0; i < v.size(); i++) { pal[i + 1][0] = v[i].second >> 16; pal[i + 1][1] = v[i].second >> 8; pal[i + 1][2] = v[i].second; }
        std::map<uint32_t, u8> id; for (auto& c : cnt) { int best = 1, bd = 1 << 30; for (size_t i = 1; i <= v.size(); i++) { int r = (int)(c.first >> 16 & 255) - pal[i][0], gg = (int)(c.first >> 8 & 255) - pal[i][1], bb = (int)(c.first & 255) - pal[i][2], d = 2 * r * r + 4 * gg * gg + bb * bb; if (d < bd) { bd = d; best = (int)i; } } id[c.first] = (u8)best; }
        std::vector<u8> px; for (int k = 0; k < 3; k++) for (uint32_t c : pic[k]) px.push_back(c ? id[c] : 0); std::vector<u8> work = px; Writer w; gunCode(work.data(), cl, 3, pal, [&](int p, int bit) { w.bit(p, bit); return bit; }); w.end();
        std::vector<u8> back(px.size(), 0); SprReader in(w.out.data(), w.out.size()); gunCode(back.data(), cl, 3, pal, [&](int p, int) { return in.bit(p); }); if (back != px) { printf("vmpack: %s DOES NOT UNPACK TO THE SAME\n", GUNS[g]); return 1; }
        snprintf(b, sizeof b, "    { %u, %u, %u, {", (unsigned)all.size(), (unsigned)w.out.size(), (unsigned)px.size()); tab += b; for (int k = 0; k < 3; k++) { int x = 0, y = 0; if (!fr[k].empty()) { x = fr[k][0].sx; y = fr[k][0].sy; } Fr m0 = fr[1].empty() ? Fr{} : fr[1][0]; if (k == 0) snprintf(sh, sizeof sh, "%d, %d", m0.mx, m0.my); snprintf(b, sizeof b, " { %d, %d, %d, %d, %d },", cl[k].frames, x, y, cl[k].w, cl[k].h); tab += b; }
        tab += std::string(" }, ") + sh + " },   // " + GUNS[g] + "\n"; pals += "    {"; for (int i = 0; i < 256; i++) { snprintf(b, sizeof b, "{%d,%d,%d},", pal[i][0], pal[i][1], pal[i][2]); pals += b; } pals += "},\n"; all.insert(all.end(), w.out.begin(), w.out.end());
        printf("vmpack: %s idle %dx%d fire %dx%dx%d reload %dx%dx%d, %u colors, %u bytes -> %u\n", GUNS[g], cl[0].w, cl[0].h, cl[1].frames, cl[1].w, cl[1].h, cl[2].frames, cl[2].w, cl[2].h, (unsigned)had, (unsigned)px.size(), (unsigned)w.out.size());
    }
    FILE* f = fopen("assets/guns.bin", "wb"); fwrite(all.data(), 1, all.size(), f); fclose(f); f = fopen("src/guns.inc", "wb");
    fprintf(f, "// made by tools/vmpack.cpp from what gg3d22d baked, do not edit. Places are on a 480x270 screen\nstruct GunAnim { int frames, x, y, w, h; };\nstruct GunSprite { unsigned at, size, pixels; GunAnim clip[3]; int muzzleX, muzzleY; };   // clips: idle, fire, reload\nstatic const GunSprite GUN_SPR[9] = {\n%s};\nstatic const unsigned char GUN_PAL[9][256][3] = {\n%s};\n", tab.c_str(), pals.c_str()); fclose(f); (void)nf; (void)first; return 0;
}
