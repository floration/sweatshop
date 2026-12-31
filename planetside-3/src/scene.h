// scene.h - turns the state of the war into instances, sparks and a camera: walking legs, crab legs that find the ground, wings, weapons in hand.
#pragma once
#include "game.h"
#include "render.h"
#include <algorithm>
#include <array>
#include <set>

static const vec3 NOBODY = { .62f, .60f, .56f };
static vec3 crewCol(int c) { return c < 0 ? NOBODY : CREWCOL[c]; }
static vec3 paintCol(int c) { return c < 0 ? V(.42f, .41f, .39f) : c == 0 ? V(.80f, .36f, .05f) : c == 1 ? V(.05f, .47f, .22f) : V(.72f, .09f, .22f); } // what the crews paint their things with

struct Stage {
    View* v = 0;
    const World* w = 0;
    float time = 0;
    static Inst inst(const Xf& m, float s, vec3 t, float flash = 0, float cloak = 0) { return { { m.x.x * s, m.x.y * s, m.x.z * s, m.t.x, m.y.x * s, m.y.y * s, m.y.z * s, m.t.y, m.z.x * s, m.z.y * s, m.z.z * s, m.t.z }, packTint(t), packMisc(flash, cloak), {} }; }
    std::vector<Inst>* list = 0; // near, far or hands
    void put(int mesh, const Xf& m, vec3 tint, float s = 1, float flash = 0, float cloak = 0) { list[mesh].push_back(inst(m, s, tint, flash, cloak)); }
    static Xf hang(vec3 a, vec3 b, vec3 fwd) { // y from b up to a, for a limb that hangs from a
        vec3 y = norm(a - b), x = norm(cross(y, fwd));
        return { x, y, cross(x, y), a };
    }
    static Xf stand(vec3 a, vec3 b, vec3 out) { // y from a to b
        vec3 y = norm(b - a), x = norm(cross(y, out));
        return { x, y, cross(x, y), a };
    }
    void fighter(const Fighter& q, vec3 p, float yaw, int gunMesh, float dead) { // dead: 0 standing .. 1 on its back
        const vec3 tint = paintCol(q.crew);
        const float cl = q.job == J_SKIMMER && q.active > 0 && dead <= 0 ? 1.0f : 0, fl = q.flash > 0 ? .6f : 0;
        const bool run = q.pace > 6.2f && q.ground;
        const float amp = tmin(.44f, q.pace * .075f), hip = .915f - q.crouch * .46f - amp * .07f + fabsf(sinf(q.stride)) * amp * .07f;
        Xf root = aimXf(p, yaw);
        if (dead > 0) root = aimXf(p + V(0, .16f * dead, 0), yaw, dead * PI / 2 * .97f);
        vec3 hv = V(q.v.x, 0, q.v.z), dir = V(0, 0, 1);
        if (flat(hv) > .3f) {
            hv = norm(hv);
            dir = V(dot(hv, root.x), 0, dot(hv, root.z));
        }
        const float lean = dead > 0 ? 0 : run ? -.20f : clampf(q.pitch, -1, 1) * .55f;
        Xf body = mul(root, aimXf(V(0, hip, 0), 0, lean));
        put(M_SOLDIER0 + q.crew, body, tint, 1, fl, cl), put(M_PACK0 + q.job, body, tint, 1, fl, cl);
        if (gunMesh && dead <= 0) {
            Xf g = mul(body, aimXf(models::GRIP, run ? .35f : 0, run ? -.25f : clampf(q.pitch, -1.2f, 1.2f) * .45f));
            put(gunMesh, g, tint, 1, 0, cl);
        }
        for (int s = -1; s <= 1; s += 2) {
            const float ph = q.stride + (s > 0 ? PI : 0);
            vec3 h = V(s * .105f, hip, 0), foot = V(s * .12f, 0, 0) + dir * (sinf(ph) * amp);
            foot.y = tmax(0.0f, cosf(ph)) * amp * .42f;
            if (dead <= 0 && !q.ground) foot = V(s * .13f, .22f + (s > 0 ? .10f : 0), s > 0 ? .16f : -.18f);
            if (q.crouch > .1f && dead <= 0) foot.z += s > 0 ? .20f * q.crouch : -.24f * q.crouch;
            if (dead > 0) foot = V(s * (.12f + .10f * dead), 0, .02f);
            vec3 k = models::joint(h, foot, .44f, .50f, V(s * .10f, 0, 1));
            put(M_THIGH0 + q.crew, mul(root, hang(h, k, V(0, 0, 1))), tint, 1, fl, cl), put(M_SHIN0 + q.crew, mul(root, hang(k, foot, V(0, 0, 1))), tint, 1, fl, cl);
        }
    }
    // far away a fighter is one piece: six steps of a walk, standing, and fallen, melted together from the real parts
    static void crowd(models::Builder& b) {
        static const float CELLS[CROWD_LODS] = { 24, 12, 7.5f, 4.6f };
        std::vector<std::vector<Vtx>> made(CREWS * POSES * CROWD_LODS);
        gang().run(CREWS * POSES, 1, [&](int job) {
                const int c = job / POSES, k = job % POSES;
                std::vector<Inst> parts[M_COUNT];
                Stage st;
                st.list = parts;
                Fighter q;
                q.crew = c, q.job = J_RIGGER, q.alive = k < STEPS + 1;
                if (k < STEPS) q.pace = 5.2f, q.v = V(0, 0, 5.2f), q.stride = 2 * PI * k / STEPS;
                st.fighter(q, V(0, 0, 0), 0, M_G_RIFLE, k == POSES - 1 ? 1.0f : 0);
                std::vector<Vtx> v;
                for (int m = 0; m < M_COUNT; m++)
                    for (const Inst& i : parts[m])
                        for (u32 n = b.range[m].first; n < b.range[m].first + b.range[m].count; n++) {
                            Vtx a = b.v[n];
                            const float* r = i.r;
                            vec3 p = V(a.p[0], a.p[1], a.p[2]), e = V(a.n[0], a.n[1], a.n[2]);
                            for (int x = 0; x < 3; x++) a.p[x] = r[x] * p.x + r[4 + x] * p.y + r[8 + x] * p.z + r[3 + 4 * x], a.n[x] = (int8_t)(r[x] * e.x + r[4 + x] * e.y + r[8 + x] * e.z);
                            v.push_back(a);
                        }
                for (int l = 0; l < CROWD_LODS; l++) {
                MeshRange whole = { 0, (u32)v.size(), 1.9f }, r = {};
                std::vector<Vtx> out, &to = made[job * CROWD_LODS + l];
                Renderer::coarse(v, whole, CELLS[l], out, r);
                // what was melted into the same three corners is drawn once
                std::set<std::array<int, 9>> had;
                for (size_t n = 0; n + 2 < out.size(); n += 3) {
                    std::array<int, 3> t[3];
                    for (int x = 0; x < 3; x++)
                        for (int y = 0; y < 3; y++) t[x][y] = (int)lroundf(out[n + x].p[y] * 100);
                    std::sort(t, t + 3);
                    std::array<int, 9> key;
                    for (int x = 0; x < 9; x++) key[x] = t[x / 3][x % 3];
                    if (had.insert(key).second) to.insert(to.end(), out.begin() + n, out.begin() + n + 3);
                }
                }
        });
        int most[CROWD_LODS] = {};
        for (int i = 0; i < CREWS * POSES; i++)
            for (int l = 0; l < CROWD_LODS; l++) {
                const std::vector<Vtx>& a = made[i * CROWD_LODS + l];
                b.crowd[l][i] = { (u32)b.v.size(), (u32)a.size(), 1.9f };
                b.v.insert(b.v.end(), a.begin(), a.end()), most[l] = tmax(most[l], (int)a.size() / 3);
            }
        LOG("crowd: %d, %d, %d, %d triangles for a fighter further and further away, %d close by", most[0], most[1], most[2], most[3], (int)(b.range[M_SOLDIER0].count + b.range[M_PACK3].count + b.range[M_G_RIFLE].count + 2 * (b.range[M_THIGH0].count + b.range[M_SHIN0].count)) / 3);
    }
    static void men(const Game& g, int hide, std::vector<Man>& o) { // the crowd for the card, once a tick; it moves them between two ticks by itself
        o.resize(g.f.size());
        u32 tint[CREWS];
        for (int c = 0; c < CREWS; c++) tint[c] = packTint(paintCol(c));
        gang().run((int)o.size(), 512, [&](int i) {
            const Fighter& q = g.f[i];
            Man& m = o[i];
            if (i == hide || (!q.alive && q.body <= 0) || q.ride >= 0) { m.pose = ~0u; return; }
            int k = STEPS;
            float turn = 0;
            if (!q.alive) k = POSES - 1;
            else if (q.pace > 1.2f && q.ground) {
                float s = q.stride / (2 * PI);
                k = (int)((s - floorf(s)) * STEPS + .5f) % STEPS;
                if (flat(q.v) > 1) turn = clampf(wrapAngle(aimYaw(q.v) - q.yaw), -.9f, .9f) * .5f;
            }
            const float sink = q.alive ? 0 : smooth(1.5f, 0, q.body) * .5f, y = q.oldYaw + turn;
            m = { { q.old.x, q.old.y - sink, q.old.z, y }, { q.p.x, q.p.y - sink, q.p.z, y + wrapAngle(q.yaw - q.oldYaw) }, (u32)(q.crew * POSES + k), tint[q.crew], packMisc(q.flash > 0 ? .6f : 0, q.alive && q.job == J_SKIMMER && q.active > 0 ? 1.0f : 0), 0 };
        });
    }
    void machine(const Machine& o, vec3 p, float yaw) {
        const vec3 t = paintCol(o.crew);
        const float fl = o.flash > 0 ? .35f : 0;
        const float still = 1 - tmin(1.0f, flat(o.v) * .5f);
        if (o.kind == C_CRAB) {
            vec3 b = p + V(0, sinf(o.walk * 2.6f) * .05f * (1 - still) + sinf(time * 1.3f) * .02f, 0);
            Xf x = aimXf(b, yaw, o.pitch, o.roll);
            put(M_CRAB, x, t, 1, fl);
            vec3 top = mul(x, V(0, 2.62f, 0));
            Xf u = aimXf(top, o.tyaw);
            put(M_CRABTUR, u, t, 1, fl);
            put(M_CRABGUN, aimXf(mul(u, V(0, .48f, .85f)), o.tyaw, o.tpitch), t, 1, fl);
            vec3 go = flat(o.v) > .2f ? norm(V(o.v.x, 0, o.v.z)) : V(0, 0, 0);
            for (int s = -1; s <= 1; s += 2)
                for (int i = -1; i <= 1; i++) {
                    vec3 h = mul(x, V(s * 2.05f, 1.62f, i * 1.25f)), r = aimXf(p, yaw).x * (float)(s * 3.75f) + aimXf(p, yaw).z * (i * 2.05f);
                    float ph = o.walk / 2.4f + ((i + (s > 0)) & 1 ? .5f : 0);
                    ph -= floorf(ph);
                    float off = ph < .5f ? .6f - 2.4f * ph : -.6f + 2.4f * (ph - .5f), lift = ph < .5f ? 0 : sinf((ph - .5f) * 2 * PI) * .55f;
                    vec3 f = p + r + go * (off * (1 - still));
                    f.y = clampf(w ? w->heightAt(f.x, f.z) : 0, p.y - 1.3f, p.y + 1.5f) + lift * (1 - still);
                    vec3 k = models::joint(h, f, 1.55f, 2.45f, V(0, 1, 0) + r * .06f);
                    put(M_LEGA, stand(h, k, norm(r)), t, 1, fl), put(M_LEGB, stand(k, f, norm(r)), t, 1, fl);
                }
        } else if (o.kind == C_SKIFF) {
            Xf x = aimXf(p + V(0, sinf(time * 2.1f + o.walk * .1f) * .04f, 0), yaw, o.pitch - clampf(dot(o.v, aimDir(yaw, 0)) * .004f, -.05f, .1f), o.roll);
            put(M_SKIFF, x, t, 1, fl);
            put(M_SKIFFGUN, aimXf(mul(x, V(0, 1.5f, -1.25f)), o.tyaw, o.tpitch), t, 1, fl);
        } else if (o.kind == C_RAY) {
            Xf x = aimXf(p, yaw, o.pitch, o.roll);
            put(M_RAY, x, t, 1, fl);
            float a = sinf(o.walk) * .13f - .02f;
            for (int s = -1; s <= 1; s += 2) {
                Xf l = { V(s * cosf(a), sinf(a), 0), V(-s * sinf(a), cosf(a), 0), V(0, 0, 1), V(s * .72f, .04f, .1f) };
                put(M_RAYWING, mul(x, l), t, 1, fl);
            }
        } else {
            Xf x = aimXf(p, yaw, o.pitch, o.roll);
            put(M_SHELL, x, t, 1, fl);
            put(M_SENTRYGUN, aimXf(mul(x, V(0, 4.85f, -.2f)), o.tyaw, o.tpitch), t, 1.7f, fl);
        }
    }
    // ---- light and smoke
    void quad(vec3 p, vec3 a, vec3 b, float shape, vec3 c, float al) {
        const float U[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
        for (auto& u : U) v->fx.push_back({ p + a * u[0] + b * u[1], u[0], u[1], shape, c.x, c.y, c.z, al });
    }
    void glow(vec3 p, float s, vec3 c, float shape = 0) { quad(p, v->r * s, v->u * s, shape, c, 0); }
    void streak(vec3 a, vec3 b, float wide, vec3 c) {
        vec3 d = b - a, m = (a + b) * .5f, s = norm(cross(d, m - v->cam));
        float far_ = len(m - v->cam);
        quad(m, s * tmax(wide, far_ * .0011f), d * .5f, 4, c, 0);
    }
    // everything in the basin, a = how far between the last two ticks we are
    void war(const Game& g, float a, int hide) {
        const World& W = *g.w;
        w = &W;
        const float zoom = tmin(1.0f, v->tx), fine = zoom * 1600 / tmax(1, v->w); // a scope brings things closer, a big screen shows more of them
        auto lit = [&](vec3 p, float a, float b) { // whole up to a, coarse up to b
            const float e = len(p - v->cam) * fine;
            return v->lod[e < a ? 0 : e < b ? 1 : 2];
        };
        for (int i = 0; i < SITES; i++) {
            const Site& s = W.site[i];
            if (!v->sees(s.p + V(0, 10, 0), i ? 95.0f : 720.0f) && len(s.p - v->cam) > 260) continue;
            list = lit(s.p, 420, 760);
            put(M_SITE0 + i, aimXf(s.p, s.yaw), paintCol(g.hold[i].owner));
        }
        for (size_t b = 0; b < g.post.size(); b++) {
            vec3 p = W.beacon[b];
            float d = len(p - v->cam);
            if (d > 900 || !v->sees(p + V(0, 2, 0), 60)) continue;
            vec3 c = crewCol(g.post[b].owner);
            if (d < 420) list = lit(p, 60, 160), put(M_BEACON, aimXf(p, time * .6f), c);
            float k = .10f + .12f * g.post[b].hold;
            streak(p + V(0, 3.4f, 0), p + V(0, 34, 0), .30f, c * k), streak(p + V(0, 3.4f, 0), p + V(0, 24, 0), 1.3f, c * (k * .45f));
            glow(p + V(0, 3.15f, 0), 1.5f, c * .35f);
        }
        for (const Prop& o : W.prop) {
            static const float SIZE[P_KINDS] = { 20, 8, 5, 5, 6, 8, 16, 9 };
            float r = SIZE[o.kind] * o.s, d = len(o.p - v->cam);
            if (d > 260 + r * 65 || (d > 60 && !v->sees(o.p + V(0, r * .4f, 0), r))) continue;
            list = lit(o.p, 14 * r, 45 * r);
            Xf m = aimXf(o.p, o.yaw);
            put(M_PROP0 + o.kind, m, NOBODY, o.s);
        }
        // whoever is close moves limb by limb; the other thousands are the card's business
        g.each(v->cam, Renderer::CLOSE / zoom + 3, [&](int i) {
            const Fighter& q = g.f[i];
            if (i == hide || (!q.alive && q.body <= 0) || q.ride >= 0) return;
            vec3 p = mix(q.old, q.p, a);
            const float d = len(p - v->cam);
            if (d * zoom >= Renderer::CLOSE || !v->sees(p + V(0, 1, 0), d < 60 ? 6.0f : 1.6f)) return;
            list = lit(p, 11, 26);
            if (q.alive) fighter(q, p, q.oldYaw + wrapAngle(q.yaw - q.oldYaw) * a, GUN[g.gunOf(q, q.slot)].mesh, 0);
            else {
                p.y -= smooth(1.5f, 0, q.body) * .5f;
                fighter(q, p, q.yaw, 0, clampf((14 - q.body) * 2.6f, .05f, 1));
                if (q.revive > 0) glow(p + V(0, .5f, 0), .8f, V(.3f, 1, .8f) * q.revive);
            }
        });
        for (const Machine& o : g.m) {
            vec3 p = mix(o.old, o.p, a);
            if (!o.alive || !v->sees(p + V(0, 2, 0), 9)) continue;
            list = lit(p, 60, 200);
            machine(o, p, o.oldYaw + wrapAngle(o.yaw - o.oldYaw) * a);
            if (o.kind == C_RAY)
                for (int s = -1; s <= 1; s += 2) glow(mul(aimXf(p, o.yaw, o.pitch, o.roll), V(s * .5f, .12f, -2.45f)), .5f, V(.3f, .7f, 1) * .9f);
        }
        for (const Sentry& q : g.s) {
            if (!q.alive || !v->sees(q.p, 2)) continue;
            list = lit(q.p, 16, 50);
            put(M_SENTRY, aimXf(q.p, 0), paintCol(q.crew)), put(M_SENTRYGUN, aimXf(q.p + V(0, .75f, 0), q.yaw, q.pitch), paintCol(q.crew));
        }
        list = v->lod[1];
        for (const Game::Nade& q : g.nade) put(M_NADE, aimXf(q.p, time * 9, time * 7), paintCol(q.crew)), glow(q.p, .16f, crewCol(q.crew) * .7f);
        for (const Shot& q : g.shot) {
            vec3 d = norm(q.v), c = crewCol(q.crew);
            const Gun& G = GUN[q.gun];
            if (q.gone < 3 && q.owner == hide) continue;
            if (len(q.p - v->cam) > 1100) continue;
            if (G.splash > 2) {
                if (q.gun != G_CRAB) put(M_ROCKET, aimXf(q.p, aimYaw(d), asinf(clampf(d.y, -1, 1))), NOBODY, 1.4f);
                glow(q.p, .8f, mix(c, V(1, .8f, .5f), .5f) * 1.6f), streak(q.p, q.p - d * 5, .16f, mix(c, V(1, .8f, .5f), .5f) * 1.4f);
            } else {
                float l = tmin(tmin(q.gone, 9.0f), len(q.v) * .02f);
                streak(q.p, q.p - d * l, .022f, mix(c, V(1, 1, .9f), .25f) * 2.0f);
            }
        }
        static std::vector<std::pair<float, int>> order;
        order.clear();
        for (size_t i = 0; i < g.puff.size(); i++) {
            const Puff& q = g.puff[i];
            if (q.shape == 7) {
                put(M_DEBRIS, aimXf(q.p, q.t * 7 + i, q.t * 9), NOBODY, .5f + (i % 5) * .22f);
                continue;
            }
            vec3 d = q.p - v->cam;
            if (dot(d, v->f) > .1f) order.push_back({ -dot(d, v->f), (int)i });
        }
        std::sort(order.begin(), order.end());
        for (auto& e : order) {
            const Puff& q = g.puff[e.second];
            float k = q.t / q.life, s = lerpf(q.s0, q.s1, sqrtf(k)), al = q.a * (1 - k) * smooth(0, .06f, k + (q.glow > 0 ? .06f : .01f));
            if (-e.first < s * 1.5f && !q.glow) al *= clampf(-e.first / (s * 1.5f), 0, 1); // do not fill the whole picture with smoke
            vec3 c = V(q.r, q.g, q.b);
            if (q.glow > 0) quad(q.p, v->r * s, v->u * s, (float)q.shape, c * (al * q.glow), 0);
            else quad(q.p, v->r * s, v->u * s, (float)q.shape, c * al, al);
        }
        // the lamps that matter most: explosions first, then beacons and lighthouses close by
        for (const Puff& q : g.puff)
            if (q.glow >= 3 && v->lights.size() < 10) v->lights.push_back({ q.p + V(0, .8f, 0), 9 + q.s1 * 3.2f, V(q.r, q.g, q.b) * (5 * (1 - q.t / q.life)) });
        for (size_t b = 0; b < g.post.size() && v->lights.size() < 16; b++)
            if (len(W.beacon[b] - v->cam) < 90) v->lights.push_back({ W.beacon[b] + V(0, 3.15f, 0), 13, crewCol(g.post[b].owner) * 1.1f });
        for (int i = 0; i < SITES; i++)
            if (W.site[i].kind == K_LIGHT) { // the lamp still turns
                vec3 p = W.site[i].p + V(0, 30.4f, 0), d = aimDir(time * .55f + i, 0);
                if (len(p - v->cam) > 1500) continue;
                glow(p, 6, V(1, .82f, .5f) * .5f);
                for (int s = -1; s <= 1; s += 2) {
                    vec3 e = p + d * (s * 95.0f), m = (p + e) * .5f, sd = norm(cross(e - p, m - v->cam));
                    quad(m, sd * 5.5f, (e - p) * .5f, 4, V(1, .85f, .6f) * .10f, 0);
                }
            }
    }
};
// where your weapon is, in front of your eyes
struct Hold1 {
    float aim = 0, sway[2] = {}, kick = 0, dip = 0, run = 0, flash = 0, was = 0;
    static float sightOf(int mesh) { return mesh == M_G_RIFLE ? .124f : mesh == M_G_LONG ? .122f : mesh == M_G_HEAVY ? .150f : mesh == M_G_SCATTER ? .104f : mesh == M_G_PISTOL ? .088f : mesh == M_G_TUBE ? .175f : .12f; }
    void draw(Stage& st, const Game& g, const Fighter& q, float dt, float dyaw, float dpitch) {
        View& v = *st.v;
        const int gun = g.gunOf(q, q.slot), mesh = GUN[gun].mesh;
        const bool sprint = q.c.sprint && q.c.fwd > .3f && q.pace > 5.5f && !q.c.aim && !q.c.fire;
        aim = damp(aim, q.c.aim && q.reload <= 0 && gun != G_TOOL ? 1.0f : 0.0f, 16, dt), run = damp(run, sprint ? 1.0f : 0.0f, 9, dt);
        sway[0] = damp(sway[0] + clampf(dyaw, -.1f, .1f) * .22f, 0, 11, dt), sway[1] = damp(sway[1] + clampf(dpitch, -.1f, .1f) * .22f, 0, 11, dt);
        if (q.cool > was + .02f && gun != G_TOOL) kick = tmin(1.5f, kick + .35f + GUN[gun].kick * .30f), flash = .045f;
        was = q.cool, kick = damp(kick, 0, 13, dt), flash -= dt;
        const float rel = q.reload > 0 ? sinf(PI * clampf(q.reload / tmax(GUN[gun].reload * (g.ups[U_HANDS] ? .75f : 1), .1f), 0, 1)) : 0;
        dip = damp(dip, tmax(q.swap > 0 ? 1.0f : 0.0f, 0.0f), 14, dt);
        const float bob = tmin(1.0f, q.pace / 6) * (q.ground ? 1 : 0) * (1 - .85f * aim), b1 = sinf(q.stride) * bob, b2 = fabsf(cosf(q.stride)) * bob;
        const float pis = mesh == M_G_PISTOL ? 1.0f : 0;
        vec3 hip = V(-.155f, -.175f, .30f + pis * .12f), ads = V(mesh == M_G_TUBE ? -.04f : 0, -sightOf(mesh), .21f + pis * .15f);
        vec3 o = mix(hip, ads, aim);
        o += V(b1 * .012f - sway[0] * .5f, b2 * .012f - sway[1] * .4f + sinf(st.time * 1.6f) * .0015f, 0) + V(.05f, -.05f, -.02f) * run + V(0, -.26f, -.05f) * dip + V(.02f, -.09f, 0) * rel - V(0, -.006f, .045f) * (kick * (1 - .4f * aim));
        float yaw = sway[0] * .6f + run * .75f + rel * .35f, pitch = kick * .055f * (1 - .5f * aim) - sway[1] * .5f - run * .42f - dip * .7f - rel * .55f;
        Xf cam = { -v.r, v.u, v.f, v.cam }, x = mul(cam, aimXf(o, yaw, pitch, -rel * .5f + run * .15f));
        const vec3 t = paintCol(q.crew);
        const float cl = q.job == J_SKIMMER && q.active > 0 ? 1.0f : 0;
        st.list = v.hands;
        if (!(gun == G_LONG && aim > .75f)) { // through a scope there is only the picture in it
            st.put(mesh, x, t, 1, 0, cl), st.put(M_HANDR, x, t, 1, 0, cl);
            if (!pis) st.put(M_HANDL, mul(x, aimXf(FOREGRIP + V(0, mesh == M_G_TUBE ? .012f : .010f, 0), 0)), t, 1, 0, cl);
        }
        if (flash > 0) {
            float tip = mesh == M_G_RIFLE ? .58f : mesh == M_G_LONG ? .88f : mesh == M_G_HEAVY ? .68f : mesh == M_G_SCATTER ? .54f : mesh == M_G_TUBE ? .6f : .21f;
            vec3 m = mul(x, V(0, .066f, tip));
            float s = (.05f + .05f * rnd()) * (1 + GUN[gun].kick * .25f) * (1 - .45f * aim);
            st.glow(m, s, V(1, .75f, .35f) * 2.2f), st.glow(m, s * 2.6f, V(1, .5f, .2f) * .35f);
            v.lights.insert(v.lights.begin(), { v.cam + v.f * 1.2f, 9, V(1, .7f, .35f) * 1.5f });
            if (v.lights.size() > 16) v.lights.pop_back();
        }
    }
};
