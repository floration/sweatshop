// foetest.h - the self-test for the big cast (foe.req): every one of them let loose on an autopilot with nobody watching, then each one
// standing still for its portrait, then each one at work. Included by main.cpp; none of this runs in the game itself.
#pragma once

// which bit of it somebody who has worked it out would be shooting at
static int aimPart(const Enemy& e) {
    switch (e.type) {
    case F_LIFTOP: case F_FACE: case F_DRAGON: { const int n = e.type == F_LIFTOP ? 4 : 2; for (int i = 0; i < n; i++) if (e.lg[i] > 0) return i + 1; return 0; }
    case F_PLOW: return e.tb > 0 ? 2 : 3;
    case F_LIFTER: { for (int i = 0; i < 3; i++) if (!(e.st >> i & 1)) return i; return 5; }
    case F_SHIELD: return rnd() < 0.5f ? 1 : 0; }
    return 0;
}

static void foeReport() {
    const float dt = 1.0f / 120; g_diff = 1; g_god = false; g_state = ST_PLAY; int bad = 0; const char* where = "";
    auto begin = [&](int s, int mtn, float z) { g_mtn = mtn; startRun(false); g_state = ST_PLAY; g_seed = 5003 + s * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = g_foeT = 1e9f; g_playT = 400; P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.startZ = P.lastZ = z; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 27.0f; };
    float dmg = 0; int hits = 0, balls = 0; std::unordered_map<std::string, int> why;
    auto tick = [&]() { FILE* const keep = g_log; g_log = 0; POPS.clear();   /* (every popup goes in the log otherwise) */ P.hp = MAXHP; g_atWar = true; g_warT = 0; g_playT += dt; P.reloadT = 0; Input in = autopilot(dt, false, Cam()); const size_t b0 = BALLS.size(); updatePlayer(dt, in); P.hp = MAXHP; animPlayer(dt, in); updateEnemies(dt); if (BALLS.size() > b0) balls += (int)(BALLS.size() - b0); updateBalls(dt); updateRockets(dt);
        if (P.hp < MAXHP - 0.01f) { hits++; dmg += MAXHP - P.hp; for (auto& p : POPS) if (why.size() < 12 && p.col.x > 0.9f && p.col.y < 0.4f) why[p.s]++; }
        P.hp = MAXHP; updateEvents(dt); updateHazards(dt); updateFelled(dt); updateFx(dt); g_log = keep; g_perkPending = false; P.dead = false;
        if (!(len(P.pos) < 1e7f) || !(len(P.vel) < 400)) { bad++; where = "you"; P.vel = V(0, 0, 20); } for (auto& e : EN) if (!(len(e.pos) < 1e7f) || !(len(e.vel) < 500) || !(fabsf(e.heading) < 1e5f)) { if (bad < 40) LOG("    bad: type %d at %.0f %.0f %.0f, going %.0f %.0f %.0f, heading %.1f", e.type, e.pos.x, e.pos.y, e.pos.z, e.vel.x, e.vel.y, e.vel.z, e.heading); bad++; where = foeIs(e.type, ~0) ? foeOf(e.type).name : "somebody"; e.alive = false; } for (auto& p : PROPS) if (!(len(p.p) < 1e7f)) { bad++; where = "a prop"; } };
    for (int t = F_FIRST; t < F_END; t++) {
        if (foeIs(t, FB_PART)) continue; int made = 0, tries = 0, dead = 0, rounds = 0, props = 0, wild = 0; float up = 0, near_ = 1e9f, kt = 0, inFront = 0, seenT = 0; dmg = 0; hits = 0; balls = 0; why.clear();
        const int mtn = foeOf(t).where & WH_XMAS ? NMTN - 1 : 0; const bool lake = (foeOf(t).where & WH_LAKE) != 0;
        for (int s = 0; s < 3; s++) {
            begin(s, mtn, 3000); if (lake) { for (int k = 4; k < 400; k++) if (siteOf(k).kind == H_LAKE) { begin(s, mtn, siteOf(k).z - 110); break; } }
            for (int i = 0; i < 60; i++) tick(); if (t == F_SURFER) { startEvent(EV_AVAL); for (int i = 0; i < 480; i++) tick(); }
            bool ok = false; for (int i = 0; i < 120 * 30 && !ok; i++) { if (i % 60 == 0) { tries++; ok = spawnFoe(t); } if (!ok) tick(); } if (!ok) { LOG("foe %s: nowhere to put it", foeOf(t).name); continue; } made += (int)EN.size();
            // half a minute of it doing its worst
            for (int i = 0; i < 120 * 30 && !EN.empty(); i++) { tick(); up += dt; props = tmax(props, (int)PROPS.size()); for (auto& e : EN) if (e.type == t) { near_ = tmin(near_, len(e.pos - P.pos)); const float g = e.pos.z - P.pos.z; seenT += dt; if (g > -2 && g < 90) inFront += dt; if (fabsf(e.pos.x - pathX(e.pos.z)) > 45) wild++; } }
            // then a shot at it every half second till it's dead
            if (lake) { const int from = siteAt(P.pos.z).k + 1; for (int k = from; k < from + 400; k++) if (siteOf(k).kind == H_LAKE) { begin(s, mtn, siteOf(k).z - 95); break; } for (int i = 0; i < 30; i++) tick(); }   /* (the first lake is long gone) */
            if (EN.empty()) spawnFoe(t); const int k0 = S.kills; float sh = 0; int r = 0; for (int i = 0; i < 120 * 90; i++) { bool any = false; for (auto& e : EN) any |= e.alive && e.type == t; if (!any) break; tick(); kt += dt; sh -= dt; if (sh <= 0) { sh = 0.5f; for (auto& e : EN) if (e.alive && e.type == t && len(e.pos - P.pos) < 160) { e.part = aimPart(e); rounds++; r++; killEnemy(e, norm(e.pos + V(0, 1, 0) - P.pos), rnd() < 0.25f, 0, 1); break; } } } dead += S.kills - k0; bool left = false; for (auto& e : EN) left |= e.alive && e.type == t; if (left) LOG("    %s still up after 90 s of shooting, %d rounds", foeOf(t).name, r);
        }
        LOG("foe %-22s x%-2d up %3.0fs, ahead %3.0f%%, nearest %4.1f m, %3d balls, %2d props, %2d hits %3.0f dmg | %3d rounds %3.0fs, %d kills | off the run %d, tries %d, bad %d %s", foeOf(t).name, made, up, 100 * inFront / tmax(0.1f, seenT), near_, balls, props, hits, dmg, rounds, kt, dead, wild, tries, bad, where);
        std::string l; for (auto& w : why) l += "  " + w.first + " x" + std::to_string(w.second); if (!l.empty()) LOG("    %s", l.c_str());
    }
    // and the game's own idea of who comes when: one long run on every mountain, somebody shooting at what's in front
    for (int m = 0; m < NMTN; m++) { begin(7 + m, m, 3000); bad = 0; where = ""; setHour(15); g_playT = 0; g_foeT = 26; g_spawnT = 2; g_rareT = 42; g_evT = 95; g_nextBossT = 200; g_rivalT = 60; u64 met = 0; int n = 0, most = 0, bosses = 0, props = 0; dmg = 0; hits = 0; bool was = false; float sh = 0, bt = 0; const int k0 = S.kills; std::string bn;
        for (int i = 0; i < 120 * 60 * 14; i++) { dayStep(dt); g_dark = g_dayP < 0.5f ? 0.0f : 1 - smooth(-9, 0, -28 * powf(sinf(PI * (g_dayP * 2 - 1)), 1.4f)); tick(); bool b = false; for (auto& e : EN) { if (isFoe(e.type)) met |= 1ull << (e.type - F_FIRST); if (isBoss(e.type)) { b = true; if (!was) { bn += std::string(" ") + bossName(e.type); was = true; bosses++; } } } if (!b) was = false; else bt += dt; most = tmax(most, (int)EN.size()); props = tmax(props, (int)PROPS.size());
            sh -= dt; if (sh <= 0) { Enemy* at = 0; float bd = 110; for (auto& e : EN) if (e.alive && e.type != E_RIVAL && e.pos.z > P.pos.z - 10) { const float d = len(e.pos - P.pos) * (isBoss(e.type) ? 0.5f : 1.0f); if (d < bd) { bd = d; at = &e; } } if (at) { sh = 1.1f; at->part = aimPart(*at); killEnemy(*at, norm(at->pos - P.pos), rnd() < 0.3f, 0, 1); } } }
        for (int i = 0; i < NFOE; i++) n += (int)(met >> i & 1); LOG("foes on %-14s 14 min: %d kinds of %d, %d bosses for %.0f s (%s ), most at once %d, props %d, %d kills, %d hits %.0f dmg, bad %d %s", MT.name, n, NFOE, bosses, bt, bn.c_str(), most, props, S.kills - k0, hits, dmg, bad, where);
        std::string no; for (int i = 0; i < NFOE; i++) if (!(met >> i & 1)) no += std::string(" ") + FOES[i].name + ","; LOG("    never met:%s", no.c_str()); }
    g_mtn = 0;
}

// ---------------------------------------------------------------- portraits
struct FoeSit { int t, st, mode; float speed, air, wind, fol, lie; }; struct FoePic { const char* name; FoeSit m[3]; int n; float away, y; };
static const FoePic FOEPICS[] = {
    { "elf_ginger_patrol", { { F_ELF, 0, 0, 25 }, { F_GINGER, 0, 0, 25 }, { F_PATROL, 0, 0, 25 } }, 3, 5, 1.1f }, { "elf_throw_bitten_revive", { { F_ELF, 0, 0, 20, 0, 0.04f }, { F_GINGER, 1, 0, 25 }, { F_PATROL, 1, 0, 20 } }, 3, 5, 1.1f },
    { "shield_teach_pupil", { { F_SHIELD, 0, 0, 22 }, { F_TEACH, 0, 0, 20 }, { F_PUPIL, 0, 0, 14 } }, 3, 5, 1.1f }, { "biath_tower", { { F_BIATH, 0, 0, 22 }, { F_BIATH, 1, 0, 0, 0, 0, 0, 1 }, { F_TOWER, 0, 0, 25 } }, 3, 5, 1.0f },
    { "ropers", { { F_ROPER, 0, 0, 20 }, { F_ROPER, 0, 0, 20 } }, 2, 5, 1.1f }, { "tandem_jumper", { { F_TANDEM, 0, 0, 22 }, { F_TANDEM, 1, 0, 22 }, { F_JUMPER, 0, 0, 28, 1.0f } }, 3, 5, 1.1f },
    { "climbers", { { F_CLIMBER, 0, 0, 0 }, { F_CLIMBER, 1, 0, 9 }, { F_CLIMBER, 2, 0, 20, 0, 0, 0, 1 } }, 3, 5, 1.0f }, { "mirror_curlers", { { F_MIRROR, 0, 0, 24 }, { F_CURLER, 0, 0, 20 }, { F_CURLER, 1, 0, 20 } }, 3, 5, 1.1f },
    { "skater_drummer", { { F_SKATER, 0, 0, 9 }, { F_SKATER, 1, 0, 1 }, { F_DRUMMER, 0, 0, 20, 0, 0, 0.1f } }, 3, 5, 1.1f }, { "thief_flag", { { F_THIEF, 0, 0, 24 }, { F_THIEF, 1, 0, 24 }, { F_FLAG, 0, 0, 20 } }, 3, 5, 1.2f },
    { "faker_surfer_lumber", { { F_FAKER, 0, 0, 24 }, { F_SURFER, 0, 0, 24 }, { F_LUMBER, 0, 0, 0 } }, 3, 5, 1.1f }, { "fishers_owner", { { F_FISHER, 0, 0, 0 }, { F_FISHER, 1, 0, 0 }, { F_OWNER, 0, 0, 0 } }, 3, 5, 1.1f },
    { "lumber_swing_owner_fire", { { F_LUMBER, 1, 0, 0, 0, 0.04f }, { F_LUMBER, 0, 0, 0, 0, 0, 0.2f }, { F_OWNER, 0, 0, 0, 0, 0.04f } }, 3, 5, 1.1f }, { "snowmen_mole", { { F_SNOWMAN, 0, 0, 0 }, { F_SNOWMAN, 1, 0, 0 }, { F_MOLE, 2, 0, 0, 0.1f } }, 3, 4.6f, 1.0f },
    { "deer_goat", { { F_DEER, 0, 0, 25 }, { F_GOAT, 0, 0, 0 } }, 2, 4.6f, 1.0f }, { "small_flyers", { { F_BAT, 0, 0, 10, 1.4f }, { F_OWL, 0, 0, 10, 1.4f }, { F_WISP, 0, 0, 5, 1.4f } }, 3, 2.6f, 1.4f }, { "drone_mole", { { F_DRONE, 0, 0, 5, 1.2f }, { F_MOLE, 1, 0, 0 } }, 2, 3.0f, 1.0f },
    { "gunsled", { { F_GUNSLED, 0, 0, 22 } }, 1, 6, 1.3f }, { "glider", { { F_GLIDER, 0, 0, 15, 2.0f } }, 1, 10, 4.4f }, { "lifter", { { F_LIFTER, 0, 0, 0, 1.6f } }, 1, 6, 2.6f }, { "eagle", { { F_EAGLE, 2, 0, 12, 3.0f } }, 1, 5, 2.4f }, { "golem", { { F_GOLEM, 0, 0, 18 } }, 1, 6.5f, 1.8f }, { "golem_smash", { { F_GOLEM, 0, 1, 18 } }, 1, 6.5f, 1.8f },
    { "bear_asleep", { { F_BEAR, 0, 0, 0 } }, 1, 5, 0.8f }, { "bear", { { F_BEAR, 1, 0, 20 } }, 1, 5, 1.1f }, { "cannon", { { F_CANNON, 0, 0, 18 } }, 1, 5.5f, 1.3f }, { "bob", { { F_BOB, 0, 0, 28 } }, 1, 5, 0.8f }, { "catapult", { { F_CATAPULT, 0, 0, 0 } }, 1, 8, 1.8f }, { "catapult_fired", { { F_CATAPULT, 0, 0, 0, 0, 0, 0.45f } }, 1, 8, 2.2f },
    { "moose", { { F_MOOSE, 0, 0, 0 } }, 1, 6.5f, 1.8f }, { "snake_asleep", { { F_SNAKE, 0, 0, 0 } }, 1, 8, 0.8f }, { "snake", { { F_SNAKE, 1, 1, 18 } }, 1, 8, 0.8f }, { "gondola", { { F_GONDOLA, 1, 0, 20 } }, 1, 8, 1.8f }, { "santa", { { F_SANTA, 0, 0, 25 } }, 1, 10, 1.8f }, { "krampus", { { F_KRAMPUS, 0, 0, 24 } }, 1, 9, 2.0f }, { "krampus_whip", { { F_KRAMPUS, 0, 5, 24 } }, 1, 9, 2.2f },
    { "twins", { { F_TWIN, 1, 0, 25 }, { F_TWIN, 0, 0, 25 } }, 2, 6, 1.3f }, { "champ", { { F_CHAMP, 0, 0, 25 } }, 1, 4, 1.2f }, { "dragon", { { F_DRAGON, 0, 0, 20, 4.0f } }, 1, 17, 4.5f }, { "dragon_down", { { F_DRAGON, 2, 0, 18, 1.3f } }, 1, 13, 1.8f }, { "plow", { { F_PLOW, 0, 0, 25 } }, 1, 13, 2.4f }, { "liftop", { { F_LIFTOP, 0, 0, 20 } }, 1, 24, 7 }, { "liftop_down", { { F_LIFTOP, 2, 0, 12 } }, 1, 16, 3 },
    { "worm", { { F_WORM, 2, 0, 10 } }, 1, 20, 4 }, { "face", { { F_FACE, 1, 0, 0 } }, 1, 46, 6 }, { "face_in", { { F_FACE, 1, 0, 0 } }, 1, -30, 3 }, { "props", {}, 0, 7, 0.8f }, { "props_big", {}, 0, 12, 1.4f }, { "balls", {}, 0, 3, 1.2f } };
static const int NFOEPIC = sizeof FOEPICS / sizeof FOEPICS[0];
// everybody in picture i, seen from the front (view 0) or from behind (1). z0: a clear bit of the run
static void foeStage(int i, int view, float z0, Cam& c) {
    const FoePic& q = FOEPICS[i]; const float x0 = pathX(z0), hd = atan2f(pathX(z0 + 20) - x0, 20.0f), yaw = hd + 2.4f; EN.clear(); PROPS.clear(); BALLS.clear(); POPS.clear(); PARTS.clear(); g_atWar = true; const vec3 o = V(x0, 0, z0), f = V(sinf(yaw), 0, cosf(yaw)), r = V(f.z, 0, -f.x);
    vec3 mid = o + f * q.away; mid.y = groundH(mid.x, mid.z); P.pos = V(o.x, groundH(o.x, o.z), o.z); P.vel = V(0, 0, 0); vec3 look = mid + V(0, q.y, 0); c = Cam(); c.eye = V(o.x, groundH(o.x, o.z) + tmax(1.7f, q.away * 0.16f), o.z); const float gap = q.n == 2 ? 2.4f : 2.0f;
    for (int k = 0; k < q.n; k++) {
        const FoeSit& w = q.m[k]; spawnEnemy(w.t); const size_t at = EN.size() - 1; EN[at].elite = false; EN[at].armor = 0; if (isBoss(w.t)) bossInit(at); if (w.t == F_TWIN) EN.resize(at + 1);   /* (his brother has a place of his own) */ Enemy& e = EN[at]; e.id = 11 + k; e.pos = mid + r * (q.n < 2 ? 0 : (k - (q.n - 1) * 0.5f) * gap * (q.away < 4 ? 0.5f : 1.0f)); const float gy = groundH(e.pos.x, e.pos.z); e.pos.y = gy + w.air; e.heading = yaw + PI + 0.6f + (view ? 2.5f : 0.0f); if (w.t == F_LUMBER || w.t == F_FISHER || w.t == F_OWNER) e.heading -= 0.4f;
        e.vel = V(sinf(e.heading), 0, cosf(e.heading)) * w.speed; e.vy = 0; e.air = w.air > 0.2f; e.st = w.st; e.mode = w.mode; e.modeT = 0.4f; e.windT = w.wind; e.lie = w.lie; e.anim = 1; e.cur = k; e.ta = w.t == F_SHIELD ? e.heading : 1.0f; e.tb = 1; e.lean = w.speed > 21 ? 0.12f : 0.0f;
        if (w.t == F_THIEF && w.st) { e.cur = W_MINI; g_stolen = W_MINI; } if (w.t == F_CLIMBER && w.st == 2) e.pos = e.pos + V(0, 0.05f, 0); if (w.t == F_TWIN) e.cur = k; if (w.t == F_FACE) { const float z = z0 + (q.away > 0 ? q.away : -20.0f); e.pos = V(pathX(z), groundH(pathX(z), z), z); e.heading = PI; e.ta = 5; }
        if (w.t == F_WORM) { e.v2 = mid - r * 8.5f; e.spot = mid + r * 8.5f; e.v2.y = groundH(e.v2.x, e.v2.z); e.spot.y = groundH(e.spot.x, e.spot.z); e.ta = WORMT * 0.72f; } if (w.t == F_SNAKE && w.st == 0) { const vec3 d = norm(r + f * 0.25f); e.v2 = d; e.spot = mid - d * (SNAKEL * 0.5f); e.heading = atan2f(d.x, d.z); }
        if (w.t == F_PLOW && view) e.tb = 5; if (w.t == F_PLOW && !view) e.tb = 0; if (w.t == F_LIFTOP && w.st == 2) for (float& l : e.lg) l = 0;
        if (w.t == F_FISHER) { e.v2 = e.pos + V(sinf(e.heading), 0, cosf(e.heading)) * 1.6f; } if (w.t == F_LUMBER) e.v2 = V(0, 0, 0);
    }
    if (q.n >= 2 && (q.m[0].t == F_ROPER || q.m[0].t == F_TANDEM || q.m[0].t == F_TWIN)) { EN[0].link = 12; EN[1].link = 11; } if (q.n && q.m[0].t == F_TANDEM) { const vec3 F = V(sinf(EN[0].heading), 0, cosf(EN[0].heading)); EN[0].pos = mid - r * 1.2f; EN[1].pos = EN[0].pos - F * 0.72f; for (int k = 0; k < 2; k++) EN[k].pos.y = groundH(EN[k].pos.x, EN[k].pos.z); }
    if (q.n && q.m[0].t == F_GUNSLED) for (int k = 0; k < 2; k++) { spawnEnemy(F_TOWER); Enemy& e = EN.back(); const vec3 F = V(sinf(EN[0].heading), 0, cosf(EN[0].heading)), R = V(F.z, 0, -F.x); e.elite = false; e.armor = 0; e.id = 20 + k; e.link = 11; e.cur = k; e.air = false; e.heading = EN[0].heading; e.vel = EN[0].vel; e.pos = EN[0].pos + F * 4.6f + R * (k ? 1.1f : -1.1f); e.pos.y = groundH(e.pos.x, e.pos.z); }
    if (q.n && q.m[0].t == F_EAGLE) { spawnEnemy(E_SKIER); Enemy& e = EN.back(); e.elite = false; e.armor = 0; e.id = 30; e.held = 11; EN[0].link = 30; e.heading = EN[0].heading; e.pos = EN[0].pos - V(0, 2.0f, 0); e.vel = EN[0].vel; e.air = true; }
    for (auto& e : EN) { const float s0 = e.spin; for (int k = 0; k < 200; k++) { e.an.fol = 0; for (int j = 0; j < q.n; j++) if (e.id == 11u + j) e.an.fol = q.m[j].fol > 0 ? q.m[j].fol + 1.0f / 120 : 0; if (e.held) e.air = true; animEnemy(e, 1.0f / 120); } if (offGround(e.type) && !foeIs(e.type, FB_SKI)) e.spin = s0 + 0.9f; if (e.type == F_SKATER) e.spin = 0; }
    if (!q.n) { auto put = [&](int kind, float u, float d, int n, float rr, float h) { const vec3 p = mid + r * u + f * d; Prop& a = addProp(kind, V(p.x, groundH(p.x, p.z) + h, p.z), V(0, 0, 8), rr, 5, 11); a.n = n; a.t = 1; return &a; };
        if (!strcmp(q.name, "props")) { for (int k = 0; k < 4; k++) put(PR_PRESENT, -3.4f + k * 0.8f, -1, k, 0.4f, 0); put(PR_HEAD, 0.1f, -1, 0, 0.3f, 0.6f); put(PR_STONE, 1.2f, -1, 0, 0.42f, 0); put(PR_CHUNK, 2.2f, -1, 0, 0.42f, 0.2f); put(PR_COAL, -3, 2.5f, 0, 1.1f, 0); put(PR_FLAG, 0, 2.5f, 0, 0.4f, 0); put(PR_ICE, 3.4f, 2.5f, 0, 2.6f, 0); }
        else if (!strcmp(q.name, "props_big")) { put(PR_GATE, -5, 0, 1, 2.4f, 0); put(PR_GIANT, 0, 0, 0, 1.8f, 0); put(PR_HOLE, 5, 0, 0, 2.3f, 0); put(PR_WALL, 0, 8, 0, 9.5f, 0); }
        else for (int k = 0; k < 8; k++) { Ball b = {}; b.p = mid + r * ((k - 3.5f) * 0.42f) + V(0, 1.2f, 0); b.v = f * 20.0f; b.kind = k; BALLS.push_back(b); } }
    if (q.n && q.m[0].t == F_FACE) { const float zc = q.away > 0 ? z0 : z0 - 8; c.eye = V(pathX(zc), groundH(pathX(zc), zc) + (view ? 3.5f : 1.7f), zc); look = V(pathX(zc + 30), groundH(pathX(zc + 30), zc + 30) + (q.away > 0 ? 6 : 3), zc + 30); if (view) c.eye.x += 6; }
    c.f = norm(look - c.eye); c.r = norm(cross(V(0, 1, 0), c.f)); c.u = cross(c.f, c.r); c.fov = 62; c.zn = 0.05f; c.zf = 1300;
}
// ---------------------------------------------------------------- at work: one after another in front of you, and a picture when it's busy
struct FoeAct { int t; float at; };
static const FoeAct FOEACTS[] = { { F_ELF, 5 }, { F_DEER, 4 }, { F_GINGER, 4 }, { F_TANDEM, 4 }, { F_SHIELD, 5 }, { F_TEACH, 5 }, { F_BIATH, 6 }, { F_GUNSLED, 5.5f }, { F_ROPER, 5 }, { F_JUMPER, 1.2f }, { F_GLIDER, 6 }, { F_LIFTER, 2.4f }, { F_EAGLE, 6 }, { F_MOLE, 6 }, { F_SNOWMAN, 3.4f }, { F_GOLEM, 5 }, { F_CLIMBER, 4 }, { F_GOAT, 2.6f }, { F_BEAR, 4 }, { F_CANNON, 4 }, { F_BOB, 6 }, { F_CURLER, 5 }, { F_SKATER, 2.0f }, { F_FLAG, 5 }, { F_FAKER, 5 }, { F_SURFER, 4 }, { F_LUMBER, 2.6f }, { F_FISHER, 2.2f }, { F_CATAPULT, 2.6f }, { F_BAT, 1.6f }, { F_OWL, 4 }, { F_MOOSE, 2.8f }, { F_WISP, 3 }, { F_SNAKE, 2.4f }, { F_DRONE, 4.4f }, { F_GONDOLA, 5 }, { F_SANTA, 7 }, { F_KRAMPUS, 7 }, { F_TWIN, 6 }, { F_WORM, 6.2f }, { F_DRAGON, 8 }, { F_PLOW, 7 }, { F_CHAMP, 6 }, { F_LIFTOP, 7 }, { F_FACE, 5 } };
static const int NFOEACT = sizeof FOEACTS / sizeof FOEACTS[0];
static void foeActStart(int i) {
    const int t = FOEACTS[i].t; g_mtn = foeOf(t).where & WH_XMAS ? NMTN - 1 : 0; startRun(false); g_state = ST_PLAY; g_seed = 5003; clearCaches(); g_god = true; g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = g_foeT = 1e9f; g_playT = 400; setHour(foeOf(t).where & WH_NIGHT ? 23.0f : 13.0f); float z = 2600; if (foeOf(t).where & WH_LAKE) { for (int k = 4; k < 400; k++) if (siteOf(k).kind == H_LAKE) { z = siteOf(k).z - 105; break; } }
    P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.startZ = P.lastZ = z; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 26.0f; if (t == F_SURFER) startEvent(EV_AVAL); if (t == F_EAGLE) for (int k = 0; k < 3; k++) spawnEnemy(E_SKIER);
}
static vec3 foeLookAt(int t) { vec3 at = P.pos + flatv(P.vel) + V(0, 1, 0); float bd = 1e9f; for (auto& e : EN) if (e.alive && e.type == t) { const float d = len(e.pos - P.pos); if (d < bd) { bd = d; at = t == F_FACE ? e.pos + V(0, 6, 0) : e.pos + V(0, 0.9f * enScale(t), 0); if (t == F_LIFTOP) at.y += 5; } } return at; }
