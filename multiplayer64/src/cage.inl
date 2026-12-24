// cage.inl - included inside struct Game (game.h). PANOPTIK: a bullet hell. A huge white room, a ring of laser cages, one player in each.
// Shots come in off the walls of every cage, each one marked by a short telegraph. Touch one and you're dead; the last one dodging wins.
// The whole schedule is a function of the round's seed and its clock, so every cage (and every machine) gets the same patterns and
// nothing has to be sent. Only the aimed shots differ: they go for whoever is in that cage. A shot belongs to one cage, dies at its walls,
// and is only ever tested against that cage's player. Each machine decides hits for its own people.
static constexpr float CAGE_C = 128;   // the middle of the ring, x and z (this map is 256 m)
enum { AIM_NONE, AIM_AT, AIM_LEAD, AIM_FREEZE };   // a pattern shot; straight at you; ahead of you; aim frozen a moment before it fires
struct CShot { vec3 p, v; float t0, warn, lockT, w, r, sp, out; u32 id; u8 aim, kind; bool locked, fired; };   // cage space. t0: when it fires, w: how fast its path curls (rad/s), out: when it met a wall
std::vector<CShot> cshots[MAXP]; int cageOf[MAXP] = { 0 }, cageN = 2; float cageS = 11, cageH = 5, cageR = 20;
float cageT = 0, cageNextA = 0, cageNextB = 0, cageSnd = 0; int cageNA = 0, cageNB = 0, cageLastB = -1; int cageKills[12] = { 0 }; bool cageGod = false;  // cageGod: only the self-test's camera (--hidden)

// ---- the room
void cageAxes(int k, vec3& c, vec3& ax, vec3& az) const { float a = 2 * PI * k / tmax(1, cageN); az = V(cosf(a), 0, sinf(a)); ax = V(-az.z, 0, az.x); c = V(CAGE_C, 0, CAGE_C) + az * cageR; }   // az points away from the middle
vec3 cageIn(int k, vec3 p) const { vec3 c, ax, az; cageAxes(k, c, ax, az); vec3 d = p - c; return V(dot(d, ax), p.y, dot(d, az)); }
vec3 cageOut(int k, vec3 q) const { vec3 c, ax, az; cageAxes(k, c, ax, az); return c + ax * q.x + az * q.z + V(0, q.y, 0); }
vec3 cageDir(int k, vec3 q) const { vec3 c, ax, az; cageAxes(k, c, ax, az); return ax * q.x + az * q.z + V(0, q.y, 0); }
int cageNear(vec3 p) const { int b = 0; float bd = 1e9f; for (int k = 0; k < cageN; k++) { float d = len(p - cageOut(k, V(0, 0, 0))); if (d < bd) { bd = d; b = k; } } return b; }
void cageGenerate(u32 seed) {
    World& w = world; mapId = MAP_HILLS; w.seed = seed; w.map = MAP_HILLS; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    for (int i = 0; i < HN * HN; i++) w.h[i] = 0;
    cageN = (int)clampf((float)(seed & 15u), 2, MAXP); cageS = T(T_C_SIZE); cageH = T(T_C_HEIGHT);   // the host packs the player count into the seed's low bits (beginRound)
    float half = cageS * .5f; cageR = half + tmax(3.5f, cageN > 2 ? (half + T(T_C_GAP) * .5f) / tanf(PI / cageN) : 0.0f);   // the inner corners of neighbours are what nearly touch
    cageT = 0; cageNextA = 1.4f; cageNextB = 2.2f; cageNA = cageNB = 0; cageLastB = -1; cageSnd = 0; cageWonT = 0;
}
vec3 cageSpawn(int self) const { return cageOut(slotOf(self) % cageN, V(0, 0, 0)); }

// ---- what's coming
float cageHeat(float t) const { float r = tmax(5.0f, T(T_C_RAMP)), s = t - T(T_SUDDEN); return t / r + (s > 0 ? T(T_C_SUDDEN) + 2 * s / r : 0.0f); }   // 0 at the start, 1 after half a minute, then sudden death jumps it and triples how fast it climbs
static vec3 turnY(vec3 v, float a) { float c = cosf(a), s = sinf(a); return V(v.x * c - v.z * s, v.y, v.x * s + v.z * c); }
void cageEdge(float u, vec3& p, vec3& n) const {   // a point on the walls, u 0..4 once round, and the way in
    u = fmodf(u, 4.0f); if (u < 0) u += 4; int s = tmin(3, (int)u); float h = cageS * .5f - .03f, f = (u - s) * 2 * h - h;
    if (s == 0) { p = V(f, 0, -h); n = V(0, 0, 1); } else if (s == 1) { p = V(h, 0, f); n = V(-1, 0, 0); } else if (s == 2) { p = V(-f, 0, h); n = V(0, 0, -1); } else { p = V(-h, 0, -f); n = V(1, 0, 0); }
}
static vec3 shotAt(const CShot& s, float t) {
    float a = t - s.t0; if (a <= 0) return s.p; if (fabsf(s.w) < 1e-3f) return s.p + s.v * a;
    float sn = sinf(s.w * a), cs = 1 - cosf(s.w * a); return V(s.p.x + (s.v.x * sn - s.v.z * cs) / s.w, s.p.y + s.v.y * a, s.p.z + (s.v.z * sn + s.v.x * cs) / s.w);
}
void cageVolley(int track, int n, float t, bool live) {   // track 0: the guns that aim at you. track 1: the patterns
    u32 r = (roundSeed ^ ((u32)(n * 2 + track) * 747796405u)) * 2654435761u + 977u; if (!r) r = 1; rnd32(r); rnd32(r);
    float h = cageHeat(t), sp = T(T_C_SPEED) * (1 + .22f * tmin(h, 7.0f)), slow = clampf(5 / T(T_C_SPEED), .5f, 2), warn = tmax(.35f, T(T_C_WARN) * (1 - .07f * h)), S = cageS; std::vector<CShot> out; u32 id = (u32)(n * 2 + track) * 512u;
    auto put = [&](float at, vec3 p, float y, vec3 v, float w, int aim) { CShot s = {}; s.p = V(p.x, y, p.z); s.v = v; s.t0 = t + warn + at * slow; /* slower balls, longer waits: a pattern keeps its shape */ s.warn = warn; s.w = w; s.r = .15f; s.sp = len(v); s.out = -1; s.id = id++; s.aim = (u8)aim; s.lockT = t + warn - T(T_C_FREEZE); out.push_back(s); };
    vec3 p, d; const float D2R = PI / 180;
    if (track == 0) {
        int guns = 1 + (h > 1.4f) + (h > 3.0f), burst = 1 + (h > .7f) + (h > 2.2f), aim = AIM_AT + (int)(rnd32(r) % 3);
        for (int g = 0; g < guns; g++) { cageEdge(rnd01(r) * 4, p, d); float y = 1.0f + rnd01(r) * 1.4f, k = aim == AIM_FREEZE ? 1.6f : 1.3f; for (int b = 0; b < burst; b++) put(b * .13f, p, y, d * (sp * k), 0, aim); }
    } else {
        int kinds = h < .35f ? 4 : 8, kind = (int)(rnd32(r) % kinds); if (kind == cageLastB) kind = (kind + 1) % kinds; cageLastB = kind; float gw = tmax(1.5f, 3.0f - .45f * h), u0 = rnd01(r) * 4, sg = rnd01(r) < .5f ? -1.0f : 1.0f; int side = (int)(rnd32(r) & 3);
        if (kind == 0) {   // a curtain across the room with one gap in it, then another with the gap moved a little
            float g = S * (.2f + .6f * rnd01(r)); int waves = 1 + (h > .8f) + (h > 2.4f);
            for (int w = 0; w < waves; w++) { for (float x = .3f; x < S; x += .85f) if (fabsf(x - g) > gw * .5f) { cageEdge(side + x / S, p, d); put(w * .95f, p, .7f, d * sp, 0, 0); put(w * .95f, p, 1.5f, d * sp, 0, 0); } g = clampf(g + (rnd01(r) * 2 - 1) * 2.6f, S * .15f, S * .85f); }
        } else if (kind == 1) {   // a low line with no gap: jump it
            int waves = 1 + (h > 1.0f); for (int w = 0; w < waves; w++) for (float x = .2f; x < S; x += .6f) { cageEdge(side + (w & 1) * 2 + x / S, p, d); put(w * 1.15f, p, .30f, d * sp, 0, 0); }
        } else if (kind == 2) {   // three fans from one spot, each slotting between the last
            int N = tmin(17, 9 + (int)(h * 2)); cageEdge(u0, p, d); for (int w = 0; w < 3; w++) for (int k = 0; k < N; k++) put(w * .42f, p, 1.1f, turnY(d, ((k + (w & 1) * .5f) / (N - 1) - .5f) * 150 * D2R) * sp, 0, 0);
        } else if (kind == 3) {   // a comb: lanes from one side, then the opposite side fills the spaces between
            float pitch = tmax(2.3f, 3.4f - .35f * h); for (int w = 0; w < 4; w++) for (float x = (w & 1) ? .4f + pitch * .5f : .4f; x < S; x += pitch) { cageEdge(side + (w & 1) * 2 + ((w & 1) ? S - x : x) / S, p, d); put(w * .7f, p, .7f, d * sp, 0, 0); put(w * .7f, p, 1.5f, d * sp, 0, 0); }
        } else if (kind == 4) {   // a hose, sweeping side to side
            int N = 38 + (int)tmin(20.0f, h * 6); cageEdge(u0, p, d); for (int k = 0; k < N; k++) put(k * .06f, p, 1.1f, turnY(d, sg * 72 * D2R * sinf(k * .17f)) * sp, 0, 0);
        } else if (kind == 5) {   // a spiral: the muzzle runs round the walls firing inward at a slant, and later on the shots curl too
            int N = 46 + (int)tmin(26.0f, h * 8); float sl = sg * (16 + 20 * rnd01(r)) * D2R, curl = h > .7f ? sg * .35f : 0.0f;
            for (int k = 0; k < N; k++) { cageEdge(u0 + sg * k * 5.2f / N, p, d); vec3 in = norm(V(-p.x, 0, -p.z)); put(k * 2.8f / N, p, 1.1f, turnY(in, sl) * sp, curl / slow, 0); }
        } else if (kind == 6) {   // all four walls close in on the middle at once. Get out through the gap
            int N = (int)(4 * S / .9f); float gu = gw * 1.45f / S; for (int k = 0; k < N; k++) { float u = 4.0f * k / N, e = fabsf(u - u0); if (tmin(e, 4 - e) < gu * .5f) continue; cageEdge(u, p, d); put(0, p, 1.1f, V(-p.x, 0, -p.z) * (sp / (S * .5f)), 0, 0); }
        } else {   // a pinwheel: four hoses in the corners turning together
            int N = 13 + (int)tmin(8.0f, h * 2); for (int k = 0; k < N; k++) for (int c = 0; c < 4; c++) { cageEdge(c + .001f, p, d); vec3 in = norm(V(-p.x, 0, -p.z)); put(k * .14f, p, 1.1f, turnY(in, sg * (k / (float)(N - 1) - .5f) * 80 * D2R) * sp, 0, 0); }
        }
    }
    if (track) for (size_t j = 0; j < out.size(); j++) out[j].kind = (u8)cageLastB;
    if (live) for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && cshots[i].size() + out.size() < 700) cshots[i].insert(cshots[i].end(), out.begin(), out.end());
}
void cageAim(int i, CShot& s) const {   // point it at whoever is in the cage
    const Player& p = pl[i]; vec3 q = cageIn(cageOf[i], p.pos) + V(0, eyeHeight(p.stanceF) * .62f, 0);
    if (s.aim == AIM_LEAD) { vec3 c, ax, az; cageAxes(cageOf[i], c, ax, az); vec3 v = V(dot(p.vel, ax), 0, dot(p.vel, az)), q0 = q; float h = cageS * .5f - .35f; for (int k = 0; k < 3; k++) { q = q0 + v * (len(q - s.p) / tmax(1.0f, s.sp) + tmax(0.0f, s.t0 - cageT)); q.x = clampf(q.x, -h, h); q.z = clampf(q.z, -h, h); } }
    vec3 d = q - s.p; if (len(d) > .05f) s.v = norm(d) * s.sp;
}
static float bodyDist(vec3 s, vec3 feet, float eyeH) { vec3 d = s - feet; d.y -= clampf(d.y, .2f, eyeH - .05f); return len(d); }   // to the line up the middle of a body
float cageWonT = 0; int cageBits = 5;   // how long ago the round ended, and how many bits of paper each ball makes
void confetti(vec3 at, int n) {
    static const vec3 C[6] = { { .95f, .07f, .12f }, { 1, .70f, .05f }, { .10f, .72f, .22f }, { .08f, .42f, .95f }, { .95f, .18f, .65f }, { .05f, .75f, .75f } };
    for (int k = 0; k < n; k++) { Part q = {}; vec3 r = norm(V(rnd(-1, 1), rnd(-.5f, 1.2f), rnd(-1, 1))); q.p = at + r * .08f; q.v = r * rnd(1.5f, 6) + V(0, rnd(.5f, 2.5f), 0); q.life = rnd(2.5f, 5); q.size = rnd(.04f, .07f); q.grav = 2.6f; q.col = C[(int)rnd(0, 5.99f)] * rnd(.85f, 1.05f); q.a = 1; q.heat = .2f; q.chunky = true; q.kind = 5; q.rot = rnd(0, 6.28f); q.rotV = rnd(5, 13) * (rnd() < .5f ? -1.0f : 1.0f); parts.push_back(q); }
}
void cageParty(float dt) {   // somebody won: the balls still hanging in their cage pop into confetti, the near ones first and then outward
    int i = roundWinner; if (i < 0 || i >= MAXP || !pl[i].used) return; std::vector<CShot>& L = cshots[i]; int k = cageOf[i]; vec3 me0 = cageIn(k, pl[i].pos) + V(0, 1.1f, 0);
    if (cageWonT <= 0) {   // whatever hadn't come out of the wall yet, or was already gone into one, just goes
        for (size_t j = 0; j < L.size();) if (L[j].out >= 0 || cageT < L[j].t0 - L[j].warn) { L[j] = L.back(); L.pop_back(); } else j++;
        cageBits = (int)clampf(1200.0f / tmax((size_t)1, L.size()), 3, 45); cageSnd = 0; }   // the particle list holds 1500
    cageWonT += dt; cageSnd -= dt;
    for (size_t j = 0; j < L.size();) {
        vec3 q = shotAt(L[j], cageT); if (cageWonT < .15f + len(q - me0) * .07f) { j++; continue; }
        vec3 w = cageOut(k, q); confetti(w, cageBits); if (cageSnd <= 0) { sound(S_POP, w, .7f, 22, rnd(1.1f, 1.9f)); cageSnd = .035f; } L[j] = L.back(); L.pop_back();
    }
}
void cageStep(float dt) {
    if (rstate == RS_PLAY) { float err = playT - cageT - dt; if (fabsf(err) > .3f) cageT = playT; else cageT += dt + clampf(err, -dt * .5f, dt * .5f); }   // follows the round's clock but never jitters with the host's packets
    if (rstate == RS_RESULT || rstate == RS_MATCHEND) cageParty(dt);
    if (rstate != RS_PLAY) return;   // the round is over: everything hangs where it was (until the winner's pops)
    float rate = tmax(.1f, T(T_C_RATE)); int guard = 0;
    while (cageNextA <= cageT && guard++ < 2000) { cageVolley(0, cageNA, cageNextA, cageNextA > cageT - .6f); cageNA++; cageNextA += 1.6f / ((1 + cageHeat(cageNextA)) * rate); }
    while (cageNextB <= cageT && guard++ < 2000) { cageVolley(1, cageNB, cageNextB, cageNextB > cageT - .6f); cageNB++; cageNextB += 4.2f / ((1 + cageHeat(cageNextB)) * rate); }   // late (a jumped clock, someone joining): worked out but not fired, so the order stays the same for everyone
    cageSnd -= dt; float hx = cageS * .5f;
    for (int i = 0; i < MAXP; i++) {
        Player& p = pl[i]; std::vector<CShot>& L = cshots[i]; if (!p.used || !p.alive) { L.clear(); continue; }
        int k = cageOf[i]; vec3 feet = cageIn(k, p.pos); float eh = eyeHeight(p.stanceF); bool hit = false;
        for (size_t j = 0; j < L.size();) {
            CShot& s = L[j]; if (s.out >= 0) { if (cageT - s.out > .16f) { L[j] = L.back(); L.pop_back(); } else j++; continue; }
            if (s.aim && !s.locked) { cageAim(i, s); if (cageT >= s.t0 || (s.aim == AIM_FREEZE && cageT >= s.lockT)) { s.locked = true; if (i == me && s.aim == AIM_FREEZE) sound(S_PIP, cageOut(k, s.p), .5f, 8, 2.1f); } }
            if (cageT < s.t0) { j++; continue; }
            if (!s.fired) { s.fired = true; if (i == me && (s.aim || cageSnd <= 0)) { sound(S_DASH, cageOut(k, s.p), s.aim ? .55f : .3f, 7, s.aim ? 1.9f : 2.4f); cageSnd = .07f; } }
            vec3 q = shotAt(s, cageT);
            if (mine(i) && !hit) { int n = tmax(1, (int)ceilf(s.sp * dt / .1f)); for (int c = 0; c < n && !hit; c++) if (bodyDist(shotAt(s, cageT - dt * c / n), feet, eh) < s.r + T(T_C_HIT)) { hit = true; cageKills[s.aim ? s.aim : 4 + s.kind]++; } }
            if (cageT - s.t0 > .05f && (fabsf(q.x) > hx || fabsf(q.z) > hx || q.y < .02f || q.y > cageH)) { s.out = cageT; q.x = clampf(q.x, -hx, hx); q.z = clampf(q.z, -hx, hx); q.y = clampf(q.y, .02f, cageH); s.p = q; s.v = V(0, 0, 0); s.w = 0; }   // the walls let nothing out
            j++;
        }
        if (hit && !(cageGod && i == me)) hurtMine(i, 1000, C_SHOT);
    }
}

// ---- people
void cageKeep(int i) {   // the walls
    Player& p = pl[i]; int k = cageOf[i]; vec3 c, ax, az; cageAxes(k, c, ax, az); vec3 q = cageIn(k, p.pos); float h = cageS * .5f - .35f, x = clampf(q.x, -h, h), z = clampf(q.z, -h, h);
    if (x != q.x) { float v = dot(p.vel, ax); if (v * q.x > 0) p.vel = p.vel - ax * v; } if (z != q.z) { float v = dot(p.vel, az); if (v * q.z > 0) p.vel = p.vel - az * v; }
    if (x != q.x || z != q.z) p.pos = cageOut(k, V(x, q.y, z));
}
void cageLocal(int i, Cmd c, float dt) {
    c.hook = c.reel = c.reload = c.ski = c.fire = c.scope = false; c.weapon = W_RIFLE; c.stance = tmin(c.stance, 1);
    float l = sqrtf(c.fwd * c.fwd + c.side * c.side), k = T(T_C_WALK) / tmax(1.0f, T(T_M_WALK)); if (l > 1) k /= l; c.fwd *= k; c.side *= k;
    move(i, c, dt); pl[i].scoped = pl[i].aiming = false; cageKeep(i);
}
void cageBot(int i, float dt) {   // tries a step each way, with and without a jump, against every shot it has noticed, and takes the clearest
    static const float THINK[3] = { .24f, .16f, .10f }, BLIND[3] = { .04f, .018f, .008f };   // how often they look, and how many shots they simply never see
    Player& p = pl[i]; Brain& b = p.b; int k = cageOf[i]; b.senseT -= dt; bool jump = false;
    if (b.senseT <= 0) {
        b.senseT = THINK[skill] * .4f * T(T_BOTREACT) * rnd(.7f, 1.3f); vec3 q = cageIn(k, p.pos); float h = cageS * .5f - .35f, sp = T(T_C_WALK), best = -1e9f, R = .15f + T(T_C_HIT), jv = T(T_M_JUMP), g = T(T_M_GRAV); int pick = 0; const std::vector<CShot>& L = cshots[i];
        const int N = 20; const float DT = .08f; static std::vector<vec3> at; static std::vector<int> from; at.clear(); from.clear();   // where every shot will be over the next second and a half, worked out once
        for (size_t j = 0; j < L.size(); j++) { const CShot& s = L[j]; if (s.out >= 0 || (s.aim && !s.locked) || (hash2((int)s.id, i, roundNo) & 1023) < BLIND[skill] * 1024) continue;
            int n0 = s.t0 > cageT ? (int)ceilf((s.t0 - cageT) / DT) : 0; if (n0 >= N) continue; from.push_back(n0); for (int n = 0; n < N; n++) at.push_back(shotAt(s, cageT + n * DT)); }
        static const float GO[3] = { .08f, .32f, 9 }; const float grip = expf(-11 * DT); vec3 dir[8], ca, cx, cz; cageAxes(k, ca, cx, cz); const vec3 v0 = V(dot(p.vel, cx), 0, dot(p.vel, cz)); for (int d = 0; d < 8; d++) dir[d] = V(cosf(d * PI / 4), 0, sinf(d * PI / 4));
        for (int c = 0; c < (p.grounded ? 34 : 25); c++) {   // 0 stay put, 1-24 eight ways for a short step, a longer one or all the way, 25-33 jump on the spot or each way
            bool jp = c >= 25; int di = c == 0 || c == 25 ? -1 : jp ? c - 26 : (c - 1) % 8; float go = jp ? 9.0f : c ? GO[(c - 1) / 8] : 0.0f; vec3 d = di >= 0 ? dir[di] : V(0, 0, 0), f[N];
            { vec3 x = q, u = v0; float vy = jp ? jv : p.vel.y; bool air = jp || !p.grounded; f[0] = q;   // moved the way move() does it: quick feet, but in the air you mostly go where you were going
              for (int n = 1; n < N; n++) { vec3 w = d * (n * DT <= go + .001f ? sp : 0.0f), was = u; if (air) { float al = dot(u, d); u = u + d * clampf(8 - al, 0, 5 * DT); } else u = w + (u - w) * grip; x.x = clampf(x.x + (was.x + u.x) * .5f * DT, -h, h); x.z = clampf(x.z + (was.z + u.z) * .5f * DT, -h, h);
                if (air) { x.y += vy * DT - .5f * g * DT * DT; vy -= g * DT; if (x.y <= 0) { x.y = 0; air = false; } } f[n] = x; } }
            float clear = .8f, side = len(V(f[N - 1].x, 0, f[N - 1].z)) * .05f + (jp ? .5f : 0.0f) + (di >= 0 ? .06f : 0.0f) - rnd(0, .05f);
            for (size_t j = 0; j < L.size(); j++) if (L[j].aim && !L[j].locked) { vec3 e = f[7] - L[j].p; e.y = 0; side += tmax(0.0f, 4 - len(e)) * .5f; }   // a gun warming up: don't stand in front of it
            for (size_t j = 0; j < from.size() && clear * 4 - side > best; j++) { const vec3* a = &at[j * N]; vec3 was = a[from[j]] - f[from[j]];
                for (int n = from[j]; n < N; n++) { vec3 rel = a[n] - f[n], u = rel - was; float uu = u.x * u.x + u.z * u.z, w = uu > 1e-6f ? clampf(-(was.x * u.x + was.z * u.z) / uu, 0, 1) : 1.0f;   // the closest it came since the last look, or a fast one would step right over you
                    float m = bodyDist(was + u * w, V(0, 0, 0), 1.64f) - R; clear = tmin(clear, m < .08f ? m - 1 + n * DT * .4f : m); was = rel; } }   // a hit is always worse than a miss, a late one a little less bad than a soon one
            float e = clear * 4 - side; if (e > best) { best = e; pick = c; }
        }
        int di = pick == 0 || pick == 25 ? -1 : pick > 25 ? pick - 26 : (pick - 1) % 8; b.goal = di >= 0 ? dir[di] : V(0, 0, 0); jump = pick >= 25;
    }
    vec3 c0, ax, az; cageAxes(k, c0, ax, az); float wy = yawOf(az * -1.0f) + sinf(now * .6f + i * 2) * .9f, mt = 4 * dt; vec3 want = cageDir(k, b.goal);
    Cmd c; memset(&c, 0, sizeof c); c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = 0; vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(want, f); c.side = dot(want, r); c.jump = jump; cageLocal(i, c, dt);
}
int cageThreats(int i, float* ang, float* amt, int mx) const {   // for the HUD: shots about to hit you, as angles from where you're looking
    int n = 0; const Player& p = pl[i]; if (!p.alive) return 0; int k = cageOf[i]; vec3 f = cageIn(k, p.pos); float eh = eyeHeight(p.stanceF);
    for (size_t j = 0; j < cshots[i].size() && n < mx; j++) { const CShot& s = cshots[i][j]; if (s.out >= 0 || cageT < s.t0) continue;
        for (float t = 0; t < .8f; t += .06f) if (bodyDist(shotAt(s, cageT + t), f, eh) < s.r + T(T_C_HIT) + .25f) { vec3 d = cageDir(k, shotAt(s, cageT) - f); d.y = 0; if (len(d) < .05f) break; ang[n] = wrapAngle(yawOf(d) - p.yaw); amt[n++] = 1 - t / .8f; break; } }
    return n;
}
