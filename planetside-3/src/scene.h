// scene.h - turns the state of the war into instances, sparks and a camera: walking legs, arms that reach the weapon, turning wheels, what you hold.
#pragma once
#include "game.h"
#include "render.h"
#include <algorithm>
#include <array>
#include <set>

static const vec3 NOBODY = { .62f, .60f, .56f };
static vec3 crewCol(int c) { return c < 0 ? NOBODY : CREWCOL[c]; }
static vec3 paintCol(int c) { return c < 0 ? V(.42f, .41f, .39f) : c == 0 ? V(.255f, .165f, .080f) : c == 1 ? V(.105f, .150f, .070f) : V(.090f, .140f, .220f); } // what the crews paint their things with
static vec3 tipOf(int mesh) { // where a weapon's barrel ends, from its grip
    switch (mesh) {
    case M_G_RIFLE0: return V(0, .062f, .575f);
    case M_G_RIFLE1: return V(0, .060f, .500f);
    case M_G_RIFLE2: return V(0, .062f, .600f);
    case M_G_SMG: return V(0, .062f, .425f);
    case M_G_DMR: return V(0, .062f, .720f);
    case M_G_LONG: return V(0, .072f, .870f);
    case M_G_HEAVY: return V(0, .064f, .700f);
    case M_G_SCATTER: return V(0, .074f, .560f);
    case M_G_PISTOL: return V(0, .057f, .195f);
    case M_G_TUBE: return V(0, .105f, .60f);
    }
    return V(0, .054f, .43f);
}
static bool railed(int mesh) { return mesh >= M_G_RIFLE0 && mesh <= M_G_SCATTER && mesh != M_G_LONG; }

struct Stage {
    View* v = 0;
    const World* w = 0;
    float time = 0;
    static Inst inst(const Xf& m, float s, vec3 t, float flash = 0, float cloak = 0) { return { { m.x.x * s, m.x.y * s, m.x.z * s, m.t.x, m.y.x * s, m.y.y * s, m.y.z * s, m.t.y, m.z.x * s, m.z.y * s, m.z.z * s, m.t.z }, packTint(t), packMisc(flash, cloak), {} }; }
    std::vector<Inst>* list = 0; // near, far or hands
    void put(int mesh, const Xf& m, vec3 tint, float s = 1, float flash = 0, float cloak = 0) { list[mesh].push_back(inst(m, s, tint, flash, cloak)); }
    std::vector<Inst>* bones = 0; // where fighters leave their bones: the view's own list, unless told otherwise
    void fighter(const Fighter& q, vec3 p, float yaw, int gunMesh, float dead) { // dead: 0 standing .. 1 on its back
        using namespace models;
        static const Rest REST[2] = { Rest(-1), Rest(1) };
        Xf bone[BONES];
        const vec3 tint = paintCol(q.crew);
        const float cl = q.job == J_RECON && q.active > 0 && dead <= 0 ? 1.0f : 0, fl = q.flash > 0 ? .2f : 0;
        const bool run = q.pace > 6.2f && q.ground && !q.c.fire;
        const float amp = tmin(.44f, q.pace * .075f), hip = .925f - q.crouch * .46f - amp * .09f + fabsf(sinf(q.stride)) * amp * .07f;
        Xf root = aimXf(p, yaw);
        if (dead > 0) root = aimXf(p + V(0, .16f * dead, 0), yaw, dead * PI / 2 * .97f);
        vec3 hv = V(q.v.x, 0, q.v.z), dir = V(0, 0, 1);
        if (flat(hv) > .3f) {
            hv = norm(hv);
            dir = V(dot(hv, root.x), 0, dot(hv, root.z));
        }
        const float lean = dead > 0 ? 0 : run ? -.20f : clampf(q.pitch, -1, 1) * .55f - .06f;
        Xf body = mul(root, aimXf(V(0, hip, 0), 0, lean));
        const Xf chest = mul(body, twist());
        bone[B_HIP] = mul(root, aimXf(V(0, hip, 0), 0, lean * .3f)), bone[B_CHEST] = chest;
        put(M_PACK0 + q.job, chest, tint, 1, fl, cl);
        // the weapon first; then both hands on it, and arms that reach them
        vec3 wrist[2];
        bool held[2] = { false, false }; // right, left
        if (gunMesh && dead <= 0) {
            const bool tube = gunMesh == M_G_TUBE, handy = gunMesh == M_G_PISTOL;
            const float up = clampf(q.pitch, -1.2f, 1.2f) * .45f + .06f, away = q.knife > .5f ? .16f : 0;
            const vec3 at = models::GRIP + V(tube ? -.10f : handy ? .05f : 0, 0, (handy ? .10f : 0) + away);
            Xf g = mul(body, run ? aimXf(models::GRIP + V(.03f, -.20f, -.05f), .80f, -.32f) : aimXf(at, 0, up));
            put(gunMesh, g, tint, 1, 0, cl);
            if (railed(gunMesh)) put(q.sharp || gunMesh == M_G_DMR ? M_A_SCOPE : M_A_DOT, mul(g, aimXf(V(0, RAIL, .040f), 0)), tint, 1, 0, cl);
            const Xf l = handy ? g : mul(g, aimXf(FOREGRIP + V(0, .010f, 0), 0));
            put(M_GRIPR, g, CLOTHES[q.crew], 1, 0, cl), put(handy ? M_GRIPP : M_GRIPL, l, CLOTHES[q.crew], 1, 0, cl);
            held[0] = held[1] = true;
            wrist[0] = mul(g, WRIST_R), wrist[1] = mul(l, handy ? WRIST_P : WRIST_L);
        }
        for (int s = -1; s <= 1; s += 2) {
            const int k = s > 0;
            const vec3 a = mul(chest, V(s * ARMAT.x, ARMAT.y, ARMAT.z)), bend = rot(body, held[k] ? V(s * (s > 0 ? .30f : .60f), -1, -.15f) : V(s * .4f, 0, -1));
            if (!held[k]) wrist[k] = mul(body, dead > 0 ? V(s * .42f, .14f + s * .10f, -.02f) : V(s * .30f, .02f, .10f));
            const vec3 e = joint(a, wrist[k], UPARM, FOREARM, bend), w1 = e + norm(wrist[k] - e) * FOREARM;
            bone[k ? B_ARML : B_ARMR] = mul(hang(a, e, bend * -1.0f), REST[k].arm);
            bone[k ? B_FOREL : B_FORER] = mul(hang(e, w1, bend * -1.0f), REST[k].fore);
            if (!held[k]) {
                Xf m = hang(w1, w1 * 2 - e, bend * -1.0f);
                if (s < 0) m.x = -m.x;
                put(M_FIST, m, CLOTHES[q.crew], 1, 0, cl);
            }
        }
        { // the head looks where the weapon points, its cheek on the stock
            const bool sights = gunMesh && dead <= 0 && !run;
            Xf h = mul(root, aimXf(V(0, 0, 0), sights ? .04f : 0, dead > 0 ? 0 : clampf(q.pitch, -1, 1) * .7f - (sights ? .10f : 0), sights ? .20f : 0));
            h.t = mul(chest, NECK) + (sights ? rot(root, V(-.045f, -.024f, .028f)) : V(0, 0, 0));
            bone[B_HEAD] = mul(h, REST[1].head);
        }
        for (int s = -1; s <= 1; s += 2) {
            const float ph = q.stride + (s > 0 ? PI : 0);
            vec3 h = V(s * .105f, hip, 0), foot = V(s * .12f, 0, 0) + dir * (sinf(ph) * amp);
            foot.y = tmax(0.0f, cosf(ph)) * amp * .42f;
            if (dead <= 0 && !q.ground) foot = V(s * .13f, .22f + (s > 0 ? .10f : 0), s > 0 ? .16f : -.18f);
            if (q.crouch > .1f && dead <= 0) foot.z += s > 0 ? .20f * q.crouch : -.24f * q.crouch;
            if (dead > 0) foot = V(s * (.12f + .10f * dead), 0, .02f);
            // the heel comes up behind, the toes in front
            float toe = 0;
            if (dead <= 0 && !q.ground) toe = .35f;
            else if (dead <= 0) toe = amp * (2.0f * tmax(0.0f, cosf(ph + .9f)) - .7f * tmax(0.0f, cosf(ph - 1.4f))) * (dot(dir, V(0, 0, 1)) < -.3f ? -.3f : 1.0f) + (s < 0 ? .8f * q.crouch : 0);
            const vec3 ank = foot + V(0, ANKLE + .13f * fabsf(sinf(toe)) * (toe > 0 ? 1.0f : .5f), 0), k = joint(h, ank, THIGH, SHIN, V(s * .10f, 0, 1)), a1 = k + norm(ank - k) * SHIN;
            const int b0 = s > 0 ? B_LEGL : B_LEGR, r = s > 0;
            bone[b0] = mul(root, mul(leg(h, k), REST[r].leg)), bone[b0 + 1] = mul(root, mul(leg(k, a1), REST[r].shin));
            bone[b0 + 2] = mul(root, mul(aimXf(a1, s * .10f, -toe), REST[r].foot));
        }
        std::vector<Inst>& to = bones ? *bones : v->bones;
        Inst skin = inst(bone[B_CHEST], 1, tint, fl, cl);
        skin.spare[0] = (u32)to.size() + 1;
        list[M_SOLDIER0 + q.crew].push_back(skin);
        for (const Xf& b : bone) to.push_back(inst(b, 1, V(0, 0, 0)));
    }
    // far away a fighter is one piece: six steps of a walk, standing, and fallen, melted together from the real parts
    static void crowd(models::Builder& b) {
        static const float CELLS[CROWD_LODS] = { 28, 13, 7.5f, 4.6f };
        std::vector<std::vector<Vtx>> made(CREWS * POSES * CROWD_LODS);
        gang().run(CREWS * POSES, 1, [&](int job) {
                const int c = job / POSES, k = job % POSES;
                std::vector<Inst> parts[M_COUNT], bones;
                Stage st;
                st.list = parts, st.bones = &bones;
                Fighter q;
                q.crew = c, q.job = J_ENGI, q.alive = k < STEPS + 1;
                if (k < STEPS) q.pace = 5.2f, q.v = V(0, 0, 5.2f), q.stride = 2 * PI * k / STEPS;
                st.fighter(q, V(0, 0, 0), 0, M_G_RIFLE0 + c, k == POSES - 1 ? 1.0f : 0);
                std::vector<Vtx> v;
                for (int m = 0; m < M_BAKED; m++)
                    for (const Inst& i : parts[m])
                        for (u32 n = b.low[1][m].first; n < b.low[1][m].first + b.low[1][m].count; n++) {
                            Vtx a = b.v[n];
                            const vec3 p = V(a.p[0], a.p[1], a.p[2]), e = V(a.n[0], a.n[1], a.n[2]);
                            vec3 P = V(0, 0, 0), E = V(0, 0, 0);
                            const bool skin = i.spare[0] && a.n[3] == MT_BAKED;
                            for (int z = 0; z < (skin ? 2 : 1); z++) {
                                const float* r = skin ? bones[i.spare[0] - 1 + a.c[z]].r : i.r;
                                const float k = !skin ? 1 : z ? 1 - a.c[2] / 255.0f : a.c[2] / 255.0f;
                                P += V(r[0] * p.x + r[4] * p.y + r[8] * p.z + r[3], r[1] * p.x + r[5] * p.y + r[9] * p.z + r[7], r[2] * p.x + r[6] * p.y + r[10] * p.z + r[11]) * k;
                                E += V(r[0] * e.x + r[4] * e.y + r[8] * e.z, r[1] * e.x + r[5] * e.y + r[9] * e.z, r[2] * e.x + r[6] * e.y + r[10] * e.z) * k;
                            }
                            E = norm(E) * 127;
                            a.p[0] = P.x, a.p[1] = P.y, a.p[2] = P.z, a.n[0] = (int8_t)E.x, a.n[1] = (int8_t)E.y, a.n[2] = (int8_t)E.z;
                            v.push_back(a);
                        }
                made[job * CROWD_LODS] = v; // the nearest of them keep their textures
                for (Vtx& a : v) { // the others only take a color from it
                    if (a.n[3] != MT_BAKED) continue;
                    const Sheet& s = b.sheet[a.c[3]];
                    const int T = Sheet::T;
                    const float* t = &s.tiny[((size_t)tmin(T - 1, a.u[1] * T / 65536) * T + tmin(T - 1, a.u[0] * T / 65536)) * 4];
                    for (int x = 0; x < 3; x++) a.c[x] = (u8)(clampf(t[3] > .5f ? t[x] / .16f : t[x], 0, 1) * 255 + .5f); // as in mesh.frag
                    a.c[3] = t[3] > .5f ? 0 : 255, a.n[3] = MT_PLAIN, a.u[0] = a.u[1] = 0;
                }
                for (int l = 1; l < CROWD_LODS; l++) {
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
        LOG("crowd: %d, %d, %d, %d triangles for a fighter further and further away, %d close by", most[0], most[1], most[2], most[3], (int)(b.range[M_SOLDIER0].count + b.range[M_PACK3].count + b.range[M_G_RIFLE0].count + b.range[M_GRIPR].count + b.range[M_GRIPL].count) / 3);
    }
    static void men(const Game& g, int hide, std::vector<Man>& o) { // the crowd for the card, once a tick; it moves them between two ticks by itself
        o.resize(g.f.size());
        u32 tint[CREWS];
        for (int c = 0; c < CREWS; c++) tint[c] = packTint(mix(paintCol(c), CREWCOL[c] * .7f, .35f)); // a little brighter, to tell them apart from afar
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
            m = { { q.old.x, q.old.y - sink, q.old.z, y }, { q.p.x, q.p.y - sink, q.p.z, y + wrapAngle(q.yaw - q.oldYaw) }, (u32)(q.crew * POSES + k), tint[q.crew], packMisc(q.flash > 0 ? .2f : 0, q.alive && q.job == J_RECON && q.active > 0 ? 1.0f : 0), 0 };
        });
    }
    void machine(const Machine& o, vec3 p, float yaw) {
        const vec3 t = paintCol(o.crew);
        const float fl = o.flash > 0 ? .35f : 0;
        Machine q = o; // as it stands in this picture, between two ticks
        q.p = p, q.yaw = yaw;
        const Xf x = aimXf(p, yaw, o.pitch, o.roll);
        auto spin = [](float a) { return Xf{ V(1, 0, 0), V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a)), V(0, 0, 0) }; }; // about the axle
        if (o.kind == C_SHIP) {
            put(M_SHIP, x, t, 1, fl);
            const float lean = clampf(dot(o.v, x.z) * .016f, -.35f, .75f);
            for (int s = -1; s <= 1; s += 2) {
                const float a = time * 31 * s + (s > 0 ? 0 : 1);
                const Xf turn = { V(cosf(a), 0, -sinf(a)), V(0, 1, 0), V(sinf(a), 0, cosf(a)), V(0, 0, 0) };
                put(M_FAN, mul(x, mul(aimXf(V(s * 3.36f, .28f, -.02f), 0, -lean), o.driver >= 0 || !o.age ? turn : aimXf(V(0, 0, 0), 0))), t, 1, fl);
            }
            return;
        }
        float gp;
        const Xf u = Game::onHull(q, gp);
        if (o.kind == C_TANK) {
            put(M_TANK, x, t, 1, fl), put(M_TANKTUR, u, t, 1, fl);
            const float kick = o.driver >= 0 && o.cool > 1.9f ? (o.cool - 1.9f) * 1.2f : 0;
            put(M_TANKGUN, mul(u, mul(aimXf(V(0, .42f, 1.15f), 0, gp), aimXf(V(0, 0, -kick), 0))), t, 1, fl);
        } else if (o.kind == C_BUGGY) {
            put(M_BUGGY, x, t, 1, fl), put(M_BUGGYGUN, mul(u, aimXf(V(0, 0, 0), 0, gp)), t, 1, fl);
            for (int i = 0; i < 4; i++) put(M_WHEELS, mul(x, mul(aimXf(V(i & 1 ? .87f : -.87f, .47f, i & 2 ? 1.42f : -1.42f), i & 2 ? o.steer : 0), spin(o.walk / .47f))), t, 1, fl);
        } else {
            put(M_APC, x, t, 1, fl), put(M_APCGUN, mul(u, aimXf(V(0, 0, 0), 0, gp)), t, 1, fl);
            for (int i = 0; i < 8; i++) put(M_WHEELB, mul(x, mul(aimXf(V(i & 1 ? 1.22f : -1.22f, .56f, -2.25f + (i / 2) * 1.5f), i / 2 == 3 ? o.steer : i / 2 == 2 ? o.steer * .55f : 0), spin(o.walk / .56f))), t, 1, fl);
            const float a = o.ramp * 2.15f;
            put(M_RAMP, mul(x, Xf{ V(1, 0, 0), V(0, cosf(a), -sinf(a)), V(0, sinf(a), cosf(a)), V(0, .84f, -3.45f) }), t, 1, fl);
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
            if (d < 420) list = lit(p, 60, 160), put(M_POINT, aimXf(p, W.site[W.beaconSite[b]].yaw), c * .8f);
            float k = .10f + .12f * g.post[b].hold;
            streak(p + V(0, 3.4f, 0), p + V(0, 34, 0), .30f, c * k), streak(p + V(0, 3.4f, 0), p + V(0, 24, 0), 1.3f, c * (k * .45f));
            glow(p + V(0, 3.15f, 0), 1.5f, c * .35f);
        }
        for (const Prop& o : W.prop) {
            static const float SIZE[P_KINDS] = { 14, 16, 4, 5, 6, 2.2f, 5, 5 };
            float r = SIZE[o.kind] * o.s, d = len(o.p - v->cam);
            if (d > (o.kind == P_SCRUB ? 230 : 260 + r * 65) || (d > 60 && !v->sees(o.p + V(0, r * .4f, 0), r))) continue;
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
            list = lit(p, 15, 30);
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
            if (o.kind == C_SHIP && o.driver >= 0)
                for (int s = -1; s <= 1; s += 2) glow(mul(aimXf(p, o.yaw, o.pitch, o.roll), V(s * .56f, .42f, -2.8f)), .42f, V(1, .55f, .22f) * .8f);
        }
        for (const Support& q : g.sup) {
            if (q.kind != B_POD) continue;
            const vec3 p = q.p + V(0, g.podHeight(q), 0);
            if (!v->sees(p, 3)) continue;
            list = lit(p, 30, 90), put(M_POD, aimXf(p, .4f), paintCol(q.crew));
            if (q.t < 0) glow(p, 1.6f, V(1, .6f, .25f) * 1.5f), streak(p + V(0, 26, 0), p, .5f, V(1, .55f, .2f));
            else { // how far it reaches
                const vec3 c = crewCol(q.crew) * (.5f + .2f * sinf(time * 3));
                for (int i = 0; i < 40; i++) {
                    auto P = [&](int k) { const float a = k * PI / 20; vec3 e = q.p + V(sinf(a) * 7, 0, cosf(a) * 7); return V(e.x, W.floorAt(e + V(0, .8f, 0), .1f) + .12f, e.z); };
                    streak(P(i), P(i + 1), .035f, c);
                }
            }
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
                if (q.gun != G_TANK) put(M_ROCKET, aimXf(q.p, aimYaw(d), asinf(clampf(d.y, -1, 1))), NOBODY, 1.4f);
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
            if (W.site[i].kind == K_LIGHT) { // a red lamp on the mast
                const float k = powf(.5f + .5f * sinf(time * 2.2f + i), 6);
                glow(W.site[i].p + V(0, 42.1f, 0), 2.5f, V(1, .12f, .05f) * (.3f + 2 * k));
            } else if (W.site[i].kind == K_PLUG) { // the reactor throws its light into the sky, in its owner's color
                const vec3 p = W.site[i].p + V(0, 23.4f, 0), c = crewCol(g.hold[i].owner) * (.85f + .15f * sinf(time * 5));
                streak(p, p + V(0, 520, 0), 1.1f, c * .75f), streak(p, p + V(0, 420, 0), 4.5f, c * .16f), glow(p, 9, c * .55f);
                if (v->lights.size() < 16) v->lights.push_back({ p - V(0, 9, 0), 34, c * 1.6f });
            }
    }
};
// where your weapon is, in front of your eyes
struct Hold1 {
    float aim = 0, sway[2] = {}, kick = 0, dip = 0, run = 0, flash = 0, was = 0;
    static float sightOf(int mesh) { return mesh == M_G_PISTOL ? .0825f : mesh == M_G_TUBE ? .163f : RAIL + OPTIC; }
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
        vec3 hip = V(-.155f, -.175f, .30f + pis * .12f), ads = V(mesh == M_G_TUBE ? -.058f : 0, -sightOf(mesh), .21f + pis * .15f);
        vec3 o = mix(hip, ads, aim);
        o += V(b1 * .012f - sway[0] * .5f, b2 * .012f - sway[1] * .4f + sinf(st.time * 1.6f) * .0015f, 0) + V(.05f, -.05f, -.02f) * run + V(0, -.26f, -.05f) * dip + V(.02f, -.09f, 0) * rel - V(0, -.006f, .045f) * (kick * (1 - .4f * aim));
        const float bump = q.ground ? 0 : .012f;
        o.y += clampf(q.v.y * -.004f, -.02f, .02f) + bump;
        float yaw = sway[0] * .6f + run * .75f + rel * .35f, pitch = kick * .055f * (1 - .5f * aim) - sway[1] * .5f - run * .42f - dip * .7f - rel * .55f;
        const float hit = sinf(PI * clampf((q.knife - .42f) / .38f, 0, 1)); // the butt comes round
        o += V(.10f, .04f, .16f) * hit, yaw -= 1.25f * hit, pitch += .25f * hit;
        Xf cam = { -v.r, v.u, v.f, v.cam }, x = mul(cam, aimXf(o, yaw, pitch, -rel * .5f + run * .15f));
        const vec3 t = paintCol(q.crew);
        const float cl = q.job == J_RECON && q.active > 0 ? 1.0f : 0;
        st.list = v.hands;
        const int part = g.barrelOf(q);
        const vec3 end = tipOf(mesh);
        if (!((gun == G_LONG || g.scoped(q)) && aim > .75f)) { // through a scope there is only the picture in it
            if (railed(mesh)) st.put(g.scoped(q) ? M_A_SCOPE : M_A_DOT, mul(x, aimXf(V(0, RAIL, .040f), 0)), t, 1, 0, cl);
            if (part == 1 + A_SUPP) st.put(M_A_SUPP, mul(x, aimXf(end - V(0, 0, .02f), 0)), t, 1, 0, cl);
            if (part == 1 + A_COMP) st.put(M_A_SUPP, mul(x, aimXf(end - V(0, 0, .02f), 0)), t, .5f, 0, cl);
            if (part == 1 + A_LONG) st.put(M_A_SUPP, mul(x, Xf{ V(.62f, 0, 0), V(0, .62f, 0), V(0, 0, 1.2f), end + V(0, 0, .02f) }), t, 1, 0, cl);
            st.put(mesh, x, t, 1, 0, cl), st.put(M_HANDR, x, models::CLOTHES[q.crew], 1, 0, cl);
            st.put(pis ? M_HANDP : M_HANDL, pis ? x : mul(x, aimXf(FOREGRIP + V(0, mesh == M_G_TUBE ? .012f : .010f, 0), 0)), models::CLOTHES[q.crew], 1, 0, cl);
        }
        if (flash > 0) {
            vec3 m = mul(x, end + V(0, 0, part ? .14f : .02f));
            float s = (.05f + .05f * rnd()) * (1 + GUN[gun].kick * .25f) * (1 - .45f * aim) * (part == 1 + A_SUPP ? .3f : 1);
            st.glow(m, s, V(1, .75f, .35f) * 2.2f), st.glow(m, s * 2.6f, V(1, .5f, .2f) * .35f);
            v.lights.insert(v.lights.begin(), { v.cam + v.f * 1.2f, 9, V(1, .7f, .35f) * 1.5f });
            if (v.lights.size() > 16) v.lights.pop_back();
        }
    }
};
