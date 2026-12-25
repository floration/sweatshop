// scene.h - turns game state into a FrameDesc.
#pragma once
#include "ui.h"
#include "game.h"

static Inst makeInst(const Xf& m, vec3 tint, float mat, float flash, float texel, float seed) {
    Inst i = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z },
               { tint.x, tint.y, tint.z, 1 },
               { mat, flash, texel, seed } };
    return i;
}
static Xf scaled(Xf m, vec3 s) {
    m.x = m.x * s.x;
    m.y = m.y * s.y;
    m.z = m.z * s.z;
    return m;
}

struct GhostPt {
    int level;
    float t;
    vec3 p;
}; // where you were, so many seconds into a level of today's city

struct Scene {
    int H_;
    float dark = 0; // blackout: how far the street lamps are down
    float px(const ViewDesc& v, float d) { return d * v.ty / (H_ * .5f); }
    float clear(float d) { return expf(-powf(d / HAZE_D, 2.3f)); }
    static void quad(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float shape, vec3 col, float al) {
        FxV q[4] = { { a, -1, -1, shape, col.x, col.y, col.z, al },
                     { b, 1, -1, shape, col.x, col.y, col.z, al },
                     { c, 1, 1, shape, col.x, col.y, col.z, al },
                     { d, -1, 1, shape, col.x, col.y, col.z, al } };
        int ix[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i = 0; i < 6; i++) o.push_back(q[ix[i]]);
    }
    static void disc(std::vector<FxV>& o, const ViewDesc& v, vec3 rel, float r, float shape, vec3 col, float al) {
        vec3 x = v.r * r, y = v.u * r;
        quad(o, rel - x - y, rel + x - y, rel + x + y, rel - x + y, shape, col, al);
    }
    static void line(std::vector<FxV>& o, vec3 a, vec3 b, float wa, float wb, vec3 col, float al, float shape) {
        vec3 s = norm(cross(b - a, (a + b) * .5f));
        quad(o, a - s * wa, a + s * wa, b + s * wb, b - s * wb, shape, col, al);
    }
    bool visible(const ViewDesc& v, vec3 rel, float rad) {
        float z = dot(rel, v.f);
        if (z < -rad) return false;
        float x = fabsf(dot(rel, v.r)), y = fabsf(dot(rel, v.u));
        return x - rad * sqrtf(1 + v.tx * v.tx) < z * v.tx + .01f && y - rad * sqrtf(1 + v.ty * v.ty) < z * v.ty + .01f;
    }

    void world(FrameDesc& f, const Land& l) {
        const ViewDesc& v = f.view;
        for (size_t i = 0; i < l.things.size(); i++) {
            const Thing& t = l.things[i];
            vec3 rel = delta(t.p, v.cam);
            float d2 = rel.x * rel.x + rel.z * rel.z, far_ = t.see > 0        ? t.see
                                                             : t.bound < 1.8f ? 95.0f
                                                             : t.bound < 3.2f ? 120.0f
                                                             : t.bound < 9    ? 190.0f
                                                                              : 252.0f;
            if (d2 > far_ * far_) continue;
            int mesh = t.mesh;
            if (d2 > 60 * 60) mesh = mesh == M_TREE0 ? M_TREE0F : mesh == M_TREE1 ? M_TREE1F : mesh == M_PINE ? M_PINEF : mesh;
            vec3 c = rel;
            if (t.mesh == M_ROCK0 || t.mesh == M_ROCK1) c.y -= t.s.y * .5f;
            if (t.mesh == M_FALL) c.y += t.s.y * .5f;
            if (!visible(v, c, t.bound)) continue;
            Xf m = xfLook(t.p, t.yaw, t.pitch);
            if (t.flip) {
                m.y = -m.y;
                m.x = -m.x;
            }
            f.inst[0][mesh].push_back(makeInst(scaled(m, t.s), t.tint, t.mat, 0, t.tex, t.seed));
        }
        for (size_t i = 0; i < l.lamps.size(); i++) {
            vec3 r = delta(l.lamps[i], v.cam);
            float d = len(r);
            if (d < 130 && visible(v, r, 2)) disc(f.fx, v, r, 1.1f, 0, V(.42f, .28f, .12f) * (clear(d) * (1 - .97f * dark)), 0);
        }
        for (size_t i = 0; i < l.beacons.size(); i++) {
            vec3 r = delta(l.beacons[i], v.cam);
            float d = len(r), b = fmodf(f.time * .7f + i * .37f, 1.0f) < .18f ? 1.0f : .15f;
            if (d < 230 && visible(v, r, 2)) {
                disc(f.fx, v, r, tmax(.35f, px(v, d) * 1.5f), 0, V(1.3f, .25f, .20f) * (b * clear(d * .8f)), 0);
            }
        }
    }
    static vec3 carTint(float seed) {
        static const vec3 T[5] = { V(.95f, .35f, .25f), V(.95f, .80f, .40f), V(.45f, .70f, .80f), V(.85f, .82f, .75f), V(.40f, .42f, .50f) };
        return T[(int)(seed * 7) % 5] * 1.2f;
    }
    // A circle in the air, drawn as short strokes. n: which way it faces.
    void circle(FrameDesc& f, vec3 c, vec3 n, float r, float w, vec3 col, int N, float dash) {
        vec3 u = norm(cross(n, fabsf(n.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), q = cross(n, u);
        for (int i = 0; i < N; i++) {
            float a = 2 * PI * i / N, b = 2 * PI * (i + dash) / N;
            vec3 pa = c + (u * cosf(a) + q * sinf(a)) * r, pb = c + (u * cosf(b) + q * sinf(b)) * r;
            line(f.fx, pa, pb, tmax(w, px(f.view, len(pa))), tmax(w, px(f.view, len(pb))), col, 0, 1);
        }
    }
    void column(FrameDesc& f, vec3 c, float w, vec3 col) {
        line(f.fx, c - V(0, 120, 0), c, w, w, col, 0, 1);
        line(f.fx, c, c + V(0, 90, 0), w, w, col, 0, 1);
    }
    void acts(FrameDesc& f, const Game& g) { // rings, the beacon, meteors, your sidekicks, your lamp in a blackout
        const ViewDesc& v = f.view;
        for (const Meteor& m : g.meteors) {
            float t = clampf(m.t / m.dur, 0, 1);
            vec3 way = m.at - m.from, at = canon(m.from + way * t), c = delta(at, v.cam), d = norm(way);
            float L = len(c);
            Xf x = xfLook(canon(at - d * 1.2f), yawOf(d), pitchOf(d) + PI / 2);
            x.x = rotAxis(x.x, d, f.time * 5);
            x.z = rotAxis(x.z, d, f.time * 5);
            f.inst[0][M_ROCK0].push_back(makeInst(scaled(x, V(1.1f, 2.4f, 1.1f)), V(.75f, .40f, .28f), MAT_ROCK, .25f, 0, m.dur));
            line(f.fx, c - d * 16, c, .1f, 1.5f, V(1.3f, .42f, .12f), 0, 1);
            line(f.fx, c - d * 7, c, .1f, .8f, V(1.5f, 1.0f, .5f), 0, 1);
            disc(f.fx, v, c, tmax(3.0f, px(v, L) * 4), 0, V(1.1f, .38f, .12f), 0);
            vec3 hit = delta(canon(m.at), v.cam) + m.n * .4f; // where it will land: the circle shrinks onto the spot
            float k = .35f + .65f * t;
            for (int i = 0; i < 12; i++) { // and the way there, so you can see one that is going to go through you
                vec3 a = c + (hit - c) * (i / 12.0f), b = c + (hit - c) * ((i + .55f) / 12.0f);
                line(f.fx, a, b, tmax(.05f, px(v, len(a)) * .8f), tmax(.05f, px(v, len(b)) * .8f), V(1.1f, .22f, .08f) * k, 0, 1);
            }
            circle(f, hit, m.n, 8, .10f, V(1.2f, .25f, .10f) * k, 28, .55f);
            circle(f, hit, m.n, 8 * (1 - t), .06f, V(1.4f, .5f, .2f) * k, 20, 1);
            disc(f.fx, v, hit, 5, 0, V(.5f, .10f, .04f) * k, 0);
            if (f.lights.size() < 8 && L < 70) {
                Light l = { c, 22, V(1.1f, .5f, .2f) };
                f.lights.push_back(l);
            }
        }
        for (int i = 0; i < g.petN; i++) {
            vec3 c = delta(g.petPos[i], v.cam);
            Xf x = xfLook(g.petPos[i], g.p.yaw, g.p.pitch * .5f);
            f.inst[0][M_GNAT].push_back(makeInst(scaled(x, V(.28f, .28f, .28f)), V(.7f, .95f, 1.5f), MAT_MODEL, 0, 3, 0));
            disc(f.fx, v, c * .97f, .16f, 0, V(.20f, .45f, .80f), 0);
        }
        if (g.dark > .05f && f.lights.size() < 8) { // enough to see the wall you are about to hit
            Light l = { v.f * 9, 34, V(.40f, .36f, .29f) * g.dark };
            f.lights.push_back(l);
        }
        if (!g.actOn || g.gate || g.level >= LEVELS) return;
        int kind = g.actNow().kind;
        float pu = .5f + .5f * sinf(f.time * 4);
        if (kind == A_RACE)
            for (int q = 0; q < 2; q++) { // the one to go through, and a fainter one after it
                if (q && g.ringN + 1 >= RINGS) break;
                vec3 at = q ? g.ringNext : g.ringPos, c = delta(at, v.cam), n = q ? delta(g.ringNext, g.ringPos) : g.ringDir;
                float k = q ? .35f : 1;
                n = norm(n);
                circle(f, c, n, 6.5f, .30f, V(1.3f, .72f, .24f) * k, 40, 1);
                circle(f, c, n, 5.4f, .12f, V(.9f, .45f, .14f) * (k * (.5f + .5f * pu)), 24, .5f);
                disc(f.fx, v, c, 6, 0, V(.35f, .20f, .07f) * k, 0);
                if (!q) column(f, c, .7f + len(c) * .006f, V(.50f, .30f, .11f));
            }
        if (kind == A_BEACON) {
            vec3 c = delta(g.beaconPos, v.cam);
            bool in = len(delta(g.beaconPos, g.mid())) < BEACON_R;
            float q = g.charge;
            column(f, c, .8f + 1.6f * q + len(c) * .006f, V(.62f, .36f, .12f) * (.5f + .7f * q));
            disc(f.fx, v, c, 1.6f + 4 * q + .4f * pu, 0, V(1.3f, .75f, .28f) * (.5f + .5f * q), 0);
            for (int i = 0; i < 3; i++) // three rings round it make a ball: inside it, it fills
                circle(f, c, i == 0 ? V(0, 1, 0) : i == 1 ? V(cosf(f.time * .3f), 0, sinf(f.time * .3f)) : V(-sinf(f.time * .3f), 0, cosf(f.time * .3f)),
                       BEACON_R, .08f, V(1.0f, .58f, .20f) * (in ? .9f : .4f), 56, in ? 1.0f : .5f);
            if (f.lights.size() < 8 && len(c) < 90) {
                Light l = { c, 40, V(.9f, .55f, .2f) * (.3f + .7f * q) };
                f.lights.push_back(l);
            }
        }
    }
    void enemies(FrameDesc& f, const Game& g) {
        const ViewDesc& v = f.view;
        for (size_t i = 0; i < g.en.size(); i++) {
            const Enemy& e = g.en[i];
            const EDef& k = EDEF[e.type];
            vec3 rel = delta(e.pos, v.cam);
            float d = len(rel);
            if (d > 230) continue;
            Xf m = g.pose(e);
            float s = len(m.x);
            if ((e.type == E_STORM || (e.type == E_SWARM && e.open > 0)) &&
                visible(
                    v, rel,
                    3 * s)) { // the storm's eye, shut or open, and the swarm's heart once its drones are gone. they look at you
                vec3 to = norm(-rel);
                bool storm = e.type == E_STORM, open = e.open > 0;
                Xf q = xfLook(canon(e.pos + to * (s * (storm ? .48f : .78f))), yawOf(to), pitchOf(to));
                float r = s * (storm ? .34f : .30f) * (open ? 1 + .06f * sinf(e.age * 9) : 1);
                f.inst[0][open ? M_EYE : M_LID].push_back(makeInst(scaled(q, V(r, r, r)),
                                                                   !open   ? V(1, 1, 1)
                                                                   : storm ? V(.75f, 1.0f, 1.1f)
                                                                           : V(1.1f, .55f, .30f),
                                                                   MAT_MODEL, open ? 0 : e.flash * .8f, 3.0f, 0));
            }
            if (visible(v, rel, 3 * s))
                f.inst[0][k.mesh].push_back(makeInst(m,
                                                     e.type == E_CAR ? carTint(e.seed)
                                                     : e.elite       ? V(2.3f, 1.2f, .9f)
                                                                     : V(k.tr, k.tg, k.tb) * (e.open > 0 ? 1.6f : 1),
                                                     MAT_MODEL, e.flash * .8f, 3.0f, 0));
            vec3 c = delta(g.center(e), v.cam);
            float dc = len(c);
            if (e.type == E_CAR) { // headlamps in front, a red pair behind: which way it is going reads from far off
                vec3 s = norm(cross(e.face, V(0, 1, 0))) * .75f;
                for (int q = -1; q <= 1; q += 2) {
                    vec3 a = c + e.face * 2.3f + s * (float)q, b = c - e.face * 2.3f + s * (float)q;
                    disc(f.fx, v, a, tmax(.6f, px(v, dc) * 2.2f), 0, V(1.2f, 1.0f, .65f) * expf(-dc / 200), 0);
                    disc(f.fx, v, b, tmax(.4f, px(v, dc) * 1.8f), 0, V(1.0f, .16f, .10f) * expf(-dc / 200), 0);
                    line(f.fx, a, a + e.face * 7, .15f, 1.0f, V(.22f, .18f, .11f), 0, 1);
                }
                continue;
            }
            vec3 lamp =c + e.face * (k.rad * .5f);
            vec3 lc = e.type == E_MINE       ? V(1.0f, .30f, .14f) * (.4f + .6f * (fmodf(e.age, .9f) < .15f || e.charge > 0))
                      : k.base == E_SHEPHERD ? V(.25f, .65f, .95f)
                      : e.type >= E_TWIN && e.type <= E_MAW ? (e.type == E_STORM   ? V(.45f, .80f, .95f)
                                                               : e.type == E_SWARM ? V(.95f, .42f, .20f)
                                                                                   : V(.70f, .40f, .95f)) *
                                                                  (e.open > 0 ? 2.0f : 1)
                      : e.type == E_THIEF ? V(1.4f, 1.0f, .25f)
                      : e.type == E_DRONE ? V(.90f, .40f, .20f)
                      : e.elite           ? V(.95f, .42f, .10f)
                                          : V(.50f, .85f, .12f);
            disc(f.fx, v, lamp * (1 - .3f / tmax(dc, 1.0f)), tmax(k.rad * .55f, px(v, dc) * 2.2f), 0,
                 lc * (.65f * expf(-dc / 260)), 0);
            if (e.link && (e.type == E_GNAT || e.type == E_DRONE))
                for (size_t j = 0; j < g.en.size(); j++)
                    if (g.en[j].id == e.link && !g.en[j].dead) {
                        vec3 o = delta(g.center(g.en[j]), v.cam);
                        line(f.fx, o, c, tmax(.04f, px(v, len(o)) * .7f), tmax(.04f, px(v, dc) * .7f),
                             e.type == E_GNAT ? V(.30f, .65f, 1.0f) : V(.75f, .35f, .15f), 0, 1);
                        break;
                    } // a king's guard, a swarm's drone: tied to what they protect
            if (e.shield) {
                float R = k.rad * 1.7f + .4f;
                disc(f.fx, v, c, R, 0, V(.10f, .26f, .38f), 0);
                for (int q = 0; q < 14; q++) {
                    float a = 2 * PI * q / 14 + e.age, b = 2 * PI * (q + .7f) / 14 + e.age;
                    vec3 p0 = c + (v.r * cosf(a) + v.u * sinf(a)) * R, p1 = c + (v.r * cosf(b) + v.u * sinf(b)) * R;
                    float w = tmax(.03f, px(v, dc) * .8f);
                    line(f.fx, p0, p1, w, w, V(.35f, .75f, 1.0f), 0, 1);
                }
                for (size_t j = 0; j < g.en.size(); j++)
                    if (EDEF[g.en[j].type].base == E_SHEPHERD && (len(delta(g.en[j].pos, e.pos)) < 40 || g.en[j].id == e.link)) {
                        vec3 o = delta(g.en[j].pos, v.cam);
                        line(f.fx, o, c, tmax(.03f, px(v, len(o)) * .6f), tmax(.03f, px(v, dc) * .6f), V(.20f, .50f, .75f), 0, 1);
                        break;
                    }
            }
            if (e.type == E_LANCER && e.charge > 0) {
                vec3 o = c + e.aim * 1.6f;
                Hit h;
                float T = g.land.cast(v.cam + o, e.aim, 170, h) ? h.t : 170;
                float q = e.charge, lock = q > .8f ? 1.0f : 0;
                float w = tmax(.02f + .05f * lock, px(v, 20) * .5f);
                vec3 col = lock > 0 ? V(1.1f, 1.2f, .7f) : V(.45f, .75f, .10f) * (.3f + q);
                for (int s2 = 0; s2 < 6; s2++) {
                    vec3 a = o + e.aim * (T * s2 / 6), b = o + e.aim * (T * (s2 + 1) / 6);
                    line(f.fx, a, b, tmax(w, px(v, len(a)) * .7f), tmax(w, px(v, len(b)) * .7f), col, 0, 1);
                }
                disc(f.fx, v, o, .25f + .6f * q, 0, V(.8f, 1.1f, .3f) * q, 0);
            }
            if (e.hp < e.maxHp && d < 120 && !k.boss && e.type != E_MINE) {
                vec3 b = c + V(0, k.rad + .65f, 0);
                float w = tmax(.55f + k.rad * .3f, px(v, d) * 11), hh = tmax(.05f, px(v, d) * 1.1f);
                vec3 x = v.r, y = v.u * hh;
                quad(f.fx, b - x * w - y, b + x * w - y, b + x * w + y, b - x * w + y, 2, V(.02f, .02f, .03f), .75f);
                float q = w * 2 * clampf(e.hp / e.maxHp, 0, 1);
                b = b * .995f;
                quad(f.fx, b - x * w - y * .6f, b - x * w + x * q - y * .6f, b - x * w + x * q + y * .6f, b - x * w + y * .6f, 2,
                     V(.74f, 1, .22f), 1);
            }
        }
        for (size_t i = 0; i < g.bolts.size(); i++) {
            const Bolt& b = g.bolts[i];
            vec3 r = delta(b.p, v.cam);
            float d = len(r);
            if (d > 200) continue;
            vec3 t = r - norm(b.v) * 1.5f;
            line(f.fx, t, r, b.size * .25f, b.size * .9f, V(.5f, .9f, .1f), 0, 1);
            disc(f.fx, v, r, tmax(b.size * 2.4f, px(v, d) * 2), 0, V(.50f, .85f, .10f), 0);
            disc(f.fx, v, r, tmax(b.size, px(v, d) * 1.1f), 0, V(1.2f, 1.3f, .9f), 0);
        }
        for (size_t i = 0; i < g.rockets.size(); i++) {
            const Missile& m = g.rockets[i];
            vec3 r = delta(m.p, v.cam), d = norm(m.v);
            float L = len(r);
            Xf x = xfLook(m.p, yawOf(d), pitchOf(d));
            f.inst[0][M_MISSILE].push_back(makeInst(scaled(x, V(1.5f, 1.5f, 1.5f)), V(1, 1, 1), MAT_MODEL, 0, 0, 0));
            vec3 t = r - d * .6f;
            disc(f.fx, v, t, tmax(.5f, px(v, L) * 2), 0, V(1.1f, .62f, .25f), 0);
            line(f.fx, t - d * 1.6f, t, .02f, .16f, V(1.4f, .9f, .4f), 0, 1);
            if (f.lights.size() < 8 && L < 50) {
                Light l = { t, 9, V(.8f, .45f, .2f) };
                f.lights.push_back(l);
            }
        }
        for (size_t i = 0; i < g.orbs.size(); i++) {
            const Orb& o = g.orbs[i];
            vec3 r = delta(o.p, v.cam);
            float d = len(r);
            disc(f.fx, v, r, tmax(.5f, px(v, d) * 2), 0, V(.95f, .28f, .30f) * .7f, 0);
            disc(f.fx, v, r, tmax(.17f, px(v, d)), 0, V(1.2f, .95f, .9f), 0);
        }
        for (const Wave& w : g.waves) { // a ring, with its top and bottom edges drawn faintly so you can see how tall it is
            vec3 n = w.n, u = norm(cross(n, fabsf(n.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), q = cross(n, u), c0 = delta(w.c, v.cam);
            float fade2 = 1 - smooth(w.maxR * .75f, w.maxR, w.r);
            int N = 72;
            for (int s2 = 0; s2 < N; s2++) {
                float a = 2 * PI * s2 / N, b = 2 * PI * (s2 + 1) / N;
                vec3 pa = c0 + (u * cosf(a) + q * sinf(a)) * w.r, pb = c0 + (u * cosf(b) + q * sinf(b)) * w.r;
                float wa = tmax(.12f, px(v, len(pa)) * 1.4f), wb = tmax(.12f, px(v, len(pb)) * 1.4f);
                line(f.fx, pa, pb, wa, wb, w.col * (1.4f * fade2), 0, 1);
                for (int e2 = -1; e2 <= 1; e2 += 2)
                    line(f.fx, pa + n * (w.band * e2), pb + n * (w.band * e2), wa * .4f, wb * .4f, w.col * (.55f * fade2), 0, 1);
            }
        }
        for (size_t i = 0; i < g.trails.size(); i++) {
            const Trail& t = g.trails[i];
            vec3 a = t.a - v.cam, b = t.b - v.cam;
            a = delta(t.a, v.cam);
            b = a + (t.b - t.a);
            float k = 1 - t.age / t.life;
            if (t.kind == 0 || t.kind == 2 || t.kind == 3) {
                float L = len(b - a), h = tmin(1.0f, t.age / t.life * 1.6f + .25f);
                vec3 d = b - a;
                a = a + d * (h * .85f * smooth(0, 60, L));
                float wq = t.kind == 2 ? 1.9f : t.kind == 3 ? .7f : 1;
                line(f.fx, a, b, tmax(.012f * wq, px(v, len(a)) * .6f * wq), tmax(.02f * wq, px(v, len(b)) * .8f * wq),
                     V(1.25f, .90f, .45f) * k, 0, 1);
            } else if (t.kind == 4) {
                line(f.fx, a, b, .55f, .55f, V(1.4f, .55f, .2f), 0, 1);
                line(f.fx, a, b, .2f, .2f, V(1.6f, 1.3f, .9f), 0, 1);
            } else
                line(f.fx, a, b, .16f * k + .03f, .16f * k + .03f, V(1.0f, 1.35f, .6f) * k, 0, 1);
        }
        for (size_t i = 0; i < g.glows.size(); i++) {
            const Glow& q = g.glows[i];
            vec3 r = delta(q.p, v.cam);
            float k = 1 - q.age / q.life;
            disc(f.fx, v, r, q.size * (.6f + .7f * (1 - k)), 0, q.col * (k * k), 0);
            if (f.lights.size() < 8 && len(r) < 90) {
                Light l = { r, q.size * 5, q.col * (k * .6f) };
                f.lights.push_back(l);
            }
        }
        for (size_t i = 0; i < g.parts.size(); i++) {
            const Part& p = g.parts[i];
            vec3 r = delta(p.p, v.cam);
            float d = len(r);
            if (d > 150 || d < .2f) continue;
            float t = p.age / p.life, al = p.a * (1 - t), s = tmax(p.size + p.grow * t * .5f, px(v, d) * .5f);
            if (p.add > 0) {
                line(f.fx, r - p.v * .022f, r, s * .4f, s, p.col * al, 0, 1);
            } else
                disc(f.fx, v, r, s, p.grow > 0 ? 0.0f : 2.0f, p.col * al, al);
        }
    }
    void gate(FrameDesc& f, const Game& g) { // a ring of stone and a column of light you can see from anywhere
        if (!g.gate) return;
        const ViewDesc& v = f.view;
        vec3 c = delta(g.gatePos, v.cam);
        float d = len(c), yaw = yawOf(V(-c.x, 0, -c.z)), pu = .5f + .5f * sinf(f.time * 3);
        Xf m = xfLook(g.gatePos, yaw, 0);
        m.x = rotAxis(m.x, m.z, f.time * .3f);
        m.y = rotAxis(m.y, m.z, f.time * .3f);
        if (d < 235) f.inst[0][M_GATE].push_back(makeInst(scaled(m, V(5.6f, 5.6f, 5.6f)), V(1, 1, 1), MAT_MODEL, 0, 0, 0));
        float w = 2.2f + d * .010f;
        vec3 col = V(.62f, .38f, .14f) * (.55f + .25f * pu);
        line(f.fx, c - V(0, 120, 0), c, w, w, col, 0, 1);
        line(f.fx, c, c + V(0, 90, 0), w, w, col, 0, 1);
        disc(f.fx, v, c, 5.4f, 0, V(.95f, .62f, .25f) * (.5f + .2f * pu), 0);
        disc(f.fx, v, c, 9, 0, V(.35f, .2f, .07f), 0);
        if (f.lights.size() < 8 && d < 80) {
            Light l = { c, 34, V(.9f, .55f, .2f) };
            f.lights.push_back(l);
        }
    }
    void rope(FrameDesc& f, const Game& g, vec3 hand) {
        const Player& p = g.p;
        if (!p.hooked && !p.flying) return;
        const ViewDesc& v = f.view;
        vec3 a = hand, e = delta(p.anchor, v.cam), d = e - a;
        float k = p.flying ? clampf(p.hookT * 260 / tmax(p.hookDist, 1.0f), 0, 1) : 1;
        e = a + d * k;
        const int N = 60;
        vec3 u = norm(cross(d, V(.1f, 1, .2f))), w = norm(cross(d, u));
        vec3 pr = a;
        float slack = p.flying ? .8f : 0;
        for (int i = 1; i <= N; i++) {
            float t = i / (float)N, s = sinf(t * PI) * slack;
            vec3 q = a + (e - a) * (t * t) + (u * sinf(t * 22 - g.now * 60) + w * cosf(t * 22 - g.now * 60)) * (s * .35f);
            float la = len(pr), lb = len(q), wa = tmax(tmin(.016f, la * .0045f), px(v, la) * .65f),
                  wb = tmax(tmin(.016f, lb * .0045f), px(v, lb) * .65f);
            line(f.fx, pr, q, wa, wb, (i & 1) ? V(.97f, .70f, .30f) : V(.34f, .22f, .14f), 1, 2);
            if (g.up[U_WIRE] && p.hooked) { // live wire: it crackles
                float fl = .35f + .65f * ((hash2(i, (int)(g.now * 24), 9) & 255) / 255.0f), w2 = .05f + .025f * g.soft(U_WIRE);
                line(f.fx, pr, q, tmax(tmin(w2, la * .012f), wa * 2.5f), tmax(tmin(w2, lb * .012f), wb * 2.5f), V(.25f, .55f, 1.1f) * fl, 0, 1);
            }
            pr = q;
        }
        for (int b = p.nWrap - 1; b >= 0; b--) { // the rest of the line, bent round each corner it caught on, back to the hook
            vec3 nx = delta(p.wraps[b], v.cam);
            for (int i = 1; i <= 8; i++) {
                vec3 q = e + (nx - e) * (i / 8.0f);
                float la = len(pr), lb = len(q), wa = tmax(tmin(.016f, la * .0045f), px(v, la) * .65f),
                      wb = tmax(tmin(.016f, lb * .0045f), px(v, lb) * .65f);
                line(f.fx, pr, q, wa, wb, (i & 1) ? V(.97f, .70f, .30f) : V(.34f, .22f, .14f), 1, 2);
                pr = q;
            }
            d = nx - e;
            e = nx;
        }
        Xf m = xfLook(v.cam + e, yawOf(d), pitchOf(d));
        m.t = canon(v.cam + e - norm(d) * .3f);
        f.inst[0][M_HOOK].push_back(makeInst(scaled(m, V(2.6f, 2.6f, 2.6f)), V(1, 1, 1), MAT_MODEL, 0, 0, 0));
    }
    void ghost(FrameDesc& f, const std::vector<GhostPt>& gh, int level,
               float t) { // your best try today, a pale figure with a tail, at the same moment of the same level
        size_t lo = 0, hi = gh.size();
        while (lo < hi) {
            size_t m = (lo + hi) / 2;
            if (gh[m].level < level || (gh[m].level == level && gh[m].t < t))
                lo = m + 1;
            else
                hi = m;
        }
        if (lo == 0 || lo >= gh.size() || gh[lo].level != level || gh[lo - 1].level != level) return;
        const ViewDesc& v = f.view;
        const GhostPt& a = gh[lo - 1];
        const GhostPt& b = gh[lo];
        float k = clampf((t - a.t) / tmax(b.t - a.t, 1e-3f), 0, 1);
        vec3 at = delta(a.p, v.cam) + delta(b.p, a.p) * k + V(0, 1.0f, 0);
        float d = len(at);
        if (d > 240) return;
        float pu = .8f + .2f * sinf(f.time * 5);
        disc(f.fx, v, at, tmax(.9f, px(v, d) * 5), 0, V(.10f, .22f, .40f) * pu, 0);
        disc(f.fx, v, at, tmax(.35f, px(v, d) * 2), 0, V(.55f, .80f, 1.2f) * pu, 0);
        disc(f.fx, v, at + V(0, .62f, 0), tmax(.22f, px(v, d) * 1.5f), 0, V(.55f, .80f, 1.2f) * pu, 0);
        vec3 pr = at;
        for (size_t i = lo - 1, n = 0; n < 12 && gh[i].level == level; n++) {
            vec3 q = delta(gh[i].p, v.cam) + V(0, 1.0f, 0);
            float lq = len(q), w = tmax(.10f, px(v, lq) * 1.2f) * (1 - n / 13.0f);
            line(f.fx, pr, q, w, w, V(.30f, .50f, .90f) * (1 - n / 12.0f), 0, 1);
            pr = q;
            if (i == 0) break;
            i--;
        }
    }
    void motes(FrameDesc& f, const Game& g,
               float amt) { // specks of cloud that only matter when you are moving: they are the speed
        if (amt < .02f) return;
        const ViewDesc& v = f.view;
        const float B = 26;
        for (int i = 0; i < 90; i++) {
            vec3 h =
                V((hash2(i, 1, 5) & 65535) / 65536.0f, (hash2(i, 2, 5) & 65535) / 65536.0f, (hash2(i, 3, 5) & 65535) / 65536.0f) *
                B;
            vec3 r = h + g.windOff - v.cam;
            r.x -= B * floorf(r.x / B + .5f);
            r.y -= B * floorf(r.y / B + .5f);
            r.z -= B * floorf(r.z / B + .5f);
            float d = len(r);
            if (d < 1.5f || d > B * .5f) continue;
            float a = amt * smooth(B * .5f, B * .25f, d);
            line(f.fx, r, r + (g.p.vel - g.windDir * (30 * g.gust)) * (.020f + .03f * g.gust), .012f, .012f, V(1, .95f, .88f) * (a * .55f), a * .25f, 1);
        }
    }
    vec3 hands(FrameDesc& f, const Game& g, float bobT, float bobA, float lagY, float lagP,
               float hookF) { // returns where the rope leaves the left wrist, relative to the eye
        const ViewDesc& v = f.view;
        const Player& p = g.p;
        Xf C = { v.r, v.u, -v.f, v.cam };
        float rl = p.reloadT > 0 ? sinf(PI * clampf(1 - p.reloadT / g.reloadNow(), 0, 1)) : 0;
        rl = powf(rl, .4f);
        float air = clampf(-p.vel.y * .004f, -.05f, .06f);
        vec3 o = V(.195f, -.195f, -.43f);
        o.x += sinf(bobT) * .012f * bobA - lagY * .3f;
        o.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .25f - rl * .08f + air - p.landDip * .05f;
        o.z += p.kick * p.kick * .045f;
        Xf G = xfLook(o, -.035f + lagY * .9f + rl * .3f, .02f + p.kick * p.kick * .035f - rl * .35f + lagP * .5f);
        float roll = rl * .55f;
        G.x = rotAxis(G.x, G.z, roll);
        G.y = rotAxis(G.y, G.z, roll);
        int wm = p.weapon == W_RIFLE      ? M_RIFLE
                 : p.weapon == W_SHIELD   ? M_SHIELD
                 : p.weapon == W_REVOLVER ? M_REVOLVER
                 : p.weapon == W_SHOTGUN  ? M_SHOTGUN
                                          : M_LAUNCHER;
        vec3 grip = V(.004f, -.07f, .03f);
        float ayaw = -.35f, apit = .42f;
        if (p.weapon == W_SHIELD) {
            vec3 so = mix(V(.40f, -.43f, -.70f), V(.06f, -.40f, -.62f), p.guard);
            so.x += sinf(bobT) * .012f * bobA - lagY * .3f;
            so.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .25f + air - p.landDip * .05f;
            so.z += p.blockFx * p.blockFx * .10f;
            so.y -= p.breakT > 0 ? .22f * smooth(0, .25f, p.breakT) : 0;
            float ch = smooth(g.lungeTime() - .25f, g.lungeTime(), p.lungeCd);
            so.z -= ch * .16f;
            G = xfLook(so, lerpf(-.30f, -.04f, p.guard) + lagY, .05f - .10f * p.guard + lagP * .5f + p.blockFx * .08f);
            grip = V(0, -.04f, .03f);
            ayaw = -.25f;
            apit = .55f;
        }
        if (p.weapon == W_MISSILE) {
            G.t.x += .11f;
            G.t.y -= .09f;
            G.t.z -= .06f;
        }
        if (p.weapon == W_REVOLVER) {
            G.t.x -= .01f;
            G.t.y += .01f;
            G.t.z += .05f;
        }
        f.inst[1][wm].push_back(makeInst(mul(C, G), V(1, 1, 1), MAT_MODEL, 0, p.weapon == W_SHIELD ? 28.0f : 55.0f, 0));
        Xf A = xfLook(mul(G, grip), ayaw, apit);
        f.inst[1][M_ARM].push_back(makeInst(mul(C, A), V(1, 1, 1), MAT_MODEL, 0, 50, 0));
        if (p.fireFx > .3f && p.weapon != W_SHIELD) {
            vec3 m = mul(G, p.weapon == W_RIFLE      ? V(0, .028f, -.74f)
                            : p.weapon == W_REVOLVER ? V(0, .030f, -.44f)
                            : p.weapon == W_SHOTGUN  ? V(0, .040f, -.76f)
                                                     : V(0, .05f, -.62f)),
                 w = v.r * m.x + v.u * m.y - v.f * m.z;
            disc(f.fx, v, w, p.weapon == W_SHOTGUN ? .16f : .10f, 0, V(1.6f, 1.0f, .45f) * p.fireFx, 0);
            Light l = { w, 9, V(.8f, .5f, .25f) * p.fireFx };
            if (f.lights.size() < 8) f.lights.push_back(l);
        }
        vec3 rest = p.weapon == W_SHIELD ? V(-.30f, -.34f, -.52f)
                                         : mul(G, p.weapon == W_RIFLE      ? V(-.01f, -.045f, -.30f)
                                                  : p.weapon == W_SHOTGUN  ? V(0, -.01f, -.40f)
                                                  : p.weapon == W_REVOLVER ? V(-.075f, -.125f, .0f)
                                                                           : V(-.005f, -.10f, -.24f)),
             up = V(-.34f, -.27f, -.70f);
        vec3 h = mix(rest, up, hookF);
        float ay = .55f, ap = .40f;
        if (hookF > .01f && (p.hooked || p.flying)) {
            vec3 d = delta(p.anchor, v.cam);
            vec3 c = V(dot(d, v.r), dot(d, v.u), -dot(d, v.f));
            ay = lerpf(ay, clampf(yawOf(c) * .6f, -.9f, 1.0f) + .10f, hookF);
            ap = lerpf(ap, clampf(pitchOf(c) * .6f, -.5f, .9f) + .10f, hookF);
        }
        Xf L = xfLook(h, ay, ap);
        f.inst[1][M_ARM].push_back(makeInst(mul(C, L), V(1, 1, 1), MAT_MODEL, 0, 50, 0));
        f.inst[1][M_HOOK].push_back(makeInst(mul(C, L), V(1, 1, 1), MAT_MODEL, 0, 0, 0));
        vec3 t = mul(L, V(0, .07f, -.12f));
        return v.r * t.x + v.u * t.y - v.f * t.z;
    }
};
