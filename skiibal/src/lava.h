// lava.h - molten rock: pits that the volcano's bombs burn into the snow, streams that come down the side of the valley and across the
// run, and the ones that are always there in a lava cave. All of it burns whoever touches it and can be jumped.
// Included by game.h after cave.h; events.h sets the volcano off, drawlava.h draws it.
#pragma once

struct LavaRun { int n; float x[64], z[64], w, z0, z1, len; };                   // a stream: its middle, half its width, how far it reaches up and down the hill
struct LavaPool { float x, z, r, t, life; u32 id; };                             // a pit melted into the snow
struct LavaFlow { LavaRun r; float front, speed, t, life; u32 id; };             // a stream on its way down: front is how much of it there is so far
struct Bomb { vec3 from, to; float t, T, r; };                                   // a lump of it in the air
static std::vector<LavaPool> POOLS; static std::vector<LavaFlow> FLOWS; static std::vector<Bomb> BOMBS;
static float g_volcK = 0, g_volcFlow = 0, g_volcAsh = 0;                         // the volcano on the horizon, 0..1 each: how hard it's going, how far down it the lava has got, how big its cloud is
static float g_lavaCd = 0, g_lavaSnd = 0; static bool g_lavaOver = false; static int g_lavaHits = 0, g_lavaJumps = 0;
static void resetLava() { POOLS.clear(); FLOWS.clear(); BOMBS.clear(); g_volcK = g_volcFlow = g_volcAsh = g_lavaCd = g_lavaSnd = 0; g_lavaOver = false; g_lavaHits = g_lavaJumps = 0; }
static void ignite(Enemy& e);

static float poolR(const LavaPool& p) { return p.r * smooth(-0.35f, 0.9f, p.t); }
static float cooling(float t, float life) { return 1 - smooth(life * 0.55f, life, t); }   // 1 molten .. 0 a black crust you can ski over
static void finishRun(LavaRun& r) { r.z0 = 1e9f; r.z1 = -1e9f; r.len = 0; for (int i = 0; i < r.n; i++) { r.z0 = tmin(r.z0, r.z[i]); r.z1 = tmax(r.z1, r.z[i]); if (i) r.len += hypotf(r.x[i] - r.x[i - 1], r.z[i] - r.z[i - 1]); } }
// how far x,z is from the middle of a stream, counting only its first `front` metres
static float runDist(const LavaRun& r, float x, float z, float front) {
    float best = 1e9f, at = 0; for (int i = 0; i + 1 < r.n && at < front; i++) {
        const float ax = r.x[i], az = r.z[i], dx = r.x[i + 1] - ax, dz = r.z[i + 1] - az, l = sqrtf(dx * dx + dz * dz) + 1e-4f, t = clampf(((x - ax) * dx + (z - az) * dz) / (l * l), 0, tmin(1.0f, (front - at) / l)), ex = ax + dx * t - x, ez = az + dz * t - z; best = tmin(best, ex * ex + ez * ez); at += l; }
    return sqrtf(best);
}
static float runW(const LavaRun& r, float x, float z) { return r.w * (0.80f + 0.45f * vn2(x * 0.30f, z * 0.30f, 981)); }   // its edges wander

// ---- the streams in a lava cave: one along the foot of a wall, and others that break out of it and run nearly all the way over
struct CaveLava { bool valid; int k, mtn, n; u32 seed; float sg; LavaRun r[7]; float fall[3]; };   // fall: where more of it pours in through the roof
static const CaveLava& caveLava(const Site& s) {
    static CaveLava C[4]; CaveLava& c = C[s.k & 3]; if (c.valid && c.k == s.k && c.seed == g_seed && c.mtn == g_mtn) return c;
    c.valid = true; c.k = s.k; c.seed = g_seed; c.mtn = g_mtn; c.n = 0; c.sg = h01(s.k, 1, 982) < 0.5f ? -1.0f : 1.0f; const float half = HOLLOW ? 116.0f : 74.0f, z0 = s.z - half, z1 = s.z + half;
    auto foot = [&](float z) { return c.sg * (caveW(s, z) - 6.2f + 1.0f * vn1(z / 9.0f, 983)); };
    { LavaRun& r = c.r[c.n++]; r.n = 64; r.w = 1.35f; for (int i = 0; i < r.n; i++) { const float z = lerpf(z0, z1, i / (float)(r.n - 1)); r.z[i] = z; r.x[i] = pathX(z) + foot(z); } finishRun(r); }
    const int m = HOLLOW ? 5 : 3; for (int q = 0; q < m; q++) {
        const float za = s.z + (q - (m - 1) * 0.5f) * 46 - 9 + 8 * (h01(s.k, q, 984) - 0.5f), zb = za + 17; bool ok = true; for (float z = za - 4; z < zb + 6; z += 5) for (int u = -1; u <= 1; u++) if (HOLLOW && !pillarRoom(pathX(z) + u * 5.0f, z)) ok = false; if (!ok) continue;
        LavaRun& r = c.r[c.n++]; r.n = 20; r.w = 0.85f + 0.35f * h01(s.k, q, 985); const float W = caveW(s, zb), a = foot(za), b = -c.sg * tmax(0.5f, W - 13.5f);   // (there's always a way round on the far side)
        for (int i = 0; i < r.n; i++) { const float t = i / (float)(r.n - 1), z = lerpf(za, zb, t) + 2.4f * (vn1(t * 5 + q * 9, 986) - 0.5f) * sinf(t * PI); r.z[i] = z; r.x[i] = pathX(z) + lerpf(a, b, t); } finishRun(r); }
    for (int i = 0; i < 3; i++) c.fall[i] = s.z + (i - 1) * half * 0.62f + 10 * (h01(s.k, i, 987) - 0.5f);
    return c;
}
// everything molten near a stretch of the run. f(run, how much of it there is, heat, its number)
template<class F> static void forRuns(float z0, float z1, F f) {
    for (auto& q : FLOWS) if (q.r.z1 > z0 && q.r.z0 < z1) f(q.r, q.front, cooling(q.t, q.life), q.id);
    const int k0 = (int)floorf(z0 / SSEG), k1 = (int)floorf(z1 / SSEG); for (int k = k0; k <= k1; k++) { const Site& s = siteOf(k); if (s.kind != H_CAVE || !s.lava) continue; const CaveLava& c = caveLava(s); for (int i = 0; i < c.n; i++) if (c.r[i].z1 > z0 && c.r[i].z0 < z1) f(c.r[i], 1e9f, 1.0f, (u32)(k * 8 + i)); }
}
static bool lavaAt(float x, float z) {   // would it burn you, standing here?
    for (auto& p : POOLS) { const float dx = x - p.x, dz = z - p.z, R = poolR(p) * 0.92f; if (dx * dx + dz * dz < R * R && cooling(p.t, p.life) > 0.3f) return true; }
    bool hit = false; forRuns(z - 0.1f, z + 0.1f, [&](const LavaRun& r, float front, float heat, u32) { if (!hit && heat > 0.3f && runDist(r, x, z, front) < runW(r, x, z) * 0.95f) hit = true; }); return hit;
}
static bool lavaNear(float z0, float z1) { if (!POOLS.empty() || !FLOWS.empty()) return true; for (int k = (int)floorf(z0 / SSEG); k <= (int)floorf(z1 / SSEG); k++) if (siteOf(k).lava) return true; return false; }

static void addPool(vec3 at, float r) { LavaPool p = { at.x, at.z, r, 0, rnd(19, 26), (u32)rand() | 1u }; POOLS.push_back(p); if (POOLS.size() > 26) POOLS.erase(POOLS.begin()); }
// a stream from up the side of the valley, down and slantwise over the run, and stopping short of the other side
static bool addFlow(float z, float side) {
    LavaFlow f = {}; LavaRun& r = f.r; r.n = 34; r.w = 1.35f; const float ph = rnd(0, 50), stop = -side * rnd(2.0f, 6.0f), dz = rnd(24, 36); if (siteBusy(z + dz * 0.5f, dz * 0.5f + 8)) return false;
    for (int i = 0; i < r.n; i++) { const float t = i / (float)(r.n - 1), zz = z + dz * t + 5 * (vn1(t * 6 + ph, 988) - 0.5f); r.z[i] = zz; r.x[i] = pathX(zz) + lerpf(side * 46, stop, t); Cabin c; if (cabinNear(r.x[i], zz, c, 2.5f)) return false; }
    finishRun(r); f.speed = r.len / 2.8f; f.life = 30; f.id = (u32)rand() | 1u; FLOWS.push_back(f); if (FLOWS.size() > 5) FLOWS.erase(FLOWS.begin()); return true;
}
static void lavaSpit(vec3 at, int n, float up) { for (int i = 0; i < n; i++) part(at + rndSphere() * 0.3f, rndSphere() * 2.5f + V(0, rnd(0.5f, 1) * up, 0), rnd(0.4f, 1.0f), rnd(0.05f, 0.12f), V(1.9f, rnd(0.5f, 0.9f), 0.12f), 3); }

static void lavaStep(float dt) {
    g_lavaCd -= dt; g_lavaSnd -= dt; const bool live = !P.dead && g_state == ST_PLAY;
    for (size_t i = 0; i < POOLS.size();) { POOLS[i].t += dt; if (POOLS[i].z < P.pos.z - 190) POOLS.erase(POOLS.begin() + i); else i++; }
    for (size_t i = 0; i < FLOWS.size();) {
        LavaFlow& f = FLOWS[i]; f.t += dt; if (f.r.z1 < P.pos.z - 190) { FLOWS.erase(FLOWS.begin() + i); continue; }
        if (f.front < f.r.len) {   // on its way: whatever stands in front of it goes over, and the snow boils off
            const int a = (int)(f.front / 2); f.front = tmin(f.r.len, f.front + f.speed * dt); float at = 0; vec3 tip = V(f.r.x[0], 0, f.r.z[0]), d = V(0, 0, 1); for (int q = 0; q + 1 < f.r.n; q++) { d = V(f.r.x[q + 1] - f.r.x[q], 0, f.r.z[q + 1] - f.r.z[q]); const float l = len(d); if (at + l >= f.front || q + 2 == f.r.n) { tip = V(f.r.x[q], 0, f.r.z[q]) + d * clampf((f.front - at) / l, 0, 1); break; } at += l; }
            tip.y = groundH(tip.x, tip.z); if (rnd() < 0.7f) part(tip + rndSphere() * 0.8f, V(rnd(-1, 1), rnd(2, 5), rnd(-1, 1)), rnd(0.8f, 1.7f), rnd(0.35f, 0.8f), V(0.80f, 0.82f, 0.86f), 6);
            if ((int)(f.front / 2) != a) { std::vector<Tree> down; forTrees(tip.x, tip.z, 2.6f, [&](const Tree& t) { if (hypotf(t.x - tip.x, t.z - tip.z) < 2.6f) down.push_back(t); }); for (auto& t : down) fellTree(t, d, false); lavaSpit(tip + V(0, 0.2f, 0), 2, 4); if (a % 4 == 0) sfxAt(S_BLAZE, tip, 0.8f, 22, rnd(0.55f, 0.7f)); } }
        i++; }
    if (!lavaNear(P.pos.z - 30, P.pos.z + 90)) { g_lavaOver = false; return; }
    // what's close: bubbles, smoke where it eats the snow, and the noise of it
    if (rnd() < 0.5f * tmin(2.0f, T_FIREFX)) { const float z = P.pos.z + rnd(4, 55); forRuns(z, z + 1, [&](const LavaRun& r, float front, float heat, u32) { if (heat < 0.3f || rnd() < 0.4f) return; const float f = rnd(); const int q = (int)(f * (r.n - 1)); if (q * r.len / r.n > front || r.z[q] < P.pos.z) return; const vec3 at = V(r.x[q] + rnd(-1, 1) * r.w, groundH(r.x[q], r.z[q]), r.z[q]); if (rnd() < 0.65f) lavaSpit(at, 2, 4.5f); else part(at, V(0, 1.6f, 0), rnd(1.2f, 2.2f), rnd(0.3f, 0.6f), V(0.20f, 0.17f, 0.16f), 6); }); }
    for (auto& p : POOLS) { const float h = cooling(p.t, p.life); if (h < 0.2f || p.z < P.pos.z - 10 || p.z > P.pos.z + 90 || rnd() > 0.08f * h) continue; const vec3 at = V(p.x + rnd(-1, 1) * p.r * 0.7f, 0, p.z + rnd(-1, 1) * p.r * 0.7f); const vec3 g = V(at.x, groundH(at.x, at.z), at.z); if (rnd() < 0.5f) lavaSpit(g, 2, 4); else part(g, V(0, 2, 0), rnd(1.2f, 2.2f), rnd(0.3f, 0.7f), V(0.62f, 0.62f, 0.65f), 6); }
    // everybody else. The quick ones hop it, some of them don't look where they're going
    for (auto& e : EN) { if (!e.alive || e.air || offGround(e.type) || e.burnT > 0 || tough(e.type) || e.fallT > 0) continue; const vec3 v = flatv(e.vel);
        if (len(v) > 6 && (e.type == E_RIVAL || (hash2((int)e.id, (int)floorf(e.pos.z / 30), 989) & 7) > 1) && (lavaAt(e.pos.x + v.x * 0.12f, e.pos.z + v.z * 0.12f) || lavaAt(e.pos.x + v.x * 0.20f, e.pos.z + v.z * 0.20f))) { e.air = true; e.vy = e.dhdt + 5.5f; e.pos.y += 0.05f; continue; }
        if (e.type != E_RIVAL && lavaAt(e.pos.x, e.pos.z)) { ignite(e); e.wild = true; lavaSpit(e.pos, 14, 6); if (!g_attract && len(e.pos - P.pos) < 110) event("INTO THE LAVA", 160, V(1.0f, 0.5f, 0.12f)); } }
    if (!live) return; const bool in = lavaAt(P.pos.x, P.pos.z); const float up = P.pos.y - groundH(P.pos.x, P.pos.z);
    if (g_lavaSnd <= 0) { g_lavaSnd = 0.5f; sfxAt(S_BLAZE, P.pos + V(rnd(-8, 8), 0, rnd(4, 16)), 0.30f, 14, rnd(0.45f, 0.6f)); }
    if (in && up < 0.35f && !P.grind && P.crashT <= 0) {
        g_lavaOver = false; if (g_lavaCd > 0) return; g_lavaCd = 0.9f; g_lavaHits++; if (HV.kind == EV_VOLC) HV.burned = true; popup("LAVA!", V(1.0f, 0.45f, 0.10f), 2); lavaSpit(P.pos, 26, 7); g_au.ui(S_IGNITE, 0.9f); hurtPlayer(T_LAVADMG, "COMBO MELTED"); if (P.dead) return;
        P.vel.y = tmax(P.vel.y, 0.0f) + 5.5f; P.pos.y += 0.1f; P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; }   // you don't stay on it
    else if (in) { if (g_lavaCd <= 0) g_lavaOver = true; }
    else if (g_lavaOver) { g_lavaOver = false; g_lavaJumps++; event("LAVA JUMP", 150, V(1.0f, 0.6f, 0.15f)); }
}

// ---- the ground sags into a pit under all of it, so that the lava lies in a hole and not on top of the snow (only drawn: drawTerrain asks)
struct Melt { const LavaRun* r; float front; const LavaPool* p; float z0, z1; };
static std::vector<Melt> g_melts;
static void gatherMelts(float z0, float z1) {
    g_melts.clear(); for (auto& p : POOLS) if (p.z > z0 && p.z < z1) { Melt m = { 0, 0, &p, p.z - p.r - 3, p.z + p.r + 3 }; g_melts.push_back(m); }
    forRuns(z0, z1, [&](const LavaRun& r, float front, float, u32) { Melt m = { &r, front, 0, r.z0 - 4, r.z1 + 4 }; g_melts.push_back(m); });
}
static float meltAt(const Melt& m, float x, float z) {
    if (z < m.z0 || z > m.z1) return 0; const float d = m.p ? hypotf(x - m.p->x, z - m.p->z) - poolR(*m.p) : runDist(*m.r, x, z, m.front) - m.r->w; return d > 1.9f ? 0 : 0.75f * (1 - smooth(0.7f, 1.9f, d)) * (m.p ? smooth(0, 0.6f, m.p->t) : 1);
}
