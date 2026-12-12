// people.h - the villagers, their soldiers, their huts, and the warbands they send against the flesh.
#pragma once
#include "beast.h"

static float g_fullMsgT = 0;

static void hurtHuman(Human& m, float dmg, vec3 dir) {
    if (!m.alive) return; m.hp -= dmg; m.push += flat(dir) * tmin(dmg * .25f, 9.0f); vec3 chest = m.p + V(0, 1.2f, 0);
    blood(chest, dir, 6 + (int)(dmg * .4f), 3.5f); if (m.type == H_KNIGHT) sparks(chest, 4);
    if (m.type == H_VILLAGER) m.state = HS_FLEE; else if (m.state != HS_COWER) m.state = HS_FIGHT;
    if (m.hp > 0) { if (m.scream <= 0 && rnd() < .5f) { sfx(S_SCREAM, chest, .5f, rnd(.9f, 1.3f)); m.scream = 2; } return; }
    m.alive = false; m.deadT = 0; m.fall = 0; m.yaw = yawOf(dir) + PI; G.kills++;
    m.headless = true; dropSkull(m.p + V(0, 1.65f, 0), dir * 3 + V(rnd(-1, 1), rnd(5, 8), rnd(-1, 1)));
    blood(m.p + V(0, 1.5f, 0), V(0, 1, 0), 40, 5.5f, .14f); splat(m.p, rnd(1, 1.8f)); sfx(S_SCREAM, chest, .8f, rnd(.8f, 1.2f)); sfx(S_SQUELCH, chest, .9f);
    if (dmg > 25 && rnd() < .5f) { chunk(M_CUBE, chest, dir * 6 + V(0, 4, 0), V(.2f, .7f, .2f), V(.6f, .5f, .4f), 1); }
}
static void damageHut(Hut& h, float dmg, vec3 at) {
    if (!h.alive) return; h.hp -= dmg; vec3 wood = h.stone ? V(.55f, .53f, .5f) : V(.45f, .32f, .2f);
    dust(at, 3, .6f, wood * 1.2f); for (int i = 0; i < 2; i++) chunk(M_CUBE, at, rndDir() * 4 + V(0, 4, 0), V(rnd(.15f, .4f), rnd(.1f, .2f), rnd(.3f, .9f)), wood); sfx(h.stone ? S_CLANG : S_THUNK, at, .9f, h.stone ? .5f : 1);
    if (h.hp > 0) return;
    h.alive = false; h.fallT = .001f; sfx(S_CRASH, h.p, 1.5f); G.shake = tmax(G.shake, .5f); dust(h.p + V(0, 1, 0), 25, h.w * .5f, wood);
    for (int i = 0; i < 8; i++) chunk(M_CUBE, h.p + V(rnd(-2, 2), rnd(1, 3), rnd(-2, 2)), rndDir() * 6 + V(0, 5, 0), V(rnd(.2f, .5f), rnd(.15f, .3f), rnd(.6f, 1.6f)), wood);
    if (!h.stone) for (int i = 0; i < 2; i++) { spawnHuman(H_VILLAGER, h.p + V(rnd(-1, 1), 0, rnd(-1, 1)), h.village, -1); G.men.back().state = HS_FLEE; }
    Village& v = G.vil[h.village]; int left = 0; for (auto& o : G.huts) if (o.alive && o.village == h.village) left++;
    if (left == 0 && !v.razed) razeVillage(h.village); else if (!v.razed) msg(V(.9f, .8f, .6f), "%s: %d HOUSE%s LEFT", v.name, left, left == 1 ? "" : "S");
}
static void razeVillage(int vi) {
    Village& v = G.vil[vi]; v.razed = true; G.razedCount++; addNode(v.c, 380, 58, vi); v.node = (int)G.nodes.size() - 1; g_base.clear();
    msg(V(1, .3f, .25f), "%s IS RAZED. THE FLESH TAKES ROOT.", v.name); G.au.ui(S_DEPOSIT, .9f, .8f); G.au.ui(S_ROAR, .5f, .7f); glowPuff(v.c + V(0, 2, 0), 60, V(.9f, .1f, .1f));
    G.bank += 6; msg(V(1, .85f, .5f), "+6 SKULLS FROM THE RUINS");
}
static void nodeDestroyed(int ni) {
    Node& n = G.nodes[ni]; n.alive = false; sfx(S_DEATH, n.p, 1.5f, 1.4f); blood(n.p + V(0, 2, 0), V(0, 1, 0), 80, 8, .2f);
    if (ni == 0) { G.mode = MD_LOSE; G.modeT = 0; G.au.ui(S_DEATH, 1.2f, .7f); return; }
    Village& v = G.vil[n.village]; v.razed = false; v.node = -1; G.razedCount--; g_base.clear();
    for (size_t i = 0; i < G.huts.size();) { if (G.huts[i].village == n.village) G.huts.erase(G.huts.begin() + i); else i++; }
    buildHuts(n.village); populate(n.village, 5); msg(V(1, .5f, .3f), "THEY BURNED THE FLESH AT %s. THEY ARE REBUILDING.", v.name);
}
static int nearestNode(vec3 p) { int best = -1; float bd = 1e9f; for (size_t i = 0; i < G.nodes.size(); i++) { if (!G.nodes[i].alive) continue; float d = lenXZ(G.nodes[i].p - p); if (d < bd) { bd = d; best = (int)i; } } return best; }

static void launchWarband() {
    std::vector<int> c; for (int i = 0; i < NV; i++) if (!G.vil[i].razed) c.push_back(i); if (c.empty()) return;
    int vi = c[rndi((int)c.size())]; Village& v = G.vil[vi]; int tgt = nearestNode(v.c); if (tgt < 0) return;
    int n = tmin(3 + (int)(G.razedCount * 1.5f) + (G.playT > 600 ? 2 : 0), 13);
    for (int i = 0; i < n; i++) { float r = rnd(); int t = r < .5f ? H_SPEAR : r < .78f ? H_ARCHER : H_KNIGHT; if (G.razedCount < 2 && t == H_KNIGHT) t = H_SPEAR; spawnHuman(t, v.c + V(rnd(-6, 6), 0, rnd(-6, 6)), vi, tgt); }
    G.au.ui(S_HORN, .7f); if (tgt == 0) msg(V(1, .6f, .2f), "A WARBAND OF %d MARCHES FROM %s ON THE PIT!", n, v.name);
    else msg(V(1, .6f, .2f), "A WARBAND OF %d MARCHES FROM %s TO BURN %s!", n, v.name, G.vil[G.nodes[tgt].village].name);
}

static void moveHuman(Human& m, vec3 goal, float spd, float dt) {
    vec3 d = flat(goal - m.p); float l = len(d); if (l > .3f) { d = d * (1 / l); m.yaw = wrapAngle(m.yaw + clampf(wrapAngle(yawOf(d) - m.yaw), -8 * dt, 8 * dt)); m.p += d * (spd * tmin(1.0f, l)) * dt; m.anim += spd * dt * 2.2f; }
}
static void updatePeople(float dt) {
    Beast& b = B_; bool hunt = G.mode == MD_RAID && !b.dead;
    for (size_t i = 0; i < G.men.size(); i++) { Human& m = G.men[i];
        if (!m.alive) { m.deadT += dt; m.fall = tmin(1.0f, m.fall + dt * 2.5f); if (m.deadT < 1.5f && rnd() < dt * 20) blood(m.p + rot(xfYaw(V(0, 0, 0), m.yaw, 1, 1, 1), V(0, .25f, -1.5f)), V(0, 1, 0), 1, 3); continue; }
        m.hitCd -= dt; m.stun -= dt; m.atk -= dt; m.scream -= dt; m.t -= dt; m.p += m.push * dt; m.push = m.push * expf(-6 * dt);
        float k = corrAt(m.p.x, m.p.z); if (k > .5f) { m.hp -= (m.type == H_VILLAGER ? 3.0f : 1.2f) * dt * k; if (m.hp <= 0) { hurtHuman(m, 1, V(0, 1, 0)); continue; } }
        vec3 tb = b.pos - m.p; float db = lenXZ(tb); float reach = b.radius + 1.3f;
        if (m.stun > 0) { if (m.state == HS_COWER) { m.anim += dt * 20; continue; } }
        else if (m.state == HS_COWER) m.state = m.type == H_VILLAGER ? HS_FLEE : HS_FIGHT;
        switch (m.type) {
        case H_VILLAGER:
            if (hunt && db < 30) m.state = HS_FLEE; else if (m.state == HS_FLEE && (!hunt || db > 50)) m.state = HS_IDLE;
            if (m.state == HS_FLEE) { vec3 away = hunt ? flat(m.p - b.pos) : V(1, 0, 0); if (k > .2f) away = away + flat(m.p - G.nodes[0].p) * .3f; moveHuman(m, m.p + norm(away) * 5, m.speed * 1.15f, dt); }
            else { if (m.t <= 0) { m.goal = G.vil[m.village].c + V(rnd(-16, 16), 0, rnd(-16, 16)); m.t = rnd(3, 8); } moveHuman(m, m.goal, 1.4f, dt); }
            break;
        case H_ARCHER:
            if (hunt && (db < 48 || (m.band >= 0 && db < 30))) m.state = HS_FIGHT; else if (m.state == HS_FIGHT && (!hunt || db > 70)) m.state = m.band >= 0 ? HS_MARCH : HS_IDLE;
            if (m.state == HS_FIGHT) { m.yaw = yawOf(tb); if (db < 13) moveHuman(m, m.p - norm(flat(tb)) * 4, m.speed, dt); else if (db > 26) moveHuman(m, b.pos, m.speed, dt);
                if (m.atk <= 0 && db < 45) { m.atk = rnd(2.0f, 2.8f); Arrow a; a.p = m.p + V(0, 1.5f, 0); vec3 aim = b.pos + b.vel * (db / 28) + V(rnd(-.8f, .8f), rnd(-.3f, .6f), rnd(-.8f, .8f)); vec3 d = aim - a.p; float T = tmax(.2f, lenXZ(d) / 28);
                    a.v = V(d.x / T, d.y / T + 7 * T, d.z / T); a.life = 8; a.alive = true; a.stuck = false; G.arrows.push_back(a); sfx(S_WHOOSH, a.p, .5f, 2.2f); } }
            break;
        default:   // spearmen and knights
            if (hunt && (db < 36 || (m.band >= 0 && db < 24))) m.state = HS_FIGHT; else if (m.state == HS_FIGHT && (!hunt || db > 60)) m.state = m.band >= 0 ? HS_MARCH : HS_IDLE;
            if (m.state == HS_FIGHT) { if (db > reach - .3f) moveHuman(m, b.pos, m.speed * 1.1f, dt); else { m.yaw = yawOf(tb); m.anim += dt * 2; }
                if (db < reach + .4f && m.atk <= 0) { m.atk = m.type == H_KNIGHT ? 1.1f : 1.3f; hitBeast(m.p + V(0, 1.3f, 0) + norm(flat(tb)) * 1.2f, m.type == H_KNIGHT ? 11.0f : 5.5f); if (m.type == H_KNIGHT) sfx(S_CLANG, m.p, .5f, .8f); } }
            break; }
        if (m.state == HS_IDLE && m.type != H_VILLAGER) { if (m.t <= 0) { m.goal = G.vil[m.village].c + V(rnd(-20, 20), 0, rnd(-20, 20)); m.t = rnd(4, 10); } moveHuman(m, m.goal, 1.5f, dt); }
        if (m.state == HS_MARCH || m.state == HS_SIEGE) {
            if (m.band < 0 || m.band >= (int)G.nodes.size() || !G.nodes[m.band].alive) { m.band = nearestNode(m.p); if (m.band < 0) { m.state = HS_IDLE; continue; } }
            Node& n = G.nodes[m.band]; float dn = lenXZ(n.p - m.p);
            if (dn > 7) { m.state = HS_MARCH; moveHuman(m, n.p, m.speed * .8f, dt); }
            else { m.state = HS_SIEGE; m.yaw = yawOf(n.p - m.p); m.anim += dt * 3; n.hp -= (m.type == H_KNIGHT ? 7.0f : m.type == H_ARCHER ? 2.5f : 4.0f) * dt; n.hurtT = 1; if (rnd() < dt * 1.5f) { blood(n.p + V(0, 1.5f, 0), norm(m.p - n.p), 6, 3); sfx(S_SQUELCH, n.p, .6f); }
                if (n.hp <= 0 && n.alive) { nodeDestroyed(m.band); continue; } }   // that can add people: m is no longer safe to touch
        }
        // bodies don't pass through houses or the beast
        for (auto& h : G.huts) { if (!h.alive) continue; if (lenXZ(h.p - m.p) > 8) continue; vec3 c = hutClosest(h, m.p); vec3 d = flat(m.p - c); float l = len(d); if (l < .45f) { if (l < 1e-3f) d = flat(m.p - h.p), l = tmax(1e-3f, len(d)); m.p += d * ((.45f - l) / l); } }
        if (!b.dead && db < b.radius + .35f && G.mode == MD_RAID) { vec3 d = flat(m.p - b.pos); float l = tmax(1e-3f, len(d)); m.p += d * ((b.radius + .35f - l) / l); }
        m.p.x = clampf(m.p.x, -EDGE, EDGE); m.p.z = clampf(m.p.z, -EDGE, EDGE); m.p.y = groundY(m.p.x, m.p.z);
    }
    for (size_t i = 0; i < G.men.size();) { if (!G.men[i].alive && G.men[i].deadT > 45) { G.men[i] = G.men.back(); G.men.pop_back(); } else i++; }
    // arrows
    for (size_t i = 0; i < G.arrows.size();) { Arrow& a = G.arrows[i]; a.life -= dt;
        if (!a.stuck) { a.v.y -= 14 * dt; a.p += a.v * dt;
            if (!b.dead && G.mode == MD_RAID && lenXZ(a.p - b.pos) < b.radius + .3f && fabsf(a.p.y - b.pos.y) < 2.2f) { hitBeast(a.p, 4.5f); a.life = 0; }
            else if (a.p.y < groundY(a.p.x, a.p.z)) { a.stuck = true; a.life = tmin(a.life, 6.0f); } }
        if (a.life <= 0) { G.arrows[i] = G.arrows.back(); G.arrows.pop_back(); } else i++; }
    // skulls
    g_fullMsgT -= dt;
    for (size_t i = 0; i < G.skullsOnGround.size();) { Pickup& k = G.skullsOnGround[i]; k.t += dt; k.v.y -= 14 * dt; k.p += k.v * dt; float gy = groundY(k.p.x, k.p.z) + .15f;
        if (k.p.y < gy) { k.p.y = gy; k.v = k.v.y < -2 ? V(k.v.x * .5f, -k.v.y * .3f, k.v.z * .5f) : V(0, 0, 0); }
        if (hunt && k.t > .6f && lenXZ(k.p - b.pos) < b.radius + 1.6f) {
            if (b.skulls < b.carry) { b.skulls++; k.alive = false; sfx(S_SKULL, k.p, .8f, rnd(.9f, 1.2f)); }
            else if (g_fullMsgT <= 0) { msg(V(1, .9f, .5f), "YOUR GUTS ARE FULL. BRING THE SKULLS TO THE PIT."); g_fullMsgT = 8; } }
        if (!k.alive || k.t > 240) { G.skullsOnGround[i] = G.skullsOnGround.back(); G.skullsOnGround.pop_back(); } else i++; }
    // huts collapse
    for (auto& h : G.huts) if (!h.alive && h.fallT > 0 && h.fallT < 1) h.fallT = tmin(1.0f, h.fallT + dt * 1.2f);
    if (G.mode != MD_RAID) return;
    // villages replace their dead; and they send warbands
    for (int i = 0; i < NV; i++) { Village& v = G.vil[i]; if (v.razed) continue; v.spawnT += dt; int cap = (v.castle ? 10 : 7) + G.razedCount; if (v.spawnT > 28 && menOf(i) < cap) { v.spawnT = 0; populate(i, 1); } }
    G.warT -= dt; if (G.warT <= 0) { launchWarband(); G.warT = tmax(55.0f, 140.0f - 12.0f * G.razedCount); }
}
