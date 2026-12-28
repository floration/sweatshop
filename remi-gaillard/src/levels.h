// levels.h - the list of levels, and what the rest of the game wants to know about each: light, blades, how far the ball may go
#pragma once
#include "favela.h"
#include "ground.h"
#include "under.h"
#include "hof.h"

enum Level { LV_YARD, LV_PARK, LV_FAVELA, LV_BIG, LV_UNDER, LV_HOF, NLEVELS };
static const char* const LEVELS[NLEVELS] = { "TEST YARD", "PARK FIELD", "FAVELA COURT", "BIG PITCH", "UNDERPASS", "GEMEINDEBAU" };
static const int LEVEL_ORDER[NLEVELS] = { LV_BIG, LV_PARK, LV_UNDER, LV_HOF, LV_FAVELA, LV_YARD };      // as the menu lists them

struct Light { vec3 sun, col, top, hor; float sky, x, z, half; };      // the sun, the sky, and the middle and half size of what the shadow map covers
static Light lightOf(int level) {
    static const Light L[NLEVELS] = { { V(-0.45f, 0.78f, 0.35f), V(3.05f, 2.85f, 2.45f), V(0.20f, 0.44f, 0.80f), V(0.70f, 0.82f, 0.92f), 0.95f, 0, 0, 88 }, { V(0.50f, 0.66f, 0.42f), V(3.30f, 3.00f, 2.40f), V(0.13f, 0.38f, 0.82f), V(0.62f, 0.79f, 0.94f), 0.92f, 4, -1, 27 },
        { V(-0.34f, 0.86f, 0.40f), V(3.30f, 2.98f, 2.45f), V(0.15f, 0.42f, 0.80f), V(0.66f, 0.81f, 0.92f), 0.90f, 1, 0, 32 }, { V(-0.52f, 0.70f, 0.40f), V(3.20f, 2.98f, 2.50f), V(0.16f, 0.43f, 0.84f), V(0.66f, 0.82f, 0.95f), 0.95f, 0, 2, 82 },
        { V(-0.50f, 0.62f, 0.35f), V(0.10f, 0.10f, 0.10f), V(0.55f, 0.59f, 0.63f), V(0.72f, 0.75f, 0.77f), 1.95f, 0, 0, 31 }, { V(0.55f, 0.62f, 0.50f), V(2.40f, 2.20f, 1.85f), V(0.42f, 0.60f, 0.84f), V(0.82f, 0.88f, 0.94f), 0.95f, 0, 1.5f, 36 } }; return L[level];
}
static void turfOf(int level, std::vector<TurfPatch>& o) {      // where blades grow
    o.clear(); if (level == LV_YARD) o.push_back({ -34, -50, 34, 50, 0, 0, 0 }); if (level == LV_BIG) { o.push_back({ -34, -49.25f, 34, 49.35f, 0, 0, 0 }); o.push_back({ -34, 50, 34, 58, 0, 0, 2 }); } if (level == LV_HOF) { int n; const Hof::Zone* q = Hof::zones(n); for (int i = 0; i < n; i++) if (q[i].kind == Hof::LAWN) o.push_back({ q[i].x0, q[i].z0, q[i].x1, q[i].z1, 0, 0, 2 }); } if (level != LV_PARK) return; const float e = Park::SEAT, z = Park::FZ;
    o.push_back({ Park::FX, -z, e, z, 0, 0, 1 }); o.push_back({ 13.5f, -z + 0.12f, Park::BACK, z - 0.12f, 1.14f, tanf(0.17f), 2 }); o.push_back({ -17, -16, Park::FX - 0.15f, 18, 0, 0, 2 }); o.push_back({ Park::FX - 0.15f, z + 0.15f, 19, 22, 0, 0, 2 });
}
struct Bounds { float x0, z0, x1, z1; };      // where the ball belongs
static Bounds boundsOf(int level) { static const Bounds B[NLEVELS] = { { -YARD_X, -YARD_Z, YARD_X, YARD_Z }, { Park::FX, -Park::FZ, Park::BACK, Park::FZ }, { Favela::WX, -Favela::WZ, Favela::EX, Favela::WZ }, { -Ground::X, -Ground::Z, Ground::X, Ground::Z }, { -Under::X, -Under::Z, Under::X, Under::Z }, { -Hof::X, Hof::N, Hof::X, Hof::S } }; return B[level]; }
static bool inside(int level, vec3 p) { const Bounds o = boundsOf(level); return (p.x > o.x0 && p.x < o.x1 && p.z > o.z0 && p.z < o.z1 && !(level == LV_UNDER && p.y > 7.6f)) || (level == LV_HOF && Hof::niche(p)); }
static float highest(int level) { return level == LV_PARK ? 2.5f : 1.9f; }      // a ball that comes to rest higher up than this lies where nobody gets to
static vec3 seatOf(int level) { static const vec3 S[NLEVELS] = { { 36.2f, 0, 10 }, { Park::SEAT + Park::DEEP + 0.27f, Park::STEP, -2.4f }, { Favela::S0 + Favela::DEEP + 0.27f, Favela::STEP, -2.4f }, { 32.9f, 0, 10 }, { Under::BENCH + 0.27f, 0, 14.5f }, { Hof::BNX, 0, Hof::BNZ } }; return S[level]; }      // where the man with the book sits
// the balls that lie about in every level besides the one at your feet: x, how high the floor may be there, z
static std::vector<vec3> ballSpots(int level) {
    switch (level) {
    case LV_YARD: return { V(6, 0, 4), V(7.2f, 0, 4.12f), V(7.2f, 0, 3.88f), V(-8, 0, 18), V(12, 0, 22), V(-14, 0, 6), V(3, 0, -12), V(-6, 0, -26), V(16, 0, -18), V(-20, 0, 30), V(22, 0, 12), V(-41, 0, -8), V(-46, 0, 32), V(52, 0, -25), V(52, 0, 22) };
    case LV_PARK: return { V(-6.2f, 0, 10.5f), V(5.6f, 0, 11.2f), V(-3.4f, 0, 4.6f), V(6.6f, 0, 3.2f), V(2.4f, 0, 1.0f), V(-6.8f, 0, -1.8f), V(-2.2f, 0, -5.2f), V(5.0f, 0, -6.6f), V(-5.6f, 0, -10.4f), V(3.0f, 0, -11.2f), V(9.0f, 0.4f, 11.0f), V(9.8f, 0.8f, -10.6f), V(12.4f, 1.2f, 3.0f) };
    case LV_FAVELA: return { V(-6.0f, 0, 9.6f), V(5.4f, 0, 10.0f), V(-3.2f, 0, 4.2f), V(6.4f, 0, 3.4f), V(2.0f, 0, 1.2f), V(-6.4f, 0, -1.4f), V(-2.0f, 0, -4.8f), V(4.6f, 0, -6.0f), V(-5.4f, 0, -9.8f), V(3.4f, 0, -10.4f), V(8.4f, 0.4f, -8.0f), V(9.1f, 0.8f, 1.6f) };
    case LV_BIG: return { V(-7, 0, 28), V(8, 0, 30), V(-14, 0, 20), V(13, 0, 18), V(-4, 0, 14), V(5, 0, 8), V(-20, 0, 6), V(21, 0, 4), V(0.8f, 0, -3), V(-9, 0, -8), V(10, 0, -12), V(-24, 0, -20), V(24, 0, -22), V(-3, 0, -24), V(6, 0, -33), V(-12, 0, -36), V(28, 0, 34), V(-28, 0, 38) };
    case LV_UNDER: return { V(-3.2f, 0, 13.0f), V(3.6f, 0, 12.6f), V(-6.4f, 0, 15.8f), V(8.8f, 0, 9.0f), V(-3.4f, 0, 5.4f), V(3.6f, 0, 4.6f), V(9.0f, 0, 5.2f), V(-8.6f, 0, 2.6f), V(-3.6f, 0, -4.6f), V(7.4f, 0, -3.8f), V(3.2f, 0, -13.2f), V(-6.6f, 0, -6.2f), V(8.2f, 0, -15.0f), V(-13.4f, 0, 15.0f), V(14.4f, 0.95f, -4.4f), V(11.4f, 0, 2.6f), V(0.4f, 0, -7.2f) };
    }
    return { V(-9.0f, 0, 17.5f), V(-9.6f, 0, 13.0f), V(-7.5f, 0, 8.6f), V(-2.0f, 0, 12.6f), V(0.5f, 0, 17.0f), V(1.5f, 0, 10.0f), V(4.0f, 0, 14.6f), V(-5.2f, 0, 10.6f), V(-0.8f, 0, 7.2f), V(-14.6f, 0, 14.0f), V(-15.4f, 0, 8.6f), V(-13.8f, 0, 3.4f), V(-14.8f, 0, -4.5f), V(-13.8f, 0, -10.4f), V(-9.0f, 0, -12.2f), V(-4.4f, 0, -12.6f), V(0.4f, 0, -12.0f), V(5.2f, 0, -12.6f), V(10.4f, 0, -12.2f), V(15.0f, 0, -12.0f),
        V(-9.3f, 0, 2.7f), V(-3.4f, 0, 2.2f), V(2.4f, 0, -7.4f), V(0.8f, 0, -0.8f), V(7.4f, 0, -1.6f), V(8.2f, 0, 5.2f), V(9.0f, 0, 9.4f), V(7.4f, 0, 15.0f), V(13.6f, 0, 6.2f), V(13.8f, 0, -2.0f), V(14.2f, 0, 13.8f) };
}
static void buildLevel(int level, Phys& W) { if (level == LV_YARD) Yard::build(W); else if (level == LV_PARK) Park::build(W); else if (level == LV_FAVELA) Favela::build(W); else if (level == LV_BIG) Ground::build(W); else if (level == LV_UNDER) Under::build(W); else Hof::build(W); }
static void meshLevel(int level, const Phys& W, Mesh& m) { if (level == LV_YARD) Yard::mesh(W, m); else if (level == LV_PARK) Park::mesh(W, m); else if (level == LV_FAVELA) Favela::mesh(W, m); else if (level == LV_BIG) Ground::mesh(W, m); else if (level == LV_UNDER) Under::mesh(W, m); else Hof::mesh(W, m); }
