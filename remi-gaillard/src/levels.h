// levels.h - the list of levels, and what the rest of the game wants to know about each: light, blades, how far the ball may go
#pragma once
#include "favela.h"
#include "ground.h"
#include "under.h"

enum Level { LV_YARD, LV_PARK, LV_FAVELA, LV_BIG, LV_UNDER, NLEVELS };
static const char* const LEVELS[NLEVELS] = { "TEST YARD", "PARK FIELD", "FAVELA COURT", "BIG PITCH", "UNDERPASS" };
static const int LEVEL_ORDER[NLEVELS] = { LV_BIG, LV_PARK, LV_UNDER, LV_FAVELA, LV_YARD };      // as the menu lists them

struct Light { vec3 sun, col, top, hor; float sky, x, z, half; };      // the sun, the sky, and the middle and half size of what the shadow map covers
static Light lightOf(int level) {
    static const Light L[NLEVELS] = { { V(-0.45f, 0.78f, 0.35f), V(3.05f, 2.85f, 2.45f), V(0.20f, 0.44f, 0.80f), V(0.70f, 0.82f, 0.92f), 0.95f, 0, 0, 88 }, { V(0.50f, 0.66f, 0.42f), V(3.30f, 3.00f, 2.40f), V(0.13f, 0.38f, 0.82f), V(0.62f, 0.79f, 0.94f), 0.92f, 4, -1, 27 },
        { V(-0.34f, 0.86f, 0.40f), V(3.30f, 2.98f, 2.45f), V(0.15f, 0.42f, 0.80f), V(0.66f, 0.81f, 0.92f), 0.90f, 1, 0, 32 }, { V(-0.52f, 0.70f, 0.40f), V(3.20f, 2.98f, 2.50f), V(0.16f, 0.43f, 0.84f), V(0.66f, 0.82f, 0.95f), 0.95f, 0, 2, 82 },
        { V(-0.50f, 0.62f, 0.35f), V(3.45f, 3.00f, 2.35f), V(0.17f, 0.42f, 0.80f), V(0.72f, 0.82f, 0.92f), 1.0f, 0, 0, 31 } }; return L[level];
}
static void turfOf(int level, std::vector<TurfPatch>& o) {      // where blades grow
    o.clear(); if (level == LV_YARD) o.push_back({ -34, -50, 34, 50, 0, 0, 0 }); if (level == LV_BIG) { o.push_back({ -34, -49.25f, 34, 49.35f, 0, 0, 0 }); o.push_back({ -34, 50, 34, 58, 0, 0, 2 }); } if (level != LV_PARK) return; const float e = Park::SEAT, z = Park::FZ;
    o.push_back({ Park::FX, -z, e, z, 0, 0, 1 }); o.push_back({ 13.5f, -z + 0.12f, Park::BACK, z - 0.12f, 1.14f, tanf(0.17f), 2 }); o.push_back({ -17, -16, Park::FX - 0.15f, 18, 0, 0, 2 }); o.push_back({ Park::FX - 0.15f, z + 0.15f, 19, 22, 0, 0, 2 });
}
struct Bounds { float x0, z0, x1, z1; };      // where the ball belongs
static Bounds boundsOf(int level) { static const Bounds B[NLEVELS] = { { -YARD_X, -YARD_Z, YARD_X, YARD_Z }, { Park::FX, -Park::FZ, Park::BACK, Park::FZ }, { Favela::WX, -Favela::WZ, Favela::EX, Favela::WZ }, { -Ground::X, -Ground::Z, Ground::X, Ground::Z }, { -Under::X, -Under::Z, Under::X, Under::Z } }; return B[level]; }
static vec3 seatOf(int level) { static const vec3 S[NLEVELS] = { { 36.2f, 0, 10 }, { Park::SEAT + Park::DEEP + 0.27f, Park::STEP, -2.4f }, { Favela::S0 + Favela::DEEP + 0.27f, Favela::STEP, -2.4f }, { 32.9f, 0, 10 }, { Under::BENCH + 0.27f, 0, 14.5f } }; return S[level]; }      // where the man with the book sits
static void buildLevel(int level, Phys& W) { if (level == LV_YARD) Yard::build(W); else if (level == LV_PARK) Park::build(W); else if (level == LV_FAVELA) Favela::build(W); else if (level == LV_BIG) Ground::build(W); else Under::build(W); }
static void meshLevel(int level, const Phys& W, Mesh& m) { if (level == LV_YARD) Yard::mesh(W, m); else if (level == LV_PARK) Park::mesh(W, m); else if (level == LV_FAVELA) Favela::mesh(W, m); else if (level == LV_BIG) Ground::mesh(W, m); else Under::mesh(W, m); }
