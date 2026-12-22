#pragma once
// Whole-game palettes: every color on the screen is traded for one from the chosen set. The art keeps its own
// colors underneath. The set is picked in the game with P or in the editor's PALETTES tab and kept in link_palette.txt.
// More sets: palettes\*.hex next to the exe, one RRGGBB a line.
#include <unordered_map>
#include <set>
struct Master { std::string name; std::vector<u32> c; };
static std::vector<Master> g_masters = { { "ORIGINAL", {} }, { "GOOCHIE 64", {
    0xFFFFCC, 0xCCCC99, 0x999966, 0x666633, 0x333300, 0x666600, 0x999933, 0xCCCC66, 0xFFFF99, 0xFFFF66, 0xCCCC33, 0x999900,
    0xCCFF99, 0x99CC66, 0x669933, 0x336600, 0x003300, 0x336633, 0x669966, 0x99CC99, 0xCCFFCC, 0xCCFFFF, 0x99CCCC, 0x669999,
    0x336666, 0x003333, 0x000033, 0x333366, 0x666699, 0x9999CC, 0xFFCCFF, 0xCC99CC, 0x996699, 0x663366, 0x330033, 0x660033,
    0x990033, 0xCC3333, 0xFF6633, 0xFF9966, 0xFFCCCC, 0xCC9999, 0x996666, 0x663333, 0x996600, 0xCC9933, 0xFFCC66, 0xFFCC99,
    0xCC9966, 0x996633, 0x663300, 0xCC9900, 0xFFCC00, 0xFF9900, 0xCC6600, 0x993300, 0x660000, 0x330000, 0x000000, 0x333333,
    0x666666, 0x999999, 0xCCCCCC, 0xFFFFFF } } };
static int g_swap = 0; static unsigned g_swapSaid = 0; static bool g_swapSay = false; static std::string g_swapPath;
static std::unordered_map<u32, u32> g_swapArt, g_swapAny;   // the art's colors, settled together; anything else, one by one

struct Lab { float l, a, b; };
static Lab labOf(u32 c) {   // Oklab: distances in it are close to how different colors look
    auto lin = [](int v) { float f = v / 255.f; return f <= .04045f ? f / 12.92f : powf((f + .055f) / 1.055f, 2.4f); }; float r = lin(c >> 16 & 255), g = lin(c >> 8 & 255), b = lin(c & 255);
    float l = cbrtf(.4122215f * r + .5363325f * g + .0514460f * b), m = cbrtf(.2119035f * r + .6806995f * g + .1073970f * b), s = cbrtf(.0883025f * r + .2817188f * g + .6299787f * b);
    return { .2104543f * l + .7936178f * m - .0040720f * s, 1.9779985f * l - 2.4285922f * m + .4505937f * s, .0259040f * l + .7827718f * m - .8086758f * s };
}
static float labDist(const Lab& p, const Lab& q) { float l = p.l - q.l, a = p.a - q.a, b = p.b - q.b; return l * l + a * a + b * b; }
static u32 swapAny(u32 c) {
    if (!g_swap) return c; auto f = g_swapAny.find(c); if (f != g_swapAny.end()) return f->second;
    // a plain gray goes to a gray if the set has some: near black, the nearest color of all can be a dark red
    auto gray = [](u32 v) { return (v >> 16 & 255) == (v & 255) && (v >> 8 & 255) == (v & 255); }; int grays = 0; for (u32 m : g_masters[g_swap].c) grays += gray(m); bool only = gray(c) && grays > 2;
    Lab q = labOf(c); float bd = 1e9f; u32 best = c; for (u32 m : g_masters[g_swap].c) { if (only && !gray(m)) continue; float d = labDist(q, labOf(m)); if (d < bd) { bd = d; best = m; } }
    if (g_swapAny.size() > 60000) g_swapAny.clear(); return g_swapAny[c] = best;
}
static u32 swapArt(u32 c) { if (!g_swap) return c; auto f = g_swapArt.find(c); return f != g_swapArt.end() ? f->second : swapAny(c); }
// Gives each color of the art the nearest one in the set. One color always turns into the same one, so tiles still meet
// without seams, and colors that share a tile stay apart where the set has room for it, so drawings keep their lines.
static void refreshSwap() {
    static u32 was = 0; if (!g_swap) { was = 0; return; }
    u32 h = 2166136261u ^ (u32)g_swap; for (auto& p : P.pals) for (u32 c : p.c) h = (h ^ c) * 16777619u; h |= 1; if (h == was) return; was = h;
    g_swapArt.clear(); g_swapAny.clear(); const std::vector<u32>& set = g_masters[g_swap].c; std::map<u32, int> id; std::vector<u32> col;
    for (auto& p : P.pals) for (u32 c : p.c) if (id.emplace(c, (int)col.size()).second) col.push_back(c);
    std::vector<std::set<int>> with(col.size()); for (auto& p : P.pals) for (u32 a : p.c) for (u32 b : p.c) if (a != b) with[id[a]].insert(id[b]);
    std::vector<Lab> ms; for (u32 m : set) ms.push_back(labOf(m)); std::vector<int> pick(col.size(), 0);
    auto choose = [&](int i, float apart) { Lab q = labOf(col[i]); float bd = 1e9f; int b = 0; for (size_t k = 0; k < set.size(); k++) { float d = labDist(q, ms[k]); if (apart > 0) for (int j : with[i]) if (pick[j] == (int)k) d += apart; if (d < bd) { bd = d; b = (int)k; } } bool ch = pick[i] != b; pick[i] = b; return ch; };
    for (size_t i = 0; i < col.size(); i++) choose((int)i, 0);
    for (int n = 0; n < 20; n++) { bool ch = false; for (size_t i = 0; i < col.size(); i++) ch |= choose((int)i, .02f); if (!ch) break; }
    for (size_t i = 0; i < col.size(); i++) g_swapArt[col[i]] = set[pick[i]];
}
// what the art's own drawing didn't cover: text, hearts' shadows, fades
static void swapScreen(u32* px, int stride, int w, int h) { if (!g_swap) return; u32 a = 0, b = swapAny(0); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32& c = px[y * stride + x]; if (c != a) { a = c; b = swapAny(c); } c = b; } }
static void setSwap(int i) {
    int n = (int)g_masters.size(); g_swap = (i % n + n) % n; g_swapArt.clear(); g_swapAny.clear(); refreshSwap(); g_swapSaid = g_tick; g_swapSay = true;
    if (!g_swapPath.empty()) if (FILE* f = fopen(g_swapPath.c_str(), "w")) { fputs(g_masters[g_swap].name.c_str(), f); fclose(f); }
}
static void loadSwaps(const std::string& dir) {
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "palettes\\*.hex").c_str(), &fd); std::vector<std::string> names;
    if (h != INVALID_HANDLE_VALUE) { do names.push_back(fd.cFileName); while (FindNextFileA(h, &fd)); FindClose(h); } std::sort(names.begin(), names.end());
    for (auto& n : names) {
        FILE* f = fopen((dir + "palettes\\" + n).c_str(), "r"); if (!f) continue; Master m; m.name = n.substr(0, n.size() - 4); for (char& c : m.name) c = (char)toupper((unsigned char)c); char b[256];
        while (fgets(b, sizeof b, f) && m.c.size() < 256) { const char* s = b; while (*s == ' ' || *s == '#') s++; int k = 0; while (isxdigit((unsigned char)s[k])) k++; if (k == 6) m.c.push_back((u32)strtoul(s, 0, 16)); }
        fclose(f); if (!m.c.empty()) g_masters.push_back(m);
    }
    if (FILE* f = fopen((dir + "link_palette.txt").c_str(), "r")) { char b[256] = ""; if (fgets(b, sizeof b, f)) { b[strcspn(b, "\r\n")] = 0; for (size_t i = 0; i < g_masters.size(); i++) if (g_masters[i].name == b) g_swap = (int)i; } fclose(f); }
    g_swapPath = dir + "link_palette.txt"; refreshSwap();
}
