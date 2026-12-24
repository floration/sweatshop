#pragma once
// The island and the green places, baked out of the later asset packs into packs.inc in the same text format as a world.
// They are added to whatever world is loaded: rooms, people and animations it has already stay as they are.
static const unsigned char PACKS[] = {
#include "packs.inc"
};
static const char* ISLE_ROOM = "ISLAND"; static const int ISLE_ROOM_MAP = 100;   // and the maps after it
// teleporter pads on the dev field, south of where the game starts, if the ground there is still free
static void addPad(int x, int y, const char* to, const char* say) {
    int f = P.room(FIELD_ROOM), t = P.room(to); if (f < 0 || t < 0) return; Room& r = P.rooms[f]; for (auto& o : r.objs) if (o.type == O_WARP && o.room == to) return;
    Obj* back = 0; for (auto& o : P.rooms[t].objs) if (o.type == O_WARP && o.room == FIELD_ROOM) back = &o; if (!back) return;
    // something else is standing there: no pad, and the way back leads to the start instead
    bool free = true; for (int j = 0; j < 4; j++) for (int i = -2; i < 2; i++) free &= r.in(x * 2 + i, y * 2 + j) && r.col[(size_t)(y * 2 + j) * r.w + x * 2 + i] == C_OPEN;
    if (!free) { for (auto& o : r.objs) if (o.type == O_START) { back->tx = o.x + 8; back->ty = o.y + 14; } return; }
    DevRoom d; d.r = r; d.sign(x - 1, y, say); int pad = SHEETS[SH_ISLE].first + 36 * SHEETS[SH_ISLE].cols + 16; for (int k = 0; k < 4; k++) d.cell(x * 2 + (k & 1), y * 2 + (k >> 1), pad + (k & 1) + (k >> 1) * SHEETS[SH_ISLE].cols, C_OPEN);
    Obj o; o.type = O_WARP; o.x = x * 16 + 2; o.y = y * 16 + 3; o.w = 12; o.h = 10; o.room = to; o.tx = back->x + back->w / 2; o.ty = back->y + 28; d.r.objs.push_back(o); P.rooms[f] = d.r;
}
// what a room looks like, as a number: to tell one nobody edited from one somebody did
static u32 roomPrint(const Room& r) {
    u32 h = 2166136261u; auto add = [&](int v) { for (int i = 0; i < 4; i++) h = (h ^ ((u32)v >> i * 8 & 255)) * 16777619u; }; add(r.w); add(r.h);
    for (auto& l : r.L) for (auto& c : l) { add(c.t); add(c.pal); add(c.fl); } for (u8 c : r.col) add(c);
    for (auto& o : r.objs) { for (int v : { o.type, o.x, o.y, o.w, o.h, o.dir, o.tx, o.ty, o.style }) add(v); for (char c : o.room + "|" + o.text) add(c); } return h;
}
static void addPacks() {
    Project q; q.pals = P.pals; if (!loadText(q, std::string((const char*)PACKS, sizeof PACKS))) return; loadBeauty(q.rooms); for (auto& a : q.actors) if (P.actor(a.name) < 0) P.actors.push_back(a);
    for (auto& a : q.anims) { bool have = false; for (auto& b : P.anims) have |= b.first == a.first; if (!have) P.anims.push_back(a); }
    // world rooms that have changed since they first went out: a saved world gets the new one if nobody edited the old
    static const struct { const char* n; u32 print; } OLD_ROOMS[] = { { "PALM SANDS", 0x8FC161CB }, { "JUNGLE GATE", 0xAA8A61BE } };
    for (auto& r : q.rooms) { int have = P.room(r.name); if (have >= 0) { for (auto& o : OLD_ROOMS) if (r.name == o.n && roomPrint(P.rooms[have]) == o.print) { P.rooms[have] = r; for (auto& b : P.rooms[have].objs) if (b.type == O_ACTOR) b.def = P.actor(q.actors[b.def].name); break; } continue; } Room n = r; for (auto& o : n.objs) if (o.type == O_ACTOR) o.def = P.actor(q.actors[o.def].name); P.rooms.push_back(n); }
    addPad(16, 18, ISLE_ROOM, "To the ISLAND. Bring a raft."); addPad(19, 18, "FARMSTEAD", "To the FARMSTEAD. A cottage, a well, a tomb."); addPad(22, 18, "PINE TOWN", "To PINE TOWN. Population: clown.");
    addPad(12, 18, "MOSSWOOD", "To MOSSWOOD: cabins, deep woods and stairs going down."); addPad(28, 18, "AGES COAST", "To the AGES COAST. Mind the tide."); addPad(26, 18, "THE ARCHIVE", "To THE ARCHIVE. Every tile there is, and a scene for every pack."); buildAnims();
}
