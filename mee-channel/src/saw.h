// saw.h - the six tools, what they cost, and how the saws cut.
//
// A saw takes away area: so many square centimeters of wood for every meter the teeth travel. How far the blade moves in one
// stroke depends on how much of it sticks out of the trunk, so a wide trunk leaves a short stroke. When the tree leans back
// into the cut the slit closes and the wood holds the blade.
#pragma once
#include "tree.h"
#include "swing.h"

enum Tool { T_HATCHET, T_AXE, T_MAUL, T_BOW, T_CROSS, T_CHAIN, T_COUNT };   // up to the maul they are swung, from the bow saw on they are saws
enum Item { I_AXE, I_BLOCK, I_BOOTS, I_BARROW, I_MAUL, I_BOW, I_WEDGES, I_CROSS, I_CHAIN, I_DUMPER, I_SPLITTER, I_LONGBAR, I_CREW, I_COUNT };   // in the order of the catalog
struct ItemDef { const char* name; int price; const char* what; int tool; };
static const ItemDef ITEMS[I_COUNT] = {
    { "FELLING AXE",   35,    "1.6 kg on a 75 cm haft, swung with your whole back. More than twice the blow of the hatchet.", T_AXE },
    { "CHOPPING BLOCK", 45,  "A big slab of oak. The dirt swallows two thirds of every blow, and muddy firewood pays 40% less.", -1 },
    { "CAULK BOOTS",  60,    "Spikes that grip. Carry or push over half as much again, twice as quick under a load, and walk faster.", -1 },
    { "WHEELBARROW",  110,   "110 kg of firewood to the yard in one go, 180 in caulk boots. It is there when you hold E.", -1 },
    { "SPLITTING MAUL", 120,  "A fat 2.7 kg wedge on a long haft. Useless for felling, bursts rounds apart.", T_MAUL },
    { "BOW SAW",       220,  "76 cm of teeth. Much quicker than the axe through anything up to about 38 cm.", T_BOW },
    { "WEDGES",        280,  "Drive them into the cut behind the blade. They keep it open and tip the tree.", -1 },
    { "TREE SAW",      900,   "2.1 meters of steel, two hands. Twice the bite of the bow saw, up to 1.6 meters thick.", T_CROSS },
    { "CHAINSAW",      5500, "90 cc and a 60 cm bar. Over twice as fast as the tree saw, and it never gets tired. Burns fuel.", T_CHAIN },
    { "TRACKED CARRIER", 4000, "A motor, two rubber tracks and a flat bed. 1,500 kg at walking speed, and the only way to move saw logs.", -1 },
    { "LOG SPLITTER",  9000, "25 tons of push on two wheels, with a lift. Lay a round on, hold the button, get four pieces.", -1 },
    { "LONG BAR",     25000, "A 160 cm bar and a 120 cc engine, made for redwoods.", T_CHAIN },
    { "HIRED CREW",    50000, "Trees you leave lying untouched get cleared behind your back for half. Finished wood you leave gets hauled for a quarter.", -1 },
};
static const char* const TOOLNAME[T_COUNT] = { "HATCHET", "AXE", "MAUL", "BOW SAW", "TREE SAW", "CHAINSAW" };
static const float FUEL_PRICE = 8, FUEL_SECS = 420;
// weight of the head and how much of the body gets behind it
static inline void wield(Swing& s, int tool) { s.head = tool == T_MAUL ? 2.7f : tool == T_AXE ? 1.6f : 0.9f; s.arms = tool == T_MAUL ? 2.0f : tool == T_AXE ? 2.0f : 1.0f; s.lungs = tool == T_MAUL ? 3.0f : tool == T_AXE ? 2.8f : 1.0f; }
static inline float sawTires(int tool) { return tool == T_CROSS ? 0.050f : 0.046f; }   // breath for every meter the blade travels

struct SawKind { float len, clear, area, vmax, arm; };   // blade, room under the frame (0: none needed), square meters per meter of travel, top speed, longest stroke
static inline SawKind sawKind(int tool, bool longBar) {
    // each about twice the one before: a sharp bow saw in good hands takes some 27 square cm a second, a long saw with rakers 50, the chainsaw 180
    if (tool == T_BOW) return { 0.76f, 0.20f, 0.0036f, 1.5f, 0.50f };
    if (tool == T_CROSS) return { 2.10f, 0, 0.0072f, 1.45f, 0.66f };
    return { longBar ? 1.60f : 0.60f, 0, 0, 0, 0 };
}

// ---- the arms (hand saws) and the engine
struct SawDrive {
    float x = 0, v = 0, run = 0, c = 0, lean = 0.35f; bool stalled = false;   // x, v: where the blade is in its stroke and how fast. c: chain speed, 1 is flat out
    // want: -1..1. Returns how much area the teeth would take
    float hand(float dt, float want, const SawKind& k, float chord, float sharp, float wind, float grab) {
        float S = clampf(k.len - chord - 0.06f, 0, k.arm), hold = clampf(1 - grab / 500, 0, 1), vt = clampf(want, -1, 1) * k.vmax * (0.55f + 0.45f * smooth(0.0f, 0.5f, wind)) * hold; v += (vt - v) * tmin(1.0f, dt / 0.05f);
        float x0 = x; x += v * dt; if (fabsf(x) > S * 0.5f) { x = clampf(x, -S * 0.5f, S * 0.5f); v = 0; } float d = x - x0; if (d * run < 0) run = 0; run += d;
        return fabsf(run) > 0.035f ? fabsf(d) * k.area * (0.35f + 0.65f * sharp) : 0;   // the first bit of a stroke only clears dust
    }
    // Lean on it and it bites deeper, but the chain slows down. Too much and it stops
    float chain(float dt, bool gas, bool harder, bool easier, float chord, float grab, bool big) {
        lean = approach(lean, harder ? 1.0f : easier ? 0.15f : 0.38f, dt * (harder ? 0.42f : 0.9f)); if (!gas) stalled = false;
        float load = chord > 0 ? 0.78f * lean * (0.75f + 0.25f * tmin(1.0f, chord / (big ? 1.2f : 0.5f))) : 0, to = gas && !stalled ? tmax(0.0f, 1 - load - clampf(grab / 4000, 0, 1)) : 0;
        c += (to - c) * tmin(1.0f, dt / (to > c ? 0.16f : 0.10f)); if (gas && !stalled && chord > 0 && c > 0.05f && to < 0.27f && c < 0.30f) stalled = true;
        return gas && chord > 0 && !stalled ? lean * c * (big ? 0.100f : 0.075f) * dt : 0;
    }
};

struct SawCut { // one kerf being cut, in the tree's own space
    enum Why { FINE, THROUGH, SHALLOW, SHORT, PINCHED, DIRT, MET };
    bool on = false, reachShort = false; int tool = T_BOW; vec3 P = { 0,0,0 }, d = { 0,0,1 }, e = { 1,0,0 }; float s = 0, done = 0, maxS = 1, chord = 0, a0 = 0, a1 = 0, tilt = 0, since = 0, area = 0, grab = 0; SawKind k = {};
    // aim: a point on the bark. fwd: level, into the tree. hand: 1 if the handle is on the right, -1 left. slope: radians, downward
    void start(CutTree& t, vec3 aim, vec3 fwd, float slope, int tl, bool longBar, int hand) {
        on = true; tool = tl; k = sawKind(tl, longBar); tilt = slope; vec3 f = norm(V(fwd.x, 0, fwd.z)); e = cross(f, V(0, 1, 0)) * (float)hand; d = f * cosf(slope) - V(0, 1, 0) * sinf(slope); area = since = chord = grab = 0; reachShort = false;
        if (slope < 0.01f) { // level cuts at nearly the same height become one
            float best = 0.032f, y1 = aim.y; for (float y : t.kerfs) if (fabsf(y - aim.y) < best) { best = fabsf(y - aim.y); y1 = y; }
            aim.y = t.Y((float)clampi((int)floorf((y1 - t.y0) / t.vy), 2, t.ny - 3));
        }
        float R = t.half * 1.3f, u = dot(aim, f); P = V(0, aim.y, 0) + f * u; /* the middle of the blade passes the middle of the trunk */
        if (slope < 0.01f) { s = done = -(u + R); maxS = R - u; return; }
        s = done = -0.02f; maxS = tmin((R - u) / cosf(slope), t.d.D * 0.75f / cosf(slope)); for (float y : t.kerfs) if (y < aim.y - 0.01f) maxS = tmin(maxS, (aim.y - y) / sinf(slope) + t.vx);   // a slanted cut ends where it meets a level one
    }
    // where the blade can be at depth q: the wood it would meet, and how far along it reaches
    float line(const CutTree& t, float q, float& lo, float& hi) {
        float big = t.half * 1.45f; if (tool != T_CHAIN) return t.chordAt(P, d, e, q, -big, big, &lo, &hi);
        vec3 o = P + d * q; float st = t.vx * 0.8f, rim = -1e9f, l2, h2; const vec3 up = V(0, 0.09f, 0);
        for (float a = big; a > -big; a -= st) { vec3 z = o + e * a; if (t.solid(z) || t.solid(z + up) || t.solid(z - up)) { rim = a; break; } }   // the engine has to stay outside, the bar goes in from there
        lo = hi = 0; if (rim < -1e8f) return 0; float w = t.chordAt(P, d, e, q, rim - k.len, rim + st, &lo, &hi); if (rim - k.len > -big && t.chordAt(P, d, e, q, -big, rim - k.len, &l2, &h2) > 0.01f) reachShort = true;
        hi = rim; lo = rim - k.len; return w;
    }
    // how hard the wood squeezes the blade itself, newtons. Only what presses right where the steel is counts
    float squeeze(const CutTree& t) const {
        if (!on || chord <= 0 || fabsf(P.y + d.y * s - t.cutY) > 0.08f) return 0; const float w = tool == T_CROSS ? 0.13f : tool == T_CHAIN ? 0.10f : 0.028f; float f = 0;
        for (const auto& b : t.bun) { if (b.gap <= 0 || b.s >= 0) continue; vec3 q = V(b.x, 0, b.z) - V(P.x, 0, P.z); float u = dot(q, d), a = dot(q, e); if (u < s - w - 0.02f || u > s + 0.03f || (tool == T_CHAIN && (a < a0 || a > a1))) continue; f -= b.s * SPEC[t.d.sp].comp * 1e6f * b.a; } return f * 0.5f;
    }
    // can: area the teeth take now. Returns what stopped it, if anything did
    Why advance(CutTree& t, float can, float dt, float grabbed, std::vector<int>* rel, float* vol) {
        grab = grabbed; const float ds = t.vx * 0.5f, big = t.half * 1.45f; float freeRun = 0.7f * dt + ds, lo = 0, hi = 0, left = can; Why w = FINE; since += dt; area = 0; bool moved = false;
        for (int it = 0; it < 400; it++) {
            if (s >= maxS) { w = tilt > 0.01f ? MET : THROUGH; break; } if (P.y + d.y * s < 0.06f) { w = DIRT; break; }
            chord = line(t, s + ds, lo, hi); a0 = lo; a1 = hi; if (chord <= 0) { if (freeRun <= 0) break; freeRun -= ds; s += ds; moved = true; continue; }
            if (k.clear > 0) { // the frame of a bow saw doesn't fit into the slit
                bool hit = false; vec3 o = P + d * (s - k.clear); for (float a = -big; a < big && !hit; a += 0.02f) hit = t.solid(o + e * a + V(0, 0.018f, 0)) || t.solid(o + e * a - V(0, 0.018f, 0)); if (hit) { w = SHALLOW; break; } }
            if (tool != T_CHAIN && chord > k.len - 0.16f) { w = SHORT; break; } if (left <= 0) break;
            float need = chord * ds; if (need <= left) { left -= need; s += ds; area += need; } else { s += left / chord; area += left; left = 0; } moved = true;
        }
        if (s - done > t.vx && (since > 0.07f || w != FINE)) {
            const bool ch = tool == T_CHAIN && a1 > a0; float v = t.kerfCut(P, d, e, done - t.vx, s, ch ? a0 : -big, ch ? a1 + 0.03f : big, rel); if (vol) *vol += v; done = s; since = 0;
            if (tilt < 0.01f) { bool have = false; for (float y : t.kerfs) have |= fabsf(y - P.y) < 0.004f; if (!have) t.kerfs.push_back(P.y); }
        }
        if (w == FINE && !moved && grab > 300) w = PINCHED; return w;
    }
};

// A wedge in the open side of a level cut, hit once. Returns false if there is no cut there
static inline bool driveWedge(CutTree& t, float ang) {
    if (t.state >= CutTree::FREE) return false; auto felt = [&](const CutTree::Wedge& w) { if (t.state == CutTree::STAND) { t.setHinge(t.hs); return; } for (auto& b : t.bun) if (b.a == 0.0060f && fabsf(b.x - w.x) + fabsf(b.z - w.z) < 1e-4f) { b.gap = -w.lift; return; } CutTree::Bundle o = { w.x, w.z, 0.0060f, -w.lift, true, 0 }; t.bun.push_back(o); };
    for (auto& w : t.wedges) if (fabsf(wrapPi(atan2f(w.z, w.x) - ang)) < 0.35f && fabsf(w.y - t.cutY) < 0.10f) { if (w.lift < 0.045f) w.lift += 0.0022f; felt(w); return true; }
    for (size_t i = t.kerfs.size(); i-- > 0;) {
        float y = t.kerfs[i], r = t.Rat(ang, y) - tmin(0.045f, t.d.D * 0.2f); vec3 q = V(cosf(ang) * r, y, sinf(ang) * r); if (fabsf(y - t.cutY) > 0.10f || t.solid(q) || !t.solid(q + V(0, 0.05f, 0)) || !t.solid(q - V(0, 0.05f, 0))) continue;
        CutTree::Wedge w = { q.x, q.z, y, 0.0f }; t.wedges.push_back(w); felt(w); return true;
    }
    return false;
}

// ---- what a tree is worth: the wood in it, by species
static inline float woodVolume(const TreeDef& d) { return 0.40f * d.H * PI * 0.25f * d.D * d.D; }
static inline int treePay(const TreeDef& d) { static const float price[SP_COUNT] = { 52, 46, 95, 60, 88, 62, 66, 78 }; return 1 + (int)(woodVolume(d) * price[d.sp] + 0.5f); }
