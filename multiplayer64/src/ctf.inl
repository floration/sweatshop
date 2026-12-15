// ctf.inl - included inside struct Game (game.h): CAPTURE THE FLAG on murk's map. Solo against bots, 4 v 4, green (you) against red.
// The map loops, and every copy of it you walk into is a square of a checkerboard. A copy's flag stands in its middle and belongs to
// one team: green where (tile x + tile z) is even, red where it's odd. Step over the edge and you're in a neighbour, which has the
// other team's flag. So you take theirs from the middle of one copy and run it to the middle of a copy that holds yours.
// There are only two flags, though: take red's anywhere and it's gone from every red square until it's captured or goes home.

vec3 ctfHome() const { float c = WORLD * .5f; return V(c, world.height(c, c), c); }
vec3 ctfBase(int team) const { return team == 0 ? V(WORLD * .02f, 0, WORLD * .25f) : V(WORLD * .98f, 0, WORLD * .75f); }   // at the edge where it loops, diagonally apart
static int parOf(int tx, int tz) { return ((tx + tz) % 2 + 2) % 2; }
int ctfPar(const Player& p) const { return parOf(p.tx, p.tz); }
vec3 ctfCentreRel(const Player& p, int parity) const {   // the nearest middle-of-a-copy holding this parity's flag, from p (not wrapped: it may be in the next copy)
    vec3 best = V(0, 0, 0); float bd = 1e18f, c = WORLD * .5f;
    for (int ox = -1; ox <= 1; ox++) for (int oz = -1; oz <= 1; oz++) { if (parOf(p.tx + ox, p.tz + oz) != parity) continue; vec3 r = V(c + ox * WORLD - p.pos.x, 0, c + oz * WORLD - p.pos.z); float L = r.x * r.x + r.z * r.z; if (L < bd) { bd = L; best = r; } }
    return best;
}
void ctfTeams() {
    int taken[CL_COUNT] = { 0, 0, 0, 0 }, mc = ctfCls >= 0 && ctfCls < CL_COUNT ? ctfCls : 0, nr = 0;
    for (int i = 0; i < MAXP; i++) if (pl[i].used) pl[i].team = i < MAXP / 2 ? 0 : 1;
    pl[me].team = 0; pl[me].cls = mc; taken[mc] = 1;
    for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used || i == me) continue;
        if (p.team == 0) { int c = 0; while (c < CL_COUNT - 1 && taken[c]) c++; p.cls = c; taken[c] = 1; }   // your side takes the classes you didn't
        else p.cls = nr++ % CL_COUNT; }   // theirs has one of each
    ctfWant = -1;
}
void ctfSetup() {
    caps[0] = caps[1] = 0; ctfWinner = -1; for (int f = 0; f < 2; f++) { flagSt[f] = 0; flagBy[f] = -1; flagT[f] = 0; }
    world.clearAround(V(WORLD * .5f, 0, WORLD * .5f), 16, 5); for (int t = 0; t < 2; t++) world.clearAround(ctfBase(t), 20, 6);
}
vec3 ctfSpawn(int self) {   // the team together in a line along the edge
    const Player& me_ = pl[self]; int k = 0; for (int j = 0; j < self; j++) if (pl[j].used && pl[j].team == me_.team) k++;
    vec3 base = ctfBase(me_.team) + V(0, 0, (k - 1.5f) * 3.5f);
    for (int n = 0; n < 300; n++) { float a = n * 2.39996f, rr = sqrtf((float)n) * 1.6f; vec3 p = canon(base + V(cosf(a) * rr, 0, sinf(a) * rr)); p.y = world.height(p.x, p.z);
        if (world.normal(p.x, p.z).y < .8f || world.poolAt(p) >= 0) continue; vec3 q = p; world.collide(q, .6f); if (len(delta(q, p)) > .01f) continue; return p; }
    vec3 p = canon(base); p.y = world.height(p.x, p.z); return p;
}
void ctfLoadout(int i) {
    Player& p = pl[i];
    if (i == me && ctfWant >= 0 && ctfWant < CL_COUNT && ctfWant != p.cls) { for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].team == p.team && pl[j].cls == ctfWant) pl[j].cls = p.cls; p.cls = ctfWant; }   // a new class: swap with the bot that had it
    if (i == me) ctfWant = -1; int c = p.cls;
    p.maxHp = p.hp = CL_HP[c]; p.weapon = CL_PRIM[c]; p.grens = c == CL_SCOUT ? 2 : c == CL_SOLDIER ? 3 : 0; p.chargeT = 0; p.fuel = 1; p.groundT = 1; p.jetCd = 0; p.grenCd = 0; p.catapult = false; p.landT = 0;
    p.tx = p.tz = 0; p.prevX = p.pos.x; p.prevZ = p.pos.z; p.railT = 0;
}
// what you should be doing, and where it is from you: 0 take their flag, 1 bring it home, 2 return ours, 3 pick theirs up, 4 stop their carrier, 5 cover our carrier
vec3 ctfObjective(int i, int& kind) const {
    const Player& p = pl[i]; int t = p.team, e = 1 - t;
    if (flagSt[e] == 1 && flagBy[e] == i) { kind = 1; return ctfCentreRel(p, t); }
    if (flagSt[t] == 1 && flagBy[t] >= 0) { kind = 4; return delta(pl[flagBy[t]].pos, p.pos); }
    if (flagSt[t] == 2) { kind = 2; return delta(flagAt[t], p.pos); }
    if (flagSt[e] == 2) { kind = 3; return delta(flagAt[e], p.pos); }
    if (flagSt[e] == 1 && flagBy[e] >= 0) { kind = 5; return delta(pl[flagBy[e]].pos, p.pos); }
    kind = 0; return ctfCentreRel(p, e);
}

// ---------------------------------------------------------------- hurting: hit points instead of one-hit kills
void ctfDamage(int v, int att, float dmg, int cause, vec3 dir) {
    if (v < 0 || v >= MAXP) return; Player& p = pl[v]; if (!p.used || !p.alive || phase || dmg <= 0) return;
    if (att >= 0 && att < MAXP && att != v && pl[att].team == p.team) return;   // no friendly fire
    if (cause == C_LIGHTNING && p.cls == CL_SCOUT) { bool was = p.chargeT > 0; p.chargeT = 10; if (v == me && !was) { say("CHARGED: faster for 10 s, and you glow"); if (au) au->ui(S_ZAP, .5f, 1.4f); } return; }   // the scout drinks lightning
    p.hp -= dmg; p.calmT = 0; if (att >= 0 && att < MAXP && att != v) { p.lastHit = att; p.lastHitT = now; }
    if (v == me) hurt = tmin(1.0f, hurt + dmg / 60); if (att == me && v != me) { hitMark = tmax(hitMark, .7f); if (au) au->ui(S_UI, .25f, 2.4f); }
    if (p.hp > 0) { if (dmg >= 5) { blood(p.pos + V(0, 1.1f, 0), dir * 2, (int)clampf(dmg * .25f, 3, 20), .6f); sound(S_FLESH, p.pos, .5f, 8, 1.3f); } else if (rnd() < dmg * .3f) blood(p.pos + V(0, 1.1f, 0), V(0, 0, 0), 2, .4f); return; }   // acid and wire nibble: a drop now and then, not a spray every frame
    int k = att >= 0 && att < MAXP ? att : (now - p.lastHitT < 6 ? p.lastHit : -1); float dist = k >= 0 && k < MAXP ? len(delta(pl[k].pos, p.pos)) : 0;
    hostKill(v, k, cause, dir, dist);
}
void ctfBlast(vec3 at, int owner, int direct) {   // rockets and grenades: 200 on a direct hit, otherwise 100 falling to 0 at 5 m. Your own blast hurts you half as much, and throws you
    const float SR = 5.0f; int cause = owner >= 0 && owner < MAXP && pl[owner].cls == CL_TANK ? C_ROCKET : C_GREN;
    for (int j = 0; j < MAXP; j++) { Player& p = pl[j]; if (!p.used || !p.alive || !mine(j)) continue; vec3 c = p.pos + V(0, .9f, 0), e = delta(c, at); float d = len(e); vec3 dir = d > 1e-3f ? e * (1 / d) : V(0, 1, 0);
        float dmg = j == direct ? 200.0f : d < SR ? 100 * (1 - d / SR) : 0.0f; if (j == owner && j != direct) dmg *= .5f;
        if (d < SR + 1.5f && (j == owner || owner < 0 || owner >= MAXP || pl[owner].team != p.team)) { float k = 1 - d / (SR + 1.5f); p.vel = p.vel + V(dir.x, 0, dir.z) * (9 * k) + V(0, 3.5f * k + .5f, 0); p.grounded = false; if (j == me) shake = tmax(shake, .7f); }
        if (dmg > 0) ctfDamage(j, owner, dmg, cause, dir); }
}
void ctfZapAt(vec3 at, int owner) {   // the scout's grenade: lightning lands where it hit, a second later
    vec3 g = at; float gy = world.below(at + V(0, .5f, 0)); if (at.y - gy < 4) g.y = gy; addBolt(g, 1.0f, rnd32(g_rng), owner); sound(S_CRACKLE, g, 1.2f, 20, 1.2f);
    for (int k = 0; k < 24; k++) { Part q = {}; q.p = g + V(rnd(-.3f, .3f), .1f, rnd(-.3f, .3f)); q.v = V(rnd(-4, 4), rnd(1, 6), rnd(-4, 4)); q.life = rnd(.2f, .6f); q.size = .025f; q.grav = 6; q.col = V(.6f, .75f, 1.6f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
}

// ---------------------------------------------------------------- the weapons that aren't bullets
void ctfRail(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || p.railT > 0 || p.switchT > 0) return; p.railT = WPN[W_RAIL].interval;
    vec3 e = eye(p), d = dirFrom(p.yaw, p.pitch); const float RANGE = 260; float t = world.trace(e, d * RANGE, false, 0), L = t <= 1 ? t * RANGE : RANGE; int who = -1;
    for (float s = 0; s < L && who < 0; s += 15) { float seg = tmin(15.0f, L - s), bt = 1; int w = hitPlayer(canon(e + d * s), d * seg, i, bt); if (w >= 0) { who = w; L = s + seg * bt; } }
    addRail(i, e + d * .8f, d, tmax(0.0f, L - .8f)); p.kickAnim = 1; if (i == me) { recoil += .08f; shake = tmax(shake, .5f); statShots++; }
    if (who >= 0) ctfDamage(who, i, 150, C_RAIL, d);
}
void ctfKnife(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || now < p.nextFire || p.switchT > 0) return; p.nextFire = now + WPN[W_KNIFE].interval; p.kickAnim = 1;
    vec3 d = dirFrom(p.yaw, p.pitch), e = eye(p), a = e + d * .45f + V(cosf(p.yaw), 0, sinf(p.yaw)) * .14f - V(0, .06f, 0), v = d * WPN[W_KNIFE].v0 + V(p.vel.x, 0, p.vel.z) * .4f;
    addKnife(i, a, v); if (i == me) statShots++;
}
void ctfThrow(int i) {   // a grenade, lobbed: the scout's call down lightning, the soldier's go off on whatever they touch
    Player& p = pl[i]; if (!p.alive || phase || p.grens <= 0 || now < p.grenCd || (p.cls != CL_SCOUT && p.cls != CL_SOLDIER)) return; p.grens--; p.grenCd = now + .8f; p.kickAnim = 1;
    vec3 d = dirFrom(p.yaw, p.pitch + .12f), e = eye(p), a = e + d * .6f, v = d * 24 + p.vel * .5f; addGren(i, a, v, p.cls == CL_SCOUT ? 2 : 0);
    if (i == me && au) au->ui(S_THROW, .5f, .8f); else sound(S_THROW, p.pos, .6f, 14, .8f);
}
void ctfCatapult(int i, float yaw) {   // the tank's jump: flung high and far
    Player& p = pl[i]; if (!p.grounded || p.jetCd > 0 || !p.alive || phase) return; vec3 f = dirFrom(yaw, 0);
    p.vel = V(f.x * 18, 16, f.z * 18); p.grounded = false; p.catapult = true; p.jetCd = 4; p.landT = now;
    if (i == me) { if (au) au->ui(S_DASH, .7f, .45f); shake = tmax(shake, .5f); } else sound(S_DASH, p.pos, 1.0f, 25, .45f);
    for (int k = 0; k < 20; k++) { Part q = {}; float a = k * PI / 10; q.p = p.pos + V(cosf(a) * .4f, .1f, sinf(a) * .4f); q.v = V(cosf(a) * 4, rnd(.2f, 1.5f), sinf(a) * 4); q.life = rnd(.6f, 1.2f); q.size = .25f; q.grow = 1.5f; q.grav = 0; q.col = V(.27f, .23f, .19f); q.a = .5f; q.heat = .2f; parts.push_back(q); }
}
void ctfLand(int i) {   // the tank comes down: the ground shakes, and whoever it lands on is gone
    Player& p = pl[i]; p.catapult = false; sound(S_BOOM, p.pos, 1.4f, 40, .6f); noteBlast(p.pos);
    float de = len(delta(p.pos, eye(pl[me]))); if (i == me) shake = tmax(shake, 1.3f); else if (de < 35) shake = tmax(shake, (1 - de / 35) * .9f);
    for (int k = 0; k < 36; k++) { Part q = {}; float a = k * PI / 18; q.p = p.pos + V(cosf(a) * .6f, .1f, sinf(a) * .6f); q.v = V(cosf(a) * rnd(5, 9), rnd(.5f, 3), sinf(a) * rnd(5, 9)); q.life = rnd(.8f, 1.6f); q.size = .35f; q.grow = 2; q.grav = 0; q.col = V(.27f, .23f, .19f); q.a = .55f; q.heat = .2f; parts.push_back(q); }
    for (int j = 0; j < MAXP; j++) { Player& q = pl[j]; if (j == i || !q.used || !q.alive || !mine(j) || q.team == p.team) continue; vec3 r = delta(q.pos, p.pos); if (r.x * r.x + r.z * r.z < 2.6f * 2.6f && fabsf(r.y) < 2.4f) ctfDamage(j, i, 1000, C_STOMP, norm(V(r.x, .2f, r.z))); }
}
bool ctfShoot(int i) {
    Player& p = pl[i]; vec3 sw = V(0, 0, 0); if (p.scoped && i == me && !autoplay) sw = swayOf(p); float y = p.yaw, pt = p.pitch; p.yaw += sw.x; p.pitch += sw.y; bool f = tryFire(i, 0); p.yaw = y; p.pitch = pt;
    if (f && i == me) { recoil += WPN[p.weapon].kick * (p.stanceF > 1.5f ? .55f : p.stanceF > .5f ? .8f : 1.0f); recoilYaw += WPN[p.weapon].kick * rnd(-.35f, .35f); shake = tmax(shake, p.weapon == W_RIFLE ? .7f : p.weapon == W_MP5 ? .25f : .6f); }
    return f;
}
// one step of a ctf soldier, yours or a bot's: c.weapon is the real weapon; held = trigger down, edge = just pulled
void ctfAct(int i, Cmd c, bool held, bool edge, float dt) {
    Player& p = pl[i]; int cl = p.cls;
    if (cl != CL_SCOUT) { c.ski = c.hook = c.reel = false; }   // only the scout skis and swings
    if (cl == CL_TANK) { if (c.jump && p.grounded) ctfCatapult(i, c.yaw); c.jump = false; c.stance = 0; c.scope = false; }
    if (i == me) { bool hold = p.scoped && c.sprint; p.holding = hold && p.breath > 0; p.breath = clampf(p.breath + (p.holding ? -dt / 4.5f : dt / 5), 0, 1); }
    move(i, c, dt); if (!p.alive) return;
    if (cl == CL_SOLDIER && c.jumpHeld && !p.grounded && !p.hooked && p.fuel > 0) {   // the jetpack: it only fills up again once you're back on the ground
        if (p.vel.y < 9) p.vel.y = tmin(9.0f, p.vel.y + 26 * dt); p.fuel = tmax(0.0f, p.fuel - dt / 1.7f); p.groundT = 0;
        if (rnd() < dt * 50) { Part q = {}; q.p = p.pos + V(rnd(-.15f, .15f), .7f, rnd(-.15f, .15f)) - dirFrom(p.yaw, 0) * .25f; q.v = V(rnd(-.5f, .5f), -rnd(4, 7), rnd(-.5f, .5f)); q.life = rnd(.15f, .3f); q.size = .07f; q.grav = 0; q.col = V(1.5f, .8f, .3f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }
        if (rnd() < dt * 20) { Part q = {}; q.p = p.pos + V(0, .5f, 0); q.v = V(rnd(-.4f, .4f), -rnd(1, 2), rnd(-.4f, .4f)); q.life = rnd(.6f, 1.2f); q.size = .15f; q.grow = 1; q.grav = -.2f; q.col = V(.45f, .45f, .44f); q.a = .3f; q.heat = .4f; parts.push_back(q); } }
    if (cl == CL_TANK && p.catapult && p.grounded && now - p.landT > .15f) ctfLand(i);
    if (c.gren) ctfThrow(i);
    int w = p.weapon;
    if (w == W_RIFLE || w == W_REVOLVER) { if (edge) ctfShoot(i); }
    else if (w == W_MP5) { if (held) ctfShoot(i); }
    else if (w == W_KNIFE) { if (held) ctfKnife(i); }
    else if (w == W_ROCKET) { if (held && p.switchT <= 0) fireRocket(i); }
    else if (w == W_RAIL) { if (edge) ctfRail(i); }
}
void ctfLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; Cmd cc = c; cc.weapon = c.weapon ? CL_SEC[p.cls] : CL_PRIM[p.cls];   // 1 / 2: the class's two weapons
    bool trig = c.fire && !p.fireLatch; if (!c.fire) p.fireLatch = false; if (trig) p.fireLatch = true;
    ctfAct(i, cc, c.fire, trig, dt);
}

// ---------------------------------------------------------------- bots: go for the flag, shoot what's in the way
void ctfBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt; int cl = p.cls; vec3 e = eye(p);
    static const float E0[3] = { .07f, .045f, .028f }, REACT[3] = { 1.0f, .6f, .35f };
    if (b.senseT <= 0) { b.senseT = .25f + .01f * i; int best = -1; float bd = 1e9f; vec3 look = dirFrom(p.yaw, p.pitch);
        for (int j = 0; j < MAXP; j++) { const Player& q = pl[j]; if (!q.used || !q.alive || q.team == p.team) continue; vec3 d = delta(eye(q) - V(0, .25f, 0), e); float L = len(d);
            bool carrier = flagBy[p.team] == j && flagSt[p.team] == 1, angry = p.lastHit == j && now - p.lastHitT < 3;
            float range = (cl == CL_SNIPER ? 190.0f : 75.0f) * (q.cls == CL_SNIPER ? .6f : 1.0f) * (q.chargeT > 0 ? 1.5f : 1.0f) * (carrier ? 1.4f : 1.0f);
            if (L > range) continue; if (!angry && L > 10 && dot(d, look) < -.2f * L) continue; if (!world.sees(e, e + d)) continue;
            float sc = L * (j == b.target ? .75f : 1.0f) * (carrier ? .5f : 1.0f); if (sc < bd) { bd = sc; best = j; } }
        if (best != b.target) { b.target = best; b.onT = 0; float a = rnd(0, 2 * PI), m = E0[skill] * T(T_BOTAIM) * rnd(.6f, 1.3f); b.offY = cosf(a) * m; b.offP = sinf(a) * m * .6f; b.react = REACT[skill] * T(T_BOTREACT) * rnd(.7f, 1.3f); } }
    int kind; vec3 g = ctfObjective(i, kind);
    if (kind == 5) { const Player& cr = pl[flagBy[1 - p.team]]; g = g + ctfCentreRel(cr, p.team) * .35f; }   // run ahead of our carrier, toward where they're taking it
    float gl = sqrtf(g.x * g.x + g.z * g.z);
    if (cl == CL_SNIPER && kind == 0 && gl < 60) g = V(0, 0, 0);   // the sniper hangs back and covers the flag
    else if (gl > 30 && kind != 1) { float s = (i % 4 - 1.5f) * 6; vec3 sd = V(-g.z / gl, 0, g.x / gl); g = g + sd * s; }   // fan out a little on the way
    gl = sqrtf(g.x * g.x + g.z * g.z);
    float moveYaw = gl > .5f ? yawOf(V(g.x, 0, g.z)) : p.yaw, mv = gl > 1.2f ? 1.0f : 0.0f;
    Cmd c; memset(&c, 0, sizeof c); c.sprint = true; c.stance = 0; float wy = moveYaw + sinf(now * .5f + i) * .2f, wp = -.04f, turn = 5; bool fire = false, held = false; int want = CL_PRIM[cl];
    if (b.target >= 0 && (!pl[b.target].alive || !pl[b.target].used)) b.target = -1;
    if (b.target >= 0) {
        Player& q = pl[b.target]; vec3 aim = q.pos + V(0, eyeHeight(q.stanceF) * .72f, 0), d = delta(aim, e); float L = len(d); b.onT += dt; turn = 9;
        if (cl == CL_SNIPER) want = L > 22 ? W_RIFLE : W_KNIFE; else if (cl == CL_TANK) want = L > 40 && p.railT <= 0 ? W_RAIL : W_ROCKET;
        int w = p.weapon; float k = expf(-dt / (.7f * T(T_BOTREACT))); b.offY *= k; b.offP *= k; float pAim;
        if (w == W_RIFLE && p.scoped) { wy = yawOf(d); pAim = pitchOf(d); }   // scoped rifle: hitscan, straight at them
        else if (w < W_BULLETS) { float tt = bal.timeAt(w, L); vec3 a = d + V(q.vel.x, 0, q.vel.z) * tt; wy = yawOf(a); pAim = pitchOf(a) + bal.dropAt(w, L) - (w == W_RIFLE ? bal.zero : 0); }
        else if (w == W_ROCKET) { vec3 a = d + q.vel * (L / WPN[W_ROCKET].v0) - V(0, .7f, 0); wy = yawOf(a); pAim = pitchOf(a); }
        else if (w == W_KNIFE) { float v = WPN[W_KNIFE].v0, gg = 6, h = sqrtf(d.x * d.x + d.z * d.z); vec3 a = d + V(q.vel.x, 0, q.vel.z) * (h / v); float disc = v * v * v * v - gg * (gg * h * h + 2 * d.y * v * v); wy = yawOf(a); pAim = disc >= 0 ? atanf((v * v - sqrtf(disc)) / tmax(gg * h, 1e-3f)) : .6f; }
        else { wy = yawOf(d); pAim = pitchOf(d); }
        wy += b.offY; wp = pAim + b.offP;
        float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch), size = .35f / tmax(L, 1.0f) + (w == W_ROCKET ? .03f : w == W_MP5 ? .01f : 0);
        if (w == want && b.onT > b.react && er < size + .002f && (w != W_RIFLE || p.scoped || L < 22)) { fire = true; held = true; }
        c.scope = cl == CL_SNIPER && want == W_RIFLE && L > 25;
        if (c.scope && kind != 1) mv = 0;   // the sniper stops to shoot
        if (b.strafeT <= 0) { b.strafe = rnd() < .5f ? -1.0f : 1.0f; b.strafeT = rnd(.5f, 1.4f); }
        if ((cl == CL_SCOUT || cl == CL_SOLDIER) && p.grens > 0 && L < 30 && L > 7 && b.onT > b.react && er < .1f && rnd() < dt * .3f) c.gren = true;
        if (cl == CL_SCOUT && w == W_REVOLVER && p.ammo[W_REVOLVER] == 0) c.reload = true;
    } else { if (p.weapon < W_BULLETS && p.ammo[p.weapon] < WPN[p.weapon].mag / 2) c.reload = true; }
    vec3 away = hazardAway(p.pos); if (dot(away, away) > 1e-4f) { moveYaw = yawOf(away); mv = 1; c.scope = false; }
    // walk toward the goal whichever way we're looking, sidestepping in a fight
    { float viewYaw = p.yaw, diff = wrapAngle(moveYaw - viewYaw); c.fwd = cosf(diff) * mv; c.side = sinf(diff) * mv; if (b.target >= 0 && !c.scope) c.side = clampf(c.side + b.strafe * .6f, -1, 1); }
    b.stuckT += dt; if (b.stuckT > 1) { b.stuckT = 0; if (mv > 0 && len(delta(p.pos, b.last)) < .8f) { c.jump = true; b.hookT = .8f; b.strafe = rnd() < .5f ? 1.0f : -1.0f; b.strafeT = 1; } b.last = p.pos; }
    if (cl == CL_TANK && b.target < 0 && gl > 45 && p.grounded && p.jetCd <= 0 && fabsf(wrapAngle(moveYaw - p.yaw)) < .3f && rnd() < dt * .5f) c.jump = true;   // leap toward the goal
    if (cl == CL_SOLDIER) { if (b.hookT > 0) { b.hookT -= dt; c.jumpHeld = true; } else if (p.grounded && b.target < 0 && gl > 40 && rnd() < dt * .1f) { c.jump = true; b.hookT = rnd(.6f, 1.2f); } }
    float dy = wrapAngle(wy - p.yaw), dp = wp - p.pitch, mt = turn * dt, gk = 1 - expf(-14 * dt); c.yaw = p.yaw + clampf(dy * gk, -mt, mt); c.pitch = clampf(p.pitch + clampf(dp * gk, -mt, mt), -1.4f, 1.4f); c.weapon = want; c.fire = fire;
    float wasNext = p.nextFire; ctfAct(i, c, held, fire, dt);
    if (fire && p.nextFire != wasNext) { b.onT = b.react * .5f; float a = rnd(0, 2 * PI), m = p.weapon == W_RIFLE ? .01f : .015f; b.offY += cosf(a) * m; b.offP += fabsf(sinf(a)) * m; }
}

// ---------------------------------------------------------------- every frame: which copy everyone's in, the flags, knives, charge and fuel
void ctfStep(float dt) {
    for (int i = 0; i < MAXP; i++) { Player& p = pl[i]; if (!p.used) continue;
        if (p.alive) { float dx = p.pos.x - p.prevX, dz = p.pos.z - p.prevZ; if (dx < -WORLD * .5f) p.tx++; else if (dx > WORLD * .5f) p.tx--; if (dz < -WORLD * .5f) p.tz++; else if (dz > WORLD * .5f) p.tz--; }   // walked over the edge into the next copy
        p.prevX = p.pos.x; p.prevZ = p.pos.z; if (!p.alive) continue;
        p.chargeT = tmax(0.0f, p.chargeT - dt); p.jetCd = tmax(0.0f, p.jetCd - dt); if (p.grounded) p.groundT += dt; else p.groundT = 0;
        if (p.cls == CL_SOLDIER && p.groundT > .45f) p.fuel = tmin(1.0f, p.fuel + dt / 2.2f);
        if (p.chargeT > 0 && rnd() < dt * 45) { vec3 tc = playerColTeam(p.team); Part q = {}; q.p = p.pos + V(rnd(-.35f, .35f), rnd(.1f, 1.8f), rnd(-.35f, .35f)); q.v = V(rnd(-.6f, .6f), rnd(.2f, 1.2f), rnd(-.6f, .6f)); q.life = rnd(.25f, .6f); q.size = .07f; q.grav = 0; q.col = tc * 1.6f; q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }   // a charged scout fizzes in their team's colour
    }
    {   // knives: thrown, dropping a little, hurting the first man they meet
        float g = 6;
        for (size_t k = 0; k < knives.size();) {
            Knife& q = knives[k]; q.age += dt;
            if (!q.live) { q.stuck += dt; if (q.stuck > 5) { knives[k] = knives.back(); knives.pop_back(); continue; } k++; continue; }
            vec3 prev = q.p; q.v.y -= g * dt; vec3 st = q.v * dt; float hit = world.trace(prev, st, false, 0), lim = tmin(hit, 1.0f), sl = dot(st, st); int who = -1; float bt = lim;
            for (int j = 0; j < MAXP; j++) { if (j == q.owner || !pl[j].used || !pl[j].alive || sl < 1e-9f) continue; vec3 c = delta(pl[j].pos + V(0, .9f, 0), prev); float t = clampf(dot(c, st) / sl, 0, lim); vec3 e = c - st * t; e.y *= .55f; if (dot(e, e) < .5f * .5f && t < bt) { bt = t; who = j; } }
            if (who >= 0) { vec3 dir = norm(q.v); if (mine(who)) ctfDamage(who, q.owner, 80, C_KNIFE, dir); sound(S_FLESH, pl[who].pos, .7f, 10, 1.4f); knives[k] = knives.back(); knives.pop_back(); continue; }
            if (hit <= 1) { q.p = canon(prev + st * tmax(0.0f, hit - .02f)); q.live = false; q.stuck = 0; sound(S_STONE, q.p, .5f, 14, rnd(1.2f, 1.5f)); k++; continue; }
            q.p = canon(prev + st); if (q.age > 6 || q.p.y < -50) { knives[k] = knives.back(); knives.pop_back(); continue; } k++;
        }
    }
    if (rstate != RS_PLAY || role == R_CLIENT) return;
    vec3 home = ctfHome(); static const char* TN[2] = { "green", "red" };
    for (int f = 0; f < 2; f++) {
        if (flagSt[f] == 1) { int c = flagBy[f]; if (c < 0 || c >= MAXP || !pl[c].used || !pl[c].alive) { flagSt[f] = 2; flagAt[f] = c >= 0 && c < MAXP ? pl[c].pos : home; flagAt[f].y = world.below(flagAt[f] + V(0, .5f, 0)); flagT[f] = 25; flagBy[f] = -1; say("the %s flag is down", TN[f]); } }
        else if (flagSt[f] == 2) { flagT[f] -= dt; if (flagT[f] <= 0) { flagSt[f] = 0; say("the %s flag went home", TN[f]); } }
    }
    for (int i = 0; i < MAXP; i++) {
        Player& p = pl[i]; if (!p.used || !p.alive) continue; int t = p.team, e = 1 - t, par = ctfPar(p); vec3 dh = delta(home, p.pos); bool atC = dh.x * dh.x + dh.z * dh.z < 3.2f * 3.2f && fabsf(dh.y) < 3;
        if (atC && par == e && flagSt[e] == 0) { flagSt[e] = 1; flagBy[e] = i; say("%s took the %s flag", p.name, TN[e]); if (au) au->ui(S_CHING, i == me || t == pl[me].team ? .5f : .3f, t == pl[me].team ? 1.2f : .7f); }
        if (atC && par == t && flagSt[e] == 1 && flagBy[e] == i && flagSt[t] == 0) {   // home with their flag, and ours is here: a capture
            caps[t]++; flagSt[e] = 0; flagBy[e] = -1; say("%s CAPTURED the %s flag   green %d : %d red", p.name, TN[e], caps[0], caps[1]); if (au) { au->ui(S_CHING, .7f, t == pl[me].team ? 1.0f : .6f); au->ui(S_BOOM, .3f, t == pl[me].team ? 1.4f : .6f); }
            if (caps[t] >= CTF_CAPS) { ctfWinner = t; rstate = RS_MATCHEND; rT = 10; LOG("ctf: %s wins %d:%d", TN[t], caps[0], caps[1]); } }
        for (int f = 0; f < 2; f++) if (flagSt[f] == 2) { vec3 d = delta(flagAt[f], p.pos); if (d.x * d.x + d.z * d.z < 2.2f * 2.2f && fabsf(d.y) < 2.5f) {
            if (f == t) { flagSt[f] = 0; say("%s returned the %s flag", p.name, TN[f]); } else { flagSt[f] = 1; flagBy[f] = i; say("%s picked up the %s flag", p.name, TN[f]); } } }
    }
}
static vec3 playerColTeam(int team) { return team ? V(1, .12f, .08f) : V(.15f, 1, .2f); }
