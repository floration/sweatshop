// Developer tool: zoomed pictures of asset files with a 16 px grid, and facts about them, into test_results\look_*.png.
// build.bat runs it instead of building when obj\look_only exists. Each line of that file: zoom path-of-a-png-or-folder
#include "img.h"
static int g_n = 0;
static void one(const std::string& path, int k) {
    Img m; if (!loadPNG(path, m)) { printf("can't read %s\n", path.c_str()); return; }
    std::map<u32, int> c; int clear = 0; for (u32 p : m.px) if (p == CLEAR) clear++; else c[p]++;
    printf("%02d %dx%d %s: %d colors", g_n, m.w, m.h, path.c_str(), (int)c.size()); if (c.size() <= 12) for (auto& e : c) printf(" %06X:%d", e.first, e.second); if (clear) printf(" clear:%d", clear); printf("\n");
    if (k > 0) { int cw = 1200 / k / 16 * 16, ch = 1040 / k / 16 * 16; for (int y = 0, j = 0; y < m.h; y += ch, j++) for (int x = 0, i = 0; x < m.w; x += cw, i++) { char n[64]; sprintf_s(n, "test_results\\look_%02d_%d%d.png", g_n, i, j); savePNG(n, m, x, y, std::min(cw, m.w - x), std::min(ch, m.h - y), k, 16); } }
    g_n++;
}
int main() {
    CoInitializeEx(0, COINIT_MULTITHREADED); CreateDirectoryA("test_results", 0); FILE* f = fopen("obj\\look_only", "r"); if (!f) return 0; char l[600];
    while (fgets(l, sizeof l, f)) {
        std::string s = l; while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); size_t q = s.find(' '); if (q == std::string::npos) continue; int k = atoi(s.c_str()); s = s.substr(q + 1);
        if (s.size() > 4 && s.compare(s.size() - 4, 4, ".png") == 0) one(s, k); else { if (s.back() != '\\') s += '\\'; for (auto& n : listFiles(s, ".png")) one(s + n, k); }
    }
    fclose(f); return 0;
}
