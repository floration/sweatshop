// modes.inl - included inside struct Game (game.h): the party's rounds and stars, SKIIBAL (an endless slope that loops)
// and POTARK (six-degrees-of-freedom rails in a cube that wraps). MURK is game.h itself.

// ---------------------------------------------------------------- coordinates
// a - b the short way round. Murk and skiibal wrap x and z every 512 m; the potark cube wraps all three axes.
vec3 dlt(vec3 a, vec3 b) const {
    if (mode == MODE_POTARK) { vec3 d = a - b; float L = cubeL; d.x -= L * floorf(d.x / L + .5f); d.y -= L * floorf(d.y / L + .5f); d.z -= L * floorf(d.z / L + .5f); return d; }
    return delta(a, b);
}
vec3 can(vec3 p) const {
    if (mode == MODE_POTARK) { float L = cubeL; auto w = [&](float x) { x = fmodf(x, L); if (x < 0) x += L; return x >= L ? 0.0f : x; }; return V(w(p.x), w(p.y), w(p.z)); }
    return canon(p);
}
// Skiibal keeps the run flattened: stored height = true height + slope * z, so the heights wrap and the hill never ends.
// Gravity is straight down in both frames; only directions and velocities need turning from one into the other.
vec3 untilt(vec3 d) const { return V(d.x, d.y + slope * d.z, d.z); }

// ---------------------------------------------------------------- the party
int pickMode() {
    int pool[MODE_COUNT], n = 0; for (int m = 0; m < MODE_COUNT; m++) if (TB(T_POOL_MURK + m)) pool[n++] = m; if (!n) { pool[0] = MODE_MURK; n = 1; }
    int k = (int)(rnd32(g_rng) % (u32)n); if (n > 1 && pool[k] == lastMode) k = (k + 1 + (int)(rnd32(g_rng) % (u32)(n - 1))) % n; return pool[k];
}
void beginRound() {   // host or solo only
    if (roundNo < 0 || rstate == RS_MATCHEND) for (int i = 0; i < MAXP; i++) pl[i].stars = 0;
    u32 s = rnd32(g_rng) | 1; setupRound(pickMode(), s, (roundNo + 1) & 0x7fff, true);
}
void hostStart() { if (role != R_CLIENT && rstate == RS_LOBBY) beginRound(); }
void setupRound(int md, u32 seed, int no, bool spawnMine) {
    mode = md; roundSeed = seed; roundNo = no; lastMode = md; clearMatch(); rstate = RS_INTRO; rT = T(T_INTRO); playT = 0; graceDone = false; startCount = 0; roundWinner = matchWinner = -1;
    slope = md == MODE_SKI ? T(T_S_SLOPE) : 0;
    if (md == MODE_MURK) { mapId = MAP_HILLS; world.generate(seed, MAP_HILLS); addPools(seed); }
    else if (md == MODE_SKI) skiGenerate(seed); else cubeGenerate(seed);
    worldDirty = true; hazards = true; boltNext = 6; droneNext = 10; killer = -1;
    for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used) continue; p.alive = false; p.rkills = 0; p.inRound = false; p.hooked = p.flying = false; p.deadT = 0; p.snapN = 0; p.hazSent = false; }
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
float timeLimit() const { return mode == MODE_MURK ? T(T_M_TIME) : mode == MODE_POTARK ? T(T_P_TIME) : T(T_S_TIME); }
void stepRound(float dt) {
    phase = rstate == RS_PLAY ? 0 : 1; slope = mode == MODE_SKI ? T(T_S_SLOPE) : 0; bannerT = tmax(0.0f, bannerT - dt);
    if (role == R_CLIENT || !active) { rT = tmax(0.0f, rT - dt); if (rstate == RS_PLAY) playT += dt; return; }
    rT -= dt;
    if (rstate == RS_LOBBY) return;
    if (rstate == RS_INTRO) { if (rT <= 0) { rstate = RS_PLAY; playT = 0; graceDone = false; } return; }
    if (rstate == RS_PLAY) {
        playT += dt; int last = -1, alive = aliveCount(&last);
        if (!graceDone && playT >= T(T_GRACE)) { graceDone = true; startCount = alive; }
        bool over = false; int w = -1;
        if (graceDone && startCount >= 2 && alive <= 1) { over = true; w = alive == 1 ? last : -1; }   // last one standing
        if (graceDone && alive == 0) over = true;
        if (!over && playT >= timeLimit()) over = true;                                          // out of time: a draw, nobody scores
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
    u32 r = s * 2246822519u + 3266489917u; if (!r) r = 1; int want = (int)T(T_M_POOLS);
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
float runX(float z) const { float v = z / WORLD; return WORLD * .5f + 38 * sinf(2 * PI * v + skiPh) + 16 * sinf(6 * PI * v + 1 + skiPh * 2); }   // the run bends, and bends back by the time it loops
void skiGenerate(u32 seed) {
    World& w = world; w.seed = seed; w.map = MAP_FROST; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    u32 s = seed * 31u + 7u; skiPh = (seed % 1000) / 1000.0f * 2 * PI; float half = T(T_S_RUNW) * .5f;
    for (int z = 0; z < HN; z++) for (int x = 0; x < HN; x++) {
        float u = x / (float)HN, v = z / (float)HN, X = x * CELL, Z = z * CELL, dx = fabsf(wrapDelta(X - runX(Z)));
        float wall = smooth(half * .8f, half + 70, dx), rolls = World::pnoise(u * 4, v * 6, 6, s + 1) * 2.2f, mog = World::pnoise(u * 48, v * 48, 48, s + 4);
        float mogul = mog * (.45f + .35f * smooth(.2f, .6f, World::pnoise(u * 8, v * 8, 8, s + 5) + .5f)), lump = World::pnoise(u * 16, v * 16, 16, s + 3) * 1.1f;
        w.h[z * HN + x] = wall * wall * 85 + wall * World::pnoise(u * 12, v * 12, 12, s + 6) * 14 + rolls + mogul + lump * (1 - wall * .5f);
    }
    u32 r = s * 747796405u + 2891336453u; if (!r) r = 1;
    auto clearAt = [&](vec3 p, float c) { bool ok = true; w.nearby(p, c + 4, [&](const Prop& q) { vec3 d = delta(q.pos, p); if (d.x * d.x + d.z * d.z < (c + q.bound * .4f) * (c + q.bound * .4f)) ok = false; }); return ok; };
    int nr = (int)T(T_S_RAMPS); for (int i = 0, k = 0; i < nr && k < nr * 20; k++) {   // kickers on the run, square to the fall line
        float z = rnd01(r) * WORLD; if (z < 40) continue; float x = runX(z) + (rnd01(r) - .5f) * half * 1.1f; vec3 p = canon(V(x, 0, z)); if (!clearAt(p, 8)) continue;
        float a = PI + (rnd01(r) - .5f) * .25f, hz = 3.0f + rnd01(r) * 1.6f, hx = 1.8f + rnd01(r) * .9f, rise = 1.1f + rnd01(r) * 1.2f;
        Prop q = {}; q.mesh = M_RAMP; q.shape = 6; q.pos = p; q.pos.y = tmin(w.height(p.x - sinf(a) * hz, p.z + cosf(a) * hz), w.height(p.x + sinf(a) * hz, p.z - cosf(a) * hz)) - .05f; q.yaw = a; q.scale = 1; q.h = rise; q.half = V(hx, rise * .5f, hz); q.bound = hz + 1; w.addProp(q); i++;
    }
    int nrk = (int)T(T_S_ROCKS); for (int i = 0, k = 0; i < nrk && k < nrk * 20; k++) {   // boulders: mostly at the edges, a few out on the run
        float z = rnd01(r) * WORLD, side = rnd01(r) < .5f ? -1.0f : 1.0f, x = runX(z) + (rnd01(r) < .2f ? (rnd01(r) - .5f) * half : side * (half * .7f + rnd01(r) * 60)); vec3 p = canon(V(x, 0, z));
        if (z < 30 && fabsf(wrapDelta(x - runX(z))) < half * .6f) continue; if (!clearAt(p, 3)) continue;
        Prop q = {}; q.mesh = (u8)(M_ROCK0 + rnd32(r) % 2); q.shape = 2; q.scale = 0.6f + rnd01(r) * rnd01(r) * 2.2f; q.yaw = rnd01(r) * 2 * PI; q.pos = p; q.pos.y = w.height(p.x, p.z) + .1f * q.scale; q.r = .86f * q.scale; q.bound = 1.2f * q.scale; w.addProp(q); i++;
    }
    for (int i = 0, k = 0; i < 110 && k < 2000; k++) {   // ice crystals jutting from the snow, off the run (frost's)
        float z = rnd01(r) * WORLD, x = runX(z) + (rnd01(r) < .5f ? -1 : 1) * (half * .75f + rnd01(r) * 80); vec3 p = canon(V(x, 0, z)); if (!clearAt(p, 3)) continue;
        Prop q = {}; q.mesh = M_CRYSTAL; q.shape = 1; q.pos = p; q.pos.y = w.height(p.x, p.z) - .2f; q.yaw = rnd01(r) * 2 * PI; q.scale = 0.7f + rnd01(r) * 0.9f; q.r = .45f * q.scale; q.h = 4.2f * q.scale; q.bound = 4 * q.scale; w.addProp(q); i++;
    }
    int nt = (int)T(T_S_TREES); for (int i = 0, k = 0; i < nt && k < nt * 8; k++) {   // the forest: thick at the edges, thin on the run, none on the start line
        float z = rnd01(r) * WORLD, x = rnd01(r) * WORLD, dx = fabsf(wrapDelta(x - runX(z))); float keep = dx < half * .55f ? .05f : dx < half * .85f ? .3f : 1.0f; if (rnd01(r) > keep) continue;
        if (z < 30 && dx < half * .6f) continue; vec3 p = canon(V(x, 0, z)); vec3 n = w.normal(p.x, p.z); if (n.y < .62f || !clearAt(p, 1.2f)) continue;
        Prop q = {}; q.mesh = (u8)(M_TREE0 + rnd32(r) % 3); q.shape = 1; q.scale = 0.75f + rnd01(r) * 0.9f; q.pos = p; q.pos.y = w.height(p.x, p.z) - .1f; q.yaw = rnd01(r) * 2 * PI;
        q.r = .28f * q.scale; q.h = 7.5f * q.scale; q.tilt = 0; q.bound = 3.2f * q.scale; w.addProp(q); i++;
    }
}
vec3 skiSpawn(int self) {   // a line across the run near the top of the loop, one place per slot
    float z = 8 + (self / 8) * 6.0f, x = runX(z) + ((self % 8) - 3.5f) * 7.5f;
    for (int k = 0; k < 40; k++) { vec3 p = canon(V(x + (k ? rnd(-1, 1) * k * .4f : 0), 0, z + k * .7f)); p.y = world.floorAt(p + V(0, .3f, 0)); vec3 q = p; world.collide(q, 1.2f); if (len(delta(q, p)) < .01f) return p; }
    vec3 p = canon(V(x, 0, z)); p.y = world.height(p.x, p.z); return p;
}
vec3 trueNormal(vec3 at) const { vec3 n0 = world.surfNormal(at); float ny = tmax(n0.y, .05f); return norm(V(n0.x / ny, 1, n0.z / ny + slope)); }
// The skis: gravity pulls along them, the edges hold you against sliding sideways, A/D carve, W tuck, S brake, space charges a jump.
void skiPhys(int i, float carve, bool tuck, bool brake, bool jumpHeld, float dt) {
    Player& p = pl[i]; float g = T(T_S_GRAV); p.skiing = true; p.stance = 0; p.tuck = tuck; p.braking = brake; p.stanceF = approach(p.stanceF, tuck ? .55f : 0, dt * 3);
    p.skiYaw = wrapAngle(p.skiYaw + clampf(carve, -1, 1) * T(T_S_CARVE) * dt * (p.grounded ? 1.0f : .45f));
    vec3 hd = V(sinf(p.skiYaw), 0, -cosf(p.skiYaw)), n = trueNormal(p.pos + V(0, .2f, 0));
    if (p.grounded) {
        vec3 v = p.vel - n * dot(p.vel, n), gt = V(0, -g, 0) - n * dot(V(0, -g, 0), n), h = norm(hd - n * dot(hd, n)), sd = norm(cross(n, h));
        float along = dot(v, h), lat = dot(v, sd);
        along += dot(gt, h) * dt; lat += dot(gt, sd) * dt;
        float k = expf(-T(T_S_GRIP) * dt), lost = lat * (1 - k); lat *= k; along += fabsf(lost) * .6f * (along >= 0 ? 1.0f : -1.0f);   // the edges turn sideways speed into speed along the skis
        float spd = fabsf(along), drag = T(T_S_DRAG) * (tuck ? T(T_S_TUCK) : 1.0f) * spd * spd + .025f * g * n.y + (brake ? T(T_S_BRAKE) : 0);
        along = approach(along, 0, drag * dt); if (tuck && spd < 7) along += 3.5f * dt;   // skate off from a standstill
        p.vel = h * along + sd * lat;
        if (jumpHeld) { if (!p.charging) { p.charging = true; p.charge = 0; } p.charge = tmin(1.0f, p.charge + dt / tmax(.05f, T(T_S_CHARGE))); }
        else if (p.charging) { float jv = lerpf(T(T_S_JUMPMIN), T(T_S_JUMPMAX), p.charge); p.vel = p.vel + n * (jv * .4f) + V(0, jv * .6f, 0); p.grounded = false; p.charging = false; p.charge = 0; if (i == me) { if (au) au->ui(S_DASH, .3f, 1.3f); } else sound(S_DASH, p.pos, .5f, 10, 1.3f); }
    } else {
        p.vel.y -= g * dt; p.charging = jumpHeld && p.charging; if (!jumpHeld) p.charge = 0;
        float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z); if (hs > 1) { float a = wrapAngle(p.skiYaw - yawOf(p.vel)) * tmin(1.0f, 1.2f * dt); float c = cosf(a), s = sinf(a), vx = p.vel.x, vz = p.vel.z; p.vel.x = vx * c + vz * s; p.vel.z = -vx * s + vz * c; }   // lean the line a little in the air
    }
    float sp = len(p.vel); if (sp > T(T_S_MAX)) p.vel = p.vel * (T(T_S_MAX) / sp);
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
    Player& p = pl[i]; p.yaw = wrapAngle(c.yaw); p.pitch = clampf(c.pitch, -1.5f, 1.5f); p.weapon = W_RIFLE; bool sc = c.scope && p.alive; if (sc && !p.scoped && au) au->ui(S_SCOPE, .3f); p.scoped = sc;
    p.holding = p.scoped && c.sprint && p.breath > 0; p.breath = clampf(p.breath + (p.holding ? -dt / 4.5f : dt / 5), 0, 1);
    skiPhys(i, c.side, c.fwd > .1f, c.fwd < -.1f, c.jumpHeld, dt); if (!p.alive) return;
    bool trig = c.fire && !p.fireLatch; if (!c.fire) p.fireLatch = false;
    if (trig) { p.fireLatch = true; vec3 sw = p.scoped ? swayOf(p) : V(0, 0, 0); float y = p.yaw, pt = p.pitch; p.yaw += sw.x; p.pitch += sw.y; bool f = tryFire(i, 0); p.yaw = y; p.pitch = pt; if (f) { recoil += WPN[0].kick * .8f; recoilYaw += WPN[0].kick * rnd(-.3f, .3f); shake = tmax(shake, .6f); } }
}
void skiBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.modeT -= dt;
    // the line: down the fall line, back toward the middle of the run, around whatever is ahead
    float off = wrapDelta(p.pos.x - runX(p.pos.z)), half = T(T_S_RUNW) * .5f; float want = yawOf(V(clampf(-off / (half * .6f), -1, 1) * .55f + sinf(now * .3f + i) * .15f, 0, 1));
    float best = want, bs = -1e9f; for (int k = 0; k < 7; k++) { float a = want + (k - 3) * .22f, sc = -fabsf((float)(k - 3)) * .2f; vec3 hd = V(sinf(a), 0, -cosf(a));
        for (float dd = 4; dd < 26; dd += 2.5f) { vec3 q = canon(p.pos + hd * dd); bool hit = false; world.nearby(q, 3, [&](const Prop& o) { if (o.shape == 6 || !o.shape) return; vec3 e = delta(q, o.pos); if (e.x * e.x + e.z * e.z < (o.r + 1.1f) * (o.r + 1.1f)) hit = true; }); if (hit) { sc -= (30 - dd) * .3f; break; } }
        if (sc > bs) { bs = sc; best = a; } }
    float carve = clampf(wrapAngle(best - p.skiYaw) * 2.5f, -1, 1); bool tuck = bs > -1 && len(p.vel) < 36, brake = bs < -4 && len(p.vel) > 18;
    // the rifle: find someone, lead them, fire when the crosshair settles
    static const float E0[3] = { .05f, .032f, .02f }, REACT[3] = { 1.4f, .9f, .55f };
    if (b.senseT <= 0) { b.senseT = .2f + .003f * i; int tg = -1; float bd = 160; vec3 e = eye(p);
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 d = delta(eye(pl[j]) - V(0, .3f, 0), e); float L = len(d); if (L < bd && world.sees(e, e + d)) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * rnd(.6f, 1.3f); b.offY = cosf(a) * m; b.offP = sinf(a) * m * .6f; } }
    float wy = p.skiYaw, wp = -.05f; bool fire = false;
    if (b.target >= 0 && pl[b.target].alive) {
        Player& q = pl[b.target]; vec3 d = delta(eye(q) - V(0, .35f, 0), eye(p)); d.y -= slope * d.z; float L = len(d); float tt = bal.timeAt(W_RIFLE, L); vec3 a = d + (q.vel - p.vel * 0) * tt;
        b.onT += dt; float k = expf(-dt / .8f); b.offY *= k; b.offP *= k; wy = yawOf(a) + b.offY; wp = pitchOf(a) + bal.dropAt(W_RIFLE, L) - bal.zero + b.offP;
        float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch); if (b.onT > REACT[skill] && er < .5f / tmax(L, 1.0f) + .002f && now >= p.nextFire) fire = true; p.scoped = L > 30;
    } else p.scoped = false;
    float mt = 7 * dt; p.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); p.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.4f, 1.4f); p.weapon = W_RIFLE;
    bool jump = false; if (p.grounded && rnd() < dt * .08f) b.hookT = rnd(.1f, .35f); if (b.hookT > 0) { b.hookT -= dt; jump = true; }
    skiPhys(i, carve, tuck, brake, jump, dt); if (!p.alive) return;
    if (fire && tryFire(i, 0)) { b.onT = 0; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * .8f; b.offY += cosf(a) * m; b.offP += fabsf(sinf(a)) * m; }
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
vec3 cubeSpawn(int self) {
    vec3 best = V(cubeL * .5f, cubeL * .5f, cubeL * .5f); float bs = -1;
    for (int k = 0; k < 60; k++) { vec3 p = V(rnd() * cubeL, rnd() * cubeL, rnd() * cubeL); bool ok = true; for (size_t j = 0; j < orbs.size() && ok; j++) if (len(dlt(p, orbs[j].c)) < orbs[j].r + 3) ok = false; if (!ok) continue;
        float md = cubeL; for (int i = 0; i < MAXP; i++) if (i != self && pl[i].used && pl[i].alive) md = tmin(md, len(dlt(pl[i].pos, p))); md += rnd(0, 8); if (md > bs) { bs = md; best = p; } }
    return best;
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
    Player& p = pl[i]; if (!p.alive || phase || p.railT > 0) return; p.railT = T(T_P_RELOAD); vec3 a = p.pos, d = norm(-p.ori.z); int who; float L = railTrace(a, d, T(T_P_RANGE), i, who);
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
    static const float E0[3] = { .05f, .03f, .018f }, REACT[3] = { .9f, .55f, .3f };
    if (b.senseT <= 0) { b.senseT = .15f + .003f * i; int tg = -1; float bd = 1e9f;
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 d = dlt(pl[j].pos, p.pos); float L = len(d); int w; float t = railTrace(p.pos, d * (1 / tmax(L, .01f)), L + 2, i, w); bool clear = w == j || t >= L - 1.2f; float sc = L + (clear ? 0 : 40); if (sc < bd) { bd = sc; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); } }
    vec3 f = -p.ori.z, want = f; float fwd = .3f, side = 0, up = 0; bool fire = false, boost = false;
    if (b.target >= 0 && pl[b.target].alive) {
        Player& q = pl[b.target]; vec3 d = dlt(q.pos, p.pos); float L = len(d); vec3 dn = d * (1 / tmax(L, .01f)); b.onT += dt; float k = expf(-dt / .7f); b.offY *= k; b.offP *= k;
        want = norm(dn + p.ori.x * b.offY + p.ori.y * b.offP);
        fwd = L > 28 ? 1.0f : L < 12 ? -.6f : .2f; if (b.strafeT <= 0) { b.strafe = rnd() < .5f ? -1.0f : 1.0f; b.strafeT = rnd(.6f, 1.8f); b.scanDir = rnd(-1, 1); } side = b.strafe; up = b.scanDir;
        int w; float t = railTrace(p.pos, f, L + 2, i, w); if (w == b.target && b.onT > REACT[skill] && p.railT <= 0) fire = true; (void)t;
        if (L > 40 && p.boostCd <= 0 && rnd() < dt) boost = true;
    } else { vec3 g = dlt(b.goal, p.pos); if (len(g) < 6 || b.modeT <= 0) { b.goal = V(rnd() * cubeL, rnd() * cubeL, rnd() * cubeL); b.modeT = rnd(4, 9); } b.modeT -= dt; want = norm(g); fwd = .8f; }
    for (size_t k = 0; k < orbs.size(); k++) { vec3 d = dlt(orbs[k].c, p.pos); float t = dot(d, f); if (t > 0 && t < orbs[k].r + 9) { vec3 off = d - f * t; if (len(off) < orbs[k].r + 2) { up = dot(off, p.ori.y) > 0 ? -1.0f : 1.0f; fwd = tmin(fwd, .3f); } } }
    float ang = acosf(clampf(dot(f, want), -1, 1)), mx = 2.6f * T(T_P_TURN) * dt; if (ang > 1e-4f) { vec3 ax = norm(cross(f, want)); float a = tmin(ang, mx); p.ori.x = rotAxis(p.ori.x, ax, a); p.ori.y = rotAxis(p.ori.y, ax, a); p.ori.z = rotAxis(p.ori.z, ax, a); orthoXf(p.ori); }
    oriToAngles(p); cubeFly(i, fwd, side, up, boost, dt); if (fire) { fireRail(i); b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); }
}
