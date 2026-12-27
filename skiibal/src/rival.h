// rival.h - other people who came here to ski. A rival turns up, points at you, and for three quarters of a minute the two of you are
// scored against each other on tricks: theirs are real ones, thrown off the same kickers, timed to come round as they land (most of the
// time). They never attack anybody. Included by game.h; they live in EN like everybody else, so whatever hits an enemy hits them.
#pragma once

struct RivalDef { const char* name; vec3 jacket, pants, hat; float skill; const char* taunt; };
static const int NRIVAL = 6;
static const RivalDef RIVALD[NRIVAL] = { { "INGRID", { 0.95f, 0.30f, 0.62f }, { 0.94f, 0.94f, 0.96f }, { 0.20f, 0.90f, 0.95f }, 1.0f, "TRY TO KEEP UP" }, { "THE DUKE", { 0.42f, 0.22f, 0.72f }, { 0.92f, 0.78f, 0.25f }, { 0.95f, 0.80f, 0.25f }, 1.1f, "CHARMED. NOW WATCH" },
    { "MOTOKO", { 0.12f, 0.88f, 0.62f }, { 0.12f, 0.13f, 0.17f }, { 0.95f, 0.95f, 0.97f }, 1.25f, "ONE RUN. NO EXCUSES" }, { "BIG SVEN", { 0.98f, 0.82f, 0.12f }, { 0.12f, 0.30f, 0.70f }, { 0.12f, 0.30f, 0.70f }, 0.85f, "I LAND THIS ONE" },
    { "ZARA", { 1.0f, 0.36f, 0.12f }, { 0.22f, 0.10f, 0.30f }, { 0.30f, 0.95f, 0.55f }, 1.15f, "BET YOU CAN'T" }, { "OLD PAVEL", { 0.80f, 0.12f, 0.14f }, { 0.35f, 0.30f, 0.26f }, { 0.90f, 0.88f, 0.82f }, 0.95f, "I SKIED THIS BEFORE THE LIFT" } };
static struct Contest { bool on; u32 id; float t; long long mine0, theirs; int who; } g_con = {};
static float g_rivalT = 30; static int g_rivalN = 0, g_rivTricks = 0, g_rivBails = 0, g_rivDeaths = 0;   // (the last three only for the test)
static const vec3 C_RIVAL = { 1.0f, 0.62f, 0.90f };

static void resetRivals() { g_con = Contest(); g_rivalT = T_RIVALGAP * 0.5f; g_rivalN = 0; g_style = 0; }
static void spawnRival() {
    const int who = (int)((g_seed >> 5) + g_rivalN * 5) % NRIVAL; g_rivalN++; spawnEnemy(E_RIVAL); Enemy& e = EN.back(); const RivalDef& d = RIVALD[who];
    e.who = who; e.jacket = d.jacket; e.pants = d.pants; e.hat = d.hat; e.elite = false; e.armor = 0; e.hp = e.maxHp = 2.5f; e.popT = 3; e.id = e.id / 4 * 4 + 1;
    const float z = P.pos.z - 16, side = rnd() < 0.5f ? -1.0f : 1.0f; e.pos = V(pathX(z) + side * 9, 0, z); e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = flatv(P.vel) * 1.25f; e.heading = atan2f(e.vel.x, tmax(e.vel.z, 0.1f)); e.lat = side * 5;
    g_con.on = true; g_con.id = e.id; g_con.t = T_RIVALTIME; g_con.mine0 = g_style; g_con.theirs = 0; g_con.who = who;
    if (!g_attract) { snprintf(g_banner, sizeof g_banner, "RIVAL: %s", d.name); g_bannerT = 0; g_bannerCol = C_RIVAL; char b[64]; snprintf(b, sizeof b, "%s: \"%s\"", d.name, d.taunt); popup(b, C_RIVAL, 1); popup("BEAT THEM ON TRICKS, RAILS AND GATES", C_RIVAL, 1); g_au.ui(S_STREAK, 0.6f, 0.8f); LOG("rival: %s at %.0f s", d.name, g_playT); }
}
// leaving the ground: how long until it comes back, and so what there's time for
static void rivalTakeoff(Enemy& e) {
    float x = e.pos.x, z = e.pos.z, y = e.pos.y, vy = e.vy, T = 0; while (T < 5) { T += 0.025f; vy -= GRAV * 0.025f; y += vy * 0.025f; x += e.vel.x * 0.025f; z += e.vel.z * 0.025f; if (y < groundH(x, z)) break; }
    e.airLen = T; e.airNow = 0; e.flipV = e.spinV = 0; e.flip = e.spin = 0; e.nFlip = e.nSpin = 0; e.grab = false; e.bail = false; if (T < 0.62f) return;
    const int kind = rand() % 4; const bool fl = T > 0.85f && kind != 1, sp = kind == 1 || (kind == 3 && T > 1.1f);
    if (fl) e.nFlip = tmin(3, tmax(1, (int)(T / 0.85f))) * (rand() & 1 ? 1 : -1); if (sp) e.nSpin = tmin(4, tmax(1, (int)(T / 0.42f))) * (rand() & 1 ? 1 : -1); e.grab = kind == 2 || (!fl && !sp) || rand() % 3 == 0;
    e.bail = (fl || sp) && rnd() < 0.13f / RIVALD[e.who].skill; const float k = e.bail ? 0.70f : 1.0f; e.flipV = e.nFlip * 2 * PI / T * k; e.spinV = e.nSpin * PI / T * k;
}
static void rivalLand(Enemy& e, const vec3& vh) {
    if (e.airNow < 0.5f || e.airNow < e.airLen * 0.55f) { e.flip = e.spin = e.flipV = e.spinV = 0; e.nFlip = e.nSpin = 0; e.grab = e.bail = false; e.popT = tmax(e.popT, 0.8f); return; }   // hardly left the ground: nothing to pay for
    const bool tricky = e.nFlip || e.nSpin || e.grab; const RivalDef& d = RIVALD[e.who]; const float dist = len(e.pos - P.pos); snowPuff(e.pos, e.vel * 0.3f, 14, 2.5f);
    if (e.bail) { g_rivBails++; e.fallT = 1.5f; e.bail = false; snowPuff(e.pos + V(0, 0.5f, 0), vh * 0.4f, 50, 5, 0.35f); sfxAt(S_CRASH, e.pos, 0.8f, 14, 1.2f); if (!g_attract && dist < 160) { char b[64]; snprintf(b, sizeof b, "%s WIPED OUT", d.name); popup(b, C_RIVAL); } }
    else if (tricky) {
        static const char* M[5] = { "", "", "DOUBLE ", "TRIPLE ", "QUAD " }; char nm[64] = ""; int pts = 0; const int nf = abs(e.nFlip), ns = abs(e.nSpin);
        if (nf) { strcat(nm, M[tmin(nf, 4)]); strcat(nm, e.nFlip > 0 ? "BACKFLIP" : "FRONTFLIP"); pts += 600 * nf + 300 * nf * (nf - 1); }
        if (ns) { char q[16]; snprintf(q, sizeof q, "%s%d", nm[0] ? " " : "", ns * 180); strcat(nm, q); pts += 180 * ns; }
        if (e.grab) { strcat(nm, nm[0] ? " + GRAB" : "GRAB"); pts += 80 + (int)(e.airNow * 160); }
        if (pts > 900) pts = 900 + (pts - 900) * 6 / 10;   // (so that you've a chance)
        pts = (int)(pts * T_RIVALSKILL * (0.35f + 0.65f * DF.count) * 0.8f); e.score += pts; e.tricks++; g_rivTricks++; if (g_con.on && g_con.id == e.id) g_con.theirs += pts;
        if (!g_attract && dist < 160) { char b[96]; snprintf(b, sizeof b, "%s: %s +%d", d.name, nm, pts); popup(b, C_RIVAL); sfxAt(S_TRICK, e.pos, 0.5f, 25, 0.85f); }
    }
    e.flip = 0; e.flipV = e.spinV = 0; e.nFlip = 0; e.spin = (e.nSpin & 1) ? PI : 0;   // (an odd half turn: they swing round again as they ride out)
 e.nSpin = 0; e.grab = false; e.popT = rnd(3.0f, 5.5f);
}
static bool trainAhead(const vec3& p, float sp);   // (hazards.h)
static bool inContest(const Enemy& e) { return e.type == E_RIVAL && g_con.on && g_con.id == e.id; }
// put back on the run at z, moving. False if there's nowhere to stand there
static bool rivalPlace(Enemy& e, float z, float speed) {
    const Site& s = siteAt(z); if (s.kind == H_BRIDGE && fabsf(z - s.z) < GORGEW + 6) return false; const float x = pathX(z); e.pos = V(x, groundH(x, z), z); e.heading = atan2f(pathX(z + 10) - x, 10); e.vel = V(sinf(e.heading), 0, cosf(e.heading)) * speed;
    e.air = false; e.vy = e.dhdt = 0; e.flip = e.spin = e.flipV = e.spinV = 0; e.nFlip = e.nSpin = 0; e.grab = e.bail = false; e.fallT = 0; e.trkOn = false; e.popT = rnd(1.5f, 3.0f); return true;
}
static bool rivalFromGorge(Enemy& e) {   // the same deal you get: back on their skis on the far side
    if (!inContest(e)) return false; const Site& s = siteAt(e.pos.z); if (!rivalPlace(e, s.z + GORGEW + 9, 14)) return false; g_rivBails++;
    if (!g_attract && len(e.pos - P.pos) < 160) { char b[64]; snprintf(b, sizeof b, "%s FELL IN THE GORGE", RIVALD[e.who].name); popup(b, C_RIVAL); } return true;
}
static void rivalStep(Enemy& e, float dt) {
    const bool leaving = !g_con.on || g_con.id != e.id; const float sp = len(flatv(e.vel)), pspeed = len(flatv(P.vel)); e.popT -= dt;
    const vec3 f0 = V(sinf(e.heading), 0, cosf(e.heading)), r0 = V(f0.z, 0, -f0.x); vec3 vh = flatv(e.vel); float oldH = groundH(e.pos.x, e.pos.z);
    if (e.fallT > 0) {   // down, sliding on their back
        e.fallT -= dt; vh = vh * (1 - 0.9f * dt); e.flip = 1.35f * smooth(0, 0.3f, e.fallT); e.spin += dt * 3 * smooth(0, 1.0f, e.fallT); if (e.fallT <= 0) e.flip = e.spin = 0; if (rnd() < 0.4f) snowPuff(e.pos + V(0, 0.2f, 0), vh * 0.4f, 1, 2, 0.3f);
    } else if (!e.air) {
        const float lk = 16 + sp * 0.8f; float tz = e.pos.z + lk, tx = pathX(tz) + clampf(e.lat, -7, 7) * sinf(e.wob * 0.4f + e.id), st = 0; bool line = false;
        { const int k = (int)floorf((e.pos.z - 30) / KSEG); for (int kk = k; kk <= k + 1; kk++) { Kicker K; if (kickerOf(kk, K) && K.z > e.pos.z + 1 && K.z < e.pos.z + 90) { tx = K.x + clampf(e.lat * 0.3f, -2, 2); tz = K.z + 2; line = true; break; } } }
        if (!line) forFeatures(e.pos.z, e.pos.z + 60, [&](const Feature& f) { for (int i = 0; i < f.nGate && !line; i++) if (f.g[i].z > e.pos.z + 2 && f.g[i].z < e.pos.z + 60) { tx = f.g[i].x; tz = f.g[i].z; line = true; } });
        { const Site& s = siteAt(e.pos.z + 50); if (s.kind == H_BRIDGE && e.pos.z < s.z + GORGEW && s.z - e.pos.z < 95) { tz = tmax(e.pos.z + 9, s.z - GORGEW - 2); tx = deckX(s, tz); line = true; } }
        if (!line || tz - e.pos.z > 25) forTrees(e.pos.x, e.pos.z, 24, [&](const Tree& t) { const vec3 d = V(t.x - e.pos.x, 0, t.z - e.pos.z); const float ah = dot(d, f0), lt = dot(d, r0); if (ah > 0 && ah < 8 + sp * 0.5f && fabsf(lt) < 2.4f) st += (lt > 0 ? -1.0f : 1.0f) * 1.6f; });
        const float turn = clampf(wrapAngle(atan2f(tx - e.pos.x, tz - e.pos.z) - e.heading) * 3 + st, -1.7f, 1.7f); e.heading += turn * dt; e.lean += (clampf(turn * sp * 0.018f, -0.5f, 0.5f) - e.lean) * tmin(1.0f, dt * 6);
        const float gap = e.pos.z - P.pos.z, want = leaving ? 300.0f : 17 + 9 * sinf(e.wob * 0.23f), vt = clampf(pspeed + (want - gap) * 0.55f, 5, leaving ? 58.0f : 50.0f), ns = sp + clampf(vt - sp, -12 * dt, 11 * dt);
        vh = V(sinf(e.heading), 0, cosf(e.heading)) * ns; e.spin *= expf(-dt * 5);
    }
    // a trunk stops anybody
    if (e.fallT <= 0) forTrees(e.pos.x, e.pos.z, 2, [&](const Tree& t) { if (e.fallT <= 0 && hypotf(t.x - e.pos.x, t.z - e.pos.z) < t.r + 0.35f && e.pos.y < t.y + t.h * 0.8f) { e.fallT = 1.6f; e.bail = false; e.flipV = e.spinV = 0; e.nFlip = e.nSpin = 0; fellTree(t, vh, false); vh = vh * 0.5f; } });
    e.pos.x += vh.x * dt; e.pos.z += vh.z * dt; caveKeep(e, vh); e.vel.x = vh.x; e.vel.z = vh.z; const float h = groundH(e.pos.x, e.pos.z), dhdt = (h - oldH) / dt;
    if (!e.air) {
        bool off = dhdt < e.dhdt - (GRAV + 6) * dt && sp > 12, pop = e.popT <= 0 && e.fallT <= 0 && sp > 15 && dhdt < 3; const Site& s = siteAt(e.pos.z); if (s.kind == H_BRIDGE && e.pos.z > s.z - GORGEW - 5 && e.pos.z < s.z - GORGEW - 1.5f && !g_brGone.empty() && brGone(s.k)) pop = off = true;
        const bool over = !off && e.fallT <= 0 && sp > 12 && trainAhead(e.pos, sp); if (over) pop = true;   // a train in the way: over it
        if (off || pop) { e.air = true; e.vy = e.dhdt + (over ? 11.0f : pop ? 6.0f : kickerAdd(e.pos.x, e.pos.z - 1.5f) > 0.8f ? 2.2f : 0.0f); e.pos.y = oldH + 0.02f + e.vy * dt; if (e.fallT <= 0) rivalTakeoff(e); } else { e.pos.y = h; e.vy = dhdt; }
        e.dhdt = clampf(dhdt, -sp, tmin(4.0f, sp * 0.10f));   // (up the side of a kicker is a step, not a launch pad)
    }
    if (e.air) { e.airNow += dt; e.vy -= GRAV * dt; e.pos.y += e.vy * dt; e.flip += e.flipV * dt; e.spin += e.spinV * dt; if (e.pos.y <= h && !inGorge(e.pos.x, e.pos.y, e.pos.z)) { e.pos.y = h; e.air = false; e.dhdt = clampf(dhdt, -sp, tmin(4.0f, sp * 0.10f)); if (e.fallT <= 0) rivalLand(e, vh); } }
    e.vel.y = e.air ? e.vy : clampf(dhdt, -60.0f, 30.0f); trackStep(e.pos, e.heading, !e.air && sp > 1.5f, 0, e.trk, e.trkS, e.trkOn); animEnemy(e, dt);
    if (e.air && (e.grab || e.nFlip)) e.an.cr.x = tmin(0.38f, e.an.cr.x + dt * 3.2f);   // knees up
    if (sp > 15 && !e.air && rnd() < 0.3f && len(e.pos - P.pos) < 80) part(e.pos, e.vel * 0.5f + V(rnd(-1, 1), rnd(0.5f, 2), rnd(-1, 1)), rnd(0.3f, 0.6f), rnd(0.1f, 0.2f), V(0.96f, 0.98f, 1), 1);
}
// the contest itself, and who comes next
static void rivalsUpdate(float dt, bool bossUp) {
    Enemy* r = 0; for (auto& e : EN) if (e.alive && e.type == E_RIVAL) r = &e;
    if (g_con.on) {
        const RivalDef& d = RIVALD[g_con.who]; if (!r || r->id != g_con.id) { g_con.on = false; g_rivDeaths++; LOG("contest: %s gone with %.0f s left (%s)", d.name, g_con.t, g_rivEnd); return; }
        if (r->pos.z < P.pos.z - 60 && !P.dead) rivalPlace(*r, P.pos.z - 26, len(flatv(P.vel)) * 1.25f + 3);   // left behind: they know a short cut
        g_con.t -= dt; if (g_con.t > 0 || g_attract || P.dead) return; g_con.on = false; const long long mine = g_style - g_con.mine0; char b[80]; LOG("contest: %s %lld, you %lld", d.name, g_con.theirs, mine);
        if (mine > g_con.theirs) { snprintf(b, sizeof b, "YOU BEAT %s", d.name); g_noRefill = true; special(b, 2000 + (int)tmin(g_con.theirs, 4000ll) / 2, 3, C_GOLD); g_noRefill = false; P.hp = tmin(MAXHP, P.hp + 40); ammoFromKill(8); popup("HEALTH + AMMO FOR EVERYTHING", C_GREEN); }
        else { snprintf(b, sizeof b, "%s WINS, %lld TO %lld", d.name, g_con.theirs, mine); popup(b, C_RIVAL, 2); g_au.ui(S_DROP, 0.4f); }
        return;
    }
    if (r) { const vec3 d = r->pos - P.pos; if (len(d) > 170) r->alive = false; return; }
    if (g_state != ST_PLAY || P.dead || bossUp || g_attract || T_RIVALGAP <= 0) return; g_rivalT -= dt; if (g_rivalT <= 0 && len(P.vel) > 12) { g_rivalT = T_RIVALGAP * rnd(0.8f, 1.25f); spawnRival(); }
}
