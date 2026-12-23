// bot.h - plays the game for the balance tests. It sees what is on the screen, runs where it is emptiest and jumps what can be jumped.
#pragma once
#include "game.h"

struct Bot {
    float skill = 1; // 1: rarely misses anything. .5: somebody on their third night
    u32 r = 5;
    float think = 0, jumpT = 0;
    vec3 go = V(0, 0, 0);
    bool dash = false, jump = false;
    float yaw = 0, pitch = 0, wantYaw = 0, wantPitch = 0;
    bool seesOne = false;

    float cost(Game& g, vec3 p, float ahead) {
        float c = 0;
        for (const Mob& e : g.mobs) {
            if (e.dead) continue;
            vec3 q = e.p + e.v * (ahead * .8f), d = delta(p, q);
            float dy = d.y;
            d.y = 0;
            float L = len(d) - Game::rad(e);
            if (L > 14 || (FOES[e.kind].fly > 3 && dy < -4)) continue;
            float w = e.kind >= BOSS0 ? 5.0f : 1.0f;
            c += w * (L > 4 ? .35f : 1) / (tmax(L, .15f) * tmax(L, .15f) + .15f);
            if (e.kind == E_TROLLEY && e.st >= 1 && e.st <= 2) {
                float u = dot(d, e.aim), s = fabsf(d.x * e.aim.z - d.z * e.aim.x);
                if (u > 0 && u < 16 && s < 1.6f) c += 6 * skill;
            }
            if (e.kind == E_VAN && e.st >= 1 && e.st <= 2) {
                float u = dot(d, e.aim), s = fabsf(d.x * e.aim.z - d.z * e.aim.x);
                if (u > -1 && u < 26 && s < 3.0f) c += 14 * skill;
            }
            if (e.kind == E_LAMPER && e.st == 1 && len(delta(p, e.aim)) < 2.5f) c += 6 * skill;
            if (e.kind == E_BROLLY && (e.st == 1 || e.st == 2) && len(delta(p, e.aim)) < 2.0f) c += 7 * skill;
            if ((e.kind == E_SAUCER && e.st) || (e.kind == E_IRON) || (e.kind == E_HOSER && e.st)) { // whatever comes down a line
                float u = dot(d, e.aim), s = fabsf(d.x * e.aim.z - d.z * e.aim.x);
                if (u > 0 && u < 13 && s < 1.5f) c += 5 * skill;
            }
            if (e.kind == E_TRAIN) {
                float u = dot(d, e.aim), s = fabsf(d.x * e.aim.z - d.z * e.aim.x);
                if (u > -1 && u < (e.st == 1 || e.st == 4 ? 30.0f : 8.0f) && s < 2.6f) c += 14 * skill;
                if (e.long_)
                    for (int k = 0; k < 4; k++)
                        if (len(delta(p, e.tail[k])) < 2.4f) c += 9 * skill;
            }
            if (e.kind == E_FRIDGE) {
                vec3 f = dirFrom(e.yaw, 0);
                if (e.st == 1 && L < 16 && dot(d, f) > .84f * len(d)) c += 8 * skill;
                if (e.st == 4 && Game::inFall(e, p)) c += 14 * skill;
            }
            if (e.kind == E_CHAND) {
                if ((e.st == 2 || e.st == 5) && len(delta(p, e.aim)) < 5) c += 14 * skill;
                if (e.st == 3)
                    for (int k = 0; k < Game::WALTZ; k++)
                        if (len(delta(p, Game::waltzAt(e, k))) < 2.2f) c += 8 * skill;
            }
            if (e.kind == E_TV && e.st == 1 && e.st_t > .7f) {
                float u = dot(d, e.aim), s = fabsf(d.x * e.aim.z - d.z * e.aim.x);
                if (u > 0 && s < 1.2f) c += 6 * skill;
            }
        }
        for (const Zone& z : g.zones)
            if (z.me || (z.kind == ZN_BLAST && z.life < 0)) {
                vec3 d = delta(p, z.p);
                d.y = 0;
                if (z.kind == ZN_STRING) {
                    vec3 a = dirFrom(z.seed, 0);
                    if (z.t < z.delay + .05f && fabsf(d.x * a.z - d.z * a.x) < 1.1f) c += 10 * skill;
                    continue;
                }
                if (len(d) < z.r + .7f) c += (z.kind == ZN_BLAST ? 12 : 5) * skill;
            }
        for (const Lob& l : g.lobs)
            if (l.then != -3) {
                vec3 d = delta(p, l.b);
                d.y = 0;
                if (len(d) < l.r + .6f) c += 7 * skill;
            }
        return c;
    }
    Input play(Game& g, float dt) {
        Input in = {};
        in.pitch = -.05f;
        think -= dt;
        jumpT -= dt;
        const Game::Player& me = g.me;
        if (think <= 0) {
            think = lerpf(.22f, .06f, skill);
            float best = 1e9f;
            vec3 want = V(0, 0, 0);
            // what is worth walking to
            float wb = 0;
            for (const Pick& q : g.picks) {
                vec3 d = delta(q.p, me.pos);
                d.y = 0;
                float L = len(d), v = q.kind == PK_CASE ? 80 : q.kind == PK_BOX ? 60 : q.kind == PK_BURGER ? (me.hp < me.maxHp * .6f ? 40.0f : 0.0f) : q.kind == PK_MAGNET ? 14 : q.kind == PK_COIN ? 1.5f : (float)tmin(q.val, 12);
                if (L > (q.kind == PK_BOX || q.kind == PK_CASE ? 90 : 32)) continue;
                v /= L + 3;
                if (v > wb) wb = v, want = norm(d);
            }
            for (const Spot& s : g.spots)
                if (s.kind == SP_VEND && s.state && me.coins >= g.vendPrice() && len(delta(s.p, me.pos)) < 30 && me.hp < me.maxHp * .8f) want = norm(delta(s.p, me.pos)), wb = 6;
            int n = 0;
            for (int k = 0; k <= 16; k++) {
                vec3 d = k == 16 ? V(0, 0, 0) : dirFrom(k * PI / 8, 0), p = me.pos + d * 2.6f, p2 = me.pos + d * 6;
                float c = cost(g, p, .35f) + .7f * cost(g, p2, .8f);
                if (k < 16) {
                    if (!g.land.walk(p.x, p.z)) c += 9;
                    if (!g.land.walk(p2.x, p2.z)) c += 2.5f;
                    c -= dot(d, want) * tmin(1.4f, .45f + wb * .6f) * (wb > 0) + dot(d, go) * .15f;
                } else
                    c += .8f;
                if (c < best) best = c, go = d, n = k;
            }
            (void)n;
            // aim at whatever is closest, or at the boss
            float bd = 55;
            seesOne = false;
            for (const Mob& e : g.mobs) {
                float L = len(delta(e.p, me.pos)) - (e.kind >= BOSS0 ? 9.0f : 0);
                if (e.dead || L >= bd) continue;
                float wr;
                vec3 o = g.eye(), t = delta(rnd01(r) < .3f * skill ? Game::weakAt(e, wr) : Game::mid(e), o);
                if (!g.land.sees(o, o + t)) continue;
                float D = len(t), v = g.hand.at == AR_SLING ? 72.0f : 1000.0f;
                t += e.v * (D / v);
                if (g.hand.at == AR_SLING) t.y += 4.5f * (D / v) * (D / v) - .7f * D / v;
                float miss = lerpf(.075f, .028f, skill);
                bd = L, seesOne = true;
                wantYaw = yawOf(t) + (rnd01(r) - .5f) * 2 * miss, wantPitch = pitchOf(t) + (rnd01(r) - .5f) * 2 * miss;
            }
            int near_ = 0;
            for (const Mob& e : g.mobs) near_ += !e.dead && Game::gap(e, me.pos + V(0, .8f, 0)) < 1.3f;
            dash = near_ >= 2 && me.dashes > 0 && rnd01(r) < .5f + .5f * skill;
            for (const Mob& e : g.mobs) {
                if (e.dead) continue;
                if (e.kind == E_SOCK && e.st == 1 && me.dashes > 0 && rnd01(r) < .12f * skill) dash = true;
                if ((((e.kind == E_TROLLEY || e.kind == E_VAN) && e.st == 2) || (e.kind == E_TRAIN && e.st == 4)) && len(delta(e.p, me.pos)) < 6 && rnd01(r) < skill) dash = true;
            }
        }
        jump = false;
        for (const Ring& q : g.rings)
            if (q.dmg > 0 && !q.hit) {
                vec3 d = delta(me.pos, q.p);
                d.y = 0;
                float gapT = (len(d) - q.r) / q.v;
                if (gapT > 0 && gapT < .22f && jumpT <= 0 && rnd01(r) < .55f + .45f * skill) jump = true, jumpT = .4f;
            }
        for (const Mob& e : g.mobs)
            if (e.kind == E_CLOCK && e.st == 1 && e.st_t > .7f && jumpT <= 0)
                for (int k = 0; k < 2; k++) {
                    float a = wrapAngle((k ? -e.aim.x * .6f + 1 : e.aim.x) - yawOf(delta(me.pos, e.p)));
                    if (fabsf(a) < .22f && len(delta(me.pos, e.p)) < 17) jump = true, jumpT = .5f;
                }
        // the gun: a wrist that needs a moment to get there
        float k = tmin(1.0f, dt * lerpf(6, 13, skill)), off = wrapAngle(wantYaw - yaw);
        yaw = wrapAngle(yaw + off * k);
        pitch += (wantPitch - pitch) * k;
        const Hand& h = g.hand;
        bool on = seesOne && fabsf(off) < .10f;
        if (h.at == AR_SLING)
            in.fire = seesOne && !(h.draw >= 1 && on);
        else
            in.fire = on;
        if (h.load > 0 && !h.tried) in.load = 1 - h.load / h.loadT > .52f && rnd01(r) < .12f * skill;
        in.pitch = pitch;
        in.yaw = yaw;
        in.jump = jump;
        in.dash = dash;
        dash = false;
        vec3 f = V(sinf(yaw), 0, -cosf(yaw)), rt = V(cosf(yaw), 0, sinf(yaw));
        in.my = dot(go, f);
        in.mx = dot(go, rt);
        in.use = g.nearSpot >= 0 && g.spots[g.nearSpot].kind == SP_VEND && me.coins >= g.vendPrice() && me.hp < me.maxHp * .8f;
        return in;
    }
    void pick(Game& g) { // first weapons, then what turns them into something better
        float bs = -1;
        int b = 0;
        for (size_t i = 0; i < g.cards.size(); i++) {
            const Card& c = g.cards[i];
            float s = rnd01(r) * lerpf(4, 1, skill);
            if (c.type == 0) {
                const WSlot* w = g.gun(c.id);
                s += w ? 3 + w->lvl * .35f : g.guns.size() < 4 ? 4 : 1.5f;
            } else if (c.type == 1) {
                bool pair = false;
                for (const WSlot& w : g.guns) pair |= WEAPS[w.id].pair == c.id;
                s += (pair && !g.pass[c.id] ? 3.6f : 1.4f) + (c.id == PS_SAUCE || c.id == PS_COFFEE || c.id == PS_BAG ? 1.2f : 0);
            }
            if (c.type == 4) s += c.id == OV_DMG ? 1.3f : c.id == OV_HP ? .8f : .3f;
            if (s > bs) bs = s, b = (int)i;
        }
        g.choose(b);
    }
};
