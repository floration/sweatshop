// lab_sim.h - the rules of the test lab: every ground, block, machine and tool from PLAN.md, all in one small simulation.
// It is separate from sim.h on purpose. The 43 doors keep playing by the old rules until it is decided which of these stay.
// Whatever happens is also put into words here, so what the lab says about a room is always what really happened in it.
#pragma once
#include "world.h"

// what a tile is made of. The first 18 are the grounds
enum Ground : u8 { G_NONE, G_ROCK, G_METAL, G_MOSS, G_ICE, G_SNOW, G_THIN, G_DUST, G_GOO, G_SPIKE, G_LAVA, G_ACID, G_WATER, G_RIVER, G_BELT, G_COALS, G_GLASS, G_RUBBER, G_LODE,
    G_RAFT, G_LIGHT, G_PANEL, G_TURNER, G_LASER, G_SUN, G_EYE, G_FAN, G_FIELD, G_PULL, G_SLICK, G_ROUND };
static const int NGROUND = 18;
// everything that can move
enum Body : u8 { B_HIM, B_CLONE, B_GHOST, B_WOOD, B_PACKAGE, B_STONE, B_IRON, B_ICE, B_HONEY, B_GLASS, B_RUBBER, B_SPONGE, B_MAGNET, B_BOMB, B_BARREL, B_BALLOON, B_MIRROR, B_PRISM, B_SPIKED, B_LONG, B_CORNER, B_TIED, B_N };
static const int NCARGO = B_N - B_WOOD;
enum Object : u8 { O_NONE, O_PLATE, O_SPRING, O_TELE };
enum Rail : u8 { R_RAIL, R_GATE, R_FLAP };
enum Machine : u8 { MC_PLATE, MC_LASER, MC_SUN, MC_LIGHT, MC_FIELD, MC_PANEL, MC_RAIL, MC_GATE, MC_FLAP, MC_TURNER, MC_SPRING, MC_FAN, MC_TELE, MC_N };
enum Tool : u8 { TL_STRONG, TL_STICKS, TL_CLEATS, TL_JUMP, TL_HOOK, TL_TURN, TL_STOOL, TL_LADDER, TL_N, TL_MUSCLE };   // muscle: lent in rooms with a stone, so it can be pushed at all

static const char* GN[NGROUND + 1] = { "", "regular ground", "bare metal", "wet moss", "ice", "snow", "thin ice", "dust", "goo", "spikes", "lava", "acid", "still water", "flowing water", "the belt", "hot coals", "the glass floor", "rubber", "the magnetic floor" };
static const char* GT[NGROUND + 1] = { "", "Regular ground", "Bare metal", "Wet moss", "Ice", "Snow", "Thin ice", "Dust", "Goo", "Spikes", "Lava", "Acid", "Still water", "Flowing water", "Belt", "Hot coals", "Glass floor", "Rubber", "Magnetic floor" };
static const char* BN[B_N] = { "you", "your clone", "the ghost", "the wooden case", "the package", "the stone", "the iron block", "the ice block", "the honey block", "the glass block", "the rubber block", "the sponge", "the magnet", "the bomb", "the barrel", "the balloon", "the mirror", "the pink glass", "the spiked case", "the long block", "the corner block", "the tied case" };
static const char* BT[B_N] = { "You", "Clone", "Ghost", "Wooden case", "Package", "Stone", "Iron block", "Ice block", "Honey block", "Glass block", "Rubber block", "Sponge", "Magnet", "Bomb", "Barrel", "Balloon", "Mirror", "Pink glass", "Spiked case", "Long block", "Corner block", "Tied case" };
static const char* MT[MC_N] = { "Plate", "Laser", "Hot sunbeam", "Hard light", "Force field", "Gravity panel", "Railing", "Gate", "One-way flap", "Turner", "Spring", "Fan", "Teleporter" };
static const char* TT[TL_N] = { "Strong arms", "Walking sticks", "Ice cleats", "Long jump", "Grapple hook", "Turntable", "Step stool", "Ladder" };

static const int LX = 13, LY = 9, LZ = 7, LC = LX * LY * LZ, LB = 10; static const u8 STUCK_FOR_GOOD = 255, NO_FLOW = 6;
static inline int lat(int x, int y, int z) { return (z * LY + y) * LX + x; }
static inline void lxyz(int c, int* p) { p[0] = c % LX; p[1] = c / LX % LY; p[2] = c / LX / LY; }
static inline vec3 lpos(int c) { int p[3]; lxyz(c, p); return V((float)p[0], (float)p[1], (float)p[2]); }
static inline int lnb(int c, int d) { if (c < 0) return -1; int p[3]; lxyz(c, p); static const int N[3] = { LX, LY, LZ }; const int a = d >> 1; p[a] += d & 1 ? -1 : 1; return p[a] < 0 || p[a] >= N[a] ? -1 : lat(p[0], p[1], p[2]); }

struct LBody { u8 kind, n, up, ox, oy, stuck, grp, gone; u16 c[4]; };   // ox, oy: where its own right and top point now. grp: what is glued together shares a number
struct LState { u8 t[LC], a[LC], ex[LC], inf[LC]; LBody b[LB]; u8 nb, nt, ni, on, dead, hist[3]; u16 trail[48], steps; };
struct LEdge { u16 c; u8 d, k, ch; };
struct LBeam { vec3 a, b; bool hot; };
enum LHow : u8 { L_MOVE, L_WRAP, L_TURN, L_JUMP, L_CHANGE };
struct LFrame { LState s; float dur; u8 how; };
struct Room {
    std::string key, title, text, script; int table = 0, row = 0, col = 0, pa = -1, pb = -1; bool special = false; u8 o[LC], oa[LC]; int tele[2] = { -1, -1 }; std::vector<LEdge> e; u32 tools = 0; bool rot = false; LState s0;
    Room() { memset(o, 0, sizeof o); memset(oa, 0, sizeof oa); memset(&s0, 0, sizeof s0); memset(s0.hist, 255, sizeof s0.hist); }
    void box(int g, int x0, int y0, int z0, int x1, int y1, int z1, int a = 0) { for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { s0.t[lat(x, y, z)] = (u8)g; s0.a[lat(x, y, z)] = (u8)a; } }
    int put(int k, int x, int y, int z, int ox = -1) {
        LBody& b = s0.b[s0.nb]; memset(&b, 0, sizeof b); b.kind = (u8)k; b.up = b.oy = YP; b.n = 1; b.c[0] = (u16)lat(x, y, z); b.ox = (u8)(ox >= 0 ? ox : k <= B_GHOST ? ZM : k == B_MIRROR || k == B_PRISM || k == B_BARREL ? ZP : XP);
        if (k == B_LONG || k == B_CORNER) { b.n = k == B_LONG ? 2 : 3; b.c[1] = (u16)lat(x + 1, y, z); if (k == B_CORNER) b.c[2] = (u16)lat(x + 1, y, z + 1); } return s0.nb++;
    }
};

struct LabSim {
    enum { N_NONE, N_IN, N_FREE, N_ICE, N_HOLD };
    const Room* R = 0; LState s; std::vector<LFrame>* rec = 0; std::vector<std::string>* log = 0; bool special = false; std::vector<LBeam>* beams = 0; int depth = 0;

    // ---- putting it into words. @ is the thing, $ the other one, {a|b} is a for you and b for everything else
    void say(int k, const char* p, int sp = 0, const char* other = "") {
        special |= sp != 0; if (!log) return; std::string o; for (; *p; p++) { if (*p == '@') o += BN[k]; else if (*p == '$') o += other; else if (*p == '{') { std::string x, y; for (p++; *p != '|'; p++) x += *p; for (p++; *p != '}'; p++) y += *p; o += k == B_HIM ? x : y; } else o += *p; }
        bool first = true; for (char& c : o) { if (first && c != ' ') { c = (char)toupper(c); first = false; } else if (c == '.') first = true; } if (sp) o = "!" + o; /* the lab takes the mark off again */ for (const std::string& q : *log) if (q == o) return; log->push_back(o);
    }
    void snap(float dur, int how = L_MOVE) { if (!rec || rec->size() > 400) return; LFrame f; f.s = s; f.dur = dur; f.how = (u8)how; rec->push_back(f); }
    bool tool(int t) const { return R->tools >> t & 1; }

    // ---- what is where
    int bodyAt(int c) const { for (int i = 0; i < s.nb; i++) if (!s.b[i].gone) for (int k = 0; k < s.b[i].n; k++) if (s.b[i].c[k] == c) return i; return -1; }
    bool lit(int ch) const { return s.on >> ch & 1; }
    bool solid(int c) const { const int t = s.t[c]; return t == G_LIGHT ? lit(s.a[c]) : t == G_FIELD ? !lit(s.a[c]) : t != 0; }
    static bool heavy(int k) { return k == B_STONE || k == B_IRON || k == B_MAGNET; }
    static bool light(int k) { return k == B_BALLOON || k == B_GHOST; }
    static bool liquid(int g) { return g >= G_LAVA && g <= G_RIVER; }
    static bool burns(int k) { return k == B_WOOD || k == B_PACKAGE || k == B_RUBBER || k == B_SPONGE || k == B_BARREL || k == B_BALLOON || k == B_SPIKED || k == B_LONG || k == B_CORNER || k == B_TIED; }
    static int face(const LBody& b, int u) { // what the side of a block that points to u is like to stand on
        switch (b.kind) { case B_HIM: case B_CLONE: case B_GHOST: case B_BALLOON: return 0; case B_IRON: return G_METAL; case B_MAGNET: return G_LODE; case B_ICE: return G_ICE; case B_HONEY: return G_GOO; case B_GLASS: return G_GLASS; case B_RUBBER: return G_RUBBER; case B_BARREL: return (b.ox >> 1) == (u >> 1) ? G_ROCK : G_ROUND; case B_SPIKED: return u == b.oy || u == b.ox ? G_SPIKE : G_ROCK; } return G_ROCK;
    }
    int surf(int f, int u, const bool* self = 0) const {
        if (f < 0) return 0; const int j = bodyAt(f); if (j >= 0) return self && self[j] ? 0 : face(s.b[j], u); const int g = s.t[f]; if (!solid(f)) return 0;
        switch (g) { case G_PANEL: return lit(s.a[f]) ? G_PULL : G_SLICK; case G_RAFT: case G_LIGHT: case G_LASER: case G_SUN: case G_EYE: case G_FAN: case G_FIELD: return G_ROCK; } return g;
    }
    // how that ground treats this thing. d: the way it is moving
    int act(const LBody& b, int g, int d) const {
        const int k = b.kind; const bool man = k <= B_CLONE; if (!g) return N_NONE; if (g == G_PULL) return N_HOLD; if (k == B_BALLOON) return N_NONE; if (k == B_GHOST) return N_HOLD; if (g == G_SLICK) return N_FREE; if (k == B_HIM && tool(TL_STICKS)) return N_HOLD;
        if (liquid(g)) return N_IN; if (g == G_ROUND) return N_FREE; if (g == G_METAL) return man || k == B_MAGNET || k == B_HONEY ? N_HOLD : N_FREE; const bool cleats = k == B_HIM && tool(TL_CLEATS); if (g == G_MOSS && man) return cleats ? N_HOLD : N_FREE; if (g == G_ICE || g == G_THIN) return k == B_HONEY || cleats ? N_HOLD : N_ICE;
        if (d >= 0 && g != G_GOO && g != G_SNOW && g != G_COALS) { if (k == B_ICE) return N_ICE; if (k == B_BARREL && g != G_MOSS && (b.ox >> 1) != (d >> 1) && (b.ox >> 1) != (b.up >> 1)) return N_ICE; } return N_HOLD;
    }
    typedef bool Set[LB];
    void rigid(int i, Set m) const { memset(m, 0, sizeof(Set)); m[i] = true; if (s.b[i].grp) for (int j = 0; j < s.nb; j++) if (!s.b[j].gone && s.b[j].grp == s.b[i].grp) m[j] = true; }
    struct Touch { int act, g, f, i; };
    // the firmest hold any part of the set has. f: the floor under it, the one furthest along d if there are several
    Touch touch(const Set m, int d) const {
        Touch r = { N_NONE, 0, -1, -1 }; float best = -1e9f; for (int i = 0; i < s.nb; i++) if (m[i] && !s.b[i].gone) for (int k = 0; k < s.b[i].n; k++) { const int f = lnb(s.b[i].c[k], opp(s.b[i].up)), g = surf(f, s.b[i].up, m), a = act(s.b[i], g, d); if (a == N_NONE) continue; const float along = d >= 0 ? dot(lpos(f), dirv(d)) : 0; if (a > r.act || (a == r.act && along > best)) { r = { a, g, f, i }; best = along; } } return r;
    }
    Touch rest(int i) const { Set m; rigid(i, m); return touch(m, -1); }
    bool standsOn(int f) const { for (int i = 0; i < s.nb; i++) if (!s.b[i].gone && !light(s.b[i].kind)) for (int k = 0; k < s.b[i].n; k++) if (lnb(s.b[i].c[k], opp(s.b[i].up)) == f) return true; return false; }
    // a railing stands on the line between two tiles and only stops what goes along the ground
    bool railed(int i, int d) const {
        const LBody& b = s.b[i]; if (b.kind == B_BALLOON || (b.kind == B_HIM && tool(TL_STICKS))) return false;
        for (int k = 0; k < b.n; k++) { const int c = b.c[k], q = lnb(c, d); if (!surf(lnb(c, opp(b.up)), b.up)) continue; for (const LEdge& e : R->e) { const bool fwd = e.c == c && e.d == d, bwd = q >= 0 && e.c == q && e.d == opp(d); if (!fwd && !bwd) continue; if (e.k == R_GATE && lit(e.ch)) continue; if (e.k == R_FLAP && fwd) continue; return true; } } return false;
    }

    // ---- things ending
    void lose(int i) { LBody& b = s.b[i]; b.gone = 1; b.grp = 0; if (b.kind == B_HIM) s.dead = 1; }
    void explode(int i) {
        const int c = s.b[i].c[0]; lose(i); say(B_BOMB, "The bomb blows away the six tiles around it, ground and cases alike."); int at[7] = { c }; for (int d = 0; d < 6; d++) at[d + 1] = lnb(c, d);
        for (int q : at) if (q >= 0) { const int t = s.t[q]; if (t <= NGROUND || t == G_RAFT) s.t[q] = 0; const int j = bodyAt(q); if (j < 0) continue; const int k = s.b[j].kind; if (k == B_BOMB) explode(j); else if (heavy(k)) say(k, "@ {survive|survives} the blast.", 1); else if (k != B_GHOST) { lose(j); say(k, "@ {are|is} caught in the blast."); } } snap(0.25f, L_CHANGE);
    }
    // the set has come to a tile: glass gives way, spikes prick, coals burn. False if nothing of it is left
    bool arrive(const Set m) {
        bool left = false; for (int i = 0; i < s.nb; i++) if (m[i] && !s.b[i].gone) { LBody& b = s.b[i]; const int k = b.kind; const bool sticks = k == B_HIM && tool(TL_STICKS);
            for (int q = 0; q < b.n && !b.gone; q++) {
                const int f = lnb(b.c[q], opp(b.up)), g = surf(f, b.up, m), j = f < 0 ? -1 : bodyAt(f); if (!g) continue; if (sticks) { if (g != G_ROCK) say(k, "On sticks you stand above it, whatever it is. You can't push from up there.", 1); continue; } if (k == B_GHOST) continue;
                if (g == G_SPIKE) { if (k == B_HIM || k == B_CLONE) { lose(i); say(k, "The spikes get @.", 1); } else if (k == B_PACKAGE || k == B_BALLOON) { lose(i); say(k, "@ bursts on the spikes.", 1); } else say(k, "@ rests on the spikes unharmed."); }
                else if (g == G_GLASS && heavy(k)) { if (j >= 0) lose(j); else s.t[f] = 0; say(k, "@ is too heavy for glass and breaks it.", 1); snap(0.12f, L_CHANGE); }
                else if (g == G_COALS && k != B_BALLOON) { if (k == B_HIM || k == B_CLONE) say(k, "@ can run across the coals, but waiting on them burns {you|it}.", 1); else if (k == B_BOMB) { say(k, "The coals set @ off.", 1); explode(i); } else if (k == B_ICE) { lose(i); s.t[f] = G_ROCK; say(k, "@ melts and puts the coals out. Regular ground is left.", 1); } else if (k == B_HONEY) { lose(i); say(k, "@ melts away on the coals.", 1); } else if (burns(k)) { lose(i); say(k, "@ burns up on the coals.", 1); } else say(k, "@ stands on the coals unharmed."); }
                else if (g == G_GOO && k != B_BALLOON && k != B_HONEY && !b.stuck) { b.stuck = 1; say(k, "@ {are|is} stuck in the goo. The first pull only gets {you|it} loose, the second one moves {you|it}."); }
                else if (g == G_LODE && (k == B_IRON || k == B_MAGNET)) { b.stuck = STUCK_FOR_GOOD; say(k, "@ sticks to the magnet for good. Nothing pushes it off again.", 1); }
                else if (g == G_PULL && k == B_BALLOON) say(k, "The panel is strong enough to hold even @.", 1);
            }
            left |= !b.gone; } return left;
    }
    // sinking, floating, dissolving
    void sink(const Set m) {
        for (int i = 0; i < s.nb; i++) if (m[i] && !s.b[i].gone) { const LBody b = s.b[i]; const int k = b.kind; int g = 0, at = -1; for (int q = 0; q < b.n; q++) { const int f = lnb(b.c[q], opp(b.up)); if (f >= 0 && liquid(s.t[f]) && bodyAt(f) < 0) { g = s.t[f]; at = f; } } if (!g) continue;
            const bool wet = g == G_WATER || g == G_RIVER; if (k <= B_CLONE) { lose(i); say(k, g == G_LAVA ? "The lava gets @." : g == G_ACID ? "The acid gets @." : "@ can't swim.", 1); continue; }
            if (wet && k == B_SPONGE) { std::vector<int> st(1, at); int n = 0; while (!st.empty()) { const int c = st.back(); st.pop_back(); if (c < 0 || (s.t[c] != G_WATER && s.t[c] != G_RIVER)) continue; s.t[c] = 0; n++; for (int d = 0; d < 6; d++) st.push_back(lnb(c, d)); } s.b[i].c[0] = (u16)at; s.b[i].grp = 0; say(k, n > 1 ? "The sponge drinks the whole pool dry and drops into the empty bed." : "The sponge drinks it dry and drops into the hole.", 1); snap(0.3f); continue; }
            int to = -1; if (g == G_LAVA) { if (k == B_BOMB) { say(k, "The lava sets @ off.", 1); explode(i); continue; } if (k == B_PACKAGE || k == B_SPONGE || k == B_RUBBER) say(k, "@ burns up in the lava.", 1); else if (k == B_HONEY) say(k, "@ melts away in the lava.", 1); else if (k == B_IRON || k == B_MAGNET) { to = G_METAL; say(k, "@ melts into the lava and leaves a tile of bare metal.", 1); } else { to = G_ROCK; say(k, k == B_ICE ? "@ cools the lava. Both turn into regular ground." : "@ sinks into the lava and turns into regular ground.", 1); } }
            else if (g == G_ACID) { if (k == B_GLASS) { to = G_GLASS; say(k, "Acid does nothing to glass. @ sinks in and becomes a glass floor.", 1); } else say(k, "The acid eats @ and stays as it was.", 1); }
            else { if (k == B_STONE) { to = G_ROCK; say(k, "@ sinks and fills the water up to the top.", 1); } else if (k == B_IRON || k == B_MAGNET) { to = G_METAL; say(k, "@ sinks and leaves a tile of bare metal.", 1); } else if (k == B_ICE) { to = G_ICE; say(k, "@ freezes the water it falls into.", 1); } else if (k == B_GLASS || k == B_MIRROR || k == B_PRISM) { to = G_GLASS; say(k, "@ sinks and leaves a glass floor.", 1); } else if (k == B_HONEY) { to = G_GOO; say(k, "@ spreads out on the water as a tile of goo.", 1); } else { to = G_RAFT; if (k == B_BOMB) say(k, "Wet, @ is harmless. It floats, and you can walk on it.", 1); else say(k, "@ floats with its top level with the ground, so you can walk on it.", 1); } }
            for (int q = 0; q < b.n; q++) { const int f = lnb(b.c[q], opp(b.up)); if (f < 0 || !liquid(s.t[f]) || to < 0) continue; const int flow = s.t[f] == G_RIVER ? s.a[f] : NO_FLOW; s.t[f] = (u8)to; s.ex[f] = (u8)k; if (to == G_RAFT) s.a[f] = (u8)flow; } lose(i); snap(0.22f, L_CHANGE); }
    }

    // ---- moving
    // Everything resting on the set comes along. What has no room is left behind
    void riders(const Set m, Set all) const { memcpy(all, m, sizeof(Set)); for (bool more = true; more;) { more = false; for (int i = 0; i < s.nb; i++) if (!all[i] && !s.b[i].gone && !light(s.b[i].kind)) { bool on = false, off = false; for (int k = 0; k < s.b[i].n; k++) { const int f = lnb(s.b[i].c[k], opp(s.b[i].up)); if (!surf(f, s.b[i].up)) continue; const int j = bodyAt(f); if (j == i) continue; if (j >= 0 && all[j]) on = true; else off = true; } if (on && !off) { all[i] = true; more = true; } } } }
    struct Hit { int tile, body; bool out; };
    // can the set be where to() says? ign: what moves along and isn't in the way
    template<class F> bool room(const Set m, const Set ign, F to, Hit* h) const {
        bool ok = true; for (int i = 0; i < s.nb; i++) if (m[i] && !s.b[i].gone) for (int k = 0; k < s.b[i].n; k++) { const int q = to(s.b[i].c[k]); if (q < 0) { if (h) h->out = true; continue; } if (solid(q)) { if (h) h->tile = q; ok = false; continue; } const int j = bodyAt(q); if (j >= 0 && !ign[j]) { if (h) h->body = j; ok = false; } } return ok;
    }
    // moves the set and its riders. False: in the way, see h
    template<class F> bool carry(const Set m, F to, Hit* h, int u = -1, int d = -1) {
        Set all; riders(m, all); for (bool more = true; more;) { more = false; for (int i = 0; i < s.nb; i++) if (all[i] && !m[i]) { Set one = {}; one[i] = true; if (room(one, all, to, 0)) continue; all[i] = false; more = true; for (int j = 0; j < s.nb; j++) if (all[j] && !m[j]) { bool on = s.b[j].grp && s.b[j].grp == s.b[i].grp; for (int k = 0; k < s.b[j].n; k++) { const int f = lnb(s.b[j].c[k], opp(s.b[j].up)); on |= f >= 0 && bodyAt(f) == i; } if (on) all[j] = false; } say(s.b[i].kind, "@ {have|has} no room and {are|is} left behind.", 1); } }
        if (!room(m, all, to, h)) return false; int rode = -1; for (int i = 0; i < s.nb; i++) if (all[i]) { LBody& b = s.b[i]; for (int k = 0; k < b.n; k++) { const int q = to(b.c[k]); if (q < 0) { if (!b.gone) { lose(i); say(b.kind, "@ {drift|drifts} off into space.", b.kind != B_HIM); } } else b.c[k] = (u16)q; } if (u >= 0) { if (b.kind != B_TIED) b.up = (u8)turnDir(b.up, u, d); b.ox = (u8)turnDir(b.ox, u, d); b.oy = (u8)turnDir(b.oy, u, d); } if (!m[i]) rode = i; }
        if (rode >= 0) say(s.b[rode].kind, "@ {ride|rides} along."); return true;
    }
    void trod(const std::vector<int>& floor, int k) { for (int f : floor) if (f >= 0 && !standsOn(f)) { if (s.t[f] == G_DUST) { s.t[f] = 0; say(k, "The dust crumbles away behind @."); } else if (s.t[f] == G_SNOW) { s.t[f] = G_ICE; say(k, "Snow stops whatever comes, but is pressed into ice as soon as @ {leave|leaves}."); } else if (s.t[f] == G_THIN) { s.t[f] = G_WATER; say(k, "The thin ice breaks up behind @. Water is left.", 0); } } }
    void turnBody(int i, int pivot) { // a quarter turn on the spot, clockwise from above
        LBody& b = s.b[i]; const int u = b.up; auto q = [&](int v) { return (v >> 1) == (u >> 1) ? v : crossDir(v, u); }; if (b.n > 1) { u16 n[4]; int p[3]; lxyz(pivot, p); for (int k = 0; k < b.n; k++) { int c[3]; lxyz(b.c[k], c); vec3 r = V((float)(c[0] - p[0]), (float)(c[1] - p[1]), (float)(c[2] - p[2])), w = cross(r, dirv(u)) + dirv(u) * dot(r, dirv(u)); const int x = p[0] + (int)lroundf(w.x), y = p[1] + (int)lroundf(w.y), z = p[2] + (int)lroundf(w.z); if (x < 0 || y < 0 || z < 0 || x >= LX || y >= LY || z >= LZ) return; n[k] = (u16)lat(x, y, z); const int j = bodyAt(n[k]); if (solid(n[k]) || (j >= 0 && j != i)) { say(b.kind, "@ has no room to turn.", 1); return; } } memcpy(b.c, n, sizeof n); }
        b.ox = (u8)q(b.ox); b.oy = (u8)q(b.oy); say(b.kind, "@ {turn|turns} a quarter on the spot.", b.kind == B_LONG || b.kind == B_CORNER || b.kind == B_MIRROR || b.kind == B_PRISM || b.kind == B_BARREL || b.kind == B_SPIKED); snap(0.22f, L_TURN);
    }
    // it was moving and ran into something. 0: stop, 1: bounce, 2: the way is clear now, 3: nothing left of it
    int impact(const Set m, const Hit& h, int d) {
        int i = -1; for (int k = 0; k < s.nb; k++) if (m[k] && !s.b[k].gone && (i < 0 || s.b[k].kind == B_BOMB || s.b[k].kind == B_RUBBER)) i = k; if (i < 0) return 3; const int k = s.b[i].kind, j = h.body, kj = j >= 0 ? s.b[j].kind : -1;
        if (k == B_BOMB || kj == B_BOMB) { say(k, "A knock is enough to set the bomb off.", k == B_WOOD || kj == B_WOOD || heavy(k) || (kj >= 0 && heavy(kj)) || k == kj); explode(k == B_BOMB ? i : j); return s.b[i].gone ? 3 : 2; }
        if (kj == B_SPIKED && face(s.b[j], opp(d)) == G_SPIKE && (k == B_PACKAGE || k == B_BALLOON || k == B_HIM || k == B_CLONE)) { lose(i); say(k, "@ {run|runs} into the spikes.", 1); return 3; }
        if (k == B_SPIKED && j >= 0 && face(s.b[i], d) == G_SPIKE && (kj == B_PACKAGE || kj == B_BALLOON || kj == B_HIM || kj == B_CLONE)) { lose(j); say(kj, "@ {are|is} run through by the spikes.", 1); return 2; }
        if (kj == B_GLASS && heavy(k)) { lose(j); say(k, "@ smashes the glass and keeps going.", 1); snap(0.1f, L_CHANGE); return 2; } if (k == B_GLASS && kj >= 0 && heavy(kj)) { lose(i); say(k, "@ shatters against $.", 1, BN[kj]); snap(0.1f, L_CHANGE); return 3; }
        if (k == B_RUBBER || kj == B_RUBBER || (j < 0 && h.tile >= 0 && s.t[h.tile] == G_RUBBER)) { if (k == B_HONEY || kj == B_HONEY) return 0; say(k, "@ {bounce|bounces} straight back.", k == B_WOOD || kj == B_WOOD || k == kj); return 1; }
        if ((k == B_IRON && kj == B_MAGNET) || (k == B_MAGNET && kj == B_IRON)) say(k, "@ snaps on to $.", 1, BN[kj]); else if (j >= 0) say(k, "@ {stop|stops} against $.", 0, BN[kj]); return 0;
    }
    void words(int k, const Touch& t) { // what the ground just did to it
        if (t.act == N_FREE) { if (t.g == G_ROUND) say(k, "@ {slip|slips} off the round barrel.", 1); else if (t.g == G_SLICK) say(k, "While the panel is off, @ {slide|slides} across it."); else say(k, t.g == G_MOSS ? "@ {slip|slips} on the moss and can't stop until something is in the way or other ground catches {you|it}." : "The metal doesn't hold @. {You go|It goes} straight on until something is in the way or other ground catches {you|it}."); }
        else if (t.act == N_ICE) { if (t.g == G_ICE || t.g == G_THIN) say(k, "@ {slide|slides} over the ice, round edges too, until something is in the way or other ground stops {you|it}."); else say(k, k == B_BARREL ? "@ rolls on and on over firm ground. Pushed from its end it only moves one tile." : "@ slides over any firm ground until something is in the way."); }
        else if (t.act == N_HOLD) { if (t.g == G_METAL) say(k, k <= B_CLONE ? "@ {walk|walks} on bare metal as if it were regular ground." : "@ sticks to the metal and doesn't slide.", 1); else if ((t.g == G_ICE || t.g == G_THIN) && k == B_HONEY) say(k, "@ is too sticky to slide on ice.", 1); else if (k == B_HIM && tool(TL_CLEATS) && (t.g == G_ICE || t.g == G_THIN || t.g == G_MOSS)) say(k, "With cleats on you stop wherever you like.", 1); else if (t.g == G_MOSS && k == B_BARREL) say(k, "The moss stops @ from rolling.", 1); else if (t.g == G_MOSS && k > B_GHOST) say(k, "The moss holds @ like regular ground."); else if (t.g == G_SNOW && (k == B_ICE || k == B_BARREL)) say(k, "Snow stops even @.", 1); else if (t.g == G_PULL) say(k, "The panel is on and holds @.", k == B_ICE || k == B_BARREL); }
    }
    // One push. Goes on until something holds it or is in the way. 0: didn't budge, 1: moved, 2: a step went by, but it stayed
    int travel(int i, int d) {
        if (s.b[i].gone || depth > 6) return 0; Set m; rigid(i, m); const int k = s.b[i].kind; for (int j = 0; j < s.nb; j++) if (m[j]) { if (s.b[j].stuck == STUCK_FOR_GOOD) return 0; if (s.b[j].stuck) { s.b[j].stuck = 0; return 2; } }
        depth++; bool moved = false, grip = false; int bounces = 0; const int c0 = s.b[i].c[0], u0 = s.b[i].up; { const Touch t = touch(m, d); grip = t.act == N_HOLD || t.act == N_ICE; if (d == s.b[i].up && t.act == N_HOLD) { depth--; return 0; } }
        for (int guard = 0; guard < 80; guard++) {
            bool rail = false; for (int j = 0; j < s.nb; j++) if (m[j] && !s.b[j].gone) rail |= railed(j, d); if (rail) { say(k, "The railing stops @."); break; }
            const Touch was = touch(m, d); std::vector<int> floor; for (int j = 0; j < s.nb; j++) if (m[j] && !s.b[j].gone && !light(s.b[j].kind)) for (int q = 0; q < s.b[j].n; q++) { const int f = lnb(s.b[j].c[q], opp(s.b[j].up)); if (f >= 0 && bodyAt(f) < 0) floor.push_back(f); }
            Hit h = { -1, -1, false }; const LState before = s; const bool sp = special;
            if (!carry(m, [&](int c) { return lnb(c, d); }, &h)) {
                if (moved) { const int r = impact(m, h, d); if (r == 3) { depth--; return 1; } if (r == 2) continue; if (r == 1 && bounces++ < 2) { d = opp(d); continue; } }
                const bool hangs = touch(m, d).act == N_NONE; if (moved && (hangs || (d >> 1) == (s.b[i].up >> 1))) { // it hangs in front of whatever stopped it, and lands on it. Or it fell, and hits the floor
                    const int v = opp(d); if (hangs) for (int j = 0; j < s.nb; j++) if (m[j] && !s.b[j].gone && s.b[j].kind != B_TIED) { LBody& b = s.b[j]; const int u = b.up; if (b.n == 1 && !b.grp && u != v) { if (v == opp(u)) b.oy = (u8)opp(b.oy); else { b.ox = (u8)turnDir(b.ox, u, v); b.oy = (u8)turnDir(b.oy, u, v); } } b.up = (u8)v; } snap(0.16f, L_TURN); const Touch t = touch(m, -1); if (t.act != N_NONE) { words(s.b[t.i].kind, t); if (!arrive(m)) { depth--; return 1; } if (touch(m, -1).act == N_IN) sink(m); } }
                break;
            }
            bool any = false; for (int j = 0; j < s.nb; j++) any |= m[j] && !s.b[j].gone; if (!any) { snap(0.3f); depth--; return 1; }
            if (k == B_HIM && tool(TL_STICKS) && touch(m, d).act == N_NONE) { s = before; special = sp; say(k, "You can't go round an edge on sticks.", 1); break; }
            Touch t = touch(m, d); const bool vertical = (d >> 1) == (s.b[i].up >> 1);
            if (t.act == N_NONE && grip && !vertical && was.f >= 0 && k != B_TIED) { // nothing under it any more: round the edge, all in one piece
                const int u = s.b[i].up; int f[3]; lxyz(was.f, f); const vec3 P = V((float)f[0], (float)f[1], (float)f[2]) + (dirv(u) + dirv(d)) * 0.5f, U = dirv(u), D = dirv(d); auto round = [&](int c) { const vec3 r = lpos(c) - P; const float a = dot(r, U), w = dot(r, D); const vec3 n = P + r - U * a - D * w + D * a - U * w; const int x = (int)lroundf(n.x), y = (int)lroundf(n.y), z = (int)lroundf(n.z); return x < 0 || y < 0 || z < 0 || x >= LX || y >= LY || z >= LZ ? -1 : lat(x, y, z); };
                Hit h2 = { -1, -1, false }; if (!carry(m, round, &h2, u, d)) { s = before; if (!moved) say(k, "There is no room round the edge."); break; } d = opp(u); moved = true; snap(0.30f, L_WRAP); trod(floor, k); if (s.b[i].gone) { depth--; return 1; } if (s.b[i].n > 1 || s.b[i].grp) say(k, "With no tile of it on the ground any more, @ swings round the edge in one piece.", 1); t = touch(m, d);
            } else { moved = true; snap(t.act == N_HOLD && guard == 0 ? 0.15f : 0.085f); trod(floor, k); if (vertical) grip = false; }
            if (k == B_HIM && s.nt < 47 && t.f >= 0 && t.act != N_NONE && (!s.nt || s.trail[s.nt - 1] != t.f)) s.trail[s.nt++] = (u16)t.f;
            if (s.b[i].n == 1 && !s.b[i].grp && !vertical && s.b[i].up == YP) { // springs and teleporters
                const int c = s.b[i].c[0]; if (R->o[c] == O_SPRING && k != B_GHOST) { if (heavy(k)) say(k, "@ is too heavy, the spring just stays down.", 1); else { say(k, "The spring throws @ straight up. {You land|It lands} on whatever is overhead.", 1); d = YP; grip = false; continue; } }
                if (R->o[c] == O_TELE) { const int q = c == R->tele[0] ? R->tele[1] : R->tele[0]; if (bodyAt(q) >= 0) say(k, "The other end is taken, so nothing happens."); else { s.b[i].c[0] = (u16)q; snap(0.15f, L_JUMP); say(k, "@ {come|comes} out of the other ring and {keep|keeps} the same direction.", 0); t = touch(m, d); } }
            } else if (s.b[i].n > 1 && s.b[i].up == YP) for (int q = 0; q < s.b[i].n; q++) { const int o = R->o[s.b[i].c[q]]; if (o == O_TELE) say(k, "@ doesn't fit through the ring.", 1); if (o == O_SPRING) say(k, "@ is held down by its other end, so the spring can't throw it.", 1); }
            if (t.act == N_NONE && !vertical && k == B_TIED && grip) { say(k, "@ always falls the same way. It never goes round an edge.", 1); d = YM; grip = false; continue; }
            if (vertical) continue; if (t.act == N_NONE) { grip = false; if (k == B_BALLOON) say(k, "No ground holds @. It floats on, over anything, until something is in the way."); continue; }
            words(s.b[t.i].kind, t); if (!arrive(m)) { snap(0.2f, L_CHANGE); depth--; return 1; } t = touch(m, d); if (t.act == N_IN) { sink(m); break; }
            if (t.act == N_HOLD) { grip = true; if (t.g == G_TURNER) turnBody(i, lnb(t.f, s.b[i].up)); break; } if (t.act == N_ICE) { grip = true; if (s.b[i].c[0] == c0 && s.b[i].up == u0) break; } else grip = false;
        }
        depth--; glue(); return moved;
    }
    void glue() { for (int i = 0; i < s.nb; i++) if (s.b[i].kind == B_HONEY && !s.b[i].gone) for (int d = 0; d < 6; d++) { const int q = lnb(s.b[i].c[0], d), j = q < 0 ? -1 : bodyAt(q); if (j < 0 || s.b[j].kind < B_WOOD) continue; if (!s.b[i].grp) s.b[i].grp = (u8)(i + 1); const int g = s.b[i].grp, o = s.b[j].grp; if (o == g) continue; if (o) { for (int k = 0; k < s.nb; k++) if (s.b[k].grp == o) s.b[k].grp = (u8)g; } else s.b[j].grp = (u8)g; const int k = s.b[j].kind; say(k, "@ sticks to the honey. From now on they move as one piece.", k == B_WOOD || k == B_IRON || k == B_ICE || k == B_BALLOON || k == B_RUBBER || k == B_LONG || k == B_TIED); } }

    int push(int j, int d, int power) {
        const int k = s.b[j].kind; if (k < B_WOOD) return 0; Set m; rigid(j, m); for (int i = 0; i < s.nb; i++) if (m[i] && s.b[i].kind == B_STONE && !tool(TL_MUSCLE) && !tool(TL_STRONG)) { say(k, "@ is too heavy without strong arms.", 1); return 0; }
        if (power > 1) for (int i = 0; i < s.nb; i++) if (m[i]) for (int q = 0; q < s.b[i].n; q++) { const int c = lnb(s.b[i].c[q], d), o = c < 0 ? -1 : bodyAt(c); if (o >= 0 && !m[o] && push(o, d, power - 1)) say(k, "Strong arms push both at once.", 1); }
        const int r = travel(j, d); if (!r && !s.b[j].gone) say(k, s.b[j].stuck == STUCK_FOR_GOOD ? "@ won't come off the magnet." : "@ can't be pushed any further."); return r;
    }
    bool climb(int i, int d) {
        const int high = s.b[i].kind != B_HIM ? 0 : tool(TL_LADDER) ? 3 : tool(TL_STOOL) ? 1 : 0, u = s.b[i].up; int c = s.b[i].c[0], q = lnb(c, d); auto open = [&](int x) { return x >= 0 && !solid(x) && bodyAt(x) < 0; };
        for (int h = 1; h <= high; h++) { c = lnb(c, u); q = lnb(q, u); if (!open(c)) return false; if (!open(q)) continue; const int f = lnb(q, opp(u)); if (!surf(f, u)) return false; s.b[i].c[0] = (u16)c; snap(0.12f * h); s.b[i].c[0] = (u16)q; snap(0.15f); say(0, tool(TL_LADDER) ? "The ladder gets you up to three steps higher." : "The stool gets you one step higher.", 1); Set m; rigid(i, m); const Touch t = touch(m, d); words(0, t); if (!arrive(m)) return true; if (t.act == N_FREE || t.act == N_ICE) travel(i, d); else if (t.act == N_IN) sink(m); return true; } return false;
    }
    int go(int i, int d) { // you, or your clone
        LBody& b = s.b[i]; if (b.gone || d == opp(b.up)) return 0; if (d != b.up) b.ox = (u8)crossDir(b.oy, d); if (d == b.up) { const Touch t = rest(i); return t.act == N_NONE || t.act == N_FREE ? travel(i, d) : 0; } if (b.stuck) return travel(i, d); if (railed(i, d)) { say(b.kind, "The railing stops @."); return 0; }
        const int q = lnb(b.c[0], d), j = q < 0 ? -1 : bodyAt(q); if (j < 0) { const int r = travel(i, d); return r ? r : climb(i, d); } if (s.b[j].kind == B_GHOST && i == 0) { lose(i); say(0, "The ghost has you."); return 1; }
        if (s.b[j].kind == B_SPIKED && face(s.b[j], opp(d)) == G_SPIKE) { lose(i); say(b.kind, "@ {run|runs} into the spikes.", 1); return 1; } if (i == 0 && tool(TL_STICKS)) { say(0, "You can't push while you are on sticks.", 1); return 0; }
        const int r = push(j, d, i == 0 && tool(TL_STRONG) ? 2 : 1); if (!r) return climb(i, d); if (!b.gone && r == 1 && bodyAt(q) < 0) travel(i, d); return 1;
    }
    int use() {
        LBody& b = s.b[0]; const int u = b.up, d = crossDir(b.ox, b.oy), q = lnb(b.c[0], d); if (b.gone) return 0; auto open = [&](int x) { return x >= 0 && !solid(x) && bodyAt(x) < 0; }; Set m; rigid(0, m); const Touch t = touch(m, -1);
        if (tool(TL_TURN)) { const int j = q < 0 ? -1 : bodyAt(q); if (j < 0 || s.b[j].kind < B_WOOD || s.b[j].grp || s.b[j].stuck) return 0; const int up = s.b[j].up; s.b[j].up = (u8)u; turnBody(j, q); s.b[j].up = (u8)up; say(s.b[j].kind, "The turntable spins @ without moving it.", 0); return 1; }
        if (tool(TL_JUMP)) { if (b.stuck) { say(0, "Goo won't let you jump.", 1); return 0; } if (t.act != N_HOLD) { say(0, t.act == N_ICE ? "You can't jump off ice, your feet slip." : "You need firm ground to take off from.", 1); return 0; } const int reach = t.g == G_RUBBER ? 4 : 3; int c = b.c[0], to = -1, n = 0; for (int k = 1; k <= reach; k++) { c = lnb(c, d); if (!open(c)) break; const int g = surf(lnb(c, opp(u)), u); if (g && k > 1) { to = c; n = k; } } if (to < 0) { say(0, "There is nothing to land on within two tiles.", 0); return 0; }
            const int f0 = lnb(b.c[0], opp(u)); const int mid = lnb(lnb(b.c[0], d), u); if (mid >= 0 && open(mid)) { b.c[0] = (u16)mid; snap(0.14f); } b.c[0] = (u16)to; snap(0.2f); trod(std::vector<int>(1, f0), 0); say(0, n > 3 ? "Off rubber you jump three tiles far instead of two." : "You jump over two tiles.", n > 3); const Touch z = touch(m, d); words(0, z); if (!arrive(m)) return 1; if (z.act == N_FREE || z.act == N_ICE) travel(0, d); else if (z.act == N_IN) sink(m); return 1; }
        if (tool(TL_HOOK)) { int c = b.c[0], n = 0, j = -1; for (;;) { c = lnb(c, d); if (c < 0) { say(0, "The hook finds nothing."); return 0; } n++; if (solid(c)) break; j = bodyAt(c); if (j >= 0) break; }
            const int k = j >= 0 ? s.b[j].kind : -1, g = j < 0 ? surf(c, opp(d)) : 0; if (k == B_BALLOON) { lose(j); say(k, "The hook pops @.", 1); snap(0.2f, L_CHANGE); return 1; } if (k == B_GHOST) { say(k, "The hook goes right past @."); return 0; } if (k == B_BOMB) { say(k, "The hook sets the bomb off, wherever it is.", 1); explode(j); return 1; }
            if (k == B_ICE || k == B_GLASS || k == B_IRON || k == B_BARREL) { say(k, "The hook slips off @.", 1); return 0; } if (g == G_METAL || g == G_ICE || g == G_GLASS || g == G_THIN || liquid(g) || g == G_SLICK) { say(0, "The hook finds no hold on that.", 1); return 0; } if (n < 2) return 0;
            if (j >= 0 && !heavy(k) && s.b[j].stuck != STUCK_FOR_GOOD) { s.b[j].stuck = 0; int got = 0; for (int z = 0; z < 8; z++) { const int o = lnb(b.c[0], d); if (bodyAt(o) == j || !travel(j, opp(d))) break; got++; if (s.b[j].gone) break; } say(k, "You reel @ in.", 1); return got > 0; }
            if (b.stuck) { b.stuck = 0; } const int f0 = lnb(b.c[0], opp(u)); for (int z = 1; z < n; z++) { b.c[0] = (u16)lnb(b.c[0], d); snap(0.06f); } trod(std::vector<int>(1, f0), 0); say(0, k >= 0 ? "$ is too heavy to reel in, so the hook reels you to it." : "The hook reels you to the wall.", 1, k >= 0 ? BN[k] : ""); if (touch(m, -1).act == N_NONE) { b.ox = (u8)turnDir(b.ox, u, opp(d)); b.oy = (u8)turnDir(b.oy, u, opp(d)); b.up = (u8)opp(d); snap(0.16f, L_TURN); } const Touch z = touch(m, -1); words(0, z); if (arrive(m) && z.act == N_IN) sink(m); return 1; }
        return 0;
    }

    // ---- light, plates and everything they switch
    void ray(int c, int d, bool hot, u32& seen, bool& changed) {
        struct Q { int c, d; } st[16]; int n = 1, budget = 200; st[0] = { c, d }; while (n) { Q r = st[--n]; int at = r.c, dir = r.d; vec3 from = lpos(at); auto end = [&](vec3 e) { if (beams) beams->push_back({ from, e, hot }); };
            for (;;) {
                if (--budget < 0) return; const int q = lnb(at, dir); if (q < 0) { end(lpos(at) + dirv(dir) * 20.0f); break; } at = q; const vec3 P = lpos(q), D = dirv(dir); const int t = s.t[q], j = bodyAt(q);
                if (t == G_EYE) { seen |= 1u << s.a[q]; end(P - D * 0.42f); break; }
                if (t && t != G_LIGHT && t != G_FIELD && j < 0) { if (hot && (t == G_ICE || t == G_SNOW || t == G_THIN)) { s.t[q] = G_WATER; changed = true; say(0, t == G_SNOW ? "The heat melts the snow into water." : "The heat melts the ice into water.", 1); } else if (hot && (t == G_MOSS || t == G_GOO)) { s.t[q] = G_ROCK; changed = true; say(0, t == G_MOSS ? "The heat dries out the moss. Regular ground is left." : "The heat bakes the goo hard. Regular ground is left.", 1); } else if (t == G_GLASS || t == G_ICE || t == G_THIN) { say(0, t == G_GLASS ? "Light goes through a glass floor." : "Light goes through clear ice.", 1); continue; } end(P - D * 0.5f); break; }
                if (j < 0) continue; const int k = s.b[j].kind; if (k == B_GLASS || (k == B_GHOST && !hot) || (!hot && (k == B_ICE || k == B_HONEY))) { say(k, "Light goes straight through @.", 1); continue; }
                if (k == B_MIRROR || k == B_PRISM) { const int o = reflect(planeOf(s.b[j].ox, crossDir(s.b[j].ox, s.b[j].oy)), dir); end(P); from = P; if (k == B_PRISM) { say(k, "@ splits the beam: half goes on, half turns off.", 1); if (o >= 0 && n < 15) st[n++] = { q, o }; continue; } say(k, "@ turns the beam.", 1); if (o < 0) break; dir = o; continue; }
                end(P - D * 0.42f); if (k == B_BOMB) { say(k, "The light sets @ off.", 1); explode(j); changed = true; } else if (k == B_BALLOON) { lose(j); say(k, "The light pops @.", 1); changed = true; } else if (hot && k != B_STONE && k != B_IRON && k != B_MAGNET && k != B_WOOD && k != B_RUBBER && k != B_SPONGE && k != B_BARREL && k != B_SPIKED && k != B_LONG && k != B_CORNER && k != B_TIED) { lose(j); say(k, k == B_ICE || k == B_HONEY ? "@ melts away in the heat." : k == B_GHOST ? "@ dissolves in the sun." : k == B_PACKAGE ? "@ catches fire." : "The heat gets @.", 1); changed = true; } else say(k, hot ? "@ {are|is} a shield: behind {you|it} there is shade." : "@ {stop|stops} the beam."); break;
            } }
    }
    void power() {
        for (int pass = 0; pass < 5; pass++) { if (beams) beams->clear(); int need[4] = {}, got[4] = {}; for (int c = 0; c < LC; c++) if (R->o[c] == O_PLATE) { const int ch = R->oa[c], j = bodyAt(c); need[ch]++; if (j >= 0 && s.b[j].kind != B_GHOST && s.b[j].up == YP) { if (s.b[j].kind == B_BALLOON) say(B_BALLOON, "@ weighs nothing. The plate stays up.", 1); else { got[ch]++; say(s.b[j].kind, "@ {hold|holds} the plate down."); } } else if (j >= 0) say(s.b[j].kind, "@ weighs nothing. The plate stays up.", 1); }
            u8 on = 0; for (int i = 0; i < 4; i++) if (need[i] && need[i] == got[i]) on |= 1 << i; u32 seen = 0; bool changed = false; for (int c = 0; c < LC; c++) if ((s.t[c] == G_LASER || s.t[c] == G_SUN) && (!s.ex[c] || (on >> (s.ex[c] - 1) & 1))) ray(c, s.a[c], s.t[c] == G_SUN, seen, changed);
            for (int c = 0; c < LC; c++) if (s.t[c] == G_EYE && (seen >> s.a[c] & 1)) on |= 1 << s.a[c]; s.on = on; if (!changed) break; snap(0.2f, L_CHANGE); }
    }

    // ---- what has a life of its own takes its turn
    void life() {
        const int late = s.hist[0]; for (int i = 1; i < s.nb && !s.dead; i++) if (s.b[i].kind == B_CLONE && !s.b[i].gone && late < 6) { if (go(i, late)) say(B_CLONE, "The clone does what you did three steps ago."); }
        for (int i = 1; i < s.nb && !s.dead; i++) if (s.b[i].kind == B_GHOST && !s.b[i].gone) { LBody& b = s.b[i]; const vec3 r = lpos(s.b[0].c[0]) - lpos(b.c[0]); int best[3] = { 0, 1, 2 }; const float v[3] = { fabsf(r.x), fabsf(r.y), fabsf(r.z) }; std::sort(best, best + 3, [&](int x, int y) { return v[x] != v[y] ? v[x] > v[y] : x < y; }); const float w[3] = { r.x, r.y, r.z };
            for (int n = 0; n < 3; n++) { const int ax = best[n]; if (v[ax] < 0.5f) continue; const int d = ax * 2 + (w[ax] < 0), q = lnb(b.c[0], d); if (q < 0 || solid(q)) continue; const int j = bodyAt(q); if (j == 0) { b.c[0] = (u16)q; lose(0); say(B_GHOST, "The ghost has caught you."); snap(0.2f); break; } if (j >= 0) { say(s.b[j].kind, "The ghost can't get past @.", 0); continue; } b.c[0] = (u16)q; if ((d >> 1) != 1) b.ox = (u8)crossDir(YP, d); say(B_GHOST, "The ghost takes a step towards you every time you do something. It touches no ground."); snap(0.12f); break; } }
        if (R->rot && !s.dead && s.steps > 2) { while (s.ni < s.nt && s.inf[s.trail[s.ni]]) s.ni++; if (s.ni < s.nt) { const int f = s.trail[s.ni], t = s.t[f], j = bodyAt(lnb(f, YP)); if (!t) say(0, "The ground is gone, so the infection can't get any further.", 1); else if (t == G_METAL || t == G_ICE || t == G_THIN || t == G_GLASS || t == G_COALS || t == G_RUBBER || t == G_LODE || t >= G_RAFT) { char x[80]; snprintf(x, sizeof x, "The infection can't grow on %s.", t < G_RAFT ? GN[t] : "machines"); say(0, x, 1); } else if (j > 0) say(s.b[j].kind, "Whatever stands on a tile keeps it clean. @ stops the infection."); else { s.inf[f] = 1; s.ni++; say(0, "The infection follows your trail, one tile each step. An infected tile is deadly."); snap(0.1f, L_CHANGE); } } }
        bool done[LB] = {}; for (int i = 0; i < s.nb && !s.dead; i++) if (!s.b[i].gone && !done[i] && !light(s.b[i].kind) && !s.b[i].stuck) { if (i == 0 && tool(TL_STICKS)) continue; Set m; rigid(i, m); int f = -1; for (int j = 0; j < s.nb; j++) if (m[j] && !s.b[j].gone) for (int k = 0; k < s.b[j].n; k++) { const int q = lnb(s.b[j].c[k], opp(s.b[j].up)); if (q >= 0 && bodyAt(q) < 0 && s.t[q] == G_BELT) f = q; } if (f < 0) continue; for (int j = 0; j < s.nb; j++) done[j] |= m[j]; if (travel(i, s.a[f])) say(s.b[i].kind, "The belt carries @ one tile each step.", 0); }
        std::vector<int> rafts; for (int c = 0; c < LC; c++) if (s.t[c] == G_RAFT && s.a[c] < 6) rafts.push_back(c); for (int f : rafts) { const int d = s.a[f], q = lnb(f, d); if (q < 0 || s.t[q] != G_RIVER) continue; for (int i = 0; i < s.nb; i++) if (!s.b[i].gone && s.b[i].n == 1 && lnb(s.b[i].c[0], opp(s.b[i].up)) == f) { const int to = lnb(s.b[i].c[0], d); if (to >= 0 && !solid(to) && bodyAt(to) < 0) { s.b[i].c[0] = (u16)to; say(s.b[i].kind, "@ {ride|rides} along on it.", 0); } } const u8 k = s.ex[f], nf = s.a[q]; s.t[q] = G_RAFT; s.ex[q] = k; s.a[q] = nf; s.t[f] = G_RIVER; s.a[f] = (u8)d; say(k, "The current carries it one tile each step.", 0); snap(0.12f); }
        for (int c = 0; c < LC && !s.dead; c++) if (s.t[c] == G_FAN) { int q = c; const int d = s.a[c]; for (int n = 0; n < 6; n++) { q = lnb(q, d); if (q < 0 || solid(q)) break; const int j = bodyAt(q); if (j < 0 || s.b[j].kind == B_GHOST) continue; const int k = s.b[j].kind; if (heavy(k)) { say(k, "@ is too heavy for the wind and shelters what is behind it.", 1); break; } if (travel(j, d)) say(k, "The wind blows @ one tile each step."); break; } }
        for (int i = 0; i < s.nb && !s.dead; i++) if (s.b[i].kind == B_MAGNET && !s.b[i].gone) for (int d = 0; d < 6; d++) { int q = s.b[i].c[0]; for (int n = 1; n <= 3; n++) { q = lnb(q, d); if (q < 0 || solid(q)) break; const int j = bodyAt(q); if (j < 0) continue; if (s.b[j].kind == B_IRON && n > 1 && travel(j, opp(d))) say(B_MAGNET, "@ pulls iron towards it from up to three tiles away.", 1); break; } }
        for (int i = 0; i < s.nb; i++) if (s.b[i].kind == B_TIED && !s.b[i].gone && !s.b[i].grp && rest(i).act == N_NONE) { const int q = lnb(s.b[i].c[0], YM); if (q < 0 || (!solid(q) && bodyAt(q) < 0)) { say(B_TIED, "@ always falls the same way.", 1); travel(i, YM); } }
    }
    void begin(const Room& r) { R = &r; s = r.s0; if (s.nb) { const int f = lnb(s.b[0].c[0], opp(s.b[0].up)); if (f >= 0 && s.t[f]) s.trail[s.nt++] = (u16)f; } std::vector<std::string>* l = log; log = 0; power(); log = l; special = false; }
    // One key. in: 0 to 5 a direction, 6 wait, 7 use the tool. False: nothing happened and no time went by
    bool step(int in) {
        if (s.dead) return false; const LState was = s; bool ok = in == 6; if (in < 6) ok = go(0, in) != 0; else if (in == 7) ok = use() != 0; if (!ok) { const u8 ox = s.b[0].ox; s = was; s.b[0].ox = ox; return false; }
        if (in == 6 && !tool(TL_STICKS) && !s.b[0].gone && surf(lnb(s.b[0].c[0], opp(s.b[0].up)), s.b[0].up) == G_COALS) { lose(0); say(0, "You waited on the coals.", 1); }
        s.steps++; if (!s.dead) { power(); life(); s.hist[0] = s.hist[1]; s.hist[1] = s.hist[2]; s.hist[2] = (u8)in; power(); for (int n = 0; n < 2; n++) for (int i = 0; i < s.nb; i++) if (s.b[i].kind == B_TIED && !s.b[i].gone && !s.b[i].grp && rest(i).act == N_NONE) { const int q = lnb(s.b[i].c[0], YM); if (q < 0 || (!solid(q) && bodyAt(q) < 0)) { say(B_TIED, "@ always falls the same way.", 1); travel(i, YM); } } }
        if (R->rot && !s.b[0].gone) { const int f = lnb(s.b[0].c[0], opp(s.b[0].up)); if (f >= 0 && s.inf[f] && s.t[f]) { lose(0); say(0, "The infection has you."); } } if (s.b[0].gone) s.dead = 1; return true;
    }
};
static inline int scriptKey(char c) { switch (c) { case 'X': return XP; case 'x': return XM; case 'Y': return YP; case 'Z': return ZP; case 'z': return ZM; case 'w': return 6; case 'U': return 7; } return -1; }
