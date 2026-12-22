// Developer tool: zoomed sheets and facts about the three later packs, into test_results\. Runs in build.bat when obj\look_packs exists.
#include "img.h"
static const std::string A = "assets\\8bitadventure\\", R = "assets\\RPG_fantasy_tilesets\\", B = "assets\\gb_assets\\";
typedef std::vector<u32> Key;
static Key keyOf(const Img& im, int px, int py, int n = 16) { Key k(n * n); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) k[y * n + x] = im.at(px + x, py + y); return k; }
static int d2(u32 a, u32 b) { if (a == b) return 0; if (a == CLEAR || b == CLEAR) return 60000; int r = (int)(a >> 16) - (int)(b >> 16), g = (int)(a >> 8 & 255) - (int)(b >> 8 & 255), l = (int)(a & 255) - (int)(b & 255); return r * r + g * g + l * l; }
static std::set<u32> colors(const Img& im) { std::set<u32> s; for (u32 c : im.px) if (c != CLEAR) s.insert(c); return s; }
// a sheet with 2 px gaps packed tight
static Img tight(const Img& s) { Img o; int c = (s.w - 2) / 18, r = (s.h - 2) / 18; if (c * 18 + 2 < s.w) c++; if (r * 18 + 2 < s.h) r++; o.make(c * 16, r * 16); for (int y = 0; y < r; y++) for (int x = 0; x < c; x++) o.blit(s, 2 + x * 18, 2 + y * 18, 16, 16, x * 16, y * 16); return o; }
static void parts(const Img& m, const char* n, int cw, int ch, int k, int g = 16) { for (int y = 0, j = 0; y < m.h; y += ch, j++) for (int x = 0, i = 0; x < m.w; x += cw, i++) savePNG("test_results\\look_" + std::string(n) + "_" + std::to_string(i) + std::to_string(j) + ".png", m, x, y, std::min(cw, m.w - x), std::min(ch, m.h - y), k, g); }
int main() {
    CoInitializeEx(0, COINIT_MULTITHREADED); CreateDirectoryA("test_results", 0);
    Img over, in, mov, map; loadPNG(A + "Tiles\\Overworld\\_overworld_tiles.png", over); loadPNG(A + "Tiles\\Indoors\\_indoor_tiles.png", in); loadPNG(A + "Tiles\\Animated\\_moving_tiles.png", mov); loadPNG(A + "HD Art\\sample map.png", map);
    Img to = tight(over), ti = tight(in), tm = tight(mov); printf("tight: over %dx%d, in %dx%d, moving %dx%d tiles\n", to.w / 16, to.h / 16, ti.w / 16, ti.h / 16, tm.w / 16, tm.h / 16);
    // how well do gap positions fit? count the opaque pixels that fall in the gaps
    { int bad = 0; for (int y = 0; y < over.h; y++) for (int x = 0; x < over.w; x++) if (over.at(x, y) != CLEAR && ((x + 16) % 18 >= 16 || (y + 16) % 18 >= 16)) bad++; printf("over: %d px in the gaps; ", bad); bad = 0; for (int y = 0; y < in.h; y++) for (int x = 0; x < in.w; x++) if (in.at(x, y) != CLEAR && ((x + 16) % 18 >= 16 || (y + 16) % 18 >= 16)) bad++; printf("in: %d\n", bad); }
    { std::set<Key> loose; for (auto& f : listFiles(A + "Tiles\\Overworld", ".png")) { Img m; if (f[0] != '_' && loadPNG(A + "Tiles\\Overworld\\" + f, m)) loose.insert(keyOf(m, 0, 0)); } int hit = 0; std::set<Key> s; for (int y = 0; y < to.h; y += 16) for (int x = 0; x < to.w; x += 16) { Key k = keyOf(to, x, y); s.insert(k); hit += (int)loose.count(k); } int lost = 0; for (auto& k : loose) lost += !s.count(k); printf("over: %d of the packed tiles are loose files, %d loose ones aren't on the sheet\n", hit, lost); }
    auto cs = colors(over), cm = colors(map); printf("sheet colors:"); for (u32 c : cs) printf(" %06X", c); printf("\nmap colors:"); for (u32 c : cm) { int n = 0; for (u32 q : map.px) n += q == c; u32 b = 0; int bd = 1 << 30; for (u32 q : cs) if (d2(q, c) < bd) { bd = d2(q, c); b = q; } printf(" %06X:%d>%06X(%d)", c, n, b, bd); } printf("\n");
    // the map in the sheet's colors; the grid is where the fewest different tiles are
    std::map<u32, u32> near_; for (u32 c : cm) { int bd = 1 << 30; for (u32 q : cs) if (d2(q, c) < bd) { bd = d2(q, c); near_[c] = q; } } for (u32& p : map.px) if (p != CLEAR) p = near_[p];
    int best = 1 << 30, bx = 0, by = 0; for (int oy = 0; oy < 16; oy++) for (int ox = 0; ox < 16; ox++) { std::set<Key> u; for (int y = oy; y + 16 <= map.h; y += 16) for (int x = ox; x + 16 <= map.w; x += 16) u.insert(keyOf(map, x, y)); if ((int)u.size() < best) { best = (int)u.size(); bx = ox; by = oy; } } printf("grid at %d,%d: %d different tiles\n", bx, by, best);
    struct T { Key k; const char* s; int x, y; }; std::vector<T> all; const Img* S[3] = { &to, &tm, &ti }; const char* N[3] = { "over", "moving", "in" }; for (int i = 0; i < 3; i++) for (int y = 0; y < S[i]->h; y += 16) for (int x = 0; x < S[i]->w; x += 16) { Key k = keyOf(*S[i], x, y); bool any = false; for (u32 c : k) any |= c != CLEAR; if (any) all.push_back({ k, N[i], x / 16, y / 16 }); }
    std::map<Key, int> u; for (int y = by; y < map.h; y += 16) for (int x = bx; x + 16 <= map.w; x += 16) u[keyOf(map, x, y)]++;
    int exact = 0, close = 0; std::vector<std::pair<Key, T*>> odd; for (auto& e : u) { int bd = 1 << 30; T* bt = 0; for (auto& t : all) { int d = 0; for (int i = 0; i < 256; i++) d += e.first[i] != t.k[i]; if (d < bd) { bd = d; bt = &t; } } if (!bd) exact++; else if (bd < 40) close++; if (bd) odd.push_back({ e.first, bt }); }
    printf("%d different: %d exact, %d within 40 px, %d further\n", (int)u.size(), exact, close, (int)odd.size() - close);
    Img oi; oi.make(16 * 2 * 12, 16 * (((int)odd.size() + 11) / 12)); for (size_t i = 0; i < odd.size(); i++) for (int p = 0; p < 256; p++) { oi.set((int)(i % 12) * 32 + p % 16, (int)(i / 12) * 16 + p / 16, odd[i].first[p]); oi.set((int)(i % 12) * 32 + 16 + p % 16, (int)(i / 12) * 16 + p / 16, odd[i].second->k[p]); } parts(oi, "odd", 384, 288, 3);
    parts(to, "to", 176, 144, 7); parts(ti, "ti", 144, 176, 6); parts(tm, "tm", 176, 176, 6);
    return 0;
}
