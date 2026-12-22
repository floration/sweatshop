// Developer tool: looks at the asset packs and writes zoomed sheets and facts into test_results\.
#include "img.h"
static const std::string Z = "assets\\zink\\Legend_of_Zink_Asset_Pack\\", I = "assets\\ice\\LOZ_Ice_Zone_Asset_Pack_Update\\";

static int cellColours(const Img& im, int cx, int cy, bool& hole) {
    std::set<u32> s; hole = false;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { u32 c = im.at(cx * 8 + x, cy * 8 + y); if (c == CLEAR) hole = true; else s.insert(c); }
    return (int)s.size();
}
static void stats(const std::string& name, const Img& im) {
    int hist[9] = {}, holes4 = 0;
    for (int y = 0; y < im.h / 8; y++) for (int x = 0; x < im.w / 8; x++) { bool hole; int n = cellColours(im, x, y, hole); hist[std::min(n, 8)]++; if (hole && n >= 4) holes4++; }
    if (hist[5] || hist[6] || hist[7] || hist[8] || holes4 || im.w % 8 || im.h % 8 || im.w > 600) printf("%s %dx%d colours/cell 1:%d 2:%d 3:%d 4:%d 5:%d 6:%d 7:%d 8+:%d, 4 colours plus holes:%d\n", name.c_str(), im.w, im.h, hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7], hist[8], holes4);
}
typedef std::vector<u32> Key;
static Key keyOf(const Img& im, int px, int py) { Key k(64); for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) k[y * 8 + x] = im.at(px + x, py + y); return k; }

int main() {
    CoInitializeEx(0, COINIT_MULTITHREADED); CreateDirectoryA("test_results", 0);
    Img base, ice; loadPNG(Z + "Tiles\\tileBaseTileset.png", base); loadPNG(I + "Tiles\\tileIceZoneTileset.png", ice);
    stats("base", base); stats("ice", ice);
    for (int y = 0; y < 2; y++) for (int x = 0; x < 3; x++) savePNG("test_results\\base_" + std::to_string(x) + std::to_string(y) + ".png", base, x * 272, y * 216, 272, 216, 4, 16);
    for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) savePNG("test_results\\ice_" + std::to_string(x) + std::to_string(y) + ".png", ice, x * 320, y * 192, 320, 192, 4, 16);
    Img fr; loadPNG("uploads\\frames_1-bit.png", fr); savePNG("test_results\\frames_right.png", fr, 264, 8, 192, 128, 5, 8); savePNG("test_results\\frames_32.png", fr, 8, 72, 240, 208, 5, 8);
    const char* dirs[] = { "Collectables\\PNG\\", "Effects\\PNG\\", "Enemies\\PNG\\", "HUD\\PNG\\", "NPCs\\PNG\\", "Props\\PNG\\", "Tiles\\Interactable_Tiles\\PNG\\", "Tiles\\Menu_Icons\\", "Zink\\PNG\\Zink_Weapons_and_Shield\\" };
    std::vector<Img> all; std::vector<std::string> names;
    for (int p = 0; p < 2; p++) for (auto d : dirs) for (auto& f : listFiles((p ? I : Z) + d, ".png")) { Img m; if (loadPNG((p ? I : Z) + d + f, m)) { stats(f, m); if (m.w < 600) { all.push_back(m); names.push_back(f); } } }
    // contact sheet, in listing order, wrapped by row
    { Img s; s.make(640, 2400, 0x20303A); int x = 0, y = 0, rh = 0; for (size_t i = 0; i < all.size(); i++) { if (x + all[i].w > 640) { x = 0; y += rh + 2; rh = 0; } s.blit(all[i], 0, 0, all[i].w, all[i].h, x, y); printf("%s@%d,%d ", names[i].c_str(), x, y); x += all[i].w + 4; rh = std::max(rh, all[i].h); }
      printf("\n"); for (int k = 0; k * 300 < y + rh; k++) savePNG("test_results\\sprites_" + std::to_string(k) + ".png", s, 0, k * 300, 640, 300, 2); }
    // do the example layouts come apart into tileset cells?
    std::map<Key, int> pool;
    for (int y = 0; y < base.h; y += 8) for (int x = 0; x < base.w; x += 8) pool.emplace(keyOf(base, x, y), 1);
    for (int y = 0; y < ice.h; y += 8) for (int x = 0; x < ice.w; x += 8) pool.emplace(keyOf(ice, x, y), 2);
    int k = 0;
    for (int p = 0; p < 2; p++) { std::string d = (p ? I : Z) + "Tiles\\Layout_Examples\\"; for (auto& f : listFiles(d, ".png")) { Img m; loadPNG(d + f, m); int hit = 0, n = 0; std::set<Key> miss; for (int y = 0; y + 8 <= m.h; y += 8) for (int x = 0; x + 8 <= m.w; x += 8) { Key q = keyOf(m, x, y); n++; if (pool.count(q)) hit++; else miss.insert(q); } printf("layout %s: %d of %d cells found, %d new ones\n", f.c_str(), hit, n, (int)miss.size()); k++; } }
    FonFont F; if (!loadFon("uploads\\Zeldadx.fon", F, true)) printf("font: could not read it\n");
    Img t; t.make(16 * 12, 16 * 12, 0x203040); for (int c = 0; c < 256; c++) for (int y = 0; y < F.h; y++) for (int x = 0; x < F.g[c].w; x++) if (F.g[c].rows[y] >> (7 - x) & 1) t.set((c % 16) * 12 + x, (c / 16) * 12 + y, 0xFFFFFF);
    savePNG("test_results\\font.png", t, 0, 0, t.w, t.h, 4); printf("widths:"); for (int c = 32; c < 127; c++) printf(" %c%d", c, F.g[c].w); printf("\n");
    return 0;
}
