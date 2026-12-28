// quarter_things.h - the desk of Dr. Pruitt as it is: what lies on it and where, how it falls over, and everything that was ever stamped, stapled,
// spilled and written on the wood. Only the rules; quarter_desk.h shows it. Lengths are in units of the desk: 85 of them are 10 centimeters,
// x goes to the right, y toward him, z up. The far edge is at y = BACK.
#pragma once
#include "quarter_hand.h"

// what the mug leaves behind, 0 to 1. x, y: from its middle
static float qlRing(float x, float y, u32 seed) { const float r = fabsf(hypotf(x, y) - 28.5f); return r > 2.2f ? 0.f : smooth(2.2f, .8f, r) * smooth(.30f, .52f, bNoise(x * .07f + seed % 97, y * .07f + 20, 582)); }

// one mark on the desk. A line goes from x, y to a, b. For everything else a is how far it is turned (in hundredths) and b makes every one a bit different
struct QlMark { int kind, x, y, a, b; };
enum { QK_LINE = 1, QK_YES, QK_NO, QK_STAPLE, QK_RING, QK_SPILL, QK_SCORCH, QK_ALL };
struct QlItem { float x, y, turn; int w, d, up; float z = 0, vz = 0, fall = 0, dir = 0; int lies = 0; };   // w, d: how much room it needs, up: how much higher it looks because it stands. lies: 1 it fell over, 2 upside down
struct QlHaze { V3 p, v; float life, r, t = 0; };            // a bit of smoke

struct QlThings {
    static constexpr float BACK = -60, LEFT = 14, RIGHT = 512, FRONT = 250; static const size_t MOST = 1700;
    QlItem item[QP_ALL]; int ink[QP_ALL] = {}, handInk = 0; float coffee = 1; std::vector<QlMark> marks; std::vector<QlHaze> haze;   // ink: which stamp is on it (QH_YES, QH_NO). coffee: how much is left
    QlThings() {
        item[QP_IN] = { 62, 50, 0, 102, 72, 4 }; for (int i = 0; i < 3; i++) item[QP_OUT0 + i] = { 459, 26.f + 80 * i, 0, 98, 72, 4 }; const float side = PI_ / 2; item[QP_YES] = { 33, 131, side, 52, 82, 8 }; item[QP_NO] = { 92, 131, side, 52, 82, 8 };
        item[QP_PEN] = { 226, -14, .06f, 120, 18, 2 }; item[QP_STAPLER] = { 333, -40, side + .05f, 150, 30, 8 }; item[QP_PILLS] = { 138, -30, 0, 50, 50, 26 }; item[QP_MUG] = { 68, 214,.15f, 76, 64, 26 }; item[QP_PHONE] = { 54, -26, 0, 98, 74, 8 };
    }
    static bool loose(int p) { return p == QP_MUG || p == QP_PILLS || p == QP_PEN || p == QP_STAPLER || p == QP_YES || p == QP_NO; } static bool tall(int p) { return p == QP_MUG || p == QP_PILLS; }
    Box spot(int p) const { const QlItem& q = item[p]; const int up = q.lies == 1 ? 0 : q.up; return { (int)(q.x - q.w / 2.f), (int)(q.y - q.d / 2.f) - up, q.w, q.d + up }; }   // where one can touch it
    int at(float a, float b) const { static const int ORDER[QP_ALL] = { QP_MUG, QP_PILLS, QP_PEN, QP_STAPLER, QP_YES, QP_NO, QP_IN, QP_OUT0, QP_OUT1, QP_OUT2, QP_PHONE }; for (int i : ORDER) if (spot(i).in((int)floorf(a), (int)floorf(b))) return i; return -1; }

    void mark(QlMark m) {                                    // the oldest line goes when there are too many
        if (marks.size() >= MOST) { size_t i = 0; while (i + 1 < marks.size() && marks[i].kind != QK_LINE) i++; marks.erase(marks.begin() + i); redo++; } marks.push_back(m);
    }
    int redo = 0;                                            // goes up when the marks have to be drawn again from the beginning
    int count(int kind) const { int n = 0; for (auto& m : marks) n += m.kind == kind; return n; }
    int most() const {                                       // what one notices first: a row of QL_DESKTALK, or -1 if the desk is clean
        const int n[5] = { count(QK_YES) * 3, count(QK_NO) * 3, count(QK_STAPLE) * 2, count(QK_LINE) / 12, count(QK_SPILL) * 3 }; int b = 0; for (int i = 1; i < 5; i++) if (n[i] > n[b]) b = i; return n[b] >= 3 ? b : -1;
    }
    // ---- what falls and what is pushed
    void ring(Rng& g) { const QlItem& q = item[QP_MUG]; if (q.lies || q.y < BACK + 20) return; int near_ = 0; for (auto& m : marks) near_ += m.kind == QK_RING && hypotf(m.x - q.x, m.y - q.y) < 5; if (near_ < 3) mark({ QK_RING, (int)q.x, (int)q.y, 0, g.i(1000) }); }
    void spill(float x, float y, Rng& g, float much) { mark({ QK_SPILL, (int)clampv(x, LEFT, RIGHT), (int)clampv(y, BACK + 14, FRONT), (int)(100 * much), g.i(1000) }); }
    bool knock(int p, float dir, Rng& g) {                   // true: and there was coffee in it
        QlItem& q = item[p]; if (q.lies == 1) return false; q.lies = 1; q.dir = dir; q.fall = 0; if (p != QP_MUG || coffee <= .01f) return false; spill(q.x + cosf(dir) * 50, q.y - sinf(dir) * 40, g, .6f + .6f * coffee); coffee = 0; return true;
    }
    void put(int p, float x, float y) { QlItem& q = item[p]; q.x = clampv(x, LEFT + 10, RIGHT - 10); q.y = clampv(y, BACK + 16, FRONT - 22); }
    int jump(float how, Rng& g) {                            // something very large fell down elsewhere. Gives back what fell over here, or -1
        int fell = -1; for (int p = 0; p < QP_ALL; p++) { QlItem& q = item[p]; if (p == QP_PHONE || !how) continue; q.vz = how * g.r(70, 170); if (!loose(p)) continue; const float x = q.x, y = q.y; put(p, x + how * g.r(-6, 6), y + how * g.r(-5, 5)); q.turn += how * g.r(-.10f, .10f); if (tall(p) && how > .9f && !q.lies && g.i(4) == 0) { knock(p, g.r(0, TAU), g); fell = p; } }
        if (how > .9f && item[QP_MUG].lies == 0 && coffee > .1f) { coffee -= .15f; spill(item[QP_MUG].x + g.r(-34, 40), item[QP_MUG].y + g.r(-16, 26), g, .35f); } return fell;
    }
    void puff(V3 p, float r, Rng& g, float up = 34) { if (haze.size() < 90) haze.push_back({ p, { g.r(-9, 9), g.r(-7, 7), up * g.r(.6f, 1.3f) }, g.r(1.4f, 2.8f), r * g.r(.7f, 1.3f) }); }
    void step(float dt) {
        for (auto& q : item) { if (q.z > 0 || q.vz > 0) { q.vz -= 900 * dt; q.z += q.vz * dt; if (q.z <= 0) { q.z = 0; q.vz = q.vz < -40 ? -.3f * q.vz : 0; } } q.fall = clampv(q.fall + (q.lies == 1 ? dt : -dt) / .22f, 0.f, 1.f); }
        for (size_t i = 0; i < haze.size();) { QlHaze& h = haze[i]; h.p = h.p + h.v * dt; h.v = h.v * (1 - .7f * dt); if ((h.t += dt) > h.life) haze.erase(haze.begin() + i); else i++; }
    }
};

// the man in the suit, about as high as the coffee. Only the magnifying glass shows him. First he fixes his tie, then he throws one that does not go
// off, then one that does, and he runs behind the mug, or to where the mug used to be
struct QlTiny {
    enum { NONE, WAITS, ACTS, RUNS, LOOKS, GONE }; int state = NONE, ink = 0; float x = 0, y = 0, t = 0, seen = 0, homeX = 0, homeY = 0, dir = 0, gone = 0; bool again = false;
    static constexpr float DUD = 1.6f, STARE = 2.1f, SECOND = 3.7f, POP = 4.1f, GO = 4.6f, SPEED = 78, HIGH = 50;
    bool there() const { return state >= WAITS && state <= LOOKS; }
    static V2 behind(float mx, float my) { return { mx, my - 30 }; }   // on the far side of a mug that is there
    void begin(const QlItem& mug) { state = WAITS; homeX = mug.x; homeY = mug.y; x = mug.x + 60; y = mug.y + 14; }
    bool towards(V2 to, float dt) { const float dx = to.x - x, dy = to.y - y, d = hypotf(dx, dy), s = SPEED * dt; dir = dx < 0 ? -1.f : 1.f; gone += s; if (d <= s) { x = to.x; y = to.y; return true; } x += dx / d * s; y += dy / d * s; return false; }
};
