// world.h - the land, the villages on it, the flesh that spreads over it, and the mess left behind.
#pragma once
#include "game.h"
void updateCorruption(float dt);
static std::vector<vec3> g_base, g_flesh;

static float rawHeight(float x, float z) {
    float hh = fbm(x / 95.0f + 3.1f, z / 95.0f - 7.2f, 1234, 4) * 26 - 11 + fbm(x / 23.0f, z / 23.0f, 777, 3) * 3.5f;
    float e = tmax(fabsf(x), fabsf(z)); hh += smooth(HALF - 40, HALF - 2, e) * 38;   // mountains wall the land in
    return hh;
}
static float groundY(float x, float z) {
    float fx = clampf((x + HALF) / TS, 0, TN - 1.001f), fz = clampf((z + HALF) / TS, 0, TN - 1.001f); int ix = (int)fx, iz = (int)fz; fx -= ix; fz -= iz;
    const float* h = G.h; float a = h[iz * TN + ix], b = h[iz * TN + ix + 1], c = h[(iz + 1) * TN + ix], d = h[(iz + 1) * TN + ix + 1];
    return fx + fz < 1 ? a + (b - a) * fx + (c - a) * fz : d + (c - d) * (1 - fx) + (b - d) * (1 - fz);   // matches the triangles drawn
}
static vec3 groundN(float x, float z) { float e = 1.0f; return norm(V(groundY(x - e, z) - groundY(x + e, z), 2 * e, groundY(x, z - e) - groundY(x, z + e))); }
static float corrAt(float x, float z) {
    float fx = clampf((x + HALF) / CS - .5f, 0, CN - 1.001f), fz = clampf((z + HALF) / CS - .5f, 0, CN - 1.001f); int ix = (int)fx, iz = (int)fz; fx -= ix; fz -= iz;
    const float* c = G.corr; return lerpf(lerpf(c[iz * CN + ix], c[iz * CN + ix + 1], fx), lerpf(c[(iz + 1) * CN + ix], c[(iz + 1) * CN + ix + 1], fx), fz);
}
static vec3 onGround(vec3 p) { p.y = groundY(p.x, p.z); return p; }

// ---------------------------------------------------------------- effects
static void blood(vec3 p, vec3 dir, int n, float spd = 4, float size = .12f) {
    for (int i = 0; i < n && G.parts.size() < 3000; i++) { Particle q; q.p = p; q.v = (dir * spd + rndDir() * spd * .6f + V(0, spd * .5f, 0)) * rnd(.4f, 1.1f); float k = rnd(.55f, .95f); q.col = V(k * .55f, k * .02f, k * .04f);
        q.life = q.maxLife = rnd(.6f, 1.4f); q.size = size * rnd(.6f, 1.5f); q.kind = 0; G.parts.push_back(q); }
}
static void dust(vec3 p, int n, float spread = 1, vec3 col = V(.5f, .45f, .38f)) {
    for (int i = 0; i < n && G.parts.size() < 3000; i++) { Particle q; q.p = p + V(rnd(-spread, spread), rnd(0, .3f), rnd(-spread, spread)); q.v = V(rnd(-1, 1), rnd(.5f, 2), rnd(-1, 1)); q.col = col * rnd(.8f, 1.1f);
        q.life = q.maxLife = rnd(.8f, 1.6f); q.size = rnd(.4f, .9f) * spread; q.kind = 1; G.parts.push_back(q); }
}
static void sparks(vec3 p, int n, vec3 col = V(1, .8f, .4f)) {
    for (int i = 0; i < n && G.parts.size() < 3000; i++) { Particle q; q.p = p; q.v = rndDir() * rnd(2, 7) + V(0, 2, 0); q.col = col; q.life = q.maxLife = rnd(.2f, .5f); q.size = .07f; q.kind = 2; G.parts.push_back(q); }
}
static void glowPuff(vec3 p, int n, vec3 col) {
    for (int i = 0; i < n && G.parts.size() < 3000; i++) { Particle q; q.p = p + rndDir() * .4f; q.v = rndDir() * rnd(.3f, 1.5f) + V(0, 1.2f, 0); q.col = col; q.life = q.maxLife = rnd(.5f, 1.1f); q.size = rnd(.15f, .35f); q.kind = 4; G.parts.push_back(q); }
}
static void splat(vec3 p, float r, vec3 col = V(.35f, .01f, .02f)) {
    if (G.splats.size() > 500) G.splats.erase(G.splats.begin()); Splat s; s.p = onGround(p); s.r = r; s.col = col * rnd(.8f, 1.1f); s.life = 60; G.splats.push_back(s);
}
static void chunk(int mesh, vec3 p, vec3 v, vec3 scale, vec3 col, float wet = 0) {
    if (G.chunks.size() > 400) G.chunks.erase(G.chunks.begin());
    Chunk c; c.mesh = mesh; c.p = p; c.v = v; c.axis = rndDir(); c.ang = rnd(0, 6.28f); c.angv = rnd(-9, 9); c.scale = scale; c.col = col; c.life = 25; c.wet = wet; c.rest = false; G.chunks.push_back(c);
}
static void dropSkull(vec3 p, vec3 v) { Pickup k; k.p = p; k.v = v; k.t = 0; k.alive = true; G.skullsOnGround.push_back(k); }

static void updateEffects(float dt) {
    for (size_t i = 0; i < G.parts.size();) { Particle& q = G.parts[i]; q.life -= dt; bool kill = q.life <= 0;
        if (q.kind == 0 || q.kind == 2) { q.v.y -= 14 * dt; q.p += q.v * dt; float gy = groundY(q.p.x, q.p.z); if (q.p.y < gy) { if (q.kind == 0 && rnd() < .12f) splat(q.p, q.size * rnd(1.5f, 3)); kill = true; } }
        else if (q.kind == 1 || q.kind == 3) { q.v = q.v * (1 - 1.5f * dt); q.p += q.v * dt; q.size += dt * .6f; }
        else { q.v = q.v * (1 - 2 * dt); q.p += q.v * dt; }
        if (kill) { G.parts[i] = G.parts.back(); G.parts.pop_back(); } else i++; }
    for (size_t i = 0; i < G.splats.size();) { G.splats[i].life -= dt; if (G.splats[i].life <= 0) G.splats.erase(G.splats.begin() + i); else i++; }
    for (size_t i = 0; i < G.chunks.size();) { Chunk& c = G.chunks[i]; c.life -= dt;
        if (!c.rest) { c.v.y -= 16 * dt; c.p += c.v * dt; c.ang += c.angv * dt; float gy = groundY(c.p.x, c.p.z) + c.scale.y * .3f;
            if (c.p.y < gy) { c.p.y = gy; if (c.v.y < -2.5f) { c.v.y *= -.35f; c.v.x *= .6f; c.v.z *= .6f; c.angv *= .6f; if (c.wet > 0 && rnd() < .6f) splat(c.p, .5f); } else { c.v = V(0, 0, 0); c.angv = 0; c.rest = true; } } }
        if (c.life <= 0) { G.chunks[i] = G.chunks.back(); G.chunks.pop_back(); } else i++; }
}

// ---------------------------------------------------------------- generation
static const char* VNAMES[] = { "WEXLEY", "BRINDLE HOLLOW", "SAINT ODO", "MIREFIELD", "KETTLEWICK", "HARROWGATE", "DUNMERE", "CASTLE VAEL" };
static const int NV = 8;

static void addNode(vec3 p, float maxHp, float maxR, int village) { Node n; n.p = onGround(p); n.hp = n.maxHp = maxHp; n.r = village < 0 ? 30 : 4; n.maxR = maxR; n.hurtT = 0; n.alive = true; n.village = village; G.nodes.push_back(n); }

static void spawnHuman(int type, vec3 p, int village, int band) {
    Human m; memset(&m, 0, sizeof m); m.type = type; m.p = onGround(p); m.goal = m.p; m.village = village; m.band = band; m.alive = true; m.yaw = rnd(-PI, PI); m.state = band >= 0 ? HS_MARCH : HS_IDLE;
    static const float HP[4] = { 12, 30, 18, 70 }, SP[4] = { 4.6f, 4.2f, 4.0f, 3.6f }; m.hp = m.maxHp = HP[type]; m.speed = SP[type] * rnd(.9f, 1.1f); m.t = rnd(0, 3); m.anim = rnd(0, 6);
    G.men.push_back(m);
}
static int menOf(int v) { int n = 0; for (auto& m : G.men) if (m.alive && m.village == v && m.band < 0) n++; return n; }
static void populate(int v, int n) {
    Village& V_ = G.vil[v];
    for (int i = 0; i < n; i++) { vec3 p = V_.c + V(rnd(-14, 14), 0, rnd(-14, 14)); int t;
        float r = rnd(); if (V_.castle) t = r < .45f ? H_KNIGHT : r < .75f ? H_ARCHER : H_SPEAR; else t = r < .5f ? H_VILLAGER : r < .8f ? H_SPEAR : H_ARCHER;
        if (G.razedCount >= 3 && t == H_SPEAR && rnd() < .3f) t = H_KNIGHT; spawnHuman(t, p, v, -1); }
}
static void buildHuts(int v) {
    Village& V_ = G.vil[v]; int n = V_.castle ? 7 : 4 + rndi(3); V_.huts = 0;
    for (int i = 0; i < n; i++) { Hut h; float a = i * 2 * PI / n + rnd(-.25f, .25f), r = rnd(11, 19); if (V_.castle && i == 0) r = 0;
        h.p = onGround(V_.c + V(cosf(a) * r, 0, sinf(a) * r)); h.yaw = yawOf(V_.c - h.p); h.stone = V_.castle; h.w = rnd(4, 5.5f); h.d = rnd(4, 6); h.h = rnd(2.6f, 3.2f);
        if (V_.castle && i == 0) { h.w = 8; h.d = 8; h.h = 7; h.yaw = 0; } h.maxHp = h.hp = (h.stone ? 160 : 90) * (h.w * h.d / 25.0f); h.fallT = 0; h.village = v; h.alive = true; G.huts.push_back(h); V_.huts++; }
}

static void genWorld(u32 seed) {
    g_rng = seed; G.trees.clear(); G.vil.clear(); G.huts.clear(); G.nodes.clear(); G.men.clear(); G.chunks.clear(); G.parts.clear(); G.splats.clear(); G.skullsOnGround.clear(); G.arrows.clear();
    // villages first, so the ground can be flattened under them
    float a0 = rnd(0, 6.28f); for (int i = 0; i < NV; i++) { Village v; float a = a0 + i * 2 * PI / NV + rnd(-.2f, .2f), r = i == NV - 1 ? 205 : rnd(95, 190);
        v.c = V(cosf(a) * r, 0, sinf(a) * r); strcpy(v.name, VNAMES[i]); v.razed = false; v.castle = i == NV - 1; v.spawnT = 0; v.node = -1; v.huts = 0; G.vil.push_back(v); }
    for (int z = 0; z < TN; z++) for (int x = 0; x < TN; x++) { float wx = -HALF + x * TS, wz = -HALF + z * TS; float hh = rawHeight(wx, wz);
        for (auto& v : G.vil) { float d = len(V(wx - v.c.x, 0, wz - v.c.z)); float base = rawHeight(v.c.x, v.c.z); hh = lerpf(hh, base, smooth(34, 18, d)); }
        float d = sqrtf(wx * wx + wz * wz); float base = rawHeight(0, 0); hh = lerpf(hh, base, smooth(40, 22, d)); hh -= smooth(16, 0, d) * 3.5f; hh += smooth(10, 15, d) * smooth(22, 16, d) * 1.8f;   // the Pit: a crater with a lip
        G.h[z * TN + x] = hh; }
    for (int z = 0; z < TN; z++) for (int x = 0; x < TN; x++) { int x0 = tmax(0, x - 1), x1 = tmin(TN - 1, x + 1), z0 = tmax(0, z - 1), z1 = tmin(TN - 1, z + 1);
        G.nrm[z * TN + x] = norm(V((G.h[z * TN + x0] - G.h[z * TN + x1]) / ((x1 - x0) * TS), 1, (G.h[z0 * TN + x] - G.h[z1 * TN + x]) / ((z1 - z0) * TS))); }
    for (auto& v : G.vil) v.c = onGround(v.c);
    for (int i = 0; i < NV; i++) buildHuts(i);
    addNode(V(0, 0, 0), 900, 42, -1);
    for (int i = 0; i < 900; i++) { Tree t; t.p = V(rnd(-EDGE, EDGE), 0, rnd(-EDGE, EDGE)); if (len(t.p) < 45) continue; bool ok = true; for (auto& v : G.vil) if (len(t.p - flat(v.c)) < 30) ok = false; if (!ok) continue;
        if (fbm(t.p.x / 60, t.p.z / 60, 99, 2) < .45f && rnd() < .7f) continue; t.p = onGround(t.p); t.s = rnd(.8f, 1.4f); t.yaw = rnd(0, 6.28f); t.kind = rndi(3); G.trees.push_back(t); }
    for (int i = 0; i < NV; i++) populate(i, G.vil[i].castle ? 9 : 7);
    memset(G.corr, 0, sizeof G.corr); G.tcol.assign(TN * TN, 0); G.tver = 1; G.corrT = G.colT = 0;
    G.bank = 24; G.deposited = 0; G.kills = 0; G.razedCount = 0; G.partsLost = 0; G.warT = 150; G.nmsg = 0;
    // let the Pit's stain settle before the first frame
    for (int k = 0; k < 60; k++) { for (auto& n : G.nodes) n.r = tmin(n.maxR, n.r + 1); updateCorruption(1.0f); }
    g_base.clear();
}

// The terrain mesh and its colours.
static void terrainMesh(std::vector<TerrV>& v, std::vector<u32>& ix) {
    v.resize(TN * TN); for (int z = 0; z < TN; z++) for (int x = 0; x < TN; x++) { TerrV& t = v[z * TN + x]; t.p[0] = -HALF + x * TS; t.p[1] = G.h[z * TN + x]; t.p[2] = -HALF + z * TS; vec3 n = G.nrm[z * TN + x]; t.n[0] = n.x; t.n[1] = n.y; t.n[2] = n.z; }
    ix.clear(); ix.reserve((TN - 1) * (TN - 1) * 6); for (int z = 0; z < TN - 1; z++) for (int x = 0; x < TN - 1; x++) { u32 a = z * TN + x; u32 q[6] = { a, a + 1, a + TN, a + 1, a + TN + 1, a + TN }; ix.insert(ix.end(), q, q + 6); }
}
static void baseColours() {   // the uncorrupted ground; redone when a village burns
    g_base.resize(TN * TN); g_flesh.resize(TN * TN);
    for (int z = 0; z < TN; z++) for (int x = 0; x < TN; x++) { float wx = -HALF + x * TS, wz = -HALF + z * TS; vec3 n = G.nrm[z * TN + x]; float hh = G.h[z * TN + x];
        float g = fbm(wx / 30, wz / 30, 55, 2); vec3 grass = mix(V(.33f, .45f, .17f), V(.45f, .5f, .2f), g); vec3 rock = V(.45f, .43f, .4f); vec3 c = mix(grass, rock, smooth(.85f, .7f, n.y)); c = mix(c, V(.85f, .87f, .9f), smooth(14, 22, hh));
        for (auto& v : G.vil) { float d = len(V(wx - v.c.x, 0, wz - v.c.z)); c = mix(c, v.razed ? V(.25f, .2f, .18f) : V(.5f, .42f, .3f), smooth(24, 12, d) * .8f); }
        g_base[z * TN + x] = c; g_flesh[z * TN + x] = mix(V(.55f, .12f, .12f), V(.36f, .05f, .14f), fbm(wx / 14, wz / 14, 31, 2)); }
}
static void terrainColours() {
    if ((int)g_base.size() != TN * TN) baseColours();
    for (int z = 0; z < TN; z++) for (int x = 0; x < TN; x++) { float wx = -HALF + x * TS, wz = -HALF + z * TS; int i = z * TN + x;
        float k = corrAt(wx, wz); vec3 c = mix(g_base[i], g_flesh[i], smooth(0.05f, .6f, k)); G.tcol[i] = rgba(c.x, c.y, c.z, smooth(.2f, .8f, k)); }
    G.tver++;
}
void updateCorruption(float dt) {
    for (int z = 0; z < CN; z++) for (int x = 0; x < CN; x++) { float wx = -HALF + (x + .5f) * CS, wz = -HALF + (z + .5f) * CS; float tgt = 0; float jit = .78f + .44f * fbm(wx / 26, wz / 26, 444, 2);
        for (auto& n : G.nodes) { if (!n.alive) continue; float d = sqrtf((wx - n.p.x) * (wx - n.p.x) + (wz - n.p.z) * (wz - n.p.z)); tgt = tmax(tgt, clampf((n.r * jit - d) / 9.0f, 0, 1)); }
        float& c = G.corr[z * CN + x]; c = approach(c, tgt, (tgt > c ? .25f : .5f) * dt); }
}
static void tickWorld(float dt) {
    for (auto& n : G.nodes) if (n.alive) { float mr = n.village < 0 ? tmin(42.0f + G.deposited * 1.1f, 165.0f) : n.maxR; n.r = approach(n.r, mr, 1.3f * dt); n.hurtT = tmax(0.0f, n.hurtT - dt); if (n.hurtT <= 0) n.hp = tmin(n.maxHp, n.hp + 4 * dt); }
    G.corrT += dt; if (G.corrT > .25f) { updateCorruption(G.corrT); G.corrT = 0; }
    G.colT += dt; if (G.colT > .5f) { terrainColours(); G.colT = 0; }
}
