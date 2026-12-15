// Frame-sheet baker: decodes the 1-bit frame sheets with WIC (part of Windows) and writes
//   --inspect : zoomed crops and colour stats into test_results\ (for picking frames)
//   default   : src\frames.inc, the chosen 9-slice frames as 1-bit rows
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
typedef uint8_t u8; typedef uint32_t u32;

struct Img { int w = 0, h = 0; std::vector<u32> px; u32 at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? 0 : px[y * w + x]; } };   // 0xAARRGGBB

static bool load(const wchar_t* path, Img& im) {
    IWICImagingFactory* f = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0; bool ok = false;
    if (SUCCEEDED(f->CreateDecoderFromFilename(path, 0, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&c)) &&
        SUCCEEDED(c->Initialize(fr, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
        UINT w, h; c->GetSize(&w, &h); im.w = w; im.h = h; im.px.resize((size_t)w * h);
        ok = SUCCEEDED(c->CopyPixels(0, w * 4, w * h * 4, (BYTE*)im.px.data()));
    }
    if (c) c->Release(); if (fr) fr->Release(); if (d) d->Release(); f->Release();
    return ok;
}

// ---- PNG writer (stored deflate) ----
static u32 crcT[256];
static u32 crc(u32 c, const u8* p, size_t n) { if (!crcT[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcT[i] = k; } c = ~c; for (size_t i = 0; i < n; i++) c = crcT[(c ^ p[i]) & 255] ^ (c >> 8); return ~c; }
static void be(std::vector<u8>& v, u32 x) { v.push_back(x >> 24); v.push_back(x >> 16); v.push_back(x >> 8); v.push_back(x); }
static void chunk(FILE* f, const char* t, const std::vector<u8>& d) { std::vector<u8> b; be(b, (u32)d.size()); b.insert(b.end(), t, t + 4); b.insert(b.end(), d.begin(), d.end()); be(b, crc(0, b.data() + 4, b.size() - 4)); fwrite(b.data(), 1, b.size(), f); }
// writes a region of im scaled by k, composited over a mid-grey checker so transparency shows; grid lines every `grid` source px
static void savePNG(const char* path, const Img& im, int rx, int ry, int rw, int rh, int k, int grid) {
    FILE* f = fopen(path, "wb"); if (!f) return;
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    int ow = rw * k, oh = rh * k;
    std::vector<u8> hdr; be(hdr, ow); be(hdr, oh); hdr.push_back(8); hdr.push_back(2); hdr.push_back(0); hdr.push_back(0); hdr.push_back(0); chunk(f, "IHDR", hdr);
    std::vector<u8> raw;
    for (int y = 0; y < oh; y++) {
        raw.push_back(0);
        for (int x = 0; x < ow; x++) {
            int sx = rx + x / k, sy = ry + y / k; u32 c = im.at(sx, sy); int a = c >> 24;
            int bg = ((sx / 4 + sy / 4) & 1) ? 70 : 50;
            int r = ((c >> 16 & 255) * a + bg * (255 - a)) / 255, g = ((c >> 8 & 255) * a + bg * (255 - a)) / 255, b = ((c & 255) * a + bg * (255 - a)) / 255;
            if (grid && k >= 3 && ((sx % grid == 0 && x % k == 0) || (sy % grid == 0 && y % k == 0))) { r = 255; g = 0; b = 0; }
            raw.push_back(r); raw.push_back(g); raw.push_back(b);
        }
    }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size()) { size_t n = std::min<size_t>(65535, raw.size() - pos); bool last = pos + n == raw.size(); z.push_back(last); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; }
    be(z, b << 16 | a); chunk(f, "IDAT", z); chunk(f, "IEND", {}); fclose(f);
}

static void stats(const char* name, const Img& im) {
    std::map<u32, int> h; for (u32 c : im.px) h[c]++;
    std::vector<std::pair<int, u32>> v; for (auto& e : h) v.push_back({ e.second, e.first }); std::sort(v.rbegin(), v.rend());
    printf("%s: %dx%d, %d colours\n", name, im.w, im.h, (int)v.size());
    for (size_t i = 0; i < v.size() && i < 8; i++) printf("  %08X x%d\n", v[i].second, v[i].first);
}

int main(int argc, char** argv) {
    CoInitializeEx(0, COINIT_MULTITHREADED);
    bool inspect = argc > 1 && !strcmp(argv[1], "--inspect");
    Img A, B;
    if (!load(L"assets\\frames_1-bit.png", A)) { printf("bake: could not load assets\\frames_1-bit.png\n"); return 1; }
    load(L"assets\\frames-32-4.png", B);
    Img C; load(L"assets\\frames-more.png", C);
    if (inspect) {
        CreateDirectoryA("test_results", 0);
        { Img I; if (load(L"assets\\iso.png", I)) { stats("iso", I); savePNG("test_results\\isoA.png", I, 0, 0, 192, 128, 5, 32); savePNG("test_results\\isoB.png", I, 192, 0, 192, 128, 5, 32); savePNG("test_results\\isoC.png", I, 0, 576, 384, 160, 3, 32); savePNG("test_results\\isoD.png", I, 0, 224, 384, 160, 3, 32); savePNG("test_results\\isoE.png", I, 0, 384, 384, 192, 3, 32); } }
        {
            const wchar_t* it[] = { L"sword", L"bag", L"potion", L"items_transparent", L"1bit 16px icons part-2 outlines", L"finish" };
            const wchar_t* pth[] = { L"assets\\items\\weapons\\sword.png", L"assets\\items\\bag.png", L"assets\\items\\potion.png", L"assets\\items\\items_transparent.png", L"assets\\items\\1bit 16px icons part-2 outlines.png", L"assets\\items\\finish.png" };
            for (int i = 0; i < 6; i++) { Img E; if (load(pth[i], E)) { std::wstring n = it[i]; std::string s(n.begin(), n.end()); stats(s.c_str(), E); savePNG(("test_results\\it_" + std::to_string(i) + ".png").c_str(), E, 0, 0, std::min(E.w, 400), std::min(E.h, 300), E.w <= 32 ? 8 : E.w <= 200 ? 3 : 2, 0); } }
        }
        {
            const char* fx[10] = { "241inter0n", "242inter1n", "243inter2n", "202thread0n", "203blo0n", "204swi0n", "205whtvr0n", "211circlepart0n", "212circlepart1n", "213circlepartwave0n" };
            for (auto n : fx) { Img E; std::string p = std::string("uploads\\") + n + ".png"; std::wstring wp(p.begin(), p.end());
                if (load(wp.c_str(), E)) { stats(n, E); savePNG((std::string("test_results\\fx_") + n + ".png").c_str(), E, 0, 0, std::min(E.w, 256), std::min(E.h, 256), E.w <= 64 ? 8 : E.w <= 128 ? 4 : 2, 0); } }
        }
        { Img R; if (load(L"assets\\patterns.png", R)) { stats("patterns", R); savePNG("test_results\\patA.png", R, 0, 0, 160, 100, 6, 0); savePNG("test_results\\patB.png", R, 300, 0, 212, 140, 4, 0);
            // where do tiles start: print the column / row occupancy of the left block
            printf("cols:"); for (int x = 0; x < 310; x++) { int n = 0; for (int y = 0; y < 512; y++) if ((R.at(x, y) >> 24) >= 128 && (R.at(x, y) & 255) < 128) n++; printf("%c", n ? '#' : '.'); } printf("\nrows:");
            for (int y = 0; y < 512; y++) { int n = 0; for (int x = 0; x < 300; x++) if ((R.at(x, y) >> 24) >= 128 && (R.at(x, y) & 255) < 128) n++; printf("%c", n ? '#' : '.'); } printf("\n"); } }
        { Img U; if (load(L"assets\\items\\1bit 16px icons part-2 outlines.png", U)) {
            printf("ui2 cols:"); for (int x = 0; x < U.w; x++) { int n = 0; for (int y = 0; y < U.h; y++) if ((U.at(x, y) >> 24) >= 128) n++; printf("%c", n ? '#' : '.'); } printf("\nui2 rows:");
            for (int y = 0; y < U.h; y++) { int n = 0; for (int x = 0; x < U.w; x++) if ((U.at(x, y) >> 24) >= 128) n++; printf("%c", n ? '#' : '.'); } printf("\n");
            savePNG("test_results\\ui2_full.png", U, 0, 0, U.w, U.h, 2, 0); } }
        { Img Q; if (load(L"assets\\creatures3.png", Q)) { stats("creatures3", Q); savePNG("test_results\\creatures3.png", Q, 0, 0, Q.w, Q.h, 3, 16); } }
        { Img M; if (load(L"assets\\monsters2.png", M)) { stats("monsters2", M); savePNG("test_results\\monsters2.png", M, 0, 0, M.w, M.h, 8, 16); } }
        { Img G; if (load(L"assets\\guignol.png", G)) { stats("guignol", G); savePNG("test_results\\guiA.png", G, 0, 0, 160, 64, 6, 8); savePNG("test_results\\guiB.png", G, 160, 0, 160, 64, 6, 8); savePNG("test_results\\guiC.png", G, 0, 64, 160, 64, 6, 8); savePNG("test_results\\guiD.png", G, 160, 64, 160, 64, 6, 8); } }
        { Img H; if (load(L"assets\\pcb.png", H)) { stats("pcb", H); savePNG("test_results\\pcbA.png", H, 0, 0, 160, 64, 6, 8); savePNG("test_results\\pcbB.png", H, 160, 0, 160, 64, 6, 8); savePNG("test_results\\pcbC.png", H, 0, 64, 160, 64, 6, 8); savePNG("test_results\\pcbD.png", H, 160, 64, 160, 64, 6, 8); } }
        { Img D; if (load(L"assets\\icons-general.png", D)) { stats("icons-general", D); savePNG("test_results\\iconsA.png", D, 0, 0, 256, 48, 5, 16); savePNG("test_results\\iconsB.png", D, 256, 0, 256, 48, 5, 16); } }
        if (C.w) { stats("frames-more", C); savePNG("test_results\\sheetC.png", C, 0, 0, C.w, C.h, 5, 8); }
        { Img Q; if (load(L"assets\\player.png", Q)) { stats("player", Q); savePNG("test_results\\player_src.png", Q, 0, 0, Q.w, Q.h, 12, 0);
            for (int y = 0; y < Q.h; y++) { printf("player %2d ", y); for (int x = 0; x < Q.w; x++) { u32 c = Q.at(x, y); int a = c >> 24, l = ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3; printf("%c", a < 128 ? '.' : l >= 170 ? '#' : l >= 85 ? '+' : 'o'); } printf("\n"); } } }
        { Img P; if (load(L"assets\\plants.png", P)) { stats("plants", P);
            savePNG("test_results\\plantsA.png", P, 0, 0, P.w / 2 + 8, P.h, 6, 8); savePNG("test_results\\plantsB.png", P, P.w / 2 - 8, 0, P.w - P.w / 2 + 8, P.h, 6, 8);
            printf("plants cols:"); for (int x = 0; x < P.w; x++) { int n = 0; for (int y = 0; y < 70; y++) { u32 c = P.at(x, y); if ((c >> 24) >= 128 && (c & 255) >= 128) n++; } printf("%c", n ? '#' : '.'); } printf("\n");
            { std::vector<int> lab(P.w * P.h, 0); int n = 0; auto on = [&](int x, int y) { u32 c = P.at(x, y); return (c >> 24) >= 128 && (c & 255) >= 128; };
              for (int y = 0; y < 70; y++) for (int x = 0; x < P.w; x++) { if (!on(x, y) || lab[y * P.w + x]) continue; n++; int x0 = x, y0 = y, x1 = x, y1 = y; std::vector<int> st = { y * P.w + x }; lab[y * P.w + x] = n;
                while (!st.empty()) { int p = st.back(); st.pop_back(); int px = p % P.w, py = p / P.w; x0 = std::min(x0, px); x1 = std::max(x1, px); y0 = std::min(y0, py); y1 = std::max(y1, py);
                  for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int qx = px + dx, qy = py + dy; if (qx < 0 || qy < 0 || qx >= P.w || qy >= 70) continue; int q = qy * P.w + qx; if (!lab[q] && on(qx, qy)) { lab[q] = n; st.push_back(q); } } }
                if ((x1 - x0 + 1) * (y1 - y0 + 1) >= 30) printf("P %d,%d %dx%d\n", x0, y0, x1 - x0 + 1, y1 - y0 + 1); } }
            printf("plants rows:"); for (int y = 0; y < P.h; y++) { int n = 0; for (int x = 0; x < P.w; x++) { u32 c = P.at(x, y); if ((c >> 24) >= 128 && (c & 255) >= 128) n++; } printf("%c", n ? '#' : '.'); } printf("\n"); } }
        stats("frames_1-bit", A); if (B.w) stats("frames-32-4", B);
        savePNG("test_results\\sheetA_top.png", A, 0, 0, 256, 136, 3, 8);
        savePNG("test_results\\sheetA_mid.png", A, 0, 136, 256, 140, 3, 8);
        savePNG("test_results\\sheetA_bot.png", A, 0, 276, 340, 210, 3, 8);
        savePNG("test_results\\sheetA_right.png", A, 260, 0, 200, 250, 3, 8);
        if (B.w) savePNG("test_results\\sheetB.png", B, 0, 0, B.w, B.h, B.w <= 300 ? 2 : 1, 0);
        if (B.w) savePNG("test_results\\sheetB_left.png", B, 0, 0, 112, 180, 4, 0);
        if (B.w) savePNG("test_results\\sheetB_big.png", B, 108, 0, 220, 110, 4, 0);
        if (B.w) savePNG("test_results\\sheetB_small.png", B, 0, 360, 330, 146, 3, 0);
        // print the bounding boxes of the connected shapes in sheet B so frames can be cut exactly
        if (B.w) {
            std::vector<int> lab(B.w * B.h, 0); int n = 0;
            for (int y = 0; y < B.h; y++) for (int x = 0; x < B.w; x++) {
                if ((B.at(x, y) >> 24) < 128 || lab[y * B.w + x]) continue;
                n++; int x0 = x, y0 = y, x1 = x, y1 = y; std::vector<int> st = { y * B.w + x }; lab[y * B.w + x] = n;
                while (!st.empty()) { int p = st.back(); st.pop_back(); int px = p % B.w, py = p / B.w; x0 = std::min(x0, px); x1 = std::max(x1, px); y0 = std::min(y0, py); y1 = std::max(y1, py);
                    for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int qx = px + dx, qy = py + dy; if (qx < 0 || qy < 0 || qx >= B.w || qy >= B.h) continue; int q = qy * B.w + qx; if (!lab[q] && (B.px[q] >> 24) >= 128) { lab[q] = n; st.push_back(q); } } }
                if (x1 - x0 >= 12) printf("B shape %d: x %d-%d y %d-%d (%dx%d)\n", n, x0, x1, y0, y1, x1 - x0 + 1, y1 - y0 + 1);
            }
        }
        return 0;
    }
    // ---- bake every candidate frame into src\frames.inc as a 9-slice ----
    std::vector<std::string> out; std::vector<std::string> names;
    auto addFrame = [&](const Img& src, int x0, int y0, int cols, int rows, int tile, int gap, const std::string& name) {
        // compose the tiles without their gaps
        int w = cols * tile, h = rows * tile; std::vector<u8> on(w * h, 0);
        for (int ty = 0; ty < rows; ty++) for (int tx = 0; tx < cols; tx++) for (int y = 0; y < tile; y++) for (int x = 0; x < tile; x++) {
            u32 c = src.at(x0 + tx * (tile + gap) + x, y0 + ty * (tile + gap) + y);
            int a = c >> 24, lum = ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3;
            on[(ty * tile + y) * w + tx * tile + x] = a >= 128 && lum >= 128;
        }
        auto P = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && on[y * w + x]; };
        const int MAXB = 16;
        u32 top = 0, bot = 0, lef = 0, rig = 0; int bt = 0, bb = 0, bl = 0, br = 0;
        for (int d = 0; d < MAXB && d < h / 2; d++) { if (P(w / 2, d)) { top |= 1u << d; bt = d + 1; } if (P(w / 2, h - 1 - d)) { bot |= 1u << d; bb = d + 1; } }
        for (int d = 0; d < MAXB && d < w / 2; d++) { if (P(d, h / 2)) { lef |= 1u << d; bl = d + 1; } if (P(w - 1 - d, h / 2)) { rig |= 1u << d; br = d + 1; } }
        // corner size: how far the corner decoration reaches before the plain edge pattern takes over
        int c = std::max(std::max(bt, bb), std::max(bl, br));
        int lim = std::min(MAXB, std::min(w, h) / 2);
        for (int q = 0; q < 4; q++) {
            bool fx = q & 1, fy = q >> 1;
            for (int yy = 0; yy < lim; yy++) for (int xx = 0; xx < lim; xx++) {
                int x = fx ? w - 1 - xx : xx, y = fy ? h - 1 - yy : yy;
                bool expect = false;
                // what the plain edges would put here
                if (yy < MAXB && (((fy ? bot : top) >> yy) & 1)) expect = true;
                if (xx < MAXB && (((fx ? rig : lef) >> xx) & 1)) expect = true;
                if (P(x, y) != expect) c = std::max(c, std::max(xx, yy) + 1);
            }
        }
        c = std::min(c, lim);
        std::string s = "{ " + std::to_string(c) + ", " + std::to_string(bt) + ", " + std::to_string(bb) + ", " + std::to_string(bl) + ", " + std::to_string(br) + ", {";
        for (int q = 0; q < 4; q++) {
            bool fx = q & 1, fy = q >> 1; s += "{";
            for (int yy = 0; yy < 16; yy++) {
                u32 m = 0;
                if (yy < c) for (int xx = 0; xx < c; xx++) { int x = fx ? w - c + xx : xx, y = fy ? h - c + yy : yy; if (P(x, y)) m |= 1u << xx; }
                s += std::to_string(m) + "u,";
            }
            s += "},";
        }
        s += "}, " + std::to_string(top) + "u, " + std::to_string(bot) + "u, " + std::to_string(lef) + "u, " + std::to_string(rig) + "u },";
        out.push_back(s); names.push_back(name);
    };
    if (B.w) {
        int bigs[10][2] = { { 3, 0 }, { 6, 0 }, { 9, 0 }, { 12, 0 }, { 3, 3 }, { 6, 3 }, { 9, 3 }, { 12, 3 }, { 3, 6 }, { 6, 6 } };
        for (auto& b : bigs) addFrame(B, 4 + 36 * b[0], 4 + 36 * b[1], 3, 3, 32, 4, "B big " + std::to_string(b[0]) + "," + std::to_string(b[1]));
        for (int r = 0; r < 10; r++) addFrame(B, 4, 4 + 36 * r, 3, 1, 32, 4, "B strip row " + std::to_string(r));
        for (int c = 0; c < 9; c++) addFrame(B, 4 + 36 * c, 4 + 36 * 10, 1, 1, 32, 4, "B single " + std::to_string(c));
        for (int b = 0; b < 10; b++) addFrame(B, 4 + 36 * (bigs[b][0] + 1), 4 + 36 * (bigs[b][1] + 1), 1, 1, 32, 4, "B mini " + std::to_string(b));
    }
    for (int j = 0; j < 6; j++) for (int i = 0; i < 7; i++) addFrame(A, 16 + 32 * i, 80 + 32 * j, 1, 1, 32, 0, "A32 " + std::to_string(i) + "," + std::to_string(j));
    for (int j = 0; j < 8; j++) for (int i = 0; i < 13; i++) addFrame(A, 16 + 24 * i, 288 + 24 * j, 1, 1, 24, 0, "A24 " + std::to_string(i) + "," + std::to_string(j));
    // sheet C (goochie's "more frames"): 6x8 tiles of 32px, each with a "56 EF" sample text in the middle.
    // The text is painted over with the tile's interior colour, and tiles with a white interior are
    // inverted so every frame ends up as light lines around a dark inside, like the rest of the UI.
    if (C.w) {
        Img K = C;
        for (int t = 2; t < 46; t++) {
            int ox = (t % 6) * 32, oy = (t / 6) * 32;
            auto lit = [&](int x, int y) { u32 c = C.at(ox + x, oy + y); return (c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128; };
            int white = 0, n = 0;
            for (int i = 7; i <= 24; i++) { white += lit(i, 7) + lit(i, 24) + lit(7, i) + lit(24, i); n += 4; }
            bool inv = white * 2 > n;
            for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
                bool on = (x >= 8 && x < 24 && y >= 8 && y < 24) ? inv : lit(x, y);
                if (inv) on = !on;
                K.px[(oy + y) * K.w + ox + x] = on ? 0xFFFFFFFFu : 0xFF000000u;
            }
            addFrame(K, ox, oy, 1, 1, 32, 0, "C " + std::to_string(t % 6) + "," + std::to_string(t / 6) + (inv ? " inv" : ""));
        }
    }
    // goochie's sprite sheets (Guignol monsters/items, Heti's PCB RPG pack) -> src\sprites.inc
    // 320 sprites of 16x16: Guignol 0-159 then PCB 160-319, each sheet 20 per row, 8 rows
    {
        FILE* ft = fopen("src\\sprites.inc", "w"); if (!ft) return 1;
        fprintf(ft, "// generated by tools\\bake.cpp from assets\\guignol.png (0-159) and assets\\pcb.png (160-319); 16x16, bit x = pixel x\n");
        const wchar_t* files[2] = { L"assets\\guignol.png", L"assets\\pcb.png" };
        for (int s = 0; s < 2; s++) {
            Img T; bool ok = load(files[s], T);
            for (int t = 0; t < 160; t++) {
                int ox = (t % 20) * 16, oy = (t / 20) * 16; fprintf(ft, "{");
                for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = T.at(ox + x, oy + y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1 << x; } fprintf(ft, "%d,", m); }
                fprintf(ft, "},\n");
            }
        }
        // goochie's "more monsters" sheet: 4x4 sprites of 16x16 with 1px gaps (67x67) -> 320-335
        {
            Img T; bool ok = load(L"assets\\monsters2.png", T);
            for (int t = 0; t < 16; t++) {
                int ox = (t % 4) * 17, oy = (t / 4) * 17; fprintf(ft, "{");
                for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = T.at(ox + x, oy + y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1 << x; } fprintf(ft, "%d,", m); }
                fprintf(ft, "},\n");
            }
        }
        // goochie's "more creatures" sheet: 16x20 sprites of 16x16, white on transparent -> 336-655
        {
            Img T; bool ok = load(L"assets\\creatures3.png", T);
            for (int t = 0; t < 320; t++) {
                int ox = (t % 16) * 16, oy = (t / 16) * 16; fprintf(ft, "{");
                for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = T.at(ox + x, oy + y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1 << x; } fprintf(ft, "%d,", m); }
                fprintf(ft, "},\n");
            }
        }
        // goochie's items pack: items_transparent.png, 24x8 icons of 16x16 -> 656-847
        {
            Img T; bool ok = load(L"assets\\items\\items_transparent.png", T);
            for (int t = 0; t < 192; t++) {
                int ox = (t % 24) * 16, oy = (t / 24) * 16; fprintf(ft, "{");
                for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = T.at(ox + x, oy + y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1 << x; } fprintf(ft, "%d,", m); }
                fprintf(ft, "},\n");
            }
        }
        // goochie's "1bit 16px icons part-2 outlines": 21x21 icons on a 24px pitch, light ink inside each cell from (8,8) -> 848-1288
        {
            Img T; bool ok = load(L"assets\\items\\1bit 16px icons part-2 outlines.png", T);
            for (int t = 0; t < 441; t++) {
                int ox = 8 + (t % 21) * 24, oy = 8 + (t / 21) * 24; fprintf(ft, "{");
                for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = T.at(ox + x, oy + y); if ((c >> 24) >= 128 && (c & 255) >= 128) m |= 1 << x; } fprintf(ft, "%d,", m); }
                fprintf(ft, "},\n");
            }
        }
        fclose(ft); printf("bake: 1289 sprites -> src\\sprites.inc\n");
    }
    // goochie's items pack: the framed 32x32 item pictures -> src\art32.inc (name, 32 rows of u32)
    {
        FILE* fa = fopen("src\\art32.inc", "w"); if (!fa) return 1;
        fprintf(fa, "// generated by tools\\bake.cpp from assets\\items\\**\\*.png (32x32 framed item art)\n");
        const char* files[] = { "accessories\\belt", "accessories\\circlet", "accessories\\crown", "accessories\\necklace", "accessories\\ring",
            "armor\\armor_chain", "armor\\armor_plate", "armor\\boots_leather", "armor\\boots_plate", "armor\\helmet_full", "armor\\helmet_medium",
            "armor\\shield_kite", "armor\\shield_tower", "armor\\shield_round", "bag", "map", "meat", "orb", "potion", "skull", "tome_v2", "stone",
            "antidote", "egg", "apple", "magic\\staff", "magic\\wand", "tools and misc\\candle", "tools and misc\\chalice", "tools and misc\\compass",
            "tools and misc\\grapplehook", "tools and misc\\hatchet", "tools and misc\\lockpickset", "tools and misc\\pickaxe", "tools and misc\\shovel",
            "tools and misc\\telescope", "tools and misc\\mallet", "weapons\\battleaxe", "weapons\\bow", "weapons\\cleaver", "weapons\\club",
            "weapons\\dagger", "weapons\\spear", "weapons\\sword", "weapons\\sword_exotic", "weapons\\mace" };
        int n = 0;
        for (auto fn : files) {
            Img T; std::string p = std::string("assets\\items\\") + fn + ".png"; std::wstring wp(p.begin(), p.end());
            if (!load(wp.c_str(), T) || T.w != 32 || T.h != 32) continue;
            std::string nm = fn; size_t sl = nm.rfind('\\'); if (sl != std::string::npos) nm = nm.substr(sl + 1);
            fprintf(fa, "{ \"%s\", {", nm.c_str());
            for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) { u32 c = T.at(x, y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1u << x; } fprintf(fa, "%uu,", m); }
            fprintf(fa, "} },\n"); n++;
        }
        fclose(fa); printf("bake: %d item pictures -> src\\art32.inc\n", n);
    }
    {
    }
    // goochie's isometric tile pack -> src\iso.inc: 32x32 tiles, 12 per row, each a light and a dark mask
    {
        Img I; FILE* fi = fopen("src\\iso.inc", "w"); if (!fi) return 1;
        fprintf(fi, "// generated by tools\\bake.cpp from assets\\iso.png: 32x32 tiles in reading order (12 per row), { light rows, dark rows }\n");
        int n = 0;
        if (load(L"assets\\iso.png", I)) {
            for (int t = 0; t < (I.w / 32) * (I.h / 32); t++) {
                int ox = (t % 12) * 32, oy = (t / 12) * 32; std::string L = "{{", D = "{";
                for (int y = 0; y < 32; y++) {
                    u32 l = 0, d = 0;
                    for (int x = 0; x < 32; x++) { u32 c = I.at(ox + x, oy + y); if ((c >> 24) < 128) continue; int lum = ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3; if (lum >= 128) l |= 1u << x; else d |= 1u << x; }
                    L += std::to_string(l) + "u,"; D += std::to_string(d) + "u,";
                }
                fprintf(fi, "%s},%s}},\n", L.c_str(), D.c_str()); n++;
            }
        }
        if (!n) fprintf(fi, "{{0},{0}},\n");
        fclose(fi); printf("bake: %d iso tiles -> src\\iso.inc\n", n);
    }
    // goochie's big pattern / effect tiles (assets\fx\*.png, white = ink) -> src\fxpats.inc
    {
        const char* fx[10] = { "241inter0n", "242inter1n", "243inter2n", "202thread0n", "203blo0n", "204swi0n", "205whtvr0n", "211circlepart0n", "212circlepart1n", "213circlepartwave0n" };
        FILE* fq = fopen("src\\fxpats.inc", "w"); if (!fq) return 1;
        fprintf(fq, "// generated by tools\\bake.cpp from assets\\fx\\*.png: { w, h, bits... } rows packed 8 px per byte, bit x&7 = pixel\n");
        int n = 0;
        for (int i = 0; i < 10; i++) {
            Img E; std::string p = std::string("assets\\fx\\") + fx[i] + ".png"; std::wstring wp(p.begin(), p.end());
            bool ok = load(wp.c_str(), E); int w = ok ? E.w : 8, h = ok ? E.h : 8, bw = (w + 7) / 8;
            fprintf(fq, "static const u8 FXP_%d[] = { %d, %d, %d,", i, w & 255, w >> 8, h);
            for (int y = 0; y < h; y++) for (int b = 0; b < bw; b++) { int m = 0; if (ok) for (int k = 0; k < 8; k++) { int x = b * 8 + k; if (x < w) { u32 c = E.at(x, y); if ((c >> 24) >= 128 && (c & 255) >= 128) m |= 1 << k; } } fprintf(fq, "%d,", m); }
            fprintf(fq, " }; // %s\n", fx[i]); n += ok;
        }
        fprintf(fq, "static const u8* FXP[] = { FXP_0, FXP_1, FXP_2, FXP_3, FXP_4, FXP_5, FXP_6, FXP_7, FXP_8, FXP_9 };\n");
        fclose(fq); printf("bake: %d effect patterns -> src\\fxpats.inc\n", n);
    }
    // goochie's 16px pattern sheet -> src\patterns.inc: 12x20 tiles at a 24px pitch from (16,16); bit = dark ink
    {
        Img R; FILE* fp = fopen("src\\patterns.inc", "w"); if (!fp) return 1;
        fprintf(fp, "// generated by tools\\bake.cpp from assets\\patterns.png: 16x16 patterns in reading order (12 per row), bit x = dark pixel\n");
        bool ok = load(L"assets\\patterns.png", R);
        for (int t = 0; t < 240; t++) {
            int ox = 16 + (t % 12) * 24, oy = 16 + (t / 12) * 24; fprintf(fp, "{");
            for (int y = 0; y < 16; y++) { int m = 0; if (ok) for (int x = 0; x < 16; x++) { u32 c = R.at(ox + x, oy + y); if ((c >> 24) >= 128 && (c & 255) < 128) m |= 1 << x; } fprintf(fp, "%d,", m); }
            fprintf(fp, "},\n");
        }
        fclose(fp); printf("bake: 240 patterns -> src\\patterns.inc\n");
    }
    // goochie's 16px 1-bit icon sheet -> src\icons.inc (one u16 per row, bit x = pixel x)
    {
        Img D; FILE* fi = fopen("src\\icons.inc", "w"); if (!fi) return 1;
        fprintf(fi, "// generated by tools\\bake.cpp from assets\\icons-general.png: 16x16 icons, reading order, 32 per row\n");
        int n = 0;
        if (load(L"assets\\icons-general.png", D)) {
            for (int t = 0; t < (D.w / 16) * (D.h / 16); t++) {
                int ox = (t % (D.w / 16)) * 16, oy = (t / (D.w / 16)) * 16; std::string s = "{"; bool any = false;
                for (int y = 0; y < 16; y++) { u32 m = 0; for (int x = 0; x < 16; x++) { u32 c = D.at(ox + x, oy + y); if ((c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128) m |= 1u << x; } any |= m != 0; s += std::to_string(m) + ","; }
                if (!any) break;
                fprintf(fi, "%s},\n", s.c_str()); n++;
            }
        }
        if (!n) fprintf(fi, "{0},\n");
        fclose(fi); printf("bake: %d icons -> src\\icons.inc\n", n);
    }
    // goochie's player model -> src\player.inc: one 16x16 sprite (16 rows, bit x = pixel x), light pixels are the figure,
    // trimmed to its ink and set bottom-centre in the 16x16 box
    {
        Img Q; FILE* fq = fopen("src\\player.inc", "w"); if (!fq) return 1;
        fprintf(fq, "// generated by tools\\bake.cpp from assets\\player.png\n");
        u32 rows[16] = {};
        if (load(L"assets\\player.png", Q)) {
            auto on = [&](int x, int y) { u32 c = Q.at(x, y); return (c >> 24) >= 128 && ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3 >= 128; };
            int x0 = Q.w, x1 = -1, y0 = Q.h, y1 = -1;
            for (int y = 0; y < Q.h; y++) for (int x = 0; x < Q.w; x++) if (on(x, y)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
            if (x1 >= 0) {
                int w = std::min(16, x1 - x0 + 1), h = std::min(16, y1 - y0 + 1), ox = (16 - w) / 2, oy = 16 - h;
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (on(x0 + x, y1 - h + 1 + y)) rows[oy + y] |= 1u << (ox + x);
            }
        }
        for (int y = 0; y < 16; y++) fprintf(fq, "%u,", rows[y]);
        fprintf(fq, "\n"); fclose(fq); printf("bake: player -> src\\player.inc\n");
    }
    // goochie's plants & rocks sheet -> src\plants.inc: { w, h, kind, rows... } (bit x = white pixel x)
    // kind 0 rock, 1 sprout, 2 plant, 3 tall plant, 4 boulder, 5 grass tuft
    {
        Img P; FILE* fp = fopen("src\\plants.inc", "w"); if (!fp) return 1;
        fprintf(fp, "// generated by tools\\bake.cpp from assets\\plants.png\n");
        int n = 0;
        if (load(L"assets\\plants.png", P)) {
            auto on = [&](int x, int y) { u32 c = P.at(x, y); return (c >> 24) >= 128 && (c & 255) >= 128; };
            auto emit = [&](int x0, int y0, int w, int h, int kind) {
                // trim to the ink
                int a = w, b = -1, c = h, d = -1;
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (on(x0 + x, y0 + y)) { a = std::min(a, x); b = std::max(b, x); c = std::min(c, y); d = std::max(d, y); }
                if (b < 0 || (b - a + 1) * (d - c + 1) < 12) return;
                int tw = b - a + 1, th = d - c + 1;
                fprintf(fp, "{%d,%d,%d,{", tw, th, kind);
                for (int y = 0; y < th; y++) { u32 m = 0; for (int x = 0; x < tw; x++) if (on(x0 + a + x, y0 + c + y)) m |= 1u << x; fprintf(fp, "%uu,", m); }
                fprintf(fp, "}},\n"); n++;
            };
            // top row (y 11..27): split on empty columns; the left ones are rocks, the rest sprouts
            { int x = 0; while (x < P.w) { auto colOn = [&](int cx) { for (int y = 11; y < 28; y++) if (on(cx, y)) return true; return false; };
                if (!colOn(x)) { x++; continue; } int s = x; while (x < P.w && colOn(x)) x++; emit(s, 11, x - s, 17, s < 120 ? 0 : 1); } }
            // middle rows: 16 px cells at x = 10 + 16k, rows y 35..50 and 51..66; a plant crossing the seam is one tall plant
            for (int k = 0; k < 16; k++) {
                int cx = 10 + 16 * k; bool seam = false;
                for (int x = 0; x < 16; x++) if (on(cx + x, 50) && on(cx + x, 51)) seam = true;
                if (seam) emit(cx, 28, 16, 39, 3);
                else { emit(cx, 28, 16, 23, 2); emit(cx, 51, 16, 16, 2); }
            }
            emit(266, 28, 32, 40, 4);   // the big boulder on the right
            // grass tufts along the bottom: 16 px cells
            for (int k = 0; k < 18; k++) emit(10 + 16 * k, 72, 16, 22, 5);
        }
        if (!n) fprintf(fp, "{1,1,0,{0}},\n");
        fclose(fp); printf("bake: %d plants -> src\\plants.inc\n", n);
    }
    FILE* f = fopen("src\\frames.inc", "w"); if (!f) return 1;
    fprintf(f, "// generated by tools\\bake.cpp from assets\\frames_1-bit.png and assets\\frames-32-4.png\n");
    fprintf(f, "// c, top/bottom/left/right band depth, corner bitmaps TL TR BL BR (16 rows each), edge patterns\n");
    for (size_t i = 0; i < out.size(); i++) fprintf(f, "/* %3d %s */ %s\n", (int)i, names[i].c_str(), out[i].c_str());
    fclose(f);
    printf("bake: %d frames -> src\\frames.inc\n", (int)out.size());
    return 0;
}
