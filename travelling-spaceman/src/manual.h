// manual.h - the part of the Mailman's Handbook that stays useful: one page for everything he has come across, with a small island on it where it is shown.
// Those islands are played by the real rules (a Game of their own), so a page can't say anything that isn't so. The tutorial's pages are in book.h.
#pragma once
#include "scene.h"
#include "book.h"

enum { E_ROCK, E_DOOR, E_CRATE, E_DITCH, E_EDGE, E_STACK, E_FENCE, E_PARCEL, E_LONG, E_GATE, E_METAL, E_LASER, E_MIRROR, E_LIGHT, E_FIELD, E_SPLIT, E_PANEL, E_N };
// slot: which island's place it takes, for the colors of that street. script: directions as in the self-test (xX right, left; zZ to the front, to the back; y up).
// "!" after one: it has to be refused. ".": a moment's rest
struct Entry { const char* name; int slot; const char* script; const char* what; const char* more[3]; };
static const Entry ENTRIES[E_N] = {
    { "Rock", NTUT, "xxxYYYXXXyyy", "All of it is ground: the top, the sides and the bottom. Walk straight over an edge, you won't fall.", { "You can't climb a step, not even a single one.", "One tile of room is enough for you. You duck by yourself.", 0 } },
    { "Front doors", NTUT + 1, "xxxZ", "Stand on the mat to hand over the mail. Then the red carpet to the next door rolls out.", { "The flag on the mailbox stays up until they got their mail.", "Houses and plants are in the way of everything.", "What's delivered stays delivered, even if you start over." } },
    { "Crates", NTUT + 2, "xxxx!", "Walk into a crate to push it. You can only push, never pull, and only one at a time.", { "The top of a crate is ground.", "Pushed it the wrong way? Z takes back as many moves as you like.", 0 } },
    { "Ditches", NTUT + 3, "xxxxx", "A crate pushed into a ditch fills it, and then you can walk across.", { "You fit into a ditch too, and can push a crate along it.", 0, 0 } },
    { "Over the edge", NTUT + 4, "xxxxx", "A crate pushed over an edge holds on to the next side, just like you.", { "There it makes a step up to places you can't climb to.", "Its sides are ground as well, so you can walk round it.", 0 } },
    { "Stacks", SORTING, "xxxx", "What stands on a crate goes along when that crate is pushed.", { "It goes round an edge in one piece with it.", "If there is no room for what's on top, it stays behind.", 0 } },
    { "Fences", NTUT + 37, "xxx!XXzxx!", "Neither you nor a crate gets past a fence.", { "It stands on the line between two tiles and runs on round the corner.", "From the top of a crate you can walk right over it.", 0 } },
    { "Parcels", NTUT + 47, "xxx", "They are waiting for the parcel, not for you. Push it on to the mat.", { "It moves just like a crate.", "It never gets lost: a step that would lose it is taken back.", 0 } },
    { "Long crates", NTUT + 58, "xxxx", "Two tiles in one piece. One end on the ground holds all of it, so it can stick out over an edge.", { "With no end on the ground it swings round the edge.", "Push it from the end or from the side.", 0 } },
    { "Plates and gates", NTUT + 69, "x!ZXzxxx", "A gate is a fence that opens while something heavy is on its plate. You count too.", { "A gate has as many lamps as its plate has dots.", "If there are several plates of one kind, all have to be held down.", 0 } },
    { "Bare metal", NTUT + 6, "xxyX", "Nothing holds you on bare metal. You drift until something stops you or rock catches you.", { "Crates drift as well.", "On metal you can jump with Space. You land on what is overhead.", "With nothing in the way you are lost, and find yourself back where you were." } },
    { "Lasers and eyes", NTUT + 13, "Z.z.Z.z", "An eye that sees light switches on everything of its color.", { "You block the light, and so does a crate.", "If there are several eyes of one color, all have to see light.", 0 } },
    { "Mirrors", NTUT + 12, "ZZ", "A mirror turns the beam to the side. It is pushed like a crate.", { "It rolls over when it goes round an edge, so the angle changes.", 0, 0 } },
    { "Hard light", NTUT + 18, "xZxxxxx", "A bridge of light is ground, but only while it is switched on.", { "An outline shows where it is going to be.", "Plates and eyes of the same color switch it.", 0 } },
    { "Force fields", NTUT + 19, "x!ZXzxxx", "A force field is a wall until a plate or an eye of its color switches it off.", { "It comes back as soon as the plate is let go.", 0, 0 } },
    { "Pink glass", NTUT + 30, "ZZ", "Pink glass splits a beam. One half goes straight on, the other turns as it does at a mirror.", { "Like a mirror, it rolls over when it goes round an edge.", 0, 0 } },
    { "Gravity panels", NTUT + 24, "xxXXZXzxxxxx", "Panels with moving squares pull, so they hold you like rock. Pale ones are as slippery as metal.", { "Plates and eyes switch them. Some pull until they are switched off.", 0, 0 } },
};
// ---- upgrades. None of them is in the game yet. Once one is, its bit goes into Manual::owned when he gets it, and from then on every page it matters for has a note
// about it. What the notes say is what PLAN.md proposes
enum { UP_ARMS, UP_STOOL, UP_STICKS, UP_LADDER, UP_JUMP, UP_TURN, UP_CLEATS, UP_HOOK, UP_N };
static const char* UPNAME[UP_N] = { "Strong arms", "Step stool", "Walking sticks", "Ladder", "Long jump", "Turntable", "Ice cleats", "Grapple hook" };
struct Note { int entry, up; const char* text; };
static const Note NOTES[] = {
    { E_ROCK, UP_STOOL, "Climbs one step." }, { E_ROCK, UP_LADDER, "Climbs two or three steps." }, { E_ROCK, UP_STICKS, "You can't go round an edge on them." },
    { E_CRATE, UP_ARMS, "Push two in a row." }, { E_CRATE, UP_STOOL, "Gets you on top of a crate." }, { E_CRATE, UP_STICKS, "You can't push while you are on them." }, { E_CRATE, UP_HOOK, "Reels a crate in. The only way to pull." },
    { E_DITCH, UP_JUMP, "Leap over it." }, { E_DITCH, UP_LADDER, "Laid flat it is a bridge." }, { E_STACK, UP_LADDER, "Gets you on top of two crates." }, { E_PARCEL, UP_HOOK, "Reels a parcel in as well." }, { E_PARCEL, UP_JUMP, "You can leap a gap, the parcel can't." },
    { E_LONG, UP_TURN, "Turns it a quarter, so it lies the other way." }, { E_METAL, UP_JUMP, "Needs heavy floor to leap from." }, { E_METAL, UP_HOOK, "Finds no hold on metal." }, { E_MIRROR, UP_TURN, "Turns the mirror, and the beam with it." }, { E_SPLIT, UP_TURN, "Turns the glass, and the beam with it." }, { E_LIGHT, UP_JUMP, "A short gap needs no bridge." },
};

static Mesh g_show[NISL];   // the ground of the little islands
struct Manual {
    Game g; Scene sc; int at = -1; size_t pos = 0; float t = 0, turn = 0, open = 0, age = 0; bool rewind = false, bumped = false; u32 owned = 0;

    static bool shape(int e, Island& L) {
        Hand h; int home = 0; h.put(0, 0, 1, 1, YP, XM); auto start = [&](int x, int y, int z) { h.p[0].x = x; h.p[0].y = y; h.p[0].z = z; }; const int M = planeOf(XP, ZP);
        switch (e) {
        case E_ROCK: h.box('#', 0, 0, 0, 2, 2, 2); start(0, 3, 1); break;
        case E_DOOR: h.box('#', 0, 0, 0, 4, 0, 3); start(0, 1, 2); h.put(1, 3, 1, 1, YP, 0); home = 2; break;
        case E_CRATE: h.box('#', 0, 0, 0, 6, 0, 2); h.put(2, 2, 1, 1, YP, 0); h.put(2, 5, 1, 1, YP, 0); break;
        case E_DITCH: h.box('#', 0, 0, 0, 5, 1, 2); h.box('.', 3, 1, 0, 3, 1, 2); start(0, 2, 1); h.put(2, 1, 2, 1, YP, 0); break;
        case E_EDGE: h.box('#', 0, 0, 0, 3, 2, 2); start(0, 3, 1); h.put(2, 2, 3, 1, YP, 0); break;
        case E_STACK: h.box('#', 0, 0, 0, 6, 0, 2); h.put(2, 2, 1, 1, YP, 0); h.put(2, 2, 2, 1, YP, 0); break;
        case E_FENCE: h.box('#', 0, 0, 0, 5, 0, 3); h.fence(0, 3); h.put(2, 1, 1, 2, YP, 0); break;
        case E_PARCEL: h.box('#', 0, 0, 0, 5, 0, 2); h.put(8, 2, 1, 1, YP, 0); h.put(1, 4, 1, 1, YP, 0); home = 2; break;
        case E_LONG: h.box('#', 0, 0, 0, 4, 2, 2); start(0, 3, 1); h.put(9, 1, 3, 1, YP, XP); break;
        case E_GATE: h.box('#', 0, 0, 0, 6, 0, 3); h.fence(0, 4); h.fence(0, 4, 4, 1, 1, 4, 2, 1, 0); start(3, 1, 1); h.put(5, 2, 1, 2, YP, 0); h.put(2, 2, 1, 1, YP, 0); break;
        case E_METAL: h.box('#', 0, 0, 0, 1, 0, 2); h.box('=', 2, 0, 0, 4, 0, 2); h.box('#', 5, 0, 0, 6, 0, 2); h.box('#', 3, 4, 0, 5, 4, 2); h.put(2, 1, 1, 1, YP, 0); break;
        case E_LASER: h.box('#', 0, 0, 0, 6, 0, 2); h.box('u', 0, 1, 1, 0, 1, 1); h.box('R', 6, 1, 1, 6, 1, 1); h.box('1', 7, 0, 1, 8, 0, 1); h.box('#', 9, 0, 0, 9, 0, 2); start(3, 1, 2); break;
        case E_MIRROR: h.box('#', 0, 0, 0, 6, 0, 4); h.box('u', 0, 1, 1, 0, 1, 1); h.box('R', 3, 1, 0, 3, 1, 0); start(3, 1, 4); h.put(3, 3, 1, 3, YP, M); break;
        case E_LIGHT: h.box('#', 0, 0, 0, 3, 0, 2); h.box('1', 4, 0, 1, 5, 0, 1); h.box('#', 6, 0, 0, 7, 0, 2); start(0, 1, 2); h.put(2, 1, 1, 2, YP, 0); h.put(5, 2, 1, 2, YP, 0); break;
        case E_FIELD: h.box('#', 0, 0, 0, 6, 0, 2); h.box('#', 4, 1, 0, 4, 1, 2); h.box('a', 4, 1, 1, 4, 1, 1); start(3, 1, 1); h.put(5, 2, 1, 2, YP, 0); h.put(2, 2, 1, 1, YP, 0); break;
        case E_SPLIT: h.box('#', 0, 0, 0, 6, 0, 5); h.box('u', 0, 1, 2, 0, 1, 2); h.box('R', 3, 1, 0, 3, 1, 0); h.box('R', 6, 1, 2, 6, 1, 2); start(3, 1, 5); h.put(4, 3, 1, 3, YP, M); break;
        case E_PANEL: h.box('#', 0, 0, 0, 3, 0, 2); h.box('A', 4, 0, 1, 6, 0, 1); h.box('#', 7, 0, 0, 8, 0, 2); start(2, 1, 1); h.put(5, 1, 1, 2, YP, 0); h.put(2, 1, 1, 1, YP, 0); break;
        }
        if (!h.build(L)) return false; widen(L); if (e == E_STACK) L.s0.it[1].c = (u16)L.nb(L.s0.it[0].c, YP); /* two high is outside the grid until it is widened */ if (!home) { L.mat.c = 0; L.index(); } /* no house here */ return !home || putHome(L, ZM, home);
    }
    bool make() {
        World& W = g.W; for (int i = 0; i < NISL; i++) { for (int a = 0; a < 6; a++) W.pl[i].map[a] = W.pl[i].back[a] = a; W.pl[i].o[0] = W.pl[i].o[1] = W.pl[i].o[2] = 0; W.link[i].from = 0; W.rad[i] = 1; W.mid[i] = V(0, 0, 0); g.st[i] = State(); g.st[i].c = GONE; }   // no door on island 0 is ever open, so no carpet comes
        for (int e = 0; e < E_N; e++) { const int i = ENTRIES[e].slot; if (!shape(e, W.isl[i])) return false; const BoxI b = W.boxOf(i, W.pl[i]); const vec3 lo = V((float)b.lo[0], (float)b.lo[1], (float)b.lo[2]), hi = V((float)b.hi[0], (float)b.hi[1], (float)b.hi[2]); W.mid[i] = (lo + hi) * 0.5f; W.rad[i] = len(hi - lo) * 0.5f + 1; }
        sc.demo = true; sc.land = g_show; return true;
    }
    void ground(Builder& b) { for (const Entry& e : ENTRIES) { g_show[e.slot] = b.begin(); b.land(g.W.isl[e.slot]); b.end(g_show[e.slot]); } }
    // everything back to how the page starts
    void begin(int e) {
        const int i = ENTRIES[e].slot; g.finishAnim(); if (at >= 0) g.st[ENTRIES[at].slot].c = GONE; at = e; pos = 0; t = 0; rewind = bumped = false; g.undo.clear(); g.ghosts.clear(); g.fresh(i); g.rung[i] = false; g.door[i] = 0; g.put(i, g.W.isl[i].start); g.stand(i, YP, ZM); g.arrived = g.justRung = -1; for (int k = 0; k < NCH; k++) g.lev[i][k] = (float)(g.pw[i] >> k & 1);
        sc.first = true; sc.wake(); sc.mood = Scene::Mood(); sc.cheer = 9; sc.woke = 9; sc.puffs.clear(); sc.distT = sc.dist = clampf(g.W.rad[i] * 3.1f, 9.5f, 17); sc.pitchT = sc.pitch = 0.62f; turn = age = 0;
    }
    int left() const { return (int)(strlen(ENTRIES[at].script) - pos); }
    // the next letter of the script. False: something went differently from what it says
    bool next() {
        const char* s = ENTRIES[at].script + pos; if (!*s) return true; pos++; bumped = false; if (*s == '.') { bumped = true; return true; } const bool no = s[1] == '!'; if (no) pos++; const int d = (int)(strchr("xXyYzZ", *s) - "xXyYzZ"); const Event e = g.move(d); bumped = no; return e == (no ? E_REFUSED : E_MOVED) && !g.lost;
    }
    // plays it, waits, and takes it all back again, over and over
    void step(float dt) {
        g.tick(dt); age += dt; if (g.justRung >= 0) { sc.cheer = 0; g.justRung = -1; } if (g.busy) { t = 0; return; } t += dt;
        if (rewind) { if (t > 0.09f) { t = 0; if (!g.back()) { rewind = false; pos = 0; } } return; }
        if (left() > 0) { if (t > (!pos ? 0.9f : bumped ? 0.65f : 0.17f)) { t = 0; next(); } } else if (t > 2.2f) { t = 0; rewind = true; g.rung[ENTRIES[at].slot] = false; }
    }
    // the little island, in the upper right part of the picture
    void draw(float dt, int W, int H, bool notes) { const bool tall = at == E_ROCK || at == E_EDGE || at == E_LONG, home = at == E_DOOR || at == E_PARCEL; sc.yawT = turn + 0.28f + 0.16f * sinf(age * 0.35f); if (sc.first) sc.yaw = sc.yawT; sc.distT = sc.dist = clampf(g.W.rad[ENTRIES[at].slot] * 3.1f, 9.5f, 17) * (at == E_EDGE ? 1.6f : tall ? 1.42f :notes ? 1.3f : home ? 1.16f : 1.0f); sc.aside = sc.asideT = notes ? 0.6f : 1.52f; sc.raise = at == E_EDGE ? 0.035f : tall ? 0.1f : home ? 0.105f : 0.115f; sc.build(g, dt, W, H, false, V(0, 0, 0), 60, false); }

    // which pages an island opens
    static u32 pagesOf(const Island& L, int i) {
        u32 b = 0; auto add = [&](int e) { b |= 1u << e; }; if (L.fences) for (int c = 0; c < L.cells(); c++) for (int a = 0; a < 3; a++) { const int v = L.fence(c, a); if (v == F_FENCE) add(E_FENCE); if (v >= F_GATE) add(E_GATE); } if (!L.pads.empty()) add(E_GATE); if (i >= SORTING) add(E_STACK);
        for (int c = 0; c < L.cells(); c++) switch (L.t[c]) { case T_METAL: add(E_METAL); break; case T_BRIDGE: add(E_LIGHT); break; case T_DOOR: add(E_FIELD); break; case T_GRAV: case T_ANTI: add(E_PANEL); break; case T_EMIT: case T_RECV: add(E_LASER); break; }
        for (int k = 0; k < L.s0.n; k++) { const Item& m = L.s0.it[k]; if (m.l) add(E_LONG); if (m.k == I_PARCEL) add(E_PARCEL); if (m.k == I_MIRROR) add(E_MIRROR); if (m.k == I_SPLIT) add(E_SPLIT); } return b;
    }
    u32 has[NISL] = {}; bool looked = false;
    // everything he has come across on this trip, as bits
    u32 known(const Game& w) {
        if (!looked) { looked = true; for (int i = 1; i < NISL; i++) has[i] = pagesOf(w.W.isl[i], i); } u32 b = 1u << E_ROCK | 1u << E_DOOR | 1u << E_CRATE; for (int i = 1; i < NISL; i++) if (w.seen[i]) b |= has[i] | 1u << E_DITCH | 1u << E_EDGE;
        if (w.xrung[D_GAP] || w.xrung[D_DITCH]) b |= 1u << E_DITCH; if (w.xrung[D_STEP] || w.xrung[D_FAR]) b |= 1u << E_EDGE; if (w.xrung[D_WIDE] || w.xrung[D_TOP]) b |= 1u << E_STACK; return b;
    }

    // ---- the pages. The list on the left, what the page says at the bottom
    static constexpr float LX = 40, LY = 34, LW = 340, LH = 652, ROW = 31, TOP = LY + 74, TX = 420;
    static void paper(Ui& ui, float x, float y, float w, float h) { ui.box(x + 6, y + 8, w, h, 10, fade(C_INK, 0.55f)); ui.box(x + 4, y + 4, w, h, 10, rgba(0.86f, 0.79f, 0.66f)); ui.box(x, y, w, h, 10, C_CREAM); }
    bool noted() const { for (const Note& n : NOTES) if (n.entry == at && owned >> n.up & 1) return true; return false; }
    // returns the page whose line the pointer is on, or -1
    int pages(Ui& ui, u32 kn, u32 read, float mx, float my, float time) {
        const float W = ui.W; int hit = -1; paper(ui, LX, LY, LW, LH); ui.box(LX, LY, 14, LH, 7, C_TEAL); for (int k = 0; k < 7; k++) ui.box(LX + 4, LY + LH * (0.08f + 0.135f * k), 5, 12, 2.5f, C_CREAM); ui.text(LX + 32, LY + 22, 16, "The Mailman's Handbook", C_INK); ui.text(LX + 32, LY + 48, 10, "Everything you have come across so far", C_TEAL);
        int n = 0, more = 0; for (int e = 0; e < E_N; e++) { if (!(kn >> e & 1)) { more++; continue; } const float y = TOP + n++ * ROW; const bool s = e == at; if (mx >= LX + 20 && mx < LX + LW - 10 && my >= y && my < y + ROW) hit = e; if (s) ui.box(LX + 22, y, LW - 34, ROW - 3, 7, C_ORANGE); else if (hit == e) ui.box(LX + 22, y, LW - 34, ROW - 3, 7, fade(C_GOLD, 0.35f)); ui.text(LX + 36, y + 8, 13.5f, ENTRIES[e].name, s ? C_CREAM : C_INK); if (!(read >> e & 1)) { ui.burst(LX + LW - 40, y + 14, 14, 8, 0.45f, time * 0.4f, C_GOLD); ui.text(LX + LW - 60, y + 10, 10, "new", s ? C_CREAM : C_TEAL, 2); } }
        if (more) { char b[64]; snprintf(b, sizeof b, more == 1 ? "1 page is still blank" : "%d pages are still blank", more); ui.text(LX + 36, TOP + n * ROW + 9, 11, b, fade(C_INK, 0.5f)); }
        ui.text(LX + 32, LY + LH - 21, 10, "Up, down: turn the page    Esc: back", C_TEAL);
        const Entry& e = ENTRIES[at]; const float w = W - TX - 40, h = cardHigh(ui, at, w), y = LY + LH - h; paper(ui, TX, y, w, h); ui.box(TX, y, w, 9, 4, C_TEAL); ui.text(TX + 28, y + 26, 21, e.name, C_INK); float Y = y + 64; Y += ui.wrap(TX + 28, Y, 14, w - 56, e.what, C_INK) * 26.6f + 4;
        for (const char* m : e.more) if (m) { ui.burst(TX + 36, Y + 6, 8, 8, 0.4f, 0, C_ORANGE); Y += ui.wrap(TX + 54, Y, 12, w - 82, m, C_INK) * 22.8f + 2; }
        if (noted()) { const float nw = 262, x = W - 40 - nw, nh = notesHigh(ui, at, owned, nw); paper(ui, x, LY, nw, nh); ui.box(x, LY, nw, 9, 4, C_ORANGE); ui.text(x + 20, LY + 22, 13, "With your upgrades", C_INK); float q = LY + 52; for (const Note& k : NOTES) if (k.entry == at && owned >> k.up & 1) { ui.text(x + 20, q, 12, UPNAME[k.up], C_ORANGE); q += 20; q += ui.wrap(x + 20, q, 11, nw - 36, k.text, C_INK) * 20.9f + 8; } }
        return hit;
    }
    static float cardHigh(Ui& ui, int e, float w) { float h = 64 + ui.wrap(0, 0, 14, w - 56, ENTRIES[e].what, 0, 0, false) * 26.6f + 4 + 12; for (const char* m : ENTRIES[e].more) if (m) h += ui.wrap(0, 0, 12, w - 82, m, 0, 0, false) * 22.8f + 2; return h; }
    static float notesHigh(Ui& ui, int e, u32 own, float w) { float h = 58; for (const Note& k : NOTES) if (k.entry == e && own >> k.up & 1) h += 28 + ui.wrap(0, 0, 11, w - 36, k.text, 0, 0, false) * 20.9f; return h; }
};
