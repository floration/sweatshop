// levels.h - the world: 150 puzzles in eleven regions, and the hub they hang off. verify.cpp solves and walks all of it at build time.
// The puzzles themselves are in puzzles.h. The hub is built from rules, not drawn by hand:
//  - every region is a grid of islets, three across, one puzzle on each, easier ones first
//  - a causeway between two islets comes up when either of their puzzles is solved, so a hard one can always be walked around
//  - past the last row lies a plaza with the region's gate: a light puzzle played right on the hub with what the region taught
//  - lighting the gate's crystal brings the whole next region up out of the sea
//  - the first lighthouse stands after region 4, the last one after region 11
// Regions sit side by side and run alternately north and south, so the way through is one long winding path.
#pragma once
#include "puzzles.h"

static const int NLEVELS = (int)(sizeof LEVELS / sizeof LEVELS[0]), NGATES = (int)(sizeof GATE_MAPS / sizeof GATE_MAPS[0]), NREGIONS = 11;
static const char* const REGION_NAME[NREGIONS] = { "the shore", "the glasshouse", "the prism isles", "the reach", "the frost", "the pond", "the echo coast", "the harbour", "opal bay", "the locks", "the deep" };
static const char GATE_SAVE[8] = "WXYZ<>=";   // what old saves called the first seven gates
static const int LIGHT_REGION = 3;            // the first lighthouse is behind this region's gate

struct Prog { bool solved[160], gates[NREGIONS], kept; };   // everything that is saved about how far you are (kept: the first light is lit)

static inline int regionOfLevel(int li) { return LEVELS[li].region; }
static int regionFirst(int r) { for (int i = 0; i < NLEVELS; i++) if (LEVELS[i].region == r) return i; return 0; }
static int regionCount(int r) { int n = 0; for (int i = 0; i < NLEVELS; i++) n += LEVELS[i].region == r; return n; }
static int levelByName(const char* s) { for (int i = 0; i < NLEVELS; i++) if (!strcmp(LEVELS[i].name, s)) return i; return -1; }
static int levelByKey(char k) { for (int i = 0; i < NLEVELS; i++) if (k && LEVELS[i].key == k) return i; return -1; }
static const char* levelLabel(int li) { static char s[16]; snprintf(s, sizeof s, "%d-%d", LEVELS[li].region + 1, li - regionFirst(LEVELS[li].region) + 1); return s; }

struct GateDef { int x0, y0, x1, y1, ex, ey, crystal; };   // the courtyard's box (inclusive), its entrance, and its crystal's cell
struct Causeway { int region, lv[3]; };
enum Deco : u8 { D_NONE, D_FLOWER, D_LIGHT, D_PAD };
// rise: 0 always there; 1..99 the region (that number) has come up; 100..199 gate (n - 100) is lit; 1000+ causeway (n - 1000)
struct HubMap {
    int w, h; u8 terr[MAXC], reg[MAXC], deco[MAXC], zone[MAXC]; short rise[MAXC]; Obj obj[MAXC];
    int startX[NREGIONS], startY[NREGIONS]; GateDef gate[NREGIONS]; std::vector<Causeway> ways; std::vector<int> land, live;   // land: every land cell; live: cells whose pieces animate
    int light[2], pad[2];
};

static inline bool regionUp(int r, const Prog& p) { return r == 0 || (r == LIGHT_REGION + 1 ? p.kept : p.gates[r - 1]); }
static bool riseUp(const HubMap& m, int code, const Prog& p) {
    if (!code) return true; if (code < 100) return regionUp(code, p); if (code < 1000) return p.gates[code - 100];
    const Causeway& c = m.ways[code - 1000]; if (!regionUp(c.region, p)) return false; for (int l : c.lv) if (l >= 0 && p.solved[l]) return true; return false;
}

static void loadHub(HubMap& m) {
    const int PITCH = 26, NORTH = 10, SOUTH = 48;   // NORTH, SOUTH: the first plaza row at either end
    m.w = 2 + PITCH * NREGIONS + 2; m.h = 54; size_t cells = (size_t)(m.w * m.h); m.ways.clear(); m.land.clear(); m.live.clear();
    memset(m.terr, 0, cells); memset(m.reg, 0, cells); memset(m.deco, 0, cells); memset(m.zone, 0, cells); memset(m.rise, 0, cells * sizeof(short)); memset(m.obj, 0, cells * sizeof(Obj));
    auto at = [&](int x, int y) { return y * m.w + x; };
    // land only ever goes where there is still sea
    auto put = [&](int x, int y, int region, int rise) { int i = at(x, y); if (m.terr[i] != T_WATER) return; m.terr[i] = T_GROUND; m.reg[i] = (u8)region; m.rise[i] = (short)rise; };
    auto line = [&](int x0, int y0, int x1, int y1, int region, int rise) { for (;;) { put(x0, y0, region, rise); if (x0 == x1 && y0 == y1) break; if (x0 != x1) x0 += x1 > x0 ? 1 : -1; else y0 += y1 > y0 ? 1 : -1; } };
    for (int r = 0; r < NREGIONS; r++) {
        const int X = 2 + r * PITCH, first = regionFirst(r), n = regionCount(r), rows = (n + 2) / 3; const bool up = !(r & 1); const int base = r;   // base: the rise code of the region itself
        int ix[15], iy[15], isl[15]; (void)isl;
        // islets: 0 is in the middle of the first row, 1 to its left, 2 to its right, and so on
        for (int k = 0; k < n; k++) {
            int row = k / 3, c = k % 3 == 0 ? 1 : k % 3 == 1 ? 0 : 2; u32 h = hash2(r, k, 1234); bool edge = row == 0 || row == rows - 1;
            ix[k] = X + 4 + c * 8 + (c == 1 && edge ? 0 : (int)(h % 3) - 1); iy[k] = (up ? SOUTH - 6 - 7 * row : NORTH + 4 + 7 * row) + (c == 1 ? 0 : (int)((h >> 4) % 3) - 1);
            for (int y = 0; y < 4; y++) for (int x = -2; x <= 2; x++) { int corner = (x == -2 || x == 2) && (y == 0 || y == 3) ? (y ? 2 : 0) + (x > 0) : -1; if (corner >= 0 && (h >> (8 + corner)) & 1) continue; put(ix[k] + x, iy[k] + y, r, base); }
            m.obj[at(ix[k], iy[k] + 1)].type = O_GATE; m.obj[at(ix[k], iy[k] + 1)].ori = (u8)(first + k);
            // a tree or some flowers on a corner that is there
            for (int corner = 0; corner < 4; corner++) { int i = at(ix[k] + (corner & 1 ? 2 : -2), iy[k] + (corner & 2 ? 3 : 0)); if (m.terr[i] != T_GROUND) continue; u32 v = (h >> (14 + corner * 3)) & 7; if (v < 3) m.terr[i] = T_TREE; else if (v < 6) m.deco[i] = D_FLOWER; }
        }
        m.startX[r] = ix[0]; m.startY[r] = iy[0] + 2;
        auto way = [&](int a, int b, int c) { Causeway w = { r, { a < 0 ? -1 : first + a, b < 0 ? -1 : first + b, c < 0 ? -1 : first + c } }; m.ways.push_back(w); return 1000 + (int)m.ways.size() - 1; };
        auto across = [&](int a, int b) { int w = way(a, b, -1), xa = ix[a] + 2, xb = ix[b] - 2, xm = (xa + xb) / 2, ya = iy[a] + 2, yb = iy[b] + 2; line(xa, ya, xm, ya, r, w); line(xm, ya, xm, yb, r, w); line(xm, yb, xb, yb, r, w); };
        auto down = [&](int a, int b) { int w = way(a, b, -1), ya = iy[a] + 3, yb = iy[b], ym = (ya + yb) / 2; line(ix[a], ya, ix[a], ym, r, w); line(ix[a], ym, ix[b], ym, r, w); line(ix[b], ym, ix[b], yb, r, w); };
        for (int k = 0; k < n; k += 3) { if (k + 1 < n) across(k + 1, k); if (k + 2 < n) across(k, k + 2); }
        for (int k = 3; k < n; k++) { if (up) down(k, k - 3); else down(k - 3, k); }
        // the plaza, and the way to it from the last row
        int last = (rows - 1) * 3, py = up ? NORTH : SOUTH, wl = way(last, last + 1 < n ? last + 1 : -1, last + 2 < n ? last + 2 : -1);
        for (int y = 0; y < 2; y++) for (int x = 1; x <= 23; x++) put(X + x, py + y, r, base);
        if (up) line(ix[last], iy[last], ix[last], py + 1, r, wl);
        else { line(ix[last], iy[last] + 3, ix[last], iy[last] + 4, r, wl); line(ix[last], iy[last] + 4, X + 2, iy[last] + 4, r, wl); line(X + 2, iy[last] + 4, X + 2, py, r, wl); }
        // the gate's courtyard, stamped in just north of the plaza
        static Board g; char err[128] = ""; if (!parseLevel(GATE_MAPS[r], g, err)) { printf("gate map %d: %s\n", r, err); continue; }
        GateDef& gd = m.gate[r]; gd.x0 = X + 12 - g.w / 2; gd.y0 = py - g.h; gd.x1 = gd.x0 + g.w - 1; gd.y1 = py - 1; gd.ex = gd.x0 + g.px; gd.ey = gd.y0 + g.py; gd.crystal = -1;
        for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) { int i = at(gd.x0 + x, gd.y0 + y), k = g.idx(x, y); m.zone[i] = (u8)(r + 1); if (g.terr[k] == T_WATER) continue; m.terr[i] = g.terr[k]; m.obj[i] = g.obj[k]; m.reg[i] = (u8)r; m.rise[i] = (short)base; if (g.obj[k].type == O_TARGET) gd.crystal = i; }
        for (int y = gd.ey + 1; y < py; y++) put(gd.ex, y, r, base);
        // lighthouses stand beside the gate that leads to them
        int which = r == LIGHT_REGION ? 0 : r == NREGIONS - 1 ? 1 : -1;
        if (which >= 0) { for (int y = -5; y <= -2; y++) for (int x = 18; x <= 22; x++) put(X + x, py + y, r, 100 + r); put(X + 20, py - 1, r, 100 + r); m.light[which] = at(X + 20, py - 4); m.pad[which] = at(X + 20, py - 3); m.terr[m.light[which]] = T_WALL; m.deco[m.light[which]] = D_LIGHT; m.deco[m.pad[which]] = D_PAD; }
        // the way on: along the plaza's row to the middle islet of the next region's first row
        if (r + 1 < NREGIONS) { int nx = X + PITCH + 12, y = up ? NORTH + 1 : SOUTH; line(X + 24, y, nx, y, r + 1, r + 1); if (up) line(nx, y, nx, NORTH + 4, r + 1, r + 1); else line(nx, y, nx, SOUTH - 3, r + 1, r + 1); }
        for (int x = 1; x <= 23; x += 4) { int i = at(X + x + (int)(hash2(r, x, 9) % 2), py + 1); if (hash2(x, r, 10) & 1) m.deco[i] = D_FLOWER; }
    }
    for (int i = 0; i < (int)cells; i++) { if (m.terr[i] != T_WATER) m.land.push_back(i); u8 t = m.obj[i].type; if (t == O_TURN || t == O_TARGET || m.terr[i] == T_LILY || m.terr[i] == T_SLUICE) m.live.push_back(i); }
}

static int gateAt(const HubMap& m, int x, int y) { if (x < 0 || y < 0 || x >= m.w || y >= m.h) return -1; return (int)m.zone[y * m.w + x] - 1; }

// the hub as a board: the same rules as the puzzles. Land that is not up yet is sea, with nothing on it.
static void buildHubBoard(const HubMap& m, const Prog& p, Board& b) {
    b.w = m.w; b.h = m.h; b.px = m.startX[0]; b.py = m.startY[0]; b.pdir = 2; b.n = 0; b.zone = m.zone; size_t cells = (size_t)(m.w * m.h); memset(b.terr, 0, cells); memset(b.obj, 0, cells * sizeof(Obj));
    for (int i : m.land) if (riseUp(m, m.rise[i], p)) { b.terr[i] = m.terr[i]; b.obj[i] = m.obj[i]; }
}

// cut one gate's courtyard out of the hub board, for hints; returns the crystal's cell in it
static int cutGate(const HubMap& m, const Board& full, int g, Board& sub) {
    const GateDef& gd = m.gate[g]; clearBoard(sub); sub.w = gd.x1 - gd.x0 + 1; sub.h = gd.y1 - gd.y0 + 1; sub.px = full.px - gd.x0; sub.py = full.py - gd.y0; sub.pdir = 2;
    for (int y = 0; y < sub.h; y++) for (int x = 0; x < sub.w; x++) { int fi = (gd.y0 + y) * m.w + gd.x0 + x, si = y * sub.w + x; sub.terr[si] = full.terr[fi]; sub.obj[si] = full.obj[fi]; }
    return (gd.crystal / m.w - gd.y0) * sub.w + gd.crystal % m.w - gd.x0;
}
