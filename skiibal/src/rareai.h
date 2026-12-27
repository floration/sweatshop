// rareai.h - what the rare ones do. The snowmobile, the leopard and the wolves run in the same pack loop as everybody else
// (updateEnemies, with their own attacks); the helicopter and the piste basher get about their own way, here. Machines wear a
// health bar down and leave a wreck, which goes up a moment later (updateWrecks in events.h). Included by game.h.
#pragma once

static void boomFx(vec3 at, float X);
struct Wreck { Enemy e; float t; bool env; vec3 w; };   // env: the mountain did it. w: how it tumbles
static std::vector<Wreck> WRECKS;

static void metalBits(vec3 at, vec3 vel, vec3 col, int n, float size) {
    for (int i = 0; i < n; i++) addGib(at + rndSphere() * 0.7f, vel * 0.7f + rndSphere() * rnd(4, 11) + V(0, rnd(2, 7), 0), V(rnd(0.10f, 0.34f), rnd(0.02f, 0.05f), rnd(0.10f, 0.28f)) * size, i % 3 == 0 ? V(0.20f, 0.20f, 0.22f) : i % 3 == 1 ? V(0.55f, 0.56f, 0.60f) : col, 5, 0);
}
static void sparksAt(vec3 at, vec3 vel, int n) { for (int i = 0; i < n; i++) part(at, vel + rndSphere() * rnd(3, 10), rnd(0.15f, 0.4f), 0.05f, V(1.0f, 0.85f, 0.4f), 3); }
static void crewGore(const Enemy& e, vec3 at, vec3 dir, float power) { Enemy m = e; m.type = E_CAT; m.pos = at; gore(m, dir, false, power); }

// a hit on a machine: each weapon takes its bite (the minigun has already taken its own). True: that was the end of it
static bool hitMachine(Enemy& e, vec3 dir, bool head, int cause, float power) {
    if (e.type == E_HELI && (cause == 6 || cause == 2)) return false;   // nothing falling over on the slope gets up there
    const float k = clampf((power - 1.4f) / 0.9f, 0, 1);
    if (e.hp > 0) e.hp -= cause == 0 ? (head ? 16.0f : 7.0f) : cause == 3 ? 14 + 22 * k : cause == 5 ? 5.0f : cause == 1 ? 5.0f : cause == 6 ? 14.0f : cause == 9 ? 40.0f : 3.0f;
    const FootRig g = rareRig(e); const vec3 mid = rigAt(g, 0, e.type == E_SLED ? 0.7f : 1.5f, 0);
    if (e.hp > 0) {
        e.flinch = 1; g_hitmark = tmax(g_hitmark, 0.18f); sparksAt(mid - dir * 0.8f, e.vel * 0.9f, 16); if (rnd() < 0.5f) metalBits(mid, e.vel, e.jacket, 1, 0.8f);
        sfxAt(S_CHOP, mid, 1.0f, 30, rnd(1.4f, 1.8f)); if (head && !g_attract) popup("CRITICAL HIT", C_GOLD, 1); return false;
    }
    e.alive = false; Wreck w = { e, 0, envKill(cause), rndSphere() }; WRECKS.push_back(w);
    metalBits(mid, e.vel, e.jacket, 9, e.type == E_SLED ? 0.8f : 1.3f); sparksAt(mid, e.vel, 30); boomFx(mid, 0.45f);
    if (e.type == E_SLED) { crewGore(e, rigAt(g, 0, 0.4f, -0.3f), dir + V(0, 0.8f, 0), 1.0f); crewGore(e, rigAt(g, 0, 0.6f, -1.0f), dir + V(0, 1.0f, 0), 1.1f); }
    if (e.type == E_GROOM) crewGore(e, rigAt(g, 0, 2.6f, -0.6f), dir + V(0, 1.2f, 0), 1.2f);
    if (g_attract) return true;
    g_noRefill = envKill(cause); if (e.type == E_SLED) special("SNOWMOBILE WRECKED", 900, 1, V(1.0f, 0.6f, 0.2f)); else if (e.type == E_HELI) special("CHOPPER DOWN", 2500, 3, V(1.0f, 0.6f, 0.2f)); else special("BASHER SCRAPPED", 2000, 2, V(1.0f, 0.6f, 0.2f)); g_noRefill = false;
    S.kills++; P.hp = tmin(MAXHP, P.hp + 15); g_hitstop = tmax(g_hitstop, 0.10f); if (!envKill(cause)) ammoFromKill(4);
    return true;
}

// engines, rotors and growls: short grains, one after the other
static void rareNoise(Enemy& e, float dt) {
    e.sndT -= dt; if (e.sndT > 0) return; const float sp = len(flatv(e.vel)), d = len(e.pos - P.pos); const vec3 at = e.pos + V(0, 1, 0);
    switch (e.type) {
    case E_SLED: e.sndT = 0.16f; if (d < 170) sfxAt(S_ENGINE, at, 0.55f, 14, (e.mode == 1 ? 1.9f : e.mode == 2 ? 1.7f : 0.95f + sp * 0.012f) * rnd(0.97f, 1.03f)); break;
    case E_HELI: e.sndT = 0.13f; if (d < 260) sfxAt(S_ROTOR, at, 0.85f, 34, rnd(0.97f, 1.03f)); break;
    case E_GROOM: e.sndT = 0.17f; if (d < 200) sfxAt(S_ENGINE, at, 0.85f, 20, 0.52f * rnd(0.97f, 1.03f)); break;
    default: e.sndT = rnd(3.0f, 6.5f); if (d < 60 && e.mode == 0) sfxAt(S_GROWL, at, 0.35f, 14, e.type == E_CAT ? 0.9f : 1.25f); }
}

// the helicopter: hangs over the run ahead of you, facing you, swaying from side to side. A laser and then a hose of ice, or a
// load of boulders tipped out in a fan
static void heliStep(Enemy& e, float dt, bool war, vec3 pf, vec3 pr) {
    const bool off = e.anim > (war ? 75.0f : 40.0f) && e.mode == 0 && e.windT <= 0; e.air = true;
    vec3 at = P.pos + pf * (off ? 260.0f : 22.0f) + pr * (12 * sinf(e.wob * 0.55f)); { const float px = pathX(at.z); at.x = clampf(at.x, px - 16, px + 16); }
    at.y = groundH(at.x, at.z) + (off ? 90.0f : 8.5f + 1.2f * sinf(e.wob * 0.9f));
    if (caveIn(at.z, 50) || caveIn(e.pos.z, 30)) at.y += 27;   // up over the top of an ice cave, and it waits for you to come out
    if (caveIn(P.pos.z, 4) || caveIn(e.pos.z, 4)) { war = false; e.windT = 0; e.mode = 0; }
    vec3 corr = (at - e.pos) * 0.9f; const float cl = len(corr); if (cl > 30) corr = corr * (30 / cl);
    vec3 want = flatv(P.vel) + corr; want.y += P.ground ? P.vel.y : e.vel.y * 0.7f; vec3 dv = want - e.vel; const float dl = len(dv), acc = 24 * dt; if (dl > acc) dv = dv * (acc / dl);
    e.vel = e.vel + dv; e.pos = e.pos + e.vel * dt; const Site* cs = caveIn(e.pos.z, 14); const float gy = groundH(e.pos.x, e.pos.z) + (cs ? caveH(*cs, e.pos.z) + 4 : 0); if (e.pos.y < gy + 5) { e.pos.y = gy + 5; e.vel.y = tmax(e.vel.y, 0.0f); }
    const vec3 to = P.pos - e.pos, F = V(sinf(e.heading), 0, cosf(e.heading)), R = V(F.z, 0, -F.x), a = dv * (1 / tmax(dt, 1e-4f)); const float d = len(to);
    const vec3 face = off ? e.vel : to; e.heading += wrapAngle(atan2f(face.x, face.z) - e.heading) * tmin(1.0f, dt * 3);
    e.pit += (clampf(-0.07f - dot(a, F) * 0.012f, -0.35f, 0.25f) - e.pit) * tmin(1.0f, dt * 2.5f); e.rol += (clampf(dot(a, R) * 0.018f, -0.38f, 0.38f) + 0.3f * e.flinch * sinf(e.anim * 30) - e.rol) * tmin(1.0f, dt * 2.5f);
    if (!cs && e.pos.y - gy < 18 && rnd() < 0.5f) { const float q = rnd(0, 2 * PI); vec3 s = e.pos + V(cosf(q), 0, sinf(q)) * rnd(2, 6); s.y = groundH(s.x, s.z) + 0.3f; part(s, V(cosf(q), 0.2f, sinf(q)) * rnd(6, 12) + e.vel * 0.4f, rnd(0.4f, 0.8f), rnd(0.2f, 0.5f), V(0.95f, 0.97f, 1.0f), 1); }   // what the rotor blows up
    if (e.hp < e.maxHp * 0.5f && rnd() < 0.35f) part(rigAt(rareRig(e), 0, 2.2f, -1.4f), e.vel * 0.5f + V(0, 1.5f, 0), rnd(0.8f, 1.5f), rnd(0.3f, 0.6f), V(0.20f, 0.19f, 0.19f), 6);
    if (e.mode == 1) { e.modeT -= dt; if (e.modeT <= 0) { e.mode = 0; e.cur = 1; e.volley = 14; e.windT = 0.02f; } }
    if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) {
        if (e.cur == 1) { enemyThrow(e, (e.volley - 7.5f) * 0.55f, 1); BALLS.back().dmg = T_HELIDMG; } else { enemyThrow(e, (e.volley - 2.5f) * 4.5f, 2); BALLS.back().dmg = T_LOBDMG * 1.2f; }
        if (--e.volley > 0) e.windT = e.cur == 1 ? 0.07f : 0.35f; else e.throwT = rnd(2.6f, 4.2f); } }
    else if (war && !off && e.mode == 0) { e.throwT -= dt * DF.throwR * (1 + 0.6f * runProg()); if (e.throwT <= 0 && d < 95 && d > 10) {
        if (e.atk++ % 3 < 2) { e.mode = 1; e.modeT = 0.9f * DF.tell; sfxAt(S_SPIN, e.pos, 1.0f, 40, 1.6f); } else { e.cur = 2; e.windT = 0.8f; e.volley = 4; } } }
    animRare(e, dt);
}

// the piste basher: comes down the run ahead of you slower than you do, so sooner or later you have to get past it. In a fight it
// swings across to block you while the man on the roof heaves boulders off the back
static void groomStep(Enemy& e, float dt, bool war) {
    const float dx = pathX(e.pos.z + 5) - pathX(e.pos.z), dl = sqrtf(dx * dx + 25);
    const float gap = e.pos.z - P.pos.z, aim = 85 - e.anim * 4.8f; float v = e.vel.z * dl / 5; v +=   /* (along the run: the swinging across mustn't count) */ clampf(clampf(P.vel.z + (aim - gap) * 0.8f, 6, 46) - v, -16 * dt, 16 * dt);
    const float to = war && gap > 0 ? clampf(P.pos.x - pathX(P.pos.z), -9, 9) : e.spot.x, slew = clampf((to - e.lat) * 1.5f, -3.5f, 3.5f); e.lat += slew * dt;
    if (const Site* cs = caveIn(e.pos.z + 12, 25)) { const float m = caveW(*cs, e.pos.z + 12) - 6; e.lat += clampf(clampf(e.lat, -m, m) - e.lat, -5 * dt, 5 * dt); if (HOLLOW || (e.pos.z > cs->z - 45 && e.pos.z < cs->z + 38)) for (int i = 0; i < CPILLARS; i++) { const Pillar q = cavePillar(*cs, i); const float dz = q.z - e.pos.z, qx = q.x - pathX(q.z); if (dz > -5 && dz < 26 && fabsf(qx - e.lat) < 4.6f) e.lat += (e.lat > qx ? 1.0f : -1.0f) * 6 * dt; } }   // round the pillars
    const vec3 old = e.pos; e.pos.z += v * 5 / dl * dt; e.pos.x = pathX(e.pos.z) + e.lat; e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = (e.pos - old) * (1 / tmax(dt, 1e-4f)); { const float q = len(e.vel); if (q > 70) e.vel = e.vel * (70 / q); }
    e.heading += wrapAngle(atan2f(e.vel.x, tmax(e.vel.z, 0.5f)) - e.heading) * tmin(1.0f, dt * 4); e.air = false; e.minD -= dt;
    { std::vector<Tree> down; forTrees(e.pos.x, e.pos.z, 4, [&](const Tree& t) { if (hypotf(t.x - e.pos.x, t.z - e.pos.z) < t.r + 2.8f) down.push_back(t); }); for (auto& t : down) fellTree(t, e.vel, false); }
    const FootRig g = rareRig(e); trackStep(e.pos, e.heading, true, 1.4f, e.trk, e.trkS, e.trkOn);
    if (len(e.pos - P.pos) < 90) for (int s = -1; s <= 1; s += 2) if (rnd() < 0.5f) part(rigAt(g, 1.6f * s, 0.3f, -3.0f), e.vel * 0.4f + V(rnd(-1, 1), rnd(1, 4), rnd(-1, 1)), rnd(0.4f, 0.8f), rnd(0.15f, 0.35f), V(0.96f, 0.98f, 1.0f), 1);
    if (rnd() < 0.12f || (e.hp < e.maxHp * 0.5f && rnd() < 0.3f)) part(rigAt(g, 1.0f, 2.9f, -1.0f), e.vel * 0.6f + V(0, 2.0f, 0), rnd(0.5f, 0.9f), rnd(0.10f, 0.22f), V(0.34f, 0.33f, 0.33f), 6);   // diesel
    // it's as solid as it looks
    const vec3 r = P.pos - e.pos; const float lx = dot(r, g.R), ly = dot(r, g.U), lz = dot(r, g.F);
    if (!P.dead && P.crashT <= 0 && fabsf(lx) < 2.2f && lz > -3.5f && lz < 4.0f && ly > -1.5f && ly < 2.6f) {
        const float s = lx < 0 ? -1.0f : 1.0f; P.pos = P.pos + flatv(g.R) * (s * tmin(2.25f - fabsf(lx), 14 * dt)); P.pos.y = tmax(P.pos.y, groundH(P.pos.x, P.pos.z));   // shoved off round the side
        if (e.minD <= 0) { e.minD = 1.2f; popup("PISTE BASHED!", C_RED, 2); hurtPlayer(T_GROOMDMG, "COMBO BASHED"); stumble(1.0f, g.R * s); e.cur = 1; sfxAt(S_CRASH, e.pos, 1.0f, 20, 0.7f); } }
    if (gap < -4 && e.cur == 0) { e.cur = 1; if (fabsf(P.pos.x - e.pos.x) < 9 && !P.dead) event("OVERTOOK THE BASHER", 250, C_CYAN); }
    if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { enemyThrow(e, (e.volley - 2) * 4.5f, 2); BALLS.back().dmg = T_LOBDMG * 1.2f; if (--e.volley > 0) e.windT = 0.22f; else e.throwT = rnd(2.2f, 3.4f); } }
    else if (war && gap > 9 && gap < 90) { e.throwT -= dt * DF.throwR * (1 + 0.6f * runProg()); if (e.throwT <= 0) { e.windT = 0.6f * DF.tell; e.volley = 3; } }
    animRare(e, dt);
}

static void spawnRare(int t) {
    vec3 pf = norm(flatv(P.vel) + V(0, 0, 0.1f)); const float side = rnd() < 0.5f ? -1.0f : 1.0f; const int n = t == E_WOLF ? (int)T_WOLFN + (runProg() > 0.5f ? 1 : 0) : 1;
    for (int i = 0; i < n; i++) {
        spawnEnemy(t); Enemy& e = EN.back(); float ahead = 0, lat = 0;
        if (t == E_SLED) { ahead = -65; lat = 12 * side; } else if (t == E_HELI) { ahead = 120; lat = 40 * side; } else if (t == E_GROOM) { ahead = 110; lat = 5 * side; e.lat = lat; e.spot = V(lat, 0, 0); }
        else if (t == E_CAT) { ahead = 55; lat = 26 * side; e.lat = fabsf(e.lat) * side; } else { ahead = 30.0f + i * 5; lat = (25.0f + (i % 2) * 4) * side; e.lat = (9 + 3.2f * i) * ((i & 1) ? -side : side); e.fwd = 12 - 7.0f * i; e.throwT += i * 0.9f; }   // the pack comes at you one after another, from both sides
        const float z = P.pos.z + pf.z * ahead, x = pathX(z) + lat; e.pos = V(x, groundH(x, z), z); if (t == E_HELI) { e.pos.y += 40; e.heading += PI; e.air = true; e.up = V(0, 1, 0); } e.vel = flatv(P.vel) * (t == E_SLED ? 1.3f : 0.8f);
        if (t == E_GROOM) e.throwT = 3;
    }
    const vec3 at = EN.back().pos + V(0, 1, 0); if (t == E_WOLF) sfxAt(S_HOWL, at, 1.0f, 60); else if (t == E_CAT) sfxAt(S_GROWL, at, 1.0f, 50, 0.8f); else if (t == E_HELI) sfxAt(S_ROTOR, at, 1.0f, 120); else sfxAt(S_ENGINE, at, 1.0f, 60, t == E_SLED ? 1.5f : 0.5f);
    if (!g_attract) { popup(rareName(t), V(1.0f, 0.72f, 0.25f), 2); LOG("rare: %s at %.0f s", rareName(t), g_playT); }
}
// one of them every so often. The first five come one of each, then anybody
static void rareSpawns(float dt, bool bossUp) {
    if (g_attract || g_state != ST_PLAY || P.dead || bossUp || T_RAREGAP <= 0) return; g_rareT -= dt; if (g_rareT > 0) return;
    int kinds = 0; for (auto& e : EN) if (isRare(e.type)) kinds |= 1 << e.type; int up = 0; for (int i = E_SLED; i <= E_WOLF; i++) up += (kinds >> i) & 1;
    if (up >= (runProg() > 0.5f ? 2 : 1)) { g_rareT = 3; return; }
    static const int FIRST[5] = { E_WOLF, E_SLED, E_CAT, E_HELI, E_GROOM }; int t = g_rareLast; if (g_rareN < 5) t = FIRST[g_rareN]; else while (t == g_rareLast || (kinds >> t & 1)) t = E_SLED + rand() % 5;
    if (HOLLOW && t == E_HELI) t = kinds >> E_GROOM & 1 ? E_WOLF : E_GROOM;   // (no flying down there)
    g_rareN++; g_rareLast = t; spawnRare(t); g_rareT = T_RAREGAP * rnd(0.7f, 1.3f) * (1 - 0.35f * runProg());
}
