// plants.h - models of ggscapes' own: plain shapes to build things out of, and the plants and stones the other projects' lands need.
// One meter is one unit. Parts painted white take the tint of whatever uses them; the rest keep their color.
#pragma once
#include "scape.h"

static int grownMesh(const std::string& name); // in grow.h
namespace plants {
struct Mold {
    std::vector<Vtx> v;
    bool keep = true, glow = false;
    void tri(vec3 a, vec3 b, vec3 c, vec3 col, vec3 out) { // out: roughly which way is outside
        vec3 n = norm(cross(b - a, c - a));
        if (dot(n, out) < 0) {
            n = -n;
            std::swap(b, c);
        }
        vec3 p[3] = { a, b, c };
        for (vec3 q : p) {
            Vtx t = { { q.x, q.y, q.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), (int8_t)(glow ? 127 : 0) }, { (u8)(clampf(col.x, 0, 1) * 255), (u8)(clampf(col.y, 0, 1) * 255), (u8)(clampf(col.z, 0, 1) * 255), (u8)(keep ? 255 : 0) } };
            v.push_back(t);
        }
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, vec3 out) {
        tri(a, b, c, col, out);
        tri(a, c, d, col, out);
    }
    void tube(vec3 a, vec3 b, float ra, float rb, int n, vec3 col, bool caps = true) {
        vec3 f = norm(b - a), s = norm(fabsf(f.y) < .9f ? cross(f, V(0, 1, 0)) : cross(f, V(1, 0, 0))), t = cross(f, s);
        for (int i = 0; i < n; i++) {
            float p = 2 * PI * i / n, q = 2 * PI * (i + 1) / n;
            vec3 d0 = s * cosf(p) + t * sinf(p), d1 = s * cosf(q) + t * sinf(q), m = d0 + d1;
            if (ra > 0) tri(a + d0 * ra, a + d1 * ra, b + d1 * rb, col, m);
            if (rb > 0) tri(a + d0 * ra, b + d1 * rb, b + d0 * rb, col, m);
            if (caps && ra > 0) tri(a, a + d0 * ra, a + d1 * ra, col, -f);
            if (caps && rb > 0) tri(b, b + d0 * rb, b + d1 * rb, col, f);
        }
    }
    void ball(vec3 c, vec3 r, int n, int rows, vec3 col, float rough, u32 seed, float shade = .25f) { // lumpy when rough
        auto at = [&](int i, int j) {
            float a = 2 * PI * (i % n) / n, b = -PI / 2 + PI * j / rows, k = 1 + rough * ((hash2(j == 0 || j == rows ? 0 : i % n, j, seed) >> 8) / 8388608.0f - 1);
            return V(cosf(a) * cosf(b) * r.x * k, sinf(b) * r.y * k, sinf(a) * cosf(b) * r.z * k);
        };
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < n; i++) {
                vec3 p = at(i, j), q = at(i + 1, j), s = at(i + 1, j + 1), t = at(i, j + 1), m = p + s;
                vec3 k = col * (1 - shade + shade * 2 * (j + .5f) / rows * .8f);
                if (j) tri(c + p, c + q, c + s, k, m);
                if (j < rows - 1) tri(c + p, c + s, c + t, k, m);
            }
    }
    void leaf(vec3 a, vec3 mid, vec3 tip, float w, vec3 col) { // folded along the middle, seen from both sides
        vec3 s = norm(cross(tip - a, V(0, 1, 0))) * w, u = V(0, 1, 0);
        for (int k = -1; k <= 1; k += 2) {
            tri(a, mid + s * (float)k, mid + V(0, w * .3f, 0), col, u);
            tri(mid + s * (float)k, tip, mid + V(0, w * .3f, 0), col * .92f, u);
        }
    }
    void box(vec3 a, vec3 b, vec3 col) {
        vec3 m = (a + b) * .5f;
        auto P = [&](int i) { return V(i & 1 ? b.x : a.x, i & 2 ? b.y : a.y, i & 4 ? b.z : a.z); };
        static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } };
        for (auto& f : F) quad(P(f[0]), P(f[1]), P(f[2]), P(f[3]), col, (P(f[0]) + P(f[2])) * .5f - m);
    }
    void add(const char* name) {
        Library& l = lib();
        MeshDef d;
        d.name = name;
        d.first = (u32)l.v.size();
        d.count = (u32)v.size();
        d.reach = 0;
        d.far_ = -1;
        for (const Vtx& q : v) d.reach = tmax(d.reach, len(V(q.p[0], q.p[1], q.p[2])));
        l.v.insert(l.v.end(), v.begin(), v.end());
        l.m.push_back(d);
        v.clear();
        keep = true;
    }
};
struct Info { // what the asset editor and the scatter node call it
    const char *mesh, *name;
    int group; // 0 shapes, 1 plants, 2 stones and the rest
};
static const Info INFO[] = {
    { "block", "box", 0 }, { "shape_ball", "ball", 0 }, { "shape_cylinder", "cylinder", 0 }, { "shape_cone", "cone", 0 }, { "shape_pyramid", "pyramid", 0 }, { "shape_wedge", "wedge", 0 },
    { "shape_ring", "ring", 0 }, { "shape_dome", "dome", 0 }, { "shape_arch", "arch", 0 }, { "shape_stairs", "stairs", 0 }, { "shape_tube", "pipe", 0 }, { "roof", "roof", 0 },
    { "tree_green", "tree, green", 1 }, { "tree_gold", "tree, gold", 1 }, { "pine", "pine", 1 }, { "birch", "birch", 1 }, { "redwood", "redwood", 1 }, { "pine_snow", "pine, snowed in", 1 }, { "palm", "palm", 1 },
    { "cactus", "cactus", 1 }, { "joshua", "joshua tree", 1 }, { "cypress", "cypress", 1 }, { "swamp_tree", "swamp tree", 1 }, { "burnt_tree", "burnt tree", 1 }, { "dead_tree", "dead tree", 1 }, { "stump", "stump", 1 },
    { "bush", "bush", 1 }, { "fern", "fern", 1 }, { "reeds", "reeds", 1 }, { "tuft", "tuft of grass", 1 }, { "flower", "flowers", 1 }, { "mushroom", "mushroom", 1 }, { "wheat", "wheat", 1 },
    { "rock_a", "rock spire, a", 2 }, { "rock_b", "rock spire, b", 2 }, { "stone", "stone", 2 }, { "boulder", "boulder", 2 }, { "slab_rock", "flat rock", 2 }, { "crystal", "crystals", 2 }, { "ice", "ice blocks", 2 },
    { "cloud_puff", "cloud", 2 }, { "rib", "rib", 2 }, { "eye", "eye", 2 }, { "stalk", "flesh stalk", 2 }, { "wall_broken", "broken wall", 2 }, { "truck_wreck", "truck wreck", 2 }, { "turbine", "wind turbine", 2 },
    { "car", "car", 2 }, { "van", "van", 2 }, { "lamp", "street lamp", 2 }, { "bench", "bench", 2 }, { "crates", "crates", 2 }, { "drums", "drums", 2 }, { "fence", "fence", 2 }, { "signpost", "signpost", 2 }, { "lanterns", "lanterns", 2 },
};
static const int NINFO = sizeof INFO / sizeof INFO[0];

#ifdef _MSC_VER
#pragma optimize("st", off) // once, at the start: small rather than fast
#pragma optimize("gs", on)
#endif
static void addMeshes() {
    Mold m;
    const vec3 W = V(1, 1, 1), O = V(0, 0, 0), BARK = V(.36f, .27f, .19f);
    // ---- shapes, one meter across, standing on 0 .. or like "block", around the middle
    m.keep = false;
    m.ball(O, V(.5f, .5f, .5f), 16, 10, W, 0, 1, 0);
    m.add("shape_ball");
    m.keep = false;
    m.tube(V(0, -.5f, 0), V(0, .5f, 0), .5f, .5f, 18, W);
    m.add("shape_cylinder");
    m.keep = false;
    m.tube(V(0, -.5f, 0), V(0, .5f, 0), .5f, 0, 18, W);
    m.add("shape_cone");
    m.keep = false;
    m.tube(V(0, -.5f, 0), V(0, .5f, 0), .7071f, 0, 4, W);
    m.add("shape_pyramid");
    m.keep = false;
    {
        vec3 a = V(-.5f, -.5f, -.5f), b = V(.5f, -.5f, -.5f), c = V(.5f, -.5f, .5f), d = V(-.5f, -.5f, .5f), e = V(-.5f, .5f, -.5f), f = V(.5f, .5f, -.5f);
        m.quad(a, b, c, d, W, V(0, -1, 0));
        m.quad(a, b, f, e, W, V(0, 0, -1));
        m.quad(e, f, c, d, W, V(0, 1, 1));
        m.tri(a, d, e, W, V(-1, 0, 0));
        m.tri(b, c, f, W, V(1, 0, 0));
        m.add("shape_wedge");
    }
    m.keep = false;
    for (int i = 0; i < 24; i++)
        for (int j = 0; j < 8; j++) {
            auto P = [&](int a, int b) {
                float p = 2 * PI * a / 24, q = 2 * PI * b / 8, r = .4f + .1f * cosf(q);
                return V(cosf(p) * r, .1f * sinf(q), sinf(p) * r);
            };
            float p = 2 * PI * (i + .5f) / 24, q = 2 * PI * (j + .5f) / 8;
            m.quad(P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1), W, V(cosf(p) * cosf(q), sinf(q), sinf(p) * cosf(q)));
        }
    m.add("shape_ring");
    m.keep = false;
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 18; i++) {
            auto P = [&](int a, int b) {
                float p = 2 * PI * a / 18, q = PI / 2 * b / 5;
                return V(cosf(p) * cosf(q) * .5f, sinf(q) - .5f, sinf(p) * cosf(q) * .5f);
            };
            float p = 2 * PI * (i + .5f) / 18;
            m.quad(P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1), W, V(cosf(p), .5f, sinf(p)));
        }
    m.add("shape_dome");
    m.keep = false;
    for (int i = 0; i < 12; i++) { // an opening 0.6 wide and round at the top, in a wall of 1 x 1 x 1
        float p = PI * i / 12, q = PI * (i + 1) / 12;
        vec3 a = V(-cosf(p) * .3f, sinf(p) * .3f + .1f, 0), b = V(-cosf(q) * .3f, sinf(q) * .3f + .1f, 0);
        vec3 c = V(clampf(a.x * 3, -.5f, .5f), i == 0 ? .1f : .5f, 0), d = V(clampf(b.x * 3, -.5f, .5f), i == 11 ? .1f : .5f, 0);
        for (int s = -1; s <= 1; s += 2) {
            vec3 z = V(0, 0, .5f * s);
            m.quad(a + z, b + z, d + z, c + z, W, z);
        }
        vec3 z = V(0, 0, .5f);
        m.quad(a - z, b - z, b + z, a + z, W, V(0, .1f, 0) - (a + b) * .5f);
    }
    for (int s = -1; s <= 1; s += 2) m.box(V(s < 0 ? -.5f : .3f, -.5f, -.5f), V(s < 0 ? -.3f : .5f, .1f, .5f), W);
    m.quad(V(-.5f, .5f, -.5f), V(.5f, .5f, -.5f), V(.5f, .5f, .5f), V(-.5f, .5f, .5f), W, V(0, 1, 0));
    for (int s = -1; s <= 1; s += 2) m.quad(V(.5f * s, .1f, -.5f), V(.5f * s, .5f, -.5f), V(.5f * s, .5f, .5f), V(.5f * s, .1f, .5f), W, V((float)s, 0, 0));
    m.add("shape_arch");
    m.keep = false;
    for (int i = 0; i < 6; i++) m.box(V(-.5f, -.5f, -.5f + i / 6.0f), V(.5f, -.5f + (i + 1) / 6.0f, -.5f + (i + 1) / 6.0f), W);
    m.add("shape_stairs");
    m.keep = false;
    m.tube(V(0, -.5f, 0), V(0, .5f, 0), .5f, .5f, 18, W, false);
    m.tube(V(0, .5f, 0), V(0, -.5f, 0), .4f, .4f, 18, W * .8f, false);
    for (int i = 0; i < 18; i++)
        for (int s = -1; s <= 1; s += 2) {
            float p = 2 * PI * i / 18, q = 2 * PI * (i + 1) / 18, y = .5f * s;
            m.quad(V(cosf(p) * .5f, y, sinf(p) * .5f), V(cosf(q) * .5f, y, sinf(q) * .5f), V(cosf(q) * .4f, y, sinf(q) * .4f), V(cosf(p) * .4f, y, sinf(p) * .4f), W, V(0, y, 0));
        }
    m.add("shape_tube");

    // ---- plants
    u32 r = 77;
    auto rr = [&](float a, float b) { return a + (b - a) * rnd01(r); };
    { // birch
        vec3 k = V(.86f, .84f, .78f), g = V(.55f, .62f, .24f);
        m.tube(V(0, -.4f, 0), V(.2f, 4.2f, .1f), .16f, .11f, 6, k);
        m.tube(V(.2f, 4.2f, .1f), V(.1f, 8.2f, 0), .11f, .03f, 5, k);
        for (int i = 0; i < 6; i++) m.tube(V(.03f * i, .6f + i * .6f, 0), V(.03f * i, .72f + i * .6f, 0), .165f - i * .006f, .165f - i * .006f, 6, V(.20f, .18f, .17f), false);
        for (int i = 0; i < 11; i++) {
            float a = i * 2.4f, y = 3.4f + i * .45f, q = 1.5f - fabsf(i - 4.0f) * .12f;
            m.ball(V(cosf(a) * q * .75f, y, sinf(a) * q * .75f), V(.95f, .75f, .95f) * rr(.8f, 1.1f), 6, 4, g * rr(.85f, 1.12f), .22f, 100 + i);
        }
        m.add("birch");
    }
    { // redwood: 30 m
        vec3 k = V(.42f, .24f, .17f), g = V(.18f, .28f, .15f);
        m.tube(V(0, -1, 0), V(0, 3, 0), 1.7f, 1.05f, 9, k);
        m.tube(V(0, 3, 0), V(0, 18, 0), 1.05f, .6f, 8, k, false);
        m.tube(V(0, 18, 0), V(0, 30, 0), .6f, .1f, 6, k, false);
        for (int i = 0; i < 16; i++) {
            float y = 11 + i * 1.2f, q = lerpf(4.2f, 1.0f, i / 15.0f), a = i * 2.1f;
            m.tube(V(0, y, 0), V(cosf(a) * q, y - .5f, sinf(a) * q), .14f, .05f, 4, k, false);
            m.ball(V(cosf(a) * q * .7f, y - .2f, sinf(a) * q * .7f), V(q * .55f, .8f, q * .55f), 6, 4, g * rr(.85f, 1.15f), .25f, 200 + i);
            m.ball(V(-cosf(a) * q * .5f, y + .3f, -sinf(a) * q * .5f), V(q * .5f, .7f, q * .5f), 6, 4, g * rr(.85f, 1.15f), .25f, 230 + i);
        }
        m.ball(V(0, 30, 0), V(.8f, 1.6f, .8f), 6, 4, g, .2f, 260);
        m.add("redwood");
    }
    { // a pine with snow on it
        m.tube(V(0, -.4f, 0), V(0, 2, 0), .24f, .18f, 6, BARK);
        for (int i = 0; i < 5; i++) {
            float y = 1.3f + i * 1.25f, q = 2.3f - i * .42f;
            m.tube(V(0, y, 0), V(0, y + 1.9f, 0), q, .12f, 9, V(.20f, .31f, .25f) * (1 + i * .04f));
            m.tube(V(0, y + .42f, 0), V(0, y + 1.98f, 0), q * .80f, .1f, 9, V(.90f, .93f, .97f), false);
        }
        m.add("pine_snow");
    }
    { // palm
        vec3 p = V(0, -.4f, 0), k = V(.52f, .42f, .30f);
        for (int i = 0; i < 6; i++) {
            float t = (i + 1) / 6.0f;
            vec3 q = V(1.6f * t * t, 7.2f * t, .3f * t);
            m.tube(p, q, .24f - .02f * i, .20f - .02f * i, 6, k * (i & 1 ? 1.0f : .88f), false);
            p = q;
        }
        for (int i = 0; i < 11; i++) {
            float a = i * 2.4f, e = i % 3 * .45f - .15f, L = rr(2.7f, 3.3f);
            vec3 d = V(cosf(a), 0, sinf(a)), a0 = p, col = V(.32f, .48f, .20f) * rr(.85f, 1.15f);
            for (int s = 0; s < 3; s++) {
                float t = (s + 1) / 3.0f;
                vec3 b = p + d * (L * t) + V(0, L * (e * t - .85f * t * t), 0), n = V(-d.z, 0, d.x) * (.42f * (1 - .55f * t) + .05f), n0 = V(-d.z, 0, d.x) * (s ? .42f * (1 - .55f * s / 3) + .05f : .06f);
                m.quad(a0 - n0 - V(0, .12f, 0), a0, b, b - n - V(0, .12f, 0), col, V(0, 1, 0));
                m.quad(a0 + n0 - V(0, .12f, 0), a0, b, b + n - V(0, .12f, 0), col * .9f, V(0, 1, 0));
                a0 = b;
            }
        }
        for (int i = 0; i < 4; i++) m.ball(p + V(cosf(i * 1.6f) * .25f, -.2f, sinf(i * 1.6f) * .25f), V(.17f, .19f, .17f), 6, 4, V(.36f, .26f, .16f), 0, 1);
        m.add("palm");
    }
    { // cactus
        vec3 g = V(.33f, .46f, .24f);
        auto limb = [&](vec3 a, vec3 b, float q) {
            m.tube(a, b, q, q, 9, g, false);
            m.tube(b, b + V(0, q * .7f, 0), q, q * .55f, 9, g * 1.08f);
        };
        limb(V(0, -.3f, 0), V(0, 3.6f, 0), .30f);
        m.tube(V(.15f, 1.6f, 0), V(.95f, 1.75f, 0), .18f, .19f, 8, g);
        limb(V(.95f, 1.65f, 0), V(.97f, 3.0f, 0), .19f);
        m.tube(V(-.15f, 2.1f, 0), V(-.8f, 2.2f, .1f), .16f, .17f, 8, g);
        limb(V(-.8f, 2.1f, .1f), V(-.82f, 3.05f, .1f), .17f);
        m.add("cactus");
    }
    { // joshua tree
        vec3 k = V(.44f, .35f, .25f), g = V(.44f, .50f, .28f);
        auto head = [&](vec3 p, float s) {
            for (int i = 0; i < 12; i++) {
                float a = i * 2.4f, e = -.2f + i * .1f;
                vec3 d = norm(V(cosf(a), e, sinf(a)));
                m.tube(p, p + d * (.75f * s), .09f * s, 0, 3, g * rr(.8f, 1.2f), false);
            }
        };
        vec3 t = V(0, 2.2f, 0);
        m.tube(V(0, -.3f, 0), t, .26f, .19f, 7, k);
        for (int i = 0; i < 5; i++) {
            float a = i * 1.26f + .3f, L = rr(1.1f, 1.7f);
            vec3 q = t + V(cosf(a) * L * .8f, L * .7f, sinf(a) * L * .8f), e = q + V(cosf(a) * .2f, .7f, sinf(a) * .2f);
            m.tube(t - V(0, .2f, 0), q, .16f, .13f, 6, k, false);
            m.tube(q, e, .13f, .11f, 6, k, false);
            head(e, 1);
        }
        m.add("joshua");
    }
    { // cypress: a dark flame
        m.tube(V(0, -.3f, 0), V(0, 1.2f, 0), .2f, .16f, 6, BARK);
        for (int i = 0; i < 6; i++) m.ball(V(rr(-.08f, .08f), 1.8f + i * 1.25f, rr(-.08f, .08f)), V(1, 1.35f, 1) * (1.05f - fabsf(i - 1.6f) * .17f), 7, 5, V(.20f, .30f, .17f) * rr(.9f, 1.1f), .16f, 300 + i);
        m.add("cypress");
    }
    { // a swamp tree, on roots, with hanging moss
        vec3 k = V(.34f, .30f, .24f), g = V(.34f, .40f, .22f);
        for (int i = 0; i < 7; i++) {
            float a = i * .9f;
            m.tube(V(cosf(a) * 1.3f, -.7f, sinf(a) * 1.3f), V(cosf(a) * .2f, 1.7f, sinf(a) * .2f), .13f, .2f, 5, k, false);
        }
        m.tube(V(0, 1.2f, 0), V(.3f, 8, .2f), .42f, .2f, 7, k);
        for (int i = 0; i < 8; i++) {
            float a = i * 2.4f, y = 6 + i * .5f, L = rr(2, 3.2f);
            vec3 e = V(.2f + cosf(a) * L, y + .8f, .1f + sinf(a) * L);
            m.tube(V(.2f, y, .1f), e, .13f, .05f, 5, k, false);
            m.ball(e, V(1.5f, .6f, 1.5f) * rr(.8f, 1.1f), 7, 4, g * rr(.85f, 1.1f), .25f, 330 + i);
            for (int j = 0; j < 3; j++) {
                vec3 h = e + V(rr(-1, 1), -.2f, rr(-1, 1));
                m.tube(h, h - V(0, rr(1, 2.2f), 0), .09f, 0, 3, V(.52f, .55f, .42f), false);
            }
        }
        m.add("swamp_tree");
    }
    { // what the ash left
        vec3 k = V(.13f, .11f, .10f);
        m.tube(V(0, -.5f, 0), V(.25f, 3, .1f), .30f, .20f, 6, k);
        m.tube(V(.25f, 3, .1f), V(.05f, 6.6f, .45f), .20f, .04f, 5, k, false);
        for (int i = 0; i < 7; i++) {
            float a = i * 2.4f, L = rr(1, 2);
            vec3 o = V(.2f, 2 + i * .6f, .15f), e = o + V(cosf(a), rr(.35f, .9f), sinf(a)) * L;
            m.tube(o, e, .10f, .045f, 4, k, false);
            m.tube(e, e + V(cosf(a + .7f), .6f, sinf(a + .7f)) * (L * .45f), .045f, .01f, 3, k, false);
        }
        m.add("burnt_tree");
    }
    for (int i = 0; i < 12; i++) { // fern
        float a = i * 2.4f, e = .55f + (i % 3) * .3f, L = rr(.8f, 1.15f);
        vec3 d = V(cosf(a), 0, sinf(a));
        m.leaf(O, d * (L * .55f) + V(0, L * e * .55f, 0), d * L + V(0, L * e * .35f, 0), .13f, V(.30f, .46f, .20f) * rr(.8f, 1.2f));
    }
    m.add("fern");
    for (int i = 0; i < 16; i++) { // reeds
        vec3 p = V(rr(-.5f, .5f), -.2f, rr(-.5f, .5f)), t = p + V(rr(-.25f, .25f), rr(1.4f, 2.3f), rr(-.25f, .25f));
        m.tube(p, t, .03f, .008f, 3, V(.50f, .54f, .30f) * rr(.8f, 1.15f), false);
        if (i % 3 == 0) m.tube(mix(p, t, .82f), mix(p, t, .99f), .05f, .045f, 5, V(.36f, .24f, .15f));
    }
    m.add("reeds");
    for (int i = 0; i < 26; i++) { // wheat
        vec3 p = V(rr(-.7f, .7f), -.1f, rr(-.7f, .7f)), t = p + V(rr(-.12f, .12f), rr(.8f, 1.05f), rr(-.12f, .12f));
        m.tube(p, t, .02f, .012f, 3, V(.78f, .66f, .32f) * rr(.85f, 1.1f), false);
        m.tube(mix(p, t, .8f), t + V(0, .1f, 0), .04f, .01f, 4, V(.88f, .72f, .34f), false);
    }
    m.add("wheat");

    // ---- stones and the rest
    m.keep = false;
    m.ball(V(0, .55f, 0), V(1.3f, 1.0f, 1.15f), 9, 6, W, .2f, 7, .2f);
    m.ball(V(1.2f, .2f, .5f), V(.6f, .5f, .55f), 7, 5, W * .94f, .22f, 9, .2f);
    m.add("boulder");
    m.keep = false;
    m.ball(V(0, .15f, 0), V(1.6f, .35f, 1.2f), 9, 4, W, .16f, 13, .2f);
    m.ball(V(.2f, .5f, -.1f), V(1.1f, .25f, .85f), 8, 4, W * 1.0f, .16f, 17, .2f);
    m.add("slab_rock");
    m.keep = false;
    for (int i = 0; i < 7; i++) {
        float a = i * 2.4f, L = i ? rr(.8f, 1.7f) : 2.6f, q = i ? rr(.14f, .25f) : .34f, b = i ? .45f : .06f;
        vec3 o = V(cosf(a) * (i ? .35f : 0), -.2f, sinf(a) * (i ? .35f : 0)), d = norm(V(cosf(a) * b, 1, sinf(a) * b));
        m.tube(o, o + d * (L * .75f), q, q * 1.1f, 6, W * rr(.85f, 1), false);
        m.tube(o + d * (L * .75f), o + d * L, q * 1.1f, 0, 6, W, false);
    }
    m.add("crystal");
    m.keep = false;
    for (int i = 0; i < 5; i++) m.ball(V(rr(-.8f, .8f), .3f + i * .22f, rr(-.8f, .8f)), V(rr(.6f, 1), rr(.45f, .8f), rr(.6f, 1)), 5, 3, V(.86f, .94f, 1) * rr(.9f, 1), .1f, 400 + i, .12f);
    m.add("ice");
    m.keep = false;
    for (int i = 0; i < 7; i++) m.ball(V((i - 3) * 1.1f, .4f + .5f * sinf(i * 1.7f), rr(-.6f, .6f)), V(1.5f, 1.05f, 1.3f) * (1.1f - fabsf(i - 3.0f) * .17f), 9, 6, W, .06f, 420 + i, .14f);
    m.add("cloud_puff");
    { // a rib out of the ground, for a carcass
        m.keep = false;
        vec3 p = V(0, -.5f, 0);
        for (int i = 0; i < 8; i++) {
            float t = (i + 1) / 8.0f, a = t * 2.1f;
            vec3 q = V(1.9f * (1 - cosf(a)), 3.0f * sinf(a) - .5f + t, 0);
            m.tube(p, q, .24f * (1 - i / 9.0f) + .04f, .24f * (1 - (i + 1) / 9.0f) + .04f, 6, W * (i & 1 ? .96f : 1), false);
            p = q;
        }
        m.add("rib");
    }
    m.ball(V(0, .5f, 0), V(.7f, .7f, .7f), 14, 10, V(.92f, .88f, .82f), 0, 1, .1f); // looks along +z
    for (int i = 0; i < 12; i++) {
        auto ring = [&](int k, float q, float z) { return V(cosf(2 * PI * k / 12) * q, .5f + sinf(2 * PI * k / 12) * q, z); };
        m.quad(ring(i, .32f, .635f), ring(i + 1, .32f, .635f), ring(i + 1, .16f, .70f), ring(i, .16f, .70f), V(.42f, .55f, .34f), V(0, 0, 1));
        m.tri(ring(i, .16f, .70f), ring(i + 1, .16f, .70f), V(0, .5f, .715f), V(.05f, .04f, .05f), V(0, 0, 1));
    }
    m.add("eye");
    {
        m.keep = false;
        vec3 p = V(0, -.4f, 0);
        for (int i = 0; i < 6; i++) {
            vec3 q = V(.35f * sinf(i * .9f), .55f * (i + 1), .25f * cosf(i * 1.1f) - .25f);
            m.tube(p, q, .32f - i * .035f, .30f - i * .035f, 7, W * (i & 1 ? .86f : 1), false);
            p = q;
        }
        m.ball(p, V(.42f, .36f, .42f), 8, 6, W, .12f, 31);
        m.add("stalk");
    }
    m.keep = false;
    for (int i = 0; i < 7; i++) { // what is left of a wall, 4 m
        static const float TOP[7] = { 1.1f, 1.9f, 2.6f, 2.3f, 1.4f, .8f, .5f };
        m.box(V(-2 + i * .57f, -.5f, -.17f), V(-2 + (i + 1) * .57f, TOP[i], .17f), W * (.88f + .12f * (i & 1)));
    }
    for (int i = 0; i < 6; i++) {
        vec3 c = V(rr(-2, 2), .1f, rr(.4f, 1.3f));
        m.box(c - V(.2f, .2f, .14f), c + V(.2f, .1f, .14f), W * .85f);
    }
    m.add("wall_broken");
    { // a truck that has been there for a while
        vec3 ru = V(.42f, .29f, .20f), dk = V(.14f, .13f, .13f);
        m.keep = false;
        m.box(V(-1.1f, .9f, -3.0f), V(1.1f, 2.4f, -1.3f), W);
        m.box(V(-1.05f, .8f, -3.7f), V(1.05f, 1.5f, -3.0f), W * .9f);
        m.keep = true;
        m.box(V(-.95f, 1.6f, -3.03f), V(.95f, 2.25f, -2.95f), dk);
        m.box(V(-1, .6f, -3.6f), V(1, .85f, 3.4f), dk);
        m.box(V(-1.2f, .85f, -1.1f), V(1.2f, 1.0f, 3.5f), ru);
        for (int s = -1; s <= 1; s += 2) {
            m.box(V(s < 0 ? -1.2f : 1.1f, 1, -1.1f), V(s < 0 ? -1.1f : 1.2f, 1.6f, 3.5f), ru * .85f);
            for (float z : { -3.0f, 1.4f, 2.6f }) m.tube(V(s * .75f, .42f, z), V(s * 1.12f, .42f, z), .46f, .46f, 10, dk);
        }
        m.add("truck_wreck");
    }
    m.tube(V(0, -1, 0), V(0, 42, 0), 1.6f, .9f, 10, V(.90f, .91f, .92f));
    m.box(V(-1, 41.4f, -2.2f), V(1, 43.4f, 3), V(.86f, .87f, .88f));
    for (int i = 0; i < 3; i++) {
        float a = i * 2 * PI / 3 + .4f;
        vec3 d = V(cosf(a), sinf(a), 0), s = V(-sinf(a), cosf(a), 0), o = V(0, 42.4f, 3.2f);
        for (int k = -1; k <= 1; k += 2) m.quad(o - s * .8f, o + d * 22 - s * .2f, o + d * 22 + s * .2f + V(0, 0, .02f * k), o + s * 1.1f + V(0, 0, .12f * k), V(.93f, .94f, .95f), V(0, 0, (float)k));
    }
    m.add("turbine");
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
static int meshOf(const std::string& name) {
    const Library& l = lib();
    if (!name.compare(0, 5, "grow:") || !name.compare(0, 5, "grew:")) return grownMesh(name);
    for (int i = 0; i < l.n && !l.m[i].grown; i++)
        if (l.m[i].name == name) return (int)i;
    return -1;
}
} // namespace plants
