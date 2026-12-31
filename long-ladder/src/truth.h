// truth.h - things that follow from the rules without being written there. Each one is an exact question about a single step.
// A job is about one of them if it can be done, but not when just the steps that answer yes are forbidden. The lab (lab.h) looks for
// such boards, and the self-test proves it again for the jobs of the last chapter.
#pragma once
#include "sim.h"
#include <unordered_set>

enum Truth {
    H_TAKE_ICE, H_HELD_DOOR, H_MATE_BRAKE, H_MATE_LADDER_BRAKE, H_CRATE_MATE, H_CRATE_HELD, H_CRATE_LYING, H_PLATE_SLIDE, H_WELD_FETCH, H_SAW_POST,
    H_LAY_FEET, H_JOIN3, H_CUT_JOIN, H_CUT2, H_PRESS2, H_BRIDGE_GATE, H_BRIDGE_SUNK, H_GATE_BRAKE, H_GATE_CRATE, H_LADDER_CATCH,
    H_CRATE_IN_GATE, H_PUSH2, H_DUCK, H_LAID_DOOR, H_BRIDGE_PUSH, H_BRIDGE_TURN, H_BRIDGE_PASS, H_CRATE_BRAKE, H_GLIDE_PUSH, H_PASS_GRIP,
    H_CUT_FREE, H_WELD_WEIGHT, H_LAY_WEDGE_LEAVE, H_CRATE_STOPS_CRATE, H_CUT_BRIDGE,
    P_ANY, P_FERRY, P_FERRY_WATER, P_GLIDE, P_SLED, P_ON_PLATE, P_OFF_PLATE, P_IN_GATE, P_WELD, P_SHIFT_BRIDGE, P_NEW_BRIDGE, P_OFF_WATER, P_LOADED, P_SINK,   // try-out: only possible with g_tryPush
    H_N
};
struct TruthInfo { const char* id; const char* says; };
static const TruthInfo TRUTH[H_N] = {
    { "take on ice", "taking the ladder out of his hands is a step onto the ice that doesn't slide" },
    { "held door", "a ladder held in a gate keeps the gate open for the other man" },
    { "man as a brake", "the other man stops your slide" },
    { "his ladder as a brake", "the ladder he holds stops yours" },
    { "man stops a crate", "the other man stops a gliding crate" },
    { "held ladder stops a crate", "the ladder he holds stops a gliding crate" },
    { "lying ladder stops a crate", "a ladder on the ground stops a gliding crate" },
    { "push from the plate", "sliding the ladder pushes a crate while you stay on the plate" },
    { "fetch by welding", "a piece nobody can get to comes along once yours is welded to it" },
    { "post by cutting", "a cut leaves a piece where only the other man can get it" },
    { "lay it at his feet", "you put the ladder down under the other man" },
    { "the missing middle", "one piece put between two others joins all three" },
    { "cut and join at once", "one ladder put down is cut at one place and welded at another" },
    { "two cuts at once", "one ladder put down is cut twice" },
    { "one ladder, two plates", "one lying ladder weighs down two plates" },
    { "bridge through a gate", "one ladder is the bridge and holds the gate" },
    { "bridge to a crate", "a sunk crate is the far bank for a bridge" },
    { "gate as a brake", "a shut gate stops your slide" },
    { "gate stops a crate", "a shut gate stops a gliding crate" },
    { "caught by a ladder", "a ladder lying on the ice catches you in the middle of a slide" },
    { "crate in the gate", "a crate in a gate holds it open" },
    { "two crates at once", "one step pushes two crates" },
    { "under the ladder", "the empty-handed man and a held ladder pass each other" },
    { "lying door", "a ladder lying in a gate lets a man through" },
    { "push from a bridge", "you push a crate while standing over the water" },
    { "turn on a bridge", "you turn a ladder while standing over the water" },
    { "hand over on a bridge", "the ladder changes hands over the water" },
    { "crate as a brake", "a stuck crate stops your slide" },
    { "slide with a crate", "your slide pushes a crate more than one tile" },
    { "he takes the other end", "the ladder changes hands and with it the place where it is held, with nothing moved" },
    { "cut yourself free", "a cut frees the piece you hold from a ladder that could not be moved or turned" },
    { "weight on a rod", "a weld makes the piece on a plate part of a ladder that reaches further" },
    { "leave the door ajar", "the ladder stays in the gate and you walk away without it" },
    { "crate stops a crate", "a crate stops another gliding crate" },
    { "bridge and goods", "one cut makes a bridge that stays and a piece that is already across" },
    { "P push a ladder", "a lying ladder is pushed" }, { "P ferry", "the other man rides on a pushed ladder" }, { "P moving bridge", "the other man rides on a bridge that is pushed along the water" },
    { "P ladder glides", "a pushed ladder glides over the ice" }, { "P sled", "the other man glides over the ice on a ladder" }, { "P onto a plate", "a ladder is pushed onto a plate" }, { "P off a plate", "a ladder is pushed off a plate" },
    { "P into a gate", "a ladder is pushed into a gate" }, { "P weld by pushing", "two ladders are welded by pushing one" }, { "P shift the bridge", "a bridge is pushed along the water" }, { "P push out a bridge", "a ladder on land becomes a bridge by being pushed" },
    { "P push a bridge ashore", "a bridge is pushed onto land" }, { "P carry the carrier", "the man who rides holds a ladder himself" }, { "P crate takes its place", "a crate pushes the bridge away and sinks where it was" },
};

// which job shows which: the self-test proves that it can't be done without
static const int SHOWS[][2] = { { 114, H_BRIDGE_SUNK }, { 115, H_LAY_FEET }, { 116, H_WELD_FETCH }, { 117, H_HELD_DOOR }, { 118, H_PLATE_SLIDE }, { 119, H_PRESS2 }, { 120, H_CRATE_LYING } };

static bool floodFrom(const Board& b, const St& s, int p, bool* on) {   // where a man with empty hands can walk to (slides counted as walks)
    const Now N(b, s, 0); memset(on, 0, MAXT); int z[MAXT], n = 0; z[n++] = p; on[p] = true;
    for (int k = 0; k < n; k++) for (int d = 0; d < 4; d++) { const int j = nextTile(b, z[k], DX[d], DY[d]); if (j < 0 || on[j]) continue; const int t = N.kind(s, j); if (t == T_WALL || t == T_FENCE || s.block(b, j) >= 0 || (t == T_WATER && s.lying(b, j) < 0)) continue; on[j] = true; z[n++] = j; } return true;
}
static bool canGet(const Board& b, const St& s, const bool* on, int k) { for (int j = 0; j < s.len[k]; j++) { const int i = s.tile(b, k, j); if (b.t[i] == T_WATER && !s.filled(b, i)) continue; if (on[i]) return true; for (int d = 0; d < 4; d++) { const int q = nextTile(b, i, DX[d], DY[d]); if (q >= 0 && on[q]) return true; } } return false; }

// could this kind of move be it at all? (cheap)
static bool maybe(int h, const Board& b, const St& s, int mv, const St& o) {
    if (h >= P_ANY) return g_tryPush && s.held && mv < 6; switch (h) {
    case H_TAKE_ICE: case H_BRIDGE_PASS: case H_PASS_GRIP: return mv == MV_LADDER && !s.held && s.held2 && o.held;
    case H_HELD_DOOR: return mv < 4 && !s.held && s.held2 && b.np; case H_LAID_DOOR: return mv < 4 && b.np;
    case H_MATE_BRAKE: case H_MATE_LADDER_BRAKE: case H_GATE_BRAKE: case H_CRATE_BRAKE: return mv < 4 && b.t[o.p] == T_ICE;
    case H_CRATE_MATE: case H_CRATE_HELD: case H_CRATE_LYING: case H_GATE_CRATE: case H_CRATE_IN_GATE: case H_PUSH2: case H_CRATE_STOPS_CRATE: return s.held && mv < 6 && memcmp(s.c, o.c, sizeof s.c);
    case H_PLATE_SLIDE: return (mv == MV_SLIDE_POS || mv == MV_SLIDE_NEG) && b.ch[s.p] && memcmp(s.c, o.c, sizeof s.c); case H_GLIDE_PUSH: return s.held && mv < 4 && memcmp(s.c, o.c, sizeof s.c);
    case H_WELD_FETCH: case H_SAW_POST: case H_JOIN3: case H_CUT_JOIN: case H_CUT2: case H_CUT_FREE: case H_WELD_WEIGHT: case H_CUT_BRIDGE: return mv == MV_LADDER && s.held && b.nm;
    case H_LAY_FEET: case H_PRESS2: case H_BRIDGE_GATE: case H_BRIDGE_SUNK: case H_LAY_WEDGE_LEAVE: return mv == MV_LADDER && s.held;
    case H_LADDER_CATCH: return mv < 4 && b.t[o.p] == T_ICE && s.lying(b, o.p) >= 0; case H_DUCK: return s.p2 != NOBODY;
    case H_BRIDGE_PUSH: return mv < 6 && s.held && b.t[s.p] == T_WATER; case H_BRIDGE_TURN: return (mv == MV_CW || mv == MV_CCW) && b.t[s.p] == T_WATER; } return true;
}
static bool isTruth(int h, const Board& b, const St& s, int mv) {   // s: before, p is the man who moves
    St o; if (mv >= MV_N || !stepSim(b, s, mv, o) || !maybe(h, b, s, mv, o)) return false; Info I; stepSim(b, s, mv, o, &I); int cut = 0, weld = 0; for (const Job& j : I.job) (j.weld ? weld : cut)++;
    if (h >= P_ANY) { bool sank = false; for (const Seg& g : I.seg) sank |= g.sank; if (h == P_WELD) return weld && !I.shift.empty(); for (const Shift& g : I.shift) {
        auto has = [&](int l, int i) { for (int j = 0; j < g.len; j++) if (l + j * g.st == i) return true; return false; }; auto wet = [&](const St& w, int l) { for (int j = 0; j < g.len; j++) { const int i = l + j * g.st; if (b.t[i] == T_WATER && !w.filled(b, i)) return true; } return false; }; auto tile = [&](int l, bool gate) { for (int j = 0; j < g.len; j++) { const int i = l + j * g.st; if ((gate ? b.t[i] == T_GATE : b.t[i] == T_FLOOR && b.ch[i] != 0) && !has(l == g.to ? g.from : g.to, i)) return true; } return false; };
        if (h == P_ANY || (h == P_FERRY && g.rider) || (h == P_FERRY_WATER && g.rider && wet(s, g.from) && wet(o, g.to)) || (h == P_GLIDE && g.n > 1) || (h == P_SLED && g.n > 1 && g.rider) || (h == P_ON_PLATE && tile(g.to, false)) || (h == P_OFF_PLATE && tile(g.from, false)) || (h == P_IN_GATE && tile(g.to, true)) || (h == P_SHIFT_BRIDGE && wet(s, g.from) && wet(o, g.to)) || (h == P_NEW_BRIDGE && !wet(s, g.from) && wet(o, g.to)) || (h == P_OFF_WATER && wet(s, g.from) && !wet(o, g.to)) || (h == P_LOADED && g.load) || (h == P_SINK && sank && wet(s, g.from))) return true; } return false; }
    auto stop = [&](int& why, std::vector<int>& bad) { if (s.held != o.held || b.t[o.p] != T_ICE || o.lying(b, o.p) >= 0) return false; St q; Info K; if (stepSim(b, o, mv, q, &K)) return false; why = K.why; bad = K.bad; return true; }; int why = 0; std::vector<int> bad; const Now N(b, s, 0), M(b, o, 0);
    // the tiles ahead of a crate that has just come to rest on the ice
    auto ahead = [&](std::vector<int>& r) { r.clear(); int dx, dy; if (mv < 4) { dx = DX[mv]; dy = DY[mv]; } else { const int q = mv == MV_SLIDE_POS ? 1 : -1; dx = s.ax[s.held - 1] ? 0 : q; dy = s.ax[s.held - 1] ? q : 0; } for (const Seg& g : I.seg) { if (g.sank) continue; bool ice = true; const int st = b.bax[g.k] ? b.w : 1; for (int j = 0; j < b.bl[g.k]; j++) ice &= b.t[o.c[g.k] + j * st] == T_ICE; if (!ice) continue; for (int j = 0; j < b.bl[g.k]; j++) { const int q = nextTile(b, o.c[g.k] + j * st, dx, dy); if (q >= 0 && !o.covers(b, g.k, q)) r.push_back(q); } } }; std::vector<int> r;
    auto shutNow = [&](const Now& W, int i) { return b.t[i] == T_GATE && !W.open[b.ch[i]]; };
    switch (h) {
    case H_TAKE_ICE: return I.passed && o.p != s.p && b.t[o.p] == T_ICE && s.lying(b, o.p) < 0;
    case H_HELD_DOOR: return shutNow(N, o.p) && s.mateHas(b, o.p) && s.lying(b, o.p) < 0 && s.block(b, o.p) < 0;
    case H_LAID_DOOR: return shutNow(N, o.p) && s.lying(b, o.p) >= 0;
    case H_MATE_BRAKE: if (!stop(why, bad)) return false; for (int i : bad) if (i == o.p2) return true; return false;
    case H_MATE_LADDER_BRAKE: if (!stop(why, bad)) return false; for (int i : bad) if (i != o.p2 && o.mateHas(b, i)) return true; return false;
    case H_GATE_BRAKE: if (!stop(why, bad)) return false; for (int i : bad) if (b.t[i] == T_GATE && M.kind(o, i) == T_WALL) return true; return false;
    case H_CRATE_BRAKE: if (!stop(why, bad)) return false; for (int i : bad) if (o.block(b, i) >= 0) return true; return false;
    case H_CRATE_MATE: ahead(r); for (int i : r) if (i == s.p2) return true; return false;
    case H_CRATE_HELD: ahead(r); for (int i : r) if (i != s.p2 && s.mateHas(b, i)) return true; return false;
    case H_CRATE_LYING: ahead(r); for (int i : r) if (s.lying(b, i) >= 0) return true; return false;
    case H_GATE_CRATE: ahead(r); for (int i : r) if (N.kind(s, i) == T_WALL && b.t[i] == T_GATE) return true; return false;
    case H_CRATE_STOPS_CRATE: ahead(r); for (int i : r) if (s.block(b, i) >= 0) return true; return false;
    case H_CRATE_IN_GATE: for (const Seg& g : I.seg) if (!g.sank) for (int j = 0; j < b.bl[g.k]; j++) if (b.t[o.c[g.k] + j * (b.bax[g.k] ? b.w : 1)] == T_GATE) return true; return false;
    case H_PUSH2: { int m = 0; for (int k = 0; k < s.n; k++) m += s.c[k] != o.c[k]; return m > 1; }
    case H_PLATE_SLIDE: return true;
    case H_GLIDE_PUSH: return I.n > 1 && I.seg.size() > 1;
    case H_JOIN3: return weld > 1; case H_CUT_JOIN: return weld && cut; case H_CUT2: return cut > 1;
    case H_WELD_FETCH: { if (!weld) return false; bool a[MAXT], c[MAXT] = {}; floodFrom(b, s, s.p, a); if (s.p2 != NOBODY) floodFrom(b, s, s.p2, c); for (int k = 0; k < s.nl; k++) if (!s.inHand(k) && !canGet(b, s, a, k) && !canGet(b, s, c, k)) { const int e = s.l[k]; for (int q = 0; q < o.nl; q++) if (o.on(b, q, e) >= 0 && o.len[q] > s.len[k]) return true; } return false; }
    case H_SAW_POST: { if (!cut || s.p2 == NOBODY) return false; bool a[MAXT], c[MAXT]; floodFrom(b, o, o.p, a); floodFrom(b, o, o.p2, c); for (int k = 0; k < o.nl; k++) if (!o.inHand(k) && canGet(b, o, c, k) && !canGet(b, o, a, k) && s.on(b, s.held - 1, o.l[k]) >= 0) return true; return false; }
    case H_LAY_FEET: return s.p2 != NOBODY && s.on(b, s.held - 1, s.p2) >= 0;
    case H_PRESS2: { for (int k = 0; k < o.nl; k++) if (!o.inHand(k)) { int m = 0; for (int i = 0; i < b.np; i++) m += o.on(b, k, b.plate[i]) >= 0; if (m > 1) return true; } return false; }
    case H_BRIDGE_GATE: { bool g = false, w = false; for (int j = 0; j < s.len[s.held - 1]; j++) { const int i = s.tile(b, s.held - 1, j); g |= b.t[i] == T_GATE; w |= b.t[i] == T_WATER && !s.filled(b, i); } return g && w; }
    case H_BRIDGE_SUNK: { const int k = s.held - 1; bool w = false; for (int j = 0; j < s.len[k]; j++) { const int i = s.tile(b, k, j); w |= b.t[i] == T_WATER && !s.filled(b, i); } return w && (s.filled(b, s.tile(b, k, 0)) || s.filled(b, s.tile(b, k, s.len[k] - 1))); }
    case H_LAY_WEDGE_LEAVE: { for (int j = 0; j < s.len[s.held - 1]; j++) if (shutNow(M, s.tile(b, s.held - 1, j))) return true; return false; }
    case H_LADDER_CATCH: return I.n > 1;
    case H_DUCK: { if (s.held && !s.held2) return o.held && o.on(b, o.held - 1, s.p2) >= 0 && s.on(b, s.held - 1, s.p2) < 0; if (!s.held && s.held2 && !o.held) return s.mateHas(b, o.p) && !s.mateHas(b, s.p); return false; }
    case H_BRIDGE_PUSH: return !s.filled(b, s.p) && !I.seg.empty(); case H_BRIDGE_TURN: return !s.filled(b, s.p);
    case H_BRIDGE_PASS: return I.passed && ((b.t[s.p] == T_WATER && !s.filled(b, s.p)) || (b.t[s.p2] == T_WATER && !s.filled(b, s.p2)) || (b.t[o.p] == T_WATER && !s.filled(b, o.p)));
    case H_PASS_GRIP: return I.passed && abs(b.x(s.p2) - b.x(o.p)) + abs(b.y(s.p2) - b.y(o.p)) >= 2;
    case H_CUT_BRIDGE: { if (!cut) return false; for (int k = 0; k < o.nl; k++) if (!o.inHand(k) && s.on(b, s.held - 1, o.l[k]) >= 0) for (int j = 0; j < o.len[k]; j++) { const int i = o.tile(b, k, j); if (b.t[i] == T_WATER && !o.filled(b, i)) return true; } return false; }
    case H_CUT_FREE: { if (!cut) return false; for (int m = 0; m < 8; m++) { St q; if (stepSim(b, s, m, q) && q.p != s.p) return false; } for (int m = MV_CW; m <= MV_CCW; m++) { St q; if (stepSim(b, s, m, q)) return false; } return true; }
    case H_WELD_WEIGHT: { if (!weld) return false; for (int i = 0; i < b.np; i++) { const int k = s.lying(b, b.plate[i]); if (k < 0) continue; const int q = o.lying(b, b.plate[i]); if (q >= 0 && o.len[q] > s.len[k]) return true; } return false; }
    } return false;
}
// is there a way to the goal without that kind of step? 1 yes, 0 no, -1 too big to say
static int doneWithout(const Board& b, const St& s0, const Goal& g, int h, size_t cap = 3000000) {
    std::unordered_set<uint64_t> seen; std::vector<St> q(1, s0); seen.insert(Solver::key(b, s0)); const int men = s0.p2 == NOBODY ? 1 : 2;
    for (size_t i = 0; i < q.size(); i++) { if (solved(b, q[i], g)) return 1; if (q.size() > cap) return -1; St s = q[i]; for (int w = 0; w < men; w++) { if (w) s = s.swapped(); for (int m = 0; m < MV_N; m++) { St o; if (!stepSim(b, s, m, o)) continue; const uint64_t k = Solver::key(b, o); if (seen.count(k) || isTruth(h, b, s, m)) continue; seen.insert(k); q.push_back(o); } } } return 0;
}
