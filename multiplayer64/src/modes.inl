// modes.inl - included inside struct Game (game.h): the party's rounds and stars, SKIIBAL (an endless slope that loops)
// and POTARK (six-degrees-of-freedom rails in a cube that wraps). MURK is game.h itself.

// ---------------------------------------------------------------- coordinates
// a - b the short way round. Murk and skiibal wrap x and z every 512 m; the potark cube wraps all three axes.
vec3 dlt(vec3 a, vec3 b) const {
    if (spacey()) { vec3 d = a - b; float L = cubeL; d.x -= L * floorf(d.x / L + .5f); d.y -= L * floorf(d.y / L + .5f); d.z -= L * floorf(d.z / L + .5f); return d; }
    vec3 d = delta(a, b);
    if (mode == MODE_TRAIN) { float L = trainZ1 - trainZ0; if (L > 1 && fabsf(a.x - TRAIN_X) < 40 && fabsf(b.x - TRAIN_X) < 40) d.z -= L * floorf(d.z / L + .5f); }   /* freight: the train is a ring, so along it the short way round is through the seam */
    return d;
}
vec3 can(vec3 p) const {
    if (spacey()) { float L = cubeL; auto w = [&](float x) { x = fmodf(x, L); if (x < 0) x += L; return x >= L ? 0.0f : x; }; return V(w(p.x), w(p.y), w(p.z)); }
    return canon(p);
}
// Skiibal keeps the run flattened: stored height = true height + slope * z, so the heights wrap and the hill never ends.
// Gravity is straight down in both frames; only directions and velocities need turning from one into the other.
vec3 untilt(vec3 d) const { return V(d.x, d.y + slope * d.z, d.z); }

// ---------------------------------------------------------------- the party
int forceMode = -1;   // the menu's level select: every round is this game (solo testing with bots)
int pickMode() {   // a shuffled bag: every game in the pool once, in a random order, then a fresh shuffle (never the same game twice running)
    if (forceMode >= 0 && forceMode < MODE_COUNT) return forceMode;
    int pool[MODE_COUNT], n = 0; for (int m = 0; m < MODE_COUNT; m++) if (TB(T_POOL_MURK + m)) pool[n++] = m; if (!n) { pool[0] = MODE_MURK; n = 1; }
    for (int k = 0; k < bagN;) { bool ok = false; for (int j = 0; j < n; j++) ok |= pool[j] == bag[k]; if (ok) k++; else bag[k] = bag[--bagN]; }   // the pool changed: drop what left it
    if (!bagN) { for (int j = 0; j < n; j++) bag[j] = pool[j]; bagN = n; for (int j = n - 1; j > 0; j--) { int r = (int)(rnd32(g_rng) % (u32)(j + 1)), t = bag[j]; bag[j] = bag[r]; bag[r] = t; }
        if (n > 1 && bag[bagN - 1] == lastMode) { int r = (int)(rnd32(g_rng) % (u32)(n - 1)), t = bag[bagN - 1]; bag[bagN - 1] = bag[r]; bag[r] = t; } }
    return bag[--bagN];
}
void beginRound() {   // host or solo only
    bool first = roundNo < 0 || rstate == RS_MATCHEND; if (first) { for (int i = 0; i < MAXP; i++) pl[i].stars = 0; bagN = 0; }
    int used = 0; for (int i = 0; i < MAXP; i++) used += pl[i].used;
    u32 s = (rnd32(g_rng) & ~15u) | (u32)tmin(used, 15); if (!s) s = 16; setupRound(pickMode(), s, (roundNo + 1) & 0x7fff, true);
    rT = (first ? T(T_INTRO) : 0) + T(T_STATIC);   // a count-in only at the start of a match; between games just the static
    if (first && forceMode >= 0) rT = .05f;   // level select: no tape, no static, straight into the game
}
void hostStart() { if (role != R_CLIENT && rstate == RS_LOBBY) beginRound(); }
void setupRound(int md, u32 seed, int no, bool spawnMine) {
    mode = md; roundSeed = seed; roundNo = no; lastMode = md; clearMatch(); rstate = RS_INTRO; rT = T(T_STATIC); playT = 0; graceDone = false; startCount = 0; roundWinner = matchWinner = -1;
    slope = md == MODE_SKI ? T(T_S_SLOPE) : 0;
    setWorldSize(md == MODE_MURK || md == MODE_SKI || md == MODE_FIST || md == MODE_CAGE || md == MODE_DARK || md == MODE_RING ? 256.0f : md == MODE_JUNGLE ? ((seed & 15u) <= 4 ? 128.0f : 160.0f) : 512.0f);   // murk and skiibal loop every 256 m; the train and the lot need the full 512
    if (md == MODE_MURK) { mapId = MAP_HILLS; world.generate(seed, MAP_HILLS); addPools(seed); murkCentre(seed); murkClearStarts(); if (ctf) ctfSetup(); }
    else if (md == MODE_SKI) { skiGenerate(seed); skiClearStarts(seed); } else if (md == MODE_TOWER) towerGenerate(seed); else if (md == MODE_TRAIN) trainGenerate(seed); else if (md == MODE_LOT) lotGenerate(seed); else if (md == MODE_MOON) moonGenerate(seed); else if (md == MODE_FIST) fistGenerate(seed); else if (md == MODE_CAGE) cageGenerate(seed); else if (md == MODE_DARK) darkGenerate(seed); else if (md == MODE_JUNGLE) jungleGenerate(seed); else if (md == MODE_RING) ringGenerate(seed); else cubeGenerate(seed);
    if (md != MODE_LOT) balloons.clear();
    worldDirty = true; hazards = true; boltNext = 6; droneNext = 10; killer = -1;
    for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used) continue; p.alive = false; p.rkills = 0; p.inRound = false; p.hooked = p.flying = false; p.deadT = 0; p.snapN = 0; p.hazSent = false; p.pts = 0; }
    if (spawnMine) for (int i = 0; i < MAXP; i++) if (pl[i].used && mine(i)) spawnOwned(i);
    snprintf(banner, sizeof banner, "%s", MODE_NAME[md]); bannerT = 3; LOG("round %d: %s (seed %u)", no, MODE_NAME[md], seed);
}
void writeParams(Msg& o) { o.w8(netParamCount()); for (int i = 0; i < T_COUNT; i++) if (P[i].net) o.wf(P[i].v); }
void readParams(Msg& m) {
    int n = m.r8(); if (n != netParamCount()) { m.bad = true; return; } float v[T_COUNT]; int k = 0; for (int i = 0; i < T_COUNT; i++) if (P[i].net) v[k++] = m.rf(); if (m.bad) return;
    k = 0; for (int i = 0; i < T_COUNT; i++) if (P[i].net) P[i].v = clampf(v[k++], P[i].mn, P[i].mx);
}
void writeRound(Msg& o) { writeParams(o); o.w8(mode); o.w8(rstate); o.wf(rT); o.w16(roundNo); o.w32(roundSeed); o.w8(roundWinner < 0 ? 255 : roundWinner); o.w8(matchWinner < 0 ? 255 : matchWinner); o.wf(playT); }
void readRound(Msg& m) {
    readParams(m); int md = m.r8(), rs = m.r8(); float t = m.rf(); int no = (int16_t)m.r16(); u32 seed = m.r32(); int w = m.r8(), mw = m.r8(); float pt = m.rf();
    if (m.bad || md >= MODE_COUNT || rs > RS_MATCHEND) return;
    if (rs != RS_LOBBY && no != roundNo) setupRound(md, seed, no, rs == RS_INTRO);   // a new round: same seed, same world; spawn yourself only if you made the start
    if (rs == RS_LOBBY) { if (rstate != RS_LOBBY) for (int i = 0; i < MAXP; i++) pl[i].alive = false; roundNo = no; }
    rstate = rs; rT = t; roundWinner = w < MAXP ? w : -1; matchWinner = mw < MAXP ? mw : -1; playT = pt;
}
int aliveCount(int* last) const { int n = 0; for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive) { n++; if (last) *last = i; } return n; }
float timeLimit() const { return mode == MODE_MURK ? T(T_M_TIME) : mode == MODE_POTARK ? T(T_P_TIME) : mode == MODE_TOWER ? T(T_T_TIME) : mode == MODE_TRAIN ? T(T_R_TIME) : mode == MODE_LOT ? T(T_L_TIME) : mode == MODE_MOON ? T(T_O_TIME) : mode == MODE_FIST ? T(T_B_TIME) : mode == MODE_CAGE ? T(T_C_TIME) : mode == MODE_DARK ? T(T_D_TIME) : mode == MODE_JUNGLE ? T(T_J_TIME) : mode == MODE_RING ? T(T_G_TIME) : T(T_S_TIME); }
int slotOf(int self) const { int k = 0; for (int i = 0; i < self && i < MAXP; i++) k += pl[i].used; return k; }   // your place in the line-up: same on every machine
int usedCount() const { int n = 0; for (int i = 0; i < MAXP; i++) n += pl[i].used; return tmax(n, 1); }
// n points as far apart as they can be on a map that loops (a torus): the best lattice (k/n, k*a/n, k*b/n), shifted by the round's seed.
// A lattice looks the same from every point, so the closest pair is the closest point to point 0.
static void spreadPoint(int n, int k, int dims, u32 seed, float* out) {
    n = tmax(n, 1); int ba = 1, bb = 1; float bd = -1;
    for (int a = 0; a < n; a++) for (int b = 0; b < (dims == 3 ? n : 1); b++) { float m = 1e9f;
        for (int j = 1; j < n; j++) { float d = 0, f[3] = { j / (float)n, fmodf((float)(j * a), (float)n) / n, fmodf((float)(j * b), (float)n) / n }; for (int c = 0; c < dims; c++) { float e = tmin(f[c], 1 - f[c]); d += e * e; } m = tmin(m, d); }
        if (n == 1) m = 1; if (m > bd + 1e-6f) { bd = m; ba = a; bb = b; } }
    u32 r = seed * 2246822519u + 3266489917u; if (!r) r = 1; float o[3] = { rnd01(r), rnd01(r), rnd01(r) };
    float f[3] = { k / (float)n, fmodf((float)(k * ba), (float)n) / n, fmodf((float)(k * bb), (float)n) / n }; for (int c = 0; c < dims; c++) out[c] = fmodf(f[c] + o[c], 1.0f);
}
void stepRound(float dt) {
    phase = rstate == RS_PLAY ? 0 : 1; slope = mode == MODE_SKI ? T(T_S_SLOPE) : 0; bannerT = tmax(0.0f, bannerT - dt);
    if (role == R_CLIENT || !active) { rT = tmax(0.0f, rT - dt); if (rstate == RS_PLAY) playT += dt; return; }
    rT -= dt;
    if (rstate == RS_LOBBY) return;
    if (rstate == RS_INTRO) { if (rT <= 0) { rstate = RS_PLAY; playT = 0; graceDone = false; startCount = 0; } return; }
    if (rstate == RS_PLAY && ctf) { playT += dt; return; }   // ctf: no rounds, the flags decide (ctfStep)
    if (rstate == RS_PLAY) {
        playT += dt; int last = -1, alive = aliveCount(&last);
        startCount = tmax(startCount, alive);   // the most we've had alive at once this round (a late joiner's spawn can arrive a moment in)
        if (!graceDone && playT >= T(T_GRACE)) graceDone = true;
        bool over = false; int w = -1;
        if (startCount >= 2 && alive <= 1) { over = true; w = alive == 1 ? last : -1; }   // last one standing: over that very moment, however early
        if (graceDone && alive == 0) over = true;
        if (mode == MODE_RING && !over) { int g = ringWinner(); if (g >= 0) { over = true; w = g; } }   // bullseye: first one standing on the middle
        if (mode == MODE_LOT) { w = -1; if (over || playT >= timeLimit() || !lotLeft()) { over = true; int best = 0; bool tie = false;   // poplot: nobody dies. The sky's empty, time's up or everyone else left: most points takes the star
                for (int i = 0; i < MAXP; i++) if (pl[i].used) { if (pl[i].pts > best) { best = pl[i].pts; w = i; tie = false; } else if (pl[i].pts == best && best > 0) tie = true; } if (tie) w = -1; } }
        else if (!over && playT >= timeLimit()) over = true;                                     // out of time: a draw, nobody scores
        if (over) {
            roundWinner = w; if (w >= 0) pl[w].stars++; rstate = RS_RESULT; rT = T(T_RESULT); matchWinner = -1;
            for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].stars >= (int)T(T_STARS) && (matchWinner < 0 || pl[i].stars > pl[matchWinner].stars)) matchWinner = i;
            if (matchWinner >= 0) { rstate = RS_MATCHEND; rT = 9; LOG("match won by %s", pl[matchWinner].name); }
            LOG("round %d over: %s", roundNo, w >= 0 ? pl[w].name : "nobody");
        }
        return;
    }
    if (rT <= 0) beginRound();   // RS_RESULT or RS_MATCHEND: next round (a match end resets the stars)
}

// ---------------------------------------------------------------- murk: the acid pools are back (the dark map of old)
void addPools(u32 s) {
    u32 r = s * 2246822519u + 3266489917u; if (!r) r = 1; int want = (int)(T(T_M_POOLS) * (WORLD / 512) * (WORLD / 512) + .5f);
    for (int i = 0; i < 800 && (int)world.pools.size() < want; i++) {   // acid lies in the hollows
        float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD; vec3 c = V(x, world.height(x, z), z);
        for (int k = 0; k < 30; k++) { vec3 n = world.normal(c.x, c.z); if (n.y > 0.995f) break; c.x -= n.x * 3; c.z -= n.z * 3; c = canon(c); c.y = world.height(c.x, c.z); }
        float rad = 2.2f + rnd01(r) * 3.5f; bool ok = true; for (int a = 0; a < 8 && ok; a++) { float ang = a * PI / 4, hx = c.x + cosf(ang) * rad, hz = c.z + sinf(ang) * rad; if (world.height(hx, hz) < c.y - 0.05f || world.height(hx, hz) > c.y + 1.2f) ok = false; }
        for (size_t k = 0; k < world.pools.size() && ok; k++) if (len(delta(world.pools[k].pos, c)) < 20) ok = false;
        if (ok) { Pool pl_ = { canon(c), rad }; world.pools.push_back(pl_); }
    }
}

// ---------------------------------------------------------------- skiibal
float skiPh = 0;
float runX(float z) const { float v = z / WORLD, k = WORLD / 512; return WORLD * .5f + 38 * k * sinf(2 * PI * v + skiPh) + 16 * k * sinf(6 * PI * v + 1 + skiPh * 2); }   // the run bends, and bends back by the time it loops
void skiGenerate(u32 seed) {
    World& w = world; w.seed = seed; w.map = MAP_FROST; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    u32 s = seed * 31u + 7u; skiPh = (seed % 1000) / 1000.0f * 2 * PI; float half = T(T_S_RUNW) * .5f * WORLD / 512;   // the run narrows with the map
    const int f4 = perOf(4), f6 = perOf(6), f48 = perOf(48), f8 = perOf(8), f16 = perOf(16), f12 = perOf(12); const float WS = WORLD / 512;   // the same bumps in metres on the smaller loop
    for (int z = 0; z < HN; z++) for (int x = 0; x < HN; x++) {
        float u = x / (float)HN, v = z / (float)HN, X = x * CELL, Z = z * CELL, dx = fabsf(wrapDelta(X - runX(Z)));
        float wall = smooth(half * .8f, half + 70 * WS, dx), rolls = World::pnoise(u * f4, v * f6, f6, s + 1) * 2.2f, mog = World::pnoise(u * f48, v * f48, f48, s + 4);
        float mogul = mog * (.45f + .35f * smooth(.2f, .6f, World::pnoise(u * f8, v * f8, f8, s + 5) + .5f)), lump = World::pnoise(u * f16, v * f16, f16, s + 3) * 1.1f;
        w.h[z * HN + x] = wall * wall * 85 * WS + wall * World::pnoise(u * f12, v * f12, f12, s + 6) * 14 + rolls + mogul + lump * (1 - wall * .5f);
    }
    const float A = WS * WS;   // things per square metre stay the same
    u32 r = s * 747796405u + 2891336453u; if (!r) r = 1; int ns = (int)tmax(1u, seed & 15u);   // the start spots (one per player, spread down the loop), kept clear
    auto nearStart = [&](float z, float pad) { for (int k = 0; k < ns; k++) { float d = wrapDelta(z - skiStartZ(k, ns, seed)); if (d > -14 * WS && d < (22 + pad) * WS) return true; } return false; };
    auto clearAt = [&](vec3 p, float c) { bool ok = true; w.nearby(p, c + 4, [&](const Prop& q) { vec3 d = delta(q.pos, p); if (d.x * d.x + d.z * d.z < (c + q.bound * .4f) * (c + q.bound * .4f)) ok = false; }); return ok; };
    int nr = (int)(T(T_S_RAMPS) * A + .5f); for (int i = 0, k = 0; i < nr && k < nr * 20; k++) {   // kickers on the run, square to the fall line
        float z = rnd01(r) * WORLD; if (nearStart(z, 10)) continue; float x = runX(z) + (rnd01(r) - .5f) * half * 1.1f; vec3 p = canon(V(x, 0, z)); if (!clearAt(p, 8)) continue;
        float a = PI + (rnd01(r) - .5f) * .25f, hz = 2.7f + rnd01(r) * .8f, hx = 2.0f + rnd01(r) * 1.0f, rise = 2.1f + rnd01(r) * 1.1f;   // steep kickers (about 20 to 30 degrees) for big air
        Prop q = {}; q.mesh = M_RAMP; q.shape = 6; q.pos = p; q.pos.y = tmin(w.height(p.x - sinf(a) * hz, p.z + cosf(a) * hz), w.height(p.x + sinf(a) * hz, p.z - cosf(a) * hz)) - .05f; q.yaw = a; q.scale = 1; q.h = rise; q.half = V(hx, rise * .5f, hz); q.bound = hz + 1; w.addProp(q); i++;
    }
    int nrk = (int)(T(T_S_ROCKS) * A + .5f); for (int i = 0, k = 0; i < nrk && k < nrk * 20; k++) {   // boulders: mostly at the edges, a few out on the run
        float z = rnd01(r) * WORLD, side = rnd01(r) < .5f ? -1.0f : 1.0f, x = runX(z) + (rnd01(r) < .2f ? (rnd01(r) - .5f) * half : side * (half * .7f + rnd01(r) * 60)); vec3 p = canon(V(x, 0, z));
        if (nearStart(z, 0) && fabsf(wrapDelta(x - runX(z))) < half * .6f) continue; if (!clearAt(p, 5)) continue;
        Prop q = {}; q.mesh = (u8)(M_ROCK0 + rnd32(r) % 2); q.shape = 2; q.scale = 1.5f + rnd01(r) * rnd01(r) * 3.8f; q.yaw = rnd01(r) * 2 * PI; q.pos = p; q.pos.y = w.height(p.x, p.z) + .1f * q.scale; q.r = .86f * q.scale; q.bound = 1.2f * q.scale; w.addProp(q); i++;
    }
    for (int i = 0, k = 0; i < (int)(110 * A) && k < 2000; k++) {   // ice crystals jutting from the snow, off the run (frost's)
        float z = rnd01(r) * WORLD, x = runX(z) + (rnd01(r) < .5f ? -1 : 1) * (half * .75f + rnd01(r) * 80); vec3 p = canon(V(x, 0, z)); if (!clearAt(p, 3)) continue;
        Prop q = {}; q.mesh = M_CRYSTAL; q.shape = 1; q.pos = p; q.pos.y = w.height(p.x, p.z) - .2f; q.yaw = rnd01(r) * 2 * PI; q.scale = 0.7f + rnd01(r) * 0.9f; q.r = .45f * q.scale; q.h = 4.2f * q.scale; q.bound = 4 * q.scale; w.addProp(q); i++;
    }
    int nt = (int)(T(T_S_TREES) * A + .5f); for (int i = 0, k = 0; i < nt && k < nt * 8; k++) {   // the forest: thick at the edges, thin on the run, none on the start line
        float z = rnd01(r) * WORLD, x = rnd01(r) * WORLD, dx = fabsf(wrapDelta(x - runX(z))); float keep = dx < half * .55f ? .05f : dx < half * .85f ? .3f : 1.0f; if (rnd01(r) > keep) continue;
        if (nearStart(z, 0) && dx < half * .6f) continue; vec3 p = canon(V(x, 0, z)); vec3 n = w.normal(p.x, p.z); if (n.y < .62f || !clearAt(p, 1.2f)) continue;
        Prop q = {}; q.mesh = (u8)(M_TREE0 + rnd32(r) % 3); q.shape = 1; q.scale = 0.75f + rnd01(r) * 0.9f; q.pos = p; q.pos.y = w.height(p.x, p.z) - .1f; q.yaw = rnd01(r) * 2 * PI;
        q.r = .28f * q.scale; q.h = 7.5f * q.scale; q.tilt = 0; q.bound = 3.2f * q.scale; w.addProp(q); i++;
    }
}
// the slope loops every 512 m, so n skiers go evenly round the whole loop (as far apart as they can be), each at a different height
static float skiStartZ(int k, int n, u32 seed) { float o = (seed >> 4) % 1000 / 1000.0f * WORLD; return fmodf(o + k * WORLD / tmax(n, 1), WORLD); }
static constexpr int SKI_ACROSS[8] = { 3, 5, 1, 7, 0, 4, 6, 2 };
static constexpr float SKI_START_SPEED = 14;   // m/s down the fall line when the round goes live: you drop in already moving
// Each skier's lane, from just behind the start to 75 m down the hill, is swept clean of trees, rocks, crystals and kickers,
// so nobody starts in something or meets it before they've had a chance to steer.
void skiClearStarts(u32 seed) {
    int ns = (int)tmax(1u, seed & 15u);
    for (int k = 0; k < ns; k++) { float z0 = skiStartZ(k, ns, seed), off = (SKI_ACROSS[k & 7] - 3.5f) * 6.0f;
        world.removeProps([&](const Prop& q) { float dz = wrapDelta(q.pos.z - z0); if (dz < -10 || dz > 75) return false; float dx = fabsf(wrapDelta(q.pos.x - (runX(q.pos.z) + off))); return dx < 5.0f + q.bound * .4f; }); }
}
vec3 skiSpawn(int self) {
    const int* ACROSS = SKI_ACROSS; int sk = slotOf(self) & 7; float z = skiStartZ(sk, (int)tmax(1u, roundSeed & 15u), roundSeed), x = runX(z) + (ACROSS[sk] - 3.5f) * 6.0f;
    for (int k = 0; k < 40; k++) { vec3 p = canon(V(x + (k ? rnd(-1, 1) * k * .4f : 0), 0, z + k * .7f)); p.y = world.floorAt(p + V(0, .3f, 0)); vec3 q = p; world.collide(q, 1.2f); if (len(delta(q, p)) < .01f) return p; }
    vec3 p = canon(V(x, 0, z)); p.y = world.height(p.x, p.z); return p;
}
vec3 trueNormal(vec3 at) const { vec3 n0 = world.surfNormal(at); float ny = tmax(n0.y, .05f); return norm(V(n0.x / ny, 1, n0.z / ny + slope)); }
// The skis: gravity pulls along them, the edges hold you against sliding sideways, A/D carve, W tuck, S brake, space charges a jump.
void skiPhys(int i, float carve, bool tuck, bool brake, bool jumpHeld, float dt) {
    Player& p = pl[i]; float g = T(T_S_GRAV); p.skiing = true; p.stance = 0; p.tuck = tuck; p.braking = brake; p.stanceF = approach(p.stanceF, tuck ? .55f : 0, dt * 3);
    p.skiYaw = wrapAngle(p.skiYaw + clampf(carve, -1, 1) * T(T_S_CARVE) * dt * (p.grounded ? 1.0f : .45f));
    { float lim = T(T_S_TURNMAX) * PI / 180, off = clampf(wrapAngle(p.skiYaw - PI), -lim, lim); p.skiYaw = wrapAngle(PI + off); }   // the skis can't point back up the hill (downhill is yaw pi)
    vec3 hd = V(sinf(p.skiYaw), 0, -cosf(p.skiYaw)), n = trueNormal(p.pos + V(0, .2f, 0));
    if (p.grounded) {
        vec3 v = p.vel - n * dot(p.vel, n), gt = V(0, -g, 0) - n * dot(V(0, -g, 0), n), h = norm(hd - n * dot(hd, n)), sd = norm(cross(n, h));
        float along = dot(v, h), lat = dot(v, sd);
        if (along < 0) along = -along * .3f;   // skis never run tail-first: a hard swing from one limit to the other scrubs speed instead of flipping you round
        along += dot(gt, h) * dt; lat += dot(gt, sd) * dt;
        float k = expf(-T(T_S_GRIP) * dt), lost = lat * (1 - k); lat *= k; along += fabsf(lost) * .6f * (along >= 0 ? 1.0f : -1.0f);   // the edges turn sideways speed into speed along the skis
        float spd = fabsf(along), drag = T(T_S_DRAG) * (tuck ? T(T_S_TUCK) : 1.0f) * spd * spd + .025f * g * n.y + (brake ? T(T_S_BRAKE) : 0);
        along = approach(along, 0, drag * dt); if (tuck && spd < 7) along += 3.5f * dt;   // skate off from a standstill
        p.vel = h * along + sd * lat;
        if (jumpHeld) { if (!p.charging) { p.charging = true; p.charge = 0; } p.charge = tmin(1.0f, p.charge + dt / tmax(.05f, T(T_S_CHARGE))); }
        else if (p.charging) { float jv = lerpf(T(T_S_JUMPMIN), T(T_S_JUMPMAX), p.charge); p.vel = p.vel + n * (jv * .4f) + V(0, jv * .6f, 0); p.grounded = false; p.charging = false; p.charge = 0; if (i == me) { if (au) au->ui(S_DASH, .3f, 1.3f); } else sound(S_DASH, p.pos, .5f, 10, 1.3f); }
    } else {
        p.vel.y -= g * dt; p.charging = jumpHeld && p.charging; if (!jumpHeld) p.charge = 0;
        float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z); if (hs > 1) { float a = wrapAngle(p.skiYaw - yawOf(p.vel)) * tmin(1.0f, 1.2f * dt); float c = cosf(a), s = sinf(a), vx = p.vel.x, vz = p.vel.z; p.vel.x = vx * c - vz * s; p.vel.z = vx * s + vz * c; }   // lean the line a little in the air, toward where the skis point (with yaw = atan2(x,-z) this is the +a rotation; the old sign swung it away and ran off to the far limit)
    }
    float sp = len(p.vel); if (sp > T(T_S_MAX)) p.vel = p.vel * (T(T_S_MAX) / sp);
    {   // the way you're actually travelling can't swing more than the turn limit off downhill either: no sliding backward, no carving back up
        float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z), lim = T(T_S_TURNMAX) * PI / 180;
        if (hs > .01f) { float off = wrapAngle(yawOf(V(p.vel.x, 0, p.vel.z)) - PI); if (fabsf(off) > lim) { float a = PI + clampf(off, -lim, lim); vec3 hd = V(sinf(a), 0, -cosf(a)); float keep = fabsf(off) > PI * .5f ? .6f : 1.0f; p.vel.x = hd.x * hs * keep; p.vel.z = hd.z * hs * keep; } }
        if (p.vel.z < 0) p.vel.z = 0;   // and never a step back up the fall line
    }
    vec3 d = p.vel * dt; p.pos = p.pos + untilt(d);
    vec3 q = p.pos; world.collide(q, .42f); float pushed = sqrtf((q.x - p.pos.x) * (q.x - p.pos.x) + (q.z - p.pos.z) * (q.z - p.pos.z));
    if (pushed > .015f) { if (sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z) > T(T_S_CRASH) && mine(i) && !phase) { p.pos = q; hurtMine(i, 1000, C_CRASH); return; } p.pos = q; p.vel = p.vel * .6f; }   // a tree, a rock, a crystal, the side of a kicker: at speed it kills you
    for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { vec3 e = -delta(pl[j].pos, p.pos); float l = sqrtf(e.x * e.x + e.z * e.z); if (l < .7f && l > 1e-4f && fabsf(e.y) < 1.5f) { p.pos.x += e.x / l * (.7f - l) * .5f; p.pos.z += e.z / l * (.7f - l) * .5f; } }
    float fl = world.floorAt(p.pos + V(0, .3f, 0)); bool was = p.grounded; n = trueNormal(p.pos + V(0, .2f, 0));
    if (p.pos.y <= fl) { if (!was) { if (i == me) { shake = tmax(shake, .25f); if (au) au->ui(S_THUD, .3f); } p.charge = 0; p.charging = false; } p.pos.y = fl; float vn = dot(p.vel, n); if (vn < 0) p.vel = p.vel - n * vn; p.grounded = true; }
    else if (was && p.pos.y < fl + .3f && dot(p.vel, n) < 1.0f) { p.pos.y = fl; float vn = dot(p.vel, n); if (vn < 0) p.vel = p.vel - n * vn; p.grounded = true; }
    else p.grounded = false;
    p.pos = canon(p.pos); anim(i, dt);
}
void skiLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; p.yaw = wrapAngle(c.yaw); p.pitch = clampf(c.pitch, -1.5f, 1.5f); p.weapon = W_RIFLE; p.scoped = p.aiming = p.holding = false;   // no scope on a rocket launcher
    skiPhys(i, c.side, c.fwd > .1f, c.fwd < -.1f, c.jumpHeld, dt); if (!p.alive) return;
    if (c.fire && now >= p.nextFire) fireRocket(i);   // hold to keep firing as it reloads
}
void skiBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.modeT -= dt;
    // the line: down the fall line, back toward the middle of the run, around whatever is ahead
    float off = wrapDelta(p.pos.x - runX(p.pos.z)), half = T(T_S_RUNW) * .5f * WORLD / 512; float want = yawOf(V(clampf(-off / (half * .6f), -1, 1) * .55f + sinf(now * .3f + i) * .15f, 0, 1));
    float best = want, bs = -1e9f; for (int k = 0; k < 7; k++) { float a = want + (k - 3) * .22f, sc = -fabsf((float)(k - 3)) * .2f; vec3 hd = V(sinf(a), 0, -cosf(a));
        for (float dd = 4; dd < 26; dd += 2.5f) { vec3 q = canon(p.pos + hd * dd); bool hit = false; world.nearby(q, 3, [&](const Prop& o) { if (o.shape == 6 || !o.shape) return; vec3 e = delta(q, o.pos); if (e.x * e.x + e.z * e.z < (o.r + 1.1f) * (o.r + 1.1f)) hit = true; }); if (hit) { sc -= (30 - dd) * .3f; break; } }
        if (sc > bs) { bs = sc; best = a; } }
    { float dg = ballDodge(i); if (dg != 0) { best = PI - dg * .9f; bs = 0; } }   // a giant snowball right behind: get out from in front of it (downhill is yaw pi; less than pi leans toward +x)
    float carve = clampf(wrapAngle(best - p.skiYaw) * 2.5f, -1, 1); bool tuck = bs > -1 && len(p.vel) < 36, brake = bs < -4 && len(p.vel) > 18;
    // the rifle: find someone, lead them, fire when the crosshair settles
    static const float E0[3] = { .05f, .032f, .02f }, REACT[3] = { 1.4f, .9f, .55f };
    if (b.senseT <= 0) { b.senseT = .2f + .003f * i; int tg = -1; float bd = 160; vec3 e = eye(p);
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 d = delta(eye(pl[j]) - V(0, .3f, 0), e); float L = len(d); if (L < bd && world.sees(e, e + d)) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * rnd(.6f, 1.3f); b.offY = cosf(a) * m; b.offP = sinf(a) * m * .6f; } }
    float wy = p.skiYaw, wp = -.05f; bool fire = false;
    if (b.target >= 0 && pl[b.target].alive) {
        Player& q = pl[b.target]; vec3 d = delta(q.pos + V(0, .3f, 0), eye(p)); d.y -= slope * d.z; float L = len(d); float tt = L / tmax(1.0f, T(T_S_RSPEED) + tmax(0.0f, dot(p.vel, d * (1 / tmax(L, .01f))))); vec3 a = d + q.vel * tt;   // rockets fly the aim line at launch speed plus your forward speed: lead the target; aim low for the splash
        b.onT += dt; float k = expf(-dt / (.8f * T(T_BOTREACT))); b.offY *= k; b.offP *= k; wy = yawOf(a) + b.offY; wp = pitchOf(a) + b.offP;
        float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch); if (b.onT > REACT[skill] * T(T_BOTREACT) && er < 1.5f / tmax(L, 1.0f) + .01f && L < 90 && now >= p.nextFire) fire = true;
    }
    p.scoped = false;
    float mt = 7 * dt; p.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); p.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.4f, 1.4f); p.weapon = W_RIFLE;
    bool jump = false; if (p.grounded && rnd() < dt * .08f) b.hookT = rnd(.1f, .35f); if (b.hookT > 0) { b.hookT -= dt; jump = true; }
    skiPhys(i, carve, tuck, brake, jump, dt); if (!p.alive) return;
    if (fire) { fireRocket(i); b.onT = 0; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * .8f; b.offY += cosf(a) * m; b.offP += fabsf(sinf(a)) * m; }
}

// ---------------------------------------------------------------- potark
void cubeGenerate(u32 seed) {
    cubeL = T(T_P_SIZE); world.seed = seed; world.map = MAP_HILLS; for (int i = 0; i < HN * HN; i++) world.h[i] = -1000; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    orbs.clear(); u32 r = seed * 2654435761u + 11u; if (!r) r = 1; int n = (int)T(T_P_ROCKS); float L = cubeL;
    static const vec3 TINT[6] = { {3.6f, 3.5f, 3.3f}, {3.4f, 1.6f, 1.0f}, {1.4f, 2.2f, 3.6f}, {3.6f, 2.8f, 1.2f}, {2.2f, 3.2f, 2.4f}, {3.0f, 1.6f, 3.0f} };   // marble, terracotta, ice, gold, jade, amethyst
    for (int k = 0; k < n * 30 && (int)orbs.size() < n; k++) {
        Orb o; o.c = V(rnd01(r) * L, rnd01(r) * L, rnd01(r) * L); o.r = 2.2f + rnd01(r) * rnd01(r) * L * .09f; o.yaw = rnd01(r) * 2 * PI; o.mesh = M_ROCK0 + (int)(rnd32(r) % 2); o.tint = TINT[rnd32(r) % 6]; bool ok = o.r * 2 + 6 < L;
        for (size_t j = 0; j < orbs.size() && ok; j++) if (len(dlt(orbs[j].c, o.c)) < orbs[j].r + o.r + 6) ok = false; if (ok) orbs.push_back(o);
    }
}
vec3 cubeSpawn(int self) {   // spread through the looping cube in all three directions, then out of any rock
    float f[3]; spreadPoint(usedCount(), slotOf(self), 3, roundSeed, f); vec3 base = V(f[0] * cubeL, f[1] * cubeL, f[2] * cubeL);
    u32 r = roundSeed * 747796405u + (u32)self * 2891336453u + 1u; if (!r) r = 1;
    for (int k = 0; k < 80; k++) { float s = k * .35f; vec3 p = base + V(rnd01(r) - .5f, rnd01(r) - .5f, rnd01(r) - .5f) * (2 * s); p = V(fmodf(p.x + cubeL, cubeL), fmodf(p.y + cubeL, cubeL), fmodf(p.z + cubeL, cubeL));
        bool ok = true; for (size_t j = 0; j < orbs.size() && ok; j++) if (len(dlt(p, orbs[j].c)) < orbs[j].r + 3) ok = false; if (ok) return p; }
    return base;
}
static void orthoXf(Xf& o) { o.z = norm(o.z); o.x = norm(cross(o.y, o.z)); o.y = cross(o.z, o.x); }
void oriToAngles(Player& p) { vec3 f = -p.ori.z; p.yaw = yawOf(f); p.pitch = pitchOf(f); Xf b = xfLook(V(0, 0, 0), p.yaw, p.pitch); p.roll = atan2f(dot(p.ori.y, b.x), dot(p.ori.y, b.y)); }
void remoteOri(Player& p) { vec3 f = dirFrom(p.yaw, p.pitch); Xf b = xfLook(V(0, 0, 0), p.yaw, p.pitch); p.ori.x = rotAxis(b.x, f, p.roll); p.ori.y = rotAxis(b.y, f, p.roll); p.ori.z = b.z; }
void cubeTurn(Player& p, float dyaw, float dpitch, float droll) {   // all in the ship's own frame: there is no up in here
    Xf& o = p.ori; if (dyaw != 0) { o.x = rotAxis(o.x, o.y, -dyaw); o.z = rotAxis(o.z, o.y, -dyaw); } if (dpitch != 0) { o.y = rotAxis(o.y, o.x, dpitch); o.z = rotAxis(o.z, o.x, dpitch); }
    if (droll != 0) { vec3 f = -o.z; o.x = rotAxis(o.x, f, droll); o.y = rotAxis(o.y, f, droll); } orthoXf(o); oriToAngles(p);
}
void cubeLook(int i, const Cmd& c, float dt) { cubeTurn(pl[i], c.dyaw, c.dpitch, c.rollIn * 2.4f * dt); }
void cubeFly(int i, float fwd, float side, float up, bool boost, float dt) {
    Player& p = pl[i]; vec3 f = -p.ori.z, r = p.ori.x, u = p.ori.y, w = f * fwd + r * side + u * up; float wl = len(w); if (wl > 1) w = w * (1 / wl);
    p.vel = p.vel + w * (T(T_P_THRUST) * dt); p.vel = p.vel * expf(-T(T_P_DRAG) * dt); p.thrustV = w;
    p.boostCd -= dt; if (boost && p.boostCd <= 0) { p.vel = p.vel + (wl > .1f ? norm(w) : f) * T(T_P_BOOST); p.boostCd = T(T_P_BOOSTCD); if (i == me) { if (au) au->ui(S_DASH, .5f, .8f); shake = tmax(shake, .3f); } else sound(S_DASH, p.pos, .7f, 14, .8f); }
    p.pos = p.pos + p.vel * dt;
    for (size_t k = 0; k < orbs.size(); k++) { const Orb& o = orbs[k]; vec3 d = dlt(p.pos, o.c); float L = len(d), R = o.r * .9f + .9f; if (L < R && L > 1e-4f) { vec3 nn = d * (1 / L); p.pos = p.pos + nn * (R - L); float vn = dot(p.vel, nn); if (vn < 0) { p.vel = p.vel - nn * (vn * 1.6f); if (vn < -6) sound(S_STONE, p.pos, .6f, 10, .7f); } } }
    for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { vec3 d = dlt(p.pos, pl[j].pos); float L = len(d); if (L < 1.8f && L > 1e-4f) p.pos = p.pos + d * ((1.8f - L) / L * .5f); }
    p.pos = can(p.pos); p.railT -= dt;
}
void cubeLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; cubeLook(i, c, dt); p.zoomF = damp(p.zoomF, c.scope ? 1.0f : 0.0f, 14, dt); cubeFly(i, c.fwd, c.side, c.up, c.boost, dt);
    if (c.fire && p.railT <= 0 && !phase) fireRail(i);
}
// ray against every copy of a sphere along it: the nearest hit, or -1
float rayWrapped(vec3 a, vec3 d, float range, vec3 c, float R) const {
    vec3 base = dlt(c, a); int n = (int)ceilf(range / cubeL) + 1; float best = -1;
    for (int x = -n; x <= n; x++) for (int y = -n; y <= n; y++) for (int z = -n; z <= n; z++) {
        vec3 rel = base + V(x * cubeL, y * cubeL, z * cubeL); float t = dot(rel, d); if (t < -R || t > range + R) continue; float q = dot(rel, rel) - t * t; if (q > R * R) continue;
        float t0 = t - sqrtf(R * R - q); if (t0 < 0) t0 = 0; if (t0 <= range && (best < 0 || t0 < best)) best = t0; }
    return best;
}
float railTrace(vec3 a, vec3 d, float range, int skip, int& who) const {
    float best = range; who = -1;
    for (size_t k = 0; k < orbs.size(); k++) { float t = rayWrapped(a, d, best, orbs[k].c, orbs[k].r * .85f); if (t >= 0 && t < best) best = t; }
    for (int j = 0; j < MAXP; j++) { if (j == skip || !pl[j].used || !pl[j].alive) continue; float t = rayWrapped(a, d, best, pl[j].pos, 1.05f); if (t >= 0 && t < best) { best = t; who = j; } }
    return best;
}
void addRail(int i, vec3 a, vec3 d, float L) {
    Rail r = { a, d, L, 0, i }; if (rails.size() < 64) rails.push_back(r); Flash f = { a + d * .9f, 0, .8f }; flashes.push_back(f);
    if (i == me) { if (au) au->ui(S_ZAP, .55f, 1.7f); } else sound(S_ZAP, a, 1.3f, 30, 1.7f);
    vec3 e = a + d * L; for (int k = 0; k < 14; k++) { Part q = {}; q.p = e; q.v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * rnd(2, 8); q.life = rnd(.2f, .6f); q.size = .05f; q.grav = 0; q.col = V(.6f, 1.0f, 1.6f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
}
void fireRail(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || p.railT > 0) return; p.railT = railReload(); vec3 a = p.pos, d = norm(-p.ori.z); int who; float L = railTrace(a, d, T(T_P_RANGE), i, who);
    addRail(i, a, d, L); Msg m; m.w8(E_RAIL); m.w8(i); m.wv(a); m.wv(d); m.wf(L); emitEvent(m, -1); if (i == me) { shake = tmax(shake, .35f); statShots++; }
    if (who >= 0) { if (role == R_CLIENT) { Msg h; h.w8(E_HIT); h.w8(who); h.w8(C_RAIL); h.wv(d); h.wf(L); h.w16(roundNo); emitEvent(h, -1); } else hostKill(who, i, C_RAIL, d, L); }
}
void stepRails(float dt) { for (size_t k = 0; k < rails.size();) { rails[k].age += dt; if (rails[k].age > .9f) { rails[k] = rails.back(); rails.pop_back(); } else k++; } }
void shipBurst(vec3 at, vec3 vel) {
    noteBlast(at); Flash f = { at, 0, 2.5f }; flashes.push_back(f); sound(S_BOOM, at, 1.5f, 40, 1.2f);
    for (int k = 0; k < 60; k++) { Part q = {}; q.p = at; q.v = vel * .4f + norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))) * rnd(3, 16); q.life = rnd(.3f, .9f); q.size = .05f; q.grav = 0; q.col = V(1.5f, .8f, .35f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
    for (int k = 0; k < 26; k++) { Part q = {}; q.p = at + V(rnd(-.5f, .5f), rnd(-.5f, .5f), rnd(-.5f, .5f)); q.v = vel * .3f + V(rnd(-2, 2), rnd(-2, 2), rnd(-2, 2)); q.life = rnd(1.2f, 2.6f); q.size = .35f; q.grow = 1.5f; q.grav = 0; q.col = V(.16f, .12f, .14f); q.a = .55f; q.heat = .6f; parts.push_back(q); }
}
void cubeBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt;
    static const float E0[3] = { .16f, .11f, .075f }, REACT[3] = { 1.6f, 1.15f, .8f };   // eased right off: wide misses that settle slowly, slow to pull the trigger
    if (b.senseT <= 0) { b.senseT = .45f + .003f * i; int tg = -1; float bd = 1e9f;
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 d = dlt(pl[j].pos, p.pos); float L = len(d); int w; float t = railTrace(p.pos, d * (1 / tmax(L, .01f)), L + 2, i, w); bool clear = w == j || t >= L - 1.2f; float sc = L + (clear ? 0 : 40); if (sc < bd) { bd = sc; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); } }
    vec3 f = -p.ori.z, want = f; float fwd = .3f, side = 0, up = 0; bool fire = false, boost = false;
    if (b.target >= 0 && pl[b.target].alive) {
        Player& q = pl[b.target]; vec3 d = dlt(q.pos, p.pos); float L = len(d); vec3 dn = d * (1 / tmax(L, .01f)); b.onT += dt; float k = expf(-dt / (2.4f * T(T_BOTREACT))); b.offY *= k; b.offP *= k;
        want = norm(dn + p.ori.x * b.offY + p.ori.y * b.offP);
        fwd = L > 28 ? 1.0f : L < 12 ? -.6f : .2f; if (b.strafeT <= 0) { b.strafe = rnd() < .5f ? -1.0f : 1.0f; b.strafeT = rnd(.6f, 1.8f); b.scanDir = rnd(-1, 1); } side = b.strafe; up = b.scanDir;
        int w; float t = railTrace(p.pos, f, L + 2, i, w); if (w == b.target && b.onT > REACT[skill] * T(T_BOTREACT) * (sudden() ? .3f : 1.0f) && p.railT <= 0 && rnd() < dt * (sudden() ? 6.0f : 2.2f)) fire = true; (void)t;   // and even lined up they hesitate
        if (L > 40 && p.boostCd <= 0 && rnd() < dt) boost = true;
    } else { vec3 g = dlt(b.goal, p.pos); if (len(g) < 6 || b.modeT <= 0) { b.goal = V(rnd() * cubeL, rnd() * cubeL, rnd() * cubeL); b.modeT = rnd(4, 9); } b.modeT -= dt; want = norm(g); fwd = .8f; }
    for (size_t k = 0; k < orbs.size(); k++) { vec3 d = dlt(orbs[k].c, p.pos); float t = dot(d, f); if (t > 0 && t < orbs[k].r + 9) { vec3 off = d - f * t; if (len(off) < orbs[k].r + 2) { up = dot(off, p.ori.y) > 0 ? -1.0f : 1.0f; fwd = tmin(fwd, .3f); } } }
    float ang = acosf(clampf(dot(f, want), -1, 1)), mx = (p.bot ? 1.5f : 2.6f) * T(T_P_TURN) * dt; if (ang > 1e-4f) { vec3 ax = norm(cross(f, want)); float a = tmin(ang, mx); p.ori.x = rotAxis(p.ori.x, ax, a); p.ori.y = rotAxis(p.ori.y, ax, a); p.ori.z = rotAxis(p.ori.z, ax, a); orthoXf(p.ori); }
    oriToAngles(p); cubeFly(i, fwd, side, up, boost, dt); if (fire) { fireRail(i); b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); }
}

// ---------------------------------------------------------------- moons: one moon with everybody on it, and frisbees that never land.
// A frisbee flies at a fixed height round a great circle, so it comes back round for ever; the only defence is to jump over it. Caught standing or
// coming down it knocks you dead where you are; caught on the way up it catapults you into orbit, where you stay.
// p.ori is the view (as in potark: x right, y up, z back), p.upV the body's up. The two share x, so looking up and down never rolls the body.
static constexpr float DISC_REACH = .42f;   // how near a frisbee's middle has to pass to touch you
std::vector<Disc> discs;
static vec3 ballPoint(int n, int k, u32 seed) {   // n points as far apart as they go on a unit ball: they push each other round until they settle. The same on every machine
    vec3 p[MAXP], f[MAXP]; n = tmin(tmax(n, 1), MAXP); k %= n; for (int i = 0; i < n; i++) { float y = 1 - (2 * i + 1) / (float)n, q = sqrtf(tmax(0.0f, 1 - y * y)), a = i * 2.39996f; p[i] = V(cosf(a) * q, y, sinf(a) * q); }
    for (int it = 0; it < 500; it++) { for (int i = 0; i < n; i++) { f[i] = V(0, 0, 0); for (int j = 0; j < n; j++) if (j != i) { vec3 d = p[i] - p[j]; float l = tmax(len(d), .05f); f[i] = f[i] + d * (1 / (l * l * l)); } } for (int i = 0; i < n; i++) p[i] = norm(p[i] + f[i] * .06f); }
    u32 r = seed * 747796405u + 5u; if (!r) r = 1; rnd32(r); vec3 ax = norm(V(rnd01(r) - .5f, rnd01(r) - .5f, rnd01(r) - .5f) + V(0, .01f, 0)); return norm(rotAxis(p[k], ax, rnd01(r) * 2 * PI));
}
void moonGenerate(u32 seed) {
    cubeL = 400; /* only so nothing wraps anywhere you could see it */ world.seed = seed; world.map = MAP_HILLS; for (int i = 0; i < HN * HN; i++) world.h[i] = -1000; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    static const vec3 TINT[6] = { {1.5f, 1.45f, 1.4f}, {1.7f, 1.05f, .8f}, {1.0f, 1.3f, 1.75f}, {1.7f, 1.45f, .95f}, {1.05f, 1.6f, 1.2f}, {1.45f, 1.1f, 1.7f} };   // chalk, rust, ice, sand, mint, lilac
    orbs.clear(); u32 r = seed * 2654435761u + 77u; if (!r) r = 1; Orb o; o.c = V(cubeL * .5f, cubeL * .5f, cubeL * .5f); o.r = T(T_O_RADIUS) * clampf(sqrtf(usedCount() / 8.0f), .6f, 1);   /* the same ground each, down to a point */
    o.yaw = rnd01(r) * 2 * PI; o.mesh = M_MOON; o.tint = TINT[(seed >> 4) % 6]; orbs.push_back(o); moonR0.assign(1, o.r);
}
struct Heavens { vec3 sun, giant, small_, ring, plane, core; float rg, rs; int scheme; };   // what hangs in the sky this round: directions, the size of the two planets (a sine), the giant's ring axis, the galaxy's plane and its bright middle, and which set of colours
Heavens heavens() const {   // from the round's seed, so everybody sees the same
    Heavens h; u32 r = roundSeed * 1597334677u + 41u; if (!r) r = 1; rnd32(r); rnd32(r); h.sun = norm(V(-.52f, .45f, -.72f)); /* the same light as daylight() in the shaders */ h.rg = .36f; h.rs = .15f;
    vec3 a = norm(cross(h.sun, V(.2f, 1, .1f))); a = rotAxis(a, h.sun, rnd01(r) * 2 * PI); vec3 b = rotAxis(a, h.sun, rnd01(r) < .5f ? 2.2f : -2.2f);
    h.giant = norm(a * .90f - h.sun * .42f); h.small_ = norm(b * .97f + h.sun * .18f);   // the giant nearly full with its night side showing, the little one half lit, far enough apart that one of them is nearly always up
    vec3 t = norm(cross(h.giant, V(.3f, .5f, .8f))); t = rotAxis(t, h.giant, rnd01(r) * 2 * PI); h.ring = norm(t + h.giant * .30f);   // tipped enough to see the rings open
    vec3 g = rotAxis(t, h.giant, .9f); h.plane = norm(g + h.giant * .16f); h.core = rotAxis(norm(h.giant - h.plane * dot(h.giant, h.plane)), h.plane, rnd01(r) < .5f ? .85f : -.85f); h.scheme = (int)(rnd32(r) >> 8) % 3; return h;   // the galaxy runs past behind the giant
}
vec3 moonSpawn(int self) { if (orbs.empty()) return V(cubeL * .5f, cubeL * .5f, cubeL * .5f); return orbs[0].c + ballPoint(usedCount(), slotOf(self), roundSeed) * (orbs[0].r + .9f); }   // everybody equally far from everybody
int moonNear(vec3 p, vec3& n, float& surf) const {   // the moon whose surface is nearest, the way out of it, and how far above it
    int best = -1; float bs = 1e9f; n = V(0, 1, 0); for (size_t k = 0; k < orbs.size(); k++) { vec3 d = dlt(p, orbs[k].c); float L = len(d), s = L - orbs[k].r; if (s < bs && L > 1e-4f) { bs = s; best = (int)k; n = d * (1 / L); } }
    surf = bs; return best;
}
vec3 moonPull(vec3 p) const { vec3 n; float s; return moonNear(p, n, s) < 0 ? V(0, 0, 0) : n * -T(T_O_GRAV); }
bool moonHit(vec3 p, float rad, int& k, vec3& n) const { float s; k = moonNear(p, n, s); return k >= 0 && s < rad; }
void moonOrtho(Player& p) {   // keep the view square to the body: its right-hand axis stays level on the moon
    Xf& o = p.ori; vec3 U = norm(p.upV), f = norm(-o.z), x = cross(f, U); float xl = len(x);
    x = xl > 1e-3f ? x * (1 / xl) : norm(o.x - U * dot(o.x, U)); o.x = x; o.z = -f; o.y = cross(o.z, o.x); p.upV = U;
}
void moonLook(int i, float dyaw, float dpitch) {
    Player& p = pl[i]; Xf& o = p.ori; vec3 U = p.upV;
    if (dyaw != 0) { o.x = rotAxis(o.x, U, -dyaw); o.y = rotAxis(o.y, U, -dyaw); o.z = rotAxis(o.z, U, -dyaw); }
    float pc = asinf(clampf(dot(-o.z, U), -1, 1)), pn = clampf(pc + dpitch, -1.45f, 1.45f), dp = pn - pc;
    if (dp != 0) { o.y = rotAxis(o.y, o.x, dp); o.z = rotAxis(o.z, o.x, dp); }
    moonOrtho(p); oriToAngles(p);
}
void moonAlign(Player& p, vec3 n, float rate, float dt) {   // turn the body (and the view with it) so its up comes round to n
    vec3 U = p.upV, ax = cross(U, n); float s = len(ax), c = dot(U, n), ang = atan2f(s, c); if (ang < 1e-4f) return;
    ax = s > 1e-5f ? ax * (1 / s) : p.ori.x; float a = tmin(ang, rate * dt);
    p.ori.x = rotAxis(p.ori.x, ax, a); p.ori.y = rotAxis(p.ori.y, ax, a); p.ori.z = rotAxis(p.ori.z, ax, a); p.upV = norm(rotAxis(U, ax, a)); moonOrtho(p); oriToAngles(p);
}
void moonPlace(int i, float yaw) {   // set down on the nearest moon, upright, facing round it
    Player& p = pl[i]; vec3 n; float s; int k = moonNear(p.pos, n, s); if (k < 0) return;
    vec3 ref = fabsf(n.y) < .9f ? V(0, 1, 0) : V(1, 0, 0), t0 = norm(cross(ref, n)), t1 = cross(n, t0), f = t0 * cosf(yaw) + t1 * sinf(yaw);
    { vec3 g = heavens().giant; g = g - n * dot(g, n); if (len(g) > .1f) f = norm(g); }   // everybody starts looking toward the giant planet
    p.upV = n; p.ori.x = norm(cross(f, n)); p.ori.z = -f; p.ori.y = n; p.home = k; p.grounded = true; p.vel = V(0, 0, 0); p.fuel = 1; p.pos = can(orbs[k].c + n * (orbs[k].r + .9f)); oriToAngles(p);
}
void moonMove(int i, float fwd, float side, bool jump, bool sprint, float dt) {
    Player& p = pl[i]; vec3 n; float s; int k = moonNear(p.pos, n, s); if (k < 0) return; moonAlign(p, n, 40, dt);
    vec3 rt = p.ori.x, ft = cross(p.upV, rt), want = ft * fwd + rt * side; float wl = len(want), sp = T(T_O_WALK) * (sprint ? 1.6f : 1.0f); if (wl > 1) want = want * (1 / wl);
    if (jump && p.grounded) { p.grounded = false; p.vel = p.vel - n * dot(p.vel, n) + n * T(T_O_JUMP); if (i == me) { if (au) au->ui(S_DASH, .22f, 1.2f); } else sound(S_DASH, p.pos, .3f, 6, 1.2f); }
    if (p.grounded) {
        vec3 vt = p.vel - n * dot(p.vel, n); vt = vt + (want * sp - vt) * tmin(1.0f, dt * 10); p.vel = vt;
        float hs = len(vt); p.phase += (hs > 5 ? 5 + (hs - 5) * .45f : hs) * dt * 1.9f;
        p.stepAcc += hs * dt; if (p.stepAcc > (hs > 6 ? 2.2f : 1.5f)) { p.stepAcc = 0; if (i == me) { if (au) au->ui(S_STEP0 + (rnd32(g_rng) % 3), .12f, rnd(.85f, 1.15f)); } else sound(S_STEP0 + (rnd32(g_rng) % 3), p.pos, .3f, 5, rnd(.85f, 1.15f)); }
    } else {
        vec3 vt = p.vel - n * dot(p.vel, n); p.vel = p.vel - n * ((T(T_O_GRAV) + dot(vt, vt) / (orbs[k].r + s)) * dt);   // the second part bends your path round the moon, so a running jump is exactly as high as a standing one
        if (wl > .05f) p.vel = p.vel + (want * sp - vt) * tmin(1.0f, dt * 2);
    }
    float vs = len(p.vel); if (vs > 40) p.vel = p.vel * (40 / vs);
    p.pos = p.pos + p.vel * dt;
    k = moonNear(p.pos, n, s);
    if (k >= 0) {
        const Orb& o = orbs[k]; float vn = dot(p.vel, n);
        if (p.grounded && k == p.home) { p.pos = o.c + n * (o.r + .9f); p.vel = p.vel - n * vn; }   // walking: held to the ground as it curves away
        else if (s < .9f && (vn <= 0 || p.grounded)) {   // touching down
            if (vn < -2) sound(S_THUD, p.pos, .25f, 6, 1.3f);
            p.grounded = true; p.home = k; p.pos = o.c + n * (o.r + .9f); p.vel = p.vel - n * vn; moonAlign(p, n, 99, 1);
        } else if (s < .55f) { p.pos = o.c + n * (o.r + .55f); if (vn < 0) p.vel = p.vel - n * vn; }
        else if (p.grounded) p.grounded = false;
    }
    for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { vec3 d = dlt(p.pos, pl[j].pos); float L = len(d); if (L < .7f && L > 1e-4f) p.pos = p.pos + d * ((.7f - L) / L * .5f); }
    p.pos = can(p.pos); p.kickAnim = tmax(0.0f, p.kickAnim - dt * 3);
}
// ---- the frisbees. One is all there is to know about it when it's thrown, so every machine flies the same ones from a single message
float discH(const Disc& q, float age) const { return lerpf(q.h0, T(T_O_HEIGHT), smooth(0, .45f, age)); }   // out of the hand it settles to the height they all fly at
vec3 discAt(const Disc& q, float back = 0) const {   // back: where it was that many metres ago (for the trail)
    if (orbs.empty()) return V(0, 0, 0); const Orb& o = orbs[0]; return can(o.c + rotAxis(q.d, q.n, q.a - back / o.r) * (o.r + discH(q, q.age - back / tmax(1.0f, T(T_O_KSPEED))))); }
void addDisc(int i, vec3 n, vec3 d, float h0) {
    Disc q = { norm(n), norm(d), 0, clampf(h0, 0, 8), 0, 0, i }; if (discs.size() >= 240) discs.erase(discs.begin()); discs.push_back(q); pl[i].kickAnim = 1;
    if (i == me) { if (au) au->ui(S_THROW, .5f, rnd(.75f, .85f)); } else sound(S_THROW, discAt(q), .7f, 18, rnd(.75f, .85f)); }
void moonThrow(int i) {   // only the way you're facing counts, not up or down
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || now < p.nextFire || orbs.empty()) return; p.nextFire = now + moonRate(); const Orb& o = orbs[0];
    vec3 r = dlt(p.pos, o.c), u = norm(r), f = cross(u, p.ori.x), n = norm(cross(u, f)), d = rotAxis(u, n, .45f / o.r); float h0 = len(r) - .9f - o.r + 1.3f;
    addDisc(i, n, d, h0); Msg m; m.w8(E_DISC); m.w8(i); m.wv(n); m.wv(d); m.wf(h0); m.w16(roundNo); emitEvent(m, -1); if (i == me) statShots++;
}
void discKill(int v, int k, bool rising, vec3 dir) {   // whoever is hit decides it on their own machine: what you saw is what got you
    if (role != R_CLIENT) { hostKill(v, k, rising ? C_ORBIT : C_DISC, dir, 0); return; }
    if (pl[v].hazSent) return; pl[v].hazSent = true; Msg m; m.w8(E_DISCHIT); m.w8(k); m.w8(rising ? 1 : 0); m.wv(dir); m.w16(roundNo); emitEvent(m, -1);
}
void moonStep(float dt) {
    if (orbs.empty()) return; const Orb& o = orbs[0]; float sp = T(T_O_KSPEED); vec3 ear = eye(pl[me]);
    for (size_t k = 0; k < discs.size(); k++) {
        Disc& q = discs[k]; vec3 a = discAt(q); q.age += dt; q.a = fmodf(q.a + sp * dt / o.r, 2 * PI); vec3 b = discAt(q), st = dlt(b, a); float h = discH(q, q.age);
        if ((q.snd -= dt) <= 0) { q.snd = .27f; float d = len(dlt(b, ear)); if (d < 10 && (q.owner != me || q.age > 1)) sound(S_THROW, b, .55f * (1 - d / 12), 5, .55f); }   // it whirrs, so you can hear the ones behind you
        if (rstate != RS_PLAY) continue;
        for (int i = 0; i < MAXP; i++) { const Player& p = pl[i]; if (!p.used || !p.alive || !mine(i) || (i == q.owner && q.age < .6f)) continue;
            vec3 r = dlt(p.pos, o.c), u = norm(r); float feet = len(r) - .9f - o.r; if (feet > h - .02f || feet + 1.78f < h) continue;   // over it (or, thrown from high up, under it)
            vec3 e = dlt(p.pos, a), s; if (dot(e, e) > 16) continue; /* near, and not straight through the moon from here either */ s = st - u * dot(st, u); e = e - u * dot(e, u); float sl = dot(s, s), t = sl > 1e-9f ? clampf(dot(e, s) / sl, 0, 1) : 0; if (len(e - s * t) > DISC_REACH) continue;
            discKill(i, q.owner, !p.grounded && dot(p.vel, u) > .3f, norm(s)); }
    }
    for (size_t k = 0; k < corpses.size(); k++) { const Corpse& c = corpses[k]; if (c.rag.orbit <= 0 || c.age > 2.2f || rnd() > dt * 45) continue;   // a trail of smoke behind whoever just left
        Part w = {}; w.p = c.rag.p[0] + V(rnd(-.1f, .1f), rnd(-.1f, .1f), rnd(-.1f, .1f)); w.v = V(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(-.3f, .3f)); w.life = rnd(.8f, 1.6f); w.size = .12f; w.grow = 1.1f; w.col = V(.80f, .78f, .76f); w.a = .4f; w.heat = .3f; parts.push_back(w); }
}
void moonLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; moonLook(i, c.dyaw, c.dpitch); p.charge = c.jump ? .13f : tmax(0.0f, p.charge - dt); bool jump = p.charge > 0 && p.grounded; if (jump) p.charge = 0;   // pressed just before landing still counts
    moonMove(i, c.fwd, c.side, jump, c.sprint, dt); p.weapon = W_PISTOL; p.scoped = p.aiming = false; if (c.fire) moonThrow(i);
}
void moonRemote(int i, float dt) {   // someone else's: the view from their angles, the body upright on the moon
    Player& p = pl[i]; remoteOri(p); vec3 n; float s; if (moonNear(p.pos, n, s) >= 0) { p.upV = n; p.home = 0; }
    vec3 vt = p.vel - p.upV * dot(p.vel, p.upV); float hs = p.grounded ? len(vt) : 0; p.phase += (hs > 5 ? 5 + (hs - 5) * .45f : hs) * dt * 1.9f;
    p.kickAnim = tmax(0.0f, p.kickAnim - dt * 3);
}
float discDue(int i, bool& behind) const {   // bots: seconds until the next frisbee that will pass through here, 9 if none is near
    const Player& p = pl[i]; const Orb& o = orbs[0]; vec3 u = norm(dlt(p.pos, o.c)); float best = 9, sp = T(T_O_KSPEED);
    for (size_t k = 0; k < discs.size(); k++) { const Disc& q = discs[k]; if (q.owner == i && q.age < .6f) continue; float off = dot(u, q.n); if (fabsf(off) * o.r > 6) continue;
        vec3 at = rotAxis(q.d, q.n, q.a), pr = norm(u - q.n * off), go = cross(q.n, pr); float ph = atan2f(dot(cross(at, pr), q.n), dot(at, pr)); if (ph < 0) ph += 2 * PI;
        float t = ph * o.r / tmax(2.0f, sp - dot(p.vel, go)); if (t < best && fabsf(off * o.r + dot(p.vel, q.n) * t) < DISC_REACH + .3f) { best = t; behind = dot(go, -p.ori.z) > .2f; } }
    return best;
}
int moonThreats(const Player& p, float tx, float ty, float* an, float* am, int mx) const {   // the frisbees whose circle runs through where p stands, coming, near enough, and off the screen (tx, ty: half its size at 1 m): which way round from straight ahead (right is plus) and how close, 0..1
    if (orbs.empty()) return 0; const Orb& o = orbs[0]; vec3 u = norm(dlt(p.pos, o.c)), ey = eye(p), ft = cross(u, p.ori.x); float range = T(T_O_WARN); int n = 0;
    for (size_t k = 0; k < discs.size() && n < mx; k++) { const Disc& q = discs[k]; if (q.owner >= 0 && q.owner < MAXP && &pl[q.owner] == &p && q.age < .6f) continue;
        float off = dot(u, q.n); if (fabsf(off) * o.r > DISC_REACH + .2f) continue;   // not in line with you
        vec3 at = rotAxis(q.d, q.n, q.a), pr = norm(u - q.n * off), go = cross(q.n, pr); float ph = atan2f(dot(cross(at, pr), q.n), dot(at, pr)); if (ph < 0) ph += 2 * PI; float far_ = ph * o.r; if (far_ > range) continue;
        vec3 r = dlt(discAt(q), ey); float z = -dot(r, p.ori.z); if (z > .05f && fabsf(dot(r, p.ori.x)) < z * tx && fabsf(dot(r, p.ori.y)) < z * ty) continue;   // on the screen
        an[n] = atan2f(-dot(go, p.ori.x), -dot(go, ft)); am[n++] = 1 - far_ / tmax(range, .1f); }
    return n;
}
void moonBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; if (orbs.empty()) return; b.senseT -= dt; b.strafeT -= dt; b.modeT -= dt; b.cool -= dt;
    static const float AIM[3] = { .16f, .10f, .06f }, SLOP[3] = { .46f, .39f, .30f }, MISS[3] = { .07f, .04f, .015f }, LAZY[3] = { 1.6f, 1.2f, .9f };
    const Orb& o = orbs[0]; vec3 u = norm(dlt(p.pos, o.c)), want = cross(u, p.ori.x); float fwd = 0, side = 0; bool jump = false;
    if (b.senseT <= 0) { b.senseT = .5f + .01f * i; int tg = -1; float bd = 1e9f; for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; float L = len(dlt(pl[j].pos, p.pos)) + rnd(0, 6); if (L < bd) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.offY = rnd(-1, 1) * AIM[skill] * T(T_BOTAIM); } }
    if (p.grounded && !b.wantStance && b.cool <= 0) {   // something coming? jump about half a second before it's here, give or take; now and then it isn't noticed at all
        bool behind = false; float t = discDue(i, behind); if (t < .95f) { if (rnd() < MISS[skill] * (behind ? 2.0f : 1.0f)) b.cool = t + .2f; else { b.wantStance = 1; b.hookT = tmax(0.0f, t - .5f + rnd(-1, 1) * SLOP[skill]); } } }
    if (b.wantStance && (b.hookT -= dt) <= 0) { jump = p.grounded; b.wantStance = 0; b.cool = .05f; }
    if (b.strafeT <= 0 && !b.wantStance) { /* no swerving once you've picked your moment */ b.strafe = rnd() < .35f ? 0.0f : (rnd() < .5f ? -1.0f : 1.0f); b.strafeT = rnd(.6f, 1.8f); }
    if (b.target >= 0 && pl[b.target].alive) {
        const Player& q = pl[b.target]; vec3 tu = norm(dlt(q.pos, o.c)); float arc = acosf(clampf(dot(tu, u), -1, 1)) * o.r; tu = norm(dlt(q.pos, o.c) + q.vel * (arc / tmax(1.0f, T(T_O_KSPEED)))); vec3 g = tu - u * dot(tu, u); if (len(g) > 1e-3f) want = norm(g);
        want = norm(want + p.ori.x * b.offY); fwd = arc > 11 ? 1.0f : arc < 5 ? -.6f : 0; side = b.strafe;
    } else { fwd = 1; side = b.strafe * .5f; }
    vec3 rt = p.ori.x, ft = cross(p.upV, rt); float er = atan2f(dot(want, rt), dot(want, ft)), tr = 3.2f * dt, dp = -.06f - asinf(clampf(dot(-p.ori.z, p.upV), -1, 1));
    moonLook(i, clampf(er, -tr, tr), clampf(dp, -tr, tr)); moonMove(i, fwd, side, jump, false, dt); p.weapon = W_PISTOL;
    if (b.target >= 0 && fabsf(er) < .08f && b.modeT <= 0 && playT > .5f + .35f * (i & 3) && now >= p.nextFire) { moonThrow(i); b.modeT = rnd(.2f, 1.4f) * LAZY[skill]; b.offY = rnd(-1, 1) * AIM[skill] * T(T_BOTAIM); }
}

// ---------------------------------------------------------------- murk: everybody starts on a ring around one spot, so the fight finds you fast
void murkCentre(u32 seed) {
    u32 r = seed * 2654435761u + 99u; if (!r) r = 1; murkC = V(256, world.height(256, 256), 256);
    for (int k = 0; k < 200; k++) { float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD; if (world.normal(x, z).y < .93f) continue; murkC = V(x, world.height(x, z), z); break; }
}
// Every machine knows where everyone will start (the same lattice murkSpawn uses), so each clears the same ground: no wire, stakes or acid
// within 14 m of a start, nothing solid within 4 m. Nobody spawns in the wire or runs straight into it.
void murkClearStarts() {
    int n = usedCount(); for (int k = 0; k < n; k++) { float f[2]; spreadPoint(n, k, 2, roundSeed, f); world.clearAround(V(f[0] * WORLD, 0, f[1] * WORLD), 14, 4); }
}
vec3 murkSpawn(int self) {   // spread over the whole looping map, then the nearest dry, flat, open ground (a slowly widening spiral)
    float f[2]; spreadPoint(usedCount(), slotOf(self), 2, roundSeed, f); vec3 base = V(f[0] * WORLD, 0, f[1] * WORLD);
    for (int k = 0; k < 400; k++) { float a = k * 2.39996f, rr = sqrtf((float)k) * 2.2f; vec3 p = canon(base + V(cosf(a) * rr, 0, sinf(a) * rr)); p.y = world.height(p.x, p.z);
        if (world.normal(p.x, p.z).y < .85f || world.poolAt(p) >= 0) continue; vec3 q = p; world.collide(q, .6f); if (len(delta(q, p)) > .01f) continue; return p; }
    vec3 p = canon(base); p.y = world.height(p.x, p.z); return p;
}

// ---------------------------------------------------------------- spires: a ring of tall towers, one each, and grenade launchers
void towerGenerate(u32 seed) {
    mapId = MAP_HILLS; world.generate(seed, MAP_HILLS);   // hell: the hills pressed nearly flat into a lava sea, nothing standing on it but the spires
    for (int i = 0; i < HN * HN; i++) world.h[i] *= .12f; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    towerN = (int)clampf((float)(seed & 15), 2, (float)MAXP);
    u32 tr = seed * 2654435761u + 977u; if (!tr) tr = 1; float spread = 1.0f + 1.4f * rnd01(tr);   // each round its own ring: the gap runs from the tuned one to 2.4x it
    float gap = T(T_T_GAP) * spread, hw = T(T_T_SIZE); towerR = tmin(tmax(gap * towerN / (2 * PI), gap * .7f), 150.0f); towerC = V(256, 0, 256);
    float hi = -1e9f, lo[MAXP]; for (int k = 0; k < towerN; k++) { float a = 2 * PI * k / towerN; vec3 c = towerC + V(cosf(a), 0, sinf(a)) * towerR; lo[k] = 1e9f;
        for (int s = 0; s < 9; s++) { float h = world.height(c.x + ((s % 3) - 1) * hw, c.z + ((s / 3) - 1) * hw); hi = tmax(hi, h); lo[k] = tmin(lo[k], h); } }
    towerTop = hi + T(T_T_HEIGHT); for (int k = 0; k < towerN; k++) { towerBase[k] = lo[k] - 3; towerLava[k] = lo[k]; }
    for (int k = 0; k < towerN; k++) { float a = 2 * PI * k / towerN; vec3 c = towerC + V(cosf(a), 0, sinf(a)) * towerR;
        Prop q = {}; q.mesh = M_TOWER; q.shape = 3; q.pos = V(c.x, lo[k] - 3, c.z); q.yaw = a; q.scale = 1; q.half = V(hw, (towerTop - q.pos.y) * .5f, hw); q.bound = q.half.y * 1.3f; world.addProp(q); }
}
vec3 towerSpawn(int self) { int k = slotOf(self) % towerN; float a = 2 * PI * k / towerN; vec3 p = canon(towerC + V(cosf(a), 0, sinf(a)) * towerR); p.y = towerTop; return p; }
// Spires' double jump: one more jump in the air, a touch weaker, with a puff under the feet; given back on landing.
void towerAirJump(int i, const Cmd& c) {
    Player& p = pl[i]; if (p.grounded) { p.airJumped = false; return; }
    if (!c.jump || p.airJumped || !p.alive) return;
    p.airJumped = true; p.vel.y = T(T_M_JUMP) * .9f;
    float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z), want = fabsf(c.fwd) + fabsf(c.side);
    if (want > .1f) { vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)), d = f * c.fwd + r * c.side; float l = sqrtf(d.x * d.x + d.z * d.z); if (l > .01f) { float s = tmax(hs, T(T_M_WALK) * .8f); p.vel.x = d.x / l * s; p.vel.z = d.z / l * s; } }   // and you can change direction with it
    if (i == me) { if (au) au->ui(S_DASH, .22f, 1.9f); } else sound(S_DASH, p.pos, .4f, 25, 1.9f);
    for (int k = 0; k < 12; k++) { Part q = {}; float a = k * PI / 6; q.p = p.pos + V(cosf(a) * .2f, .05f, sinf(a) * .2f); q.v = V(cosf(a) * 2.2f, rnd(-.6f, .2f), sinf(a) * 2.2f); q.life = rnd(.3f, .55f); q.size = .14f; q.grow = 1.2f; q.grav = 0; q.col = V(.95f, .55f, .25f); q.a = .35f; q.heat = .6f; parts.push_back(q); }
}
void towerLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; Cmd cc = c; cc.hook = cc.reel = cc.scope = cc.reload = false; cc.weapon = W_RIFLE; towerAirJump(i, cc); move(i, cc, dt); towerJet(i, cc, dt); p.scoped = p.aiming = false;
    if (c.fire && now >= p.nextFire) fireGren(i);
}
void addGren(int i, vec3 a, vec3 v, int kind = -1) {
    if (kind < 0) kind = mode == MODE_SKI || mode == MODE_JUNGLE ? 1 : 0; bool rk = kind == 1; Gren g = { a, v, i, 0, rk, kind }; if (grens.size() < 96) grens.push_back(g); Flash f = { a, 0, rk ? 1.1f : .7f }; flashes.push_back(f);
    if (i == me) { if (au) { au->ui(S_PISTOL, .75f, rk ? .4f : .5f); au->ui(rk ? S_DASH : S_THUD, .5f, rk ? .6f : .8f); } } else sound(S_PISTOL, a, 1.1f, 40, rk ? .4f : .5f);
    if (rk) for (int k = 0; k < 10; k++) { Part q = {}; q.p = a - norm(v) * .6f; q.v = norm(v) * -rnd(1, 5) + V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)); q.life = rnd(.5f, 1.4f); q.size = .14f; q.grow = 1; q.grav = -.2f; q.col = V(.55f, .55f, .55f); q.a = .3f; q.heat = .3f; parts.push_back(q); }   // the backblast
    for (int k = 0; k < 6; k++) { Part q = {}; q.p = a; q.v = norm(v) * rnd(1, 4) + V(rnd(-.5f, .5f), rnd(0, .6f), rnd(-.5f, .5f)); q.life = rnd(.5f, 1.2f); q.size = .08f; q.grow = .6f; q.grav = -.25f; q.col = V(.46f, .46f, .44f); q.a = .2f; q.heat = .3f; parts.push_back(q); }
}
void fireGren(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || now < p.nextFire) return; p.nextFire = now + T(T_T_RELOAD); p.kickAnim = 1; p.heat = tmin(1.0f, p.heat + .3f);
    vec3 d = dirFrom(p.yaw, p.pitch), e = eye(p), a = e + d * .7f + V(cosf(p.yaw), 0, sinf(p.yaw)) * .1f - V(0, .08f, 0), v = d * T(T_T_SPEED) + p.vel * .5f;
    addGren(i, a, v); Msg m; m.w8(E_GREN); m.w8(i); m.wv(a); m.wv(v); m.w16(roundNo); emitEvent(m, -1); if (i == me) { recoil += .07f; shake = tmax(shake, .4f); statShots++; }
}
// skiibal's rocket launcher: straight-flying rockets that carry your own speed, so you can't outrun them down the hill
void fireRocket(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || now < p.nextFire) return; const bool jg = mode == MODE_JUNGLE; p.nextFire = now + T(jg ? T_J_BOLT : T_S_BOLT); p.kickAnim = 1; p.heat = tmin(1.0f, p.heat + .3f);
    // straight down the crosshair: it leaves from the eye line and keeps your forward speed (so you can't outrun it), but none of your sideways drift
    vec3 dv = dirFrom(p.yaw, p.pitch), d = untilt(dv), e = eye(p), a = e + d * .9f; float sp = T(jg ? T_J_RSPEED : T_S_RSPEED) + tmax(0.0f, dot(p.vel, dv)), v_ = sp; vec3 v = d * v_;
    addGren(i, a, v, 1); Msg m; m.w8(E_GREN); m.w8(i); m.wv(a); m.wv(v); m.w16(roundNo); emitEvent(m, -1); if (i == me) { recoil += .09f; shake = tmax(shake, .5f); statShots++; }
}
// skiibal: rockets blow trees, rocks and ice crystals apart. The prop stays in the list (ids are shared over the net) but stops being drawn or hit.
static bool smashable(int mesh) { return (mesh >= M_TREE0 && mesh <= M_TREE2) || mesh == M_ROCK0 || mesh == M_ROCK1 || mesh == M_CRYSTAL; }
void smashProp(int id, bool quiet = false) {   // quiet: too far off to bother with the splinters
    if (id < 0 || id >= (int)world.props.size()) return; Prop& q = world.props[id]; if (!smashable(q.mesh)) return;
    bool tree = q.mesh <= M_TREE2 && q.mesh >= M_TREE0, ice = q.mesh == M_CRYSTAL; float s = q.scale; vec3 base = q.pos;
    q.mesh = 255; q.shape = 0;   // gone: not drawn, nothing to hit, nothing to stand on
    if (quiet) return;
    sound(tree ? S_THUD : S_STONE, base, 1.0f, 30, tree ? .7f : .9f);
    if (tree) {   // a tree comes apart into tumbling branches and clumps of the snow it was holding
        for (int k = 0; k < 16; k++) { Part p = {}; p.p = base + V(rnd(-.5f, .5f) * s, rnd(1.0f, 6.5f) * s, rnd(-.5f, .5f) * s); p.v = V(rnd(-7, 7), rnd(3, 11), rnd(-7, 7)); p.life = rnd(1.6f, 2.8f); p.size = rnd(.35f, .8f) * s; p.grav = 9.81f; p.chunky = true; p.a = 1; p.heat = .2f; p.kind = 1; p.rot = rnd(0, 2 * PI); p.rotV = rnd(-9, 9);
            p.col = k % 4 ? V(.10f, .19f, .11f) * rnd(.8f, 1.2f) : V(.30f, .20f, .12f) * rnd(.8f, 1.1f); parts.push_back(p); }
        for (int k = 0; k < 14; k++) { Part p = {}; p.p = base + V(rnd(-.8f, .8f) * s, rnd(1.0f, 6.0f) * s, rnd(-.8f, .8f) * s); p.v = V(rnd(-5, 5), rnd(2, 8), rnd(-5, 5)); p.life = rnd(1.4f, 2.6f); p.size = rnd(.22f, .5f) * s; p.grav = 9.81f; p.chunky = true; p.a = 1; p.heat = .05f; p.kind = 2; p.rot = rnd(0, 2 * PI); p.rotV = rnd(-3, 3);
            p.col = V(.86f, .90f, .96f) * rnd(.9f, 1.05f); parts.push_back(p); }
    }
    int nc = tree ? 0 : 18; for (int k = 0; k < nc; k++) {   // splinters and needles, or chips of stone / ice, thrown up and out
        Part p = {}; float h = tree ? rnd(.5f, 6.5f) * s : rnd(.1f, 1.2f) * s; p.p = base + V(rnd(-.4f, .4f) * s, h, rnd(-.4f, .4f) * s); p.v = V(rnd(-6, 6), rnd(2, 9), rnd(-6, 6)); p.life = rnd(1.0f, 2.2f); p.size = rnd(.06f, .16f) * (tree ? 1.0f : s); p.grav = 9.81f; p.chunky = true; p.a = 1; p.heat = .2f;
        p.col = tree ? (k % 3 ? V(.10f, .17f, .10f) : V(.28f, .19f, .11f)) * rnd(.8f, 1.2f) : ice ? V(.75f, .88f, 1.0f) * rnd(.8f, 1.1f) : V(.42f, .41f, .40f) * rnd(.7f, 1.1f); parts.push_back(p); }
    for (int k = 0; k < 14; k++) { Part p = {}; p.p = base + V(rnd(-1, 1), rnd(.2f, tree ? 5.0f : 1.5f) * s, rnd(-1, 1)); p.v = V(rnd(-2, 2), rnd(0, 2.5f), rnd(-2, 2)); p.life = rnd(1.2f, 2.6f); p.size = .45f; p.grow = 1.4f; p.grav = -.1f; p.col = V(.85f, .88f, .92f); p.a = .4f; p.heat = .1f; parts.push_back(p); }   // a burst of snow knocked off it
}
void smashNear(vec3 at, int owner) {   // the rocket's owner decides what the blast took out, and tells everyone
    const float R = 4.2f; int ids[64], n = 0;
    world.nearby(at, R + 4, [&](const Prop& q) { if (n >= 64 || !smashable(q.mesh)) return; vec3 d = delta(q.pos, at); float lo = q.pos.y - .5f, hi = q.pos.y + (q.mesh == M_CRYSTAL ? 4.2f : q.mesh <= M_TREE2 ? 8.0f : 1.6f) * q.scale;
        float dy = at.y < lo ? lo - at.y : at.y > hi ? at.y - hi : 0; float r = R + q.bound * .3f; if (d.x * d.x + d.z * d.z + dy * dy < r * r) ids[n++] = (int)(&q - &world.props[0]); });
    if (!n) return; for (int k = 0; k < n; k++) smashProp(ids[k]);
    Msg m; m.w8(E_SMASH); m.w8(owner); m.w8(n); for (int k = 0; k < n; k++) m.w16(ids[k]); m.w16(roundNo); emitEvent(m, -1);
}
void explodeGren(vec3 at, int owner, int direct = -1) {
    noteBlast(at); if (mode == MODE_SKI && owner >= 0 && owner < MAXP && mine(owner)) smashNear(at, owner); Flash f = { at, 0, 2.6f }; flashes.push_back(f); sound(S_BOOM, at, 1.5f, 45, 1.15f);
    for (int k = 0; k < 46; k++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(-.4f, 1), rnd(-1, 1)) * rnd(3, 13); q.life = rnd(.2f, .6f); q.size = .03f; q.grav = 9; q.col = V(1.4f, .8f, .3f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
    for (int k = 0; k < 28; k++) { Part q = {}; q.p = at; vec3 d = norm(V(rnd(-1, 1), rnd(-.2f, 1), rnd(-1, 1))); q.v = d * rnd(18, 40); q.life = rnd(.5f, 1.3f); q.size = .035f; q.grav = 9; q.col = V(1.6f, .75f, .25f); q.add = 1; q.a = 1; q.heat = 1; q.kind = 3; parts.push_back(q); }   // embers flung fast, drawn as streaks along their flight
    if (mode == MODE_SKI) { float gy = world.below(at + V(0, .5f, 0)); bool low = at.y - gy < 3;   // snow powder: a white cloud kicked up and rolling outward
        for (int k = 0; k < 26; k++) { Part q = {}; float a = rnd(0, 2 * PI), sp = rnd(3, 11); q.p = V(at.x, low ? gy + .3f : at.y, at.z) + V(rnd(-.5f, .5f), 0, rnd(-.5f, .5f)); q.v = V(cosf(a) * sp, rnd(1, low ? 7.0f : 3.0f), sinf(a) * sp); q.life = rnd(1.6f, 3.2f); q.size = rnd(.5f, .9f); q.grow = rnd(2.5f, 4.5f); q.grav = -.05f; q.col = V(.88f, .91f, .96f); q.a = .5f; q.heat = .05f; parts.push_back(q); } }
    for (int k = 0; k < 22; k++) { Part q = {}; q.p = at + V(rnd(-.4f, .4f), rnd(-.4f, .4f), rnd(-.4f, .4f)); q.v = V(rnd(-2, 2), rnd(-.3f, 2), rnd(-2, 2)); q.life = rnd(1.2f, 2.6f); q.size = .3f; q.grow = 1.3f; q.grav = -.2f; q.col = V(.13f, .12f, .11f); q.a = .55f; q.heat = .6f; parts.push_back(q); }
    float de = len(delta(at, eye(pl[me]))); if (de < 25) shake = tmax(shake, 1 - de / 25);
    if (ctf) { ctfBlast(at, owner, direct); return; }
    bool sk = mode == MODE_SKI, jg = mode == MODE_JUNGLE; int cause = sk || jg ? C_ROCKET : C_GREN; float KR = sk ? T(T_S_RKILLR) : jg ? T(T_J_KILLR) : T(T_T_KILLR), PR = sk ? KR + 4 : tmax(T(jg ? T_J_PUSHR : T_T_PUSHR), KR + .1f), PU = T(jg ? T_J_PUSH : T_T_PUSH);
    for (int j = 0; j < MAXP; j++) { Player& p = pl[j]; if (!p.used || !p.alive || !mine(j)) continue; vec3 c = p.pos + V(0, .9f, 0), e = delta(c, at); float d = len(e); vec3 dir = d > 1e-3f ? e * (1 / d) : V(0, 1, 0);
        if (jg && j == owner) { if (d < PR) { float k = tmin(1.0f, 1 - (d - KR) / (PR - KR)); p.vel = p.vel + V(dir.x, tmax(dir.y, 0.0f), dir.z) * (PU * .8f * k) + V(0, 3.0f * k, 0); p.grounded = false; if (j == me) shake = tmax(shake, .7f); } continue; }   // canopy: your own rocket never hurts, it's a way of getting about
        if (d < KR) { float dist = owner >= 0 && owner < MAXP ? len(delta(pl[owner].pos, p.pos)) : 0; if (role != R_CLIENT) hostKill(j, owner, cause, dir, dist); else if (j == me && !p.hazSent) { p.hazSent = true; Msg m; m.w8(E_GKILL); m.w8(owner < 0 ? 255 : owner); m.wv(dir); m.w16(roundNo); emitEvent(m, -1); } }
        else if (d < PR) { float k = 1 - (d - KR) / (PR - KR); p.vel = p.vel + V(dir.x, 0, dir.z) * (PU * k) + V(0, 3.5f * k + 1, 0); p.grounded = false; if (jg) jungleKnock(j, owner); if (j == me) shake = tmax(shake, .7f); } }
}
void stepGrens(float dt) {
    float g = T(T_T_GRAV);
    for (size_t k = 0; k < grens.size();) {
        Gren& q = grens[k]; vec3 prev = q.p; if (!q.rocket) q.v.y -= g * dt; vec3 st = q.v * dt; q.age += dt; float hit = world.trace(prev, st, false, 0);
        float sl = dot(st, st); int direct = -1;
        for (int j = 0; j < MAXP; j++) { if (!pl[j].used || !pl[j].alive || (j == q.owner && q.age < .3f)) continue; vec3 c = delta(pl[j].pos + V(0, .9f, 0), prev); float t = sl > 1e-9f ? clampf(dot(c, st) / sl, 0, 1) : 0; vec3 e = c - st * t; e.y *= .55f; if (dot(e, e) < .55f * .55f && t < hit) { hit = t; direct = j; } }
        if (hit <= 1) { vec3 at = prev + st * tmax(0.0f, hit - .02f); int ow = q.owner, kd = q.kind; grens[k] = grens.back(); grens.pop_back(); if (kd == 2) ctfZapAt(canon(at), ow); else explodeGren(canon(at), ow, direct); continue; }
        q.p = canon(prev + st);
        if (q.rocket) { for (int s = 0; s < 2; s++) { Part w = {}; w.p = q.p - norm(q.v) * (.5f + s * .3f) + V(rnd(-.05f, .05f), rnd(-.05f, .05f), rnd(-.05f, .05f)); w.v = V(rnd(-.3f, .3f), rnd(0, .4f), rnd(-.3f, .3f)); w.life = rnd(.8f, 1.6f); w.size = .12f; w.grow = .9f; w.grav = -.15f; w.col = V(.62f, .62f, .6f); w.a = .35f; w.heat = .5f; parts.push_back(w); } }   // a smoke trail behind it
        else if (rnd() < dt * 30) { Part s = {}; s.p = q.p; s.v = V(rnd(-.2f, .2f), rnd(0, .3f), rnd(-.2f, .2f)); s.life = rnd(.4f, .9f); s.size = .06f; s.grow = .5f; s.grav = -.2f; s.col = V(.4f, .4f, .38f); s.a = .3f; s.heat = .4f; parts.push_back(s); }
        if (q.age > (q.rocket ? 5 : 12) || q.p.y < (mode == MODE_JUNGLE ? voidY() : -200.0f)) { grens[k] = grens.back(); grens.pop_back(); continue; }
        k++;
    }
}
void towerBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt;
    static const float E0[3] = { .09f, .06f, .035f }, REACT[3] = { 1.1f, .7f, .4f };
    if (b.senseT <= 0) { b.senseT = .3f + .01f * i; int tg = -1; float bd = 1e9f; for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; float L = len(delta(pl[j].pos, p.pos)) + rnd(0, 12); if (L < bd) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); } }
    float wy = p.yaw, wp = 0; bool fire = false;
    if (b.target >= 0 && pl[b.target].alive) {
        const Player& q = pl[b.target]; vec3 e = eye(p), d = delta(q.pos + V(0, .7f, 0) + V(q.vel.x, 0, q.vel.z) * .5f, e); float x = sqrtf(d.x * d.x + d.z * d.z), y = d.y, v = T(T_T_SPEED), g = T(T_T_GRAV);
        float disc = v * v * v * v - g * (g * x * x + 2 * y * v * v); float pitch = disc >= 0 ? atanf((v * v - sqrtf(disc)) / tmax(g * x, 1e-3f)) : PI * .25f;
        b.onT += dt; float k = expf(-dt / (1.2f * T(T_BOTREACT))); b.offY *= k; b.offP *= k; wy = yawOf(V(d.x, 0, d.z)) + b.offY; wp = pitch + b.offP;
        if (b.onT > REACT[skill] * T(T_BOTREACT) && fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < .03f && now >= p.nextFire) fire = true;
    }
    float mt = 4 * dt; Cmd c; memset(&c, 0, sizeof c); c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.4f, 1.4f); c.weapon = W_RIFLE;
    vec3 home = towerSpawn(i), off = delta(home, p.pos); float hd = sqrtf(off.x * off.x + off.z * off.z), lim = tmax(.4f, T(T_T_SIZE) - 1.2f);
    if (b.strafeT <= 0) { b.strafeT = rnd(.4f, 1.4f); b.strafe = rnd() < .4f ? 0.0f : (rnd() < .5f ? -1.0f : 1.0f); }
    vec3 want = hd > lim * .5f ? off * (1 / tmax(hd, .01f)) : V(cosf(c.yaw), 0, sinf(c.yaw)) * (b.strafe * .7f);   // back to the middle, or sidestep
    towerSave(i, c, want, dt);
    vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(want, f); c.side = dot(want, r);
    if (p.grounded && rnd() < dt * .15f) c.jump = true;
    if (!p.grounded && !p.airJumped && p.vel.y < 0 && rnd() < dt * .8f) c.jump = true;   // and sometimes the second one
    towerAirJump(i, c); move(i, c, dt); towerJet(i, c, dt); if (fire) { fireGren(i); b.onT = REACT[skill] * .5f; b.offY += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .7f; b.offP += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .7f; }
}

// ---------------------------------------------------------------- freight: a cargo train looping the whole map through the desert, and baseball bats
// 32 cars of 16 m end to end fill the 512 m loop exactly, so the train has no front and no back. The cars never move in the
// world: the desert slides past under them (terrain shader + scenery), at TRAIN_SPEED toward +z. Fall off and the ground takes you.
enum { CAR_FLAT, CAR_BOX, CAR_TANK, CAR_GOND, CAR_HOP, CAR_N };
float trainZ0 = 0, trainZ1 = WORLD;   // where the train starts and ends along z
static float carTop(int t) { static const float TOP[CAR_N] = { 1.3f, 4.0f, 3.4f, 1.3f, 3.7f }; return TOP[t]; }
void trainGenerate(u32 seed) {
    mapId = MAP_HILLS; world.generate(seed, MAP_HILLS);
    for (int i = 0; i < HN * HN; i++) world.h[i] = 0; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    const int NC = 5; const float L = 16; int ty[NC]; u32 r = seed * 747796405u + 2891336453u; if (!r) r = 1;   /* a short train: 5 cars, open ends you can be knocked off */
    trainZ0 = WORLD * .5f - NC * L * .5f; trainZ1 = trainZ0 + NC * L;
    for (int k = 0; k < NC; k++) { int t; do { float q = rnd01(r); t = q < .4f ? CAR_FLAT : q < .62f ? CAR_BOX : q < .81f ? CAR_TANK : CAR_HOP; } while ((k >= 1 && t == ty[k - 1] && t != CAR_FLAT) || (k >= 2 && t == ty[k - 1] && t == ty[k - 2])); ty[k] = t; }   /* no gondolas: their walls kept people on */
    // The train is a ring: its back joins its front. Every piece is also laid down, invisible, one train-length ahead and one behind,
    // so whoever walks or swings over the seam has the right car under them until trainStep moves them round to the other end.
    const float RL = NC * L;
    auto box = [&](int mesh, vec3 at, vec3 half) { Prop q = {}; q.mesh = (u8)mesh; q.shape = 3; q.pos = at; q.yaw = 0; q.scale = 1; q.half = half; q.bound = len(half) * 1.2f + 1; world.addProp(q);
        for (int s = -1; s <= 1; s += 2) { Prop g = q; g.mesh = 255; g.pos.z += s * RL; world.addProp(g); } };
    for (int k = 0; k < NC; k++) {
        float zc = trainZ0 + k * L + L * .5f; int t = ty[k]; float top = carTop(t);
        box(M_CAR_FLAT + t, V(TRAIN_X, 0, zc), V(TRAIN_HW, top * .5f, L * .5f));   // the car itself: one box you stand on (the tank is a catwalk at its top)
        if (t == CAR_GOND) {   // an open wagon: low walls you can stand on, a floor you can fight in
            box(255, V(TRAIN_X - TRAIN_HW + .08f, 0, zc), V(.08f, 1.3f, 7.6f)); box(255, V(TRAIN_X + TRAIN_HW - .08f, 0, zc), V(.08f, 1.3f, 7.6f));
            box(255, V(TRAIN_X, 0, zc - 7.52f), V(TRAIN_HW, 1.3f, .08f)); box(255, V(TRAIN_X, 0, zc + 7.52f), V(TRAIN_HW, 1.3f, .08f)); }
        if (t == CAR_FLAT || t == CAR_GOND) {   // crates: steps up to the tall cars either side, and cover in between
            for (int s = -1; s <= 1; s += 2) { int kn = (k + s + NC) % NC; int nb = ty[kn]; if (carTop(nb) > 3) box(M_CRATE, V(TRAIN_X + (rnd01(r) - .5f) * 2.0f, 1.3f, zc + s * 6.0f), V(.65f, .65f, .65f)); }
            int extra = t == CAR_FLAT ? (int)(rnd01(r) * 3) : 0; for (int e = 0; e < extra; e++) box(M_CRATE, V(TRAIN_X + (rnd01(r) - .5f) * 2.3f, 1.3f, zc + (rnd01(r) - .5f) * 6), V(.65f, .65f, .65f));
        }
    }
}
vec3 trainSpawn(int self) {
    float s[1]; spreadPoint(usedCount(), slotOf(self), 1, roundSeed, s); float span = tmax(4.0f, trainZ1 - trainZ0 - 4), z = trainZ0 + 2 + s[0] * span;
    for (int k = 0; k < 16; k++) { vec3 p = canon(V(TRAIN_X, 30, trainZ0 + 2 + fmodf(z - trainZ0 - 2 + k * 1.7f, span))); p.y = world.floorAt(p); vec3 q = p + V(0, .1f, 0); world.collide(q, .4f); if (p.y > 1 && len(delta(q, p + V(0, .1f, 0))) < .01f) return p; }
    vec3 p = canon(V(TRAIN_X, 30, z)); p.y = world.floorAt(p); return p;
}
void trainWind(int i, float dt) { Player& p = pl[i]; if (!p.grounded) p.vel.z += T(T_R_WIND) * dt; p.vel.x += gustX() * dt; /* sudden death's crosswind: a drift underfoot, a real shove in the air */ }   // in the air the slipstream pushes you toward the back
// The bat: a short wide arc in front of you. Everyone it catches is thrown along the swing and up; the victim's own machine moves them.
void batFx(int j) {
    vec3 at = pl[j].pos + V(0, 1.2f, 0); sound(S_THUD, at, 1.1f, 16, 1.25f); sound(S_FLESH, at, .8f, 14, .8f); if (j == me) shake = tmax(shake, .8f);
    for (int k = 0; k < 12; k++) { Part q = {}; q.p = at + V(rnd(-.15f, .15f), rnd(-.2f, .2f), rnd(-.15f, .15f)); q.v = V(rnd(-2, 2), rnd(0, 3), rnd(-2, 2)); q.life = rnd(.5f, 1.2f); q.size = rnd(.03f, .06f); q.grav = 9.81f; q.col = V(.38f, .025f, .02f) * rnd(.7f, 1.05f); q.a = 1; q.heat = .8f; q.chunky = true; parts.push_back(q); }
    for (int k = 0; k < 6; k++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)); q.life = rnd(.3f, .6f); q.size = .15f; q.grow = 1; q.grav = 0; q.col = V(.75f, .55f, .38f); q.a = .35f; q.heat = .2f; parts.push_back(q); }   // a puff of dust off their clothes
}
void batHit(int j, vec3 imp, int by) {
    Player& p = pl[j]; if (!p.alive) return; p.vel = V(p.vel.x * .25f, tmax(p.vel.y, 0.0f) * .3f, p.vel.z * .25f) + imp; p.grounded = false; p.lastHit = by; p.lastHitT = now;
}
void batSwing(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || now < p.nextFire) return; p.nextFire = now + T(T_R_RATE); p.kickAnim = 1;
    if (i == me) { if (au) au->ui(S_DASH, .45f, .55f); } else sound(S_DASH, p.pos, .5f, 14, .55f);
    vec3 e = eye(p), f = dirFrom(p.yaw, clampf(p.pitch, -.7f, .7f)), fh = dirFrom(p.yaw, 0); int vs[MAXP], n = 0; vec3 im[MAXP];
    for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 c = pl[j].pos + V(0, .95f, 0), d = dlt(c, e); float L = len(d); if (L > T(T_R_REACH) + .35f) continue;
        float cs = dot(d * (1 / tmax(L, .01f)), f); if (cs < .45f && L > .8f) continue; if (!world.sees(e, e + d)) continue;   /* e + d: across the ring's seam that's the near copy of them */
        vec3 dh = V(d.x, 0, d.z); float dl = len(dh); vec3 dir = norm((dl > .05f ? dh * (1 / dl) : fh) * .5f + fh * .5f), imp = dir * (T(T_R_PUSH) * batPower()) + V(0, T(T_R_LIFT) * (sudden() ? 1.3f : 1.0f), 0);
        vs[n] = j; im[n] = imp; n++; batFx(j); if (mine(j)) batHit(j, imp, i); }
    Msg m; m.w8(E_BAT); m.w8(i); m.w8(n); for (int q = 0; q < n; q++) { m.w8(vs[q]); m.wv(im[q]); } m.w16(roundNo); emitEvent(m, -1);
    if (i == me && n) { hitMark = 1; shake = tmax(shake, .4f); }
}
void trainLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; Cmd cc = c; cc.scope = cc.reload = cc.ski = cc.hook = cc.reel = false; cc.weapon = W_RIFLE; towerAirJump(i, cc); trainWind(i, dt); move(i, cc, dt); p.scoped = p.aiming = false;   // no grapple: off is off
    if (c.fire && now >= p.nextFire) batSwing(i);
}
void trainBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt;
    static const float REACT[3] = { .9f, .6f, .35f };
    if (b.senseT <= 0) { b.senseT = .4f + .01f * i; int tg = -1; float bd = 1e9f; for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; float L = len(dlt(pl[j].pos, p.pos)) + rnd(0, 8); if (L < bd) { bd = L; tg = j; } } if (tg != b.target) { b.target = tg; b.onT = 0; } }
    bool have = b.target >= 0 && pl[b.target].alive; vec3 goal = have ? pl[b.target].pos : p.pos + V(0, 0, -10), d = dlt(goal, p.pos);
    b.modeT = playT < .1f ? 0.0f : b.modeT - dt; if (b.modeT > 0 && fabsf(d.z) > 4) d.z = b.cool * 8;   // that way was a dead end: go round the ring the other way (b.cool: which)
    float L = sqrtf(d.x * d.x + d.z * d.z);
    float ax = clampf(goal.x, TRAIN_X - TRAIN_HW + .55f, TRAIN_X + TRAIN_HW - .55f) - p.pos.x; float wy = yawOf(V(ax, 0, d.z)), wp = have ? pitchOf(dlt(pl[b.target].pos + V(0, 1, 0), eye(p))) : 0;   // never chase anyone off the side
    bool overSide = fabsf(p.pos.x - TRAIN_X) > TRAIN_HW - .3f;
    if (!p.grounded && overSide) wy = yawOf(V(TRAIN_X - p.pos.x, 0, 0));   // knocked over the side: try to get back
    float mt = 5 * dt; Cmd c; memset(&c, 0, sizeof c); c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.2f, 1.2f); c.weapon = W_RIFLE;
    if (b.strafeT <= 0) { b.strafeT = rnd(.5f, 1.5f); b.strafe = rnd() < .5f ? 0.0f : (rnd() < .5f ? -.5f : .5f); }
    c.fwd = L > 1.5f || !have ? 1.0f : .2f; c.side = fabsf(p.pos.x - TRAIN_X) < TRAIN_HW - .75f ? b.strafe : 0; c.sprint = L > 6;
    // climbing: look down the train the way we're heading for the next step up
    // (the crates stand up to a metre off the middle, so it looks down three lines and steers for the one with something it can jump)
    float hd = d.z >= 0 ? 1.0f : -1.0f, stepTop = -1, edge = 99, lane = p.pos.x;
    for (float s = .5f; s <= 10 && stepTop < 0; s += .5f) for (int q = 0; q < 3; q++) { float x = TRAIN_X + (q == 0 ? 0.0f : q == 1 ? .9f : -.9f), fq = world.floorAt(canon(V(x, p.pos.y + 8, p.pos.z + hd * s))); if (fq > p.pos.y + .45f && fq < p.pos.y + 2.1f) { stepTop = fq; edge = s; lane = x; break; } }
    float need = stepTop - p.pos.y;
    if (stepTop <= 0) lane = clampf(p.pos.x, TRAIN_X - .7f, TRAIN_X + .7f); const float off = lane - p.pos.x; const bool straight = !overSide && L > 1.5f && (stepTop > 0 || !p.grounded);
    if (straight) {   // off the ground nothing slows you down but steering the other way, so: straight along the train, and keep to the lane
        vec3 w = V(clampf(off * 1.6f, -.7f, .7f), 0, hd * (stepTop > 0 && edge < 1.5f && fabsf(off) > .4f ? .1f : 1.0f)); if (!p.grounded) { float ex = clampf(off * 1.6f, -2, 2) - p.vel.x; w = fabsf(ex) > .4f ? V(ex > 0 ? 1.0f : -1.0f, 0, 0) : V(0, 0, hd); } vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(w, f); c.side = dot(w, r); }
    if (p.grounded && stepTop > 0 && need > .45f && edge < 2.2f && fabsf(off) < .4f && fabsf(p.vel.x) < 1.2f) c.jump = true;   // a crate or a slightly taller car: jump it
    if (!p.grounded && !p.airJumped && p.vel.y < .8f && ((stepTop > p.pos.y + .1f && edge < 3.5f) || (overSide && rnd() < dt * 4))) c.jump = true;   // second jump at the top of the first
    if (p.airJumped && !p.grounded && c.jump) c.jump = false;
    if (!p.grounded && (c.jump || overSide)) { float s = tmax(sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z), T(T_M_WALK) * .8f), vx = clampf((overSide ? TRAIN_X - p.pos.x : off) / .8f, -s, s), ex = vx - p.vel.x; vec3 w = c.jump ? V(vx / s, 0, hd * sqrtf(tmax(0.0f, 1 - vx * vx / (s * s)))) : fabsf(ex) > .4f ? V(ex > 0 ? 1.0f : -1.0f, 0, 0) : V(0, 0, 0),   /* just enough sideways to come down in the middle: too much and it's off the other side */ f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(w, f); c.side = dot(w, r); }   // the second jump turns all your speed the way you're pressing: up the train, not off it. Over the side, it's the way back
    if (p.grounded && L > 1.5f) {   // the gap between two cars: over it if there's somewhere to land, otherwise stop and turn round
        float g0 = -1, land = -1; for (float s = .3f; s <= 5; s += .3f) { float x = clampf(p.pos.x, TRAIN_X - TRAIN_HW + .4f, TRAIN_X + TRAIN_HW - .4f), fq = world.floorAt(canon(V(x, p.pos.y + 8, p.pos.z + hd * s))); if (g0 < 0) { if (fq < 1) { if (s > 1.6f) break; g0 = s; } } else if (fq > 1) { land = fq; break; } }
        if (g0 > 0) { if (land > 0 && land < p.pos.y + 2.1f) { if (g0 < 1 && fabsf(p.vel.x) < 2) c.jump = true; else if (g0 < .7f) c.fwd = 0; } else { c.fwd = c.side = 0; c.jump = false; if (b.modeT <= 0) { b.modeT = rnd(4, 8); b.cool = -hd; } } } }
    b.hookT = playT < .1f || !p.grounded || L < 3 || fabsf(p.vel.z) > .6f ? 0.0f : b.hookT + dt; if (b.hookT > 1) { b.hookT = 0; b.modeT = rnd(1.5f, 4); b.cool = -hd; }   // wedged against something: back off the other way for a bit
    if (have) { b.onT += dt; float er = fabsf(wrapAngle(wy - p.yaw)); if (L < T(T_R_REACH) * .85f && fabsf(d.y) < 1.6f && er < .6f && b.onT > REACT[skill] * T(T_BOTREACT) * .5f && now >= p.nextFire) c.fire = true; }
    towerAirJump(i, c); trainWind(i, dt); move(i, c, dt); if (c.fire) { batSwing(i); b.onT = 0; }
}
void trainStep(float dt) {
    if (rstate == RS_PLAY) for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used || !p.alive || !mine(i) || p.pos.y > .75f || p.hazSent) continue;   // off the train: the ground is going by at 80 km/h
        int k = now - p.lastHitT < 8 ? p.lastHit : -1; if (role != R_CLIENT) hostKill(i, k, C_TRAIN, V(0, 0, 1), 0); else if (i == me) { p.hazSent = true; Msg m; m.w8(E_GKILL); m.w8(k < 0 ? 255 : k); m.wv(V(0, 0, 1)); m.w16(roundNo); emitEvent(m, -1); } }
    {   // the ring: over the back end you're on the front, and the other way
        float RL = trainZ1 - trainZ0; auto ringShift = [&](float z) { return z >= trainZ1 ? -RL : z < trainZ0 ? RL : 0.0f; };
        for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used || !p.alive || !mine(i) || fabsf(p.pos.x - TRAIN_X) > 40) continue; float sh = ringShift(p.pos.z); if (sh == 0) continue; p.pos.z += sh; p.anchor.z += sh; }
        for (size_t i = 0; i < corpses.size(); i++) { Rag& r = corpses[i].rag; if (!r.on || r.p[0].y < .6f) continue; float sh = ringShift(r.p[0].z); if (sh != 0) for (int k = 0; k < RAG_N; k++) { r.p[k].z += sh; r.o[k].z += sh; } }
        for (size_t i = 0; i < gibs.size(); i++) if (gibs[i].p.y >= .6f) gibs[i].p.z += ringShift(gibs[i].p.z);
    }
    float s = TRAIN_SPEED * dt;   // whatever lies on the ground goes with it
    for (size_t i = 0; i < corpses.size(); i++) { Rag& r = corpses[i].rag; if (!r.on) continue; float lo = 1e9f; for (int k = 0; k < RAG_N; k++) lo = tmin(lo, r.p[k].y); if (lo < .6f) for (int k = 0; k < RAG_N; k++) { r.p[k].z += s; r.o[k].z += s; } }
    for (size_t i = 0; i < gibs.size(); i++) if (gibs[i].p.y < .6f) gibs[i].p.z += s;
}

// ---------------------------------------------------------------- poplot: an endless parking lot, 500 balloons, submachine guns
// The lot is painted by the terrain shader and repeats every 32 m: stalls back to back, an aisle, stalls, an aisle. Lamps stand on a kerbed
// island every 32 m each way; a few cars are parked. The balloons come from the round's seed, so every machine has the same ones. Whoever's
// bullet it is checks it against the balloons; the host has the final say on who got each one, and keeps the points.
vec3 balloonPos(const Balloon& b) const {
    float t = playT; vec3 p = b.p + V(sinf(t * .6f + b.ph * 2) * .15f, sinf(t * .9f + b.ph) * .25f, cosf(t * .5f + b.ph * 3) * .15f);
    if (b.kind == BAL_GOLD) p = p + V(cosf(t * .12f + b.ph) * 12, sinf(t * .4f) * 1.5f, sinf(t * .12f + b.ph) * 12);   // the gold one drifts round in a circle over the top of the cloud
    p.y += balloonRise();   // sudden death: they've come loose and they're getting away
    return canon(p);
}
int lotLeft() const { int n = 0; for (size_t i = 0; i < balloons.size(); i++) n += balloons[i].alive; return n; }
void lotGenerate(u32 seed) {
    mapId = MAP_HILLS; world.generate(seed, MAP_HILLS);
    for (int i = 0; i < HN * HN; i++) world.h[i] = 0; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    u32 r = seed * 2654435761u + 40503u; if (!r) r = 1;
    for (int i = 0; i < 16; i++) for (int j = 0; j < 16; j++) { Prop q = {}; q.mesh = M_LAMP; q.shape = 3; q.pos = V(i * 32.0f, 0, j * 32.0f + 5.5f); q.yaw = 0; q.scale = 1; q.half = V(.3f, 4.6f, .3f); q.bound = 10; world.addProp(q); }   // the street lanterns
    for (int c = 0, tries = 0; c < 46 && tries < 500; tries++) {   // a few cars, parked in stalls, noses to the aisle
        int row = (int)(rnd01(r) * 64), st = (int)(rnd01(r) * 192); float z = (row >> 1) * 16.0f + ((row & 1) ? 8.25f : 2.75f), x = (st + .5f) * (32.0f / 12);
        if (len(delta(V(x, 0, z), V(LOT_C, 0, LOT_C))) < 14) continue;
        bool clash = false; for (size_t k = 0; k < world.props.size(); k++) if (world.props[k].mesh != M_LAMP && len(delta(world.props[k].pos, V(x, 0, z))) < 2.5f) clash = true; if (clash) continue;
        bool hatch = rnd01(r) < .4f; Prop q = {}; q.mesh = hatch ? M_HATCH : M_SEDAN; q.shape = 3; q.pos = V(x, 0, z); q.yaw = (row & 1) ? PI : 0; q.scale = 1; q.half = hatch ? V(.84f, .74f, 1.9f) : V(.92f, .68f, 2.24f); q.bound = 3; world.addProp(q); c++;
    }
    balloons.clear();
    auto kindOf = [&]() { float u = rnd01(r) * 11; return (u8)(u < 7 ? BAL_WHITE : u < 10 ? BAL_RED : BAL_TEAL); };   // 70 : 30 : 10
    auto add = [&](vec3 p, u8 k) { Balloon b; b.p = canon(p); b.ph = rnd01(r) * 6.283f; b.kind = k; b.alive = true; balloons.push_back(b); };
    // all 499 in one big cloud right over the ring where everyone starts. The better ones float higher: white low down, red through the middle,
    // teal up top (each kind's height is a spread, so they overlap a bit), and the gold one circling above them all
    for (int i = 0; i < 499; i++) {
        u8 k = kindOf(); float u = rnd01(r), lo = k == BAL_WHITE ? 3.2f : k == BAL_RED ? 9.0f : 16.0f, span = k == BAL_WHITE ? 11.0f : k == BAL_RED ? 12.0f : 12.0f, y = lo + (u * .6f + rnd01(r) * .4f) * span;
        float a = rnd01(r) * 6.283f, rad = 4.0f + 19.0f * sqrtf(rnd01(r)) * (1.0f - .25f * (y - 3) / 25);   // a wide dome, a little narrower toward the top
        add(V(LOT_C + cosf(a) * rad, y, LOT_C + sinf(a) * rad), k);
    }
    add(V(LOT_C, 32, LOT_C), BAL_GOLD);   // and one gold, highest of all
}
vec3 lotSpawn(int self) { int n = usedCount(), k = slotOf(self); float rr = tmax(2.6f, n * .5f), a = 2 * PI * k / n; return canon(V(LOT_C + cosf(a) * rr, 0, LOT_C + sinf(a) * rr)); }   // everyone in a ring, close
void popBalloon(int id, int by) {
    Balloon& b = balloons[id]; if (!b.alive) return; b.alive = false; int pts = BAL_PTS[b.kind] * (sudden() ? 2 : 1); if (by >= 0 && by < MAXP) pl[by].pts += pts;
    vec3 at = balloonPos(b); static const vec3 COL[4] = { { .9f, .9f, .9f }, { .85f, .06f, .05f }, { 0, .7f, .65f }, { 1, .75f, .2f } }; vec3 c = COL[b.kind];
    sound(S_POP, at, b.kind == BAL_GOLD ? 1.6f : 1.0f, 30, rnd(.9f, 1.15f)); if (b.kind == BAL_GOLD) sound(S_CHING, at, 1.4f, 60);
    for (int k = 0; k < 12; k++) { Part q = {}; q.p = at + V(rnd(-.25f, .25f), rnd(-.25f, .25f), rnd(-.25f, .25f)); q.v = V(rnd(-3, 3), rnd(-1, 3), rnd(-3, 3)); q.life = rnd(.8f, 1.6f); q.size = rnd(.03f, .06f); q.grav = 4; q.col = c * rnd(.7f, 1); q.a = 1; q.heat = .2f; q.chunky = true; parts.push_back(q); }   // scraps of latex
    for (int k = 0; k < 6; k++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * 1.5f; q.life = rnd(.2f, .4f); q.size = .2f; q.grow = 1.6f; q.grav = 0; q.col = c * .5f + V(.3f, .3f, .3f); q.a = .3f; q.heat = .2f; parts.push_back(q); }   // the puff of air
    if (b.kind == BAL_GOLD) for (int k = 0; k < 60; k++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(-.6f, 1.4f), rnd(-1, 1)) * rnd(2, 7); q.life = rnd(.8f, 2.2f); q.size = .05f; q.grav = 2; q.col = V(1.6f, 1.2f, .4f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }   // a burst of gold glitter
    if (by == me) { Pop o = { at, pts, 0 }; pops.push_back(o); hitMark = 1; if (au) au->ui(S_UI, .18f, 1.6f + .1f * b.kind); }
}
void sendPops(int by, const int* ids, int n) { Msg m; m.w8(E_POP); m.w8(by); m.w8(n); for (int q = 0; q < n; q++) m.w16(ids[q]); m.w16(roundNo); emitEvent(m, -1); }
void addKnife(int i, vec3 a, vec3 v) { Knife k = { a, v, i, 0, 0, true }; if (knives.size() < 160) knives.push_back(k); if (i == me) { if (au) au->ui(S_THROW, .5f, rnd(.95f, 1.1f)); } else sound(S_THROW, a, .7f, 18, rnd(.95f, 1.1f)); }
// one frame of a bullet's flight, a to b: it goes through every balloon in the way, they don't stop it. Only the shooter's machine asks
void lotBullet(int owner, vec3 a, vec3 b) {
    vec3 st = b - a; float sl = dot(st, st), reach = sqrtf(sl) + 14; if (rstate != RS_PLAY || sl < 1e-9f) return;
    int ids[24], n = 0;   // 24: what fits in one network event
    for (size_t j = 0; j < balloons.size() && n < 24; j++) { const Balloon& q = balloons[j]; if (!q.alive) continue; vec3 c = delta(q.p, a); c.y += balloonRise(); if (dot(c, c) > reach * reach) continue;   // a cheap look first: 14 covers the gold one's circle
        c = delta(balloonPos(q), a); float t = clampf(dot(c, st) / sl, 0, 1); vec3 e = c - st * t; float R = q.kind == BAL_GOLD ? .62f : .46f; if (dot(e, e) < R * R) ids[n++] = (int)j; }
    if (!n) return;
    for (int j = 0; j < n; j++) popBalloon(ids[j], owner);
    sendPops(owner, ids, n);   // a client's goes to the host to be scored; the host's goes to everyone
}
// a player in the way: the bullet doesn't hurt, it nudges. Every machine flies every bullet; each one pushes only its own people
void lotShove(int who, int owner, vec3 at, vec3 dir) {
    Player& v = pl[who]; vec3 dh = V(dir.x, 0, dir.z); float dl = len(dh); dh = dl > .01f ? dh * (1 / dl) : V(0, 0, 0);
    sound(S_THUD, at, .6f, 12, 1.5f); for (int s = 0; s < 3; s++) { Part w = {}; w.p = at; w.v = V(rnd(-1, 1), rnd(0, 1.2f), rnd(-1, 1)); w.life = rnd(.25f, .5f); w.size = .1f; w.grow = 1; w.grav = 0; w.col = V(.7f, .7f, .7f); w.a = .3f; w.heat = .2f; parts.push_back(w); }
    if (mine(who) && dot(v.vel, dh) < 9) { v.vel = v.vel + dh * T(T_L_PUSH); if (v.grounded) { v.vel.y = T(T_L_PUSH) * .4f; v.grounded = false; } if (who == me) shake = tmax(shake, .25f); }   // capped, so a whole burst walks you back instead of launching you
    if (owner == me) hitMark = 1;
}
void lotStep(float dt) { for (size_t i = 0; i < pops.size();) { pops[i].age += dt; if (pops[i].age > 1.3f) { pops[i] = pops.back(); pops.pop_back(); } else i++; } }
void lotLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; Cmd cc = c; cc.hook = cc.reel = cc.scope = cc.ski = false; cc.weapon = W_MP5; move(i, cc, dt); p.scoped = p.aiming = false;
    if (c.fire) ctfShoot(i);
}
void lotBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.stuckT -= dt;
    static const float E0[3] = { .07f, .045f, .025f }, REACT[3] = { .8f, .5f, .3f };
    if (b.target >= (int)balloons.size() || (b.target >= 0 && !balloons[b.target].alive)) b.target = -1;
    if (b.senseT <= 0 || b.target < 0) { b.senseT = .6f + .02f * i; int best = -1; float bs = 0;   // the balloon worth the walk: points over distance, with a bit of whim
        for (size_t j = 0; j < balloons.size(); j++) { const Balloon& q = balloons[j]; if (!q.alive) continue; vec3 d = delta(balloonPos(q), p.pos); float h = sqrtf(d.x * d.x + d.z * d.z); if (h > 90) continue;
            float s = powf((float)BAL_PTS[q.kind], .55f) / (h + 10) * rnd(.6f, 1.4f) * (j == (size_t)b.target ? 1.3f : 1.0f); if (s > bs) { bs = s; best = (int)j; } }
        if (best != b.target) { b.target = best; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); } }
    float wy = p.yaw, wp = 0, h = 0; bool fire = false; Cmd c; memset(&c, 0, sizeof c);
    if (b.target >= 0) {
        vec3 bp = balloonPos(balloons[b.target]), e = eye(p), d = delta(bp, e); h = sqrtf(d.x * d.x + d.z * d.z); float pitch = pitchOf(d);   // bullets: straight at it
        b.onT += dt; float kk = expf(-dt / (1.0f * T(T_BOTREACT))); b.offY *= kk; b.offP *= kk; wy = yawOf(V(d.x, 0, d.z)) + b.offY; wp = pitch + b.offP;
        if (h < 40 && b.onT > REACT[skill] * T(T_BOTREACT) && fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < .05f && now >= p.nextFire && world.sees(e, bp)) fire = true;
        c.fwd = h > 22 ? 1.0f : h < 4 ? -.6f : 0.0f; c.sprint = h > 30;
    } else { c.fwd = 1; if (rnd() < dt * .3f) b.offY = rnd(-1, 1); wy = p.yaw + b.offY * dt; }
    float mt = 5 * dt; c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = clampf(p.pitch + clampf(wrapAngle(wp - p.pitch), -mt, mt), -1.4f, 1.4f); c.weapon = W_MP5;
    if (c.fwd > .5f && p.grounded && sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z) < 1.0f) { if (b.stuckT < -1.2f) { c.jump = true; b.stuckT = 0; if (rnd() < .5f) b.target = -1; } } else b.stuckT = 0;   // up against a car: hop it, or give up on that one
    move(i, c, dt); p.scoped = p.aiming = false;
    if (fire && ctfShoot(i)) {   // bursts of five, then settle the aim again
        b.offY += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .15f; b.offP += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .15f;
        b.strafe += 1; if (b.strafe >= 5) { b.strafe = 0; b.onT = REACT[skill] * .4f; } }
}
