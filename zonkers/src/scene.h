// scene.h - turns the state of a night into things to draw. It never changes the game.
#pragma once
#include "draw.h"
#include "game.h"

struct Scene {
    Draw D;
    struct Pigeon {
        vec3 p, v;
        float t, yaw;
        bool up;
    };
    struct Cat {
        vec3 p;
        float yaw, t, go, walk;
        vec3 col;
    };
    std::vector<Pigeon> pigeons;
    std::vector<Cat> cats;
    float lagX = 0, lagY = 0, bobA = 0, recoil[SLOTS] = {}, py = 0, pp = 0, roll = 0, fovK = 0, hookF = 0;
    u32 r = 77;

    float rn(float a, float b) { return a + (b - a) * rnd01(r); }
    void enter(const Land& l) { // who else is up tonight
        pigeons.clear();
        cats.clear();
        r = l.seed * 7919 + 13;
        if (!r) r = 1;
        for (int k = 0; k < 40; k++) {
            if (l.roads.empty()) break;
            const std::vector<vec3>& rd = l.roads[rnd32(r) % l.roads.size()];
            vec3 c = rd[rnd32(r) % rd.size()];
            for (int i = 0; i < 6; i++) {
                vec3 p = canon(c + V(rn(-2.4f, 2.4f), 0, rn(-2.4f, 2.4f)));
                if (!l.walk(p.x, p.z)) continue;
                p.y = l.ground(p.x, p.z);
                pigeons.push_back({ p, V(0, 0, 0), rn(0, 9), rn(0, 6), false });
            }
        }
        static const vec3 FUR[4] = { { .18f, .17f, .19f }, { .82f, .50f, .24f }, { .75f, .74f, .72f }, { .40f, .36f, .34f } };
        for (int k = 0; k < 60 && cats.size() < 26; k++) {
            vec3 p = V(rn(0, WORLD), 0, rn(0, WORLD));
            if (!l.walk(p.x, p.z) || l.samp(l.town, p.x, p.z) < .35f) continue;
            p.y = l.ground(p.x, p.z);
            cats.push_back({ p, rn(0, 6), 0, 0, 0, FUR[rnd32(r) & 3] });
        }
    }
    void live(const Land& l, vec3 me, float speed, float dt) {
        for (Pigeon& b : pigeons) {
            vec3 d = delta(b.p, me);
            float L = len(d);
            if (L > 90) continue;
            b.t += dt;
            if (!b.up) {
                if (L < 4 + speed * .35f) { // off they go
                    b.up = true;
                    b.t = 0;
                    d.y = 0;
                    b.v = norm(d + V(rn(-2, 2), 0, rn(-2, 2))) * rn(4, 7) + V(0, rn(4, 6), 0);
                }
            } else {
                b.p += b.v * dt;
                b.v.y += (1.2f - b.v.y) * dt * .6f;
                b.yaw = yawOf(b.v);
                if (b.t > 7 && L > 45) { // and back down somewhere else
                    b.up = false;
                    for (int i = 0; i < 8; i++) {
                        const std::vector<vec3>& rd = l.roads[rnd32(r) % l.roads.size()];
                        vec3 p = canon(rd[rnd32(r) % rd.size()]);
                        if (len(delta(p, me)) < 30 || !l.walk(p.x, p.z)) continue;
                        b.p = V(p.x, l.ground(p.x, p.z), p.z);
                        break;
                    }
                }
            }
        }
        for (Cat& c : cats) {
            vec3 d = delta(c.p, me);
            float L = len(d);
            if (L > 90) continue;
            c.t -= dt;
            if (L < 6) c.go = 7, c.yaw = yawOf(d), c.t = 1.5f;
            if (c.t < 0) {
                c.t = rn(2, 6);
                c.go = rnd01(r) < .5f ? 0 : 1.1f;
                c.yaw += rn(-1.5f, 1.5f);
            }
            vec3 n = c.p + dirFrom(c.yaw, 0) * (c.go * dt);
            if (l.walk(n.x, n.z))
                c.p = canon(V(n.x, l.ground(n.x, n.z), n.z));
            else
                c.yaw += 2 * dt + .4f;
            c.walk += c.go * dt * 7;
        }
    }
    void animals(FrameDesc& f) {
        for (const Pigeon& b : pigeons) {
            if (len(delta(b.p, f.view.cam)) > 60) continue;
            float peck = b.up ? 0 : tmax(0.0f, sinf(b.t * 1.7f + b.yaw * 3)) * tmax(0.0f, sinf(b.t * 9)) * .9f;
            Xf m = turned(b.p + V(0, .09f, 0), b.yaw, b.up ? .25f : -peck);
            D.put(f, A_BIRD, m, V(1, 1, 1), MAT_TOY, 0, .4f);
            for (int s = -1; s <= 1; s += 2) {
                float a = b.up ? sinf(b.t * 26) * .9f : -1.25f;
                Xf w = mul(m, turned(V(s * .045f, .045f, 0), 0, 0, s * a));
                D.put(f, A_WING, scaled(w, V((float)s, 1, 1) * (b.up ? 1.0f : .5f)), V(1, 1, 1), MAT_TOY, 0, .4f);
            }
        }
        for (const Cat& c : cats) {
            if (len(delta(c.p, f.view.cam)) > 60) continue;
            Xf m = turned(c.p + V(0, fabsf(sinf(c.walk)) * .02f, 0), c.yaw, 0, sinf(c.walk) * .04f);
            D.put(f, A_CAT, m, c.col, MAT_TOY, 0, .6f);
            D.put(f, A_CATTAIL, mul(m, turned(V(0, .26f, .20f), sinf(f.time * 1.7f + c.yaw) * .5f)), c.col, MAT_TOY, 0, .6f);
        }
    }

    void look(FrameDesc& f, vec3 cam, float yaw, float pitch, float rl, float fov, int w, int h) {
        ViewDesc& v = f.view;
        v.cam = cam;
        v.f = dirFrom(yaw, pitch);
        vec3 a = V(cosf(yaw), 0, sinf(yaw)), b = cross(a, v.f);
        v.r = a * cosf(rl) + b * sinf(rl);
        v.u = b * cosf(rl) - a * sinf(rl);
        v.ty = tanf(fov * .5f);
        v.tx = v.ty * w / h;
        v.zn = .05f;
        v.zf = 900;
        D.H_ = h;
        D.shadowBox(f);
    }
    void camera(FrameDesc& f, Game& g, float dt, float fovDeg, int w, int h, bool moving) {
        const Game::Player& p = g.me;
        float hs = sqrtf(p.vel.x * p.vel.x + p.vel.z * p.vel.z), sp = len(p.vel);
        if (moving) {
            float dy = wrapAngle(p.yaw - py), dp = p.pitch - pp;
            py = p.yaw;
            pp = p.pitch;
            lagX = damp(lagX, clampf(dy * 1.3f, -.10f, .10f), 11, dt);
            lagY = damp(lagY, clampf(dp * 1.3f, -.10f, .10f), 11, dt);
            bobA = damp(bobA, p.ground && !p.slide ? clampf(hs / 8, 0, 1.3f) : 0, 9, dt);
            vec3 rt = V(cosf(p.yaw), 0, sinf(p.yaw));
            roll = damp(roll, clampf(-dot(p.vel, rt) * .0022f, -.05f, .05f) + (p.slide ? .05f : 0), 7, dt);
            fovK = damp(fovK, p.dashT > 0 ? 1 : smooth(9, 26, sp), 7, dt);
            hookF = damp(hookF, p.hooked ? 1.0f : 0.0f, 16, dt);
        }
        vec3 cam = g.eye();
        static float ey = 1.62f;
        ey = moving ? damp(ey, cam.y - p.pos.y, 14, dt) : ey;
        cam.y = p.pos.y + ey + fabsf(sinf(p.bob)) * .05f * bobA - p.land * p.land * .28f;
        float yaw = p.yaw, pit = p.pitch, rl = roll, sh = g.shake * .7f;
        if (sh > 0) {
            yaw += sinf(f.time * 71) * .014f * sh;
            pit += sinf(f.time * 83) * .014f * sh;
            rl += sinf(f.time * 59) * .014f * sh;
        }
        look(f, canon(cam), yaw, pit, rl, fovDeg * PI / 180 * (1 + .16f * fovK), w, h);
    }

    void world(FrameDesc& f, const Land& l) {
        D.town(f, l);
        animals(f);
    }
    // tint of a gem by worth
    static vec3 gemCol(int v) { return v < 3 ? V(.30f, .75f, 1.25f) : v < 10 ? V(.35f, 1.25f, .45f) : v < 40 ? V(1.35f, .55f, 1.15f) : V(1.5f, .85f, .25f); }

    void night(FrameDesc& f, Game& g) {
        const ViewDesc& v = f.view;
        std::vector<FxV>& o = f.fx;
        const Land& l = g.land;
        const vec3 W = V(1, 1, 1);
        for (const Mob& e : g.mobs) {
            if (e.dead) continue;
            float rad = FOES[e.kind].tall * e.size * 1.3f + 1.5f;
            Puppet p = Game::pose(e);
            vec3 rel = delta(e.p, v.cam);
            if (len(rel) > 170) continue;
            D.creature(f, p, rad);
            vec3 fwd = dirFrom(e.yaw, 0), top = rel + V(0, FOES[e.kind].tall * e.size, 0);
            if (e.kind == E_TV && e.st == 1) { // the line it is about to fire along
                vec3 a = rel + V(0, .75f * e.size, 0);
                D.line(o, a, a + e.aim * 24, .03f + .05f * e.act, .03f + .05f * e.act, V(.25f, .9f, 1.3f) * (.3f + .7f * e.act), 0, 1);
            }
            if (e.kind == E_LAMPER && e.st == 1) {
                D.decal(o, v, l, e.aim, 1.8f, 0, V(1.3f, 1.0f, .45f) * (.9f * e.act), 0);
                D.decal(o, v, l, e.aim, 1.8f, 6, V(1.4f, .9f, .3f) * e.act, 0);
                vec3 a = delta(e.p + V(0, 4.1f * e.size, 0) + fwd * (.9f * e.size), v.cam), b = delta(e.aim, v.cam);
                D.line(o, a, b, .12f, 1.5f, V(.5f, .38f, .16f) * (.5f * e.act), 0, 1);
                D.light(f, b + V(0, 1.5f, 0), 7, V(1.2f, .85f, .4f) * e.act);
            }
            if (e.kind == E_BROLLY && (e.st == 1 || e.st == 2)) D.decal(o, v, l, e.aim, 1.5f, 3 + clampf(e.act, 0, .99f), V(1.0f, .25f, .22f), .4f);
            if (e.kind == E_TROLLEY && e.st == 1) {
                for (int k = 1; k < 9; k++) D.decal(o, v, l, e.p + e.aim * (k * 1.5f), .5f, 3 + clampf(e.act * 1.5f - k * .06f, 0, .99f), V(1.0f, .30f, .20f), .35f);
            }
            if (e.kind == E_VAN && e.st == 1) {
                for (int k = 1; k < 14; k++) D.decal(o, v, l, e.p + e.aim * (k * 2.4f), 1.4f, 3 + clampf(e.act * 1.5f - k * .04f, 0, .99f), V(1.0f, .30f, .20f), .35f);
            }
            if (e.kind == E_KING && e.st == 1) D.decal(o, v, l, e.p, 3, 6, V(1.2f, .4f, .3f), 0);
            if (e.kind == E_HOOVER && e.act > .1f || e.kind == E_HOUSE && e.st == 1) { // air on its way in
                float R = e.kind == E_HOUSE ? 24.0f : 10.0f, hgt = e.kind == E_HOUSE ? 4.5f : .5f;
                for (int k = 0; k < 18; k++) {
                    float q = 1 - fmodf(e.t * 1.1f + k * .173f, 1.0f), a = (hash2(k, 5, 9) % 100 / 100.0f - .5f) * 1.1f, y = (hash2(k, 6, 9) % 100 / 100.0f) * 2.2f;
                    vec3 d = rotAxis(fwd, V(0, 1, 0), a * q), s = rel + V(0, hgt + (y - 1) * q, 0) + d * (R * q + 1);
                    D.line(o, s, s + d * (.06f * R), .015f, .03f, V(.55f, .62f, .75f) * (e.act * (1 - q) + .1f), 0, 1);
                }
            }
            if (e.kind == E_CLOCK && e.st == 1) { // the hands, knee-high
                for (int k = 0; k < 2; k++) {
                    float a = k ? -e.aim.x * .6f + 1 : e.aim.x, L = k ? 11.0f : 17.0f;
                    D.put(f, Z_CLOCKHAND, scaled(turned(e.p + V(0, .55f, 0), a), V(1.6f, 1.6f, L / tmax(.1f, models().reach[Z_CLOCKHAND]))), e.act < 1 ? V(1, .8f, .7f) : W, MAT_TOY, .25f * (1 - e.act), 20);
                    vec3 d = dirFrom(a, 0), b = rel + V(0, .55f, 0);
                    D.line(o, b, b + d * L, .10f, .22f, V(1.2f, .35f, .2f) * (.4f + .3f * e.act), 0, 1);
                }
            }
            if (e.stun > 0) // seeing stars
                for (int k = 0; k < 4; k++) {
                    float a = e.t * 5 + k * PI / 2;
                    D.disc(o, v, top + V(cosf(a) * .4f * e.size, .25f, sinf(a) * .4f * e.size), .07f, 0, V(1.4f, 1.1f, .3f), 0);
                }
            if (e.haste > 0 && e.kind != E_RINGER) D.disc(o, v, rel + V(0, .5f, 0), .8f * e.size, 0, V(.35f, .10f, .05f), 0);
            if (e.elite) D.light(f, rel + V(0, 1, 0), 5, V(1.0f, .75f, .25f));
            if (e.kind >= BOSS0) D.light(f, rel + V(0, 3, 0) + fwd * 3, 16, e.kind == E_HOUSE ? V(1.3f, .55f, .22f) : V(.9f, .55f, .35f));
        }
        for (const Corpse& c : g.corpses) {
            Puppet p = Game::pose(c.m);
            p.flash = tmax(0.0f, .6f - c.age * 3);
            p.elite = false;
            float s = c.m.kind >= BOSS0 ? 1 : 1 - smooth(.35f, .7f, c.age);
            p.size *= tmax(.02f, s);
            p.pitch = c.m.kind >= BOSS0 ? clampf(c.tip * .05f, -.3f, .3f) : c.tip;
            D.creature(f, p, FOES[c.m.kind].tall * c.m.size + 2);
        }
        for (const Shot& s : g.shots) {
            float yaw = yawOf(s.v), pit = pitchOf(s.v);
            vec3 rel = delta(s.p, v.cam);
            switch (s.kind) {
            case SH_NAIL: {
                D.put(f, W_NAIL, scaled(turned(s.p, yaw, pit), W * 1.5f), W, MAT_TOY, .3f, .5f);
                vec3 d = norm(s.v);
                D.line(o, rel - d * tmin(1.6f, s.age * 52), rel, .004f, .028f, s.evo ? V(1.4f, .5f, .2f) : V(1.1f, .85f, .45f), 0, 1);
                break;
            }
            case SH_PLATE: D.put(f, W_PLATE, scaled(turned(s.p, s.spin + s.age * 16, 0, .15f), W * (s.r / .24f * clampf(len(delta(s.p, g.eye())) * .16f, .3f, 1))), W, MAT_TOY, 0, 1); break;
            case SH_SHARD: D.put(f, W_SHARD, turned(s.p, s.spin + s.age * 14, s.age * 11), W, MAT_TOY, 0, .4f); break;
            case SH_BALL: {
                vec3 ax = norm(V(-s.v.z, 0, s.v.x)) * -1.0f;
                Xf m = xfIdent();
                m.x = rotAxis(m.x, ax, -s.spin);
                m.y = rotAxis(m.y, ax, -s.spin);
                m.z = rotAxis(m.z, ax, -s.spin);
                m.t = s.p;
                D.put(f, W_BOWL, scaled(m, W * (s.r / .22f * tmin(1.0f, .25f + s.age * 2.5f))), W, MAT_TOY, 0, 1.5f);
                break;
            }
            case SH_PIN: D.put(f, W_PIN, turned(s.p, s.spin, sinf(s.age * 22) * .3f * (s.life < .6f)), W, MAT_TOY, s.life < .4f ? .5f : 0, 1); break;
            case SH_ROCKET:
                D.put(f, W_ROCKET, scaled(turned(s.p, yaw, pit), W * clampf(len(delta(s.p, g.eye())) * .14f, .3f, 1)), W, MAT_TOY, 0, 1);
                D.disc(o, v, rel, .35f, 0, V(1.4f, .7f, .25f), 0);
                break;
            case SH_SPARK: D.disc(o, v, rel, .28f, 0, V(1.5f, .8f, 1.1f), 0); break;
            case SH_PAINT: D.put(f, W_PAINT, turned(s.p, s.spin, s.spin * .7f), W, MAT_TOY, 0, 1); break;
            case SH_BEE: D.put(f, W_BEE, scaled(turned(s.p, yaw, pit * .5f, sinf(s.age * 40) * .15f), W * clampf(len(delta(s.p, g.eye())) * .28f, .4f, 1.5f)), W, MAT_TOY, 0, .5f); break;
            }
        }
        for (const Bird& b : g.birds) {
            float in = clampf(b.life * 3, 0, 1);
            D.put(f, W_FLAMINGO, scaled(turned(b.p, b.yaw, -b.peck * .9f, sinf(f.time * 3 + b.life) * .05f), W * (1.25f * in)), W, MAT_TOY, 0, 2);
        }
        for (const WSlot& s : g.guns)
            if (s.id == WP_RECORD && (s.active > 0 || s.evo)) {
                WS w = g.stat(s);
                for (int ring = 0; ring < 1 + s.evo; ring++)
                    for (int k = 0; k < w.n; k++) {
                        vec3 c = g.recordAt(s, w, k, ring);
                        D.put(f, W_RECORD, scaled(turned(c, f.time * 9, 0, .22f), W * (1.35f * w.area)), W, MAT_TOY, 0, 1);
                        D.disc(o, v, delta(c, v.cam), .55f * w.area, 0, V(.25f, .12f, .04f), 0);
                    }
            }
        for (const Pick& q : g.picks) {
            vec3 rel = delta(q.p, v.cam);
            float d = len(rel), h = .06f * sinf(f.time * 3 + q.p.x), a = f.time * 2 + q.p.z;
            if (d > 80) continue;
            vec3 p = q.p + V(0, h, 0);
            if (q.kind == PK_GEM) {
                vec3 c = gemCol(q.val);
                float s = q.val < 3 ? 1.0f : q.val < 10 ? 1.25f : q.val < 40 ? 1.6f : 2.0f;
                D.put(f, I_GEM, scaled(turned(p, a), W * s), c, MAT_TOY, 0, .6f);
                if (d < 40) D.disc(o, v, delta(p, v.cam), .32f * s, 0, c * .22f, 0);
            } else if (q.kind == PK_COIN)
                D.put(f, I_COIN, scaled(turned(p, a), W * 1.3f), W, MAT_TOY, 0, .6f);
            else if (q.kind == PK_BURGER) {
                D.put(f, I_BURGER, scaled(turned(p, a), W * 1.5f), W, MAT_TOY, 0, .8f);
                D.disc(o, v, delta(p + V(0, .15f, 0), v.cam), .8f, 0, V(.30f, .18f, .06f), 0);
            } else if (q.kind == PK_MAGNET) {
                D.put(f, P_MAGNET, scaled(turned(p + V(0, .1f, 0), a), W * 1.6f), W, MAT_TOY, 0, .8f);
                D.disc(o, v, delta(p, v.cam), .9f, 0, V(.35f, .08f, .10f), 0);
            } else {
                box(f, q.p - V(0, .28f, 0), a * .3f, .25f + .1f * sinf(f.time * 5));
                for (int k = 0; k < 2; k++) { // a beam you can see from two streets off
                    vec3 b = delta(q.p, v.cam);
                    D.line(o, b, b + V(0, 26, 0), .55f - k * .35f, .30f - k * .2f, V(1.1f, .75f, .25f) * (.30f + .3f * k), 0, 1);
                }
                D.light(f, delta(q.p, v.cam) + V(0, 1, 0), 8, V(1.2f, .85f, .35f));
            }
        }
        for (const Spot& s : g.spots) {
            vec3 rel = delta(s.p, v.cam);
            if (len(rel) > 130) continue;
            if (s.kind == SP_VEND) {
                D.put(f, I_VENDING, turned(s.p, s.yaw), s.state ? W : W * .5f, MAT_TOY, 0, 3);
                if (s.state) D.light(f, rel + V(0, 1.3f, 0) + dirFrom(s.yaw, 0) * 1.0f, 7, V(.9f, .75f, .55f));
            } else if (s.kind == SP_PHONE) {
                float ring = s.state == 0 && fmodf(s.t, 3.0f) < 1.1f ? sinf(s.t * 60) * .012f : 0;
                D.put(f, I_PHONE, turned(s.p + V(ring, 0, ring), s.yaw, 0, ring), s.state == 2 ? W * .5f : W, MAT_TOY, 0, 3);
                if (s.state < 2) D.light(f, rel + V(0, 1.7f, 0), 7, V(.45f, .70f, 1.0f));
                if (ring != 0) D.disc(o, v, rel + V(0, 2.6f, 0), .8f + 10 * fabsf(ring), 6, V(.5f, .8f, 1.2f), 0);
            } else if (s.state == 1) { // a hydrant that lost its head
                float k = smooth(14, 12, s.t);
                for (int i = 0; i < 26; i++) {
                    float q = fmodf(f.time * 1.6f + i * .0385f, 1.0f), a = i * 2.4f, y = q < .5f ? sinf(q * PI) : 1 - (q - .5f) * (q - .5f) * 4;
                    vec3 p = rel + V(cosf(a) * q * q * 1.1f, y * 4.6f * k, sinf(a) * q * q * 1.1f);
                    D.disc(o, v, p, .22f + q * .4f, 5 + fmodf(i * .17f, .95f), V(.55f, .68f, .80f) * (.5f * (1 - q * .6f)), .4f * (1 - q));
                }
                D.decal(o, v, l, s.p, 2.2f, 4 + .3f, V(.10f, .14f, .20f), .5f);
            }
        }
        for (const Zone& z : g.zones) {
            float a = z.life > 0 ? smooth(z.life, z.life - .5f, z.t) : 1, in = smooth(0, .15f, z.t);
            if (z.kind == ZN_BLAST) D.decal(o, v, l, z.p, z.r, 3 + clampf(z.t / z.delay, 0, .99f), V(1.1f, .25f, .18f), .5f);
            if (z.kind == ZN_PAINT) D.decal(o, v, l, z.p, z.r * in, 4 + z.seed, V(.22f, .62f, .32f) * (a * (.5f + f.air.sky.y)), .92f * a);
            if (z.kind == ZN_ICE) D.decal(o, v, l, z.p, z.r * in, 4 + z.seed, V(.92f, .60f, .70f) * (a * (.5f + f.air.sky.y)), .92f * a);
            if (z.kind == ZN_FIRE) {
                D.decal(o, v, l, z.p, z.r * in, 0, V(1.2f, .45f, .12f) * (.7f * a), 0);
                D.decal(o, v, l, z.p, z.r * in, 6, V(1.2f, .35f, .10f) * a, 0);
                vec3 c = delta(z.p, v.cam);
                for (int k = 0; k < 7; k++) {
                    float q = fmodf(f.time * 1.4f + k * .143f + z.seed, 1.0f), b = k * 2.4f + z.seed * 9;
                    D.disc(o, v, c + V(cosf(b) * z.r * .55f, .1f + q * 1.1f, sinf(b) * z.r * .55f), .32f * (1 - q * .6f), 0, V(1.5f, .6f, .15f) * ((1 - q) * a), 0);
                }
                D.light(f, c + V(0, .8f, 0), 6, V(1.3f, .6f, .2f) * a);
            }
        }
        for (const Lob& q : g.lobs) {
            float s = q.mesh == I_GEM ? 3.0f : q.mesh == Z_TOAST ? 1.6f : q.mesh == I_COIN ? 1.8f : 1.1f;
            vec3 tint = q.mesh == I_GEM ? V(1.2f, .75f, .85f) : q.mesh == I_COIN ? V(1.2f, .5f, .2f) : W;
            D.put(f, q.mesh, scaled(turned(q.p, q.spin, q.mesh == Z_BOMB ? 0 : q.spin * .7f), W * s), tint, MAT_TOY, q.mesh == Z_BOMB && sinf(q.t * 40) > 0 ? .5f : 0, 2);
            if (q.mesh == I_COIN) D.disc(o, v, delta(q.p, v.cam), .8f, 0, V(1.4f, .6f, .2f), 0);
            bool mine = q.then != -3;
            D.decal(o, v, l, q.b, q.r, 3 + clampf(q.t / q.T, 0, .99f), mine ? V(1.1f, .28f, .18f) : V(.35f, .8f, 1.1f), .45f);
        }
        for (const Ring& q : g.rings) {
            float a = 1 - q.r / q.maxR;
            bool bad = q.dmg > 0;
            if (q.r <= .3f) continue;
            vec3 c = bad ? V(1.4f, .45f, .25f) : V(.8f, .8f, 1.0f);
            const int N = 40;
            vec3 b = delta(q.p, v.cam); // a low wall, so you can see what to jump over
            for (int i = 0; i < N; i++) {
                float a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N;
                vec3 p0 = V(cosf(a0) * q.r, 0, sinf(a0) * q.r), p1 = V(cosf(a1) * q.r, 0, sinf(a1) * q.r);
                p0.y = l.ground(q.p.x + p0.x, q.p.z + p0.z) - q.p.y;
                p1.y = l.ground(q.p.x + p1.x, q.p.z + p1.z) - q.p.y;
                vec3 up = V(0, bad ? .65f : .35f, 0);
                D.quad(o, b + p0, b + p1, b + p1 + up, b + p0 + up, 2, c * ((bad ? .45f : .2f) * (.4f + a)), 0);
            }
            D.decal(o, v, l, q.p, q.r, 6, c * (.4f + .6f * a), 0, .08f);
        }
        for (const Pulse& q : g.pulses)
            if (q.r > .2f) {
                float a = 1 - q.r / q.maxR;
                D.decal(o, v, l, q.p, q.r, 6, V(.9f, .4f, 1.3f) * (.25f + a), 0, .12f);
                D.decal(o, v, l, q.p, q.r, 0, V(.35f, .12f, .5f) * (a * .5f), 0, .10f);
            }
        for (const Part& q : g.parts) {
            float t = q.age / q.life, s = q.size + q.grow * q.age;
            vec3 rel = delta(q.p, v.cam);
            if (!D.visible(v, rel, s + .5f)) continue;
            if (q.shape == -1)
                D.line(o, rel, rel - q.v * .035f, s * (1 - t), s * .2f, q.col * (1 - t), 0, 1);
            else if (q.shape == 2) { // a crumb
                float a = q.age * 9 + q.size * 90;
                vec3 x = (v.r * cosf(a) + v.u * sinf(a)) * (s * (1 - t * t)), y = (v.u * cosf(a) - v.r * sinf(a)) * (s * .7f * (1 - t * t));
                vec3 lit = (f.air.sky + f.air.keyCol * .5f) * 1.2f;
                D.quad(o, rel - x - y, rel + x - y * .6f, rel + x * .8f + y, rel - x + y, 2, V(q.col.x * lit.x, q.col.y * lit.y, q.col.z * lit.z), 1);
            } else if (q.shape == 5) {
                vec3 c = V(q.col.x * f.air.sky.x, q.col.y * f.air.sky.y, q.col.z * f.air.sky.z) * 1.6f;
                float a = q.a * (1 - t);
                D.disc(o, v, rel, s, 5 + fmodf(q.life * 7, .95f), c * a, a);
            } else
                D.disc(o, v, rel, s, 0, q.col * (1 - t), 0);
        }
        for (const Glow& q : g.glows) {
            float t = q.age / q.life;
            vec3 rel = delta(q.p, v.cam);
            D.disc(o, v, rel, q.size * (.6f + .6f * t), 0, q.col * (1 - t), 0);
            if (q.size > .8f) {
                D.disc(o, v, rel, q.size * (.3f + 1.1f * t), 6, q.col * (1 - t), 0);
                D.light(f, rel, q.size * 3.2f, q.col * (1.4f * (1 - t)));
            }
        }
        for (const Trail& q : g.trails) {
            float a = 1 - q.age / q.life;
            vec3 p = delta(q.a, v.cam), e = p + delta(q.b, q.a), d = e - p;
            float L = len(d);
            int n = q.zig ? tmax(3, (int)(L / .8f)) : 1;
            n = tmin(n, 26);
            for (int k = 1; k <= n; k++) {
                vec3 b = p + (e - p) * (1.0f / (n - k + 1));
                if (q.zig && k < n) {
                    u32 h = hash2(k, (int)(f.time * 24), (u32)(q.a.x * 100));
                    b += V((h & 255) / 255.0f - .5f, (h >> 8 & 255) / 255.0f - .5f, (h >> 16 & 255) / 255.0f - .5f) * tmin(1.0f, L * .12f);
                }
                D.line(o, p, b, q.w * a * 2.6f, q.w * a * 2.6f, q.col * (.4f * a), 0, 1);
                D.line(o, p, b, q.w * a, q.w * a, V(1.4f, 1.4f, 1.6f) * a, 0, 1);
                p = b;
            }
        }
        if (g.me.hooked) { // the rope starts at a reel under your chin, not in a hand
            vec3 a = v.f * .55f - v.u * .42f, b = delta(g.me.anchor, v.cam);
            D.line(o, a, b, .010f, .03f, V(.50f, .40f, .26f), 1, 2);
        }
        if (fovK > .25f) // wind past your ears
            for (int k = 0; k < 16; k++) {
                float a = (hash2(k, (int)(f.time * 5 + k * .3f), 1) & 1023) / 1023.0f * 2 * PI, q = fmodf(f.time * 5 + k * .3f, 1.0f);
                vec3 s = v.r * (cosf(a) * 1.5f) + v.u * (sinf(a) * 1.1f) + v.f * (4 - 4 * q);
                D.line(o, s, s + v.f * .8f, .004f, .004f, V(.5f, .55f, .65f) * (fovK - .2f), 0, 1);
            }
    }
    void box(FrameDesc& f, vec3 p, float yaw, float open) {
        Xf m = turned(p, yaw);
        D.put(f, I_BOX, m, V(1, 1, 1), MAT_TOY, 0, 1.5f);
        for (int s = -1; s <= 1; s += 2) D.put(f, I_LID, mul(m, scaled(turned(V(s * -.44f, .51f, 0), s > 0 ? 0 : PI, 0, open * 2.4f), V(1, 1, 1))), V(1, 1, 1), MAT_TOY, 0, 1.5f);
    }
    // What you carry floats along beside you. Nobody is holding it, and that is on purpose.
    void gear(FrameDesc& f, const Game& g) {
        const ViewDesc& v = f.view;
        Xf cam = { v.r, v.u, -v.f, v.cam };
        for (size_t i = 0; i < g.guns.size() && i < (size_t)SLOTS; i++) {
            const WSlot& w = g.guns[i];
            vec3 s = Game::slotAt((int)i);
            float t = f.time + i * 1.7f, side = s.x > 0 ? 1.0f : -1.0f, k = w.kick;
            vec3 p = s + V(-lagX * .8f + sinf(g.me.bob) * .012f * bobA, lagY * -.8f + sinf(t * 1.9f) * .012f + fabsf(cosf(g.me.bob)) * .014f * bobA - g.me.land * .06f, 0);
            float yaw = side * .06f + lagX * .8f, pit = lagY * .6f, rl = -lagX * 1.2f, z = 1;
            int mesh = WEAPS[w.id].mesh;
            switch (w.id) {
            case WP_NAILER:
                p.z += k * .09f;
                pit += k * .22f;
                z = .92f;
                break;
            case WP_PLATES:
                pit += .75f;
                yaw += t * 1.5f + k * 5;
                z = .62f * (1 - .5f * k);
                break;
            case WP_ZAPPER: z = .70f, p.y += k * .03f, rl += sinf(t * 40) * .05f * k; break;
            case WP_BOWL: z = .70f * (1 - .9f * k), pit += t * .4f; break;
            case WP_ROCKET: pit += .9f, p.y += k * .3f, z = .75f * (1 - k * .8f); break;
            case WP_RECORD:
                pit += 1.0f;
                yaw += t * 3;
                z = w.active > 0 ? .20f : .46f;
                break;
            case WP_FLAMINGO: z = .34f * (1 - .8f * k), p.y -= .16f, yaw += PI * .5f * side + .4f; break;
            case WP_BOOMBOX: yaw += PI + side * .5f, z = .48f * (1 + .25f * k); break;
            case WP_PAINT: z = .55f, pit += k * 1.2f, rl += sinf(t * 1.3f) * .1f; break;
            case WP_BEES: z = .60f, rl += sinf(t * 50) * .06f * k; break;
            }
            z *= .68f; // small enough to see past
            Xf m = mul(cam, scaled(turned(p, yaw, pit, rl), V(z, z, z)));
            f.inst[1][mesh].push_back(makeInst(m, V(1, 1, 1), MAT_VIEW, w.evo ? .06f + .05f * sinf(t * 4) : 0, 0, 0));
            if (w.id == WP_BEES)
                for (int b = 0; b < 3; b++) {
                    float a = t * (3 + b) + b * 2;
                    f.inst[1][W_BEE].push_back(makeInst(mul(cam, scaled(turned(p + V(cosf(a) * .16f, .08f + sinf(a * 1.3f) * .06f, sinf(a) * .16f), a + PI), V(.45f, .45f, .45f))), V(1, 1, 1), MAT_VIEW, 0, 0, 0));
                }
        }
    }
};
