// levels.h - the islands: who lives there, what comes after what, and the ones that were made by hand.
// The rest were found by gen.cpp and live in islands.inc.
#pragma once
#include "search.h"

// Island 0 is Doorstep, the planet where it all starts: one place with NPD doors, open in any order. After NEED of them the carpet to the route rolls out.
// Everything about the route (parents below, islands.inc, gen.cpp) counts from the first stop after it, so an island's number is NTUT + its slot.
// Doors are numbered like the islands they are on, and the ones on the planet come after all of those: NISL, NISL + 1... There is no door 0.
// Slots 0 to 5 (Regolith Row) and 37 to 94 are the first area, with nothing but ground, crates, parcels, plates, long crates and fences. The other old slots, 6 to 36,
// come after it. So islands are not in the order you meet them: that is what inOrder() is for. Every island comes after the one its carpet leads from.
static const int NTUT = 1, NOLD = 37, NNEW = 58, NISL = NTUT + NOLD + NNEW, NREG = 12, LAST = NTUT + 36, NPD = 8, ND = NISL + NPD, NEED = 5, LAST_NEEDS = NEED + 70;
static const int STREET[6] = { 37, 47, 58, 69, 80, 95 };   // the first slots of the new streets, and where they end
static const int SORTING = NTUT + 80, KEYS[3] = { NTUT + 52, NTUT + 63, NTUT + 74 };   // the last street opens after one door on each of the three before it
static inline int inOrder(int k) { return k < NTUT + 6 ? k : k < NTUT + 6 + NNEW ? k - 6 + NOLD : k - NNEW; }
struct Stop { int parent; const char* place, * who, * mail, * line; };   // mail: what he brings them. line: what they say to it. The bag was lost for ninety years, so all of it is a bit late
static const char* REGION[NREG] = { "Regolith Row", "Zero Street", "Beam Boulevard", "Hard Light Heights", "Swing Shift", "The Far End", "Where it all starts", "Picket Lane", "Parcel Park", "Long Acre", "Gatehouse Green", "The Sorting Yard" };
static const Stop STOPS[ND] = {
    { 0, "Doorstep", "eight neighbors", "nothing", "" },
    { -1, "The Underside", "Mrs. Oblate", "one doormat", "WELCOME? That is a strong word. I'll take it." },
    { 0, "Belt Loop", "Gus Equator", "a pair of suspenders", "The groove is hereditary." },
    { 1, "Corner Lot", "The Obtuse Family", "an umbrella", "It has never rained. But now it could." },
    { 2, "Pebble Court", "Old Regina Lith", "a rock, by airmail", "Finally, something for the garden." },
    { 2, "Six Sides", "Dee Cagon", "wallpaper, eleven rolls", "Which wall is the ceiling again?" },
    { 4, "Brick End", "Mason", "a letter, forty pages", "Finally, something to put under the paperweight." },
    { 87, "The Slipway", "Captain Slick", "non-slip socks", "Where were you ninety years ago?" },
    { 6, "Upstairs Neighbor", "Lofty", "a ladder", "Down is up. Up is down. Return to sender." },
    { 7, "Air Hockey", "Puck and Mallet", "a vacuum cleaner", "Works everywhere! There is nothing on the carpet." },
    { 7, "Drift Inn", "The Night Manager", "a postcard from a guest", "Wish I could have stopped. They all write that." },
    { 9, "Loose Change", "Penny Orbit", "a bank statement", "My savings keep floating." },
    { 9, "Weightless Watchers", "Slim", "bathroom scales", "Zero! It says zero! It works!" },
    { 89, "Vanity Rock", "Miss Speculum", "a second mirror", "Now I can see the back of the first one." },
    { 12, "Red Dot Lane", "Mr. Whiskers", "a laser pointer", "I have been chasing this for years." },
    { 13, "Bounce House", "Ray", "sunglasses, size nine", "I only reflect on Sundays." },
    { 13, "Periscope Park", "Admiral Bend", "a kaleidoscope", "Twelve enemy ships. Very pretty ones." },
    { 15, "Straight Shot", "Lynn Ear", "a ruler", "I knew it. The neighborhood is crooked." },
    { 14, "The Long Squint", "Iris Lidd", "eye drops", "That beam used to be a lamp shop." },
    { 8, "Plate Place", "Dish and Saucer", "a dinner set", "Put something heavy on the good plate." },
    { 18, "Toll Bridge", "Bill Troll", "a bill", "It's for Bill. It is always for Bill." },
    { 19, "Lightweight Manor", "Lord Lumen", "a dimmer switch", "Do not touch it while anyone is on the stairs." },
    { 19, "Two Keys", "The Locksmith Twins", "one key", "We'll share." },
    { 21, "Threshold", "Doris", "a door", "I have been standing in this frame since March." },
    { 20, "Fuse Box", "Watt and Ohm", "the electric bill", "We'll read it as soon as the lights are back on." },
    { 14, "Heavy Sleeper", "Mort Gage", "an alarm clock", "Switch the gravity off when you leave, would you?" },
    { 24, "Off the Wall", "Vera Tikal", "picture hooks", "Hang it anywhere. It all goes sideways at nine." },
    { 25, "Ups and Downs", "Mood Ring", "a yo-yo", "It comes back only on weekdays." },
    { 25, "Pull Station", "Magnus", "one magnet", "I am drawn to it." },
    { 27, "Second Thoughts", "Perhaps", "their own letter, returned", "On reflection, I didn't mean any of it. Or did I?" },
    { 26, "The Undertow", "Marina", "a message in a bottle", "By hand? They usually just wash up." },
    { 20, "Split Level", "Ann and Dan Prism", "half a letter each", "We used to be one person. We got more mail then." },
    { 30, "Fork in the Void", "Tina Tine", "a spoon", "People have been asking." },
    { 31, "Nowhere Much", "Nobody", "a letter with an address","So THAT is where I live." },
    { 31, "Last Orders", "The Bartender", "a letter from the landlord", "The universe is expanding. My rent as well." },
    { 33, "Rust Belt", "Orion's Tailor", "a belt, three stars", "He keeps losing them." },
    { 32, "Quiet Corner", "Shh", "earplugs", "(They nod.)" },
    { 34, "Head Office", "Your Boss", "an empty bag", "You delivered them all? By hand? We have e-mail now, you know." },
#include "area.inc"
    // the doors of Doorstep
    { 0, "Front Lawn", "Old Mr. Near", "a postcard from next door", "My first mail in years! And it came all that way." },
    { 0, "Over the Edge", "Professor Brink", "a parachute", "Not that I need one. Rock never lets go." },
    { 0, "Mind the Gap", "Miss Bridges", "a plank", "Until now I used other people's crates." },
    { 0, "Step Up", "Mr. Ledger", "a stepladder", "You came up here on WHAT?" },
    { 0, "The Ditch", "Digby Trench", "rubber boots", "Everybody walks past it. You climbed right in." },
    { 0, "Double Wide", "The Broads", "a very long rug", "It almost reaches." },
    { 0, "The Penthouse", "Miss Story", "an elevator bell", "Ding! Now all I need is the elevator." },
    { 0, "Out of Reach", "The Hermit", "a catalog", "I moved all the way out here to get away from those." },
};
static inline int regionOf(int i) { if (i < NTUT) return 6; if (i == LAST) return 5; const int s = i - NTUT; if (s < NOLD) return s / 6; int r = 0; while (s >= STREET[r + 1]) r++; return 7 + r; }
static inline int parentOf(int i) { return i < NTUT ? -1 : i == NTUT ? 0 : STOPS[i].parent + NTUT; }

struct GenIsl { int slot; float score; const char* text; };
static const GenIsl GEN[] = {
#include "islands.inc"
    { -1, 0, "" } };

// what a piece of cargo is called in Hand and in gen.cpp
static inline Item cargo(int k, int c, int u, int d) { Item m = { (u16)c, (u8)u, 0, (u8)I_CRATE, 0 }; if (k == 3 || k == 4) { m.pl = (u8)d; m.k = (u8)(k - 2); } if (k == 8) m.k = I_PARCEL; if (k == 9) m.l = (u8)(d + 1); return m; }

// ---- made by hand: boxes in any coordinates, cropped at the end
struct Hand {
    static const int G = 26, O = 6; u8 t[G][G][G] = {}, a[G][G][G] = {}; struct P { int k, x, y, z, u, d; }; std::vector<P> p; struct R { int a, k, lo[3], hi[3], v; }; std::vector<R> r;
    // fences in the plane where axis a is k (between the cells k - 1 and k), all round the rock unless a box says where. With a channel: turns part of one into a gate
    void fence(int a, int k, int x0 = -5, int y0 = -5, int z0 = -5, int x1 = 18, int y1 = 18, int z1 = 18, int gate = -1) { R q = { a, k, { x0, y0, z0 }, { x1, y1, z1 }, gate < 0 ? F_FENCE : F_GATE + gate }; r.push_back(q); }
    void box(char ch, int x0, int y0, int z0, int x1, int y1, int z1) { for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) tileOf(ch, t[z + O][y + O][x + O], a[z + O][y + O][x + O]); }
    void put(int k, int x, int y, int z, int u, int d) { P q = { k, x, y, z, u, d }; p.push_back(q); }   // k: 0 start, 1 door, 2 crate, 3 mirror (d: plate), 4 splitter, 5 plate (d: channel), 8 parcel, 9 long crate (d: which way the other cell is, a positive direction)
    bool build(Island& L) {
        L = Island(); int lo[3] = { 99, 99, 99 }, hi[3] = { -1, -1, -1 }; for (int z = 0; z < G; z++) for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) if (t[z][y][x]) { int q[3] = { x, y, z }; for (int i = 0; i < 3; i++) { lo[i] = tmin(lo[i], q[i]); hi[i] = tmax(hi[i], q[i]); } }
        for (int i = 0; i < 3; i++) { lo[i]--; hi[i]++; L.n[i] = hi[i] - lo[i] + 1; if (L.n[i] > MAXD) return false; }
        for (int c = 0; c < L.cells(); c++) { int q[3]; L.xyz(c, q); L.t[c] = t[q[2] + lo[2]][q[1] + lo[1]][q[0] + lo[0]]; L.arg[c] = a[q[2] + lo[2]][q[1] + lo[1]][q[0] + lo[0]]; }
        for (const P& q : p) { const Spot s = { (u16)L.at(q.x + O - lo[0], q.y + O - lo[1], q.z + O - lo[2]), (u8)q.u, (u8)q.d }; if (q.k == 0) L.start = s; else if (q.k == 1) L.mat = s; else if (q.k == 5) L.pads.push_back(s); else L.s0.it[L.s0.n++] = cargo(q.k, s.c, q.u, q.d); }
        for (const R& q : r) { int a[3], b[3]; for (int i = 0; i < 3; i++) { a[i] = q.lo[i] + O - lo[i]; b[i] = q.hi[i] + O - lo[i]; } if (!railPlane(L, q.a, q.k + O - lo[q.a], a, b, q.v, q.v >= F_GATE)) return false; }
        L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); L.exits = findExits(L, 4); return true;
    }
};
enum { XP, XM, YP, YM, ZP, ZM };
// ---- Doorstep: a cube of plain rock, nine cells wide, a door or two on every side, and nothing but rock and cases. Ditches are one cell deep, ledges one or two high.
// A cell in the numbers used below (the rock itself is 0 to 8 each way, so the ground of the top is y = 9, that of the bottom y = -1)
static int pcell(const Island& L, int x, int y, int z) { return L.at(x + 2 + PAD, y + PAD, z + 1 + PAD); }
enum { D_LAWN, D_EDGE, D_GAP, D_STEP, D_DITCH, D_WIDE, D_TOP, D_FAR };
// the cases meant for each door, as bits. The last door has none of its own: it is the one from Step Up, taken the other way
static const u32 CASES[NPD] = { 0, 0, 1, 2, 4, 8 + 16, 32 + 64, 2 };
static bool planetRock(Island& L) {
    Hand h; h.box('#', 0, 0, 0, 8, 8, 8); h.put(0, 4, 9, 1, YP, ZM); h.put(1, 4, 9, 5, YP, 0);
    // left side: a house behind a ditch one cell wide
    h.box('.', 0, 3, 1, 0, 6, 3); h.box('#', 0, 4, 2, 0, 5, 2); h.put(2, -1, 7, 4, XM, 0);
    // back: a ledge that reaches up to just below the edge. A case that comes over the edge is the step up to it
    h.box('#', 5, 4, -1, 7, 7, -1); h.put(2, 6, 9, 2, YP, 0);
    // right side: the ditch is two cells wide except in one place, and a tree keeps you from pushing a case across there. It has to come along the ditch
    h.box('.', 8, 1, 3, 8, 8, 3); h.box('.', 8, 1, 4, 8, 6, 6); h.box('.', 8, 1, 2, 8, 3, 2); h.box('#', 8, 3, 4, 8, 4, 4); h.put(2, 9, 6, 1, XP, 0);
    // bottom: two cells wide all round, so one case has to go over the other
    h.box('.', 2, 0, 2, 6, 0, 7); h.box('#', 4, 0, 4, 4, 0, 5); h.put(2, 4, -1, 1, YM, 0); h.put(2, 6, -1, 1, YM, 0);
    // front to left: a tower two cells high. The cases can only leave their lane over the corner. Either stack them and move the stack along, or put one
    // flush with the tower and walk from its side on to the wall
    h.box('#', -2, 3, 5, -1, 4, 7); h.put(2, 2, 1, 9, ZP, 0); h.put(2, 4, 1, 9, ZP, 0);
    // front: a ledge like the one at the back, but with no case anywhere near
    h.box('#', 1, 5, 9, 2, 7, 9);
    return h.build(L);
}
static void planetHomes(Island& L) {
    auto spot = [&](int x, int y, int z, int u, int d) { Spot s = { (u16)pcell(L, x, y, z), (u8)u, (u8)d }; return s; };
    L.doors = { spot(4, 9, 5, YP, ZP), spot(5, 5, 9, ZP, YM), spot(-1, 5, 2, XM, YM), spot(6, 5, -2, ZM, YM), spot(9, 4, 4, XP, YM), spot(4, -1, 4, YM, ZP), spot(-3, 3, 6, XM, ZM), spot(1, 6, 10, ZP, YM) };
    for (const Spot& s : L.doors) { int c = L.nb(s.c, s.d); for (int k = 0; k < 2; k++) { L.t[c] = T_HOUSE; L.arg[c] = 0; c = L.nb(c, s.u); } } L.mat = L.doors[0]; L.hd = L.mat.d;
    // trees (1), bushes (2), lamps (3) and mushrooms (4). They are in the way like a house is. Those marked * have to be there
    static const int P[][4] = { { 1, 2, 9, 6 }, { 2, 3, 9, 6 }, { 3, 7, 9, 5 }, { 1, 0, 9, 7 }, { 1, 9, 4, 1 } /* * */, { 3, 9, 7, 6 }, { 1, 9, 1, 8 }, { 2, 9, 0, 1 }, { 1, 6, 1, 9 } /* * */, { 2, 1, 0, 9 } /* * */, { 2, 2, 0, 9 } /* * */, { 2, 3, 0, 9 } /* * */, { 2, 4, 0, 9 } /* * */, { 2, 5, 0, 9 } /* * */, { 2, 8, 3, 9 }, { 1, 7, 6, 9 }, { 4, 1, -1, 6 }, { 4, 7, -1, 5 }, { 4, 0, -1, 1 }, { 4, 8, -1, 7 },
        { 2, -1, 1, 1 }, { 1, -1, 1, 3 }, { 2, -1, 6, 6 }, { 1, 2, 4, -1 }, { 2, 3, 1, -1 }, { 1, 7, 1, -1 }, { 3, 3, 6, -1 } };
    for (const int* p : P) { const int c = pcell(L, p[1], p[2], p[3]); L.t[c] = T_HOUSE; L.arg[c] = (u8)p[0]; }
    // garden paths, from one cell to another in a straight line
    static const int W[][6] = { { 4, 9, 1, 4, 9, 5 }, { 3, 9, 1, 1, 9, 1 }, { 1, 9, 0, 1, 9, 0 }, { 5, 9, 4, 5, 9, 8 }, { 5, 8, 9, 5, 5, 9 }, { 0, 9, 2, 1, 9, 2 }, { -1, 8, 2, -1, 7, 2 }, { -1, 5, 2, -1, 5, 2 }, { 6, 9, 0, 6, 9, 1 }, { 6, 8, -1, 6, 8, -1 }, { 6, 7, -2, 6, 5, -2 }, { 9, 4, 4, 9, 4, 4 }, { 9, 4, 2, 9, 7, 2 }, { 4, -1, 0, 4, -1, 1 }, { 4, -1, 4, 4, -1, 4 }, { -3, 3, 6, -3, 3, 7 }, { 1, 6, 10, 1, 7, 10 } };
    for (const int* w : W) { int q[3] = { w[0], w[1], w[2] }; for (;;) { int u = 0; for (int a = 1; a < 3; a++) if (abs(q[a] - 4) > abs(q[u] - 4)) u = a; L.path.push_back(pcell(L, q[0], q[1], q[2]) * 6 + u * 2 + (q[u] < 4)); if (q[0] == w[3] && q[1] == w[4] && q[2] == w[5]) break; for (int a = 0; a < 3; a++) q[a] += (w[a + 3] > q[a]) - (w[a + 3] < q[a]); } }
    L.exits.clear(); L.exits.push_back(spot(1, 9, 0, YP, ZM));
}
// The planet as one of its doors sees it: that door is the goal, only these cases can be pushed, and all others are as good as rock
static void focusDoor(const Island& L, const State& s, int door, u32 cases, Island& o) {
    o = L; o.mat = L.doors[door]; State q = s; q.n = 0; memset(q.it, 0, sizeof q.it); for (int i = 0; i < s.n; i++) if (s.it[i].c != GONE) { if (cases >> i & 1) q.it[q.n++] = s.it[i]; else { o.t[s.it[i].c] = T_ROCK; o.arg[s.it[i].c] = 0; } } o.s0 = q;
}
static bool handIsland(int i, Island& L) {
    Hand h;
    if (i == 0) { h.box('#', 0, 0, 0, 4, 1, 4); h.box('#', 1, 2, 3, 3, 2, 4); h.box('#', 1, -1, 1, 1, -1, 3); h.put(0, 2, 2, 0, YP, ZM); h.put(1, 3, -1, 2, YM, 0); return h.build(L); }
    if (i == 1) { h.box('#', 0, 0, 0, 2, 2, 2); h.box('#', 1, 1, 3, 1, 1, 3); h.box('#', 0, 0, 4, 2, 2, 6); h.put(0, 1, 3, 0, YP, ZM); h.put(2, 1, 3, 1, YP, 0); h.put(1, 1, -1, 5, YM, 0); return h.build(L); }
    if (i == 6) { h.box('#', 0, 0, 0, 2, 0, 1); h.box('=', 0, 0, 2, 2, 0, 3); h.box('=', 1, 1, 8, 1, 1, 8); h.box('=', -5, 0, 7, -5, 2, 7); h.box('#', -5, 1, 1, -3, 1, 2); h.put(0, 1, 1, 0, YP, ZM); h.put(1, -4, 2, 2, YP, 0); h.build(L); return true; }
    if (i == 7) { h.box('#', 0, 0, 0, 4, 0, 1); h.box('=', 1, 0, 2, 3, 0, 4); h.box('#', 1, 0, 5, 3, 1, 5); h.box('#', 0, 6, 0, 4, 6, 4); h.put(0, 2, 1, 0, YP, ZM); h.put(1, 2, 5, 1, YM, 0); return h.build(L); }
    if (i == 12) { h.box('#', 0, 0, 0, 6, 0, 6); h.box('u', 0, 1, 3, 0, 1, 3); h.box('R', 3, 1, 0, 3, 1, 0); h.box('1', 7, 0, 3, 8, 0, 3); h.box('#', 9, 0, 2, 11, 0, 4); h.put(0, 5, 1, 6, YP, ZP); h.put(3, 3, 1, 4, YP, planeOf(XP, ZP)); h.put(1, 10, 1, 3, YP, 0); return h.build(L); }
    if (i == 18) { h.box('#', 0, 0, 0, 4, 1, 4); h.put(5, 1, 2, 1, YP, 0); h.put(2, 2, 2, 2, YP, 0); h.box('1', 5, 1, 2, 6, 1, 2); h.box('#', 7, 0, 1, 9, 1, 3); h.put(0, 2, 2, 4, YP, ZP); h.put(1, 9, 2, 1, YP, 0); return h.build(L); }
    if (i == 24) { h.box('#', 0, 0, 0, 4, 1, 4); h.put(5, 1, 2, 2, YP, 0); h.put(2, 2, 2, 1, YP, 0); h.box('A', 5, 1, 2, 7, 1, 2); h.box('=', 6, 1, 3, 6, 1, 4); h.box('#', 5, 0, 7, 7, 1, 8); h.put(0, 2, 2, 4, YP, ZP); h.put(1, 5, 2, 8, YP, 0); return h.build(L); }
    // the first door of each new street shows its piece and nothing else
    if (i == 37) { h.box('#', 0, 0, 0, 4, 1, 6); h.fence(2, 4, 0, 2, 4, 4, 3, 4); h.put(0, 2, 2, 0, YP, ZM); h.put(1, 2, 2, 5, YP, 0); return h.build(L); }   // a fence across the top only: go round by the side
    if (i == 47) { h.box('#', 0, 0, 0, 4, 1, 6); h.put(0, 2, 2, 0, YP, ZM); h.put(8, 2, 2, 2, YP, 0); h.put(1, 3, 2, 5, YP, 0); return h.build(L); }   // push it along, then once from the side
    if (i == 58) { h.box('#', 0, 0, 0, 4, 2, 2); h.box('#', 1, 1, 3, 3, 1, 3); h.box('#', 0, 0, 4, 4, 2, 6); h.put(0, 1, 3, 0, YP, ZM); h.put(9, 1, 3, 1, YP, XP); h.put(1, 3, 3, 5, YP, 0); return h.build(L); }   // over the edge in one piece, and it fills the ditch
    if (i == 69) { h.box('#', 0, 0, 0, 4, 1, 6); h.fence(2, 4); h.fence(2, 4, 2, 1, 4, 2, 3, 4, 0); h.put(5, 1, 2, 2, YP, 0); h.put(2, 2, 2, 2, YP, 0); h.put(0, 2, 2, 0, YP, ZM); h.put(1, 2, 2, 5, YP, 0); return h.build(L); }   // fenced all the way round, and the gate wants a crate on the plate
    return false;
}
static bool isHand(int i) { return i == 0 || i == 1 || i == 6 || i == 7 || i == 12 || i == 18 || i == 24 || i == 37 || i == 47 || i == 58 || i == 69; }
// ---- the houses. dir: which edge of the mat the door is on (-1: not decided), cells: how much room the house takes up, 0 to 2 cells high.
// "gen.exe 0 0 99 homes" picks them: a house may only stand where the shortest way to the door stays just as long, no rule becomes optional and every way out stays open
struct Home { int dir, cells; };
static const Home HOMES[] = {
#include "homes.inc"
};
static bool putHome(Island& L, int dir, int cells) { L.hd = dir; int c = L.nb(L.mat.c, dir); for (int k = 0; k < cells; k++) { if (c < 0 || L.t[c]) return false; L.t[c] = T_HOUSE; L.arg[c] = 0; c = L.nb(c, L.mat.u); } return true; }
static const bool DRAFT = true;
static bool loadIsland(int i, Island& L, bool home = true) { bool ok = false; const int slot = i - NTUT; if (slot < 0) ok = planetRock(L); else if (isHand(slot)) ok = handIsland(slot, L); else for (const GenIsl& g : GEN) if (g.slot == slot) { ok = parseIsland(g.text, L); break; } if (DRAFT && !ok) ok = handIsland(1, L); if (ok) for (int a : L.n) ok &= a + 2 * (PAD - 1) <= MAXD; if (ok) widen(L); if (ok && slot < 0) { planetHomes(L); return true; } if (ok && home && i < (int)(sizeof HOMES / sizeof *HOMES) && HOMES[i].dir >= 0) ok = putHome(L, HOMES[i].dir, HOMES[i].cells); return ok; }
