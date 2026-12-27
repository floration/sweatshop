// hazards.h - what the big things built into a mountain (mountains.h) do: bridges that fall in behind you, lake ice that breaks up where
// you've been, and trains. They're as bad for everybody else as they are for you, and what they kill gives no ammo (cause 9).
// Included by game.h after events.h; drawhaz.h draws it all.
#pragma once

// ---- the train: one at a time, timed so it's about to be in your way
struct Car { float off, len, top; int kind; };   // off: how far its front is behind the front of the train. kind 0 engine, 1 box, 2 flat, 3 tank
static struct TrainS { int k; float dir, x, v, snd, bell; int n; Car car[10]; bool horn, done, near_; float aim; } TRN = { -1 };
static const float TRAINHW = 1.6f;
static int g_hazTold = -1, g_deckOn = -1, g_iceTold = -1; static float g_iceX = 0, g_iceZ = 0, g_iceT = 0, g_iceCd = 0; static int g_gorgeFalls = 0, g_iceFalls = 0, g_trainHits = 0, g_gorgeJumps = 0, g_bridges = 0, g_trainPast = 0;
static void resetHazards() { TRN = TrainS(); TRN.k = -1; HOLES.clear(); g_brGone.clear(); g_brK = -1; g_hazTold = g_deckOn = g_iceTold = -1; g_iceCd = 0; g_gorgeFalls = g_iceFalls = g_trainHits = g_gorgeJumps = g_bridges = g_trainPast = 0; resetCave(); }

static float trainLen() { return TRN.n ? TRN.car[TRN.n - 1].off + TRN.car[TRN.n - 1].len : 0; }
static void startTrain(const Site& s, float eta) {
    TRN = TrainS(); TRN.k = s.k; TRN.dir = rand() & 1 ? 1.0f : -1.0f; TRN.v = T_TRAINSPD; TRN.n = 5 + rand() % 3; float o = 0;
    for (int i = 0; i < TRN.n; i++) { Car& c = TRN.car[i]; c.kind = i == 0 ? 0 : 1 + rand() % 3; if (i == 2) c.kind = 2; c.off = o; c.len = i ? 11.0f : 13.5f; c.top = c.kind == 0 ? 4.1f : c.kind == 1 ? 3.9f : c.kind == 2 ? 1.5f : 3.6f; o += c.len + 1.1f; }   // (there's always one flat car to hop over)
    TRN.x = -TRN.v * eta; TRN.aim = 99;
}
// the car standing at x along the track, if any
static const Car* carAt(const Site& s, float x, float pad) {
    if (TRN.k != s.k) return 0; const float u = TRN.x - (x - s.x) * TRN.dir; for (int i = 0; i < TRN.n; i++) if (u > TRN.car[i].off - pad && u < TRN.car[i].off + TRN.car[i].len + pad) return &TRN.car[i]; return 0;
}
static bool trainAhead(const vec3& p, float sp) { if (TRN.k < 0) return false; const Site& s = siteOf(TRN.k); const float d = s.z - p.z; if (s.kind != H_RAIL || d < sp * 0.5f || d > sp * 0.95f) return false; const float u = TRN.x + TRN.v * d / sp - (p.x - s.x) * TRN.dir; return u > -8 && u < trainLen() + 8; }
static void trainStep(float dt) {
    const Site& s0 = siteAt(P.pos.z); const Site& s = s0.kind == H_RAIL && P.pos.z < s0.z + 12 ? s0 : siteOf(s0.k + 1); const float vz = tmax(P.vel.z, 14.0f);
    if (s.kind == H_RAIL && TRN.k != s.k && s.z - P.pos.z < 230) { const float a = rnd(-2.6f, 1.7f); startTrain(s, (s.z - P.pos.z) / vz + a); TRN.aim = a; }
    if (TRN.k < 0) return; const Site& t = siteOf(TRN.k); if (t.kind != H_RAIL || t.z < P.pos.z - 320) { TRN.k = -1; return; }
    if (TRN.aim < 90 && TRN.x < -t.hw - 4 && P.pos.z < t.z - 5) { const float want = -TRN.v * ((t.z - P.pos.z) / vz + TRN.aim); TRN.x += clampf(want - TRN.x, -TRN.v * 0.9f * dt, 45 * dt); }   // still inside the mountain: it keeps its appointment with you
    TRN.x += TRN.v * dt; TRN.snd -= dt; TRN.bell -= dt; const float L = trainLen(); const vec3 eng = V(t.x + TRN.dir * (TRN.x - 5), t.ya + 2, t.z); const bool about = TRN.x > -TRN.v * 8 && TRN.x - L < t.hw + 10; const float d = len(V(clampf(P.pos.x, t.x - t.hw, t.x + t.hw), P.pos.y, t.z) - P.pos);
    if (about && TRN.bell <= 0 && d < 260) { TRN.bell = 0.42f; sfxAt(S_BELL, V(t.x, t.ya + 3, t.z), 0.6f, 40); }
    if (!TRN.horn && TRN.x > -TRN.v * 4.2f) { TRN.horn = true; sfxAt(S_HORN, eng, 1.5f, 90, rnd(0.95f, 1.05f)); if (!g_attract && P.pos.z < t.z && d < 200) popup("TRAIN!", C_RED, 2); }
    if (TRN.snd <= 0 && TRN.x > -t.hw - 30 && TRN.x - L < t.hw + 20) { TRN.snd = 0.17f; sfxAt(S_ENGINE, eng, 1.2f, 30, rnd(0.38f, 0.42f)); if (rnd() < 0.5f) sfxAt(S_CHOP, V(t.x + clampf(P.pos.x - t.x, -20, 20), t.ya, t.z), 0.5f, 18, rnd(1.0f, 1.15f)); if (d < 40) g_shake = tmax(g_shake, 0.35f); }
    if (TRN.x > -t.hw && TRN.x < t.hw + 5 && rnd() < 0.5f) part(eng + V(TRN.dir * 1.5f, 2.6f, 0), V(TRN.dir * TRN.v * 0.3f, 4, 0) + rndSphere(), rnd(1.0f, 2.0f), rnd(0.4f, 0.8f), V(0.22f, 0.21f, 0.21f), 6);
    if (TRN.x - L > t.hw + 12 && P.pos.z < t.z - 25) { const float q = (t.z - P.pos.z) / vz; if (q > 5) { startTrain(t, q + rnd(-2.0f, 1.5f)); TRN.k = t.k; } }   // you dawdled: there's another one coming
    // whoever is in the way
    for (auto& e : EN) { if (!e.alive || offGround(e.type) || fabsf(e.pos.z - t.z) > TRAINHW + 0.5f * enScale(e.type)) continue; const Car* c = carAt(t, e.pos.x, 0.5f); if (!c || e.pos.y > t.ya + c->top) continue;
        const bool near_ = len(e.pos - P.pos) < 120; if (inContest(e)) { e.pos.z = t.z + TRAINHW + 1.2f; e.pos.y = tmax(e.pos.y, groundH(e.pos.x, e.pos.z)) + 0.3f; e.vel = V(TRN.dir * 9, 0, 9); e.air = true; e.vy = 8; e.flipV = 7; e.spinV = 5; e.fallT = 2.2f; e.bail = false; e.nFlip = e.nSpin = 0; g_rivBails++; snowPuff(e.pos, e.vel, 30, 5, 0.3f); sfxAt(S_CRASH, e.pos, 0.9f, 18); if (near_ && !g_attract) { char b[64]; snprintf(b, sizeof b, "%s MET THE TRAIN", RIVALD[e.who].name); popup(b, C_RIVAL); } continue; }
        if (isBoss(e.type)) { if (e.hitT <= 0) { e.hitT = 1; e.hp -= 25; e.flinch = 1; if (e.hp <= 0) killEnemy(e, V(TRN.dir, 0.4f, 0), false, 9, 1.6f); } } else if (killEnemy(e, V(TRN.dir, 0.4f, 0), false, 9, 1.6f) && near_) event("HIT BY THE TRAIN", 200, V(1.0f, 0.7f, 0.3f)); }
    for (size_t i = 0; i < ROCKETS.size(); i++) { Rocket& r = ROCKETS[i]; if (fabsf(r.p.z - t.z) < TRAINHW + 0.6f && carAt(t, r.p.x, 0) && r.p.y < t.ya + 4) r.life = 0; }
    if (P.dead || P.crashT > 0) return; const Car* c = carAt(t, P.pos.x, 0.35f); const float dz = P.pos.z - t.z;
    if (c && fabsf(dz) < TRAINHW + 0.4f) {
        const float top = t.ya + c->top; if (P.pos.y > top + 0.9f) { if (!TRN.near_ && dz > -0.5f) { TRN.near_ = true; g_trainPast++; special("TRAIN JUMP", 1200, 2, C_CYAN); } }
        else if (P.pos.y > top - 0.9f) { P.ground = false; P.vel.y = tmax(P.vel.y, 6.5f); P.pos.y = top + 0.05f; if (!TRN.near_) { TRN.near_ = true; g_trainPast++; special("OFF THE ROOF", 1500, 2, C_CYAN); } sfxAt(S_CHOP, P.pos, 0.9f, 15, 0.8f); }
        else { TRN.near_ = true; g_trainHits++; P.pos.z = t.z + (dz < -0.8f && P.vel.z < 9 ? -TRAINHW - 0.9f : TRAINHW + 0.9f); P.grind = false; P.ground = false; P.airT = 0; P.pos.y = tmax(P.pos.y, groundH(P.pos.x, P.pos.z)) + 0.6f; const float s = P.pos.z > t.z ? 1.0f : -0.5f; crash("HIT BY A TRAIN", T_TRAINDMG * DF.dmg); P.vel = V(TRN.dir * 11, 6, 9 * s); g_shake = tmax(g_shake, 1.8f); sfxAt(S_BOOM, P.pos, 0.6f, 20, 1.3f); }
    } else if (!TRN.near_ && dz > 0.5f && dz < 6) { TRN.near_ = true; const float u = TRN.x - (P.pos.x - t.x) * TRN.dir; if (u > -26 && u < L + 7 && !g_attract) { g_trainPast++; event(u < 0 ? "BEAT THE TRAIN" : "BEHIND THE LAST CAR", u < 0 ? (u > -10 ? 900 : 500) : 250, C_CYAN, 2); } }
}

// ---- the gorge
static bool gorgeRescue() {   // over the edge: it hurts, and you're back on your feet on the far side
    if (!inGorge(P.pos.x, P.pos.y, P.pos.z) || P.pos.y > landH(P.pos.x, P.pos.z) - 5) return false; const Site& s = siteAt(P.pos.z); g_gorgeFalls++;
    if (P.dead) return false; P.grind = false; const bool was = P.crashT > 0; popup("INTO THE GORGE", C_RED, 2); hurtPlayer(T_GORGEDMG, "COMBO LOST BELOW"); g_white = 1; g_shake = tmax(g_shake, 1.2f); (void)was; if (P.dead) return true;
    const float z = s.z + GORGEW + 9; P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); const float yaw = atan2f(pathX(z + 12) - P.pos.x, 12); P.heading = yaw; P.vel = V(sinf(yaw), 0, cosf(yaw)) * 15.0f; P.ground = true; P.airT = 0; P.flip = P.flipV = P.roll = 0; P.crashT = 0; P.stomp = P.rocketJ = false; P.residYaw = P.residPitch = P.residRoll = 0; P.lookYaw = 0; P.lastZ = z; P.trkOn = false; return true;
}
static void bridgeStep(float dt) {
    const Site& s = siteAt(P.pos.z); float y; const bool on = P.ground && s.kind == H_BRIDGE && fabsf(P.pos.z - s.z) < GORGEW + 2.5f && deckAt(P.pos.x, P.pos.z, y);
    if (on) { g_deckOn = s.k; if (g_brK != s.k && !brGone(s.k)) { if (g_brK >= 0) g_brGone.push_back(g_brK); g_brK = s.k; g_brFront = P.pos.z - 9 * GM.icefuse; if (!g_attract) popup("IT'S COMING DOWN! GO!", C_RED, 2); sfxAt(S_TREE, P.pos, 1.0f, 20, 0.5f); sfxAt(S_CHOP, P.pos, 0.9f, 20, 0.6f); } }
    if (g_brK >= 0) {
        const Site& b = siteOf(g_brK); const float z0 = b.z - GORGEW - 3, z1 = b.z + GORGEW + 3, was = g_brFront; g_brFront += T_BRIDGESPD / GM.icefuse * dt;
        for (int i = (int)ceilf(was / 0.8f); i <= (int)floorf(g_brFront / 0.8f); i++) { const float z = i * 0.8f; if (z < z0 || z > z1) continue; const vec3 at = V(deckX(b, z), deckY(b, z), z);   // plank by plank
            for (int q = -1; q <= 1; q++) addGib(at + V(q * 2.9f, 0, 0), V(rnd(-2, 2), rnd(-1, 2.5f), rnd(-1, 2)), V(1.4f, 0.06f, 0.30f), V(0.42f, 0.30f, 0.20f) * rnd(0.8f, 1.2f), 5, 0); if (i % 3 == 0) sfxAt(S_TREE, at, 0.8f, 18, rnd(0.7f, 1.3f)); if (i % 4 == 0) snowPuff(at, V(0, 1, 0), 8, 3); }
        if (P.ground && !P.dead && P.pos.z > z0 && P.pos.z < z1 && fabsf(P.pos.x - deckX(b, P.pos.z)) < DECKW + 1) g_shake = tmax(g_shake, 0.45f);
        if (g_brFront > z1 + 1) { g_brGone.push_back(g_brK); if (g_brGone.size() > 24) g_brGone.erase(g_brGone.begin()); g_brK = -1; }
    }
    // out the other side
    static float lastZ = 0; const float z = P.pos.z; if (s.kind == H_BRIDGE && !P.dead) { const float out = s.z + GORGEW + 3.5f; if (lastZ < out && z >= out && z - lastZ < 3 && P.crashT <= 0) { if (g_deckOn == s.k) { g_bridges++; event("OFF THE BRIDGE IN TIME", 400, C_CYAN, 2); } else if (fabsf(P.pos.x - s.x) < 60 && gorgeCut(s, P.pos.x, s.z) > 20) { g_gorgeJumps++; special("GORGE JUMP", 1400, 2, C_CYAN); } } } lastZ = z;
}

// ---- the lake
static void iceHoleFx(float x, float z, float r) { const float y = groundH(x, z); for (int i = 0; i < 9; i++) addGib(V(x + rnd(-r, r) * 0.7f, y + 0.1f, z + rnd(-r, r) * 0.7f), V(rnd(-2, 2), rnd(1, 4), rnd(-2, 2)), V(rnd(0.2f, 0.5f), 0.07f, rnd(0.2f, 0.5f)), V(0.62f, 0.82f, 0.90f), 5, 0); for (int i = 0; i < 14; i++) part(V(x + rnd(-r, r) * 0.6f, y + 0.1f, z + rnd(-r, r) * 0.6f), V(rnd(-2, 2), rnd(3, 7), rnd(-2, 2)), rnd(0.5f, 0.9f), rnd(0.06f, 0.16f), V(0.65f, 0.80f, 0.90f), 4); }
static bool holeAt(float x, float z) {
    for (auto& h : HOLES) if (h.t < 0 && (x - h.x) * (x - h.x) + (z - h.z) * (z - h.z) < h.r * h.r * 0.72f) return true;
    const Site& s = siteAt(z); if (s.kind != H_LAKE) return false; for (int i = 0; i < LHOLES; i++) { const Hole h = lakeHole(s, i); if ((x - h.x) * (x - h.x) + (z - h.z) * (z - h.z) < h.r * h.r * 0.72f) return true; } return false;
}
static void iceStep(float dt) {
    g_iceCd -= dt; g_iceT += dt; const Site& s = siteAt(P.pos.z);
    for (size_t i = 0; i < HOLES.size();) { Hole& h = HOLES[i]; const bool was = h.t >= 0; h.t -= dt; if (was && h.t < 0) { iceHoleFx(h.x, h.z, h.r); sfxAt(S_ICE, V(h.x, groundH(h.x, h.z), h.z), 0.6f, 16, rnd(0.6f, 0.8f)); } if (h.z < P.pos.z - 260) HOLES.erase(HOLES.begin() + i); else i++; }
    if (s.kind != H_LAKE) return;
    for (auto& e : EN) if (e.alive && !e.air && !isBoss(e.type) && !offGround(e.type) && e.type != E_GROOM && e.type != F_SKATER && e.type != F_FISHER && iceAt(e.pos.x, e.pos.z) && holeAt(e.pos.x, e.pos.z)) { if (e.type == E_RIVAL) { if (e.fallT <= 0) { iceHoleFx(e.pos.x, e.pos.z, 1.5f); e.fallT = 1.6f; g_rivBails++; if (!g_attract && len(e.pos - P.pos) < 110) { char b[64]; snprintf(b, sizeof b, "%s FOUND THE THIN ICE", RIVALD[e.who].name); popup(b, C_RIVAL); } } continue; }
        iceHoleFx(e.pos.x, e.pos.z, 1.5f); if (killEnemy(e, V(0, 1, 0), false, 9, 0.6f) && len(e.pos - P.pos) < 110) event("THROUGH THE ICE", 180, C_CYAN); }
    if (!iceAt(P.pos.x, P.pos.z) || !P.ground || P.dead) return;
    // it gives a moment after you've crossed it: keep moving and it's always behind you
    const float dx = P.pos.x - g_iceX, dz = P.pos.z - g_iceZ, d2 = dx * dx + dz * dz; if (d2 > 49 || g_iceT > 0.9f) { if (g_iceTold != s.k) g_iceTold = s.k; g_iceX = P.pos.x; g_iceZ = P.pos.z; g_iceT = 0; Hole h = { P.pos.x, P.pos.z, rnd(1.7f, 2.6f), T_ICEFUSE * GM.icefuse, s.k }; HOLES.push_back(h); if (HOLES.size() > 60) HOLES.erase(HOLES.begin()); sfxAt(S_ICE, P.pos, 0.35f, 12, rnd(0.9f, 1.4f)); }
    if (g_iceCd <= 0 && P.crashT <= 0 && holeAt(P.pos.x, P.pos.z)) { g_iceCd = 1.2f; g_iceFalls++; popup("THROUGH THE ICE", C_RED, 2); iceHoleFx(P.pos.x, P.pos.z, 1.5f); hurtPlayer(T_ICEDMG, "COMBO FROZEN"); sfxAt(S_ICE, P.pos, 1.0f, 15, 0.6f); if (P.dead) return; vec3 f = V(sinf(P.heading), 0, cosf(P.heading)); P.vel = f * tmax(9.0f, len(P.vel) * 0.45f) + V(0, 5.5f, 0); P.pos.y += 0.1f; P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; }
}
static void updateHazards(float dt) { trainStep(dt); bridgeStep(dt); iceStep(dt); caveStep(dt); lavaStep(dt); }
// what's coming up, for the HUD
static bool hazardLine(char* b, int n, bool& alarm) {
    alarm = false; const Site& a = siteAt(P.pos.z);
    if (HOLLOW) { const Site& t = siteOf(a.k + (a.kind && P.pos.z > a.ca ? 1 : a.kind ? 0 : 1)); const float d = t.ca - P.pos.z; if (d > (t.ja ? 90 : 190)) return false; snprintf(b, n, "%s %dm", t.ja ? chName(t) : "INTO THE GLACIER", (int)d); return true; }
    const Site& s = a.kind && P.pos.z < a.z + (a.kind == H_LAKE ? LAKEF : a.kind == H_CAVE ? CAVEF : 6) ? a : siteOf(a.k + 1); if (!s.kind) return false; const float d = s.z - P.pos.z - (s.kind == H_LAKE ? LAKEF : s.kind == H_BRIDGE ? GORGEW : s.kind == H_CAVE ? CAVEF : 0); if (d > 190) return false;
    if (s.kind == H_CAVE) { const char* c = s.lava ? "LAVA CAVE" : "ICE CAVE"; if (d > 0) snprintf(b, n, "%s %dm", c, (int)d); else snprintf(b, n, "%s - %dm TO DAYLIGHT", c, (int)(d + 2 * CAVEF)); return true; }
    if (s.kind == H_BRIDGE) { if (d > 0) snprintf(b, n, "ROTTEN BRIDGE %dm", (int)d); else { snprintf(b, n, "GO!"); alarm = true; } return true; }
    if (s.kind == H_LAKE) { if (d > 0) snprintf(b, n, "FROZEN LAKE %dm", (int)d); else snprintf(b, n, "THIN ICE - KEEP MOVING"); return true; }
    const bool train = TRN.k == s.k && TRN.x > -TRN.v * 8 && TRN.x - trainLen() < s.hw; snprintf(b, n, train ? "TRAIN! CROSSING %dm" : "RAILWAY CROSSING %dm", (int)tmax(0.0f, d)); alarm = train; return true;
}
