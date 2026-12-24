#pragma once
// The three later packs: 8-bit adventure (color), the RPG fantasy sets and the Game Boy outdoor set (both green).
// Their tiles go on four sheets of their own after EXTRA, their palettes start at PACK_PAL, and their rooms are written to
// src\packs.inc, which the game adds to whatever world it has loaded (see src\packs.h).
static const std::string A8 = "assets\\8bitadventure\\", RPGF = "assets\\RPG_fantasy_tilesets\\", GBA = "assets\\gb_assets\\";
static const int ISLE_W = 100, ISLE_H = 56, ISLE_MAP = 100, ROOM_MAP = 101, GREEN_MAP = 102;
static const u32 WATER = 0x415AFF;

static Img tight(const Img& s) { Img o; int c = (s.w + 15) / 18, r = (s.h + 15) / 18; o.make(c * 16, r * 16); for (int y = 0; y < r; y++) for (int x = 0; x < c; x++) o.blit(s, 2 + x * 18, 2 + y * 18, 16, 16, x * 16, y * 16); return o; }
static Key key16(const Img& im, int px, int py) { Key k(256); for (int i = 0; i < 256; i++) k[i] = im.at(px + i % 16, py + i / 16); return k; }
static void recolor(Img& im, const std::set<u32>& to) { std::map<u32, u32> m; for (u32& p : im.px) { if (p == CLEAR) continue; auto f = m.find(p); if (f == m.end()) { u32 b = 0; int bd = 1 << 30; for (u32 q : to) if (dist(q, p) < bd) { bd = dist(q, p); b = q; } f = m.emplace(p, b).first; } p = f->second; } }
static void addColors(const Img& im, std::set<u32>& s) { for (u32 c : im.px) if (c != CLEAR) s.insert(c); }
static int isle(int tx, int ty) { return tileId(SH_ISLE, tx * 16, ty * 16); }      // by 16 px place on its sheet
static int indoor(int tx, int ty) { return tileId(SH_INDOOR, tx * 16, ty * 16); }
static int moving(int tx, int ty) { return tileId(SH_MOVING, tx * 16, ty * 16); }
static int green(int tx, int ty) { return tileId(SH_GREEN, tx * 16, ty * 16); }
static void r16(int s, int x, int y, int w, int h, int c) { rect(s, x * 16, y * 16, w * 16, h * 16, c); }

// ---- rooms, in 16 px tiles ----
static int g_mapTile[ISLE_H][ISLE_W];   // which tile each spot of the island is, as its first 8x8 tile
struct Pack {
    Room r; int sheet = SH_INDOOR;
    void cell(int cx, int cy, int t, int c, int l = 0) { if (!r.in(cx, cy)) return; size_t k = (size_t)cy * r.w + cx; r.L[l][k].t = (u16)t; if (c >= 0) r.col[k] = (u8)c; }
    // a 16x16 tile by its first 8x8 tile, with the collision the sheet gives it unless c says otherwise
    void put(int x, int y, int t, int c = -1, int l = 0) { int s = 0; for (int q = 0; q < SHEET_N; q++) if (t >= SHEETS[q].first) s = q; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int n = t + j * SHEETS[s].cols + i; cell(x * 2 + i, y * 2 + j, n, c < 0 ? P.tiles[n].col : c, l); } }
    void block(int x, int y, int w, int h, int t, int c = -1) { int s = 0; for (int q = 0; q < SHEET_N; q++) if (t >= SHEETS[q].first) s = q; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, t + j * 2 * SHEETS[s].cols + i * 2, c); }
    void area(int x, int y, int w, int h, int t, int c = -1) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) put(x + i, y + j, t, c); }
    // a 3x3 piece stretched to w x h
    void ring(int x, int y, int w, int h, int tx, int ty, int s, bool mid, int c = -1) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int a = i == 0 ? 0 : i == w - 1 ? 2 : 1, b = j == 0 ? 0 : j == h - 1 ? 2 : 1; if (!mid && a == 1 && b == 1) continue; put(x + i, y + j, tileId(s, (tx + a) * 16, (ty + b) * 16), c); } }
    void sign(int x, int y, const char* t) { Obj o; o.type = O_SIGN; o.x = x * 16; o.y = y * 16; o.text = t; r.objs.push_back(o); }
    void warp(int x, int y, const char* to, int tx, int ty, int dir, int dy = 0) { Obj o; o.type = O_WARP; o.x = x * 16; o.y = y * 16 + dy; o.w = 16; o.h = 12; o.room = to; o.tx = tx; o.ty = ty; o.dir = dir; r.objs.push_back(o); }
    // stands on tile x,y, or the nearest place with room for them
    void who(const char* n, int x, int y, const char* say = "", int dir = DIR_S) {
        Obj o; o.def = P.actor(n); if (o.def < 0) { printf("packs: no actor %s\n", n); return; } o.text = say; o.dir = dir; const Actor& a = P.actors[o.def]; int px = x * 16 + 8, py = y * 16 + 14, bd = 1 << 20; o.x = px; o.y = py;
        auto clear = [&](int qx, int qy) { for (int cy = (qy - a.bh) >> 3; cy <= (qy - 1) >> 3; cy++) for (int cx = (qx - a.bw / 2) >> 3; cx <= (qx + a.bw / 2 - 1) >> 3; cx++) { if (!r.in(cx, cy)) return false; int c = r.col[(size_t)cy * r.w + cx]; if (c != C_OPEN && c != C_GRASS) return false; } for (auto& b : r.objs) if (b.type == O_ACTOR && abs(b.x - qx) < (a.bw + P.actors[b.def].bw) / 2 && abs(b.y - qy) < (a.bh + P.actors[b.def].bh) / 2 + 2) return false; return true; };
        if (a.ai != AI_FLY) for (int j = -64; j <= 64; j++) for (int i = -64; i <= 64; i++) if (i * i + j * j < bd && clear(px + i, py + j)) { bd = i * i + j * j; o.x = px + i; o.y = py + j; }
        if (bd > 900 && a.ai != AI_FLY) printf("packs: %s in %s at %d,%d has no room close by\n", n, r.name.c_str(), x, y); r.objs.push_back(o); }
    void start(const char* name, int map, int x, int y, int w, int h) { r.name = name; r.map = map; r.x = x; r.y = y; r.size(w * 2, h * 2); }
    void done() { P.rooms.push_back(r); }
};

// ---- the animated creatures, people and things ----
// "boy down (2).png" is frame 2 of IsleBoyS. Whoever only looks left gets a mirrored right side
static std::string camel(const std::string& s) { std::string o; bool up = true; for (char c : s) { if (c == ' ' || c == '_') { up = true; continue; } o += up ? (char)toupper((unsigned char)c) : c; up = false; } return o; }
static void packSprites() {
    struct Src { std::string name; std::vector<Img> f; bool once = false; int delay = 8; }; std::vector<Src> all; std::map<std::string, size_t> at;
    for (auto d : { "NPCs", "Enemies", "Bosses", "Animals", "Items", "Blocks", "Effects", "Player" }) {
        std::vector<std::pair<std::pair<std::string, int>, std::string>> files;
        for (auto& f : listFiles(A8 + d, ".png")) {
            if (f[0] == '_') continue; std::string n = f.substr(0, f.size() - 4); int k = 0; size_t q = n.find(" (");
            if (q != std::string::npos) { k = atoi(n.c_str() + q + 2); n = n.substr(0, q); } else { q = n.find_last_of('_'); if (q != std::string::npos && q + 1 < n.size() && isdigit((unsigned char)n[q + 1])) { k = atoi(n.c_str() + q + 1); n = n.substr(0, q); } }
            if (n.compare(0, 10, "man b left") == 0) n = "man blue left"; files.push_back({ { n, k }, f });
        }
        std::sort(files.begin(), files.end());
        for (auto& e : files) {
            std::string n = camel(e.first.first); static const char* DN[4][2] = { { "Down", "S" }, { "Up", "N" }, { "Right", "E" }, { "Left", "W" } };
            for (auto& w : DN) { size_t l = strlen(w[0]); if (n.size() > l && n.compare(n.size() - l, l, w[0]) == 0) n = n.substr(0, n.size() - l) + w[1]; }
            n = std::string("Isle") + (std::string(d) == "Items" ? "Item" : std::string(d) == "Effects" ? "Fx" : "") + n; Img im; if (!loadPNG(A8 + d + "\\" + e.second, im)) continue;
            if (!at.count(n)) { at[n] = all.size(); Src s; s.name = n; s.once = n.find("FxExplosion") != std::string::npos || n.find("FxPow") != std::string::npos; s.delay = std::string(d) == "Bosses" ? 12 : s.once ? 5 : 9; all.push_back(s); }
            Src& s = all[at[n]]; if (s.f.empty() || (s.f[0].w == im.w && s.f[0].h == im.h)) s.f.push_back(im);
        }
    }
    for (size_t i = 0, n = all.size(); i < n; i++) if (all[i].name.back() == 'W') { std::string e = all[i].name; e.back() = 'E'; if (at.count(e)) continue; Src s = all[i]; s.name = e; for (auto& im : s.f) { Img m = im; for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) m.set(x, y, im.at(im.w - 1 - x, y)); im = m; } at[e] = all.size(); all.push_back(s); }
    // the clown of the Game Boy set: down, up, side, two steps each
    { Img c; if (loadPNG(GBA + "sprites\\characters\\clown_01.png", c)) for (int d = 0; d < 4; d++) { Src s; s.name = std::string("Clown") + "SNEW"[d]; s.delay = 10; for (int f = 0; f < 2; f++) { Img m; m.make(16, 16); for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) m.set(x, y, c.at((d < 2 ? d * 2 + f : 4 + f) * 16 + (d == 3 ? 15 - x : x), y));
        std::vector<int> q; for (int i = 0; i < 16; i++) for (int k : { i, 240 + i, i * 16, i * 16 + 15 }) q.push_back(k); u32 bg = m.at(0, 0);   // its light backdrop goes, from the edges in
        while (!q.empty()) { int k = q.back(); q.pop_back(); if (m.px[k] == CLEAR || m.px[k] != bg) continue; m.px[k] = CLEAR; if (k % 16) q.push_back(k - 1); if (k % 16 < 15) q.push_back(k + 1); if (k > 15) q.push_back(k - 16); if (k < 240) q.push_back(k + 16); }
        s.f.push_back(m); } all.push_back(s); } }
    std::vector<const Img*> ims; for (auto& s : all) for (auto& f : s.f) ims.push_back(&f); size_t p0 = P.pals.size(); auto pals = makePals(ims, "sprISLE THINGS");
    for (auto& s : all) {
        Sprite q; q.name = s.name; q.fw = (s.f[0].w + 7) / 8; q.fh = (s.f[0].h + 7) / 8; q.ox = s.f[0].w / 2; q.oy = s.f[0].h; q.frames = (int)s.f.size(); q.loop = !s.once; q.delay = s.delay; q.cells.resize((size_t)q.fw * q.fh * q.frames);
        for (int f = 0; f < q.frames; f++) for (int y = 0; y < q.fh; y++) for (int x = 0; x < q.fw; x++) { SCell& c = q.at(f, x, y); convert(s.f[f], x * 8, y * 8, pals, c.px, c.pal); }
        P.sprites.push_back(q);
    }
    printf("packs: %d sprites, %d palettes for them\n", (int)all.size(), (int)(P.pals.size() - p0));
}
// S N E W where they exist, whatever there is where not
static void being(const char* name, int kind, int ai, const std::string& base, float speed, int hp = 1, int dmg = 0, int bw = 12, int bh = 10) {
    Actor a; a.name = name; a.kind = kind; a.ai = ai; a.speed = speed; a.hp = hp; a.dmg = dmg; a.bw = bw; a.bh = bh; const char* D = "SNEW"; std::string any;
    for (int d = 0; d < 4; d++) { a.spr[d] = "Isle" + base + D[d]; if (P.sprite(a.spr[d]) < 0) a.spr[d].clear(); else if (any.empty()) any = a.spr[d]; }
    if (any.empty() && P.sprite("Isle" + base) >= 0) any = "Isle" + base; if (any.empty()) { printf("packs: %s has no sprite %s\n", name, base.c_str()); return; }
    if (a.spr[DIR_S].empty()) a.spr[DIR_S] = any; if (a.spr[DIR_N].empty()) a.spr[DIR_N] = a.spr[DIR_E].empty() ? any : a.spr[DIR_E]; for (auto& s : a.spr) if (s.empty()) s = any;
    P.actors.push_back(a);
}
static void packActors() {
    const int N = K_NPC, E = K_ENEMY;
    for (auto n : { "Allison", "Blonde", "Boy", "Cutie", "Dadio", "Daniel", "Lass", "Man", "ManBlue", "Mother", "Smarty", "Spiky", "Teen", "Woman", "LittleGirl", "GreenMan" }) { std::string u; for (const char* c = n; *c; c++) { if (c != n && isupper((unsigned char)*c)) u += ' '; u += (char)toupper((unsigned char)*c); } being(("ISLE " + u).c_str(), N, AI_WANDER, n, .4f); }
    for (auto n : { "Chef", "Fighter", "Grandma", "Monk", "Moustache", "Nocturne", "OldLady", "Prince", "Santa", "Warden", "GuardB", "GuardG", "GuardP", "GuardR", "GuardW", "GuardY" }) { std::string u; for (const char* c = n; *c; c++) { if (c != n && isupper((unsigned char)*c)) u += ' '; u += (char)toupper((unsigned char)*c); } being(("ISLE " + u).c_str(), N, AI_FACE, n, 0); }
    being("ISLE GOD", N, AI_STILL, "God", 0); being("QUEEN", N, AI_STILL, "QueenBeeHumanForm", 0, 1, 0, 14, 10); being("CACTUS LADY", N, AI_STILL, "CactusHumanForm", 0); being("CATFISH MAN", N, AI_STILL, "CatfishHumanForm", 0); being("PHOENIX MAN", N, AI_STILL, "PhoenixHumanForm", 0); being("TWINS", N, AI_STILL, "TwinsHumanForm", 0);
    being("ALPACA", N, AI_WANDER, "AlpacaWalking", .3f, 1, 0, 30, 12); being("HUNGRY ALPACA", N, AI_STILL, "AlpacaEating", 0, 1, 0, 30, 12); being("AXOLOTL", N, AI_WANDER, "Axolotl", .3f); being("COATI", N, AI_WANDER, "Coati", .5f); being("BUTTERFLY", N, AI_FLY, "Butterfly", .4f, 1, 0, 8, 8);
    being("BROWN RABBIT", N, AI_WANDER, "Rabbit", .7f); being("UKE RABBIT", N, AI_STILL, "RabbitUke", 0); being("PIGEON", N, AI_STILL, "PigeonLooking", 0); being("PIPER PIGEON", N, AI_STILL, "PigeonBagpipes", 0); being("BALLOON PIGEON", N, AI_STILL, "PigeonBalloon", 0); being("FISHING PIGEON", N, AI_STILL, "PigeonFishing", 0, 1, 0, 28, 10); being("RED ROBIN", N, AI_STILL, "RobinRed", 0); being("BROWN ROBIN", N, AI_STILL, "RobinBrown", 0); being("PIGEON RIDER", N, AI_STILL, "PigeonRidingAlpaca", 0, 1, 0, 30, 12);
    being("GREEN SLIME", E, AI_HOP, "SlimeGreen", 1, 1, 2, 12, 8); being("FIRE SLIME", E, AI_HOP, "SlimeFire", 1.2f, 2, 3, 12, 8); being("SLIME BLOB", E, AI_WANDER, "SlimeBlob", .3f, 1, 1, 12, 8); being("KING SLIME", E, AI_HOP, "SlimeKing", 1.6f, 8, 4, 14, 12); being("BALLOON SLIME", E, AI_FLY, "SlimeBalloon", .5f, 1, 2, 10, 10);
    being("BATSEYE", E, AI_FLY, "Batseye", .8f, 1, 2, 10, 8); being("BEETLE", E, AI_WANDER, "BeetleWalk", .5f, 2, 2); being("BLUE SPIDER", E, AI_HOP, "SpiderBlue", 1.2f, 1, 2, 12, 8); being("RED SPIDER", E, AI_HOP, "SpiderRed", 1.5f, 2, 2, 12, 8); being("PURPLE SPIDER", E, AI_CHASE, "SpiderPurple", .7f, 2, 2, 12, 8);
    being("GOLEM", E, AI_CHASE, "Golem", .35f, 7, 4, 14, 12); being("SKELETON", E, AI_CHASE, "Skeleton", .5f, 2, 2); being("SKELLY KNIGHT", E, AI_CHASE, "SkellyKnight", .7f, 4, 3); being("SKELLY DANCER", E, AI_WANDER, "SkellyDancer", 1.1f, 2, 2); being("SKULLBLADE", E, AI_FLY, "Skullblade", 1, 2, 3, 10, 10);
    being("LAND SHARK", E, AI_CHASE, "LandShark", .8f, 3, 3); being("PEASHOOTER", E, AI_WANDER, "Peashooter", .4f, 2, 2); being("PHANTOM", E, AI_CHASE, "Phantom", .6f, 3, 3); being("PIRATE", E, AI_CHASE, "Pirates", .7f, 3, 3); being("THIEF", E, AI_WANDER, "ThiefWalk", 1, 2, 2); being("COLOR BEE", E, AI_FLY, "ColorBee", .9f, 1, 2, 10, 8);
    being("BOMBO", E, AI_CHASE, "Bombo", .6f, 2, 3); being("SANDWORM", E, AI_STILL, "Sandworm", 0, 3, 3); being("SHIELDER", E, AI_CHASE, "Shielder", .5f, 5, 3); being("BIG BOULDER", E, AI_WANDER, "BigBoulder", .9f, 3, 3, 14, 12);
    being("CACTUS BOSS", E, AI_CHASE, "CactusSpinning", .6f, 16, 4, 26, 16); being("PHOENIX", E, AI_FLY, "PhoenixIdle", 1, 14, 4, 22, 16); being("QUEEN BEE", E, AI_FLY, "QueenBeeHappy", .9f, 14, 4, 20, 16); being("ORANGE TWIN", E, AI_CHASE, "TwinYellow", .7f, 9, 3, 20, 16); being("PINK TWIN", E, AI_CHASE, "TwinPink", .8f, 9, 3, 20, 16); being("CATFISH", E, AI_STILL, "CatfishIdle", 0, 16, 4, 52, 12);
    being("HONEYCOMB", K_ITEM, AI_STILL, "ItemHoneycomb", 0, 1, 4, 10, 10); being("RED POTION", K_ITEM, AI_STILL, "ItemPotionRed", 0, 1, 12, 10, 10);
    for (auto n : { "Boomerang", "Camera", "Club", "Feather", "GhostKey", "Helmet", "Talisman", "Ukulele", "Wand", "Whistle", "PotionGreen", "PotionYellow", "Balloon", "Water", "Key" }) { std::string u; for (const char* c = n; *c; c++) { if (c != n && isupper((unsigned char)*c)) u += ' '; u += (char)toupper((unsigned char)*c); } being((u + " EXHIBIT").c_str(), K_PROP, AI_STILL, std::string("Item") + n, 0, 1, 0, 14, 12); }
    being("OBELISK", K_PROP, AI_STILL, "Obelisk", 0, 1, 0, 14, 12); being("TALL FLAME", K_PROP, AI_STILL, "PhoenixFlame", 0, 1, 0, 10, 8); being("WHIRLPOOL", K_PROP, AI_STILL, "Whirlpool", 0, 1, 0, 14, 12);
    { Actor a; a.name = "CLOWN"; a.kind = K_NPC; a.ai = AI_WANDER; a.speed = .5f; for (int d = 0; d < 4; d++) a.spr[d] = std::string("Clown") + "SNEW"[d]; P.actors.push_back(a); }
}

// ---- tiles ----
static Img g_map;   // the pack's sample map, in the tile sheet's colors
static bool packSheets() {
    Img over, in, mov, map, gb, ex, it; if (!loadPNG(A8 + "Tiles\\Overworld\\_overworld_tiles.png", over) || !loadPNG(A8 + "Tiles\\Indoors\\_indoor_tiles.png", in) || !loadPNG(A8 + "Tiles\\Animated\\_moving_tiles.png", mov) || !loadPNG(A8 + "HD Art\\sample map.png", map) || !loadPNG(GBA + "background_tilesets\\gameboy_outdoor_assets_v1.2.png", gb) || !loadPNG(RPGF + "RPG_exterior.png", ex) || !loadPNG(RPGF + "RPG_interior.png", it)) return false;
    for (int s = SH_ISLE; s < SHEET_N; s++) g_sheet[s].make(SHEETS[s].cols * 8, SHEETS[s].rows * 8);
    Img to = tight(over), ti = tight(in), tm = tight(mov); g_sheet[SH_ISLE].blit(to, 0, 0, to.w, to.h, 0, 0); g_sheet[SH_INDOOR].blit(ti, 0, 0, ti.w, ti.h, 0, 0); g_sheet[SH_MOVING].blit(tm, 0, 0, tm.w, tm.h, 0, 0);
    // two rows more on ISLE: bushes with what is left of them when cut, the blocks, then whatever the map has that the sheet doesn't
    Img& S = g_sheet[SH_ISLE]; S.blit(to, 7 * 16, 2 * 16, 16, 16, 0, 288); S.blit(to, 3 * 16, 2 * 16, 16, 16, 16, 288); S.blit(to, 7 * 16, 5 * 16, 16, 16, 32, 288); S.blit(to, 3 * 16, 5 * 16, 16, 16, 48, 288);
    { int k = 4; for (auto f : { "block_breakable", "music_stone", "switch_green", "switch_red", "teleporter" }) { Img m; if (loadPNG(A8 + "Blocks\\" + f + ".png", m)) { for (int i = 0; i < 256; i++) S.set(k * 16 + i % 16, 288 + i / 16, 0xFFFF8B); S.blit(m, 0, 0, 16, 16, k * 16, 288); } k++; } }
    // the sample map: 100 x 56 tiles, its first and last row one pixel short, its colors a shade off
    std::set<u32> cs, ci; addColors(to, cs); addColors(ti, ci); { std::set<u32> used; addColors(map, used); std::map<u32, u32> m; for (u32 c : used) { u32 b = 0; int bd = 1 << 30; for (u32 q : cs) if (dist(q, c) < bd) { bd = dist(q, c); b = q; } if (bd > 1200) for (u32 q : ci) if (dist(q, c) < bd) { bd = dist(q, c); b = q; } m[c] = b; } for (u32& p : map.px) if (p != CLEAR) p = m[p]; } g_map.make(ISLE_W * 16, ISLE_H * 16); g_map.blit(map, 0, 0, map.w, map.h, 0, 1);
    struct T { Key k; int id; }; std::vector<T> all; auto add = [&](int s, const Img& im, int y0) { for (int y = y0; y < im.h; y += 16) for (int x = 0; x < im.w; x += 16) { Key k = key16(im, x, y); bool any = false; for (u32 c : k) any |= c != CLEAR; if (any) all.push_back({ k, tileId(s, x, y) }); } };
    add(SH_MOVING, tm, 96); add(SH_ISLE, to, 0); add(SH_INDOOR, ti, 0); int odd = 9; std::map<Key, int> memo;
    for (int y = 0; y < ISLE_H; y++) for (int x = 0; x < ISLE_W; x++) {
        Key k = key16(g_map, x * 16, y * 16); auto f = memo.find(k); if (f != memo.end()) { g_mapTile[y][x] = f->second; continue; }
        int best = 999, id = 0; for (auto& t : all) { int d = 0; for (int i = 0; i < 256 && d < best; i++) d += k[i] != CLEAR && k[i] != t.k[i]; if (d < best) { best = d; id = t.id; } }
        if (best > 3) { if (odd >= 44) { printf("packs: too many odd tiles\n"); return false; } int ox = odd % 22 * 16, oy = 288 + odd / 22 * 16; for (int i = 0; i < 256; i++) S.set(ox + i % 16, oy + i / 16, k[i] == CLEAR ? k[(i + 16) % 256] : k[i]); int like = id; id = tileId(SH_ISLE, ox, oy); all.push_back({ k, id }); odd++; printf("packs: odd tile %d at %d,%d of the map, %d px from tile %d\n", id, x, y, best, like); }
        memo[k] = id; g_mapTile[y][x] = id;
    }
    // GREEN: the outdoor set, then the exterior, then the interior, then what their example maps add
    Img& G4 = g_sheet[SH_GREEN]; std::set<u32> gc; addColors(ex, gc); recolor(it, gc); recolor(gb, gc); G4.blit(gb, 0, 0, 240, 224, 0, 0); G4.blit(ex, 0, 0, ex.w, ex.h, 0, 224); G4.blit(it, 0, 0, it.w, it.h, 0, 360);
    return true;
}
static Img g_exMap, g_inMap; static std::map<Key, int> g_greenPool; static int g_inFrom = 0;   // the first cell only the indoor map has
static void greenMaps() {
    loadPNG(RPGF + "RPG_exterior_example.png", g_exMap); loadPNG(RPGF + "RPG_interior _example.png", g_inMap); Img& S = g_sheet[SH_GREEN]; std::set<u32> gc; addColors(S, gc); recolor(g_exMap, gc); recolor(g_inMap, gc);
    for (int y = 224; y < 464; y += 8) for (int x = 0; x < 240; x += 8) g_greenPool.emplace(keyOf(S, x, y), tileId(SH_GREEN, x, y));
    int n = 58 * 30; for (auto im : { &g_exMap, &g_inMap }) for (int y = 0; y + 8 <= im->h; y += 8) for (int x = 0; x + 8 <= im->w; x += 8) { if (im == &g_inMap && !x && !y) g_inFrom = n; Key k = keyOf(*im, x, y); if (g_greenPool.count(k)) continue; if (n >= 80 * 30) { printf("packs: GREEN is full\n"); return; } int px = n % 30 * 8, py = n / 30 * 8; for (int i = 0; i < 64; i++) S.set(px + i % 8, py + i / 8, k[i]); g_greenPool[k] = tileId(SH_GREEN, px, py); n++; }
    // the loose rocks, plants and signs on the last rows, on the set's grass
    int px = 0, py = 640, row = 0; for (auto f : { "rocks\\boulder_01", "rocks\\boulder_02", "plants\\bush_01", "plants\\dead_tree_01", "plants\\dead_tree_02", "plants\\dead_tree_03", "signs\\signpost_01", "signs\\sign_01", "objects\\cylinder_01" }) { Img m; if (!loadPNG(GBA + "sprites\\" + f + ".png", m)) continue; recolor(m, gc); if (px + m.w > 240) { px = 0; py += row; row = 0; } S.blit(m, 0, 0, m.w, m.h, px, py); printf("packs: %s at %d,%d on GREEN\n", f, px, py); px += (m.w + 15) & ~15; row = std::max(row, (m.h + 15) & ~15); }
    // the teleporter in green, on light ground and on grass
    { Img m; if (loadPNG(A8 + "Blocks\\teleporter.png", m)) { std::vector<u32> by(gc.begin(), gc.end()); std::sort(by.begin(), by.end(), [](u32 a, u32 b) { return lum(a) > lum(b); }); for (int k = 0; k < 2; k++) for (int i = 0; i < 256; i++) { u32 c = m.at(i % 16, i / 16); S.set(160 + k * 16 + i % 16, 688 + i / 16, c == CLEAR ? by[k] : by[std::min((int)by.size() - 1, 3 - std::min(3, lum(c) * 4 / 2551))]); } } }
    printf("packs: GREEN uses %d of 80 rows, then the loose things\n", (n + 29) / 30);
}
static double part(int s, int px, int py, u32 c) { int n = 0; for (int i = 0; i < 64; i++) n += g_sheet[s].at(px + i % 8, py + i / 8) == c; return n / 64.0; }
static void packCollisions() {
    const int S = C_SOLID, O = C_OPEN, I_ = SH_ISLE, N = SH_INDOOR;
    r16(I_, 0, 0, 22, 20, O); r16(I_, 5, 0, 3, 6, S); r16(I_, 13, 0, 9, 9, S); r16(I_, 11, 5, 4, 1, S); r16(I_, 14, 4, 1, 2, S); r16(I_, 13, 4, 1, 1, O); r16(I_, 19, 2, 1, 4, O); r16(I_, 11, 6, 4, 3, O);
    r16(I_, 2, 6, 1, 1, S); r16(I_, 3, 6, 2, 3, S); r16(I_, 7, 7, 1, 2, S); r16(I_, 8, 8, 1, 1, S); r16(I_, 0, 9, 9, 4, S); r16(I_, 6, 12, 3, 2, O); r16(I_, 0, 12, 3, 1, O); r16(I_, 0, 13, 1, 1, O); r16(I_, 1, 13, 3, 2, S); r16(I_, 7, 14, 2, 1, S);
    for (int k = 3; k <= 6; k += 3) rect(I_, k * 16 + 8, 9 * 16 + 8, 32, 32, O); r16(I_, 1, 10, 1, 1, C_STAIRS); r16(I_, 4, 10, 1, 1, C_STAIRS); r16(I_, 7, 10, 1, 1, C_STAIRS);
    r16(I_, 13, 8, 5, 4, S); r16(I_, 13, 11, 2, 1, S); r16(I_, 18, 9, 3, 2, O); r16(I_, 18, 11, 3, 1, S); r16(I_, 14, 12, 3, 4, S); r16(I_, 19, 12, 2, 2, S); r16(I_, 17, 13, 3, 3, S); r16(I_, 14, 16, 5, 2, S); r16(I_, 13, 9, 2, 3, S); r16(I_, 11, 8, 3, 1, O);
    r16(I_, 15, 13, 1, 1, O); r16(I_, 15, 15, 1, 1, O); r16(I_, 16, 17, 1, 1, O);
    r16(I_, 0, 18, 1, 1, C_BUSH); r16(I_, 2, 18, 1, 1, C_BUSH); r16(I_, 4, 18, 2, 1, S);
    r16(N, 0, 0, 17, 21, O); r16(N, 8, 0, 1, 2, S); r16(N, 0, 3, 8, 3, S); r16(N, 8, 3, 1, 3, S); r16(N, 0, 9, 11, 3, S); r16(N, 13, 9, 3, 3, S); r16(N, 11, 9, 2, 2, S); r16(N, 2, 12, 3, 3, S); r16(N, 0, 15, 10, 3, S); r16(N, 10, 15, 3, 3, S); r16(N, 6, 18, 6, 3, S); r16(N, 13, 12, 3, 8, S); r16(N, 13, 20, 3, 1, S);
    r16(N, 9, 0, 3, 3, S); r16(N, 9, 1, 1, 2, O); r16(N, 12, 0, 5, 3, S); r16(N, 16, 2, 1, 2, S); r16(N, 10, 3, 2, 1, S); r16(N, 9, 4, 4, 1, S); r16(N, 9, 5, 2, 1, S); r16(N, 15, 5, 2, 1, S); r16(N, 16, 6, 1, 4, S); r16(N, 15, 7, 1, 2, S); r16(N, 11, 5, 4, 1, O);
    for (auto& q : { std::pair<int, int>(1, 4), { 1, 10 }, { 1, 16 }, { 6, 16 }, { 13, 1 }, { 9, 10 }, { 7, 19 }, { 12, 19 }, { 12, 20 } }) r16(N, q.first, q.second, 1, 1, O);
    r16(SH_MOVING, 0, 0, 8, 10, O);
    for (int s = SH_ISLE; s <= SH_MOVING; s++) for (int y = 0; y < SHEETS[s].rows * 8; y += 8) for (int x = 0; x < SHEETS[s].cols * 8; x += 8) { Tile& t = P.tiles[tileId(s, x, y)]; if (t.col == O && part(s, x, y, WATER) > .5) t.col = C_WATER; }
    for (int s = SH_ISLE; s <= SH_INDOOR; s++) { auto pits = [&](int x, int y, int w, int h) { for (int yy = y * 16; yy < (y + h) * 16; yy += 8) for (int xx = x * 16; xx < (x + w) * 16; xx += 8) P.tiles[tileId(s, xx, yy)].col = part(s, xx, yy, 0) > .55 ? C_PIT : O; }; if (s == SH_ISLE) { pits(9, 9, 4, 9); pits(13, 9, 1, 2); pits(13, 12, 1, 4); r16(s, 13, 11, 1, 1, S); } else { pits(2, 0, 6, 3); pits(2, 6, 6, 3); pits(10, 6, 5, 3); pits(7, 12, 5, 3); pits(0, 18, 6, 3); } }
    // green: what is mostly the lightest color is ground
    for (int y = 0; y < SHEETS[SH_GREEN].rows * 8; y += 8) for (int x = 0; x < 240; x += 8) { int lo = 0, dk = 0; for (int i = 0; i < 64; i++) { u32 c = g_sheet[SH_GREEN].at(x + i % 8, y + i / 8); if (c == CLEAR) { lo++; continue; } int l = lum(c); lo += l > 1900; dk += l < 1000; } P.tiles[tileId(SH_GREEN, x, y)].col = (u8)(y < 224 ? (dk > 12 ? S : O) : lo >= 28 ? O : S); }
    r16(SH_GREEN, 5, 2, 5, 3, O); r16(SH_GREEN, 12, 2, 1, 4, O); r16(SH_GREEN, 7, 5, 3, 1, O); r16(SH_GREEN, 6, 7, 2, 2, O); r16(SH_GREEN, 10, 10, 2, 2, C_WATER);
    for (int y = 0; y < 64; y += 8) for (int x = 208; x < 240; x += 8) { double b = blackPart(g_sheet[SH_GREEN], x, y); P.tiles[tileId(SH_GREEN, x, y)].col = (u8)(b > .5 ? C_PIT : O); }
}

#include "packs_world.h"
#include "packs_more.h"
#include "packs_four.h"
#include "world_map.h"
#include "beauty.h"

// all of it; false when the packs aren't there
static bool bakePacks() {
    while (P.pals.size() < (size_t)PACK_PAL) { Pal f; f.name = "FREE"; f.c[0] = 0xF8F8F8; f.c[1] = 0xA8A8A8; f.c[2] = 0x585858; P.pals.push_back(f); }
    auto keepA = P.actors; auto keepR = P.rooms; auto keepN = P.anims; P.actors.clear(); P.rooms.clear(); P.anims.clear(); bool ok = packSheets();
    if (ok) {
        greenMaps(); static const char* N[4] = { "ISLE", "INDOOR", "MOVING", "GREEN" }; for (int s = 0; s < 4; s++) bakeSheet(SH_ISLE + s, N[s]); packCollisions(); printf("packs: %d palettes with their tiles\n", (int)P.pals.size()); packSprites(); packActors();
        P.anims.push_back({ moving(0, 0), 2, 2, 4, 2, 24 }); P.anims.push_back({ moving(0, 1), 2, 2, 4, 2, 16 }); P.anims.push_back({ moving(0, 2), 2, 2, 4, 2, 16 }); P.anims.push_back({ moving(0, 3), 2, 2, 4, 2, 24 }); P.anims.push_back({ moving(0, 4), 2, 4, 8, 2, 14 });
        for (int k = 0; k < 7; k++) P.anims.push_back({ moving(k & 1 ? 4 : 0, 6 + k / 2), 2, 2, 4, 2, 18 });
        packRooms(); if (moreRooms()) fourRooms(); paintSheets(); for (int s : PAINTED) if (g_col[s].w) g_sheet[s] = g_col[s];
        worldMap(); if (!beautyPass(WORLD)) return false;
    } else { printf("packs: 8bitadventure, RPG_fantasy_tilesets and gb_assets aren't in assets\\, so the island is left out\n"); if (!beautyPass(WORLD)) return false; }
    std::string t = ok ? saveText(P) : ""; FILE* f = fopen("src\\packs.inc", "wb"); if (!f) return false; t += '\n'; for (size_t i = 0; i < t.size(); i++) { fprintf(f, "%d,", (u8)t[i]); if (i % 40 == 39) fputc('\n', f); } fclose(f);
    printf("packs: %d rooms, %d actors, %d KB, %d palettes in all\n", (int)P.rooms.size(), (int)P.actors.size(), (int)t.size() / 1024, (int)P.pals.size()); P.actors = keepA; P.rooms = keepR; P.anims = keepN; return true;
}
