// Art baker. Reads the two Legend of Zink packs, goochie's frame sheet and font, and writes
//   src\art.inc     tiles, sprites, palettes, paper frame and font as one packed blob (not committed)
//   data\world.txt  the first world, put together from the packs' example layouts (only when it's missing)
#include "img.h"
#include "../src/kinds.h"
#include <functional>
static const std::string Z = "assets\\zink\\Legend_of_Zink_Asset_Pack\\", I = "assets\\ice\\LOZ_Ice_Zone_Asset_Pack_Update\\";
static Project P; static FontArt F;

// ---- palettes ----
// colours the ground is made of; they go in slot 1 so F_KEY can cut them out
static int groundRank(u32 c) {
    int r = c >> 16, g = c >> 8 & 255, b = c & 255;
    if (g > 140 && r < 40 && b < 90) return 0;            // grass
    if (r > 235 && g > 235 && b > 235) return 1;          // snow
    if (r > 235 && g > 200 && b < 150) return 2;          // sand
    if (r > 235 && g > 140 && g < 175 && b < 90) return 3; // cave floor
    if (b > 230 && r > 160 && g > 160) return 4;          // ice cave floor
    return 99;
}
static int lum(u32 c) { return (int)((c >> 16) * 3 + (c >> 8 & 255) * 6 + (c & 255)); }
typedef std::set<u32> CSet;
struct PalSet { CSet c; int cx = 0, cy = 0, id = 0; };
static CSet cellSet(const Img& im, int px, int py) {
    std::map<u32, int> h; for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { u32 c = im.at(px + x, py + y); if (c != CLEAR) h[c]++; }
    while (h.size() > 4) { auto m = h.begin(); for (auto i = h.begin(); i != h.end(); ++i) if (i->second < m->second) m = i; h.erase(m); }
    CSet s; for (auto& e : h) s.insert(e.first); return s;
}
// makes the palettes an image (or a family of images) needs
static std::vector<PalSet> makePals(const std::vector<const Img*>& ims, const std::string& name) {
    std::vector<PalSet> v; std::vector<std::pair<CSet, std::pair<int, int>>> all;
    for (auto im : ims) for (int y = 0; y < im->h; y += 8) for (int x = 0; x < im->w; x += 8) { CSet s = cellSet(*im, x, y); if (!s.empty()) all.push_back({ s, { x, y } }); }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first.size() > b.first.size(); });
    for (auto& a : all) {
        bool have = false; for (auto& p : v) if (std::includes(p.c.begin(), p.c.end(), a.first.begin(), a.first.end())) { have = true; break; }
        if (have) continue;
        PalSet* best = nullptr;
        for (auto& p : v) { CSet u = p.c; u.insert(a.first.begin(), a.first.end()); if (u.size() <= 4 && a.first.size() >= 2) { best = &p; p.c = u; break; } }
        if (!best) { PalSet p; p.c = a.first; p.cx = a.second.first; p.cy = a.second.second; v.push_back(p); }
    }
    for (size_t i = 0; i < v.size(); i++) {
        std::vector<u32> c(v[i].c.begin(), v[i].c.end());
        std::sort(c.begin(), c.end(), [](u32 a, u32 b) { return lum(a) < lum(b); });
        int g = -1; for (size_t k = 0; k < c.size(); k++) if (groundRank(c[k]) < 99 && (g < 0 || groundRank(c[k]) < groundRank(c[g]))) g = (int)k;
        if (g > 0 && name.find("spr") == std::string::npos) std::rotate(c.begin(), c.begin() + g, c.begin() + g + 1);
        Pal p; p.name = (name.compare(0, 3, "spr") == 0 ? name.substr(3) : name) + (v.size() > 1 ? sf(" %d", (int)i + 1) : ""); for (size_t k = 0; k < 4; k++) p.c[k] = c[std::min(k, c.size() - 1)];
        v[i].id = (int)P.pals.size(); P.pals.push_back(p);
    }
    return v;
}
static int dist(u32 a, u32 b) { int r = (int)(a >> 16) - (int)(b >> 16), g = (int)(a >> 8 & 255) - (int)(b >> 8 & 255), l = (int)(a & 255) - (int)(b & 255); return r * r + g * g + l * l; }
static void convert(const Img& im, int px, int py, const std::vector<PalSet>& pals, u8* out, u16& pal) {
    CSet s = cellSet(im, px, py); if (s.empty()) { memset(out, 0, 64); pal = 0; return; }
    const PalSet* b = nullptr; int bd = 1 << 30;
    for (auto& p : pals) if (std::includes(p.c.begin(), p.c.end(), s.begin(), s.end())) { int d = abs(p.cx - px) + abs(p.cy - py); if (d < bd) { bd = d; b = &p; } }
    if (!b) { printf("bake: no palette for a cell at %d,%d\n", px, py); return; }
    pal = (u16)b->id; const Pal& q = P.pals[b->id];
    for (int i = 0; i < 64; i++) { u32 c = im.at(px + i % 8, py + i / 8); if (c == CLEAR) { out[i] = 0; continue; } int k = 0; for (int j = 1; j < 4; j++) if (dist(q.c[j], c) < dist(q.c[k], c)) k = j; out[i] = (u8)(k + 1); }
}

// ---- tile sheets ----
static Img g_sheet[SHEET_N];
static int tileId(int sheet, int px, int py) { return SHEETS[sheet].first + (py / 8) * SHEETS[sheet].cols + px / 8; }
static void rect(int sheet, int x, int y, int w, int h, int col) { for (int yy = y; yy < y + h; yy += 8) for (int xx = x; xx < x + w; xx += 8) P.tiles[tileId(sheet, xx, yy)].col = (u8)col; }
static int flatCol(const Tile& t) { for (u8 v : t.px) if (v != t.px[0]) return -1; return t.px[0]; }   // the slot of a one-color tile, else -1
static double groundPart(const Img& im, int px, int py) { int n = 0; for (int i = 0; i < 64; i++) { u32 c = im.at(px + i % 8, py + i / 8); if (c != CLEAR && groundRank(c) < 99) n++; } return n / 64.0; }
static double blackPart(const Img& im, int px, int py) { int n = 0; for (int i = 0; i < 64; i++) { u32 c = im.at(px + i % 8, py + i / 8); if (c != CLEAR && lum(c) < 100) n++; } return n / 64.0; }
static void pitRect(int s, int x, int y, int w, int h) { for (int yy = y; yy < y + h; yy += 8) for (int xx = x; xx < x + w; xx += 8) P.tiles[tileId(s, xx, yy)].col = blackPart(g_sheet[s], xx, yy) > .6 ? C_PIT : C_OPEN; }
static void bakeSheet(int s, const char* name) {
    auto pals = makePals({ &g_sheet[s] }, name);
    for (int y = 0; y < SHEETS[s].rows; y++) for (int x = 0; x < SHEETS[s].cols; x++) {
        Tile& t = P.tiles[SHEETS[s].first + y * SHEETS[s].cols + x]; convert(g_sheet[s], x * 8, y * 8, pals, t.px, t.pal);
        bool clear = true; for (u8 v : t.px) clear &= v == 0;
        t.col = clear || groundPart(g_sheet[s], x * 8, y * 8) > .68 ? C_OPEN : C_SOLID;
    }
}
static void collisions() {
    const int S = C_SOLID, O = C_OPEN;
    // field sheet
    rect(0, 160, 96, 64, 64, S); rect(0, 128, 160, 32, 48, S); rect(0, 160, 0, 112, 96, S); rect(0, 160, 160, 64, 48, S); rect(0, 240, 176, 16, 16, S);
    rect(0, 256, 144, 48, 48, S); rect(0, 264, 160, 32, 16, O); rect(0, 304, 176, 16, 16, O); rect(0, 304, 160, 16, 16, S); rect(0, 224, 96, 32, 48, O); rect(0, 224, 144, 32, 32, O); rect(0, 224, 176, 16, 16, O);
    rect(0, 272, 96, 64, 48, O); rect(0, 96, 160, 16, 16, C_STAIRS); rect(0, 80, 176, 16, 16, O); rect(0, 96, 176, 16, 16, O); rect(0, 80, 192, 32, 16, O); rect(0, 112, 160, 16, 48, O);
    rect(0, 0, 192, 80, 32, S); rect(0, 80, 208, 128, 32, O); rect(0, 208, 192, 64, 48, S); rect(0, 272, 192, 64, 32, C_WATER); rect(0, 272, 224, 64, 16, S);
    rect(0, 272, 0, 16, 16, C_BUSH); rect(0, 288, 0, 16, 16, O); rect(0, 304, 0, 32, 16, C_GRASS); rect(0, 336, 0, 16, 16, O); rect(0, 352, 0, 64, 16, S);
    rect(0, 272, 16, 32, 80, S); rect(0, 288, 64, 16, 16, O); rect(0, 304, 16, 112, 80, S); rect(0, 336, 96, 80, 80, S); rect(0, 304, 144, 32, 48, S); rect(0, 304, 176, 16, 16, O);
    rect(0, 336, 176, 48, 48, S); pitRect(0, 336, 176, 48, 48); rect(0, 336, 176, 48, 8, S); rect(0, 384, 192, 16, 32, O);
    rect(0, 416, 0, 48, 48, S); rect(0, 432, 16, 16, 16, O); rect(0, 416, 48, 48, 48, S); rect(0, 424, 56, 32, 32, O); pitRect(0, 464, 0, 48, 48);
    rect(0, 464, 48, 48, 48, O); rect(0, 480, 48, 16, 48, S); rect(0, 496, 64, 16, 16, S); rect(0, 464, 80, 16, 16, C_STAIRS); rect(0, 416, 96, 32, 32, S); rect(0, 448, 96, 32, 32, C_PIT); rect(0, 480, 96, 16, 32, S); rect(0, 496, 96, 16, 16, S); rect(0, 496, 112, 16, 16, O);
    rect(0, 400, 128, 112, 96, S); rect(0, 0, 240, 336, 192, C_WATER);
    rect(0, 512, 0, 288, 432, S);
    rect(0, 560, 48, 16, 16, O); rect(0, 656, 64, 48, 32, O); rect(0, 336, 224, 176, 208, S);
    rect(0, 464, 224, 48, 48, O); rect(0, 464, 272, 48, 16, O);                                          // farm: straw and brick floor
    for (int k = 0; k < 2; k++) { int y = k * 96; rect(0, 368, 240 + y, 16, 16, O); rect(0, 400, 256 + y, 16, 16, O); rect(0, 352, 272 + y, 16, 16, O); rect(0, 384, 288 + y, 16, 16, O); }
    rect(0, 512, 304, 80, 96, O); rect(0, 592, 256, 16, 16, O); rect(0, 608, 400, 16, 16, O); rect(0, 656, 288, 80, 144, O);   // rugs, plain floors
    // ice sheet
    rect(1, 160, 96, 64, 64, S); rect(1, 128, 160, 32, 48, S); rect(1, 160, 0, 96, 48, C_ICE); rect(1, 224, 16, 16, 16, O); rect(1, 160, 48, 48, 48, S); rect(1, 208, 48, 48, 80, O);
    rect(1, 256, 0, 176, 80, S); rect(1, 224, 128, 32, 64, S); rect(1, 224, 160, 16, 24, O); rect(1, 160, 160, 48, 48, S); rect(1, 168, 176, 32, 16, O); rect(1, 208, 160, 16, 16, S); rect(1, 208, 176, 16, 16, O);
    rect(1, 256, 80, 64, 128, S); rect(1, 272, 192, 16, 16, O); rect(1, 304, 128, 112, 80, S); rect(1, 96, 160, 16, 16, C_STAIRS); rect(1, 112, 160, 16, 32, O); rect(1, 96, 176, 16, 16, O); rect(1, 80, 176, 16, 16, O);
    rect(1, 0, 192, 16, 16, C_BUSH); rect(1, 16, 192, 16, 16, O); rect(1, 32, 192, 16, 16, C_GRASS); rect(1, 48, 192, 16, 16, O); rect(1, 64, 192, 48, 16, S); rect(1, 112, 192, 16, 16, O); rect(1, 208, 192, 32, 16, O); rect(1, 240, 192, 16, 16, S);
    rect(1, 0, 208, 48, 48, S); rect(1, 16, 224, 16, 16, O); pitRect(1, 48, 208, 48, 48); rect(1, 0, 256, 48, 48, S); rect(1, 8, 264, 32, 32, O);
    rect(1, 48, 256, 48, 48, O); rect(1, 64, 256, 16, 48, S); rect(1, 48, 272, 16, 16, S); rect(1, 80, 272, 16, 16, S); rect(1, 48, 288, 16, 16, C_STAIRS);
    rect(1, 0, 304, 32, 32, S); rect(1, 32, 304, 32, 32, C_PIT); rect(1, 64, 304, 16, 32, S); rect(1, 80, 304, 16, 16, S); rect(1, 80, 320, 16, 16, O); rect(1, 0, 336, 96, 48, C_ICE);
    rect(1, 96, 208, 192, 176, S); for (int k = 0; k < 2; k++) { int x = k * 96; rect(1, 128 + x, 224, 16, 16, O); rect(1, 160 + x, 240, 16, 16, O); rect(1, 112 + x, 256, 16, 16, O); rect(1, 144 + x, 272, 16, 16, O); }
    rect(1, 288, 208, 64, 176, S); rect(1, 288, 256, 48, 32, O); rect(1, 256, 320, 80, 64, O); rect(1, 320, 240, 16, 16, O); rect(1, 272, 304, 16, 16, O);
    rect(1, 416, 192, 16, 32, O); rect(1, 432, 176, 48, 48, O); rect(1, 352, 208, 64, 16, S);
    rect(1, 344, 296, 80, 80, S); rect(1, 368, 320, 32, 32, O); rect(1, 384, 320, 16, 16, C_ICE); rect(1, 368, 304, 16, 16, O); rect(1, 400, 320, 16, 16, O); rect(1, 352, 336, 16, 16, O); rect(1, 384, 352, 16, 16, O);
    rect(1, 480, 176, 96, 208, S); rect(1, 512, 208, 32, 32, O); rect(1, 576, 160, 64, 112, O); rect(1, 320, 80, 80, 48, O);
    // one flat color is water, floor or sand, never a wall (black is the dark outside a room)
    for (auto& t : P.tiles) { if (t.col != S || !t.px[0]) continue; bool flat = true; for (u8 v : t.px) flat &= v == t.px[0]; u32 c = P.pals[t.pal].c[t.px[0] - 1]; int r = c >> 16, g = c >> 8 & 255, b = c & 255; if (flat && r + g + b > 60) t.col = b > 200 && r < 40 && g < 110 ? C_WATER : O; }
}

// ---- finding tiles by their pixels ----
typedef std::vector<u32> Key;
static Key keyOf(const Img& im, int px, int py) { Key k(64); for (int i = 0; i < 64; i++) k[i] = im.at(px + i % 8, py + i / 8); return k; }
static std::map<Key, int> g_pool[3];
static int g_extraY = 0, g_spareN = 0;
static int findTile(const Key& k, int first) { for (int i = 0; i < 3; i++) { int s = i == 0 ? first : i == 1 ? (first == 0 ? 1 : 0) : 2; auto f = g_pool[s].find(k); if (f != g_pool[s].end()) return f->second; } return -1; }

// ---- sprites ----
static int frameW(const std::string& n, int w, int h) {
    if (n.find("sprZink") == 0) return 48;
    if (n.find("sprGoblin") == 0 || n.find("sprIceSlime") == 0 && h == 40) return 48;
    if (n.find("Knight") != std::string::npos && h == 32) return 32;
    if (n.find("sprFairy") == 0) return 24;
    if (n.find("sprToad") == 0) return h == 24 ? 24 : w;
    if (n.find("sprHUDAssign") == 0) return 24;
    if (n == "sprFire.png") return 8;
    if (n == "sprBatShadow.png") return 16;
    if (h == 24) return 16;
    return std::min(w, h);
}
static std::string family(std::string n) {
    if (n.find("Zink") != std::string::npos) return "sprZink";
    if (!n.empty() && strchr("NESW", n.back()) && n.size() > 5) n.pop_back();
    for (const char* a : { "Attack", "Throw", "Cast", "Idle", "Jump", "Fly", "Roost", "Shadow", "Walk", "Run", "Eat", "Surprised", "Tongue", "ShellUp", "Pose", "Search", "Cry", "WithPacifier", "WithHat", "Destroyed", "Particle", "Spawn", "Destroy" }) { size_t k = n.find(a); if (k != std::string::npos && k > 4) n = n.substr(0, k); }
    return n;
}
static void sprites() {
    struct Src { std::string name; Img im; int fw; }; std::map<std::string, std::vector<Src>> fam;
    const char* dirs[] = { "Zink\\PNG\\Zink_Weapons_and_Shield\\", "NPCs\\PNG\\", "Enemies\\PNG\\", "Collectables\\PNG\\", "Effects\\PNG\\", "HUD\\PNG\\", "Menu_Icons\\PNG\\", "Props\\PNG\\" };
    std::vector<std::string> order; std::set<std::string> seen;
    for (auto d : dirs) for (int p = 0; p < 2; p++) for (auto& f : listFiles((p ? I : Z) + d, ".png")) {
        Src s; if (!loadPNG((p ? I : Z) + d + f, s.im) || s.im.w > 1000 || s.im.w == 200 || !seen.insert(f).second) continue;
        s.fw = frameW(f, s.im.w, s.im.h); s.name = f.substr(0, f.size() - 4);
        size_t k = s.name.find("WeaponsAndShield"); if (k != std::string::npos) s.name.erase(k, 16);
        std::string g = family(s.name); if (!fam.count(g)) order.push_back(g); fam[g].push_back(s);
    }
    for (auto& g : order) {
        std::vector<const Img*> ims; for (auto& s : fam[g]) ims.push_back(&s.im);
        auto pals = makePals(ims, g);
        for (auto& s : fam[g]) {
            Sprite q; q.name = s.name.substr(3); q.fw = s.fw / 8; q.fh = (s.im.h + 7) / 8; q.frames = s.im.w / s.fw; q.ox = s.fw / 2; q.oy = s.im.h;
            if (g == "sprZink") { q.oy = 32; q.delay = 7; }
            if (s.im.h == 40) q.oy = 32;
            if (q.name.find("Goblin") == 0) q.oy = 24;
            q.loop = q.name.find("Explosion") == std::string::npos && q.name.find("Splash") == std::string::npos && q.name.find("Death") == std::string::npos && q.name.find("Fall") == std::string::npos;
            if (!q.loop) q.delay = 5;
            q.cells.resize((size_t)q.fw * q.fh * q.frames);
            for (int f = 0; f < q.frames; f++) for (int y = 0; y < q.fh; y++) for (int x = 0; x < q.fw; x++) { SCell& c = q.at(f, x, y); convert(s.im, f * s.fw + x * 8, y * 8, pals, c.px, c.pal); }
            P.sprites.push_back(q);
        }
    }
}

// ---- the extra sheet: doors, chests, pots and props, cut-out tree tops, whatever the layouts have that the sheets don't ----
static int g_ex = 0, g_ey = 0, g_eh = 0;
static void place(const Img& im, int& x, int& y) { if (g_ex + im.w > 256) { g_ex = 0; g_ey += g_eh; g_eh = 0; } x = g_ex; y = g_ey; for (int j = 0; j < im.h; j++) for (int i = 0; i < im.w; i++) g_sheet[2].set(x + i, y + j, im.at(i, j)); g_ex += (im.w + 7) & ~7; g_eh = std::max(g_eh, (im.h + 7) & ~7); }
static Img cutTree(const Img& s, int sx, int sy) {   // the top of a lone tree with the ground around it removed
    Img t; t.make(32, 16); for (int y = 0; y < 16; y++) for (int x = 0; x < 32; x++) t.set(x, y, s.at(sx + x, sy + y));
    u32 g = t.at(0, 0); std::vector<std::pair<int, int>> q; for (int x = 0; x < 32; x++) q.push_back({ x, 0 }); for (int y = 0; y < 16; y++) { q.push_back({ 0, y }); q.push_back({ 31, y }); }
    while (!q.empty()) { auto [x, y] = q.back(); q.pop_back(); if (t.at(x, y) != g || x < 0 || y < 0 || x > 31 || y > 15) continue; t.set(x, y, CLEAR); q.push_back({ x + 1, y }); q.push_back({ x - 1, y }); q.push_back({ x, y + 1 }); q.push_back({ x, y - 1 }); }
    return t;
}
static int g_treeAt[2][2];

#include "world_gen.h"

// ---- our own art, made after everything else so no palette or tile number the world uses moves ----
static void ownSprite(const char* name, int w, int h, int ox, int oy, int pal, std::function<int(int, int)> px) {
    Sprite s; s.name = name; s.fw = w; s.fh = h; s.ox = ox; s.oy = oy; s.cells.resize((size_t)w * h);
    for (int y = 0; y < h * 8; y++) for (int x = 0; x < w * 8; x++) { SCell& c = s.at(0, x >> 3, y >> 3); c.pal = (u8)pal; c.px[(y & 7) * 8 + (x & 7)] = (u8)px(x, y); }
    P.sprites.push_back(s);
}
static void ownArt() {
    // pits with a cut edge on whichever sides are ground
    Pal g; g.name = "PIT"; g.c[0] = g_sheet[0].at(50, 40); g.c[1] = 0x000000; g.c[2] = 0x503000; g.c[3] = 0xA87000; int gp = (int)P.pals.size(); P.pals.push_back(g);
    for (int m = 0; m < 16; m++) {
        Tile& t = P.tiles[PIT_TILES + m]; t.pal = (u8)gp; t.col = C_PIT;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            int v = 2;
            if (m & 2) { if (y == 7) v = x % 4 == 1 ? 1 : 3; else if (y == 6) v = x & 1 ? 3 : 2; }
            if (m & 8) { if (x == 0) v = y % 4 == 2 ? 1 : 3; else if (x == 1) v = y & 1 ? 4 : 3; }
            if (m & 4) { if (x == 7) v = y % 4 == 0 ? 1 : 3; else if (x == 6) v = y & 1 ? 3 : 4; }
            if (m & 1) { static const char* R[5] = { "31333133", "44344434", "34443444", "33433343", "23232323" }; if (y < 5 && !(m & 8 && x == 0) && !(m & 4 && x == 7)) v = R[y][x] - '0'; }
            t.px[y * 8 + x] = (u8)v;
        }
    }
    Pal b; b.name = "PLANK"; b.c[0] = 0x000000; b.c[1] = 0x704010; b.c[2] = 0xC88838; b.c[3] = 0xF8D078; int bp = (int)P.pals.size(); P.pals.push_back(b);
    // two boards side by side: a runs along them 0..len-1, c across them 0..10
    auto board = [](int a, int c, int len) {
        if (a < 0 || a >= len || c < 0 || c > 10) return 0;
        if (a == 0 || a == len - 1) return c == 0 || c == 5 || c == 10 ? 0 : 1;
        if (c == 0 || c == 5 || c == 10) return 1;
        int k = c % 5; if ((a == 2 || a == len - 3) && k == 2) return 1;   // nails
        if (k == 1) return 4; if (k == 4) return 2;
        return (a * 3 + (c > 5 ? 5 : 0)) % 11 < 3 && k == 3 ? 2 : 3;       // grain
    };
    ownSprite("PlankAcross", 3, 2, 12, 13, bp, [&](int x, int y) { return board(x, y - 3, 24); });
    ownSprite("PlankDown", 2, 3, 8, 12, bp, [&](int x, int y) { return board(y, x - 3, 24); });
    ownSprite("IconPlank", 2, 2, 8, 16, bp, [&](int x, int y) { return board(x, y - 3, 16); });
    // three logs tied together with two ropes
    auto raft = [](int x, int y) {
        int k = x % 5; if (y == 0 || y == 15) return k == 0 ? 0 : 1; if (k == 0) return 1;
        if (y == 3 || y == 12) return k == 2 ? 4 : 3; if (y == 4 || y == 13) return 1;
        if (y == 1 || y == 14) return k == 4 ? 2 : 4;                      // cut ends
        if (k == 1) return 4; if (k == 4) return 2; return (y * 3 + x) % 7 < 2 && k == 3 ? 2 : 3;
    };
    ownSprite("Raft", 2, 2, 8, 8, bp, raft); ownSprite("IconRaft", 2, 2, 8, 16, bp, raft);
    // a small cloud to stand on, and a rounder one for the bag. 1 outline, 2 shade, 3 white
    Pal w; w.name = "CLOUD"; w.c[0] = 0x3048A8; w.c[1] = 0x98C8F8; w.c[2] = 0xF8F8F8; w.c[3] = 0xF8F8F8; int wp = (int)P.pals.size(); P.pals.push_back(w);
    static const char* CL[8] = { "0000011111100000", "0111133333311110", "1333333333333331", "1333333333333331", "1233333333333321", "1222332222332221", "0111221111221110", "0000110000110000" };
    static const char* CI[16] = { "0000000000000000", "0000001111000000", "0000013333100000", "0000133333311000", "0011133333333100", "0133333333333310", "1333333333333331", "1333333333333331", "1333333333333331", "1233333333333321", "1223333233332221", "0122222222222210", "0011122111221100", "0000011000110000", "0000000000000000", "0000000000000000" };
    ownSprite("Cloud", 2, 1, 8, 8, wp, [&](int x, int y) { return CL[y][x] - '0'; }); ownSprite("IconCloud", 2, 2, 8, 16, wp, [&](int x, int y) { return CI[y][x] - '0'; });
    // a pair of armbands. 1 outline, 2 shade, 3 orange, 4 shine
    Pal a; a.name = "WINGS"; a.c[0] = 0x501000; a.c[1] = 0xC84000; a.c[2] = 0xF88000; a.c[3] = 0xF8F8F8; int ap = (int)P.pals.size(); P.pals.push_back(a);
    static const char* WI[16] = { "0011111100000000", "0133333310000000", "1344333331000000", "1343111331000000", "1331000131000000", "1331000131111100", "1233111331333310", "1223333313443331", "0122222213431331", "0011111113310131", "0000000013310131", "0000000012331331", "0000000012233321", "0000000001222210", "0000000000111100", "0000000000000000" };
    ownSprite("IconWings", 2, 2, 8, 16, ap, [&](int x, int y) { return WI[y][x] - '0'; });
    // the ball you shoot, a big one for the bag, and the drops it bursts into. 1 outline, 2 shade, 3 light, 4 shine
    Pal l; l.name = "BALL"; l.c[0] = 0x102060; l.c[1] = 0x3888E8; l.c[2] = 0x98D8F8; l.c[3] = 0xF8F8F8; int lp = (int)P.pals.size(); P.pals.push_back(l);
    static const char* BA[8] = { "00111100", "01333310", "13443331", "13433331", "13333321", "12333221", "01222210", "00111100" };
    ownSprite("Ball", 1, 1, 4, 4, lp, [&](int x, int y) { return BA[y][x] - '0'; });
    ownSprite("IconBall", 2, 2, 8, 16, lp, [&](int x, int y) {
        auto d = [&](float cx, float cy) { return (x - cx) * (x - cx) + (y - cy) * (y - cy); }; float r = d(7.5f, 8.5f);
        return r > 44 ? 0 : r > 31 ? 1 : d(5, 6) < 3.5f ? 4 : d(5.5f, 6.5f) > 34 ? 2 : 3; });
    Sprite s; s.name = "BallPop"; s.fw = s.fh = 2; s.ox = s.oy = 8; s.frames = 3; s.delay = 4; s.loop = false; s.cells.resize(12);
    for (int f = 0; f < 3; f++) for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        static const float R[3] = { 3, 5.2f, 7 }, S[3] = { 1.4f, 1, .6f }; int v = 0;
        for (int k = 0; k < 8; k++) if (fabsf(x - 7.5f - cosf(k * .7854f) * R[f]) <= S[f] && fabsf(y - 7.5f - sinf(k * .7854f) * R[f]) <= S[f]) v = f == 0 ? 4 : f == 1 ? 3 : 2;
        SCell& c = s.at(f, x >> 3, y >> 3); c.pal = (u8)lp; c.px[(y & 7) * 8 + (x & 7)] = (u8)v;
    }
    P.sprites.push_back(s);
}

#include "packs.h"

// ---- the frame sheet: light and dark pixels, no see-through ones, so what is outside of a frame has to be worked out ----
static void frame(const Img& im, int id, int px, int py, int n, bool square, int corner) {
    Frame& f = F.frames[id]; f.n = n; f.c = corner; f.px.assign((size_t)n * n, 0); auto lit = [&](int x, int y) { return lum(im.at(px + x, py + y)) > 1200; };
    std::vector<int> l(n, n), r(n, -1), t(n, n), b(n, -1); int L = n, R = -1, T = n, B = -1;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (lit(x, y)) { l[y] = std::min(l[y], x); r[y] = std::max(r[y], x); t[x] = std::min(t[x], y); b[x] = std::max(b[x], y); L = std::min(L, x); R = std::max(R, x); T = std::min(T, y); B = std::max(B, y); }
    // outside: beyond the first and last light pixel of its row and of its column. Empty rows, and striped borders, go by the whole frame.
    // For ragged edges (ropes, stamps, crossed beams...) being beyond one of the two is enough
    static const std::set<int> RAGGED = { 0, 1, 2, 4, 11, 12, 14, 15, 25, 28, 30, 36, 40, 41, 42, 95, 96, 117, 118, 121, 124, 125, 126, 130, 131, 132, 133, 134, 135 }; bool ragged = RAGGED.count(id) > 0;
    for (int i = 0; i < n; i++) { if (square || r[i] < 0) { l[i] = L; r[i] = R; } if (square || b[i] < 0) { t[i] = T; b[i] = B; } }
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { bool ir = x >= l[y] && x <= r[y], ic = y >= t[x] && y <= b[x], in = (ragged ? ir && ic : ir || ic) && x >= L && x <= R && y >= T && y <= B; f.px[(size_t)y * n + x] = lit(x, y) ? 1 : in ? 2 : 0; }
    // a hole that isn't joined to the outside is part of the frame
    std::vector<int> q; auto go = [&](int x, int y) { if (x >= 0 && y >= 0 && x < n && y < n && f.px[(size_t)y * n + x] == 0) { f.px[(size_t)y * n + x] = 3; q.push_back(y * n + x); } };
    for (int i = 0; i < n; i++) { go(i, 0); go(i, n - 1); go(0, i); go(n - 1, i); } while (!q.empty()) { int k = q.back(), x = k % n, y = k / n; q.pop_back(); go(x + 1, y); go(x - 1, y); go(x, y + 1); go(x, y - 1); }
    for (auto& v : f.px) v = v == 0 ? 2 : v == 3 ? 0 : v;
    f.dark = !lit(n / 2, n / 2);
}
static bool frames(const Img& im) {
    if (im.w < 328 || im.h < 480) { printf("bake: frames_1-bit.png is not the sheet this expects\n"); return false; }
    int id = 0; for (int i = 0; i < 4; i++) frame(im, id++, 16 + i * 56, 16, 48, i == 3, 8);
    for (int y = 0; y < 6; y++) for (int x = 0; x < (y < 3 ? 7 : 6); x++) frame(im, id++, 16 + x * 32, 80 + y * 32, 32, y == 0 && x >= 3 && x <= 5, x == 6 && y == 2 ? 12 : 8);
    static const int N[8] = { 13, 13, 13, 13, 12, 10, 13, 13 }; for (int y = 0; y < 8; y++) for (int x = 0; x < N[y]; x++) frame(im, id++, 16 + x * 24, 288 + y * 24, 24, y == 7 && x >= 10, 8);
    // the page with the folded corner: a dark line round the fold
    Frame& p = F.frames[FRAME_PAGE]; for (auto& v : p.px) if (v == 2) v = 0;
    for (int y = 20; y < 31; y++) { int last = -1, fold = 0; for (int x = 0; x < 32; x++) if (p.px[y * 32 + x]) last = x; for (int x = 20; x < 31; x++) if (!p.px[y * 32 + x] && x < last) fold = 1; for (int x = 20; x < 31; x++) if (!p.px[y * 32 + x] && (x < last || !fold && y < 27)) p.px[y * 32 + x] = 2; }
    printf("frames: %d\n", id); return id == FRAME_N;
}

int main(int argc, char**) {
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (!loadPNG(Z + "Tiles\\tileBaseTileset.png", g_sheet[0]) || !loadPNG(I + "Tiles\\tileIceZoneTileset.png", g_sheet[1])) { printf("bake: the art packs aren't in assets\\ (put both zips in uploads\\)\n"); return 1; }
    P.tiles.resize(TILE_N); P.pals.push_back(Pal()); P.pals[0].name = "BLANK"; P.pals[0].c[0] = 0xFFFFFF; P.pals[0].c[1] = 0xAAAAAA; P.pals[0].c[2] = 0x555555;
    g_sheet[2].make(256, 512);
    for (int s = 0; s < 2; s++) { Img t = cutTree(g_sheet[s], 128, 160); place(t, g_treeAt[s][0], g_treeAt[s][1]); }
    for (int p = 0; p < 2; p++) for (auto d : { "Tiles\\Interactable_Tiles\\PNG\\", "Props\\PNG\\" }) for (auto& f : listFiles((p ? I : Z) + d, ".png")) { Img m; int x, y; if (loadPNG((p ? I : Z) + d + f, m) && m.h >= 16) place(m, x, y); }
    g_ex = 0; g_ey += g_eh; g_eh = 8;
    for (int s = 0; s < 3; s++) for (int y = 0; y < g_sheet[s].h; y += 8) for (int x = 0; x < g_sheet[s].w; x += 8) { Key k = keyOf(g_sheet[s], x, y); bool clear = true; for (u32 c : k) clear &= c == CLEAR; g_pool[s].emplace(k, clear ? 0 : tileId(s, x, y)); }
    composeWorld();          // pictures of every map; adds the cells neither sheet has to the extra sheet
    printf("extra sheet: %d of %d rows used\n", (g_ey + g_eh) / 8, SHEETS[2].rows);
    if (g_ey + g_eh > g_sheet[2].h - 8) { printf("bake: the extra sheet is full\n"); return 1; }
    bakeSheet(0, "FIELD"); bakeSheet(1, "ICE"); bakeSheet(2, "EXTRA"); collisions();
    // water, waves, waterfall and posts move
    P.anims.push_back({ tileId(0, 0, 240), 42, 6, 4, 600, 12 }); P.anims.push_back({ tileId(0, 208, 192), 2, 6, 4, 2, 6 }); P.anims.push_back({ tileId(0, 272, 192), 2, 6, 4, 2, 14 });
    sprites(); ownArt();
    printf("%d palettes, %d sprites\n", (int)P.pals.size(), (int)P.sprites.size());
    if (P.pals.size() > (size_t)PACK_PAL) { printf("bake: too many palettes\n"); return 1; }
    if (!bakePacks()) return 1;
    // developer tool: pictures of every sheet with a 16 px grid, thicker every 5 tiles
    if (GetFileAttributesA("obj\\dump_sheets") != INVALID_FILE_ATTRIBUTES) { CreateDirectoryA("test_results", 0); for (int s = 0; s < SHEET_N; s++) for (int y = 0, j = 0; y < g_sheet[s].h; y += 400, j++) for (int x = 0, i = 0; x < g_sheet[s].w; x += 480, i++) savePNG(sf("test_results\\sheet_%02d_%d%d.png", s, i, j), g_sheet[s], x, y, std::min(480, g_sheet[s].w - x), std::min(400, g_sheet[s].h - y), 3, 16); }
    if (P.pals.size() >= (size_t)PAL_MAX) { printf("bake: too many palettes\n"); return 1; }
    // the frames, three sizes of them
    Img fr; if (!loadPNG("uploads\\frames_1-bit.png", fr) && !loadPNG("assets\\frames_1-bit.png", fr)) { printf("bake: no frames_1-bit.png\n"); return 1; }
    if (!frames(fr)) return 1;
    FonFont fon; if (!loadFon("uploads\\Zeldadx.fon", fon, false) && !loadFon("assets\\Zeldadx.fon", fon, false)) { printf("bake: no Zeldadx.fon\n"); return 1; }
    for (int c = 0; c < 256; c++) for (int y = 0; y < 9; y++) F.rows[c][y] = fon.g[c].rows[y];
    auto blob = packArt(P, F); FILE* f = fopen("src\\art.inc", "wb"); if (!f) return 1;
    for (size_t i = 0; i < blob.size(); i++) { fprintf(f, "%d,", blob[i]); if (i % 40 == 39) fputc('\n', f); } fclose(f);
    printf("art: %d KB packed\n", (int)blob.size() / 1024);
    CreateDirectoryA("data", 0);
    if (argc > 1 || GetFileAttributesA("data\\world.txt") == INVALID_FILE_ATTRIBUTES) { buildWorld(); std::string t = saveText(P); f = fopen("data\\world.txt", "wb"); if (!f) return 1; fwrite(t.data(), 1, t.size(), f); fclose(f); printf("world: %d rooms, %d KB\n", (int)P.rooms.size(), (int)t.size() / 1024); }
    return 0;
}
