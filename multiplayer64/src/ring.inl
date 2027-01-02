// ring.inl - included inside struct Game (game.h). BULLSEYE: a race. Everybody starts on the rim of a ring of platforms hanging in a void,
// facing the middle, and the first one to stand on the disc in the middle takes the star. Nobody has a weapon.
// The ring is eight slices. One slice is laid out at random from the round's seed (several ways through, holes, steps you only make by
// your fingertips, pads nobody can reach) and copied to the other seven, so everyone has exactly the same run ahead of them.
// Fall and you're put back on your start pad. Sudden death: the ring falls away from the rim inward, and a fall is the end.
// The pads are the world's islands (so feet, ragdolls and cameras already know them); only their look and the rules are in here.
static constexpr float RING_C = 128, RING_Y = 40;   // the middle (x and z; this map is 256 m), and the height the pads hang about
static const int RING_SL = 8, RING_MAX = 110;
struct RPad { float rad, ang, y, r; };   // in its slice: how far from the middle, the angle off the slice's centre line, the height of its top, its radius
std::vector<RPad> rpad;                  // one slice. Pad 0 is the start; the last entry is the goal in the middle
std::vector<u8> rhop;                    // rhop[a * n + b]: from pad a to pad b in one jump? 0 no, 1 at a walk, 2 only flat out or by your fingertips
std::vector<std::pair<short, short>> rlink;   // pads near enough each other to have a line drawn between them
std::vector<float> ringY0; std::vector<u8> ringFell;   // every island's height before the rim began to fall, and whether it has gone
mutable int ringWhy[4] = { 0, 0, 0, 0 }; u8 ringFail[MAXP] = {}; int ringS = 0, ringFalls = 0, ringTry = 0; float ringR0 = 84, ringLow = RING_Y, ringWinT = 0; bool ringWarped = false; short ringNext[MAXP][RING_MAX + 1];

static vec3 ringFlat(const RPad& p) { return V(cosf(p.ang) * p.rad, 0, sinf(p.ang) * p.rad); }
static vec3 ringAt(const RPad& p, int k) { float a = 2 * PI * k / RING_SL + p.ang; return V(RING_C + cosf(a) * p.rad, p.y, RING_C + sinf(a) * p.rad); }
int ringIsl(int k, int j) const { return j >= ringS ? RING_SL * ringS : k * ringS + j; }
int ringSlice(int self) const { int n = (int)clampf((float)(roundSeed & 15u), 1, (float)RING_SL); return (slotOf(self) % n) * RING_SL / n; }   // spread evenly round the ring
vec3 ringSpawn(int self) const { return rpad.empty() ? V(RING_C, RING_Y, RING_C) : ringAt(rpad[0], ringSlice(self)); }

// ---- what a jump can do
static float ringAir(float dh, float jv, float g) { float q = jv * jv - 2 * g * dh; return q < 0 ? -1.0f : (jv + sqrtf(q)) / g; }   // seconds until you come down on something dh higher (under 0: never)
static int ringHop(const RPad& a, const RPad& b, float d) {
    float jv = T(T_M_JUMP), g = T(T_M_GRAV), w = T(T_M_WALK), gap = d - a.r - b.r, dh = b.y - a.y; if (dh < -7) return 0;
    float t = ringAir(dh, jv, g); if (t > 0 && dh < .9f && gap + .5f < w * t * .8f) return 1;
    t = ringAir(dh - .6f, jv, g); return t > 0 && gap + .2f < w * 1.535f * t * .85f ? 2 : 0;   // sprinting, and caught by the edge
}

// ---- one slice
bool ringBuild(u32 r, int att, std::vector<RPad>& P) const {
    const float R0 = ringR0, HALF = PI / RING_SL; const bool plain = att >= 1400; P.clear(); RPad st = { R0, 0, RING_Y, 2.4f }; P.push_back(st);
    float p1 = rnd01(r) * 6.28f, p2 = rnd01(r) * 6.28f, amp = plain ? .35f : 1.0f;
    struct Hole { float rad, x, r; }; Hole hole[6]; int nh = plain ? 0 : 3 + (int)(rnd32(r) % 3);
    for (int h = 0; h < nh; h++) { hole[h].rad = 34 + rnd01(r) * (R0 - 46); hole[h].x = (rnd01(r) * 2 - 1) * hole[h].rad * tanf(HALF) * .8f; hole[h].r = tmin(4.5f + rnd01(r) * 4.0f, hole[h].rad * tanf(HALF) * .58f); }   // never so wide it shuts the slice
    const float rIn = 10.3f, rOut = R0 - 7.0f; const int NR = tmax(2, (int)((rOut - rIn) / 6.8f + .5f)); const float drop = plain ? 0.0f : .08f + rnd01(r) * .12f;   // the rings are spaced to fit, so the first and the last hop are always on
    for (int ri = NR; ri >= 0; ri--) { float rr = rIn + (rOut - rIn) * ri / NR + (ri > 0 && ri < NR ? (rnd01(r) - .5f) * .8f : 0.0f);
        float use = tmax(0.0f, HALF - 2.5f / rr); int n = 1 + (int)(2 * use * rr / 6.2f);
        for (int l = 0; l < n; l++) {
            float u = n == 1 ? 0.0f : clampf((l / (float)(n - 1) * 2 - 1) * use + (rnd01(r) - .5f) * 1.6f / rr, -use, use), rad = rr + (rnd01(r) - .5f) * (ri > 0 && ri < NR ? 1.6f : .3f), x = rad * u;
            bool gone = rnd01(r) < drop; for (int h = 0; h < nh; h++) { float a = rad - hole[h].rad, b = x - hole[h].x; if (a * a + b * b < hole[h].r * hole[h].r) gone = true; } if (rr < 28) gone = false;   // near the middle there's no room to leave any out
            float env = amp * smooth(rIn, rIn + 16, rad) * (1 - smooth(rOut - 12, rOut, rad));   // level where it starts and where it ends
            RPad q = { rad, u, RING_Y + env * (.7f * sinf(rad * .15f + p1) + .5f * sinf(x * .17f + rad * .07f + p2) + (rnd01(r) - .5f) * .4f), 1.25f + rnd01(r) * rnd01(r) * 1.5f };
            float up = rnd01(r), by = rnd01(r); if (!plain && rr > 28 && up < .13f) q.y += 1.45f + by * .4f;   // a step up
            if (!gone) P.push_back(q);
        }
    }
    for (int h = 0; h < nh && h < 4; h++) { float use = tmax(0.0f, HALF - 2.5f / hole[h].rad); RPad q = { hole[h].rad, clampf(hole[h].x / hole[h].rad, -use, use), RING_Y + 3.4f + rnd01(r) * 3, 1.4f + rnd01(r) * .6f }; P.push_back(q); }   // alone in the middle of a hole, and too high
    RPad goal = { 0, 0, RING_Y + .3f, 5.0f }; P.push_back(goal);
    int n = (int)P.size(), S = n - 1; if (n > RING_MAX + 1 || S < 24) return false;
    std::vector<u8> H(n * n, 0); for (int a = 0; a < S; a++) for (int b = 0; b < n; b++) if (a != b) { float d = len(ringFlat(P[a]) - ringFlat(P[b])); if (d < 26) H[a * n + b] = (u8)ringHop(P[a], P[b], d); }
    auto reach = [&](int skip, int lvl, std::vector<u8>& seen) { seen.assign(n, 0); int q[RING_MAX + 2], qa = 0, qb = 0; q[qb++] = 0; seen[0] = 1; while (qa < qb) { int a = q[qa++]; for (int b = 0; b < n; b++) if (!seen[b] && b != skip && H[a * n + b] && H[a * n + b] <= lvl) { seen[b] = 1; q[qb++] = b; } } };
    std::vector<u8> s1, s2, s3; reach(-1, 1, s1); if (!s1[S]) { ringWhy[0]++; return false; }   // there has to be a way through at a walk
    if (att == 1499) return true;
    for (int v = 1; v < S; v++) if (s1[v] && P[v].rad > 26) { reach(v, 1, s3); if (!s3[S]) { ringWhy[1]++; return false; } }   // and no single pad everything hangs on: at least two ways, out where there's room for them
    reach(-1, 2, s2); int hard = 0, never = 0; for (int v = 1; v < S; v++) { hard += s2[v] && !s1[v]; never += !s2[v]; }
    if (!plain && hard < 2) ringWhy[2]++; if (!plain && never < 2) ringWhy[3]++;
    return plain || (hard >= 2 && never >= 2);
}
void ringGenerate(u32 seed) {
    World& w = world; mapId = MAP_FROST; w.seed = seed; w.map = MAP_FROST; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    for (int i = 0; i < HN * HN; i++) w.h[i] = -300;
    ringR0 = T(T_G_RADIUS); std::vector<RPad> P; int att = 0;
    for (; att < 1500; att++) { u32 r = (seed ^ ((u32)att * 747796405u)) * 2654435761u + 977u; if (!r) r = 1; rnd32(r); if (ringBuild(r, att, P)) break; }
    ringTry = att; rpad = P; int n = (int)rpad.size(); ringS = n - 1; rhop.assign(n * n, 0); rlink.clear(); int hops[3] = { 0, 0, 0 };
    for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (a != b) { float d = len(ringFlat(rpad[a]) - ringFlat(rpad[b])); if (a < ringS && d < 26) { rhop[a * n + b] = (u8)ringHop(rpad[a], rpad[b], d); hops[rhop[a * n + b]]++; }
        if (a < b && d - rpad[a].r - rpad[b].r < 5.2f && fabsf(rpad[a].y - rpad[b].y) < 2.2f) rlink.push_back(std::make_pair((short)a, (short)b)); }
    ringLow = 1e9f; ringY0.clear(); for (int k = 0; k < RING_SL; k++) for (int j = 0; j < ringS; j++) { Island q = { ringAt(rpad[j], k), rpad[j].r, .45f, 0 }; w.isl.push_back(q); ringY0.push_back(q.pos.y); ringLow = tmin(ringLow, q.pos.y); }
    Island g = { V(RING_C, rpad[ringS].y, RING_C), rpad[ringS].r, .6f, 0 }; w.isl.push_back(g); ringY0.push_back(g.pos.y); ringFell.assign(w.isl.size(), 0);
    memset(ringNext, -1, sizeof ringNext); memset(ringFail, 0, sizeof ringFail); ringWinT = 0; for (int i = 0; i < MAXP; i++) pl[i].b.mode = 0;
    LOG("bullseye: %d pads a slice (try %d), %d easy hops, %d hard, %d lines | turned down: no way %d, one way %d, no hard ones %d, none out of reach %d", ringS, att, hops[1], hops[2], (int)rlink.size(), ringWhy[0], ringWhy[1], ringWhy[2], ringWhy[3]);
}

// ---- the rules
int ringWinner() const {   // whoever is standing on the middle
    if (ringS <= 0 || (int)rpad.size() <= ringS) return -1; const RPad& g = rpad[ringS];
    for (int i = 0; i < MAXP; i++) { const Player& p = pl[i]; if (!p.used || !p.alive) continue; float dx = p.pos.x - RING_C, dz = p.pos.z - RING_C; if (dx * dx + dz * dz < (g.r - .15f) * (g.r - .15f) && fabsf(p.pos.y - g.y) < .3f) return i; }
    return -1;
}
float ringGone(int isl) const {   // sudden death: seconds since this pad's turn came. Under 0: it's sound. Up to 1.2: it's shaking. After that it's falling
    float s = suddenT() - 2; if (mode != MODE_RING || s <= 0 || isl < 0 || isl >= RING_SL * ringS || isl >= (int)world.isl.size()) return -1;
    float dx = world.isl[isl].pos.x - RING_C, dz = world.isl[isl].pos.z - RING_C; return s - (ringR0 + 4 - sqrtf(dx * dx + dz * dz)) / tmax(.1f, T(T_G_FALL));
}
void ringDrop(int i) {   // fell off: back to your start pad, or, once the ring is coming apart, gone
    Player& p = pl[i]; if (!p.alive || p.pos.y > ringLow - 16) return;
    if (sudden()) { if (rstate == RS_PLAY) hurtMine(i, 1000, C_FALL); else { p.pos.y = ringLow - 16; p.vel = V(0, 0, 0); } return; }
    ringFalls++; if (ringFail[i] < 200) ringFail[i]++; p.b.mode = 0; vec3 s = ringSpawn(i); p.pos = s; p.vel = V(0, 0, 0); p.yaw = yawOf(V(RING_C - s.x, 0, RING_C - s.z)); p.pitch = 0; p.grounded = true; p.airF = p.fallV = p.landF = 0; p.b.fromIsl = -1; p.b.strafe = 0;
    if (i == me) { ringWarped = true; if (au) au->ui(S_SPAWN, .5f, 1.25f); } else sound(S_SPAWN, s, .5f, 20, 1.25f);
    for (int k = 0; k < 16; k++) { Part q = {}; float a = k * PI / 8; q.p = s + V(cosf(a) * .4f, .1f, sinf(a) * .4f); q.v = V(cosf(a) * 1.5f, rnd(.5f, 2.5f), sinf(a) * 1.5f); q.life = rnd(.4f, .8f); q.size = .05f; q.grav = 0; q.col = V(.3f, 1.4f, .5f); q.add = 1; q.a = 1; q.heat = .6f; parts.push_back(q); }
}
void ringStep(float dt) {
    int n = RING_SL * ringS; if ((int)world.isl.size() <= n || (int)ringY0.size() <= n || (int)ringFell.size() <= n) return; (void)dt;
    int under = pl[me].alive && pl[me].grounded ? world.islandUnder(pl[me].pos + V(0, .3f, 0)) : -1;
    for (int i = 0; i < n; i++) { float w = ringGone(i), t = w - 1.2f; world.isl[i].pos.y = ringY0[i] - (t > 0 ? tmin(5 * t * t, 500.0f) : 0.0f);
        if (w > 0 && i == under && rstate == RS_PLAY) shake = tmax(shake, t > 0 ? .7f : .35f);
        if (t > 0 && !ringFell[i]) { ringFell[i] = 1; if (t < 1 && len(delta(world.isl[i].pos, eye(pl[me]))) < 70) sound(S_THUD, world.isl[i].pos, .9f, 30, .55f); } else if (t <= 0) ringFell[i] = 0; }
    if ((rstate == RS_RESULT || rstate == RS_MATCHEND) && roundWinner >= 0 && roundWinner < MAXP && ringWinT <= 0) { ringWinT = 1; confetti(pl[roundWinner].pos + V(0, 1.6f, 0), 140); sound(S_POP, pl[roundWinner].pos, 1.0f, 40, 1.4f); if (au) au->ui(S_CHING, .35f, 1.2f); }
}

// ---- people
void ringLocal(int i, Cmd c, float dt) {
    c.hook = c.reel = c.reload = c.ski = c.fire = c.scope = c.gren = false; c.weapon = W_RIFLE; c.stance = tmin(c.stance, 1);
    move(i, c, dt); pl[i].scoped = pl[i].aiming = false; ringDrop(i);
}
void ringPlan(int i) {   // bots: the way in from every pad, worked back from the middle. Each has its own idea of how long a hop is, so they don't all take one route
    int n = (int)rpad.size(), S = ringS; if (n < 2 || n > RING_MAX + 1) return; float cost[RING_MAX + 1]; bool done[RING_MAX + 1]; for (int j = 0; j < n; j++) { cost[j] = 1e9f; done[j] = false; ringNext[i][j] = -1; } cost[S] = 0;
    for (;;) { int u = -1; for (int j = 0; j < n; j++) if (!done[j] && cost[j] < 1e8f && (u < 0 || cost[j] < cost[u])) u = j; if (u < 0) break; done[u] = true;
        for (int v = 0; v < S; v++) { int h = rhop[v * n + u]; if (!h || done[v]) continue; float d = len(ringFlat(rpad[v]) - ringFlat(rpad[u]));
            if (h == 2) { float ta = ringAir(rpad[u].y - rpad[v].y, T(T_M_JUMP), T(T_M_GRAV)); if (skill == 0 || ringFail[i] >= 2 || ta < 0 || d - rpad[v].r - rpad[u].r + .2f > T(T_M_WALK) * 1.535f * ta * .7f) continue; }   // the dull ones never sprint a gap, none of them trusts its fingertips, and two falls cure anyone
            float c = cost[u] + (d + 3) * (1 + .7f * (hash2(i * 131 + v, u, (int)(roundSeed & 0xffff)) & 255) / 255.0f) * (h == 2 ? (skill == 2 ? 1.1f : 1.8f) : 1.0f);
            if (c < cost[v]) { cost[v] = c; ringNext[i][v] = (short)u; } } }
}
void ringBot(int i, float dt) {   // stands a moment on each pad, runs at the next one at the speed the jump needs, and steers for its middle in the air
    static const float PAUSE[3] = { .42f, .24f, .10f }, ERR[3] = { .09f, .05f, .025f };
    Player& p = pl[i]; Brain& b = p.b; Cmd c; memset(&c, 0, sizeof c); c.weapon = W_RIFLE; const int S = ringS, goalI = RING_SL * S; if (S <= 0 || (int)world.isl.size() <= goalI) return;
    if (b.mode != 7) { b.mode = 7; ringPlan(i); b.fromIsl = -1; b.react = 1; b.strafe = 0; }
    int on = p.grounded ? world.islandUnder(p.pos + V(0, .3f, 0)) : -1;
    if (on >= 0 && on != b.fromIsl) { b.fromIsl = on; b.cool = PAUSE[skill] * rnd(.5f, 1.5f) * T(T_BOTREACT) / 2.5f; b.react = 1 + rnd(-1, 1) * ERR[skill]; b.strafe = 0; b.strafeT = 0; }
    b.cool -= dt; vec3 want = V(0, 0, 0); float wy = p.yaw; bool jump = false, sprint = false; int cur = b.fromIsl;
    if (cur >= 0 && cur < goalI) {
        int k = cur / S, j = cur % S, nx = ringNext[i][j], t = nx < 0 ? -1 : ringIsl(k, nx);
        vec3 tc = t >= 0 ? world.isl[t].pos : V(RING_C, p.pos.y, RING_C); float tr = t >= 0 ? world.isl[t].r : 1;   // nowhere to go from here: off the edge, and start again
        vec3 to = V(tc.x - p.pos.x, 0, tc.z - p.pos.z); float D = len(to); vec3 dir = D > .01f ? to * (1 / D) : dirFrom(p.yaw, 0); wy = yawOf(dir);
        const float jv = T(T_M_JUMP), g = T(T_M_GRAV), vmax = T(T_M_WALK) * 1.535f;
        if (p.grounded) {
            if (b.cool <= 0 && on >= 0) {
                const Island& at = world.isl[cur]; float dh = tc.y - p.pos.y, ta = ringAir(dh, jv, g); if (ta < 0) ta = ringAir(dh - .6f, jv, g); if (ta < 0) ta = jv / g;
                float v = clampf(tmax(.5f, D - tmin(tr * .35f, .6f)) / ta * b.react, 2.5f, vmax), along = (p.pos.x - at.pos.x) * dir.x + (p.pos.z - at.pos.z) * dir.z, have = p.vel.x * dir.x + p.vel.z * dir.z;
                bool facing = fabsf(wrapAngle(wy - p.yaw)) < .35f, edge = along > at.r - .5f;
                if (b.strafe > 0) { want = dir * -.6f; if (along < -at.r * .45f) b.strafe = 0; }   // backing up for a run at it
                else if (facing) { want = dir * (v / vmax); sprint = true; if (edge) { if (have > v * .85f || b.strafeT >= 2) jump = true; else { b.strafe = 1; b.strafeT += 1; want = V(0, 0, 0); } } }   // two tries at a run-up, then it goes anyway
            }
        } else {
            float y0 = p.pos.y - tc.y, q = p.vel.y * p.vel.y + 2 * g * y0, tl = tmax(q > 0 ? (p.vel.y + sqrtf(q)) / g : .15f, .12f);
            vec3 wv = to * (1 / tl) - V(p.vel.x, 0, p.vel.z); float wl = len(wv); if (wl > .4f) want = wv * (1 / wl);
        }
    }
    float mt = 7 * dt; c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw));
    c.fwd = dot(want, f); c.side = dot(want, r); c.sprint = sprint; c.jump = jump; move(i, c, dt); p.scoped = p.aiming = false; ringDrop(i);
}
