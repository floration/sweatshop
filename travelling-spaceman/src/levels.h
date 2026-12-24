// levels.h - the islands: who lives there, what comes after what, and the ones that were made by hand.
// The rest were found by gen.cpp and live in islands.inc.
#pragma once
#include "search.h"

// The first NTUT are the training: one after the other, then the route itself begins. Everything about the route (parents below, islands.inc, gen.cpp)
// counts from the first stop after it, so an island's number is NTUT + its slot.
static const int NTUT = 6, NISL = NTUT + 37, NREG = 7, LAST = NTUT + 36, LAST_NEEDS = NTUT + 28;
struct Stop { int parent; const char* place, * who, * sold, * line; };
static const char* REGION[NREG] = { "Regolith Row", "Zero Street", "Beam Boulevard", "Hard Light Heights", "Swing Shift", "The Far End", "Sales School" };
static const Stop STOPS[NISL] = {
    { 0, "First Steps", "Coach Stride", "a stopwatch", "One door down. The others are further apart." },
    { 0, "The Edge", "Professor Brink", "a parachute", "Not that I need one. Rock never lets go." },
    { 0, "Mind the Gap", "Miss Bridges", "a plank", "Until now we used a suitcase." },
    { 0, "Round the Corner", "Miss Angle", "a map of the corner", "Both sides of it! How thorough." },
    { 0, "Thin Ice", "Skids", "a handbrake", "It does nothing. But it is nice to hold." },
    { 0, "Look Up", "Dean Zenith", "a picture frame", "For your diploma. You passed! Mind your head." },
    { -1, "The Underside", "Mrs. Oblate", "one doormat", "WELCOME? That is a strong word. I'll take it." },
    { 0, "Belt Loop", "Gus Equator", "a pair of suspenders", "The groove is hereditary." },
    { 1, "Corner Lot", "The Obtuse Family", "an umbrella", "It has never rained. But now it could." },
    { 2, "Pebble Court", "Old Regina Lith", "a rock", "Finally, something for the garden." },
    { 2, "Six Sides", "Dee Cagon", "wallpaper, eleven rolls", "Which wall is the ceiling again?" },
    { 4, "Brick End", "Mason", "a paperweight", "Everything here already weighs paper." },
    { 3, "The Slipway", "Captain Slick", "non-slip socks", "Where were you ninety years ago?" },
    { 6, "Upstairs Neighbor", "Lofty", "a ladder", "Down is up. Up is down. I'd like a refund." },
    { 7, "Air Hockey", "Puck and Mallet", "a vacuum cleaner", "Works everywhere! There is nothing on the carpet." },
    { 7, "Drift Inn", "The Night Manager", "a small bell", "Guests rarely stop here. They try." },
    { 9, "Loose Change", "Penny Orbit", "a piggy bank", "My savings keep floating." },
    { 9, "Weightless Watchers", "Slim", "bathroom scales", "Zero! It says zero! It works!" },
    { 4, "Vanity Rock", "Miss Speculum", "a second mirror", "Now I can see the back of the first one." },
    { 12, "Red Dot Lane", "Mr. Whiskers", "a laser pointer", "I have been chasing this for years." },
    { 13, "Bounce House", "Ray", "sunglasses, size nine", "I only reflect on Sundays." },
    { 13, "Periscope Park", "Admiral Bend", "a kaleidoscope", "Twelve enemy ships. Very pretty ones." },
    { 15, "Straight Shot", "Lynn Ear", "a ruler", "I knew it. The neighborhood is crooked." },
    { 14, "The Long Squint", "Iris Lidd", "eye drops", "That beam used to be a lamp shop." },
    { 8, "Plate Place", "Dish and Saucer", "a dinner set", "Put something heavy on the good plate." },
    { 18, "Toll Bridge", "Bill Troll", "exact change", "It isn't the money. It's the riddles." },
    { 19, "Lightweight Manor", "Lord Lumen", "a dimmer switch", "Do not touch it while anyone is on the stairs." },
    { 19, "Two Keys", "The Locksmith Twins", "one key", "We'll share." },
    { 21, "Threshold", "Doris", "a door", "I have been standing in this frame since March." },
    { 20, "Fuse Box", "Watt and Ohm", "a candle", "For emergencies. Ours are weekly." },
    { 14, "Heavy Sleeper", "Mort Gage", "an alarm clock", "Switch the gravity off when you leave, would you?" },
    { 24, "Off the Wall", "Vera Tikal", "picture hooks", "Hang it anywhere. It all goes sideways at nine." },
    { 25, "Ups and Downs", "Mood Ring", "a yo-yo", "It comes back only on weekdays." },
    { 25, "Pull Station", "Magnus", "one magnet", "I am drawn to it." },
    { 27, "Second Thoughts", "Perhaps", "an eraser", "On reflection, two erasers. No. One." },
    { 26, "The Undertow", "Marina", "a bucket", "The tide goes in, the tide goes out, the tide goes up." },
    { 20, "Split Level", "Ann and Dan Prism", "one towel each", "We used to be one person. It was cheaper." },
    { 30, "Fork in the Void", "Tina Tine", "a spoon", "People have been asking." },
    { 31, "Nowhere Much", "Nobody", "an address", "So THAT is where I live." },
    { 31, "Last Orders", "The Bartender", "a coaster", "The universe is expanding. My rent as well." },
    { 33, "Rust Belt", "Orion's Tailor", "a belt, three stars", "He keeps losing them." },
    { 32, "Quiet Corner", "Shh", "earplugs", "(They nod.)" },
    { 34, "Head Office", "Your Boss", "everything", "You visited them all? On foot? We have a phone, you know." },
};
static inline int regionOf(int i) { return i < NTUT ? 6 : i == LAST ? 5 : (i - NTUT) / 6; }
static inline int parentOf(int i) { return i < NTUT ? i - 1 : STOPS[i].parent + NTUT; }

struct GenIsl { int slot; float score; const char* text; };
static const GenIsl GEN[] = {
#include "islands.inc"
    { -1, 0, "" } };

// ---- made by hand: boxes in any coordinates, cropped at the end
struct Hand {
    static const int G = 26, O = 6; u8 t[G][G][G] = {}, a[G][G][G] = {}; struct P { int k, x, y, z, u, d; }; std::vector<P> p;
    void box(char ch, int x0, int y0, int z0, int x1, int y1, int z1) { for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) tileOf(ch, t[z + O][y + O][x + O], a[z + O][y + O][x + O]); }
    void put(int k, int x, int y, int z, int u, int d) { P q = { k, x, y, z, u, d }; p.push_back(q); }   // k: 0 start, 1 door, 2 crate, 3 mirror (d: plate), 4 splitter, 5 plate (d: channel)
    bool build(Island& L) {
        L = Island(); int lo[3] = { 99, 99, 99 }, hi[3] = { -1, -1, -1 }; for (int z = 0; z < G; z++) for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) if (t[z][y][x]) { int q[3] = { x, y, z }; for (int i = 0; i < 3; i++) { lo[i] = tmin(lo[i], q[i]); hi[i] = tmax(hi[i], q[i]); } }
        for (int i = 0; i < 3; i++) { lo[i]--; hi[i]++; L.n[i] = hi[i] - lo[i] + 1; if (L.n[i] > MAXD) return false; }
        for (int c = 0; c < L.cells(); c++) { int q[3]; L.xyz(c, q); L.t[c] = t[q[2] + lo[2]][q[1] + lo[1]][q[0] + lo[0]]; L.arg[c] = a[q[2] + lo[2]][q[1] + lo[1]][q[0] + lo[0]]; }
        for (const P& q : p) { const Spot s = { (u16)L.at(q.x + O - lo[0], q.y + O - lo[1], q.z + O - lo[2]), (u8)q.u, (u8)q.d }; if (q.k == 0) L.start = s; else if (q.k == 1) L.mat = s; else if (q.k == 5) L.pads.push_back(s); else L.s0.it[L.s0.n++] = { s.c, s.u, (u8)(q.k == 2 ? 0 : q.d), (u8)(q.k - 2), 0 }; }
        L.s0.c = L.start.c; L.s0.u = L.start.u; L.index(); L.exits = findExits(L, 4); return true;
    }
};
enum { XP, XM, YP, YM, ZP, ZM };
// the training, one thing at a time: walking, edges, pushing, pushing over an edge, drifting, jumping
static bool tutorIsland(int i, Island& L) {
    Hand h;
    if (i == 0) { h.box('#', 0, 0, 0, 2, 0, 4); h.box('#', 3, 0, 3, 4, 0, 4); h.put(0, 1, 1, 0, YP, ZM); h.put(1, 4, 1, 4, YP, 0); }
    if (i == 1) { h.box('#', 0, 0, 0, 2, 2, 2); h.put(0, 1, 3, 0, YP, ZM); h.put(1, 1, 1, 3, ZP, 0); }
    if (i == 2) { h.box('#', 0, 0, 0, 2, 2, 2); h.box('#', 1, 1, 3, 1, 1, 3); h.box('#', 0, 0, 4, 2, 2, 5); h.put(0, 1, 3, 0, YP, ZM); h.put(2, 1, 3, 1, YP, 0); h.put(1, 1, 3, 5, YP, 0); }
    if (i == 3) { h.box('#', 0, 0, 0, 2, 2, 2); h.box('#', 0, 3, 2, 2, 3, 2); h.box('#', 1, 1, 3, 1, 1, 3); h.box('#', 0, 0, 4, 2, 2, 5); h.put(0, 0, 3, 0, YP, ZM); h.put(2, 1, 3, 1, YP, 0); h.put(1, 3, 1, 5, XP, 0); }
    if (i == 4) { h.box('#', 0, 0, 0, 1, 0, 1); h.box('=', 0, 0, 2, 4, 0, 5); h.box('#', 0, 0, 6, 0, 1, 6); h.box('#', 5, 0, 3, 6, 0, 6); h.put(0, 0, 1, 0, YP, ZM); h.put(1, 6, 1, 3, YP, 0); }
    if (i == 5) { h.box('#', 0, 0, 0, 2, 0, 1); h.box('=', 0, 0, 2, 2, 0, 3); h.box('#', 0, 0, 4, 2, 1, 4); h.box('#', 0, 4, 3, 2, 4, 6); h.put(0, 1, 1, 0, YP, ZM); h.put(1, 1, 3, 6, YM, 0); }
    return h.build(L);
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
    return false;
}
static bool isHand(int i) { return i == 0 || i == 1 || i == 6 || i == 7 || i == 12 || i == 18 || i == 24; }
// ---- the houses. dir: which edge of the mat the door is on (-1: not decided), cells: how much room the house takes up, 0 to 2 cells high.
// "gen.exe 0 0 99 homes" picks them: a house may only stand where the shortest way to the door stays just as long, no rule becomes optional and every way out stays open
struct Home { int dir, cells; };
static const Home HOMES[] = {
#include "homes.inc"
};
static bool putHome(Island& L, int dir, int cells) { L.hd = dir; int c = L.nb(L.mat.c, dir); for (int k = 0; k < cells; k++) { if (c < 0 || L.t[c]) return false; L.t[c] = T_HOUSE; L.arg[c] = 0; c = L.nb(c, L.mat.u); } return true; }
static bool loadIsland(int i, Island& L, bool home = true) { bool ok = false; const int slot = i - NTUT; if (slot < 0) ok = tutorIsland(i, L); else if (isHand(slot)) ok = handIsland(slot, L); else for (const GenIsl& g : GEN) if (g.slot == slot) { ok = parseIsland(g.text, L); break; } if (ok) for (int a : L.n) ok &= a + 2 * (PAD - 1) <= MAXD; if (ok) widen(L); if (ok && home && i < (int)(sizeof HOMES / sizeof *HOMES) && HOMES[i].dir >= 0) ok = putHome(L, HOMES[i].dir, HOMES[i].cells); return ok; }
