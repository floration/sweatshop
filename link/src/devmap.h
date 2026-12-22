#pragma once
// The dev map: one test room per item in the bag, side by side on map 99. Rooms that are missing get made here;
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
    void shell(const std::string& name, int wide = 16) {
        r.name = name; r.map = DEV_MAP; r.size(wide * 2, 16); static const int T[2][4] = { { 1423, 1424, 1425, 1426 }, { 1523, 1322, 1323, 1526 } };
        for (int y = 0; y < 8; y++) for (int x = 0; x < wide; x++) grass(x, y);
        for (int x = 0; x < r.w; x++) for (int y = 0; y < 2; y++) { cell(x, y, T[y][x & 3], C_SOLID); cell(x, 14 + y, T[y][x & 3], C_SOLID); }
        for (int y = 1; y < 5; y++) { block(0, y, 304, 144, C_SOLID); block(wide - 1, y, 304, 144, C_SOLID); }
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
    d.sign(2, 4, "WATER WINGS. Wear them and you can swim. Without them you drown: you come back where you left the land, and it hurts like falling in a hole.");
    d.pond(4, 2, 6, 3); d.pond(12, 1, 6, 4); d.ruby(6, 3); d.ruby(7, 3); d.ruby(15, 2);
}
static bool holds(int id) { for (int i : g_inv.item) if (i == id) return true; return false; }
static void syncDevMap() {
    int right = 0; bool start = false; for (auto& r : P.rooms) if (r.map == DEV_MAP) { right = tmax(right, r.x + r.w); for (auto& o : r.objs) start |= o.type == O_START; }
    for (int id = 0; id < IT_N; id++) {
        std::string name = std::string("DEV ") + ITEMS[id].name; if (!holds(id) || P.room(name) >= 0) continue;
        DevRoom d; d.shell(name, id == IT_SHOES ? 16 : id == IT_PLANK || id == IT_RAFT ? 26 : 20);
        switch (id) { case IT_PLANK: plankRoom(d); break; case IT_SHOES: shoesRoom(d); break; case IT_RAFT: raftRoom(d); break; case IT_CLOUD: cloudRoom(d); break; case IT_WINGS: wingsRoom(d); break; default: d.sign(2, 4, ITEMS[id].what); }
        d.finish(); d.r.x = right; right += d.r.w; if (!start) { Obj o; o.type = O_START; o.x = 16; o.y = 88; d.r.objs.push_back(o); start = true; }
        P.rooms.push_back(d.r);
    }
}
// into the first free cell of the bag, and its room onto the dev map
static bool giveItem(int id) { if (!holds(id)) { int k = 0; while (k < INV_N && g_inv.item[k] >= 0) k++; if (k == INV_N) return false; g_inv.item[k] = id; } syncDevMap(); return true; }
static void startItems() { for (int i = 0; i < IT_N; i++) giveItem(i); }
