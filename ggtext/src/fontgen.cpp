// fontgen.cpp - turns the drawing code and letter tables in src/imported into TrueType fonts in memory.
//   imported/smith      the "fonts" project: 160 genre fonts and 100 for anything, x 5 cuts, each letter drawn from pen strokes
//   imported/sets_*     the console fonts of "thesetthatcontainsallsets": 12 consoles x 16 fonts
//   imported/font_*     letter tables drawn by hand inside the other projects' source code
// No windows.h in here: its macros clash with names in the imported code.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "fontgen.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <thread>

// The imported code has big lookup tables (std::map) at file scope. With MSVC their setup is put off until a font is first
// needed, so an editor that never leaves Consolas doesn't pay for them.
#ifdef _MSC_VER
#pragma section(".fgen$a", read)
#pragma section(".fgen$z", read)
typedef int(__cdecl* InitFn)();
__declspec(allocate(".fgen$a")) static const InitFn g_initA[] = { 0 };
__declspec(allocate(".fgen$z")) static const InitFn g_initZ[] = { 0 };
#pragma warning(disable : 4075 4244 4267 4305 4505 4456 4457 4458 4459)
static int __cdecl atexitLater(void(__cdecl*)(void)) { return 0; }    // these live until the process ends
#pragma init_seg(".fgen$m", atexitLater)
static void lateInit() { for (const InitFn* f = g_initA; f < g_initZ + 1; f++) if (*f) (*f)(); }
#else
static void lateInit() {}
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#endif

namespace smith {
#include "imported/smith/core.h"
}
namespace sets {
using std::string; using std::vector;
typedef uint32_t u32; typedef uint8_t u8; typedef uint16_t u16;
enum Con { ARCADE, NES, SNES, N64, WII, PS1, PS2, PS3, PSX, GB, DS, DC, NCON };
static const char* CON_NAME[NCON] = { "Arcade cabinet", "NES", "SNES", "N64", "Wii", "PS1", "PS2", "PS3", "PSX", "Game Boy", "DS", "Dreamcast" };
static bool is2D(int c) { return c == ARCADE || c == NES || c == SNES || c == GB || c == DS; }
static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float sat(float x) { return clampf(x, 0, 1); }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static float fract(float x) { return x - floorf(x); }
static u32 hash3(u32 a, u32 b, u32 c) {
    u32 h = a * 374761393u + b * 668265263u + c * 2147483647u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return h ^ (h >> 15);
}
static float rnd(int a, int b, int c) { return (hash3((u32)a, (u32)b, (u32)c) & 0xFFFFFF) / 16777216.0f; }
struct C3 { float r, g, b; };
static C3 hexc(u32 h) { return { ((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f }; }
static vector<string> split(const string& s, char c) {
    vector<string> r; string cur;
    for (char ch : s) if (ch == c) { r.push_back(cur); cur.clear(); } else cur += ch;
    r.push_back(cur); return r;
}
static vector<string> words(const string& s) { vector<string> r; for (auto& w : split(s, ' ')) if (w.size()) r.push_back(w); return r; }
struct KV {
    std::map<string, string> m;
    KV() {}
    KV(const string& s) { for (auto& w : words(s)) { size_t e = w.find('='); if (e != string::npos) m[w.substr(0, e)] = w.substr(e + 1); else m[w] = "1"; } }
    float f(const char* k, float d) const { auto i = m.find(k); return i == m.end() ? d : (float)atof(i->second.c_str()); }
    int i(const char* k, int d) const { return (int)lroundf(f(k, (float)d)); }
    string s(const char* k, const char* d = "") const { auto i = m.find(k); return i == m.end() ? d : i->second; }
    u32 hex(const char* k, u32 d) const { auto i = m.find(k); return i == m.end() ? d : (u32)strtoul(i->second.c_str(), 0, 16); }
};
#include "imported/sets_data.h"
#include "imported/sets_core.h"
}
#include "imported/tables.h"

namespace fontgen {
using smith::TTGlyph; using smith::V2;
const char* const CUTS[5] = { "Regular", "Bold", "Light", "Condensed", "Loose" };
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// ---------------------------------------------------------------- threads
static void pfor(int n, const std::function<void(int)>& fn) {
    int k = std::min(n, (int)std::max(1u, std::thread::hardware_concurrency()));
    if (k <= 1) { for (int i = 0; i < n; i++) fn(i); return; }
    std::atomic<int> next{ 0 }; std::vector<std::thread> t;
    for (int i = 0; i < k; i++) t.emplace_back([&] { for (int j; (j = next++) < n;) fn(j); });
    for (auto& x : t) x.join();
}

// ---------------------------------------------------------------- outlines from polygons on a whole-number grid
// Neighbouring cells share an edge in opposite directions; those cancel out and what is left is the outline.
typedef std::pair<int, int> P2;
struct Cells {
    std::vector<std::vector<P2>> polys;      // clockwise with y up
    void box(int x0, int y0, int x1, int y1) { polys.push_back({ { x0, y0 }, { x0, y1 }, { x1, y1 }, { x1, y0 } }); }
};
static void traceCells(const Cells& c, int sx, int sy, int dx, TTGlyph& g) {
    std::map<std::pair<P2, P2>, int> e;
    for (auto& p : c.polys) for (size_t i = 0; i < p.size(); i++) {
        P2 a = p[i], b = p[(i + 1) % p.size()]; auto r = e.find({ b, a });
        if (r != e.end()) { if (--r->second == 0) e.erase(r); } else e[{ a, b }]++;
    }
    std::map<P2, std::vector<P2>> nx; for (auto& q : e) for (int k = 0; k < q.second; k++) nx[q.first.first].push_back(q.first.second);
    while (!nx.empty()) {
        P2 s = nx.begin()->first, p = s; std::vector<P2> l; int px = 0, py = 0;
        do {
            auto it = nx.find(p); if (it == nx.end()) break;
            auto& v = it->second; size_t k = 0;
            if (v.size() > 1 && (px || py)) for (size_t i = 0; i < v.size(); i++) if (px * (v[i].second - p.second) - py * (v[i].first - p.first) < 0) k = i;   // turn right: corners that touch stay apart
            P2 q = v[k]; v.erase(v.begin() + k); if (v.empty()) nx.erase(it);
            l.push_back(p); px = q.first - p.first; py = q.second - p.second; p = q;
        } while (p != s);
        smith::Contour o; size_t n = l.size();
        for (size_t i = 0; i < n; i++) {
            P2 a = l[(i + n - 1) % n], b = l[i], d = l[(i + 1) % n];
            if ((b.first - a.first) * (d.second - b.second) == (b.second - a.second) * (d.first - b.first)) continue;   // straight on
            o.push_back({ b.first * sx + dx, b.second * sy, true });
        }
        if (o.size() >= 3) g.c.push_back(o);
    }
}

// ---------------------------------------------------------------- outlines from a distance function (positive inside, font units)
static void traceField(const std::function<float(float, float)>& f, float x0, float y0, float x1, float y1, TTGlyph& g, float shear = 0, float tol = 1.1f) {
    const float h = 5; int nx = (int)ceilf((x1 - x0) / h) + 1, ny = (int)ceilf((y1 - y0) / h) + 1;
    std::vector<float> F((size_t)nx * ny);
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) F[(size_t)j * nx + i] = i == 0 || j == 0 || i == nx - 1 || j == ny - 1 ? -h : f(x0 + i * h, y0 + j * h);
    std::vector<std::vector<V2>> loops; smith::march(F, nx, ny, x0, y0, h, loops);
    if (shear != 0) for (auto& l : loops) for (V2& q : l) q.x += q.y * shear;
    smith::addOutline(loops, tol, h, g);
}
struct Seg { float ax, ay, bx, by, ra, rb; };
static float segDist(const Seg& s, float x, float y) {      // positive inside
    float dx = s.bx - s.ax, dy = s.by - s.ay, l = dx * dx + dy * dy, t = l > 0 ? clampf(((x - s.ax) * dx + (y - s.ay) * dy) / l, 0, 1) : 0;
    float ex = x - s.ax - dx * t, ey = y - s.ay - dy * t; return s.ra + (s.rb - s.ra) * t - sqrtf(ex * ex + ey * ey);
}
static void traceSegs(const std::vector<Seg>& S, float u, float base, TTGlyph& g) {      // S in drawing units with y down, u font units each
    if (S.empty()) return;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (const Seg& s : S) { float r = std::max(s.ra, s.rb) + 0.05f; x0 = std::min({ x0, s.ax - r, s.bx - r }); x1 = std::max({ x1, s.ax + r, s.bx + r }); y0 = std::min({ y0, s.ay - r, s.by - r }); y1 = std::max({ y1, s.ay + r, s.by + r }); }
    traceField([&](float X, float Y) { float x = X / u, y = base - Y / u, m = -9; for (const Seg& s : S) m = std::max(m, segDist(s, x, y)); return m * u; }, x0 * u - 12, (base - y1) * u - 12, x1 * u + 12, (base - y0) * u + 12, g);
}

// ---------------------------------------------------------------- the hand-drawn tables
// Every table becomes rows of characters first; the font's own quirks (slant, corner cuts, doubled pixels) are applied after.
typedef std::vector<std::string> Rows;
struct Drawn {
    const char* name; const char* from; int cap, desc, space, gap;      // rows of a capital, rows below the line, widths in cells
    std::function<void(std::map<int, Rows>&)> load; int style;
};
enum { PLAIN, REDLINE_, SCORE_, SHOVEL_, KNIFE_, WATER_, OFFAL_, EPHEM_, VINE_, BAGUETTE_, SLIP_, SLIPLIGHT_ };
static Rows cutRows(const char* s, char sep) { Rows r(1); for (; *s; s++) if (*s == sep) r.push_back(""); else r.back() += *s; return r; }
template <class T> static void loadSep(const T& t, char sep, std::map<int, Rows>& m) { for (auto& g : t) m[g.c] = cutRows(g.s, sep); }
template <class T> static void loadArr(const T& t, int n, std::map<int, Rows>& m) { for (auto& g : t) { Rows r; for (int i = 0; i < n; i++) r.push_back(g.r[i] ? g.r[i] : ""); m[g.c] = r; } }
template <class T> static void loadBits(const T& t, std::map<int, Rows>& m) { for (auto& g : t) { Rows r; for (int i = 0; i < 7; i++) { std::string s; for (int k = 4; k >= 0; k--) s += g.r[i] >> k & 1 ? '#' : '.'; r.push_back(s); } m[g.c] = r; } }
template <class T> static void loadFlat(const T& t, std::map<int, Rows>& m) { for (auto& g : t) { Rows r; std::string s = g.s; for (int i = 0; i < 7; i++) { std::string q = s.size() >= (size_t)(i + 1) * 5 ? s.substr(i * 5, 5) : ""; for (char& c : q) if (c == ' ') c = '.'; r.push_back(q); } m[g.c] = r; } }
static void trimSides(std::map<int, Rows>& m) {
    for (auto& g : m) {
        size_t a = 99, b = 0; for (auto& r : g.second) for (size_t i = 0; i < r.size(); i++) if (r[i] != '.' && r[i] != ' ') { a = std::min(a, i); b = std::max(b, i + 1); }
        if (a < b) for (auto& r : g.second) { r.resize(std::max(r.size(), b), '.'); r = r.substr(a, b - a); }
    }
}
static const std::vector<Drawn>& drawn() {
    static const std::vector<Drawn> D = {
        { "Whisker", "claudette", 9, 2, 4, 1, [](std::map<int, Rows>& m) { loadSep(imp_whisker::T, '/', m); }, PLAIN },
        { "Rivet", "flie", 7, 2, 4, 1, [](std::map<int, Rows>& m) { loadSep(imp_rivet::T, '/', m); }, PLAIN },
        { "Cinder", "zork", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_cinder::T, '/', m); }, PLAIN },
        { "Plate", "constructor", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_plate::T, '/', m); }, PLAIN },
        { "Facet", "mineitall", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_facet::T, '/', m); }, PLAIN },
        { "Redline", "carland", 8, 2, 4, 1, [](std::map<int, Rows>& m) { loadSep(imp_redline::T, '/', m); }, REDLINE_ },
        { "Hardhat", "expland", 9, 2, 4, 1, [](std::map<int, Rows>& m) { loadSep(imp_hardhat::T, '/', m); }, PLAIN },
        { "Scorebug", "sportsball", 7, 1, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_scorebug::T, '/', m); m.erase('^'); m.erase('~'); }, SCORE_ },
        { "Butterknife", "cooking-hanma", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_butterknife::T, '|', m); }, KNIFE_ },
        { "Chamfer", "operation-copulation", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadSep(imp_chamfer::T, '|', m); }, PLAIN },
        { "Karamati Blocks", "karamati", 7, 1, 3, 1, [](std::map<int, Rows>& m) { loadFlat(imp_karamati::T, m); }, PLAIN },
        { "Waterline", "caustica", 7, 1, 3, 1, [](std::map<int, Rows>& m) { loadFlat(imp_waterline::T, m); }, WATER_ },
        { "Shovelhead", "satisfy", 7, 1, 3, 1, [](std::map<int, Rows>& m) { for (int i = 1; i < 95; i++) if (imp_shovelhead::T[i]) m[32 + i] = cutRows(imp_shovelhead::T[i], '|'); }, SHOVEL_ },
        { "Dr Tony", "dr-tony", 8, 1, 4, 0, [](std::map<int, Rows>& m) { for (auto s : imp_drtony::T) if (s && *s) m[(unsigned char)*s] = cutRows(s + 1, '/'); }, PLAIN },
        { "Highwaist", "funt", 7, 1, 3, 1, [](std::map<int, Rows>& m) { loadArr(imp_highwaist1::T, 7, m); }, PLAIN },
        { "Highwaist DMD", "pinny", 7, 1, 3, 1, [](std::map<int, Rows>& m) { loadArr(imp_highwaist2::T, 7, m); }, PLAIN },
        { "Drop Zone", "divers", 7, 1, 4, 1, [](std::map<int, Rows>& m) { loadArr(imp_dropzone::T, 7, m); }, PLAIN },
        { "Kerb", "nooper", 7, 1, 2, 1, [](std::map<int, Rows>& m) { loadArr(imp_kerb::T, 7, m); trimSides(m); }, PLAIN },
        { "Tubeway", "ggmusic", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadArr(imp_tubeway::T, 7, m); trimSides(m); for (char c : { 'g', 'p', 'q', 'y' }) { auto i = m.find(c); if (i != m.end()) i->second.insert(i->second.begin(), 2, ""); } }, PLAIN },
        { "Wanted", "shmup", 9, 1, 4, 1, [](std::map<int, Rows>& m) { loadArr(imp_wanted::T, 9, m); trimSides(m); }, PLAIN },
        { "Offal", "johnjohn", 7, 2, 3, 1, [](std::map<int, Rows>& m) { loadBits(imp_offal::T, m); }, OFFAL_ },
        { "Pevil HUD", "pevil", 7, 1, 5, 1, [](std::map<int, Rows>& m) { loadBits(imp_pevil::T, m); }, PLAIN },
        { "Warr HUD", "warr, krang", 7, 1, 5, 1, [](std::map<int, Rows>& m) { loadBits(imp_warr::T, m); }, PLAIN },
        { "Potark HUD", "portark", 7, 1, 5, 1, [](std::map<int, Rows>& m) { for (int c = 0; c < 64; c++) { Rows r; for (int y = 0; y < 7; y++) { std::string s; for (int k = 4; k >= 0; k--) s += imp_potark::T[c][y] >> k & 1 ? '#' : '.'; r.push_back(s); } m[32 + c] = r; } }, PLAIN },
        { "Murk HUD", "murk, hangtown, grap", 7, 1, 5, 1, [](std::map<int, Rows>& m) { for (int c = 0; c < 95; c++) { Rows r; for (int y = 0; y < 8; y++) { std::string s; for (int k = 0; k < 5; k++) s += imp_hud::T[c][k] >> y & 1 ? '#' : '.'; r.push_back(s); } m[32 + c] = r; } }, PLAIN },
        { "Ephemeris", "plannet", 0, 0, 0, 0, [](std::map<int, Rows>& m) { for (auto& g : imp_ephemeris::T) m[g.c] = {}; }, EPHEM_ },
        { "Vine", "timmy", 0, 0, 0, 0, [](std::map<int, Rows>& m) { for (auto& g : imp_vine::T) m[g.c] = {}; }, VINE_ },
        { "Baguette", "shiny", 0, 0, 0, 0, [](std::map<int, Rows>& m) { for (auto& g : imp_baguette::T) m[g.c] = {}; }, BAGUETTE_ },
        { "Slipstream", "awalk", 0, 0, 0, 0, [](std::map<int, Rows>& m) { for (auto& g : imp_slipstream::T) m[g.c] = {}; }, SLIP_ },
        { "Slipstream Light", "awalk", 0, 0, 0, 0, [](std::map<int, Rows>& m) { for (auto& g : imp_slipstream::T) m[g.c] = {}; }, SLIPLIGHT_ },
    };
    return D;
}

static float hashf(int x, int y, int z, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2246822519u + (uint32_t)s * 3266489917u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f; }

static void rowsGlyph(const Drawn& d, int cp, const Rows& r, TTGlyph& g) {
    int w = 0; for (auto& s : r) w = std::max(w, (int)s.size());
    auto ch = [&](int x, int y) { return y >= 0 && y < (int)r.size() && x >= 0 && x < (int)r[y].size() ? r[y][x] : '.'; };
    auto on = [&](int x, int y) { char c = ch(x, y); return c != '.' && c != ' '; };
    Cells C; int bold = 0;                                    // two units per cell, y up from the baseline
    auto cell2 = [&](int x, int y, int ox) { C.box(x * 2 + ox, (d.cap - y - 1) * 2, x * 2 + 2 + ox, (d.cap - y) * 2); };
    static const int LEAN[10] = { 2, 2, 2, 1, 1, 1, 0, 0, 0, 0 };
    if (d.style == SCORE_ || d.style == SHOVEL_) {            // these two are drawn at double resolution
        int H = (int)r.size() * 2, W = w * 2 + 2; std::vector<char> hi((size_t)W * H, 0); auto at = [&](int x, int y) -> char& { static char none; return x >= 0 && y >= 0 && x < W && y < H ? hi[(size_t)y * W + x] : (none = 0, none); };
        for (int y = 0; y < H; y++) for (int x = 0; x < w * 2; x++) at(x, y) = on(x / 2, y / 2);
        if (d.style == SCORE_) {
            for (int y = 0; y + 1 < (int)r.size(); y++) for (int x = 0; x < w; x++) if (on(x, y)) {      // diagonal steps get bridged
                if (on(x + 1, y + 1) && !on(x + 1, y) && !on(x, y + 1)) at(x * 2 + 1, y * 2 + 2) = at(x * 2 + 2, y * 2 + 1) = 1;
                if (on(x - 1, y + 1) && !on(x - 1, y) && !on(x, y + 1)) at(x * 2, y * 2 + 2) = at(x * 2 - 1, y * 2 + 1) = 1;
            }
            for (int y = 0; y < (int)r.size(); y++) for (int x = 0; x < w; x++) if (on(x, y)) {          // and bends lose their outside corner
                bool U = on(x, y - 1), D = on(x, y + 1), L = on(x - 1, y), R = on(x + 1, y);
                if (R && D && !U && !L) at(x * 2, y * 2) = 0; if (L && D && !U && !R) at(x * 2 + 1, y * 2) = 0;
                if (R && U && !D && !L) at(x * 2, y * 2 + 1) = 0; if (L && U && !D && !R) at(x * 2 + 1, y * 2 + 1) = 0;
            }
        } else {
            for (int y = 0; y < (int)r.size(); y++) for (int x = 0; x <= w; x++) {
                if (on(x, y)) { if (y >= 4 && !on(x + 1, y)) at(x * 2 + 2, y * 2) = at(x * 2 + 2, y * 2 + 1) = 1; continue; }     // heavy at the foot
                bool U = on(x, y - 1), D = on(x, y + 1), L = on(x - 1, y), R = on(x + 1, y);
                if (R && D && !L && !U) at(x * 2 + 1, y * 2 + 1) = 1; if (L && D && !R && !U) at(x * 2, y * 2 + 1) = 1;
                if (R && U && !L && !D) at(x * 2 + 1, y * 2) = 1; if (L && U && !R && !D) at(x * 2, y * 2) = 1;
            }
            bold = 1;
        }
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (at(x, y)) C.box(x, d.cap * 2 - y - 1, x + 1, d.cap * 2 - y);
    } else for (int y = 0; y < (int)r.size(); y++) for (int x = 0; x < w; x++) {
        if (!on(x, y)) continue;
        if (d.style == KNIFE_) {                              // cells with a corner cut off, and points
            int X = x * 2, Y = (d.cap - y - 1) * 2;
            switch (ch(x, y)) {
            case 'r': C.polys.push_back({ { X, Y }, { X + 2, Y + 2 }, { X + 2, Y } }); break;
            case '7': C.polys.push_back({ { X, Y }, { X, Y + 2 }, { X + 2, Y } }); break;
            case 'L': C.polys.push_back({ { X, Y + 2 }, { X + 2, Y + 2 }, { X + 2, Y } }); break;
            case 'J': C.polys.push_back({ { X, Y }, { X, Y + 2 }, { X + 2, Y + 2 } }); break;
            case 'v': C.polys.push_back({ { X, Y + 2 }, { X + 2, Y + 2 }, { X + 1, Y } }); break;
            case '^': C.polys.push_back({ { X, Y }, { X + 1, Y + 2 }, { X + 2, Y } }); break;
            default: cell2(x, y, 0);
            }
        } else cell2(x, y, d.style == REDLINE_ && y < 10 ? LEAN[y] * 2 : d.style == WATER_ && y >= 4 ? 1 : 0);
    }
    traceCells(C, 50, 50, 0, g); g.adv = (w + d.gap) * 100 + bold * 50; (void)cp;
}

static void offalGlyph(int cp, const Rows& r, bool low, TTGlyph& g) {      // strands of meat between the lit points of a 5 x 7 grid
    auto on = [&](int c, int y) { return c >= 0 && c < 5 && y >= 0 && y < 7 && r[y][c] == '#'; };
    float sy = low ? 2.75f : 3.15f, sx = low ? 2.35f : 2.55f; std::vector<Seg> S; bool cap = cp >= 'A' && cp <= 'Z';
    auto rad = [&](int c, int y) { return (low ? 1.55f : 1.70f) - y * 0.05f + (hashf(cp, c, y, 5) - 0.5f) * (low ? 0.12f : 0.45f); };
    int last = 6; while (last > 0 && r[last].find('#') == std::string::npos) last--;
    for (int y = 0; y < 7; y++) for (int c = 0; c < 5; c++) {
        if (!on(c, y)) continue; float ax = c * sx + 1.6f, ay = 6 * 3.15f - 6 * sy + y * sy, ra = rad(c, y); S.push_back({ ax, ay, ax, ay, ra, ra });
        static const int nb[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };
        for (auto& n : nb) { int c2 = c + n[0], y2 = y + n[1]; if (!on(c2, y2) || (n[0] && n[1] && (on(c2, y) || on(c, y2)))) continue; S.push_back({ ax, ay, ax + n[0] * sx, ay + n[1] * sy, ra, rad(c2, y2) }); }
        if (cap && y == last && hashf(cp, c, 1, 6) < 0.40f) { float L = 2.0f + hashf(cp, c, 2, 6) * 3.5f; S.push_back({ ax, ay, ax, ay + L, ra * 0.75f, 0.55f }); S.push_back({ ax, ay + L, ax, ay + L, 1.05f, 1.05f }); }
    }
    float u = 700 / (6 * 3.15f + 3.2f); traceSegs(S, u, 6 * 3.15f + 1.6f, g); g.adv = (int)((4 * sx + 4.4f) * u);
}
static float numAt(const char*& p) { char* e; float v = strtof(p, &e); p = e; while (*p == ' ') p++; return v; }

static void ephemerisGlyph(float adv, const char* path, TTGlyph& g) {
    std::vector<std::vector<V2>> st; std::vector<Seg> S; const float PI2 = 3.14159265f / 180;
    for (const char* p = path; *p;) {
        char c = *p++;
        if (c == 'M') { float x = numAt(p), y = numAt(p); st.push_back({ { x, y } }); }
        else if (c == 'L') { float x = numAt(p), y = numAt(p); V2 a = st.back().back(); for (int i = 1; i <= 8; i++) st.back().push_back({ lerpf(a.x, x, i / 8.f), lerpf(a.y, y, i / 8.f) }); }
        else if (c == 'C') { float ax = numAt(p), ay = numAt(p), bx = numAt(p), by = numAt(p), x = numAt(p), y = numAt(p); V2 a = st.back().back(); for (int i = 1; i <= 20; i++) { float t = i / 20.f, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t; st.back().push_back({ a.x * k0 + ax * k1 + bx * k2 + x * k3, a.y * k0 + ay * k1 + by * k2 + y * k3 }); } }
        else if (c == 'O') { float cx = numAt(p), cy = numAt(p), rx = numAt(p), ry = numAt(p), a0 = numAt(p) * PI2, a1 = numAt(p) * PI2; st.push_back({}); for (int i = 0; i <= 44; i++) { float t = lerpf(a0, a1, i / 44.f); st.back().push_back({ cx + rx * cosf(t), cy + ry * sinf(t) }); } }
        else if (c == 'D') { float x = numAt(p), y = numAt(p), r = numAt(p); S.push_back({ x, y, x, y, r, r }); }
    }
    for (auto& s : st) {
        int n = (int)s.size(); if (n < 2) continue; std::vector<float> len(n, 0.f); for (int i = 1; i < n; i++) len[i] = len[i - 1] + hypotf(s[i].x - s[i - 1].x, s[i].y - s[i - 1].y);
        bool closed = hypotf(s[0].x - s[n - 1].x, s[0].y - s[n - 1].y) < 0.05f;
        auto rad = [&](int i) { int a = std::max(0, i - 1), b = std::min(n - 1, i + 1); float dx = s[b].x - s[a].x, dy = s[b].y - s[a].y, l = hypotf(dx, dy), r = lerpf(0.40f, 0.62f, l > 0 ? fabsf(dy) / l : 0); if (!closed) r *= 1 + 0.30f * expf(-std::min(len[i], len[n - 1] - len[i]) / 0.7f); return r; };
        for (int i = 1; i < n; i++) S.push_back({ s[i - 1].x, s[i - 1].y, s[i].x, s[i].y, rad(i - 1), rad(i) });
    }
    traceSegs(S, 70, 10, g); g.adv = (int)((adv + 0.32f) * 70);
}
static void vineGlyph(const char* s, TTGlyph& g) {
    std::vector<Seg> S; float w = 0; const float R = 0.62f, X = 0.9f; auto hx = [](char c) { return (float)(c >= 'a' ? c - 'a' + 10 : c - '0'); };
    while (*s) {
        bool curve = *s == '~'; if (curve) s++;
        std::vector<V2> P; while (*s && *s != ',') { if (*s == ' ') { s++; continue; } P.push_back({ hx(s[0]) + X, hx(s[1]) }); w = std::max(w, hx(s[0])); s += 2; }
        if (*s == ',') s++;
        int k = (int)P.size(); bool closed = curve && k > 3 && P[0].x == P[k - 1].x && P[0].y == P[k - 1].y;
        auto at = [&](int i) { if (closed) { int m = k - 1; return P[((i % m) + m) % m]; } return P[std::max(0, std::min(k - 1, i))]; };
        for (int i = 0; i + 1 < k; i++) {
            if (!curve) { S.push_back({ P[i].x, P[i].y, P[i + 1].x, P[i + 1].y, R, R }); continue; }
            V2 p = at(i); for (int j = 1; j <= 8; j++) { float t = j / 8.f; V2 a = at(i - 1), b = at(i), d = at(i + 1), e = at(i + 2), q = (b * 2.f + (d - a) * t + (a * 2.f - b * 5.f + d * 4.f - e) * (t * t) + (b * 3.f - a - d * 3.f + e) * (t * t * t)) * 0.5f; S.push_back({ p.x, p.y, q.x, q.y, R, R }); p = q; }
        }
    }
    traceSegs(S, 700 / 9.24f, 8.62f, g); g.adv = (int)((w + 2 * X + 0.25f) * 700 / 9.24f);
}
static void baguetteGlyph(float w, const char* s, TTGlyph& g) {      // a single engraver's line on a ten-unit capital, y up
    std::vector<Seg> S; const float R = 0.36f, X = 1.0f, D = 3.14159265f / 180; V2 last{ 0, 0 }; bool have = false;
    auto to = [&](V2 q) { if (have) S.push_back({ last.x + X, 10 - last.y, q.x + X, 10 - q.y, R, R }); last = q; have = true; };
    auto num = [&]() { while (*s == ' ' || *s == ',') s++; char* e; float v = strtof(s, &e); if (e == s) s++; else s = e; return v; };
    while (*s) {
        if (*s == ' ') { s++; continue; }
        if (*s == ';') { s++; have = false; continue; }
        if (*s == '@') { s++; float cx = num(), cy = num(), rx = num(), ry = num(), a0 = num(), a1 = num(); int n = std::max(6, (int)(fabsf(a1 - a0) / 6)); for (int i = 0; i <= n; i++) { float a = lerpf(a0, a1, i / (float)n) * D; to({ cx + rx * cosf(a), cy + ry * sinf(a) }); } continue; }
        float x = num(), y = num(); to({ x, y });
    }
    float u = 700 / 10.72f; traceSegs(S, u, 10.36f, g); g.adv = (int)((w + 2 * X + 0.35f) * u);
}
static void slipGlyph(int cp, float w, const char* s, float hw, TTGlyph& g) {      // chamfered strokes with mitres cut flat at the cap line
    struct Stroke { std::vector<V2> l, r; bool closed; }; std::vector<Stroke> st;
    while (*s) {
        std::vector<V2> p; bool cl = false;
        while (*s && *s != ';') { if (*s == ' ') { s++; continue; } if (*s == 'c') { cl = true; s++; continue; } auto hx = [](char c) { return (float)(c <= '9' ? c - '0' : c - 'A' + 10); }; p.push_back({ hx(s[0]), hx(s[1]) }); s += 2; }
        if (*s) s++;
        Stroke k; k.closed = cl; int m = (int)p.size(); if (!m) continue;
        if (m == 1) { float e = hw * 1.12f; V2 a = p[0]; k.l = { { a.x - e, a.y - e }, { a.x - e, a.y + e } }; k.r = { { a.x + e, a.y - e }, { a.x + e, a.y + e } }; st.push_back(k); continue; }
        auto dir = [&](int i, int j) { return smith::unit(p[j] - p[i]); };
        if (!cl) { V2 a = dir(0, 1), b = dir(m - 2, m - 1); p[0] = p[0] - a * hw; p[m - 1] = p[m - 1] + b * hw; }
        for (int i = 0; i < m; i++) {
            V2 a, b; if (cl) { a = dir((i + m - 1) % m, i); b = dir(i, (i + 1) % m); } else { a = i ? dir(i - 1, i) : dir(0, 1); b = i < m - 1 ? dir(i, i + 1) : a; }
            V2 n{ -(a.y + b.y), a.x + b.x }; float l = smith::vlen(n); if (l < 1e-4f) { n = { -a.y, a.x }; l = 1; } n = n * (1 / l);
            float q = hw / std::max(n.x * -a.y + n.y * a.x, 0.16f); k.l.push_back(p[i] + n * q); k.r.push_back(p[i] - n * q);
        }
        st.push_back(k);
    }
    auto inQuad = [](const V2* q, float x, float y) { bool in = false; for (int i = 0, j = 3; i < 4; j = i++) if ((q[i].y > y) != (q[j].y > y) && x < (q[j].x - q[i].x) * (y - q[i].y) / (q[j].y - q[i].y) + q[i].x) in = !in; return in; };
    float in = 1 - hw; bool clip = cp != ',' && cp != '$' && cp != '_'; const float u = 70;
    traceField([&](float X, float Y) {
        float x = X / u, y = Y / u, best = -9;
        for (auto& k : st) {
            int m = (int)k.l.size(), e = k.closed ? m : m - 1; bool inside = false; float dd = 1e9f; V2 P{ x, y };
            for (int i = 0; i < e; i++) { int j = (i + 1) % m; V2 q[4] = { k.l[i], k.l[j], k.r[j], k.r[i] }; inside |= inQuad(q, x, y); dd = std::min({ dd, smith::segDist(P, k.l[i], k.l[j]), smith::segDist(P, k.r[i], k.r[j]) }); }
            if (!k.closed) dd = std::min({ dd, smith::segDist(P, k.l[0], k.r[0]), smith::segDist(P, k.l[m - 1], k.r[m - 1]) });
            best = std::max(best, inside ? std::max(dd, 0.02f) : -dd);
        }
        if (clip) best = std::min({ best, y - in, 10 - in - y, x - in, w - in - x });
        return best * u;
    }, -120, -150, w * u + 120, 860, g);
    g.adv = (int)((w + 1.0f) * u);
}

// ---------------------------------------------------------------- twilight's Vesper: one set of strokes, 24 families
struct Family { const char* name; float thick, thin, serif; int smooth; float xs, slant; int cap, fx, mono; };
enum { FX_NONE, FX_HOLLOW, FX_DOUBLE, FX_STENCIL, FX_DOTS, FX_SCAN, FX_WAVE, FX_DRIP, FX_GRID, FX_ROUGH, FX_NIB, FX_TOP };
static const Family FAM[] = {
    { "Vesper", .42f, .42f, 0, 0, 1, 0, 0, FX_NONE, 0 }, { "Vesper Round", .42f, .42f, 0, 1, 1, 0, 0, FX_NONE, 0 }, { "Vesper Light", .17f, .17f, 0, 1, 1, 0, 0, FX_NONE, 0 }, { "Vesper Black", .78f, .62f, 0, 0, 1.12f, 0, 1, FX_NONE, 0 },
    { "Vesper Narrow", .46f, .34f, 0, 0, .68f, 0, 0, FX_NONE, 0 }, { "Vesper Wide", .40f, .46f, 0, 1, 1.5f, 0, 0, FX_NONE, 0 }, { "Dusk Serif", .40f, .22f, .75f, 1, 1.08f, 0, 1, FX_NONE, 0 }, { "Dusk Slab", .46f, .40f, .9f, 0, 1.15f, 0, 1, FX_NONE, 0 },
    { "Midnight", .60f, .19f, .8f, 1, 1.12f, 0, 1, FX_NONE, 0 }, { "Typewriter", .26f, .24f, .8f, 1, 1.05f, 0, 0, FX_ROUGH, 1 }, { "Nib Italic", .20f, .20f, 0, 1, .92f, .22f, 0, FX_NIB, 0 }, { "Stencil", .62f, .50f, 0, 0, 1.05f, 0, 1, FX_STENCIL, 0 },
    { "Neon Tube", .60f, .60f, 0, 1, 1.15f, 0, 0, FX_HOLLOW, 0 }, { "Double Line", .72f, .72f, 0, 0, 1.15f, 0, 1, FX_DOUBLE, 0 }, { "Marquee", .40f, .40f, 0, 0, 1.15f, 0, 0, FX_DOTS, 0 }, { "Broadcast", .62f, .62f, 0, 1, 1.05f, 0, 0, FX_SCAN, 0 },
    { "Haunted", .38f, .34f, 0, 1, 1.05f, 0, 0, FX_WAVE, 0 }, { "Drip", .34f, .34f, 0, 1, 1.05f, 0, 0, FX_DRIP, 0 }, { "Bubble", .95f, .90f, 0, 1, 1.3f, 0, 0, FX_NONE, 0 }, { "Blocks", .50f, .50f, 0, 0, 1, 0, 1, FX_GRID, 0 },
    { "Rough Print", .50f, .44f, .5f, 0, 1.05f, 0, 1, FX_ROUGH, 0 }, { "Backslant", .46f, .30f, 0, 1, 1, -.2f, 0, FX_NONE, 0 }, { "Top Heavy", .30f, .30f, 0, 1, 1.05f, 0, 0, FX_TOP, 0 }, { "Vesper Mono", .38f, .38f, 0, 0, 1, 0, 0, FX_NONE, 1 },
};
static const int NFAM = (int)(sizeof FAM / sizeof FAM[0]);
typedef std::vector<std::vector<V2>> Lines;
static Lines vesperLines(int cp) {
    Lines r; const char* s = imp_vesper::T[cp - 32];
    while (*s) { if (*s == ' ') { s++; continue; } std::vector<V2> l; while (*s && *s != ' ' && s[1] && s[1] != ' ') { l.push_back({ (float)(s[0] - '0'), (float)(s[1] - '0') }); s += 2; } if (l.empty()) { s++; continue; } r.push_back(l); }
    return r;
}
static float smoothst(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static void vesperGlyph(const Family& f, int cp, TTGlyph& g) {
    Lines st = vesperLines(cp); const float u = 100; float lo = 99, hi = -99; for (auto& l : st) for (V2 p : l) { lo = std::min(lo, p.x); hi = std::max(hi, p.x); }
    float w = f.mono ? 4 : hi - lo; if (st.empty()) { w = f.mono ? 4.f : 1.6f; lo = 0; }
    g.adv = (int)lroundf((w + 1.0f + f.thick * 1.1f + (f.serif > 0 ? f.serif * .6f : 0)) * f.xs * u);
    if (st.empty()) return;
    if (f.mono) lo -= (4 - (hi - lo)) * .5f;
    std::vector<V2> ends, joins, dots; struct Sg { V2 a, b; float t; }; std::vector<Sg> sg;
    auto mixv = [](V2 a, V2 b, float k) { return a + (b - a) * k; };
    for (auto& l : st) {
        int n = (int)l.size(); if (n > 1 && smith::vlen(l[0] - l[n - 1]) > .01f) { ends.push_back(l[0]); ends.push_back(l[1]); ends.push_back(l[n - 1]); ends.push_back(l[n - 2]); }
        for (int i = 1; i + 1 < n; i++) joins.push_back(l[i]);
        if (f.smooth) for (int it = 0; it < 2 && l.size() > 2; it++) {      // round off gentle corners, leave sharp ones alone
            n = (int)l.size(); bool closed = smith::vlen(l[0] - l[n - 1]) < .01f; std::vector<V2> o; if (!closed) o.push_back(l[0]);
            for (int i = closed ? 0 : 1; i < n - 1; i++) { V2 a = l[i ? i - 1 : n - 2], b = l[i], c = l[i + 1]; if (smith::vlen(a - b) < .01f || smith::vlen(c - b) < .01f) { o.push_back(b); continue; } if (smith::dot(smith::unit(b - a), smith::unit(c - b)) > .6f) { float k = it ? .27f : .3f; o.push_back(mixv(b, a, k)); o.push_back(mixv(b, c, k)); } else o.push_back(b); }
            o.push_back(closed ? o[0] : l[n - 1]); l = o;
        }
        if (l.size() == 1) sg.push_back({ l[0], l[0], std::max(f.thick, f.thin) * 1.25f });
        for (size_t i = 0; i + 1 < l.size(); i++) { V2 d = l[i + 1] - l[i]; float ln = smith::vlen(d); if (ln < 1e-4f) continue; float v = fabsf(d.y) / ln; if (fabsf(d.x) > .01f && fabsf(d.y) > .01f) v = d.x * d.y > 0 ? .8f : .45f; sg.push_back({ l[i], l[i + 1], lerpf(f.thin, f.thick, v) }); }
        if (f.fx == FX_DOTS) { float acc = 0; for (size_t i = 0; i + 1 < l.size(); i++) { float ln = smith::vlen(l[i + 1] - l[i]); while (acc <= ln + .01f) { dots.push_back(mixv(l[i], l[i + 1], ln > 0 ? acc / ln : 0)); acc += 1; } acc -= ln; } if (l.size() == 1) dots.push_back(l[0]); }
    }
    if (f.serif > 0) for (size_t i = 0; i < ends.size(); i += 2) { V2 e = ends[i], d = ends[i] - ends[i + 1]; if (fabsf(d.y) > fabsf(d.x) * .9f) sg.push_back({ { e.x - f.serif, e.y }, { e.x + f.serif, e.y }, std::min(f.thin, .3f) }); else if (f.thin < .3f && fabsf(d.y) < .01f) sg.push_back({ e, { e.x, e.y + .7f }, f.thin }); }
    int seed = cp - 32; float left = f.thick + (f.serif > 0 ? f.serif * .5f : 0) - lo;
    auto dist = [&](V2 p) {
        if (f.fx == FX_WAVE) { p.x += sinf(p.y * 2.1f + seed) * .28f; p.y += sinf(p.x * 1.9f + seed * 2.f) * .22f; }
        float d = 99;
        for (const Sg& s : sg) {
            V2 ab = s.b - s.a, ap = p - s.a; float l2 = smith::dot(ab, ab), k = l2 > 0 ? clampf(smith::dot(ap, ab) / l2, 0, 1) : 0, q, t = s.t;
            if (f.fx == FX_DRIP) t += .5f * smoothst(3, 8, p.y);
            if (f.fx == FX_TOP) t += .5f * smoothst(5, 0, p.y);
            if (f.cap && l2 > 0) { float l = sqrtf(l2); V2 n = ab * (1 / l); float al = smith::dot(ap, n), ac = fabsf(smith::cross(ap, n)); q = std::max(std::max(-al, al - l) - t, ac - t); }
            else { V2 v = p - (s.a + ab * k); if (f.fx == FX_NIB) { float m = 99; for (int i = -3; i <= 3; i++) m = std::min(m, smith::vlen(v - V2{ i * .14f, -i * .10f })); q = m - t; } else q = smith::vlen(v) - t; }
            d = std::min(d, q);
        }
        if (f.fx == FX_DRIP) for (size_t i = 0; i < ends.size(); i += 2) { V2 e = ends[i]; float l = .6f + 1.0f * hashf((int)i, 1, 0, seed); if (e.y > 5 && e.y + l < 9.2f) { float yy = clampf(p.y, e.y, e.y + l); d = std::min(d, smith::vlen(p - V2{ e.x, yy }) - .22f - .2f * (yy - e.y) / l); } }
        if (f.fx == FX_DOTS) { d = 99; for (V2 q : dots) d = std::min(d, smith::vlen(p - q) - .36f); }
        if (f.fx == FX_HOLLOW) d = fabsf(d + .12f) - .14f;
        if (f.fx == FX_DOUBLE) d = fabsf(d + .16f) - .15f;
        if (f.fx == FX_STENCIL) for (V2 q : joins) d = std::max(d, .16f - fabsf((p.x - q.x) + (p.y - q.y)) * .7f - std::max(0.f, smith::vlen(p - q) - .9f) * 2);
        if (f.fx == FX_SCAN) d = std::max(d, .13f - fabsf(p.y - floorf(p.y) - .5f));
        if (f.fx == FX_ROUGH) d += (smith::vnoise(p.x * 2.5f + seed, p.y * 2.5f, (uint32_t)seed) - .5f) * .28f;
        return d;
    };
    if (f.fx == FX_GRID) {                                    // whole cells, lit when the stroke covers their middle
        Cells C; for (int y = -1; y < 11; y++) for (int x = -1; x < 9; x++) if (dist({ (float)x, (float)y }) < 0) C.box(x, 7 - y, x + 1, 8 - y);
        traceCells(C, (int)(u * f.xs), (int)u, (int)((left - .1f) * u * f.xs), g); return;
    }
    traceField([&](float X, float Y) { return -dist({ X / (u * f.xs) - left, 7 - Y / u }) * u; }, -150, -400, (hi + left + 1.6f) * u * f.xs + 60, 860, g, f.slant, f.fx == FX_ROUGH || f.fx == FX_WAVE ? 1.6f : 1.1f);
}
static void vesperPixel(bool bold, int cp, TTGlyph& g) {
    Lines st = vesperLines(cp); bool on[12][10] = {}; float lo = 99; int w = 0; for (auto& l : st) for (V2 p : l) lo = std::min(lo, p.x);
    for (auto& l : st) for (size_t i = 0; i < l.size(); i++) {
        V2 a = l[i], b = i + 1 < l.size() ? l[i + 1] : a; if (i + 1 == l.size() && i) break;
        int x0 = (int)(a.x - lo), y0 = (int)a.y, x1 = (int)(b.x - lo), y1 = (int)b.y, n = std::max(abs(x1 - x0), abs(y1 - y0));
        for (int k = 0; k <= n; k++) { int x = n ? (int)floorf(x0 + (x1 - x0) * k / (float)n + .5f) : x0, y = n ? (int)floorf(y0 + (y1 - y0) * k / (float)n + .5f) : y0; if (x >= 0 && y >= 0 && x < 8 && y < 12) { on[y][x] = true; if (bold) on[y][x + 1] = true; } }
    }
    Cells C; for (int y = 0; y < 12; y++) for (int x = 0; x < 10; x++) if (on[y][x]) { C.box(x, 7 - y, x + 1, 8 - y); w = std::max(w, x + 1); }
    traceCells(C, 100, 100, 0, g); g.adv = ((w ? w : 3) + 1) * 100;
}

// ---------------------------------------------------------------- .fon: an NE file whose resources hold FNT bitmap fonts
static bool fonGlyphs(const uint8_t* d, size_t n, std::vector<int>& cps, std::vector<TTGlyph>& G, int& asc, int& desc, const std::set<int>* only) {
    auto r16 = [&](size_t o) { return o + 1 < n ? d[o] | d[o + 1] << 8 : 0; }; auto r32 = [&](size_t o) { return (uint32_t)r16(o) | (uint32_t)r16(o + 2) << 16; };
    if (n < 64) return false; size_t ne = r32(0x3C); if (r16(ne) != 0x454E) return false;
    size_t rt = ne + r16(ne + 0x24); int shift = r16(rt); size_t p = rt + 2;
    while (r16(p)) {
        int type = r16(p), cnt = r16(p + 2); p += 8;
        for (int i = 0; i < cnt; i++, p += 12) {
            if (type != 0x8008) continue;
            size_t o = (size_t)r16(p) << shift; int ver = r16(o), a = r16(o + 74), h = r16(o + 88), first = o + 96 < n ? d[o + 95] : 0, last = o + 96 < n ? d[o + 96] : 0; if (h < 4 || h > 40) continue;
            size_t ct = o + (ver >= 0x300 ? 148 : 118); int unit = 100; asc = a * unit; desc = (h - a) * unit;
            for (int c = first; c <= last; c++) {
                int cp = c; if (c >= 0x80 && c < 0xA0) continue; if (only && !only->count(cp)) continue;
                size_t e = ct + (size_t)(c - first) * (ver >= 0x300 ? 6 : 4); int cw = r16(e); size_t bo = o + (ver >= 0x300 ? r32(e + 2) : (uint32_t)r16(e + 2));
                Cells C; for (int y = 0; y < h; y++) for (int x = 0; x < cw; x++) { size_t q = bo + (size_t)(x / 8) * h + y; if (q < n && d[q] >> (7 - x % 8) & 1) C.box(x, a - y - 1, x + 1, a - y); }
                TTGlyph g; traceCells(C, unit, unit, 0, g); g.adv = cw * unit; cps.push_back(cp); G.push_back(g);
            }
            return !cps.empty();
        }
    }
    return false;
}

// ---------------------------------------------------------------- font files: the same bytes with a new name table
static std::vector<uint8_t> renamed(const uint8_t* d, size_t n, const std::string& family) {
    auto r16 = [&](size_t o) { return o + 1 < n ? d[o] << 8 | d[o + 1] : 0; }; auto r32 = [&](size_t o) { return (uint32_t)r16(o) << 16 | (uint32_t)r16(o + 2); };
    if (n < 12) return {}; int nt = r16(4); struct T { char tag[5]; std::vector<uint8_t> b; }; std::vector<T> tabs;
    for (int i = 0; i < nt; i++) { size_t e = 12 + (size_t)i * 16; T t; if (e + 16 > n) return {}; memcpy(t.tag, d + e, 4); t.tag[4] = 0; size_t o = r32(e + 8), l = r32(e + 12); if (o > n || l > n - o) return {}; if (!strcmp(t.tag, "DSIG")) continue; t.b.assign(d + o, d + o + l); tabs.push_back(std::move(t)); }
    std::string ps; for (char c : family) if (isalnum((unsigned char)c)) ps += c;
    std::pair<int, std::string> rec[] = { { 1, family }, { 2, "Regular" }, { 3, "ggtext " + family }, { 4, family }, { 5, "Version 1.0" }, { 6, ps } };
    smith::Bin nm, str; nm.u16(0); nm.u16(6); nm.u16(6 + 12 * 6); for (auto& r : rec) { nm.u16(3); nm.u16(1); nm.u16(0x409); nm.u16(r.first); nm.u16((int)r.second.size() * 2); nm.u16((int)str.b.size()); for (char ch : r.second) str.u16((uint8_t)ch); }
    nm.b.insert(nm.b.end(), str.b.begin(), str.b.end()); bool had = false;
    for (T& t : tabs) { if (!strcmp(t.tag, "name")) { t.b = nm.b; had = true; } if (!strcmp(t.tag, "head") && t.b.size() >= 12) memset(&t.b[8], 0, 4); }
    if (!had) { T t; strcpy(t.tag, "name"); t.b = nm.b; tabs.push_back(t); std::sort(tabs.begin(), tabs.end(), [](const T& a, const T& b) { return strcmp(a.tag, b.tag) < 0; }); }
    nt = (int)tabs.size(); int et = smith::log2i(nt); smith::Bin f; f.u32(r32(0)); f.u16(nt); f.u16(16 << et); f.u16(et); f.u16(16 * nt - (16 << et)); uint32_t off = 12 + 16 * nt, head = 0;
    for (T& t : tabs) { f.tag(t.tag); f.u32(smith::csum(t.b)); f.u32(off); f.u32((uint32_t)t.b.size()); if (!strcmp(t.tag, "head")) head = off; off += (uint32_t)((t.b.size() + 3) & ~(size_t)3); }
    for (T& t : tabs) { f.b.insert(f.b.end(), t.b.begin(), t.b.end()); f.pad(); }
    if (head) { uint32_t adj = 0xB1B0AFBAu - smith::csum(f.b); for (int i = 0; i < 4; i++) f.b[head + 8 + i] = (uint8_t)(adj >> (24 - 8 * i)); }
    return f.b;
}

// ---------------------------------------------------------------- the list
static const struct { const char* name; const char* from; } FILES[] = {      // in the order of the resources, see fonts.rc
    { "Determination", "most games" }, { "BM Corrode", "murk" }, { "Minecraftia", "touch-grass" }, { "Atwriter", "re" }, { "W95", "ggpaint" }, { "W95 Bold", "ggpaint" }, { "MS Sans Serif", "ggdesk" }, { "MS Sans Serif Bold", "ggdesk" },
    { "Early GameBoy", "zeggle" }, { "8-bit HUD", "ascii" }, { "Public Pixel", "ascii" }, { "DePixel Schmal", "ascii" }, { "Alkhemikal", "ascii" }, { "Park Lane", "carland" }, { "Bigdex", "crabfox" }, { "Pear Soda", "crabfox" }, { "Bakso Sapi", "crabfox" },
    { "Aerobus Dotty", "duel" }, { "Commando", "duel" }, { "Megalomania", "duel" }, { "Megalomania Hollow", "duel" }, { "New Drop Era", "duel" }, { "Vasca", "duel" }, { "Geometrica", "duel" }, { "Glamorous", "duel" }, { "Goma Octagon", "duel" }, { "PG Gene", "duel" }, { "Dalmation", "duel" },
    { "Double Homicide", "multiplayer64" }, { "Mania", "multiplayer64" }, { "LCD", "multiplayer64" }, { "LCD Bold", "multiplayer64" },
};
static std::vector<Entry> g_list; static std::vector<Group> g_groups; static std::once_flag g_once;
static void init() {
    lateInit();
    smith::defineStyles(); smith::defineLooks(); smith::defineGlyphs();
    std::sort(smith::g_defs.begin(), smith::g_defs.end(), [](const smith::GDef& a, const smith::GDef& b) { return a.cp < b.cp; });
    auto begin = [](const std::string& n) { g_groups.push_back({ n, (int)g_list.size(), 0 }); };
    auto add = [](Entry e) { g_list.push_back(e); g_groups.back().count++; };
    begin("From the projects");
    for (int i = 0; i < (int)(sizeof FILES / sizeof FILES[0]); i++) add({ FILES[i].name, FILES[i].from, FILE_, i, 0 });
    add({ "Zelda DX", "link", FON, 0, 0 });
    for (int i = 0; i < (int)drawn().size(); i++) add({ drawn()[i].name, drawn()[i].from, DRAWN, i, 0 });
    for (int i = 0; i < NFAM; i++) add({ FAM[i].name, "twilight", VESPER_, i, 0 });
    add({ "Vesper Pixel", "twilight", VESPER_PIX, 0, 0 }); add({ "Vesper Pixel Bold", "twilight", VESPER_PIX, 1, 0 });
    for (int g = 0; g < smith::NG; g++) { begin(smith::GENRES[g]); for (int i = 0; i < (int)smith::g_styles.size(); i++) if (smith::g_styles[i].genre == g) add({ smith::g_styles[i].name, smith::GENRES[g], SMITH, i, 0 }); }
    for (int c = 0; c < sets::NCON; c++) { begin(sets::CON_NAME[c]); for (int i = 0; i < 16; i++) { std::string s = sets::FONTS[c][i]; add({ s.substr(0, s.find('|')), sets::CON_NAME[c], SETS, c, i }); } }
}
const std::vector<Entry>& list() { std::call_once(g_once, init); return g_list; }
const std::vector<Group>& groups() { std::call_once(g_once, init); return g_groups; }

static TTGlyph boxGlyph() { TTGlyph nd; nd.adv = 500; nd.c.push_back({ { 50, 0, true }, { 50, 700, true }, { 450, 700, true }, { 450, 0, true } }); nd.c.push_back({ { 100, 50, true }, { 400, 50, true }, { 400, 650, true }, { 100, 650, true } }); return nd; }
static std::vector<uint8_t> write(const std::string& family, std::vector<TTGlyph> G, const std::vector<int>& cps, int asc, int desc, int xh) {
    smith::FontInfo fi; fi.names.fam = fi.names.full = family; fi.names.sub = "Regular"; for (char c : family) if (isalnum((unsigned char)c)) fi.names.ps += c;
    for (auto& g : G) for (auto& c : g.c) for (auto& p : c) { asc = std::max(asc, p.y); desc = std::max(desc, -p.y); }
    fi.asc = asc; fi.desc = desc; fi.xh = xh; G.insert(G.begin(), boxGlyph());
    std::vector<uint8_t> out; if (!smith::writeTTF(out, G, cps, {}, fi)) out.clear(); return out;
}

std::vector<uint8_t> build(int index, int cut, const wchar_t* only, const std::string& family, const uint8_t* file, size_t fileSize) {
    const Entry& e = list()[index]; std::set<int> want; const bool only_ = only != nullptr; if (only) for (; *only; only++) want.insert((int)*only);
    auto need = [&](int cp) { return !only_ || want.count(cp) != 0; };
    if (e.kind == FILE_) return renamed(file, fileSize, family);
    if (e.kind == FON) { std::vector<int> cps; std::vector<TTGlyph> G; int asc = 800, desc = 200; if (!fonGlyphs(file, fileSize, cps, G, asc, desc, only_ ? &want : nullptr)) return {}; return write(family, G, cps, asc, desc, 500); }
    if (e.kind == SETS) {
        sets::FontSpec f = sets::getFont(e.a, e.b); std::vector<std::vector<sets::Loop>> gl(96); std::vector<int> adv(96, 500);
        if (f.pixel) {
            int U = 100, w = (int)f.w, h = (int)f.h; gl[0] = { { { 0, 0 }, { 0, h * U }, { w * U, h * U }, { w * U, 0 } }, { { U, U }, { w * U - U, U }, { w * U - U, h * U - U }, { U, h * U - U } } }; adv[0] = (w + 1) * U;
            for (int i = 0; i < 95; i++) if (need(32 + i)) { sets::Bits g = sets::pixelGlyph(f, (char)(32 + i)); gl[i + 1] = sets::traceBits(g, U); adv[i + 1] = g.adv * U; }
            return sets::makeTTF(family, gl, adv, (h + (int)f.d + 1) * U, (h + 1) * U, (int)f.d * U);
        }
        gl[0] = { { { 60, 0 }, { 60, 700 }, { 460, 700 }, { 460, 0 } }, { { 110, 50 }, { 410, 50 }, { 410, 650 }, { 110, 650 } } }; adv[0] = 520;
        pfor(95, [&](int i) { if (!need(32 + i)) return; sets::Glyph g = sets::vectorGlyph(f, (char)(32 + i)); if (!g.seg.empty()) gl[i + 1] = sets::traceField(g, f.sl); for (auto& l : gl[i + 1]) for (auto& p : l) p.first += (int)((g.adv - g.W) / 2); adv[i + 1] = (int)g.adv; });
        return sets::makeTTF(family, gl, adv, 1000, 800, 220);
    }
    std::vector<int> cps; std::vector<TTGlyph> G;
    if (e.kind == SMITH) {
        smith::Style s = smith::g_styles[e.a]; smith::Ctx c = smith::makeCtx(s, cut); std::vector<const smith::GDef*> D;
        for (const smith::GDef& d : smith::g_defs) if (need(d.cp)) { D.push_back(&d); cps.push_back(d.cp); }
        if (cps.empty()) return {};
        G.resize(cps.size());
        pfor((int)cps.size(), [&](int i) {
            if (D[i]->kind == smith::K_SPACE) G[i].adv = (int)lroundf(s.pix ? 4 * s.pcw * (cut == 3 ? 0.65f : 1) + (cut == 4 ? 2 * s.pcw : 0) : 235 * sqrtf(c.X) + c.r * 0.3f + c.track);
            else G[i] = (s.pix ? smith::pixelGlyph(c, D[i]->cp) : smith::vectorGlyph(c, D[i]->cp)).g;
        });
        return write(family, G, cps, 900, 250, (int)s.xh);
    }
    if (e.kind == VESPER_ || e.kind == VESPER_PIX) {
        for (int c = 32; c < 127; c++) if (need(c)) cps.push_back(c);
        if (cps.empty()) return {};
        G.resize(cps.size()); pfor((int)cps.size(), [&](int i) { if (e.kind == VESPER_) vesperGlyph(FAM[e.a], cps[i], G[i]); else vesperPixel(e.a != 0, cps[i], G[i]); });
        return write(family, G, cps, e.kind == VESPER_ ? 900 : 800, e.kind == VESPER_ ? 250 : 200, 400);
    }
    const Drawn& d = drawn()[e.a]; std::map<int, Rows> m; d.load(m);
    std::map<int, int> src; for (auto& q : m) src[q.first] = q.first;
    for (int c = 'a'; c <= 'z'; c++) if (!src.count(c) && src.count(c - 32)) src[c] = c - 32;      // capitals only: small letters use them too
    if (!src.count(' ')) src[' '] = ' ';
    std::vector<int> from; for (auto& q : src) if (need(q.first)) { cps.push_back(q.first); from.push_back(q.second); }
    if (cps.empty()) return {};
    G.resize(cps.size());
    pfor((int)cps.size(), [&](int i) {
        int c = from[i]; TTGlyph& g = G[i];
        if (d.style == EPHEM_) { for (auto& t : imp_ephemeris::T) if (t.c == c) ephemerisGlyph(t.w, t.s, g); }
        else if (d.style == VINE_) { if (c == ' ') g.adv = 250; for (auto& t : imp_vine::T) if (t.c == c) vineGlyph(t.s, g); }
        else if (d.style == BAGUETTE_) { if (c == ' ') g.adv = 300; for (auto& t : imp_baguette::T) if (t.c == c) baguetteGlyph(t.w, t.s, g); }
        else if (d.style == SLIP_ || d.style == SLIPLIGHT_) { if (c == ' ') g.adv = 330; for (auto& t : imp_slipstream::T) if (t.c == c) slipGlyph(c, (float)t.w, t.s, d.style == SLIP_ ? 1.0f : 0.70f, g); }
        else if (c == ' ') g.adv = d.style == OFFAL_ ? 330 : (d.space + d.gap) * 100;
        else if (d.style == OFFAL_) offalGlyph(cps[i], m[c], cps[i] != c, g);
        else rowsGlyph(d, cps[i], m[c], g);
    });
    if (d.cap) return write(family, G, cps, (d.cap + 1) * 100, d.desc * 100, 500);
    return write(family, G, cps, 850, 250, 480);
}
}
