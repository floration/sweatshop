// rare.h - the ones you don't see every minute: a snowmobile with a man on the back, a helicopter, a piste basher, a snow
// leopard and packs of wolves. This part is what shape they are and how they sit on the slope; rareai.h is what they do,
// models_rare.h draws them. Included by anim.h.
#pragma once

// where one of them is and which way up, in metres: x to its right, y up, z ahead
static FootRig rareRig(const Enemy& e) {
    vec3 n = e.up; if (dot(n, n) < 0.25f) n = offGround(e.type) ? V(0, 1, 0) : groundN(e.pos.x, e.pos.z);
    return footAt(e.pos, norm(n), V(sinf(e.heading), 0, cosf(e.heading)), e.pit, e.rol);
}
static vec3 rigAt(const FootRig& g, float x, float y, float z) { return g.o + g.R * x + g.U * y + g.F * z; }
static float beastScale(int t) { return t == E_CAT ? 1.40f : 1.22f; }

// what a bullet can hit. head: worth aiming for (a driver, a cockpit, a tail rotor, an actual head)
struct Sph { vec3 p; float r; bool head; int part; };   // part: which bit of it, for the ones where that matters
#include "foerig.h"   // the same for the big cast
static const int MAXSPH = 20;
static int rareShapes(const Enemy& e, Sph* s) {
    const FootRig g = rareRig(e); if (isFoe(e.type)) return foeShapes(e, g, s);
    int n = 0; auto add = [&](float x, float y, float z, float r, bool head) { s[n++] = { rigAt(g, x, y, z), r, head, 0 }; };
    switch (e.type) {
    case E_SLED: add(0, 0.45f, 0.50f, 0.58f, false); add(0, 0.45f, -0.60f, 0.58f, false); add(0, 1.12f, -0.28f, 0.36f, false); add(0, 1.62f, -0.18f, 0.26f, true); add(0, 1.42f, -0.98f, 0.36f, false); add(0, 1.93f, -0.96f, 0.26f, true); break;
    case E_HELI: add(0, 1.50f, 0.50f, 1.15f, false); add(0, 1.65f, -0.90f, 1.00f, false); add(0, 1.95f, -3.20f, 0.50f, false); add(0, 1.60f, 1.80f, 0.60f, true); add(0, 2.25f, -5.80f, 0.75f, true); break;
    case E_GROOM: add(0, 1.20f, 0.20f, 1.70f, false); add(0, 1.30f, -1.50f, 1.50f, false); add(1.3f, 0.90f, 2.60f, 0.90f, false); add(-1.3f, 0.90f, 2.60f, 0.90f, false); add(0, 2.35f, 0.75f, 0.95f, true); add(0, 3.90f, -0.55f, 0.50f, true); break;
    default: { const float k = beastScale(e.type); add(0, 0.62f * k, 0.30f * k, 0.30f * k, false); add(0, 0.60f * k, -0.30f * k, 0.28f * k, false); add(0, 0.82f * k, 0.78f * k, 0.21f * k, true); } }
    return n;
}
static float hitRare(const Enemy& e, vec3 eye, vec3 dir, bool& head) {
    head = false; const float big = isFoe(e.type) ? foeReach(e.type) : e.type == E_HELI ? 7.5f : e.type == E_GROOM ? 5.5f : 3.0f; if (raySphere(eye, dir, e.pos + V(0, 1, 0), big) < 0) return 1e9f;
    Sph s[MAXSPH]; const int n = rareShapes(e, s); float bt = 1e9f, ht = 1e9f; int bp = 0, hp = 0; for (int i = 0; i < n; i++) { const float t = raySphere(eye, dir, s[i].p, s[i].r); if (t < 0) continue; if (s[i].head) { if (t < ht) { ht = t; hp = s[i].part; } } else if (t < bt) { bt = t; bp = s[i].part; } }
    if (ht < bt + 0.35f && ht < 1e8f) { head = true; e.part = hp; return ht; } e.part = bp; return bt;
}

static void animRare(Enemy& e, float dt) {
    if (isFoe(e.type)) { animFoe(e, dt); return; }
    EAnim& A = e.an; const float sp = len(flatv(e.vel)); A.fol = tmax(0.0f, A.fol - dt); A.slam = tmax(0.0f, A.slam - dt);
    if (e.type == E_HELI) { e.up = V(0, 1, 0); e.spin += dt * 31; if (e.spin > 200 * PI) e.spin -= 200 * PI; return; }   // (how it tilts is flying: heliStep)
    const vec3 n = e.air ? V(0, 1, 0) : groundN(e.pos.x, e.pos.z); if (dot(e.up, e.up) < 0.25f) e.up = n; e.up = norm(mix(e.up, n, tmin(1.0f, dt * (e.air ? 3.0f : 11.0f))));
    if (e.type == E_SLED || e.type == E_GROOM) {
        e.spin += dt * sp; if (e.spin > 1000) e.spin -= 1000; const bool sled = e.type == E_SLED;   // metres of track gone round
        const float rev = e.mode == 1 ? 0.03f * sinf(e.anim * 70) : 0.0f, want = sled ? (e.mode == 2 ? 0.16f : e.mode == 1 ? 0.05f : e.air ? clampf(e.vy * 0.03f, -0.3f, 0.3f) : 0.0f) : 0.012f * sinf(e.anim * 9);
        e.pit += (want + rev - e.pit) * tmin(1.0f, dt * 7); e.rol += ((sled ? e.lean * 0.55f : 0.0f) + 0.012f * sinf(e.anim * 23) - e.rol) * tmin(1.0f, dt * 7); return; }
    // four legs: a gallop that lengthens with speed; down on the belly before a pounce, stretched out in it
    A.gait += dt * tmin(17.0f, 3.5f + sp * 0.42f); if (A.gait > 200 * PI) A.gait -= 200 * PI;
    A.cr.to(e.mode == 1 ? 1.0f : 0.0f, 14, 0.7f, dt); A.air.to(e.air ? 1.0f : 0.0f, 16, 0.75f, dt); A.hd.to(clampf(wrapAngle(atan2f(P.pos.x - e.pos.x, P.pos.z - e.pos.z) - e.heading), -0.9f, 0.9f) * (len(P.pos - e.pos) < 60 ? 1.0f : 0.0f), 8, 0.8f, dt);
    const float run = tmin(1.0f, sp / 10); e.pit += ((e.air ? clampf(e.vy * 0.07f, -0.5f, 0.45f) : 0.07f * run * sinf(A.gait + 0.6f)) - e.pit) * tmin(1.0f, dt * 14); e.rol += (e.lean * 0.7f + 0.3f * e.flinch * sinf(e.anim * 30) - e.rol) * tmin(1.0f, dt * 9);
}
