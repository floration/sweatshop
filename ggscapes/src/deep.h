// deep.h - inside a cave and under water: what gives light there, who lives there, and what the shaders have to know (shaders/deep.glsl).
// Like everything in air.h, whoever swims or flies is where the time says.
#pragma once

#pragma optimize("st", off) // once for a model or a tile: small rather than fast
#pragma optimize("gs", on)
// ---- light from things that glow
struct GlowIn { // of one model
    vec3 at = { 0, 0, 0 }, col = { 0, 0, 0 };
    float area = 0;
    u32 gen = ~0u;
};
static const GlowIn& glowIn(int mesh) {
    static std::vector<GlowIn> all;
    if (all.size() <= (size_t)mesh) all.resize(mesh + 256);
    GlowIn& g = all[mesh];
    if (g.gen == lib().m[mesh].gen) return g;
    g = GlowIn();
    g.gen = lib().m[mesh].gen;
    const grow::Verts v = grow::vertsOf(mesh);
    for (u32 i = 0; i + 2 < v.n; i += 3) {
        const Vtx* t = v.p + i;
        if (t->n[3] < 64) continue;
        const vec3 a = V(t[0].p[0], t[0].p[1], t[0].p[2]), b = V(t[1].p[0], t[1].p[1], t[1].p[2]), c = V(t[2].p[0], t[2].p[1], t[2].p[2]);
        const float s = len(cross(b - a, c - a)) * .5f;
        g.area += s;
        g.at += (a + b + c) * (s / 3);
        g.col += V(t->c[0], t->c[1], t->c[2]) * (s / 255);
    }
    if (g.area > 1e-7f) g.at = g.at * (1 / g.area), g.col = g.col * (1 / g.area);
    return g;
}
static Glim glimOf(vec3 p, vec3 c, float area) {
    const float s = sqrtf(area), most = tmax(.05f, tmax(c.x, tmax(c.y, c.z)));
    const float grey = (c.x + c.y + c.z) / 3;
    Glim g = { p, mix(c, V(grey, grey, grey), .30f) * (clampf(.18f + .60f * s, .18f, 1.5f) / most), clampf(4 + 8 * s, 4, 28) };
    return g;
}
static float motionOf(int mesh, float scale) {
    static std::vector<std::pair<u32, float>> all;
    if (all.size() <= (size_t)mesh) all.resize(mesh + 256, std::make_pair(~0u, 0.0f));
    auto& k = all[mesh];
    const MeshDef& d = lib().m[mesh];
    if (k.first == d.gen) return k.second;
    k.first = d.gen;
    k.second = 0;
    grow::Made q;
    int code = 0;
    if (d.grown && grow::parse(d.name, q)) code = grow::moves(q);
    if (code) {
        const grow::Verts v = grow::vertsOf(mesh);
        float L = 0;
        for (u32 i = 0; i < v.n; i++) L = tmax(L, code <= 3 || code == 7 ? v.p[i].p[1] : 2 * fabsf(v.p[i].p[code == 5 ? 0 : 2]));
        k.second = code * 1000.0f + clampf(L * scale, .01f, 990);
    }
    return k.second;
}

static int stoneOf(int mesh) { // 1: a piece of the rock around it, 2: dripstone. mesh.frag then goes on with the rock over it
    static std::vector<std::pair<u32, int>> all;
    if (all.size() <= (size_t)mesh) all.resize(mesh + 256, std::make_pair(~0u, 0));
    auto& k = all[mesh];
    const MeshDef& d = lib().m[mesh];
    if (k.first == d.gen) return k.second;
    k.first = d.gen;
    k.second = 0;
    grow::Made q;
    if (d.grown && grow::parse(d.name, q)) k.second = grow::stone(q), k.second |= k.second && q.kind == grow::K_NOOK ? 4 : 0; // 4: small, and all of it rock
    return k.second;
}

// The color a stone has to be dyed with to look like a piece of what it lies on. st: what stoneOf says
static vec3 likeGround(const TileData& d, const Part& p, int st) {
    static std::vector<std::pair<u32, vec3>> all; // what color each model is by itself
    if (all.size() <= (size_t)p.mesh) all.resize(p.mesh + 256, std::make_pair(~0u, V(0, 0, 0)));
    auto& k = all[p.mesh];
    if (k.first != lib().m[p.mesh].gen) {
        k.first = lib().m[p.mesh].gen;
        const grow::Verts v = grow::vertsOf(p.mesh);
        vec3 sum = V(0, 0, 0);
        float n = 0;
        for (u32 i = 0; i < v.n; i += 3) {
            const vec3 c = V(v.p[i].c[0], v.p[i].c[1], v.p[i].c[2]) * (1 / 255.0f);
            if (c.x + c.y + c.z > .45f || !n) sum += c, n++;
        }
        k.second = sum * (1 / tmax(n, 1.0f));
    }
    if (glowIn(p.mesh).area > 1e-5f || d.gpu.empty()) return p.tint;
    const int i = tmin(GN, tmax(0, (int)(p.p.z / GCELL + .5f))) * GW + tmin(GN, tmax(0, (int)(p.p.x / GCELL + .5f)));
    const bool up = !d.roofGpu.empty() && d.roofGpu[i].h - p.p.y < p.p.y - d.gpu[i].h;
    const u32 g = up ? d.roofGpu[i].color : d.gpu[i].color;
    if (g >> 24 < 128) return p.tint;
    const float luck = .92f + .16f * (p.seed * .618f - floorf(p.seed * .618f)), much = st & 4 ? .85f : .5f;
    auto f = [&](u32 ground, float own, float was) { return lerpf(was, clampf((ground & 255) / 255.0f / tmax(own, .05f), .15f, 1.8f) * luck, much); };
    return V(f(g, k.second.x, p.tint.x), f(g >> 8, k.second.y, p.tint.y), f(g >> 16, k.second.z, p.tint.z));
}
static const Painting& paintingOf(int mesh) {
    static std::deque<Painting> all;
    while (all.size() <= (size_t)mesh) all.emplace_back();
    Painting& k = all[mesh];
    const MeshDef& d = lib().m[mesh];
    if (k.gen == d.gen) return k;
    k.gen = d.gen;
    k.is = d.grown && grow::parse(d.name, k.q) && k.q.kind == grow::K_NOOK && (int)k.q.v[grow::NO_WHAT] == grow::NK_HANDS;
    if (!k.is) return k;
    const grow::Verts v = grow::vertsOf(mesh);
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (u32 i = 0; i < v.n; i++) lo = V(tmin(lo.x, v.p[i].p[0]), tmin(lo.y, v.p[i].p[1]), tmin(lo.z, v.p[i].p[2])), hi = V(tmax(hi.x, v.p[i].p[0]), tmax(hi.y, v.p[i].p[1]), tmax(hi.z, v.p[i].p[2]));
    k.mid = V((lo.x + hi.x) * .5f, (lo.y + hi.y) * .5f, hi.z);
    k.size = tmax(.01f, hi.x - lo.x);
    return k;
}
static bool onRock(const TileData& d, const Part& p) { // there is ground right behind that painting and none in front: then only the paint is drawn, on the ground itself
    const Painting& k = paintingOf(p.mesh);
    if (!k.is || d.h.empty()) return false;
    const Xf m = partXf(p);
    const vec3 c = mul(m, k.mid), o = norm(m.z);
    const float R = k.size * len(m.x) * .5f;
    if (o.y > .8f) return fabsf(d.ground(c.x, c.z) - c.y) < R;
    const vec3 b = c - o * R, a = c + o * R;
    return d.ground(b.x, b.z) > b.y && d.ground(a.x, a.z) < a.y;
}

// ---- where they live
static const char* const WHO[LI_N][3] = { { "silver fish", 0, 0 }, { "clownfish", "blue tang", "butterflyfish" }, { "tuna", 0, 0 }, { "reef shark", "reef shark", "hammerhead shark" }, { "manta ray", 0, 0 }, { "sea turtle", 0, 0 }, { "humpback whale", 0, 0 },
                                          { "moon jellyfish", "moon jellyfish", "lion's mane jellyfish" }, { "squid", 0, 0 }, { "bat", 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
static const struct Habit {
    int least, most;          // how many go together
    float R, room, speed, spread; // how wide they circle, how much room they need, m/s, how far apart they keep
} HABITS[LI_N] = { { 36, 70, 14, 3, 1.5f, 1.5f }, { 4, 9, 4, 1.6f, .5f, .9f }, { 7, 14, 34, 6, 5, 3.4f }, { 1, 2, 26, 3, 1.7f, 9 }, { 1, 2, 30, 5, 1.5f, 9 }, { 1, 1, 18, 2.5f, .8f, 1 }, { 1, 1, 60, 16, 2.4f, 1 },
                   { 5, 12, 6, 4, .12f, 4 }, { 3, 7, 10, 3, 1.1f, 1.6f }, { 9, 18, 13, 4, 7, 2.2f }, { 24, 40, 9, 1.5f, .4f, 6 }, { 1, 1, 0, 2, 1, 0 }, { 1, 1, 0, 2, 1, 0 }, { 1, 1, 0, 2, 1, 0 } };
static void settle(Live& l) { // looks for a place for everyone: a circle with nothing in the way
    const TileData& d = *l.d;
    l.homes.clear();
    auto space = [&](float x, float z, bool wet, float& lo, float& hi) {
        x -= TILE * floorf(x / TILE), z -= TILE * floorf(z / TILE);
        lo = d.ground(x, z);
        hi = d.roof.empty() ? NO_ROOF : tmin(d.roofAt(x, z), NO_ROOF);
        if (wet) hi = d.see > 0 ? tmin(hi, d.water) : lo - 1;
        else if (d.water > NO_WATER * .5f) lo = tmax(lo, d.water);
        if (!wet) hi = tmin(hi, lo + 40);
    };
    for (size_t i = 0; i < d.life.size(); i++) {
        const Life& a = d.life[i];
        const Habit& h = HABITS[a.kind];
        const bool wet = a.kind != LI_BATS && a.kind != LI_DRIPS && (a.kind != LI_GLOW && a.kind != LI_SPECKS || d.see > 0);
        if (a.kind == LI_SPECKS) continue; // around the eye, not at home anywhere
        const int groups = (int)a.many * (a.kind == LI_DRIPS || a.kind == LI_REEF ? 4 : a.kind == LI_SHOAL || a.kind == LI_JELLY ? 3 : a.kind == LI_WHALE || a.kind == LI_BATS ? 1 : 2); // small ones are only seen from close by
        for (int k = 0; k < groups; k++)
            for (int go = 0; go < 14; go++) {
                const u32 q = hash2(a.seed + k * 31, go, 811 + a.kind);
                const float x = (q & 4095) / 4095.0f * (TILE - 8) + 4, z = (q >> 12 & 4095) / 4095.0f * (TILE - 8) + 4, luck = (q >> 24) / 255.0f;
                const float* f = &a.f[(size_t)(z / TILE * (AirMask::N - 1)) * AirMask::N + (size_t)(x / TILE * (AirMask::N - 1))];
                if (*f < .5f) continue;
                float R = h.R * (.7f + .6f * luck) * sqrtf(tmax(.3f, a.size)), lo = 0, hi = 0;
                const float room = h.room * tmax(.4f, a.size);
                bool ok = false;
                for (int less = 0; less < 5 && !ok; less++, R *= .62f) {
                    space(x, z, wet, lo, hi);
                    const int rings = R > 0 ? 24 : 0;
                    for (int c = 0; c < rings; c++) {
                        float o, u;
                        const float r = R * (c & 1 ? 1.15f : .6f);
                        space(x + cosf(c * PI / 12) * r, z + sinf(c * PI / 12) * r, wet, o, u);
                        lo = tmax(lo, o), hi = tmin(hi, u);
                    }
                    ok = hi - lo > room;
                    if (ok) break;
                }
                if (!ok) continue;
                Home m = { (int)i, h.least + (int)((h.most - h.least) * luck + .5f), x, z, R, lo, hi, luck * 40 + k };
                l.homes.push_back(m);
                break;
            }
    }
}
static void deepReady(Live& l) {
    const TileData& d = *l.see;
    l.glims.clear();
    l.info.clear();
    l.homes.clear();
    l.lit = -1;
    l.roofHi = -1e9f;
    if (d.h.empty()) return;
    for (size_t i = 0; i < d.roof.size(); i++) l.roofHi = tmax(l.roofHi, tmin(d.roofGpu[i].h, 5e3f));
    if (!d.life.empty()) settle(l);
    if (d.roof.empty() && d.see <= 0) return;
    l.info.assign((size_t)GW * GW * 3, 0);
    for (const Part& p : d.parts) {
        if (p.bound <= 0) continue;
        if (p.mat == MAT_NEON) {
            l.glims.push_back(glimOf(p.p, p.tint, .8f));
            continue;
        }
        const GlowIn& g = glowIn(p.mesh);
        if (g.area < 1e-5f) continue;
        const Xf m = partXf(p);
        l.glims.push_back(glimOf(mul(m, g.at), V(g.col.x * p.tint.x, g.col.y * p.tint.y, g.col.z * p.tint.z), g.area * len(m.x) * len(m.y)));
    }
    for (vec3 q : d.lamps) l.glims.push_back(glimOf(q, V(1, .72f, .38f), 1.2f));
    if (d.glow)
        for (int z = 0; z < 64; z++) // lava
            for (int x = 0; x < 64; x++) {
                const vec3 p = V(x * 8 + 4.0f, d.water, z * 8 + 4.0f);
                if (d.ground(p.x, p.z) > d.water) continue;
                Glim g = { p, d.waterCol * .42f, 17 };
                l.glims.push_back(g);
            }
}
#pragma optimize("", on)
template <class F> static long long litKey(F at) { // which tiles the light of one comes from
    unsigned long long key = 1;
    for (int z = -1; z <= 1; z++)
        for (int x = -1; x <= 1; x++) {
            const Live* o = at(x, z);
            key = key * 1000003 + (o ? o->serial + 17 : 0);
        }
    return (long long)(key & 0x7fffffffffffffff);
}
// The light of a tile and its neighbors (at gives the one so many tiles further, or 0) into what the shaders read. True: it is new
static bool relight(Live& l, const std::function<const Live*(int, int)>& at) {
    if (l.info.empty()) return false;
    const long long key = litKey(at);
    if (key == l.lit) return false;
    l.lit = key;
    const TileData& d = *l.see;
    std::vector<vec3> sum(GW * GW, V(0, 0, 0));
    for (int z = -1; z <= 1; z++)
        for (int x = -1; x <= 1; x++) {
            const Live* o = at(x, z);
            if (!o) continue;
            for (const Glim& g : o->glims) {
                const float px = g.p.x + x * TILE, pz = g.p.z + z * TILE;
                if (px < -g.r || pz < -g.r || px > TILE + g.r || pz > TILE + g.r) continue;
                const int x0 = tmax(0, (int)ceilf((px - g.r) / GCELL)), x1 = tmin(GN, (int)floorf((px + g.r) / GCELL)), z0 = tmax(0, (int)ceilf((pz - g.r) / GCELL)), z1 = tmin(GN, (int)floorf((pz + g.r) / GCELL));
                for (int b = z0; b <= z1; b++)
                    for (int a = x0; a <= x1; a++) {
                        const float dx = a * GCELL - px, dz = b * GCELL - pz, k = 1 - (dx * dx + dz * dz) / (g.r * g.r);
                        if (k > 0) sum[b * GW + a] += g.c * (k * k);
                    }
            }
        }
    const bool roofed = !d.roof.empty();
    for (int i = 0; i < GW * GW; i++) {
        vec3 c = sum[i];
        const float top = tmax(c.x, tmax(c.y, c.z));
        if (top > .7f) c = c * ((.7f + (1 - expf(-(top - .7f) * .5f)) * .9f) / top); // where many of them stand together it does not burn out
        const float m = clampf(tmax(c.x, tmax(c.y, c.z)) / 8, 1 / 255.0f, 1), a = ceilf(m * 255) / 255;
        float h = roofed ? d.roof[i] : NO_ROOF;
        u32* o = &l.info[i * 3];
        memcpy(o, &h, 4);
        o[1] = packCol(c * (1 / (a * 8)), a);
        o[2] = roofed ? packUn(d.hole[i], d.open[i]) : packUn(1, 1);
    }
    return true;
}

// ---- one frame
static void addLife(FrameDesc& f, const Scene& s, const Live& l, float ox, float oz, float reach, float px) {
    const ViewDesc& v = f.view;
    const TileData& d = *l.d;
    const Cut cut = cutOf(s.lay);
    const float t = f.time, clearTo = f.sea[0][3] > 1.5f ? d.see * 2.2f : 1e5f;
    auto stand = [&](vec3 at, vec3 to, float roll, float size) { // looking along to
        const vec3 z = norm(to), x0 = norm(cross(V(0, 1, 0), z)), y0 = cross(z, x0), x = x0 * cosf(roll) + y0 * sinf(roll), y = y0 * cosf(roll) - x0 * sinf(roll);
        Xf m = { x * size, y * size, z * size, at };
        return m;
    };
    static std::map<std::string, std::pair<int, float>> made; // the mesh, and how it moves
    auto meshBy = [&](const char* name) {
        auto it = made.find(name);
        if (it != made.end()) return it->second;
        const grow::Preset* p = grow::preset(name);
        if (!p) return made[name] = std::make_pair(-1, 0.0f);
        const int m = grow::meshOf(grow::madeOf(*p));
        return made[name] = std::make_pair(m, motionOf(m, 1));
    };
    auto draw = [&](const std::pair<int, float>& k, Xf m, vec3 tint, float size, float seed) {
        const vec3 rel = f.surf.point(m.t) - v.cam;
        const float D = len(rel), bound = lib().m[k.first].reach * size;
        if (D > tmin(reach, clearTo) + bound || bound < D * px * .8f || !inView(v, rel, bound * 1.1f)) return;
        int mesh = k.first;
        Inst q = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { tint.x, tint.y, tint.z, 1 }, { MAT_MODEL, tmax(k.second, 1000.0f), 0, seed } };
        if (s.lay.block > 0) {
            float b = 1;
            const int in = vox::flying(mesh, bound, s.lay.block, b);
            if (in >= 0) mesh = in, q.misc[0] = MAT_VOX, q.misc[2] = 1 / b;
        }
        const MeshDef& g = lib().m[mesh];
        f.add(g.far_ >= 0 && D * px > tmax(bound * .012f, .004f) ? g.far_ : mesh, q);
    };
    for (size_t hi = 0; hi < l.homes.size(); hi++) {
        const Home& h = l.homes[hi];
        const Life& a = d.life[h.life];
        const Habit& hb = HABITS[a.kind];
        const vec3 mid = V(h.x + ox, lerpf(h.lo, h.hi, a.high), h.z + oz);
        if (cut.on && !cut.has(h.x, h.z, h.R * 1.2f + 1)) continue;
        const float away = len(f.surf.point(mid) - v.cam), wide = h.R * 1.3f + hb.spread * 3 + 8;
        if (away > tmin(reach, clearTo) + wide) continue;
        if (a.kind == LI_BUBBLES) { // a string of them, up to the top
            const float H = h.hi - h.lo, up = 1.1f;
            const int n = tmin(70, (int)(H * 2.2f) + 4);
            for (int i = 0; i < n; i++) {
                const float k = fmodf(t * up * (.8f + .4f * rnd(i, 3)) / H + rnd(i + (int)hi * 77, 1), 1.0f), burst = smooth(-.2f, .5f, sinf(t * .4f + h.ph + k * -6));
                const float r = (.03f + .09f * rnd(i, 2)) * a.size * (.5f + .8f * k) * burst;
                const vec3 p = V(h.x + ox + sinf(k * 13 + i) * (.15f + .7f * k), h.lo + k * H, h.z + oz + cosf(k * 11 + i * 2) * (.15f + .7f * k)), rel = f.surf.point(p) - v.cam;
                const float D = len(rel), al = .8f * expf(-D / tmax(4.0f, d.see) * 1.5f);
                if (al < .02f || r < .004f || D * px * .6f > r || !inView(v, rel, r)) continue;
                const float light = clampf(f.sea[1][3], .12f, 1) * expf(-(d.water - p.y) / d.deepDark * 2);
                const vec3 c = (a.c * .5f + V(.4f, .5f, .5f)) * (light * al);
                fxQuad(f.fx, rel - v.r * r - v.u * r, rel + v.r * r - v.u * r, rel + v.r * r + v.u * r, rel - v.r * r + v.u * r, 3, c, al * .35f);
                fxDisc(f.fx, v, rel + (v.u - v.r) * (r * .35f), r * .28f, c * .8f);
            }
            continue;
        }
        if (a.kind == LI_DRIPS) { // it falls, and leaves a ring
            const float H = h.hi - h.lo, fall = sqrtf(2 * H / 9.8f), every = fall + 1.2f + 3 * rnd((int)hi, 5), k = fmodf(t + h.ph * 3, every);
            if (away > 60) continue;
            const float light = .35f + .5f * clampf(f.pal[9].y, 0, 1) * f.cave[0][1];
            if (k < fall) {
                const vec3 p = V(mid.x, h.hi - 4.9f * k * k, mid.z) - v.cam;
                if (inView(v, p, .3f)) fxLine(f.fx, p, p + V(0, .05f + k * .22f, 0), tmax(.010f, len(p) * px * .7f), V(.72f, .82f, .86f) * light, .7f);
            } else if (k < fall + .7f) {
                const float e = (k - fall) / .7f, r = (.05f + .5f * e) * a.size, al = .45f * (1 - e);
                const vec3 p = V(mid.x, h.lo + .04f, mid.z) - v.cam;
                if (inView(v, p, r)) fxQuad(f.fx, p + V(-r, 0, -r), p + V(r, 0, -r), p + V(r, 0, r), p + V(-r, 0, r), 3, V(.7f, .8f, .84f) * (al * light), al);
            }
            continue;
        }
        if (a.kind == LI_GLOW) {
            if (away > 150) continue;
            const float span = clampf(h.hi - h.lo - 1.6f, 0, 8), half = span * .5f + .8f, my = h.hi - h.lo > 2 * half ? clampf(mid.y, h.lo + half, h.hi - half) : (h.lo + h.hi) * .5f;
            for (int i = 0; i < h.n; i++) {
                const int id = i + (int)hi * 64;
                const float ph = rnd(id, 6) * 6.28f, w = .25f + .5f * rnd(id, 7);
                const vec3 p = V(mid.x + (rnd(id, 1) - .5f) * h.R * 2 + sinf(t * w * a.speed + ph) * 1.6f, my + (rnd(id, 2) - .5f) * span + .5f * sinf(t * w * .7f * a.speed + ph * 2), mid.z + (rnd(id, 3) - .5f) * h.R * 2 + cosf(t * w * .8f * a.speed + ph) * 1.6f), rel = f.surf.point(p) - v.cam;
                const float D = len(rel), on = (.25f + .75f * powf(.5f + .5f * sinf(t * (.6f + rnd(id, 8)) + ph), 2)) * expf(-D / clearTo * 2);
                if (D < .4f || !inView(v, rel, .5f)) continue;
                fxDisc(f.fx, v, rel, tmax(.030f * a.size, D * px * 1.3f), a.c * (1.3f * on));
                fxDisc(f.fx, v, rel, tmax(.26f * a.size, D * px * 6), a.c * (.16f * on));
            }
            continue;
        }
        // whoever has a body: each on the way of the one in front
        const int which = (int)(hash2((int)hi, a.seed, 5) % 3);
        const std::pair<int, float> k = meshBy(WHO[a.kind][which] ? WHO[a.kind][which] : WHO[a.kind][0]);
        if (k.first < 0) continue;
        const bool jelly = a.kind == LI_JELLY, bats = a.kind == LI_BATS;
        const float speed = hb.speed * a.speed, way = hi & 1 ? 1.0f : -1.0f, band = (h.hi - h.lo) * .5f - hb.room * .3f * a.size;
        const vec3 c = V(h.x + ox, 0, h.z + oz);
        auto on = [&](float turn) { // a circle that is not quite one
            const float r = h.R * (.82f + .16f * sinf(turn * 2 + h.ph) + .10f * sinf(turn * 3 + h.ph * 2));
            return c + V(cosf(turn * way) * r, 0, sinf(turn * way) * r);
        };
        for (int i = 0; i < h.n; i++) {
            const int id = i + (int)hi * 128;
            const float g0 = rnd(id, 11) - .5f, g1 = rnd(id, 12) - .5f, g2 = rnd(id, 13) - .5f, size = a.size * (.8f + .4f * rnd(id, 14));
            const vec3 tint = a.c * (.88f + .24f * rnd(id, 15));
            if (jelly) {
                const float w = .09f * a.speed, y = mid.y + g1 * band * 1.6f + sinf(t * w * 3 + g0 * 30) * band * .25f;
                const vec3 p = V(c.x + g0 * h.R * 2 + sinf(t * w + g2 * 9) * 1.5f, clampf(y, h.lo + .6f * size, h.hi - 1.2f * size), c.z + g2 * h.R * 2 + cosf(t * w * .8f + g0 * 9) * 1.5f);
                draw(k, stand(p, V(sinf(g0 * 20), .10f * sinf(t * .3f + g1 * 20), cosf(g0 * 20)), .12f * sinf(t * .4f + g2 * 20), size), tint, size, (float)id);
                continue;
            }
            const float len_ = hb.spread * powf((float)h.n, .34f) * sqrtf(a.size) * 1.1f, lag = g0 * len_ * 2.4f / tmax(h.R, 1.0f), hurry = bats ? .12f * sinf(t * 1.7f + id) : .04f * sinf(t * .5f + id * 1.3f);
            const float turn = t * speed / tmax(h.R, 1.0f) + h.ph + lag + hurry;
            vec3 p = on(turn);
            const vec3 to = norm(on(turn + .02f) - p), side = V(-to.z, 0, to.x);
            const float wob = bats ? .9f * sinf(t * 2.3f + id * 2) : .22f * sinf(t * .8f + id * 2);
            p += side * ((g1 * len_ + wob * .6f) * tmin(1.0f, h.R * .12f));
            const float y0 = lerpf(-.8f, .8f, a.high) * band + g2 * tmin(len_ * .8f, band * 1.4f) + sinf(turn * 1.5f + h.ph) * band * .25f + wob * .5f, dy = cosf(turn * 1.5f + h.ph) * .10f + (bats ? .25f * cosf(t * 2.3f + id * 2) : 0);
            p.y = (h.lo + h.hi) * .5f + clampf(y0, -band, band);
            draw(k, stand(p, to + V(0, dy, 0), (bats ? .5f : a.kind == LI_MANTA ? .22f : .08f) * way, size), tint, size, (float)id);
        }
    }
}
// Everything a cave and clear water add to a frame that already has its land.
static void addDeep(FrameDesc& f, const Scene& s, float reach, int lines, const std::function<const Live*(int, int)>& at) {
    const Live* here = s.kind ? 0 : at(0, 0);
    if (!here || here->d->h.empty() || here->d->hang) return;
    const TileData& d = *here->see;
    const ViewDesc& v = f.view;
    const bool bent = f.surf.shape >= 0, endless = s.lay.mode == LAY_ENDLESS, piece = s.lay.mode == LAY_PIECE;
    const Cut cut = cutOf(s.lay);
    const float wx = v.cam.x - TILE * floorf(v.cam.x / TILE), wz = v.cam.z - TILE * floorf(v.cam.z / TILE), px = 2 * v.ty / lines;
    auto lum = [](vec3 c) { return c.x * .3f + c.y * .59f + c.z * .11f; };
    const bool in = !bent && (!piece || cut.has(v.cam.x, v.cam.z, 0));
    bool inside = false, under = false;
    if (!here->info.empty() && here->lit >= 0) {
        f.cave[0][0] = endless ? 2.0f : 1.0f;
        for (float& x : f.slots) x = -1;
        if (endless) {
            for (int z = -2; z <= 2; z++)
                for (int x = -2; x <= 2; x++)
                    if (const Live* o = at(x, z))
                        if (o->lit >= 0 && o->slot >= 0) f.slots[(z + 2) * 5 + x + 2] = (float)o->slot;
        } else f.slots[0] = (float)here->slot;
        f.cave[0][1] = lerpf(.55f, .02f, clampf(d.dark, 0, 1));
        f.cave[0][3] = d.mist;
        f.cave[1][1] = d.damp;
        const float k[2][4] = { { d.rock, d.rough, d.veins, d.moss }, { d.veinCol.x, d.veinCol.y, d.veinCol.z, d.veinGlow } };
        if (!d.roof.empty()) memcpy(f.rock, k, sizeof k);
        if (in && !d.roof.empty()) {
            const int i = (int)(wz / GCELL) * GW + (int)(wx / GCELL);
            inside = v.cam.y < d.roof[i] + .5f && v.cam.y > d.ground(wx, wz) - 1;
            f.cave[1][0] = inside;
            f.cave[1][2] = inside ? d.open[i] : 1;
        }
        f.cave[0][2] = d.lamp;
        if (!inside && !d.roof.empty()) { // looked at from outside, with its roof off: light enough to see what is in there
            f.cave[0][1] = tmax(f.cave[0][1], .85f);
            for (int i = 8; i < 10; i++) f.pal[i] = f.pal[i] + V(.95f, .92f, .88f) * clampf(1 - lum(f.pal[i]) * 1.6f, 0, 1);
        }
    }
    if (d.see > 0 && d.water > d.lo) {
        under = in && v.cam.y < d.water;
        const float bright = clampf(lum(f.pal[9]) * .95f + lum(f.pal[7]) * .55f * tmax(f.sun.y, 0.0f) + .03f, .04f, 1.25f);
        const float a[3][4] = { { d.water, d.see, tmax(d.deepDark, 1.0f), under ? 2.0f : 1.0f }, { d.waterCol.x, d.waterCol.y, d.waterCol.z, bright }, { cut.x, cut.z, cut.half, !piece ? 0.0f : cut.round ? 2.0f : 1.0f } };
        memcpy(f.sea, a, sizeof a);
        f.cave[1][3] = d.lo;
        if (under && d.roof.empty()) f.cave[0][2] = 3.0f * smooth(.6f, 2.2f, (d.water - v.cam.y) / tmax(d.deepDark, 1.0f)); // a diver turns the lamp on when the day is gone
    }
    const int ring = endless || (!bent && !piece) ? 1 : 0;
    for (int z = -ring; z <= ring; z++)
        for (int x = -ring; x <= ring; x++) {
            const Live* o = endless ? at(x, z) : here;
            if (o && !o->homes.empty()) addLife(f, s, *o, x * TILE, z * TILE, reach, px);
        }
    // what drifts in the water, or as dust in the light
    if (!in || piece) return;
    for (const Life& a : here->d->life) {
        if (a.kind != LI_SPECKS || (d.see > 0 ? !under : !inside)) continue;
        const float B = 22, t = f.time;
        const int n = tmin(2400, (int)(a.many * 40));
        for (int i = 0; i < n; i++) {
            const double sx = rnd(i, 1) * B + sinf(t * .11f * a.speed + i) * .8f + t * .10f * a.speed, sy = rnd(i, 2) * B - t * (under ? .09f : .03f) * a.speed * (.5f + rnd(i, 4)), sz = rnd(i, 3) * B + cosf(t * .13f * a.speed + i * 2) * .8f;
            const vec3 rel = V(wrapIn(sx - v.cam.x - f.walkX + B * .5, B) - B * .5f, wrapIn(sy - v.cam.y + B * .5, B) - B * .5f, wrapIn(sz - v.cam.z - f.walkZ + B * .5, B) - B * .5f);
            const float D = len(rel);
            if (D < .7f || D > B * .5f || !inView(v, rel, .1f)) continue;
            const float r = tmax((.006f + .014f * rnd(i, 5) * rnd(i, 6)) * a.size, D * px * .7f), light = under ? clampf(f.sea[1][3], .1f, 1) * expf(-(d.water - v.cam.y) / d.deepDark * 2) + .30f * d.lamp : f.cave[1][2] * .8f + .10f + .3f * d.lamp;
            const float al = .5f * smooth(B * .5f, B * .3f, D) * smooth(.7f, 2, D);
            fxQuad(f.fx, rel - v.r * r - v.u * r, rel + v.r * r - v.u * r, rel + v.r * r + v.u * r, rel - v.r * r + v.u * r, 0, a.c * (al * light), al * .4f);
        }
    }
}
