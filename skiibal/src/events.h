// events.h - the mountain itself turning on you: an avalanche behind you, a wildfire you have to ski through, a meteor shower, a
// whiteout, an earthquake. They come whether or not there's a fight on, they don't care who they hit, and getting through one
// pays. What they kill gives no ammo (cause 9). Also what becomes of a wrecked machine. Included by game.h; drawevents.h draws it.
#pragma once

struct Meteor { vec3 from, to; float t, T, r; }; struct Ember { vec3 p; float r, t; u32 seed; }; struct Roller { vec3 p, v; float r, rot, t; u32 seed; bool hit, past; }; struct Burnt { float z0, z1; };
static std::vector<Meteor> METEORS; static std::vector<Ember> EMBERS; static std::vector<Roller> ROLLERS; static std::vector<Burnt> BURNTS;
static const char* EV_NAME[EV_COUNT] = { "AVALANCHE", "WILDFIRE", "METEOR SHOWER", "WHITEOUT", "EARTHQUAKE", "ERUPTION" };
static float aboveSnow() { return P.pos.y - groundH(P.pos.x, P.pos.z); }

// something going off that isn't a rocket of yours: R metres round, dmg at the middle. True if it got you
static bool blastAt(vec3 at, float R, float dmg, int cause, const char* name, const char* why) {
    boomFx(at, R * R / 50); int n = 0;
    for (auto& e : EN) { if (!e.alive) continue; const vec3 d = e.pos + V(0, 1, 0) - at; if (len(d) > R * tmax(1.0f, enScale(e.type) * 0.7f)) continue; if (killEnemy(e, norm(d + V(0, 2, 0)), false, cause, 1.4f)) { n++; if (!g_attract) event(name, 140, V(1, 0.55f, 0.1f)); } }
    if (n) { g_hitmark = 0.25f; g_au.ui(S_KILL, 0.8f); }
    { std::vector<Tree> down; forTrees(at.x, at.z, R * 0.6f, [&](const Tree& t) { if (hypotf(t.x - at.x, t.z - at.z) < R * 0.6f && at.y < t.y + t.h) down.push_back(t); }); for (auto& t : down) fellTree(t, V(t.x - at.x, 0, t.z - at.z), false); }
    const float pl = len(P.pos + V(0, 0.8f, 0) - at), PR = R * 0.85f; if (pl > PR || P.dead) return false;
    popup(why, C_RED, 2); hurtPlayer(dmg * (1 - 0.6f * pl / PR), why); stumble(0.9f, P.pos - at); return true;
}

// ---------------------------------------------------------------- wrecks
static void updateWrecks(float dt) {
    for (size_t i = 0; i < WRECKS.size();) {
        Wreck& w = WRECKS[i]; Enemy& e = w.e; w.t += dt; e.anim += dt; bool boom = false; const float R = e.type == E_SLED ? 6.5f : 9.0f;
        if (e.type == E_HELI) {   // round and round, and down
            e.spin += dt * 31 * tmax(0.2f, 1 - w.t * 0.3f); e.heading += dt * tmin(8.0f, 1.5f + w.t * 5) * (w.w.x < 0 ? -1.0f : 1.0f); e.vel.y -= 11 * dt; e.vel = e.vel * (1 - 0.25f * dt); e.pos = e.pos + e.vel * dt; e.pit += (-0.35f - e.pit) * dt; e.rol += (0.45f * sinf(w.t * 3) - e.rol) * dt * 3;
            boom = e.pos.y < groundH(e.pos.x, e.pos.z) + 0.5f || w.t > 7;
        } else if (e.type == E_SLED) {   // over the bars
            e.up = V(0, 1, 0); e.vel.y -= GRAV * dt; if (w.t <= dt * 1.5f) e.vel.y = 7; e.vel = e.vel * (1 - 0.4f * dt); e.pos = e.pos + e.vel * dt; e.pit -= dt * 7; e.rol += dt * 3 * w.w.x; const float h = groundH(e.pos.x, e.pos.z) + 0.3f;
            if (e.pos.y < h) { e.pos.y = h; if (e.vel.y < 0) e.vel.y *= -0.45f; snowPuff(e.pos, e.vel * 0.3f, 12, 3, 0.35f); } boom = w.t > 1.15f;
        } else { e.vel = e.vel * (1 - 1.3f * dt); e.pos = e.pos + flatv(e.vel) * dt; e.pos.y = groundH(e.pos.x, e.pos.z); e.spin += dt * len(e.vel); e.rol = 0.03f * sinf(w.t * 40); boom = w.t > 1.5f; }
        const vec3 mid = rigAt(rareRig(e), 0, e.type == E_SLED ? 0.6f : 1.6f, -0.5f);
        if (rnd() < 0.8f) part(mid + rndSphere() * 0.6f, e.vel * 0.6f + V(0, 2.5f, 0), rnd(0.3f, 0.6f), rnd(0.25f, 0.55f), V(1.6f, rnd(0.5f, 0.95f), 0.15f), 5);
        if (rnd() < 0.6f) part(mid, e.vel * 0.3f + V(0, 2, 0) + rndSphere(), rnd(1.4f, 2.6f), rnd(0.4f, 0.8f), V(0.16f, 0.15f, 0.15f), 6);
        if (!boom) { i++; continue; }
        const Wreck c = w; WRECKS.erase(WRECKS.begin() + i);   // (a copy: this one going up may well make another wreck)
        metalBits(mid, c.e.vel * 0.4f, c.e.jacket, 16, c.e.type == E_SLED ? 0.9f : 1.5f); blastAt(mid, R, 20, c.env ? 9 : 3, "CAUGHT IN THE WRECK", "HIT BY WRECKAGE"); if (c.e.type != E_SLED) boomFx(mid + V(0, 1.5f, 0), 1.6f);
    }
}

// ---------------------------------------------------------------- the wildfire: which trees burn, and the patches of it on the run
static int treeFire(u32 id, float z) {   // 0 no, 1 burning, 2 black
    if ((hash2((int)id, 5, 9091) & 15) > 11) return 0;
    if (HV.kind == EV_FIRE && z > HV.z && z < HV.z1 && z < HV.z + HV.t * 75) return 1;
    for (auto& b : BURNTS) if (z > b.z0 && z < b.z1) return 2; return 0;
}
struct Patch { vec3 p; float r; };
static const float PATCHS = 26;
static bool firePatch(int k, Patch& o) {
    if (HV.kind != EV_FIRE || k < 0) return false; const float z = HV.z + 35 + k * PATCHS; if (z > HV.z1 - 15 || z > HV.z + HV.t * 75) return false;
    if (caveIn(z, 8)) return false; const float x = pathX(z) + (h01((int)z, k, 9093) - 0.5f) * 20; o.p = V(x, groundH(x, z), z); o.r = 1.7f + 1.3f * h01((int)z, k, 9094); return true;
}

// ---------------------------------------------------------------- starting and stopping
static void startEvent(int k) {
    HV = Happening(); HV.kind = k; HV.last = -1; g_evN++; const char* tip = "";
    switch (k) {
    case EV_AVAL: HV.dur = 24; HV.z = P.pos.z - 120; HV.sp = 40; tip = "DON'T STOP"; break;
    case EV_FIRE: HV.dur = 90; HV.z = P.pos.z + 150; HV.z1 = HV.z + T_FIRELEN; tip = "JUMP THE FLAMES"; break;
    case EV_METEOR: HV.dur = 18; tip = "STAY OUT OF THE RED RINGS"; break;
    case EV_STORM: HV.dur = 24; tip = "THEY CAN'T SEE EITHER"; break;
    case EV_QUAKE: HV.dur = 11; tip = HOLLOW ? "THE ROOF IS COMING DOWN" : "LOOK OUT FOR TREES AND BOULDERS"; break;
    case EV_VOLC: HV.dur = 38; HV.sp = 5.5f;   /* the first stream */ tip = "JUMP THE LAVA"; g_shake = tmax(g_shake, 1.8f); g_au.ui(S_BOOM, 0.8f, 0.45f); g_au.ui(S_RUMBLE, 1.0f, 0.5f); break; }
    snprintf(g_banner, sizeof g_banner, "%s", EV_NAME[k]); g_bannerT = 0; g_bannerCol = k == EV_FIRE || k == EV_VOLC ? V(1.0f, 0.5f, 0.12f) : k == EV_METEOR ? V(1.0f, 0.4f, 0.3f) : V(0.80f, 0.92f, 1.0f);
    popup(tip, g_bannerCol, 1); g_au.ui(S_SPECIAL, 0.6f, 0.5f); if (g_atWar) g_au.jungle.sting = true; LOG("event: %s at %.0f s", EV_NAME[k], g_playT);
}
static void endEvent(const char* name, int pts) {   // name 0: no prize
    if (name && !g_attract && !P.dead) goalCount("SURVIVED");
    if (HV.kind == EV_FIRE) { Burnt b = { HV.z, HV.z1 }; BURNTS.push_back(b); if (BURNTS.size() > 6) BURNTS.erase(BURNTS.begin()); }
    if (name && !P.dead) { event(name, pts, C_GOLD, 2); g_au.ui(S_BANK, 0.4f, 0.9f); }
    LOG("event over: %s, %s", EV_NAME[HV.kind], name ? name : "no prize"); HV = Happening(); HV.kind = -1; g_evT = T_EVGAP * MT.evGap * rnd(0.7f, 1.3f);
}
static void resetEvents() { HV = Happening(); HV.kind = -1; g_evT = 95 * MT.evGap; g_evN = 0; g_rareT = 42; g_rareN = 0; g_rareLast = -1; g_storm = g_smokeK = 0; METEORS.clear(); EMBERS.clear(); ROLLERS.clear(); BURNTS.clear(); WRECKS.clear(); }

// a tree near the run, down across it
static void wildFell(float z0, float z1, bool burning) {
    Tree best; bool got = false; const float z = rnd(z0, z1), x = pathX(z) + (rnd() < 0.5f ? -17.0f : 17.0f); float bd = 9;
    forTrees(x, z, 9, [&](const Tree& t) { const float d = hypotf(t.x - x, t.z - z); if (d < bd && t.h > 5 && (!burning || treeFire(t.id, t.z) == 1)) { bd = d; best = t; got = true; } });
    if (!got) return; fellTree(best, V(pathX(best.z) - best.x, 0, rnd(-4, 4)), false); auto it = g_felled.find(best.id); if (it != g_felled.end()) it->second.wild = true;
}

static void updateEvents(float dt) {
    if (g_attract) return; updateWrecks(dt); float storm = 0, smoke = 0; const float vz = tmax(P.vel.z, 0.0f), prog = runProg(); const bool live = !P.dead && g_state == ST_PLAY;
    if (HV.kind < 0) {
        bool boss = false; for (auto& e : EN) boss |= e.alive && isBoss(e.type);
        if (live && !boss && T_EVGAP > 0 && (HOLLOW ? deepIn(P.pos.z) : !caveIn(P.pos.z + 30, 40))) { g_evT -= dt; if (g_evT <= 0) { static int last = -1; int k = (int)((g_seed >> 4) + g_evN * 2) % EV_REG; if (g_evN >= EV_REG) do k = rand() % EV_REG; while (k == last); if (g_mtn && last != MT.ev && (!g_evN || rnd() < 0.6f)) k = MT.ev;   /* what this mountain is known for */ if (last != EV_VOLC && g_evN && rnd() < T_VOLCANO) k = EV_VOLC;   /* and once in a while, the volcano */ if (T_EVONLY > 0) k = (int)T_EVONLY - 1; if (HOLLOW) k = EV_QUAKE;   /* the only one that gets down there */ last = k; startEvent(k); } }
    }
    HV.t += dt; HV.cd -= dt; HV.snd -= dt; HV.hurtCd -= dt;
    const Site* cave = caveIn(P.pos.z);   // an ice cave is the one place it can't reach you: it goes over the top
    if (HV.kind == EV_AVAL && cave && live && !HV.caught && P.pos.z > cave->z - CAVEF + 8 && HV.z > cave->z - CAVEF - 14) { g_shake = tmax(g_shake, 1.4f); sfxAt(S_RUMBLE, P.pos + V(0, 12, 0), 1.6f, 45, 0.7f); for (int i = 0; i < 40; i++) part(P.pos + V(rnd(-8, 8), rnd(5, 8), rnd(-2, 22)), V(0, -2, P.vel.z * 0.4f), rnd(0.6f, 1.3f), rnd(0.04f, 0.10f), V(0.80f, 0.93f, 1.0f), 4); endEvent("SAFE UNDER THE ICE", 1500); }
    if (HV.kind == EV_AVAL) {   // it gains on you when you're well ahead, so you always hear it; from close in it's a fair race
        const float gap = P.pos.z - HV.z, base = T_AVALSPD + 4 * prog; const bool done = HV.t > HV.dur;
        const float want = HV.caught ? tmax(38.0f, vz + 14) : done ? 0.0f : gap > 45 ? tmax(base, vz + 6) : base; HV.sp += clampf(want - HV.sp, -12 * dt, 14 * dt); HV.z += HV.sp * dt;
        if (HV.snd <= 0) { HV.snd = 0.5f; vec3 a = V(pathX(HV.z), 0, HV.z); a.y = groundH(a.x, a.z); sfxAt(S_RUMBLE, a, done && !HV.caught ? 0.6f : 1.1f, 45, rnd(0.9f, 1.1f)); }
        if (!done) g_shake = tmax(g_shake, 0.55f * clampf(1.1f - gap / 80, 0, 1));
        if (HV.cd <= 0) { HV.cd = 0.1f; std::vector<Tree> down; const float zf = HV.z - 5; for (int s = -1; s <= 1; s++) forTrees(pathX(zf) + s * 26.0f, zf, 13, [&](const Tree& t) { if ((t.id & 7) == 0 && t.z < HV.z) down.push_back(t); }); for (auto& t : down) fellTree(t, V(0, 0, 1), false); }
        for (auto& e : EN) if (e.alive && !offGround(e.type) && e.pos.z < HV.z - 1) { const float dd = len(e.pos - P.pos); if (killEnemy(e, V(rnd(-.3f, .3f), 0.5f, 1), false, 9, 1.2f) && dd < 110) event("SWEPT AWAY", 90, C_CYAN); }
        if (gap < 60) for (int i = 0; i < 2; i++) { const float x = P.pos.x + rnd(-24, 24); part(V(x, groundH(x, HV.z) + rnd(0, 5), HV.z + rnd(-3, 2)), V(rnd(-3, 3), rnd(2, 8), HV.sp + rnd(2, 10)), rnd(0.5f, 1.1f), rnd(0.4f, 1.0f), V(0.95f, 0.97f, 1.0f), 1); }
        if (gap < 14 && gap > 0 && !HV.caught && live && !HV.close) { HV.close = true; event("BREATHING DOWN YOUR NECK", 300, C_CYAN); }
        if (gap < 0.5f && !HV.caught && !done && live && aboveSnow() < 9) { HV.caught = true; HV.end = 0; popup("THE AVALANCHE GOT YOU", C_RED, 2); hurtPlayer(T_AVALDMG, "COMBO BURIED"); stumble(1.4f, V(0, 0, 1)); g_white = 1; }
        if (HV.caught) { HV.end += dt; storm = HV.end < 2.2f ? 1.0f : 0.0f; g_shake = tmax(g_shake, 0.6f); snowPuff(P.pos + rndSphere() * 5 + V(0, 1, 3), V(0, 1, vz + 9), 1, 4, 0.6f); if (HV.end > 3.4f || P.dead) endEvent(0, 0); }
        else if (done && (HV.sp < 2 || HV.t > HV.dur + 5)) endEvent("OUTRAN THE AVALANCHE", 1500);
    } else if (HV.kind == EV_FIRE) {
        const float in = smooth(HV.z - 60, HV.z + 30, P.pos.z) * (1 - smooth(HV.z1 - 20, HV.z1 + 30, P.pos.z)); smoke = 0.15f + 0.45f * in;
        if (HV.snd <= 0) { HV.snd = 0.45f; const float z = clampf(P.pos.z + 5, HV.z, HV.z1); for (int s = -1; s <= 1; s += 2) { vec3 a = V(pathX(z) + 20.0f * s, 0, z); a.y = groundH(a.x, a.z) + 3; sfxAt(S_BLAZE, a, 0.65f, 18, rnd(0.85f, 1.15f)); } }
        if (in > 0.05f && HV.cd <= 0) { HV.cd = rnd(1.2f, 2.4f); wildFell(P.pos.z + vz * 1.1f, P.pos.z + vz * 1.1f + 45, true); }
        if (in > 0 && rnd() < 0.7f) { const float z = P.pos.z + rnd(5, 45), x = pathX(z) + rnd(-20, 20); part(V(x, groundH(x, z) + rnd(1, 9), z), V(rnd(-1, 3), rnd(1, 4), rnd(-1, 1)), rnd(1.0f, 2.2f), rnd(0.03f, 0.06f), V(1.5f, 0.7f, 0.15f), 3); }   // embers
        const int k0 = (int)floorf((P.pos.z - HV.z - 35) / PATCHS); for (int k = k0 - 1; k <= k0 + 1; k++) { Patch q; if (!firePatch(k, q) || !live) continue; const float dx = P.pos.x - q.p.x, dz = P.pos.z - q.p.z, up = aboveSnow();
            if (dx * dx + dz * dz < q.r * q.r && up < 1.2f && HV.hurtCd <= 0) { HV.hurtCd = 0.8f; HV.burned = true; popup("BURNT", V(1.0f, 0.5f, 0.12f), 2); hurtPlayer(T_FIREDMG, "COMBO COOKED"); g_au.ui(S_IGNITE, 0.7f); }
            if (dz > 0 && k > HV.last) { HV.last = k; if (fabsf(dx) < q.r + 0.7f && up >= 1.0f) { HV.hops++; event("FIRE JUMP", 120, V(1.0f, 0.6f, 0.15f)); } } }
        for (auto& e : EN) { if (!e.alive || e.burnT > 0 || offGround(e.type)) continue; const int k = (int)floorf((e.pos.z - HV.z - 35) / PATCHS + 0.5f); Patch q; if (firePatch(k, q) && len(flatv(e.pos - q.p)) < q.r && e.pos.y < q.p.y + 1.5f) { ignite(e); e.wild = true; } }
        if (P.pos.z > HV.z1 + 12) endEvent(HV.burned ? "OUT OF THE FIRE" : "NOT EVEN SINGED", HV.burned ? 700 : 1500); else if (HV.t > HV.dur) endEvent(0, 0);
    } else if (HV.kind == EV_METEOR) {
        if (HV.t > HV.dur) { if (METEORS.empty()) endEvent(HV.burned ? "SHOWER OVER" : "NOT A SCRATCH", HV.burned ? 500 : 1100); }
        else if (HV.cd <= 0 && HV.t > 1.0f && !caveIn(P.pos.z + vz * 2.1f, 24)) {
            HV.cd = T_METRATE * rnd(0.6f, 1.4f); Meteor m; m.T = 2.1f; m.t = 0; m.r = rnd(0.7f, 1.7f); const float z = P.pos.z + vz * m.T + rnd(-9, 18); vec3 to = V(pathX(z) + (P.pos.x - pathX(P.pos.z)) * 0.7f + rnd(-10, 10), 0, z);
            if (rnd() < 0.25f && !EN.empty()) { const Enemy& e = EN[rand() % EN.size()]; if (e.type != E_HELI && len(e.pos - P.pos) < 90) to = e.pos + flatv(e.vel) * m.T; }   // some of them have their eye on somebody else
            to.y = groundH(to.x, to.z); if (const Site* s = caveIn(to.z)) to.y = tmax(to.y, caveY(to.z) + caveRoof(clampf(to.x - pathX(to.z), -18, 18), caveW(*s, to.z), caveH(*s, to.z))); m.to = to; m.from = to + V(rnd(-50, 50), 150, rnd(60, 130)); METEORS.push_back(m); sfxAt(S_FALLING, to + V(0, 4, 0), 0.7f, 35, rnd(0.95f, 1.1f)); }
    } else if (HV.kind == EV_STORM) {
        storm = HV.t < HV.dur - 2 ? 1.0f : 0.0f; if (!P.ground && !P.dead) P.vel.x += 3.0f * sinf(HV.t * 0.6f) * dt; if (HV.t > HV.dur) endEvent("THROUGH THE WHITEOUT", 700);
    } else if (HV.kind == EV_QUAKE) {
        const float k = smooth(0, 1, HV.t) * (1 - smooth(HV.dur - 1.5f, HV.dur, HV.t)); g_shake = tmax(g_shake, 0.75f * k); if (HV.snd <= 0) { HV.snd = 0.5f; g_au.ui(S_RUMBLE, 0.8f * k + 0.05f, rnd(0.6f, 0.75f)); }
        if (HV.cd <= 0 && HV.t < HV.dur - 1.5f) { HV.cd = 0.42f; wildFell(P.pos.z + vz * 1.2f, P.pos.z + vz * 1.2f + 60, false); if (cave && HV.hops % 2 == 0) for (int q = 0; q < (HOLLOW ? 5 : 1); q++) { Hang h; if (hangAt(*cave, rand() % NICICLE, h) && fabsf(h.top.z - P.pos.z - (HOLLOW ? 45 : 0)) < 60) dropIcicle(h, 0.5f, false); }   // (in a cave it's the ceiling that comes down)
            if (++HV.hops % 3 == 0 && !caveIn(P.pos.z + vz * 2, 20)) {
            Roller r = {}; r.t = 0; r.r = rnd(0.9f, 1.7f); r.seed = (u32)rand() | 1u; const float T = rnd(1.7f, 2.6f), s = rnd() < 0.5f ? -1.0f : 1.0f, z = P.pos.z + vz * T + rnd(-3, 5), x0 = pathX(z) + 27 * s, x1 = P.pos.x - pathX(P.pos.z) + pathX(z) + rnd(-5, 5); r.v = V((x1 - x0) / T, 0, 2.5f); r.p = V(x0, 0, z - 2.5f * T); ROLLERS.push_back(r); } }
        if (HV.t > HV.dur) endEvent("STILL STANDING", 800);
    } else if (HV.kind == EV_VOLC) {
        const bool going = HV.t < HV.dur - 4; smoke = 0.13f; if (HV.t < 2.5f) g_shake = tmax(g_shake, 0.7f); if (HV.snd <= 0) { HV.snd = 0.6f; g_au.ui(S_RUMBLE, going ? 0.45f : 0.2f, rnd(0.45f, 0.6f)); if (going && rnd() < 0.18f) { g_au.ui(S_BOOM, 0.35f, rnd(0.35f, 0.5f)); g_shake = tmax(g_shake, 0.6f); } }
        const float zb = P.pos.z + vz * 2.8f; if (going && HV.cd <= 0 && HV.t > 2.2f && !caveIn(zb, 24)) {   // bombs, some of them with somebody else's name on
            HV.cd = T_BOMBRATE * rnd(0.6f, 1.4f); Bomb b; b.T = 2.8f; b.t = 0; b.r = rnd(0.45f, 1.0f); vec3 to = V(0, 0, zb + rnd(-10, 26)); to.x = pathX(to.z) + (P.pos.x - pathX(P.pos.z)) * 0.6f + rnd(-13, 13);
            if (rnd() < 0.25f && !EN.empty()) { const Enemy& e = EN[rand() % EN.size()]; if (e.type != E_HELI && len(e.pos - P.pos) < 90) to = e.pos + flatv(e.vel) * b.T; }
            to.y = groundH(to.x, to.z); b.to = to; b.from = to + V(-70 + rnd(-25, 25), 120, 330); if (!caveIn(to.z, 4)) { BOMBS.push_back(b); sfxAt(S_FALLING, to + V(0, 4, 0), 0.6f, 35, rnd(0.6f, 0.75f)); } }
        if (going && HV.t > HV.sp) { const float side = rnd() < 0.5f ? -1.0f : 1.0f; HV.sp = HV.t + (addFlow(P.pos.z + vz * 4.6f + 14, side) ? rnd(5.5f, 7.5f) : 0.7f); }   // and a stream down the side of the valley
        if (HV.t > HV.dur) endEvent(HV.burned ? "ERUPTION SURVIVED" : "NOT EVEN WARM", HV.burned ? 900 : 1800);
    }
    { const bool on = HV.kind == EV_VOLC && HV.t < HV.dur - 3; g_volcK += clampf((on ? 1.0f : 0.0f) - g_volcK, -0.12f * dt, 0.9f * dt); g_volcFlow += clampf((on ? 1.0f : 0.0f) - g_volcFlow, -0.012f * dt, 0.06f * dt); g_volcAsh += clampf((on ? 1.0f : 0.0f) - g_volcAsh, -0.02f * dt, 0.13f * dt); }   // the mountain on the horizon goes off at once and takes minutes to go dark again
    for (size_t i = 0; i < BOMBS.size();) {
        BOMBS[i].t += dt; if (BOMBS[i].t < BOMBS[i].T) { i++; continue; } const Bomb b = BOMBS[i]; BOMBS.erase(BOMBS.begin() + i); const float R = 3.4f + b.r, pd = len(P.pos - b.to); const Site& s = siteAt(b.to.z);
        if (blastAt(b.to + V(0, 0.4f, 0), R, T_LAVADMG * 1.2f, 9, "LAVA BOMBED", "HIT BY A LAVA BOMB")) { if (HV.kind == EV_VOLC) HV.burned = true; g_lavaCd = 0.9f; } else if (pd < R * 1.8f && live) event("LAVA BOMB DODGED", 120, C_CYAN);
        lavaSpit(b.to + V(0, 0.3f, 0), 24, 9); for (int i2 = 0; i2 < 7; i2++) part(b.to + rndSphere() * 0.8f, V(rnd(-1, 1), rnd(3, 6), rnd(-1, 1)), rnd(1.2f, 2.4f), rnd(0.5f, 1.0f), V(0.82f, 0.84f, 0.88f), 6);   // steam
        if (iceAt(b.to.x, b.to.z)) { Hole h = { b.to.x, b.to.z, 1.6f + b.r, 0.02f, s.k }; HOLES.push_back(h); } else if (!caveIn(b.to.z, 4) && !(s.kind == H_BRIDGE && fabsf(b.to.z - s.z) < GORGEW + 8) && !(s.kind == H_RAIL && fabsf(b.to.z - s.z) < 7)) addPool(b.to, 1.3f + 1.3f * b.r); }   // straight through a frozen lake; anywhere else it melts a pit
    // what's in the air, and what's rolling
    for (size_t i = 0; i < METEORS.size();) {
        METEORS[i].t += dt; if (METEORS[i].t < METEORS[i].T) { i++; continue; } const Meteor m = METEORS[i]; METEORS.erase(METEORS.begin() + i); const float R = 5.5f + m.r * 1.5f, pd = len(P.pos - m.to);
        if (blastAt(m.to + V(0, 0.4f, 0), R, T_METDMG, 9, "METEOR STRIKE", "HIT BY A METEOR")) HV.burned = true; else if (pd < R * 1.7f && live) event("METEOR DODGED", 120, C_CYAN);
        Ember b = { m.to + V(0, m.r * 0.3f, 0), m.r, 0, (u32)rand() | 1u }; EMBERS.push_back(b); if (EMBERS.size() > 30) EMBERS.erase(EMBERS.begin()); }
    for (size_t i = 0; i < EMBERS.size();) { EMBERS[i].t += dt; if (EMBERS[i].p.z < P.pos.z - 170) EMBERS.erase(EMBERS.begin() + i); else i++; }
    for (size_t i = 0; i < ROLLERS.size();) {
        Roller& r = ROLLERS[i]; r.t += dt; r.p = r.p + r.v * dt; r.p.y = groundH(r.p.x, r.p.z) + r.r * 0.85f; r.rot += dt * len(r.v) / r.r; if (rnd() < 0.4f) part(r.p - V(0, r.r * 0.7f, 0), r.v * 0.3f + V(0, 2.5f, 0) + rndSphere(), rnd(0.4f, 0.8f), rnd(0.2f, 0.45f), V(0.95f, 0.97f, 1.0f), 1);
        const float d = len(P.pos + V(0, 0.8f, 0) - r.p); if (!r.hit && live && P.crashT <= 0 && HV.hurtCd <= 0 && d < r.r + 0.5f) { r.hit = r.past = true; HV.hurtCd = 2.0f;   /* (time to get going again before the next one can have you) */ popup("ROCKED", C_RED, 2); hurtPlayer(T_QUAKEDMG, "COMBO CRUSHED"); stumble(1.0f, r.v); sfxAt(S_CRASH, r.p, 0.9f, 15, 0.6f); }
        if (!r.past && P.pos.z > r.p.z + 1) { r.past = true; if (d < 6 && live) event("BOULDER DODGED", 80, C_CYAN); }
        for (auto& e : EN) if (e.alive && !offGround(e.type) && e.hitT <= 0 && len(e.pos + V(0, 0.8f, 0) - r.p) < r.r + 0.6f * enScale(e.type)) { if (killEnemy(e, norm(r.v) + V(0, 0.4f, 0), false, 9, 1.2f)) event("FLATTENED BY A BOULDER", 160, V(0.8f, 0.7f, 0.5f)); else e.hitT = 1; }
        if (r.t > 6 || fabsf(r.p.x - pathX(r.p.z)) > 34) ROLLERS.erase(ROLLERS.begin() + i); else i++; }
    while (!BURNTS.empty() && BURNTS[0].z1 < P.pos.z - 400) BURNTS.erase(BURNTS.begin());
    storm = tmax(storm, 0.8f * tmin(1.0f, g_foeFog)); g_storm += clampf(storm - g_storm, -0.5f * dt, 0.6f * dt); if (HV.kind == EV_AVAL && HV.caught && storm > 0) g_storm = tmax(g_storm, 0.85f); g_smokeK += clampf(smoke - g_smokeK, -0.25f * dt, 0.35f * dt);
}
// one line for the HUD, and a bar (0..1, or -1 for none). True if there's one to show
static bool eventLine(char* b, int n, float& bar, bool& alarm) {
    bar = -1; alarm = false; if (HV.kind < 0) return false; const float left = tmax(0.0f, HV.dur - HV.t);
    switch (HV.kind) {
    case EV_AVAL: { const float g = tmax(0.0f, P.pos.z - HV.z); if (HV.caught) snprintf(b, n, "BURIED"); else snprintf(b, n, "AVALANCHE %dm BEHIND", (int)g); bar = clampf(1 - g / 120, 0, 1); alarm = g < 30; return true; }
    case EV_FIRE: if (P.pos.z < HV.z) snprintf(b, n, "WILDFIRE IN %dm", (int)(HV.z - P.pos.z)); else snprintf(b, n, "WILDFIRE %dm TO GO", (int)tmax(0.0f, HV.z1 - P.pos.z)); bar = clampf((P.pos.z - HV.z) / tmax(1.0f, HV.z1 - HV.z), 0, 1); return true;
    default: snprintf(b, n, "%s %ds", EV_NAME[HV.kind], (int)ceilf(left)); bar = clampf(left / tmax(1.0f, HV.dur), 0, 1); return true; }
}
