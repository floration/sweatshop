#pragma once
// THE ARCHIVE and everything behind its pads: a scene for every pack, and one gallery per kind of tile (src\kinds.h) with
// every tile of every pack laid out to walk round.
struct PadTo { std::string room, say; int tx, ty; bool gallery; }; static std::vector<PadTo> g_pads;
static int hubX(int i) { return 3 + i * 2; }   // where pad i of a row stands
static int T16(int s, int tx, int ty) { return tileId(s, tx * 16, ty * 16); }
static u32 g_rnd = 9; static int rndN(int n) { g_rnd = g_rnd * 1103515245 + 12345; return (int)(g_rnd >> 16 & 32767) % n; }
struct Scene : Pack {
    static int& nx() { static int x = 0; return x; }
    int W, H; Scene(const char* n, int w, int h) : W(w), H(h) { start(n, SCENE_MAP, nx(), 0, w, h); nx() += w * 2 + 8; }
    size_t at(int cx, int cy) const { return (size_t)cy * r.w + cx; }
    void fillWith(int t, int c = C_OPEN) { area(0, 0, W, H, t, c); }
    void px(int s, int x0, int y0, int w, int h, int x, int y, int c = C_SOLID) { stamp(*this, s, x0, y0, w, h, x * 2, y * 2, c); }   // by its pixels on the sheet
    void obj(int s, int tx, int ty, int w, int h, int x, int y, int c = C_SOLID) { px(s, tx * 16, ty * 16, w * 16, h * 16, x, y, c); }
    void keyed(int s, int tx, int ty, int w, int h, int x, int y, int c = C_SOLID) { obj(s, tx, ty, w, h, x, y, c); for (int j = y * 2; j < (y + h) * 2; j++) for (int i = x * 2; i < (x + w) * 2; i++) if (r.in(i, j)) r.L[1][at(i, j)].fl = F_KEY; }   // without its ground color
    void col(int x, int y, int w, int h, int c) { for (int j = y * 2; j < (y + h) * 2; j++) for (int i = x * 2; i < (x + w) * 2; i++) if (r.in(i, j)) r.col[at(i, j)] = (u8)c; }
    void bare(int x, int y, int w, int h) { for (int j = y * 2; j < (y + h) * 2; j++) for (int i = x * 2; i < (x + w) * 2; i++) if (r.in(i, j)) r.L[1][at(i, j)] = Cell(); }
    // the gray sheets in another palette
    void tint(int k) { for (auto& l : r.L) for (auto& c : l) if (c.t >= SHEETS[SH_MONO].first) c.pal = (u16)(g_tint[k] + 1); }
    void padTo(int x, int y, const char* to, int tx, int ty) { bare(x, y, 1, 1); put(x, y, isle(8, 18), C_OPEN); Obj o; o.type = O_WARP; o.x = x * 16 + 2; o.y = y * 16 + 3; o.w = 12; o.h = 10; o.room = to; o.tx = tx; o.ty = ty; r.objs.push_back(o); }
    void pad(int x, int y, const char* say, bool gallery = false) { int k = 0; for (auto& p : g_pads) k += p.gallery == gallery; padTo(x, y, "THE ARCHIVE", hubX(k) * 16 + 8, (gallery ? 4 : 8) * 16 + 14); g_pads.push_back({ r.name, say, x * 16 + 8, y * 16 + 30, gallery }); }
    void post(int x, int y, const char* t) { fieldObj(*this, 240, 176, 1, 1, x, y); sign(x, y, t); }
    void greenPost(int x, int y, const char* t) { px(SH_BASIC, 0, 128, 16, 16, x, y); sign(x, y, t); }
    // water with a shore from a piece of a sheet: what is light on it is land
    void shore(int s, int x0, int y0, int w, int h, int cx, int cy) { for (int y = 0; y < h; y += 8) for (int x = 0; x < w; x += 8) { if (cellClear(s, x0 + x, y0 + y)) continue; int land = 0; for (int i = 0; i < 64; i++) { u32 c = g_sheet[s].at(x0 + x + i % 8, y0 + y + i / 8); land += c != CLEAR && c != 0x1E7AA1 && c != 0x155773 && lum(c) > 1100; } cell(cx + x / 8, cy + y / 8, tileId(s, x0 + x, y0 + y), land > 26 ? C_OPEN : C_WATER, 1); } }
    void frame(int s, int x0, int y0, int n, int e, int x, int y, int w, int h, int l, int c) { nine(*this, s, x0, y0, n, e, x * 2, y * 2, w * 2, h * 2, l, c); }
};
// a room from one of the 6x6 pieces the Zink sheets have: walls two tiles thick, and a door for each side
struct Den : Scene {
    int s, ox, oy; Den(const char* n, int w, int h, int sheet, int x0, int y0, int floor) : Scene(n, w, h), s(sheet), ox(x0), oy(y0) {
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { bool l = x < 2, e = x >= w - 2, t = y < 2, b = y >= h - 2; if (!l && !e && !t && !b) { put(x, y, floor, C_OPEN); continue; }
            put(x, y, T16(s, ox + (l ? x : e ? 6 - (w - x) : t ? 3 : 2), oy + (t ? y : b ? 6 - (h - y) : l ? 2 : 3)), C_SOLID); } }
    void doorTo(int side, int k, const char* to, int tx, int ty) { int x = side == DIR_W ? 1 : side == DIR_E ? W - 2 : k, y = side == DIR_N ? 1 : side == DIR_S ? H - 2 : k; put(x, y, T16(s, ox + (side == DIR_N ? 2 : side == DIR_S ? 3 : side == DIR_E ? 4 : 1), oy + (side == DIR_N ? 1 : side == DIR_S ? 4 : side == DIR_E ? 2 : 3)), C_OPEN); warp(x, y, to, tx, ty, side, side == DIR_S ? 4 : side == DIR_N ? 0 : 2); }
};
// where you stand after coming in through a door of a room w x h
static int inX(int w, int side, int k) { return side == DIR_W ? 40 : side == DIR_E ? w * 16 - 40 : k * 16 + 8; }
static int inY(int h, int side, int k) { return side == DIR_N ? 46 : side == DIR_S ? h * 16 - 34 : k * 16 + 14; }

// ---- Bit Tiles: a town, a hedge maze and the way into the cavern ----
static void bitTown() {
    const int B = SH_BASIC; Scene d("BIT TOWN", 36, 20); int lit = tileId(B, 16, 24); for (int y = 0; y < d.r.h; y++) for (int x = 0; x < d.r.w; x++) d.cell(x, y, tileId(B, rndN(12) ? 24 : 0, 48), C_OPEN);
    d.frame(B, 8, 16, 4, 1, 2, 2, 15, 7, 0, C_OPEN); d.frame(B, 8, 16, 4, 1, 2, 11, 15, 7, 0, C_OPEN); d.frame(B, 8, 16, 4, 1, 18, 11, 9, 7, 0, C_OPEN); for (int x = 2; x < 34; x++) for (int y = 9; y < 11; y++) d.put(x, y, tileId(B, 72 + (x & 1) * 16, (y & 1) * 16), C_OPEN);
    for (int x = 0; x < 36; x += 2) { d.px(B, x % 6 == 4 ? 64 : x % 4 * 16, 96, 32, 32, x, 0); d.px(B, x % 6 == 2 ? 64 : x % 4 * 16, 96, 32, 32, x, 18); } for (int y = 2; y < 18; y += 2) { d.px(B, 0, 96, 32, 32, 0, y); d.px(B, 32, 96, 32, 32, 34, y); }
    // houses, two of them open
    struct { int x, y, roof; const char* to; } H[4] = { { 3, 3, 48, "GREEN MANOR" }, { 9, 3, 80, "TIMBER HALL" }, { 4, 12, 80, 0 }, { 10, 12, 48, 0 } };
    for (auto& h : H) { d.px(B, 112, h.roof, 40, 32, h.x, h.y); d.px(B, 112, 112, 40, 32, h.x, h.y + 2); if (!h.to) continue; d.col(h.x + 1, h.y + 3, 1, 1, C_OPEN); d.warp(h.x + 1, h.y + 3, h.to, inX(20, DIR_S, 10), inY(12, DIR_S, 0), DIR_N); }
    for (int x : { 2, 7, 13, 16 }) d.px(B, 104, 0, 16, 32, x, 6 + (x > 10)); for (int x : { 24, 31 }) d.px(B, 104, 0, 16, 32, x, 11); d.px(B, 104, 32, 32, 16, 13, 5); d.px(B, 48, 72, 16, 16, 14, 7); d.px(B, 64, 72, 16, 16, 15, 7); d.px(B, 32, 64, 16, 24, 7, 3); d.px(B, 96, 56, 16, 16, 12, 5); d.px(B, 16, 136, 24, 8, 13, 3); d.px(B, 16, 136, 24, 8, 14, 4);
    d.px(B, 96, 88, 16, 32, 8, 14); d.px(B, 96, 88, 16, 32, 15, 12); d.px(B, 48, 72, 16, 16, 14, 15); d.px(B, 80, 72, 16, 16, 2, 16, C_OPEN); d.px(B, 96, 72, 16, 16, 13, 13, C_OPEN); d.px(B, 32, 64, 16, 24, 7, 12); d.px(B, 96, 48, 16, 8, 9, 12); d.px(B, 16, 136, 24, 8, 8, 17); d.px(B, 104, 32, 32, 16, 2, 14);
    // the hedge maze
    static const char* M[7] = { "###############", "#..#.....#....#", "#.##.###.#.##.#", "#....#...#..#.#", "#.####.####.#.#", "#...........#.#", "#####.#######.#" }; for (int y = 0; y < 7; y++) for (int x = 0; x < 15; x++) d.put(x + 19, y + 2, M[y][x] == '#' ? tileId(B, 0, 64) : lit, M[y][x] == '#' ? C_SOLID : C_OPEN);
    // sprouts on a lit lawn, a leafy patch, and the cave
    for (int x = 19; x < 26; x += 2) { d.px(B, 80, 72, 16, 16, x, 12, C_OPEN); d.px(B, 96, 72, 16, 16, x, 16, C_OPEN); } stamp(d, B, 40, 8, 32, 32, 42, 27, C_OPEN); d.px(B, 64, 40, 32, 32, 29, 12); d.px(B, 64, 40, 16, 32, 31, 12); d.px(B, 64, 40, 16, 32, 28, 12); d.px(B, 64, 40, 16, 32, 32, 12); d.col(30, 13, 1, 1, C_OPEN); d.warp(30, 13, "CRYSTAL CAVERN", 17 * 16 + 8, 3 * 16 + 14, DIR_S); d.px(B, 96, 56, 16, 16, 33, 14);
    d.greenPost(18, 8, "BIT TOWN. North: the hedge maze. South: the cavern. Straight on: a tree."); d.greenPost(28, 15, "CRYSTAL CAVERN. Bring a light. It's all right, the walls glow."); d.greenPost(6, 8, "GREEN MANOR. Wipe your feet, both of them."); d.greenPost(12, 8, "TIMBER HALL. Built out of a forest that didn't mind.");
    d.pad(17, 12, "BIT TOWN: hedges, houses and a hole in the rock."); d.who("GREEN LASS", 14, 9, "Two houses are open. The other two are for looks."); d.who("GREEN KID", 23, 9, "I lost a gem in the hedges. Finders keepers, I guess."); d.who("GREEN FARMER", 12, 16, "I water the stumps. You never know."); d.who("GREEN GEM", 20, 3); d.who("GREEN GEM", 30, 3); d.who("CHERRIES", 27, 3); d.who("GREEN RABBIT", 21, 14, "(It pretends to be a bush.)"); d.who("GREEN BLOB", 32, 16); d.done();
}
// ---- the manors: the rooms and furniture of the Zink sheets ----
static void manors() {
    const int F = SH_FIELD, C = SH_ICE;
    { Den d("GREEN MANOR", 20, 12, C, 6, 13, T16(C, 20, 15)); d.obj(C, 16, 20, 5, 4, 7, 4, C_OPEN); d.obj(C, 18, 13, 2, 1, 2, 2); d.obj(C, 20, 13, 2, 2, 4, 2); d.obj(C, 18, 14, 2, 2, 16, 8); d.obj(C, 18, 16, 3, 2, 14, 5, C_OPEN); d.obj(C, 21, 16, 1, 2, 17, 2); d.obj(C, 18, 18, 2, 2, 2, 8); d.obj(C, 20, 18, 1, 2, 4, 8); d.obj(C, 13, 19, 1, 1, 6, 5); d.obj(C, 14, 19, 1, 1, 12, 5); d.obj(C, 15, 19, 1, 1, 6, 6); d.obj(C, 16, 19, 1, 1, 15, 2); d.obj(C, 8, 15, 1, 1, 13, 2); d.obj(C, 8, 16, 1, 1, 14, 2); d.obj(C, 14, 15, 2, 2, 2, 5);
      d.doorTo(DIR_S, 10, "BIT TOWN", 4 * 16 + 8, 7 * 16 + 14); d.doorTo(DIR_N, 10, "MANOR UPSTAIRS", inX(20, DIR_S, 10), inY(12, DIR_S, 0)); d.who("GREEN MAID", 13, 7, "The rug is worth more than the house. Walk round it. ...Or don't."); d.who("GREEN GRANDMA", 5, 7, "Upstairs is just like downstairs, with stars on the walls."); d.done(); }
    { Den d("MANOR UPSTAIRS", 20, 12, C, 12, 13, T16(C, 20, 15)); d.obj(C, 6, 20, 6, 4, 7, 4, C_OPEN); d.obj(C, 12, 20, 4, 4, 2, 4, C_OPEN); d.obj(C, 18, 18, 2, 2, 15, 7); d.obj(C, 20, 13, 2, 2, 5, 2); d.obj(C, 18, 13, 2, 1, 12, 2); d.obj(C, 21, 16, 1, 2, 17, 2); d.obj(C, 9, 16, 1, 1, 17, 9);
      d.doorTo(DIR_S, 10, "GREEN MANOR", inX(20, DIR_N, 10), inY(12, DIR_N, 0)); d.who("GREEN TEEN", 12, 8, "I'm grounded. Upstairs. Work that one out."); d.who("GREEN GHOST", 15, 4); d.who("GREEN GEM", 3, 2); d.done(); }
    { Den d("TIMBER HALL", 20, 12, F, 32, 0, T16(F, 38, 16)); d.obj(F, 32, 21, 5, 4, 7, 4, C_OPEN); d.obj(F, 32, 19, 3, 2, 14, 7, C_OPEN); d.obj(F, 32, 16, 2, 2, 2, 2); d.obj(F, 34, 16, 2, 2, 4, 2); d.obj(F, 36, 16, 1, 2, 6, 2); d.obj(F, 37, 17, 2, 1, 12, 2); d.obj(F, 40, 16, 2, 2, 14, 2); d.obj(F, 35, 19, 2, 2, 16, 2); d.obj(F, 37, 19, 2, 2, 2, 5); d.obj(F, 37, 21, 2, 2, 2, 8); d.obj(F, 37, 23, 2, 2, 5, 8); d.obj(F, 32, 18, 2, 1, 14, 5); d.obj(F, 34, 18, 2, 1, 16, 5); d.obj(F, 39, 16, 1, 2, 17, 8); d.obj(F, 38, 18, 1, 1, 12, 7);
      d.doorTo(DIR_S, 10, "BIT TOWN", 10 * 16 + 8, 7 * 16 + 14); d.who("ISLE GRANDMA", 13, 8, "Every plank was a friend. Now they're all roommates."); d.who("BREAD", 7, 9); d.done(); }
}
// ---- Meus Tiles: their cave map as it is, and a wood of giants from the big trees ----
static void crystalCavern() {
    Scene d("CRYSTAL CAVERN", g_cavern.w / 16, g_cavern.h / 16); for (int y = 0; y < d.r.h; y++) for (int x = 0; x < d.r.w; x++) { int t = g_cavePool[keyOf(g_cavern, x * 8, y * 8)]; d.cell(x, y, t, P.tiles[t].col); }
    d.col(17, 1, 1, 4, C_OPEN);
    // where you can walk to from the door; nobody stands on top of the rocks
    { std::vector<u8> seen(d.r.col.size()); std::vector<int> q{ 3 * 2 * d.r.w + 34 }; while (!q.empty()) { int k = q.back(); q.pop_back(); if (seen[k] || (d.r.col[k] != C_OPEN && d.r.col[k] != C_WATER)) continue; seen[k] = 1; int x = k % d.r.w, y = k / d.r.w; if (x) q.push_back(k - 1); if (x + 1 < d.r.w) q.push_back(k + 1); if (y) q.push_back(k - d.r.w); if (y + 1 < d.r.h) q.push_back(k + d.r.w); } int n = 0; for (size_t k = 0; k < seen.size(); k++) if (!seen[k]) d.r.col[k] = C_SOLID; else n++; printf("packs: %d cells of the cavern can be walked\n", n); }
    d.warp(17, 1, "BIT TOWN", 30 * 16 + 8, 14 * 16 + 14, DIR_S); d.pad(7, 22, "CRYSTAL CAVERN: a cave, as its maker drew it.");
    d.who("GREEN BAT", 10, 10); d.who("GREEN BAT", 26, 14); d.who("GREEN SPIDER", 22, 15); d.who("GREEN SPIDER", 28, 6); d.who("GREEN BLOB", 9, 9); d.who("GREEN BLOB", 30, 17); d.who("GREEN GHOST", 25, 24); d.who("GREEN GOLEM", 13, 24); d.who("GREEN MONK", 18, 5, "Forty years I've lived in this cave. The crystals don't pay rent either."); for (auto& q : { std::pair<int, int>(6, 3), { 31, 8 }, { 24, 11 }, { 8, 16 }, { 29, 23 } }) d.who("GREEN GEM", q.first, q.second); d.done();
}
static void giantWoods() {
    const int M = SH_MEUS; Scene d("GIANT WOODS", 44, 22); d.fillWith(green(4, 12)); for (int y = 0; y < 22; y++) for (int x = 0; x < 44; x++) if (rndN(3) == 0) d.put(x, y, T16(SH_GB200, rndN(4), 3), C_OPEN); else if (rndN(12) == 0) d.obj(SH_GB200, 1 + rndN(2) * 2, 5, 1, 1, x, y, C_OPEN);
    // the last two rows of a trunk stand in your way, the rest is over your head. t0..t1: its cells
    auto tree = [&](int px, int py, int w, int h, int cx, int cy, int t0, int t1) { for (int y = 0; y < h / 8; y++) for (int x = 0; x < w / 8; x++) { if (cellClear(M, px + x * 8, py + y * 8)) continue; bool low = y >= h / 8 - 2, trunk = low && x >= t0 && x <= t1; d.cell(cx + x, cy + y, tileId(M, px + x * 8, py + y * 8), trunk ? C_SOLID : -1, low ? 1 : 2); } };
    for (auto& q : { std::pair<int, int>(6, 4), { 34, 20 }, { 66, 3 } }) tree(0, 0, 80, 120, q.first, q.second, 3, 6); for (auto& q : { std::pair<int, int>(22, 8), { 56, 9 }, { 14, 26 }, { 72, 28 } }) tree(80, 40, 56, 80, q.first, q.second, 2, 4); for (auto& q : { std::pair<int, int>(32, 5), { 46, 10 }, { 4, 32 }, { 62, 26 } }) tree(136, 80, 48, 40, q.first, q.second, 2, 3); for (auto& q : { std::pair<int, int>(40, 3), { 24, 30 }, { 52, 32 }, { 80, 20 } }) tree(184, 80, 32, 40, q.first, q.second, 1, 2); for (auto& q : { std::pair<int, int>(18, 20), { 30, 24 }, { 48, 24 }, { 60, 36 }, { 2, 22 } }) tree(216, 96, 24, 24, q.first, q.second, 1, 1);
    // hedges round it, and an old wall with a dark arch
    for (int x = 0; x < 44; x++) for (int y : { 0, 21 }) { d.bare(x, y, 1, 1); d.put(x, y, tileId(SH_BASIC, 0, 64), C_SOLID); } for (int y = 0; y < 22; y++) for (int x : { 0, 43 }) { d.bare(x, y, 1, 1); d.put(x, y, tileId(SH_BASIC, 0, 64), C_SOLID); } for (int x : { 26, 28, 31 }) d.px(M, 240, 88, 32, 32, x, 2); d.px(M, 288, 96, 40, 24, 22, 13);
    d.post(26, 11, "GIANT WOODS. The trees are to scale. You aren't."); d.pad(27, 11, "GIANT WOODS: mind your head."); d.who("GREEN LASS", 18, 13, "I've been walking round this one since breakfast."); d.who("GREEN SPIDER", 8, 13); d.who("GREEN SPIDER", 36, 13); d.who("GREEN BLOB", 28, 17); d.who("GREEN BLOB", 13, 5); d.who("GREEN RABBIT", 25, 9, "(It has never seen the top.)"); d.who("MUSHROOM", 39, 18); d.who("MUSHROOM", 3, 3); d.who("GREEN GEM", 41, 3); d.done();
}
// ---- Unity Black White: four crypts in a row, the same stone in four lights ----
static void crypts() {
    const int M = SH_MONO; static const char* N[4] = { "STONE CRYPT", "BLUE CRYPT", "GOLD CRYPT", "RED CRYPT" };
    for (int k = 0; k < 4; k++) {
        const int W = 20, H = 12; Scene d(N[k], W, H); for (int y = 0; y < H; y += 2) for (int x = 0; x < W; x += 2) { bool side = x == 0 || x == W - 2, top = y == 0, low = y == H - 2; d.put(x, y, 0); for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) d.cell(x * 2 + i, y * 2 + j, tileId(M, (top && !side ? 176 : side || low ? 64 : rndN(4) ? 0 : 32) + i * 8, j * 8), side || top || low ? C_SOLID : C_OPEN); }
        d.px(M, 0, 64, 40, 56, 4, 0); d.px(M, 120, 64, 40, 56, 13, 0); d.px(M, 72, 64, 24, 56, 9, 1); d.px(M, 104, 96, 16, 16, 8, 0); d.px(M, 192, 96, 16, 16, 11, 0); for (int x : { 7, 12 }) d.px(M, 160, 0, 16, 32, x, 0); d.px(M, 240, 0, 24, 24, 2, 0); d.px(M, 240, 0, 24, 24, 16, 0);
        // what lies about differs from room to room
        d.px(M, 128, 0, 16, 32, 3 + k, 6, C_SOLID); d.px(M, 104, 80, 16, 16, 14 - k, 7); d.px(M, 112, 32, 16, 32, 15, 5 + k % 2 * 2); d.px(M, 64, 32, 8, 32, 12 - k * 2, 7); d.px(M, 176, 32, 8, 32, 7 + k, 7); d.px(M, 104, 96, 16, 16, 9, 8, C_OPEN); d.px(M, 192, 96, 16, 16, 10, 8, C_OPEN);
        for (int s = 0; s < 2; s++) { if (s ? k == 3 : k == 0) continue; int x = s ? W - 2 : 0; d.col(x, 4, 2, 2, C_OPEN); for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) d.cell(x * 2 + i, 8 + j, tileId(M, i * 8, j * 8), C_OPEN); for (int j = 4; j < 6; j++) d.warp(s ? W - 1 : 0, j, N[k + (s ? 1 : -1)], s ? 40 : W * 16 - 40, j * 16 + 14, s ? DIR_E : DIR_W, 2); }
        if (k == 0) { d.pad(5, 8, "THE CRYPTS: one stone, four lights."); d.post(4, 8, "THE CRYPTS. The statue is only sleeping. It's stone. It's very asleep."); d.who("SKELETON", 14, 9); d.who("GREEN MONK", 7, 9, "Gray, blue, gold, red. Same four tiles of floor. I swept them all."); d.who("SKELETON", 11, 5); }
        if (k == 1) { d.who("PHANTOM", 5, 8); d.who("PHANTOM", 13, 9); d.who("SKULLBLADE", 10, 6); } if (k == 2) { d.who("SKELLY KNIGHT", 13, 9); d.who("SKELLY DANCER", 5, 8); d.who("GREEN GEM", 3, 3); d.who("HONEYCOMB", 16, 3); } if (k == 3) { d.who("FIRE SLIME", 6, 8); d.who("SHIELDER", 14, 9); d.who("BOMBO", 10, 6); d.who("RED POTION", 17, 9); }
        if (k) d.tint(k - 1); d.done();
    }
}
// ---- the GB Adventure Environment demo: panels, a pit in each and a floor that floats ----
static void shadeHall() {
    const int E = SH_SHADE; Scene d("SHADE HALL", 28, 14); int black = tileId(E, 0, 136); for (int y = 0; y < d.r.h; y++) for (int x = 0; x < d.r.w; x++) d.cell(x, y, black, C_SOLID); d.frame(E, 8, 8, 4, 1, 1, 3, 26, 10, 0, C_OPEN);
    for (int i = 0; i < 8; i++) d.px(E, 48, i % 2 ? 48 : 0, 48, 48, 2 + i * 3, 0); for (int i = 0; i < 8; i += 2) { for (int j = 0; j < 4; j++) for (int c = 0; c < 2; c++) d.cell((3 + i * 3) * 2 + c, 2 + j, black, C_SOLID); }
    // three shaded doorways standing free, frames of light on the floor, stones that cracked, and a hole or two
    for (int x : { 5, 12, 19 }) d.px(E, 0, 96, 48, 40, x, 7); for (int x : { 2, 9, 23 }) d.px(E, 0, 48, 32, 32, x, 4, C_OPEN); for (int i = 0; i < 16; i++) d.put(2 + rndN(24), 4 + rndN(8), T16(E, 0, 5), C_OPEN); for (int x : { 16, 23 }) { for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) d.cell(x * 2 + i, 20 + j, black, C_PIT); }
    d.pad(14, 5, "SHADE HALL: mostly shade."); d.post(12, 5, "SHADE HALL. The doors are drawn on. The holes aren't."); d.who("PHANTOM", 9, 10); d.who("PHANTOM", 25, 6); d.who("SKELETON", 4, 10); d.who("RED POTION", 26, 11); d.who("ISLE NOCTURNE", 17, 5, "I like it here. Nobody asks what color my hat is."); d.done();
}
// ---- Ages Past: a harbor from the parts the coast left over, and the same from the pack's small set ----
static void harbor() {
    const int A = SH_AGES; Scene d("AGES HARBOR", 40, 24); d.fillWith(ages(304, GRASS_Y)); for (int i = 0; i < 60; i++) d.put(1 + rndN(38), 1 + rndN(12), ages(320 + rndN(5) * 16, GRASS_Y + 64), C_OPEN);
    // a paved square with a cracked rim, brick lanes, a sandy corner, two ponds
    for (int y = 3; y < 11; y++) for (int x = 15; x < 26; x++) d.put(x, y, ages(SIMPLE_X + (x * 2 + y) % (y & 1 ? 8 : 9) * 16, FLOORS_Y + (y & 1 ? 16 : 80)), C_OPEN); d.frame(A, 0, FLOORS_Y + 160, 8, 2, 14, 2, 13, 10, 0, C_OPEN); for (int y = 4; y < 10; y++) for (int x = 16; x < 25; x++) d.put(x, y, ages(SIMPLE_X + (x + y) % 6 * 16, FLOORS_Y + 32 + (y % 2) * 16), C_OPEN);
    for (int x : { 2, 7, 28, 33 }) d.px(A, 112, FLOORS_Y + 160, 80, 48, x, 12, C_OPEN); d.frame(A, SIMPLE_X, GRASS_Y + 128, 8, 3, 28, 2, 11, 8, 0, C_OPEN); d.shore(A, 0, 64, 96, 96, 4, 4); d.shore(A, 144, 32, 32, 32, 18, 14); d.shore(A, 112, 16, 64, 16, 14, 20); d.shore(A, 176, 0, 16, 64, 24, 6);
    // the harbor: rock shore, planks, islands of sand and rock, breakwaters
    deep(d, 0, 32, 80, 16); nine(d, A, 176, 608, 6, 2, -4, 30, 88, 24, 1, 0, true); for (int x : { 8, 20, 32 }) for (int y : { 28, 36 }) d.px(A, 112, FLOORS_Y + 96, 64, 64, x, y / 2, C_OPEN); d.px(A, 48, 624, 32, 32, 14, 19, C_OPEN); d.px(A, 224, 624, 32, 32, 27, 19, C_OPEN); d.px(A, 256, 608, 16, 48, 3, 19, C_OPEN); d.px(A, 272, 640, 48, 16, 36, 20, C_OPEN); for (int x : { 5, 25, 37 }) d.px(A, 16, FLOORS_Y + 64, 48, 40, x - 1, 21); for (int x : { 13, 18, 30 }) d.px(A, 64, FLOORS_Y + 112, 16, 16, x, 21);
    d.post(20, 12, "AGES HARBOR. No boats. Plenty of planks."); d.pad(20, 6, "AGES HARBOR: planks, ponds and paving."); d.who("ISLE DANIEL", 10, 18, "Biggest pier on this side of the archive. There's three."); d.who("PIRATE", 33, 18); d.who("ISLE WOMAN", 17, 4, "Someone tiled this square with one of everything."); d.who("PIGEON", 23, 9, "Coo."); d.who("LAND SHARK", 34, 6); d.who("AXOLOTL", 12, 12, "..."); d.who("BUTTERFLY", 8, 3); d.who("HONEYCOMB", 37, 3); d.who("GREEN SLIME", 3, 11); d.done();
}
static void monoCoast() {
    const int A = SH_AGEGB; Scene d("LITTLE SHORE", 36, 20); d.fillWith(T16(SH_GB200, 3, 0)); int deepT = tileId(A, 192, 0); for (int y = 0; y < 208; y += 8) for (int x = 0; x < SHEETS[A].cols * 8; x += 8) { u32 c = g_sheet[A].at(x, y); if (c != CLEAR && lum(c) > 550 && lum(c) < 1250 && part(A, x, y, c) == 1) deepT = tileId(A, x, y); }
    auto sea = [&](int x, int y, int w, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) d.cell(i, j, (i / 2 * 7 + j / 2 * 5) % 3 ? deepT : tileId(A, 192 + (i & 3) * 8, j % 8 * 8), C_WATER); };
    auto lake = [&](int px, int py, int x, int y, int w, int h) { sea(x * 2 + 1, y * 2 + 1, w * 2 - 2, h * 2 - 2); for (int j = 0; j < h * 2; j++) for (int i = 0; i < w * 2; i++) { int m = w * 2, n = h * 2, sx = i < 2 ? i : i >= m - 2 ? 6 - (m - i) : 2 + i % 2, sy = j < 2 ? j : j >= n - 2 ? 6 - (n - j) : 2 + j % 2; d.shore(A, px + sx * 8, py + sy * 8, 8, 8, x * 2 + i, y * 2 + j); } };
    // a lake with islands, one in cliffs, the grass garden, floors along a lane
    lake(0, 32, 2, 2, 12, 8); d.px(A, 48, 32, 32, 32, 4, 4, C_OPEN); d.px(A, 128, 32, 32, 32, 8, 5, C_OPEN); lake(208, 208, 22, 2, 12, 8); d.px(A, 48, 32, 32, 32, 27, 5, C_OPEN);
    d.px(A, 0, 456, 64, 64, 16, 1, C_OPEN); for (int y = 0; y < 5; y++) d.px(A, 0, 216, 48, 16, 15 + (y & 1) * 3, 5 + y, C_OPEN); for (int x = 2; x < 34; x++) { d.put(x, 11, tileId(A, 240 + x % 7 * 16, 352), C_OPEN); d.put(x, 12, tileId(A, 240 + x % 9 * 16, 416), C_OPEN); d.put(x, 13, tileId(A, 240 + x % 9 * 16, 448), C_OPEN); }
    for (int x : { 2, 13, 24 }) { d.px(A, 128, 352, 80, 48, x, 15, C_OPEN); if (x < 24) d.px(A, 64, 336, 64, 64, x + 6, 15, C_OPEN); } d.px(A, 0, 408, 48, 48, 31, 15, C_OPEN); for (int x = 0; x < 36; x++) for (int y : { 0, 19 }) d.px(A, 224, 208, 16, 16, x, y); for (int y = 1; y < 19; y++) for (int x : { 0, 35 }) d.px(A, 224, 208, 16, 16, x, y); d.px(A, 48, 336, 16, 16, 20, 9); d.px(A, 48, 336, 16, 16, 15, 9);
    d.col(0, 0, 36, 1, C_SOLID); d.col(0, 19, 36, 1, C_SOLID); d.greenPost(17, 9, "LITTLE SHORE. The same sea, only less of it."); d.pad(18, 7, "LITTLE SHORE: the harbor on a very small screen."); d.who("GREEN LASS", 10, 12, "The other harbor has three piers. Show-offs."); d.who("GREEN KID", 26, 13, "That floor has a hopscotch on it. Somewhere."); d.who("GREEN BLOB", 5, 17); d.who("GREEN BLOB", 29, 17); d.who("FISH", 16, 5); d.who("GREEN GEM", 9, 6); d.who("GREEN GEM", 28, 6); d.done();
}
// ---- 200 GB Zelda-Style: pyramids, a keep and the plain things in rows ----
static void pyramidField() {
    const int G = SH_GB200; Scene d("PYRAMID FIELD", 40, 20); d.fillWith(T16(G, 2, 0)); for (int y = 1; y < 19; y++) for (int x = 1; x < 39; x++) { int q = rndN(14); if (q == 0) d.put(x, y, T16(G, 5 + rndN(2), 2), C_OPEN); else if (q == 1) d.obj(G, 4 + rndN(3), 3, 1, 1, x, y, C_OPEN); }
    for (int x = 0; x < 40; x++) { d.put(x, 0, T16(G, 5, 0), C_SOLID); d.put(x, 19, T16(G, 5, 1), C_SOLID); } for (int y = 0; y < 20; y++) for (int x : { 0, 39 }) d.put(x, y, T16(G, 5, 0), C_SOLID);
    for (int x : { 3, 8, 13 }) for (int y : { 3, 7 }) { d.bare(x, y, 2, 2); stamp(d, G, 72 + ((x + y) & 1) * 48, 184, 32, 32, x * 2, y * 2); } for (int x = 1; x < 18; x += 4) d.obj(G, 0, 2, 4, 1, x, 6, C_OPEN); d.bare(1, 6, 20, 1);
    // the keep: bricks seen from above, its yard, a gate of logs, stairs that lead nowhere
    { d.bare(20, 1, 18, 11); for (int y = 2; y < 11; y++) for (int x = 21; x < 37; x++) d.put(x, y, T16(G, 9, 9 + (x + y) % 2), C_OPEN); d.ring(21, 2, 16, 9, 10, 15, G, false, C_SOLID); for (int x : { 28, 29 }) d.put(x, 10, T16(G, 8, 9), C_OPEN); d.obj(G, 14, 0, 3, 3, 24, 5, C_OPEN); d.obj(G, 9, 14, 1, 4, 22, 3); d.obj(G, 9, 14, 1, 4, 35, 3); d.obj(G, 11, 0, 3, 2, 31, 4); d.obj(G, 17, 6, 1, 1, 33, 7); d.obj(G, 18, 6, 1, 1, 34, 7); for (int i = 0; i < 5; i++) d.obj(G, 5 + i, 6, 1, 1, 24 + i, 9, C_OPEN); d.obj(G, 4, 7, 4, 4, 31, 6, C_PIT); d.col(31, 6, 4, 4, C_PIT); }
    // rows: spikes, pots with plants, flowers, windows and doors in a wall, shop signs
    for (int i = 0; i < 5; i++) { d.bare(3 + i * 2, 12, 1, 1); d.obj(G, 12 + i % 3, 6 + i / 3, 1, 1, 3 + i * 2, 12); d.obj(G, 12 + i % 3, 8 + i / 3 * 1, 1, 1, 3 + i * 2, 14); } for (int x = 0; x < 16; x++) { d.bare(21 + x, 14, 1, 2); d.put(21 + x, 14, T16(G, 7 + (x & 1), 0), C_SOLID); d.put(21 + x, 15, T16(G, 7 + (x & 1), 1), C_SOLID); } for (int i = 0; i < 7; i++) { d.obj(G, 10 + i, 4, 1, 1, 22 + i * 2, 14); d.obj(G, 10 + i, 5, 1, 1, 22 + i * 2, 15); } for (int i = 0; i < 3; i++) d.obj(G, 17, i * 2, 3, 2, 22 + i * 5, 12, C_SOLID); d.obj(G, 0, 7, 4, 3, 14, 14, C_OPEN);
    d.obj(G, 0, 10, 4, 1, 3, 17); d.obj(G, 0, 11, 4, 3, 8, 16); for (int i = 0; i < 4; i++) d.obj(G, 13 + i % 4, 12, 1, 1, 14 + i, 12); for (int i = 0; i < 7; i++) d.obj(G, 13 + i, 13, 1, 1, 22 + i * 2, 17);
    d.greenPost(17, 9, "PYRAMID FIELD. Smaller than you'd think. Pointier, too."); d.pad(19, 9, "PYRAMID FIELD: tombs, a keep, and one of each plant."); d.who("GREEN GUARD", 30, 12, "The keep is open. The hole in it is also open."); d.who("GREEN BONES", 5, 6); d.who("GREEN BONES", 12, 10); d.who("GREEN KNIGHT", 26, 4); d.who("GREEN GEM", 36, 17); d.who("GREEN GEM", 33, 3); d.who("GREEN WITCH", 16, 12, "I potted these myself. The spikes too."); d.done();
}
// ---- the Zink dungeons ----
static void keeps() {
    const int F = SH_FIELD, C = SH_ICE;
    { Scene d("SKULL KEEP", 28, 16); d.fillWith(T16(F, 30, 11)); d.obj(F, 32, 7, 7, 9, 10, 1); d.obj(F, 39, 12, 3, 4, 12, 6); d.col(13, 8, 1, 2, C_OPEN); d.warp(13, 8, "GRAY DUNGEON", inX(20, DIR_S, 10), inY(12, DIR_S, 0), DIR_N); for (int x : { 3, 20 }) { d.obj(F, 39, 7, 3, 2, x, 1); d.obj(F, 39, 9, 3, 2, x, 3); d.obj(F, 42, 7, 2, 2, x, 6); d.obj(F, 42, 9, 1, 2, x + 2, 6); d.obj(F, 43, 9, 1, 1, x, 9); } for (int x : { 7, 18 }) d.obj(F, 30, 8, 2, 3, x, 6); for (int y = 12; y < 14; y++) for (int x = 2; x < 26; x++) if ((x + y) & 1) d.put(x, y, T16(F, 43, 9), C_OPEN);
      d.post(11, 11, "SKULL KEEP. The mouth is the door. Try not to think about it."); d.pad(15, 11, "SKULL KEEP: a temple with a face, and what it ate."); d.who("ISLE GUARD P", 9, 11, "It hasn't closed yet. Yet."); d.who("BATSEYE", 22, 11); d.who("BATSEYE", 4, 11); d.done(); }
    { Den d("GRAY DUNGEON", 20, 12, F, 44, 0, T16(F, 42, 19)); d.ring(6, 3, 8, 6, 41, 18, F, true, C_OPEN); d.obj(F, 44, 18, 2, 3, 9, 4, C_OPEN); for (int i = 0; i < 4; i++) { d.obj(F, 46 + i, 20, 1, 2, 2 + i * 5, 2); d.obj(F, 46 + i, 22, 1, 2, 4 + i * 4 - (i > 1), 0); } for (int i = 0; i < 3; i++) { d.obj(F, 42, 11 + i, 1, 1, 3 + i, 8); d.obj(F, 43, 11 + i, 1, 1, 14 + i, 8); d.obj(F, 39, 22 + i, 2, 1, 6 + i * 3, 6); }
      d.doorTo(DIR_S, 10, "SKULL KEEP", 13 * 16 + 8, 10 * 16 + 14); d.doorTo(DIR_E, 5, "PURPLE DUNGEON", inX(20, DIR_W, 0), inY(12, DIR_W, 5)); d.who("SKELETON", 5, 5); d.who("SKELLY KNIGHT", 14, 4); d.who("RED POTION", 2, 9); d.done(); }
    { Den d("PURPLE DUNGEON", 20, 12, F, 44, 10, T16(F, 42, 24)); d.ring(4, 2, 12, 8, 41, 21, F, true, C_OPEN); d.ring(7, 4, 6, 4, 41, 24, F, true, C_OPEN); d.obj(F, 39, 18, 2, 2, 9, 0); d.obj(F, 39, 20, 2, 2, 9, 2); for (int i = 0; i < 4; i++) d.obj(F, 46 + i, 24, 1, 2, i < 2 ? 4 + i * 3 : 6 + i * 3, 0); for (int i = 0; i < 4; i++) d.obj(F, 42 + i, 16 + (i > 1), 1, 1, 3 + i * 4, 9); for (int i = 0; i < 2; i++) d.obj(F, 30, 3 + i * 3, 1, 1, 2 + i * 15, 2);
      d.doorTo(DIR_W, 5, "GRAY DUNGEON", inX(20, DIR_E, 0), inY(12, DIR_E, 5)); d.who("PHANTOM", 8, 8); d.who("SHIELDER", 13, 6); d.who("SKULLBLADE", 15, 4); d.who("RED POTION", 17, 9); d.who("HONEYCOMB", 2, 3); d.done(); }
    { Scene d("ICE HALLS", 28, 18); d.fillWith(T16(C, 2, 2)); d.obj(C, 16, 0, 7, 5, 10, 1); d.col(13, 5, 1, 1, C_OPEN); d.warp(13, 5, "GLITTER CAVE", inX(20, DIR_S, 10), inY(12, DIR_S, 0), DIR_N); d.obj(C, 0, 0, 5, 6, 1, 1); d.bare(1, 1, 1, 1); d.col(1, 1, 1, 1, C_OPEN); d.obj(C, 5, 6, 5, 4, 1, 8); d.obj(C, 10, 6, 4, 4, 23, 1); d.obj(C, 8, 10, 2, 3, 20, 1); d.obj(C, 8, 10, 2, 3, 7, 2); d.obj(C, 8, 10, 2, 3, 25, 6); d.obj(C, 16, 9, 3, 4, 22, 11); d.obj(C, 10, 10, 3, 3, 18, 12); d.frame(C, 160, 0, 6, 2, 9, 8, 8, 5, 0, C_ICE); for (int i = 0; i < 4; i++) d.obj(C, 14 + i % 2, 9 + i / 2, 1, 1, 7 + i * 4, 15, i ? C_OPEN : C_SOLID); for (int i = 0; i < 8; i++) d.obj(C, i, 12, 1, 1, 2 + i * 3, 16, i == 3 ? C_PIT : i == 1 || i == 2 ? C_OPEN : C_SOLID); for (int i = 0; i < 2; i++) for (int k = 0; k < 2; k++) d.obj(C, 16 + i * 2 + k, 5 + i, 1, 1, 18 + i * 2 + k, 8, k ? C_OPEN : C_SOLID);
      d.obj(C, 16, 7, 3, 2, 8, 13); d.obj(C, 19, 8, 7, 5, 0, 13); d.post(11, 7, "ICE HALLS. Closed for the summer. It's never summer."); d.pad(15, 7, "ICE HALLS: a palace, three halls and a lot of snow."); d.who("ISLE GUARD W", 9, 7, "Slide on the pond if you like. I'll be filling in the form."); d.who("UKE RABBIT", 19, 10, "(Cold paws, warm chords.)"); d.done(); }
    { Den d("GLITTER CAVE", 20, 12, C, 23, 0, T16(C, 25, 2)); d.obj(C, 20, 5, 3, 3, 4, 4, C_OPEN); d.obj(C, 23, 6, 2, 2, 13, 4, C_OPEN); for (int i = 0; i < 4; i++) d.obj(C, 25 + i, 6, 1, 2, 3 + i * 4 + (i > 1), 8); for (int i = 0; i < 4; i++) { d.obj(C, 33 + i, 4, 1, 2, 2 + i * 5, 2); d.obj(C, 33 + i, 6, 1, 2, 4 + i * 4 - (i > 1), 0); } d.doorTo(DIR_S, 10, "ICE HALLS", 13 * 16 + 8, 7 * 16 + 14); d.doorTo(DIR_N, 10, "FROST HALL", inX(20, DIR_S, 10), inY(12, DIR_S, 0)); d.who("BATSEYE", 5, 5); d.who("BATSEYE", 15, 5); d.who("GOLEM", 12, 5); d.done(); }
    { Den d("FROST HALL", 20, 12, C, 21, 18, T16(C, 23, 21)); d.area(6, 3, 8, 6, T16(C, 24, 20), C_ICE); d.area(9, 5, 2, 2, T16(C, 24, 21), C_OPEN); for (int i = 0; i < 4; i++) d.obj(C, 27, 14 + i * 2, 3, 2, i < 2 ? 3 + i * 3 : 5 + i * 3, 0); for (int i = 0; i < 2; i++) d.obj(C, 31 + i, 4 + i, 1, 1, 3 + i * 13, 8); d.doorTo(DIR_S, 10, "GLITTER CAVE", inX(20, DIR_N, 10), inY(12, DIR_N, 0)); d.doorTo(DIR_E, 5, "LEAF HALL", inX(20, DIR_W, 0), inY(12, DIR_W, 5)); d.who("PURPLE SPIDER", 4, 4); d.who("SKELLY DANCER", 15, 8); d.who("RED POTION", 9, 5); d.done(); }
    { Den d("LEAF HALL", 20, 12, C, 30, 11, T16(C, 32, 13)); d.obj(C, 36, 10, 4, 4, 8, 4, C_OPEN); for (int i = 0; i < 4; i++) { d.obj(C, 30 + i, 21, 1, 2, 3 + i * 4 + (i > 1), 2); d.obj(C, 36 + i, 17, 1, 2, 5 + i * 3 + (i > 1), 0); } d.obj(C, 38, 14, 2, 2, 3, 7, C_OPEN); d.obj(C, 36, 14, 2, 3, 15, 6, C_OPEN); for (int i = 0; i < 2; i++) d.obj(C, 32 + i, 17, 1, 2, 13 + i, 8); d.doorTo(DIR_W, 5, "FROST HALL", inX(20, DIR_E, 0), inY(12, DIR_E, 5)); d.who("RED SPIDER", 13, 6); d.who("GREEN SLIME", 6, 8); d.who("GREEN SLIME", 8, 3); d.who("HONEYCOMB", 17, 9); d.who("ISLE MONK", 10, 5, "Three halls behind you, one stone circle under you. Sit down. There are no chairs."); d.done(); }
}
// ---- the galleries: every tile there is, kind by kind ----
static void galleries() {
    static const Look LK[7] = { HOUSE, MOSS, LEAVES, AUTUMN, BRICK, CAVE, OLD }; static const int FL[KD_N][2] = { { 14, 3 }, { 13, 3 }, { 12, 3 }, { 11, 19 }, { 13, 3 }, { 12, 3 }, { 9, 3 }, { 13, 3 }, { 15, 3 }, { 13, 3 }, { 9, 3 }, { 13, 3 }, { 12, 3 } }; static const char* WHO[7] = { "ISLE SMARTY", "ISLE LASS", "ISLE MONK", "ISLE GRANDMA", "ISLE WARDEN", "ISLE BOY", "ISLE TEEN" };
    static const char* SAY[KD_N] = { "Ground. You've been walking all over it.", "Water. Most of it is wet. All of it is deep.", "Plants. Please don't cut the exhibits. They grow on us.", "Cliffs. We had to raise the ceiling.", "Holes. Mind them. We lose a guide a week.", "Houses. Nobody lives in these. They're samples.", "Fences. They kept the visitors in, too.", "Walls. The gallery has some of its own, but those are holding it up.", "Floors. On the floor.", "Furniture. No sitting.", "Things. We ran out of better names.", "Items. Don't touch. That goes for the sword as well.", "Other. If you know what these are, tell me." };
    for (int k = 0; k < KD_N; k++) {
        // a room is 128 tiles high at most, so a long page takes two, parted where a pack begins
        KindPage g; layPage(P, g, k, 72, 2, false); int cut = 0; if (g.rows > 230) for (auto& n : g.names) if (abs(n.first - g.rows / 2) < abs(cut - g.rows / 2)) cut = n.first;
        for (int part = 0; part < (cut ? 2 : 1); part++) { int y0 = part ? cut : 0, y1 = cut && !part ? cut : g.rows;
        int W = (g.cols + 1) / 2 + 4, H = (y1 - y0 + 1) / 2 + 7; Scene d((std::string("GALLERY OF ") + (part ? "MORE " : "") + KIND_TAB[k]).c_str(), W, H); if (H > 128 || W > 128) { printf("packs: %s is too big, %dx%d\n", d.r.name.c_str(), W, H); continue; }
        const Look& L = LK[k % 7]; d.ring(0, 0, W, H, L.fx, L.fy, SH_INDOOR, false, C_SOLID); d.area(1, 1, W - 2, H - 2, indoor(FL[k][0], FL[k][1]), C_OPEN);
        for (int y = y0; y < y1; y++) for (int x = 0; x < g.cols; x++) if (int t = g.t[(size_t)y * g.cols + x]) d.cell(x + 4, y - y0 + 10, t, P.tiles[t].col, 1);
        for (auto& n : g.names) if (n.first >= y0 && n.first < y1) d.post(2, (n.first - y0) / 2 + 5, (std::string(KIND_TAB[k]) + " from " + SHEETS[n.second].name + ".").c_str());
        d.pad(W / 2, 2, (d.r.name + ". " + KIND_TIP[k] + ".").c_str(), true); d.who(part ? "ISLE GUARD B" : WHO[k % 7], W / 2 - 3, 2, part ? "These wouldn't fit next door." : SAY[k]); d.done(); }
    }
}
static void archive() {
    const int W = 32, H = 13; Scene d("THE ARCHIVE", W, H); d.ring(0, 0, W, H, BRICK.fx, BRICK.fy, SH_INDOOR, false, C_SOLID); d.area(1, 1, W - 2, H - 2, indoor(14, 3), C_OPEN); int n[2] = {};
    for (auto& p : g_pads) { int x = hubX(n[p.gallery]++), y = p.gallery ? 3 : 7; if (x > W - 3) { printf("packs: no room for a pad to %s\n", p.room.c_str()); continue; } d.padTo(x, y, p.room.c_str(), p.tx, p.ty); d.post(x - 1, y, p.say.c_str()); }
    d.padTo(14, 10, "DEV FIELD", 26 * 16 + 8, 318); d.post(5, 10, "THE ARCHIVE. Top row: every tile, kind by kind. Bottom row: a scene for every pack."); d.who("ISLE OLD LADY", 9, 10, "Thirty-seven thousand tiles, dear. Start at the left."); d.who("BALLOON PIGEON", 20, 10, "Coo."); for (int x : { 1, 30 }) d.block(x, 11, 1, 1, indoor(16, 7), C_SOLID); d.done();
}
static void fourRooms() {
    if (!fourSheets()) return; paintSheets();
    bitTown(); manors(); crystalCavern(); giantWoods(); crypts(); shadeHall(); harbor(); monoCoast(); pyramidField(); keeps(); galleries(); archive();
}
