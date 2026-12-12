// beast.h - the abomination: a blueprint of parts on a grid, brought to life with IK legs, weapons and wounds.
#pragma once
#include "world.h"

static inline bool isBlock(int t) { return PI_[t].block; }
static int findPart(const std::vector<BPart>& bp, int x, int y, int z) { for (size_t i = 0; i < bp.size(); i++) if (bp[i].x == x && bp[i].y == y && bp[i].z == z) return (int)i; return -1; }
static inline vec3 cellL(const BPart& p) { return V(p.x * CELL, p.y * CELL, p.z * CELL); }
static inline vec3 attachL(const BPart& p) { return cellL(p) - dirV(p.dir) * (CELL * .5f); }

// Which parts still hang on to the heart. Appendages hold on to blocks, but nothing holds on to them.
static std::vector<bool> connected(const std::vector<BPart>& bp, const std::vector<bool>& alive) {
    std::vector<bool> got(bp.size(), false); std::vector<int> st; int core = -1;
    for (size_t i = 0; i < bp.size(); i++) if (bp[i].t == P_CORE && alive[i]) core = (int)i;
    if (core < 0) return got; got[core] = true; st.push_back(core);
    while (!st.empty()) { int i = st.back(); st.pop_back(); const BPart& p = bp[i]; if (!isBlock(p.t)) continue;
        for (size_t j = 0; j < bp.size(); j++) { if (got[j] || !alive[j]) continue; const BPart& q = bp[j]; int d = abs(q.x - p.x) + abs(q.y - p.y) + abs(q.z - p.z); if (d != 1) continue;
            if (!isBlock(q.t)) { vec3 dv = dirV(q.dir); if ((int)dv.x != q.x - p.x || (int)dv.y != q.y - p.y || (int)dv.z != q.z - p.z) continue; }   // an appendage only holds on to the block it grew out of
            got[j] = true; st.push_back((int)j); } }
    return got;
}
static void defaultBlueprint(std::vector<BPart>& bp) {
    bp.clear(); auto A = [&](int t, int x, int y, int z, int d, int pt = 0) { BPart p = { t, x, y, z, d, pt }; bp.push_back(p); };
    A(P_CORE, 0, 0, 0, 2);
    for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) if (x || z) A(P_BONE, x, 0, z, 2);
    A(P_LEG, 2, 0, -1, 0); A(P_LEG, 2, 0, 1, 0); A(P_LEG, -2, 0, -1, 1); A(P_LEG, -2, 0, 1, 1);
    A(P_JAW, 0, 0, -2, 5); A(P_EYE, 1, 1, -1, 2, 6); A(P_EYE, -1, 1, -1, 2, 6);
}
static int blueprintCost(const std::vector<BPart>& bp) { int c = 0; for (auto& p : bp) c += PI_[p.t].cost; return c; }

static Beast& B_ = G.b;

static void beastStats() {
    Beast& b = B_; b.mass = 0; b.legs = b.muscles = b.eyes = 0; b.carry = 4; b.hpNow = b.hpMax = 0; b.radius = .8f; int guts = 0, walkers = 0;
    for (size_t i = 0; i < b.bp.size(); i++) { const BPart& p = b.bp[i]; const LivePart& l = b.lp[i]; b.hpMax += l.maxHp; if (!l.alive) continue; b.hpNow += l.hp; b.mass += PI_[p.t].mass;
        if (p.t == P_LEG) { b.legs++; if (l.touching) walkers++; } if (p.t == P_MUSCLE) b.muscles++; if (p.t == P_EYE) b.eyes++; if (p.t == P_GUT) guts++;
        float r = sqrtf(p.x * p.x + p.z * p.z) * CELL + CELL * .5f; if (isBlock(p.t)) b.radius = tmax(b.radius, r); }
    b.walkers = walkers; b.carry += guts * 6; b.power = 4 + b.muscles * 3.2f + b.legs * 1.4f; float ratio = b.power / tmax(1.0f, b.mass);
    if (walkers > 0) b.speed = (2.8f + 8.5f * clampf(ratio, 0, 1.7f)) * (.4f + .6f * tmin(1.0f, walkers / 4.0f)); else b.speed = 1.3f + .2f * b.muscles;
    b.speed = tmin(b.speed, 17.0f); b.turn = 2.4f * (.6f + .4f * tmin(1.0f, ratio)); b.damageMul = 1 + .1f * tmin(b.eyes, 6); b.atkSpeed = 1 + .05f * tmin(b.muscles, 12);
}

static Xf bodyXf(const Beast& b) {
    vec3 f = dirFrom(b.yaw, 0), r = V(cosf(b.yaw), 0, sinf(b.yaw)), u = V(0, 1, 0);
    f = rotAxis(f, r, b.pitch); u = rotAxis(u, r, b.pitch); r = rotAxis(r, f, b.roll); u = rotAxis(u, f, b.roll);
    Xf m = { r, u, -f, b.pos }; return m;
}
static vec3 legOutL(const BPart& p) {
    if (p.dir != 2 && p.dir != 3) return dirV(p.dir);
    vec3 o = V((float)p.x, 0, (float)p.z); return len(o) > .1f ? norm(o) : V(p.x >= 0 ? 1.0f : -1.0f, 0, 0);
}
static void rideHeight() {   // hips at a comfortable crouch, belly off the ground
    Beast& b = B_; float hy = 0; int n = 0; float bottom = 0;
    for (size_t i = 0; i < b.bp.size(); i++) { if (!b.lp[i].alive) continue; const BPart& p = b.bp[i]; if (isBlock(p.t)) bottom = tmin(bottom, p.y * CELL - CELL * .5f); if (p.t == P_LEG) { hy += (cellL(p) - dirV(p.dir) * (CELL * .2f)).y; n++; } }
    if (n) b.rideH = tmax(HIPH - hy / n, -bottom + .25f); else b.rideH = -bottom + .05f;
}
static void resetLegs() {
    Beast& b = B_; b.B = bodyXf(b); std::vector<std::pair<float, int>> ang;
    for (size_t i = 0; i < b.bp.size(); i++) { const BPart& p = b.bp[i]; LivePart& l = b.lp[i]; if (p.t != P_LEG) continue;
        vec3 hip = mul(b.B, cellL(p) - dirV(p.dir) * (CELL * .2f)); vec3 o = norm(flat(rot(b.B, legOutL(p)))); l.foot = onGround(hip + o * LEGOUT); l.stepping = false; l.stepT = 0; l.knee = hip;
        ang.push_back(std::make_pair(atan2f(cellL(p).z + legOutL(p).z, cellL(p).x + legOutL(p).x), (int)i)); }
    std::sort(ang.begin(), ang.end()); for (size_t k = 0; k < ang.size(); k++) b.lp[ang[k].second].group = (int)(k & 1); b.curGroup = 0;
}
static void spawnBeast(vec3 at, float yaw) {
    Beast& b = B_; b.lp.assign(b.bp.size(), LivePart());
    for (size_t i = 0; i < b.bp.size(); i++) { LivePart& l = b.lp[i]; memset(&l, 0, sizeof l); l.alive = true; l.hp = l.maxHp = PI_[b.bp[i].t].hp; l.phase = rnd(0, 6.28f); l.touching = true; }
    b.pos = onGround(at); b.yaw = yaw; b.vel = V(0, 0, 0); b.pitch = b.roll = b.bob = 0; b.lungeT = b.lungeCd = b.roarCd = 0; b.dead = false; b.deadT = 0; b.crawlPh = 0;
    rideHeight(); b.pos.y += b.rideH; resetLegs(); beastStats();
}

static void killPart(int i, vec3 dir, bool silent = false) {
    Beast& b = B_; LivePart& l = b.lp[i]; if (!l.alive) return; l.alive = false; l.hp = 0; const BPart& p = b.bp[i]; G.partsLost++;
    vec3 col = p.paint ? PAINT[p.paint] : PI_[p.t].col; vec3 at = l.wc; vec3 v = (dir + V(0, .8f, 0)) * rnd(4, 8);
    if (p.t == P_LEG) { chunk(M_CYL, at, v, V(.26f, L1, .26f), col, 1); chunk(M_CONE, at, v + rndDir() * 2, V(.24f, L2, .24f), col * .8f, 1); }
    else if (isBlock(p.t)) chunk(p.t == P_MUSCLE ? M_MUSCLE : p.t == P_CORE ? M_HEART : p.t == P_BONE ? M_CUBE : M_SPHERE, at, v, V(CELL, CELL, CELL) * .95f, col, 1);
    else chunk(p.t == P_EYE ? M_SPHERE : M_CONE, at, v, V(.3f, .6f, .3f), col, 1);
    blood(at, dir, 30, 6, .16f); splat(at, 1.2f); if (!silent) sfx(S_RIP, at, 1.2f);
    // whatever was hanging off it comes away too
    std::vector<bool> alive(b.bp.size()); for (size_t k = 0; k < b.bp.size(); k++) alive[k] = b.lp[k].alive; std::vector<bool> got = connected(b.bp, alive);
    for (size_t k = 0; k < b.bp.size(); k++) if (b.lp[k].alive && !got[k] && b.bp[k].t != P_CORE) killPart((int)k, dir + rndDir() * .5f, true);
}
static void beastDie() {
    Beast& b = B_; if (b.dead) return; b.dead = true; b.deadT = 0;
    for (size_t i = 0; i < b.bp.size(); i++) if (b.lp[i].alive) { b.lp[i].alive = true; killPart((int)i, rndDir(), true); }
    for (size_t i = 0; i < b.bp.size(); i++) b.lp[i].alive = false;
    blood(b.pos, V(0, 1, 0), 120, 9, .2f); for (int k = 0; k < 8; k++) splat(b.pos + V(rnd(-3, 3), 0, rnd(-3, 3)), rnd(1, 2.5f));
    for (int k = 0; k < b.skulls; k++) dropSkull(b.pos + V(0, 1, 0), V(rnd(-4, 4), rnd(3, 7), rnd(-4, 4))); b.skulls = 0;
    sfx(S_DEATH, b.pos, 1.6f); G.shake = 1.5f; msg(V(1, .3f, .3f), "YOUR ABOMINATION IS DEAD. IT WILL REGROW IN THE PIT.");
}
static void hitBeast(vec3 from, float dmg) {
    Beast& b = B_; if (b.dead || G.mode != MD_RAID) return; int best = -1; float bd = 1e9f;
    for (size_t i = 0; i < b.bp.size(); i++) { if (!b.lp[i].alive) continue; float d = len2(b.lp[i].wc - from); if (b.bp[i].t == P_LEG) d = tmin(d, len2(b.lp[i].knee - from)); if (d < bd) { bd = d; best = (int)i; } }
    if (best < 0) return; LivePart& l = b.lp[best]; const BPart& p = b.bp[best];
    float armor = p.t == P_BONE || p.t == P_HORN ? .55f : p.t == P_CORE ? .8f : 1.0f; l.hp -= dmg * armor; l.hurt = 1; vec3 dir = norm(l.wc - from);
    blood(l.wc, dir, 8, 3); G.hurtFlash = tmin(1.0f, G.hurtFlash + .25f); sfx(p.t == P_BONE ? S_CRUNCH : S_HIT, l.wc, .8f);
    if (l.hp <= 0) { if (p.t == P_CORE) { l.alive = false; beastDie(); } else { killPart(best, dir); msg(V(1, .55f, .4f), "YOUR %s WAS TORN OFF!", PI_[p.t].name); } }
}

// ---------------------------------------------------------------- targets
struct Target { int kind, idx; vec3 p; float d; };   // kind 0 human, 1 hut
static vec3 hutClosest(const Hut& h, vec3 q) {
    vec3 f = dirFrom(h.yaw, 0), r = V(cosf(h.yaw), 0, sinf(h.yaw)); vec3 d = q - h.p; float a = clampf(dot(d, r), -h.w * .5f, h.w * .5f), c = clampf(dot(d, f), -h.d * .5f, h.d * .5f);
    return h.p + r * a + f * c + V(0, clampf(q.y - h.p.y, 0, h.h), 0);
}
static bool findTarget(vec3 from, vec3 dir, float reach, bool huts, Target& t) {
    bool any = false; t.d = 1e9f; bool vertical = fabsf(dir.y) > .7f;
    for (size_t i = 0; i < G.men.size(); i++) { const Human& m = G.men[i]; if (!m.alive) continue; vec3 c = m.p + V(0, 1.0f, 0); vec3 d = c - from; float l = len(d); if (l > reach || l > t.d) continue;
        if (!vertical && dot(d, dir) < -.25f * l) continue; t.kind = 0; t.idx = (int)i; t.p = c; t.d = l; any = true; }
    if (any || !huts) return any;
    for (size_t i = 0; i < G.huts.size(); i++) { const Hut& h = G.huts[i]; if (!h.alive) continue; if (len2(flat(h.p - from)) > (reach + 6) * (reach + 6)) continue; vec3 c = hutClosest(h, from); vec3 d = c - from; float l = len(d);
        if (l > reach || l > t.d) continue; if (!vertical && dot(d, dir) < -.25f * l) continue; t.kind = 1; t.idx = (int)i; t.p = c; t.d = l; any = true; }
    return any;
}
static void strike(const Target& t, float dmg, vec3 dir) { if (t.kind == 0) hurtHuman(G.men[t.idx], dmg, dir); else damageHut(G.huts[t.idx], dmg, t.p); }

// ---------------------------------------------------------------- simulation
static void updateBeast(float dt, vec3 move, bool lunge, bool roar) {
    Beast& b = B_; if (b.dead) { b.deadT += dt; return; }
    bool raid = G.mode == MD_RAID;
    b.lungeCd = tmax(0.0f, b.lungeCd - dt); b.roarCd = tmax(0.0f, b.roarCd - dt); b.lungeT = tmax(0.0f, b.lungeT - dt);
    beastStats(); vec3 fwd = dirFrom(b.yaw, 0);
    if (raid && lunge && b.lungeCd <= 0) { b.lungeT = .45f; b.lungeCd = 2.6f; sfx(S_WHOOSH, b.pos, 1.2f, .7f); sfx(S_ROAR, b.pos, .5f, 1.5f); for (auto& m : G.men) m.hitCd = 0; }
    if (raid && roar && b.roarCd <= 0) { b.roarCd = 10; sfx(S_ROAR, b.pos, 2.0f, rnd(.85f, 1.0f)); G.shake = tmax(G.shake, .6f);
        int scared = 0; for (auto& m : G.men) if (m.alive && len(m.p - b.pos) < 32) { m.stun = m.type == H_KNIGHT ? 1.2f : 2.6f; m.state = m.type == H_VILLAGER ? HS_FLEE : HS_COWER; scared++; }
        glowPuff(b.pos + V(0, 1, 0), 30, V(.8f, .1f, .1f)); if (scared) msg(V(1, .8f, .6f), "THEY COWER."); }
    // walking
    float mlen = len(move); vec3 tv = V(0, 0, 0);
    if (mlen > .05f) { vec3 md = move * (1 / mlen); float ty = yawOf(md); float dy = wrapAngle(ty - b.yaw); b.yaw = wrapAngle(b.yaw + clampf(dy, -b.turn * dt, b.turn * dt)); float align = dot(md, fwd); tv = md * (b.speed * tmin(mlen, 1.0f) * (.55f + .45f * tmax(0.0f, align))); }
    if (b.lungeT > 0) tv = fwd * tmax(b.speed * 2.4f, 13.0f);
    b.vel = mix(tv, b.vel, expf(-(b.lungeT > 0 ? 14.0f : 5.0f) * dt)); b.vel.y = 0;
    vec3 np = b.pos + b.vel * dt; np.x = clampf(np.x, -EDGE, EDGE); np.z = clampf(np.z, -EDGE, EDGE);
    // huts are solid; a lunge breaks them
    for (auto& h : G.huts) { if (!h.alive || h.fallT > 0) continue; vec3 c = hutClosest(h, np); vec3 d = flat(np - c); float l = len(d), rr = b.radius * .85f; if (l >= rr) continue;
        if (b.lungeT > 0) { damageHut(h, 70 + b.power * 2, c); b.lungeT = 0; b.vel = b.vel * -.3f; G.shake = tmax(G.shake, .7f); sfx(S_CRASH, c, 1.2f); }
        if (l < 1e-3f) d = flat(np - h.p), l = tmax(len(d), 1e-3f); np = np + d * ((rr - l) / l); }
    b.pos.x = np.x; b.pos.z = np.z;
    // stance: height and tilt follow the ground under the body
    float rr = tmax(1.0f, b.radius * .8f); vec3 r = V(cosf(b.yaw), 0, sinf(b.yaw));
    float hf = groundY(b.pos.x + fwd.x * rr, b.pos.z + fwd.z * rr), hb = groundY(b.pos.x - fwd.x * rr, b.pos.z - fwd.z * rr), hr = groundY(b.pos.x + r.x * rr, b.pos.z + r.z * rr), hl = groundY(b.pos.x - r.x * rr, b.pos.z - r.z * rr);
    float gy = (hf + hb + hr + hl + groundY(b.pos.x, b.pos.z)) / 5; rideHeight();
    float sp = lenXZ(b.vel); b.crawlPh += dt * (2 + sp * 1.5f);
    float bobT = b.walkers ? sinf(b.crawlPh * 2) * .05f * tmin(1.0f, sp / 4) : sinf(b.crawlPh * 1.3f) * .12f * tmin(1.0f, sp + .2f);
    float ty = gy + b.rideH + bobT; b.pos.y = b.pos.y < ty - 3 ? ty : damp(b.pos.y, ty, 10, dt);
    float tp = clampf(atan2f(hf - hb, 2 * rr), -.45f, .45f), tr = clampf(atan2f(hl - hr, 2 * rr), -.45f, .45f);
    if (!b.walkers) tr += sinf(b.crawlPh * 1.3f) * .1f * tmin(1.0f, sp);   // a legless thing writhes along
    if (b.lungeT > 0) tp -= .12f;
    b.pitch = damp(b.pitch, tp, 6, dt); b.roll = damp(b.roll, tr, 6, dt); b.B = bodyXf(b);
    // legs
    float stepDur = clampf(.36f - sp * .013f, .13f, .36f); bool groupBusy = false;
    for (size_t i = 0; i < b.bp.size(); i++) { const BPart& p = b.bp[i]; LivePart& l = b.lp[i]; if (!l.alive) continue; l.wc = mul(b.B, cellL(p)); l.hurt = tmax(0.0f, l.hurt - dt * 3); if (p.t != P_LEG) continue;
        vec3 hip = mul(b.B, cellL(p) - dirV(p.dir) * (CELL * .2f)); vec3 o = norm(flat(rot(b.B, legOutL(p)))); vec3 rest = hip + o * LEGOUT; rest.y = groundY(rest.x, rest.z);
        l.touching = hip.y - rest.y < (L1 + L2) * .97f; vec3 want = onGround(rest + b.vel * .28f);
        if (len(l.foot - hip) > L1 + L2 + 2.5f) { l.foot = want; l.stepping = false; }
        if (!l.stepping) { float e = lenXZ(want - l.foot); if (e > .8f + sp * .05f && (l.group == b.curGroup || e > 3.0f)) { l.stepping = true; l.stepT = 0; l.from = l.foot; l.to = onGround(want + b.vel * (stepDur * .5f)); } }
        if (l.stepping) { l.stepT += dt / stepDur; float s = tmin(1.0f, l.stepT); l.to = onGround(l.to); l.foot = mix(l.from, l.to, s) + V(0, sinf(PI * s) * (.5f + sp * .025f), 0);
            if (l.stepT >= 1) { l.stepping = false; l.foot = l.to; if (raid) { if (rnd() < .5f) sfx(S_STEP, l.foot, .25f, rnd(.8f, 1.2f)); if (sp > 6 && rnd() < .3f) dust(l.foot, 2, .4f, corrAt(l.foot.x, l.foot.z) > .5f ? V(.4f, .08f, .08f) : V(.5f, .45f, .38f)); } } }
        if (l.stepping && l.group == b.curGroup) groupBusy = true;
        // two-bone IK: knee bends up and outward like a spider's
        vec3 d = l.foot - hip; float dl = clampf(len(d), fabsf(L1 - L2) + .05f, L1 + L2 - .02f); vec3 dn = norm(d); float a = (L1 * L1 - L2 * L2 + dl * dl) / (2 * dl), hh = sqrtf(tmax(0.0f, L1 * L1 - a * a));
        vec3 pole = norm(rot(b.B, V(0, 1, 0)) + o * .6f); vec3 perp = pole - dn * dot(pole, dn); perp = len(perp) > 1e-3f ? norm(perp) : V(0, 1, 0); l.knee = hip + dn * a + perp * hh;
        if (len(l.foot - hip) > L1 + L2) l.foot = hip + dn * (L1 + L2);   // a leg that cannot reach just dangles
    }
    if (!groupBusy) b.curGroup ^= 1;
    if (!raid) return;
    // weapons
    for (size_t i = 0; i < b.bp.size(); i++) { const BPart& p = b.bp[i]; LivePart& l = b.lp[i]; if (!l.alive) continue; l.anim = tmax(0.0f, l.anim - dt * 2.5f); l.cd -= dt * b.atkSpeed;
        vec3 at = mul(b.B, attachL(p)), wd = norm(rot(b.B, dirV(p.dir))); Target t;
        switch (p.t) {
        case P_CLAW: if (l.cd <= 0 && findTarget(at, wd, 3.7f, true, t)) { l.cd = .62f; l.anim = 1; l.aim = t.p; l.hasAim = true; strike(t, 15 * b.damageMul, norm(t.p - at)); sfx(S_SLASH, at, .9f); } break;
        case P_JAW: if (l.cd <= 0 && findTarget(at, wd, 3.1f, true, t)) { l.cd = 1.15f; l.anim = 1; l.aim = t.p; l.hasAim = true; strike(t, 30 * b.damageMul, norm(t.p - at)); sfx(S_CHOMP, at, 1.1f);
            if (t.kind == 0) for (size_t k = 0; k < b.bp.size(); k++) if (b.lp[k].alive) b.lp[k].hp = tmin(b.lp[k].maxHp, b.lp[k].hp + 5); } break;
        case P_TENTACLE: if (l.cd <= 0 && findTarget(at, wd, 6.2f, true, t)) { l.cd = .85f; l.anim = 1; l.aim = t.p; l.hasAim = true; strike(t, 11 * b.damageMul, norm(t.p - at)); sfx(S_WHOOSH, at, .7f, 1.6f); } break;
        case P_SPINE: if (l.cd <= 0) { l.cd = .25f; vec3 tip = at + wd * .7f; for (auto& m : G.men) if (m.alive && len(m.p + V(0, 1, 0) - tip) < 2.5f) { hurtHuman(m, 5 * b.damageMul, norm(m.p - tip)); l.anim = 1; } } break;
        case P_HORN: if (b.lungeT > 0) { vec3 tip = at + wd * 1.0f; for (auto& m : G.men) if (m.alive && m.hitCd <= 0 && len(m.p + V(0, 1, 0) - tip) < 2.7f) { m.hitCd = .5f; hurtHuman(m, 40 * b.damageMul, norm(b.vel + V(0, 2, 0))); l.anim = 1; } } break;
        case P_EYE: { l.hasAim = false; float bd = 30; for (auto& m : G.men) if (m.alive) { float d = len(m.p - at); if (d < bd) { bd = d; l.aim = m.p + V(0, 1.5f, 0); l.hasAim = true; } } } break;
        default: break; }
    }
    // a lunge tramples
    if (b.lungeT > 0) for (auto& m : G.men) if (m.alive && m.hitCd <= 0 && lenXZ(m.p - b.pos) < b.radius + .6f) { m.hitCd = .5f; hurtHuman(m, 18 + b.mass, norm(flat(m.p - b.pos) + V(0, .5f, 0))); }
    // living ground mends flesh
    float k = corrAt(b.pos.x, b.pos.z); if (k > .4f) for (size_t i = 0; i < b.bp.size(); i++) if (b.lp[i].alive) b.lp[i].hp = tmin(b.lp[i].maxHp, b.lp[i].hp + 2.5f * dt);
}

// Standing on the Pit or a flesh node: lost parts grow back and carried skulls are fed to it.
static float g_regrowT = 0;
static int nodeUnder(vec3 p) { for (size_t i = 0; i < G.nodes.size(); i++) if (G.nodes[i].alive && lenXZ(G.nodes[i].p - p) < (i == 0 ? 15.0f : 9.0f)) return (int)i; return -1; }
static void nodeService(float dt) {
    Beast& b = B_; if (b.dead) return; int n = nodeUnder(b.pos); if (n < 0) return;
    if (b.skulls > 0) { G.bank += b.skulls; G.deposited += b.skulls; msg(V(1, .85f, .5f), "THE PIT DRINKS %d SKULL%s.", b.skulls, b.skulls > 1 ? "S" : ""); sfx(S_DEPOSIT, b.pos, 1.0f); glowPuff(G.nodes[n].p + V(0, 2, 0), 20 + b.skulls * 3, V(.9f, .2f, .15f)); b.skulls = 0; }
    for (size_t i = 0; i < b.bp.size(); i++) if (b.lp[i].alive) b.lp[i].hp = tmin(b.lp[i].maxHp, b.lp[i].hp + 30 * dt);
    g_regrowT -= dt; if (g_regrowT > 0) return; g_regrowT = .3f;
    std::vector<bool> alive(b.bp.size()); for (size_t k = 0; k < b.bp.size(); k++) alive[k] = b.lp[k].alive;
    for (size_t i = 0; i < b.bp.size(); i++) { if (alive[i]) continue; alive[i] = true; std::vector<bool> got = connected(b.bp, alive);
        if (got[i]) { LivePart& l = b.lp[i]; l.alive = true; l.hp = l.maxHp; l.hurt = 0; l.cd = 0; if (b.bp[i].t == P_LEG) { vec3 hip = mul(b.B, cellL(b.bp[i])); l.foot = onGround(hip); l.knee = hip; l.stepping = false; }
            sfx(S_GROW, mul(b.B, cellL(b.bp[i])), .8f); glowPuff(mul(b.B, cellL(b.bp[i])), 6, V(.8f, .15f, .15f)); return; }
        alive[i] = false; }
}
