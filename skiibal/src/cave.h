// cave.h - what goes on in an ice cave (mountains.h says where it is, world.h keeps you in it): icicles that come down by themselves or
// because you shot them, riding the walls, and getting out the other end. Included by game.h before the player; drawcave.h draws it.
#pragma once

#define NICICLE (HOLLOW ? 56 : 34)                                   // hanging in each cave
struct Hang { vec3 top; float len, r, h; int key; };                 // h: 0..1, its own random number
struct Icicle { vec3 p, v; float len, r, shake; int key; bool mine; };   // one that's coming down. p: its top. mine: your doing
static std::vector<Icicle> ICICLES; static std::vector<int> g_icGone;
static float g_caveK = 0, g_wallT = 0, g_wallM = 0, g_dripT = 0, g_scrapeT = 0; static int g_caveOn = -1, g_caves = 0, g_wallRides = 0, g_icHits = 0, g_icFell = 0; static bool g_caveCrash = false;   // g_caveK: how far inside you are, 0..1
static void resetCave() { ICICLES.clear(); g_icGone.clear(); g_caveK = g_wallT = g_wallM = g_dripT = g_scrapeT = 0; g_caveOn = -1; g_caves = g_wallRides = g_icHits = g_icFell = 0; g_caveCrash = false; }
static bool killEnemy(Enemy& e, vec3 dir, bool head, int cause, float power);

static bool hangAt(const Site& s, int i, Hang& h) {   // false if it has come down already
    h.key = s.k * 64 + i; for (int g : g_icGone) if (g == h.key) return false;
    const float z = s.ca + 8 + (i + 0.8f * h01(s.k, i, 921)) * (s.cb - s.ca - 16) / NICICLE, W = caveW(s, z), u = (h01(s.k, i, 922) * 2 - 1) * (W - 3.5f), a = h01(s.k, i, 923); if (caveHole(s, z, u)) return false;
    h.len = 1.1f + 2.5f * a * a; h.r = 0.13f + 0.075f * h.len; h.h = h01(s.k, i, 924); h.top = V(pathX(z) + u, caveY(z) + caveCeil(u, W, caveH(s, z)) + 0.1f, z); return true;
}
static void dropIcicle(const Hang& h, float shake, bool mine) {
    g_icGone.push_back(h.key); if (g_icGone.size() > 200) g_icGone.erase(g_icGone.begin(), g_icGone.begin() + 60); Icicle c = { h.top, V(0, 0, 0), h.len, h.r, shake, h.key, mine }; ICICLES.push_back(c);
    sfxAt(S_ICE, h.top, mine ? 0.8f : 0.6f, 18, rnd(1.5f, 1.9f)); for (int i = 0; i < 10; i++) part(h.top + rndSphere() * 0.4f, rndSphere() * 2, rnd(0.6f, 1.2f), rnd(0.03f, 0.08f), V(0.70f, 0.90f, 1.0f), 4);
}
static void icicleBurst(const Icicle& c, vec3 at) {
    const bool rock = siteAt(at.z).lava; for (int i = 0; i < 9; i++) addGib(at + V(rnd(-.3f, .3f), rnd(0, 1) * c.len * 0.7f, rnd(-.3f, .3f)), V(rnd(-4, 4), rnd(1, 5), rnd(-4, 4)), V(rnd(0.05f, 0.16f), rnd(0.10f, 0.28f), rnd(0.05f, 0.14f)), rock ? V(0.17f, 0.14f, 0.14f) : V(0.60f, 0.84f, 0.94f), 5, 0);
    if (rock) { for (int i = 0; i < 16; i++) part(at + rndSphere() * 0.4f, rndSphere() * 4 + V(0, 3, 0), rnd(0.4f, 0.9f), rnd(0.03f, 0.07f), V(1.8f, 0.6f, 0.12f), 3); sfxAt(S_BONES, at, 0.9f, 16, 0.8f); return; }
    for (int i = 0; i < 22; i++) part(at + rndSphere() * 0.4f, rndSphere() * 5 + V(0, 3, 0), rnd(0.4f, 0.9f), rnd(0.03f, 0.09f), V(0.75f, 0.92f, 1.0f), 4); snowPuff(at, V(0, 1, 0), 14, 3, 0.25f); sfxAt(S_ICE, at, 0.9f, 16, rnd(1.1f, 1.4f)); sfxAt(S_BONES, at, 0.5f, 14, 1.6f);
}
// a shot through a cave: anything hanging in its way comes down. True if it hit one
static bool caveShot(const vec3& eye, const vec3& dir, float block) {
    Hang best; float bt = block; bool got = false; const int k0 = (int)floorf(eye.z / SSEG);
    for (int k = k0 - 1; k <= k0 + 1; k++) { const Site& s = siteOf(k); if (s.kind != H_CAVE) continue; for (int i = 0; i < NICICLE; i++) { Hang h; if (!hangAt(s, i, h)) continue; for (int q = 0; q < 4; q++) { const float t = raySphere(eye, dir, h.top - V(0, h.len * (0.1f + 0.25f * q), 0), 0.42f - 0.05f * q); if (t >= 0 && t < bt) { bt = t; best = h; got = true; } } } }
    if (got) dropIcicle(best, 0, true); return got;
}
static void caveBoom(const vec3& at, float R) {   // an explosion shakes down everything near it
    const Site& s = siteAt(at.z); if (s.kind != H_CAVE) return; for (int i = 0; i < NICICLE; i++) { Hang h; if (hangAt(s, i, h) && len(h.top - at) < R) dropIcicle(h, rnd(0, 0.25f), true); }
}
// you against the ice (from updatePlayer). what: see caveHold
static void caveTouch(int what, float into) {
    if ((what & 4) && into > 7 && P.crashT <= 0 && !P.dead) { for (int i = 0; i < 16; i++) part(P.pos + V(0, rnd(0.4f, 2), 0), rndSphere() * 5, rnd(0.4f, 0.8f), rnd(0.04f, 0.10f), V(0.70f, 0.90f, 1.0f), 4); sfxAt(S_ICE, P.pos, 1.0f, 15, 0.8f); crash("ICE PILLAR!", 18); return; }
    if (g_scrapeT > 0 || into < 2) return; g_scrapeT = 0.25f; sfxAt(S_ICE, P.pos + V(0, 1, 0), clampf(into * 0.06f, 0.15f, 0.7f), 12, rnd(1.3f, 1.6f)); if (into > 5) g_shake = tmax(g_shake, tmin(0.8f, into * 0.06f));
    for (int i = 0; i < 6; i++) part(P.pos + V(0, (what & 2) ? 1.9f : 1.0f, 0) + rndSphere() * 0.5f, P.vel * 0.7f + rndSphere() * 3, rnd(0.3f, 0.6f), rnd(0.03f, 0.08f), V(0.75f, 0.92f, 1.0f), 4);
}
static void caveKeep(Enemy& e, vec3& vh) {   // the same walls and ceiling for everybody else
    vec3 v = V(vh.x, e.vy, vh.z); float into; if (!caveHold(e.pos, v, 0.45f * enScale(e.type), e.type == E_GROOM ? 5.0f : 2.4f * enScale(e.type), into)) return; vh = V(v.x, 0, v.z); if (e.air) e.vy = tmin(e.vy, v.y);
}
static void caveStep(float dt) {
    g_scrapeT -= dt; const Site& s = siteAt(P.pos.z); const bool cave = s.kind == H_CAVE; const float in = cave ? caveEdge(s, P.pos.z) : -99; const bool inside = in > 0, live = !P.dead && g_state == ST_PLAY; g_caveK = smooth(-2, 14, in);
    if (inside) {
        if (g_caveOn != s.k) {
            if (HOLLOW && g_caveOn == s.k - 1 && live && P.crashT <= 0) { g_caves++; if (!g_caveCrash) { char b[48]; snprintf(b, sizeof b, "CLEAN THROUGH %s", chName(siteOf(g_caveOn))); event(b, siteOf(g_caveOn).lava ? 900 : 500, C_CYAN, 1); } }
            if (s.lava && !g_attract) popup("DON'T TOUCH THE LAVA", V(1.0f, 0.55f, 0.15f), 1); else if (g_caveOn < 0 && !g_attract) popup("MIND THE ICICLES", V(0.6f, 0.9f, 1.0f), 1);
            if (HOLLOW && !g_attract) { g_zoneT = 0; shout(SH_TIP, chName(s), V(0.75f, 0.92f, 1.0f)); } g_caveOn = s.k; g_caveCrash = false; }
        if (P.crashT > 0) g_caveCrash = true;
        g_dripT -= dt; if (g_dripT <= 0) { g_dripT = rnd(0.25f, 1.1f); sfxAt(S_ICE, P.pos + V(rnd(-9, 9), rnd(0, 6), rnd(-5, 25)), 0.07f, 10, rnd(2.2f, 3.2f)); }
        if (rnd() < 0.22f) part(P.pos + V(rnd(-9, 9), rnd(0.5f, 6), rnd(3, 34)), V(rnd(-.3f, .3f), rnd(-0.5f, -0.1f), 0), rnd(0.8f, 1.6f), rnd(0.015f, 0.03f), V(0.45f, 0.80f, 1.1f), 3);   // ice dust, catching the light
    } else if (g_caveOn >= 0) {
        if (live && P.pos.z > siteOf(g_caveOn).cb && P.crashT <= 0) { g_caves++; if (siteOf(g_caveOn).lava) event(g_caveCrash ? "OUT OF THE LAVA CAVE" : "CLEAN THROUGH THE LAVA CAVE", g_caveCrash ? 400 : 1400, V(1.0f, 0.6f, 0.15f), g_caveCrash ? 1 : 3); else event(g_caveCrash ? "OUT OF THE ICE CAVE" : "CLEAN THROUGH THE ICE CAVE", g_caveCrash ? 250 : 800, C_CYAN, g_caveCrash ? 1 : 2); } g_caveOn = -1;
    }
    // riding the wall: as long as you stay up on it
    if (inside && live && P.ground && P.crashT <= 0 && fabsf(P.pos.x - pathX(P.pos.z)) > caveW(s, P.pos.z) - 3.6f && len(P.vel) > 9) { g_wallT += dt; g_wallM += len(P.vel) * dt; }
    else if (g_wallT > 0) { if (g_wallT > 0.55f && live && P.crashT <= 0) { g_wallRides++; char b[40]; snprintf(b, sizeof b, "WALL RIDE %dm", (int)g_wallM); styleEvent(b, 80 + 14 * (int)tmin(g_wallM, 90.0f), C_CYAN); } g_wallT = g_wallM = 0; }
    // the loose ones let go so as to land about when you get there
    if (live && cave && in > -70 && P.vel.z > 8) for (int i = 0; i < NICICLE; i++) {
        if (h01(s.k, i, 924) >= T_ICICLES * (HOLLOW ? 0.85f : 1.0f)) continue; Hang h; if (!hangAt(s, i, h)) continue; const float dz = h.top.z - P.pos.z; if (dz < 5 || dz > 130) continue;
        const float fall = 0.45f + sqrtf(2 * tmax(1.0f, h.top.y - h.len - groundH(h.top.x, h.top.z)) / GRAV); if (dz < P.vel.z * fall + (h01(s.k, i, 925) - 0.35f) * 14) dropIcicle(h, 0.45f, false); }
    for (size_t i = 0; i < ICICLES.size();) {
        Icicle& c = ICICLES[i]; if (c.shake > 0) { c.shake -= dt; if (rnd() < 0.3f) part(c.p + rndSphere() * 0.3f, V(0, -2, 0), 0.7f, rnd(0.03f, 0.06f), V(0.75f, 0.92f, 1.0f), 4); i++; continue; }
        c.v.y -= GRAV * dt; c.p = c.p + c.v * dt; const vec3 tip = c.p - V(0, c.len, 0); bool gone = false; const Icicle k = c;
        for (auto& e : EN) { if (!e.alive || gone || offGround(e.type)) continue; const float sc = enScale(e.type), dx = e.pos.x - tip.x, dz = e.pos.z - tip.z, rr = k.r + (isMach(e.type) ? 1.6f : 0.65f * sc); if (dx * dx + dz * dz > rr * rr || tip.y > e.pos.y + 1.8f * sc || k.p.y < e.pos.y) continue;
            gone = true; if (e.type == E_RIVAL && !k.mine) { if (e.fallT <= 0) e.fallT = 1.5f; break; } g_icHits++; const bool near_ = len(e.pos - P.pos) < 120, boss = isBoss(e.type); if (k.mine) e.hitT = 0;
            if (boss) { e.hp -= k.mine ? 22.0f : 10.0f; e.flinch = 1; if (e.hp > 0) { if (k.mine && !g_attract) event("ICICLE TO THE HEAD", 200, C_CYAN); break; } }
            if (killEnemy(e, V(rnd(-.3f, .3f), 0.3f, 0.4f), true, 9, 1.4f) && near_ && !g_attract) { if (k.mine) event(s.lava ? "SPIKED" : "ICICLED", 450, C_CYAN, 2); else event("THE CAVE GOT ONE", 120, C_CYAN); } break; }
        if (!gone && live) { const float dx = P.pos.x - tip.x, dz = P.pos.z - tip.z; if (dx * dx + dz * dz < (k.r + 0.5f) * (k.r + 0.5f) && tip.y < P.pos.y + 1.8f && k.p.y > P.pos.y) { gone = true; g_icFell++; popup(s.lava ? "FALLING ROCK!" : "ICICLE!", C_RED, 2); hurtPlayer(T_ICICLEDMG, "COMBO ICED"); stumble(0.7f, V(0, 0, -1)); } }
        const float gy = groundH(tip.x, tip.z); if (!gone && tip.y <= gy) { gone = true; const float d = len(flatv(P.pos - tip)); if (live && d < 3.5f && !k.mine) event(s.lava ? "ROCK DODGED" : "ICICLE DODGED", 80, C_CYAN); }
        if (gone) { ICICLES.erase(ICICLES.begin() + i); icicleBurst(k, V(tip.x, tmax(gy, tip.y), tip.z)); } else i++;
    }
}
