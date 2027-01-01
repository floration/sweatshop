// ragdoll.inl - part of struct Game: the fallen. Nineteen points held together by lengths, thrown by what hit them, that come to rest on land, steps, rocks
// and roofs. Only for the picture and only around you: the war itself needs no more than the place where a body lies (Fighter::p follows it).
    enum { D_HIP, D_NECK, D_HEAD, D_SHL, D_SHR, D_ELL, D_ELR, D_WRL, D_WRR, D_HIL, D_HIR, D_KNL, D_KNR, D_ANL, D_ANR, D_TOL, D_TOR, D_FRONT, D_BACK, DOLLS };
    static const int BODIES = 200;
    struct Doll {
        int who = -1;
        float t = 0, calm = 0, twist = 1; // twist: how much of the turn behind a rifle the chest still has
        bool still = false;
        vec3 p[DOLLS], v[DOLLS], old[DOLLS];
    };
    std::vector<Doll> doll;
    struct Tie { // two points that stay between lo and hi apart
        int a, b;
        float lo, hi;
    };
    static vec3 dollAt(int k) { // the trunk as it was sculpted, from the hip
        using namespace models;
        switch (k) {
        case D_NECK: return NECK;
        case D_HEAD: return V(0, .79f, .02f);
        case D_SHL: return ARMAT;
        case D_SHR: return V(-ARMAT.x, ARMAT.y, ARMAT.z);
        case D_FRONT: return V(0, .38f, .10f);
        case D_BACK: return V(0, .38f, -.12f);
        default: return V(0, 0, 0);
        }
    }
    static float dollRad(int k) {
        static const float R_[DOLLS] = { .11f, .07f, .11f, .08f, .08f, .05f, .05f, .065f, .065f, .09f, .09f, .065f, .065f, .05f, .05f, .03f, .03f, .04f, .04f };
        return R_[k];
    }
    static const std::vector<Tie>& ties() {
        static const std::vector<Tie> all = [] {
            using namespace models;
            std::vector<Tie> t;
            static const int TRUNK[6] = { D_HIP, D_NECK, D_SHL, D_SHR, D_FRONT, D_BACK };
            for (int i = 0; i < 6; i++)
                for (int j = i + 1; j < 6; j++) { const float l = len(dollAt(TRUNK[i]) - dollAt(TRUNK[j])); t.push_back({ TRUNK[i], TRUNK[j], l, l }); }
            t.push_back({ D_HIL, D_HIR, .21f, .21f }), t.push_back({ D_HEAD, D_NECK, .19f, .19f });
            t.push_back({ D_HEAD, D_FRONT, .33f, .47f }), t.push_back({ D_HEAD, D_BACK, .36f, .50f });
            for (int s = 0; s < 2; s++) {
                t.push_back({ D_HEAD, D_SHL + s, .23f, .40f });
                t.push_back({ D_HIL + s, D_HIP, .105f, .105f }), t.push_back({ D_HIL + s, D_NECK, .58f, .64f }), t.push_back({ D_HIL + s, D_SHL + s, .50f, .565f }); // so far the waist turns
                t.push_back({ D_SHL + s, D_ELL + s, UPARM, UPARM }), t.push_back({ D_ELL + s, D_WRL + s, FOREARM, FOREARM }), t.push_back({ D_SHL + s, D_WRL + s, .20f, UPARM + FOREARM - .015f });
                t.push_back({ D_ELL + s, D_HIP, .24f, 9 }), t.push_back({ D_WRL + s, D_HIP, .17f, 9 }), t.push_back({ D_WRL + s, D_FRONT, .13f, 9 }), t.push_back({ D_WRL + s, D_BACK, .15f, 9 }), t.push_back({ D_WRL + s, D_HEAD, .17f, 9 }); // not through the body
                t.push_back({ D_HIL + s, D_KNL + s, THIGH, THIGH }), t.push_back({ D_KNL + s, D_ANL + s, SHIN, SHIN }), t.push_back({ D_HIL + s, D_ANL + s, .36f, THIGH + SHIN - .01f });
                t.push_back({ D_KNL + s, D_NECK, .56f, 9 }), t.push_back({ D_KNL + s, D_HIR - s, .30f, .62f });
                t.push_back({ D_ANL + s, D_TOL + s, .17f, .17f }), t.push_back({ D_KNL + s, D_TOL + s, .42f, .56f });
            }
            t.push_back({ D_KNL, D_KNR, .15f, 9 }), t.push_back({ D_ANL, D_ANR, .13f, 9 }), t.push_back({ D_WRL, D_WRR, .11f, 9 });
            return t;
        }();
        return all;
    }
    const Doll* dollOf(int i) const {
        const Fighter& q = f[i];
        return !q.alive && q.doll > 0 && q.doll <= (int)doll.size() && doll[q.doll - 1].who == i ? &doll[q.doll - 1] : 0;
    }
    void collapse(int i, int by, bool head_) { // somebody dies: its bones, as it stood there, and the shove it got
        Fighter& q = f[i];
        q.doll = 0;
        if (quiet || len(q.p - ear) > 230) return;
        int at = -1;
        float far_ = -1;
        for (int k = 0; k < (int)doll.size(); k++) {
            const Doll& d = doll[k];
            if (d.who < 0 || d.who == i) { at = k, doll[k].who = -1; break; }
        }
        if (at < 0 && doll.size() < BODIES) at = (int)doll.size(), doll.push_back(Doll());
        for (int k = 0; at < 0 && k < (int)doll.size(); k++) { const float l = len(doll[k].p[0] - ear); if (l > far_) far_ = l; }
        for (int k = 0; at < 0 && k < (int)doll.size(); k++) if (len(doll[k].p[0] - ear) >= far_) at = k; // the one furthest away makes room
        Doll& d = doll[at];
        d = Doll(), d.who = i, q.doll = at + 1;
        using namespace models;
        u32 own = hash2(i, tick, 977) | 1; // its own dice: a picture may not change the war
        auto R_ = [&](float a, float b) { return a + (b - a) * rnd01(own); };
        const float hip = .925f - q.crouch * .46f;
        const bool run = q.pace > 6.2f && q.ground;
        const Xf root = aimXf(q.p, q.yaw), body = mul(root, aimXf(V(0, hip, 0), 0, run ? -.20f : clampf(q.pitch, -1, 1) * .55f - .06f)), chest = mul(body, models::twist());
        for (int k : { D_HIP, D_NECK, D_SHL, D_SHR, D_FRONT, D_BACK }) d.p[k] = mul(chest, dollAt(k));
        d.p[D_HEAD] = mul(body, dollAt(D_HEAD));
        for (int s = 0; s < 2; s++) {
            const float side = s ? -1.0f : 1.0f, ph = q.stride + (s ? 0 : PI), amp = tmin(.44f, q.pace * .075f);
            d.p[D_HIL + s] = mul(root, V(side * .105f, hip, 0));
            const vec3 hand = mul(body, GRIP + (s ? V(0, 0, -.08f) : V(.06f, -.03f, .24f)));
            d.p[D_ELL + s] = joint(d.p[D_SHL + s], hand, UPARM, FOREARM, rot(body, V(side * .4f, -1, -.2f)));
            d.p[D_WRL + s] = d.p[D_ELL + s] + norm(hand - d.p[D_ELL + s]) * FOREARM;
            const vec3 ank = mul(root, V(side * .12f, ANKLE + tmax(0.0f, cosf(ph)) * amp * .42f, sinf(ph) * amp + (s ? -.24f : .20f) * q.crouch));
            d.p[D_KNL + s] = joint(d.p[D_HIL + s], ank, THIGH, SHIN, root.z);
            d.p[D_ANL + s] = d.p[D_KNL + s] + norm(ank - d.p[D_KNL + s]) * SHIN;
            d.p[D_TOL + s] = d.p[D_ANL + s] + root.z * .165f - V(0, .04f, 0);
        }
        // nobody's arm may begin on the other side of a wall
        for (int k = 1; k < DOLLS; k++) {
            const vec3 from = V(q.p.x, d.p[k].y, q.p.z), way = d.p[k] - from;
            const float l = len(way), t = l > .05f ? w->cast(from, way * ((l + .12f) / l)) : 1;
            if (t < 1) d.p[k] = from + way * tmax(0.0f, t * (l + .12f) / l - .12f / l);
        }
        vec3 go = q.v, shove = by >= 0 ? q.push * .85f : V(0, 0, 0);
        if (len(go) > 30) go = norm(go) * 30;
        const vec3 lean = V(R_(-.8f, .8f), 0, R_(-.8f, .8f));
        for (int k = 0; k < DOLLS; k++) {
            const float up = clampf((d.p[k].y - q.p.y) / 1.6f, 0, 1);
            d.v[k] = go + (shove + lean) * (.25f + up) + V(R_(-.4f, .4f), R_(-.2f, .3f), R_(-.4f, .4f)), d.old[k] = d.p[k];
        }
        if (head_) d.v[D_HEAD] += shove * 1.6f;
    }
    void toss_(vec3 p, float rad) { // a blast throws whoever lies or falls there
        for (Doll& d : doll) {
            if (d.who < 0 || len(d.p[D_HIP] - p) > rad + 2.5f || (len(d.p[D_HIP] - p) > 1.5f && !w->clear(p + V(0, .3f, 0), d.p[D_HIP] + V(0, .25f, 0)))) continue;
            d.still = false, d.calm = 0, d.t = tmin(d.t, 1.0f);
            for (int k = 0; k < DOLLS; k++) {
                const vec3 to = d.p[k] - (p - V(0, 1.3f, 0));
                const float l = len(d.p[k] - p);
                d.v[k] += norm(to) * ((4 + 1.1f * tmin(rad, 9.0f)) * clampf(1.15f - l / (rad + 2.5f), 0, 1));
            }
        }
    }
    void dollStep(Doll& d) {
        const std::vector<Tie>& T = ties();
        const Machine* near_[4];
        int cars = 0;
        for (const Machine& o : m) {
            if (!o.alive || cars >= 4) continue;
            const float r = tmax(CRAFT[o.kind].half.x, CRAFT[o.kind].half.z) + 1.6f;
            const vec3 to = o.p - d.p[D_HIP];
            if (to.x * to.x + to.z * to.z > r * r || fabsf(to.y) > CRAFT[o.kind].half.y * 2 + 2) continue;
            if (!isGiant(o.kind)) near_[cars++] = &o;
            if (d.still && len(o.v) > .8f) d.still = false, d.calm = 0, d.t = tmin(d.t, 3.0f);
        }
        for (int k = 0; k < DOLLS; k++) d.old[k] = d.p[k];
        d.twist = tmax(0.0f, d.twist - DT * 2.5f);
        if (d.still) return;
        const int SUB = 2;
        const float h = DT / SUB;
        for (int sub = 0; sub < SUB; sub++) {
            vec3 was[DOLLS], nor[DOLLS], mean = V(0, 0, 0);
            bool touch[DOLLS] = {};
            for (int k = 0; k < DOLLS; k++) mean += d.v[k] * (1.0f / DOLLS);
            for (int k = 0; k < DOLLS; k++) d.v[k] = d.v[k] + (mean - d.v[k]) * .035f - V(0, 12 * h, 0), was[k] = d.p[k], d.p[k] += d.v[k] * h; // joints are not without resistance
            for (int pass = 0; pass < 8; pass++) {
                for (const Tie& t : T) {
                    vec3 x = d.p[t.b] - d.p[t.a];
                    const float l = len(x), want = clampf(l, t.lo, t.hi);
                    if (l == want || l < 1e-5f) continue;
                    const float wa = weightOf(t.a), wb = weightOf(t.b);
                    x = x * ((l - want) / l / (wa + wb));
                    d.p[t.a] += x * wa, d.p[t.b] -= x * wb;
                }
                for (int s = 0; s < 2; s++) { // knees bend one way only, and a leg does not go far behind
                    vec3 &H = d.p[D_HIL + s], &K = d.p[D_KNL + s], &A = d.p[D_ANL + s];
                    const vec3 x = norm(d.p[D_HIL] - d.p[D_HIR]), z = norm(d.p[D_FRONT] - d.p[D_BACK]), c = cross(A - H, x);
                    if (len(c) > .15f) {
                        const vec3 fw = norm(c);
                        const float off = dot(K - (H + A) * .5f, fw);
                        if (off < .01f) K += fw * ((.01f - off) * .5f), H -= fw * ((.01f - off) * .25f), A -= fw * ((.01f - off) * .25f);
                    }
                    const float back_ = dot(K - H, z) + .14f;
                    if (back_ < 0) K -= z * (back_ * .6f), H += z * (back_ * .2f);
                }
                if (pass % 4 == 3) for (int k = 0; k < DOLLS; k++) outOfWalls(d.p[k], was[k], dollRad(k), near_, cars, touch[k], nor[k]);
            }
            float fast = 0;
            for (int k = 0; k < DOLLS; k++) {
                const vec3 had = d.v[k];
                vec3 v = (d.p[k] - was[k]) * (1 / h);
                if (touch[k]) {
                    const float in = tmin(0.0f, dot(v, nor[k]));
                    v = v - nor[k] * dot(v, nor[k]);
                    const float l = len(v), grip = .9f * 12 * h * 1.6f + .35f * tmax(0.0f, -dot(had, nor[k]) - 12 * h * 2);
                    v = l > grip ? v * ((l - grip) / l) : V(0, 0, 0);
                    v += nor[k] * in;
                }
                const float l = len(v), most = tmax(18.0f, tmin(32.0f, -mean.y + 4));
                if (l > most) v = v * (most / l);
                d.v[k] = v, fast = tmax(fast, l);
            }
            d.calm = fast < .35f ? d.calm + h : 0;
        }
        d.t += DT;
        if (d.calm > .4f || (d.t > 5 && d.p[D_HIP].y - w->heightAt(d.p[D_HIP].x, d.p[D_HIP].z) < 3)) {
            d.still = true;
            for (vec3& v : d.v) v = V(0, 0, 0);
        }
    }
    static float weightOf(int k) { return k == D_HIP || k == D_NECK || k == D_FRONT || k == D_BACK ? .5f : k == D_HIL || k == D_HIR || k == D_SHL || k == D_SHR ? .7f : 1; } // light things give way
    void outOfWalls(vec3& p, vec3 was, float rad, const Machine* const* car, int cars, bool& touch, vec3& nor) const {
        auto block = [&](vec3 q, vec3 o, vec3 half, int& ax, float& by_) { // the nearest way out, but never through to the other side
            const float *Q = &q.x, *O = &o.x, *H = &half.x;
            by_ = 1e9f, ax = -1;
            bool came = false;
            for (int a = 0; a < 3; a++) {
                const float in = H[a] + rad - fabsf(Q[a]);
                if (in <= 0) return false;
                const bool from = fabsf(O[a]) >= H[a] + rad * .5f;
                const float s = from ? (O[a] < 0 ? -1.0f : 1.0f) : Q[a] < 0 ? -1.0f : 1.0f, push_ = s * (H[a] + rad) - Q[a];
                if ((from && !came) || (from == came && fabsf(push_) < fabsf(by_))) by_ = push_, ax = a, came = came || from;
            }
            return ax >= 0;
        };
        int ax;
        float by_;
        for (int id : w->cell(p.x, p.z)) {
            const Box& b = w->box[id];
            if (fabsf(p.y - b.c.y) > b.h.y + rad) continue;
            vec3 q = World::toBox(b, p - b.c), n = V(0, 0, 0);
            if (!block(q, World::toBox(b, was - b.c), b.h, ax, by_)) continue;
            (&q.x)[ax] += clampf(by_, -.10f, .10f), (&n.x)[ax] = by_ < 0 ? -1.0f : 1.0f;
            p = b.c + World::fromBox(b, q), nor = World::fromBox(b, n), touch = true;
        }
        for (int i = 0; i < cars; i++) { // a vehicle shoves it aside
            const Xf x = aimXf(car[i]->p + V(0, CRAFT[car[i]->kind].mid, 0), car[i]->yaw);
            const vec3 to = p - x.t, half = CRAFT[car[i]->kind].half;
            vec3 q = V(dot(to, x.x), to.y, dot(to, x.z));
            if (!block(q, q, half, ax, by_)) continue;
            if (ax == 1 && by_ < 0) ax = half.x - fabsf(q.x) < half.z - fabsf(q.z) ? 0 : 2, by_ = (&q.x)[ax] < 0 ? -.05f : .05f;
            (&q.x)[ax] += clampf(by_, -.05f, .05f), p = mul(x, q);
        }
        const float land_ = w->heightAt(p.x, p.z) + rad;
        if (p.y < land_) p.y = land_, nor = w->normalAt(p.x, p.z), touch = true;
    }
    void dolls() {
        for (Doll& d : doll)
            if (d.who >= 0 && (f[d.who].alive || f[d.who].body <= 0 || &d != dollOf(d.who))) d.who = -1;
        for (size_t i = 0; i < doll.size(); i++) // they lie on each other, not in each other
            for (size_t j = i + 1; j < doll.size(); j++) {
                Doll &x = doll[i], &y = doll[j];
                if (x.who < 0 || y.who < 0 || (x.still && y.still)) continue;
                const vec3 o = x.p[D_HIP] - y.p[D_HIP];
                if (dot(o, o) > 4) continue;
                for (int k : { D_HIP, D_FRONT, D_HEAD, D_KNL, D_KNR, D_ANL, D_ANR })
                    for (int l : { D_HIP, D_FRONT, D_HEAD, D_KNL, D_KNR, D_ANL, D_ANR }) {
                        vec3 e = x.p[k] - y.p[l];
                        const float d = len(e), r = (k <= D_HEAD || k == D_FRONT ? .15f : .08f) + (l <= D_HEAD || l == D_FRONT ? .15f : .08f);
                        if (d >= r || d < 1e-4f) continue;
                        e = (e + V(0, e.y < 0 ? -.05f : .05f, 0)) * (tmin(.03f, (r - d) * .5f) / d); // rather up than aside
                        if (!x.still) x.p[k] += e * (y.still ? 1 : .5f);
                        if (!y.still) y.p[l] -= e * (x.still ? 1 : .5f);
                    }
            }
        gang().run((int)doll.size(), 4, [&](int k) { if (doll[k].who >= 0) dollStep(doll[k]); });
        for (const Doll& d : doll) { // the medics, the camera and the card look for it where it lies now
            if (d.who < 0 || d.still) continue;
            Fighter& q = f[d.who];
            vec3 p = d.p[D_HIP];
            p.y = w->floorAt(p, .36f, .1f);
            const vec3 head = d.p[D_NECK] - d.p[D_HIP];
            if (flat(head) > .2f) q.yaw = aimYaw(-head);
            vec3 s = p;
            if (d.p[D_HIP].y - p.y < 1.2f && w->shove(s, .36f, 1.8f) && flat(s - p) > .5f) continue; // nobody could stand up in there: the last good place stays
            q.p = d.p[D_HIP].y - p.y < 1.2f ? V(s.x, p.y, s.z) : d.p[D_HIP] - V(0, .9f, 0), q.v = V(0, 0, 0), q.ground = true;
        }
    }
