// growrides.h - who is on the road. Included by grow.h, inside its namespace, once the presets are known.
// Only the road itself decides, so two tiles that share one agree. The same list is used for a road as an object and for one on a land.
#pragma once

static float rideLong(const char* what) { return vehicleFront(madeOf(*preset(what))) * 2; }
static std::vector<Ride> ridesOn(const Flow& f) {
    std::vector<Ride> o;
    const float t = f.q.v[RD_TRAFFIC], H = f.half;
    const int of = (int)(f.q.v[RD_OF] + .5f);
    if (t <= .001f || isLine(f.q) || f.len < 6 || of == OF_PLANKS || of == OF_STEPS || H < 1.05f) return o;
    // a long one does not fit round a sharp bend
    auto fits = [&](float s, float l) {
        if (s - l * .5f < 1 || s + l * .5f > f.len - 1) return false;
        Flow::S a = f.at(s - l * .42f), b = f.at(s + l * .42f);
        return a.dx * b.dx + a.dz * b.dz > (l > 8 ? .96f : .82f);
    };
    if (of == OF_RAILS) {
        if (H < 1.3f) return o;
        static const char* const ENGINES[] = { "steam engine", "diesel engine" };
        static const char* const GOODS[] = { "goods wagon", "tank wagon", "coal wagon", "log wagon", "goods wagon" };
        const float every = lerpf(500, 130, t);
        const int n = tmax(1, (int)(f.len / every + spot(1, 2, 3, f.q.seed)));
        for (int i = 0; i < n; i++) {
            u32 r = hash2(i, 411, f.q.seed) | 1;
            const char* e = ENGINES[(int)(rnd01(r) * 1.99f)];
            const bool people = rnd01(r) < .4f, turned = rnd01(r) < .5f;
            const int cars = 2 + (int)(rnd01(r) * 5);
            const float dir = turned ? 1.0f : -1.0f; // the wagons come after it
            float all = rideLong(e) + 12 * cars, s = (i + .3f + .4f * rnd01(r)) * f.len / n - dir * all * .5f;
            s = clampf(s, 7, tmax(7.0f, f.len - 7));
            float l = rideLong(e);
            for (int c = 0; c <= cars; c++) {
                const char* w = !c ? e : people ? "passenger coach" : GOODS[(int)(rnd01(r) * 4.99f)];
                float k = rideLong(w);
                if (c) s += dir * (l + k + .5f) * .5f;
                l = k;
                if (fits(s, k)) o.push_back({ w, s, 0, k, (int)(rnd01(r) * 2.99f), turned });
            }
        }
        return o;
    }
    static const char* const STREET[] = { "small car", "sedan", "sedan", "station wagon", "van", "taxi", "small car", "pickup", "delivery truck", "city bus", "police car", "sedan" };
    static const char* const OPEN[] = { "sedan", "station wagon", "pickup", "semi truck", "van", "sedan", "tank truck", "delivery truck", "small car", "off-roader", "logging truck", "sedan" };
    static const char* const LANE[] = { "pickup", "farm tractor", "station wagon", "off-roader", "farm cart", "farm tractor", "small car", "van" };
    static const char* const WORK[] = { "dump truck", "dump truck", "logging truck", "off-roader", "dump truck", "pickup", "tank truck", "dump truck" };
    const bool soft = of <= OF_GRAVEL, town = (int)(f.q.v[RD_EDGE] + .5f) == EDGE_WALK || of == OF_COBBLES || of == OF_PAVING;
    const char* const* who = soft ? H > 3 ? WORK : LANE : town ? STREET : OPEN;
    const int many = soft ? 8 : 12, lanes = (int)(f.q.v[RD_LINES] + .5f) == 3 ? tmax(1, (int)(H * 2 / 3.6f + .5f) / 2) : 1;
    const bool single = H < 2.2f;
    const float every = lerpf(190, 24, sqrtf(t)) * (soft && H <= 3 ? 1.6f : 1);
    for (int side = 0; side < (single ? 1 : 2); side++)
        for (int lane = 0; lane < lanes; lane++) {
            float off = single ? 0 : (lane + .5f) * H / lanes, done = 0;
            const int n = tmax(f.len < 60 && !side && !lane ? 1 : 0, (int)(f.len / every + spot(side, lane, 5, f.q.seed)));
            for (int i = 0; i < n; i++) {
                u32 r = hash2(i, side * 10 + lane + 900, f.q.seed) | 1;
                float s = (i + .5f + (rnd01(r) - .5f) * .7f) * f.len / n;
                const char* w = who[(int)(rnd01(r) * many) % many];
                const int which = (int)(rnd01(r) * 4.99f);
                float l = rideLong(w);
                if (l > 8 && H < 2.7f) w = "pickup", l = rideLong(w);
                if (s - l * .5f < done || !fits(s, l)) continue;
                done = s + l * .5f + 3;
                o.push_back({ w, s, side ? -off : off, l, which, side != 0 || (single && (f.q.seed & 1)) });
            }
        }
    return o;
}
// Where it stands: its middle on the road, which way it looks and what is up for it.
static void rideAt(const Bed& b, const Ride& r, vec3& at, vec3& to, vec3& up) {
    const float h = b.of == OF_RAILS ? .23f : .02f;
    vec3 p = b.sur(tmin(b.f.len, r.s + r.len * .33f), r.off, h), q = b.sur(tmax(0.0f, r.s - r.len * .33f), r.off, h), side = b.sur(r.s, r.off + .6f, h) - b.sur(r.s, r.off - .6f, h);
    at = (p + q) * .5f;
    to = norm(p - q);
    up = norm(cross(side, to));
    if (up.y * b.up < 0) up = -up;
    if (r.turned) to = -to;
}
static void traffic(const Flow& f, const Bed& b, Mold& m, bool fine) {
    for (const Ride& r : ridesOn(f)) {
        Mold one;
        one.keep = m.keep;
        vehicle(madeOf(*preset(r.what), 7 + r.which * 101), one, fine);
        vec3 at, to, up;
        rideAt(b, r, at, to, up);
        vec3 z = -to, x = cross(up, z);
        for (Vtx& q : one.v) {
            vec3 p = at + x * q.p[0] + up * q.p[1] + z * q.p[2], n = norm(x * (float)q.n[0] + up * (float)q.n[1] + z * (float)q.n[2]);
            q.p[0] = p.x, q.p[1] = p.y, q.p[2] = p.z;
            q.n[0] = (int8_t)(n.x * 127), q.n[1] = (int8_t)(n.y * 127), q.n[2] = (int8_t)(n.z * 127);
        }
        m.v.insert(m.v.end(), one.v.begin(), one.v.end());
    }
}
