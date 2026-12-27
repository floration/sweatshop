// foerig.h - what shape the new ones are, as far as a bullet is concerned, and how their bodies move. models_foe.h draws them round
// the same points. Only the ones with a body of their own: the people on skis are in anim.h with everybody else. Included by rare.h.
#pragma once

// the four-legged ones, in units of k metres: how high the back is, how long, how thick, where the head is
struct Quad { float k, h, L, w, hy, hz, hr; };
static const Quad& quadOf(int t) { static const Quad Q[4] = { { 1.25f, 0.86f, 1.00f, 0.17f, 1.34f, 0.80f, 0.15f }, { 1.15f, 0.62f, 0.86f, 0.18f, 0.93f, 0.64f, 0.14f }, { 1.60f, 0.62f, 1.18f, 0.29f, 0.76f, 0.90f, 0.21f }, { 1.75f, 1.26f, 1.22f, 0.25f, 1.50f, 1.02f, 0.19f } }; return Q[t == F_DEER ? 0 : t == F_GOAT ? 1 : t == F_BEAR ? 2 : 3]; }
static inline bool isQuad(int t) { return t == F_DEER || t == F_GOAT || t == F_BEAR || t == F_MOOSE; }

// the worm, out of the snow: a hoop from v2 to spot, every ring of it a moment behind the one in front
static const int WORMN = 13; static const float WORMT = 2.3f, WORMLAG = 0.085f;
static bool wormAt(const Enemy& e, int i, vec3& p) {
    const float u = (e.ta - i * WORMLAG) / WORMT; p = e.v2; if (e.st != 2 || u < -0.02f || u > 1.02f) return false;
    p = mix(e.v2, e.spot, u); p.y = lerpf(groundH(e.v2.x, e.v2.z), groundH(e.spot.x, e.spot.z), u) + 4 * u * (1 - u) * 9.0f - 0.8f; return true;
}
// the snake: straight as a rail while it sleeps, weaving along behind its head once it's up. i 0 is the head, SNAKEN - 1 the tail
static const int SNAKEN = 15; static const float SNAKEL = 15;
static Rail snakeRail(const Enemy& e) { Rail r = {}; r.x = e.spot.x; r.z = e.spot.z; r.dx = e.v2.x; r.dz = e.v2.z; r.len = SNAKEL; r.id = e.id | 0x40000000u; return r; }
static vec3 snakeAt(const Enemy& e, int i) {
    if (e.st == 0) { const Rail r = snakeRail(e); const float u = SNAKEL * (1 - i / (SNAKEN - 1.0f)); return V(r.x + r.dx * u, railY(r, u) - 0.28f, r.z + r.dz * u); }
    const vec3 F = V(sinf(e.heading), 0, cosf(e.heading)), R = V(F.z, 0, -F.x); const float w = 0.75f * tmin(1.0f, i * 0.22f); vec3 p = e.pos - F * (i * 0.92f) + R * (sinf(e.wob * 6.5f - i * 0.62f) * w); p.y = groundH(p.x, p.z) + 0.32f + (i < 3 ? (0.75f - 0.25f * i) * (e.mode ? 1.3f : 1.0f) : 0.0f); return p;
}
// the lift operator's legs: where each foot is standing (or swinging to), and the knee above it
static float liftopH(const Enemy& e) { return e.st == 2 ? lerpf(11.0f, 1.15f, smooth(0, 0.8f, e.ta)) : 11.0f + 0.35f * sinf(e.wob * 3); }
static void liftopLeg(const Enemy& e, const FootRig& g, int i, vec3& hip, vec3& knee, vec3& foot) {
    const float sx = i & 1 ? 1.0f : -1.0f, sz = i & 2 ? -1.0f : 1.0f, ph = e.an.gait * 0.5f + (((i & 1) ^ (i >> 1)) ? PI : 0.0f), st = tmin(1.0f, len(flatv(e.vel)) / 9), h = liftopH(e), lift = e.st == 2 ? 0.0f : tmax(0.0f, cosf(ph)) * 1.8f * st;
    hip = g.o + V(0, h, 0) + g.R * (1.1f * sx) + g.F * (0.9f * sz); foot = g.o + g.R * ((e.st == 2 ? 6.5f : 5.4f) * sx) + g.F * (3.4f * sz + (e.st == 2 ? 0.0f : 2.2f * sinf(ph) * st)); foot.y = groundH(foot.x, foot.z) + lift; knee = mix(hip, foot, 0.48f) + g.R * (1.5f * sx) + V(0, e.st == 2 ? 2.2f : 1.4f, 0);
}
static float faceIn(const Enemy& e) { return smooth(0, 1.6f, e.ta); }   // how far it has come up out of the slope
static const float FACEL = 66;                                          // how deep the throat is
static vec3 faceEye(const Enemy& e, int i, bool inside) { const float s = i ? 1.0f : -1.0f, z = e.pos.z + (inside ? FACEL - 3 : -0.5f), x = pathX(z) + s * (inside ? 3.4f : 5.0f); return V(x, groundH(x, z) + (inside ? 5.6f : 11.5f) - (1 - faceIn(e)) * 16, z); }
struct Tooth { vec3 p; float r, h; }; static const int FACETEETH = 9;
static Tooth faceTooth(const Enemy& e, int i) { Tooth t; const float z = e.pos.z + 8 + i * 5.8f, u = (h01((int)e.id, i, 1201) - 0.5f) * 3 + (i % 3 - 1) * 4.6f; t.p = V(pathX(z) + u, 0, z); t.p.y = groundH(t.p.x, z); t.r = 0.75f; t.h = 3.6f; return t; }

static float foeReach(int t) { switch (t) { case F_GLIDER: return 9; case F_LIFTOP: return 18; case F_DRAGON: return 9; case F_PLOW: return 8; case F_SANTA: return 7; case F_FACE: return 90; case F_WORM: return 40; case F_SNAKE: return 18; case F_GONDOLA: return 5; case F_CATAPULT: return 4.5f; case F_MOOSE: return 4.5f; default: return 3.6f; } }

static int foeShapes(const Enemy& e, const FootRig& g, Sph* s) {
    int n = 0; auto add = [&](float x, float y, float z, float r, bool head = false, int part = 0) { if (n < 20) s[n++] = { rigAt(g, x, y, z), r, head, part }; }; auto at = [&](vec3 p, float r, bool head = false, int part = 0) { if (n < 20) s[n++] = { p, r, head, part }; };
    if (isQuad(e.type)) { const Quad& q = quadOf(e.type); const float k = q.k, w = q.w * 1.25f; const float lie = e.type == F_BEAR && e.st == 0 ? -0.36f : 0.0f; add(0, (q.h + lie) * k, 0.26f * q.L * k, (w + 0.03f) * k); add(0, (q.h + lie) * k, -0.02f, w * k); add(0, (q.h + lie) * k, -0.30f * q.L * k, w * k); add(0, (mix(V(0, q.h, 0), V(0, q.hy, 0), 0.6f).y + lie) * k, (0.4f * q.L + q.hz) * 0.5f * k, 0.15f * k); add(0, (q.hy + lie * 1.2f) * k, q.hz * k, (q.hr + 0.03f) * k, true); return n; }
    switch (e.type) {
    case F_GUNSLED: add(0, 0.35f, 0.45f, 0.60f); add(0, 0.35f, -0.50f, 0.60f); add(0, 1.15f, 0.35f, 0.35f); add(0, 1.45f, -0.55f, 0.36f); add(0, 1.95f, -0.50f, 0.26f, true); break;
    case F_GLIDER: add(0, 0.30f, 0, 0.42f); add(0, -0.35f, 0.18f, 0.40f); add(0, 0.86f, 0.05f, 0.27f, true); if (e.st == 0) for (int i = -2; i <= 2; i++) add(i * 1.35f, 5.7f - 0.30f * i * i * 0.6f, 0, 0.95f, false, 1); break;
    case F_LIFTER: for (int i = 0; i < 3; i++) if (!(e.st >> i & 1)) { const float x = (i - 1) * 0.62f; add(x, 0.55f, 0, 0.33f, false, i); add(x, 1.08f, 0.04f, 0.25f, true, i); } add(0, 3.05f, 0, 0.42f, false, 5); add(0, 2.35f, -0.1f, 0.28f, false, 5); break;
    case F_EAGLE: add(0, 0, 0, 0.45f); add(0, 0.12f, 0.60f, 0.22f, true); add(0.9f, 0.1f, 0, 0.36f); add(-0.9f, 0.1f, 0, 0.36f); break;
    case F_MOLE: if (e.st != 2) add(0, 0.05f, 0, 0.85f, false, 9); else { add(0, 0.55f, 0, 0.55f); add(0, 1.10f, 0.22f, 0.34f, true); } break;
    case F_SNOWMAN: add(0, 0.45f, 0, 0.56f); add(0, 1.15f, 0, 0.42f); if (e.st < 2) add(0, 1.68f, 0, 0.31f, true); break;
    case F_GOLEM: { const float f = e.hp / tmax(1.0f, e.maxHp); add(0, 1.85f, 0, 0.78f); add(0, 2.80f, 0.12f, 0.42f, true); if (f > 0.75f) add(-1.05f, 1.55f, 0.2f, 0.42f); if (f > 0.5f) add(1.05f, 1.55f, 0.2f, 0.42f); add(-0.42f, 0.6f, 0, 0.42f); add(0.42f, 0.6f, 0, 0.42f); break; }
    case F_CANNON: add(0, 1.30f, -0.1f, 0.85f); add(0, 1.38f, 0.85f, 0.62f, true); add(0, 0.50f, -0.6f, 0.70f); break;
    case F_WORM: for (int i = 0; i < WORMN; i++) { vec3 p; if (wormAt(e, i, p)) at(p, i ? 1.15f - 0.055f * i : 1.15f, i == 0); } break;
    case F_LIFTOP: { const float h = liftopH(e); add(0, h, 0, 1.7f); add(0, h + 0.3f, 1.35f, 0.75f, true); for (int i = 0; i < 4; i++) if (e.lg[i] > 0) { vec3 a, b, c; liftopLeg(e, g, i, a, b, c); at(b, 0.75f, false, i + 1); at(mix(b, c, 0.4f), 0.62f, false, i + 1); at(mix(b, c, 0.75f), 0.62f, false, i + 1); } break; }
    case F_BOB: add(0, 0.42f, 1.15f, 0.50f); add(0, 0.42f, 0.2f, 0.55f); add(0, 0.42f, -0.9f, 0.55f); for (int i = 0; i < (int)ceilf(e.hp); i++) add(0, 1.02f, 0.78f - 0.62f * i, 0.29f, true, i); break;
    case F_CATAPULT: add(0, 0.55f, -0.3f, 0.95f); add(0, 0.70f, 0.95f, 0.85f); for (int i = -1; i <= 1; i += 2) { add(1.45f * i, 1.15f, -0.75f, 0.42f); add(1.45f * i, 1.72f, -0.72f, 0.27f, true); } break;
    case F_BAT: add(0, 0, 0, 0.38f); break;
    case F_OWL: add(0, 0, 0, 0.42f); add(0, 0.24f, 0.22f, 0.28f, true); break;
    case F_WISP: add(0, 0, 0, 0.55f); break;
    case F_DRONE: add(0, 0, 0, 0.45f); break;
    case F_SNAKE: for (int i = 0; i < SNAKEN; i++) at(snakeAt(e, i), i ? 0.46f - 0.012f * i : 0.50f, i == 0); break;
    case F_GONDOLA: add(0, 1.35f, 0, 1.15f); add(0, 1.35f, 0.85f, 1.0f); add(0, 1.35f, -0.85f, 1.0f); add(-1.30f, 1.95f, 0.40f, 0.28f, true); add(1.30f, 1.95f, -0.30f, 0.28f, true); add(0, 3.15f, 0, 0.30f, true); break;
    case F_DRAGON: add(0, 0, 0.2f, 0.95f); add(0, 0, -1.5f, 0.80f); add(0, 0.45f, 1.7f, 0.55f); add(0, 0.95f, 3.05f, 0.62f, true); add(0, -0.1f, -3.4f, 0.50f); for (int i = 0; i < 2; i++) if (e.lg[i] > 0) { const float q = i ? 1.0f : -1.0f, f = 0.9f * sinf(e.spin); add(2.2f * q, 0.5f + f * 0.6f, 0, 1.0f, false, i + 1); add(4.2f * q, 0.6f + f * 1.6f, -0.3f, 1.05f, false, i + 1); } break;
    case F_PLOW: add(0, 2.1f, 0.3f, 1.6f); add(0, 2.0f, -1.7f, 1.4f); add(-1.7f, 1.2f, 3.3f, 1.2f, false, 1); add(0, 1.2f, 3.3f, 1.2f, false, 1); add(1.7f, 1.2f, 3.3f, 1.2f, false, 1); add(0, 3.95f, 0.5f, 0.62f, true, 3); add(0, 3.0f, -2.1f, 0.85f, e.tb > 0, 2); break;
    case F_SANTA: add(0, 1.0f, 0.2f, 0.95f); add(0, 1.0f, -1.0f, 0.95f); add(0, 2.05f, 0.05f, 0.62f); add(0, 2.86f, 0.12f, 0.40f, true); add(0, 2.05f, -1.35f, 0.80f, false, 3); add(-0.62f, 1.15f, 3.4f, 0.55f, false, 4); add(0.62f, 1.15f, 3.4f, 0.55f, false, 4); break;
    case F_FACE: for (int i = 0; i < 2; i++) if (e.lg[i] > 0) { at(faceEye(e, i, false), 1.5f, true, i + 1); at(faceEye(e, i, true), 1.3f, true, i + 1); } break;
    default: add(0, 0.6f, 0, 0.6f); }
    if (!n) add(0, -30, 0, 0.01f, false, 9);   // (nothing of it showing)
    return n;
}
static void animFoe(Enemy& e, float dt) {
    EAnim& A = e.an; const float sp = len(flatv(e.vel)); A.fol = tmax(0.0f, A.fol - dt); A.slam = tmax(0.0f, A.slam - dt); const bool fly = offGround(e.type) && e.type != F_LIFTOP && e.type != F_FACE;
    const vec3 n = fly || e.air || e.type == F_LIFTOP || e.type == F_FACE ? V(0, 1, 0) : groundN(e.pos.x, e.pos.z); if (dot(e.up, e.up) < 0.25f) e.up = n; e.up = norm(mix(e.up, n, tmin(1.0f, dt * (e.air ? 3.0f : 10.0f))));
    A.gait += dt * tmin(17.0f, (isQuad(e.type) && e.type != F_DEER ? 2.0f : 3.0f) + sp * 0.40f); if (A.gait > 200 * PI) A.gait -= 200 * PI;
    A.cr.to(e.mode == 1 ? 1.0f : 0.0f, 13, 0.7f, dt); A.air.to(e.air ? 1.0f : 0.0f, 16, 0.75f, dt); A.hd.to(clampf(wrapAngle(atan2f(P.pos.x - e.pos.x, P.pos.z - e.pos.z) - e.heading), -1.0f, 1.0f) * (len(P.pos - e.pos) < 70 ? 1.0f : 0.0f), 8, 0.8f, dt);
    if (isQuad(e.type)) { const float run = tmin(1.0f, sp / 10); e.pit += ((e.air ? clampf(e.vy * 0.07f, -0.5f, 0.45f) : e.mode == 1 ? -0.10f : 0.06f * run * sinf(A.gait + 0.6f)) - e.pit) * tmin(1.0f, dt * 14); e.rol += (e.lean * 0.7f + 0.3f * e.flinch * sinf(e.anim * 30) - e.rol) * tmin(1.0f, dt * 9); return; }
    switch (e.type) {
    case F_EAGLE: case F_OWL: case F_BAT: e.spin += dt * (e.type == F_BAT ? 24.0f : e.st == 1 ? 4.0f : 9.0f); break;
    case F_DRAGON: e.spin += dt * (e.st == 2 ? 3.0f : 5.2f); break;
    case F_DRONE: e.spin += dt * 40; break;
    case F_GLIDER: case F_LIFTER: case F_WISP: case F_WORM: case F_SNAKE: case F_FACE: case F_LIFTOP: break;
    case F_CANNON: e.spin += dt * sp; e.pit += (0.10f * sinf(e.anim * 9) - e.pit) * tmin(1.0f, dt * 8); e.rol += (0.14f * sinf(e.anim * 6.3f) - e.rol) * tmin(1.0f, dt * 8); return;
    case F_GONDOLA: e.pit += (0.06f * sinf(e.anim * 5) - e.pit) * tmin(1.0f, dt * 6); e.rol += (0.10f * sinf(e.anim * 3.7f) + e.lean * 0.4f - e.rol) * tmin(1.0f, dt * 6); return;
    default: e.spin += dt * sp; e.pit += ((e.air ? clampf(e.vy * 0.03f, -0.3f, 0.3f) : e.mode == 2 ? 0.03f : 0.0f) - e.pit) * tmin(1.0f, dt * 7); e.rol += (e.lean * 0.5f + 0.012f * sinf(e.anim * 23) - e.rol) * tmin(1.0f, dt * 7); }
    if (e.spin > 400 * PI) e.spin -= 400 * PI;
}
