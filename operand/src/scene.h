// scene.h - from the simulation to models, moving parts, smoke and light.
#pragma once
#include "bot.h"
#include "render.h"

static Xf turnX(float a) { // a > 0 lifts what points forward
    Xf m = { V(1, 0, 0), V(0, cosf(a), -sinf(a)), V(0, sinf(a), cosf(a)), V(0, 0, 0) };
    return m;
}
static Xf turnY(float a) {
    Xf m = { V(cosf(a), 0, -sinf(a)), V(0, 1, 0), V(sinf(a), 0, cosf(a)), V(0, 0, 0) };
    return m;
}
static Xf turnZ(float a) {
    Xf m = { V(cosf(a), sinf(a), 0), V(-sinf(a), cosf(a), 0), V(0, 0, 1), V(0, 0, 0) };
    return m;
}
static Xf shift(float x, float y, float z) {
    Xf m = xfIdent();
    m.t = V(x, y, z);
    return m;
}
static Xf standing(vec3 p, vec3 f, vec3 up) {
    vec3 z = norm(f - up * dot(f, up));
    Xf m = { cross(up, z), up, z, p };
    return m;
}

struct Stage { // where models are put. With "only" set, triangles come out instead (for the icons)
    std::vector<Inst>*near_ = 0, *far_ = 0;
    vec3 tint = { 1, 1, 1 };
    float flash = 0, cut = 1e9f, seen = 1, ghost = 0;
    bool paintAll = false;
    bool isFar = false;
    void put(int mesh, const Xf& m, float sx = 1, float sy = 1, float sz = 1, const vec3* own = 0) {
        Inst i;
        vec3 c = own ? *own : tint;
        const vec3 x = m.x * sx, y = m.y * sy, z = m.z * sz;
        float r[12] = { x.x, x.y, x.z, m.t.x, y.x, y.y, y.z, m.t.y, z.x, z.y, z.z, m.t.z };
        memcpy(i.r, r, sizeof r);
        i.tint[0] = c.x, i.tint[1] = c.y, i.tint[2] = c.z, i.tint[3] = paintAll ? 1.0f : 0.0f;
        i.misc[0] = flash, i.misc[1] = cut, i.misc[2] = seen, i.misc[3] = ghost;
        (isFar ? far_ : near_)[mesh].push_back(i);
    }
};
struct Pose { // everything that moves on a model
    int kind = 0;
    Xf at = xfIdent();       // on the ground
    vec3 aim = { 0, 0, 1 };
    float walked = 0, moving = 0, deploy = 0, recoil = 0, work = 0, time = 0, grow = 1, amount = 1;
    int carry = 0, carryK = 0;
    u32 id = 1;
    bool busy = false;
    const World* w = 0;
};
static const float TALL_OF[K_COUNT] = { 0, 1.4f, 1.9f, 1.9f, 2, 1.7f, 1.9f, 2.4f, 5.4f, 1.2f, 1.6f, 9.6f, 5.0f, 4.4f, 6.3f, 6.2f, 7.7f, 6.2f, 4.2f, 2.0f, 1 };

static void pose(Stage& s, const Pose& p) {
    const Xf& B = p.at;
    auto sub = [](const Xf& a, const Xf& b) { return mul(a, b); };
    auto aimed = [&](float x, float y, float z) { return standing(mul(B, V(x, y, z)), p.aim, B.y); };
    switch (p.kind) {
    case U_HAULER: {
        s.put(M_HAULER, B);
        float a = p.work > 0 ? -.10f + .16f * sinf(p.time * 9) : .42f;
        s.put(M_HAULARM, sub(sub(B, shift(0, .44f, .60f)), turnX(a)));
        if (p.carry) s.put(p.carryK ? M_FLUXLOAD : M_ORELOAD, sub(B, shift(0, .84f, -.49f)));
        break;
    }
    case U_RIFLE:
    case U_LANCER:
    case U_MENDER: {
        const float k = p.kind == U_LANCER ? 1.08f : 1, ph = p.walked * 3.5f, m = p.moving;
        float bob = fabsf(sinf(ph)) * .05f * m;
        Xf hip = sub(B, shift(0, .905f * k - .03f + bob * .5f, 0));
        for (int l = -1; l <= 1; l += 2) {
            float q = ph + (l > 0 ? 0 : PI), th = (sinf(q) * .62f + .05f) * m + (1 - m) * (l > 0 ? .16f : -.10f), kn = tmax(0.0f, sinf(q + 1.9f)) * 1.05f * m + (1 - m) * .10f + .06f;
            Xf t = sub(sub(hip, shift(l * .115f * k, 0, 0)), mul(turnZ(l * .06f * (1 - m)), turnX(th)));
            s.put(M_THIGH, t, k, k, k);
            Xf c = sub(sub(t, shift(0, -.44f * k, 0)), turnX(-kn));
            s.put(M_SHIN, c, k, k, k);
        }
        float tw = sinf(ph) * .08f * m;
        Xf body = sub(hip, mul(turnY(tw), turnX(-.10f * m - p.recoil * .05f)));
        body.t += body.z * (-.04f * p.recoil);
        s.put(p.kind == U_RIFLE ? M_RIFLE : p.kind == U_LANCER ? M_LANCER : M_MENDER, body, k, k, k);
        break;
    }
    case U_WHIPPET: {
        float jig = sinf(p.walked * 1.7f) * .012f;
        s.put(M_WHIPPET, sub(B, mul(shift(0, .02f + jig, 0), turnX(jig))));
        for (int i = 0; i < 4; i++) s.put(M_WHEEL, sub(sub(B, shift(i & 1 ? .80f : -.80f, .44f, i & 2 ? 1.06f : -1.06f)), turnX(-p.walked / .44f)));
        Xf g = aimed(0, 1.19f, -.14f);
        g.t += g.z * (-.10f * p.recoil);
        s.put(M_WHIPGUN, g);
        break;
    }
    case U_ANVIL: {
        s.put(M_ANVIL, sub(B, turnX(p.recoil * .02f)));
        Xf t = aimed(0, 1.18f, -.12f);
        s.put(M_ANVILTUR, t);
        t.t += t.z * (-.38f * p.recoil);
        s.put(M_ANVILGUN, t);
        break;
    }
    case U_LONGBOW: {
        s.put(M_LONGBOW, B);
        Xf c = aimed(0, 1.0f, -.45f);
        s.put(M_LONGCRADLE, c);
        Xf g = sub(sub(c, shift(0, .56f, -.04f)), turnX(lerpf(.10f, .92f, smooth(0, 1, p.deploy))));
        g.t += g.z * (-.70f * p.recoil);
        s.put(M_LONGGUN, g);
        for (int i = 0; i < 4; i++) {
            float sx = i & 1 ? 1.0f : -1.0f;
            Xf h = sub(sub(B, shift(sx * 1.02f, .70f, i & 2 ? .95f : -1.05f)), mul(turnY(sx * PI / 2), turnX(lerpf(1.75f, 0, smooth(0, 1, p.deploy)))));
            s.put(M_SPADE, h);
        }
        break;
    }
    case U_STILT: {
        const float ph = p.walked / 3.4f; // one full round every 3.4 m
        float sway = sinf(ph * 2 * PI) * .10f * p.moving;
        Xf body = standing(mul(B, V(sway, 3.75f + cosf(ph * 4 * PI) * .10f * p.moving + sinf(p.time * 1.3f) * .03f, 0)), p.aim, B.y);
        body = sub(body, turnX(-p.recoil * .05f));
        s.put(M_STILT, body);
        for (int i = 0; i < 4; i++) {
            float sx = i & 1 ? 1.0f : -1.0f, sz = i & 2 ? 1.0f : -1.0f;
            float q = ph + (((i & 1) != 0) == ((i & 2) != 0) ? 0 : .5f);
            q -= floorf(q);
            float z, lift = 0; // on the ground for 60% of the time, moving back as fast as the body goes on
            if (q < .6f) z = lerpf(1.02f, -1.02f, q / .6f);
            else z = lerpf(-1.02f, 1.02f, smooth(0, 1, (q - .6f) / .4f)), lift = sinf((q - .6f) / .4f * PI) * .85f;
            vec3 foot = V(sx * 2.15f, 0, sz * 1.95f + z * p.moving);
            vec3 F = mul(B, foot);
            if (p.w) F = p.w->ground(F);
            F += B.y * (lift * p.moving + .28f);
            vec3 H = mul(body, V(0, -.27f, 0)) + B.x * (sx * .74f) + B.z * (sz * .60f);
            vec3 d = F - H;
            float l = clampf(len(d), .9f, 5.75f), a = 2.5f, b = 3.3f - .28f;
            vec3 dn = norm(d), out = norm(B.x * sx * .8f + B.z * sz * .7f + B.y * 1.6f);
            vec3 side = norm(cross(dn, out)), bend = cross(side, dn);
            float x = (a * a - b * b + l * l) / (2 * l), y = sqrtf(tmax(0.0f, a * a - x * x));
            vec3 K = H + dn * x + bend * y;
            Xf t1 = { -side, V(0, 0, 0), norm(K - H), H }, t2 = { side, V(0, 0, 0), norm(F - K), K };
            t1.y = cross(t1.z, t1.x), t2.y = cross(t2.z, t2.x);
            s.put(M_STILTHIP, t1);
            s.put(M_STILTSHIN, t2);
        }
        break;
    }
    case U_SHRIKE:
    case U_PELICAN: {
        bool big = p.kind == U_PELICAN;
        Xf b = B;
        if (p.w) b.t = p.w->surface(b.t);
        b = sub(b, mul(shift(0, AIR_HIGH + sinf(p.time * 1.7f + p.id) * .18f, 0), mul(turnX(-.16f * p.moving + .05f * p.recoil), turnZ(sinf(p.time * 1.1f + p.id * 2.0f) * .03f))));
        s.put(big ? M_PELICAN : M_SHRIKE, b);
        for (int i = -1; i <= 1; i += 2) s.put(M_FAN, sub(sub(b, shift(i * (big ? 1.95f : 1.30f), big ? .50f : .16f, 0)), turnY(i * p.time * (big ? 23.0f : 31.0f))), big ? .88f : .57f, 1, big ? .88f : .57f);
        break;
    }
    case B_HALL:
        s.put(M_HALL, B);
        s.put(M_DISH, sub(sub(B, shift(0, 7.35f, 0)), turnY(p.time * .5f + p.id)));
        break;
    case B_FARM: {
        s.put(M_FARM, B);
        s.put(M_SAILS, sub(sub(B, shift(.15f, 3.68f, 4.36f)), turnZ(p.time * (1.1f + (p.id & 3) * .2f))));
        if (s.cut < 1e6f || p.grow < .03f) break;
        vec3 c = mix(V(.30f, .52f, .10f), V(1.0f, .70f, .16f), smooth(.35f, 1, p.grow));
        for (int i = 0; i < 9; i++) {
            float x = -4.4f + i * .85f, hz = sqrtf(tmax(0.0f, 4.8f * 4.8f - x * x)), z1 = x > .3f ? .1f : hz;
            if (x > 3) z1 = -.6f;
            int n = (int)((hz + z1) / (s.isFar ? 2.0f : 1.0f));
            for (int k = 0; k < n; k++) {
                float z = -hz + (hz + z1) * (k + .5f) / n, q = sinf(i * 12.9f + k * 78.2f);
                s.put(M_WHEAT, sub(sub(B, shift(x, .18f, z)), turnY(q > 0 ? PI : 0)), 1, (.25f + 1.0f * p.grow) * (1 + q * .10f), (hz + z1) / n, &c);
            }
        }
        break;
    }
    case B_REFINERY:
        s.put(M_REFINERY, B);
        s.put(M_PUMP, sub(B, shift(0, 3.35f + (p.busy ? .45f * sinf(p.time * 3.2f) : 0), 0)));
        break;
    case B_BARRACKS: s.put(M_BARRACKS, B); break;
    case B_FACTORY:
        s.put(M_FACTORY, B);
        s.put(M_CRANE, sub(B, shift(-4.35f, 3.41f, .3f + (p.busy ? 2.9f * sinf(p.time * .7f + p.id) : 2.2f))));
        break;
    case B_AIRFIELD: s.put(M_AIRFIELD, B); break;
    case B_LAB:
        s.put(M_LAB, B);
        s.put(M_LABRING, sub(sub(B, shift(0, 3.55f, 0)), mul(turnY(p.time * (p.busy ? 1.6f : .25f)), turnX(.28f))));
        break;
    case B_TURRET: {
        s.put(M_TURRET, B);
        Xf t = aimed(0, 3.02f, 0);
        t.t += t.z * (-.12f * p.recoil);
        s.put(M_TURRETGUN, t);
        break;
    }
    case R_ORE: {
        float k = .55f + .45f * p.amount;
        s.put(M_ORE0 + p.id % 3, sub(B, shift(0, -.12f, 0)), k, k, k);
        break;
    }
    case R_VENT: s.put(M_VENT, B); break;
    }
}

// ---- things that fly about and fade
struct Puff {
    vec3 p, v, up;
    float age, life, size, grow, spin;
    vec3 c;
    float a; // 0 only adds light
    int shape, mesh;
    float grav;
};
struct Trace {
    vec3 a, b, c;
    float age, life, w;
};
struct Glow {
    vec3 p, c;
    float r, age, life;
};
struct Mark { // burnt ground, or a wave of dust running out from a blow
    vec3 p, c;
    float r, age, life;
    bool wave;
};
struct Fx {
    std::vector<Mark> marks;
    void mark(vec3 p, float rad, float life, bool wave, vec3 c = V(0, 0, 0)) {
        if (marks.size() > 90) marks.erase(marks.begin());
        marks.push_back({ p, c, rad, 0, life, wave });
    }
    std::vector<Puff> puffs;
    std::vector<Trace> traces;
    std::vector<Glow> glows;
    u32 r = 12345;
    float R(float a, float b) { return a + (b - a) * rnd01(r); }
    vec3 ball() { return norm(V(R(-1, 1), R(-1, 1), R(-1, 1))); }
    void puff(vec3 p, vec3 v, vec3 up, float life, float size, float grow, vec3 c, float a, int shape, float grav = 0, int mesh = -1) {
        if (puffs.size() > 2500) return;
        puffs.push_back({ p, v, up, 0, life, size, grow, R(-3, 3), c, a, shape, mesh, grav });
    }
    void glow(vec3 p, vec3 c, float rad, float life) {
        if (glows.size() < 60) glows.push_back({ p, c, rad, 0, life });
    }
    void boom(vec3 p, vec3 up, float s) {
        puff(p + up * s * .3f, V(0, 0, 0), up, .16f, s * 1.5f, 2, V(2.6f, 1.9f, 1.1f), 0, 0);
        for (int i = 0; i < (int)(6 + s * 4); i++) puff(p + ball() * s * .3f, ball() * s * R(.8f, 2.2f) + up * s * 1.2f, up, R(.3f, .65f), s * R(.35f, .7f), 1.6f, V(1.9f, .75f, .18f), .25f, 3);
        for (int i = 0; i < (int)(4 + s * 3); i++) puff(p + ball() * s * .4f, ball() * s * .7f + up * s * R(.6f, 1.6f), up, R(.9f, 2.2f), s * R(.5f, .9f), 1.3f, V(.09f, .085f, .08f), .75f, 3);
        for (int i = 0; i < (int)(5 + s * 4); i++) puff(p, norm(ball() + up * .8f) * s * R(3, 7), up, R(.3f, .8f), .07f + s * .03f, 0, V(2.2f, 1.3f, .4f), 0, 0, 12);
        glow(p + up * s * .6f, V(3.2f, 1.7f, .7f), s * 7, .35f);
    }
    void step(float dt) {
        for (size_t i = 0; i < puffs.size();) {
            Puff& q = puffs[i];
            q.age += dt;
            if (q.age >= q.life) {
                q = puffs.back(), puffs.pop_back();
                continue;
            }
            q.v = q.v + q.up * (-q.grav * dt);
            q.v = q.v * expf(-(q.grav > 0 ? .3f : 1.8f) * dt);
            q.p += q.v * dt;
            i++;
        }
        for (size_t i = 0; i < traces.size();)
            if ((traces[i].age += dt) >= traces[i].life) traces[i] = traces.back(), traces.pop_back();
            else i++;
        for (size_t i = 0; i < glows.size();)
            if ((glows[i].age += dt) >= glows[i].life) glows[i] = glows.back(), glows.pop_back();
            else i++;
        for (size_t i = 0; i < marks.size();)
            if ((marks[i].age += dt) >= marks[i].life) marks.erase(marks.begin() + i);
            else i++;
    }
    void clear() { puffs.clear(), traces.clear(), glows.clear(), marks.clear(); }
};

static void quadFx(std::vector<FxV>& o, vec3 p, vec3 x, vec3 y, int shape, vec3 c, float a) {
    static const float Q[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    for (auto& q : Q) o.push_back({ p + x * q[0] + y * q[1], q[0], q[1], (float)shape, c.x, c.y, c.z, a });
}
static void beamFx(std::vector<FxV>& o, vec3 a, vec3 b, vec3 cam, float w, vec3 c, float al) {
    vec3 s = norm(cross(b - a, (a + b) * .5f - cam)) * w;
    vec3 p[6] = { a - s, a + s, b + s, a - s, b + s, b - s };
    static const float U[6] = { -1, 1, 1, -1, 1, -1 };
    for (int i = 0; i < 6; i++) o.push_back({ p[i], U[i], 0, 4, c.x, c.y, c.z, al });
}

struct Scene {
    Fx fx;
    float time = 0, every = 1 / 60.0f; // every: seconds between two looks, for smoke that goes on all the time
    static vec3 sunAt(const Theme& T, float turn) {
        float az = T.sky[UX_AZ] * PI / 180, el = T.sky[UX_EL] * PI / 180;
        vec3 p = V(sinf(az) * cosf(el), sinf(el), -cosf(az) * cosf(el));
        float c = cosf(turn), s = sinf(turn);
        return V(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
    }
    static float vis(const View& v, const World& w, vec3 p, float rad) { // the distance, or -1 when it cannot be on the picture
        vec3 d = p - v.cam;
        float z = dot(d, v.f);
        if (z < -rad) return -1;
        float x = fabsf(dot(d, v.r)), y = fabsf(dot(d, v.u));
        if (x - z * v.tx > rad * sqrtf(1 + v.tx * v.tx) || y - z * v.ty > rad * sqrtf(1 + v.ty * v.ty)) return -1;
        if (w.shape == W_PLANET) { // over the horizon
            float a = acosf(clampf((w.R - 5) / len(v.cam), -1, 1)), b = acosf(clampf((w.R - 5) / (len(p) + rad), -1, 1));
            if (acosf(clampf(dot(norm(v.cam), norm(p)), -1, 1)) > a + b + .05f) return -1;
        }
        return len(d);
    }
    // a strip on the ground, following it
    static void groundRing(std::vector<FxV>& o, const World& w, vec3 p, float rad, float width, vec3 c, float a, float from = 0, float to = 1, float lift = .12f, bool water = false) {
        vec3 up = w.upAt(p), e = w.east(p);
        e = norm(World::flat(e, up));
        vec3 s = cross(up, e);
        int n = tmax(10, (int)(rad * 7 * (to - from)));
        n = tmin(n, 72);
        vec3 a0 = {}, b0 = {};
        for (int i = 0; i <= n; i++) {
            float t = (from + (to - from) * i / n) * 2 * PI;
            vec3 d = e * cosf(t) + s * sinf(t), A = p + d * rad, B = p + d * (rad + width);
            A = (water ? w.surface(A) : w.ground(A)) + up * lift, B = (water ? w.surface(B) : w.ground(B)) + up * lift;
            if (i) {
                vec3 q[6] = { a0, b0, B, a0, B, A };
                for (vec3 v : q) o.push_back({ v, 0, 0, 2, c.x * a, c.y * a, c.z * a, a });
            }
            a0 = A, b0 = B;
        }
    }
    static void scorch(std::vector<FxV>& o, const World& w, vec3 p, float rad, float a) { // a soft dark spot that follows the ground
        const int n = 10;
        const vec3 up = w.upAt(p), e = norm(World::flat(w.east(p), up)), s = cross(up, e);
        FxV g[n + 1][n + 1];
        for (int j = 0; j <= n; j++)
            for (int i = 0; i <= n; i++) {
                const float x = i * 2.0f / n - 1, y = j * 2.0f / n - 1;
                g[j][i] = { w.ground(p + e * (x * rad) + s * (y * rad)) + up * .2f, x, y, 5, .012f * a, .010f * a, .008f * a, a };
            }
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                const FxV q[6] = { g[j][i], g[j][i + 1], g[j + 1][i + 1], g[j][i], g[j + 1][i + 1], g[j + 1][i] };
                o.insert(o.end(), q, q + 6);
            }
    }
    static void groundLine(std::vector<FxV>& o, const World& w, vec3 a, vec3 b, float width, vec3 c, float al) {
        float l = len(b - a);
        int n = tmin(60, tmax(2, (int)(l / 2.5f)));
        vec3 was = {}, ws = {};
        for (int i = 0; i <= n; i++) {
            vec3 p = w.surface(mix(a, b, (float)i / n)), up = w.upAt(p), s = norm(cross(up, b - a)) * width;
            p += up * .2f;
            if (i) {
                vec3 q[6] = { was - ws, was + ws, p + s, was - ws, p + s, p - s };
                for (vec3 v : q) o.push_back({ v, 0, 0, 2, c.x * al, c.y * al, c.z * al, al });
            }
            was = p, ws = s;
        }
    }

    // ---- what happened this tick, as smoke and light
    void hear(Sim& s) {
        const World& w = s.w;
        for (const Event& e : s.events) {
            vec3 up = w.upAt(e.p);
            switch (e.type) {
            case E_SHOT: {
                const Def& d = DEF[e.kind];
                vec3 dir = norm(e.q - e.p);
                if (d.shot == SHOT_BULLET) {
                    fx.traces.push_back({ e.p, e.q, V(1.6f, 1.2f, .6f), 0, .07f, .035f });
                    fx.puff(e.p + dir * .4f, V(0, 0, 0), up, .06f, .35f, 1, V(2.0f, 1.5f, .7f), 0, 0);
                } else if (d.shot == SHOT_BEAM) {
                    bool heal = e.kind == U_MENDER;
                    vec3 c = heal ? V(.3f, 1.5f, .8f) : V(3.0f, .8f, .35f);
                    fx.traces.push_back({ heal ? e.p : e.p - up * .8f, e.q, c, 0, heal ? .26f : .34f, heal ? .05f : .16f });
                    if (!heal) fx.traces.push_back({ e.p - up * .8f, e.q, V(3, 2.6f, 2.2f), 0, .22f, .05f }), fx.glow(e.p, V(2.4f, .7f, .3f), 12, .3f);
                } else {
                    float k = d.shot == SHOT_ARC ? 1.6f : d.shot == SHOT_SHELL ? 1 : .45f;
                    fx.puff(e.p + dir * k, V(0, 0, 0), up, .09f, k * 1.1f, 1, V(2.4f, 1.6f, .7f), 0, 0);
                    if (d.shot != SHOT_BOLT)
                        for (int i = 0; i < 4; i++) fx.puff(e.p + dir * k, dir * fx.R(1, 5) + fx.ball(), up, fx.R(.4f, .9f), k * .4f, 1.5f, V(.25f, .24f, .23f), .4f, 3);
                    if (k > .9f) fx.glow(e.p + dir, V(2.5f, 1.6f, .7f), 10 * k, .14f);
                }
                break;
            }
            case E_HIT: {
                const Def& d = DEF[e.kind];
                if (d.shot == SHOT_BULLET || d.shot == SHOT_BOLT) {
                    for (int i = 0; i < 3; i++) fx.puff(e.p, fx.ball() * 4, up, .22f, .08f, 0, V(2.0f, 1.4f, .6f), 0, 0, 9);
                } else if (d.shot != SHOT_BEAM || e.kind == U_STILT)
                    fx.boom(e.p, up, d.shot == SHOT_ROCKET ? .65f : d.shot == SHOT_SHELL ? .85f : d.shot == SHOT_ARC ? 1.9f : d.shot == SHOT_BOMB ? 2.2f : 1.1f);
                if (d.shot == SHOT_ARC || d.shot == SHOT_BOMB) fx.mark(e.p, 3.4f, 22, false), fx.mark(e.p, d.splash * 1.3f, .4f, true, V(.55f, .48f, .38f));
                break;
            }
            case E_DIE: {
                const Def& d = DEF[e.kind];
                vec3 p = e.p + up * (d.cls & A_AIR ? AIR_HIGH : d.radius * .4f);
                if (d.cls & A_BIO) {
                    for (int i = 0; i < 6; i++) fx.puff(p, fx.ball() * 2 + up, up, .5f, .3f, 1.2f, V(.5f, .45f, .4f), .5f, 3);
                    for (int i = 0; i < 4; i++) fx.puff(p, fx.ball() * 3 + up * 3, up, 1.1f, .30f, 0, V(.3f, .3f, .3f), 1, 0, 11, M_CHUNK);
                } else {
                    float k = isBuilding(e.kind) ? d.radius * .8f : d.radius * 1.2f + .4f;
                    fx.boom(p, up, k);
                    if (!(d.cls & A_AIR)) {
                        fx.mark(e.p, d.radius * (isBuilding(e.kind) ? 1.25f : 1.7f), isBuilding(e.kind) ? 60.0f : 26.0f, false);
                        fx.mark(e.p, d.radius * (isBuilding(e.kind) ? 2.4f : 2.8f), isBuilding(e.kind) ? .9f : .4f, true, V(.6f, .5f, .4f));
                        for (int i = 0; i < (isBuilding(e.kind) ? 14 : 5); i++) fx.puff(e.p + World::flat(fx.ball(), up) * d.radius * .5f + up * .4f, up * fx.R(1.2f, 2.6f), up, fx.R(2.5f, 5.5f), k * .5f, 1.8f, V(.08f, .075f, .07f), .55f, 3); // it goes on burning for a while
                    }
                    if (isBuilding(e.kind))
                        for (int i = 0; i < 5; i++) fx.boom(p + World::flat(fx.ball(), up) * d.radius * .7f, up, k * .45f);
                    for (int i = 0; i < (int)(6 + d.radius * 4); i++) fx.puff(p, fx.ball() * (3 + d.radius) + up * fx.R(4, 9), up, fx.R(1, 2.2f), fx.R(.4f, 1.1f) * (.5f + d.radius * .15f), 0, V(.25f, .25f, .25f), 1, 0, 12, M_CHUNK);
                }
                break;
            }
            case E_BOOM:
                fx.boom(e.p, up, 5);
                fx.mark(e.p, POW[P_BARRAGE].radius * 1.5f, 40, false), fx.mark(e.p, POW[P_BARRAGE].radius * 2, .7f, true, V(1.0f, .75f, .5f));
                for (int i = 0; i < 6; i++) fx.boom(w.ground(e.p + World::flat(fx.ball(), up) * 5), up, 2.2f);
                break;
            case E_HARVEST:
                for (int i = 0; i < 26; i++) fx.puff(e.p + World::flat(fx.ball(), up) * fx.R(0, 5) + up * .8f, up * fx.R(1.5f, 4) + fx.ball(), up, fx.R(.6f, 1.2f), .14f, 0, V(1.5f, 1.05f, .25f), 0, 0, 3);
                break;
            case E_PLACED:
                for (int i = 0; i < 24; i++) {
                    vec3 o = norm(World::flat(fx.ball(), up));
                    fx.puff(e.p + o * DEF[e.kind].radius, o * 2 + up, up, fx.R(.5f, 1.1f), .8f, 1.3f, V(.42f, .37f, .30f), .5f, 3);
                }
                break;
            case E_POWER:
                if (e.kind == P_MEND)
                    for (int i = 0; i < 50; i++) fx.puff(e.p + World::flat(fx.ball(), up) * fx.R(0, 9), up * fx.R(2, 6), up, fx.R(.5f, 1.3f), .18f, 0, V(.3f, 1.6f, .8f), 0, 0);
                if (e.kind == P_OVERCLOCK)
                    for (int i = 0; i < 30; i++) fx.puff(e.p + norm(World::flat(fx.ball(), up)) * 5, up * fx.R(3, 9), up, fx.R(.4f, 1), .2f, 0, V(1.8f, 1.2f, .3f), 0, 0);
                fx.glow(e.p + up * 2, e.kind == P_MEND ? V(.4f, 2, 1) : e.kind == P_SCAN ? V(.4f, 1.2f, 2) : V(2, 1.4f, .5f), 22, .7f);
                break;
            }
        }
    }

    // ---- one view. mask: whose eyes (bits), 0 sees all
    void look(View& v, Sim& s, float alpha, int mask, u32 pointed) {
        const World& w = s.w;
        Stage st;
        st.near_ = v.near_, st.far_ = v.far_;
        auto seenAt = [&](vec3 p) { return !mask || (s.vis[w.cellAt(p)] & mask); };
        const float NEAR_ = 62;
        // plants and rocks
        for (const Prop& p : w.props) {
            const bool tall = p.which < 3;
            float rad = tall ? 6.0f : 1.0f, d = vis(v, w, p.p, rad);
            if (d < 0 || (!tall && d > 95)) continue;
            if (!tall && w.block[p.cell]) continue;
            u8 known = mask ? s.vis[p.cell] & mask : 1, ever = mask ? s.seen[p.cell] & mask : 1;
            Stage q = st;
            q.isFar = d > (tall ? NEAR_ : 40.0f);
            q.seen = known ? 1 : ever ? .35f : .06f;
            q.tint = V(1, 1, 1);
            Xf m = standing(p.p, w.east(p.p), p.up);
            m = mul(m, turnY(p.yaw));
            q.put(M_PROP0 + p.which, m, p.s, p.s, p.s);
        }
        if (w.shape == W_HALO) st.put(M_HULL, xfIdent());
        // everybody
        for (Ent& u : s.e) {
            if (!u.kind) continue;
            const Def& D = DEF[u.kind];
            const bool still = isBuilding(u.kind) || isRes(u.kind);
            vec3 p = mix(u.was, u.p, alpha);
            bool now = seenAt(u.p) || (mask && u.owner < PLAYERS && (mask >> u.owner & 1));
            if (!now && (!still || !(u.seenBy & mask))) continue;
            const bool fly = s.air(u);
            float d = vis(v, w, fly ? p + w.upAt(p) * AIR_HIGH : p, D.radius * 1.3f + 4);
            if (d < 0) continue;
            Pose q;
            q.kind = u.kind, q.w = &w, q.id = u.id;
            vec3 up = w.upAt(p), f = norm(mix(u.wasF, u.f, alpha));
            Stage g = st;
            g.isFar = d > NEAR_ + D.radius * 4;
            if (!still) p = w.ground(p);
            q.at = standing(p, f, up);
            if (!still && !fly && !(D.cls & A_BIO) && u.kind != U_STILT && d < 110) { // lie on the slope
                float r = D.radius * .8f;
                vec3 z = norm(w.ground(p + q.at.z * r) - w.ground(p - q.at.z * r)), x = norm(w.ground(p + q.at.x * r) - w.ground(p - q.at.x * r));
                vec3 y = norm(cross(z, x));
                q.at = { norm(cross(y, z)), y, z, p };
            }
            q.aim = norm(mix(u.wasA, u.a, alpha));
            q.walked = u.walked;
            q.moving = clampf(len(u.v) / tmax(.1f, D.speed) * 1.4f, 0, 1);
            q.deploy = u.deploy;
            q.recoil = clampf(u.recoil - alpha * DT * 5, 0, 1);
            q.work = u.digging ? 1.0f : 0.0f;
            q.time = time + (u.id & 63) * .37f;
            q.grow = u.grow;
            q.carry = u.carry, q.carryK = u.carryK;
            q.busy = u.nqueue > 0 || (u.kind == B_REFINERY && u.busyAt > s.tick - 24);
            if (u.kind == R_ORE) q.amount = clampf(u.amount / (float)ORE_FIELD, 0, 1);
            g.tint = u.owner < PLAYERS ? TEAMCOL[u.owner] : V(1, 1, 1);
            g.seen = now ? 1.0f : .38f;
            float since = (s.tick + alpha - u.hurtAt) * DT;
            g.flash = u.id == pointed ? .10f : 0;
            if (since < .12f) g.flash = tmax(g.flash, .35f);
            if (isBuilding(u.kind) && !s.done(u)) {
                g.cut = u.build * TALL_OF[u.kind] - .05f;
                Stage sc = g;
                sc.cut = 1e9f, sc.flash = 0;
                sc.put(M_SCAFFOLD, q.at, D.radius * .98f, tmin(TALL_OF[u.kind], 5.5f) * (.25f + .75f * u.build), D.radius * .98f);
            }
            pose(g, q);
            // smoke and sparks that go on all the time
            if (now && d < 120) {
                float rate = every;
                if (u.kind == R_VENT && !u.link && fx.R(0, 1) < rate * 9) fx.puff(p + up * .6f + World::flat(fx.ball(), up) * .6f, up * fx.R(1.5f, 3), up, fx.R(1.5f, 3), .5f, 1.2f, V(.25f, .75f, .5f), .22f, 3);
                if (isBuilding(u.kind) && s.done(u)) {
                    float hurt = 1 - u.hp / D.hp;
                    if (hurt > .4f && fx.R(0, 1) < rate * 14 * hurt) {
                        vec3 o = p + World::flat(fx.ball(), up) * D.radius * .6f + up * TALL_OF[u.kind] * .4f;
                        fx.puff(o, up * 2.5f, up, 2, .8f, 1.5f, V(.07f, .065f, .06f), .7f, 3);
                        if (hurt > .65f) fx.puff(o, up * 2, up, .7f, .7f, 1, V(1.6f, .6f, .15f), .1f, 3);
                    }
                    if (u.kind == B_FACTORY && q.busy && fx.R(0, 1) < rate * 10) fx.puff(mul(q.at, V(4.45f, 6.0f, -3.0f + (fx.R(0, 1) < .5f ? 0 : 1.7f))), up * 2, up, 3, .55f, 1.6f, V(.22f, .22f, .23f), .4f, 3);
                    if (u.clock > 0 && fx.R(0, 1) < rate * 20) fx.puff(p + norm(World::flat(fx.ball(), up)) * D.radius, up * 4, up, .8f, .13f, 0, V(1.8f, 1.2f, .3f), 0, 0);
                    if (u.kind == B_FARM && u.grow >= 1 && fx.R(0, 1) < rate * 16) fx.puff(p + World::flat(fx.ball(), up) * 4.5f + up, up * 1.2f, up, 1, .12f, 0, V(1.7f, 1.2f, .3f), 0, 0);
                }
                if (u.digging && fx.R(0, 1) < rate * 24) {
                    vec3 o = p + q.at.z * 1.2f + up * .5f;
                    fx.puff(o, fx.ball() * 2.5f + up * 2, up, .35f, .06f, 0, V(2, 1.3f, .4f), 0, 0, 9);
                    if (u.nq && u.q[0].type != O_GATHER) fx.glow(o, V(1.2f, 1.4f, 2), 4, .05f);
                }
                if ((u.kind == U_WHIPPET || u.kind == U_ANVIL || u.kind == U_LONGBOW) && q.moving > .5f && fx.R(0, 1) < rate * 12) fx.puff(p - q.at.z * D.radius + up * .2f, up * .8f, up, 1, .45f, 1.6f, mix(THEMES[w.theme].mid, V(.5f, .45f, .4f), .5f), .28f, 3);
            }
        }
        // shots on their way
        float t = s.tick + alpha - 1;
        for (const Shot& h : s.shots) {
            float k = clampf((t - h.born) / tmax(1, h.lands - h.born), 0, 1);
            Ent* at = s.get(h.at);
            vec3 to = at && h.shot != SHOT_ARC && h.shot != SHOT_BOMB ? s.middle(*at) : h.to, p = mix(h.from, to, k), up = w.upAt(p), dir = norm(to - h.from);
            if (!seenAt(p)) continue;
            // over the bend of the world, not through it
            float sag = w.shape == W_HALO ? 0 : tmax(0.0f, w.altBase(h.from) * (1 - k) + w.altBase(to) * k - w.altBase(p));
            p += up * sag;
            if (h.shot == SHOT_ARC) {
                float hi = len(to - h.from) * .32f;
                p += up * (4 * k * (1 - k) * hi);
                dir = norm(dir + up * ((1 - 2 * k) * 1.3f));
            }
            if (h.shot == SHOT_BOMB) p = h.from + (to - h.from) * k + up * (AIR_HIGH * .15f * (1 - k) - AIR_HIGH * .15f * k * k), dir = -up;
            Xf m = standing(p, fabsf(dot(dir, up)) > .95f ? w.east(p) : dir, up);
            m.z = dir, m.x = norm(cross(m.y, m.z)), m.y = cross(m.z, m.x);
            if (vis(v, w, p, 2) < 0) continue;
            if (h.shot == SHOT_ROCKET || h.shot == SHOT_BOMB) {
                st.put(M_ROCKET, m, h.shot == SHOT_BOMB ? 1.6f : 1, h.shot == SHOT_BOMB ? 1.6f : 1, h.shot == SHOT_BOMB ? 1.6f : 1);
                if (h.shot == SHOT_ROCKET) {
                    quadFx(v.fx, p - dir * .45f, v.r * .35f, v.u * .35f, 0, V(2, 1.1f, .4f), 0);
                    if (fx.R(0, 1) < .5f) fx.puff(p - dir * .5f, V(0, 0, 0), up, .7f, .22f, 1.6f, V(.4f, .4f, .42f), .4f, 3);
                }
            } else if (h.shot == SHOT_SHELL || h.shot == SHOT_ARC) {
                float z = h.shot == SHOT_ARC ? 1.8f : 1;
                st.put(M_SHELL, m, z, z, z);
                quadFx(v.fx, p, v.r * .5f * z, v.u * .5f * z, 0, V(1.6f, .9f, .4f), 0);
            } else
                beamFx(v.fx, p - dir * 1.1f, p + dir * .5f, v.cam, .09f, V(.8f, 1.6f, 2.2f), 0);
        }
        // orbital shells and scans
        for (const Area& a : s.areas) {
            float left = (a.until - t) * DT;
            if (a.kind == P_BARRAGE) {
                float k = clampf(1 - left / 2, 0, 1);
                vec3 up = w.upAt(a.p);
                groundRing(v.fx, w, a.p, POW[P_BARRAGE].radius, .3f, V(1.6f, .35f, .15f), .7f);
                groundRing(v.fx, w, a.p, POW[P_BARRAGE].radius * (1 - k), .25f, V(1.6f, .35f, .15f), .7f);
                if (k > .55f)
                    for (int i = 0; i < 5; i++) {
                        vec3 o = a.p + rotAxis(norm(World::flat(w.east(a.p), up)), up, i * 1.3f) * (i ? 4.5f : 0);
                        float h = (1 - k) * 170 + i * 3;
                        beamFx(v.fx, o + up * (h + 22), o + up * h, v.cam, .35f, V(2.6f, 1.5f, .6f), 0);
                    }
            } else if (!mask || (mask >> a.player & 1))
                groundRing(v.fx, w, a.p, POW[P_SCAN].radius - .3f, .3f, V(.4f, 1.1f, 1.8f), .35f + .15f * sinf(time * 6));
        }
        std::vector<FxV> burnt;
        for (Mark& q : fx.marks) {
            if (!seenAt(q.p) || vis(v, w, q.p, q.r) < 0 || len(q.p - v.cam) > 170) continue;
            const float k = q.age / q.life;
            if (q.wave) {
                const float o = 1 - (1 - k) * (1 - k);
                groundRing(burnt, w, q.p, q.r * o, q.r * .16f * (1 - k) + .05f, q.c, .45f * (1 - k), 0, 1, .2f, true);
            } else
                scorch(burnt, w, q.p, q.r, .8f * tmin(1.0f, (1 - k) * 3) * tmin(1.0f, q.age * 8));
        }
        v.fx.insert(v.fx.begin(), burnt.begin(), burnt.end()); // under everything else
        for (Glow& g : fx.glows)
            if (v.lights.size() < 14 && seenAt(g.p)) v.lights.push_back({ g.p, g.r, g.c * (1 - g.age / g.life) });
        for (Trace& q : fx.traces)
            if (seenAt(q.a) || seenAt(q.b)) beamFx(v.fx, q.a, q.b, v.cam, q.w * (1 - .6f * q.age / q.life), q.c * (1 - q.age / q.life), 0);
        for (Puff& q : fx.puffs) {
            if (!seenAt(q.p)) continue;
            float k = q.age / q.life, z = q.size * (1 + q.grow * k), a = (1 - k) * tmin(1.0f, k * 12 + .3f);
            if (dot(q.p - v.cam, v.f) < -z) continue;
            if (q.mesh >= 0) {
                Xf m = standing(q.p, rotAxis(w.east(q.p), q.up, q.spin * q.age * 3), q.up);
                st.put(q.mesh, mul(m, turnX(q.spin * q.age * 4)), z, z, z);
                continue;
            }
            float c = cosf(q.spin * (.4f + k * .3f)), sn = sinf(q.spin * (.4f + k * .3f));
            vec3 lit = q.c;
            if (q.shape == 3 && q.a > .3f) lit = lit * q.a; // smoke is lit by whatever light there is
            quadFx(v.fx, q.p, (v.r * c + v.u * sn) * z, (v.u * c - v.r * sn) * z, q.shape, lit * a, q.a * a);
        }
    }
};

// ---- the outside of a halo, made to fit it: hull plates, ribs and lit windows on the rims
static void haloHull(std::vector<Vtx>& out, const World& w) {
    Forge f;
    const float R = w.R, W = w.W * .5f, top = 13;
    const int n = 180;
    auto P = [&](int i, float rad, float y) {
        float a = i * 2 * PI / n;
        return V(cosf(a) * rad, y, sinf(a) * rad);
    };
    u32 r = 3;
    for (int i = 0; i < n; i++) {
        vec3 o = P(i, 1, 0) + P(i + 1, 1, 0);
        for (int s = -1; s <= 1; s += 2) {
            float y0 = s * W, y1 = s * (W + 4), Y = (float)s;
            vec3 c = mix(V(.34f, .35f, .37f), V(.50f, .50f, .49f), rnd01(r));
            f.paint(c);
            f.quad(P(i, R + 2, y0), P(i + 1, R + 2, y0), P(i + 1, R - top, y0), P(i, R - top, y0), V(0, -Y, 0)); // inside of the rim
            f.paint(mix(c, V(.62f, .60f, .55f), .5f));
            f.quad(P(i, R - top, y0), P(i + 1, R - top, y0), P(i + 1, R - top - 1, y1), P(i, R - top - 1, y1), -o);
            f.paint(c * .8f);
            f.quad(P(i, R + 6, y1), P(i + 1, R + 6, y1), P(i + 1, R - top - 1, y1), P(i, R - top - 1, y1), V(0, Y, 0));
            if (i % 3 == 0) { // a rib with a light
                f.paint(V(.20f, .20f, .22f));
                vec3 b[8];
                for (int k = 0; k < 8; k++) {
                    float a = (i + (k & 1 ? .16f : -.16f)) * 2 * PI / n, q = k & 2 ? R - top - 1.6f : R + 3, y = s * (W + (k & 4 ? 4.2f : -.8f));
                    b[k] = V(cosf(a) * q, y, sinf(a) * q);
                }
                f.hexa(b, .15f);
                f.paint(i % 9 == 0 ? V(1, .5f, .15f) : V(.55f, .85f, 1), 127);
                for (int k = 0; k < 8; k++) {
                    float a = (i + (k & 1 ? .07f : -.07f)) * 2 * PI / n, q = k & 2 ? R - top + 1.6f : R - top + 3.4f, y = s * (W - (k & 4 ? .75f : 1.0f));
                    b[k] = V(cosf(a) * q, y, sinf(a) * q);
                }
                f.hexa(b, 0);
            } else { // windows
                f.paint(rnd01(r) < .6f ? V(1, .8f, .5f) * .8f : V(.10f, .11f, .13f), rnd01(r) < .6f ? 127 : 0);
                for (int k = 0; k < 2; k++) f.quad(P(i, R - top + 5 + k * 3, y0 - s * .05f), P(i + 1, R - top + 5 + k * 3, y0 - s * .05f), P(i + 1, R - top + 5.6f + k * 3, y0 - s * .05f), P(i, R - top + 5.6f + k * 3, y0 - s * .05f), V(0, -Y, 0));
            }
        }
        for (int k = 0; k < 8; k++) { // the back
            float y0 = -W - 4 + k * (2 * W + 8) / 8, y1 = y0 + (2 * W + 8) / 8;
            f.paint(mix(V(.26f, .27f, .29f), V(.42f, .42f, .42f), rnd01(r)));
            f.quad(P(i, R + 6, y0), P(i + 1, R + 6, y0), P(i + 1, R + 6, y1), P(i, R + 6, y1), o);
        }
    }
    out = f.v;
}
