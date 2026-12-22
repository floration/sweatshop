#pragma once
// The dev map on map 99: a big field with a bit of everything, where the game starts, then one test room per item in
// the bag and per weapon, side by side to the east of it. Rooms that are missing get made here;
// ones that exist are left alone, so changes from the editor stay.
static int field(int px, int py) { return 1 + (py / 8) * SHEETS[0].cols + px / 8; }   // a FIELD tile by its place on the sheet
struct DevRoom {   // everything here is in 16 px tiles, 16 x 8 to a screen
    Room r;
    void cell(int cx, int cy, int t, int c) { if (!r.in(cx, cy)) return; size_t k = (size_t)cy * r.w + cx; r.L[0][k].t = (u16)t; r.col[k] = (u8)c; }
    void block(int x, int y, int px, int py, int c) { for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) cell(x * 2 + i, y * 2 + j, field(px + i * 8, py + j * 8), c); }
    void pit(int x, int y, int w, int h) { for (int j = 0; j < h * 2; j++) for (int i = 0; i < w * 2; i++) cell(x * 2 + i, y * 2 + j, PIT_TILES, C_PIT); }
    void pond(int x, int y, int w, int h) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) block(x + i, y + j, i == 0 ? 240 : i == w - 1 ? 272 : 256, j == 0 ? 240 : j == h - 1 ? 272 : 256, C_WATER); }
    void grass(int x, int y) { block(x, y, 112, 104, C_OPEN); }
    void sign(int x, int y, const char* t) { block(x, y, 240, 176, C_SOLID); Obj o; o.type = O_SIGN; o.x = x * 16; o.y = y * 16; o.text = t; r.objs.push_back(o); }
    void ruby(int x, int y) { Obj o; o.def = P.actor("RUBY"); if (o.def < 0) return; o.x = x * 16 + 8; o.y = y * 16 + 14; r.objs.push_back(o); }
    // grass, trees along the top and bottom, boulders down the sides with a way through low down
    void shell(const std::string& name, int wide = 16, int high = 8) {
        r.name = name; r.map = DEV_MAP; r.size(wide * 2, high * 2); static const int T[2][4] = { { 1423, 1424, 1425, 1426 }, { 1523, 1322, 1323, 1526 } };
        for (int y = 0; y < high; y++) for (int x = 0; x < wide; x++) grass(x, y);
        for (int x = 0; x < r.w; x++) for (int y = 0; y < 2; y++) { cell(x, y, T[y][x & 3], C_SOLID); cell(x, r.h - 2 + y, T[y][x & 3], C_SOLID); }
        for (int y = 1; y < high - 3; y++) { block(0, y, 304, 144, C_SOLID); block(wide - 1, y, 304, 144, C_SOLID); }
    }
    void rock(int x, int y) { block(x, y, 304, 144, C_SOLID); }
    // a piece of a sheet as it is, w x h tiles
    void piece(int x, int y, int w, int h, int px, int py, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) block(x + i, y + j, px + i * 16, py + j * 16, c); }
    void actor(const char* n, int x, int y, const char* say = "") { Obj o; o.def = P.actor(n); if (o.def < 0) return; o.x = x * 16 + 8; o.y = y * 16 + 14; o.text = say; r.objs.push_back(o); }
    // from the ICE sheet, over what is there, its snow cut out
    void frost(int x, int y, int px, int py, int c) { for (int k = 0; k < 4; k++) { int cx = x * 2 + (k & 1), cy = y * 2 + (k >> 1); if (!r.in(cx, cy)) continue; size_t q = (size_t)cy * r.w + cx; Cell& e = r.L[1][q]; e.t = (u16)(SHEETS[1].first + (py / 8 + (k >> 1)) * SHEETS[1].cols + px / 8 + (k & 1)); e.fl = F_KEY; r.col[q] = (u8)c; } }
    void ice(int x, int y, int w, int h) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) frost(x + i, y + j, i == 0 ? 160 : i == w - 1 ? 192 : 176, j == 0 ? 0 : j == h - 1 ? 32 : 16, C_ICE); }
    // one tile of ground in the middle of ice
    void iceHole(int x, int y) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) frost(x + i, y + j, 224 + i * 16, 16 + j * 16, C_ICE); for (int k = 0; k < 4; k++) { size_t q = (size_t)(y * 2 + (k >> 1)) * r.w + x * 2 + (k & 1); r.L[1][q] = Cell(); r.col[q] = C_OPEN; } }
    // a rock standing on ice: the ice goes underneath
    void iceRock(int x, int y) { for (int k = 0; k < 4; k++) { size_t q = (size_t)(y * 2 + (k >> 1)) * r.w + x * 2 + (k & 1); r.L[0][q] = r.L[1][q]; } frost(x, y, 224, 128, C_SOLID); }
    // raised ground with a ledge on every side, w x h tiles with its rim
    void plateau(int x, int y, int w, int h) {
        for (int i = 1; i < w - 1; i++) { block(x + i, y, 112, 0, C_LEDGE_N); block(x + i, y + h - 1, 112, 80, C_LEDGE_S); for (int k = 0; k < 2; k++) cell((x + i) * 2 + k, (y + h - 1) * 2 - 1, field(112 + k * 8, 56), C_OPEN); }
        for (int j = 1; j < h - 1; j++) { block(x, y + j, 80, 32, C_LEDGE_W); block(x + w - 1, y + j, 144, 32, C_LEDGE_E); }
        block(x, y, 80, 0, C_LEDGE_N); block(x + w - 1, y, 144, 0, C_LEDGE_N); block(x, y + h - 1, 80, 80, C_LEDGE_S); block(x + w - 1, y + h - 1, 144, 80, C_LEDGE_S);
    }
    // pit edges depend on what is next to them
    void finish() {
        auto pit = [&](int x, int y) { return !r.in(x, y) || r.col[(size_t)y * r.w + x] == C_PIT; };
        for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) if (r.col[(size_t)y * r.w + x] == C_PIT) r.L[0][(size_t)y * r.w + x].t = (u16)(PIT_TILES + !pit(x, y - 1) + !pit(x, y + 1) * 2 + !pit(x + 1, y) * 4 + !pit(x - 1, y) * 8);
    }
};
// three tiles of hole or water with a rock under the middle one: hop off diagonally, onto the ground beside the rock
static void rockSpot(DevRoom& d, int x, int y, bool water) {
    if (water) d.pond(x, y, 3, 1); else d.pit(x, y, 3, 1); d.block(x + 1, y + 1, 304, 144, C_SOLID); for (int i = 0; i < 3; i++) d.block(x + i, y + 2, 304, 144, C_SOLID);
}
static void plankRoom(DevRoom& d) {
    rockSpot(d, 21, 2, false);
    d.sign(2, 4, "PLANK. Equip it and walk at a hole: it lies down on the first tile and stays there. One tile wide and you're across. The big holes need more than a plank.");
    d.pit(4, 1, 1, 4);                               // across, west to east
    d.pit(6, 2, 1, 1); d.pit(6, 4, 1, 1);            // single holes, any way
    d.pit(15, 1, 1, 2); d.pit(16, 2, 3, 1);          // a corner that only the plank gets into
    d.pit(12, 4, 2, 2);                              // the plank covers half: jump the rest
    d.pit(8, 3, 3, 3);                               // too wide even for that
    d.ruby(16, 1); d.ruby(18, 1);
}
static void shoesRoom(DevRoom& d) {
    d.sign(2, 4, "HOP SHOES. Press the slot's button to jump 1.5 tiles: over holes, up the ledge, and over a rock or a sign like this one. Jump at a rock from too far off and you bounce back. Mind what's behind you.");
    d.pit(4, 1, 5, 3); d.grass(5, 2); d.grass(7, 2); // islands
    d.pit(4, 5, 5, 1);                               // north to south
    d.block(12, 6, 304, 144, C_SOLID);               // to hop over, or bounce off from too far away
    d.block(6, 6, 304, 144, C_SOLID);                // and this one bounces you into the trench
    // a ledge with a west side and a south side
    for (int y = 1; y < 4; y++) d.block(10, y, 80, 32, C_LEDGE_W);
    for (int x = 11; x < 15; x++) { d.block(x, 4, 112, 80, C_LEDGE_S); for (int i = 0; i < 2; i++) d.cell(x * 2 + i, 7, field(112 + i * 8, 56), C_OPEN); }
    d.block(10, 4, 80, 80, C_LEDGE_S); d.ruby(12, 3); d.ruby(13, 3);
}
static void raftRoom(DevRoom& d) {
    rockSpot(d, 21, 2, true);
    d.sign(2, 4, "RAFT. Equip it and walk up to the water. Step all the way on and it sails off the way you were looking, until it hits the shore. Mind the edge.");
    d.pond(4, 2, 8, 3);                              // a long ride, west to east
    d.pond(14, 2, 4, 4);                             // and north to south
}
static void cloudRoom(DevRoom& d) {
    d.sign(2, 4, "CLOUD. Press its button on the ground and you float for a second, over holes and water. Hop near the end to get further. No plank or raft till you're down.");
    d.pit(4, 1, 4, 4);                               // one second is enough
    d.pit(10, 1, 6, 2);                              // a hop on top of it
    d.pond(11, 4, 4, 2);
    d.pit(17, 1, 1, 4);                              // a plank would do here, but not from the cloud
}
static void wingsRoom(DevRoom& d) {
    d.sign(2, 4, "WATER WINGS. Wear them and you can swim. Without them you drown: you come back where you left the land, and it hurts twice as much as falling in a hole.");
    d.pond(4, 2, 6, 3); d.pond(12, 1, 6, 4); d.ruby(6, 3); d.ruby(7, 3); d.ruby(15, 2);
}
static void ballRoom(DevRoom& d) {
    d.sign(2, 4, "BALL. Pick it on the bag's weapon page. Walk one way and shoot another: the ball drifts along with you. It flies over holes and water. Walls stop it.");
    for (int y = 1; y < 5; y++) d.block(4, y, 272, 0, C_BUSH);           // to mow down
    d.pit(6, 1, 6, 4); for (int y = 2; y < 4; y++) for (int x = 7; x < 11; x++) d.grass(x, y);   // a pen: they can't get out, balls get in
    d.actor("OGRE", 8, 2); d.actor("SLIME", 10, 3);
    d.rock(13, 2); d.rock(13, 4);                                        // cover
    d.pond(15, 2, 3, 3); d.actor("BAT", 16, 3); d.actor("SLIME", 14, 6);
}
// The big one: 40 x 22 tiles, two and a half screens by almost three. A bit of everything, so new tiles go in here too
static const char* FIELD_ROOM = "DEV FIELD"; static const int FIELD_W = 40, FIELD_H = 22;
static void fieldRoom(DevRoom& d) {
    d.shell(FIELD_ROOM, FIELD_W, FIELD_H); d.rock(0, FIELD_H - 3); d.rock(0, FIELD_H - 2);   // only the east side is open
    // woods, top left
    d.piece(1, 1, 4, 4, 160, 96, C_SOLID); d.piece(6, 1, 2, 3, 128, 160, C_SOLID); d.piece(9, 1, 2, 3, 128, 160, C_SOLID);
    d.piece(1, 6, 2, 2, 160, 160, C_SOLID); d.piece(4, 6, 3, 1, 160, 192, C_SOLID); for (int x = 7; x < 11; x++) d.block(x, 5, 272, 144, C_SOLID);
    for (int y = 7; y < 9; y++) { for (int x = 4; x < 7; x++) d.block(x, y + 1, 272, 0, C_BUSH); for (int x = 9; x < 13; x++) d.block(x, y, 304, 0, C_GRASS); }
    // a hill with ledges all round and a ladder up its south side
    d.plateau(14, 2, 7, 6); d.block(17, 7, 96, 160, C_STAIRS); d.ruby(16, 4); d.ruby(18, 4);
    // the ice: rocks to stop at and an island
    d.ice(24, 2, 14, 7); d.iceHole(34, 5); d.iceRock(28, 3); d.iceRock(27, 6); d.iceRock(31, 7); d.iceRock(36, 3); d.ruby(34, 5);
    d.sign(23, 9, "ICE. You slide the way you stepped on until you reach ground or bump into something. You can turn and swing, and a hop sends you off a new way.");
    // water
    d.pond(2, 10, 8, 5); d.ruby(5, 12); d.ruby(6, 12); rockSpot(d, 11, 10, true);
    // holes
    d.pit(15, 10, 1, 4); d.pit(17, 10, 2, 2); d.pit(17, 13, 1, 1); d.pit(20, 10, 3, 3); d.pit(24, 10, 7, 3); d.grass(25, 11); d.grass(27, 11); d.grass(29, 11); rockSpot(d, 33, 10, false);
    // the start, and company
    d.piece(19, 15, 3, 3, 224, 96, C_OPEN); d.sign(18, 15, "DEV FIELD. A bit of everything to try things on. The way out is in the south east: a room for each item.");
    d.actor("OLD MAN", 24, 15, "Mind the ice up north. Once you're on it, it decides where you go."); d.actor("CHICKEN", 10, 17); d.actor("FIRE", 24, 18);
    d.rock(4, 17); d.rock(6, 17); d.rock(6, 19); d.rock(13, 17); d.rock(13, 19); d.rock(27, 16); d.rock(30, 18); d.rock(33, 18); d.block(9, 19, 272, 0, C_BUSH); d.block(10, 19, 272, 0, C_BUSH);
    d.actor("SLIME", 31, 15); d.actor("SLIME", 35, 16); d.actor("HEART", 37, 14);
    Obj o; o.type = O_START; o.x = 20 * 16; o.y = 16 * 16; d.r.objs.push_back(o); d.finish();
}
static bool holds(int id) { for (int i : g_inv.item) if (i == id) return true; return false; }
static void syncDevMap() {
    if (P.room(FIELD_ROOM) < 0) {   // west of the rest, its way out level with theirs, and the start moves there
        int left = 0, y = 0; bool any = false; for (auto& r : P.rooms) if (r.map == DEV_MAP) { if (!any || r.x < left) { left = r.x; y = r.y + r.h - 16; } any = true; auto& v = r.objs; v.erase(std::remove_if(v.begin(), v.end(), [](const Obj& o) { return o.type == O_START; }), v.end()); }
        DevRoom d; fieldRoom(d); d.r.x = left - d.r.w; d.r.y = y + 16 - d.r.h; P.rooms.push_back(d.r);
    }
    int right = -99999; bool start = false; for (auto& r : P.rooms) if (r.map == DEV_MAP) { right = tmax(right, r.x + r.w); for (auto& o : r.objs) start |= o.type == O_START; }
    int last = IT_N + WP_N; for (int k = 0; k < IT_N; k++) if (!holds(k)) last = IT_N;   // weapon rooms wait until all items have theirs, so they come after them
    for (int k = 0; k < last; k++) {   // the items, then the weapons but for the sword: that one is good anywhere
        int id = k < IT_N ? k : -1, wp = k - IT_N; if (wp == WP_SWORD) continue; std::string name = std::string("DEV ") + (id < 0 ? WEAPONS[wp].name : ITEMS[id].name); if ((id >= 0 && !holds(id)) || P.room(name) >= 0) continue;
        DevRoom d; d.shell(name, id == IT_SHOES ? 16 : id == IT_PLANK || id == IT_RAFT ? 26 : 20);
        if (wp == WP_BALL) ballRoom(d); else if (id < 0) d.sign(2, 4, WEAPONS[wp].what); else switch (id) { case IT_PLANK: plankRoom(d); break; case IT_SHOES: shoesRoom(d); break; case IT_RAFT: raftRoom(d); break; case IT_CLOUD: cloudRoom(d); break; case IT_WINGS: wingsRoom(d); break; default: d.sign(2, 4, ITEMS[id].what); }
        d.finish(); d.r.x = right; right += d.r.w; if (!start) { Obj o; o.type = O_START; o.x = 16; o.y = 88; d.r.objs.push_back(o); start = true; }
        P.rooms.push_back(d.r);
    }
}
// into the first free cell of the bag, and its room onto the dev map
static bool giveItem(int id) { if (!holds(id)) { int k = 0; while (k < INV_N && g_inv.item[k] >= 0) k++; if (k == INV_N) return false; g_inv.item[k] = id; } syncDevMap(); return true; }
static void startItems() { for (int i = 0; i < IT_N; i++) giveItem(i); }
