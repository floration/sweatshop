// Build step: packs the three card sheets into src\art.inc. Per theme: color count, colors (r,g,b), then runs of (length-1)<<4 | color.
#include "img.h"
int main() {
    if (FAILED(CoInitializeEx(0, COINIT_MULTITHREADED))) return 1;
    std::vector<u8> out;
    for (const char* t : { "light", "dark", "standard" }) {
        Img im; std::string p = std::string("assets\\pack\\output\\") + t + "\\full_0_top\\horizontal.png";
        if (!loadPNG(p, im) || im.w != 672 || im.h != 448) { printf("bake: %s is missing or not 672x448\n", p.c_str()); return 1; }
        std::vector<u32> pal; std::vector<u8> idx;
        for (u32 c : im.px) { size_t k = std::find(pal.begin(), pal.end(), c) - pal.begin(); if (k == pal.size()) pal.push_back(c); if (k > 15 || c == CLEAR) { printf("bake: %s has see-through pixels or too many colors\n", t); return 1; } idx.push_back((u8)k); }
        out.push_back((u8)pal.size()); for (u32 c : pal) { out.push_back(c >> 16); out.push_back(c >> 8 & 255); out.push_back(c & 255); }
        for (size_t i = 0; i < idx.size();) { size_t e = i; while (e < idx.size() && e - i < 16 && idx[e] == idx[i]) e++; out.push_back((u8)((e - i - 1) << 4 | idx[i])); i = e; }
    }
    FILE* f = fopen("src\\art.inc", "w"); if (!f) return 1;
    for (size_t i = 0; i < out.size(); i++) fprintf(f, "%d,%s", out[i], i % 32 == 31 ? "\n" : "");
    fclose(f); printf("bake: %d bytes of cards\n", (int)out.size()); return 0;
}
