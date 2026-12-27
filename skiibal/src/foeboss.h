// foeboss.h - the nine new bosses, one move at a time. They share foeai.h's way of getting about, and every one of them has something
// about it you have to work out: a leg, a wing, an eye, a sack, or that shooting isn't the answer. Included by game.h after foeai.h.
#pragma once

static long long g_champAt = 0;   // your style points when the old champion last looked
// just made: whatever it needs besides its health
static void bossInit(size_t i) {
    Enemy& e = EN[i]; const float hp = e.maxHp; e.st = 0; e.ta = e.tb = 0; e.throwT = 2.4f;
    switch (e.type) {
    case F_LIFTOP: for (float& l : e.lg) l = hp * 0.16f; e.throwT = 3; break;
    case F_DRAGON: e.lg[0] = e.lg[1] = hp * 0.26f; e.pos.y += 40; break;
    case F_FACE: e.lg[0] = e.lg[1] = hp * 0.5f; e.st = 0; break;
    case F_WORM: e.tb = 2.0f; break;
    case F_PLOW: e.fwd = 34; break;
    case F_CHAMP: e.lg[0] = 0; e.tb = 5; e.spot.x = (float)(g_style & 0xffffff); break;
    case F_TWIN: { Enemy b = e; b.id = g_enemyId++; b.link = e.id; b.cur = 1; b.pos = b.pos + V(4, 0, 6); b.pos.y = groundH(b.pos.x, b.pos.z); e.link = b.id; e.st = 1; e.tb = 5; b.st = 0; EN.push_back(b); break; } }
}
static vec3 bossPos(const Enemy& e, float amp, float fwd, float sway, float rate = 0.45f) { return lane(amp * sinf(e.wob * rate), fwd + sway * sinf(e.wob * 0.3f)); }
static bool bossTurn(Enemy& e, float dt) { if (!g_foeWar || e.mode || e.windT > 0) return false; e.throwT -= dt * DF.throwR; return e.throwT <= 0; }   // his next move is due
static void snowTrail(const Enemy& e, float w, int n) { const FootRig g = rareRig(e); for (int i = 0; i < n; i++) part(rigAt(g, rnd(-w, w), 0.3f, -1), e.vel * 0.4f + V(rnd(-2, 2), rnd(1, 5), 0), rnd(0.4f, 0.8f), rnd(0.2f, 0.45f), V(0.95f, 0.97f, 1), 1); }

static bool foeBossStep(Enemy& e, float dt) {
    const bool live = foeLive() && !g_attract; const vec3 to = P.pos - e.pos; const float dP = len(flatv(to)), ps = len(flatv(P.vel)), gap = e.pos.z - P.pos.z, cap = tmin(74 * T_ENSPEED, ps + T_ENCATCH + 10); e.ta += dt; const bool el = e.elite;
    switch (e.type) {
    // ---- Santa: ahead of you in the sleigh, and everything he brings is ticking
    case F_SANTA: {
        if (e.mode) foeRam(e, dt, 2.9f, T_BOSSRAM * 0.9f, "SLEIGHED", "DODGED THE SLEIGH", 400, 1.4f);
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { e.an.fol = 0.4f;
            if (e.cur == 0) { const float fuse = 2.3f; const vec3 from = e.pos + V(0, 5.0f, 0); vec3 at = P.pos + flatv(P.vel) * fuse * 0.97f + g_pr * ((e.volley - 3) * 3.6f); at.y = groundH(at.x, at.z); Prop& p = addProp(PR_PRESENT, from, (at - from) * (1 / 1.3f) + V(0, 0.5f * GRAV * 1.3f, 0), 0.4f, fuse, e.id); p.n = rand() % 4; sfxAt(S_THROW, from, 1.0f, 30, 0.9f); }
            else foeShot(e, (e.volley - 5) * 2.6f, 0, 5, T_BOSSDMG * 0.6f);
            if (--e.volley > 0) e.windT = e.cur == 0 ? 0.16f : 0.09f; else e.throwT = rnd(1.6f, 2.4f); } }
        else if (bossTurn(e, dt) && dP < 90) { const int a = e.atk++ % (el ? 4 : 3); e.cur = 0;
            if (a == 0) { e.windT = 0.7f; e.volley = 5; } else if (a == 1) { e.mode = 1; e.modeT = 1.0f * DF.tell; sfxAt(S_BELL, e.pos, 1.3f, 50, 1.3f); if (!g_attract) popup("HERE COMES THE SLEIGH", C_FOE, 1); }
            else if (a == 2 && foeCount(F_ELF) < 4) { for (int i = 0; i < 2 + (el ? 1 : 0); i++) callIn(F_ELF, e.pos + g_pr * ((i - 0.5f) * 5.0f) - g_pf * 4.0f, 0, 0); e.throwT = 2; if (!g_attract) popup("HE SENDS IN THE ELVES", C_FOE, 1); } else { e.cur = 1; e.windT = 0.8f; e.volley = 9; } }
        if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, bossPos(e, 11, 25, 8)), e.mode == 2 ? ps + T_RAMSPD + 4 : cap, e.mode == 2 ? 2.4f : 1.6f, MV_SMASH)) return true;
        if (e.sndT <= 0) { e.sndT = 0.28f; sfxAt(S_BELL, e.pos + V(0, 1, 0), 0.35f, 25, 2.4f); } e.sndT -= dt; break; }
    // ---- Krampus: on foot, with a chain
    case F_KRAMPUS: {
        if (e.mode == 5) { if (rnd() < 0.7f) part(e.pos + V(0, 4.4f, 0) + rndSphere(), e.vel + rndSphere() * 3, 0.25f, 0.05f, V(1.4f, 0.8f, 0.3f), 3); foeWhip(e, dt, 15, T_BOSSDMG * 1.2f, "CHAINED", "OVER THE CHAIN"); if (e.mode == 0) { if (el && e.volley-- > 0) { e.mode = 5; e.modeT = 0.75f; if (!g_attract) popup("AGAIN!", C_CYAN, 2); } else e.throwT = rnd(1.8f, 2.6f); } }
        else if (e.mode) foeRam(e, dt, 2.6f, T_BOSSRAM, "KRAMPUS GOT YOU", "DODGED KRAMPUS", 400, 1.4f);
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - (el ? 5 : 3.5f)) * 2.6f, 0, 5, T_BOSSDMG * 0.7f); if (--e.volley > 0) e.windT = 0.13f; else e.throwT = rnd(1.4f, 2.2f); } }
        else if (bossTurn(e, dt)) { const int a = e.atk % 3; if (a == 0 && dP < 90) { e.atk++; e.windT = 0.8f; e.volley = el ? 9 : 6; } else if (a == 1 && dP < 15) { e.atk++; e.mode = 5; e.modeT = 0.95f * DF.tell; e.volley = 1; sfxAt(S_SWING, e.pos + V(0, 3, 0), 1.2f, 40, 0.35f); if (!g_attract) popup("JUMP!", C_CYAN, 2); } else if (a == 2 && dP < 90) { e.atk++; e.mode = 1; e.modeT = 0.9f * DF.tell; sfxAt(S_GROWL, e.pos + V(0, 3, 0), 1.4f, 60, 0.5f); } }
        const float near_ = e.atk % 3 == 1 && g_foeWar && e.throwT < 1 ? 8.0f : e.mode == 5 ? 7.0f : 24.0f; if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, bossPos(e, near_ < 20 ? 5.0f : 11.0f, near_, near_ < 20 ? 1.0f : 9.0f)), e.mode == 2 ? ps + T_RAMSPD + 4 : cap, e.mode == 2 ? 2.6f : 1.7f, MV_SMASH)) return true; break; }
    // ---- the worm: under the run, and then through it
    case F_WORM: {
        if (e.st == 0) { vec3 at = P.pos + g_pf * 34.0f + g_pr * (9 * sinf(e.wob * 0.8f)); at.y = groundH(at.x, at.z); e.vel = (at - e.pos) * 1.6f + flatv(P.vel); e.pos = e.pos + e.vel * dt; e.pos.y = groundH(e.pos.x, e.pos.z); snowTrail(e, 1.2f, 2); if (rnd() < 0.05f) sfxAt(S_RUMBLE, e.pos, 0.7f, 30, 1.3f); if (g_foeWar) e.tb -= dt; else e.tb = tmax(e.tb, 1.0f);
            const float tell = 1.0f * DF.tell, z = P.pos.z + tmax(12.0f, P.vel.z) * (tell + 1.5f) + 9; if (e.tb <= 0 && !siteBusy(z, 10) && !caveIn(z, 25)) { const float s = (e.atk++ & 1) ? 1.0f : -1.0f; e.v2 = laneAt(z - 3, -8.5f * s); e.spot = laneAt(z + 3, 8.5f * s); e.st = 1; e.ta = 0; sfxAt(S_RUMBLE, e.v2, 1.4f, 60, 0.8f); if (!g_attract) popup("IT'S COMING UP", C_RED, 1); } break; }
        if (e.st == 1) { e.pos = e.v2; e.vel = V(0, 0, 0); g_shake = tmax(g_shake, 0.35f); for (int i = 0; i < 3; i++) { const vec3 q = (i & 1 ? e.spot : e.v2) + V(rnd(-1.8f, 1.8f), 0.1f, rnd(-1.8f, 1.8f)); part(q, V(0, rnd(3, 8), 0), rnd(0.4f, 0.7f), rnd(0.2f, 0.5f), V(0.95f, 0.97f, 1), 1); } if (e.ta > 1.0f * DF.tell) { e.st = 2; e.ta = 0; e.told = false; addProp(PR_HOLE, e.v2, V(0, 0, 0), 2.3f, 30, e.id); addProp(PR_HOLE, e.spot, V(0, 0, 0), 2.3f, 30, e.id); snowPuff(e.v2, V(0, 9, 0), 110, 9, 0.7f); sfxAt(S_GROWL, e.v2, 1.6f, 90, 0.38f); sfxAt(S_CRASH, e.v2, 1.2f, 60, 0.5f); g_shake = tmax(g_shake, 1.2f); } break; }
        vec3 h; if (wormAt(e, 0, h)) { e.pos = h; } else e.pos = e.spot; e.vel = (e.spot - e.v2) * (1 / WORMT); e.heading = atan2f(e.vel.x, e.vel.z);
        for (int i = 0; i < WORMN; i++) { vec3 q; if (!wormAt(e, i, q)) continue; if (rnd() < 0.10f) part(q + rndSphere(), rndSphere() * 2, 0.6f, 0.25f, V(0.95f, 0.97f, 1), 1); if (live && !e.told && len(P.pos + V(0, 1, 0) - q) < 1.75f) { e.told = true; foeHit(T_BOSSRAM * 0.75f, "HIT BY THE WORM", 1.3f, P.pos - q); } }
        if (e.ta > WORMT * 0.45f && e.ta - dt <= WORMT * 0.45f && g_foeWar) for (int i = -1; i <= 1; i++) foeShot(e, i * 3.2f, 0, 4, T_BOSSDMG * 0.7f);
        if (e.ta > WORMT + WORMN * WORMLAG) { if (!e.told && live && gap < 25) event("UNDER THE WORM", 350, C_CYAN); e.st = 0; e.pos = e.spot; e.tb = el && (e.atk & 1) ? 0.25f : rnd(1.4f, 2.4f); } break; }
    // ---- the lift operator: up on four legs, till three of them are gone
    case F_LIFTOP: {
        int legs = 0; for (float l : e.lg) legs += l > 0; if (legs <= 1 && e.st != 2) { e.st = 2; e.ta = 0; e.mode = 0; e.windT = 0; for (float& l : e.lg) l = 0; sfxAt(S_CRASH, e.pos + V(0, 5, 0), 1.6f, 90, 0.4f); g_shake = tmax(g_shake, 1.4f); if (!g_attract) special("DOWN HE COMES", 900, 1, C_GOLD); }
        if (e.st == 2) { snowTrail(e, 4, 2); if (e.ta > 0.8f && e.ta - dt <= 0.8f) { snowPuff(e.pos, V(0, 4, 0), 120, 10, 0.7f); sfxAt(S_BOOM, e.pos, 1.0f, 70, 0.6f); } }
        if (e.mode == 5) { if (rnd() < 0.6f) part(e.pos + V(rnd(-3, 3), 8, 0), V(0, -4, 0) + e.vel, 0.3f, 0.06f, V(1.5f, 1.2f, 0.5f), 3); foeWhip(e, dt, 26, T_BOSSDMG * 1.1f, "CABLE WHIPPED", "OVER THE CABLE"); if (e.mode == 0) e.throwT = rnd(1.8f, 2.6f); }
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - (el ? 2.5f : 2.0f)) * 5.0f, 2, 2, T_BOSSDMG * 1.3f); if (--e.volley > 0) e.windT = 0.35f; else e.throwT = rnd(1.4f, 2.2f); } }
        else if (bossTurn(e, dt) && dP < 100) { if (e.atk++ % 2 == 0 || dP > 25) { e.windT = 0.8f; e.volley = el ? 4 : 3; } else { e.mode = 5; e.modeT = 1.0f * DF.tell; sfxAt(S_SWING, e.pos + V(0, 5, 0), 1.3f, 50, 0.3f); if (!g_attract) popup("JUMP!", C_CYAN, 2); } }
        if (!foeMove(e, dt, packTo(e, bossPos(e, e.st == 2 ? 6.0f : 7.0f, e.st == 2 ? 16.0f : 23.0f, 5)), cap, 1.5f, MV_NOTREE | MV_NOSEP | MV_NOHEAD)) return true; e.air = false; e.pos.y = groundH(e.pos.x, e.pos.z); foeFace(e, yawTo(e.pos, P.pos), 1.6f, dt);
        if (e.st != 2) for (int i = 0; i < 4; i++) { const float ph = e.an.gait * 0.5f + (((i & 1) ^ (i >> 1)) ? PI : 0.0f); if (sinf(ph) > 0.95f && e.sndT <= 0) { e.sndT = 0.25f; sfxAt(S_LAND, e.pos, 1.0f, 45, 0.4f); g_shake = tmax(g_shake, 0.12f); } } e.sndT -= dt; break; }
    // ---- the twins: one health bar, and only the one that glows can lose any of it
    case F_TWIN: { Enemy* o = foeById(e.link); if (!o) { e.alive = false; break; } e.hp = o->hp = tmin(e.hp, o->hp);
        if (e.cur == 0) { e.tb -= dt; if (e.tb <= 0) { e.tb = el ? 3.2f : 4.6f; e.st ^= 1; o->st = !e.st; const Enemy& g = e.st ? e : *o; for (int i = 0; i < 20; i++) part(g.pos + V(0, 1.3f, 0), g.vel + rndSphere() * 5, 0.4f, 0.06f, V(1.8f, 1.2f, 0.3f), 3); sfxAt(S_BELL, g.pos, 1.0f, 40, 1.8f); } }
        if (e.mode) foeRam(e, dt, 1.8f, T_BOSSRAM * 0.7f, "SLALOMED", "DODGED THE TWIN", 300, 1.0f);
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - 2.5f) * 2.8f, 0, 7, T_BOSSDMG * 0.8f); if (--e.volley > 0) e.windT = 0.14f; else e.throwT = rnd(1.8f, 2.8f); } }
        else if (bossTurn(e, dt) && dP < 85) { if ((e.atk++ + e.cur) % 3 == 1) { e.mode = 1; e.modeT = 0.8f * DF.tell; } else { e.windT = 0.7f; e.volley = 4; } }
        const float w = 9.5f * sinf(e.cur ? o->wob * 1.5f + PI : e.wob * 1.5f); if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, lane(w, 19 + (e.cur ? 4.0f : 0.0f) + 4 * sinf(e.wob * 0.3f)), 1.5f), e.mode == 2 ? ps + T_RAMSPD : cap, e.mode == 2 ? 2.4f : 2.2f, MV_SMASH | MV_NOSEP)) return true; if (e.st && rnd() < 0.5f) part(e.pos + V(rnd(-.4f, .4f), rnd(0.4f, 2.2f), 0), e.vel * 0.8f, 0.4f, 0.05f, V(1.8f, 1.2f, 0.3f), 3); break; }
    // ---- the dragon: in the air till it has no wings, and then it's a very big thing on a slope
    case F_DRAGON: {
        if (e.st != 2 && e.lg[0] <= 0 && e.lg[1] <= 0) { e.st = 2; e.ta = 0; e.mode = 0; e.windT = 0; sfxAt(S_GROWL, e.pos, 1.8f, 120, 0.35f); if (!g_attract) special("DRAGON GROUNDED", 1200, 1, C_GOLD); }
        if (e.st == 3) {   // breathing: a strip of the run turns to glass
            if (e.ta > 0.7f) { const vec3 m = rigAt(rareRig(e), 0, 1.0f, 3.8f), at = laneAt(P.pos.z + ps * 0.55f + 5, clampf(e.spot.x + 3.5f * sinf(e.ta * 2.2f), -10, 10)), d = norm(at - m); for (int i = 0; i < 4; i++) part(m, e.vel * 0.8f + d * rnd(24, 34) + rndSphere() * 2.5f, rnd(0.4f, 0.8f), rnd(0.2f, 0.5f), V(0.65f, 0.95f, 1.3f), 2);
                e.tb -= dt; if (e.tb <= 0) { e.tb = 0.09f; addProp(PR_ICE, at, V(0, 0, 0), 2.6f, 14, e.id); for (int i = 0; i < 6; i++) part(at + rndSphere(), V(0, 3, 0) + rndSphere() * 3, 0.5f, 0.06f, V(0.7f, 0.95f, 1.2f), 4); if (fmodf(e.ta, 0.4f) < 0.1f) sfxAt(S_ICE, at, 0.8f, 25, 0.8f); } if (live && e.hitT <= 0 && len(flatv(P.pos + flatv(P.vel) * 0.1f - at)) < 2.0f && P.ground) { e.hitT = 0.8f; foeHit(T_BOSSDMG * 0.8f, "FROST BREATH", 0.4f, to); } if (e.hitT <= 0 && live) { const float x = P.pos.x - pathX(P.pos.z); e.spot.x += clampf(x - e.spot.x, -4 * dt, 4 * dt); } }
            if (e.ta > 2.6f || g_storm > 2) { e.st = 0; e.throwT = rnd(1.4f, 2.2f); } }
        else if (e.mode) foeRam(e, dt, e.st == 2 ? 2.6f : 2.9f, T_BOSSRAM * 0.9f, "DRAGONED", "DODGED THE DRAGON", 400, 1.3f);
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - 4) * 2.3f, 0, 4, T_BOSSDMG * 0.75f); if (--e.volley > 0) e.windT = 0.08f; else e.throwT = rnd(1.4f, 2.2f); } }
        else if (bossTurn(e, dt) && dP < 95) { const int a = e.atk++ % 3; if (a == 0) { e.windT = 0.7f; e.volley = el ? 10 : 7; } else if (a == 1 && e.st == 0) { e.st = 3; e.ta = 0; e.tb = 0; e.spot.x = P.pos.x - pathX(P.pos.z); sfxAt(S_WHIZ, e.pos, 1.3f, 60, 0.4f); if (!g_attract) popup("FROST BREATH", C_CYAN, 1); } else { e.mode = 1; e.modeT = 0.9f * DF.tell; sfxAt(S_GROWL, e.pos, 1.5f, 80, 0.5f); } }
        if (e.st == 2) { if (e.pos.y > groundH(e.pos.x, e.pos.z) + 1.8f) { e.vel.y -= GRAV * 0.9f * dt; e.vel = V(e.vel.x, e.vel.y, e.vel.z); e.pos = e.pos + e.vel * dt; e.rol = 0.5f * sinf(e.ta * 6); e.mode = 0; if (e.pos.y <= groundH(e.pos.x, e.pos.z) + 1.8f) { snowPuff(e.pos, V(0, 5, 0), 140, 12, 0.8f); sfxAt(S_BOOM, e.pos, 1.3f, 80, 0.5f); g_shake = tmax(g_shake, 1.5f); } }
            else { e.pos.y -= 1.3f; e.air = false; if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.7f) : packTo(e, bossPos(e, 7, 16, 4)), e.mode == 2 ? ps + T_RAMSPD : cap, 1.7f, MV_SMASH | MV_NOSEP)) return true; e.pos.y = groundH(e.pos.x, e.pos.z) + 1.3f; e.air = false; snowTrail(e, 1.5f, 2); } break; }
        vec3 at = e.mode == 2 ? P.pos + V(0, 1.6f, 0) + flatv(P.vel) * 0.25f : bossPos(e, 10, 27, 5); if (e.mode != 2) at.y = skyH(at.x, at.z) + 9.0f + 1.5f * sinf(e.wob * 0.9f) - (e.mode == 1 ? -2.0f : 0.0f); foeFly(e, dt, at, e.mode == 2 ? 2.2f : 1.0f, e.mode == 2 ? 34.0f : 30.0f, e.mode == 2 ? 60.0f : 30.0f, false); foeFace(e, yawTo(e.pos, P.pos), 3, dt); break; }
    // ---- the plow: facing you, with half the slope on the blade
    case F_PLOW: {
        if (e.tb > 0) { e.tb -= dt; if (rnd() < 0.7f) part(rigAt(rareRig(e), rnd(-.5f, .5f), 3.6f, -2.1f), e.vel * 0.6f + V(0, 4, 0), rnd(0.5f, 1.0f), rnd(0.2f, 0.45f), V(0.24f, 0.22f, 0.21f), 6); if (e.tb <= 0 && !g_attract) popup("THE HOOD'S SHUT AGAIN", C_FOE, 1); }
        const bool deck = live && dP < 4.6f && P.pos.y > e.pos.y + 1.1f && P.pos.y < e.pos.y + 7;
        if (deck && e.tb <= 0) { e.tb = 7; e.mode = 0; e.windT = 0; e.throwT = 4; P.vel.y = tmax(P.vel.y, 8.5f); P.pos.y = tmax(P.pos.y, e.pos.y + 3.4f); P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; g_shake = tmax(g_shake, 0.8f); sfxAt(S_CRASH, e.pos + V(0, 3, 0), 1.0f, 30, 1.3f); event("ON THE DECK", 500, C_GOLD, 2); popup("THE ENGINE'S OPEN: SHOOT IT", C_GREEN, 2); }
        if (e.mode == 2 && e.hitT <= 0) { const float was = e.minD; const int r = foeRam(e, dt, 3.0f, T_BOSSRAM, "PLOWED UNDER", "DODGED THE PLOW", 400, 1.4f); (void)was; if (r == 1) e.hitT = 2; if (r == 2) { e.tb = 4; if (!g_attract) popup("HE'S OVERHEATED: SHOOT THE ENGINE", C_GREEN, 1); } } else if (e.mode == 1) foeRam(e, dt, 3, 0, "", "", 0, 0);
        else if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { const vec3 F = V(sinf(e.heading), 0, cosf(e.heading)); addProp(PR_WALL, e.pos + F * 4.0f, V(0, 0, ps * 0.38f), 9.5f, 6, e.id); sfxAt(S_CRASH, e.pos, 1.1f, 45, 0.6f); snowPuff(e.pos + F * 4.0f, V(0, 6, 0), 60, 8, 0.6f); if (--e.volley > 0) e.windT = 0.9f; else e.throwT = rnd(2.0f, 3.0f); } }
        else if (e.tb <= 0 && bossTurn(e, dt) && dP < 95) { if (e.atk++ % 3 != 2) { e.windT = 0.7f * DF.tell; e.volley = el ? 3 : 2; if (!g_attract) popup("JUMP THE SNOW", C_CYAN, 1); } else { e.mode = 1; e.modeT = 1.1f * DF.tell; sfxAt(S_HORN, e.pos + V(0, 3, 0), 1.4f, 70, 0.6f); if (!g_attract) popup("JUMP ON HIS BACK", C_CYAN, 2); } }
        if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.3f) - flatv(P.vel) * 0.2f : packTo(e, bossPos(e, 7, e.tb > 0 ? 17.0f : 31.0f, 4)), cap, e.mode == 2 ? 2.2f : 1.4f, MV_SMASH | MV_NOSEP | MV_NOHEAD)) return true; foeFace(e, yawTo(e.pos, P.pos) + (e.tb > 0.4f ? PI : 0.0f), 4, dt); snowTrail(e, 2.5f, 1);
        if (e.sndT <= 0) { e.sndT = 0.17f; sfxAt(S_ENGINE, e.pos, 1.0f, 30, e.mode == 1 ? 0.8f : 0.42f); } e.sndT -= dt; break; }
    // ---- the champion: he's been dead for sixty years, so bullets are no use. Out-ski him
    case F_CHAMP: {
        if (e.lg[0] == 0) { e.lg[0] = 1; g_champAt = g_style; } const long long got = g_style - g_champAt; g_champAt = g_style; if (got > 0) { e.hp -= e.maxHp * got / (5200.0f + 900.0f * tmin(g_bossN, 6)); e.flinch = 1; g_hitmark = tmax(g_hitmark, 0.2f); iceBits(e.pos + V(0, 1.2f, 0), e.vel, 10, 0.8f, e.jacket); if (e.hp > 0) sfxAt(S_ICE, e.pos, 0.8f, 40, 1.6f); } if (e.hp <= 0) { bossDown(e, V(0, 1, 0), false, 0, 1); return true; }
        if (e.anim > 85) { e.alive = false; for (int i = 0; i < 60; i++) part(e.pos + rndSphere(), rndSphere() * 5, 1, 0.07f, V(0.6f, 0.9f, 1.4f), 3); popup("THE OLD CHAMPION SHAKES HIS HEAD AND FADES", V(0.7f, 0.85f, 1.0f), 1); break; }
        e.tb -= dt; if (e.tb <= 0 && !e.air && live) { e.tb = rnd(5.5f, 8); e.air = true; e.vy = tmax(0.0f, e.dhdt) + 10; e.pos.y += 0.05f; e.cur = 1; e.flip = 0; e.flipV = 2 * PI / 1.05f * (rand() & 1 ? 1 : -1); }   // showing you how it's done
        if (e.air && e.cur) { e.flip += e.flipV * dt; if (fabsf(e.flip) > 2 * PI) e.flip = 0, e.flipV = 0; } else if (e.cur && !e.air) { e.cur = 0; e.flip = e.flipV = 0; e.hp = tmin(e.maxHp, e.hp + e.maxHp * 0.04f); if (dP < 90 && !g_attract) popup("CHAMPION: BACKFLIP", V(0.7f, 0.85f, 1.0f), 1); }
        if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - 1.5f) * 2.6f, 0, 7, T_BOSSDMG * 0.7f); if (--e.volley > 0) e.windT = 0.2f; else e.throwT = rnd(3.0f, 4.5f); } } else if (live) { e.throwT -= dt * DF.throwR; if (e.throwT <= 0 && !e.air && dP < 80) { e.windT = 0.7f; e.volley = el ? 4 : 2; } }
        if (!foeMove(e, dt, packTo(e, lane(8 * sinf(e.wob * 0.7f), 15 + 5 * sinf(e.wob * 0.3f)), 1.1f), cap, 1.6f, MV_NOTREE | MV_NOSEP)) return true; if (rnd() < 0.5f) part(e.pos + V(rnd(-.4f, .4f), rnd(0, 1.9f), rnd(-.3f, .3f)), e.vel * 0.6f, rnd(0.4f, 0.9f), rnd(0.03f, 0.06f), V(0.4f, 0.7f, 1.2f), 3); break; }
    // ---- the mountain: a mouth across the whole run. You can't go round it
    case F_FACE: {
        e.vel = V(0, 0, 0); e.heading = PI;
        if (e.st == 0) { const float z = P.pos.z + 165; e.tb -= dt; e.pos = laneAt(z, 0); if (e.tb <= 0 && !siteBusy(z + FACEL * 0.5f, FACEL * 0.5f + 12) && !siteBusy(z, 12) && !siteBusy(z + FACEL, 12)) { e.st = 1; e.ta = 0; e.cur = 0; e.atk = 0; e.id = g_enemyId++; e.throwT = 1.0f; std::vector<Tree> down; for (float q = -2; q < FACEL + 4; q += 6) forTrees(pathX(z + q), z + q, 17, [&](const Tree& t) { if (fabsf(t.x - pathX(t.z)) < 17) down.push_back(t); }); for (auto& t : down) fellTree(t, V(t.x - pathX(t.z), 0, 0), false); sfxAt(S_RUMBLE, e.pos, 2.0f, 150, 0.4f); sfxAt(S_GROWL, e.pos, 1.8f, 150, 0.25f); g_shake = tmax(g_shake, 1.6f); if (!g_attract) popup("GO IN AND SHOOT THE EYES", C_RED, 2); } break; }
        if (e.ta < 1.8f) { g_shake = tmax(g_shake, 0.5f); for (int i = 0; i < 4; i++) { const float x = rnd(-14, 14), z = e.pos.z + rnd(-2, 8); part(V(pathX(z) + x, groundH(pathX(z) + x, z), z), V(rnd(-2, 2), rnd(4, 11), rnd(-3, 0)), rnd(0.6f, 1.2f), rnd(0.3f, 0.8f), V(0.93f, 0.95f, 1), 1); } }
        const bool in = P.pos.z > e.pos.z - 1 && P.pos.z < e.pos.z + FACEL; if (in && !(e.atk & 1)) { e.atk |= 1; popup("MIND THE TEETH", C_RED, 1); }
        if (gap > 22 && gap < 150) { e.throwT -= dt * DF.throwR; if (e.throwT <= 0) { e.throwT = el ? 0.8f : 1.2f; for (int s = -1; s <= 1; s += 2) { foeShot(e, s * 3.0f, 2, 2, T_BOSSDMG); Ball& b = BALLS.back(); const vec3 from = e.pos + V(s * 2.0f, 4.5f, -1); const float T = clampf(gap / 40, 0.6f, 2.4f); const vec3 at = P.pos + flatv(P.vel) * T + V(s * rnd(0, 4), 0.8f, 0); b.p = from; b.v = (at - from) * (1 / T) + V(0, 0.5f * BALLG * T, 0); } } }
        if (in && live) { const float wall = 9.5f, x = P.pos.x - pathX(P.pos.z); if (fabsf(x) > wall) { P.pos.x = pathX(P.pos.z) + (x > 0 ? wall : -wall); P.vel.x *= 0.5f; if (P.ground) P.pos.y = groundH(P.pos.x, P.pos.z); }
            for (int i = 0; i < FACETEETH; i++) { if (e.cur >> i & 1) continue; const Tooth t = faceTooth(e, i); if (hypotf(P.pos.x - t.p.x, P.pos.z - t.p.z) < t.r + 0.45f && P.pos.y < t.p.y + t.h) { e.cur |= 1 << i; foeHit(16, "CHEWED", 0.9f, V(0, 0, -1)); iceBits(t.p + V(0, 1.5f, 0), P.vel * 0.6f, 10, 1.4f, V(0.86f, 0.86f, 0.80f)); } else if (P.pos.z > t.p.z + 1) { e.cur |= 1 << i; if (fabsf(P.pos.x - t.p.x) < 2.4f) event("TOOTH DODGED", 80, C_CYAN); } } }
        if (P.pos.z > e.pos.z + FACEL + 6) { if (live) event("OUT THE OTHER SIDE", 600, C_GOLD, 2); e.st = 0; e.tb = 2.5f; e.ta = 0; g_shake = tmax(g_shake, 1.0f); sfxAt(S_GROWL, P.pos + V(0, 5, -20), 1.4f, 60, 0.3f); } return true; } }
    animEnemy(e, dt); return true;
}
