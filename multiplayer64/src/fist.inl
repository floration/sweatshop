// fist.inl - included inside struct Game (game.h). PUNCHBOWL: a small island in a pool of toxic acid, and floating boxing gloves.
// Everyone starts in a ring, backs together. Your glove flies out a long way and has to come home before you can punch or block
// again. No health: a punch only throws you, and the acid does the killing. Whoever threw a glove decides what it hits; whoever
// got hit is moved by their own machine (which also gets the last word on whether their block was up).
// The acid's surface is y = 0. The ground carries on down below it, so whatever falls in sinks out of sight.
static constexpr float FIST_C = 128;   // the middle of the island, x and z (this map is 256 m)
float isleR = 13;

vec3 fistHome(const Player& p) const {   // where the glove hovers: just ahead of the right shoulder, or up in front of you when blocking (scene.h's gloveXf matches)
    vec3 f = dirFrom(p.yaw, p.pitch), r = V(cosf(p.yaw), 0, sinf(p.yaw)), u = cross(r, f), o = mix(V(.34f, -.30f, .85f), V(0, -.42f, .75f), p.guardF);
    return eye(p) + r * o.x + u * o.y + f * o.z;
}
void fistGenerate(u32 seed) {
    World& w = world; mapId = MAP_HILLS; w.seed = seed; w.map = MAP_HILLS; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    int players = (int)clampf((float)(seed & 15u), 2, MAXP); isleR = tmin(60.0f, T(T_B_SIZE) + T(T_B_GROW) * (players - 2));   // one size per player count. The host packs the count into the seed's low bits (beginRound), so every machine builds the same island
    u32 r = seed * 2654435761u + 40503u; if (!r) r = 1; float p1 = rnd01(r) * 2 * PI, p2 = rnd01(r) * 2 * PI;
    auto rim = [&](float a) { return isleR * (1 + .06f * sinf(a * 3 + p1) + .035f * sinf(a * 5 + p2)); };
    for (int z = 0; z < HN; z++) for (int x = 0; x < HN; x++) {
        float dx = x * CELL - FIST_C, dz = z * CELL - FIST_C, d = sqrtf(dx * dx + dz * dz), e = d - rim(atan2f(dz, dx));
        float top = 1.75f + .3f * (1 - tmin(d / isleR, 1.0f)) + .22f * World::pnoise(x / 4.0f, z / 4.0f, HN / 4, seed + 3);
        w.h[z * HN + x] = e <= 0 ? top : e < 1.8f ? lerpf(top, -.4f, smooth(0, 1.8f, e)) : -.4f - tmin(3.6f, (e - 1.8f) * 1.5f);
    }
    for (int k = 0; k < 34; k++) {   // drowned trees and rocks standing in the acid, well clear of the island: something to see in the fog, nothing to stand on
        float a = rnd01(r) * 2 * PI, d = isleR + 7 + rnd01(r) * 38; Prop q = {}; bool tree = rnd01(r) < .55f; q.mesh = (u8)(tree ? M_TREE0 + rnd32(r) % 3 : M_ROCK0 + rnd32(r) % 2); q.shape = 0; q.yaw = rnd01(r) * 2 * PI;
        q.scale = tree ? .7f + rnd01(r) * .6f : .8f + rnd01(r) * 1.6f; q.tilt = tree ? (rnd01(r) - .5f) * .5f : 0; q.pos = V(FIST_C + cosf(a) * d, tree ? -.6f : -.2f, FIST_C + sinf(a) * d); q.bound = (tree ? 6 : 1.3f) * q.scale; w.addProp(q);
    }
}
vec3 fistSpawn(int self) { int n = usedCount(), k = slotOf(self); float rr = tmin(tmax(1.3f, n * .36f), isleR * .5f), a = 2 * PI * k / n; vec3 p = V(FIST_C + cosf(a) * rr, 0, FIST_C + sinf(a) * rr); p.y = world.height(p.x, p.z); return p; }   // a tight ring; spawnOwned turns everyone to face out

// ---- effects
void fistSplash(vec3 at, bool big) {
    at.y = .05f; sound(S_SIZZLE, at, big ? 1.4f : .5f, big ? 25.0f : 10.0f, big ? .7f : 1.2f); if (big) { sound(S_SIZZLE, at, 1.1f, 25, .45f); sound(S_THUD, at, 1.2f, 20, .6f); sound(S_DASH, at, 1.0f, 20, .5f); }
    for (int k = 0; k < (big ? 60 : 14); k++) { Part q = {}; float a = rnd(0, 2 * PI), s = rnd(.4f, big ? 3.2f : 1.6f); q.p = at + V(cosf(a) * .25f, 0, sinf(a) * .25f); q.v = V(cosf(a) * s, rnd(1.5f, big ? 7.5f : 3.5f), sinf(a) * s); q.life = rnd(.7f, 1.6f); q.size = rnd(.04f, big ? .13f : .07f); q.grav = 9.81f; q.col = V(.30f, .90f, .10f) * rnd(.6f, 1.1f); q.a = 1; q.heat = .6f; q.chunky = true; parts.push_back(q); }
    if (big) for (int k = 0; k < 16; k++) { Part q = {}; q.p = at + V(rnd(-.5f, .5f), rnd(0, .4f), rnd(-.5f, .5f)); q.v = V(rnd(-.5f, .5f), rnd(.6f, 2.0f), rnd(-.5f, .5f)); q.life = rnd(1, 2.4f); q.size = .3f; q.grow = 2; q.grav = 0; q.col = V(.32f, .62f, .16f); q.a = .3f; q.heat = .4f; parts.push_back(q); }   // the steam coming off
}
void fistFx(int v, vec3 at, bool blocked) {
    if (blocked) { sound(S_THUD, at, 1.0f, 18, 1.9f); sound(S_STONE, at, .7f, 16, .7f); } else { sound(S_THUD, at, 1.6f, 26, .85f); sound(S_FLESH, at, 1.0f, 20, .7f); }
    if (v == me) shake = tmax(shake, blocked ? .35f : 1.0f);
    for (int k = 0; k < (blocked ? 14 : 20); k++) { Part q = {}; vec3 r = norm(V(rnd(-1, 1), rnd(-.6f, 1), rnd(-1, 1))); q.p = at + r * .15f; q.v = r * rnd(3, blocked ? 6.0f : 9.0f); q.life = rnd(.15f, .4f); q.size = .03f; q.grav = 0; q.col = blocked ? V(.6f, .8f, 1.3f) : V(1.4f, 1.1f, .5f); q.a = 1; q.add = 1; q.heat = 1; q.kind = 3; parts.push_back(q); }
    for (int k = 0; k < (blocked ? 4 : 9); k++) { Part q = {}; q.p = at; q.v = V(rnd(-1, 1), rnd(-.3f, 1), rnd(-1, 1)) * 2; q.life = rnd(.25f, .55f); q.size = .16f; q.grow = 1.4f; q.grav = 0; q.col = V(.75f, .70f, .80f); q.a = .35f; q.heat = .2f; parts.push_back(q); }
}

// ---- the glove
bool guardFaces(const Player& p, vec3 fistDir) const { vec3 to = V(-fistDir.x, 0, -fistDir.z); if (len(to) < .05f) return true; return dot(norm(to), dirFrom(p.yaw, 0)) >= cosf(clampf(T(T_B_ARC), 0, 360) * .5f * PI / 180) - 1e-4f; }
void startFist(int i, vec3 from, vec3 dir) {
    Player& p = pl[i]; p.fistS = 1; p.fistP = canon(from); p.fistD = dir; p.fistGo = 0; p.guard = false; p.kickAnim = 1;
    if (i == me) { if (au) { au->ui(S_THROW, .5f, .7f); au->ui(S_DASH, .35f, .8f); } } else { sound(S_THROW, from, .8f, 18, .7f); sound(S_DASH, from, .5f, 14, .8f); }
}
void throwFist(int i) {
    Player& p = pl[i]; if (holdFire(i) || !p.alive || phase || p.fistS || now < p.nextFire) return;
    vec3 s = fistHome(p), t = eye(p) + dirFrom(p.yaw, p.pitch) * T(T_B_REACH), dir = norm(t - s);   // it leaves from the shoulder but goes to the crosshair
    startFist(i, s, dir); Msg m; m.w8(E_PUNCH); m.w8(i); m.wv(p.fistP); m.wv(dir); m.w16(roundNo); emitEvent(m, -1);
}
void fistLand(int i, int v, bool blocked, vec3 imp, vec3 at) {   // i's glove reached v: on every machine
    Player& q = pl[v]; if (pl[i].fistS == 1) { pl[i].fistS = 2; pl[i].fistP = canon(at); }
    if (mine(v) && !blocked && q.guard && guardFaces(q, imp)) blocked = true;   // the block went up while the punch was on its way here
    fistFx(v, at, blocked); if (mine(v) && !blocked) { batHit(v, imp, i); q.b.onT = 0; }
    if (i == me && !blocked) { hitMark = 1; shake = tmax(shake, .4f); }
}
void fistStep(float dt) {
    for (int i = 0; i < MAXP; i++) {
        Player& p = pl[i]; if (!p.used || !p.alive) { p.fistS = 0; p.guard = false; p.guardF = 0; continue; }
        p.guardF = approach(p.guardF, p.guard ? 1.0f : 0.0f, dt * 10);
        if (sudden() && rnd() < dt * (p.fistS ? 60 : i == me ? 5 : 14)) { Part q = {}; q.p = (p.fistS ? p.fistP : fistHome(p)) + V(rnd(-.15f, .15f), rnd(-.1f, .15f), rnd(-.15f, .15f)); q.v = V(rnd(-.5f, .5f), rnd(.6f, 2), rnd(-.5f, .5f)); q.life = rnd(.3f, .8f); q.size = .025f; q.grav = -1; q.col = V(1.7f, .8f, .25f); q.add = 1; q.a = 1; q.heat = 1; parts.push_back(q); }   // sudden death: sparks coming off a glowing glove
        if (p.fistS == 1) {
            if (p.fistGo > 0) {   // it follows the thrower's aim: it bends toward a spot on the aim line a little ahead of it. A hit throws people the way it's flying by then
                static const float BOTK[3] = { .25f, .5f, .8f }; vec3 e = eye(p), look = dirFrom(p.yaw, p.pitch); float along = tmax(0.0f, dot(delta(p.fistP, e), look));
                vec3 to = norm(delta(e + look * (along + 2.5f), p.fistP)), nd = mix(p.fistD, to, 1 - expf(-T(T_B_STEER) * (p.bot ? BOTK[skill] : 1.0f) * dt)); nd = len(nd) > .05f ? norm(nd) : p.fistD;
                float cs = clampf(dot(nd, p.fistD), -1, 1), most = T(T_B_TURN) * PI / 180 * (p.bot ? BOTK[skill] : 1.0f) * dt; vec3 side = nd - p.fistD * cs;   // but it's heavy: only so many degrees a second, however hard you flick
                if (acosf(cs) > most) nd = len(side) > 1e-5f ? p.fistD * cosf(most) + norm(side) * sinf(most) : p.fistD; p.fistD = norm(nd); }
            float reach = T(T_B_REACH), st = tmin(T(T_B_SPEED) * dt, tmax(reach - p.fistGo, .01f)); vec3 a = p.fistP, d = p.fistD * st; float gt = world.trace(a, d, false, 0); if (gt <= 1) d = d * gt;
            int hit = -1; vec3 at = a;
            if (mine(i) && !phase) {   // the first step starts at the eye, so someone right in your face doesn't get skipped
                vec3 a0 = p.fistGo <= 0 ? eye(p) : a, s = delta(a + d, a0); int n = tmax(1, (int)ceilf(len(s) / .2f));
                for (int k = 0; k <= n && hit < 0; k++) { vec3 q = a0 + s * (k / (float)n); float best = .75f;   // the glove's radius plus a body's
                    for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 e = delta(q, pl[j].pos); e.y -= clampf(e.y, .25f, eyeHeight(pl[j].stanceF)); float L = len(e); if (L < best) { best = L; hit = j; at = q; } } }
            }
            p.fistP = canon(a + d); p.fistGo += st;
            if (hit >= 0) {
                vec3 h = V(p.fistD.x, 0, p.fistD.z); h = len(h) > .05f ? norm(h) : dirFrom(p.yaw, 0); vec3 imp = h * (T(T_B_PUSH) * punchPower()) + V(0, T(T_B_LIFT) * (sudden() ? 1.4f : 1.0f), 0); bool blocked = pl[hit].guard && guardFaces(pl[hit], h);
                fistLand(i, hit, blocked, imp, at); Msg m; m.w8(E_PUNCHHIT); m.w8(i); m.w8(hit); m.w8(blocked); m.wv(imp); m.wv(at); m.w16(roundNo); emitEvent(m, -1);
            } else if (p.fistP.y < .1f && world.height(p.fistP.x, p.fistP.z) < 0) { fistSplash(p.fistP, false); p.fistS = 2; }
            else if (gt <= 1) { sound(S_THUD, p.fistP, .7f, 12, 1.1f); p.fistS = 2; }
            else if (p.fistGo >= reach) p.fistS = 2;
        } else if (p.fistS == 2) {   // on its way home, harmless
            vec3 d = delta(fistHome(p), p.fistP); float L = len(d), st = tmax(T(T_B_BACK), len(p.vel) + 6) * dt;   /* always faster than its owner is flying */
            if (L <= st + .2f) { p.fistS = 0; p.nextFire = now + T(T_B_COOL); if (i == me && au) au->ui(S_THUD, .22f, 2.2f); } else p.fistP = canon(p.fistP + d * (st / L));
        }
        if (!mine(i) || p.pos.y > .15f) continue;
        if (rstate != RS_PLAY) { if (p.pos.y < 0) { p.pos.y = 0; p.vel.y = tmax(p.vel.y, 0.0f); } continue; }   // the round is over: nobody else goes under
        if (p.hazSent) continue; int k = now - p.lastHitT < 8 ? p.lastHit : -1; vec3 dir = V(p.vel.x, 0, p.vel.z); dir = len(dir) > .1f ? norm(dir) : V(0, 0, 1);   // in the acid: it goes to whoever hit you last
        if (role != R_CLIENT) hostKill(i, k, C_ACID, dir, 0); else if (i == me) { p.hazSent = true; Msg m; m.w8(E_GKILL); m.w8(k < 0 ? 255 : k); m.wv(dir); m.w16(roundNo); emitEvent(m, -1); }
    }
    for (size_t c = 0; c < corpses.size(); c++) { const Corpse& b = corpses[c]; if (!b.rag.on || b.age > 6 || b.rag.p[0].y > .3f || rnd() > dt * 26) continue;   // it fizzes where the body went down
        Part q = {}; q.p = V(b.rag.p[0].x + rnd(-.6f, .6f), .06f, b.rag.p[0].z + rnd(-.6f, .6f)); q.v = V(0, rnd(.3f, 1.3f), 0); q.life = rnd(.5f, 1.3f); q.size = rnd(.05f, .12f); q.grow = .5f; q.grav = 0; q.col = V(.35f, .95f, .15f); q.a = .6f; q.add = 1; q.heat = .6f; parts.push_back(q); if (rnd() < .12f) sound(S_SIZZLE, q.p, .5f, 12, rnd(.8f, 1.2f)); }
}

// ---- people
float fistCycle() const { return T(T_B_REACH) / tmax(1.0f, T(T_B_SPEED)) + T(T_B_REACH) / tmax(1.0f, T(T_B_BACK)) + T(T_B_COOL); }   // a full punch: out, back, and the wait. The dash has the same cooldown
void fistDash(int i, const Cmd& c) {   // space: a burst the way you're pressing (ahead if you aren't), on the ground or in the air
    Player& p = pl[i]; if (!p.alive || phase || p.dashCd > 0) return; vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)), d = f * c.fwd + r * c.side; d = len(d) > .1f ? norm(d) : f;
    float s = tmax(T(T_B_DASH), p.vel.x * d.x + p.vel.z * d.z);   // it replaces how you were moving, so it can turn a knockback round, but never slows you down
    p.vel = V(d.x * s, p.grounded ? 2.2f : tmax(p.vel.y, 0.0f), d.z * s); p.grounded = false; p.dashCd = fistCycle();   // on the ground a small hop, or your feet would brake it; in the air it stops your fall but doesn't lift you
    if (i == me) { if (au) au->ui(S_DASH, .5f, 1.15f); shake = tmax(shake, .2f); } else sound(S_DASH, p.pos, .7f, 12, 1.1f);
    for (int k = 0; k < 10; k++) { Part q = {}; q.p = p.pos + V(rnd(-.25f, .25f), rnd(.05f, .9f), rnd(-.25f, .25f)); q.v = d * -rnd(1, 4) + V(rnd(-.6f, .6f), rnd(0, .8f), rnd(-.6f, .6f)); q.life = rnd(.25f, .55f); q.size = .14f; q.grow = 1.2f; q.grav = 0; q.col = V(.70f, .66f, .78f); q.a = .3f; q.heat = .2f; parts.push_back(q); }
}
void fistMove(int i, Cmd c, float dt) {
    Player& p = pl[i]; c.hook = c.reel = c.reload = c.ski = false; c.weapon = W_RIFLE; c.stance = tmin(c.stance, 1);
    if (c.jump) fistDash(i, c); c.jump = false;   // no jump here: space is the dash
    if (c.fire) throwFist(i);
    p.guard = c.scope && p.fistS == 0; if (p.guard) { c.sprint = false; float k = T(T_B_WALK), l = sqrtf(c.fwd * c.fwd + c.side * c.side); if (l > 1) k /= l; c.fwd *= k; c.side *= k; }   // only with the glove home
    c.scope = false; move(i, c, dt); p.scoped = p.aiming = false;
}
void fistBot(int i, float dt) {
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt; b.hookT -= dt; b.cool -= dt;
    static const float E0[3] = { .10f, .06f, .035f }, REACT[3] = { .9f, .6f, .35f }, GUARD[3] = { .25f, .45f, .65f };
    if (b.senseT <= 0 || b.target < 0 || !pl[b.target].alive) {   // the nearest, leaning toward whoever is close to the edge
        b.senseT = .5f + .03f * i; int tg = -1; float bd = 1e9f;
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 o = pl[j].pos - V(FIST_C, 0, FIST_C); float L = len(delta(pl[j].pos, p.pos)) - .5f * sqrtf(o.x * o.x + o.z * o.z) + rnd(0, 5); if (L < bd) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .5f; } }
    float wy = p.yaw, wp = 0, L = 99; bool fire = false; vec3 want = V(0, 0, 0), in = V(FIST_C - p.pos.x, 0, FIST_C - p.pos.z); float off = len(in); in = off > .1f ? in * (1 / off) : V(0, 0, 0);
    if (b.target >= 0) {
        const Player& q = pl[b.target]; vec3 d = delta(q.pos + V(0, 1.1f, 0), eye(p)); L = len(d); d = d + V(q.vel.x, 0, q.vel.z) * (L / T(T_B_SPEED) * .8f);
        b.onT += dt; float k = expf(-dt / (.9f * T(T_BOTREACT))); b.offY *= k; b.offP *= k; wy = yawOf(V(d.x, 0, d.z)) + b.offY; wp = pitchOf(d) + b.offP;
        if (L < T(T_B_REACH) * .92f && b.onT > REACT[skill] * T(T_BOTREACT) * .5f && fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < .12f && !(q.guard && guardFaces(q, d) && rnd() > dt * 1.5f)) fire = true;   // a block that isn't facing them doesn't put them off
        vec3 h = norm(V(d.x, 0, d.z)); if (L > T(T_B_REACH) * .7f) want = h; else if (L < 3.5f) want = h * -.7f;
        if (b.strafeT <= 0) { b.strafeT = rnd(.4f, 1.3f); b.strafe = rnd() < .25f ? 0.0f : (rnd() < .5f ? -1.0f : 1.0f); } want = want + V(-h.z, 0, h.x) * (b.strafe * .7f);
    }
    bool dodge = false; static const float SAVE[3] = { 1.2f, 3.0f, 7.0f };   // SAVE: how quickly they think to dash back when knocked off, per second
    for (int j = 0; j < MAXP; j++) { const Player& q = pl[j]; if (j == i || !q.used || !q.alive || q.fistS != 1 || b.cool > 0) continue; vec3 d = delta(p.pos + V(0, 1, 0), q.fistP); float l = len(d); if (l > T(T_B_REACH) || dot(d * (1 / tmax(l, .1f)), q.fistD) < .95f) continue;   // one coming at us: maybe get the glove up in time
        b.cool = .5f; if (guardFaces(p, q.fistD) && rnd() < GUARD[skill]) b.hookT = .45f; else if (p.grounded && off < isleR * .55f && p.dashCd <= 0 && rnd() < GUARD[skill]) { vec3 s = V(-q.fistD.z, 0, q.fistD.x); want = dot(s, in) < 0 ? s * -1.0f : s; dodge = true; } }   // or dash out of its way, on the inland side
    if (L < T(T_B_REACH) && rnd() < dt * .2f) b.hookT = rnd(.4f, 1.0f);   // and now and then just in case
    float edge = smooth(isleR * .45f, isleR * .8f, off); want = want * (1 - edge) + in * (edge * 1.6f); if (!p.grounded) want = in;   // stay off the rim; in the air, fight to get back
    float wl = len(want); if (wl > 1) want = want * (1 / wl);
    float mt = 5.5f * dt; Cmd c; memset(&c, 0, sizeof c); c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.2f, 1.2f);
    vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(want, f); c.side = dot(want, r); c.scope = b.hookT > 0; c.fire = fire && !c.scope && p.fistS == 0 && now >= p.nextFire;
    if (p.dashCd <= 0) { float outw = -(p.vel.x * in.x + p.vel.z * in.z); if (dodge) c.jump = true; else if (!p.grounded) c.jump = off > isleR * .6f && outw > 2 && rnd() < dt * SAVE[skill]; else c.jump = off < isleR * .45f && L > 5 && rnd() < dt * .2f; }
    if (c.fire) { b.onT = 0; b.offY += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .7f; b.offP += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .3f; }
    fistMove(i, c, dt);
}
