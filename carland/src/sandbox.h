// sandbox.h - the living city around the races: police who notice reckless driving and give chase, damage that
// dents and slows the cars, traffic lights the traffic stops for, people on the pavements, billboard trees, and the
// career (rep, ranks, challenges and what they unlock). Included by main.cpp once the traffic code is defined.
#pragma once

// ------------------------------------------------------------------ the career
static const int NRANK = 5;
static const char* RANK_NAME[NRANK] = { "ROOKIE", "STREET RACER", "PRO", "ACE", "LEGEND" };
static const int RANK_REP[NRANK] = { 0, 800, 2500, 6000, 12000 };
static const int CAR_RANK[NCARS] = { 0, 0, 1, 1, 2, 2, 3, 4,   0, 0, 0, 1, 0, 0, 1, 2, 2 };   // the working fleet is easy to get into; the big rigs take a little standing
static int rankOf(int rep) { int r = 0; for (int i = 0; i < NRANK; i++) if (rep >= RANK_REP[i]) r = i; return r; }
static int myRank() { return rankOf(SV.rep); }
static int tierRank(int tier) { return tier <= 2 ? 0 : tier <= 4 ? 1 : tier <= 6 ? 2 : tier <= 8 ? 3 : 4; }   // the rank an event of this tier needs
static int carRank(int id) { return CAR_RANK[id]; }
enum { CHL_BLITZ, CHL_CIRCUIT, CHL_CHECK, CHL_ESCAPE, CHL_ESCAPE3, CHL_SMASH, CHL_DRIVE, CHL_WIN10, NCHAL };
struct Challenge { const char* name; const char* desc; int rep, cash; };
static const Challenge CHAL[NCHAL] = {
    { "BEAT THE CLOCK", "win a blitz", 250, 1500 },
    { "LAP LEADER", "win a circuit race", 250, 1500 },
    { "SHORTCUT KING", "win a checkpoint race", 250, 1500 },
    { "CLEAN GETAWAY", "escape a police pursuit", 300, 2000 },
    { "MOST WANTED", "escape a three-star pursuit", 600, 5000 },
    { "WRECKING CREW", "smash 100 cones, barrels and bales", 300, 2000 },
    { "LONG HAUL", "drive 50 km", 400, 3000 },
    { "CHAMPION", "win 10 events", 1000, 10000 },
};
static bool chalDone(int i) { return (SV.chal >> i) & 1; }
static bool chalMet(int i) {
    switch (i) {
    case CHL_BLITZ: return SV.winK[RK_BLITZ] > 0; case CHL_CIRCUIT: return SV.winK[RK_CIRCUIT] > 0; case CHL_CHECK: return SV.winK[RK_CHECKPOINT] > 0;
    case CHL_ESCAPE: return SV.escapes > 0; case CHL_ESCAPE3: return SV.bestStars >= 3; case CHL_SMASH: return SV.smashed >= 100; case CHL_DRIVE: return SV.driven >= 50000;
    default: return SV.wins >= 10;
    }
}
static void addRep(int v, const char* why) {
    if (g_cruise || v <= 0) return; int before = myRank(); SV.rep += v; char b[48]; snprintf(b, sizeof b, "+%d REP", v); toast(b, why, CYAN, 0, 2.2f);
    int now = myRank(); if (now > before) { char t[64]; snprintf(t, sizeof t, "PROMOTED: %s", RANK_NAME[now]); toast(t, "new cars and harder events unlocked", GOLD, 1, 4.5f); A.ui(S_WIN, 0.5f); SV.money += 1500 * now; }
}
static void checkChallenges() {
    if (g_cruise) return;
    for (int i = 0; i < NCHAL; i++) if (!chalDone(i) && chalMet(i)) { SV.chal |= 1u << i; char t[64]; snprintf(t, sizeof t, "CHALLENGE: %s", CHAL[i].name); toast(t, CHAL[i].desc, GOLD, 1, 4.0f); SV.money += CHAL[i].cash; addRep(CHAL[i].rep, "challenge complete"); }
}

// ------------------------------------------------------------------ damage: dents in the body, smoke, less power
static void dentCar(Car& c, vec3 at, float impact) {
    const CarSpec& cs = CARS[c.id]; float hl = cs.len * 0.5f, hw = cs.wid * 0.5f;
    vec3 l = qrot(qconj(c.q), at - c.p); l.y += c.st.cgH;   // into the model's own space
    if (fabsf(l.x) / hw > fabsf(l.z) / hl) l.x = l.x < 0 ? -hw : hw; else l.z = l.z < 0 ? -hl : hl;   // onto the body's outline
    l.x = clampf(l.x, -hw, hw); l.z = clampf(l.z, -hl, hl); l.y = clampf(l.y, 0.45f, cs.hgt * 0.62f);
    float k = clampf(impact * 0.016f, 0.03f, 0.3f);
    for (int i = 0; i < c.nd; i++) { vec3 e = c.dentP[i] - l; if (dot(e, e) < 0.5f) { c.dentK[i] = tmin(0.38f, c.dentK[i] + k * 0.6f); return; } }
    if (c.nd < 8) { c.dentP[c.nd] = l; c.dentK[c.nd] = k; c.nd++; return; }
    int w = 0; for (int i = 1; i < 8; i++) if (c.dentK[i] < c.dentK[w]) w = i; c.dentP[w] = l; c.dentK[w] = k;
}
static void damageCar(Car& c, vec3 at, float impact, bool invuln) {
    if (isHeavy(c.id)) impact *= 0.7f; if (impact < 3.5f) return; dentCar(c, at, impact); if (invuln) return;   /* trucks take some stopping */
    c.hp = tmax(0.0f, c.hp - (impact - 3.5f) * 1.5f); c.st.kw = statsFor(c.id, c.tune).kw * (0.55f + 0.45f * clampf(c.hp / 60, 0, 1));
}
static vec3 bonnet(const Car& c) { return c.p + c.fwd() * (CARS[c.id].len * 0.36f) + c.up() * 0.55f; }
static void damageSmoke(const Car& c, float dt) {
    if (c.hp > 30) return; float k = (30 - c.hp) / 30; vec3 at = bonnet(c);   // only a car that's nearly done for
    if (rnd() < dt * (1.5f + 4 * k)) spawnPart(0, at + V(rnd(-0.3f, 0.3f), 0, rnd(-0.3f, 0.3f)), c.v * 0.4f + V(rnd(-0.5f, 0.5f), rnd(1, 2.5f), rnd(-0.5f, 0.5f)), rnd(0.7f, 1.3f), 0.2f + k * 0.2f, V(0.6f - k * 0.4f, 0, 0));
}
static void damageFire(const Car& c) { if (c.hp < 20 && c.hp > 0) glowDisc(bonnet(c) + V(rnd(-0.2f, 0.2f), rnd(0, 0.3f), rnd(-0.2f, 0.2f)), 0.5f + rnd() * 0.3f, V(1.0f, 0.45f, 0.1f), 30); }

// ------------------------------------------------------------------ drawing helpers: lit boxes and flat billboards
static inline void sprV(vec3 p, vec3 n, C3 c, u8 m) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = (i8)(n.x * 127); x.ny = (i8)(n.y * 127); x.nz = (i8)(n.z * 127); x.pad = 0; x.r = c.r; x.g = c.g; x.b = c.b; x.m = m; F.dyn.push_back(x); }
static inline C3 shadeC(C3 c, float k) { return col3(c.r / 255.0f * k, c.g / 255.0f * k, c.b / 255.0f * k); }
// a box turned by q, centred at c (camera-relative)
static void obox(vec3 c, quat q, vec3 he, C3 col, u8 m) {
    vec3 ax[3] = { qrot(q, V(1, 0, 0)), qrot(q, V(0, 1, 0)), qrot(q, V(0, 0, 1)) }; float e[3] = { he.x, he.y, he.z };
    for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
        vec3 n = ax[a] * (float)s, u = ax[(a + 1) % 3] * e[(a + 1) % 3], v = ax[(a + 2) % 3] * e[(a + 2) % 3], o = c + n * e[a];
        sprV(o - u - v, n, col, m); sprV(o + u - v, n, col, m); sprV(o + u + v, n, col, m); sprV(o - u - v, n, col, m); sprV(o + u + v, n, col, m); sprV(o - u + v, n, col, m); }
}
// a flat sprite standing up and facing the screen; (u,v) are metres across and up from its foot, turned by a roll
struct Bill {
    vec3 o, R, U, N; u8 m; float cs = 1, sn = 0;
    vec3 at(float u, float v) const { float ru = u * cs - v * sn, rv = u * sn + v * cs; return o + R * ru + U * rv; }
    void tri(float u0, float v0, float u1, float v1, float u2, float v2, C3 c) const { sprV(at(u0, v0), N, c, m); sprV(at(u1, v1), N, c, m); sprV(at(u2, v2), N, c, m); }
    void quad(float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3, C3 c) const { tri(u0, v0, u1, v1, u2, v2, c); tri(u0, v0, u2, v2, u3, v3, c); }
    void rect(float u0, float v0, float u1, float v1, C3 c) const { quad(u0, v0, u1, v0, u1, v1, u0, v1, c); }
    void disc(float cu, float cv, float r, int n, C3 c, float ry = -1) const { if (ry < 0) ry = r; for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; tri(cu, cv, cu + cosf(a0) * r, cv + sinf(a0) * ry, cu + cosf(a1) * r, cv + sinf(a1) * ry, c); } }
    void limb(float u0, float v0, float u1, float v1, float w0, float w1, C3 c) const { float du = u1 - u0, dv = v1 - v0, l = sqrtf(du * du + dv * dv) + 1e-5f; float nu = -dv / l * 0.5f, nv = du / l * 0.5f; quad(u0 + nu * w0, v0 + nv * w0, u1 + nu * w1, v1 + nv * w1, u1 - nu * w1, v1 - nv * w1, u0 - nu * w0, v0 - nv * w0, c); }
};
static Bill billAt(vec3 rel, u8 m) { Bill b; b.o = rel; vec3 r = V(F.r.x, 0, F.r.z); float l = len(r); b.R = l > 0.01f ? r * (1 / l) : V(1, 0, 0); b.U = V(0, 1, 0); vec3 f = V(F.f.x, 0, F.f.z); b.N = norm(V(-f.x, 0.5f, -f.z) + V(0, 0.01f, 0)); b.m = m; return b; }

static bool g_hideCarGrass;   // no car in the picture, so none to flatten the grass
#include "grass.h"
// ------------------------------------------------------------------ billboard trees (the fine chunks' sprites)
static int g_spriteCount;
// one tree, cut out of flat paper: a trunk, then clumps of leaves back to front. lod: far enough off to do with much less
static void drawTree(const Sprite& s, vec3 rel, bool lod) {
    Bill b = billAt(rel, 15); C3 lf = { s.r, s.g, s.b }, bark = colv(SPECIES[s.kind].bark); float h = s.h, w = s.w, side = (s.seed & 1) ? 1.0f : -1.0f;
    float sway = sinf(g_t * 1.1f + s.x * 0.37f + s.z * 0.21f) * 0.03f * tmin(h, 12.0f);
    auto next = [&] { b.o = b.o * 0.9988f; };   // each piece a hair nearer the eye than the last, or they'd flicker through each other
    auto wood = [&](float u0, float v0, float u1, float v1, float w0, float w1, float k = 1) { next(); b.m = 16; b.limb(u0, v0, u1, v1, w0, w1, shadeC(bark, k)); b.m = 15; };
    auto puff = [&](float u, float v, float r, float ry, float k) { next(); b.disc(u + sway * tmin(1.0f, v / h), v, r, lod ? 7 : 10, shadeC(lf, k), ry); };
    auto leaf = [&](float u0, float v0, float u1, float v1, float u2, float v2, float k) { next(); b.tri(u0, v0, u1, v1, u2, v2, shadeC(lf, k)); };
    switch (s.kind) {
    case SP_OAK: default:   // broad and lumpy
        wood(0, -0.3f, sway * 0.3f, h - w * 1.1f, w * 0.18f, w * 0.12f); if (lod) { puff(0, h - w * 0.95f, w, w * 0.9f, 0.8f); break; }
        puff(-w * 0.42f, h - w * 1.2f, w * 0.72f, w * 0.66f, 0.55f); puff(w * 0.4f, h - w * 1.12f, w * 0.7f, w * 0.64f, 0.65f); puff(0, h - w * 0.92f, w * 0.88f, w * 0.8f, 0.82f); puff(-side * w * 0.22f, h - w * 0.62f, w * 0.55f, w * 0.5f, 1.05f); break;
    case SP_MAPLE:   // an egg of a crown coming to a point, in autumn colors
        wood(0, -0.3f, sway * 0.3f, h * 0.5f, w * 0.17f, w * 0.1f); if (lod) { puff(0, h * 0.58f, w * 0.92f, h * 0.34f, 0.85f); leaf(-w * 0.6f, h * 0.78f, w * 0.6f, h * 0.78f, sway, h, 0.95f); break; }
        puff(-w * 0.45f, h * 0.44f, w * 0.55f, h * 0.17f, 0.55f); puff(w * 0.45f, h * 0.46f, w * 0.55f, h * 0.17f, 0.65f); puff(0, h * 0.58f, w * 0.88f, h * 0.24f, 0.8f); puff(side * w * 0.15f, h * 0.72f, w * 0.62f, h * 0.18f, 0.95f);
        leaf(-w * 0.44f + sway, h * 0.8f, w * 0.44f + sway, h * 0.8f, sway, h, 1.1f); break;
    case SP_BIRCH:   // a thin white trunk with black marks, and light airy leaves
        wood(0, -0.3f, sway * 0.7f, h * 0.88f, w * 0.15f, w * 0.05f); if (lod) { puff(0, h * 0.64f, w * 0.75f, h * 0.34f, 0.9f); break; }
        next(); b.m = 16; for (int k = 0; k < 4; k++) { float v = h * (0.06f + 0.085f * k), e = w * 0.065f; b.rect(k & 1 ? -e * 0.2f : -e, v, k & 1 ? e : e * 0.3f, v + 0.12f, col3(0.08f, 0.08f, 0.08f)); } b.m = 15;
        puff(-side * w * 0.4f, h * 0.47f, w * 0.5f, h * 0.09f, 0.7f); puff(side * w * 0.42f, h * 0.57f, w * 0.55f, h * 0.1f, 0.82f); puff(-side * w * 0.3f, h * 0.68f, w * 0.55f, h * 0.1f, 0.95f); puff(side * w * 0.22f, h * 0.79f, w * 0.48f, h * 0.1f, 1.02f); puff(0, h * 0.91f, w * 0.32f, h * 0.09f, 1.12f); break;
    case SP_WILLOW: {   // a dome with long curtains hanging from it
        wood(0, -0.3f, side * w * 0.08f, h * 0.7f, w * 0.17f, w * 0.12f); int n = lod ? 4 : 9; puff(0, h * 0.7f, w * 0.88f, h * 0.27f, 0.62f);
        for (int k = 0; k < n; k++) { float t = (k + 0.5f) / n * 2 - 1, u = t * w * 0.86f, top = h * (0.93f - 0.3f * t * t), end = h * (0.12f + 0.14f * ((s.seed >> (k % 6)) & 1)), hw = w / n * 1.25f; leaf(u - hw, top - h * 0.12f, u + hw, top - h * 0.12f, u * 1.12f + sway * 2.2f, end, k & 1 ? 0.8f : 0.98f); }
        puff(0, h * 0.82f, w * 0.66f, h * 0.17f, 1.05f); break; }
    case SP_POPLAR:   // a tall upright feather
        wood(0, -0.3f, 0, h * 0.3f, w * 0.2f, w * 0.16f); puff(0, h * 0.54f, w * 0.92f, h * 0.42f, 0.72f); if (lod) break;
        puff(side * w * 0.22f, h * 0.46f, w * 0.58f, h * 0.28f, 0.88f); puff(-side * w * 0.12f, h * 0.68f, w * 0.52f, h * 0.25f, 1.04f); leaf(-w * 0.34f + sway, h * 0.88f, w * 0.34f + sway, h * 0.88f, sway * 1.2f, h * 1.02f, 0.95f); break;
    case SP_CYPRESS:   // a dark flame
        wood(0, -0.3f, 0, h * 0.12f, w * 0.28f, w * 0.24f); next(); b.quad(0, h * 0.05f, w, h * 0.3f, sway, h, -w, h * 0.3f, shadeC(lf, 0.72f)); leaf(-w * 0.55f, h * 0.3f, w * 0.75f, h * 0.3f, sway, h * 0.97f, 0.95f); if (!lod) leaf(-w * 0.1f, h * 0.36f, w * 0.5f, h * 0.36f, sway, h * 0.9f, 1.15f); break;
    case SP_CHERRY:   // forked dark branches under a cloud of blossom
        wood(0, -0.3f, 0, h * 0.35f, w * 0.17f, w * 0.13f); wood(0, h * 0.33f, -w * 0.5f, h * 0.66f, w * 0.11f, w * 0.05f); wood(0, h * 0.33f, w * 0.5f, h * 0.68f, w * 0.11f, w * 0.05f); if (lod) { puff(0, h * 0.7f, w, h * 0.28f, 0.92f); break; }
        puff(-w * 0.55f, h * 0.62f, w * 0.46f, h * 0.15f, 0.72f); puff(w * 0.56f, h * 0.64f, w * 0.44f, h * 0.15f, 0.78f); puff(0, h * 0.72f, w * 0.66f, h * 0.2f, 0.9f); puff(-side * w * 0.35f, h * 0.8f, w * 0.42f, h * 0.14f, 1.0f); puff(side * w * 0.28f, h * 0.86f, w * 0.4f, h * 0.13f, 1.08f); break;
    case SP_JACARANDA:   // spreading limbs and a wide purple top
        wood(0, -0.3f, side * w * 0.05f, h * 0.42f, w * 0.14f, w * 0.1f); wood(side * w * 0.05f, h * 0.4f, -w * 0.55f, h * 0.74f, w * 0.09f, w * 0.04f); wood(side * w * 0.05f, h * 0.4f, w * 0.55f, h * 0.72f, w * 0.09f, w * 0.04f); if (lod) { puff(0, h * 0.78f, w, h * 0.2f, 0.9f); break; }
        puff(-w * 0.55f, h * 0.72f, w * 0.48f, h * 0.11f, 0.7f); puff(w * 0.55f, h * 0.7f, w * 0.48f, h * 0.11f, 0.76f); puff(0, h * 0.8f, w * 0.7f, h * 0.14f, 0.9f); puff(-side * w * 0.3f, h * 0.88f, w * 0.45f, h * 0.1f, 1.08f); break;
    case SP_GINKGO:   // gold, in layers like a stack of fans
        wood(0, -0.3f, sway * 0.5f, h * 0.8f, w * 0.15f, w * 0.05f); if (lod) { leaf(-w, h * 0.3f, w, h * 0.3f, sway, h, 0.9f); break; }
        puff(-w * 0.4f, h * 0.38f, w * 0.58f, h * 0.1f, 0.66f); puff(w * 0.42f, h * 0.43f, w * 0.56f, h * 0.1f, 0.75f); puff(0, h * 0.55f, w * 0.7f, h * 0.13f, 0.86f); puff(side * w * 0.12f, h * 0.71f, w * 0.52f, h * 0.12f, 0.97f); puff(0, h * 0.87f, w * 0.32f, h * 0.12f, 1.08f); break;
    case SP_FRUIT: {   // small and round, hung with oranges, apples or lemons
        wood(0, -0.3f, 0, h * 0.45f, w * 0.17f, w * 0.13f); puff(0, h * 0.62f, w * 0.95f, h * 0.36f, 0.72f); if (lod) break; puff(-side * w * 0.2f, h * 0.72f, w * 0.62f, h * 0.24f, 0.98f);
        C3 fr = s.seed % 3 == 0 ? col3(0.95f, 0.45f, 0.05f) : s.seed % 3 == 1 ? col3(0.8f, 0.1f, 0.07f) : col3(0.95f, 0.82f, 0.12f); next(); for (int k = 0; k < 8; k++) { float a = k * 2.4f + s.seed, r = 0.25f + 0.07f * k; b.disc(cosf(a) * r * w + sway * 0.6f, h * 0.62f + sinf(a) * r * h * 0.36f, 0.13f, 5, fr); } break; }
    case SP_ACACIA:   // a flat-topped parasol on spread fingers
        wood(0, -0.3f, side * w * 0.06f, h * 0.45f, w * 0.1f, w * 0.08f); wood(side * w * 0.06f, h * 0.43f, -w * 0.6f, h * 0.84f, w * 0.06f, w * 0.03f); wood(side * w * 0.06f, h * 0.43f, w * 0.6f, h * 0.82f, w * 0.06f, w * 0.03f); if (lod) { puff(0, h * 0.89f, w, h * 0.11f, 0.85f); break; }
        wood(side * w * 0.06f, h * 0.43f, w * 0.1f, h * 0.86f, w * 0.05f, w * 0.03f); puff(-w * 0.5f, h * 0.85f, w * 0.52f, h * 0.075f, 0.65f); puff(w * 0.5f, h * 0.83f, w * 0.5f, h * 0.075f, 0.72f); puff(0, h * 0.91f, w * 0.82f, h * 0.085f, 0.95f); break;
    case SP_STONEPINE:   // a bare red trunk with clouds of needles at the top
        wood(0, -0.3f, side * w * 0.12f, h * 0.45f, w * 0.17f, w * 0.13f); wood(side * w * 0.12f, h * 0.44f, 0, h * 0.86f, w * 0.13f, w * 0.07f); if (lod) { puff(0, h * 0.86f, w, h * 0.13f, 0.85f); break; }
        wood(side * w * 0.1f, h * 0.55f, side * w * 0.6f, h * 0.68f, w * 0.06f, w * 0.03f); puff(side * w * 0.62f, h * 0.7f, w * 0.36f, h * 0.05f, 0.8f); puff(-w * 0.42f, h * 0.82f, w * 0.52f, h * 0.075f, 0.68f); puff(w * 0.42f, h * 0.84f, w * 0.52f, h * 0.075f, 0.78f); puff(0, h * 0.92f, w * 0.68f, h * 0.085f, 1.05f); break;
    case SP_EUCALYPTUS:   // tall and pale, with separate tufts of gray-green
        wood(0, -0.3f, -side * w * 0.08f, h * 0.5f, w * 0.15f, w * 0.11f); wood(-side * w * 0.08f, h * 0.49f, side * w * 0.1f, h * 0.88f, w * 0.11f, w * 0.04f); if (lod) { puff(0, h * 0.75f, w * 0.75f, h * 0.24f, 0.88f); break; }
        wood(-side * w * 0.08f, h * 0.48f, side * w * 0.6f, h * 0.64f, w * 0.06f, w * 0.03f); wood(0, h * 0.6f, -side * w * 0.55f, h * 0.76f, w * 0.06f, w * 0.03f);
        puff(side * w * 0.62f, h * 0.66f, w * 0.4f, h * 0.075f, 0.75f); puff(-side * w * 0.55f, h * 0.77f, w * 0.45f, h * 0.085f, 0.85f); puff(side * w * 0.42f, h * 0.83f, w * 0.42f, h * 0.08f, 0.95f); puff(0, h * 0.92f, w * 0.44f, h * 0.085f, 1.1f); break;
    case SP_SPRUCE: case SP_SNOWSPRUCE: {   // stacked skirts
        wood(0, -0.3f, 0, h * 0.3f, w * 0.18f, w * 0.18f); int n = lod ? 2 : 4;
        for (int k = 0; k < n; k++) { float t = k / (float)n, base = h * (0.13f + 0.74f * t), top = tmin(h, base + h * (lod ? 0.6f : 0.4f)), hw = w * (1 - 0.8f * t), sw = sway * (t + 0.25f); leaf(-hw, base, hw, base, sw, top, 0.76f + 0.1f * k); if (!lod) leaf(-side * hw, base, -side * hw * 0.1f, base + (top - base) * 0.3f, sw, top, 0.56f + 0.08f * k); } break; }
    case SP_REDWOOD: {   // a great red column, bare for the first third
        wood(0, -0.3f, 0, h * 0.35f, w * 0.52f, w * 0.34f); wood(0, h * 0.34f, 0, h * 0.8f, w * 0.34f, w * 0.12f, 0.85f); if (!lod) wood(side * w * 0.09f, -0.3f, side * w * 0.05f, h * 0.35f, w * 0.12f, w * 0.06f, 1.35f); int n = lod ? 3 : 7;
        for (int k = 0; k < n; k++) { float t = k / (float)n, base = h * (0.28f + 0.6f * t), top = tmin(h, base + h * (lod ? 0.4f : 0.2f)), hw = w * (1 - 0.72f * t) * (lod || !((s.seed >> k) & 1) ? 1.0f : 0.8f), of = lod ? 0 : ((k & 1) ? w * 0.12f : -w * 0.12f) * (1 - t); leaf(of - hw, base, of + hw, base, sway * t, top, 0.7f + 0.4f * t); if (!lod) leaf(of - hw, base, of, base + (top - base) * 0.3f, sway * t, top, 0.52f + 0.35f * t); } break; }
    case SP_PALM: case SP_DATE: {
        bool date = s.kind == SP_DATE; float bend = side * (date ? 0.03f : 0.06f + (s.seed % 7) * 0.025f) * h, tk = date ? 0.62f : 0.34f; int seg = lod ? 2 : 5;
        auto P = [&](float t, float& u, float& v) { u = (bend + sway) * t * t; v = h * t; }; next(); b.m = 16;
        for (int k = 0; k < seg; k++) { float u0, v0, u1, v1; P(k / (float)seg, u0, v0); P((k + 1) / (float)seg, u1, v1); b.limb(u0, v0 - (k ? 0.0f : 0.3f), u1, v1 + 0.05f, tk * (1 - 0.35f * k / seg), tk * (1 - 0.35f * (k + 1) / seg), shadeC(bark, k & 1 ? 1.3f : 1.0f)); }
        float tu, tv; P(1, tu, tv); b.m = 15; int nf = lod ? 5 : date ? 12 : 8; float a0 = date ? -0.24f : -0.12f;
        for (int k = 0; k < nf; k++) {
            float a = PI * (a0 + (1 - 2 * a0) * k / (nf - 1)), L = w * (0.85f + 0.15f * ((s.seed >> (k % 5)) & 1)), cu = cosf(a), sv = sinf(a);
            float mu = tu + cu * L * 0.5f, mv = tv + sv * L * (date ? 0.5f : 0.35f) + L * 0.12f, eu = tu + cu * L, ev = tv + sv * L * (date ? 0.62f : 0.2f) - L * (date ? 0.25f : 0.45f), wd = L * (date ? 0.09f : 0.16f), sh = k & 1 ? 0.75f : 1.0f;
            leaf(tu, tv + 0.1f, mu - sv * wd, mv + cu * wd, mu + sv * wd, mv - cu * wd, sh); b.tri(mu - sv * wd, mv + cu * wd, eu, ev, mu + sv * wd, mv - cu * wd, shadeC(lf, sh));
        }
        if (!lod) { next(); b.disc(tu, tv - 0.15f, date ? 0.45f : 0.35f, 6, col3(0.18f, 0.12f, 0.06f)); if (date) for (int k = -1; k <= 1; k += 2) b.disc(tu + k * 0.5f, tv - 0.6f, 0.24f, 6, col3(0.85f, 0.42f, 0.08f), 0.42f); }
        break; }
    case SP_JOSHUA: {   // forked arms, each ending in a ball of spikes
        static const float A[5][4] = { { 0, 0.42f, -0.62f, 0.68f }, { 0, 0.42f, 0.55f, 0.74f }, { -0.3f, 0.55f, -0.28f, 0.88f }, { 0.28f, 0.58f, 0.2f, 0.94f }, { 0.4f, 0.66f, 0.9f, 0.62f } }; int n = lod ? 3 : 5;
        wood(0, -0.3f, 0, h * 0.44f, w * 0.2f, w * 0.16f); for (int k = 0; k < n; k++) wood(side * A[k][0] * w, A[k][1] * h, side * A[k][2] * w, A[k][3] * h, w * 0.14f, w * 0.11f);
        for (int k = 0; k < n; k++) { float u = side * A[k][2] * w, v = A[k][3] * h, r = w * 0.36f; int m = lod ? 4 : 9; next(); for (int q = 0; q < m; q++) { float a = q * 2 * PI / m + k, c = cosf(a), t = sinf(a); b.tri(u - t * r * 0.28f, v + c * r * 0.28f, u + t * r * 0.28f, v - c * r * 0.28f, u + c * r, v + t * r, shadeC(lf, q & 1 ? 0.75f : 1.05f)); } } break; }
    case SP_DEAD: {   // bare branches
        static const float A[7][4] = { { 0, 0.35f, -0.7f, 0.62f }, { 0, 0.45f, 0.75f, 0.76f }, { 0.02f, 0.62f, -0.5f, 0.9f }, { -0.4f, 0.5f, -0.95f, 0.54f }, { 0.4f, 0.62f, 0.45f, 0.9f }, { -0.36f, 0.82f, -0.12f, 0.96f }, { 0.55f, 0.68f, 1.0f, 0.66f } };
        wood(0, -0.3f, 0, h * 0.5f, w * 0.17f, w * 0.1f); wood(0, h * 0.49f, side * w * 0.1f, h, w * 0.1f, 0.03f); for (int k = 0; k < (lod ? 3 : 7); k++) wood(side * A[k][0] * w, A[k][1] * h, side * A[k][2] * w, A[k][3] * h, w * (k < 3 ? 0.08f : 0.045f), 0.03f, k & 1 ? 1.2f : 0.95f); break; }
    }
}
static std::vector<Sprite> g_treeRow;   // the self-test's row of one of each, drawn instead of the world's trees; positions are local
static bool g_bushRow; static vec3 g_bushAt[BU_COUNT];   // and one of each bush, on top of the world
static void drawSprites() {
    if (g_bushRow) { MB mb; mb.v = &F.dyn; for (int k = 0; k < BU_COUNT; k++) { u32 s = 4321 + k * 977; bush(mb, k, g_bushAt[k] - g_camL, 1.2f, s); } return; }
    if (!g_treeRow.empty()) { g_spriteCount = (int)g_treeRow.size(); for (const Sprite& s : g_treeRow) drawTree(s, V(s.x, s.y, s.z) - g_camL, false); return; }
    g_spriteCount = 0; const size_t BUDGET = 660000; double cwx = g_ox + g_camL.x, cwz = g_oz + g_camL.z; vec3 fh = V(F.f.x, 0, F.f.z); float fl = len(fh); if (fl > 0.05f) fh = fh * (1 / fl);
    for (auto& kv : WLD.chunks) {
        const Chunk& ch = kv.second; if (ch.lod != 0 || !ch.data || ch.data->sprites.empty()) continue;
        double ox = ch.cx * (double)CHUNK, oz = ch.cz * (double)CHUNK; if (len2d((float)(ox + 80 - cwx), (float)(oz + 80 - cwz)) > 520) continue;
        float lx = (float)(ox - g_ox), lz = (float)(oz - g_oz);
        for (const Sprite& s : ch.data->sprites) {
            vec3 rel = V(lx + s.x, s.y, lz + s.z) - g_camL; float d = len2d(rel.x, rel.z); if (d > 400) continue;
            float along = rel.x * fh.x + rel.z * fh.z; if (along < -s.w - 4) continue; float lat = fabsf(rel.x * fh.z - rel.z * fh.x); if (along > 0 && lat > along * F.tx * 1.15f + s.w + 6) continue;
            if (F.dyn.size() > BUDGET) return; g_spriteCount++; drawTree(s, rel, d > 150);
        }
    }
}

// ------------------------------------------------------------------ traffic lights at the town crossroads
// ax: the directions its two crossing streets run in. stop: from the middle to the stop line. posts: where the lights stand
struct Junc { bool lit; DP p; float off, stop; vec3 ax[2]; int nposts; DP posts[2]; };
static std::unordered_map<u64, Junc> g_junc; static u32 g_juncSeed;
static const float LCYC = 22;
static const Junc& juncAt(NodeId n) {
    if (g_juncSeed != g_seed) { g_junc.clear(); g_juncSeed = g_seed; }
    u64 k = nkey(n); auto it = g_junc.find(k); if (it != g_junc.end()) return it->second;
    if (g_junc.size() > 20000) g_junc.clear();
    GraphCache gc; Junc j = {}; j.p = nodePos(n); j.off = (hash2(n.i, n.j, g_seed + 900) % 1000) / 1000.0f * LCYC; j.ax[0] = V(1, 0, 0); j.ax[1] = V(0, 0, 1);
    // lights go where main roads meet, at the foot of the slip roads, where a street crosses an avenue, and at some downtown corners.
    // Side streets that only join an avenue, and everything in the suburbs, do without
    const Corner c = n.t ? cornerOf(n) : Corner(); bool want = n.t && c.town && !c.round && c.deg >= 3; std::vector<GEdge> ed; if (want) edgesOf(n, ed); bool slip = false; for (const GEdge& e : ed) if (e.hwy) slip = true;
    if (n.t == 2 && !slip) want = want && c.deg >= 4 && hash2(n.i * 5 + n.k, n.j, g_seed + 901) % 10 < 7; if (n.t == 3) { Zone zn = faceGet(n.i, n.j, n.k & 3).zone; want = want && c.deg >= 4 && (c.wide > 10 || (zn == Z_DOWNTOWN && hash2(n.k, n.i + n.j, g_seed + 902) % 10 < 6)); }
    if (n.t == 2 && slip && c.town) want = true;
    if (want) {
        std::vector<DP> pts; struct Arm { float a, w; }; std::vector<Arm> arms; float wide = 0;
        for (const GEdge& e : ed) if (!e.hwy) { edgePts(e, pts); size_t k = 1; while (k + 1 < pts.size() && dist2d(pts[k], c.p) < 9) k++; DP q = pts[k]; Arm r = { atan2f((float)(q.z - c.p.z), (float)(q.x - c.p.x)), roadHW(e.kind) - roadEdgeW(e.kind) }; arms.push_back(r); if (r.w > wide) { wide = r.w; j.ax[0] = V(cosf(r.a), 0, sinf(r.a)); j.ax[1] = V(-j.ax[0].z, 0, j.ax[0].x); } }
        j.lit = true; j.stop = c.wide + 7.4f; std::sort(arms.begin(), arms.end(), [](const Arm& a, const Arm& b) { return a.a < b.a; });
        // a post in the corner between two streets, just clear of both; two of them, as far round from each other as they come
        int m = (int)arms.size(); std::vector<DP> spot; for (int k = 0; k < m && j.lit; k++) { const Arm &a = arms[k], &b = arms[(k + 1) % m]; float gap = b.a - a.a; if (gap <= 0) gap += 2 * PI; if (gap < 0.9f) continue;
            float half = tmin(gap * 0.5f, PI * 0.5f), d = (tmax(a.w, b.w) + 1.3f) / sinf(half), th = a.a + gap * 0.5f; DP q = { c.p.x + cosf(th) * d, c.p.z + sinf(th) * d }; q.y = roadY(q.x, q.z); spot.push_back(q); }
        if (!spot.empty()) { j.posts[0] = spot[0]; j.nposts = 1; double bd = 1; for (const DP& q : spot) { double d = dist2d(q, spot[0]); if (d > bd) { bd = d; j.posts[1] = q; j.nposts = 2; } } }
    }
    return g_junc[k] = j;
}
// 0 green, 1 amber, 2 red for traffic moving along the first street (0) or the one across it (1)
static int lightState(const Junc& j, int axis) { float t = fmodf(g_t + j.off, LCYC); if (axis == 0) return t < 9 ? 0 : t < 11 ? 1 : 2; return t < 11 ? 2 : t < 20 ? 0 : 1; }
static int axisOf(const Junc& j, vec3 d) { return fabsf(dot(d, j.ax[0])) > fabsf(dot(d, j.ax[1])) ? 0 : 1; }
// is the next junction on this car's route showing it red? stopDist: metres to the stop line
static bool redAhead(Agent& a, float& stopDist) {
    vec3 f = a.car.fwd(); f.y = 0; f = norm(f); double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); float spd = a.car.speed();
    for (const GEdge& e : a.edges) {
        if (!e.to.t) continue; DP p = nodePos(e.to); float dx = (float)(p.x - wx), dz = (float)(p.z - wz); float along = dx * f.x + dz * f.z, lat = fabsf(dx * f.z - dz * f.x);
        if (along < 7 || lat > 16) continue; if (along > 60 || fabsf(p.y - a.car.p.y) > 6) return false;
        const Junc& j = juncAt(e.to); if (!j.lit) { if (along < 45) continue; return false; } int st = lightState(j, axisOf(j, f)); if (st == 0) return false;
        float sd = along - j.stop - tmax(0.0f, noseOf(a.car.id) - 2.4f); if (st == 1 && sd < spd * spd / (2 * 5.0f)) return false;   // too close to stop on amber: carry on through
        stopDist = sd; return sd > -3;
    }
    return false;
}
// the junctions with lights within 330 m or so of a place, looked up again only once it has moved a way
static const std::vector<NodeId>& litNear(double x, double z) {
    static std::vector<NodeId> lit; static double lx = 1e18, lz = 0; static u32 seed; if (seed == g_seed && fabs(x - lx) < 60 && fabs(z - lz) < 60) return lit;
    GraphCache gc; seed = g_seed; lx = x; lz = z; lit.clear(); std::vector<NodeId> ns; nodesIn(x - 320, z - 320, x + 320, z + 320, ns); for (const NodeId& n : ns) if (juncAt(n).lit) lit.push_back(n); return lit;
}
static void drawSignals() {
    double cx = g_ox + g_camL.x, cz = g_oz + g_camL.z;
    C3 pole = col3(0.07f, 0.07f, 0.08f); static const vec3 LC[3] = { {0.25f, 1.0f, 0.45f}, {1.0f, 0.7f, 0.12f}, {1.0f, 0.12f, 0.06f} };
    for (const NodeId& n : litNear(cx, cz)) {
        const Junc& j = juncAt(n); if (len2d((float)(j.p.x - cx), (float)(j.p.z - cz)) > 240) continue;
        for (int c = 0; c < j.nposts; c++) {
            vec3 base = toLocal(j.posts[c].x, j.posts[c].y - 0.2f, j.posts[c].z) - g_camL; quat q = qyaw(yawOf(j.ax[0]));
            obox(base + V(0, 2.8f, 0), q, V(0.09f, 2.8f, 0.09f), pole, 12);
            vec3 head = base + V(0, 5.3f, 0); obox(head, q, V(0.32f, 0.55f, 0.32f), pole, 13);
            for (int f = 0; f < 4; f++) { int ax = f & 1, st = lightState(j, ax); vec3 off = j.ax[ax] * (f & 2 ? 0.34f : -0.34f) + V(0, 0.15f, 0);   // a lamp facing each way
                glowDisc(head + off + g_camL, 0.32f, LC[st], 34); obox(head + off, q, V(0.05f, 0.13f, 0.05f), colv(LC[st]), 14); }
        }
    }
}

// ------------------------------------------------------------------ the police
struct Heat { float heat, bustT, lostT, freezeT, msgCool, speedT; bool pursuit; u64 lastJ; };
static Heat g_heat;
static bool copsOn() { return cfg.cops != 0; }
static int heatStars() { return g_heat.pursuit ? tmin(5, tmax(1, (int)g_heat.heat)) : 0; }
static bool copLive(const Agent& a) { return a.role == ROLE_COP && a.burnT <= 0 && a.car.hp > 0; }
static bool copSees(vec3 at, float range) { for (const Agent& a : g_ag) if (copLive(a)) { vec3 d = a.car.p - at; if (len2d(d.x, d.z) < range) return true; } return false; }
static void offence(const char* what, float amt) {
    if (!copsOn() || g_heat.freezeT > 0) return; if (!copSees(g_pc.p, g_heat.pursuit ? 260.0f : 95.0f)) return;
    g_heat.heat = tmin(5.99f, g_heat.heat + amt); g_heat.lostT = 0;
    if (!g_heat.pursuit && g_heat.heat >= 1) { g_heat.pursuit = true; toast("POLICE PURSUIT", what, RED, 1, 3.0f); A.ui(S_LOSE, 0.4f, 1.3f); }
    else if (g_heat.msgCool <= 0) { toast(what, g_heat.pursuit ? "the heat is rising" : "a cop saw that", RED, 0, 1.6f); g_heat.msgCool = 3; }
}
static void stopPursuit() { g_heat.heat = 0; g_heat.pursuit = false; g_heat.bustT = g_heat.lostT = 0; for (Agent& a : g_ag) if (a.role == ROLE_COP) a.chasing = false; }
static bool spawnCop(bool pursuit) {
    GraphCache gc; float ang = rnd(0, 2 * PI), r = pursuit ? rnd(150, 260) : rnd(180, 380);
    double x = pWX() + cosf(ang) * r, z = pWZ() + sinf(ang) * r; NodeId n; if (!nearestNode(x, z, n)) return false;
    DP np = nodePos(n); if (len2d((float)(np.x - pWX()), (float)(np.z - pWZ())) < 120) return false;
    Agent a = Agent(); a.role = ROLE_COP; NodeId e, ep; walkEdges(n, n, false, 5, a.edges, e, ep); if (a.edges.empty()) return false; a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); if (a.path.p.size() < 8) return false;
    DP p = a.path.at(4), q = a.path.at(8); for (Agent& o : g_ag) { vec3 d = o.car.p - toLocal(p.x, 0, p.z); if (len2d(d.x, d.z) < 14) return false; }
    int id = heatStars() >= 3 ? 6 : 1; Tune t; memset(&t, 0, sizeof t); t.up[UP_ENGINE] = 2; t.up[UP_TIRES] = 2; vec3 paint = V(0.035f, 0.04f, 0.055f);
    a.car.init(id, t, paint); a.model = modelFor(id, paint, t);
    float yw = yawOf(V((float)(q.x - p.x), 0, (float)(q.z - p.z))); int idx = a.path.nearest(p.x, p.z, 0, (int)a.path.p.size()); float lane = laneFor(a.lim[idx]);
    placeCar(a.car, p.x + cosf(yw) * lane, p.z + sinf(yw) * lane, yw, p.y);
    a.drv.idx = idx; a.drv.lane = lane; a.drv.skill = 0.9f; a.drv.limit = a.lim[idx]; a.baseSkill = 0.95f; a.chasing = pursuit; snprintf(a.name, sizeof a.name, "POLICE"); g_ag.push_back(a); return true;
}
// a road route from the cop to wherever the player is now
static void copRoute(Agent& a) {
    GraphCache gc; NodeId s, t; a.routed = false;
    double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); if (!nearestNode(wx, wz, s, a.car.p.y) || !nearestNode(pWX(), pWZ(), t, g_pc.p.y) || s == t) return;
    bool up = s.t == 0 || t.t == 0; std::unordered_map<u64, Visit> vis; vec3 d = g_pc.p - a.car.p; search(s, len2d(d.x, d.z) * 2.5 + (up ? 5000 : 600), vis, 0, &t, 5000); if (!vis.count(nkey(t))) return;   /* motorway junctions are a long way apart */
    std::vector<GEdge> es; edgesTo(vis, nkey(t), es); a.edges = es; edgesToPath(es, a.path, &a.lim); if (a.path.p.size() < 3) return;
    if (s.t == 0) { std::vector<DP> pre; mwTo(wx, wz, s, pre); a.path.p.insert(a.path.p.begin(), pre.begin(), pre.end()); a.lim.insert(a.lim.begin(), pre.size(), speedLimit(RD_MOTORWAY)); a.path.finish(); }
    a.drv.idx = a.path.nearest(wx, wz, 0, (int)a.path.p.size(), a.car.p.y); a.routed = true;
}
// back to patrolling the streets from wherever the chase left it
static void repatrol(Agent& a) {
    GraphCache gc; NodeId n; if (!nearestNode(wX(a.car.p.x), wZ(a.car.p.z), n, a.car.p.y)) return; a.edges.clear(); NodeId e, ep;
    if (n.t == 0) { MwRef r = mwRef(n.i); n.j -= r.side; }   // up on a motorway: start from the junction it last passed, so its route runs through where it is
    walkEdges(n, n, false, 5, a.edges, e, ep); a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); a.drv.idx = a.path.nearest(wX(a.car.p.x), wZ(a.car.p.z), 0, (int)a.path.p.size(), a.car.p.y); a.routed = false;
}
static CarInput chaseInput(Agent& a, float dt) {
    (void)dt; vec3 d = g_pc.p - a.car.p; float dist = len2d(d.x, d.z);
    if (dist > 70 && a.routed && a.path.p.size() > 3 && a.path.length() - a.path.s[a.drv.idx] > 20) {
        a.drv.limit = 52; a.drv.skill = 1.02f; a.drv.lane = 0; CarInput in = drivePath(a.car, a.drv, a.path, g_ox, g_oz, false); in.nitro = false; return in; }
    CarInput in = { 0, 0, 0, 0, false }; vec3 tgt = g_pc.p + g_pc.v * clampf(dist / 35, 0.15f, 0.9f); vec3 to = tgt - a.car.p; to.y = 0;
    vec3 f = a.car.fwd(); f.y = 0; f = norm(f); vec3 r = a.car.right(); r.y = 0; r = norm(r);
    float ang = atan2f(dot(to, r), dot(to, f)); in.steer = clampf(ang * 2.4f, -1, 1); in.throttle = 1; float spd = a.car.speed();
    if (fabsf(ang) > 1.1f && spd > 14) { in.throttle = 0.2f; in.brake = 0.4f; }
    if (fabsf(ang) > 2.0f && spd < 6) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; }
    if (dist < 7 && g_pc.speed() < 4) { in.throttle = 0; in.brake = 1; }   // boxing you in
    return in;
}
static void busted() {
    int s = heatStars(); long long fine = g_cruise ? 0 : tmin(SV.money, (long long)(250 * s + 250)); SV.money -= fine;
    char b[64]; if (fine > 0) snprintf(b, sizeof b, "fined %s", money(fine).c_str()); else snprintf(b, sizeof b, "let off with a warning");
    toast("BUSTED!", b, RED, 1, 3.4f); A.ui(S_LOSE, 0.6f); if (!g_cruise) SV.busts++; stopPursuit(); g_heat.freezeT = 3;
}
static void escaped() {
    int s = heatStars(); toast("ESCAPED", "the police lost you", LIME, 1, 3.2f); A.ui(S_WIN, 0.45f);
    if (!g_cruise) { SV.escapes++; SV.bestStars = tmax(SV.bestStars, s); earn(300 * s, "escaped the police"); addRep(80 * s, "got away"); checkChallenges(); }
    stopPursuit();
}
static Agent* g_nearCop; static float g_nearCopD;
static void copUpdate(float dt) {
    Heat& H = g_heat; int want = copsOn() ? (H.pursuit ? tmin(6, 1 + heatStars()) : 2) : 0; int have = 0; g_nearCop = 0; g_nearCopD = 1e9f;
    if (!copsOn() && H.pursuit) stopPursuit();
    for (size_t i = 0; i < g_ag.size();) {
        Agent& a = g_ag[i]; if (a.role != ROLE_COP) { i++; continue; }
        vec3 d = a.car.p - g_pc.p; float dist = len(d); if (a.burnT > 0) a.burnT += dt;
        if (a.car.hp <= 0 && a.burnT <= 0) { a.burnT = 0.001f; sparks(a.car.p, V(0, 1, 0), 30); A.at(S_HIT, a.car.p - g_cam.pos, F.r, 0.8f); for (int k = 0; k < 10; k++) spawnPart(0, a.car.p + V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)), V(rnd(-2, 2), rnd(2, 6), rnd(-2, 2)), rnd(1.2f, 2.2f), rnd(0.8f, 1.2f), V(0.22f, 0, 0)); if (H.pursuit) toast("COP CAR WRECKED", "", ORANGE, 0, 1.6f); }
        bool gone = (a.burnT > 9 && dist > 60) || a.burnT > 25 || dist > (H.pursuit ? 700.0f : 520.0f) || (a.stuckT > 14 && dist > 80) || (a.car.upsideT > 4 && dist > 60) || a.car.p.y < -20 || (have >= want && dist > 220);
        if (gone) { g_ag[i] = g_ag.back(); g_ag.pop_back(); continue; }
        bool live = a.burnT <= 0 && a.car.hp > 0; a.chasing = H.pursuit && live;
        if (a.chasing) { a.routeT -= dt; if (a.routeT <= 0 && dist > 60) { a.routeT = 1.6f + rnd() * 0.6f; copRoute(a); } }
        else if (a.routed) repatrol(a);
        else if (a.path.p.size() > 1 && a.path.length() - a.path.s[a.drv.idx] < 170) extendTraffic(a);
        if (live) { have++; if (dist < g_nearCopD) { g_nearCopD = dist; g_nearCop = &a; } }
        i++;
    }
    static float spT; spT -= dt; if (have < want && spT <= 0) { spT = H.pursuit ? 0.6f : 2.0f; spawnCop(H.pursuit); }
    H.msgCool -= dt; H.freezeT = tmax(0.0f, H.freezeT - dt);
    if (H.pursuit) {
        H.heat = tmin(5.99f, H.heat + dt * 0.012f);
        if (g_nearCop && g_nearCopD < 11 && g_pc.speed() < 3.5f) H.bustT += dt; else H.bustT = tmax(0.0f, H.bustT - dt);
        if (H.bustT > 2.2f) busted();
        else { if (!g_nearCop || g_nearCopD > 170) H.lostT += dt; else H.lostT = tmax(0.0f, H.lostT - dt * 2); if (H.lostT > 10) escaped(); }
    }
    if (g_heat.pursuit && g_nearCop) { A.sirenK = clampf(1 - g_nearCopD / 320, 0, 1) * 0.9f; vec3 rel = g_nearCop->car.p - g_cam.pos; float l = len(rel); A.sirenPan = l > 0.1f ? clampf(dot(rel * (1 / l), F.r), -1, 1) : 0; }
    else A.sirenK = 0;
}
// the player's own driving, as the police see it: speeding past a cop, running red lights
static void heatUpdate(float dt) {
    if (!copsOn() || g_state != ST_DRIVE) return; Heat& H = g_heat; double x = pWX(), z = pWZ(); float spd = g_pc.speed();
    float limit = bioAt(x, z).urban > SUB_T ? 26.0f : 36.0f;
    if (spd > limit && copSees(g_pc.p, 70)) { H.speedT += dt; if (H.speedT > 1.2f) { offence("SPEEDING", 0.6f); H.speedT = -4; } } else if (H.speedT > 0) H.speedT = 0; else H.speedT = tmin(0.0f, H.speedT + dt);
    for (const NodeId& n : litNear(x, z)) { const Junc& j = juncAt(n); DP p = j.p; if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) > 9 * 9 || fabsf(p.y - g_pc.p.y) > 5 || nkey(n) == H.lastJ) continue; H.lastJ = nkey(n);
        if (spd > 7 && lightState(j, axisOf(j, g_pc.v)) == 2) offence("RAN A RED LIGHT", 1.0f); break; }
}
// a light bar on the roof: red and blue, flashing in a chase
static void drawCopLights(const Agent& a) {
    const Car& c = a.car; vec3 u = c.up(), r = c.right(); vec3 top = c.p + u * (CARS[c.id].hgt - c.st.cgH + 0.02f) - g_camL; bool on = a.chasing;
    float ph = fmodf(g_t * 7.0f + (float)(size_t)&a * 0.001f, 2.0f); bool redOn = on && ph < 1, blueOn = on && ph >= 1;
    obox(top, c.vq, V(0.62f, 0.06f, 0.15f), col3(0.05f, 0.05f, 0.06f), 12);
    obox(top + r * -0.32f + u * 0.1f, c.vq, V(0.24f, 0.07f, 0.13f), redOn ? col3(1, 0.12f, 0.08f) : col3(0.35f, 0.04f, 0.04f), redOn ? 14 : 13);
    obox(top + r * 0.32f + u * 0.1f, c.vq, V(0.24f, 0.07f, 0.13f), blueOn ? col3(0.15f, 0.35f, 1) : col3(0.04f, 0.06f, 0.3f), blueOn ? 14 : 13);
    if (on) { vec3 wp = top + g_camL + u * 0.15f; glowDisc(wp + r * (redOn ? -0.32f : 0.32f), 0.9f, redOn ? V(1, 0.1f, 0.05f) : V(0.15f, 0.3f, 1), 55);
        float dd = len(top); if (dd < 140) { Light L; L.pos = top + u * 0.6f; L.radius = 16; L.col = redOn ? V(3.5f, 0.3f, 0.2f) : V(0.4f, 0.8f, 3.5f); F.lights.push_back(L); } }
}

// the same for the fire engine and the ambulance, red and white, with a siren you can hear coming
static void drawBeacons(const Car& c, bool on) {
    float y, z, hw; if (!beaconOf(c.id, y, z, hw)) return; vec3 u = c.up(), r = c.right(), top = c.p + u * (y - c.st.cgH) - c.fwd() * z - g_camL; bool a = fmodf(g_t * 5.0f, 2.0f) < 1;
    obox(top + u * 0.03f, c.vq, V(hw, 0.04f, 0.14f), col3(0.5f, 0.5f, 0.52f), 12);
    for (int s = -1; s <= 1; s += 2) { bool lit = on && (s > 0) == a; obox(top + r * (s * hw * 0.6f) + u * 0.14f, c.vq, V(hw * 0.36f, 0.075f, 0.12f), lit ? col3(1, 0.12f, 0.06f) : col3(0.35f, 0.04f, 0.04f), lit ? 14 : 13); if (lit) glowDisc(top + g_camL + r * (s * hw * 0.6f) + u * 0.16f, 1.0f, V(1, 0.12f, 0.05f), 50); }
    bool wh = on && fmodf(g_t * 7.0f, 2.0f) < 1; obox(top + u * 0.14f, c.vq, V(hw * 0.18f, 0.075f, 0.12f), wh ? col3(1, 0.95f, 0.85f) : col3(0.5f, 0.48f, 0.44f), wh ? 14 : 13);
    if (on && len(top) < 140) { Light L; L.pos = top + u * 0.8f + r * (a ? hw : -hw); L.radius = 18; L.col = V(3.6f, 0.4f, 0.2f); F.lights.push_back(L); }
}

// ------------------------------------------------------------------ people on the pavements (billboard sprites)
struct Ped { double x, z, ox, oz; float y, dx, dz, u, leg, spd, phase, t, roll, rollV; vec3 v; int st; u32 look; };
enum { PD_WALK, PD_DIVE, PD_FLY, PD_DOWN, PD_RUN };
static std::vector<Ped> g_peds;
static bool spawnPed() {
    int pcx = (int)floor(pWX() / CHUNK), pcz = (int)floor(pWZ() / CHUNK); int cx = pcx + (int)(rnd() * 3) - 1, cz = pcz + (int)(rnd() * 3) - 1;
    auto it = WLD.chunks.find(ckey(cx, cz)); if (it == WLD.chunks.end() || it->second.lod != 0 || !it->second.data) return false; const ChunkData* d = it->second.data; if (d->segs.empty()) return false;
    const RSeg& s = d->segs[(size_t)(rnd() * d->segs.size()) % d->segs.size()]; if (!hasPavement(s.kind)) return false;
    float L = len2d(s.bx - s.ax, s.bz - s.az); if (L < 4) return false; float t = rnd(), sx = (s.bx - s.ax) / L, sz = (s.bz - s.az) / L, side = rnd() < 0.5f ? -1.0f : 1.0f;
    float off = s.hw - roadEdgeW(s.kind) * 0.5f; double bx = cx * (double)CHUNK, bz = cz * (double)CHUNK;
    double x = bx + s.ax + (s.bx - s.ax) * t - sz * off * side, z = bz + s.az + (s.bz - s.az) * t + sx * off * side;
    float dd = len2d((float)(x - pWX()), (float)(z - pWZ())); if (dd < 45 || dd > 170) return false; if (bioAt(x, z).urban < SUB_T) return false;
    for (const Ped& o : g_peds) if (fabs(o.x - x) + fabs(o.z - z) < 3) return false;
    Ped p = Ped(); p.x = p.ox = x; p.z = p.oz = z; p.dx = sx; p.dz = sz; p.leg = rnd(8, 26); p.u = rnd(-p.leg, p.leg) * 0.5f; p.spd = (rnd() < 0.5f ? -1.0f : 1.0f) * rnd(1.1f, 1.6f);
    p.phase = rnd(0, 6); p.st = PD_WALK; p.look = (u32)(rnd() * 1e9f); p.y = roadY(x, z); g_peds.push_back(p); return true;
}
// off the bike: the rider goes over the bars, tumbles, gets up and legs it
static void throwRider(const Car& c) {
    if (!c.st.bike) return; Ped p = Ped(); p.x = p.ox = wX(c.p.x); p.z = p.oz = wZ(c.p.z); p.y = c.p.y + 0.4f; float s = c.speed(); vec3 d = s > 1 ? c.v * (1 / s) : c.fwd(); p.dx = d.x; p.dz = d.z; p.leg = 10; p.spd = 1.4f;
    p.look = (u32)(rnd() * 1e9f); p.st = PD_FLY; p.v = c.v * 0.7f + V(rnd(-1, 1), 5.5f, rnd(-1, 1)); p.rollV = (rnd() < 0.5f ? -1.0f : 1.0f) * 7; if (g_peds.size() > 28) g_peds.pop_back(); g_peds.insert(g_peds.begin(), p);
}
static void pedUpdate(float dt) {
    int want = cfg.peds ? 30 : 0;
    for (size_t i = 0; i < g_peds.size();) { Ped& p = g_peds[i]; if (len2d((float)(p.x - pWX()), (float)(p.z - pWZ())) > 210 || g_peds.size() > (size_t)want) { g_peds[i] = g_peds.back(); g_peds.pop_back(); } else i++; }
    for (int k = 0; k < 4 && (int)g_peds.size() < want; k++) spawnPed();
    std::vector<const Car*> cars; cars.push_back(&g_pc); for (const Agent& a : g_ag) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 240) cars.push_back(&a.car); }
    for (Ped& p : g_peds) {
        p.t += dt; vec3 lp = toLocal(p.x, p.y, p.z);
        if (p.st == PD_WALK || p.st == PD_RUN) {
            float sp = p.st == PD_RUN ? 4.2f : fabsf(p.spd); p.phase += dt * sp * 3.2f;
            if (p.st == PD_WALK) { p.u += p.spd * dt; if (fabsf(p.u) > p.leg * 0.5f) { p.spd = -p.spd; p.u = clampf(p.u, -p.leg * 0.5f, p.leg * 0.5f); } p.x = p.ox + p.dx * p.u; p.z = p.oz + p.dz * p.u; }
            else { p.x += p.dx * sp * dt; p.z += p.dz * sp * dt; if (p.t > 3) { p.st = PD_WALK; p.ox = p.x; p.oz = p.z; p.u = 0; p.leg = rnd(6, 14); } }
            GroundHit g; groundAt(WLD, p.x, p.z, g, p.y); p.y = g.h;
            // cars bearing down: jump out of the way
            for (const Car* c : cars) { float spd = c->speed(); if (spd < 4) continue; vec3 rel = lp - c->p; if (fabsf(rel.y) > 3) continue; vec3 vh = V(c->v.x, 0, c->v.z) * (1 / spd);
                float along = dot(rel, vh), lat = rel.x * vh.z - rel.z * vh.x; if (along < -1 || along > spd * 0.9f + 4 || fabsf(lat) > 2.6f) continue;
                float sd = lat > 0 ? 1.0f : -1.0f; if (fabsf(lat) < 0.2f) sd = rnd() < 0.5f ? -1.0f : 1.0f; vec3 side = V(vh.z, 0, -vh.x) * sd;
                p.v = side * rnd(5.5f, 7.0f) + vh * 1.0f + V(0, 3.2f, 0); p.st = PD_DIVE; p.t = 0; p.rollV = -sd * 5.5f; p.dx = side.x; p.dz = side.z; break; }
        } else if (p.st == PD_DIVE || p.st == PD_FLY) {
            p.v.y -= 20 * dt; p.x += p.v.x * dt; p.z += p.v.z * dt; p.y += p.v.y * dt; p.roll += p.rollV * dt;
            GroundHit g; groundAt(WLD, p.x, p.z, g, p.y); if (p.y <= g.h && p.v.y < 0) { p.y = g.h; p.v = V(0, 0, 0); p.st = PD_DOWN; p.t = 0; p.roll = p.roll > 0 ? PI * 0.5f : -PI * 0.5f; }
            if (p.st == PD_DIVE && fabsf(p.roll) > PI * 0.45f) p.rollV = 0;
        } else if (p.st == PD_DOWN) { if (p.t > 1.6f) { p.roll *= expf(-dt * 6); if (p.t > 2.3f) { p.roll = 0; p.st = PD_RUN; p.t = 0; } } }
        // hit anyway: knocked flying, then back on their feet and off
        if (p.st != PD_FLY && p.st != PD_DOWN) for (const Car* c : cars) { float spd = c->speed(); if (spd < 2.5f) continue; Rings cs; carCircles(*c, cs); float r = cs.r;
            vec3 q = toLocal(p.x, p.y, p.z); if (fabsf(q.y - c->p.y) > 2.5f) continue; int k = 0; for (; k < cs.n; k++) { float ex = q.x - cs.p[k].x, ez = q.z - cs.p[k].z; if (ex * ex + ez * ez < (r + 0.35f) * (r + 0.35f)) break; } if (k == cs.n) continue;
            vec3 vh = V(c->v.x, 0, c->v.z); p.v = vh * 0.7f + V(0, 3.5f + spd * 0.12f, 0) + V(rnd(-1.5f, 1.5f), 0, rnd(-1.5f, 1.5f)); p.st = PD_FLY; p.t = 0; p.rollV = (rnd() < 0.5f ? -1.0f : 1.0f) * (4 + spd * 0.2f);
            float l = len(vh); if (l > 0.1f) { p.dx = vh.x / l; p.dz = vh.z / l; }
            A.at(S_BUMP, q - g_cam.pos, F.r, 0.35f, 1.4f); if (c == &g_pc) offence("HIT A PEDESTRIAN", 1.5f); break; }
    }
}
static void drawPeds() {
    static const vec3 COAT[7] = { {0.12f,0.12f,0.14f}, {0.55f,0.42f,0.28f}, {0.36f,0.08f,0.1f}, {0.08f,0.1f,0.2f}, {0.7f,0.66f,0.58f}, {0.1f,0.2f,0.14f}, {0.3f,0.3f,0.32f} };
    static const vec3 SKIN[4] = { {0.86f,0.66f,0.5f}, {0.6f,0.42f,0.3f}, {0.4f,0.27f,0.18f}, {0.95f,0.78f,0.62f} };
    static const vec3 HAT[4] = { {0.05f,0.05f,0.06f}, {0.3f,0.28f,0.26f}, {0.35f,0.22f,0.12f}, {0.5f,0.08f,0.1f} };
    for (const Ped& p : g_peds) {
        vec3 rel = toLocal(p.x, p.y, p.z) - g_camL; if (len2d(rel.x, rel.z) > 170 || dot(rel, F.f) < -2) continue;
        Bill b = billAt(rel, 13); b.cs = cosf(p.roll); b.sn = sinf(p.roll); u32 L = p.look; bool dress = (L >> 3) % 3 == 0, hat = (L >> 5) % 4 != 0, longCoat = (L >> 7) % 2 == 0;
        C3 coat = colv(COAT[L % 7]), skin = colv(SKIN[(L >> 9) % 4]), hatc = colv(HAT[(L >> 11) % 4]), legs = col3(0.06f, 0.06f, 0.07f), shoe = col3(0.03f, 0.03f, 0.03f);
        float run = p.st == PD_RUN ? 1.6f : 1.0f, sw = (p.st == PD_WALK || p.st == PD_RUN) ? sinf(p.phase) * 0.17f * run : (p.st == PD_DIVE || p.st == PD_FLY ? 0.25f : 0.0f);
        // legs, swinging
        b.limb(-0.08f, 0.9f, -0.08f + sw, 0.05f, 0.13f, 0.11f, legs); b.limb(0.08f, 0.9f, 0.08f - sw, 0.05f, 0.13f, 0.11f, legs);
        b.rect(-0.08f + sw - 0.08f, 0, -0.08f + sw + 0.1f, 0.07f, shoe); b.rect(0.08f - sw - 0.08f, 0, 0.08f - sw + 0.1f, 0.07f, shoe);
        // the coat (or a dress), arms and head
        float hem = dress ? 0.55f : longCoat ? 0.62f : 0.85f, hw = dress ? 0.3f : longCoat ? 0.25f : 0.21f;
        b.quad(-hw, hem, hw, hem, 0.22f, 1.48f, -0.22f, 1.48f, coat);
        b.limb(-0.22f, 1.45f, -0.27f - sw * 0.6f, 0.95f, 0.1f, 0.08f, shadeC(coat, 0.8f)); b.limb(0.22f, 1.45f, 0.27f + sw * 0.6f, 0.95f, 0.1f, 0.08f, shadeC(coat, 0.8f));
        b.rect(-0.06f, 1.46f, 0.06f, 1.53f, skin); b.disc(0, 1.63f, 0.115f, 7, skin, 0.13f);
        if (hat) { b.rect(-0.19f, 1.71f, 0.19f, 1.745f, hatc); b.quad(-0.11f, 1.74f, 0.11f, 1.74f, 0.1f, 1.87f, -0.1f, 1.87f, hatc); b.rect(-0.11f, 1.745f, 0.11f, 1.775f, shadeC(hatc, 0.5f)); }
        else b.disc(0, 1.7f, 0.125f, 6, dress ? col3(0.12f, 0.07f, 0.04f) : col3(0.08f, 0.06f, 0.05f), 0.07f);
    }
}

// ------------------------------------------------------------------ HUD pieces
static void drawStar(float cx, float cy, float r, Col c) { for (int i = 0; i < 10; i++) { float a0 = -PI / 2 + i * PI / 5, a1 = -PI / 2 + (i + 1) * PI / 5; float r0 = i % 2 ? r * 0.45f : r, r1 = i % 2 ? r : r * 0.45f; U.tri(cx, cy, cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a1) * r1, cy + sinf(a1) * r1, c); } }
static void drawHeat() {
    Heat& H = g_heat; if (!H.pursuit && H.freezeT <= 0 && H.heat <= 0.05f) return;
    float w = 210.0f * S1, h = 56.0f * S1, x = U.W / 2 - w / 2, y = 12.0f * S1; U.paper(x, y, w, h, RED);
    if (H.freezeT > 0) { U.textf(U.W / 2, y + 18.0f * S1, RED, 2 * S1, 1, "PULLED OVER"); return; }
    U.textf(U.W / 2, y + 7.0f * S1, RED, S1, 1, H.pursuit ? "POLICE PURSUIT" : "THE POLICE ARE WATCHING");
    int st = H.pursuit ? heatStars() : 0; for (int i = 0; i < 5; i++) { float sx = U.W / 2 + (i - 2) * 24.0f * S1, sy = y + 30.0f * S1; drawStar(sx, sy, 9.0f * S1, i < st ? inkOf(RED) : C(0, 0, 0, 0.15f)); }
    if (H.bustT > 0.05f) { U.rect(x + 10.0f * S1, y + h - 10.0f * S1, (w - 20.0f * S1) * clampf(H.bustT / 2.2f, 0, 1), 4.0f * S1, inkOf(RED)); }
    else if (H.lostT > 0.05f) { U.rect(x + 10.0f * S1, y + h - 10.0f * S1, (w - 20.0f * S1) * clampf(H.lostT / 10, 0, 1), 4.0f * S1, C(0.2f, 0.55f, 0.12f)); }
}
static void drawDamageBar(float x, float y, float w) {
    float k = clampf(g_pc.hp / 100, 0, 1); U.rect(x, y, w, 5.0f * S1, C(0, 0, 0, 0.6f)); Col c = k > 0.55f ? C(0.4f, 0.85f, 0.3f) : k > 0.2f ? GOLD : RED;
    U.rect(x + S1, y + S1, (w - 2 * S1) * k, 3.0f * S1, c); U.textf(x - 4.0f * S1, y - 2.0f * S1, k > 0.2f ? GREY : RED, S1, 2, "CAR");
}
