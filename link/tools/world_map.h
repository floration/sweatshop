#pragma once
// THE WORLD: the map the game is really about, one screen a room, going east from a beach. It is all Zink art, with the
// palm trees of 8-bit adventure on the sand. Like the other baked rooms these are only added to a world that
// doesn't have them yet, so what the editor does to them stays.
static const int WORLD = 10;   // its map number; WORLD_MAP in src\game.h
static const u32 SEA_LIGHT = 0x3CBCFC, FOAM = 0xFCFCFC, SAND_WET = 0xD8A860;
typedef std::function<bool(int, int)> Mask;   // over cells of a room, asked about places outside it too

struct Land : Pack {
    u32 sand = 0; std::map<std::pair<int, int>, u16> pal;
    Land(const char* n, int at) { start(n, WORLD, at * 32, 0, 16, 8); sand = g_sheet[0].at(244, 116); }
    int F(int px, int py) const { return tileId(SH_FIELD, px, py); }
    // one cell of a 6x6 cell piece whose rim is its outermost cells, for a place inside m; what m leaves only at a corner
    // comes from the four cells round a small island at ix,iy
    int edge(const Mask& m, int x, int y, int px, int py, int ix, int iy) {
        bool n = m(x, y - 1), s = m(x, y + 1), e = m(x + 1, y), w = m(x - 1, y);
        if (n && s && e && w) { if (!m(x + 1, y + 1)) return F(ix, iy); if (!m(x - 1, y + 1)) return F(ix + 24, iy); if (!m(x + 1, y - 1)) return F(ix, iy + 24); if (!m(x - 1, y - 1)) return F(ix + 24, iy + 24); }
        return F(px + (!w ? 0 : !e ? 40 : 16 + (x & 1) * 8), py + (!n ? 0 : !s ? 40 : 16 + (y & 1) * 8));
    }
    // the palette of tile t with white and light blue traded for two other colors
    u16 dyed(int t, int k, u32 white, u32 blue) {
        int p = P.tiles[t].pal; auto f = pal.find({ p, k }); if (f != pal.end()) return f->second; Pal q = P.pals[p]; q.name = k ? "SHORE WET" : "SHORE FOAM"; for (u32& c : q.c) if (dist(c, FOAM) < 900) c = white; else if (dist(c, SEA_LIGHT) < 900) c = blue;
        for (size_t i = 0; i < P.pals.size(); i++) if (P.pals[i].name == q.name && !memcmp(P.pals[i].c, q.c, sizeof q.c)) return pal[{ p, k }] = (u16)(i + 1);
        P.pals.push_back(q); return pal[{ p, k }] = (u16)P.pals.size();
    }
    // a piece of the field sheet on layer l. Cells with grass in them lose it, so they can stand on anything
    void piece(int px, int py, int w, int h, int cx, int cy, int c = C_SOLID, int l = 1) {
        for (int y = 0; y < h; y += 8) for (int x = 0; x < w; x += 8) {
            int i = cx + x / 8, j = cy + y / 8; if (!r.in(i, j)) continue; bool g = false; for (int k = 0; k < 64; k++) g |= groundRank(g_sheet[0].at(px + x + k % 8, py + y + k / 8)) == 0;
            cell(i, j, F(px + x, py + y), c, l); r.L[l][(size_t)j * r.w + i].fl = g && l ? F_KEY : 0; }
    }
    void keyed(int s, int px, int py, int w, int h, int cx, int cy, int c) { stamp(*this, s, px, py, w, h, cx, cy, c); for (int y = 0; y < h / 8; y++) for (int x = 0; x < w / 8; x++) if (r.in(cx + x, cy + y)) r.L[1][(size_t)(cy + y) * r.w + cx + x].fl = F_KEY; }
    void boulder(int cx, int cy) { piece(304, 144, 16, 16, cx, cy); }
    // the desert these come from has slanted shadows on its sand. Here those turn into plain sand, and the trunk brown
    void plain(int cx, int cy, int w, int h, int x0, int x1) {
        const u32 SHADE = 0xAC7C64; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (!r.in(cx + x, cy + y)) continue; Cell& c = r.L[1][(size_t)(cy + y) * r.w + cx + x]; if (!c.t) continue; bool trunk = x >= x0 && x < x1; int p = P.tiles[c.t].pal; Pal q = P.pals[p]; q.name = trunk ? "PALM TRUNK" : "PALM SAND"; int b = -1;
            for (int i = 0; i < 4; i++) { u32 k = q.c[i]; if ((k >> 16) > 140 && (k >> 8 & 255) > 90 && (k >> 8 & 255) < 190 && (k & 255) > 60 && dist(k, SHADE) < 9000) b = i; } if (b < 0) continue; q.c[b] = trunk ? 0xAC7C00 : sand;
            size_t i = 0; while (i < P.pals.size() && (P.pals[i].name != q.name || memcmp(P.pals[i].c, q.c, sizeof q.c))) i++; if (i == P.pals.size()) P.pals.push_back(q); c.pal = (u16)(i + 1); }
    }
    void palm(int cx, int cy) { keyed(SH_ISLE, 48, 96, 32, 32, cx, cy, C_SOLID); plain(cx, cy, 4, 4, 1, 3); }
    void bush(int cx, int cy) { piece(272, 0, 16, 16, cx, cy, C_BUSH); }
    void tall(int cx, int cy, int w, int h) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) piece(304, 0, 16, 16, cx + x * 2, cy + y * 2, C_GRASS); }
    void tree(int cx, int cy) { piece(128, 160, 32, 48, cx, cy); }
    // the foot of a cliff that goes on past the top of the screen, and the rim of one past the bottom
    void cliffTop(int x0, int x1) { for (int x = x0; x < x1; x++) for (int y = 0; y < 4; y++) cell(x, y, F(16 + (x % 6) * 8, 160 + y * 8), C_SOLID, 1); }
    void cliffLow(int x0, int x1) { for (int x = x0; x < x1; x++) for (int y = 0; y < 2; y++) cell(x, 14 + y, F(32 + (x & 1) * 8, 104 + y * 8), C_SOLID, 1); }
    // where they step out into the room, w cells wide
    void bulgeTop(int x, int w) { for (int i = 0; i < w; i += 2) piece(i == 0 ? 0 : i == w - 2 ? 64 : 16 + (i / 2 - 1) % 3 * 16, 144, 16, 48, x + i, 0); }
    void bulgeLow(int x, int w) { for (int i = 0; i < w; i += 2) piece(i == 0 ? 0 : i == w - 2 ? 64 : 32, 104, 16, 32, x + i, 12); }
    // woods past the top and the bottom of the screen. The trees start whole at x0 and end whole after every 8 cells
    void woods(int x0, int x1, int y, int h, int py) { for (int x = x0; x < x1; x++) { int k = (x - x0) % 8; for (int j = 0; j < h; j++) piece(160 + k * 8, py + j * 8 % 64, 8, 8, x, y + j); } }
    void ground(const Mask& isSand) { for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) cell(x, y, isSand(x, y) ? edge(isSand, x, y, 224, 96, 280, 104) : F(112, 104), C_OPEN); }
};
// the four cells round the sand's little green dot lie next to each other, not round a 16 px island like the water's
static int dotCell(const Land& d, const Mask& m, int x, int y) { return !m(x + 1, y + 1) ? d.F(280, 104) : !m(x - 1, y + 1) ? d.F(288, 104) : !m(x + 1, y - 1) ? d.F(280, 112) : !m(x - 1, y - 1) ? d.F(288, 112) : 0; }
static void lay(Land& d, const Mask& m) {
    d.ground(m); for (int y = 0; y < d.r.h; y++) for (int x = 0; x < d.r.w; x++) if (m(x, y) && m(x, y - 1) && m(x, y + 1) && m(x - 1, y) && m(x + 1, y)) { int t = dotCell(d, m, x, y); d.cell(x, y, t ? t : d.F(240 + (x & 1) * 8, 112 + (y & 1) * 8), C_OPEN); }
}

static void worldMap() {
    // ---- 1: the beach. Sea, foam, wet sand, sand ----
    {
        Land d("BEACH", 0); lay(d, [](int, int) { return true; });
        static const int SEA[16] = { 11, 11, 11, 11, 10, 10, 9, 9, 8, 8, 8, 9, 9, 10, 10, 10 }, DEEP[8] = { 2, 2, 2, 1, 1, 1, 2, 2 };   // how far the water comes in, in cells; and the dark water, in tiles
        auto row = [](int y, int n) { return y < 0 ? 0 : y >= n ? n - 1 : y; }; Mask sea = [&](int x, int y) { return x < SEA[row(y, 16)]; };
        auto near_ = [&](int n) { return Mask([&, n](int x, int y) { for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) if (sea(x + i, y + j)) return true; return false; }); }; Mask foam = near_(1), wet = near_(2);
        auto deep = [&](int tx, int ty) { return tx < DEEP[row(ty, 8)]; };
        for (int y = 0; y < 16; y++) for (int x = 0; x < 14; x++) {
            size_t k = (size_t)y * d.r.w + x; int t = 0;
            if (sea(x, y)) {
                t = d.edge(sea, x, y, 144, 240, 104, 248); int tx = x >> 1, ty = y >> 1, in = (y & 1) * 8;
                if (deep(tx, ty)) t = tx == 0 && (ty == 2 || ty == 6) ? d.F(272 + (x & 1) * 8, (ty == 2 ? 192 : 208) + in) : d.F(256 + (x & 1) * 8, 256 + in);   // a wavelet here and there
                else if (tx < 4) { bool w = deep(tx - 1, ty), n = deep(tx, ty - 1), s = deep(tx, ty + 1); int px = -1, py = 256; if (w) { px = 0; py = n ? 240 : s ? 272 : 256; } else if (n || s) { px = 16; py = n ? 240 : 272; } else if (deep(tx - 1, ty - 1)) { px = 80; py = 272; } else if (deep(tx - 1, ty + 1)) { px = 80; py = 240; } if (px >= 0) t = d.F(px + (x & 1) * 8, py + in); }
                d.cell(x, y, t, C_WATER);
            } else if (foam(x, y)) { t = d.edge(foam, x, y, 144, 240, 104, 248); d.cell(x, y, t, C_OPEN); d.r.L[0][k].pal = d.dyed(t, 0, SAND_WET, FOAM); }
            else if (wet(x, y)) { t = d.edge(wet, x, y, 144, 240, 104, 248); d.cell(x, y, t, C_OPEN); d.r.L[0][k].pal = d.dyed(t, 1, d.sand, SAND_WET); }
        }
        d.cliffTop(0, 32); d.cliffLow(0, 32); d.bulgeTop(20, 8); d.bulgeLow(12, 10);
        d.boulder(4, 4); d.boulder(12, 4); d.boulder(3, 12); d.boulder(28, 4); d.boulder(24, 12); d.boulder(28, 12); d.boulder(22, 12);
        d.palm(16, 4);
        Obj o; o.type = O_START; o.x = 144; o.y = 64; o.dir = DIR_S; d.r.objs.push_back(o); d.done();
    }
    // ---- 2: the sand goes on, the green begins ----
    {
        Land d("PALM SANDS", 1); static const int TOP[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 6, 6 }, LOW[16] = { 16, 16, 16, 16, 16, 16, 16, 14, 13, 13, 12, 12, 13, 12, 12, 12 };   // where the sand starts and ends, for every two cells
        lay(d, [&](int x, int y) { int k = std::max(0, std::min(15, x >> 1)); return y >= TOP[k] && y < LOW[k]; });
        for (auto& t : { std::pair<int, int>(6, 9), { 12, 6 }, { 15, 10 }, { 19, 7 }, { 23, 9 }, { 26, 7 } }) d.piece(t.first % 3 ? 96 : 80, 192, 16, 16, t.first, t.second, C_OPEN, 0);
        // the woods repeat every 8 cells and must be at the end of a repeat at x 32, as the next room starts a new one
        d.woods(24, 32, 0, 4, 128); d.cliffTop(0, 16); d.piece(48, 160, 32, 32, 16, 0); d.cliffLow(0, 10); d.piece(64, 104, 16, 16, 10, 14); d.woods(16, 32, 13, 3, 96);
        d.palm(20, 0); d.palm(5, 4); d.palm(12, 12); d.boulder(2, 12); d.boulder(10, 4); d.bush(24, 4); d.bush(26, 4); d.tall(28, 4, 2, 1); d.piece(160, 192, 48, 16, 19, 11);
        d.done();
    }
    // ---- 3: the jungle. North is the way out, a rock sits in the gap to the south ----
    {
        Land d("JUNGLE GATE", 2); lay(d, [](int x, int y) { return (y >= 6 && y < 12 && x < 20) || (x >= 16 && x < 20 && y < 13) || (x >= 17 && x < 19); });
        d.woods(0, 16, 0, 4, 128); d.woods(20, 32, 0, 4, 128); d.woods(28, 32, 4, 8, 96); d.woods(0, 16, 13, 3, 96);
        for (int y = 4; y < 14; y += 2) for (int x = 20; x < 28; x += 2) d.piece(112, 160 + (x / 2 * 2 + y / 2) % 3 * 16, 16, 16, x, y, C_OPEN, 0);   // blades of grass all over the clearing
        d.woods(20, 32, 13, 3, 96); d.boulder(17, 14); d.tree(22, 5); d.bush(2, 4); d.bush(4, 4); d.bush(10, 4); d.tall(6, 4, 2, 1);
        for (auto& t : { std::pair<int, int>(14, 4), { 0, 4 } }) d.piece(112, 176, 16, 16, t.first, t.second, C_OPEN, 0);
        Obj o; o.type = O_WARP; o.x = 128; o.y = 0; o.w = 32; o.h = 12; o.room = "BEACH"; o.tx = 152; o.ty = 78; o.dir = DIR_S; o.style = 3; d.r.objs.push_back(o); d.done();
    }
    printf("world: %d palettes in all\n", (int)P.pals.size());
}
