#pragma once
// The third lot of packs: 200+ GB Zelda-Style, Top-down Gameboy, a tree-and-cliff set (Tileset.png), Retro Adventure, ForestTiles,
// gameboys march 2k18 (all green) and Ages Past - Land & Sea (color, and its Game Boy version). Six more sheets, after GREEN.
// Their palettes come after everything baked before them, so palette numbers in saved worlds stay right.
static const std::string UPL = "uploads\\", Z200 = "assets\\200_GB_Zelda-Style_-_Tileset__Sprites_16x16\\200+ GB Zelda-Style - Tileset & Sprites (16x16)\\BGB Emulator\\gb-tileset-pack-bgb.png",
    MARCH = "assets\\gameboys_march_2k18\\green\\", LAND = "assets\\Ages_Past_-_Land__Sea\\Ages Past - Land & Sea\\", LANDGB = "assets\\Ages_Past_-_Land__Sea_GBS_Optimizations\\Ages Past - Land & Sea GBS Optimizations\\";
static const int COAST_MAP = 103, RETRO_Y = 160, FOREST_X = 192, ITEMS_X = 112, CLOTHES_X = 224, NEUTRAL_Y = 864, FLOORS_Y = 1200, SIMPLE_X = 240, GRASS_Y = 1360;

static bool cellClear(int s, int px, int py) { for (int i = 0; i < 64; i++) if (g_sheet[s].at(px + i % 8, py + i / 8) != CLEAR) return false; return true; }
static bool moreSheets() {
    Img z, cab, tree, retro, forest, rooms, items, clothes, tr, ne, ef, sf_, gr, gw, ge, gs, gg, rip;
    struct { const std::string p; Img* m; } L[] = { { Z200, &z }, { UPL + "Top-down_Gameboy_Asset_Pack.png", &cab }, { UPL + "Tileset.png", &tree }, { UPL + "RetroAdventure_PetricakeGames_PNG.png", &retro }, { UPL + "ForestTiles.png", &forest }, { MARCH + "indoor outdoor tileset.png", &rooms }, { MARCH + "items.png", &items }, { MARCH + "clothing.png", &clothes },
        { LAND + "Water Transitions.png", &tr }, { LAND + "Neutral Water.png", &ne }, { LAND + "Expanded Floors.png", &ef }, { LAND + "Simple Floors.png", &sf_ }, { LAND + "Grass.png", &gr }, { LANDGB + "Water.png", &gw }, { LANDGB + "Expanded Floors.png", &ge }, { LANDGB + "Simple Floors.png", &gs }, { LANDGB + "Grass.png", &gg }, { LANDGB + "Ripples - sprite version.png", &rip } };
    for (auto& e : L) if (!loadPNG(e.p, *e.m)) { printf("packs: %s is missing, so MOSSWOOD and the AGES COAST are left out\n", e.p.c_str()); return false; }
    for (int s = SH_GB200; s < SHEET_N; s++) g_sheet[s].make(SHEETS[s].cols * 8, SHEETS[s].rows * 8);
    auto wipe = [](Img& m, int x, int y, int w, int h) { for (int j = y; j < y + h && j < m.h; j++) for (int i = x; i < x + w && i < m.w; i++) m.set(i, j, CLEAR); };
    auto unmark = [](Img& m) { for (u32& p : m.px) if (p == 0xFF0000 || p == 0xFFED00 || p == 0x8F3FF2 || p == 0x04E9E9 || p == 0x65FF00) p = CLEAR; };
    // the artist's notes and colored markers go
    wipe(tr, 160, 208, 80, 32); wipe(tr, 208, 305, 120, 31); wipe(tr, 129, 480, 180, 15); wipe(ne, 160, 224, 80, 28); wipe(ef, 160, 256, 60, 14); wipe(gw, 192, 64, 170, 24); wipe(gw, 176, 105, 85, 26); for (auto m : { &tr, &ne, &gw, &rip }) unmark(*m);
    auto to = [](int s, const Img& m, int x, int y) { g_sheet[s].blit(m, 0, 0, m.w, m.h, x, y); };
    to(SH_GB200, z, 0, 0); to(SH_CABIN, cab, 0, 0); to(SH_WOODS, tree, 0, 0); to(SH_WOODS, forest, FOREST_X, 0); wipe(retro, 0, 96, 304, 16); to(SH_WOODS, retro, 0, RETRO_Y); to(SH_GOODS, rooms, 0, 0); to(SH_GOODS, items, ITEMS_X, 0); to(SH_GOODS, clothes, CLOTHES_X, 0);
    to(SH_AGES, tr, 0, 0); to(SH_AGES, ne, 0, NEUTRAL_Y); to(SH_AGES, ef, 0, FLOORS_Y); to(SH_AGES, sf_, SIMPLE_X, FLOORS_Y); to(SH_AGES, gr, SIMPLE_X, GRASS_Y);
    to(SH_AGEGB, gw, 0, 0); to(SH_AGEGB, ge, 0, 336); to(SH_AGEGB, gs, 240, 336); to(SH_AGEGB, gg, 0, 456); to(SH_AGEGB, rip, 160, 480);
    // every green in the same four
    std::set<u32> gc; addColors(g_sheet[SH_GREEN], gc); for (int s : { SH_GB200, SH_CABIN, SH_WOODS, SH_GOODS, SH_AGEGB }) recolor(g_sheet[s], gc);
    static const char* N[6] = { "GB 200", "CABIN", "WOODS", "GOODS", "AGES", "AGES GB" }; for (int i = 0; i < 6; i++) bakeSheet(SH_GB200 + i, N[i]);
    // collision: mostly light or middle green is ground, black is a hole; on AGES water is water and the rest ground
    for (int s = SH_GB200; s <= SH_AGEGB; s++) for (int y = 0; y < SHEETS[s].rows * 8; y += 8) for (int x = 0; x < SHEETS[s].cols * 8; x += 8) {
        int lo = 0, dk = 0, wa = 0, n = 0; for (int i = 0; i < 64; i++) { u32 c = g_sheet[s].at(x + i % 8, y + i / 8); if (c == CLEAR) continue; n++; int l = lum(c); lo += l > 1200; dk += l < 400; wa += c == 0x1E7AA1 || c == 0x155773; }
        P.tiles[tileId(s, x, y)].col = (u8)(!n ? C_OPEN : s == SH_AGES ? (wa > n / 2 ? C_WATER : dk > 44 ? C_PIT : C_OPEN) : dk > 52 ? C_PIT : lo > n * 3 / 4 && dk < 12 ? C_OPEN : C_SOLID); }
    rect(SH_AGES, 176, 592, 208, 64, C_SOLID); rect(SH_GOODS, ITEMS_X, 0, 224, 112, C_SOLID); r16(SH_GB200, 0, 0, 5, 7, C_OPEN); r16(SH_GB200, 5, 2, 2, 2, C_OPEN); r16(SH_GB200, 7, 2, 3, 2, C_OPEN); r16(SH_GB200, 5, 6, 5, 1, C_OPEN); r16(SH_GB200, 8, 7, 2, 4, C_OPEN); rect(SH_CABIN, 184, 64, 32, 32, C_OPEN);
    P.anims.push_back({ tileId(SH_AGES, 240, NEUTRAL_Y), 2, 12, 4, 2, 16 }); return true;
}

// ---- the same people, monsters and things in four greens, by how bright each color is ----
static void greenActor(const char* name, const char* from) {
    int i = P.actor(from); if (i < 0) { printf("packs: no actor %s\n", from); return; } Actor a = P.actors[i]; a.name = name;
    for (auto& n : a.spr) { int k = P.sprite(n); if (k < 0) continue; Sprite s = P.sprites[k]; s.name = "Green" + n.substr(4); n = s.name; if (P.sprite(n) >= 0) continue; for (auto& c : s.cells) { const Pal& was = P.pals[c.pal]; for (u8& v : c.px) if (v) { int l = lum(was.c[v - 1]); v = l > 2000 ? 1 : l > 1250 ? 2 : l > 550 ? 3 : 4; } c.pal = g_greenPal; } P.sprites.push_back(s); }
    P.actors.push_back(a);
}
static void goodsActors() {
    static const struct { const char* n; int x, y, heal; } G[] = { { "GREEN GEM", 3, 0, 1 }, { "FISH", 1, 5, 4 }, { "EGG", 3, 5, 4 }, { "BREAD", 4, 5, 6 }, { "CHEESE", 6, 5, 6 }, { "CHERRIES", 2, 6, 4 }, { "MUSHROOM", 3, 6, 3 } };
    std::vector<Img> m; for (auto& g : G) { Img i; i.make(16, 16); i.blit(g_sheet[SH_GOODS], ITEMS_X + g.x * 16, g.y * 16, 16, 16, 0, 0); m.push_back(i); } std::vector<const Img*> ims; for (auto& i : m) ims.push_back(&i); auto pals = makePals(ims, "sprGOODS");
    for (size_t k = 0; k < m.size(); k++) { Sprite q; q.name = std::string("Goods") + camel(G[k].n); q.fw = q.fh = 2; q.ox = 8; q.oy = 16; q.frames = 1; q.cells.resize(4); for (int c = 0; c < 4; c++) convert(m[k], (c & 1) * 8, (c >> 1) * 8, pals, q.cells[c].px, q.cells[c].pal); P.sprites.push_back(q);
        Actor a; a.name = G[k].n; a.kind = K_ITEM; a.ai = AI_STILL; a.speed = 0; a.hp = 1; a.dmg = G[k].heal; a.bw = a.bh = 10; for (auto& s : a.spr) s = q.name; P.actors.push_back(a); }
}

// ---- building with them ----
// a piece of a sheet by its pixels, at cell cx,cy, leaving out what's empty
static void stamp(Pack& d, int s, int px, int py, int w, int h, int cx, int cy, int c = C_SOLID, int l = 1) { for (int y = 0; y < h; y += 8) for (int x = 0; x < w; x += 8) if (!cellClear(s, px + x, py + y)) d.cell(cx + x / 8, cy + y / 8, tileId(s, px + x, py + y), c, l); }
static void gb(Pack& d, int tx, int ty, int w, int h, int x, int y, int c = C_SOLID) { stamp(d, SH_GB200, tx * 16, ty * 16, w * 16, h * 16, x * 2, y * 2, c); }   // in 16 px tiles
static void good(Pack& d, int tx, int ty, int x, int y) { stamp(d, SH_GOODS, tx * 16, ty * 16, 16, 16, x * 2, y * 2); }
// an n x n cell frame with e cells of edge, stretched to w x h cells. shore: what it leaves open is water
static void nine(Pack& d, int s, int px, int py, int n, int e, int x, int y, int w, int h, int l, int c, bool shore = false) {
    auto from = [&](int i, int m) { return i < e ? i : i >= m - e ? n - (m - i) : e + (i - e) % (n - 2 * e); };
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int sx = px + from(i, w) * 8, sy = py + from(j, h) * 8; bool none = cellClear(s, sx, sy); if (shore) { int o = 0; for (int k = 0; k < 64; k++) { u32 q = g_sheet[s].at(sx + k % 8, sy + k / 8); o += q != CLEAR && q != 0x155773 && q != 0x1E7AA1; } d.cell(x + i, y + j, none ? 0 : tileId(s, sx, sy), o > 26 ? C_OPEN : C_WATER, l); } else if (!none) d.cell(x + i, y + j, tileId(s, sx, sy), c, l); }
}
static int ages(int px, int py) { return tileId(SH_AGES, px, py); }
static void deep(Pack& d, int x, int y, int w, int h) {   // water, a third of it rippling
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) { int tx = i >> 1, ty = j >> 1, r = (tx * 7 + ty * 13 + tx * ty) % 17; d.cell(i, j, r < 6 ? ages(240 + (i & 1) * 8, NEUTRAL_Y + r * 16 + (j & 1) * 8) : ages(80, NEUTRAL_Y + 288), C_WATER); } }
static void fieldObj(Pack& d, int px, int py, int w, int h, int x, int y) { for (int j = 0; j < h * 2; j++) for (int i = 0; i < w * 2; i++) { d.cell(x * 2 + i, y * 2 + j, tileId(SH_FIELD, px + i * 8, py + j * 8), C_SOLID, 1); size_t k = (size_t)(y * 2 + j) * d.r.w + x * 2 + i; if (d.r.in(x * 2 + i, y * 2 + j)) d.r.L[1][k].fl = F_KEY; } }

static void coast() {
    const int W = 40, H = 24; Pack d; d.start("AGES COAST", COAST_MAP, 0, 0, W, H); const int gx = SIMPLE_X, gy = GRASS_Y; int sand = ages(gx + 64, gy + 128), grass = ages(gx + 64, gy);
    for (int y = 0; y < H * 2; y++) for (int x = 0; x < W * 2; x++) d.cell(x, y, sand, C_OPEN);
    u32 rnd = 11; auto R = [&](int n) { rnd = rnd * 1103515245 + 12345; return (int)(rnd >> 16 & 32767) % n; };
    for (int i = 0; i < 26; i++) { int x = 2 + R(W - 4), y = 3 + R(13), k = R(6); d.put(x, y, k < 4 ? ages(gx + 64 + (k & 1) * 16, gy + 160 + (k >> 1) * 16) : ages(gx + 96 + (k & 1) * 16, gy + 192), C_OPEN); }
    // meadows, a lake in the big one, flowers
    auto meadow = [&](int x, int y, int w, int h) { nine(d, SH_AGES, gx, gy, 8, 3, x * 2, y * 2, w * 2, h * 2, 0, C_OPEN); for (int j = 3; j < h * 2 - 3; j++) for (int i = 3; i < w * 2 - 3; i++) d.cell(x * 2 + i, y * 2 + j, grass, C_OPEN); for (int k = 0; k < w * h / 7; k++) d.put(x + 2 + R(w - 4), y + 2 + R(h - 4), ages(gx + 80 + R(5) * 16, gy + 64), C_OPEN); };
    meadow(3, 3, 18, 11); meadow(24, 3, 13, 5); deep(d, 14, 12, 16, 10); nine(d, SH_AGES, 0, 0, 8, 3, 14, 12, 16, 10, 1, 0, true);
    // the sea, with a shore along its top and two sand bars
    deep(d, 0, 36, W * 2, H * 2 - 36); nine(d, SH_AGES, 0, 240, 8, 3, -4, 34, W * 2 + 8, 40, 1, 0, true); for (int j = 34; j < 36; j++) for (int i = 0; i < W * 2; i++) if (d.r.col[(size_t)j * d.r.w + i] == C_WATER) d.r.col[(size_t)j * d.r.w + i] = C_OPEN;
    for (auto& q : { std::pair<int, int>(9, 21), { 27, 20 }, { 34, 21 } }) nine(d, SH_AGES, 64, 272, 4, 1, q.first * 2, q.second * 2, 6, 4, 1, C_OPEN);
    // the old plaza: key pattern round it, a floor of many patterns and a corner that gave way
    { int x0 = 25, y0 = 10, w = 11, h = 6; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) d.put(x0 + x, y0 + y, ages(SIMPLE_X + (x + y) % 2 * 16, FLOORS_Y + 32), C_OPEN); for (int k = 0; k < 9; k++) d.put(x0 + 1 + k, y0 + 1, ages(SIMPLE_X + k * 16, FLOORS_Y + 112), C_OPEN); nine(d, SH_AGES, 160, FLOORS_Y, 6, 1, x0 * 2, y0 * 2, w * 2, h * 2, 1, C_OPEN);
      auto crumb = [&](int x, int y, int k) { for (int c = 0; c < 4; c++) d.r.L[1][(size_t)(y * 2 + (c >> 1)) * d.r.w + x * 2 + (c & 1)] = Cell(); d.put(x, y, ages(SIMPLE_X + k * 16, FLOORS_Y + 144), k == 3 ? C_PIT : C_OPEN); }; crumb(33, 13, 3); crumb(34, 13, 3); crumb(33, 12, 3); crumb(34, 12, 2); crumb(32, 13, 2); crumb(32, 12, 1); crumb(33, 14, 1); crumb(34, 14, 2); crumb(31, 13, 0); crumb(32, 14, 0); crumb(34, 11, 0); }
    // stone all round, and loose blocks
    nine(d, SH_AGES, 224, 624, 4, 1, -4, 0, W * 2 + 8, 4, 0, C_SOLID); for (int x : { 0, W * 2 - 4 }) nine(d, SH_AGES, 224, 624, 4, 1, x, 4, 4, 28, 0, C_SOLID); for (auto& q : { std::pair<int, int>(22, 5), { 22, 12 }, { 4, 15 }, { 37, 10 } }) stamp(d, SH_AGES, 272, 624, 16, 16, q.first * 2, q.second * 2); stamp(d, SH_AGES, 224, 624, 32, 32, 40, 28);
    for (auto& q : { std::pair<int, int>(4, 4), { 17, 4 }, { 18, 10 }, { 4, 10 }, { 33, 4 } }) fieldObj(d, 160, 160, 2, 2, q.first, q.second);
    d.put(28, 1, isle(1, 12), C_OPEN); d.warp(28, 1, "SUNKEN SHRINE", 8 * 16 + 8, 10 * 16 + 14, DIR_N);
    auto post = [&](int x, int y, const char* t) { fieldObj(d, 240, 176, 1, 1, x, y); d.sign(x, y, t); }; post(30, 2, "SUNKEN SHRINE. It isn't sunk yet. Give it time."); post(24, 9, "THE OLD PLAZA. Every tile a different pattern. Some of them are missing."); post(11, 15, "AGES COAST. Deep water ahead. And behind.");
    d.put(14, 15, isle(8, 18), C_OPEN); { Obj o; o.type = O_WARP; o.x = 14 * 16 + 2; o.y = 15 * 16 + 3; o.w = 12; o.h = 10; o.room = "DEV FIELD"; o.tx = 456; o.ty = 318; d.r.objs.push_back(o); }
    d.who("ISLE DANIEL", 8, 16, "I came for the waves. There are four of them, over and over."); d.who("ISLE WOMAN", 27, 15, "They say an artist laid this floor one tile at a time."); d.who("ISLE LITTLE GIRL", 20, 15, "The sand bars weren't there yesterday. I think."); d.who("AXOLOTL", 6, 7, "..."); d.who("BUTTERFLY", 29, 5); d.who("BROWN RABBIT", 26, 5, "(It looks at you, then at the flowers.)"); d.who("PIGEON", 10, 21, "Coo.");
    d.who("LAND SHARK", 34, 16); d.who("PIRATE", 35, 21); d.who("GREEN SLIME", 17, 13); d.who("HONEYCOMB", 28, 20); d.who("RED POTION", 35, 9); d.who("BEETLE", 31, 8); d.done();
    // inside: a floor for every step and a pool
    Pack s; s.start("SUNKEN SHRINE", COAST_MAP, W * 2 + 20, 0, 16, 12); s.ring(0, 0, 16, 12, 6, 18, SH_INDOOR, false, C_SOLID); for (int y = 1; y < 11; y++) for (int x = 1; x < 15; x++) s.put(x, y, ages(SIMPLE_X + (x + y) % 2 * 16 + 32, FLOORS_Y + 32), C_OPEN); for (int y = 1; y < 11; y++) for (int x = 7; x < 9; x++) s.put(x, y, ages(SIMPLE_X + (y * 2 + x) % 9 * 16, FLOORS_Y + 80), C_OPEN);
    for (int x : { 2, 10 }) { nine(s, SH_AGES, 80, FLOORS_Y, 6, 1, x * 2, 6, 8, 8, 1, C_OPEN); nine(s, SH_AGES, 16, NEUTRAL_Y + 272, 6, 2, x * 2 + 1, 7, 6, 6, 0, C_WATER); } for (auto& q : { std::pair<int, int>(3, 8), { 12, 8 }, { 5, 1 }, { 10, 1 } }) stamp(s, SH_AGES, 272, 624, 16, 16, q.first * 2, q.second * 2);
    s.put(8, 11, indoor(12, 19), C_OPEN); s.warp(8, 11, "AGES COAST", 28 * 16 + 8, 2 * 16 + 14, DIR_S, 4); s.who("SHIELDER", 7, 3); s.who("PHANTOM", 3, 9); s.who("PHANTOM", 13, 9); s.who("RED POTION", 1, 1); s.who("HONEYCOMB", 14, 1); s.who("OBELISK", 7, 1); s.done();
}

// a room of the GB 200 set: brick walls, a floor, the way out along the bottom
struct Hut : Pack {
    static int& nx() { static int x = 200; return x; }
    int W, H; Hut(const char* n, int w, int h) : W(w), H(h) { start(n, GREEN_MAP, nx(), 0, w, h); nx() += w * 2 + 8; ring(0, 0, w, h, 10, 15, SH_GB200, false, C_SOLID); }
    void planks() { for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) put(x, y, tileId(SH_CABIN, 184 + (x & 1) * 16, 64 + (y & 1) * 16), C_OPEN); }
    void f_table(int x, int y) { put(x, y, tileId(SH_GB200, 144, 80), C_SOLID); }   // a plain counter to put something on
    void out(int x, int tx, int ty) { put(x, H - 1, tileId(SH_GB200, 48, 0), C_OPEN); warp(x, H - 1, "MOSSWOOD", tx, ty, DIR_S, 4); }
};
static void mosswood() {
    const int W = 48, H = 32; Pack d; d.start("MOSSWOOD", GREEN_MAP, 0, 100, W, H); d.area(0, 0, W, H, green(4, 12), C_OPEN); const int T = SH_WOODS, Fx = FOREST_X, Ry = RETRO_Y;
    u32 rnd = 3; auto R = [&](int n) { rnd = rnd * 1103515245 + 12345; return (int)(rnd >> 16 & 32767) % n; };
    for (int y = 2; y < H - 2; y++) for (int x = 2; x < W - 2; x++) switch (R(16)) { case 0: d.put(x, y, tileId(T, 0, 0), C_OPEN); break; case 1: case 2: d.put(x, y, tileId(T, 80, Ry + 32), C_OPEN); break; case 3: d.put(x, y, tileId(T, 32 + R(2) * 16, Ry + 80), C_OPEN); break; case 4: stamp(d, T, Fx, 48, 16, 8, x * 2, y * 2, C_OPEN); break; default:; }
    auto bare = [&](int x, int y, int w, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) d.r.L[1][(size_t)j * d.r.w + i] = Cell(); }; bare(36, 28, 14, 8); bare(50, 38, 20, 18);   // no tufts in the glade and the ruin
    // round trees along the edges
    auto tree = [&](int x, int y) { stamp(d, T, 64, 0, 32, 32, x * 2, y * 2); }; for (int x = 0; x < W; x += 2) { tree(x, 0); tree(x, H - 2); } for (int y = 2; y < H - 2; y += 2) { tree(0, y); tree(W - 2, y); }
    // the village: four cabins on a paved street
    for (int x = 3; x < 25; x++) for (int y = 9; y < 11; y++) d.put(x, y, tileId(T, R(3) ? 64 : 48, Ry + R(3) * 16), C_OPEN);
    static const struct { int px, at, door; const char* room; const char* say; } C[4] = { { 0, 8, 3, "MOSS HOME", "" }, { 56, 20, 3, "GENERAL STORE", "" }, { 112, 32, 3, "THE TAILOR", "" }, { 168, 44, 1, "MOSS INN", "" } }; int land[4];
    for (int i = 0; i < 4; i++) { auto& c = C[i]; stamp(d, SH_CABIN, c.px, 0, 56, 56, c.at, 9); int x = c.at + c.door; for (int k = 0; k < 4; k++) d.r.col[(size_t)(14 + (k >> 1)) * d.r.w + x + (k & 1)] = C_OPEN; Obj o; o.type = O_WARP; o.x = x * 8; o.y = 14 * 8; o.w = 16; o.h = 12; o.room = c.room; o.tx = 8 * 16 + 8; o.ty = 6 * 16 + 14; o.dir = DIR_N; d.r.objs.push_back(o); land[i] = x * 8 + 8; }
    auto shopSign = [&](int cx, int cy) { stamp(d, SH_GB200, 280, 16, 32, 16, cx, cy); }; shopSign(27, 13); shopSign(39, 13); auto board = [&](int x, int y, const char* t) { gb(d, 15, 14, 1, 1, x, y); d.sign(x, y, t); };
    board(3, 8, "MOSSWOOD. Four shades of cozy."); board(26, 8, "MOSS INN. Beds: some."); board(25, 13, "DEEP WOODS. Stay on the path. There is no path.");
    stamp(d, T, 136, 32, 40, 16, 8, 24); stamp(d, T, 136, 32, 40, 16, 13, 24); stamp(d, T, 48, 48, 48, 16, 36, 24); stamp(d, T, 64, 32, 32, 16, 44, 24);
    // big old trees, pines, and the mushroom hut among its mushrooms
    stamp(d, T, 0, Ry, 48, 48, 6, 28); stamp(d, T, 112, Ry, 48, 48, 42, 37); for (int i = 0; i < 5; i++) stamp(d, T, (i & 1) * 16, Ry + 48, 16, 48, 6 + i * 2, 50); stamp(d, T, 240, Ry + 16, 32, 32, 28, 28);
    stamp(d, T, 208, Ry + 48, 32, 32, 26, 40); for (int k = 0; k < 4; k++) d.r.col[(size_t)(42 + (k >> 1)) * d.r.w + 29 - 2 + (k & 1)] = C_OPEN; { Obj o; o.type = O_WARP; o.x = 27 * 8; o.y = 42 * 8; o.w = 16; o.h = 12; o.room = "MUSHROOM HUT"; o.tx = 136; o.ty = 110; o.dir = DIR_N; d.r.objs.push_back(o); }
    stamp(d, T, 240, Ry + 48, 32, 32, 32, 42, C_OPEN); stamp(d, SH_CABIN, 264, 16, 32, 32, 20, 40); stamp(d, SH_CABIN, 248, 32, 16, 16, 24, 45); stamp(d, SH_CABIN, 264, 16, 32, 32, 36, 46); stamp(d, SH_CABIN, 248, 32, 16, 16, 20, 47);
    // the ruin: steps going down between pillars, in a ring of rocks
    nine(d, T, 144, Ry + 48, 6, 2, 50, 38, 20, 18, 0, C_SOLID); for (int y = 40; y < 54; y++) for (int x = 52; x < 68; x++) d.cell(x, y, green(4, 12), C_OPEN); for (int y = 54; y < 56; y++) for (int x = 58; x < 62; x++) d.cell(x, y, green(4, 12), C_OPEN);
    stamp(d, SH_CABIN, 328, 0, 32, 32, 58, 40); for (int y = 40; y < 44; y++) for (int x = 59; x < 61; x++) d.r.col[(size_t)y * d.r.w + x] = C_OPEN; { Obj o; o.type = O_WARP; o.x = 59 * 8; o.y = 41 * 8; o.w = 16; o.h = 12; o.room = "MOSS RUINS"; o.tx = 16 * 16 + 8; o.ty = 14 * 16 + 14; o.dir = DIR_N; d.r.objs.push_back(o); }
    for (int x : { 54, 64 }) { stamp(d, T, 272, Ry + 16, 16, 32, x, 41); stamp(d, T, 272, Ry + 16, 16, 32, x, 47); } board(28, 25, "THE MOSS RUINS. Mind the first step, and the rest.");
    // the deep woods, from the forest set
    // (the forest set leaves out a cell of the pine and two of the backdrop; its other tiles fill in)
    auto pine = [&](int cx, int cy) { stamp(d, T, Fx + 104, 0, 40, 48, cx, cy); stamp(d, T, Fx + 120, 80, 8, 8, cx + 2, cy + 5); }; for (auto& q : { std::pair<int, int>(58, 5), { 66, 4 }, { 86, 6 }, { 78, 26 }, { 86, 32 }, { 73, 38 }, { 84, 46 }, { 53, 28 }, { 74, 49 } }) pine(q.first, q.second);
    stamp(d, T, Fx, 0, 56, 48, 72, 4); stamp(d, T, Fx + 24, 24, 8, 8, 76, 7); stamp(d, T, Fx + 24, 40, 8, 8, 74, 9); stamp(d, T, Fx + 64, 0, 40, 40, 62, 12);
    stamp(d, T, Fx + 56, 48, 56, 16, 73, 14); stamp(d, T, Fx + 64, 64, 40, 8, 74, 16); stamp(d, T, Fx + 72, 72, 24, 8, 75, 17); for (int y = 15; y < 17; y++) for (int x = 74; x < 79; x++) d.r.col[(size_t)y * d.r.w + x] = C_WATER;
    stamp(d, T, Fx + 112, 56, 24, 8, 83, 18); stamp(d, T, Fx + 104, 64, 40, 24, 82, 19); stamp(d, T, Fx + 120, 88, 16, 8, 84, 22); stamp(d, T, Fx + 112, 96, 24, 8, 83, 23); stamp(d, T, Fx + 56, 96, 32, 8, 65, 24); stamp(d, T, Fx + 48, 104, 40, 24, 64, 25); stamp(d, T, Fx, 72, 24, 16, 60, 24); stamp(d, T, Fx + 24, 88, 16, 16, 72, 28); stamp(d, T, Fx, 56, 24, 16, 70, 22, C_OPEN); stamp(d, T, Fx + 24, 56, 16, 16, 80, 38, C_OPEN); stamp(d, T, Fx, 56, 24, 16, 58, 32, C_OPEN);
    // a dark glade with leaves round it
    nine(d, T, 96, 112, 6, 2, 36, 28, 14, 8, 0, C_OPEN); stamp(d, T, 32, 128, 16, 16, 42, 31);
    d.put(12, 12, green(11, 43), C_OPEN); { Obj o; o.type = O_WARP; o.x = 12 * 16 + 2; o.y = 12 * 16 + 3; o.w = 12; o.h = 10; o.room = "DEV FIELD"; o.tx = 200; o.ty = 318; d.r.objs.push_back(o); }
    d.who("GREEN LASS", 9, 10, "Every house here is built from the same four greens. We had a vote."); d.who("GREEN KID", 14, 10, "There's stairs in the woods. Just stairs! Going down!"); d.who("GREEN MONK", 14, 24, "The mushrooms were here before the hut. The hut was a mushroom too."); d.who("GREEN GUARD", 27, 27, "I guard the ruins. From tourists. Go on, then."); d.who("GREEN RABBIT", 20, 14, "(It chews.)"); d.who("CLOWN", 31, 5, "I took a wrong turn at PINE TOWN.");
    d.who("GREEN BLOB", 20, 15); d.who("GREEN BLOB", 23, 16); d.who("GREEN SPIDER", 33, 11); d.who("GREEN SPIDER", 41, 14); d.who("GREEN BAT", 38, 11); d.who("GREEN GHOST", 36, 15); d.who("GREEN BLOB", 34, 24); d.who("CHERRIES", 40, 8); d.who("MUSHROOM", 17, 24); d.who("MUSHROOM", 9, 21); d.who("GREEN GEM", 45, 28); d.who("GREEN GEM", 45, 10); d.who("GREEN GEM", 22, 28); d.done();

    { Hut h("MOSS HOME", 16, 8); h.planks(); gb(h, 17, 16, 1, 2, 1, 1); gb(h, 13, 16, 1, 2, 3, 1); gb(h, 15, 16, 1, 2, 4, 1); gb(h, 16, 18, 1, 1, 12, 1); gb(h, 17, 18, 1, 1, 13, 1); gb(h, 5, 18, 1, 1, 7, 1); gb(h, 12, 18, 2, 1, 10, 3); gb(h, 12, 9, 1, 1, 1, 6); gb(h, 13, 9, 1, 1, 14, 6); stamp(h, SH_CABIN, 264, 88, 32, 32, 12, 7, C_OPEN);
      h.out(8, land[0], 142); h.who("GREEN COOK", 12, 4, "There's soup in the cottage. Here there's only stove."); h.who("BREAD", 11, 5); h.done(); }
    { Hut h("GENERAL STORE", 16, 8); h.planks(); stamp(h, SH_GB200, 280, 0, 32, 16, 14, 0); static const int G[10][2] = { { 0, 1 }, { 4, 1 }, { 2, 2 }, { 5, 2 }, { 0, 3 }, { 4, 3 }, { 0, 4 }, { 3, 4 }, { 1, 3 }, { 6, 1 } }; static const char* S[10] = { "A sword. Slightly smaller than yours.", "A pickaxe. The ruins are off limits to it.", "A tube of something green.", "A round flask. It fits no pocket.", "A net. For butterflies that agreed to it.", "A key. Nobody knows to what. That's why it's cheap.", "A map of a place that isn't here.", "A book. It's about the pickaxe.", "A fishing line. The fish is extra.", "A bow. Arrows ran out in spring." };
      for (int i = 0; i < 10; i++) { int x = 2 + i % 5 * 3 - (i % 5 > 2), y = i < 5 ? 1 : 4; h.f_table(x, y); good(h, 7 + G[i][0], G[i][1], x, y); h.sign(x, y, S[i]); } h.who("GREEN FARMER", 8, 2, "Everything's for sale. Nothing has a price. I'm still working that part out."); h.who("CHEESE", 14, 6); h.out(8, land[1], 142); h.done(); }
    { Hut h("THE TAILOR", 16, 8); h.planks(); stamp(h, SH_GOODS, 0, 0, 48, 48, 13, 5, C_OPEN); static const int G[8][2] = { { 0, 0 }, { 4, 0 }, { 5, 0 }, { 0, 1 }, { 2, 1 }, { 6, 2 }, { 0, 4 }, { 2, 5 } }; static const char* S[8] = { "A cap with a tail. Not that cap.", "A top hat. For the clown, on order.", "Rabbit ears. The rabbit wants them back.", "A tunic. It would look good in green.", "A robe. Warm in all four shades.", "A coat. Longer than you are.", "Boots. They don't hop. Common complaint.", "Gloves. Sold as a pair, one at a time." };
      for (int i = 0; i < 8; i++) { int x = i < 4 ? 1 : 13, y = 1 + i % 4 * 3 / 2; if (i % 2) x++; h.f_table(x, y); good(h, 14 + G[i][0], G[i][1], x, y); h.sign(x, y, S[i]); } h.who("GREEN GRANDMA", 8, 2, "Stand still, dear. One size. It isn't yours."); h.out(8, land[2], 142); h.done(); }
    { Hut h("MOSS INN", 16, 8); h.planks(); for (int x : { 1, 3, 5 }) gb(h, 17, 16, 1, 2, x, 1); gb(h, 16, 16, 1, 2, 14, 1); gb(h, 14, 16, 1, 2, 13, 1); gb(h, 17, 19, 1, 1, 2, 1); gb(h, 12, 18, 2, 1, 8, 1); gb(h, 14, 19, 1, 1, 11, 4); gb(h, 12, 9, 1, 1, 1, 6); h.who("GREEN MAID", 11, 2, "One bed's haunted. We rotate which."); h.who("GREEN TEEN", 5, 5, "I've been checking out since Tuesday."); h.who("EGG", 14, 5); h.out(8, land[3], 142); h.done(); }
    { Hut h("MUSHROOM HUT", 16, 8); h.planks(); stamp(h, SH_CABIN, 264, 16, 32, 32, 2, 2); stamp(h, SH_CABIN, 264, 16, 32, 32, 26, 2); stamp(h, SH_CABIN, 248, 32, 16, 16, 6, 4); stamp(h, SH_CABIN, 248, 32, 16, 16, 24, 4); stamp(h, SH_CABIN, 248, 32, 16, 16, 2, 11); gb(h, 15, 15, 1, 1, 7, 1); gb(h, 16, 15, 1, 1, 8, 1); h.who("GREEN WITCH", 10, 2, "It's a stew. It's always the same stew."); h.who("MUSHROOM", 5, 5); h.who("MUSHROOM", 12, 5); h.who("FISH", 14, 6); h.out(8, 224, 366); h.done(); }
    { Hut h("MOSS RUINS", 32, 16); for (int y = 1; y < 15; y++) for (int x = 1; x < 31; x++) h.put(x, y, tileId(SH_GB200, 32, 16), C_OPEN); for (int y = 1; y < 15; y++) for (int x = 15; x < 18; x++) h.put(x, y, tileId(SH_GB200, 144, 144 + (x == 16) * 16), C_OPEN);
      for (int x : { 3, 21 }) h.ring(x, 5, 8, 4, 4, 8, SH_GB200, true, C_PIT); for (int x : { 5, 11, 20, 26 }) for (int y : { 2, 11 }) stamp(h, SH_GB200, 72 + (x > 15) * 48, 184, 32, 32, x * 2, y * 2); for (int y : { 2, 6, 10 }) for (int x : { 13, 19 }) stamp(h, T, 272, Ry + 16, 16, 32, x * 2, y * 2);
      gb(h, 16, 13, 1, 1, 1, 1); gb(h, 17, 13, 1, 1, 30, 1); gb(h, 13, 15, 1, 1, 14, 1); gb(h, 13, 15, 1, 1, 18, 1); gb(h, 14, 6, 1, 1, 1, 3); gb(h, 14, 6, 1, 1, 30, 3); gb(h, 15, 14, 1, 1, 18, 13); h.sign(18, 13, "Here lies the last person who read this sign.");
      h.who("GREEN GOLEM", 16, 3); h.who("GREEN BONES", 3, 10); h.who("GREEN BONES", 28, 10); h.who("GREEN KNIGHT", 9, 13); h.who("GREEN GHOST", 24, 13); h.who("GREEN BAT", 7, 7); h.who("GREEN BAT", 25, 7); for (int x : { 2, 3, 28, 29 }) h.who("GREEN GEM", x, 1); h.who("CHEESE", 15, 1); h.who("BREAD", 17, 1); h.out(16, 480, 366); h.done(); }
}
static bool moreRooms() {
    if (!moreSheets()) return false;
    for (auto& q : { std::pair<const char*, const char*>("GREEN LASS", "ISLE LASS"), { "GREEN MONK", "ISLE MONK" }, { "GREEN GUARD", "ISLE GUARD G" }, { "GREEN RABBIT", "BROWN RABBIT" }, { "GREEN MAID", "ISLE MOTHER" }, { "GREEN TEEN", "ISLE TEEN" }, { "GREEN WITCH", "ISLE OLD LADY" }, { "GREEN BLOB", "GREEN SLIME" }, { "GREEN SPIDER", "BLUE SPIDER" }, { "GREEN BAT", "BATSEYE" }, { "GREEN GHOST", "PHANTOM" }, { "GREEN BONES", "SKELETON" }, { "GREEN KNIGHT", "SKELLY KNIGHT" }, { "GREEN GOLEM", "GOLEM" } }) greenActor(q.first, q.second);
    goodsActors(); mosswood(); coast(); return true;
}
