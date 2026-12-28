// foespawn.h - who of the big cast turns up when. A shuffled bag: everybody who's allowed here and now gets a go before anybody comes
// round again, so a run is never the same six faces. Some need a place (a lake, the lift, a cave, a cabin) and wait for it. The bosses
// have a bag of their own. Included by game.h before updateEnemies.
#pragma once

static u64 g_foeUsed = 0, g_foeRun = 0; static u32 g_bossUsed = 0; static float g_foeT = 30, g_ownerT = 0; static int g_foeLake = -1, g_foeCab = -9999, g_foeBat = -1, g_foeAval = -1, g_foeN = 0; static bool g_faceDone = false;
static bool december() { static int m = 0; if (!m) { SYSTEMTIME st; GetLocalTime(&st); m = st.wMonth; } return m == 12; }
static void resetFoes() {
    PROPS.clear(); LATER.clear(); CALLED.clear(); g_pastN = 0; g_gunIce = g_lampOut = g_foeFog = g_drum = 0; g_stolen = -1; g_clings = 0; g_deadMan.type = -1; g_foeUsed = g_foeRun = 0; g_bossUsed = 0; g_foeT = 26; g_ownerT = 12; g_foeLake = g_foeBat = g_foeAval = -1; g_foeCab = -9999; g_foeN = 0; g_faceDone = false;
}
// one of them, `ahead` metres down the run and `lat` to the side of it, `up` off the snow
static Enemy& addFoe(int t, float ahead, float lat, float up = 0, float speed = 0.85f) {
    spawnEnemy(t); Enemy& e = EN.back(); const float z = P.pos.z + ahead; e.pos = V(pathX(z) + lat, 0, z); if (!offGround(t)) if (const Site* s = caveIn(z, 4)) { const float w = caveW(*s, z) - 2.5f; e.pos.x = pathX(z) + clampf(lat, -w, w); }
    e.pos.y = groundH(e.pos.x, z) + up; e.air = up > 0.2f; e.vy = 0; e.vel = flatv(P.vel) * speed; e.dhdt = 0; e.st = 0; e.ta = e.tb = 0; e.lie = 0; if (lat != 0) e.lat = fabsf(e.lat) * (lat < 0 ? -1.0f : 1.0f); if (e.air) e.up = V(0, 1, 0); return e;
}
static float sideOf() { return rnd() < 0.5f ? -1.0f : 1.0f; }
static bool roomAt(float z, float m = 8) { return !siteBusy(z, m) && !caveIn(z, 25); }
static void clearSpot(float x, float z, float r) { std::vector<Tree> down; forTrees(x, z, r, [&](const Tree& t) { if (hypotf(t.x - x, t.z - z) < r) down.push_back(t); }); for (auto& t : down) { Felled f = { t.x, t.z, t.h, V(1, 0, 0), 99, true }; g_felled[t.id] = f; } }

// a whole group of them. False: there's nowhere to put them just now
static bool spawnFoe(int t) {
    const float s = sideOf(), prog = runProg(), vz = tmax(12.0f, P.vel.z); const int more = prog > 0.45f ? 1 : 0; const bool deep = HOLLOW && deepIn(P.pos.z + 60);
    // the ones from the trees come up from the side, a little way ahead; those that wait for you are further off, where you can see them
    auto pack = [&](int n, float gap = 3.0f) { u32 first = 0; for (int i = 0; i < n; i++) { Enemy& e = addFoe(t, 24.0f + rnd(0, 14) - i * gap, s * (deep ? 12.0f : 24.0f + (i & 1) * 2.5f)); e.lat = (7 + 5.0f * (i / 2)) * ((i & 1) ? -s : s); e.fwd = 12 + 6.0f * (i % 3); e.throwT = 1.2f + 0.7f * i; if (!i) first = e.id; } return first; };
    switch (t) {
    case F_ELF: pack(3 + more + (prog > 0.8f)); break;
    case F_GINGER: pack(3 + more); break;
    case F_DEER: pack(2 + more); for (size_t i = EN.size() - 2; i < EN.size(); i++) EN[i].throwT += 1; break;
    case F_PATROL: case F_DRUMMER: case F_FLAG: case F_FAKER: case F_MIRROR: { pack(1); Enemy& e = EN.back(); if (t == F_MIRROR) { e.lat = 3.2f * s; e.throwT = 2; } if (t == F_FLAG) e.tb = 2.5f; if (t == F_FAKER) e.tb = 3; break; }
    case F_THIEF: if (!anyGun() || g_stolen >= 0) return false; pack(1); EN.back().fwd = 10; break;
    case F_SHIELD: pack(1 + more); break;
    case F_BIATH: pack(1 + more); break;
    case F_GOLEM: { Enemy& e = addFoe(t, 45, 14 * s); e.lat = 8 * s; e.throwT = 3; iceBits(e.pos + V(0, 1, 0), V(0, 0, 0), 20, 1.4f, V(0.6f, 0.84f, 0.96f)); break; }
    case F_BOB: { Enemy& e = addFoe(t, -45, 13 * s, 0, 1.4f); e.throwT = 3.5f; break; }
    case F_TANDEM: { const u32 a = pack(1); Enemy f = EN.back(); (void)a; f.id = g_enemyId++; f.st = 1; f.link = EN.back().id; f.throwT += 1; EN.back().link = f.id; EN.push_back(f); break; }
    case F_TEACH: { const u32 a = pack(1); const vec3 at = EN.back().pos; for (int i = 0; i < 4 + more; i++) { Enemy& e = addFoe(F_PUPIL, 0, 0); static const vec3 C[4] = { { 0.98f, 0.80f, 0.10f }, { 0.20f, 0.75f, 0.35f }, { 0.95f, 0.45f, 0.15f }, { 0.30f, 0.60f, 0.95f } }; e.jacket = C[i & 3]; e.pos = V(at.x + s * 1.6f * (i + 1), 0, at.z - 1.6f * (i + 1)); e.pos.y = groundH(e.pos.x, e.pos.z); e.link = a; e.cur = i; e.throwT = rnd(3, 9); } break; }
    case F_GUNSLED: { Enemy& g = addFoe(t, 38, 20 * s); g.lat = 8 * s; g.throwT = 3; const u32 id = g.id; const vec3 at = g.pos; for (int i = 0; i < 2; i++) { Enemy& e = addFoe(F_TOWER, 0, 0); e.pos = at + V(i ? 1.1f : -1.1f, 0, 4.6f); e.pos.y = groundH(e.pos.x, e.pos.z); e.link = id; e.cur = i; } break; }
    case F_ROPER: { Enemy& a = addFoe(t, 50, -15); a.tb = 2.5f; a.cur = 0; const u32 ia = a.id; Enemy& b = addFoe(t, 50, 15); b.tb = 2.5f; b.cur = 1; b.link = ia; const u32 ib = b.id; EN[EN.size() - 2].link = ib; break; }
    case F_JUMPER: if (deep) return false; for (int i = 0; i < 1 + more; i++) { Enemy& e = addFoe(t, -26.0f - 12 * i, (deep ? 6 : 15) * (i ? -s : s), 9, 1.15f); e.vy = 9; e.throwT = 0.2f; } sfxAt(S_WHIZ, EN.back().pos, 1.0f, 40, 0.6f); break;
    case F_GLIDER: addFoe(t, 95, 18 * s, 26).throwT = 2.5f; break;
    case F_EAGLE: { Enemy& e = addFoe(t, 70, 25 * s, 28); sfxAt(S_GROWL, e.pos, 1.0f, 70, 2.8f); break; }
    case F_LIFTER: if (caveIn(P.pos.z + 110, 60)) return false; for (int i = 0; i < 2 + more; i++) { Enemy& e = addFoe(t, 95.0f + 14 * i, 0); e.lat = 2.7f; e.throwT = 0.6f + 0.5f * i; e.pos.x = liftX(e.pos.z) - 2.7f; e.pos.y = groundH(liftX(e.pos.z), e.pos.z) + PYLH - 2.75f; e.heading = PI; e.up = V(0, 1, 0); } break;
    case F_MOLE: for (int i = 0; i < 1 + more; i++) { Enemy& e = addFoe(t, 40, (9 + 3 * i) * (i ? -s : s)); e.ta = -1.5f * i; } break;
    case F_SNOWMAN: { int n = 0; for (int i = 0; i < 5 && n < 3; i++) { const float a = 75 + vz + i * 17; if (!roomAt(P.pos.z + a, 4)) continue; Enemy& e = addFoe(t, a, ((n & 1) ? -s : s) * rnd(3, 9), 0, 0); e.heading = rnd(-3, 3); e.tb = (float)(n++); } return n > 0; }
    case F_CLIMBER: { int n = 0; for (int i = 0; i < 6 && n < 2 + more; i++) { const float a = 70 + vz + i * 15; if (!deep && !roomAt(P.pos.z + a, 4)) continue; addFoe(t, a, ((n & 1) ? -s : s) * rnd(2, 6), 0, 0); n++; } return n > 0; }
    case F_GOAT: { int n = 0; forRocks(pathX(P.pos.z + 100), P.pos.z + 100, 42, [&](const Rock& r) { const float u = r.x - pathX(r.z); if (n >= 3 || r.s < 0.8f || fabsf(u) > 24 || r.z < P.pos.z + 65 || EN.size() > 60) return; n++; Enemy& e = addFoe(F_GOAT, r.z - P.pos.z, u, 0, 0); e.pos = V(r.x, r.y + r.s * 0.72f, r.z); e.air = false; e.up = V(0, 1, 0); });
        for (int i = n; i < 2; i++) { const float a = 80 + 14.0f * i; if (!roomAt(P.pos.z + a, 3)) return n > 0; addFoe(t, a, ((i & 1) ? -s : s) * 11, 0, 0); n++; } break; }
    case F_BEAR: case F_MOOSE: case F_CATAPULT: { const float a = t == F_CATAPULT ? 150.0f : 85 + vz * 1.2f; if (!roomAt(P.pos.z + a, 7)) return false; const float u = t == F_BEAR ? 12.5f * s : t == F_MOOSE ? rnd(-3, 3) : 9.5f * s; const float z = P.pos.z + a; clearSpot(pathX(z) + u, z, 4.5f); Enemy& e = addFoe(t, a, u, 0, 0); if (t == F_MOOSE) e.heading = s * PI / 2; else e.heading = PI + 0.5f * s; e.throwT = 1; break; }
    case F_CANNON: { if (!roomAt(P.pos.z + 45, 7)) return false; Enemy& e = addFoe(t, 45, 9 * s, 0, 0.6f); sfxAt(S_ROTOR, e.pos, 1.0f, 50, 1.7f); break; }
    case F_CURLER: { Enemy& a = addFoe(t, 42, 15 * s); a.lat = 7 * s; a.throwT = 2; const u32 id = a.id; for (int i = 0; i < 2; i++) { Enemy& e = addFoe(t, 38, (15 + 2.2f * (i + 1)) * s); e.st = 1; e.cur = i; e.link = id; } break; }
    case F_LUMBER: { int n = 0; for (int q = 0; q < 6 && n < 2; q++) { const float z = P.pos.z + 85 + vz * 1.2f + q * 19; if (!roomAt(z, 6)) continue; const float sd = ((q & 1) ? -s : s); Tree best; bool got = false; float bd = 8; forTrees(pathX(z) + sd * 17, z, 9, [&](const Tree& tr) { const float d = hypotf(tr.x - pathX(z) - sd * 17, tr.z - z); if (d < bd && tr.h > 6.5f) { bd = d; best = tr; got = true; } }); if (!got) continue; Enemy& e = addFoe(t, best.z - 0.4f - P.pos.z, best.x - pathX(best.z - 0.4f) - sd * (best.r + 0.95f), 0, 0); e.v2 = V(best.x, best.y, best.z); n++; } return n > 0; }
    case F_WISP: for (int i = 0; i < 4 + more; i++) { Enemy& e = addFoe(t, 45.0f + 3 * i, rnd(-8, 8), 1.5f); e.ta = -i * 0.8f; } break;
    case F_OWL: addFoe(t, 45, 16 * s, 14).up = V(0, 1, 0); break;
    case F_SNAKE: { const float z = P.pos.z + 85 + vz; bool ok = roomAt(z, 6) && roomAt(z + SNAKEL, 6); for (int i = 0; i < 4; i++) if (featureNear(pathX(z + i * 5), z + i * 5)) ok = false; if (!ok) return false; Enemy& e = addFoe(t, z - P.pos.z, 0, 0, 0); const float x0 = pathX(z) + 2.5f * s, x1 = pathX(z + SNAKEL) + 2.5f * s; e.spot = V(x0, 0, z); e.v2 = norm(V(x1 - x0, 0, SNAKEL)); e.heading = atan2f(e.v2.x, e.v2.z); e.pos = V(x1, groundH(x1, z + SNAKEL), z + SNAKEL); clearSpot(e.pos.x, e.pos.z, 3); break; }
    case F_DRONE: for (int i = 0; i < 9; i++) { Enemy& e = addFoe(t, 70, (i % 3 - 1) * 6.0f, 16 + 2.0f * (i / 3)); e.cur = i; } break;
    case F_GONDOLA: { if (!roomAt(P.pos.z + 50, 20)) return false; Enemy& e = addFoe(t, 48, 6 * s, 15, 0.95f); e.lat = 6 * s; e.throwT = 3; sfxAt(S_CRASH, e.pos, 1.4f, 80, 0.7f); break; }
    case F_SURFER: for (int i = 0; i < 2; i++) { Enemy& e = addFoe(t, HV.z - P.pos.z, i ? 5.0f : -5.0f, 0, 1); e.lat = i ? 5.0f : -5.0f; e.throwT = 1.5f + i; } break;
    case F_BAT: { for (int i = 0; i < 6; i++) { const float a = rnd(6, 16); Enemy& e = addFoe(t, a, rnd(-6, 6), rnd(3, 6), 1); e.ta = -0.15f * i; } sfxAt(S_ICE, EN.back().pos, 0.8f, 25, 3.0f); break; }
    case F_SKATER: { const Site& w = siteAt(P.pos.z + 100); if (w.kind != H_LAKE) return false; Enemy& e = addFoe(t, w.z + 6 - P.pos.z, 5 * s, 0, 0); e.cur = w.k; e.tb = 1.2f; break; }
    case F_FISHER: { const Site& w = siteAt(P.pos.z + 100); if (w.kind != H_LAKE) return false; for (int i = 0; i < 2; i++) { const Hole h = lakeHole(w, 1 + i * 2); const float hx = pathX(h.z), sd = h.x < hx ? -1.0f : 1.0f; Enemy& e = addFoe(t, h.z - P.pos.z, h.x - hx + sd * (h.r + 0.8f), 0, 0); e.throwT = 0.6f; e.v2 = V(h.x, 0, h.z); } break; }
    default: { Enemy& e = addFoe(t, 40, 16 * s); if (isBoss(t)) bossInit(EN.size() - 1); (void)e; } }
    return true;
}
static void foeHello(int t) {   // a name the first time in a run; and the very first time ever, what to do about it
    const u64 bit = 1ull << (t - F_FIRST); if (g_attract) return; const FoeDef& d = foeOf(t); LOG("foe: %s at %.0f s", d.name, g_playT); if (g_foeRun & bit) return; g_foeRun |= bit; const bool fresh = !(g_foeSeen & bit); g_foeSeen |= bit; if (isBoss(t)) return;   // (they get a banner)
    const int l = lessonOf(EN.back()); popLog(d.name, C_FOE); shout(SH_TIP, d.name, C_FOE, fresh && (l < 0 || (g_lessons >> l & 1)) ? d.hint : "");   // (a card says it better)
}
static bool foeCall(int t) { const size_t n = EN.size(); if (!spawnFoe(t)) return false; if (EN.size() > n) foeHello(t); g_foeN++; return true; }

// everything asked for while the enemies were busy
static void foeCalls() {
    for (size_t i = 0; i < CALLED.size() && i < 12; i++) {
        const Called c = CALLED[i]; spawnEnemy(c.t); Enemy& e = EN.back(); e.pos = c.at; const float h = groundH(e.pos.x, e.pos.z); e.vel = flatv(P.vel) * (c.st == 77 ? 0.3f : 0.95f); e.vy = 0; e.st = 0; e.link = c.link; e.elite = false; e.armor = 0; if (e.pos.y > h + 0.3f) { e.air = true; } else { e.pos.y = h; e.air = false; } e.throwT = rnd(1.2f, 2.4f); if (e.air) continue; snowPuff(e.pos, V(0, 1, 0), 14, 3); }
    CALLED.clear();
}
static bool foeOk(int t) {   // can it come out now
    const FoeDef& d = foeOf(t); if (d.fl & (FB_BOSS | FB_PART) || d.where & (WH_OWN | WH_AVAL | WH_LAKE)) return false; const float mins = g_playT / 60; if (mins < d.from * tmin(1.0f, T_RUNMIN / 18)) return false;
    if (HOLLOW && !(d.where & WH_ICE)) return false; if (d.where & WH_NIGHT && g_dark < 0.6f && !(HOLLOW && d.where & WH_ICE)) return false;
    if (d.where & WH_XMAS && !XMAS && !(december() && (hash2((int)(g_foeN), 3, g_seed) % 5) == 0)) return false; for (auto& e : EN) if (e.alive && e.type == t) return false;
    if (t == F_THIEF && (!anyGun() || g_stolen >= 0)) return false; return true;
}
static void foeSpawns(float dt, bool bossUp) {
    if (g_attract || g_state != ST_PLAY || P.dead || T_FOEGAP <= 0) return; const float prog = runProg();
    // the ones with their own way in
    if (HV.kind == EV_AVAL && !HV.caught && HV.t > 2 && g_foeAval != g_evN && prog > 0.12f) { g_foeAval = g_evN; foeCall(F_SURFER); }
    if (g_foeT > 1e8f) return;   // (the self-test wants them one kind at a time)
    if (g_warT < 0.1f) {
        if (const Site* c = caveIn(P.pos.z, -6)) { if (g_foeBat != c->k && !c->lava) { g_foeBat = c->k; if (rnd() < 0.5f) foeCall(F_BAT); } }
        const int cz = (int)floorf(P.pos.z / 70); for (int k = cz - 1; k <= cz + 1; k++) for (int cx = 0; cx < 2; cx++) { Cabin c; if (k * 2 + cx <= g_foeCab || !cabinAt(cx, k, c)) continue; const float a = c.z - P.pos.z; if (a < 8 || a > 48) continue; g_foeCab = k * 2 + cx; if (g_playT > g_ownerT && rnd() < 0.55f) { g_ownerT = g_playT + 40; const float s = c.x < pathX(c.z) ? 1.0f : -1.0f; Enemy& e = addFoe(F_OWNER, a, c.x - pathX(c.z) + s * (c.hw + 1.0f), 0, 0); e.throwT = 0.8f; foeHello(F_OWNER); popup("GET OFF MY SLOPE!", C_FOE, 1); } }
    }
    { const Site& w = siteAt(P.pos.z + 100); if (w.kind == H_LAKE && w.k != g_foeLake && w.z - LAKEF - P.pos.z < 80) { g_foeLake = w.k; if (prog > 0.03f) foeCall(rnd() < 0.5f ? F_SKATER : F_FISHER); } }
    if (bossUp || (HV.kind >= 0 && HV.kind != EV_STORM && HV.kind != EV_FIRE)) return; g_foeT -= dt; if (g_foeT > 0) return;
    if (!HOLLOW && caveIn(P.pos.z + 45, 65)) { g_foeT = 2; return; }
    u64 kinds = 0; int n = 0, small = 0; for (auto& e : EN) if (e.alive && isFoe(e.type)) { const u64 b = 1ull << (e.type - F_FIRST); if (!(kinds & b)) n++; kinds |= b; small++; } if (n >= (int)(1.6f + 2.2f * prog) || small > 14 || (int)EN.size() > (int)T_ENMAX + 8) { g_foeT = 2; return; }
    int pool[NFOE], m = 0; for (int pass = 0; pass < 2 && !m; pass++) { for (int t = F_FIRST; t < F_END; t++) if (foeOk(t) && !(g_foeUsed >> (t - F_FIRST) & 1)) pool[m++] = t; if (!m) g_foeUsed = 0; } if (!m) { g_foeT = 3; return; }
    if (XMAS && rnd() < 0.55f) { int q = 0; for (int i = 0; i < m; i++) if (foeOf(pool[i]).where & WH_XMAS) pool[q++] = pool[i]; if (q) m = q; else { static const int X[3] = { F_ELF, F_DEER, F_GINGER }; const int t = X[rand() % 3]; if (foeOk(t)) { pool[0] = t; m = 1; } } }   // (at home there's always more of them)
    const int t = pool[rand() % m]; if (!foeCall(t)) { g_foeT = 1.5f; return; } g_foeUsed |= 1ull << (t - F_FIRST); g_foeT = T_FOEGAP * rnd(0.75f, 1.25f) * (1 - 0.35f * prog) / lerpf(0.75f, 1.1f, DF.count);
}
// the next boss. Nobody comes twice until everybody has been
static int nextBoss() {
    static const int B[10] = { E_YETI, E_KING, F_TWIN, F_WORM, F_DRAGON, F_PLOW, F_CHAMP, F_LIFTOP, F_SANTA, F_KRAMPUS }; const bool ov = overK() > 1;
    if (ov && !g_faceDone && !HOLLOW) { g_faceDone = true; return F_FACE; }
    if (XMAS && g_bossN < 2) { const int t = g_bossN ? F_KRAMPUS : F_SANTA; g_bossUsed |= g_bossN ? 512u : 256u; return t; }
    for (int pass = 0; pass < 2; pass++) { int pool[12], m = 0; for (int i = 0; i < 10; i++) { if (g_bossUsed >> i & 1) continue; if (HOLLOW && isFoe(B[i]) && !(foeOf(B[i]).where & WH_ICE)) continue; if (i >= 8 && !XMAS && !(december() && (g_seed >> 7) % 4 == 0)) continue; if (!XMAS && g_bossN == 0 && i > 3) continue; pool[m++] = i; } if (m) { const int i = pool[(hash2(g_bossN, pass + 5, g_seed)) % m]; g_bossUsed |= 1u << i; return B[i]; } g_bossUsed = 0; if (ov) g_faceDone = false; }
    return E_YETI;
}

// once a step, before anybody moves
static void foeTick(float dt) {
    g_gunIce = tmax(0.0f, g_gunIce - dt); if (g_lampOut > 0) { g_lampOut -= dt; if (g_lampOut <= 0 && !g_attract) popup("LAMP'S BACK ON", C_WHITE, 0); } g_foeFog = tmax(0.0f, g_foeFog - dt * 1.4f); g_drum = tmax(0.0f, g_drum - dt * 2);
    if (g_clings > 0 && P.ground && !P.dead) P.vel = P.vel * (1 - tmin(0.8f, 0.30f * g_clings) * dt); g_clings = 0;
    if (g_stolen >= 0) { bool th = false; for (auto& e : EN) th |= e.alive && e.type == F_THIEF && e.st == 1; if (!th) foeReturnGun("YOUR GUN'S BACK"); }
    Past& q = PAST[g_pastN & 255]; q.p = P.pos; q.h = P.heading; q.t = g_playT; q.shots = S.shots; q.air = !P.ground; g_pastN++;
    g_foeRate = (1 + 1.2f * runProg()) * overK() * (g_drum > 0 ? 1.5f : 1.0f);
}
