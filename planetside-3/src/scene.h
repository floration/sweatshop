// scene.h - turns the state of the war into instances, sparks and a camera: walking legs, arms that reach the weapon, turning wheels, what you hold.
#pragma once
#include "game.h"
#include "render.h"
#include <algorithm>
#include <array>
#include <set>

static const vec3 NOBODY = { .62f, .60f, .56f };
static const vec3 GOLDEN = { 1, .75f, .30f };
static vec3 crewCol(int c) { return c < 0 ? NOBODY : CREWCOL[c]; }
static vec3 paintCol(int c) { return c < 0 ? V(.42f, .41f, .39f) : c == 0 ? V(.135f, .030f, .024f) : c == 1 ? V(.105f, .150f, .070f) : V(.090f, .140f, .220f); } // what the crews paint their things with
static vec3 tipOf(int mesh) { return FIT[mesh].tip; } // where a weapon's barrel ends, from its grip
static bool railed(int mesh) { return FIT[mesh].rail; }

struct Stage {
    View* v = 0;
    const World* w = 0;
    float time = 0, close = Renderer::CLOSE; // nearer than this fighters are posed here
    vec3 muzzleOff = { 0, 0, 0 };            // from your eye to your own muzzle: your tracers start there
    static Inst inst(const Xf& m, float s, vec3 t, float flash = 0, float cloak = 0) { return { { m.x.x * s, m.x.y * s, m.x.z * s, m.t.x, m.y.x * s, m.y.y * s, m.y.z * s, m.t.y, m.z.x * s, m.z.y * s, m.z.z * s, m.t.z }, packTint(t), packMisc(flash, cloak), {} }; }
    std::vector<Inst>* list = 0; // near, far or hands
    u32 skin = 0; // what is put down now wears this, see lookBits()
    void put(int mesh, const Xf& m, vec3 tint, float s = 1, float flash = 0, float cloak = 0) { list[mesh].push_back(inst(m, s, tint, flash, cloak)), list[mesh].back().spare[1] = skin; }
    static float glare(const Fighter& q) { return q.flash > .12f ? .7f : q.flash > 0 ? .2f : 0; } // somebody you hit lights up more than the others
    std::vector<Inst>* bones = 0; // where fighters leave their bones: the view's own list, unless told otherwise
    u32 armor = 0;                // the skin of the armor of whoever is posed next
    const Xf* saddle = 0;         // set: astride something, here
    vec3 astride = { 0, 0, 0 };   // the hip, as the saddle sees it
    bool steers = false;
    static u32 armorOf(const Game& g, int i) { // what somebody's armor looks like: yours, and from the seventh prestige on that of your 25
        if (g.me < 0 || g.range) return 0;
        const Fighter& q = g.f[i];
        if (i != g.me && !(g.prestige >= 7 && q.crew == g.f[g.me].crew && g.groupOf(i) >= 0 && g.groupOf(i) <= 1)) return 0;
        const int job = g.f[g.me].job, id = g.prestige >= 10 ? (int)LK_GOLD : g.final_[FC_SELF] ? (int)LK_FINAL : g.jobSkin[job];
        return bitsOf(anyLook(JOBSPECIAL[job], id, q.crew));
    }
    static u32 craftBits(int kind, int id, int army) {
        const u32 b = id ? bitsOf(anyLook(CRAFTSPECIAL[kind < CRAFTS ? kind : 0], id, army)) : 0;
        return b ? b | 128 : 0;
    }
    void fighter(const Fighter& q, vec3 p, float yaw, int gunMesh, float dead) { // dead: 0 standing .. 1 on its back
        using namespace models;
        static const Rest REST[2] = { Rest(-1), Rest(1) };
        Xf bone[BONES];
        const vec3 tint = paintCol(q.crew);
        const float cl = q.job == J_RECON && q.active > 0 && dead <= 0 ? 1.0f : 0, fl = glare(q);
        const bool run = q.pace > 6.2f && q.ground && !q.c.fire;
        const float amp = saddle ? 0 : tmin(.44f, q.pace * .075f), hip = saddle ? astride.y : .925f - q.crouch * .46f - amp * .09f + fabsf(sinf(q.stride)) * amp * .07f;
        Xf root = aimXf(p, yaw);
        if (saddle) root = mul(*saddle, aimXf(V(astride.x, 0, astride.z), 0));
        const u32 keep = skin;
        const int gone = dead > 0 ? q.gone_ : 0;
        if (dead > 0) root = aimXf(p + V(0, .16f * dead, 0), yaw, dead * PI / 2 * .97f);
        vec3 hv = V(q.v.x, 0, q.v.z), dir = V(0, 0, 1);
        if (flat(hv) > .3f) {
            hv = norm(hv);
            dir = V(dot(hv, root.x), 0, dot(hv, root.z));
        }
        const float lean = saddle ? -.22f : dead > 0 ? 0 : run ? -.20f : clampf(q.pitch, -1, 1) * .55f - .06f;
        Xf body = mul(root, aimXf(V(0, hip, 0), 0, lean));
        const Xf chest = mul(body, twist());
        bone[B_HIP] = mul(root, aimXf(V(0, hip, 0), 0, lean * .3f)), bone[B_CHEST] = chest;
        skin = armor;
        if (q.job >= J_RECON && q.job <= J_HEAVY) put(M_PACK0 + q.job - J_RECON, chest, tint, 1, fl, cl); // the five that were sculpted, and what each army puts on top
        put(M_GEAR0 + q.job * 3 + q.crew, chest, tint, 1, fl, cl);
        skin = keep;
        // the weapon first; then both hands on it, and arms that reach them
        vec3 wrist[2];
        bool held[2] = { false, false }; // right, left
        if (gunMesh && dead <= 0) {
            const bool tube = FIT[gunMesh].tube, handy = FIT[gunMesh].handy;
            const float up = clampf(q.pitch, -1.2f, 1.2f) * .45f + .06f, away = q.knife > .5f ? .16f : 0;
            const vec3 at = models::GRIP + V(tube ? -.10f : handy ? .05f : 0, 0, (handy ? .10f : 0) + away);
            Xf g = mul(body, run ? aimXf(models::GRIP + V(.03f, -.20f, -.05f), .80f, -.32f) : aimXf(at, 0, up));
            const int kind = FIT[gunMesh].made ? (gunMesh - M_KIT0) / 3 : -1;
            const bool twin = kind == KD_TWINS;
            put(gunMesh, g, kind >= 0 ? paintCol((gunMesh - M_KIT0) % 3) : tint, 1, 0, cl);
            if (twin && !run) { // one in each hand
                const Xf o = mul(body, aimXf(at + V(.26f, 0, 0), 0, up));
                Xf fist = o;
                fist.x = -fist.x;
                put(gunMesh, o, paintCol((gunMesh - M_KIT0) % 3), 1, 0, cl), put(M_GRIPR, g, CLOTHES[q.crew], 1, 0, cl), put(M_GRIPR, fist, CLOTHES[q.crew], 1, 0, cl);
                held[0] = held[1] = true, wrist[0] = mul(g, WRIST_R), wrist[1] = mul(fist, WRIST_R);
            }
            if (railed(gunMesh)) put(q.sharp || gunMesh == M_G_DMR || kind == KD_MARKSMAN ? M_A_SCOPE : M_A_DOT, mul(g, aimXf(V(0, RAIL, .040f), 0)), tint, 1, 0, cl);
            else if (kind >= 0 && tube) put(M_A_DOT, mul(g, aimXf(V(.067f, FIT[gunMesh].sight - OPTIC, .040f), 0)), tint, 1, 0, cl);
            const Xf l = handy ? g : mul(g, aimXf(FOREGRIP + V(0, .010f, 0), 0));
            if (!held[0]) {
                put(M_GRIPR, g, CLOTHES[q.crew], 1, 0, cl), put(handy ? M_GRIPP : M_GRIPL, l, CLOTHES[q.crew], 1, 0, cl);
                held[0] = held[1] = true;
                wrist[0] = mul(g, WRIST_R), wrist[1] = mul(l, handy ? WRIST_P : WRIST_L);
            }
        }
        for (int s = -1; s <= 1; s += 2) {
            const int k = s > 0;
            const vec3 a = mul(chest, V(s * ARMAT.x, ARMAT.y, ARMAT.z)), bend = rot(body, held[k] ? V(s * (s > 0 ? .30f : .60f), -1, -.15f) : V(s * .4f, 0, -1));
            if (saddle) wrist[k] = steers ? mul(*saddle, V(s * .36f, 1.16f, .33f)) : mul(root, V(s * .20f, hip + .12f, .42f));
            else if (!held[k]) wrist[k] = mul(body, dead > 0 ? V(s * .42f, .14f + s * .10f, -.02f) : V(s * .30f, .02f, .10f));
            const vec3 e = joint(a, wrist[k], UPARM, FOREARM, bend), w1 = e + norm(wrist[k] - e) * FOREARM;
            bone[k ? B_ARML : B_ARMR] = mul(hang(a, e, bend * -1.0f), REST[k].arm);
            bone[k ? B_FOREL : B_FORER] = mul(hang(e, w1, bend * -1.0f), REST[k].fore);
            if (gone >> (s > 0 ? 1 : 2) & 1) { bone[k ? B_ARML : B_ARMR] = bone[k ? B_FOREL : B_FORER] = none(a); continue; }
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
            bone[B_HEAD] = gone & 1 ? none(h.t) : mul(h, REST[1].head);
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
            if (saddle) foot = V(s * .33f, .40f, .22f), toe = 0;
            const vec3 ank = foot + V(0, ANKLE + .13f * fabsf(sinf(toe)) * (toe > 0 ? 1.0f : .5f), 0), k = joint(h, ank, THIGH, SHIN, V(s * (saddle ? .7f : .10f), 0, 1)), a1 = k + norm(ank - k) * SHIN;
            const int b0 = s > 0 ? B_LEGL : B_LEGR, r = s > 0;
            if (gone >> (s > 0 ? 3 : 4) & 1) { bone[b0] = bone[b0 + 1] = bone[b0 + 2] = none(mul(root, h)); continue; }
            bone[b0] = mul(root, mul(leg(h, k), REST[r].leg)), bone[b0 + 1] = mul(root, mul(leg(k, a1), REST[r].shin));
            bone[b0 + 2] = mul(root, mul(aimXf(a1, s * .10f, -toe), REST[r].foot));
        }
        whole(q, bone, fl, cl);
    }
    void whole(const Fighter& q, const Xf* bone, float fl, float cl) { // the skin over all those bones
        std::vector<Inst>& to = bones ? *bones : v->bones;
        Inst one = inst(bone[models::B_CHEST], 1, paintCol(q.crew), fl, cl);
        one.spare[0] = (u32)to.size() + 1, one.spare[1] = armor;
        list[M_SOLDIER0 + q.crew].push_back(one);
        for (int k = 0; k < models::BONES; k++) to.push_back(inst(bone[k], 1, V(0, 0, 0)));
    }
    void fallen(const World& w_, const Fighter& q, const Game::Doll& d, float a, float sink) { // the same soldier on the joints of a body that fell, see ragdoll.inl
        using namespace models;
        static const Rest REST[2] = { Rest(-1), Rest(1) };
        vec3 p[Game::DOLLS];
        for (int k = 0; k < Game::DOLLS; k++) p[k] = mix(d.old[k], d.p[k], a) - V(0, sink, 0);
        auto frame = [](vec3 at, vec3 up, vec3 left) { // y along up, x as near to the left side as it goes
            const vec3 y = norm(up), z = norm(cross(left, y));
            return Xf{ cross(y, z), y, z, at };
        };
        auto pole = [](vec3 from, vec3 mid, vec3 to, vec3 usual) { const vec3 k = mid - (from + to) * .5f; return k * 4 + usual * .12f; }; // which way a knee or an elbow points
        Xf bone[BONES];
        const int gone = q.gone_;
        const vec3 up = p[Game::D_NECK] - p[Game::D_HIP];
        const Xf chest = frame(p[Game::D_HIP], up, p[Game::D_SHL] - p[Game::D_SHR]);
        const vec3 legs = (p[Game::D_KNL] + p[Game::D_KNR]) * .5f - p[Game::D_HIP];
        bone[B_CHEST] = chest, bone[B_HIP] = frame(p[Game::D_HIP], chest.y * .8f - legs * .8f, p[Game::D_HIL] - p[Game::D_HIR]);
        const u32 keep = skin;
        skin = armor;
        if (q.job >= J_RECON && q.job <= J_HEAVY) put(M_PACK0 + q.job - J_RECON, chest, paintCol(q.crew));
        put(M_GEAR0 + q.job * 3 + q.crew, chest, paintCol(q.crew));
        skin = keep;
        bone[B_HEAD] = gone & 1 ? none(p[Game::D_NECK]) : mul(frame(p[Game::D_NECK], p[Game::D_HEAD] - p[Game::D_NECK] - chest.z * .02f, rotAxis(chest.x, chest.y, -TWIST * d.twist)), REST[1].head);
        for (int k = 0; k < 2; k++) { // k: 1 the left side, as above
            const int o = 1 - k;
            const vec3 a0 = p[Game::D_SHL + o], e = p[Game::D_ELL + o], w = p[Game::D_WRL + o], out = pole(a0, e, w, chest.z * -1.0f);
            bone[k ? B_ARML : B_ARMR] = mul(hang(a0, e, out * -1.0f), REST[k].arm), bone[k ? B_FOREL : B_FORER] = mul(hang(e, w, out * -1.0f), REST[k].fore);
            if (gone >> (k ? 1 : 2) & 1) bone[k ? B_ARML : B_ARMR] = bone[k ? B_FOREL : B_FORER] = none(a0);
            else {
                vec3 tip = w + norm(w - e) * .15f; // the hand lies flat on the floor, its fingers do not go in
                tip.y = tmax(tip.y, w_.floorAt(w + V(0, sink, 0), .1f, .1f) + .07f - sink);
                Xf m = hang(w, tip, out * -1.0f);
                if (!k) m.x = -m.x;
                put(M_FIST, m, CLOTHES[q.crew]);
            }
            const vec3 h = p[Game::D_HIL + o], n = p[Game::D_KNL + o], f = p[Game::D_ANL + o], toe = p[Game::D_TOL + o], fore = pole(h, n, f, norm(cross(f - h, bone[B_HIP].x)));
            const int b0 = k ? B_LEGL : B_LEGR;
            if (gone >> (k ? 3 : 4) & 1) { bone[b0] = bone[b0 + 1] = bone[b0 + 2] = none(h); continue; }
            auto limb = [&](vec3 from, vec3 to) { const vec3 y = norm(from - to), x = norm(cross(y, fore)); return Xf{ x, y, cross(x, y), from }; };
            bone[b0] = mul(limb(h, n), REST[k].leg), bone[b0 + 1] = mul(limb(n, f), REST[k].shin);
            const vec3 z = norm(toe - f + norm(n - f) * .04f), x = norm(cross(n - f, z));
            bone[b0 + 2] = mul(Xf{ x, cross(z, x), z, f }, REST[k].foot);
        }
        whole(q, bone, 0, 0);
    }
    static Xf none(vec3 at) { return { V(0, 0, 0), V(0, 0, 0), V(0, 0, 0), at }; } // a limb that is gone draws together where it was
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
            vec3 o_ = V(0, 0, 0);
            if (const Game::Doll* d = g.dollOf(i)) { // the piece that lies on its back, laid where the bones are
                const vec3 up = d->p[Game::D_NECK] - d->p[Game::D_HIP];
                if (up.y > .42f) k = STEPS;
                else o_ = aimDir(q.yaw, 0) * .92f;
            }
            m = { { q.old.x + o_.x, q.old.y - sink, q.old.z + o_.z, y }, { q.p.x + o_.x, q.p.y - sink, q.p.z + o_.z, y + wrapAngle(q.yaw - q.oldYaw) }, (u32)(q.crew * POSES + k), tint[q.crew], packMisc(glare(q), q.alive && q.job == J_RECON && q.active > 0 ? 1.0f : 0), 0 };
        });
    }
    void machine(const Machine& o, vec3 p, float yaw) {
        const vec3 t = paintCol(o.make); // whoever has stolen it, it looks like those who built it
        const float fl = o.flash > 0 ? .35f : 0;
        Machine q = o; // as it stands in this picture, between two ticks
        q.p = p, q.yaw = yaw;
        if (isGiant(o.kind)) { giant(q); return; }
        const Xf x = aimXf(p, yaw, o.pitch, o.roll);
        struct Back { u32& s; u32 was; ~Back() { s = was; } } back = { skin, skin };
        skin = craftBits(o.kind, o.skin, o.make);
        if (o.skin >= LOOKS && o.skin < ALLLOOKS) put(M_CSPEC0 + o.kind * SPECIALS + o.skin - LOOKS, x, t, 1, fl);
        static const int ADD[CRAFTS] = { -1, 0, -1, 1, -1, 2, 3, -1, -1 };
        if (ADD[o.kind] >= 0) put(M_ADD0 + ADD[o.kind] * 3 + o.make, x, t, 1, fl);
        auto wheels = [&](int mesh, float side, float y, const float* z, int n, int turning, float R) {
            for (int i = 0; i < n * 2; i++) put(mesh, mul(x, mul(aimXf(V(i & 1 ? side : -side, y, z[i / 2]), i / 2 < turning ? o.steer * (i / 2 ? .55f : 1) : 0), Xf{ V(1, 0, 0), V(0, cosf(o.walk / R), sinf(o.walk / R)), V(0, -sinf(o.walk / R), cosf(o.walk / R)), V(0, 0, 0) })), t, 1, fl);
        };
        auto fan = [&](vec3 at, float R, float turn, float lean) {
            put(M_ROTOR, mul(x, mul(aimXf(at, 0, lean), Xf{ V(cosf(turn), 0, -sinf(turn)), V(0, 1, 0), V(sinf(turn), 0, cosf(turn)), V(0, 0, 0) })), t, R, fl);
        };
        // the gun of the second seat
        if (CRAFT[o.kind].gun2 >= 0 && (o.kind != C_TRUCK || o.back_ == BK_FLAK)) {
            const Xf g2 = aimXf(mul(x, Game::mount2(q)), o.gyaw, o.gpitch);
            put(o.kind == C_TRUCK ? M_FLAKGUN : o.kind == C_DROP ? M_DOORGUN : M_TOPGUN, g2, t, 1, fl);
        }
        if (o.kind == C_QUAD) {
            static const float Z[2] = { .84f, -.84f };
            put(M_HULL0 + X_QUADM * 3 + o.make, x, t, 1, fl), wheels(M_WHEELQ, .58f, .36f, Z, 2, 1, .36f);
            return;
        }
        if (o.kind == C_TRUCK) {
            put(M_HULL0 + X_TRUCKM * 3 + o.make, x, t, 1, fl), put(M_BACK0 + o.back_, x, t, 1, fl), wheels(M_WHEELB, 1.02f, .56f, models::TRUCKAXLE, 3, 1, .56f);
            return;
        }
        if (o.kind == C_ARTY) {
            put(M_HULL0 + X_ARTYM * 3 + o.make, x, t, 1, fl), wheels(M_WHEELB, 1.04f, .56f, models::ARTYAXLE, 4, 2, .56f);
            put(M_ROCKETS0 + o.make, mul(x, aimXf(V(0, 2.3f, -1.4f), wrapAngle(o.tyaw - yaw), o.tpitch)), t, 1, fl);
            return;
        }
        if (o.kind == C_DROP) {
            put(M_HULL0 + X_DROPM * 3 + o.make, x, t, 1, fl);
            const float lean = clampf(dot(o.v, x.z) * .014f, -.3f, .6f);
            for (int i = 0; i < models::DROPFAN[o.make].n; i++) fan(models::dropFan(o.make, i), models::DROPFAN[o.make].R, o.walk * 24 * (i & 1 ? 1 : -1) + i, -lean * .3f);
            return;
        }
        if (o.kind == C_INTER) {
            put(M_HULL0 + X_INTERM * 3 + o.make, x, t, 1, fl);
            if (o.power > .3f) glow(mul(x, V(0, 0, -3.5f)), .55f + .25f * (len(o.v) > 85), V(1, .55f, .22f) * o.power);
            return;
        }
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
            put(M_TANK, x, t, 1, fl), put(M_TANKTUR, u, t, 1, fl), put(M_ADD0 + 4 * 3 + o.make, u, t, 1, fl);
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
    enum { X_QUADM, X_TRUCKM, X_DROPM, X_ARTYM, X_INTERM }; // as in machines.h
    void giant(const Machine& o) { // the body, and every piece that is still on it
        const int n = o.kind - C_GIANT, base = M_GIANT0 + n * (GPARTS + 1);
        if (o.lean > .97f) return;
        const vec3 t = paintCol(o.make);
        const float fl = o.flash > 0 ? .25f : 0;
        const Xf x = aimXf(o.p, o.yaw, o.pitch, o.roll);
        const u32 keep = skin;
        skin = craftBits(o.kind, o.skin, o.make);
        put(base, x, t, 1, fl);
        const bool open = [&] { for (int j = 0; j < GPARTS; j++) if (PIECE[n][j].name && PIECE[n][j].what != GP_HEART && o.part[j] > 0) return false; return true; }();
        for (int j = 0; j < GPARTS; j++) {
            const Piece& P = PIECE[n][j];
            if (!P.name || o.part[j] <= 0) continue;
            Xf m = aimXf(P.c, 0);
            if (P.what == GP_GUN && (n == 0 || n == 1 || n == 3 || n == 4 || n == 6 || n == 7)) { // it follows what it aims at
                const vec3 d = o.aim - mul(x, P.c), l = V(dot(d, x.x), dot(d, x.y), dot(d, x.z));
                const float far_ = tmax(1.0f, sqrtf(l.x * l.x + l.z * l.z)), limit = n == 0 && j != 2 ? 2.2f : n == 0 ? 3.2f : n == 7 ? .6f : 1.5f;
                float a = aimYaw(l);
                if (n == 0 && j == 2 && o.driver < 0) a = PI;
                m = aimXf(P.c, clampf(a, -limit, limit), clampf(atan2f(l.y, far_) + .05f, -.7f, .5f));
                if (o.back_ == j && o.gcool > .1f) m.t = m.t - m.z * (o.gcool * 2.2f);
            }
            if (n == 3 && P.what == GP_MOVE) { const float a = o.walk * .5f + time * (o.driver >= 0 ? 1.3f : 0); m = { V(cosf(a), sinf(a), 0), V(-sinf(a), cosf(a), 0), V(0, 0, 1), P.c }; }
            if (n == 8 && P.what == GP_MOVE) m = aimXf(P.c, time * (j == 1 ? .25f : -.35f));
            if (n == 8 && P.what == GP_OWN) m = aimXf(P.c, time * .12f);
            put(base + 1 + j, mul(x, m), t, 1, fl);
            if (n == 5 && P.what == GP_MOVE) for (int s = -1; s <= 1; s += 2) put(M_ROTOR, mul(x, aimXf(P.c + V(0, 0, s * 2.4f), time * 17 * s)), t, 2.1f, fl);
            if (P.what == GP_HEART && open) glow(mul(x, P.c), tmax(P.h.x, P.h.y) * 1.9f, V(1, .5f, .2f) * (.5f + .3f * sinf(time * 7)));
        }
        if (n == 4) { // six legs: three stand while three go
            const float go = clampf(flat(o.v) / 1.2f, 0, 1);
            for (int i = 0; i < 6; i++) {
                const int s = i & 1 ? 1 : -1, r = i / 2; // r: 0 in front
                if (o.part[2 + r] <= 0) continue;
                float ph = o.walk / 11 + ((r + (s > 0)) & 1) * .5f;
                ph -= floorf(ph);
                const float off = ph < .6f ? lerpf(3.3f, -3.3f, ph / .6f) : lerpf(-3.3f, 3.3f, smooth(.6f, 1, ph)), up = ph < .6f ? 0 : sinf((ph - .6f) / .4f * PI) * 5 * go;
                const vec3 h = mul(x, V(s * 5.9f, 15.5f, (1 - r) * 6.5f));
                vec3 foot = mul(x, V(s * 14.0f, 0, (1 - r) * 9.5f + off));
                foot.y = w->heightAt(foot.x, foot.z) + up;
                const vec3 a = V(foot.x - h.x, 0, foot.z - h.z), k = models::joint(h, foot, models::STILT_A, models::STILT_B, norm(a) + V(0, 1.4f, 0)), e = k + norm(foot - k) * models::STILT_B;
                put(M_STILT0, models::hang(h, k, x.z), t, 1, fl), put(M_STILT0 + 1, models::hang(k, e, x.z), t, 1, fl);
            }
        }
        skin = keep;
        bool pylons = false;
        for (int j = 0; j < GPARTS; j++) pylons = pylons || (PIECE[n][j].name && PIECE[n][j].what == GP_OWN && o.part[j] > 0);
        if (n == 7 && pylons) dome(o.p, Game::DOME, CREWCOL[o.make] * (o.flash > 0 ? .16f : .075f));
        if (n == 2 && o.phase > .02f) for (int i = 0; i < 9; i++) if (i < o.phase * 9) glow(mul(x, V(0, 15, 8 + i * 2.9f)), 2.6f, V(1, .6f, .3f) * (.5f + .4f * sinf(time * 30 + i)));
        if (n == 8 && o.phase > .05f) {
            const vec3 a = mul(x, V(0, -13.5f, 0));
            const float k = o.phase > .6f ? 1.0f : o.phase * .25f;
            beam(a, o.beam, .004f, .004f, V(.75f, .92f, 1) * (2.2f * k)), streak(a, o.beam, 1.4f, V(.55f, .8f, 1) * (1.3f * k)), streak(a, o.beam, 4.0f, V(.35f, .6f, 1) * (.35f * k)), glow(o.beam + V(0, .6f, 0), 7, V(.7f, .9f, 1) * (1.6f * k)), glow(a, 4, V(.7f, .9f, 1) * k);
            if (o.phase > .6f) v->lights.push_back({ o.beam + V(0, 3, 0), 45, V(.7f, .9f, 1) * 5 });
        }
    }
    void dome(vec3 c, float R, vec3 col) { // panes of a field, ring over ring
        for (int j = 0; j < 7; j++) {
            const float a = (j + .5f) / 7 * PI / 2, half = PI / 28;
            const int n = tmax(4, (int)(26 * cosf(a)));
            for (int i = 0; i < n; i++) {
                const float q = (i + (j & 1) * .5f) * 2 * PI / n;
                const vec3 o = V(cosf(q) * cosf(a), sinf(a), sinf(q) * cosf(a)), s = V(-sinf(q), 0, cosf(q)), u = cross(s, o);
                quad(c + o * R, s * (R * cosf(a) * tanf(PI / n) * .98f), u * (R * half), 6, col * (1 + .8f * (1 - fabsf(dot(norm(c + o * R - v->cam), o)))), 0);
            }
        }
    }
    void weather(const Game& g) { // what falls: drops, flakes, dust and ash in a box that goes along with you
        const Sky& S = g.sky;
        if (S.what == FALL_NONE || S.fall < .03f) return;
        vec3 n;
        const bool roof = w->cast(v->cam, V(0, 40, 0), &n) < 1;
        const bool rain = S.what == FALL_RAIN, dust = S.what == FALL_DUST;
        const int many = (int)((rain ? 900 : dust ? 420 : 1100) * S.fall);
        const float box = rain ? 26.0f : 22.0f, high = 16;
        const vec3 wind = V(.8f, 0, .45f) * (S.wind * (rain ? 2.2f : dust ? 13.0f : 2.4f)), fall = V(0, rain ? -19.0f : dust ? -.6f : S.what == FALL_ASH ? -1.0f : -1.7f, 0) + wind;
        const vec3 col = rain ? V(.55f, .62f, .70f) * (S.dim * .35f) : dust ? V(S.pal[0][3], S.pal[1][3], S.pal[2][3]) * (1.6f * S.dim) : S.what == FALL_ASH ? V(.16f, .15f, .15f) * S.dim : V(.9f, .93f, 1) * S.dim;
        auto wrap = [](float a, float c, float size) { a -= c; return c + a - size * floorf(a / size + .5f); };
        const float T = fmodf(time, 3600);
        for (int i = 0; i < many; i++) {
            const float a = (hash2(i, 1, 9) & 0xffff) / 65536.0f, b = (hash2(i, 2, 9) & 0xffff) / 65536.0f, c = (hash2(i, 3, 9) & 0xffff) / 65536.0f, k = .8f + .4f * a;
            vec3 p = V(a * box * 2, b * high * 2, c * box * 2) + fall * (T * k);
            if (!rain) p += V(sinf(T * (1 + a) + i), 0, cosf(T * (1 + b) + i * 2)) * .5f;
            p = V(wrap(p.x, v->cam.x, box * 2), wrap(p.y, v->cam.y, high * 2), wrap(p.z, v->cam.z, box * 2));
            const vec3 d = p - v->cam;
            const float e = len(d);
            if (dot(d, v->f) < .4f || e > box || (roof && e < 11)) continue;
            const float fade = smooth(box, box * .6f, e) * smooth(.4f, 1.6f, e);
            if (rain) {
                const vec3 l = norm(fall) * .42f, s = norm(cross(l, d)) * .006f;
                quad(p, s * (1 + e * .12f), l, 4, col * fade, 0);
            } else {
                const float s = dust ? .04f + .05f * b : .014f + .016f * b, al = fade * (dust ? .35f : .85f);
                if (dust) quad(p, norm(cross(fall, d)) * s * .5f, norm(fall) * (s * 5), 4, col * al, al);
                else quad(p, v->r * s, v->u * s, 9, col * al, al);
            }
        }
    }
    void nature(const Game& g, float fine) { // everything that grows or lies about, square by square; and the grass right around you
        const World& W = *w;
        const float FAR_ = 1500 * tmin(1.5f, fine);
        const int c0 = tmax(0, (int)((v->cam.x - FAR_ + World::HALF) / 64)), c1 = tmin(World::PG - 1, (int)((v->cam.x + FAR_ + World::HALF) / 64)), d0 = tmax(0, (int)((v->cam.z - FAR_ + World::HALF) / 64)), d1 = tmin(World::PG - 1, (int)((v->cam.z + FAR_ + World::HALF) / 64));
        for (int j = d0; j <= d1; j++)
            for (int i = c0; i <= c1; i++) {
                const std::vector<int>& in = W.propAt[(size_t)j * World::PG + i];
                if (in.empty()) continue;
                const vec3 mid = V(i * 64 + 32 - World::HALF, W.prop[in[0]].p.y, j * 64 + 32 - World::HALF);
                const float near_ = flat(mid - v->cam) - 46;
                if (near_ > FAR_ || !v->sees(mid, 90)) continue;
                for (int k : in) {
                    const Prop& o = W.prop[k];
                    if (o.kind == P_TOWER || o.s <= 0) continue;
                    const int s = o.kind - P_KINDS, mesh = s < 0 ? M_PROP0 + o.kind : M_SCAPE0 + s;
                    const float e = len(o.p - v->cam), d = e / tmax(.5f, fine), r = s < 0 ? (o.kind == P_CABLE ? 26.0f : o.kind == P_POST ? 1.0f : 5.0f) : tmax(scapes().hi[s].y, scapes().hi[s].x) * o.s;
                    if (d > tmin(1500.0f, 60 + r * 130) || (e > 50 && !v->sees(o.p + V(0, r * .4f, 0), r * 1.3f))) continue;
                    list = v->lod[d < 20 + r * 3 ? 0 : d < 60 + r * 14 ? 1 : 2];
                    Xf m = aimXf(o.p, o.yaw, o.kind == P_CABLE ? o.pitch : 0);
                    if (o.fall > 0) { // on its way down
                        const float a = o.fall * o.fall * 1.48f;
                        const vec3 f = aimDir(o.fallTo, 0), ax = norm(cross(V(0, 1, 0), f));
                        auto tip = [&](vec3 q) { return q * cosf(a) + cross(ax, q) * sinf(a) + ax * (dot(ax, q) * (1 - cosf(a))); };
                        m.x = tip(m.x), m.y = tip(m.y), m.z = tip(m.z);
                    }
                    put(mesh, m, NOBODY, o.s);
                }
            }
        // the broken tower stands over everything; from the other maps it is seen where it lies
        const MapDef &M = MAPDEF[W.map], &C = MAPDEF[MAP_CORE];
        list = v->lod[0];
        if (W.map == MAP_CORE) put(M_PROP0 + P_TOWER, aimXf(W.site[0].p, 0), NOBODY);
        else if (!g.range) {
            const vec3 to = norm(V(-(C.u - M.u), 0, C.v - M.v));
            put(M_PROP0 + P_TOWER, aimXf(V(v->cam.x * .6f, -40, v->cam.z * .6f) + to * 5200.0f, .4f), NOBODY, .62f);
        }
        // grass: every square of 2.6 m has its own, always the same
        static const struct { int s; float many; float size; } GROW[LANDS][4] = {
            { { S_agave, .035f, 1 }, { S_tumble, .025f, 1 }, { S_heath, .10f, .8f }, { S_grass, .05f, .8f } }, { { S_grass, .62f, 1 }, { S_fern, .10f, .9f }, { S_bracken, .08f, .9f }, { S_bigleaf, .035f, .9f } },
            { { S_heath, .14f, 1 }, { S_grass, .07f, .8f }, { S_heath, .05f, 1.2f }, { S_grass, 0, 1 } }, { { S_heath, .07f, .9f }, { S_grass, .035f, .7f }, { S_heath, 0, 1 }, { S_grass, 0, 1 } } };
        const auto& G = GROW[M.land];
        const float cell = 2.6f, reach = 52;
        const int gx = (int)floorf(v->cam.x / cell), gz = (int)floorf(v->cam.z / cell), R = (int)(reach / cell);
        if (v->cam.y - W.heightAt(v->cam.x, v->cam.z) < 60)
            for (int j = gz - R; j <= gz + R; j++)
                for (int i = gx - R; i <= gx + R; i++) {
                    const u32 h = hash2(i, j, 500 + W.map);
                    float x = (h & 0xfff) / 4096.0f;
                    int t = 0;
                    while (t < 4 && (x -= G[t].many) >= 0) t++;
                    if (t == 4) continue;
                    vec3 p = V((i + (h >> 12 & 255) / 256.0f) * cell, 0, (j + (h >> 20 & 255) / 256.0f) * cell);
                    const float e = flat(p - v->cam);
                    if (e > reach || W.bareAt(p.x, p.z) || fabsf(p.x) > World::HALF - 8 || fabsf(p.z) > World::HALF - 8) continue;
                    p.y = W.heightAt(p.x, p.z);
                    if (!v->sees(p, 1.5f) || W.normalAt(p.x, p.z).y < .82f) continue;
                    list = v->lod[e < 9 ? 0 : e < 24 ? 1 : 2];
                    put(M_SCAPE0 + G[t].s, aimXf(p - V(0, .03f, 0), (h >> 4 & 255) * .0245f), NOBODY, G[t].size * (.75f + .5f * (h >> 8 & 15) / 15.0f) * smooth(reach, reach * .72f, e));
                }
    }
    void trades(const Game& g) { // what masons, shield bearers and scouts have put up, and what is left of people
        const World& W = *w;
        for (const Made& q : g.made) {
            if (!v->sees(q.p + V(0, 2, 0), 7)) continue;
            list = v->lod[len(q.p - v->cam) < 90 ? 0 : 1];
            Xf m = aimXf(q.p, q.yaw);
            if (q.done < 1) m.y = m.y * tmax(.06f, q.done), m.t.y -= .02f; // it grows out of the ground
            put(M_WORK0 + q.kind, m, paintCol(q.crew), 1, q.flash > 0 ? .25f : 0);
        }
        const Fighter* me = g.me >= 0 && g.f[g.me].alive ? &g.f[g.me] : 0;
        if (me && me->job == J_MASON && me->slot == SL_TOOL && me->ride < 0) { // what you would build, drawn in light
            Box b[20];
            const int n = Game::workBoxes(g.work, b);
            const vec3 c = (g.workOk && g.stuff >= WORK[g.work].stuff ? V(.35f, .95f, .55f) : V(1, .25f, .15f)) * .55f;
            const Xf x = aimXf(g.workAt, g.workYaw);
            for (int i = 0; i < n; i++)
                for (int e = 0; e < 12; e++) {
                    const int ax = e / 4, s = e & 1 ? 1 : -1, t = e & 2 ? 1 : -1;
                    vec3 a = ax == 0 ? V(-b[i].h.x, s * b[i].h.y, t * b[i].h.z) : ax == 1 ? V(s * b[i].h.x, -b[i].h.y, t * b[i].h.z) : V(s * b[i].h.x, t * b[i].h.y, -b[i].h.z), z = a;
                    (ax == 0 ? z.x : ax == 1 ? z.y : z.z) *= -1;
                    streak(mul(x, b[i].c + a), mul(x, b[i].c + z), .012f, c);
                }
        }
        for (const Screen& q : g.screen) {
            if (!v->sees(q.p + V(0, 1.4f, 0), 4)) continue;
            const float k = clampf(q.hp / 900, .2f, 1) * tmin(1.0f, q.t) * (q.flash > 0 ? 2.2f : 1);
            quad(q.p + V(0, 1.45f, 0), aimDir(q.yaw + PI / 2, 0) * 2.5f, V(0, 1.45f, 0), 6, CREWCOL[q.crew] * (.55f * k), .10f);
            list = v->lod[0];
            for (int s = -1; s <= 1; s += 2) put(M_SENSOR, aimXf(q.p + aimDir(q.yaw + PI / 2, 0) * (s * 2.4f), 0), paintCol(q.crew), 2.2f);
        }
        list = v->lod[0];
        for (const Sensor& q : g.sensor) {
            if (!v->sees(q.p, 2)) continue;
            put(M_SENSOR, aimXf(q.p, 0), paintCol(q.crew)), glow(q.p + V(0, .15f, 0), .14f, CREWCOL[q.crew] * (fmodf(q.t, 1) > .8f ? 2.0f : .4f));
        }
        for (const Stain& q : g.stain) {
            if (len(q.p - v->cam) > 70 || !v->sees(q.p, 1)) continue;
            const vec3 a = norm(fabsf(q.n.x) < .8f ? cross(q.n, V(1, 0, 0)) : cross(q.n, V(0, 0, 1))), b = cross(a, q.n);
            const float al = .86f * clampf((60 - q.t) / 12, 0, 1), s = q.r * smooth(-.1f, .6f, q.t) * 1.5f;
            quad(q.p + q.n * .012f, a * s, b * s, 5, V(.14f, .006f, .005f) * al, al);
        }
        for (const Chunk_& q : g.bits) {
            if (!v->sees(q.p, 1)) continue;
            Xf m = aimXf(q.p, q.yaw, q.what ? q.yaw * .7f + PI / 2 : q.yaw);
            if (q.spin == 0 && q.what) { // come to rest: flat on the ground, whichever way it points
                const vec3 up = q.n, z = norm(aimDir(q.yaw, 0) - up * dot(aimDir(q.yaw, 0), up));
                m.y = z * -1.0f, m.z = up, m.x = cross(m.y, m.z), m.t = q.p + up * .03f; // the limb hangs down its own -y
            }
            put(M_LIMB0 + (q.what == 0 ? 2 : q.what < 3 ? 0 : 1), m, paintCol(q.crew), smooth(24, 22, q.t) * .999f + .001f);
        }
        // the doors of the spawn rooms: a field only its owners pass
        for (int i = 0; i < W.sites; i++) {
            const Site& s = W.site[i];
            if (len(s.p - v->cam) > 420) continue;
            const int owner = g.hold[i].owner;
            if (owner < 0) continue;
            for (const auto& d : s.field) {
                const vec3 c = d.c + V(0, d.h / 2, 0);
                if (v->sees(c, 4)) quad(c, aimDir(d.yaw + PI / 2, 0) * (d.w / 2), V(0, d.h / 2, 0), 6, CREWCOL[owner] * (g.hold[i].cut >= 1 ? .06f : .38f), .05f);
            }
            const bool dark = g.hold[i].cut >= 1;
            const float e = len(s.p - v->cam);
            if (e < 260) { // the switch in the power room, the lamp of the spawn room
                glow(s.power + V(0, 1.6f, 0), .5f, dark ? V(1, .1f, .05f) * (.6f + .5f * sinf(time * 9)) : V(.4f, 1, .6f) * .6f);
                if (!dark && e < 130) v->lights.push_back({ s.room.c + V(0, s.room.h.y * .6f, 0), 13, V(1, .84f, .62f) * 1.6f });
            }
            if (!dark && g.sky.night > .25f && e < 200)
                for (const vec3& p : s.pad) v->lights.push_back({ p + V(0, 7, 0), 22, V(1, .84f, .6f) * (1.9f * g.sky.night) }), glow(p + V(0, 7.5f, 0), .8f, V(1, .84f, .6f) * g.sky.night);
        }
        if (g.hookT > 0 && me) streak(mul(Xf{ -v->r, v->u, v->f, v->cam }, V(-.2f, -.25f, .5f)), g.hookAt, .012f, V(.8f, .8f, .75f));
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
    void beam(vec3 a, vec3 b, float ka, float kb, vec3 c, float al = 0) { // a line as wide in the picture near you as far away
        const vec3 s = norm(cross(b - a, (a + b) * .5f - v->cam)), A = s * tmax(.004f, len(a - v->cam) * ka), B = s * tmax(.004f, len(b - v->cam) * kb);
        const vec3 P[6] = { a - A, a + A, b + B, a - A, b + B, b - B };
        static const float U[6][2] = { { -1, -.5f }, { 1, -.5f }, { 1, .5f }, { -1, -.5f }, { 1, .5f }, { -1, .5f } };
        for (int i = 0; i < 6; i++) v->fx.push_back({ P[i], U[i][0], U[i][1], 4, c.x, c.y, c.z, al });
    }
    void ownLine(vec3 a, vec3 b, float gone, int gun, int crew, int craft, float k, int ammo) { // the way of your own shot, from the muzzle on
        const float l = len(b - a);
        if (l < .5f) return;
        auto off = [&](float g) { return craft >= 0 ? V(0, 0, 0) : muzzleOff * clampf(1 - g / 45, 0, 1); };
        if (craft < 0 && gone - l < .1f) a = a - (b - a) * (.45f / l); // it began a little before your eye, the muzzle counts from the eye
        // a strong color that covers what is behind it, or it would drown on bright sand; a white core in it
        const float al = k * (GUN[gun].pellets > 1 ? .45f : .9f);
        const vec3 q = ammo ? AMMO[ammo].color : CREWCOL[crew], hue = V(q.x * q.x, q.y * q.y * .8f, q.z * q.z) * ((ammo ? 1.1f : 1.5f) * al), c = V(1, .95f, .8f) * ((ammo ? .25f : 1.3f) * al); // the white core would drown the color of the special ammo
        // the offset fades within 45 m, so a long line has a bend there
        const float g0 = gone - l, bend = clampf((45 - g0) / l, 0, 1);
        const vec3 A = a + off(g0), B = b + off(gone);
        if (bend > .05f && bend < .95f) {
            const vec3 M = mix(a, b, bend);
            beam(A, M, .0062f, .0062f, hue, al), beam(M, B, .0062f, .0062f, hue, al);
            beam(A, M, .0022f, .0022f, c), beam(M, B, .0022f, .0026f, c);
        } else beam(A, B, .0062f, .0062f, hue, al), beam(A, B, .0022f, .0026f, c);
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
        for (int i = 0; i < W.sites; i++) {
            const Site& s = W.site[i];
            if (!v->sees(s.p + V(0, 10, 0), 130) && len(s.p - v->cam) > 260) continue;
            list = lit(s.p, 420, 900);
            skin = g.me >= 0 && g.final_[FC_BUILDINGS] && g.hold[i].owner == g.f[g.me].crew ? bitsOf(FINALLOOK[g.f[g.me].crew]) | 128 : 0;
            put(M_SITE0 + s.kind, aimXf(s.p, s.yaw), paintCol(g.hold[i].owner)), skin = 0;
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
        for (int k = 0; k < HURDLES && g.range && !g.peace; k++) {
            const vec3 p = g.rangeSpot(HURDLE[k].far_, HURDLE[k].side);
            if (v->sees(p + V(0, 1, 0), 4)) list = lit(p, 60, 160), put(M_HURDLE0 + k, aimXf(p, g.rangeYaw), NOBODY);
        }
        nature(g, fine), trades(g), weather(g);
        // whoever is close moves limb by limb; the other thousands are the card's business
        int ring[(int)Renderer::CLOSE + 1] = {}, sum = 0; // in a huge crowd only the nearest 1500, the card takes the others
        g.each(v->cam, Renderer::CLOSE / zoom + 3, [&](int i) {
            const float d = len(mix(g.f[i].old, g.f[i].p, a) - v->cam) * zoom;
            if (d < Renderer::CLOSE) ring[(int)d]++;
        });
        close = 0;
        while (close < Renderer::CLOSE && (sum += ring[(int)close]) <= 1500) close++;
        g.each(v->cam, close / zoom + 3, [&](int i) {
            const Fighter& q = g.f[i];
            if (i == hide || (!q.alive && q.body <= 0) || q.ride >= 0) return;
            vec3 p = mix(q.old, q.p, a);
            const float d = len(p - v->cam);
            if (d * zoom >= close || !v->sees(p + V(0, 1, 0), d < 60 ? 6.0f : 1.6f)) return;
            list = lit(p, 15, 30), armor = armorOf(g, i);
            if (q.alive) fighter(q, p, q.oldYaw + wrapAngle(q.yaw - q.oldYaw) * a, GUN[g.gunOf(q, q.slot)].mesh, 0);
            else {
                const float sink = smooth(1.5f, 0, q.body) * .5f;
                if (const Game::Doll* d_ = g.dollOf(i)) fallen(*g.w, q, *d_, a, sink);
                else p.y -= sink, fighter(q, p, q.yaw, 0, clampf(((g.gore ? 24 : 14) - q.body) * 2.6f, .05f, 1));
                if (q.revive > 0) glow(p + V(0, .5f, 0), .8f, V(.3f, 1, .8f) * q.revive);
            }
        });
        armor = 0;
        for (const Machine& o : g.m) {
            vec3 p = mix(o.old, o.p, a);
            const bool big = isGiant(o.kind);
            if (!o.alive || !v->sees(p + V(0, 2, 0), big ? 42.0f : 10.0f)) continue;
            list = big ? lit(p, 260, 800) : lit(p, 70, 220);
            const float yaw_ = o.oldYaw + wrapAngle(o.yaw - o.oldYaw) * a;
            machine(o, p, yaw_);
            if (o.kind == C_QUAD && len(p - v->cam) < 160) // the only ones that sit in the open
                for (int s = 0; s < 2; s++) {
                    const int i = s ? o.seat[1] : o.driver;
                    if (i < 0) continue;
                    const Xf x = aimXf(p, yaw_, o.pitch, o.roll);
                    saddle = &x, astride = V(0, s ? 1.06f : .98f, s ? -.66f : -.22f), steers = !s, armor = armorOf(g, i);
                    fighter(g.f[i], p, yaw_, 0, 0), saddle = 0, steers = false, armor = 0;
                }
            if (o.kind == C_SHIP && o.driver >= 0)
                for (int s = -1; s <= 1; s += 2) glow(mul(aimXf(p, o.yaw, o.pitch, o.roll), V(s * .56f, .42f, -2.8f)), .42f, V(1, .55f, .22f) * .8f);
        }
        for (const Support& q : g.sup) {
            if (q.kind == B_TOWER) { // a piece of the tower on its way down
                const float h = tmax(0.0f, q.t) * 190;
                const vec3 p = q.p + V(h * .25f, h, h * .1f);
                if (q.t > 0) list = v->lod[0], put(M_HULL0 + X_ARTYM * 3, aimXf(p, time * 2, time * 3), NOBODY * .3f, 3.2f), glow(p, 15, V(1, .5f, .18f) * 1.5f), streak(p, p + V(h * .25f, h, h * .1f) * .4f + V(0, 60, 0), 4, V(1, .45f, .15f) * 1.2f);
                continue;
            }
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
        for (const Drop& q : g.drop) { // guns whose owners fell lie on their side
            if (!v->sees(q.p, 1)) continue;
            list = lit(q.p, 15, 30), put(GUN[q.gun].mesh, aimXf(q.p, q.yaw, 0, PI / 2), paintCol(GUN[q.gun].kind >= 0 ? GUN[q.gun].army : 0));
            glow(q.p + V(0, .12f, 0), .22f, GOLDEN * (.30f + .12f * sinf(time * 4)) * tmin(1.0f, q.t / 4));
        }
        for (const Trap& q : g.trap)
            if (v->sees(q.p, 1)) list = lit(q.p, 20, 50), put(M_THROW0 + TH_MINE, aimXf(q.p + V(0, .03f, 0), 0), NOBODY), glow(q.p + V(0, .07f, 0), .09f, V(1, .12f, .05f) * (q.t < .8f || fmodf(time, 1) < .2f ? 2.5f : .3f));
        list = v->lod[0];
        for (const Game::Nade& q : g.nade) put(q.kind == Game::TH_SENSOR ? M_SENSOR : M_THROW0 + q.kind,aimXf(q.p, time * 9, time * 7), paintCol(q.crew)), glow(q.p, .16f, crewCol(q.crew) * .7f);
        list = v->lod[1];
        for (const Trail& q : g.trail) {
            if (g.me < 0) break;
            const float k = 1 - q.t / TRAILTIME;
            ownLine(q.a, q.b, q.gone, q.gun, g.f[g.me].crew, g.f[g.me].ride, k * k, q.ammo);
        }
        for (const Shot& q : g.shot) {
            vec3 d = norm(q.v), c = crewCol(q.crew);
            const u32 how = GUN[q.gun].trait;
            if (how & TR_FLAME) { // only its fire is seen, and what it lights up
                if (q.gone > 1.5f && ((size_t)(&q - g.shot.data())) % 3 == 0 && len(q.p - v->cam) < 250) v->lights.push_back({ q.p, 7.5f, V(1, .50f, .16f) * (1.1f + .5f * sinf(time * 41 + q.gone)) });
                continue;
            }
            if (GUN[q.gun].splash > 2 && !(how & (TR_LOB | TR_AIR)) && q.gone > 2 && len(q.p - v->cam) < 500) v->lights.push_back({ q.p - d * .8f, 12, V(1, .70f, .40f) * lerpf(1.2f, 2.6f, g.dark()) }); // the motor of a rocket
            if (how & TR_AIR && len(q.p - v->cam) < 90 && q.gone > .5f) put(M_DART, aimXf(q.p + (q.owner == hide ? muzzleOff * clampf(1 - q.gone / 45, 0, 1) : V(0, 0, 0)), aimYaw(d), asinf(clampf(d.y, -1, 1))), NOBODY);
            if (g.ownLine(q)) { // yours: a line from the muzzle with a bright head
                const float l = tmin(q.gone, Game::lineOf(q.gun));
                const vec3 at = q.p + (q.craft < 0 ? muzzleOff * clampf(1 - q.gone / 45, 0, 1) : V(0, 0, 0));
                ownLine(q.p - d * l, q.p, q.gone, q.gun, q.crew, q.craft, 1, q.ammo);
                if (q.gone > 4) glow(at, .05f + len(at - v->cam) * .0048f, mix(q.ammo ? AMMO[q.ammo].color : c, V(1, 1, .9f), .5f) * 2.4f);
                continue;
            }
            const Gun& G = GUN[q.gun];
            if (q.gone < 3 && q.owner == hide) continue;
            if (len(q.p - v->cam) > 1100) continue;
            if (G.splash > 2) {
                if (how & TR_LOB) { // a shell, only a small light on it
                    if (!(how & (TR_FLAK | TR_AIR))) put(M_THROW0 + TH_FRAG, aimXf(q.p, aimYaw(d), q.gone), NOBODY, 1.2f);
                    glow(q.p, .22f, mix(c, V(1, .8f, .5f), .5f) * 1.5f), streak(q.p, q.p - d * 1.6f, .05f, mix(c, V(1, .8f, .5f), .5f) * 1.2f);
                    continue;
                }
                if (q.gun == G_RAIL || q.gun == G_BEAM) { streak(q.p, q.p - d * 60, .5f, V(1, .8f, .55f) * 3); continue; }
                if (q.gun != G_TANK && q.gun != G_BROAD) put(M_ROCKET, aimXf(q.p, aimYaw(d), asinf(clampf(d.y, -1, 1))), NOBODY, 1.4f);
                glow(q.p, .8f, mix(c, V(1, .8f, .5f), .5f) * 1.6f), streak(q.p, q.p - d * 5, .16f, mix(c, V(1, .8f, .5f), .5f) * 1.4f);
            } else {
                const float l = tmin(tmin(q.gone, 9.0f), len(q.v) * .02f);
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
            if (q.shape == 8) { // empty cases tumble
                v->lod[0][M_CASE].push_back(inst(aimXf(q.p, q.t * 19 + i, q.t * 27), q.s0, NOBODY));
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
        // everything that gives off light; View::choose keeps the lamps that matter most
        const float dark = g.dark(), eye_ = lerpf(.45f, 1, dark); // by day the eye hardly notices a flash
        for (const Flare& q : g.flare) {
            const float k = 1 - q.t / q.life, far_ = len(q.p - v->cam);
            if (far_ < q.radius * 40) v->lights.push_back({ q.p, q.radius, q.col * (k * k * eye_) });
            if (dark > .1f && far_ > 12 && v->sees(q.p, q.radius)) glow(q.p, q.radius * .22f + far_ * .0035f, q.col * (.055f * k * dark)); // a battle far away is seen by its flicker
        }
        for (const Burn& q : g.burns)
            if (g.f[q.who].alive && len(g.f[q.who].p - v->cam) < 250) v->lights.push_back({ g.f[q.who].p + V(0, 1.1f, 0), 8, V(1, .50f, .16f) * (1.7f + .5f * sinf(time * 37 + q.who)) });
        int big = 0;
        for (const Puff& q : g.puff) // falling pieces of the tower, sparks of a shock
            if ((q.glow > 3 || (q.glow == 3 && q.shape == 3)) && ++big <= 60) v->lights.push_back({ q.p + V(0, .4f, 0), 5 + q.s1 * 3.5f, V(q.r, q.g, q.b) * (tmin(5.0f, .5f + q.s0 * 2) * (1 - q.t / q.life)) });
        for (size_t b = 0; b < g.post.size(); b++)
            if (len(W.beacon[b] - v->cam) < 90) v->lights.push_back({ W.beacon[b] + V(0, 3.15f, 0), 13, crewCol(g.post[b].owner) * 1.1f });
        for (int i = 0; i < W.sites; i++)
            if (W.site[i].kind == K_LIGHT) { // a red lamp on the mast
                const float k = powf(.5f + .5f * sinf(time * 2.2f + i), 6);
                glow(W.site[i].p + V(0, 42.1f, 0), 2.5f, V(1, .12f, .05f) * (.3f + 2 * k));
            } else if (W.site[i].kind == K_PLUG) { // the reactor throws its light into the sky, in its owner's color
                const vec3 p = W.site[i].p + V(0, 23.4f, 0), c = crewCol(g.hold[i].owner) * (.85f + .15f * sinf(time * 5));
                streak(p, p + V(0, 520, 0), 1.1f, c * .75f), streak(p, p + V(0, 420, 0), 4.5f, c * .16f), glow(p, 9, c * .55f);
                v->lights.push_back({ p - V(0, 9, 0), 34, c * 1.6f });
            }
        v->choose(View::LAMPS - 1); // one is left for your own gun
    }
};
// where your weapon is, in front of your eyes
struct Hold1 {
    float aim = 0, sway[2] = {}, dip = 0, run = 0, flash = 0, was = 0, tubeWas = 0, punch = 0, turn_ = 0, slid = 0, hang = 0, lean = 0;
    vec3 palm = { 0, 0, 0 }; // the left hand, from where it belongs: it glides when a reload begins in the middle or stops there
    struct Spring { // gives way to a blow and swings back
        float p = 0, v = 0;
        void go(float stiff, float damping, float dt) { v += (-stiff * p - damping * v) * dt, p += v * dt; }
    } back, tilt, roll, side, drop; // the gun: toward you, muzzle up, about its barrel, sideways, down
    bool stood = true;
    vec3 off = { 0, 0, 0 }; // where the muzzle was in the last picture, from your eye
    static float sightOf(int mesh) { return FIT[mesh].sight; }
    static void better(Stage& st, const Xf& x, int mesh, const u8* lv, int ap, vec3 t, float cl) { // the parts that upgrades put on it, bigger with every level
        const Fit& F = FIT[mesh];
        const int first = M_PART0 + (mesh - M_KIT0) % 3 * GUNUPS, kind = (mesh - M_KIT0) / 3;
        auto on = [&](int part, vec3 p, float pitch, vec3 size) {
            Xf m = aimXf(p, 0, pitch);
            m.x = m.x * size.x, m.y = m.y * size.y, m.z = m.z * size.z;
            st.put(part, mul3(x, m), t, 1, 0, cl);
        };
        const float a = lv[T_SPREAD], b = lv[T_RATE], c = lv[T_MAG], d = lv[T_KICK];
        if (a > 0) on(first + UP_BARREL, F.tube ? V(0, .105f, .165f) : F.tip - V(0, 0, kind == KD_CROSSBOW ? .17f : .062f), 0, V(F.bore / .017f, F.bore / .017f, F.handy ? .25f + .09f * a : .5f + .25f * a));
        if (b > 0) on(first + UP_BOLT, V(-F.side, F.tube ? .105f : F.handy ? .062f : .070f, F.handy ? -.020f : .005f), 0, V(1, 1, 1) * ((F.handy ? .55f : .75f) + .11f * b));
        if (c > 0) on(first + UP_MAG, F.mag, F.tilt, V(F.wide, .5f + .28f * c, F.deep));
        if (d > 0 && F.handy) on(first + UP_STOCK, V(0, .016f, F.tip.z - .020f), 0, V(.55f, .22f, .9f + .35f * d));
        else if (d > 0) on(first + UP_STOCK, F.butt, 0, V(1, 1, .4f + .25f * d));
        for (int i = 0; i < lv[T_DMG]; i++) on(first + UP_AMMO, V(F.side + .005f, F.handy ? .040f : F.tube ? .052f : .046f, F.handy ? -.018f + i * .0125f : .010f + i * .0155f), 0, V(1, 1, 1) * (F.handy ? .55f : .95f));
        if (ap) on(M_AP + ap - 1, F.mag, F.tilt, V(F.wide, 1, F.deep));
    }
    static Xf mul3(const Xf& a, const Xf& b) { return { a.x * b.x.x + a.y * b.x.y + a.z * b.x.z, a.x * b.y.x + a.y * b.y.y + a.z * b.y.z, a.x * b.z.x + a.y * b.z.y + a.z * b.z.z, mul(a, b.t) }; } // also for what is stretched
    static void gear(Stage& st, const Xf& x, int gun, bool scope, int part, bool laser, vec3 t, float cl, const u8* lv = 0, int ap = 0, int look = 0) { // a gun with everything that is screwed on it, in the skin it wears
        const int mesh = GUN[gun].mesh;
        const vec3 end = tipOf(mesh);
        if (!FIT[mesh].made) look = 0;
        st.skin = look ? lookBits(GUN[gun].kind, look, GUN[gun].army) : 0;
        st.put(mesh, x, t, 1, 0, cl);
        if (FIT[mesh].made && lv) better(st, x, mesh, lv, ap, t, cl);
        if (look >= LOOKS && look < ALLLOOKS) st.put(M_SPEC0 + (mesh - M_KIT0) * SPECIALS + look - LOOKS, x, t, 1, 0, cl); // the special ones bring a piece with them
        st.skin = 0;
        if (railed(mesh)) st.put(scope ? M_A_SCOPE : M_A_DOT, mul(x, aimXf(V(0, RAIL, .040f), 0)), t, 1, 0, cl);
        else if (FIT[mesh].made && FIT[mesh].tube) st.put(M_A_DOT, mul(x, aimXf(V(.067f, FIT[mesh].sight - OPTIC, .040f), 0)), t, 1, 0, cl); // beside a launcher's tube
        if (part == 1 + A_SUPP) st.put(M_A_SUPP, mul(x, aimXf(end - V(0, 0, .02f), 0)), t, 1, 0, cl);
        if (part == 1 + A_COMP) st.put(M_A_SUPP, mul(x, aimXf(end - V(0, 0, .02f), 0)), t, .5f, 0, cl);
        if (part == 1 + A_LONG) st.put(M_A_SUPP, mul(x, Xf{ V(.62f, 0, 0), V(0, .62f, 0), V(0, 0, 1.2f), end + V(0, 0, .02f) }), t, 1, 0, cl);
        if (laser) st.put(M_LASER, mul(x, aimXf(laserAt(mesh), 0)), t, 1, 0, cl);
    }
    static vec3 laserAt(int mesh) { return FIT[mesh].laser; }
    static vec3 path(float u, const vec3* p, const float* t, int n) { // along points, each reached at its time
        for (int i = 1; i < n; i++)
            if (u < t[i]) return mix(p[i - 1], p[i], smooth(t[i - 1], t[i], u));
        return p[n - 1];
    }
    void draw(Stage& st, const Game& g, const Fighter& q, float dt, float dyaw, float dpitch) {
        View& v = *st.v;
        const int gun = g.gunOf(q, q.slot), mesh = GUN[gun].mesh;
        const Fit& F = FIT[mesh];
        const u32 how = GUN[gun].trait;
        const bool pump = (how & TR_PUMP) != 0, bolted = how & TR_BOLT && GUN[gun].mag > 1, twin = (how & TR_TWIN) != 0, baton = (how & TR_BATON) != 0;
        const bool sprint = q.c.sprint && q.c.fwd > .3f && q.pace > 5.5f && !q.c.aim && !q.c.fire && g.slideT <= 0;
        slid = damp(slid, g.slideT > 0 ? 1.0f : 0.0f, 11, dt), hang = damp(hang, g.climbT > 0 ? 1.0f : 0.0f, 13, dt);
        const float heft = weight(gun) * g.tune(q, gun, T_HANDLE);
        aim = damp(aim, q.c.aim && q.reload <= 0 && gun != G_TOOL && q.swap <= 0 ? 1.0f : 0.0f, 1.9f / (g.feel[F_AIM] * heft), dt), run = damp(run, sprint ? 1.0f : 0.0f, q.c.fire || q.c.aim ? tmin(24.0f, 2.6f / tmax(.01f, g.feel[F_READY] * heft)) : 9.0f, dt);
        const float lag = .22f * g.feel[F_SWAY];
        sway[0] = damp(sway[0] + clampf(dyaw, -.1f, .1f) * lag, 0, 11, dt), sway[1] = damp(sway[1] + clampf(dpitch, -.1f, .1f) * lag, 0, 11, dt);
        const int part = g.barrelOf(q);
        if (q.tube > tubeWas + 1) back.v += 2.6f, tilt.v += 3.2f, drop.v += .5f, punch = tmin(1.6f, punch + .5f); // the grenade under the barrel
        tubeWas = q.tube;
        if (q.cool > was + .02f && gun != G_TOOL && !baton) {
            const float s = (how & TR_FLAME ? .18f : 1) * (.62f + GUN[gun].kick * .45f) * (part == 1 + A_COMP ? .7f : 1) * (.4f + .6f * g.tune(q, gun, T_KICK)) * g.feel[F_KICK];
            const float over = tmax(1.0f, g.feel[F_KICK]), k = (1 - .55f * aim) * lerpf(1, (1 + .15f * (over - 1)) / over, aim); // aiming, a hard kick goes straight back: the dot must not leave what you hit
            back.v += 1.7f * s * (1 - .3f * aim), tilt.v += 2.9f * s * k * rnd(.9f, 1.1f), roll.v += rnd(-1, 1) * 3.2f * s * k, side.v += rnd(-1, 1) * 1.1f * s * k, drop.v += .25f * s * k;
            punch = tmin(1.6f, punch + .30f * s), flash = .034f, turn_ = rnd() * PI;
        }
        if (q.ground && !stood) drop.v -= .55f, tilt.v -= .8f;
        stood = q.ground;
        for (int n = (int)ceilf(dt / .004f), i = 0; i < n; i++) {
            const float h = dt / n;
            back.go(560, 27, h), tilt.go(420, 25, h), roll.go(330, 19, h), side.go(380, 24, h), drop.go(260, 21, h);
        }
        was = q.cool, punch = damp(punch, 0, 15, dt), flash -= dt;
        // a reload: the gun leans over, the left hand takes the magazine out, fetches the next one, pushes it in and works the bolt
        const float u = q.reload > 0 ? clampf(1 - q.reload / tmax(g.reloadOf(q, gun), .1f), 0, 1) : 1;
        lean = damp(lean, q.reload > 0 ? smooth(0, .12f, u) * smooth(1, .88f, u) : 0, 24, dt);
        const float rel = lean;
        auto knock = [&](float at, float wide) { return u < 1 && u > at ? expf(-(u - at) / wide) * smooth(at, at + wide * .25f, u) : 0.0f; };
        const float out = knock(.14f, .035f), in = knock(.60f, .04f), bolt = g.loadEmpty ? knock(.84f, .04f) : 0;
        // a pump or a bolt between two shots
        const float since = g.sinceShot, cy = pump ? sinf(PI * clampf((since - .13f) / .26f, 0, 1)) : bolted ? sinf(PI * clampf((since - .28f) / .48f, 0, 1)) : 0;
        dip = damp(dip, q.swap > 0 ? 1.0f : 0.0f, q.swap > 0 ? 26.0f : 15 / heft, dt);
        const float bob = tmin(1.0f, q.pace / 6) * (q.ground ? 1 : 0) * (1 - .85f * aim) * g.feel[F_BOB], b1 = sinf(q.stride) * bob, b2 = fabsf(cosf(q.stride)) * bob;
        const float pis = F.handy ? 1.0f : 0;
        vec3 hip = V(-.155f, -.175f, .30f + pis * .12f), ads = V(F.tube ? F.made ? -.067f : -.058f : 0, -sightOf(mesh), .21f + pis * .15f);
        if (twin) hip = V(-.165f, -.170f, .42f), ads = V(-.120f, -.135f, .44f); // no sight for two at once
        if (baton) hip = V(-.17f, -.19f, .36f), ads = V(-.11f, -.17f, .38f);
        vec3 o = mix(hip, ads, aim);
        const float fires = twin ? (int)q.ammo[q.slot] & 1 ? 0.0f : 1.0f : 1; // of two pistols only one kicks at a time
        o += V(b1 * .012f - sway[0] * .5f, b2 * .012f - sway[1] * .4f + sinf(st.time * 1.6f) * .0015f, 0) + V(.05f, -.05f, -.02f) * run + V(0, -.26f, -.05f) * dip + V(.035f, -.030f, .02f) * rel + V(side.p, drop.p * .5f, -back.p);
        o += V(0, -.030f, 0) * out + V(0, .026f, .005f) * in + V(0, .006f, -.030f) * bolt;
        const float jab = baton ? sinf(PI * clampf(since / .26f, 0, 1)) : 0;
        o += V(.07f, .07f, .20f) * jab;
        if (bolted) o += V(.012f, -.022f, -.015f) * (cy * (1 - .5f * aim));
        if (pump) o += V(0, -.010f, -.012f) * cy;
        const float bump = q.ground ? 0 : .012f;
        o.y += clampf(q.v.y * -.004f, -.02f, .02f) + bump;
        float yaw = sway[0] * .6f + run * .75f + rel * .30f + side.p * .6f, pitch = tilt.p - sway[1] * .5f - run * .42f - dip * .7f + rel * .16f - out * .07f + in * .08f - bolt * .05f + cy * .05f;
        const float hit = sinf(PI * clampf((q.knife - .42f) / .38f, 0, 1)); // the butt comes round
        o += V(.10f, .04f, .16f) * hit, yaw -= 1.25f * hit, pitch += .25f * hit;
        if (baton) yaw += .12f - .30f * jab, pitch += .42f - .50f * jab;
        Xf cam = { -v.r, v.u, v.f, v.cam }, x = mul(cam, aimXf(o, yaw, pitch, -rel * .42f + run * .15f + slid * .20f * (1 - aim) + roll.p - sway[0] * .8f + (bolted ? cy * -.16f * (1 - .5f * aim) : 0)));
        const vec3 t = paintCol(q.crew);
        const float cl = q.job == J_RECON && q.active > 0 ? 1.0f : 0;
        st.list = v.hands;
        const vec3 end = tipOf(mesh);
        const bool glass = g.glass(q) && aim > .75f, laser = gun != G_TOOL && !F.made && g.lvl[gun][T_SPREAD] >= 3; // through a scope there is only the picture in it
        static const u8 PLAIN[TUNES] = {};
        const u8* lv = q.held == gun && q.slot == 0 ? PLAIN : g.lvl[gun];
        const int look = q.held == gun && q.slot == 0 ? 0 : g.final_[FC_WEAPONS] && GUN[gun].army == q.crew ? (int)LK_FINAL : g.skinOf[gun]; // only what you arrived with is painted
        const vec3 paint = F.made ? paintCol(GUN[gun].army) : t;
        Xf second = x;
        if (twin) { // the left one, a mirror of the right
            const Xf off_ = mul(cam, aimXf(V(-o.x, o.y, o.z) + V(sway[0] * -1.0f + b1 * .024f, 0, back.p * .8f * fires), -yaw + sway[0] * 1.2f, pitch - tilt.p * .8f * fires, rel * .42f - run * .15f));
            second = off_, x.t = x.t + v.f * (back.p * .8f * (1 - fires));
            if (fires < .5f) second.t = second.t - v.f * (back.p * .3f);
        }
        off = mul(twin && fires < .5f ? second : x, end) - v.cam;
        if (!glass) {
            gear(st, x, gun, g.scoped(q), part, laser, paint, cl, lv, ammoFits(gun, g.ammoType) ? g.ammoType : 0, look), st.put(M_HANDR, x, models::CLOTHES[q.crew], 1, 0, cl);
            if (twin) {
                gear(st, second, gun, false, 0, false, paint, cl, lv, ammoFits(gun, g.ammoType) ? g.ammoType : 0, look);
                Xf m = second;
                m.x = -m.x, st.put(M_HANDR, m, models::CLOTHES[q.crew], 1, 0, cl);
            } else if (pis && !baton) { // the baton needs only one hand
                static const vec3 P[4] = { { 0, 0, 0 }, { .02f, -.34f, -.06f }, { .02f, -.34f, -.06f }, { 0, 0, 0 } };
                static const float T[4] = { .06f, .26f, .42f, .60f };
                palm = mix(palm, u < 1 ? path(u, P, T, 4) : V(0, 0, 0), 1 - expf(-dt * 30));
                st.put(M_HANDP, mul(x, aimXf(palm, 0)), models::CLOTHES[q.crew], 1, 0, cl);
            } else if (!baton) {
                const vec3 home = FOREGRIP + V(0, F.tube ? .012f : .010f, 0);
                const vec3 P[8] = { home, V(.02f, -.060f, .15f), V(.06f, -.42f, .02f), V(.06f, -.42f, .02f), V(.02f, -.060f, .15f), V(.045f, .040f, .13f), V(.045f, .040f, .08f), home };
                static const float T[8] = { .02f, .13f, .28f, .44f, .60f, .76f, .86f, .98f };
                palm = mix(palm, (u < 1 ? path(u, P, T, 8) : home) - home, 1 - expf(-dt * 30));
                vec3 h = home + palm;
                if (pump) h.z -= .075f * cy;
                st.put(M_HANDL, mul(x, aimXf(h, 0)), models::CLOTHES[q.crew], 1, 0, cl);
            }
            if (laser && q.reload <= 0 && run < .3f && dip < .3f) { // its dot, where the barrel points
                const vec3 d = v.f * 120.0f, at = v.cam + d * (g.w->cast(v.cam, d) * .998f);
                if (len(at - v.cam) < 110) st.glow(at, .018f + len(at - v.cam) * .0016f, V(1, .08f, .04f) * 2.4f);
            }
        }
        if (flash > 0 && !glass && !(how & TR_AIR) && g.feel[F_FLASH] > .02f) {
            const vec3 m = mul(twin && fires < .5f ? second : x, end + V(0, 0, part ? .14f : .02f));
            const float s = (how & TR_HUSH ? .25f : 1) * (.045f + .035f * rnd()) * (1 + GUN[gun].kick * .30f) * (1 - .40f * aim) * (part == 1 + A_SUPP ? .22f : 1) * g.feel[F_FLASH];
            st.glow(m, s, V(1, .80f, .45f) * 3.0f), st.glow(m, s * 3.2f, V(1, .5f, .2f) * .40f);
            for (int i = 0; i < 4; i++) { // tongues of fire out of the brake, another star with every shot
                const float a = turn_ + i * PI / 2 + rnd(-.25f, .25f), l = s * rnd(.7f, 1.3f); // short, or they hide whom you shoot at
                const vec3 d = v.r * cosf(a) + v.u * sinf(a), n = v.r * -sinf(a) + v.u * cosf(a);
                st.quad(m + d * (l * .6f), n * (s * .34f), d * l, 4, V(1, .62f, .24f) * 1.8f, 0);
            }
        }
        if (flash > 0 && !(how & TR_AIR) && g.feel[F_FLASH] > .02f) { // and the light of it on everything around you, also through a scope
            const bool quiet_ = part == 1 + A_SUPP || how & TR_HUSH;
            v.lights.insert(v.lights.begin(), { v.cam + v.f * 1.2f, quiet_ ? 5.0f : 11 + 3 * tmin(2.0f, GUN[gun].kick), V(1, .70f, .36f) * (quiet_ ? .5f : lerpf(2.2f, 4.2f, g.dark())) });
            if (v.lights.size() > (size_t)View::LAMPS) v.lights.pop_back();
        }
    }
};
