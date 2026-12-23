// world.h - the three shapes a match is played on (planet, torus, halo), the land on them, and finding a way round.
// The land is made by ggscapes: its ground formulas give the heights, its grown trees, rocks and crystals stand on them.
// Everything here has to come out the same on every PC, because online each PC works the whole match out for itself.
#pragma once
#include "rules.h"
#include "ubxsky.h"
#include "grounds.h"
#include <algorithm>

enum { W_PLANET, W_TORUS, W_HALO };
static const char* const SHAPE[3] = { "planet", "torus", "halo" };

struct Theme {
    const char *name, *about;
    int shape;
    const char* ground; // of ggscapes
    float stretch, high, terrace, wet, forest;
    u32 seed;
    vec3 low, mid, top, cliff, water, air; // colors
    float airy, lava;                      // how much sky glows by day; the water is lava
    const char* props[5];                  // grown by ggscapes: two big ones, a rock, a small one, a second small one
    vec3 sunCol;
    float sky[UX_N];                       // UniverseBox's knobs
};
#define SKY(az, el, temp, size, mag, band, gel, gaz, tilt, out, over, arms, lanes, seed) \
    { az, el, temp, size, 10, 0, 0, 0, 0, 1, 0, 0, 1, mag, band, gel, gaz, tilt, out, over, arms, lanes, seed }
static const Theme THEMES[] = {
    { "Tillage", "Green, round and good for farming. Gentle hills.", W_PLANET, "coastr-meadow", 1.7f, 4.5f, .35f, -1.05f, .60f, 11, { .24f, .30f, .10f }, { .30f, .40f, .13f }, { .45f, .46f, .22f }, { .38f, .33f, .27f }, { .05f, .20f, .28f }, { .30f, .55f, 1.0f }, .85f, 0, { "oak", "poplar", "chipped granite", "tall grass", "daisies" }, { 1, .95f, .86f }, SKY(-120, 18, 5772, 2.5f, 9, 1.2f, 10, 15, 75, 8.2f, .02f, 4, 1, 7) },
    { "Oxide", "Red mesas and dry canyons. The high ground is worth having.", W_PLANET, "awalk-canyon", 1.5f, 6.5f, .8f, -2.6f, .72f, 5, { .42f, .20f, .11f }, { .55f, .27f, .14f }, { .66f, .40f, .22f }, { .40f, .17f, .10f }, { .3f, .2f, .1f }, { 1.0f, .55f, .30f }, .6f, 0, { "layered tower", "balancing rock", "chipped granite", "agave", "agave" }, { 1, .90f, .76f }, SKY(-110, 22, 5000, 3, 8, 1, 25, 60, 40, 7, .1f, 4, 1.2f, 19) },
    { "Hoarfrost", "A frozen moon under the whole galaxy. Lakes you cannot cross.", W_PLANET, "murk-frost", 1.2f, 6, .5f, -.9f, .60f, 3, { .62f, .70f, .78f }, { .80f, .86f, .92f }, { .93f, .96f, 1.0f }, { .34f, .38f, .45f }, { .10f, .24f, .34f }, { .45f, .65f, 1.0f }, .4f, 0, { "spruce in snow", "tall thin fir", "standing stone", "salt spikes", "salt spikes" }, { .92f, .96f, 1 }, SKY(-110, 20, 8000, 1.5f, 6, 1.8f, 28, 40, 35, 9, 12, 4, 1, 4) },
    { "Cruller", "A purple ring of crystal by the galaxy's core. The hole is the short way.", W_TORUS, "warr-highlands", .55f, 5.5f, .6f, -1.5f, .66f, 2, { .20f, .15f, .30f }, { .32f, .22f, .42f }, { .50f, .38f, .58f }, { .16f, .12f, .24f }, { .10f, .45f, .50f }, { .55f, .35f, 1.0f }, .4f, 0, { "glowing shards", "giant toadstool", "crystal cluster", "glowing caps", "crystal cluster" }, { 1, .90f, .95f }, SKY(-120, 30, 6500, 2, 9, .45f, 15, 10, 70, 2.2f, .25f, 4, 1.2f, 21) },
    { "Michaelmas", "Autumn all the way round. Thick woods, narrow roads.", W_TORUS, "coastr-autumn", 1.3f, 5, .4f, -1.1f, .54f, 8, { .30f, .27f, .10f }, { .46f, .34f, .12f }, { .56f, .44f, .20f }, { .34f, .28f, .22f }, { .06f, .18f, .22f }, { .65f, .60f, .75f }, .7f, 0, { "maple in autumn", "golden larch", "mossy boulder", "tall grass", "chanterelles" }, { 1, .88f, .72f }, SKY(-130, 24, 4600, 4, 9, 1.2f, 20, 50, 60, 8, .05f, 4, 1, 33) },
    { "Clinker", "Still cooling. Lava cuts it into plates.", W_TORUS, "awalk-lava", 1.1f, 5, .55f, -.75f, .70f, 4, { .13f, .11f, .11f }, { .20f, .17f, .16f }, { .32f, .27f, .25f }, { .12f, .09f, .09f }, { 1.0f, .30f, .04f }, { 1.0f, .35f, .15f }, .45f, 1, { "standing stone", "bare in winter", "chipped granite", "salt spikes", "chipped granite" }, { 1, .72f, .55f }, SKY(-115, 26, 3000, 9, 8, 1, 30, -60, 50, 6, .1f, 4, 1, 13) },
    { "Long Acre", "Fields and lakes on the inside of a ring. Look up and see their base.", W_HALO, "rts", 1.0f, 4.5f, .4f, -.85f, .58f, 6, { .22f, .31f, .12f }, { .28f, .42f, .16f }, { .44f, .48f, .24f }, { .36f, .34f, .30f }, { .04f, .20f, .32f }, { .35f, .60f, 1.0f }, .7f, 0, { "birch clump", "spruce", "mossy boulder", "tall grass", "bluebells" }, { 1, .96f, .90f }, SKY(-120, 34, 5772, 2, 9, 1.2f, 30, 10, 60, 8.2f, .02f, 4, 1, 5) },
    { "Selvage", "Dunes, slabs and one straight road home.", W_HALO, "coastr-desert", 1.3f, 5, .65f, -2.2f, .74f, 9, { .60f, .47f, .29f }, { .72f, .58f, .37f }, { .80f, .68f, .48f }, { .48f, .34f, .23f }, { .1f, .3f, .3f }, { .90f, .75f, .55f }, .55f, 0, { "slate slab", "coconut palm", "balancing rock", "agave", "agave" }, { 1, .92f, .78f }, SKY(-125, 38, 5400, 3, 8.5f, 1.3f, 35, 30, 40, 8.2f, .02f, 4, 1, 27) },
    { "Rind", "The dark side of an old station. Mushrooms got in.", W_HALO, "carpet-land", .8f, 5, .5f, -1.0f, .60f, 7, { .10f, .20f, .20f }, { .14f, .28f, .26f }, { .26f, .40f, .36f }, { .14f, .16f, .20f }, { .05f, .55f, .45f }, { .25f, .80f, .75f }, .35f, 0, { "giant toadstool", "tree fern", "standing stone", "glowing caps", "forest fern" }, { .86f, 1, .96f }, SKY(-110, 36, 9000, 1.5f, 6.5f, 1.9f, 25, 10, 35, 9, 14, 4, 1, 44) },
};
#undef SKY
static const int NTHEME = sizeof THEMES / sizeof THEMES[0];

struct Prop {
    vec3 p, up;
    float yaw, s;
    u8 which; // of the theme's five
    int cell;
};
struct Spot { // where an ore field is, and a hall belongs
    vec3 p, ore;
    int kind; // 0 start, 1 plain, 2 rich
};
struct Field { // which way to go from every cell to reach one of them
    int goal;
    bool air;
    u32 version, used;
    std::vector<u8> dir;
    std::vector<int> cost;
};

struct World {
    int theme, shape, NU, NV, faces, n, nv; // cells and corners
    float R, r, W;
    u32 seed;
    float water;
    std::vector<vec3> cpos, cup, vpos, vup, vnor;
    std::vector<int> nb; // eight a cell
    std::vector<u8> ncost, land, wetc; // land: could be walked on if nothing were built there
    std::vector<u16> block;
    std::vector<float> vh, fert, cslope;
    std::vector<Prop> props;
    std::vector<Spot> spots;
    std::vector<Field> fields;
    u32 version;
    int tries;

    // ---- shapes
    vec3 upAt(vec3 p) const {
        if (shape == W_PLANET) return norm(p);
        float q = sqrtf(p.x * p.x + p.z * p.z);
        if (q < 1e-4f) q = 1e-4f;
        if (shape == W_HALO) return V(-p.x / q, 0, -p.z / q);
        return norm(V(p.x - p.x / q * R, p.y, p.z - p.z / q * R));
    }
    vec3 baseAt(vec3 p) const {
        if (shape == W_PLANET) return norm(p) * R;
        float q = tmax(1e-4f, sqrtf(p.x * p.x + p.z * p.z));
        if (shape == W_HALO) return V(p.x / q * R, clampf(p.y, -W * .5f + 1, W * .5f - 1), p.z / q * R);
        vec3 c = V(p.x / q * R, 0, p.z / q * R);
        return c + norm(p - c) * r;
    }
    float altBase(vec3 p) const { // height over the smooth shape
        if (shape == W_PLANET) return len(p) - R;
        float q = sqrtf(p.x * p.x + p.z * p.z);
        if (shape == W_HALO) return R - q;
        return sqrtf((q - R) * (q - R) + p.y * p.y) - r;
    }
    int param(vec3 p, float& u, float& v) const { // gives the face, and where on it in cells
        if (shape == W_PLANET) {
            float a[3] = { p.x, p.y, p.z };
            int ax = fabsf(a[0]) >= fabsf(a[1]) && fabsf(a[0]) >= fabsf(a[2]) ? 0 : fabsf(a[1]) >= fabsf(a[2]) ? 1 : 2;
            float m = tmax(1e-6f, fabsf(a[ax]));
            u = (atanf(a[(ax + 1) % 3] / m) * (4 / PI) + 1) * .5f * NU;
            v = (atanf(a[(ax + 2) % 3] / m) * (4 / PI) + 1) * .5f * NV;
            u = clampf(u, 0, NU - .001f), v = clampf(v, 0, NV - .001f);
            return ax * 2 + (a[ax] < 0);
        }
        u = atan2f(p.z, p.x) / (2 * PI);
        if (u < 0) u += 1;
        u = clampf(u * NU, 0, NU - .001f);
        if (shape == W_HALO) v = (p.y / W + .5f) * NV;
        else {
            v = atan2f(p.y, sqrtf(p.x * p.x + p.z * p.z) - R) / (2 * PI);
            if (v < 0) v += 1;
            v *= NV;
        }
        v = clampf(v, 0, NV - .001f);
        return 0;
    }
    vec3 point(int f, float u, float v) const { // on the smooth shape
        if (shape == W_PLANET) {
            float a[3];
            int ax = f / 2;
            a[ax] = f & 1 ? -1.0f : 1.0f;
            a[(ax + 1) % 3] = tanf((u / NU * 2 - 1) * PI / 4);
            a[(ax + 2) % 3] = tanf((v / NV * 2 - 1) * PI / 4);
            return norm(V(a[0], a[1], a[2])) * R;
        }
        float a = u / NU * 2 * PI, c = cosf(a), s = sinf(a);
        if (shape == W_HALO) return V(c * R, (v / NV - .5f) * W, s * R);
        float b = v / NV * 2 * PI, q = R + r * cosf(b);
        return V(c * q, r * sinf(b), s * q);
    }
    int cellAt(vec3 p) const {
        float u, v;
        int f = param(p, u, v);
        return (f * NV + (int)v) * NU + (int)u;
    }
    int vert(int f, int i, int j) const { return (f * (NV + 1) + j) * (NU + 1) + i; }
    float height(vec3 p) const {
        float u, v;
        int f = param(p, u, v), i = (int)u, j = (int)v;
        u -= i, v -= j;
        int a = vert(f, i, j);
        return lerpf(lerpf(vh[a], vh[a + 1], u), lerpf(vh[a + NU + 1], vh[a + NU + 2], u), v);
    }
    float alt(vec3 p) const { return altBase(p) - height(p); }
    vec3 ground(vec3 p) const { return baseAt(p) + upAt(p) * height(p); }
    vec3 surface(vec3 p) const { return baseAt(p) + upAt(p) * tmax(height(p), water); } // or the water, for what flies
    bool inside(vec3 p) const { return shape != W_HALO || fabsf(p.y) < W * .5f; }
    bool open(int c) const { return land[c] && !block[c]; }
    static vec3 flat(vec3 v, vec3 up) { return v - up * dot(v, up); }
    vec3 east(vec3 p) const { // round the axis
        vec3 e = V(-p.z, 0, p.x);
        return dot(e, e) > 1 ? norm(e) : V(1, 0, 0);
    }
    bool ray(vec3 o, vec3 d, float far_, vec3& hit) const {
        float t = 0, was = 0;
        for (int i = 0; i < 700 && t < far_; i++) {
            vec3 p = o + d * t;
            float a = alt(p);
            if (a < 0 && inside(p)) {
                float lo = was, hi = t;
                for (int k = 0; k < 14; k++) {
                    float m = (lo + hi) * .5f;
                    if (alt(o + d * m) < 0) hi = m;
                    else lo = m;
                }
                hit = ground(o + d * hi);
                return true;
            }
            was = t;
            t += clampf(fabsf(a) * .45f, .35f, 14);
        }
        return false;
    }

    // ---- the land
    static vec3 fold(vec3 p) { // four corners that mirror each other: nobody gets the better quarter
        float a = atan2f(p.z, p.x), q = sqrtf(p.x * p.x + p.z * p.z), h = PI / 2;
        a = a - floorf(a / h) * h;
        if (a > h / 2) a = h - a;
        return V(cosf(a) * q, p.y, sinf(a) * q);
    }
    template <class F> static float wrapped(vec3 p, vec3 nrm, F f) { // a flat formula laid onto any shape, seen from three sides
        float a = nrm.x * nrm.x, b = nrm.y * nrm.y, c = nrm.z * nrm.z;
        a *= a, b *= b, c *= c;
        float s = a + b + c, h = 0;
        if (a > .02f * s) h += a * f(p.y + 311, p.z - 97);
        if (b > .02f * s) h += b * f(p.x - 211, p.z + 173);
        if (c > .02f * s) h += c * f(p.x + 57, p.y - 401);
        float w = (a > .02f * s ? a : 0) + (b > .02f * s ? b : 0) + (c > .02f * s ? c : 0);
        return h / w;
    }
    static float soft(vec3 p, vec3 nrm, float size, u32 s) {
        return wrapped(p, nrm, [&](float x, float y) { return grounds::mix4(x / size, y / size, s, 3); });
    }
    void addSpot(vec3 p, vec3 oreDir, int kind) {
        Spot s;
        s.p = baseAt(p);
        s.ore = norm(flat(oreDir, upAt(s.p)));
        s.kind = kind;
        spots.push_back(s);
    }
    void init(int th, u32 sd) {
        theme = th;
        seed = sd;
        const Theme& T = THEMES[th];
        shape = T.shape;
        faces = shape == W_PLANET ? 6 : 1;
        R = r = W = 0;
        if (shape == W_PLANET) R = 120, NU = NV = 76;
        if (shape == W_TORUS) R = 95, r = 48, NU = 256, NV = 120;
        if (shape == W_HALO) R = 125, W = 130, NU = 312, NV = 52;
        n = faces * NU * NV;
        nv = faces * (NU + 1) * (NV + 1);
        version = 1;
        fields.clear();
        spots.clear();
        for (int k = 0; k < 4; k++) {
            float a = k * PI / 2, c = cosf(a), s = sinf(a), c2 = cosf(a + PI / 4), s2 = sinf(a + PI / 4);
            vec3 Y = V(0, 1, 0);
            if (shape == W_PLANET) {
                float l = 33 * PI / 180;
                addSpot(V(c, 0, s) * R, V(-s, .15f, c), 0);
                spots.back().ore = norm(V(0, 1, 0));
                addSpot(V(c * cosf(l), sinf(l), s * cosf(l)) * R, Y, 1);
                addSpot(V(c * cosf(l), -sinf(l), s * cosf(l)) * R, -Y, 1);
                addSpot(V(c2, 0, s2) * R, -Y, 1);
            } else if (shape == W_TORUS) {
                float b = 78 * PI / 180, q = R + r * cosf(b);
                addSpot(V(c, 0, s) * (R + r), Y, 0);
                addSpot(V(c * q, r * sinf(b), s * q), V(-c, 0, -s), 1);
                addSpot(V(c * q, -r * sinf(b), s * q), V(-c, 0, -s), 1);
                addSpot(V(c2, 0, s2) * (R + r), Y, 1);
                addSpot(V(c2, 0, s2) * (R - r), Y, 2);
            } else {
                addSpot(V(c * R, -32, s * R), -Y, 0);
                addSpot(V(c * R, 34, s * R), Y, 1);
                addSpot(V(c2 * R, -32, s2 * R), -Y, 1);
                addSpot(V(c2 * R, 34, s2 * R), Y, 2);
            }
        }
        if (shape == W_PLANET) addSpot(V(0, R, 0), V(1, 0, 0), 2), addSpot(V(0, -R, 0), V(1, 0, 0), 2);
        vpos.resize(nv), vup.resize(nv), vh.assign(nv, 0);
        std::vector<float> raw(nv);
        std::vector<vec3> fo(nv);
        const grounds::Ground& G = grounds::ALL[grounds::find(T.ground)];
        u32 gs = G.seed + seed * 17 + T.seed;
        float mean = 0, sd1 = 1, high = T.high, terr = T.terrace;
        auto roll = [&] {
        for (int f = 0; f < faces; f++)
            for (int j = 0; j <= NV; j++)
                for (int i = 0; i <= NU; i++) {
                    int a = vert(f, i, j);
                    vpos[a] = point(f, shape == W_PLANET ? i : i % NU, shape == W_TORUS ? j % NV : j);
                    vup[a] = upAt(vpos[a]);
                    fo[a] = fold(vpos[a]);
                    vec3 fn = fold(vup[a] * 100);
                    raw[a] = wrapped(fo[a] * T.stretch, fn, [&](float x, float y) { return G.f(x, y, gs); });
                }
        double m = 0, q = 0;
        for (float h : raw) m += h;
        m /= nv;
        for (float h : raw) q += (h - m) * (h - m);
        mean = (float)m, sd1 = tmax(1e-4f, (float)sqrt(q / nv));
        };
        roll();
        for (tries = 0;; tries++) {
            if (tries && tries % 5 == 0) gs += 7919, high = T.high, terr = T.terrace, roll(); // no way through this one: another land
            water = T.wet * high;
            for (int a = 0; a < nv; a++) {
                float z = clampf((raw[a] - mean) / sd1, -2.2f, 2.4f), h = z * high;
                vec3 fn = fold(vup[a] * 100);
                const float st = 5;
                float k = floorf(h / st), t = h / st - k, step = (k + smooth(.36f, .64f, t)) * st;
                float ramp = smooth(.46f, .60f, soft(fo[a], fn, 26, seed + 91)); // where the cliffs let you up
                h = lerpf(h, step, terr * (1 - ramp));
                h += (soft(fo[a], fn, 9, seed + 7) - .5f) * .9f;
                vh[a] = h;
            }
            std::vector<float> want(spots.size());
            for (size_t s = 0; s < spots.size(); s++) want[s] = tmax(height(spots[s].p), water + 1.6f) * .6f + tmax(0.0f, water + 1.6f) * .4f;
            for (int a = 0; a < nv; a++)
                for (size_t s = 0; s < spots.size(); s++) {
                    float d = len(vpos[a] - spots[s].p);
                    if (d < 34) vh[a] = lerpf(want[s], vh[a], smooth(spots[s].kind == 0 ? 21.0f : 16.0f, 34, d));
                }
            if (shape == W_HALO) // walls along both sides
                for (int a = 0; a < nv; a++) vh[a] = lerpf(vh[a], tmax(vh[a], 9.0f), smooth(W * .5f - 7, W * .5f - 1, fabsf(vpos[a].y)));
            cells();
            if (joined() || tries >= 49) break;
            terr *= .75f, high *= .88f;
        }
        plant();
        // corners once more as they are drawn
        vnor.assign(nv, V(0, 0, 0));
        for (int a = 0; a < nv; a++) vpos[a] = vpos[a] + vup[a] * vh[a];
        for (int a = 0; a < nv; a++) {
            const float e = 1.3f;
            vec3 b = baseAt(vpos[a]), t = east(b), s = norm(cross(vup[a], t));
            t = norm(flat(t, vup[a]));
            auto at = [&](vec3 o) { return ground(b + o); };
            vec3 nn = cross(at(t * e) - at(t * -e), at(s * e) - at(s * -e));
            vnor[a] = norm(dot(nn, vup[a]) < 0 ? -nn : nn);
        }
    }
    void cells() {
        cpos.resize(n), cup.resize(n), land.assign(n, 0), wetc.assign(n, 0), block.assign(n, 0), fert.resize(n), cslope.resize(n);
        bool fresh = nb.size() != (size_t)n * 8 || tries == 0;
        if (fresh) nb.assign((size_t)n * 8, -1), ncost.assign((size_t)n * 8, 0);
        static const int DU[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, DV[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
        for (int f = 0; f < faces; f++)
            for (int j = 0; j < NV; j++)
                for (int i = 0; i < NU; i++) {
                    int c = (f * NV + j) * NU + i, a = vert(f, i, j);
                    vec3 b = point(f, i + .5f, j + .5f);
                    float h0 = vh[a], h1 = vh[a + 1], h2 = vh[a + NU + 1], h3 = vh[a + NU + 2], h = (h0 + h1 + h2 + h3) * .25f;
                    cup[c] = upAt(b);
                    cpos[c] = b + cup[c] * h;
                    float su = len(vpos[a + 1] - vpos[a]), sv = len(vpos[a + NU + 1] - vpos[a]);
                    float gu = ((h1 + h3) - (h0 + h2)) * .5f / su, gv = ((h2 + h3) - (h0 + h1)) * .5f / sv;
                    cslope[c] = sqrtf(gu * gu + gv * gv);
                    wetc[c] = tmin(tmin(h0, h1), tmin(h2, h3)) < water + .12f;
                    land[c] = cslope[c] < .78f && !wetc[c] && (shape != W_HALO || (j > 1 && j < NV - 2));
                    vec3 fp = fold(b), fn = fold(cup[c] * 100);
                    fert[c] = clampf(.55f + smooth(.38f, .64f, soft(fp, fn, 30, seed + 400)) * .85f, .6f, 1.4f);
                    if (!fresh) continue;
                    for (int k = 0; k < 8; k++) {
                        int u = i + DU[k], v = j + DV[k], g = -1;
                        if (shape == W_PLANET) {
                            if (u >= 0 && u < NU && v >= 0 && v < NV) g = (f * NV + v) * NU + u;
                            else g = cellAt(point(f, u + .5f, v + .5f));
                            if (g == c) g = -1;
                        } else {
                            u = (u + NU) % NU;
                            if (shape == W_TORUS) v = (v + NV) % NV;
                            if (v >= 0 && v < NV) g = v * NU + u;
                        }
                        nb[c * 8 + k] = g;
                        if (g >= 0) {
                            int g2 = g % (NU * NV);
                            vec3 o = point(g / (NU * NV), g2 % NU + .5f, g2 / NU + .5f);
                            ncost[c * 8 + k] = (u8)clampf(len(o - b) * 5 + .5f, 1, 60);
                        }
                    }
                }
    }
    bool joined() { // can everybody walk to every ore field
        std::vector<u8> seen(n, 0);
        std::vector<int> st;
        int c0 = cellAt(spots[0].p);
        st.push_back(c0), seen[c0] = 1;
        while (!st.empty()) {
            int c = st.back();
            st.pop_back();
            for (int k = 0; k < 8; k += 2) {
                int g = nb[c * 8 + k];
                if (g >= 0 && land[g] && !seen[g]) seen[g] = 1, st.push_back(g);
            }
        }
        for (const Spot& s : spots)
            if (!seen[cellAt(s.p)]) return false;
        int walk = 0, got = 0;
        for (int c = 0; c < n; c++) walk += land[c], got += seen[c];
        for (int c = 0; c < n; c++)
            if (land[c] && !seen[c]) land[c] = 0; // islands nobody gets to
        return got > n * .45f && got > walk * .8f;
    }
    void plant() {
        props.clear();
        const Theme& T = THEMES[theme];
        std::vector<u8> tall(n, 0);
        for (int c = 0; c < n; c++) {
            vec3 b = baseAt(cpos[c]), fp = fold(b), fn = fold(cup[c] * 100);
            if (wetc[c]) continue;
            if (shape == W_HALO && fabsf(b.y) > W * .5f - 4) continue;
            u32 h = hash2((int)floorf(fp.x * 4 + 2000.5f), (int)floorf(fp.y * 4 + 2000.5f) * 8192 + (int)floorf(fp.z * 4 + 2000.5f), seed + 5);
            float a = (h & 1023) / 1024.0f, d = (h >> 10 & 1023) / 1024.0f, near_ = 1e9f;
            for (const Spot& s : spots) near_ = tmin(near_, len(b - s.p) - (s.kind == 0 ? 6 : 0));
            float wood = soft(fp, fn, 24, seed + 300);
            Prop p;
            p.up = cup[c];
            p.cell = c;
            p.yaw = (h >> 20) * (2 * PI / 4096);
            p.s = .75f + .5f * d;
            p.p = cpos[c];
            if (near_ > 25 && wood > T.forest && a < .30f && cslope[c] < 1.0f) {
                p.which = d < .5f ? 0 : 1;
                tall[c] = 1;
                props.push_back(p);
            } else if (near_ > 24 && a > .985f) {
                p.which = 2;
                tall[c] = 1;
                props.push_back(p);
            } else if (a > .40f && a < .40f + .22f * smooth(.42f, .62f, wood) + .015f && cslope[c] < .9f) {
                p.which = d < .6f ? 3 : 4;
                props.push_back(p);
            }
        }
        std::vector<u8> was = land;
        for (int c = 0; c < n; c++)
            if (tall[c]) land[c] = 0;
        if (!joined()) land = was, joined(); // the wood closed a pass: let everybody walk between the trunks
    }

    // ---- finding a way
    void blockRound(vec3 p, float rad, int by) {
        vec3 b = baseAt(p);
        around(p, rad, [&](int c) {
            if (len(baseAt(cpos[c]) - b) <= rad) block[c] = (u16)(block[c] + by);
        });
        version++;
    }
    mutable std::vector<u32> mark;
    mutable u32 marks = 0;
    mutable std::vector<int> open_;
    template <class F> void around(vec3 p, float rad, F f) const { // every cell within rad
        if (mark.size() != (size_t)n) mark.assign(n, 0), marks = 0;
        marks++;
        open_.clear();
        int c0 = cellAt(p);
        open_.push_back(c0), mark[c0] = marks;
        const float r2 = (rad + 1.2f) * (rad + 1.2f);
        for (size_t i = 0; i < open_.size(); i++) {
            int c = open_[i];
            f(c);
            for (int k = 0; k < 8; k++) {
                int g = nb[c * 8 + k];
                if (g < 0 || mark[g] == marks) continue;
                vec3 d = cpos[g] - p;
                if (dot(d, d) > r2) continue;
                mark[g] = marks;
                open_.push_back(g);
            }
        }
    }
    std::vector<int> bucket[64];
    void solve(Field& F) {
        const int BIG = 1 << 29;
        F.dir.assign(n, 255);
        F.cost.assign(n, BIG);
        F.version = version;
        for (auto& b : bucket) b.clear();
        F.cost[F.goal] = 0;
        bucket[0].push_back(F.goal);
        int left = 1;
        vec3 gp = cpos[F.goal];
        for (int d = 0; left > 0; d++) {
            std::vector<int>& b = bucket[d & 63];
            for (size_t i = 0; i < b.size(); i++) {
                int c = b[i];
                left--;
                if (F.cost[c] != d) continue;
                for (int k = 0; k < 8; k++) {
                    int g = nb[c * 8 + k];
                    if (g < 0) continue;
                    int step = ncost[c * 8 + k];
                    if (!F.air) {
                        if (!open(g)) { // the goal may be a building: go in through its walls
                            if (open(c) || len(cpos[g] - gp) > 9) {
                                if (!land[g]) continue;
                                step = 63; // walled off: through somebody's building, if there is no other way
                            }
                        } else if (k & 1) {
                            int s0 = nb[c * 8 + k - 1], s1 = nb[c * 8 + ((k + 1) & 7)];
                            if (s0 < 0 || s1 < 0 || ((!open(s0) || !open(s1)) && open(c))) continue;
                        }
                        for (int e = 0; e < 8; e += 2) {
                            int o = nb[g * 8 + e];
                            if (o < 0 || !open(o)) {
                                step += 5; // keep off the walls
                                break;
                            }
                        }
                    }
                    int q = d + tmin(step, 63);
                    if (q < F.cost[g]) {
                        F.cost[g] = q;
                        int back = 255;
                        for (int e = 0; e < 8; e++)
                            if (nb[g * 8 + e] == c) back = e;
                        F.dir[g] = (u8)back;
                        bucket[q & 63].push_back(g);
                        left++;
                    }
                }
            }
            b.clear();
        }
    }
    int budget = 0;
    Field* field(int goal, bool air, u32 now) {
        int old = -1;
        for (size_t i = 0; i < fields.size(); i++) {
            Field& f = fields[i];
            if (f.goal == goal && f.air == air) {
                f.used = now;
                if (f.version != version && !air && budget > 0) budget--, solve(f);
                return &f;
            }
            if (old < 0 || f.used < fields[old].used) old = (int)i;
        }
        if (budget <= 0) return 0;
        budget--;
        if (fields.size() < 96) fields.push_back(Field()), old = (int)fields.size() - 1;
        Field& f = fields[old];
        f.goal = goal, f.air = air, f.used = now;
        solve(f);
        return &f;
    }
    bool straight(vec3 a, vec3 b) const { // nothing in between
        vec3 d = b - a;
        float l = len(d);
        if (l > 48) return false;
        int k = (int)(l / 1.1f) + 1;
        for (int i = 1; i <= k; i++)
            if (!open(cellAt(a + d * ((float)i / k)))) return false;
        return true;
    }
    int nearestOpen(vec3 p, float rad = 14) const {
        int c = cellAt(p), best = -1;
        if (open(c)) return c;
        float bd = 1e9f;
        around(p, rad, [&](int g) {
            if (!open(g)) return;
            float d = len(cpos[g] - p);
            if (d < bd) bd = d, best = g;
        });
        return best;
    }
};
