// sudden.inl - included inside struct Game (game.h): SUDDEN DEATH. Half a minute into a round every game turns nasty.
// The trigger is just the round's clock, which the host already sends to everyone, so all machines switch together with no extra message.
//   murk: a thunderstorm and a swarm of drones     potark: the rail gun reloads 4x faster    skiibal: giant snowballs
//   spires: the ground shakes, the spires sink     freight: crosswinds, bats hit twice as hard
//   poplot: double points, the balloons get away   moons: the moons shrink, throws are twice as fast
//   punchbowl: the gloves glow, knockback x3       panoptik: the shots jump up a level and then climb three times as fast (cageHeat)
//   blackout: red emergency strobes, one lamp at a time, faster and faster (darkPulse)
bool suddenOn = false; float rumbleT = 0;
float suddenT() const { return !ctf && active && (rstate == RS_PLAY || rstate == RS_RESULT || rstate == RS_MATCHEND) ? tmax(0.0f, playT - T(T_SUDDEN)) : 0.0f; }   // seconds since it began, 0 before
bool sudden() const { return suddenT() > 0; }
float speedCap(const Player& p) const {   // the fastest a body may fly
    if (ctf) return p.catapult ? 34.0f : p.chargeT > 0 ? 30.0f : T(T_M_SPEED);
    if (sudden() && mode == MODE_FIST) return tmax(T(T_M_SPEED), 60.0f);   /* or the tripled knockback would be clipped straight back off */
    if (sudden() && mode == MODE_TRAIN) return tmax(T(T_M_SPEED), 36.0f);
    return T(T_M_SPEED);
}
float railReload() const { return T(T_P_RELOAD) / (sudden() ? tmax(1.0f, T(T_P_SUDDEN)) : 1.0f); }
float moonRate() const { return T(T_O_RATE) * (sudden() ? .5f : 1.0f); }
float batPower() const { return sudden() ? 2.0f : 1.0f; }
float punchPower() const { return sudden() ? T(T_B_SUDDEN) : 1.0f; }
float gustX() const { float s = suddenT(); return s > 0 ? T(T_R_GUST) * smooth(0, 3, s) * sinf(s * .9f) : 0.0f; }   // freight: the crosswind, swinging from one side to the other
float balloonRise() const { return .9f * suddenT(); }

void suddenStep(float dt) {
    if (mode == MODE_SKI) stepBalls(dt);
    if (mode == MODE_TOWER) { towerSink(dt); jetFx(dt); }
    if (!sudden()) { suddenOn = false; return; }
    if (!suddenOn) {   // it starts: a low horn, a thunderclap and a jolt
        suddenOn = true; rumbleT = 0; boltNext = tmin(boltNext, .3f); droneNext = tmin(droneNext, .5f); skyNext = tmin(skyNext, .2f);
        if (rstate == RS_PLAY) { shake = tmax(shake, 1.4f); if (au) { au->ui(S_TONE, .30f, .42f); au->ui(S_TONE, .22f, .63f); au->ui(S_THUNDER, .7f, .7f); } }
    }
    if (mode == MODE_MOON) moonShrink();
    if (mode == MODE_TRAIN && rstate == RS_PLAY) {   // sand whipping across the cars, so you can see which way the wind is shoving
        float g = gustX(), a = tmin(1.0f, fabsf(g) / tmax(.1f, T(T_R_GUST))), s = g < 0 ? -1.0f : 1.0f; vec3 e = eye(pl[me]);
        for (int k = 0; k < 3; k++) if (rnd() < dt * 60 * a) { Part q = {}; q.p = e + V(rnd(-14, 14) - s * 6, rnd(-2.5f, 3), rnd(-16, 16)); q.v = V(s * rnd(16, 26), rnd(-1, 1), rnd(4, 9)); q.life = rnd(.35f, .7f); q.size = .02f; q.grav = 0; q.col = V(.75f, .55f, .36f); q.a = .55f; q.add = 1; q.heat = .2f; q.kind = 3; parts.push_back(q); }
        if ((rumbleT -= dt) <= 0) { rumbleT = .5f; if (au) au->ui(S_DASH, .22f * a, .35f); }
    }
}

// ---------------------------------------------------------------- skiibal: giant snowballs, rolling and hopping down the run faster than anyone can ski
// Where a ball is depends only on the seed, its number and how long it's been going, so every machine rolls the same ones.
// Each machine flattens only its own people. Trees and rocks in the way get smashed at the same fixed ticks on all of them.
struct Ball { float age, z0, lane, r, sp, hopT, ph, roll, sndT; int tick, hop; vec3 p; };
std::vector<Ball> balls; int ballN = 0;
static constexpr float BALL_LIFE = 20;
static float ballR(const Ball& b, float age) { return b.r * (.12f + .88f * smooth(0, 1.8f, age)); }   // it gathers snow as it gets going
vec3 ballPos(const Ball& b, float age) const {
    float z = b.z0 + b.sp * age, x = runX(z) + b.lane + sinf(age * .7f + b.ph) * 5, R = ballR(b, age), w = R * .7f;
    float g = (world.height(x, z) * 2 + world.height(x - w, z) + world.height(x + w, z) + world.height(x, z - w) + world.height(x, z + w)) / 6;
    float u = fmodf(age / b.hopT, 1.0f), hop = 4 * u * (1 - u) * 1.35f * b.hopT * b.hopT;   // a real bounce: the longer it's up, the higher it goes
    return canon(V(x, g + R * .93f + hop, z));
}
void ballPowder(vec3 at, float R, int n, float up) {
    for (int k = 0; k < n; k++) { Part q = {}; float a = rnd(0, 2 * PI), s = rnd(2, 8); q.p = at + V(cosf(a) * R * .6f, rnd(0, .5f), sinf(a) * R * .6f); q.v = untilt(V(cosf(a) * s, rnd(1, up), sinf(a) * s + rnd(4, 14))); q.life = rnd(.8f, 1.8f); q.size = rnd(.4f, .8f); q.grow = rnd(1.5f, 3.5f); q.grav = -.05f; q.col = V(.88f, .91f, .96f); q.a = .45f; q.heat = .05f; parts.push_back(q); }
}
void ballSmash(vec3 at, float R) {
    int ids[32], n = 0; world.nearby(at, R + 2, [&](const Prop& q) { if (n >= 32 || !smashable(q.mesh)) return; vec3 d = delta(q.pos, at); float r = R * .85f + tmin(q.r, 1.5f); if (d.x * d.x + d.z * d.z < r * r) ids[n++] = (int)(&q - &world.props[0]); });
    for (int k = 0; k < n; k++) smashProp(ids[k], len(delta(world.props[ids[k]].pos, eye(pl[me]))) > 80);
}
void stepBalls(float dt) {
    float st = suddenT(), gap = tmax(.3f, T(T_S_BALLS));
    if (rstate == RS_PLAY && st > 0) while (ballN * gap < st) {
        u32 r = (roundSeed ^ ((u32)ballN * 747796405u)) * 2654435761u + 977u; if (!r) r = 1; rnd32(r); float half = T(T_S_RUNW) * .5f * WORLD / 512;
        Ball b = {}; b.z0 = rnd01(r) * WORLD; b.lane = (rnd01(r) * 2 - 1) * half * .75f; b.r = 2.6f + rnd01(r) * 2.4f; b.sp = T(T_S_MAX) * 1.15f + rnd01(r) * 12; b.hopT = .9f + rnd01(r) * 1.0f; b.ph = rnd01(r) * 6.28f;
        b.age = st - ballN * gap; b.hop = (int)(b.age / b.hopT); ballN++; if (b.age < BALL_LIFE) { b.p = ballPos(b, b.age); balls.push_back(b); } }
    vec3 e = eye(pl[me]);
    for (size_t k = 0; k < balls.size();) {
        Ball& b = balls[k]; b.age += dt; float R = ballR(b, b.age); b.p = ballPos(b, b.age); b.roll = fmodf(b.roll + b.sp * dt / R, 2 * PI); vec3 rel = delta(b.p, e); rel.y -= slope * rel.z; float de = len(rel);
        if (b.age > BALL_LIFE) { if (de < 110) { ballPowder(b.p, R, 40, 9); sound(S_BOOM, b.p, 1.0f, 30, .6f); } balls[k] = balls.back(); balls.pop_back(); continue; }   // it comes apart in a cloud of powder
        for (int want = (int)(b.age * 60); b.tick < want;) { b.tick++; float a = b.tick / 60.0f; if (a > .8f) ballSmash(ballPos(b, a), ballR(b, a)); }
        int hop = (int)(b.age / b.hopT); if (hop != b.hop) { b.hop = hop; sound(S_THUD, b.p, 1.9f, 34, .42f); sound(S_BOOM, b.p, .45f, 24, .5f); if (de < 110) ballPowder(b.p - V(0, R * .8f, 0), R, 12, 6); if (de < 40) shake = tmax(shake, (1 - de / 40) * 1.2f); }
        if ((b.sndT -= dt) <= 0) { b.sndT = .3f; if (de < 90) sound(S_DASH, b.p, 1.0f, 16, .4f); }
        if (de < 110 && rnd() < dt * 28) ballPowder(b.p - V(0, R * .8f, 0), R, 1, 4);
        if (rstate == RS_PLAY && b.age > .9f) for (int i = 0; i < MAXP; i++) { const Player& p = pl[i]; if (!p.used || !p.alive || !mine(i)) continue; vec3 d = delta(p.pos + V(0, .9f, 0), b.p); d.y -= slope * d.z; if (len(d) < R + .3f) hurtMine(i, 1000, C_SNOWBALL); }
        k++;
    }
}
float ballDodge(int i) const {   // bots: which way to lean to get out from in front of one, -1..1 (0: nothing coming)
    static const float SEE[3] = { 22, 36, 52 }; const Player& p = pl[i]; float best = SEE[skill], dir = 0;
    for (size_t k = 0; k < balls.size(); k++) { const Ball& b = balls[k]; vec3 d = delta(p.pos, b.p); float R = ballR(b, b.age) + 2; if (d.z < -R || d.z > best || fabsf(d.x) > R + 2.5f) continue; best = tmax(0.0f, d.z); dir = d.x >= 0 ? 1.0f : -1.0f; }
    return dir;
}

// ---------------------------------------------------------------- spires: jetpacks, and the spires going down
float towerBase[MAXP] = { 0 }, towerLava[MAXP] = { 0 };   // where each spire's foot stands before it sinks, and the lava's height round it
float towerNow(int k) const { return k >= 0 && k < (int)world.props.size() ? world.props[k].pos.y + world.props[k].half.y * 2 : towerTop; }   // the height of its top right now
vec3 towerMid(int k) const { float a = 2 * PI * k / tmax(1, towerN); vec3 p = canon(towerC + V(cosf(a), 0, sinf(a)) * towerR); p.y = towerNow(k); return p; }
void towerSink(float dt) {
    float s = suddenT() - 1.2f; bool going = s > 0 && rstate == RS_PLAY;   // a second of shaking first, so you know it's coming
    for (int k = 0; k < towerN && k < (int)world.props.size(); k++) {
        float rate = T(T_T_SINK) * (.85f + .3f * (hash2(k, (int)(roundSeed & 0xffff), 5) & 255) / 255.0f), sink = s <= 0 ? 0 : s < 1 ? rate * .5f * s * s : rate * (s - .5f);   // not all quite as fast: there's always a tallest one to fly to
        world.props[k].pos.y = towerBase[k] - tmin(sink, towerTop - towerLava[k] + 2);
        if (going && rnd() < dt * 7) { vec3 c = towerMid(k); if (len(delta(c, eye(pl[me]))) > 90) continue; float hw = T(T_T_SIZE), a = rnd(0, 2 * PI);
            for (int j = 0; j < 5; j++) { Part q = {}; q.p = V(c.x + cosf(a) * hw * 1.4f, towerLava[k] + .3f, c.z + sinf(a) * hw * 1.4f); q.v = V(cosf(a) * rnd(1, 5), rnd(4, 11), sinf(a) * rnd(1, 5)); q.life = rnd(.6f, 1.4f); q.size = .06f; q.grav = 9.81f; q.col = V(1.7f, .7f, .15f); q.add = 1; q.a = 1; q.heat = 1; q.kind = 3; parts.push_back(q); }   // lava thrown up where the stone goes in
            for (int j = 0; j < 3; j++) { Part q = {}; float b = rnd(0, 2 * PI); q.p = c + V(cosf(b) * hw * 1.2f, -rnd(.5f, 4), sinf(b) * hw * 1.2f); q.v = V(cosf(b) * 1.5f, 0, sinf(b) * 1.5f); q.life = rnd(1, 2); q.size = rnd(.08f, .22f); q.grav = 9.81f; q.col = V(.30f, .17f, .15f); q.a = 1; q.heat = .3f; q.chunky = true; parts.push_back(q); } }   // bits of it shaken loose
    }
    if (suddenT() <= 0 || rstate != RS_PLAY) return;
    shake = tmax(shake, 1.5f); if ((rumbleT -= dt) <= 0) { rumbleT = 1.1f; if (au) au->ui(S_THUNDER, .45f, rnd(.38f, .5f)); }
    for (size_t k = 0; k < corpses.size(); k++) corpses[k].rag.still = 0;   // whatever lies on top goes down with it
    for (size_t k = 0; k < gibs.size(); k++) gibs[k].rest = false;
}
void towerJet(int i, const Cmd& c, float dt) {   // after move(): hold space in the air. The tank fills again standing on something
    Player& p = pl[i]; p.jet = c.jumpHeld && !p.grounded && p.alive && p.fuel > 0 && !phase;
    if (!p.jet) { if (p.grounded) p.fuel = tmin(1.0f, p.fuel + dt / T(T_T_REFUEL)); return; }
    p.fuel = tmax(0.0f, p.fuel - dt / T(T_T_FUEL)); if (p.vel.y < 9) p.vel.y = tmin(9.0f, p.vel.y + T(T_T_JET) * (p.vel.y < 0 ? 1.7f : 1.0f) * dt);   // it bites harder against a fall
    vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)), d = f * c.fwd + r * c.side; float l = len(d); if (l < .1f) return; d = d * (1 / l);
    float along = p.vel.x * d.x + p.vel.z * d.z, add = clampf(13 - along, 0, 16 * dt); p.vel.x += d.x * add; p.vel.z += d.z * add;
}
void jetFx(float dt) {   // everyone's jets, yours and theirs
    for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used || !p.alive || !p.jet) continue; vec3 bk = p.pos + V(0, 1.05f, 0) - dirFrom(p.yaw, 0) * .3f;
        for (int k = 0; k < 2; k++) if (rnd() < dt * 40) { Part q = {}; q.p = bk + V(rnd(-.12f, .12f), -.15f, rnd(-.12f, .12f)); q.v = V(p.vel.x * .5f + rnd(-.6f, .6f), p.vel.y * .5f - rnd(4, 8), p.vel.z * .5f + rnd(-.6f, .6f)); q.life = rnd(.15f, .35f); q.size = .08f; q.grav = 0; q.col = V(1.6f, .85f, .3f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
        if (rnd() < dt * 22) { Part q = {}; q.p = bk - V(0, .4f, 0); q.v = V(rnd(-.5f, .5f), -rnd(1, 3), rnd(-.5f, .5f)); q.life = rnd(.6f, 1.2f); q.size = .16f; q.grow = 1.2f; q.grav = -.2f; q.col = V(.30f, .24f, .22f); q.a = .35f; q.heat = .5f; parts.push_back(q); }
        if ((p.wireT -= dt) <= 0) { p.wireT = .13f; if (i == me) { if (au) au->ui(S_DASH, .16f, .75f); } else sound(S_DASH, p.pos, .5f, 16, .75f); } }   // wireT: the barbed wire's sound timer, free here
}
void towerSave(int i, Cmd& c, vec3& want, float dt) {   // bots: get back on top when knocked off, and move to the tallest spire once their own is nearly under
    static const float LAG[3] = { 1.0f, .6f, .3f }; Player& p = pl[i]; Brain& b = p.b; int own = slotOf(i) % towerN, k = own; float lava = world.height(p.pos.x, p.pos.z);
    if (towerNow(own) - lava < 8) for (int j = 0; j < towerN; j++) if (towerNow(j) > towerNow(k) + .5f) k = j;
    vec3 home = towerMid(k), off = delta(home, p.pos); float hd = sqrtf(off.x * off.x + off.z * off.z), ty = tmax(home.y, lava + 5) + 1; bool away = hd > T(T_T_SIZE) + .2f, under = home.y < lava + 1.5f;
    if (away && hd > .01f) want = V(off.x / hd, 0, off.z / hd);
    if (p.grounded) { b.cool = LAG[skill]; if ((away && k != own) || under) { c.jump = true; b.cool = 0; } return; }
    b.cool -= dt; float t = tmax(0.0f, hd - 2) / 10, land = p.pos.y + p.vel.y * t - .5f * T(T_M_GRAV) * t * t;   // coasting from here, would we still come in above the top?
    if (b.cool <= 0 && p.fuel > .02f && (away ? land < ty : under && p.pos.y < ty)) c.jumpHeld = true;
}

// ---------------------------------------------------------------- moons: they shrink under your feet
std::vector<float> moonR0;   // their sizes at the start of the round
void moonShrink() {
    float k = lerpf(1, T(T_O_SHRINK), smooth(0, 22, suddenT())); if (moonR0.size() != orbs.size()) return;
    for (size_t j = 0; j < orbs.size(); j++) orbs[j].r = moonR0[j] * k;
    for (size_t j = 0; j < knives.size(); j++) if (!knives[j].live) { vec3 n; float s; int m = moonNear(knives[j].p, n, s); if (m >= 0) knives[j].p = can(orbs[m].c + n * (orbs[m].r + .02f)); }   // knives stuck in the surface go in with it
    for (size_t j = 0; j < corpses.size(); j++) corpses[j].rag.still = 0;
    for (size_t j = 0; j < gibs.size(); j++) gibs[j].rest = false;
}
