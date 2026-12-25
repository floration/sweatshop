// air.h - everything in the air that moves: what falls from the clouds, lightning, airplanes, balloons and birds. Where each of them is
// follows from the time alone, so nothing has to be remembered, and a picture taken twice at the same moment is the same picture.
#pragma once

struct AirLand { // what they have to know about the land below
    static const int R = 4, CELLS = 16;
    const Live* t[2 * R + 1][2 * R + 1] = {}; // the tiles around the eye
    float up = 1;                             // -1 where the land hangs
    float base = 0;                           // for where nothing has grown yet
    const Live* one = 0;                      // or the same one everywhere
    const Live* at(float x, float z) const {
        if (one) return one;
        int i = (int)floorf(x / TILE) + R, j = (int)floorf(z / TILE) + R;
        return i < 0 || j < 0 || i > 2 * R || j > 2 * R ? 0 : t[j][i];
    }
    float ground(float x, float z) const { // of land or water
        const Live* l = at(x, z);
        if (!l || l->d->h.empty()) return base;
        float g = l->see->ground(x - TILE * floorf(x / TILE), z - TILE * floorf(z / TILE));
        return l->see->hang ? g : tmax(g, l->see->water);
    }
    float cell(int x, int z) const {
        const float c = TILE / CELLS;
        const Live* l = at((x + .5f) * c, (z + .5f) * c);
        return !l || l->roof.empty() ? base * up : l->roof[(z & (CELLS - 1)) * CELLS + (x & (CELLS - 1))];
    }
    float roof(float x, float z) const { // the highest of what stands there, roughly, counted away from the ground, without steps
        const float c = TILE / CELLS;
        const int ix = (int)floorf(x / c), iz = (int)floorf(z / c);
        const float fx = x / c - ix, fz = z / c - iz;
        float k[3][3], o[4];
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 3; i++) k[j][i] = cell(ix + i - 1, iz + j - 1);
        for (int i = 0; i < 4; i++) {
            int a = i & 1, b = i >> 1;
            o[i] = tmax(tmax(k[b][a], k[b][a + 1]), tmax(k[b + 1][a], k[b + 1][a + 1]));
        }
        return lerpf(lerpf(o[0], o[1], fx), lerpf(o[2], o[3], fx), fz);
    }
    float above(float x, float z, float r, float h, float least) const { // h above the land around, and never into it
        float a = 0;
        for (int i = 0; i < 9; i++) a += roof(x + (i % 3 - 1) * r, z + (i / 3 - 1) * r) / 9;
        return tmax(a + h, roof(x, z) + least);
    }
};
static float rnd(int i, int k) { return (hash2(i, k, 9173) >> 8) * (1 / 16777216.0f); }
static float wrapIn(double x, float size) { return (float)(x - size * floor(x / size)); } // 0 to size

// The highest things on a tile, on a coarse grid.
static std::vector<float> roofOf(const TileData& d) {
    const int n = AirLand::CELLS, step = GN / n;
    const float up = d.hang ? -1.0f : 1.0f;
    if (d.h.empty()) return std::vector<float>();
    std::vector<float> a(n * n, -1e9f);
    for (int z = 0; z < GW; z++)
        for (int x = 0; x < GW; x++) {
            float& q = a[tmin(z / step, n - 1) * n + tmin(x / step, n - 1)];
            q = tmax(q, d.hang ? -d.h[z * GW + x] : tmax(d.h[z * GW + x], d.water));
        }
    for (const Part& p : d.parts) {
        if (p.bound > 90) continue;
        int x = (int)(p.p.x / TILE * n), z = (int)(p.p.z / TILE * n);
        if (x < 0 || z < 0 || x >= n || z >= n) continue;
        a[z * n + x] = tmax(a[z * n + x], p.p.y * up + p.bound * .8f);
    }
    return a;
}

// ---- what falls
struct Falling { // one box of them around the eye. Whatever leaves it on one side comes in on the other
    float box;
    int n;
};
static vec3 windOf(const SkyR& s) { return norm(V(3, 0, 1.7f)) * (s.v[SK_WIND] * 2.6f); }
static void addWeather(FrameDesc& f, const SkyR& s, const AirLand& land, const Layout* piece) { // piece: it only falls on that
    const int fall = (int)(s.v[SK_FALL] + .5f);
    const float much = s.v[SK_MUCH], t = f.time, px = f.view.ty * 2 / 900;
    const ViewDesc& v = f.view;
    if (f.surf.shape >= 0) return;
    const double cx = v.cam.x + f.walkX, cy = v.cam.y, cz = v.cam.z + f.walkZ;
    auto lum = [](vec3 c) { return c.x * .3f + c.y * .59f + c.z * .11f; };
    const float day = clampf(lum(f.pal[9]) + lum(f.pal[7]) * .45f + .12f, .16f, 1.15f);
    const float pale = clampf(tmax(day, lum(f.pal[0]) * 1.12f), 0, 1.15f); // snow and sand are never darker than the sky behind them
    const vec3 wind = windOf(s);
    if (fall && much > .005f) {
        static const Falling RAIN[3] = { { 22, 2200 }, { 60, 4200 }, { 140, 4600 } }, SNOW[3] = { { 14, 2400 }, { 40, 4600 }, { 100, 5200 } }, HAIL[3] = { { 18, 700 }, { 46, 1200 }, { 110, 1300 } }, SAND[3] = { { 20, 900 }, { 56, 1300 }, { 130, 1200 } },
                             ASH[3] = { { 16, 1300 }, { 44, 2600 }, { 100, 2600 } }, PETAL[3] = { { 16, 900 }, { 44, 2600 }, { 100, 3200 } }, FLY[3] = { { 30, 90 }, { 80, 260 }, { 160, 380 } };
        const Falling* q = fall == FALL_RAIN ? RAIN : fall == FALL_SNOW ? SNOW : fall == FALL_HAIL ? HAIL : fall == FALL_SAND ? SAND : fall == FALL_ASH || fall == FALL_EMBERS ? ASH : fall == FALL_FLIES ? FLY : PETAL;
        static const float DOWN[FALL_N] = { 0, 10.5f, 1.25f, 15, .25f, .7f, -1.1f, .8f, 1.3f, 0 }, BLOWN[FALL_N] = { 0, 1, 1, .8f, 4.2f, 1, 1, 1.1f, 1.2f, 0 };
        const bool streak = fall == FALL_RAIN || fall == FALL_HAIL || fall == FALL_SAND || (fall == FALL_SNOW && len(wind) > 9);
        const vec3 mid = piece ? V(piece->cx, 0, piece->cz) - V(v.cam.x, 0, v.cam.z) + V(0, land.ground(piece->cx, piece->cz) + land.up * piece->size * .32f - v.cam.y, 0) : V(0, 0, 0);
        const double px0 = cx + mid.x, py0 = cy + mid.y, pz0 = cz + mid.z; // the middle of the boxes
        for (int b = 0; b < (piece ? 1 : 3); b++) {
            const float B = piece ? piece->size : q[b].box, hide = b ? q[b - 1].box * .42f : 0; // what is nearer comes from the smaller box
            const int n = (int)((piece ? (q[1].n + q[2].n) * .8f : q[b].n) * much);
            for (int i = 0; i < n; i++) {
                const int id = i + b * 10000;
                const float own = .8f + .4f * rnd(id, 4);
                vec3 vel = V(wind.x * BLOWN[fall], -DOWN[fall] * own, wind.z * BLOWN[fall]) * 1.0f;
                double sx = rnd(id, 1) * B + vel.x * (double)t, sy = rnd(id, 2) * B + vel.y * (double)t, sz = rnd(id, 3) * B + vel.z * (double)t;
                const float ph = rnd(id, 5) * 6.28f;
                if (!streak) { // it sways
                    float w = fall == FALL_SNOW ? .5f : fall == FALL_EMBERS ? .9f : 1.1f;
                    sx += sinf(t * (.7f + rnd(id, 6)) + ph) * w, sz += cosf(t * (.6f + rnd(id, 7)) + ph * 2) * w;
                    if (fall == FALL_FLIES) sx += sinf(t * .23f + ph * 3) * 5, sz += sinf(t * .19f + ph * 5) * 5;
                }
                const vec3 in = V(wrapIn(sx - px0 + B * .5, B) - B * .5f, wrapIn(sy - py0 + B * .5, B) - B * .5f, wrapIn(sz - pz0 + B * .5, B) - B * .5f);
                vec3 rel = in + mid;
                if (piece && (piece->round ? in.x * in.x + in.z * in.z > B * B * .25f : false)) continue;
                if (piece && (rel.y + v.cam.y - land.ground(v.cam.x + rel.x, v.cam.z + rel.z)) * land.up < 0) continue;
                if (fall == FALL_FLIES) {
                    float gx = v.cam.x + rel.x, gz = v.cam.z + rel.z;
                    rel.y = land.ground(gx, gz) + land.up * (.5f + 2.6f * rnd(id, 2) + .5f * sinf(t * .8f + ph)) - v.cam.y;
                }
                const float L = len(rel);
                if (L < .5f || L < hide || (!piece && L > B * .5f) || !inView(v, rel, .6f)) continue;
                const float edge = (piece ? smooth(B * .5f, B * .3f, in.y) * .8f : smooth(B * .5f, B * .38f, L)) * (hide > 0 ? smooth(hide, hide * 1.25f, L) : streak ? smooth(.5f, 1.6f, L) : smooth(1.2f, 3.6f, L)), w = L * px;
                if (fall == FALL_RAIN) {
                    vec3 d = vel * (.030f + .0009f * L);
                    fxLine(f.fx, rel - d, rel + d, tmax(.004f, w * .62f), mix(f.pal[0], V(.85f, .90f, .96f), .55f) * tmin(1.0f, pale * 1.15f), .46f * edge);
                } else if (fall == FALL_HAIL) {
                    vec3 d = norm(vel) * (.05f + .004f * L);
                    fxLine(f.fx, rel - d, rel + d, tmax(.012f, w * .9f), V(.93f, .96f, 1) * pale, .85f * edge);
                } else if (fall == FALL_SAND) {
                    vec3 d = vel * .022f;
                    fxLine(f.fx, rel - d, rel + d, tmax(.004f, w * .6f), f.pal[0] * 1.16f, .5f * edge);
                } else if (streak) {
                    vec3 d = vel * .012f;
                    fxLine(f.fx, rel - d, rel + d, tmax(.012f, w * .9f), V(.96f, .98f, 1) * pale, .62f * edge);
                } else if (fall == FALL_SNOW || fall == FALL_ASH) {
                    float r = tmax((fall == FALL_SNOW ? .036f : .034f) * (.7f + .8f * rnd(id, 8)), w * 1.5f);
                    vec3 c = fall == FALL_SNOW ? V(.97f, .985f, 1) * pale : mix(V(.30f, .28f, .27f), V(.66f, .63f, .60f), rnd(id, 9)) * day;
                    fxQuad(f.fx, rel - v.r * r - v.u * r, rel + v.r * r - v.u * r, rel + v.r * r + v.u * r, rel - v.r * r + v.u * r, 0, c * edge, edge);
                } else if (fall == FALL_EMBERS) {
                    float hot = .45f + .55f * sinf(t * (3 + 4 * rnd(id, 6)) + ph);
                    fxDisc(f.fx, v, rel, tmax(.024f, w * 1.5f), V(1.5f, .55f, .14f) * (edge * (.35f + hot)));
                    fxDisc(f.fx, v, rel, tmax(.12f, w * 5), V(.34f, .09f, .02f) * (edge * (.3f + hot)));
                } else if (fall == FALL_FLIES) {
                    float on = powf(tmax(0.0f, sinf(t * (.9f + .5f * rnd(id, 6)) + ph)), 3);
                    fxDisc(f.fx, v, rel, tmax(.035f, w * 1.6f), V(1.1f, 1.25f, .35f) * (edge * on));
                    fxDisc(f.fx, v, rel, tmax(.30f, w * 8), V(.20f, .26f, .05f) * (edge * on));
                } else { // petals and leaves tumble
                    const bool leaf = fall == FALL_LEAVES;
                    float a = t * (1.2f + 2 * rnd(id, 6)) + ph, e = t * (.8f + 1.5f * rnd(id, 7)) + ph * 3, r = tmax(leaf ? .10f : .06f, w * 1.7f);
                    vec3 x = V(cosf(a), sinf(a) * .6f, sinf(a) * .8f), y = norm(cross(x, V(sinf(e), cosf(e), .4f)));
                    static const vec3 LEAF[4] = { { .80f, .36f, .12f }, { .86f, .60f, .16f }, { .62f, .22f, .12f }, { .60f, .46f, .18f } }, PET[3] = { { 1.0f, .78f, .85f }, { 1.0f, .90f, .93f }, { .96f, .64f, .75f } };
                    vec3 c = (leaf ? LEAF[id & 3] : PET[id % 3]) * (day * (.78f + .3f * fabsf(x.y + y.y)));
                    x = x * r, y = y * (r * (leaf ? .55f : .75f));
                    fxQuad(f.fx, rel - x, rel - y, rel + x, rel + y, 2, c * edge, edge); // on its corner, so that it is pointed
                }
            }
        }
        if (fall == FALL_SAND && !piece) // whole gusts of it
            for (int i = 0; i < (int)(46 * much); i++) {
                const float B = 260;
                double sx = rnd(i, 21) * B + wind.x * 2.6 * t, sz = rnd(i, 23) * B + wind.z * 2.6 * t;
                vec3 rel = V(wrapIn(sx - cx + B * .5, B) - B * .5f, 0, wrapIn(sz - cz + B * .5, B) - B * .5f);
                float gx = v.cam.x + rel.x, gz = v.cam.z + rel.z, r = 9 + 15 * rnd(i, 24), L = len(rel);
                rel.y = land.ground(gx, gz) + land.up * r * .35f - v.cam.y;
                float al = .13f * smooth(B * .5f, B * .3f, L) * smooth(12, 34, len(rel));
                if (al < .004f || !inView(v, rel, r)) continue;
                fxQuad(f.fx, rel - v.r * (r * 2.2f) - v.u * r, rel + v.r * (r * 2.2f) - v.u * r, rel + v.r * (r * 2.2f) + v.u * r, rel - v.r * (r * 2.2f) + v.u * r, 0, mix(f.pal[0], V(.86f, .66f, .42f) * day, .5f) * al, al);
            }
        if ((fall == FALL_RAIN || fall == FALL_HAIL) && !piece) // where it hits
            for (int i = 0; i < (int)(620 * much); i++) {
                const float B = 44, life = .32f, k = t / life + rnd(i, 31);
                const int turn = (int)floorf(k) & 0xffff, id = i + turn * 700;
                float e = k - floorf(k);
                vec3 rel = V(wrapIn(rnd(id, 32) * B - cx + B * .5, B) - B * .5f, 0, wrapIn(rnd(id, 33) * B - cz + B * .5, B) - B * .5f);
                rel.y = land.ground(v.cam.x + rel.x, v.cam.z + rel.z) + .03f - v.cam.y;
                float L = len(rel);
                if (L < 1 || L > B * .5f || land.up < 0 || !inView(v, rel, .3f)) continue;
                float r = .03f + .15f * e, al = .5f * (1 - e) * smooth(B * .5f, B * .3f, L);
                vec3 c = mix(f.pal[0], V(.9f, .94f, 1), .5f) * tmin(1.0f, day * 1.1f);
                fxQuad(f.fx, rel + V(-r, 0, -r), rel + V(r, 0, -r), rel + V(r, 0, r), rel + V(-r, 0, r), 3, c * al, al);
                float hop = .22f * e * (1 - e) * 4;
                fxLine(f.fx, rel, rel + V(0, hop * .55f + .01f, 0), tmax(.006f, L * px * .6f), c, al);
            }
    }
    // ---- a bolt, from the clouds to the ground
    const Strike k = strikeAt(t, s.v[SK_BOLT]);
    if (k.age < 0 || k.age > .55f || piece) return;
    const float go = (k.age < .14f ? 1.0f : k.age < .22f ? .25f : k.age < .32f ? .7f : .7f * (1 - (k.age - .32f) / .23f));
    const float yaw = k.slot == 8 ? .48f : rnd(k.slot, 41) * 6.283f, far_ = 260 + 420 * rnd(k.slot, 42);
    vec3 foot = V(v.cam.x + sinf(yaw) * far_, 0, v.cam.z - cosf(yaw) * far_);
    foot.y = land.ground(foot.x, foot.z);
    const float top = land.up > 0 ? f.cloudHigh + 45 : f.cloudLow - 45;
    std::function<void(vec3, vec3, float, int, int)> run = [&](vec3 a, vec3 b, float w, int depth, int seed) {
        const int n = depth ? 7 : 22;
        vec3 was = a, d = b - a, x = norm(cross(d, V(.3f, .2f, 1))), z = norm(cross(d, x));
        const float l = len(d);
        float ox = 0, oz = 0;
        for (int i = 1; i <= n; i++) {
            float e = i / (float)n;
            ox += (rnd(seed + i, 43) - .5f) * l * .085f, oz += (rnd(seed + i, 44) - .5f) * l * .085f;
            vec3 now = a + d * e + (x * ox + z * oz) * (depth ? 1 : 1 - e * e * e);
            vec3 p = was - v.cam, q = now - v.cam;
            float D = tmin(len(p), len(q));
            if (dot(p, v.f) > 1 && dot(q, v.f) > 1) {
                const float in = depth ? 1 : smooth(0, .28f, e); // it comes out of the cloud
                for (int j = 0; j < 3; j++) fxDisc(f.fx, v, p + (q - p) * (j / 3.0f), tmax(9 * w, D * px * 15 * w), V(.050f, .058f, .11f) * (go * in)); // the air around it glows
                vec3 core = norm(cross(q - p, (p + q) * .5f)) * tmax(.30f * w, D * px * 1.6f * w), past = (q - p) * .06f;
                fxQuad(f.fx, p - core - past, p + core - past, q + core + past, q - core + past, 1, V(1.5f, 1.55f, 2.0f) * (go * in), 0);
            }
            if (!depth && i > 4 && i < n - 3 && rnd(seed + i, 45) < .34f) {
                vec3 to = now + V((rnd(seed + i, 46) - .5f) * l * .55f, (b.y - now.y) * (.35f + .3f * rnd(seed + i, 47)), (rnd(seed + i, 48) - .5f) * l * .55f);
                run(now, to, w * .5f, 1, seed + i * 37);
            }
            was = now;
        }
    };
    run(V(foot.x + (rnd(k.slot, 49) - .5f) * 120, top, foot.z + (rnd(k.slot, 50) - .5f) * 120), foot, 1, 0, k.slot * 101 + 7);
}

// ---- who flies about
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
struct Flyer { // a model that knows where its propellers are
    int mesh = 0;
    float bound = 1, speed = 40, tall = 0;
    grow::Craft c;
    bool circles = false, heli = false, high = false;
};
static const std::vector<Flyer>& planesThere() { // grown the first time they are needed
    static std::vector<Flyer> all;
    if (!all.empty()) return all;
    struct Kind {
        const char* name;
        float speed;
        bool circles, high;
        u32 body, second; // other colors than the ready-made ones, or 0
    };
    static const Kind K[] = {
        { "airliner", 62, false, true, 0, 0 },          { "small plane", 34, true, false, 0, 0 },        { "helicopter", 26, false, false, 0, 0 },       { "biplane", 28, true, false, 0, 0 },
        { "propeller airliner", 50, false, true, 0, 0 }, { "glider", 20, true, false, 0, 0 },             { "airliner", 62, false, true, 0xf0ece4, 0xb8362c }, { "small plane", 34, false, false, 0xe8b428, 0x2c3c50 },
        { "business jet", 66, false, true, 0, 0 },      { "rescue helicopter", 28, false, false, 0, 0 }, { "seaplane", 32, false, false, 0, 0 },         { "triplane", 27, true, false, 0, 0 },
    };
    for (const Kind& k : K) {
        grow::Made q = grow::madeOf(*grow::preset(k.name));
        q.v[grow::AI_LEAVE] = 1;
        if (q.v[grow::AI_LONG] > 12) q.v[grow::AI_STAND] = grow::ST_NONE; // drawn in
        if (k.body) q.c[0] = grow::rgbOf(k.body), q.c[1] = grow::rgbOf(k.second);
        Flyer o;
        o.mesh = grow::meshOf(q);
        grow::Made same;
        if (!grow::parse(grow::nameOf(q), same)) same = q;
        grow::Mold m;
        m.keep = false;
        grow::craft(same, m, true, &o.c);
        o.bound = lib().m[o.mesh].reach;
        o.speed = k.speed;
        o.circles = k.circles;
        o.high = k.high;
        o.heli = q.v[grow::AI_ROTOR] > .5f;
        o.tall = q.v[grow::AI_HIGH];
        all.push_back(o);
    }
    return all;
}
static const std::vector<Flyer>& balloonsThere(bool night) {
    static std::vector<Flyer> all[2];
    std::vector<Flyer>& o = all[night];
    if (!o.empty()) return o;
    static const char* const K[] = { "hot air balloon", "zigzag balloon", "hot air balloon", "rainbow balloon", "spiral balloon", "hot air balloon", "zigzag balloon", "blimp", "hot air balloon", "spiral balloon", "glowing balloon", "hot air balloon" };
    int n = 0;
    for (const char* k : K) {
        grow::Made q = grow::madeOf(*grow::preset(k), 11 + 7 * n);
        const bool ship = !strcmp(k, "blimp");
        if (!ship) {
            q.v[grow::BA_LIT] = night;
            q.v[grow::BA_SIZE] *= .85f + .35f * rnd(n, 61);
            if (strcmp(k, "rainbow balloon")) q.v[grow::BA_ANY] = 1;
        }
        Flyer f;
        f.mesh = grow::meshOf(q);
        f.bound = lib().m[f.mesh].reach;
        f.heli = ship; // it goes where its nose points
        f.speed = ship ? 11.0f : 1;
        o.push_back(f);
        n++;
    }
    return o;
}
static const int POSES = 9;
static int birdThere(int kind, int pose, float& body) { // geese, gulls, crows, each with its wings in nine places. body: what to lift it by, so that only the wings go up and down
    static int m[3][POSES];
    static float low[3][POSES];
    if (!m[kind][pose]) {
        static const char* const K[3] = { "geese in a V", "gulls", "crows circling" };
        grow::Made q = grow::madeOf(*grow::preset(K[kind]));
        q.v[grow::BI_MANY] = 1;
        q.v[grow::BI_MESSY] = q.v[grow::BI_TALL] = q.v[grow::BI_OWN] = 0;
        q.v[grow::BI_AS] = 0;
        q.v[grow::BI_FLAP] = lerpf(-.8f, 1, pose / (float)(POSES - 1));
        m[kind][pose] = grow::meshOf(q);
        grow::Mold one;
        low[kind][pose] = grow::flock(q, one, true);
    }
    body = low[kind][pose];
    return m[kind][pose];
}
static void addTraffic(FrameDesc& f, const Scene& s, const AirLand& land, float reach, int lines) {
    const SkyR& k = s.sky;
    const int np = (int)(k.v[SK_PLANES] + .5f), nb = (int)(k.v[SK_BALLOONS] + .5f), nf = (int)(k.v[SK_BIRDS] + .5f);
    if (s.kind || !(np + nb + nf)) return;
    const ViewDesc& v = f.view;
    const bool bent = f.surf.shape >= 0, piece = s.lay.mode == LAY_PIECE;
    const float H = k.v[SK_FLYH], t = f.time, px = 2 * v.ty / lines, up = land.up, night = f.night;
    // where they are: a wide box around the eye on a flat land, all of a bent one, or above a set piece
    const float wideX = bent ? TILE * s.lay.wraps : tmax(1000.0f, tmin(f.haze, 1000.0f) * 1.8f); // farther than that the haze has them
    const double cx = v.cam.x + f.walkX, cz = v.cam.z + f.walkZ;
    auto put = [&](double x, double z, float& ox, float& oz) { // from the world to this frame
        if (bent) ox = wrapIn(x, wideX), oz = wrapIn(z, wideX);
        else ox = v.cam.x + wrapIn(x - cx + wideX * .5, wideX) - wideX * .5f, oz = v.cam.z + wrapIn(z - cz + wideX * .5, wideX) - wideX * .5f;
    };
    auto stand = [&](vec3 at, float yaw, float pitch, float roll) {
        Xf m = xfLook(at, yaw, pitch);
        vec3 x = m.x * cosf(roll) + m.y * sinf(roll);
        m.y = m.y * cosf(roll) - m.x * sinf(roll);
        m.x = x;
        return m;
    };
    auto draw = [&](int mesh, const Xf& m, float bound, vec3 tint, float seed) { // false: nothing of it to be seen
        vec3 rel = f.surf.point(m.t) - v.cam;
        float d = len(rel);
        if (d > reach + bound || bound < d * px * .8f || !inView(v, rel, bound * (bent ? 1.8f : 1.05f))) return false;
        Inst q = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { tint.x, tint.y, tint.z, 1 }, { MAT_MODEL, 1, 0, seed } };
        if (s.lay.block > 0) {
            float b = 1;
            const int in = vox::flying(mesh, bound, s.lay.block, b);
            if (in >= 0) mesh = in, q.misc[0] = MAT_VOX, q.misc[2] = 1 / b;
        }
        const MeshDef& g = lib().m[mesh];
        f.add(g.far_ >= 0 && d * px > tmax(bound * .012f, .004f) ? g.far_ : mesh, q);
        return true;
    };
    auto clear = [&](vec3 rel) { return expf(-powf(len(rel) / f.haze, 2.3f)); };
    auto light = [&](vec3 at, float r, vec3 col) {
        vec3 rel = f.surf.point(at) - v.cam;
        float d = len(rel);
        if (inView(v, rel, 2)) fxDisc(f.fx, v, rel, tmax(r, d * px * 2.2f), col * expf(-powf(d / f.haze * .7f, 2.3f)));
    };
    // ---- airplanes and helicopters
    if (np && !piece) {
        const std::vector<Flyer>& all = planesThere();
        for (int i = 0; i < np; i++) {
            const Flyer& p = all[i % all.size()];
            const float yaw0 = rnd(i, 81) * 6.283f, h = H * (p.high ? 1.35f + .9f * rnd(i, 84) : p.heli ? .55f + .4f * rnd(i, 84) : .75f + .6f * rnd(i, 84));
            float yaw = yaw0, roll = 0, x, z;
            vec3 dir = dirFrom(yaw0, 0);
            double sx = rnd(i, 82) * wideX, sz = rnd(i, 83) * wideX;
            if (p.circles) {
                float R = bent ? 70.0f : 130 + 90 * rnd(i, 85), a = t * p.speed / R + yaw0, way = i & 1 ? 1.0f : -1.0f;
                put(sx, sz, x, z);
                x += cosf(a * way) * R, z += sinf(a * way) * R;
                yaw = yawOf(V(-sinf(a * way) * way, 0, cosf(a * way) * way));
                roll = -way * atanf(p.speed * p.speed / (R * 9.8f));
            } else {
                put(sx + dir.x * p.speed * (double)t, sz + dir.z * p.speed * (double)t, x, z);
                roll = .04f * sinf(t * .5f + i);
            }
            const float y = up * (land.above(x, z, 110, h, 14) + 1.5f * sinf(t * .4f + i * 2));
            const Xf m = stand(V(x, y, z), yaw, p.heli ? -.07f : .02f + .012f * sinf(t * .7f + i), roll);
            if (!draw(p.mesh, m, p.bound, V(1, 1, 1), (float)i)) continue;
            const float d = len(f.surf.point(m.t) - v.cam);
            for (const grow::Spin& q : p.c.spin) { // too fast to see: a pale disc with something moving in it
                vec3 c = mul(m, q.c), ax = rot(m, q.axis), e = norm(cross(ax, fabsf(ax.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), g = cross(ax, e);
                const float cl = clear(f.surf.point(c) - v.cam), turn = t * (q.r > 2 ? 21.0f : 55.0f), dim = clampf(f.pal[9].y + .15f, .1f, .8f);
                if (d * px > q.r) continue;
                auto P = [&](vec3 w) { return f.surf.point(w) - v.cam; };
                const float al = (q.r > 2 ? .10f : .20f) * cl;
                for (int w = 0; w < 14; w++) {
                    vec3 a = e * cosf(w * 2 * PI / 14) + g * sinf(w * 2 * PI / 14), b = e * cosf((w + 1) * 2 * PI / 14) + g * sinf((w + 1) * 2 * PI / 14);
                    fxQuad(f.fx, P(c), P(c + a * q.r), P(c + b * q.r), P(c), 2, V(.55f, .56f, .58f) * (al * dim), al);
                }
                for (int w = 0; w < q.n; w++) {
                    float a = turn + w * 2 * PI / q.n;
                    vec3 o = e * cosf(a) + g * sinf(a), sd = cross(ax, o) * (q.chord * .55f);
                    const float bl = (q.r > 2 ? .85f : .40f) * cl;
                    fxQuad(f.fx, P(c + o * (q.r * .08f) - sd), P(c + o * q.r - sd), P(c + o * q.r + sd), P(c + o * (q.r * .08f) + sd), 2, V(.12f, .12f, .13f) * (bl * dim), bl);
                }
            }
            const float glow = .35f + .9f * night, beat = fmodf(t + i * .37f, 1.3f);
            light(mul(m, p.c.tip[0]), .16f, V(1.3f, .14f, .10f) * glow);
            light(mul(m, p.c.tip[1]), .16f, V(.12f, 1.2f, .35f) * glow);
            if (beat < .07f || (beat > .16f && beat < .22f)) light(mul(m, p.c.tail), .34f, V(1.5f, 1.5f, 1.6f) * (.6f + .6f * night));
            if (p.high && !p.c.spin.size() && !bent && f.cloudAmount < .95f) { // trails where it is cold
                for (int two = 0; two < 2; two++)
                    for (int j = 0; j < 12; j++) {
                        vec3 side = m.x * ((two ? 1.0f : -1.0f) * p.bound * .32f), a = m.t + side - dir * (24 + j * 17.0f) - v.cam, b = m.t + side - dir * (24 + (j + 1) * 17.0f) - v.cam;
                        if (tmax(dot(a, v.f), dot(b, v.f)) > 1) fxLine(f.fx, a, b, .5f + j * .16f, mix(f.pal[6], V(1, 1, 1), .4f), .30f * (1 - j / 12.0f) * clear(a));
                    }
            }
        }
    }
    // ---- balloons drift with the wind, all the same way, and rise and sink
    if (nb) {
        const bool dark = night > .35f;
        const std::vector<Flyer>& all = balloonsThere(dark);
        const vec3 w = norm(V(3, 0, 1.7f)) * (.5f + k.v[SK_WIND] * .9f);
        for (int i = 0; i < nb; i++) {
            const Flyer& p = all[i % all.size()];
            float x, z, yaw = rnd(i, 92) * 6.283f + t * .02f * (rnd(i, 93) - .5f), h = H * (.35f + 1.25f * rnd(i, 94)) + 5 * sinf(t * .05f + i * 2.4f);
            if (piece) {
                const float half = s.lay.size * .5f, a = i * grow::GOLD + t * .006f, r = half * .80f * sqrtf((i + .5f) / nb);
                x = s.lay.cx + cosf(a) * r, z = s.lay.cz + sinf(a) * r;
                if (p.heli && s.lay.size < 200) continue;
            } else {
                // spread evenly: a grid with everyone somewhere in their own field
                const int side = (int)ceilf(sqrtf((float)nb));
                double sx = (i % side + .15 + .7 * rnd(i, 95)) * wideX / side, sz = (i / side + .15 + .7 * rnd(i, 96)) * wideX / side;
                vec3 go = w;
                if (p.heli) {
                    yaw = rnd(i, 92) * 6.283f;
                    go = dirFrom(yaw, 0) * p.speed;
                }
                put(sx + go.x * (double)t, sz + go.z * (double)t, x, z);
            }
            Xf m = stand(V(x, up * land.above(x, z, 45, h + 8, 6) - (up < 0 ? p.bound * 1.6f : 0), z), yaw, 0, p.heli ? 0 : .025f * sinf(t * .35f + i));
            const float burn = dark && !p.heli ? .85f + .75f * smooth(.35f, .8f, sinf(t * .55f + i * 2.1f)) : 1; // the burner comes on now and then
            draw(p.mesh, m, p.bound, V(burn, burn, burn), (float)i);
        }
    }
    // ---- birds: geese on their way, gulls and crows where they like it
    for (int i = 0; i < nf; i++) {
        const int kind = i % 3, n = kind == 0 ? 9 + (int)(9 * rnd(i, 101)) : kind == 1 ? 6 + (int)(8 * rnd(i, 101)) : 9 + (int)(12 * rnd(i, 101));
        const float speed = kind == 0 ? 13.0f : kind == 1 ? 6.0f : 9.0f, span = kind == 0 ? 1.6f : kind == 1 ? 1.2f : .95f, near_ = bent ? wideX : 640; // so small that they only show close by
        const float yaw0 = rnd(i, 102) * 6.283f, h = tmin(H, 80.0f) * (kind == 0 ? .75f + .4f * rnd(i, 103) : .3f + .4f * rnd(i, 103));
        vec3 dir = dirFrom(yaw0, 0), side = V(-dir.z, 0, dir.x);
        double sx = rnd(i, 104) * near_, sz = rnd(i, 105) * near_;
        if (kind == 0) sx += dir.x * speed * (double)t, sz += dir.z * speed * (double)t;
        else sx += sinf(t * .05f + i) * 40, sz += cosf(t * .04f + i * 2) * 40;
        float x, z;
        if (piece) {
            const float half = s.lay.size * .32f;
            x = s.lay.cx + cosf(t * .1f + i * 2.4f) * half * .5f, z = s.lay.cz + sinf(t * .1f + i * 2.4f) * half * .5f;
            dir = V(-sinf(t * .1f + i * 2.4f), 0, cosf(t * .1f + i * 2.4f)), side = V(-dir.z, 0, dir.x);
        } else if (bent) put(sx, sz, x, z);
        else x = v.cam.x + wrapIn(sx - cx + near_ * .5, near_) - near_ * .5f, z = v.cam.z + wrapIn(sz - cz + near_ * .5, near_) - near_ * .5f;
        const float y0 = land.above(x, z, 60, h, 9);
        for (int j = 0; j < n; j++) {
            const int id = i * 64 + j;
            vec3 p = V(x, 0, z), to = dir;
            float roll = 0, dy = 0;
            if (kind == 0) {
                int a = (j + 1) / 2;
                p += side * ((j & 1 ? 1.0f : -1.0f) * a * span * 1.25f) - dir * (a * span * 1.5f) + V(sinf(t * .6f + j), 0, cosf(t * .5f + j * 2)) * .25f;
                dy = .4f * sinf(t * .5f + j * 1.7f);
            } else {
                float R = (kind == 1 ? 9 : 13) * (.45f + 1.1f * rnd(id, 106)), way = kind == 1 && j & 1 ? -1.0f : 1.0f, a = way * (t * speed / R * (.85f + .3f * rnd(id, 107)) + rnd(id, 108) * 6.283f);
                p += V(cosf(a), 0, sinf(a)) * R;
                to = V(-sinf(a), 0, cosf(a)) * way;
                roll = -way * .38f;
                dy = (rnd(id, 109) - .5f) * (kind == 1 ? 9 : 13) + 1.5f * sinf(t * .4f + id);
            }
            p.y = up * (y0 + dy);
            const float rate = kind == 0 ? 17.0f : kind == 1 ? 12.0f : 19.0f, beat = sinf(t * rate + id * 1.9f), glide = kind == 0 ? 1 : smooth(-.3f, .3f, sinf(t * .8f + id * 2.7f)); // they rest on their wings now and then
            const int pose = tmax(0, tmin(POSES - 1, (int)((lerpf(.12f, beat * .85f, glide) + .8f) / 1.8f * (POSES - 1) + .5f)));
            float body = 0;
            const int mesh = birdThere(kind, pose, body);
            Xf m = stand(p, yawOf(to), 0, roll);
            m.t += m.y * body;
            draw(mesh, m, span * .8f, V(1, 1, 1), (float)j);
        }
    }
}

// All of it, into a frame that already has its land. at(x, z) gives the tile that many tiles away from the one the eye is in, or 0.
static void addAir(FrameDesc& f, const Scene& s, float reach, int lines, const std::function<const Live*(int, int)>& at) {
    const SkyR& k = s.sky;
    if (s.kind || k.v[SK_FALL] + k.v[SK_BOLT] + k.v[SK_PLANES] + k.v[SK_BALLOONS] + k.v[SK_BIRDS] < .005f) return;
    AirLand land;
    land.up = s.hang() ? -1.0f : 1.0f;
    land.base = f.base;
    if (s.lay.mode == LAY_ENDLESS) {
        for (int j = -2; j <= 2; j++)
            for (int i = -2; i <= 2; i++) land.t[j + AirLand::R][i + AirLand::R] = at(i, j);
    } else
        land.one = at(0, 0);
    if (f.cave[1][0] < .5f && f.sea[0][3] < 1.5f) addWeather(f, k, land, s.lay.mode == LAY_PIECE ? &s.lay : 0); // neither in a cave nor under water: see addDeep, which comes first
    addTraffic(f, s, land, reach, lines);
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
