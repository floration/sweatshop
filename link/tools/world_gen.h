#pragma once
// Puts the first world together: the packs' example layouts are pasted onto one big picture, patched
// where they meet, then cut into rooms whose cells are looked up in the tile sheets.
static const int OX = 1280, OY = 480;   // where world pixel 0,0 is in the overworld picture
static Img OW, g_shop, g_farm, g_hut, g_house, g_igloo, g_cave, g_ice;
static Img layout(int pack, const char* n) { Img m; if (!loadPNG((pack ? I : Z) + "Tiles\\Layout_Examples\\" + n, m)) printf("bake: no layout %s\n", n); return m; }
static void owPaste(const Img& s, int sx, int sy, int w, int h, int wx, int wy) { OW.blit(s, sx, sy, w, h, OX + wx, OY + wy); }
static void owTile(const Img& s, int sx, int sy, int pw, int ph, int wx, int wy, int w, int h) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) OW.set(OX + wx + x, OY + wy + y, s.at(sx + x % pw, sy + y % ph)); }
static void addMissing(const Img& im, int pref) {
    for (int y = 0; y + 8 <= im.h; y += 8) for (int x = 0; x + 8 <= im.w; x += 8) {
        Key k = keyOf(im, x, y); if (findTile(k, pref) >= 0) continue;
        Img c; c.make(8, 8); for (int i = 0; i < 64; i++) c.set(i % 8, i / 8, k[i]);
        int px, py; place(c, px, py); g_pool[2].emplace(k, tileId(2, px, py));
    }
}
static void composeWorld() {
    OW.make(2560, 768);
    Img a = layout(0, "overWorldLayout.png"), b = layout(0, "overWorldLayout2.png"), w = layout(0, "waterLayout.png"), s = layout(1, "snowyOverWorldLayout.png");
    // field: 5 screens by 2, with more forest under the bottom edge
    owPaste(a, 0, 0, 1280, 240, 0, 0); owTile(a, 1184, 208, 32, 32, 0, 240, 1280, 48);
    // ridge, up the path at the east end
    owTile(a, 704, 32, 32, 32, 768, -288, 512, 48); owPaste(b, 0, 0, 512, 240, 768, -240);
    // lake, up the other path; moved 16 px so its gate meets the path
    owPaste(w, 16, 0, 240, 480, 512, -480); owPaste(w, 240, 0, 16, 480, 752, -480);
    // snow, west along the road
    const Img& ice = g_sheet[1]; Img snow; snow.make(8, 8, s.at(300, 60) == CLEAR ? 0xF8F8F8 : s.at(60, 120));
    owTile(snow, 0, 0, 8, 8, -1280, 0, 1280, 288);
    owTile(s, 784, 32, 32, 32, -1280, 0, 1280, 24); owPaste(s, 0, 0, 1152, 216, -1280, 24);
    owTile(snow, 0, 0, 8, 8, -144, 24, 144, 216); owTile(s, 64, 184, 32, 16, -256, 208, 256, 16);
    owTile(ice, 176, 96, 32, 32, -1280, 240, 1280, 48);   // the world ends at 256: two screens of 128, the rest of the 144 is the status bar
    // where the lake's cliff meets the ridge's
    Img green; green.make(8, 8, a.at(200, 150)); owTile(green, 0, 0, 8, 8, 752, -240, 16, 64); owPaste(b, 0, 0, 16, 32, 752, -240);
    // open the farm's gate and the igloo's
    owPaste(g_sheet[0], 304, 176, 16, 16, 384, 176); owPaste(ice, 208, 176, 16, 16, -272, 192);
    // something to look at on the last stretch of snow
    for (auto& t : { std::pair<int, int>(-112, 40), { -56, 72 }, { -96, 136 }, { -40, 144 } }) owPaste(ice, 128, 160, 32, 48, t.first, t.second);
    for (auto& t : { std::pair<int, int>(-136, 88), { -72, 40 }, { -64, 128 }, { -128, 184 } }) owPaste(ice, 0, 192, 16, 16, t.first, t.second);
    for (auto& t : { std::pair<int, int>(-128, 120), { -24, 48 }, { -56, 192 }, { -112, 224 }, { -40, 224 } }) owPaste(ice, 112, 176, 16, 16, t.first, t.second);
    addMissing(OW, 0);
    g_shop = layout(0, "royalShopLayout.png"); g_farm = layout(0, "farmHouseLayout.png"); g_hut = layout(0, "hutShopLayout.png"); g_cave = layout(0, "caveLayout.png");
    g_house = layout(1, "iceBedroomLayout.png"); g_igloo = layout(1, "iglooShopLayout.png"); g_ice = layout(1, "frozenCaveLayout.png");
    for (auto i : { &g_shop, &g_farm, &g_hut, &g_cave }) addMissing(*i, 0);
    for (auto i : { &g_house, &g_igloo, &g_ice }) addMissing(*i, 1);
    if (GetFileAttributesA("obj\\inspect_world") != INVALID_FILE_ATTRIBUTES) {
        CreateDirectoryA("test_results", 0);
        for (int i = 0; i < 5; i++) savePNG(sf("test_results\\ow_snow%d.png", i), OW, i * 256, OY, 256, 288, 4, 16);
        for (int i = 0; i < 5; i++) savePNG(sf("test_results\\ow_field%d.png", i), OW, OX + i * 256, OY, 256, 288, 4, 16);
        for (int i = 0; i < 2; i++) savePNG(sf("test_results\\ow_ridge%d.png", i), OW, OX + 768 + i * 256, OY - 288, 256, 288, 4, 16);
        savePNG("test_results\\ow_lake0.png", OW, OX + 512, 0, 256, 240, 4, 16); savePNG("test_results\\ow_lake1.png", OW, OX + 512, 240, 256, 240, 4, 16);
        savePNG("test_results\\ow_all.png", OW, 0, 0, 2560, 768, 1);
        const Img* im[] = { &g_shop, &g_farm, &g_hut, &g_house, &g_igloo, &g_ice }; const char* nm[] = { "shop", "farm", "hut", "house", "igloo", "ice" };
        for (int i = 0; i < 6; i++) savePNG(sf("test_results\\in_%s.png", nm[i]), *im[i], 0, 0, im[i]->w, im[i]->h, 4, 16);
        savePNG("test_results\\in_cave0.png", g_cave, 0, 0, 256, 240, 4, 16); savePNG("test_results\\in_cave1.png", g_cave, 256, 0, 256, 240, 4, 16);
        savePNG("test_results\\extra.png", g_sheet[2], 0, 0, 256, 288, 4, 16);
    }
}
static int plainTile(int s) { Key k(64, g_sheet[s].at(s ? 60 : 50, s ? 40 : 40)); return findTile(k, s); }
// cuts a room out of a picture: sx,sy in the picture, wx,wy in the world, all in pixels
static Room& cut(const char* name, int map, const Img& im, int pref, int sx, int sy, int wx, int wy, int w, int h) {
    Room r; r.name = name; r.map = map; r.x = wx / 8; r.y = wy / 8; r.size(w / 8, h / 8);
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) { int t = std::max(0, findTile(keyOf(im, sx + x * 8, sy + y * 8), pref)); r.L[0][(size_t)y * r.w + x].t = (u16)t; r.col[(size_t)y * r.w + x] = P.tiles[t].col; }
    // the tops of lone trees move to the layer above the player, so you can walk behind them
    for (int y = 0; y + 6 <= r.h; y++) for (int x = 0; x + 4 <= r.w; x++) {
        bool same = true; for (int j = 0; j < 16 && same; j++) for (int i = 0; i < 32; i++) if (im.at(sx + x * 8 + i, sy + y * 8 + j) != g_sheet[pref].at(128 + i, 160 + j)) { same = false; break; }
        if (!same) continue;
        for (int j = 0; j < 2; j++) for (int i = 0; i < 4; i++) { size_t k = (size_t)(y + j) * r.w + x + i; r.L[2][k].t = (u16)tileId(2, g_treeAt[pref][0] + i * 8, g_treeAt[pref][1] + j * 8); r.L[0][k].t = (u16)plainTile(pref); r.col[k] = C_OPEN; }
    }
    // pine trees packed side by side share tiles whose right half was taken for snow; below its top a tree is solid
    if (pref == 1) for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) { Key k = keyOf(im, sx + x * 8, sy + y * 8); static std::set<Key> tree; if (tree.empty()) for (int j = 176; j < 208; j += 8) for (int i = 128; i < 160; i += 8) if (flatCol(P.tiles[tileId(1, i, j)]) < 0) tree.insert(keyOf(g_sheet[1], i, j)); if (tree.count(k)) r.col[(size_t)y * r.w + x] = C_SOLID; }
    P.rooms.push_back(r); return P.rooms.back();
}
static void col(Room& r, int x, int y, int w, int h, int c) { for (int yy = y / 8; yy < (y + h) / 8; yy++) for (int xx = x / 8; xx < (x + w) / 8; xx++) if (r.in(xx, yy)) r.col[(size_t)yy * r.w + xx] = (u8)c; }
static void warp(Room& r, int x, int y, int w, int h, const char* to, int tx, int ty, int dir, int style = 0) { col(r, x, y, (w + 7) & ~7, (h + 7) & ~7, C_OPEN); Obj o; o.type = O_WARP; o.x = x; o.y = y; o.w = w; o.h = h; o.room = to; o.tx = tx; o.ty = ty; o.dir = dir; o.style = style; r.objs.push_back(o); }
static void sign(Room& r, int x, int y, const char* t) { Obj o; o.type = O_SIGN; o.x = x; o.y = y; o.text = t; r.objs.push_back(o); }
static void put(Room& r, const char* def, int x, int y, const char* t = "", int dir = DIR_S) { Obj o; o.def = P.actor(def); if (o.def < 0) { printf("bake: no actor %s\n", def); return; } o.text = t; o.dir = dir;
    // whoever would stand in a wall takes the nearest clear spot
    const Actor& a = P.actors[o.def]; auto free = [&](int px, int py) { for (int cy = (py - a.bh) >> 3; cy <= (py - 1) >> 3; cy++) for (int cx = (px - a.bw / 2) >> 3; cx <= (px + a.bw / 2 - 1) >> 3; cx++) { if (!r.in(cx, cy)) return false; int c = r.col[(size_t)cy * r.w + cx]; if (c != C_OPEN && c != C_GRASS && c != C_ICE && !(c == C_WATER && a.kind == K_ITEM)) return false; } return true; };
    int bx = x, by = y, bd = 1 << 20; if (a.ai != AI_FLY) for (int j = -40; j <= 40; j++) for (int i = -40; i <= 40; i++) if (i * i + j * j < bd && free(x + i, y + j)) { bd = i * i + j * j; bx = x + i; by = y + j; }
    o.x = bx; o.y = by; r.objs.push_back(o); }
static void actor(const char* name, int kind, int ai, const char* s, const char* n, const char* e, const char* w, float speed, int hp = 1, int dmg = 0, int bw = 12, int bh = 10) {
    Actor a; a.name = name; a.kind = kind; a.ai = ai; a.spr[0] = s; a.spr[1] = n; a.spr[2] = e; a.spr[3] = w; a.speed = speed; a.hp = hp; a.dmg = dmg; a.bw = bw; a.bh = bh; P.actors.push_back(a);
    for (auto& q : a.spr) if (P.sprite(q) < 0) printf("bake: %s has no sprite %s\n", name, q.c_str());
}
static void actor4(const char* name, int kind, int ai, const char* base, float speed, int hp = 1, int dmg = 0) { std::string b = base; actor(name, kind, ai, (b + "S").c_str(), (b + "N").c_str(), (b + "E").c_str(), (b + "W").c_str(), speed, hp, dmg); }
static void actor1(const char* name, int kind, int ai, const char* s, float speed = 0, int hp = 1, int dmg = 0, int bw = 12, int bh = 10) { actor(name, kind, ai, s, s, s, s, speed, hp, dmg, bw, bh); }

static void buildWorld() {
    P.rooms.reserve(64);
    actor4("OLD MAN", K_NPC, AI_FACE, "OldMan", 0); actor4("OLD LADY", K_NPC, AI_FACE, "OldLady", 0); actor4("GIRL", K_NPC, AI_WANDER, "VillageGirl", .5f); actor4("FARMER", K_NPC, AI_FACE, "Farmer", 0);
    actor1("ELDER", K_NPC, AI_STILL, "FemaleElder"); actor4("DARK MAGE", K_NPC, AI_FACE, "DarkMage", 0); actor1("BUNNY GIRL", K_NPC, AI_STILL, "BunnyGirlSearch"); actor1("FAIRY", K_NPC, AI_STILL, "FairyIdle");
    actor1("TOAD", K_NPC, AI_STILL, "ToadIdle"); actor4("GHOST", K_NPC, AI_WANDER, "HappyGhost", .4f); actor1("COW", K_NPC, AI_STILL, "CowEat", 0, 1, 0, 14, 10);
    actor("CHICKEN", K_NPC, AI_WANDER, "ChickenWalk", "ChickenWalk", "ChickenWalk", "ChickenWalk", .4f); actor("RABBIT", K_NPC, AI_WANDER, "SnowRabbitE", "SnowRabbitW", "SnowRabbitE", "SnowRabbitW", .75f);
    actor4("SNOW BOY", K_NPC, AI_WANDER, "SnowBoy", .5f); actor1("SNOWMAN", K_NPC, AI_STILL, "SnowManWithHat", 0, 1, 0, 16, 10); actor4("ICE BRO", K_NPC, AI_FACE, "IceBro", 0);
    actor4("WALLY", K_NPC, AI_FACE, "Wally", 0); actor4("WANDA", K_NPC, AI_WANDER, "Wanda", .4f); actor4("WALTON", K_NPC, AI_FACE, "Walton", 0);
    actor1("SLIME", K_ENEMY, AI_HOP, "SlimeIdle", 1, 1, 2, 12, 8); actor4("OGRE", K_ENEMY, AI_WANDER, "Ogre", .6f, 2, 2); actor4("GOBLIN", K_ENEMY, AI_CHASE, "Goblin", .7f, 3, 2); actor4("KNIGHT", K_ENEMY, AI_CHASE, "SwordKnight", .6f, 4, 4);
    actor1("BAT", K_ENEMY, AI_FLY, "BatFly", .8f, 1, 2, 10, 8); actor1("ICE BAT", K_ENEMY, AI_FLY, "IceBatFly", .8f, 1, 2, 10, 8); actor1("ICE SLIME", K_ENEMY, AI_HOP, "IceSlimeIdle", 1, 2, 2, 12, 8); actor4("ICE OGRE", K_ENEMY, AI_WANDER, "IceOgre", .6f, 2, 2);
    actor1("HEART", K_ITEM, AI_STILL, "HealthDrop", 0, 1, 4, 8, 8); actor1("RUBY", K_ITEM, AI_STILL, "Ruby", 0, 1, 1, 10, 10); actor1("FIRE", K_PROP, AI_STILL, "Fire", 0, 1, 0, 8, 8);
    auto ow = [&](const char* n, int pref, int x, int y, int w, int h) -> Room& { return cut(n, 0, OW, pref, OX + x, OY + y, x, y, w, h); };

    // ---- the field ----
    { Room& r = ow("SHOP HILL", 0, 0, 0, 256, 128);
      Obj s; s.type = O_START; s.x = 128; s.y = 108; r.objs.push_back(s);
      put(r, "OLD MAN", 104, 126, "Good morning! Press F1 and you can change every word I say."); warp(r, 128, 96, 16, 12, "SHOP", 120, 188, DIR_N);
      warp(r, 242, 50, 12, 10, "CAVE", 120, 60, DIR_S); put(r, "RUBY", 216, 74); }
    { Room& r = ow("SHOP ROAD", 0, 0, 128, 256, 128); sign(r, 112, 64, "North: the shop. West: snow, bring a coat. East: everything else."); put(r, "GIRL", 200, 78, "The trees are only solid at the bottom. You can hide behind the round ones!"); }
    { Room& r = ow("FARM", 0, 256, 0, 256, 256); warp(r, 128, 128, 16, 12, "BARN", 120, 188, DIR_N); sign(r, 112, 192, "Horseshoe Farm. Please shut the gate."); put(r, "COW", 200, 152, "Moo."); put(r, "COW", 46, 128, "Moo?"); put(r, "CHICKEN", 170, 160, "Bok."); put(r, "CHICKEN", 60, 100, "Bok bok."); put(r, "FARMER", 150, 172, "The grass here grows back whenever you leave. Swing away."); }
    { Room& r = ow("WOODS", 0, 512, 0, 256, 128); put(r, "SLIME", 60, 80); put(r, "SLIME", 150, 60); put(r, "OGRE", 110, 108); }
    { Room& r = ow("WOODS ROAD", 0, 512, 128, 256, 128); put(r, "OGRE", 130, 56); put(r, "SLIME", 200, 76); }
    { Room& r = ow("DEEP FOREST", 0, 768, 0, 256, 256); sign(r, 112, 128, "Nobody has ever found anything in this forest. Stop looking."); put(r, "OGRE", 60, 176); put(r, "SLIME", 160, 180); put(r, "SLIME", 190, 160); }
    { Room& r = ow("HUT CLEARING", 0, 1024, 0, 256, 256); warp(r, 112, 160, 16, 12, "KEY HUT", 112, 172, DIR_N); put(r, "SLIME", 150, 60); put(r, "GOBLIN", 130, 100); }
    // ---- the ridge ----
    { Room& r = ow("RIDGE WEST", 0, 768, -288, 256, 288); col(r, 48, 128, 112, 16, C_SOLID); col(r, 48, 144, 112, 112, C_PIT); col(r, 48, 168, 112, 32, C_OPEN); put(r, "GOBLIN", 200, 190); put(r, "BAT", 110, 90); put(r, "RUBY", 144, 60); }
    { Room& r = ow("RIDGE EAST", 0, 1024, -288, 256, 288); col(r, 48, 112, 16, 16, C_OPEN); warp(r, 112, 160, 16, 12, "CAVE", 136, 204, DIR_N); warp(r, 176, 80, 16, 12, "HEART HUT", 112, 172, DIR_N); sign(r, 96, 176, "Old mine. Mind the holes."); sign(r, 128, 176, "The ledge up there is reached by the ladder."); put(r, "KNIGHT", 90, 100); put(r, "OGRE", 60, 250); }
    // ---- the lake ----
    { Room& r = ow("LAKE", 0, 512, -240, 256, 240);
      for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { size_t k = (size_t)(28 + j) * r.w + 16 + i; r.L[2][k] = r.L[0][k]; r.L[0][k].t = (u16)plainTile(0); r.col[k] = C_OPEN; }   // the hollow log
      int lad = tileId(0, 96, 160); for (int j = 0; j < 4; j++) for (int i = 0; i < 2; i++) { size_t k = (size_t)(6 + j) * r.w + 2 + i; r.L[0][k].t = (u16)(lad + (j % 2) * 100 + i); r.col[k] = C_STAIRS; }
      sign(r, 48, 80, "The chest is empty. Someone wrote \"coming soon\" inside the lid."); put(r, "TOAD", 200, 190, "Ribbit. The water's fine, hop in."); put(r, "SLIME", 200, 130); }
    { Room& r = ow("NORTH LAKE", 0, 512, -480, 256, 240); put(r, "FAIRY", 212, 170, "You climbed all the way up here? Have a rest, dear."); put(r, "RUBY", 24, 200); put(r, "RUBY", 24, 180); }
    // ---- the snow ----
    // the caves and the inn have their doors right on the line between two screens, so those rooms are two screens tall
    { Room& r = ow("FROZEN CAVES", 1, -1280, 0, 256, 256); warp(r, 128, 112, 16, 12, "FROZEN CAVES", 168, 136, DIR_S); warp(r, 160, 112, 16, 12, "FROZEN CAVES", 136, 136, DIR_S); warp(r, 208, 112, 16, 12, "ICE CAVE", 200, 172, DIR_N); put(r, "ICE SLIME", 60, 130); put(r, "ICE OGRE", 60, 194); put(r, "ICE SLIME", 200, 184); }
    { Room& r = ow("PINE BOWL", 1, -1024, 0, 256, 128); put(r, "RABBIT", 40, 120, "..."); put(r, "RABBIT", 90, 60, "..."); put(r, "SNOW BOY", 30, 80, "The rabbits won't tell me anything either."); }
    { Room& r = ow("PINE ROAD", 1, -1024, 128, 256, 128); put(r, "ICE OGRE", 170, 76); put(r, "RABBIT", 60, 66, "..."); }
    { Room& r = ow("INN", 1, -768, 0, 256, 256); warp(r, 48, 112, 16, 12, "INN ROOM", 152, 172, DIR_N); sign(r, 32, 192, "Snowed Inn. Beds, soup, no refunds."); put(r, "ICE SLIME", 180, 200); }
    { Room& r = ow("IGLOO FIELD", 1, -512, 0, 512, 256); col(r, 240, 192, 16, 24, C_OPEN); col(r, 160, 224, 8, 8, C_OPEN); warp(r, 272, 128, 16, 12, "IGLOO", 136, 188, DIR_N); put(r, "SNOWMAN", 440, 150, "Don't mind me. I'm only here until spring."); put(r, "SNOW BOY", 300, 170, "Careful on the blue ice, it's slippery."); put(r, "ICE BAT", 420, 60); put(r, "ICE BRO", 350, 200, "East of here it gets green awfully fast, doesn't it?"); }

    // ---- indoors: map 1 ----
    { Room& r = cut("SHOP", 1, g_shop, 0, 0, 0, 0, 0, 240, 224); warp(r, 112, 196, 16, 12, "SHOP HILL", 136, 122, DIR_S); put(r, "OLD LADY", 120, 62, "Welcome! The shelves are full, the shop part isn't built yet."); }
    { Room& r = cut("BARN", 1, g_farm, 0, 0, 0, 320, 0, 240, 224); warp(r, 112, 196, 16, 12, "FARM", 136, 154, DIR_S); put(r, "CHICKEN", 120, 110, "Bok?"); put(r, "CHICKEN", 70, 140, "Bok!"); put(r, "GHOST", 170, 100, "Boo. Sorry. Hello."); }
    { Room& r = cut("KEY HUT", 1, g_hut, 0, 0, 0, 640, 0, 224, 224); warp(r, 104, 180, 16, 12, "HUT CLEARING", 120, 186, DIR_S); put(r, "DARK MAGE", 104, 62, "I sell keys. There are no locks yet. Business is slow."); }
    { Room& r = cut("HEART HUT", 1, g_hut, 0, 0, 0, 960, 0, 224, 224); warp(r, 104, 180, 16, 12, "RIDGE EAST", 184, 106, DIR_S); put(r, "BUNNY GIRL", 104, 62, "Hearts for sale! They grow in the bushes, but don't tell anyone."); put(r, "HEART", 70, 136); }
    { Room& r = cut("INN ROOM", 1, g_house, 1, 0, 0, 1280, 0, 304, 208); warp(r, 144, 180, 16, 12, "INN", 56, 138, DIR_S); put(r, "WALLY", 180, 80, "Shh. The soup is thinking."); put(r, "WANDA", 100, 140, "Pick any bed. Both of them, if you like."); }
    { Room& r = cut("IGLOO", 1, g_igloo, 1, 0, 0, 1680, 0, 272, 216); warp(r, 128, 196, 16, 12, "IGLOO FIELD", 280, 154, DIR_S); put(r, "WALTON", 136, 46, "It's warmer in here than it looks. Everything is."); }
    // ---- underground: map 2 ----
    { Room& r = cut("CAVE", 2, g_cave, 0, 0, 0, 0, 0, 240, 240); col(r, 64, 128, 48, 16, C_PIT); col(r, 144, 128, 48, 16, C_PIT); col(r, 224, 112, 16, 16, C_OPEN); warp(r, 128, 212, 16, 12, "RIDGE EAST", 120, 186, DIR_S); put(r, "BAT", 60, 180); put(r, "BAT", 180, 100); put(r, "SLIME", 180, 160); put(r, "RUBY", 40, 76); }
    { Room& r = cut("TREASURY", 2, g_cave, 0, 272, 0, 240, 0, 240, 240); col(r, 48, 160, 16, 16, C_PIT); col(r, 0, 112, 16, 16, C_OPEN); sign(r, 96, 32, "Two chests, one choice. Neither opens."); put(r, "KNIGHT", 120, 180); put(r, "SLIME", 170, 110); put(r, "RUBY", 90, 74); put(r, "RUBY", 130, 74); }
    { Room& r = cut("ICE CAVE", 2, g_ice, 1, 0, 0, 0, 400, 384, 216); col(r, 80, 96, 48, 32, C_PIT); warp(r, 192, 180, 16, 12, "FROZEN CAVES", 216, 138, DIR_S); sign(r, 144, 128, "Ice has no brakes. Tap, don't hold."); put(r, "ICE BAT", 250, 60); put(r, "ICE SLIME", 160, 70); put(r, "ICE SLIME", 260, 160); put(r, "RUBY", 230, 120); }
}
